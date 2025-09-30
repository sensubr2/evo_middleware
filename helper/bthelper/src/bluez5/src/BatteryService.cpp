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
* File Name                : BatteryService.cpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus Battery1 APIs.
***********************************************************************/


#include <dbus-c++/dbus.h>
#include "BatteryService.hpp"
#include "xbtdebug.h"
#include "xbt.h"


BatteryService::BatteryService(DBus::Connection &connection, const char *path, const char *name)
  : DBus::ObjectProxy(connection, path, name),objPath(path)
{
}

BatteryService::~BatteryService()
{
    XBT_D_INFO(("BatteryService destructor got called..."));
}
std::string BatteryService::getObjPath()
{
    return this->objPath;
}

