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
*  Project Name        :  iTv Engine
*  Task/Module Name    :  Socket API Header
*  File Name           :  api_soc.h
*  Author              :  Amit Sharma
*  Originated          :  3rd Oct 2006
*  Description         :  This file contains various Socket related
*                         declarations for iTVEngine Components.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   amits  $$Date:   Jan 05 2007 16:17:58  $
*
******************************************************************************/

#ifndef __API_SOC_H__
#define __API_SOC_H__

/*********************************************************************************************
*                                   Socket Exception error code                              *
**********************************************************************************************/
/* Equivalent to static final variables in Socket class of java.net and JScript Socket Object */

/*********************************************************************************************
*                               General Errors                                               *
*********************************************************************************************/

/** Indicates that there is no error in Socket related operation */
#define SOCKET_STATUS_OK                     (USHORT)(0)

/** An exception code to signal that an error has occured */
/*IMPORTANT: Error code must remain as ERROR */
#define SOCKET_ERROR_UNKNOWN                (USHORT)(0xFFFF)

/** An exception code to signal that the arguments are incorrect for Socket related operations */
#define SOCKET_ERROR_INVALID_PARAM          (USHORT)(0x4002)

/** An exception code to signal that the requested operation is not supported by this Socket implementation */
#define SOCKET_ERROR_FEATURE_NOT_SUPPORTED  (USHORT)(0x4003)

/** An exception code to signal that the requested operation is failed */
#define SOCKET_ERROR_OPERATION_FAILED       (USHORT)(0x4004)

/*******************************************************************************************/
/*                              Network Related Errors                                     */
/*******************************************************************************************/

/** An exception code to signal that no Ethernet connection is available for Socket Interface */
#define SOCKET_ERROR_NO_NETWORK_CONN        (USHORT)(0x4011)

/** An exception code to signal that the operation is aborted because of time out for Socket related operations */
#define SOCKET_ERROR_OPERATION_TIMEOUT      (USHORT)(0x4012)

/** An exception code to signal that the IP address of host could not be determined for Sockete related operations */
#define SOCKET_ERROR_UNKNOWN_HOST_ADDR      (USHORT)(0x4013)

/** An exception code to signal that the port number of host is not avaliable for Sockete related operations */
#define SOCKET_ERROR_PORT_NOT_AVALABLE      (USHORT)(0x4014)

#define SOCKET_OPERATION_INPROGRESS         (USHORT)(0x4015)

/*******************************************************************************************/
/*                              Socket Operation related Errors                            */
/*******************************************************************************************/

/** An exception code to signal that the operation is aborted because of time out for Socket related operations */
#define SOCKET_ERROR_INVALID_OPERATION      (USHORT)(0x4021)

/** An exception code to signal that an error occurred while attempting to connect a socket to a remote address and port.*/
#define SOCKET_ERROR_CONNECT                (USHORT)(0x4022)

/** Signals that the connection was refused by the server (E_CONNREFUSED) */
#define SOCKET_ERROR_CONN_REFUSED           (USHORT)(0x4023)


/****************************************************************************
 *                      Comiler Definations                                 *
 ****************************************************************************/

/***********************************
 Constants
************************************/

#define  SOCKET_NO_MEMORY (USHORT)(0x1000)

#define  MAX_DOMAIN_NAME_LEN      (255)  /* including null-termination */

#define  MAX_LONG_LEN             (0x7FFFFFFF)

#define  MAX_USHORT_LEN           (0xFFFF)

#define  IPV4_LEN                 (16)

#ifdef FEATURE_SERVERSOCKET_SUPPORT
#define DEFAULT_PORT               (8000)
#endif

/****************************************************************************
 *                      Enum definitions                                 *
 ****************************************************************************/

/****************************************************************************
 *                      Data structure required                             *
 ****************************************************************************/

/* net path */
typedef struct _net_info
{
  UBYTE host_id[MAX_DOMAIN_NAME_LEN]; /* server identity - either in form of domain name or ip address */
  USHORT port;                        /* connecting port */
  UBYTE *p_relativeUli;
}NET_INFO;

/*
 * This link list stores Socket Descriptor to keep track of number of
 * Socket created
 */
typedef struct _socket
{
    TAG              socketTAG;    /* Tag for the SocketID */
    struct _socket   *next;

}SOCKET_ID_INFO;

/* socket session details */
typedef struct socket_session_info
{
  ULONG          length;             /* length of buffer */
  ULONG          byte_count;         /* current index to buffer */
  LONG           connect_time_out;   /* Time Out Value for connect operation */
  LONG           read_time_out;      /* Time Out Value for read operation */
  int            sock_num;           /* socket used for the session */
  UBYTE          *buffer_ptr;        /* buffer pointer associated with buffer tag */
  STATUS         last_error;         /* Last error code */
  BOOLEAN        close_sock_pending; /* indicates closure of socket is pending */
  ULONG          sockObj;
}SOCKET_SESSION_INFO;

/****************************************************************************
 *                      Function Declerations                               *
 ****************************************************************************/

/* These functions are used in Socket.java native calls and Socket JavaScript Objects */

 STATUS APISocket_CreateByHostName(TAG *socketID,UBYTE *hostname , USHORT port);
 STATUS APISocket_Connect(TAG *socketID, UBYTE *hostname, USHORT port, LONG timeOut);
 STATUS APISocket_Close(TAG socketID, BOOLEAN closeState);
 STATUS APISocket_ReadBuff(TAG socketID, UBYTE *readBuff, USHORT readBuffLen, LONG *bytesRead);
 STATUS APISocket_ReadAvailable(TAG socketID, ULONG *rdAvail);
 STATUS APISocket_ReadSetSoTimeout(TAG socketID, LONG timeOutVal);
 STATUS APISocket_flush(TAG socketID);
 STATUS APISocket_WriteBuff(TAG socketID, UBYTE *writeBuff, USHORT writeLen, LONG *bytesWritten);
 STATUS APISocket_GetWriteBufferLength(TAG socketID, unsigned char *sndbufval, int *sndbufvallen);
 void   APISocket_CloseAll(void);

/* These functions are used in the InetSocketAddress.java native calls and Socket JavaScript Objects */

 STATUS APISocket_GetAddrsByName(UBYTE *hostname, ULONG *address);
 STATUS APISocket_GetLastError(TAG socketID, USHORT *errorCode);
 STATUS APISocket_GetPeerPort(TAG socketID, USHORT *remotePortNum);
 STATUS APISocket_GetLocalPort(TAG socketID, USHORT *localPortNum);
 STATUS APISocket_ConvertStatusToSocketErrorCode(STATUS status);

/* Non-Blocking related APIs */
 STATUS APINBSocket_Connect(TAG *socketID, UBYTE *hostname, USHORT port, ULONG Sockobj, int iInterested_Flags);
 STATUS APINBSocket_Close(TAG socketID, BOOLEAN closeState);
 STATUS APINBSocket_Release(TAG socketID);
 STATUS APINBSocket_GetSocketErrorCode(ULONG sockObj);
 ULONG  APINBSocket_GetSocketObject(int sockNum);
 void   APINBSocket_UpdatethelastError (ULONG sockObj, int errcode);

#ifdef FEATURE_SERVERSOCKET_SUPPORT
TAG APIServerSocket_Create(int port_num);
STATUS APIServerSocket_Accept(TAG server_socket);
STATUS APIServerSocket_Close(TAG server_socket);
#endif
 

 #endif /* __API_SOC_H__ */

