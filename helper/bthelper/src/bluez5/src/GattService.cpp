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
* File Name                : GattService.cpp
* Author                   : Suman Pal
* Description              : Handling BlueZ D-Bus GattService1 APIs.
***********************************************************************/

#include <dbus-c++/dbus.h>
#include <string.h>
#include <cstring>
#include "xbt.h"
#include "xbtstack.h"
#include "xb5manager.h"
#include "xbtdebug.h"
#include "xbthandler.h"
#include "GattService1Proxy.hpp"
#include "GattService.hpp"

GattService::GattService(DBus::Connection &connection, const char *path, const char *name)
  : DBus::ObjectProxy(connection, path, name),objPath(path)
{
    uuid = this->UUID();
    XBT_D_INFO(("GattService Constructor: path {%s} uuid {%s}", objPath.c_str(), uuid.c_str()));
}
GattService::~GattService()
{
    XBT_D_INFO(("GattService destructor got called...:"));
}

std::string GattService::getObjPath()
{
    return this->objPath;
}

std::string GattService::getUUID()
{
    return this->uuid;
}

void GattService::parseProperties(std::map< std::string, ::DBus::Variant >& devProp)
{
    for(auto it = devProp.begin(); it != devProp.end(); ++it)
    {
        std::string prType = (*it).first;
        ::DBus::Variant dict_var = (*it).second;
        XBT_D_INFO(("GattService::parseProperties: property{%s} ",prType.c_str()));
    }
}

