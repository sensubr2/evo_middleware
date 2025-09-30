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
* File Name                : MediaTransport.cpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus Battery1 APIs.
***********************************************************************/


#include <dbus-c++/dbus.h>
#include "MediaTransport.hpp"
#include "xbtdebug.h"
#include "xbt.h"


MediaTransport::MediaTransport(DBus::Connection &connection, const char *path, const char *name)
  : DBus::ObjectProxy(connection, path, name),objPath(path)
{

}

MediaTransport::~MediaTransport()
{
    XBT_D_INFO(("MediaTransport destructor got called..."));
}
std::string MediaTransport::getObjPath()
{
    return this->objPath;
}
std::string MediaTransport::getProfileUUID()
{
    return this->UUID();
}

