/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#ifndef _BTM_APPEVENT_H_
#define _BTM_APPEVENT_H_

typedef enum btm_device_discovery_status
{
    BTM_DEVICE_DISCOVERY_STARTED,
    BTM_DEVICE_DISCOVERY_STOPPED,
    BTM_DEVICE_DISCOVERY_UPDATE

}BTM_DEVICE_DISCOVERY_STATUS;


typedef struct pl_btm_device_discovery_status
{
    BTM_ADAPTER_ID      adapter_id;
    BTM_DEVICE_DISCOVERY_STATUS status;

}PL_BTM_DEVICE_DISCOVERY_STATUS;

#endif /*!_BTM_APPEVENT_H_*/

