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
*  File Name           : tripifac_co_if.c
*  Author              : 
*  Originated          :
*
*  Description         : Separate out funcitonality of tripifac.c to support  multiple 
*                                   coexisting interfaces (under ENABLE_MULTI_IF_COEXISTENCE_SUPPORT)
*
*                                The following features are Not supported:
*                                 ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI 
*                                 ENABLE_JUNGO_USB_SUPPORT 
*                                 ENABLE_JUNGO_USB_ACM_SUPPORT 
*                                 ENABLE_MULTIPLE_USB_DONGLES_SUPPORT 
*                                 CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
*                                 IP_IF_INT_PSTN : interface type in IpIfaceDialEx and CloseCurrentInterface
*                                 IP_IF_EXT_PSTN : interface type in IpIfaceDialEx and CloseCurrentInterface
*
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

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
   IP_INTERFACE_USED current_interface_in_use;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT */

} IP_IFACE;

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
static IP_NETWK_IFACE f_wifi_cfg;
static IP_NETWK_IFACE f_usb_cdc_cfg;

static IP_IFACE f_ip_interface[MAX_NUM_COEXISTING_INTERFACES];

extern STATUS OpenCableModem(void);
extern STATUS CloseCableModem(void);
extern STATUS OpenRs232(IP_NETWK_IFACE *pCfg);
extern STATUS ConnectIntPstn(IP_NETWK_IFACE *pCfg);
extern STATUS ConnectExtPstn(IP_NETWK_IFACE *pCfg);
extern STATUS ConnectUsbCdcAcm(IP_NETWK_IFACE *pCfg);/* CQ 1115232 - Added USB ACM device support */
extern STATUS ClosePPPInterface(void);
extern STATUS OpenNetworkInterface(BOOLEAN dhcp_enable, NW_DEV_TYPE nw_dev_type);
extern STATUS CloseNetworkInterface(BOOLEAN forced_close, NW_DEV_TYPE nw_dev_type);
extern SetEthernetInterfaceOpenStatus(BOOLEAN value, NW_DEV_TYPE nw_dev_type);

/* Forward References */
static STATUS SelectPreferredInterface(IP_IF_TYPE if_type);
static STATUS CloseCurrentInterface(IP_IF_TYPE if_type);
NW_DEV_TYPE ConvertIFTypeToNWDevType (IP_IF_TYPE if_type);

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
static PNP_NETWORK_DEVICE_INFO f_pnp_network_dev_info[MAX_NUMBER_OF_PNP_NW_DEVICES];
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */

extern STATUS MHCMWIF_SetUsbModemName(UBYTE* dev_name);

static void GetCurrNwDevType(NW_DEVICE_TYPE *nw_device_type, NW_DEVICE_DONGLE_SUB_TYPE *nw_device_dongle_sub_type);

static STATUS GetNwDevInfo(NW_DEVICE_INFO *nw_device_info);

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
    NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);

    if(NULL != f_ip_interface[interface_type].pCfg)
    {
        f_ip_interface[interface_type].pCfg->ifType = if_type;  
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
void SetInterfaceFailed(IP_IF_TYPE if_type)
{

NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);

    if (f_ip_interface[interface_type].ifStatus == RUNNING)
    {
        f_ip_interface[interface_type].ifStatus = FAILED;

        TRECK_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SetInterfaceFailed", "Setting f_ip_interface[%d].ifStatus = FAILED",if_type));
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
BOOLEAN InterfaceFailed(IP_IF_TYPE if_type)
{

    NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);

    return ((BOOLEAN)(f_ip_interface[interface_type].ifStatus != RUNNING));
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

  UBYTE interface_idx = 0;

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

  for(interface_idx = 0; interface_idx < MAX_NUM_COEXISTING_INTERFACES ; interface_idx++ )
  {
	  f_ip_interface[interface_idx].ifLoop = -1;
	  f_ip_interface[interface_idx].ifStatus = UNCONFIGURED;
	  f_ip_interface[interface_idx].ifConfigured = 0;
	  f_ip_interface[interface_idx].ifNum = -1;
	  f_ip_interface[interface_idx].pCfg = 0;
  }

  f_rs232_cfg.ifType = IP_IF_RS232;

  f_ext_pstn_cfg.ifType = IP_IF_EXT_PSTN;


  f_int_pstn_cfg.ifType = IP_IF_INT_PSTN;

  f_cable_modem_cfg.ifType = IP_IF_CABLE;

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
STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo , IP_IF_TYPE if_type)
{
  STATUS ret = NOT_OK;

  NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);
    
  if (f_ip_interface[interface_type].ifStatus != UNCONFIGURED)
  {
    IP_NETWK_IFACE *pCfg;

    pCfg = f_ip_interface[interface_type].pCfg;

    if (pCfg)
    {
      pIpIfInfo->ifNum = f_ip_interface[interface_type].ifNum;
      pIpIfInfo->ifType = pCfg->ifType;
      pIpIfInfo->operStatus = (f_ip_interface[interface_type].ifStatus == RUNNING) ? IP_IF_UP : IP_IF_DOWN;
      ret = OK;
    }
  }
  return ret;
}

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

    TRECK_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PnPNetworkDevice_CheckAndCloseDongle",
               "exit status = %d", status));

    return status;
}
#endif 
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
    NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(pConfig->ifType);

    IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceConfig",
          "enter ifType = %d, f_ip_interface.ifStatus = %d",pConfig->ifType, f_ip_interface[interface_type].ifStatus));



    if(IP_IF_ETHERNET == pConfig->ifType)
    {
        memcpy(&f_ethernet_cfg, pConfig, sizeof(IP_NETWK_IFACE));
        f_ip_interface[interface_type].ifConfigured |= BIT(IP_IF_ETHERNET);
        f_ip_interface[interface_type].ifStatus = CONFIGURED;
    }
    else if (IP_IF_WIFI == pConfig->ifType)
    {
        memcpy(&f_wifi_cfg, pConfig, sizeof(IP_NETWK_IFACE));
        f_ip_interface[interface_type].ifConfigured |= BIT(IP_IF_WIFI);
        f_ip_interface[interface_type].ifStatus = CONFIGURED;
    }
    else
    {
        ret = NOT_OK;
    }

    if (ret == OK)
    {
        ret = SelectPreferredInterface(pConfig->ifType);
    }

     IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceConfig",
    "exit status= %d, f_ip_interface.ifStatus = %d",ret, f_ip_interface[interface_type].ifStatus));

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
void UpdateEthernetDhcpStatus(DHCP_STATUS dhcp_status ,  NW_DEV_TYPE  ifType)
{
    BOOLEAN proceed = FALSE;

    do
    {
        /* we are setting ether_if_open & nw_device_open flag
           to FALSE in EtherDrvClose & PnPNetworkDeviceClose .
           so dont do anything here...*/
        if (DHCP_FAILED == dhcp_status)
            break;

        if (f_ip_interface[ifType].ifConfigured & BIT((int)IP_IF_ETHERNET))
        {
            /* sets ether_if_open flag to TRUE */
            SetEthernetInterfaceOpenStatus(TRUE, ifType);

            f_ip_interface[ifType].ifNum = 0;
            f_ip_interface[ifType].ifStatus = RUNNING;

            /* ULive01481039 */
            ActionCommLinkConnected();

            break;
        }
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
    NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);    

  /* Check whether this interface is configured */

  if (IP_IF_ETHERNET == if_type )
  {
        if(f_ip_interface[interface_type].ifConfigured & BIT(if_type))  
        {
            memcpy(cfg, &f_ethernet_cfg, sizeof(IP_NETWK_IFACE));
        }
        else
        {
            ret = NOT_OK;            
        }
    }
    else if (IP_IF_WIFI == if_type )
    {
         memcpy(cfg, &f_wifi_cfg, sizeof(IP_NETWK_IFACE));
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

    IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetNwDevInfo",
    "This fucntion is used for diagnotics. Handling diagnostics in future phase of EWC impln so commenting out temporarily for compilation"));
    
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
static STATUS SelectPreferredInterface(IP_IF_TYPE ip_if_type)
{
  STATUS ret = NOT_OK;   /* default */
  OOB_CONFIG_PARAM oob_cfg_param;
  
  NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(ip_if_type);

      IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SelectPreferredInterface",
    "enter if_type = %d,  f_ip_interface.ifStatus = %d", ip_if_type, f_ip_interface[interface_type].ifStatus));

  switch (ip_if_type)
      {      
          case IP_IF_ETHERNET:
            f_ip_interface[interface_type].pCfg = &f_ethernet_cfg;
            break;
          case IP_IF_WIFI:
        f_ip_interface[interface_type].pCfg = &f_wifi_cfg;
           break;
          default:
            ret = NOT_OK;
            break;
      }

    CoreGetOOBCfgParams(&oob_cfg_param);
    ret = OpenNetworkInterface(oob_cfg_param.dhcp_enable[interface_type], interface_type);
      if (ret == OK)
      {
      f_ip_interface[interface_type].ifNum = 0;
      f_ip_interface[interface_type].ifStatus = RUNNING;
  }

  IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SelectPreferredInterface",
    "done if_type = %d,  f_ip_interface.ifStatus = %d", ip_if_type, f_ip_interface[interface_type].ifStatus));   
  

  return ret;
}

/*=========================================================================
 * IpIfaceDialEx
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
STATUS IpIfaceDialEx(IP_IF_TYPE if_type)
{
        STATUS ret = NOT_OK;
        OOB_CONFIG_PARAM oob_cfg_param;    
        NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
        PNP_DEVICE_INFO_EX pnp_dev_info;
        NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);
        
        IFTYPE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IpIfaceDialEx",
            "enter ifType = %d, f_ip_interface.ifStatus = %d",if_type, f_ip_interface[interface_type].ifStatus));
            
        if (f_ip_interface[interface_type].ifStatus == RUNNING &&
            (IP_IF_ETHERNET != f_ip_interface[interface_type].pCfg->ifType || IP_IF_ETHERNET != if_type))
        {
            CloseCurrentInterface(if_type);
        }
     
        switch (if_type)
        {
            
            case IP_IF_ETHERNET:
                if (IP_IF_ETHERNET != f_ip_interface[interface_type].pCfg->ifType)
                {
                    f_ip_interface[interface_type].pCfg = &f_ethernet_cfg;
                    CoreGetOOBCfgParams(&oob_cfg_param);
                    ret = OpenNetworkInterface(oob_cfg_param.dhcp_enable[interface_type],interface_type);
                }
                /* CQ954645 - AMS Call back is not working*/
                else if (RUNNING == f_ip_interface[interface_type].ifStatus)
                {
                    ret = OK;
                }
    
                break;
            case IP_IF_WIFI:
                if (IP_IF_WIFI != f_ip_interface[interface_type].pCfg->ifType)
                {
                    f_ip_interface[interface_type].pCfg = &f_wifi_cfg;
                    CoreGetOOBCfgParams(&oob_cfg_param);
                    ret = OpenNetworkInterface(oob_cfg_param.dhcp_enable[interface_type],interface_type);
                }
                /* CQ954645 - AMS Call back is not working*/
                else if (RUNNING == f_ip_interface[interface_type].ifStatus)
                {                    
                    ret = OK;
                }

                break;
            
            default:
                SetExtendedError(FAULT_CONFIG, ERR_UNKNOWN_IF);
                break;
        }
    
        if (ret == OK)
        {
            ip_status = NU_IP_EV_IPADDR_OK;
            SetExtendedError(FAULT_PPP_OPEN, NO_ERROR);
            f_ip_interface[interface_type].ifNum = 0;
            f_ip_interface[interface_type].myIpAddress.s_addr = getMyIpAddress();
            f_ip_interface[interface_type].hisIpAddress.s_addr = getHisIpAddress();
            f_ip_interface[interface_type].ifStatus = RUNNING;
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
STATUS IpIfaceHangUp(IP_IF_TYPE if_type)
{
  STATUS ret = NOT_OK;

  NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);

  if (f_ip_interface[interface_type].ifStatus != UNCONFIGURED)
  {
    switch (f_ip_interface[interface_type].pCfg->ifType)
    {
    case IP_IF_ETHERNET:
    case IP_IF_WIFI:     
        ret = CloseNetworkInterface(FALSE, interface_type);        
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
static STATUS CloseCurrentInterface(IP_IF_TYPE if_type)
{
  STATUS ret = NOT_OK;

  NW_DEV_TYPE interface_type = ConvertIFTypeToNWDevType(if_type);

  switch (f_ip_interface[interface_type].pCfg->ifType)
  {
    case IP_IF_ETHERNET:
        ret = CloseNetworkInterface(TRUE, interface_type);  
    break;

    case IP_IF_WIFI:
       //TBD next phase
    break;
    
    default:
        ret = NOT_OK;
    break;

  }

  if (ret == OK)
  {
    f_ip_interface[interface_type].ifNum = -1;
    f_ip_interface[interface_type].myIpAddress.s_addr = 0;
    f_ip_interface[interface_type].hisIpAddress.s_addr = 0;
    f_ip_interface[interface_type].ifStatus = CONFIGURED;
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
#if 0 //  This fucntion is used for diagnotics. Handling diagnostics in future phase of EWC impln so commenting out temporarily for compilation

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
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT */
#ifdef ENABLE_WIFI_SUPPORT
        status = WifiGetDeviceSelection(&wifi_select_flag);
        if (OK == status && wifi_select_flag == TRUE)
        {
            *nw_device_type = NW_DEVICE_TYPE_DONGLE;
            *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_WIFI;
        }
#endif /* ENABLE_WIFI_SUPPORT */
    }
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
    else if (IP_IF_ETHERNET_OVER_USB_GSM == ip_if_type)
    {
        *nw_device_type = NW_DEVICE_TYPE_DONGLE;
        *nw_device_dongle_sub_type = NW_DEVICE_DONGLE_SUB_TYPE_MODEM;
    }
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */
#endif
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

#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */

/*=========================================================================
*
*
 *=======================================================================*/
NW_DEV_TYPE ConvertIFTypeToNWDevType (IP_IF_TYPE if_type)
{
    NW_DEV_TYPE nw_dev_type = INVALID_DEV;

    switch (if_type)
    {
        case IP_IF_ETHERNET:
            nw_dev_type = ETHERNET_DEV;
        break;
        
        case IP_IF_WIFI:
            nw_dev_type = WIFI_DEV;
        break;
        
        default:
            nw_dev_type = ETHERNET_DEV; /* It should never come here because for multi interface coexistence we support only ethernet/wifi co-existing interfaces for now
                                          Still setting default to ethernet only as the return of this fuction is used as index into f_ip_interface*/
            IFTYPE_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ConvertIFTypeToNWDevType","ERROR if_type = %d",if_type));
        break;
    }

    return nw_dev_type;
}


