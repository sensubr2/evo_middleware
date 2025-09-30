/**
*
*/

#include "wifi_event_manager.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/**
*   @brief Structure to represent a client list
*   @client - client information
*   @next - next client in the list
*/
typedef struct wifi_event_client_list
{
    WifiEMClient client;
    struct wifi_event_client_list *next;
}WifiEventClientList;


/**
*   @brief Structure to represent an Eventlist
*   @clientId - id of the client to which this event belongs to
*   @bCleared - if this is set, then this event will not be processed
*   @eventData - event data
*   @next - next event in the event list
*/
typedef struct wifi_event_list
{
    uint32_t clientId;
    uint8_t  bCleared;
    WifiEventData eventData;
    struct wifi_event_list *next;
}WifiEventList;



static WifiEventClientList *eventClientListHead = NULL;
static WifiEventClientList *eventClientListTail = NULL;

static WifiEventList *eventListHead = NULL;
static WifiEventList *eventListTail = NULL;



static pthread_mutex_t wifi_em_mutex = PTHREAD_MUTEX_INITIALIZER;

static int wifi_em_dispatch_event(WifiEventList *eventList);


/**
*   @brief Function to register a client with the Event Manager
*   @param[in] ifName - name of the wifi interface
*   @param[in] emClient - Event manager client information containing client id and event handler
*
*   @return - returns 0 on success, -1 on failure
*/
int32_t wifi_em_add_client(WifiEMClient *emClient)
{
    WifiEventClientList *clientList;

    WIFIH_ENTER();
    clientList = WIFI_MALLOC(sizeof(WifiEventClientList));

    if(!clientList)
    {
        WIFIH_INFO(("malloc failed :"));
        return -1;
    }
    
    memset(clientList,0,sizeof(WifiEventClientList));

    clientList->client.clientId = emClient->clientId;
    clientList->client.eventHandler = emClient->eventHandler;


    clientList->next = NULL;

    pthread_mutex_lock(&wifi_em_mutex);
    if(eventClientListHead == NULL)
    {
        eventClientListHead = clientList;
        eventClientListTail = clientList;
    }
    else
    {
        eventClientListTail->next = clientList;
        eventClientListTail = clientList;
    }

    pthread_mutex_unlock(&wifi_em_mutex);

    WIFIH_EXIT_VOID();
    return 0;
}


/**
*   @brief this function adds an event of the client to the event queue
*   @param[in] clientId - id of the client which this event belongs to.
*   @param[in] eventData - event data
*
*   @preequisite - the client should have first registered with the Event Manager using wifi_em_add_client
*   @return - returns 0 on success, -1 on failure
*/
int32_t wifi_em_add_event(uint32_t clientId, WifiEventData *eventData)
{
    int32_t res;
    WifiEventList *eventList;

    WIFIH_ENTER();
    do
    {
        res = -1;

        eventList = WIFI_MALLOC(sizeof(WifiEventList));

        if(!eventList)
        {
            WIFIH_INFO(("WIFI_MALLOC failed :"));
            break;
        }

        memset(eventList,0,sizeof(WifiEventList));
        eventList->eventData.data = WIFI_MALLOC(eventData->dataLength);
        if(!eventList->eventData.data)
        {
            WIFIH_INFO(("WIFI_MALLOC failed.."));
            break;
        }

        /* copy the event data */
        WIFIH_INFO(("clientId = [%d] : eventLength = [%d]",clientId,eventData->dataLength));
        
        memcpy(eventList->eventData.data, eventData->data, eventData->dataLength);
        eventList->eventData.dataLength = eventData->dataLength;
        eventList->clientId = clientId;
        
        pthread_mutex_lock(&wifi_em_mutex);
        /* add at the end of the event list */
        if(eventListHead == NULL)
        {
            eventListHead = eventList;
            eventListTail = eventList;
        }
        else
        {
            eventListTail->next = eventList;
            eventListTail = eventList;
        }

        res = 0;
        pthread_mutex_unlock(&wifi_em_mutex);
        
    }while(0);

    WIFIH_EXIT((res));
    return res;
}



/**
*   @brief This function handles the first event in the Event Queue. Then Event Handler of the event will be called
*          to process it. WiFi Manager thread has to call this function to handle the events
*/
int32_t wifi_em_handle_event(void)
{
    int32_t res;
    WifiEventList *tmpList;
    do
    {
        res = -1;
        if(eventListHead == NULL)
        {
            break;
        }


        /* dispatch the message only if bCleared is 0 */
        if(!eventListHead->bCleared)
        {
            wifi_em_dispatch_event(eventListHead);
        }
        #ifdef WIFI_HELPER_DEBUG
        else
        {
            WIFIH_INFO(("Not handling the event for the client [%d]",eventListHead->clientId));
        }
        #endif
        /* now delete the event */
        pthread_mutex_lock(&wifi_em_mutex);
        tmpList = eventListHead;
        eventListHead = eventListHead->next;
        WIFI_FREE(tmpList->eventData.data);
        WIFI_FREE(tmpList);

        if(eventListHead == NULL)
            eventListTail = NULL;
        pthread_mutex_unlock(&wifi_em_mutex);

        res = 0;
    }while(0);

    return res;
}



/**
*   @brief this function removes the client from the Event Manager client list
*   @param[in] clientId - the id of the client
*
*   @return - returns 0 on success, -1 on failure
*/
int32_t wifi_em_remove_client(uint32_t clientId)
{
    int32_t res;
    WifiEventClientList *clientList;
    WifiEventClientList *prevList;

    clientList = eventClientListHead;    
    prevList = eventClientListHead;

    res = -1;
    
    while(clientList != NULL)
    {
        if(clientList->client.clientId == clientId)
        {
             WIFIH_INFO(("client Id [%d] found in the list",clientId));
            /*match found, */
            break;
        }
       
        prevList = clientList;
        clientList = clientList->next;
    }
    
    if(clientList)
    {
        pthread_mutex_lock(&wifi_em_mutex);
        /* check if the ifaceobject to be deleted is the first in the list */
        if(clientList == eventClientListHead)
        {
            /* it is the first object in the list */
            if(clientList->next == NULL)
            {
                /* there is only one object in the list */
                eventClientListHead = NULL;
                eventClientListTail = NULL;
            }
            else
            {
                /* move the Head to the 2nd object in the list */
                eventClientListHead = eventClientListHead->next;
            }
        }       
        else
        {
            /* client id object is either in the middle or the last one */
            prevList->next = clientList->next;
            if(clientList->next == NULL)
            {
                /* ifaceobject is the last in the list. Modify the Tail pointer to point to the previous one */
                eventClientListTail = clientList;
            }
        }

        WIFI_FREE(clientList);
        pthread_mutex_unlock(&wifi_em_mutex);
        res = 0;
    }

    return res;
    
}


/**
*   @brief This function deletes all the clients registered with the Event Manager
*   @return - returns 0 on success, -1 on failure
*/
void wifi_em_delete_clients(void)
{
    pthread_mutex_lock(&wifi_em_mutex);
    while(eventClientListHead)
    {
        eventClientListTail = eventClientListHead;
        eventClientListHead = eventClientListHead->next;
        WIFI_FREE(eventClientListTail);
    }

    eventClientListHead = NULL;
    eventClientListTail = NULL;
    pthread_mutex_unlock(&wifi_em_mutex);
}



static int wifi_em_dispatch_event(WifiEventList *eventList)
{
    int res = -1;
    WifiEventClientList *client;

    client = eventClientListHead;

    WIFIH_ENTER();
    while(client != NULL)
    {
        if(client->client.clientId == eventList->clientId)
        {
             WIFIH_INFO(("client Id [%d] found in the list",eventList->clientId));
            /*match found, */
            break;
        }

        client = client->next;
    }

    if(client)
    {
        if(client->client.eventHandler)
        {
            WIFIH_INFO(("Dispatching event to the client [%d]",eventList->clientId));
            client->client.eventHandler(client->client.clientId,&eventList->eventData);
            res = 0;
        }
    }

    WIFIH_EXIT((res));
    return res;
}


/**
*   @brief This function deletes all the events in the event queue maintained by the Event Manager
*/
void wifi_em_delete_all_events(void)
{
    WifiEventList *list;

    WIFIH_ENTER();
    pthread_mutex_lock(&wifi_em_mutex);
    while(eventListHead)
    {
        list = eventListHead;
        eventListHead = eventListHead->next;

        WIFI_FREE(list->eventData.data);
        WIFI_FREE(list);
    }
    eventListTail = NULL;
    pthread_mutex_unlock(&wifi_em_mutex);

    WIFIH_EXIT_VOID();
}


/**
*   @brief This function clears all the events in the event queue pertaining to the clientId
*   @param[in] clientId - id of the client whose events in the event queue will not be processed
*/
void wifi_em_clear_events(uint32_t clientId)
{
    WifiEventList *list;
    
    list = eventListHead;
  
    pthread_mutex_lock(&wifi_em_mutex);

    WIFIH_ENTER();
    WIFIH_INFO(("Events to be cleared for the client [%d]",clientId));

    while(list)
    {
        if(list->clientId == clientId)
        {
            /* this event needs to be cleared */
            list->bCleared = 1;
            WIFIH_INFO(("An event cleared for the client [%d]",clientId));
        }
        list = list->next;
    }

    pthread_mutex_unlock(&wifi_em_mutex);
    WIFIH_EXIT_VOID();
}



