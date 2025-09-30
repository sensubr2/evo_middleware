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
* File Name                : RemoteDevice.hpp
* Author                   : Bala
* Description              : Handling BlueZ D-Bus Device1 APIs.
***********************************************************************/

#ifndef __REMOTE_DEVICE__HPP__
#define __REMOTE_DEVICE__HPP__

#ifdef XBT_ENABLE_BATTERY_SERVICE
#include "BatteryService.hpp"
#endif
#include "RemoteDeviceProperty.hpp"
#include "MediaTransportProperty.hpp"
#include "MediaTransport.hpp"

class RemoteDevice : public org::bluez::Device1_proxy, public DBus::IntrospectableProxy, public  DBus::ObjectProxy
{
private:
    std::string objPath;
    std::string address;
    std::string addressType;
    std::string name;
    std::string alias;
    uint32_t deviceclass;
    uint16_t appearance;
    std::string icon;
    bool paired;
    bool trusted;
    bool blocked;
    bool legacyPairing;
    int16_t rssi;
    bool connected;
    bool connectedToBeNotified; // Used to notify connected on bootup/paired device getting added.
    std::vector< std::string > uuids;
    std::string modalias;
    bool servicesResolved;
    uint32_t pairReqId;
    uint32_t connectReqId;
    uint32_t removeReqId;
    uint32_t setpropertyReqId;
    uint32_t pairCompletionStep;
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    std::vector<GattService*> gattServices;
    std::vector<GattCharacteristic*> gattCharacteristics;
    std::vector<GattDescriptor*> gattDescriptors;
#endif
    RemoteDeviceProperties *deviceProp;
    MediaTransport *transportObj;
    MediaTransportProperties *transportProp;
#ifdef XBT_ENABLE_BATTERY_SERVICE
    BatteryService *battery;
#endif
public:
     RemoteDevice(DBus::Connection &connection, const char *path, const char *srvName);
#ifdef XBT_ENABLE_BLUEZ_GATT_API
     void addGattService(const char* gattObjPath,std::map< std::string, ::DBus::Variant >& gattSrvProp);
     void addGattCharacteristic(const char* gattObjPath,std::map< std::string, ::DBus::Variant >& gattCharProp);
     void addGattDescriptor(const char* gattObjPath,std::map< std::string, ::DBus::Variant >& gattDescProp);
     void removeGattService(std::string path);
     void removeGattCharacteristic(std::string path);
     void removeGattDescriptor(std::string path);
#endif
     std::string getObjPath();
     std::string getAddress();
     bool getpaired();
     bool getConnected();
     bool getServicesResolved();
     bool parseProperties(std::map< std::string, ::DBus::Variant >& deviceProp);
     void updateProperties(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties);
     void fillProperties(XBT_REMOTE_DEVICE_INFO* deviceInfo);
     void fillProperties(XBT_SCAN_RESULT* deviceInfo);
     int32_t getProperties(int32_t property, void* data);
     int32_t setProperties(int32_t property, void* data, uint32_t req_id);
     void SetPairRequestId(uint32_t id);
     uint32_t GetPairRequestId();
     void SetConnectRequestId(uint32_t req_id);
     uint32_t GetConnectRequestId();
     void SetRemoveRequestId(uint32_t id);
     uint32_t GetRemoveRequestId();
     uint32_t GetSetPropertyRequestId();
     void addMediaTransport(const char* path);
     void removeMediaTransport(std::string path);
     int32_t getMediaTransportProfileUUID(char *UUID,char* profile_status);
#ifdef XBT_ENABLE_BLUEZ_GATT_API
     void acquireNotify(const char* uuid,int32_t* acquired_fd, uint16_t* acquired_mtu);
     void acquireWrite(const char* uuid,int32_t* acquired_fd, uint16_t* acquired_mtu);
     void stopNotifyFd(const char* uuid);
     void startNotify(const char* uuid);
#endif
#ifdef XBT_ENABLE_BATTERY_SERVICE
     void addBatteryService(const char* path);
     void removeBatteryService(std::string path);
     uint8_t getBatteryPercentage();
#endif
     ~RemoteDevice();
};
#endif //__REMOTE_DEVICE__HPP__
