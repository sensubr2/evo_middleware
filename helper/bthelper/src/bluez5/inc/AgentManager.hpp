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
* File Name                : AgentManager.hpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus AgentManager1 APIs.
***********************************************************************/

#ifndef __AGENTMANAGER_HPP__
#define __AGENTMANAGER_HPP__

class AgentManager
    : public org::bluez::AgentManager1_proxy,
    public  DBus::IntrospectableProxy ,  public  DBus::ObjectProxy
{
public:
    AgentManager(DBus::Connection &connection, const char *path, const char *name);
    int Register(AgentServer *agent);
    int UnRegister(AgentServer *agent);
    int DefaultRegister(AgentServer *agent);
    void GetAgentPath(char *str);
};
#endif //__AGENTMANAGER_HPP__
