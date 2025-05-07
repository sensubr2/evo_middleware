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

#include "dbus-c++/dbus.h"
#include "privsvc_interface.h"
#include "dbus_privsvc_interface.h"

IPrivSvcHndl dbus_create_privsvc_interface(const char *path, const char *name)
{
    if (!DBus::default_dispatcher) {
        DBus::default_dispatcher = new DBus::BusDispatcher;
    }

    DBus::Connection bus = DBus::Connection::SessionBus();

    return new PrivSvcInterface(bus, path, name);
}

void dbus_send_privsvc_action(IPrivSvcHndl hndl, const char *cmd)
{
    hndl->exec_cmd(cmd);
}

bool dbus_is_privsvc_interface_valid(IPrivSvcHndl hndl)
{
    return true;
}

void dbus_delete_privsvc_interface(IPrivSvcHndl hndl)
{
    delete hndl;
}

