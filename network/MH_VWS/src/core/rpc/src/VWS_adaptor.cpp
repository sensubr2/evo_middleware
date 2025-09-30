/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : rpc
*  Task/Module Name    : dbus adaptor
*  File Name           : VWSC_adaptor.c
*
*  Description         : adaptor implementation
*
******************************************************************************/
#include <dbus-c++/dbus.h>
#include "VWS_adaptor.h"
#include "vwsc_api_rest.h"

DBus::BusDispatcher vws_dispatcher;

class vws_adaptor_impl : public com::ivp::mw::vws_adaptor,
public DBus::IntrospectableAdaptor,
public DBus::ObjectAdaptor
{
public:
    vws_adaptor_impl(DBus::Connection &connection):DBus::ObjectAdaptor(connection, "/http") {}

    virtual void closeConnection(const uint32_t& reqID, const bool& nwmDisconnect)
    {
        VWSC_HTTPSERVER_ResetConnection(reqID, nwmDisconnect);
    }
};

extern "C" {
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

#define VWS_DBUS_THREAD_NAME "VWS_DBUS"
#define VWS_DBUS_CONFIG_FILE "dbus.cfg"

#define VWS_DBUS_THREAD_DEFAULT_STACKSIZE (16384)
#define VWS_DBUS_THREAD_DEFAULT_PRIORITY (210)

#define ENABLE_DEBUG
SYSTEMUTIL_THR_Thread_t f_vws_dbus_thread;

static void *InitVWSDBusThread(void *payload)
{
    DBus::_init_threading();
    DBus::default_dispatcher = &vws_dispatcher;

    /* Starts the DBUS session */
    DBus::Connection bus = DBus::Connection::SessionBus();

    bus.request_name("com.ivp.mw");	/* Service Name to be used */

    vws_adaptor_impl adapterImpl(bus);

#ifdef ENABLE_DEBUG
    std::cout << __FUNCTION__ << "::" << __LINE__ << ": Starting the VWS DBUS Server instance..." << std::endl;
#endif
    /* Wait forever - any message to be received */
    vws_dispatcher.enter();
#ifdef ENABLE_DEBUG
    std::cout << __FUNCTION__ << "::" << __LINE__ << ": VWS DBUS Server instance started..." << std::endl;
#endif
    return NULL;

}

SYSTEM_STATUS VWS_Dbus_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Init()))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_Init() Failed.." << std::endl;
#endif
        return status;
    }

    if(SYSTEMUTIL_STATUS_OK != (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                            &f_vws_dbus_thread,
                                            VWS_DBUS_CONFIG_FILE,
                                            VWS_DBUS_THREAD_NAME)))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_InitThreadParamFromConfigFile() Failed..assigning default values." << std::endl;
#endif
        f_vws_dbus_thread.stacksize = VWS_DBUS_THREAD_DEFAULT_STACKSIZE;
        f_vws_dbus_thread.prio = VWS_DBUS_THREAD_DEFAULT_PRIORITY;
    }

    if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Create(
                                            &f_vws_dbus_thread,
                                            VWS_DBUS_THREAD_NAME,
                                            InitVWSDBusThread,
                                            NULL,
                                            NULL)))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_Create() Failed.." << std::endl;
#endif
    }
    else
    {
        status = SYSTEMUTIL_STATUS_OK;
    }
    return status;
}
}
