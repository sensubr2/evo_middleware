/**
*   @file wifi_manager.h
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
*   property rights that may be incorporated with this material.
*
*
*/

#ifndef _WIFI_MANAGER_H
#define _WIFI_MANAGER_H


#include "wifi_ie.h"
#include "wifi_supp_pae_sm.h"
#include "wifi_wps.h"

/**
*   @brief Wifi Manager poll events.
*   Wifi Manager thread will be blocked on polling the fd, until the below events occur.
*   
*   WIFI_INTERNAL_EVENT_FIRST_INTERFACE_ADDED - first wifi interface is added to the wifi interface list
*   WIFI_INTERNAL_EVENT_SCAN_REQUESTED   - request for scan by the client by calling xwifi_scan_request. Wifi Manager thread should wake up and
*                                          scan for the A.Ps by calling the registered wifi config op function 'get_scan_results'
*   WIFI_INTERNAL_EVENT_CONNECT_REQUESTED - connect for the A.P is requested by the client. Wifi Manager thread should wake up (if sleeping)
*                                           and connect to the A.P by calling appropriate functions.
*   WIFI_INTERNAL_EVENT_WPS_REGISTRATION_INITIATED - wps registration initiated by the client. Presently WPS is not supported by Wifi Helper
*   WIFI_INTERNAL_EVENT_TERMINATE -  client has called xwifi_terminate. Wifi Manager thread should wake up (if sleeping) and terminate the thread
*   WIFI_INTERNAL_EVENT_WPS_SCAN_INTERNAL - request for scan by the WPS module for internal scanning of WPS enabled APs.
*   WIFI_INTERNAL_EVENT_ALWAYS_ACTIVE   - some WiFi Manager module wants the WiFi Manager thread to be always active
*/
#define WIFI_INTERNAL_EVENT_FIRST_INTERFACE_ADDED       0x0001
#define WIFI_INTERNAL_EVENT_SCAN_REQUESTED              0x0002
#define WIFI_INTERNAL_EVENT_CONNECT_REQUESTED           0x0004
#define WIFI_INTERNAL_EVENT_WPS_REGISTRATION_INITIATED  0x0008
#define WIFI_INTERNAL_EVENT_TERMINATE                   0x0010
#define WIFI_INTERNAL_EVENT_WPS_SCAN_INTERNAL           0x0020
#define WIFI_INTERNAL_EVENT_ALWAYS_ACTIVE               0x0040

 
/**
*   @brief enum to represent the Wifi interface state.
*   Please see document FOS-ICD-061-Wireless_Networking_Suppliment section 2.2.3 for more information
*/
enum wifi_interface_state
{
    WIFI_STATE_GETTING_CAPABILITIES = 0,/**< Wifi interface is in the process of getting the capabilities from the driver */
    WIFI_STATE_POWERED_OFF,     /**< Wifi interface is powered off */
    WIFI_STATE_CONFIGURED_MANAGED,  /**< Wifi interface is configured as managed, ie STA */
    WIFI_STATE_CONFIGURED_MASTER,   /**< Wifi interface is configured as master ie AP */
    WIFI_STATE_STA_IDLE,            /**< Wifi interface is idle */
    WIFI_STATE_STA_SCANNING,        /**< Wifi STA interface is scanning for access points */   
    WIFI_STATE_STA_WPS_ENROLLING,   /**< Wifi STA interface is enrolling with the Registrar by exchanging the WPS EAP messages */
    WIFI_STATE_STA_CONNECTING,      /**< Wifi STA interface is trying to connect with the AP */
    WIFI_STATE_STA_CONNECTED,       /**< Wifi STA interface is connected to an AP */
    WIFI_STATE_STA_CONNECTED_SCANNING, /**< Wifi STA interface is connected to an AP and is scanning for access points */
    WIFI_STATE_AP_CONFIGURED,       /**< Wifi AP Interface is configured */
    WIFI_STATE_AP_BROADCASTING,     /**< Wifi AP interface is broadcasting beacons */
    WIFI_STATE_AP_REGISTERING,       /**< Wifi AP is acting as a Registrar and registering a STA by exchanging the WPS EAP messages */
    WIFI_STATE_NO_DEV               /**< Wifi device is plugged out */
};


#define IFACE_MANUFACTURER_LENGTH   64
#define IFACE_INFO_LENGTH           32

struct wpa_keys;

#define WIFI_ENCRYPTION_WPS             0xFF

#define WIFI_WPS_STATUS_IN_PROGRESS     0
#define WIFI_WPS_STATUS_COMPLETED       1
#define WIFI_WPS_STATUS_FAILED          2
#define WIFI_WPS_STATUS_FAILED_NO_DEV   3
#define WIFI_WPS_STATUS_SCANNING        4


#define WIFI_MANAGER_DEFAULT_SLEEP_TIME     500 /* in milliseconds */
#define WIFI_MANAGER_MINIMUM_SLEEP_TIME     2   /* in milliseconds */

/**
*   @brief Structure to get the statistics of the connected AP 
*/
typedef struct
{
    uint8_t signalStrength;
}WifiConnectedStatistics;

/**
*   @brief Wifi Configuration function pointers.
*   This structure has function pointers which has to be implemented by the Wifi Configuration drivers (like wext, nl80211..) registered by the WiFi Helper.
*   Linux supports Wireless extensions(wext), nl80211/cfg80211 methods(starting from kernel 2.6.22) to configure the Wireless interface.
*   This library presently supports wireless extensions for configuring the wireless interface. Wext configuration is implemented in wifi_wext.c
*   wifi_wext.c implements the below function pointers and returns the WifiConfigOps structure pointer when its initialize function is called 
*   by the function wifi_helper_init. 
*   Wifi Manager module uses this returned WifiConfigOps pointer later to configure the wireless interface.
*   When the client calls, xwifi_get_capabilities, WifiConfigOps->get_interface_capabilities function pointer will be called to get the wifi interface 
*   capabilities. In the same way, when the client calls xwifi_request_scan, WifiConfigOps->start_scan function pointer will be called. 
*
*
*   When nl80211 configuration method is supported by Wifi Helper, initialize function of nl80211 module should fill this structure with the 
*   appropriate function pointers in the WifiConfigOps structure and return it.
*
*   These function should actually carry out the configuration. In the case of wext, necessary ioctls has to be sent. In the case of nl80211, 
*   necessary NL80211 commands has to be formed and the generic netlink message should be sent to the kernel.
*   Suppose if a vendor wants to support its own configuration method (like wext private ioctls), it can register with the Wifi Helper by adding 
*   an entry in 'registeredDrivers' structure array (present in wifi_handler.c) and the initialize function should return WifiConfigOps structure pointer
*   
*   @function pointers 
*       get_interface_capabilities  - corresponds to xwifi_get_capabilities
*       interface_configure         - corresponds to xwifi_interface_configure
*       start_scan                  - corresponds to xwifi_request_scan
*       get_scan_results            - this function pointer will be called by Wifi Manager thread to scan for the access points.
*                                     This function can be set to NULL by the configuration driver.
*                                     In case of wext, it is required, because SIOCGIWSCAN ioctl has to be done to get the scan data.
*                                     Where as in the case of nl80211, an event will be sent by cfg80211/nl80211 kernel module when scan data is available. 
*                                     Polling on the event fd is sufficient to get the scan results. 
*                                     This function has to return one of the following 
*                                           - WIFI_SCAN_COMPLETED  - when this is returned, Wifi Manager thread will add the event XWIFI_EVENT_SCAN_COMPLETED 
*                                                                    to the event queue to notify the client about this
*                                           - WIFI_SCAN_FAILED_TRY_LATER - when this is returned,Wifi Manager thread will call this function after 3 seconds.
*                                           - WIFI_SCAN_FAILED_NO_DEVICE
*                                           - WIFI_SCAN_FAILED
*
*       abort_scan                  - corresponds to xwifi_abort_scan_request
*       connect                     - corresponds to xwifi_connect
*       disconnect                  - corresponds to xwifi_disconnect
*       power_control               - corresponds to xwifi_power_control
*       install_wps_keys            - This function has to be implemented if the wireless configuration driver supports WPA/WPA2.
*                                     This function will be called by the Wifi supplicant state machine once the 4 Way handshake process is carried out
*                                     and the temporal keys are derived. This function should install these wpa keys. 
*       set_port_authorized         - This function is called by the Wifi supplicant state machine once the 4 Way handhsake is completed and
*                                     the PAE port is authorized to be used. This function should enable or disable the PAE port.
*                                     When bAuthorized variable is set to true, this means that the connection to the AP is successfully established
*                                     and the XWIFI_EVENT_CONNECTION_ESTABLISHED event can be fired to the client.
*                                     This function can be set to NULL by the configuration driver if WPA/WPA2 is not supported
*
*   @variable 
*       bSupplicantRequired        - Wifi Configuration driver should set this variable to true, if it requires the Wifi Supplicant state machine
*                                    to carry out the 4 Way Handshake. 
*                                    If this variable is set to false, then the Wifi Configuration driver should take care of carrying out 4 Way 
*                                    handshake with the Authenticator. This could be required if the Wifi Configuration driver wants to carry out the
*                                    handshake itself or if the Wifi kernel drivers take care of carrying out the handshake protocol.
*                                       
*/
typedef struct WifiConfigOps
{
    char    *configName;
    int32_t (*probe)(const XWifiIfName ifName);
    int32_t (*get_interface_capabilities)(const XWifiIfName ifName, XWifiCapabilities * const capabilites); /**< get the interface capabilities */
    int32_t (*interface_configure)(const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig); /**<configure the wifi interface.  */
    int32_t (*start_scan)(const XWifiIfName ifName, uint8_t  band);
    int32_t (*get_scan_results)(const XWifiIfName ifName);
    int32_t (*abort_scan)(const XWifiIfName ifName);    
    int32_t (*connect)(const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption);
    int32_t (*disconnect)(const XWifiIfName ifName); 
    int32_t (*power_control)(const XWifiIfName ifName,const uint32_t powerState); 
    /**
    *   brief This function should install the wpa keys
    *   @param[in] wpaKeys - wpa keys to be installed. See the struct wpa_keys for more info
    *   @param[in] ifName - wifi interface name 
    */
    int32_t (*install_wps_keys)(struct wpa_keys *wpaKeys,const char *ifName);

    /**
    *   @brief This function should set the state of PAE port.
    *   @param[in] ifName - name of the wifi interface
    *   @param[in] bAuthorized - if true, then PAE port is authorized, else PAE port is not authorized
    */
    int32_t (*set_port_authorized)(const char *ifName, bool bAuthorized);  

    bool bSupplicantRequired;
    int32_t (*initiate_wps_registration)(const XWifiIfName ifName,const XWifiRegisterEx *registerInfo);
    int32_t (*cancel_wps_registration)(const XWifiIfName ifName);
    int32_t (*get_wps_credentials)(const XWifiIfName ifName, XWifiCredentials * const credentials);
    int32_t (*generate_wps_pin)(const XWifiIfName ifName, XWifiDevicePwd * const devicePwd);
	int32_t (*carry_out_wps)(const char * ifName); 
    int32_t (*clear_keys)(const XWifiIfName ifName);
    int32_t (*get_diagnostics_caps)(const XWifiIfName ifName, uint32_t * const diagnosticTypes);
    int32_t (*get_diagnostic)(const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData);

}WifiConfigOps;



/**
*   @brief Wifi Scan info list
*/
typedef struct WifiScanInfoList
{
    int frequency;  /**< frequency of the A.P */  
    struct ielist *ielist; /**< IE list if any of the A.P */
    XWifiScanInfo scanInfo; /**< ScanInfo object containing the SSID, BSSID, encryption information of this A.P */
    struct WifiScanInfoList *next; /**< next WifiScanInfoList object */
}WifiScanInfoList;




#define WIF_MAX_HIDDEN_CONNECT_CHANCES 3
/**
*   @brief This structure holds the necessary A.P information which a wifi interface is connected to 
*/
typedef struct WifiConnectedAPData
{
    XWifiScanInfo *connectedAPInfo; /**< pointer to the XWifiScanInfo object */ 
    XWifiConnect  encryptionInfo;  /**< encryptionInfo to be used to connect to the A.P. This variable is a copy of XWifiConnect filled by the client when it calls, xwifi_connect */
    XWifiAP       apInfo;          /**< A.P information. This variable is a copy of XWifiAP filled by the client when it calls xwifi_connect */
    bool bAssociated;               /**< if this is set to true, it means that the wifi interface is associated with this A.P */
    void *priv;                     /**< any private data, like IE.. */
    int           isHidden;        /**< if the value is not zero, the A.P is hidden */
}WifiConnectedAPData;

/**
*   @brief Structure to represent a WiFi Station (STA) interface
*   For each Wifi interface object configured as STA in the interface list; following info is maintained
*    - list of the Scanned A.Ps by this interface
*    - number of scanned A.Ps
*    - presently connected A.P information (if it is connected)
*    - Supplicant state machine information object for this Access point. Please see wifi_supp_pae_sm.h file for more info on this 
*/
typedef struct WifiIfaceSTA
{   
    WifiScanInfoList *scanInfoHead;         /**< Head of the list of the A.P's scanned by this STA */
    WifiScanInfoList *scanInfoTail;         /**< Tail of the list of the A.P's scanned by this STA */
    uint32_t noOfScanInfoObjs;              /**< Number of the A.Ps in the list of the A.P's scanned by this STA */
    WifiConnectedAPData connectedAPData;    /**< A.P connection information containing the XWifiConnect and XWifiScanInfo */  
    WifiSuppSMInfo suppSMInfo;              /**< Supplicant state machine object for this STA */    
    WifiConnectSM connectSM;                /**< connect state machine object */   
    WifiScanInfoList *wpsScanInfo;          /**< This points to the WPS enabled AP in the list of the A.P's. NULL if no WPS enabled AP */
}WifiIfaceSTA;


/**
*   @brief Structure to represent a WiFi AP Interface
*   Presently not supported by Wifi Helper library
*/
typedef struct WifiIfaceAP
{    
    uint32_t noOfAssociatedDevices;      /**< Number of associated STA's with this A.P  */
    uint8_t  bACL;                       /**< supports Access Control List or not */
    /* Need to fill the struture when AP is implemented */
    
}WifiIfaceAP;


/**
*   @brief Structure to represnt a WiFi Interface object
*
*   For each wifi interface object in the wifi interface list following info is maintained
*    - name of the wifi interface
*    - interface index (by calling if_nametoindex().
*    - configured mode - STA or A.P
*    - capabilities of the wifi interface 
*    - regulatoryDomain - presently not used 
*    - WifiConfigOps strucutre. This structure will be used to configure the wireless interface
*    - present state of the Wifi interface. Please see the section 2.2.3 of FOS-ICD-061_Wireless_Networking_Supplicant document for more info on this
*    - STA information or A.P information 
*/
typedef struct WifiIfaceObject
{
    XWifiIfName ifName;         /**< name of the interface */
    uint32_t ifIndex;           /**< interface index */
    XWifiMacAddress ifAddr;     /**< interface MAC address */
    uint8_t configuredMode;     /**< mode in which the interface is configured */
    XWifiCapabilities wifiCapabilities; /**< wifi capabilities */
    XWifiRegulatoryDomain  regulatoryDomain; /* regulatory domain of this interface */
    WifiConfigOps *configOps;            /**< Configuration operation object (nl80211/wext/..) for this interface */
    int state;                           /**< State of the Wifi interface. One of WIFI_STATE_* constant */
    union
    {
        WifiIfaceSTA    ifaceSTA;   /**< STA information */
        WifiIfaceAP     ifaceAP;        /**< A.P information */
    }u;

    WifiWPSSMInfo  wpsSMInfo;               /**< WPS state machine object for this interface */
    
    /**
        @brief PAE l2 socket file descriptor for this interface. This socket will be used for Supplicant Handshake protocol/WPS 
    */
    int paeL2SockFd;

    /**
    *   @brief Timer base index for this interface
    */
    int timerBaseIndex;

    /* interface information */
    char ifaceManufacturer[IFACE_MANUFACTURER_LENGTH];
    char ifaceModelName[IFACE_INFO_LENGTH];
    char ifaceModelNumber[IFACE_INFO_LENGTH];
    char ifaceSerialNumber[IFACE_INFO_LENGTH];
    char ifaceDeviceName[IFACE_INFO_LENGTH];
    
    struct WifiIfaceObject *next;    /**< next interface object */
}WifiIfaceObject;


/**
*   @brief Wifi Manager initialise function
*/
extern int wifi_manager_init(int priority);

/**
*   @brief Wifi Manager terminate function
*/
extern void wifi_manager_terminate(void);

/**
*   @brief This function adds a new Wifi interface to the wifi interface list
*/
extern int wifi_interface_add(const XWifiIfName ifName);

/**
*   @brief This function sets the wifi manager event.
*   @param[in] event - wifi manager event to be set. Has to be one of WIFI_INTERNAL_EVENT_* constants
*/
extern int wifi_managet_set_internel_event(int event);


/**
*   @brief This function gets the wifi interface object for the wifi interface - ifName 
*          from the wifi interface list. The wifi interface list is maintaned in wifi_handler.c and 
*          this function is implemented in wifi_handler.c
*/
extern WifiIfaceObject *getWifiInterfaceObject(const XWifiIfName ifName);


extern WifiIfaceObject *getWifiInterfaceObjectFromIndex(int ifIndex);

/**
*   @brief This function sets the Wifi state for the wifi interface - ifName. ifaceState should be one of
*           WIFI_STATE_* constants
*/
extern int wifi_manager_set_iface_state(const XWifiIfName ifName, int ifaceState);


/**
*   @brief This function returns the Wifi state for the wifi interface - ifName. 
*   @param[in] ifName - name of the wifi interface
*   @return retuns the wifi interface state on success, -1 on failure
*/
extern int wifi_manager_get_iface_state(const XWifiIfName ifName);


/**
*   @brief This function returns true, if the wireless configuration driver for this interface has set the
*          bSupplicantRequired variable to true.
*          It returns false other wise.
*/
extern bool wifi_is_supplicant_required(const XWifiIfName ifName);

extern void wifi_manager_timer_handler(const char *ifName,int timerId);

extern int wifi_generate_uuid(WifiIfaceObject *ifaceObject);

extern int wifi_manager_dev_plugged_out(char *ifName);

extern void wifi_manager_set_sleep_time(long milliSeconds);

extern int wifi_manager_delete_scan_list(const XWifiIfName ifName);

/**
*   @brief This function sets the Wifi Manager Manager thread to be always active,
*          even if there is no need to be active.
*
*   @param[in] active - if active is true, then the Wifi Manager thread will not go to sleep, instead it will be always active.
*                       if active is false, then the Wifi Manager thread will go to sleep if there is no work to do
*/
extern void wifi_manager_be_always_active(bool active);

extern void wifi_manager_get_scan_iteration_count(uint32_t *ScanIterationCount);

#endif /* _WIFI_MANAGER_H */
