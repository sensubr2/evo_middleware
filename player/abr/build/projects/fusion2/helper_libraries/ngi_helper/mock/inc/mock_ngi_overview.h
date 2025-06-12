/**
******************************************************************
* @file mock_ngi_overview.h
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
#ifndef __NGI_MOCK_MOCKNGICOMMON_H__
#define  __NGI_MOCK_MOCKNGICOMMON_H__

#include <stdio.h>
#include <nds/ngi_common.h>
#include <nds/ngi_wanipconnection.h>
#include <nds/ngi_wifi.h>
#include "extractOverview.h"
#include <nds/ngi_lanhost.h>
#include "singleLinkList.h"

/* Definitions for State machine for the MOCK
*/
typedef uint32_t NGI_STATE;

/*NGI STATES for the Entire SYSTEM*/
#define NGI_STATE_UNINITALIZED 				(0x0001)
#define NGI_STATE_INITALIZED					( NGI_STATE_UNINITALIZED << 1)
#define NGI_STATE_CONNECTED					( NGI_STATE_UNINITALIZED << 2)
#define NGI_STATE_NUM_DEVICE_OBTAINED		( NGI_STATE_UNINITALIZED << 3)


/* NGI STATE for each service*/
#define NGI_STATE_SERVICE_VERSION_OBTAINED	( NGI_STATE_UNINITALIZED << 9)
#define NGI_STATE_SERVICE_VT_OBTAINED		(NGI_STATE_UNINITALIZED << 10 )

/*NGI STATUS TO IDENTIFY BAD JSON FORMAT FILES*/
#define NGI_STATUS_IMPROPER_JSON_FILE   	( NGI_STATE_UNINITALIZED << 14)

/* Definitons for the State machine for each device
*/
typedef uint32_t NGIDEVICE_STATE;

typedef struct NGIPortMappingList_s
{
    NGIPortMapping *portMapping;
    struct NGIPortMappingList_s *next;
} NGIPortMappingList_t;

typedef struct lanhostDevParams_s
{
    NGILANHostCapabilities capabilities;
    NGILANHostDHCPServer dhcpServerConfig;
    singleLinkedList *preassignedAddressListHead;
    singleLinkedList *ipInterfacesListHead;
    singleLinkedList *HNClientConfigDeviceListHead;
    NGIDHCPAlgInfo clientInfo;    
}lanhostDevParams_t;

typedef struct 
{
	NGIWifiCapabilities wifiCapabilites;
       NGI_STATE mock_ngi_wifi_state;
}NGIWiFiSettings_t;


typedef struct __NGI_DEVICE_STATE_T
{
  NGIDevice device;
  NGIDEVICE_STATE state;
  uint8_t numServices;
  NGIService services[MAX_NUMBER_OF_SERVICES_PER_DEVICES];
  NGIWANIPConnectionCapabilities capabilities;
  NGIPortMappingList_t *head_ngi_port_mapping;
  lanhostDevParams_t lanhostDeviceParams;
  struct __NGI_DEVICE_STATE_T *next;
   NGIWiFiSettings_t wifi_settings;
} NGI_DEVICE_STATE_T;

#define NGI_STATE_DEVICE_START					(0x0001)
#define NGI_STATE_DEVICE_OBTAINED					(NGI_STATE_DEVICE_START << 1)
#define NGI_STATE_DEVICE_NUM_SERVICE_OBTAINED	(NGI_STATE_DEVICE_START << 2)
#define NGI_STATE_DEVICE_SERVICE_OBTAINED		(NGI_STATE_DEVICE_START << 3)
#define NGI_STATE_DEVICE_WANIPCONNECTION_CAPABILITIES_OBTAINED		(NGI_STATE_DEVICE_START << 4)
#define NGI_STATE_DEVICE_WANIPCONNECTION_NUMBER_OF_PORT_MAPPING_ENTRIES_OBTAINED		(NGI_STATE_DEVICE_START << 5)
#define NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED		(NGI_STATE_DEVICE_START << 6)
#define NGI_STATE_DEVICE_LANHOST_NUMBER_OF_PREASSIGNED_ADDRESSES_OBTAINED		(NGI_STATE_DEVICE_START << 7)
#define NGI_STATE_DEVICE_LANHOST_NUMBER_OF_IP_INTERFACES_OBTAINED		(NGI_STATE_DEVICE_START << 8)
#define NGI_STATE_DEVICE_LANHOST_INITAITED_DHCP_ALG_SEARCH_ATLEAST_ONCE		(NGI_STATE_DEVICE_START << 9)
#define NGI_STATE_DEVICE_LANHOST_INITAITED_CURRENT_DHCP_ALG_SEARCH		(NGI_STATE_DEVICE_START << 10)

typedef enum __FUNC_RESULT
{ RESULT_FAILURE = -1, RESULT_SUCCESS = 0 } FUNC_RESULT;

/*Functions to use device list*/
NGI_DEVICE_STATE_T *add_device_to_list(NGIDevice device);
NGI_DEVICE_STATE_T *get_device_from_list_by_index(int index);
NGI_DEVICE_STATE_T *get_device_from_list_by_value(NGIDevice device);
void destroy_device_list(void);

/*Definitions to maintain each service state*/
typedef uint32_t NGISERVICE_STATE;

typedef struct __NGI_SERVICE_STATE_T
{
  NGIService service;
  NGISERVICE_STATE state;
  uint32_t version;
} NGI_SERVICE_STATE_T;

NGI_SERVICE_STATE_T *get_service_state(NGIService index);

#define NGI_STATE_EVENT_QUEUE_OPEN
#define NGI_STATE_EVENT_QUEUE_CLOSED
#define NGI_STATE_EVENT_QUEUE_SUBCRIBED
#define NGI_STATE_EVENT_QUEUE_OPEN

/*Global mock state*/
extern NGI_STATE mock_ngi_state;

#endif
