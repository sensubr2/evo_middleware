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

#ifndef _X_B4_DEVICE_H_
#define _X_B4_DEVICE_H_

#define XB4_DEVICE_INTEFACE     "org.bluez.Device"

#define XB4_DEVICE_METHOD_GET_PROPERTIES        "GetProperties"
#define XB4_DEVICE_METHOD_SET_PROPERTY          "SetProperty"
#define XB4_DEVICE_METHOD_DISCOVER_SERVICES     "DiscoverServices"
#define XB4_DEVICE_METHOD_CANCEL_DISCOVERY      "CancelDiscovery"
#define XB4_DEVICE_METHOD_DISCONNECT            "Disconnect"
#define XB4_DEVICE_METHOD_LIST_NODES            "ListNodes"
#define XB4_DEVICE_METHOD_CREATE_NODE           "CreateNode"
#define XB4_DEVICE_METHOD_REMOVE_NODE           "RemoveNode"

#define XB4_NUM_OF_DEVICE_SIGNAL                4

#define XB4_DEVICE_SIGNAL_PROPERTY_CHANGE       "PropertyChanged"
#define XB4_DEVICE_SIGNAL_DISCONNECT_REQUESTED  "DisconnectRequested"
#define XB4_DEVICE_SIGNAL_NODE_CREATED          "NodeCreated"
#define XB4_DEVICE_SIGNAL_NODE_REMOVED          "NodeRemoved"

int32_t xb4_start_devices(void);
int32_t xb4_stop_devices(void);
DBusMessage *xb4_device_get_properties(char *obj_path);
int32_t  xb4_device_set_property(XB4_DEVICE *device, XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val);


#endif /*!_X_B4_DEVICE_H_*/
