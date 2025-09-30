/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd xnet
 * This file API definations related to log for pppd server and pppd client.
 *
 * @author vidhu
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include<xnet.h>
#include<string.h>
#include<stdbool.h>
#include<pppd_api.h>
#include <pppd_messages.h>
#include <pppd_memman.h>
#include <sys/socket.h>
#include<stdlib.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<pppd_log.h>
#include <errno.h>


#define PORT 8080
#define XNET_FLAG 0x00000020
#define SUBNET "255.255.255.0"
#define NET_PREFIX_LEN 32
#define NUM_DNS_ADDRESSES 2

static SYSTEM_STATUS deallocate_tunnelInterfaceMem(PPPD_NetworkConfiguration  *net_conf,uint32_t num_configuration);
extern PPPD_callBackEntry_t g_PPPD_Server_CallBackEntry;

/******************************************************************************************/
/**  @brief initialize_NCM_Data function
  *
  *  This function creates the tunnel interface after the IP link comes up
  *
  *  @param[in]  tunnelIfName Tunnel interface name
  *  @param[in]  ifMTU        Interface maximum trancfer unit
  *  @param[in]  my_ip        systems IP address
  *  @param[in]  peer_ip      remote system IP address
  *  @param[in]  dns_ip       array of buffer containing Domain name information
  */
/******************************************************************************************/
SYSTEM_STATUS initialize_tunnelInterface(char* tunnelIfName, int ifMTU, struct in_addr my_ip, \
               struct in_addr peer_ip, struct in_addr *dns_ip)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    uint32_t    prefixLen = NET_PREFIX_LEN;
    XNetIfName  ifName; 
    uint32_t    num_configurations = 0U;
    uint32_t    l_index = 0U;
    uint32_t    m_index = 0U;
    int         dns_cnt = 0;
    
    strcpy(ifName,tunnelIfName);

    PPPD_LOG_INFO(("\nMTU = %d  ",ifMTU));
    PPPD_LOG_INFO(("\nmyaddr = %s\n", inet_ntoa(my_ip)));
    PPPD_LOG_INFO(("\nhisaddr = %s\n", inet_ntoa(peer_ip)));
    PPPD_LOG_INFO(("\nprimaryDNs = %s ",inet_ntoa(dns_ip[0])));
    PPPD_LOG_INFO(("\nsecondaryDNS = %s",inet_ntoa(dns_ip[1])));

    if ((dns_ip[0].s_addr != 0) || (dns_ip[1].s_addr != 0))
    {
        num_configurations = 4U;
    }
    else
    {
        num_configurations = 3U;
    }

    PPPD_LOG_INFO(("\nNumber of configurations %d\n",num_configurations));
    PPPD_NetworkConfiguration   *net_conf = 
        (PPPD_NetworkConfiguration*)PPPD_SERVER_ALLOC(num_configurations * sizeof(PPPD_NetworkConfiguration));

    memset(net_conf,0,(num_configurations * sizeof(PPPD_NetworkConfiguration)));

    net_conf[l_index].option = PPPD_XNET_OPTION_SET_MTU;
    net_conf[l_index].payload.mtu_payload =
        (PPPD_SET_MTU_PAYLOAD*)PPPD_SERVER_ALLOC(sizeof(PPPD_SET_MTU_PAYLOAD));

    strcpy(net_conf[l_index].payload.mtu_payload->ifName,tunnelIfName);
    net_conf[l_index].payload.mtu_payload->ifMTU = ifMTU;
    l_index++;
    PPPD_LOG_INFO(("\n%d: MTU option is set\n",l_index));

    {
        struct sockaddr_in addAddr,addDAddr;
        struct sockaddr_storage *addr,*daddr;
        addAddr.sin_family = AF_INET;
        addAddr.sin_port = htons(PORT);
        addAddr.sin_addr = my_ip;
        addr=(struct sockaddr_storage*)&addAddr;

        addDAddr.sin_family = AF_INET;
        addDAddr.sin_port = htons(PORT);
        addDAddr.sin_addr=  peer_ip;
        daddr=(struct sockaddr_storage*)&addDAddr;

        net_conf[l_index].option = PPPD_XNET_OPTION_ADD_ADDRESS;
        net_conf[l_index].payload.set_address_payload = 
                        (PPPD_SET_ADDRESS_PAYLOAD*)PPPD_SERVER_ALLOC(sizeof(PPPD_SET_ADDRESS_PAYLOAD));

        strcpy(net_conf[l_index].payload.set_address_payload->ifName,tunnelIfName);
        net_conf[l_index].payload.set_address_payload->prefixLen = prefixLen;
        memcpy(&net_conf[l_index].payload.set_address_payload->address,addr,sizeof(struct sockaddr_storage));
        memcpy(&net_conf[l_index].payload.set_address_payload->destination,daddr,sizeof(struct sockaddr_storage));
        l_index++;
        PPPD_LOG_INFO(("\n%d: ADD_ADDRESS option is set\n",l_index));
    } 
    
    {
        struct sockaddr_in addDnsAddr;
        struct sockaddr_storage *Dnsaddr,dnsAddress[2];
        if (dns_ip[0].s_addr != 0) {
            addDnsAddr.sin_family = AF_INET;
            addDnsAddr.sin_port = htons(PORT);
            addDnsAddr.sin_addr = dns_ip[0];
            Dnsaddr=(struct sockaddr_storage*)&addDnsAddr;
            dnsAddress[dns_cnt++] = *Dnsaddr;
        }
        if (dns_ip[1].s_addr != 0) {
            addDnsAddr.sin_family = AF_INET;
            addDnsAddr.sin_port = htons(PORT);
            addDnsAddr.sin_addr = dns_ip[1];
            Dnsaddr=(struct sockaddr_storage*)&addDnsAddr;
            dnsAddress[dns_cnt++] = *Dnsaddr;
        }


        if (dns_cnt > 0)
        {
            net_conf[l_index].option = PPPD_XNET_OPTION_SET_DNS_SERVER;
            net_conf[l_index].payload.dns_server_payload = 
                        (PPPD_SET_DNS_SERVER_PAYLOAD*)PPPD_SERVER_ALLOC(sizeof(PPPD_SET_DNS_SERVER_PAYLOAD));
            net_conf[l_index].payload.dns_server_payload->num_dns_address = dns_cnt;    
            net_conf[l_index].payload.dns_server_payload->dns_address = 
                            (struct sockaddr_storage *)PPPD_SERVER_ALLOC(dns_cnt * sizeof(struct sockaddr_storage));

            for (m_index = 0U;m_index<dns_cnt;dns_cnt++)
            {
                memcpy(&net_conf[l_index].payload.dns_server_payload->dns_address[m_index],&dnsAddress[m_index],sizeof(struct sockaddr_storage));
            }
            l_index++;
            PPPD_LOG_INFO(("\n%d: SET_DNS_SERVER option is set\n",l_index));
        }
    } 

    uint32_t flags = XNET_INTERFACE_FLAG_UP |
        XNET_INTERFACE_FLAG_POINTOPOINT|
        XNET_INTERFACE_FLAG_RUNNING;

    net_conf[l_index].option = PPPD_XNET_OPTION_SET_FLAGS;
    net_conf[l_index].payload.set_flags_payload = 
                    (PPPD_SET_FLAGS_PAYLOAD*)PPPD_SERVER_ALLOC(sizeof(PPPD_SET_FLAGS_PAYLOAD));

    strcpy(net_conf[l_index].payload.set_flags_payload->ifName,tunnelIfName);
    net_conf[l_index].payload.set_flags_payload->flags = flags;
    l_index++;
    PPPD_LOG_INFO(("\n%d: SET_FLAGS option is set\n",l_index));

    if (g_PPPD_Server_CallBackEntry.notifyCallback != NULL)
    {
        PPPD_LOG_INFO(("\nInvoking PPPD Callback\n"));
        g_PPPD_Server_CallBackEntry.notifyCallback(g_PPPD_Server_CallBackEntry.handle,
                                net_conf,num_configurations,g_PPPD_Server_CallBackEntry.user_context);
    }


    (void)deallocate_tunnelInterfaceMem(net_conf,num_configurations);
    return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief Delete_Interface function
  *
  *  This function deletes the tunnel interface which got created
  *
  *  @param[in]  tunnelIfName Tunnel interface name
  *  @param[in]  ifMTU        Interface maximum trancfer unit
  *  @param[in]  my_ip        systems IP address
  *  @param[in]  peer_ip      remote system IP address
  */
/******************************************************************************************/
SYSTEM_STATUS delete_tunnelInterface(char* tunnelIfName,int ifMTU, struct in_addr my_ip, struct in_addr peer_ip)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    uint32_t    prefixLen = NET_PREFIX_LEN;
    XNetIfName  ifName;
    int32_t     fusionReturn;
    struct sockaddr_in addAddr,addDAddr;
    struct sockaddr_storage *addr,*daddr;
    XNetIpAddress   xDelAddr;

    PPPD_NetworkConfiguration   *net_conf = 
        (PPPD_NetworkConfiguration*)PPPD_SERVER_ALLOC(sizeof(PPPD_NetworkConfiguration)); 

    strcpy(ifName,tunnelIfName);

    addAddr.sin_family = AF_INET;
    addAddr.sin_port = htons(PORT);
    addAddr.sin_addr = my_ip;
    addr=(struct sockaddr_storage*)&addAddr;

    addDAddr.sin_family = AF_INET;
    addDAddr.sin_port = htons(PORT);
    addDAddr.sin_addr=  peer_ip;
    daddr=(struct sockaddr_storage*)&addDAddr;

    memset(&xDelAddr,0,sizeof(xDelAddr));
    xDelAddr.address = *addr;
    xDelAddr.associatedAddress.destination = *daddr;
    xDelAddr.prefixLength = prefixLen;
    xDelAddr.flags = XNET_IP_ADDRESS_FLAG_DESTINATION;

    net_conf[0].option = PPPD_XNET_OPTION_DELETE_ADDRESS;
    net_conf[0].payload.set_address_payload = 
                    (PPPD_SET_ADDRESS_PAYLOAD*)PPPD_SERVER_ALLOC(sizeof(PPPD_SET_ADDRESS_PAYLOAD));

    strcpy(net_conf[0].payload.set_address_payload->ifName,tunnelIfName);
    net_conf[0].payload.set_address_payload->prefixLen = prefixLen;
    memcpy(&net_conf[0].payload.set_address_payload->address,addr,sizeof(struct sockaddr_storage));
    memcpy(&net_conf[0].payload.set_address_payload->destination,daddr,sizeof(struct sockaddr_storage));

    if (g_PPPD_Server_CallBackEntry.notifyCallback != NULL)
    {
        PPPD_LOG_INFO(("Invoking PPPD Callback"));
        g_PPPD_Server_CallBackEntry.notifyCallback(g_PPPD_Server_CallBackEntry.handle,
                                net_conf,1,g_PPPD_Server_CallBackEntry.user_context);
    }

    (void)deallocate_tunnelInterfaceMem(net_conf,1U);
    return PPPD_STATUS_OK;
}

static SYSTEM_STATUS deallocate_tunnelInterfaceMem(PPPD_NetworkConfiguration  *net_conf,uint32_t num_configuration)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    uint32_t l_index;
    /* Now need to deallocate */
    for (l_index = 0U;l_index<num_configuration;l_index++)
    {
        switch(net_conf[l_index].option)
        {
            case PPPD_XNET_OPTION_SET_MTU:
                (void)PPPD_SERVER_FREE(net_conf[l_index].payload.mtu_payload);
                break;

            case PPPD_XNET_OPTION_ADD_ADDRESS:
            case PPPD_XNET_OPTION_DELETE_ADDRESS:    
                (void)PPPD_SERVER_FREE(net_conf[l_index].payload.set_address_payload);
                break;

            case PPPD_XNET_OPTION_SET_DNS_SERVER:
                (void)PPPD_SERVER_FREE(net_conf[l_index].payload.dns_server_payload->dns_address);
                (void)PPPD_SERVER_FREE(net_conf[l_index].payload.dns_server_payload);
                break;

            case PPPD_XNET_OPTION_SET_FLAGS:
                (void)PPPD_SERVER_FREE(net_conf[l_index].payload.set_flags_payload);
                break;                

            default:
                break;
        }
    }
    if((PPPD_SERVER_FREE(net_conf)) == MEMMAN_API_STATUS_OK)
    {
        PPPD_LOG_INFO(("net_conf Free success"));
    }
    else 
    {
        PPPD_LOG_ERROR(("net_conf Memory Free Failed"));
    }
    return PPPD_STATUS_OK;
}

