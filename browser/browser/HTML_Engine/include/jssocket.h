/*****************************************************************************
*  Copyright (c) 1997-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript Interface Header
*  File Name           :  jssocket.h
*  Author              :  Sujay Baliga
*
*  Description         :  Common header for JavaScript Socket interface
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef jsSocket_h___
#define jsSocket_h___

/*****************************************************************************

  DEFINES

*************************************************************************** */

#ifdef FEATURE_IP_SUPPORT
/* Static  property values for TCP socket */
#define   JSSOCKET_STATUS_TYPE_STREAM          (2)

/* New Error code apart from api_soc.h */
/* Important: Don't change the Error code. Must be same as OK */
#define   JSSOCKET_STATUS_OPERATION_SUCCESS    (0)

/* property values for js Socket error status */

#define   JSSOCKET_STATUS_CREATE_ERROR         (3)
#define   JSSOCKET_STATUS_CONNECT_ERROR        (4)
#define   JSSOCKET_STATUS_RECEIVE_ERROR        (5)
#define   JSSOCKET_STATUS_SEND_ERROR           (6)
#define   JSSOCKET_STATUS_CLOSE_ERROR          (7)
#define   JSSOCKET_STATUS_ALREADY_CREATED      (8)
#define   JSSOCKET_STATUS_ALREADY_CONNECTED    (9)
#define   JSSOCKET_STATUS_CLOSED               (10)
#define   JSSOCKET_STATUS_PORT_ILLEGAL         (11)
#define   JSSOCKET_STATUS_TIMEOUT_ILLEGAL      (12)
#define   JSSOCKET_STATUS_SET_TIMEOUT_ERROR    (13)

/* Register for connection complete call back */
#define   NBSOCKET_CONNECTION_COMPLETED         (1)    /*(0x0001)*/

/* Register for a call back when incoming data has arrived from peer.*/
#define   NBSOCKET_RECV                         (4)    /*(0x0004)*/

/*#define   NBSOCKET_RECV_OOB                   (8)*/  /*(0x0008)*/

/* Register for a call back when the data that we are sending has been acknowledged by the peer host */
#define   NBSOCKET_SEND_COMPLETED               (16)   /*(0x0010)*/

/* Register for a call back when peer has shutdown the connection */
#define   NBSOCKET_REMOTE_CLOSE                 (32)   /*(0x0020)*/

/* Register for a call back when an error occured on the connection. */
#define   NBSOCKET_SOCKET_ERROR                 (64)   /*(0x0040)*/

/* Register for a call back when the peer has sent a reset on the connection */
#define   NBSOCKET_RESET                        (128)  /*(0x0080)*/

/* Register for a call back when the user issued close has completed */
#define   NBSOCKET_CLOSE_COMPLT                 (256)  /*(0x0100)*/

/* Indicates that there is more room on the send queue. */
#define   NBSOCKET_WRITE_READY                  (512)  /*(0x0200)*/

/* Indicates interest in receiving all the above mentioned flags. */
#define   NBSOCKET_ALL                          ( \
                                                    NBSOCKET_CONNECTION_COMPLETED | \
                                                    NBSOCKET_RECV | \
                                                    NBSOCKET_SEND_COMPLETED | \
                                                    NBSOCKET_REMOTE_CLOSE | \
                                                    NBSOCKET_SOCKET_ERROR | \
                                                    NBSOCKET_RESET | \
                                                    NBSOCKET_CLOSE_COMPLT | \
                                                    NBSOCKET_WRITE_READY \
                                                    )/*(1013) */

/****************************************************************************

  Enums

*************************************************************************** */

enum jsSocket_static_prop_ids
{
   JSSOCKET_OPERATION_SUCCESS   =  0,

   JSSOCKET_TYPE_STREAM         = -2,
   JSSOCKET_CREATE_FAILURE      = -3,
   JSSOCKET_CONNECT_FAILURE     = -4,
   JSSOCKET_RECEIVE_FAILURE     = -5,
   JSSOCKET_SEND_FAILURE        = -6,
   JSSOCKET_CLOSE_FAILURE       = -7,
   JSSOCKET_SET_TIMEOUT_FAILURE = -8 ,

   JSNBSOCKET_CONNECTION_COMPLETED  =  -9, /* 1,   0x0001,*/
   JSNBSOCKET_RECV                  = -11, /* 4,   0x0004,*/
   /*JSNBSOCKET_RECV_OOB            = -12,*/ /* 8,   0x0008,*/
   /*JSNBSOCKET_SEND_COMPLETED        = -13,*/ /* 16,  0x0010,*/
   /*JSNBSOCKET_REMOTE_CLOSE          = -14,*/ /* 32,  0x0020,*/
   JSNBSOCKET_SOCKET_ERROR          = -15, /* 64,  0x0040,*/
   /*JSNBSOCKET_RESET                 = -16,*/ /* 128, 0x0080,*/
   JSNBSOCKET_CLOSE_COMPLT          = -17, /* 256, 0x0100,*/
   JSNBSOCKET_WRITE_READY           = -18, /* 512, 0x0200,*/
   JSNBSOCKET_ALL                   = -19,  /* 1023,0x03fD   NBSOCKET_CONNECTION_COMPLETED |
                                                            NBSOCKET_RECV|
                                                            NBSOCKET_SEND_COMPLETED|
                                                            NBSOCKET_REMOTE_CLOSE|
                                                            NBSOCKET_SOCKET_ERROR|
                                                            NBSOCKET_RESET|
                                                            NBSOCKET_CLOSE_COMPLT|
                                                            NBSOCKET_WRITE_READY */

   JSSOCKET_ERROR_UNKNOWN             = -20,
   JSSOCKET_STATUS_OK                 = -21,
   JSSOCKET_ERROR_INVALID_PARAM       = -22,
   JSSOCKET_ERROR_FEATURE_NOT_SUPPORTED = -23,
   JSSOCKET_ERROR_OPERATION_FAILED    = -24,
   JSSOCKET_ERROR_NO_NETWORK_CONN     = -25,
   JSSOCKET_ERROR_OPERATION_TIMEOUT   = -26,
   JSSOCKET_ERROR_UNKNOWN_HOST_ADDR   = -27,
   JSSOCKET_ERROR_PORT_NOT_AVALABLE   = -28,
   JSSOCKET_OPERATION_INPROGRESS      = -29,
   JSSOCKET_ERROR_INVALID_OPERATION   = -30,
   JSSOCKET_ERROR_CONNECT             = -31,
   JSSOCKET_ERROR_CONN_REFUSED        = -32

};

enum jsSocket_instance_prop_ids
{
    JSSOCKET_IS_CONNECTED      = -2,
    JSSOCKET_IS_CLOSED         = -3,
    JSSOCKET_GET_REMOTE_PORT   = -4,
    JSSOCKET_GET_LOCAL_PORT    = -5,
    JSSOCKET_GET_HOST_NAME     = -6,
    JSSOCKET_GET_HOST_ADDRESS  = -7,
    JSSOCKET_GET_AVIL_LEN      = -8,
    JSSOCKET_IS_RESOLVED       = -9,
    JSSOCKET_GET_WRITE_BUFFER_LENGTH       = -10
};

/*****************************************************************************

  Data Structure

*************************************************************************** */
typedef struct tagJSSocketPrivate
{
    ULONG     socketID;       /* Socket Info structure reference */
    ULONG     address;        /* Address if resolved*/
    ULONG     rdTimeOut;      /* Read time out value */
    BOOLEAN   isCreated;      /* Socket status */
    BOOLEAN   isConnected;    /* Socket status */
    BOOLEAN   isClosed;       /* Socket status */
    BOOLEAN   isResolved;     /* True is host name is valid */
    UBYTE     hostName[MAX_DOMAIN_NAME_LEN];
    USHORT    localPort;      /* Local port Number */
    USHORT    remotePort;     /* Remote port */
    USHORT    lastError;      /* Last Error Code */
    jsval     fncallback;     /* Function callback */
    JSObject  *NBSock_obj;    /* Socket instance */
    JSContext *NBSock_cx;     /* JS Context */
    jsint     interestedflags;/* Interested events */
}JSSOCKET_PRIVATE_DATA;


extern JSBool JSSocket_GetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
extern UBYTE* DebugSocketErrorCodeString(STATUS code);

extern STATUS JSNBSocketHandler(ULONG event, void *payload);
#endif /*END FEATURE_IP_SUPPORT*/
#endif /*jsSocket_h___*/

