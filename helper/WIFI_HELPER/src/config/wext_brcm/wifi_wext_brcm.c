/**
*   @file wifi_wext_brcm.c
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*
* -----------------------------------------------------------------------------------------
*
*   This file is part of Wifi Configuration driver for Wireless extensions(wext) module.
*   Wifi Configuration driver for wext module consists of wifi_wext.c, wifi_wext.h, wifi_wext_sm.c and wifi_wext_sm.h
*
*   This module provides the functionality to configure the wireless interface using the standard wirless extensions supporting version 22.
*   wext does not support private ioctls. 
*   
*   This module provides a initialize function, wifi_wext_initialize which returns the WifiConfigOps structure filling all the 
*   necessary WifiConfigOps function pointers.
*
*   Note on WifiConfigOps structure can be found in wifi_manager.h
*  
*   This module also implements the second part of Wifi Configuration driver Connect state machine in wifi_wext_sm.c and wifi_wext_sm.h
*   Please see the wifi_connect_sm.c and wifi_connect_sm.h for more information on Connect state machine.
*
*   This module does not create any threads, instead it relies on the wifi manager thread for scanning of A.Ps and connecting to the A.P
*   
*/


#include "wifi_wext_brcm.h"
#include "wifi_handler.h"
#include "wifi_manager.h"
#include "wifi_eapol.h"
#include "wifi_pae.h"
#include "wifi_supp_sm.h"
#include "wifi_ie.h"
#include "wifi_poll_handler.h"
#include "wifi_wext_brcm_sm.h"
#include "wifi_connect_sm.h"
#include "wifi_supp_pae_sm.h"
#include "wifi_timer.h"

#include <linux/rtnetlink.h>
#include <netinet/in.h>
#include <net/if.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h> 


#include <pthread.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C"  
{
#endif

static int8_t f_is_hidden_ssid = 0;

/**
*   @brief static function declarations
*/

static int32_t wifi_wext_get_interface_capabilities(const XWifiIfName ifName, XWifiCapabilities * const capabilites);
static int32_t wifi_wext_start_scan(const XWifiIfName ifName, uint8_t  band);
static int32_t wifi_wext_get_scan_results(const XWifiIfName ifName);
static int32_t wifi_wext_abort_scan(const XWifiIfName ifName);
static int32_t wifi_wext_connect(const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption);
static int32_t wifi_wext_disconnect(const XWifiIfName ifName);
static int32_t wifi_wext_power_control(const XWifiIfName ifName,const uint32_t powerState);
static int32_t wifi_wext_configure_interface(const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig);


static void wifi_wext_get_connected_ap_bssid(const char *ifName);

/* As per WiFiHelper ICD spec v5.0, added functionality to request diagnostic information from the wireless network interface */
static int32_t wifi_wext_get_diagnostic_caps(const XWifiIfName ifName, uint32_t * const diagnosticTypes);
static int32_t wifi_wext_get_diagnostic(const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData);

#ifdef WIFI_SUPP_SM_SUPPORT
static int wifi_wext_install_wpa_keys(WifiWpaKeys *wpaKeys,const char *interfaceName);
static int wifi_wext_port_authorized(const char *interfaceName, bool bAuthorized);
#endif

static void wifi_wext_timer_expired(const char *ifName,int timerId);


static uint8_t wifi_wext_is_associated_with_ap(char *interfaceName);


static pthread_mutex_t wext_mutex = PTHREAD_MUTEX_INITIALIZER;
static int wifi_wext_wireless_event_handler(int fd);
static void wifi_wext_parse_wireless_event(int ifIndex, uint8_t *eventBuf, int eventLength);
static void wifi_wext_parse_if_event(int ifIndex, char *buf, int length, int link);
static void wifi_wext_parse_rtm_msg(void *data, int link);



static int wifi_brcm_parse_bss_info(const XWifiIfName ifName, void *data);
static int extract_ies(uint8_t  *ieBuffer,int ieBufLength, XWifiScanInfo *scanInfo);


static int wifi_is_iface_brcm_device(const XWifiIfName ifName);


#define IE_WPA  0xdd
#define IE_WPA2 0x30


/**
*   @brief structure representing the point event
*/
typedef struct
{
    __u16 length; /**< length of the point data */
    __u16 flags;  /**< flags if any */
    void *pointer; /**< pointing to the data */
}XWifiWextPointEvent;

/**
*   @brief This structure is used to represent the Wireless event data.
*          Scanned data will be stored by the wext kernel drivers using this structure format
*/
typedef struct
{
    __u16 len; /**< length of the wireless event */
    __u16 cmd; /**< wireless command */

    /* event data */
    union 
    {
        union iwreq_data u;
        XWifiWextPointEvent event;
    }e;
}XWifiWirelessEvent;




/**
*   @brief WifiConfigOps structure implemented by the wext.
*          wifiWextOps object will be returned when the wifi_wext_initialize is called.
*          Please see the WifiConfigOps structure in wifi_manager.h
*/
static WifiConfigOps wifiWextBrcmOps = 
{
    .configName = "BRCM WIFI",
    .probe = wifi_is_iface_brcm_device,
    .get_interface_capabilities = wifi_wext_get_interface_capabilities,
    .interface_configure = wifi_wext_configure_interface,
    .start_scan = wifi_wext_start_scan,
    .get_scan_results = wifi_wext_get_scan_results,
    .abort_scan = wifi_wext_abort_scan,
    .connect = wifi_wext_connect,
    .disconnect = wifi_wext_disconnect,
    .power_control = wifi_wext_power_control,
#ifdef WIFI_SUPP_SM_SUPPORT
    .install_wps_keys = wifi_wext_install_wpa_keys,
    .set_port_authorized = wifi_wext_port_authorized,
#endif
    .bSupplicantRequired = false, /* 
                                    we want the wifi supplicant state machine to carry out handshake protocol for WPA/WPA2 encryptions.
                                    Set it to false if drivers carry out WPA/WPA2 4 Way handshake
                                    */
    .initiate_wps_registration = NULL,
	.cancel_wps_registration = NULL,
	.get_wps_credentials = NULL,
	.generate_wps_pin = NULL,
	.carry_out_wps = NULL,
	.get_diagnostics_caps = wifi_wext_get_diagnostic_caps,
	.get_diagnostic = wifi_wext_get_diagnostic
};

/**
*   @brief structure to store the wireless extension private data.
*/
typedef struct 
{
    int sockFd;     /**< socket fd, which will be used in the ioctl calls */
    XWifiIfName ifName; /**< interface name */
    int wextVersion;    /**< wireless extension version supported by the kernel */
    int eventSock;
    bool swap;
}WifiWExtData;

/**
*   @brief Wireless extension private data. This will be filled when wifi_wext_initialize is called
*/
static WifiWExtData wextData;



/* Reverse the bytes in a 16-bit value */
#define WIFI_SWAP16(val) \
        ((uint16_t)((((uint16_t)(val) & (uint16_t)0x00ffU) << 8) | \
                  (((uint16_t)(val) & (uint16_t)0xff00U) >> 8)))



/* Reverse the bytes in a 32-bit value */
#define WIFI_SWAP32(val) \
        ((uint32_t)((((uint32_t)(val) & (uint32_t)0x000000ffU) << 24) | \
                  (((uint32_t)(val) & (uint32_t)0x0000ff00U) <<  8) | \
                  (((uint32_t)(val) & (uint32_t)0x00ff0000U) >>  8) | \
                  (((uint32_t)(val) & (uint32_t)0xff000000U) >> 24)))
                  


static inline uint16_t wifi_swap16(uint16_t value)
{
    uint16_t _val;

    if(wextData.swap)
    {
        _val = WIFI_SWAP16(value);
    }
    else
    {
        _val = value;
    } 
    
    return _val;
}

static inline uint32_t wifi_swap32(uint32_t value)
{
    uint32_t _val;
    if(wextData.swap)
    {
        _val = WIFI_SWAP32(value);
    }
    else
    {
        _val = value;
    }
    return _val;
}


static inline uint32_t wifi_swap32_from_be(uint32_t value)
{
    uint32_t val;
    
    #ifdef IS_LITTLE_ENDIAN
    val = WIFI_SWAP32(value);
    #else
    val = value;
    #endif

    return val;
}


static inline uint32_t wifi_swap16_from_be(uint16_t value)
{
    uint16_t val;
    
    #ifdef IS_LITTLE_ENDIAN
    val = WIFI_SWAP16(value);
    #else
    val = value;
    #endif

    return val;
}



static XWifiIfName brcmIfName;


/**
*   @brief This function initializes the Wifi Configuration driver for Wireless extension (wext).
*/
WifiConfigOps *wifi_wext_brcm_initialize(int priority)
{
    WIFIH_ENTER();
    int sockFd;
    struct sockaddr_ll local;
    WifiConfigOps *wifiOps = NULL; /* initialize to NULL, so that if any thing goes wrong, NULL is returned  */
    
    
    do
    {        
        /*create a socket */
        sockFd = socket(PF_INET,SOCK_DGRAM,0);

        if(sockFd < 0)
        {
            /* socket creation failed. Return NULL */
            WIFIH_INFO(("socket failed : errno = [%d][%s]",errno,strerror(errno)));
            E_CND_BREAK(sockFd);
        }
        
        
        /*socket created successfully */
        wextData.sockFd = sockFd;
        wextData.eventSock = -1;


        wextData.eventSock = socket(PF_PACKET, SOCK_RAW, htons(ETHER_TYPE_BRCM));

        if(wextData.eventSock < 0)
        {
            /* socket creation failed. Return NULL */
            WIFIH_INFO(("socket failed : errno = [%d][%s]",errno,strerror(errno)));
            close(wextData.sockFd);
            E_CND_BREAK(wextData.eventSock);
        }

      
        memset(&local,0,sizeof(local));
        local.sll_family = AF_PACKET;
	    local.sll_protocol = htons(ETHER_TYPE_BRCM);
              
        /* bind the socket */

        if(bind(wextData.eventSock, (struct sockaddr *) &local, sizeof(local)) < 0)
	    {
	        WIFIH_INFO(("bind for the event socket [%d] failed : errno = [%d][%s]",wextData.eventSock,errno,strerror(errno)));
            close(wextData.sockFd);
            close(wextData.eventSock);
            break;
        }

        WIFIH_INFO(("Event socket [%d] created and binded.. adding to the poll handler",wextData.eventSock));
        /* add this fd to the poll handler */
        wifi_add_fd_to_poll(wextData.eventSock, wifi_wext_wireless_event_handler);
  
         /* store the wifiWextOps to be returned */
        wifiOps = &wifiWextBrcmOps;

         memset(brcmIfName,0,sizeof(brcmIfName));
    }while(0);
    
    
    WIFIH_EXIT_VOID();
    return wifiOps;
}

/**
*   @brief This function is called when xwifi_terminate is called to clean up wext module
*          
*/
void wifi_wext_brcm_terminate(void)
{
    WIFIH_ENTER();

    /* close the wext socket */
    close(wextData.sockFd);
    close(wextData.eventSock);
    WIFIH_EXIT_VOID();
}

/**
*   @brief this function does the broadcom specific ioctl using the ifreq structure
*/
static int wifi_brcm_ioctl(int sockFd, const XWifiIfName ifName, int cmd, void *buf, int length, bool set)
{
    struct ifreq ifr;
    wl_ioctl_t ioc;
    int res;

    WIFIH_ENTER_E();
    
    memset(&ifr,0,sizeof(struct ifreq));
    memset(&ioc, 0, sizeof(wl_ioctl_t));
    
    /* copy the wifi device name */
    memcpy(ifr.ifr_name, ifName, sizeof(XWifiIfName));

    ioc.cmd = cmd;
    ioc.buf = buf;
    ioc.len = length;
    ioc.set = set;
    ifr.ifr_data = (caddr_t) &ioc;

    res = ioctl(sockFd, SIOCDEVPRIVATE, &ifr);
    
        
    WIFIH_EXIT_E(res);
    return res;    
}

static int wifi_brcm_ioctl_get(int sockFd, const XWifiIfName ifName, int cmd, void *buf, int length)
{
    return wifi_brcm_ioctl(sockFd, ifName, cmd, buf, length, 0);
}

static int wifi_brcm_ioctl_set(int sockFd, const XWifiIfName ifName, int cmd, void *buf, int length)
{
    return wifi_brcm_ioctl(sockFd, ifName, cmd, buf, length, 1);
}




/**
*   @brief This function returns if the interface is a broadcom wireless device or not
*   @param[in] ifName - interface name to check
*   @return - returns 1 if the interface is a broadcom wireless device, else returns 0.
*/
static int wifi_is_iface_brcm_device(const XWifiIfName ifName)
{
    int res;
    int value;
    
    WIFIH_ENTER();
    do
    {
        res = 0;
        res = wifi_brcm_ioctl_get(wextData.sockFd, ifName, WLC_GET_MAGIC, &value, sizeof(int));        
        E_CND_BREAK((res < 0));

        WIFIH_INFO(("MAGIC value = [0x%x]",value));
        res = WLC_IOCTL_MAGIC;

        wextData.swap = false;
        if(value == WIFI_SWAP32(res))
        {
            wextData.swap = true;
            value = wifi_swap32(value);
            
        }

        WIFIH_INFO(("Swap is %s", (wextData.swap ? "Required" : "Not Required")));

        WIFIH_INFO(("value = [0x%x] : WLC_IOCTL_MAGIC = [0x%x]",value,WLC_IOCTL_MAGIC));
        E_CND_BREAK(value != WLC_IOCTL_MAGIC);

        res = wifi_brcm_ioctl_get(wextData.sockFd, ifName, WLC_GET_VERSION, &value, sizeof(int));
        E_CND_BREAK((res < 0));

        value = wifi_swap32(value);
        WIFIH_INFO(("Version = [%d]",value));
        if(value > WLC_GET_VERSION)
            break;
            
        res = 1;    
    }while(0);

   

    if(res < 0)
        res = 0;

    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function returns the wifi interface capabilities. This function is called when the 
*          client calls xwifi_get_capabilities
*
*   @param[in] ifName - name of the wireless interface whose capabilities has to be retrieved
*   @param[out] capabilities - out parameter in which interface capabilities are stored
*
*   @return returns 0 on success, -1 on failure
*/
static int32_t wifi_wext_get_interface_capabilities(const XWifiIfName ifName, XWifiCapabilities  * const capabilities)
{
    int32_t res = 0;
    WifiIfaceObject *ifaceObject;
    WifiTimer wifiTimer;

    WIFIH_ENTER();
    
    do
    {
     
        /* retreive the WifiIfaceObject for the ifName. If not present, then return failure */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));


        /* check if the wifi device is broadcom device or not */
        res = wifi_is_iface_brcm_device(ifName);
        if(!res)
        {
            WIFIH_INFO(("interface [%s] is not broadcom wifi device",ifName));
            res = -1;
            break;
        }

        
        /*Get WiFi standards */
                
        /* set the operating mode */
        capabilities->operatingModes = XWIFI_OPERATING_MODE_MANAGED; /* For now just support managed. Need to query the driver to find out if it supports managed mode or not */
        capabilities->frequencyBands = XWIFI_FREQUENCY_BAND_2_4GHZ; /* For now add 2.4, need to query for the number of channels and then decide . TODO */
        capabilities->encryptionTypes = XWIFI_ENCRYPTION_WEP64 | XWIFI_ENCRYPTION_WEP128;
      
        /* set WPS configuration methods for this interface */
        capabilities->wpsConfigMethods = XWIFI_WPS_CONFIG_LABEL | XWIFI_WPS_CONFIG_DISPLAY | XWIFI_WPS_CONFIG_PUSH_BUTTON | XWIFI_WPS_CONFIG_KEYPAD;

        /* set the features of the wifi interface */
        capabilities->features = 0; /* for now set to 0, in which case we are not supporting estimated times and other info. Check XWIFI_FEATURE_* for more info */
        capabilities->numWEP128KeysSupported = 1; /* TODO for now lets support just 1. Need to query the driver to get the correct information */
        capabilities->numWEP64KeysSupported = 1; /* TODO for now lets support just 1. Need to query the driver to get the correct information */

        capabilities->features |= XWIFI_FEATURE_UUID_AVAILABLE;
        capabilities->features |= XWIFI_FEATURE_SCAN_CONNECTED;
        capabilities->features |= XWIFI_FEATURE_GET_CONNECTION_INFO;
        capabilities->features |= XWIFI_FEATURE_EXTENDED_WPS;
        capabilities->features |= XWIFI_FEATURE_WEP_AUTH_ALG;

        /* As per WiFiHelper ICD spec v5.0, added functionality to request diagnostic information from the wireless network interface */
        capabilities->features |= XWIFI_FEATURE_DIAGNOSTICS;

        /*
            Initialize the Wifi Config driver connect state machine for this interface 
        */
        wifi_wext_brcm_init_connect_sm(ifName);       
        res = 0;


        /* create the connection check timer */
        memset(&wifiTimer,0,sizeof(wifiTimer));
        wifiTimer.wifi_timer_expired_fn = NULL;

        wifiTimer.timerId = wifi_get_connection_check_timer_id(ifName);  
        wifi_add_timer(ifName,&wifiTimer);

        memcpy(brcmIfName,ifName,sizeof(XWifiIfName));
        
    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function sets the operating mode.
*          This function is not yet implemented
*/
static int32_t wifi_wext_configure_interface(const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig)
{
    int32_t res;
    uint32_t value;
    char eventBuf[WLC_IOCTL_SMLEN];
    uint8_t eventMask[WL_EVENTING_MASK_LEN];
    uint32_t event;

    WIFIH_ENTER();

    do
    {
        /* first bring up the interface */
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName, WLC_UP, NULL,0);
        E_CND_BREAK((res < 0));

        res = -1;
        if(interfaceConfig.operatingMode != XWIFI_OPERATING_MODE_MANAGED)
        {
            WIFIH_INFO(("Presently only managed mode is supported..returning failure"));
            break;
        }
        
        /* 
            set the interface to IBSS (Infra BSS) 
            "wl infra 1"
        */
        value = 1;
        value = wifi_swap32(value);

        WIFIH_INFO(("setinfra value = [%d]",value));
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName, WLC_SET_INFRA, &value,sizeof(value));
        E_CND_BREAK((res < 0));

        /* 
            set the interface to managed mode 
            "wl ap 0"
        */
        value = 0;
        WIFIH_INFO(("set ap value = [%d]",value));
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName, WLC_SET_AP, &value,sizeof(value));
        E_CND_BREAK((res < 0));
        
        /* successful in configuring the device */

        /* register for events */
        memset(eventBuf,0,sizeof(eventBuf));
        memset(eventMask,0,sizeof(eventMask));

        /* get the present event mask */
        strcpy(eventBuf,"event_msgs");
        
        res = wifi_brcm_ioctl_get(wextData.sockFd,ifName,WLC_GET_VAR,eventBuf,WLC_IOCTL_SMLEN);

        WIFIH_INFO(("WLC_GET_VAR (event_msgs) returned [%d]",res));
        if(res >= 0)
        {
            /* copy to  eventMask */
            memcpy(eventMask, eventBuf, WL_EVENTING_MASK_LEN);

            /* set the events which we are interested in */
            event = WLC_E_JOIN;
            eventMask[ event / 8] |= (1 << (event % 8));

            event = WLC_E_SCAN_COMPLETE;
            eventMask[ event / 8] |= (1 << (event % 8));

            event = WLC_E_LINK;
            eventMask[ event / 8] |= (1 << (event % 8));

            event = WLC_E_PSK_SUP;
            eventMask[ event / 8] |= (1 << (event % 8));
            
            
            /* set the updated event mask */
            memset(eventBuf, 0, sizeof(eventBuf));
            strcpy(eventBuf,"event_msgs");

            res = strlen(eventBuf) + 1;
            memcpy(eventBuf + res,eventMask, WL_EVENTING_MASK_LEN);
            res += WL_EVENTING_MASK_LEN;

            event = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_VAR,eventBuf,res);            
            WIFIH_INFO(("WLC_SET_VAR (event_msgs) returned [%d] ",event));            
        }
        
        res = 0;

#ifdef WIFI_COUNTRY_REGION_CODE
        memset(eventBuf,0,sizeof(eventBuf));
        res = wifi_brcm_ioctl_get(wextData.sockFd,ifName, WLC_GET_COUNTRY, eventBuf, WLC_CNTRY_BUF_SZ);
        E_CND_BREAK((res < 0));
        WIFIH_INFO(("Driver Country region code [%s]",eventBuf));
        
        memset(eventBuf,0,sizeof(eventBuf));
        strncpy(eventBuf,WIFI_COUNTRY_REGION_CODE,(WLC_CNTRY_BUF_SZ-1));
        WIFIH_INFO(("WIFI_COUNTRY_REGION_CODE defined[%s] PassedToDriver[%s]",WIFI_COUNTRY_REGION_CODE,eventBuf));
        /* use the legacy ioctl */
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName, WLC_SET_COUNTRY, eventBuf, WLC_CNTRY_BUF_SZ);
        E_CND_BREAK((res < 0));
#endif /* WIFI_COUNTRY_REGION_CODE */
    }while(0);

    WIFIH_EXIT(res);    
    return res;
}



/**
*   @brief This function is called when the client calls xwifi_request_scan.
*          This function triggers the scanning of A.Ps. 
*          The scanned data is retrieved when the wifi manager thread calls WifiConfigOps->get_scan_results.
*          wifi_wext_get_scan_results function implements the WifiConfigOps->get_scan_results
*
*   @param[in] ifName - name of the wireless interface 
*   @param[in] band - frequency band to be used for scanning. Presently it is not being supported.
*   @return returns 0 on failure, positive value on success                
*/
static int32_t wifi_wext_start_scan(const XWifiIfName ifName, uint8_t  band)
{
    int32_t res;
    wl_scan_params_t    *params = NULL;
    int32_t paramLength;

    WIFIH_ENTER();

    do
    {
        res = -1;
        paramLength = WL_SCAN_PARAMS_FIXED_SIZE + WL_NUMCHANNELS * sizeof( uint16_t );
        params = WIFI_MALLOC(paramLength);
        E_CND_BREAK((!params));

        memset(params,0,paramLength);
        params->bss_type = DOT11_BSSTYPE_ANY;

        /* broadcast address */
        memset(&params->bssid,0xff,sizeof(struct ether_addr));
        params->scan_type = 0;
        params->nprobes = wifi_swap32(-1);
        params->active_time = wifi_swap32(-1);
        params->passive_time = wifi_swap32(-1);
        params->home_time = wifi_swap32(-1);
        params->channel_num = 0;

        
        /* paramLength = WL_SCAN_PARAMS_FIXED_SIZE + wifi_swap32( params->channel_num ) * sizeof( uint16_t ); */
        paramLength = WL_SCAN_PARAMS_FIXED_SIZE;
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName, WLC_SCAN, params,paramLength);        
        E_CND_BREAK((res < 0));

        res = 0;
    
    }while(0);
   
    if(params)
        WIFI_FREE(params);

    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function is called when the client calls xwifi_connect.
*          This function does the following
*             - stores the A.P information and encryption to be used for connecting in the connectedAPData 
*               of the wifi interface object by calling the function setWifiConnectedAPInfo. This information is retrieved later 
*               by calling the function getWifiConnectedAPInfo.
*             - sets the Wifi Connect state machine event EVENT_WEXT_ASSOCIATE. 
*               Wifi Manager thread on processing this event, calls the function wifi_wext_associate_with_ap 
*               through the Connect state machine
*
*   @param[in] ifName - name of the wifi interface
*   @param[in] AP - Access point to be connected to
*   @param[in] encyrption - connection keys to be used for connection
*   @return returns 0 on success, -1 on failure
*/
static int32_t wifi_wext_connect(const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption)
{
    int32_t res = -1;
    XWifiScanInfo *scanInfoAP = NULL;
    XWifiSSID ssid;
    memset(ssid,0,sizeof(XWifiSSID));
    WifiConnectedAPData connectedAPInfo;
    
    /*first get the XWifiScanInfo object */
    WIFIH_ENTER();

    pthread_mutex_lock(&wext_mutex);
    WIFIH_INFO(("Acquired wext mutex"));

    do
    {
    	f_is_hidden_ssid = 0;
         /* clear off all the events in the Event Queue, so that there are no backlogs */
        wifi_connect_clear_events(ifName);
         
        /* set the supplicant pae state machine for this wifi interface to DISCONENCTED*/        
        wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_DISCONNECT,0);        
        
        
          /*first get the XWifiScanInfo object */
        if(!memcmp(AP->BSSID,xwifi_bss_any,sizeof(XWifiMacAddress)))
        {
            /*if BSSID is not specified, search the scan list with the maximum signal level */
            scanInfoAP = getWifiScanInfoWithMaxSignal(ifName,AP->SSID);
        }
        else
        {
            scanInfoAP = getWifiScanInfoFromMAC(ifName, AP->BSSID);
        }

        
        if(!scanInfoAP)
        {
            /* 
                       ScanInfoAP is NULL. It means we do not have the A.P information in our scanned list or the A.P SSID
                       is hidden. do not break. Let the wext connect state machine figure out on how to connect.
                     */
            f_is_hidden_ssid = 1;
        }
        /*disassociate with any AP, if associated */
        wifi_brcm_ioctl_set(wextData.sockFd, ifName, WLC_DISASSOC , NULL, 0);     

        /* store the connectedAPInfo with AP info and encryption data for later use */
        memset(&connectedAPInfo,0,sizeof(WifiConnectedAPData));
        
        connectedAPInfo.connectedAPInfo = scanInfoAP;
        memcpy(&connectedAPInfo.encryptionInfo,encryption,sizeof(XWifiConnect));
        memcpy(&connectedAPInfo.apInfo,AP,sizeof(XWifiAP));
        
        setWifiConnectedAPInfo(ifName,&connectedAPInfo);

        /* 
            add the event EVENT_WEXT_ASSOCIATE.             
        */        
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);
        res = 0;
        
        
    }while(0);


    pthread_mutex_unlock(&wext_mutex); 
    WIFIH_INFO(("Released wext mutex"));
    
    WIFIH_EXIT(res);
    return res;
    
}



/**
*   @brief This function will be called when the client calls xwifi_disconnect.
*          This function disconnects with the presently connected A.P
*   @param[in] ifName - name of the interface
*   @return returns 0 on success, -1 on failure
*/  
static int32_t wifi_wext_disconnect(const XWifiIfName ifName)
{
    int32_t res = 0;
        
    WIFIH_ENTER();

    pthread_mutex_lock(&wext_mutex);
    WIFIH_INFO(("Acquired wext_mutex"));

    /* clear off all the events in the Event Queue, so that there are no backlogs */
    wifi_connect_clear_events(ifName);

     
    /*set the state STATE_WEXT_NOT_ASSOCIATED of the connect state machine */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_NOT_ASSOCIATED);

    /*disassociate with connected AP */
    wifi_brcm_ioctl_set(wextData.sockFd, ifName, WLC_DISASSOC , NULL, 0);     
  
    WIFIH_INFO(("Stopping the external timer"));
    /* stop the external timer */
    wifi_set_timer(wifi_get_connection_check_timer_id(ifName),0,wifi_wext_timer_expired);
    
    /*logooff the supplicant pae state machine */
    wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_LOGOFF,0);
    
    
    pthread_mutex_unlock(&wext_mutex);   
    WIFIH_INFO(("Released wext mutex"));
    WIFIH_EXIT(res);
    return res;
}

/**
*   @brief This function retrieves the scanned results from the wifi driver and adds the access points in the 
*           scanned data into the Scan List for the wifi interface 
*   @param[in] ifName - name of the wireless interface
*   @return - This function returns 
*               - WIFI_SCAN_COMPLETED, if successfully retrieved the scan data from the wifi driver
*               - WIFI_SCAN_FAILED_TRY_LATER, if the driver has set errno=EAGAIN. When this is returned, 
*                                             wifi manager thread should call this function again to get the scan results
*               - WIFI_SCAN_FAILED_NO_DEVICE - if the wifi interface was a hotplug device and has been removed from the system
*               - WIFI_SCAN_FAILED - if the scan failed for some other reason. Wifi manager thread cna call this function again 
*/
#define WIFI_BCM_SCAN_BUF_LEN (127 * 1024)

static int32_t wifi_wext_get_scan_results(const XWifiIfName ifName)
{
    int32_t res = 0;
    int buflength = WIFI_BCM_SCAN_BUF_LEN;
    unsigned char *buffer = NULL;
    wl_scan_results_t *scanList;
    wl_bss_info_t       *bssInfo;

    WIFIH_ENTER();
    do
    {       
        buffer = WIFI_MALLOC(buflength);
        E_CND_BREAK((!buffer));

        memset(buffer,0,buflength);
        scanList = (wl_scan_results_t *)buffer;
        scanList->buflen = wifi_swap32(buflength);
        
        res = wifi_brcm_ioctl_get(wextData.sockFd,ifName, WLC_SCAN_RESULTS,buffer,buflength);
        if(res < 0)
        {
            WIFIH_INFO(("wifi_brcm_ioctl_get (WLC_SCAN_RESULTS) failed : res =  [%d] : errno = [%d][%s]",res,errno,strerror(errno)));
            if(errno == ENODEV)
                res = WIFI_SCAN_FAILED_NO_DEVICE;        
            else 
                res = WIFI_SCAN_FAILED_TRY_LATER;
            break;
        }

        
        scanList->buflen = wifi_swap32(scanList->buflen);
        scanList->version = wifi_swap32(scanList->version);
        scanList->count = wifi_swap32(scanList->count);


        WIFIH_INFO(("scan buffer length = [%d]",scanList->buflen));
        if(scanList->buflen == 0)
        {
            WIFIH_INFO(("Scan Buflen is 0..need to try later.."));
            res = WIFI_SCAN_FAILED_TRY_LATER;
            break;
        }

        bssInfo = scanList->bss_info;

        WIFIH_INFO(("BSS Count = [%d]",scanList->count));
        
        for(res = 0; res < scanList->count; res++)
        {           
            wifi_brcm_parse_bss_info(ifName,bssInfo);
            bssInfo = (wl_bss_info_t *)((int8_t *)bssInfo + wifi_swap32(bssInfo->length));
        }

        res = WIFI_SCAN_COMPLETED;
    }while(0);


    if(buffer)
        WIFI_FREE(buffer);

    WIFIH_EXIT((res));
    return res;
}




/**
*   @brief This function parses the BSS information present in the data pointer
*   @param[in] ifName - interface name
*   @param[in] data - pointer containing the BSS information
*/
static int wifi_brcm_parse_bss_info(const XWifiIfName ifName, void *data)
{
    wl_bss_info_t *bssInfo = (wl_bss_info_t *)data;
    XWifiScanInfo *scanInfo;
    XWifiMacAddress bssid;
    int i;
    uint32_t rate;
    uint8_t bWEPEnabled;
    uint8_t *ieBuffer;
    uint16_t rssi;

    WIFIH_ENTER();
    memcpy(bssid,&bssInfo->BSSID,sizeof(XWifiMacAddress));

    if(!memcmp(bssid,xwifi_bss_any, sizeof(XWifiMacAddress)))
    {
        WIFIH_INFO(("Mac address is NULL.. ignoring this BSSID"));
        return -1;
    }
    
    /* get the XWifiScanInfo object for this AP */
    
    scanInfo = getWifiScanInfoObject(ifName,bssid);
    if(!scanInfo)
        return -1;

    /* copy the BSSID */
    memcpy(&scanInfo->AP.BSSID,bssid,sizeof(XWifiMacAddress));

    

    /* copy the SSID */
    memcpy(&scanInfo->AP.SSID, bssInfo->SSID, bssInfo->SSID_len);

    
    /* copy the signal level */
    rssi = wifi_swap16(bssInfo->RSSI);
    
    scanInfo->APInfo.rxSignalLevel = (uint8_t)wifi_get_normalized_signal_strength(rssi);

    /* copy the primary channel */
    bssInfo->chanspec = wifi_swap16(bssInfo->chanspec);
    scanInfo->APInfo.primaryChannel = CHSPEC_CHANNEL(bssInfo->chanspec);
    bssInfo->capability = wifi_swap16(bssInfo->capability);
    if(bssInfo->capability & DOT11_CAP_ESS)
    {
        scanInfo->APInfo.operatingMode = XWIFI_OPERATING_MODE_MANAGED;
    }
    else
    {
        scanInfo->APInfo.operatingMode = XWIFI_OPERATING_MODE_MASTER;
    }

    WIFIH_INFO(("SSID[%s] : chanspec[0x%x] : channel[%d]  standards[%x] : BSSID[%02X:%02X:%02X:%02X:%02X:%02X] DriverSignal[%d dBm] MonotonicValue[%d]",
                scanInfo->AP.SSID,wifi_swap16(bssInfo->chanspec),CHSPEC_CHANNEL(wifi_swap16(bssInfo->chanspec)),
                CHSPEC_BAND(wifi_swap16(bssInfo->chanspec)),scanInfo->AP.BSSID[0],
                scanInfo->AP.BSSID[1],scanInfo->AP.BSSID[2],scanInfo->AP.BSSID[3],
                scanInfo->AP.BSSID[4],scanInfo->AP.BSSID[5],bssInfo->RSSI,scanInfo->APInfo.rxSignalLevel));

    scanInfo->APInfo.standards = 0;
    if(CHSPEC_IS2G(bssInfo->chanspec))
    {
        scanInfo->APInfo.standards  |=  XWIFI_STANDARD_802_11_B;
    }

    if(bssInfo->n_cap)
    {
        scanInfo->APInfo.standards |= XWIFI_STANDARD_802_11_N;
    }

    if(CHSPEC_IS5G(bssInfo->chanspec))
    {
        scanInfo->APInfo.standards  |=  XWIFI_STANDARD_802_11_A;
    }
    else
    {
        for (i = 0; i < wifi_swap32(bssInfo->rateset.count); i++)
        {
            rate = bssInfo->rateset.rates[i] & 0x7f;          
            if (rate == 0)
                break;

            if(rate /2 == 54)
            {
                scanInfo->APInfo.standards |= XWIFI_STANDARD_802_11_G;
            }
        }
    }
     
    WIFIH_INFO(("scanInfo standards = [%x]",scanInfo->APInfo.standards));
       

    for(i = 0; i < XWIFI_MAX_NUM_ENCRYPTIONS; i++)
    {
        scanInfo->APInfo.encryptions[i].encryptionType = XWIFI_ENCRYPTION_UNDEF;
    }

    if(!(bssInfo->capability & DOT11_CAP_PRIVACY))
    {
        scanInfo->APInfo.encryptions[0].encryptionType = XWIFI_ENCRYPTION_NONE;
    }
    else
    {
        /* 
            assume WEP is enabled. If WPA/RSN IEs present then set bWEPEnabled to false
         */
        bWEPEnabled = 1;
        /* encyrption is enabled */
        if(wifi_swap32(bssInfo->ie_length))
        {
            ieBuffer = (uint8_t *)(((uint8_t *)bssInfo) + wifi_swap16(bssInfo->ie_offset));
            extract_ies(ieBuffer,wifi_swap32(bssInfo->ie_length),scanInfo);

            if(scanInfo->APInfo.encryptions[0].encryptionType != XWIFI_ENCRYPTION_UNDEF)
            {
                /* WPA/RSN IE present. so set bWEPEnabled to false */
                bWEPEnabled = 0;
            }
        }

        if(bWEPEnabled)
        {
            scanInfo->APInfo.encryptions[0].encryptionType = XWIFI_ENCRYPTION_WEP64;
            scanInfo->APInfo.encryptions[0].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
            scanInfo->APInfo.encryptions[0].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
            scanInfo->APInfo.encryptions[0].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;

            scanInfo->APInfo.encryptions[1].encryptionType = XWIFI_ENCRYPTION_WEP128;
            scanInfo->APInfo.encryptions[1].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
            scanInfo->APInfo.encryptions[1].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
            scanInfo->APInfo.encryptions[1].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;
        }
    }

    WIFIH_EXIT_VOID();
    return 0;
}




/**
*   @brief This function is called when the client calls xwifi_abort_scan 
*/
static int32_t wifi_wext_abort_scan(const XWifiIfName ifName)
{
    int32_t res = 0;

    /*res = wifi_wext_ioctl(wextData.sockFd, ifName, SIOCGIWSCAN, &wextReq); */
    return res;
}


/***************************************************************************
                ----------------------------------------    
//IE Format ->| 1 byte IE code | 1 byte IE Length | Data |
                ----------------------------------------

****************************************************************************/
/**
*   @brief this function extracts the data from the information elements, specifically the WPA and WPA2 data.
*          If WPA/WPA2 data is found, encryption parameter is populated accordingly
*
*   @param[in] eventBuf - Wireless event buffer containing the IEs
*   @param[out] encryption - encryption info is filled in this structure
*   @param[in][out] iIndex - index to be used in encryption array. This variable is incremented if valid WPA/WPA2 is found
*                            and filled in the encryption parameter
*/
static int extract_ies(uint8_t  *ieBuffer,int ieBufLength, XWifiScanInfo *scanInfo)
{
    unsigned char *iebuf;
    bool bCompleted = false;
    int ieLength = 0;
    unsigned char ouiWPA[] = {0x00,0x50,0xf2}; /* oui for WPA */
    unsigned char ouiWPA2[] = {0x00,0x0f,0xac}; /* oui for WPA2 */
    int retval = -1;
    WifiScanInfoList *scanInfoList;
    uint8_t *ie;
    int encryptIndex = 0;
    /* point to the ie buffer */

    scanInfoList = (WifiScanInfoList *)container_of(scanInfo,WifiScanInfoList,scanInfo);    


    iebuf = ieBuffer;
   
    do
    {
        retval = -1;
        ieLength = *(iebuf + 1);
        
        
        switch(*iebuf)
        {
            case IE_WPA:
                WIFIH_INFO_EXTRA(("IE_WPA"));
                if(ieLength <  8 || ((memcmp(iebuf + 2,ouiWPA,3) != 0))) /* || (*(iebuf + 5) != 0x01)) */
                {
                    /*Invalid WPA */
                    WIFIH_INFO_EXTRA(("invalid IE_WPA"));
                    break;
                }


                switch(*(iebuf + 5))
                {
                    /* WPA Version 1 */
                    case 0x01:
                        scanInfo->APInfo.encryptions[encryptIndex].encryptionType = XWIFI_ENCRYPTION_WPA;
                        retval = extract_wpa_data(iebuf + 6,ieLength,ouiWPA,&scanInfo->APInfo.encryptions[encryptIndex]);

                        /*store the WPA IE */
                        ie = WIFI_MALLOC(ieLength + 2);
                        memcpy(ie,iebuf, ieLength + 2);
                        WIFIH_INFO_EXTRA(("IE_WPA : wifi_ie_add_to_list"));

                        /* add the ie to the ielist */
                        scanInfoList->ielist = (struct ielist *)wifi_ie_add_to_list(scanInfoList->ielist,(struct ieattr *)ie);        
                        break;
                    /* WPS */
                    case 0x04:
                        WIFIH_INFO_EXTRA(("WPS IE"));
                        retval = wifi_extract_wps_data((char *)iebuf + 6, ieLength - 6,&scanInfo->APInfo);
                        if(!retval)
                        {
                            /*
                                Set the retval to 1, since we increment the iIndex if retval is set to zero.
                                In the case WPS IE, we do not want iIndex to be incremented.
                            */
                            retval = 1;
                        }
                        break;
                }
                
                break;
            case IE_WPA2:
                WIFIH_INFO_EXTRA(("IE_WPA2"));
                if(ieLength >= 4)
                {
                    scanInfo->APInfo.encryptions[encryptIndex].encryptionType = XWIFI_ENCRYPTION_WPA2;
                    retval = extract_wpa_data(iebuf + 2,ieLength,ouiWPA2,&scanInfo->APInfo.encryptions[encryptIndex]);

                    /*store the RSN IE               */
                    ie = WIFI_MALLOC(ieLength + 2);
                    memset(ie,0,ieLength + 2);
                    memcpy(ie,iebuf, ieLength + 2);
                   
                    WIFIH_INFO_EXTRA(("IE_WPA2 : wifi_ie_add_to_list"));

                    /* add the ie to the ielist */
                    scanInfoList->ielist = wifi_ie_add_to_list(scanInfoList->ielist,(struct ieattr *)ie);
                }
                break;
            default:
                /*unknown ie */
                WIFIH_INFO_EXTRA(("IE UNKNOWN : length = %d\n",*(iebuf + 1)));
                break;
                
        }

        if(retval == 0)
        {
            encryptIndex = (encryptIndex + 1 % XWIFI_MAX_NUM_ENCRYPTIONS);
        }
        
        iebuf += (*(iebuf + 1)) + 2;

        /* check if have completed or not */
        if(iebuf >= ieBuffer + ieBufLength)
        {
            /* we have reached the end of the ie buffer. set bCompleted to true */
            bCompleted = true;
        }
    }while(!bCompleted);

    return retval;
}


/**
*   @brief This function will be called when the client calls xwifi_power_control.
*   @param[in] ifName - name of the wireless interface
*   @param[in] powerState - power state to be set. Should be one of XWIFI_POWER_* constants 
*   @return returns 0 on success, -1 on failure
*/
static int32_t wifi_wext_power_control(const XWifiIfName ifName,const uint32_t powerState)
{

    int res;
    WIFIH_ENTER();

    res = -1;
    switch(powerState)
    {
        case XWIFI_POWER_OFF:
            /* bring down the interface */
            res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_DOWN, NULL ,0);          
            break;

        case XWIFI_POWER_ON:
            /* bring up the interface */
            res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_UP, NULL ,0);
            break;

        default:
            res = -1;
            break;
    }

    if(res < 0)
    {
        WIFIH_INFO(("ifName[%s]Power Control Stat[%d] errno[%s]",
                    ifName, powerState, strerror(errno)));
    }
    
    WIFIH_EXIT(res);

    return res;
}
    


#ifdef WIFI_SUPP_SM_SUPPORT
/**
*   @brief This function will be called by the Wifi Supplicant state machine module.
*          This function will be called to install the WPA/WPA2 keys onto the wifi interface driver
*          once the 4 Way Handshake is completed by the Supplicant state machine module.
*          For TKIP key, this function will be called twice, once with Pairwise key and other with 
*          Group Key (since Group key is not part of 4 Way handshake,instead 2 Way Group handshake is carried out.
*
*          This function install the WPA keys using the wireless extension ioctl SIOCSIWENCODEEXT
*   @param[in] wpaKeys - WPA keys to be installed
*   @param[in] ifName -  name of the wifi interface
*/
static int wifi_wext_install_wpa_keys(WifiWpaKeys *wpaKeys,const char *ifName)
{
    int res = -1;

    #if 0
    struct iw_encode_ext *encode_ext;
    struct iwreq req;
    int ext_length;
    WIFIH_ENTER();
    uint8_t keyIndex;
    uint8_t keyLength;
    WifiConnectedAPData *connectedAPInfo;
    WifiWpaKeyInfo *wpaK;

    wpaK = wpaKeys->keys;

    /* Get the connectedAPInfo */
    connectedAPInfo = getWifiConnectedAPInfo(ifName);

    if(connectedAPInfo == NULL)
    {
        /* Seems like, wifi interface is not connected to any A.P */
        return -1;
    }

    ext_length = sizeof(struct iw_encode_ext) + TK_KEY_LENGTH;
    encode_ext = malloc(ext_length);

    /* 
        install all the WPA keys stored in the wpaKeys. Please see the structure WifiWpaKeys in 
        the file wifi_eapol.h for more information 
    */
    do
    {       

        if(wpaK->type == 0)
        {
            res = -1;
            E_CND_BREAK(res);
        }

        
        memset(&req,0,sizeof(struct iwreq));        
        memset(encode_ext,0,sizeof(struct iw_encode_ext) + TK_KEY_LENGTH);

        /*first set the TK       */
        if(wpaK->type == EAPOL_KEY_DESC_TYPE_CCMP)
        {
            keyLength = CCMP_KEY_LENGTH;
            encode_ext->alg = IW_ENCODE_ALG_CCMP;
        }
        else
        {
            keyLength = TKIP_KEY_LENGTH;
            encode_ext->alg = IW_ENCODE_ALG_TKIP;
        }
        keyIndex = wpaK->keyIndex;

        /* store th key index. Key Index should be plus one */
        req.u.encoding.flags = keyIndex + 1;
        req.u.encoding.flags |= IW_ENCODE_TEMP;

        req.u.encoding.pointer = (caddr_t) encode_ext;
        req.u.encoding.length = sizeof(struct iw_encode_ext) + keyLength;

    
        encode_ext->key_len = keyLength;

        encode_ext->addr.sa_family = ARPHRD_ETHER;

        /* copy the MAC address */
        memcpy(encode_ext->addr.sa_data,wpaK->addr,sizeof(XWifiMacAddress));

        /*copy the key */
        memcpy(encode_ext->key, wpaK->u.CCMP.key,keyLength);

        encode_ext->ext_flags |= IW_ENCODE_EXT_RX_SEQ_VALID;
        memcpy(encode_ext->rx_seq, wpaK->keyRSC,6);

        if(wpaK->flags & WIFI_KEY_GROUPWISE)
            encode_ext->ext_flags |= IW_ENCODE_EXT_GROUP_KEY;

        if(wpaK->flags & WIFI_KEY_SET_TX)
            encode_ext->ext_flags |= IW_ENCODE_EXT_SET_TX_KEY;
        
        res = wifi_wext_ioctl(wextData.sockFd,ifName,SIOCSIWENCODEEXT,&req);
    
        E_CND_BREAK(res);
        wpaKeys->noOfKeys--;
        wpaK++;
        
    }while(wpaKeys->noOfKeys > 0);

    free(encode_ext);
    WIFIH_EXIT(res);
    #endif
    return res;
}
#endif


/**
* TODO : Take the MAC of the associated AP from getConnectedAPInfo function, instead of comparing with zero address
*/

/**
*   @brief This function is called by the wifi_wext_check_if_associated function to check if the wifi interface
*          is associated with the A.P or not.
*          This function does the SIOCGIWAP ioctl to get the present associated A.P. If this ioctl returns 
*          NULL MAC address, it means that the wifi interface is not associated with any A.P
*   @param[in] ifName - name of the wireless interface
*   @return returns 1 if associated with any A.P, else returns 0
*/
static uint8_t wifi_wext_is_associated_with_ap(char *ifName)
{
    int res;
    XWifiMacAddress zeroAddr;
    XWifiMacAddress apAddr;
    
    WIFIH_ENTER();
    memset(zeroAddr,0,sizeof(zeroAddr));
    memset(apAddr,0,sizeof(apAddr));
	
    do
    {

		res = wifi_brcm_ioctl_get(wextData.sockFd,ifName,WLC_GET_BSSID,apAddr,sizeof(XWifiMacAddress));
        E_CND_BREAK((res < 0));

        {
            #ifdef WIFI_HELPER_DEBUG
            int i;            
            
            for(i = 0; i < 6; i++)
            {
                printf("%x:",(uint8_t)apAddr[i]);               
            }
            printf("\n");
            #endif
        }
        res = 1;
        /* if the returned mac address is NULL, then it means the wifi interface is not associated with A.P */

        if(!memcmp(apAddr,zeroAddr,sizeof(XWifiMacAddress)))
        {
            /*the access point is still not associated       */
            res = 0;
        }
    }while(0);
    
    if(res == -1)
        res = 0;            
    

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief Dummy function 
*/
void wifi_wext_donothing(char *ifName)
{
    
}


/**
*   @brief This function is called by the wext Connect state machine when the wext connect 
*          event EVENT_WEXT_ASSOCIATE is generated. This function can be called for other events as well
*          depending on the state of the wext connect state machine. 
*          Please see 'wifi_wext_conn_state_table' function table in wifi_wext_sm.c for all the possibilities.
*
*          This function associates with the A.P. Access Point and encryption information for the association is retrieved
*          by calling the getWifiConnectedAPInfo for the ifName. This function then sends series of ioctls depending on the 
*          encryption type set in the XWifiConnect structure by the client when it called xwifi_connect
*
*          This function first sets the wext connect state machine state to STATE_WEXT_ASSOCIATING. 
*          After sending the appropriate ioctls, it generates wext connct state machine event EVENT_WEXT_CHECK_FOR_AP
*          by calling wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_EXTERNAL,EVENT_WEXT_CHECK_FOR_AP) if everything was successful
*          If any ioctl fails, it set the wext connect state machine event EVENT_WEXT_DISASSOCIATED.
*
*   @param[in] ifName - name of the wireless interface 
*   @return returns none
*/
void wifi_wext_associate_with_ap(char *ifName)
{
    int32_t res = -1;
    XWifiSSID ssid;
    memset(ssid,0,sizeof(XWifiSSID));
    WifiConnectedAPData *connectedAPInfo;
    WifiIfaceObject *ifaceObject;
    XWifiScanInfo *scanInfoAP = NULL;
    uint32_t opMode;
    uint32_t authType;
    uint32_t wpaAuth;
    uint32_t wlSec;
    uint32_t wpaSup;
    char setBuf[WLC_IOCTL_SMLEN];
    int setBufLength;
    wl_join_params_t join;
    WIFIH_ENTER();

    pthread_mutex_lock(&wext_mutex);
    WIFIH_INFO(("Acquired wext mutex"));
    do
    {
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));
        
        res = wifi_conn_sm_get_state(ifName);
        
        /*set the state to STATE_WEXT_ASSOCIATING */
        wifi_conn_sm_set_state(ifName, STATE_WEXT_ASSOCIATING);

        #if 0
        if(res != STATE_WEXT_NOT_ASSOCIATED)
        {
            WIFIH_INFO(("No need to send the below commands.. since we have already configured this with the driver"));
            res = 0;
            break;
        }
        #endif
        
        scanInfoAP = scanForWifiScanInfoObject(ifName,NULL);
        if(!scanInfoAP)
        {
            /*  No ScanInfo Object is found.
                We might need to scan again 
            */
            WIFIH_INFO(("No ScanInfoObject found. We need to trigger internal scan : setting event EVENT_WEXT_INTERNAL_SCAN"));
            wifi_connect_add_event(ifName,EVENT_WEXT_INTERNAL_SCAN);
            break;
                
        }
 
        
        /* get the connectedAPInfo for this wifi interface */
        connectedAPInfo = getWifiConnectedAPInfo(ifName);
        
        E_CND_BREAK((!connectedAPInfo));

        WIFIH_INFO(("A.P SSID in the scan list [%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",connectedAPInfo->connectedAPInfo->AP.SSID,
                connectedAPInfo->connectedAPInfo->AP.BSSID[0],connectedAPInfo->connectedAPInfo->AP.BSSID[1],connectedAPInfo->connectedAPInfo->AP.BSSID[2],
                connectedAPInfo->connectedAPInfo->AP.BSSID[3],connectedAPInfo->connectedAPInfo->AP.BSSID[4],connectedAPInfo->connectedAPInfo->AP.BSSID[5]));
        WIFIH_INFO(("A.P SSID provided by client [%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",connectedAPInfo->apInfo.SSID,
                connectedAPInfo->apInfo.BSSID[0],connectedAPInfo->apInfo.BSSID[1],connectedAPInfo->apInfo.BSSID[2],
                connectedAPInfo->apInfo.BSSID[3],connectedAPInfo->apInfo.BSSID[4],connectedAPInfo->apInfo.BSSID[5]));
        

        E_CND_BREAK((!scanInfoAP));


        /* opMode is IBSS */
        //opMode = wifi_swap32(1); 
        opMode = 1;

       
        res = 0;
        switch(connectedAPInfo->encryptionInfo.encryptionType)
        {
            case XWIFI_ENCRYPTION_NONE:
                ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus = WIFI_WEXT_BCM_PORT_AUTHORIZED;
                
                /* set authentication type to open system */
                authType = WL_AUTH_OPEN_SYSTEM;

                /* set wpaAuth to Disabled */
                wpaAuth = WPA_AUTH_DISABLED;

                /* set wireless security to None */
                wlSec = 0;

                /* set the wpa supplicant to internal */
                wpaSup = 1;
                break;

            case XWIFI_ENCRYPTION_WEP64:
            case XWIFI_ENCRYPTION_WEP128:
                ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus = WIFI_WEXT_BCM_PORT_AUTHORIZED;
                
                /* set authentication type to open/shared */
#if 0
                authType = WL_AUTH_OPEN_SHARED;
#else
                if((connectedAPInfo->encryptionInfo.u.WEP64.authAlg == XWIFI_WEP_AUTH_ALG_SHARED_KEY) || \
                    (connectedAPInfo->encryptionInfo.u.WEP128.authAlg == XWIFI_WEP_AUTH_ALG_SHARED_KEY))
                {
                    authType = WL_AUTH_SHARED_KEY;
                    WIFIH_INFO(("WEP%s WL_AUTH_SHARED_KEY",((connectedAPInfo->encryptionInfo.encryptionType == \
                                XWIFI_ENCRYPTION_WEP64) ? "64" : "128")));
                }
                else if((connectedAPInfo->encryptionInfo.u.WEP64.authAlg == XWIFI_WEP_AUTH_ALG_OPEN) || \
                        (connectedAPInfo->encryptionInfo.u.WEP128.authAlg == XWIFI_WEP_AUTH_ALG_OPEN))
                {
                    authType = WL_AUTH_OPEN_SYSTEM;
                    WIFIH_INFO(("WEP%s WL_AUTH_OPEN_SYSTEM",((connectedAPInfo->encryptionInfo.encryptionType == \
                                XWIFI_ENCRYPTION_WEP64) ? "64" : "128")));
                }
                else
                {
                    authType = WL_AUTH_OPEN_SHARED;
                    WIFIH_INFO(("WEP%s WL_AUTH_OPEN_SHARED",((connectedAPInfo->encryptionInfo.encryptionType == \
                                XWIFI_ENCRYPTION_WEP64) ? "64" : "128")));
                }
#endif /* #if 0 */

                /* set wpaAuth to Disabled */
                wpaAuth = WPA_AUTH_DISABLED;

                /* set wireless security to wep */
                wlSec = WEP_ENABLED;

                /* set wpa supplicant to internal */
                wpaSup = 1;

                
                break;

            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2:
            {
                XWifiEncryption *wifiEnc = NULL;
                XWifiEncryption tmpEnc;
                int i;

                ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus = 0;
                for(i = 0; i < XWIFI_MAX_NUM_ENCRYPTIONS;i++)
                {
                    if(connectedAPInfo->connectedAPInfo->APInfo.encryptions[i].encryptionType == connectedAPInfo->encryptionInfo.encryptionType)
                    {
                        wifiEnc = &connectedAPInfo->connectedAPInfo->APInfo.encryptions[i];
                        break;
                    }

                }

                if(wifiEnc == NULL)
                {
                    WIFIH_INFO(("Encryption settings provided by the client do not match with that of A.P"));                     

                    /* Even though encryption settings provided by the client do not match, lets still try to connect
                        with the A.P using the settings provided by the client.
                    */
                    
                    memset(&tmpEnc,0,sizeof(tmpEnc));
                    tmpEnc.encryptionType = connectedAPInfo->encryptionInfo.encryptionType;
                    tmpEnc.authenticationSuite = XWIFI_AUTHENTICATION_SUITE_PSK;
                    if(tmpEnc.encryptionType == XWIFI_ENCRYPTION_WPA)
                    {
                        tmpEnc.pairwiseCiphers = XWIFI_CIPHER_SUITE_TKIP;
                        tmpEnc.groupCiphers = XWIFI_CIPHER_SUITE_TKIP;
                    }
                    else
                    {
                        tmpEnc.pairwiseCiphers = XWIFI_CIPHER_SUITE_CCMP;
                        tmpEnc.groupCiphers = XWIFI_CIPHER_SUITE_CCMP;                            
                    }

                    wifiEnc = &tmpEnc;
                }


               
                /* set authentication type to open system */
                authType = WL_AUTH_OPEN_SYSTEM;

                /* set wpaAuth to WPA/WPA2 */
                if(wifiEnc->encryptionType == XWIFI_ENCRYPTION_WPA)
                {                 
                    wpaAuth = WPA_AUTH_PSK;
                }
                else
                {
                    wpaAuth = WPA2_AUTH_PSK;
                }

                if(wifiEnc->authenticationSuite == XWIFI_AUTHENTICATION_SUITE_UNSUPPORTED)
                {
                    wpaAuth >>= 1;
                }

                
                if((wifiEnc->pairwiseCiphers == XWIFI_CIPHER_SUITE_TKIP) && (wifiEnc->groupCiphers == XWIFI_CIPHER_SUITE_TKIP))
                    wlSec = TKIP_ENABLED;
                else if((wifiEnc->pairwiseCiphers == XWIFI_CIPHER_SUITE_CCMP) && (wifiEnc->groupCiphers == XWIFI_CIPHER_SUITE_CCMP))
                    wlSec = AES_ENABLED;
                else
                    wlSec = TKIP_ENABLED | AES_ENABLED;

                
                /* set wpa supplicant to internal */
                wpaSup = 1;
                 
                break;
            }

            /* Internal WPS is in process and as part of it we need to associate with the AP */
            case WIFI_ENCRYPTION_WPS:
                ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus = WIFI_WEXT_BCM_PORT_AUTHORIZED;
                
                 /* set authentication type to open system */
                authType = WL_AUTH_OPEN_SYSTEM;

                /* set wpaAuth to Disabled */
                wpaAuth = WPA_AUTH_DISABLED;

                /* set wireless security to None */
                wlSec = AES_ENABLED;

                wpaSup = 0;
                break;
            case XWIFI_ENCRYPTION_UNSUPPORTED:
                break;
        }


        WIFIH_INFO(("Mode = [%x] : Auth Type = [0x%x] : Security = [0x%x] : Supplicant = [%d] :wpaAuth = [%d]",opMode,authType,wlSec, wpaSup,wpaAuth));

        opMode = wifi_swap32(opMode);
        authType = wifi_swap32(authType);
        wlSec = wifi_swap32(wlSec);
        wpaSup = wifi_swap32(wpaSup);
        wpaAuth = wifi_swap32(wpaAuth);
        
        /* set the infra mode */
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_INFRA,&opMode,sizeof(opMode));
        E_CND_BREAK((res < 0));

        /* set the authentication type */
        memset(setBuf,0,sizeof(setBuf));
        strcpy(setBuf,"auth");
        setBufLength = strlen(setBuf) + 1;
        memcpy(setBuf + setBufLength,&authType, sizeof(authType));
        setBufLength += sizeof(authType);
        
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_VAR,setBuf,setBufLength);
        E_CND_BREAK((res < 0));

        /* set the wpa authentication type */
        memset(setBuf,0,sizeof(setBuf));
        strcpy(setBuf,"wpa_auth");
        setBufLength = strlen(setBuf) + 1;
        memcpy(setBuf + setBufLength,&wpaAuth, sizeof(wpaAuth));
        setBufLength += sizeof(authType);
        
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_VAR,setBuf,setBufLength);
        E_CND_BREAK((res < 0));

        
        /* set wireless security */
        res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_WSEC,&wlSec,sizeof(wlSec));
        E_CND_BREAK((res < 0));


        /* set the wpa supplicant : internal or external if  not associating for WPS */
        if(connectedAPInfo->encryptionInfo.encryptionType != WIFI_ENCRYPTION_WPS)
        {
            memset(setBuf,0,sizeof(setBuf));
            strcpy(setBuf,"sup_wpa");
            setBufLength = strlen(setBuf) + 1;
            memcpy(setBuf + setBufLength,&wpaSup, sizeof(wpaSup));
            setBufLength += sizeof(authType);

            res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_VAR,setBuf,setBufLength);
            E_CND_BREAK((res < 0));
        }

      

        res = 0;
        switch(connectedAPInfo->encryptionInfo.encryptionType)
        {
            case XWIFI_ENCRYPTION_WEP64:
            case XWIFI_ENCRYPTION_WEP128:
            {
                /* Add the wep key and set the wep key index */
                wl_wsec_key_t secKey;
                uint32_t keyIndex;
                
                memset(&secKey,0,sizeof(secKey));
                keyIndex = connectedAPInfo->encryptionInfo.u.WEP64.defaultKeyIndex;

                if(connectedAPInfo->encryptionInfo.encryptionType == XWIFI_ENCRYPTION_WEP64)
                {
                    secKey.len = XWIFI_WEP64_KEY_LENGTH;        
                    secKey.algo = CRYPTO_ALGO_WEP1;
                }
                else
                {
                    secKey.len = XWIFI_WEP104_KEY_LENGTH;
                    secKey.algo = CRYPTO_ALGO_WEP128;
                }

                /* copy the wep key */
                memcpy(secKey.data, connectedAPInfo->encryptionInfo.u.WEP64.key[keyIndex],secKey.len);


                secKey.len = wifi_swap32(secKey.len);
                secKey.index = wifi_swap32(keyIndex);
                secKey.algo = wifi_swap32(secKey.algo);
                
                secKey.flags = WL_PRIMARY_KEY;
                secKey.flags = wifi_swap32(secKey.flags);
                
                    
                res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_KEY,&secKey,sizeof(secKey));
                E_CND_BREAK((res < 0));

                /* set the primary key */
                keyIndex = wifi_swap32(keyIndex);
                res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_KEY_PRIMARY,&keyIndex,sizeof(keyIndex));
                
                break;
            }
            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2:
            {
                /* Add the WPA/WPA2 PSK */
                wsec_pmk_t  psk;
                memset(&psk,0,sizeof(psk));

                res = -1;
                if(!connectedAPInfo->encryptionInfo.u.WPA.isAscii)
                    break;
                
                psk.key_len = connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.length;

                memcpy(psk.key, connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key, psk.key_len);
                psk.key_len = wifi_swap16(psk.key_len);
                psk.flags = wifi_swap16(WSEC_PASSPHRASE);

                res = wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_WSEC_PMK,&psk,sizeof(psk));
                res = 0;
                #ifdef WIFI_SUPP_SM_SUPPORT
                wifi_supp_temp_init_handshake(ifName);
                #endif
                break;
            }
        }

        if(res)
            break;

        /* set the SSID and BSSID */
        memset(&join, 0, sizeof(join));
        if(0 == f_is_hidden_ssid)
        {
            memcpy(&join.params.bssid,connectedAPInfo->connectedAPInfo->AP.BSSID,sizeof(XWifiMacAddress));

            join.ssid.SSID_len = strlen((char *)connectedAPInfo->apInfo.SSID);        
            memcpy(join.ssid.SSID,connectedAPInfo->apInfo.SSID,join.ssid.SSID_len);
            join.ssid.SSID_len = wifi_swap32(join.ssid.SSID_len);

            res =  wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_SSID,&join,sizeof( wl_join_params_t ));
            E_CND_BREAK((res < 0));
        }
        else
        {
            join.ssid.SSID_len = strlen((char *)connectedAPInfo->apInfo.SSID);
            memcpy(join.ssid.SSID,connectedAPInfo->apInfo.SSID,join.ssid.SSID_len);
            join.ssid.SSID_len = wifi_swap32(join.ssid.SSID_len);
            res =  wifi_brcm_ioctl_set(wextData.sockFd,ifName,WLC_SET_SSID,&join.ssid,sizeof( wlc_ssid_t ));
            E_CND_BREAK((res < 0));
        }

        res = 0;
    }while(0);


    if(res)
    {
        WIFIH_INFO(("Associating with the AP failed"));
        if(errno == ENODEV)
        {
             /* device plugged out */
             wifi_manager_dev_plugged_out(ifName);
        }
        else
        {
            /* association failed.. need to try again. Generate the event EVENT_WEXT_DISASSOCIATED */
            wifi_connect_add_event(ifName,EVENT_WEXT_DISASSOCIATED);
        }
    }
    pthread_mutex_unlock(&wext_mutex);   
    WIFIH_INFO(("Released wext mutex"));
    
    WIFIH_EXIT_VOID();
}


/**
*   @brief This function is called by the wext connect state machine when the event EVENT_WEXT_ASSOCIATED is generated.
*          This function puts the wifi supplicant state machine to appropriate state in the case of WPA/WPA2 encryption
*          to carry out the 4 Way Handshake. In the case of WEP and no encryption, it set the supplicant state machine state
*          to SUPP_PAE_EVENT_FORCE_AUTH, since there is no need to carry out the 4 Way handshake and a timer is started 
*          to check the status of the A.P every 5 seconds. External timer id maintained by the supplicant state machine 
*          is used for this purpose. Please see the enum supp_pae_timers in the wifi_supp_pae_sm.h for more information
*       
*          This function sets the wext connect state machine state to STATE_WEXT_ASSOCIATED. 
*          This function also sets the WifiIfaceObject state to WIFI_STATE_STA_CONNECTED. This state is managed by wifi_manager.h for each
*          wifi interface in the interface list. Please see wifi_manager.c for more information.
*   @param[in] ifName - name of the wifi interface
*/
void wifi_wext_associated_with_ap(char *ifName)
{
    WifiConnectedAPData *connectedInfo;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();

    
    /*set the wifi connect state machine state to STATE_WEXT_ASSOCIATED */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_ASSOCIATED);

    /*
        stop the external timer
    */
    WIFIH_INFO(("Stopping the external timer"));
    wifi_set_timer(wifi_get_connection_check_timer_id(ifName),0,wifi_wext_timer_expired);          


   
    /* set the WifiIfaceObject state to CONNECTED */
    if(wifi_manager_set_iface_state(ifName,WIFI_STATE_STA_CONNECTED) == -1)
    {
        WIFIH_INFO(("Wifi interface [%s] is in WPS Enrolling state",ifName));
        WIFIH_EXIT_VOID();
        return;
    }
    

    /*need to fire the event XWIFI_EVENT_CONNECTION_ESTABLISHED */
    connectedInfo = getWifiConnectedAPInfo(ifName);
    ifaceObject = getWifiInterfaceObject(ifName);
    
    if(connectedInfo)
    {
         /* get the mac address of the connected A.P and store it */
        wifi_wext_get_connected_ap_bssid(ifName);
         
        WIFIH_INFO(("encryptionType = %d",connectedInfo->encryptionInfo.encryptionType));
        
        switch(connectedInfo->encryptionInfo.encryptionType)
        {
            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2:
                

                /* 
                    check if bSupplicantRequired for this interface is set to true or false. If set to true, then 
                    the Wifi Helper supplicant statemachine will be used for 4 Way handshake
                */
                if(ifaceObject->configOps->bSupplicantRequired)
                {
                    /* 
                        set the supplicant back end state machine to IDLE.
                        To generate the supplicant back end event, SUPP_PAE_EVENT_BACK_END is used.
                    */
                    wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_BACK_END,SUPP_PAE_BE_EVENT_IDLE);                   
                    break;
                }
                else
                {                    
                    /* 
                        4 way Handshake is carried out by drivers. Fire the connection established event if 
                        Supplicant state machine state is PORT_AUTHORIZED 
                    */

                    WIFIH_INFO(("Supplicant Port = [%d] : [%d][%x]",ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus,(WIFI_WEXT_BCM_ASSOCIATED | WIFI_WEXT_BCM_PORT_AUTHORIZED),(WIFI_WEXT_BCM_ASSOCIATED | WIFI_WEXT_BCM_PORT_AUTHORIZED)));
                    if(ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus != (WIFI_WEXT_BCM_ASSOCIATED | WIFI_WEXT_BCM_PORT_AUTHORIZED))
                    {
                        WIFIH_INFO(("Supplicant Port is still not authorized.. Need to wait for that event from the drives"));
                        break;
                    }
                    /*
                        Supplicant Port is Authorized.. Fall through and fire the CONNECTION_ESTABLISHED event to the client 
                    */
                    WIFIH_INFO(("Supplicant Port is authorized"));
                }
              

            default:
                WIFIH_INFO(("firing XWIFI_EVENT_CONNECTION_ESTABLISHED"));
                wifih_add_event(XWIFI_EVENT_CONNECTION_ESTABLISHED,ifName);

                /* 
                    set the supplicant pae state machine to FORCEAUTH as there
                    is no need to carryout authentication with the Authenticator (or Access point )
                */

                wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_FORCE_AUTH,0);


                #if 0 /* WIRELESS_EVENT_SUPPORTED */
                /*
                    set the supplicant external timer to check the 
                    status of the Access point periodically
                */
                WIFIH_INFO(("Setting the timer to check the status periodically"));
                wifi_set_timer(wifi_get_connection_check_timer_id(ifName),5,wifi_wext_timer_expired);
                #endif
                
                break;
        }   
    }
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function will be called by the wifi connect state machine for the event EVENT_WEXT_CHECK_FOR_AP.
*          This function checks if the wifi interface is associate with the A.P or not by calling wifi_wext_is_associated_with_ap.
*          It tries 30 times to check if the wifi interface is associated with the A.P or not.
*          After 30 tries, if the wifi interface is not associated, then the wext connect state machine event EVENT_WEXT_ASSOCIATE
*          is generated to start trying to associate again
*/
void wifi_wext_check_if_associated(char *ifName)
{
    WIFIH_ENTER();
    uint8_t noOfAttempts = 0;
    
    /*set the state to STATE_WEXT_CHECKING */

    #if 0
    wifi_conn_sm_set_state(ifName, STATE_WEXT_CHECKING);
    #endif
    do
    {
        if(wifi_wext_is_associated_with_ap(ifName))
        {
            break;
        }

        sleep_for(100);
        noOfAttempts++;
    }while(noOfAttempts < 30);

    if(noOfAttempts < 30)
    {
        /*associated, add the event EVENT_WEXT_ASSOCIATED */
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATED);
        
    }   
    else
    {
        /* Not Associated. We need to keep on trying until the client calls disconnect */
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);
    }
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function sets the wext connect state machine state to STATE_WEXT_NOT_ASSOCIATED
*          for the wifi interface - ifName
*/
void wifi_wext_disassociate_with_ap(char *ifName)
{
    WIFIH_ENTER();
    /*set the state to STATE_WEXT_CHECKING */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_NOT_ASSOCIATED);  

    WIFIH_EXIT_VOID();
}





/**
*   @brief This function is called to check if the wifi interface is associated
*          with the A.P or not. 
*          This function is called when the external timer expired. External timer is set to 5 seconds.
*          Every 5 seconds this function is called to check the A.P status. If the wifi interface is associated
*          with A.P, the timer is again restarted for 5 seconds.
*          If the wifi interface is not associated and the present state of the wext connect state machine is STATE_WEXT_ASSOCIATED,
*          then it means that the association with the A.P is dropped.
*          So an event XWIFI_EVENT_CONNECTION_DROPPED is fired to the client to notify that the wifi interface is 
*          no longer connected with the A.P, sets the wifi iface object state to WIFI_STATE_STA_CONNECTING and
*          generates the wext connect state machine event to EVENT_WEXT_DISASSOCIATED, so that the re association with the
*          A.P is started. 
*          
*/
void wifi_wext_check_if_not_associated(char *ifName)
{
    WIFIH_ENTER();
	
    /*no need to change the state */
    /*just check if the station is associated with access point. */
    /*If not associated, then need to add event EVENT_WEXT_DISASSOCIATED */

    if(!wifi_wext_is_associated_with_ap(ifName))
    {
        /*
            Not associated. Set the event EVENT_WEXT_DISASSOCIATED if the state machine
            is in the state STATE_WEXT_ASSOCIATED, else set the event EVENT_WEXT_DISASSOCIATE
            
        */
        if(wifi_conn_sm_get_state(ifName) == STATE_WEXT_ASSOCIATED)
        {
            /* Notify the client that the connection has dropped. 
                Start tryint to connect to the A.P */
           
            wifih_add_event(XWIFI_EVENT_CONNECTION_DROPPED, ifName);

            /* set the WifiIfaceObject state to CONNECTING */
            wifi_manager_set_iface_state(ifName,WIFI_STATE_STA_CONNECTING);
        }

        /* generate the wext connect state machine event EVENT_WEXT_DISASSOCIATED, so that the reassociation starts again */
        wifi_connect_add_event(ifName,EVENT_WEXT_DISASSOCIATED);

        /* 
            generate the supplicant state machine event SUPP_PAE_EVENT_DISCONNECT, so that the supplicant 
            state machine goes to DISCONNECTED state
        */
        wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_DISCONNECT,-1);
        
    }
    else
    {
        /* restart the timer to recheck the status */
        wifi_set_timer(wifi_get_connection_check_timer_id(ifName),5,wifi_wext_timer_expired);
    }
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function is called if the wext connect state machine is in the state STATE_WEXT_ASSOCIATED
*          and the event is EVENT_WEXT_DISASSOCIATED
*/
void wifi_wext_disassociated_with_ap(char *ifName)
{
    WIFIH_ENTER();
    
    /*set the state to STATE_WEXT_ASSOCIATING */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_ASSOCIATING);

    /* generate the event ASSOCIATE */
    wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);

    /* fire the event XWIFI_EVENT_CONNECTION_DROPPED to the client */
    wifih_add_event(XWIFI_EVENT_CONNECTION_DROPPED,ifName);

    WIFIH_EXIT_VOID();
}



/**
*   @brief This function is called to trigger an internal scan.
*          This function will be called when the wext connect state machine is in the state STATE_WEXT_ASSOCIATING
*          and the event EVENT_WEXT_INTERNAL_SCAN is received. This event is generated from the function wifi_wext_associate_with_ap
*          if there are no scan results available for that wifi interface.
*
*   @param[in] ifName - name of the wifi interface
*/
void wifi_wext_trigger_internal_scan(char *ifName)
{
    WIFIH_ENTER();
    int retval;
    int noOfAttempts;
    
    /*set the state to STATE_WEXT_SCANNING_INTERNAL */

    wifi_conn_sm_set_state(ifName, STATE_WEXT_SCANNING_INTERNAL);
    
    wifi_wext_start_scan(ifName,0);
 

    noOfAttempts = 0;
    do
    {
        retval = wifi_wext_get_scan_results(ifName);

        if(retval == WIFI_SCAN_COMPLETED)
            break;

        if(retval == WIFI_SCAN_FAILED_NO_DEVICE)
        {
            WIFIH_INFO(("Device is plugged out.."));
            /* device is plugged out */
            wifi_manager_dev_plugged_out(ifName);
            WIFIH_EXIT_VOID();
            return;        
        }
        
        sleep_for(3000);
        noOfAttempts++;
    }while(noOfAttempts < 4);


    
    /* set the wext connect sm event EVENT_WEXT_ASSOCIATE if not called from wifi_wext_wps_get_cred */
    wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);
    WIFIH_EXIT_VOID();
}



/**
*   @brief This function is called when the external timer is expired.
*          This function calls the function wifi_wext_check_if_not_associated to check the association status with the A.P
*/
static void wifi_wext_timer_expired(const char *ifName,int timerId)
{
    WIFIH_ENTER();
    wifi_wext_check_if_not_associated((char *)ifName);
    WIFIH_EXIT_VOID();
}


#ifdef WIFI_SUPP_SM_SUPPORT
/**
*   @brief This function is called by the wifi supplicant state machine module once the 4 way handshake is completed
*          and the PAE port is authorized. Please see wifi_manager.h for more comments on this.
*
*          This function sets the event XWIFI_EVENT_CONNECTION_ESTABLISHED to notify to the client that the
*          connection with the A.P is established and starts external timer to check the status of the A.P periodically.
*       
*          This function is called only for WPA/WPA2 encryption association with the A.P
*/
static int wifi_wext_port_authorized(const char *ifName, bool bAuthorized)
{
    WIFIH_ENTER();
    WifiConnectedAPData *connectedAPData;

    connectedAPData = getWifiConnectedAPInfo(ifName);

    if(!connectedAPData)
    {
        WIFIH_INFO(("Connected AP information is NULL, returning -1"));
        return -1;
    }

    if(bAuthorized)
    {       
        wifih_add_event(XWIFI_EVENT_CONNECTION_ESTABLISHED,ifName);

        #if 0 /* WIRELESS_EVENT_SUPPORTED */
        /*
            set the supplicant external timer to check the 
            status of the Access point periodically
        */
        wifi_set_timer(wifi_get_connection_check_timer_id(ifName),5,wifi_wext_timer_expired);
        #endif
    }
    else
    {   
         /* generate the wext connect state machine event EVENT_WEXT_DISASSOCIATED, so that the reassociation starts again */
        wifi_connect_add_event(ifName,EVENT_WEXT_DISASSOCIATED);

        /* 
            generate the supplicant state machine event SUPP_PAE_EVENT_DISCONNECT, so that the supplicant 
            state machine goes to DISCONNECTED state
        */

        wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_DISCONNECT,-1);
        
    }
    
    WIFIH_EXIT_VOID();

    return 0;
}
#endif


static void wifi_wext_get_connected_ap_bssid(const char *ifName)
{
    int i;
    WifiConnectedAPData *connectedInfo;
    XWifiMacAddress apAddr;

    
    WIFIH_ENTER();
    memset(apAddr,0,sizeof(XWifiMacAddress));
    
    for(i=0; i < 30; i++)
    {
        if(wifi_brcm_ioctl_get(wextData.sockFd,ifName,WLC_GET_BSSID,apAddr,sizeof(XWifiMacAddress)) == 0) 
        {
            break;
        }
        sleep_for(100);
    }
    if(i == 30)
    {
        WIFIH_INFO(("ioctl WLC_GET_BSSID failed \n"));
    }
    else
    {
        connectedInfo = getWifiConnectedAPInfo(ifName);
	    memcpy(connectedInfo->apInfo.BSSID,apAddr,sizeof(XWifiMacAddress));

        WIFIH_INFO(("Connected to the A.P with BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",
                    connectedInfo->apInfo.BSSID[0], connectedInfo->apInfo.BSSID[1], connectedInfo->apInfo.BSSID[2],
                    connectedInfo->apInfo.BSSID[3], connectedInfo->apInfo.BSSID[4], connectedInfo->apInfo.BSSID[5]));
    }
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function returns the set of diagnostic information supported by the wireless network interface
*   @prerequisite - the wifi interface is not powered off
*   @param[in] ifName - name of the wifi interface
*   @param[out] diagnosticTypes - Pointer to a bitfield where one or more XWIFI_DIAGNOSTIC_TYPE_* named
*                                 bits are set to indicate the diagnostic information supported by the 
*                                 wireless network interface.
*/
static int32_t wifi_wext_get_diagnostic_caps(const XWifiIfName ifName, uint32_t * const diagnosticTypes)
{
    int res;

	WIFIH_ENTER();

    /* Updated all the supported diagnostics types here, but at present supported only RSSI */
	*diagnosticTypes = XWIFI_DIAGNOSTIC_TYPE_RSSI;

	res = 0;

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
static int32_t wifi_wext_get_diagnostic(const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData)
{
    int32_t  res,
             value;
        
    WIFIH_ENTER();

    res = wifi_brcm_ioctl_get(wextData.sockFd, ifName, WLC_GET_RSSI, &value, sizeof(int));
    if (res < 0)
    {
        WIFIH_INFO(("wifi_brcm_ioctl_get WLC_GET_RSSI = [%s]",strerror(errno)));
        res = -1;
    }
    else
    {
        value = wifi_swap32(value);

        diagnosticData->u.rxSignalLevel = wifi_get_normalized_signal_strength((int16_t)value);
        WIFIH_INFO(("Driver SignalStrength[%d dBm] => MonotonicValue[%d]",value,diagnosticData->u.rxSignalLevel)); 
    }

    WIFIH_EXIT((res));
    return res;
}

#ifdef WIFI_WIRELESS_EXT
static int wifi_wext_wireless_event_handler(int fd)
{
    unsigned char buffer[4096];
    struct sockaddr_nl srcAddr;
    int res;
    uint32_t srcLen;
    int i;

    struct nlmsghdr *nlmsg;
    WIFIH_ENTER();
    
    WIFIH_INFO(("Data avialable in the wireless event fd [%d]",fd));

    do
    {
        memset(buffer,0,sizeof(buffer));
        memset(&srcAddr,0,sizeof(srcAddr));

        srcLen = sizeof(srcAddr);
        res = recvfrom(fd, buffer, sizeof(buffer),0, (struct sockaddr *)&srcAddr, &srcLen);

        WIFIH_INFO(("recvfrom returned [%d]",res));

        if(res <= 0)
            break;
        
        WIFIH_INFO(("received data is : "));
        for(i = 0; i < res; i++)
            printf("%x : ", buffer[i]);
        printf("\n");
        
        nlmsg = (struct nlmsghdr *) buffer;
    	while (NLMSG_OK(nlmsg, res)) 
        {
            wifi_wext_parse_rtm_msg(nlmsg,nlmsg->nlmsg_type);
    		nlmsg = NLMSG_NEXT(nlmsg, res);
    	}
    }while(0);
    WIFIH_EXIT_VOID();

    return 0;
}



static void wifi_wext_parse_rtm_msg(void *data, int link)
{
    struct nlmsghdr *nlmsg;
    struct ifinfomsg *ifi;
    struct rtattr *rtatt;
    int rtaLength;
    void *buffer;
    int length;


    WIFIH_ENTER();
    
    nlmsg = (struct nlmsghdr *)data;

    WIFIH_INFO(("nlmsg type is 0x%x",nlmsg->nlmsg_type));
    
    ifi = NLMSG_DATA(nlmsg);

    if((NLMSG_PAYLOAD(nlmsg,0)) < sizeof(struct ifinfomsg))
        return;

    buffer = NLMSG_DATA(nlmsg) + NLMSG_ALIGN(sizeof(struct ifinfomsg));
    length = NLMSG_PAYLOAD(nlmsg, sizeof(struct ifinfomsg));


    rtatt = (struct rtattr *)buffer;
    rtaLength = RTA_ALIGN(sizeof(struct rtattr));

    while (RTA_OK(rtatt, length)) 
    {
        WIFIH_INFO(("rtatt type is 0x%x",rtatt->rta_type));
        if(rtatt->rta_type == IFLA_WIRELESS) 
        {
            wifi_wext_parse_wireless_event(ifi->ifi_index, ((uint8_t *)rtatt) + rtaLength, rtatt->rta_len - rtaLength);
        }
        else if(rtatt->rta_type == IFLA_IFNAME) 
        {
            wifi_wext_parse_if_event(ifi->ifi_index, ((char *)rtatt) + rtaLength, rtatt->rta_len - rtaLength,link);
        }

        rtatt = RTA_NEXT(rtatt, length);
    }
    
    
}

static void wifi_wext_parse_wireless_event(int ifIndex, uint8_t *eventBuf, int eventLength)
{

    WifiIfaceObject *ifaceObject;
    uint8_t *eventBufPtr;
    uint8_t *eventBufEnd;
    XWifiWirelessEvent wirelessEvent;
    
    WIFIH_ENTER();

    ifaceObject = getWifiInterfaceObjectFromIndex(ifIndex);
    if(!ifaceObject)
        return;

    eventBufPtr = eventBuf;
    eventBufEnd = eventBuf + eventLength;
    do
    {
        memcpy((char *)&wirelessEvent,eventBufPtr,IW_EV_LCP_LEN);

        if(wirelessEvent.len <= IW_EV_LCP_LEN)
        {           
            break;
        }

        
        if(wextData.wextVersion > 18 && hasPointData(wirelessEvent.cmd))
        {
            memcpy(&wirelessEvent.e.event.length,eventBufPtr + IW_EV_LCP_LEN, sizeof(__u16) * 2);
            wirelessEvent.e.event.pointer = (unsigned char *)eventBufPtr + IW_EV_POINT_LEN;
        }       
        else
        {
            memcpy(&wirelessEvent,eventBufPtr,sizeof(struct iw_event));       
        }

        /* switch for the cmd, and extract appropriate data and fill in the scanInfoObject variable */
        WIFIH_INFO(("Wireless event command is [0x%x]",wirelessEvent.cmd));
        switch(wirelessEvent.cmd)
        {
            case SIOCGIWAP:
            {
                int i;
                uint8_t *ptr;
                WIFIH_INFO(("SIOCGIWAP event received : AP MAC is "));

                ptr = wirelessEvent.e.u.ap_addr.sa_data;
                for(i = 0; i < sizeof(XWifiMacAddress); i++)
                    printf("%x :",ptr[i]);

                printf("\n");

                if(!memcmp(ptr,xwifi_bss_any,sizeof(XWifiMacAddress)))
                {                    
                    WIFIH_INFO(("DisAssociation event received"));

                    /* 
                        if the wifi connect state machine state is ASSOCIATED, then 
                        we need to fire the  event  XWIFI_EVENT_CONNECTION_DROPPED to client 
                    */
                    if(wifi_conn_sm_get_state(ifaceObject->ifName) == STATE_WEXT_ASSOCIATED)
                    {
                        wifih_add_event(XWIFI_EVENT_CONNECTION_DROPPED,ifaceObject->ifName);
                    }
                    
                  //  wifi_connect_add_event(ifaceObject->ifName, EVENT_WEXT_DISASSOCIATED);
                }
                else
                {
                    WIFIH_INFO(("Association event received"));
                   // wifi_connect_add_event(ifaceObject->ifName, EVENT_WEXT_ASSOCIATED);
                }
                break;
            }

            case SIOCGIWSCAN:
                WIFIH_INFO(("SIOCGIWSCAN event recieved"));
                break;

            case SIOCSIWMODE:
                WIFIH_INFO(("SIOCSIWMODE event recieved"));
                break;


            case IWEVCUSTOM:
            {
                char *buf;

                buf = eventBufPtr + IW_EV_POINT_LEN;
                WIFIH_INFO(("IWEVCUSTOM event recieved : custom msg = [%s]",buf));
                break;
            }
        }
        eventBufPtr += wirelessEvent.len;

        
    }while(eventBufPtr + IW_EV_LCP_LEN <= eventBufEnd);
        
        

    WIFIH_EXIT_VOID();
}

static void wifi_wext_parse_if_event(int ifIndex, char *buf, int length, int link)
{
    WIFIH_ENTER();

    WIFIH_EXIT_VOID();
}
#else




static int wifi_wext_wireless_event_handler(int fd)
{
    uint8_t cEventData[512];
    bcm_event_t *bcmEvent;
    wl_event_msg_t *eventMsg;
    uint32_t eventType;
    int res;
    uint32_t reasonCode;
    uint32_t statusCode;
    WifiIfaceObject *ifaceObject;

    WIFIH_ENTER();

    memset(cEventData,0,sizeof(cEventData));

    res = recv(fd, cEventData, sizeof(cEventData), 0);

    if(res <= 0)
        return -1;

    WIFIH_INFO(("Received broadcom event : recv returned [%d]",res));
    bcmEvent = (bcm_event_t *)cEventData;

    WIFIH_INFO(("eventtype = [%d]",(bcmEvent->event.event_type)));

    eventType = wifi_swap32_from_be(bcmEvent->event.event_type);

    eventMsg = (wl_event_msg_t *) (&bcmEvent->event);

    WIFIH_INFO(("ifname = [%s] ",eventMsg->ifname));

    ifaceObject = getWifiInterfaceObject(eventMsg->ifname);

    if(!ifaceObject)
    {
        WIFIH_INFO(("Interface object for the interface [%s] not found. The drivers have not provided by the proper ifname in the event. Usign the ifname [%s]",eventMsg->ifname,brcmIfName));

        /* it is a hack. dhd.ko is returning the interface name as "wl0" instead of actual interface (eth1). */
        ifaceObject = getWifiInterfaceObject(brcmIfName);

        if(!ifaceObject)
        {
            WIFIH_INFO(("%s not found in the list",brcmIfName));
            WIFIH_EXIT((-1));
            return -1;
        }
    }

    reasonCode = wifi_swap32_from_be(eventMsg->reason);
    statusCode = wifi_swap32_from_be(eventMsg->status);
    WIFIH_INFO(("Reason code = [%d] : statusCode = [%d] : Event type = [%d]",reasonCode,statusCode,eventType));
    switch(eventType)
    {
        case WLC_E_SCAN_COMPLETE:
            WIFIH_INFO(("Event : WLC_E_SCAN_COMPLETE"));
            break;

        case WLC_E_JOIN:   
            WIFIH_INFO(("Event : WLC_E_JOIN"));
            if(!reasonCode)
            {
                /* 
                                associated with the Access point.. Generate the connect state machine event EVENT_WEXT_ASSOCIATED 
                                if supplicant port is authorized 
                            */
                ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus |= WIFI_WEXT_BCM_ASSOCIATED;
                WIFIH_INFO(("Associated. Checking if port is authorized"));
                if(ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus & WIFI_WEXT_BCM_PORT_AUTHORIZED)
                {
                    WIFIH_INFO(("Associated. Generating the state machine event EVENT_WEXT_ASSOCIATED"));
                    wifi_connect_add_event(ifaceObject->ifName,EVENT_WEXT_ASSOCIATED);
                }
            }
            break;

        case WLC_E_PSK_SUP:
            WIFIH_INFO(("Event : WLC_E_PSK_SUP"));
            if((reasonCode == 0) && (statusCode == 6 /* WLC_SUP_KEYED */))
            {
                /*  4 Way Handshake completed successfully.. Generate the connect state machine event EVENT_WEXT_DISASSOCIATED */
                WIFIH_INFO(("Supplicant authorized."));
                ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus |= WIFI_WEXT_BCM_PORT_AUTHORIZED;
                if(ifaceObject->u.ifaceSTA.suppSMInfo.suppPortStatus & WIFI_WEXT_BCM_ASSOCIATED)
                {
                    WIFIH_INFO(("Supplicant authorized.. Generating the state machine event EVENT_WEXT_ASSOCIATED"));
                    wifi_connect_add_event(ifaceObject->ifName,EVENT_WEXT_ASSOCIATED);
                }
            }
            break;
            
        case WLC_E_LINK:
            WIFIH_INFO(("Event : WLC_E_LINK"));
            if(reasonCode)
            {
                /* link is down. Generate the connect state machine event EVENT_WEXT_DISASSOCIATED */
                WIFIH_INFO(("Link is down. Generating the state machine event EVENT_WEXT_DISASSOCIATED"));
                wifi_connect_add_event(ifaceObject->ifName,EVENT_WEXT_DISASSOCIATED);
            }
            break;

      
    }
    return 0;
}


#endif
#ifdef __cplusplus
};
#endif


