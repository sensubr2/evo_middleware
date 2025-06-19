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
* Project Name             : Evo Jvm Dbus Adaptor [JVM]
* Task/Module Name         : Evo Jvm DBus Initlization
* File Name                : evojvm_dbus_init.cpp
* Author                   : Nirmala P
* Description              : Create DBus thread for Evo Jvm Adaptor.
***********************************************************************/

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "systemconfig.h"
#include "systemutil_thread.h"

#include "evojvm_dbus_server.h"
#include "evojvm_dbus_init.h"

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

/* #define EPGE_DBG(params) printf("evojvm_dbus_init: %s %d ",__FUNCTION__,__LINE__); printf params; printf("\n"); fflush(stdout) */

static const char *DBUS_SERVER_PATH = "/cisco/evo"; /*JVM*/
static const char *DBUS_SERVER_NAME = "cisco.evo";

static DBus::BusDispatcher dispatcher;
static EvoJvmDbusServer* f_evoJvmServer = NULL;

static void* Evo_Jvm_DBusThread(void* param)
{
    EPGE_DBG(("Evo_Jvm_DBusThread Enter "));

    DBus::default_dispatcher = &dispatcher;
    DBus::Connection bus = DBus::Connection::SessionBus();
    bus.request_name(DBUS_SERVER_NAME);

    EvoJvmDbusServer evoJvmServer(bus, DBUS_SERVER_PATH);

    evoJvmServer.setDBusServerInstance(&evoJvmServer);
    f_evoJvmServer = &evoJvmServer;


    EPGE_DBG(("Evo_Jvm_DBusThread Entering in Loop for APP MGR DBus Msgs "));
    // Wait for DBUS messages
    dispatcher.enter();

    EPGE_DBG(("Evo_Jvm_DBusThread Exit "));

    return NULL;
}

STATUS Evo_Jvm_DbusInit(void)
{
    pthread_t pid;
    int       retValue;
    STATUS    status  = OK;


    EPGE_DBG(("Evo_Jvm_DbusInit Starting"));
    retValue = pthread_create(&pid, NULL, Evo_Jvm_DBusThread,reinterpret_cast<void*>(NULL));

    if (retValue != 0)
    {
        std::cerr << "Failed to create Evo_Jvm_DBusThread" << std::endl;
        status = ERROR;
        exit(1);
    }
    else
    {
        EPGE_DBG(("Evo_Jvm_DBusThread Thread created"));
    }

    return status ;
}

void Evo_Jvm_notifyUnhandledBackKey(const char * keycode)
{
    if(f_evoJvmServer != NULL )
    {
        EPGE_DBG(("keycode: %s", keycode));
        f_evoJvmServer->unhandledBackKey(keycode);
    }
    else
    {
        std::cerr << "Evo_Jvm_notifyUnhandledBackKey f_evoJvmServer is null" << std::endl;
    }
}

void Evo_Jvm_notifyStatus(const char*reason, const char * status)
{
    if( f_evoJvmServer != NULL )
    {
        EPGE_DBG((" status:%s reason:%s", status, reason));
        f_evoJvmServer->actionStatus(reason, status);
    }
    else
    {
        std::cerr << "Evo_Jvm_notifyStatus f_evoJvmServer is null" << std::endl;
    }
}

void Evo_Jvm_notifyLoadStatus(const char * status)
{
    if(f_evoJvmServer != NULL )
    {
        EPGE_DBG((" status: %s", status));
        f_evoJvmServer->actionStatus("LOAD",status);
    }
    else
    {
        std::cerr << "Evo_Jvm_notifyLoadStatus f_evoJvmServer is null" << std::endl;
    }
}
void Evo_Jvm_notifyShowStatus(const char * status)
{
    if(f_evoJvmServer != NULL )
    {
        EPGE_DBG(("status: %s", status));
        f_evoJvmServer->actionStatus("SHOW",status);
    }
    else
    {
        std::cerr << "Evo_Jvm_notifyShowStatus f_evoJvmServer is null" << std::endl;
    }
}
void Evo_Jvm_notifyHideStatus(const char * status)
{
    if(f_evoJvmServer != NULL )
    {
        EPGE_DBG((" status: %s", status));
        f_evoJvmServer->actionStatus("HIDE",status);
    }
    else
    {
        std::cerr << "Evo_Jvm_notifyHideStatus f_evoJvmServer is null" << std::endl;
    }
}
void Evo_Jvm_notifyDestroyStatus(const char * status)
{
    if(f_evoJvmServer != NULL )
    {
        EPGE_DBG(("status:%s", status));
        f_evoJvmServer->actionStatus("DESTROY",status);
    }
    else
    {
        std::cerr << "Evo_Jvm_notifyDestroyStatus f_evoJvmServer is null" << std::endl;
    }
}
#ifdef __cplusplus
}
#endif
