/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

extern "C" {
#include "unistd.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "vws_mem.h"
#include "systemutil_thread.h"
#include "vws_context.h"
#include "vwss_diag.h"
    
}

#include "vws_platform.h"
#include "cmaf_ref_plugin.h"
#include "vws_common.h"
#include "vwss_sp.h"
#include "vwss_api_types.h"
#include "dbus_interface.h"

#define VWSS_DEFAULT_PATHNAME ("vwss.cfg")
#define DBUS_REFAPI_THREAD_NAME "DBUS_REFAPI"

static DbusInterface* f_dbus_interface;
static DBus::BusDispatcher f_dispatcher;
static DBus::Connection *f_conn;
static SYSTEMUTIL_THR_Thread_t f_dbus_thread;

using namespace std;

static void *InitDBusThread(void *payload);

static string refapi_endpoint_not_found = string( "\
      \"id\":\"cmaf id\", \
      \"errors\":\"cmaf bridge agent not connected on bus to forward ref api message \" , \
      \"displayMessage\": \" internal error while transfering request\" , \
      \"data\":\"\" ");

SYSTEM_STATUS cmaf_ref_plugin_init()
{
    VWSS_LOG_FN_ENTRY();
    return create_dbus_thread();
}

SYSTEM_STATUS cmaf_ref_plugin_term()
{
    VWSS_LOG_FN_ENTRY();

    if(f_dbus_interface)
    {
        delete f_dbus_interface;
    }

    if(f_conn)
    {
        delete f_conn;
    }    
  
    return SYSTEMUTIL_STATUS_OK;
}

static void *InitDBusThread(void *payload)
{
      create_dbus_iface();
      start_polling();
      return NULL;
}

void start_polling()
{
    /* Wait forever - any message to be received */
    f_dispatcher.enter();
}

void create_dbus_iface()
{
    VWSS_LOG_FN_ENTRY();
    
    DBus::_init_threading();
    /* Starts the DBUS session */
    DBus::default_dispatcher = &f_dispatcher;
    f_conn = new DBus::Connection(DBus::Connection::SessionBus());
    f_dbus_interface = new DbusInterface(*f_conn, REF_API_OBJECT_PATH, REF_API_IFACE_NAME);
}

SYSTEM_STATUS create_dbus_thread(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    VWSS_LOG_FN_ENTRY();
    
    if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Init()))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_Init() Failed.."));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                              &f_dbus_thread,
                                              VWSS_DEFAULT_PATHNAME,
                                              DBUS_REFAPI_THREAD_NAME)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile() Failed.. "));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Create(
                                              &f_dbus_thread,
                                              DBUS_REFAPI_THREAD_NAME,
                                              InitDBusThread,
                                              NULL,
                                              NULL)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_Create() Failed.."));
    }
    else
    {
        status = SYSTEMUTIL_STATUS_OK;
    }
    return status;

}

SYSTEM_STATUS cmaf_ref_plugin_ExecuteRequest(VWSS_SP_REQUEST_PARAMS *req_params)
{
    VWSS_LOG_FN_ENTRY();

    if(VALIDATE_IN_PARAMS(req_params))
    {
        VWSS_LOG_WARN(("SP request_params is NULL !"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    //check whether cmafBridgeAgent is referenced on the bus
    if( ! f_conn->has_name(REF_API_IFACE_NAME))
    {
        VWSS_LOG_ERROR(("failed to find cmafbridgeagent to forward request. dummy response !"));
        
        req_params->response_callback((void*)req_params->user_data,
                VWS_HTTP_Status_BadRequest,
                refapi_endpoint_not_found.size(),
                VWSS_SP_CONTENT_TYPE_APPLICATION_JSON,
                true,
                NULL,
                refapi_endpoint_not_found.c_str(),
                refapi_endpoint_not_found.size(),
                false);
        
        VWS_free(req_params);
        
        return VWSS_API_STATUS_SERVICE_UNAVAILABLE;
    }

    f_dbus_interface->ref_api_call(req_params);
    
    VWSS_LOG_INFO(("response_callback from recipient !!"));
    return VWSS_API_STATUS_OK;
}
