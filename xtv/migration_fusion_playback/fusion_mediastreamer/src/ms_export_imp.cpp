/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
 */

/* ms_export_imp.cpp
 * Author: Dafna Kidron
 * Date :  11-August-2011
 *
 * This source file implements the methods outlined in ms_export.h 
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <cstdlib>

#include "item.hpp"
#include "item_mgr.hpp"
#include "event_mgr.hpp"
#include "ms_common.hpp"
#include "ms_utils.hpp"
#include "memory_mgr.hpp"
#include "ms_export_imp.hpp"
#include "buff_dest.hpp"

extern "C" {
#include <string.h> /* memset, memcpy, strlen */
#include "ms_xdebug.h"
#include "config_mgr.h"
#include "frontend_server.h"
#include "ms_types.h"
#include "msm_deviceman.h"
#include "ms_export_internal.h"


#ifdef MS_STREAM_EXPORT_FUSION
#include "msm_network.h" /* Note: ms_export_imp implements the API defined in msm_network.h */
#endif

#ifdef MS_STREAM_EXPORT_FUSION
#include "httpserver_api.h"
#endif
} // extern "C"


using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_EXPORT_API_FILE_ID, "MS_EXPORT_API");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

MS_EXPORT* MS_EXPORT::m_p_instance = NULL;
NET_MANAGER* MS_EXPORT::m_p_net_mgr = NULL;

XULONG MS_EXPORT::ClientConnectionTimeout=0;
MS_IMPORT_LISTENER MS_EXPORT::g_import_listener = NULL;
MS_IMPORT_RESOURCES_CALLBACK_FUNC MS_EXPORT::g_import_resources_allocation_callback;
MS_IMPORT_RESOURCES_CALLBACK_FUNC MS_EXPORT::g_import_release_resources_callback;

#ifdef MS_STREAM_EXPORT_FUSION
PRVFUNC void NetMgrOpenExistingEntryCallback (
        MS_STATUS   status,
        void*       p_user_data);
#endif




/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/

extern "C" {

#ifdef MS_STREAM_EXPORT_FUSION
    extern void ConnectionRunning(
            _in_ ITEM             *p_item,
            _in_ ITEM_ACTION_LIST *p_action_list,
            _in_ ITEM_PARAMS      *p_out_params,
            _in_ MS_STATUS         result);

    PUBFUNC void MS_EXPORT_Init(void)
    {
        MS_EXPORT::Init();
        return;
    }

    PUBFUNC void MS_EXPORT_Term(void)
    {
        MS_EXPORT::Term();
        return;
    }

    PUBFUNC MS_STATUS MS_EXPORT_DeclareMemory(void)
    {
        return MS_EXPORT::DeclareMemory();
    }

    PUBFUNC void MS_EXPORT_RegisterHandlerFilter(
            ITEM 				                *p_item,
            MS_FILTER 			        *p_filter,
            MS_EXPORT_READ_FUNC 		        read_func,
            MS_EXPORT_READ_NULL_PACKETS_FUNC    read_null_packets_func,
            MS_EXPORT_RELEASE_BUFFER_FUNC 	    release_buffer_func)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        p_ms_export->RegisterHandlerFilter(p_item, p_filter, read_func, read_null_packets_func, release_buffer_func);
        return;
    }

    PUBFUNC void MS_EXPORT_UnregisterHandlerFilter(ITEM *p_item)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        p_ms_export->UnregisterHandlerFilter(p_item);
        return;
    }

    PUBFUNC MS_STATUS MS_EXPORT_AddConnEntry(
            MCM_MEDIACONN_HANDLE h_media_connection,
            char               *destination_ip,
            char               *source_ip)
    {
        MSCPP::MS_EXPORT* p_ms_export = MSCPP::MS_EXPORT::GetInstance();
        return p_ms_export->AddConnEntry(h_media_connection, destination_ip, source_ip);
    }

    PUBFUNC MS_STATUS MS_EXPORT_ReleaseEntryResources(
	MS_EXPORT_CONN  h_media_connection)
    {
        MSCPP::MS_EXPORT* p_ms_export = MSCPP::MS_EXPORT::GetInstance();
        return p_ms_export->ReleaseEntryResources(h_media_connection);
    }


    PUBFUNC MS_STATUS MS_EXPORT_RemoveConnEntry(
            MCM_MEDIACONN_HANDLE h_media_connection)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        return p_ms_export->RemoveConnEntry(h_media_connection);
    }

    PUBFUNC MS_EXPORT_STATUS MS_EXPORT_WaitForRequests(
            MS_EXPORT_CONN 			h_media_connection,
            MS_EXPORT_NEW_REQUEST_CB            new_request_cb)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        return p_ms_export->WaitForRequests(h_media_connection, new_request_cb);
    }

    PUBFUNC void MS_EXPORT_NotifyRequestStatus(
            MS_EXPORT_CONN 	 h_media_connection,
            MS_EXPORT_CLIENT_REQUEST request,
            MS_EXPORT_REQUEST_STATUS req_status,
	    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb
	)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        p_ms_export->NotifyRequestStatus(h_media_connection, request, req_status, write_complete_cb);
        return;
    }

    PUBFUNC MS_EXPORT_STATUS MS_EXPORT_Write(
            MS_EXPORT_CONN 	        h_media_connection,
            char                       *p_buf,
            MS_EXPORT_LENGTH            num_bytes,
            char                       *p_buf_aux,
            MS_EXPORT_LENGTH            num_bytes_aux,
            MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        return p_ms_export->Write(h_media_connection, p_buf,
                num_bytes, p_buf_aux, num_bytes_aux,
                write_complete_cb);
    }

    PUBFUNC MS_EXPORT_STATUS MS_EXPORT_WriteNullBytes(
            MS_EXPORT_CONN 	        h_media_connection,
            MS_EXPORT_LENGTH            null_length,
            MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        return p_ms_export->WriteNullBytes(h_media_connection,
                null_length, write_complete_cb);
    }

    PUBFUNC MS_EXPORT_STATUS MS_EXPORT_Read_And_Write(
            MS_EXPORT_CONN 	              h_media_connection,
            MS_EXPORT_REQUEST                 request,
            MS_EXPORT_READ_WRITE_COMPLETE_CB  read_write_complete_cb)
    {
        MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
        return p_ms_export->Read_And_Write(h_media_connection,
                request, read_write_complete_cb);
    }
#endif

#ifdef MS_STREAM_IMPORT_FUSION
    PUBFUNC MS_STATUS MS_IMPORT_Init(void)
    {
        XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_Init");
        XDEBUG_TRACE1_0("in");
        return MS_STATUS_OK;
    }

    PUBFUNC MS_STATUS MS_IMPORT_Term(void)
    {
        XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_Term");
        XDEBUG_TRACE1_0("in");
        return MS_STATUS_OK;
    }


    PUBFUNC MS_STATUS MS_IMPORT_DeclareMemory(void)
    {
        XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_DeclareMemory");
        XDEBUG_TRACE1_0("in");
        return MS_STATUS_OK;
    }

    PUBFUNC MS_STATUS MS_IMPORT_AddConnEntry(
            MCM_MEDIACONN_HANDLE h_media_connection,
            XULONG               cm_connection_id,
            const char*          url)
    {
        XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_AddConnEntry");
        /* Should be already on the event-mgr context */
        /* Call net_mgr to create a new entry for this connection.
	   This will also trigger a creation of NET_LAYER object and a connection to the specified url */
        MSCPP::NET_MANAGER* p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
        MS_STATUS ms_status = p_net_mgr->AddClientEntry(url, cm_connection_id, h_media_connection);
        if (ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("failed to add new entry for connection");
        }
        return ms_status;
    }
    
    PUBFUNC MS_STATUS MS_IMPORT_RemoveConnEntry(
	MCM_MEDIACONN_HANDLE h_media_connection)
    {
        MS_STATUS status = MS_EXPORT::MS_IMPORT_RemoveConnEntry(h_media_connection);
        return status;
    }

    PUBFUNC MS_EXPORT_STATUS MS_IMPORT_RegisterResponseListener(
            MS_IMPORT_LISTENER listener)
    {
        MS_EXPORT_STATUS status = MS_EXPORT::MS_IMPORT_RegisterResponseListener(listener);
        return status;
    }

    PUBFUNC MS_EXPORT_STATUS MS_IMPORT_UnRegisterResponseListener(
            MS_IMPORT_LISTENER listener)
    {
        MS_EXPORT_STATUS status = MS_EXPORT::MS_IMPORT_UnRegisterResponseListener(listener);
        return status;
    }

    PUBFUNC MS_EXPORT_STATUS MS_IMPORT_AllocateResources(
	MS_EXPORT_CONN                    h_media_connection,
	MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func)
    {
 	MS_EXPORT_STATUS status = MS_EXPORT::MS_IMPORT_AllocateResources(
            h_media_connection,
	    callback_func);
            return status;
    }
    
    PUBFUNC MS_EXPORT_STATUS MS_IMPORT_DestroyResources(
	MS_EXPORT_CONN                    h_media_connection,
	MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func)
    {
 	MS_EXPORT_STATUS status = MS_EXPORT::MS_IMPORT_DestroyResources(
            h_media_connection,
	    callback_func);
            return status;
    }
    

    PUBFUNC MS_EXPORT_STATUS MS_IMPORT_Read(
            MS_EXPORT_CONN 	    h_media_connection,
            char                    *p_buf,
            MS_EXPORT_OFFSET        offset,
            MS_EXPORT_LENGTH        num_bytes,
            void*                   p_user_data)
    { 
	MS_EXPORT_STATUS status = MS_EXPORT::MS_IMPORT_Read(
            h_media_connection, 
            p_buf,
            offset,
            num_bytes,
            p_user_data);
            return status;
    }

#endif    

} // extern "C"

#ifdef MS_STREAM_EXPORT_FUSION
SYSTEM_STATUS MS_EXPORT_MsmNetworkInit(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_MsmNetworkInit");
    XDEBUG_TRACE1_0("in");
    return MSM_NETWORK_STATUS_OK;
}

SYSTEM_STATUS MS_EXPORT_MsmNetworkTerm(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_MsmNetworkTerm");
    XDEBUG_TRACE1_0("in");
    return MSM_NETWORK_STATUS_OK;
}

SYSTEM_STATUS MS_EXPORT_NotifyStatus(
        HTTPSERVER_API_Connection_t conn,
        void * cookie,
        SYSTEM_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_NotifyStatus");
    XDEBUG_TRACE1_0("in");
    XDEBUG_TRACE1_1("cokie=0x%x", cookie);
    MS_EXPORT::NotifyStatus(conn, cookie, status);
    return MSM_NETWORK_STATUS_OK;
}


MS_STATUS MS_EXPORT::Init (void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::Init");

    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    SYSTEM_STATUS status;
    MS_STATUS ms_status = MS_STATUS_OK;
    char                    str_path[64];
    uint16_t                port_number;
    
    XDEBUG_TRACE1_0("In");
    m_p_net_mgr = NULL;

    /* Get the Http server port number from the system common config file (WP1994).
       The port is not necessarily 80 */
    ms_status = GetServerPortNumber(&port_number); 
    XERR_GO(ms_status == MS_STATUS_OK); 

    /* Load ClientConnectionTimeout */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("KeepAliveTimeout",&ClientConnectionTimeout);
    XERR_GO(ms_status == MS_STATUS_OK);
    
    /* According to WP1764, the streaming path shall be retrieved from SYSTEMCOMMON's config file */
    /* Open config file */
    ms_status = GetStreamingPath(str_path, 64);
    XERR_GO(ms_status == MS_STATUS_OK);
    
    MS_MIL_DBG_2("HTTP server port = %d, Streaming prefix = '%s'",port_number, str_path);
    
    /* registering the HTTP deamon with its temp API */
    status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(status != HTTPSERVER_API_STATUS_OK )
    {
	MS_ASSERT_ZERO("Failed to create param bag");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    
    status = HTTPSERVER_API_PBAG_SetParam_Uri( pbag,str_path);
    if(status != HTTPSERVER_API_STATUS_OK )
    {
	MS_ASSERT_ZERO("Failed to set param URI");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    status =     HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, NULL);
    if(status != HTTPSERVER_API_STATUS_OK )
    {
        MS_ASSERT_ZERO("Failed to set param URI data ");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
						MS_EXPORT::HttpRequestCallback);
    if(status != HTTPSERVER_API_STATUS_OK )
    {
        XDEBUG_WARN1_1("Setting callback URL failed, reason %d" , status) ;
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char*)"0.0.0.0");
    if(status != HTTPSERVER_API_STATUS_OK )
    {
        XDEBUG_WARN1_1("Couldn't set listening ip address (interface): reason %d" , status) ;
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, port_number);
    if(status != HTTPSERVER_API_STATUS_OK )
    {
        XDEBUG_WARN1_1("Couldn't set port: reason %d" , status) ;
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(status != HTTPSERVER_API_STATUS_OK )
    {
        XDEBUG_WARN1_1("Registrations against HTTP server failed , reason %d" , status) ;
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_EXIT_POINT:  
    return ms_status;
}

MS_STATUS MS_EXPORT::Term (void)
{
    return MS_STATUS_OK;
}

MS_STATUS MS_EXPORT::DeclareMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::DeclareMemory");
    MS_STATUS status;
    XDEBUG_TRACE2_0("in");
    status = MEMORY_MGR::DeclareNeededMemory(sizeof(MS_EXPORT), 1);
    return status;
}

MS_EXPORT *MS_EXPORT::GetInstance(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::GetInstance");
    if (m_p_instance == XNULL)
    {
        XDEBUG_TRACE1_0("creating an instance");
        m_p_instance = (MS_EXPORT*) MEMORY_MGR::malloc(sizeof(MS_EXPORT));
        new(m_p_instance) MS_EXPORT(); // calls constructor without allocating memory for object
        m_p_net_mgr = NET_MANAGER::GetInstance();
    }
    return m_p_instance;
}

MS_STATUS MS_EXPORT::AddConnEntry(
        MCM_MEDIACONN_HANDLE h_media_connection,
        const char          *destination_ip,
        const char          *source_url)
{
    XDEBUG_DEFINE_FUNC_INFO("AddConnEntry");
    NET_MANAGER::NET_MANAGER_ENTRY_HANDLE net_manager_entry_handle;
    MS_STATUS ms_status;

    /* Should be already on the event-mgr context */
    /* Call net_mgr to get a handle */
    ms_status = m_p_net_mgr->GetEntryHandleByIpUri(
            &net_manager_entry_handle,
            destination_ip,
            source_url);

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_2("Failed to find the net_manager handle for <%s, %s>", destination_ip, source_url);
    }
    else
    {
        /* also add entry locally */
        for (int i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
        {
            if (ConnectionsData[i].is_valid == XFALSE )
            {
                XDEBUG_TRACE1_0("Adding entry");
                /* store information */
                ConnectionsData[i].is_valid = XTRUE;
                ConnectionsData[i].h_media_connection = h_media_connection;
                ConnectionsData[i].p_filter = (MS_FILTER*)XNULL;
                ConnectionsData[i].can_wait_for_new_request = XFALSE;

		XDEBUG_TRACE1_1("afisher: xcon=0x%x", h_media_connection);
                m_p_net_mgr->AddEntryXconn(
                        net_manager_entry_handle,
                        h_media_connection);
                break;
            }
        }
    }
    return ms_status;
}


MS_STATUS MSCPP::MS_EXPORT::ReleaseEntryResources(
        MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT::ReleaseEntryResources");
    MS_STATUS ms_status;
    int i;


    /* Should be already on the event-mgr context */
    /* first - call net_mgr to close the connection */
    ms_status = MS_STATUS_ERROR;
    i = GetConnectionData(h_media_connection);
    XERR_GO(i != -1);
    ms_status = m_p_net_mgr->CloseNetConnection(h_media_connection, 
            (void*)h_media_connection, NetMgrCloseCallback);

    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to close the network connection");
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_STATUS MS_EXPORT::RemoveConnEntry(
        MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT::RemoveConnEntry");
    MS_STATUS ms_status;
    int i;
    XDEBUG_TRACE1_0("In");

    /* Should be already on the event-mgr context */
    ms_status = MS_STATUS_ERROR;
    i = GetConnectionData(h_media_connection);
    XERR_GO(i != -1);

    /* Call net_mgr to remove the entry for this connection */

    ms_status = m_p_net_mgr->RemoveEntry(h_media_connection);
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to remove entry for connection");
    }

    /* also remove entry locally */
    ConnectionsData[i].is_valid = XFALSE;
    ConnectionsData[i].p_filter = (MS_FILTER*)XNULL;
    XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_EXPORT_STATUS MS_EXPORT::WaitForRequests(
        MS_EXPORT_CONN 			h_media_connection,
        MS_EXPORT_NEW_REQUEST_CB            new_request_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("WaitForRequests");
    MS_EXPORT_MESSAGE msg;

    XDEBUG_TRACE1_1(
            "-MS_EXPORT_API- h_media_connection=%d",
            h_media_connection);

    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_WAIT_REQ;
    msg.h_media_connection = h_media_connection;

    msg.u.wait_req.new_req_cb = new_request_cb;

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));

    return MS_EXPORT_STATUS_OK;
}

void MS_EXPORT::NotifyRequestStatus(
        MS_EXPORT_CONN 	 h_media_connection,
        MS_EXPORT_CLIENT_REQUEST request,
        MS_EXPORT_REQUEST_STATUS req_status,
	MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyRequestStatus");
    MS_EXPORT_MESSAGE msg;

    XDEBUG_TRACE1_2(
            "-MS_EXPORT_API- h_media_connection=%d, request's status=%s",
            h_media_connection, MsExportStatusToString(req_status.status));

    if (XTRUE == request.is_url_valid)
    {
	XDEBUG_TRACE1_1("url=%s", request.url); 
    }

    XDEBUG_TRACE1_4(
            "org.offset={%d, %d}, org.len={%d, %d}",
            MSUTILS::XI64Hi(&request.offset), MSUTILS::XI64Low(&request.offset),
            MSUTILS::XI64Hi(&request.length), MSUTILS::XI64Low(&request.length));
    XDEBUG_TRACE1_4(
            "act.offset={%d, %d}, act.length={%d, %d}",
            MSUTILS::XI64Hi(&req_status.actual_offset), MSUTILS::XI64Low(&req_status.actual_offset),
            MSUTILS::XI64Hi(&req_status.actual_length), MSUTILS::XI64Low(&req_status.actual_length));

    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT;
    msg.h_media_connection = h_media_connection;

    msg.u.req_status.offset = request.offset;
    msg.u.req_status.length = request.length;

    msg.u.req_status.req_status = req_status;
    msg.u.req_status.write_done_cb = write_complete_cb;
    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));
}

MS_EXPORT_STATUS MS_EXPORT::Write(
        MS_EXPORT_CONN 	        h_media_connection,
        char                       *p_buf,
        MS_EXPORT_LENGTH            num_bytes,
        char                       *p_buf_aux,
        MS_EXPORT_LENGTH            num_bytes_aux,
        MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("Write");
    MS_EXPORT_MESSAGE msg;
    XDEBUG_TRACE1_3(
            "-MS_EXPORT_API- h_media_connection=%d, num_bytes=%d, num_bytes_aux=%d",
            h_media_connection, MSUTILS::XI64Low(&num_bytes), MSUTILS::XI64Low(&num_bytes_aux));

    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_WRITE;
    msg.h_media_connection = h_media_connection;

    msg.u.write_info.p_buf = p_buf;
    XI64Set(&(msg.u.write_info.num_bytes), &num_bytes);
    msg.u.write_info.p_buf_aux = p_buf_aux;
    XI64Set(&(msg.u.write_info.num_bytes_aux), &num_bytes_aux);
    msg.u.write_info.write_done_cb = write_complete_cb;

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));

    return MS_EXPORT_STATUS_OK;
}

MS_EXPORT_STATUS MS_EXPORT::WriteNullBytes(
        MS_EXPORT_CONN 	        h_media_connection,
        MS_EXPORT_LENGTH            null_length,
        MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("WriteNullBytes");
    MS_EXPORT_MESSAGE msg;
    XDEBUG_TRACE1_3(
            "-MS_EXPORT_API- h_media_connection=%d, null_length={%d, %d}",
            h_media_connection, MSUTILS::XI64Hi(&null_length), MSUTILS::XI64Low(&null_length));

    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_WRITE_NULL;
    msg.h_media_connection = h_media_connection;

    XI64Set(&(msg.u.write_null.null_length), &null_length);
    msg.u.write_null.write_null_done_cb = write_complete_cb;

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));

    return MS_EXPORT_STATUS_OK;
}

MS_EXPORT_STATUS MS_EXPORT::Read_And_Write(
        MS_EXPORT_CONN 	              h_media_connection,
        MS_EXPORT_REQUEST                 request,
        MS_EXPORT_READ_WRITE_COMPLETE_CB  read_write_complete_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("Read_And_Write");
    MS_EXPORT_MESSAGE msg;
    XDEBUG_TRACE1_3(
            "-MS_EXPORT_API- h_media_connection=%d, requested offset=%d, requested length=%d",
            h_media_connection, MSUTILS::XI64Low(&request.offset), MSUTILS::XI64Low(&request.length));

    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_READ_WRITE;
    msg.h_media_connection = h_media_connection;

    msg.u.read_write.offset = request.offset;
    msg.u.read_write.length = request.length;
    msg.u.read_write.read_write_done_cb = read_write_complete_cb;

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));

    return MS_EXPORT_STATUS_OK;
}

/*===========================================================================*/
void MS_EXPORT::RegisterHandlerFilter(
    ITEM	                     *p_item,
    MS_FILTER 			     *p_filter,
    MS_EXPORT_READ_FUNC 	     read_func,
    MS_EXPORT_READ_NULL_PACKETS_FUNC read_null_packets_func,
    MS_EXPORT_RELEASE_BUFFER_FUNC    release_buffer_func)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterHandlerFilter");
    int i;
    XDEBUG_TRACE1_1("in, p_item=%p", p_item);
    for (i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
    {
        if ((ConnectionsData[i].is_valid == XTRUE) &&
                (ConnectionsData[i].h_media_connection == p_item->GetXconnection()) )
        {
            XDEBUG_TRACE1_0("registering a filter at ms_export!");
            /* store information */
            ConnectionsData[i].p_filter = (MS_FILTER*)p_filter;
            ConnectionsData[i].read_func = read_func;
            ConnectionsData[i].read_null_packets_func = read_null_packets_func;
            ConnectionsData[i].release_buffer_func = release_buffer_func;
            ConnectionsData[i].client_connection_timer.Construct(ClientConnectionTimerTickCallback, (void*)(&(ConnectionsData[i].h_media_connection) ) );
            /* Start the timer here in case we are re-running the connection and we never get a http get request */
            ConnectionsData[i].client_connection_timer.Set(ClientConnectionTimeout);
            break;
        }
    }

    /* make sure we found an empty entry */
    MS_ASSERT(i < MS_EXPORT_MAX_CONNECTION); 
    return;
}

/*===========================================================================*/
void MS_EXPORT::UnregisterHandlerFilter(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("UnregisterHandlerFilter");
    int i;
    XDEBUG_TRACE1_1("in, p_item=%p", p_item);
    for (i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
    {
        if ((ConnectionsData[i].is_valid == XTRUE) &&
                (ConnectionsData[i].h_media_connection == p_item->GetXconnection()) )
        {
            /* clear information */
            ConnectionsData[i].p_filter = (MS_FILTER*)XNULL;
	    /* Since this function runs on EVENT_MGR thread, there's no
	       risk in destructing the timer right after calling Cancel,
	       as the Canceled notification will be called on the Cancel 
	       stack */
	    if (ConnectionsData[i].client_connection_timer.IsSet() == XTRUE)
	    {
		ConnectionsData[i].client_connection_timer.Cancel();
	    }
            ConnectionsData[i].client_connection_timer.~TIMER();
            break;
        }
    }

    /* make sure we found the entry to unregister */
    MS_ASSERT(i < MS_EXPORT_MAX_CONNECTION); 
    return;
}

/*===========================================================================*/
void MS_EXPORT::ClientConnectionTimerTickCallback(TIMER_EVENT event, void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClientConnectionTimerTickCallback");

    const XI64 zero_64 = {{0, 0}};
    XCONNECTION* p_media_connection = (XCONNECTION*)p_timer_owner;
    if (event == E_TIMER_EVENT_TICKED)
    {
	XDEBUG_TRACE1_1("Time out expired,in running state but no http get requests received!!!! media_connection:%x",*p_media_connection);
	NetMgrNewReqCallback(MS_STATUS_NETWORK_TIMED_OUT,
			     zero_64,
			     zero_64,
			     XFALSE,
			     XFALSE,
			     NULL, /* no URL pointer */
			     XFALSE,
			     (void*)(*p_media_connection));

    }
    else
    {
	XDEBUG_TRACE1_2(" TIMER callback, not an intersting event:%d,media_connection:%x!!!!",event,*p_media_connection);
    }
    return;
}


/* ************************* Private functions ******************************* */

MS_EXPORT::MS_EXPORT()
{
    //    Init();
}

MS_EXPORT::~MS_EXPORT()
{
}

/** 
 * @brief get the index in the ConnectionsData for the given h_media_connection
 * 
 * @param h_media_connection 
 * 
 * @return the index array, incase of error return -1
 * 
 * @temporal synchronous, immediate 
 */
int MSCPP::MS_EXPORT::GetConnectionData (XCONNECTION h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("GetConnectionData");
    int i;

    for (i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
    {
        if ((ConnectionsData[i].is_valid == XTRUE) &&
                (ConnectionsData[i].h_media_connection == (MS_EXPORT_CONN) h_media_connection) )
        {
            return i;
        }
    }

    XDEBUG_WARN1_1("didn't find h_media_connection %d in ms_export data array, was it register?", h_media_connection);
    return -1;
}

MS_STATUS MSCPP::MS_EXPORT::GetServerPortNumber(uint16_t *port)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::GetServerPortNumber");
    MS_STATUS ms_status = MS_STATUS_OK;
    XULONG value;
#ifndef ENABLE_SMOOTH_STREAMING      
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("NffPortNumber",&value);
    XERR_GO(ms_status == MS_STATUS_OK);
#else
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MsSsPortNumber",&value);
    XERR_GO(ms_status == MS_STATUS_OK);
#endif    
    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;
    
XDEBUG_EXIT_POINT:
    return ms_status;      
}

MS_STATUS MSCPP::MS_EXPORT::GetStreamingPath(char *buffer, size_t max_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::GetStreamingPath");
    MS_STATUS ms_status = MS_STATUS_OK;
    /* The srteaming path format is '/PATH\0' while PATH is the string from the config file. 
        This means that we should add '/' to the begining of the path and 'c\0' to the end of the path. (CQ589345)*/
    size_t length = max_length - 4;
    XULONG nff_path_length = 0 ; 
    buffer[0] = '/'; 
    
    /* Get the streaming path*/
#ifndef ENABLE_SMOOTH_STREAMING      
    ms_status = CONFIG_MGR_GetValueStr("NffPath",(XULONG) length, buffer+1, &nff_path_length); 
    XERR_GO(ms_status == MS_STATUS_OK);
#else
    ms_status = CONFIG_MGR_GetValueStr("MsSsPath",(XULONG) length, buffer+1, &nff_path_length); 
    XERR_GO(ms_status == MS_STATUS_OK);
#endif
    
    buffer[nff_path_length+1] = '/';
    buffer[nff_path_length+2] = '*';
    buffer[nff_path_length+3] = '\0';
    
    XDEBUG_TRACE1_3("%s=[%s] (len=%d(+4))",
		    "NffPath",
		    buffer,
		    length);

XDEBUG_EXIT_POINT:
    return ms_status;      
}


void MS_EXPORT::HttpRequestCallback(
        HTTPSERVER_API_Connection_t connection,
        HTTPSERVER_API_CB_STATUS_t cb_status,
        HTTPSERVER_API_UserData_t user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::HttpRequestCallback");

    MS_EXPORT_MESSAGE    msg;
    SYSTEM_STATUS  status;
    int socket_fd;
    char  	*header_string=NULL;	/* received pointer to header data */
    size_t 	 header_string_length = 0; 


    if (cb_status == HTTPSERVER_API_CB_STATUS_RESPONSE_SENT)
    {
        XDEBUG_TRACE1_1("cb_status == HTTPSERVER_API_CB_STATUS_RESPONSE_SENT, connection=%p", connection);
        HTTPSERVER_API_Close_Socket(connection);
        return;
    }

    status = HTTPSERVER_API_Get_Socket(connection, &socket_fd); 
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));

    XDEBUG_TRACE1_1("http request arrived with socket fd=%d",socket_fd);    

    /* extract the range-request. @tbd what is the correct string to request from mg? */
    status = HTTPSERVER_API_GetHeaderValue(connection,
					   (char*)"Range",
					   &header_string,
					   &header_string_length);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        status = HTTPSERVER_API_GetHeaderValue(connection,
					       (char*)"Content-Range",
					       &header_string,
					       &header_string_length);
    }

    if (!SYSTEM_STATUS_IS_OK(status) ||
        (header_string_length > MS_EXPORT_MAX_HTTP_RANGE_STR))
    {
        header_string = (char*)"bytes=0-";
        header_string_length = strlen(header_string);
        XDEBUG_WARN1_0("Failed to find Range header. Adding the default Range header: 'bytes=0-'");
    }    

    XDEBUG_TRACE1_1("range string is %s", header_string);

    memset((void*)&msg, 0, sizeof(msg));
    msg.type = E_MS_EXPORT_MSG_TYPE_HTTP_NEW_CONN;
    /* xcon will be found (according to cm-id) on the event-mgr thread */
    msg.h_media_connection = MS_EXPORT_CONN(XNULL);

    msg.u.new_conn.socket_fd = socket_fd;
    msg.u.new_conn.conn = connection;
    msg.u.new_conn.range_req_str[MS_EXPORT_MAX_HTTP_RANGE_STR] = 0x0; /* Make sure that the length string will be terminated */
    strncpy(msg.u.new_conn.range_req_str, header_string, MS_EXPORT_MAX_HTTP_RANGE_STR);

    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));    
}


void MS_EXPORT::HandleNewConn(
        MS_EXPORT_MESSAGE_HTTP_NEW_CONN  new_conn_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleNewConn");

    MSCPP::NET_MANAGER::NET_MANAGER_ENTRY_HANDLE net_manager_entry_handle;
    MS_STATUS ms_status = MS_STATUS_OK;
    char client_ip_addr[INET6_ADDRSTRLEN+1];
    char *client_uri;
    size_t client_uri_length;
    /* check if entry with the specified cm_id exists (should have been added when opening MS connection) */
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    
    /* Add a new entry to the net_manager */
    /* Note: according to HTTPSERVER the returned string is NULL terminated */

    HTTPSERVER_API_GetPath(
            new_conn_msg.conn,
            &client_uri,
            &client_uri_length);

    HTTPSERVER_API_GetDestIpAddr(
            new_conn_msg.conn,
            client_ip_addr,
            INET_ADDRSTRLEN + 1);

    XDEBUG_TRACE1_2("Adding server entry in net_manager, <%s, %s>", client_ip_addr, client_uri);


    /* WP1759 - error handling. If the peer was closed during playback, the 
       client might generate a new HTTP request. The new requests will enter 
       through the HTTPSERVER.
       Therefor, we first check if we have an entry with the same ip and uri.
       If there is, we will try to open the net connection. Otherwise, we will
       try to add a new entry.
    */
    ms_status = p_ms_export->m_p_net_mgr->GetEntryHandleByIpUri(
            &net_manager_entry_handle,
            client_ip_addr,
            client_uri);

    if (ms_status != MS_STATUS_OK)
    {
	/* Failed to find an existing entry, meaning that a new entry should be created */  
    ms_status = p_ms_export->m_p_net_mgr->AddServerEntryEx(
            &net_manager_entry_handle,
            client_ip_addr,
            client_uri);
	
    /* If adding an entry failed then bail out */
	if(ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_1("Failed to open net connection. status=%s", 
			   MS_COMMON::StatusToString(ms_status));
	}
	else
	{
	    /* Open a new connection in Net_Mgr and notify VRM at the end*/
    ms_status = p_ms_export->m_p_net_mgr->OpenNetConnectionEx(
            net_manager_entry_handle,
            new_conn_msg.socket_fd,
            new_conn_msg.conn,
            E_NETWORK_LAYER_TYPE_HTTP,
            new_conn_msg.range_req_str,
            (void*)net_manager_entry_handle,
            NetMgrOpenCallback);
    /* If open the net entry failed then bail out */
	    if(ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_1("Failed to open net connection. status=%s", 
			       MS_COMMON::StatusToString(ms_status));
	    }
	}
    }
    else
    {
	/* Open a new connection in Net_Mgr, without notifying VRM at the end */
	ms_status = p_ms_export->m_p_net_mgr->OpenNetConnectionEx(
            net_manager_entry_handle,
            new_conn_msg.socket_fd,
            new_conn_msg.conn,
            E_NETWORK_LAYER_TYPE_HTTP,
            new_conn_msg.range_req_str,
            (void*)net_manager_entry_handle,
            NetMgrOpenExistingEntryCallback);
	/* If open the net entry failed then bail out */
	if(ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_1("Failed to open net connection. status=%s", 
			   MS_COMMON::StatusToString(ms_status));
	}
    }


    if (ms_status != MS_STATUS_OK)
    {
        /* Failed to add entry. Response to the client with 500 */
	p_ms_export->m_p_net_mgr->NotifyRequestStatusError(
	                new_conn_msg.socket_fd,
			new_conn_msg.conn,
			MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR,
			new_conn_msg.conn,
			NetMgrResponseErrorCallbackWithoutEntry);
    }
    return;
}

void MS_EXPORT::HandleReqStatus(
        MS_EXPORT_CONN 		  h_media_connection,
        MS_EXPORT_MESSAGE_REQ_STATUS  req_status_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleReqStatus");
    int i;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    i = p_ms_export->GetConnectionData(h_media_connection);
    if (i != -1) /* got a valid connection */
    {
        /* save data for latter use*/
        p_ms_export->ConnectionsData[i].user_write_done_cb = req_status_msg.write_done_cb;

        /* Notify net_mgr on the request status */
        ms_status = p_ms_export->m_p_net_mgr->NotifyRequestStatus(
                (XCONNECTION)h_media_connection,
                MsExportStatusToMsStatus(req_status_msg.req_status.status),
                req_status_msg.req_status.actual_offset,
                req_status_msg.req_status.actual_length,
                req_status_msg.req_status.file_length,
                (void*)h_media_connection,
                NetMgrWriteCallback);
        if (ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("failed to notify request status to net_manager");
        }
    }
    else
    {
        ms_status = MS_STATUS_ERROR;
        MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}

#ifdef MS_STREAM_EXPORT_FUSION
void MS_EXPORT::NotifyStatus(
    HTTPSERVER_API_Connection_t conn,
    void * cookie,
    SYSTEM_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::NotifyStatus");
    MS_EXPORT_MESSAGE msg;
    XDEBUG_TRACE1_0("in");
    memset((void*)&msg, 0, sizeof(msg));

    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT_MSM_LISTENER;

    msg.u.req_status_msm_listener.cookie            = cookie;
    msg.u.req_status_msm_listener.req_status        = status;
    msg.u.req_status_msm_listener.httpserver_handle = conn;

    XDEBUG_TRACE1_1("msg.u.req_status_msm_listener.cookie=0x%x", msg.u.req_status_msm_listener.cookie);
    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));
}
#endif /* MS_STREAM_EXPORT_FUSION */

void MS_EXPORT::HandleReqStatusMSMListener(
        MS_EXPORT_MESSAGE_REQ_STATUS_MSM_LISTENER req_status_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleReqStatusMSMListener");
    XCONNECTION xconn;
    MS_EXPORT* p_ms_export;
    int i;
    MS_STATUS ms_status;
    MS_STATUS response_status;

    XDEBUG_TRACE1_0("in");
    XI64 zero_64 = {{0, 0}};

    p_ms_export = GetInstance();


    if (req_status_msg.req_status != MSM_NETWORK_STATUS_OK)
    {
        /* translate the msm_network_status to ms_status */
        switch (req_status_msg.req_status)
        {
            case MSM_NETWORK_STATUS_CONTENT_EXPORT_RESTRICTED:
                response_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED;
                break;
            case MSM_NETWORK_STATUS_RESOURCE_CONFLICT:
                response_status = MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT;
                break;
            case MSM_NETWORK_STATUS_CONTENT_NOT_FOUND:
                response_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
                break;
            case MSM_NETWORK_STATUS_PROXIMITY_FAILED:
                response_status = MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED;
                break;
            case MSM_NETWORK_STATUS_AUTHENTICATION_FAILED:
                response_status = MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED;
                break;
            case MSM_NETWORK_STATUS_SERVER_ENTITLEMENT_FAILED:
                response_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED;
                break;
            default:
                response_status = MS_STATUS_ERROR;
                break;
        }

        /* Notify net_mgr on the request status */
        p_ms_export->m_p_net_mgr->NotifyRequestStatusEx(
                (NET_MANAGER::NET_MANAGER_ENTRY_HANDLE)req_status_msg.cookie,
                response_status,
                zero_64,
                zero_64,
                zero_64,
                req_status_msg.cookie,
                NetMgrResponseErrorCallback);
    }
    else
    {
	XDEBUG_TRACE1_1("req_status_msg.cookie=0x%x", req_status_msg.cookie);
	
        ms_status = p_ms_export->m_p_net_mgr->GetEntryXconn((NET_MANAGER::NET_MANAGER_ENTRY_HANDLE)req_status_msg.cookie, &xconn);
        /* VRM should notify status OK only after MS_DEVICEMAN_Run, meaning that we have an entry for this connection */
        XERR_GO(ms_status == MS_STATUS_OK);

        p_ms_export = MSCPP::MS_EXPORT::GetInstance();
        i = p_ms_export->GetConnectionData(xconn);

        /* If we have a mismatch. The net_manager holds the given xconn but ms_export don't have it */
        XERR_GO(i != -1);


        if (p_ms_export->ConnectionsData[i].can_wait_for_new_request == XTRUE)
        {
            ms_status = p_ms_export->m_p_net_mgr->WaitForRequest(xconn, (void*)xconn, NetMgrNewReqCallback);
            if (ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("failed to wait for new requests");
            }

        }
        else
        {
            p_ms_export->ConnectionsData[i].can_wait_for_new_request = XTRUE;
        }
    }

    XDEBUG_EXIT_POINT:
    return;
}

void MS_EXPORT::HandleWait(
        MS_EXPORT_CONN 		h_media_connection,
        MS_EXPORT_MESSAGE_WAIT_REQ  wait_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleWait");
    int i;
    MS_STATUS ms_status;
    XDEBUG_TRACE1_0("in");

    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    i = p_ms_export->GetConnectionData(h_media_connection);
    if (i != -1) /* got a valid connection */
    {
        /* save data for latter use*/
        p_ms_export->ConnectionsData[i].user_req_cb = wait_msg.new_req_cb;

        if (p_ms_export->ConnectionsData[i].can_wait_for_new_request == XTRUE)
        {
            /* call net_mgr to wait for new requests from the client */
            ms_status = p_ms_export->m_p_net_mgr->WaitForRequest(h_media_connection, (void*)h_media_connection, NetMgrNewReqCallback);
            if (ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("failed to wait for new requests");
            }
        }
        else
        {
            p_ms_export->ConnectionsData[i].can_wait_for_new_request = XTRUE;
        }
    }
    else
    {
        MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}

void MS_EXPORT::HandleWrite(
        MS_EXPORT_CONN 				h_media_connection,
        MS_EXPORT_MESSAGE_WRITE		write_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleWrite");
    int i;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    i = p_ms_export->GetConnectionData(h_media_connection);
    if (i != -1) /* got a valid connection */
    {
        /* save data for latter use*/
        p_ms_export->ConnectionsData[i].user_write_done_cb = write_msg.write_done_cb;

        /* call net_mgr to write the data received in the buffer to the network */
        ms_status = p_ms_export->m_p_net_mgr->Send(p_ms_export->ConnectionsData[i].h_media_connection, write_msg.p_buf, write_msg.num_bytes,
                write_msg.p_buf_aux, write_msg.num_bytes_aux,  (void*)p_ms_export->ConnectionsData[i].h_media_connection, NetMgrWriteCallback);

        if (ms_status != MS_STATUS_OK)
        {
            XDEBUG_WARN1_0("Error: failed to send data");
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }
    else
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_WARN1_0("Error: didn't find this connection in ms_export array");
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_EXIT_POINT:
    if((i != -1) && (ms_status != MS_STATUS_OK))
    {
        NetMgrWriteCallback(ms_status, (void*)&p_ms_export->ConnectionsData[i].h_media_connection);
    }
    return;
}

void MS_EXPORT::HandleWriteNull(
        MS_EXPORT_CONN 			            h_media_connection,
        MS_EXPORT_MESSAGE_WRITE_NULL		write_null_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleWriteNull");
    int i;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    i = p_ms_export->GetConnectionData(h_media_connection);
    if (i != -1) /* got a valid connection */
    {
        /* save data for latter use*/
        p_ms_export->ConnectionsData[i].user_write_null_done_cb = write_null_msg.write_null_done_cb;
        p_ms_export->ConnectionsData[i].current_read_req.length = write_null_msg.null_length;
        /* call the filter to read the data */
        if (p_ms_export->ConnectionsData[i].p_filter != (MS_FILTER*)XNULL)
        {
            p_ms_export->ConnectionsData[i].read_null_packets_func(p_ms_export->ConnectionsData[i].p_filter, write_null_msg.null_length, ReadNullPacketsDoneCB);
        }
        else
        {
            ms_status = MS_STATUS_ERROR;
            XDEBUG_ERR1_0("Error: filter is not registered for this connection");
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }
    else
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_ERR1_1("Error: didn't find connection %d in ms_export array", h_media_connection);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        NetMgrWriteNullCallback(ms_status, (void*)h_media_connection);
    }
    return;
}

void MS_EXPORT::HandleReadWrite(
        MS_EXPORT_CONN 				 h_media_connection,
        MS_EXPORT_MESSAGE_READ_WRITE read_write_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleReadWrite");
    int i;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    i = p_ms_export->GetConnectionData(h_media_connection);
    if (i != -1) /* got a valid connection */
    {
        /* save data for latter use*/
        p_ms_export->ConnectionsData[i].user_read_write_done_cb = read_write_msg.read_write_done_cb;
        p_ms_export->ConnectionsData[i].current_read_req.offset = read_write_msg.offset;
        p_ms_export->ConnectionsData[i].current_read_req.length = read_write_msg.length;
        /* call the filter to read the data */
        if (p_ms_export->ConnectionsData[i].p_filter != (MS_FILTER*)XNULL)
        {
            p_ms_export->ConnectionsData[i].read_func(p_ms_export->ConnectionsData[i].p_filter, read_write_msg.offset, read_write_msg.length, ReadDoneCB);
        }
        else
        {
            ms_status = MS_STATUS_ERROR;
            XDEBUG_ERR1_0("Error: filter is not registered for this connection");
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }
    else
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_ERR1_1("Error: didn't find connection %d in ms_export array", h_media_connection);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        NetMgrReadWriteCallback(ms_status, (void*)h_media_connection);
    }
    return;
}

void MS_EXPORT::NetMgrOpenCallback (
        MS_STATUS   status,
        void*       p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::NetMgrOpenCallback");

    MS_EXPORT_CONN h_media_connection;
    NET_MANAGER::NET_MANAGER_ENTRY_HANDLE net_manager_entry_handle;
    HTTPSERVER_API_Connection_t httpserver_handle;
    MS_EXPORT* p_ms_export;

    p_ms_export = GetInstance();
    net_manager_entry_handle = (NET_MANAGER::NET_MANAGER_ENTRY_HANDLE)p_user_data;

    p_ms_export->m_p_net_mgr->GetEntryHTTPSERVERHandle(net_manager_entry_handle, &httpserver_handle);

    XDEBUG_TRACE1_1("Got OPENED notification from Net_Mgr. status=%s", 
		    MS_COMMON::StatusToString(status));


    if (status == MS_STATUS_OK)
    {
        /* Notify the msm_network_listener (VRM...) that we have a new connection.
         * The listener will get a handle to the HTTPSERVER and cookie from us, which is the net_manager_entry_handle */
        /* @tbd remove the NULL */
	XDEBUG_TRACE1_1("calling VRM with net_manager_entry_handle=0x%x", net_manager_entry_handle);
        MSM_NETWORK_NotifyNewConnection(httpserver_handle, net_manager_entry_handle, E_MS_REQUEST_TYPE_NON_DLNA);
        h_media_connection = (MS_EXPORT_CONN)p_user_data;
    }
    else
    {
        /*@tbd - response error using the httpserver*/
        XDEBUG_WARN1_0("status != MS_STATUS_OK. "
                "Should notify error to the client the using the HTTPSERVER - not implemented yet ");
    }
    return;
}


PRVFUNC void NetMgrOpenExistingEntryCallback (
        MS_STATUS   status,
        void*       p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NetMgrOpenExistingEntryCallback");
    XDEBUG_TRACE1_0("In");

    if (status != MS_STATUS_OK)
    {
        /*@tbd - response error using the httpserver*/
        XDEBUG_WARN1_1("status = %s. Should notify error to the client the using the HTTPSERVER - not implemented yet ",
		       MS_COMMON::StatusToString(status));
    }
    return;
}


void MS_EXPORT::NetMgrCloseErrorCallback (
        MS_STATUS   status,
        void*       p_user_data)
{
    /* Note: In this case, VRM ordered us to close the immature network connection.
     * This means that ms_export does not hold an entry for this connection and that the entry
     * within net_manager should be removed */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::NetMgrCloseErrorCallback");
    XDEBUG_TRACE1_0("in");
    MS_EXPORT* p_ms_export = GetInstance();
    p_ms_export->m_p_net_mgr->RemoveEntryEx((NET_MANAGER::NET_MANAGER_ENTRY_HANDLE)p_user_data);
}

void MS_EXPORT::NetMgrNewReqCallback (
        MS_STATUS   status,
        const XI64  offset,
        const XI64  length,
        XBOOL       length_infinite,
	XBOOL       is_range_valid, 
	char*       p_url,
	XBOOL       is_url_valid, 
        void*       p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::NetMgrNewReqCallback");
    MS_EXPORT_MESSAGE msg;
    int i;
    MS_EXPORT* p_ms_export = GetInstance();

    i = p_ms_export->GetConnectionData(((XCONNECTION)p_user_data));
    if (i != -1 ) /* got a valid connection */
    {
        /* sanity check , so we won't end up calling null */
        MS_ASSERT(p_ms_export->ConnectionsData[i].user_req_cb != XNULL);

        XDEBUG_TRACE1_4("got new request from the client: offset=%d, length=%d, length_unspecified=%s, status=%s. switching thread to front-end and call the user's callback",
			MSUTILS::XI64Low(&offset), MSUTILS::XI64Low(&length), XBOOL_TO_STRING(length_infinite), MsExportStatusToString(MsStatusToMsExportStatus(status)));

        /* generate a msg with all the info for nty client thread and switch to it's context
	   when it get the msg, should call listner */
        memset((void*)&msg, 0, sizeof(msg));

        /* bulid request and send it to the frontend thread */
        msg.type = E_MS_EXPORT_MSG_TYPE_NEW_REQ;
        msg.h_media_connection = ((XCONNECTION)p_user_data);

        msg.u.new_req.offset                = offset;
        msg.u.new_req.length                = length;
        msg.u.new_req.length_infinite       = length_infinite;
	msg.u.new_req.is_range_valid        = is_range_valid; 
	msg.u.new_req.p_url                 = p_url;
	msg.u.new_req.is_url_valid          = is_url_valid; 

        if (status == MS_STATUS_OK)
	{
            msg.u.new_req.status            = MS_EXPORT_STATUS_OK;
	}
        else if (status == MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED)
	{
            msg.u.new_req.status            = MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER;
	}
        else if (status == MS_STATUS_NETWORK_TIMED_OUT)
	{
            msg.u.new_req.status            = MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT;
	}
        else if (status == MS_STATUS_NETWORK_SOCKET_ERROR)
	{
            msg.u.new_req.status            = MS_EXPORT_STATUS_ERROR_SOCKET_ERROR;
	}
        else
	{
            msg.u.new_req.status            = MS_EXPORT_STATUS_ERROR;
	}

        msg.u.new_req.new_req_cb = p_ms_export->ConnectionsData[i].user_req_cb;

        /* Cancel timer if set(when we reached the run state) we are now sure we have a client connection */
        if (p_ms_export->ConnectionsData[i].client_connection_timer.IsSet() == XTRUE)
        {
            XDEBUG_WARN1_0("Cancel client connection timer ");
            p_ms_export->ConnectionsData[i].client_connection_timer.Cancel();
	}
        FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }
    else
    {
        MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}

void MS_EXPORT::NetMgrWriteCallback(
        _in_ MS_STATUS status,
        _in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetMgrWriteCallback");
    MS_EXPORT_MESSAGE msg;
    int i;
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();

    i = p_ms_export->GetConnectionData((XCONNECTION)p_user_data);
    if (i != -1 ) /* got a valid connection */
    {
        XDEBUG_TRACE1_1("got write-done callback: status=%s",
                MsExportStatusToString(MsStatusToMsExportStatus(status)));
        /* user_write_done_cb might be null, in case we just sent a header (and the user should not be informed about this) */
        if (p_ms_export->ConnectionsData[i].user_write_done_cb != XNULL)
        {
            /* generate a msg with all the info for nty client thread and switch to it's context
	       when it get the msg, should call listner */
            memset((void*)&msg, 0, sizeof(msg));

            /* bulid request and send it to the frontend thread */
            msg.type = E_MS_EXPORT_MSG_TYPE_WRITE_DONE;
            msg.h_media_connection = (XCONNECTION)p_user_data;

            msg.u.write_done.write_status = MsStatusToMsExportStatus(status);
            msg.u.write_done.write_done_cb = p_ms_export->ConnectionsData[i].user_write_done_cb;

            FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
        }
        else
        {
            XDEBUG_TRACE1_0("Not informing the user about completion of header-sending...");
        }
    }
    else
    {
        MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}

void MS_EXPORT::NetMgrResponseErrorCallbackWithoutEntry(
        _in_ MS_STATUS status,
        _in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC(" NetMgrResponseErrorCallbackWithoutEntry");
    XDEBUG_TRACE1_0("in, nothing to do...");
}

 

void MS_EXPORT::NetMgrResponseErrorCallback(
        _in_ MS_STATUS status,
        _in_ void * p_user_data)
{
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();

    p_ms_export->m_p_net_mgr->CloseNetConnectionEx((NET_MANAGER::NET_MANAGER_ENTRY_HANDLE)p_user_data,
            (void*)p_user_data, NetMgrCloseErrorCallback);
    return;
}


void MS_EXPORT::NetMgrWriteNullCallback(
        _in_ MS_STATUS status,
        _in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetMgrWriteNullCallback");
    MS_EXPORT_MESSAGE msg;
    int i;
    XCONNECTION xconn = (XCONNECTION)p_user_data;
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();

    i = p_ms_export->GetConnectionData(xconn);
    XDEBUG_TRACE1_2("xconn=%d, i=%d", xconn, i);
    if (i != -1 ) /* got a valid connection */
    {
        /* first - release the filter's buffer */
        if (p_ms_export->ConnectionsData[i].p_filter != (MS_FILTER*)XNULL)
        {
            XDEBUG_TRACE1_1("releasing filter's buffer. buffer_id=%d", p_ms_export->ConnectionsData[i].filter_cur_buf_id);
            p_ms_export->ConnectionsData[i].release_buffer_func(p_ms_export->ConnectionsData[i].p_filter, p_ms_export->ConnectionsData[i].filter_cur_buf_id);


        }
        /* check if more data should be read */
        if (XI64Equal0(&(p_ms_export->ConnectionsData[i].current_read_req.length)))
        {
            /* complete reading and sending all the requested data. Notify user */

            /* sanity check , so we won't end up calling null */
            MS_ASSERT(p_ms_export->ConnectionsData[i].user_write_null_done_cb != XNULL);

            /* generate a msg with all the info for nty client thread and switch to it's context
	       when it get the msg, should call listner */
            memset((void*)&msg, 0, sizeof(msg));

            /* bulid request and send it to the frontend thread */
            msg.type = E_MS_EXPORT_MSG_TYPE_WRITE_NULL_DONE;
            msg.h_media_connection = xconn;

            msg.u.write_null_done.write_null_status = MsStatusToMsExportStatus(status);
            msg.u.write_null_done.write_null_done_cb = p_ms_export->ConnectionsData[i].user_write_null_done_cb;

            FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
        }
        else
        {
            /* should read more data. start next read iteration */
            MS_EXPORT_MESSAGE_WRITE_NULL write_null_msg;
            XI64Set(&(write_null_msg.null_length), &(p_ms_export->ConnectionsData[i].current_read_req.length));
            write_null_msg.write_null_done_cb = p_ms_export->ConnectionsData[i].user_write_null_done_cb;
            HandleWriteNull(xconn, write_null_msg);
        }
    }
    else
    {
        MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}

void MS_EXPORT::NetMgrReadWriteCallback(
        _in_ MS_STATUS status,
        _in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetMgrReadWriteCallback");
    MS_EXPORT_MESSAGE msg;
    int i;
    XCONNECTION xconn = (XCONNECTION)p_user_data;
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();

    i = p_ms_export->GetConnectionData(xconn);
    XDEBUG_TRACE1_2("xconn=%d, i=%d", xconn, i);
    if (i != -1 ) /* got a valid connection */
    {
        XDEBUG_TRACE1_1("got write-done callback (as part of read-write request): status=%s",
                MsExportStatusToString(MsStatusToMsExportStatus(status)));

        /* first - release the filter's buffer */
        if (p_ms_export->ConnectionsData[i].p_filter != (MS_FILTER*)XNULL)
        {
            XDEBUG_TRACE1_1("releasing filter's buffer. buffer_id=%d", p_ms_export->ConnectionsData[i].filter_cur_buf_id);
            p_ms_export->ConnectionsData[i].release_buffer_func(p_ms_export->ConnectionsData[i].p_filter, p_ms_export->ConnectionsData[i].filter_cur_buf_id);


        }

        /* check if more data should be read */
        if (XI64Equal0(&(p_ms_export->ConnectionsData[i].current_read_req.length)))
        {
            /* complete reading and sending all the requested data. Notify user */

            /* sanity check , so we won't end up calling null */
            MS_ASSERT(p_ms_export->ConnectionsData[i].user_read_write_done_cb != XNULL);

            /* generate a msg with all the info for nty client thread and switch to it's context
	       when it get the msg, should call listner */
            memset((void*)&msg, 0, sizeof(msg));

            /* bulid request and send it to the frontend thread */
            msg.type = E_MS_EXPORT_MSG_TYPE_READ_WRITE_DONE;
            msg.h_media_connection = xconn;

            msg.u.read_write_done.read_write_status = MsStatusToMsExportStatus(status);
            msg.u.read_write_done.read_write_done_cb = p_ms_export->ConnectionsData[i].user_read_write_done_cb;

            FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
        }
        else
        {
            /* should read more data. start next read iteration */
            MS_EXPORT_MESSAGE_READ_WRITE read_write_msg;
            XI64Set(&(read_write_msg.offset), &(p_ms_export->ConnectionsData[i].current_read_req.offset));
            XI64Set(&(read_write_msg.length), &(p_ms_export->ConnectionsData[i].current_read_req.length));
            read_write_msg.read_write_done_cb = p_ms_export->ConnectionsData[i].user_read_write_done_cb;
            HandleReadWrite(xconn, read_write_msg);
        }
    }
    else
    {
        MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}

void MS_EXPORT::ReadNullPacketsDoneCB(
        ITEM            *p_item,
        char                    *buf_ptr1,
        MS_EXPORT_LENGTH         buf_length1,
        char                    *buf_ptr2,
        MS_EXPORT_LENGTH         buf_length2,
        uint32_t                     buf_id,
        MS_EXPORT_READ_STATUS    ms_export_read_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::ReadNullPacketsDoneCB");
    int i;
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    MS_STATUS ms_status = MS_STATUS_OK;
    MS_EXPORT_CONN h_media_connection = p_item->GetXconnection();
    i = p_ms_export->GetConnectionData(h_media_connection);
    XDEBUG_TRACE1_2("xconn=%d, i=%d", h_media_connection, i);
    
    XDEBUG_TRACE1_4("buf_length1={%d, %d}, buf_length2={%d, %d}",
		    MSUTILS::XI64Hi(&buf_length1),
		    MSUTILS::XI64Low(&buf_length1),
		    MSUTILS::XI64Hi(&buf_length2),
		    MSUTILS::XI64Low(&buf_length2));

    if (i != -1 ) /* got a valid connection */
    {
        XDEBUG_TRACE1_3("got read done from filter, num_bytes=%d, num_bytes_aux=%d, read_status=%s",
                MSUTILS::XI64Low(&buf_length1), MSUTILS::XI64Low(&buf_length2), MsExportReadStatusToString(ms_export_read_status));

        if ((ms_export_read_status == MS_EXPORT_READ_STATUS_OK) || (ms_export_read_status == MS_EXPORT_READ_STATUS_CONTINUE))
        {
            /* call net_mgr to write the data received in the buffer to the network */
            ms_status = p_ms_export->m_p_net_mgr->Send(h_media_connection, buf_ptr1, buf_length1,
						       buf_ptr2, buf_length2, (void*)h_media_connection, MS_EXPORT::NetMgrWriteNullCallback);

            if (ms_status != MS_STATUS_OK)
            {
                XDEBUG_ERR1_0("Error: failed to send data");
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }
            else
            {
                XDEBUG_TRACE1_3("current_read_length={%d, %d},  filter_cur_buf_id=%d",
                        MSUTILS::XI64Hi(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        MSUTILS::XI64Low(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        p_ms_export->ConnectionsData[i].filter_cur_buf_id
                );
                /* prepare the next chunk to be read. will be reffered in NetMgrReadWriteCallback (after sending the current chunk) */
                XI64Sub(&(p_ms_export->ConnectionsData[i].current_read_req.length), &(p_ms_export->ConnectionsData[i].current_read_req.length), &buf_length1);
                XI64Sub(&(p_ms_export->ConnectionsData[i].current_read_req.length), &(p_ms_export->ConnectionsData[i].current_read_req.length), &buf_length2);
                p_ms_export->ConnectionsData[i].filter_cur_buf_id = buf_id;
                XDEBUG_TRACE1_2("next read length={%d, %d},",
                        MSUTILS::XI64Hi(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        MSUTILS::XI64Low(&p_ms_export->ConnectionsData[i].current_read_req.length)
                );
            }
        }
        else
        {
            /* error in reading */
            ms_status = MS_STATUS_FILE_READ_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }
    else
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_ERR1_0("Error: didn't find this connection in ms_export array");
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        /* release buffer and notify error to the user */
        if (i != -1)
        {
            if (p_ms_export->ConnectionsData[i].p_filter != (MS_FILTER*)XNULL)
            {
                p_ms_export->ConnectionsData[i].release_buffer_func(p_ms_export->ConnectionsData[i].p_filter, buf_id);
            }
        }
        NetMgrWriteNullCallback(ms_status, (void*)h_media_connection);
    }
    return;
}

/** 
 * @brief handle the received read done from the filter by calling 
 fronted_nfy to notify the client
 * @pre 
 * 
 * @param p_item item that match the connaction handle to handle
 * @param buf_ptr1 Pointer to the data, can read from this pointer buf_length1 bytes.
 * @param buf_length1 Number of bytes can be read from buf_ptr1 pointer.
 * @param buf_ptr2 Pointer to continued data, can read from this pointer buf_length2 bytes.
 * @param buf_length2 Number of bytes can be read from buf_ptr2 pointer.
 * @param buf_id buffer id that corresponds this pointers
 * @param ms_export_read_status status of this read
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
void MS_EXPORT::ReadDoneCB(
        ITEM   	 		*p_item,
        char                	*buf_ptr1,
        MS_EXPORT_LENGTH     	 buf_length1,
        char                	*buf_ptr2,
        MS_EXPORT_LENGTH     	 buf_length2,
        uint32_t   	                 buf_id,
        MS_EXPORT_READ_STATUS 	 ms_export_read_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ReadDoneCB");
    int i;
    MS_EXPORT* p_ms_export = MS_EXPORT::GetInstance();
    MS_STATUS ms_status = MS_STATUS_OK;
    MS_EXPORT_CONN h_media_connection = p_item->GetXconnection();
    i = p_ms_export->GetConnectionData(h_media_connection);
    XDEBUG_TRACE1_2("xconn=%d, i=%d", h_media_connection, i);

    XDEBUG_TRACE1_4("buf_length1={%d, %d}, buf_length2={%d, %d}",
            MSUTILS::XI64Hi(&buf_length1),
            MSUTILS::XI64Low(&buf_length1),
            MSUTILS::XI64Hi(&buf_length2),
            MSUTILS::XI64Low(&buf_length2));

    if (i != -1 ) /* got a valid connection */
    {
        XDEBUG_TRACE1_3("got read done from filter, num_bytes=%d, num_bytes_aux=%d, read_status=%s",
                MSUTILS::XI64Low(&buf_length1), MSUTILS::XI64Low(&buf_length2), MsExportReadStatusToString(ms_export_read_status));

        if ((ms_export_read_status == MS_EXPORT_READ_STATUS_OK) || (ms_export_read_status == MS_EXPORT_READ_STATUS_CONTINUE))
        {
            /* call net_mgr to write the data received in the buffer to the network */
            ms_status = p_ms_export->m_p_net_mgr->Send(h_media_connection, buf_ptr1, buf_length1,
                    buf_ptr2, buf_length2, (void*)h_media_connection, NetMgrReadWriteCallback);

            if (ms_status != MS_STATUS_OK)
            {
                XDEBUG_ERR1_0("Error: failed to send data");
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }
            else
            {
                XDEBUG_TRACE1_5("current_read_length={%d, %d}, current_read_offset={%d, %d},  filter_cur_buf_id=%d",
                        MSUTILS::XI64Hi(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        MSUTILS::XI64Low(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        MSUTILS::XI64Hi(&p_ms_export->ConnectionsData[i].current_read_req.offset),
                        MSUTILS::XI64Low(&p_ms_export->ConnectionsData[i].current_read_req.offset),
                        p_ms_export->ConnectionsData[i].filter_cur_buf_id
                );
                /* prepare the next chunk to be read. will be reffered in NetMgrReadWriteCallback (after sending the current chunk) */
                XI64Sub(&(p_ms_export->ConnectionsData[i].current_read_req.length), &(p_ms_export->ConnectionsData[i].current_read_req.length), &buf_length1);
                XI64Sub(&(p_ms_export->ConnectionsData[i].current_read_req.length), &(p_ms_export->ConnectionsData[i].current_read_req.length), &buf_length2);
                XI64Add(&(p_ms_export->ConnectionsData[i].current_read_req.offset), &(p_ms_export->ConnectionsData[i].current_read_req.offset), &buf_length1);
                XI64Add(&(p_ms_export->ConnectionsData[i].current_read_req.offset), &(p_ms_export->ConnectionsData[i].current_read_req.offset), &buf_length2);
                p_ms_export->ConnectionsData[i].filter_cur_buf_id = buf_id;
                XDEBUG_TRACE1_4("next read length={%d, %d}, next read offset={%d, %d}",
                        MSUTILS::XI64Hi(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        MSUTILS::XI64Low(&p_ms_export->ConnectionsData[i].current_read_req.length),
                        MSUTILS::XI64Hi(&p_ms_export->ConnectionsData[i].current_read_req.offset),
                        MSUTILS::XI64Low(&p_ms_export->ConnectionsData[i].current_read_req.offset)
                );
            }
        }
        else
        {
            /* error in reading */
            ms_status = MS_STATUS_FILE_READ_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }
    else
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_TRACE1_0("Error: didn't find this connection in ms_export array");
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        /* release buffer and notify error to the user */
        if (i != -1)
        {
            if (p_ms_export->ConnectionsData[i].p_filter != (MS_FILTER*)XNULL)
            {
                p_ms_export->ConnectionsData[i].release_buffer_func(p_ms_export->ConnectionsData[i].p_filter, buf_id);
            }
        }
        NetMgrReadWriteCallback(ms_status, (void*)h_media_connection);
    }
    return;
}

#endif

void MS_EXPORT::NetMgrCloseCallback (
        MS_STATUS   status,
        void*       p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::NetMgrCloseCallback");

    XDEBUG_TRACE1_1("Got CLOSED notification from Net_Mgr. status=%s", MsExportStatusToString(MsStatusToMsExportStatus(status)));
    /* nothing to do... */
    return;
}


MS_STATUS MS_EXPORT::DeclareMemory_Import(void)
{
        XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::DeclareMemory_Import");
        XDEBUG_TRACE1_0("in");
        return MS_STATUS_OK;
}

MS_STATUS MS_EXPORT::MS_IMPORT_RemoveConnEntry(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::MS_IMPORT_RemoveConnEntry");
    MSCPP::NET_MANAGER* p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
    MS_STATUS ms_status;
    
    ms_status = p_net_mgr->RemoveEntry(h_media_connection);
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to remove entry for connection");
    }
    return ms_status;
}

MS_EXPORT_STATUS MS_EXPORT::MS_IMPORT_RegisterResponseListener(
            MS_IMPORT_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::MS_IMPORT_RegisterResponseListener");
    g_import_listener = listener;
    XDEBUG_TRACE1_1("registered listener 0x%x", g_import_listener);
    return MS_EXPORT_STATUS_OK;
}


MS_EXPORT_STATUS MS_EXPORT::MS_IMPORT_UnRegisterResponseListener(
    MS_IMPORT_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::MS_IMPORT_UnRegisterResponseListener");
    g_import_listener = (MS_IMPORT_LISTENER)XNULL;
    XDEBUG_TRACE1_1("unregistered listener 0x%x", listener);
    return MS_EXPORT_STATUS_OK;
}



MS_EXPORT_STATUS MS_EXPORT::MS_IMPORT_AllocateResources(
    MS_EXPORT_CONN                    h_media_connection,
    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_IMPORT_AllocateResources");
    MS_EXPORT_MESSAGE msg;
    
    XDEBUG_TRACE1_1(
	"-MS_IMPORT_API- h_media_connection=%d",
	h_media_connection);
    
    memset((void*)&msg, 0, sizeof(msg));
    
    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE;
    msg.h_media_connection = h_media_connection;
    
    msg.u.import_allocate.callback_func = callback_func;
    
    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));
    
    return MS_EXPORT_STATUS_OK;
}

MS_EXPORT_STATUS MS_EXPORT::MS_IMPORT_DestroyResources(
    MS_EXPORT_CONN                    h_media_connection,
    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_IMPORT_DestroyResources");
    MS_EXPORT_MESSAGE msg;
    
    XDEBUG_TRACE1_1(
	"-MS_IMPORT_API- h_media_connection=%d",
	h_media_connection);
    
    memset((void*)&msg, 0, sizeof(msg));
    
    /* bulid message and send it to the reactor thread */
    msg.type = E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE;
    msg.h_media_connection = h_media_connection;
    
    msg.u.import_allocate.callback_func = callback_func;
    
    
    /* send the request to the event manager context */
    EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));
    
    return MS_EXPORT_STATUS_OK;
}



MS_EXPORT_STATUS MS_EXPORT::MS_IMPORT_Read(
        MS_EXPORT_CONN 	    h_media_connection,
        char                    *p_buf,
        MS_EXPORT_OFFSET        offset,
        MS_EXPORT_LENGTH        num_bytes,
        void*                   p_user_data)
        {
        XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::MS_IMPORT_Read");
        MS_EXPORT_MESSAGE msg;

        XDEBUG_TRACE1_6(
                "-MS_IMPORT_API- h_media_connection=%d, p_buf=0x%x, offset={%d, %d}, num_bytes={%d, %d}",
                h_media_connection, p_buf, MSUTILS::XI64Hi(&offset), MSUTILS::XI64Low(&offset), MSUTILS::XI64Hi(&num_bytes), MSUTILS::XI64Low(&num_bytes));

        memset((void*)&msg, 0, sizeof(msg));

        /* bulid message and send it to the reactor thread */
        msg.type = E_MS_EXPORT_MSG_TYPE_IMPORT_READ;
        msg.h_media_connection = h_media_connection;

        msg.u.import_read.p_dest_buf = p_buf;
        XI64Set(&(msg.u.import_read.offset), &offset);
        XI64Set(&(msg.u.import_read.length), &num_bytes);
        msg.u.import_read.p_user_data = p_user_data;

        /* send the request to the event manager context */
        EVENTMGR::CallNfyFunc(ExportAPIEventMgrCallback, NULL, &msg, sizeof(msg));

        return MS_EXPORT_STATUS_OK;
        }

#ifdef MS_STREAM_IMPORT_FUSION
void MS_EXPORT::HandleImportAllocateResources(
    MS_EXPORT_CONN                          h_media_connection,
    MS_EXPORT_MESSAGE_IMPORT_ALLOCATE       import_allocate_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleImportAllocateResources");
    MSCPP::NET_MANAGER* p_net_mgr;
    MS_STATUS status = MS_STATUS_OK;

    XDEBUG_TRACE1_2("in, h_media_connection=%d, callback_func=%p",
		    h_media_connection,
		    import_allocate_msg.callback_func);
    g_import_resources_allocation_callback = import_allocate_msg.callback_func;
    p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
    p_net_mgr->OpenNetConnection(h_media_connection,
				 E_NETWORK_LAYER_TYPE_HTTP,
				 (void*)h_media_connection,
				 NetMgrImportOpenConnectionCallback);
    XERR_GO(status == MS_STATUS_OK);
XDEBUG_EXIT_POINT:
    if(status != MS_STATUS_OK)
    {
        /* OpenNetConnection failed, the callback will not be called. */
        NetMgrImportOpenConnectionCallback(status, (void*)h_media_connection);
    }
}

void MS_EXPORT::NetMgrImportOpenConnectionCallback(
    _in_ MS_STATUS        status,
    _in_ void*            p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetMgrImportOpenConnectionCallback");
    MS_EXPORT_MESSAGE msg;
    XCONNECTION      h_media_connection = (XCONNECTION)p_user_data;
    XDEBUG_TRACE1_1("got open-done callback: status=%s",
		    MsExportStatusToString(MsStatusToMsExportStatus(status)));

    if (g_import_resources_allocation_callback != (MS_IMPORT_RESOURCES_CALLBACK_FUNC)XNULL)
    {
        /* generate a msg with all the info for nty client thread and switch to it's context
           when it get the msg, should call listner */
        memset((void*)&msg, 0, sizeof(msg));

        /* bulid request and send it to the frontend thread */
        msg.type = E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE_DONE;
        msg.h_media_connection = h_media_connection;

        msg.u.import_allocate_done.status = MsStatusToMsExportStatus(status);

        FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }
    else
    {
        XDEBUG_WARN1_0("No callback is registered. can't inform user...");
    }
}




void MS_EXPORT::HandleImportRead(
        MS_EXPORT_CONN 				h_media_connection,
        MS_EXPORT_MESSAGE_IMPORT_READ		import_read_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::HandleImportRead");
    MS_STATUS ms_status = MS_STATUS_OK;

    MSCPP::NET_MANAGER* p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
    /* call net_mgr to read the data in the specified range (offset+len) into the dest buffer */
    ms_status = p_net_mgr->Read(h_media_connection, import_read_msg.p_dest_buf, import_read_msg.offset, 
            import_read_msg.length, import_read_msg.p_user_data, NetMgrImportReadCallback);

    if (ms_status != MS_STATUS_OK)
    {
        XDEBUG_TRACE1_0("Error: failed to read data");
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        NetMgrImportReadCallback(h_media_connection, ms_status, import_read_msg.p_dest_buf, ms_zero64, ms_zero64, import_read_msg.p_user_data);
    }
    return;
}


void MS_EXPORT::NetMgrImportReadCallback(
        _in_ XCONNECTION      h_media_connection,
        _in_ MS_STATUS        status,
        _in_ char*            p_dest_buf,
        _in_ XI64             actual_len,
        _in_ XI64             file_size,
        _in_ void*            p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::NetMgrImportReadCallback");
    MS_EXPORT_MESSAGE msg;

    XDEBUG_TRACE1_1("got read-done callback: status=%s",
            MsExportStatusToString(MsStatusToMsExportStatus(status)));

    if (g_import_listener != XNULL)
    {
        /* generate a msg with all the info for nty client thread and switch to it's context
	   when it get the msg, should call listner */
        memset((void*)&msg, 0, sizeof(msg));

        /* bulid request and send it to the frontend thread */
        msg.type = E_MS_EXPORT_MSG_TYPE_IMPORT_READ_DONE;
        msg.h_media_connection = h_media_connection;

        msg.u.import_read_done.status = MsStatusToMsExportStatus(status);
        msg.u.import_read_done.p_dest_buf = p_dest_buf;
        msg.u.import_read_done.actual_len = actual_len;
        msg.u.import_read_done.p_user_data = p_user_data;

        FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }
    else
    {
        XDEBUG_WARN1_0("No listener is registered. can't inform user...");
    }

    return;
}

void MS_EXPORT::HandleImportReleaseResources(
    MS_EXPORT_CONN                          h_media_connection,
    MS_EXPORT_MESSAGE_IMPORT_RELEASE        import_release_msg)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleImportReleaseResources");
    MSCPP::NET_MANAGER* p_net_mgr;
    MS_STATUS status = MS_STATUS_OK;

    XDEBUG_TRACE1_2("in, h_media_connection=%d, callback_func=%p",
		    h_media_connection,
		    import_release_msg.callback_func);
    g_import_release_resources_callback = import_release_msg.callback_func;
    p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
    status = p_net_mgr->CloseNetConnection(h_media_connection,
					   (void*)h_media_connection,
					   NetMgrImportCloseConnectionCallback);
    XERR_GO(MS_STATUS_OK == status);
XDEBUG_EXIT_POINT:
    if(MS_STATUS_OK != status)
    {
        /* CloseNetConnection failed, the callback will not be called. */
        NetMgrImportCloseConnectionCallback(status, (void*)h_media_connection);
    }
}


void MS_EXPORT::NetMgrImportCloseConnectionCallback(
    _in_ MS_STATUS        status,
    _in_ void*            p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetMgrImportCloseConnectionCallback");
    MS_EXPORT_MESSAGE msg;
    XCONNECTION      h_media_connection = (XCONNECTION)p_user_data;

    XDEBUG_TRACE1_1("got close-done callback: status=%s",
		    MsExportStatusToString(MsStatusToMsExportStatus(status)));

    if (g_import_release_resources_callback != (MS_IMPORT_RESOURCES_CALLBACK_FUNC)XNULL)
    {
        /* generate a msg with all the info for nty client thread and switch to it's context
           when it get the msg, should call listner */
        memset((void*)&msg, 0, sizeof(msg));

        /* bulid request and send it to the frontend thread */
        msg.type = E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE_DONE;
        msg.h_media_connection = h_media_connection;

        msg.u.import_release_done.status = MsStatusToMsExportStatus(status);

        FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &msg, sizeof(msg));
    }
    else
    {
        XDEBUG_WARN1_0("No callback is registered. can't inform user...");
    }
}



#endif


/** 
 * @brief This function runs on the front end callback, and passes user
 requests up to the client.
 * 
 * @param nfy_data data specific for each request
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
void MS_EXPORT::ExportAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ExportAPIFronEndCallback");
    MS_EXPORT_MESSAGE  *p_msg = (MS_EXPORT_MESSAGE*)XNULL;
#ifdef MS_STREAM_EXPORT_FUSION
    MS_EXPORT* p_ms_export;
    int i;
#endif
#ifdef MS_STREAM_IMPORT_FUSION
    MS_IMPORT_LISTENER_DATA data;
#endif /* MS_STREAM_IMPORT_FUSION */

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
            sizeof(MS_EXPORT_MESSAGE));

    p_msg = (MS_EXPORT_MESSAGE*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_msg->type >= E_MS_EXPORT_MSG_TYPE_INVALID) &&
            (p_msg->type <= E_MS_EXPORT_MSG_TYPE_LAST));

    switch (p_msg->type)
    {
        case E_MS_EXPORT_MSG_TYPE_NEW_REQ:
#ifdef MS_STREAM_EXPORT_FUSION
            XDEBUG_TRACE1_3("-MS_EXPORT_API- call the new request callback on h_media = %d,"
                    " offset = %d, length = %d",
                    p_msg->h_media_connection,
                    MSUTILS::XI64Low(&p_msg->u.new_req.offset),
                    MSUTILS::XI64Low(&p_msg->u.new_req.length));
            p_ms_export = MSCPP::MS_EXPORT::GetInstance();

            /* save request info for later use */
            i = p_ms_export->GetConnectionData(p_msg->h_media_connection);
            if (i != -1) /* got a valid connection */
            {
                XI64Set(&(p_ms_export->ConnectionsData[i].last_client_req.offset), 
			&(p_msg->u.new_req.offset));
                XI64Set(&(p_ms_export->ConnectionsData[i].last_client_req.length), 
			&(p_msg->u.new_req.length));

                p_ms_export->ConnectionsData[i].last_client_req.length_infinite = 
		    p_msg->u.new_req.length_infinite;
		p_ms_export->ConnectionsData[i].last_client_req.is_range_valid  = 
		    p_msg->u.new_req.is_range_valid;

		
		if (XTRUE == p_msg->u.new_req.is_url_valid)
		{
		    bool url_was_copied = MSUTILS::SafeStringCopy(p_ms_export->ConnectionsData[i].
								     last_client_req.url,
								     p_msg->u.new_req.p_url,
								     SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE + 1);
		    if (url_was_copied)
		    {
			p_ms_export->ConnectionsData[i].last_client_req.is_url_valid = XTRUE; 			
		    }
		    else
		    {
			p_ms_export->ConnectionsData[i].last_client_req.is_url_valid = XFALSE; 
			MS_ASSERT_ZERO("Ilegal url length");
		    }
		}
		else
		{
			p_ms_export->ConnectionsData[i].last_client_req.is_url_valid = XFALSE; 
		}

		/* call the cb */
		p_msg->u.new_req.new_req_cb(p_msg->h_media_connection,
					    p_ms_export->ConnectionsData[i].last_client_req,
					    p_msg->u.new_req.status);		
            }

#endif
            break;

        case E_MS_EXPORT_MSG_TYPE_WRITE_DONE:
            XDEBUG_TRACE1_2("-MS_EXPORT_API- call the write-done callback on h_media = %d,"
                    " write-status = %s",
                    p_msg->h_media_connection,
                    MsExportStatusToString(p_msg->u.write_done.write_status));

            /* call the cb */
            p_msg->u.write_done.write_done_cb(p_msg->h_media_connection,
                    p_msg->u.write_done.write_status);
            break;

        case E_MS_EXPORT_MSG_TYPE_READ_WRITE_DONE:
            XDEBUG_TRACE1_2("-MS_EXPORT_API- call the read-write-done callback on h_media = %d,"
                    " read-write-status = %s",
                    p_msg->h_media_connection,
                    MsExportStatusToString(p_msg->u.read_write_done.read_write_status));

            /* call the cb */
            p_msg->u.read_write_done.read_write_done_cb(p_msg->h_media_connection,
                    p_msg->u.read_write_done.read_write_status);
            break;
        case E_MS_EXPORT_MSG_TYPE_WRITE_NULL_DONE:
            XDEBUG_TRACE1_2("-MS_EXPORT_API- call the write_null-done callback on h_media = %d,"
                    " write-status = %s",
                    p_msg->h_media_connection,
                    MsExportStatusToString(p_msg->u.write_null_done.write_null_status));

            /* call the cb */
            p_msg->u.write_null_done.write_null_done_cb(p_msg->h_media_connection,
                    p_msg->u.write_null_done.write_null_status);
            break;
#ifdef MS_STREAM_IMPORT_FUSION
        case E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE_DONE:
            g_import_resources_allocation_callback(p_msg->u.import_read_done.status, p_msg->h_media_connection);
            g_import_resources_allocation_callback = (MS_IMPORT_RESOURCES_CALLBACK_FUNC)XNULL;
            break;

        case E_MS_EXPORT_MSG_TYPE_IMPORT_READ_DONE:
            XDEBUG_TRACE1_4("-MS_EXPORT_API- call the import-listener on h_media = %d,"
                            " status = %s, p_buf=0x%x, actual_length=%d",
                            p_msg->h_media_connection,
                            MsExportStatusToString(p_msg->u.import_read_done.status),
                            p_msg->u.import_read_done.p_dest_buf,
                            p_msg->u.import_read_done.actual_len);

            data.status = p_msg->u.import_read_done.status;
            XI64Set(&(data.length), &(p_msg->u.import_read_done.actual_len));
            data.p_user_buff = p_msg->u.import_read_done.p_dest_buf;
            /* call the cb */
            g_import_listener(p_msg->u.import_read_done.p_user_data, data);
            break;
        case E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE_DONE:
            g_import_release_resources_callback(p_msg->u.import_read_done.status, p_msg->h_media_connection);
            g_import_release_resources_callback = (MS_IMPORT_RESOURCES_CALLBACK_FUNC)XNULL;
            break;
#else
        case E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE_DONE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_READ_DONE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE_DONE:
#endif
        case E_MS_EXPORT_MSG_TYPE_HTTP_NEW_CONN:
        case E_MS_EXPORT_MSG_TYPE_WAIT_REQ:
        case E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT:
        case E_MS_EXPORT_MSG_TYPE_WRITE:
        case E_MS_EXPORT_MSG_TYPE_WRITE_NULL:
        case E_MS_EXPORT_MSG_TYPE_READ_WRITE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_READ:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE:
        case E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT_MSM_LISTENER:
        case E_MS_EXPORT_MSG_TYPE_INVALID:
        case E_MS_EXPORT_MSG_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid request");
            break;
    }
}

/** 
 * @brief This function runs on the event_mgr callback, and passes user
  requests down to the items.
 * 
 * @param nfy_data data specific for each request
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
void MS_EXPORT::ExportAPIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::ExportAPIEventMgrCallback");
    MS_EXPORT_MESSAGE  *p_msg = (MS_EXPORT_MESSAGE*)XNULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
            sizeof(MS_EXPORT_MESSAGE));

    p_msg = (MS_EXPORT_MESSAGE*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_msg->type >= E_MS_EXPORT_MSG_TYPE_INVALID) &&
            (p_msg->type <= E_MS_EXPORT_MSG_TYPE_LAST));

    switch (p_msg->type)
    {
#ifdef MS_STREAM_EXPORT_FUSION
        case E_MS_EXPORT_MSG_TYPE_HTTP_NEW_CONN:
            HandleNewConn(p_msg->u.new_conn);
            break;
        case E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT:
            HandleReqStatus(p_msg->h_media_connection,
                    p_msg->u.req_status);
            break;
        case E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT_MSM_LISTENER:
            HandleReqStatusMSMListener(p_msg->u.req_status_msm_listener);
            break;
        case E_MS_EXPORT_MSG_TYPE_WRITE:
            HandleWrite(p_msg->h_media_connection,
                    p_msg->u.write_info);
            break;
        case E_MS_EXPORT_MSG_TYPE_WRITE_NULL:
            HandleWriteNull(p_msg->h_media_connection,
                    p_msg->u.write_null);
            break;
        case E_MS_EXPORT_MSG_TYPE_READ_WRITE:
            HandleReadWrite(p_msg->h_media_connection,
                    p_msg->u.read_write);
            break;
        case E_MS_EXPORT_MSG_TYPE_WAIT_REQ:
            HandleWait(p_msg->h_media_connection,
                    p_msg->u.wait_req);
            break;
#else
        case E_MS_EXPORT_MSG_TYPE_HTTP_NEW_CONN:
        case E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT_MSM_LISTENER:
        case E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT:
        case E_MS_EXPORT_MSG_TYPE_WRITE:
        case E_MS_EXPORT_MSG_TYPE_WRITE_NULL:
        case E_MS_EXPORT_MSG_TYPE_READ_WRITE:
        case E_MS_EXPORT_MSG_TYPE_WAIT_REQ:
            MS_ASSERT_ZERO("shouldn't reach here, message should be switched to frontend thread");
            break;

#endif		

#ifdef MS_STREAM_IMPORT_FUSION

        case E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE:
            /* Open a new connection in Net_Mgr, without notifying VRM at the end */
            /* If open the net entry failed then bail out */
            HandleImportAllocateResources(
                p_msg->h_media_connection,
                p_msg->u.import_allocate);
            break;


        case E_MS_EXPORT_MSG_TYPE_IMPORT_READ:
            HandleImportRead(p_msg->h_media_connection,
			     p_msg->u.import_read);
            break;
        case E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE:
            HandleImportReleaseResources(
                p_msg->h_media_connection,
                p_msg->u.import_release);
            break;
#else
        case E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_READ:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE:
            MS_ASSERT_ZERO("shouldn't reach here, message should be switched to frontend thread");
            break;
#endif
        case E_MS_EXPORT_MSG_TYPE_NEW_REQ:
        case E_MS_EXPORT_MSG_TYPE_WRITE_DONE:
        case E_MS_EXPORT_MSG_TYPE_READ_WRITE_DONE:
        case E_MS_EXPORT_MSG_TYPE_WRITE_NULL_DONE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE_DONE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_READ_DONE:
        case E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE_DONE:
            MS_ASSERT_ZERO("shouldn't reach here, message should be switched to frontend thread");
            break;
        case E_MS_EXPORT_MSG_TYPE_INVALID:
        case E_MS_EXPORT_MSG_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid request");
            break;
    }
}

MS_EXPORT_STATUS MS_EXPORT::MsStatusToMsExportStatus(
        _in_  MS_STATUS         ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsStatusToMsExportStatus");

    switch(ms_status)
    {
        case MS_STATUS_OK:
            return MS_EXPORT_STATUS_OK;
        case MS_STATUS_NETWORK_PARTIAL:
            return MS_EXPORT_STATUS_OK_PARTIAL;
        case MS_STATUS_FILE_ERROR:
            return MS_EXPORT_STATUS_ERROR_IO;
        case MS_STATUS_ERROR:
            return MS_EXPORT_STATUS_ERROR;
        case MS_STATUS_POSITION_OUT_OF_BOUNDS:
            return MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES;
        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
            return MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER;
        case MS_STATUS_NETWORK_TIMED_OUT:
            return MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT;
        case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
            return MS_EXPORT_STATUS_ERROR_BAD_REQUEST;
        case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
            return MS_EXPORT_STATUS_ERROR_UNAUTHORIZED;
        case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
            return MS_EXPORT_STATUS_ERROR_FORBIDDEN;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
            return MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_RESTRICTED;
        case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
            return MS_EXPORT_STATUS_ERROR_RESOURCE_CONFLICT;
        case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
            return MS_EXPORT_STATUS_ERROR_PROXIMITY_CHECK_FAILED;
        case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
            return MS_EXPORT_STATUS_ERROR_AUTHENTICATION_FAILED;
        case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
            return MS_EXPORT_STATUS_ERROR_SERVER_ENTITLEMENT_FAILED;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
            return MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_DISABLED;
        case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
            return MS_EXPORT_STATUS_ERROR_REQUESTED_RANGE_NOT_SATISFIABLE;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
            return MS_EXPORT_STATUS_ERROR_NOT_FOUND;
        case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
            return MS_EXPORT_STATUS_ERROR_METHOD_NOT_ALLOWED;
        case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
            return MS_EXPORT_STATUS_ERROR_NOT_ACCEPTABLE;
        case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
            return MS_EXPORT_STATUS_ERROR_PROXY_AUTHENTICATION_REQUIRED;
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
            return MS_EXPORT_STATUS_ERROR_REQUEST_TIMEOUT;
        case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
            return MS_EXPORT_STATUS_ERROR_CONFLICT;
        case MS_STATUS_NETWORK_IP_ERR_GONE:
            return MS_EXPORT_STATUS_ERROR_GONE;
        case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
            return MS_EXPORT_STATUS_ERROR_LENGTH_REQUIRED;
        case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
            return MS_EXPORT_STATUS_ERROR_PRECONDITION_FAILED;
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
            return MS_EXPORT_STATUS_ERROR_REQUEST_ENTITY_TOO_LARGE;
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
            return MS_EXPORT_STATUS_ERROR_REQUEST_URI_TOO_LONG;
        case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
            return MS_EXPORT_STATUS_ERROR_UNSUPPORTED_MEDIA_TYPE;
        case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
            return MS_EXPORT_STATUS_ERROR_EXPECTATION_FAILED;
        case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
            return MS_EXPORT_STATUS_ERROR_INTERNAL_SERVER_ERROR;
        case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
            return MS_EXPORT_STATUS_ERROR_NOT_IMPLEMENTED;
        case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
            return MS_EXPORT_STATUS_ERROR_BAD_GATEWAY;
        case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
            return MS_EXPORT_STATUS_ERROR_SERVICE_UNAVAILABLE;
        case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
            return MS_EXPORT_STATUS_ERROR_GATEWAY_TIMEOUT;
        case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
            return MS_EXPORT_STATUS_ERROR_ERROR_VERSION_NOT_SUPPORTED;
        case MS_STATUS_NETWORK_SOCKET_ERROR:
            return MS_EXPORT_STATUS_ERROR_SOCKET_ERROR;
        default:
            XDEBUG_TRACE1_1("MS_STATUS is %s, converting to general MS_EXPORT_STATUS_ERROR", MS_COMMON::StatusToString(ms_status));
            return MS_EXPORT_STATUS_ERROR;
    }
}

#ifdef MS_STREAM_EXPORT_FUSION
MS_STATUS MS_EXPORT::MsExportStatusToMsStatus(
        _in_ MS_EXPORT_STATUS  status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_EXPORT::MsExportStatusToMsStatus");

    switch(status)
    {
        case MS_EXPORT_STATUS_OK:
            return MS_STATUS_OK;
        case MS_EXPORT_STATUS_OK_PARTIAL:
            return MS_STATUS_NETWORK_PARTIAL;
        case MS_EXPORT_STATUS_ERROR_IO:
            return MS_STATUS_FILE_ERROR;
        case MS_EXPORT_STATUS_ERROR:
            return MS_STATUS_ERROR;
        case MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES:
            return MS_STATUS_POSITION_OUT_OF_BOUNDS;
        case MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER:
            return MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
        case MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT:
            return MS_STATUS_NETWORK_TIMED_OUT;
        case MS_EXPORT_STATUS_ERROR_BAD_REQUEST:
            return MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
        case MS_EXPORT_STATUS_ERROR_UNAUTHORIZED:
            return MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
        case MS_EXPORT_STATUS_ERROR_FORBIDDEN:
            return MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
        case MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_RESTRICTED:
            return MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED;
        case MS_EXPORT_STATUS_ERROR_RESOURCE_CONFLICT:
            return MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT;
        case MS_EXPORT_STATUS_ERROR_PROXIMITY_CHECK_FAILED:
            return MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED;
        case MS_EXPORT_STATUS_ERROR_AUTHENTICATION_FAILED:
            return MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED;
        case MS_EXPORT_STATUS_ERROR_SERVER_ENTITLEMENT_FAILED:
            return MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED;
        case MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_DISABLED:
            return MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED;
        case MS_EXPORT_STATUS_ERROR_REQUESTED_RANGE_NOT_SATISFIABLE:
            return MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE;
        case MS_EXPORT_STATUS_ERROR_NOT_FOUND:
            return MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
        case MS_EXPORT_STATUS_ERROR_METHOD_NOT_ALLOWED:
            return MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED;
        case MS_EXPORT_STATUS_ERROR_NOT_ACCEPTABLE:
            return MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE;
        case MS_EXPORT_STATUS_ERROR_PROXY_AUTHENTICATION_REQUIRED:
            return MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED;
        case MS_EXPORT_STATUS_ERROR_REQUEST_TIMEOUT:
            return MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT;
        case MS_EXPORT_STATUS_ERROR_CONFLICT:
            return MS_STATUS_NETWORK_IP_ERR_CONFLICT;
        case MS_EXPORT_STATUS_ERROR_GONE:
            return MS_STATUS_NETWORK_IP_ERR_GONE;
        case MS_EXPORT_STATUS_ERROR_LENGTH_REQUIRED:
            return MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED;
        case MS_EXPORT_STATUS_ERROR_PRECONDITION_FAILED:
            return MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED;
        case MS_EXPORT_STATUS_ERROR_REQUEST_ENTITY_TOO_LARGE:
            return MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE;
        case MS_EXPORT_STATUS_ERROR_REQUEST_URI_TOO_LONG:
            return MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG;
        case MS_EXPORT_STATUS_ERROR_UNSUPPORTED_MEDIA_TYPE:
            return MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE;
        case MS_EXPORT_STATUS_ERROR_EXPECTATION_FAILED:
            return MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED;
        case MS_EXPORT_STATUS_ERROR_INTERNAL_SERVER_ERROR:
            return MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
        case MS_EXPORT_STATUS_ERROR_NOT_IMPLEMENTED:
            return MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED;
        case MS_EXPORT_STATUS_ERROR_BAD_GATEWAY:
            return MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY;
        case MS_EXPORT_STATUS_ERROR_SERVICE_UNAVAILABLE:
            return MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
        case MS_EXPORT_STATUS_ERROR_GATEWAY_TIMEOUT:
            return MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT;
        case MS_EXPORT_STATUS_ERROR_ERROR_VERSION_NOT_SUPPORTED:
            return MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED;
        case MS_EXPORT_STATUS_ERROR_SOCKET_ERROR:
            return MS_STATUS_NETWORK_SOCKET_ERROR;
        case MS_EXPORT_STATUS_ERROR_COULDNT_CONNECT:
        case MS_EXPORT_STATUS_INVALID:
        case MS_EXPORT_STATUS_LAST:
            MS_ASSERT_ZERO("Invalid MS_EXPORT_STATUS");
            return MS_STATUS_ERROR;
    }
    return MS_STATUS_ERROR;
}

#endif
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

const char* MS_EXPORT::MsExportStatusToString(_in_ MS_EXPORT_STATUS ms_export_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsExportStatusToString");
    switch(ms_export_status)
    {
        case MS_EXPORT_STATUS_OK:
            return "MS_EXPORT_STATUS_OK";
        case MS_EXPORT_STATUS_OK_PARTIAL:
            return "MS_EXPORT_STATUS_OK_PARTIAL";
        case MS_EXPORT_STATUS_ERROR_IO:
            return "MS_EXPORT_STATUS_ERROR_IO";
        case MS_EXPORT_STATUS_ERROR:
            return "MS_EXPORT_STATUS_ERROR";
        case MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES:
            return "MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES";
        case MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER:
            return "MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER";
        case MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT:
            return "MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT";
        case MS_EXPORT_STATUS_ERROR_BAD_REQUEST:
            return "MS_EXPORT_STATUS_ERROR_BAD_REQUEST";
        case MS_EXPORT_STATUS_ERROR_UNAUTHORIZED:
            return "MS_EXPORT_STATUS_ERROR_UNAUTHORIZED";
        case MS_EXPORT_STATUS_ERROR_FORBIDDEN:
            return "MS_EXPORT_STATUS_ERROR_FORBIDDEN";
        case MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_RESTRICTED:
            return "MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_RESTRICTED";
        case MS_EXPORT_STATUS_ERROR_RESOURCE_CONFLICT:
            return "MS_EXPORT_STATUS_ERROR_RESOURCE_CONFLICT";
        case MS_EXPORT_STATUS_ERROR_PROXIMITY_CHECK_FAILED:
            return "MS_EXPORT_STATUS_ERROR_PROXIMITY_CHECK_FAILED";
        case MS_EXPORT_STATUS_ERROR_AUTHENTICATION_FAILED:
            return "MS_EXPORT_STATUS_ERROR_AUTHENTICATION_FAILED";
        case MS_EXPORT_STATUS_ERROR_SERVER_ENTITLEMENT_FAILED:
            return "MS_EXPORT_STATUS_ERROR_SERVER_ENTITLEMENT_FAILED";
        case MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_DISABLED:
            return "MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_DISABLED";
        case MS_EXPORT_STATUS_ERROR_REQUESTED_RANGE_NOT_SATISFIABLE:
            return "MS_EXPORT_STATUS_ERROR_REQUESTED_RANGE_NOT_SATISFIABLE";
        case MS_EXPORT_STATUS_ERROR_NOT_FOUND:
            return "MS_EXPORT_STATUS_ERROR_NOT_FOUND";
        case MS_EXPORT_STATUS_ERROR_METHOD_NOT_ALLOWED:
            return "MS_EXPORT_STATUS_ERROR_METHOD_NOT_ALLOWED";
        case MS_EXPORT_STATUS_ERROR_NOT_ACCEPTABLE:
            return "MS_EXPORT_STATUS_ERROR_NOT_ACCEPTABLE";
        case MS_EXPORT_STATUS_ERROR_PROXY_AUTHENTICATION_REQUIRED:
            return "MS_EXPORT_STATUS_ERROR_PROXY_AUTHENTICATION_REQUIRED";
        case MS_EXPORT_STATUS_ERROR_REQUEST_TIMEOUT:
            return "MS_EXPORT_STATUS_ERROR_REQUEST_TIMEOUT";
        case MS_EXPORT_STATUS_ERROR_CONFLICT:
            return "MS_EXPORT_STATUS_ERROR_CONFLICT";
        case MS_EXPORT_STATUS_ERROR_GONE:
            return "MS_EXPORT_STATUS_ERROR_GONE";
        case MS_EXPORT_STATUS_ERROR_LENGTH_REQUIRED:
            return "MS_EXPORT_STATUS_ERROR_LENGTH_REQUIRED";
        case MS_EXPORT_STATUS_ERROR_PRECONDITION_FAILED:
            return "MS_EXPORT_STATUS_ERROR_PRECONDITION_FAILED";
        case MS_EXPORT_STATUS_ERROR_REQUEST_ENTITY_TOO_LARGE:
            return "MS_EXPORT_STATUS_ERROR_REQUEST_ENTITY_TOO_LARGE";
        case MS_EXPORT_STATUS_ERROR_REQUEST_URI_TOO_LONG:
            return "MS_EXPORT_STATUS_ERROR_REQUEST_URI_TOO_LONG";
        case MS_EXPORT_STATUS_ERROR_UNSUPPORTED_MEDIA_TYPE:
            return "MS_EXPORT_STATUS_ERROR_UNSUPPORTED_MEDIA_TYPE";
        case MS_EXPORT_STATUS_ERROR_EXPECTATION_FAILED:
            return "MS_EXPORT_STATUS_ERROR_EXPECTATION_FAILED";
        case MS_EXPORT_STATUS_ERROR_INTERNAL_SERVER_ERROR:
            return "MS_EXPORT_STATUS_ERROR_INTERNAL_SERVER_ERROR";
        case MS_EXPORT_STATUS_ERROR_NOT_IMPLEMENTED:
            return "MS_EXPORT_STATUS_ERROR_NOT_IMPLEMENTED";
        case MS_EXPORT_STATUS_ERROR_BAD_GATEWAY:
            return "MS_EXPORT_STATUS_ERROR_BAD_GATEWAY";
        case MS_EXPORT_STATUS_ERROR_SERVICE_UNAVAILABLE:
            return "MS_EXPORT_STATUS_ERROR_SERVICE_UNAVAILABLE";
        case MS_EXPORT_STATUS_ERROR_GATEWAY_TIMEOUT:
            return "MS_EXPORT_STATUS_ERROR_GATEWAY_TIMEOUT";
        case MS_EXPORT_STATUS_ERROR_ERROR_VERSION_NOT_SUPPORTED:
            return "MS_EXPORT_STATUS_ERROR_ERROR_VERSION_NOT_SUPPORTED";
        case MS_EXPORT_STATUS_ERROR_SOCKET_ERROR:
            return "MS_EXPORT_STATUS_ERROR_SOCKET_ERROR";
        case MS_EXPORT_STATUS_ERROR_COULDNT_CONNECT:
            return "MS_EXPORT_STATUS_ERROR_COULDNT_CONNECT";
        case MS_EXPORT_STATUS_INVALID:
            return "MS_EXPORT_STATUS_INVALID";
        case MS_EXPORT_STATUS_LAST:
            return "MS_EXPORT_STATUS_LAST";
    }
    MS_ASSERT_ZERO("Invalid MS_EXPORT_STATUS to print");
    return "Illegal MS_EXPORT_STATUS";
}

#ifdef MS_STREAM_EXPORT_FUSION
const char* MS_EXPORT::MsExportReadStatusToString(_in_ MS_EXPORT_READ_STATUS read_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsExportReadStatusToString");
    switch(read_status)
    {
        case MS_EXPORT_READ_STATUS_INVALID:
            return "MS_EXPORT_READ_STATUS_INVALID";
        case MS_EXPORT_READ_STATUS_OK:
            return "MS_EXPORT_READ_STATUS_OK";
        case MS_EXPORT_READ_STATUS_CONTINUE:
            return "MS_EXPORT_READ_STATUS_CONTINUE";
        case MS_EXPORT_READ_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES:
            return "MS_EXPORT_READ_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES";
        case MS_EXPORT_READ_STATUS_ERROR:
            return "MS_EXPORT_READ_STATUS_ERROR";
        case MS_EXPORT_READ_STATUS_ERROR_IO:
            return "MS_EXPORT_READ_STATUS_ERROR_IO";
        case MS_EXPORT_READ_STATUS_LAST:
            return "MS_EXPORT_READ_STATUS_LAST";
    }
    MS_ASSERT_ZERO("Invalid MS_EXPORT_READ_STATUS to print");
    return "Illegal MS_EXPORT_READ_STATUS";
}
#endif
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

