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

/** @addtogroup fusion_http_net_layer fusion_http_net_layer
 * @{
 */
/**
 * 
 * @file   fusion_http_net_layer.cpp
 * @author Amiel Fisher
 * @date   Tue Oct 4 15:35:55 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/fusion_http_net_layer.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <string.h>       /* strlen */
#include <stdlib.h>   /* for atoi */

#ifdef LIBCURL_ENABLE_IP_SECURE_SOCKETS
#include <openssl/ssl.h>
#endif

/* project include files */		
extern "C"{				    
#include "ms_xdebug.h"
#include "ms_port.h"
#include "config_mgr.h"

}
/*****************************************************************************\
\Constants
\*****************************************************************************/
#define IS_STR_EQ(str1,str2)		(!strncmp( str1, str2, strlen(str2) ))
#define HTTP_PREFIX_LOWER_CASE	"http:"
#define HTTP_PREFIX_UPPER_CASE	"HTTP:"
#define HTTPS_PREFIX_LOWER_CASE	"https:"
#define HTTPS_PREFIX_UPPER_CASE	"HTTPS:"
#include "ms_utils.hpp"
#include "ms_common.hpp"
#include "fusion_http_net_layer.hpp"
#include "event_mgr.hpp"
using namespace MSCPP;
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/


/** @} end addtogroup http_network_reader
 */

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FUSION_HTTP_NET_LAYER_FILE_ID, "FUSION_HTTP_NET_LAYER");


/*****************************************************************************\
\ variables
\*****************************************************************************/


HTTP_API_ASYNC_Handle_t* 	FUSION_HTTP_NET_LAYER::HttplibQueueHandleArray[];
bool                            FUSION_HTTP_NET_LAYER::WasInitialized;
int FUSION_HTTP_NET_LAYER::s_num_of_net_layers_created;
#define MS_HEADER_PREFIX "MS_Prefix."

FUSION_HTTP_NET_LAYER::MappedHeader FUSION_HTTP_NET_LAYER::MappingHeaders[] =
{
    {E_NETWORK_HEADER_INVALID, "invalid"},
    {E_NETWORK_HEADER_RANGE, "Content-Range"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CONTENT_LENGTH, "Content-Length"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CHUNKED_ENCODING, "Transfer-Encoding"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CM_CONNECTION, "scid.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CONNECTION_TYPE, MS_HEADER_PREFIX "connection_type"},
    {E_NETWORK_HEADER_MS_PROTOCOL_VERSION, MS_HEADER_PREFIX "protocol_version"},
    {E_NETWORK_HEADER_SPEED, MS_HEADER_PREFIX "speed"},
    {E_NETWORK_HEADER_IS_IFRAME, MS_HEADER_PREFIX "is_iframe"},
    {E_NETWORK_HEADER_IFRAME_INTERVAL, MS_HEADER_PREFIX "iframe_interval"},
    {E_NETWORK_HEADER_FLUSH, MS_HEADER_PREFIX "flush"},
    {E_NETWORK_HEADER_GET_POSITION_METHOD, MS_HEADER_PREFIX "get_position_method"},
    {E_NETWORK_HEADER_POSITION_RETRIVED, MS_HEADER_PREFIX "position_retrived"},
    {E_NETWORK_HEADER_SYNC_NUM, MS_HEADER_PREFIX "sync_num"},
    {E_NETWORK_HEADER_RESULT_STATUS, MS_HEADER_PREFIX "result_status"},
    {E_NETWORK_HEADER_COMMAND_TYPE, MS_HEADER_PREFIX "command_type"},
    {E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE, MS_HEADER_PREFIX "command_complete_concrete_type"},
    {E_NETWORK_HEADER_REQUEST, ""},
    {E_NETWORK_HEADER_RESPONSE, ""},
    {E_NETWORK_HEADER_LAST, "last"}
};


#define HEADER_DELIMIT ':'
#define LINE_DELIMIT "\r\n"

/*****************************************************************************\
\ Non object's Functions definition								    
\*****************************************************************************/

/*****************************************************************************\
\ Functions bodies								    
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS httplib_status = HTTP_API_E_OK;
    uint32_t max_dl_nb = 0;
    XULONG httplib_thread_prio = 133U;/* HTTP Api Async Default UCOS Priority for worker thread */

    XDEBUG_TRACE1_0("");

    if(WasInitialized == false)
    {
        WasInitialized = true;
    
        XDEBUG_TRACE1_1("httplib_thread_prio=%d", httplib_thread_prio);

        /* init the http lib */
        httplib_status = HTTP_API_Init();
        if(httplib_status != HTTP_API_E_OK)
        {
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }
    
        httplib_status = HTTP_API_ASYNC_Init();
        if(httplib_status != HTTP_API_E_OK)
        {
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }               
#ifdef LIBCURL_ENABLE_IP_SECURE_SOCKETS
        SSL_library_init();
        SSL_load_error_strings();
#endif
      
        for (size_t i = 0; i < TOTAL_NET_LAYERS_NUM; i++) 
        {
            /* Create the HTTPlib queue hdl that will be used for download.
               In order to follow Fusion rules, this function must be called in the client's initialization */
            HttplibQueueHandleArray[i] = HTTP_API_ASYNC_CreateQueue(httplib_thread_prio, (uint32_t*)&max_dl_nb);

            /* check if successfully created. */
            if(HttplibQueueHandleArray[i] == NULL)
            {
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
            }

            /* Set the HTTP lib handle use a dedicated thread (rather than shared thread) for the download action */
            HTTP_API_ASYNC_Setopt(HttplibQueueHandleArray[i], HTTP_API_ASYNC_OPT_SEPARATE_THREAD, HTTP_API_ASYNC_QUEUE_MODE_SEPARATE);
        }
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void FUSION_HTTP_NET_LAYER::Term(void)
{
	for (size_t i = 0; i < TOTAL_NET_LAYERS_NUM; i++) 
	{
		HTTP_API_ASYNC_DestroyQueue(HttplibQueueHandleArray[i]);
	}
}

/*===========================================================================*/
FUSION_HTTP_NET_LAYER::FUSION_HTTP_NET_LAYER(_in_ const char    *url,
                                             _in_ NET_NFY_FUNC           p_clbk_func,
                                             _in_ void                  *p_user_data,
                                             _in_ TRACE_ASSOCIATION     *p_parent)
    : NET_LAYER (-1, p_clbk_func,p_user_data,p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("http_net_layer_constructor");
    
    SYSTEM_STATUS system_status;

    XDEBUG_TRACE1_3("url=%s, p_clbk_func=%x, p_user_data=%x",
                    url,
                    p_clbk_func,
                    p_user_data);       

    s_num_of_net_layers_created++;
    m_httplibQueueHandle = HttplibQueueHandleArray[s_num_of_net_layers_created - 1];
    XDEBUG_TRACE1_2("num of net layers created = %u queuehandle = 0x%x", s_num_of_net_layers_created, m_httplibQueueHandle);

    /* Create semaphore for synchronousizing MS calls */
    MS_PORT_CreateSemaphore(&m_block_ms_sem, 0); /* created locked */
    /* Create semaphore for synchronousizing HTTP lib calls */
    MS_PORT_CreateSemaphore(&m_block_httplib_sem, 0); /* created locked */
    /* Create semaphore for synchronousizing the cancel operation (async http lib operatioin) */
    MS_PORT_CreateSemaphore(&m_cancel_sem, 0); /* created locked */
    /* Create semaphore to protect the m_is_active_http_operation and the m_is_canceled variables who are accessed from 2 different threads
       (async http lib operatioin) */
    MS_PORT_CreateSemaphore(&m_protect_canceling_sem, 1); /* created unlocked */

    system_status = HTTP_API_ASYNC_SetQueueActiveState(m_httplibQueueHandle, true);
    if(!SYSTEM_STATUS_IS_OK(system_status)) 
    { 
        MS_ASSERT("HTTP_API_ASYNC_SetQueueActiveState failed");
    }


    /* create HTTPlib session */
    XDEBUG_TRACE1_0("Creating HTTPlib session");
    m_httplib_handle = HTTP_API_SessionCreate();
    if (m_httplib_handle == NULL)
    {
        MS_ASSERT_ZERO("failed to create HTTP API session.");
        system_status = HTTP_API_ASYNC_SetQueueActiveState(m_httplibQueueHandle, false);
        if(!SYSTEM_STATUS_IS_OK(system_status)) 
        { 
            MS_ASSERT("HTTP_API_ASYNC_SetQueueActiveState failed");
        }
    }

    /***** setting the options that shouold be set one time in the beginning of the session *****/
    /* seting the http lib read done callback function */
    HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_WRITEFUNCTION, HttplibReadDoneCB);
    /* setting user data for thr http lib read done function */
    HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_WRITEDATA, this);

    /* seting the http lib header retrieved callback function */
    HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_HEADERFUNCTION, HttplibHeaderRetrivedCB);
    /* setting user data for thr http lib header  retrieved function */
    HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_WRITEHEADER, this);
    /* HTTP lib rteads the GET response (including the headers) into it's internal buffer in blocks of BUFFERSIZE size,
       the last read block will be the the one includes the "\r\n\r\n" (end of response), but it will include some data also,
       so first thing before starting reading the data into MS given buffer, 
       it will memcpy this small data part from it's internal buffer into MS buffer.
       so the max size of the memcopy will be the size of the internal headers buffer which we set here  */
    HTTP_API_Setopt(m_httplib_handle,  HTTP_API_OPT_BUFFERSIZE, 1024);
     
        
    system_status = HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_FOLLOWLOCATION, 1);
    if(!SYSTEM_STATUS_IS_OK(system_status)) 
    { 
        MS_ASSERT("Failed to set the HTTP_API_OPT_FOLLOWLOCATION option");
    }
     
    system_status = HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_MAXREDIRS, (-1) );
    if(!SYSTEM_STATUS_IS_OK(system_status)) 
    { 
        MS_ASSERT("Failed to set the HTTP_API_OPT_MAXREDIRS option");
    }
     
    /* default is no 'receive timeout' until the client will set it */
    m_recv_timeout = -1;

    m_receive_timer.Construct(ReceiveTimeOutCallback, (void*)this);
     
    /* init the flag that mark if the HTTP lib thread is blocked or not to False */ 
    m_http_sem_is_taken = XFALSE;
    m_ms_sem_is_taken = XFALSE;
    m_is_active_http_operation = XFALSE;
    m_is_eof = XFALSE;

    m_p_headerlist = NULL;    
     
    m_url = url;
}

/*===========================================================================*/
FUSION_HTTP_NET_LAYER::~FUSION_HTTP_NET_LAYER()
{
    XDEBUG_DEFINE_FUNC_INFO("fusion_http_net_layer_destructor");
    SYSTEM_STATUS system_status;

    XDEBUG_TRACE1_0("destroying the HTTPlib session");

    system_status = HTTP_API_ASYNC_SetQueueActiveState(m_httplibQueueHandle, false);
    if(!SYSTEM_STATUS_IS_OK(system_status)) 
    { 
        MS_ASSERT("HTTP_API_ASYNC_SetQueueActiveState failed");
    }

    HTTP_API_SessionDestroy(m_httplib_handle);
    
    if (m_receive_timer.IsSet() == XTRUE)
    {
        m_receive_timer.Cancel();
    }

    m_receive_timer.~TIMER();
    
    MS_PORT_DestroySemaphore(m_block_ms_sem);
    MS_PORT_DestroySemaphore(m_block_httplib_sem);
    MS_PORT_DestroySemaphore(m_cancel_sem);
    MS_PORT_DestroySemaphore(m_protect_canceling_sem);

    s_num_of_net_layers_created--;
}    

/*===========================================================================*/
inline int  FUSION_HTTP_NET_LAYER::GetQuantumSize() 
{ 
    /* HTTP protocol has no limit on quantum size, so return "1" */
    return 1; 
}

/*===========================================================================*/
void FUSION_HTTP_NET_LAYER::Open()
{
    XDEBUG_DEFINE_FUNC_INFO("Open");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    /* Perform open syncrous */
    net_response.tag	= E_NET_NFY_TYPE_OPEN_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoOpen();

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void  FUSION_HTTP_NET_LAYER::SetOpt(_in_ NET_SET_OPT_ENTRY  *p_set_opt_list,
			     _in_ int 		 list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("SetOpt"); 
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_1("setting opt for %d num entries", list_num_entries);

    net_response.tag	= E_NET_NFY_TYPE_SET_OPT_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoSetOpt(p_set_opt_list, list_num_entries);

    NotifyOperationDone(&net_response);   
}

/*===========================================================================*/
void FUSION_HTTP_NET_LAYER::Close()
{
    XDEBUG_DEFINE_FUNC_INFO("Close");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_CLOSE_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoClose();

    NotifyOperationDone(&net_response);
}


/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoOpen()
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");
    MS_STATUS  	ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");


return ms_status;
}

/*===========================================================================*/

MS_STATUS FUSION_HTTP_NET_LAYER::DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
							 _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
							 _out_ unsigned int 			*p_actual_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSendHeadersAndChunks");
    MS_ASSERT_ZERO("NOT IMPLEMENTED");
    return MS_STATUS_ERROR;
}
/*===========================================================================*/

MS_STATUS FUSION_HTTP_NET_LAYER::DoCancel()
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancel");

    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS httplib_status = HTTP_API_E_OK;

    XDEBUG_TRACE1_0("taking the protect_canceling_sem");
    MS_PORT_AcquireSemaphore(m_protect_canceling_sem);
    m_is_canceled = XTRUE;
    XDEBUG_TRACE1_0("DoCancel releasing the protect_canceling_sem");
    MS_PORT_ReleaseSemaphore(m_protect_canceling_sem);

    if(m_is_active_http_operation == XTRUE)
    {
	m_is_active_http_operation = XFALSE;
	XDEBUG_TRACE1_0("calling HTTP lib CancelDownload");
	
	httplib_status = HTTP_API_ASYNC_CancelDownload(m_httplibQueueHandle, 
						       m_httplib_handle);
	if(m_http_sem_is_taken == XTRUE)
	{
	    /*releasing the httplib thread so it can take care about the cancel request */
	    m_http_sem_is_taken = XFALSE;
	    UnBlockHttpLib();
	    
	}    
	/* taking the cancel semaphore so this function will no return until the cancel CB was called by HTTPlib */ 
	XDEBUG_TRACE1_0("Taking the cancel sem");
	MS_PORT_AcquireSemaphore(m_cancel_sem);
	
	ms_status =  HttplibStatus2MsStatus(httplib_status);
    }
    else
    {
	XDEBUG_TRACE1_0("no active http operation to cancel, return with status ok");
	ms_status = MS_STATUS_OK;
    }
    
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoSetOpt(_in_ NET_SET_OPT_ENTRY 	*p_set_opt_list,
					  _in_ int 		 	 list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOpt");
    int 	i;    
    MS_STATUS 	ms_status = MS_STATUS_OK;


    for(i=0; i<list_num_entries; i++)
    {
	switch(p_set_opt_list[i].type)
	{
	case E_NET_SET_OPT_TYPE_INVALID:
	case E_NET_SET_OPT_TYPE_LAST:
		MS_ASSERT_ZERO("invalid type for set opt");
		break;
	case E_NET_SET_OPT_TYPE_URL:
		strcpy((char*)m_url,(const char*)p_set_opt_list[i].value);				
#ifdef LIBCURL_ENABLE_IP_SECURE_SOCKETS
		if ((IS_STR_EQ(m_url, HTTPS_PREFIX_LOWER_CASE)) ||
			 (IS_STR_EQ(m_url, HTTPS_PREFIX_UPPER_CASE)))
		{
			HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_SSLVERSION,HTTP_API_SSLVERSION_TLSV1);
			HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_CAPATH, "/NDS/config/certs_epg");
			HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_SSL_CIPHER_LIST,"AES128-SHA");
			HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_SSL_VERIFYHOST, 0);
			HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_SSL_VERIFYPEER, 0);
		}
#endif
		XDEBUG_TRACE1_1("settting new url: %s", m_url);		
		
		HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_URL, m_url);

		/* parse needed strings from the url*/
		ms_status = ParseUrl(m_url,m_ip,m_port,m_page);		
		if(ms_status != MS_STATUS_OK)
		{
		    MS_ASSERT_ZERO("Failed to parse url");
		}
		break;
	case E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT:
	case E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT:
		XDEBUG_TRACE1_1("Setting timeout to HTTP lib %l milli",
						(XLONG)p_set_opt_list[i].value);

		m_recv_timeout = (XLONG)p_set_opt_list[i].value;
		break;
	case E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT:
		/* do nothing */
		break;
	case E_NET_SET_OPT_TYPE_STREAMING_TYPE:
		/* do nothing, this opt is relevant only for FLM */
		break;
	case E_NET_SET_OPT_TYPE_RANGE:
	case E_NET_SET_OPT_TYPE_NET_JITTER:
	case E_NET_SET_OPT_TYPE_MULTICAST_ADDRS:
	case E_NET_SET_OPT_TYPE_CHUNKED_ENCODING:
	case E_NET_SET_OPT_TYPE_SOCKET_PRIORITY:
	case E_NET_SET_OPT_TYPE_IP_TOS_VALUE:
	case E_NET_SET_OPT_TYPE_TCP_SEND_BUFFER_SIZE:	
		MS_ASSERT_ZERO("set opt for range/jitter/multicast/chunked-encoding is not yet supported!!!");
		break;
	}
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
/* synchronizing functions */
/*---------------------------------------------------------------------------*/
void FUSION_HTTP_NET_LAYER::BlockMs(void)
{
    XDEBUG_DEFINE_FUNC_INFO("BlockMs");

    XDEBUG_TRACE1_0("Taking block_ms semaphore");
    MS_PORT_AcquireSemaphore(m_block_ms_sem);
}

void FUSION_HTTP_NET_LAYER::BlockHttpLib(void)
{
    XDEBUG_DEFINE_FUNC_INFO("BlockHttpLib");

    XDEBUG_TRACE1_0("Taking block_httplib semaphore");    
    MS_PORT_AcquireSemaphore(m_block_httplib_sem);
}
/*---------------------------------------------------------------------------*/

void FUSION_HTTP_NET_LAYER::UnBlockMs(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UnBlockMs");

    XDEBUG_TRACE1_0("Releasing block_ms semaphore");
    MS_PORT_ReleaseSemaphore(m_block_ms_sem);
}

void FUSION_HTTP_NET_LAYER::UnBlockHttpLib(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UnBlockHttpLib");

    XDEBUG_TRACE1_0("Releasing block_httplib semaphore");    
    MS_PORT_ReleaseSemaphore(m_block_httplib_sem);
}
 
/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoClose()
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");
    MS_STATUS  	ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    /* nothing to do against HTTP-lib*/
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSend");
    unsigned int    i;
    MS_STATUS       ms_status = MS_STATUS_OK;
    SYSTEM_STATUS httplib_status = HTTP_API_E_OK; 
    NETWORK_HEADER       *p_header     = (NETWORK_HEADER*)XNULL;

/*     char                header_line[200]; */
    
    XDEBUG_TRACE1_0("In - NETWORK_HEADER");

    p_headers->Print();
    
    /* for on the num_headers to send*/
    p_headers->Begin();
    
/*     /\* clearing the headers from the m_p_headerlist linked list *\/ */
/*     HTTP_API_SlistFreeAll(m_p_headerlist); */
    
    for (i=0; i < p_headers->Size(); i++)
    {       
/*  ConvertNetworkHeaderToLine(p_headers->GetNext(), */
/*                 header_line, */
/*                 sizeof(header_line)); */
/*  m_p_headerlist = HTTP_API_SlistAppend(m_p_headerlist, header_line);     */

        p_header = p_headers->GetNext();

        if(p_header->m_type == NET_LAYER::E_NETWORK_HEADER_RANGE)
        {
            httplib_status = HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_RANGE, p_header->u.m_range);

            ms_status =  HttplibStatus2MsStatus(httplib_status);

            if(!SYSTEM_STATUS_IS_OK(httplib_status))
            {
                MS_ASSERT("HTTP_API_Setopt failed for HTTP_API_OPT_RANGE");
                break;
            }
        }
    }
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS httplib_status = HTTP_API_E_OK;

    /* actions against HTTP lib:
       a. call to HTTP lib asyncPerform function (which returns immediately) and takes the m_block_ms_sem semaphore 
       b. Http lib starts call the header callback once per header. Only on the last callback MS releases the m_block_ms_sem
       Semaphore, but then take the m_block_httplib_sem semaphore which also created locked, so the HTTP lib thread is blocked, 
       but MS network thread is released to get the read command from the clint (filter).
       c. before releasing the m_block_ms_sem in the headers CB, we'll update the m_headers structure and returns to the caller
    */        

    /* init the m_download_status before starting the download */
    m_download_status = MS_STATUS_OK;
    /* setting our header pointer member to pointc to the ojne given by teh caller.
       cleraing the header list before starting this new download.
       the header list will be populated in the headers CB*/
    m_num_recieved_headers 		 = 0;
    m_p_network_headers 		 = p_headers;
    m_p_network_headers->Clear();

    m_canceled_internally_due_to_timeout = XFALSE;
    
    /* before getring the http hearders signal that there is no content length yet */
    m_content_length = 0xffffffff;

    m_total_read_bytes_in_file = 0;

    /* rerseting the internal data buffer */
    m_internal_data_buffer.actual_size 		   = 0;
    m_internal_data_buffer.offset      		   = 0;		
    m_internal_data_buffer.num_last_consumed_bytes = 0;


    /* m_is_canceled will be true in case of raise condition
       that the cancel was called before reaching here
       (this fuction and the Docancel function can be called from 2 different network threads) */

    XDEBUG_TRACE1_0("taking the protect_canceling_sem");
    MS_PORT_AcquireSemaphore(m_protect_canceling_sem);

    if(m_is_canceled == XFALSE)
    {

	XDEBUG_TRACE1_0("calling HTTP_API_ASYNC_Perform");

	m_is_active_http_operation = XTRUE;

	/* before starting download the file */
	HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_DOWNLOAD_BUFFER, NULL);

	/* Set the HTTP lib handle use a dedicated thread (rather than shared thread) for the download action */
	/* HTTP_API_ASYNC_Setopt(m_httplibQueueHandle, HTTP_API_ASYNC_OPT_SEPARATE_THREAD, HTTP_API_ASYNC_QUEUE_MODE_SEPARATE); */

	/* setting the internal timeout even  for the GET request and the response download, so a case of failure in the connection will be handled correctly as well*/
	if(m_recv_timeout != -1)
	{
	    XDEBUG_TRACE1_1("setting the receive timer to %lu milliseconds",m_recv_timeout);
	    m_receive_timer.Set(m_recv_timeout); 
	}
	/*
	else
	{
	    XDEBUG_WARN1_0("setting the receive timer to default value 2000 milliseconds");
	    m_receive_timer.Set(2000); 
	}
	*/

	httplib_status = HTTP_API_ASYNC_Perform(m_httplibQueueHandle,
						m_httplib_handle,
						HttplibEventCB,
						(void*)this);
	
	/* after triggering the HTTP operation to start we can release the canceling semaphore */
	XDEBUG_TRACE1_0("releasing the protect_canceling_sem");
	MS_PORT_ReleaseSemaphore(m_protect_canceling_sem);
	
	HttplibStatus2MsStatus(httplib_status);    
	MS_XERR_AB(ms_status == MS_STATUS_OK);
	
	/* blocking untill headers callbacks from HTTPlib are done */
	m_ms_sem_is_taken = XTRUE;
	BlockMs();
    }
    else /* cancel was called already, we're not calling HTTP to perform this file retrieval */
    {
        m_is_canceled = XFALSE; /* unset the flag for the next time */
	
        /* operation was canceled we can release the semaphore */
        XDEBUG_TRACE1_0(" in else releasing the protect_canceling_sem");

        MS_PORT_ReleaseSemaphore(m_protect_canceling_sem);
	
        ms_status = MS_STATUS_OPERATION_CANCELED;
    }
    

    /*------------------------- crossing this line says  headres CBs are done ------------------------*/
    
    /* here after receiving the GET response including the headers or in case of operation stoped due to err or cancel */
    ms_status = m_download_status;    

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
					_out_ unsigned int 			*p_actual_bytes,
					_out_ XBOOL             		*p_is_eof) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    
    XDEBUG_TRACE3_0("in");

    MS_STATUS  		 ms_status = MS_STATUS_OK;

    /* actioins against HTTP lib:
    a. update the chunk info in a class member.
    b. Release the m_block_httplib_sem Semaphore, but take the m_block_ms_sem Semaphore, so this MS network thread is blocked, 
       but HTTP lib thread is released so the next code line in the last HTTP header callback will be executed
    c. The headers callback functions (on the HTTP lib thread) is released, calls HTTP SetOpt for the first buffer and length pair 
       in the NetLayer:Chunk array and returns
    d. HTTP lib read the data from netwrk into MS buffer and calls the 'DataWasRead' callback when it's done, MS update its internals and calls SetOpt for
       the next member of the NetLayer::Chunk array  if there is one. if no more chunks in the array releasing m_block_ms_sem Semaphore.
    e. return only after all of the requested chunks were read from the network
    */

    /* setting the m_p_num_bytes_retrieved member to point to the one was given by the caller, to be filled in the HTTP CBs */
     m_p_num_bytes_retrieved = (XULONG*)p_actual_bytes;
    *m_p_num_bytes_retrieved = 0;
    
    /* reset the status before starting this download cycle*/
    m_download_status = MS_STATUS_OK;
    
    /* reset the current chunk to retrieve */
    m_current_read_chunk.m_p_buff = NULL;    
    m_current_read_chunk.m_buff_length = 0;

    /* setting the m_p_network_chunks member to point to the one was given by the caller, to be used against Httplib */
    m_p_network_chunks = p_net_chunks;

    /* unblocking the http_lib thread so the last headers CB will set the bufferes to read */ 
    m_ms_sem_is_taken = XTRUE; /* taking the flag in here to avoid raise conmdition in case of changin thread immidiatly after releasing the HTTP thread */
    m_http_sem_is_taken = XFALSE;
    UnBlockHttpLib();

    /* blocking MS thread until the read operstion is done*/
    BlockMs();
    
    /*------------------------- crossing this line says data CBs are done ------------------------*/    
    ms_status = m_download_status;    
    
    if(m_is_eof == XTRUE)
    {
        *p_is_eof = XTRUE;
         m_is_eof  = XFALSE; 
    }
    else
    {
       *p_is_eof = XFALSE;
    }
        
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
					_out_ unsigned int 			*p_actual_bytes)
{
  /*   XDEBUG_DEFINE_FUNC_INFO("DoSend"); */
    MS_STATUS  		 ms_status = MS_STATUS_OK;
    NETWORK_CHUNK 	*p_current_chunk;

    p_net_chunks->Begin();
    m_is_valid = XTRUE;     
    
    /* operate the http send for each member in the data list */
    for(p_current_chunk = p_net_chunks->GetNext(); p_current_chunk != XNULL; p_current_chunk = p_net_chunks->GetNext())
    {
	/* not implemented yet !!!!*/
    }
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::ParseUrl(_in_ const char *url, 
				   _out_ char *ip, 
				   _out_ char *port, 
				   _out_ char *page) const
{
    XDEBUG_DEFINE_FUNC_INFO("ParseUrl");
    const  char                	*p_addr_start;
    const  char                	*p_addr_end;
    const  char                	*p_port_end;

    XBOOL        has_port_in_url = XTRUE;
    
    
    MS_STATUS  	 ms_status = MS_STATUS_OK;
    /* the template of the http request up to WP 1301 is: http://<GateWay_host>:<GateWat_port>/catalog_id-CMConnectionId */
#ifdef LIBCURL_ENABLE_IP_SECURE_SOCKETS	
	if ((IS_STR_EQ(url, HTTPS_PREFIX_LOWER_CASE)) ||
	(IS_STR_EQ(url, HTTPS_PREFIX_UPPER_CASE)))
	{
		p_addr_start = strstr(url, "https://");
	}
	else
	{
    p_addr_start = strstr(url, "http://");
	}
#else 
	p_addr_start = strstr(url, "http://");
#endif 
    if (p_addr_start == NULL)
    {
	XDEBUG_TRACE1_0("Error: URL should start with http://");
	ms_status = MS_STATUS_NETWORK_ERROR;
	MS_XERR_AB(ms_status == MS_STATUS_OK);	
    }

    p_addr_end = strstr(p_addr_start+7, ":");
    if (p_addr_end == NULL)
    {
	/* if there is no ":" after the IP address, unset the flag that indicate port presence in the URL */
	has_port_in_url = XFALSE;
	
	p_addr_end = strstr(p_addr_start+7, "/");
	if (p_addr_end == NULL)
	{
	    XDEBUG_TRACE1_0("Error: URL should start with http://<ip_address>:<Port_Number> or http://<ip_address>/... ");
	    ms_status = MS_STATUS_NETWORK_ERROR;
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }

    /* parsing the ip address  from the URL */       
    strncpy(ip, p_addr_start+7, p_addr_end - (p_addr_start + 7));
    ip[p_addr_end - (p_addr_start + 7)] = 0; /* adding null termoinator */
    XDEBUG_TRACE1_1("IP address is %s", ip);

    if(has_port_in_url == XTRUE)
    {	
	/* parsing the port number from the URL */
	p_port_end = strstr(p_addr_end + 1, "/");
	if(p_port_end == NULL)
	{ /* there is NO "/" afetr the port number in the URL, so our limiter should be the null terminatore char */	
	    strcpy(port, p_addr_end + 1); 
	    p_port_end = p_addr_end + strlen(port);
	}
	else
	{
	    strncpy(port, p_addr_end + 1, p_port_end - (p_addr_end + 1)); 
	    port[p_port_end - (p_addr_end + 1)] = 0; /* adding null termoinator */
	}        
	XDEBUG_TRACE1_1("Port number is %s", port);
	
	if(p_port_end[0] == '/')
	{
	    p_port_end++;
	    XDEBUG_WARN1_0("Removing leading \"/\", ");
	}
	
	/* parsing the page from the URL  (assuming the url string end with null terminator)*/
	strncpy(page,p_port_end, (strlen(url) - (p_port_end - p_addr_start))); 
	XDEBUG_TRACE1_1("page is %s", page);
    }
    else
    {
	/* if the port is not part of the url, using the defalut port for http (80)*/
/* 	port = "80\0"; /\* '\0' = null terminator *\/ */
	strcpy(port,"80\0");
	
	XDEBUG_TRACE1_1("port number is %s", port);
	/* parsing the page from the URL. if there is no port, than the page is the rest of the url (until the null terminator)*/
	strcpy(page,p_addr_end + 1); 
	XDEBUG_TRACE1_1("page is %s", page);
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
} 
 

size_t FUSION_HTTP_NET_LAYER::HttplibHeaderRetrivedCB( void *header_buff, size_t size, size_t nmemb, void *p_user_data)
{
    /* this function run on the HTTP lib thread */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttplibHeaderRetrivedCB");
    
    XLONG            length        = (size * nmemb);
    FUSION_HTTP_NET_LAYER       *p_fusion_http_net = (FUSION_HTTP_NET_LAYER*)p_user_data;
    SYSTEM_STATUS        httplib_status    = HTTP_API_E_OK;
    MS_STATUS            ms_status     = MS_STATUS_OK;
    XBOOL            is_needed     = XFALSE;
    NETWORK_HEADER       header;
    bool                         should_block_httplib_thread = true; /* true by default */
    
    if (p_fusion_http_net->m_receive_timer.IsSet() == XTRUE)
    {  /*if we set the timer for the GET requst, then cancel it if it wasn't expired */
        XDEBUG_TRACE1_0("canceling MS internal timer");
        p_fusion_http_net->m_receive_timer.Cancel();
    }
    
    /* check the HTTP status code only in the first time this CB called (no headers in our hearders member yet) */
    if(p_fusion_http_net->m_num_recieved_headers == 0)
    {   
        httplib_status =  HTTP_API_GetInfo(p_fusion_http_net->m_httplib_handle, HTTP_API_INFO_RESPONSE_CODE, &p_fusion_http_net->m_http_code);
        MS_ASSERT(httplib_status == HTTP_API_E_OK);
        
        XDEBUG_TRACE1_1("http status code is %lu", p_fusion_http_net->m_http_code);
        if(
            (p_fusion_http_net->m_http_code < 200) || 
            ((p_fusion_http_net->m_http_code > 299) && (p_fusion_http_net->m_http_code != 302/*redirection is allowed*/))
            )
        {       
            /* signal err and stops this download activity.
               the specific err codes will be taken care in the HttplibeventCB */
            return -1; 
        }
        else
        {
            header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE_CODE;
            header.u.m_response_status_code = p_fusion_http_net->m_http_code;
            ms_status = p_fusion_http_net->m_p_network_headers->Insert(&header);
            MS_ASSERT(ms_status == MS_STATUS_OK);
            p_fusion_http_net->m_num_recieved_headers++;
        }
    }
    
    /* we should not continue with getting headers if m_is_valid=XFLASE (meaning this network operation was canceled) */ 
    if(p_fusion_http_net->m_is_valid == XTRUE)
    {
        if (strncmp ((char*)header_buff, "\r\n", 2) == 0)   
        {
            if(p_fusion_http_net->m_http_code != 302 /* if there is redirection we shouldn't stop waiting for headers as new set of headers is expected*/) 
            {
                /* this is the last line in the GET response, and the last header CB call,
                   releae MS thread, and block the httplib thread until there are buffers to read */
                XDEBUG_TRACE1_0("last GET response line, waiting to read request from MS");
                p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
                p_fusion_http_net->UnBlockMs();

                /*  After unblocking MS thread, it can issue a cancel. So here we should check if 
                we should block http lib or not.If it's already cancelled read, then we should not block. */ 
                 
                XDEBUG_TRACE1_0("taking the protect_canceling_sem");
                MS_PORT_AcquireSemaphore(p_fusion_http_net->m_protect_canceling_sem);
                if (p_fusion_http_net->m_is_canceled == XTRUE)
                {
                    XDEBUG_WARN1_0("Cancelled read. Not blocking httplib thread!!");
                    should_block_httplib_thread = false;
                }
                XDEBUG_TRACE1_0("Releasing the protect_canceling_sem");
                MS_PORT_ReleaseSemaphore(p_fusion_http_net->m_protect_canceling_sem);

                if (should_block_httplib_thread)
                {
                    p_fusion_http_net->m_http_sem_is_taken = XTRUE;
                    p_fusion_http_net->BlockHttpLib();
                }
                else
                {
                    XDEBUG_WARN1_0("Not blocking because read is cancelled!!");
                }

            }
            else /* redirection case waitoing for a new set of headers with good HTTP code */
            {
                XDEBUG_TRACE1_0("redirection! waiting to a new set of headers from the new location");
                /* reset the num of headers  for the next headers cycle (from the URL we were relocated to)*/
                p_fusion_http_net->m_num_recieved_headers = 0;
                /* clearing the old set of headers. we're now intersted only in the new set of headers (from the location we were redirected to) */
                p_fusion_http_net->m_p_network_headers->Clear();
            }
        }
        else if (strchr((char*)header_buff,':') != XNULL)
        { /* here if this is not the last GET response line, but buffer contains header.
             adding the header in the buffer to our m_p_network_headers member if it's a needed header */   
            XDEBUG_TRACE1_1("header got from HTTPlib is %s", (char*)header_buff);
            ms_status = p_fusion_http_net->ConvertLineToNetworkHeader((char*)header_buff, &header, &is_needed);
            MS_ASSERT(ms_status == MS_STATUS_OK);
            if (is_needed)
            {   
                /* save the Content-Length value to find the EOF point */
                if(header.m_type == NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH)         
                {
                    p_fusion_http_net->m_content_length = header.u.m_content_length;
                    XDEBUG_TRACE1_1("Contentn-Length header is %lu", header.u.m_content_length);
                }       
                
                ms_status = p_fusion_http_net->m_p_network_headers->Insert(&header);
                MS_ASSERT(ms_status == MS_STATUS_OK);
            }   
            
            p_fusion_http_net->m_num_recieved_headers++;  
        }  
        else
        {
            /* just to suppress MISRA warning */
        }
    }
    else 
    {
        XDEBUG_TRACE1_0("this network activity was canceled, stopping get HTTP headers!!");
        if(p_fusion_http_net->m_ms_sem_is_taken == XTRUE)
        {
            p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
            p_fusion_http_net->UnBlockMs();
        }
    }
    
    return length;
}
/*===========================================================================*/
size_t FUSION_HTTP_NET_LAYER::HttplibReadDoneCB(char *buffer, size_t size, size_t nitems, void *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttplibReadDoneCB");
    
    FUSION_HTTP_NET_LAYER       *p_fusion_http_net  = (FUSION_HTTP_NET_LAYER*)p_user_data;
    XBOOL            was_next_chunk_set = XFALSE;
    XBOOL                        is_eof         = XFALSE;        
    XBOOL                        is_first_read_done_in_file = XFALSE;
    bool                         should_block_httplib_thread = true; /* true by default */
    /* check if it is the first read needed CB in this downloaded file */
    if(p_fusion_http_net->m_total_read_bytes_in_file == 0)
    {
        /* marking that this is the first ReadNeeded CB in for the current downloaded file,
           laetr in this function we'll have special care about this case (should copy data from HTTPlib internal buffer)*/ 
        is_first_read_done_in_file = XTRUE;
    }
    
    /* adding the 'm_internal_data_buffer.num_last_consumed_bytes' to the consumed bytes because bytes tyhat we copied internally by this object, are not being reported by HTTPlib*/
    if(p_fusion_http_net->m_p_num_bytes_retrieved)
    {
        *(p_fusion_http_net->m_p_num_bytes_retrieved) += (size * nitems) + p_fusion_http_net->m_internal_data_buffer.num_last_consumed_bytes;
    }
    p_fusion_http_net->m_total_read_bytes_in_file += (size * nitems);
    
    /* after taking the num_last_consumed_bytes in account, we have to reset it, so we'll not count it again */
    p_fusion_http_net->m_internal_data_buffer.num_last_consumed_bytes = 0;

    if(p_fusion_http_net->m_p_num_bytes_retrieved)
    {
        XDEBUG_TRACE1_3("num bytes downloaded=%lu, total_in_read_request=%d, total_in_file=%d",
                        (size * nitems), 
                        *p_fusion_http_net->m_p_num_bytes_retrieved,
                        p_fusion_http_net->m_total_read_bytes_in_file);
    }
    
    /* in case a read request ended without timeout expiration,
       we have to cancel the timer for this read cycle if it's set */
    if (p_fusion_http_net->m_receive_timer.IsSet() == XTRUE)
    {
        XDEBUG_TRACE1_0("canceling MS internal timer");
        p_fusion_http_net->m_receive_timer.Cancel();
    }
    
    /* Check if this read operation was canceled.
       If it was canceled, we set the download status to "canceled" for case the cancel request 
       reached the HTTP lib when the read operation was already done (so will not get cancel event in the HttplibEventCB function )*/
    if(p_fusion_http_net->m_is_valid == XFALSE)
    {
        p_fusion_http_net->m_download_status = MS_STATUS_OPERATION_CANCELED;
        XDEBUG_TRACE1_0("read operation was canceled");
        if(p_fusion_http_net->m_ms_sem_is_taken == XTRUE)
        {
            p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
            p_fusion_http_net->UnBlockMs();
        }
        /* go out form this function!! */
        return (size * nitems);
    }
    
    /* if this read was timed out, we have to release MS semphore as normally it's being release in the HttplibEventCB function,
       but this function will not be called in case of timeout as the file retrieval is not done yet*/
    if(p_fusion_http_net->m_download_status == MS_STATUS_NETWORK_TIMED_OUT)
    {
        XDEBUG_TRACE1_0("read operation was timed out");
        if(p_fusion_http_net->m_ms_sem_is_taken == XTRUE)
        {
            p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
            p_fusion_http_net->UnBlockMs();
        }
        else
        {
            MS_ASSERT_ZERO("ms semaphore expected to be taken at this point!!!!");   
        }
        /*
          taking the HTTPlib semaphore waiting to one of the both:
          1) the client of this object will issue a new read request with new buffers
          or
          2) the client of this will cancel this file download operation

          IMPORTANT NOTE!   
          ===============     
          if the client is not issuing a new read request it must call cancel. it's impossible to move to a new
          file download without canceling this file session. 
          After unblocking MS thread, it can issue a cancel. So here we should check if 
          we should block http lib or not.If it's already cancelled read, then we should not block.
        */

        XDEBUG_TRACE1_0("taking the protect_canceling_sem");
        MS_PORT_AcquireSemaphore(p_fusion_http_net->m_protect_canceling_sem);
        if (p_fusion_http_net->m_is_canceled == XTRUE)
        {
            XDEBUG_WARN1_0("Cancelled read. Not blocking httplib thread!!");
            should_block_httplib_thread = false;
        }
        XDEBUG_TRACE1_0("Releasing the protect_canceling_sem");
        MS_PORT_ReleaseSemaphore(p_fusion_http_net->m_protect_canceling_sem);

        if (should_block_httplib_thread)
        {
            p_fusion_http_net->m_http_sem_is_taken = XTRUE;             
            p_fusion_http_net->BlockHttpLib();
        }
        else
        {
            XDEBUG_WARN1_0("Not blocking because read is cancelled!!");
        }

        /* if read operation was canceled, go out from this function with canceled status*/
        if(p_fusion_http_net->m_is_valid == XFALSE)
        {
            p_fusion_http_net->m_download_status = MS_STATUS_OPERATION_CANCELED;
            XDEBUG_TRACE1_0("read operation was canceled after timeout...");
            if(p_fusion_http_net->m_ms_sem_is_taken == XTRUE)
            {
                p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
                p_fusion_http_net->UnBlockMs();
            }
            /* go out form this function!! */
            return (size * nitems);
        }
    }    

    /* --------------------------------------------------------------- */
    /* here if the read wasn't canceled or timed out. 
       We can continue read more chunks if there are or wait to the next read request if this is not the end of the file */
    /* --------------------------------------------------------------- */
    
    /* in case this is the first read done CB in this downloaded file, 
       we should compy the first data part from the internla headers buffer of HTTPlib to our buffer*/
    if(is_first_read_done_in_file == XTRUE)
    {
        memcpy(p_fusion_http_net->m_internal_data_buffer.buffer, buffer, (size * nitems));
        p_fusion_http_net->m_internal_data_buffer.actual_size = (size * nitems);
        p_fusion_http_net->m_internal_data_buffer.offset = 0;
        XDEBUG_TRACE1_2("copying data into the internal data buffer, buffer=%lu, actual_size=%lu",
                        p_fusion_http_net->m_internal_data_buffer.buffer,
                        p_fusion_http_net->m_internal_data_buffer.actual_size);
    }

    if((p_fusion_http_net->m_content_length == p_fusion_http_net->m_total_read_bytes_in_file) || 
       ((p_fusion_http_net->m_content_length == 0xffffffff) && ((size * nitems) < (size_t)p_fusion_http_net->m_current_read_chunk.m_buff_length)))
    {
        is_eof = XTRUE;
        p_fusion_http_net->m_is_eof = XTRUE;
        XDEBUG_TRACE1_0("we're in EOF, no more read requests are expected for this file, releasing the HTTPlib thread");
    }

    
    /* check if there is another chunk to read in the current read request */
    was_next_chunk_set = p_fusion_http_net->SetNextChunkIfNeeded();

    /* updating the num bytes download after dealing with the internal data buffer in the SetNextChunkIfNeeded function */    
    if(is_first_read_done_in_file == XTRUE)
    {
        /* in the first readdone in the file we don't want to take the size*nitems in acount 
           as there will be cases that we didn't consumed all of it yet (small buffers) */
        *(p_fusion_http_net->m_p_num_bytes_retrieved) = p_fusion_http_net->m_internal_data_buffer.num_last_consumed_bytes;
    }
    else
    {
        *(p_fusion_http_net->m_p_num_bytes_retrieved) +=  p_fusion_http_net->m_internal_data_buffer.num_last_consumed_bytes;    
    }
    
    /* after taking the num_last_consumed_bytes in account, we have to reset it, so we'll not count it again */
    p_fusion_http_net->m_internal_data_buffer.num_last_consumed_bytes = 0;

    if(was_next_chunk_set == XFALSE)
    {   
        /* reading more than the content length is abnormal!!!!! */
        MS_ASSERT(p_fusion_http_net->m_content_length >= p_fusion_http_net->m_total_read_bytes_in_file);
    
    
        /* in case of EOF we don't want to block HTTPlib as no more read requests are expected,
           and also not to release MS as it will be released in the HttplibEventCB callback with the proper status */
        if(is_eof == XFALSE)
        {
            p_fusion_http_net->m_is_eof = XFALSE;
            XDEBUG_TRACE1_0("no more buffers to read in this read request, waiting for the next read request");
        
            /*1) setting the status to OK
              2) releasing the MS semaphore so the read request can return to the caller and a new read request can be issued
              3) take the HTTP semaphore. it will be released when a new read request will be issued */                
        
            p_fusion_http_net->m_download_status = MS_STATUS_OK;
            if(p_fusion_http_net->m_ms_sem_is_taken == XTRUE)
            {   
                p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
                p_fusion_http_net->UnBlockMs();
            }   
            else
            {
                MS_ASSERT_ZERO("ms semaphore expected to be taken at this point!!!!");
            }
        
            /* Here we might already get a cancel request. 
               so need to check if http lib should be blocked here (no cancel, waiting for 
               next read or it should not be blocked(read is cancelled, so it can go back 
               and deal with the cancel */ 

            XDEBUG_TRACE1_0("taking the protect_canceling_sem");
            MS_PORT_AcquireSemaphore(p_fusion_http_net->m_protect_canceling_sem);
            if (p_fusion_http_net->m_is_canceled == XTRUE)
            {
                XDEBUG_WARN1_0("Cancelled read. Not blocking httplib thread!!");
                should_block_httplib_thread = false;
            }
            XDEBUG_TRACE1_0("Releasing the protect_canceling_sem");
            MS_PORT_ReleaseSemaphore(p_fusion_http_net->m_protect_canceling_sem);

            if (should_block_httplib_thread)
            {
                /* blocking the HTTPlib. waiting to a new read request..... */ 
                p_fusion_http_net->m_http_sem_is_taken = XTRUE;             
                p_fusion_http_net->BlockHttpLib();
        
                /* Here when HTTPlib thread was released by a read request (DoRecv).
                   Setting the next chunk to read */
                was_next_chunk_set = p_fusion_http_net->SetNextChunkIfNeeded();
               
                if(was_next_chunk_set == XFALSE && p_fusion_http_net->m_is_valid == XTRUE)
                {
                    MS_ASSERT_ZERO("should be here if read request was issued, a valid chuunk to read is expected");
                }

            }
            else
            {
                XDEBUG_WARN1_0("Going back to deal with cancel!!!");
            }
        }       
    }
    
    return (size * nitems);
}
/*===========================================================================*/
XBOOL FUSION_HTTP_NET_LAYER::SetNextChunkIfNeeded()
{
    XDEBUG_DEFINE_FUNC_INFO("SetNextChunkIfNeeded");
    
    NETWORK_CHUNK       *p_chunk 	 = (NETWORK_CHUNK*)XNULL;
    XBOOL 		 chunk_was_found = XFALSE;    
    
    m_internal_data_buffer.num_last_consumed_bytes = 0;
    /* get the next buffer to read if there is one, and set it in the httplib options */
    p_chunk = m_p_network_chunks->GetNext();
    
    /* going over all of the available network chunks until there are no more network chunks 
       or we're done with consuming all of the cashed daat we had in our internal data buffer 
       (in the loop we're taking care only of cases that the network chunk buffer is smaller then our internal daat buffer)
    */
    while((p_chunk != XNULL) && (m_internal_data_buffer.actual_size >= (XULONG)p_chunk->m_buff_length))
    {		
	XDEBUG_TRACE1_2("got new chunk from the list. buff=0x%x, length=%lu", p_chunk->m_p_buff, p_chunk->m_buff_length);
	
	XDEBUG_TRACE1_3("network chunk size is %lu, internal data buffer is %lu, copying %lu bytes from the internal buffer to the net chunk",
			p_chunk->m_buff_length,
			m_internal_data_buffer.actual_size,
			p_chunk->m_buff_length);
	
	/* copying part of the chunk */
	memcpy(p_chunk->m_p_buff, 
	       m_internal_data_buffer.buffer + m_internal_data_buffer.offset, 
	       p_chunk->m_buff_length);
	
	m_internal_data_buffer.num_last_consumed_bytes += p_chunk->m_buff_length;	
	
	/* update the internal buffer to hold the rest of data we didn't consumed yet */
	m_internal_data_buffer.offset       += p_chunk->m_buff_length;
	m_internal_data_buffer.actual_size -= p_chunk->m_buff_length;
	
	/* we filled all of the previous network chunk with internal data.
	   trying get the next network chunk in the list*/
	p_chunk = m_p_network_chunks->GetNext();
    }
    
    /* 
       after the loop above is done we're in one of the bothe cases:       
       1) no more network chunk in the list (so this function should return False)       
       or      
       2) there is another chunk which is bigger than our internal buffer data, 
          in this case we have to copy the internal data buffer into this network chunk,
          and set the rest of this chunk to the HTTP to be filled with data from the net
    */
    if(p_chunk != XNULL)
    {
	XDEBUG_TRACE1_2("got new chunk from the list. buff=0x%x, length=%lu", p_chunk->m_p_buff, p_chunk->m_buff_length);

	XDEBUG_TRACE1_0("copy the whole internal data buffer into the netwok chunk buffer");

	/* trying to copy the internalk data into our chunk. if there is no internal data,
	   then m_internal_data_buffer.actual_size is '0' and nothing will be copied */
	memcpy(p_chunk->m_p_buff,
	       m_internal_data_buffer.buffer  + m_internal_data_buffer.offset, 
	       m_internal_data_buffer.actual_size);

	m_internal_data_buffer.num_last_consumed_bytes += m_internal_data_buffer.actual_size;	
	
	/* setting the m_current_read_chunk member for future use */
	m_current_read_chunk.m_p_buff = p_chunk->m_p_buff + m_internal_data_buffer.actual_size;
	m_current_read_chunk.m_buff_length = p_chunk->m_buff_length - m_internal_data_buffer.actual_size;

	/* reset the internal data buffer as we consumed it completely */
	m_internal_data_buffer.actual_size 	       = 0;
	m_internal_data_buffer.offset 	   	       = 0;		
	
	XDEBUG_TRACE1_2("setting the next buffer to read in HTTPlib. p_buff=%x, buff_length=%lu",
			m_current_read_chunk.m_p_buff,
			m_current_read_chunk.m_buff_length);

	/* setting the next buffer and length to be read by HTTP lib */
	HTTP_API_Setopt(m_httplib_handle, HTTP_API_OPT_DOWNLOAD_BUFFER, m_current_read_chunk.m_p_buff);
	HTTP_API_Setopt(m_httplib_handle,  HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, m_current_read_chunk.m_buff_length);
	
	/* if a timeout was defined, set an internal timer, 
	   so when it will expiered we'll stop the HTTPLib read operation.
	   we're setting the timer here as it's the closest point to the start download itself */
	if(m_recv_timeout != -1)
	{
	    XDEBUG_TRACE1_1("setting the receive timer to %lu milliseconds",m_recv_timeout);
	    m_receive_timer.Set(m_recv_timeout); 
	}
	
	chunk_was_found = XTRUE;

    }
    
    return chunk_was_found;
}



/*===========================================================================*/
void FUSION_HTTP_NET_LAYER::HttplibEventCB (HTTP_API_Handle_t *http_session_handler,
					    HTTP_API_ASYNC_Event_t event,
					    SYSTEM_STATUS status,
					    void *p_user_data)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttplibEventCB");
    XDEBUG_TRACE1_0("in");
    FUSION_HTTP_NET_LAYER     *p_fusion_http_net = (FUSION_HTTP_NET_LAYER*)p_user_data;
    
    /* this CB called when the download process is done,
       so if cleanup is needed (like reset flags), this is the place */
    if(p_fusion_http_net->m_is_canceled == XTRUE)
    {
        p_fusion_http_net->m_is_canceled = XFALSE;
    }
    
    switch(event)
    {
	case HTTP_API_ASYNC_EVENT_UNDEF:               
	case HTTP_API_ASYNC_EVENT_LAST_VALUE:
	    MS_ASSERT_ZERO("invalid event from HTTPlib");
	    break;
	    
	case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
	    if(p_fusion_http_net->m_download_status == MS_STATUS_OPERATION_CANCELED)
	    {
		/* here in case we requested HTTP lib to cancel the read operation, but it got it only once the operation was done successfully
		   (the request done in a network thread context) 
		   in this case we want to release the cancel semaphore and return with status of canceled */
		XDEBUG_TRACE1_0("HTTP lib didn't get the cancel operation on time");
		XDEBUG_TRACE1_0("Releasing the cancel sem");
		MS_PORT_ReleaseSemaphore(p_fusion_http_net->m_cancel_sem);
	    
	    }
	    else
	    {
		p_fusion_http_net->m_download_status = MS_STATUS_OK;
	    }
	    break;

	case HTTP_API_ASYNC_EVENT_ERROR:	    
        XDEBUG_TRACE1_2("HTTP lib return with err status %d http_code is %d", status, p_fusion_http_net->m_http_code);
	    /* here in case of err in the HTTP activity, or MS return err status in one of the CBs (e.g.in case of bad http status code)*/
	    if((p_fusion_http_net->m_http_code < 200) || (p_fusion_http_net->m_http_code > 299))
	    {	    		
		if(p_fusion_http_net->m_http_code == 404)
		{ /* content not found */
		    p_fusion_http_net->m_download_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;		
		}
		else
		{ /* any other http failure */
		    p_fusion_http_net->m_download_status = MS_STATUS_NETWORK_ERROR;
		}
	    }
	    else 
	    {/* here if HTTP status code is ok. Going to convert the status got from Httplib */
		p_fusion_http_net->m_download_status = p_fusion_http_net->HttplibStatus2MsStatus(status);    
	    }	    
	    break;

	case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
	    /* here in case the caller canceled the network operaion */
	    XDEBUG_TRACE1_0("Releasing the cancel sem");
	    MS_PORT_ReleaseSemaphore(p_fusion_http_net->m_cancel_sem);
	    
	    if(p_fusion_http_net->m_canceled_internally_due_to_timeout == XFALSE)
	    {
		p_fusion_http_net->m_download_status = MS_STATUS_OPERATION_CANCELED;
	    }
	    else
	    {
		p_fusion_http_net->m_download_status = MS_STATUS_NETWORK_TIMED_OUT;

		p_fusion_http_net->m_canceled_internally_due_to_timeout =XFALSE;
	    }
	    
	    break;
	case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
	    MS_ASSERT("RESET_BY_CLIENT event is not expected form HTTP lib");
	    break;	    	    
    }
    
    /* here after the network operation is completely done (receiving all of the data or the operation was canceled/failed)  */
    p_fusion_http_net->m_is_active_http_operation = XFALSE;

    if(p_fusion_http_net->m_ms_sem_is_taken == XTRUE)
    {
	p_fusion_http_net->m_ms_sem_is_taken = XFALSE;
       p_fusion_http_net->UnBlockMs();
    }
    return;
}

/*===========================================================================*/
void FUSION_HTTP_NET_LAYER::ReceiveTimeOutCallback(TIMER_EVENT  event,
						   void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ReceiveTimeOutCallback");    
    
    FUSION_HTTP_NET_LAYER     *p_fusion_http_net = (FUSION_HTTP_NET_LAYER*)p_timer_owner;
    
    if (event == E_TIMER_EVENT_TICKED)
    {
	XDEBUG_TRACE1_0("receive timeout occured, switching to network thread to stop the receive operation");
	/* switching to a network thread to call HTTPlib to stop this data retrieval and call the ReadDone CB.
	   IMPORTANT!! - we must have more than one MS network threads for this to operate well 
	   as the network thread which is being used  for  read shoule be still blocked on semaphore */
	THREAD_POOL_SwitchToThread(StopDataRetreival,
				   E_THREAD_POOL_TYPE_NETWORK,
				   p_fusion_http_net,
				   NULL,
				   0,
				   "STOP_HTTPLIB_DATA_RECEIVING");
    }
    return;
}

/*===========================================================================*/
void FUSION_HTTP_NET_LAYER::StopDataRetreival(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopDataRetreival");

    SYSTEM_STATUS httplib_status = HTTP_API_E_OK;

    FUSION_HTTP_NET_LAYER     *p_fusion_http_net = (FUSION_HTTP_NET_LAYER*)nfy_data.nfy_requested_data.p_user_data;
    
    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    
    if(p_fusion_http_net->m_num_recieved_headers > 0)
    {
	XDEBUG_TRACE1_0("network read operation was timed out, request ReadDone CB from HTTPLib");
    
	p_fusion_http_net->m_download_status = MS_STATUS_NETWORK_TIMED_OUT;
	
	/* this call will cause HTTPlib to stop this read operation and call the read done CB with the data that was read until this point.
	   after this CB MS can continue issue another read request to continue read the data from the point we stopped */
	httplib_status = HTTP_API_TriggerWriteCallback(p_fusion_http_net->m_httplib_handle,
						       HTTP_API_ACTIVATE_TRIGGER);
	MS_ASSERT(httplib_status == HTTP_API_E_OK);
	
    }
    else /* here in case of timeout even before headers CB was called (cab be due to connection failure or something like that)
	    in this case we're canceling the download and waiting ti eventCB */
    {
	p_fusion_http_net->m_download_status = MS_STATUS_NETWORK_TIMED_OUT;

	XDEBUG_TRACE1_0("network read operation was timed out before even headers were downloaded, internally canceling the download");
	
	p_fusion_http_net->m_canceled_internally_due_to_timeout = XTRUE;
	p_fusion_http_net->DoCancel();
    }       

    return;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::HttplibStatus2MsStatus(SYSTEM_STATUS http_lib_status)
{

    XDEBUG_DEFINE_FUNC_INFO("HttplibStatus2MsStatus");
    switch (http_lib_status)
    {
	case HTTP_API_E_OK:
	    return MS_STATUS_OK;
	    break;

	case HTTP_API_E_INTERNAL_ERROR:
	case HTTP_API_E_FAILED_INIT:
	    return MS_STATUS_NETWORK_IP_ERR_INTERNAL;
	    break;
	case HTTP_API_E_UNSUPPORTED_PROTOCOL:
	    return MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR;
	    break;
	case HTTP_API_E_URL_MALFORMAT:
	    return MS_STATUS_NETWORK_IP_ERR_INVALID_URL;
	    break;
	case HTTP_API_E_COULDNT_RESOLVE_PROXY:
	    XDEBUG_TRACE1_0("got HTTP_API_E_COULDNT_RESOLVE_PROXY from HTTPlib");
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_COULDNT_RESOLVE_HOST:
	    XDEBUG_TRACE1_0("got HTTP_API_E_COULDNT_RESOLVE_HOST from HTTPlib");
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_COULDNT_CONNECT:         
	    XDEBUG_TRACE1_0("got HTTP_API_E_COULDNT_CONNECT from HTTPlib");
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_PARTIAL_FILE:
	    XDEBUG_TRACE1_0("got HTTP_API_E_PARTIAL_FILE from HTTPlib");
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_HTTP_RETURNED_ERROR:
	    XDEBUG_TRACE1_0("got HTTP_API_E_HTTP_RETURNED_ERROR from HTTPlib");    
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_WRITE_ERROR:
	    XDEBUG_TRACE1_0("got HTTP_API_E_WRITE_ERROR from HTTPlib");
	    return MS_STATUS_NETWORK_ERROR;
		break;
	case HTTP_API_E_READ_ERROR:             
	    XDEBUG_TRACE1_0("got HTTP_API_E_WRITE_ERROR from HTTPlib");
	    return MS_STATUS_NETWORK_ERROR;	    
	    break;
	case HTTP_API_E_OUT_OF_MEMORY:          
	    XDEBUG_TRACE1_0("got HTTP_API_E_OUT_OF_MEMORY from HTTPlib");	    
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_OPERATION_TIMEOUTED:
		return MS_STATUS_NETWORK_TIMED_OUT;
		break;
	case HTTP_API_E_HTTP_RANGE_ERROR:       
	    XDEBUG_TRACE1_0("got HTTP_API_E_HTTP_RANGE_ERROR from HTTPlib");	    
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_HTTP_POST_ERROR:        
	    XDEBUG_TRACE1_0("got HTTP_API_E_HTTP_POST_ERROR from HTTPlib");	    
	    return MS_STATUS_NETWORK_ERROR;
		break;
	case HTTP_API_E_BAD_DOWNLOAD_RESUME:    
	    XDEBUG_TRACE1_0("got HTTP_API_E_BAD_DOWNLOAD_RESUME from HTTPlib");	    
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_FILE_COULDNT_READ_FILE:
	    XDEBUG_TRACE1_0("got HTTP_API_E_FILE_COULDNT_READ_FILE from HTTPlib");	    
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_ABORTED_BY_CALLBACK:
	    XDEBUG_TRACE1_0("got MS_STATUS_OPERATION_CANCELED from HTTPlib");	    
	    return MS_STATUS_OPERATION_CANCELED;
		break;
	case HTTP_API_E_BAD_FUNCTION_ARGUMENT:   
	    XDEBUG_TRACE1_0("got HTTP_API_E_BAD_FUNCTION_ARGUMENT from HTTPlib");	    
	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_TOO_MANY_REDIRECTS:
	    XDEBUG_TRACE1_0("got HTTP_API_E_TOO_MANY_REDIRECTS from HTTPlib");	         
	    return MS_STATUS_NETWORK_ERROR;
		break;
	case HTTP_API_E_GOT_NOTHING:
	    XDEBUG_TRACE1_0("got HTTP_API_E_GOT_NOTHING from HTTPlib");	                     
	    return MS_STATUS_NETWORK_ERROR;
		break;
	case HTTP_API_E_SEND_ERROR:
	    XDEBUG_TRACE1_0("got HTTP_API_E_SEND_ERROR from HTTPlib");	                                 
	    return MS_STATUS_NETWORK_ERROR;
		break;
	case HTTP_API_E_RECV_ERROR:
	    XDEBUG_TRACE1_0("got HTTP_API_E_RECV_ERROR from HTTPlib");	                                 
       	    return MS_STATUS_NETWORK_ERROR;
	    break;
	case HTTP_API_E_BAD_CONTENT_ENCODING:
	    XDEBUG_TRACE1_0("got HTTP_API_E_BAD_CONTENT_ENCODING from HTTPlib");	                                 
       	    return MS_STATUS_NETWORK_ERROR;	    
	    break;
	case HTTP_API_E_FILESIZE_EXCEEDED:
	    XDEBUG_TRACE1_0("got HTTP_API_E_FILESIZE_EXCEEDED from HTTPlib");	                         
	    return MS_STATUS_NETWORK_ERROR;        
	    break;
	case HTTP_API_E_SEND_FAIL_REWIND:
	    XDEBUG_TRACE1_0("got HTTP_API_E_SEND_FAIL_REWIND from HTTPlib");	                         
	    return MS_STATUS_NETWORK_ERROR;        
	    break;
	case HTTP_API_E_LOGIN_DENIED:
	    XDEBUG_TRACE1_0("got HTTP_API_E_LOGIN_DENIED from HTTPlib");	                         
	    return MS_STATUS_NETWORK_ERROR;                  
	    break;
	    
	    
	default:
	    XDEBUG_TRACE1_0("got unknown err from HTTPlib");	                         
	    return MS_STATUS_NETWORK_ERROR;
	    break;
    }
    
    MS_ASSERT_ZERO("didn't find machnig status");
    return MS_STATUS_ERROR;		
}
/*===========================================================================*/
/* line is a http header in format "header:data"*/
MS_STATUS FUSION_HTTP_NET_LAYER::ConvertLineToNetworkHeader(_in_ const char *line, 
							    _out_ NETWORK_HEADER *p_header, 
							    _out_ XBOOL *is_needed) const
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertLineToNetworkHeader");
    char 		 header_type[MAX_HEADER_LENGTH + 1];
    char 		 header_data[MAX_HEADER_LENGTH + 1];
    MS_STATUS  	 	 ms_status = MS_STATUS_OK;
    unsigned int 	 i;
    const char 		*p_chr;
    int 		line_length;

    line_length = strnlen(line, MAX_HEADER_LENGTH + 1);
    if (line_length > (int)MAX_HEADER_LENGTH)
    {
	XDEBUG_ERR1_1("HTTP header string is longer than expected (>%d). Return error",
	    MAX_HEADER_LENGTH);
	XERR_RAISE(ms_status, MS_STATUS_OK);
    }

    /* need to add some protective code before strncpy */

    /* parse header_type & data from line*/
    p_chr = strchr(line,HEADER_DELIMIT);
    if (p_chr != XNULL)
    {
	XDEBUG_TRACE2_2("found : , p_chr-line = %d, strlen(line)- (p_chr-line) = %d", p_chr-line, strlen(line)- (p_chr-line));
	strncpy(header_type, line, (p_chr- line));
	header_type[p_chr- line] = '\0'; /* set null termination  */
	strncpy(header_data, p_chr+1, strlen(line)- (p_chr-line));
	header_data[strlen(line)- (p_chr-line)] = '\0'; /* set null termination  */
	XDEBUG_TRACE1_2("header_type = %s, header_data = %s",header_type, header_data);
    }
    else
    {
	XDEBUG_WARN1_0("didn't find ':' in header line");
	ms_status = MS_STATUS_NETWORK_ERROR;
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    /* convert the header type to enum, and convert data from string to correct type*/
    p_header->m_type = E_NETWORK_HEADER_INVALID;
    *is_needed = XFALSE;

    for (i=0; i<sizeof(MappingHeaders)/sizeof(MappedHeader); i++)
    {
	if (strcmp(header_type, MappingHeaders[i].header_name) == 0 )
	{
	    XDEBUG_TRACE3_1("found a match to header_type %s", header_type);
	    p_header->m_type = MappingHeaders[i].header_type;
	    *is_needed = XTRUE;
	    
	    switch (p_header->m_type)
	    {
		case E_NETWORK_HEADER_RANGE:	    
		    /* p_header->u.m_range array is 64 bytes length, while header_data is up to 150 bytes, hence - using strncpy
		       to copy only 64 bytes (while assuming that header_data already contains null-terminator in these bytes) */
                    strncpy(p_header->u.m_range, header_data, 64);
		    break;
		case E_NETWORK_HEADER_CONTENT_LENGTH:
		    p_header->u.m_content_length = strtol(header_data,NULL,0);
		    break;
		case E_NETWORK_HEADER_CM_CONNECTION:
		    p_header->u.m_cm_connection = atoi(header_data);
		    break;
		case E_NETWORK_HEADER_SPEED:
		    p_header->u.m_speed =  strtol(header_data,NULL,0);
		    break;
		case E_NETWORK_HEADER_IS_IFRAME:
		    /* @todo need to improve this */
		    if (strncmp(header_data, " XTRUE",strlen(" XTRUE")) == 0)
		    {
			p_header->u.m_is_key_frame = XTRUE;
		    }
		    else if (strncmp(header_data, " XFALSE",strlen(" XFALSE")) == 0)
		    {
			p_header->u.m_is_key_frame = XFALSE;
		    }
		    else
		    {
			MS_ASSERT_ZERO("invalid bool value");
			*is_needed=XFALSE;
		    }
		    break;
		case E_NETWORK_HEADER_IFRAME_INTERVAL:
		    p_header->u.m_key_frame_display_interval = atoi(header_data);
		    break;
		case E_NETWORK_HEADER_CONNECTION_TYPE:
		    p_header->u.m_connection_type = (NETWORK_CONNECTION_CHANNEL_TYPE) atoi(header_data);
		    break;
		case E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE: 
		    p_header->u.m_concrete_command_complete_type =(CONCRETE_COMMAND_COMPLETED_TYPE) atoi(header_data);
		    
		    break; 
		case E_NETWORK_HEADER_MS_PROTOCOL_VERSION:
		    p_header->u.m_protocol_version = (NETWORK_PROTOCOL_VERSION) atoi(header_data);
		    break;
		case E_NETWORK_HEADER_FLUSH:
		    /* @todo need to improve this */
		    if (strncmp(header_data, " XTRUE", strlen(" XTRUE")) == 0)
		    {
			p_header->u.m_should_flush = XTRUE;
		    }
		    else if (strncmp(header_data, " XFALSE",strlen(" XFALSE")) == 0)
		    {
			p_header->u.m_should_flush = XFALSE;
		    }
		    else
		    {
			XDEBUG_TRACE1_1("header_data = <%s>", header_data);
			MS_ASSERT_ZERO("invalid bool value");
			*is_needed=XFALSE;
		    }
		    break;
		case E_NETWORK_HEADER_GET_POSITION_METHOD:
		    p_header->u.m_get_pos_method = (GET_POSITION_METHOD) atoi(header_data);
		    break;
		case E_NETWORK_HEADER_POSITION_RETRIVED:
		    ms_status = MSUTILS::CharToXI64(header_data, &p_header->u.m_pts);
		    MS_XERR_AB(ms_status == MS_STATUS_OK);
		    XDEBUG_TRACE1_3("position retrieved with pts=(%ld, %lu), was build from %s",
				    MSUTILS::XI64Hi(&p_header->u.m_pts),
				    MSUTILS::XI64Low(&p_header->u.m_pts),
				    header_data);
		    break;
		case E_NETWORK_HEADER_SYNC_NUM:
		    p_header->u.m_sync_num = atoi(header_data);
		    break;
		case E_NETWORK_HEADER_RESULT_STATUS:
		    p_header->u.m_result_status = (MS_STATUS) atoi(header_data);
		    break;
		case E_NETWORK_HEADER_COMMAND_TYPE:
		    p_header->u.m_command_type =(COMMAND_TYPE) atoi(header_data);
		    break;
		    
		case E_NETWORK_HEADER_RESPONSE:
		case E_NETWORK_HEADER_REQUEST:
		    /* these header type can't be handle here as this function assume the header is from type
		     header:value and it not the case in status line */
		    MS_ASSERT_ZERO("invalid header type");
 		    break;
		case E_NETWORK_HEADER_REDIRECTED_URL:
		    XDEBUG_TRACE1_0("REDIRECT Not supported yet...");
		    break;
		case E_NETWORK_HEADER_CHUNKED_ENCODING:
		    if (strstr(header_data, "chunked")!= '\0')
		    {
			p_header->u.m_is_xfer_encoding_chunked = XTRUE;
		    }
		    else
			{
			p_header->u.m_is_xfer_encoding_chunked = XFALSE;
		    }
		    break;
		case E_NETWORK_HEADER_REQUEST_URL:
		case E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER:
		case E_NETWORK_HEADER_DRM_IV:
		case E_NETWORK_HEADER_DRM_SUB_LICENSE:
		case E_NETWORK_HEADER_DRM_LICENSE:
		case E_NETWORK_HEADER_STREAMING_MODE:
		case E_NETWORK_HEADER_CLIENT_JITTER:
		case E_NETWORK_HEADER_MS_KEEP_ALIVE:
		case E_NETWORK_HEADER_CLIENT_BUFFER:
		case E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
		case E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
		case E_NETWORK_HEADER_TIME_SEEK_RANGE:
		case E_NETWORK_HEADER_CONNECTION_CLOSE:
		case E_NETWORK_HEADER_CONTENT_TYPE:
		case E_NETWORK_HEADER_GET_CONTENT_FEATURES:
		case E_NETWORK_HEADER_CONTENT_FEATURES:
		case E_NETWORK_HEADER_PLAY_SPEED:
		case E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE:
		case E_NETWORK_HEADER_APP_INFO: 
		case E_NETWORK_HEADER_HOST:
		case E_NETWORK_HEADER_ACCEPT:
		    XDEBUG_TRACE1_1("Header %s is not supported", header_type);
		    break;
		case E_NETWORK_HEADER_INVALID:
		case E_NETWORK_HEADER_LAST:
		    MS_ASSERT_ZERO("invalid header type");
		    break;
	    }
	    break; /* out from the for loop*/
	}
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS FUSION_HTTP_NET_LAYER::ConvertNetworkHeaderToLine( _in_ const NETWORK_HEADER 	*p_header,
						      _out_ char* 	 	 line,
						      _in_ unsigned int	 	 line_length) const
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertNetworkHeaderToLine");
    MS_STATUS 		ms_status = MS_STATUS_OK;
    unsigned int 	i;
    XBOOL 		found 	  = XFALSE;
    char 		xi64_str[50];
    
    /* find the location in the mapping table*/
    for (i=0; i<sizeof(MappingHeaders)/sizeof(MappedHeader); i++)
    {
	if (p_header->m_type == MappingHeaders[i].header_type )
	{
	    found = XTRUE;
	    break;
	}
    }
    /* verify we found it.*/
    MS_XERR_AB(found==XTRUE);

    /* @todo need to add some protective code before sprintf */
    switch (p_header->m_type)
    {
	case E_NETWORK_HEADER_RANGE:	    
	    sprintf (line, "%s: %s",MappingHeaders[i].header_name, p_header->u.m_range);
	    break;
	case E_NETWORK_HEADER_CONTENT_LENGTH:
	    sprintf (line, "%s: %lu",MappingHeaders[i].header_name, p_header->u.m_content_length);
	    break;
	case E_NETWORK_HEADER_CM_CONNECTION:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_cm_connection);
	    break;
	case E_NETWORK_HEADER_CONNECTION_TYPE:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_connection_type);
	    break;
	case E_NETWORK_HEADER_MS_PROTOCOL_VERSION:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_protocol_version);
	    break;
	case E_NETWORK_HEADER_SPEED:
	    sprintf (line, "%s: %ld",MappingHeaders[i].header_name, p_header->u.m_speed);
	    break;
	case E_NETWORK_HEADER_IS_IFRAME:
	    /* @todo need to improve this, do I really want to to write XTRUE/XFALSE??? */
	    sprintf (line, "%s: %s",MappingHeaders[i].header_name, XBOOL_TO_STRING(p_header->u.m_is_key_frame));
	    break;
	case E_NETWORK_HEADER_IFRAME_INTERVAL:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_key_frame_display_interval);
	    break;
	case E_NETWORK_HEADER_FLUSH:
	    /* @todo need to improve this, do I really want to to write XTRUE/XFALSE??? */
	    sprintf (line, "%s: %s",MappingHeaders[i].header_name, XBOOL_TO_STRING(p_header->u.m_should_flush));
	    break;
	case E_NETWORK_HEADER_GET_POSITION_METHOD:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_get_pos_method);
	    break;
	case E_NETWORK_HEADER_POSITION_RETRIVED:
	    /* pass XI64 numbers as "high, low" */
	    XDEBUG_TRACE1_2("about to send position retrieved with pts=(%ld, %lu)",
			    MSUTILS::XI64Hi(&p_header->u.m_pts),
			    MSUTILS::XI64Low(&p_header->u.m_pts));
	    ms_status = MSUTILS::XI64ToChar(xi64_str, &p_header->u.m_pts, 50);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    sprintf(line, "%s: %s",MappingHeaders[i].header_name, xi64_str);
	    break;
	case E_NETWORK_HEADER_SYNC_NUM:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_sync_num);
	    break;
	case E_NETWORK_HEADER_RESPONSE:
	    if (p_header->u.m_response_status == MS_STATUS_OK)
	    {
		sprintf (line, "HTTP/1.1 200 OK");
	    }
	    else
	    {
		sprintf (line, "HTTP/1.1 400 Bad Request"); /* AKATZ - need to put status*/
	    }
	    break;
	case E_NETWORK_HEADER_REQUEST:
	    sprintf(line, "GET /%s HTTP/1.1" LINE_DELIMIT "Host: %s:%s" LINE_DELIMIT "Accept: */*", m_page, m_ip, m_port); 
	    break;
	case E_NETWORK_HEADER_RESULT_STATUS:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_result_status);
	    break;
	case E_NETWORK_HEADER_COMMAND_TYPE:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_command_type);
	    break;
	case E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE:
	    sprintf (line, "%s: %d",MappingHeaders[i].header_name, p_header->u.m_concrete_command_complete_type);
	    break; 

	case E_NETWORK_HEADER_REQUEST_URL:
	case E_NETWORK_HEADER_APP_INFO: 
	case E_NETWORK_HEADER_REDIRECTED_URL: 
	case E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER:
	case E_NETWORK_HEADER_STREAMING_MODE:	    
	case E_NETWORK_HEADER_DRM_IV:
	case E_NETWORK_HEADER_DRM_LICENSE:
	case E_NETWORK_HEADER_DRM_SUB_LICENSE:
	case E_NETWORK_HEADER_CLIENT_JITTER:
	case E_NETWORK_HEADER_MS_KEEP_ALIVE:
	case E_NETWORK_HEADER_CLIENT_BUFFER:
	case E_NETWORK_HEADER_CHUNKED_ENCODING:
	case E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
	case E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
	case E_NETWORK_HEADER_TIME_SEEK_RANGE:
	case E_NETWORK_HEADER_CONNECTION_CLOSE:
	case E_NETWORK_HEADER_CONTENT_TYPE:
	case E_NETWORK_HEADER_GET_CONTENT_FEATURES:
	case E_NETWORK_HEADER_CONTENT_FEATURES:
	case E_NETWORK_HEADER_PLAY_SPEED:
	case E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE:
	case E_NETWORK_HEADER_HOST:
	case E_NETWORK_HEADER_ACCEPT:
	    MS_ASSERT_ZERO("HEADER NOT SUPPORTED");
	    break;
	case E_NETWORK_HEADER_INVALID:
	case E_NETWORK_HEADER_LAST:
	    MS_ASSERT_ZERO("invalid header type");
	    break;
    }

/*     /\* +2 because of ': '*\/ */
/*     if (output_header_length < (strlen(p_header_name) + strlen(p_header->u.p_data) +2 )) */
/*     { */
/* 	MS_ASSERT_ZERO("buffer alloacetd for output header is too small"); */
/* 	ms_status = MS_STATUS_ERROR; */
/*     } */
/*     else */
/*     { */
/* 	sprintf (p_output_header, "%s: %s",p_header_name, p_header->u.p_data); */
/*     } */
XDEBUG_EXIT_POINT:
    return ms_status;    
}

