#ifndef NET_REQUESTS_MGR_HPP_
#define NET_REQUESTS_MGR_HPP_

#ifdef __cplusplus

#include "ms_common.hpp"

extern "C" {

#include "httpserver_api.h"


}

#define MAX_HTTP_RANGE_HEADER  64 

#define IS_HTTP_GET_METHOD(method)    (strcasecmp((method),"GET")==0)
#define IS_HTTP_HEAD_METHOD(method)    (strcasecmp((method),"HEAD")==0)

#define MAX_QUERY_PARAM_LENGTH				100


enum NET_REQUEST_STATE
{
    E_NET_REQUEST_STATE_INVALID = 0x00000000,
    E_NET_REQUEST_STATE_PENDING,
    E_NET_REQUEST_STATE_PROCESSING,
    E_NET_REQUEST_STATE_RUNNING,
    E_NET_REQUEST_STATE_STOPPED,
    E_NET_REQUEST_STATE_LAST
};

namespace MSCPP
{
    class NET_REQUESTS_MGR
    {
    public :

	class NET_REQUEST
	{
	public:
	    NET_REQUEST_STATE             state;
	    HTTPSERVER_API_Connection_t   http_conn_handle;
	    int                           socket_fd;
	    HTTPSERVER_API_Connection_t   old_http_conn_handle;
	    int                           old_socket_fd;
	    HTTPSERVER_API_Connection_t   pending_http_conn_handle;
	    int                           pending_socket_fd;
	};

	class CLIENT_REQUEST_ENTRY
	{
	public:
	    XBOOL                         is_valid;
	    char                          destination_ip[INET_ADDRSTRLEN + 1];
	    char                          source_url[MS_MAX_HTTP_URL_LEN + 1];
	    XCONNECTION                   xcon;
	    NET_REQUEST                   get_request;
	    NET_REQUEST                   head_request;
	};
        /**
         * @brief initializes the NET_REQUESTS_MGR module.
         * The method will set all the entries of the data structure to invalid (not in use).
         * @return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
         */
        static void Init (void);

        /**
         * @brief Terminates the NET_REQUESTS_MGR module.
         * @return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
         */
        static MS_STATUS Term (void);

        /**
         * @brief   The function shall declare on the required memory for this module.
         *          The function will access MEMORY_MGR to declare.
         * @return  MS_STATUS upon success, MS_STATUS_ERROR otherwise.
         * @temporal Synchronous, Immediate
         */
        static MS_STATUS DeclareMemory(void);

        /**
         * @brief   The function returns a pointer to an instance of the NET_REQUESTS_MGR class.
         * Note: the class is defined as a singleton. Therefore, the returned reference is of the same instance.
         * @return  an instance of the NET_REQUESTS_MGR class.
         * @temporal Synchronous, Immediate
         */
        static NET_REQUESTS_MGR *GetInstance(void);


		static const char *StateToString(_in_ NET_REQUEST_STATE             state);

        /*Add entry for a net-request and returning a pointer to that request. 
	  The request's params should then be set by the caller, directly through the returned pointer */
        MS_STATUS AddClientEntry(
	    _out_ CLIENT_REQUEST_ENTRY** p_new_entry,
	    _out_ int*                   p_new_entry_index);

        /*Add entry for a net-request with destination_ip and url, and returning a pointer to that request. 
	  The other request's params should then be set by the caller, directly through the returned pointer */
        MS_STATUS AddClientEntry(
	    _in_  const char*            destination_ip,
	    _in_  const char*            source_url,
	    _out_ CLIENT_REQUEST_ENTRY** p_new_entry,
	    _out_ int*                   p_new_entry_index);

        /* Find a request by <ip, uri> */
        MS_STATUS GetRequestByIpUri(
	    _out_ CLIENT_REQUEST_ENTRY** p_request,
	    _out_ int*                   p_request_index,
	    _in_ const char *   ip,
	    _in_ const char *   uri);

        /* Find a request by xcon */
        MS_STATUS GetRequestByXcon(
	    _out_ CLIENT_REQUEST_ENTRY** p_request,
	    _out_ int*                   p_request_index,
	    _in_ const XCONNECTION  xcon);

        MS_STATUS RemoveRequestByIpUri(
	    _in_ const char * ip,
	    _in_ const char * uri);

		MS_STATUS RemoveRequestByCookie(
			_in_ CLIENT_REQUEST_ENTRY* p_client_entry );

	MS_STATUS RemoveRequestByXcon(
	    _in_ const XCONNECTION  xcon);

	/* This function handles a new request (HEAD/GET). 
	   If a matching request is found - 
	   the required settings and actions (i.e. changing the request's state, closing old connection-handle, rejecting the request, etc.) are done, 
	   based on the matching request state, and finally - is_new_entry is false, and can_run_now
	   indicates if the new request can immediatelly be served (and then pp_item holds a valid pointer to Item object, which should serve the request).
	   If no matching request is found - 
	   the request will either be rejected or a new entry will be created (is_new_entry = true).
	   If the request is rejected - the request_status is MS_STATUS_ERROR.
	   If it is accepted and handled - the request_status is MS_STATUS_OK.
	*/   
	void HandleNewRequest(
	    _in_ const char*                        method,
	    _in_ HTTPSERVER_API_Connection_t        http_conn_handle,
	    _in_ const int                          socket_fd,
	    _out_ MS_STATUS*                        p_request_status,
	    _out_ CLIENT_REQUEST_ENTRY**            pp_request,
	    _out_ int*                              p_request_index,
	    _out_ XBOOL*                            p_is_new_entry_added,
	    _out_ XBOOL*                            p_can_run_now,
	    _out_ ITEM**                            pp_item,
		_in_ XBOOL                              force_create_new_entry = XFALSE);
	    
	MS_STATUS UpdateRequestStateByXcon(
	    _in_ const XCONNECTION          xcon,
	    _in_ const char*                method,
	    _in_ const NET_REQUEST_STATE    new_state);

	bool PopPendingGetRequestByXcon(
	    _in_  const XCONNECTION             xcon,
	    _out_ int*                    p_socket_fd,
	    _out_ HTTPSERVER_API_Connection_t*  p_http_conn_handle);

	void CloseOldConnection(_in_ NET_REQUEST* p_net_request);

	MS_STATUS RejectAndRemoveClient(
	    _in_ CLIENT_REQUEST_ENTRY* p_client_entry,
	    _in_ const MS_STATUS       ms_response_error,
		_in_ bool removal_needed = true);

	/* This function compares the value of a particular header between two different HTTP requests. 
	   Returns true in case the values are different and returns false if they're same */	
	bool CompareClientRequestsForDifference(
		                      _in_ HTTPSERVER_API_Connection_t connection1, 
							  _in_ HTTPSERVER_API_Connection_t connection2,
							  _in_ const char * header_to_compare);
	
	bool CompareQueryParamForDifference( 
							_in_ HTTPSERVER_API_Connection_t http_conn_handle_prev,
							_in_ HTTPSERVER_API_Connection_t http_conn_handle_current);


        /* End of the new API section */
	static void CloseHTTPSocket(HTTPSERVER_API_Connection_t http_handle ); 
    private:


        NET_REQUESTS_MGR(CLIENT_REQUEST_ENTRY* requests_cache);
        virtual ~NET_REQUESTS_MGR(void);

        CLIENT_REQUEST_ENTRY    *m_requests_cache;

        static NET_REQUESTS_MGR      *m_p_instance;
        static XLONG                  m_max_entries;

	void InvalidateClientEntry(int entry_index);

	void InvalidateClientEntry(_in_ CLIENT_REQUEST_ENTRY* p_client_entry);
    };
}
#endif /* __cplusplus */

#endif /* NET_REQUESTS_MGR_HPP_ */
