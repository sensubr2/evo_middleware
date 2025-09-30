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

#ifndef __OBJECT_MANAGER_HPP__
#define __OBJECT_MANAGER__HPP__

class ObjectManager : public org::freedesktop::DBus::ObjectManager_proxy, 
    public  DBus::IntrospectableProxy, public DBus::ObjectProxy
{
public:
    ObjectManager(DBus::Connection &connection, const std::string& serverPath,const char* servicePath);
    void InterfacesAdded(const ::DBus::Path& object, const std::map< std::string, std::map< std::string,
                                                                 ::DBus::Variant > >& interfaces);
    void InterfacesRemoved(const ::DBus::Path& object, const std::vector< std::string >& interfaces);
private:
    std::vector<std::string> pending_battery_device_path; // Device path to be processed
    RemoteDevice* GetDeviceInstance(const char *service, const char *device_path);
};
#endif // __OBJECT_MANAGER__HPP__
