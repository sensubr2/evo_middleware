/**
******************************************************************
* @file extractDeviceInfo.h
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
#ifndef __MOCK_NGI_EXTRACTWANIPCONNECTION_H__
#define __MOCK_NGI_EXTRACTWANIPCONNECTION_H__

#include "nds/ngi_common.h"
#include "nds/ngi_wanipconnection.h"
#include "libjson/cJSON.h"

typedef  struct
{
    uint32_t dev_handle;
    uint32_t *event;
} WANIP_EVENT_CONFIG_DEV_T;

cJSON *get_wanipconnection_global_json(void);
void set_wanipconnection_global_json_null(void);
uint32_t get_ngi_wanipconnection_client_event_mask(void);
int getWanipFifoClientFD(void);

typedef struct __ngi_wanipconnection_get_capabilities_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_get_capabilities_request_t;

typedef struct __ngi_wanipconnection_get_config_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_get_config_request_t;

typedef struct __ngi_wanipconnection_control_request_t
{
  NGIDevice dev;
  unsigned char enable;
/*  unit8_t enable; */
} ngi_wanipconnection_control_request_t;

typedef struct __ngi_wanipconnection_get_status_info_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_get_status_info_request_t;

typedef struct __ngi_wanipconnection_get_port_mapping_num_entries_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_get_port_mapping_num_entries_request_t;

typedef struct __ngi_wanipconnection_get_port_mapping_table_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_get_port_mapping_table_request_t;

typedef struct __ngi_wanipconnection_add_port_mapping_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_add_port_mapping_request_t;

typedef struct __ngi_wanipconnection_del_port_mapping_request_t
{
  NGIDevice dev;
} ngi_wanipconnection_del_port_mapping_request_t;

typedef struct ngi_wanipconnection_open_event_queue_request_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_open_event_queue_request_t;

typedef struct __ngi_wanipconnection_close_event_queue_request_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_close_event_queue_request_t;

typedef struct __ngi_wanipconnection_subscribe_events_func_request_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_subscribe_events_func_request_t;

typedef struct __ngi_wanipconnection_get_event_func_request_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_get_event_func_request_t;

typedef union __ngi_get_wanipconnection_request_t
{
    ngi_wanipconnection_get_capabilities_request_t ngi_get_capabilities_request;
    ngi_wanipconnection_get_config_request_t ngi_get_config_request;
    ngi_wanipconnection_control_request_t ngi_control_request;
    ngi_wanipconnection_get_status_info_request_t ngi_get_status_info_request;
    ngi_wanipconnection_get_port_mapping_num_entries_request_t ngi_get_port_mapping_num_entries_request;  
    ngi_wanipconnection_get_port_mapping_table_request_t  ngi_get_port_mapping_table_request;
    ngi_wanipconnection_add_port_mapping_request_t ngi_add_port_mapping_request;
    ngi_wanipconnection_del_port_mapping_request_t  ngi_del_port_mapping_request;
    ngi_wanipconnection_open_event_queue_request_t  ngi_open_event_queue_request;
    ngi_wanipconnection_close_event_queue_request_t  ngi_close_event_queue_request;
    ngi_wanipconnection_subscribe_events_func_request_t  ngi_subscribe_events_func_request;
    ngi_wanipconnection_get_event_func_request_t  ngi_get_event_func_request;
} ngi_get_wanipconnection_request_t;

typedef struct __ngi_wanipconnection_get_capabilities_response_t
{
NGIWANIPConnectionCapabilities capabilities;
} ngi_wanipconnection_get_capabilities_response_t;

typedef struct __ngi_wanipconnection_get_config_response_t
{
NGIWANIPConnectionConfig  config;
} ngi_wanipconnection_get_config_response_t;

typedef struct __ngi_wanipconnection_control_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_control_response_t;

typedef struct __ngi_wanipconnection_get_status_info_response_t
{
NGIWANIPConnectionStatusInfo statusInfo;
} ngi_wanipconnection_get_status_info_response_t;

typedef struct __ngi_wanipconnection_get_port_mapping_num_entries_response_t
{
 uint32_t nbEntries;
} ngi_wanipconnection_get_port_mapping_num_entries_response_t;

typedef struct __ngi_wanipconnection_add_port_mapping_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_add_port_mapping_response_t;

typedef struct __ngi_wanipconnection_get_port_mapping_table_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_get_port_mapping_table_response_t;

typedef struct __ngi_wanipconnection_del_port_mapping_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_del_port_mapping_response_t;

typedef struct __ngi_wanipconnection_open_event_queue__response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_open_event_queue__response_t;

typedef struct __ngi_wanipconnection_close_event_queue_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_close_event_queue_response_t;

typedef struct __ngi_wanipconnection_subscribe_events_func_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_subscribe_events_func_response_t;

typedef struct __ngi_wanipconnection_get_event_func_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wanipconnection_get_event_func_response_t;

typedef union __ngi_get_wanipconnection_response_t
{
    ngi_wanipconnection_get_capabilities_response_t ngi_get_capabilities_response;
    ngi_wanipconnection_get_config_response_t ngi_get_config_response;
    ngi_wanipconnection_control_response_t ngi_control_response;
    ngi_wanipconnection_get_status_info_response_t ngi_get_status_info_response;  
    ngi_wanipconnection_get_port_mapping_num_entries_response_t ngi_get_port_mapping_num_entries_response;  
    ngi_wanipconnection_get_port_mapping_table_response_t ngi_get_port_mapping_table_response;
    ngi_wanipconnection_add_port_mapping_response_t ngi_add_port_mapping_response; 
    ngi_wanipconnection_del_port_mapping_response_t  ngi_del_port_mapping_response;
    ngi_wanipconnection_open_event_queue__response_t ngi_open_event_queue_response;
    ngi_wanipconnection_close_event_queue_response_t ngi_close_event_queue_response;
    ngi_wanipconnection_subscribe_events_func_response_t  ngi_subscribe_events_func_response;
    ngi_wanipconnection_get_event_func_response_t  ngi_get_event_func_response;        
} ngi_get_wanipconnection_response_t;

/*Function to extract information from device info config file*/
NGI_STATUS
get_wanipconnection_config(char *api, ngi_get_wanipconnection_request_t * wanipconnection_request, 
ngi_get_wanipconnection_response_t * wanipconnection_response);

#endif                          /*  */
