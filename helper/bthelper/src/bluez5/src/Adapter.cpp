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
* File Name                : Adapter.cpp
* Author                   : Bala
* Description              : Handling BlueZ D-Bus Adapter APIs.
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

extern "C"
{
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
}


using namespace std;

#define PAIRING_STATE_IDLE 0
#define PAIRING_STATE_INITIATED 1

static pthread_mutex_t f_xbth_device_mutex = PTHREAD_MUTEX_INITIALIZER;

#ifdef XBT_DEBUG
#define MUTEX_LOCK()                { \
                                                                        XBT_D_INFO(("\nMUTEX_LOCK {{FUNCTION: %s} {LINE: %d}}", __FUNCTION__, __LINE__)); \
                                                                        pthread_mutex_lock(&f_xbth_device_mutex); \
                                                             }
#define MUTEX_UNLOCK()                { \
                                                                        XBT_D_INFO(("\nMUTEX_UNLOCK {{FUNCTION: %s} {LINE: %d}}", __FUNCTION__, __LINE__)); \
                                                                        pthread_mutex_unlock(&f_xbth_device_mutex); \
                                                                    }
#else
#define MUTEX_LOCK()                    pthread_mutex_lock(&f_xbth_device_mutex);
#define MUTEX_UNLOCK()              pthread_mutex_unlock(&f_xbth_device_mutex);
#endif

Adapter::Adapter(DBus::Connection &connection, const char *path, const char *name, const char* iface)
  : DBus::ObjectProxy(connection, path, name), interfaceName(iface)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    try {
        this->adapterProperty = new AdapterProperties(*(manager->getConnection()), path, XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
        if( this->adapterProperty == NULL )
        {
            XBT_D_FATAL(("Adapter: adapter property creation failed(memory allocation failed)"));
        }
    } catch(DBus::Error error) {
        if( this->adapterProperty ) {
            delete this->adapterProperty;
            this->adapterProperty = NULL;
        }
        XBT_D_ERROR(("adapter creation failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}

Adapter::~Adapter()
{
    XBT_D_INFO(("~Adapter: destructor called"));
    try {
        if( this->adapterProperty )
        {
            delete this->adapterProperty;
        }
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            delete devices[index];
        }
    }  catch(DBus::Error error) {
        XBT_D_ERROR(("~adapter failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    devices.clear();
}

std::string Adapter::getIface()
{
    return interfaceName;
}

void Adapter::addDeviceInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    bool valid_dev = false;
    XBT_SCAN_RESULT deviceInfo = {0};
    RemoteDevice* newdevice = NULL;
    MUTEX_LOCK()
    try {
        newdevice = new RemoteDevice(*(manager->getConnection()),object.c_str(),XB5_BLUETOOTH_STACK_SERVICE_NAME);
        if( newdevice == NULL )
        {
             XBT_D_FATAL(("addDeviceInterface: add device failed(memory allocation failed) {%s}", object.c_str()));
        }
        else
        {
            if(newdevice->parseProperties(deviceProp) == true)
            {
                devices.push_back(newdevice);
                newdevice->fillProperties(&deviceInfo);
                valid_dev = true;
            }
            else
            {
                XBT_D_INFO(("addDeviceInterface failed: name is empty{total devices{%d}}.",devices.size()));
            }
        }
    } catch(DBus::Error error) {
        if( newdevice )
            delete newdevice;
        XBT_D_ERROR(("addDeviceInterface: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    MUTEX_UNLOCK()

    if( valid_dev )
    {
        XBT_D_INFO(("addDeviceInterface: {%s} added successfully {total devices{%d}}",object.c_str(), devices.size()));
        _xbth_send_new_device_event(getIface().c_str(),&deviceInfo);
    }
}
#ifdef XBT_ENABLE_BLUEZ_GATT_API
void Adapter::addGattServiceInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp)
{
    int  safec_ret_status = EOK;
    MUTEX_LOCK()
    if((devices.empty()) || (object.c_str() == NULL))
    {
        XBT_D_INFO(("addGattServiceInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if(ERR_IS_OK(strncmp_s(object.c_str(),strnlen_s(object.c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),devices[index]->getObjPath().c_str(), strnlen_s(devices[index]->getObjPath().c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),&safec_ret_status)) && !(safec_ret_status))
                {
                    devices[index]->addGattService(object.c_str(),deviceProp);
                    break;
                }
            } catch(DBus::Error error)
            {
                XBT_D_ERROR(("addGattServiceInterface: add gatt service is failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
}

void Adapter::addGattCharacteristicInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp)
{
    int  safec_ret_status = EOK;
    MUTEX_LOCK()
    if(devices.empty() || (object.c_str() == NULL))
    {
        XBT_D_INFO(("addGattCharacteristicInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try
            {
                if( ERR_IS_OK(strncmp_s(object.c_str() ,strnlen_s(object.c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),devices[index]->getObjPath().c_str(), strnlen_s(devices[index]->getObjPath().c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),&safec_ret_status)) && !(safec_ret_status))
                {
                    devices[index]->addGattCharacteristic(object.c_str(),deviceProp);
                    break;
                }
            } catch(DBus::Error error)
            {
                XBT_D_ERROR(("addGattCharacteristicInterface: add gatt characteristic is failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
}
void Adapter::addGattDescriptorInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp)
{
    int  safec_ret_status = EOK;
    MUTEX_LOCK()
    if(devices.empty() || (object.c_str() == NULL))
    {
        XBT_D_INFO(("addGattDescriptorInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if(ERR_IS_OK(strncmp_s(object.c_str(),strnlen_s(object.c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),devices[index]->getObjPath().c_str(), strnlen_s(devices[index]->getObjPath().c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),&safec_ret_status)) && !(safec_ret_status))
                {
                    devices[index]->addGattDescriptor(object.c_str(),deviceProp);
                    break;
                }
            } catch(DBus::Error error) {
                XBT_D_ERROR(("addGattDescriptorInterface: add gatt descriptor is failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
}

void Adapter:: removeGattServiceInterface(std::string objpath)
{
    int  safec_ret_status = EOK;
    MUTEX_LOCK()
    if(devices.empty() || (objpath.c_str() == NULL))
    {
        XBT_D_INFO(("removeGattServiceInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try
            {
                if(ERR_IS_OK(strncmp_s(objpath.c_str(),strnlen_s(objpath.c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),devices[index]->getObjPath().c_str(), strnlen_s(devices[index]->getObjPath().c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),&safec_ret_status)) && !(safec_ret_status))
                {
                    XBT_D_INFO(("removeGattServiceInterface : is called for the device {ObjPath:{%s}}",devices[index]->getObjPath().c_str()));
                    devices[index]->removeGattService(objpath);
                    break;
                }
            }catch(DBus::Error error)
            {
                XBT_D_ERROR(("removeGattServiceInterface: remove gatt service is failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
}

void Adapter:: removeGattCharacteristicInterface(std::string objpath)
{
    int  safec_ret_status = EOK;
    MUTEX_LOCK()
    if(devices.empty() || (objpath.c_str()== NULL))
    {
        XBT_D_INFO(("removeGattCharacteristicInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try
            {
                if(ERR_IS_OK(strncmp_s(objpath.c_str(),strnlen_s(objpath.c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),devices[index]->getObjPath().c_str(), strnlen_s(devices[index]->getObjPath().c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),&safec_ret_status)) && !(safec_ret_status))
                {
                    XBT_D_INFO(("removeGattCharacteristicInterface : is called for the device {ObjPath:{%s}}",devices[index]->getObjPath().c_str()));
                    devices[index]->removeGattCharacteristic(objpath);
                    break;
                }
            }catch(DBus::Error error)
            {
                XBT_D_ERROR(("removeGattCharacteristicInterface: remove GattCharacteristic is failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
}

void Adapter:: removeGattDescriptorInterface(std::string objpath)
{
    int  safec_ret_status = EOK;
    MUTEX_LOCK()
    if(devices.empty() || (objpath.c_str() == NULL))
    {
        XBT_D_INFO(("removeGattDescriptorInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try
            {
                if(ERR_IS_OK(strncmp_s(objpath.c_str(),strnlen_s(objpath.c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),devices[index]->getObjPath().c_str(), strnlen_s(devices[index]->getObjPath().c_str(),XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX),&safec_ret_status)) && !(safec_ret_status))
                {
                    XBT_D_INFO(("removeGattDescriptorInterface : is called for the device {ObjPath:{%s}}",devices[index]->getObjPath().c_str()));
                    devices[index]->removeGattDescriptor(objpath);
                    break;
                }
            }catch(DBus::Error error)
            {
                XBT_D_ERROR(("removeGattDescriptorInterface: remove GattDescriptor is failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
}

#endif
void Adapter::removeDeviceInterface(std::string objpath)
{
    std::string iface;
    std::string address;
    uint32_t req_id = 0;
    bool valid_dev = false;
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_INFO(("removeDeviceInterface: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(objpath.c_str() ,devices[index]->getObjPath().c_str()) == 0 )
                {
                    iface = getIface();
                    address = devices[index]->getAddress();
                    req_id = devices[index]->GetRemoveRequestId();
                    delete devices[index];
                    devices.erase(devices.begin()+index);
                    valid_dev = true;
                    break;
                }
            } catch(DBus::Error error) {
                XBT_D_ERROR(("removeDeviceInterface: remove device failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
    if(valid_dev)
    {
       XBT_D_INFO(("removeDeviceInterface: {%s} removed successfully { Total devices[ %d ] }...", objpath.c_str(),devices.size()));
       _xbth_send_remove_device_event(iface.c_str(),address.c_str(),req_id);
    }
    XBT_D_INFO(("Exit: removeDeviceInterface"));
}

int32_t Adapter::getProperties(void* data)
{
    XBT_ADAPTER_INFO *adapterInfo = reinterpret_cast<XBT_ADAPTER_INFO *>(data);
    int32_t res = -1;
    try {
        strncpy(adapterInfo->address,this->Address().c_str(),XBT_DEVICE_ADDRESS_LENGTH);
        adapterInfo->address[XBT_DEVICE_ADDRESS_LENGTH-1]='\0';
        adapterInfo->dev_class = this->Class();
        strncpy(adapterInfo->friendly_name,this->Alias().c_str(),XBT_DEVICE_NAME_LENGTH);
        adapterInfo->address[XBT_DEVICE_NAME_LENGTH-1]='\0';
        adapterInfo->discoverable = this->Discoverable();
        adapterInfo->powered = this->Powered();
        adapterInfo->pairable = this->Pairable();
        adapterInfo->discovering = this->Discovering();
        adapterInfo->pairable_timeout = this->PairableTimeout();
        adapterInfo->discoverable_timeout = this->DiscoverableTimeout();
        // Need to fill services.
        res = 0;
    } catch(DBus::Error error) {
        res = -1;
        XBT_D_ERROR(("getProperties: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return res;
}

int32_t Adapter::setProperties(int32_t property, void* data)
{
    XBT_PROPERTY_VAL *propertyvalue = reinterpret_cast<XBT_PROPERTY_VAL *>(data);
    int32_t res = 0;
    XBT_D_INFO(("setProperties: {property: %d}}", property));
    try {
        if(property ==XBT_ADAPTOR_PROPERTY_FRIENDLY_NAME )
        {
            std::string friendly_name(propertyvalue->val_str);
            this->Alias(friendly_name);
        }
        else if(property ==XBT_ADAPTOR_PROPERTY_DISCOVERABLE )
        {
            this->Discoverable(propertyvalue->val_bool);
        }
        else if(property ==XBT_ADAPTOR_PROPERTY_POWERED )
        {
            this->Powered(propertyvalue->val_bool);
        }
        else if(property ==XBT_ADAPTOR_PROPERTY_PAIRABLE )
        {
            this->Pairable(propertyvalue->val_bool);
        }
        else if(property ==XBT_ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT )
        {
            this->PairableTimeout(propertyvalue->val_word);
        }
        else if(property ==XBT_ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT )
        {
            this->DiscoverableTimeout(propertyvalue->val_word);
        }
        else
        {
            res = -1;
        }
    } catch(DBus::Error error) {
        res = -1;
        XBT_D_ERROR(("setProperties: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return res;
}

int32_t Adapter::getNumDevices(uint16_t * const numEntries)
{
    MUTEX_LOCK()
    *numEntries = (uint16_t)devices.size();
    MUTEX_UNLOCK()
    XBT_D_INFO(("getNumDevices: {%d}", *numEntries));
    return 0;
}

int32_t Adapter::getScanRemoteDeviceByAddress(const char* deviceaddress, void* data)
{
    XBT_PROPERTY_VAL propertyvalue = {0};
    XBT_SCAN_RESULT *device_info = reinterpret_cast<XBT_SCAN_RESULT *>(data);
    int32_t res = -1;
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getScanRemoteDeviceByAddress: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            if( strcmp(devices[index]->getAddress().c_str(),deviceaddress) == 0 )
            {
                devices[index]->fillProperties(device_info);

                // Always fetching live values
                devices[index]->getProperties(XBT_REMOTE_DEV_PROPERTY_CONNECTED, reinterpret_cast<void *>(&propertyvalue));
                device_info->connected = propertyvalue.val_bool;
                res = 0;
                break;
            }
        }
    }
    MUTEX_UNLOCK()
    return res;
}

int32_t Adapter::getScanRemoteDevice(uint16_t indx, void* data)
{
    XBT_PROPERTY_VAL propertyvalue = {0};
    XBT_SCAN_RESULT *device_info = reinterpret_cast<XBT_SCAN_RESULT *>(data);
    int32_t res = -1;
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getScanRemoteDevice: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            if( index ==  indx )
            {
                devices[index]->fillProperties(device_info);

                // Always fetching live values
                devices[index]->getProperties(XBT_REMOTE_DEV_PROPERTY_CONNECTED, reinterpret_cast<void *>(&propertyvalue));
                device_info->connected = propertyvalue.val_bool;
                res = 0;
                break;
            }
        }
    }
    MUTEX_UNLOCK()
    return res;
}

int32_t Adapter::getRemoteDevice(char* deviceaddress, void* data)
{
    XBT_PROPERTY_VAL propertyvalue = {0};
    XBT_REMOTE_DEVICE_INFO *device_info = reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(data);
    int32_t res = -1;
    XBT_D_INFO(("getRemoteDevice: deviceaddress {%s}", deviceaddress ? deviceaddress : "NULL"));
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getRemoteDevice: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            if( strcmp(devices[index]->getAddress().c_str(), deviceaddress) == 0 )
            {
                devices[index]->fillProperties(device_info);

                // Always fetching live values
                devices[index]->getProperties(XBT_REMOTE_DEV_PROPERTY_CONNECTED, reinterpret_cast<void *>(&propertyvalue));
                device_info->connected = propertyvalue.val_bool;
                res = 0;
                break;
            }
        }
    }
    MUTEX_UNLOCK()
    return res;
}

int32_t Adapter::getPairedRemoteDevices(uint16_t* no_of_paired_devices, void* data)
{
    int32_t res = -1;
    uint16_t cache_size = 0;
    XBT_REMOTE_DEVICE *devinfo = reinterpret_cast<XBT_REMOTE_DEVICE *>(data);
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getPairedRemoteDevices: device is empty{0}"));
    }
    else
    {
        for (int index = 0; ((index < (int)devices.size()) && (cache_size <  *no_of_paired_devices)); ++index)
        {
            if( devices[index]->getpaired() == true )
            {
                strcpy(devinfo->address, devices[index]->getAddress().c_str());
                devinfo++;
                cache_size++;
                res = 0;
            }
        }
    }
    *no_of_paired_devices = cache_size;
    MUTEX_UNLOCK()
    XBT_D_INFO(("getPairedRemoteDevices: *no_of_paired_devices{%u}",*no_of_paired_devices ));
    return res;
}

int32_t Adapter::getConnectedRemoteDevices(uint16_t* no_of_connected_devices, void* data)
{
    int32_t res = -1;
    uint16_t cache_size = 0;
    XBT_REMOTE_DEVICE *devinfo = reinterpret_cast<XBT_REMOTE_DEVICE *>(data);
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getPairedRemoteDevices: device is empty{0}"));
    }
    else
    {
        for (int index = 0; ((index < (int)devices.size()) && (cache_size <  *no_of_connected_devices)); ++index)
        {
            if( devices[index]->getpaired() == true && devices[index]->getConnected() == true )
            {
                strcpy(devinfo->address, devices[index]->getAddress().c_str());
                devinfo++;
                cache_size++;
                res = 0;
            }
        }
    }
    *no_of_connected_devices = cache_size;
    MUTEX_UNLOCK()
    XBT_D_INFO(("getConnectedRemoteDevices: *no_of_connected_devices{%u}",*no_of_connected_devices ));
    return res;
}

int32_t Adapter::removeDevice(char *deviceaddress, uint32_t req_id)
{
    int32_t res = -1;
    bool deviceFound = false;
    XBT_D_INFO(("removeDevice: deviceaddress {%s} ", deviceaddress));

    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("removeDevice: device is empty{0}"));
    }
    else
    {
        for (int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(devices[index]->getAddress().c_str(), deviceaddress) == 0 )
                {
                    XBT_D_INFO(("removeDevice: device objpath {%s} ", devices[index]->getObjPath().c_str()));
                    DBus :: Path device(devices[index]->getObjPath().c_str());
                    devices[index]->SetRemoveRequestId(req_id);
                    this->RemoveDevice(device);
                    deviceFound = true;
                    res = 0;
                    break;
                }
            } catch(DBus::Error error) {
                XBT_D_ERROR(("removeDevice: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()

    if(deviceFound && !res)
    {
        XBT_D_INFO(("removeDevice: %s gets success", deviceaddress));
    }else
    {
        _xbth_send_remove_device_event(getIface().c_str(),deviceaddress,req_id);
        XBT_D_INFO(("removeDevice: %s failed", deviceaddress));
        res = -1;
    }
    return res;
}

int32_t Adapter::startDeviceDiscovery()
{
    int32_t res = -1;
    XBT_D_INFO(("startDeviceDiscovery: <Entry>"));
    try {
        this->StartDiscovery();
        res = 0;
    } catch(DBus::Error error) {
        res = -1;
        XBT_D_ERROR(("startDeviceDiscovery: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("startDeviceDiscovery: <Exit> Status {%d} ", res));
    return res;
}

int32_t Adapter::stopDeviceDiscovery()
{
    int32_t res = -1;
    XBT_D_INFO(("stopDeviceDiscovery: <Entry>"));
    try {
        this->StopDiscovery();
        res = 0;
    } catch(DBus::Error error) {
        res = -1;
        XBT_D_ERROR(("stopDeviceDiscovery: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("stopDeviceDiscovery: <Exit> Status {%d} ", res));
    return res;
}

int32_t Adapter::pairDevice(char* deviceAddress, uint32_t req_id)
{
    int32_t res = -1;
    bool deviceFound = false;
    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD payload = {0};
    XBT_D_INFO(("pairDevice: deviceAddress{%s} total {%d}\n", deviceAddress, devices.size()));

    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("pairDevice: device is empty{0}"));
    }
    else
    {
        for(int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
                {
                    devices[index]->SetPairRequestId(req_id);
                    deviceFound = true;
                    devices[index]->Pair( );
                    res = 0;
                    break;
                }
            } catch(DBus::Error error) {
                res = -1;
                devices[index]->SetPairRequestId(XBT_REQUEST_ID_INVALID);
                XBT_D_ERROR(("pairDevice: {error: {%s} msg: {%s}}",  error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()

    if(!deviceFound)
    {
        XBT_D_ERROR(("pairDevice: device Not found"));
        strcpy(payload.if_name, getIface().c_str());
        payload.deviceinfo = NULL;
        payload.property = XBT_REMOTE_DEV_PROPERTY_PAIRED;
        payload.status = 0;
        payload.reason = XBT_PAIRING_STATUS_DEVICE_NOT_FOUND;
        payload.request_id = req_id;
        _xbth_send_property_change_event(&payload);
        res = -1;
    }
    if(deviceFound && !res)
    {
        XBT_D_INFO(("pairDevice: %s gets success", deviceAddress));
    }
    else
    {
        XBT_D_INFO(("pairDevice: %s failed", deviceAddress));
        res = -1;
    }
    return res;
}

int32_t Adapter::cancelPair(char* deviceAddress)
{
    int32_t res = -1;
    bool deviceFound = false;
    XBT_D_INFO(("cancelPair: deviceAddress(%s)", deviceAddress));

    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("cancelPair: device is empty{0}"));
    }
    else
    {
        for(int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
                {
                    devices[index]->SetPairRequestId(XBT_REQUEST_ID_INVALID);
                    devices[index]->CancelPairing();
                    res = 0; deviceFound = true;
                    break;
                }
            } catch(DBus::Error error) {
               res = -1;
               XBT_D_ERROR(("cancelPair: {error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
    if(deviceFound && !res)
    {
        XBT_D_INFO(("cancelPair: %s gets success", deviceAddress));
    }
    else
    {
        XBT_D_INFO(("cancelPair: %s failed", deviceAddress));
        res = -1;
    }
    return res;
}

int32_t Adapter::connectDevice(char* deviceAddress, uint32_t req_id)
{
    int32_t res = -1;
    bool deviceFound = false;
    XBT_D_INFO(("connectDevice: deviceAddress(%s)", deviceAddress));

    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("connectDevice: device is empty{0}"));
    }
    else
    {
        for(int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
                {
                    devices[index]->SetConnectRequestId(req_id);
                    devices[index]->Connect();
                    res = 0; deviceFound = true;
                    break;
                }
            } catch(DBus::Error error) {
               res = -1;
               devices[index]->SetConnectRequestId(XBT_REQUEST_ID_INVALID);
               XBT_D_ERROR(("connectDevice: {error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()

    if(deviceFound && !res)
    {
        XBT_D_INFO(("connectDevice: %s gets success", deviceAddress));
    }
    else
    {
        XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD payload = {0};
        strcpy(payload.if_name, getIface().c_str());
        payload.deviceinfo = NULL;
        payload.property = XBT_REMOTE_DEV_PROPERTY_CONNECTED;
        payload.status = XBT_CONNECTION_STATUS_CONNECT_NOT_PROCESSED;
        payload.request_id = req_id;
        _xbth_send_property_change_event(&payload);
        res = -1;
        XBT_D_INFO(("connectDevice: %s failed{dev not found}", deviceAddress));
    }
    return res;
}

int32_t Adapter::disconnectDevice(char* deviceAddress, uint32_t req_id)
{
    int32_t res = -1;
    bool deviceFound = false;
    XBT_D_INFO(("disconnectDevice: deviceAddress(%s)", deviceAddress));

    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("disconnectDevice: device is empty{0}"));
    }
    else
    {
        for(int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
                {
                    devices[index]->SetConnectRequestId(req_id);
                    devices[index]->Disconnect();
                    res = 0; deviceFound = true;
                    break;
                }
            } catch(DBus::Error error) {
               res = -1;
               devices[index]->SetConnectRequestId(XBT_REQUEST_ID_INVALID);
               XBT_D_ERROR(("disconnectDevice: {error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
    if(deviceFound && !res)
    {
        XBT_D_INFO(("disconnectDevice: %s gets success", deviceAddress));
    }
    else
    {
        XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD payload = {0};
        strcpy(payload.if_name, getIface().c_str());
        payload.deviceinfo = NULL;
        payload.property = XBT_REMOTE_DEV_PROPERTY_CONNECTED;
        payload.status = XBT_CONNECTION_STATUS_DISCONNECT_NOT_PROCESSED;
        payload.request_id = req_id;
        _xbth_send_property_change_event(&payload);
        res = -1;
        XBT_D_INFO(("disconnectDevice: %s failed {dev not found}", deviceAddress));
    }
    return res;
}
int32_t Adapter::getMediaTransportProfileForRemoteDevice(char* deviceAddress,char*uuid,char* profile_status)
{
    int32_t res = -1;
    XBT_D_INFO(("getMediaTransportProfileForRemoteDevice: deviceAddress(%s) ", deviceAddress));

    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getMediaTransportProfileForRemoteDevice: device is empty{0}"));
    }
    else
    {
        for(int index = 0; index < (int)devices.size(); ++index)
        {
            if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
            {
                res = devices[index]->getMediaTransportProfileUUID(uuid,profile_status);
                break;
            }
        }
    }
    MUTEX_UNLOCK()

    if(!res)
    {
        XBT_D_INFO(("getMediaTransportProfileForRemoteDevice (%s)ForDevice: success, uuid {%s}",deviceAddress,uuid));
    }
    return res;
}

int32_t Adapter::getBatteryPercentage(char* deviceAddress, uint8_t *val)
{
    int32_t res = -1;
     XBT_D_INFO(("getBatteryPercentage: deviceAddress(%s)", deviceAddress));

#ifdef XBT_ENABLE_BATTERY_SERVICE
    MUTEX_LOCK()
    if(devices.empty())
    {
        XBT_D_ERROR(("getBatteryPercentage: device is empty{0}"));
    }
    else
    {
        for(int index = 0; index < (int)devices.size(); ++index)
        {
            try {
                if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
                {
                    *val = devices[index]->getBatteryPercentage();
                    res = 0;
                    break;
                }
            } catch(DBus::Error error) {
               XBT_D_ERROR(("getBatteryPercentage: {error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
    MUTEX_UNLOCK()
#endif
    return res;
}

int32_t Adapter::setDeviceDiscoveryFilter(XBT_SCAN_FILTER *filter)
{
    int32_t res = -1;
    int32_t count = 0;
    std::map< std::string, ::DBus::Variant > properties;
    XBT_D_INFO(("setDiscoveryFilter: filter->filter_by = %d", filter->filter_by));
    if(filter->filter_by & XBT_SCAN_FILTER_BY_SERVICE_UUID)
    {
        ::DBus::Variant var;
        ::DBus::MessageIter m = var.writer();
        std::vector< std::string >uuids;
        for (count=0; count < XBT_MAX_SERVICE_FILTERS && *(filter->uuids[count]) != '\0' ; count++)
        {
            uuids.push_back(filter->uuids[count]);
            XBT_D_INFO(("setDiscoveryFilter: uuid = %s", filter->uuids[count]));
        }
        m << uuids;
        std::string value("UUIDs");
        properties.insert(std::pair<std::string, ::DBus::Variant>(value, var));
    }
    if(filter->filter_by & XBT_SCAN_FILTER_BY_TRANSPORT)
    {
        ::DBus::Variant var;
        ::DBus::MessageIter m = var.writer();
        std::string transport((const char*)filter->transport);
        m << transport;
        std::string value("Transport");
        XBT_D_INFO(("setDiscoveryFilter: transport = %s %s", transport.c_str(), filter->transport));
        properties.insert(std::pair<std::string, ::DBus::Variant>(value, var));
    }
    try {
        this->SetDiscoveryFilter(properties);
        res = 0;
    } catch(DBus::Error error) {
        XBT_D_ERROR((" SetDiscoveryFilter failed{Error: {%s} Msg: {%s}}", error.name(),error.message()));
    }
    return res;
}

int32_t Adapter::setRemoteDeviceProperties(char* deviceAddress, int32_t property, void* data, uint32_t req_id)
{
     int32_t res = 0;
    XBT_D_INFO(("setRemoteDeviceProperties: {property: %d}}", property));

    MUTEX_LOCK()
    for(int index = 0; index < (int)devices.size(); ++index)
    {
        if( strcmp(devices[index]->getAddress().c_str(), deviceAddress) == 0 )
        {
            res = devices[index]->setProperties(property, data, req_id);
            break;
        }
    }
    MUTEX_UNLOCK()
    return res;
}
#ifdef XBT_ENABLE_BLUEZ_GATT_API
int32_t Adapter::acquirefd(const char* deviceAddress, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t res = -1;
    int  safec_ret_status = EOK;
    XBT_D_INFO(("acquirefd: {address: %s uuid: %s}}", deviceAddress, uuid));

    MUTEX_LOCK()
    for(int index = 0; index < (int)devices.size(); ++index)
    {
        if(ERR_IS_OK(strcmp_s(devices[index]->getAddress().c_str(),strnlen_s(devices[index]->getAddress().c_str(),XBT_DEVICE_ADDRESS_LENGTH), deviceAddress, &safec_ret_status)) && !(safec_ret_status))
        {
            devices[index]->acquireNotify(uuid,acquired_fd,acquired_mtu);
            res = 0;
            break;
        }
    }
    MUTEX_UNLOCK()
    return res;
}
int32_t Adapter::acquireWritefd(const char* deviceAddress, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t res = -1;
    int index = 0;
    int  safec_ret_status = EOK;
    XBT_D_INFO(("acquireWritefd: {address: %s uuid: %s}}", deviceAddress, uuid));

    MUTEX_LOCK()
    for(index = 0; index < (int)devices.size(); ++index)
    {
        if(ERR_IS_OK(strcmp_s(devices[index]->getAddress().c_str(),strnlen_s(devices[index]->getAddress().c_str(),XBT_DEVICE_ADDRESS_LENGTH), deviceAddress,&safec_ret_status)) && !(safec_ret_status))
        {
            devices[index]->acquireWrite(uuid,acquired_fd,acquired_mtu);
            res = 0;
            break;
        }
    }
    MUTEX_UNLOCK()
    return res;
}
int32_t Adapter::stopNotifyfd(const char* deviceAddress, const char* uuid)
{
    int32_t res = -1;
    int index = 0;
    int  safec_ret_status = EOK;
    XBT_D_INFO(("stopNotifyfd: {address: %s uuid: %s}}", deviceAddress, uuid));

    MUTEX_LOCK()
    for(index = 0; index < (int)devices.size(); ++index)
    {
        if(ERR_IS_OK(strcmp_s(devices[index]->getAddress().c_str(),strnlen_s(devices[index]->getAddress().c_str(),XBT_DEVICE_ADDRESS_LENGTH), deviceAddress,&safec_ret_status)) && !(safec_ret_status))
        {
            devices[index]->stopNotifyFd(uuid);
            res = 0;
            break;
        }
    }
    MUTEX_UNLOCK()
    return res;
}
int32_t Adapter::startNotify(const char* deviceAddress, const char* uuid)
{
    int32_t res = -1;
    int index = 0;
    int  safec_ret_status = EOK;
    XBT_D_INFO(("startNotify: {address: %s uuid: %s}}", deviceAddress, uuid));

    MUTEX_LOCK()
    for(index = 0; index < (int)devices.size(); ++index)
    {
        if(ERR_IS_OK(strcmp_s(devices[index]->getAddress().c_str(),strnlen_s(devices[index]->getAddress().c_str(),XBT_DEVICE_ADDRESS_LENGTH), deviceAddress,&safec_ret_status)) && !(safec_ret_status))
        {
            devices[index]->startNotify(uuid);
            res = 0;
            break;
        }
    }
    MUTEX_UNLOCK()
    return res;
}
#endif
RemoteDevice* Adapter::getRemoteDeviceInstance(XB5_FILTER_REMOTE_DEVICE *param)
{
    RemoteDevice *dev = NULL;
    if(devices.empty())
    {
        XBT_D_ERROR(("getRemoteDeviceInstance: Device list is empty"));
    }
    else
    {
        if(param->filterBy == XB5_DEVICE_FILTER_BY_INDEX)
        {
            if((param->filterParam.devIndx >= 0) &&
                (param->filterParam.devIndx < (int)devices.size()))
            {
                dev = devices[param->filterParam.devIndx];
            }
        }
        else if(param->filterBy == XB5_DEVICE_FILTER_BY_ADDRESS)
        {
            for(int idx=0; idx < (int)devices.size(); idx++)
            {
                if(devices[idx]->getAddress().compare(param->filterParam.devAddr) == 0)
                {
                    dev = devices[idx];
                    break;
                }
            }
        }
        else if(param->filterBy == XB5_DEVICE_FILTER_BY_OBJECT_PATH)
        {
            for(int idx=0; idx < (int)devices.size(); idx++)
            {
                if(devices[idx]->getObjPath().compare(param->filterParam.devObjPath) == 0)
                {
                    dev = devices[idx];
                    break;
                }
            }
        }
    }
    if(dev == NULL)
    {
        XBT_D_ERROR(("getRemoteDeviceInstance: No matching devices"));
    }
    else
    {
        XBT_D_INFO(("getRemoteDeviceInstance: Device found"));
    }
    return dev;
}
