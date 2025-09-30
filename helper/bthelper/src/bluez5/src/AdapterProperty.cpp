/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
**************************************************************************
*
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : AdapterProperty.cpp
* Author                   : Bala
* Description              : Handling BlueZ D-Bus Adapter Property Change.
**************************************************************************/

#include <dbus-c++/dbus.h>
#include <string.h>
#include <cstring>
#include "xbt.h"
#include "xbt.h"
#include "xbtstack.h"
#include "xb5manager.h"
#include "xbtdebug.h"
#include "xbthandler.h"
#include "DBusPropertiesProxy.hpp"
#include "DBusObjectManagerProxy.hpp"
#include "Device1_v5_50_Proxy.hpp"
#include "Adapter1_v5_50_Proxy.hpp"
#include "AgentManager1_v5_50_Proxy.hpp"
#include "Agent1_v5_50_Adaptor.hpp"
#ifdef XBT_ENABLE_BLUEZ_GATT_API
#include "GattCharacteristic1Proxy.hpp"
#include "GattDescriptor1Proxy.hpp"
#include "GattService1Proxy.hpp"
#include "GattService.hpp"
#include "GattDescriptor.hpp"
#include "GattCharacteristic.hpp"
#endif
#include "AgentServer.hpp"
#include "AgentManager.hpp"
#include "RemoteDeviceProperty.hpp"
#include "RemoteDevice.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"

using namespace std;

AdapterProperties::AdapterProperties(DBus::Connection &connection, const char *path, const char *name, void *adp)
    :DBus::ObjectProxy(connection, path, name)
{
    this->adapter = adp;
}

AdapterProperties::~AdapterProperties()
{
    XBT_D_INFO(("~AdapterProperties: destructor called"));
}

void AdapterProperties::PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties)
{
    XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD  ev_pl = {0};
    XBT_EVENT   event;
    Adapter* adp = reinterpret_cast<Adapter*>(this->adapter);

    for(auto it = changed_properties.begin(); it != changed_properties.end(); ++it)
    {
        try {
            std::string prType = (*it).first;
            ::DBus::Variant dict_var = (*it).second;
            XBT_D_INFO(("AdapterProperties::PropertiesChanged: property {%s} interface {%s}",prType.c_str(),interface.c_str()));
            if(prType.compare("Powered") == 0)
            {
                XBT_D_INFO(("AdapterProperties::PropertiesChanged: {property{Powered} value {%d}} interface {%s}",dict_var.reader().get_bool(),interface.c_str()));
            }
            else if(prType.compare("Discovering") == 0)
            {
                bool isDiscovering = dict_var.reader().get_bool();
                ev_pl.status = (isDiscovering == 1) ? XBT_DEVICE_DISCOVERY_STARTED : XBT_DEVICE_DISCOVERY_STOPPED;
                std::strcpy(ev_pl.if_name,adp->getIface().c_str());
                adp->getNumDevices(&ev_pl.num_scanned_devices);
                XBT_D_INFO(("AdapterProperties::PropertiesChanged: {property{Discovering} value {%d}} interface {%s}",isDiscovering,ev_pl.if_name));
                XBT_D_INFO(("AdapterProperties::PropertiesChanged: sending scanning event {num_scanned_devices{%d}}",ev_pl.num_scanned_devices));
                event.event_id = XBT_EVENT_DEVICE_DISCOVERY_STATUS;
                event.payload = &ev_pl;
                event.payload_len = sizeof (XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD);
                if (xbth_send_event(&event) != 0)
                {
                    /* Sending message failed */
                    XBT_D_FATAL(("AdapterProperties::PropertiesChanged: sending event failed{%d}", event.event_id));
                }
            }
        } catch(DBus::Error error) {
            XBT_D_ERROR(("AdapterProperties::PropertiesChanged: failed {interface {%s} error: {%s} msg: {%s}}", interface.c_str(), error.name(),error.message()));
        }
    }	
}
