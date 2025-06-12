/**
******************************************************************
* @file extractOverview.h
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
#ifndef __NGI__MOCK_EXTRACTOVERVIEW__H_
#define __NGI__MOCK_EXTRACTOVERVIEW__H_

#include "nds/ngi_common.h"
#include "libjson/cJSON.h"

#define MAX_NUMBER_OF_SERVICES_PER_DEVICES 4

typedef struct __ngi_get_device_request_t
{
  uint32_t idx;
} ngi_get_device_request_t;

typedef struct __ngi_get_device_num_services_request_t
{
  NGIDevice dev;
} ngi_get_device_num_services_request_t;

typedef struct __ngi_get_device_services_request_t
{
  NGIDevice dev;
} ngi_get_device_services_request_t;

typedef struct __ngi_get_service_version_request_t
{
  NGIService service;
} ngi_get_service_version_request_t;

typedef struct __ngi_get_service_vt_request_t
{
  NGIService service;
  NGIServiceVersion version;
  uint32_t size;
} ngi_get_service_vt_request_t;

typedef union __ngi_get_overview_request_t
{
  ngi_get_device_request_t ngi_get_device_request;
  ngi_get_device_num_services_request_t ngi_get_device_num_services_request;
  ngi_get_device_services_request_t ngi_get_device_services_request;
  ngi_get_service_version_request_t ngi_get_service_version_request;
  ngi_get_service_vt_request_t ngi_get_service_vt_request;
} ngi_get_overview_request_t;

typedef struct __ngi_get_num_devices_response_t
{
  uint32_t nbDev;
} ngi_get_num_devices_response_t;

typedef struct __ngi_get_device_response_t
{
  NGIDevice dev;
} ngi_get_device_response_t;

typedef struct __ngi_get_device_num_services_response_t
{
  uint32_t ndServ;
} ngi_get_device_num_services_response_t;

typedef struct __ngi_get_device_services_response_t
{
  int numServices;
  NGIService service[MAX_NUMBER_OF_SERVICES_PER_DEVICES];
} ngi_get_device_services_response_t;

typedef struct __ngi_get_service_version_response_t
{
  NGIServiceVersion version;
} ngi_get_service_version_response_t;

typedef struct __ngi_get_service_vt_response_t
{
  void *vt;
} ngi_get_service_vt_response_t;

typedef union __ngi_get_overview_response_t
{
  ngi_get_num_devices_response_t ngi_get_num_devices_response;
  ngi_get_device_response_t ngi_get_device_response;
  ngi_get_device_num_services_response_t ngi_get_device_num_services_response;
  ngi_get_device_services_response_t ngi_get_device_services_response;
  ngi_get_service_version_response_t ngi_get_service_version_response;
  ngi_get_service_vt_response_t ngi_get_service_vt_response;
} ngi_get_overview_response_t;

/* Function to extract response parameters from overview JSON file
*/
NGI_STATUS get_overview_config(char *api, ngi_get_overview_request_t * overview_request, ngi_get_overview_response_t * overview_response);

cJSON *get_overview_global_json(void);
void set_overview_global_json_null(void);

/* Function to parse JSON file and prepare global json structure to 
  be used for further extracting
*/
NGI_STATUS parseJSONFile(char *fileName, cJSON ** JSON);

/* Function to obtain status reponse for each api
*/
NGI_STATUS get_NGIStatus(cJSON * Json);

/* Funtion to obtain value reponse for each api
*/
cJSON *get_ElementFromValue(cJSON * object, char *string);

/* Function to obtain response for an index value of a particular index string
*/
cJSON *get_ElementFromArray(cJSON * json1, char *indexString, uint32_t indexValue, char *responseString);

#endif
