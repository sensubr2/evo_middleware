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
/* system include files */

#include <stdio.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

/* project include files */
#include "httpserver_api.h"
#include "ms_xdebug.h"
#include "ms_utils.hpp"     /* for XBOOL_TO_STRING */
#include "ms_port.h"      /* for getTid() */
#include "systemobject.h" /* for SYSTEMOBJECT_STATUS_NOT_OK */

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define MAX_URI_LEN 256


#define MAX_HEADER_NAME_LEN 32
#define MAX_HEADER_VAL_LEN 64
#define MAX_HTTP_HEADERS_NUM 10
#define MAX_HTTP_NETWORK_SERVERS 1

#define MAX_HTTP_CLIENTS         10

typedef struct _HTTPSERVER_PBag_t {
    char m_ipaddr[256] ; 
    int m_port ; 
    char m_uri[MAX_URI_LEN ] ; 
    void * m_user_data ; 
    HTTPSERVER_API_Uri_CB_t m_uri_cb; 
}HTTPSERVER_PBag_t; 

typedef struct _HTTPSERVER_PBAG_ENTRIES{
    HTTPSERVER_PBag_t 	param_bag; 
    XBOOL 		is_occupied; 
}HTTPSERVER_PBAG_ENTRIES; 


typedef struct _HTTP_HEADER {
    char 	header_name[MAX_HEADER_NAME_LEN] ; 
    char 	header_val[MAX_HEADER_VAL_LEN]; 
}HTTP_HEADER; 


typedef struct _HTTP_REQUEST{
    int 	 num_headers; 
    char         uri[MAX_URI_LEN]; 
    HTTP_HEADER http_header[MAX_HTTP_HEADERS_NUM];
}HTTP_REQUEST; 

/*@tbd shali: for future use , when we can have more than one client , use the below and possilby add some more informaiton.*/

typedef struct _HTTPSERVER_Connection_t
{
    HTTPSERVER_API_CB_STATUS_t  cb_status;	/*!< Status returned with the callback */
    HTTPSERVER_PBag_t           pbag;	/*!< Pbag that is related to the request handled in this connection */
    HTTP_REQUEST 		http_request; 
    int 			socket_fd; 
    char                        ip[16]; /* suites ipv4 only, xxx.xxx.xxx.xxx*/
}HTTPSERVER_Connection_t;

/*****************************************************************************\
\Variables
\*****************************************************************************/
static int sd_current; /* the socket_fd to return to the client to be used for the sending */

static XBOOL server_is_running = XFALSE;
static void *ServerThreadSem = XNULL; /* used for server thread creation */
static void *PbagContainerSem = XNULL; /* used to protect param bag list */

static int s_httpserver_init_counter = 0; /* counts the number of servers. currenlty not used */


static const char* url_prefix = "stream/rec*";
static SYSTEMSTRING_Handle url_prefix_handle;


/*@todo , we currently support only one server.  */
static HTTPSERVER_PBAG_ENTRIES g_parameter_bag; 
static HTTPSERVER_Connection_t g_connection_hanlde;

static HTTPSERVER_Connection_t g_http_clients[MAX_HTTP_CLIENTS];

PRVFUNC HTTPSERVER_PBag_t *AllocateParamBag(void) ;

PRVFUNC void FreeParamBag(HTTPSERVER_PBag_t *param_bag) ; 

void * send_body_thread_func(void *args);


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/* internal methods to establish the TCP connections. */
PRVFUNC void HTTP_StartListen(void);
PRVFUNC void *HTTPServerThread(void *arg);
PRVFUNC void CreateConnectionThread(HTTPSERVER_PBag_t * a_pPbag);
PRVFUNC void *ConnectionThread(void *p_arg);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_HTTP_SERVER_FILE_ID, "HTTPSERVER");


/** 
 * @brief retrieve parameter bag entry in global array. 
 * @return valid entry of the param bag. 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */

PRVFUNC HTTPSERVER_PBag_t *AllocateParamBag() 
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateParamBag");
    XDEBUG_TRACE1_0("IN");
    /* currently it's quite stupid to use semaphores but this is for future usage. */
    MS_PORT_AcquireSemaphore(PbagContainerSem);
    HTTPSERVER_PBag_t *param_bag = XNULL; 

    param_bag = &g_parameter_bag.param_bag; 
    g_parameter_bag.is_occupied = XTRUE; 

    MS_PORT_ReleaseSemaphore(PbagContainerSem);

    return param_bag; 
}
/** 
 * @brief Freeing param bag element. 
 * @pre AllocateParamBag 
 * 
 * @param param_bag parameter bag .. 
 * 
 * @temporal synchronous, immediate 
 */
PRVFUNC void FreeParamBag(HTTPSERVER_PBag_t *param_bag) 
{
    XDEBUG_DEFINE_FUNC_INFO("FreeParamBag");
    XDEBUG_TRACE1_0("IN");
    MS_PORT_AcquireSemaphore(PbagContainerSem);
    
    XDEBUG_ASSERT(g_parameter_bag.is_occupied == XTRUE); 
    g_parameter_bag.is_occupied =XFALSE;
    MS_PORT_ReleaseSemaphore(PbagContainerSem);

}

/** 
 * @brief iniitalize the http server. 
 * @return initialization status. 
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS HTTPSERVER_API_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_Init");
    int i;
    XDEBUG_TRACE1_0("IN");

    MS_PORT_CreateSemaphore(&PbagContainerSem, 1); /* Not Locked */

    g_parameter_bag.is_occupied = XFALSE ; 
    s_httpserver_init_counter++; 
    for(i=0; i<MAX_HTTP_CLIENTS; i++)
    {
	g_http_clients[i].socket_fd = -1; 
    }
    return HTTPSERVER_API_STATUS_OK;
}

/** 
 * @brief create parameter back for the new request. 
 * @pre  http server should be initialized. 
 * 
 * @param pbag  parameter bag. 
 * 
 * @return status. 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
SYSTEM_STATUS HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_Create");
    XDEBUG_TRACE1_0("IN");

    HTTPSERVER_PBag_t *pbag_int ;


    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO(("HTTPSERVER API not initialised "));
        return  HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    pbag_int = AllocateParamBag();
    *pbag = (HTTPSERVER_API_PBag_t)pbag_int;
    XDEBUG_TRACE1_1("return pbag = %p ", *pbag);
    return  HTTPSERVER_API_STATUS_OK;
}

/** 
 * @brief Destroy param bag used for this connection..
 * 
 * @param pbag 
 * 
 * @temporal synchronous, immediate 
 */
SYSTEM_STATUS HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_Destroy");
    XDEBUG_TRACE1_0("IN");
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;


    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO("HTTPSERVER API not initialised ");
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        XDEBUG_ASSERT_ZERO("Invalid parameters ");
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    FreeParamBag(pbag_int) ; 
    return ret_status;
}

/** 
 * @brief set the URL in the param bag. this URI is something we would like to register to (prefix) . 
 * 
 * @param pbag the user handle. 
 * @param uri  the prefix to register to. 
 * 
 * @temporal synchronous, immediate
 */

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBag_t pbag,
                                               char * uri)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_SetParam_Uri");
    XDEBUG_TRACE1_0("IN");
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;
    XDEBUG_TRACE1_2("pbag : %p, uri : %p",pbag,uri);

    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||(XNULL == uri))
    {
        XDEBUG_ASSERT_ZERO("Invalid parameters ");
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(uri,""))
    {
        XDEBUG_ASSERT_ZERO("Invalid parameters ");
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(uri," "))
    {
        XDEBUG_ASSERT_ZERO("Invalid parameters ");
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(uri,".."))
    {
        XDEBUG_ASSERT_ZERO("Invalid parameters ");
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        XDEBUG_TRACE1_1("uri : %s",uri);

        size = (uint32_t)strlen(uri) + 1U;
	(void)memset(pbag_int->m_uri,0,strlen(uri));
	(void)strncat(pbag_int->m_uri,uri,size);
    }
    return ret_status;
}
/** 
 * @brief set callback data
 * 
 * @param pbag 
 * @param user_data 
 * 
 * @return 
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBag_t pbag,
                                                      HTTPSERVER_API_UserData_t user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_SetParam_UriCb_Data");
    XDEBUG_TRACE1_0("IN");

    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;


    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO("HTTPSERVER API not initialised ");
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        XDEBUG_ASSERT_ZERO(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    pbag_int->m_user_data = user_data;
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBag_t pbag,
                                                 HTTPSERVER_API_Uri_CB_t uri_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_SetParam_UriCb");
    XDEBUG_TRACE1_0("IN");
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    XDEBUG_TRACE1_2("pbag : %p, uri_callback : %p",pbag,uri_callback);

    XDEBUG_TRACE1_1("in ret status=%d",ret_status);

    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO("HTTPSERVER API not initialised ");
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (XNULL == uri_callback))
    {
        XDEBUG_ASSERT_ZERO("Invalid parameters ");
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else 
    {
	XDEBUG_TRACE1_1("Set callback URI to %p",uri_callback);
	pbag_int->m_uri_cb = uri_callback;
    }

    XDEBUG_TRACE1_1("out ret status=%d",ret_status);

    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag,
                                                  char * ipaddr)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_SetParam_IpAddr");
    XDEBUG_TRACE1_0("IN");
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;
    char * ipaddr_localhost = "127.0.0.1";
    char * tmp_ipaddr = XNULL;

    XDEBUG_TRACE1_2("pbag : %p, ipaddr : %p",pbag,ipaddr);

    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO("HTTPSERVER API not initialised ");
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (XNULL == ipaddr))
    {
        XDEBUG_ASSERT_ZERO(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(ipaddr,""))
    {
        XDEBUG_ASSERT_ZERO(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        XDEBUG_TRACE1_1("ipaddr : %s",ipaddr);

        if(!strcmp(ipaddr,"localhost"))
        {
            tmp_ipaddr = ipaddr_localhost;
        }
        else
        {
            tmp_ipaddr = ipaddr;
        }

        size = (uint32_t)strlen(tmp_ipaddr) + 1U;
	(void)memset(pbag_int->m_ipaddr,0,strlen(tmp_ipaddr));
	(void)strncat(pbag_int->m_ipaddr,tmp_ipaddr,strlen(tmp_ipaddr));
    }

    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag,
                                                uint16_t port)
{
    static uint32_t s_Port = 0;
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_PBAG_SetParam_Port");
    XDEBUG_TRACE1_0("IN");
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

	if (s_Port == 0)
	{
		s_Port = port;
	}
    /* OFR_DBG */
    port = s_Port; 
    s_Port++;
    
    
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    XDEBUG_TRACE1_1("SHALI: before printing port (%d)..." , port);
    
    XDEBUG_TRACE1_2("pbag : %p, port : %u",pbag,port);

    XDEBUG_TRACE1_1("SHALI: after printing port (%d)..." , port);
    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (0U == port))
    {
        XDEBUG_ASSERT_ZERO(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        XDEBUG_TRACE1_1("port : %u",port);

        pbag_int->m_port = port;
    }
    return ret_status;
}
SYSTEM_STATUS HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    pthread_t http_server_thread ; 

    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_Register_Uri_CB");
    XDEBUG_TRACE1_0("-IN-");
    server_is_running = XTRUE;
    /* Create this semaphore locked so we can block at the end of the init */
    MS_PORT_CreateSemaphore(&ServerThreadSem, 0); /* locked */

    pthread_create(&http_server_thread, NULL, HTTPServerThread, NULL ); 

    /* There will be no connection between the caller and the thread.
       the thread will listen to http port and not on the pipd.
       two issues:
       1. can improve to listen to both
       2. for now , how will I term the socket ? */
    MS_PORT_ReleaseSemaphore(ServerThreadSem);

    XDEBUG_TRACE1_0("HTTP SERVER initiated");

    /* prepare http header struct */
    return  HTTPSERVER_API_STATUS_OK;
}


/* ===================================================================================================================*/
/* this function is not part of the HTTP server, but just
   simulating it here until we have the SCM componenet ready for the HN projecr*/
SYSTEM_STATUS SCM_GetStreamingPath(SYSTEMSTRING_Handle *str_path)
{
    XDEBUG_DEFINE_FUNC_INFO("SCM_GetStreamingPath");
    XDEBUG_TRACE1_0("-IN-"); 
    SYSTEM_STATUS sys_stat;
    /* Create system string for use in SCM_GetStreamingPath */
    sys_stat = SYSTEMSTRING_Create((uint8_t*)url_prefix,
				   strlen(url_prefix),
				   SYSTEMSTRING_ENCODING_UTF8,
				   SYSTEMLANG_ANY,
				   true,
				   &url_prefix_handle);

    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        /* NOTE: SYSTEMSTRING requires a prior call to MEMMAN_API_MemoryInit */
        MS_ASSERT_ZERO("Failed to create system string for URL prefix");
	return HTTPSERVER_API_STATUS_FAILURE; 
    }
    *str_path = url_prefix_handle;
    return SYSTEMOBJECT_STATUS_OK; //MS_STATUS_OK;
}


/* ============================ private functions =========================*/
PRVFUNC void HTTP_StartListen(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTP_StartListen");

    int sd;
    unsigned int addrlen;
    struct sockaddr_in sin;
    struct sockaddr_in pin; /* get an internet domain socket */
    HTTPSERVER_PBag_t l_Pbag;
   
    XDEBUG_TRACE1_0("creating socket");

    if ((sd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    {
	perror("socket");
	exit(1);
    } /* complete the socket structure */
    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = INADDR_ANY;

    l_Pbag = g_parameter_bag.param_bag; 
    sin.sin_port = htons(g_parameter_bag.param_bag.m_port);/* bind the socket to the port number */

    XDEBUG_TRACE1_1("bind socket to port %d" , g_parameter_bag.param_bag.m_port);
    if (bind(sd, (struct sockaddr *) &sin, sizeof(sin)) == -1)
    {
	printf("error binding port\n");
	perror("bind");
	exit(1);
    } /* show that we are willing to listen */
    XDEBUG_TRACE1_0("listen to socket");

    if (listen(sd, 6) == -1)
    {
	perror("listen");
	exit(1);
    } /* wait for a client to talk to us */
    addrlen = sizeof(pin);
    while(XTRUE)
    {
	XDEBUG_TRACE1_0("before accept");
	
	if ((g_connection_hanlde.socket_fd  = accept(sd, (struct sockaddr *) &pin, &addrlen)) == -1)
	{
	    perror("accept");
	    continue;
	} /* if you want to see the ip address and port of the client, uncomment the next two lines */
	XDEBUG_TRACE1_3("got connection from %s on port %d , using socket fd %d",
			inet_ntoa(pin.sin_addr),
			ntohs(pin.sin_port),
			g_connection_hanlde.socket_fd);
	
	XDEBUG_TRACE1_0("going to create a connection thread");

	CreateConnectionThread(&l_Pbag);
    } /* get the directory contents */
}

PRVFUNC void *HTTPServerThread(void *arg)

{
    XDEBUG_DEFINE_FUNC_INFO("HTTPServerThread");

    /* thread is blocked until Thread creation */
    MS_PORT_AcquireSemaphore(ServerThreadSem);
    MS_PORT_ReleaseSemaphore(ServerThreadSem);


    XDEBUG_TRACE1_2("HTTP Server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    XDEBUG_TRACE1_0("start listen to HTTP");
    HTTP_StartListen();
    XDEBUG_TRACE2_0("HTTP Server background thread exiting\n");
    return NULL;
}

PRVFUNC void CreateConnectionThread(HTTPSERVER_PBag_t * a_pPbag)
{
    XDEBUG_DEFINE_FUNC_INFO(" CreateConnectionThread");
    int i;
    pthread_t tid1;
    for(i=0; i<MAX_HTTP_CLIENTS; i++)
    {
	if (g_http_clients[i].socket_fd == -1)
	    break;
    }
    XERR_GO(i < MAX_HTTP_CLIENTS);

    g_http_clients[i].socket_fd = g_connection_hanlde.socket_fd;
    g_http_clients[i].pbag = *a_pPbag;

    XDEBUG_TRACE1_0("creating connection thread");
    /*This enables us to use more than one client. need to think how to formolize to use MS porting layer. */
    pthread_create(&tid1, NULL,ConnectionThread, &g_http_clients[i]);
    XDEBUG_TRACE1_0("connecton thread initiated");
XDEBUG_EXIT_POINT:
    if(i == MAX_HTTP_CLIENTS)
	close(g_connection_hanlde.socket_fd);
    return;
}

PRVFUNC void *ConnectionThread(void *p_arg)
{
    XDEBUG_DEFINE_FUNC_INFO("ConnectionThread");
    const int   net_buf_length  = 500; /* needed only for geting the first
					    request form the client and to return the http respons */
    char 	net_buf[500] ;
    int i, line_num, tempres, line_len;
    char* token;
    MS_STATUS ms_status = MS_STATUS_OK;
    HTTPSERVER_Connection_t *handle = (HTTPSERVER_Connection_t*)p_arg;

    XDEBUG_TRACE1_2("HTTP connection thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    for (i=0; i<MAX_HTTP_HEADERS_NUM; i++)
    {
	handle->http_request.http_header[i].header_name[0] = '\0';
	handle->http_request.http_header[i].header_val[0] = '\0';
    }
    handle->http_request.num_headers = 0;
 
    line_num = 0;

    while (server_is_running)
    {
	/* Read a line */
	for (i=0; i<net_buf_length-1; i++)
	{
	    do
	    {
		tempres = recv(handle->socket_fd, &net_buf[i], 1, 0);
	    } while (tempres == -1 && errno == EINTR);

	    if(tempres == -1)
	    {
		XDEBUG_TRACE1_0("FATAL ERROR recv returned -1");
		ms_status = MS_STATUS_NETWORK_ERROR;
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }

	    if (i>=1 && net_buf[i-1] == '\r' && net_buf[i] == '\n')
	    {
		net_buf[i+1] = '\0';
		break;
	    }
	}
	line_len = i;

	if (line_len == net_buf_length-1)
	{
	    MS_ASSERT_ZERO("ERROR line too long");
	    ms_status = MS_STATUS_NETWORK_ERROR;
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

	/* First line? make sure we have a GET */
	if (line_num == 0)
	{
	    /* Warning: strtok is not thread safe. But this is just a simulator. */
	    token = strtok(net_buf, " ");
	    if (!token || strcmp(token, "GET"))
	    {
		MS_ASSERT_ZERO("No GET in first line");
		ms_status = MS_STATUS_NETWORK_ERROR;
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }

	    /* Get URI */
	    token = strtok(NULL, " ");
	    strncpy(handle->http_request.uri, token, MAX_URI_LEN);
	    handle->http_request.uri[MAX_URI_LEN-1] = '\0';
	}
	else
	{
	    /* Other lines: we're done if line is blank */
	    if (line_len <= 1)
		break;

	    /* It's a header - let's parse it (skip if there are too many headers, though) */
	    if (handle->http_request.num_headers < MAX_HTTP_HEADERS_NUM)
	    {
		/* get name */
		token = strtok(net_buf, ":");
		strncpy(handle->http_request.http_header[handle->http_request.num_headers].header_name, token, MAX_HEADER_NAME_LEN);
		handle->http_request.http_header[handle->http_request.num_headers].header_name[MAX_HEADER_NAME_LEN-1] = '\0';
		/* get value */
		token = strtok(NULL, "\r");
		/* There should be a space after the colon, skip it */
		if (token[0] == ' ')
		    token++;
		strncpy(handle->http_request.http_header[handle->http_request.num_headers].header_val, token, MAX_HEADER_VAL_LEN);
		handle->http_request.http_header[handle->http_request.num_headers].header_val[MAX_HEADER_VAL_LEN-1] = '\0';

		handle->http_request.num_headers++;
	    }
	}
	line_num++;
    }

    XDEBUG_TRACE1_2("GET request, socket %d URI %s",
	    sd_current,
	    handle->http_request.uri);
    for (i=0; i<handle->http_request.num_headers; i++)
    {
	XDEBUG_TRACE1_3("Header %d: [%s] = [%s]", i,
			handle->http_request.http_header[i].header_name,
			handle->http_request.http_header[i].header_val);
    }

    XDEBUG_TRACE2_1("HTTP Server receiver thread calling user callback %x", handle->pbag.m_uri_cb);
 
    
    handle->cb_status = HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED; 
   
    /* OFR_DBG */
    handle->pbag.m_uri_cb(handle, HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED, NULL);

    XDEBUG_TRACE1_0("HTTP Server receiver thread done");
     
XDEBUG_EXIT_POINT:
     if (ms_status != MS_STATUS_OK)
     {
	 close(handle->socket_fd);
	 handle->socket_fd = -1;
     }
     return NULL;
}

/*@tbd, use global connection_t override socket within the structure */
SYSTEM_STATUS HTTPSERVER_API_Get_Socket(HTTPSERVER_API_Connection_t conn,
                                        int * socketfd)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_GetSocket");

    HTTPSERVER_Connection_t * conn_handle = (HTTPSERVER_Connection_t *)conn;

    XDEBUG_WARN1_1("getting the socket fd (%d) from the HTTP server simulator", conn_handle->socket_fd);
    
    *socketfd = conn_handle->socket_fd;

    return  HTTPSERVER_API_STATUS_OK;
}


SYSTEM_STATUS HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_Connection_t conn,
                                            char * header_name,
                                            char ** header_value,
                                            size_t * header_value_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_GetHeaderValue");
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t * conn_handle = (HTTPSERVER_Connection_t *)conn;

    if(0 >= s_httpserver_init_counter)
    {
        XDEBUG_ASSERT_ZERO(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((NULL == header_name) ||
            (NULL == header_value) ||
            (NULL == header_value_len))
    {
        XDEBUG_ASSERT_ZERO(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
	int i;
	for (i=0; i<conn_handle->http_request.num_headers; i++)
	{
	    if (!strcmp(conn_handle->http_request.http_header[i].header_name, header_name))
	    {
		*header_value = conn_handle->http_request.http_header[i].header_val;
		*header_value_len = strlen(*header_value);
		XDEBUG_TRACE1_2("found header %s with value %s",header_name , *header_value); 
		break; 
	    }
	}
	if( i == conn_handle->http_request.num_headers)
	{
	    return HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
	}
    }
    
    return ret_status;
}


SYSTEM_STATUS HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_Close_Socket");
    HTTPSERVER_Connection_t * conn_handle = (HTTPSERVER_Connection_t *)conn;
    XDEBUG_WARN1_1("getting the socket fd (%d) from the HTTP server connection", conn_handle->socket_fd);
    close (conn_handle->socket_fd); 
    return HTTPSERVER_API_STATUS_OK;
}

char set_uri[MAX_URI_LEN] = "http://10.100.8.233:4730/trans/PVR:1:iPADuser.ts";
SYSTEM_STATUS HTTPSERVER_API_GetUri(HTTPSERVER_API_Connection_t conn,
                                    char * uri, size_t * uri_len)
{
	if(uri == NULL){
	*uri_len = strlen(set_uri) + 1;
	}
	else{
	strcpy(uri,set_uri);
	*uri_len = strlen(set_uri)+ 1;
	}
	return HTTPSERVER_API_STATUS_OK;
}


/* char *my_uri = "/erez.fs"; */
/* OFR_DBG */
/*char *my_uri = "/users/okohalsk/erez.fs";*/

SYSTEM_STATUS HTTPSERVER_API_GetPath(HTTPSERVER_API_Connection_t conn,
                      char ** path,
                      size_t * path_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_GetPath");
    HTTPSERVER_Connection_t * conn_handle = (HTTPSERVER_Connection_t *)conn;
    /* OFR_DBG */
    char *l_RequestedFile;
    
    l_RequestedFile = strstr(conn_handle->http_request.uri,"streams");
    l_RequestedFile += strlen("streams");
    *path = l_RequestedFile;
    *path_len = strlen(l_RequestedFile);
    
   
    /* *path = my_uri;
    *path_len = strlen(my_uri); */
    return HTTPSERVER_API_STATUS_OK;
}

SYSTEM_STATUS HTTPSERVER_API_GetMethod(HTTPSERVER_API_Connection_t conn,
				     char * method,
				     size_t method_len)
{
    char l_Method[10] = "GET";
    uint32_t l_MethodLen = strlen(l_Method);

    if (method_len < ( l_MethodLen + 1) )
    {
	return HTTPSERVER_API_STATUS_FAILURE;
    }
    strncpy(method,l_Method, l_MethodLen);
    method[l_MethodLen] = '\0';
    return HTTPSERVER_API_STATUS_OK;
}


SYSTEM_STATUS HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_Connection_t conn,
                            char * dst_ipaddr,
                            size_t dst_ipaddr_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_GetDestIpAddr");
    HTTPSERVER_Connection_t * conn_handle = (HTTPSERVER_Connection_t *)conn;
    /* OFR_DBG */
    int i_ind;
    char *l_ClientIp;
    int l_ClientIpLen = 0;
    for (i_ind=0; i_ind<conn_handle->http_request.num_headers; i_ind++)
    {
        if (!strcmp(conn_handle->http_request.http_header[i_ind].header_name, "clientIp"))
        {
            l_ClientIp = conn_handle->http_request.http_header[i_ind].header_val;
            l_ClientIpLen = strlen(l_ClientIp);
            strncpy(dst_ipaddr, l_ClientIp, l_ClientIpLen);
            dst_ipaddr[l_ClientIpLen] = '\0';
            XDEBUG_TRACE1_2("HTTPSERVER_API_GetDestIpAddr conn: %x ip: %s", conn, dst_ipaddr); 
            break; 
        }
    }
    if( i_ind == conn_handle->http_request.num_headers)
    {
        strcpy(dst_ipaddr, "10.45.5.132"); 
    }

    /* strcpy(dst_ipaddr, "192.168.1.1"); */
    
    return HTTPSERVER_API_STATUS_OK;
}


struct{
    HTTPSERVER_Connection_t * conn;
    uint8_t * body;
    size_t body_len;
    uint32_t http_status;
}send_body_params;
pthread_t send_body_thread;

void * send_body_thread_func(void *args)
{
    XDEBUG_DEFINE_FUNC_INFO("send_body_thread_func");
    char respons_line[64];
    char *status_line_tail;
    uint8_t * body = send_body_params.body;
    size_t body_len = send_body_params.body_len;
    uint32_t http_status = send_body_params.http_status;
    HTTPSERVER_Connection_t * conn = send_body_params.conn;
    

    sprintf(respons_line, "HTTP/1.1 %d", http_status);



    /*switch on the msb of the status string (i.e. 2xx)*/
    switch (respons_line[9])
    {   
        case '2':
            if (respons_line[10] == '0')
            {
                switch(respons_line[11])
                {
                    case '0':
                        status_line_tail = "OK";
                        break;
                    case '6':
                        status_line_tail = "PARTIAL CONTENT";
                        break;
                    default:
                        status_line_tail = "";
                        break;
               }
            }
            else
            {
                status_line_tail = "";
            }
            break;
        case '3':
            status_line_tail = "";
            break;
        case '4':
            if (respons_line[10] == '0')
            {
                switch(respons_line[11])
                {
                    case '4':
                        status_line_tail = "NOT FOUND";
                        break;
                    default:
                        status_line_tail = "";
                        break;
                }
            }
            else
            {
                status_line_tail = "";
            }
            break;
        case '5':
            if (respons_line[10] == '0' && respons_line[11] == '0')
            {
                status_line_tail = "Internal Server Error";
            }
            else
            {
                status_line_tail = "";
            }
            break;
        default:
            status_line_tail = "";
            break;
    }
    sprintf(respons_line+12, " %s\r\n", status_line_tail);
    XDEBUG_TRACE1_1("respons_line=%s", respons_line);

    send(conn->socket_fd, respons_line, (int)strlen(respons_line), 0 );
    if (body_len != 0)
        send(conn->socket_fd, body, body_len, 0 );
        
    g_parameter_bag.param_bag.m_uri_cb(&g_connection_hanlde, HTTPSERVER_API_CB_STATUS_RESPONSE_SENT, NULL);
    XDEBUG_TRACE1_0("Done");
    return NULL;
}

SYSTEM_STATUS HTTPSERVER_API_SendBody(
    HTTPSERVER_API_Connection_t conn,
    uint8_t * body,
    size_t body_len,
    uint32_t http_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HTTPSERVER_API_SendBody");

    send_body_params.body = body;
    send_body_params.body_len =  body_len;
    send_body_params.http_status = http_status;
    send_body_params.conn = (HTTPSERVER_Connection_t *)conn;
    
    XDEBUG_TRACE1_2("conn=%p, &g_connection_hanlde=%p", conn, &g_connection_hanlde);

    pthread_create(&send_body_thread, NULL, send_body_thread_func, NULL);
    return HTTPSERVER_API_STATUS_OK;
}
