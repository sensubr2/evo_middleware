/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE3 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xporting.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_utils.hpp"     /* for XBOOL_TO_STRING */
#include "event_mgr.h"
#include "ms_port.h"      /* for getTid() */
#include "net_send_server.h"
#include <stdio.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <errno.h>
#include "initerm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_THREADS_NUMBER 4

/*
  this definition depends on the MAX_THREADS_NUMBER definition
  and on the format chosen to describe the threads in the thread
  creation in the NET_SERVER_Init function
*/
#define THREAD_ABBREVIATION_LENGTH 20


#define SERVERPORT 3030

/*
  requests pipe read and write file descriptors;
  this pipe is used to send requests to the
  NET server background threads
*/
static int RequestsPipeReadFd = -1;
static int RequestsPipeWriteFd = -1;


/*
  current active NET server threads number;
  used for server termination 
*/
static int ActiveBgThreadsNumber;

/* -------------------------------------------------
 REQUEST MESSAGES SENT TO THE BACKGROUND THREAD
 -------------------------------------------------- */

/* Request messages -
   passed to the NET_SEND_SERVER BG thread. */
typedef enum
{
    E_NET_SEND_REQUEST_TYPE_INVALID = 0,
    E_NET_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS,
    E_NET_SEND_REQUEST_TYPE_OPEN_FIFO_PATH,
    E_NET_SEND_REQUEST_TYPE_CLOSE_FIFO_PATH,
    E_NET_SEND_REQUEST_TYPE_TERMINATE_SERVER,
    E_NET_SEND_REQUEST_TYPE_LAST
}
NET_SEND_REQUEST_TYPE;

/* Data of a SendContentPackets request */
typedef struct _NET_SEND_CONTENT_PACKETS_DATA
{
    XCONNECTION              xconnection;
#ifdef USE_FIFO_SIMULATOR
    int                      fifo_handle;
#endif
    NET_CONTENT_PACKET 	     *p_packets;
    NET_CONTENT_HEADER       *p_header;
}
NET_SEND_CONTENT_PACKETS_DATA;

/* Data of a open fifo request */
typedef struct _NET_OPEN_FIFO_PATH
{
    char             	     *p_fifo_path;
    int                      *p_fifo_handle;
}NET_OPEN_FIFO_PATH;

/* Data of a close fifo request */
typedef struct _NET_CLOSE_FIFO_PATH
{
    int                      fifo_handle;
}NET_CLOSE_FIFO_PATH;


/* structure the requests that are sent to the BG thread */
typedef struct _NET_SEND_REQUEST
{
    NET_SEND_REQUEST_TYPE      type;
    NET_SEND_SERVER_NFY_FUNC   p_nfy_func;
    void                       *p_user_data;
    union
    {
        NET_SEND_CONTENT_PACKETS_DATA  send_content_packet_data;
		NET_OPEN_FIFO_PATH             open_fifo_path;
		NET_CLOSE_FIFO_PATH            close_fifo_path; 
    } data;
}
NET_SEND_REQUEST;


/* -------------------------------------------------
 RESPONSE MESSAGES SENT FROM THE BACKGROUND THREAD
 -------------------------------------------------- */

/* structure of responses sent from the BG thread */
typedef struct _NET_SEND_RESPONSE
{
    NET_SEND_SERVER_NFY_FUNC  p_nfy_func;
    NET_SEND_SERVER_NFY_INFO  nfy_info;
}
NET_SEND_RESPONSE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_NET_SEND_SERVER_FILE_ID, "NET_SEND_SERVER");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* 
   semaphore which will be used to lock the background thread until 
   it is ok to start reading message 
*/
static void *RequestsPipeReadSem = XNULL;

/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/

PRVFUNC void SendMessageToBgThread(_in_ NET_SEND_REQUEST *p_request);


PRVFUNC void *NetServerBackgroundThread(void *arg);

PRVFUNC void RequestDoneEventHandler(EVENTMGR_NFY_DATA data);

PRVFUNC MS_STATUS HandleSendContentPackets(
    NET_SEND_CONTENT_PACKETS_DATA      *p_send_data,
    NET_SEND_SERVER_CONTENT_SENT_DATA *p_send_complete_data);
#ifdef USE_FIFO_SIMULATOR
PRVFUNC int SendContentToFifo(   
    NET_SEND_CONTENT_PACKETS_DATA              *p_data);
#else
PRVFUNC int SendContentToSocket(   
    NET_SEND_CONTENT_PACKETS_DATA              *p_data);
#endif

PRVFUNC MS_STATUS HandleOpenFifoPath(_in_ char *p_fifo_path , 
				     _out_ int *p_fifo_handle);

PRVFUNC MS_STATUS HandleCloseFifoHandle(_in_ int fifo_handle); 

PRVFUNC void HandleServerTermination(void);

PRVFUNC void DeallocateCommonResources(void);

PRVFUNC void IssueTerminationRequest(void);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS NET_SEND_SERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_SEND_SERVER_Init");

    XDEBUG_TRACE3_0("IN");
    int i = 0 ; 
    char thread_abbreviation[THREAD_ABBREVIATION_LENGTH];

    XDEBUG_TRACE1_0("before creating NET Semaphore ");
    
    /* lock the semaphore so that the background thread will block until the
       RequestsPipeReadSem is valid */
    MS_PORT_CreateSemaphore(&RequestsPipeReadSem, 0);

    XDEBUG_TRACE1_0("before creating NET thread ");
    /* create the NET server background threads */
    for(i = 0; i < MAX_THREADS_NUMBER; i++)
    {
        sprintf (
            thread_abbreviation,
            "NET_TX_WT_THREAD%d",
            i);

	
	/* create thread */
    MS_PORT_CreateThread( 
	thread_abbreviation,
	NetServerBackgroundThread,
	E_MS_PORT_THREAD_TYPE_NET_TX_WT,
	XFALSE,
	NULL);

	/* this call will block until thread is up */
	INITERM_ThreadCreated(thread_abbreviation);
    }

    ActiveBgThreadsNumber = MAX_THREADS_NUMBER;

    /*
      Create the requests pipes.
      NOTE: Pipes are created AFTER thread creation in order to support non
      posix porting that is using the thread's message queue as the pipes
    */
    MS_PORT_PipeCreate(&RequestsPipeReadFd, &RequestsPipeWriteFd);


    XDEBUG_TRACE1_1("msg q handle is %d" , RequestsPipeReadSem);
    /* 
       It is now ok to start reading messages on the background thread - 
       release the semaphore 
    */
    MS_PORT_ReleaseSemaphore(RequestsPipeReadSem);
    
   return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void NET_SEND_SERVER_SendContentPackets(
    _in_  XCONNECTION              xconnection,
#ifdef USE_FIFO_SIMULATOR
    _in_  int                      fifo_handle,
#endif
    _in_  NET_CONTENT_HEADER       *p_header,
    _in_  NET_CONTENT_PACKET  	   *p_packets,
    _in_  NET_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_SEND_SERVER_SendContentPackets");

    NET_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_NET_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS;
    request.p_nfy_func = p_nfy_func;
    request.p_user_data = p_user_data;
    request.data.send_content_packet_data.xconnection = xconnection;

#ifdef USE_FIFO_SIMULATOR
    request.data.send_content_packet_data.fifo_handle = fifo_handle;    
#endif
    
    request.data.send_content_packet_data.p_packets = p_packets;
    request.data.send_content_packet_data.p_header = p_header;
    
    if(p_packets->content_length_aux)
    {
	XDEBUG_WARN1_2("SHALI: NOTE : we have AUX of len %d from pointer %p" ,
		    request.data.send_content_packet_data.p_packets->content_length_aux,
		    request.data.send_content_packet_data.p_packets->p_content_aux) ;
	XDEBUG_WARN1_2("SHALI: NOTE : we have DATA of len %d from pointer %p" ,
		       request.data.send_content_packet_data.p_packets->content_length,
		       request.data.send_content_packet_data.p_packets->p_content) ;
    }
    SendMessageToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void NET_SEND_SERVER_OpenFifoPath(
    _in_   char             	   *p_fifo_path,
    _out_ int                      *p_fifo_handle,
    _in_  NET_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_SEND_SERVER_OpenFifoPath");

    NET_SEND_REQUEST request;
    
    XDEBUG_TRACE1_1("Try to open fifo path %s " , p_fifo_path);
    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_NET_SEND_REQUEST_TYPE_OPEN_FIFO_PATH;
    request.p_nfy_func = p_nfy_func;
    request.p_user_data = p_user_data;    
    request.data.open_fifo_path.p_fifo_path = p_fifo_path;
    request.data.open_fifo_path.p_fifo_handle = p_fifo_handle ; 

    SendMessageToBgThread(&request);
}

PUBFUNC void NET_SEND_SERVER_CloseFifoPath(
    _in_  int                      fifo_handle,
    _in_  NET_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_SEND_SERVER_CloseFifoPath");

    NET_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_NET_SEND_REQUEST_TYPE_CLOSE_FIFO_PATH;
    request.p_nfy_func = p_nfy_func;
    request.p_user_data = p_user_data;    
    request.data.close_fifo_path.fifo_handle = fifo_handle ; 

    SendMessageToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void NET_SEND_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NET_SEND_SERVER_Term");

    NET_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create a server termination request and send it to the background thread
       the pipes cannot be destroyed since the background thread may be
       using them */
    request.type = E_NET_SEND_REQUEST_TYPE_TERMINATE_SERVER;

    SendMessageToBgThread(&request);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendMessageToBgThread(_in_ NET_SEND_REQUEST *p_request)
/*!<
  \Description: Send the request to the background thread, using the porting
  layer's Send_MessageEx() function.
  \Parameters: 
  \- p_request : The request to send to thread
  \- NOTE: In case of failure to send the message a general MS_FATAL_ERROR
  will be sent to client.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendMessageToBgThread");
    
    /* write to pipe */
    MS_PORT_PipeWrite(RequestsPipeWriteFd,
		      (char *)p_request,
		      sizeof(*p_request));

    XDEBUG_TRACE1_1("Sending message to background thread. at time %d",
		    MS_PORT_GetTimeInMilli());
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *NetServerBackgroundThread(void *arg)
/*!<
  \Description: The background thread of this server. Read requests sent from
    the event manager's thread and performs calls on NET. When done, the 
    bakcground thread sends the response to the event manager's thread.
  \Parameters: 
  \- arg : argument sent to this thread.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("NetServerBackgroundThread");

    int running = 1;
    NET_SEND_REQUEST current_request;
    NET_SEND_RESPONSE current_response;

    XDEBUG_TRACE3_0("IN");
    
    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("net_server_thread",E_MS_PORT_THREAD_TYPE_NET_TX_WT);


    
    XDEBUG_TRACE1_2("NET send server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());
    
    /* run the server until a server termination request is received */
    while (running)
    {
	MS_PORT_AcquireSemaphore(RequestsPipeReadSem);
	

        XDEBUG_TRACE3_0("Reading message");
        /*
	  block until a request is received in the
	  FS server's request pipe
        */
        MS_PORT_PipeRead(RequestsPipeReadFd,
			 (char *)&current_request,
			 sizeof(current_request));

	MS_PORT_ReleaseSemaphore(RequestsPipeReadSem);
        XDEBUG_TRACE3_0("Received message");

        /* copy handle and user data - same for all responses */
        current_response.p_nfy_func = current_request.p_nfy_func;
        current_response.nfy_info.p_user_data = current_request.p_user_data;

        /* handle the request */
        switch (current_request.type)
        {
	    case E_NET_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS:
                current_response.nfy_info.type = 
		    E_NET_SEND_SERVER_NFY_TYPE_CONTENT_SENT;
                
		current_response.nfy_info.ms_status = HandleSendContentPackets(
		    &current_request.data.send_content_packet_data,
		    &current_response.nfy_info.data.send_content_complete_data);
                break;

		

	    case E_NET_SEND_REQUEST_TYPE_OPEN_FIFO_PATH:
		current_response.nfy_info.type = 
		    E_NET_OPEN_FIFO_PATH_COMPLETE ; 
		current_response.nfy_info.ms_status = HandleOpenFifoPath(
		    current_request.data.open_fifo_path.p_fifo_path ,
		    current_request.data.open_fifo_path.p_fifo_handle); 
		break; 
	    case E_NET_SEND_REQUEST_TYPE_CLOSE_FIFO_PATH:
		current_response.nfy_info.type = 
		    E_NET_CLOSE_FIFO_PATH_COMPLETE ; 
		current_response.nfy_info.ms_status = HandleCloseFifoHandle(
		    current_request.data.close_fifo_path.fifo_handle); 
		break; 

            case E_NET_SEND_REQUEST_TYPE_TERMINATE_SERVER:
		/* time to stop the loop, and exit this thread */
		running = XFALSE;
		/* will either send a message to the next thread to terminate
		   itself, or send response to the client if this is already
		   the last thread
		*/
                HandleServerTermination();
                break;

            default:
                MS_ASSERT_ZERO("Unhandled request arrived to the "
				   "NET_SEND_SERVER");
                break;
        }
        /* send reponse if needed */
        switch (current_request.type)
        {
            case E_NET_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS:

	    case E_NET_SEND_REQUEST_TYPE_OPEN_FIFO_PATH:
	    case E_NET_SEND_REQUEST_TYPE_CLOSE_FIFO_PATH:
		EVENTMGR_CallNfyFunc(RequestDoneEventHandler, 
				     0, /* no user data */
				     &current_response, 
				     sizeof(current_response));
                break;

            case E_NET_SEND_REQUEST_TYPE_TERMINATE_SERVER:
                break;

            default:
		MS_ASSERT_ZERO(
		    "Unhandled request type in NET Send Server "
		    "background thread");
                break;
        }
    }

    XDEBUG_TRACE1_0("NET_SEND Server background thread exiting\n");
    return XNULL;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RequestDoneEventHandler(EVENTMGR_NFY_DATA data)
/*!<
  \Description: The event manager callback function which is called when 
    the background thread finishes processing of a request. This callback
    is triggered via EVENTMGR_CallNfyFunc.
  \Parameters: 
  \- data : the info describing this callback.
  \Returns: MS_STATUS, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("NET_SEND_SERVER_RequestDoneEventHandler");

    NET_SEND_RESPONSE *p_response;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(data.data.nfy_requested_data.arg_size == sizeof(NET_SEND_RESPONSE));

    /* retrieve the response of the background thread */
    p_response = (NET_SEND_RESPONSE*)data.data.nfy_requested_data.p_arg;

    /* Call the callback */
    p_response->p_nfy_func(&p_response->nfy_info);
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSendContentPackets(
    NET_SEND_CONTENT_PACKETS_DATA              *p_data,
    NET_SEND_SERVER_CONTENT_SENT_DATA *p_send_content_complete_data)
/*!<
  \Description: Implementation of the job that set the speed of the 
    destination. The speed can be smooth or i-frames depending on the intial
    speed requested by the user.
  \Parameters: 
  \- req_handle : the handle for the request.
  \Returns: MS_STATUS, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSendContentPackets");

    MS_STATUS 		ms_status = MS_STATUS_OK;
    int 		bytes_written  = 0 ;

    p_send_content_complete_data->bytes_sent = 0;

#ifdef USE_FIFO_SIMULATOR
    bytes_written = SendContentToFifo(p_data); 
#else
    bytes_written = SendContentToSocket(p_data); 
#endif

    /* update the number of bytes sent */
    p_send_content_complete_data->bytes_sent = bytes_written ; 
    
    XDEBUG_TRACE1_2("Done sending at time %d, bytes_written=%d.", 
		    MS_PORT_GetTimeInMilli(),
		    bytes_written);

    return ms_status;

}

#ifdef USE_FIFO_SIMULATOR
/** 
 * @brief Send content throught a fifo
 * 
 * @param p_data   data to send .
 * 
 * @return actuall bytes written to fifo
 * 
 * @temporal asynchronous, long 
 */
PRVFUNC int SendContentToFifo(   
    NET_SEND_CONTENT_PACKETS_DATA              *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SendContentToFifo");
    MS_STATUS 	ms_status 	    = MS_STATUS_OK;
    int 	i; 
    int 	bytes_written 	    = 0; 
    int         bytes_written_aux   = 0; 
    int 	total_bytes_written = 0;
 
    for (i=0; i<p_data->num_packets; ++i)
    {
	/*Shouldn't write more then 2K to the fifo...*/
	while ((bytes_written = write(p_data->fifo_handle, 
				      (void*)p_data->p_packets.p_content,
				      p_data->p_packets.content_length)) < 0)
	{
            /* if error except for interrupted sys call */
            if (bytes_written != EINTR)
            {
		XDEBUG_ERR1_3("failed to write to fifo, handle=%d, address=0x%x, length=%d.",
			      p_data->fifo_handle,
			      p_data->p_packets.p_content,
			      p_data->p_packets.content_length);
		perror("");
		printf("perror failed to write to fifo %d.", p_data->fifo_handle);
		XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
		break;
            }
	}
	/* @hack maybe this is a valid case ?? */
	if (bytes_written != (XLONG)p_data->p_packets.content_length)
	{
	    XDEBUG_ERR1_2("failed to write all data to pipe, requested %d, wrote %d.",
			  bytes_written,
			  p_data->p_packets.content_length);
	    MS_ASSERT_ZERO("failed to write all data to pipe");
	    XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
	}
	if(p_data->p_packets.content_length_aux != 0 )
	{
	    XDEBUG_TRACE1_1("SHALI: NOTE : we have aux at len %d" ,
			    p_data->p_packets.content_length_aux);

	    while ((bytes_written_aux = write(p_data->fifo_handle, 
					  (void*)p_data->p_packets.p_content_aux,
					  p_data->p_packets.content_length_aux)) < 0)
	    {
		/* if error except for interrupted sys call */
		if (bytes_written_aux != EINTR)
		{
		    XDEBUG_ERR1_3("failed to write to fifo, handle=%d, address=0x%x, length=%d.",
				  p_data->fifo_handle,
				  p_data->p_packets.p_content_aux,
				  p_data->p_packets.content_length_aux);
		    perror("");
		    printf("perror failed to write to fifo %d.", p_data->fifo_handle);
		    XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
		    break;
		}
	    }
	}
	total_bytes_written += bytes_written + bytes_written_aux; 
	bytes_written 	  = 0; 
	bytes_written_aux = 0 ; 
    }
XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_0("Failed to write content to FIFO");
    }
    return total_bytes_written; 
}

#else /* USE_FIFO_HANLDE */
/** 
 * @brief sends content throughout a UDP socket 
 * 
 * @param p_data   data to send
 * 
 * @return  number of bytes actually written to the socket. 
 * 
 * @temporal synchronous, immediatelong 
 */

PRVFUNC int SendContentToSocket(    
    NET_SEND_CONTENT_PACKETS_DATA              *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SendContentToSocket");
    char                ip[100];
    int 		sockfd;
    struct sockaddr_in  remote;
    MS_STATUS           ms_status = MS_STATUS_OK; 
    int bytes_sent = 0 ; 
    int bytes_sent_aux = 0 ; 
    int total_bytes_sent = 0; 
    int header_bytes_sent = 0 ;  
    // make a socket
    sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if(sockfd== -1)
    {
        XDEBUG_TRACE1_0("Can't create UDP socket ");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);

    }
    
    strcpy(ip, "10.45.5.148");  
    XDEBUG_TRACE1_0("SHALI: establish a connection to 10.45.5.138");
    memset((char *) &remote, 0, sizeof(remote));
    
    remote.sin_family = AF_INET;
     
    remote.sin_port = htons(SERVERPORT);
    
    if (inet_aton(ip, &remote.sin_addr)==0) {
	XDEBUG_TRACE1_0("inet_aton() failed\n");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    XDEBUG_TRACE1_1("sending at time %d", MS_PORT_GetTimeInMilli());    

    while ((header_bytes_sent = sendto(sockfd,
			(void*)p_data->p_header,
			188,
			0,
			&remote,
			sizeof(struct sockaddr_in))) != 188)
    {
            /* if error except for interrupted sys call */
	if (header_bytes_sent != EINTR)
	{
	    XDEBUG_ERR1_0("failed send header to socket");
	    perror("");


	    XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
	    break;
	}
    }
    XDEBUG_TRACE1_0("HEADER sent ");
    
    bytes_sent = sendto(sockfd,
			(void*)p_data->p_packets->p_content,
			p_data->p_packets->content_length,
			0,
			&remote,
			sizeof(struct sockaddr_in));
    
    XDEBUG_TRACE1_1("SHALI ,  sent bytes (%d) " , bytes_sent );
    
    if(bytes_sent != p_data->p_packets->content_length)
    {
	XDEBUG_ERR1_2("Request to send %d to socket , but sent only %d ",
		      p_data->p_packets->content_length,
		      bytes_sent);
	perror("");

    }
    if(bytes_sent == -1)
    {
	XDEBUG_WARN1_1("SHALI: NOTE : failed to send message with length %d" ,
		       p_data->p_packets->content_length);
	XDEBUG_TRACE1_1("SHALI: NOTE : failed to send message with length %d\n" ,
			p_data->p_packets->content_length);
	XDEBUG_WARN1_0("sendto has failed");
	perror("");

    }
    if(p_data->p_packets->content_length_aux != 0 )
    {
	XDEBUG_TRACE1_2("SHALI: NOTE : we have aux of len %d from pointer %p" ,
			p_data->p_packets->content_length_aux,
			p_data->p_packets->p_content_aux) ;
	bytes_sent_aux =  sendto(sockfd,
				 (void*)p_data->p_packets->p_content_aux,
				 p_data->p_packets->content_length_aux,
				 0,
				 &remote,
				 sizeof(struct sockaddr_in));
	if(bytes_sent_aux == -1)
	{
	    XDEBUG_WARN1_2("SHALI: NOTE : failed to send AUX message with length %d , pointer %p" ,
			   p_data->p_packets->content_length_aux,
			   p_data->p_packets->p_content_aux);
	    perror("failed to write using sendto");

	    XDEBUG_WARN1_0("sendto aux has failed");
	}
	if(bytes_sent_aux != p_data->p_packets->content_length_aux)
	{
	    XDEBUG_ERR1_2("Request to send %d to socket , but sent only %d ",
			  p_data->p_packets->content_length,
			  bytes_sent_aux);
	    
	}
	XDEBUG_TRACE1_1("SHALI ,  sent bytes aux (%d) " , bytes_sent_aux );
    }
    total_bytes_sent = bytes_sent + bytes_sent_aux ; 
    XDEBUG_TRACE1_1("end of method , sent %d bytes" ,
		    total_bytes_sent);

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_0("Failed to send using UDP socket");
    }
    fflush(stdin);
    close(sockfd);
    return total_bytes_sent ;
}
#endif 




/** 
 * @brief Open Fifo for Write . 
 * @pre   Fifo was already created. 
 * 
 * @param p_fifo_path input parameter for fifo path. 
 * @param p_fifo_handle fifo descriptor. 
 * 
 * @return ms status 
 * 
 * @temporal synchronous, immediate/long 
 */
PRVFUNC MS_STATUS HandleOpenFifoPath(_in_ char *p_fifo_path , 
				     _out_ int *p_fifo_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenFifoPath");
    MS_STATUS 	ms_status = MS_STATUS_OK;
    int 	res 	  = -1 ; 

    XDEBUG_TRACE1_1("SHALI: Open Fifo Path %s" , p_fifo_path);

    *p_fifo_handle = open(p_fifo_path ,
			 (unsigned) O_WRONLY /* |(unsigned) O_NONBLOCK */);
    if (*p_fifo_handle == -1)
    {
	XDEBUG_ERR1_0("fifo open for write failed");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    XDEBUG_WARN1_1("SHALI: Open Fifo handle %d" , p_fifo_handle);

    res = fcntl(*p_fifo_handle, F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
	XDEBUG_ERR1_0("changing fifo write to blocking failed");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* unlink the file */
    res = unlink(p_fifo_path);
    if (res < 0)
    {
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/** 
 * @brief Closes fifo descriptor. 
 * 
 * @param fifo_handle   write handle for the fifo. 
 * 
 * @return ms status . 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PRVFUNC MS_STATUS HandleCloseFifoHandle(_in_ int fifo_handle)
{
    XDEBUG_DEFINE_FUNC_INFO(" HandleCloseFifoHandle");
    MS_STATUS 	ms_status = MS_STATUS_OK;
    
    XDEBUG_TRACE1_0("SHALI: Close Fifo Handle ");

    close(fifo_handle);
    return ms_status;
}

PRVFUNC void HandleServerTermination(void)
/*!<
  \Description: handles a FS server termination request
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleServerTermination");

    /* decrement number of threads left */
    ActiveBgThreadsNumber--;

    /*
      active NET server background threads still exist,
      therefore another termination request is sent to the next
      active thread and common resources can not be deallocated
      yet
    */
    if(ActiveBgThreadsNumber > 0)
    {
	/* don't send client response, since there are more threads */
        IssueTerminationRequest();
	INITERM_ThreadIsDown("fs_server");
    }
    else  /* ActiveBgThreadsNumber == 0 */
    {
	/*
	  no more active NET server background threads exist,
	  i.e. this is the last thread and it already deactivated itself
	  and therefore it could deallocate all the common resources
	  (terminate the NET server: close the requests pipe, destroy semaphore)
	*/
        DeallocateCommonResources();
	INITERM_ThreadIsDown("net_server");
	XDEBUG_TRACE3_0("NET Server background threads exiting\n");
    }
}
PRVFUNC void IssueTerminationRequest(void)
/*!<
  \Description: NET_SERVER_Term request initiates a sequence of termination
  calls transfered between the FS server threads, using
  the requests pipe and updating the ActiveBgThreadsNumber
  counter value in such a way that the last active thread will
  deallocate all common resources; this function
  (IssueTerminationRequest) is the teminate function which is
  sent from the current deactivated thread to the following
  thread need to be terminated
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IssueTerminationRequest");
    NET_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create a server termination request and send it to the background thread
       the pipes cannot be destroyed since the background thread may be
       using them */
    request.type = E_NET_SEND_REQUEST_TYPE_TERMINATE_SERVER;

    SendMessageToBgThread(&request);
}

PRVFUNC void DeallocateCommonResources(void)
/*!<
  \Description: at the end of a NET server temination calls sequence,
  the last active thread, after self deactivation, use this function
  in order to deallocate all common resources (terminate the NET
  server: close the requests pipe)
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DeallocateCommonResources");

    XDEBUG_TRACE3_0(" NET Server closes RequestsPipeWriteFd\n");
    MS_PORT_PipeClose(RequestsPipeWriteFd);
    RequestsPipeWriteFd = -1;

    XDEBUG_TRACE3_0("NET Server closes RequestsPipeReadFd\n");
    MS_PORT_PipeClose(RequestsPipeReadFd);
    RequestsPipeReadFd = -1;

    XDEBUG_TRACE3_0("NETServer closes RequestsPipeReadSem\n");
    MS_PORT_DestroySemaphore(RequestsPipeReadSem);
    RequestsPipeReadSem = XNULL;

    return;
}

