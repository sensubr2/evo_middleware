
/* Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup flm_simulator flm_simulator
 * @{
 */
/**
 * 
 * @file   flm_simulator.c
 * @author Gal Moshitch
 * @date   Sun Aug  3 14:16:38 2008
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <assert.h>
#include "ms_types.h"
#include "pthread.h"
#include "ms_port.h"

/* project include files */						    
/* #include "ms_xdebug.h" */

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

#define PAGE "/"
#define PORT  80
#define RANGE_SUPPORTED
#define MAX_GET_RESPONSE_LINE_LENGTH 300
#define MAX_GET_RESPONSE_LENGTH 2048

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <unistd.h>
#include <netdb.h> /* for gethostbyname() */
#include <errno.h> /* for managing  erros in the HTTP get response receiving */
#include "x37_common.h" /* for XSTATUS IP stuff  */
#include "FLM.h"
#include "ms_xdebug.h"

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FLM_SIM_FILE_ID, "FLM_SIM");

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _FLM_SIM_READ_DATA_INFO
{
    char* 	p_data;
    FLM_size_t length;
}FLM_SIM_READ_DATA_INFO;

typedef enum _FLM_SIM_CONTROL_MESSAGE_TYPE
{
    FLM_SIM_CONTROL_MESSAGE_TYPE_INVALID,
    FLM_SIM_CONTROL_MESSAGE_TYPE_READ_DATA,
    FLM_SIM_CONTROL_MESSAGE_ABORT_READ,
    FLM_SIM_CONTROL_MESSAGE_TYPE_READ_HEADERS,
    FLM_SIM_CONTROL_MESSAGE_TYPE_CLOSE_SESSION,
    FLM_SIM_CONTROL_MESSAGE_TYPE_TERMINATE,
    FLM_SIM_CONTROL_MESSAGE_TYPE_LAST
}FLM_SIM_CONTROL_MESSAGE_TYPE;

typedef struct _FLM_SIM_CONTROL_MESSAGE
{
    FLM_SIM_CONTROL_MESSAGE_TYPE  	type;
    FLM_SIM_READ_DATA_INFO                	read_data_info;
}FLM_SIM_CONTROL_MESSAGE;

typedef struct _GET_RESPONSE
{
    char   response[MAX_GET_RESPONSE_LENGTH];
    int    actual_size;
}GET_RESPONSE;

typedef struct _FLM_DLNA_HEADER
{
    char header[200];
}FLM_DLNA_HEADER;
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* /\* XDEBUG file id - for filtering of debug output for this source file *\/ */
/* XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDI_SERVER_FILE_ID, "FLM_SIMULATOR"); */


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int      IsClientRegistered = 0;

static int 	FlmSimInitDone = 0;

static FLM_CallbackObject 	FlmObject;
/* the URL given in set opt */
static char               	URL[200];
/* the RANGE to read given in set opt */
static char               	RANGE[200];
/* the socket used for the ONLY flm session */
static int 			SOCK 		 = -1;
/* keep last html status in case user wants to get the extended error */
static int 			last_http_status = 0;
/* keep content_length between reads */
static unsigned int 		content_length 	 = 0xFFFFFFFF;

/* the response we get after the GET request */
static GET_RESPONSE 	GetResponse;


/* flm sim background thread handle */
static pthread_t 	ThreadHandle; 
/* file descriptors for sending messages to background thread*/
static int 		FlmSimPipeReadFd  = -1;
static int 		FlmSimPipeWriteFd = -1;

static XBOOL            ReadAborted = XFALSE;

/*globals that are needed for dlna headers   */
static int dlna_header_index = 0;
static FLM_DLNA_HEADER header_array[2];

/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/


PRVFUNC void CreatedFlmSimThread(void);

PRVFUNC void *FlmSimThread(void *arg);

FLM_STATUS HandleReadData(char 		*p_data,
			  FLM_size_t 	 length);

FLM_STATUS HandleReadHeaders(char 	*p_data,
			     FLM_size_t 	 length);

FLM_STATUS HandleAbort(void);

FLM_STATUS HandleCloseSession(void);

PRVFUNC void SendMsgToBgThread(_in_ FLM_SIM_CONTROL_MESSAGE  *p_msg);

PRVFUNC FLM_STATUS SendHTTPGetMessage(char *url,char *range);

PRVFUNC int ParseGetResponse(void);

PRVFUNC int ParseHttpHeader(int *p_status_code);

PRVFUNC int ReadDataFromSocket(char *buf, int size_of_buf);
 
PRVFUNC int CreateTcpSocket(void);
 
PRVFUNC void GetHostAndPageFromUrl(char *url, char *p_host, int size_of_host, char *p_page, int size_of_page);

PRVFUNC void BuildHttpGetQuery(char *host, char *page, char *range,char *query, int size_of_query);

#if 0
PRVFUNC void GetIP(char *host, char *ip, int size_of_ip);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

    
FLM_STATUS FLM_Run(int priority, unsigned long stackSize)
{
    return E_FLM_OK;
}
    
FLM_STATUS FLM_Init(void)
{    	

    XDEBUG_DEFINE_FUNC_INFO("FLM_Init");

    /* creating the pipr to be used by the background thread of the flm sim */
    MS_PORT_PipeCreate(&FlmSimPipeReadFd, &FlmSimPipeWriteFd);
    
    XDEBUG_TRACE1_2("pipe was created FlmSimPipeReadFd=%d, FlmSimPipeWriteFd=%d", FlmSimPipeReadFd, FlmSimPipeWriteFd);

    CreatedFlmSimThread();

    /* printf("FLM_SIM: FLM_Init\n"); */
    memset(&FlmObject, 0, sizeof(FlmObject));
    
    IsClientRegistered = 0;
    
    memset(URL, 0, sizeof(URL));
    memset(RANGE,0,sizeof(RANGE));

    /* start with max content_length */
    content_length = 0xFFFFFFFF;
    /* zerowing the Get Response size */
    GetResponse.actual_size = 0;

    FlmSimInitDone = 1;
    memset(header_array,0,sizeof(header_array));
    return E_FLM_OK;    
}
    
PRVFUNC void CreatedFlmSimThread()
{
    XDEBUG_DEFINE_FUNC_INFO("CreatedFlmSimThread");    

    pthread_attr_t pthread_attributes;
    int use_attr = 0;
    struct sched_param  param;    
    
    if (pthread_attr_init(&pthread_attributes) != 0)
    {
	XDEBUG_TRACE1_0("FLM_SIM: failed to init thread attr!");
    } 
    else if (pthread_attr_setschedpolicy(&pthread_attributes, SCHED_RR) != 0)
    {
	XDEBUG_TRACE1_0("failed to set thread real time policy!");
    } 
    else 
    {	
	param.sched_priority = sched_get_priority_max(SCHED_RR) - 3;
	XDEBUG_TRACE1_1("FLM_SIM thread pririty is %d", param.sched_priority);
	if (pthread_attr_setschedparam(&pthread_attributes, &param) != 0)
	{
	    XDEBUG_TRACE1_0("FLM_SIM: failed to set thread priority highest!!");
	}   
	else
	{
	    use_attr = 1;
	}
    }
    
    if (use_attr)
    {
	XDEBUG_TRACE1_0("FLM_SIM: create thread with high RT priority");
	pthread_create(&ThreadHandle, &pthread_attributes, FlmSimThread, (void*)&FlmObject);
    }
    else
    {
	XDEBUG_TRACE1_0("FLM_SIM: create thread NO ATTR");
	pthread_create(&ThreadHandle, 0, FlmSimThread, (void*)&FlmObject);
    }
}

FLM_STATUS FLM_Shutdown(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FLM_Shutdown");    
    
    void* result = 0;
    XDEBUG_TRACE1_0("in");

    (void)pthread_join(ThreadHandle, &result);
    
    return E_FLM_OK;    
}
    
FLM_STATUS FLM_Open(FLM_CallbackObject* cb)
{
    XDEBUG_DEFINE_FUNC_INFO("FLM_Open");    
    XDEBUG_TRACE1_0("in");    

    if (IsClientRegistered == 1)
    {
	return E_FLM_ERROR;
    }
    
    /* if flm sim wasn't initilized yet, let init it */
    if(FlmSimInitDone == 0)
    {
	FLM_Init();
    }

    cb->handle = 1;
    FlmObject = *cb;
    FlmObject.handle = 1;    
    IsClientRegistered = 1;
    memset(URL, 0, sizeof(URL));
    /* start with default range = all file */
    strcpy(RANGE, "0-");

    FlmObject.vft.nfyOpen(&FlmObject, E_FLM_OK);
    return E_FLM_OK;
}
    
FLM_STATUS FLM_Close(FLM_Handle handle)
{
    XDEBUG_DEFINE_FUNC_INFO("FLM_Close");    
    XDEBUG_TRACE1_0("in");
    
    FLM_STATUS flm_status = E_FLM_OK;
    FLM_SIM_CONTROL_MESSAGE  msg;
    
    msg.type = FLM_SIM_CONTROL_MESSAGE_TYPE_CLOSE_SESSION;

    SendMsgToBgThread(&msg);
    
    return flm_status;
}
    
FLM_STATUS FLM_SetOpt(FLM_Handle handle, FLM_OPTION_VALUE_LIST* optList)
{
    XDEBUG_DEFINE_FUNC_INFO("FLM_SetOpt");    

    int i;

    XDEBUG_TRACE1_0("in");

    for (i=0 ; i<optList->count ; ++i)
    {
	switch (optList->optValues[i].opt)
	{
	    case E_FLM_OPT_URL:
		strcpy(URL, optList->optValues[i].value);
		break;
	    case E_FLM_OPT_RANGE:
		strcpy(RANGE,optList->optValues[i].value);
		break;
	    case E_FLM_OPT_ADDLN_HTTP_HDR:
		MS_ASSERT(dlna_header_index < 2);
		strcpy(header_array[dlna_header_index].header,optList->optValues[i].value);
		dlna_header_index++;
		break;
	    default:
		break;
	}
    }
    FlmObject.vft.nfySetOpt(&FlmObject, E_FLM_OK);
    return E_FLM_OK;
}
    
FLM_STATUS FLM_GetInfo(FLM_Handle handle, FLM_INFO_VALUE_LIST* p_infoList)
{

    XDEBUG_DEFINE_FUNC_INFO("FLM_GetInfo");        
    int i;
    XDEBUG_TRACE1_0("in");
    
    for(i=0;i<p_infoList->count;i++)
    {
	switch(p_infoList[i].infoValues->info)
	{
	    case E_FLM_INFO_RESPONSE_CODE:
		break;
	    case E_FLM_INFO_FILETIME:
		break;
	    case E_FLM_INFO_TOTAL_TIME:
		break;
	    case E_FLM_INFO_SIZE_UPLOAD:
		break;
	    case E_FLM_INFO_SIZE_DOWNLOAD:
		break;
	    case E_FLM_INFO_HEADER_SIZE:
		break;
	    case E_FLM_INFO_REQUEST_SIZE:
		break;
	    case E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD:
		*(unsigned long*)p_infoList[i].infoValues->value = content_length;
		break;
	    case E_FLM_INFO_CONTENT_LENGTH_UPLOAD:
		break;
	    case E_FLM_INFO_CONTENT_TYPE:
		break;
	    case E_FLM_INFO_REDIRECTED_URL:
		break;

	    case E_FLM_INFO_UNDEF:
	    case E_FLM_INFO_LAST:
		/* printf("error calld FLM_info with wrong enum"); */
		break;		
	}		
    }
    FlmObject.vft.nfyGetInfo(&FlmObject, E_FLM_OK);
    return E_FLM_OK;
}

/*===========================================================================*/        
FLM_STATUS FLM_ReadData(FLM_Handle handle, char* p_buf, FLM_size_t length)
{
    FLM_STATUS flm_status = E_FLM_OK;
    FLM_SIM_CONTROL_MESSAGE  msg;
    
    msg.type = FLM_SIM_CONTROL_MESSAGE_TYPE_READ_DATA;
    msg.read_data_info.p_data = p_buf;
    msg.read_data_info.length = length;

    SendMsgToBgThread(&msg);
    
    return flm_status;
}

/*===========================================================================*/        
FLM_STATUS FLM_Abort(FLM_Handle handle)
{  
    /*
      hmaron: the previous implementation sent a msg to the flm sim thread. this is wrong since this 
      msg will be processed only after the current request will finish - so there will be no cancelation 
      current request.
      instead, it is better to change the ReadAborted flag from the callers context.
      @note in this new implementation we can still have race condition problems [if we change the flag after the read was finished ]
  */
    ReadAborted = XTRUE;
    
    return E_FLM_OK;
}

/*===========================================================================*/        
FLM_STATUS FLM_ReadHeader(FLM_Handle handle, char* p_buf, FLM_size_t length)
{
    FLM_STATUS flm_status = E_FLM_OK;
    FLM_SIM_CONTROL_MESSAGE  msg;
    
    msg.type = FLM_SIM_CONTROL_MESSAGE_TYPE_READ_HEADERS;
    msg.read_data_info.p_data = p_buf;
    msg.read_data_info.length = length;
    
    SendMsgToBgThread(&msg);
    
    return flm_status;    
}

/*===========================================================================*/    
FLM_STATUS FLM_WriteData(FLM_Handle handle, char* buf, FLM_size_t length)
{
    return E_FLM_ERROR;
}

/*===========================================================================*/    
FLM_STATUS FLM_WriteHeader(FLM_Handle handle, char* buf, FLM_size_t length)
{
    return E_FLM_ERROR;
}

/*===========================================================================*/
FLM_STATUS FLM_GetExtendedErrorCode(FLM_Handle handle, XSTATUS *extended_err)
{
    XDEBUG_DEFINE_FUNC_INFO("FLM_GetExtendedErrorCode"); 
   
    FLM_STATUS flm_status = E_FLM_OK;
/*     printf("FLM_SIM: FLM_GetExtendedErrorCode "); */
    switch (last_http_status)
    {
	case 0:
/* 	    printf("FLM_SIM: ERROR no http header status available\n"); */
	    flm_status =  E_FLM_ERROR;
	    break;
	    
	case 410:
/* 	    printf("FLM_SIM: Http gone\n"); */
	    *extended_err = XSTATUS_IP_ERR_CONTENT_GONE;
	    break;

	case 404:
	    XDEBUG_TRACE1_0("Http 404 status (object not found)");
	    *extended_err = XSTATUS_IP_ERR_CONTENT_NOT_FOUND;
	    break;

	case 403:
/* 	    printf("FLM_SIM: Http Forbidden\n"); */
	    *extended_err = XSTATUS_IP_ERR_ACCESS_FORBIDDEN;
	    break;
	    
	default:
/* 	    printf("FLM_SIM: Http other error, clasify it as internal....\n"); */
	    *extended_err = XSTATUS_IP_ERR_INTERNAL;
	    break;
    }
    return flm_status;
}    

/*===========================================================================*/
PRVFUNC void SendMsgToBgThread(_in_ FLM_SIM_CONTROL_MESSAGE  *p_msg)
{
    
    MS_PORT_PipeWrite(FlmSimPipeWriteFd,
		      (char *)p_msg,
		      sizeof(FLM_SIM_CONTROL_MESSAGE));
    
    return;
}

/*===========================================================================*/
PRVFUNC void *FlmSimThread(void *arg)
/*!<
  \Description: Threads used for to perform the network actions
  \Parameters:
  \- arg  : Not used
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FlmSimThread");
 
    XBOOL       		is_running 	      = XTRUE;
    FLM_SIM_CONTROL_MESSAGE     msg;
                
    while (is_running)
    {			
	MS_PORT_PipeRead(FlmSimPipeReadFd, &msg, sizeof(msg));										    
        switch (msg.type)
        {	    
	    case FLM_SIM_CONTROL_MESSAGE_TYPE_READ_DATA:		

		HandleReadData(msg.read_data_info.p_data,
			       msg.read_data_info.length);
		break;
	    case FLM_SIM_CONTROL_MESSAGE_ABORT_READ:
		HandleAbort();
		break;
	    case FLM_SIM_CONTROL_MESSAGE_TYPE_READ_HEADERS:
		HandleReadHeaders(msg.read_data_info.p_data,
				  msg.read_data_info.length);
		break;
	    case FLM_SIM_CONTROL_MESSAGE_TYPE_CLOSE_SESSION:
		HandleCloseSession();
		break;
	    case FLM_SIM_CONTROL_MESSAGE_TYPE_TERMINATE:
		is_running = XFALSE;
		MS_PORT_PipeClose(FlmSimPipeReadFd);
		FlmSimPipeReadFd = -1;
				
		MS_PORT_PipeClose(FlmSimPipeWriteFd);
		FlmSimPipeWriteFd = -1;
		
		break;		
	    case FLM_SIM_CONTROL_MESSAGE_TYPE_INVALID:
	    case FLM_SIM_CONTROL_MESSAGE_TYPE_LAST:
		XDEBUG_TRACE1_0("ERROR invalid msg sent to background thread");
		break;
	}
    }

    return NULL;
}

/*===========================================================================*/
FLM_STATUS  HandleReadData(char 	 *p_data,
			   FLM_size_t 	 length)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadData");    

    int bytes_read = 0;
    int range_start_offset;
    int range_end_offset;
    int num_offsets;  
    FLM_STATUS status = E_FLM_OK;
    
    XDEBUG_TRACE1_2("FLM_SIM: HandleReadData, p_data=%p, length %lu", p_data, length);
    
    /* if this the first read, so we ahve to create the socket, send the Http Get request and parse the response */
    if (SOCK == -1)
    {
	XDEBUG_TRACE2_0("creating socket");
	SOCK = CreateTcpSocket();
	if (SOCK == -1)
	{
	    XDEBUG_ERR1_0("failed to create socket");
	    return E_FLM_ERROR;
	}
	
	status = SendHTTPGetMessage(URL, RANGE);
	if (status != E_FLM_OK)
	{
	    XDEBUG_TRACE1_1("SendHTTPGetMessage failed, raising error status = %d", status);
	    FlmObject.vft.nfyReadData(&FlmObject, bytes_read, status);
	    return E_FLM_HTTP_ERROR;
	}
	/* clear the status before parsing the response */
	last_http_status = 0;	    
	if (ParseGetResponse() != 0)
	{
	    status = E_FLM_ERROR;	    
	    FlmObject.vft.nfyReadData(&FlmObject, bytes_read, E_FLM_HTTP_ERROR);
	    XDEBUG_TRACE1_0("ParseGetResponse failed");
	    return E_FLM_HTTP_ERROR;
	}       	    	
	ParseHttpHeader(&last_http_status);
	if((last_http_status > 299) || (last_http_status < 200)) /* all of the 2xx are ok the rest are not */
	{
	    /* FLM is returning a generic err for all of the HTTP errs,
	       the exact error should eb queried by theclient by caling the FLM_GetExtendedErrorCode function */ 
	    FlmObject.vft.nfyReadData(&FlmObject, bytes_read, E_FLM_HTTP_ERROR);
	    XDEBUG_TRACE1_0("returning E_FLM_HTTP_ERROR (bad http status)");
	    return E_FLM_HTTP_ERROR;
	}		
    }

    bytes_read = ReadDataFromSocket(p_data, length);
    
    num_offsets = sscanf(RANGE, "%d-%d", &range_start_offset, &range_end_offset);
    range_start_offset += bytes_read;
    if (num_offsets == 1)
    {
	/* only begin offset, no end */	    
	sprintf(RANGE, "%d-", range_start_offset);
    }
    else if (num_offsets == 2)
    {
	/* begin and end offsets */
	sprintf(RANGE, "%d-%d", range_start_offset, range_end_offset);
    }
    else
    {
	XDEBUG_ERR1_1("error in RANGE string: %s", RANGE);
	return E_FLM_ERROR;
    }
    
    XDEBUG_TRACE1_1("New range is: %s", RANGE);
    
    if (bytes_read == 0)
    {
/* 	printf("FLM_SIM: raise FLM_RST socket has been closed\n"); */
/* 	FlmObject.vft.nfyReadData(&FlmObject, bytes_read, E_FLM_RST); */
    }
    /* unset the abort flag if needed */
    if(ReadAborted == XTRUE)
    {
	XDEBUG_TRACE1_2("read was aborted, requested length=%lu, bytes_read=%d.",
			length, bytes_read);
	ReadAborted = XFALSE;
	/*return empty read done  */
	FlmObject.vft.nfyReadData(&FlmObject,0 , E_FLM_READ_ABORTED);
	/*notify that abort was done  */
	FlmObject.vft.nfyAbort(&FlmObject,E_FLM_OK);
	return E_FLM_OK;
    }
    if (bytes_read < length ||
	((num_offsets == 2) && (range_start_offset >= range_end_offset)))
    {
	XDEBUG_TRACE1_3("raise EOF. next range=[%s], requested length=%lu, bytes_read=%d.", 
	RANGE, length, bytes_read);	
	FlmObject.vft.nfyReadData(&FlmObject, bytes_read, E_FLM_EOF);
    }
    else
    {
	FlmObject.vft.nfyReadData(&FlmObject, bytes_read, E_FLM_OK);
    }
    XDEBUG_TRACE1_0("returning E_FLM_OK");
    return E_FLM_OK;
}
/*===========================================================================*/

FLM_STATUS HandleAbort()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAbort");

    ReadAborted = XTRUE;
    
    FlmObject.vft.nfyAbort(&FlmObject, E_FLM_OK);    

    return E_FLM_OK;
}

/*===========================================================================*/
FLM_STATUS HandleReadHeaders(char 	*p_data,
			     FLM_size_t  length)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadHeaders");

    FLM_STATUS status;
    

    /* if requesting to read headers beofre the first read we have to issue a GET request */
    if (SOCK == -1)
    {
	XDEBUG_TRACE2_0("creating socket");
	SOCK = CreateTcpSocket();
	if (SOCK == -1)
	{
	    XDEBUG_ERR1_0("failed to create socket");
	    return E_FLM_ERROR;
	}
	
	status = SendHTTPGetMessage(URL, RANGE);
	if (status != E_FLM_OK)
	{
	    XDEBUG_ERR1_1("FLM_SIM: SendHTTPGetMessage failed, rasing error status = %d", status);
	    return status;
	}
	
	last_http_status = 0;
	
	if (ParseGetResponse() != 0)
	{
	    status = E_FLM_ERROR;	    
	}
	
	XDEBUG_TRACE2_0("after parsing the get response");

	ParseHttpHeader(&last_http_status);

	if((last_http_status > 299) || (last_http_status < 200)) /* all of the 2xx are ok the rest are not */
	{
	    /* FLM is returning a generic err for all of the HTTP errs,
	       the exact error should be queried by the client by caling the FLM_GetExtendedErreorCode function */ 
	    FlmObject.vft.nfyReadHeader(&FlmObject,GetResponse.actual_size, E_FLM_HTTP_ERROR);
	    return E_FLM_HTTP_ERROR;
	}		       	
	
    }

    /* clean the buffer before copy to it */
    memset(p_data,0,length);

    if(GetResponse.actual_size > length)
    {
	XDEBUG_ERR1_0("given buffer is not big enougfh to include the Get response");
	return E_FLM_ERROR;
    }    
    strncpy(p_data, GetResponse.response, GetResponse.actual_size);
    
    FlmObject.vft.nfyReadHeader(&FlmObject,GetResponse.actual_size, E_FLM_OK);
    return E_FLM_OK;
}

/*------------------------------------------------------------------------*/
FLM_STATUS HandleCloseSession()
{
    if (IsClientRegistered == 0)
    {
	return E_FLM_ERROR;
    }
    
    IsClientRegistered = 0;
    /* close the socket */
    if (SOCK != -1)
    {
	close(SOCK);
	SOCK=-1;
    }
    
    FlmObject.vft.nfyClose(&FlmObject, E_FLM_OK);
    return E_FLM_OK;
}

/*------------------------------------------------------------------------*/
FLM_STATUS SendHTTPGetMessage(char *url,char *range)
{
   XDEBUG_DEFINE_FUNC_INFO("SendHTTPGetMessage");

    struct sockaddr_in 	*remote;
    int 		 tmpres;
    static char 	 ip[100];
    static char 	 get[2000];
    static char 	 host[200];
    static char 	 page[200];
    char                *p_addr_start;
    char                *p_addr_end;
    char                *p_port_start;
    int port;

    p_addr_start = strstr(url, "http://");
    if (p_addr_start == NULL)
    {
/* 	printf("FLM_SIM: Error: URL should start with http://\n"); */
	return E_FLM_ERROR;
    }
    p_addr_end = strstr(p_addr_start+7, "/");

    if (p_addr_end == NULL)
    {
	XDEBUG_TRACE1_0("FLM_SIM: Error: URL should start with http://<ip_address>/");
	return E_FLM_ERROR;
    }
        
    strncpy(ip, p_addr_start+7, p_addr_end - p_addr_start - 7);
    ip[p_addr_end - p_addr_start - 7] = 0;
/*     printf("FLM_SIM: IP is %s\n", ip); */
    
    /* check to see if IP includes a port */
    p_port_start = strchr(ip, ':');
    /* check if we found a colon (:) before the end of the IP address */
    if (p_port_start == NULL)
    {
	XDEBUG_TRACE1_1("Port not found in URL, using default port %d\n", PORT);
	port = PORT;
    }
    else
    {
	port = atoi(p_port_start+1);
	/* null terminate IP before port */
	*p_port_start = '\0';
	XDEBUG_TRACE1_1("Port  found in URL is %d\n", port);
    }

    XDEBUG_TRACE1_1("IP is %s\n", ip);

    GetHostAndPageFromUrl(url, host, sizeof(host), page, sizeof(page));
    
    remote = (struct sockaddr_in *)malloc(sizeof(struct sockaddr_in *));
    remote->sin_family = AF_INET;
    tmpres = inet_pton(AF_INET, ip, (void *)(&(remote->sin_addr.s_addr)));
    if( tmpres < 0)  
    {
	XDEBUG_ERR1_0("Can't set remote->sin_addr.s_addr");
	return E_FLM_ERROR;
    }
    else 
    {
	if(tmpres == 0) /* invalid ip address - try to resolve host name */
	{
	    struct hostent *he;
	    XDEBUG_TRACE1_1("%s is not a valid IP address. Let's try host name", ip);
	    if ((he=gethostbyname(host)) == NULL)
	    { 	    
		XDEBUG_ERR1_0("Could not resolve host name as well. bad address"); 
		return 0; 
/* 		MS_TEST_ASSERT_ZERO(1, "SendHTTPGetMessage", __LINE__, "Could not resolve host name or ip address"); */
		return E_FLM_ERROR; 
	    }
	    remote->sin_addr = *((struct in_addr *)he->h_addr);
	}
    }

    /* set the port and connect */
    remote->sin_port = htons(port); 
    tmpres = connect(SOCK, (struct sockaddr *)remote, sizeof(struct sockaddr));
    free(remote);
    if (tmpres < 0){
	perror("Could not connect");
	return E_FLM_ERROR;
    }
    
    BuildHttpGetQuery(host, page, range, get, sizeof(get));
    XDEBUG_TRACE1_1("Query is:\n<<START>>\n%s<<END>>\n", get);
    XDEBUG_TRACE2_1("send %d bytes" , strlen(get));
    //Send the query to the server
    int sent = 0;
    while(sent < strlen(get))
    { 
	tmpres = send(SOCK, get+sent, strlen(get)-sent, 0);
	if(tmpres == -1){
	    perror("Can't send query");
	    return E_FLM_ERROR;
	}
	sent += tmpres;
    }
/*     printf("FLM_SIM: ended send\n"); */
    return E_FLM_OK;
}

int ReadDataFromSocket(char *buf, int size_of_buf)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadDataFromSocket");

    int 		 tmpres;
/*     char * htmlcontent; */
    int num_read = 0;
/*     int header_offset =0; */
/*     static char 	 length_string[50]; */
    int bytes_to_request = size_of_buf;

    XDEBUG_TRACE3_2("ReadDataFromSocket buf %p, size %d", buf, size_of_buf);
    
    //now it is time to receive the page
    memset(buf, 0, size_of_buf);

    if (content_length < bytes_to_request)
    {
	bytes_to_request = content_length;
    }

    while(((bytes_to_request - num_read) > 0) && (ReadAborted == XFALSE))
    {
	XDEBUG_TRACE3_2("B4 recv, bytes_to_request=%d, num_read=%d", bytes_to_request, num_read);
	tmpres = recv(SOCK, &buf[num_read], bytes_to_request-num_read, 0);   
	
	if(tmpres == -1) /* error */
	{	    
	    XDEBUG_ERR1_0("ERROR recv returned -1 ," );
	    assert(0);
	    break; 
	} 
	else if(tmpres == 0) /* no more content */
	{
	    XDEBUG_TRACE2_0("nothing to read, the peer has performed an orderly shutdown, bail out.");
	    break; 
	}
	else /* received some data */
	{
	    num_read += tmpres;
	}

	XDEBUG_TRACE3_2("After recv num_read %d, bytes_to_request %d", num_read, bytes_to_request);

/* 	if (size_of_buf < content_length)  */
/* 	    bytes_to_request = size_of_buf - num_read; */
/* 	else */
/* 	    bytes_to_request = content_length - num_read; */
    }
            
    content_length -= num_read;

    XDEBUG_TRACE3_1("FLM_SIM: ended recv from network, content_length %d\n", content_length);
    XDEBUG_TRACE2_1("FLM_SIM: -------- after read %d bytes read\n" , num_read);
    return num_read;
}


PRVFUNC int ParseGetResponse()
{    
    XDEBUG_DEFINE_FUNC_INFO("ParseGetResponse");
    
    char 	 		 line_buffer[MAX_GET_RESPONSE_LINE_LENGTH];	/* buffer to hold the last read line */
    int 	 		 new_line_found        = 0;
    int            	 	 index_in_line         = 0;
    int  	 		 is_end_of_headers     = 0;
    int         		 GET_response_ok_found = 0; 
    int          		 tempres 	       = 0;
    char       			*p_chr;
    int                          res = 0;
    

	    
    /* cleaning the GetResponse before reading into it */
    memset(&GetResponse,0,sizeof(GetResponse));

    /* reading the GET response byte by byte until we got  /r/n/r/n  (end of the headers section) */ 
    /* The reason to read the http response byte by byte is to carefully look for the r/n/r/n at the end of the response,
       and to stop read in order to not read some stream data also */ 
    
    while(is_end_of_headers == 0)
    {
	index_in_line = 0; /* reseting the line index for the next line */
	new_line_found = 0;
	
	while(new_line_found == 0)
	{	      	    
		do
		{
		    tempres = recv(SOCK, &line_buffer[index_in_line], 1, 0);
		} while (tempres == -1 && errno == EINTR);
		
		if(tempres == -1)
		{	    
		     XDEBUG_ERR1_0("FLM_SIM: FATAL ERROR network recv operation failed");
		     
		     res = -1;
		}

	    /* check if there is new line and if yes if it's the end of the heders */
	    /* adding null terminator to the line buffer */
	    line_buffer[index_in_line + 1] = '\0'; /* this will be override by the next read... */
	    /* printf("FLM_SIM: index_in_line = %d, line_buffer = %s\n",index_in_line, line_buffer);*/
	    p_chr = strstr(line_buffer,"\r\n");
	    if (p_chr != NULL)
	    {
		/* adding the last line read to the Global GetResponse vriable */
		strncpy (GetResponse.response + GetResponse.actual_size, line_buffer, index_in_line);
		GetResponse.actual_size += index_in_line;

		XDEBUG_TRACE1_1("HTTP response new line: %s",line_buffer);

		new_line_found = 1;
		if (index_in_line == 1) /* we're in the begining of the line 
					   so those /r/n together with the ones
					   in the end of the previouse line are /r/n/r/n = end of headers */
		{
		    XDEBUG_TRACE3_0("reached end of headers");
		    
		    GetResponse.response[GetResponse.actual_size + 1] = '\0';
		    is_end_of_headers = 1;
		
		}
	    }
	    index_in_line++;
            /*  failed this function if we reached the size of the buffer with the current line */
	    if(index_in_line > (MAX_GET_RESPONSE_LINE_LENGTH -1))
	    { 
		XDEBUG_ERR1_1("FLM_SIM: ERROR: HTTP response line is too longer than expected."
			      " response: %s", line_buffer);
		res = -1;
		break;
	    }

	}/* while(new_line_found == XFALSE) */
	if (res == -1)
	{
	    break;
	}
	
/* 	printf("FLM_SIM: finish read a line of the HTTP GET response\n"); */
	/* verifying that the response of the GET request is ok */
	if (GET_response_ok_found == 0) 
	{    /* should be only after the first line */	   
	    p_chr = strstr(line_buffer,"HTTP/1.1 2");
	    if (p_chr == NULL)
	    {
		p_chr = strstr(line_buffer,"HTTP/1.0 2");
		if (p_chr == NULL)
		{
		    /* we're here after the first line is read already so must have the ok response */
		    XDEBUG_TRACE3_0("didn't get an OK response on the GET request");
		    res = -1;
		}
		else 
		{
		    XDEBUG_TRACE1_0("FLM_SIM: found - http/1.0 2");
		    GET_response_ok_found = 1;			    
		}			    			    
	    }
	    else 
	    {
		XDEBUG_TRACE1_0("FLM_SIM: found -  http/1.1 2");
		GET_response_ok_found = 1;			    
	    }			    			    
	}
	
    }/* while(is_end_of_headers == XFALSE) */

    return res;

}

PRVFUNC int ParseHttpHeader(int *p_status_code)
{
    XDEBUG_DEFINE_FUNC_INFO("ParseHttpHeader");
    int res = 0;

    XDEBUG_TRACE2_0("in");

    char *p_status_code_start  = strstr(GetResponse.response, " ");
    if (p_status_code_start)
    {
       *p_status_code = atoi(p_status_code_start+1);
       XDEBUG_TRACE1_1("HTTP status_code is %d", *p_status_code);
    }
    char *p_content_length_start = strstr(GetResponse.response, "Content-Length: ");
    if (p_content_length_start)
    {		
	content_length = atoi(p_content_length_start+16);
	XDEBUG_TRACE1_1("content_length is %d", content_length);
    }	
    else
    {
	/* it's allowed not to include the content length in the headers */
        /* res = -1; */
	/* printf("FLM_SIM: content_length value wasn't find", content_length); */
    }

    return res;
} 

int CreateTcpSocket()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateTcpSocket");

    int sock;
/*     printf("FLM_SIM: CreateTcpSocket\n"); */
    if((sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0){
	XDEBUG_ERR1_0("Can't create TCP socket");
	exit(1);
    }
    return sock;
}
 
void GetHostAndPageFromUrl(char *url, char *p_host, int size_of_host, char *p_page, int size_of_page)
{
    XDEBUG_DEFINE_FUNC_INFO("GetHostAndPageFromUrl");

    char *indx;
    char *host_indx;
    char *page_indx;
    
    /* get pointer to start of host */
/*     printf("FLM_SIM: GetHostAndPageFromUrl\n"); */
    indx = strchr(url, '/');
    if (indx == NULL)
    {
/* 	printf("FLM_SIM: Error - did not find / in http url\n"); */
	exit(1);
    }
    host_indx = indx + 2;
    page_indx = strchr(host_indx, '/');
    if (page_indx == NULL)
    {
/* 	printf("FLM_SIM: Error - did not find / in http url after http:// \n"); */
	exit(1);
    }
    page_indx += 1;
    if (page_indx - host_indx  > size_of_host)
    {
	XDEBUG_ERR1_0("FLM_SIM: Error - host buffer size not big enough");
	exit(1);
    }
    /* copy from host name until page start without the last / char */
    strncpy(p_host, host_indx, page_indx-host_indx-1);
    p_host[page_indx-host_indx-1] = '\0'; /* set null termination */

    if (strlen(page_indx) > size_of_page)
    {
/* 	printf("FLM_SIM: Error - page buffer size not big enough \n"); */
	exit(1);
    }    
    strcpy(p_page, page_indx);
}

#if 0 
void GetIP(char *host, char *ip, int size_of_ip)
{
    struct hostent *hent;
    int iplen = 15; //XXX.XXX.XXX.XXX  
/*     printf("FLM_SIM:  GetIP\n"); */
    if (iplen > size_of_ip)
    {
	printf("FLM_SIM: Error - ip buffer size too small \n");
	exit(1);
    }
    memset(ip, 0, iplen+1);
    if((hent = gethostbyname(host)) == NULL)
    {
	herror("Can't get IP");
	exit(1);
    }
    if(inet_ntop(AF_INET, (void *)hent->h_addr_list[0], ip, iplen) == NULL)
    {
	perror("Can't resolve host");
	exit(1);
    }
}
#endif

 
void BuildHttpGetQuery(char *host, char *page,char *range, char *query, int size_of_query)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildHttpGetQuery");
    
    char *getpage=page;
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    char *tpl = XNULL;
    if(dlna_header_index == 2)
    {
	tpl = "GET /%s HTTP/1.1\r\n"
	    "Cache-Control: no-cache\r\n"
	    "Host: %s\r\n"
	    "Connection: keep-alive\r\n"
	    "User-Agent: NDS VM Engine/2.3.1 May 16 2011 (STBSERIALNO: 159-305000359; OSD: 32; HNCLIENTPRODUCTID: Yes MediaShare - NDS)\r\n"
	    "%s\r\n"
	    "%s\r\n"
	    "\r\n";
	
    }
    else if(dlna_header_index == 1)
    {
	tpl = "GET /%s HTTP/1.1\r\n"
	    "Cache-Control: no-cache\r\n"
	    "Host: %s\r\n"
	    "Connection: keep-alive\r\n"
	    "User-Agent: NDS VM Engine/2.3.1 May 16 2011 (STBSERIALNO: 159-305000359; OSD: 32; HNCLIENTPRODUCTID: Yes MediaShare - NDS)\r\n"
	    "%s\r\n"
	    "\r\n";
    }
    else if(dlna_header_index == 0)
    {
	tpl = "GET /%s HTTP/1.1\r\n"
	    "Cache-Control: no-cache\r\n"
	    "Host: %s\r\n"
	    "Connection: keep-alive\r\n"
	    "User-Agent: NDS VM Engine/2.3.1 May 16 2011 (STBSERIALNO: 159-305000359; OSD: 32; HNCLIENTPRODUCTID: Yes MediaShare - NDS)\r\n"
	    "\r\n";
    }
    else
    {
	MS_ASSERT("to many headers!");
    }
#elif defined  RANGE_SUPPORTED
    /*  Version 1.1. with byte range format.  */
    char *tpl = "GET /%s HTTP/1.1\r\nHost: %s:%d\r\nRange: bytes=%s\r\nAccept: */*\r\n\r\n";
#else
    /* Version without byte range formate */
/*     char *tpl = "GET /%s HTTP/1.1\r\nHost: %s:%d\r\nConnection: keep-alive\r\nUser-Agent: Mozilla/5.0 (Windows; U; Windows NT 5.1; en-US) AppleWebKit/534.10 (KHTML, like Gecko) Chrome/8.0.552.215 Safari/534.10\r\nAccept: *\/\*\r\n\r\n"; */

    char *tpl = "GET /%s HTTP/1.1\r\nHost: %s:%d\r\nUser-Agent: NDS-Fusion-OS /2.4,UPnP/1.0 YES HD /2.8 , 199A33891 , STBMSI/7\r\nAccept: */*\r\n\r\n";

    
#endif /* RANGE_SUPPORTED */

    if(getpage[0] == '/'){
	getpage = getpage + 1;
	fprintf(stderr,"Removing leading \"/\", converting %s to %s\n", page, getpage);
    }
    // -5 is to consider the %s %s %s in tpl and the ending \0
    
    if (strlen(host)+strlen(getpage)+strlen(tpl)-5 > size_of_query)
    {
/* 	printf("FLM_SIM: Error Get request buffer too small\n"); */
	exit(1);
    }
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    if(dlna_header_index == 2)
    {
	sprintf(query, tpl, getpage, host,header_array[0].header,header_array[1].header);
    }
    else if (dlna_header_index == 1)
    {
	sprintf(query, tpl, getpage, host,header_array[0].header);
    }
    else if (dlna_header_index == 0)
    {
	sprintf(query, tpl, getpage, host);
    }
    else
    {
	MS_ASSERT("to many headers!");
    }
    memset(header_array,0,sizeof(header_array));
    dlna_header_index = 0;
    /*print long msg in a few loops  */
    while(*query)
    {
	printf("%c",*query);
	query+=1;
    }
#elif defined RANGE_SUPPORTED
    sprintf(query, tpl, getpage, host, PORT, range);
#else
    sprintf(query, tpl, getpage,host, PORT); 
#endif /* RANGE_SUPPORTED */
    
    XDEBUG_TRACE1_1(" --------- HTTP GET QUERY IS: %s\n", query);
}

