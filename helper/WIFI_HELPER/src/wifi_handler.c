/**
*   @file wifi_handler.c
*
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
*--------------------------------------------------------------------------------------------
*
*   This file is part of Wifi Manager module of WiFi Helper. This file provides functions to
*         - initialize one of the registered configuration driver (like wext, nl80211..). Presently wext configuration driver is registered.
*            To support new configuration drivers (like wext private ioctls, nl80211), an entry in the 'registeredDrivers' array should be added
*   store and retrieve the 
*        -  wifi interface list
*        -  wifi scan info list of the wifi interface objects
*        -  to retrieve the wifi supplicant state machine information object and wifi connect state machine object of the wifi interface object.
*           please see the structure WifiIfaceObject in the wifi_manager.h file
*      
*          
*/
#include <net/if.h>
#include "nds/xwifi.h"

#include "wifi_handler.h"
#include "wifi_manager.h"

#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <netpacket/packet.h>
#include <net/if.h>
#include <sys/ioctl.h>



#include "wifi_connect_sm.h"
#include "wifi_ie.h"
#include "wifi_supp_pae_sm.h"
#include "wifi_pae.h"
#include "wifi_event_manager.h"
#include "wifi_poll_handler.h"

extern pthread_mutex_t xWiFiEventMutex;
extern uint32_t xWiFiClientEventMask;


/**
*   @brief Event message to be put into the event fd, so that the client poll wakes up if polling 
*          on the event fd. This message is just to signal the client that an event is available and it can
*          call xwifi_get_event to retrieve the event
*/
char gsEventMsg[] = "WIFI_H_EVENT";


/**
*   @brief Event Queue write fd
*/
static int *iEventWriteFd = 0;

/**
*   @brief Wifi config ops
*/
WifiConfigOps *wifiOps = NULL;

extern WifiEventQueue wifiEventQueue[WIFI_EVENT_QUEUE_DEPTH];
extern int iEventQReadIndex;
extern int iEventQWriteIndex;
extern int iNoOfEventsQd;


/**
*   @brief Wifi Interface list head
*/
WifiIfaceObject *interfaceListHead = NULL;

/**
*   @brief Wifi Interface list tail
*/
static WifiIfaceObject *interfaceListTail = NULL;

static void deleteWifiScanInfoList(WifiScanInfoList *list);

static void deleteWifiInterfaceObjects(void);
static void addWifiInterfaceObjectToList(WifiIfaceObject *interfaceObject);

static WifiIfaceObject *allocWifiInterfaceObject(void);

static WifiScanInfoList *allocWifiScanInfoObject(void);
static WifiConfigOps *getWifiConfigOps(const XWifiIfName ifName);



/**
*   @brief This variable is used to store the timer base index for each interface.
*          The value of this variable is assigned to each WifiIfaceObject->timerBaseIndex added to the list
*          and this variable is incremented to 10
*/
static int timerBaseIndex = 0;


/**
*   @brief Wifi configuration drivers (wext, nl80211...)
*/
typedef struct WifiRegisteredDrivers
{
    WifiConfigOps *(*initialize)(int priority);/**< initialise function of the configuration driver */
    void (*terminate)(void);                   /**< terminate function of the configuration driver */
    WifiConfigOps *configOps;
}WifiRegisteredDrivers;


WifiRegisteredDrivers registeredDrivers[] = {
#ifdef WIFI_DONGLE_CELENO
                {
                    .initialize = wifi_wext_celeno_initialize,
                    .terminate  = wifi_wext_celeno_terminate,
                    .configOps  = NULL
                }
#endif /* WIFI_DONGLE_CELENO */
#if defined (WIFI_DONGLE_BROADCOM) && defined (WIFI_DONGLE_CELENO)
                ,
#endif /* WIFI_DONGLE_BROADCOM && WIFI_DONGLE_CELENO */
#ifdef WIFI_DONGLE_BROADCOM
                {
                    .initialize = wifi_wext_brcm_initialize,
                    .terminate  = wifi_wext_brcm_terminate,
                    .configOps  = NULL
                }   
#endif /* WIFI_DONGLE_BROADCOM */
                /* new configuration driver entry should be added here */ 
        };

const struct iw_freq iwFreqChMapTable[] = { 
                                            /* 2.4GHz Band channel Frequency list */
                                            {241200000, 0,   1, 0}, {241700000, 0,   2, 0}, {242200000, 0,   3, 0},
                                            {242700000, 0,   4, 0}, {243200000, 0,   5, 0}, {243700000, 0,   6, 0},
                                            {244200000, 0,   7, 0}, {244700000, 0,   8, 0}, {245200000, 0,   9, 0},
                                            {245700000, 0,  10, 0}, {246200000, 0,  11, 0}, {246700000, 0,  12, 0},
                                            {247200000, 0,  13, 0}, {248400000, 0,  14, 0}, 

                                            /* 5GHz Band channel Frequency list */
                                            {517000000, 0,  34, 0}, {518000000, 0,  36, 0}, {519000000, 0,  38, 0},
                                            {520000000, 0,  40, 0}, {521000000, 0,  42, 0}, {522000000, 0,  44, 0},
                                            {523000000, 0,  46, 0}, {524000000, 0,  48, 0}, {526000000, 0,  52, 0}, 
                                            {528000000, 0,  56, 0}, {530000000, 0,  60, 0}, {532000000, 0,  64, 0}, 
                                            {550000000, 0, 100, 0}, {552000000, 0, 104, 0}, {554000000, 0, 108, 0}, 
                                            {556000000, 0, 112, 0}, {558000000, 0, 116, 0}, {560000000, 0, 120, 0},
                                            {562000000, 0, 124, 0}, {564000000, 0, 128, 0}, {566000000, 0, 132, 0},
                                            {568000000, 0, 136, 0}, {570000000, 0, 140, 0}, {574500000, 0, 149, 0},
                                            {576500000, 0, 153, 0}, {578500000, 0, 157, 0}, {580500000, 0, 161, 0}, 
                                            {582500000, 0, 165, 0}, {583500000, 0, 167, 0}, {584500000, 0, 169, 0}, 
                                            {585500000, 0, 171, 0}, {586500000, 0, 173, 0}, {492000000, 0, 184, 0},
                                            {494000000, 0, 188, 0}, {496000000, 0, 192, 0}, {498000000, 0, 196, 0},
                                            {504000000, 0, 208, 0}, {506000000, 0, 212, 0}, {508000000, 0, 216, 0}
                                          };
#define TOTAL_IW_FREQ_CHANNEL_MAP_ENTRIES   (sizeof(iwFreqChMapTable)/sizeof(struct iw_freq))

/**
*   @brief This function initialises the wifi handler function.
*   @param[in] priority - thread priority to be used if this function creates any thread. This function does not create any thread.
*                         This priority is passed on to the initialise function of the registered configuration driver(s).
*   @param[in] eventWriteFd - Event Queue write fd pointer.
*   @param[in[ driverIndex - index in the registeredDrivers structure array. If the value is -1, then initialise function of the registered 
*                            configuration drivers is called one by one until the function returns success. 
*/
int wifi_helper_init(int priority,int *eventWriteFd,int driverIndex)
{
    int res = 0;
    int noOfDrivers;

    WIFIH_ENTER();

    do
    {

        /* initialize the poll handler module timeout to 2 milliseconds */
        wifi_poll_init(1);

        /* initialize Wifi connect state machine event handling */
        wifi_connect_init_event_handling();
        
        /* initialize the Wifi Helper WPS */
        wifi_wps_initialise();
        noOfDrivers = sizeof(registeredDrivers) / sizeof(registeredDrivers[0]);

        #if 0
        if(driverIndex < 0 || driverIndex >= noOfDrivers)
        {
            /* 
                driverIndex is -1, loop through the registered drivers list and cal initialise function. If initialise function returns 
                success, then break, else continue
            */
            for(driverIndex = 0; driverIndex < noOfDrivers; driverIndex++)
            {
                /* 
                    initialize function should return the WifiConfigOps structure if it is initialized successfully.
                    This WifiConfigOps structure will be used for all the wifi operations like scanning, connecting to the A.P etc .
                */
                wifiOps =   registeredDrivers[driverIndex].initialize(priority);

                if(wifiOps)
                {
                    /* registered driver is supported and configured. This (wifiOps) will be used later for all wifi operations */
                    break;
                }
            }
        }
        else
        {
            /* initialize the configuration driver specified */
            wifiOps = registeredDrivers[driverIndex].initialize(priority);
        }
        #endif

        for(driverIndex = 0; driverIndex < noOfDrivers; driverIndex++)
        {
            /* 
                initialize function should return the WifiConfigOps structure if it is initialized successfully.
                This WifiConfigOps structure will be used for all the wifi operations like scanning, connecting to the A.P etc .
            */
            wifiOps =   registeredDrivers[driverIndex].initialize(priority);

            if(wifiOps)
            {
                /* registered driver is supported and configured. This (wifiOps) will be used later for all wifi operations */
                registeredDrivers[driverIndex].configOps = wifiOps;                
            }
        }
        
        
        iEventWriteFd = eventWriteFd;   

        res = 0;
    
    }while(0);

    if(res != 0)
    {
        pthread_mutex_destroy(&xWiFiEventMutex);
        res = -1;
        errno = ENOMEM;
    }
    
    WIFIH_EXIT(res);
    return res;
}

/**
*   @brief This function calls the terminate function of the configured driver and cleans up the wifi interface list
*/
void wifi_helper_terminate(void)
{
    WIFIH_ENTER();
    int i;
    int noOfDrivers;

    noOfDrivers = sizeof(registeredDrivers) / sizeof(registeredDrivers[0]);
    
    for(i = 0; i < noOfDrivers; i++)
    {
        if(registeredDrivers[i].configOps)
            registeredDrivers[i].terminate();
    }
            
    deleteWifiInterfaceObjects();

    wifi_em_delete_clients();
    WIFIH_EXIT_VOID();  
}



/**
*   @brief This function adds an event for the wifi interface pointed by ifName parameter
*   @param[in] event - wifi event to be added to the Event Queue
*   @param[in] ifName - wifi interface name 
*/
int wifih_add_event(uint32_t event, const XWifiIfName ifName)
{
    WIFIH_ENTER();

    WIFIH_INFO(("xWiFiClientEventMask = [%x] : event = [%x]",xWiFiClientEventMask,event));
    if(!(xWiFiClientEventMask & event))
    {
        /*client is not registered for this event, so do not add into the event queue */
        return 0;
    }

    
    /*Critical section, lock the mutex */
    pthread_mutex_lock(&xWiFiEventMutex);

    /* check if there is a free slot in the event queue */
    if(wifiEventQueue[iEventQWriteIndex].isFree)
    {
        /* slot is free. store the event in the Event Queue */
        wifiEventQueue[iEventQWriteIndex].wifiEvent.event = event;
        strcpy(wifiEventQueue[iEventQWriteIndex].wifiEvent.ifName,ifName);      

        wifiEventQueue[iEventQWriteIndex].isFree = false;

        iEventQWriteIndex = (iEventQWriteIndex + 1) % WIFI_EVENT_QUEUE_DEPTH;
        iNoOfEventsQd++;

        /*Now signal the client, that there is event available by writing gsEventMsg into the write fd of the Event Queue */
        WIFIH_INFO(("iEventQWriteIndex = %d : NoOfEvents in Queue = %d\n",iEventQWriteIndex,iNoOfEventsQd));
        write(*iEventWriteFd,gsEventMsg,EVENT_MSG_LENGTH);
    }
    else
    {
        /* Event queue is full */
        WIFIH_INFO(("Event Queue is Full :iEventQWriteIndex = %d : NoOfEvents in Queue = %d\n",iEventQWriteIndex,iNoOfEventsQd));
    }
    pthread_mutex_unlock(&xWiFiEventMutex); /*unlock the mutex */

    WIFIH_EXIT(0);
    return 0;   
}



/**
*   @brief This function adds a wifi interface to the interface list.
*   @param[in] ifName - name of the wifi interface
*   @return returns 0 on success, -1 on failure
*/
int addWifiIntefaceToList(const XWifiIfName ifName)
{
    int res;
    WifiIfaceObject *interfaceObject = NULL;
    struct ifreq ifreq;

    WIFIH_ENTER();
    /* check if the interface is already present in the wifi interface list */
    interfaceObject = getWifiInterfaceObject(ifName);

    res = 0;
    if(interfaceObject != NULL)
    {
        WIFIH_INFO(("[%s] is already in the device list. Need to check if the device is unplugged and plugged again or not",ifName));
        
        /*
            found in the list, no need to add.
            check if ifIndex has been changed or not.

            If changed, then this could be a USB device which 
            might have plugged out and then plugged in.
        */

        if(if_nametoindex(ifName) == interfaceObject->ifIndex)
        {
            WIFIH_EXIT((res));
            return res;
        }       
        else
        {           
            /* delete this interface object and creat a new one */
            WIFIH_INFO(("Deleting the interfaceObject from device list"));
            deleteWifiInterfaceObject(interfaceObject->ifName);
            interfaceObject = NULL;
        }
    }

    /* Before allocating the WifiIfaceObject, probe for the registered config drivers and see which driver binds it*/
    wifiOps = getWifiConfigOps(ifName);
    if(!wifiOps)
    {
        WIFIH_INFO(("Wifi Interface [%s] is not supported by the WiFi Helper",ifName));
        WIFIH_EXIT((res));
        return -1;
    }
    
    /* allocate WifiIfaceObject */
    interfaceObject = allocWifiInterfaceObject();
    strcpy(interfaceObject->ifName,ifName);
    interfaceObject->ifIndex = if_nametoindex(ifName);

    /* add the ifaceObject to the interface list */
    addWifiInterfaceObjectToList(interfaceObject);

    /* set the WifiConfigOps for this interface */
    interfaceObject->configOps = wifiOps;

    /* set the timer base index for this interface */
    interfaceObject->timerBaseIndex = timerBaseIndex;

    /* increment the timerBaseIndex to 10 (for the next Wifi interface)*/
    timerBaseIndex += 10;

    /* get the interface MAC address */
    memset(&ifreq,0,sizeof(ifreq));
    memcpy(ifreq.ifr_name,ifName, sizeof(XWifiMacAddress));
    res = wifi_pae_packet_init(interfaceObject->ifIndex,WIFI_PAE_PORT);
    if(ioctl(res,SIOCGIFHWADDR,&ifreq) < 0)
    {       
        WIFIH_INFO(("failed to get the interface address.."));        

        /*failed to get the interface address */
        close(res);
        res = -1;
    }
    else
    {
        memcpy(interfaceObject->ifAddr,ifreq.ifr_hwaddr.sa_data,sizeof(XWifiMacAddress));
        close(res);
        res = 0;

        WIFIH_INFO(("interface [%s] MAC Address is : %02X:%02X:%02X:%02X:%02X:%02X",ifName,
                    interfaceObject->ifAddr[0],interfaceObject->ifAddr[1],
                    interfaceObject->ifAddr[2],interfaceObject->ifAddr[3],
                    interfaceObject->ifAddr[4],interfaceObject->ifAddr[5]));
        
        /* check if we have received a valid MAC address or not */
        if(!memcmp(interfaceObject->ifAddr,xwifi_bss_any,sizeof(XWifiMacAddress)))
        {
            WIFIH_INFO(("MAC address received is zero... May be the interface is down.. Deleting the object from the interface list"));
            deleteWifiInterfaceObject(interfaceObject->ifName);
            interfaceObject = NULL;
            res = -1;
        }
    }
    
    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function allocates WifiIfaceObject and returns the pointer
*
*   @return returns WifiIfaceObject pointer if success, else returns NULL (if malloc fails)
*/
WifiIfaceObject *allocWifiInterfaceObject(void)
{
    WifiIfaceObject *interfaceData = malloc(sizeof(WifiIfaceObject));

    if(interfaceData)
    {
        memset(interfaceData,0,sizeof(WifiIfaceObject));
    }

    return interfaceData;
}

/**
*   @brief This function adds the WifiIfaceObject pointed by the input parameter 'interfaceObject' to the wifi interface list
*   @param[in] interfaceObject - interface object to be added to the wifi interface list. The interface object is added to the 
*                                end of the list
*/
static void addWifiInterfaceObjectToList(WifiIfaceObject *interfaceObject)
{
    #ifdef WIFI_HELPER_DEBUG
    WifiIfaceObject *ifaceObject = NULL;
    #endif
    
    if(interfaceListHead == NULL)
    {
        interfaceListHead = interfaceObject;
        interfaceListTail = interfaceObject;        
    }
    else
    {
        interfaceListTail->next = interfaceObject;
        interfaceListTail = interfaceObject;    
    }

    #ifdef WIFI_HELPER_DEBUG
    ifaceObject = interfaceListHead;
    WIFIH_INFO(("Interfaces presently in the list are "));
    WIFIH_INFO(("------------------------------------------"));
    while(ifaceObject)
    {
        WIFIH_INFO(("Interface name = [%s] : index = [%d]",ifaceObject->ifName,ifaceObject->ifIndex));
        ifaceObject = ifaceObject->next;
    }
    WIFIH_INFO(("------------------------------------------"));
    #endif
}

/**
*   @brief This function returns the WifiIfaceObject for the interface name if it is present in the wifi interface list
*   @param[i] ifName - name of the wifi interface
*   @return returns WifiIfaceObject for the ifName if present in the list, else returns NULL
*/  
WifiIfaceObject *getWifiInterfaceObject(const XWifiIfName ifName)
{
    WifiIfaceObject *interfaceObject = interfaceListHead;

    while(interfaceObject != NULL)
    {
        if(!strcmp(interfaceObject->ifName,ifName))
        {
            /*match found, */
            break;
        }

        interfaceObject = interfaceObject->next;
    }

    return interfaceObject; 
}

/**
*   @brief This function returns the WifiIfaceObject for the interface index
*   @param[in] ifIndex - interface index of the wifi interface
*   @return - returns WifiIfaceObject for the ifName if present in the list, else returns NULL
*/
WifiIfaceObject *getWifiInterfaceObjectFromIndex(int ifIndex)
{
    WifiIfaceObject *interfaceObject = interfaceListHead;

    while(interfaceObject != NULL)
    {
        if(interfaceObject->ifIndex == ifIndex)
        {
            /*match found, */
            break;
        }

        interfaceObject = interfaceObject->next;
    }

    return interfaceObject; 
}


/**
*   @brief This function returns the WifiSuppSMInfo (Wifi supplicant state machine information object) of the 
*          wifi interface 'ifName'
*
*   @param[in] ifName - name of the wifi interface
*   @return returns WifiSuppSMInfo pointer of the ifName, if ifName is present in the interface list; else returns NULL
*/  
void *getWifiSuppSMInfo(const char *ifName)
{
    WifiIfaceObject *interfaceObject = interfaceListHead;


    /* loop through the wifi interface list to check if ifName is present in the list or not */
    while(interfaceObject != NULL)
    {
        if(!strcmp(interfaceObject->ifName,ifName))
        {
            /*ifName present in the list */
            break;
        }

        interfaceObject = interfaceObject->next;
    }

    if(interfaceObject)        
        return (void *)&interfaceObject->u.ifaceSTA.suppSMInfo;    

    /* ifName not present in the wifi interface list */
    return NULL;
}

/**
*   @brief This function returns the WifiConnectSM pointer of the interface 'ifName', if 'ifName' is present in the wifi interface list
*          else it returns NULL
*/
void *getWifiConnectSM(const XWifiIfName ifName)
{
    WIFIH_ENTER();

    WIFIH_INFO(("ifName = [%s]",ifName));
    WifiIfaceObject *interfaceObject = getWifiInterfaceObject(ifName);

    if(!interfaceObject)
    {
        WIFIH_INFO(("interfaceObject for %s is NULL",ifName));
        return NULL;
    }

    WIFIH_EXIT_VOID();
    return &interfaceObject->u.ifaceSTA.connectSM;
}

/**
*   @brief This function returns the number of Access points present in the ScanInfoList for the wifi interface - ifName
*/
uint32_t getWifiNoOfScanInfoObjs(const XWifiIfName ifName)
{
    /* check if ifName is present in the wifi interface list or not */
    WifiIfaceObject *interfaceObject = getWifiInterfaceObject(ifName);
    
    if(interfaceObject == NULL)
    {
        /* ifName not present in the wifi interface list */
        return 0;       
    }

    /* return numnbe rof scaninfo objects */
    return interfaceObject->u.ifaceSTA.noOfScanInfoObjs;
}

/**
*   @brief This function deletes the wifi interface object from the interface list
*/
void deleteWifiInterfaceObject(const XWifiIfName ifName)
{    
    WifiIfaceObject *interfaceObject = interfaceListHead;
    WifiIfaceObject *prevObj;

    WIFIH_INFO(("Deleting the interface [%s] from the list",ifName));
    prevObj = interfaceObject;
    while(interfaceObject != NULL)
    {
        WIFIH_INFO(("interface  in the list entry is [%s]",interfaceObject->ifName));
        if(!strcmp(interfaceObject->ifName,(char *)ifName))
        {
            WIFIH_INFO(("interface [%s] found in the list",ifName));
            /*match found, */
            break;
        }
        
        prevObj = interfaceObject;
        interfaceObject = interfaceObject->next;
    }
    
    if(interfaceObject)
    {
        /* check if the ifaceobject to be deleted is the first in the list */
        if(interfaceObject == interfaceListHead)
        {
            /* it is the first object in the list */
            if(interfaceObject->next == NULL)
            {
                /* there is only one object in the list */
                interfaceListHead = NULL;
                interfaceListTail = NULL;
            }
            else
            {
                /* move the Head to the 2nd object in the list */
                interfaceListHead = interfaceListHead->next;
            }
        }       
        else
        {
            /* ifaceobject is either in the middle or the last one */
            prevObj->next = interfaceObject->next;
            if(prevObj->next == NULL)
            {
                /* ifaceobject is the last in the list. Modify the Tail pointer to point to the previous one */
                interfaceListTail = prevObj;
            }
        }

        if(interfaceObject->configuredMode == XWIFI_OPERATING_MODE_MANAGED)
        {
            deleteWifiScanInfoList(interfaceObject->u.ifaceSTA.scanInfoHead);
        }


        if(interfaceObject->paeL2SockFd != -1)
        {
            /* remove the l2 pae socket from poll */
            wifi_remove_fd_from_poll(interfaceObject->paeL2SockFd);

            #ifdef WIFI_SUPP_SM_SUPPORT
            /* close the l2 pae socket */
            wifi_pae_packet_close(interfaceObject->paeL2SockFd);
            #endif
        }
        free(interfaceObject);
    }

    WIFIH_EXIT_VOID();
     
}

/**
*   @brief This function deletes the wifi interface list
*/
void deleteWifiInterfaceObjects(void)
{
    WifiIfaceObject *interfaceObject = interfaceListHead;

    while(interfaceListHead != NULL)
    {
        interfaceObject = interfaceListHead;
        interfaceListHead = interfaceListHead->next;

        if(interfaceObject->configuredMode == XWIFI_OPERATING_MODE_MANAGED)    
            deleteWifiScanInfoList(interfaceObject->u.ifaceSTA.scanInfoHead);
        free(interfaceObject);      
    }   

    interfaceListTail = NULL;
}

/**
*   @brief This function deletes the scan info list for the wifi interface - 'ifName'.
*          This function should be called before starting the new scan, to clear off the previously scanned list
*/
void deleteWifiScanInfoListOf(const XWifiIfName ifName)
{
    WifiIfaceObject *interfaceObject = getWifiInterfaceObject(ifName);

    if(!interfaceObject)
    {
        return;
    }

    deleteWifiScanInfoList(interfaceObject->u.ifaceSTA.scanInfoHead);
    interfaceObject->u.ifaceSTA.scanInfoHead = interfaceObject->u.ifaceSTA.scanInfoTail = NULL;
    interfaceObject->u.ifaceSTA.noOfScanInfoObjs = 0;  
}

/**
*   @brief This function deletes the scan info list for the wifi interface - 'ifName' except the presently connected scaninfo object
*/
void deleteWifiScanInfoListExceptConnected(const XWifiIfName ifName)
{
    WifiIfaceObject *ifaceObject = getWifiInterfaceObject(ifName);
    WifiConnectedAPData *connectedAPData;
    WifiScanInfoList *scanInfoObject;
    WifiScanInfoList *scanInfoObj;

    if(!ifaceObject)
    {
        return;
    }

    WIFIH_ENTER();
    
    connectedAPData = &ifaceObject->u.ifaceSTA.connectedAPData;
    scanInfoObject = ifaceObject->u.ifaceSTA.scanInfoHead;

    
    while(scanInfoObject)
    {
        scanInfoObj = scanInfoObject;
        scanInfoObject = scanInfoObject->next;
        
        if(&scanInfoObj->scanInfo != connectedAPData->connectedAPInfo)
        {
            /* delete this scanInfo object */
             /*free ielist */
            wifi_ie_delete_list(scanInfoObj->ielist);
            WIFI_FREE(scanInfoObj);
        }   
        else
        {
            WIFIH_INFO(("Found Connected ScanInfo Object with SSID [%s]",scanInfoObj->scanInfo.AP.SSID));
            ifaceObject->u.ifaceSTA.scanInfoHead =  scanInfoObj;
            ifaceObject->u.ifaceSTA.scanInfoHead->next = NULL;
            ifaceObject->u.ifaceSTA.scanInfoTail = scanInfoObj;
            ifaceObject->u.ifaceSTA.noOfScanInfoObjs = 1;
        }
    }

    WIFIH_EXIT_VOID();    
}

/**
*   @brief This function allocates and  returns a WifiScanInfoList pointer 
*/
WifiScanInfoList *allocWifiScanInfoObject(void)
{
    WifiScanInfoList *scanInfo = malloc(sizeof(WifiScanInfoList));

    if(scanInfo)
    {
        memset(scanInfo,0,sizeof(WifiScanInfoList));
    }

    return scanInfo;
}

/**
*   @brief This function returns the ScanInfoObject for the wifi interfacfe - ifName with the BSSID if it is present in 
*          in the scan list. If it is not present, this function allocates a WifiScanInfoList object and returns it
*/
XWifiScanInfo *getWifiScanInfoObject(const XWifiIfName ifName,XWifiMacAddress BSSID)
{
    /* check if scan info object with BSSID is present in the wifi scan list of the interface - ifName */
    XWifiScanInfo *scanInfo = getWifiScanInfoFromMAC(ifName,BSSID);

    
    if(scanInfo == NULL)
    {
        /* scan info object  not present. Allocate the Scan Info object */
        WifiScanInfoList *scanInfoObj = allocWifiScanInfoObject();

        /* add the allocated WifiScanInfoList object to the ScanInfoList of the wifi interface */
        addWifiScanInfoToList(ifName, scanInfoObj);
        scanInfo = &scanInfoObj->scanInfo;
    }

    return scanInfo;
}

/**
*   @brief This function adds the scanInfoObject into the scan info list of the interface - ifName
*/
void addWifiScanInfoToList(const XWifiIfName ifName,WifiScanInfoList *scanInfoObject)
{
    /* check if the interface - ifName is present in the wifi interface list or not */
    WifiIfaceObject *interfaceObject = getWifiInterfaceObject(ifName);
    
    if(interfaceObject == NULL)
    {
        /* interface object is not present in the wifi interface list. Ideally this should not happen */
        WIFIH_INFO(("Interface object is NULL"));
        /*This should not happen */
        return;
        
    }

    /* increment the number of scan info objects scanned for this wifi interface */
    interfaceObject->u.ifaceSTA.noOfScanInfoObjs++;

    /* add the ScanInfo object to the list */
    WIFIH_INFO_EXTRA(("noOfScanInfoObjs = %d",interfaceObject->u.ifaceSTA.noOfScanInfoObjs));
    if(interfaceObject->u.ifaceSTA.scanInfoHead == NULL)
    {
        interfaceObject->u.ifaceSTA.scanInfoHead = scanInfoObject;
        interfaceObject->u.ifaceSTA.scanInfoTail = scanInfoObject;
        return;
    }
        
    interfaceObject->u.ifaceSTA.scanInfoTail->next = scanInfoObject;
    interfaceObject->u.ifaceSTA.scanInfoTail = scanInfoObject;             
}

/**
*   @brief This function returns the XWifiScanInfo object from the scan info list of the ifName. iIndex specifies the index in the  
*          scan info list. This function is called by xwifi_scan_retrieve_results function.
*/
XWifiScanInfo *getWifiScanInfoFromList(const XWifiIfName ifName, int iIndex)
{
    /* check if the interface - ifName is present in the wifi interface list or not */
    WifiIfaceObject *interfaceObject = getWifiInterfaceObject(ifName);


    if(interfaceObject == NULL)
    {
        /* interface is not present in the list */
        return NULL;
    }

    /* check if the scan data is available and index is proper one */
    if(interfaceObject->u.ifaceSTA.scanInfoHead == NULL || iIndex >= interfaceObject->u.ifaceSTA.noOfScanInfoObjs)
    {
        return NULL;
    }
    
    WifiScanInfoList *scanInfoObject =  interfaceObject->u.ifaceSTA.scanInfoHead;
    int i = 0;
    
    /* loop through the scaninfo list to go to the index */
    while(scanInfoObject != NULL)
    {
        if(i == iIndex)
        {
            break;
        }
        scanInfoObject = scanInfoObject->next;      
        i++;
    }


    if(scanInfoObject == NULL)
        return NULL;
    
    return &scanInfoObject->scanInfo;
}

/**
*   @brief This function returns the XWifiScanInfo object from the scan info list of the wifi interface - ifName, whose MAC address matches the
*           input parameter BSSIDAP.
*/
XWifiScanInfo *getWifiScanInfoFromMAC(const XWifiIfName ifName,const XWifiMacAddress  BSSIDAP)
{
    WifiIfaceObject *interfaceObject = getWifiInterfaceObject(ifName);

    if(interfaceObject == NULL)
    {
        return NULL;
    }

    
    if(interfaceObject->u.ifaceSTA.scanInfoHead == NULL)
    {
        return NULL;
    }

    WifiScanInfoList *scanInfoObject =  interfaceObject->u.ifaceSTA.scanInfoHead;

    while(scanInfoObject != NULL)
    {       
        if(!memcmp((void *)scanInfoObject->scanInfo.AP.BSSID,(void *)BSSIDAP,sizeof(XWifiMacAddress)))
        {
            /*match found, */
            break;
        }

        scanInfoObject = scanInfoObject->next;
    }

    if(scanInfoObject == NULL)
        return NULL;

    return &scanInfoObject->scanInfo;
}

/**
*   @brief This function stores the WifiConnectedAPData for the wifi interface - ifName.
*          This function should be called to store the connection information. This connection information 
*          can be retrived later by calling getWifiConnectedAPInfo. 
*/
void setWifiConnectedAPInfo(const XWifiIfName ifName,WifiConnectedAPData *connectedAP)
{
    WifiIfaceObject *interfaceObject;
    WifiIfaceSTA *ifaceSTA;

    interfaceObject = getWifiInterfaceObject(ifName);

    WIFIH_ENTER();
    if(interfaceObject)
    {
        ifaceSTA = &interfaceObject->u.ifaceSTA;
        if(connectedAP)
        {           
            ifaceSTA->connectedAPData.connectedAPInfo = connectedAP->connectedAPInfo;
            memcpy(&(ifaceSTA->connectedAPData.encryptionInfo),&(connectedAP->encryptionInfo),sizeof(XWifiConnect));
            memcpy(&(ifaceSTA->connectedAPData.apInfo),&(connectedAP->apInfo),sizeof(XWifiAP));
            ifaceSTA->connectedAPData.bAssociated = connectedAP->bAssociated;
            ifaceSTA->connectedAPData.priv = connectedAP->priv;      
            ifaceSTA->connectedAPData.isHidden = 0;
        }
        else
        {
            /* connectedAP is NULL, so memset the ifaceSTA->connectedAPData */
            memset(&(ifaceSTA->connectedAPData),0,sizeof(WifiConnectedAPData));  
        }
    }

    WIFIH_EXIT_VOID();
}

/**
*   @brief This function returns the WifiConnectedAPData object for the wifi interface - ifName which was stored 
*          by the function setWifiConnectedAPInfo. This function returns WifiConnectedAPData pointer. If setWifiConnectedAPInfo was not called 
*          earlier, then the data in the structure could be invalid.
*/
WifiConnectedAPData *getWifiConnectedAPInfo(const XWifiIfName ifName)
{
    WifiIfaceObject *interfaceObject;
    WIFIH_ENTER();

    /* Check if the ifName is present in the wifi interface list or not */
    interfaceObject = getWifiInterfaceObject(ifName);

    if(interfaceObject)
    {
        WIFIH_EXIT((int)&interfaceObject->u.ifaceSTA.connectedAPData);

        /* return the connectedAPInfo */
        return &interfaceObject->u.ifaceSTA.connectedAPData;
    }

    WIFIH_EXIT_VOID();

    /* ifName not present in the list, return NULL */
    return NULL;
}

/**
*   @brief This function deletes the WifiScanInfoList pointed to by input parameter list
*/
static void deleteWifiScanInfoList(WifiScanInfoList *list)
{
    WifiScanInfoList *scanInfoObject =  list;

    while(list != NULL)
    {
        scanInfoObject = list;
        list = list->next;

        /*free ielist */
        wifi_ie_delete_list(scanInfoObject->ielist);
        free(scanInfoObject);       
    }   
}

/**
*   @brief This function adds the interface - ifName to the wifi interface list by calling addWifiIntefaceToList
*/
int setWifiInterfaceName(const XWifiIfName ifName)
{
    return addWifiIntefaceToList(ifName);
}

/**
*   @brief This function extracts the WPA/WPA2 data from the input parameter - wpaBuf
*          and stores the WPA/WPA2 information - Group cipher, Pairwise ciphers and authentication suite 
*          in the out parameter encryption
*
*   @param[in] wpaBuf - information element containing the WPA/WPA2 information
*   @param[in] length - lenght of the wpaBuf
*   @param[in] oui - oui to be validated in the IE
*   @param[out] encryption - encryption information is stored in this variable by this function
*/
int extract_wpa_data(unsigned char *wpabuf,int length, unsigned char *oui,XWifiEncryption *encryption)
{
    int retval = 0;
    int offset;
    int noOfPairCiphers = 0;

    WIFIH_ENTER_E();
    
    /*skip version number, */
    offset = 2;

    
    if(offset + 4 >= length)
    {
        WIFIH_INFO_EXTRA(("short IE, returning"));
        /*there is a short IE, assume TKIP for both Group and Pairwise cipher */
        encryption->groupCiphers = encryption->pairwiseCiphers = XWIFI_CIPHER_SUITE_TKIP;
        return retval;
    }

    encryption->groupCiphers = 0;
    encryption->pairwiseCiphers = 0;

    
    WIFIH_INFO_EXTRA((" Group cipher :Initial value = [%d]",encryption->groupCiphers));
    WIFIH_INFO_EXTRA((" Pairwise cipher :Initial value = [%d]",encryption->pairwiseCiphers));
    /*extract group cipher */
    if(memcmp(&wpabuf[offset],oui,3) == 0)
    {
        WIFIH_INFO_EXTRA(("Extracting Group cipher :Present value = [%d]",encryption->groupCiphers));
        switch(wpabuf[offset + 3])
        {           
            case 0: /*No group cipher */
                WIFIH_INFO_EXTRA(("No Group cipher"));
                encryption->groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                break;
            case 2: /*TKIP */
                WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_TKIP"));
                encryption->groupCiphers |= XWIFI_CIPHER_SUITE_TKIP;
                break;

            case 4: /*CCMP */
                 WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_CCMP"));
                encryption->groupCiphers |= XWIFI_CIPHER_SUITE_CCMP;
                break;

            default:
                WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_UNSUPPORTED"));
                encryption->groupCiphers = XWIFI_CIPHER_SUITE_UNSUPPORTED;
                break;
        }
    }
    else
    {
        encryption->groupCiphers = XWIFI_CIPHER_SUITE_UNSUPPORTED;
    }
    
    offset += 4;
        
    if(offset + 2 >= length)
    {
        /*not enough data to get the pairwaise cipher, assume TKIP */
        encryption->pairwiseCiphers = XWIFI_CIPHER_SUITE_TKIP;
    }
    
    /*extract no of pairwaise ciphers */
    noOfPairCiphers = wpabuf[offset] | (wpabuf[offset + 1] << 8);
    
    offset += 2;

    if(offset + (4 * noOfPairCiphers) >= length)
    {
        WIFIH_INFO_EXTRA(("short IE, returning"));
        return retval;
    }


    WIFIH_INFO_EXTRA(("No Of Pair Ciphers = [%d]",noOfPairCiphers));
    while(noOfPairCiphers)
    {
        if((memcmp(&wpabuf[offset],oui,3) != 0))
        {
            wpabuf[offset + 3] = 0xff;              
        }

        WIFIH_INFO_EXTRA(("Extracting pairwise cipher :Present value = [%d]",encryption->pairwiseCiphers));
        switch(wpabuf[offset + 3])
        {
            case 0: /*No pairwaise cipher */
                WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_NONE"));
                encryption->pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                break;
            case 2: /*TKIP */
                WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_TKIP"));
                encryption->pairwiseCiphers |= XWIFI_CIPHER_SUITE_TKIP;
                break;

            case 4: /*CCMP */
                WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_CCMP"));
                encryption->pairwiseCiphers |= XWIFI_CIPHER_SUITE_CCMP;
                break;

            default:
                WIFIH_INFO_EXTRA(("XWIFI_CIPHER_SUITE_UNSUPPORTED"));
                encryption->pairwiseCiphers = XWIFI_CIPHER_SUITE_UNSUPPORTED;
                break;
        }

        offset += 4;
        noOfPairCiphers--;
    }

    
    if(offset + 2 >= length)
    {
        /*not enough data to get the authentication cipher, assume TKIP */
        encryption->authenticationSuite = XWIFI_AUTHENTICATION_SUITE_UNSUPPORTED;
        return retval;
    }

    /*get the authentication suites */
    noOfPairCiphers = wpabuf[offset] | (wpabuf[offset + 1] << 8);
    offset += 2;

    if(offset + (4 * noOfPairCiphers) >= length)
    {
        WIFIH_INFO_EXTRA(("short IE, returning"));
        return retval;
    }

    encryption->authenticationSuite = 0;
    while(noOfPairCiphers)
    {
        if((memcmp(&wpabuf[offset],oui,3) != 0))
        {
            wpabuf[offset + 3] = 0xff;              
        }
        
        switch(wpabuf[offset + 3])
        {
            case 0: /*None */
                encryption->authenticationSuite |= XWIFI_AUTHENTICATION_SUITE_NONE;
                break;
            case 1: /*802.1x, not supported by WiFi Helper */
                encryption->authenticationSuite |= XWIFI_AUTHENTICATION_SUITE_UNSUPPORTED;
                break;

            case 2: /*Preshared key */
                encryption->authenticationSuite |= XWIFI_AUTHENTICATION_SUITE_PSK;
                break;

            default:
                encryption->authenticationSuite |= XWIFI_AUTHENTICATION_SUITE_UNSUPPORTED;
                break;
        }

        offset += 4;
        noOfPairCiphers--;
    }

    WIFIH_INFO_EXTRA((" Group cipher :Final value = [%d]",encryption->groupCiphers));
    WIFIH_INFO_EXTRA((" Pairwise cipher :Final value = [%d]",encryption->pairwiseCiphers));

   
    WIFIH_EXIT_E(retval);
    
    return retval;

}



/**
*   @brief 
This function sleeps for milliseconds specified in the input parameter
*/
int sleep_for(long milliseconds)
{
    int retval;
    struct timespec req;
    struct timespec rem;

    req.tv_sec = milliseconds / 1000;
    req.tv_nsec = (long)((milliseconds % 1000) * 1000000); /*1 millisecond = 1000000 nanoseconds */

    do
    {
        memset(&rem,0,sizeof(struct timespec));
        
        retval = nanosleep(&req,&rem);

        if(retval == -1 && errno == EINTR) /*caught a signal */
        {
            req.tv_sec = rem.tv_sec;
            req.tv_nsec = rem.tv_nsec;
            continue;
        }

        break;
    }while(1);

    return retval;
}

/**
*   @brief This function returns the XWifiScanInfo object with maximum signal for the A.P's having 
*          same SSIDs. 
*   @param[in] ifName  - name of the wifi interface 
*   @param[in] ssid - SSID of the A.P(s)
*   @return returns the XWifiScanInfo object with max signal with.
*           returns NULL, if ifName is not in the wifi interface list or no A.P with 'ssid' is present in the 
*           scan info list of the wifi interface - ifName
*/
XWifiScanInfo *getWifiScanInfoWithMaxSignal(const XWifiIfName ifName,const XWifiSSID ssid)
{
    uint8_t maxSignalLevel = 0;
    XWifiScanInfo *scanInfoAPWithMaxSignal = NULL;  
    WifiIfaceObject *interfaceObject;
    WifiScanInfoList *scanInfoObject = NULL;

    interfaceObject = getWifiInterfaceObject(ifName);

    if(!interfaceObject)
        return NULL;

    scanInfoObject =  interfaceObject->u.ifaceSTA.scanInfoHead;

    /* loop throught the scan info list and find the ScanInfoObject with max signal and having 'ssid' */
    while(scanInfoObject != NULL)
    {
        /* Added condition to compare string length of SSID before comparing with SSID */
        if((strlen((char *)scanInfoObject->scanInfo.AP.SSID) == strlen((char *)ssid)) && \
             (!memcmp(scanInfoObject->scanInfo.AP.SSID,ssid,strlen((char *)ssid))))
        {
            /*matching SSID */
            if(scanInfoObject->scanInfo.APInfo.rxSignalLevel >= maxSignalLevel)
            {
                maxSignalLevel = scanInfoObject->scanInfo.APInfo.rxSignalLevel;
                scanInfoAPWithMaxSignal = &scanInfoObject->scanInfo;
                WIFIH_INFO(("GivenSSID[%s] ScanInfoSSID[%s]}",(char *)scanInfoObject->scanInfo.AP.SSID,(char *)ssid));
            }
        }
        scanInfoObject = scanInfoObject->next;  
    }


    return scanInfoAPWithMaxSignal;
}


/**
*   @brief This function returns the XWifiScanInfo object with matching ssid and the encryptionType
*   @param[in] ifName  - name of the wifi interface
*   @param[in] encryptionType - encryption type of the hidden A.P
*   @param[in] ssid - encryption type of the hidden A.P
*
*   @return returns the XWifiScanInfo object with matching encryptionType whose SSID is NULL
*/
XWifiScanInfo *getWifiScanInfoFromSSID(const XWifiIfName ifName,const uint8_t *ssid, uint8_t encryptionType,XWifiScanInfo *scanInfoIterator)
{
    WifiScanInfoList *scanInfoObject = NULL;
    WifiIfaceObject *interfaceObject;
    XWifiScanInfo *scanInfoFromSSID = NULL;
    int i;
    interfaceObject = getWifiInterfaceObject(ifName);

    WIFIH_ENTER();
    if(!interfaceObject)
        return NULL;

    if(scanInfoIterator == NULL)
    {
        /* start from the beginning */
        scanInfoObject =  interfaceObject->u.ifaceSTA.scanInfoHead;
    }
    else
    {
        /* continue searching for the ScanInfoObject in the list */
        scanInfoObject = (WifiScanInfoList *)container_of(scanInfoIterator,WifiScanInfoList,scanInfo);
        if(scanInfoObject != NULL)
            scanInfoObject = scanInfoObject->next;
    }

     /* loop throught the scan info list and find the ScanInfoObject with matching encryptionType and having 'ssid'  */
    while(scanInfoObject != NULL)
    {
        do
        {
            if(ssid == NULL)
            {
                /*if SSID is NULL, it means we are searching for hidden SSID */
                if(scanInfoObject->scanInfo.AP.SSID[0] != 0)
                {
                    /* SSID is not NULL */
                    break;
                }
            }
            else
            {
                if(strncmp((char *)scanInfoObject->scanInfo.AP.SSID,(char *)ssid,sizeof(XWifiSSID)))
                {
                    /* SSID is not matching */
                    break;
                }
            }

            /* if we have come here, it means the SSID is matching. Now compare the encryptionType */
            for(i = 0; i < XWIFI_MAX_NUM_ENCRYPTIONS; i++)
            {
                if(scanInfoObject->scanInfo.APInfo.encryptions[i].encryptionType == encryptionType)
                {
                    break;
                }
            }

            if(i < XWIFI_MAX_NUM_ENCRYPTIONS)
            {
                /* we found the ScanInfo object matching all the conditions */
                scanInfoFromSSID = &scanInfoObject->scanInfo;
            }
        }while(0);
        
        scanInfoObject = scanInfoObject->next;  
    }

    WIFIH_EXIT_VOID();
    return scanInfoFromSSID;
}

XWifiScanInfo *scanForWifiScanInfoObject(XWifiIfName ifName, const uint8_t *hiddenSSID)
{
    WifiIfaceObject *interfaceObject;
    XWifiScanInfo *scanInfo = NULL;
    WifiConnectedAPData *connInfo;
    XWifiMacAddress  BSSIDAP;
    interfaceObject = getWifiInterfaceObject(ifName);

    if(!interfaceObject)
        return NULL;

    WIFIH_ENTER();
    
	memset(BSSIDAP, 0, sizeof(XWifiMacAddress));
    
    /* Check if we have Scan List or not */
    if(!interfaceObject->u.ifaceSTA.scanInfoHead)
    {
        /* there is no scan information available. Return NULL */
        WIFIH_INFO(("No scan information available. returning NULL"));
        return NULL;
    }

    /* we have scan info information. Lets try to search for the scan info object */
    do
    {
        connInfo = &interfaceObject->u.ifaceSTA.connectedAPData;
        WIFIH_INFO(("Trying to get the ScanInfo Object from MAC for SSID [%s]",connInfo->apInfo.SSID));

        if(connInfo->connectedAPInfo)
        {
            if(!connInfo->isHidden)
            {
                scanInfo = connInfo->connectedAPInfo;
            }
            else
            {
                /* its a hidden A.P. Lets give more chances till the max hidden is reached */
                if(connInfo->isHidden < WIF_MAX_HIDDEN_CONNECT_CHANCES)
                {                    
                    scanInfo = connInfo->connectedAPInfo;
                    connInfo->isHidden++;
                    WIFIH_INFO(("Hidden A.P is being tried to connect : hidden chances count = [%d] : Return the same ScanInfoObject",connInfo->isHidden));
                }
            }
        }
        else
        {
            scanInfo = getWifiScanInfoFromMAC(ifName,connInfo->apInfo.BSSID);
        }
        
        if(scanInfo)
        {
            WIFIH_INFO(("ScanInfo Object [%p] found : SSID = [%s]",scanInfo,scanInfo->AP.SSID));
            break;
        }

        /* Check whether the client given BSSID or not */
		if(memcmp((void *)connInfo->apInfo.BSSID,(void *)BSSIDAP,sizeof(XWifiMacAddress)))
        {
            /* Trigger scan again to find the AP */
			WIFIH_INFO(("ScanInfo Object from MAC[%02X:%02X:%02X:%02X:%02X:%02X] not found. Trigger scan again to find the AP[%s]",
			            connInfo->apInfo.BSSID[0],connInfo->apInfo.BSSID[1],connInfo->apInfo.BSSID[2],
			            connInfo->apInfo.BSSID[3],connInfo->apInfo.BSSID[4],connInfo->apInfo.BSSID[5],
			            connInfo->apInfo.SSID));
            break;
        }
		else
		{
			WIFIH_INFO(("ScanInfo Object from MAC[%02X:%02X:%02X:%02X:%02X:%02X] not found. Trying to find with SSID[%s]",
			            connInfo->apInfo.BSSID[0],connInfo->apInfo.BSSID[1],connInfo->apInfo.BSSID[2],
			            connInfo->apInfo.BSSID[3],connInfo->apInfo.BSSID[4],connInfo->apInfo.BSSID[5],
			            connInfo->apInfo.SSID));
            scanInfo = getWifiScanInfoWithMaxSignal(ifName,connInfo->apInfo.SSID);
            if(scanInfo)
            {
                WIFIH_INFO(("ScanInfo Object [%p] found : SSID = [%s]",scanInfo,scanInfo->AP.SSID));
                break;
            }

            /* Look for hidden A.P */
			WIFIH_INFO(("ScanInfo Object from SSID not found. Trying to find hidden A.P"));
			scanInfo = getWifiScanInfoFromSSID(ifName, hiddenSSID, connInfo->encryptionInfo.encryptionType,connInfo->connectedAPInfo);
			if(scanInfo)
			{
				/* update the ScanInfo Iterator */
				WIFIH_INFO(("ScanInfo Object [%p] found",scanInfo));           
				connInfo->isHidden = 1;            
			}
			#ifdef WIFI_HELPER_DEBUG
			else
			{
				WIFIH_INFO(("ScanInfo Object not found even after looking for hidden A.Ps"));
			}
			#endif
		}      
        
    }while(0);

    connInfo->connectedAPInfo = scanInfo;
    
    WIFIH_EXIT_VOID();
    return scanInfo;
}


/**
*   @brief This function returns the WifiWPSSMInfo (Wifi WPS state machine information object) of the 
*          wifi interface 'ifName'
*
*   @param[in] ifName - name of the wifi interface
*   @return returns WifiWPSSMInfo pointer of the ifName, if ifName is present in the interface list; else returns NULL
*/  
void *getWifiWPSSMInfo(const char *ifName)
{
    WifiIfaceObject *interfaceObject = interfaceListHead;

    /* loop through the wifi interface list to check if ifName is present in the list or not */
    while(interfaceObject != NULL)
    {
        if(!strcmp(interfaceObject->ifName,ifName))
        {
            /*ifName present in the list */
            break;
        }

        interfaceObject = interfaceObject->next;
    }

    
    if(interfaceObject)        
        return (void *)&interfaceObject->wpsSMInfo;    
    
    /* ifName not present in the wifi interface list */
    return NULL;
}

/**
*   @brief This function creates fifos with the name specified in the input parameter 'fifoFileName' and stores the fd's in the
*          out parameter pipeFd
*   @return returns 0 on success, -1 on failure
*/
int wifih_create_fifo(int pipeFd[2],char *fifoFileName)
{
    int res = -1;
    int uniqueId = 0;    
    char fileName[WIFI_MAX_DEVPATH_LENGTH];

    
    WIFIH_ENTER();

    memset(fileName,0,sizeof(fileName));
    pipeFd[READ_FD] = -1;
    pipeFd[WRITE_FD] = - 1;

    /*Create fifo */
    sprintf(fileName,"%s",fifoFileName);
    
    while (((res = mkfifo(fileName, S_IRWXU)) < 0)
            && (errno == EEXIST) && (uniqueId < 5))  /* while it fails because of existing file */
    {
        uniqueId++;

        /*create new file name */
        sprintf(fileName, "%s%d", fifoFileName, uniqueId);       
    }

    /* if have an error other than EEXIST */
    E_CND(res); 

    pipeFd[READ_FD] = open(fileName, (unsigned)O_RDONLY | (unsigned)O_NONBLOCK);    
    if (pipeFd[READ_FD] == -1)
    {
        res = -1;
        E_CND(res);    
    }
    

    WIFIH_INFO(("Read fd of pipe = %d\n",pipeFd[READ_FD]));
    res = fcntl(pipeFd[READ_FD], F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
        E_CND(res);
    }

    pipeFd[WRITE_FD] = open(fileName, (unsigned)O_WRONLY | (unsigned)O_NONBLOCK);    
    if (pipeFd[WRITE_FD] == -1)
    {
        res = -1;
        E_CND(res);    
    }
    


    WIFIH_INFO(("Write fd of pipe = %d\n",pipeFd[WRITE_FD]));
    res = fcntl(pipeFd[WRITE_FD], F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
        E_CND(res);
    }

    /*unlink the file */
    res = unlink(fileName);
    if (res < 0)
    {
        E_CND(res);
    }
    

E_EXIT:

    if(res < 0)
    {
        if(pipeFd[WRITE_FD] < 0)
        {
            close(pipeFd[WRITE_FD]);
            pipeFd[WRITE_FD] = -1;          
        }
        
        if(pipeFd[READ_FD] < 0)
        {
            close(pipeFd[READ_FD]);
            pipeFd[READ_FD] = -1;           
        }

        WIFIH_INFO(("Failed to create the pipe : %d : %s\n",res,strerror(errno)));      
    }

    WIFIH_EXIT(res);
    return res; 
}


/**
*   @brief This function generates a random number of length bufferLength and stores it in the buffer 
*          This function first tries with /dev/urandom. If it fails, it uses the rand function to generate the random data
*
*   @return returns 0 on success, -1 on failure
*/
int wifi_get_dev_urandom(uint8_t *buffer,int bufferLength)
{
    int fd;
    int res;
    
    fd = open("/dev/urandom",O_RDONLY);
    res = -1;
    if(fd > 0)
    {
        res = read(fd,buffer,bufferLength);
        close(fd);
    }

    if(res != bufferLength)
    {
        /* if for some reason, /dev/random failed. Generate the random number by using rand function */
        for(res = 0; res < bufferLength; res++)
        {
            buffer[res] = (uint8_t) (rand() % 255);
        }

        res = 0;
    }


    return res;
}



int wifi_get_connection_check_timer_id(const XWifiIfName ifName)
{
    WifiIfaceObject *ifaceObject;
    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
        return -1;

    return ifaceObject->timerBaseIndex + WIFI_CONNECTION_CHECK_TIMER;
}

/**
*   @brief This function generates the UUID of the wifi interface. 
*          Before calling this function, the Mac address of the wifi interface should be stored
*          in the ifAddr of ifaceObject
*   @param[in/out] ifaceObject - wifi interface object. The generated uuid is stored in the XWifiCapabilities variable
*                                of the interfaceObject
*   @return 0 on success, -1 on failure
*/
int wifi_generate_uuid(WifiIfaceObject *ifaceObject)
{
    int i;
    int len;
    i = 0;
    len = 0;
    while(i < XWIFI_UUID_LENGTH)
    {
        len = (sizeof(XWifiMacAddress) < (XWIFI_UUID_LENGTH - i)) ? sizeof(XWifiMacAddress) : (XWIFI_UUID_LENGTH - i);
        memcpy(&ifaceObject->wifiCapabilities.UUID[i],ifaceObject->ifAddr,len);
        i += sizeof(XWifiMacAddress);
    }


    #ifdef WIFI_HELPER_DEBUG
        WIFIH_INFO(("Generated UUID is :"));
        for(i = 0; i < XWIFI_UUID_LENGTH; i++)
            printf("%x :",ifaceObject->wifiCapabilities.UUID[i]);

        printf("\n");
    #endif
    return 0;
}


/**
*   @brief This function returns the normalized signal strength level
*   @param[in] signalStrength - in dBm
*   @return - returns the normalized signal level ranging from 0 to 255
*   @description
*   signal strength     Normalized signal strength
*   ---------------------------------------------
*   0 to 165            0 (No signal)
*   166 to 176          1 - 50 (Very Low signal strength)
*   177 to 186          51 - 100 (Low signal strength)
*   187 to 188          101 - 150 (Good Signal strength)
*   189 to 198          151 - 200 (Very Good Signal strength)
*   199 to 255          201 - 250 (Excellent Signal strength)
*       
*/
uint8_t wifi_get_normalized_signal_strength(int16_t signalStrength)
{
    uint8_t uSignaStrength;
    uint8_t normalizedSignalStrength = 0;
    
    uSignaStrength = (uint8_t)signalStrength;

    if(uSignaStrength <= WIFI_RSSI_NO_SIGNAL)
    {
        normalizedSignalStrength = 0;
    }   
    else if(uSignaStrength <= WIFI_RSSI_VERY_LOW_SIGNAL)
    {
        normalizedSignalStrength = uSignaStrength - WIFI_RSSI_NO_SIGNAL;
        normalizedSignalStrength *= 4;
    }
    else if(uSignaStrength <= WIFI_RSSI_LOW_SIGNAL)
    {
        normalizedSignalStrength = uSignaStrength - WIFI_RSSI_VERY_LOW_SIGNAL;
        normalizedSignalStrength = 50 + (normalizedSignalStrength * 4);
    }
    else if(uSignaStrength <= WIFI_RSSI_GOOD_SIGNAL)
    {
        normalizedSignalStrength = uSignaStrength - WIFI_RSSI_LOW_SIGNAL;
        normalizedSignalStrength = 100 + (normalizedSignalStrength * 20);
        
    }
    else if(uSignaStrength <= WIFI_RSSI_VERY_GOOD_SIGNAL)
    {
        normalizedSignalStrength = uSignaStrength - WIFI_RSSI_GOOD_SIGNAL;
        normalizedSignalStrength = 150 + (normalizedSignalStrength * 4);
    }
    else
    {
        normalizedSignalStrength = uSignaStrength - WIFI_RSSI_VERY_GOOD_SIGNAL;

        if(normalizedSignalStrength > 54)
        {
            normalizedSignalStrength = 54;
        }

        normalizedSignalStrength += 200;
    }


    return normalizedSignalStrength;
}

/**
*   @brief This function loops through the registered config drivers and calls the probe function.
*           If probe of any driver registers return success, then futher probe will not be done
*/
static WifiConfigOps *getWifiConfigOps(const XWifiIfName ifName)
{
    int noOfDrivers;
    int i;
    uint32_t probeResult;
    WifiConfigOps *configOps = NULL;
    noOfDrivers = sizeof(registeredDrivers) / sizeof(registeredDrivers[0]);

    for(i = 0; i < noOfDrivers; i++)
    {
        if(registeredDrivers[i].configOps)
        {
            probeResult = registeredDrivers[i].configOps->probe(ifName);

            if(probeResult)
            {
                /* Config driver found */
                WIFIH_INFO(("Config Driver [%s] is binded to the wifi interface [%s]",registeredDrivers[i].configOps->configName, ifName));
                configOps =  registeredDrivers[i].configOps;
                break;
            }
        }
    }

    return configOps;
}

/**
 *   @brief This function is used to convert freq to channel number
 *   @param[in] iwRangeInfo - Pointer to a "struct iw_range" which contains iw range informations
 *   @param[in] iwfreq      - Pointer to a "struct iw_freq" which contains AP channel frequency informations
 *   @param[out] channelNumber - Pointer to "channelNumber" variable in which channel number will be stored by this function.
 *   @return returns 0 on success, -1 on failure
 */
int32_t wifi_convert_FreqToChannelNumber( 
                        const struct iw_range   *iwRangeInfo, 
                        const struct iw_freq    *iwfreq,
                        uint32_t                *channelNumber)
{
    int32_t	LoopCount,
            res = -1;
    
    WIFIH_ENTER_E();
    
    if((iwRangeInfo != NULL) && (iwfreq != NULL) && (channelNumber != NULL))
    {
        /* Check whether given value is frequency or channel number
         * iwfreq->m : 0-1000 = channel
         *           : > 1000 = frequency in Hz
         */
        if(iwfreq->m > 1000) 
        {
            /* Translating frequency to channel number */
            for(LoopCount = 0; LoopCount < iwRangeInfo->num_frequency; LoopCount++)
            {
                /* Checking existence of given freq in the iwrange capability list */
                if(iwRangeInfo->freq[LoopCount].m == iwfreq->m)
                {
                    /* Storing channel number here if the given frequency exists */
                    *channelNumber = iwRangeInfo->freq[LoopCount].i;
                    WIFIH_INFO_EXTRA(("Freq[%d] Ch[%d]",iwfreq->m,*channelNumber ));
                    res = 0;
                    break;
                }
            }

            if(res < 0)
            {
                for(LoopCount = 0; LoopCount < TOTAL_IW_FREQ_CHANNEL_MAP_ENTRIES; LoopCount++)
            	{
            		if(iwfreq->m == iwFreqChMapTable[LoopCount].m)
            		{
            			*channelNumber = iwFreqChMapTable[LoopCount].i;
            			WIFIH_INFO(("Freq[%d] -> Ch[%d]",iwfreq->m,*channelNumber));
            			break;
            		}
            	}
            	
            	if (LoopCount == TOTAL_IW_FREQ_CHANNEL_MAP_ENTRIES)
            	{
            	    WIFIH_INFO(("Unsupported Freq[%d], Forcing Ch Num as 36",iwfreq->m));
            	    /* This is kind of hack */
            	    (*channelNumber) = 36;
            	}
            	res = 0;
            }
        }
        else
        {
            /* Storing channel number here */
            *channelNumber = iwfreq->m;
            WIFIH_INFO(("Conversion Skipped Ch[%d]!!",*channelNumber));
            res = 0;
        }
    }

    WIFIH_EXIT_E(res);
    
    /* Returning error: invalid channel number*/
    return res;
}

/* end of file */


