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
#include "ms_utils.h"     /* for XBOOL_TO_STRING */
#include "event_mgr.h"
#include "ms_port.h"      /* for getTid() */
#include "sml_send_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* -------------------------------------------------
 REQUEST MESSAGES SENT TO THE BACKGROUND THREAD
 -------------------------------------------------- */

/* Request messages -
   passed to the SML_SEND_SERVER BG thread. */
typedef enum
{
    E_SML_SEND_REQUEST_TYPE_INVALID = 0,
    E_SML_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS,
    E_SML_SEND_REQUEST_TYPE_SEND_PMT_PACKET,
    E_SML_SEND_REQUEST_TYPE_TERMINATE_SERVER,
    E_SML_SEND_REQUEST_TYPE_LAST
}
SML_SEND_REQUEST_TYPE;

/* Data of a SendContentPackets request */
typedef struct _SML_SEND_CONTENT_PACKETS_DATA
{
    XCONNECTION              xconnection;
    unsigned int    	     num_packets;
    CONTENT_PACKET  	     *p_packets;
}
SML_SEND_CONTENT_PACKETS_DATA;

/* Data of a SendPmtPacket request */
typedef struct _SML_SEND_PMT_PACKET_DATA
{
    XCONNECTION      	     xconnection;
    SML_PMT_HEADER     	     *p_pmt_header;
    int              	     pmt_length;
    char             	     *p_pmt;
}
SML_SEND_PMT_PACKET_DATA;


/* structure the requests that are sent to the BG thread */
typedef struct _SML_SEND_REQUEST
{
    SML_SEND_REQUEST_TYPE      type;
    SML_SEND_SERVER_NFY_FUNC   p_nfy_func;
    void                       *p_user_data;
    union
    {
        SML_SEND_CONTENT_PACKETS_DATA  send_content_packet_data;
        SML_SEND_PMT_PACKET_DATA       send_pmt_packet_data;
    } data;
}
SML_SEND_REQUEST;


/* -------------------------------------------------
 RESPONSE MESSAGES SENT FROM THE BACKGROUND THREAD
 -------------------------------------------------- */

/* structure of responses sent from the BG thread */
typedef struct _SML_SEND_RESPONSE
{
    SML_SEND_SERVER_NFY_FUNC  p_nfy_func;
    SML_SEND_SERVER_NFY_INFO  nfy_info;
}
SML_SEND_RESPONSE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SML_SEND_SERVER_FILE_ID, "SML_SEND_SERVER");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

 /* handle the background thread */
static uint32_t BackgroundThreadHandleMsgQhandle = MS_PORT_ILLEGAL_THREAD_HANDLE;

/* 
   semaphore which will be used to lock the background thread until 
   it is ok to start reading message 
*/
static void *sml_send_server_sem = XNULL;

/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/

PRVFUNC void SendMessageToBgThread(_in_ SML_SEND_REQUEST *p_request);

PRVFUNC void GetMessageInBgThread(_out_ SML_SEND_REQUEST *p_request);

PRVFUNC void *SmlServerBackgroundThread(void *arg);

PRVFUNC void RequestDoneEventHandler(EVENTMGR_NFY_DATA data);

PRVFUNC MS_STATUS HandleSendContentPackets(
    SML_SEND_CONTENT_PACKETS_DATA      *p_send_data,
    SML_SEND_SERVER_CONTENT_SENT_DATA *p_send_complete_data);

PRVFUNC MS_STATUS HandleSendPmtPacket(SML_SEND_PMT_PACKET_DATA   *p_data);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS SML_SEND_SERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SML_SEND_SERVER_Init");
    int porting_stat;

    XDEBUG_TRACE3_0("IN");
    
    /* lock the semaphore so that the background thread will block until the
       BackgroundThreadHandleMsgQhandle is valid */
    MS_PORT_CreateSemaphore(&sml_send_server_sem, 0);

    MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_SML_TX_WT),
			 SmlServerBackgroundThread,
			 E_MS_PORT_THREAD_TYPE_SML_TX_WT,
			 &BackgroundThreadHandleMsgQhandle);
    /* 
       It is now ok to start reading messages on the background thread - 
       release the semaphore 
    */
    MS_PORT_ReleaseSemaphore(sml_send_server_sem);
    
   return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void SML_SEND_SERVER_SendContentPackets(
    _in_  XCONNECTION              xconnection,
    _in_  unsigned int    	   num_packets,
    _in_  CONTENT_PACKET  	   *p_packets,
    _in_  SML_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SML_SEND_SERVER_SendContentPackets");

    SML_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_SML_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS;
    request.p_nfy_func = p_nfy_func;
    request.p_user_data = p_user_data;
    request.data.send_content_packet_data.xconnection = xconnection;
    request.data.send_content_packet_data.num_packets = num_packets;
    request.data.send_content_packet_data.p_packets = p_packets;

    SendMessageToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void SML_SEND_SERVER_SendPmtPacket(
    _in_   XCONNECTION      	   xconnection, 
    _in_   SML_PMT_HEADER     	   *p_pmt_header,
    _in_   int              	   pmt_length,
    _in_   char             	   *p_pmt,
    _in_  SML_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SML_SEND_SERVER_SendPmtPacket");

    SML_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_SML_SEND_REQUEST_TYPE_SEND_PMT_PACKET;
    request.p_nfy_func = p_nfy_func;
    request.p_user_data = p_user_data;    
    request.data.send_pmt_packet_data.xconnection = xconnection;
    request.data.send_pmt_packet_data.p_pmt_header = p_pmt_header;
    request.data.send_pmt_packet_data.pmt_length = pmt_length;
    request.data.send_pmt_packet_data.p_pmt = p_pmt;

    SendMessageToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void SML_SEND_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SML_SEND_SERVER_Term");

    SML_SEND_REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create a server termination request and send it to the background thread
       the pipes cannot be destroyed since the background thread may be
       using them */
    request.type = E_SML_SEND_REQUEST_TYPE_TERMINATE_SERVER;

    SendMessageToBgThread(&request);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendMessageToBgThread(_in_ SML_SEND_REQUEST *p_request)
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
    int porting_stat;
    
    XDEBUG_TRACE3_1("Sending message to background thread. at time %d",
		    MS_PORT_GetTimeInMilli());
    MS_PORT_SendMessage(BackgroundThreadHandleMsgQhandle, p_request,
			sizeof(*p_request));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void GetMessageInBgThread(_out_ SML_SEND_REQUEST *p_request)
/*!<
  \Description: Get message from thread message queue, using the porting
  layer's Get_MessageEx() function.
  \Parameters: 
  \- p_request : The request read.
  \- NOTE: In case of failure to send the message a general MS_FATAL_ERROR
  will be sent to client.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMessageInBgThread");
    int porting_stat;
    
    XDEBUG_TRACE3_1("Sending message to background thread. at time %d",
		    MS_PORT_GetTimeInMilli());
    
    MS_PORT_GetMessage(BackgroundThreadHandleMsgQhandle, p_request,
		       sizeof(*p_request));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *SmlServerBackgroundThread(void *arg)
/*!<
  \Description: The background thread of this server. Read requests sent from
    the event manager's thread and performs calls on SML. When done, the 
    bakcground thread sends the response to the event manager's thread.
  \Parameters: 
  \- arg : argument sent to this thread.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SmlServerBackgroundThread");

    int running = 1;
    SML_SEND_REQUEST current_request;
    SML_SEND_RESPONSE current_response;

    XDEBUG_TRACE3_0("IN");
    
    MS_PORT_RequestSemaphore(sml_send_server_sem);
    
    XDEBUG_TRACE1_2("SML send server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());
    
    /* run the server until a server termination request is received */
    while (running)
    {
        XDEBUG_TRACE3_0("Reading message");
        /* block until a request is received */
	GetMessageInBgThread(&current_request);
        XDEBUG_TRACE3_0("Received message");

        /* copy handle and user data - same for all responses */
        current_response.p_nfy_func = current_request.p_nfy_func;
        current_response.nfy_info.p_user_data = current_request.p_user_data;

        /* handle the request */
        switch (current_request.type)
        {
	    case E_SML_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS:
                current_response.nfy_info.type = 
		    E_SML_SEND_SERVER_NFY_TYPE_CONTENT_SENT;
                
		current_response.nfy_info.ms_status = HandleSendContentPackets(
		    &current_request.data.send_content_packet_data,
		    &current_response.nfy_info.data.
		    send_content_complete_data);
                break;

	    case E_SML_SEND_REQUEST_TYPE_SEND_PMT_PACKET:
                current_response.nfy_info.type = 
		    E_SML_SEND_SERVER_NFY_TYPE_SEND_PMT_COMPLETE;
		
		current_response.nfy_info.ms_status = HandleSendPmtPacket(
		    &current_request.data.send_pmt_packet_data);
                break;

            case E_SML_SEND_REQUEST_TYPE_TERMINATE_SERVER:
                running = 0;
                break;

            default:
                MS_ASSERT_ZERO("Unhandled request arrived to the "
				   "SML_SEND_SERVER");
                break;
        }
        /* send reponse if needed */
        switch (current_request.type)
        {
            case E_SML_SEND_REQUEST_TYPE_SEND_CONTENT_PACKETS:
            case E_SML_SEND_REQUEST_TYPE_SEND_PMT_PACKET:
		EVENTMGR_CallNfyFunc(RequestDoneEventHandler, 
				     0, /* no user data */
				     &current_response, 
				     sizeof(current_response));
                break;

            case E_SML_SEND_REQUEST_TYPE_TERMINATE_SERVER:
                break;

            default:
		MS_ASSERT_ZERO(
		    "Unhandled request type in SML Send Server "
		    "background thread");
                break;
        }
    }

    XDEBUG_TRACE1_0("SML_SEND Server background thread exiting\n");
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
    XDEBUG_DEFINE_FUNC_INFO("SML_SEND_SERVER_RequestDoneEventHandler");

    SML_SEND_RESPONSE *p_response;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(data.data.nfy_requested_data.arg_size == sizeof(SML_SEND_RESPONSE));

    /* retrieve the response of the background thread */
    p_response = (SML_SEND_RESPONSE*)data.data.nfy_requested_data.p_arg;

    /* Call the callback */
    p_response->p_nfy_func(&p_response->nfy_info);
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSendContentPackets(
    SML_SEND_CONTENT_PACKETS_DATA              *p_data,
    SML_SEND_SERVER_CONTENT_SENT_DATA *p_send_content_complete_data)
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

    int 	i;
    MS_STATUS 	ms_status  = MS_STATUS_OK;
    XSTATUS 	xstat = XSTATUS_OK;

    p_send_content_complete_data->bytes_sent = 0;

    XDEBUG_TRACE3_1("sending at time %d", MS_PORT_GetTimeInMilli());    
    
    for (i=0; i<p_data->num_packets; ++i)
    {
	xstat = SML_SendContent(p_data->xconnection, 
			       p_data->p_packets[i].p_content_header,
			       p_data->p_packets[i].content_length,
			       p_data->p_packets[i].p_content,
			       p_data->p_packets[i].content_length_aux,
			       p_data->p_packets[i].p_content_aux);       
	if (xstat != XSTATUS_OK)
	{
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	/* update the number of bytes sent */
	p_send_content_complete_data->bytes_sent += 
	    p_data->p_packets[i].content_length + 
	    p_data->p_packets[i].content_length_aux;
	
	XDEBUG_TRACE3_8(
	    "IN packets = (%d, %d), key_frame_end = %s,"
	    " discontinuity = %s, I-frame mode = %s,"
	    "speed = %d%s flush = %s",
	    p_data->p_packets[i].p_content_header->startPacketNum,
	    p_data->p_packets[i].p_content_header->endPacketNum,
	    XBOOL_TO_STRING(
		p_data->p_packets[i].p_content_header->keyFrameEnd),
	    XBOOL_TO_STRING(
		p_data->p_packets[i].p_content_header->discontinuity),
	    XBOOL_TO_STRING(
		!p_data->p_packets[i].p_content_header->smooth),
	    p_data->p_packets[i].p_content_header->speed,		    
	    (p_data->p_packets[i].p_content_header->smooth?",":"fps,"),
	    XBOOL_TO_STRING(p_data->p_packets[i].p_content_header->flush));
    }

    XDEBUG_TRACE3_1("Done sending at time %d", MS_PORT_GetTimeInMilli());

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSendPmtPacket(_in_ SML_SEND_PMT_PACKET_DATA  *p_data)
/*!<
  \Description: Implementation of the job that set the speed of the 
    destination. The speed can be smooth or i-frames depending on the intial
    speed requested by the user.
    \Parameters: 
  \- p_data : the PMT data to send
  \Returns: MS_STATUS, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSendPmtPacket");
    MS_STATUS ms_status = MS_STATUS_OK;
    XSTATUS xstat = X_OK;

    xstat = SML_SendPMT(p_data->xconnection, 
			p_data->p_pmt_header,
			p_data->pmt_length,
			p_data->p_pmt);
    
    if (xstat != XSTATUS_OK)
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}



