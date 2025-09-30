/**
*   @file wifi_handler.h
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
*/

#ifndef _WIFI_HANDLER_H_
#define _WIFI_HANDLER_H_

#include <net/if.h>
#include "nds/xwifi.h"
#include <stdbool.h>
#include <stdio.h>
#include <net/if.h>
#include <string.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
//#include <wifi_eapol.h>
//#include "wifi_manager.h"
#include <wireless.h>
#include <errno.h>

#ifdef __cplusplus
extern "C"  
{
#endif


#ifdef WIFI_HELPER_DEBUG
#define WIFIH_PRINT(fmt) printf fmt 

#define WIFIH_INFO(fmt) \
    do { \
        printf("WIFI_HELPER: info: %s : %s(%d): ",__FILE__, __FUNCTION__, __LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)
#else
	#define WIFIH_PRINT(fmt)
    #define WIFIH_INFO(fmt)
#endif


#ifdef WIFI_HELPER_DEBUG_EXTRA
#define WIFIH_INFO_EXTRA(fmt) \
    do { \
        printf("WIFI_HELPER: info: %s : %s(%d): ",__FILE__, __FUNCTION__, __LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)
#else
    #define WIFIH_INFO_EXTRA(fmt)
#endif

#if defined(ENABLE_WIFI_HELPER_MINIMAL_DEBUG) || defined(WIFI_HELPER_DEBUG)
#define WIFIH_INFO_MIN(fmt) \
    do { \
        printf("WIFI_HELPER: info: %s : %s(%d): ",__FILE__, __FUNCTION__, __LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)
#else
#define WIFIH_INFO_MIN(fmt)
#endif /* ENABLE_WIFI_HELPER_MINIMAL_DEBUG */

#define WIFIH_ENTER(a)          do{errno = 0; WIFIH_INFO(("> enter"));}while(0)
#define WIFIH_EXIT(retVal)      WIFIH_INFO(("< exit. return value = %d", retVal))
#define WIFIH_EXIT_VOID()       WIFIH_INFO(("< exit"))

#define WIFIH_ENTER_E(a)        do{errno = 0; WIFIH_INFO_EXTRA(("> enter"));}while(0)
#define WIFIH_EXIT_E(retVal)    WIFIH_INFO_EXTRA(("< exit. return value = %d", retVal))
#define WIFIH_EXIT_VOID_E()     WIFIH_INFO_EXTRA(("< exit"))


//error handling goto macros
#define E_GO do {goto E_EXIT;} while(0)
#define E_MSG(msg) do {WIFIH_PRINT(("WIFI_HELPER: error: %s : %s(%d): " msg "\n", __FILE__,__FUNCTION__, __LINE__)); E_GO;} while(0)
#define E_CND(cond) do {if ((cond)) E_MSG(#cond);} while(0)
#define E_SET(cond, var, val) do {if ((cond)) {(var)=(val); E_MSG(#cond " setting " #var " to " #val);}} while(0)

#define E_MSG_BREAK(msg) WIFIH_PRINT(("WIFI_HELPER: error: %s : %s(%d): " msg " errno = %s\n",__FILE__, __FUNCTION__, __LINE__,strerror(errno)))
#define E_CND_BREAK(cond) if((cond)) { E_MSG_BREAK(#cond); break;}
#define E_CND_ERROR_BREAK(cond,error) if((cond)) {errno=(error); E_MSG_BREAK(#cond); break;}


#define EVENT_MSG_LENGTH                12
#define WIFI_EVENT_QUEUE_DEPTH          3

#define WIFI_MAX_DEVPATH_LENGTH         255

#define READ_FD     (0)
#define WRITE_FD    (1)



#define WIFI_SCAN_COMPLETED             0
#define WIFI_SCAN_FAILED_NO_DEVICE      1
#define WIFI_SCAN_FAILED_TRY_LATER      2
#define WIFI_SCAN_FAILED                4
#define WIFI_SCAN_IN_PROGRESS           5
#define WIFI_SCAN_NOT_STARTED           6
#define WIFI_SCAN_INTERNAL_IN_PROGRESS  7



#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)

/**
 * container_of - cast a member of a structure out to the containing structure
 * @ptr:    the pointer to the member.
 * @type:   the type of the container struct this is embedded in.
 * @member: the name of the member within the struct.
 *
 */
#define container_of(ptr, type, member) ({          \
    const typeof(((type *)0)->member) * __mptr = (ptr); \
    (type *)((char *)__mptr - offsetof(type, member)); })


#define WIFI_MALLOC(size) malloc(size)
#define WIFI_FREE(ptr) free(ptr)


/*global variables */

/**
*   @brief Wifi Event Queue
*/
typedef struct
{
    bool isFree;           /**< this slot is free or not */
    XWifiEvent wifiEvent; /**< wifi event */
}WifiEventQueue;


/**
*   @brief Enum to represent Event Manager client ids
*   @WIFI_EM_CLIENT_ID_CONNECT - Client id for the Connect state machine
*   @WIFI_EM_CLIENT_ID_SUPP_SM - Client id for the supplicant state machine
*   @WIFI_EM_CLIENT_ID_WPS_SM  - Client id for the WPS state machine
*/
    
enum wifi_event_client_ids
{
    WIFI_EM_CLIENT_ID_CONNECT,
    WIFI_EM_CLIENT_ID_SUPP_SM,
    WIFI_EM_CLIENT_ID_WPS_SM
};

/**
*   @brief Enum to represent the timer ids used by the Wifi Helper
*
*   SUPP_PAE_TIMER_AUTHWHILE - Supplicant PAE Authwhile timer id
*   SUPP_PAE_TIMER_HELDWHILE - Supplicant PAE HeldWhile timer id
*   SUPP_PAE_TIMER_HELDWHEN  - Supplicant PAE HeldWhen timer id
*   SUPP_PAE_TIMER_STARTWHEN - Supplicant PAE StartWhen timer id
*   SUPP_PAE_TIMER_EXTERNAL  - Supplicant PAE External timer id. This timer id is used by the wifi_wext.c and wifi_wext_sm.c
*/
enum wifi_timers
{
    WIFI_CONNECTION_CHECK_TIMER,
    WIFI_SUPP_PAE_TIMER_AUTHWHILE,
    WIFI_SUPP_PAE_TIMER_HELDWHILE,
    WIFI_SUPP_PAE_TIMER_HELDWHEN,
    WIFI_SUPP_PAE_TIMER_STARTWHEN,    
    WIFI_WPS_TIMER_WALKTHROUGH,
    WIFI_WPS_TIMER_RECEIVE,
    WIFI_WPS_TIMER_SCAN,
    WIFI_WPS_TIMER_IN_PROCESS
};


#define WIFI_WPS_TIMER_WALKTHROUGH_DURATION     120
#define WIFI_WPS_TIMER_SCAN_DURATION            5
#define WIFI_WPS_TIMER_IN_PROCESS_DURATION      80

#define WIFI_RSSI_NO_SIGNAL         165
#define WIFI_RSSI_VERY_LOW_SIGNAL   176
#define WIFI_RSSI_LOW_SIGNAL        186
#define WIFI_RSSI_GOOD_SIGNAL       188
#define WIFI_RSSI_VERY_GOOD_SIGNAL  198


extern int wifi_helper_init(int priority,int *eventWriteFd,int driverIndex);
extern void wifi_helper_terminate(void);
extern void *wifi_handler(void *args);



extern int setWifiInterfaceName(const XWifiIfName ifName);

struct WifiScanInfoList;
struct WifiConnectedAPData;
struct WifiConfigOps;


extern void addWifiScanInfoToList(const XWifiIfName ifName,struct WifiScanInfoList *scanInfoObject);
extern XWifiScanInfo *getWifiScanInfoFromList(const XWifiIfName ifName, int iIndex);
extern XWifiScanInfo *getWifiScanInfoFromMAC(const XWifiIfName ifName,const XWifiMacAddress  BSSIDAP);
extern void deleteWifiScanInfoFromList(struct WifiScanInfoList *list,struct WifiScanInfoList *object);
extern XWifiScanInfo *getWifiScanInfoObject(const XWifiIfName ifName,XWifiMacAddress BSSID);
extern XWifiScanInfo *getWifiScanInfoWithMaxSignal(const XWifiIfName ifName,const  XWifiSSID ssid);
extern void *getWifiInterfaceSM(const XWifiIfName ifName);
extern void deleteWifiInterfaceObject(const XWifiIfName ifName);
extern void deleteWifiScanInfoListExceptConnected(const XWifiIfName ifName);
extern XWifiScanInfo *getWifiScanInfoFromSSID(const XWifiIfName ifName,const uint8_t *ssid, uint8_t encryptionType,XWifiScanInfo *scanInfoIterator);
extern void setWifiConnectedAPInfo(const XWifiIfName ifName,struct WifiConnectedAPData *scanInfoObject);
extern struct WifiConnectedAPData *getWifiConnectedAPInfo(const XWifiIfName ifName);
extern void deleteWifiScanInfoListOf(const XWifiIfName ifName);

extern void setWifiHandlerEvent(int event);
extern int addWifiIntefaceToList(const XWifiIfName ifName);
extern uint32_t getWifiNoOfScanInfoObjs(const XWifiIfName ifName);
extern int wifih_add_event(uint32_t event, const XWifiIfName ifName);

extern int extract_wpa_data(unsigned char *wpabuf,int length, unsigned char *oui,XWifiEncryption *encryption);
extern int sleep_for(long milliseconds);

extern struct WifiConfigOps *wifi_cfg_initialize(int priority);
extern struct WifiConfigOps *wifi_wext_initialize(int priority);
extern struct WifiConfigOps *wifi_wext_celeno_initialize(int priority);
extern void wifi_cfg_terminate(void);
extern void wifi_wext_terminate(void);
extern void wifi_wext_celeno_terminate(void);
extern void *getWifiSuppSMInfo(const char *ifName);
extern void *getWifiConnectSM(const XWifiIfName ifName);
extern void *getWifiWPSSMInfo(const char *ifName);

extern struct WifiConfigOps *wifi_wext_brcm_initialize(int priority);
extern void wifi_wext_brcm_terminate(void);

extern int wifih_create_fifo(int pipeFd[2],char *fifoFileName);

extern XWifiScanInfo *scanForWifiScanInfoObject(XWifiIfName ifName, const uint8_t *hiddenSSID);

extern int wifi_get_dev_urandom(uint8_t *buffer,int bufferLength);
extern int wifi_get_connection_check_timer_id(const XWifiIfName ifName);

extern uint8_t wifi_get_normalized_signal_strength(int16_t signalStrength);

extern int32_t wifi_convert_FreqToChannelNumber(const struct iw_range *iwRangeInfo,const struct iw_freq *iwfreq,uint32_t *channelNumber);

#ifdef __cplusplus
};
#endif


#endif /*_WIFI_HANDLER_H_ */
