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
* File Name                : AgentServer.cpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus Agent1 APIs.
***********************************************************************/

#include <dbus-c++/dbus.h>
#include <string.h>
#include "xbt.h"
#include "xbt.h"
#include "xbtstack.h"
#include "xbtdebug.h"
#include "Agent1_v5_50_Adaptor.hpp"
#include "AgentServer.hpp"

AgentServer::AgentServer(DBus::Connection &connection,const char *path, const char* caps)
  : DBus::ObjectAdaptor(connection, path)
{
    agentCapability = caps;
    agentPath = path;
}
void AgentServer::Release()
{
    XBT_D_INFO(("AgentServer::Release: NOT IMPLEMENTED"));
}
std::string AgentServer::RequestPinCode(const ::DBus::Path& device)
{
    XBT_D_INFO(("AgentServer::RequestPinCode: device{%s}",device.c_str()));    
    XBT_D_INFO(("AgentServer::RequestPinCode: NOT IMPLEMENTED"));
    return "";
}
void AgentServer::DisplayPinCode(const ::DBus::Path& device, const std::string& pincode)
{
    XBT_D_INFO(("AgentServer::DisplayPinCode: device{%s} pincode{%s}",device.c_str(), pincode.c_str()));    
    XBT_D_INFO(("AgentServer::DisplayPinCode: NOT IMPLEMENTED"));
}
uint32_t AgentServer::RequestPasskey(const ::DBus::Path& device)
{
   XBT_D_INFO(("AgentServer::RequestPasskey: device{%s}",device.c_str()));   
   XBT_D_INFO(("AgentServer::RequestPasskey: NOT IMPLEMENTED"));
   return 0;
}
void AgentServer::DisplayPasskey(const ::DBus::Path& device, const uint32_t& passkey, const uint16_t& entered)
{
    XBT_D_INFO(("AgentServer::DisplayPasskey: device{%s} passkey{%u} entered{%d}",device.c_str(), passkey, entered));    
    XBT_D_INFO(("AgentServer::DisplayPasskey: NOT IMPLEMENTED"));
}
void AgentServer::RequestConfirmation(const ::DBus::Path& device, const uint32_t& passkey)
{
    XBT_D_INFO(("AgentServer::RequestConfirmation: device{%s} passkey{%u}",device.c_str(), passkey));    
    XBT_D_INFO(("AgentServer::RequestConfirmation: NOT IMPLEMENTED"));
}
void AgentServer::RequestAuthorization(const ::DBus::Path& device)
{
    XBT_D_INFO(("AgentServer::RequestAuthorization: device{%s}",device.c_str()));    
    XBT_D_INFO(("AgentServer::RequestAuthorization: NOT IMPLEMENTED"));
}
void AgentServer::AuthorizeService(const ::DBus::Path& device, const std::string& uuid)
{
    XBT_D_INFO(("AgentServer::AuthorizeService: device{%s} uuid{%s}",device.c_str(), uuid.c_str()));    
    XBT_D_INFO(("AgentServer::AuthorizeService: NOT IMPLEMENTED"));
}
void AgentServer::Cancel()
{
    XBT_D_INFO(("AgentServer::Cancel: NOT IMPLEMENTED"));
}

std::string AgentServer::getAgentPath()
{
   return agentPath;
}
std::string AgentServer:: getAgentCapability()
{
   return agentCapability;
}
