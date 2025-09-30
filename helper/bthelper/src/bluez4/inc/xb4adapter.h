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

#define XB4_ADAPTER_INTEFACE     "org.bluez.Adapter"

#define XB4_ADAPTER_METHOD_GET_PROPERTIES        "GetProperties"

#define XB4_ADAPTER_METHOD_SET_PROPERTY          "SetProperty"

#define XB4_ADAPTER_METHOD_REGISTER_AGENT        "RegisterAgent"

#define XB4_ADAPTER_METHOD_REQUEST_SESSION          "RequestSession"
#define XB4_ADAPTER_METHOD_RELEASE_SESSION          "ReleaseSession"	/* To Do */
#define XB4_ADAPTER_METHOD_START_DISCOVERY          "StartDiscovery"
#define XB4_ADAPTER_METHOD_STOP_DISCOVERY           "StopDiscovery"
#define XB4_ADAPTER_METHOD_FIND_DEVICE              "FindDevice"        /* To Do */
#define XB4_ADAPTER_METHOD_LIST_DEVICES             "ListDevices"       /* To Do */
#define XB4_ADAPTER_METHOD_CREATE_DEVICE            "CreateDevice"
#define XB4_ADAPTER_METHOD_CREATE_PAIRED_DEVICE     "CreatePairedDevice"
#define XB4_ADAPTER_METHOD_CANCEL_DEVICE_CREATION   "CancelDeviceCreation"
#define XB4_ADAPTER_METHOD_REMOVE_DEVICE            "RemoveDevice"
#define XB4_ADAPTER_METHOD_UNREGISTER_AGENT         "UnregisterAgent"

#define XB4_NUM_OF_ADAPTER_SIGNAL                   (5)
#define XB4_ADAPTER_SIGNAL_PROPERTY_CHANGE          "PropertyChanged"
#define XB4_ADAPTER_SIGNAL_DEVICE_FOUND             "DeviceFound"
#define XB4_ADAPTER_SIGNAL_DEVICE_DISAPEARED        "DeviceDisappeared"
#define XB4_ADAPTER_SIGNAL_DEVICE_CREATED           "DeviceCreated"
#define XB4_ADAPTER_SIGNAL_DEVICE_REMOVED           "DeviceRemoved"


#define XB4_MAX_IO_CAPABILITIES                     (6)



int32_t xb4_start_adapter(XB4_ADAPTER *adapter);
DBusMessage *xb4_adapter_get_properties(XB4_ADAPTER *adapter);
int32_t xb4_adapter_set_property(XB4_ADAPTER *adapter, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val);
int32_t xb4_adapter_start_discovery(XB4_ADAPTER *adapter);
int32_t xb4_adapter_stop_discovery(XB4_ADAPTER *adapter);
int32_t xb4_adapter_create_pairing_session(XB4_ADAPTER *adapter, uint32_t *req_id);
int32_t xb4_adapter_destroy_pairing_session(uint32_t req_id);
int32_t xb4_adapter_pair_device(XB4_ADAPTER *adapter, char *device_addr, uint32_t req_id);
int32_t xb4_adapter_remove_device(XB4_ADAPTER *adapter, char *dev_path);
int32_t xb4_adapter_create_device(XB4_ADAPTER *adapter, char *device_addr);
int32_t xb4_adapter_cancel_device_creation(XB4_ADAPTER *adapter, char *device_addr);
int32_t xb4_stop_adapter(XB4_ADAPTER *adapter);

#endif /*!_X_B4_ADAPTER_H_*/

