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
*  Project Name        :  Core 4.0
*  Task/Module Name    :  Network Diagnostics for CDI projects
*  File Name           :  netdiags.c
*  Author              :  Susant R
*
*  Description         :  Network diagnostics functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifdef CDI
/* ANSI includes */
#include <string.h>

/* General ncludes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Netwrk Wrap includes */
#include "nwtype.h"


/* intermodule includes */
#ifdef ENABLE_IPV6_SUPPORT
/* We can supress warnings from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 */
/*lint -e830 -e38 -e830 -e452 -e578 -e132 -e652 -e40 -e148*/ 
#include <sys/socket.h>
#include <arpa/inet.h>
/*lint +e19 +e10 +e612 +e49 +e601 +e652 +e129 +e132 +e101 */
/*lint +e830 +e38 +e830 +e452 +e578 +e132 +e652 +e40 +e148*/
#else
#include "coresock.h"
#endif

#include "nwapi.h" /*CQ1279810*/
#include "coredbg.h"
#include "svmdiags.h"
#include "netdiags.h"
#include "ip_util.h"


/* Defines for the different interface types */
#define IF_CABLE_MODEM      "eth1"
#define IF_DEFAULT_ETH      "eth0"

/* Define for the maximum address array size */
#ifdef ENABLE_IPV6_SUPPORT
#define MAX_IP_ADDR_CNT     (5)
#define LINK_LOCAL_IDTY     "fe80"
#define MAX_IPADDRESS_SIZE 40
#else
#define MAX_IP_ADDR_CNT     (3)
#endif

static STATUS GetCableModemIfaceName(UBYTE *iface_name);

#ifndef TRECK_DHCP_CLIENT_CDI
#ifdef ENABLE_IPV6_SUPPORT
/*CQ 875334*/
static NW_UINT32_T GetFilterType(NW_UINT32_T ipaddr_type);
static NW_UINT16_T ValidateLinkLocalAddress(NW_IP_ADDR ip_addr);
#endif
#endif

#ifdef FEATURE_DEBUG_DIAGNOSTICS
#ifdef ENABLE_DYNAMIC_RETURNPATH
extern STATUS GetActiveNwDevType(NW_DEV_TYPE *nw_device_type);
#endif
extern USHORT GetEthernetInterfaceStatus(void);
#endif

/*******************************************************************************
 *
 *  Function Name : GetCableModemIfaceName
 *  Description   : Returns the name of interface used for cable modem.
 *
 *  Parameters    : iface_name [OUT] - Name of the interface
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS GetCableModemIfaceName(UBYTE *iface_name)
{
    strcpy((char *)iface_name, IF_CABLE_MODEM);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : InitialiseNetDiagCDI
 *  Description   : Called by the service monitor initialisation task
 *                  Initialises the xnet library.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS InitialiseNetDiagCDI(void)
{
    int status = NOT_OK;

    if(NWInitialise() == (NW_STATUS)0 )
    {
        status = OK;
    }

#ifdef ENABLE_NET_DIAG_TEST
    TestNetDiagCDI();
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetFilterType
 *  Description   : Used to get the map the filter type passed by the application 
 *                  to the nw type
 *  Parameters    : [IN]ipaddr_type: filter type passed by the application
 *
 *  Changes       :
 *  Returns       : filter type/s defned in Network Wrapper
 *
 ******************************************************************************/
#ifndef TRECK_DHCP_CLIENT_CDI 
#ifdef ENABLE_IPV6_SUPPORT
static NW_UINT32_T GetFilterType(NW_UINT32_T ipaddr_type)
{
  NW_UINT32_T ret_addr_type = 0;   
    switch(ipaddr_type)
    {
        case IPV4_ONLY:
            ret_addr_type = NW_FILTER_IPV4;
            break;
        case IPV6_ONLY:
            ret_addr_type = NW_FILTER_IPV6;
            break;
        case IPV4_AND_IPV6:
            ret_addr_type = NW_FILTER_IPV4|NW_FILTER_IPV6;
            break;
    }       
  return ret_addr_type; 
}

/*******************************************************************************
 *
 *  Function Name : ValidateLinkLocalAddress
 *  Description   : Used to filter out the link local address
 *  Parameters    : [IN]ip_addr either IPV4 or IPV6 address
 *
 *  Changes       :
 *  Returns       : 0 if the address is link local otherwise returns 1
 *
 ******************************************************************************/

static NW_UINT16_T ValidateLinkLocalAddress(NW_IP_ADDR ip_addr)
{
    NW_UINT16_T return_status = NOT_OK;
    UBYTE ipv6addr[MAX_IPADDRESS_SIZE]={0};
    const char *result = NULL;
    SHORT ret_value = -1;
    
    if (AF_INET6 == ip_addr.type)
    {
        result = (const char *)inet_ntop(AF_INET6,ip_addr.address.ipv6_addr,ipv6addr,MAX_IPADDRESS_SIZE);
        if (NULL != result)
        {
            ret_value = memcmp(ipv6addr,LINK_LOCAL_IDTY,sizeof(LINK_LOCAL_IDTY)-1);
            /*Link Local Address if memcmp returns 0*/
            if (0 == ret_value)
            {
                    return_status = OK;
            }      
        } 
    }
    return return_status;   
}
#endif
#endif
/*******************************************************************************
 *
 *  Function Name : InitialiseNetDiagCDI
 *  Description   : Called by the service monitor diagnostics in response to
 *                  APIGetDiagnostics(), COREGetDiagnostics() call
 *                  The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *                  diagnostic_parameter    - A union to return the data
 *
 *  Changes       :
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS NetIPDiagnosticsHandlerCDI(DIAGNOSTIC_TYPE diagnostic_type,
                                               DIAGNOSTIC_PARAMETER *diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED; /*Changed by srinivas*/
    NW_IFACE_NAME if_name;   /* Default Interface */
    NW_HW_ADDR hw_address;
    NW_IP_ADDR if_ip_addresses[MAX_IP_ADDR_CNT];
    NW_UINT32_T num_addresses = MAX_IP_ADDR_CNT, num_addresses_returned = 0;
    NW_UINT32_T if_filter = NW_FILTER_IPV4, i = 0;
    NW_STATUS status = NWS_NOT_OK;
	ULONG speed, duplex;
    NW_ULONG_T param;
    STATUS if_status = NOT_OK;
    NW_UINT32_T carrier = 0;
    /*First Macro is Checked to Supress PC Lint warnings CQ 875334*/
    #ifndef TRECK_DHCP_CLIENT_CDI
    #ifdef ENABLE_IPV6_SUPPORT
    static NW_INDEX_IP_ADDRESS ip_address_list; /* Storing the address list and other Info when the count is queried */
    UBYTE index = 0;
    NW_UINT32_T if_index,j = 0;
    #endif  
    #endif
    
    do
    {
        if_status = GetDefaultIfaceName((UBYTE *)if_name);

        if(OK != if_status)
        {
            break;
        }

        switch (diagnostic_type)
        {
            case STB_MAC_ADDRESS:
            {
                if(OK != (int)NWGetIfaceHWAddr(if_name, &hw_address))
                {
                    break;
                }

                for(i = 0; i < MAC_ADDR_SIZE; i++)
                {
                    diagnostic_parameter->mac_address[i] = hw_address.address.ethernet[i];
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_INTERFACE_MAC_ADDRESS:
            {
                if(NULL == diagnostic_parameter->network_iface_name)
                {
                    diag_ret_status = HANDLED_ERROR;
                }
                else if(NWS_OK != NWGetIfaceHWAddr((char *)diagnostic_parameter->network_iface_name, &hw_address))
                {
                    diag_ret_status = HANDLED_ERROR;
                }
                else
                {
                    for(i = 0; i < MAC_ADDR_SIZE; i++)
                    {
                        diagnostic_parameter->mac_address[i] = hw_address.address.ethernet[i];
                    }
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case MULTICAST_GROUP_ADDR:
           {
               if(OK == GetMulticastAddrParam(diagnostic_parameter))
               {
                   diag_ret_status = HANDLED_OK;
               }
               else
               {
                   diag_ret_status = HANDLED_ERROR;
               }
           }
           break;

#ifndef TRECK_DHCP_CLIENT_CDI
        #ifdef ENABLE_IPV6_SUPPORT  
            case STB_IP_ADDRESS_COUNT:
            {
                /* Get the filter type for address passed by the caller */                         
                if_filter = GetFilterType(diagnostic_parameter->ip_address_count.ipaddress_type);

                 /* Get the interface type passed by the caller */   
                if_status = GetIfaceNameByIndex(if_name,diagnostic_parameter->ip_address_count.net_interface_info); 
                
                if ((OK != if_status) || (0 == if_filter))
                {
                    diag_ret_status = HANDLED_ERROR;
                    break;
                }
               
                memset(&ip_address_list,0,sizeof(NW_INDEX_IP_ADDRESS));
                
                memset(if_ip_addresses,0,sizeof(NW_IP_ADDR)*MAX_IP_ADDR_CNT);
                
                status = NWGetIfaceIPAddrs(if_name,
                                           if_ip_addresses,
                                           num_addresses,
                                           &num_addresses_returned,
                                           if_filter);
                
                if ((NWS_OK != status) || (0 == num_addresses_returned))
                {
                    diag_ret_status = HANDLED_ERROR;
                    break;
                }
                else
                {
                    for (i=0,j=0 ; j < num_addresses_returned ; j++)
                    {
                        /* We wont be passing Link local address to the application hence omiting that address */
                        if (ValidateLinkLocalAddress(if_ip_addresses[j]))
                        {
                            memcpy(&(ip_address_list.ip_addresses[i]),&if_ip_addresses[j],sizeof(NW_IP_ADDR));
                            i++;    
                        }                       
                    }
                    
                    diagnostic_parameter->ip_address_count.num_ip_address =  ((NW_FILTER_IPV4 == if_filter)? num_addresses_returned:(num_addresses_returned-1));
                    ip_address_list.address_count = diagnostic_parameter->ip_address_count.num_ip_address;
                    ip_address_list.if_type = diagnostic_parameter->ip_address_count.net_interface_info;
                    /* 
                     * The count also includes the link local address which will not be displayed in the diagnostics 
                     * hence subtracting 1 from the total count 
                     */
                    diag_ret_status = HANDLED_OK; 
                }
            }   
            break;

            case STB_INDEXED_IP_ADDRESS :
            {
                /*Gets the IP address from the list based on the index passed */
                index = diagnostic_parameter->indexed_ip_address.index;
                
                /* 
                 * if the index passsed is greater than the permitted index or the interface type is different from the one passed
                 * when the count was queried 
                 */
                if ((index >= ip_address_list.address_count) || (index < 0)|| 
                    (diagnostic_parameter->indexed_ip_address.net_interface_info != ip_address_list.if_type))
                {
                    diag_ret_status = HANDLED_ERROR;
                    break;
                }
                
                if (AF_INET == ip_address_list.ip_addresses[index].type)
                {
                    diagnostic_parameter->indexed_ip_address.ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->indexed_ip_address.ip_address.address.IPv4_Address = ip_address_list.ip_addresses[index].address.ipv4_addr;   
                    diag_ret_status = HANDLED_OK;
                }
                else if (AF_INET6 == ip_address_list.ip_addresses[index].type)
                {
                    diagnostic_parameter->indexed_ip_address.ip_address.type = IPV6_ADDRESS_TYPE;
                    memcpy((diagnostic_parameter->indexed_ip_address.ip_address.address.IPv6_Address),(ip_address_list.ip_addresses[index].address.ipv6_addr),NW_MAX_IP_ADDR_LEN);
                    diag_ret_status = HANDLED_OK;
                }
            }   
            break;
            
            case STB_DNS_ADDRESS_COUNT:
            {
                memset(&ip_address_list,0,sizeof(NW_INDEX_IP_ADDRESS));

                /* Get the filter type for address passed by the caller */                         
                if_filter = GetFilterType(diagnostic_parameter->ip_address_count.ipaddress_type);

                 /* Get the interface type passed by the caller */   
                if_status = GetIfaceNameByIndex(if_name,diagnostic_parameter->ip_address_count.net_interface_info); 
                
                if ((OK != if_status) || (0 == if_filter))
                {
                    diag_ret_status = HANDLED_ERROR;
                    break;
                }
                status = NWGetDNSServers(ip_address_list.ip_addresses,num_addresses,&num_addresses_returned); 
                if(NWS_OK != status)
                {
                    break;
                }
               
                /*Filling up the entry*/
                diagnostic_parameter->ip_address_count.num_ip_address = num_addresses_returned;

                /*Caching the entries*/
                ip_address_list.address_count = num_addresses_returned;
                ip_address_list.if_type = diagnostic_parameter->ip_address_count.net_interface_info;

                diag_ret_status = HANDLED_OK;
            }
            break;

            case  STB_INDEXED_DNS_ADDRESS:
            {
                /*Gets the IP address from the list based on the index passed */
                index = diagnostic_parameter->indexed_ip_address.index ;
                
                if ((index >= ip_address_list.address_count) || (index < 0) || 
                    (diagnostic_parameter->indexed_ip_address.net_interface_info != ip_address_list.if_type))
                {
                    break;
                }
                
                if (AF_INET == ip_address_list.ip_addresses[index].type)
                {
                    diagnostic_parameter->indexed_ip_address.ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->indexed_ip_address.ip_address.address.IPv4_Address = ip_address_list.ip_addresses[index].address.ipv4_addr;
                    diag_ret_status = HANDLED_OK;
                }
                else if (AF_INET6 == ip_address_list.ip_addresses[index].type)
                {
                    diagnostic_parameter->indexed_ip_address.ip_address.type = IPV6_ADDRESS_TYPE;
                    memcpy(diagnostic_parameter->indexed_ip_address.ip_address.address.IPv6_Address,(ip_address_list.ip_addresses[index].address.ipv6_addr),NW_MAX_IP_ADDR_LEN);
                    diag_ret_status = HANDLED_OK;
                }               
            }
            break;

            case STB_DHCP_ADDRESS_COUNT:
            {
                diagnostic_parameter->ip_address_count.num_ip_address = 1;/*Hardcoded to 1 as currently we dont have the support to get V4 and V6 DHCP address */
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_INDEXED_DHCP_ADDRESS :
            {

                memset(&ip_address_list,0,sizeof(NW_INDEX_IP_ADDRESS));
                
                if_index = diagnostic_parameter->ip_address_count.net_interface_info;
                if_status = GetIfaceNameByIndex(if_name,if_index);  
                
                if (OK != if_status)
                {
                    break;
                } 
                
                status = NWGetIfaceDHCPAddr(if_name, ip_address_list.ip_addresses);

                if (NWS_OK != status)
                {
                    break;
                }
                /* we will return only one address to the Caller as currently there is no support to get multiple address*/
                if (AF_INET == ip_address_list.ip_addresses[0].type)
                {
                    diagnostic_parameter->indexed_ip_address.ip_address.type = IPV4_ADDRESS_TYPE;
                    diagnostic_parameter->indexed_ip_address.ip_address.address.IPv4_Address = ip_address_list.ip_addresses[0].address.ipv4_addr;
                    diag_ret_status = HANDLED_OK;
                }
                else if (AF_INET6 == ip_address_list.ip_addresses[0].type)
                {
                    diagnostic_parameter->indexed_ip_address.ip_address.type = IPV6_ADDRESS_TYPE;
                    memcpy(diagnostic_parameter->indexed_ip_address.ip_address.address.IPv6_Address,(ip_address_list.ip_addresses[0].address.ipv6_addr),NW_MAX_IP_ADDR_LEN);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;
        #endif  
            case STB_NI_IP_ADDRESS :
            {
                status = NWGetIfaceIPAddrs(if_name,
                                           if_ip_addresses,
                                           num_addresses,
                                           &num_addresses_returned,
                                           if_filter);
                if((NWS_OK != status) || (0 == num_addresses_returned))
                {
                    break;
                }

                for(i = 0; i < num_addresses_returned ; i++)
                {
                    /* Check if IP-v4 address */
                    if(AF_INET == if_ip_addresses[i].type)
                    {
                        diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                        diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[i].address.ipv4_addr;
                        diag_ret_status = HANDLED_OK;
                    }
                }

            }
            break;

            case STB_NI_SUB_NET_MASK :
            {
                num_addresses = NW_NETMASK_MAX_SIZE;
                status = NWGetIfaceNetmask(if_name,
                                           if_ip_addresses,
                                           num_addresses,
                                           &num_addresses_returned,
                                           if_filter);
                if((NWS_OK != status) || (0 == num_addresses_returned))
                {
                    break;
                }

                for(i = 0; i < num_addresses_returned; i++)
                {
                    /* Check if IP-v4 address */
                    if(AF_INET == if_ip_addresses[i].type)
                    {
                        diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                        diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[i].address.ipv4_addr;
                        diag_ret_status = HANDLED_OK;
                    }
                }
            }
            break;

            case STB_NI_DEFAULT_GATEWAY :
            {
                status = NWGetDefaultGW(if_name, &if_ip_addresses[1]);

                if((NWS_OK != status)||
                    /* Check if not IP-v4 address */
                   (AF_INET != if_ip_addresses[1].type))
                {
                    break;
                }
                diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[1].address.ipv4_addr;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_NI_DNS_SERVER_ADDR_COUNT :
            {
                status = NWGetDNSServers(if_ip_addresses,
                                         num_addresses,
                                         &num_addresses_returned);

                if(NWS_OK != status)
                {
                    break;
                }
                diagnostic_parameter->dns_addr_count = num_addresses_returned;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_NI_DNS_SERVER_TABLE :
            {

                status = NWGetDNSServers(if_ip_addresses,
                                         num_addresses,
                                         &num_addresses_returned);

                if((NWS_OK != status) || (0 == num_addresses_returned) ||
                   (diagnostic_parameter->ipTable.instance >= NET_DNS_MAX_NAMESERVERS) ||
                    /* Check if not IP-v4 address */
                   (AF_INET != if_ip_addresses[diagnostic_parameter->ipTable.instance].type))
                {
                    break;
                }
                diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = if_ip_addresses[diagnostic_parameter->ipTable.instance].address.ipv4_addr;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_NI_DHCP_SERVER :
            {
                status = NWGetIfaceDHCPAddr(if_name, &if_ip_addresses[1]);

                if((NWS_OK != status) ||
                  /* Check if not IP-v4 address */
                   (AF_INET != if_ip_addresses[1].type))
                {
                    break;
                }
                diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[1].address.ipv4_addr;
                diag_ret_status = HANDLED_OK;
            }
            break;
            /* CQ 775921 : To query Ethernet status if TRECK DHCP is not being used*/
            case STB_IP_CONNECTION_STATUS:
            {
                /* Query the Comm Link status from Network Wrapper */
                status = NWGetPhysicalMediaStatus(if_name, &carrier);

                if(NW_MEDIA_CARRIER_DETECTED == carrier)
                {
                    diagnostic_parameter->ip_status = IP_STATUS_SUCCESS;
                }
                else
                {
                    diagnostic_parameter->ip_status = IP_STATUS_FAILED;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;
#endif

            case DOCSIS_MAC_ADDRESS:
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }

                if(NWGetIfaceHWAddr(if_name, &hw_address) == (NW_STATUS)0)
                {
                    for(i = 0 ; i < MAC_ADDR_SIZE ; i++)
                    {
                        diagnostic_parameter->mac_address[i] = hw_address.address.ethernet[i];
                    }

                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_IP_ADDRESS :
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }

                status = NWGetIfaceIPAddrs(if_name,
                                           if_ip_addresses,
                                           num_addresses,
                                           &num_addresses_returned,
                                           if_filter);
                if((NWS_OK != status) || (0 == num_addresses_returned))
                {
                    break;
                }

                for(i = 0; i < num_addresses_returned; i++)
                {
                    /* Check if IP-v4 address */
                    if(AF_INET == if_ip_addresses[i].type)
                    {
                        diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                        diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[i].address.ipv4_addr;
                        diag_ret_status = HANDLED_OK;
                    }
                }
            }
            break;

            case STB_NI_MCAST_ADDR_COUNT:
            {

                status = NWGetMcastGroupList(if_name,
                                             if_ip_addresses,
                                             num_addresses,
                                             (NW_UINT8_T *)&num_addresses_returned);

                if((NWS_OK != status) && (NWS_OVERFLOW != status))
                {
                    break;
                }
                diagnostic_parameter->mcast_addr_count = num_addresses_returned;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_NI_MCAST_TABLE:
            {
                status = NWGetMcastGroupList(if_name,
                                             if_ip_addresses,
                                             num_addresses,
                                             (NW_UINT8_T *)&num_addresses_returned);

                if((NWS_OK != status) || (0 == num_addresses_returned) ||
                   (diagnostic_parameter->ipTable.instance >= num_addresses_returned)||
                   /* Check if not IP-v4 address */
                   (AF_INET != if_ip_addresses[diagnostic_parameter->ipTable.instance].type))
                {
                    break;
                }

                diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = if_ip_addresses[diagnostic_parameter->ipTable.instance].address.ipv4_addr;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_IP_SUBNET_MASK :
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }
                
                num_addresses = NW_NETMASK_MAX_SIZE;
                status = NWGetIfaceNetmask(if_name,
                                           if_ip_addresses,
                                           num_addresses,
                                           &num_addresses_returned,
                                           if_filter);
                if((NWS_OK != status) || (0 == num_addresses_returned))
                {
                    break;
                }
                for(i = 0; i < num_addresses_returned; i++)
                {
                    /* Check if IP-v4 address */
                    if(AF_INET == if_ip_addresses[i].type)
                    {
                        diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                        diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[i].address.ipv4_addr;
                        diag_ret_status = HANDLED_OK;
                    }
                }
            }
            break;

            case DOCSIS_IP_DEFAULT_GW:
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }

                status = NWGetDefaultGW(if_name, &if_ip_addresses[1]);
                if(NWS_OK == status)
                {
                    /* Check if IP-v4 address */
                    if(AF_INET == if_ip_addresses[1].type)
                    {
                        diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                        diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[1].address.ipv4_addr;
                        diag_ret_status = HANDLED_OK;
                    }
                }
            }
            break;

            case DOCSIS_IP_DHCP_SERVER :
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }

                status = NWGetIfaceDHCPAddr(if_name, &if_ip_addresses[1]);

                if((NWS_OK != status) ||
                   /* Check if not IP-v4 address */
                   (AF_INET != if_ip_addresses[1].type))
                {
                    break;
                }
                diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ip_address.address.IPv4_Address = if_ip_addresses[1].address.ipv4_addr;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_IP_UNI_TX_COUNT:
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }
                diag_ret_status = HANDLED_ERROR;
                diagnostic_parameter->packet_counter = 0;

                status = NWGetStatistics(if_name, &param,UNICAST_TX_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->packet_counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case DOCSIS_IP_UNI_RX_COUNT:
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }
                diag_ret_status = HANDLED_ERROR;
                diagnostic_parameter->packet_counter = 0;

                status = NWGetStatistics(if_name, &param,UNICAST_RX_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->packet_counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_MCAST_TX_COUNT:
            {
                diagnostic_parameter->packet_counter = 0;
                diag_ret_status = NOT_HANDLED;
            }
            break;

            case STB_CM_MCAST_RX_COUNT :
            {
                if((FALSE == IsCableModemConfigured())||
                   (OK != GetCableModemIfaceName((UBYTE *)if_name)))
                {
                    break;
                }
                diag_ret_status = HANDLED_ERROR;

                status = NWGetStatistics(if_name, &param,MULTICAST_RX_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->packet_counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_UNI_TX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;
                diagnostic_parameter->packet_counter = 0;

                status = NWGetStatistics(if_name, &param,UNICAST_TX_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->packet_counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_UNI_RX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;
                diagnostic_parameter->packet_counter = 0;

                status = NWGetStatistics(if_name, &param,UNICAST_RX_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->packet_counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;
			
            /*ULive01128936, to get link speed and duplex information */
            case STB_NI_LINK_SPEED:
            {
                if(0 == strcmp((char *)IF_CABLE_MODEM, (char *)if_name))
                {
                    /* For Cable Modem, we can not get the physical satus.*/
                    diagnostic_parameter->physical_media_settings.duplex = NW_MEDIA_DUPLEX_UNDEFINED ;
                    diagnostic_parameter->physical_media_settings.speed = NW_MEDIA_SPEED_UNDEFINED ;                 
                }
                else
                {
                    status = NWGetPhysicalMediaStatusEx(if_name, &carrier,(NW_MEDIA_SETTINGS*)(&(diagnostic_parameter->physical_media_settings)));

                    speed = 0 ;
                    duplex = 0 ;
                    
                    if(diagnostic_parameter->physical_media_settings.duplex & NW_MEDIA_DUPLEX_UNDEFINED) 
                    {
                        duplex = duplex | PHYSICAL_MEDIA_DUPLEX_UNDEFINED ;
                    }
                    if(diagnostic_parameter->physical_media_settings.duplex & NW_MEDIA_DUPLEX_HALF) 
                    {
                        duplex = duplex | PHYSICAL_MEDIA_DUPLEX_HALF ;
                    }
                    if(diagnostic_parameter->physical_media_settings.duplex & NW_MEDIA_DUPLEX_FULL) 
                    {
                        duplex = duplex | PHYSICAL_MEDIA_DUPLEX_FULL ;
                    }
                    if(diagnostic_parameter->physical_media_settings.duplex & NW_MEDIA_DUPLEX_AUTO) 
                    {
                        duplex = duplex | PHYSICAL_MEDIA_DUPLEX_AUTO ;             
                    }
                   
                    if(diagnostic_parameter->physical_media_settings.speed & NW_MEDIA_SPEED_UNDEFINED) 
                    {
                        speed = speed | PHYSICAL_MEDIA_SPEED_UNDEFINED ;
                    }
                    if(diagnostic_parameter->physical_media_settings.speed & NW_MEDIA_SPEED_ETHERNET_10BASE_T) 
                    {
                        speed = speed | PHYSICAL_MEDIA_SPEED_ETHERNET_10BASE_T ;
                    }
                    if(diagnostic_parameter->physical_media_settings.speed & NW_MEDIA_SPEED_ETHERNET_100BASE_TX) 
                    {
                        speed = speed | PHYSICAL_MEDIA_SPEED_ETHERNET_100BASE_TX;
                    }
                    if(diagnostic_parameter->physical_media_settings.speed & NW_MEDIA_SPEED_ETHERNET_1000BASE_TX) 
                    {
                        speed = speed | PHYSICAL_MEDIA_SPEED_ETHERNET_1000BASE_TX;
                    }
                    if(diagnostic_parameter->physical_media_settings.speed & NW_MEDIA_SPEED_ETHERNET_AUTO) 
                    {
                        speed = speed | PHYSICAL_MEDIA_SPEED_ETHERNET_AUTO;
                    }
                    diagnostic_parameter->physical_media_settings.duplex = duplex ;
                    diagnostic_parameter->physical_media_settings.speed = speed ;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;  

            /*ULive01128936 , to get number of bytes trasnmitted in a given interface*/
            case STB_NI_TX_BYTES_COUNT :    
            {
                diag_ret_status = HANDLED_ERROR;
                diagnostic_parameter->counter = 0;

                status = NWGetStatistics(if_name, &param,NW_TX_BYTES_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            /*ULive01128936, to get number of bytes received in a given interface */
            case STB_NI_RX_BYTES_COUNT :    
            {
                diag_ret_status = HANDLED_ERROR;
                diagnostic_parameter->counter = 0;

                status = NWGetStatistics(if_name, &param,NW_RX_BYTES_COUNT);

                if( status == NWS_OK )
                {
                    diagnostic_parameter->counter = param;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_MCAST_TX_COUNT :
            {
                diagnostic_parameter->packet_counter = 0;
                diag_ret_status = NOT_HANDLED;
            }
            break;

            case STB_NI_MCAST_RX_COUNT :
            {
                diag_ret_status = HANDLED_ERROR;

                status = NWGetStatistics(if_name, &param,MULTICAST_RX_COUNT);

                if( status != NWS_OK )
                {
                    break;
                }
                diagnostic_parameter->packet_counter = param;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case STB_NI_IFACE_NAME :
            {
                strcpy((char *)diagnostic_parameter->stb_iface_name, if_name);
                diag_ret_status = HANDLED_OK;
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

#ifdef FEATURE_DEBUG_DIAGNOSTICS
STATUS FetchIfaceStatisticsDiagnosticInfo(UBYTE * buf,USHORT buffer_size)
{
    NW_IFACE_NAME if_name;   /* Default Interface */
    STATUS if_status = NOT_OK;
#ifdef ENABLE_DYNAMIC_RETURNPATH
    NW_DEV_TYPE nw_device_type = INVALID_DEV;
#endif
    ULONG length = 0;
    UBYTE StartHeader[]="**************** NW Statistics Start *********************\n";
    UBYTE   EndHeader[]="****************  NW Statistics End **********************\n";

    do
    {
        if_status = GetDefaultIfaceName((UBYTE *)if_name);
        
        if(OK != if_status)
        {
            break;
        }

        snprintf(buf+length,buffer_size-length,"%s",StartHeader);
        length = strlen(buf);
        
#ifdef ENABLE_DYNAMIC_RETURNPATH
        (void)GetActiveNwDevType(&nw_device_type);
        if (INVALID_DEV == nw_device_type)
        {
            snprintf(buf+length,buffer_size-length,"Network Connection Status: %s\n","Not Connected");
            length = strlen(buf);
        }
        else
#endif
        {
            if(0 == GetEthernetInterfaceStatus())
            {
                snprintf(buf+length,buffer_size-length,"Network Connection Status: %s (%s)\n","Not Connected", if_name);
                length = strlen(buf);
            }
            else
            {
                snprintf(buf+length,buffer_size-length,"Network Connection Status: %s (%s)\n","Connected", if_name);
                length = strlen(buf);
            }
        }
        
        (void)NWGetIfaceStatistics(if_name, (buf + length), (buffer_size - length));
        length = strlen(buf);
        
        snprintf(buf+length,buffer_size-length,"%s",EndHeader);
        length = strlen(buf);
    } while(0);

    return if_status;
}
#endif

#ifdef ENABLE_NET_DIAG_TEST
void TestNetDiagCDI()
{
    DIAGNOSTIC_TYPE type = STB_MAC_ADDRESS;
    DIAGNOSTIC_PARAMETER parameter;
    NW_IP_ADDR ip_addr;
    NW_ULONG_T netmask = 0;
    NW_UINT32_T carrier = 0;
    NW_UINT32_T i = 0;

#if 0
    /* test MAC ADDRESS retrieval */
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_MAC_ADDRESS success"));
    }

    /* test IP ADDRESS retrieval */
    type = STB_NI_IP_ADDRESS;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_IP_ADDRESS success"));
    }

    /* test NET MASK retrieval */
    type = STB_NI_SUB_NET_MASK;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_SUB_NET_MASK success"));
    }

    /* test default gateway retrieval */
    type = STB_NI_DEFAULT_GATEWAY;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_DEFAULT_GATEWAY success"));
    }

    /* test DHCP IP ADDR retrieval */
    type = STB_NI_DHCP_SERVER;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_DHCP_SERVER success"));
    }

    /* test MAC ADDRESS retrieval */
    type = STB_CM_MAC_ADDRESS;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_CM_MAC_ADDRESS success"));
    }

    /* test IP ADDRESS retrieval */
    type = STB_CM_IP_ADDRESS;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_CM_IP_ADDRESS success"));
    }

    /* test NET MASK retrieval */
    type = STB_CM_SUB_NET_MASK;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_CM_SUB_NET_MASK success"));
    }

    /* test default gateway retrieval */
    type = STB_CM_DEFAULT_GATEWAY;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_CM_DEFAULT_GATEWAY success"));
    }

    /* test DHCP IP ADDR retrieval */
    type = STB_CM_DHCP_SERVER;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_CM_DHCP_SERVER success"));
    }


    /* test DNS ADDR COUNT retrieval */
    type = STB_NI_DNS_SERVER_ADDR_COUNT;
    if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
    {
        CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_DNS_SERVER_ADDR_COUNT success"));
    }

    /* Test the DNS server list */
    type = STB_NI_DNS_SERVER_TABLE;
    for( i=0 ; i<4; i++)
    {
        parameter.ipTable.instance = i;
        if(HANDLED_OK == NetIPDiagnosticsHandlerCDI(type,&parameter));
        {
            CORESYS_MSG((" test NetIPDiagnosticsHandlerCDI STB_NI_DNS_SERVER_TABLE success"))
        }
    }


    /* test setting ip address */
    ip_addr.type = AF_INET;
    /* ip address 10.201.232.42 */
    ip_addr.address.ipv4_addr = 0x2ae7c90a;
    /* length of 255.255.255.192 */
    netmask = 26;
    if( NWS_OK == NWSetIfaceIPAddrs("eth1", &ip_addr, netmask ))
    {
        CORESYS_MSG((" test NWSetIfaceIPAddrs success"))
    }

    /* Testing DNS IP address setting */
    ip_addr.type = AF_INET;
    /* setting dns ip address 10.201.232.42 */
    ip_addr.address.ipv4_addr = 0x2ae7c90a;
     /* Test setting DNS server list */
    if(HANDLED_OK == NWSetDNSServers(&ip_addr, 1));
    {
        CORESYS_MSG((" test NWSetDNSServers success"))
    }
#endif

    /* test setting ip address */
    ip_addr.type = AF_INET;
    /* ip address 10.201.231.42 */
    ip_addr.address.ipv4_addr = 0x2ae7c90a;
    /* length of 255.255.255.192 */
    netmask = 26;
    if( NWS_OK == NWSetIfaceIPAddrs("eth1", &ip_addr, netmask ))
    {
        CORESYS_MSG((" test NWSetIfaceIPAddrs success"))
    }

    /* Testing Setting default gateway */
    ip_addr.type = AF_INET;
    ip_addr.address.ipv4_addr = 0x01e7c90a;
    if(HANDLED_OK == NWSetDefaultGW("eth1",&ip_addr));
    {
        CORESYS_MSG((" test NWSetDefaultGW success"))
    }


}
#endif /* ENABLE_NET_DIAG_TEST */
#else
static char dummy = 0;
#endif /* CDI */

