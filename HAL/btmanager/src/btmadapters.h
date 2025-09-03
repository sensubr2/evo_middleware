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
#ifndef _BTMADAPTERS_H_
#define _BTMADAPTERS_H_

#ifndef BTM_MAX_ADAPTERS_SUPPORTED
#define BTM_MAX_ADAPTERS_SUPPORTED           (1)
#endif
void BTMInitAdapters(void);
STATUS BTMGetAdapterIFace(BTM_ADAPTER_ID adapter, char *iface);
STATUS BTMGetAdapterID(char *iface, BTM_ADAPTER_ID *adapter);
STATUS BTMGetAdapterIFace(BTM_ADAPTER_ID adapter, char *iface);
STATUS BTMHandlePlugableDeviceStatus(PL_PNP_DEVICE_STATUS_EX *dev_status);
STATUS BTMHandleAdapterConnectionStatus(BTM_PL_ADAPTER_CONNECTION_STATUS *conn);
STATUS BTMHandleAdapterTimerExpired(ULONG timer_id, TAG user_data);
STATUS BTMAdapterUnplugged(PL_PNP_DEVICE_STATUS_EX *dev_status);

#endif /*!_BTMADAPTERS_H_*/

