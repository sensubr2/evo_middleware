/*****************************************************************************
*  Copyright (c) 2002-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine (Browser)
*  Task/Module Name    :  JavaScript Socket Support
*  File Name           :  jsSocImp.c
*  Author              :  Amit Sharma
*  Originated          :  27th Oct 2006
*
*  Description         :  This file contains Socket related java script
*                         functions declerations and data structure.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   amits  $$Date:   Feb 08 2007 12:34:46  $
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
#include "jssocket.h"

/*****************************************************************************

  Local Prototypes

  This breaks coding standard (draftC) 2.3.1 Layout of source files, but the
  data structures for Java script classes required these prototypes, so I've
  moved them up to here.

*******************************************************************************/
JSBool JSSocket_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);
static JSBool JSSocketConnect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketRead(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketWrite(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketClose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketGetLastError(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketSetSoTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSSocketGetSoTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void   JSSocketFinalizer(JSContext *cx, JSObject *obj);

/************************************************************************/
/*    Local Data                                                        */
/************************************************************************/


/* Static Methods*/
static JSFunctionSpec f_jsSocketStaticMethods[] = {
    {0}
};

/* Static Properties*/
static JSPropertySpec f_jsSocketStaticProperties[] = {
    {"STREAM_CLIENT",                   JSSOCKET_STATUS_TYPE_STREAM,               JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"SUCCESS",                         JSSOCKET_OPERATION_SUCCESS,         JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"CREATE_FAILURE",                  JSSOCKET_CREATE_FAILURE,            JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"CONNECT_FAILURE",                 JSSOCKET_CONNECT_FAILURE,           JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"RECEIVE_FAILURE",                 JSSOCKET_RECEIVE_FAILURE,           JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"SEND_FAILURE",                    JSSOCKET_SEND_FAILURE,              JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"CLOSE_FAILURE",                   JSSOCKET_CLOSE_FAILURE,             JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
    {"SET_TIMEOUT_FAILURE",             JSSOCKET_SET_TIMEOUT_FAILURE,       JSPROP_PERMANENT | JSPROP_READONLY, JSSocket_GetStaticProperty, NULL},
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
    {"connect",         JSSocketConnect,            3, 0, 0},
    {"read",            JSSocketRead,               2, 0, 0},
    {"write",           JSSocketWrite,              2, 0, 0},
    {"close",           JSSocketClose,              0, 0, 0},
    {"getLastError",    JSSocketGetLastError,       0, 0, 0},
    {"setSoTimeout",    JSSocketSetSoTimeout,       1, 0, 0},
    {"getSoTimeout",    JSSocketGetSoTimeout,       0, 0, 0},
    {0}
};

/* Socket Class */
static JSClass f_Socket_class = {
    "Socket",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSSocketFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name : InitJSSocketClass
* Description   : Initializes the JS Socket object class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : Initialized class prototype
*
*****************************************************************************/
JSObject *InitJSSocketClass(JSContext *cx, JSObject *obj)
{
    JSObject *jsClass = NULL;

    jsClass = JS_InitClass(cx,
                           obj,
                           NULL,
                           &f_Socket_class,
                           JSSocketConstruct,            /* Constructor */
                           1,                            /* 1 arg for constructor */
                           f_jsSocketInstanceProperties, /* Instance properties */
                           f_jsSocketInstanceMethods,    /* Instance methods */
                           f_jsSocketStaticProperties,   /* Static properties */
                           f_jsSocketStaticMethods);     /* Static methods */

    return jsClass;
}

/*****************************************************************************
*
* Function Name : JSSocketConstruct
* Description   : Constructor for the JSSocket object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*           IN  : Socket.STREAM_CLIENT
*           OUT : Newly Created Socket Object
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
JSBool JSSocketConstruct(JSContext *cx, JSObject *obj, uintN argc,
                         jsval *argv, jsval *rval)
{
    JSBool                  jsbRetVal = JS_TRUE;
    JSSOCKET_PRIVATE_DATA   *pdata    = NULL;

    if (JS_InstanceOf(cx, obj, &f_Socket_class, argv))
    {

        /* Allocate the Memory for the Sockets */
        pdata = JS_malloc(cx, sizeof(JSSOCKET_PRIVATE_DATA));


        if (pdata != NULL)
        {
           /* Check for a single integer argument */
           if ((argc != 1) || !JSVAL_IS_INT(argv[0]))
           {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;

#ifdef REPORT_WARNINGS
               Browser_ReportWarning("Socket Constructor initialization failed: Illegal Argument \n");
#endif
               return jsbRetVal;

           }

           if (JSSOCKET_STATUS_TYPE_STREAM != JSVAL_TO_INT(argv[0]))
           {
               pdata->lastError = SOCKET_ERROR_INVALID_PARAM;

#ifdef REPORT_WARNINGS
               Browser_ReportWarning("Socket Constructor initialization failed: Illegal Argument \n");
#endif
               return jsbRetVal;

           }

           /* Initialize the private data */
           memset(pdata->hostName,0,MAX_DOMAIN_NAME_LEN);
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

           /* Store all private data for this object */
           JS_SetPrivate(cx, obj, pdata);

           jsbRetVal = JS_TRUE;

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d,isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s ,address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(0));

#endif /* OUTPUT_DEBUG_INFO */

       }
       else
       {
#ifdef REPORT_WARNINGS
           Browser_ReportWarning("Memory allocation failed: JSSocketConstruct - privateData\n");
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
* Function Name : JSSocketConnect
* Description   : JS wrapper for Socket to connect it to server.
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : hostname   String
*                 port       USHORT port no
*                 timeOut    USHORT timeout value
*            OUT:
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSSocketConnect(JSContext *cx, JSObject *obj, uintN argc,
                              jsval *argv, jsval *rval)
{

    JSBool jsbRetVal                = JS_TRUE;
    /* API error status return code */
    STATUS status                   = ERROR;

    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    /* Get the SocketID that is socket session */
    TAG    iSocketID                = NULL;
    UBYTE  *pHostName               = NULL;
    USHORT pHostLen                 = 0;
    jsint   port                    = 0; /* 0 to 65535 Max supported */
    jsint  timeOut                  = 0; /* 0 to 2,147,483,647 Max supported */

    *rval = INT_TO_JSVAL(JSSOCKET_STATUS_CONNECT_ERROR);

    if (pdata != NULL)
    {
        if (argc!=3)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            return jsbRetVal;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            return jsbRetVal;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            return jsbRetVal;
        }

        if (pdata->isConnected == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_ALREADY_CONNECTED;
            return jsbRetVal;
        }

        if (JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1])
            && JSVAL_IS_INT(argv[2]))
        {
            pHostName = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

            pHostLen = strlen((char *)pHostName);

            if ( pHostLen > MAX_DOMAIN_NAME_LEN)
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                return jsbRetVal;
            }

            /*
             * Here Host name is saved in private data prior to Port validation, so that if resolved or
             * not or invalid port no. or invalid time out host name must be returned in Instance
             * Property.
             */

            if( pHostName == NULL  || pHostLen == 0 )
            {
              /*If host name is null(Which is not possible) or Empty string then set host name as "localhost" */
                memcpy(pdata->hostName,"localhost",strlen("localhost")+1);
            }
            else
            {
                memcpy(pdata->hostName, pHostName,MAX_DOMAIN_NAME_LEN);
            }

            port    = JSVAL_TO_INT(argv[1]);;
            timeOut = JSVAL_TO_INT(argv[2]);

            if( port < 0 || port > MAX_USHORT_LEN)
            {
                pdata->lastError = JSSOCKET_STATUS_PORT_ILLEGAL;
                return jsbRetVal;
            }

            if(timeOut < 0 || timeOut > MAX_LONG_LEN)
            {
                pdata->lastError = JSSOCKET_STATUS_TIMEOUT_ILLEGAL;
                return jsbRetVal;
            }

            status = APISocket_Connect( &iSocketID, pdata->hostName,(USHORT)port,(LONG)timeOut);

            if (status == OK)
            {
                jsbRetVal           = JS_TRUE;
                pdata->socketID     = (ULONG)iSocketID;
                pdata->isConnected  = TRUE;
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

    }
#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d,isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s ,address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSSocketRead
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

static JSBool JSSocketRead(JSContext *cx, JSObject *obj, uintN argc,
                           jsval *argv, jsval *rval)
{

    JSBool jsbRetVal                = JS_TRUE;
    /* API error status return code */
    STATUS status                   = ERROR;

    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    /* Input length to read from Socket 0 to 65534 Max */
    jsint    rdLength                   = 0;
    LONG bytesRead                  = 0;
    UBYTE *pReadBuff                = NULL;

    /* If Error */
    *rval =  JSVAL_NULL;

    if (pdata != NULL)
    {
        if (argc!=1)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            return jsbRetVal;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            return jsbRetVal;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            return jsbRetVal;
        }

        if (pdata->isConnected == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CONNECT_ERROR;
            return jsbRetVal;
        }

        if (JSVAL_IS_INT(argv[0]))
        {
            rdLength    = JSVAL_TO_INT(argv[0]);

            if (rdLength <= 0 || rdLength >= MAX_USHORT_LEN)
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                return jsbRetVal;
            }

            pReadBuff= JS_malloc(cx, (size_t)rdLength+1);

            if (pReadBuff == NULL)
            {
                pdata->lastError = SOCKET_NO_MEMORY;
                return jsbRetVal;
            }

            memset(pReadBuff,0,(size_t)rdLength+1);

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
                    /* Force a terminator since we can't be sure what is coming back Network */
                    pReadBuff[bytesRead] = '\0';
                    *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx,(char *)pReadBuff));
                }
            }
            else
            {
                pdata->lastError = status;

            }
            /* lose the temp buffer */
            JS_free(cx, pReadBuff);
         }
         else
         {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
         }

    }
#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d,isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s ,address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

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

static JSBool JSSocketWrite(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal                = JS_TRUE;
    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);
    /* API error status return code */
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
            return jsbRetVal;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            return jsbRetVal;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            return jsbRetVal;
        }

        if (pdata->isConnected == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CONNECT_ERROR;
            return jsbRetVal;
        }

        if (JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]))
        {

            pWriteBuff = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

            if(pWriteBuff == NULL)
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                return jsbRetVal;
            }

            writeLen  = JSVAL_TO_INT(argv[1]);

            if(writeLen <= 0 || writeLen >= MAX_USHORT_LEN )
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                return jsbRetVal;
            }
            /* Check the string limit */
            if (strlen((char *)pWriteBuff) < (size_t)writeLen )
            {
                pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
                return jsbRetVal;
            }

            status = APISocket_WriteBuff((TAG)pdata->socketID,pWriteBuff,
                                         (USHORT)writeLen, &bytesWritten);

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

    }

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d,isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s ,address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */


    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSSocketClose
* Description   : Close the open socket. further can't be used.
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : None
*
*            OUT: status
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSSocketClose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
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
            return jsbRetVal;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            return jsbRetVal;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            return jsbRetVal;
        }

        status = APISocket_Close((TAG)pdata->socketID, FALSE);

        if (status == OK)
        {
            jsbRetVal        = JS_TRUE;
            pdata->isClosed  = TRUE;
            pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

            /*
             * Reset all the states except host name as after close() also
             * the Socket Instance Properties retains its Values(Same as Java Socket).
             */
            pdata->isCreated     = FALSE;
            pdata->isConnected   = FALSE;
            pdata->isResolved    = FALSE;
            pdata->localPort     = (USHORT)-1;  /*If not Connected */
            pdata->remotePort    =  0;          /*If not Connected */
            pdata->socketID      =  0;
            pdata->address       =  0;
            pdata->rdTimeOut     =  0;

            *rval = INT_TO_JSVAL(JSSOCKET_STATUS_OPERATION_SUCCESS);

        }
        else
        {
            pdata->lastError = status;

        }

    }

#ifdef OUTPUT_DEBUG_INFO
                  DEBUG_OutputDebugString("Constructor: SocketID: %d,isCreated: %d, isConnected: %d,\
                                          isClosed: %d, Hostname: %s ,address: %d,isResolved: %d,  \
                                          localport: %d ,remotePort: %d, status: %s", \
                                          pdata->socketID, pdata->isCreated, pdata->isConnected,
                                          pdata->isClosed, pdata->hostName, pdata->address,
                                          pdata->isResolved, pdata->localPort, pdata->remotePort,
                                          DebugSocketErrorCodeString(status));

#endif /* OUTPUT_DEBUG_INFO */

    return jsbRetVal;
}

/*****************************************************************************
* Function Name : JSSocketGetLastError
* Description   : This function returns Last operation's error message
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : None
*
*            OUT: respective error message (String)
*
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSSocketGetLastError(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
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
        /*
         * Here we are not checking (pdata->lastError != JSSOCKET_STATUS_OPERATION_SUCCESS)
         * If last operation is Successful this function returns "SOCKET_STATUS_OK".
         */

        else
        {
            jsbRetVal = JS_TRUE;

            errMsg    = DebugSocketErrorCodeString( pdata->lastError);

            *rval     = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)errMsg));
        }

    }

    return jsbRetVal;
}

/*****************************************************************************
* Function Name : JSSocketSetSoTimeout
* Description   : This function is used to set the timeOut value for the
*                 Read() operation.
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : timeOut Value
*
*            OUT: void
*
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSSocketSetSoTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal                = JS_TRUE;
    /* API error status return code */
    STATUS status                   = ERROR;

    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    jsint  rdTimeOut                = 0; /* 0 to 2,147,483,647 Max supported */

    *rval = INT_TO_JSVAL(JSSOCKET_STATUS_SET_TIMEOUT_ERROR);

    if (pdata != NULL)
    {
        if ((argc!=1) || !JSVAL_IS_INT(argv[0]))
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            return jsbRetVal;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            return jsbRetVal;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            return jsbRetVal;
        }

        rdTimeOut = JSVAL_TO_INT(argv[0]);

        if(rdTimeOut < 0 || rdTimeOut > MAX_LONG_LEN)
        {
            pdata->lastError = JSSOCKET_STATUS_TIMEOUT_ILLEGAL;
            return jsbRetVal;
        }

        status = APISocket_ReadSetSoTimeout( (TAG)pdata->socketID,(LONG)rdTimeOut);

        if (status == OK)
        {
            jsbRetVal        = JS_TRUE;
            pdata->rdTimeOut = rdTimeOut;
            pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

            *rval = INT_TO_JSVAL(JSSOCKET_STATUS_OPERATION_SUCCESS);

        }
        else
        {
            pdata->lastError = status;

            *rval = INT_TO_JSVAL(JSSOCKET_STATUS_SET_TIMEOUT_ERROR);
        }

    }

    return jsbRetVal;

}


/*****************************************************************************
* Function Name : JSSocketGetSoTimeout
* Description   : This function is used to get the timeOut value for the
*                 Read() operation.
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
*            IN : None
*
*            OUT: respective error message (String)
*
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSSocketGetSoTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal                = JS_TRUE;

    JSSOCKET_PRIVATE_DATA *pdata    = JS_GetPrivate(cx, obj);

    *rval = JSVAL_ZERO;

    if (pdata != NULL)
    {
        if (argc!=0)
        {
            pdata->lastError = SOCKET_ERROR_INVALID_PARAM;
            return jsbRetVal;
        }
        /*
         * Check first Socket is Closed before Create error, so that if
         * Socket is already closed, error would be relevant.
         */
        if (pdata->isClosed == TRUE)
        {
            pdata->lastError = JSSOCKET_STATUS_CLOSED;
            return jsbRetVal;
        }

        if(pdata->isCreated == FALSE)
        {
            pdata->lastError = JSSOCKET_STATUS_CREATE_ERROR;
            return jsbRetVal;
        }

        jsbRetVal        = JS_TRUE;
        pdata->lastError = JSSOCKET_STATUS_OPERATION_SUCCESS;

        *rval = INT_TO_JSVAL(pdata->rdTimeOut);


    }

    return jsbRetVal;

}

/*****************************************************************************
*
* Function Name : JSSocket_GetStaticProperty
* Description   : Gets a static property of the JS Socket object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
*            IN : Int value
*
*            OUT: Respective JS Mapped int value
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
JSBool JSSocket_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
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

            case JSSOCKET_STATUS_TYPE_STREAM:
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
* Function Name : JSSocket_GetInstanceProperty
* Description   : Gets an instance property of the JS Socket object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
*            IN : int value of InstanceProperty
*
*            OUT: InstanceProperty
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
JSBool JSSocket_GetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
    JSBool jsbRetVal = JS_TRUE;
    /*
     * API error status return code
     * Here we are ignoring the API status. In case of any error pdata->lastError
     * is not updated. If any error return default value.
     */
    STATUS status    = ERROR;

    JSSOCKET_PRIVATE_DATA *pdata = NULL;

    /* Length of the Host name */
    USHORT pHostLen = 0;

    /* Data available in network read buffer */
    ULONG rdAvail   = 0;

    /* Socket buffer size available for writing */
    jsint getsndbufval = 0;
    jsint getsndbufvallen = sizeof(jsint);

    /* Address string in X.X.X.X format */
    UBYTE sb1,sb2,sb3,sb4;
    UBYTE addStr[IPV4_LEN] = {'\0'};

    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        /* Initialise the return value as undefined as JSVAL_NULL gives null */
        *rval = JSVAL_VOID;

        pdata = JS_GetPrivate(cx, obj);

        /* If we have private data i.e. the request handle */
        if (pdata != NULL)
        {
            slot = JSVAL_TO_INT(id);

            switch (slot)
            {
                case JSSOCKET_IS_CONNECTED:
                    {
                        *rval = BOOLEAN_TO_JSVAL(pdata->isConnected);
                    }
                    break;

                case JSSOCKET_IS_CLOSED:
                    {
                        *rval = BOOLEAN_TO_JSVAL(pdata->isClosed);
                    }
                    break;

                case JSSOCKET_GET_REMOTE_PORT:
                    {
                        if (pdata->isConnected)
                        {
                            status = APISocket_GetPeerPort((TAG)pdata->socketID, &(pdata->remotePort));

                            if (status == OK)
                            {
                                *rval = INT_TO_JSVAL(pdata->remotePort);
                            }
                            else
                            {
                               /* Ignore the update to error status and return port number 0 */
                               *rval = INT_TO_JSVAL(0);
                            }
                        }
                        else
                        {
                            /* Ignore the update to error status and return port number 0 */
                            *rval = INT_TO_JSVAL(0);
                        }

                    }
                    break;

                case JSSOCKET_GET_LOCAL_PORT:
                    {
                        if(pdata->isConnected)
                        {

                            status = APISocket_GetLocalPort((TAG) pdata->socketID, &(pdata->localPort));

                            if(status ==OK)
                            {
                                *rval = INT_TO_JSVAL(pdata->localPort);

                            }
                            else
                            {
                               /* Ignore the update to error status and return port number as -1 */
                                *rval = INT_TO_JSVAL(-1);
                            }
                        }
                        else
                        {
                            /* Ignore the update to error status and return port number as -1 */
                            *rval = INT_TO_JSVAL(-1);
                        }

                    }
                    break;

                case JSSOCKET_GET_HOST_NAME:
                    {
                        /*
                         * If the host name is not known return undefined.
                         */
                        pHostLen = strlen((char *)pdata->hostName);

                        if( pdata->hostName == NULL  || pHostLen == 0 )
                        {
                            *rval = JSVAL_VOID;
                        }
                        else
                        {
                            /* No need to check for host name resolution */
                            *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)pdata->hostName));
                        }

                    }
                    break;

                /* Both cases requires APISocket_GetAddrsByName API call */
                case JSSOCKET_GET_HOST_ADDRESS:
                case JSSOCKET_IS_RESOLVED:
                    {
                        /*
                         * If the host name is not known return undefined.
                         */

                        pHostLen = strlen((char *)pdata->hostName);

                        if( pdata->hostName == NULL  || pHostLen == 0 )
                        {
                            *rval = JSVAL_VOID;
                        }
                        else
                        {

                            /*
                             * In case of address resolution if error then simply make isResolved
                             * as false. further specific error will be set by APISocket_Connect call.
                             */

                            status = APISocket_GetAddrsByName(pdata->hostName,&(pdata->address));

                            if (status != OK)
                            {
                                pdata->address      = 0;
                                pdata->isResolved   = FALSE;
                            }
                            else
                            {
                                pdata->isResolved = TRUE;
                            }

                            /*   case JSSOCKET_IS_RESOLVED  */
                            if( slot == JSSOCKET_IS_RESOLVED)
                            {
                                *rval = BOOLEAN_TO_JSVAL(pdata->isResolved);
                            }
                            else
                            {
                                /*  case JSSOCKET_GET_HOST_ADDRESS  */
                                /* If address != 0 means address successfully resolved */
                                if (pdata->address != 0)
                                {
                                    /* Extract the IP */
                                    sb1 = (UBYTE)((pdata->address & 0x000000FF) & 0x000000FF);
                                    sb2 = (UBYTE)((pdata->address & 0x0000FF00) >> 8);
                                    sb3 = (UBYTE)((pdata->address & 0x00FF0000) >> 16);
                                    sb4 = (UBYTE)(pdata->address >> 24);

                                    /* Make them as X.X.X.X */
                                    sprintf((char *)addStr, "%d.%d.%d.%d", sb4, sb3, sb2, sb1);

                                    *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)addStr));
                                }
                                else
                                {
                                    /* Ignore the update to error status and return address as 0 */
                                    *rval = INT_TO_JSVAL(0);
                                }

                            }

                        }

                    }
                    break;

                case JSSOCKET_GET_AVIL_LEN:
                    {
                        if (!(pdata->isConnected))
                        {
                            /* Ignore the update to error status and return 0 as available length */
                            *rval = INT_TO_JSVAL(0);

                        }
                        else
                        {
                            status = APISocket_ReadAvailable( (TAG) pdata->socketID,&rdAvail);

                            if (status != OK)
                            {
                                /* Ignore the update to error status and return 0 as available length */
                                *rval = INT_TO_JSVAL(0);
                            }
                            else
                            {
                                *rval = INT_TO_JSVAL(rdAvail);
                            }
                        }
                    }
                    break;

                case JSSOCKET_GET_WRITE_BUFFER_LENGTH:
                    {
                        if (!(pdata->isConnected))
                        {
                            /* Ignore the update to error status and return 0 as available length */
                            *rval = INT_TO_JSVAL(0);

                        }
                        else
                        {
                            status = APISocket_GetWriteBufferLength( (TAG) pdata->socketID, (unsigned char*)&getsndbufval, &getsndbufvallen);

                            if (status != OK)
                            {
                                /* Ignore the update to error status and return 0 as available length */
                                *rval = INT_TO_JSVAL(0);
                            }
                            else
                            {
                                *rval = INT_TO_JSVAL(getsndbufval);
                            }
                        }
                    }
                    break;
                default:
                    break;
            }

        } /* if (pdata != NULL) then return undefined to all Instance Properties */

   }
   else
   {
       jsbRetVal = JS_FALSE;
   }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name : JSSocketFinalizer
* Description   : Finalize for the JS TCP Client Socket object
*
* Parameters    : JSContext *, JSObject *
* Changes       : free the privated data associated with the Object.
* Returns       : void
*
*****************************************************************************/
static void JSSocketFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSSOCKET_PRIVATE_DATA *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        if (!pdata->isClosed)
        {
            APISocket_Close((TAG)pdata->socketID, FALSE);
        }

        JS_free(cx, pdata);
        pdata = NULL;
    }
}

/*****************************************************************************
*
* Function Name : DebugSocketErrorCodeString
* Description   : Converts an Socket status code into a suitable string
*                 representation
*
* Parameters    : code - Socket status code
* Changes       :
* Returns       : String representation of error code
*
*****************************************************************************/
UBYTE* DebugSocketErrorCodeString(STATUS code)
{

    UBYTE *p;

    switch(code)
    {
        case OK:  /* Must be same value as JSSOCKET_STATUS_OPERATION_SUCCESS */
            p = (UBYTE *)"SOCKET_STATUS_OK";
            break;

        case SOCKET_ERROR_INVALID_PARAM:
            p = (UBYTE *)"SOCKET_ERROR_INVALID_PARAM";
            break;

        case SOCKET_ERROR_FEATURE_NOT_SUPPORTED:
            p = (UBYTE *)"SOCKET_ERROR_FEATURE_NOT_SUPPORTED";
            break;

        case SOCKET_ERROR_NO_NETWORK_CONN:
            p = (UBYTE *)"SOCKET_ERROR_NO_NETWORK_CONN";
            break;

        case SOCKET_ERROR_OPERATION_TIMEOUT:
            p = (UBYTE *)"SOCKET_ERROR_OPERATION_TIMEOUT";
            break;

        case SOCKET_ERROR_PORT_NOT_AVALABLE:
            p = (UBYTE *)"SOCKET_ERROR_PORT_NOT_AVALABLE";
            break;

        case SOCKET_ERROR_UNKNOWN_HOST_ADDR:
            p = (UBYTE *)"SOCKET_ERROR_UNKNOWN_HOST_ADDR";
            break;

        case SOCKET_ERROR_CONNECT:
            p = (UBYTE *)"SOCKET_ERROR_CONNECT";
            break;

        case SOCKET_ERROR_CONN_REFUSED:
            p = (UBYTE *)"SOCKET_ERROR_CONN_REFUSED";
            break;

        case SOCKET_NO_MEMORY:
            p = (UBYTE *)"SOCKET_NO_MEMORY";
            break;

        case JSSOCKET_STATUS_CREATE_ERROR:
            p = (UBYTE *)"SOCKET_STATUS_CREATE_ERROR";
            break;

        case JSSOCKET_STATUS_CONNECT_ERROR:
            p = (UBYTE *)"SOCKET_STATUS_CONNECT_ERROR";
            break;

        case JSSOCKET_STATUS_RECEIVE_ERROR:
            p = (UBYTE *)"SOCKET_STATUS_RECEIVE_ERROR";
            break;

        case JSSOCKET_STATUS_SEND_ERROR:
            p = (UBYTE *)"SOCKET_STATUS_SEND_ERROR";
            break;

        case JSSOCKET_STATUS_CLOSE_ERROR:
            p = (UBYTE *)"SOCKET_STATUS_CLOSE_ERROR";
            break;

        case JSSOCKET_STATUS_SET_TIMEOUT_ERROR:
            p = (UBYTE *)"SOCKET_STATUS_SET_TIMEOUT_ERROR";
            break;

        case JSSOCKET_STATUS_ALREADY_CREATED:
            p = (UBYTE *)"SOCKET_STATUS_ALREADY_CREATED";
            break;

        case JSSOCKET_STATUS_ALREADY_CONNECTED:
            p = (UBYTE *)"SOCKET_STATUS_ALREADY_CONNECTED";
            break;

        case JSSOCKET_STATUS_CLOSED:
            p = (UBYTE *)"SOCKET_STATUS_CLOSED";
            break;

        case JSSOCKET_STATUS_PORT_ILLEGAL:
            p = (UBYTE *)"SOCKET_STATUS_PORT_ILLEGAL";
            break;

        case JSSOCKET_STATUS_TIMEOUT_ILLEGAL:
            p = (UBYTE *)"SOCKET_STATUS_TIMEOUT_ILLEGAL";
            break;

        case SOCKET_ERROR_INVALID_OPERATION:
            p = (UBYTE *)"SOCKET_ERROR_INVALID_OPERATION";
            break;

        case SOCKET_ERROR_OPERATION_FAILED:
            p = (UBYTE *)"SOCKET_ERROR_OPERATION_FAILED";
            break;

        case SOCKET_ERROR_UNKNOWN:
            p = (UBYTE *)"SOCKET_ERROR_UNKNOWN";
            break;

        case SOCKET_OPERATION_INPROGRESS:
            p = (UBYTE *)"SOCKET_OPERATION_INPROGRESS";
            break;
        default:
            p = (UBYTE *)"UNKNOWN_STATUS_CODE";
            break;
    }
    return(p);
}

#else /* FEATURE_IP_SUPPORT */

/* Keep the build machine happy */
#include <string.h>

#endif /* FEATURE_IP_SUPPORT*/

