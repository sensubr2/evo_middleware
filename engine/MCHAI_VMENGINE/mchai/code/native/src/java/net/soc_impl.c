/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTV Engine
*  Task/Module Name    :  VM Native code wrappers
*  File Name           :  soc_impl.c
*  Author              :  Amit Sharma
*  Originated          :  3rd Oct 2006
*  Description         :  This file contains Socket related java native
*                         wrapper functions implementation.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   amits  $$Date:   Feb 07 2007 16:56:28  $
*
******************************************************************************/


#include <string.h>
#include "vm_defs.h"
#include "mchai.h"
#include "load.h"       /* For the FDerr constants */
#include "platform.h"
#include "type.h"
#include "apitype.h"
#include "com_nds.h"
#include "nds_comm.h"

#if API == 40
#include "xtvtypes.h"
#endif

/* Header files exclusive for sockets*/
#include "api_soc.h"
#include "nat.h"

#ifdef FEATURE_IP_SUPPORT

#ifdef FEATURE_SERVERSOCKET_SUPPORT
#include "nds_comm.h"
#endif /* FEATURE_SERVERSOCKET_SUPPORT */

#include "ucos.h"
#include "extsock.h"
#include "coresock.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_SOCKET_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
#ifdef FEATURE_SERVERSOCKET_SUPPORT
typedef struct __JNI_Socket__{
	jobject obj_sockid;
	jstring obj_hostname;
	jint jport;
	jint jtimeout;
	jint jcreated;
	jint jconnected;
	jint jclosed;
	jint int_sockid;
}JNI_Socket;

FDMethod* SSListnermethp = NULL;
jobject SSlistener;
jobject gClientObj; /* currently support is for single server handling multiple clients. Multiple server socket instances is not supported */
NatEnv* genv;
#endif /* FEATURE_SERVERSOCKET_SUPPORT */

/* To maintain NBSocket handlers for different listeners*/

typedef struct __NBSOCKET_LIST__ {
    struct __NBSOCKET_LIST__    *next;
    jobject                     handler;    /* The Java listener object ID */
    FDMethod                    *methp;     /* The method pointer of the Java listener */
    ULONG                       flags;      /* notify listener on : 1=acquired, 2=failed, 4=updated */
    UBYTE                       errorCode;  /* Error code set when the file could not be acquired */
    jobject                     sockObject;
} NBSOCKET_LIST;



typedef struct _JNI_INTEGER
{
    jint    jValue;
}JNI_INTEGER;


static NBSOCKET_LIST *fNBSockListHead = NULL;

#if (defined _DEBUG  || defined WIN32)
    char* checkflagvalue(int flags);
#endif /* #if (defined _DEBUG  || defined WIN32) */


/************************************************************************/
/*                                                                      */
/************************************************************************/
/*                BLOCKING SOCKET CALLS                             */
/************************************************************************/
/*                                                                      */
/************************************************************************/
/******************************************************************************
*Function    :  Java_java_net_Socket_natsocketConnect
*
*Description :  Wrapper for native conversions to connect the Socket.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       address
*                       port
*                       timeout (value in milliseconds)
*                OUT:   socketID
*Returns :
*    Jint    :   Java error code
*
*Note        : See  APISocket_ConvertStatusToSocketErrorCode()
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_natsocketConnect(NatEnv* env, jobject jthis, jstring jhostname, jint jport, jint jtimeOut, jobject jsocketID)
{

    STATUS status    = ERROR;

    UBYTE *hostname  = NULL;
    USHORT port      = (USHORT)jport;
    LONG   timeOut   = (LONG)jtimeOut;
    u32 *socketID  = (u32*)GET_OBJPTR(env, jsocketID);
    TAG socketTag;

    EPGE_ENTRY_DBG(("Socket_natsocketConnect "));

    if ( !IS_JSTRING_NULL_OR_EMPTY( env, jhostname ))
    {
        /* Convert Java String to C ANSI */
        CollapseJavaStringToANSI(env, jhostname);

       /* Get the pointer of hostname */
        hostname = (UBYTE*)tempStringBuffer;

        status = APISocket_Connect((TAG*)&socketTag, hostname, port, timeOut);
		if(socketID != NULL)
		{
#ifdef ENABLE_LP64_SUPPORT
            *socketID = (u32)((uintptr_t)socketTag - (uintptr_t)APIGetMallocBufferBase());
#else
        	*socketID = (ULONG)socketTag;
#endif
		}

        EPGE_DBG(("Socket_natsocketConnect -> calling APISocket_Connect, status = %d, hostname = %s, port = %ld, timeOut = %ld ",
                status, hostname, port, timeOut));
    }

    /* If there is a Memory error raise standard MicroChai Exception */
    if (status ==SOCKET_NO_MEMORY)
    {
        EPGE_ERROR_DBG(("Socket_natsocketConnect -> status ==SOCKET_NO_MEMORY, raising an signal_exception"));
        signal_exception( env, FD_errNO_MEMORY, (MCError) 0 );
    }


    EPGE_EXIT_DBG(("Socket_natsocketConnect "));

    return (jint)status;
}

/******************************************************************************
*Function    :    Java_java_net_Socket_00024MyInputStream_natSocketReadAvailable
*
*Description :    Wrapper for native conversions to get the total available
*                   bytes to read.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       socketID
*Returns :
*    Jint    :   Zero means NO DATA AVAILABLE.
*                -1 as ERROR
*                returns number of data available to read.
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyInputStream_natSocketReadAvailable(NatEnv* env , jobject obj, jint socketID)
{
    STATUS status  = ERROR;

    /* Byte available for reading */
    ULONG rdAvail  = 0;

    EPGE_ENTRY_DBG(("Socket_00024MyInputStream_natSocketReadAvailable "));

#ifdef ENABLE_LP64_SUPPORT
    status = APISocket_ReadAvailable((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), &rdAvail);
#else
    status = APISocket_ReadAvailable((TAG)socketID, &rdAvail);
#endif

    if (status != 0)
    {
        /* return -1 for exception in available() */
        rdAvail = ERROR;
    }

    EPGE_DBG(("Socket_00024MyInputStream_natSocketReadAvailable -> called APISocket_ReadAvailable, status = %d, rdAvail = %ld",
            status, rdAvail));

    EPGE_EXIT_DBG(("Socket_00024MyInputStream_natSocketReadAvailable "));

    return (jint) rdAvail;
}

/******************************************************************************
*Function    :    Java_java_net_Socket_netSetSoTimeout
*
*Description :    Wrapper for native conversions to set the time out value
*                 for the read operation.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       socketID
*                       time out value
*Returns :
*    Jint    :   Zero means NO DATA AVAILABLE.
*                -1 as ERROR
*               returns number of data available to read.
*
******************************************************************************/
NATEXPORT void NATCALL Java_java_net_Socket_netSetSoTimeout(NatEnv* env, jobject obj, jint jTimeOutVal, jint socketID)
{
    STATUS status     = ERROR;
    LONG timeOutVal   = (LONG)jTimeOutVal;

    EPGE_ENTRY_DBG(("Socket_netSetSoTimeout "));

#ifdef ENABLE_LP64_SUPPORT
    status = APISocket_ReadSetSoTimeout((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), timeOutVal);
#else
    status = APISocket_ReadSetSoTimeout((TAG)socketID, timeOutVal);
#endif

    EPGE_DBG(("Socket_netSetSoTimeout -> called APISocket_ReadSetSoTimeout, status = %d, timeOutVal = %ld ",
            status, timeOutVal));

    /* Raise exception if any error in operation */
    if (status != 0)
    {
        EPGE_ERROR_DBG(("Socket_netSetSoTimeout -> status !=0 , raising an signal_exception"));
        signal_exception( env, FD_errTHROWABLE, (MCError) 0 );
    }

    EPGE_EXIT_DBG(("Socket_netSetSoTimeout "));


}

/******************************************************************************
*Function    :  Java_java_net_Socket_00024MyInputStream_natSocketRead
*
*Description :  Read Max data up to jreadBuffLen.
*
*Parameters  :
*    STATUS  :   IN :   native Socket reference
*                       jreadBuffLen  length of byte array to fill
*                       socketID      Descriptor for this instance.
*                OUT:   jreadBuff     array of bytes to fill
*Returns :
*    Jint    :   Java error code
*
*                If status is -1, error in read, raise IOException in JAVA.
*                If bytesRead (netRdStatus) is 0 then end of Stream, return -1.
*                If bytesRead (netRdStatus) > 0 tells number of bytes read from native.
*
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyInputStream_natSocketRead(NatEnv* env, jobject obj, jbyteArray jreadBuff, jint joffset, jint jreadBuffLen, jint socketID, jobject jobjBytesRead)
{
    /* Read is failed if 0 is returned */
    STATUS status      = OK;

    /* Number of bytes read, if 0 means no data to read.*/
    LONG bytesRead     = 0;
    USHORT readBuffLen = (USHORT)jreadBuffLen;
    UBYTE *readBuff    = (UBYTE *)JARRAY_BYTE_DATA(env, jreadBuff);
    LONG offset        = (LONG)joffset;

    JNI_INTEGER *jni_integer = (JNI_INTEGER*)GET_OBJPTR(env, jobjBytesRead);
   /* jint *jni_integer = (jint*)GET_OBJPTR(env, jobjBytesRead); */

    EPGE_ENTRY_DBG(("Socket_00024MyInputStream_natSocketRead "));

    if (readBuff != NULL)
    {
        readBuff += offset;
#ifdef ENABLE_LP64_SUPPORT
        status = APISocket_ReadBuff((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), readBuff, readBuffLen, &bytesRead);
#else
        status    = APISocket_ReadBuff((TAG)socketID, readBuff, readBuffLen, &bytesRead);
#endif
        if (status == OK)
        {
             /* If bytes read = 0 & status == OK --> EOF */
            if ( bytesRead == 0)
            {
                /*
                 * If no data to read send end of file(stream) as -1 to JAVA.
                 * O.W. return the actual bytes read.
                 */
                 bytesRead = -1;
            }
        }

        EPGE_DBG(("Socket_00024MyInputStream_natSocketRead -> called APISocket_ReadBuff, status = %d, offset = %ld, bytesRead = %ld ",
                status, offset, bytesRead));

    }

	if (jni_integer != NULL)
	{
    	jni_integer->jValue = bytesRead;
    	/* *jni_integer = bytesRead; */
	}
    EPGE_EXIT_DBG(("Socket_00024MyInputStream_natSocketRead "));

    return (jint)status;
}

/******************************************************************************
*Function    :  Java_java_net_Socket_00024MyOutputStream_natSocketflush
*
*Description :  This function is used to flush buffer of written data(write operation).
*
*Parameters  :
*            :   IN :   native Socket reference
*                       socketID Socket Descriptor for reference.
*Returns :
*    Jint    :   Java error code
*                Non zero value as error
*Note        :
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyOutputStream_natSocketflush(NatEnv* env , jobject obj, jint socketID)
{
   STATUS status = ERROR;

   EPGE_ENTRY_DBG(("Socket_00024MyOutputStream_natSocketflush "));

#ifdef ENABLE_LP64_SUPPORT
   status = APISocket_flush((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()));
#else
   status =  APISocket_flush((TAG)socketID);
#endif

   EPGE_EXIT_DBG(("Socket_00024MyOutputStream_natSocketflush "));

   return (jint)status;
}

/******************************************************************************
*Function    :   Java_java_net_Socket_00024MyOutputStream_natSocketwrite
*
*Description :   Write data to the Socket.
*                Writes jwriteBuff[joffSet] as the first byte and
*                jwriteBuff[joffSet+jwriteBuffLen-1] as the last byte.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       jwriteBuff  array of data to write.
*                       joffSet     offset for first byte.
*                       jwriteLen   length up to which write.
*                       SocketID    Descriptor for Socket
*Returns :
*    Jint    :   Java error code
*                Non zero value as exception.
*Note        :
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyOutputStream_natSocketwrite(NatEnv* env , jobject obj, jbyteArray jwriteBuff, jint joffSet, jint jwriteLen, jint socketID)
{
    STATUS status      = ERROR;

    LONG bytesWritten  = 0;
    USHORT writeLen    = (USHORT)jwriteLen;
    UBYTE *writeBuff   = (UBYTE *)JARRAY_BYTE_DATA(env, jwriteBuff);
    USHORT offSet      = (USHORT)joffSet ;

    EPGE_ENTRY_DBG(("Socket_00024MyOutputStream_natSocketwrite "));

    if( writeBuff != NULL)
    {
        writeBuff += offSet;
#ifdef ENABLE_LP64_SUPPORT
       status = APISocket_WriteBuff((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), writeBuff, writeLen, &bytesWritten);
#else
       status     = APISocket_WriteBuff((TAG)socketID, writeBuff, writeLen, &bytesWritten);
#endif
    }

    EPGE_DBG(("Socket_00024MyOutputStream_natSocketwrite -> called APISocket_WriteBuff, status = %d, offset = %ld, bytesWritten = %ld ",
            status, offSet, bytesWritten));

    EPGE_EXIT_DBG(("Socket_00024MyOutputStream_natSocketwrite "));

    /*CoreDebug("JNI: natSocketwrite wrote %ld ", bytesWritten );*/
    return (jint)status;
}

/******************************************************************************
*Function    :  Java_java_net_Socket_natSocketClose
*
*Description :  Wrapper for native conversions.
*
*Parameters  :
*            :    IN :  native Socket reference
*                       boolean closeState
*                       Integer socketID
*Returns :
*    Jint    :   Java error code
*
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_natSocketClose(NatEnv* env, jobject obj, jboolean jcloseState, jint socketID)
{
   STATUS status      = ERROR;

   /* closeState true if malfunctioned closed */
   BOOLEAN closeState = (BOOLEAN)jcloseState;

   EPGE_ENTRY_DBG(("Socket_natSocketClose "));

#ifdef ENABLE_LP64_SUPPORT
  status = APISocket_Close((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), closeState);
#else
  status = APISocket_Close((TAG)socketID, closeState);
#endif

   EPGE_DBG(("Socket_natSocketClose -> called APISocket_Close, status = %d, closeState = %ld ",
            status, closeState));

   EPGE_EXIT_DBG(("Socket_natSocketClose "));

   return (jint)status;
}

/******************************************************************************
*Function    :   Gets peer port number
*
*Description :   Wrapper for native conversions to get remote port no.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       socketID
*
*Returns :
*    Jint    :   The remote port number to which this socket is linked, or 0 if
*                the socket is not yet connected.
*Note        :
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_natSocketGetPeerPort(NatEnv* env, jobject obj, jint socketID)
{
    STATUS status          = ERROR;
    USHORT remotePortNum   = 0;

    EPGE_ENTRY_DBG(("natSocketGetPeerPort "));

#ifdef ENABLE_LP64_SUPPORT
    status = APISocket_GetPeerPort((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), &remotePortNum);
#else
    status = APISocket_GetPeerPort((TAG)socketID, &remotePortNum);
#endif

    if (status != 0)
    {
        remotePortNum = 0;
    }

    EPGE_DBG(("natSocketGetPeerPort -> called APISocket_GetPeerPort, status = %d, remotePortNum = %ld ",
            status, remotePortNum));

    /* If there is a Memory error raise standard MicroChai Exception */
    if (status ==SOCKET_NO_MEMORY)
    {
        EPGE_ERROR_DBG(("natSocketGetPeerPort -> status ==SOCKET_NO_MEMORY, raising an signal_exception"));
        signal_exception( env, FD_errNO_MEMORY, (MCError) 0 );
    }

    EPGE_EXIT_DBG(("natSocketGetPeerPort "));

    return (jint)remotePortNum;
}

/******************************************************************************
*Function    :   Gets local port number
*
*Description :   Wrapper for native conversions to get local port no.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       socketID
*
*Returns :
*    Jint    :   The local port number or -1
*                if the socket is not bound yet.
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_Socket_natSocketGetLocalPort(NatEnv* env, jobject obj, jint socketID)
{
    STATUS status         = ERROR;
    USHORT localPortNum   = 0;

    EPGE_ENTRY_DBG(("Socket_natSocketGetLocalPort "));

#ifdef ENABLE_LP64_SUPPORT
    status = APISocket_GetLocalPort((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), &localPortNum);
#else
    status = APISocket_GetLocalPort((TAG)socketID, &localPortNum);
#endif

    EPGE_DBG(("Socket_natSocketGetLocalPort -> called APISocket_GetLocalPort, status = %d, localPortNum = %ld ",
            status, localPortNum));


    /* If there is a Memory error raise standard MicroChai Exception */
    if (status ==SOCKET_NO_MEMORY)
    {
        EPGE_ERROR_DBG(("Socket_natSocketGetLocalPort -> status ==SOCKET_NO_MEMORY, raising an signal_exception"));
        signal_exception( env, FD_errNO_MEMORY, (MCError)0 );
    }

    if (status != 0)
    {
        EPGE_EXIT_DBG(("Socket_natSocketGetLocalPort "));

        return (jint)-1;
    }


    EPGE_EXIT_DBG(("Socket_natSocketGetLocalPort "));

    return (jint)localPortNum;
}


/************************************************************************/
/*                                                                      */
/************************************************************************/
           /* InetSocketAddress class Native calls*/
/************************************************************************/
/*                                                                      */
/************************************************************************/


/******************************************************************************
*Function    :  Java_java_net_InetSocketAddress_natGetAddrsByName
*
*Description :  This function is used to get the address for a valid hostname
*               O.W. it will return error as status and address as zero.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       jhostname   Hostname as string
*                OUT:   jaddress Integer to put address
*Returns :
*    Jint    :   Java error code
*                Non zero value as error
*
*Note        :   If not resolved returns non zero value and 0 as address.
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_InetSocketAddress_natGetAddrsByName(NatEnv* env , jobject obj, jstring jhostname, jobject jaddress)
{
    STATUS status    = ERROR;

    UBYTE *hostname  = NULL;
    ULONG *address   = (ULONG *)GET_OBJPTR( env, jaddress );

    EPGE_ENTRY_DBG(("InetSocketAddress_natGetAddrsByName "));

    if ( !IS_JSTRING_NULL_OR_EMPTY( env, jhostname ))
    {
        /* Convert Java String to C ANSI*/
        CollapseJavaStringToANSI(env, jhostname);
        /* Get the pointer of hostname */
        hostname = (UBYTE*)tempStringBuffer;

        EPGE_DBG(("InetSocketAddress_natGetAddrsByName -> calling APISocket_GetAddrsByName, hostname = %s",
                hostname));
		if (address != NULL)
		{
        	status = APISocket_GetAddrsByName(hostname, address);
		}
    }

    EPGE_EXIT_DBG(("InetSocketAddress_natGetAddrsByName "));
    return (jint)status;
}

/************************************************************************/
/*                                                                      */
/************************************************************************/
/*                NON BLOCKING SOCKET CALLS                             */
/************************************************************************/
/*                                                                      */
/************************************************************************/

/******************************************************************************
*Function    :  Java_java_net_NBSocket_natNBsocketConnect
*
*Description :  Wrapper for native conversions to Initiate connection for nonblocking Socket.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       address
*                       port
*                       Socket object
*                OUT:   socketID
*Returns :
*    Jint    :   Java error code
*
*Note        : See  APISocket_ConvertStatusToSocketErrorCode()
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_NBSocket_natNBsocketConnect(NatEnv* env, jobject jthis, jstring jhostname, jint jport, jobject jsocketID, jobject jsockObj, jint jinterestedFlags)
{

    STATUS status    = ERROR;

    UBYTE *hostname  = NULL;
    USHORT port      = (USHORT)jport;
    u32 *socketID  = (u32*)GET_OBJPTR(env, jsocketID);
    TAG socketTag;

    EPGE_ENTRY_DBG(("NBSocket_natNBsocketConnect "));

    if ( !IS_JSTRING_NULL_OR_EMPTY( env, jhostname ))
    {
        /* Convert Java String to C ANSI */
        CollapseJavaStringToANSI(env, jhostname);

       /* Get the pointer of hostname */
        hostname = (UBYTE*)tempStringBuffer;

        status = APINBSocket_Connect((TAG*)&socketTag, hostname, port, (ULONG)jsockObj, (int)jinterestedFlags);
        if(socketID != NULL)
		{
#ifdef ENABLE_LP64_SUPPORT
            *socketID = (u32)((uintptr_t)socketTag - (uintptr_t)APIGetMallocBufferBase());
#else
            *socketID = (ULONG)socketTag;
#endif
		}

        EPGE_DBG(("NBSocket_natNBsocketConnect -> calling APINBSocket_Connect, status = %d, hostname = %s, port = %ld, interestedFlags = 0x%x ",
                status, hostname, port, jinterestedFlags));
    }

    /* If there is a Memory error raise standard MicroChai Exception */
    if (status == SOCKET_NO_MEMORY)
    {
        EPGE_ERROR_DBG(("NBSocket_natNBsocketConnect -> status ==SOCKET_NO_MEMORY, raising an signal_exception"));
        signal_exception( env, FD_errNO_MEMORY, 0 );
    }

    EPGE_EXIT_DBG(("NBSocket_natNBsocketConnect "));
    return (jint)status;

}


/******************************************************************************
*Function    :  Java_java_net_NBSocket_natConvertNBSocketErrorCode
*
*Description :  Converts the Errorcode to Errorcodes defined in Java Socket class
*
*Parameters  :
*            :   IN :   native Socket reference
*                       ErrorCode
*Returns :
*    Jint    :   Java error code
*
*Note        : See  APISocket_ConvertStatusToSocketErrorCode()
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_NBSocket_natConvertNBSocketErrorCode(NatEnv* env, jobject jthis, jint jErrCode)
{

    USHORT ErrCode      = (USHORT)jErrCode;

    EPGE_ENTRY_DBG(("NBSocket_natConvertNBSocketErrorCode "));

    ErrCode = APISocket_ConvertStatusToSocketErrorCode(ErrCode);

    EPGE_EXIT_DBG(("NBSocket_natConvertNBSocketErrorCode "));

    return (jint)ErrCode;
}

/******************************************************************************
*Function    :  Java_java_net_NBSocket_natGetNBSocketErrorCode
*
*Description :  Gets  the Last error code associated to the Socket
*
*Parameters  :
*            :   IN :   native Socket reference
*                IN :   Socket object
*Returns :
*    Jint    :   Java error code
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_NBSocket_natGetNBSocketErrorCode(NatEnv* env, jobject jthis, jobject jsockObj)
{

    USHORT ErrCode      = 0;

    EPGE_ENTRY_DBG(("NBSocket_natGetNBSocketErrorCode "));

    ErrCode = APINBSocket_GetSocketErrorCode((ULONG)jsockObj);

    EPGE_EXIT_DBG(("NBSocket_natGetNBSocketErrorCode "));

    return (jint)ErrCode;

}

/******************************************************************************
*Function    :  Java_java_net_NBSocket_natAddNBSocketListener
*
*Description :  Creates & maintains list of sockets & their listeners
*
*Parameters  :
*            :   IN :   Listener instance
*                       flags of interest
*                       Socket object
*                OUT:   void
*Returns :
*    Jint    :   Java error code
*
******************************************************************************/
NATEXPORT void NATCALL Java_java_net_NBSocket_natAddNBSocketListener(NatEnv* env, jobject obj, jobject listener, jint flags, jobject jsockObj)
{


    Class         *clsp             = NULL;
    NBSOCKET_LIST *pNBSocklistNode  = NULL;

    EPGE_ENTRY_DBG(("NBSocket_natAddNBSocketListener "));

    /* Add this listener to our list */
    pNBSocklistNode = PDalloc(sizeof (NBSOCKET_LIST));
    if (pNBSocklistNode != NULL)
    {
        clsp                        = GET_CLASS((Globals *)env, GET_OBJTYPE(listener));
        pNBSocklistNode->handler    = listener;
        pNBSocklistNode->flags      = flags;
        pNBSocklistNode->sockObject = jsockObj;
        pNBSocklistNode->methp      = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);

        if (fNBSockListHead == NULL)
        {
            /* 1st element in list */
            pNBSocklistNode->next = NULL;
        }
        else
        {
            /* link into existing list */
            pNBSocklistNode->next = fNBSockListHead;
        }
        fNBSockListHead = pNBSocklistNode;
    }
    else
    {
        /* TODO : out of memory */
    }

    EPGE_EXIT_DBG(("NBSocket_natAddNBSocketListener "));

}

/******************************************************************************/


static MCError callNBSockListener(NBSOCKET_LIST *pNBSocklistNode, i32 flag, i32 ErrCode)
{
  MCError ret = MCErr_exec_method;
    if (pNBSocklistNode != NULL)
    {
        ret = CallVoidMethod(pNBSocklistNode->methp,
                         pNBSocklistNode->handler,
                         1,     /* 1st param is ref, 2nd is value */
                         3,     /* num params */
                         pNBSocklistNode->sockObject,
                         flag,
                         ErrCode);
        CheckCallVoidMethodReturn(ret);
    }
    return ret;
}


/******************************************************************************/

static NBSOCKET_LIST *GetNBSocketNode(ULONG sockObj)
{


    NBSOCKET_LIST *pNBSocklistNode = fNBSockListHead;

    EPGE_ENTRY_DBG(("GetNBSocketNode "));

    /* Find the linked list entry that relates to this Socketobject*/
    while (pNBSocklistNode != NULL)
    {
        if (pNBSocklistNode->sockObject == sockObj)
        {
            break;  /* from while */
        }
        pNBSocklistNode = pNBSocklistNode->next;
    }

    EPGE_EXIT_DBG(("GetNBSocketNode "));

    return pNBSocklistNode;
}



/******************************************************************************
*Function    :    NBSocketHandler
*
*Description :    This API would be called when the TaskApp receives the Socket callback
*                 Notification.
*
*Parameters  :
*            :   IN :   Event
*                IN :   payload
*Returns :
*    STATUS    : OK
*
******************************************************************************/
STATUS NBSocketHandler(ULONG event, void *payload)
{
    STATUS          ret_status          = OK;
    NBSOCKET_LIST *pNBSocklistNode      = NULL;

    PL_SOCKET_NOTIFY *pPayloadcontent   = (PL_SOCKET_NOTIFY *)payload;

    ULONG sockObj = APINBSocket_GetSocketObject(pPayloadcontent->s);

    EPGE_ENTRY_DBG(("NBSocketHandler "));

    EPGE_DBG(("NBSocketHandler -> Got SockNum = %d, eventflags = 0x%x [%s] , errcode = %d, sockObj = %ld",
            pPayloadcontent->s, pPayloadcontent->event_flags, checkflagvalue(pPayloadcontent->event_flags), pPayloadcontent->errcode, sockObj ));

    if(sockObj != -1)
    {
        /* This CANT be done in eventproc .. bcoz of race condition */
        APINBSocket_UpdatethelastError(sockObj, pPayloadcontent->errcode);

        pNBSocklistNode = GetNBSocketNode(sockObj);
    }

    if(pNBSocklistNode != NULL)
    {
        callNBSockListener(pNBSocklistNode, pPayloadcontent->event_flags, pPayloadcontent->errcode);
    }
    else
    {
        ret_status = ERROR;
    }

    EPGE_EXIT_DBG(("NBSocketHandler "));
    return  ret_status;

}


/******************************************************************************
*Function    :  Java_java_net_Socket_natNBSocketClose
*
*Description :  Wrapper for native conversions.
*
*Parameters  :
*            :    IN :  native Socket reference
*                       boolean closeState
*                       Integer socketID
*Returns :
*    Jint    :   Java error code
*
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_NBSocket_natNBSocketClose(NatEnv* env, jobject obj, jboolean jcloseState, jint socketID)
{
   STATUS status      = ERROR;

   /* closeState true if malfunctioned closed */
   BOOLEAN closeState = (BOOLEAN)jcloseState;

   EPGE_ENTRY_DBG(("NBSocket_natNBSocketClose "));

#ifdef ENABLE_LP64_SUPPORT
   status = APINBSocket_Close((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()), closeState);
#else
   status = APINBSocket_Close((TAG)socketID, closeState);
#endif

   EPGE_EXIT_DBG(("NBSocket_natNBSocketClose "));

   return (jint)status;

}

static void DeleteSockObjs(jobject jsockObj)
{
    NBSOCKET_LIST *temp_socket_info = NULL, *prev_socket_info = NULL;

    EPGE_ENTRY_DBG(("DeleteSockObjs "));

    if((jsockObj != 0) && (fNBSockListHead != NULL))
    {
        if (fNBSockListHead->sockObject == jsockObj)
        {
            /* if first socket object to be deleted*/
            temp_socket_info = fNBSockListHead->next;
            PDfree((void*)fNBSockListHead);
            /*CoreDebug("PDFree %x ",fNBSockListHead);*/
            fNBSockListHead = NULL;
            fNBSockListHead = temp_socket_info;
        }
        else
        {
			prev_socket_info = fNBSockListHead;
            temp_socket_info = fNBSockListHead->next;
            while (temp_socket_info != NULL)
            {
                if(temp_socket_info->sockObject == jsockObj)
                {
                    prev_socket_info->next = temp_socket_info->next;
                    PDfree(temp_socket_info);
                    /*CoreDebug("PDFree %x ",temp_socket_info);*/
                    temp_socket_info = NULL;
                    break;
                }
                prev_socket_info = temp_socket_info;
                temp_socket_info = temp_socket_info->next;
            }
        }
    }

    EPGE_EXIT_DBG(("DeleteSockObjs "));
}


/******************************************************************************
*Function    :  Java_java_net_Socket_natNBSocketRelease
*
*Description :  Wrapper for native conversions.
*
*Parameters  :
*            :    IN :  native Socket reference
*Returns :
*    Jint    :   Java error code
*
*
******************************************************************************/
NATEXPORT jint NATCALL Java_java_net_NBSocket_natNBSocketRelease(NatEnv* env, jobject obj, jint socketID, jobject jsockObj )
{
   STATUS status      = ERROR;

   EPGE_ENTRY_DBG(("NBSocket_natNBSocketRelease "));

   EPGE_DBG(("NBSocket_natNBSocketRelease -> calling DeleteSockObjs"));

   DeleteSockObjs(jsockObj);

   EPGE_DBG(("NBSocket_natNBSocketRelease -> calling APINBSocket_Release"));

#ifdef ENABLE_LP64_SUPPORT
    status = APINBSocket_Release((TAG)((uintptr_t)socketID + (uintptr_t)APIGetMallocBufferBase()));
#else
    status = APINBSocket_Release((TAG)socketID);
#endif

   EPGE_EXIT_DBG(("NBSocket_natNBSocketRelease "));

   return (jint)status;
}

/************************************************************************/
/*                Platform Calls                                        */
/************************************************************************/
/******************************************************************************
*Function    :  java_net_socket_shutdown
*
*Description :  Platform shutdown hook for clearing any open socket sessions.
*               See mchai/platform.c
*
*Parameters  :
*    STATUS  :   IN :   void
*Returns :
*                void
*Note        :
*
******************************************************************************/
void java_net_socket_shutdown()
{
    NBSOCKET_LIST *temp_socket_info = NULL, *temp = NULL;

    EPGE_ENTRY_DBG(("java_net_socket_shutdown "));

    EPGE_DBG(("java_net_socket_shutdown -> calling APISocket_CloseAll"));

    if(fNBSockListHead != NULL)
    {
        temp_socket_info = fNBSockListHead;
        while(temp_socket_info != NULL)
        {
            temp = temp_socket_info ;
            temp_socket_info  = temp_socket_info->next;
            /*CoreDebug(" shutdown PDfree %x ",temp);*/
            PDfree(temp);
            temp = NULL;
        }

        fNBSockListHead = NULL;
    }

    /* iEngine API to close all the Sockets*/
    APISocket_CloseAll();
    EPGE_EXIT_DBG(("java_net_socket_shutdown "));
}


#ifdef FEATURE_SERVERSOCKET_SUPPORT
NATEXPORT jint NATCALL Java_java_net_ServerSocket_natServerSocketCreate(NatEnv* env , jobject obj, jint port)
{
	jint server_socket = 0;
#ifdef ENABLE_LP64_SUPPORT
    server_socket = (jint)((uintptr_t)APIServerSocket_Create(port) - (uintptr_t)APIGetMallocBufferBase());
#else
    server_socket = (jint)APIServerSocket_Create(port);
#endif

	EPGE_DBG(("Java_java_net_ServerSocket_natServerSocketCreate - socket id = %d\n", server_socket));

	return server_socket;
}

NATEXPORT jint NATCALL Java_java_net_ServerSocket_natServerSocketAccept(NatEnv* env , jobject obj, jint sock, jobject client_soc)
{
	STATUS accept_status = ERROR;

	gClientObj = client_soc;

#ifdef ENABLE_LP64_SUPPORT
    accept_status = APIServerSocket_Accept((TAG)((uintptr_t)sock + (uintptr_t)APIGetMallocBufferBase()));
#else
    accept_status = APIServerSocket_Accept((TAG)sock);
#endif

	EPGE_DBG(("Java_java_net_ServerSocket_natServerSocketAccept - accept_status = %d\n", accept_status));

	return (jint)accept_status;
}

NATEXPORT jint NATCALL Java_java_net_ServerSocket_natServerSocketClose(NatEnv* env , jobject obj, jint sock)
{
	STATUS close_status = ERROR;

#ifdef ENABLE_LP64_SUPPORT
    close_status = APIServerSocket_Close((TAG)((uintptr_t)sock + (uintptr_t)APIGetMallocBufferBase()));
#else
    close_status = APIServerSocket_Close((TAG)sock);
#endif

	EPGE_DBG(("Java_java_net_ServerSocket_natServerSocketClose - close_status = %d\n", close_status));

	return (jint)close_status;
}


NATEXPORT void NATCALL Java_java_net_ServerSocket_natAddServerSocketListener(NatEnv* env, jobject obj, jobject listener)
{
	Class         *clsp             = NULL;
	clsp                        = GET_CLASS((Globals *)env, GET_OBJTYPE(listener));

	SSListnermethp = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
	SSlistener = listener;
	genv = env;

	EPGE_DBG(("Java_java_net_ServerSocket_natAddServerSocketListener \n"));

}


NATEXPORT void NATCALL Java_java_net_ServerSocket_natRemoveServerSocketListener(NatEnv* env, jobject obj, jobject listener)
{
	SSListnermethp = NULL;
	SSlistener = 0;

	EPGE_DBG(("Java_java_net_ServerSocket_natRemoveServerSocketListener \n"));

}


STATUS callServerSocketListener(ULONG event, void *payload)
{
	MCError ret = MCErr_exec_method;
	TAG* client_tag = (TAG*)payload;

	EPGE_DBG(("callServerSocketListener \n"));

	JNI_Socket* socket_obj = (JNI_Socket*)GET_OBJPTR(genv,gClientObj);
	JNI_INTEGER *jni_integer_sockid = (JNI_INTEGER*)GET_OBJPTR(genv, socket_obj->obj_sockid);

	jni_integer_sockid->jValue = (ULONG)(*client_tag);
	socket_obj->int_sockid = (ULONG)(*client_tag);

	ret = CallVoidMethod(SSListnermethp,
                         SSlistener,
                         1,     /* 1st param is ref, 2nd is value */
                         3,     /* num params */
                         gClientObj,
                         0,
                         0);
        CheckCallVoidMethodReturn(ret);

	EPGE_DBG(("callServerSocketListener EXIT \n"));


	return OK;



}
#else
NATEXPORT jint NATCALL Java_java_net_ServerSocket_natServerSocketCreate(NatEnv* env , jobject obj, jint port){return -1;}
NATEXPORT jint NATCALL Java_java_net_ServerSocket_natServerSocketAccept(NatEnv* env , jobject obj, jint sock, jobject client_soc){return -1;}
NATEXPORT jint NATCALL Java_java_net_ServerSocket_natServerSocketClose(NatEnv* env , jobject obj, jint sock){return -1;}
NATEXPORT void NATCALL Java_java_net_ServerSocket_natAddServerSocketListener(NatEnv* env, jobject obj, jobject listener){}
NATEXPORT void NATCALL Java_java_net_ServerSocket_natRemoveServerSocketListener(NatEnv* env, jobject obj, jobject listener){}
#endif /* FEATURE_SERVERSOCKET_SUPPORT */


#if (defined _DEBUG  || defined WIN32)

    char flagsbuf[125];
    char* checkflagvalue(int flags)
    {
        memset(flagsbuf, 0, sizeof(flagsbuf));
        switch(flags)
        {
            if( flags & TM_CB_CONNECT_COMPLT)  strcat(flagsbuf, "| CONNECT_COMPLT ");
            if( flags & TM_CB_ACCEPT) strcat(flagsbuf, "| ACCEPT ");
            if( flags & TM_CB_RECV) strcat(flagsbuf, "| RECV ");
            if( flags & TM_CB_RECV_OOB) strcat(flagsbuf, "| RECV_OOB ");
            if( flags & TM_CB_SEND_COMPLT) strcat(flagsbuf, "| SEND_COMPLT ");
            if( flags & TM_CB_REMOTE_CLOSE) strcat(flagsbuf, "| REMOTE_CLOSE ");
            if( flags & TM_CB_SOCKET_ERROR) strcat(flagsbuf, "| SOCKET_ERROR ");
            if( flags & TM_CB_RESET) strcat(flagsbuf, "| RESET ");
            if( flags & TM_CB_CLOSE_COMPLT)strcat(flagsbuf,  "| CLOSE_COMPLT ");
            if( flags & TM_CB_WRITE_READY) strcat(flagsbuf,  "| WRITE_READY ");
        }
        return flagsbuf;
    }

#endif /* #if (defined _DEBUG  || defined WIN32) */

#else

NATEXPORT jint NATCALL Java_java_net_InetSocketAddress_natGetAddrsByName(NatEnv* env , jobject obj, jstring jhostname, jobject jaddress) { return -1; }
NATEXPORT void NATCALL Java_java_net_NBSocket_natAddNBSocketListener(NatEnv* env, jobject obj, jobject listener, jint flags, jobject jsockObj) {}
NATEXPORT jint NATCALL Java_java_net_NBSocket_natConvertNBSocketErrorCode(NatEnv* env, jobject jthis, jint jErrCode) { return -1; }
NATEXPORT jint NATCALL Java_java_net_NBSocket_natGetNBSocketErrorCode(NatEnv* env, jobject jthis, jobject jsockObj)  { return -1; }
NATEXPORT jint NATCALL Java_java_net_NBSocket_natNBSocketClose(NatEnv* env, jobject obj, jboolean jcloseState, jint socketID)  { return -1; }
NATEXPORT jint NATCALL Java_java_net_NBSocket_natNBSocketRelease(NatEnv* env, jobject obj, jint socketID, jobject jsockObj ) { return -1; }
NATEXPORT jint NATCALL Java_java_net_NBSocket_natNBsocketConnect(NatEnv* env, jobject jthis, jstring jhostname, jint jport, jobject jsocketID, jobject jsockObj, jint jinterestedFlags) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyInputStream_natSocketRead(NatEnv* env, jobject obj, jbyteArray jreadBuff, jint joffset, jint jreadBuffLen, jint socketID, jobject jobjBytesRead) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyInputStream_natSocketReadAvailable(NatEnv* env , jobject obj, jint socketID) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyOutputStream_natSocketflush(NatEnv* env , jobject obj, jint socketID) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_00024MyOutputStream_natSocketwrite(NatEnv* env , jobject obj, jbyteArray jwriteBuff, jint joffSet, jint jwriteLen, jint socketID) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_natSocketClose(NatEnv* env, jobject obj, jboolean jcloseState, jint socketID) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_natSocketGetLocalPort(NatEnv* env, jobject obj, jint socketID) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_natSocketGetPeerPort(NatEnv* env, jobject obj, jint socketID) { return -1; }
NATEXPORT jint NATCALL Java_java_net_Socket_natsocketConnect(NatEnv* env, jobject jthis, jstring jhostname, jint jport, jint jtimeOut, jobject jsocketID) { return -1; }
NATEXPORT void NATCALL Java_java_net_Socket_netSetSoTimeout(NatEnv* env, jobject obj, jint jTimeOutVal, jint socketID) {}
/*void java_net_socket_shutdown(){}
STATUS NBSocketHandler(ULONG event, void *payload){}*/

#endif /*FEATURE_IP_SUPPORT*/



