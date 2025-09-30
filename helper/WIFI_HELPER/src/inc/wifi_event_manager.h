/**
*   @file wifi_event_manager.c
*
*
*   Copyright (c) NDS Limited 2012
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
*----------------------------------------------------------------------
*
*   This file provides the functionality to register clients with the Event Manager and add events to the event list 
*   for each client
*/


#ifndef _WIFI_EVENT_MANAGER_
#define _WIFI_EVENT_MANAGER_

#include "wifi_handler.h"


/**
*   @brief Structure to represent an event
*   @dataLength - length of the event
*   @data -   event data. 
*/
typedef struct wifi_em_event_data
{
    int dataLength;
    void *data;
}WifiEventData;


/**
*   @brief Event Handler function pointer. The registered client has to register an event handler which we
*          will be called when dispatching the event
*
*   @clientId - id of the client to whom this event belongs
*   @ifName   - wifi interface name to which this event belongs to
*   @eventData - event data
*/
typedef int (*wifi_event_handler)(uint32_t clientId, WifiEventData *eventData);


/**
*   @brief Structure to represent client of the Event Manager. A client which wants the services of the Event Manager
*          needs to register with the Event Manager, with a unique client Id and event handler. 
*          Client after registering can add an event to its Queue by calling the function wifi_em_add_event.
*          Wifi Manager thread calls the function to wifi_em_handle_event to process events in the Event Queue. While handling 
*          the event, the Event Handler of the event will be called to process the event.
*   @clientId - unique Id of the client
*   @eventHandler - Event Handler of the client to process the event. 
*/
typedef struct wifi_em_client
{
    uint32_t clientId;
    wifi_event_handler eventHandler;    
}WifiEMClient;



/**
*   @brief Function to register a client with the Event Manager
*   @param[in] emClient - Event manager client information containing client id and event handler
*
*   @return - returns 0 on success, -1 on failure
*/
extern int32_t wifi_em_add_client(WifiEMClient *emClient);

/**
*   @brief this function adds an event of the client to the event queue
*   @param[in] clientId - id of the client which this event belongs to.
*   @param[in] eventData - event data
*
*   @preequisite - the client should have first registered with the Event Manager using wifi_em_add_client
*   @return - returns 0 on success, -1 on failure
*/
extern int32_t wifi_em_add_event(uint32_t clientId, WifiEventData *eventData);

/**
*   @brief This function handles the first event in the Event Queue. Then Event Handler of the event will be called
*          to process it. WiFi Manager thread has to call this function to handle the events
*/
extern int32_t wifi_em_handle_event(void);

/**
*   @brief this function removes the client from the Event Manager client list
*   @param[in] clientId - the id of the client
*
*   @return - returns 0 on success, -1 on failure
*/
extern int32_t wifi_em_remove_client(uint32_t clientId);

/**
*   @brief This function deletes all the clients registered with the Event Manager
*   @return - returns 0 on success, -1 on failure
*/
extern void wifi_em_delete_clients(void);


/**
*   @brief This function clears all the events in the event queue pertaining to the clientId
*   @param[in] clientId - id of the client whose events in the event queue will not be processed
*/
extern void wifi_em_clear_events(uint32_t clientId);

/**
*   @brief This function deletes all the events in the event queue maintained by the Event Manager
*/
extern void wifi_em_delete_all_events(void);

#endif /* _WIFI_EVENT_MANAGER_ */

