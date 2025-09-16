/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE3 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xporting.h"
#include "ms_xdebug.h"
#include "ms_types.h"

#include "ms_utils.hpp"     /* for XBOOL_TO_STRING */
#include "event_mgr.hpp"
#include "ms_port.h"      /* for getTid() */
#include "initerm.hpp"
#include "sp_srv_sim.h"
#include <stdio.h>
#include <netinet/in.h>
#include "mcm_common.h"

#include <sys/un.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <errno.h>

#include "ms_export.h"
#include "msm_network.h"

#define MSM_SIM

#ifdef MS_STREAM_EXPORT_FUSION /* working in Fusion flavour */
#include "ms_deviceman.h"
#include "msm_mfs.h"
#endif

#include "ms_export.h"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_HTTP_SERVER_FILE_ID, "HTTPSERVER");

char my_text[] = "Lorem ipsum dolor sit amet, consectetur adipisicing elit, "
        "sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. "
        "Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris "
        "nisi ut aliquip ex ea commodo consequat. Duis aute irure dolor in "
        "reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla "
        "pariatur. Excepteur sint occaecat cupidatat non proident, sunt in "
        "culpa qui officia deserunt mollit anim id est laborum.\n";

MCM_MEDIACONN_HANDLE sp_server_current_xconn;

int running = 0;

/*---------------------------------------------------------------------------*/
PUBFUNC void SP_SIM_CLIENT_GET_NFF(void);
/*---------------------------------------------------------------------------*/
PRVFUNC void *SP_SIM_CLIENT_GET_NFF_thread_func(void*);
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_import_listener(void* p_user_data, MS_IMPORT_LISTENER_DATA data);

/*---------------------------------------------------------------------------*/
PUBFUNC void SP_SIM_SERVER_GENERATE_MSM_CALL(void);
/*---------------------------------------------------------------------------*/
PUBFUNC void SP_SIM_SERVER_STOP_MSM_CALL(void);
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_network_listener(HTTPSERVER_API_Connection_t conn, void * cookie);
/*---------------------------------------------------------------------------*/
PRVFUNC void *SP_SIM_SERVER_GENERATE_MSM_CALL_thread_func(void*);
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_new_req_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_REQUEST   request);
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_write_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_STATUS    status);
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_wait_for_request_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_REQUEST   request,
        MS_EXPORT_STATUS    status);
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_read_write_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_STATUS    status);

/*---------------------------------------------------------------------------*/
PRVFUNC void ms_import_allocate_resources_callbcak(MS_EXPORT_STATUS status, 
						   MS_EXPORT_CONN h_media_connection);
/*---------------------------------------------------------------------------*/
PRVFUNC void ms_import_release_resources_callbcak(MS_EXPORT_STATUS status, 
						  MS_EXPORT_CONN h_media_connection);

/*---------------------------------------------------------------------------*/
PRVFUNC const char* MsExportStatusToString(MS_EXPORT_STATUS status);

/*---------------------------------------------------------------------------*/
PUBFUNC void SP_SIM_CLIENT_GET_NFF(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_CLIENT_GET_NFF");
    pthread_t worker_thread;
    XDEBUG_WARN1_0("in");
#ifdef MS_STREAM_IMPORT_FUSION
    MS_IMPORT_RegisterResponseListener(msm_import_listener);
#else
    MS_ASSERT_ZERO("MS_STREAM_IMPORT_FUSION is not defined!!");
#endif
    pthread_create(&worker_thread, NULL, SP_SIM_CLIENT_GET_NFF_thread_func, NULL);
    pthread_join(worker_thread, NULL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void msm_import_listener(void* p_user_data, MS_IMPORT_LISTENER_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO("msm_import_listener");
    XDEBUG_TRACE1_3("in. status=%s, length={%d, %d}",
            MsExportStatusToString(data.status),
            XI64Low(&data.length),
            XI64Low(&data.length));
    XDEBUG_TRACE1_1("data:%s", my_text);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *SP_SIM_CLIENT_GET_NFF_thread_func(void* args)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_CLIENT_GET_NFF_thread_func");
    XI64 offset = {{0, 0}}, length = {{100, 0}};
    XDEBUG_TRACE1_0("in");
    MS_EXPORT_WaitForRequests(
            sp_server_current_xconn,
            msm_export_new_req_callback);
    return NULL;
}

/*---------------------------------------------------------------------------*/
/* Note: the function is defined in sp_srv_sim.h */
PUBFUNC void SP_SIM_SERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_SERVER_Init");
    XDEBUG_TRACE1_0("in");
    MSM_NETWORK_Init();
    MSM_NETWORK_RegisterNewClientListener(msm_network_listener);
}
/*---------------------------------------------------------------------------*/
/* Note: the function is defined in sp_srv_sim.h */
PUBFUNC void SP_SIM_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_SERVER_Term");
    XDEBUG_TRACE1_0("in");
    MSM_NETWORK_UnRegisterNewClientListener();
    MSM_NETWORK_Term();
}


struct
{
    HTTPSERVER_API_Connection_t conn;
    void * cookie;
}msm_network_listener_cache;


/*---------------------------------------------------------------------------*/
PRVFUNC void msm_network_listener(HTTPSERVER_API_Connection_t conn, void * cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("msm_network_listener");
    pthread_t worker_thread;
    XDEBUG_TRACE1_0("in");
    msm_network_listener_cache.conn = conn;
    msm_network_listener_cache.cookie = cookie;
}
/*---------------------------------------------------------------------------*/
PUBFUNC void SP_SIM_SERVER_GENERATE_MSM_CALL(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_SERVER_GENERATE_MSM_CALL");
    pthread_t worker_thread;
    XDEBUG_WARN1_0("in");
    running = 1;
    pthread_create(&worker_thread, NULL, SP_SIM_SERVER_GENERATE_MSM_CALL_thread_func, NULL);
    pthread_join(worker_thread, NULL);
}

/*---------------------------------------------------------------------------*/
PUBFUNC void SP_SIM_SERVER_STOP_MSM_CALL(void)
{
    running = 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *SP_SIM_SERVER_GENERATE_MSM_CALL_thread_func(void* args)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_SERVER_GENERATE_MSM_CALL_thread_func");
    XDEBUG_TRACE1_0("in");

    MSM_NETWORK_NotifiyStatus(
            msm_network_listener_cache.conn,
            msm_network_listener_cache.cookie,
            MSM_NETWORK_STATUS_OK);

    MS_EXPORT_WaitForRequests(
            sp_server_current_xconn,
            msm_export_new_req_callback);




    return NULL;
}

MS_EXPORT_REQUEST_STATUS current_response_status;
MS_EXPORT_REQUEST   current_request;
    
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_notify_first_req_status_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_STATUS    status)
        {
            XDEBUG_DEFINE_FUNC_INFO("msm_export_notify_first_req_status_callback");
            MS_EXPORT_LENGTH num_bytes_aux = {{0, 0}};
            XDEBUG_TRACE1_0("In");
            if ((current_response_status.status == MS_EXPORT_STATUS_OK) || 
                    (current_response_status.status == MS_EXPORT_STATUS_OK_PARTIAL))
            {
                XDEBUG_TRACE1_0("calling MS_EXPORT_Write");
                MS_EXPORT_Write(h_media_connection, (my_text + XI64Low(&current_response_status.actual_offset)), current_response_status.actual_length, NULL, num_bytes_aux, msm_export_write_callback);
            }
        }
        
/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_notify_req_status_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_STATUS    status)
        {
            XDEBUG_DEFINE_FUNC_INFO("msm_export_notify_req_status_callback");
            MS_EXPORT_LENGTH num_bytes_aux = {{0, 0}};
            XDEBUG_TRACE1_0("In");
            if (current_response_status.status != MS_EXPORT_STATUS_ERROR)
            {
                XDEBUG_TRACE1_0("calling MS_EXPORT_Read_And_Write");
                MS_EXPORT_Read_And_Write(h_media_connection, current_request, msm_export_read_write_callback);
            }            
        }        



/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_new_req_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_REQUEST   request)
{
    XDEBUG_DEFINE_FUNC_INFO("msm_export_new_req_callback");
    XULONG nff_length = strlen(my_text)+1;

    MS_EXPORT_LENGTH num_bytes_aux = {{0, 0}};

    XDEBUG_TRACE1_4("in. request.offset={%d,%d}, request.length={%d,%d}",
                        XI64Hi(&request.offset), XI64Low(&request.offset),
                        XI64Hi(&request.length), XI64Low(&request.length));
    if (XI64Low(&request.offset) > nff_length)
    {
        current_response_status.status = MS_EXPORT_STATUS_ERROR;
        XI64SetLong(&current_response_status.actual_length, 0, 0);
    }
    else if (request.length_infinite)
    {
        current_response_status.status = MS_EXPORT_STATUS_OK;
        XI64SetLong(&current_response_status.actual_length, 0, (nff_length - XI64Low(&request.offset)));
    }
    else if ((XI64Low(&request.offset) + XI64Low(&request.length)) > nff_length)
    {
        current_response_status.status = MS_EXPORT_STATUS_OK_PARTIAL;
        XI64SetLong(&current_response_status.actual_length, 0, (nff_length - XI64Low(&request.offset)));
    }
    else
    {
        current_response_status.status = MS_EXPORT_STATUS_OK;
        current_response_status.actual_length = request.length;
    }

    current_response_status.actual_offset = request.offset;
    XI64SetLong(&current_response_status.file_length, 0, nff_length);
    XDEBUG_TRACE1_1("calling MS_EXPORT_NotifyRequestStatus, status=%s", MsExportStatusToString(current_response_status.status));
    MS_EXPORT_NotifyRequestStatus(h_media_connection, request, current_response_status, msm_export_notify_first_req_status_callback);

}

/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_write_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_STATUS    status)
{
    XDEBUG_DEFINE_FUNC_INFO("msm_export_write_callback");

    XDEBUG_WARN1_2("in, h_media_connection=%d, status=%s", h_media_connection, MsExportStatusToString(status));

    XDEBUG_WARN1_0("Calling MS_EXPORT_WaitForRequests");
    MS_EXPORT_WaitForRequests(
            sp_server_current_xconn,
            msm_export_wait_for_request_callback);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_wait_for_request_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_REQUEST   request,
        MS_EXPORT_STATUS    status)
{
    XDEBUG_DEFINE_FUNC_INFO("msm_export_wait_for_request_callback");
    MS_EXPORT_REQUEST_STATUS req_status;
    XULONG nff_length;
    XDEBUG_TRACE1_1("in, status=%s", MsExportStatusToString(status));


    if (status != MS_EXPORT_STATUS_OK)
        return;


    nff_length = strlen(my_text)+1;
    if (request.length_infinite)
    {
        current_response_status.status = MS_EXPORT_STATUS_ERROR;
        XI64SetLong(&current_response_status.actual_length, 0, 0);
    }
    else
    {
        current_response_status.status = MS_EXPORT_STATUS_OK;
        current_response_status.actual_length = request.length;
    }

    current_response_status.actual_offset = request.offset;
    XI64SetLong(&current_response_status.file_length, 0, nff_length);
    current_request = request;
    MS_EXPORT_NotifyRequestStatus(h_media_connection, request, current_response_status, msm_export_notify_req_status_callback);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void msm_export_read_write_callback(
        MS_EXPORT_CONN      h_media_connection,
        MS_EXPORT_STATUS    status)
{
    XDEBUG_DEFINE_FUNC_INFO("msm_export_read_write_callback");
    XDEBUG_WARN1_0("Calling MS_EXPORT_WaitForRequests");
    if (running)
    {
        MS_EXPORT_WaitForRequests(
                sp_server_current_xconn,
                msm_export_wait_for_request_callback);
    }
}


/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/* Client Code */


pthread_mutex_t ms_import_allocate_mutex;
pthread_mutex_t ms_import_release_mutex;


PUBFUNC void SP_SIM_CLIENT_AllocateResources(XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_CLIENT_AllocateResources");
    XDEBUG_TRACE1_1("xconn=%d", xconn);
    pthread_mutex_init (&ms_import_allocate_mutex, NULL);
    pthread_mutex_lock(&ms_import_allocate_mutex);
    MS_IMPORT_AllocateResources(xconn, ms_import_allocate_resources_callbcak);
    pthread_mutex_lock(&ms_import_allocate_mutex);
}

PUBFUNC void SP_SIM_CLIENT_ReleaseResources(XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("SP_SIM_CLIENT_ReleaseResources");
    XDEBUG_TRACE1_1("xconn=%d", xconn);
    pthread_mutex_init(&ms_import_allocate_mutex, NULL);
    pthread_mutex_lock(&ms_import_release_mutex);
    MS_IMPORT_DestroyResources(xconn, ms_import_release_resources_callbcak);
    pthread_mutex_lock(&ms_import_release_mutex);
}

PRVFUNC void ms_import_allocate_resources_callbcak(MS_EXPORT_STATUS status, 
						   MS_EXPORT_CONN h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("ms_import_allocate_resources_callbcak");
    XDEBUG_TRACE1_2("xconn=%d, status=%s", 
		    h_media_connection, 
		    MsExportStatusToString(status));
    pthread_mutex_unlock(&ms_import_allocate_mutex);
}

PRVFUNC void ms_import_release_resources_callbcak(MS_EXPORT_STATUS status, 
						  MS_EXPORT_CONN h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("ms_import_release_resources_callbcak");
    XDEBUG_TRACE1_2("xconn=%d, status=%s", 
		    h_media_connection, 
		    MsExportStatusToString(status));
    pthread_mutex_unlock(&ms_import_release_mutex);
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/

/* General purpuse functions*/


/*---------------------------------------------------------------------------*/
PRVFUNC const char* MsExportStatusToString(MS_EXPORT_STATUS status)
{
    switch(status)
    {
        case MS_EXPORT_STATUS_INVALID:
            return "MS_EXPORT_STATUS_INVALID";
        case MS_EXPORT_STATUS_OK:
            return "MS_EXPORT_STATUS_OK";
        case MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES:
            return "MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES";
        case MS_EXPORT_STATUS_ERROR:
            return "MS_EXPORT_STATUS_ERROR";
        case MS_EXPORT_STATUS_ERROR_IO:
            return "MS_EXPORT_STATUS_ERROR_IO";
        case MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER:
            return "MS_EXPROT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER";
        case MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT:
            return "MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT";
        case MS_EXPORT_STATUS_LAST:
            return "MS_EXPORT_STATUS_LAST";
    }
    return "unknown status";
}

