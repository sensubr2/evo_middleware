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
* File Name                : AgentServer.hpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus Agent1 APIs.
***********************************************************************/

#ifndef __AGENT_SERVER___HPP__
#define __AGENT_SERVER___HPP__

class AgentServer
    : public org::bluez::Agent1_adaptor,
    public DBus::IntrospectableAdaptor,
    public DBus::ObjectAdaptor
{
private:
    std::string agentPath;
    std::string agentCapability;

public:
    AgentServer(DBus::Connection &connection,const char *path,const char* caps);    
    void Release();
    std::string RequestPinCode(const ::DBus::Path& device);
    void DisplayPinCode(const ::DBus::Path& device, const std::string& pincode);
    uint32_t RequestPasskey(const ::DBus::Path& device);
    void DisplayPasskey(const ::DBus::Path& device, const uint32_t& passkey, const uint16_t& entered);
    void RequestConfirmation(const ::DBus::Path& device, const uint32_t& passkey);
    void RequestAuthorization(const ::DBus::Path& device);
    void AuthorizeService(const ::DBus::Path& device, const std::string& uuid);
    void Cancel();
    std::string getAgentPath();
    std::string getAgentCapability();
};

#endif//__AGENT_SERVER___HPP__
