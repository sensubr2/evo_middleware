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
* File Name                : MediaTransportProperty.hpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus MediaTransport1 Async. Property Changes .
**********************************************************************************/

#ifndef __MEDIA_TRANSPORT__PROPERTY_HPP__
#define __MEDIA_TRANSPORT__PROPERTY_HPP__

class MediaTransportProperties  : public org::freedesktop::DBus::Properties_proxy, public  DBus::IntrospectableProxy ,
    public  DBus::ObjectProxy
{
private:
    void *device;
    std::string objPath;

public:
    MediaTransportProperties(DBus::Connection &connection, const char *path, const char *name, void *dev);
    ~MediaTransportProperties();
    void PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties);
    std::string getObjPath();
};
#endif //__REMOTE_DEVICE__PROPERTY_HPP__

