/*
    Copyright (c) Synamedia Limited 2019
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef __DEMO_ECHO_CLIENT_H
#define __DEMO_ECHO_CLIENT_H

#include <dbus-c++/dbus.h>
#include "dbusserverstub.h"

struct PrivSvcInterface : public com::cisco::privSvc_proxy,
    public DBus::IntrospectableProxy,
    public DBus::ObjectProxy
{
    PrivSvcInterface(DBus::Connection &connection, const char *path, const char *name)
    : DBus::ObjectProxy(connection, path, name) { }

    void exec_cmd(const std::string& cmd)
    {
        ((privSvc_proxy*)this)->exec_cmd(cmd);
    }
};

#endif