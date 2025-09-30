
#include <unistd.h>
#include <string.h>

#include <nds/xmcast.h>

#include <systemconfig.h>
#include <ipc_client.h>

#include <ncm.h>
#include <ncm_interface.h>
#include <ncm_ip.h>
#include <ncm_portmapping.h>
#include <ncm_wanip.h>
#include <ncm_cablelink.h>
#include <ncm_dhcp_alg.h>
#include <ncm_dhcp_server.h>
#include <ncm_wifi.h>
#include <ncm_time.h>
#include <ncm_session.h>
#include <ncm_route.h>
#include <ncm_common.h>
#include <ncm_client_mem.h>
#include <ncm_config.h>
#include <ncm_comm.h>
#include <ncm_msg.h>

#include "evolution_ncm_set_static_config_test.h"


#define R_DBG(X) printf("\nRB: %s() %u ", __FUNCTION__, __LINE__); printf X; printf("\n")




static NCM_SESSION_Handle_t    f_SPM_Network_Session_Handle = NCM_SESSION_ILLEGAL_HANDLE;
//static NCM_IF_Name_t           f_SPM_Network_Interface_Name[SPM_API_NETWORK_CONNECTIVITY_TYPE_LAST_VALUE + 1U];

static NCM_IF_Name_t f_SPM_Network_Interface_Name;

struct sockaddr_storage f_Network_Dns_Servers[SPM_API_NETWORK_MAX_DNS_SERVERS];  /* V4/V6 DNS servers */




static NCM_IP_AddressHandle_t  f_v6_staticAddressHandle=0U;

void GetV6Config(SPM_API_Network_V6 *v6_config);
void SPM_Network_AddMainV6Config(NCM_SESSION_Handle_t *l_main_sess);
static SYSTEM_STATUS SPM_AddConfV6( SPM_API_Network_ConnectivityType type, const SPM_API_Network_V6 *conf_ptr);
void SPM_SocketStorageV6(struct sockaddr_storage *ncm_if_address, struct in6_addr ip_address);
static SYSTEM_STATUS SPM_AddGatewayConf(SPM_API_Network_ConnectivityType type, const SPM_API_Network_V6 *conf_ptr);
//SPM_CONFIG_STRUCT* SPM_COMMON_GetConfig(void);


void SPM_Network_AddMainV4Config(NCM_SESSION_Handle_t *l_main_sess)
{
    SYSTEM_STATUS status = SPM_API_STATUS_OK;
    SPM_HSM_EVENT_IDX   event_idx = SPM_NETWORK_EVENT_UNDEF;
	SPM_API_Network_V4 nw_v4_config/* fill this */;

	
    R_DBG(("SPM_Network_AddMainV4Config"));
	
	f_SPM_Network_Session_Handle = *l_main_sess;

	GetV4Config(&nw_v4_config);

    status = SPM_AddConfV4(SPM_API_NETWORK_CONNECTIVITY_TYPE_ETHERNET, &nw_v4_config);

    if(status == SPM_API_STATUS_OK)
    {
        R_DBG(("Success"));
    }
    else
    {
        R_DBG(("Failed"));
    }
}



static SYSTEM_STATUS SPM_AddConfV4(SPM_API_Network_ConnectivityType type, const SPM_API_Network_V4 *conf_ptr)
{
    SYSTEM_STATUS status = SPM_API_STATUS_OK;
    SPM_NETWORK_CONF_V46 * currentNCMConfPtr = NULL;

    R_DBG((""));

    if (conf_ptr->isEnabled == true )
    {
        if (conf_ptr->option == SPM_API_NETWORK_CONFIGV4_STATIC)
        {
            if (conf_ptr->ip_address.s_addr != SPM_NETWORK_NOT_VALID_IP_ADDRESS)
            {
                NCM_IP_AddressHandle_t  ifAddressHandle;
                struct sockaddr_storage if_address;

                SPM_SocketStorageV4(&if_address,conf_ptr->ip_address);

                if ( NCM_IP_CreateAddressHandle(f_SPM_Network_Session_Handle,f_SPM_Network_Interface_Name, &ifAddressHandle) != NCM_STATUS_OK )
                {
                    R_DBG(("NCM_IP_CreateAddressHandle failed"));
                    status = SPM_API_STATUS_ERROR;
                }
                else if ( SPM_didFailButAllowStatusExist( NCM_IP_SetAddress(f_SPM_Network_Session_Handle, ifAddressHandle,&if_address,(uint8_t)conf_ptr->prefix_len)) )
                {
                    R_DBG(("NCM_IP_SetAddress failed"));
                    status = SPM_API_STATUS_ERROR;
                }
                else
                {
                    /* now add route and static source address of that route */
                    NCM_Route_t ncm_route;
                    NCM_RouteHandle_t routeHandle;

                    memset(&ncm_route, 0, sizeof(ncm_route));
                    (void)strncpy((char *)&(ncm_route.interface[0]), f_SPM_Network_Interface_Name, (size_t)IF_NAMESIZE);

					R_DBG(("f_SPM_Network_Interface_Name %s ncm_route.interface[0] %s IF_NAMESIZE %u", f_SPM_Network_Interface_Name, &(ncm_route.interface[0]), IF_NAMESIZE));

                    ncm_route.flags = (NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_GATEWAY|NCM_ROUTE_FLAG_INTERFACE);
                    ncm_route.destination.ss_family = (sa_family_t)AF_INET;
                    ncm_route.netmask.ss_family = (sa_family_t)AF_INET;

                    SPM_SocketStorageV4(&ncm_route.gateway,conf_ptr->gateway);

					{
					    struct sockaddr_in *p_addr;

					    p_addr = (struct sockaddr_in *)(void *)&(ncm_route.netmask);

					    (void)inet_pton((int)AF_INET, "255.255.255.0", (void *)&(p_addr->sin_addr));						
					}


//					R_DBG(("gateway %u", ncm_route.gateway.s_addr));
					
                    if (  NCM_ROUTES_CreateRouteHandle(f_SPM_Network_Session_Handle,&routeHandle) != NCM_STATUS_OK )
                    {
                        R_DBG(("NCM_ROUTES_CreateRouteHandle failed"));
                        status = SPM_API_STATUS_ERROR;
                    }
                    else if ( NCM_ROUTES_SetSourceAddress(f_SPM_Network_Session_Handle,routeHandle,&if_address)!= NCM_STATUS_OK )
                    {
                        R_DBG(("NCM_ROUTES_SetSourceAddress failed"));
                        status = SPM_API_STATUS_ERROR;
                    }
                    else if  ( SPM_didFailButAllowStatusExist(NCM_ROUTES_SetRoute(f_SPM_Network_Session_Handle,routeHandle,&ncm_route) ) )
                    {
                        /* NCM_STATUS_EXIST or NCM_STATUS_OK should both be ok here */
                        R_DBG(("NCM_ROUTES_SetRoute failed"));
                        status = SPM_API_STATUS_ERROR;
                    }
                    else
                    {
                        /* dummy comment */
                    }
                }

                if ( SPM_Network_SetDns() !=SPM_API_STATUS_OK )
                {
                    R_DBG(("SPM_Network_SetDns failed"));
                    status = SPM_API_STATUS_ERROR;
                }
            }
            else
            {
                R_DBG(("Setting not valid Main Connection IP address"));
                status = SPM_API_STATUS_INVALID_PARAM;
            }

        }
        else if(conf_ptr->option == SPM_API_NETWORK_CONFIGV4_DHCP)
        {
            /* If new configuration was dynamic: */
            NCM_DHCPFlags_t dhcp_options = NCM_DHCP_GATEWAY|NCM_DHCP_DNS;
            SYSTEM_STATUS ncm_status = NCM_STATUS_FAILURE;

            ncm_status = NCM_IF_DHCP_NegotiateLease(f_SPM_Network_Session_Handle, f_SPM_Network_Interface_Name, &dhcp_options);

            if(ncm_status == NCM_STATUS_EXIST)
            {
                R_DBG(("NCM_IF_DHCP_NegotiateLease already exist"));

                if ((ncm_status = NCM_IF_DHCP_Release(f_SPM_Network_Session_Handle, f_SPM_Network_Interface_Name)) != NCM_STATUS_OK)
                {
                    R_DBG(("ERROR in NCM_IF_DHCP_Release, status = 0x%X", ncm_status));
                    status = SPM_API_STATUS_ERROR;
                }
                else if((ncm_status = NCM_IF_DHCP_NegotiateLease(f_SPM_Network_Session_Handle, f_SPM_Network_Interface_Name, &dhcp_options)) != NCM_STATUS_OK)
                {
                    R_DBG(("ERROR in NCM_IF_DHCP_NegotiateLease, status = 0x%X", ncm_status));
                    status = SPM_API_STATUS_ERROR;
                }
                else
                {
                    /* dummy comment */
                }
            }
            else if (ncm_status != NCM_STATUS_OK)
            {
                R_DBG(("ERROR in NCM_IF_DHCP_NegotiateLease"));
                status = SPM_API_STATUS_ERROR;
            }
            else
            {
                /* dummy comment */
            }
        }
        else
        {
            R_DBG(("Option is set to %d", conf_ptr->option));
            status = SPM_API_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        R_DBG(("Not enabled"));
        status = SPM_API_STATUS_INVALID_PARAM;
    }

    if (status == SPM_API_STATUS_OK)
    {
//        currentNCMConfPtr = SPM_Network_GetCurrentNCMConf();
//        memcpy (&currentNCMConfPtr->v4, conf_ptr, sizeof(SPM_API_Network_V4));
    }

    R_DBG(("exit status 0x%x", status));
    return status;
}



void SPM_SocketStorageV4(struct sockaddr_storage *ncm_if_address, struct in_addr ip_address)
{
    struct sockaddr_in *p_addr;

    memset(ncm_if_address, 0, sizeof(struct sockaddr_storage));
    ncm_if_address->ss_family = (sa_family_t)AF_INET;
    p_addr = (struct sockaddr_in *)(void *)ncm_if_address;
    p_addr->sin_addr.s_addr = ip_address.s_addr;

	R_DBG(("s_addr %u", p_addr->sin_addr.s_addr));

}


bool SPM_didFailButAllowStatusExist(SYSTEM_STATUS ncm_status)
{

    bool failure=false;

    if ( (ncm_status != NCM_STATUS_OK) && (ncm_status != NCM_STATUS_EXIST) )
    {
        failure=true;
    }
    return failure;
}




static SYSTEM_STATUS SPM_Network_SetDns(void)
{
    struct sockaddr_storage dnsServers[SPM_API_NETWORK_MAX_DNS_SERVERS];
    SYSTEM_STATUS ncm_status = NCM_STATUS_FAILURE;
    SYSTEM_STATUS status = SPM_API_STATUS_OK;
    uint8_t i, no_of_dns_servers = 0U;
    struct sockaddr_storage *dns_server_list;

    R_DBG(("Entry"));

#if 0
    memset(dnsServers, 0, (SPM_API_NETWORK_MAX_DNS_SERVERS * sizeof(struct sockaddr_storage)));

    dns_server_list = SPM_Network_GetDNSConf();

    for(i = 0U; i < SPM_API_NETWORK_MAX_DNS_SERVERS ; i++)
    {
        if(SPM_IsValidSocketStorage(dns_server_list[i]) == SPM_API_STATUS_OK)
        {
            dnsServers[no_of_dns_servers++] = dns_server_list[i];
        }
        else
        {
            R_DBG(("DNS server at %d index is not valid", i));
        }
    }

    R_DBG(("No of valid DNS severs = %d", no_of_dns_servers));

    ncm_status = NCM_DNS_SetServers(f_SPM_Network_Session_Handle, dnsServers, no_of_dns_servers);

#endif

    ncm_status = NCM_DNS_SetServers(f_SPM_Network_Session_Handle, NULL, 0);
    if (ncm_status != NCM_STATUS_OK)
    {
        R_DBG(("ERROR in NCM_DNS_SetServers, status = 0x%X", ncm_status));
        status = SPM_API_STATUS_ERROR;
    }

    R_DBG(("Exit status 0x%x"));
	
    return status;

}


struct sockaddr_storage *SPM_Network_GetDNSConf(void)
{
    return f_Network_Dns_Servers;
}


SYSTEM_STATUS SPM_IsValidSocketStorage(struct sockaddr_storage ip_sockaddr_storage)
{
    SYSTEM_STATUS  status = SPM_API_STATUS_OK;
    struct in_addr ip_in_addr;
    struct in6_addr ip_in6_addr;
    sa_family_t ip_family;

    R_DBG(("Entry"));

    if(SPM_V4V6SocketStorage(ip_sockaddr_storage,&ip_family,&ip_in_addr,&ip_in6_addr) != SPM_API_STATUS_OK)
    {
        R_DBG(("The SocketStorage structure is not proper"));
        status = SPM_API_STATUS_ERROR;
    }
    else
    {
        if(ip_family == (sa_family_t)AF_INET)
        {
            if(isAllZeros(&ip_in_addr,sizeof(ip_in_addr)))
            {
                R_DBG(("The given IPV4 address is not valid"));
                status = SPM_API_STATUS_ERROR;
            }
        }
        else if(ip_family == (sa_family_t)AF_INET6)
        {
            if(isAllZeros(&ip_in6_addr,sizeof(ip_in6_addr)))
            {
                R_DBG(("The given IPV6 address is not valid"));
                status = SPM_API_STATUS_ERROR;
            }
        }
        else
        {
            /* MISRA */
        }
    }

    R_DBG(("Exit 0x%x", status));
	
    return status;
}


SYSTEM_STATUS SPM_V4V6SocketStorage(struct sockaddr_storage ip_sockaddr_storage, sa_family_t* family,
                                  struct in_addr *ip_address_v4, struct in6_addr *ip_address_v6)
{
    SYSTEM_STATUS  status = SPM_API_STATUS_OK;

    R_DBG(("Entry"));

    memset(ip_address_v4, 0, sizeof(struct in_addr));
    memset(ip_address_v6, 0, sizeof(struct in6_addr));

    if(ip_sockaddr_storage.ss_family == (sa_family_t)AF_INET6)
    {
        *family = (sa_family_t)AF_INET6;
        SPM_COMMON_V6SocketStorage(ip_address_v6,&ip_sockaddr_storage);
    }
    else if(ip_sockaddr_storage.ss_family == (sa_family_t)AF_INET)
    {
        *family = (sa_family_t)AF_INET;
        SPM_COMMON_V4SocketStorage(ip_address_v4, &ip_sockaddr_storage);
    }
    else
    {
        R_DBG(("Invalid Family %d",ip_sockaddr_storage.ss_family));
        status = SPM_API_STATUS_ERROR;
    }

    R_DBG(("Exit status 0x%x", status));
	
    return status;

}


/* used to check if a variable of type in6_addr or in6_addr is all zeros
 * IE invalid.
 */
bool isAllZeros(const void *p,uint32_t size)
{
    const uint8_t* ptr=p;
    bool all_zeros;

    do
    {
        size--;
    }
    while ( (size!=0U) && (ptr[size]==0U));

    all_zeros = ptr[size]==0U;

    return all_zeros;
}


/* @brief Converts struct sockaddr_storage IP address to struct in6_addr(IPV6).
 * @param[in]  ip_sockaddr_storage   IP address in struct sockaddr_storage format
 * @param[out] ip_in6_addr  points the location to store the converted ip_in6_addr address
 * @return None.
 */
void SPM_COMMON_V6SocketStorage(struct in6_addr *ip_in6_addr, const struct sockaddr_storage* ip_sockaddr_storage)
{
    struct sockaddr_in6 *p_addr;

    p_addr = (struct sockaddr_in6 *)(void *)(ip_sockaddr_storage);
    *ip_in6_addr = p_addr->sin6_addr;

}



/* @brief Converts struct sockaddr_storage IP address to struct in_addr(IPV4).
 * @param[in]  ip_sockaddr_storage   IP address in struct sockaddr_storage format
 * @param[out] ip_in_addr  points the location to store the converted in_addr address
 * @return None.
 */
void SPM_COMMON_V4SocketStorage(struct in_addr *ip_in_addr, const struct sockaddr_storage* ip_sockaddr_storage)
{
    struct sockaddr_in *p_addr;

    p_addr = (struct sockaddr_in *)(void *)(ip_sockaddr_storage);
    ip_in_addr->s_addr = p_addr->sin_addr.s_addr ;

}




static void GetV4Config(SPM_API_Network_V4 *nw_v4_config)
{
#ifdef ROHIT_DHCP
	/* Dhcp */
	nw_v4_config->isEnabled = TRUE;
	nw_v4_config->option = SPM_API_NETWORK_CONFIGV4_DHCP;

	strcpy(f_SPM_Network_Interface_Name, "eth0");
	
#else
	/* Static ip address */
	nw_v4_config->isEnabled = TRUE;
	nw_v4_config->option = SPM_API_NETWORK_CONFIGV4_STATIC;

    (void)inet_pton((int)AF_INET, "192.168.1.200", (void *)&(nw_v4_config->ip_address.s_addr));		

	nw_v4_config->prefix_len = 24;

    (void)inet_pton((int)AF_INET, "192.168.1.100", (void *)&(nw_v4_config->gateway.s_addr));

	strcpy(f_SPM_Network_Interface_Name, "eth0");

#endif
}

/*************************** V6 ***********************************/

void GetV6Config(SPM_API_Network_V6 *v6_config)
{	
	v6_config->isEnabled = TRUE;
	v6_config->option = SPM_API_NETWORK_CONFIGV6_STATIC;

	inet_pton((int)AF_INET6, "3ffe::1", (void*)(v6_config->ip_address.s6_addr));
	
	v6_config->prefix_len = 64;

	inet_pton((int)AF_INET6, "3fee::2", (void*)(v6_config->gateway.s6_addr));

	strcpy(f_SPM_Network_Interface_Name, "eth0");

}

void SPM_Network_AddMainV6Config(NCM_SESSION_Handle_t *l_main_sess)
{
    SPM_HSM_EVENT_IDX event_idx = SPM_NETWORK_EVENT_ERROR_TO_CLIENT;
    SYSTEM_STATUS status = SPM_API_STATUS_OK;
	SPM_API_Network_V6 v6_config;
	
    R_DBG(("SPM_Network_AddMainV6Config"));

	f_SPM_Network_Session_Handle = *l_main_sess;


    /* When adding a v6 configuration, we can have both v4 and v6 options set. If v4 option is also set, we configure the new v4
     * configuration. But if there is no change in a v4 configuration, we will only configure the new v6 option. Hence we wouldnt delete
     * both v4 and v6 in this case. we will only delete the configuration for which a change is to applied.
     */
//    event_idx = SPM_Network_AddMainV4Config();

	GetV6Config(&v6_config);

    if ((status = SPM_AddConfV6(SPM_API_NETWORK_CONNECTIVITY_TYPE_ETHERNET, &v6_config)) == SPM_API_STATUS_ERROR)
    {
        R_DBG(("SPM_AddConfV6 failed!"));
    }
    /* This need not be an error since we can could have a valid v4 configuration already */
    else if (status == SPM_API_STATUS_INVALID_PARAM)
    {
        R_DBG(("SPM_Network_AddMainV6Config - invalid config!"));
        if(event_idx != SPM_NETWORK_EVENT_NCM_CONFIG_APPLY)
        {
            event_idx = SPM_NETWORK_EVENT_NCM_CONFIG_CLOSE;
        }
    }
    else
    {
        R_DBG(("SPM_NETWORK_EVENT_NCM_CONFIG_APPLY"));
        event_idx = SPM_NETWORK_EVENT_NCM_CONFIG_APPLY;
    }
}


/* adds the V6 configuration to NCM
 * assumes that NCM configuration is already open
 */
static SYSTEM_STATUS SPM_AddConfV6( SPM_API_Network_ConnectivityType type, const SPM_API_Network_V6 *conf_ptr)
{
    SYSTEM_STATUS status = SPM_API_STATUS_OK;
    SYSTEM_STATUS ncm_status = NCM_STATUS_FAILURE;
    NCM_IP_AddressHandle_t  ifAddressHandle = 0U;
    struct sockaddr_storage  if_address;
    SPM_NETWORK_CONF_V46 *CurrentNCMConfPtr = NULL;

    R_DBG(("SPM_AddConfV6"));

    if (conf_ptr->isEnabled == true )
    {
        switch (conf_ptr->option )
        {
            case SPM_API_NETWORK_CONFIGV6_STATIC:
            case SPM_API_NETWORK_CONFIGV6_STATIC_PREFIX:
            {
                SPM_SocketStorageV6(&if_address,conf_ptr->ip_address);

                if ( NCM_IP_CreateAddressHandle(f_SPM_Network_Session_Handle,f_SPM_Network_Interface_Name[type], &ifAddressHandle) != NCM_STATUS_OK )
                {
                    R_DBG(("NCM_IP_CreateAddressHandle failed"));
                    status = SPM_API_STATUS_ERROR;
                }
                else
                {
                    f_v6_staticAddressHandle=ifAddressHandle; /* remember so we can get back */

                    if (conf_ptr->option == SPM_API_NETWORK_CONFIGV6_STATIC_PREFIX)
                    {
                        if ( NCM_IP_SetAddressByPrefix(f_SPM_Network_Session_Handle, ifAddressHandle,&if_address,(uint8_t)conf_ptr->prefix_len)!= NCM_STATUS_OK )
                        {
                            R_DBG(("NCM_IP_SetAddressByPrefix failed"));
                            status = SPM_API_STATUS_ERROR;
                        }

                    }
                    else
                    {
                        if ( SPM_didFailButAllowStatusExist(NCM_IP_SetAddress(f_SPM_Network_Session_Handle, ifAddressHandle,&if_address,(uint8_t)conf_ptr->prefix_len)) )
                        {
                            R_DBG(("NCM_IP_SetAddress failed"));
                            status = SPM_API_STATUS_ERROR;
                        }

                    }
                }
                status = SPM_AddGatewayConf(type, conf_ptr);

                if ( SPM_Network_SetDns() !=SPM_API_STATUS_OK )
                {
                    R_DBG(("SPM_Network_SetDns failed"));
                    status = SPM_API_STATUS_ERROR;
                }

            }
            break;

#if 0
            case SPM_API_NETWORK_CONFIGV6_STATELESS:
            {
                NCM_IP_AUTOCONF_Options_t optionalFlags = NCM_IP_AUTOCONF_OPTION_NONE;

                /* If new configuration was dynamic: */
                if(SPM_COMMON_GetConfig()->main_v6_autoconf_privacy_enabled == true)
                {
                    /* Privacy is excluded from this WP...NCM_IP_AUTOCONF_OPTION_PRIVACY_EXTENSION_FLAG */
                    optionalFlags = NCM_IP_AUTOCONF_OPTION_NONE;
                }
                else
                {
                }

                if ((ncm_status = NCM_IP_EnableAutoconf(f_SPM_Network_Session_Handle, f_SPM_Network_Interface_Name[type],optionalFlags)) != NCM_STATUS_OK)
                {
                    R_DBG(("ERROR in NCM_IP_EnableAutoconf, status = 0x%X", ncm_status));
                    status = SPM_API_STATUS_ERROR;
                }

                status = SPM_AddGatewayConf(type, conf_ptr);

                if (NCM_STATUS_OK != NCM_DNS_SetServers(f_SPM_Network_Session_Handle, NULL, 0U))
                {
                    R_DBG(("ERROR in NCM_DNS_SetServers, status = 0x%X", ncm_status));
                    status = SPM_API_STATUS_ERROR;
                }

                break;
            }
            case SPM_API_NETWORK_CONFIGV6_STATEFUL:
            {
                NCM_DHCPFlags_t     options = NCM_DHCP_GATEWAY|NCM_DHCP_DNS;
                /* If new configuration was dynamic: */
                if((ncm_status = NCM_IF_DHCP6_NegotiateLease(f_SPM_Network_Session_Handle, f_SPM_Network_Interface_Name[type], &options)) != NCM_STATUS_OK)
                {
                    R_DBG(("ERROR in NCM_IF_DHCP6_NegotiateLease"));
                    status = SPM_API_STATUS_ERROR;
                }
                break;
            }
#endif

            default:
                R_DBG(("Invalid option=%d", conf_ptr->option ));
                status = SPM_API_STATUS_ERROR;
                break;
        }

    }
    else
    {
        R_DBG(("Not enabled"));
        status = SPM_API_STATUS_INVALID_PARAM;
    }

#if 0
    if (status == SPM_API_STATUS_OK)
    {
        CurrentNCMConfPtr = SPM_Network_GetCurrentNCMConf();
        memcpy (&CurrentNCMConfPtr->v6, conf_ptr, sizeof(SPM_API_Network_V6));
    }
#endif

    ncm_status=ncm_status;

    return status;
}

void SPM_SocketStorageV6(struct sockaddr_storage *ncm_if_address, struct in6_addr ip_address)
{
    struct sockaddr_in6 *p_addr;

    memset(ncm_if_address, 0, sizeof(struct sockaddr_storage));
    ncm_if_address->ss_family = (sa_family_t)AF_INET6;
    p_addr = (struct sockaddr_in6 *)(void *)ncm_if_address;
    p_addr->sin6_addr = ip_address;

}

static SYSTEM_STATUS SPM_AddGatewayConf(SPM_API_Network_ConnectivityType type, const SPM_API_Network_V6 *conf_ptr)
{
    SYSTEM_STATUS status = SPM_API_STATUS_OK;
    struct sockaddr_storage  if_address;

    R_DBG(("SPM_AddGatewayConf"));

    if ( !isAllZeros(&(conf_ptr->gateway),sizeof(conf_ptr->gateway)))
    {
        NCM_Route_t ncm_route;
        NCM_RouteHandle_t routeHandle;

        /* now add route and static source address of that route */
        if (  NCM_ROUTES_CreateRouteHandle(f_SPM_Network_Session_Handle,&routeHandle) != NCM_STATUS_OK )
        {
            R_DBG(("NCM_ROUTES_CreateRouteHandle failed"));
            status = SPM_API_STATUS_ERROR;
        }
        else if ( conf_ptr->option == SPM_API_NETWORK_CONFIGV6_STATIC)
        {
            /* repeating line of code from above but it stops a LINT error */
            SPM_SocketStorageV6(&if_address,conf_ptr->ip_address);
            if ( NCM_ROUTES_SetSourceAddress(f_SPM_Network_Session_Handle,routeHandle,&if_address)!= NCM_STATUS_OK )
            {
                R_DBG(("NCM_ROUTES_SetSourceAddress failed"));
                status = SPM_API_STATUS_ERROR;
            }
        }
        else
        {
            /* dummy comment */
        }

        /* We have valid gateway to config */
        memset(&ncm_route, 0, sizeof(ncm_route));
        (void)strncpy((char *)&(ncm_route.interface[0]), f_SPM_Network_Interface_Name[type], (size_t)IF_NAMESIZE);
        ncm_route.destination.ss_family = (sa_family_t)AF_INET6;
        ncm_route.netmask.ss_family = (sa_family_t)AF_INET6;

        ncm_route.flags = (NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_GATEWAY|NCM_ROUTE_FLAG_INTERFACE);
        SPM_SocketStorageV6(&ncm_route.gateway,conf_ptr->gateway);
        /* NCM_STATUS_EXIST or NCM_STATUS_OK should both be ok here */
        if  ( SPM_didFailButAllowStatusExist(NCM_ROUTES_SetRoute(f_SPM_Network_Session_Handle,routeHandle,&ncm_route) ) )
        {
            R_DBG(("NCM_ROUTES_SetRoute failed"));
            status = SPM_API_STATUS_ERROR;
        }
    }
    else
    {
        R_DBG(("SPM_AddGatewayConf failed"));
    }


    return status;
}


/**
 * @brief Gets the pointer to the SPM configuration
 *
 * @return Pointer to SPM configuration structure
 */
 #if 0
SPM_CONFIG_STRUCT* SPM_COMMON_GetConfig(void)
{
    return &f_spm_config;
}
#endif

