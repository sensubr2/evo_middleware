/**
*   @file wifi_connect_sm.h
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
*-------------------------------------------------------------
*
*   This file is part of Wifi Connect state machine module. 
*  
* 
*
*/

#ifndef _WIFI_CONNECT_SM_H_
#define _WIFI_CONNECT_SM_H_

#include <time.h>
#include <net/if.h>
#include "nds/xwifi.h"

/**
*   @brief state machine function pointer. This function will be called when a new event occurs
*/
typedef void (*sm_fnptr)(void *);


/**
*   @brief Structure to maintain the connect state machine.
*          This structure is embedded inside the WifiIfaceSTA structure. 
*
*          Wifi Configuration driver (for example wifi_wext.c) can retrieve the connect state machine object by calling 
*          the function getWifiConnectSM (please see wifi_handler.c).
*           
*          The variables of this structure should be filled in appropriately by the Wifi Configuration driver at the beginning.
*          Please see the function wifi_wext_init_connect_sm (in wifi_wext_sm.c).
*
*   @params
*       - maxEvents - the number of events the wifi Config driver connect state machine supports. Please see the wifi_wext_sm.c for more info
*       - maxStates - the number of states the wifi Config driver connect state machine supports
*       - currentEvent - the current event of the wifi Config driver connect state machine
*       - currentState - the current state of the wifi Config driver connect state machine
*       - callTime -     this variable can be used to store  the latest call time when the doaction function was called. 
*       - doaction -     this function pointer will be called when a new wifi Config driver connect event is generated. 
*       - ifName   -     interface name to which this connect state machine object belongs to
*/
typedef struct wifi_connect_sm
{
    int8_t maxEvents;
    int8_t maxStates;
    int8_t currentEvent;
    int8_t currentState;
    time_t  callTime;   
    sm_fnptr doaction;
    char *ifName;
}WifiConnectSM;

/**
*   @brief This function initializes the connect state machine Event handling.
*           This function registers with the Event Manager to add the event related to the connect state machine.
*   @param[in] ifName - wifi interface whose connect state machine to be initialized
*
*   @return - returns 0 on success, -1 on failure
*/
extern int wifi_connect_init_event_handling(void);

/**
*   @brief This function sets the state of the connect state machine of the wifi interface
*   @param[in] ifName - interface name whose state has to be state
*   @param[in] state -  new state to be set
*/
extern void wifi_conn_sm_set_state(const XWifiIfName ifName, int8_t state);


/**
*   @brief This function returns the present state of the wifi interface
*/
extern uint8_t wifi_conn_sm_get_state(const XWifiIfName ifName);

/**
*   @brief This function adds connect state machine event into the event queue of the Event Manager
*
*   @param[in] ifName - wifi interface to which this event belongs to
*   @param[in] event - Connect state machine event to be added
*
*   @return - returns 0 on success, -1 on failure
*/    
extern int wifi_connect_add_event(const XWifiIfName ifName, int event);

/**
*   @brief This function clears all the events of the wifi interface present in the EventQueue of the Event Manager
*/
extern void wifi_connect_clear_events(const XWifiIfName ifName);

#endif
/* end of file */

