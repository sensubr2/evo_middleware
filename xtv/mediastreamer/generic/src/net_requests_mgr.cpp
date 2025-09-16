#include "net_requests_mgr.hpp"
#include "memory_mgr.hpp"
#include "ms_utils.hpp"
#include "http_net_layer.hpp" /*for sending immediate http error response */
#include "item_mgr.hpp"
#include "ms_common.hpp"


extern "C"
{
#include "httpserver_api.h"
#include "config_mgr.h"
#include "ms_xdebug.h"
}

using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_NET_REQUEST_MANAGER_FILE_ID, "NET_REQUEST_MANAGER");

XLONG           NET_REQUESTS_MGR::m_max_entries = 0;

NET_REQUESTS_MGR     *NET_REQUESTS_MGR::m_p_instance = NULL;


/*---------------------------------------------------------------------------*/
void NET_REQUESTS_MGR::Init (void)
{
    m_p_instance = NULL;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NET_REQUESTS_MGR::Term (void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_REQUESTS_MGR::Term");
    XDEBUG_TRACE1_0("in");
    
    if (m_max_entries > 0)
    {
	MEMORY_MGR::free(m_p_instance->m_requests_cache);
	m_p_instance->~NET_REQUESTS_MGR();
	MEMORY_MGR::free(m_p_instance);
    }
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::DeclareMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_REQUESTS_MGR::DeclareMemory");
    MS_STATUS ms_status;

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxPendingHttpRequests",
            &m_max_entries);
    XERR_GO(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("m_max_entries=%d", m_max_entries);
    
    if(m_max_entries > 0)
    {
	ms_status = MEMORY_MGR::DeclareNeededMemory(m_max_entries*sizeof(CLIENT_REQUEST_ENTRY), 1);
	XERR_GO(MS_STATUS_OK == ms_status);
	ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(NET_REQUESTS_MGR), 1);
	XERR_GO(MS_STATUS_OK == ms_status);
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MSCPP::NET_REQUESTS_MGR *MSCPP::NET_REQUESTS_MGR::GetInstance(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSCPP::NET_REQUESTS_MGR::GetInstance");
    CLIENT_REQUEST_ENTRY* requests_cache = NULL;
    if (m_p_instance == XNULL)
    {
        XDEBUG_TRACE1_0("creating an instance");
        if (m_max_entries > 0)
	{
            requests_cache = (CLIENT_REQUEST_ENTRY*)MEMORY_MGR::malloc(sizeof(CLIENT_REQUEST_ENTRY)*m_max_entries);
	    m_p_instance = (NET_REQUESTS_MGR*) MEMORY_MGR::malloc(sizeof(NET_REQUESTS_MGR));
	    new(m_p_instance) NET_REQUESTS_MGR(requests_cache); 
	}
	else
	{
	    XDEBUG_ERR1_0("m_max_entries==0 Object not created!!!");
	}
    }
    return m_p_instance;
}
/*---------------------------------------------------------------------------*/
const char * MSCPP::NET_REQUESTS_MGR::StateToString(_in_ NET_REQUEST_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSCPP::NET_REQUESTS_MGR::StateToString");

    switch (state)
    {
	case E_NET_REQUEST_STATE_INVALID:
	    return "E_NET_REQUEST_STATE_INVALID";
	case E_NET_REQUEST_STATE_PENDING:
	    return "E_NET_REQUEST_STATE_PENDING";
	case E_NET_REQUEST_STATE_PROCESSING:
	    return "E_NET_REQUEST_STATE_PROCESSING";
	case E_NET_REQUEST_STATE_RUNNING:
	    return "E_NET_REQUEST_STATE_RUNNING";
	case  E_NET_REQUEST_STATE_STOPPED:
	    return " E_NET_REQUEST_STATE_STOPPED";
	case E_NET_REQUEST_STATE_LAST:
	    return "E_NET_REQUEST_STATE_LAST";
	}
	MS_ASSERT_ZERO("Invalid MS_STATUS to print");
	return "Illegal NET_REQUEST_STATE";
}
/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::AddClientEntry(
    _out_ CLIENT_REQUEST_ENTRY** p_new_request,
    _out_ int*                   p_new_entry_index)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::AddRequestEntry");
    MS_STATUS status = MS_STATUS_OK;
    int i, new_entry_index;

    new_entry_index = -1;
    for(i = 0; i <m_max_entries; i++)
    {
        if (m_requests_cache[i].is_valid == XFALSE)
        {
            new_entry_index = i;
	    m_requests_cache[i].is_valid = XTRUE;
	    break;
        }
    }
    /* if we've reached the maximal number of pending requests then return an error */
    if (new_entry_index == -1)
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    XDEBUG_EXIT_POINT:
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("New entry index is %d", new_entry_index);
	*p_new_request = &m_requests_cache[new_entry_index];
	*p_new_entry_index = new_entry_index;
    }
    else
    {
        XDEBUG_WARN1_0("Failed to add entry. The requests-cache is full");
	p_new_request = NULL;
	p_new_entry_index = NULL;
    }
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::AddClientEntry(
    _in_  const char*            destination_ip,
    _in_  const char*            source_url,
    _out_ CLIENT_REQUEST_ENTRY** p_new_request,
    _out_ int*                   p_new_entry_index)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::AddRequestEntry");
    MS_STATUS status = MS_STATUS_OK;
    int i, new_entry_index;

    new_entry_index = -1;
    for(i = 0; i <m_max_entries; i++)
    {
        if (m_requests_cache[i].is_valid == XFALSE)
        {
            new_entry_index = i;
	    m_requests_cache[i].is_valid = XTRUE;
	    strncpy(m_requests_cache[i].destination_ip, destination_ip, INET_ADDRSTRLEN + 1);
	    strncpy(m_requests_cache[i].source_url, source_url, MS_MAX_HTTP_URL_LEN + 1);
	    break;
        }
    }
    /* if we've reached the maximal number of pending requests then return an error */
    if (new_entry_index == -1)
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    XDEBUG_EXIT_POINT:
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("New entry index is %d", new_entry_index);
	*p_new_request = &m_requests_cache[new_entry_index];
	*p_new_entry_index = new_entry_index;
    }
    else
    {
        XDEBUG_WARN1_0("Failed to add entry. The requests-cache is full");
	p_new_request = NULL;
	p_new_entry_index = NULL;
    }
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::GetRequestByIpUri(
    _out_ CLIENT_REQUEST_ENTRY** p_request,
    _out_ int*                   p_request_index,
    _in_ const char *   ip,
    _in_ const char *   uri)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::GetRequestByIpUri");
    MS_STATUS status = MS_STATUS_ERROR;
    int i;
    *p_request = NULL;
    *p_request_index = -1;
    
    XDEBUG_TRACE2_2("in: ip=%s, uri=%s", ip, uri);
    for(i = 0; i <m_max_entries; i++)
    {
        if ((m_requests_cache[i].is_valid)
	    && (strncmp(m_requests_cache[i].destination_ip, ip, INET6_ADDRSTRLEN+1)) == 0
	    && (strncmp(m_requests_cache[i].source_url, uri, MS_MAX_HTTP_URL_LEN)) == 0)
        {
            *p_request = &(m_requests_cache[i]);
	    *p_request_index = i;
            status = MS_STATUS_OK;
	    break;
        }
    }
    if (status != MS_STATUS_OK)
    {
		XDEBUG_WARN1_2("Failed to find an entry with ip=%s, uri=%s", ip, uri);
    }
    return status;
}

/*---------------------------------------------------------------------------*/

MS_STATUS MSCPP::NET_REQUESTS_MGR::GetRequestByXcon(
    _out_ CLIENT_REQUEST_ENTRY** p_request,
    _out_ int*                   p_request_index,
    _in_ const XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::GetRequestByXcon");
    MS_STATUS status = MS_STATUS_ERROR;
    int i;
    *p_request = NULL;
    *p_request_index = -1;
    
    XDEBUG_TRACE2_1("in: xcon=%d", xcon);
    for(i = 0; i <m_max_entries; i++)
    {
        if ((m_requests_cache[i].is_valid)
	    && (m_requests_cache[i].xcon == xcon))
        {
            *p_request = &(m_requests_cache[i]);
	    *p_request_index = i;
            status = MS_STATUS_OK;
	    break;
        }
    }
    if (status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_1("Failed to find an entry with xcon %d", xcon);
    }
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::RemoveRequestByIpUri(
    _in_ const char * ip,
    _in_ const char * uri)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::RemoveRequestByIpUri");
    MS_STATUS status = MS_STATUS_ERROR;
    int i;

    
    XDEBUG_TRACE2_2("in: ip=%s, uri=%s", ip, uri);
    for(i = 0; i <m_max_entries; i++)
    {
        if ((m_requests_cache[i].is_valid) 
			&& (strncmp(m_requests_cache[i].destination_ip, ip, INET6_ADDRSTRLEN+1)) == 0
			&& (strncmp(m_requests_cache[i].source_url, uri, MS_MAX_HTTP_URL_LEN)) == 0)
        {
			InvalidateClientEntry(i);
            status = MS_STATUS_OK;
			XDEBUG_TRACE2_1("invalidating entry at index =%d", i);
	    break;
        }
    }
    if (status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_2("Failed to find an entry with ip=%s, uri=%s", ip, uri);
    }
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::RemoveRequestByCookie(
    _in_ CLIENT_REQUEST_ENTRY* p_client_entry )
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::RemoveRequestByCookie");
    MS_STATUS status = MS_STATUS_ERROR;
    int i;

    
    XDEBUG_TRACE2_1("in: cookie = %#x", p_client_entry);
    for( i = 0 ; i < m_max_entries ; i++ )
    {
        if ((m_requests_cache[i].is_valid) 
			&& ( p_client_entry == &m_requests_cache[i] ))
        {
			InvalidateClientEntry(i);
            status = MS_STATUS_OK;
			XDEBUG_TRACE2_1("invalidating entry at index =%d", i);
			break;
        }
    }
    if (status != MS_STATUS_OK)
    {
		XDEBUG_WARN1_1("Failed to find an entry with cookie = %#x", p_client_entry);
    }
    return status;
}



/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_REQUESTS_MGR::RemoveRequestByXcon(
    _in_ const XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::RemoveRequestByXcon");
    MS_STATUS status = MS_STATUS_ERROR;
    int i;
    
    XDEBUG_TRACE2_1("in: xcon=%d", xcon);
    for(i = 0; i <m_max_entries; i++)
    {
        if ((m_requests_cache[i].is_valid) && (xcon == m_requests_cache[i].xcon))
        {
			InvalidateClientEntry(i);
            status = MS_STATUS_OK;
			XDEBUG_TRACE2_1("invalidating entry at index =%d", i);
	    break;
        }
    }
    if (status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_1("Failed to find an entry with xcon=%d", xcon);
    }
    return status;
}

/*---------------------------------------------------------------------------*/
void MSCPP::NET_REQUESTS_MGR::InvalidateClientEntry(int entry_index)
{
	    m_requests_cache[entry_index].is_valid = XFALSE;
	    m_requests_cache[entry_index].xcon = XCONNECTION_INVALID;
	    m_requests_cache[entry_index].destination_ip[0] = 0x0;
	    m_requests_cache[entry_index].source_url[0] = 0x0;
	    m_requests_cache[entry_index].get_request.state = E_NET_REQUEST_STATE_INVALID;
	    m_requests_cache[entry_index].get_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    m_requests_cache[entry_index].get_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    m_requests_cache[entry_index].get_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    m_requests_cache[entry_index].head_request.state = E_NET_REQUEST_STATE_INVALID;
	    m_requests_cache[entry_index].head_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    m_requests_cache[entry_index].head_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    m_requests_cache[entry_index].head_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
}

/*---------------------------------------------------------------------------*/
void MSCPP::NET_REQUESTS_MGR::InvalidateClientEntry(_in_ CLIENT_REQUEST_ENTRY* p_client_entry)
{
	    p_client_entry->is_valid = XFALSE;
	    p_client_entry->xcon = XCONNECTION_INVALID;
	    p_client_entry->destination_ip[0] = 0x0;
	    p_client_entry->source_url[0] = 0x0;
	    p_client_entry->get_request.state = E_NET_REQUEST_STATE_INVALID;
	    p_client_entry->get_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    p_client_entry->get_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    p_client_entry->get_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    p_client_entry->head_request.state = E_NET_REQUEST_STATE_INVALID;
	    p_client_entry->head_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    p_client_entry->head_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    p_client_entry->head_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
}

/*---------------------------------------------------------------------------*/
MSCPP::NET_REQUESTS_MGR::NET_REQUESTS_MGR(CLIENT_REQUEST_ENTRY* requests_cache)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::NET_REQUESTS_MGR");
    XDEBUG_TRACE2_0("in");
    int i;
    m_requests_cache = requests_cache;
    for(i=0; i<m_max_entries; i++)
    {
	InvalidateClientEntry(i);
    }
}

/*---------------------------------------------------------------------------*/
MSCPP::NET_REQUESTS_MGR::~NET_REQUESTS_MGR(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::~NET_REQUESTS_MGR");
    XDEBUG_TRACE2_0("in");
}

void MSCPP::NET_REQUESTS_MGR::HandleNewRequest(
    _in_ const char*                        method,
    _in_ HTTPSERVER_API_Connection_t        http_conn_handle,
    _in_ const int                          socket_fd,
    _out_ MS_STATUS*                        p_request_status,
    _out_ CLIENT_REQUEST_ENTRY**            pp_request,
    _out_ int*                              p_request_index,
    _out_ XBOOL*                            p_is_new_entry_added,
    _out_ XBOOL*                            p_can_run_now,
    _out_ ITEM**                            pp_item,
	_in_ XBOOL                              force_create_new_entry)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::HandleNewRequest");

    SYSTEM_STATUS  status;
    MS_STATUS ms_status = MS_STATUS_OK;
    char client_ip_addr[INET6_ADDRSTRLEN+1];
    char *client_uri;
    size_t client_uri_length;
    NET_REQUEST   *p_request, *p_mate_request;
	bool get_request_stopped = false;
	bool sac4_session_different = false;
	bool client_or_url_different = false;
	bool is_query_param_different = false;
	
	/* This definition belongs in a systemwide config file, but this entire comparison logic should move to the MW and reside in MS. 
	   This is present here as a WA. */
	static const unsigned char sac4_header_name[30] = "X-HN-SecureSessionID";

    /* init the out params */
    *p_request_status = MS_STATUS_ERROR;
    *p_is_new_entry_added = XFALSE;
    *p_can_run_now = XFALSE;	    
    *pp_item = (ITEM*)XNULL; 
    *pp_request = (CLIENT_REQUEST_ENTRY*)XNULL;

    status = HTTPSERVER_API_GetPath(
	http_conn_handle,
	&client_uri,
	&client_uri_length);
    XERR_GO(SYSTEM_STATUS_IS_OK(status));

    HTTPSERVER_API_GetDestIpAddr(
            http_conn_handle,
            client_ip_addr,
            INET_ADDRSTRLEN + 1);
    XERR_GO(SYSTEM_STATUS_IS_OK(status));

    XDEBUG_TRACE1_3("Handling client request from IP-addr=%s, requested-uri=%s, method=%s", client_ip_addr, client_uri, method);

    /* validate method type */
    if ((IS_HTTP_GET_METHOD(method) == false) && (IS_HTTP_HEAD_METHOD(method) == false))
    {
	/* invalid method - reject request */
	XDEBUG_WARN1_0("Got a request with an invalid method. rejecting");	    
	HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST); /* according to WP2555 */  
	XERR_RAISE(*p_request_status, MS_STATUS_ERROR);
    }
    
	/* A new client entry will be created if any of the following are not true
	   1)If the request is on the same URL from the same client IP address 
	   2)If there's an already associated request which is not in stopped state. Stopped state means the x_connection is being stopped 
	   or is in some fatal error state 
	   3)If the GET request has the same Sac4 ID as the previous one. (the details of how this will be implemented are TBD). A new sac4 ID can happen if the CD manages to close a playback and perform a new sac4 within the reconnection time-out on the STB. 
	   4) The input parameter "force_create_new_entry" is set to false.
	   If all of the conditions are true then there's no new client entry and instead MS will trigger a "seek" operation.
	   
	   Also note: If a client sends a second GET request on a URL which doesn't support seek ( for eg transfer to network ) then it is stopped at 
	   
	   Thoughts on the design: Consider moving this decision making to MW. All requests are notified to MW and MW will inform MS if seek needs to be peformed or not.
 */

    /* try to find a matching client entry */
    ms_status = GetRequestByIpUri(
	pp_request,
	p_request_index,
	client_ip_addr,
	client_uri);

	if (ms_status != MS_STATUS_OK)
	{
		client_or_url_different = true;
	}

	/* If there's a matching request, check if it's already stopped. */
	if (ms_status == MS_STATUS_OK)  
	{
		/* Check that the new request is of method "GET"  */
		if (IS_HTTP_GET_METHOD(method))
		{
			p_request = &(*pp_request)->get_request;
			if (p_request->state == E_NET_REQUEST_STATE_STOPPED)
			{
				get_request_stopped = true;
			}

			/* check here if the "sac4_session_different" has to be set to true here. The below functions returns true if the */
    	    sac4_session_different = CompareClientRequestsForDifference(p_request->http_conn_handle , http_conn_handle, (const char *)sac4_header_name);
            is_query_param_different = CompareQueryParamForDifference(p_request->http_conn_handle , http_conn_handle);
		}
	}

	XDEBUG_TRACE1_5(" client_or_url_different = %d,  get_request_stopped = %d,  sac4_session_different = %d force_create_new_entry = %d is_query_param_different=%d", 
					client_or_url_different,  get_request_stopped,  sac4_session_different, force_create_new_entry ,is_query_param_different);

    if (client_or_url_different || get_request_stopped || sac4_session_different || is_query_param_different || (XTRUE ==force_create_new_entry))
    {
	/* Failed to find an existing entry, meaning that a new entry should be created */  
	ms_status = AddClientEntry(
	    client_ip_addr,
	    client_uri,
	    pp_request,
	    p_request_index);
	
	/* If adding an entry failed - send error response to client and close socket */
	if(ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_1("Failed to add a client's request to cache (status=%s). Sending error response to client and closing socket", 
			   MS_COMMON::StatusToString(ms_status));
	    
	    /* notify client... */
	    HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT);  
	}
	else /* update client entry with the request */
	{
	    if(IS_HTTP_GET_METHOD(method))
	    {
		p_request = &(*pp_request)->get_request;
	    }
	    else /* head */
	    {
		p_request = &(*pp_request)->head_request;
	    }
	    /* Set the request inside the client-entry in PENDING state */
	    p_request->state = E_NET_REQUEST_STATE_PENDING;
	    p_request->http_conn_handle = http_conn_handle;
	    p_request->socket_fd = socket_fd;
	    
	    /* notify caller that a new entry was added and that the request can not run now (because it implies that a media-connection is not opened yet) */
	    /* Notify VRM on the new request */
	    *p_request_status = MS_STATUS_OK;
	    *p_is_new_entry_added = XTRUE;
	    *p_can_run_now = XFALSE;
	}
    }
    else
    {
	/* Request with same uri+ip_addr is already in cache */
	*p_is_new_entry_added = XFALSE;
	
	if(IS_HTTP_GET_METHOD(method))
	{
	    p_request = &(*pp_request)->get_request;
	    p_mate_request = &(*pp_request)->head_request;
	}
	else
	{
	    p_request = &(*pp_request)->head_request;
	    p_mate_request = &(*pp_request)->get_request;
	}
	switch (p_request->state)
	{
	    case E_NET_REQUEST_STATE_PENDING:		
		/* a matching request is already pending */
		if (p_request->old_http_conn_handle == HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
		{
		    /* this means that the handle in p_request->old_http_conn_handle is the one that was sent to VRM when notifying on the request.
		       Hence, this handle cannot be closed now, but it will be closed only in Prepare BUFFER_STREAM. 
		       so we move this handle to p_request->old_http_conn_handle (for later closure) and we set the handle of the new get request
		       in p_request->http_conn_handle */
		    XDEBUG_TRACE1_1("A matching %s request is pending. saving the new http-server-handle without closing the previous one",
			method);
		    p_request->old_http_conn_handle = p_request->http_conn_handle;
		    p_request->old_socket_fd = p_request->socket_fd;
		}
		else
		{
		    /* p_request->old_http_conn_handle already holds a handle of an "old" request - that will be closed in Prepare BUFFER-STREAM.
			   so this value should not be touched.
			   The handle in p_request->http_conn_handle can immediatelly be closed and be oveeriden by the new request's handle. */
		    XDEBUG_TRACE1_1("A matching %s request is pending. saving the new http-server-handle and closing the previous one",
			method);
		    HTTP_NET_LAYER::SendErrorAndClose(p_request->http_conn_handle, p_request->socket_fd, MS_STATUS_NETWORK_IP_ERR_GONE);  			
		}
		p_request->http_conn_handle = http_conn_handle;
		p_request->socket_fd = socket_fd;
		
		/* A matching GET is pending, meaning that the request can not run now (since it is also pending) */
		*p_request_status = MS_STATUS_OK;
		*p_can_run_now = XFALSE;
		break;

	    case E_NET_REQUEST_STATE_PROCESSING:
		if(IS_HTTP_GET_METHOD(method))
		{	
		    XDEBUG_TRACE1_0("A matching GET request is now processing. saving the new http-server-handle as pending,"
				    " and closing the previous one if needed");
		    /* if a previous request is already pending - reject it and save the newer one */
		    if (p_request->pending_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
		    {
			HTTP_NET_LAYER::SendErrorAndClose(p_request->pending_http_conn_handle, p_request->pending_socket_fd, MS_STATUS_NETWORK_IP_ERR_GONE);
		    }
		    /* just save the new request as pending (will be overriden by newer requests, as long as in PROCESSING state) */		    
		    p_request->pending_http_conn_handle = http_conn_handle;
		    p_request->pending_socket_fd = socket_fd;
		    
		    /* A matching request is processing, meaning that the request can not run now (since it is also pending) */
		    *p_request_status = MS_STATUS_OK;
		    *p_can_run_now = XFALSE;
		}
		else /* head request */
		{
		    /* PROCESSING state is unexpected for head request */
		    MS_ASSERT_ZERO("Found a matching HEAD request in an unexpected PROCESSING state");
		}
		break;
		
	    case E_NET_REQUEST_STATE_RUNNING:
		if(IS_HTTP_GET_METHOD(method))
		{			
		    /* start SetPosition transition... */
		    /* get the Item by the xcon in the request-entry */
		    XDEBUG_TRACE1_0("A matching GET request is running. triggering a transition.");
		    MS_ASSERT((*pp_request)->xcon != XCONNECTION_INVALID);
		    
		    *pp_item = ITEM_MGR::GetItemByXcon((*pp_request)->xcon);
		    if (*pp_item == XNULL)
		    {
			MS_ASSERT_ZERO("-MS_NETWORK_SERVER- can't find item although a previous request is now running.");				
			HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_INVALID_ITEM);  
		    }
		    else
		    {
			/* update the request's entry with the new httpserver-handle */
			p_request->state = E_NET_REQUEST_STATE_PENDING; 
			p_request->http_conn_handle = http_conn_handle;
			p_request->socket_fd = socket_fd;
			/* update out params */
			*p_request_status = MS_STATUS_OK;
			*p_can_run_now = XTRUE;
		    }
		}
		else /* head request */
		{
		    /* It is an overhead to cancel an ongoing HEAD in the middle and to restart it for a new socket. 
		       Hence, we support only 1 HEAD request at a time.
		       Rejecting the request. */
		    XDEBUG_TRACE1_0("Got a HEAD request while another HEAD request is running. rejecting the request.");    
		    HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);  
		}
		break;
		
	    case E_NET_REQUEST_STATE_STOPPED:
		/* reject the request */
		XDEBUG_TRACE1_0("Got request while the media-connection is no longer running. rejecting the request.");	    
		HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);  
		break;
		
	    case E_NET_REQUEST_STATE_INVALID:
		/* previous request does not exist. it's time to check the state of the mate request */
		switch (p_mate_request->state)
		{
		    case E_NET_REQUEST_STATE_PENDING:
			/* a matching get request is already pending. just save the head request info and set its state to PENDING */
			XDEBUG_TRACE1_2("Got %s request while a matching request is pending. saving the %s request also in pending state.",
					method, method);
			p_request->state = E_NET_REQUEST_STATE_PENDING;
			p_request->http_conn_handle = http_conn_handle;
			p_request->socket_fd = socket_fd;
			p_request->old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
			*p_request_status = MS_STATUS_OK;
			*p_can_run_now = XFALSE;
			break;
			
		    case E_NET_REQUEST_STATE_PROCESSING:
		    case E_NET_REQUEST_STATE_RUNNING:
			/* the request can now be served. get the Item by the xcon in the request-entry */
			XDEBUG_TRACE1_1("Got %s request while a matching request is in processing/running. using Item to process the request", method);
			MS_ASSERT((*pp_request)->xcon != XCONNECTION_INVALID);
			*pp_item = ITEM_MGR::GetItemByXcon((*pp_request)->xcon);
			if (*pp_item == XNULL)
			{
			    MS_ASSERT_ZERO("-MS_NETWORK_SERVER- can't find item although a request is now running.");				
			    HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_INVALID_ITEM);  
			}
			else
			{
			    /* update the request's entry  */
			    p_request->state = E_NET_REQUEST_STATE_PENDING; 
			    p_request->http_conn_handle = http_conn_handle;
			    p_request->socket_fd = socket_fd;
			    p_request->old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
			    
			    /* update the out params */
			    *p_request_status = MS_STATUS_OK;
			    *p_can_run_now = XTRUE;				
			}
			break;

		    case E_NET_REQUEST_STATE_STOPPED:
			/* reject the request */
			XDEBUG_TRACE1_1("Got %s request while the media-connection is no longer running. rejecting the request.", method);	    
			HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);  
			break;

		    case E_NET_REQUEST_STATE_INVALID:
		    case E_NET_REQUEST_STATE_LAST:
			MS_ASSERT_ZERO("Found a matching client's request in an invalid state");
			HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);  
			break;
		}
		break;

	    case E_NET_REQUEST_STATE_LAST:
		MS_ASSERT_ZERO("Found a matching client's request in an invalid state");
		HTTP_NET_LAYER::SendErrorAndClose(http_conn_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);  
		break;
	    }	    
	}
XDEBUG_EXIT_POINT:
    return;
}

MS_STATUS MSCPP::NET_REQUESTS_MGR::UpdateRequestStateByXcon(
    _in_ const XCONNECTION          xcon,
    _in_ const char*                method,
    _in_ const NET_REQUEST_STATE    new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::UpdateRequestStateByXcon");

    CLIENT_REQUEST_ENTRY* p_net_request;
    int net_request_index;
    MS_STATUS ms_status;

    ms_status = GetRequestByXcon(
	&p_net_request,
	&net_request_index,
	xcon);
    
    if (ms_status == MS_STATUS_OK)
    {
	if(IS_HTTP_GET_METHOD(method))
	{
	    p_net_request->get_request.state = new_state;
	}
	else if(IS_HTTP_HEAD_METHOD(method))
	{
	    p_net_request->head_request.state = new_state;
	}
	else
	{
	    /* invalid method */
	    XDEBUG_TRACE1_1("invalid method %s", method);
	    ms_status = MS_STATUS_ERROR;
	}
    }    

    return ms_status;
}

bool MSCPP::NET_REQUESTS_MGR::PopPendingGetRequestByXcon(
    _in_  const XCONNECTION             xcon,
    _out_ int*                    p_socket_fd,
    _out_ HTTPSERVER_API_Connection_t*  p_http_conn_handle)
{
    bool is_pending_exists = false;
    CLIENT_REQUEST_ENTRY* p_net_request;
    int net_request_index;
    MS_STATUS ms_status;

    ms_status = GetRequestByXcon(
	&p_net_request,
	&net_request_index,
	xcon);
    
    if (ms_status == MS_STATUS_OK)
    {
	if (p_net_request->get_request.pending_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
	{
	    *p_socket_fd = p_net_request->get_request.pending_socket_fd;
	    *p_http_conn_handle = p_net_request->get_request.pending_http_conn_handle;
	    /* invalidate the pending request */
	    p_net_request->get_request.pending_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    is_pending_exists = true;
	}
    }
    return is_pending_exists;
}

void MSCPP::NET_REQUESTS_MGR::CloseOldConnection(_in_ NET_REQUEST* p_net_request)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::CloseOldConnection");
    if (p_net_request->old_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
    {
        XDEBUG_TRACE1_0("Closing old connection");
	HTTP_NET_LAYER::SendErrorAndClose(p_net_request->old_http_conn_handle, p_net_request->old_socket_fd, MS_STATUS_NETWORK_IP_ERR_GONE);
	p_net_request->old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    }    
}

MS_STATUS MSCPP::NET_REQUESTS_MGR::RejectAndRemoveClient(
    _in_ CLIENT_REQUEST_ENTRY* p_client_entry,
    _in_ const MS_STATUS       ms_response_error,
	_in_ bool removal_needed)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::RejectAndRemoveClient");
    MS_STATUS ms_status = MS_STATUS_OK;
    
    /* First handle the active requests ("old" request will be handled below): Sending error response to client and closing socket. */
    XDEBUG_TRACE1_2("Rejecting client's request. GET request state = %s. HEAD request state = %s",
					NET_REQUESTS_MGR::StateToString(p_client_entry->get_request.state),
					NET_REQUESTS_MGR::StateToString(p_client_entry->head_request.state));
    
    /* check if get request is pending */
    if ((p_client_entry->get_request.state == E_NET_REQUEST_STATE_PENDING) &&
        (p_client_entry->get_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE))
    {
	XDEBUG_TRACE1_0("Rejecting a pending get request");
	HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->get_request.http_conn_handle, p_client_entry->get_request.socket_fd, ms_response_error);  
	p_client_entry->get_request.state = E_NET_REQUEST_STATE_INVALID;
	p_client_entry->get_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	
	/* now handle an "old" get-request, if exists */
	if (p_client_entry->get_request.old_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
	{
	    XDEBUG_TRACE1_0("Also rejecting an old get request"); 
	    HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->get_request.old_http_conn_handle, p_client_entry->get_request.old_socket_fd, ms_response_error);
	    p_client_entry->get_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	}
    }
    /* check if head request is pending */
    if ((p_client_entry->head_request.state == E_NET_REQUEST_STATE_PENDING) &&
	(p_client_entry->head_request.http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE))
    {
	XDEBUG_TRACE1_0("Rejecting a pending head request"); 
	HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->head_request.http_conn_handle, p_client_entry->head_request.socket_fd, ms_response_error);
	p_client_entry->head_request.state = E_NET_REQUEST_STATE_INVALID;
	p_client_entry->head_request.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;

	/* and also handle an "old" head-request, if exists - although this is not an expected scenario in transcoding */
	if (p_client_entry->head_request.old_http_conn_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
	{
	    XDEBUG_TRACE1_0("Also rejecting an old head request"); 
	    HTTP_NET_LAYER::SendErrorAndClose(p_client_entry->head_request.old_http_conn_handle, p_client_entry->head_request.old_socket_fd, ms_response_error);
	    p_client_entry->head_request.old_http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	}
    }
    
    /* Finally, removing the entry from the cache if it's asked to be removed. */
	if (removal_needed)
	{
		ms_status = RemoveRequestByCookie(p_client_entry);
		MS_ASSERT(ms_status == MS_STATUS_OK);
	}
    return ms_status;
}

void NET_REQUESTS_MGR::CloseHTTPSocket(HTTPSERVER_API_Connection_t http_conn_handle)

{
	XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::CloseHTTPSocket");
    SYSTEM_STATUS  status;
	
	XDEBUG_TRACE1_1("-MS_NETWORK_SERVER- closing socket with HTTPSERVER handle = 0x%x", http_conn_handle); 

    status = HTTPSERVER_API_Close_Socket(http_conn_handle);

	if(SYSTEM_STATUS_IS_OK(status))
	{
		XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- HTTPSERVER  close socket successful"); 
	}
	else
	{
		XDEBUG_ERR1_1("-MS_NETWORK_SERVER- HTTPSERVER close socket successful failed!! status = 0x%x", status); 		
	}
    return;
}

/* This function compares the value of a particular header between two different HTTP requests. 
	   Returns true in case the values are different and returns false if they're same. 
	   If there's any error in parsing the values, this function returs true, so that the request is treated as a new one. 
       If it's a new and invalid request, MW will anyway reject it as the validation logic lies with MW. */	
bool MSCPP::NET_REQUESTS_MGR::CompareClientRequestsForDifference(
	                          _in_ HTTPSERVER_API_Connection_t connection1, 
							  _in_ HTTPSERVER_API_Connection_t connection2,
							  const char * header_to_compare)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::CompareClientRequestsForDifference");
    char    *http_header_value1 = NULL;
    size_t  http_header_value_len1 = 0;
    char    *http_header_value2 = NULL;
    size_t  http_header_value_len2 = 0;
	bool result = false;
    SYSTEM_STATUS   sys_status = SYSTEM_STATUS_OK;
	
	XDEBUG_TRACE1_3("Comparing connecton1 = %#x connection2 = %#x for header = %s", connection1, connection2, header_to_compare);

	/* Read the SAC 4.1 DRM Session ID */
	sys_status = HTTPSERVER_API_GetHeaderValue(connection1, (char *)header_to_compare, &http_header_value1, &http_header_value_len1);
    XERR_GO(SYSTEM_STATUS_IS_OK(sys_status));
	XDEBUG_TRACE1_4("For connecton1 = %#x header = %s is %s of length = %d", connection1, header_to_compare, http_header_value1, http_header_value_len1);

	sys_status = HTTPSERVER_API_GetHeaderValue(connection2, (char *)header_to_compare, &http_header_value2, &http_header_value_len2);
    XERR_GO(SYSTEM_STATUS_IS_OK(sys_status));
	XDEBUG_TRACE1_4("For connecton2 = %#x header = %s is %s of length = %d", connection2, header_to_compare, http_header_value2, http_header_value_len2);

	/* first check if the lengths are equal. */
	if(http_header_value_len2 != http_header_value_len1) 
	{
		XDEBUG_TRACE1_0("Lengths are not matching, treating requests as different!");
		sys_status = SYSTEM_STATUS_NOT_OK;
		XERR_GO(SYSTEM_STATUS_IS_OK(sys_status));
	}

	/* lengths are equal, so compare the strings. */
	if(!strncmp(http_header_value1, http_header_value2, http_header_value_len1))
	{
		XDEBUG_TRACE1_0("strncmp returns 0, header value is same.!");
		sys_status = SYSTEM_STATUS_OK;
		result = false;
	}
	else
	{
		XDEBUG_TRACE1_0("strncmp returns not zero, header value is different.!");
		sys_status = SYSTEM_STATUS_OK;
		result = true;
	}
	
XDEBUG_EXIT_POINT:
	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
		XDEBUG_ERR1_1("Something went wrong in the comparison. status = %#x. Returning that requests are not equal.", sys_status);
		result = true;
	}

	return result;
}

/* This function compares the query param value  of HTTP requests.
	   For example : query for in Ref API for Audio Langauage change looks like -- playSessionID=1&audioLanguages=eng,eng,eng
	   Returns true in case the values are different and returns false if they're same. 
	   If there's any error in parsing the values, this function returs false, so that the request is not treated as a new one(to support Tata Sky Case). 
*/

bool MSCPP::NET_REQUESTS_MGR::CompareQueryParamForDifference( 
								_in_ HTTPSERVER_API_Connection_t http_conn_handle_prev,
								_in_ HTTPSERVER_API_Connection_t http_conn_handle_current)
								
{
	
    XDEBUG_DEFINE_FUNC_INFO("NET_REQUESTS_MGR::CompareQueryParamForDifference");
	SYSTEM_STATUS  sys_status;
	char *query_param_prev = NULL;
	size_t query_len_prev = 0; 
	char *query_param_current = NULL;
	size_t query_len_current = 0; 
	bool result = false;

	sys_status = HTTPSERVER_API_GetQuery(http_conn_handle_prev,&query_param_prev,&query_len_prev);
	XERR_GO(SYSTEM_STATUS_IS_OK(sys_status));

	XDEBUG_TRACE1_3("For connecton = %#x query is %s of length = %d", http_conn_handle_prev,query_param_prev,query_len_prev);

	sys_status = HTTPSERVER_API_GetQuery(http_conn_handle_current,&query_param_current,&query_len_current);
	XERR_GO(SYSTEM_STATUS_IS_OK(sys_status));
	
	XDEBUG_TRACE1_3("For connecton = %#x query is %s of length = %d", http_conn_handle_current,query_param_current,query_len_current);

	if((NULL != query_param_prev) || (0 == query_len_prev) || (NULL != query_param_current) || (0 == query_len_current))
	{
		/* first check if the lengths are equal. */
		if(query_len_prev != query_len_current) 
		{
			XDEBUG_TRACE1_0("Lengths are not matching, treating requests as different!");
			sys_status = SYSTEM_STATUS_OK;
			result = true;			
		}
		else
		{
			/* lengths are equal, so compare the strings. */
			if(!strncmp(query_param_prev, query_param_current, query_len_current))
			{
				XDEBUG_TRACE1_0("strncmp returns 0, header value is same.!");
				sys_status = SYSTEM_STATUS_OK;
				result = false;
			}
			else
			{
				XDEBUG_TRACE1_0("strncmp returns not zero, header value is different.!");
				sys_status = SYSTEM_STATUS_OK;
				result = true;
			}
		}
	}
XDEBUG_EXIT_POINT:
	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
		XDEBUG_ERR1_1("Something went wrong in the fetch query param. status = %#x", sys_status);		
	}
	return result;

}

