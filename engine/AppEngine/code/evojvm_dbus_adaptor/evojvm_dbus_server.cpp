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
* Project Name     : Evo JVM Adaptor (Jvm)
* Task/Module Name : JVM DBus server
* File Name        : evojvm_dbus_server.cpp
* Author           : Nirmala
* Description      : DBUS Interface Implementation for Evo Native Dbus
*                    Adaptor
*
***********************************************************************/
#include <iostream>
#include <string>
#include <cstring>
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "systemconfig.h"
#include "systemutil_thread.h"

#include "evojvm_dbus_server.h"
#ifdef __cplusplus
extern "C" {
#endif

/* For Logging */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_APPSTATE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* #define EPGE_DBG(params) printf("evojvm_dbus_server: %s %d ",__FUNCTION__,__LINE__); printf params; printf("\n"); fflush(stdout) */

EvoJvmDbusServer::EvoJvmDbusServer(DBus::Connection &connection,
    const std::string& serverpath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverpath)
{
    EPGE_DBG(("EvoJvmDbusServer Object Created.."));
}

extern void ENGAPIAppStateExecuteAppFDR(UBYTE *urlPath);
extern STATUS ENGAPIAppStateHideAppFDR(UBYTE *payload, UBYTE *status);


bool EvoJvmDbusServer::load(const std::string& urlPath)
{
    if (!urlPath.empty())
    {
        EPGE_DBG(("Load FDR.... "));
        ENGAPIAppStateExecuteAppFDR((UBYTE*)urlPath.c_str());
    }else
    {
        std::cerr << "Loading FDR FAILED from EvoNative Adaptor: Empty URL " << std::endl;
    }
    return true;
}

bool EvoJvmDbusServer::show() {
    EPGE_DBG(( "start  : "));
    //Do the Implementation.
    return true;
}

void EvoJvmDbusServer::hide() {
    EPGE_DBG(("stop  : "));
    ENGAPIAppStateHideAppFDR((UBYTE*)"{\"action\":\"CMAF_STOP\",\"status\":\"OK\"}",NULL);
}

void EvoJvmDbusServer::destroy() {
    EPGE_DBG(("destroy APP  : "));
}

std::string EvoJvmDbusServer::getExitCode() {
    EPGE_DBG(("getExitCode  : "));
    return (std::string)"NO_ERROR";
}
void EvoJvmDbusServer::unhandledBackKey(const std::string& msg)
{
    ((jvm_adaptor*)this)->unhandledBackKey(msg);
}
void EvoJvmDbusServer::actionStatus(const std::string& action,const std::string& status)
{
    ((jvm_adaptor*)this)->actionStatus(action,status);  
}
void EvoJvmDbusServer::setDBusServerInstance(EvoJvmDbusServer* dbus_server)
{
    _dbus_server = dbus_server;
}
#ifdef __cplusplus
}
#endif

