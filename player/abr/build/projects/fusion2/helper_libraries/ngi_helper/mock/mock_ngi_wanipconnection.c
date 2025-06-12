/**
 ******************************************************************
 * @file mock_ngi_deviceinfo.c
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <assert.h>
#include <arpa/inet.h>
#include <string.h>
#include <netinet/in.h>
 
#include <nds/ngi_wanipconnection.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_wanipconnection.h"
#include "extractWanipconnection.h"
#include "mocks_priv.h"
#include "mocks_priv.h"
#include "ngi_mock_dynamic.h"

extern NGI_STATE mock_ngi_state;

#define READ_FD     (0)
#define WRITE_FD    (1)
#define TRUE 1
#define FALSE 0
#define NGI_WANIPCONNECTION_CLIENT_PIPE_FILE "/fifo/wanipconnection_client_pipe"


int add_port_mapping_entry(NGIPortMappingList_t **head_ngi_port_mapping,NGIPortMapping *portMapping);
int delete_port_mapping_entry(NGIPortMappingList_t **head_ngi_port_mapping,const NGIPortMapping *portMapping);
int get_port_mapping_table_size(NGIPortMappingList_t *head_ngi_port_mapping);
int get_port_mapping_entries_table(NGIPortMappingList_t *head_ngi_port_mapping,
        NGIPortMapping *const portMappingTable, uint32_t nbEntries);
extern int ngi_mock_createPipe(int pipe_fd[2],char *fifo_name);

static int gWanip_connection_status = -1;
static int gEvent_queue_opened;
static int g_wanipconnection_capabilities_obtained;
static int gwanipconnection_events_supported;

/**
 *   @brief to store the event queue file descriptors
 *
 *   [0] - stores the read fd
 *   [1] - stores the write fd
 */
static int ngi_wanipconnection_client_pipe_fd[2]      = {(-1),(-1)};
/**
note: Not creating mutex for event mask, as we want to pickup the latest
mask for verifying events before triggered. Client can set the mask at any time.
Latest mask is taken for verification before event is posted.
*/
static uint32_t ngi_wanipconnection_client_event_mask = 0u; /*stores the event mask.*/

uint32_t get_ngi_wanipconnection_client_event_mask(void)
{
    return ngi_wanipconnection_client_event_mask;
}

/*Add an entry into port mapping table*/
int add_port_mapping_entry(NGIPortMappingList_t **head_ngi_port_mapping,NGIPortMapping *portMapping)
{
    int found = 0;
    NGIPortMappingList_t *listElement = *head_ngi_port_mapping, *prevElement = NULL;
    NGIPortMappingList_t *newlistElement = NULL;

    NGI_MOCKS_ENTER();

    newlistElement = malloc(sizeof(NGIPortMappingList_t));
    if(newlistElement != NULL)
    {
        memset(newlistElement,0,sizeof(NGIPortMappingList_t));

        newlistElement->portMapping = (NGIPortMapping *)malloc(sizeof(NGIPortMapping));
        if(newlistElement->portMapping != NULL)
        {
            memset(newlistElement->portMapping,0,sizeof(NGIPortMapping));
            memcpy((newlistElement->portMapping),portMapping,sizeof(NGIPortMapping));
        }
        else
        {
            NGI_MOCKS_ERROR(("malloc failed for size = %d. errno = %d\n",sizeof(NGIPortMapping),errno));
            free(newlistElement);
            return -1;
        }
        newlistElement->next = NULL;
    }
    else
    {
        NGI_MOCKS_ERROR(("malloc failed for size = %d. errno = %d\n",sizeof(NGIPortMappingList_t),errno));
        return -1;
    }

    if(*head_ngi_port_mapping == NULL) /*No entry exists in the table, add at the begining.*/
    {
        *head_ngi_port_mapping = newlistElement;

    }
    else
    {
        while (listElement)
        {
            /*If there is already a port mapping entry for the specified remoteHost,
              externalPort and protocol fields of the portMapping structure,
              the new entry overwrites the existing entry instead.*/

            if(0 == memcmp(&(listElement->portMapping->remoteHost),&(portMapping->remoteHost),sizeof(NGIIpAddress)) &&  \
                    (listElement->portMapping->externalPort == portMapping->externalPort) && \
                    (listElement->portMapping->protocol == portMapping->protocol))
            {
                found = 1; /*Entry is alredy present in the table*/
                break;
            }
            prevElement = listElement;
            listElement = listElement->next;
        }
        if(1 == found) /*Entry is alredy present in the table*/
        {
            memcpy((listElement->portMapping),portMapping,sizeof(NGIPortMapping)); /*overwiting*/
            free(newlistElement->portMapping);
            free(newlistElement);
        }
        else
        {
            prevElement->next = newlistElement;   /*Add the new entry at the end of the table*/
        }
    }
    NGI_MOCKS_EXIT(0);
    return 0;
}

/*Delete an entry from port mapping table*/
int delete_port_mapping_entry(NGIPortMappingList_t **head_ngi_port_mapping,const NGIPortMapping *portMapping)
{
    int found = 0;
    NGIPortMappingList_t *listElement = NULL, *prevElement = NULL;

    NGI_MOCKS_ENTER();

    if(*head_ngi_port_mapping == NULL)
    {
        NGI_MOCKS_ERROR(("No Entries in the table."));
        return -1;
    }
    else
    {
        listElement = prevElement = *head_ngi_port_mapping;
        while (listElement)
        {

            if(0 == memcmp(&(listElement->portMapping->remoteHost),&(portMapping->remoteHost),sizeof(NGIIpAddress)) &&
                    (listElement->portMapping->externalPort == portMapping->externalPort) &&
                    (listElement->portMapping->protocol == portMapping->protocol))
            {
                found = 1;
                break;
            }
            prevElement = listElement;
            listElement = listElement->next;
        }
        if(1 == found)
        {
            if(listElement == prevElement)
                *head_ngi_port_mapping = listElement->next;
            else
            prevElement->next = listElement->next;
            free(listElement);
        }
        else
        {
            NGI_MOCKS_ERROR(("Entry is not found in the list."));
            return -1;
        }
    }
    NGI_MOCKS_EXIT(0);
    return 0;
}

/*Get the port mapping table size*/
int get_port_mapping_table_size(NGIPortMappingList_t *head_ngi_port_mapping)
{
    int count =0;
    NGIPortMappingList_t *listElement = head_ngi_port_mapping;

    NGI_MOCKS_ENTER();

    if(head_ngi_port_mapping == NULL)
    {
        return 0;
    }
    else
    {
        while (listElement)
        {
            listElement = listElement->next;
            count++;
        }
    }
    NGI_MOCKS_EXIT(count);
    return count;
}

/*Copy the elements from the list into user structure*/
int get_port_mapping_entries_table(NGIPortMappingList_t *head_ngi_port_mapping,
        NGIPortMapping *const portMappingTable, uint32_t nbEntries)
{
    int table_size;
    NGIPortMappingList_t *listElement = head_ngi_port_mapping;
    NGIPortMapping *temp_portMapping = portMappingTable;
    int entry_num=0;

    NGI_MOCKS_ENTER();

    table_size = get_port_mapping_table_size(head_ngi_port_mapping);
    NGI_MOCKS_INFO(("Requested entries = %d table size = %d\n",nbEntries,table_size));
    if( table_size < nbEntries)
    {
        NGI_MOCKS_ERROR(("Requested num of entries(%d) not present in the table. Table size = %d\n",  \
         nbEntries,table_size));
        return -1;
    }

    for(entry_num=1;entry_num <= nbEntries && listElement;nbEntries++)
    {
        memcpy(temp_portMapping,listElement->portMapping,sizeof(NGIPortMapping));
        temp_portMapping++;
        listElement = listElement->next;
    }
    NGI_MOCKS_EXIT(0);
    return 0;
}

/*Get the capabilities of a WAN IP device. */
NGI_STATUS ngi_wanipconnection_get_capabilities_func (
        const NGIDevice *dev,
        NGIWANIPConnectionCapabilities * const capabilities)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
	        status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WANIPCONNECTION_CAPABILITIES,(void *)dev,capabilities);
            ngi_response.ngi_get_capabilities_response.capabilities = *capabilities;

            if(status != NGI_STATUS_OK)
            {
                ngi_request.ngi_get_capabilities_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_get_capabilities", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));            
            }
            if(status == NGI_STATUS_OK)
            {
                memcpy(capabilities,&(ngi_response.ngi_get_capabilities_response.capabilities), \
                 sizeof(NGIWANIPConnectionCapabilities));

                device_state = get_device_from_list_by_value(*dev);
                device_state->state |= NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED;
                g_wanipconnection_capabilities_obtained = TRUE;

                NGI_MOCKS_INFO(("capabilities = 0x%x",ngi_response.ngi_get_capabilities_response.capabilities.features));

                memcpy(&(device_state->capabilities),&(ngi_response.ngi_get_capabilities_response.capabilities),  \
                        sizeof(NGIWANIPConnectionCapabilities));

                if(device_state->capabilities.features & NGI_WANIPCONNECTION_FEATURE_EVENTS)
                    gwanipconnection_events_supported = TRUE;
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;

}

/*Retrieve the WAN IP Connection Configuration*/
NGI_STATUS  ngi_wanipconnection_get_config_func( const NGIDevice *dev,
        NGIWANIPConnectionConfig *const config )
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
	        status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WANIPCONNECTION_CONFIG,(void *)dev,config);
            ngi_response.ngi_get_config_response.config = *config;

            if(status != NGI_STATUS_OK)
            {            
                ngi_request.ngi_get_config_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_get_config", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
            }
            if(status == NGI_STATUS_OK)
            {
                memcpy(config,&(ngi_response.ngi_get_config_response.config),sizeof(NGIWANIPConnectionConfig));
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;

}

/* Set the connection enable state. */
NGI_STATUS  ngi_wanipconnection_control_func( const NGIDevice *dev,
        uint8_t enable )
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);

            if(device_state->state & NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED && \
                    device_state->capabilities.features & NGI_WANIPCONNECTION_FEATURE_CONTROL)
                /* The capabilities of the WAN IP device have been queried and control is supported.*/
            {
                ngi_request.ngi_control_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_control", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
            }
        }
    }

    NGI_MOCKS_EXIT(status);
    return status;
}

/* Retrieve the connection status. */
NGI_STATUS  ngi_wanipconnection_get_status_info_func( const NGIDevice *dev,
        NGIWANIPConnectionStatusInfo *const statusInfo )
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
	        status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WANIPCONNECTION_STATUS_INFO,(void *)dev,statusInfo);
            ngi_response.ngi_get_status_info_response.statusInfo = *statusInfo;
            if(status == NGI_STATUS_OK)
                printf("get_status_info:Dynamic value updated:%d ",statusInfo->connectionStatus);
                printf("anil get_status_info:Dynamic value updated:%d ",statusInfo->connectionStatus);

            if(status != NGI_STATUS_OK)
            {            
                ngi_request.ngi_get_status_info_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_get_status_info", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
            
                if(status == NGI_STATUS_OK)
                {
                    memcpy(statusInfo,&(ngi_response.ngi_get_status_info_response.statusInfo), \
                     sizeof(NGIWANIPConnectionStatusInfo));

		    if(gWanip_connection_status != -1)
		    {		    
	                    /*Connection status value is set
	                    1) whenver client calls connection_control() to enable/disable connection,
	                    2) according to the events(generated by previous call), whenever client calls get event
	                    This shows the latest connection status.*/
        	            statusInfo->connectionStatus = gWanip_connection_status;
		    }
#if 0
                    /*We assume last call to connection control is success
                    because client is expecting NGI_STATUS_OK as return status value*/
                    statusInfo->lastConnectionError = NGI_WANIPCONNECTION_ERROR_NONE;
                    statusInfo->uptime = 0;
#endif
                }
                else if(status == NGI_STATUS_CONNECTION_ERROR)
                {
                    /*Client wants to verify all possible error conditions by
                    configuring json file*/
                    memcpy(statusInfo,&(ngi_response.ngi_get_status_info_response.statusInfo), \
                     sizeof(NGIWANIPConnectionStatusInfo));
                }
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/* Get the number of port mapping entries.*/
NGI_STATUS  ngi_wanipconnection_get_port_mapping_num_entries_func ( const NGIDevice *dev,
        uint32_t *const nbEntries)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);

            if(device_state->state & NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED && \
                    device_state->capabilities.features & NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING)
                /* The capabilities of the WAN IP device have been queried and port mapping is supported.*/
            {
                ngi_request.ngi_get_port_mapping_num_entries_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_get_port_mapping_num_entries", \
                        &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
                if(status == NGI_STATUS_OK)
                {
                    *nbEntries = get_port_mapping_table_size(device_state->head_ngi_port_mapping);

                    /*Set the device state as the number of port mapping entries has been queried*/
                    device_state->state |= NGI_STATE_DEVICE_WANIPCONNECTION_NUMBER_OF_PORT_MAPPING_ENTRIES_OBTAINED;
                }
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/*Creates a new port mapping or overwrites an existing port mapping*/
NGI_STATUS  ngi_wanipconnection_add_port_mapping_func (
        const NGIDevice *dev,
        const NGIPortMapping *portMapping )
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);

            if(device_state->state & NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED && \
                    device_state->capabilities.features & NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING)
                /* The capabilities of the WAN IP device have been queried and port mapping is supported.*/
            {
                ngi_request.ngi_add_port_mapping_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_add_port_mapping", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
                if(status == NGI_STATUS_OK)
                {
                    /*Add entry into the table*/
                    ret = add_port_mapping_entry(&(device_state->head_ngi_port_mapping),(NGIPortMapping *)portMapping);
                    if(ret == 0)
                        status = NGI_STATUS_OK;
                    else
                        status = NGI_STATUS_FAILURE;
                }
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/*Deletes an existing port mapping*/
NGI_STATUS  ngi_wanipconnection_del_port_mapping_func(
        const NGIDevice *dev,
        const NGIPortMapping *portMapping )
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);

            if(device_state->state & NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED && \
                    device_state->capabilities.features & NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING)
                /* The capabilities of the WAN IP device have been queried and port mapping is supported.*/
            {

                ngi_request.ngi_del_port_mapping_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_del_port_mapping", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
                if(status == NGI_STATUS_OK)
                {
                    /*Delete entry into the table*/
                    ret = delete_port_mapping_entry(&device_state->head_ngi_port_mapping,portMapping);
                    if(ret == 0)
                        status = NGI_STATUS_OK;
                    else
                        status = NGI_STATUS_FAILURE;
                }
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/*Retrieve all the port mapping entries.*/
NGI_STATUS  ngi_wanipconnection_get_port_mapping_table_func( const NGIDevice *dev,
        NGIPortMapping *const portMappingTable,
        uint32_t nbEntries)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);

            if(device_state->state & NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED && \
                    device_state->capabilities.features & NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING  &&  \
                    device_state->state & NGI_STATE_DEVICE_WANIPCONNECTION_NUMBER_OF_PORT_MAPPING_ENTRIES_OBTAINED &&
                    (get_port_mapping_table_size(device_state->head_ngi_port_mapping)))
                /* The capabilities of the WAN IP device have been queried and port mapping is supported.
                   The number of port mapping entries has been queried and at least one port mapping is available*/
            {

                ngi_request.ngi_get_port_mapping_table_request.dev = *dev;

                status = get_wanipconnection_config("ngi_wanipconnection_get_port_mapping_table", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
                if(status == NGI_STATUS_OK)
                {
                    /*Copy the entries from table to user input structure.*/
                    ret = get_port_mapping_entries_table(device_state->head_ngi_port_mapping,portMappingTable,nbEntries);
                    if(ret == 0)
                        status = NGI_STATUS_OK;
                    else
                        status = NGI_STATUS_FAILURE;
                }
            }
        }
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/*Open the event queue and return a file descriptor to the client.
  The file descriptor can be used to poll for events from this API library*/
NGI_STATUS  ngi_wanipconnection_open_event_queue_func(int *const fd)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    int res;
    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    NGI_MOCKS_ENTER();

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_WAN_IP_CONNECTION);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            if(gEvent_queue_opened == FALSE)
            {
                status = get_wanipconnection_config("ngi_wanipconnection_open_event_queue", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
                if(status == NGI_STATUS_OK)
                {
                    /* create pipe for passing device notification to client */
                    res = ngi_mock_createPipe(ngi_wanipconnection_client_pipe_fd, \
                        NGI_WANIPCONNECTION_CLIENT_PIPE_FILE); 

                    /* in case of error return NGI_STATUS_NO_MEMORY */
                    if (res != 0){
                        errno = ENOMEM;
                        NGI_MOCKS_ERROR(("ENOMEM: returning NGI_STATUS_NO_MEMORY"));
                        return (NGI_STATUS_NO_MEMORY);
                    }

                    NGI_MOCKS_INFO(("open client_pipe fd[r]:%d, fd[w]:%d",
                                ngi_wanipconnection_client_pipe_fd[READ_FD],
                                ngi_wanipconnection_client_pipe_fd[WRITE_FD]));

                    /* return the FD. The client will listen for notifications on this FD.*/
                    *fd = ngi_wanipconnection_client_pipe_fd[READ_FD];
                    gEvent_queue_opened = TRUE;
                }
            }
        }
    }

    NGI_MOCKS_EXIT(status);
    return status;
}

int getWanipFifoClientFD(void)
{
    return ngi_wanipconnection_client_pipe_fd[WRITE_FD];
}

/*Closes the event queue.*/
NGI_STATUS  ngi_wanipconnection_close_event_queue_func(
        const int fd)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    NGI_MOCKS_ENTER();

    if(gEvent_queue_opened == TRUE)
    {
        /*TODO: The client is not polling the event queue file descriptor.*/
        status = get_wanipconnection_config("ngi_wanipconnection_close_event_queue", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
            close (fd);
            close (ngi_wanipconnection_client_pipe_fd[WRITE_FD]);
            ngi_wanipconnection_client_pipe_fd[WRITE_FD] = -1;
            
            /*Reset the required varaibles*/
            ngi_wanipconnection_client_event_mask = 0;
            gEvent_queue_opened = FALSE;

        }
    }
    NGI_MOCKS_EXIT(status);
    return status;

}

/*Subscribe to the events that the API library can generate.*/
NGI_STATUS  ngi_wanipconnection_subscribe_events_func(
        const int fd,
        const uint32_t events)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    NGI_MOCKS_INFO(("Subscribe: fd = %d events = %d \n",fd,events));

    if(gEvent_queue_opened == TRUE)
    {
        status = get_wanipconnection_config("ngi_wanipconnection_subscribe_events", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
            ngi_wanipconnection_client_event_mask = events;
        }
    }

    NGI_MOCKS_EXIT(status);
    return status;

}

/*Retrieves an event.*/
NGI_STATUS  ngi_wanipconnection_get_event_func(
        const int fd,
        NGIWANIPConnectionEvent * const event)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    ngi_get_wanipconnection_request_t ngi_request;
    ngi_get_wanipconnection_response_t ngi_response;
    NGIWANIPConnectionEvent wanip_event;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_wanipconnection_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_wanipconnection_response_t));

    if(gEvent_queue_opened == TRUE)
    {
        status = get_wanipconnection_config("ngi_wanipconnection_get_event", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wanipconnection.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
            /* Since thee data that is written to the pipe is allways in size of XHotplugEvent.
               We check if the size of the data we read from the queue is the same size */
            if ( (sizeof(NGIWANIPConnectionEvent)) == (read(fd,&wanip_event,sizeof(NGIWANIPConnectionEvent))) ){
                event->event = wanip_event.event;

                switch(wanip_event.event)
                {
                    case NGI_WANIPCONNECTION_EVENT_UNCONFIGURED:
                        gWanip_connection_status = NGI_WANIPCONNECTION_STATUS_UNCONFIGURED;
                        break;
                    case NGI_WANIPCONNECTION_EVENT_CONNECTING:
                        gWanip_connection_status = NGI_WANIPCONNECTION_STATUS_CONNECTING;
                        break;
                    case NGI_WANIPCONNECTION_EVENT_CONNECTED:
                    case NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR:
                        gWanip_connection_status = NGI_WANIPCONNECTION_STATUS_CONNECTED;
                        break;
                    case NGI_WANIPCONNECTION_EVENT_DISCONNECTING:
                        gWanip_connection_status = NGI_WANIPCONNECTION_STATUS_DISCONNECTING;
                        break;
                    case NGI_WANIPCONNECTION_EVENT_DISCONNECTED:
                        gWanip_connection_status = NGI_WANIPCONNECTION_STATUS_DISCONNECTED;
                        break;
                    default:
                        gWanip_connection_status = NGI_WANIPCONNECTION_STATUS_LASTVALUE;
                }

                event->device.handle = wanip_event.device.handle;
            }
        }
        NGI_MOCKS_EXIT(status);
        return status;

    }
    return status;
}



