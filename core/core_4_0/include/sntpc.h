/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     : Simple Network Time Protocol Client
*  File Name            : sntpc.h
*  Author               : Arjun Kumar B.
*  Originated           : 21 January 2008
*
*  Description          : SNTPClient Interface Header.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 21 2008 15:12:10  $
*
******************************************************************************/

#ifndef _SNTPC_H
#define _SNTPC_H


#include <time.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdtlog.h"
#endif /* ENABLE_FAST_DEBUG_TRACES */
#ifdef _WINDOWS

#ifndef TYPE_H
typedef unsigned char UBYTE; /* Unsigned 8 bit quantity */
#ifndef _INC_WINDOWS
typedef signed char BYTE;    /* Signed 8 bit quantity */
#endif
typedef unsigned short int USHORT; /* Unsigned 16 bit quantity  */
typedef signed short int  SHORT;   /* Signed   16 bit quantity  */
typedef unsigned long int ULONG;   /* Unsigned 32 bit quantity  */
#ifndef _INC_WINDOWS
typedef signed long  int  LONG;    /* Signed   32 bit quantity  */

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifndef __wtypes_h__
typedef enum boolean
{
    FALSE = 0,
    TRUE  = 1
} BOOLEAN;
#endif /* __wtypes_h__ */
#endif
#endif


/* Update changes in this block,
   correspondingly into apirtc.h under #if _SNTPC_H*/

#else

#include "type.h"
#include "apitype.h"
#include "apirtc.h"

#endif /* _WINDOWS */


#define MAX_NUM_CONCURRENT_TIME_REQUESTS (4)

/* SNTPC Events notified to the callback */
#define EV_SNTPC_START_STATUS (0x100000)
#define EV_SNTPC_STOP_STATUS (0x100001)
#define EV_SNTPC_TIME_UPDATE (0x100002)
#define EV_SNTPC_TIMED_OUT (0x100003)

typedef enum _sntpc_status
{
    SNTPC_STATUS_ERROR = -1,
    SNTPC_STATUS_OK = 0,
    SNTPC_STATUS_ASYNCHRONOUS,
    SNTPC_STATUS_TIMEOUT,
    SNTPC_STATUS_INTERNAL_ERROR,
    SNTPC_STATUS_NOT_SUPPORTED,
    SNTPC_STATUS_INVALID_VERSION,
    SNTPC_STATUS_INVALID_ARGUMENT,
    SNTPC_STATUS_INIT_CREATE_THREAD_FAILURE,
    SNTPC_STATUS_INIT_CREATE_TASK_FAILURE,
    SNTPC_STATUS_INIT_CREATE_SOCKET_FAILURE,
    SNTPC_STATUS_INIT_CREATE_MSG_QUEUE_FAILURE,
    SNTPC_STATUS_CLIENT_NOT_STARTED,
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */    
    SNTPC_STATUS_CLOSE_SOCKETS,    
    SNTPC_STATUS_MSG_POST_FAILURE
}SNTPC_STATUS;

typedef struct
{
    STATUS status;
}SNTPC_PL_SYNC_RETURN;

/* Callback */
typedef LONG (*SNTPC_TIME_LISTENER_CB)(ULONG event,
                                   void *payload,
                                   SNTPC_STATUS status);


/*
 Description
     1) Initialises SNTP Client internal data structures
     2) Creates the SNTPC task.
     3) Create the socket.
*/
SNTPC_STATUS SNTPCInitialize(void);


/*
 Description
     1) CLoses all the SNTP Client sockets
     2) Terminates the SNTPC task.
*/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
USHORT SNTPCCloseSockets(void);

/*
 Description:
    1) If the caller wants the SNTPC client to query time from the server, only
       when it requests, then this API can be used, by supplying the server details.
       This can be called without SNTPClientStart(). The API would return
       SNTPC_STATUS_ASYNCHRONOUS and call the callback with the time obtained from
       the server.
    2) When called with server_details = NULL & callback = NULL,
       the API returns the current time, if SNTPCStart() had been called. (SUPPORTED)
    3) When SNTPClientStart() with NULL listener is specified this function might
       be useful to get the time, whenever the caller requires in the above mentioned
       way (2) (SUPPORTED)
*/
SNTPC_STATUS SNTPCGetTime(struct tm *local_time,
                          GENERIC_SNTP_SERVER_DETAILS *server_details,
                          SNTPC_TIME_LISTENER_CB callback);

/*
 Description:
    1) The caller can ask the SNTPC to start with the supplied server configuration
       information, which specifies the server IP address, port, timeout and retries
       and the server's mode of operation.
    2) For unicast mode of operation, multiple servers can be specified and the server
       selection algorithm can be configurable by the caller.
    3) The API triggers the SNTPC to start polling the time server at the specified poll
       interval and update the caller by calling the callback whenever time is obtained
       from the server. If callback is NULL, then the client updates its internal data
       structures and the caller can call SNTPCGetTime() to query time.
*/
SNTPC_STATUS SNTPCStart( SNTPC_CONFIG *sntpc_config, SNTPC_TIME_LISTENER_CB listener_cb);

/*
 Description:
    1)Checks weather SNTPCStart() is invoked or not and clears the global sntpc_data.
*/
SNTPC_STATUS SNTPCStop(void);

/* Used to update the value of f_sntpc_initialised */
void UpdateSNTPCvariable(BOOLEAN value);

USHORT SNTPCCloseDataSocket(void);
void ResetSntpcInitialisedFlag(void);
STATUS CreateSntpcSocket(void);
#ifdef ENABLE_LP64_SUPPORT
SNTPC_STATUS RegisterSocketCallback(int32_t sock);
#else
SNTPC_STATUS RegisterSocketCallback(LONG sock);
#endif /* ENABLE_LP64_SUPPORT */

#endif /* _SNTPC_H */


