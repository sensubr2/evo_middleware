/***************************************************************************** \
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: MediaStreamer's interface for the server-side functionality
  in Fusion-Shared-Planner project.
  In Shared-Planner: The server and the client communicates by HTTP protocol. The client requests range of bytes,
  relative to some NFF file. This interface enables the server to send the required data to the client,
  in 2 ways:
  1. MDI/MFS data - the data is provided by outer component to MS, and MS sends it to the client.
  2. Content data - MS gets the required range, reads the data from the disk and sends it to the client.
\*****************************************************************************/

#ifndef MS_EXPORT_IMP_HPP_
#define MS_EXPORT_IMP_HPP_

/***************************************************************************** \
  \Include files
\*****************************************************************************/
#include "item.hpp"
#include "filter.hpp"
#include "net_manager.hpp"

#ifdef __cplusplus
extern "C" 
{
#endif
#include "frontend_server.h"

#ifdef MS_STREAM_EXPORT_FUSION
#include "mcm_mediaconn.h"
#include "xi64_conversion.h"
#else  /* non fusion project */
#include "ms_port.h" /* for uint32_t */
#endif
#include "ms_export.h"
#ifdef __cplusplus
}
#endif

/***************************************************************************** \
  \Definitions
\*****************************************************************************/
#define MS_EXPORT_MAX_HTTP_RANGE_STR 64


#define MS_EXPORT_MAX_CONNECTION 10 /* used before we read the config value of number of ms_export connection. */
using namespace MSCPP;

#ifdef __cplusplus
namespace MSCPP 
{
#endif
    
    typedef enum _MS_EXPORT_READ_STATUS
    {
	MS_EXPORT_READ_STATUS_INVALID = 0,          /*!< @brief invalid value (don't use it) */
	
	MS_EXPORT_READ_STATUS_OK,           /*!< @brief All the available data has been provided */
	MS_EXPORT_READ_STATUS_CONTINUE,     /*!< @brief All the available data has been provided */
	MS_EXPORT_READ_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES, /*!< @brief Requested read range crosses the exported file range, data was provided only until the end of the exported file */
	MS_EXPORT_READ_STATUS_ERROR,        /*!< @brief Data cannot be provided due to error */
	MS_EXPORT_READ_STATUS_ERROR_IO,     /*!< @brief Data cannot be provided due to I/O error */
	
	MS_EXPORT_READ_STATUS_LAST          /*!< @brief Last value (don't use it)*/
    } MS_EXPORT_READ_STATUS;
    
    
/********* MS internal function (implemented by buf_dest filter) ******************/
    
/**
 * @brief  cb from the chain to ms_export to notify read is done
 * @pre
 *
 * @param p_item item matching the connection that was handled
 * @param buf_ptr1 pointer to the data, can read from this pointer buf_length1 bytes.
 * @param buf_length1 Number of bytes can be read from buf_ptr1 pointer.
 * @param buf_ptr2 pointer to continued data, can read from this pointer buf_length2 bytes.
 * @param buf_length2 Number of bytes can be read from buf_ptr2 pointer.
 * @param buf_id MS buffer ID.
 * @param ms_export_read_status Result of the request
 *
 * @temporal synchronous, immediate
 * @sa
 */
    typedef void (*MS_EXPORT_READ_DONE) (
	ITEM   			*p_item,
	char                	*buf_ptr1,
	MS_EXPORT_LENGTH     	 buf_length1,
	char                	*buf_ptr2,
	MS_EXPORT_LENGTH     	 buf_length2,
	uint32_t  	                 buf_id,
	MS_EXPORT_READ_STATUS  	 ms_export_read_status);
    
    
/**
 * @brief function into the chain to read to start reading
 * @pre
 *
 * @param p_filter filter to handle the read opration
 * @param offset The offset in the exported recording file to read from.
 * @param amount The amount of bytes to read.
 * @param cb_func ms_export cb to call when the read action is completed.
 *
 * @temporal synchronous, immediate
 * @sa
 */
    typedef void (*MS_EXPORT_READ_FUNC)(
	MS_FILTER  		*p_filter,
	MS_EXPORT_OFFSET     offset,
	MS_EXPORT_LENGTH     amount,
	MS_EXPORT_READ_DONE  cb_func);
    
    
    typedef void (*MS_EXPORT_READ_NULL_PACKETS_FUNC)(
	MS_FILTER       *p_filter,
	MS_EXPORT_LENGTH     amount,
	MS_EXPORT_READ_DONE  cb_func);
    

/**
 * @brief function into the chain to ask the filter to release buffer
 * @pre
 *
 * @param p_filter filter to handle the release buffer
 * @param buf_id buffer id to release
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
    typedef void (*MS_EXPORT_RELEASE_BUFFER_FUNC)(
	MS_FILTER  		*p_filter,
	uint32_t             buf_id);



/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
    class MS_EXPORT
    {
    private:
	
/* wrapper for the client request - sent to the reactor thread */
	enum MS_EXPORT_MESSAGE_TYPE
	{
	    E_MS_EXPORT_MSG_TYPE_INVALID,
	    E_MS_EXPORT_MSG_TYPE_HTTP_NEW_CONN,
	    E_MS_EXPORT_MSG_TYPE_WAIT_REQ,
	    E_MS_EXPORT_MSG_TYPE_NEW_REQ,
	    E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT,
	    E_MS_EXPORT_MSG_TYPE_NFY_REQ_STAT_MSM_LISTENER,
	    E_MS_EXPORT_MSG_TYPE_WRITE,
	    E_MS_EXPORT_MSG_TYPE_WRITE_NULL,
	    E_MS_EXPORT_MSG_TYPE_READ_WRITE,
	    E_MS_EXPORT_MSG_TYPE_WRITE_DONE,
	    E_MS_EXPORT_MSG_TYPE_WRITE_NULL_DONE,
	    E_MS_EXPORT_MSG_TYPE_READ_WRITE_DONE,
	    E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE,
	    E_MS_EXPORT_MSG_TYPE_IMPORT_ALLOCATE_DONE,
	    E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE,
	    E_MS_EXPORT_MSG_TYPE_IMPORT_RELEASE_DONE,
 	    E_MS_EXPORT_MSG_TYPE_IMPORT_READ,
	    E_MS_EXPORT_MSG_TYPE_IMPORT_READ_DONE,
	    E_MS_EXPORT_MSG_TYPE_LAST
	};
	
	struct MS_EXPORT_MESSAGE_HTTP_NEW_CONN
	{
	    int     socket_fd;
#ifdef MS_STREAM_EXPORT_FUSION
	    HTTPSERVER_API_Connection_t conn;
#endif
	    XULONG  cm_connection_id;
	    char    range_req_str[MS_EXPORT_MAX_HTTP_RANGE_STR + 1];
	};
	
	struct MS_EXPORT_MESSAGE_WAIT_REQ
	{
	    MS_EXPORT_NEW_REQUEST_CB  new_req_cb;
	};
	
	struct MS_EXPORT_MESSAGE_NEW_REQ
	{
	    MS_EXPORT_OFFSET      		offset;
	    MS_EXPORT_LENGTH      		length;
	    XBOOL                       length_infinite;
	    XBOOL                               is_range_valid; 
	    char*                               p_url ; 
	    XBOOL                               is_url_valid; 
	    MS_EXPORT_STATUS            status;
	    MS_EXPORT_NEW_REQUEST_CB    new_req_cb;
	};
	
	struct MS_EXPORT_MESSAGE_REQ_STATUS
	{
	    MS_EXPORT_OFFSET      		offset;
	    MS_EXPORT_LENGTH      		length;    
	    MS_EXPORT_REQUEST_STATUS            req_status;
	    MS_EXPORT_WRITE_COMPLETE_CB write_done_cb;
	};
	
	
	struct MS_EXPORT_MESSAGE_WRITE
	{
	    char                       *p_buf;
	    MS_EXPORT_LENGTH            num_bytes;
	    char                       *p_buf_aux;
	    MS_EXPORT_LENGTH            num_bytes_aux;
	    MS_EXPORT_WRITE_COMPLETE_CB write_done_cb;
	};
	
	struct MS_EXPORT_MESSAGE_WRITE_NULL
	{
	    MS_EXPORT_LENGTH            null_length;
	    MS_EXPORT_WRITE_COMPLETE_CB write_null_done_cb;
	};
	
	
	struct MS_EXPORT_MESSAGE_READ_WRITE
	{
	    MS_EXPORT_OFFSET      		offset;
	    MS_EXPORT_LENGTH      		length;    
	    MS_EXPORT_READ_WRITE_COMPLETE_CB    read_write_done_cb;
	};
	
	struct MS_EXPORT_MESSAGE_WRITE_DONE
	{
	    MS_EXPORT_STATUS             write_status;
	    MS_EXPORT_WRITE_COMPLETE_CB  write_done_cb;
	};
	
	
	struct MS_EXPORT_MESSAGE_WRITE_NULL_DONE
	{
	    MS_EXPORT_STATUS             write_null_status;
	    MS_EXPORT_WRITE_COMPLETE_CB  write_null_done_cb;
	};
	
	
	struct MS_EXPORT_MESSAGE_READ_WRITE_DONE
	{
	    MS_EXPORT_STATUS             read_write_status;
	    MS_EXPORT_WRITE_COMPLETE_CB  read_write_done_cb;
	};


	typedef struct _MS_EXPORT_MESSAGE_IMPORT_ALLOCATE
	{
	    MS_EXPORT_CONN                    h_media_connection;
	    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func;
	    void*                               p_user_data;
	} MS_EXPORT_MESSAGE_IMPORT_ALLOCATE;
	
	typedef struct _MS_EXPORT_MESSAGE_IMPORT_ALLOCATE_DONE
	{
	    MS_EXPORT_STATUS              status;
	} MS_EXPORT_MESSAGE_IMPORT_ALLOCATE_DONE;
	
	typedef struct _MS_EXPORT_MESSAGE_IMPORT_RELEASE
	{
	    MS_EXPORT_CONN                    h_media_connection;
	    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func;
	} MS_EXPORT_MESSAGE_IMPORT_RELEASE;
	
	typedef struct _MS_EXPORT_MESSAGE_IMPORT_RELEASE_DONE
	{
	    MS_EXPORT_STATUS              status;
	    void*                         p_user_data;
	} MS_EXPORT_MESSAGE_IMPORT_RELEASE_DONE;
	
	
	struct MS_EXPORT_MESSAGE_IMPORT_READ
	{
	    char*                               p_dest_buf;    
	    MS_EXPORT_OFFSET      		offset;
	    MS_EXPORT_LENGTH      		length;    
	    void*                               p_user_data;
	};
	
	struct MS_EXPORT_MESSAGE_IMPORT_READ_DONE
	{
	    MS_EXPORT_STATUS              status;
	    char*                               p_dest_buf;    
	    MS_EXPORT_LENGTH      		actual_len;    
	    void*                               p_user_data;
	};
	
	struct MS_EXPORT_MESSAGE_REQ_STATUS_MSM_LISTENER
	{
	    SYSTEM_STATUS               req_status;
	    HTTPSERVER_API_Connection_t httpserver_handle;
	    void                        *cookie;
	    
	};
	
	
	struct MS_EXPORT_MESSAGE
	{
	    MS_EXPORT_MESSAGE_TYPE 	type;
	    MS_EXPORT_CONN 		    h_media_connection;
	    union
	    {
		MS_EXPORT_MESSAGE_HTTP_NEW_CONN         new_conn;
		MS_EXPORT_MESSAGE_WAIT_REQ              wait_req;
		MS_EXPORT_MESSAGE_NEW_REQ               new_req;
		MS_EXPORT_MESSAGE_REQ_STATUS            req_status;
		MS_EXPORT_MESSAGE_REQ_STATUS_MSM_LISTENER   req_status_msm_listener;
		MS_EXPORT_MESSAGE_WRITE                 write_info;
		MS_EXPORT_MESSAGE_WRITE_NULL            write_null;
		MS_EXPORT_MESSAGE_READ_WRITE		    read_write;
		MS_EXPORT_MESSAGE_WRITE_DONE            write_done;
		MS_EXPORT_MESSAGE_READ_WRITE_DONE       read_write_done;
		MS_EXPORT_MESSAGE_WRITE_NULL_DONE       write_null_done;
		MS_EXPORT_MESSAGE_IMPORT_ALLOCATE       import_allocate;
		MS_EXPORT_MESSAGE_IMPORT_ALLOCATE_DONE  import_allocate_done;
		MS_EXPORT_MESSAGE_IMPORT_READ           import_read;
		MS_EXPORT_MESSAGE_IMPORT_READ_DONE      import_read_done;
		MS_EXPORT_MESSAGE_IMPORT_RELEASE        import_release;
		MS_EXPORT_MESSAGE_IMPORT_RELEASE_DONE   import_release_done;
 	    } u;
	};
	
	
	
	
    public:
	
	struct MS_EXPORT_CONNECTION_DATA
	{
	    MS_EXPORT_CONN 			            h_media_connection;
	    XBOOL 				                is_valid;
	    MS_FILTER 				            *p_filter;
	    uint32_t                            filter_cur_buf_id;
	    MS_EXPORT_CLIENT_REQUEST            last_client_req;
	    MS_EXPORT_REQUEST                   current_read_req;
	    
	    /* This field will be set to true if the msm_network listener (VRM...) called MSM_NETWORK_NotifiyStatus with status OK.*/
	    XBOOL                               can_wait_for_new_request;
	    MS_EXPORT_NEW_REQUEST_CB            user_req_cb;
	    MS_EXPORT_WRITE_COMPLETE_CB         user_write_done_cb;
	    MS_EXPORT_READ_WRITE_COMPLETE_CB    user_read_write_done_cb;
	    MS_EXPORT_READ_WRITE_COMPLETE_CB    user_write_null_done_cb;
	    MS_EXPORT_READ_FUNC			        read_func;
	    MS_EXPORT_READ_NULL_PACKETS_FUNC    read_null_packets_func;
	    MS_EXPORT_RELEASE_BUFFER_FUNC	    release_buffer_func;
	    TIMER                               client_connection_timer;
	};
	
        /**
	 * @brief initializes the MS_EXPORT module.
	 * @return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
	 */
        static MS_STATUS Init (void);
	
        /**
	 * @brief Terminates the MS_EXPORT module.
	 * @return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
	 */
        static MS_STATUS Term (void);
	
        /**
	 * @brief   The function shall declare on the required memory for this module.
	 *          The function determines the needed amount of memory based on the
	 *          macro MAX_NET_CONNECTION_ENTRIES.
	 *          The function will access MEMORY_MGR to declare.
	 * @return  MS_STATUS upon success, MS_STATUS_ERROR otherwise.
	 * @temporal Synchronous, Immediate
	 */
        static MS_STATUS DeclareMemory(void);


        /**
	 * @brief   The function shall declare on the required memory for this module.
	 *          The function determines the needed amount of memory based on the
	 *          macro MAX_NET_CONNECTION_ENTRIES.
	 *          The function will access MEMORY_MGR to declare.
	 * @return  MS_STATUS upon success, MS_STATUS_ERROR otherwise.
	 * @temporal Synchronous, Immediate
	 */
        static MS_STATUS DeclareMemory_Import(void);

	
        /**
	 * @brief   The function returns a pointer to an instance of the MS_EXPORT class.
	 * Note: the class is defined as a singleton. Therefore, the returned reference is of the same instance.
	 * @return  NET_RESOURCES& an instance of the MS_EXPORT class.
	 * @temporal Synchronous, Immediate
	 */
        static MS_EXPORT *GetInstance(void);
	
	int GetConnectionData(XCONNECTION h_media_connection);
	
	
	MS_STATUS AddConnEntry(
	    MCM_MEDIACONN_HANDLE    h_media_connection,
	    const char             *destination_ip,
	    const char             *source_url);
	
	MS_STATUS ReleaseEntryResources(
	    MCM_MEDIACONN_HANDLE h_media_connection);

	MS_STATUS RemoveConnEntry(
	    MCM_MEDIACONN_HANDLE h_media_connection);
	
	MS_EXPORT_STATUS WaitForRequests(
	    MS_EXPORT_CONN 			h_media_connection,
	    MS_EXPORT_NEW_REQUEST_CB            new_request_cb);
	
	void NotifyRequestStatus(
	    MS_EXPORT_CONN 	 h_media_connection,
	    MS_EXPORT_CLIENT_REQUEST request,
	    MS_EXPORT_REQUEST_STATUS req_status,
	    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb);
	
	MS_EXPORT_STATUS Write(
	    MS_EXPORT_CONN 	        h_media_connection,
	    char                       *p_buf,
	    MS_EXPORT_LENGTH            num_bytes,
	    char                       *p_buf_aux,
	    MS_EXPORT_LENGTH            num_bytes_aux,
	    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb);

	MS_EXPORT_STATUS WriteNullBytes(
	    MS_EXPORT_CONN 	        h_media_connection,
	    MS_EXPORT_LENGTH            null_length,
	    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb);

	MS_EXPORT_STATUS Read_And_Write(
	    MS_EXPORT_CONN 	              h_media_connection,
	    MS_EXPORT_REQUEST                 request,
	    MS_EXPORT_READ_WRITE_COMPLETE_CB  read_write_complete_cb);
	
	void RegisterHandlerFilter(
	    ITEM 				                *p_item,
	    MS_FILTER 				            *p_filter,
	    MS_EXPORT_READ_FUNC 		        read_func,
        MS_EXPORT_READ_NULL_PACKETS_FUNC    read_null_packets_func,
	    MS_EXPORT_RELEASE_BUFFER_FUNC 	    release_buffer_func);

	void UnregisterHandlerFilter(ITEM *p_item);

	static MS_EXPORT_STATUS MS_IMPORT_AllocateResources(
	    MS_EXPORT_CONN                    h_media_connection,
	    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func);
	
	static MS_EXPORT_STATUS MS_IMPORT_DestroyResources(
	    MS_EXPORT_CONN                    h_media_connection,
	    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func);
	
	static MS_EXPORT_STATUS MS_IMPORT_Read(
	    MS_EXPORT_CONN 	    h_media_connection,
	    char                    *p_buf,
	    MS_EXPORT_OFFSET        offset,
	    MS_EXPORT_LENGTH        num_bytes,
	    void*                   p_user_data);
        
	static MS_STATUS MS_IMPORT_RemoveConnEntry(
	    MCM_MEDIACONN_HANDLE h_media_connection);
        
	static MS_EXPORT_STATUS MS_IMPORT_RegisterResponseListener(
            MS_IMPORT_LISTENER listener);
	
	static MS_EXPORT_STATUS MS_IMPORT_UnRegisterResponseListener(
            MS_IMPORT_LISTENER listener);

#ifdef MS_STREAM_EXPORT_FUSION	
	static void NotifyStatus(
	    HTTPSERVER_API_Connection_t conn,
	    void * cookie,
	    SYSTEM_STATUS status);
#endif /* MS_STREAM_EXPORT_FUSION */


	/* public member variables */
	MS_EXPORT_CONNECTION_DATA  ConnectionsData[MS_EXPORT_MAX_CONNECTION];




    
    private:
	MS_EXPORT();
	virtual ~MS_EXPORT(void);
	
	/* private member variables */
	static MS_EXPORT          *m_p_instance;
        static NET_MANAGER        *m_p_net_mgr;
        static MS_IMPORT_LISTENER  g_import_listener;
	static MS_IMPORT_RESOURCES_CALLBACK_FUNC g_import_resources_allocation_callback;
	static MS_IMPORT_RESOURCES_CALLBACK_FUNC g_import_release_resources_callback;
	static XULONG ClientConnectionTimeout;

/***************************************************************************** \
  \Private Functions prototypes
\*****************************************************************************/

/** Called if the server connection (SP) is in running state but not get request received */
	static void ClientConnectionTimerTickCallback(TIMER_EVENT event, void *p_timer_owner);
	
	
/** Get the streaming path from the SYSTEMCOMMON config file */
    static MS_STATUS GetStreamingPath(char *buffer, size_t max_length);

/** Get the server port number from the SYSTEMCOMMON config file */
    static MS_STATUS GetServerPortNumber(uint16_t *port);
    
	
/* switch to Event Mgr thread */
	static void ExportAPIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);
	
/* switch to Frontend thread*/ 
	static void ExportAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data);
	
/* handling api calls on the reactor thread */
	static void HandleNewConn(
	    MS_EXPORT_MESSAGE_HTTP_NEW_CONN  new_conn_msg);
	
	
	static void MS_EXPORT_HttpRequestCallback(
	    HTTPSERVER_API_Connection_t connection,
	    HTTPSERVER_API_CB_STATUS_t cb_status,
	    HTTPSERVER_API_UserData_t user_data);
	
	static void HandleWait(
	    MS_EXPORT_CONN 		h_media_connection,
	    MS_EXPORT_MESSAGE_WAIT_REQ  wait_msg);
	
	static void HandleReqStatus(
	    MS_EXPORT_CONN 		  h_media_connection,
	    MS_EXPORT_MESSAGE_REQ_STATUS  req_status_msg);
	
	static void HandleWrite(
	    MS_EXPORT_CONN 			h_media_connection,
	    MS_EXPORT_MESSAGE_WRITE		write_msg);
	
	static void HandleWriteNull(
	    MS_EXPORT_CONN 			h_media_connection,
	    MS_EXPORT_MESSAGE_WRITE_NULL		write_null_msg);
	
	static void HandleReadWrite(
	    MS_EXPORT_CONN 		 h_media_connection,
	    MS_EXPORT_MESSAGE_READ_WRITE read_write_msg);

	static void HandleImportAllocateResources(
	    MS_EXPORT_CONN                          h_media_connection,
	    MS_EXPORT_MESSAGE_IMPORT_ALLOCATE       import_allocate_msg);

	static void HandleImportRead(
	    MS_EXPORT_CONN 				h_media_connection,
	    MS_EXPORT_MESSAGE_IMPORT_READ		import_read_msg);

	static void HandleImportReleaseResources(
	    MS_EXPORT_CONN                          h_media_connection,
	    MS_EXPORT_MESSAGE_IMPORT_RELEASE        import_release_msg);


	static void ReadDoneCB(
	    ITEM   	 		*p_item,
	    char                	*buf_ptr1,
	    MS_EXPORT_LENGTH     	 buf_length1,
	    char                	*buf_ptr2,
	    MS_EXPORT_LENGTH     	 buf_length2,
	    uint32_t  	                 buf_id,
	    MS_EXPORT_READ_STATUS 	 ms_export_read_status);
	
	static void ReadNullPacketsDoneCB(
	    ITEM            *p_item,
	    char                    *buf_ptr1,
	    MS_EXPORT_LENGTH         buf_length1,
	    char                    *buf_ptr2,
	    MS_EXPORT_LENGTH         buf_length2,
	    uint32_t                     buf_id,
	    MS_EXPORT_READ_STATUS    ms_export_read_status);
	
	static void NetMgrOpenCallback (
	    MS_STATUS   status,
	    void*       p_user_data);
	
	static void NetMgrCloseCallback (
	    MS_STATUS   status,
	    void*       p_user_data);
	
	static void NetMgrNewReqCallback (
	    MS_STATUS status,
	    const XI64  offset,
	    const XI64  length,
	    XBOOL length_infinite,
	    XBOOL       is_range_valid,
	    char*       p_url,
	    XBOOL       is_url_valid, 
	    void*       p_user_data); 
	
	static void NetMgrWriteCallback(
	    _in_ MS_STATUS status,
	    _in_ void * p_user_data);
	
	static void NetMgrWriteNullCallback(
	    _in_ MS_STATUS status,
	    _in_ void * p_user_data);
	
	static void NetMgrReadWriteCallback(
	    _in_ MS_STATUS status,
	    _in_ void * p_user_data);

	static void NetMgrImportOpenConnectionCallback(
	    _in_ MS_STATUS        status,
	    _in_ void*            p_user_data);

	static void NetMgrImportReadCallback(
	    _in_ XCONNECTION      h_media_connection,
	    _in_ MS_STATUS        status,
	    _in_ char*            p_dest_buf,
	    _in_ XI64             actual_len,
	    _in_ XI64             file_size,
	    _in_ void*            p_user_data);

	static void NetMgrImportCloseConnectionCallback(
	    _in_ MS_STATUS        status,
	    _in_ void*            p_user_data);

        
	static void HandleReqStatusMSMListener(
	    _in_ MS_EXPORT_MESSAGE_REQ_STATUS_MSM_LISTENER req_status_msg);

	static void NetMgrResponseErrorCallback(
	    _in_ MS_STATUS status,
	    _in_ void * p_user_data);
	
	static void NetMgrResponseErrorCallbackWithoutEntry(
	    _in_ MS_STATUS status,
	    _in_ void * p_user_data);
	
	
	static MS_EXPORT_STATUS MsStatusToMsExportStatus(
	    MS_STATUS         ms_status);
	
	static  void HttpRequestCallback(
	    HTTPSERVER_API_Connection_t connection,
	    HTTPSERVER_API_CB_STATUS_t cb_status,
	    HTTPSERVER_API_UserData_t user_data);


	static void NetMgrCloseErrorCallback (
	    MS_STATUS   status,
	    void*       p_user_data);

	static MS_STATUS MsExportStatusToMsStatus(
	    _in_ MS_EXPORT_STATUS  status);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	static const char* MsExportStatusToString(_in_ MS_EXPORT_STATUS ms_export_status);
	static const char* MsExportReadStatusToString(_in_ MS_EXPORT_READ_STATUS read_status);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	
	
    };
};
#endif /* _cplusplus_ */

#endif  /* MS_EXPORT_IMP_HPP_ */
