#ifndef NET_MANAGER_H_
#define NET_MANAGER_H_


//#define NET_MANAGER_RECORD_TO_FILE
#include "ms_common.hpp"
#include "event_mgr.hpp"

#ifdef __cplusplus
extern "C"
{
#endif //__cplusplus
#ifdef NET_MANAGER_RECORD_TO_FILE
#include <stdio.h>
#include <pthread.h>
#endif /* NET_MANAGER_RECORD_TO_FILE */

#if defined MS_STREAM_IMPORT_FUSION || defined MS_STREAM_EXPORT_FUSION
#include "httpserver_api.h"
#endif

#ifdef __cplusplus
}
#endif //__cplusplus

#ifdef __cplusplus
#include "net_layer.hpp"
#include "http_net_layer.hpp"
#include "net_container.hpp"
#endif //__cplusplus


#define MAX_NET_CONNECTION_ENTRIES 5

#ifdef __cplusplus

namespace MSCPP
{
    class NET_MANAGER
    {
    public :

        typedef void * NET_MANAGER_ENTRY_HANDLE;

        typedef void (*NET_MANAGER_CLOSE_CB) (
                _in_ MS_STATUS status,
                _in_ void * p_user_data);

        typedef void (*NET_MANAGER_WRITE_CB) (
                _in_ MS_STATUS status,
                _in_ void * p_user_data);

        typedef void (*NET_MANAGER_READ_CB) (
                _in_ MS_STATUS   status,
                _in_ const XI64  offset,
                _in_ const XI64  length,
                _in_ XBOOL       length_unspecified,
		_in_ XBOOL       is_range_valid,
		_in_ char*       p_url,
		_in_ XBOOL       is_url_valid,
                _in_ void*       p_user_data);

        typedef void (*NET_MANAGER_OPEN_CB) (
                _in_ MS_STATUS status,
                _in_ void * p_user_data);

        typedef void (*NET_MANAGER_REQUEST_CB) (
                _in_ MS_STATUS status,
                _in_ MS_STATUS request_status,
                _in_ const XI64 offset,
                _in_ const XI64 actual_length,
                _in_ const XI64 file_size,
                _in_ void * p_user_data);


        typedef void (*NET_MANAGER_IMPORT_READ_CB) (
                _in_ XCONNECTION xconn,
                _in_ MS_STATUS status,
                _in_ char* p_dest_buf,
                _in_ const XI64 actual_length,
                _in_ const XI64 file_size,
                _in_ void * p_user_data);



        /**
         * @brief initializes the NET_MANAGER module.
         * The method will set all the entries of the data structure to invalid (not in use).
         * @return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
         */
        static MS_STATUS Init (void);

        /**
         * @brief Terminates the NET_MANAGER module.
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
         * @brief   The function returns a pointer to an instance of the NET_MANAGER class.
         * Note: the class is defined as a singleton. Therefore, the returned reference is of the same instance.
         * @return  NET_RESOURCES& an instance of the NET_MANAGER class.
         * @temporal Synchronous, Immediate
         */
        static NET_MANAGER *GetInstance(void);


        /* New API section */
        /*Add entry by <ip, uri>*/
        MS_STATUS AddServerEntryEx(
                _out_ NET_MANAGER_ENTRY_HANDLE * p_handle,
                _in_ const char * ip,
                _in_ const char * uri);

        /* Add an xconn to the entry */
        MS_STATUS AddEntryXconn(
                _in_ NET_MANAGER_ENTRY_HANDLE handle,
                _in_ XCONNECTION xconn);

        /* Find an entry by <ip, uri> */
        MS_STATUS GetEntryHandleByIpUri(
                _out_ NET_MANAGER_ENTRY_HANDLE * p_handle,
                _in_ const char * ip,
                _in_ const char * uri);

        MS_STATUS GetEntryHandleByXconn(
                _out_ NET_MANAGER_ENTRY_HANDLE * p_handle,
                _in_ XCONNECTION xconn);

        MS_STATUS GetEntryXconn(
                _in_ NET_MANAGER_ENTRY_HANDLE handle,
                _out_  XCONNECTION *p_xconn);

        MS_STATUS GetEntryHTTPSERVERHandle(
                _in_ NET_MANAGER_ENTRY_HANDLE handle,
                _out_ HTTPSERVER_API_Connection_t *p_conn_handle);

        MS_STATUS NotifyRequestStatusEx(
                _in_ NET_MANAGER_ENTRY_HANDLE handle,
                _in_ MS_STATUS read_status,
                _in_ XI64 result_offset,
                _in_ XI64 result_length,
                _in_ XI64 file_length,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_WRITE_CB callback);

        MS_STATUS OpenNetConnectionEx(
                _in_ NET_MANAGER_ENTRY_HANDLE handle,
                _in_ int data_socket_fd,
                _in_ HTTPSERVER_API_Connection_t conn_handle,
                _in_ NETWORK_LAYER_TYPE con_type,
                _in_ const char *range_raw_data,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_OPEN_CB cb);

        MS_STATUS CloseNetConnectionEx(
                _in_ NET_MANAGER_ENTRY_HANDLE handle,
                _in_ void * p_user_data,
                _in_ NET_MANAGER_CLOSE_CB cb);

        MS_STATUS RemoveEntryEx(_in_ NET_MANAGER_ENTRY_HANDLE handle);



        /* End of the new API section */


        /**
         * @brief        The method adds an entry to the network manager.
         * @param[in]    cm_id
         * @param[in]    xconn
         * @return       MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
         * @temporal Synchronous, Immediate
         */
        MS_STATUS AddServerEntry(
                _in_ int cm_id,
                _in_ XCONNECTION xconn);

        MS_STATUS AddClientEntry(
                _in_ const char* url,
                _in_ int cm_id,
                _in_ XCONNECTION xconn);


        MS_STATUS RemoveEntry(_in_ XCONNECTION xconn);

        /**
         * @brief        brief
         * @param[in]    xconn
         * @param[in]    data_socket_fd
         * @param[in]    length
         * @param[in]    offset
         * @return       MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
         * @temporal Asynchronous
         */
        MS_STATUS OpenNetConnection(
                _in_ XCONNECTION xconn,
                _in_ NETWORK_LAYER_TYPE con_type,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_OPEN_CB cb);

        /**
          @brief		brief
          @param[in]	xconn
          @param[in]    p_user_data
          @param[in]    callback
          @return  		MS_STATUS description
          @temporal Asynchronous
         */
        MS_STATUS CloseNetConnection(
                _in_ XCONNECTION xconn,
                _in_ void * p_user_data,
                _in_ NET_MANAGER_CLOSE_CB cb);

        /**
          @brief		The method will send the data using the concrete net layer.
          @param[in]	xconn
          @param[in]    data
          @param[in]    length
          @param[in]    p_aux_data
          @param[in]    aux_length
          @param[in]    p_user_data
          @param[in]    callback
          @return  		MS_STATUS
          @temporal Asynchronous
         */
        MS_STATUS Send(
                _in_ XCONNECTION xconn,
                _in_ char *p_data,
                _in_ XI64 length,
                _in_ char *p_aux_data,
                _in_ XI64 aux_length,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_WRITE_CB callback);

        /**
         * @brief        brief
         * @param[in]    xconn
         * @param[in]    callback
          @param[in]    p_user_data
         * @return       MS_STATUS
         * @temporal Asynchronous, Immediate
         */
        MS_STATUS WaitForRequest(
                _in_ XCONNECTION xconn,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_READ_CB callback);

        /**
         * @brief   A getter function for the HTTPSERVER_API_Connection_t handle.
         *          The handle is valid only for a server type connection.
         * @param[in]   xconn
         * @param[in]   p_conn_handle
         * @return  MS_STATUS MS_STATUS_OK if the xconn exists, MS_STATUS_ERROR otherwise.
         * @temporal Synchronous, Immediate
         */
        MS_STATUS GetConnectionHandle(
                _in_ XCONNECTION xconn,
                _in_ HTTPSERVER_API_Connection_t *p_conn_handle);

        /**
         * @brief   brief
         * @param[in]   xconn
         * @param[in]   read_status
         * @param[in]   range
         * @return  MS_STATUS
         * @temporal Asynchronous, Immediate
         */
        MS_STATUS NotifyRequestStatus(
                _in_ XCONNECTION xconn,
                _in_ MS_STATUS status,
                _in_ XI64 result_offset,
                _in_ XI64 result_length,
                _in_ XI64 file_length,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_WRITE_CB callback);



        /**
         * @brief   send an error message to the conencted peer, without holding an entry within the net_manager
	 * @param[in]   socket_fd
	 * @param[in]   conn_handle
         * @param[in]   status
	 * @param[in]   p_user_data
	 * @param[in]   callback
         * @return  MS_STATUS
         * @temporal Asynchronous, Immediate
         */
        MS_STATUS NotifyRequestStatusError(
            _in_ int socket_fd,
            _in_ HTTPSERVER_API_Connection_t conn_handle,
	    _in_ MS_STATUS status,
            _in_ void *p_user_data,
            _in_ NET_MANAGER_WRITE_CB callback);


        XCONNECTION GetXConByCMID(_in_ int cm_id);

        NET_LAYER *GetNetLayerReference(_in_ XCONNECTION xconn);

        void      ReleaseNetLayerReference(_in_ XCONNECTION xconn);

        MS_STATUS Read(
                _in_ XCONNECTION xconn,
                _in_ char *p_buff,
                _in_ XI64 offset,
                _in_ XI64 length,
                _in_ void *p_user_data,
                _in_ NET_MANAGER_IMPORT_READ_CB callback);





    private:
        union NET_MANAGER_MAX_NET_LAYER
        {
            unsigned char http_net_layer[sizeof(HTTP_NET_LAYER)];
        };


        enum NET_MANAGER_ENTRY_TYPE
        {
            E_NET_MANAGER_ENTRY_TYPE_INVALID = 0,
            E_NET_MANAGER_ENTRY_TYPE_SERVER,
            E_NET_MANAGER_ENTRY_TYPE_CLIENT,
            E_NET_MANAGER_ENTRY_TYPE_LAST,
        };

        struct NET_CONNECTION_ENTRY
        {
            XCONNECTION                                 xconn;
            NET_MANAGER_ENTRY_TYPE                      entry_type;
            int                                         cm_id;

            bool                                        has_pending_close;
            NET_MANAGER_CLOSE_CB                        pending_close_callback;

            bool                                        pend_close;

            bool                                        has_pending_recv;
            NET_MANAGER_READ_CB                         pending_recv_callback;
            NET_MANAGER_IMPORT_READ_CB                  pending_req_callback;
            char                                        *p_pending_req_buff;
            void                                        *p_pending_user_data;
            void                                        *current_action_callback;
            void                                        *p_user_data;
            HTTPSERVER_API_Connection_t                 http_conn_handle;
            NET_LAYER                                   *net_layer;
            int                                         net_layer_references;
            NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>     chunks_container;
            NET_CONTAINER<NET_LAYER::NETWORK_HEADER>    headers_container;
            NET_LAYER::NET_NFY_INFO_TYPE                current_action_tag;
            NET_MANAGER_MAX_NET_LAYER                   net_layer_inplace_buffer;

            char                                        destination_ip[INET_ADDRSTRLEN + 1];
            char                                        source_url[MS_MAX_HTTP_URL_LEN + 1];


#ifdef NET_MANAGER_RECORD_TO_FILE
            FILE *m_disk_record;
#endif
        };

        NET_MANAGER(NET_CONNECTION_ENTRY * entries);
        virtual ~NET_MANAGER(void);

        void CheckPendingClose(NET_CONNECTION_ENTRY *p_entry);
        int GetEntryIndexByXCon(_in_ XCONNECTION xconn);

        void HandleNetNfyOpenDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfyRecvHeadersDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfySendHeadersDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfySendRecvHeadersDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfyRecvDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfySendDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfySetOptDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfyCancelDone(NET_LAYER::NET_NFY_INFO *p_info);
        void HandleNetNfyCloseDone(NET_LAYER::NET_NFY_INFO *p_info);

        static void net_error_massages_nfy_func(NET_LAYER::NET_NFY_INFO *p_info);


        static void net_nfy_func(NET_LAYER::NET_NFY_INFO *p_info);

        static void SendRequestDoneCallback(
                _in_ MS_STATUS  status,
                _in_ MS_STATUS request_status,
                _in_ const XI64 offset,
                _in_ const XI64 length,
                _in_ const XI64 file_size,
                _in_ void       *p_user_data);


        NET_CONNECTION_ENTRY    *m_entries;
        int          m_active_client_entries;
        int          m_active_server_entries;
        int          m_pending_server_entries;


	/* This struct will be used to send an error messages to the client, without the need to hold a new entry. 
	 The entry will be used when the net_manager module failed to add a new entry (e.g. m_pending_server_entries == m_max_pending_server_entries). 
	*/
	struct {
	    bool                                        is_valid;
	    MS_STATUS                                   error_status;
            void                                        *current_action_callback;
            void                                        *p_user_data;
            HTTPSERVER_API_Connection_t                 http_conn_handle;
            NET_LAYER                                   *net_layer;
            NET_CONTAINER<NET_LAYER::NETWORK_HEADER>    headers_container;
            NET_LAYER::NET_NFY_INFO_TYPE                current_action_tag;
            NET_MANAGER_MAX_NET_LAYER                   net_layer_inplace_buffer;

	}m_error_messages_handler;

        static NET_MANAGER      *m_p_instance;
        static XLONG          m_max_entries;
        static XLONG          m_max_active_client_entries;
        static XLONG          m_max_active_server_entries;
        static XLONG          m_max_pending_server_entries;
        static XLONG          m_server_net_layer_timeout;
        static XLONG          m_client_net_layer_timeout;
	static XLONG          m_max_client_connect_timout;

    };
}
#endif /* __cplusplus */

extern "C"
{

/**
 * @brief   Initialization function for the NET_MANAGER module
 * @return  void
 * @temporal Synchronous, Immediate
 */
void NET_MANAGER_Init(void);

/**
 * @brief   Termination function for the NET_MANAGER module
 * @return  void
 * @temporal Synchronous, Immediate
 */
void NET_MANAGER_Term (void);

/**
 * @brief   Memory declaration function for the NET_MANAGER module
 * @return  MS_STATUS
 * @temporal Synchronous, Immediate
 */
MS_STATUS NET_MANAGER_DeclareMemory(void);
}

#endif /* NET_MANAGER_H_ */
