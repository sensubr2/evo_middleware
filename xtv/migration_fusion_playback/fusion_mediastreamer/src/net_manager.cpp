#include "net_manager.hpp"
#include "memory_mgr.hpp"
#include "ms_utils.hpp"
#include "item_mgr.hpp"


extern "C"
{
#include "config_mgr.h"
#include "ms_xdebug.h"
}

using namespace MSCPP;


extern "C"
{
    /*---------------------------------------------------------------------------*/
    void NET_MANAGER_Init(void)
    {
        NET_MANAGER::Init();
    }

    /*---------------------------------------------------------------------------*/
    void NET_MANAGER_Term (void)
    {
        NET_MANAGER::Term();
    }

    MS_STATUS NET_MANAGER_DeclareMemory(void)
    {
        return NET_MANAGER::DeclareMemory();
    }
}

XLONG           NET_MANAGER::m_max_entries;
XLONG           NET_MANAGER::m_max_active_client_entries;
XLONG           NET_MANAGER::m_max_active_server_entries;
XLONG           NET_MANAGER::m_max_pending_server_entries;
XLONG           NET_MANAGER::m_server_net_layer_timeout;
XLONG           NET_MANAGER::m_client_net_layer_timeout;
XLONG           NET_MANAGER::m_max_client_connect_timout;

NET_MANAGER     *NET_MANAGER::m_p_instance;

#ifdef NET_MANAGER_RECORD_TO_FILE
static const char disk_record_name_format[] = "NET_MANAGER_RECORD_TO_FILE_xconn_%d_gid_%d.s";
static int g_record_id_gen = 0;
#endif /* NET_MANAGER_RECORD_TO_FILE */


const char * ConvertNetNfyInfoTypeToString(NET_LAYER::NET_NFY_INFO_TYPE info_type);
static MS_STATUS ParseHTTPByteRange(const char * source, XI64 * p_from, XI64 * p_length, XBOOL *p_length_unspecified);

/*---------------------------------------------------------------------------*/
MS_STATUS NET_MANAGER::Init (void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_MANAGER::Init");
    MS_STATUS ms_status;
    m_p_instance = NULL;



    ms_status = CONFIG_MGR_GetValueSignedInt32("NetworkStreamingTimeout",
            &m_server_net_layer_timeout);

    if(m_server_net_layer_timeout == 0)
    {	
	/* timeout=0 in the cfg file signals no need in timeout in this case we signals net_layer that no timeout 
	   (-1 is needed for the POLL to no that there is no timeout)*/
	m_server_net_layer_timeout = -1;
    }

    XERR_GO(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32("HttpTimeout",
            &m_client_net_layer_timeout);
        
    XERR_GO(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32("ConnectionEstablishmentTimeout",
					       &m_max_client_connect_timout);
    XERR_GO(ms_status == MS_STATUS_OK);


    m_max_entries  = m_max_active_server_entries + m_max_pending_server_entries + m_max_active_client_entries;

    XDEBUG_TRACE1_2("m_server_net_layer_timeout=%d, m_client_net_layer_timeout=%d",
            m_server_net_layer_timeout, m_client_net_layer_timeout);
    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NET_MANAGER::Term (void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_MANAGER::Term");
    XDEBUG_TRACE1_0("in");
    if (m_p_instance != NULL)
    {
	MEMORY_MGR::free(m_p_instance->m_entries);
        m_p_instance->~NET_MANAGER();
	MEMORY_MGR::free(m_p_instance);
    }
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::DeclareMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_MANAGER::DeclareMemory");
    MS_STATUS ms_status;

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxServersStreamExport",
            &m_max_active_server_entries);
    XERR_GO(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxClientStreamImport",
            &m_max_active_client_entries);
    XERR_GO(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxPendingServersStreamExport",
            &m_max_pending_server_entries);
    XERR_GO(ms_status == MS_STATUS_OK);

    m_max_entries = m_max_active_server_entries + m_max_active_client_entries + m_max_pending_server_entries;
    XDEBUG_TRACE1_4("m_max_entries=%d, m_max_active_server_entries=%d, "
            "m_max_active_client_entries=%d, m_max_pending_server_entries=%d",
            m_max_entries, m_max_active_server_entries,
            m_max_active_client_entries, m_max_pending_server_entries);


    ms_status = MEMORY_MGR::DeclareNeededMemory(m_max_entries*sizeof(NET_CONNECTION_ENTRY), 1);
    XERR_GO(MS_STATUS_OK == ms_status);
    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(NET_MANAGER), 1);
    XERR_GO(MS_STATUS_OK == ms_status);
    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MSCPP::NET_MANAGER *MSCPP::NET_MANAGER::GetInstance(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSCPP::NET_MANAGER::GetInstance");
    NET_CONNECTION_ENTRY * entries = NULL;
    if (m_p_instance == XNULL)
    {
        XDEBUG_TRACE1_0("creating an instance");
        if (m_max_entries > 0)
	{
            entries = (NET_CONNECTION_ENTRY*)MEMORY_MGR::malloc(sizeof(NET_CONNECTION_ENTRY)*m_max_entries);
	}
        m_p_instance = (NET_MANAGER*) MEMORY_MGR::malloc(sizeof(NET_MANAGER));
        new(m_p_instance) NET_MANAGER(entries); // calls constructor without allocating memory for object
    }
    return m_p_instance;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::AddServerEntry(
        _in_ int cm_id,
        _in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::AddServerEntry");
    MS_STATUS status;
    int i, new_entry_index;
#ifdef NET_MANAGER_RECORD_TO_FILE
    char file_name_buff[64];
#endif /*  NET_MANAGER_RECORD_TO_FILE */
    status = MS_STATUS_ERROR;
    new_entry_index = -1;

    /* if we've reached the maximal number of active server connections then abort */
    XERR_GO(m_active_server_entries < m_max_pending_server_entries);

    XDEBUG_TRACE1_2("in: cm_id=0x%X, xconn=%d", cm_id, (int)xconn);
    for(i = 0; i <m_max_entries; i++)
    {
        XERR_GO(m_entries[i].xconn != xconn); /* verify that the given xconn is not in already the array*/
        if (new_entry_index == -1
                && XCONNECTION_INVALID == m_entries[i].xconn)
        {
            new_entry_index = i;
        }
    }
    XERR_GO(new_entry_index != -1);


    /* knowing that there's an available entry and that there's no other entry with the same parameters,
     *  we can set the parameters to the available entry */
    m_entries[new_entry_index].cm_id = cm_id;
    m_entries[new_entry_index].xconn = xconn;
    m_entries[new_entry_index].pend_close = false;    
    m_entries[new_entry_index].has_pending_recv = false;
    m_entries[new_entry_index].current_action_callback = NULL;
    m_entries[new_entry_index].current_action_tag = NET_LAYER::E_NET_NFY_TYPE_INVALID;
    m_entries[new_entry_index].net_layer_references = 0;
	m_entries[new_entry_index].net_layer = NULL;
    m_entries[new_entry_index].http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    m_entries[new_entry_index].entry_type = E_NET_MANAGER_ENTRY_TYPE_SERVER;
    m_entries[new_entry_index].has_pending_close = false;
    m_entries[new_entry_index].pending_close_callback = NULL;


    m_active_server_entries++;
    status = MS_STATUS_OK;

    XDEBUG_EXIT_POINT:
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("New entry index is %d", new_entry_index);
    }
    else
    {
        XDEBUG_WARN1_0("failed to add entry");
    }
#ifdef NET_MANAGER_RECORD_TO_FILE
    if (status == MS_STATUS_OK)
    {
        sprintf(file_name_buff, disk_record_name_format, xconn, g_record_id_gen++);
        m_entries[new_entry_index].m_disk_record = fopen(file_name_buff, "w");
    }
#endif /* NET_MANAGER_RECORD_TO_FILE */
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::AddClientEntry(
        _in_ const char* url,
        _in_ int cm_id,
        _in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::AddClientEntry");
    MS_STATUS status;
    int i, new_entry_index;
    NET_CONNECTION_ENTRY *p_entry;
    bool string_was_copied;

    status = MS_STATUS_ERROR;
    new_entry_index = -1;
    XDEBUG_TRACE1_2("in: xconn=%d, url=%s", (int)xconn, url);
    for(i = 0; i <m_max_entries; i++)
    {
        XERR_GO(m_entries[i].xconn != xconn); /* verify that the given xconn is not in already the array*/
        if ((new_entry_index == -1)
	    && (XCONNECTION_INVALID == m_entries[i].xconn) && (m_entries[i].destination_ip[0] == 0x0) )
        {
            new_entry_index = i;
        }
    }
    XERR_GO(new_entry_index != -1);


    p_entry = &m_entries[new_entry_index];
    p_entry->xconn = xconn;

    string_was_copied = MSUTILS::SafeStringCopy(p_entry->source_url, 
						url, 
						MS_MAX_HTTP_URL_LEN + 1);
    
    XERR_GO(string_was_copied == true);

    p_entry->entry_type = E_NET_MANAGER_ENTRY_TYPE_CLIENT;
    p_entry->has_pending_close = false;
    p_entry->pending_close_callback = NULL;

    p_entry->pend_close = false;
    p_entry->has_pending_recv = false;
    p_entry->current_action_callback = NULL;
    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_INVALID;
    p_entry->net_layer_references = 0;
    p_entry->http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;


    status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("New entry index is %d", new_entry_index);
    }
    else
    {
        XDEBUG_WARN1_0("failed to add entry");
    }
    return status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::RemoveEntry(_in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::RemoveEntry");
    int entry_index;
    MS_STATUS status;
    XDEBUG_TRACE1_0("in");
    status = MS_STATUS_ERROR;
    entry_index = GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);
    switch(m_entries[entry_index].entry_type)
    {
        case E_NET_MANAGER_ENTRY_TYPE_SERVER:
            if (m_entries[entry_index].xconn == XCONNECTION_INVALID)
            {
                m_pending_server_entries--;
            }
            else
            {
                m_active_server_entries--;
            }
            break;
        case E_NET_MANAGER_ENTRY_TYPE_CLIENT:
            m_active_client_entries--;
            break;
        case E_NET_MANAGER_ENTRY_TYPE_INVALID:
        case E_NET_MANAGER_ENTRY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid entry type");
            break;
    }
    m_entries[entry_index].xconn = XCONNECTION_INVALID;
    m_entries[entry_index].has_pending_recv = false;
    m_entries[entry_index].destination_ip[0] = 0x0;
    m_entries[entry_index].source_url[0] = 0x0;

    status = MS_STATUS_OK;
#ifdef NET_MANAGER_RECORD_TO_FILE
    if (m_entries[entry_index].m_disk_record != NULL)
    {
        fclose(m_entries[entry_index].m_disk_record);
        m_entries[entry_index].m_disk_record = NULL;
    }
#endif /* NET_MANAGER_RECORD_TO_FILE */
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::GetConnectionHandle(
        _in_ XCONNECTION xconn,
        _in_ HTTPSERVER_API_Connection_t *p_conn_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::GetConnectionHandle");
    int entry_index;
    NET_CONNECTION_ENTRY *p_entry;
    MS_STATUS status = MS_STATUS_ERROR;
    XDEBUG_TRACE2_0("in");
    entry_index = GetEntryIndexByXCon(xconn); /* get the relevant entry index for the given xconn*/
    XERR_GO(-1 != entry_index);
    p_entry = &m_entries[entry_index];
    *p_conn_handle = p_entry->http_conn_handle;
    status = MS_STATUS_OK;
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::OpenNetConnection(
    _in_ XCONNECTION xconn,
    _in_ NETWORK_LAYER_TYPE con_type,
    _in_ void *p_user_data,
    _in_ NET_MANAGER_OPEN_CB cb)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::OpenNetConnection");
    NET_LAYER::NET_SET_OPT_ENTRY set_opt;
    int entry_index;
    NET_CONNECTION_ENTRY *p_entry;
    MS_STATUS status;
    NET_LAYER::NETWORK_HEADER stub_range_header;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(xconn);
    XDEBUG_TRACE2_0("in");
    status = MS_STATUS_ERROR;
    entry_index = GetEntryIndexByXCon(xconn); /* get the relevant entry index for the given xconn*/
    XERR_GO(-1 != entry_index);
    p_entry = &m_entries[entry_index];
    XDEBUG_TRACE2_3("index=%d, xconn=%d, entry_xconn=%d", (int)entry_index, (int)xconn, (int)m_entries[entry_index].xconn);

    /* sanity check for the net layer type */
    MS_ASSERT((con_type >= E_NETWORK_LAYER_TYPE_INVALID)
            && (con_type <= E_NETWORK_LAYER_TYPE_LAST));
    switch(con_type)
    {
        case E_NETWORK_LAYER_TYPE_HTTP:
            p_entry->net_layer = (NET_LAYER*)&p_entry->net_layer_inplace_buffer;
	    new (p_entry->net_layer)HTTP_NET_LAYER(p_entry->source_url, net_nfy_func, (void*)p_entry, p_item);
            p_entry->net_layer_references = 1;
            break;
        case E_NETWORK_LAYER_TYPE_INVALID:
        case E_NETWORK_LAYER_TYPE_FLM:
        case E_NETWORK_LAYER_TYPE_UDP:
	case E_NETWORK_LAYER_TYPE_VQE:
        case E_NETWORK_LAYER_TYPE_LAST:
            MS_ASSERT_ZERO("unsupported net layer type");
            break;
    }
    p_entry->http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    p_entry->net_layer->SetSendRecvTimeout(m_client_net_layer_timeout);
    set_opt.type = NET_LAYER::E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT;
    set_opt.value = (void*)m_max_client_connect_timout;
    p_entry->net_layer->SetOpt(&set_opt, 1);
    p_entry->current_action_callback = (void*)cb;
    p_entry->p_user_data = p_user_data;
    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE;
    p_entry->pend_close = true;
    p_entry->net_layer->Open();
    status = MS_STATUS_OK;
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::CloseNetConnection(
        _in_ XCONNECTION xconn,
        _in_ void * p_user_data,
        _in_ NET_MANAGER_CLOSE_CB cb)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::CloseNetConnection");
    int entry_index;
    MS_STATUS status = MS_STATUS_OK;
    NET_CONNECTION_ENTRY *p_entry;
    XDEBUG_TRACE2_0("in");
    entry_index = GetEntryIndexByXCon(xconn);
    status = (-1 != entry_index)? MS_STATUS_OK:MS_STATUS_ERROR;
    XERR_GO(status == MS_STATUS_OK);
    p_entry = &m_entries[entry_index];
    if (p_entry->net_layer != NULL)
    {
        if (false == p_entry->pend_close)
        {
            status = (1 == p_entry->net_layer_references)? MS_STATUS_OK:MS_STATUS_ERROR;
            XERR_GO(status == MS_STATUS_OK);
            p_entry->current_action_callback = (void*)cb;
            p_entry->p_user_data = p_user_data;
            p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE;
            p_entry->net_layer->Close();
        }
        else
        {
            p_entry->has_pending_close = true;
            p_entry->pending_close_callback = cb;
            p_entry->p_pending_user_data = p_user_data;
            p_entry->net_layer->Cancel();
        }
    }
    else
    {
        /* There's no net_layer to close - return error status */
        status = MS_STATUS_ERROR;
        XERR_GO(status == MS_STATUS_OK);
    }
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NET_MANAGER::Send(
        _in_ XCONNECTION xconn,
        _in_ char * p_data,
        _in_ XI64 length,
        _in_ char * p_aux_data,
        _in_ XI64 aux_length,
        _in_ void* p_user_data,
        _in_ NET_MANAGER_WRITE_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::Send");
    int entry_index;
    MS_STATUS status;
    NET_CONNECTION_ENTRY *p_entry;
    NET_LAYER::NETWORK_CHUNK chunk;
    XDEBUG_TRACE1_1("in. xconn = %lu", xconn);
    status = MS_STATUS_ERROR;
    entry_index = GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);
    p_entry = &m_entries[entry_index];
    p_entry->current_action_callback = (void*)callback;
    p_entry->p_user_data = p_user_data;
    p_entry->chunks_container.Clear();
    chunk.m_buff_length = MSUTILS::XI64Low(&length);
    chunk.m_p_buff = p_data;
    p_entry->chunks_container.Insert(&chunk);

    if(XI64GR(&aux_length, &ms_zero64))
    {
        chunk.m_buff_length = MSUTILS::XI64Low(&aux_length);
        chunk.m_p_buff = p_aux_data;
        p_entry->chunks_container.Insert(&chunk);
    }
    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_DONE;
    p_entry->net_layer->Send(&p_entry->chunks_container);
#ifdef NET_MANAGER_RECORD_TO_FILE
    if (p_entry->m_disk_record != NULL)
    {
        if (MSUTILS::XI64Low(&length))
        {
            MS_ASSERT(
                    fwrite(p_data, sizeof(unsigned char),MSUTILS::XI64Low(&length),
                            p_entry->m_disk_record) ==
                                    MSUTILS::XI64Low(&length));
        }
        if (MSUTILS::XI64Low(&aux_length))
        {
            MS_ASSERT(
                    fwrite(p_aux_data, sizeof(unsigned char),
                            MSUTILS::XI64Low(&aux_length),
                            p_entry->m_disk_record) ==
                                    MSUTILS::XI64Low(&aux_length));
            fflush(p_entry->m_disk_record);
        }
        fflush(p_entry->m_disk_record);
        XDEBUG_WARN1_3("file_fd=%d, length=%d, length_aux=%d",
                p_entry->m_disk_record,
                MSUTILS::XI64Low(&length),
                MSUTILS::XI64Low(&aux_length));
    }
#endif /* NET_MANAGER_RECORD_TO_FILE */
    status = MS_STATUS_OK;
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NET_MANAGER::WaitForRequest(
        _in_ XCONNECTION xconn,
        _in_ void *p_user_data,
        _in_ NET_MANAGER_READ_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::WaitForRequest");

    int entry_index;
    NET_CONNECTION_ENTRY *p_entry;
    NET_LAYER::NET_NFY_INFO info;

    XDEBUG_TRACE1_0("in");

    entry_index = GetEntryIndexByXCon(xconn);

    p_entry 			     = &m_entries[entry_index];
    p_entry->current_action_callback = (void*)callback;
    p_entry->p_user_data 	     = p_user_data;
    p_entry->current_action_tag      = NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE;
    
    XDEBUG_TRACE1_2("has_pending_recv==%s, net_layer%s",
		    ((p_entry->has_pending_recv)? "true":"false"),
		    ((p_entry->net_layer != NULL)? "!=NULL":"==NULL"));
    
    if (p_entry->has_pending_recv)
    {
	XDEBUG_TRACE1_0("has a pending request. calling the net layer headers recv done CB");
        p_entry->has_pending_recv = false;
        info.tag = NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE;
        info.ms_status = MS_STATUS_OK;
        info.p_user_data = p_entry;
        net_nfy_func(&info);
    }
    else if (p_entry->net_layer != NULL)
    {
	XDEBUG_TRACE1_0("calling net_layer to receive a GET request");
        p_entry->headers_container.Clear();
        p_entry->net_layer->Recv(&p_entry->headers_container);
    }
    else
    {
        p_entry->pending_recv_callback = callback;
        p_entry->has_pending_recv = true;
        p_entry->p_pending_user_data = p_user_data;
        XDEBUG_TRACE1_2("pending request: pending_recv_callback=%p, p_pending_user_data=%d",
                p_entry->pending_recv_callback,
                p_entry->p_pending_user_data);
    }
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
void MSCPP::NET_MANAGER::CheckPendingClose(NET_CONNECTION_ENTRY *p_entry)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::CheckPendingClose");

    if ((p_entry->has_pending_close) && (p_entry->pend_close == false))
    {
        XDEBUG_TRACE1_0("Has pending close, calling close");
        p_entry->has_pending_close = false;
        if (1 == p_entry->net_layer_references)
        {
            p_entry->current_action_callback = (void*)p_entry->pending_close_callback;
            p_entry->p_user_data = p_entry->p_pending_user_data;
            p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE;
            p_entry->net_layer->Close();
        }
        else
        {
            MS_ASSERT_ZERO("Cannot close net_layer - has more than one reference");
        }
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NET_MANAGER::NotifyRequestStatus(
        _in_ XCONNECTION xconn,
        _in_ MS_STATUS read_status,
        _in_ XI64 result_offset,
        _in_ XI64 result_length,
        _in_ XI64 file_length,
        _in_ void *p_user_data,
        _in_ NET_MANAGER_WRITE_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::NotifyRequestStatus");
    MS_STATUS status, ms_status;
    int entry_index;
    NET_CONNECTION_ENTRY *entry;
    NET_LAYER::NETWORK_HEADER header;
    XI64 to_offset;
    XI64 oneXI64;
    char offset_buffer[MAX_X64_DECIMAL_STR_LEN], to_buffer[MAX_X64_DECIMAL_STR_LEN];

    XDEBUG_TRACE1_7("in. xconn=%d, result_offset={%d, %d},"
            " result_length={%d, %d}, file_length={%d, %d}",
            xconn,
            MSUTILS::XI64Hi(&result_offset), MSUTILS::XI64Low(&result_offset),
            MSUTILS::XI64Hi(&result_length), MSUTILS::XI64Low(&result_length),
            MSUTILS::XI64Hi(&file_length), MSUTILS::XI64Low(&file_length));
    status = MS_STATUS_ERROR;
    entry_index = GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);

    XI64SetLong(&oneXI64, 0, 1U);

    entry = &m_entries[entry_index];
    entry->headers_container.Clear();
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
    header.u.m_response_status = read_status;
    entry->headers_container.Insert(&header);

    if (read_status == MS_STATUS_OK || read_status == MS_STATUS_NETWORK_PARTIAL)
    {
        ms_status = MSUTILS::XI64ToDecimalStr(offset_buffer, &result_offset, sizeof(offset_buffer));
        XERR_GO(ms_status == MS_STATUS_OK);

	/*generate range string*/
	memset(header.u.m_range, 0, 64);
	if (MSUTILS::XI64Hi(&result_length) != -1)
	{
	    XDEBUG_WARN1_0("Setting range using the format 'bytes=<offset>-<to>'");
            
	    XI64Add(&to_offset, &result_offset, &result_length);
            XI64Sub(&to_offset, &to_offset, &oneXI64);

            ms_status = MSUTILS::XI64ToDecimalStr(to_buffer, &to_offset, sizeof(to_buffer));
            XERR_GO(ms_status == MS_STATUS_OK);

	    snprintf(header.u.m_range, 
		     MAX_RANGE_HEADER_STRING_LENGTH,
		     "bytes=%s-%s", 
		     offset_buffer, 
		     to_buffer);
	}
	else
	{
	    XDEBUG_WARN1_0("Setting range using the format 'bytes=<offset>-'");
	    snprintf(header.u.m_range,
		     MAX_RANGE_HEADER_STRING_LENGTH,
		     "bytes=%s-", 
		     offset_buffer);
	}
	header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
	XDEBUG_TRACE2_1("range field value:%s", header.u.m_range);
	entry->headers_container.Insert(&header);
	
	if (MSUTILS::XI64Hi(&result_length) != -1)
	{
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
	    header.u.m_content_length = MSUTILS::XI64Low(&result_length);
	    entry->headers_container.Insert(&header);
	}
    }

    entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE;
    entry->current_action_callback = (void*)callback;
    entry->p_user_data = p_user_data;
    entry->net_layer->Send(&entry->headers_container);
    status = MS_STATUS_OK;
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
XCONNECTION MSCPP::NET_MANAGER::GetXConByCMID(_in_ int cm_id)
{
    XDEBUG_DEFINE_FUNC_INFO("MSCPP::NET_MANAGER::GetXConByCMID");
    int i;
    XDEBUG_TRACE2_1("given cm_id is 0x%X", cm_id);
    XCONNECTION xconn = XCONNECTION_INVALID;
    for(i=0; i<m_max_entries; i++)
    {
        if (m_entries[i].cm_id == cm_id)
        {
            xconn = m_entries[i].xconn;
            break;
        }
    }
    if (xconn == XCONNECTION_INVALID)
    {
        XDEBUG_WARN1_0("failed to find xconn");
    }
    else
    {
        XDEBUG_TRACE2_1("found xconn %d", xconn);
    }
    return xconn;
}

/*---------------------------------------------------------------------------*/
MSCPP::NET_MANAGER::NET_MANAGER(NET_CONNECTION_ENTRY * entries)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::NET_MANAGER");
    XDEBUG_TRACE2_0("in");
    int i;
    m_active_client_entries = 0;
    m_active_server_entries = 0;
    m_pending_server_entries = 0;
    m_entries = entries;

    m_error_messages_handler.is_valid = false;
    m_error_messages_handler.net_layer = NULL;
    m_error_messages_handler.http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    m_error_messages_handler.current_action_tag = NET_LAYER::E_NET_NFY_TYPE_INVALID;
    m_error_messages_handler.p_user_data = NULL;
    m_error_messages_handler.current_action_callback = NULL;
    m_error_messages_handler.error_status = MS_STATUS_OK;

    for(i=0; i<m_max_entries; i++)
    {
        m_entries[i].xconn = XCONNECTION_INVALID;
        m_entries[i].has_pending_recv = false;
        m_entries[i].net_layer = NULL;
        m_entries[i].net_layer_references = 0;
        m_entries[i].destination_ip[0] = 0x0;
        m_entries[i].source_url[0] = 0x0;

    }
}

/*---------------------------------------------------------------------------*/
MSCPP::NET_MANAGER::~NET_MANAGER(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::~NET_MANAGER");
    XDEBUG_TRACE2_0("in");
}

/*---------------------------------------------------------------------------*/
int MSCPP::NET_MANAGER::GetEntryIndexByXCon(_in_ XCONNECTION xconn)
{
    int i;
    for(i=0; i<m_max_entries; i++)
    {
        if (m_entries[i].xconn == xconn)
        {
            break;
        }
    }
    if (i == m_max_entries)
    {
        i = -1;
    }
    return i;
}


NET_LAYER *MSCPP::NET_MANAGER::GetNetLayerReference(_in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("MSCPP::NET_MANAGER::GetNetLayerReference");
    int entry_index;
    NET_LAYER * p_net_layer = NULL;
    XDEBUG_TRACE2_0("in");
    entry_index = GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);
    if (m_entries[entry_index].net_layer != NULL)
    {
        p_net_layer = m_entries[entry_index].net_layer;
        m_entries[entry_index].net_layer_references++;
        XDEBUG_TRACE2_1("current net_layer_references = %d", m_entries[entry_index].net_layer_references);
    }
    XDEBUG_EXIT_POINT:
    return p_net_layer;
}

void MSCPP::NET_MANAGER::ReleaseNetLayerReference(_in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("MSCPP::NET_MANAGER::ReleaseNetLayerReference");
    int entry_index;
    XDEBUG_TRACE2_0("in");
    entry_index = GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);
    if (m_entries[entry_index].net_layer != NULL)
    {
        m_entries[entry_index].net_layer_references--;
        XDEBUG_TRACE2_1("current net_layer_references = %d", m_entries[entry_index].net_layer_references);
/* reset the listener callback within http object */
	m_entries[entry_index].net_layer->ResetCallbackFunc(net_nfy_func,
						      (void*)&m_entries[entry_index]);
	m_entries[entry_index].net_layer->SetSendRecvTimeout(m_client_net_layer_timeout);
    }
    XDEBUG_EXIT_POINT:
    return;
}


void MSCPP::NET_MANAGER::SendRequestDoneCallback(
        _in_ MS_STATUS  status,
        _in_ MS_STATUS request_status,
        _in_ const XI64 offset,
        _in_ const XI64 length,
        _in_ const XI64 file_size,
        _in_ void       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_MANAGER::SendRequestDoneCallback");
    int entry_index;
    XCONNECTION xconn = (XCONNECTION)p_user_data;
    NET_CONNECTION_ENTRY *p_entry;
    NET_LAYER::NETWORK_CHUNK chunk;
    NET_MANAGER *net_mng = GetInstance();
    XI64 zero = {{0, 0}};

    XDEBUG_TRACE2_2("in,  xconn=%d, status=%s", xconn, MS_COMMON::StatusToString(status));
    entry_index = net_mng->GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);

    p_entry = &net_mng->m_entries[entry_index];
    p_entry->chunks_container.Clear();


    if(MS_STATUS_OK == status || MS_STATUS_NETWORK_PARTIAL == status)
    {
        chunk.m_buff_length = MSUTILS::XI64Low(&length);
        chunk.m_p_buff      = p_entry->p_pending_req_buff;
        p_entry->chunks_container.Insert(&chunk);
        if (p_entry->entry_type == E_NET_MANAGER_ENTRY_TYPE_CLIENT)
        {
            p_entry->pend_close = true;
        }
        p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_RECV_DONE;
        p_entry->current_action_callback = (void*)p_entry->pending_req_callback;
        p_entry->p_user_data = (void*)xconn;
        p_entry->net_layer->Recv(&p_entry->chunks_container);
    }
    else {
	XDEBUG_WARN1_1("status=%s, net_manager will try to get the data due to the error.", MS_COMMON::StatusToString(status));
        ((NET_MANAGER_IMPORT_READ_CB)p_entry->pending_req_callback)(
            xconn,
            status,
            p_entry->p_pending_req_buff,
            zero,
            zero,
            (void*)xconn);
    }
XDEBUG_EXIT_POINT:
    return ;

}


MS_STATUS MSCPP::NET_MANAGER::Read(
        _in_ XCONNECTION xconn,
        _in_ char *p_buff,
        _in_ XI64 offset,
        _in_ XI64 length,
        _in_ void *p_user_data,
        _in_ NET_MANAGER_IMPORT_READ_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("MSCPP::NET_MANAGER::Read");

    int entry_index;
    MS_STATUS status, ms_status;
    NET_CONNECTION_ENTRY *p_entry;
    NET_LAYER::NETWORK_HEADER header;
    XI64 oneXI64;
    XI64 to_offset = {{0, 0}};
    char offset_buffer[MAX_X64_DECIMAL_STR_LEN], to_buffer[MAX_X64_DECIMAL_STR_LEN];

    XDEBUG_TRACE2_0("in");

    status = MS_STATUS_ERROR;
    entry_index = GetEntryIndexByXCon(xconn);
    XERR_GO(-1 != entry_index);

    XI64SetLong(&oneXI64, 0, 1U);

    p_entry = &m_entries[entry_index];
    p_entry->headers_container.Clear();

    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
    p_entry->headers_container.Insert(&header);

    ms_status = MSUTILS::XI64ToDecimalStr(offset_buffer, &offset, sizeof(offset_buffer));
    XERR_GO(ms_status == MS_STATUS_OK);

    /*generate range string*/
    memset(header.u.m_range, 0, 64);
    if (MSUTILS::XI64Hi(&length) != -1)
    {
        XDEBUG_TRACE2_0("Setting range using the format 'bytes=<offset>-<to>'");
        XI64Add(&to_offset, &offset, &length);
        XI64Sub(&to_offset, &to_offset, &oneXI64);

        ms_status = MSUTILS::XI64ToDecimalStr(to_buffer, &to_offset, sizeof(to_buffer));
        XERR_GO(ms_status == MS_STATUS_OK);

        snprintf(header.u.m_range,
		 MAX_RANGE_HEADER_STRING_LENGTH,
		 "bytes=%s-%s", 
		 offset_buffer, 
		 to_buffer);
    }
    else
    {
        XDEBUG_WARN1_0("Setting range using the format 'bytes=<offset>-'");
        snprintf(header.u.m_range,
		 MAX_RANGE_HEADER_STRING_LENGTH,
		"bytes=%s-", 
		offset_buffer);
    }
    XDEBUG_TRACE2_6("offset={%d, %d}, length={%d, %d}, to_offset={%d, %d}",
            MSUTILS::XI64Hi(&offset), MSUTILS::XI64Low(&offset),
            MSUTILS::XI64Hi(&length), MSUTILS::XI64Low(&length),
            MSUTILS::XI64Hi(&to_offset), MSUTILS::XI64Low(&to_offset));
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
    XDEBUG_TRACE2_1("range field value:%s", header.u.m_range);
    p_entry->headers_container.Insert(&header);
    if (p_entry->entry_type == E_NET_MANAGER_ENTRY_TYPE_CLIENT)
    {
        p_entry->pend_close = true;
    }
    p_entry->pending_req_callback = callback;
    p_entry->p_pending_user_data = p_user_data;
    p_entry->p_pending_req_buff = p_buff;
    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
    p_entry->current_action_callback = (void*)SendRequestDoneCallback;
    p_entry->p_user_data = (void*)xconn;
    p_entry->net_layer->SendAndRecv(&p_entry->headers_container);
    status = MS_STATUS_OK;

    XDEBUG_EXIT_POINT:
    return status;
}


/*---------------------------------------------------------------------------*/
void NET_MANAGER::net_nfy_func(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_MANAGER::net_nfy_func");
    MS_STATUS status;
    XDEBUG_TRACE2_0("in");
    status = MS_STATUS_OK;
    switch(p_info->tag)
    {
        case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
            GetInstance()->HandleNetNfyOpenDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
            GetInstance()->HandleNetNfySendDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
            GetInstance()->HandleNetNfySendHeadersDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
            GetInstance()->HandleNetNfyRecvHeadersDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
            GetInstance()->HandleNetNfyCloseDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
            GetInstance()->HandleNetNfySendRecvHeadersDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
            GetInstance()->HandleNetNfyRecvDone(p_info);
            break;
        case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
            XDEBUG_TRACE1_1("in case E_NET_NFY_TYPE_CANCEL_DONE. status=%s", MS_COMMON::StatusToString(p_info->ms_status));
            break;
        case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
            XDEBUG_TRACE1_1("in case E_NET_NFY_TYPE_SET_OPT_DONE. status=%s", MS_COMMON::StatusToString(p_info->ms_status));
            break;
        case NET_LAYER::E_NET_NFY_TYPE_INVALID:
        case NET_LAYER::E_NET_NFY_TYPE_ERROR:
        case NET_LAYER::E_NET_NFY_TYPE_LAST:
            XDEBUG_ERR1_1("cannot handle net layer callback. NET_NFY_INFO_TYPE = %s", ConvertNetNfyInfoTypeToString(p_info->tag));
            status = MS_STATUS_ERROR;
            break;
    }
    if (status != MS_STATUS_OK)
    {
        XDEBUG_ERR1_1("failed to handle net layer callback. status = %s", MS_COMMON::StatusToString(status));
    }
    return;

}

/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfyOpenDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfyOpenDone");

    NET_CONNECTION_ENTRY *p_entry;

    XDEBUG_TRACE1_1("In, status=%s", MS_COMMON::StatusToString(p_info->ms_status));

    p_entry 		= (NET_CONNECTION_ENTRY*)p_info->p_user_data;

    MS_ASSERT(p_entry->current_action_tag == p_info->tag);

    p_entry->pend_close = false;

    /* calling back to the caller to report we're dome with ipening the net connection */
    ((NET_MANAGER_OPEN_CB)p_entry->current_action_callback)(p_info->ms_status, p_entry->p_user_data);

    if (p_entry->entry_type == E_NET_MANAGER_ENTRY_TYPE_SERVER)
    {
        /* Only in server connection type, the Open will happen after the a connection was made. */
        if (p_entry->has_pending_recv == true)
        {
            p_entry->has_pending_recv 	     = false;
            p_info->tag 		     = NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE;
            p_entry->current_action_tag      = NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE;
            p_entry->current_action_callback = (void*)p_entry->pending_recv_callback;
            p_entry->pending_recv_callback   = NULL;
            p_entry->p_user_data 	     = p_entry->p_pending_user_data;
            XDEBUG_TRACE1_0("calling net_nfy_func");
            net_nfy_func(p_info);
        }
        else
        {
	    XDEBUG_TRACE1_0("marking the 'p_entry->has_pending_recv' as *true*, for the next wait for request call");
            p_entry->has_pending_recv = true;
        }
    }
    else
    {
        CheckPendingClose(p_entry);
    }
}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfyCloseDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfyCloseDone");
    NET_CONNECTION_ENTRY *p_entry;
    XDEBUG_TRACE2_0("in");
    p_entry = (NET_CONNECTION_ENTRY*)p_info->p_user_data;
    MS_ASSERT(p_entry->current_action_tag == p_info->tag);
    p_entry->net_layer->~NET_LAYER();
    p_entry->net_layer = NULL;
    p_entry->net_layer_references = 0;
    ((NET_MANAGER_CLOSE_CB)p_entry->current_action_callback)(MS_STATUS_OK, p_entry->p_user_data);
}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfyRecvHeadersDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfyRecvHeadersDone");

    NET_CONNECTION_ENTRY 	*p_entry;
    XI64 			 offset_64, length_64;
    NET_LAYER::NETWORK_HEADER 	*p_header;
    NET_LAYER::NETWORK_HEADER 	 key_header;
    XBOOL 			 length_unspecified = XFALSE;
    MS_STATUS 			 read_status;

    char* p_url = NULL; /* the url to return in the callback */
    XBOOL is_url_valid   = XFALSE;  /* specifies if the URL is valid in the callback*/
    XBOOL is_range_valid = XFALSE;  /* is the range valid in the callback */

    XDEBUG_TRACE1_0("in");

    p_entry = (NET_CONNECTION_ENTRY*)p_info->p_user_data;
    MS_ASSERT(p_entry->current_action_tag == p_info->tag);

    XI64SetLong(&offset_64, 0, 0);
    XI64SetLong(&length_64, 0, 0);

    if (p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT)
    {
        XDEBUG_WARN1_0("status == MS_STATUS_NETWORK_TIMED_OUT. Returning to caller");
        ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_NETWORK_TIMED_OUT, 
								offset_64, 
								length_64, 
								length_unspecified, 
								is_range_valid,
								p_url,
								is_url_valid,
								p_entry->p_user_data);
        return;
    }
    else if(p_info->ms_status == MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED)
    {
        XDEBUG_WARN1_0("Connection closed by peer, ms_status == MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED");
        ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED, 
								offset_64, 
								length_64, 
								length_unspecified, 
								is_range_valid,
								p_url,
								is_url_valid,
								p_entry->p_user_data);
        return;
    }
    else if (p_info->ms_status != MS_STATUS_OK)
    {
        XDEBUG_WARN1_0("Connection err (e.g. tcp timeout). Returning to caller");
        ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(p_info->ms_status, 
								offset_64, 
								length_64, 
								length_unspecified, 
								is_range_valid,
								p_url,
								is_url_valid,
								p_entry->p_user_data);
        return;
    }
    else
    {
	/* just to suppress MISRA.IF.NO_ELSE warning */
    }


    /* get the request URL. there must be a URL for an http request */
    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST_URL;
    p_header = p_entry->headers_container.Find(&key_header);

    if (p_header != NULL)
    {
	switch(p_header->u.m_request_info.type)
	{
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_GET:
		key_header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
		p_header = p_entry->headers_container.Find(&key_header);
		if (NULL == p_header)
		{
		    
		    /* get the request URL. there must be a URL for an http request */
		    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST_URL;
		    p_header = p_entry->headers_container.Find(&key_header);
		    MS_ASSERT( p_header != NULL);
		    is_url_valid = XTRUE ;
		    p_url = p_header->u.m_request_info.m_p_request_url;
		    
		    if (NULL == p_header)
		    {
			XDEBUG_TRACE1_0("didn't find url in the net container");
		    }
		    
		    else
		    {
			XDEBUG_TRACE1_2("header tag = %s, header value = %s", p_header->ToString(), p_header->u.m_request_info.m_p_request_url);
		    }
		    
		    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
		    p_header = p_entry->headers_container.Find(&key_header);
		    
		    if (NULL == p_header)
		    {
			is_range_valid = XFALSE ; 
			XDEBUG_TRACE1_0("didn't find range header in the net container");
		    }
		    else
		    {
			is_range_valid = XTRUE ; 
			
			XDEBUG_TRACE1_2("header tag = %s, header value = %s", p_header->ToString(), p_header->u.m_range);
			
			read_status = ParseHTTPByteRange(p_header->u.m_range, &offset_64, &length_64, &length_unspecified);
			MS_ASSERT(read_status == MS_STATUS_OK);    
		    }
		    XDEBUG_TRACE1_4("request: offset [%d,%d], length [%d,%d]", 
				    XI64Hi(&offset_64), XI64Low(&offset_64), 
				    XI64Hi(&length_64), XI64Low(&length_64));
		    
		    ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_OK, 
									    offset_64, 
									    length_64, 
									    length_unspecified, 
									    is_range_valid,
									    p_url,
									    is_url_valid,
									    p_entry->p_user_data);
		    
		}
		else
		{
		    /* We got a keep-alive request - we shall response ok and wait again for requests */
		    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
		    
		    p_entry->headers_container.Clear();
		    
		    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
		    key_header.u.m_response_status = MS_STATUS_OK;
		    p_entry->headers_container.Insert(&key_header);
		    
		    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
		    key_header.u.m_keep_alive = XTRUE;
		    p_entry->headers_container.Insert(&key_header);
		    
		    p_entry->net_layer->SendAndRecv(&p_entry->headers_container);
		    XDEBUG_TRACE1_2("request: offset %d, length %d", MSUTILS::XI64Low(&offset_64), MSUTILS::XI64Low(&length_64));
		}
		
		break;
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_HEAD:
		    /* We got a keep-alive request - we shall response ok and wait again for requests */
		    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
		    
		    p_entry->headers_container.Clear();
		    
		    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
		    key_header.u.m_response_status = MS_STATUS_OK;
		    p_entry->headers_container.Insert(&key_header);
		    
		    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
		    key_header.u.m_keep_alive = XTRUE;
		    p_entry->headers_container.Insert(&key_header);
		    
		    p_entry->net_layer->SendAndRecv(&p_entry->headers_container);
		    XDEBUG_TRACE1_2("request: offset %d, length %d", MSUTILS::XI64Low(&offset_64), MSUTILS::XI64Low(&length_64));
		break;
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_POST:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_PUT:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_DELETE:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_TRACE:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_OPTIONS:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_CONNECT:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_PATCH:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_INVALID:
	    case NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_LAST:
		XDEBUG_WARN1_0("Connection err (unexpected HTTP request). Returning to caller");
		((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_ERROR, 
									offset_64, 
									length_64, 
									length_unspecified, 
									is_range_valid,
									p_url,
									is_url_valid,
									p_entry->p_user_data);
		
		break;
	}
    }
    else
    {
	XDEBUG_WARN1_0("Connection err (not an HTTP request). Returning to caller");
	((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_ERROR, 
								offset_64, 
								length_64, 
								length_unspecified, 
								is_range_valid,
								p_url,
								is_url_valid,
								p_entry->p_user_data);
    }
}

/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfySendHeadersDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfySendHeadersDone");
    NET_CONNECTION_ENTRY *p_entry;
    XDEBUG_TRACE2_0("in");
    p_entry = (NET_CONNECTION_ENTRY*)p_info->p_user_data;
    MS_ASSERT(p_entry->current_action_tag == p_info->tag);
    ((NET_MANAGER_WRITE_CB)p_entry->current_action_callback)(p_info->ms_status, p_entry->p_user_data);
}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfySendRecvHeadersDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfySendRecvHeadersDone");
    NET_CONNECTION_ENTRY *p_entry;
    XI64 offset64 = {{0, 0}}, length64 = {{0, 0}}, file_size64 = {{0, 0}};
    XBOOL length_unspecified = XFALSE;
    MS_STATUS read_status;
    NET_LAYER::NETWORK_HEADER key_header, *p_requested_header;

    char* p_url = NULL; /* the url to return in the callback */
    XBOOL is_url_valid   = XFALSE;  /* specifies if the URL is valid in the callback*/ 
    XBOOL is_range_valid = XFALSE;  /* is the range valid in the callback */
		
    p_entry = (NET_CONNECTION_ENTRY*)p_info->p_user_data;
    p_entry->pend_close = false;
    
    XDEBUG_TRACE2_1("in, xconn=%d", (XCONNECTION)p_info->p_user_data);
    MS_ASSERT(p_entry->current_action_tag == p_info->tag);

    if (p_entry->entry_type == E_NET_MANAGER_ENTRY_TYPE_CLIENT)
    {
	if (p_info->ms_status == MS_STATUS_OK ||
	    p_info->ms_status == MS_STATUS_NETWORK_PARTIAL )
	{
	    
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
	    if ((p_requested_header = p_entry->headers_container.Find(&key_header)) == NULL)
	    {
		MS_ASSERT_ZERO("failed to find range header!!!");
	    }
	    else
	    {
        read_status = ParseHTTPByteRange(p_requested_header->u.m_range, &offset64, &length64, &length_unspecified);
	MS_ASSERT(read_status == MS_STATUS_OK);

	XDEBUG_TRACE2_5("parse range header: str=%s, offset[%d,%d], length[%d,%d]", 
			p_requested_header->u.m_range,
			XI64Hi(&offset64), XI64Low(&offset64), 
			XI64Hi(&length64), XI64Low(&length64));
	    }
	}
	else
	{
	    XDEBUG_WARN1_1("SendAndRecv status = %s", MS_COMMON::StatusToString(p_info->ms_status));
	}
	((NET_MANAGER_REQUEST_CB)p_entry->current_action_callback)(
            p_info->ms_status,
            p_info->ms_status,
            offset64,
            length64,
            file_size64,
            p_entry->p_user_data);

        CheckPendingClose(p_entry);
    }
    else
    {
	if (p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT)
	{
	    XDEBUG_WARN1_0("status == MS_STATUS_NETWORK_TIMED_OUT. Returning to caller");
	    ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_NETWORK_TIMED_OUT, 
								    offset64, 
								    length64, 
								    length_unspecified, 
								    is_range_valid,
								    p_url,
								    is_url_valid,
								    p_entry->p_user_data);
	    return;
	}
	else if(p_info->ms_status == MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED)
	{
	    XDEBUG_WARN1_0("Connection closed by peer, ms_status == MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED");
	    ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED, 
								    offset64, 
								    length64, 
								    length_unspecified, 
								    is_range_valid,
								    p_url,
								    is_url_valid,
								    p_entry->p_user_data);
	    return;
	}
	else if (p_info->ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_0("Connection err (e.g. tcp timeout). Returning to caller");
	    ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(p_info->ms_status, 
								    offset64, 
								    length64, 
								    length_unspecified, 
								    is_range_valid,
								    p_url,
								    is_url_valid,
								    p_entry->p_user_data);
	    return;
	}
	else
	{
	    /* just to suppress MISRA.IF.NO_ELSE warning */
	}
	
	key_header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
	p_requested_header = p_entry->headers_container.Find(&key_header);
	if (NULL == p_requested_header)
	{
	    /* get the request URL. there must be a URL for an http request */
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST_URL;
	    p_requested_header = p_entry->headers_container.Find(&key_header);
	    MS_ASSERT( p_requested_header != NULL); 
	    is_url_valid = XTRUE ; 
	    p_url = p_requested_header->u.m_request_info.m_p_request_url; 

	    /* get the range headers. */ 
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
	    p_requested_header = p_entry->headers_container.Find(&key_header);
	    
	    if (NULL == p_requested_header)
	    {
		is_range_valid = XFALSE ; 
	    }
	    else
	    {
		is_range_valid = XTRUE ; 
		XDEBUG_TRACE2_2("header tag = %s, header value = %s", p_requested_header->ToString(), p_requested_header->u.m_range);
		
		read_status = ParseHTTPByteRange(p_requested_header->u.m_range, &offset64, &length64, &length_unspecified);
		MS_ASSERT(read_status == MS_STATUS_OK);
		
		XDEBUG_TRACE2_5("parse range header: str=%s, offset[%d,%d], length[%d,%d]", 
				p_requested_header->u.m_range,
				XI64Hi(&offset64), XI64Low(&offset64), 
				XI64Hi(&length64), XI64Low(&length64));
		
	    }
	    /* at this point we know that the HTTP request that came was a request for range. */
	    ((NET_MANAGER_READ_CB)p_entry->current_action_callback)(MS_STATUS_OK, 
								    offset64, 
								    length64, 
								    length_unspecified, 
								    is_range_valid,
								    p_url, 
								    is_url_valid,
								    p_entry->p_user_data);
	}
	else
	{
	    /* We got a keep-alive request - we shall response ok and wait again for requests */
	    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
	    
	    p_entry->headers_container.Clear();
	    
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    key_header.u.m_response_status = MS_STATUS_OK;
	    p_entry->headers_container.Insert(&key_header);
	    
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
	    key_header.u.m_keep_alive = XTRUE;
	    p_entry->headers_container.Insert(&key_header);
	    
	    p_entry->net_layer->SendAndRecv(&p_entry->headers_container);
	}
	
    }
}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfyRecvDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfyRecvDone");
    NET_CONNECTION_ENTRY *p_entry;

    XI64 actual_length = {{0, 0}}, file_size = {{0, 0}};
    XDEBUG_TRACE2_0("in");
    p_entry = (NET_CONNECTION_ENTRY*)p_info->p_user_data;
    MS_ASSERT(p_entry->current_action_tag == p_info->tag);

    p_entry->pend_close = false;

    XDEBUG_TRACE2_2("p_info: size=%d, status=%d", p_info->actual_size, MS_COMMON::StatusToString(p_info->ms_status));
    XI64SetLong(&actual_length, 0, p_info->actual_size);
    ((NET_MANAGER_IMPORT_READ_CB)p_entry->current_action_callback)(
            (XCONNECTION)p_info->p_user_data,
            p_info->ms_status,
            p_entry->p_pending_req_buff,
            actual_length,
            file_size,
            p_entry->p_user_data);

    CheckPendingClose(p_entry);
}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfySendDone(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::HandleNetNfySendDone");
    NET_CONNECTION_ENTRY *p_entry;
    XDEBUG_TRACE2_0("in");
    p_entry = (NET_CONNECTION_ENTRY*)p_info->p_user_data;
    MS_ASSERT(p_entry->current_action_tag == p_info->tag);
    ((NET_MANAGER_WRITE_CB)p_entry->current_action_callback)(p_info->ms_status, p_entry->p_user_data);
}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfySetOptDone(NET_LAYER::NET_NFY_INFO *p_info)
{

}
/*---------------------------------------------------------------------------*/
void NET_MANAGER::HandleNetNfyCancelDone(NET_LAYER::NET_NFY_INFO *p_info)
{

}

/*---------------------------------------------------------------------------*/
const char * ConvertNetNfyInfoTypeToString(NET_LAYER::NET_NFY_INFO_TYPE info_type)
{
    switch(info_type)
    {
        case NET_LAYER::E_NET_NFY_TYPE_INVALID:
            return "E_NET_NFY_TYPE_INVALID";
        case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
            return "E_NET_NFY_TYPE_RECV_HEADERS_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
            return "E_NET_NFY_TYPE_RECV_HEADERS_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
            return "E_NET_NFY_TYPE_SEND_HEADERS_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
            return "E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
            return "E_NET_NFY_TYPE_RECV_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
            return "E_NET_NFY_TYPE_SEND_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
            return "E_NET_NFY_TYPE_SET_OPT_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
            return "E_NET_NFY_TYPE_CANCEL_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
            return "E_NET_NFY_TYPE_CLOSE_DONE";
        case NET_LAYER::E_NET_NFY_TYPE_ERROR:
            return "E_NET_NFY_TYPE_ERROR";
        case NET_LAYER::E_NET_NFY_TYPE_LAST:
            return "E_NET_NFY_TYPE_LAST";
    }
    return "unknown info type";
}

/*---------------------------------------------------------------------------*/
static MS_STATUS ParseHTTPByteRange(const char * source, XI64 * p_from, XI64 * p_length, XBOOL *p_length_unspecified)
{
    MS_STATUS ms_status = MS_STATUS_ERROR;
    const char *pos;
    XI64 to64, one64;

    XDEBUG_DEFINE_FUNC_INFO("ParseHTTPByteRange");
    XDEBUG_TRACE2_1("given string is '%s'", source);

    XI64SetLong(&one64, 0, 1U);

    XI64SetLong(p_from, 0, 0U);
    XI64SetLong(p_length, -1, 0U);
    *p_length_unspecified = XTRUE;

    /* Skip the pre-amble */
    if ((pos = strstr(source, "bytes")) != 0)
    {
        /* if the format is 'bytes=<from>-<to>*/
        /* if the format is 'bytes <from>-<to>*/
        pos += strlen("bytes=");
    }       
    else
    {
        /* if the format is '<from>-<to>*/
        pos = source;
    }

    /* Read the "from" field */
    ms_status = MSUTILS::DecimalStrToXI64(pos, p_from, &pos);
    XERR_GO(ms_status == MS_STATUS_OK);

    /* Read the "to" field if present */
    if ((pos = strchr(pos, '-')) != 0)
    {
        pos++;
        ms_status = MSUTILS::DecimalStrToXI64(pos, &to64, NULL);
        if (ms_status == MS_STATUS_OK)
        {
            XI64Sub(p_length, &to64, p_from);
            XI64Add(p_length, p_length, &one64);
            *p_length_unspecified = XFALSE;
        }
    }

    ms_status = MS_STATUS_OK;

    XDEBUG_EXIT_POINT:
    return ms_status;       
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/

/* New API section */
/*---------------------------------------------------------------------------*/
/*Add entry by <ip, uri>*/
MS_STATUS NET_MANAGER::AddServerEntryEx(
        _out_ NET_MANAGER_ENTRY_HANDLE * p_handle,
        _in_ const char * ip,
        _in_ const char * uri)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::AddServerEntryEx");
    MS_STATUS status;
    int i, new_entry_index;
    bool string_was_copied;
#ifdef NET_MANAGER_RECORD_TO_FILE
    char file_name_buff[64];
#endif /*  NET_MANAGER_RECORD_TO_FILE */
    status = MS_STATUS_ERROR;
    new_entry_index = -1;

    XERR_GO(m_pending_server_entries < m_max_pending_server_entries);

    XDEBUG_TRACE1_2("in: ip=%s, uri=%s", ip, uri);
    for(i = 0; i <m_max_entries; i++)
    {
        XERR_GO(!((strcmp(m_entries[i].destination_ip, ip)) == 0
		  && (strncmp(m_entries[i].source_url, uri, MS_MAX_HTTP_URL_LEN)) == 0));
        if ( (new_entry_index == -1)
                && (m_entries[i].destination_ip[0] == 0x0) && (XCONNECTION_INVALID == m_entries[i].xconn) )
        {
            new_entry_index = i;

        }
    }
    XERR_GO(new_entry_index != -1);



    /* knowing that there's an available entry and that there's no other entry with the same 
       parameters, we can set the parameters to the available entry */
    m_entries[new_entry_index].xconn = XCONNECTION_INVALID;
    m_entries[new_entry_index].has_pending_recv = false;
    m_entries[new_entry_index].current_action_callback = NULL;
    m_entries[new_entry_index].current_action_tag = NET_LAYER::E_NET_NFY_TYPE_INVALID;
    m_entries[new_entry_index].net_layer_references = 0;
	m_entries[new_entry_index].net_layer = NULL;
    m_entries[new_entry_index].http_conn_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    m_entries[new_entry_index].entry_type = E_NET_MANAGER_ENTRY_TYPE_SERVER;
    m_entries[new_entry_index].has_pending_close = false;
    m_entries[new_entry_index].pend_close = false;

    string_was_copied = MSUTILS::SafeStringCopy(m_entries[new_entry_index].destination_ip,
						   ip,
						   INET_ADDRSTRLEN + 1);
    MS_ASSERT(string_was_copied == true);

    string_was_copied = MSUTILS::SafeStringCopy(m_entries[new_entry_index].source_url,
						   uri,
						   MS_MAX_HTTP_URL_LEN + 1); 
    MS_ASSERT(string_was_copied == true);

    m_pending_server_entries++;
    status = MS_STATUS_OK;

    XDEBUG_EXIT_POINT:
    if (status == MS_STATUS_OK)
    {
        *p_handle = &(m_entries[new_entry_index]);
        XDEBUG_TRACE1_2("New entry index is %d, handle=%p", new_entry_index, *p_handle);
    }
    else
    {
        XDEBUG_WARN1_0("failed to add entry");
    }
#ifdef NET_MANAGER_RECORD_TO_FILE
    if (status == MS_STATUS_OK)
    {
        sprintf(file_name_buff, disk_record_name_format, xconn, g_record_id_gen++);
        m_entries[new_entry_index].m_disk_record = fopen(file_name_buff, "w");
    }
#endif /* NET_MANAGER_RECORD_TO_FILE */
    return status;
}

/*---------------------------------------------------------------------------*/
/* Add an xconn to the entry */
MS_STATUS NET_MANAGER::AddEntryXconn(
        _in_ NET_MANAGER_ENTRY_HANDLE handle,
        _in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::AddEntryXconn");
    NET_MANAGER::NET_CONNECTION_ENTRY * p_entry = (NET_MANAGER::NET_CONNECTION_ENTRY*)handle;
    MS_STATUS ms_status = MS_STATUS_ERROR;
    ITEM *p_item = ITEM_MGR::GetItemByXcon(xconn);
    XDEBUG_TRACE1_0("In");

    XERR_GO(m_active_server_entries < m_max_active_server_entries);
    
 
    p_entry->xconn = xconn;
    p_entry->net_layer->SetParentTraceAssociation(p_item);
    m_active_server_entries++;
    m_pending_server_entries--;

    ms_status = MS_STATUS_OK;

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
/* Find an entry by <ip, uri> */
MS_STATUS NET_MANAGER::GetEntryHandleByIpUri(
        _out_ NET_MANAGER_ENTRY_HANDLE * p_handle,
        _in_ const char * ip,
        _in_ const char * uri)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::GetEntryHandleByIpUri");
    MS_STATUS status;
    int i;
    status = MS_STATUS_ERROR;
    XDEBUG_TRACE2_2("in: ip=%s, uri=%s", ip, uri);
    for(i = 0; i <m_max_entries; i++)
    {
        if ((strncmp(m_entries[i].destination_ip, ip, INET6_ADDRSTRLEN+1)) == 0
                && (strncmp(m_entries[i].source_url, uri, MS_MAX_HTTP_URL_LEN)) == 0)
        {
            *p_handle = &(m_entries[i]);
            status = MS_STATUS_OK;
        }
    }
    if (status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_2("Failed to find an entry with ip=%s, uri=%s", ip, uri);
    }
    return status;
}

/*---------------------------------------------------------------------------*/
/* Find an entry by <xconn> */
MS_STATUS NET_MANAGER::GetEntryHandleByXconn(
        _out_ NET_MANAGER_ENTRY_HANDLE * p_handle,
        _in_ XCONNECTION xconn)
{
    int i;
    MS_STATUS ms_status = MS_STATUS_ERROR;
    for(i = 0; i <m_max_entries; i++)
    {
        if (m_entries[i].xconn == xconn)
        {
            ms_status = MS_STATUS_OK;
            *p_handle = &m_entries[i];
            break;
        }
    }
    return ms_status;
}

MS_STATUS NET_MANAGER::GetEntryXconn(
        _in_ NET_MANAGER_ENTRY_HANDLE handle,
        _out_  XCONNECTION *p_xconn)
{
    NET_MANAGER::NET_CONNECTION_ENTRY * p_entry = (NET_MANAGER::NET_CONNECTION_ENTRY*)handle;
    *p_xconn = p_entry->xconn;
    return MS_STATUS_OK;
}

MS_STATUS NET_MANAGER::GetEntryHTTPSERVERHandle(
        _in_ NET_MANAGER_ENTRY_HANDLE handle,
        _out_ HTTPSERVER_API_Connection_t *p_conn_handle)
{
    NET_MANAGER::NET_CONNECTION_ENTRY * p_entry = (NET_MANAGER::NET_CONNECTION_ENTRY*)handle;
    *p_conn_handle = p_entry->http_conn_handle;
    return MS_STATUS_OK;
}

MS_STATUS NET_MANAGER::NotifyRequestStatusEx(
        _in_ NET_MANAGER_ENTRY_HANDLE handle,
        _in_ MS_STATUS read_status,
        _in_ XI64 result_offset,
        _in_ XI64 result_length,
        _in_ XI64 file_length,
        _in_ void *p_user_data,
        _in_ NET_MANAGER_WRITE_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::NotifyRequestStatusEx");
    MS_STATUS status, ms_status;
    NET_CONNECTION_ENTRY *p_entry;
    NET_LAYER::NETWORK_HEADER header;
    XI64 to_offset;
    XI64 oneXI64;
    char offset_buffer[MAX_X64_DECIMAL_STR_LEN], to_buffer[MAX_X64_DECIMAL_STR_LEN];

    XDEBUG_TRACE2_7("in. handle=%p, result_offset={%d, %d},"
            " result_length={%d, %d}, file_length={%d, %d}",
            handle,
            MSUTILS::XI64Hi(&result_offset), MSUTILS::XI64Low(&result_offset),
            MSUTILS::XI64Hi(&result_length), MSUTILS::XI64Low(&result_length),
            MSUTILS::XI64Hi(&file_length), MSUTILS::XI64Low(&file_length));
    status = MS_STATUS_ERROR;

    XI64SetLong(&oneXI64, 0, 1U);

    p_entry = (NET_CONNECTION_ENTRY*)handle;
    p_entry->headers_container.Clear();
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
    header.u.m_response_status = read_status;
    p_entry->headers_container.Insert(&header);


    if(read_status == MS_STATUS_OK || read_status == MS_STATUS_NETWORK_PARTIAL)
    {
        ms_status = MSUTILS::XI64ToDecimalStr(offset_buffer, &result_offset, sizeof(offset_buffer));
        XERR_GO(ms_status == MS_STATUS_OK);

	/*generate range string*/
	memset(header.u.m_range, 0, 64);
	if (MSUTILS::XI64Hi(&result_length) != -1)
	{
	    XDEBUG_WARN1_0("Setting range using the format 'bytes=<offset>-<to>'");

	    XI64Add(&to_offset, &result_offset, &result_length);
            XI64Sub(&to_offset, &to_offset, &oneXI64);

            ms_status = MSUTILS::XI64ToDecimalStr(to_buffer, &to_offset, sizeof(to_buffer));
            XERR_GO(ms_status == MS_STATUS_OK);

            snprintf(header.u.m_range,
		     MAX_RANGE_HEADER_STRING_LENGTH,
		     "bytes=%s-%s", 
		     offset_buffer, 
		     to_buffer);
	}
	else
	{
	    XDEBUG_WARN1_0("Setting range using the format 'bytes=<offset>-'");
	    snprintf(header.u.m_range,
		     MAX_RANGE_HEADER_STRING_LENGTH,
		    "bytes=%s-", 
		     offset_buffer);
	}
	header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
	XDEBUG_TRACE1_1("range field value:%s", header.u.m_range);
	p_entry->headers_container.Insert(&header);
	
	if (MSUTILS::XI64Hi(&result_length) != -1)
	{
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
	    header.u.m_content_length = MSUTILS::XI64Low(&result_length);
	    p_entry->headers_container.Insert(&header);
	}
    }
    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE;
    p_entry->current_action_callback = (void*)callback;
    p_entry->p_user_data = p_user_data;
    p_entry->net_layer->Send(&p_entry->headers_container);
    status = MS_STATUS_OK;

    XDEBUG_EXIT_POINT:
    return status;
}

MS_STATUS NET_MANAGER::OpenNetConnectionEx(
        _in_ NET_MANAGER_ENTRY_HANDLE handle,
        _in_ int data_socket_fd,
        _in_ HTTPSERVER_API_Connection_t conn_handle,
        _in_ NETWORK_LAYER_TYPE con_type,
        _in_ const char *range_raw_data,
        _in_ void *p_user_data,
        _in_ NET_MANAGER_OPEN_CB cb)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::OpenNetConnectionEx");
    NET_CONNECTION_ENTRY     *p_entry;
    MS_STATUS                 status;
    NET_LAYER::NETWORK_HEADER stub_range_header;
    SYSTEM_STATUS             sys_status ; 
    char                     *p_url_from_httpserver; 
    size_t                    url_length; 


    XDEBUG_TRACE1_1("in, handle=%p", handle);

    status = MS_STATUS_OK;
    p_entry = (NET_CONNECTION_ENTRY*)handle;

    /* sanity check for the net layer type */
    MS_ASSERT((con_type >= E_NETWORK_LAYER_TYPE_INVALID) && (con_type <= E_NETWORK_LAYER_TYPE_LAST));

    switch(con_type)
    {
        case E_NETWORK_LAYER_TYPE_HTTP:
#ifdef MS_STREAM_EXPORT_FUSION
	    if (p_entry->net_layer == NULL)
	    {
		p_entry->net_layer = (NET_LAYER*)&p_entry->net_layer_inplace_buffer;
		new (p_entry->net_layer)HTTP_NET_LAYER(data_socket_fd, (void*)conn_handle, net_nfy_func, (void*)handle, NULL);
		p_entry->net_layer_references = 1;
	    }
	    else
	    {
		status = MS_STATUS_ERROR;
		XDEBUG_WARN1_0("Can't open connection, the entry already has a valid net_layer");
	    }
#else
            status = MS_STATUS_ERROR;
            XERR_GO(status == MS_STATUS_OK);
#endif
            break;
        case E_NETWORK_LAYER_TYPE_INVALID:
        case E_NETWORK_LAYER_TYPE_FLM:
        case E_NETWORK_LAYER_TYPE_UDP:
        case E_NETWORK_LAYER_TYPE_VQE:
        case E_NETWORK_LAYER_TYPE_LAST:
	    status = MS_STATUS_ERROR;
            MS_ASSERT_ZERO("unsupported net layer type");
            break;
    }
    if (status == MS_STATUS_OK)
    {
	bool string_was_copied;
	p_entry->http_conn_handle = conn_handle;
        p_entry->current_action_callback = (void*)cb;
        p_entry->p_user_data = p_user_data;
        p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE;
        p_entry->headers_container.Clear();
        stub_range_header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;

	string_was_copied = MSUTILS::SafeStringCopy(stub_range_header.u.m_range, 
						       range_raw_data, 
						       MAX_RANGE_HEADER_STRING_LENGTH + 1);

	if (string_was_copied == false)
	{
	    XDEBUG_ERR1_0("Failed to copy range string, string is too long");
	    XERR_RAISE(status, MS_STATUS_ERROR);
	}
	p_entry->headers_container.Insert(&stub_range_header);

	sys_status = HTTPSERVER_API_GetPath(conn_handle,
					    &p_url_from_httpserver,
					    &url_length);
	XDEBUG_ASSERT(SYSTEM_STATUS_IS_OK(sys_status)); 

	stub_range_header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST_URL; 
	stub_range_header.u.m_request_info.type = NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_GET;
	stub_range_header.u.m_request_info.m_p_request_url = p_entry->net_layer->GetRequestUrlBuffer(); 	    
	string_was_copied = MSUTILS::SafeStringCopy(stub_range_header.u.m_request_info.m_p_request_url, 
						       p_url_from_httpserver, 
						       url_length + 1);	
	if (string_was_copied == false)
	{
	    XDEBUG_ERR1_0("Failed to copy url string, string is too long");
	    XERR_RAISE(status, MS_STATUS_ERROR);
	}

	XDEBUG_TRACE1_1("saving the URL in net_layer. url=%s", stub_range_header.u.m_request_info.m_p_request_url);
	
	p_entry->headers_container.Insert(&stub_range_header);
	
	p_entry->net_layer->SetSendRecvTimeout(m_server_net_layer_timeout);
	
	p_entry->pend_close = true;
	p_entry->net_layer->Open();
    }
XDEBUG_EXIT_POINT:
    return status;
}

MS_STATUS NET_MANAGER::CloseNetConnectionEx(
        _in_ NET_MANAGER_ENTRY_HANDLE handle,
        _in_ void * p_user_data,
        _in_ NET_MANAGER_CLOSE_CB cb)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::CloseNetConnectionEx");
    MS_STATUS status = MS_STATUS_ERROR;
    NET_CONNECTION_ENTRY *p_entry;
    XDEBUG_TRACE1_0("in");
    p_entry = (NET_CONNECTION_ENTRY*)handle;

    XERR_GO(NULL != p_entry->net_layer);
    XERR_GO(1 == p_entry->net_layer_references);
    p_entry->current_action_callback = (void*)cb;
    p_entry->p_user_data = p_user_data;
    p_entry->current_action_tag = NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE;
    p_entry->net_layer->Close();
    status = MS_STATUS_OK;
    XDEBUG_EXIT_POINT:
    return status;
}

MS_STATUS NET_MANAGER::RemoveEntryEx(_in_ NET_MANAGER_ENTRY_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::RemoveEntryEx");
    MS_STATUS status = MS_STATUS_OK;
    NET_CONNECTION_ENTRY *p_entry;
    XDEBUG_TRACE1_0("in");
    p_entry = (NET_CONNECTION_ENTRY*)handle;
    switch(p_entry->entry_type)
    {
        case E_NET_MANAGER_ENTRY_TYPE_SERVER:
            if (p_entry->xconn == XCONNECTION_INVALID)
            {
                m_pending_server_entries--;
            }
            else
            {
                m_active_server_entries--;
            }
            break;
        case E_NET_MANAGER_ENTRY_TYPE_CLIENT:
            m_active_client_entries--;
            break;
        case E_NET_MANAGER_ENTRY_TYPE_INVALID:
        case E_NET_MANAGER_ENTRY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid entry type");
            break;
    }
    p_entry->xconn = XCONNECTION_INVALID;
    p_entry->has_pending_recv = false;
    p_entry->destination_ip[0] = 0x0;
    p_entry->source_url[0] = 0x0;

#ifdef NET_MANAGER_RECORD_TO_FILE
    if (p_entry->m_disk_record != NULL)
    {
        fclose(p_entry->m_disk_record);
        p_entry->m_disk_record = NULL;
    }
#endif /* NET_MANAGER_RECORD_TO_FILE */
    return status;
}

MS_STATUS NET_MANAGER::NotifyRequestStatusError(
            _in_ int socket_fd,
            _in_ HTTPSERVER_API_Connection_t conn_handle,
	    _in_ MS_STATUS status,
            _in_ void *p_user_data,
            _in_ NET_MANAGER_WRITE_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_MANAGER::NotifyRequestStatusError");
    MS_STATUS ms_status = MS_STATUS_OK;
    XERR_GO(m_error_messages_handler.is_valid == false);
    m_error_messages_handler.is_valid = true;
    m_error_messages_handler.error_status = status;
    m_error_messages_handler.net_layer = (NET_LAYER*)&m_error_messages_handler.net_layer_inplace_buffer;
#ifdef MS_STREAM_EXPORT_FUSION
	new (m_error_messages_handler.net_layer)HTTP_NET_LAYER(socket_fd, (void*)conn_handle, net_error_massages_nfy_func, (void*)&m_error_messages_handler, NULL);
#else
    XDEBUG_ERR1_0("MS_STREAM_EXPORT_FUSION is not defined, cannot create error_message_handler");
    ms_status = MS_STATUS_ERROR;
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* MS_STREAM_EXPORT_FUSION */
    m_error_messages_handler.http_conn_handle = conn_handle;
    m_error_messages_handler.current_action_callback = (void*)callback;
    m_error_messages_handler.p_user_data = p_user_data;
    m_error_messages_handler.current_action_tag = NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE;
    m_error_messages_handler.headers_container.Clear();
    m_error_messages_handler.net_layer->Open();
    XDEBUG_EXIT_POINT:
    return ms_status;
}

void NET_MANAGER::net_error_massages_nfy_func(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NET_MANAGER::net_error_messages_nfy_func");
    MS_STATUS status;
    NET_MANAGER *p_net_manager_instance = GetInstance();
    NET_LAYER::NETWORK_HEADER header;
    XDEBUG_TRACE1_0("in");
    status = MS_STATUS_ERROR;
    switch(p_info->tag)
    {
        case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
            p_net_manager_instance->m_error_messages_handler.headers_container.Clear();
            status = MS_STATUS_OK;
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    header.u.m_response_status = p_net_manager_instance->m_error_messages_handler.error_status;
	    p_net_manager_instance->m_error_messages_handler.headers_container.Insert(&header);

	    p_net_manager_instance->m_error_messages_handler.current_action_tag = NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE;
	    p_net_manager_instance->m_error_messages_handler.net_layer->Send(&p_net_manager_instance->m_error_messages_handler.headers_container);
            status = MS_STATUS_OK;
            break;
        case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
	    p_net_manager_instance->m_error_messages_handler.current_action_tag = NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE;
	    p_net_manager_instance->m_error_messages_handler.net_layer->Close();
            status = MS_STATUS_OK;
            break;
        case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
	    p_net_manager_instance->m_error_messages_handler.is_valid = false;
	    ((NET_MANAGER_WRITE_CB)p_net_manager_instance->m_error_messages_handler.current_action_callback)(
		MS_STATUS_OK, 
		p_net_manager_instance->m_error_messages_handler.p_user_data);

            status = MS_STATUS_OK;
            break;
        case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
        case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
        case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
        case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
        case NET_LAYER::E_NET_NFY_TYPE_INVALID:
        case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
        case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
        case NET_LAYER::E_NET_NFY_TYPE_ERROR:
        case NET_LAYER::E_NET_NFY_TYPE_LAST:
            XDEBUG_ERR1_1("cannot handle net layer callback. NET_NFY_INFO_TYPE = %s", ConvertNetNfyInfoTypeToString(p_info->tag));
            break;
    }
    if (status != MS_STATUS_OK)
    {
        XDEBUG_ERR1_1("failed to handle net layer callback. status = %s", MS_COMMON::StatusToString(status));
    }
    return;

}



/* End of the new API section */

