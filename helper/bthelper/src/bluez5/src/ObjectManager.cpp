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
***********************************************************************
*
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : ObjectManager.cpp
* Author                   : Bala
* Description              : Handling BlueZ D-Bus ObjectManager APIs.
***********************************************************************/

#include <algorithm>
#include "dbus-c++/dbus.h"
#include "xbt.h"
#include "xbtstack.h"
#include "xb5manager.h"
#include "xbtdebug.h"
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

ObjectManager::ObjectManager(DBus::Connection &connection, const std::string& serverPath,const char* servicePath) :
    DBus::ObjectProxy(connection, serverPath,servicePath)
{
}

void ObjectManager::InterfacesAdded(const ::DBus::Path& object, const std::map< std::string, 
                                          std::map< std::string, ::DBus::Variant > >& interfaces)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    XBT_D_INFO(("ObjectManager::InterfacesAdded:  {object path = %s }", object.c_str()));
    for(auto iterator = interfaces.begin(); iterator != interfaces.end(); ++iterator)
    {
        std::string dictKey  = (*iterator).first;
        auto dictValue = (*iterator).second;
        XBT_D_INFO(("ObjectManager::InterfacesAdded: {service = %s}", dictKey.c_str()));
        if(dictKey == XB5_DEVICE_INTEFACE)
        {
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->addDeviceInterface(object, dictValue);

                /* Add pending battery service if any available */
                if (!pending_battery_device_path.empty())
                {
                    auto path_index = std::find(pending_battery_device_path.begin(), pending_battery_device_path.end(), object.c_str());
                    if (path_index != pending_battery_device_path.end())
                    {
                        RemoteDevice *dev = GetDeviceInstance(dictKey.c_str(), object.c_str());
                        if (dev != NULL)
                        {
                            XBT_D_INFO(("ObjectManager::InterfacesAdded: pending {%d} Battery service {%s} added "
                                "on {service = %s}", path_index, object.c_str(), dictKey.c_str()));
                            dev->addBatteryService(object.c_str());
                        }
                        else
                        {
                            XBT_D_ERROR(("ObjectManager::InterfacesAdded: pending Battery service {%s} not found", object.c_str()));
                        }
                        pending_battery_device_path.erase(path_index);
                    }
                }
            }
            else
            {
                XBT_D_ERROR(("ObjectManager::InterfacesAdded: failed{no adapter running}"));
            }
        }
        else if(dictKey == XB5_ADAPTER_INTEFACE)
        {
            manager->addAdapter(object, dictValue);
        }
        else if(dictKey == XB5_MEDIA_TRANSPORT_INTERFACE)
        {
            
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                std::string dev_obj_path;
                size_t l_indx = object.find("/fd");
                dev_obj_path = object.substr(0,l_indx);
                XB5_FILTER_REMOTE_DEVICE param;
                param.filterBy = XB5_DEVICE_FILTER_BY_OBJECT_PATH;
                param.filterParam.devObjPath = (char*)dev_obj_path.c_str();
                RemoteDevice *dev = adapter->getRemoteDeviceInstance(&param);
                if(dev!=NULL)
                {
                    dev->addMediaTransport(object.c_str());
                }
                else
                {
                    XBT_D_ERROR(("ObjectManager::InterfacesAdded {%s}: failed{no matching device}", dictKey.c_str()));
                }
            }
            else
            {
                XBT_D_ERROR(("ObjectManager::InterfacesAdded {%s}: failed{no adapter running}", dictKey.c_str()));
            }
        }
#ifdef XBT_ENABLE_BLUEZ_GATT_API
        else if(dictKey == XB5_GATT_SERVICE_INTRFACE)
        {
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->addGattServiceInterface(object,dictValue);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesAdded: failed{no adapter running}"));
            }
        }
        else if(dictKey == XB5_GATT_CHARACTERISTIC_INTERFACE)
        {
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->addGattCharacteristicInterface(object,dictValue);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesAdded: failed{no adapter running}"));
            }
        }
        else if(dictKey == XB5_GATT_DESCRIPTOR_INTERFACE)
        {
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->addGattDescriptorInterface(object,dictValue);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesAdded: failed{no adapter running}"));
            }
        }
#endif
        else if(dictKey == XB5_BATTERY_INTERFACE)
        {
#ifdef XBT_ENABLE_BATTERY_SERVICE
            RemoteDevice *dev = GetDeviceInstance((char *)dictKey.c_str(), (char *)object.c_str());
            if (dev != NULL)
            {
                dev->addBatteryService(object.c_str());
            }
            else
            {
                /* Keep the device path in pending_battery_device_path and do addBatteryService after XB5_DEVICE_INTEFACE received. */
                pending_battery_device_path.push_back(string(object.c_str()));
                XBT_D_ERROR(("ObjectManager::InterfacesAdded {%s}: failed{no matching device} pending_battery_device_path {%s}",
                    dictKey.c_str(), object.c_str()));
            }
#endif
        }
    }
}

void ObjectManager::InterfacesRemoved(const ::DBus::Path& object, const std::vector< std::string >& interfaces)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    XBT_D_INFO(("ObjectManager::InterfacesRemoved:  {object path = %s }", object.c_str()));
    for(auto iterator = interfaces.begin(); iterator != interfaces.end(); ++iterator)
    {
        std::string dictKey  (*iterator);
        XBT_D_INFO(("ObjectManager::InterfacesRemoved: {service = %s }", dictKey.c_str()));
        if(dictKey == XB5_DEVICE_INTEFACE)
        {
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->removeDeviceInterface(object);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesRemoved: failed{no adapter running}"));
            }
        }
        else if(dictKey == XB5_ADAPTER_INTEFACE)
        {
            // To do
        }
        else if(dictKey == XB5_MEDIA_TRANSPORT_INTERFACE)
        {
            
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                std::string dev_obj_path;
                size_t l_indx = object.find("/fd");
                dev_obj_path = object.substr(0,l_indx);
                XB5_FILTER_REMOTE_DEVICE param;
                param.filterBy = XB5_DEVICE_FILTER_BY_OBJECT_PATH;
                param.filterParam.devObjPath = (char*)dev_obj_path.c_str();
                RemoteDevice *dev = adapter->getRemoteDeviceInstance(&param);
                if(dev!=NULL)
                {
                    dev->removeMediaTransport(object.c_str());
                }
                else
                {
                    XBT_D_ERROR(("ObjectManager::InterfacesRemoved {%s}: failed{no matching device}", dictKey.c_str()));
                }
            }
            else
            {
                XBT_D_ERROR(("ObjectManager::InterfacesRemoved {%s}: failed{no adapter running}", dictKey.c_str()));
            }
        }
        else if(dictKey == XB5_BATTERY_INTERFACE)
        {
#ifdef XBT_ENABLE_BATTERY_SERVICE
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                XB5_FILTER_REMOTE_DEVICE param;
                param.filterBy = XB5_DEVICE_FILTER_BY_OBJECT_PATH;
                param.filterParam.devObjPath = (char*)object.c_str();
                RemoteDevice *dev = adapter->getRemoteDeviceInstance(&param);
                if(dev != NULL)
                {
                    dev->removeBatteryService( object);
                }
                else
                {
                    XBT_D_ERROR(("ObjectManager::InterfacesRemoved: failed{no device matching}"));
                }
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesRemoved: failed{no adapter running}"));
            }
            /* Reset pending battery device path */
            if (!pending_battery_device_path.empty())
            {
                auto path_index = std::find(pending_battery_device_path.begin(), pending_battery_device_path.end(), object.c_str());
                if (path_index != pending_battery_device_path.end())
                {
                    pending_battery_device_path.erase(path_index);
                }
            }
#endif
        }
#ifdef XBT_ENABLE_BLUEZ_GATT_API
        else if(dictKey == XB5_GATT_SERVICE_INTRFACE)
        {
            XBT_D_INFO(("ObjectManager::InterfacesRemoved:XB5_GATT_SERVICE_INTRFACE {object path = %s }", object.c_str()));
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->removeGattServiceInterface(object);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesRemoved: failed{no adapter running}"));
            }
        }
        else if(dictKey == XB5_GATT_CHARACTERISTIC_INTERFACE)
        {
            XBT_D_INFO(("ObjectManager::InterfacesRemoved:XB5_GATT_CHARACTERISTIC_INTERFACE {object path = %s }", object.c_str()));
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->removeGattCharacteristicInterface(object);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesRemoved: failed{no adapter running}"));
            }
        }
        else if(dictKey == XB5_GATT_DESCRIPTOR_INTERFACE)
        {
            XBT_D_INFO(("ObjectManager::InterfacesRemoved:XB5_GATT_DESCRIPTOR_INTERFACE {object path = %s }", object.c_str()));
            Adapter *adapter = manager->getAdapter();
            if(adapter)
            {
                adapter->removeGattDescriptorInterface(object);
            }
            else
            {
                 XBT_D_ERROR(("ObjectManager::InterfacesRemoved: failed{no adapter running}"));
            }
        }
#endif
    }
}

RemoteDevice* ObjectManager::GetDeviceInstance(const char *service, const char *device_path)
{
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    Adapter      *adapter = manager->getAdapter();
    RemoteDevice *remote_device = NULL;

    XBT_D_INFO(("ObjectManager::GetDeviceInstance: service {%s}: device_path {%s}", service, device_path));

    if (adapter)
    {
        XB5_FILTER_REMOTE_DEVICE param;
        param.filterBy = XB5_DEVICE_FILTER_BY_OBJECT_PATH;
        param.filterParam.devObjPath = (char *)device_path;
        remote_device = adapter->getRemoteDeviceInstance(&param);
        if (remote_device == NULL)
        {
            XBT_D_ERROR(("ObjectManager::GetDeviceInstance {%s}: device_path {%s} failed{no device matching}", service, device_path));
        }
    }
    else
    {
        XBT_D_ERROR(("ObjectManager::GetDeviceInstance {%s}: device_path {%s} failed{no adapter running}", service, device_path));
    }
    return remote_device;
}

