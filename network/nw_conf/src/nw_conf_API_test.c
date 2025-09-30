/**
 ******************************************************************
 *
 * Copyright (c) CISCO Video Technology 2016-2017
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * CISCO Video Technology and may not be used except in accordance
 * with the termsof the licence that you have entered into with CISCO
 * Video Technology. Use of this material without an express licence
 * from CISCO Video Technology shall be an infringement of copyright
 * and any other intellectual property rights that may be incorporated
 * with this material.
 *
 ******************************************************************
 */

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <nw_conf.h>
NCM_IF_Name_t test_ifName = "eth0"; /* testing eth0 the local interface */
uint32_t testEthernetStatuUserTag=0xfe81; /* juest an increment of link local address */
NETWORK_LISTENER_HANDLE test_handle = 0;

extern NETWORK_SESSION_HANDLE nwc_session_handle;
extern void test_nw_Conf_APIs(void);

#ifdef NWC_PRINTF
extern void get_ip_str( struct sockaddr *socket_address, char* string_buff, size_t maxlen);
#endif

NETWORK_SESSION_HANDLE testSsessionHandle;
uint32_t  sessionUserContext = 0xdeaddead;
static void test_NETWORK_ETHERNET_LISTENER(NETWORK_ETHERNET_STATUS l_status, uint32_t user_tag);
static void test_NETWORK_SESSION_LISTENER(NETWORK_SESSION_HANDLE sHandle,NETWORK_SESSION_EVENT_DATA *sessionEventData, void* userContext);
static void testFunctionToDeregister(void);




void test_NETWORK_ETHERNET_LISTENER(NETWORK_ETHERNET_STATUS l_status, uint32_t user_tag)
{
    //NWC_LOG_INFO(("\t\Callback test_NETWORK_ETHERNET_LISTENER is called"));

    if(testEthernetStatuUserTag == user_tag )
    {
        NWC_LOG_INFO(("ETHERNET STATUS LISTNERE Notificaiton IS VALID with STATE : %u",l_status));
    }
    else
    {
        NWC_LOG_INFO(("ETHERNET STATUS LISTNERE Notificaiton IS With INVALID TAG %u Actual Tag is %u",user_tag,testEthernetStatuUserTag));
    }
}


static void test_NETWORK_SESSION_LISTENER(NETWORK_SESSION_HANDLE sHandle,
                              NETWORK_SESSION_EVENT_DATA *sessionEventData, void* userContext)
{
    NWC_LOG_INFO(("\nCallback test_NETWORK_SESSION_LISTENER is called"));
    NWC_LOG_INFO(("sessionHandle = %u sessionEventData = %#x userContext = %#x", sHandle,sessionEventData,userContext));
    if( (sHandle != testSsessionHandle))
    {
        NWC_LOG_ERROR(("Unknown Session Handle Not handling the notification"));
        return;
    }
    NWC_LOG_INFO(("NWC reported event %x ",sessionEventData->event, sessionEventData->data.interface));
    switch(sessionEventData->event)
    {
        case NETWORK_SESSION_EVENT_ETHERNET_CABLE_PLUGGED:
        {
            NWC_LOG_INFO(("Recieved %x for interface %s",sessionEventData->event,sessionEventData->data.interface));
        }
        break;        
        case NETWORK_SESSION_EVENT_ETHERNET_CABLE_UNPLUGGED:
        {
            NWC_LOG_INFO(("NCM reported event %x for interface %s",sessionEventData->event,sessionEventData->data.interface));
        }
        break;
        default:
            NWC_LOG_ERROR(("Unknown event notification from NCM.....!"));
            /* not expected to come here*/
        break;
    }
}


/**@brief This function can be called to perform deregistering of all handlers. */
void testFunctionToDeregister()
{
    SYSTEM_STATUS l_st = NWC_STATUS_ERROR;
    
    NWC_LOG_INFO(("\t\tCalling ETHERNET DEREGISTER "));
    l_st = APINetworkDeregisterEthernetListener(test_handle);
    if(l_st  == NWC_STATUS_OK)
    {
        NWC_LOG_INFO(("APINetworkDeregisterEthernetListener Deregister  successfull"));    
    }
    else
    {
        NWC_LOG_INFO(("ERROR: APINetworkDeregisterEthernetListener Deregister failed %d",l_st));
    }
        NWC_LOG_INFO(("\t\tCalling CALL DESTROY SESSION FUNCTION"));

    l_st = APINetworkDestroySession(testSsessionHandle);
    if(l_st  == NWC_STATUS_OK)
    {
        NWC_LOG_INFO(("APINetworkDestroySession  Destroy Session is SUCCESSFULL"));    
    }
    else
    {
        NWC_LOG_INFO(("ERROR: APINetworkDestroySession call failed, Value of  SsessionHandle = %x, Status %d",testSsessionHandle,l_st));
    }
}
/**@brief This function is used to test all the API's of NW-Conf wrapper */
void test_nw_Conf_APIs()
    {
    
        SYSTEM_STATUS l_st = NWC_STATUS_ERROR;
        NWC_LOG_FN_ENTRY("\t\t\t\test_nw_Conf_APIs");
        NWC_LOG_INFO(("*************************************************************************************************************"));
        NWC_LOG_INFO(("*************************************************************************************************************"));
        NWC_LOG_INFO(("\t\t\t\t Verification of NWC APIs "));
        NWC_LOG_INFO(("*************************************************************************************************************"));
        NWC_LOG_INFO(("*************************************************************************************************************"));
    
        NWC_LOG_INFO(("calling NCM_Init    = %u",l_st));    
    
        l_st =    NW_ConfigInit() ;
        
        NETWORK_ETHERNET_STATUS connStat = NETWORK_ETHERNET_UNDEF;

        l_st = APINetworkGetEthernetStatus(test_ifName, &connStat);
        
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetEthernetStatus    successfull CONNECTION Status  = %u",connStat));    
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetEthernetStatus call failed %d",l_st));
        }
                        
        NWC_LOG_INFO(("\t\tCalling NETWORK_CONNECTION FUNCTION"));
        NETWORK_CONNECTION_STATUS test_connStat = NETWORK_CONNECTION_UNDEF;
        
        
    
        l_st = APINetworkGetConnectionStatus(test_ifName, &test_connStat);
    

        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetConnectionStatus    successfull CONNECTION Status  = %u",test_connStat));    
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetConnectionStatus call failed %d",l_st));
        }
    
    
    
        NWC_LOG_INFO(("\t\tCalling ETHERNET MAC ADDRESS GET FUNCTION"));
        NETWORK_MACADDRESS test_mac_address;
        memset(test_mac_address,0,sizeof(NETWORK_MACADDRESS));
        l_st = APINetworkGetMacAddress(test_ifName, test_mac_address);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetMacAddress    successfull  MAC Address is : "));    
                        NWC_LOG_INFO(("%02x:%02x:%02x:%02x:%02x:%02x.",
                        test_mac_address[0],
                        test_mac_address [1],
                        test_mac_address [2],
                        test_mac_address [3],
                        test_mac_address [4],
                        test_mac_address [5]));     
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetMacAddress call failed %d",l_st));
        }
    
        NWC_LOG_INFO(("Calling ETHERNET REGISTER LISTENER "));
    
        l_st  = APINetworkRegisterEthernetListener(test_ifName, test_NETWORK_ETHERNET_LISTENER,testEthernetStatuUserTag,&test_handle);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkRegisterEthernetListener Register    successfull")); 
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkRegisterEthernetListener Register failed %d",l_st));
        }
    
    
        NWC_LOG_INFO(("\t\tCalling NCM CREATE SESSION FUNCTION"));
    
        l_st = APINetworkCreateSession(&testSsessionHandle,(NETWORK_SESSION_LISTENER)test_NETWORK_SESSION_LISTENER,(void *)sessionUserContext);
    
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkCreateSession    successfull SsessionHandle = %u",testSsessionHandle));    
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkCreateSession call failed %d",l_st));
        }
    
        NWC_LOG_INFO(("\t\tCalling NETWORK MONITOR FUNCTION "));
    
        NETWORK_SESSION_EVENT_DATA test_network_events[2];
        memset(test_network_events,0, 2*sizeof(NETWORK_SESSION_EVENT_DATA));
    
        /* Check for the Event Plugged state */
        test_network_events[0].event = NETWORK_SESSION_EVENT_ETHERNET_CABLE_PLUGGED;
        strncpy(test_network_events[0].data.interface,test_ifName,IF_NAMESIZE);
    
        /* Check for the Event unPlugged state */
        test_network_events[1].event = NETWORK_SESSION_EVENT_ETHERNET_CABLE_UNPLUGGED;
        strncpy(test_network_events[1].data.interface,test_ifName,IF_NAMESIZE);
    
        l_st = APINetworkMonitorEvents(testSsessionHandle, test_network_events,2);
        if(l_st  == NWC_STATUS_OK)
        {
        NWC_LOG_INFO(("APINetworkMonitorEvents    successfull testSsessionHandle     = %u",testSsessionHandle));    
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkMonitorEvents call failed %d",l_st));
        }
                    
        NWC_LOG_INFO(("\t\tCalling NETWORK_CONNECTION_STATISTICS "));    
    
    
        /* story 3 testing*/
    
        NETWORK_CONNECTION_STATISTICS connection_stats;
        NWC_LOG_INFO(("\t\tCalling GET CONNECTION STATISTICS FUNCTION "));
        l_st = APINetworkGetConnectionStatistics(test_ifName, &connection_stats);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetConnectionStatistics  successfull  = %u",l_st));
            NWC_LOG_INFO(("The returned statistics of the interface \"%s\" are:", test_ifName));
            NWC_LOG_INFO(("Number of bytes transmitted: %u.", connection_stats.tx.bytes));
            NWC_LOG_INFO(("Number of packets sent: %u.",  connection_stats.tx.packetsSent));
            NWC_LOG_INFO(("Number of erroneous transmissions: %u.", connection_stats.tx.packetErrors));
            NWC_LOG_INFO(("Number of packets dropped due to the transmission queue being full: %u.",connection_stats.tx.packetsDropped));
            NWC_LOG_INFO(("Number of collisions on transmission: %u.",    connection_stats.tx.collisions));
            NWC_LOG_INFO(("Number of bytes received: %u.", connection_stats.rx.bytes));
            NWC_LOG_INFO(("Number of packets received: %u.",connection_stats.rx.packetsReceived));
            NWC_LOG_INFO(("Number of erroneous receptions: %u.",connection_stats.rx.packetErrors));
            NWC_LOG_INFO(("Number of packets dropped due to the receive queue being full: %u.",connection_stats.rx.packetsDropped));
            NWC_LOG_INFO(("Number of multicast packets received: %u.", connection_stats.rx.multicast));
    
            NWC_LOG_INFO((" NCM_SESSION_GetUptime uptime  == %d",connection_stats.connection_uptime));
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetConnectionStatistics call failed %d",l_st));
        }    
                
        uint32_t numInterfaces = 3;
        NETWORK_INTERFACE  n_interfaces[numInterfaces];
        uint32_t numInterfacesReturned = 0;
        uint32_t index_t = 0;
        memset(n_interfaces,0,(numInterfaces)*sizeof(NETWORK_INTERFACE));
        NWC_LOG_INFO(("\t\tCalling GET INTERFACE BY TYPE  FUNCTION "));
        l_st = APINetworkGetInterfacesByType(testSsessionHandle, &n_interfaces[0],numInterfaces,&numInterfacesReturned,NETWORK_CONNECTIVITY_TYPE_ETHERNET,NCM_IF_ACCESS_ALL_METHODS);
    
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetInterfacesByType  successfull  = %u",l_st));
            for(index_t = 0; index_t < numInterfacesReturned; index_t++)
            {                    
                NWC_LOG_INFO(("APINetworkGetInterfaces : index:%d Interfaces Name  :%s Interface type  :%d    Access Method  :%d ",index_t,n_interfaces[index_t].ifName,n_interfaces[index_t].ifType,n_interfaces[index_t].accessMethod));
            }
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetInterfacesByType call failed %d",l_st));
        }
    
    
        NETWORK_INTERFACE  interface;
        NWC_LOG_INFO(("\t\tCalling GET INTERFACE BY NAME  FUNCTION "));
    
        l_st = APINetworkGetInterfaceByName(testSsessionHandle,test_ifName,&interface);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetInterfaceByName  successfull  = %u",l_st));
            NWC_LOG_INFO(("The interface is name \"%s\", type %u, access method %u.",
                        interface.ifName, interface.ifType, interface.accessMethod));
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetInterfaceByName call failed %d",l_st));
        }
            
        /* story 1 testing*/
    
    
        uint32_t numInterfaces1 = 3;
        NETWORK_INTERFACE  n_interfaces1[numInterfaces1];
        uint32_t numInterfacesReturned1 = 0;
        uint32_t l_index = 0;
        
        NWC_LOG_INFO(("\t\tCalling GET NETWORK GET INTERFACES FUNCTION "));
                
        l_st= APINetworkGetInterfaces(testSsessionHandle,&n_interfaces1[0],numInterfaces1,&numInterfacesReturned1,NCM_IF_ACCESS_ALL_METHODS);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetInterfaces    successfull = %u",l_st));
            for(l_index = 0; l_index < numInterfacesReturned1 ; l_index++)
            {                                                
                NWC_LOG_INFO(("APINetworkGetInterfaces :Interfaces Name  :%s Interface type  :%d  Access Method  :%d ",n_interfaces1[l_index].ifName,n_interfaces1[l_index].ifType,n_interfaces1[l_index].accessMethod));
            }
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetInterfaces call failed %d",l_st));
        }
    
        uint32_t  ifNumAddressesReturned = 0;
        NETWORK_ADDRESS ifAddresses[NETWORK_MAX_IP_ADDRESS];
        char address_string_ip_address_test [INET6_ADDRSTRLEN];
        char address_string_ip_destination_test [INET6_ADDRSTRLEN];
    
        NWC_LOG_INFO(("\t\tCalling GET NETWORK GET INTERFACE ADRESSES FUNCTION "));
        
        l_st = APINetworkGetInterfaceAdresses(testSsessionHandle,test_ifName, &ifAddresses[0],NETWORK_MAX_IP_ADDRESS,&ifNumAddressesReturned,NETWORK_FILTER_ALL_ENTRIES);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetInterfaceAdresses    successfull = %u",l_st)); 
            
            for(l_index = 0; l_index < ifNumAddressesReturned ; l_index++)
            {
#ifdef NWC_PRINTF                
                get_ip_str((struct sockaddr *)(&(ifAddresses[l_index].address)), &address_string_ip_address_test, INET6_ADDRSTRLEN);
                get_ip_str((struct sockaddr *)(&(ifAddresses[l_index].destination)), &address_string_ip_destination_test, INET6_ADDRSTRLEN);
                
                NWC_LOG_INFO(("TEST APINetworkGetInterfaceAdresses ifNumAddressesReturned = %d, address  :%s destination address  :%s prefixlenght : %d  ", ifNumAddressesReturned, 
                                                                        address_string_ip_address_test, address_string_ip_destination_test,ifAddresses[l_index].prefixLength));
#endif
            }
            
        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetInterfaceAdresses call failed %d",l_st));
        }
    
        NETWORK_CONNECTION_CONFIG_V6 network_config_v6;
        char ip_address_string [INET6_ADDRSTRLEN];
        int32_t v6_index=0;
        NWC_LOG_INFO(("\t\tCalling GET NETWORK GET NETWORK CONNECTION  CONFIGV6 FUNCTION "));
        
        l_st = APINetworkGetNetworkConnectionConfigV6(test_ifName, &network_config_v6);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV6  successfull    = %u",l_st)); 
            NWC_LOG_INFO((" isEnabled ==%d    ",network_config_v6.isEnabled));
            NWC_LOG_INFO((" prefix_len ==%d  ",network_config_v6.prefix_len));
#ifdef NWC_PRINTF            
            for(v6_index = 0; v6_index < 2; v6_index++)
            {
                convert_ip_str(AF_INET6,(void *)(&(network_config_v6.ip_address[v6_index].sin6_addr)), &ip_address_string[0], INET6_ADDRSTRLEN );
                NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV6  IP ADDRESS    ==%s ",ip_address_string)); 

              
            }
            for(v6_index = 0; v6_index < 2; v6_index++)
            {
                convert_ip_str(AF_INET6,(void *)(&(network_config_v6.dns_servers[v6_index])), &ip_address_string[0], INET6_ADDRSTRLEN );
                NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV6 NCM_DNS_GetServers === %s ",ip_address_string));
            }
                convert_ip_str(AF_INET6,(void *)(&(network_config_v6.gateway)), &ip_address_string[0], INET6_ADDRSTRLEN );
                NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV6 NCM_IP_GetGateway === %s ",ip_address_string));
#endif

        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetNetworkConnectionConfigV6 call failed %d",l_st));
        }


        NETWORK_CONNECTION_CONFIG_V4 network_config_v4;
        char ip4_address_string [INET6_ADDRSTRLEN];
        int32_t v4_index=0;

        NWC_LOG_INFO(("\t\tCalling GET NETWORK GET NETWORK CONNECTION  CONFIGV4 FUNCTION "));
        
        l_st = APINetworkGetNetworkConnectionConfigV4(test_ifName, &network_config_v4);
        if(l_st  == NWC_STATUS_OK)
        {
            NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV4  successfull    = %u",l_st));			
            NWC_LOG_INFO((" isEnabled ==%d    ",network_config_v4.isEnabled));			
#ifdef NWC_PRINTF            
            convert_ip_str(AF_INET,(void *)(&(network_config_v4.ip_address)), &ip4_address_string[0], INET_ADDRSTRLEN );

            NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV4 ip_address === %s ",ip4_address_string));

            convert_ip_str(AF_INET,(void *)(&(network_config_v4.gateway)), &ip4_address_string[0], INET_ADDRSTRLEN );
            NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV4 NCM_IP_GetGateway === %s ",ip4_address_string));
            for(l_index = 0; l_index < 2 ; l_index++)
            {     
            convert_ip_str(AF_INET,(void *)(&(network_config_v4.dns_servers[l_index])), &ip4_address_string[0], INET_ADDRSTRLEN );
            NWC_LOG_INFO(("APINetworkGetNetworkConnectionConfigV4 NCM_DNS_GetServers === %s ",ip4_address_string));
            }
#endif

        }
        else
        {
            NWC_LOG_INFO(("ERROR: APINetworkGetNetworkConnectionConfigV6 call failed %d",l_st));
        }
        
    }


/* End of the File */
