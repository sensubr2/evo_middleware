/*****************************************************************************
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : MediaTransportProperty.cpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus Device1 Async. Property Changes .
**********************************************************************************/

#include <dbus-c++/dbus.h>
#include <string.h>
#include <cstring>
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
#include "MediaTransportProperty.hpp"
#include "RemoteDevice.hpp"
#include "MediaTransport.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"

using namespace std;

MediaTransportProperties::MediaTransportProperties(DBus::Connection &connection, const char *path, const char *name,void *dev) 
    : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    this->device = dev;
}

MediaTransportProperties::~MediaTransportProperties()
{
    XBT_D_INFO(("~MediaTransportProperties::destructor called"));

    XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD payload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    RemoteDevice* dev = reinterpret_cast<RemoteDevice*>(this->device);
    BluezManager* manager = BluezManager::getbluezManagerInstance();

    /* copying interface name and address */
    strcpy(payload.if_name, manager->getAdapter()->getIface().c_str());

    payload.deviceinfo = &dev_info;
    dev->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
    payload.property = XBT_MEDIA_TRANSPORT_PROPERTY_STATE;
    strcpy(payload.pld.state_payload.state,"idle");
    _xbth_send_media_transport_property_change_event(&payload);
}

void MediaTransportProperties::PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties)
{
    XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD payload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    RemoteDevice* dev = reinterpret_cast<RemoteDevice*>(this->device);
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    /* copying interface name and address */
    strcpy(payload.if_name, manager->getAdapter()->getIface().c_str());
    for(auto it = changed_properties.begin(); it != changed_properties.end(); ++it)
    {
        try
        {
            std::string prType = (*it).first;
            if(prType.compare("State") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                const char *profile_state;
                profile_state = dict_var.reader().get_string();
                payload.deviceinfo = &dev_info;
                dev->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                payload.property = XBT_MEDIA_TRANSPORT_PROPERTY_STATE;
                strcpy(payload.pld.state_payload.state,profile_state);
                _xbth_send_media_transport_property_change_event(&payload);
            }
        } catch(DBus::Error error) {
            XBT_D_ERROR(("MediaTransportProperties::PropertiesChanged: failed {interface{%d} error{%s} msg{%s}}", interface.c_str(), error.name(),error.message()));
        }
    }
}

std::string MediaTransportProperties::getObjPath()
{
    return this->objPath;
}

