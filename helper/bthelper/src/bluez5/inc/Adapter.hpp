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
* File Name                : Adapter.hpp
* Author                   : Bala
* Description              : Handling BlueZ D-Bus Adapter APIs.
***********************************************************************/

#ifndef __ADAPTER_HPP__
#define __ADAPTER_HPP__

class Adapter : public org::bluez::Adapter1_proxy, public DBus::IntrospectableProxy, public  DBus::ObjectProxy
{
private:
    std::string interfaceName;        
    std::vector<RemoteDevice*> devices;
    AdapterProperties* adapterProperty;

public:
    Adapter(DBus::Connection &connection, const char *path, const char *name, const char* iface);
    ~Adapter();
    std::string getIface();
    void addDeviceInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp);
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    void addGattServiceInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp);
    void addGattCharacteristicInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp);
    void addGattDescriptorInterface(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp);
    void removeGattServiceInterface(std::string objpath);
    void removeGattCharacteristicInterface(std::string objpath);
    void removeGattDescriptorInterface(std::string objpath);
#endif
    void removeDeviceInterface(std::string objpath);
    int32_t getProperties(void* data);
    int32_t setProperties(int32_t property, void* data);
    int32_t getNumDevices(uint16_t * const numEntries);
    int32_t getScanRemoteDevice(uint16_t indx, void* data);
    int32_t getRemoteDevice(char* deviceaddress, void* data);		
    int32_t getPairedRemoteDevices(uint16_t* no_of_paired_devices, void* data);
    int32_t getConnectedRemoteDevices(uint16_t* no_of_connected_devices, void* data);
    int32_t getScanRemoteDeviceByAddress(const char* deviceaddress, void* data);
    int32_t startDeviceDiscovery();
    int32_t stopDeviceDiscovery();
    int32_t pairDevice(char* deviceAddress,uint32_t req_id);
    int32_t cancelPair(char* deviceAddress);
    int32_t connectDevice(char* deviceAddress, uint32_t req_id);
    int32_t disconnectDevice(char* deviceAddress, uint32_t req_id);
    int32_t getBatteryPercentage(char* deviceAddress, uint8_t *val);
    int32_t removeDevice(char *deviceaddress, uint32_t req_id);
    int32_t setDeviceDiscoveryFilter(XBT_SCAN_FILTER *filter);
    RemoteDevice* getRemoteDeviceInstance(XB5_FILTER_REMOTE_DEVICE *param);
    int32_t setRemoteDeviceProperties(char* deviceAddress, int32_t property, void* data, uint32_t req_id);
    int32_t getMediaTransportProfileForRemoteDevice(char* deviceAddress,char*uuid,char* profile_status);
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    int32_t acquirefd(const char* deviceAddress, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
    int32_t acquireWritefd(const char* deviceAddress, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
    int32_t stopNotifyfd(const char* deviceAddress, const char* uuid);
    int32_t startNotify(const char* deviceAddress, const char* uuid);
#endif
};
#endif //__ADAPTER__HPP__
