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

#ifndef __DBUS_PRIVSVC_INTERFACE__
#define __DBUS_PRIVSVC_INTERFACE__

typedef struct PrivSvcInterface * IPrivSvcHndl;

#ifdef __cplusplus
extern "C" {
#endif

IPrivSvcHndl dbus_create_privsvc_interface(const char *path, const char *name);
void dbus_send_privsvc_action(IPrivSvcHndl hndl, const char *cmd);
bool dbus_is_privsvc_interface_valid(IPrivSvcHndl hndl);
void dbus_delete_privsvc_interface(IPrivSvcHndl hndl);

#ifdef __cplusplus
}
#endif

#endif // __DBUS_PRIVSVC_INTERFACE__
