/*  ================================================================================================
    Copyright (c) 1995 - 2011 : NDS Limited

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be 
    used except in accordance with the terms of the license that you have entered into with NDS 
    Limited. Use of this material without an express license from NDS Limited shall be an 
    infringement of copyright and any other intellectual property rights that may be incorporated 
    with this material. This software is intended for internal use only and is supplied "AS-IS" with 
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              TEST CODE: HTTP porting layer implementation based on sockets
                                   Do not use for production code

    ============================================================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "type.h"
#include "port_socket.h"
#include "llt_http_connection.h"

/* Added so that drmtypes.h is not included */ 
#define STATUS_OK               0x00000000
#define STATUS_FAIL             0x00000001

//http headers
#define HTTP_HEADER_METHOD		"%s /%s %s\r\n" // <method> <target> <http version>
#define HTTP_HEADER_AGENT		"User-Agent: %s\r\n"
#define HTTP_HEADER_HOST		"Host: %s:%d\r\n"
#define HTTP_HEADER_HOST_PORT	"Host: %s:%d\r\n"
#define HTTP_HEADER_CONN_LENGTH	"Content-Length: %d\r\n"
#define HTTP_HEADER_CONNECTION	"Connection: Keep-Alive\r\n"
#define HTTP_HEADER_CACHE		"Cache-Control: no-cache\r\n"

#define HTTP_CONN_LENGTH_STR		"Content-Length: "
#define HTTP_CONN_LENGTH_SCAN_STR	"Content-Length: %d"
#define HTTP_STATUS_SCAN_STR		"HTTP/%*s %3d"

#define HTTP_MAX_HEADERS_SIZE		(2048 + (2 * MAX_PKI_CERTIFICATE_LENGTH))
#define HTTP_MAX_DATA_SIZE			524288	// 512KB
#define HTTP_MAX_REQUEST_SIZE		4096
#define HTTP_MAX_USERAGENT_LEN		256
#define HTTP_MAX_VERSION_LENGTH		11	// "HTTP/1.1"
#define HTTP_MAX_VERB_LENGTH		8	// max verb length ("OPTIONS")
#define HTTP_DATA_CHUNK				4096
//#define USERAGENT			"DRM"

#define INTERNET_FLAG_KEEP_CONNECTION	0x00400000
#define INTERNET_FLAG_NO_CACHE_WRITE	0x04000000
#define INTERNET_FLAG_NO_UI				0x00000200

#define CONNECTION_TIMEOUT              5000   /* 5 secs */
#define RECEIVE_TIMEOUT                 5000   /* 5 secs */

#ifndef NULL
#define NULL 0
#endif

XDEBUG_DEFINE_FILE(__FILE__, LLT);

typedef struct HTTP_REQUEST_DATA HTTP_REQUEST_DATA;
typedef struct HTTP_CONNECTION_DATA HTTP_CONNECTION_DATA;

struct HTTP_CONNECTION_DATA
{
	int					sock;
	char*				ip;
	unsigned short		port;
	unsigned char		target[HTTP_MAX_TARGET_LEN];
	unsigned char		agent[HTTP_MAX_USERAGENT_LEN];
	HTTP_REQUEST_DATA*			request_handle;
} ;

struct HTTP_REQUEST_DATA
{
	HTTP_CONNECTION_DATA*	connect;
	unsigned char			verb[HTTP_MAX_VERB_LENGTH];
	unsigned char			http_ver[HTTP_MAX_VERSION_LENGTH];
	unsigned char*			accept_types;
	unsigned long			flags;
	unsigned char*			headers;
	unsigned long			headers_size;
	unsigned char*			data;
	unsigned long			data_size;
	unsigned long			status;
};

/* needed for WIN socket init */
static SOCKET_DATA_T socket_data;
extern int http_send_completed;
int LLT_CreateTcpSocket(int *sock);
char *LLT_GetIp(char *host);
char *LLT_build_get_query(char *host, char *file);
void LLT_PrintResponse( HTTP_REQUEST_DATA* rd );
//int TranslateHttpError( int http_error );
int LLT_HttpBuildRequestHeaders(HTTP_REQUEST_DATA* request, unsigned char* target, unsigned char* p_header, unsigned long header_size, unsigned long data_size, unsigned char** o_request_headers, unsigned long* o_request_headers_size);
void LLT_HttpInitConnectionData(HTTP_CONNECTION_DATA* cdata);
void LLT_HttpCloseConnectionData(HTTP_CONNECTION_DATA* cdata);
void LLT_HttpInitRequestData(HTTP_REQUEST_DATA* rdata);
void LLT_HttpCloseRequestData(HTTP_REQUEST_DATA* rdata);
int LLT_HttpCloseRequest(HTTP_REQUEST_DATA* rdata);
int LLT_HttpGetResponse(HTTP_REQUEST_DATA* rdata);
int LLT_HttpGetResponseData(HTTP_CONNECTION_DATA* cdata, unsigned long data_size, unsigned char *data);
int LLT_HttpGetResponseDataSize(unsigned char* headers, unsigned long headers_size, unsigned long* content_length);
int LLT_HttpOpenRequest(char* request_type, char* version, char** accept_type, unsigned long flags, HTTP_CONNECTION_DATA* cdata);
int LLT_HttpClearRequest(HTTP_REQUEST_DATA* rdata);
char *LLT_strnstr(const char *str, const char *substr, size_t maxcount);

static int LLT_ConnectWithTimeout (int socket, const char *remote_ip_address, int port, unsigned long timeout_in_msecs);
static int LLT_ReceiveWithTimeout (int socket, const char *pattern, unsigned long timeout_in_msecs, char *data, int *data_len);
static int LLT_SetupAddressStruct(const char *ip_address, int port_num, struct sockaddr_in *p_address);
static int LLT_ConvertIpAddress(const char* ip_address, struct sockaddr_in *p_address);

/* ------------------------------------------------------------------------------------------------------------------ */
/* Added prototypes/definitions so that porting.h is not included */ 

#define NDS_OS_TICKS_PER_SECOND   100

static void *LLT_HTTP_OS_Malloc ( unsigned long size );
static void LLT_HTTP_OS_Free ( void *item );
static unsigned long LLT_HTTP_OS_Get_Time_In_Mseconds(void);

/* ------------------------------------------------------------------------------------------------------------------ */
/* Added prototypes/definitions so that httputils.h is not included */ 

enum
{
	HTTP_STATUS_SUCCESS = 0,
	HTTP_STATUS_FAILURE,
	HTTP_COMMUNICATION_ERROR,
	HTTP_SECURITY_ERROR,
	HTTP_SERVER_BUSY,
	HTTP_SERVER_FORBIDDEN,
	HTTP_INVALID_FUNCTION
};

enum {
	HTTP_INNER_STATUS_SUCCESS = 0,			    /* start from 100 to make sure there are no implicit casts of return types. 
													All statuses that count as success go here */
	HTTP_INNER_STATUS_INVALID_PARAMS,			/* all errors independent of actual http performance are invalid params, except missing user credentials.
													They are based on internal wrong usage, such as invalid handle */
	HTTP_INNER_STATUS_MISSING_USER_CRED,		/* This status indicates that we couldn't retrieve the user credentials. Returned currently only by SacPort_GetSac1Params
													in certain projects. This error is independent of actual http performance, it's internal */
	HTTP_INNER_STATUS_PROTOCOL_FAILED,			/* This error means the http couldn't perform the send request, or received nothing in return (no http code).
													For example if the connection cable is unplugged */
	HTTP_INNER_STATUS_SECURITY_ERROR,			/* 401 error, usually means the credentials are wrong */
	HTTP_INNER_STATUS_TARGET_NOT_FOUND,			/* 404 error, means the target url for the back server is wrong */
	HTTP_INNER_STATUS_SERVER_BUSY,				/* 503 from the SGW */
	HTTP_INNER_STATUS_INTERNAL_SERVER_ERROR,	/* 500 which is any unexpected error at the HE */
	HTTP_INNER_STATUS_GENERAL_ERROR				/* Any http return status that is an error an doesn't fit into another error category */
};

static int LLT_HTTP_TranslateHttpInnerStatus( unsigned long http_status );

ULONG OSTimeGet(void);
/* ------------------------------------------------------------------------------------------------------------------ */
/* Added prototypes/definitions so that projdefs.h is not included */ 

#define MAX_PKI_CERTIFICATE_LENGTH      1       // at least 1 bytes for array size

/* ------------------------------------------------------------------------------------------------------------------ */
/* Added prototypes/definitions so that drmtrace.h is not included */ 

#define DEBUG_PRINT(x) VARIADIC_DEBUG_PRINT x
#define VARIADIC_DEBUG_PRINT(level,...) printf (__VA_ARGS__)

/////////////////////////////////////////////////////////////////////////////
// HttpConnection API Functions
/////////////////////////////////////////////////////////////////////////////

int LLT_HttpInitialization(void)
{
	XDEBUG_DEFINE_FUNC(LLT_HttpInitialization);
	
	int socket_status;
	/* Init socket layer (needed in WIN) */
	socket_status = SOCK_PORT_Startup (socket_data);  /*lint !e96* windows is not MISRA compliant */
	if (socket_status != 0)
	{
		XDEBUG_ERROR_1(0u,"HttpInitialization: SOCK_PORT_Startup ERROR=%d", socket_status);
		return STATUS_FAIL;
	}
	return STATUS_OK;
}

int LLT_HttpShutdown(void)
{
	SOCK_PORT_Shutdown();
	return STATUS_OK;
}


int LLT_HttpOpenConnection( int connection_type, char* host_str, unsigned short port, unsigned char* target, unsigned long* connection_handle)
//int HttpOpenConnection( char *host_str, unsigned short port, char* target, unsigned long *connection_handle )
{
	XDEBUG_DEFINE_FUNC(LLT_HttpOpenConnection);
	
	HTTP_CONNECTION_DATA *cdata;
	int status;

	char connection_name[] = CONNECTION_NAME;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpOpenConnection");

	*connection_handle = 0;

	cdata = ( HTTP_CONNECTION_DATA * ) LLT_HTTP_OS_Malloc ( sizeof( HTTP_CONNECTION_DATA ) );
	if ( !cdata )
	{
		XDEBUG_ERROR_1(0u,"HttpOpenConnection: allocation (%d) failed", sizeof( HTTP_CONNECTION_DATA ));
		return ( 1 );
	}
	LLT_HttpInitConnectionData(cdata);

	memset(cdata->agent, 0, HTTP_MAX_USERAGENT_LEN);
	strncpy((char *)cdata->agent, connection_name, HTTP_MAX_USERAGENT_LEN - 1);

	if (LLT_CreateTcpSocket(&(cdata->sock)))
	{
		XDEBUG_ERROR_0(0u,"HttpOpenConnection: CreateTcpSocket failed" );
		LLT_HTTP_OS_Free(cdata);
		return 1;
	}

	cdata->ip = LLT_GetIp(host_str);
	if (cdata->ip == NULL)
	{
		XDEBUG_ERROR_0(0u,"HttpOpenConnection: GetIp failed");
		SOCK_PORT_Close (cdata->sock);
		LLT_HTTP_OS_Free (cdata);
		return 1;
	}
	cdata->port = port;

	XDEBUG_HIGH_REPORT_2(0u,"HttpOpenConnection: ip=%s:%d", cdata->ip, cdata->port);

	status = LLT_ConnectWithTimeout (cdata->sock, cdata->ip, cdata->port, CONNECTION_TIMEOUT);
	if (status != STATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"HttpOpenConnection: Could not connect. ip=%s", cdata->ip);
		LLT_HTTP_OS_Free (cdata->ip);
		SOCK_PORT_Close (cdata->sock);
		LLT_HTTP_OS_Free (cdata);
		return 1;
	}

	memset(cdata->target, 0, HTTP_MAX_TARGET_LEN);
	strncpy ((char *)cdata->target, (char *)target , HTTP_MAX_TARGET_LEN - 1);
	XDEBUG_HIGH_REPORT_2(0u,"<<< HttpOpenConnection sock<%d> ip<%s>", cdata->sock, cdata->ip );

	*connection_handle = ( unsigned long )cdata;

	return( 0 );
}

int LLT_HttpCloseConnection( unsigned long connection_handle )
{
	XDEBUG_DEFINE_FUNC(LLT_HttpCloseConnection);
	
	HTTP_CONNECTION_DATA *cdata;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpCloseConnection");

	cdata = ( HTTP_CONNECTION_DATA * ) connection_handle;

	if ( cdata == NULL )
	{
		return ( 1 );
	}

	LLT_HttpCloseConnectionData(cdata);

	//HTTP_OS_Free ( cdata );

	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpCloseConnection");
	return( 0 );
}


/*---------------------------------------------------
			HttpSendData

  Description   : send the given header/data and check if the return code
				  not above 400.
  Return type   : ( HINTERNET ) request if post succeed , otherwise return NULL
 ---------------------------------------------------*/
int LLT_HttpSendData(  unsigned long	connection_handle,
                   unsigned long	header_size,
                   unsigned char	*p_header,
                   unsigned long	data_size,
                   unsigned char	*p_data,
                   int            method_type)
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpSendData);
	
	int stat1 = HTTP_INNER_STATUS_SUCCESS;
	HTTP_CONNECTION_DATA *cdata;
	unsigned long sent;
	unsigned long bytes_to_send;
	char* AcceptType[2] = {"*/*", NULL};
	char method_str[10] ;
	char http_ver[] = HTTP_VER;

	HTTP_REQUEST_DATA* hrequest = NULL;
	unsigned long flags = 0;
	unsigned char* request_headers = NULL;
	unsigned long request_headers_size = 0;
	int res;
	unsigned char* buf;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpSendData");

	do 
	{
		if ( ( (HTTP_CONNECTION_DATA*) connection_handle ) == NULL )
		{
			stat1 = HTTP_INNER_STATUS_INVALID_PARAMS;
			break;
		}

		cdata = ( HTTP_CONNECTION_DATA * ) connection_handle;
		sprintf(method_str, "%s", (method_type == HTTP_METHOD_POST ? POST_TRANS : GET_TRANS));

		flags = INTERNET_FLAG_KEEP_CONNECTION | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_UI;
		hrequest = (HTTP_REQUEST_DATA*)LLT_HttpOpenRequest(method_str, http_ver, AcceptType, flags, cdata);
		if (hrequest == NULL)
		{
			XDEBUG_ERROR_0(0u,"HttpSendData: HttpOpenRequest failed");
			stat1 = HTTP_INNER_STATUS_GENERAL_ERROR;
			break;
		}

		if (p_data == NULL)
		{
			data_size = 0;
		}

		res = LLT_HttpBuildRequestHeaders(hrequest, cdata->target , p_header, header_size, data_size, &request_headers, &request_headers_size);
		if (res != 0)
		{
			XDEBUG_ERROR_0(0u,"HttpSendData: HttpBuildRequestHeaders failed");
			LLT_HttpCloseRequest(hrequest);
			stat1 = HTTP_INNER_STATUS_INVALID_PARAMS;
			break;
		}

		XDEBUG_HIGH_REPORT_1(0u,"HttpSendData: Query is:\n<<START>>\n%s<<END>>", request_headers);

		// put the headers and the optional data in one buffer
		if (0 < data_size)
		{
			XDEBUG_HIGH_REPORT_1(0u,"HttpSendData: Optional data_size=%d", data_size);
			buf = (unsigned char*)LLT_HTTP_OS_Malloc(request_headers_size + data_size);
			if (buf == NULL)
			{
				XDEBUG_ERROR_1(0u,"HttpSendData: allocation(%d) failed", request_headers_size + data_size);
				LLT_HTTP_OS_Free(request_headers);
				LLT_HttpCloseRequest(hrequest);
				stat1 = HTTP_INNER_STATUS_INVALID_PARAMS;
				break;
			}

			memcpy(buf, request_headers, request_headers_size);
			memcpy(buf+request_headers_size, p_data, data_size);
			LLT_HTTP_OS_Free(request_headers);
		}
		else
		{
			XDEBUG_HIGH_REPORT_0(0u,"HttpSendData: No optional data");
					//buf = request_headers;
			 //if (RECEIVE_VAR==1)	
			//		buf = p_header;
			 //else
				buf = request_headers;
			 
			 
		}

		// send request
		
		//bytes_to_send = request_headers_size + data_size;
		//if (RECEIVE_VAR==1)
		//bytes_to_send=header_size;
		//else {
		   bytes_to_send = request_headers_size + data_size;
		//}
		sent = 0;
               // printf("\ngidon sending message to hep   \n: %s \n",buf);
		while(sent < bytes_to_send)
		{ 
			res = send(cdata->sock, buf+sent, bytes_to_send-sent, 0);
			if(res == -1)
			{    
				XDEBUG_HIGH_REPORT_0(0u,"HttpSendData: Can't send request");
				stat1 = HTTP_INNER_STATUS_PROTOCOL_FAILED;
				break;
			}
			sent += res;
		}
		LLT_HTTP_OS_Free(buf);
		res = LLT_HttpGetResponse(hrequest);
		if (res != 0)
		{
			XDEBUG_ERROR_0(0u,"HttpSendData: HttpGetResponse failed");
			LLT_HttpClearRequest(hrequest);
			stat1 = HTTP_INNER_STATUS_PROTOCOL_FAILED;
			break;
		}
		XDEBUG_HIGH_REPORT_1(0u,"HttpSendData: header status = %d", hrequest->status);

		LLT_PrintResponse(hrequest);
        http_send_completed=1;
		stat1 = LLT_HTTP_TranslateHttpInnerStatus(hrequest->status);
		if ( stat1 != HTTP_INNER_STATUS_SUCCESS)
		{
			/* remove it to avoid double free, since it will call later by the caller of HttpSendData
			HttpCloseRequestData(hrequest);	 */
			break;
		}
	} while (0);	

	XDEBUG_HIGH_REPORT_1(0u,"<<< HttpSendData: response data size = %d", hrequest->data_size);

	cdata->request_handle = hrequest;
    
	return stat1;
}

/*---------------------------------------------------
			HttpRecvData

  Description   : Returns the read header/data
  Return type   : HTTP_STATUS_SUCCESS if succeed , otherwise return HTTP_STATUS_FAILURE
 ---------------------------------------------------*/
int LLT_HttpRecvData( unsigned long connection_handle,
                  unsigned long	*headers_size,
                  unsigned char	**headers,
                  unsigned long	*data_size,
                  unsigned char	**data )
{
	XDEBUG_DEFINE_FUNC(LLT_HttpRecvData);
	
	HTTP_CONNECTION_DATA *cdata;
	unsigned long loc_headers_size = 0;
	unsigned char* loc_headers = NULL;
	unsigned long loc_data_size = 0;
	unsigned char* loc_data = NULL;
	unsigned char HEADER_END[] = "\r\n";
	

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpRecvData");

	if ( !connection_handle )
	{
		XDEBUG_ERROR_0(0u,"HttpRecvData: connection_handle null pointer");
		return ( HTTP_STATUS_FAILURE );
	}

	cdata = ( HTTP_CONNECTION_DATA * ) connection_handle;
	if (!cdata->request_handle)
	{
		XDEBUG_ERROR_0(0u,"HttpRecvData: cdata->request_handle null pointer");
		return HTTP_STATUS_FAILURE;
	}

	if (headers_size == NULL || headers == NULL)
	{
		XDEBUG_ERROR_0(0u,"HttpRecvData: headers null pointers");
		return HTTP_STATUS_FAILURE;
	}
	
	/*loc_headers = (unsigned char*)LLT_HTTP_OS_Malloc(cdata->request_handle->headers_size);
	if ((loc_headers) == NULL)
	{
		XDEBUG_ERROR_1(0u,"HttpRecvData: allocation (%d) failed", cdata->request_handle->headers_size);
//		*headers_size = 0;
		//res = 1;
		return HTTP_STATUS_FAILURE;
	}
	else
	{
		unsigned char* p1 = cdata->request_handle->headers;
		unsigned char* p2;
		XDEBUG_HIGH_REPORT_0(0u,"HttpRecvData: going to copy the headers");
		loc_headers_size = 0;
		memset(loc_headers, 0, cdata->request_handle->headers_size);
		while ((p2 = ((unsigned char*)LLT_strnstr((char *)p1, (char *)HEADER_END, cdata->request_handle->headers_size - (p1 - cdata->request_handle->headers)))) != NULL && (p1 != p2))
		{
			memcpy((loc_headers) + loc_headers_size, p1, p2 - p1);
//			DEBUG_PRINT(( INFORMATION_LEVEL, "HttpRecvData: p2-p1=%d\n", p2-p1));
//			DEBUG_PRINT(( INFORMATION_LEVEL, "HttpRecvData: (*headers) + tmp_headers_size=<<%s>>\n", (*headers) + tmp_headers_size));
			loc_headers_size += p2 - p1;
			loc_headers_size += 1;
			p2 += 2;
			p1 = p2;			
		}
	}
	
// 	if (*data)
// 	{
// 		// why? was copied from morega
// 		HTTP_OS_Free (*data);
// 		*data = NULL;
// 	}

	if (data_size != NULL && data != NULL)
	{
		loc_data_size = cdata->request_handle->data_size;
		loc_data = NULL;

		XDEBUG_HIGH_REPORT_1(0u,"HttpRecvData: going to copy the data. loc_data_size=%d", loc_data_size);

		if (loc_data_size > 0)
		{
			loc_data = (unsigned char*) LLT_HTTP_OS_Malloc(loc_data_size);
			if (loc_data == NULL)
			{
				XDEBUG_HIGH_REPORT_1(0u,"HttpRecvData: allocation (%d) failed", loc_data_size);
				LLT_HTTP_OS_Free(loc_headers);
				return 1;
			}
			memcpy(loc_data, cdata->request_handle->data, loc_data_size);
		}
		*data =			loc_data;
		*data_size =	loc_data_size;
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"HttpRecvData: data null pointers");
	}

	*headers =		loc_headers;
	*headers_size =	loc_headers_size;
    */
	
	//XDEBUG_HIGH_REPORT_0(0u,"<<< HttpRecvData");
	
/*This part of the code will be called only when LLT wants to use the HttpRecvData data*/	
	
	if (data == NULL || data_size == NULL)
	{
		XDEBUG_ERROR_0(0u,"HttpRecvData: data/data size null pointers");
		return HTTP_STATUS_FAILURE;
	}
	
	 *headers = cdata->request_handle->headers;
	 *headers_size=cdata->request_handle->headers_size;
	 
	 *data =			cdata->request_handle->data;
	*data_size =	cdata->request_handle->data_size;
		
		// DEBUG_PRINT(( INFORMATION_LEVEL, "<<< HttpRecvData gidon \n"));
	// DEBUG_PRINT(( INFORMATION_LEVEL, " gidon header data %s\n",*headers));
	// DEBUG_PRINT(( INFORMATION_LEVEL, " gidon header size is %d\n",*headers_size));
	// DEBUG_PRINT(( INFORMATION_LEVEL, " gidon body data %s\n",*data));
	// DEBUG_PRINT(( INFORMATION_LEVEL, " gidon body data size %s\n",*data_size));
	
	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpRecvData");
		
	return HTTP_STATUS_SUCCESS;
}

/*---------------------------------------------------*/
/*			HttpCloseSendRequest					*/
/*---------------------------------------------------*/

int LLT_HttpCloseSendRequest( unsigned long connection_handle )
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpCloseSendRequest);
	
	HTTP_CONNECTION_DATA *cdata;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpCloseSendRequest");

	if ( !connection_handle )
	{
		return ( 1 );
	}

	cdata = ( HTTP_CONNECTION_DATA * ) connection_handle;

	LLT_HttpCloseRequestData(cdata->request_handle);
	cdata->request_handle = NULL;

	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpCloseSendRequest");

	return( 0 );
}

///////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////

int LLT_CreateTcpSocket(int *sock)
{
	XDEBUG_DEFINE_FUNC(LLT_CreateTcpSocket);
	
	if ((*sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0)
	{
		XDEBUG_ERROR_1(0u,"CreateTcpSocket: socket failed error=%d", *sock );
		return( 1 );
	}
	return 0;
}

char *LLT_GetIp(char *host)
{

	XDEBUG_DEFINE_FUNC(LLT_GetIp);
	
	struct hostent *hent;
	int iplen = 15; //XXX.XXX.XXX.XXX
	char *ip = (char *)LLT_HTTP_OS_Malloc(iplen + 1);
	if (ip == NULL)
	{
		return ip;
	}
	memset(ip, 0, iplen + 1);
	if ((hent = gethostbyname(host)) == NULL)
	{
		XDEBUG_ERROR_2(0u,"GetIp: gethostbyname failed host=%s, err=%d", host, SOCK_PORT_OBSOLETE_GET_ERROR );
		LLT_HTTP_OS_Free(ip);
		ip = NULL;
		return ip;
	}
#ifndef WINDOWS_SOCKETS
	if (inet_ntop(AF_INET, (void *)hent->h_addr_list[0], ip, iplen) == NULL)
	{
		XDEBUG_ERROR_2(0u,"GetIp: inet_ntop failed host=%s, ip=%s", host, ip );
		LLT_HTTP_OS_Free(ip);
		ip = NULL;
		return ip;
	}
#else
	strcpy (ip, host);   // Assuming "host" is IP string
#endif
	return ip;
}

int LLT_HttpOpenRequest(char* request_type, char* version, char** accept_type, unsigned long flags, HTTP_CONNECTION_DATA* cdata)
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpOpenRequest);
	
	HTTP_REQUEST_DATA* request;

	int accept_type_len;
	int i;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpOpenRequest");

	if (cdata == NULL)
	{
		return 0;
	}
	request = (HTTP_REQUEST_DATA*)LLT_HTTP_OS_Malloc(sizeof(HTTP_REQUEST_DATA));
	if (request == NULL)
	{
		return 0;
	}
	LLT_HttpInitRequestData(request);

	request->connect = cdata;
	request->flags = flags;
	memcpy(request->http_ver, version, HTTP_MAX_VERSION_LENGTH - 1);
	memcpy(request->verb, request_type, HTTP_MAX_VERB_LENGTH - 1);

	accept_type_len = 0;
	if (accept_type)
	{
		i = 0;
		while (accept_type[i])
		{
			accept_type_len += strlen(accept_type[i]) + 2; //"; "
			++i;
		}
		accept_type_len -= 2; // remove the last "; "
	}
//	DEBUG_PRINT(( INFORMATION_LEVEL, "HttpOpenRequest: accept_type_len=%d\n", accept_type_len));
	if (accept_type_len == 0)
	{
		request->accept_types = NULL;
		return (int)request;
	}

	request->accept_types = (unsigned char*)LLT_HTTP_OS_Malloc(accept_type_len + 1);
	if (request->accept_types == NULL)
	{
		LLT_HTTP_OS_Free(request);
		return 0;
	}
	memset(request->accept_types, 0, accept_type_len + 1);
	i = 0;
	while (accept_type[i])
	{
		sprintf((char *)request->accept_types, "%s%s", request->accept_types, accept_type[i]);
		++i;
		if (accept_type[i])
		{
			sprintf((char *)request->accept_types, "%s%s", request->accept_types, "; ");
		}
	}
	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpOpenRequest");

	return (int)request;
}

int LLT_HttpCloseRequest(HTTP_REQUEST_DATA* rdata)
{
	if (rdata == NULL)
	{
		return 0;
	}
	if (rdata->data)
	{
		LLT_HTTP_OS_Free(rdata->data);
	}
	if (rdata->headers)
	{
		LLT_HTTP_OS_Free(rdata->headers);
	}
	if (rdata->accept_types)
	{
		LLT_HTTP_OS_Free(rdata->accept_types);
	}
	LLT_HTTP_OS_Free(rdata);
	return 0;
}


int LLT_HttpBuildRequestHeaders(HTTP_REQUEST_DATA* request, unsigned char* target, unsigned char* p_header, unsigned long header_size, unsigned long data_size, unsigned char** o_request_headers, unsigned long* o_request_headers_size)
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpBuildRequestHeaders);
	
	char header_method[] = HTTP_HEADER_METHOD;
	char header_agent[] = HTTP_HEADER_AGENT;
	char header_host[] = HTTP_HEADER_HOST;//for using default port 80
	char header_host_port[] = HTTP_HEADER_HOST_PORT;
	char header_conn_length[] = HTTP_HEADER_CONN_LENGTH;
	char header_connection[] = HTTP_HEADER_CONNECTION;
	char header_cache[] = HTTP_HEADER_CACHE;
	unsigned char HEADER_END[] = "\r\n";

	unsigned char* request_headers = NULL;
	unsigned char* p_request_headers;
	unsigned long request_headers_size = 0;

#define MAX_LONG_STR_LENGTH	11
	unsigned char num_str[MAX_LONG_STR_LENGTH]; // max long length = 10

	request_headers = (unsigned char*)LLT_HTTP_OS_Malloc(HTTP_MAX_HEADERS_SIZE);
	if (request_headers == NULL)
	{
		XDEBUG_ERROR_1(0u,"HttpBuildRequestHeaders - request_headers allocation (%d) failed", HTTP_MAX_HEADERS_SIZE);
		return 1;
	}
	memset(request_headers, 0, HTTP_MAX_HEADERS_SIZE);
	p_request_headers = request_headers;

	// method header
	request_headers_size += strlen(header_method) - 6 + strlen((char *)request->verb) + strlen((char *)target) + strlen((char *)request->http_ver);
	if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
	{
		XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (1) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
		LLT_HTTP_OS_Free(request_headers);
		return 1;
	}
	sprintf((char *)p_request_headers, header_method, request->verb, target, request->http_ver);
	p_request_headers = request_headers + request_headers_size;

	// user's additional headers
	if (p_header != NULL)
	{
		unsigned char* p_header_tmp;
		unsigned long i;
		if (header_size == -1)
		{
			header_size = strlen((char *)p_header);
		}

		p_header_tmp = (unsigned char*)LLT_HTTP_OS_Malloc(header_size + 1);
		if (p_header_tmp == NULL)
		{
			XDEBUG_ERROR_1(0u,"HttpBuildRequestHeaders - p_header_tmp allocation (%d) failed", (header_size + 1));
			LLT_HTTP_OS_Free(request_headers);
			return 1;
		}
		memset(p_header_tmp, 0, header_size + 1);
		strncpy((char *)p_header_tmp, (char *)p_header, header_size);
		// the user's headers can be separated by "\r\n" or "\n" only
		// replace it with '\0' and use it as a null terminated strings
		for (i = 0; i < header_size; ++i)
		{
			if (p_header_tmp[i] == '\r' || p_header_tmp[i] == '\n')
			{
				p_header_tmp[i] = 0;
			}
		}
		for (i = 0; i < header_size; ++i)
		{
			if (p_header_tmp[i] == 0)
			{
				continue;
			}
			request_headers_size += strlen((char *)(p_header_tmp + i)) + strlen((char *)HEADER_END);
			if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
			{
				XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (2) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
				XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (2) - last header (size %d): %s", strlen((char *)(p_header_tmp + i)), (p_header_tmp + i));
				LLT_HTTP_OS_Free(request_headers);
				LLT_HTTP_OS_Free(p_header_tmp);
				return 1;
			}
			memcpy(p_request_headers, p_header_tmp + i, strlen((char *)(p_header_tmp + i)));
			memcpy(p_request_headers + strlen((char *)(p_header_tmp + i)), HEADER_END, strlen((char *)HEADER_END));
//			DEBUG_PRINT(( INFORMATION_LEVEL, "HttpBuildRequestHeaders: additional header: <<%s>>\n", p_request_headers));
			p_request_headers = request_headers + request_headers_size;
			i += strlen((char *)(p_header_tmp + i));
		}
		LLT_HTTP_OS_Free(p_header_tmp);
	}
	else	// (p_header == NULL)
	{
		XDEBUG_HIGH_REPORT_0(0u,"HttpBuildRequestHeaders: No additional headers");
	}

	// User-Agent header
	request_headers_size += strlen(header_agent) - 2 + strlen((char *)(request->connect->agent));
	if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
	{
		XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (3) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
		LLT_HTTP_OS_Free(request_headers);
		return 1;
	}
	sprintf((char *)p_request_headers, header_agent, request->connect->agent);
	p_request_headers = request_headers + request_headers_size;

	// HOST header
	memset(num_str, 0, MAX_LONG_STR_LENGTH);
	sprintf((char *)num_str, "%d", request->connect->port);

	if ( request->connect->port == 80 )
	{
		request_headers_size += strlen(header_host) - 4 + strlen(request->connect->ip) + strlen((char *)num_str);
		if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
		{
			XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (4) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
			LLT_HTTP_OS_Free(request_headers);
			return 1;
		}
		sprintf((char *)p_request_headers, header_host, request->connect->ip);   
	}
	else
	{
    	request_headers_size += strlen(header_host_port) - 4 + strlen(request->connect->ip) + strlen((char *)num_str);
    	if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
    	{
			XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (5) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
    		LLT_HTTP_OS_Free(request_headers);
    		return 1;
    	}
	    sprintf((char *)p_request_headers, header_host_port, request->connect->ip, request->connect->port);
	}
	p_request_headers = request_headers + request_headers_size;

	// Content-Length header
	memset(num_str, 0, MAX_LONG_STR_LENGTH);
	sprintf((char *)num_str, "%lu", data_size);
	request_headers_size += strlen(header_conn_length) - 2 + strlen((char *)num_str);
	if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
	{
		XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (6) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
		LLT_HTTP_OS_Free(request_headers);
		return 1;
	}
	sprintf((char *)p_request_headers, header_conn_length, data_size);
	p_request_headers = request_headers + request_headers_size;

	// Connection header
	if (request->flags & INTERNET_FLAG_KEEP_CONNECTION)
	{
		request_headers_size += strlen(header_connection);
		if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
		{
			XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (7) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
			LLT_HTTP_OS_Free(request_headers);
			return 1;
		}
		sprintf((char *)p_request_headers, header_connection);
		p_request_headers = request_headers + request_headers_size;
	}

	// Cache-Control header
	if (request->flags & INTERNET_FLAG_NO_CACHE_WRITE)
	{
		request_headers_size += strlen(header_cache);
		if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
		{
			XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (8) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
			LLT_HTTP_OS_Free(request_headers);
			return 1;
		}
		sprintf((char *)p_request_headers, header_cache);
		p_request_headers = request_headers + request_headers_size;
	}

	// the closing "\r\n"
	request_headers_size += strlen((char *)HEADER_END);
	if (request_headers_size >= HTTP_MAX_HEADERS_SIZE)
	{
		XDEBUG_ERROR_2(0u,"HttpBuildRequestHeaders (9) - request_headers_size is too long. required %d, actual %d", request_headers_size, HTTP_MAX_HEADERS_SIZE);
		LLT_HTTP_OS_Free(request_headers);
		return 1;
	}
	sprintf((char *)p_request_headers, (char *)HEADER_END);
	p_request_headers = request_headers + request_headers_size;

	*o_request_headers = request_headers;
	*o_request_headers_size = request_headers_size;

	return 0;
}


int LLT_HttpGetResponse(HTTP_REQUEST_DATA* rdata)
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpGetResponse);
	
	char headers_buf[HTTP_MAX_HEADERS_SIZE];
	char* p_buf;
	unsigned long headers_size;
	unsigned char* headers;
	unsigned long data_size;
	unsigned char* data;
	int res = 0;
	int stat1 = 0;
	const char HEADERS_END[] = "\r\n\r\n";
	char http_stat_scan_str[] = HTTP_STATUS_SCAN_STR;
	int bytes_read;
	int status;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpGetResponse");

	// get the headers
	memset(headers_buf, 0, HTTP_MAX_HEADERS_SIZE);

	bytes_read = (int) sizeof(headers_buf);
	status = LLT_ReceiveWithTimeout (rdata->connect->sock, HEADERS_END, RECEIVE_TIMEOUT, headers_buf, &bytes_read);
	if (status != STATUS_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponse: ERROR receiving header");
		return 1;
	}

	p_buf = LLT_strnstr(headers_buf, HEADERS_END, HTTP_MAX_HEADERS_SIZE);
	p_buf += strlen(HEADERS_END);
	headers_size = p_buf - headers_buf;

	if (7 <= headers_size)
	{
		XDEBUG_HIGH_REPORT_8(0u,"HttpGetResponse: bytes_read=%d, headers_size=%d (%c %c %c ... %c %c %c)", bytes_read, headers_size,
		              (headers_buf)[0],
		              (headers_buf)[1],
		              (headers_buf)[2],
		              (headers_buf)[(headers_size) - 7],
		              (headers_buf)[(headers_size) - 6],
		              (headers_buf)[(headers_size) - 5]);	// skip the "\r\n\r\n"
	}

	res = sscanf(headers_buf, http_stat_scan_str, &stat1);
	if (res < 1)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponse: Error parsing header");
		return 1;
	}

	headers = (unsigned char*)LLT_HTTP_OS_Malloc(headers_size);
	if (headers == NULL)
	{
		XDEBUG_ERROR_1(0u,"HttpGetResponse: allocation (%d) failed", headers_size);
		return 1;
	}
	memcpy(headers, headers_buf, headers_size);

	// get the data
	res = LLT_HttpGetResponseDataSize(headers, headers_size, &data_size);
	if (res)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponse: HttpGetResponseDataSize failed");
		LLT_HTTP_OS_Free(headers);
		return 1;
	}

	data = NULL;

	if (HTTP_MAX_DATA_SIZE < data_size)
	{
		XDEBUG_ERROR_2(0u,"HttpGetResponse: ERROR: HTTP_MAX_DATA_SIZE(%d) < data_size(%d)", HTTP_MAX_DATA_SIZE, data_size);
		return 1;
	}

	if (data_size != 0)
	{
		data = (unsigned char*)LLT_HTTP_OS_Malloc(data_size);
		if (data == NULL)
		{
			XDEBUG_ERROR_1(0u,"HttpGetResponse: allocation (%d) failed", data_size);
			LLT_HTTP_OS_Free(headers);
			return 1;
		}

		memcpy(data, p_buf, bytes_read - headers_size);
		if ((bytes_read - headers_size) < data_size)
		{
			res = LLT_HttpGetResponseData(rdata->connect, data_size - (bytes_read - headers_size), data + (bytes_read - headers_size));
			if (res)
			{
				XDEBUG_ERROR_0(0u,"HttpGetResponse: HttpGetResponseData failed");
				LLT_HTTP_OS_Free(headers);
				LLT_HTTP_OS_Free(data);
				return 1;
			}
		}
		else
		{
			XDEBUG_HIGH_REPORT_0(0u,"HttpGetResponse: all the data were read with the headers");
		}
	}

	rdata->headers = headers;
	rdata->headers_size = headers_size;
	rdata->data = data;
	rdata->data_size = data_size;
	rdata->status = stat1;

	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpGetResponse");
	return 0;
}

int LLT_HttpGetResponseDataSize(unsigned char* headers, unsigned long headers_size, unsigned long* content_length)
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpGetResponseDataSize);
	
	int res = 0;
	int len = 0;
	char* len_ptr;
	char len_str[] = HTTP_CONN_LENGTH_STR;
	char len_scan_str[] = HTTP_CONN_LENGTH_SCAN_STR;

	len_ptr = LLT_strnstr((char *)headers, len_str, headers_size);
	if (len_ptr == NULL)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponseDataSize: Can't find \"Content-Length\"");
		return 1;
	}
	res = sscanf(len_ptr, len_scan_str, &len);
	if (res < 1)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponseDataSize: Error parsing header");
		return 1;
	}
	XDEBUG_HIGH_REPORT_1(0u,"HttpGetResponseDataSize: data size=%d", len);

	*content_length = len;

	return 0;
}

/*
int HttpRecvDataSize( unsigned long connection_handle, unsigned long *data_size )
{
	HTTP_CONNECTION_DATA* cdata;
	cdata = ( HTTP_CONNECTION_DATA * ) connection_handle;

	if ( cdata == NULL )
	{
		return ( HTTP_STATUS_FAILURE );
	}

	if (data_size == NULL)
	{
		DEBUG_PRINT(( INFORMATION_LEVEL, "HttpRecvDataSize: data null pointers\n"));
		return HTTP_STATUS_FAILURE;
	}

	*data_size = cdata->request_handle->data_size;

	return HTTP_STATUS_SUCCESS;
}
*/


int LLT_HttpGetResponseData(HTTP_CONNECTION_DATA* cdata, unsigned long data_size, unsigned char *data)
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpGetResponseData);
	
	int status;
	int bytes_to_read;

	XDEBUG_HIGH_REPORT_0(0u,">>> HttpGetResponseData");

	if (cdata == NULL)
	{
		return 1;
	}

	if (data == NULL)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponseData: data null pointer");
		return 1;
	}

	bytes_to_read = (int) data_size;
	status = LLT_ReceiveWithTimeout (cdata->sock, NULL, RECEIVE_TIMEOUT, (char *)data, &bytes_to_read);
	if (status != STATUS_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpGetResponseData: ERROR receiving data");
		return 1;
	}

	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpGetResponseData");
	return 0;
}

/*---------------------------------------------------
			PrintResponse

  Description   : print all the headers
  Return type   : ( static void )
 ---------------------------------------------------*/
void LLT_PrintResponse( HTTP_REQUEST_DATA* rdata )
{
	
	XDEBUG_DEFINE_FUNC(LLT_PrintResponse);
	
	unsigned char* headers_buf;
	unsigned char* data_buf;
	XDEBUG_HIGH_REPORT_0(0u,">>> PrintResponse");
//	DEBUG_PRINT(( INFORMATION_LEVEL, ">>> PrintResponse: rdata=0x%x, rdata->headers=0x%x, rdata->headers_size=0x%x\n", rdata, rdata->headers, rdata->headers_size));
	if (rdata == NULL)
	{
		XDEBUG_ERROR_0(0u,"PrintResponse: null pointer");
		return;
	}
	headers_buf = (unsigned char*)LLT_HTTP_OS_Malloc(rdata->headers_size + 1);
	if (headers_buf == NULL)
	{
		XDEBUG_ERROR_1(0u,"PrintResponse: allocation(%d) failed", rdata->headers_size + 1);
		return;
	}
	
	memset(headers_buf, 0, rdata->headers_size + 1);
	memcpy(headers_buf, rdata->headers, rdata->headers_size);
	XDEBUG_HIGH_REPORT_1(0u,"Headers Size:%d", rdata->headers_size);
	XDEBUG_HIGH_REPORT_1(0u,"Headers:%s", headers_buf);
	LLT_HTTP_OS_Free(headers_buf);
	
	data_buf = (unsigned char*)LLT_HTTP_OS_Malloc(rdata->data_size + 1);
	if (data_buf == NULL)
	{
		XDEBUG_ERROR_1(0u,"PrintResponse: allocation(%d) failed", rdata->data_size + 1);
		return;
	}
	
	memset(data_buf, 0, rdata->data_size + 1);
	memcpy(data_buf, rdata->data, rdata->data_size);
	XDEBUG_HIGH_REPORT_1(0u,"Data Size:%d", rdata->data_size);
	XDEBUG_HIGH_REPORT_1(0u,"Data:%s", data_buf);
	print_String_To_Hex(rdata->data,rdata->data_size);
	
	LLT_HTTP_OS_Free(data_buf);
	
	XDEBUG_HIGH_REPORT_0(0u,"<<< PrintResponse");
}


void LLT_HttpInitConnectionData(HTTP_CONNECTION_DATA* cdata)
{
	if (cdata == NULL)
	{
		return;
	}
	cdata->sock = 0;
	cdata->ip = NULL;
	cdata->port = 0;
	cdata->request_handle = NULL;
}

void LLT_HttpCloseConnectionData(HTTP_CONNECTION_DATA* cdata)
{
	if (cdata == NULL)
	{
		return;
	}
// 	if (cdata->request_handle)
// 	{
// 		HTTP_OS_Free(cdata->request_handle);
// 	}
	if (cdata->ip)
	{
		LLT_HTTP_OS_Free (cdata->ip);
	}
	if (cdata->sock)
	{
		SOCK_PORT_Close(cdata->sock);
	}
	LLT_HTTP_OS_Free(cdata);
}

void LLT_HttpInitRequestData(HTTP_REQUEST_DATA* rdata)
{
	if (rdata == NULL)
	{
		return;
	}

	rdata->connect = NULL;
	memset(rdata->verb, 0, HTTP_MAX_VERB_LENGTH);
	memset(rdata->http_ver, 0, HTTP_MAX_VERSION_LENGTH);
	rdata->accept_types = NULL;
	rdata->flags = 0;
	rdata->headers = NULL;
	rdata->headers_size = 0;
	rdata->data = NULL;
	rdata->data_size = 0;
}

void LLT_HttpCloseRequestData(HTTP_REQUEST_DATA* rdata)
{
	if (rdata == NULL)
	{
		return;
	}

	if (rdata->data)
	{
		LLT_HTTP_OS_Free(rdata->data);
	}
	if (rdata->headers)
	{
		LLT_HTTP_OS_Free(rdata->headers);
	}
	if (rdata->accept_types)
	{
		LLT_HTTP_OS_Free(rdata->accept_types);
	}
	LLT_HTTP_OS_Free(rdata);
}

char *LLT_strnstr(const char *str, const char *substr, size_t maxcount)
{
	char *p;
	size_t plen;
	size_t len = strlen(substr);

	if (*substr == '\0')    /* everything matches empty string */
	{
		return (char*) str;
	}
	plen = maxcount;
	for (p = (char*) str; p != NULL; p = memchr(p + 1, *substr, plen - 1))
	{
		plen = maxcount - (p - str);

		if (plen < len)
		{
			return NULL;
		}

		if (strncmp(p, substr, len) == 0)
		{
			return (p);
		}
	}
	return NULL;
}

int LLT_HttpClearRequest( HTTP_REQUEST_DATA* rdata )
{
	
	XDEBUG_DEFINE_FUNC(LLT_HttpClearRequest);
	
	unsigned char data[HTTP_DATA_CHUNK];
	unsigned long data_size = HTTP_DATA_CHUNK;

	fd_set rfds;
	struct timeval tv;
	int retval;


	XDEBUG_HIGH_REPORT_0(0u,">>> HttpClearRequest");

	if (rdata == NULL)
	{
		XDEBUG_HIGH_REPORT_0(0u,"<<< HttpClearRequest (rdata == NULL)");
		return 0;
	}

	/* Watch stdin (fd 0) to see when it has input. */
	FD_ZERO(&rfds);
	FD_SET(rdata->connect->sock, &rfds);
	tv.tv_sec = 1;
	tv.tv_usec = 0;

	while (1)
	{

		retval = select(rdata->connect->sock+1, &rfds, NULL, NULL, &tv);
		/* Don't rely on the value of tv now! */

		if (0 < retval)
		{
			XDEBUG_HIGH_REPORT_0(0u,"HttpClearRequest: Data is available now");
			retval = recv(rdata->connect->sock, data, data_size, 0);
			if (retval <= 0)
			{
				XDEBUG_HIGH_REPORT_1(0u,"HttpClearRequest: Error receiving data, err=%d", errno);
				break;
			}
		}
		else
		{
			XDEBUG_HIGH_REPORT_1(0u,"HttpClearRequest: No data within %d seconds", tv.tv_sec);
			break;
		}
	}

	XDEBUG_HIGH_REPORT_0(0u,"<<< HttpClearRequest");

	return 0;
}

static int LLT_ConnectWithTimeout (int socket_fd, const char *remote_ip_address, int port, unsigned long timeout_in_msecs)
{

    XDEBUG_DEFINE_FUNC(LLT_ConnectWithTimeout);

	int status;
	int result;

	XDEBUG_HIGH_REPORT_1(0u,"ConnectWithTimeout ENTRY, socket=%d", socket_fd);

	status = STATUS_FAIL;
	do 
	{
		struct sockaddr_in remote_address;
		struct timeval tv;
		fd_set fdset;
		SOCK_PORT_SO_ERROR_TYPE so_error; 
		socklen_t len; 
		
		if (timeout_in_msecs == 0U)
		{
			XDEBUG_ERROR_0(0u,"ConnectWithTimeout ERROR - illegal timeout 0");
			break;
		}
		
		result = SOCK_PORT_SetNonblocking(socket_fd);
		if (result != 0)
		{
			XDEBUG_ERROR_3(0u,"ConnectWithTimeout ERROR - couldn't set socket=%d to nonblocking (err=%d - %s)", 
			                          socket_fd, SOCK_PORT_GET_ERROR, strerror(errno));
			break;
		}
		
		result = LLT_SetupAddressStruct(remote_ip_address, port, &remote_address);
		if (result != STATUS_OK)
		{
			XDEBUG_ERROR_0(0u,"ConnectWithTimeout ERROR -  couldn't set up address struct");
			break;
		}

		result = connect(socket_fd, (struct sockaddr *)&remote_address, sizeof remote_address);
		if (result == 0)
		{
			/* Expected flow in nonblocking that returned immediately with ok. */
			XDEBUG_HIGH_REPORT_1(0u,"ConnectWithTimeout - connect succeeded immediately, socket=%d", socket_fd);
			status = STATUS_OK;
			break;
		}
		if ((result == -1) && ((SOCK_PORT_GET_ERROR != SOCK_PORT_ERR_IN_PROGRESS) && 
			                   (SOCK_PORT_GET_ERROR != SOCK_PORT_ERR_WOULD_BLOCK)) )	/* connect in progress */
		{
			XDEBUG_ERROR_3(0u,"ConnectWithTimeout ERROR: unable to connect to server. (err=%d - %s) socket=%d", 
				                      SOCK_PORT_GET_ERROR, strerror(errno), socket_fd);
			break;
		}
		
		/* Assume result is -1 with either SOCK_PORT_ERR_IN_PROGRESS or SOCK_PORT_ERR_WOULD_BLOCK
		   This is the expected flow in nonblocking mode */ 
		XDEBUG_HIGH_REPORT_3(0u,"ConnectWithTimeout - connect in progress. socket=%d (err=%d - %s)", 
			                            socket_fd, SOCK_PORT_GET_ERROR, strerror(errno));

		/* Add the socket to the select fdset, so that we are notified when connect finished asynchronously.
		   Note the first select parameter is ignored in windows but must be the max file descriptor value
		   plus one in linux */
		FD_ZERO(&fdset);
		FD_SET(socket_fd, &fdset);
		tv.tv_sec = timeout_in_msecs / 1000;
		tv.tv_usec = (timeout_in_msecs % 1000) * 1000;
		result = select(socket_fd+1, NULL, &fdset, NULL, &tv);

		if (result == 0)
		{
			/* no event - just timeout - means that connect didn't finish in the expected time-frame */
			XDEBUG_ERROR_2(0u,"ConnectWithTimeout ERROR -  timeout %lu msecs, socket=%d", timeout_in_msecs, socket_fd);
			break;
		}
		if (result == -1)
		{
			XDEBUG_ERROR_3(0u,"ConnectWithTimeout ERROR: select failure (err=%d - %s) socket=%d.", 
				                      SOCK_PORT_GET_ERROR, strerror(errno), socket_fd);
			break;
		}

		// Assume result == 1, check for write error
		len = sizeof(so_error); 
		getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, (char *)&so_error, &len); 
		if (so_error != 0)
		{
			XDEBUG_ERROR_1(0u,"ConnectWithTimeout ERROR %lu - failed to connect", (unsigned long)so_error);
			break;
		}
						
		status = STATUS_OK;
		
	} while (0);

	if (status == STATUS_OK)	
	{
		result = SOCK_PORT_SetBlocking(socket_fd);
		if (result != 0)
		{
			XDEBUG_ERROR_2(0u,"ConnectWithTimeout ERROR - couldn't set socket %d to blocking (%s)", 
				         socket_fd, strerror(errno));
			status = STATUS_FAIL;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u,"ConnectWithTimeout EXIT, socket=%d, stat=%d", socket_fd, status);
	
	return status;
}

static int LLT_ReceiveWithTimeout (int socket_fd, const char *pattern, unsigned long timeout_in_msecs, char *data, int *data_len)
{
	
	XDEBUG_DEFINE_FUNC(LLT_ReceiveWithTimeout);
	
	struct timeval tv;
	fd_set fdset;
	int result;
	int status;
	size_t bytes_read;
	size_t bytes_to_read;
	unsigned long start_time_in_msecs;
	unsigned long end_time_in_msecs;
	unsigned long elapsed_time_in_msecs;
	unsigned long remaining_time_in_msecs;

	XDEBUG_HIGH_REPORT_1(0u,"ReceiveWithTimeout ENTRY, socket=%d", socket_fd);

	result = SOCK_PORT_SetNonblocking(socket_fd);
	if (result != 0)
	{
		XDEBUG_ERROR_3(0u,"ReceiveWithTimeout ERROR - couldn't set socket=%d to nonblocking (err=%d - %s)", 
			                      socket_fd, SOCK_PORT_GET_ERROR, strerror(errno));
		return STATUS_FAIL;
	}
	
	FD_ZERO(&fdset);
	FD_SET(socket_fd, &fdset);
	bytes_read = 0;
	bytes_to_read = (size_t)*data_len;
	elapsed_time_in_msecs = 0;
	remaining_time_in_msecs = timeout_in_msecs;
	status = STATUS_FAIL;

	do
	{
		/* Add the socket to the select fdset, so that we are notified when receive finished asynchronously.
		   Note the first select parameter is ignored in windows but must be the max file descriptor value
		   plus one in linux */
		start_time_in_msecs = LLT_HTTP_OS_Get_Time_In_Mseconds();
		tv.tv_sec = remaining_time_in_msecs / 1000;
		tv.tv_usec = (remaining_time_in_msecs % 1000) * 1000;
		result = select(socket_fd+1, &fdset, NULL, NULL, &tv);
		if (result == 0)
		{
			/* no event - just timeout - means that receive didn't finish in the expected time-frame */
			XDEBUG_ERROR_2(0u,"ReceiveWithTimeout ERROR -  select timeout %lu msecs, socket=%d", remaining_time_in_msecs, socket_fd);
			break;
		}
		if (result == -1)
		{
			XDEBUG_ERROR_3(0u,"ReceiveWithTimeout ERROR: select failure (err=%d - %s) socket=%d.", 
				                      SOCK_PORT_GET_ERROR, strerror(errno), socket_fd);
			break;
		}

		/* There is something to read, should not block */
		result = recv(socket_fd, data + bytes_read, bytes_to_read - bytes_read, 0);
		if (result == 0)
		{
			XDEBUG_ERROR_0(0u,"ReceiveWithTimeout ERROR: Remote peer was disconnected");
			break;
		}
		if (result == -1)
		{
			XDEBUG_ERROR_3(0u,"ReceiveWithTimeout ERROR: recv failure (err=%d - %s) socket=%d.", 
				                      SOCK_PORT_GET_ERROR, strerror(errno), socket_fd);
			break;
		}
		
		bytes_read += result;  /* result > 0 */
		if ((pattern == NULL) && (bytes_read >= bytes_to_read))
		{
			XDEBUG_HIGH_REPORT_1(0u,"ReceiveWithTimeout - received required data, socket=%d", socket_fd);
			status = STATUS_OK;
			break;
		}

		if ((pattern != NULL) && LLT_strnstr(data, pattern, bytes_read) != NULL)
		{
			XDEBUG_HIGH_REPORT_1(0u,"ReceiveWithTimeout - found required pattern, socket=%d", socket_fd);
			status = STATUS_OK;
			break;
		}
		
		/* Calculate elapsed time; check timeout and set timeout for next select */
		end_time_in_msecs = LLT_HTTP_OS_Get_Time_In_Mseconds();
		elapsed_time_in_msecs += (end_time_in_msecs - start_time_in_msecs);
		if (elapsed_time_in_msecs >= timeout_in_msecs)
		{
			XDEBUG_ERROR_2(0u,"ReceiveWithTimeout ERROR - timeout %lu msecs, socket=%d", elapsed_time_in_msecs, socket_fd);
			break;
		}
		remaining_time_in_msecs = timeout_in_msecs - elapsed_time_in_msecs;
		
	} while (1);

	if (status == STATUS_OK)	
	{
		*data_len = bytes_read;
		result = SOCK_PORT_SetBlocking(socket_fd);
		if (result != 0)
		{
			XDEBUG_ERROR_2(0u,"ReceiveWithTimeout ERROR - couldn't set socket %d to blocking (%s)", 
				                      socket_fd, strerror(errno));
			status = STATUS_FAIL;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u,"ReceiveWithTimeout EXIT, socket=%d, stat=%d", socket_fd, status);
	
	return status;
}

static int LLT_SetupAddressStruct(const char *ip_address, int port_num, struct sockaddr_in *p_address)
{
	
	XDEBUG_DEFINE_FUNC(LLT_SetupAddressStruct);
	
	memset(p_address, 0, sizeof(*p_address));
	p_address->sin_family = AF_INET;

	p_address->sin_port = htons(port_num);
	if (strlen(ip_address) == 0)
	{
		XDEBUG_ERROR_0(0u,"empty ip address");
		return STATUS_FAIL;
	}

	if (LLT_ConvertIpAddress(ip_address, p_address) == STATUS_FAIL)
	{
		return STATUS_FAIL;
	}

	XDEBUG_HIGH_REPORT_2(0u,"address was set up successfully (%s:%d)", ip_address, port_num);
	return STATUS_OK;
}

static int LLT_ConvertIpAddress(const char* ip_address, struct sockaddr_in *p_address)
{
	
	XDEBUG_DEFINE_FUNC(LLT_ConvertIpAddress);
	
	int res = 1;

	/* convert string to address struct */
#ifdef WINDOWS_SOCKETS
	/* TBD how to support V6 with windows XP? */
	p_address->sin_addr.s_addr = inet_addr(ip_address);
#else
	res = inet_pton(AF_INET, ip_address, &p_address->sin_addr);
#endif
	if (res < 0)
	{
		XDEBUG_ERROR_1(0u,"ConvertIpAddress invalid address family: %s", strerror(errno));
		return STATUS_FAIL;
	}
	else if (res == 0)
	{
		XDEBUG_ERROR_1(0u,"ConvertIpAddress address %s is not a valid address", ip_address);
		return STATUS_FAIL;
	}
	return STATUS_OK;
}

static void *LLT_HTTP_OS_Malloc ( unsigned long size )
{
	void *item = NULL;

	if (size == 0)
	{
		item = NULL;
	}
	else
	{
		item = malloc(size);
	}

	return item;
}

static void LLT_HTTP_OS_Free ( void *item )
{
	if (item != NULL)
	{
		free(item);
	}
}

static unsigned long LLT_HTTP_OS_Get_Time_In_Mseconds(void)
{
	return ((OSTimeGet() * 1000) / NDS_OS_TICKS_PER_SECOND);
}

/* translates the received http status to the http inner statuses in an easy castumizable fashion */
static int LLT_HTTP_TranslateHttpInnerStatus( unsigned long http_status ) 
{
	
	XDEBUG_DEFINE_FUNC(LLT_HTTP_TranslateHttpInnerStatus);
	
	int stat1 = HTTP_INNER_STATUS_PROTOCOL_FAILED;

	do 
	{
		/* The case for no error */
		if ( (http_status == 200) || ( (http_status >= 100) && (http_status <= 199) ) || ( (http_status >= 201) && (http_status <= 399) ) )
		{
			stat1 = HTTP_INNER_STATUS_SUCCESS;
			break;
		}

		/* the cases of errors */
		switch( http_status )
		{
		case 401:
			XDEBUG_ERROR_0(0u,"TranslateHttpError - http code 401 (unauthorized - security error)");
			stat1 = HTTP_INNER_STATUS_SECURITY_ERROR;
			break;
		case 404:
			XDEBUG_ERROR_0(0u,"TranslateHttpError - http code 404 (target not found)");
			stat1 = HTTP_INNER_STATUS_TARGET_NOT_FOUND;
			break;
		case 500:
			XDEBUG_ERROR_0(0u,"TranslateHttpError - http code 500 (internal server error)");
			stat1 = HTTP_INNER_STATUS_INTERNAL_SERVER_ERROR;
			break;
		case 503:
			XDEBUG_ERROR_0(0u,"TranslateHttpError - http code 503 (server busy)");
			stat1 = HTTP_INNER_STATUS_SERVER_BUSY;
			break;
		default:
			XDEBUG_ERROR_0(0u,"TranslateHttpError - general http error");
			stat1 = HTTP_INNER_STATUS_GENERAL_ERROR;
		}
	} while (0);

	return stat1;
}
void print_String_To_Hex(unsigned char * string ,unsigned long length)
{
   XDEBUG_DEFINE_FUNC(print_String_To_Hex);
   unsigned long i;
   char * hex_string=(char *)LLT_HTTP_OS_Malloc(length*2+1);
   if (hex_string==NULL)
   {
		XDEBUG_ERROR_0(0u,"Malloc failed print_String_To_Hex will exit now"); 
		return;

   }   
   memset(hex_string,0,length*2+1);
   
   for ( i=0;i<length;i++)
	{
		if (string[i]<16)
		sprintf(&hex_string[i*2],"0%X",string[i]);
		else
		sprintf(&hex_string[i*2],"%X",string[i]);
	}
   
   
   XDEBUG_HIGH_REPORT_1(0u,"Data in Hex: %s", hex_string);
   LLT_HTTP_OS_Free(hex_string);

} 
