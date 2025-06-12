/**
******************************************************************
* @file mock_ngi_service_state_list.c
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
#include <string.h>
#include "mock_ngi_overview.h"
#include "mocks_priv.h"

static NGI_SERVICE_STATE_T gServiceState[] = {
  {NGI_SERVICE_UNDEF, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_DEVICE_INFO, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_WAN_IP_CONNECTION, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_CABLE_LINK_CONFIG, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_LAN_HOST_CONFIG, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_WIFI_CONFIGURATION, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_POWER_MANAGEMENT, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_QOS_MANAGEMENT, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_LAYER_3_FORWARDING, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_LAN_ETH_CONFIG, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_BRIDGE_CONFIG, NGI_STATE_UNINITALIZED, 0},
  {NGI_SERVICE_LASTVALUE, NGI_STATE_UNINITALIZED, 0}
};

/*Function to return service state*/
NGI_SERVICE_STATE_T *get_service_state(NGIService service)
{
  NGI_SERVICE_STATE_T *pservice_state = NULL;
  if(service < (sizeof(gServiceState) / sizeof(NGI_SERVICE_STATE_T)))
    pservice_state = &gServiceState[service];
  return pservice_state;
}

//#define __NGI_TEST_MOCK_NGI_SERVICE_STATE_LIST 
#ifdef __NGI_TEST_MOCK_NGI_SERVICE_STATE_LIST
int main()
{
  NGI_SERVICE_STATE_T *service_state = NULL;
  service_state = get_service_state(NGI_SERVICE_DEVICE_INFO);

  service_state = get_service_state(100);
  service_state->state = NGI_STATE_SERVICE_VERSION_OBTAINED;
  return 0;
}

#endif                          /*  */
