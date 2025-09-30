/**
*   @file wifi_connect_sm.c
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
*------------------------------------------------------------------
*
*   This file is part of Wifi Connect State machine module.
*   Wifi Connect state machine is a small module which helps in maintaining the connect state machine of wifi interface configured as STA
*
*   Wifi Connect state machine module has two parts. One part is implemented by this file (aong with wifi_connect_sm.h) and the 
*   other part (which is the main part) has to be implemented by the Wifi Configuration driver module registered with
*   the Wifi Manager module. 
*  
*   For Wireless extension Configuration driver, wifi_wext_sm.c implements the other part. 
*  
*   This part of the module facilitates in the maintaining of the connect state machine of the wifi STA interface. Wifi Configuration driver should actually
*   maintain the connect state machine. 
*
*   Please see wifi_connect_sm.h for more information on WifiConnectSM structure
*/

#include "wifi_connect_sm.h"
#include "wifi_handler.h"
#include "wifi_manager.h"
#include <stdio.h>
#include "wifi_event_manager.h"
#include <errno.h>

static WifiConnectSM *connectSM = NULL;
static void wifi_connect_sm_add_event(WifiConnectSM *conSM, int8_t event);
static void wifi_connect_sm_do_action(WifiConnectSM *conSM);

typedef struct
{
    XWifiIfName ifName;
    int event;
}WifiConnectEvent;

/**
*   @brief This function sets the currentState of the ConnectSM object of the wireless interface - ifName
*   @param[in] ifName - name of the wireless interface
*   @param[in] state - state to be set
*/
void wifi_conn_sm_set_state(const XWifiIfName ifName, int8_t state)
{
    WIFIH_ENTER();

    do
    {
        connectSM = getWifiConnectSM(ifName);
        E_CND_BREAK((!connectSM));        
    
        WIFIH_INFO(("%s : state = %d",ifName,state));

        /* set the state */
        connectSM->currentState = state;
    }while(0);
    WIFIH_EXIT_VOID();
}

/**
* @brief This function returns the currentState stored in the ConnectSM object of the wireless interface - ifName
*/
uint8_t wifi_conn_sm_get_state(const XWifiIfName ifName)
{
    do
    {
        connectSM = getWifiConnectSM(ifName);
        E_CND_BREAK((!connectSM));        

        return connectSM->currentState;
    }while(0);
    

    return -1;
}



/**
*   @brief This function is called by the wifi_connect_event_handler. 
*          This function internally calls the registered event handler function (doaction). This event handler function should be
*          set by the Wifi Config driver at the initial stage. See the wifi_wext_init_connect_sm function (in wifi_wext_sm.c) for more info.
*/

static void wifi_connect_sm_do_action(WifiConnectSM *conSM)
{   
    if(conSM->doaction)
        conSM->doaction(conSM);
}


/**
*   @brief This function sets the currentEvent of the WificonnectSM to the event.
*          This function is called by the wifi_supp_pae_handler.c, since it has the WifiConnectSM object with in it
*/
static void wifi_connect_sm_add_event(WifiConnectSM *conSM, int8_t event)
{   
    conSM->currentEvent = event;
}


/**
*   @brief This function is registered as an Event Handler with the Event Manager. This function will be called by the 
*          Event Manager when an connect state machine event is added. This function processes the event by calling the function
*          wifi_connect_sm_do_action. 
*
*   @param[in] clientId - client id registered with the Event Manager
*   @param[in] ifName - wifi interface to which this event belongs to
*   @param[in] eventData - event data which has to be processed
*/
static int wifi_connect_event_handler(uint32_t clientId, WifiEventData *eventData)
{
    int res;
    WifiConnectSM *connectSM;
    WifiConnectEvent *connectEvent;

    do
    {
        res = -1;
        connectEvent = (WifiConnectEvent *)eventData->data;

        WIFIH_INFO(("Event to be handled is [%d]",connectEvent->event));
        connectSM = getWifiConnectSM(connectEvent->ifName);
        E_CND_BREAK((!connectSM));        

        /* add the event */
        wifi_connect_sm_add_event(connectSM, connectEvent->event);
        res = 0;

        /* handle the event */
        wifi_connect_sm_do_action(connectSM);
    }while(0);
    return res;    
}



/**
*   @brief This function registers with the Event Manager for the connect state machine event handling.
*   @param[in] ifName - wifi interface 
*/
int wifi_connect_init_event_handling(void)
{
    int res;     
    WifiEMClient connectClient;

    WIFIH_ENTER();
    /* use timerBaseIndex of the interface object as client id. This will be unique for each wifi inteface */
    connectClient.clientId =  WIFI_EM_CLIENT_ID_CONNECT;
    connectClient.eventHandler = wifi_connect_event_handler;
    
    /* register event handling with the event manager. Use ifaceObject->timerBaseIndex + WIFI_EM_CLIENT_ID_CONNECT as client id */
    res = wifi_em_add_client(&connectClient);

    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function adds an event into the Event Queue of the EventManager.
*          The event will be processed when the Wifi Manager thread calls the eventManager function wifi_em_handle_event
*/
int wifi_connect_add_event(const XWifiIfName ifName, int event)
{
    int32_t res;
    WifiIfaceObject *ifaceObject;
    WifiEventData eventData;
    WifiConnectEvent connectEvent;
    ifaceObject = getWifiInterfaceObject(ifName);
    if(ifaceObject)
    {
        memset(&eventData, 0, sizeof(eventData));
        memset(&connectEvent,0,sizeof(WifiConnectEvent));
        connectEvent.event = event;
        strncpy(connectEvent.ifName,ifName,strlen(ifName));

        eventData.data = (void *)&connectEvent;
        eventData.dataLength = sizeof(WifiConnectEvent);

        res = wifi_em_add_event(WIFI_EM_CLIENT_ID_CONNECT,&eventData);
    }
    else
    {
        WIFIH_INFO(("ifaceObject is NULL!!"));
        res = -1;
    }
    WIFIH_EXIT((res));

    return res;
}


void wifi_connect_clear_events(const XWifiIfName ifName)
{
    WifiIfaceObject *ifaceObject;

    ifaceObject = getWifiInterfaceObject(ifName);

    if(!ifaceObject)
        return; 

    wifi_em_clear_events(WIFI_EM_CLIENT_ID_CONNECT);    
}




