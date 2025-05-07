/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.1
*  Task/Module Name    :  cable modem diagnostics
*  File Name           :  Ethdiags.c
*  Author              :  Alex J
*
*  Description         :  Ethernet diagnostics functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   May 29 2007 16:26:24  $
*
******************************************************************************/
/* Newly Added  from CORE 3.1 */
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdicable.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"

#ifdef OCT_USED
#include "apiprov.h"
#endif /* OCT_USED */
#include "apirtc.h"

/* Intermodule includes */
#include "ipevent.h"
#include "coretask.h"
#include "ip_util.h"
#include "rtc.h"
#include "svmdiags.h"
#include "in_modem.h"
#include "coredbg.h"
#include "dbm_if.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "core_cfg.h"
#ifdef OCT_USED
#include "provmgr.h"
#include "oct_nq.h"
#endif /* OCT_USED */

/* Intramodule includes */
#include "trdebug.h"
#include "trapi.h"
#include "trmib2.h"
#include "trconcpt.h"
#include "trintapi.h"
#include "ethdiags.h"
#include "netutils.h"
#include "network_dev.h"


#define LOOPBACK_PLUS_ONE_REAL_IF 2
#ifdef REMOTE_PANORAMA
#define CLOCK_TICKS_PER_SEC     (100UL)
#endif /* REMOTE_PANORAMA */
/* CQ897849*/
#define HIGH_BIT_MASK_VALUE (0x00000080UL)



#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define MAX_IFACE MAX_NUM_COEXISTING_INTERFACES
#else
#define MAX_IFACE MAX_NW_DEVICES
#endif

static NETWORK_PARAMETERS manual_ip_settings[MAX_IFACE];

STATUS SetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type);
STATUS GetNetworkParameters(NETWORK_PARAMETERS *net_params, NW_DEV_TYPE nw_dev_type);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern IP_IF_TYPE ConvertNWDevTypeToIFType (NW_DEV_TYPE nw_dev_type);
#endif
extern LONG EthernetGetPhyAddr(ttUserInterface if_handle, BYTE TM_FAR *   phy_addr);
extern int dnsGetServer(ULONG *address, USHORT indx);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern STATUS OpenNetworkInterface(BOOLEAN dhcp_enable, NW_DEV_TYPE nw_dev_type);
extern STATUS CloseNetworkInterface(BOOLEAN forced_close, NW_DEV_TYPE nw_dev_type);
#else
extern STATUS OpenEthernet(BOOLEAN dhcp_enable);
extern STATUS CloseEthernet(BOOLEAN forced_close);
#endif

extern int getNumberOfDnsServer(void);
BOOLEAN IsNetworkParametersValid(NETWORK_PARAMETERS net_params, STATUS *ret_status);
static BOOLEAN IsNetworkParametersEmpty(NETWORK_PARAMETERS net_params);
/* CQ897849*/
static BOOLEAN IsSubnetMaskValid(ULONG subnet_mask);


/*******************************************************************************
 *
 *  Function Name : IPDiagnosticsHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnostics(), COREGetDiagnostics() call
 *                  The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter    - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS EthernetIPDiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                                 DIAGNOSTIC_PARAMETER *diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;

    /*
      Although we update the mac address while initializing ethernet, if this call is used before
      Ethernet initiazation this would fail and return 00:00:00:00:00:00 as mac address which is wrong
      This could be handled well in Network wrapper itself
    */

    switch (diagnostic_type)
    {
        case STB_MAC_ADDRESS:
        {
            diag_ret_status = HANDLED_ERROR;

            if(EthernetGetPhyAddr(NULL,(BYTE TM_FAR*)diagnostic_parameter->mac_address) == TM_DEV_OKAY)
            {
                diag_ret_status = HANDLED_OK;
            }
        }
        break;

        default :
        break;
    }

    return diag_ret_status;
}

/*******************************************************************************
 *
 *  Function Name : NetworkInfoDiagHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnostics(), COREGetDiagnostics() call
 *                  The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS EthernetNetworkInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                                   DIAGNOSTIC_PARAMETER *diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
    ttUserInterface     ethernet_if_handle;
    ttUserBtEntryPtr    boot_entry;
    ttIgmpEntryPtr      igmpEntryPtr;
    ttDeviceEntryPtr    devEntryPtr;
    ttUserIpAddress     ip_address;
    int                 length_ptr;
    USHORT              loop;
    long                *counter;
    NU_IP_STATUS        ip_status;

    do
    {
        ethernet_if_handle = (ttUserInterface)GetEthernetIfHandle();
        if (NULL == ethernet_if_handle)
        {
            break;
        }

        switch (diagnostic_type)
        {
            /* These diagnostics are from the Core IP stack not the cable modem */
            case STB_NI_IP_ADDRESS :
            {
                diag_ret_status = HANDLED_ERROR;
                if( tfGetIpAddress(ethernet_if_handle, &ip_address, 0) == TM_ENOERROR )
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = ip_address;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_SUB_NET_MASK :
            {
                diag_ret_status = HANDLED_ERROR;
                if( tfGetNetMask(ethernet_if_handle, &ip_address, 0) == TM_ENOERROR)
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = ip_address;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_DEFAULT_GATEWAY :
            {
                diag_ret_status = HANDLED_ERROR;
                if(tfGetDefaultGateway(&ip_address) == TM_ENOERROR)
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = ip_address;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_DNS_SERVER_ADDR_COUNT:
            {
                diag_ret_status = HANDLED_OK;
                diagnostic_parameter->dns_addr_count = getNumberOfDnsServer();
            }
            break;

            case STB_NI_DNS_SERVER_TABLE :
            {
				diag_ret_status = HANDLED_ERROR;

				/*ULive01262958-CLONE of 1152486: [PTM]DNS Server IP is shown
				even when ethernet is not connected to the STB*/
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT //  This fucntion is used for diagnotics. Handling diagnostics in future phase of EWC impln so commenting out temporarily for compilation
				if(GetEthernetInterfaceStatus())
				{
					if((diagnostic_parameter->ipTable.instance >= 0) &&
					(diagnostic_parameter->ipTable.instance <= 1) &&
					(OK == dnsGetServer(&ip_address,diagnostic_parameter->ipTable.instance)))
					{
						diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
						diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = ip_address;
						diag_ret_status = HANDLED_OK;
					}
				}
#endif
            }
            break;

            case STB_NI_DHCP_SERVER :
            {
                diag_ret_status = HANDLED_ERROR;
                boot_entry = tfConfGetBootEntry(ethernet_if_handle, 0);

                if(NULL != boot_entry)
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = boot_entry->btuDhcpServerId;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

#ifdef REMOTE_PANORAMA
            case STB_NI_LAN_UP_TIME :
            {
                diag_ret_status = HANDLED_ERROR;

                boot_entry = tfConfGetBootEntry(ethernet_if_handle, 0);

                if(NULL != boot_entry)
                {
                    diagnostic_parameter->lan_up_time_in_secs= (boot_entry->btuLanUpTime > 0 ) ? ((OSTimeGet() - boot_entry->btuLanUpTime)/CLOCK_TICKS_PER_SEC) : 0;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;
#endif /* REMOTE_PANORAMA */

            case STB_IP_CONNECTION_STATUS:
            {
                if(OK == NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &ip_status))
                {
                    switch(ip_status)
                    {
                        case NU_IP_STATUS_UNKNOWN:
                            diagnostic_parameter->ip_status = IP_STATUS_UNKNOWN;
                            break;
                        case NU_IP_EV_IPADDR_OK:
                         /*lint -fallthrough*/
                        case NU_IP_EV_IPADDR_NEW_IP:
                         /*lint -fallthrough*/
                        case NU_IP_EV_IPADDR_RENEWED:
                         /*lint -fallthrough*/
                        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
                         /*lint -fallthrough*/
                        case NU_IP_EV_IPADDR_ACQUIRED:
                            diagnostic_parameter->ip_status = IP_STATUS_SUCCESS;
                        break;
                        case NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS:
                            diagnostic_parameter->ip_status = IP_STATUS_ACQUIRING;
                        break;
                        default:
                            diagnostic_parameter->ip_status = IP_STATUS_FAILED;
                        break;
                    }
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;
            /*
            Although CDI boxes uses treck with DHCP, but the ip stack is maintained by Linux.
            So we cannot get this data from treck stack
            */
#ifndef TRECK_DHCP_CLIENT_CDI

            case STB_NI_UNI_TX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;

                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFOUTUCASTPKTS, &length_ptr);

                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }

            }
            break;

            case STB_NI_UNI_RX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;

                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFINUCASTPKTS, &length_ptr);

                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }

            }
            break;

            case STB_NI_MCAST_TX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;
                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFOUTNUCASTPKTS, &length_ptr);
                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_MCAST_RX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;
                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFINNUCASTPKTS, &length_ptr);
                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_MCAST_TABLE :
            {
                diag_ret_status = HANDLED_ERROR;
                if(NULL != (devEntryPtr = (ttDeviceEntryPtr)GetEthernetIfHandle()))
                {
                    loop = 0;
                    igmpEntryPtr = devEntryPtr->devIgmpPtr;
                    while (igmpEntryPtr != NULL)
                    {
                        if(loop == diagnostic_parameter->ipTable.instance)
                        {
                            diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
                            diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = igmpEntryPtr->igmpHostGroup;
                            diag_ret_status = HANDLED_OK;
                            break;
                        }
                        igmpEntryPtr = igmpEntryPtr->igmpNextPtr;
                        loop++;
                    }

                }
            }
            break;
#endif /* TRECK_DHCP_CLIENT_CDI */

            default:
            {
                diag_ret_status = NOT_HANDLED;
            }
            break;
        }
    }while(FALSE);

    return(diag_ret_status);
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : EthernetNetworkInfoDiagHandlerEx
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnosticParameterEx() call.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *                : nw_dev_type     - The Network Device Type
 *
 *  Changes       : diagnostic_parameter - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS EthernetNetworkInfoDiagHandlerEx(DIAGNOSTIC_TYPE diagnostic_type,
                                                   DIAGNOSTIC_PARAMETER *diagnostic_parameter,NW_DEV_TYPE nw_dev_type)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
    ttUserInterface     ethernet_if_handle;
    ttUserBtEntryPtr    boot_entry;
    ttIgmpEntryPtr      igmpEntryPtr;
    ttDeviceEntryPtr    devEntryPtr;
    ttUserIpAddress     ip_address;
    int                 length_ptr;
    USHORT              loop;
    long                *counter;
    NU_IP_STATUS        ip_status;
    UBYTE               index;


    do
    {
        ethernet_if_handle = (ttUserInterface)GetEthernetIfHandle(nw_dev_type);
        if (NULL == ethernet_if_handle)
        {
            break;
        }

        switch (diagnostic_type)
        {
            /* These diagnostics are from the Core IP stack not the cable modem */
            case STB_IP_ADDRESS_COUNT:
            case STB_DHCP_ADDRESS_COUNT:
            {
                diagnostic_parameter->ip_address_count.num_ip_address= 1;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_NI_IP_ADDRESS:
            case STB_INDEXED_IP_ADDRESS:
            {
                diag_ret_status = HANDLED_ERROR;
                if( tfGetIpAddress(ethernet_if_handle, &ip_address, 0) == TM_ENOERROR )
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = ip_address;
                    diagnostic_parameter->indexed_ip_address.ip_address.type= (UBYTE)IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->indexed_ip_address.ip_address.address.IPv4_Address= (ULONG)ip_address;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_MAC_ADDRESS:
            {
                 diag_ret_status = HANDLED_ERROR;
                 if(EthernetGetPhyAddr(ethernet_if_handle,(BYTE TM_FAR*)diagnostic_parameter->mac_address) == TM_DEV_OKAY)
                 {
                     diag_ret_status = HANDLED_OK;
                 }
            }
            break;

            case STB_NI_SUB_NET_MASK:
            {
                diag_ret_status = HANDLED_ERROR;
                if( tfGetNetMask(ethernet_if_handle, &ip_address, 0) == TM_ENOERROR)
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = ip_address;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_DEFAULT_GATEWAY:
            {
                diag_ret_status = HANDLED_ERROR;
                if(GetDefaultGateway(&ip_address,nw_dev_type) == OK)
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = ip_address;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_DNS_SERVER_ADDR_COUNT:
            case STB_DNS_ADDRESS_COUNT:
            {
                diag_ret_status = HANDLED_OK;
                diagnostic_parameter->ip_address_count.num_ip_address = (UBYTE)2;
            }
            break;

            case STB_NI_DNS_SERVER_TABLE:
            case STB_INDEXED_DNS_ADDRESS:
            {
                diag_ret_status = HANDLED_ERROR;
                /*ULive01262958-CLONE of 1152486: [PTM]DNS Server IP is shown
                even when ethernet is not connected to the STB*/
                if(GetInterfaceStatus(nw_dev_type))
                {
                    if(((int)diagnostic_parameter->indexed_ip_address.index >= 0) && ((int)diagnostic_parameter->indexed_ip_address.index <= 1))
                    {
                        /* Get the start index from DNS server array based on NW_DEV_TYPE and add it to the index queried from application */
                        index = getDNSStartIndexFromNwDevType(nw_dev_type);
                        index = index + diagnostic_parameter->indexed_ip_address.index;

                       if (OK == dnsGetServer(&ip_address,(USHORT)index))
                       {
                            diagnostic_parameter->indexed_ip_address.ip_address.type= (UBYTE)IPV4_ADDRESS_TYPE;
                            diagnostic_parameter->indexed_ip_address.ip_address.address.IPv4_Address= (ULONG)ip_address;
		            diag_ret_status = HANDLED_OK;
		       }
                    }
                }

            }
            break;

            case STB_NI_DHCP_SERVER:
            case STB_INDEXED_DHCP_ADDRESS:
            {
                diag_ret_status = HANDLED_ERROR;
                boot_entry = tfConfGetBootEntry(ethernet_if_handle, 0);

                if(NULL != boot_entry)
                {
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->ip_address.address.IPv4_Address = boot_entry->btuDhcpServerId;
					diagnostic_parameter->indexed_ip_address.ip_address.type= (UBYTE)IPV4_ADDRESS_TYPE;
					diagnostic_parameter->indexed_ip_address.ip_address.address.IPv4_Address= (ULONG)boot_entry->btuDhcpServerId;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            default:
            {
                diag_ret_status = NOT_HANDLED;
            }
            break;
        }
    }while(FALSE);


    return(diag_ret_status);
}
#endif

/******************************************************************************
 *
 *  Function Name : IsNetworkParametersEmpty
 *  Description   : Checks whether the ip setting parameters are empty.
 *  Input Params  : NETWORK_PARAMETERS net_params
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN IsNetworkParametersEmpty(NETWORK_PARAMETERS net_params)
{
    BOOLEAN ret = FALSE;

    /*ULive01103739*/
    if((strcmp((char *)net_params.stb_ip_address, "") == OK) &&
       (strcmp((char *)net_params.stb_subnet_mask, "") == OK) &&
       (strcmp((char *)net_params.stb_gateway_address, "") == OK) &&
       (strcmp((char *)net_params.stb_dns_server1, "") == OK))
    {
        ret = TRUE;
    }

    return ret;
}
/******************************************************************************
 *
 *  Function Name : IsSubnetMaskValid
 *  Description   : Checks whether the subnet mask is valid or not.
 *                  A valid subnet mask starts with 1 and always ends with 0 with the trailing few bits all 0's
 *                  Eg: 11111111.11111111.11111111.11110000 is a valid subnet mask
 *                      where as anything like 00000000.00000000.11111111.00000000 or 11111111.11111111.11111111.00001111 are invalid
 *  Input Params  : subnet_mask in network byte order (BIG ENDIAN format)
 *                  Eg: if subnet mask is 255.255.255.252 then input would be 0Xfdffffff
 *  Returns       : TRUE - If a valid subnet mask
 *                  FALSE - If invalid subnet mask
 * CQ897849
 ******************************************************************************/
static BOOLEAN IsSubnetMaskValid(ULONG subnet_mask)
{
    STATUS status = TRUE;
    ULONG mask = HIGH_BIT_MASK_VALUE;
    UBYTE count = 4; /* No. of octets in an IP address */
    BOOLEAN flag  = (BOOLEAN)FALSE;

    for(;count>0;count--)
    {
        mask = HIGH_BIT_MASK_VALUE;

        while(mask)
        {
            if(subnet_mask & mask)
            {
                if(flag)
                {
                    status = FALSE; /* set status as FALSE if previously a 0 was encountered */
                    break;
                }
                mask = mask>>1;
            }
            else
            {
                flag = (BOOLEAN)TRUE; /* Mark flag as true if we encounter a 0*/
                mask = mask>>1;
            }
        }
        if(FALSE == status)
        {
            break;
        }
        subnet_mask = subnet_mask>>8;
    }

    return (BOOLEAN)status;
}

/******************************************************************************
 *
 *  Function Name : IsNetworkParametersValid
 *  Description   : Checks whether the ip parameters are valid
 *                  or Invalid for the input
 *  Input Params  : NETWORK_PARAMETERS net_params,
 *  Out Params : STATUS *ret_val
 *  Returns       : TRUE(If Network parameter is valid)/FALSE(If Network
 *                          parameter is invalid)
 *
 ******************************************************************************/
BOOLEAN IsNetworkParametersValid(NETWORK_PARAMETERS net_params, STATUS *ret_val)
{
    /* CQ897849*/
    BOOLEAN ret_status = (BOOLEAN)TRUE;
    ULONG ip_address = 0, subnet_mask = 0, gateway_ip = 0;

    /*ULive01103739*/
    ip_address = inet_addr((char TM_FAR *)net_params.stb_ip_address);
    subnet_mask = inet_addr((char TM_FAR *)net_params.stb_subnet_mask);
    gateway_ip = inet_addr((char TM_FAR *)net_params.stb_gateway_address);

    do{
        /*ULive01103739-Not able to navigate through pdl after done some changes in ip setting*/
        if((IsNetworkParametersEmpty(net_params)))
        {
            *ret_val = ERR_NO_NETWORK_PARAMETERS;
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       " Network parameter Empty"));
            break;
        }
        if(tm_ip_is_multicast(ip_address))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_IP_ADDRESS;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       " ip is multicast returning false"));
            break;
        }
        if(tm_ip_is_loop_back(ip_address))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_IP_ADDRESS;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ip is loopback address returning false"));
            break;
        }
        if(tm_ip_match(gateway_ip,ip_address))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_IP_ADDRESS;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ip is equal to gateway ip address returning false"));
            break;
        }
        /* CQ897849*/
        /* We were not checking for invalid subnet masks like 255.255.255.247
           255.255.251.0 etc so added an extra check */
        if((tm_ip_netmask_invalid(subnet_mask,1)) ||
            (IsSubnetMaskValid(subnet_mask) == (BOOLEAN)FALSE))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_SUBNET_MASK;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "invalid subnetmask ip address returning false"));
            break;
        }
        /* CQ897849 : We should not allow host ip address which will be equal
           to the network identifier i.e all zero's in  host part of the IP address
           Eg : IP address : 10.201.64.0
                Subnet mask : 255.255.255.0
           Two ip addresses with all host bits zero or all host bits ones cannot be used for
           any host
        */
        if(!tm_ip_is_host(ip_address, subnet_mask))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_IP_ADDRESS;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       " ip is not a host address "));
            break;
        }
        if(tm_ip_is_broadcast(ip_address,subnet_mask))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_IP_ADDRESS;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ip Broadcast address returning false"));
            break;
        }
        if(tm_ip_is_multicast(gateway_ip))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_GATEWAY;
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "gateway is multicast address returning false"));
            break;
        }
        if(tm_ip_is_broadcast(gateway_ip,subnet_mask))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_GATEWAY;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "gateway ip address is broadcast returning false"));
            break;
        }
        if(tm_ip_is_net_0(ip_address))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_IP_ADDRESS;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ipaddress is of type subnet mask returning false"));
            break;
        }
        if(!tm_ip_net_match(ip_address,gateway_ip,subnet_mask))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_GATEWAY;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "gateway is not in single hop returning false"));
            break;
        }
        if(tm_ip_is_loop_back(gateway_ip))
        {
            ret_status = (BOOLEAN)FALSE;
            *ret_val = ERR_INVALID_GATEWAY;

            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "gateway is loopback address returning false"));
            break;
        }

       *ret_val = OK;
    }while(0);
#ifdef TRECK_DBG

    switch(*ret_val)
    {
        case OK:
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "OK"));
            break;
        case ERR_INVALID_GATEWAY:
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ERR_INVALID_GATEWAY"));
            break;
        case ERR_INVALID_IP_ADDRESS:
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ERR_INVALID_IP_ADDRESS"));
            break;
        case ERR_INVALID_SUBNET_MASK:
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ERR_INVALID_SUBNET_MASK"));
            break;
        default:
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNetworkParametersValid",
                       "ERR_UNKNOWN"));
            break;
    }
#endif

    TRECK_MSG((CORE_SEVERITY_EXIT,
               INS_FILE_LINE,
               "IsNetworkParametersValid",
               "Ethdiags.c,\t Exiting with ret_status = %s ",
               ret_status==(BOOLEAN)TRUE?"TRUE":"FALSE"));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : EmptyNetworkParameters
 *  Description   : Nullify all the Network parameters
 *  Input Params  : None
 *  Output Params : None
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void EmptyNetworkParameters()
{
    UBYTE intf_count;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    for ( intf_count = 0; intf_count < MAX_NUM_COEXISTING_INTERFACES; intf_count ++)
    {
        strcpy((char *)manual_ip_settings[intf_count].stb_ip_address, "");
        strcpy((char *)manual_ip_settings[intf_count].stb_subnet_mask, "");
        strcpy((char *)manual_ip_settings[intf_count].stb_gateway_address, "");
        strcpy((char *)manual_ip_settings[intf_count].stb_dns_server1, "");
        strcpy((char *)manual_ip_settings[intf_count].stb_dns_server2, "");
    }
#else
    intf_count = GetNWDevTypeFromInterfaceName();
    strcpy((char *)manual_ip_settings[intf_count].stb_ip_address, "");
    strcpy((char *)manual_ip_settings[intf_count].stb_subnet_mask, "");
    strcpy((char *)manual_ip_settings[intf_count].stb_gateway_address, "");
    strcpy((char *)manual_ip_settings[intf_count].stb_dns_server1, "");
    strcpy((char *)manual_ip_settings[intf_count].stb_dns_server2, "");
#endif
}

/******************************************************************************
 *
 *  Function Name : DHCPControlEnable
 *  Description   : This function disables or enables DHCP. In case of a disable
 *                  request this function will apply the static network parameters
 *                  set through the prior API call APISetNetworkParameters to the
 *                  TCP/IP stack. In case the static network parameters are not set
 *                  through a prior call to APISetNetworkParameters this function
 *                  will fail returning an error ERR_NO_NETWORK_PARAMETERS. In case
 *                  of an enable it will close and re-open the interface to acquire
 *                  the network parameters dynamically through DHCP.
 *  Input Params  : state - TRUE/FALSE
 *  Output Params :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS DHCPControlEnable(BOOLEAN state)
{
    STATUS ret = OK;
    OOB_CONFIG_PARAM oob_cfg_param;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    NW_DEV_TYPE nw_dev_type =  ETHERNET_DEV; //asssuming ETHERNET for now EWC impl phase 1
    IP_IF_TYPE ip_if_type = IP_IF_ETHERNET;
#endif

    /* CQ  959709 - to save static IP settings even when ethernet cable is not connected */
    /*ULive01103739-Not able to navigate through pdl after done some changes in ip setting*/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    CloseNetworkInterface(TRUE, nw_dev_type);
#else
    CloseEthernet(TRUE);
#endif
    /*
    I think this should be done before calling open ethernet so that next time
    when link status changes we can use the dhcp status from this use
    */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    oob_cfg_param.dhcp_enable[nw_dev_type] = state;
#else
    oob_cfg_param.dhcp_enable = state; /*This should be done here since open
                                    ethernet might fail if ethernet link is failing
                                    and next call should do what app has set*/
#endif

    if(state==TRUE)
    {
        SetOOBConfigParams((TAG)&oob_cfg_param);
    }

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    if(GetEthernetInterfaceStatus(ip_if_type))
#else
    if(GetEthernetInterfaceStatus())
#endif
    {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        if((ret = OpenNetworkInterface(state, nw_dev_type)) == OK)
#else
        if((ret = OpenEthernet(state)) == OK)
#endif
        {
            CoreGetOOBCfgParams(&oob_cfg_param);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    oob_cfg_param.dhcp_enable[nw_dev_type] = state;
#else
    oob_cfg_param.dhcp_enable = state;
#endif
            SetOOBConfigParams((TAG)&oob_cfg_param);
            if(state == TRUE)
            {
                EmptyNetworkParameters();
            }
        }
        else
        {
            ret = ERR_INTERFACE_NOT_OPEN;
        }
    }
    /* CQ  959709 - to save static IP settings even when ethernet cable is not connected */
    else
    {
        CoreGetOOBCfgParams(&oob_cfg_param);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    oob_cfg_param.dhcp_enable[nw_dev_type] = state;
#else
    oob_cfg_param.dhcp_enable = state;
#endif
        SetOOBConfigParams((TAG)&oob_cfg_param);

        TRECK_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "DHCPControlEnable",
                    "DHCP disabled ret = OK    ERR_INTERFACE_NOT_OPEN "));
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                        "DHCPControlEnable",
                        "Returning %d ",ret));

    return ret;
}


#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

/******************************************************************************
 *
 *  Function Name : DHCPControlEnableEx
 *  Description   : This function disables or enables DHCP. In case of a disable
 *                  request this function will apply the static network parameters
 *                  set through the prior API call APISetNetworkParameters to the
 *                  TCP/IP stack. In case the static network parameters are not set
 *                  through a prior call to APISetNetworkParameters this function
 *                  will fail returning an error ERR_NO_NETWORK_PARAMETERS. In case
 *                  of an enable it will close and re-open the interface to acquire
 *                  the network parameters dynamically through DHCP.
 *  Input Params  : state -            TRUE/FALSE
 *  Input Params  : nw_dev_type - ETHERNET_DEV/WIFI_DEV
 *  Output Params :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS DHCPControlEnableEx(BOOLEAN state, NW_DEV_TYPE nw_dev_type)
{
    STATUS ret = OK;
    OOB_CONFIG_PARAM oob_cfg_param;
    IP_IF_TYPE ip_if_type = ConvertNWDevTypeToIFType(nw_dev_type);

    /* CQ  959709 - to save static IP settings even when ethernet cable is not connected */
    /*ULive01103739-Not able to navigate through pdl after done some changes in ip setting*/
    CloseNetworkInterface(TRUE, nw_dev_type);

    /*
    I think this should be done before calling open ethernet so that next time
    when link status changes we can use the dhcp status from this use
    */
    if(state==TRUE)
    {
        CoreGetOOBCfgParams(&oob_cfg_param);
        oob_cfg_param.dhcp_enable[nw_dev_type] = state; /*This should be done here since open
                                    ethernet might fail if ethernet link is failing
                                    and next call should do what app has set*/
        SetOOBConfigParams((TAG)&oob_cfg_param);
    }

    if(GetEthernetInterfaceStatus(ip_if_type))
    {
        if((ret = OpenNetworkInterface(state, nw_dev_type)) == OK)
        {
            CoreGetOOBCfgParams(&oob_cfg_param);
            oob_cfg_param.dhcp_enable[nw_dev_type] = state;
            SetOOBConfigParams((TAG)&oob_cfg_param);
            if(state == TRUE)
            {
                EmptyNetworkParameters();
            }
        }
        else
        {
            ret = ERR_INTERFACE_NOT_OPEN;
        }
    }
    /* CQ  959709 - to save static IP settings even when ethernet cable is not connected */
    else
    {
        CoreGetOOBCfgParams(&oob_cfg_param);

        oob_cfg_param.dhcp_enable[nw_dev_type] = state;
        SetOOBConfigParams((TAG)&oob_cfg_param);

        TRECK_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "DHCPControlEnableEx",
                    "DHCP disabled ret = OK    ERR_INTERFACE_NOT_OPEN "));
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                        "DHCPControlEnableEx",
                        "Returning %d ",ret));

    return ret;
}
#endif

/******************************************************************************
 *
 *  Function Name : SetNetworkParameters
 *  Description   : This function allows the user to set the network parameters to be
 *                  applied when APIDHCPControlEnable is called.
 *  Input Params  : net_params - ip, gateway, subnet settings.
                    interface_type - The interface to apply the settings to.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type)
{
    STATUS status = OK;
    if( interface_type == IF_ETHERNET )
    {
        /*ULive01103739-Not able to navigate through pdl after done some changes in ip setting*/
        if((IsNetworkParametersValid(net_params, &status)))
        {
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
            strcpy((char *)manual_ip_settings[net_params.device_type].stb_ip_address, (char *)net_params.stb_ip_address);
            strcpy((char *)manual_ip_settings[net_params.device_type].stb_subnet_mask,(char *)net_params.stb_subnet_mask);
            strcpy((char *)manual_ip_settings[net_params.device_type].stb_gateway_address, (char *)net_params.stb_gateway_address);
            strcpy((char *)manual_ip_settings[net_params.device_type].stb_dns_server1, (char *)net_params.stb_dns_server1);
            strcpy((char *)manual_ip_settings[net_params.device_type].stb_dns_server2, (char *)net_params.stb_dns_server2);
#endif
        }
    }
    else
    {
        status = FEATURE_NOT_SUPPORTED_FOR_INTERFACE;
    }
    return status;
}
/******************************************************************************
 *
 *  Function Name : GetNetworkParameters
 *  Description   : This function allows the user to Get the network parameters to be
 *                  applied.
 *  Input Params  : net_params - ip, gateway, subnet settings.
                    interface_type - The interface to apply the settings to.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetNetworkParameters(NETWORK_PARAMETERS *net_params, NW_DEV_TYPE nw_dev_type)
{
    STATUS status = OK;

    if(nw_dev_type != INVALID_DEV)
    {
        strcpy((char *)net_params->stb_ip_address,(char *)manual_ip_settings[nw_dev_type].stb_ip_address);
        strcpy((char *)net_params->stb_subnet_mask,(char *)manual_ip_settings[nw_dev_type].stb_subnet_mask);
        strcpy((char *)net_params->stb_gateway_address,(char *)manual_ip_settings[nw_dev_type].stb_gateway_address);
        strcpy((char *)net_params->stb_dns_server1,(char *)manual_ip_settings[nw_dev_type].stb_dns_server1);
        strcpy((char *)net_params->stb_dns_server2,(char *)manual_ip_settings[nw_dev_type].stb_dns_server2);
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/******************************************************************************
 *
 *  Function Name : SetNetworkParametersEx
 *  Description   : This function allows the user to set the network parameters to be
 *                  applied when APIDHCPControlEnable is called.
 *  Input Params  : net_params - ip, gateway, subnet settings.
                    interface_type - The interface to apply the settings to.
                    nw_dev_type  - The Network Device Type to apply the settings to.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SetNetworkParametersEx(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type, NW_DEV_TYPE nw_dev_type)
{
    STATUS status = OK;

     if(!( (nw_dev_type == ETHERNET_DEV) ||(nw_dev_type == WIFI_DEV)))
     {
        status = FEATURE_NOT_SUPPORTED_FOR_INTERFACE;
        TRECK_MSG((CORE_SEVERITY_CRITICAL,
           INS_FILE_LINE,
           "SetNetworkParametersEx",
           "Not Supported NW Device Type \n"));
        return status;
     }

    /*  The manual_ip_settings has elements stored based on NW_DEV_TYPE index. The Ethernet type is stored at first element and Wifi is
    Stored at second element. In ethernet & wifi coexistence environment the nw_dev_type is used as index to retrieve the IP structure data */

    if((IsNetworkParametersValid(net_params, &status)))
    {
        strcpy((char *)manual_ip_settings[nw_dev_type].stb_ip_address, (char *)net_params.stb_ip_address);
        strcpy((char *)manual_ip_settings[nw_dev_type].stb_subnet_mask,(char *)net_params.stb_subnet_mask);
        strcpy((char *)manual_ip_settings[nw_dev_type].stb_gateway_address, (char *)net_params.stb_gateway_address);
        strcpy((char *)manual_ip_settings[nw_dev_type].stb_dns_server1, (char *)net_params.stb_dns_server1);
        strcpy((char *)manual_ip_settings[nw_dev_type].stb_dns_server2, (char *)net_params.stb_dns_server2);
    }
    return status;
}

#endif

/******************************************************************************
 *
 *  Function Name : IsMultiCastIPAddress
 *  Description   : Check if the ip address is multicast
 *  Input Params  : ip address
 *  Output Params : status  OK/ NOT_OK
 *
 ******************************************************************************/
BOOLEAN IsMultiCastIPAddress(BYTE *stb_ip_address)
{
    BOOLEAN ret_val = FALSE;
    ULONG ip_address;

    if(NULL != stb_ip_address)
    {
        ip_address =  inet_addr((char TM_FAR *)stb_ip_address);
        if(tm_ip_is_multicast(ip_address))
        {
            ret_val = TRUE;
            TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,"IsMultiCastIPAddress","ip is multicast"));
        }
    }
    return ret_val;
}

/******************************************************************************
 *
 *  Function Name : GetNWDevType
 *  Description   : Get the current NW interface device type
 *  Input Params  : none
 *  Output Params : device type
 *
 ******************************************************************************/

NW_DEV_TYPE GetNWDevType(void)
{
    NW_DEV_TYPE dev_type = INVALID_DEV;
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    dev_type = GetNWDevTypeFromInterfaceName();
#endif /*ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/
    return dev_type;
}


/******************************************************************************
 *
 *  Function Name : NetworkInterfaceReset
 *  Description   : Reset the network interface ( bring interface DOWN and UP)
 *  Input Params  : Interface to be reset
 *  Output Params : OK on success
 *
 ******************************************************************************/

STATUS NetworkInterfaceReset(UBYTE *iface_name)
{
    STATUS ret = OK;
    TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,"NetworkInterfaceReset","ENTRY"));
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

#ifdef ENABLE_DYNAMIC_RETURNPATH
    SetInterfaceSwitchingEnabled(FALSE);
#endif
    ret = NwInterfaceDown(iface_name);
    TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,"NetworkInterfaceReset","NwInterfaceDown ret = %d ",ret));
    ret = NwInterfaceUp(iface_name);
    TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,"NetworkInterfaceReset","NwInterfaceUp ret = %d ",ret));
#ifdef ENABLE_DYNAMIC_RETURNPATH
    SetInterfaceSwitchingEnabled(TRUE);
#endif

#endif
    TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,"NetworkInterfaceReset","EXIT ret = %d ",ret));
    return ret;
}
