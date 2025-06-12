/**
******************************************************************
* @file extractCableLink.h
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
#ifndef __MOCK_NGI_EXTRACTCABLELINK_H__
#define __MOCK_NGI_EXTRACTCABLELINK_H__

#include "nds/ngi_cablelink.h"
#include "libjson/cJSON.h"

cJSON *get_cable_link_global_json(void);
void set_cable_link_global_json_null(void);

typedef struct __ngi_cablelink_get_capabilities_request_t
{
  NGIDevice dev;
} ngi_cablelink_get_capabilities_request_t;

typedef struct __ngi_cablelink_get_info_request_t
{
  NGIDevice dev;
} ngi_cablelink_get_info_request_t;

typedef struct __ngi_cablelink_set_scanlist_request_t
{
  NGIDevice dev;
  NGICableLinkFrequency *frequencies;
  uint8_t nbFreq;
} ngi_cablelink_set_scanlist_request_t;

typedef struct __ngi_cablelink_get_capabilities_response_t
{
  NGICableLinkCapabilities capabilities;
} ngi_cablelink_get_capabilities_response_t;

typedef union __ngi_cablelink_request_t
{
  ngi_cablelink_get_capabilities_request_t get_capabilities_request;
  ngi_cablelink_get_info_request_t get_info_request;
  ngi_cablelink_set_scanlist_request_t set_scanlist_request;
} ngi_cablelink_request_t;

typedef struct __ngi_cablelink_get_info_response_t
{
  NGICableLinkInfo info;
} ngi_cablelink_get_info_response_t;

typedef struct __ngi_cablelink_set_scanlist_response_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_cablelink_set_scanlist_response_t;

typedef union __ngi_cablelink_response_t
{
  ngi_cablelink_get_capabilities_response_t get_capabilities_response;
  ngi_cablelink_get_info_response_t get_info_response;
  ngi_cablelink_set_scanlist_response_t set_scanlist_response;
} ngi_cablelink_response_t;

/*Function to extract information from device info config file*/
NGI_STATUS get_cable_link_config(char *api, ngi_cablelink_request_t *, ngi_cablelink_response_t *);

#endif                          /*  */
