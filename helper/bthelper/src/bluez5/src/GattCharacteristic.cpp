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
* File Name                : GattCharacteristic.cpp
* Author                   : Suman Pal
* Description              : Handling BlueZ D-Bus GattCharacteristic1 APIs.
***********************************************************************/

#include <dbus-c++/dbus.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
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

extern "C"
{
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
}


GattCharacteristic::GattCharacteristic(DBus::Connection &connection, const char *path, const char *name, void* dev)
  : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    uuid = this->UUID();
    propFlag = 0;
    this->notify_fd = 0;
    this->write_fd = 0;
    this->device = dev;
    XBT_D_INFO(("GattCharacteristic Constructor: path {%s} uuid {%s}", objPath.c_str(), uuid.c_str()));
    try {
        this->charProp = new GattCharacteristicProperties(*(manager->getConnection()),path,XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
        if( this->charProp == NULL )
        {
            XBT_D_FATAL(("GattCharacteristic::GattCharacteristic: chracteristic property creation failed(memory allocation failed)"));
        }
    }  catch(DBus::Error error) {
        XBT_D_ERROR(("GattCharacteristic: chracteristic property failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}
GattCharacteristic::~GattCharacteristic()
{
    XBT_D_INFO(("GattCharacteristic destructor got called...:"));
    try
    {
        if(this->charProp)
        {
            delete this->charProp;
        }
    }catch(DBus::Error error)
    {
        XBT_D_ERROR(("~GattCharacteristic failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}
std::string GattCharacteristic::getObjPath()
{
    return this->objPath;
}

std::string GattCharacteristic::getUUID()
{
    return this->uuid;
}

void * GattCharacteristic ::getDeviceHandle()
{
    return this->device;
}
uint32_t GattCharacteristic::getFlagValue()
{
    return this->propFlag;
}

void GattCharacteristic::handleAcquiredCompleted(const XBT_GATT_UUID_STATE state,
                                                           const uint32_t uuid_fd)
{
    BluezManager    *manager = BluezManager::getbluezManagerInstance();
    RemoteDevice    *dev = reinterpret_cast<RemoteDevice*>(this->device);
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD   gattUUIDPayload = {0};
    XBT_REMOTE_DEVICE_INFO              dev_info = {0};

    strcpy_s(gattUUIDPayload.uuid.gatt_uuid,
        XBT_DEVICE_SERVICE_UUIDS_LENGTH, this->getUUID().c_str());
    gattUUIDPayload.uuid.uuid_type = XBT_GATT_UUID_TYPE_CHARACTERISTIC;
    gattUUIDPayload.uuid.uuid_property.flag = this->getFlagValue();
    gattUUIDPayload.uuid.uuid_property.state = state;
    gattUUIDPayload.uuid.uuid_property.value.len = 0;
    gattUUIDPayload.uuid.prop_type = (XBT_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE \
        | XBT_GATT_UUID_PROPERTY_TYPE_FLAG);
    gattUUIDPayload.uuid.fd = uuid_fd;

    strcpy_s(gattUUIDPayload.if_name,
        XBT_DEVICE_INTERFACE_NAME_LENGTH, manager->getAdapter()->getIface().c_str());
    gattUUIDPayload.deviceinfo = &dev_info;
    dev->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
    XBT_D_INFO(("GattCharacteristic:: handleAcquiredCompleted dev {%s} UUID[%s] "
        "uuid_fd {0x%x} state {0x%x} flag {0x%x} property type {0x%x} change event posting",
        dev_info.name, this->getUUID().c_str(), uuid_fd, state,
        gattUUIDPayload.uuid.uuid_property.flag, gattUUIDPayload.uuid.prop_type));
    _xbth_update_device_gatt_status(&gattUUIDPayload);
}

int32_t GattCharacteristic::acquireNotify(const char* device_path, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t res = 0;
    XBT_D_INFO(("GattCharacteristic::acquireNotify: {ENTRY}"));
    try
    {
        std::map< std::string, ::DBus::Variant > options;
        ::DBus::FileDescriptor fd;
        uint16_t mtu;
        this->AcquireNotify(options,fd,mtu);
        *acquired_fd = fd.get();
        *acquired_mtu = mtu;
        this->notify_fd = *acquired_fd;
        XBT_D_INFO(("GattCharacteristic::acquireNotify: {SUCCESS} {fd = %d mtu = %d} notify_acq:%d",
            *acquired_fd, *acquired_mtu, this->notify_acq));

        if (this->notify_acq) {
            handleAcquiredCompleted(XBT_GATT_UUID_STATE_NOTIFY_ACUIRED, this->notify_fd);
        }
    }catch(DBus::Error error)
    {
        res = -1;
        XBT_D_ERROR(("GattCharacteristic::acquireNotify: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("GattCharacteristic::acquireNotify: {EXIT}"));
    return res;
}

int32_t GattCharacteristic::acquireWrite(const char* device_path, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t res = 0;
    XBT_D_INFO(("GattCharacteristic::AcquireWrite: {ENTRY}"));
    try
    {
        std::map< std::string, ::DBus::Variant > options;
        ::DBus::FileDescriptor fd;
        uint16_t mtu;
        this->AcquireWrite(options,fd,mtu);
        *acquired_fd = fd.get();
        *acquired_mtu = mtu;
        this->write_fd = *acquired_fd;
        XBT_D_INFO(("GattCharacteristic::AcquireWrite: {SUCCESS} {fd = %d mtu = %d} write_acq:%d",
            *acquired_fd, *acquired_mtu, this->write_acq));

        if (this->write_acq) {
            handleAcquiredCompleted(XBT_GATT_UUID_STATE_WRITE_ACQUIRED, this->write_fd);
        }
    } catch(DBus::Error error) {
        res = -1;
        XBT_D_ERROR(("GattCharacteristic::AcquireWrite: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("GattCharacteristic::AcquireWrite: {EXIT}"));
    return res;
}

int32_t GattCharacteristic::write_attribute(char *val_str, uint16_t offset)
{
    uint8_t value[512];
    char *entry;
    unsigned int i;
    int32_t res = -1;

    XBT_D_INFO(("GattCharacteristic::write_attribute: cmd = %s offset = %d", val_str ? val_str : "NULL", offset));
    for (i = 0; (entry = strsep(&val_str, " \t")) != NULL; i++)
    {
        long int val;
        char *endptr = NULL;

        if (*entry == '\0')
        continue;

        if (i >=512)
        {
            XBT_D_INFO(("GattCharacteristic::write_attribute: {ERROR} Too much data"));
            res = -1;
            return res;
        }

        val = strtol(entry, &endptr, 0);
        if (!endptr || *endptr != '\0' || val > UINT8_MAX)
        {
            XBT_D_INFO(("GattCharacteristic::write_attribute: {ERROR} Invalid value at index %d", i));
            res = -1;
            return res;
        }

        value[i] = (uint8_t)val;
    }
    try
    {
            std::map<std::string,::DBus::Variant> options;
            ::DBus::Variant var;
            ::DBus::MessageIter m = var.writer();
             m << offset;
             std::string opt_type("offset");
             options.insert(std::pair<std::string,::DBus::Variant>(opt_type, var));
             std::vector<uint8_t> cmd_value(value, (value + i));
            this->WriteValue(cmd_value,options);
            res = 0;
    } catch(DBus::Error error)
    {
        XBT_D_ERROR(("GattCharacteristic::write_attribute: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("GattCharacteristic::write_attribute: Completed"));
    return res;
}

int32_t GattCharacteristic::stopNotify()
{
    int32_t res = 0;
    XBT_D_INFO(("stopNotify: <Entry>"));
    try
    {
        this->StopNotify();
    }catch(DBus::Error error)
    {
        res = -1;
        XBT_D_ERROR(("GattCharacteristic::stopNotify: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("stopNotify: <Exit>"));
    return res;
}

int32_t GattCharacteristic::startNotify()
{
    int32_t res = 0;
    XBT_D_INFO(("startNotify: <Entry>"));
    try
    {
        this->StartNotify();
    }catch(DBus::Error error)
    {
        res = -1;
        XBT_D_ERROR(("GattCharacteristic::startNotify: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    XBT_D_INFO(("startNotify: <Exit>"));
    return res;
}

void GattCharacteristic::parseProperties(std::map< std::string, ::DBus::Variant >& devProp)
{
    for(auto it = devProp.begin(); it != devProp.end(); ++it)
    {
        std::string prType = (*it).first;
        ::DBus::Variant dict_var = (*it).second;
        XBT_D_INFO(("GattCharacteristic::parseProperties: property{%s} ",prType.c_str()));
        if(prType.compare("Flags") == 0)
        {
            std::vector< std::string > flags;
            DBus::MessageIter ait = dict_var.reader();
            ait >> flags;
            for(int count = 0; count < (int)flags.size(); ++count)
            {
                XBT_D_INFO(("GattCharacteristic::parseProperties FLAGS String::: {%s}",flags[count].c_str()));
                if(flags[count].compare(XB5_GATT_UUID_FLAG_BROADCAST)== 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_BROADCAST;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_READ) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_READ;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_WRITE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_WRITE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_NOTIFY) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_NOTIFY;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_INDICATE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_INDICATE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_AUTH_WRITE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_AUTH_WRITE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_RELIABLE_WRITE) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_RELIABLE_WRITE;
                }
                if(flags[count].compare(XB5_GATT_UUID_FLAG_WRITABLE_AUX) == 0)
                {
                    this->propFlag |= XBT_GATT_UUID_FLAG_WRITABLE_AUX;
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
                XBT_D_INFO(("GattCharacteristic::parseProperties FLAG Value ::: {%x}",this->propFlag));
            }
        }
        if(prType.compare("Value") == 0)
        {
            std::vector<uint8_t> values;
            DBus::MessageIter ait = dict_var.reader();
            ait >> values;
            XBT_D_INFO(("GattCharacteristic::parseProperties Value Size[%d]",(int)values.size()));
            for(int count = 0; count < (int)values.size(); ++count)
            {
                XBT_D_INFO(("GattCharacteristic::parseProperties Value[%d] ::: {%hhu}",count,values[count]));
            }
        }
        if(prType.compare("WriteAcquired") == 0)
        {
            bool isWriteAcq = dict_var.reader().get_bool();
            this->write_acq = isWriteAcq;
            XBT_D_INFO(("GattCharacteristic::parseProperties WriteAcquired [%d]",isWriteAcq));
        }
        if(prType.compare("NotifyAcquired") == 0)
        {
            bool isNotifyAcq = dict_var.reader().get_bool();
            this->notify_acq = isNotifyAcq;
            XBT_D_INFO(("GattCharacteristic::parseProperties NotifyAcquired [%d]",isNotifyAcq));
        }
        if(prType.compare("Notifying") == 0)
        {
            bool isNotifying = dict_var.reader().get_bool();
            this->notifying = isNotifying;
            XBT_D_INFO(("GattCharacteristic::parseProperties Notifying [%d]",isNotifying));
        }
    }
}
void GattCharacteristic::updateProperties(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD  gattUUIDPayload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    RemoteDevice* dev = reinterpret_cast<RemoteDevice*>(this->device);
    for(auto it = changed_properties.begin(); it != changed_properties.end(); ++it)
    {
        try
        {
            std::string prType = (*it).first;
            XBT_D_INFO(("GattCharacteristic::updateProperties{%s} for UUID {%s} device name {%s}",prType.c_str(),this->getUUID().c_str(),dev->Name().c_str()));
            if(prType.compare("Value") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                std::vector<uint8_t> values;
                DBus::MessageIter ait = dict_var.reader();
                ait >> values;
                for(int count = 0; count < (int)values.size(); ++count)
                {
                    XBT_D_INFO(("GattCharacteristic::updateProperties Value[%d] ::: {%hhu}",count,values[count]));
                    gattUUIDPayload.uuid.uuid_property.value.data[count] = values[count];
                }
                gattUUIDPayload.uuid.uuid_property.value.len = values.size();
                strcpy_s(gattUUIDPayload.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,this->getUUID().c_str());
                gattUUIDPayload.uuid.uuid_type = XBT_GATT_UUID_TYPE_CHARACTERISTIC;
                gattUUIDPayload.uuid.uuid_property.flag = this->getFlagValue();
                gattUUIDPayload.uuid.fd = 0;
                gattUUIDPayload.uuid.prop_type = XBT_GATT_UUID_PROPERTY_TYPE_VALUE;
                strcpy_s(gattUUIDPayload.if_name, XBT_DEVICE_INTERFACE_NAME_LENGTH,manager->getAdapter()->getIface().c_str());
                gattUUIDPayload.deviceinfo = &dev_info;
                dev->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                XBT_D_INFO(("GattCharacteristic:: dev {%s} UUID[%s] flag {0x%x} property type {0x%x} change event posting",
                    dev_info.name,this->getUUID().c_str(),gattUUIDPayload.uuid.uuid_property.flag,gattUUIDPayload.uuid.prop_type));
                _xbth_update_device_gatt_status(&gattUUIDPayload);
            }
            if(prType.compare("WriteAcquired") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isWriteAcq = dict_var.reader().get_bool();
                XBT_D_INFO(("GattCharacteristic::updateProperties WriteAcquired [%d] write_fd[%d]",
                        isWriteAcq, this->write_fd));
                this->write_acq = isWriteAcq;

                // Wait for write_fd availability.
                // Notification will be sent in GattCharacteristic::acquireWrite once this->write_fd available.
                if ((isWriteAcq && this->write_fd) || (!isWriteAcq)) {
                    this->handleAcquiredCompleted(isWriteAcq ?
                        XBT_GATT_UUID_STATE_WRITE_ACQUIRED : XBT_GATT_UUID_STATE_STOP_WRITE_ACQUIRED,
                        this->write_fd);
                }
            }
            if(prType.compare("NotifyAcquired") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isNotifyAcq = dict_var.reader().get_bool();
                XBT_D_INFO(("GattCharacteristic::updateProperties NotifyAcquired [%d] notify_fd:%d",
                    isNotifyAcq, this->notify_fd));
                this->notify_acq= isNotifyAcq;

                // Wait for notify_fd availability.
                // Notification will be sent in GattCharacteristic::acquireNotify once this->notify_fd available.
                if ((isNotifyAcq && this->notify_fd) || (!isNotifyAcq)) {
                    this->handleAcquiredCompleted(isNotifyAcq ?
                        XBT_GATT_UUID_STATE_NOTIFY_ACUIRED : XBT_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED, this->notify_fd);
                }
            }
            if(prType.compare("Notifying") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isNotifying = dict_var.reader().get_bool();
                XBT_D_INFO(("GattCharacteristic::updateProperties Notifying [%d]",isNotifying));
                this->notifying = isNotifying;

                strcpy_s(gattUUIDPayload.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,this->getUUID().c_str());
                gattUUIDPayload.uuid.uuid_type = XBT_GATT_UUID_TYPE_CHARACTERISTIC;
                gattUUIDPayload.uuid.uuid_property.flag = this->getFlagValue();
                gattUUIDPayload.uuid.uuid_property.state = isNotifying ? XBT_GATT_UUID_STATE_NOTIFYING : XBT_GATT_UUID_STATE_STOP_NOTIFY;
                gattUUIDPayload.uuid.uuid_property.value.len = 0;
                gattUUIDPayload.uuid.prop_type = (XBT_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE | XBT_GATT_UUID_PROPERTY_TYPE_FLAG);
                gattUUIDPayload.uuid.fd = 0;

                strcpy_s(gattUUIDPayload.if_name, XBT_DEVICE_INTERFACE_NAME_LENGTH,manager->getAdapter()->getIface().c_str());
                gattUUIDPayload.deviceinfo = &dev_info;
                dev->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                XBT_D_INFO(("GattCharacteristic:: dev {%s} UUID[%s] flag {0x%x} property type {0x%x} change event posting",
                    dev_info.name,this->getUUID().c_str(),gattUUIDPayload.uuid.uuid_property.flag,gattUUIDPayload.uuid.prop_type));
                _xbth_update_device_gatt_status(&gattUUIDPayload);
            }
        } catch(DBus::Error error)
        {
            XBT_D_ERROR(("GattCharacteristic::updateProperties: failed {interface{%d} error{%s} msg{%s}}", interface.c_str(), error.name(),error.message()));
        }
    }
}
GattCharacteristicProperties::GattCharacteristicProperties(DBus::Connection &connection, const char *path, const char *name, void* charact) 
    : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    this->charactarestic= charact;
    XBT_D_INFO(("GattCharacteristicProperties::GattCharacteristicProperties: constructor called"));
}

GattCharacteristicProperties::~GattCharacteristicProperties()
{
    XBT_D_INFO(("GattCharacteristicProperties::GattCharacteristicProperties: destructor called"));
}

void GattCharacteristicProperties::PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties)
{
    GattCharacteristic* gattC = reinterpret_cast<GattCharacteristic*>(this->charactarestic);
    XBT_D_INFO(("GattCharacteristicProperties::PropertiesChanged "));
    gattC->updateProperties(interface,changed_properties);
}

