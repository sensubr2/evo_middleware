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
 *  File Name           :    httpip.c
 *  Author              :    R.Mckee
 *  Creation Date       :    20/11/2002
 *
 *  Description         :    IP interface for the HTTP Client Task.
 *                           Functions within this module are called in
 *                           the context of the HTTPC Task.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *  Issue    Author   Date     Time     Comment
 *
 *  $Revision:   1.1  $$Author:   aravindan  $$Date:   Dec 05 2006 21:37:42  $
 *
 ******************************************************************************/


/*lint -e830 */
#include "httpip.h"     /* HTTPC IP interface function prototypes */
#include "apitype.h"
#include "apiofs.h"
#include "ipevent.h"
#include "ip_util.h"
#include "network_dev.h"


BOOLEAN IsIpAvailable(void)
{
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT /*function redundant? not used anywhere*/
    IP_IF_INFO ip_IfInfo;

    (void)IpIfaceInfo(&ip_IfInfo);

    if (ip_IfInfo.operStatus == IP_IF_DOWN)
        return FALSE;
    else
        return TRUE;
#else
    return FALSE;
#endif

}

/****************************************************************************
 *
 *  Function Name : ActionHttpConfigReturnPath
 *  Description   : Configures the IP interface
 *                  The configuration data is received in a malloc'd
 *                  buffer which we are responsible for freeing.
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : payload  containing memory tag for configuration data
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHttpConfigReturnPath(HTTP_PL_RETURN_PATH_CONFIGURATION *payload)
{
    OFS_PL_HTTP_RTNPATH_CONFIG_STATUS ofs_payload;
    IP_NETWK_IFACE *p_cfg;

    ofs_payload.client_id = payload->client_id;
    ofs_payload.rtnpath_status = RTNPATH_NOT_CONFIGURED;

    if (CMIMemoryLock(payload->ifaceCfg_tag, (void**)&p_cfg) == OK)
    {
        if (IpIfaceConfig(p_cfg) == OK)  /* attempt to config IP interface  */
        {
            ofs_payload.rtnpath_status = RTNPATH_CONFIGURED;
        }
    }

    /* Now free the buffer in which OFS passed us the config params */
    (void)CMIMemoryRelease(&payload->ifaceCfg_tag);
    (void)OSQEasyPost(&ofs_payload,
            sizeof(OFS_PL_HTTP_RTNPATH_CONFIG_STATUS),
            OFS_EV_QUEUE,
            HTT_TASK,
            OFS_TASK,
            OFS_EV_HTTP_RTNPATH_CONFIG_STATUS);
}

/****************************************************************************
 *
 *  Function Name : ActionCommLinkStatus
 *  Description   : report dial-up link status to OFS
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : status
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCommLinkStatus(HTTP_COMM_LINK_PARAM *comm_link)
{
    OFS_PL_HTTP_COMM_LINK_STATUS payload;

    payload.client_id       = comm_link->client_id;
    payload.modem_status    = comm_link->conn_status;
    payload.ip_iface        = comm_link->ip_iface;
    (void)OSQEasyPost(&payload,
            sizeof(payload),
            OFS_EV_QUEUE,
            HTT_TASK,
            OFS_TASK,
            OFS_EV_HTTP_COMM_LINK_STATUS );
}

void ActionRetriggerIPAcquisition(OS_EVENT *mailbox, USHORT mailbox_count)
{
    IP_PL_INTERFACE_STATUS pl = {0};
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    NW_DEV_TYPE nw_dev_type =  ETHERNET_DEV; //asssuming ETHERNET for now
#endif

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRetriggerIPAcquisition", "Entry"));

    /* Send event to HTTP task to tell it the interface is UP. */
    pl.ifType = IP_IF_ETHERNET;
    pl.operStatus = IP_IF_DOWN;
    pl.event = IF_CARRIER_DETECTED;
    ip_status = NU_IP_EV_CARRIER_LOST;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    SetEthDeviceStatus(OFF, nw_dev_type);
#else
    SetEthDeviceStatus(OFF);
#endif

    /* Inform the clients of the carrier lost status. */
    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

    ActionIpInterfaceStatus(&pl);

    /* Send event to HTTP task to tell it the interface is UP Since 
              this event is not trigerred by SHIM. */
    pl.ifType = IP_IF_ETHERNET;
    pl.operStatus = IP_IF_UP;
    pl.event = IF_CARRIER_DETECTED;
    ip_status = NU_IP_EV_CARRIER_DETECTED;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    SetEthDeviceStatus(ON, nw_dev_type);
#else
    SetEthDeviceStatus(ON);
#endif

    /* Inform the clients of the carrier lost status. */
    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);

    ActionIpInterfaceStatus(&pl);

    OSSyncResponse(NULL, 0, mailbox, HTT_TASK, 0, HTTP_EV_SYNC_RETURN, mailbox_count);
}

/******************************************************************************
 *
 *  Function Name : ActionIpInterfaceStatus
 *  Description   : Deal with changes in interface status reported by IP module,
 *                  When internal dial-up connection is involved, this funct1on
 *                  enables IP to tidy up and select the best available
 *                  interface for network communication
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : payload
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionIpInterfaceStatus(IP_PL_INTERFACE_STATUS *payload)
{
    IP_IF_INFO              ip_if_info;
    HTTP_COMM_LINK_PARAM    comm_link;

#if (defined (CORE_CONFIG_EXTERNAL_CABLE_MODEM) && defined (SNMP_USED))
    CMSTATUS cm_status = CM_ACQUIRED_PRIVATEIP;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
    STATUS ret_value = NOT_OK;
#endif/*((defined (CORE_CONFIG_EXTERNAL_CABLE_MODEM) && defined (SNMP_USED))) */

    comm_link.client_id = NULL;
    comm_link.ip_iface  = payload->ifType;

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionIpInterfaceStatus",
                "enter ifType = %d, operStatus = %d",payload->ifType, payload->operStatus));

    switch (payload->ifType)
    {
        case IP_IF_INT_PSTN:
            /* This tidies up the modem and selects the best available interface */
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT            
            (void)IpIfaceHangUp();
#endif
            comm_link.conn_status   = MODEM_NOT_CONNECTED;
            /* Inform OFS of link disconnection */
            ActionCommLinkStatus(&comm_link);
            break;

        case IP_IF_ETHERNET:
            if(IP_IF_DOWN == payload->operStatus)
            {
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT            
                /* Check whether the current interface used is ETHERNET or not */
                ip_if_info.ifType   = (IP_IF_TYPE)0xFF;
                IpIfaceInfo(&ip_if_info);
                /* Check whether the current interface used is ETHERNET */
                if (ip_if_info.ifType == IP_IF_ETHERNET)
                {
                    /* Close the ethernet as ethernet cable is unplugged */
                    (void)IpIfaceHangUp();

                    SetInterfaceFailed();
                }
#else
                /*for EWC support we support only ethernet and wifi coexistence for now, so ethernet case is handled here
                and wifi would be handled under IP_IF_WIFI */

                /* Close the ethernet as ethernet cable is unplugged */
                (void)IpIfaceHangUp(ip_if_info.ifType);

                SetInterfaceFailed(ip_if_info.ifType);
#endif

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                if(IsCoexistenceEnabled() == TRUE) 
                {
                    /* using GetEthernetInterfaceStatus() instead of GetActiveNwDevType(). Reason being 
                     1. UpdateIPInterfaceDetailsAndSelectForConnect() updates f_ip_iface_details[interface_selected].iface_in_use=FALSE 
                     after postng to HTTP and we cant guarantee that when HTTP task sees the value it would be FALSE, depends on context switch 
                     2. Also, f_ip_iface_details[interface_selected].iface_in_use=FALSE cant be moved up in UpdateIPInterfaceDetailsAndSelectForConnect() 
                     as otherwise IP address notifications would not be sent from netutils owing to active i/f check

                     MODEM_NOT_CONNECTED, MODEM_ERROR are sent only when both i/f are down.
                     sending MODEM_IS_CONNECTED twice continuously dont harm clients and hence the check for MODEM_IS_CONNECTED is not present
                     for Viasat, only MDM & MSP seems to be handling the COMM LINK status as of today.
                    
                    status = GetActiveNwDevType(&nw_device_type);
                    if (status == OK && nw_device_type == INVALID_DEV) */
                    
                    if(GetEthernetInterfaceStatus(IP_IF_WIFI) != ON)
                    {
                        comm_link.conn_status   = MODEM_NOT_CONNECTED;
                        /* Inform OFS of link disconnection */
                        ActionCommLinkStatus(&comm_link);
                    }
                } else 
#endif
                {
                    comm_link.conn_status   = MODEM_NOT_CONNECTED;
                    /* Inform OFS of link disconnection */
                    ActionCommLinkStatus(&comm_link);
                }
            }
            else if(IP_IF_UP == payload->operStatus)
            {
                /* Try Ethernet only if no other interface is running.
                   If some other interface is running, then when it is done,
                   it will call CloseConnection() and then Ethernet which will be the
                   preferred interface then, would be called.
                 */
#if (defined (CORE_CONFIG_EXTERNAL_CABLE_MODEM) && defined (SNMP_USED))
                {
                    IP_NETWK_IFACE ether_cfg;

                    if(payload->event != IF_IP_ADDRESS_UPDATED)
                    {
                        if(OK == IpIfaceGetConfig(IP_IF_ETHERNET, &ether_cfg))
                            ret_value = IpIfaceConfig(&ether_cfg);
                    }
                    else
                    {
                        ret_value=OK;
                    }
                }

                /* If DHCP was successful and we've got an IP address */
                if(ret_value == OK)
                {
                    /* This check helps to confirm that a cablemodem is present & online */
                    if((cm_status = GetExternalCMStatus()) == CM_ACQUIRED_PUBLICIP)
                    {
                        comm_link.conn_status   = MODEM_IS_CONNECTED;
                        ip_status = NU_IP_EV_IPADDR_OK;
                        ActionCommLinkStatus(&comm_link);
                    }
                    /* This case ensures that a device other than a CM was found or the STB was directly
                       connected to internet or LAN
                     */
                    else if (cm_status == CM_NOT_CM_DEVICE)
                    {
                        comm_link.conn_status = MODEM_IS_CONNECTED;

                        /* Inform OFS of Link Connection */
                        ip_status = NU_IP_EV_IPADDR_OK;
                        ActionCommLinkStatus(&comm_link);
                    }
                    /* CM is offline & we've a private IP - So, we dont handle */
                    else
                    {
                        /* Do nothing */
                        ip_status = NU_IP_STATUS_UNKNOWN;
                    }

                    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, ip_status);
                }

#else /* NOT (defined (CORE_CONFIG_EXTERNAL_CABLE_MODEM) && defined (SNMP_USED)) */
/* ULive01481039 */
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                if(TRUE == InterfaceFailed())
#else
                if(TRUE == InterfaceFailed(IP_IF_ETHERNET))
#endif                    
                {
                    IP_NETWK_IFACE ether_cfg;

                    if(OK == IpIfaceGetConfig(IP_IF_ETHERNET, &ether_cfg))
                    {
                        if( OK == IpIfaceConfig(&ether_cfg))
                        {
                            comm_link.conn_status   = MODEM_IS_CONNECTED;
                        }
                        else
                        {
                            comm_link.conn_status   = MODEM_ERROR;
                        }
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                        if((comm_link.conn_status == MODEM_ERROR) && (IsCoexistenceEnabled() == TRUE)) 
                        {
                            //status = GetActiveNwDevType(&nw_device_type);
                            //if (status == OK && nw_device_type == INVALID_DEV) 
                            if(GetEthernetInterfaceStatus(IP_IF_WIFI) != ON)
                            {
                                /* Inform OFS of Link Connection */
                                ActionCommLinkStatus(&comm_link);
                            }
                        } 
                        else 
#endif      
                        {
                            /* Inform OFS of Link Connection */
                            ActionCommLinkStatus(&comm_link);
                        }
                    }
                }
                else
                {
                    comm_link.conn_status   = MODEM_IS_CONNECTED;
                    /* Inform OFS of Link Connection */
                    ActionCommLinkStatus(&comm_link);
                }


#endif /*(defined (CORE_CONFIG_EXTERNAL_CABLE_MODEM) && defined (SNMP_USED)) */
            }
            break;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        case IP_IF_WIFI:
                    if(IP_IF_DOWN == payload->operStatus)
                    {                                
                        /* Close the wifi interface */
                        (void)IpIfaceHangUp(IP_IF_WIFI);

                        SetInterfaceFailed(IP_IF_WIFI);

                        if(IsCoexistenceEnabled() == TRUE) 
                        {
                            //status = GetActiveNwDevType(&nw_device_type);
                            //if (status == OK && nw_device_type == INVALID_DEV) 
                            if(GetEthernetInterfaceStatus(IP_IF_ETHERNET) != ON)
                            {
                                /*sending wifi as Ethernet*/
                                comm_link.ip_iface = IP_IF_ETHERNET; 
                                comm_link.conn_status   = MODEM_NOT_CONNECTED;
                                /* Inform OFS of link disconnection */
                                ActionCommLinkStatus(&comm_link);
                            }
                        } 
                        else 
                        {
                            /*sending wifi as Ethernet*/
                            comm_link.ip_iface = IP_IF_ETHERNET; 
                            comm_link.conn_status   = MODEM_NOT_CONNECTED;
                            /* Inform OFS of link disconnection */
                            ActionCommLinkStatus(&comm_link);
                        }
                    }
                    else if(IP_IF_UP == payload->operStatus)
                    {
                        /* Try Ethernet only if no other interface is running.
                           If some other interface is running, then when it is done,
                           it will call CloseConnection() and then Ethernet which will be the
                           preferred interface then, would be called.
                         */

                        if(TRUE == InterfaceFailed(IP_IF_WIFI))                    
                        {
                            IP_NETWK_IFACE wifi_cfg;
        
                            if(OK == IpIfaceGetConfig(IP_IF_WIFI, &wifi_cfg))
                            {
                                wifi_cfg.ifType = IP_IF_WIFI; /*This is the trigger point for Wifi configuration so setting the iftype here.*/                                
                                if( OK == IpIfaceConfig(&wifi_cfg))
                                {
                                    comm_link.conn_status   = MODEM_IS_CONNECTED;
                                }
                                else
                                {
                                    comm_link.conn_status   = MODEM_ERROR;
                                }
                                if((comm_link.conn_status  == MODEM_ERROR) && (IsCoexistenceEnabled() == TRUE)) 
                                {
                                    //  status = GetActiveNwDevType(&nw_device_type);
                                    //  if (status == OK && nw_device_type == INVALID_DEV) 
                                    if(GetEthernetInterfaceStatus(IP_IF_ETHERNET) != ON)
                                    {
                                        /*sending wifi as Ethernet*/
                                        comm_link.ip_iface = IP_IF_ETHERNET; 
                                        /* Inform OFS of link disconnection */
                                        ActionCommLinkStatus(&comm_link);
                                    }
                                }
                                else
                                {
                                    /* sending wifi as Ethernet*/
                                    comm_link.ip_iface = IP_IF_ETHERNET; 
                                                                
                                    /* Inform OFS of Link Connection */
                                    ActionCommLinkStatus(&comm_link);
                                }
                            }
                        }
                        else
                        {
                            comm_link.conn_status   = MODEM_IS_CONNECTED;
                            /* sending wifi as Ethernet*/
                            comm_link.ip_iface = IP_IF_ETHERNET; 
                            
                            /* Inform OFS of Link Connection */
                            ActionCommLinkStatus(&comm_link);
                        }        
                    }
                    break;
#endif
        case IP_IF_RS232:
        case IP_IF_EXT_PSTN:
        case IP_IF_CABLE:
        default:
            break;
    }

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionIpInterfaceStatus","end"));
}

#if defined(ENABLE_BRIDGE_SUPPORT)
void ActionIpSubInterfaceStatus(IP_PL_SUB_INTERFACE_STATUS *payload)
{
    if( payload->operStatus == IP_SUB_IF_UP)
    {
        NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, NU_IP_EV_SUB_CARRIER_DETECTED);
    }
    else
    {
        NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_0, NU_IP_EV_SUB_CARRIER_LOST);
    }
}
#endif
/****************************************************************************
 * Function Name : ActionHttpUpdateEthernetDhcpStatus
 * Description   : Updates ethernet interface status
 * Parameters    : payload[IN]- ptr to IP_PL_ETHERNET_DHCP_STATUS_UPDATE
 * Returns        : NONE
 ****************************************************************************/
/*CQ861259: PDL - asset download stuck at 0% ..*/
void ActionHttpUpdateEthernetDhcpStatus(
        IP_PL_ETHERNET_DHCP_STATUS_UPDATE *ether_dhcp_status)
{
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    UpdateEthernetDhcpStatus(ether_dhcp_status->dhcp_status, ether_dhcp_status->if_type);
#else
    UpdateEthernetDhcpStatus(ether_dhcp_status->dhcp_status);
#endif
}

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_USB_ETHERNET_SUtrecksockePPORT_FOR_CDI)
/******************************************************************************
 *
 *  Function Name : ActionHttpUpdatePnPDeviceCarrierStatus
 *  Description   : Takes action on carrier status
 *  Parameters    : payload[IN]- ptr to HTTP_PL_PNP_DEVICE_CARRIER_STATUS
 *
 *
 * Returns        : NONE
 ******************************************************************************/
void ActionHttpUpdatePnPDeviceCarrierStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload)
{
    USHORT ret_value = NOT_OK;
    IP_INTERFACE_USED currentIpInterface;
    HTTP_COMM_LINK_PARAM comm_link;

    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "ActionHttpUpdatePnPDeviceCarrierStatus",
                "NW_Device_Carrier_Status : %s Interface_Name: %s ",
                (payload->carrier_status==0)?"DETECTED":"NOT_DETECTED",
                payload->iface_name));

    /* Get Current IP Interface in USE */
    GetCurrentInterfaceUsed(&currentIpInterface);

    if((payload != NULL) &&
            ((NONE == currentIpInterface) ||
             (USB_ETHERNET == currentIpInterface)))
    {
        /* comm link status to be sent to OFS TASK..
           client_id set to NULL to inform all the client */
        comm_link.client_id = NULL;
        comm_link.ip_iface  = IP_IF_ETHERNET;
        comm_link.conn_status = MODEM_NOT_CONNECTED;

        /* take action based on device carrier status */
        ret_value = HandlePnPDeviceCarrierStatus(payload->carrier_status, payload->iface_name);

        if((ret_value == OK) &&
                (payload->carrier_status == NW_DEV_CARRIER_DETECTED))
        {
            comm_link.conn_status = MODEM_IS_CONNECTED;
        }


        /* comm link status to OFS Task */
        ActionCommLinkStatus(&comm_link);
    }
}
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI  || ENABLE_JUNGO_USB_SUPPORT */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
/******************************************************************************
 *
 *  Function Name : ActionHttpUpdatePnPNetworkDevice
 *  Description   : Take action on pnp device plug-in / plug-out
 *  Parameters    : pnpDevInfo[IN] - ptr to payload
 *
 *
 * Returns        : NONE
 ******************************************************************************/
void ActionHttpUpdatePnPNetworkDevice(IP_PL_PNP_DEVICE_INFO *pnpDevInfo)
{
    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionHttpUpdatePnPNetworkDevice", 
                "device subtype = %d, device name = %s, pnp_event = %d", pnpDevInfo->sub_device_type, pnpDevInfo->device_name, pnpDevInfo->pnp_event));

    if(pnpDevInfo != NULL)
    {
        switch(pnpDevInfo->sub_device_type)
        {
            case PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM:
            case PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ECM:
            {
                UpdateUSBCDCECMDeviceStatus(pnpDevInfo);
            }
            break;

            case PNP_SUB_DEV_TYPE_USB_CDC_GSM_ACM:
            case PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ACM:
            {
                UpdateUSBCDCACMDeviceStatus(pnpDevInfo);
            }
            break;

            case PNP_SUB_DEV_TYPE_ETHERNET:
            {
                UpdateEthernetDeviceStatus(pnpDevInfo);
            }
            break;

            case PNP_SUB_DEV_TYPE_WIFI:
            {
                StorePnPNetworkDeviceInfo(pnpDevInfo);
            }
            break;

            default:
                HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ActionHttpUpdatePnPNetworkDevice",
                            "This SUB_DEVICE_TYPE %d is not supported",pnpDevInfo->sub_device_type));
                break;
        }
    }
}
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI  || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/

/******************************************************************************
 *
 *  Function Name : ActionHttpOpen
 *  Description   : open dial-up communication link, result is reported to the
 *                  OFS task
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHttpOpen(HTTP_PL_OPEN_COMM_LINK *payload)
{
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

    HTTP_COMM_LINK_PARAM    comm_link;
    IP_IF_INFO              ip_if_info;

    comm_link.client_id = payload->client_id;
    comm_link.ip_iface  = IP_IF_INVALID;
    if (IpIfaceDial() == OK)
    {
        comm_link.conn_status   = MODEM_IS_CONNECTED;
        if (IpIfaceInfo(&ip_if_info) == OK)
        {
            comm_link.ip_iface  = ip_if_info.ifType;
        }
    }
    else
    {
        comm_link.conn_status   = (MODEM_CONNECTION)MODEM_CONNECT_ERROR;
    }


    ActionCommLinkStatus(&comm_link);
#endif    
}


/******************************************************************************
 *
 *  Function Name : ActionHttpOpenEx
 *  Description   : open dial-up communication link, result is reported to the
 *                  OFS task
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHttpOpenEx(HTTP_PL_OPEN_COMM_LINK *conn)
{
    HTTP_COMM_LINK_PARAM    comm_link;

    comm_link.client_id = conn->client_id;
    comm_link.ip_iface  = conn->if_type;

    if (IpIfaceDialEx(conn->if_type) == OK)
    {
        comm_link.conn_status   = MODEM_IS_CONNECTED;
    }
    else
    {
        comm_link.conn_status   = (MODEM_CONNECTION)MODEM_CONNECT_ERROR;
    }

    ActionCommLinkStatus(&comm_link);
}

/******************************************************************************
 *
 *  Function Name : ActionHttpClose
 *  Description   : close dial-up communication link, result is reported to the
 *                  OFS task
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHttpClose(HTTP_PL_CLOSE_COMM_LINK *payload)
{
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    HTTP_COMM_LINK_PARAM    comm_link;
    IP_IF_INFO              ip_if_info;

    // assumed Ethernet only for this US
    IP_IF_TYPE   ifType = IP_IF_ETHERNET;

    comm_link.client_id = payload->client_id;
    comm_link.ip_iface  = IP_IF_INVALID;


    if (IpIfaceInfo(&ip_if_info,ifType) == OK)
    {
        comm_link.ip_iface  = ip_if_info.ifType;
    }

    if (IpIfaceHangUp(ifType) == OK)
    {
        comm_link.conn_status   = MODEM_NOT_CONNECTED;
    }
    else
    {
        comm_link.conn_status   = (MODEM_CONNECTION)MODEM_DISCONNECT_ERROR;
    }

    ActionCommLinkStatus(&comm_link);
#else
    HTTP_COMM_LINK_PARAM    comm_link;
    IP_IF_INFO              ip_if_info;

    comm_link.client_id = payload->client_id;
    comm_link.ip_iface  = IP_IF_INVALID;

    if (IpIfaceInfo(&ip_if_info) == OK)
    {
        comm_link.ip_iface  = ip_if_info.ifType;
    }

    if (IpIfaceHangUp() == OK)
    {
        comm_link.conn_status   = MODEM_NOT_CONNECTED;
    }
    else
    {
        comm_link.conn_status   = (MODEM_CONNECTION)MODEM_DISCONNECT_ERROR;
    }

    ActionCommLinkStatus(&comm_link);
#endif    
}

/* ULive01481039 */
/******************************************************************************
 *
 *  Function Name : ActionCommLinkConnected
 *  Description   : Once IP is acquired inform OFS
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCommLinkConnected(void)
{
    HTTP_COMM_LINK_PARAM    comm_link;

    comm_link.client_id = NULL;
    comm_link.ip_iface = IP_IF_ETHERNET;
    comm_link.conn_status   = MODEM_IS_CONNECTED;

    /* Inform OFS of Link Connection */
    ActionCommLinkStatus(&comm_link);
}

/* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
/******************************************************************************
 *
 *  Function Name : StorePnPNetworkDeviceInfo
 *  Description   : Store pnp network device info
 *
 *  Input Params  : pnp_network_dev_info[IN] - PNP Network device details
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
void StorePnPNetworkDeviceInfo(IP_PL_PNP_DEVICE_INFO * pnp_dev_info)
{
    PNP_NETWORK_DEVICE_INFO pnp_network_dev_info;

    memset((void *)pnp_network_dev_info.device_name, 0, MAX_DEVICE_NAME_LEN);

    memcpy((void *)pnp_network_dev_info.device_name, (void *)pnp_dev_info->device_name, sizeof(pnp_dev_info->device_name));

    pnp_network_dev_info.pnp_event = pnp_dev_info->pnp_event;
    pnp_network_dev_info.device_type = pnp_dev_info->device_type;
    pnp_network_dev_info.sub_device_type = pnp_dev_info->sub_device_type;

    if(PNP_NW_DEV_PLUGGED == pnp_dev_info->pnp_event)
    {
        PnPNetworkDevice_SetInfo(pnp_network_dev_info);
    }
    else if (PNP_NW_DEV_UNPLUGGED == pnp_dev_info->pnp_event)
    {
        PnPNetworkDevice_ResetInfo(pnp_network_dev_info.sub_device_type);
    }
}
/******************************************************************************
 *
 *  Function Name : UpdateUSBCDCECMDeviceStatus
 *  Description   : Take action on USB CDC ECM device plug-in / plug-out
 *
 *  Input Params  : pnp_network_dev_info[IN] - PNP Network device details
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
void UpdateUSBCDCECMDeviceStatus(IP_PL_PNP_DEVICE_INFO * pnp_dev_info)
{
    StorePnPNetworkDeviceInfo(pnp_dev_info);
}
/******************************************************************************
 *
 *  Function Name : UpdateUSBCDCACMDeviceStatus
 *  Description   : Take action on USB CDC ACM device plug-in / plug-out
 *
 *  Input Params  : pnp_network_dev_info[IN] - PNP Network device details
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
void UpdateUSBCDCACMDeviceStatus(IP_PL_PNP_DEVICE_INFO * pnp_dev_info)
{
    STATUS ret = NOT_OK;

    StorePnPNetworkDeviceInfo(pnp_dev_info);

    switch(pnp_dev_info->pnp_event)
    {
        case PNP_NW_DEV_PLUGGED:
            {
                /* Nothing to handle it here.
                 * After applying priority, selected device name is updated
                 * while configuration.
                 */
            }
            break;

        case PNP_NW_DEV_UNPLUGGED:
            {
                /* If the detached device is active, close the connection */
                ret = PnPNetworkDevice_CheckAndCloseDongle(pnp_dev_info);
                if (OK != ret)
                {
                    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"PnPNetworkDevice_CheckAndCloseDongle",
                               "IpIfaceHangUp Detach handling function failed "));
                }
            }
            break;

        default:
            break;
    }
}
/******************************************************************************
 *
 *  Function Name : UpdateEthernetDeviceStatus
 *  Description   : Take action on Ethernet device plug-in / plug-out
 *
 *  Input Params  : pnp_network_dev_info[IN] - PNP Network device details
 *  Output Params : NONE
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
void UpdateEthernetDeviceStatus(IP_PL_PNP_DEVICE_INFO * pnp_dev_info)
{
#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
    IP_INTERFACE_USED currentIpInterface;    
#else
    IP_IF_INFO              ip_if_info;
    HTTP_COMM_LINK_PARAM    comm_link;
#endif

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
    {
        /* Get Current IP Interface in USE */
        GetCurrentInterfaceUsed(&currentIpInterface);

        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ActionHttpUpdatePnPNetworkDevice",
                    "PNP_Device:  %s  current_interface_in_use : %d DevInterfaceName: %s !!! Configure USB DEVICE",
                    (pnp_dev_info->pnp_event==0)?"PLUGGED-IN":"PLUGGED-OUT",
                    currentIpInterface, pnp_dev_info->device_name));

        if((NONE == currentIpInterface) ||
                (USB_ETHERNET == currentIpInterface))
        {
            /* Store pnp nw device info in memory to access later(to configur the dev late )
               incase ethernet configuration fails */
            StorePnPNetworkDeviceInfo(pnp_dev_info);

            /* check for condtion
               whether ethernet was configured before but failed or USB_ETHERNET interface already in USE*/
            if(((currentIpInterface == NONE)  &&
                        (IsEthernetInterfaceConfigured() == TRUE)) ||
                    (currentIpInterface == USB_ETHERNET))
            {
                switch(pnp_dev_info->pnp_event)
                {
                    case PNP_NW_DEV_PLUGGED:
                        {
                            HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                        "ActionHttpUpdatePnPNetworkDevice",
                                        "USB_EVENT_PLUGGED Recevied !!! Configure USB DEVICE"));

                            IpPnPNetworkDeviceConfig(pnp_dev_info->device_name);
#ifdef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT							
                            UpdateUsbCdcInfo(pnp_dev_info->device_name);
#endif							
                        }
                        break;

                    case PNP_NW_DEV_UNPLUGGED:
                        {
                            HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                        "ActionHttpUpdatePnPNetworkDevice",
                                        "USB_EVENT_UNPLUGGED Recvd !!! Stop monitoring of USB DEVICE"));

                            IpPnPNetworkDeviceHangUp(TRUE,pnp_dev_info->device_name);
                            SetCurrentInterfaceUsed(NONE);
                        }
                        break;

                    default:
                        break;
                }
            }
            else
            {
                HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ActionHttpUpdatePnPNetworkDevice",
                            "USB Device plugged Before return path is configured "));
            }
        }
        else
        {
            HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "ActionHttpUpdatePnPNetworkDevice",
                        "ETHERNET IS CONFIGURED"));
        }
    }
#else /* ENABLE_JUNGO_USB_SUPPORT */
    {
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    // need to revisit for EWC wifi impln
        StorePnPNetworkDeviceInfo(pnp_dev_info);

        comm_link.client_id = NULL;
        comm_link.ip_iface  = IP_IF_ETHERNET;

        if(PNP_NW_DEV_UNPLUGGED == pnp_dev_info->pnp_event)
        {
            /* Check whether the current interface used is ETHERNET or not */
            ip_if_info.ifType   = 0xFF;
            IpIfaceInfo(&ip_if_info);
            /* Check whether the current interface used is ETHERNET */
            if (ip_if_info.ifType == IP_IF_ETHERNET)
            {
                /* Close the ethernet as ethernet cable is unplugged */
                (void)IpIfaceHangUp();

                SetInterfaceFailed();
            }

            comm_link.conn_status   = MODEM_NOT_CONNECTED;
            /* Inform OFS of link disconnection */
            ActionCommLinkStatus(&comm_link);
        }
        else if(PNP_NW_DEV_PLUGGED == pnp_dev_info->pnp_event)
        {
            /* Try Ethernet only if no other interface is running.
               If some other interface is running, then when it is done,
               it will call CloseConnection() and then Ethernet which will be the
               preferred interface then, would be called.
             */
            if(TRUE == InterfaceFailed())
            {
                IP_NETWK_IFACE ether_cfg;

                if(OK == IpIfaceGetConfig(IP_IF_ETHERNET, &ether_cfg))
                {
                    /* ULive01481039 */
                    if(OK == IpIfaceConfig(&ether_cfg))
                    {
            comm_link.conn_status   = MODEM_IS_CONNECTED;
            /* Inform OFS of Link Connection */
            ActionCommLinkStatus(&comm_link);
                    }
                }
            }
            else
            {
                comm_link.conn_status   = MODEM_IS_CONNECTED;
                /* Inform OFS of Link Connection */
                ActionCommLinkStatus(&comm_link);
            }
        }
#endif        
    }
#endif
}
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */

