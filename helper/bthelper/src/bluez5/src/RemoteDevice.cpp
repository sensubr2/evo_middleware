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
* File Name                : RemoteDevice.cpp
* Author                   : Bala
* Description              : Handling BlueZ D-Bus Device1 APIs.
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
#include "MediaTransportProperty.hpp"
#include "MediaTransport.hpp"
#include "RemoteDeviceProperty.hpp"
#include "RemoteDevice.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"
#ifdef XBT_ENABLE_BATTERY_SERVICE
#include "BatteryService.hpp"
#endif

extern "C"
{
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
}

using namespace std;

RemoteDevice::RemoteDevice(DBus::Connection &connection, const char *path, const char *SrvName)
  : DBus::ObjectProxy(connection, path, SrvName),objPath(path)
{
    paired = false;
    trusted = false;
    blocked = false;
    legacyPairing = false;
    rssi = -1;
    connected = false;
    connectedToBeNotified = false;
    servicesResolved = false;
    deviceclass = 0;
    address="";
    addressType="";
    this->name = "";
    this->alias = "";
    this->icon = "";
    pairReqId = XBT_REQUEST_ID_INVALID;
    connectReqId = XBT_REQUEST_ID_INVALID;
    setpropertyReqId = XBT_REQUEST_ID_INVALID;
    removeReqId = XBT_REQUEST_ID_INVALID;
    appearance = 0;
    deviceclass = 0;
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    try {
        this->deviceProp = new RemoteDeviceProperties(*(manager->getConnection()),path,XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
        if( this->deviceProp == NULL )
        {
            XBT_D_FATAL(("RemoteDevice::RemoteDevice: device property creation failed(memory allocation failed)"));
        }
    }  catch(DBus::Error error) {
        XBT_D_ERROR(("RemoteDevice: device property failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    transportObj = NULL;
    transportProp = NULL;
#ifdef XBT_ENABLE_BATTERY_SERVICE
    battery = NULL;
#endif

}

RemoteDevice::~RemoteDevice()
{
    XBT_D_INFO(("RemoteDevice::~RemoteDevice: destructor called"));
    try {
        if(this->deviceProp)
        {
            delete this->deviceProp;
        }
        if(this->transportObj)
        {
            delete this->transportObj;
        }
        if(this->transportProp)
        {
            delete this->transportProp;
        }
#ifdef XBT_ENABLE_BATTERY_SERVICE
        if(this->battery)
        {
            delete this->battery;
        }
#endif
        while(!uuids.empty())
        {
            uuids.erase(uuids.begin());
        }

#ifdef XBT_ENABLE_BLUEZ_GATT_API
        while(!gattServices.empty()){
            gattServices.erase(gattServices.begin());
        }

        while(!gattCharacteristics.empty()){
            gattCharacteristics.erase(gattCharacteristics.begin());
        }

        while(!gattDescriptors.empty()){
            gattDescriptors.erase(gattDescriptors.begin());
        }
#endif
    }catch(DBus::Error error){
        XBT_D_ERROR(("~remoteDevice failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}

#ifdef XBT_ENABLE_BLUEZ_GATT_API
void RemoteDevice::addGattService(const char* gattObjPath,std::map< std::string, ::DBus::Variant >& gattSrvProp)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD  gattUUIDPayload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    GattService* gattService = new GattService(*(manager->getConnection()),gattObjPath, XB5_BLUETOOTH_STACK_SERVICE_NAME);
    if( gattService == NULL )
    {
         XBT_D_FATAL(("addGattService: add gatt failed(memory allocation failed) {%s}", gattObjPath));
    }
    else
    {
        gattServices.push_back(gattService);
        gattService->parseProperties(gattSrvProp);
        XBT_D_INFO(("addGattService:: UUID[%s] added for devices name [%s]",gattService->getUUID().c_str(),this->Name().c_str()));
        strcpy_s(gattUUIDPayload.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH, manager->getAdapter()->getIface().c_str());
        gattUUIDPayload.deviceinfo = &dev_info;
        this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
        strcpy_s(gattUUIDPayload.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,gattService->getUUID().c_str());
        gattUUIDPayload.uuid.uuid_type = XBT_GATT_UUID_TYPE_SERVICE;
        gattUUIDPayload.uuid.uuid_property.primary = gattService->Primary();
        gattUUIDPayload.uuid.uuid_property.state = XBT_GATT_UUID_STATE_ADDED;
        gattUUIDPayload.uuid.fd = 0;
        /*
        * Sending Gatt Service added event is not required as of now.
        * Adding this event into the queue, may require to increase the queue size.  
        */
        /*_xbth_update_device_gatt_status(&gattUUIDPayload);*/
    }
}

void RemoteDevice::addGattCharacteristic(const char* gattObjPath,std::map< std::string, ::DBus::Variant >& gattCharProp)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD  gattUUIDPayload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    GattCharacteristic* gattCharacteristic = new GattCharacteristic(*(manager->getConnection()),gattObjPath, XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
    if( gattCharacteristic == NULL )
    {
         XBT_D_FATAL(("addGattCharacteristic: add gatt characteristic failed(memory allocation failed) {%s}", gattObjPath));
    }
    else
    {
        gattCharacteristics.push_back(gattCharacteristic);
        gattCharacteristic->parseProperties(gattCharProp);
        XBT_D_INFO(("addGattCharacteristic:: UUID[%s] added for devices name [%s]",gattCharacteristic->getUUID().c_str(),this->Name().c_str()));
        strcpy_s(gattUUIDPayload.if_name, XBT_DEVICE_INTERFACE_NAME_LENGTH,manager->getAdapter()->getIface().c_str());
        gattUUIDPayload.deviceinfo = &dev_info;
        this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
        strcpy_s(gattUUIDPayload.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,gattCharacteristic->getUUID().c_str());
        gattUUIDPayload.uuid.uuid_type = XBT_GATT_UUID_TYPE_CHARACTERISTIC;
        gattUUIDPayload.uuid.uuid_property.flag = gattCharacteristic->getFlagValue();
        gattUUIDPayload.uuid.uuid_property.state = XBT_GATT_UUID_STATE_ADDED;
        gattUUIDPayload.uuid.fd = 0;
        gattUUIDPayload.uuid.prop_type = (XBT_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE | XBT_GATT_UUID_PROPERTY_TYPE_FLAG);
        gattUUIDPayload.uuid.uuid_property.value.len = 0;
        XBT_D_INFO(("addGattCharacteristic:: UUID[%s] flag {0x%x} property type {0x%x} added event posting",
            gattCharacteristic->getUUID().c_str(),gattUUIDPayload.uuid.uuid_property.flag,gattUUIDPayload.uuid.prop_type));
        _xbth_update_device_gatt_status(&gattUUIDPayload);
    }
}

void RemoteDevice::addGattDescriptor(const char* gattObjPath,std::map< std::string, ::DBus::Variant >& gattDescProp)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD  gattUUIDPayload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    GattDescriptor* gattDescriptor = new GattDescriptor(*(manager->getConnection()),gattObjPath, XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
    if( gattDescriptor == NULL )
    {
         XBT_D_FATAL(("addGattDescriptor: add gatt descriptor failed(memory allocation failed) {%s}", gattObjPath));
    }
    else
    {
        gattDescriptors.push_back(gattDescriptor);
        gattDescriptor->parseProperties(gattDescProp);
        XBT_D_INFO(("addGattDescriptor:: UUID[%s] added for devices name [%s]",gattDescriptor->getUUID().c_str(),this->Name().c_str()));
        strcpy_s(gattUUIDPayload.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH, manager->getAdapter()->getIface().c_str());
        gattUUIDPayload.deviceinfo = &dev_info;
        this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
        strcpy_s(gattUUIDPayload.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,gattDescriptor->getUUID().c_str());
        gattUUIDPayload.uuid.uuid_type = XBT_GATT_UUID_TYPE_DESCRIPTOR;
        gattUUIDPayload.uuid.uuid_property.flag = gattDescriptor->getFlagValue();
        gattUUIDPayload.uuid.uuid_property.state = XBT_GATT_UUID_STATE_ADDED;
        gattUUIDPayload.uuid.fd = 0;
        gattUUIDPayload.uuid.prop_type = (XBT_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE | XBT_GATT_UUID_PROPERTY_TYPE_FLAG);
        gattUUIDPayload.uuid.uuid_property.value.len = 0;
        /*
        * Sending Gatt descriptor added event is not required as of now.
        * Adding this event into the queue, may require to increase the queue size.
        */
        /*_xbth_update_device_gatt_status(&gattUUIDPayload);*/
    }
}
void RemoteDevice::removeGattService(std::string path)
{
    if(this->gattServices.empty())
    {
        XBT_D_INFO(("RemoteDevice::removeGattService: gattServices is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattServices.size(); ++index)
        {
            try
            {
                if(this->gattServices[index]->getObjPath() == path)
                {
                    XBT_D_INFO(("RemoteDevice::removeGattService: delete gattService{ObjPath:{%s}}",this->gattServices[index]->getObjPath().c_str()));
                    delete this->gattServices[index];
                    this->gattServices.erase(this->gattServices.begin()+index);
                    break;
                }
            }catch(DBus::Error error)
            {
                XBT_D_ERROR(("removeGattService: remove GattService failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
}
void RemoteDevice::removeGattCharacteristic(std::string path)
{
    if(this->gattCharacteristics.empty())
    {
        XBT_D_INFO(("RemoteDevice::removeGattCharacteristic: GattCharacteristic is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattCharacteristics.size(); ++index)
        {
            try
            {
                if(this->gattCharacteristics[index]->getObjPath() == path)
                {
                    XBT_D_INFO(("RemoteDevice::removeGattCharacteristic: delete gattCharacteristic{ObjPath:{%s}}",this->gattCharacteristics[index]->getObjPath().c_str()));
                    delete this->gattCharacteristics[index];
                    this->gattCharacteristics.erase(this->gattCharacteristics.begin()+index);
                    break;
                }
            }catch(DBus::Error error)
            {
                XBT_D_ERROR(("removeGattCharacteristic: remove GattCharacteristic failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
}

void RemoteDevice::removeGattDescriptor(std::string path)
{
    if(this->gattDescriptors.empty())
    {
        XBT_D_INFO(("RemoteDevice::removeGattDescriptor: GattDescriptor is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattDescriptors.size(); ++index)
        {
            try
            {
                if(this->gattDescriptors[index]->getObjPath() == path)
                {
                    XBT_D_INFO(("RemoteDevice::removeGattDescriptor: delete gattDescriptor{ObjPath:{%s}}",this->gattDescriptors[index]->getObjPath().c_str()));
                    delete this->gattDescriptors[index];
                    this->gattDescriptors.erase(this->gattDescriptors.begin()+index);
                    break;
                }
            }catch(DBus::Error error)
            {
                XBT_D_ERROR(("removeGattDescriptor: remove GattDescriptor failed{error: {%s} msg: {%s}}", error.name(),error.message()));
            }
        }
    }
}

#endif

std::string RemoteDevice::getObjPath()
{
    return this->objPath;
}

std::string RemoteDevice::getAddress()
{
    return this->address;
}

bool RemoteDevice::getpaired()
{
    return this->paired;
}

bool RemoteDevice::getConnected()
{
    bool isConnected = false;
    /* Some devices are not giving proper connected notification so always check it */
    try {
        isConnected = this->Connected();
    } catch(DBus::Error error) {
        XBT_D_ERROR(("getConnected: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return isConnected;
}

bool RemoteDevice::getServicesResolved()
{
    bool isServicesResolved = false;
    /* Some devices are not giving proper servicesResolved notification so always check it */
    try {
        isServicesResolved = this->ServicesResolved();
    } catch(DBus::Error error) {
        XBT_D_ERROR(("getServicesResolved: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return isServicesResolved;
}

bool RemoteDevice::parseProperties(std::map< std::string, ::DBus::Variant >& devProp)
{
    for(auto it = devProp.begin(); it != devProp.end(); ++it)
    {
        std::string prType = (*it).first;
        ::DBus::Variant dict_var = (*it).second;
        if(prType.compare("Address") == 0)
        {
            this->address = dict_var.reader().get_string();
        }
        else if(prType.compare("Name") == 0)
        {
            this->name = dict_var.reader().get_string();
        }
        else if(prType.compare("Alias") == 0)
        {
            this->alias = dict_var.reader().get_string();
        }
        else if(prType.compare("Icon") == 0)
        {
            this->icon = dict_var.reader().get_string();
        }
        else if(prType.compare("Class") == 0)
        {
            this->deviceclass = dict_var.reader().get_uint32();
        }
        else if(prType.compare("RSSI") == 0)
        {
            this->rssi = dict_var.reader().get_int16();
        }
        else if(prType.compare("Paired") == 0)
        {
            this->paired = dict_var.reader().get_bool();
        }
        else if(prType.compare("LegacyPairing") == 0)
        {
            this->legacyPairing = dict_var.reader().get_bool();
        }
        else if(prType.compare("Connected") == 0)
        {
            this->connected = dict_var.reader().get_bool();
            if (!this->connected)
            {
                /* Fetching the latest value for Connected and updating.
                 * There may be a chance that Connected notification might have missed.
                 */
                this->connected = this->getConnected();
            }
            this->connectedToBeNotified = this->connected;
        }
        else if(prType.compare("Trusted") == 0)
        {
            this->trusted = dict_var.reader().get_bool();
        }
        else if(prType.compare("ServicesResolved") == 0)
        {
            this->servicesResolved = dict_var.reader().get_bool();
            if (!this->servicesResolved)
            {
                /* Fetching the latest value for ServicesResolved and updating.
                 * There may be a chance that ServicesResolved notification might have missed.
                 */
                this->servicesResolved = this->getServicesResolved();
            }
        }
        else if(prType.compare("UUIDs") == 0)
        {
            DBus::MessageIter ait = dict_var.reader();
            ait >> this->uuids;
        }
        else if(prType.compare("Appearance") == 0)
        {
            this->appearance = dict_var.reader().get_uint16();
        }
    }    

    XBT_D_INFO(("........New Device Info........"));
    XBT_D_INFO(("Name ::: {%s}",this->name.c_str()));
    XBT_D_INFO(("Address ::: {%s}",this->address.c_str()));
    XBT_D_INFO(("Alias ::: {%s}",this->alias.c_str()));
    XBT_D_INFO(("Paired ::: {%d}",this->paired));
    XBT_D_INFO(("RSSI ::: {%d}",this->rssi));
    XBT_D_INFO(("Connected ::: {%d}",this->connected));
    XBT_D_INFO(("Trusted ::: {%d}",this->trusted));
    XBT_D_INFO(("ServicesResolved ::: {%d}",this->servicesResolved));
    XBT_D_INFO(("Class ::: {%d}",this->deviceclass));
    XBT_D_INFO(("Appearance ::: {%d}",this->appearance));
    XBT_D_INFO(("Icon ::: {%s}",this->icon.c_str()));
    for(int count = 0; count < (int)this->uuids.size(); ++count)
    {
        XBT_D_INFO(("UUID ::: {%s}",this->uuids[count].c_str()));
    }
    XBT_D_INFO((".............................."));

    // As per the LHCR document, the device name shall not empty.
    return ( (this->name.empty()) ? false : true );
}

void RemoteDevice::fillProperties(XBT_SCAN_RESULT* deviceInfo)
{
    memset(deviceInfo, 0, sizeof(XBT_SCAN_RESULT));
    strcpy(deviceInfo->address, this->address.c_str());
    strcpy(deviceInfo->name,  this->name.c_str());
    strcpy(deviceInfo->friendly_name, this->alias.c_str());
    strcpy(deviceInfo->icon,this->icon.c_str());
    deviceInfo->dev_class = this->deviceclass;
    deviceInfo->paired = this->paired;
    deviceInfo->connected = this->connected;
    deviceInfo->legacy_pairing = this->legacyPairing;
    deviceInfo->servicesresolved = this->servicesResolved;
    deviceInfo->num_services = (uint8_t)(this->uuids.size());
    deviceInfo->appearance = this->appearance;
    for(int count = 0; (count < (int)this->uuids.size() && count < XBT_MAX_SERVICES_PER_DEVICES); ++count)
    {
        strcpy(deviceInfo->services[count], this->uuids[count].c_str());
    }
}

void RemoteDevice::fillProperties(XBT_REMOTE_DEVICE_INFO* deviceInfo)
{
    memset(deviceInfo, 0, sizeof(XBT_REMOTE_DEVICE_INFO));
    strcpy(deviceInfo->address, this->address.c_str());
    strcpy(deviceInfo->name,  this->name.c_str());
    strcpy(deviceInfo->friendly_name, this->alias.c_str());
    strcpy(deviceInfo->icon,this->icon.c_str());
    deviceInfo->paired = this->paired;
    deviceInfo->legacy_pairing = this->legacyPairing;
    deviceInfo->servicesresolved = this->servicesResolved;
    deviceInfo->num_services = (uint8_t)(this->uuids.size());
    deviceInfo->appearance = this->appearance;
    deviceInfo->dev_class = this->deviceclass;
    deviceInfo->connected = this->connected;
    deviceInfo->trusted = this->trusted;
    for(int count = 0; (count < (int)this->uuids.size() && count < XBT_MAX_SERVICES_PER_DEVICES); ++count)
    {
        strcpy(deviceInfo->services[count], this->uuids[count].c_str());
    }
}

int32_t RemoteDevice::getProperties(int32_t property, void* data)
{
    XBT_PROPERTY_VAL *propertyvalue = reinterpret_cast<XBT_PROPERTY_VAL *>(data);
    int32_t res = 0;
    XBT_D_INFO(("getProperties: {property: %d}}", property));
    try {
        switch(property)
        {
            case XBT_REMOTE_DEV_PROPERTY_SERVICES:
                this->servicesResolved = this->ServicesResolved();
                propertyvalue->val_bool = this->servicesResolved;
                break;
            case XBT_REMOTE_DEV_PROPERTY_PAIRED:
                this->paired = this->Paired();
                propertyvalue->val_bool = this->paired;
                break;
            case XBT_REMOTE_DEV_PROPERTY_CONNECTED:
                /* The EV_BT_CONNECT_STATUS was getting missed because of getProperties call modifying the value
                    Hence the value is fetched directly */
                propertyvalue->val_bool = this->Connected();
                break;
        }
    } catch(DBus::Error error) {
        res = -1;
        XBT_D_ERROR(("getProperties: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return res;
}

int32_t RemoteDevice::setProperties(int32_t property, void* data, uint32_t req_id)
{
    XBT_PROPERTY_VAL *propertyvalue = reinterpret_cast<XBT_PROPERTY_VAL *>(data);
    int32_t res = 0;
    XBT_D_INFO(("setProperties: {property: %d}}", property));
    try {
        if(property ==XBT_REMOTE_DEV_PROPERTY_TRUSTED)
        {
            this->setpropertyReqId = req_id;
            this->Trusted(propertyvalue->val_bool);
        }
        else
        {
            res = -1;
        }
    } catch(DBus::Error error) {
        res = -1;
        this->setpropertyReqId = XBT_REQUEST_ID_INVALID;
        XBT_D_ERROR(("setProperties: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return res;
}

void RemoteDevice::SetRemoveRequestId(uint32_t id)
{
    this->removeReqId = id;
}

uint32_t RemoteDevice::GetRemoveRequestId()
{
    return this->removeReqId;
}

void RemoteDevice::SetPairRequestId(uint32_t id)
{
    this->pairReqId = id;
}

uint32_t RemoteDevice::GetPairRequestId()
{
    return this->pairReqId;
}

uint32_t RemoteDevice::GetConnectRequestId()
{
    return this->connectReqId;
}

void RemoteDevice::SetConnectRequestId(uint32_t id)
{
    this->connectReqId = id;
}

uint32_t RemoteDevice::GetSetPropertyRequestId()
{
    return this->setpropertyReqId;
}
#ifdef XBT_ENABLE_BLUEZ_GATT_API
void RemoteDevice::acquireNotify(const char* uuid,int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t res = -1;
    int  safec_ret_status = EOK;

    XBT_D_INFO(("RemoteDevice::acquireNotify: {ENTRY}"));
    *acquired_fd = -1; *acquired_mtu = 0;
    if(this->gattCharacteristics.empty() || uuid == NULL)
    {
        XBT_D_INFO(("RemoteDevice::acquireNotify: gattCharacteristics is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattCharacteristics.size(); ++index)
        {
            if(ERR_IS_OK(strcmp_s(this->gattCharacteristics[index]->getUUID().c_str(),strnlen_s(this->gattCharacteristics[index]->getUUID().c_str(),XBT_DEVICE_SERVICE_UUIDS_LENGTH), uuid,&safec_ret_status)) && !(safec_ret_status))
            {
                res = gattCharacteristics[index]->acquireNotify(this->getObjPath().c_str(),acquired_fd,acquired_mtu);
                XBT_D_INFO(("addGattCharacteristic:: UUID[%s] acquireNotify for devices name [%s] result [%d]",gattCharacteristics[index]->getUUID().c_str(),this->Name().c_str(),res));
                break;
            }
        }
    }
    XBT_D_INFO(("RemoteDevice::acquireNotify: {EXIT}"));
}
void RemoteDevice::acquireWrite(const char* uuid,int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t res = -1;
    int  safec_ret_status = EOK;

    XBT_D_INFO(("RemoteDevice::acquireWrite: {ENTRY}"));
    *acquired_fd = -1; *acquired_mtu = 0;
    if(this->gattCharacteristics.empty() || uuid == NULL)
    {
        XBT_D_INFO(("RemoteDevice::acquireWrite: gattCharacteristics is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattCharacteristics.size(); ++index)
        {
            if(ERR_IS_OK(strcmp_s(this->gattCharacteristics[index]->getUUID().c_str(),strnlen_s(this->gattCharacteristics[index]->getUUID().c_str(),XBT_DEVICE_SERVICE_UUIDS_LENGTH), uuid,&safec_ret_status)) && !(safec_ret_status))
            {
                res = gattCharacteristics[index]->acquireWrite(this->getObjPath().c_str(),acquired_fd,acquired_mtu);
                XBT_D_INFO(("addGattCharacteristic:: UUID[%s] acquireWrite for devices name [%s], result [%d]",gattCharacteristics[index]->getUUID().c_str(),this->Name().c_str(),res));
                break;
            }
        }
    }
    XBT_D_INFO(("RemoteDevice::acquireWrite: {EXIT}"));
}
void RemoteDevice::stopNotifyFd(const char* uuid)
{
    int  safec_ret_status = EOK;
    int32_t res = -1;

    XBT_D_INFO(("RemoteDevice::stopNotifyFd: {ENTRY}"));

    if(this->gattCharacteristics.empty() || uuid == NULL)
    {
        XBT_D_INFO(("RemoteDevice::stopNotifyFd: gattCharacteristics is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattCharacteristics.size(); ++index)
        {
            if(ERR_IS_OK(strcmp_s(this->gattCharacteristics[index]->getUUID().c_str(),strnlen_s(this->gattCharacteristics[index]->getUUID().c_str(),XBT_DEVICE_SERVICE_UUIDS_LENGTH), uuid,&safec_ret_status)) && !(safec_ret_status))
            {
                res = gattCharacteristics[index]->stopNotify();
                XBT_D_INFO(("RemoteDevice:: UUID[%s] stopNotifyFd for devices name [%s], result [%d]",gattCharacteristics[index]->getUUID().c_str(),this->Name().c_str(),res));
                break;
            }
        }
    }
    XBT_D_INFO(("RemoteDevice::stopNotifyFd: {EXIT}"));
}

void RemoteDevice::startNotify(const char* uuid)
{
    int  safec_ret_status = EOK;
    int32_t res = -1;

    XBT_D_INFO(("RemoteDevice::startNotify: {ENTRY}"));
    if(this->gattCharacteristics.empty() || uuid == NULL)
    {
        XBT_D_INFO(("RemoteDevice::startNotify: gattCharacteristics is empty<<< ERROR>>>"));
    }
    else
    {
        for(int index = 0; index < (int)this->gattCharacteristics.size(); ++index)
        {
            if(ERR_IS_OK(strcmp_s(this->gattCharacteristics[index]->getUUID().c_str(),strnlen_s(this->gattCharacteristics[index]->getUUID().c_str(),XBT_DEVICE_SERVICE_UUIDS_LENGTH), uuid,&safec_ret_status)) && !(safec_ret_status))
            {
                res = gattCharacteristics[index]->startNotify();
                XBT_D_INFO(("RemoteDevice:: UUID[%s] startNotify for devices name [%s] result[%d]",gattCharacteristics[index]->getUUID().c_str(),this->Name().c_str(),res));
                break;
            }
        }
    }
    XBT_D_INFO(("RemoteDevice::startNotify: {EXIT}"));
}

#endif
void RemoteDevice::updateProperties(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties)
{
    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD payload = {0};
    XBT_REMOTE_DEVICE_INFO dev_info = {0};
    BluezManager* manager = BluezManager::getbluezManagerInstance();

    /* copying interface name and address */
    strcpy(payload.if_name, manager->getAdapter()->getIface().c_str());

    for(auto it = changed_properties.begin(); it != changed_properties.end(); ++it)
    {
        try {
            std::string prType = (*it).first;
            XBT_D_INFO(("RemoteDevice::updateProperties: prType{%s}", prType.c_str()));
            if(prType.compare("Connected") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isConnected = dict_var.reader().get_bool();
                if(this->connected != isConnected || this->GetConnectRequestId() != XBT_REQUEST_ID_INVALID
                    || (this->connectedToBeNotified && isConnected)) {
                    this->connected = isConnected;
                    payload.property = XBT_REMOTE_DEV_PROPERTY_CONNECTED;
                    payload.status = this->connected ? XBT_CONNECTION_STATUS_CONNECTED : XBT_CONNECTION_STATUS_DISCONNECTED;
                    payload.request_id = this->GetConnectRequestId();
                    payload.deviceinfo = &dev_info;
                    this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                    _xbth_send_property_change_event(&payload);
                    this->connectReqId = XBT_REQUEST_ID_INVALID;
                    XBT_D_INFO(("RemoteDevice::updateProperties: property{Connected} value{%d} address{%s} device{%s} reqId(){%d} connectedToBeNotified{%d}",
                        isConnected, this->address.c_str(), this->name.c_str(), payload.request_id, this->connectedToBeNotified));
                    XBT_D_INFO(("RemoteDevice::updateProperties: paired {%d} connected {%d} service_resolved {%d}",payload.deviceinfo->paired, payload.deviceinfo->connected, payload.deviceinfo->servicesresolved));
                    this->connectedToBeNotified = false;
                } else {
                    XBT_D_INFO(("RemoteDevice::updateProperties: property{Connected} value{%d} {Already same state}",isConnected));
                }
            }
            else if(prType.compare("Paired") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isPaired = dict_var.reader().get_bool();
                if(this->paired != isPaired || this->GetPairRequestId() != XBT_REQUEST_ID_INVALID) {
                    this->paired = isPaired;
                    payload.property = XBT_REMOTE_DEV_PROPERTY_PAIRED;
                    payload.status = this->paired;
                    payload.reason = isPaired ? XBT_PAIRING_STATUS_SUCCEED :  XBT_PAIRING_STATUS_FAILED;
                    payload.request_id = this->GetPairRequestId();
                    payload.deviceinfo = &dev_info;
                    this->SetPairRequestId(XBT_REQUEST_ID_INVALID);
                    this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                    _xbth_send_property_change_event(&payload);
                    XBT_D_INFO(("RemoteDevice::updateProperties: property{Paired} value {%d} address {%s} device{%s} reqId() = {%d} ", isPaired,this->address.c_str(), this->name.c_str(), payload.request_id));
                    XBT_D_INFO(("RemoteDevice::updateProperties: paired {%d} connected {%d} service_resolved {%d}",payload.deviceinfo->paired, payload.deviceinfo->connected, payload.deviceinfo->servicesresolved));
                } else {
                    XBT_D_INFO(("RemoteDevice::updateProperties: property{Paired} value{%d} {Already same state}",isPaired));
                }
            }
            else if(prType.compare("Trusted") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isTrusted = dict_var.reader().get_bool();
                this->trusted= isTrusted;
                payload.property = XBT_REMOTE_DEV_PROPERTY_TRUSTED;
                payload.status = this->trusted;
                payload.request_id = this->GetSetPropertyRequestId();
                payload.deviceinfo = &dev_info;
                this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                _xbth_send_property_change_event(&payload);
                this->setpropertyReqId = XBT_REQUEST_ID_INVALID;
                XBT_D_INFO(("RemoteDevice::updateProperties: property{Trusted} value{%d} address {%s} device{%s} reqId() = {%d}",isTrusted, this->address.c_str(), this->name.c_str(), payload.request_id));
                XBT_D_INFO(("RemoteDevice::updateProperties: paired {%d} connected {%d} service_resolved {%d}",payload.deviceinfo->paired, payload.deviceinfo->connected, payload.deviceinfo->servicesresolved));
            }
            else if(prType.compare("RSSI") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                int16_t valueRSSI = dict_var.reader().get_int16();
                this->rssi = valueRSSI;
                XBT_D_INFO(("RemoteDevice::updateProperties: property{RSSI} value{%d} device{%s}",valueRSSI,this->address.c_str()));
            }
            else if(prType.compare("ServicesResolved") == 0)
            {
                ::DBus::Variant dict_var = (*it).second;
                bool isServiceResolved = dict_var.reader().get_bool();
                this->servicesResolved = isServiceResolved;
                payload.property = XBT_REMOTE_DEV_PROPERTY_SERVICES;
                payload.status = this->servicesResolved;
                payload.deviceinfo = &dev_info;
                this->fillProperties(reinterpret_cast<XBT_REMOTE_DEVICE_INFO *>(&dev_info));
                _xbth_send_property_change_event(&payload);
                XBT_D_INFO(("RemoteDevice::updateProperties: property{ServicesResolved} value{%d} device{%s} ",isServiceResolved,this->name.c_str()));
                XBT_D_INFO(("RemoteDevice::updateProperties: paired {%d} connected {%d} service_resolved {%d}",payload.deviceinfo->paired, payload.deviceinfo->connected, payload.deviceinfo->servicesresolved));

                /* Notify connected if connectedToBeNotified (connected notification pending) */
                if (this->connectedToBeNotified && this->connected)
                {
                    payload.property = XBT_REMOTE_DEV_PROPERTY_CONNECTED;
                    payload.status = XBT_CONNECTION_STATUS_CONNECTED;
                    payload.request_id = this->GetConnectRequestId();
                    _xbth_send_property_change_event(&payload);
                    this->connectReqId = XBT_REQUEST_ID_INVALID;
                    XBT_D_INFO(("RemoteDevice::updateProperties: property{ServicesResolved} notify connected since connectedToBeNotified TRUE"));
                    this->connectedToBeNotified = false;
                }
            }

        } catch(DBus::Error error) {
            XBT_D_ERROR(("RemoteDevice::updateProperties: failed {interface{%d} error{%s} msg{%s}}", interface.c_str(), error.name(),error.message()));			
        } catch(...) {
            XBT_D_ERROR(("RemoteDevice::updateProperties: Unknown exception occured"));
        }
    }
}
void RemoteDevice::addMediaTransport(const char* path)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    try {
        MediaTransport *trnsprt = new MediaTransport(*(manager->getConnection()),path,XB5_BLUETOOTH_STACK_SERVICE_NAME);
        if(trnsprt == NULL)
        {
            XBT_D_FATAL(("Adding MediaTransport failed(Memory allocation failed) {%s}", path));
        }
        else
        {
            if(this->transportObj != NULL)
            {
                XBT_D_INFO(("Removing already existing MediaTransport Reference"));
                delete this->transportObj;
            }
            this->transportObj = trnsprt;
            XBT_D_INFO(("Successfully Added MediaTransport for {%s}",path));
        }
        MediaTransportProperties *trnsprtProp = new MediaTransportProperties(*(manager->getConnection()),path,XB5_BLUETOOTH_STACK_SERVICE_NAME,reinterpret_cast<void*>(this));
        if(trnsprtProp == NULL)
        {
            XBT_D_FATAL(("Adding MediaTransportProperties failed(Memory allocation failed) {%s}", path));
        }
        else
        {
            if(this->transportProp!= NULL)
            {
                XBT_D_INFO(("Removing already existing MediaTransportProperties Reference"));
                delete this->transportProp;
            }
            this->transportProp = trnsprtProp;
            XBT_D_INFO(("Successfully Added MediaTransportProperties for {%s}",path));
        }
    } catch(DBus::Error error) {
        if(this->transportObj != NULL) {
            XBT_D_INFO(("Removing already existing MediaTransport Reference"));
            delete this->transportObj;
        }
        this->transportObj = NULL;
        if(this->transportProp!= NULL) {
            XBT_D_INFO(("Removing already existing MediaTransportProperties Reference"));
            delete this->transportProp;
        }
        this->transportProp = NULL;
        XBT_D_ERROR(("addMediaTransport: {error: {%s} msg: {%s}} ", error.name(),error.message()));
    }
}

void RemoteDevice::removeMediaTransport(std::string path)
{
    try {
        if(this->transportObj && (this->transportObj->getObjPath() == path)) {
            delete this->transportObj;
            this->transportObj = NULL;
        }
        if(this->transportProp && (this->transportProp->getObjPath() == path)) {
            delete this->transportProp;
            this->transportProp= NULL;
        }
    } catch(DBus::Error error) {
        XBT_D_ERROR(("removeMediaTransport failed: {error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}

int32_t RemoteDevice::getMediaTransportProfileUUID(char *UUID,char* profile_status)
{
    int res = -1;
    std::string profile;
    std::string state;
    if(UUID != NULL && this->transportObj != NULL)
    {
        try 
        {
            profile = this->transportObj->UUID();
            strcpy(UUID,profile.c_str());
            state = this->transportObj->State();
            strcpy(profile_status,state.c_str());
            res = 0;
        } catch(DBus::Error error) {
               res = -1;
               XBT_D_ERROR(("getMediaTransportProfileUUID: {error: {%s} msg: {%s}}", error.name(),error.message()));
        }
    }
    return res;
}

#ifdef XBT_ENABLE_BATTERY_SERVICE
void RemoteDevice::addBatteryService(const char* path)
{
    BluezManager* manager = BluezManager::getbluezManagerInstance();
    try {
        BatteryService *btry = new BatteryService(*(manager->getConnection()),path,XB5_BLUETOOTH_STACK_SERVICE_NAME);
        if(btry == NULL)
        {
            XBT_D_FATAL(("Adding BatteryService failed(Memory allocation failed) {%s}", path));
        }
        else
        {
            if(this->battery != NULL)
            {
                XBT_D_INFO(("Removing already existing Battery Service Reference"));
                delete this->battery;
            }
            this->battery = btry;
            XBT_D_INFO(("Successfully Added battery service for {%s}",path));
        }
    } catch(DBus::Error error) {
        if(this->battery != NULL) {
            XBT_D_INFO(("Removing already existing Battery Service Reference"));
            delete this->battery;
        }
        this->battery = NULL;
        XBT_D_ERROR(("addBatteryService: {error: {%s} msg: {%s}} ", error.name(),error.message()));
    }
}

void RemoteDevice::removeBatteryService(std::string path)
{
    try {
        if(this->battery && (this->battery->getObjPath() == path)) {
            delete this->battery;
            this->battery = NULL;
        }
    } catch(DBus::Error error) {
        XBT_D_ERROR(("removeBatteryService failed {error: {%s} msg: {%s}}", error.name(),error.message()));
    }
}

uint8_t RemoteDevice::getBatteryPercentage()
{
    uint8_t batteryLife = 0;
    try {
        if(this->battery != NULL)
        {
            batteryLife = this->battery->Percentage();
        }
    } catch(DBus::Error error) {
        XBT_D_ERROR(("getBatteryPercentage: failed{error: {%s} msg: {%s}}", error.name(),error.message()));
    }
    return batteryLife;
}
#endif
