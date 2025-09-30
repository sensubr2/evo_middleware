/**
*   @file wifi_supp_pae_sm.h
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
*   -------------------------------------------------------------

*
*   This file is part of Wifi Supplicant state machine module.
*/

#ifndef _WIFI_SUPP_PAE_SM_H
#define _WIFI_SUPP_PAE_SM_H


#include "wifi_supp_sm.h"
#include "wifi_eap_buf.h"
#include "wifi_ie.h"
#include "wifi_connect_sm.h"
#include "wifi_eapol.h"


/**
*   @brief enum for port status
*   PORT_UNAUTHORIZED - Supplicant PAE port is not authorized
*   PORT_AUTHORIZED   - Supplicant PAE port is authorized
*/
enum port_status
{
    PORT_UNAUTHORIZED,
    PORT_AUTHORIZED
};



/**
*   @brief This enum represents the port control.
*   
*/
enum port_control
{
    PORT_CONTROL_AUTHORIZED,
    PORT_CONTROL_UNAUTHORIZED,
    PORT_CONTROL_AUTO
};



/**
*   @brief This enum represents the Supplicant PAE  events that can be generated
*   SUPP_PAE_EVENT_LOGOFF - this event is generated if the Supplicant PAE SM (state machine) should logoff
*   SUPP_PAE_EVENT_FORCE_AUTH - this event is generated if the Supplicant PAE SM should force authorize the PAE Port
*   SUPP_PAE_EVENT_FORCE_UNAUTH - this event is generated if the Supplicant PAE SM should force unauthorize the PAE Port
*   SUPP_PAE_EVENT_DISCONNECT  - this event is generated if the Supplicant PAE SM should disconnect from the Authenticator
*   SUPP_PAE_EVENT_HOLD  - this event is generated if the Supplicant PAE SM should go to state HELD
*   SUPP_PAE_EVENT_CONNECT - this event is generated if the Supplicant PAE SM should go to the CONNECT state
*   SUPP_PAE_EVENT_EAP_RECEIVED - this event is generated to receive the EAP frame
*   SUPP_PAE_EVENT_AUTHENTICATED - this event is generated if the Supplicant PAE SM should go to state AUTHENTICATED
*   SUPP_PAE_EVENT_EXTERNAL - this event is an external event and it is not related to the Supplicant PAE SM. This event is used by the 
*                             Wireless Extension (wext.c) module to generate the wext connect state machine events. 
*                             Please see wifi_connect_sm.h and wifi_wext_sm.h for more information on how this event is used
*   SUPP_PAE_EVENT_TIMER_EXPIRED - this event is generated when the registered timer with the Wifi timer module is expired
*   SUPP_PAE_EVENT_SUPP_FAILED - this event is generated if the Supplicant fails in authenticating with the Authenticator and 
*                                authorizing the PAE port
*   SUPP_PAE_EVENT_SUPP_SUCCESS - this event is generated if the Supplicant succeeds in authenticating with the Authenticator and 
*                                authorizing the PAE port
*   SUPP_PAE_EVENT_SUPP_TIMEOUT - this event is generated if the supplicant timesout waiting for an event
*   SUPP_PAE_EVENT_BACK_END   - this event is generated for the Supplicant Backend state machine. Supplicant SM passes this event
*                               to the Supplicant Backend SM
*   
*   SUPP_PAE_EVENT_INSTALL_KEYS - this event is generated if the WPA/WPA2 keys are derived and has to be installed on the wifi interface driver
*/
enum supp_pae_events
{
    SUPP_PAE_EVENT_LOGOFF,
    SUPP_PAE_EVENT_FORCE_AUTH,
    SUPP_PAE_EVENT_FORCE_UNAUTH,
    SUPP_PAE_EVENT_DISCONNECT,
    SUPP_PAE_EVENT_HOLD,
    SUPP_PAE_EVENT_CONNECT,
    SUPP_PAE_EVENT_EAP_RECEIVED,
    SUPP_PAE_EVENT_AUTHENTICATED,
    SUPP_PAE_EVENT_EXTERNAL,
    SUPP_PAE_EVENT_TIMER_EXPIRED,
    SUPP_PAE_EVENT_SUPP_FAILED,
    SUPP_PAE_EVENT_SUPP_SUCCESS,
    SUPP_PAE_EVENT_SUPP_TIMEOUT,
    SUPP_PAE_EVENT_BACK_END,
    SUPP_PAE_EVENT_INSTALL_KEYS,
    SUPP_PAE_EVENT_MAX
};


/**
*   @brief enum to represent the Supplicant BackEnd events
*   SUPP_PAE_BE_EVENT_INITIALISE - this event is generated to initialize the Backend SM
*   SUPP_PAE_BE_EVENT_IDLE          - this event is generated to put the Backend SM in IDLE state
*   SUPP_PAE_BE_EVENT_PROCESS_EAP   - this event is generated to process the received EAP message by the Backend SM
*   SUPP_PAE_BE_EVENT_SEND_EAP  - this event is generated to send the EAP message by the Backend SM
*   SUPP_PAE_BE_EVENE_RECEIVE_EAP - this event is generated to put to the BackEnd SM into RECEIVE_EAP state
*   SUPP_PAE_BE_EVENT_TIMEDOUT - this event is generated if timed out occured for a event 
*   SUPP_PAE_BE_EVENT_SUCCESS - this event is generated to indicate that the Supplicant Backend SM successfully carried out handshake protocol
*   SUPP_PAE_BE_EVENT_FAILED - this event is generated to indicate that the Supplicant Backedn SM failed 
*/

enum supp_pae_backend_events
{   
    SUPP_PAE_BE_EVENT_INITIALISE,
    SUPP_PAE_BE_EVENT_IDLE,
    SUPP_PAE_BE_EVENT_PROCESS_EAP,
    SUPP_PAE_BE_EVENT_SEND_EAP,
    SUPP_PAE_BE_EVENE_RECEIVE_EAP,
    SUPP_PAE_BE_EVENT_TIMEDOUT,
    SUPP_PAE_BE_EVENT_SUCCESS,
    SUPP_PAE_BE_EVENT_FAILED,
    SUPP_PAE_BE_EVENT_MAX
};





/**
*   @brief This enum represents the various states of the Wifi Supplicant PAE SM.
*   Please see the IEEE 802.1X section 8.2.11 for detailed information on the Supplicant State machine states
*
*   SUPP_PAE_STATE_LOGOFF - Supplicant SM is logged off
*   SUPP_PAE_STATE_DISCONNECTED - Wifi Supplicant SM is in disconnected state
*   SUPP_PAE_STATE_CONNECTING - Wifi Supplicant SM is in connecting state
*   SUPP_PAE_STATE_AUTHENTICATING - Wifi Supplicant SM is in authenticating state
*   SUPP_PAE_STATE_HELD - Wif Supplicant SM is in HELD state
*   SUPP_PAE_STATE_AUTHENTICATED - Wifi Supplicant SM in authenticated with the Authenticator
*   SUPP_PAE_STATE_RESTART - Wifi Supplicant SM is in RESTART state
*   SUPP_PAE_STATE_FORCE_AUTH - Wifi Supplicant SM is in Forced Authorized state
*   SUPP_PAE_STATE_FORCE_UNAUTH - Wifi Supplicant SM is in Forced UnAuthorized state
*/
enum supp_pae_states
{
    SUPP_PAE_STATE_LOGOFF,
    SUPP_PAE_STATE_DISCONNECTED,
    SUPP_PAE_STATE_CONNECTING,
    SUPP_PAE_STATE_AUTHENTICATING,
    SUPP_PAE_STATE_HELD,
    SUPP_PAE_STATE_AUTHENTICATED,
    SUPP_PAE_STATE_RESTART,
    SUPP_PAE_STATE_FORCE_AUTH,
    SUPP_PAE_STATE_FORCE_UNAUTH,
    SUPP_PAE_STATE_MAX
};

/**
*   WIFI_SUPP_PAE_INSTALL_ALL_KEYS - install all the keys - PTK and GTK
*   WIFI_SUPP_PAE_INSTALL_GTK_KEYS - install only GTK keys
*/
#define WIFI_SUPP_PAE_INSTALL_ALL_KEYS 1
#define WIFI_SUPP_PAE_INSTALL_GTK_KEYS 2

typedef struct wifi_supp_sm_info
{
    /**
        @brier pointer to interface name to which this supplicant state machine info is maintained
    */
    char *ifName;

    /**
        @brief wifi interface index
    */
    int ifIndex;
    
    /**
    @brief The current authorization state of the supplicant pae state machine.
    can take the value PORT_UNAUTHORIZED or PORT_AUTHORIZED
    */
    int8_t suppPortStatus;

    int suppState;

    
    /**
        @brief PAE l2 socket file descriptor
    */
    int paeL2SockFd;

    WifiHS_MSG_INFO hsMsgData;      /**< Handshake message data, containing the derived PTK */
    /* WifiEAPBuf *eapBuf; */
    struct ieattr *ieattr;          /**< ie attributes of the Access point. This needs to be sent in Handshake message 2 */
    
    
}WifiSuppSMInfo;

extern int wifi_supp_pae_set_event(const const char *ifName,int suppPaeEvent,int privEvent);

extern int wifi_init_supp_sm(const char *ifName);
extern int wifi_supp_init_handshake(const char *ifName);
extern int wifi_supp_handle_l2_packet(const char *ifName);
extern int wifi_supp_install_keys(const char *ifName, int event);
extern int wifi_supp_set_port_authorized(const char *ifName, int value);
extern int wifi_supp_logoff(const char *ifName);
extern int wifi_supp_clear_keys(const char *ifName);
extern int wifi_supp_set_state(const char *ifName, int suppState);

#endif
