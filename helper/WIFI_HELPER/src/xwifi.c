/**
*    @file xwifi.c
*
*    Copyright (c) NDS Limited 2011
*
*    P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*    The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*    of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*
*/


/*****************************************************************************\
  Include files
\*****************************************************************************/

#include <net/if.h>
#include "nds/xwifi.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <pthread.h>


#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
/*
#include <sys/un.h>

#include <sys/fcntl.h>
*/

#include "wifi_handler.h"
#include "wifi_manager.h"
#include "wifi_timer.h"
#include "wifi_pae.h"
#include "wifi_wps.h"
#include "wifi_poll_handler.h"
#include "wifi_event_manager.h"

#ifdef __cplusplus
extern "C"  
{
#endif


#ifndef FUSION_WIFI_SUPPORTED
/*
    Stub implementation of the WiFi Helper APIs
*/
    #define WIFIH_STUB_INFO(fmt) \
        do{ \
            printf("WIFI_HELPER: info: %s(%d): ", __FUNCTION__, __LINE__); \
            printf("FUSION_WIFI_SUPPORTED macro not defined : function stubbed \n"); \
        }while(0)
    /* empty implementation for all the wifi helper API functions */
    int32_t xwifi_initialise(const int priority){ WIFIH_STUB_INFO(); return -1;}
    void xwifi_terminate(void){WIFIH_STUB_INFO(); }
    int xwifi_open_event_queue(int * const fd){ WIFIH_STUB_INFO();return -1;}
    void xwifi_close_event_queue(const int fd) {WIFIH_STUB_INFO(); }
    int32_t xwifi_subscribe_events(const int fd, const uint32_t events) { WIFIH_STUB_INFO(); return -1;}
    int32_t xwifi_get_capabilities(const XWifiIfName ifName, XWifiCapabilities * const capabilites) {WIFIH_STUB_INFO();  return -1;}
    int32_t xwifi_interface_configure(const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig){ WIFIH_STUB_INFO(); return -1;}
    int32_t xwifi_get_event(const int fd, XWifiEvent * const event) {WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_scan_request(const XWifiIfName ifName, uint8_t  band){WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_abort_scan_request(const XWifiIfName ifName){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_get_num_scan_result_entries(const XWifiIfName   ifName, uint32_t * const numEntries) { WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_scan_retrieve_results(const XWifiIfName   ifName, uint32_t index, XWifiScanInfo * ScanInfo) { WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_connect(const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_disconnect(const XWifiIfName ifName) { WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_power_control(const XWifiIfName ifName,const uint32_t powerState){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_wps_initiate_registration (const XWifiIfName ifName,const XWifiRegister *registerInfo){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_wps_cancel_registration(const XWifiIfName ifName){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_wps_get_credentials (const XWifiIfName ifName, XWifiCredentials * const credentials){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_wps_generate_dev_pwd (const XWifiIfName ifName, XWifiDevicePwd * const devicePwd) { WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_configure (const XWifiIfName ifName,const XWifiAPConfig config){WIFIH_STUB_INFO(); return -1;}
    int32_t xwifi_get_access_point_info (const XWifiIfName ifName,const XWifiMacAddress BSSID, XWifiAPInformation  * const APInfo){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_get_num_associated_devices (const XWifiIfName ifName,uint32_t* const numDevices){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_get_associated_device_addr (const XWifiIfName ifName,uint32_t index,XWifiMacAddress* addr){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_configure_access_control_list (const XWifiIfName ifName,const uint8_t enable,XWifiAPACL * const accessControlList){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_get_num_denied_sta (const XWifiIfName ifName,uint32_t * numDeniedSTA){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_retrieve_denied_sta_list(const XWifiIfName ifName,uint32_t numDeniedSTA,XWifiMacAddress * deniedList){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_ap_reset_denied_sta_list (const XWifiIfName ifName){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_wps_initiate_registration_ex(const XWifiIfName ifName,const XWifiRegisterEx *registerInfo){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_get_connection_info(const XWifiIfName ifName, XWifiAP * const AP){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_get_diagnostics_caps(const XWifiIfName ifName, uint32_t * const diagnosticTypes){ WIFIH_STUB_INFO(); return -1; }
    int32_t xwifi_get_diagnostic(const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData){ WIFIH_STUB_INFO(); return -1; }
#else

#define WIFI_HELPER_VERSION_STR     "F77.0.1.MED"
#define WIFI_HELPER_RELEASE_DATE    "27-Jan-15"

#define WIFI_EVENT_FIFO_FILE_NAME   "/fifo/wifi_fifo"

#ifdef WIFI_HELPER_DEBUG
    static bool s_isWiFiHelperInitialized = false;
#endif

/**
*   @brief Wifi Event Queue. This queue is used to store the wifi events to be fired to the client.
*/


WifiEventQueue wifiEventQueue[WIFI_EVENT_QUEUE_DEPTH];

/**
*   @brief Wifi Event Queue read index
*/
int iEventQReadIndex = 0;

/**
*   @brief Wifi Event Queue write index
*/
int iEventQWriteIndex = 0;

/**
*   @brief Number of events in the Wifi Event Queue
*/
int iNoOfEventsQd = 0;


/**
*   @brief WiFi Event Mask
*/
uint32_t xWiFiClientEventMask = 0u;

/*static variables */

/**
*   @brief Event Queue Pipe Fds
*/
static int xWifiClientPipeFd[2] = { (-1), (-1) };


/**
*   @brief Mutex for protecting the xWiFiClientEventMask
*/
static pthread_mutex_t xWiFiClientMutex = PTHREAD_MUTEX_INITIALIZER;

/**
*   @brief Mutex for protecting the WiFi Event Queue
*/
pthread_mutex_t xWiFiEventMutex = PTHREAD_MUTEX_INITIALIZER;


/**
*   @brief Variable to store the NULL Mac
*/
const XWifiMacAddress xwifi_bss_any = {0};


uint8_t noOfScanIterations = 0;

extern int wifi_pae_l2_data_handler(int paeL2Fd);

#define CONFIG_DRIVER_DEFAULT_INDEX -1


/**
*   @brief Initialise the WiFi API library before any other API library functions can be called
*   @param[in] priority - thread priority to be used by this library for any thread created. 
*   
*   @return 0 on success and -1 on failure.
*/
int32_t xwifi_initialise(const int priority)
{
    int res = -1;

    WIFIH_ENTER();
    WIFIH_INFO(("Initializing WiFi Helper : Version = [%s] : Release date = [%s]",WIFI_HELPER_VERSION_STR,WIFI_HELPER_RELEASE_DATE));

    do
    {
        errno = ENOMEM; 
        #ifdef WIFI_HELPER_DEBUG
            E_CND_BREAK(s_isWiFiHelperInitialized == true);
        #endif


        #ifdef WIFI_HELPER_DEBUG
            s_isWiFiHelperInitialized = true;
        #endif

        res = wifi_manager_init(priority);
        E_CND_BREAK(res);
        
        /* initialise the wifi handle and wifi manager */
        res = wifi_helper_init(priority,&xWifiClientPipeFd[WRITE_FD],CONFIG_DRIVER_DEFAULT_INDEX);

        if(res)
        {
            /* wifi_helper_init failed. Terminate the WiFi Manager thread */
            wifi_manager_terminate();
        }
        E_CND_BREAK(res);

        
        
        WIFIH_INFO(("Initialized WiFi Helper Successfully"));       

    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function terminates the WiFi Helper library. 
*           This function returns after cleaning up of the resources and the wifi manager thread is terminated
*           successfully.
*/
void xwifi_terminate(void)
{
    WIFIH_ENTER();
    WIFIH_INFO(("Terminating WiFi Helper"));

    do
    {
        #ifdef WIFI_HELPER_DEBUG
            E_CND_BREAK(s_isWiFiHelperInitialized == false);
        #endif


        #ifdef WIFI_HELPER_DEBUG
            s_isWiFiHelperInitialized = false;
        #endif

        /* terminate the wifi manager */
        wifi_manager_terminate();

        WIFIH_INFO(("Terminated WiFi Helper successfully"));

        
    }while(0);
    
    WIFIH_EXIT_VOID();
}

/**
*   @brief Open the event queue and return a file descriptor to the client 
*   @param[out] fd - out parameter in which the file descriptor is stored.
*   The file descriptor can be used by the client to poll for events from this API library. 
*
*   @see xwifi_close_event_queue
*   @sa xwifi_subscribe_events
*   @sa xwifi_get_event
*
*   @return 0 on success, -1 on failure
*
*/
int xwifi_open_event_queue(int * const fd)
{
    int res = 0;
    
    WIFIH_ENTER();

    /*initialize the Event Queue */

    do
    {
        for(res = 0; res < WIFI_EVENT_QUEUE_DEPTH; res++)
        {
            memset(&wifiEventQueue[res],0,sizeof(WifiEventQueue));      
            wifiEventQueue[res].isFree = true;
        }

        /*create pipe for passing device notification to client */
        res = wifih_create_fifo(xWifiClientPipeFd,WIFI_EVENT_FIFO_FILE_NAME);
        E_CND_BREAK(res);

        /*return the FD. The client will listen for notifications on this FD.*/
        *fd = xWifiClientPipeFd[READ_FD];
        
  
    }while(0);

    if(res)
    {
        errno = ENOMEM;
    }
     
    WIFIH_EXIT((res));
    return res;  
}



/**
*   @brief Close the event queue previously opened using xwifi_open_event_queue
*
*   The file descriptor previosly opened by the client is closed. All event subscriptions are cancelled and
*   any pending events are cleared .
*
*   @param[in] fd - file descriptor of the event queue to be closed
*   @see xwifi_open_event_queue
*   @sa xwifi_subscribe_events
*   @sa xwifi_get_event
*   @return void
*
*/
void xwifi_close_event_queue(const int fd)
{
    WIFIH_ENTER();

    do
    {
        #ifdef WIFI_HELPER_DEBUG
            E_CND_BREAK((fd != xWifiClientPipeFd[READ_FD]));
        #endif
        /*Close the client fd */
        close(fd);

        /*close write end of the pipe */
        close(xWifiClientPipeFd[WRITE_FD]);

        xWifiClientPipeFd[WRITE_FD] = -1;
        xWifiClientPipeFd[READ_FD] = -1;

    }while(0);
    WIFIH_EXIT_VOID();  
}


/**
*   @brief Subscribe to the events that the WiFi library can report to the client.
*
*   This client is reported of the events which it subsribes to using this function.
*   
*   @param[in] fd - file descriptor of the event queue
*   @param[in] eventMask - A bitmask of events to be subscribed for. Zero or more of the XWIFI_EVENT_* constants.
*
*   @see xwifi_open_event_queue
*   @sa xwifi_close_event_queue
*   @sa xwifi_get_event
*
*   @return On success returns 0, else returns -1
*
*/
int32_t xwifi_subscribe_events(const int fd, const uint32_t events)
{
    int res = 0;
    WIFIH_ENTER();

    res = pthread_mutex_lock(&xWiFiClientMutex);
    E_CND(res);
    xWiFiClientEventMask = events;
    pthread_mutex_unlock(&xWiFiClientMutex);

E_EXIT:

    if(res != 0)
    {
        errno = ENOMEM;
        res = -1;
    }
    
    WIFIH_EXIT(res);
    return res; 
}

/**
*   @brief This function gets the capabilities of the Wifi interface 
*
*          This function is the starting point of the life cycle of the Wifi interface. 
*          When this function is called, the wifi interface is added to the Wifi Interface list if not 
*          already present.
*   @param[in] ifName - interface name whose capabilities has to be retrieved
*   @param[out] capabilities - structure in which the interface capabilities are stored
*
*   @return 0 on success, -1 on failure
*/
int32_t xwifi_get_capabilities(const XWifiIfName ifName, XWifiCapabilities * const capabilites) 
{ 
    int res = -1;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();

    do
    {
        WIFIH_INFO(("ifName = [%s]",ifName));

        /* check if the wifi interface is present in the wifi interface list or not */ 
        ifaceObject = getWifiInterfaceObject(ifName);

        if(ifaceObject)
        {
            WIFIH_INFO(("ifaceObject = [%p] : Interface state = [%d]",ifaceObject,ifaceObject->state));
            /* interface object is already in the list. Check if the wifi device was plugged out and pluged in */
            if(if_nametoindex(ifName) == ifaceObject->ifIndex)  
            {
                              
                res = 0;

                if(ifaceObject->state != WIFI_STATE_GETTING_CAPABILITIES)
                {
                     WIFIH_INFO(("Interface object present in the list, copying the capabilities"));
                    /* interface object is not plugged out and plugged in, so just copy the capabilities and return */
                    memcpy(capabilites,&ifaceObject->wifiCapabilities,sizeof(XWifiCapabilities));
                    break;
                }
                else
                {
                   WIFIH_INFO(("Interface [%s] is still in getting capabilities state, Getting the capabilities from the driver",ifName));
                   
                } 
            }

            /* 
                interface object is plugged out and plugged in. 
                So we need to delete the interface object and add it again.
                wifi_interface_add function takes care of this 
            */
  
        }
        
        /* interface object is not in the interface list. So add it into the interface list*/
       
        res = wifi_interface_add(ifName);
        E_CND_BREAK(res);

        
        /* retrieve the interface object for this wifi interface */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        
        /* set the state of this iface object to WIFI_STATE_GETTING_CAPABILITIES */
        
        ifaceObject->state = WIFI_STATE_GETTING_CAPABILITIES;
        res = ifaceObject->configOps->get_interface_capabilities(ifName,capabilites);   
		if(res)
		{
		    ifaceObject->state = WIFI_STATE_GETTING_CAPABILITIES;
			E_CND_BREAK(res);
		}

        /* Generate the UUID for this device */
        wifi_generate_uuid(ifaceObject);
        /* copy the capabilities into the ifaceObject */
        memcpy(&ifaceObject->wifiCapabilities,capabilites,sizeof(XWifiCapabilities));

        #ifdef WIFI_SUPP_SM_SUPPORT
        /* register the wpa key fnptr and set port authorized fnptr with supplicant state machine */
        wifi_supp_set_install_keys_fnptr(ifName,ifaceObject->configOps->install_wps_keys);
        wifi_supp_set_port_authorized_fnptr(ifName, ifaceObject->configOps->set_port_authorized);        
        #endif
        
        /* power off the device and set the interface state to WIFI_STATE_POWERED_OFF */
        if(ifaceObject->configOps->power_control)
        {
            ifaceObject->configOps->power_control(ifName,XWIFI_POWER_OFF);
        }

        ifaceObject->state = WIFI_STATE_POWERED_OFF;
        /* client has to configure the interface and power on to have it working */
    }while(0);


    WIFIH_EXIT(res);
    return res;
}

/**
*   @brief
*   @param[in] ifName -  The name of the wireless network interface
*   @param[in] interfaceConfig - Configuration parameters to be set on the wireless network interface.
*
*   @return 0 on success, -1 on failure 
*/ 
int32_t xwifi_interface_configure(const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig)
{
    int32_t res=-1;
    WifiIfaceObject *ifaceObject;

    WIFIH_ENTER();
    do
    {
        WIFIH_INFO(("ifName[%s] operatingMode[%x] regulatoryDomain[%s]",ifName,
                    interfaceConfig.operatingMode,interfaceConfig.regulatoryDomain));
          
         /* check if the wifi interface is present in the wifi interface list or not */ 
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        WIFIH_INFO(("ifName[%s] State[%X]",ifName,ifaceObject->state));
        /* to configure the interface, the wifi state should be powered off */
        E_CND_BREAK((ifaceObject->state != WIFI_STATE_POWERED_OFF)&&(ifaceObject->state != WIFI_STATE_CONFIGURED_MANAGED));

        /* iface object is present in the list. configure the inteface */
        res = ifaceObject->configOps->interface_configure(ifName,interfaceConfig);
        E_CND_BREAK(res);

        /* set the interface to CONFIG_MANGED or CONFIG_MASTER */
        ifaceObject->configuredMode = interfaceConfig.operatingMode;

        /* copy the regulatory domain */
        memcpy(&ifaceObject->regulatoryDomain,&interfaceConfig.regulatoryDomain,sizeof(XWifiRegulatoryDomain));

        if(WIFI_STATE_POWERED_OFF == ifaceObject->state)
        {
            #if 0
            if(ifaceObject->configOps->bSupplicantRequired)
            {
                #ifdef WIFI_SUPP_SM_SUPPORT
                WIFIH_INFO(("Drivers do notcarryout 4 Way Handshake, need to create L2 PAE Socket"));
                
                /* initialize the L2 PAE Socket */
                ifaceObject->paeL2SockFd = wifi_pae_packet_init(ifaceObject->ifIndex,WIFI_PAE_PORT);
                if(ifaceObject->paeL2SockFd < 0)
                {
                    WIFIH_INFO(("Error : Creation of L2 RAW socket failed : errno == [%d]",errno));
                    break;
                }

                /* add the fd to poll handler */        
                wifi_add_fd_to_poll(ifaceObject->paeL2SockFd,wifi_pae_l2_data_handler);
                #endif
            }
            else
            {
                WIFIH_INFO(("Drivers carryout 4 Way Handshake, so there is no need to create L2 PAE Socket"));
                ifaceObject->paeL2SockFd = -1;
            }
            #else
            /* if valid paeL2SockFd is available then close the fd and remove it from pollFd array as well */
            if(ifaceObject->paeL2SockFd > 0)
            {
                wifi_pae_packet_close(ifaceObject->paeL2SockFd);
                wifi_remove_fd_from_poll(ifaceObject->paeL2SockFd);
            }
            /* initialize the L2 PAE Socket */
            ifaceObject->paeL2SockFd = wifi_pae_packet_init(ifaceObject->ifIndex,WIFI_PAE_PORT);

            if(ifaceObject->paeL2SockFd < 0)
            {
                WIFIH_INFO(("Error : Creation of L2 RAW socket failed : errno == [%d]",errno));
                res = -1;
                break;
            }

            /* add the fd to poll handler */        
            wifi_add_fd_to_poll(ifaceObject->paeL2SockFd,wifi_pae_l2_data_handler);
            #endif

            /* initialize the WPS state machine */
            wifi_init_wps_sm(ifName);
        }

        /* initialize the supplicant state machine /authenticator stata machine */
        switch(ifaceObject->configuredMode)
        {
            case XWIFI_OPERATING_MODE_MANAGED:
                /* set the state of the interface to WIFI_STATE_CONFIGURED_MANAGED */
                ifaceObject->state = WIFI_STATE_CONFIGURED_MANAGED;

                if(WIFI_STATE_POWERED_OFF == ifaceObject->state)
                {
                    /* initialize the supplicant state machine for this interface, if it required*/
                    res = wifi_init_supp_sm(ifaceObject->ifName);
                }

                break;
            case XWIFI_OPERATING_MODE_MASTER:
                /* set the state of the interface to WIFI_STATE_CONFIGURED_MASTER */
                ifaceObject->state = WIFI_STATE_CONFIGURED_MASTER;
                
                /* initialize the authenticator state machine for this interface */
                /* TODO when AP support is added */
                WIFIH_INFO(("Error : AP Master mode not supported!!"));
                res = -1;                
                break;
            default:
                res = -1;
                break;
        }
    }while(0);
    
    WIFIH_EXIT(res);
    return res;
}

    
/**
*   @brief retrieves an event from the event queue
*
*   Prerequisites:
*       -   The event queue is open
*       -   The client has polled the event queue file descriptor and detected an event
*
*   @param[in] fd - file descriptor of the event queue
*
*   @param[out] event - Pointer to a structure XWifiEvent in which the event information is stored by this function
*
*   @return On success returns 0, else returns -1   
*/
int32_t xwifi_get_event(const int fd, XWifiEvent * const event) 
{
    int ret = -1;
    char szEventMsg[EVENT_MSG_LENGTH + 1];
    
    WIFIH_ENTER();

#ifdef WIFI_HELPER_DEBUG
    E_CND(fd != xWifiClientPipeFd[READ_FD]);
#endif
    
    /*read the Event Message from the read file descriptor */
    
    memset(szEventMsg, 0 , sizeof(szEventMsg));
    read(fd,szEventMsg,EVENT_MSG_LENGTH);
    E_CND((strlen(szEventMsg) != EVENT_MSG_LENGTH));
    
    ret = 0;    

    /*critical section, lock the mutex */
    pthread_mutex_lock(&xWiFiEventMutex);
    
    if(!wifiEventQueue[iEventQReadIndex].isFree)
    {
        /* copy the event and inteface namae in the event structure */
        event->event = wifiEventQueue[iEventQReadIndex].wifiEvent.event;
        strcpy(event->ifName,wifiEventQueue[iEventQReadIndex].wifiEvent.ifName);

        WIFIH_INFO(("ifName[%s] Event[%X]",event->ifName,event->event));
        
        /*Mark this index as free */
        wifiEventQueue[iEventQReadIndex].isFree = true;
        wifiEventQueue[iEventQReadIndex].wifiEvent.event = 0;
        
        iEventQReadIndex = (iEventQReadIndex + 1) % WIFI_EVENT_QUEUE_DEPTH;

        /*check if the Queue is overflowed */
        if(iNoOfEventsQd == WIFI_EVENT_QUEUE_DEPTH)
        {
            ret = -1;
            errno = EOVERFLOW;
        }

        iNoOfEventsQd--;
        WIFIH_INFO(("No Of Events in the Queue = %d : next iEventQReadIndex = %d\n",iNoOfEventsQd,iEventQReadIndex));       
    }   

    pthread_mutex_unlock(&xWiFiEventMutex); /*unlock the mutex */

E_EXIT:
    
    WIFIH_EXIT(ret);
    return ret; 
}



/**
*   @brief This function starts scanning for the Access points.
*          Once scanning is completed, Wifi Helper library will fire event to the client
*   @param[in] ifName - interface name 
*   @param[in] band - band in which the scanning has to be carried out
*
*   @return On success returns 0, else returns -1 
*/
int32_t xwifi_scan_request(const XWifiIfName ifName, uint8_t  band)
{   
    int res = -1;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();

    do
    {
         /* check if the wifi interface is present in the wifi interface list or not */ 
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        
        /* this function is valid if interface is configured as Managed */
        E_CND_BREAK((ifaceObject->configuredMode == XWIFI_OPERATING_MODE_MASTER));
       
        /* 
            set the interface object state to SCANNING. Before setting the state, check the current state. 
            The current state should be idle or connected
        */

        res = 0;
        if(ifaceObject->state == WIFI_STATE_STA_IDLE)
        {
            ifaceObject->state = WIFI_STATE_STA_SCANNING;
        }
        else if(ifaceObject->state == WIFI_STATE_STA_CONNECTED)
        {
            ifaceObject->state = WIFI_STATE_STA_CONNECTED_SCANNING;
        }
        else
        {
            WIFIH_INFO(("Scanning is not allowed in the state [%d]",ifaceObject->state));
            res = -1;
            break;
        }
        
        /* delete the previous scan info list for this interface */
        wifi_manager_delete_scan_list(ifName);
        
        noOfScanIterations = 0;       
        res = ifaceObject->configOps->start_scan(ifName,band);
        E_CND_BREAK((res));
        
        /* set the manager event WIFI_INTERNAL_EVENT_SCAN_REQUESTED, so that the manager thread wakes up, if sleeping */
        if((ifaceObject->state == WIFI_STATE_STA_SCANNING) || (ifaceObject->state == WIFI_STATE_STA_CONNECTED_SCANNING))
        {
            wifi_managet_set_internel_event(WIFI_INTERNAL_EVENT_SCAN_REQUESTED);
        }
    }while(0);


    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function aborts the scanning for the Access points
*   @param[in] ifName - interface name
*
*   @return On success returns 0, else returns -1 
*/  
int32_t xwifi_abort_scan_request(const XWifiIfName ifName)
{
    int res = -1;
    WifiIfaceObject *ifaceObject;
    
    WIFIH_ENTER();

    do
    {
         /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        
        /* this function is valid if interface is configured as Manager */
        E_CND_BREAK((ifaceObject->configuredMode == XWIFI_OPERATING_MODE_MASTER));


        /* abort the scan only if the interface is still scanning  */
        if(ifaceObject->state == WIFI_STATE_STA_SCANNING)
        {
            ifaceObject->state = WIFI_STATE_STA_IDLE;
        }
        else if(ifaceObject->state == WIFI_STATE_STA_CONNECTED_SCANNING)
        {
            ifaceObject->state = WIFI_STATE_STA_CONNECTED;
        }
        else
        {
            WIFIH_INFO(("Abort scan is not allowed in the state [%d]",ifaceObject->state));
            res = -1;
            break;
        }
        
        res = ifaceObject->configOps->abort_scan(ifName);
        
    }while(0);


    WIFIH_EXIT(res);
    return res; 
    
}

/**
*   @brief This function returns number of scan result entries for the interface ifName
*          The client should have received XWIFI_EVENT_SCAN_COMPLETED completed atleast once for the 
*          interface before calling this function. 
*   @param[in] ifName - name of the wifi interface 
*   @param[out] numEntries - 1. If the scan info list has one or more APs info, then out parameter in which the number 
*                               of entries are stored by this function.
*                            2. If there is no scan info list ("No AP Found"), then out parameter in which the number 
*                               of entries are stored as '0' by this function.
*   @return On success returns 0, else returns -1
*/
int32_t xwifi_get_num_scan_result_entries(const XWifiIfName   ifName, uint32_t * const numEntries) 
{
    int32_t res = 0;

    WIFIH_ENTER(); 

    /* get the number of scan entries for this interface */
    res = getWifiNoOfScanInfoObjs(ifName);

    WIFIH_INFO(("No of Scanned AP's [%d]",res));
    *numEntries = res;

    res = 0;

    WIFIH_EXIT(res); 
    return res; 
}

/**
*   @brief This function retreives the scan results for the interface 'ifName'
*
*   @param[in] ifName - name of the wifi interface
*   @param[in] index - Index of the AP to be retrived. This shall be between 0 and (numEntries - 1)
*                       where numEntries is the value returned from the most recent call to xwifi_get_num_scan_result_entries
*   @param[out] ScanInfo - The A.P information is stored in this variable by this function
*   @return On success returns 0, else returns -1
*/
int32_t xwifi_scan_retrieve_results(const XWifiIfName   ifName, uint32_t index, XWifiScanInfo * ScanInfo) 
{
    int32_t res = 0;
    XWifiScanInfo *scanData = NULL;
    
    WIFIH_ENTER();

    scanData = getWifiScanInfoFromList(ifName,index);

    if(scanData == NULL)
    {
        /*invalid index */
        res = -1;
        errno = ENODEV;     
        WIFIH_INFO(("ifName[%s] index[%d]",ifName,index));
    }
    else
    {
        /*copy the scan info data */
        memcpy(ScanInfo,scanData,sizeof(XWifiScanInfo));

        WIFIH_INFO(("Index[%d] SSID:%-20s BSSID[%02X:%02X:%02X:%02X:%02X:%02X] Ch:%02d Std:%d Signal:%d",
                            index,ScanInfo->AP.SSID,
                            ScanInfo->AP.BSSID[0],ScanInfo->AP.BSSID[1],ScanInfo->AP.BSSID[2],
                            ScanInfo->AP.BSSID[3],ScanInfo->AP.BSSID[4],ScanInfo->AP.BSSID[5],
                            ScanInfo->APInfo.primaryChannel,ScanInfo->APInfo.standards,
                            ScanInfo->APInfo.rxSignalLevel));
    }

    WIFIH_EXIT(res);
    return res; 
}



/**
*   @brief Get the information that relates to the specified AP
*
*   @param[in] ifName - name of the wifi interface
*   @param[in]BSSIDAP - BSSID of the specified A.P
*   @param[out] APInfo - out pointer in which the A.P information is stored by this function
*   @return On success returns 0, else returns -1
*/
int32_t xwifi_get_access_point_info(const XWifiIfName   ifName,const XWifiMacAddress  BSSIDAP, XWifiAPInformation  * const APInfo) 
{ 
    int32_t res = 0;
    XWifiScanInfo *scanData = NULL;
    XWifiAPInformation *apInfo = NULL;
    
    WIFIH_ENTER();

    scanData = getWifiScanInfoFromMAC(ifName,BSSIDAP);

    if(scanData == NULL)
    {
        /*invalid index */
        res = -1;
        errno = ENODEV;     
        WIFIH_INFO(("ifName[%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",
                    ifName,BSSIDAP[0],BSSIDAP[1],BSSIDAP[2],BSSIDAP[3],BSSIDAP[4],BSSIDAP[5]));
    }
    else
    {
        apInfo = &(scanData->APInfo);
        
        /*copy the scan info data */
        memcpy(APInfo,apInfo,sizeof(XWifiAPInformation));

        WIFIH_INFO(("SSID:%-20s BSSID[%02X:%02X:%02X:%02X:%02X:%02X] Ch:%02d Std:%d Signal:%d",
                            scanData->AP.SSID,
                            scanData->AP.BSSID[0],scanData->AP.BSSID[1],scanData->AP.BSSID[2],
                            scanData->AP.BSSID[3],scanData->AP.BSSID[4],scanData->AP.BSSID[5],
                            APInfo->primaryChannel,APInfo->standards,APInfo->rxSignalLevel));
    }

    WIFIH_EXIT(res);
    return res; 
}

/**
*   @brief This function initiates connection to the A.P specified.
*          Once the connection is established with the A.P, Wifi helper library will fire 
*          the event XWIFI_EVENT_CONNECTION_ESTABLISHED to the client
*   @param[in] ifName - name of the wifi interface
*   @param[in[ AP - Access point information
*   @param[in] encryption - the connection key for the connection
*   @return On success returns 0, else returns -1
*/
int32_t xwifi_connect(const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption)
{ 
    int res = -1;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();

    do
    {
        /* check if the wifi interface is present in the wifi interface list or not */ 
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        
        /* this function is valid only if interface is configured as Managed */
        E_CND_BREAK((ifaceObject->configuredMode == XWIFI_OPERATING_MODE_MASTER));
       
        /* 
            set the interface object state to CONNECTING. Before setting the state, check the current state. 
            The current state should be idle
        */
        WIFIH_INFO(("ifName[%s] State[%d] SSID[%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",
                    ifName,ifaceObject->state,AP->SSID,
                    AP->BSSID[0],AP->BSSID[1],AP->BSSID[2],
                    AP->BSSID[3],AP->BSSID[4],AP->BSSID[5]));
        E_CND_BREAK((ifaceObject->state != WIFI_STATE_STA_IDLE));

        ifaceObject->state = WIFI_STATE_STA_CONNECTING;
        
        if(encryption->encryptionType == XWIFI_ENCRYPTION_WPA || \
             encryption->encryptionType == XWIFI_ENCRYPTION_WPA2)
        {
            WIFIH_INFO_MIN(("Connect{SSID[%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X] encryptType[%d] Ascii[%d] PSK[%.*s] Len[%d]}",
                        AP->SSID,
                        AP->BSSID[0],AP->BSSID[1],AP->BSSID[2],
                        AP->BSSID[3],AP->BSSID[4],AP->BSSID[5],
                        encryption->encryptionType,
                        encryption->u.WPA.isAscii,
                        encryption->u.WPA.u.passphrase.length,
                        ((encryption->u.WPA.isAscii) ? (char *)encryption->u.WPA.u.passphrase.key : (char *)encryption->u.WPA.u.PSK),
                        ((encryption->u.WPA.isAscii) ? encryption->u.WPA.u.passphrase.length : XWIFI_WPA_KEY_LENGTH)));
        }
        
        /* set the manager event WIFI_INTERNAL_EVENT_CONNECT_REQUESTED, so that the manager thread wakes up, if sleeping */        
        wifi_managet_set_internel_event(WIFI_INTERNAL_EVENT_CONNECT_REQUESTED);
         
        res = ifaceObject->configOps->connect(ifName,AP,encryption);
        E_CND_BREAK((res));       
   
    }while(0);

    WIFIH_EXIT(res);
    return res; 
}

/**
*   @brief This function disconnects with the connected A.P
*   @param[in] ifName - name of the interface
*
*   @return On success returns 0, else returns -1 
*/
int32_t xwifi_disconnect(const XWifiIfName ifName) 
{ 
    int res = -1;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();

    do
    {
        /* check if the wifi interface is present in the wifi interface list or not */ 
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        
        /* this function is valid only if interface is configured as Managed */
        E_CND_BREAK((ifaceObject->configuredMode == XWIFI_OPERATING_MODE_MASTER));
       
        /* 
            set the interface object state to IDLE. Before setting the state, check the current state. 
            The current state should be CONNECTED or CONNECTING
        */

        WIFIH_INFO(("Present [%s] state is [%d]",ifName,ifaceObject->state));
        E_CND_BREAK((ifaceObject->state != WIFI_STATE_STA_CONNECTED && ifaceObject->state != WIFI_STATE_STA_CONNECTING));
        

        /* go to idle state */
        ifaceObject->state = WIFI_STATE_STA_IDLE;
        
        res = ifaceObject->configOps->disconnect(ifName);
        E_CND_BREAK((res));
        
    }while(0);

    WIFIH_EXIT(res);
    return res; 
}

/**
*   @brief This function controls the power state of the wifi interface
*          The client should close the event queue and disconnect with the A.P if connected, before
*          powering off the wifi interface
*
*   @param[in] ifName - name of the inteface
*   @param[in] powerState - power state to set. Shall be one of XWIFI_POWER_* constants.
*   @return On success returns 0, else returns -1 
*/
int32_t xwifi_power_control(const XWifiIfName ifName,const uint32_t powerState)
{ 
    int32_t res = -1;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();

    do
    {
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        

        switch(powerState)
        {
            case XWIFI_POWER_OFF:
                 /* set the interface state to WIFI_STATE_POWERED_OFF */
                switch(ifaceObject->configuredMode)
                {
                    case XWIFI_OPERATING_MODE_MANAGED:
                        switch(ifaceObject->state)
                        {
                            case WIFI_STATE_STA_SCANNING:
                                /* abort the scan if scanning is in process */
                                ifaceObject->configOps->abort_scan(ifName);
                                break;

                            case WIFI_STATE_STA_CONNECTED:
                            case WIFI_STATE_STA_CONNECTING:
                                /* disconnect from the A.P if connected */
                                ifaceObject->configOps->disconnect(ifName);
                                break;

                            case WIFI_STATE_STA_WPS_ENROLLING:
                                /* cancel WPS if in progress */
                                xwifi_wps_cancel_registration(ifName);
                                break;
                        }
                        break;

                    case XWIFI_OPERATING_MODE_MASTER:
                        WIFIH_INFO(("Error : ifName[%s] state[%d] Pwr[%d] XWIFI_OPERATING_MODE_MASTER",ifName,ifaceObject->state,powerState));
                        break;
                }
                ifaceObject->state = WIFI_STATE_POWERED_OFF;
                break;

            case XWIFI_POWER_ON:
                switch(ifaceObject->configuredMode)
                {
                    case XWIFI_OPERATING_MODE_MANAGED:
                        if(ifaceObject->state != WIFI_STATE_CONFIGURED_MANAGED)
                        {
                            /* the wifi interface should be configured to managed before powering on */
                            WIFIH_INFO(("Error : ifName[%s] state[%d] Pwr[%d] !WIFI_STATE_CONFIGURED_MANAGED",ifName,ifaceObject->state,powerState));
                            errno = EAGAIN;
                            return -1;
                        }

                        /* set the state to idle */
                        ifaceObject->state = WIFI_STATE_STA_IDLE;
                        break;

                    case XWIFI_OPERATING_MODE_MASTER:
                        if(ifaceObject->state != WIFI_STATE_AP_CONFIGURED)
                        {
                            /* the wifi master interface should be configured to AP before powering on */
                            WIFIH_INFO(("Error : ifName[%s] state[%d] Pwr[%d] !WIFI_STATE_AP_CONFIGURED",ifName,ifaceObject->state,powerState));
                            errno = EAGAIN;
                            return -1;
                        }

                        /* set the state to WIFI_STATE_AP_BROADCASTING */
                        ifaceObject->state = WIFI_STATE_AP_BROADCASTING;
                        break;
                }
                break;

            default:
                WIFIH_INFO(("Error : ifName[%s] state[%d] Invalid Pwr[%d] state!!",ifName,ifaceObject->state,powerState));
                return -1;
        }


        if(ifaceObject->configOps->power_control)
        {
            res = ifaceObject->configOps->power_control(ifName,powerState);
            res = 0; /* just a hack for now */
        }
    }while(0);
    
    WIFIH_EXIT(res);
    return res;  
}


/**
*   @brief Initiates WPS registration
*/
int32_t xwifi_wps_initiate_registration (const XWifiIfName ifName,const XWifiRegister *registerInfo)
{
    int res;
	XWifiRegisterEx registerInfoEx;
	
	WIFIH_ENTER();
    do
    {
        res = -1;
        
		/* copy the wps registration informations into XWifiRegisterEx structure */
		registerInfoEx.deviceConfigMethod 	= registerInfo->deviceConfigMethod;
		memcpy(registerInfoEx.devicePwd,registerInfo->devicePwd,registerInfo->devicePwdLength);
		registerInfoEx.devicePwdLength 		= registerInfo->devicePwdLength;
		registerInfoEx.devicePwdType 		= registerInfo->devicePwdType;
		memcpy(registerInfoEx.UUID,registerInfo->UUID,XWIFI_UUID_LENGTH);
		memset(registerInfoEx.SSID, 0, sizeof(XWifiSSID));

	    /* Trigger to initiate WPS registration */	    
	    WIFIH_INFO(("initiate_wps_registration entered SSID[%s]",registerInfoEx.SSID));
	    res = xwifi_wps_initiate_registration_ex(ifName,&registerInfoEx);
	    WIFIH_INFO(("initiate_wps_registration returned [%d]",res));

	    E_CND_BREAK((res));
          
    }while(0);

	WIFIH_EXIT(res);
    return res; 
}

/**
*   @brief Cancels WPS registration
*/
int32_t xwifi_wps_cancel_registration(const XWifiIfName ifName)
{
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
    	
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        WIFIH_INFO(("ifaceObject->state[%d]",ifaceObject->state));
        
        /* the wifi interface should be in WPS_ENROLLING state to cancel wps registration */
		E_CND_BREAK((ifaceObject->state != WIFI_STATE_STA_WPS_ENROLLING));


        /*  check if the driver carries out the WPS or not. If so then call the configOps function to cancel the WPS */
        if(ifaceObject->configOps->cancel_wps_registration)
        {
            res = ifaceObject->configOps->cancel_wps_registration(ifName);  

            /* stop the WPS walkthrough timer */
            wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0,NULL);
        }
        else
        {
            /* cancel WPS registration */
            wifi_wps_set_event(ifName,WPS_EVENT_IDLE);

            /* set the manager sleep time to WIFI_MANAGER_DEFAULT_SLEEP_TIME milliseconds */
            wifi_manager_set_sleep_time(WIFI_MANAGER_DEFAULT_SLEEP_TIME);
        }
            /* set the Wifi interface state to IDLE */
        ifaceObject->state = WIFI_STATE_STA_IDLE;

        res = 0;
        
    }while(0);

    if(res)
        WIFIH_INFO(("ifaceObject->state[%d]",ifaceObject->state));
    
    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief Gets the WPS credentials
*/
int32_t xwifi_wps_get_credentials (const XWifiIfName ifName, XWifiCredentials * const credentials)
{ 
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
    	
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        /* the wifi interface should be in WIFI_STATE_STA_IDLE state to cancel wps registration */
        E_CND_BREAK((ifaceObject->state != WIFI_STATE_STA_IDLE));

         /*  check if the driver carries out the WPS or not. If so then call the configOps function to get the WPS credentials */
        if(ifaceObject->configOps->get_wps_credentials)
        {
            if(ifaceObject->wpsSMInfo.bCred)
            {
                /* 
                    credential information is already retrieved from the drivers. 
                    No need to call get_wps_credentials 
                */
                memcpy(credentials,&ifaceObject->wpsSMInfo.wpsCredentials,sizeof(XWifiCredentials));
                res = 0;
            }
            else
            {
                res = ifaceObject->configOps->get_wps_credentials(ifName,credentials);   
            }
        }
        else
        {

            if(!ifaceObject->wpsSMInfo.bCred)
            {
                WIFIH_INFO(("Credential information not available"));
                break;
            }

            memcpy(credentials,&ifaceObject->wpsSMInfo.wpsCredentials,sizeof(XWifiCredentials));
            res = 0;
        }        
        
    }while(0);

    if(res == 0)
    {
       if( credentials->connectionKey.encryptionType == XWIFI_ENCRYPTION_WPA || \
            credentials->connectionKey.encryptionType == XWIFI_ENCRYPTION_WPA2)
       {
            WIFIH_INFO_MIN(("Credential{SSID[%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X] encryptType[%d] Ascii[%d] WPA-PSK[%.*s] Len[%d]}",
                        credentials->AP.SSID,
                        credentials->AP.BSSID[0],credentials->AP.BSSID[1],credentials->AP.BSSID[2],
                        credentials->AP.BSSID[3],credentials->AP.BSSID[4],credentials->AP.BSSID[5],
                        credentials->connectionKey.encryptionType,
                        credentials->connectionKey.u.WPA.isAscii,
                        credentials->connectionKey.u.WPA.u.passphrase.length,
                        ((credentials->connectionKey.u.WPA.isAscii) ? (char *)credentials->connectionKey.u.WPA.u.passphrase.key : \
                        (char *)credentials->connectionKey.u.WPA.u.PSK),
                        ((credentials->connectionKey.u.WPA.isAscii) ? credentials->connectionKey.u.WPA.u.passphrase.length : XWIFI_WPA_KEY_LENGTH)));
       }
       else
       {
            WIFIH_INFO(("Credential{SSID[%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X] encryptType[%d]}",
                        credentials->AP.SSID,
                        credentials->AP.BSSID[0],credentials->AP.BSSID[1],credentials->AP.BSSID[2],
                        credentials->AP.BSSID[3],credentials->AP.BSSID[4],credentials->AP.BSSID[5],
                        credentials->connectionKey.encryptionType));
       }
    }
    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief Generates the WPS PIN
*/
int32_t xwifi_wps_generate_dev_pwd (const XWifiIfName ifName, XWifiDevicePwd * const devicePwd)
{ 
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
    	
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        /*  check if the driver carries out the WPS or not. If so then call the configOps function to get the WPS credentials */
        if(ifaceObject->configOps->generate_wps_pin)
        {
            res = ifaceObject->configOps->generate_wps_pin(ifName,devicePwd);
        }
        else
        {
            res = wifi_wps_generate_dev_pwd(devicePwd);
        }
    }while(0);

    WIFIH_EXIT((res));
    return res; 
}

/**
*   @brief This function returns the presently connected Access point information
*   @prerequisite - the wifi device should be in the connected state
*   @param[in] ifName - name of the wifi interface
*   @param[out] AP - out parameter in which BSSID and SSID of the connected AP are stored.
*/
int32_t xwifi_get_connection_info(const XWifiIfName ifName, XWifiAP * const AP)
{
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
    	
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        /* the interface should be in the CONNECTED  state */
        E_CND_BREAK((ifaceObject->state != WIFI_STATE_STA_CONNECTED));

        /* get the connection information */
        memcpy(AP,&ifaceObject->u.ifaceSTA.connectedAPData.apInfo,sizeof(XWifiAP));

        #ifdef WIFI_HELPER_DEBUG
        WIFIH_INFO(("Interface [%s] is presently connected to A.P : SSID = [%s]",ifName,AP->SSID));
        WIFIH_INFO(("BSSID = "));
        for(res = 0; res < sizeof(XWifiMacAddress);res++)
            printf("%x :",AP->BSSID[res]);
        printf("\n");
        #endif

        res = 0;
    }while(0);

    WIFIH_EXIT((res));
    return res; 
}

/**
 *   @brief Extended WPS. This function is presently not supported
 */  
int32_t xwifi_wps_initiate_registration_ex (const XWifiIfName ifName, const XWifiRegisterEx *registerInfo)
{
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        WIFIH_INFO(("WPS AP SSID is [%s] State[%d]",registerInfo->SSID, ifaceObject->state));

		/* the wifi interface should be in IDLE state to initiate wps registration */
		E_CND_BREAK((ifaceObject->state != WIFI_STATE_STA_IDLE));

        ifaceObject->wpsSMInfo.bCred = false;

        /* copy the wps registration information */
        memcpy(&ifaceObject->wpsSMInfo.u.registerInfo,registerInfo,sizeof(XWifiRegisterEx));

		/* set the interface state to WIFI_STATE_STA_WPS_ENROLLING */
		ifaceObject->state = WIFI_STATE_STA_WPS_ENROLLING;
		
        /* set the manager sleep time to 2 milliseconds */
        wifi_manager_set_sleep_time(2);
        
        /* initiate the WPS */
		WIFIH_INFO(("Setting WPS Event : WPS_EVENT_TRIGGER_SCAN"));
        res = wifi_wps_set_event(ifName,WPS_EVENT_TRIGGER_SCAN);
        
		/* set the manager event WIFI_INTERNAL_EVENT_SCAN_REQUESTED, so that the manager thread wakes up, if sleeping */
        wifi_managet_set_internel_event(WIFI_INTERNAL_EVENT_WPS_REGISTRATION_INITIATED);
            
    }while(0);

	WIFIH_EXIT(res);
    return res; 
}


/**
*   @brief This function returns the set of diagnostic information supported by the wireless network interface
*   @prerequisite - the wifi interface is not powered off
*   @param[in] ifName - name of the wifi interface
*   @param[out] diagnosticTypes - Pointer to a bitfield where one or more XWIFI_DIAGNOSTIC_TYPE_* named
*                                 bits are set to indicate the diagnostic information supported by the 
*                                 wireless network interface.
*/
int32_t xwifi_get_diagnostics_caps(const XWifiIfName ifName, uint32_t * const diagnosticTypes)
{
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_ERROR_BREAK((!ifaceObject),ENODEV);

		/* check if the wifi interface diagonistic feature is present in the wifi capabilities list or not */
        E_CND_ERROR_BREAK(!(ifaceObject->wifiCapabilities.features & XWIFI_FEATURE_DIAGNOSTICS),ENOTSUP);

		/* Clearing the diagnostics types here */
		*diagnosticTypes = 0;

        res = ifaceObject->configOps->get_diagnostics_caps(ifName,diagnosticTypes);
        E_CND_ERROR_BREAK((res),ENOTSUP);

    }while(0);

    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function returns the set of diagnostic information from the wireless network interface
*   @prerequisite - the wifi interface is not powered off
*   @param[in] ifName - name of the wifi interface
*   @param[in] diagnosticType - one of the XWIFI_DIAGNOSTIC_TYPE_* constant, specifying the diagnostic
*                               information to be retrieved.
*   @param[out] diagnosticData - XWifiDiagnosticData pointer to the diagnostic retrieved.
*/
int32_t xwifi_get_diagnostic(const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData)
{
    int res;
    WifiIfaceObject *ifaceObject;

	WIFIH_ENTER();
    do
    {
        res = -1;
        /* check if the wifi interface is present in the wifi interface list or not */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_ERROR_BREAK((!ifaceObject),ENODEV);

		/* check if the wifi interface diagonistic feature is present in the wifi capabilities list or not */
        E_CND_ERROR_BREAK(!(ifaceObject->wifiCapabilities.features & XWIFI_FEATURE_DIAGNOSTICS),ENOTSUP);

        memset(diagnosticData,0,sizeof(XWifiDiagnosticData));
        res = ifaceObject->configOps->get_diagnostic(ifName,diagnosticType,diagnosticData);
        E_CND_ERROR_BREAK((res),ENXIO);

    }while(0);

    WIFIH_EXIT((res));
    return res;
}

#ifndef FUSION_WIFI_AP_FEATURE_NOT_SUPPORTED
/* 
    If this macro is not defined, then stub the master related functions
*/
    #define WIFIH_AP_STUB_INFO(fmt) \
        do{ \
            printf("WIFI_HELPER: info: %s(%d): ", __FUNCTION__, __LINE__); \
            printf("FUSION_WIFI_AP_FEATURE_NOT_SUPPORTED macro not defined : function stubbed \n"); \
        }while(0)
    /* empty implementation for all the wifi helper ACEES POINT functions */
    int32_t xwifi_ap_configure (const XWifiIfName ifName,const XWifiAPConfig config){WIFIH_AP_STUB_INFO(); return -1;}
    int32_t xwifi_ap_get_num_associated_devices (const XWifiIfName ifName,uint32_t* const numDevices){ WIFIH_AP_STUB_INFO(); return -1; }
    int32_t xwifi_ap_get_associated_device_addr (const XWifiIfName ifName,uint32_t index,XWifiMacAddress* addr){ WIFIH_AP_STUB_INFO(); return -1; }
    int32_t xwifi_ap_configure_access_control_list (const XWifiIfName ifName,const uint8_t enable,XWifiAPACL * const accessControlList){ WIFIH_AP_STUB_INFO(); return -1; }
    int32_t xwifi_ap_get_num_denied_sta (const XWifiIfName ifName,uint32_t * numDeniedSTA){ WIFIH_AP_STUB_INFO(); return -1; }
    int32_t xwifi_ap_retrieve_denied_sta_list(const XWifiIfName ifName,uint32_t numDeniedSTA,XWifiMacAddress * deniedList){ WIFIH_AP_STUB_INFO(); return -1; }
    int32_t xwifi_ap_reset_denied_sta_list (const XWifiIfName ifName){ WIFIH_AP_STUB_INFO(); return -1; }
#else

/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_configure (const XWifiIfName ifName,const XWifiAPConfig config)
{
    return -1;
}


/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_get_num_associated_devices (const XWifiIfName ifName,uint32_t* const numDevices)
{
    return -1;
}


/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_get_associated_device_addr (const XWifiIfName ifName,uint32_t index,XWifiMacAddress* addr)
{
    return -1;
}

/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_configure_access_control_list (const XWifiIfName ifName,const uint8_t enable,XWifiAPACL * const accessControlList)
{
    return -1;
}


/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_get_num_denied_sta (const XWifiIfName ifName,uint32_t * numDeniedSTA)
{
    return -1;
}


/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_retrieve_denied_sta_list(const XWifiIfName ifName,uint32_t numDeniedSTA,XWifiMacAddress * deniedList)
{
    return -1;
}


/**
*   @brief Presently not supported by this library
*/
int32_t xwifi_ap_reset_denied_sta_list (const XWifiIfName ifName)
{
    return -1;
}
#endif /*FUSION_WIFI_AP_FEATURE_NOT_SUPPORTED */

#endif /*FUSION_WIFI_SUPPORTED */

#ifdef __cplusplus
};
#endif


