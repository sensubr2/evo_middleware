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
* File Name                : GattDescriptor.cpp
* Author                   : Suman Pal
* Description              : Handling BlueZ D-Bus GattDescriptor1 APIs.
***********************************************************************/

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

#include "GattDescriptor1Proxy.hpp"
#include "GattCharacteristic1Proxy.hpp"
#include "GattService1Proxy.hpp"
#include "GattService.hpp"
#include "GattCharacteristic.hpp"
#include "GattDescriptor.hpp"

#include "AgentServer.hpp"
#include "AgentManager.hpp"
#include "RemoteDevice.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"

GattDescriptor::GattDescriptor(DBus::Connection &connection, const char *path, const char *name, void *dev)
  : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    uuid = this->UUID();
    propFlag = 0;
    this->device = dev;
    XBT_D_INFO(("GattDescriptor Constructor: path {%s} uuid {%s}", objPath.c_str(), uuid.c_str()));
    try {
        this->desProp = new GattDescriptorProperties(*(manager->getConnection()),path,XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
        if( this->desProp == NULL )
        {
            XBT_D_FATAL(("GattDescriptor::GattDescriptor: property creation failed(memory allocation failed)"));
        }
    }catch(DBus::Error error)
    {
        XBT_D_ERROR(("GattDescriptor: descriptor property failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}
GattDescriptor::~GattDescriptor()
{
    XBT_D_INFO(("GattDescriptor destructor called..."));
    try
    {
        if(this->desProp)
        {
            delete this->desProp;
        }
    }catch(DBus::Error error)
    {
        XBT_D_ERROR(("~GattDescriptor failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}
std::string GattDescriptor::getObjPath()
{
    return this->objPath;
}

std::string GattDescriptor::getUUID()
{
    return this->uuid;
}

void * GattDescriptor ::getDeviceHandle()
{
    return this->device;
}

uint32_t GattDescriptor::getFlagValue()
{
    return this->propFlag;
}

void GattDescriptor::parseProperties(std::map< std::string, ::DBus::Variant >& devProp)
{
    for(auto it = devProp.begin(); it != devProp.end(); ++it)
    {
        std::string prType = (*it).first;
        ::DBus::Variant dict_var = (*it).second;
        XBT_D_INFO(("GattDescriptor::parseProperties: property{%s} ",prType.c_str()));
        if(prType.compare("Flags") == 0)
        {
            std::vector< std::string > flags;
            DBus::MessageIter ait = dict_var.reader();
            ait >> flags;
            for(int count = 0; count < (int)flags.size(); ++count)
            {
                XBT_D_INFO(("GattDescriptor::parseProperties FLAGS String::: {%s}",flags[count].c_str()));
                if(flags[count].compare(XB5_GATT_UUID_FLAG_READ) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_READ;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_WRITE)== 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_WRITE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_ENCRIPT_READ) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_ENCRIPT_READ;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_ENCRIPT_WRITE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_ENCRIPT_WRITE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_ENCRIPT_AUTH_READ) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_ENCRIPT_AUTH_READ;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_ENCRIPT_AUTH_WRITE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_ENCRIPT_AUTH_WRITE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_SECURE_READ) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_SECURE_READ;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_SECURE_WRTE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_SECURE_WRTE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_AUTHORIZE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_AUTHORIZE;
                }
                XBT_D_INFO(("GattDescriptor::parseProperties FLAG Value ::: {%x}",this->propFlag));
            }
        }
        if(prType.compare("Value") == 0)
        {
            std::vector<uint8_t> values;
            DBus::MessageIter ait = dict_var.reader();
            ait >> values;
            XBT_D_INFO(("GattDescriptor::parseProperties Value Size[%d]",(int)values.size()));
            for(int count = 0; count < (int)values.size(); ++count)
            {
                XBT_D_INFO(("GattDescriptor::parseProperties Value[%d] ::: {%hhu}",count,values[count]));
            }
        }
    }
}

void GattDescriptor::updateProperties(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties)
{
    RemoteDevice* dev = reinterpret_cast<RemoteDevice*>(this->device);
    for(auto it = changed_properties.begin(); it != changed_properties.end(); ++it)
    {
        try
        {
            std::string prType = (*it).first;
            XBT_D_INFO(("GattDescriptor::updateProperties{%s} for UUID {%s} device name {%s}",prType.c_str(),this->UUID().c_str(),dev->Name().c_str()));
            if(prType.compare("Value") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                std::vector<uint8_t> values;
                DBus::MessageIter ait = dict_var.reader();
                ait >> values;
                for(int count = 0; count < (int)values.size(); ++count)
                {
                    XBT_D_INFO(("GattDescriptor::updateProperties Value[%d] ::: {%hhu}",count,values[count]));
                }
            }
        } catch(DBus::Error error)
        {
            XBT_D_ERROR(("GattDescriptor::updateProperties: failed {interface{%d} error{%s} msg{%s}}", interface.c_str(), error.name(),error.message()));
        }
    }
}

GattDescriptorProperties::GattDescriptorProperties(DBus::Connection &connection, const char *path, const char *name, void* descr) 
    : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    this->descriptor = descr;
    XBT_D_INFO(("GattDescriptorProperties::GattDescriptorProperties: constructor called"));
}

GattDescriptorProperties::~GattDescriptorProperties()
{
    XBT_D_INFO(("GattDescriptorProperties::GattDescriptorProperties: destructor called"));
}

void GattDescriptorProperties::PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties)
{
    GattDescriptor* gattD = reinterpret_cast<GattDescriptor*>(this->descriptor);
    XBT_D_INFO(("GattDescriptorProperties::PropertiesChanged "));
    gattD->updateProperties(interface,changed_properties);
}

