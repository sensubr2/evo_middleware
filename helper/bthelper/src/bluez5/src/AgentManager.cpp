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
* File Name                : AgentManger.cpp
* Author                   : Suman
* Description              : Handling BlueZ D-Bus AgentManager1 APIs.
***********************************************************************/

#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <cstring>
#include "AgentManager1_v5_50_Proxy.hpp"
#include "Agent1_v5_50_Adaptor.hpp"
#include "AgentServer.hpp"
#include "AgentManager.hpp"
#include "xbtdebug.h"

AgentManager::AgentManager(DBus::Connection &connection, const char *path, const char *name)
  : DBus::ObjectProxy(connection, path, name)
{
}

int AgentManager::Register(AgentServer *agent)
{
    int retErr = 0;
    try {
         this->RegisterAgent(agent->getAgentPath().c_str(), agent->getAgentCapability().c_str());
         XBT_D_INFO(("AgentManager::Register: succuess path {%s} capability {%s}",agent->getAgentPath().c_str(),agent->getAgentCapability().c_str()));
    } catch(DBus::Error error) {
        XBT_D_ERROR(("AgentManager::Register:  failed{error{%s} msg{%s}}",error.name(),error.message()));
        retErr = -1;
    }
    return retErr;
}

int AgentManager::UnRegister(AgentServer *agent)
{
    int retErr = 0;
    try
    {
       this->UnregisterAgent(agent->getAgentPath().c_str());
    } catch(DBus::Error error) {
        XBT_D_ERROR(("AgentManager::UnRegister: failed{error{%s} msg{%s}}",error.name(),error.message()));
        retErr = -1;
    }
    return retErr;
}

int AgentManager::DefaultRegister(AgentServer *agent)
{
    int retErr = 0;
    try
    {
        this->RequestDefaultAgent(agent->getAgentPath().c_str());
    }catch(DBus::Error error) {
        XBT_D_ERROR(("AgentManager::DefaultRegister: failed{error{%s} msg{%s}}",error.name(),error.message()));
        retErr = -1;
    }
    return retErr;
}
