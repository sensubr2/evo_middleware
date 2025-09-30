/*****************************************************************************
*  Copyright (c) 2008-2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  JavaScript Asynchronous(Non Blocking) Socket Support
*  File Name           :  jsnbsocimp.c
*  Author              :  Sujay Baliga
*  Originated          :  10th Oct 2008
*
*  Description         :  This file contains NonBlocking Socket related java script
*                         functions declarations, implementation and data structure.
*
******************************************************************************/

#include <string.h>
#include <stdarg.h>

/* Enabled for Socket Support */
#ifdef FEATURE_IP_SUPPORT

#include "brow_cfg.h"


/* JS includes */
#include "jsapi.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

/* Interface headers */
#include "frame.h"
#include "browser.h"

/* Socket Implementation Specific */
#include "api_soc.h"
#include "javascr.h"

/* Header files exclusive for sockets*/
#include "jssocket.h"
#include "api_soc.h"
#include "ucos.h"
#include "extsock.h"
#include "coresock.h"

/*
static char* checkflag(int flags)
{
    static char tmpstr[256]= "";
    memset(tmpstr, 0, sizeof(tmpstr));

    if (flags &  TM_CB_CONNECT_COMPLT ) { strcat((char *)tmpstr, " TM_CB_CONNECT_COMPLT,"); }
    if (flags &  TM_CB_ACCEPT ) { strcat((char *)tmpstr, " TM_CB_ACCEPT,");}
    if (flags &  TM_CB_RECV ) { strcat((char *)tmpstr, " TM_CB_RECV,");}
    if (flags &  TM_CB_RECV_OOB ) { strcat((char *)tmpstr, " TM_CB_RECV_OOB,");}
    if (flags &  TM_CB_SEND_COMPLT ) { strcat((char *)tmpstr, " TM_CB_SEND_COMPLT,");}
    if (flags &  TM_CB_REMOTE_CLOSE ){ strcat((char *)tmpstr, " TM_CB_REMOTE_CLOSE,");}
    if (flags &  TM_CB_SOCKET_ERROR ){ strcat((char *)tmpstr, " TM_CB_SOCKET_ERROR,");}
    if (flags &  TM_CB_RESET ) { strcat((char *)tmpstr, " TM_CB_RESET,");}
    if (flags &  TM_CB_CLOSE_COMPLT ) { strcat((char *)tmpstr, " TM_CB_CLOSE_COMPLT,");}
    if (flags &  TM_CB_WRITE_READY ) { strcat((char *)tmpstr, " TM_CB_WRITE_READY,");}

    return tmpstr;
}
*/

/**************  NBSock Link List *******************************************/
typedef struct _NSSOCK_LIST
{
    JSSOCKET_PRIVATE_DATA *prvdata;
    struct _NSSOCK_LIST *next;
}NSSOCK_LIST_NODE;

static NSSOCK_LIST_NODE *f_NBsocklist_Head = NULL;

static STATUS AddNBSocket(JSSOCKET_PRIVATE_DATA *pNBSockNodeItem );
static void   RemoveNBSocket(JSSOCKET_PRIVATE_DATA *pNBSockNodeItem );
static STATUS GetJSNBSocketObject(int iSockNum, JSSOCKET_PRIVATE_DATA** ppNBSock_pdata);
static USHORT GetJSNBSockLastError(JSObject *pSockobj);
static void   ReleaseSocket(JSSOCKET_PRIVATE_DATA *pNBSock_pdata);
static void   ResetSocketState(JSSOCKET_PRIVATE_DATA *pNBSock_pdata);
static STATUS CheckJSNBSocketObjectAvail(JSObject* pSockobj);
/****************************************************************************/

/*****************************************************************************

  Local Prototypes

  This breaks coding standard (draftC) 2.3.1 Layout of source files, but the
  data structures for Java script classes required these prototypes, so I've
  moved them up to here.

*******************************************************************************/

JSBool JSNBSocket_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);

static JSBool JSNBSocketConnect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNBSocketRead(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNBSocketWrite(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNBSocketClose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNBSocketConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNBSocketGetLastError(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void   JSNBSocketFinalizer(JSContext *cx, JSObject *obj);

/************************************************************************/
/*    Local Data                                                        */
/************************************************************************/

/* Static Methods*/
static JSFunctionSpec f_jsSocketStaticMethods[] = {
    {0}
};

/* Static Properties*/
static JSPropertySpec f_jsSocketStaticProperties[] = {
    {"STREAM_CLIENT",         JSSOCKET_TYPE_STREAM,             JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SUCCESS",               JSSOCKET_OPERATION_SUCCESS,       JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"CREATE_FAILURE",        JSSOCKET_CREATE_FAILURE,          JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"CONNECT_FAILURE",       JSSOCKET_CONNECT_FAILURE,         JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"RECEIVE_FAILURE",       JSSOCKET_RECEIVE_FAILURE,         JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SEND_FAILURE",          JSSOCKET_SEND_FAILURE,            JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"CLOSE_FAILURE",         JSSOCKET_CLOSE_FAILURE,           JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},


    {"NBSOCKET_CONNECTION_COMPLETED",   JSNBSOCKET_CONNECTION_COMPLETED,    JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_RECV",                   JSNBSOCKET_RECV,                    JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    /*{"NBSOCKET_RECV_OOB",             JSNBSOCKET_RECV_OOB,                JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_SEND_COMPLETED",         JSNBSOCKET_SEND_COMPLETED,          JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_REMOTE_CLOSE",           JSNBSOCKET_REMOTE_CLOSE,            JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_RESET",                  JSNBSOCKET_RESET,                   JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},*/
    {"NBSOCKET_SOCKET_ERROR",           JSNBSOCKET_SOCKET_ERROR,            JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_CLOSE_COMPLT",           JSNBSOCKET_CLOSE_COMPLT,            JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_WRITE_READY",            JSNBSOCKET_WRITE_READY,             JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"NBSOCKET_ALL",                    JSNBSOCKET_ALL,                     JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},

    {"SOCKET_ERROR_UNKNOWN",                  JSSOCKET_ERROR_UNKNOWN,               JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_STATUS_OK",                      JSSOCKET_STATUS_OK,                   JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_INVALID_PARAM",            JSSOCKET_ERROR_INVALID_PARAM,         JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_FEATURE_NOT_SUPPORTED",    JSSOCKET_ERROR_FEATURE_NOT_SUPPORTED, JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_OPERATION_FAILED",         JSSOCKET_ERROR_OPERATION_FAILED,      JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_NO_NETWORK_CONN",          JSSOCKET_ERROR_NO_NETWORK_CONN,       JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_OPERATION_TIMEOUT",        JSSOCKET_ERROR_OPERATION_TIMEOUT,     JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_UNKNOWN_HOST_ADDR",        JSSOCKET_ERROR_UNKNOWN_HOST_ADDR,     JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_PORT_NOT_AVALABLE",        JSSOCKET_ERROR_PORT_NOT_AVALABLE,     JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
/*    {"SOCKET_OPERATION_INPROGRESS",           JSSOCKET_OPERATION_INPROGRESS,        JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},*/
    {"SOCKET_ERROR_INVALID_OPERATION",        JSSOCKET_ERROR_INVALID_OPERATION,     JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_CONNECT",                  JSSOCKET_ERROR_CONNECT,               JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},
    {"SOCKET_ERROR_CONN_REFUSED",             JSSOCKET_ERROR_CONN_REFUSED,          JSPROP_PERMANENT | JSPROP_READONLY, JSNBSocket_GetStaticProperty, NULL},

    {0}
};

/* Instance properties */
static JSPropertySpec f_jsSocketInstanceProperties[] = {
    {"isConnected",          JSSOCKET_IS_CONNECTED,             JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"isClosed",             JSSOCKET_IS_CLOSED,                JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"isResolved",           JSSOCKET_IS_RESOLVED,              JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"port",                 JSSOCKET_GET_REMOTE_PORT,          JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"localPort",            JSSOCKET_GET_LOCAL_PORT,           JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"hostName",             JSSOCKET_GET_HOST_NAME,            JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"hostAddress",          JSSOCKET_GET_HOST_ADDRESS,         JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"availableLen",         JSSOCKET_GET_AVIL_LEN,             JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {"writeBufferLen",       JSSOCKET_GET_WRITE_BUFFER_LENGTH,  JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetInstanceProperty, NULL},
    {0}
};

/* Instance methods */
static JSFunctionSpec f_jsSocketInstanceMethods[] = {
    {"connect",         JSNBSocketConnect,            2, 0, 0},
    {"read",            JSNBSocketRead,               2, 0, 0},
    {"write",           JSNBSocketWrite,              2, 0, 0},
    {"close",           JSNBSocketClose,              0, 0, 0},
    {"getLastError",    JSNBSocketGetLastError,       0, 0, 0},
    {0}
};

/* Socket Class */
static JSClass f_NBSocket_class = {
    "NBSocket",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSNBSocketFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name : InitJSSocketClass
* Description   : Initializes the JS Socket object class
*
* Parameters    : JSContext *, JSObject *
*
* Returns       : Initialized class prototype
*
*****************************************************************************/
JSObject *InitJSNBSocketClass(JSContext *cx, JSObject *obj)
{
    JSObject *jsClass = NULL;

    jsClass = JS_InitClass(cx,
                           obj,
                           NULL,
                           &f_NBSocket_class,
                           JSNBSocketConstruct,            /* Constructor */
                           3,                            /* 3 arg for constructor */
                           f_jsSocketInstanceProperties, /* Instance properties */
                           f_jsSocketInstanceMethods,    /* Instance methods */
                           f_jsSocketStaticProperties,   /* Static properties */
                           f_jsSocketStaticMethods);     /* Static methods */

    return jsClass;
}

/*****************************************************************************
*
* Function Name : JSSocketConstruct
* Description   : Constructor for the JSNBSocket object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*           IN  : Socket.STREAM_CLIENT
*           OUT : Newly Created Socket Object
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
JSBool JSNBSocketConstruct(JSContext *cx, JSObject *obj, uintN argc,
                         jsval *argv, jsval *rval)
{
    JSBool                  jsbRetVal = JS_TRUE;
    JSSOCKET_PRIVATE_DATA   *pdata    = NULL;
    STATUS status                     = OK;

    if (JS_InstanceOf(cx, obj, &f_NBSocket_class, argv))
    {
        /* Allocate the Memory for the Sockets */
        pdata = JS_malloc(cx, sizeof(JSSOCKET_PRIVATE_DATA));

        if (pdata != NULL)
        {
			if ( (argc != 3)  ||            /* Check for a 3 integer argument */
                !JSVAL_IS_INT(argv[0])||   /* First argument must be of integer type */
                !JSVAL_IS_INT(argv[2])     /* Third argument must be of integer type */
               )
           {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;

#ifdef REPORT_WARNINGS
               Browser_ReportWarning("Socket Constructor initialization failed: Illegal Argument \n");
#endif
               return JS_FALSE;
           }

           if (JSSOCKET_STATUS_TYPE_STREAM != JSVAL_TO_INT(argv[0]))
           {
               pdata->lastError = SOCKET_ERROR_INVALID_PARAM;

#ifdef REPORT_WARNINGS
               Browser_ReportWarning("NBSocket Constructor initialization failed: Illegal Argument \n");
#endif
               return JS_FALSE;
           }

           /* Store the callback func pointer for further usage */
           pdata->fncallback = (jsval)argv[1];

           /* Store the interested flags */
           pdata->interestedflags = JSVAL_TO_INT(argv[2]);

           /* Initialize the private data */
           memset(pdata->hostName, 0, MAX_DOMAIN_NAME_LEN);
           pdata->isClosed      = FALSE;
           pdata->isConnected   = FALSE;
           pdata->isResolved    = FALSE;
           pdata->localPort     = (USHORT)-1;  /*If not Connected */
           pdata->remotePort    =  0;          /*If not Connected */
           pdata->socketID      =  0;
           pdata->address       =  0;
           pdata->rdTimeOut     =  0;

           /* Set Socket Created as true */
           pdata->isCreated = TRUE;

           /* Set Last Error flag as Success */
            pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

            /* Store the Socket object ref & context */
            pdata->NBSock_obj = obj;
            pdata->NBSock_cx = cx;

            /* Store all private data for this object */
            JS_SetPrivate(cx, obj, pdata);

            /* Add it to the list */
            status = AddNBSocket(pdata);
            if(status != OK)
            {
                JS_free(cx, pdata);
                pdata = NULL;
                jsbRetVal = JS_FALSE;
            }
            else
            {
                jsbRetVal = JS_TRUE;
            }


#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d, isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s , address: %d, isResolved: %d,  \
                                          localport: %d , remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(0));

#endif /* OUTPUT_DEBUG_INFO */

       }
       else
       {
           jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
           Browser_ReportWarning("Memory allocation failed: JSNBSocketConstruct - privateData\n");
#endif
       }

    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Socket Constructor initialization of instance failed: \n");
#endif
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSNBSocketConnect
* Description   : JS wrapper for Socket to connect it to server.
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : hostname   String
*                 port       USHORT port no
*
*            OUT:
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSNBSocketConnect(JSContext *cx, JSObject *obj, uintN argc,
                              jsval *argv, jsval *rval)
{

    JSBool jsbRetVal                = JS_TRUE;
    STATUS status                   = ERROR;

    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    /* Get the SocketID that is socket session */
    TAG    iSocketID                = NULL;
    UBYTE  *pHostName               = NULL;
    USHORT pHostNameLen             = 0;
    int    port                     = 0; /* 0 to 65535 Max supported */

    *rval = INT_TO_JSVAL(JSSOCKET_STATUS_CONNECT_ERROR);

    if (pdata != NULL)
    {
        if (argc!=2)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            goto ExitConnect;
        }

        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            goto ExitConnect;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            goto ExitConnect;
        }

        if (pdata->isConnected == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_ALREADY_CONNECTED;
            goto ExitConnect;
        }

        if (JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]))
        {
            pHostName = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

            pHostNameLen = strlen((char *)pHostName);

            if ( pHostNameLen > MAX_DOMAIN_NAME_LEN)
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                goto ExitConnect;
            }

            /*
             * Here Host name is saved in private data prior to Port validation, so that if resolved or
             * not or invalid port no. host name must be returned in Instance Property.
             */

            if( pHostName == NULL  || pHostNameLen == 0 )
            {
              /*If host name is null(Which is not possible) or Empty string then set host name as "localhost" */
                memcpy(pdata->hostName, "localhost", sizeof("localhost"));
            }
            else
            {
                memcpy(pdata->hostName, pHostName, pHostNameLen);
            }

            port    = JSVAL_TO_INT(argv[1]);

            pdata->localPort = (USHORT)port;

            if( port < 0 || port > MAX_USHORT_LEN)
            {
                pdata->lastError = JSSOCKET_STATUS_PORT_ILLEGAL;
                goto ExitConnect;
            }

            status = APINBSocket_Connect( &iSocketID, pdata->hostName,(USHORT)port,(ULONG)0, pdata->interestedflags);

            if ((status == OK) || (status == SOCKET_OPERATION_INPROGRESS))
            {
                jsbRetVal           = JS_TRUE;
                pdata->socketID     = (ULONG)iSocketID;
                pdata->lastError    = JSSOCKET_STATUS_OPERATION_SUCCESS;

                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_OPERATION_SUCCESS);
            }
            else
            {
                pdata->lastError = status;
            }

        }
        else
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
        }

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d, isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s , address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

ExitConnect:
        /* If the socket is closed & removed from the list, it needs to be added again so that getlasterror returns back the proper value */
        if (pdata->isClosed == TRUE)
        {
            if(CheckJSNBSocketObjectAvail(obj) != OK)
            {
                AddNBSocket(pdata);
            }
        }
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSNBSocketRead
* Description   : Read from Socket data
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : rdLength max length to read
*            OUT: String data
*                 NULL            if Error
*                 NULL            if no data to read
*                 String          data
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/

static JSBool JSNBSocketRead(JSContext *cx, JSObject *obj, uintN argc,
                           jsval *argv, jsval *rval)
{

    JSBool jsbRetVal                = JS_TRUE;
    /* API error status return code */
    STATUS status                   = ERROR;

    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    /* Input length to read from Socket 0 to 65534 Max */
    int rdLength                   = 0;
    LONG bytesRead                  = 0;
    UBYTE *pReadBuff                = NULL;

    /* If Error */
    *rval =  JSVAL_NULL;

    if (pdata != NULL)
    {
        if (argc!=1)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            goto ExitRead;
        }

        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            goto ExitRead;
        }

        if (pdata->isConnected == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CONNECT_ERROR;
            goto ExitRead;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            goto ExitRead;
        }

        if (JSVAL_IS_INT(argv[0]))
        {
            rdLength    = JSVAL_TO_INT(argv[0]);

            if (rdLength <= 0 || rdLength >= MAX_USHORT_LEN)
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                goto ExitRead;
            }

            pReadBuff= JS_malloc(cx, (size_t)rdLength+1);

            if (pReadBuff == NULL)
            {
                pdata->lastError = SOCKET_NO_MEMORY;
                goto ExitRead;
            }

            memset(pReadBuff, 0,(size_t)rdLength+1);

            status = APISocket_ReadBuff((TAG)pdata->socketID, pReadBuff,
                                        (USHORT)rdLength, &bytesRead);

            if (status == OK)
            {
                jsbRetVal = JS_TRUE;
                pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

                if(bytesRead <= 0)
                {
                    /* End of data */
                    *rval = JSVAL_NULL;
                }
                else
                {
                    /* Force a terminator since we can't be sure what is coming from Network */
                    pReadBuff[bytesRead] = '\0';
                    *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)pReadBuff));
                }
            }
            else
            {
                pdata->lastError = status;

            }

            JS_free(cx, pReadBuff);

         }
         else
         {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
         }

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Read: SocketID: %d, isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s , address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

ExitRead:
        /* If the socket is closed & removed from the list, it needs to be added again so that getlasterror returns back the proper value */
        if (pdata->isClosed == TRUE)
        {
            if(CheckJSNBSocketObjectAvail(obj) != OK)
            {
                AddNBSocket(pdata);
            }
        }
    }

   return jsbRetVal;
}


/*****************************************************************************
*
* Function Name : JSSocketWrite
* Description   : Write to Socket
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : Writebuff
*                 Length
*            OUT: status
*
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/

static JSBool JSNBSocketWrite(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal                = JS_TRUE;
    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);
    STATUS status                   = ERROR;
    UBYTE *pWriteBuff               = NULL;
    jsint   writeLen                = 0;  /* Max length supported 65534 */
    LONG bytesWritten               = 0;

    *rval = INT_TO_JSVAL(JSSOCKET_STATUS_SEND_ERROR);

    if (pdata != NULL)
    {
        if (argc!=2)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            goto ExitWrite;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            goto ExitWrite;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            goto ExitWrite;
        }

        if (pdata->isConnected == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CONNECT_ERROR;
            goto ExitWrite;
        }

        if (JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]))
        {

            pWriteBuff = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

            if(pWriteBuff == NULL)
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                goto ExitWrite;
            }

            writeLen  = JSVAL_TO_INT(argv[1]);

            if(writeLen <= 0 || writeLen >= MAX_USHORT_LEN )
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                goto ExitWrite;
            }

            /* Check the string limit */
            if (strlen((char *)pWriteBuff) < (size_t)writeLen )
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                goto ExitWrite;
            }
           
            status = APISocket_WriteBuff((TAG)pdata->socketID, pWriteBuff,
                                         (USHORT)writeLen, &bytesWritten);

            /* CoreDebug(" BytesWritten %d ", bytesWritten); */

            if (status == OK)
            {
                jsbRetVal        = JS_TRUE;
                pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;
                *rval            = INT_TO_JSVAL(JSSOCKET_STATUS_OPERATION_SUCCESS);
            }
            else
            {
                pdata->lastError = status;

            }

        }
        else
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
        }

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Write: SocketID: %d, isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s , address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

ExitWrite:
        /* If the socket is closed & removed from the list, it needs to be added again so that getlasterror returns back the proper value */
        if (pdata->isClosed == TRUE)
        {
            if(CheckJSNBSocketObjectAvail(obj) != OK)
            {
                AddNBSocket(pdata);
            }
        }
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSNBSocketClose
* Description   : Close the open socket. further can't be used.
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : None
*
*            OUT: status
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSNBSocketClose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal                = JS_TRUE;
    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    /* API error status return code */
    STATUS status                   = ERROR;

    *rval = INT_TO_JSVAL(JSSOCKET_STATUS_CLOSE_ERROR);

    if (pdata != NULL)
    {
        if (argc!=0)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            goto ExitClose;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            goto ExitClose;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            goto ExitClose;
        }

        status = APINBSocket_Close((TAG)pdata->socketID, FALSE);

        if (status == OK)
        {
            jsbRetVal        = JS_TRUE;

            /*  Just update the closed state.
            *   Rest of cleanup to be done upon receiving CLOSE_COMPLETED
            */
            pdata->isClosed  = TRUE;
            pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

            *rval = INT_TO_JSVAL(JSSOCKET_STATUS_OPERATION_SUCCESS);
        }
        else
        {
            pdata->lastError = status;
        }

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Close: SocketID: %d, isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s , address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

ExitClose:
        /* If the socket is closed & removed from the list, it needs to be added again so that getlasterror returns back the proper value */
        if (pdata->isClosed == TRUE)
        {
            if(CheckJSNBSocketObjectAvail(obj) != OK)
            {
                AddNBSocket(pdata);
            }
        }
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSNBSocketFinalizer
* Description   : Finalize for the JS TCP Client Socket object
*
* Parameters    : JSContext *, JSObject *
* Changes       : free the privated data associated with the Object.
* Returns       : void
*
*****************************************************************************/
static void JSNBSocketFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSSOCKET_PRIVATE_DATA *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        if (!pdata->isClosed)
        {
            APISocket_Close((TAG)pdata->socketID, FALSE);
        }

        RemoveNBSocket(pdata);
        JS_SetPrivate(cx, obj, NULL);
        JS_free(cx, pdata);
        pdata = NULL;
    }
}


/*****************************************************************************
*
* Function Name : JSNBSocketGetLastError
* Description   : Get the last error associated to the socket.
*
* Parameters    : JSContext *, JSObject *, uintN , jsval *, jsval *
*            IN : None
*
*            OUT: status
* Returns       : JSBool if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSNBSocketGetLastError(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal                = JS_FALSE;
    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);
    UBYTE  *errMsg                  = NULL;

    *rval =  STRING_TO_JSVAL(JS_NewStringCopyZ(cx, "Socket:Error No Memory"));

    if (pdata != NULL)
    {
        if (argc!=0)
        {
            *rval =  STRING_TO_JSVAL(JS_NewStringCopyZ(cx, "GetLastError : Invalid parameter"));
            return jsbRetVal;
        }
        else
        {
            USHORT usRetErrcode ;
            jsbRetVal = JS_TRUE;
            usRetErrcode = GetJSNBSockLastError(obj);
            errMsg    = DebugSocketErrorCodeString(usRetErrcode);
            *rval     = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)errMsg));
        }
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSNBSocket_GetStaticProperty
* Description   : Gets a static property of the JS NBSocket object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
*            IN : Int value
*
*            OUT: Respective JS Mapped int value
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
JSBool JSNBSocket_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSSOCKET_OPERATION_SUCCESS:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_OPERATION_SUCCESS);
                break;

            case JSSOCKET_TYPE_STREAM:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_TYPE_STREAM);
                break;

            case JSSOCKET_CREATE_FAILURE:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_CREATE_ERROR);
                break;

            case JSSOCKET_CONNECT_FAILURE:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_CONNECT_ERROR);
                break;

            case JSSOCKET_RECEIVE_FAILURE:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_RECEIVE_ERROR);
                break;

            case JSSOCKET_SEND_FAILURE:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_SEND_ERROR);
                break;

            case JSSOCKET_CLOSE_FAILURE:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_CLOSE_ERROR);
                break;

            case JSSOCKET_SET_TIMEOUT_FAILURE:
                *rval = INT_TO_JSVAL(JSSOCKET_STATUS_SET_TIMEOUT_ERROR);
                break;

            case JSNBSOCKET_CONNECTION_COMPLETED:
                *rval = INT_TO_JSVAL(NBSOCKET_CONNECTION_COMPLETED);
                break;

            case JSNBSOCKET_RECV:
                *rval = INT_TO_JSVAL(NBSOCKET_RECV);
                break;
/*
            case JSNBSOCKET_SEND_COMPLETED:
                *rval = INT_TO_JSVAL(NBSOCKET_SEND_COMPLETED);
                break;

            case JSNBSOCKET_REMOTE_CLOSE:
                *rval = INT_TO_JSVAL(NBSOCKET_REMOTE_CLOSE);
                break;

            case JSNBSOCKET_RESET:
                *rval = INT_TO_JSVAL(NBSOCKET_RESET);
                break;
*/
            case JSNBSOCKET_SOCKET_ERROR:
                *rval = INT_TO_JSVAL(NBSOCKET_SOCKET_ERROR);
                break;

            case JSNBSOCKET_CLOSE_COMPLT:
                *rval = INT_TO_JSVAL(NBSOCKET_CLOSE_COMPLT);
                break;

            case JSNBSOCKET_WRITE_READY:
                *rval = INT_TO_JSVAL(NBSOCKET_WRITE_READY);
                break;

            case JSNBSOCKET_ALL:
                *rval = INT_TO_JSVAL(NBSOCKET_ALL);
                break;

/* Error Codes */
            case JSSOCKET_ERROR_UNKNOWN:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_UNKNOWN);
                break;

            case JSSOCKET_ERROR_INVALID_PARAM:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_INVALID_PARAM);
                break;

            case JSSOCKET_ERROR_FEATURE_NOT_SUPPORTED:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_FEATURE_NOT_SUPPORTED);
                break;

            case JSSOCKET_ERROR_OPERATION_FAILED:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_OPERATION_FAILED);
                break;

            case JSSOCKET_ERROR_NO_NETWORK_CONN:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_NO_NETWORK_CONN);
                break;

            case JSSOCKET_ERROR_OPERATION_TIMEOUT:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_OPERATION_TIMEOUT);
                break;

            case JSSOCKET_ERROR_UNKNOWN_HOST_ADDR:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_UNKNOWN_HOST_ADDR);
                break;

            case JSSOCKET_ERROR_PORT_NOT_AVALABLE:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_PORT_NOT_AVALABLE);
                break;

            case JSSOCKET_OPERATION_INPROGRESS:
                *rval = INT_TO_JSVAL(SOCKET_OPERATION_INPROGRESS);
                break;

            case JSSOCKET_ERROR_INVALID_OPERATION:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_INVALID_OPERATION);
                break;

            case JSSOCKET_ERROR_CONNECT:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_CONNECT);
                break;

            case JSSOCKET_ERROR_CONN_REFUSED:
                *rval = INT_TO_JSVAL(SOCKET_ERROR_CONN_REFUSED);
                break;

            case JSSOCKET_STATUS_OK:
                *rval = INT_TO_JSVAL(SOCKET_STATUS_OK);
                break;

            /* Undefined Value */
            default:
                *rval = JSVAL_VOID;
                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JsNBSocketHandler
* Description   : Handler for Asynchronous socket related events
*
* Parameters    : ULONG event, void *payload
*            IN : Event
*                 payload
*
*            OUT: status
* Returns       :
*
*****************************************************************************/
STATUS JSNBSocketHandler(ULONG event, void *payload)
{
    PL_SOCKET_NOTIFY *pPayloadcontent    = (PL_SOCKET_NOTIFY *)payload;
    JSSOCKET_PRIVATE_DATA *pNBSock_pdata = NULL;
    USHORT usErrCode                     = 0;
    jsval argv[3]= {0}, rval = 0;

    /*CoreDebug("HT/JS: JSNBSocketHandler got an event: socket %d, Flag %d:%s, err code %d \n",
                pPayloadcontent->s,
                pPayloadcontent->event_flags,
                checkflag(pPayloadcontent->event_flags),
                pPayloadcontent->errcode
            );*/

    /* Get the Socket's Private data */
    GetJSNBSocketObject(pPayloadcontent->s, &pNBSock_pdata );
    if(pNBSock_pdata != NULL)
    {
        argv[0] = OBJECT_TO_JSVAL(pNBSock_pdata->NBSock_obj);
        argv[1] = INT_TO_JSVAL(pPayloadcontent->event_flags);

        usErrCode = APISocket_ConvertStatusToSocketErrorCode((USHORT)pPayloadcontent->errcode);
        argv[2]   = INT_TO_JSVAL(usErrCode);
        pNBSock_pdata->lastError = usErrCode;

        /* On close completion, release the socket resources */
        if( pPayloadcontent->event_flags & TM_CB_CLOSE_COMPLT)
        {
           CallJSFunctionValue(NULL, g_JavascriptContext, pNBSock_pdata->NBSock_obj, pNBSock_pdata->fncallback, 3, argv, &rval);
           ReleaseSocket(pNBSock_pdata);
           return JS_TRUE;
        }

        /* Avoid spurious callbacks when the socket is closed! */
        if(pNBSock_pdata->isClosed)
        {
            return JS_TRUE;
        }

        /* On connection completion, update the socket status as connected */
        if(pPayloadcontent->event_flags & TM_CB_CONNECT_COMPLT)
        {
            pNBSock_pdata->isConnected = TRUE;
        }

        /* Avoid multiple RECVs */
        if(pPayloadcontent->event_flags & TM_CB_RECV)
        {
            ULONG DataAvailable = 0;
            int EventFlags = 0;
            STATUS status;

            status = APISocket_ReadAvailable((TAG)pNBSock_pdata->socketID, &DataAvailable);
            if(status == OK)
            {
                if(DataAvailable == 0)
                {
                    /* CoreDebug(" MUTLIPLE RECVs BLOCKED "); */

                    EventFlags  = (pPayloadcontent->event_flags);
                    EventFlags &= ~(TM_CB_RECV);
                    argv[1]     = INT_TO_JSVAL(EventFlags);

                    if(EventFlags == 0)
                    {
                        return JS_TRUE;
                    }
                }
            }
        }

        CallJSFunctionValue(NULL, g_JavascriptContext, pNBSock_pdata->NBSock_obj, pNBSock_pdata->fncallback, 3, argv, &rval);
        return JS_TRUE;
    }
    else
    {
        return JS_TRUE;
    }
}


/*****************************************************************************
*
* Function Name : ResetSocketState
* Description   : Reset the socket states.
*
* Parameters    : JSSOCKET_PRIVATE_DATA *
*            IN : Pointer to socket private datastructure.
*
*
*            OUT: void
* Returns       : void
*
*****************************************************************************/
void ResetSocketState(JSSOCKET_PRIVATE_DATA *pNBSock_pdata)
{

    pNBSock_pdata->isClosed  = TRUE;
    pNBSock_pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

    pNBSock_pdata->isCreated     = FALSE;
    pNBSock_pdata->isConnected   = FALSE;
    pNBSock_pdata->isResolved    = FALSE;
    pNBSock_pdata->localPort     = (USHORT)-1;
    pNBSock_pdata->remotePort    =  0;
    pNBSock_pdata->socketID      =  0;
    pNBSock_pdata->address       =  0;
    pNBSock_pdata->rdTimeOut     =  0;
/*    pNBSock_pdata->NBSock_obj    = NULL;
    pNBSock_pdata->NBSock_cx     = NULL;*/
    pNBSock_pdata->fncallback    = INT_TO_JSVAL(0);

}

/*****************************************************************************
*
* Function Name : ReleaseSocket
* Description   : Releases the resources related to socket.
*
* Parameters    : JSSOCKET_PRIVATE_DATA *
*            IN : Pointer to socket private datastructure.
*
*
*            OUT: void
* Returns       : void
*
*****************************************************************************/
void ReleaseSocket(JSSOCKET_PRIVATE_DATA *pNBSock_pdata)
{
    /* Free it from iengine list */
    APINBSocket_Release((TAG)pNBSock_pdata->socketID);

    /* Free it from Browser list */
    RemoveNBSocket(pNBSock_pdata);

    /* Reset the states */
    ResetSocketState(pNBSock_pdata);

    JS_SetPrivate(pNBSock_pdata->NBSock_cx, pNBSock_pdata->NBSock_obj, pNBSock_pdata);
    
}

/*****************************************************************************
*
* Function Name : AddNBSocket
* Description   : Adds the socket related datanode to the list.
*
* Parameters    : JSSOCKET_PRIVATE_DATA *
*            IN : Pointer to socket private datastructure.
*            OUT: none
*
* Returns       : STATUS
*
*****************************************************************************/
static STATUS AddNBSocket(JSSOCKET_PRIVATE_DATA *pNBSockNodeItem )
{
    /* Adds the SocketID in the linked list. */

    STATUS          status = SOCKET_NO_MEMORY;
    NSSOCK_LIST_NODE  *socket_info = NULL;

    socket_info = (NSSOCK_LIST_NODE *)BROWSER_malloc(sizeof(NSSOCK_LIST_NODE));

    if((pNBSockNodeItem != NULL) && (socket_info != NULL))
    {
        status = OK;
        socket_info->prvdata = pNBSockNodeItem;

        if(f_NBsocklist_Head == NULL)
        {
            /* first node */
            f_NBsocklist_Head = socket_info;
            socket_info->next = NULL;
        }
        else
        {
            socket_info->next = f_NBsocklist_Head;
            f_NBsocklist_Head = socket_info;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : RemoveNBSocket
* Description   : Deletes the socket related datanode from the list.
*
* Parameters    : JSSOCKET_PRIVATE_DATA *
*            IN : Pointer to socket private datastructure.
*            OUT: none
*
* Returns       : void
*
*****************************************************************************/
static void RemoveNBSocket(JSSOCKET_PRIVATE_DATA *pNBSockNodeItem )
{
    /* removes the socket object from the linked list. */
    NSSOCK_LIST_NODE *temp_socket_info = NULL, *prev_socket_info = NULL;

    if( (pNBSockNodeItem != NULL) && (f_NBsocklist_Head != NULL))
    {
        if (f_NBsocklist_Head->prvdata == pNBSockNodeItem)
        {
            /* if first socket object to be deleted*/
            temp_socket_info = f_NBsocklist_Head->next;
            BROWSER_free(f_NBsocklist_Head);
            f_NBsocklist_Head = temp_socket_info;
        }
        else
        {
			prev_socket_info = f_NBsocklist_Head;
            temp_socket_info = f_NBsocklist_Head->next;
            while (temp_socket_info != NULL)
            {
                if(temp_socket_info->prvdata == pNBSockNodeItem)
                {
                    prev_socket_info->next = temp_socket_info->next;
                    BROWSER_free((void*)temp_socket_info);
                    break;
                }
                prev_socket_info = temp_socket_info;
                temp_socket_info = temp_socket_info->next;
            }
        }
    }
}


/*****************************************************************************
*
* Function Name : GetJSNBSocketObject
* Description   : Deletes the socket related datanode from the list.
*
* Parameters    : ULONG , JSSOCKET_PRIVATE_DATA**
*            IN : Socket number
*            OUT: Socket private data
*
* Returns       : STATUS
*
*****************************************************************************/
static STATUS GetJSNBSocketObject(int iSockNum, JSSOCKET_PRIVATE_DATA** ppNBSock_pdata)
{
    NSSOCK_LIST_NODE *pSockIDNode = f_NBsocklist_Head;
    int found = 0;

    /* Find the linked list entry that relates to this Socket */
    while (pSockIDNode != NULL)
    {
        /* Check only for the sockets which are in connected state */
        if(((SOCKET_SESSION_INFO *)pSockIDNode->prvdata->socketID) != 0)
        {
            if ( ((SOCKET_SESSION_INFO *)pSockIDNode->prvdata->socketID)->sock_num == iSockNum)
            {
                found = 1 ;
                break;  /* from while */
            }
        }
        pSockIDNode = pSockIDNode->next;
    }

    if(found)
    {
        *ppNBSock_pdata = pSockIDNode->prvdata;
        return OK;
    }
    else
    {
        *ppNBSock_pdata = NULL;
        return ERROR;
    }
}

/*****************************************************************************
*
* Function Name : CheckJSNBSocketObjectAvail
* Description   : Checks if the Object is available in the NBSock list
*
* Parameters    : JSObject *
*            IN : Socket Object
*
* Returns       : STATUS
*
*****************************************************************************/
static STATUS CheckJSNBSocketObjectAvail(JSObject* pSockobj)
{
    NSSOCK_LIST_NODE *pSockIDNode = f_NBsocklist_Head;
    int found = 0;

    /* Find the linked list entry that relates to this file */
    while (pSockIDNode != NULL)
    {
        if (pSockIDNode->prvdata->NBSock_obj == pSockobj)
        {
            found = 1 ;
            break;  /* from while */
        }
        pSockIDNode = pSockIDNode->next;
    }

    if(found)
    {
        return OK;
    }
    else
    {
        return ERROR;
    }
}
/*****************************************************************************
*
* Function Name : GetJSNBSockLastError
* Description   : Deletes the socket related datanode from the list.
*
* Parameters    : ULONG , JSSOCKET_PRIVATE_DATA**
*            IN : Socket number
*            OUT: Socket private data
*
* Returns       : USHORT
*
*****************************************************************************/
static USHORT GetJSNBSockLastError(JSObject *pSockobj)
{
    NSSOCK_LIST_NODE *pSockIDNode = f_NBsocklist_Head;
    int found = 0;

    /* Find the linked list entry that relates to this file */
    while (pSockIDNode != NULL)
    {
        if (pSockIDNode->prvdata->NBSock_obj == pSockobj)
        {
            found = 1 ;
            break;  /* from while */
        }
        pSockIDNode = pSockIDNode->next;
    }

    if(found)
    {
        return pSockIDNode->prvdata->lastError;
    }
    else
    {
        return 0;
    }
}

#else /* FEATURE_IP_SUPPORT */

/* Keep the build machine happy */
#include <string.h>

#endif /* FEATURE_IP_SUPPORT*/


