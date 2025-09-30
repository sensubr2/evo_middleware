/**
*   @file wifi_wext_sm.c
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



#include "wifi_wext_brcm_sm.h"
#include "wifi_connect_sm.h"
#include "wifi_wext_brcm.h"
#include "wifi_manager.h"

enum wext_connect_events event;
enum wext_connect_states state;



/**
*   @brief wext connect state machine event handler
*          This is is a typical state machine table, in which for each state and event, the required action to be done is stored in table
*
*                               ASSOCIATE                   DISASSOCIATE            ASSOCIATED                  DISASSOCIATED               CHECK_FOR_AP
*                           ------------------------------------------------------------------------------------------------------------------------------------------------------ 
*                         |
*                         |                         |
*  NOT ASSOCIATED         |
*                         |  Associated with A.P    |    This is not likely         This is not likely          This is not likely          This is not likely                      |
*                         |                              to happen.So Do nothing    to happen.So Do nothing     to happen.So Do nothing     to happen.So Do nothing                 |
*                         |                         |                                                               
*                         |                                                                                                                                                         |
*                         |                         |
*                         |                                                                                                                                                         |
*                         |                         |
*                         |
*  ASSOCIATING            |  Associated with A.P    |   Dissociate with A.P         Associated with A.P         Disassociated with A.P      Check if associated with A.P            |              
*
*                         |                         |   Go to NOT_ASSOCIATED        Take necessary action       Start associating again     If associated go to ASSOCIATED          |
*                                                       stat                        depending on encryption                                 state
*                         |                         |                               type. If WPA/WPA2 be                                                                            |
*                                                                                   prepared for 4 way 
*                         |                         |                               handshake. Go to                                                                                |
*                                                                                   ASSOCIATED state
* 
*  CHECKING               |  Associated with A.P    |  Dissociate with A.P          Associated with A.P         Disassociated with A.P      Check if associated with A.P            |
*   
*                         |                         |  Go to NOT_ASSOCIATED         Take necessary action       Start associating again     If associated go to ASSOCIATED          |
*                                                      state                        depending on encryption     go to ASSOCIATING state     state
*                         |                         |                               type. If WPA/WPA2 be                                                                            |
*                                                                                   prepared for 4 way
*                         |                         |                               handshake. Go to                                                                                |
*                                                                                   ASSOCIATED state
* 
*  ASSOCIATED             | Associated with A.P     |  Dissociate with A.P          This is not likely          Disassociated with A.P      Check if it is not associated with A.P  |
*                                                                                   to happen.So Do nothing     Start associating again     If not associated, go to ASSOCIATING 
*                         |                            Go to NOT_ASSOCIATED                                     go to ASSOCIATING state     state                                   |
*                                                      state                             
*                          --------------------------------------------------------------------------------------------------------------------------------------------------------
*/
void (* wifi_wext_conn_state_table[WEXT_MAX_STATES][WEXT_MAX_EVENTS])(char *) = {
        {wifi_wext_associate_with_ap, wifi_wext_donothing,            wifi_wext_donothing,          wifi_wext_donothing,             wifi_wext_donothing},              /*STATE_WEXT_NOT_ASSOCIATED */
        {wifi_wext_associate_with_ap, wifi_wext_disassociate_with_ap, wifi_wext_associated_with_ap, wifi_wext_associate_with_ap,     wifi_wext_trigger_internal_scan},        /*STATE_WEXT_ASSOCIATING */
        {wifi_wext_associate_with_ap, wifi_wext_disassociate_with_ap, wifi_wext_donothing,          wifi_wext_disassociated_with_ap, wifi_wext_donothing},    /*STATE_WEXT_ASSOCIATED */
        {wifi_wext_associate_with_ap, wifi_wext_disassociate_with_ap, wifi_wext_donothing,          wifi_wext_donothing,             wifi_wext_donothing},    /*STATE_WEXT_SCANNING_INTERNAL */
};


/**
*   @brief This function is wext connect state machine event handler function.
*          This function is called by wifi_connect_sm.c when the wext connect state machine event is generated.
*          This function processes the event by calling the appropriate function in the wifi_wext_conn_state_table array.
*/
static void wifi_wext_conn_do_action(void *data)
{
    WifiConnectSM *connectSM = (WifiConnectSM *)data;

    if(connectSM->currentEvent >= EVENT_WEXT_ASSOCIATE && connectSM->currentEvent < WEXT_MAX_EVENTS)
    {       
        event = connectSM->currentEvent;
        state = connectSM->currentState;

        /*for now, just clear the event */
        connectSM->currentEvent = WEXT_MAX_EVENTS;
        
        WIFIH_INFO(("current State = [%d] : Current Event = [%d]",state,event));

        /* call the appropriate function from the state table array for the state and event */
        wifi_wext_conn_state_table[state][event](connectSM->ifName);
        connectSM->callTime = time(NULL);
        
    }   
    else
    {
        if(connectSM->currentState != STATE_WEXT_NOT_ASSOCIATED && connectSM->currentState != STATE_WEXT_ASSOCIATED)
        {
            /*if the state machine is stuck for a long time, need to restart it */
            if(time(NULL) - connectSM->callTime > 5) /*5 seconds */
            {
                WIFIH_INFO(("State machine is stuck for more than 5 seconds, restarting it"));
                connectSM->currentEvent = EVENT_WEXT_DISASSOCIATED;
            }
        }
        else if(connectSM->currentState == STATE_WEXT_ASSOCIATED)
        {
            #if 0
            if(time(NULL) - connectSM->callTime > 5) /*5 seconds */
            {
                /*set the event to EVENT_WEXT_CHECK_FOR_AP, just to check the health of the association with the access point */
                connectSM->currentEvent = EVENT_WEXT_CHECK_FOR_AP ;
            }
            #endif
        }
    }
}



/**
*   @brief This function initializes the wext connect state machine.
*          This function gets the WifiConnectSM for the wifi interface - ifName and sets
*          the WifiConnectSM object to appropriate values. It also sets the wext connect state machine
*          event handler function wifi_wext_conn_do_action in the doaction function pointer of WifiConnectSM object
*/
void wifi_wext_brcm_init_connect_sm(const XWifiIfName ifName)
{
    WifiIfaceObject *ifaceObject;
    WifiConnectSM *connectSM = (WifiConnectSM *)getWifiConnectSM(ifName);

    WIFIH_ENTER();

    ifaceObject = getWifiInterfaceObject(ifName);
    if(!connectSM)
    {
        WIFIH_INFO(("getWifiInterfaceSM returned NULL"));
        return;
    }

    if(connectSM->doaction)
    {
        /* wifi connect state machine is already initialized */
        WIFIH_INFO(("connectSM for %s already initialized",ifName));
        return;
    }

    connectSM->ifName = ifaceObject->ifName;
    
    /* set the current wifi connect state machine state to NOT_ASSOCIATED */
    connectSM->currentState = STATE_WEXT_NOT_ASSOCIATED;
    connectSM->currentEvent = WEXT_MAX_EVENTS;
    connectSM->maxEvents = WEXT_MAX_EVENTS;
    connectSM->maxStates = WEXT_MAX_STATES;

    /* set the event handler function */
    connectSM->doaction = wifi_wext_conn_do_action;
    
    WIFIH_EXIT_VOID();
}

