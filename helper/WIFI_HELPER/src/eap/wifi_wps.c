/**
*   @file wifi_wps.c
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
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <poll.h>
#include <fcntl.h>
#include <netpacket/packet.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "wifi_manager.h"
#include "wifi_timer.h"
#include "wifi_event_manager.h"
#include "wifi_wps.h"
#include "wifi_enc.h"

#ifdef WIFI_WPS_SUPPORT
#include "wifi_supp_be_eapol.h"
#include "wifi_eapol.h"
#include "wifi_eap_buf.h"
#include "wifi_ie.h"
//#include "netlink.h"
#include "wifi_supp_sm.h"
#include "wifi_pae.h"
#include "wifi_dh.h"
#endif /* WIFI_WPS_SUPPORT */

/**
*   @brief WPS Element Tag Values supported by the WiFi Helper
*/
WPSTLVTagValue wps_tlv_value_list[] = {
    {.id = WPS_ELE_VERSION,                 .eleValue = "\x10\x4A"},
    {.id = WPS_ELE_SELECTED_REGISTRAR,      .eleValue = "\x10\x41"},
    {.id = WPS_ELE_SEL_REG_CONFIG_METHODS,  .eleValue = "\x10\x53"},
    {.id = WPS_ELE_MSG_TYPE,                .eleValue = "\x10\x22"},
    {.id = WPS_ELE_UUID_E,                  .eleValue = "\x10\x47"},
    {.id = WPS_ELE_UUID_R,                  .eleValue = "\x10\x48"},
    {.id = WPS_ELE_E_NONCE,                 .eleValue = "\x10\x1A"},
    {.id = WPS_ELE_R_NONCE,                 .eleValue = "\x10\x39"},
    {.id = WPS_ELE_E_HASH1,                 .eleValue = "\x10\x14"},
    {.id = WPS_ELE_E_HASH2,                 .eleValue = "\x10\x15"},
    {.id = WPS_ELE_R_HASH1,                 .eleValue = "\x10\x3D"},
    {.id = WPS_ELE_R_HASH2,                 .eleValue = "\x10\x3E"},
    {.id = WPS_ELE_R_S_NONCE1,              .eleValue = "\x10\x3F"},
    {.id = WPS_ELE_R_S_NONCE2,              .eleValue = "\x10\x40"},
    {.id = WPS_ELE_E_S_NONCE1,              .eleValue = "\x10\x16"},
    {.id = WPS_ELE_E_S_NONCE2,              .eleValue = "\x10\x17"},
    {.id = WPS_ELE_KEY_WRAP_AUTH,           .eleValue = "\x10\x1E"},
    {.id = WPS_ELE_PUBLIC_KEY,              .eleValue = "\x10\x32"},
    {.id = WPS_ELE_ENCRYPTED_SETTINGS,      .eleValue = "\x10\x18"},
    {.id = WPS_ELE_AUTH_TYPE,               .eleValue = "\x10\x03"},
    {.id = WPS_ELE_SSID,                    .eleValue = "\x10\x45"},
    {.id = WPS_ELE_AUTH_TYPE_FLAGS,         .eleValue = "\x10\x04"},
    {.id = WPS_ELE_ENC_TYPE,                .eleValue = "\x10\x0F"},
    {.id = WPS_ELE_ENC_TYPE_FLAGS,          .eleValue = "\x10\x10"},
    {.id = WPS_ELE_NETWORK_KEY,             .eleValue = "\x10\x27"},
    {.id = WPS_ELE_NETWORK_KEY_IDX,         .eleValue = "\x10\x28"},
    {.id = WPS_ELE_CONN_TYPE_FLAGS,         .eleValue = "\x10\x0D"},
    {.id = WPS_ELE_CONFIG_METHODS,          .eleValue = "\x10\x08"},
    {.id = WPS_ELE_WPS_STATE,               .eleValue = "\x10\x44"},
    {.id = WPS_ELE_AP_SETUP_LOCKED,         .eleValue = "\x10\x57"},
    {.id = WPS_ELE_MANUFACTURER,            .eleValue = "\x10\x21"},
    {.id = WPS_ELE_MODEL_NAME,              .eleValue = "\x10\x23"},
    {.id = WPS_ELE_MODEL_NUMBER,            .eleValue = "\x10\x24"},
    {.id = WPS_ELE_SERIAL_NUMBER,           .eleValue = "\x10\x42"},
    {.id = WPS_ELE_PRIMARY_DEV_TYPE,        .eleValue = "\x10\x54"},
    {.id = WPS_ELE_DEVICE_NAME,             .eleValue = "\x10\x11"},
    {.id = WPS_ELE_RF_BANDS,                .eleValue = "\x10\x3C"},
    {.id = WPS_ELE_ASSOC_STATE,             .eleValue = "\x10\x02"},
    {.id = WPS_ELE_DEV_PWD_ID,              .eleValue = "\x10\x12"},
    {.id = WPS_ELE_CONFIG_ERROR,            .eleValue = "\x10\x09"},
    {.id = WPS_ELE_OS_VERSION,              .eleValue = "\x10\x2D"},
    {.id = WPS_ELE_AUTHENTICATOR,           .eleValue = "\x10\x05"},
    {.id = WPS_ELE_IDENTITY_PROOF,          .eleValue = "\x10\x1D"},
    {.id = WPS_ELE_CREDENTIAL,              .eleValue = "\x10\x0E"},
    {.id = WPS_ELE_NEW_PASSWORD,            .eleValue = "\x10\x2A"},
    {.id = WPS_ELE_MAC_ADDRESS,             .eleValue = "\x10\x20"}
};

/**
*   @brief variable to parse the WPS message
*/
static long wpsTLVTags[WPS_ELE_MAX];

static uint32_t  wpsInprocessCount;
 
/**
*   @brief This structure represents a WPS event
*/
typedef struct wifi_wps_event
{
    XWifiIfName ifName; 
    int wpsEvent;
}WifiWPSEvent;

static struct wifi_wps_state *wifi_wps_idle                 (void *data);
static struct wifi_wps_state *wifi_wps_trigger_scan         (void *data);
static struct wifi_wps_state *wifi_wps_process_scan_results (void *data);
static struct wifi_wps_state *wifi_wps_abort                (void *data);
static struct wifi_wps_state *wifi_wps_connect_to_ap        (void *data);
static struct wifi_wps_state *wifi_wps_initiate             (void *data);

#ifdef WIFI_WPS_SUPPORT
static struct wifi_wps_state *wifi_wps_process_eap          (void *data);
static struct wifi_wps_state *wifi_wps_send_eap             (void *data);
static struct wifi_wps_state *wifi_wps_receive_eap          (void *data);
#endif /* WIFI_WPS_SUPPORT */

static struct wifi_wps_state *wifi_wps_timer_expired        (void *data);
static struct wifi_wps_state *wifi_wps_success              (void *data);
static struct wifi_wps_state *wifi_wps_failure              (void *data);
static struct wifi_wps_state *wifi_wps_null_fn              (void *data);
static struct wifi_wps_state *wifi_wps_null_eap_fn          (void *data);
static struct wifi_wps_state *wifi_wps_driver_carried_out_wps(void *data);


static void wifi_wps_timer_handler(const char *ifName,int timerId);
static void wifi_wps_parse_tlv_tags(const char *msg, int length, long *tlvTags);
int wifi_wps_handle_event(uint32_t clientId, WifiEventData *eventData);
unsigned int wifi_wps_pin_checksum  (unsigned int pin);

#ifdef WIFI_WPS_SUPPORT
static int wifi_wps_eap_process     (void *data);
static int wifi_validate_eap_frame  (WifiIfaceObject *ifaceObject, L2MacHeader *l2Header);


static int wifi_wps_parse_wfa_msg   (WifiIfaceObject *ifaceObject,uint8_t *data,int dataLength);
static int wifi_wps_verify_hmac     (WifiWPSSMInfo *wpsSMInfo,uint8_t *recvdMsg, int recvMsgLength, uint8_t *hmac);
static int wifi_process_wps_m2      (WifiIfaceObject *ifaceObject,long *wpsTLVTag);
static int wifi_process_wps_m2d     (WifiIfaceObject *ifaceObject,long *wpsTLVTag);
static int wifi_process_wps_m4      (WifiIfaceObject *ifaceObject,long *wpsTLVTag);
static int wifi_process_wps_m6      (WifiIfaceObject *ifaceObject,long *wpsTLVTag);
static int wifi_process_wps_m8      (WifiIfaceObject *ifaceObject,long *wpsTLVTag);
static int wifi_wps_initialize_session_keys (WifiWPSSMInfo *wpsSMInfo);
static int wifi_wps_derive_dh_secret_key    (WifiWPSSMInfo *wpsSMInfo);
static int wifi_wps_derive_kdf      (WifiIfaceObject *ifaceObject);
static int wifi_wps_derive_ehash    (WifiWPSSMInfo *wpsSMInfo);
static int wifi_wps_validate_rhash  (WifiWPSSMInfo *wpsSMInfo,int rs1);
static int wifi_wps_decrpt          (WifiWPSSMInfo *wpsSMInfo,uint8_t *encryptedData, int encryptedLen, uint8_t **decrypt);
static void wifi_wps_parse_cred_tags(WifiWPSSMInfo *wpsSMInfo,const char *msg, int length);
static int wifi_wps_process_cred    (WifiWPSSMInfo *wpsSMInfo, WifiWPSTLVElement *credElement);
static int wifi_wps_send_eapol      (WifiIfaceObject *ifaceObject);
static WifiEAPBuf *wifi_wps_frame_eap_header(WifiIfaceObject *ifaceObject, int msgLength, int eapType);
static void wifi_wps_fixup_eap_header       (WifiEAPBuf *eapBuf);
static int wifi_wps_send_response_identity  (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_m1         (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_m3         (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_m5         (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_m7         (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_es_msg     (WifiIfaceObject *ifaceObject, int msgNo);
static int wifi_wps_send_wsc_done   (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_ack        (WifiIfaceObject *ifaceObject);
static int wifi_wps_send_nack       (WifiIfaceObject *ifaceObject);
static int wifi_wps_add_key_wrap_auth       (WifiIfaceObject *ifaceObject, WifiEAPBuf *eapBuf);
static int wifi_wps_add_encrypt_settings    (WifiIfaceObject *ifaceObject,WifiEAPBuf *dstBuf, WifiEAPBuf *srcBuf);
static int wifi_wps_add_wsc_general_elements(WifiIfaceObject *ifaceObject, WifiEAPBuf *eapBuf, int msgType);
/**
*
*/

extern int wifi_hmac(const uint8_t *key, size_t keyLen,int noOfDataElememts, const uint8_t *data[], size_t *dataLen,
          uint8_t *mac,int hashMethod);
#endif /* WIFI_WPS_SUPPORT */


/**
*   @brief WPS State - WPS_STATE_IDLE
*/
static struct wifi_wps_state wifi_wps_state_idle = {
    .state = WPS_STATE_IDLE,

    /* supported events by this state */    
    .trigger_scan = wifi_wps_trigger_scan,
    
    /* unsupported events by this state */
    .process_scan_results = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .initiate = wifi_wps_null_fn,
    .idle = wifi_wps_null_fn,
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    .timedout = wifi_wps_null_fn,
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn,
    .driver_carried_out_wps = wifi_wps_null_fn    

};


/**
*   @brief WPS State - WPS_STATE_SCAN_TRIGGERED
*/
static struct wifi_wps_state wifi_wps_state_scan_triggered = {
    .state = WPS_STATE_SCAN_TRIGGERED,

    /* supported events by this state */    
    .trigger_scan = wifi_wps_trigger_scan,
    .process_scan_results = wifi_wps_process_scan_results,
    .idle = wifi_wps_abort,
    .timedout = wifi_wps_trigger_scan, /**< trigger the scan again for timeout */
    .failure = wifi_wps_abort,
    
    /* unsupported events by this state */    
    .connect_to_ap = wifi_wps_null_fn,
    .initiate = wifi_wps_null_fn,    
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,    
    .success = wifi_wps_null_fn,
    .driver_carried_out_wps = wifi_wps_null_fn    
};


/**
*   @brief WPS State - WPS_STATE_SCAN_PROCESSED
*/
static struct wifi_wps_state wifi_wps_state_scan_processed = {
    .state = WPS_STATE_SCAN_PROCESSED,

    /* supported events by this state */    
    .trigger_scan = wifi_wps_trigger_scan,
    .process_scan_results = wifi_wps_process_scan_results,
    .idle = wifi_wps_abort,
    .connect_to_ap = wifi_wps_connect_to_ap,
    .timedout = wifi_wps_trigger_scan, /**< trigger the scan again for timeout */
    .driver_carried_out_wps = wifi_wps_driver_carried_out_wps,

    /* unsupported events by this state */    
    .initiate = wifi_wps_null_fn,    
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn
};

/**
*   @brief WPS State - WPS_STATE_DRIVER_CARRIED_OUT_WPS
*/
static struct wifi_wps_state wifi_wps_state_driver_carried_out_wps = {
    .state = WPS_STATE_DRIVER_CARRIED_OUT_WPS,

    /* supported events by this state */    
    .trigger_scan = wifi_wps_trigger_scan,
    .process_scan_results = wifi_wps_process_scan_results,
    .idle = wifi_wps_abort,
    .connect_to_ap = wifi_wps_connect_to_ap,
    .timedout = wifi_wps_trigger_scan, /**< trigger the scan again for timeout */
    .driver_carried_out_wps = wifi_wps_driver_carried_out_wps,
    .success = wifi_wps_success,
    .failure = wifi_wps_failure,
    .idle = wifi_wps_abort,  
    
    /* unsupported events by this state */
    .initiate = wifi_wps_null_fn,
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn
};

#ifdef WIFI_WPS_SUPPORT
/**
*   @brief WPS State - WPS_STATE_CONNECTED_TO_AP
*/
static struct wifi_wps_state wifi_wps_state_connected_to_ap = {
    .state = WPS_STATE_CONNECTED_TO_AP,

    /* supported events by this state */    
    .trigger_scan = wifi_wps_trigger_scan,    
    .initiate = wifi_wps_initiate,
    .idle = wifi_wps_abort,
    .timedout = wifi_wps_process_scan_results,
    
    /* unsupported events by this state */    
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn,
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn
};
#endif /* WIFI_WPS_SUPPORT */

/**
*   @brief WPS State - WPS_STATE_INITIATED
*/
static struct wifi_wps_state wifi_wps_state_initiated = {
    .state = WPS_STATE_INITIATED,

    /* supported events by this state */    
    .idle = wifi_wps_idle,
#ifdef WIFI_WPS_SUPPORT
    .receive_eap = wifi_wps_receive_eap,
#else
    .receive_eap = wifi_wps_null_fn,
#endif /* WIFI_WPS_SUPPORT */
    .timedout = wifi_wps_timer_expired,
    
    /* unsupported events by this state */
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn,
    .initiate = wifi_wps_null_fn,        
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,    
    .trigger_scan = wifi_wps_null_fn, 
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn,
    .driver_carried_out_wps = wifi_wps_null_fn
};

#ifdef WIFI_WPS_SUPPORT
/**
*   @brief WPS State - WPS_STATE_PROCESS_EAP
*/
static struct wifi_wps_state wifi_wps_state_process_eap = {
    .state = WPS_STATE_PROCESS_EAP,

    /* supported events by this state */   
    .process_eap = wifi_wps_process_eap,
    .send_eap = wifi_wps_send_eap,
    .receive_eap = wifi_wps_receive_eap,    
    .success = wifi_wps_success,
    .failure = wifi_wps_failure,
    .idle = wifi_wps_abort,
    
    /* unsupported events by this state */    
    .initiate = wifi_wps_initiate,
    .timedout = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn,
    .trigger_scan = wifi_wps_null_fn
    
};


/**
*   @brief WPS State - WPS_STATE_SEND_EAP
*/
static struct wifi_wps_state wifi_wps_state_send_eap = {
    .state = WPS_STATE_SEND_EAP,

    /* supported events by this state */    
    
    .idle = wifi_wps_abort,
    .send_eap = wifi_wps_send_eap,
    .process_eap = wifi_wps_process_eap,
    .receive_eap = wifi_wps_receive_eap,
    
    /* unsupported events by this state */        
    .send_eap = wifi_wps_null_fn,    
    .timedout = wifi_wps_null_fn,
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn,
    .trigger_scan = wifi_wps_null_fn,
    .initiate = wifi_wps_null_fn
};


/**
*   @brief WPS State - WPS_STATE_RECEIVE_EAP
*/
static struct wifi_wps_state wifi_wps_state_receive_eap = {
    .state = WPS_STATE_RECEIVE_EAP,

    /* supported events by this state */    
    
    .timedout = wifi_wps_timer_expired,
    .success = wifi_wps_success,
    .failure = wifi_wps_failure,
    .process_eap = wifi_wps_process_eap,
    .idle = wifi_wps_abort,
    
    /* unsupported events by this state */
    .initiate = wifi_wps_null_fn,
        
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn,
    .trigger_scan = wifi_wps_null_fn
    
};


/**
*   @brief WPS State - WPS_STATE_TIMEDOUT
*/
static struct wifi_wps_state wifi_wps_state_timedout = {
    .state = WPS_STATE_TIMEDOUT,

    /* supported events by this state */    
    .initiate = wifi_wps_initiate,
    .trigger_scan = wifi_wps_null_fn,
    
    /* unsupported events by this state */
    .idle = wifi_wps_null_fn,
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    .timedout = wifi_wps_null_fn,
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn
    
};


/**
*   @brief WPS State - WPS_STATE_SUCCESS
*/
static struct wifi_wps_state wifi_wps_state_success = {
    .state = WPS_STATE_SUCCESS,

    /* supported events by this state */    
    .initiate = wifi_wps_initiate,
    .trigger_scan = wifi_wps_trigger_scan,
    
    /* unsupported events by this state */
    .idle = wifi_wps_null_fn,
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    .timedout = wifi_wps_null_fn,
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn
    
};


/**
*   @brief WPS State - WPS_STATE_FAILED
*/
static struct wifi_wps_state wifi_wps_state_failed = {
    .state = WPS_STATE_FAILED,

    /* supported events by this state */    
    .initiate = wifi_wps_initiate,
    .trigger_scan = wifi_wps_trigger_scan,
    
    /* unsupported events by this state */
    .idle = wifi_wps_null_fn,
    .process_eap = wifi_wps_null_fn,
    .send_eap = wifi_wps_null_fn,
    .receive_eap = wifi_wps_null_fn,
    .timedout = wifi_wps_null_fn,
    .success = wifi_wps_null_fn,
    .failure = wifi_wps_null_fn,
    .connect_to_ap = wifi_wps_null_fn,
    .process_scan_results = wifi_wps_null_fn
    
};
#endif /* WIFI_WPS_SUPPORT */

/**
*   @brief This function puts the WPS State machine to IDLE state 
*/
static struct wifi_wps_state *wifi_wps_idle(void *data)
{    
    /* goto idle state */
    return &wifi_wps_state_idle;
}

/**
*   @brief This function will be called when the receive EAP packet timer expires.
*/
static struct wifi_wps_state *wifi_wps_timer_expired(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    return wpsSMInfo->wpsState;
}

/**
*   @brief This function is called when the WPS Session with the A.P is successful
*           This function adds the WIFI event XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL to the event queue, to
*           notify the client about it
*/
static struct wifi_wps_state *wifi_wps_success(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject *ifaceObject;
    
    WIFIH_ENTER();
    do
    {
        /* disassociate from the A.P */
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);
        ifaceObject->configOps->disconnect(ifaceObject->ifName);

         /* reset all the WPS timers to zero */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_RECEIVE, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_IN_PROCESS, 0,NULL);
        
         /* set the wifi interface state to IDLE */
        wifi_manager_set_iface_state(ifaceObject->ifName,WIFI_STATE_STA_IDLE);
         
        WIFIH_INFO(("Adding the event XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL to notify the client about it"));
        wifih_add_event(XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL,wpsSMInfo->ifName);
  

       
    }while(0);
    WIFIH_EXIT(wifi_wps_state_idle.state);
    return &wifi_wps_state_idle;
}

/**
*   @brief This function is called when the WPS Session fails
*          This function adds an wifi event to notify about the failure to the client
*/
static struct wifi_wps_state *wifi_wps_failure(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject *ifaceObject;
    WIFIH_ENTER();
    do
    { 
          /* disassociate from the A.P */
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);
        ifaceObject->configOps->disconnect(ifaceObject->ifName);


        /* reset all the WPS timers to zero */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_RECEIVE, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_IN_PROCESS, 0,NULL);

        /* set the wifi interface state to IDLE */
        wifi_manager_set_iface_state(ifaceObject->ifName,WIFI_STATE_STA_IDLE);
         
        WIFIH_INFO(("Adding the event XWIFI_EVENT_WPS_REGISTRATION_FAILED to notify the client about it"));
        if(wpsSMInfo->wpsState->state == WPS_STATE_SCAN_TRIGGERED)
            wifih_add_event(XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,wpsSMInfo->ifName);
        else
            wifih_add_event(XWIFI_EVENT_WPS_REGISTRATION_FAILED,wpsSMInfo->ifName);

    
    }while(0);
    WIFIH_EXIT(wifi_wps_state_idle.state);
    return &wifi_wps_state_idle;
}

/**
*   @brief This function is a dummy filler function. Probability of this function getting called is less
*/
static struct wifi_wps_state *wifi_wps_null_fn(void *data)
{
    WIFIH_INFO(("!!STUB!! >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>"));

    return ((WifiWPSSMInfo *)data)->wpsState;
}

/**
*   @brief This function is a dummy filler function. Probability of this function getting called is less.
*          This function deletes the received EAP function
*/
static struct wifi_wps_state *wifi_wps_null_eap_fn(void *data)
{
    WIFIH_INFO(("!!STUB!! >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>"));

    return ((WifiWPSSMInfo *)data)->wpsState;
}

/**
*   @brief This function triggers a scan. start_scan function of the ConfigOps is called to trigger the scan.
*           After triggering, a timer of 5 seconds is started. 
*/
static struct wifi_wps_state *wifi_wps_trigger_scan(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject *ifaceObject;
   
    WIFIH_ENTER();
    do
    {
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        ifaceObject->u.ifaceSTA.wpsScanInfo = NULL;

        /* trigger the scan */
        ifaceObject->configOps->start_scan(wpsSMInfo->ifName,0);

        /* start a timer for 5 seconds. We should get the scan results with in this time */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN, WIFI_WPS_TIMER_SCAN_DURATION,wifi_wps_timer_handler);
        WIFIH_INFO(("WIFI_WPS_TIMER_SCAN => Started duration[%d secs]",WIFI_WPS_TIMER_SCAN_DURATION));

        if(wpsSMInfo->wpsState->state == WPS_STATE_IDLE)
        {
            WIFIH_INFO(("WIFI_WPS_TIMER_WALKTHROUGH => Started duration[%d secs]",WIFI_WPS_TIMER_WALKTHROUGH_DURATION));
            /* start the 120 seconds walk through timer. WPS session should complete by this time */
            wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, WIFI_WPS_TIMER_WALKTHROUGH_DURATION,wifi_wps_timer_handler);
        }
    }while(0);

    WIFIH_EXIT((wifi_wps_state_scan_triggered.state));
    return &wifi_wps_state_scan_triggered;
}


/**
*   @brief This function processes the scan results to check for the Access points in the WPS mode
*          This function checks all the access points in the scan list for the WPS state. 
*/
static struct wifi_wps_state *wifi_wps_process_scan_results(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject *ifaceObject;
    struct wifi_wps_state *wpsState;
    int res;
    int ssidLength;
    WifiScanInfoList *scanInfoAP;
    WifiScanInfoList *wpsPbcAP;
    WifiScanInfoList *wpsAP;
    int8_t band2GHz = 0;
    int8_t band5GHz = 0;
    uint8_t bCompleted = 0;

    WIFIH_ENTER();
    do
    {
        res = -1;
        wpsState = &wifi_wps_state_scan_processed;
        
        /* get the WifiIfaceObject for the wifi interface */
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

      
        
        /* if no access point info found, then trigger the scan again */
        if(!ifaceObject->u.ifaceSTA.noOfScanInfoObjs)
        {
            WIFIH_INFO_EXTRA(("No of scanInfo Objects is zero. Triggering the scan again"));
            wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_TRIGGER_SCAN);
            break;
        }

        /*loop through the list of scanned AP's to find WPS enabled AP */
        if(ifaceObject->u.ifaceSTA.wpsScanInfo)
        {
            WIFIH_INFO_EXTRA(("ifaceSTA.wpsScanInfo is not NULL. Resuming processing the Scanned list"));
            scanInfoAP = ifaceObject->u.ifaceSTA.wpsScanInfo->next;
        }
        else
        {
            WIFIH_INFO_EXTRA(("ifaceSTA.wpsScanInfo is NULL. Processing the Scanned list from the beginning"));
            /* start from the beginning */
            scanInfoAP = ifaceObject->u.ifaceSTA.scanInfoHead;
        }

        wpsPbcAP = NULL;
        wpsAP = NULL;

        ssidLength = strlen((char *)wpsSMInfo->u.registerInfo.SSID);
        
        while(scanInfoAP)
        {
            do
            {
                /* first check if the AP is WPS enabled or not and registrar is active or not */
                if(!(scanInfoAP->scanInfo.APInfo.hasWpsInfo && scanInfoAP->scanInfo.APInfo.wpsInfo.isRegistrarActive))
                    break;
                                
                /* registrar is active */
                if(scanInfoAP->scanInfo.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType != wpsSMInfo->u.registerInfo.devicePwdType)
                    break;
                                    
                if(scanInfoAP->scanInfo.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType != XWIFI_WPS_PIN_TYPE_PUSH_BUTTON)
                {
                    /* check if SSID is provided by the client or not */
                    if(ssidLength)
                    {
                        /* SSID is provided by the client */
                        res = strlen((char *)scanInfoAP->scanInfo.AP.SSID);
                        
                        if(ssidLength == res)
                        {
                            if(!strncmp((char *)wpsSMInfo->u.registerInfo.SSID, (char *)scanInfoAP->scanInfo.AP.SSID, ssidLength))
                            {
                                WIFIH_INFO(("Found AP with SSID [%s] in WPS Mode. Password Type is [%d] Given[%s]",
                                            scanInfoAP->scanInfo.AP.SSID,wpsSMInfo->u.registerInfo.devicePwdType,
                                            wpsSMInfo->u.registerInfo.SSID));
                                bCompleted = 1;
                            }
                        }
                        else if(!res)
                        {
                            /* The AP is hidden one. So store the scanInfoAP in wpsAP and continue scanning */
                            WIFIH_INFO(("Found  AP in WPS PIN which is hidden"));
                            wpsAP = scanInfoAP;
                        }
                        #ifdef WIFI_HELPER_DEBUG
                        if(!bCompleted)
                        {
                            WIFIH_INFO(("SSID [%s] is in WPS PIN, but SSID [%s] provided by the client doesn't mach",
                                        scanInfoAP->scanInfo.AP.SSID,wpsSMInfo->u.registerInfo.SSID));
                        }
                        #endif
                    }
                    else
                    {
                        if(ifaceObject->configOps->carry_out_wps)
                        {
                            /* copy the A.P SSID */
                            strncpy((char *)wpsSMInfo->u.registerInfo.SSID,(char *)scanInfoAP->scanInfo.AP.SSID,XWIFI_MAX_SSID_LENGTH);
                        }

                        WIFIH_INFO(("Found AP with SSID [%s] in WPS Mode. Password Type is [%d]",scanInfoAP->scanInfo.AP.SSID,wpsSMInfo->u.registerInfo.devicePwdType));
                        bCompleted = 1;
                    }
                    break;
                }

                if(scanInfoAP->scanInfo.APInfo.wpsInfo.wpsRegistrar.rfBands == XWIFI_FREQUENCY_BAND_2_4GHZ)
                {
                    /* WPS is active in 2.4 GHz band */
                    band2GHz++;
                }
                else if(scanInfoAP->scanInfo.APInfo.wpsInfo.wpsRegistrar.rfBands == XWIFI_FREQUENCY_BAND_5GHZ)
                {
                    /* WPS is active in 5 GHZ band */
                    band5GHz++;
                }
                else
                {
                    /* WPS could be active in both the bands. find out which is the primaryChannel of this AP.
                    Possibility is that the AP is supporting dual band */
                    if(scanInfoAP->scanInfo.APInfo.primaryChannel <= 13)
                    {
                        /* this AP is operating in 2.4 GHZ band */
                        band2GHz++;
                    }
                    else
                    {
                       /* this AP is operating in 5 GHZ band */
                        band5GHz++; 
                    }
                }

                WIFIH_INFO(("SSID in WPS PBC Mode = [%s]: rfBands = [%d] : primaryChannel = [%d]",scanInfoAP->scanInfo.AP.SSID,scanInfoAP->scanInfo.APInfo.wpsInfo.wpsRegistrar.rfBands,scanInfoAP->scanInfo.APInfo.primaryChannel));
                WIFIH_INFO(("band2GHz = [%d]: band5GHz = [%d]",band2GHz,band5GHz));
                /* check for the multiple PBC sessions. If wpsPbcAP is not NULL it means multiple PBC session are detected */
                if(wpsPbcAP)
                {
                    if(band2GHz > 1 ||  band5GHz > 1)
                    {
                        WIFIH_INFO(("Multiple PBC Sessions detected"));                        
                        bCompleted = 1;
                    }
                    else
                    {
                        WIFIH_INFO(("Multiple PBC Sessions detected but in different bands.. So continuing : SSID = [%s]",scanInfoAP->scanInfo.AP.SSID)); 
                        
                    }
                }
                else
                {
                    WIFIH_INFO_EXTRA(("Found AP with SSID [%s] in WPS PBC mode",scanInfoAP->scanInfo.AP.SSID));
                    WIFIH_INFO_EXTRA(("Detecting multiple PBC sessions"));
                    wpsPbcAP = scanInfoAP;
                }
                                        
            }while(0);

            if(bCompleted)
            {
                wpsAP = scanInfoAP;
                break;
            }
            
            /* goto the next A.P */            
            scanInfoAP = scanInfoAP->next;
        }

        if(wpsPbcAP)
        {
            WIFIH_INFO(("band2GHz = [%d]: band5GHz = [%d]",band2GHz,band5GHz));
            
            if(band2GHz > 1 || band5GHz > 1)
            {
                /* 
                    multiple PBC sessions detected. Fire the event XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED to the client 
                    and abort the WPS registration 
                */
                WIFIH_INFO(("Multiple PBC sessions detected...setting the event : WPS_EVENT_FAILED"));
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_FAILED);

                 /* clear the SCAN timeout timer */
                wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN,0 ,NULL);
                break;
            }     

            scanInfoAP = wpsPbcAP;
        }
        else
        {
            scanInfoAP = wpsAP;
        }
        
        /* No WPS Enabled AP's found. Trigger the scan again */
        if(!scanInfoAP)
        {
            WIFIH_INFO(("No AP's with WPS found, triggering the scan again after %d seconds",WIFI_WPS_TIMER_SCAN_DURATION));
            wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN,WIFI_WPS_TIMER_SCAN_DURATION,NULL);
            break;
        }

        ifaceObject->u.ifaceSTA.wpsScanInfo = scanInfoAP;

        /* Clear the SCAN timeout timer */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN,0 ,NULL);       
        WIFIH_INFO(("WIFI_WPS_TIMER_SCAN -> Stopped"));

        /* Stop the WPS walkthrough timer */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0,NULL);
        WIFIH_INFO(("WIFI_WPS_TIMER_WALKTHROUGH -> Stopped"));

        /* Start WPS In-process timer */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_IN_PROCESS,WIFI_WPS_TIMER_IN_PROCESS_DURATION,wifi_wps_timer_handler);
        WIFIH_INFO(("WIFI_WPS_TIMER_IN_PROCESS => Started duration[%d secs]",WIFI_WPS_TIMER_IN_PROCESS_DURATION));

        /* 
            set the event to connect to AP. This is necessary if we do not send (Re)Associate message with WPS IE element.
            Please see the WPS document for more details 
        */
        if(ifaceObject->configOps->initiate_wps_registration)
        {
            WIFIH_INFO(("Setting the WPS event WPS_EVENT_DRIVER_CARRIED_OUT_WPS"));
            wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_DRIVER_CARRIED_OUT_WPS);
        }
        else
        {
            WIFIH_INFO(("Setting the WPS event WPS_EVENT_CONNECT_TO_AP to connect to the A.P"));
            wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_CONNECT_TO_AP);
        }
    }while(0);

    WIFIH_EXIT((wpsState->state));
    return wpsState;
}


/**
*   @brief This function aborts the present WPS session and clears all the resources and timer 
*/
static struct wifi_wps_state *wifi_wps_abort(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject *ifaceObject;
    struct wifi_wps_state *wpsState;

    WIFIH_ENTER();
    do
    {
        wpsState = wpsSMInfo->wpsState;
        
        /* get the WifiIfaceObject for the wifi interface */
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        /* reset all the WPS timers to zero */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_RECEIVE, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0 ,NULL);
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_IN_PROCESS, 0,NULL);

        /* set the WPS state to IDLE */
        wpsState = &wifi_wps_state_idle;

        /* disconnect with the access point if associated */
        ifaceObject->configOps->disconnect(ifaceObject->ifName);
        
    }while(0);

    WIFIH_EXIT((wpsState->state));
    return wpsState;
}


/**
*   @brief This function connects to the Access point with which WPS session has to be carried out.
*          First we need to associate and authenticate with the AP with open encryption. After this step
*          we need to start the WPS session.
*/
static struct wifi_wps_state *wifi_wps_connect_to_ap(void *data)
{
    WifiWPSSMInfo *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject *ifaceObject;
    XWifiConnect encryption;
    XWifiAP connectAP;
    struct wifi_wps_state *wpsState;

    WIFIH_ENTER();
    do
    {
         wpsState = wpsSMInfo->wpsState;

#ifdef WIFI_WPS_SUPPORT
        /* get the WifiIfaceObject for the wifi interface */
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        if(!ifaceObject->configOps->initiate_wps_registration)
        {
            /* disassociate with the A.P before connecting */
            ifaceObject->configOps->disconnect(wpsSMInfo->ifName);

            memset(&encryption,0,sizeof(encryption));
            encryption.encryptionType = WIFI_ENCRYPTION_WPS;

            /* 
                we need to authenticate/associate with the AP with Security mode set to open or with WPS IE added .
                After successful association we have to send EAPOL Start
            */
            WIFIH_INFO_EXTRA(("Authenticating/Associating with the AP [%s]",ifaceObject->u.ifaceSTA.wpsScanInfo->scanInfo.AP.SSID));
            memcpy(&connectAP,&ifaceObject->u.ifaceSTA.wpsScanInfo->scanInfo.AP,sizeof(connectAP));

            /* 
                see if the SSID is NULL or not. If SSID is NULL, it means the Access point is hidden AP, in which case use the SSID
                provided by the client in the XWifiRegisterEx            
            */

            WIFIH_INFO(("SSID to be associated for WPS is [%s]",connectAP.SSID));
            if(connectAP.SSID[0] == 0)
            {
                WIFIH_INFO(("SSID is NULL.. copying the SSID provided by the client"));
                memcpy(connectAP.SSID,wpsSMInfo->u.registerInfo.SSID,sizeof(XWifiSSID));
            }
            
            ifaceObject->configOps->connect(wpsSMInfo->ifName,&connectAP,&encryption);

            /* go to the state wifi_wps_state_connected_to_ap */
            wpsState = &wifi_wps_state_connected_to_ap;

            
            /* star the timer of WIFI_WPS_TIMER_SCAN_DURATION seconds. If we do not connect to the AP, then we have to try with another AP */
            wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN, WIFI_WPS_TIMER_SCAN_DURATION,wifi_wps_timer_handler);
        }
#else
        WIFIH_INFO(("Unsupported!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"));
#endif /* WIFI_WPS_SUPPORT */
    }while(0);
    
     WIFIH_EXIT((wpsState->state));
    return wpsState;
}


/**
*   @brief This function is called when a WPS timer expires. Depending on the timer id this function 
*          takes appropriate action
*/
static void wifi_wps_timer_handler(const char *ifName,int timerId)
{
    WifiIfaceObject *ifaceObject;

    WIFIH_ENTER();
    do
    {
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        timerId -= ifaceObject->timerBaseIndex;

        WIFIH_INFO_EXTRA(("timerId = [%d]",timerId));
        switch(timerId)
        {
            case WIFI_WPS_TIMER_SCAN:
            case WIFI_WPS_TIMER_RECEIVE:
                /* generate WPS_TIMEOUT event for the wifi interface */    
                WIFIH_INFO_EXTRA(("Generating TIMEDOUT event"));
                wifi_wps_set_event(ifName,WPS_EVENT_TIMEDOUT);
                break;

            case WIFI_WPS_TIMER_WALKTHROUGH:
            case WIFI_WPS_TIMER_IN_PROCESS:
            {
#ifdef WIFI_HELPER_DEBUG
                if(WIFI_WPS_TIMER_WALKTHROUGH == timerId)
                {
                    WIFIH_INFO(("WIFI_WPS_TIMER_WALKTHROUGH => Expired: Generating Event XWIFI_EVENT_WPS_REGISTRATION_FAILED"));
                }
                else
                {
                    WIFIH_INFO(("WIFI_WPS_TIMER_IN_PROCESS => Expired: Generating Event XWIFI_EVENT_WPS_REGISTRATION_FAILED"));
                }
#endif /* WIFI_HELPER_DEBUG */
                /* 
                    Walk through timer has expired. Fire the event XWIFI_EVENT_WPS_REGISTRATION_FAILED to the client
                    and abort the WPS registration
                */
                wifih_add_event(XWIFI_EVENT_WPS_REGISTRATION_FAILED,ifName);

                /* set the Wifi state to IDLE */
                wifi_manager_set_iface_state(ifName,WIFI_STATE_STA_IDLE);

                /* generate the IDLE event to abort the WPS registration */
                wifi_wps_set_event(ifName,WPS_EVENT_IDLE);
             }
                break;
        }
        
    }while(0);
 
}

/**
*   @brief This function initiates the WPS Session by sending the Eapol Start packet 
*   @param[in][out] data - WifiWPSSMInfo object
*         
*/
static struct wifi_wps_state *wifi_wps_initiate(void *data)
{
    WifiWPSSMInfo *wpsSMInfo;
    struct wifi_wps_state *wpsState;
    WifiIfaceObject *ifaceObject;
    int res;
#ifdef WIFI_WPS_SUPPORT
    int msgLength;
    WifiEAPBuf *eapBuf;
    EapolFrame    *eapolFrame;
    L2MacHeader *l2Header;
#endif /* WIFI_WPS_SUPPORT */

    WIFIH_ENTER();
    do
    {
        
        wpsSMInfo = (WifiWPSSMInfo *)data;
        wpsState = wpsSMInfo->wpsState;

        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

		/* stop the SCAN timer  */
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN, 0,wifi_wps_timer_handler);
        if(ifaceObject->configOps->initiate_wps_registration)
        {
            res = ifaceObject->configOps->initiate_wps_registration(ifaceObject->ifName,&ifaceObject->wpsSMInfo.u.registerInfo);
            if(res < 0)
            {
                WIFIH_INFO(("initiate_wps_registration failed! [%d]",res));
            }
            else
            {
                WIFIH_INFO(("initiate_wps_registration"));
            }

            WIFIH_INFO(("Setting the WPS event WPS_EVENT_DRIVER_CARRIED_OUT_WPS"));
            wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_DRIVER_CARRIED_OUT_WPS);
            
            /* stop the WPS walkthrough timer */
            wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0,NULL);
            wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_IN_PROCESS, 0,NULL);

            /* set the Wifi interface object state to IDLE */
            ifaceObject->state = WIFI_STATE_STA_IDLE;
        }
#ifdef WIFI_WPS_SUPPORT
        else
        {
            /* send the EAPOL Start message */
            msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame);
            
            eapBuf = wifi_eapb_alloc(msgLength);

            eapBuf->ifIndex = ifaceObject->ifIndex;
            eapBuf->sockFd = ifaceObject->paeL2SockFd;
            eapBuf->protocol = PAE_PACKET_TYPE;

            
             /*start of the L2 MAC packet */
            l2Header = (L2MacHeader *)wifi_eapb_put(eapBuf,sizeof(L2MacHeader));

            /* copy the destination address */
            memcpy(l2Header->destAddr,&ifaceObject->u.ifaceSTA.wpsScanInfo->scanInfo.AP.BSSID,sizeof(XWifiMacAddress));

            /* copy the source address */
            memcpy(l2Header->srcAddr,ifaceObject->ifAddr,sizeof(XWifiMacAddress));

            /*copy the PAE Type */
            l2Header->paeType[0] = 0x88;
            l2Header->paeType[1] = 0x8E;

            eapolFrame = (EapolFrame *)wifi_eapb_put(eapBuf,sizeof(EapolFrame));

            eapolFrame->version = EAPOL_VERSION_2;
            eapolFrame->packetType = PACKET_TYPE_EAPOL_START;
            eapolFrame->packetLength[0] = 0;
            eapolFrame->packetLength[0] = 0;

            if(wifi_pae_send(eapBuf) <= 0)
            {
                 WIFIH_INFO(("Error = %d : %s\n",errno,strerror(errno)));
                /*sending failed */
                break;
            }

            memset(&wpsSMInfo->wpsSessionInfo,0,sizeof(WifiWPSSessionInfo));

            /* We have to get EAP Request/Identity message from the Registrar/A.P */
            wpsSMInfo->wpsSessionInfo.wpsSessionState =  WIFI_WPS_SESSION_RECEIVE_EAP_REQ_IDENTITY;
            
            /* go to receive state */
            wifi_wps_set_event(ifaceObject->ifName,WPS_EVENT_RECEIVE_EAP);

            wpsState = &wifi_wps_state_initiated;
        }
#endif /* WIFI_WPS_SUPPORT */

    }while(0);

    WIFIH_EXIT((wpsState->state));
    return wpsState;
}

#ifdef WIFI_WPS_SUPPORT
/**
*   @brief This function processes the received EAP packet
*/
static struct wifi_wps_state *wifi_wps_process_eap(void *data)
{
    WifiWPSSMInfo *wpsSMInfo;
    struct wifi_wps_state *wpsState;
    WifiIfaceObject *ifaceObject;
    int wpsEvent;

    WIFIH_ENTER();
    
    do
    {
        
        wpsSMInfo = (WifiWPSSMInfo *)data;
        wpsState = wpsSMInfo->wpsState;

        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        /* wifi_wps_eap_process function processes the EAP packet. It returns a WPS event after processing the EAP Packet */
        wpsEvent = wifi_wps_eap_process(data);
        if(wpsEvent != -1)
        {
            /* set the WPS event */
            wifi_wps_set_event(wpsSMInfo->ifName,wpsEvent);
        }

        wpsState = &wifi_wps_state_process_eap;
    }while(0);

    WIFIH_EXIT((wpsState->state));
    return wpsState;
        
}

/**
*   @brief This function sends an EAP packet depending on the wpsSesssionState
*   @param[in][out] data - WifiWPSSMInfo object
*/
static struct wifi_wps_state *wifi_wps_send_eap(void *data)
{
    WifiWPSSMInfo *wpsSMInfo;
    struct wifi_wps_state *wpsState;
    WifiIfaceObject *ifaceObject;
    int res;
    do
    {
        wpsSMInfo = (WifiWPSSMInfo *)data;
        wpsState = &wifi_wps_state_send_eap;

        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);


        switch(wpsSMInfo->wpsSessionInfo.wpsSessionState)
        {
            case WIFI_WPS_SESSION_STATE_SEND_EAPOL:
                res = wifi_wps_send_eapol(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_EAP_RESP_IDENTITY:
                res = wifi_wps_send_response_identity(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_M1:
                res = wifi_wps_send_m1(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_M3:
                res = wifi_wps_send_m3(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_M5:
                res = wifi_wps_send_m5(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_M7:
                res = wifi_wps_send_m7(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_WSC_DONE:
                res = wifi_wps_send_wsc_done(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_ACK:
                res = wifi_wps_send_ack(ifaceObject);
                break;

            case WIFI_WPS_SESSION_SEND_NACK:
                res = wifi_wps_send_nack(ifaceObject);
                break;

            default:
                res = -1;
                break;
                
        }

        if(res != -1)
        {
            /* Set the WPS event */
            wifi_wps_set_event(wpsSMInfo->ifName,res);
        }
    }while(0);

    WIFIH_EXIT((wpsState->state));
    return wpsState;
}

/**
*   @brief This function starts the receive EAP Packet timer and waits for the EAP packet to be received
*/
static struct wifi_wps_state *wifi_wps_receive_eap(void *data)
{
    WifiWPSSMInfo *wpsSMInfo;
    struct wifi_wps_state *wpsState;
    WifiIfaceObject *ifaceObject;

    do
    {
        wpsSMInfo = (WifiWPSSMInfo *)data;
        wpsState = wpsSMInfo->wpsState;

        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        /* start the receive timer  */
        /*TODO : For now setting the timer to 5 seconds. Need to read the WPS specification document to get the proper value*/
        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_RECEIVE, WIFI_WPS_TIMER_SCAN_DURATION,wifi_wps_timer_handler); 

        /* goto the receive state */
        wpsState = &wifi_wps_state_receive_eap;           
    }while(0);

    WIFIH_EXIT((wpsState->state));
    return wpsState;
}


/**
*   @brief This function processes the received EAP message. This function is called by wifi_wps_process_eap
*/
static int wifi_wps_eap_process(void *data)
{
    WifiIfaceObject *ifaceObject;
    WifiWPSSMInfo *wpsSMInfo;
    WifiEAPBuf *eapBuf;
    L2MacHeader *l2Header;
    EapolFrame *eapolFrame;
    EAPPacket *eapPacket;  
    uint8_t vendorWFA[] = {0x00,0x37,0x2A};
    uint8_t vendorTypeSimpleConfig[] = {0x00,0x00,0x00,0x01}; /* Simple config */
    int res;
    int length;

    WIFIH_ENTER();
    do
    {
        res = -1;
        wpsSMInfo = (WifiWPSSMInfo *)data;
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        /* get the  received EAP message  */
        eapBuf = wifi_eapb_get_from_list();
        E_CND_BREAK((!eapBuf));
        
        l2Header = (L2MacHeader *)eapBuf->data;
        wifi_eapb_pull(eapBuf, sizeof(L2MacHeader));

        E_CND_BREAK((!wifi_validate_eap_frame(ifaceObject,l2Header)));

        /* see if the packet is EAP packet */
        
        eapolFrame = (EapolFrame *)eapBuf->data;
        wifi_eapb_pull(eapBuf, sizeof(EapolFrame)); 

        if(eapolFrame->packetType != PACKET_TYPE_EAP_PACKET)
        {
            WIFIH_INFO(("Eapol : Invalid packet type [%d]",eapolFrame->packetType));
            break;                
        }

        
        eapPacket = (EAPPacket *)eapBuf->data;
        ifaceObject->wpsSMInfo.wpsSessionInfo.eapIdentifier = eapPacket->identifier;
        wifi_eapb_pull(eapBuf, sizeof(EAPPacket)); 

        res = -1;

        WIFIH_INFO_EXTRA(("EAP Code = [%d] : EAP type = [%d]",eapPacket->code,eapPacket->type));
        switch(eapPacket->code)
        {
            case WIFI_EAP_PACKET_FAILURE:
                /* EAP Failure is sent at the end for both success and failure */
                if(wpsSMInfo->wpsSessionInfo.wpsSessionState == WIFI_WPS_SESSION_SEND_WSC_DONE)
                {
                    /* WPS is successful */
                    res = WPS_EVENT_SUCCESS;
                }
                else
                {
                    /* WPS failed */
                    res = WPS_EVENT_FAILED;
                }
                break;

            case WIFI_EAP_PACKET_REQUEST:
                if(eapPacket->type == WIFI_EAP_PACKET_TYPE_IDENTITY)
                {
                    WIFIH_INFO(("Request / Identity message received"));
                    /* 
                        Request Identity message received.
                        See if wpsSessionState is in WIFI_WPS_SESSION_RECEIVE_EAP_REQ_IDENTITY                         
                    */

                    if(wpsSMInfo->wpsSessionInfo.wpsSessionState == WIFI_WPS_SESSION_RECEIVE_EAP_REQ_IDENTITY)
                    {
                        /* Request Identity message received. We need to send Response Identity message */
                        wpsSMInfo->wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_EAP_RESP_IDENTITY;
                        res = WPS_EVENT_SEND_EAP;
                        break;
                    }

                    
                }
                else if(eapPacket->type == WIFI_EAP_PACKET_TYPE_EXPANDED)
                {
                    /* check if it is WFA message */                   
                    if((!memcmp(eapBuf->data,vendorWFA,sizeof(vendorWFA))) && (!memcmp(eapBuf->data + sizeof(vendorWFA),vendorTypeSimpleConfig,sizeof(vendorTypeSimpleConfig))))
                    {
                        /* store the EAP Id. This id has to be used in the reply message */
                        wpsSMInfo->wpsSessionInfo.eapIdentifier = eapPacket->identifier;
                        
                        length = WIFI_LENGTH_16((eapPacket->length));
                        res = wifi_wps_parse_wfa_msg(ifaceObject,eapBuf->data,length);

                        /* 
                            stora the message for Authenticator. This is required to calculate the 
                            MAC for the next reply message 
                        */
                        eapBuf->dataLength += 23;
                        ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg = eapBuf;
                        eapBuf = NULL;
                    }
                    
                }
                break;

            default:
                res = -1;
                break;
        }

       
    }while(0);

    if(eapBuf)
        wifi_eapb_free(eapBuf);
    WIFIH_EXIT(res);
    return res;
}



/**
*   @brief This function validates the received EAP frame 
*   @param[in] ifaceObject - interface object to which this EAP frame corresponds to
*   @param[in] l2Header - L2 Header of the received EAP frame
*   @return - returns 0 on success, -1 on failure
*/
static int wifi_validate_eap_frame(WifiIfaceObject *ifaceObject, L2MacHeader *l2Header)
{
    uint16_t paeType;
    /* verify the destination address */
    if(memcmp(ifaceObject->ifAddr,l2Header->destAddr,sizeof(XWifiMacAddress)))
    {
        WIFIH_INFO_EXTRA(("dest addr mismatch"));
        /*this packet is not meant for us, ignore it */
        return 0;
    }

     /* verify the source address */
    if(memcmp(ifaceObject->u.ifaceSTA.wpsScanInfo->scanInfo.AP.BSSID,l2Header->srcAddr,sizeof(XWifiMacAddress)))
    {
        WIFIH_INFO_EXTRA(("dest addr mismatch"));
        /*this packet is not meant for us, ignore it */
        return 0;
    }

    

    paeType = GET_UNALIGNED_16(l2Header->paeType[0],l2Header->paeType[1]);
    
    if(paeType  != PAE_PACKET_TYPE)
    {
        WIFIH_INFO_EXTRA(("pae type does not match"));
        return 0; /*pae type does not match */
    }

    return 1;
}


/**
*   @brief This function parses the WFA message. This function is called wifi_wps_eap_process, if the EAP
*          type is WIFI_EAP_PACKET_TYPE_EXPANDED and WFA tag is present
*   @param[in] ifaceObject - interface object to which this packet corresponds to
*   @param[in] data - EAP WFA message
*   @param[in] dataLength - length of the EAP WFA message
*   @return returns 0 on success, -1 on failure
*/
static int wifi_wps_parse_wfa_msg(WifiIfaceObject *ifaceObject,uint8_t *data,int dataLength)
{
    int res;
    uint8_t opCode;
    uint8_t flag;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *elementData;

    WIFIH_ENTER();
    do
    {
        res = -1;
        
        /* skip Vendor Id and Vendor type */
        data += 7;
        dataLength -= 7;
        opCode = *data;
        data++;
        dataLength--;
        
        flag = *data;
        data++;
        dataLength--;

        /* TODO : Need to process opcode and flag fields */
        switch(opCode)
        {
            case WPS_OPCODE_WSC_START:
                /* Received WSC Start message from Registrar. we need to send WPS M1 now */

                WIFIH_INFO(("Received WSC Start"));
                /* initialize the sesssion keys */
                wifi_wps_initialize_session_keys(&ifaceObject->wpsSMInfo);
                
                ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_M1;
                res = WPS_EVENT_SEND_EAP;
                break;

            case WPS_OPCODE_WSC_MSG:                
            {
                /* Received WPS Msg. Parse the message and process it */
                memset(wpsTLVTags,0,sizeof(wpsTLVTags));
                wifi_wps_parse_tlv_tags((char *)data,dataLength, wpsTLVTags);

                /* verify the HMAC first */
                if(!wpsTLVTags[WPS_ELE_AUTHENTICATOR])
                    break;

                /* check the WPS message type */                
                if(wpsTLVTags[WPS_ELE_MSG_TYPE])
                {
                    wpstlvElement = (WifiWPSTLVElement *)wpsTLVTags[WPS_ELE_MSG_TYPE];
                    elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
                    switch(*elementData)
                    {
                        case WPS_MSG_TYPE_M2:
                            res = wifi_process_wps_m2(ifaceObject,wpsTLVTags);
                            break;

                        case WPS_MSG_TYPE_M2D:
                            res = wifi_process_wps_m2d(ifaceObject,wpsTLVTags);
                            break;

                        case WPS_MSG_TYPE_M4:
                            res = wifi_process_wps_m4(ifaceObject,wpsTLVTags);
                            break;

                        case WPS_MSG_TYPE_M6:
                            res = wifi_process_wps_m6(ifaceObject,wpsTLVTags);
                            break;

                        case WPS_MSG_TYPE_M8:
                            res = wifi_process_wps_m8(ifaceObject,wpsTLVTags);
                            break;
                    }


                    wpstlvElement = (WifiWPSTLVElement *)wpsTLVTags[WPS_ELE_AUTHENTICATOR]; 
                
                    if(!wifi_wps_verify_hmac(&ifaceObject->wpsSMInfo,data,dataLength,WIFI_WPS_TLV_DATA_LOC(wpstlvElement)))
                    {
                        #if 0
                        WIFIH_INFO(("Authenticator HMAC mismatch, Send NACK"));
                        res = WPS_EVENT_SEND_EAP;
                        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_NACK;
                        break;
                        #else
                            WIFIH_INFO(("Authenticator HMAC mismatch. Need to send NACK : but ignoring now just for testing"));
                        #endif
                    }
                }
                break;
            }

            default:
                break;
        }
       

    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This funciton verifies the MAC
*/
static int wifi_wps_verify_hmac(WifiWPSSMInfo *wpsSMInfo,uint8_t *recvdMsg, int recvMsgLength, uint8_t *hmac)
{
    uint8_t *sentMsg;
    int sentMsgLength;
    int res;
    uint8_t calculatedHMac[WIFI_SHA256_MAC_LENGTH];
    uint8_t *data;


    WIFIH_ENTER();

    if(!wpsSMInfo->wpsSessionInfo.lastMsg)
    {
        WIFIH_INFO(("wpsSMInfo->wpsSessionInfo.lastMsg[%p]",wpsSMInfo->wpsSessionInfo.lastMsg));
        WIFIH_EXIT(0);
        return 0;
    }
    
    sentMsg = wpsSMInfo->wpsSessionInfo.lastMsg->head;
    
    sentMsgLength = wpsSMInfo->wpsSessionInfo.lastMsg->dataLength - (sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + WFA_VENDOR_INFO);
    
    /* skip the L2 Header, EAPOL Header, EAP Header, EAP Type Expanded to point to the start of the WPS Message */
    sentMsg += sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + WFA_VENDOR_INFO;


    #ifdef WIFI_HELPER_DEBUG
        WIFIH_INFO(("Last Msg Length = [%d]\n : Last Msg : ",sentMsgLength));
        for(res = 0; res < sentMsgLength; res++)
            printf("%x : ",sentMsg[res]);

        printf("\n");
    #endif
    recvMsgLength -= sizeof(WifiWPSTLVElement) - WIFI_WPS_MAC_LENGTH;

    data = malloc(sentMsgLength + recvMsgLength);
    memset(data,0,sentMsgLength + recvMsgLength);
    memcpy(data,sentMsg,sentMsgLength);
    memcpy(data + sentMsgLength, recvdMsg, recvMsgLength);
    
    memset(calculatedHMac,0,sizeof(calculatedHMac));

    /* calculate the MAC using hmac sha 256 */
    res = wifi_hmac_sha256(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.authKey,WIFI_WPS_AUTH_KEY_LEN,data,sentMsgLength + recvMsgLength ,calculatedHMac);

    free(data);
    data = NULL;

    #ifdef WIFI_HELPER_DEBUG_EXTRA
        WIFIH_INFO(("Received Auth is : "));
        for(res = 0; res < WIFI_WPS_MAC_LENGTH; res++)
        {
            printf("%x :",hmac[res]);
        }

        WIFIH_INFO(("Calculated Auth is : "));
        for(res = 0; res < WIFI_WPS_MAC_LENGTH; res++)
        {
            printf("%x :",calculatedHMac[res]);
        }
    #endif
    if(!memcmp(hmac,calculatedHMac,WIFI_WPS_MAC_LENGTH))
    {
        /* MAC matched */
        WIFIH_EXIT(1);
        return 1;
    }

    WIFIH_EXIT(0);
    return 0;
}



/**
*   @brief This function adds the Authenticator to the WPS message stored in the eapBuf parameter
*   @param[in] ifaceObject - interface object to which this WPS message corresponds to
*   @param[in][out] eapBuf - WPS EAP buffer. Authenticator is added at the end of this message buffer
*
*/
static int wifi_wps_add_hmac_auth(WifiIfaceObject *ifaceObject, WifiEAPBuf *eapBuf)
{
    uint8_t *lastMsg;
    int lastMsgLength;
    uint8_t hmac[WIFI_SHA256_MAC_LENGTH];
    uint8_t *data;
    uint8_t *sendMsg;
    int sendMsgLength;
    int res;
    WifiWPSTLVElement *wpstlvElement;

    WIFIH_ENTER();
    
    lastMsg = ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg->head;
    lastMsgLength = ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg->dataLength - (sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + WFA_VENDOR_INFO);

    /* skip the L2 Header, EAPOL Header, EAP Header, EAP Type Expanded to point to the start of the WPS Message */
    lastMsg += sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + WFA_VENDOR_INFO;

    
    sendMsg = eapBuf->head;

    /* skip the L2 Header, EAPOL Header, EAP Header, EAP Type Expanded to point to the start of the WPS Message */
    sendMsg += sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + WFA_VENDOR_INFO;
    sendMsgLength = eapBuf->dataLength - (sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + WFA_VENDOR_INFO);

   
    data = malloc(lastMsgLength + sendMsgLength);

    memset(data,0,lastMsgLength + sendMsgLength);
    memcpy(data,lastMsg,lastMsgLength);
    memcpy(data + lastMsgLength, sendMsg, sendMsgLength);
    
    memset(hmac,0,sizeof(hmac));

    WIFIH_INFO(("Calculating the Authenticator : calling hmac_sha256"));
    /* calculate the Authenticator */
    res = wifi_hmac_sha256(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.authKey,WIFI_WPS_AUTH_KEY_LEN,data,lastMsgLength + sendMsgLength ,hmac);
    WIFIH_INFO(("freeing the data"));
    free(data);
    data = NULL;
    WIFIH_INFO(("hmac_sha_256 returned [%d]",res));
    if(res)
    {
        return -1;
    }

    /* Add the Authenticator WPS element */
    wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_MAC_LENGTH);
    memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_AUTHENTICATOR].eleValue,sizeof(wpstlvElement->elementType));

    /* length of Authenticator data is 8 */
    wpstlvElement->elementLength[0] = (uint8_t)0x00;
    wpstlvElement->elementLength[1] = (uint8_t)WIFI_WPS_MAC_LENGTH;

    data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

    WIFIH_INFO(("Copying the authenticator"));
    /* copy the Authenticator to the WPS message */
    memcpy(data,hmac,WIFI_WPS_MAC_LENGTH);

    WIFIH_EXIT_VOID();
    
    return 0;
}


/**
*   @brief This function parses and process the WPS M2 message.
*          This function mainly extracts the Nonce 2 and PKR (DH Public Key of the Registrar 
*/
static int wifi_process_wps_m2(WifiIfaceObject *ifaceObject,long *wpsTLVTag)
{
    int res;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *elementData;

    WIFIH_ENTER();
    do
    {
        res = -1;
        /* verify the E Nonce */
        if(!wpsTLVTag[WPS_ELE_E_NONCE])
        {
            WIFIH_INFO(("Enrollee Nonce not present in the M2 message. Ignoring the message"));
            break;
        }

        /* compare the E Nonce. Check that the registrar has included the proper E Nonce generated by us */         
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_E_NONCE];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(memcmp(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1,elementData,WIFI_WPS_NONCE_LENGTH))
        {
            WIFIH_INFO(("Enrollee Nonce mismatch"));
            break;
        }

        /*copy the Registrar Nonce (N2) */
        if(!wpsTLVTag[WPS_ELE_R_NONCE])
        {
            WIFIH_INFO(("Registrar Nonce not present in the M2 message. Ignoring the message"));
            break;
        }

        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_R_NONCE];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        memcpy(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rNonce_N2,elementData, WIFI_WPS_NONCE_LENGTH);

        /* copy the Public key of Registrar (PK_R) */
        
        if(!wpsTLVTag[WPS_ELE_PUBLIC_KEY])
        {
          WIFIH_INFO(("Registrar Public Key not present in the M2 message. Ignoring the message"));
          break;
        }

        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_PUBLIC_KEY];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.dhPK_R,elementData,WIFI_WPS_DH_G5_LENGTH);

        /* derive the DH secret key */
        wifi_wps_derive_dh_secret_key(&ifaceObject->wpsSMInfo);

        /* derive KDF */        
        wifi_wps_derive_kdf(ifaceObject);

        /* derive EHash */
        wifi_wps_derive_ehash(&ifaceObject->wpsSMInfo);

        /* Need to send WPS M3 message */
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_M3;
        res = WPS_EVENT_SEND_EAP;
    }while(0);

    WIFIH_EXIT(res);
    return res;
}



/**
*   @brief This function processes the WPS Message M2D. This function sends an ACK to the Registrar
*          
*/
static int wifi_process_wps_m2d(WifiIfaceObject *ifaceObject,long *wpsTLVTag)
{
    int res = WPS_EVENT_SEND_EAP;

    WIFIH_ENTER();
    /* send ACK to the registrar */
    ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_ACK;

    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function processes the WPS Message 4 
*/

static int wifi_process_wps_m4(WifiIfaceObject *ifaceObject,long *wpsTLVTag)
{
    int res;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *elementData;
    uint8_t *decryptedData = NULL;
    int decryptLength;
    uint8_t mac[WIFI_SHA256_MAC_LENGTH];

    WIFIH_ENTER();
    do
    {
        res = WPS_EVENT_SEND_EAP;        
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_NACK;

        
        /* verify the E Nonce */
        if(!wpsTLVTag[WPS_ELE_E_NONCE])
        {
            WIFIH_INFO(("Enrollee Nonce not present in the M2 message. Sending NACK"));
            break;
        }

                
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_E_NONCE];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(memcmp(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1,elementData,WIFI_WPS_NONCE_LENGTH))
        {
            WIFIH_INFO(("Enrollee Nonce mismatch : Sending NACK"));
            break;
        }

        /* Copy the R Hash1 and R Hash 2 */
        if(!wpsTLVTag[WPS_ELE_R_HASH1])
        {
            WIFIH_INFO(("R Hash1 not present in the M4 message. Sending NACK"));
            break;
        }

        if(!wpsTLVTag[WPS_ELE_R_HASH2])
        {
            WIFIH_INFO(("R Hash2 not present in the M4 message. Sending NACK"));
            break;
        }

        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_R_HASH1];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);       
        memcpy(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rHash1,elementData,WIFI_WPS_HASH_LEN);

        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_R_HASH2];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);       
        memcpy(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rHash2,elementData,WIFI_WPS_HASH_LEN);

        /* decrypt the encrypted data and extract the R-S1 */
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_ENCRYPTED_SETTINGS];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);     

        decryptedData = NULL;
        decryptLength = wifi_wps_decrpt(&ifaceObject->wpsSMInfo,elementData,WIFI_LENGTH_16((wpstlvElement->elementLength)),&decryptedData);
        E_CND_BREAK((!decryptLength));

        memset(wpsTLVTag,0,sizeof(wpsTLVTag));
        wifi_wps_parse_tlv_tags((char *)decryptedData,decryptLength, wpsTLVTag);

        if(!wpsTLVTag[WPS_ELE_KEY_WRAP_AUTH])
        {
            WIFIH_INFO(("Key Wrap Auth not present in the M4 message. Sending NACK"));
            break;
        }
        
        /* verify Key Wrap Authenticator */
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_KEY_WRAP_AUTH];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        
        wifi_hmac_sha256(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.authKey, WIFI_WPS_AUTH_KEY_LEN, decryptedData,decryptLength - 4- WIFI_WPS_KWA_LENGTH, mac);

        if(memcmp(mac,elementData,WIFI_WPS_KWA_LENGTH))
        {
            WIFIH_INFO(("Invalid Key Wrap Authenticator, Sending NACK"));
            break;
        }

        /* extract R-S1 */
        if(!wpsTLVTag[WPS_ELE_R_S_NONCE1])
        {
            WIFIH_INFO(("R-S1 not present in the M4 message. Sending NACK"));
            break;
        }

        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_R_S_NONCE1];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(WIFI_LENGTH_16((wpstlvElement->elementLength)) != WIFI_WPS_NONCE_LENGTH)
        {
            WIFIH_INFO(("Invalid R-S1 Length : [%d]",WIFI_LENGTH_16((wpstlvElement->elementLength))));
            break;
        }
        
        memcpy(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.R_S1,elementData,WIFI_WPS_NONCE_LENGTH);


        /* Calculate R-Hash1 and veriy with the received R-Hash1 from Registrar */
        res = wifi_wps_validate_rhash(&ifaceObject->wpsSMInfo,1);

        if(res == -1)
        {
            WIFIH_INFO(("R-Hash1 validation failed : Sending NACK"));
            res = WPS_EVENT_SEND_EAP;
            break;            
        }
        
        /* Now we are good to send M5 */
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_M5; 
        res = WPS_EVENT_SEND_EAP;
        
    }while(0);

    if(decryptedData)
        free(decryptedData);
    
    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function processes the WPS Message 6 
*/

static int wifi_process_wps_m6(WifiIfaceObject *ifaceObject,long *wpsTLVTag)
{
    int res;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *elementData;
    uint8_t *decryptedData = NULL;
    int decryptLength;
    uint8_t mac[WIFI_SHA256_MAC_LENGTH];

    WIFIH_ENTER();
    do
    {
        res = WPS_EVENT_SEND_EAP;        
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_NACK;

        
        /* verify the E Nonce */
        if(!wpsTLVTag[WPS_ELE_E_NONCE])
        {
            WIFIH_INFO(("Enrollee Nonce not present in the M2 message. Sending NACK"));
            break;
        }

                
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_E_NONCE];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(memcmp(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1,elementData,WIFI_WPS_NONCE_LENGTH))
        {
            WIFIH_INFO(("Enrollee Nonce mismatch : Sending NACK"));
            break;
        }

         /* decrypt the encrypted data and extract the R-S2 */
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_ENCRYPTED_SETTINGS];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);     

        decryptedData = NULL;
        decryptLength = wifi_wps_decrpt(&ifaceObject->wpsSMInfo,elementData,WIFI_LENGTH_16((wpstlvElement->elementLength)),&decryptedData);
        E_CND_BREAK((!decryptLength));

        memset(wpsTLVTag,0,sizeof(wpsTLVTag));
        wifi_wps_parse_tlv_tags((char *)decryptedData,decryptLength, wpsTLVTag);

        if(!wpsTLVTag[WPS_ELE_KEY_WRAP_AUTH])
        {
            WIFIH_INFO(("Key Wrap Auth not present in the M6 message. Sending NACK"));
            break;
        }
        
        /* verify Key Wrap Authenticator */
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_KEY_WRAP_AUTH];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        
        wifi_hmac_sha256(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.authKey, WIFI_WPS_AUTH_KEY_LEN, decryptedData,decryptLength - 4- WIFI_WPS_KWA_LENGTH, mac);

        if(memcmp(mac,elementData,WIFI_WPS_KWA_LENGTH))
        {
            WIFIH_INFO(("Invalid Key Wrap Authenticator, Sending NACK"));
            break;
        }

        /* extract R-S2 */
        if(!wpsTLVTag[WPS_ELE_R_S_NONCE2])
        {
            WIFIH_INFO(("R-S1 not present in the M4 message. Sending NACK"));
            break;
        }

        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_R_S_NONCE2];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(WIFI_LENGTH_16((wpstlvElement->elementLength)) != WIFI_WPS_NONCE_LENGTH)
        {
            WIFIH_INFO(("Invalid R-S1 Length : [%d]",WIFI_LENGTH_16((wpstlvElement->elementLength))));
            break;
        }
        
        memcpy(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.R_S2,elementData,WIFI_WPS_NONCE_LENGTH);

        /* Calculate R-Hash2 and veriy with the received R-Hash2 from Registrar */
        res = wifi_wps_validate_rhash(&ifaceObject->wpsSMInfo,0);

        if(res == -1)
        {
            WIFIH_INFO(("R-Hash2 validation failed : Sending NACK"));
            res = WPS_EVENT_SEND_EAP;
            break;            
        }

        /* Now we are good to send M7 */
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_M7;  
        res = WPS_EVENT_SEND_EAP;
    }while(0);

    if(decryptedData)
        free(decryptedData);
    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function process the WPS Message 8 and extracts the credentials of the Access point.
*          This credentials are retrieved by the client using the function xwifi_wps_get_credentials
*          and used by the client to connect to the Access point
*/
static int wifi_process_wps_m8(WifiIfaceObject *ifaceObject,long *wpsTLVTag)
{
    int res;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *elementData;
    uint8_t *decryptedData = NULL;
    int decryptLength;
    uint8_t mac[WIFI_SHA256_MAC_LENGTH];
    
    WIFIH_ENTER();

    do
    {
        res = WPS_EVENT_SEND_EAP;        
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_NACK;

        
        /* verify the E Nonce */
        if(!wpsTLVTag[WPS_ELE_E_NONCE])
        {
            WIFIH_INFO(("Enrollee Nonce not present in the M2 message. Sending NACK"));
            break;
        }

                
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_E_NONCE];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(memcmp(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1,elementData,WIFI_WPS_NONCE_LENGTH))
        {
            WIFIH_INFO(("Enrollee Nonce mismatch : Sending NACK"));
            break;
        }

         /* decrypt the encrypted data */
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_ENCRYPTED_SETTINGS];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);     

        decryptedData = NULL;
        decryptLength = wifi_wps_decrpt(&ifaceObject->wpsSMInfo,elementData,WIFI_LENGTH_16((wpstlvElement->elementLength)),&decryptedData);
        E_CND_BREAK((!decryptLength));

        memset(wpsTLVTag,0,sizeof(wpsTLVTag));
        wifi_wps_parse_tlv_tags((char *)decryptedData,decryptLength, wpsTLVTag);

        if(!wpsTLVTag[WPS_ELE_KEY_WRAP_AUTH])
        {
            WIFIH_INFO(("Key Wrap Auth not present in the M8 message. Sending NACK"));
            break;
        }
        
        /* verify Key Wrap Authenticator */
        wpstlvElement = (WifiWPSTLVElement *)wpsTLVTag[WPS_ELE_KEY_WRAP_AUTH];
        elementData = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        
        wifi_hmac_sha256(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.authKey, WIFI_WPS_AUTH_KEY_LEN, decryptedData,decryptLength - 4- WIFI_WPS_KWA_LENGTH, mac);

        if(memcmp(mac,elementData,WIFI_WPS_KWA_LENGTH))
        {
            WIFIH_INFO(("Invalid Key Wrap Authenticator, Sending NACK"));
            break;
        }

        /* */
        ifaceObject->wpsSMInfo.bCred = false;

        /* parse and extract the credentials */
        wifi_wps_parse_cred_tags(&ifaceObject->wpsSMInfo,(char *)decryptedData,decryptLength);
        
        if(!ifaceObject->wpsSMInfo.bCred)
        {
            WIFIH_INFO(("Error : Did not receive the Credentials from the Registrar in the M8 : Sending NACK"));
            break;
        }

        /* Received the credentials. Need to send WSC_Done */
        ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState = WIFI_WPS_SESSION_SEND_WSC_DONE;
        res = WPS_EVENT_SEND_EAP;
        
    }while(0);

    if(decryptedData)
        free(decryptedData);
    
    WIFIH_EXIT((ifaceObject->wpsSMInfo.wpsSessionInfo.wpsSessionState));
    return res;
}


/**
*   @brief This function initializes the WPS session keys
*/
static int wifi_wps_initialize_session_keys(WifiWPSSMInfo *wpsSMInfo)
{
    int res;
    WifiDHData dhPrivateKey;
    WifiDHData dhGenerator;
    WifiDHData dhPublicKey;
    uint8_t wpsdhGenerator[1] = {0x02};
    
    memset(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.wpsKeysBuffer,0,sizeof(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.wpsKeysBuffer));

    dhPrivateKey.data = wpsSMInfo->wpsSessionInfo.wpsKeysInfo.dhSharedKey;
    dhPrivateKey.length = WIFI_WPS_DH_G5_LENGTH;
    
    /* generate the Diffie Hellman Private key for the Enrollee */
    wifi_dh_generate_private_key(&dhPrivateKey);

    dhPublicKey.data = wpsSMInfo->wpsSessionInfo.wpsKeysInfo.dhPK_E;
    dhPublicKey.length = WIFI_WPS_DH_G5_LENGTH;

    dhGenerator.data = wpsdhGenerator;
    dhGenerator.length = 1;

    /* generate Enrollee Public Key */
    res = wifi_dh_generate_dh_key(5,&dhPrivateKey,&dhGenerator,&dhPublicKey);

    if(res == -1)
        return res;

    /* generate Enrollee Nonce (N1) */
    wifi_get_dev_urandom(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.eNonce_N1,WIFI_WPS_NONCE_LENGTH);

    return 0;
      
}


/**
*   @brief This function derives the Diffi Helman Secret key using the Public Key of the Registrar and the 
*          private key of the Enrolle 
*/
static int wifi_wps_derive_dh_secret_key(WifiWPSSMInfo *wpsSMInfo)
{
    WifiDHData dhPrivateKey;
    WifiDHData dhGenerator;
    WifiDHData dhSecretKey;
    int res;
    uint8_t secretKey[WIFI_WPS_DH_G5_LENGTH];

    WIFIH_ENTER();
    do
    {
        dhPrivateKey.data = wpsSMInfo->wpsSessionInfo.wpsKeysInfo.dhSharedKey;
        dhPrivateKey.length = WIFI_WPS_DH_G5_LENGTH;

        /* generator will be the Public Key of the Registrar */
        dhGenerator.data = wpsSMInfo->wpsSessionInfo.wpsKeysInfo.dhPK_R;
        dhGenerator.length = WIFI_WPS_DH_G5_LENGTH;

        /* public key will be the Enrollee's Public Key */
        memset(secretKey,0,WIFI_WPS_DH_G5_LENGTH);
        dhSecretKey.data = secretKey;
        dhSecretKey.length = WIFI_WPS_DH_G5_LENGTH;
        
        res = wifi_dh_generate_dh_key(5,&dhPrivateKey,&dhGenerator, &dhSecretKey);
        E_CND_BREAK((res));

        /* derive the DHKey. DHKey is SHA-256(Secret Key) */
        wifi_sha_256(secretKey,WIFI_WPS_DH_G5_LENGTH,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.wpsDHKey);
        res = 0;
    }while(0);

    WIFIH_EXIT(res);
    return res;
}



/**
*   @brief This function derives the Key Derivation function (KDF) key.
*          Please see the WPS specification document for more information on this 
*/
static int wifi_wps_derive_kdf(WifiIfaceObject *ifaceObject)
{
    uint8_t kdk[WIFI_WPS_KDK_LEN];
    uint8_t buffer[WIFI_WPS_NONCE_LENGTH + sizeof(XWifiMacAddress) + WIFI_WPS_NONCE_LENGTH];
    int iterations;
    uint32_t kdfLength;
    int i;    
    char *kdfLabel = "Wi-Fi Easy and Secure Key Derivation";
    int kdfInputLength;
    uint8_t *ptr;
    uint8_t mac[WIFI_SHA256_MAC_LENGTH];
    const uint8_t *addr[4];
    size_t len[4];
    uint8_t szIndex[4];
    uint8_t szBits[4];
    
    memset(buffer,0,sizeof(buffer));
    /* copy N1 */
    memcpy(buffer,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1, WIFI_WPS_NONCE_LENGTH);
    memcpy(buffer + WIFI_WPS_NONCE_LENGTH,ifaceObject->ifAddr,sizeof(XWifiMacAddress));
    memcpy(buffer + WIFI_WPS_NONCE_LENGTH + sizeof(XWifiMacAddress),ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rNonce_N2,WIFI_WPS_NONCE_LENGTH);
    
    /* KDK is HMAC-SHA-256_DHKey(N1 || EnrolleeMAC || N2) */
    wifi_hmac_sha256(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.wpsDHKey,WIFI_WPS_DHKEY_LEN,buffer,sizeof(buffer),kdk);

    /* Now derive kdf . kdf is */
    kdfLength = WIFI_WPS_AUTH_KEY_LEN + WIFI_WPS_KWK_LEN + WIFI_WPS_EMSK_LEN;
    iterations = (kdfLength + WIFI_SHA256_MAC_LENGTH -1) / WIFI_SHA256_MAC_LENGTH;

    kdfInputLength = 8 + strlen(kdfLabel);
       
    ptr = szBits;
    WIFI_PUT_BE32((ptr),(kdfLength * 8));
    
    addr[0] = szIndex;
    len[0] = 4;

    addr[1] = NULL;
    len[1] = 0;

    addr[2] = (uint8_t *)kdfLabel;
    len[2] = (size_t) strlen(kdfLabel);

    addr[3] = szBits;
    len[3] = 4;
    
    memset(mac,0,sizeof(mac));
    ptr = ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.authKey;
    for(i = 1; i <= iterations; i++)
    {
        WIFI_PUT_BE32(szIndex,i);
        
        #define HASH_METHOD_SHA256      3
        if(wifi_hmac(kdk,WIFI_WPS_KDK_LEN,4,addr,len,mac,HASH_METHOD_SHA256))
            return -1;
        
        if(i < iterations)
        {
            memcpy(ptr,mac,WIFI_SHA256_MAC_LENGTH);
            ptr += WIFI_SHA256_MAC_LENGTH;
            kdfLength -= WIFI_SHA256_MAC_LENGTH;
        }
        else
        {
            memcpy(ptr,mac,kdfLength);
        }
        
    }

    
    return 0;
}



/**
*   @brief This function derives the E Hash1 and E Hash2 which will be used in the WPS messages M3 to M7 
*/
static int wifi_wps_derive_ehash(WifiWPSSMInfo *wpsSMInfo)
{
    int res;
    uint8_t mac[WIFI_SHA256_MAC_LENGTH];
    uint8_t *devPwd;
    int len;
    uint8_t *buffer;
    do
    {
        WIFIH_ENTER();
        
        res = -1;

        /* first generate E-S1 */
        wifi_get_dev_urandom(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.E_S1,WIFI_WPS_NONCE_LENGTH);

        /* generate E-S2 */
        wifi_get_dev_urandom(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.E_S2,WIFI_WPS_NONCE_LENGTH);

        /* 
            generate PSK1 
            PSK1 = first 128 bits of HMAC[AuthKey](1st half of device password)
        */


        devPwd = wpsSMInfo->u.registerInfo.devicePwd;
        len = (wpsSMInfo->u.registerInfo.devicePwdLength + 1) / 2;

        memset(mac,0,sizeof(mac));

        
        switch(wpsSMInfo->u.registerInfo.devicePwdType)
        {
            case XWIFI_WPS_PIN_TYPE_DEFAULT:
                break;

            case XWIFI_WPS_PIN_TYPE_USER_SPECIFIED:
                break;

            case XWIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED:
                break;

            case XWIFI_WPS_PIN_TYPE_REKEY:
                break;

            case XWIFI_WPS_PIN_TYPE_PUSH_BUTTON:
                /* PIN TYPE PBC: Setting devPwd TO '0'*/
                WIFIH_INFO(("PIN TYPE PBC: Setting devPwd"));
                memset(devPwd,'0',XWIFI_WPS_MAX_DEVICE_PWD_LENGTH);
                len = 4;
                break;

            case XWIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED:
                break;
        }


        wifi_hmac_sha256(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.authKey, WIFI_WPS_AUTH_KEY_LEN,devPwd,len,mac);                        
        memcpy(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.psk1,mac,WIFI_WPS_PSK_LEN);

        devPwd += len;

        wifi_hmac_sha256(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.authKey, WIFI_WPS_AUTH_KEY_LEN,devPwd,len,mac);                        
        memcpy(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.psk2,mac,WIFI_WPS_PSK_LEN);

        /* generate E-HASH1 */
        len = WIFI_WPS_NONCE_LENGTH + WIFI_WPS_PSK_LEN + WIFI_WPS_DH_G5_LENGTH + WIFI_WPS_DH_G5_LENGTH;
        buffer = malloc(len);
        E_CND_BREAK((!buffer));

        memset(buffer,0,len);

        /* copy E-S1 */
        memcpy(buffer,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.E_S1,WIFI_WPS_NONCE_LENGTH);

        /* copy PSK1 */
        memcpy(buffer + WIFI_WPS_NONCE_LENGTH,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.psk1,WIFI_WPS_PSK_LEN);

        /*copy PK-E and PK-R */
        memcpy(buffer + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_PSK_LEN,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.dhPK_E,WIFI_WPS_DH_G5_LENGTH * 2);

        /* 
            Generate E-HASH1 -> E-HASH1 = HMAC[AuthKey](E-S1 || PSK1 || PK-E || PK-R)
        */
        wifi_hmac_sha256(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.authKey,WIFI_WPS_AUTH_KEY_LEN,buffer, len, wpsSMInfo->wpsSessionInfo.wpsKeysInfo.eHash1);

        /* 
            Generate E-HASH2 -> E-HASH1 = HMAC[AuthKey](E-S2 || PSK2 || PK-E || PK-R)
        */

          /* copy E-S2 */
        memcpy(buffer,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.E_S2,WIFI_WPS_NONCE_LENGTH);

        /* copy PSK2 */
        memcpy(buffer + WIFI_WPS_NONCE_LENGTH,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.psk2,WIFI_WPS_PSK_LEN);
        wifi_hmac_sha256(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.authKey,WIFI_WPS_AUTH_KEY_LEN,buffer, len, wpsSMInfo->wpsSessionInfo.wpsKeysInfo.eHash2);

        free(buffer);
        res = 0;
    }while(0);

    return res;
}


/**
*   @brief This function validates the Registrar Hash (1 or 2) by calculating the RHash(1/2) and comparing it with the
*          received one 
*   @param[in] wpsSMInfo - WPS state machine information object of the Wifi interface
*   @param[in[ rs1 - If rs1 is 1, then RHash1 is validated, else RHash2 will be validated
*/
static int wifi_wps_validate_rhash(WifiWPSSMInfo *wpsSMInfo,int rs1)
{
    int res;
    uint8_t rhash[WIFI_WPS_HASH_LEN];
    int len;
    uint8_t *buffer;
    uint8_t *recvdRHash;

    do
    {
        res = -1;

        /* generate R-HASH1 */
        
        len = WIFI_WPS_NONCE_LENGTH + WIFI_WPS_PSK_LEN + WIFI_WPS_DH_G5_LENGTH + WIFI_WPS_DH_G5_LENGTH;
        buffer = malloc(len);
        E_CND_BREAK((!buffer));

        memset(buffer,0,len);

        if(rs1)
        {
            /* copy R-S1 */
            memcpy(buffer,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.R_S1,WIFI_WPS_NONCE_LENGTH);

            /* copy PSK1 */
            memcpy(buffer + WIFI_WPS_NONCE_LENGTH,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.psk1,WIFI_WPS_PSK_LEN);

            recvdRHash = wpsSMInfo->wpsSessionInfo.wpsKeysInfo.rHash1;
        }
        else
        {
             /* copy R-S2 */
            memcpy(buffer,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.R_S1,WIFI_WPS_NONCE_LENGTH);
            
            /* copy PSK2 */
            memcpy(buffer + WIFI_WPS_NONCE_LENGTH,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.psk2,WIFI_WPS_PSK_LEN);

            recvdRHash = wpsSMInfo->wpsSessionInfo.wpsKeysInfo.rHash2;
        }
        /*copy PK-E and PK-R */
        memcpy(buffer + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_PSK_LEN,wpsSMInfo->wpsSessionInfo.wpsKeysInfo.dhPK_E,WIFI_WPS_DH_G5_LENGTH * 2);

        /* 
            Generate R-HASH -> E-HASH1 = HMAC[AuthKey](R-S(1/2) || PSK(1/2) || PK-E || PK-R)
        */
        wifi_hmac_sha256(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.authKey,WIFI_WPS_AUTH_KEY_LEN,buffer, len, rhash);

        /* compare calculated RHash with the received one */
        if(memcmp(rhash,recvdRHash,WIFI_WPS_HASH_LEN))
        {
            WIFIH_INFO(("R HASH mismatch"));
           // break;
        }
        
        res = 0;
        break;
         
    }while(0);
    return res;
}



/**
*   @brief This function decrypts the encrypted data received in the WPS message M6 and M8
*/
static int wifi_wps_decrpt(WifiWPSSMInfo *wpsSMInfo,uint8_t *encryptedData, int encryptedLen, uint8_t **decrypt)
{
    uint8_t *decryptBuffer;
    int decryptLength;
    int aesBlockLength = WIFI_AES_BLOCK_SIZE;
    int res;
    int index;
    uint8_t pad;
    
    do
    {       
        decryptLength = 0;
       
        E_CND_BREAK((!decrypt));
        
        E_CND_BREAK((!encryptedData));
        if(encryptedLen < aesBlockLength * 2 || encryptedLen % aesBlockLength)
        {
            WIFIH_INFO(("Invalid encryptedData and length"));
            break;
        }

        decryptBuffer = *decrypt;
        decryptLength = encryptedLen - aesBlockLength;
        decryptBuffer = malloc(decryptLength);
        memcpy(decryptBuffer,encryptedData + aesBlockLength ,encryptedLen - aesBlockLength);

        res = wifi_aes_128_cbc_decrypt(wpsSMInfo->wpsSessionInfo.wpsKeysInfo.keyWrapKey,encryptedData,decryptBuffer,decryptLength);
        if(res)
        {
            free(decryptBuffer);
            decryptLength = 0;
            break;
        }

        
        /* verify the pad */
        pad = decryptBuffer[decryptLength - 1];

                
        if(pad > decryptLength)
        {
            WIFIH_INFO(("Invalid PKCS#5 v2.0 pad value"));
            free(decryptBuffer);
            decryptLength = 0;
            break;
            
        }
        index = decryptLength - pad;

        for(; index < decryptLength; index++)
        {
            if(decryptBuffer[index] != pad)
            {
                WIFIH_INFO(("Invalid PKCS#5 v2.0 pad string"));
                free(decryptBuffer);
                decryptLength = 0;
                return 0;
            }
        }

        decryptLength = decryptLength - pad;

        *decrypt = decryptBuffer;
    }while(0);

    WIFIH_EXIT(decryptLength);
    return decryptLength;
}



/**
*   @brief This function parses the credentials received in the WPS M8 
*/
static void wifi_wps_parse_cred_tags(WifiWPSSMInfo *wpsSMInfo,const char *msg, int length)
{
    int msgIndex;
    WifiWPSTLVElement *tlvElement;

    WIFIH_ENTER();
    
    msgIndex = 0;

    tlvElement = (WifiWPSTLVElement *)(msg);
    while((char *)tlvElement < (msg + length))
    {
        if(!memcmp(tlvElement->elementType,"\x10\x0E",WPS_TLV_TAG_VALUE_LENGTH))
        {           
            wifi_wps_process_cred(wpsSMInfo,tlvElement);
            
        }

        tlvElement = WIFI_WPS_TLV_NEXT_TAG(tlvElement);        
    }

    WIFIH_EXIT_VOID();
}


/**
*   @brief This funciton processes the WPS credential element. wifi_wps_parse_cred_tags calls this function
*          for every credential tag present
*/
static int wifi_wps_process_cred(WifiWPSSMInfo *wpsSMInfo, WifiWPSTLVElement *credElement)
{
    uint8_t *data;
    WifiWPSTLVElement *tlvElement;
    long tlvTags[WPS_ELE_MAX];
    int length;
    int res;
    uint8_t shared = 0;
    int keyIndex;
    WifiIfaceObject *ifaceObject;
    uint8_t bUpdateBSSID = 0;

    WIFIH_ENTER();
    do
    {
      
        data = WIFI_WPS_TLV_DATA_LOC(credElement);
        memset(tlvTags,0,sizeof(tlvTags));
        wifi_wps_parse_tlv_tags((char *)data,WIFI_WPS_TLV_LENGTH((credElement->elementLength)),tlvTags);

        res = -1;
         /* copy the SSID */
        if(!tlvTags[WPS_ELE_SSID])
        {
            WIFIH_INFO(("SSID Element not found in Credential Element"));
            break;
        }
        
        tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_SSID];
        data = WIFI_WPS_TLV_DATA_LOC(tlvElement);
        length = WIFI_WPS_TLV_LENGTH((tlvElement->elementLength));

        memset(wpsSMInfo->wpsCredentials.AP.SSID,0,sizeof(XWifiSSID));

        if(length > sizeof(XWifiSSID))
            length = sizeof(XWifiSSID);
        memcpy(wpsSMInfo->wpsCredentials.AP.SSID,data,length);        
        WIFIH_INFO(("WPS Credentials SSID[%s]", wpsSMInfo->wpsCredentials.AP.SSID));

        /* copy the MAC */
        if(!tlvTags[WPS_ELE_MAC_ADDRESS])
        {
            WIFIH_INFO(("MAC Element not found in Credential Element"));
            break;
        }

        tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_MAC_ADDRESS];
        data = WIFI_WPS_TLV_DATA_LOC(tlvElement);
        length = WIFI_WPS_TLV_LENGTH((tlvElement->elementLength));

        memset(wpsSMInfo->wpsCredentials.AP.BSSID,0,sizeof(XWifiMacAddress));

        if(length > sizeof(XWifiMacAddress))
            length = sizeof(XWifiMacAddress);
        /* check if the wifi interface is present in the wifi interface list or not */ 
        ifaceObject = getWifiInterfaceObject(wpsSMInfo->ifName);
        if(!ifaceObject)
        {
            WIFIH_INFO(("ifaceObject is NULL"));
            break;
        }
        
        /*
         * Faced problem with NETGEAR N900 dual band router (Model: WNDR4500).
         *
         * Analysis findings:
         *  Router sends current WiFi infterface BSSID instead of AP BSSID during WPS message M8 credential packet. 
         *  Due to this reason, wrong BSSID associated with NETGEAR SSID. So this issue seem to be a router problem.
         *
         * Solution:
         *  Call the function getWifiConnectedAPInfo(), since we would have associated with the AP to carry out the WPS process.
		 *  This function would be give us the BSSID of the AP
         * 
         */
        if(memcmp(ifaceObject->ifAddr,data,sizeof(XWifiMacAddress)))
        {
            memcpy(wpsSMInfo->wpsCredentials.AP.BSSID,data,length);
        	WIFIH_INFO(("WPS Credentials BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",
                        wpsSMInfo->wpsCredentials.AP.BSSID[0],wpsSMInfo->wpsCredentials.AP.BSSID[1],
                        wpsSMInfo->wpsCredentials.AP.BSSID[2],wpsSMInfo->wpsCredentials.AP.BSSID[3],
                        wpsSMInfo->wpsCredentials.AP.BSSID[4],wpsSMInfo->wpsCredentials.AP.BSSID[5]));
        }
        else
        {
            WIFIH_INFO(("iface MAC[%02X:%02X:%02X:%02X:%02X:%02X] sent instead of AP MAC!!!",
        	            data[0],data[1],data[2],data[3],data[4],data[5]));

        	bUpdateBSSID = 1;       	
        }

        /* get the Authentication type */
        if(!tlvTags[WPS_ELE_AUTH_TYPE])
        {
            WIFIH_INFO(("Auth Type Element not found in Credential Element"));
            break;
        }

        tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_AUTH_TYPE];
        data = WIFI_WPS_TLV_DATA_LOC(tlvElement);

        data++; /* skip the first byte as it will be always zero. data will be in Big endian format*/
        switch(*data)
        {
            case 0x0001:
                /* open */
                WIFIH_INFO(("Auth Type Open"));
                shared = 0;
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_NONE;
                break;
           
            case 0x0002:
                /* WPA PSK */
                WIFIH_INFO(("Auth Type : WPA PSK"));
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_WPA;
                break;

            case 0x0004:
                /* Shared */
                WIFIH_INFO(("Auth Type : Shared"));
                shared = 1;
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_WEP64;
                break;

            case 0x0008:
                WIFIH_INFO(("Auth Type : WPA"));
                /* WPA */                
            case 0x0010:
                /* WPA2 */
                WIFIH_INFO(("Auth Type : WPA2"));
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_UNSUPPORTED;
                break;

            case 0x0020:
                /* WPA2 Shared */
                WIFIH_INFO(("Auth Type : WPA2 Shared"));
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_WPA2;
                break;

            default:
                break;
        }
    
        /* Retrieving right router BSSID from the scan info list based on SSID and encrytion type */
        if(bUpdateBSSID)
        {            
			/* 
                there could be problem with this approach. Calling getWifiScanInfoFromSSID to get the BSSID is not the right approach 
                particulary if we have multiple SSIDs with the same name in the scan list 
            */
            #if 0
            XWifiScanInfo    *scanInfo;
        	scanInfo = getWifiScanInfoFromSSID(wpsSMInfo->ifName, wpsSMInfo->wpsCredentials.AP.SSID,
        	                                    wpsSMInfo->wpsCredentials.connectionKey.encryptionType,NULL);
            if(scanInfo)
            {
                WIFIH_INFO(("ScanInfo Object [%p] found : SSID = [%s]",scanInfo,scanInfo->AP.SSID));
                memcpy(wpsSMInfo->wpsCredentials.AP.BSSID,scanInfo->AP.BSSID,sizeof(XWifiMacAddress));

            	WIFIH_INFO(("WPS ScanInfo Object BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",
                            wpsSMInfo->wpsCredentials.AP.BSSID[0],wpsSMInfo->wpsCredentials.AP.BSSID[1],
                            wpsSMInfo->wpsCredentials.AP.BSSID[2],wpsSMInfo->wpsCredentials.AP.BSSID[3],
                            wpsSMInfo->wpsCredentials.AP.BSSID[4],wpsSMInfo->wpsCredentials.AP.BSSID[5]));
            }
            else
            {
                WIFIH_INFO(("ScanInfo Object not found : SSID = [%s]",wpsSMInfo->wpsCredentials.AP.SSID));
            }
			#else
            WifiConnectedAPData *connectedAP;
			/*
	            call the function getWifiConnectedAPInfo to get the BSSID of the AP
			*/
            connectedAP = getWifiConnectedAPInfo(wpsSMInfo->ifName);
            if(connectedAP)
            {
                if(connectedAP->connectedAPInfo)
                {
                    memcpy(wpsSMInfo->wpsCredentials.AP.BSSID,connectedAP->connectedAPInfo->AP.BSSID,sizeof(XWifiMacAddress));

        	        WIFIH_INFO(("WPS ScanInfo Object BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",
                        wpsSMInfo->wpsCredentials.AP.BSSID[0],wpsSMInfo->wpsCredentials.AP.BSSID[1],
                        wpsSMInfo->wpsCredentials.AP.BSSID[2],wpsSMInfo->wpsCredentials.AP.BSSID[3],
                        wpsSMInfo->wpsCredentials.AP.BSSID[4],wpsSMInfo->wpsCredentials.AP.BSSID[5]));
                }
                else
                {
                     /* this should not happen */
                    WIFIH_INFO(("connectedAP->connectedAPInfo is NULL... Error...."));
                }
            }
            else
            {
                /* this should not happen */
                WIFIH_INFO(("getWifiConnectedAPInfo returned NULL... Error...."));
            }
			#endif
        }

        /* get the encryption type */
        if(!tlvTags[WPS_ELE_ENC_TYPE])
        {
            WIFIH_INFO(("Encryption Type Element not found in Credential Element"));
            break;
        }
        
        tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_ENC_TYPE];
        data = WIFI_WPS_TLV_DATA_LOC(tlvElement);

        data++; /* skip the first byte as it will be always zero. data will be in Big endian format*/
        switch(*data)
        {
            case 0x0001:
                /* None */
                WIFIH_INFO_EXTRA(("Encr Type : None"));
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_NONE;
                break;

            case 0x0002:
                /* WEP */
                WIFIH_INFO_EXTRA(("Encr Type : WEP"));
                wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_WEP64;
                break;
                
            case 0x0004:
                /* TKIP */
                WIFIH_INFO_EXTRA(("Encr Type : TKIP"));
                break;

            case 0x0008:
                /* AES */
                WIFIH_INFO_EXTRA(("Encr Type : AES"));
                break;
        }

        /* get the network key index. This element is optional */
        keyIndex = 0;
        if(tlvTags[WPS_ELE_NETWORK_KEY_IDX])
        {
            tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_NETWORK_KEY_IDX];
            data = WIFI_WPS_TLV_DATA_LOC(tlvElement);

            keyIndex = *data;
        }

        /* get the network key */
        if(!tlvTags[WPS_ELE_NETWORK_KEY])
        {
            WIFIH_INFO(("Network Type Element not found in Credential Element"));
            break;
        }
        
        tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_NETWORK_KEY];
        data = WIFI_WPS_TLV_DATA_LOC(tlvElement);
        length = WIFI_WPS_TLV_LENGTH((tlvElement->elementLength));

            
        switch(wpsSMInfo->wpsCredentials.connectionKey.encryptionType)
        {
            case XWIFI_ENCRYPTION_NONE:
                break;

            case XWIFI_ENCRYPTION_WEP64:
            case XWIFI_ENCRYPTION_WEP128:
                if(shared)
                    wpsSMInfo->wpsCredentials.connectionKey.u.WEP64.authAlg = XWIFI_WEP_AUTH_ALG_SHARED_KEY;
                else
                    wpsSMInfo->wpsCredentials.connectionKey.u.WEP64.authAlg = XWIFI_WEP_AUTH_ALG_OPEN;

                if(keyIndex < 0 || keyIndex >= XWIFI_MAX_NUM_WEP_KEYS)
                    keyIndex = 0;
                
                wpsSMInfo->wpsCredentials.connectionKey.u.WEP64.defaultKeyIndex = keyIndex;

                memset(&wpsSMInfo->wpsCredentials.connectionKey.u.WEP64.key[keyIndex],0,sizeof(XWifiWEP64Key));
                memcpy(&wpsSMInfo->wpsCredentials.connectionKey.u.WEP64.key[keyIndex],data,length);

                if(length == 10)
                {
                    /* its WEP64 */
                    wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_WEP64;
                }
                else
                {
                    /*its WEP128 */
                    wpsSMInfo->wpsCredentials.connectionKey.encryptionType = XWIFI_ENCRYPTION_WEP128;
                }
                break;

            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2:
                wpsSMInfo->wpsCredentials.connectionKey.u.WPA.isAscii = 1;
                memset(wpsSMInfo->wpsCredentials.connectionKey.u.WPA.u.passphrase.key,0,sizeof(XWifiWPAAsciiKey));
                memcpy(wpsSMInfo->wpsCredentials.connectionKey.u.WPA.u.passphrase.key,data,length);
                wpsSMInfo->wpsCredentials.connectionKey.u.WPA.u.passphrase.length = length;

                WIFIH_INFO(("WPS WPA passphrase[%s]",wpsSMInfo->wpsCredentials.connectionKey.u.WPA.u.passphrase.key));
                break;
        }

        wpsSMInfo->bCred = true;
        res = 0;
    }while(0);

    WIFIH_EXIT((res));
    return res;    
}

/**
*   @brief This function prepares an Eapol message and sends it to the Registrar
*/
static int wifi_wps_send_eapol(WifiIfaceObject *ifaceObject)
{
    int res = -1;
    int msgLength;
    WifiEAPBuf *eapBuf;
    L2MacHeader *l2Header;
    EapolFrame *eapolFrame;

    WIFIH_ENTER();
    do
    {
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame);

        eapBuf = wifi_eapb_alloc(msgLength);
        E_CND_BREAK((!eapBuf));

               
        eapBuf->ifIndex = ifaceObject->wpsSMInfo.ifIndex;
        eapBuf->sockFd = ifaceObject->wpsSMInfo.paeL2SockFd;
        eapBuf->protocol = PAE_PACKET_TYPE;

        /* copy the source address */
        l2Header = (L2MacHeader *)wifi_eapb_put(eapBuf,sizeof(L2MacHeader));

        
        /*copy the destination address */
        memcpy(l2Header->destAddr,ifaceObject->u.ifaceSTA.wpsScanInfo->scanInfo.AP.BSSID,sizeof(XWifiMacAddress));

        /*copy the source address */
        memcpy(l2Header->srcAddr,ifaceObject->ifAddr,sizeof(XWifiMacAddress));

        /*copy the PAE Type */
        l2Header->paeType[0] = 0x88;
        l2Header->paeType[1] = 0x8E;

        eapolFrame = (EapolFrame *)wifi_eapb_put(eapBuf,sizeof(EapolFrame));
        eapolFrame->version = EAPOL_VERSION_2;
        eapolFrame->packetType = PACKET_TYPE_EAPOL_START;

        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
        {
            /* Go to Receive State to receive the Request/Identity packet */
            res = WPS_EVENT_RECEIVE_EAP;
        }
    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function prepares Response/Identity message and sends it to the Registrar
*/
static int wifi_wps_send_response_identity(WifiIfaceObject *ifaceObject)
{    
    int res;
    int msgLength;
    WifiEAPBuf *eapBuf;
    uint8_t *data;

    WIFIH_ENTER();
    
    do
    {
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + strlen(STR_WFA_SIMLE_CONFIG_E) ;

        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_IDENTITY);

        data = wifi_eapb_put(eapBuf,strlen(STR_WFA_SIMLE_CONFIG_E));

        memcpy(data,STR_WFA_SIMLE_CONFIG_E,strlen(STR_WFA_SIMLE_CONFIG_E));
        
        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
        {
            /* Go to Receive State to receive the WSC Start packet */
            res = WPS_EVENT_RECEIVE_EAP;
        };
        
    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function frames a basic EAP packet with EAP header and returns it.
*/
static WifiEAPBuf *wifi_wps_frame_eap_header(WifiIfaceObject *ifaceObject, int msgLength, int eapType)
{
    WifiEAPBuf *eapBuf;
    L2MacHeader *l2Header;
    EapolFrame *eapolFrame;
    EAPPacket *eapPacket;
    EAPExpandedTypeWPS *eapExpandedType;
    uint8_t vendorWFA[] = {0x00,0x37,0x2A};
    uint8_t vendorTypeSimpleConfig[] = {0x00,0x00,0x00,0x01}; /* Simple config */
    
    WIFIH_ENTER();
    do
    {       
        eapBuf = wifi_eapb_alloc(msgLength);
        E_CND_BREAK((!eapBuf));

               
        eapBuf->ifIndex = ifaceObject->wpsSMInfo.ifIndex;
        eapBuf->sockFd = ifaceObject->wpsSMInfo.paeL2SockFd;
        eapBuf->protocol = PAE_PACKET_TYPE;

        l2Header = (L2MacHeader *)wifi_eapb_put(eapBuf,sizeof(L2MacHeader));
        
        /*copy the destination address */
        memcpy(l2Header->destAddr,ifaceObject->u.ifaceSTA.wpsScanInfo->scanInfo.AP.BSSID,sizeof(XWifiMacAddress));

        /*copy the source address */
        memcpy(l2Header->srcAddr,ifaceObject->ifAddr,sizeof(XWifiMacAddress));

        /*copy the PAE Type */
        l2Header->paeType[0] = 0x88;
        l2Header->paeType[1] = 0x8E;

        eapolFrame = (EapolFrame *)wifi_eapb_put(eapBuf,sizeof(EapolFrame));
        eapolFrame->version = EAPOL_VERSION_1;
        eapolFrame->packetType = PACKET_TYPE_EAP_PACKET;

        msgLength -= (sizeof(L2MacHeader) + sizeof(EapolFrame));

        eapolFrame->packetLength[0] = (msgLength >> 8);    
        eapolFrame->packetLength[1] = (msgLength & 0x00FF);

        /* frame the EAP */
        eapPacket = (EAPPacket *)wifi_eapb_put(eapBuf,sizeof(EAPPacket));
        eapPacket->code = WIFI_EAP_PACKET_RESPONSE;
        eapPacket->identifier = ifaceObject->wpsSMInfo.wpsSessionInfo.eapIdentifier;
        eapPacket->length[0] = (msgLength >> 8);    
        eapPacket->length[1] = (msgLength & 0x00FF);
        eapPacket->type = eapType;

        /* copy WPS Expanded type info if type is 254 */
        if(eapType == WIFI_EAP_PACKET_TYPE_EXPANDED)
        {
            eapExpandedType = (EAPExpandedTypeWPS *)wifi_eapb_put(eapBuf,sizeof(EAPExpandedTypeWPS));

            /* copy Vendor Id */
            memcpy(eapExpandedType->vendorId,vendorWFA,sizeof(eapExpandedType->vendorId));

            /* copy Vendor Type */
            memcpy(eapExpandedType->vendorType,vendorTypeSimpleConfig,sizeof(eapExpandedType->vendorType));

            eapExpandedType->opCode = WPS_OPCODE_WSC_MSG;
            eapExpandedType->flags = 0;
        }
        
    }while(0);

    WIFIH_EXIT_VOID();
    return eapBuf;
}

/**
*   @brief Fixes the EAPOL frame and packet headers to have the correct length
*/
static void wifi_wps_fixup_eap_header(WifiEAPBuf *eapBuf)
{
    EapolFrame *eapolFrame;
    EAPPacket *eapPacket;
    unsigned int eapol_len;

    if (eapBuf->dataLength < (sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket)))
    {
        WIFIH_INFO(("<B4> eapBuf->dataLength -> %d < %d",
                    eapBuf->dataLength,
                    (sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket))));
        return;
    }

    eapol_len = (eapBuf->dataLength - sizeof(L2MacHeader) - sizeof(EapolFrame));

    eapolFrame = (EapolFrame *)(eapBuf->data + sizeof(L2MacHeader));
    eapPacket = (EAPPacket *)(eapBuf->data + sizeof(L2MacHeader) + sizeof(EapolFrame));

    WIFIH_INFO_EXTRA(("<B4> dataLength=>%d packetLength[0]=>%d packetLength[1]=>%d length[0]=>%d length[1]=>%d",
                eapBuf->dataLength,
                eapolFrame->packetLength[0],
                eapolFrame->packetLength[1],
                eapPacket->length[0],
                eapPacket->length[1]));

    eapolFrame->packetLength[0] = (eapol_len >> 8);
    eapolFrame->packetLength[1] = (eapol_len & 0xff);
	
    eapPacket->length[0] = (eapol_len >> 8);
    eapPacket->length[1] = (eapol_len & 0xff);

    WIFIH_INFO_EXTRA(("<AFTER> dataLength=>%d packetLength[0]=>%d packetLength[1]=>%d length[0]=>%d length[1]=>%d",
                eapBuf->dataLength,
                eapolFrame->packetLength[0],
                eapolFrame->packetLength[1],
                eapPacket->length[0],
                eapPacket->length[1]));

    return;	
}

/**
*   @brief This function prepares WPS message 1 and sends it to the Registrar
*/
static int wifi_wps_send_m1(WifiIfaceObject *ifaceObject)
{
    int res = 0;
    int msgLength = 0;     
    WifiEAPBuf *eapBuf;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;
    char temp[100];
    WIFIH_ENTER();
    do
    {
        
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + sizeof(EAPExpandedTypeWPS);
        msgLength += (sizeof(WifiWPSTLVElement) * 22);
        
        msgLength += XWIFI_UUID_LENGTH + XWIFI_MAC_ADDR_LENGTH + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_DH_G5_LENGTH;
        msgLength += 30;
        msgLength += IFACE_MANUFACTURER_LENGTH + (4 * IFACE_INFO_LENGTH);
        /* msgLength += 332; */

        WIFIH_INFO(("msgLength = [%d]",msgLength));
        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_EXPANDED);
        

        /* Add Version Element */
        wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_VERSION].eleValue,sizeof(wpstlvElement->elementType));

        /* length of Version is 1 */
        wpstlvElement->elementLength[0] = (uint8_t)0x00;
        wpstlvElement->elementLength[1] = (uint8_t)0x01;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0x10;

        /* Add Message Type */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MSG_TYPE].eleValue,sizeof(wpstlvElement->elementType));

        /* length of Message Type is 1 */
        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)1;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = WPS_MSG_TYPE_M1;

        /* Add UUID_E */        
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + XWIFI_UUID_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_UUID_E].eleValue,sizeof(wpstlvElement->elementType));

        /* length of UUID E  is XWIFI_UUID_LENGTH */
        wpstlvElement->elementLength[0] = (uint8_t)(XWIFI_UUID_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(XWIFI_UUID_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.u.registerInfo.UUID,XWIFI_UUID_LENGTH);

        /* Add Mac Address */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + XWIFI_MAC_ADDR_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MAC_ADDRESS].eleValue,sizeof(wpstlvElement->elementType));

        /* length of Mac Address is XWIFI_MAC_ADDR_LENGTH */
        wpstlvElement->elementLength[0] = (uint8_t)(XWIFI_MAC_ADDR_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(XWIFI_MAC_ADDR_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->ifAddr,XWIFI_MAC_ADDR_LENGTH);


        /* Add Enrollee Nonce */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_NONCE_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_E_NONCE].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_NONCE_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_NONCE_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1,WIFI_WPS_NONCE_LENGTH);


        /* Add PK Enrollee */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_DH_G5_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_PUBLIC_KEY].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_DH_G5_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_DH_G5_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.dhPK_E,WIFI_WPS_DH_G5_LENGTH);

        /* Add Authentication Type Flags */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_AUTH_TYPE_FLAGS].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)2;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0;
        *(data + 1) = 0x27; /* OPEN, WPAPSK, SHARED, WPA2PSK */

        /* Add Encryption Type Flags */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_ENC_TYPE_FLAGS].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)2;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0;
        *(data + 1) = 0x0F; /* NONE, WEP, TKIP, AES */

        /* Add Connection Type Flags */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_CONN_TYPE_FLAGS].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)1;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0x03; /* ESS, IBSS */

        /* Add Config Methods */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_CONFIG_METHODS].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)2;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0;
        *(data + 1) = 0x8C; /* Label, Display, PBC */

        /* Add WPS State */       
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_WPS_STATE].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)1;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0x01; /* Not Configured */
        
        /* Add Manufactor */

        #if 0
        memset(temp,0,sizeof(temp));
        strcpy(temp,"Cisco Systems, Inc.");

        
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + strlen(temp));
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MANUFACTURER].eleValue,sizeof(wpstlvElement->elementType));       
        
        wpstlvElement->elementLength[0] = (uint8_t)strlen(temp) >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)strlen(temp)  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,strlen(temp));


        /* Add Model Name */
        memset(temp,0,sizeof(temp));
        strcpy(temp,"Pure Networks Platform");
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + strlen(temp));
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MODEL_NAME].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)strlen(temp) >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)strlen(temp)  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,strlen(temp));
        
        /* Add Model Number */        
        memset(temp,0,sizeof(temp));
        strcpy(temp,"11.2.9169.1");
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + strlen(temp));
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MODEL_NUMBER].eleValue,sizeof(wpstlvElement->elementType));

       
        wpstlvElement->elementLength[0] = (uint8_t)strlen(temp) >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)strlen(temp)  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,strlen(temp));

        WIFIH_INFO(("666666"));
        /* Add Serial Number */
        memset(temp,0,sizeof(temp));
        strcpy(temp,"11.2.9169.1");
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + strlen(temp));
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_SERIAL_NUMBER].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)strlen(temp) >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)strlen(temp)  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,strlen(temp));

        /* Add Primary Device Type */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 8);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_PRIMARY_DEV_TYPE].eleValue,sizeof(wpstlvElement->elementType));

        memset(temp,0,sizeof(temp));
        temp[0] = 0;
        temp[1] = 1;
        temp[2] = 0;
        temp[3] = 0x50;
        temp[4] = 0xf2;
        temp[5] = 0x04;
        temp[6] = 0;
        temp[7] = 1;

        wpstlvElement->elementLength[0] = 0;
        wpstlvElement->elementLength[1] = 8;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,8);

        WIFIH_INFO(("77777"));
        /* Add Device Name  */
        memset(temp,0,sizeof(temp));
        strcpy(temp,"INDTNUMANS");
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + strlen(temp));
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_DEVICE_NAME].eleValue,sizeof(wpstlvElement->elementType));

       

        wpstlvElement->elementLength[0] = (uint8_t)strlen(temp) >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)strlen(temp)  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,strlen(temp));
        #else

        /* Add Manufactor */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + IFACE_MANUFACTURER_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MANUFACTURER].eleValue,sizeof(wpstlvElement->elementType));       
        
        wpstlvElement->elementLength[0] = (uint8_t)IFACE_MANUFACTURER_LENGTH >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)IFACE_MANUFACTURER_LENGTH & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->ifaceManufacturer,IFACE_MANUFACTURER_LENGTH);


        /* Add Model Name */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + IFACE_INFO_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MODEL_NAME].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)IFACE_INFO_LENGTH >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)IFACE_INFO_LENGTH  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->ifaceModelName,IFACE_INFO_LENGTH);
        
        /* Add Model Number */        
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + IFACE_INFO_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MODEL_NUMBER].eleValue,sizeof(wpstlvElement->elementType));

       
        wpstlvElement->elementLength[0] = (uint8_t)IFACE_INFO_LENGTH >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)IFACE_INFO_LENGTH  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->ifaceModelNumber,IFACE_INFO_LENGTH);

        /* Add Serial Number */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + IFACE_INFO_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_SERIAL_NUMBER].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)IFACE_INFO_LENGTH >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)IFACE_INFO_LENGTH  & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->ifaceSerialNumber,IFACE_INFO_LENGTH);

        /* Add Primary Device Type */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 8);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_PRIMARY_DEV_TYPE].eleValue,sizeof(wpstlvElement->elementType));

        memset(temp,0,sizeof(temp));
        temp[0] = 0;
        temp[1] = 1;
        temp[2] = 0;
        temp[3] = 0x50;
        temp[4] = 0xf2;
        temp[5] = 0x04;
        temp[6] = 0;
        temp[7] = 1;

        wpstlvElement->elementLength[0] = 0;
        wpstlvElement->elementLength[1] = 8;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,temp,8);

        /* Add Device Name  */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + IFACE_INFO_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_DEVICE_NAME].eleValue,sizeof(wpstlvElement->elementType));       

        wpstlvElement->elementLength[0] = (uint8_t)IFACE_INFO_LENGTH >> 8;
        wpstlvElement->elementLength[1] = (uint8_t)IFACE_INFO_LENGTH & 0x00FF;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->ifaceDeviceName,IFACE_INFO_LENGTH);
        #endif

        /* Add RF Bands */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_RF_BANDS].eleValue,sizeof(wpstlvElement->elementType));

        /* TODO : Need to put the proper band */
        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)1;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);        
        *data = ifaceObject->wifiCapabilities.frequencyBands;


        /* Add Association State */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_ASSOC_STATE].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)2;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0;
        *(data + 1) = 0x01; /* Association Success */

        /* Add Device Pwd Id */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_DEV_PWD_ID].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)2;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0;
        *(data + 1) = ifaceObject->wpsSMInfo.u.registerInfo.devicePwdType;

        /* Add Configuration Error */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_CONFIG_ERROR].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)2;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0;
        *(data + 1) = 0; /* No Error */

        /* Add OS Version */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 4);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_OS_VERSION].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)4;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,"\x80\x05\x01\x03",4);

        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        WIFIH_INFO(("99999999 "));
        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
        {
            /* Go to Receive State to receive M2 */
            res = WPS_EVENT_RECEIVE_EAP;
        }

        ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg = eapBuf;                
    }while(0);
    
    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function prepares WPS message 3 and sends it to the Registrar
*/
static int wifi_wps_send_m3(WifiIfaceObject *ifaceObject)
{
    int res = 0;
    int msgLength = 0;     
    WifiEAPBuf *eapBuf;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;
    WIFIH_ENTER();
    do
    {
        
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + sizeof(EAPExpandedTypeWPS);
        msgLength += (sizeof(WifiWPSTLVElement) * 6);
        msgLength += 2 + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_HASH_LEN + WIFI_WPS_HASH_LEN + WIFI_WPS_MAC_LENGTH;
        
        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_EXPANDED);
        
        /* Add Version Element */
        wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_VERSION].eleValue,sizeof(wpstlvElement->elementType));

        WIFIH_INFO(("Adding Version element"));
        /* length of Version is 1 */
        wpstlvElement->elementLength[0] = (uint8_t)0x00;
        wpstlvElement->elementLength[1] = (uint8_t)0x01;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0x10;

        /* Add Message Type */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MSG_TYPE].eleValue,sizeof(wpstlvElement->elementType));

        /* length of Message Type is 1 */
        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)1;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = WPS_MSG_TYPE_M3;

        WIFIH_INFO(("Adding Registrar Nonce"));

        /* Add Registrar Nonce */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_NONCE_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_R_NONCE].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_NONCE_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_NONCE_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rNonce_N2,WIFI_WPS_NONCE_LENGTH);

        WIFIH_INFO(("Adding E Hash1"));
        /* Add E Hash 1 */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_HASH_LEN);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_E_HASH1].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_HASH_LEN >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_HASH_LEN & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eHash1,WIFI_WPS_HASH_LEN);

        WIFIH_INFO(("Adding E Hash2"));
        /* Add E Hash 2 */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_HASH_LEN);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_E_HASH2].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_HASH_LEN >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_HASH_LEN & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eHash2,WIFI_WPS_HASH_LEN);

        WIFIH_INFO(("Adding Authenticator"));
        /* Add Authenticator */
        res = wifi_wps_add_hmac_auth(ifaceObject,eapBuf);
        E_CND_BREAK((res));

        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        WIFIH_INFO(("Sending the packet"));
        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
        {
            /* Go to Receive State to receive M4 */
            res = WPS_EVENT_RECEIVE_EAP;
        }

        /* free the last message, and store the present message in the last message */
        if(ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg)
            wifi_eapb_free(ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg);

        ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg = eapBuf;
    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function prepares WPS message 5 and sends it to the Registrar
*/
static int wifi_wps_send_m5(WifiIfaceObject *ifaceObject)
{    
   int res = 0;

    WIFIH_ENTER();
    res = wifi_wps_send_es_msg(ifaceObject, WPS_MSG_TYPE_M5);           

    if(!res)
    {
        /* Go to Receive State to receive M6 */
        res = WPS_EVENT_RECEIVE_EAP;        
    }
    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function prepares WPS message 7 and sends it to the Registrar
*/

static int wifi_wps_send_m7(WifiIfaceObject *ifaceObject)
{
    int res = 0;

    WIFIH_ENTER();
    res = wifi_wps_send_es_msg(ifaceObject, WPS_MSG_TYPE_M7);           

    if(!res)
    {
        /* Go to Receive State to receive M6 */
        res = WPS_EVENT_RECEIVE_EAP;        
    }
    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function prepares M5 or M7 message and sends it to the Registrar
*/
static int wifi_wps_send_es_msg(WifiIfaceObject *ifaceObject, int msgNo)
{
    int res;
    int msgLength = 0;     
    WifiEAPBuf *eapBuf;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;
    WifiEAPBuf *esBuf;
    
    WIFIH_ENTER();
    do
    {
        res = -1;
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + sizeof(EAPExpandedTypeWPS);
        msgLength += (sizeof(WifiWPSTLVElement) * 5);
        msgLength += 2 + WIFI_WPS_NONCE_LENGTH + 64 + WIFI_WPS_MAC_LENGTH;
        
        
        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_EXPANDED);
        

        /* Add Version Element */
        wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_VERSION].eleValue,sizeof(wpstlvElement->elementType));

        /* length of Version is 1 */
        wpstlvElement->elementLength[0] = (uint8_t)0x00;
        wpstlvElement->elementLength[1] = (uint8_t)0x01;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = 0x10;

        /* Add Message Type */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MSG_TYPE].eleValue,sizeof(wpstlvElement->elementType));

        /* length of Message Type is 1 */
        wpstlvElement->elementLength[0] = (uint8_t)0;
        wpstlvElement->elementLength[1] = (uint8_t)1;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = msgNo;


        /* Add Registrar Nonce */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_NONCE_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_R_NONCE].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_NONCE_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_NONCE_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rNonce_N2,WIFI_WPS_NONCE_LENGTH);


        esBuf = wifi_eapb_alloc(250);
        
        /* Add E-S1/E-S2 in es buffer */
        wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(esBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_NONCE_LENGTH);

        if(msgNo == WPS_MSG_TYPE_M5)
            memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_E_S_NONCE1].eleValue,sizeof(wpstlvElement->elementType));
        else
            memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_E_S_NONCE2].eleValue,sizeof(wpstlvElement->elementType));
        
        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_NONCE_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_NONCE_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);

        if(msgNo == WPS_MSG_TYPE_M5)
            memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.E_S1,WIFI_WPS_NONCE_LENGTH);
        else
            memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.E_S2,WIFI_WPS_NONCE_LENGTH);

        wpstlvElement = WIFI_WPS_TLV_NEXT_TAG(wpstlvElement);

        /* Add Key Wrap Auth in plain buffer */
        wifi_wps_add_key_wrap_auth(ifaceObject,esBuf);

        /* Add Encryption */
        res = wifi_wps_add_encrypt_settings(ifaceObject,eapBuf,esBuf);
        wifi_eapb_free(esBuf);
        if(res == -1)
        {
            wifi_eapb_free(eapBuf);            
            break;            
        }

        res = wifi_wps_add_hmac_auth(ifaceObject,eapBuf);
        E_CND_BREAK((res));
        
        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
            res = 0;

        /* free the last message, and store the present message in the last message */
        if(ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg)
            wifi_eapb_free(ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg);

        ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg = eapBuf;
    }while(0);

    return res;
}


/**
*   @brief This function adds Key Wrap Authenticator WPS element to the WPS message stored in the parameter eapBuf
*/
static int wifi_wps_add_key_wrap_auth(WifiIfaceObject *ifaceObject, WifiEAPBuf *eapBuf)
{
    uint8_t kwa[WIFI_SHA256_MAC_LENGTH];
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;
    do
    {
        wifi_hmac_sha256(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.authKey,WIFI_WPS_AUTH_KEY_LEN,eapBuf->head,eapBuf->dataLength, kwa);

        wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_KWA_LENGTH);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_KEY_WRAP_AUTH].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_KWA_LENGTH >> 8);
        wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_KWA_LENGTH & 0x00FF);

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        memcpy(data,kwa,WIFI_WPS_KWA_LENGTH);
    }while(0);

    return 0;
}



/**
*   @brief This function calculates the Encryption Settings WPS element using the eapBuf parameter and stores the encryption settings
*          WPS  element in the dstBuf parameter
*/
static int wifi_wps_add_encrypt_settings(WifiIfaceObject *ifaceObject,WifiEAPBuf *dstBuf, WifiEAPBuf *srcBuf)
{
    int padLen;
    //int blockSize = WIFI_AES_BLOCK_SIZE;
    uint8_t *data;
    uint8_t *iv;
    WifiWPSTLVElement *wpstlvElement;
    
    /* calculate the pad length */
    padLen = WIFI_AES_BLOCK_SIZE - (srcBuf->dataLength % WIFI_AES_BLOCK_SIZE);

    data = wifi_eapb_put(srcBuf,padLen);
    memset(data,padLen,padLen);

    wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(dstBuf,sizeof(WifiWPSTLVElement));
    memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_ENCRYPTED_SETTINGS].eleValue,sizeof(wpstlvElement->elementType));
    
    wpstlvElement->elementLength[0] = (uint8_t)((WIFI_AES_BLOCK_SIZE + srcBuf->dataLength) >> 8);
    wpstlvElement->elementLength[1] = (uint8_t)((WIFI_AES_BLOCK_SIZE + srcBuf->dataLength) & 0x00FF);

    /* copy the IV */
    iv = wifi_eapb_put(dstBuf,WIFI_AES_BLOCK_SIZE);
    wifi_get_dev_urandom(iv,WIFI_AES_BLOCK_SIZE);

    /* copy the plain data */
    data = wifi_eapb_put(dstBuf,srcBuf->dataLength);
    memcpy(data,srcBuf->head,srcBuf->dataLength);


    if( wifi_aes_128_cbc_encrypt(ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.keyWrapKey,iv,data,srcBuf->dataLength))
        return -1;

     
   return 0;
}


/**
*   @brief This function prepares WPS  WSC Done message and sends it to the Registrar
*/
static int wifi_wps_send_wsc_done(WifiIfaceObject *ifaceObject)
{ 
    int res = 0;
    int msgLength = 0;     
    WifiEAPBuf *eapBuf;
    EAPExpandedTypeWPS *eapExpandedType;

    WIFIH_ENTER();
    do
    {
        
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + sizeof(EAPExpandedTypeWPS);
        msgLength += (sizeof(WifiWPSTLVElement) * 4);
        msgLength += 2 + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_NONCE_LENGTH;
             
        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_EXPANDED);
        
        /* 
         * Some of the routers[Dlink DAP-1155] they are really looking for both 'opcode' and packet 'message type' field 
         * has to be set same as "DONE", otherwise these router not honouring "DONE" packet.
         *
         * Previously the "DONE" packet was framed as like 'opcode'=WPS_OPCODE_WSC_MSG & 'Message Type'=WPS_MSG_TYPE_WSC_DONE,
         * but this packed was discarded by the router[Dlink DAP-1155]
         */
        eapExpandedType = (EAPExpandedTypeWPS *)((eapBuf->data) + sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket));
        eapExpandedType->opCode = WPS_OPCODE_WSC_DONE;

        wifi_wps_add_wsc_general_elements(ifaceObject,eapBuf,WPS_MSG_TYPE_WSC_DONE);
        
        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
        {
            /* Go to Receive State to receive EAP Fail packet */
            res = WPS_EVENT_RECEIVE_EAP;
        }

          /* free the last message, and store the present message in the last message */
        if(ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg)
        {
            wifi_eapb_free(ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg);
            ifaceObject->wpsSMInfo.wpsSessionInfo.lastMsg = NULL;
        }
    }while(0);

    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function prepares WPS ACK message and sends it to the Registrar
*/
static int wifi_wps_send_ack(WifiIfaceObject *ifaceObject)
{
    int res = 0;
    int msgLength = 0;     
    WifiEAPBuf *eapBuf;
    EAPExpandedTypeWPS *eapExpandedType;

    WIFIH_ENTER();
    do
    {
        
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + sizeof(EAPExpandedTypeWPS);
        msgLength += (sizeof(WifiWPSTLVElement) * 4);
        msgLength += 2 + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_NONCE_LENGTH;
             
        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_EXPANDED);
        
        wifi_wps_add_wsc_general_elements(ifaceObject,eapBuf,WPS_MSG_TYPE_WSC_ACK);
        
        /* 
         * Some of the routers[Dlink DAP-1155] they are really looking for both 'opcode' and packet 'message type' field 
         * has to be set same as "ACK", otherwise these router not honouring "ACK" packet.
         *
         * Previously the "ACK" packet was framed as like 'opcode'=WPS_OPCODE_WSC_MSG & 'Message Type'=WPS_MSG_TYPE_WSC_ACK,
         * but this packed was discarded by the router[Dlink DAP-1155]
         */
        eapExpandedType = (EAPExpandedTypeWPS *)((eapBuf->data) + sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket));
        eapExpandedType->opCode = WPS_OPCODE_WSC_ACK;

        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
            res = 0;
      
    }while(0);
    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function prepares WPS NACK message and sends it to the Registrar
*/
static int wifi_wps_send_nack(WifiIfaceObject *ifaceObject)
{
    int res = 0;
    int msgLength = 0;     
    WifiEAPBuf *eapBuf;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;
    EAPExpandedTypeWPS *eapExpandedType;
    
    WIFIH_ENTER();
    do
    {
        
        msgLength = sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket) + sizeof(EAPExpandedTypeWPS);
        msgLength += (sizeof(WifiWPSTLVElement) * 5);
        msgLength += 4 + WIFI_WPS_NONCE_LENGTH + WIFI_WPS_NONCE_LENGTH;
             
        eapBuf = wifi_wps_frame_eap_header(ifaceObject,msgLength,WIFI_EAP_PACKET_TYPE_EXPANDED);
        
        wifi_wps_add_wsc_general_elements(ifaceObject,eapBuf,WPS_MSG_TYPE_WSC_ACK);

        /* 
         * Some of the routers[Dlink DAP-1155] they are really looking for both 'opcode' and packet 'message type' field 
         * has to be set same as "NACK", otherwise these router not honouring "NACK" packet.
         *
         * Previously the "NACK" packet was framed as like 'opcode'=WPS_OPCODE_WSC_MSG & 'Message Type'=WPS_MSG_TYPE_WSC_NACK,
         * but this packed was discarded by the router[Dlink DAP-1155]
         */
        eapExpandedType = (EAPExpandedTypeWPS *)((eapBuf->data) + sizeof(L2MacHeader) + sizeof(EapolFrame) + sizeof(EAPPacket));
        eapExpandedType->opCode = WPS_OPCODE_WSC_NACK;

        /* Add Configuration Error */
        wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 2);
        memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_CONFIG_ERROR].eleValue,sizeof(wpstlvElement->elementType));

        wpstlvElement->elementLength[0] = (uint8_t)0x00;
        wpstlvElement->elementLength[1] = (uint8_t)0x02;

        data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
        *data = (uint8_t) ifaceObject->wpsSMInfo.wpsSessionInfo.configErrorCode >> 8;
        *(data + 1) = (uint8_t) ifaceObject->wpsSMInfo.wpsSessionInfo.configErrorCode & 0x00FF;
        
        /* fixup the eapol header */
        wifi_wps_fixup_eap_header(eapBuf);

        /* send the packet */
        res = wifi_pae_send(eapBuf);

        if(res <= 0)
            res = -1;
        else
            res = 0;

        
    }while(0);
    WIFIH_EXIT((res));
    return res;
}



/**
*   @brief This function adds the WPS WSC general elements into the eapBuf buffer 
*/

static int wifi_wps_add_wsc_general_elements(WifiIfaceObject *ifaceObject, WifiEAPBuf *eapBuf, int msgType)
{
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;

    WIFIH_ENTER();
    
    /* Add Version Element */
    wpstlvElement = (WifiWPSTLVElement *)wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
    memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_VERSION].eleValue,sizeof(wpstlvElement->elementType));

    /* length of Version is 1 */
    wpstlvElement->elementLength[0] = (uint8_t)0x00;
    wpstlvElement->elementLength[1] = (uint8_t)0x01;

    data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
    *data = 0x10;

    /* Add Message Type */
    wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + 1);
    memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_MSG_TYPE].eleValue,sizeof(wpstlvElement->elementType));

    /* length of Message Type is 1 */
    wpstlvElement->elementLength[0] = (uint8_t)0x00;
    wpstlvElement->elementLength[1] = (uint8_t)0x01;
    
    data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
    *data = msgType;

    /* Add E Nonce */
    wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_NONCE_LENGTH);
    memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_E_NONCE].eleValue,sizeof(wpstlvElement->elementType));
    
    wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_NONCE_LENGTH >> 8);
    wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_NONCE_LENGTH & 0x00FF);

    data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
    memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.eNonce_N1,WIFI_WPS_NONCE_LENGTH);

     /* Add R Nonce */
    wpstlvElement = (WifiWPSTLVElement *) wifi_eapb_put(eapBuf,sizeof(WifiWPSTLVElement) + WIFI_WPS_NONCE_LENGTH);
    memcpy(wpstlvElement->elementType,wps_tlv_value_list[WPS_ELE_R_NONCE].eleValue,sizeof(wpstlvElement->elementType));
    
    wpstlvElement->elementLength[0] = (uint8_t)(WIFI_WPS_NONCE_LENGTH >> 8);
    wpstlvElement->elementLength[1] = (uint8_t)(WIFI_WPS_NONCE_LENGTH & 0x00FF);

    data = WIFI_WPS_TLV_DATA_LOC(wpstlvElement);
    memcpy(data,ifaceObject->wpsSMInfo.wpsSessionInfo.wpsKeysInfo.rNonce_N2,WIFI_WPS_NONCE_LENGTH);

    return 0;
}
#endif /* WIFI_WPS_SUPPORT */

int wifi_wps_initialise(void)
{
    int res;     
    WifiEMClient connectClient;

    WIFIH_ENTER();
    /* use timerBaseIndex of the interface object as client id. This will be unique for each wifi inteface */
    connectClient.clientId =  WIFI_EM_CLIENT_ID_WPS_SM;
    connectClient.eventHandler = wifi_wps_handle_event;
    
    /* register event handling with the event manager. Use ifaceObject->timerBaseIndex + WIFI_EM_CLIENT_ID_CONNECT as client id */
    res = wifi_em_add_client(&connectClient);

    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function initializes the WPS State machine event for the Wifi interface
*   @param[in] ifName - wifi interface whose WPS state machine needs to be initialized
*   @return returns 0 on success, -1 on failure
*/
int wifi_init_wps_sm(const char *ifName)
{
    WifiWPSSMInfo *wpsSMInfo;
    WifiIfaceObject *ifaceObject;
    int res;

    res = -1;

    
    WifiTimer wifiTimer;
	WIFIH_ENTER();
    
    do
    {
        res = -1;

        /* get the Wifi Interface object for this interface */
        ifaceObject = getWifiInterfaceObject(ifName);
        E_CND_BREAK((!ifaceObject));

        wpsSMInfo = &ifaceObject->wpsSMInfo;

        /* check if the interface is configured as STA or AP */
        if(ifaceObject->configuredMode == XWIFI_OPERATING_MODE_MASTER)
        {
            /* we do not support AP mode yet */
            wpsSMInfo->bRegistrar = true; 
            break;
        }

        /* initialize the WPS SMInfo object */
        wpsSMInfo->ifName = ifaceObject->ifName;
        wpsSMInfo->ifIndex = ifaceObject->ifIndex;

        /* set the WPS state to IDLE */
        wpsSMInfo->wpsState = &wifi_wps_state_idle;

        wpsSMInfo->paeL2SockFd = ifaceObject->paeL2SockFd;

        memset(&wpsSMInfo->wpsSessionInfo,0,sizeof(WifiWPSSessionInfo));

        /* initialize the WPS timers */         
        memset(&wifiTimer,0,sizeof(wifiTimer));
        wifiTimer.wifi_timer_expired_fn = wifi_wps_timer_handler;

        wifiTimer.timerId = ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH;   
        wifi_add_timer(ifName,&wifiTimer);
        
        wifiTimer.timerId = ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_RECEIVE;  
        wifi_add_timer(ifName,&wifiTimer);

        wifiTimer.timerId = ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_SCAN;  
        wifi_add_timer(ifName,&wifiTimer);

        memset(&wpsSMInfo->u.registerInfo,0, sizeof(XWifiRegisterEx));
        memset(wpsSMInfo->rekeyDevicePwd,0,sizeof(wpsSMInfo->rekeyDevicePwd));

        res = 0;        
      
    }while(0);

    
    WIFIH_EXIT(res);
    return res;    
}

/**
*   @brief This function handles and processes the WPS Events
*/
int wifi_wps_handle_event(uint32_t clientId, WifiEventData *eventData)
{
    WifiWPSSMInfo *wpsSMInfo;    
    WifiWPSEvent *wpsEvent;

    WIFIH_ENTER();
    
    do
    {
        wpsEvent = (WifiWPSEvent *)eventData->data;
        E_CND_BREAK((!wpsEvent));
        wpsSMInfo = getWifiWPSSMInfo(wpsEvent->ifName);
        E_CND_BREAK((!wpsSMInfo));

        E_CND_BREAK((!wpsSMInfo->wpsState));
        WIFIH_INFO(("Present state of the WPS state machine is [%d]",wpsSMInfo->wpsState->state));
        WIFIH_INFO(("Handling WPS event [%d] for [%s]",wpsEvent->wpsEvent,wpsEvent->ifName));

        switch(wpsEvent->wpsEvent)
        {
        	case WPS_EVENT_TRIGGER_SCAN:
				wpsSMInfo->wpsState = wpsSMInfo->wpsState->trigger_scan(wpsSMInfo);
				break;

			case WPS_EVENT_PROCESS_SCAN_RESULTS:
				wpsSMInfo->wpsState = wpsSMInfo->wpsState->process_scan_results(wpsSMInfo);
				break;

			case WPS_EVENT_CONNECT_TO_AP:
				wpsSMInfo->wpsState = wpsSMInfo->wpsState->connect_to_ap(wpsSMInfo);
				break;
				
            case WPS_EVENT_INITIATE:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->initiate(wpsSMInfo);
                break;

            case WPS_EVENT_IDLE:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->idle(wpsSMInfo);
                break;    

#ifdef WIFI_WPS_SUPPORT
            case WPS_EVENT_PROCESS_EAP:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->process_eap(wpsSMInfo);
                break;

            case WPS_EVENT_SEND_EAP:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->send_eap(wpsSMInfo);
                break;  

            case WPS_EVENT_RECEIVE_EAP:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->receive_eap(wpsSMInfo);
                break;
#endif /* WIFI_WPS_SUPPORT */

            case WPS_EVENT_TIMEDOUT:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->timedout(wpsSMInfo);
                break;    

            case WPS_EVENT_SUCCESS:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->success(wpsSMInfo);
                break;

            case WPS_EVENT_FAILED:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->failure(wpsSMInfo);
                break;

            case WPS_EVENT_DRIVER_CARRIED_OUT_WPS:
                wpsSMInfo->wpsState = wpsSMInfo->wpsState->driver_carried_out_wps(wpsSMInfo);
                break;

			default:
				WIFIH_INFO(("Unhandled event"));
				break;
                
        }

         WIFIH_INFO(("State of the WPS state machine after processing the event is [%d]",wpsSMInfo->wpsState->state));
    }while(0);

    WIFIH_EXIT_VOID();

    return 0;
}

/**
*   @brief This function sets an WPS event for the wifi interface.
*          WPS state machine module maintains an event queue. The event is stored in this queue.
*
*   @param[in] ifName - name of the wifi interface
*   @param[in] wpsEvent - WPS event. It should be one of WIFI_WPS_EVENT_* constants.
*   @return returns 0 on success, -1 on failure                                            
*/

int wifi_wps_set_event(const char *ifName,int event)
{
    int32_t res;
    WifiIfaceObject *ifaceObject;
    WifiEventData eventData;
    WifiWPSEvent wpsEvent;

    WIFIH_ENTER();
    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
        return -1;
    
    memset(&eventData, 0, sizeof(eventData));
    memset(&wpsEvent,0,sizeof(wpsEvent));
    wpsEvent.wpsEvent = event;
    strncpy(wpsEvent.ifName,ifName,strlen(ifName));
    
    eventData.data = (void *)&wpsEvent;
    eventData.dataLength = sizeof(WifiWPSEvent);

    res = wifi_em_add_event(WIFI_EM_CLIENT_ID_WPS_SM,&eventData);
    WIFIH_EXIT((res));

    return res;
}

/**
*   @brief This function generates the checksum for the WPS PIN and returns it
*/
unsigned int wifi_wps_pin_checksum(unsigned int pin)
{
	unsigned int accum = 0;
	while (pin) {
		accum += 3 * (pin % 10);
		pin /= 10;
		accum += pin % 10;
		pin /= 10;
	}

	return (10 - accum % 10) % 10;
}


/**
*   @brief This function generates device password
*/
int wifi_wps_generate_dev_pwd(XWifiDevicePwd * const devicePwd)
{
    unsigned int pin;
    unsigned int checksum;
    char strDevPin[XWIFI_WPS_MAX_DEVICE_PWD_LENGTH + 1];
    int noOfAttempts = 0;
    int res;

    res = -1;
    do
    {
        /* generate 7 digit random number and add the checksum digit at the end */
        wifi_get_dev_urandom((uint8_t *)&pin,sizeof(pin));
        pin %= 10000000;

        WIFIH_INFO(("PIN without checksum is [%u]",pin));
        /*
        PIN *= 10;
        accum += 3 * ((PIN / 10000000) % 10);
        accum += 1 * ((PIN / 1000000) % 10);
        accum += 3 * ((PIN / 100000) % 10);
        accum += 1 * ((PIN / 10000) % 10);
        accum += 3 * ((PIN / 1000) % 10);
        accum += 1 * ((PIN / 100) % 10);
        accum += 3 * ((PIN / 10) % 10);
        int digit = (accum % 10);
        return (10 - digit) % 10;
        */

        checksum = wifi_wps_pin_checksum(pin);
        WIFIH_INFO(("Checksum is [%d]",checksum));
        pin = (pin * 10) + wifi_wps_pin_checksum(pin);
            
        WIFIH_INFO(("PIN after checksum is [%u]",pin));
        memset(strDevPin,0,sizeof(strDevPin));
        sprintf(strDevPin,"%08d",pin);

        WIFIH_INFO(("PIN [buffer]  = [%s]",strDevPin));
        if(strlen(strDevPin) == XWIFI_WPS_MAX_DEVICE_PWD_LENGTH)
        {
            res = 0;
            memcpy((char*)*devicePwd,strDevPin,XWIFI_WPS_MAX_DEVICE_PWD_LENGTH);
            break;
        }

    }while(noOfAttempts < 3);

    WIFIH_EXIT_VOID();
    return res;
}

/**
*   @brief This function parses for the WPS tags in the message and stores the wps tags address in the out parameter
*           tlvTags
*   @param[in] msg - message to be parsed for WPS tags
*   @param[in] length - length of the message
*   @param[out] tlvTags - out parameter in which the location of the WPS tags in the 'msg' are stored.
*                         If the message has WPS_ELE_VERSION element present, then the client of this function can access it as
*                          'if(tlvTags[WPS_ELE_VERSION])
*                           {
*                               WifiWPSTLVElement *tlvElement = (WifiWPSTLVElement *)tlvTags[WPS_ELE_VERSION];
*                               ...
*                               ...
*                           }
*/
static void wifi_wps_parse_tlv_tags(const char *msg, int length, long *tlvTags)
{
    int noOfTags = sizeof(wps_tlv_value_list) / sizeof(wps_tlv_value_list[0]);
    int i;
    int msgIndex;
    WifiWPSTLVElement *tlvElement;

    
    msgIndex = 0;

    /* loop throught the message buffer and look for WPS tags */
    tlvElement = (WifiWPSTLVElement *)(msg);
    
    while((char *)tlvElement < (msg + length))
    {
        for(i = 0; i < noOfTags; i++)
        {
            if(!memcmp(tlvElement->elementType,wps_tlv_value_list[i].eleValue,WPS_TLV_TAG_VALUE_LENGTH))
            { 
                /* WPS tag found. Store the address of it in the tlvTags */
                tlvTags[wps_tlv_value_list[i].id] = (long) tlvElement;
                break;
            }
        }

        /* continue parsing by advancing to the next tag */
        tlvElement = WIFI_WPS_TLV_NEXT_TAG(tlvElement);        
    }
    
}

/**
*   @brief This function extracts the WPS information from the WPS IE (Information Element)
*   @param[in] ieBuf - buffer containing the WPS IE
*   @param[in] ieLength - length of the buffer 
*   @param[in][out]apInfo - XWifiAPInformation of the A.P in which WPS information will be stored by this function
*   @return returns 0 on success, -1 on failure
*   
*/
int wifi_extract_wps_data(const char *ieBuf, int ieLength, XWifiAPInformation *apInfo)
{
    int res;
    WifiWPSTLVElement *wpstlvElement;
    uint8_t *data;


    WIFIH_ENTER_E();
    do
    {
        #ifdef WIFI_HELPER_DEBUG_EXTRA
        {
            WIFIH_INFO_EXTRA(("---------------------------------------------"));
            WIFIH_INFO_EXTRA(("WPS IE is :"));
            for(res = 0; res < ieLength; res++)
                printf("%x :",(uint8_t)ieBuf[res]);

            printf("\n");
            WIFIH_INFO_EXTRA(("---------------------------------------------"));
        }
        #endif
        res = -1;
        memset(wpsTLVTags,0,sizeof(wpsTLVTags));
        wifi_wps_parse_tlv_tags(ieBuf,ieLength, wpsTLVTags);

        apInfo->hasWpsInfo = 1; /* this AP has WPS information. so set it to 1 */

        /* set the wps state to DISABLED by default */
        apInfo->wpsInfo.wpsState = XWIFI_WPS_STATE_DISABLED;

        WIFIH_INFO_EXTRA(("Extracting the WPS State"));
        /* parse the WPS State */
        if(wpsTLVTags[WPS_ELE_WPS_STATE])
        {
            WIFIH_INFO_EXTRA(("WPS_ELE_WPS_STATE tag found"));
            data = WIFI_WPS_TLV_DATA_LOC((wpsTLVTags[WPS_ELE_WPS_STATE]));

            switch(*data)
            {
                case WIFI_WPS_AP_STATE_UNCONFIGURED:
                    WIFIH_INFO_EXTRA(("XWIFI_WPS_STATE_NOT_CONFIGURED"));
                    apInfo->wpsInfo.wpsState = XWIFI_WPS_STATE_NOT_CONFIGURED;                    
                    break;
                case WIFI_WPS_AP_STATE_CONFIGURED:
                    WIFIH_INFO_EXTRA(("XWIFI_WPS_STATE_CONFIGURED"));
                    apInfo->wpsInfo.wpsState = XWIFI_WPS_STATE_CONFIGURED;
                    break;               
            }
        }


        /* check if AP is locked or not */
        apInfo->wpsInfo.isAPLocked = 0;

        WIFIH_INFO_EXTRA(("Checking if AP is locked or not"));
        if(wpsTLVTags[WPS_ELE_AP_SETUP_LOCKED])
        {
            WIFIH_INFO_EXTRA(("WPS_ELE_AP_SETUP_LOCKED tag found"));
            data = WIFI_WPS_TLV_DATA_LOC((wpsTLVTags[WPS_ELE_AP_SETUP_LOCKED]));
            if(*data)
                apInfo->wpsInfo.isAPLocked = 1;
        }


        /* check if Regitrar is active or not */
        apInfo->wpsInfo.isRegistrarActive = 0;

        WIFIH_INFO_EXTRA(("Checking if Registrar is active or not"));
        if(wpsTLVTags[WPS_ELE_SELECTED_REGISTRAR])
        {
            
            data = WIFI_WPS_TLV_DATA_LOC((wpsTLVTags[WPS_ELE_SELECTED_REGISTRAR]));
            WIFIH_INFO_EXTRA(("WPS_ELE_SELECTED_REGISTRAR tag found : data = [%x]",*data));
            if(*data)
                apInfo->wpsInfo.isRegistrarActive = 1;
        }

        if(!apInfo->wpsInfo.isRegistrarActive)
        {
            /* No registrar is selected. So nothing more to be parsed. */
            WIFIH_INFO_EXTRA(("Registrar is not active"));
            res = 0;
            break;
        }


        WIFIH_INFO(("Registrar is active, extracting config method, dev pwd and other info"));
        /*  
            Registrar is active. So extract the Selected Registrar Config Methods, device password id,
            RF Band and UUID 
        */
        apInfo->wpsInfo.wpsRegistrar.wpsConfigMethod = XWIFI_WPS_CONFIG_NOT_SUPPORTED;
        
        /* check for the presence of  Selected Register Config Methods tag */
        if(wpsTLVTags[WPS_ELE_SEL_REG_CONFIG_METHODS])
        {
            
            data = WIFI_WPS_TLV_DATA_LOC((wpsTLVTags[WPS_ELE_SEL_REG_CONFIG_METHODS]));
            WIFIH_INFO_EXTRA(("WPS_ELE_SEL_REG_CONFIG_METHODS tag found : supported configs = [%x][%x]",*data,*(data + 1)));
            
            data++; /* its a two byte field, first byte will be zero */

            
            if(*data & WIFI_WPS_CONFIG_METHOD_LABEL)
                apInfo->wpsInfo.wpsRegistrar.wpsConfigMethod |= XWIFI_WPS_CONFIG_LABEL;

            if(*data & WIFI_WPS_CONFIG_METHOD_DISPLAY)
                apInfo->wpsInfo.wpsRegistrar.wpsConfigMethod |= XWIFI_WPS_CONFIG_DISPLAY;

            if(*data & WIFI_WPS_CONFIG_METHOD_PUSH_BUTTON)
                apInfo->wpsInfo.wpsRegistrar.wpsConfigMethod |= XWIFI_WPS_CONFIG_PUSH_BUTTON;

            if(*data & WIFI_WPS_CONFIG_METHOD_KEYPAD)
                apInfo->wpsInfo.wpsRegistrar.wpsConfigMethod |= XWIFI_WPS_CONFIG_KEYPAD;
        }

        apInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType = XWIFI_WPS_PIN_TYPE_DEFAULT;

        if(wpsTLVTags[WPS_ELE_DEV_PWD_ID])
        {
            data = WIFI_WPS_TLV_DATA_LOC((wpsTLVTags[WPS_ELE_DEV_PWD_ID]));
            WIFIH_INFO_EXTRA(("WPS_ELE_DEV_PWD_ID tag found : data = [%x][%x",*data,*(data + 1)));

            
            /* its a two byte field, ignore the fist byte since it will be zero */
            data++;
            
            switch(*data)
            {
                case 1: /* User specified */
                    apInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType = XWIFI_WPS_PIN_TYPE_USER_SPECIFIED;
                    break;

                case 2: /* Machine specified */
                    apInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType = XWIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED;
                    break;

                case 3: /* Rekey */
                    apInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType = XWIFI_WPS_PIN_TYPE_REKEY;
                    break;

                case 4: /* Push button */
                    apInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType = XWIFI_WPS_PIN_TYPE_PUSH_BUTTON;
                    break;


                case 5: /* Registrar specified */
                    apInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType = XWIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED;
                    break;
            }
        }

        /* get the RF band */
        apInfo->wpsInfo.wpsRegistrar.rfBands = 0;
        if(wpsTLVTags[WPS_ELE_RF_BANDS])
        {            
            data = WIFI_WPS_TLV_DATA_LOC((wpsTLVTags[WPS_ELE_RF_BANDS]));

            WIFIH_INFO_EXTRA(("WPS_ELE_RF_BANDS tag found , data = [%x]",*data));
            if(*data & 0x01) /* 2.4 GHz band */
                apInfo->wpsInfo.wpsRegistrar.rfBands |= XWIFI_FREQUENCY_BAND_2_4GHZ;

            if(*data & 0x02) /* 5 GHz band */
                apInfo->wpsInfo.wpsRegistrar.rfBands |= XWIFI_FREQUENCY_BAND_5GHZ;            
        }


        /* Get the UUID */
        apInfo->wpsInfo.wpsRegistrar.isUUID = 0;

        if(wpsTLVTags[WPS_ELE_UUID_R])
        {
            WIFIH_INFO_EXTRA(("WPS_ELE_UUID_R tag found"));
            wpstlvElement = (WifiWPSTLVElement *)wpsTLVTags[WPS_ELE_UUID_R];

            apInfo->wpsInfo.wpsRegistrar.isUUID = 1;
            memcpy(apInfo->wpsInfo.wpsRegistrar.UUID,WIFI_WPS_TLV_DATA_LOC(wpstlvElement),WIFI_WPS_TLV_LENGTH(wpstlvElement->elementLength));
            
        }

        res = 0;
    }while(0);

    WIFIH_EXIT_E(res);

    return res;
}

static struct wifi_wps_state *wifi_wps_driver_carried_out_wps(void *data)
{
    WifiWPSSMInfo           *wpsSMInfo = (WifiWPSSMInfo *)data;
    WifiIfaceObject         *ifaceObject;
    struct wifi_wps_state   *wpsState;
    int32_t                 res;

    WIFIH_ENTER();
    do
    {
        wpsState = wpsSMInfo->wpsState;

        /* get the WifiIfaceObject for the wifi interface */
        ifaceObject = (WifiIfaceObject *)container_of(wpsSMInfo, WifiIfaceObject, wpsSMInfo);

        WIFIH_INFO(("wpsState[%d]",wpsState->state));
        if((ifaceObject->configOps->initiate_wps_registration) && \
            (wpsState->state == WPS_STATE_SCAN_PROCESSED))
        {
            /* disassociate with the A.P before connecting */
            ifaceObject->configOps->disconnect(wpsSMInfo->ifName);

            res = ifaceObject->configOps->initiate_wps_registration(ifaceObject->ifName,&ifaceObject->wpsSMInfo.u.registerInfo);
            if(res < 0)
            {
                WIFIH_INFO(("initiate_wps_registration failed! [%d]",res));
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_FAILED);
            }
            else
            {
                WIFIH_INFO(("initiate_wps_registration wpsState[%d]",wpsState->state));
            }
        }
        
        /* go to the state wifi_wps_state_driver_carried_out_wps */
        wpsState = &wifi_wps_state_driver_carried_out_wps;
        WIFIH_INFO(("wpsState[%d]",wpsState->state));

        if(ifaceObject->configOps->carry_out_wps)
        {
            /* Driver carries out the WPS */
            res = ifaceObject->configOps->carry_out_wps(ifaceObject->ifName);
            if((res == WIFI_WPS_STATUS_IN_PROGRESS) || (res == WIFI_WPS_STATUS_SCANNING))
            {
                if(res == WIFI_WPS_STATUS_SCANNING)
                {
                    wpsInprocessCount = 0;
                    /* lets sleep for some time */
                    sleep_for(800);
                    WIFIH_INFO(("carry_out_wps[WIFI_WPS_STATUS_SCANNING]"));
                }
                else
                {
                    /* lets sleep for some time */
                    sleep_for(1);

                    WIFIH_INFO(("carry_out_wps[WIFI_WPS_STATUS_IN_PROGRESS] Count[%d]",wpsInprocessCount));
                }

                WIFIH_INFO(("Checking the status[%d]",wpsState->state));
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_DRIVER_CARRIED_OUT_WPS);
                
                break;
            }
            else if(res == WIFI_WPS_STATUS_COMPLETED)
            {
                XWifiCredentials credentials;

                WIFIH_INFO(("WIFI_WPS_STATUS_COMPLETED"));

                wpsInprocessCount = 0;
                
                /* first get the credentials, disconnect and then fire the event as the drivers 
                would have already connected to the AP after the WPS session */
                memset(&credentials,0,sizeof(credentials));

                ifaceObject->wpsSMInfo.bCred = false; 

                if(ifaceObject->configOps->get_wps_credentials)
                {
                    res = ifaceObject->configOps->get_wps_credentials(ifaceObject->ifName,&credentials);
                    if(!res)
                    {
                        /* get credentials is successfull. Copy the credentials structure and disconnect from the A.P */
                        ifaceObject->wpsSMInfo.bCred = true;
                        memcpy(&ifaceObject->wpsSMInfo.wpsCredentials,&credentials,sizeof(credentials));

                        ifaceObject->configOps->disconnect(ifaceObject->ifName);
                    }

                    if(WIFI_STATE_STA_WPS_ENROLLING != ifaceObject->state)
                    {
                        WIFIH_INFO(("WIFI_WPS_TIMER_WALKTHROUGH Stopped!"));
                        /* stop the WPS walkthrough timer */
                        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_WALKTHROUGH, 0,NULL);

                        /* Stop new connection timer */
                        wifi_set_timer(ifaceObject->timerBaseIndex + WIFI_WPS_TIMER_IN_PROCESS,0,NULL);
                        WIFIH_INFO(("WIFI_WPS_TIMER_IN_PROCESS <- Stopped!"));

                        break;
                    }
                }

                WIFIH_INFO(("WPS_EVENT_SUCCESS"));
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_SUCCESS);
            }
            else if(res == WIFI_WPS_STATUS_FAILED)
            {
                WIFIH_INFO(("WPS_EVENT_FAILED"));
                wpsInprocessCount = 0;
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_FAILED);
            }
            else if(res == WIFI_WPS_STATUS_FAILED_NO_DEV)
            {
                WIFIH_INFO(("WPS_EVENT_FAILED"));
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_FAILED);
                wpsInprocessCount = 0;
                 /* the device has been plugged out. So delete the interface object for this interface */
                WIFIH_INFO(("The wifi interface is in the state WIFI_STATE_NO_DEV :  Deleting the object from the device list"));
                deleteWifiInterfaceObject(ifaceObject->ifName);
                ifaceObject = NULL;
            }
            else 
            {
                wpsInprocessCount = 0;
                WIFIH_INFO(("WPS_EVENT_IDLE"));
                wifi_wps_set_event(wpsSMInfo->ifName,WPS_EVENT_IDLE);
            }
        }
    }while(0);
    
    WIFIH_EXIT((wpsState->state));
    return wpsState;
}


