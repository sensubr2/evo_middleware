/*****************************************************************************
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
*******************************************************************************
*
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : RemoteDeviceProperty.cpp
* Author                   : Bala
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
#include "RemoteDeviceProperty.hpp"
#include "RemoteDevice.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"

using namespace std;

RemoteDeviceProperties::RemoteDeviceProperties(DBus::Connection &connection, const char *path, const char *name, void* dev) 
    : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    XBT_D_INFO(("RemoteDeviceProperties::RemoteDeviceProperties: created"));
    this->device = dev;
}

RemoteDeviceProperties::~RemoteDeviceProperties()
{
    XBT_D_INFO(("RemoteDeviceProperties::RemoteDeviceProperties: destructor called"));
}

void RemoteDeviceProperties::PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties)
{
    XBT_D_INFO(("RemoteDeviceProperties::PropertiesChanged: {interface path = %s}", interface.c_str()));
    RemoteDevice* dev = reinterpret_cast<RemoteDevice*>(this->device);
    dev->updateProperties(interface,changed_properties);
}
