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
#ifndef _X_B4_ADAPTER_H_
#define _X_B4_ADAPTER_H_

#define XB4_SERIAL_PROXY_MANAGER_INTEFACE               "org.bluez.SerialProxyManager"

#define XB4_NUM_OF_SERIAL_PROXY_MANAGER_SIGNAL              (2)
#define XB4_SERIAL_PROXY_MANAGER_SIGNAL_PROXY_CREATED       "ProxyCreated"
#define XB4_SERIAL_PROXY_MANAGER_SIGNAL_PROXY_REMOVED       "ProxyRemoved"

#define XB4_SERIAL_PROXY_MANAGER_METHOD_LIST_PROXIES          "ListProxies"
#define XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY          "CreateProxy"
#define XB4_SERIAL_PROXY_MANAGER_METHOD_REMOVE_PROXY          "RemoveProxy"





#define XB4_SERIAL_PROXY_INTEFACE     "org.bluez.SerialProxy"

#define XB4_SERIAL_PROXY_METHOD_ENABLE          "Enable"
#define XB4_SERIAL_PROXY_METHOD_DISABLE         "Disable"
#define XB4_SERIAL_PROXY_METHOD_GET_INFO        "GetInfo"
#define XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS   "SetSerialParameters"

int32_t xb4_serial_proxy_create_proxy(XB4_ADAPTER *adapter, char *pattern, char *addr, char *obj_path, int32_t path_len);
int32_t xb4_serial_proxy_remove_proxy(XB4_ADAPTER *adapter, char *obj_path);
DBusMessage *xb4_serial_proxy_list_proxies(XB4_ADAPTER *adapter);
#endif /*!_X_B4_ADAPTER_H_*/


