/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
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
* Project Name           : Evo Native Adaptor (NAT)
* Task/Module Name  : NAT DBus Interface definition
* File Name                : Native_dbu_server.h
* Author                     : Nirmala
* Description              : DBus Interface prototype for Evo Native 
*                            Adaptor
*
***********************************************************************/
#ifndef APPENG_CODE_DBUS_INTERFACE_NAT_DBUS_SERVER_H_
#define APPENG_CODE_DBUS_INTERFACE_NAT_DBUS_SERVER_H_

#include <iostream>
#include <string>
#include "dbus-c++/dbus.h"

#include "dbusserverstub.h" /*Auto genrated header file*/

class EvoJvmDbusServer : public cisco::evo::jvm_adaptor,
                                 DBus::IntrospectableAdaptor,
                                 DBus::ObjectAdaptor{
    public:
        EvoJvmDbusServer(DBus::Connection &connection, const std::string& serverpath);

    virtual bool load(const std::string& urlPath) ;
    
    virtual bool show() ;

    virtual void hide() ;

    virtual void destroy() ;

    virtual std::string getExitCode();

    void setDBusServerInstance(EvoJvmDbusServer* dbus_server);

    void unhandledBackKey(const std::string& msg);

    void actionStatus(const std::string& action,const std::string& status);

    private:
        EvoJvmDbusServer* _dbus_server;
};

#endif  /*APPENG_CODE_DBUS_INTERFACE_NAT_DBUS_SERVER_H_ */
