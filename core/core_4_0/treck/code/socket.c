/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.5
*  Task/Module Name    :    Socket API module
*  File Name           :    socket.c
*  Author              :    R.Mckee
*  Originated          :
*
*  Description         :    Applications interface to socket layer.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.6  $$Author:   CERQUEIA  $$Date:   03 Feb 2003 15:59:14  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* general includes */
#include "ucos.h"

/* HDI includes */
#include "type.h"

/* API includes */
#include "apievent.h"
#include "apitype.h"
#include "coretask.h"
#include "extsock.h"

/* Intermodules includes */

/* Intramodules includes */
#include "trsystem.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trglobal.h"
#include "trdebug.h"
#include "ip_stack_type.h"

extern IP_STACK_TYPE g_ip_stack_type;

#define NO_OF_TASKS (256) /* no of tasks in OS (same as OS_MAX_TASKS) */

/* number of attempts and wait ticks for when sending socket notification to app */
#define API_WAIT_TICKS      (5)
#define API_TRY_TIMES       (3)

static int ip_task_errno[NO_OF_TASKS]; /* ip errno value for each uC/OS task */

/*
 * Nearest appropriate IP Error codes mapped to Treck error codes,
 */
static const UBYTE ipTreckBaseError[28] =
{
  E_PERM,              /* TM_EPERM           (TM_ERR_BASE+1)  */
  E_NOENT,             /* TM_ENOENT          (TM_ERR_BASE+2)  */
  E_PERM,              /* TM_ESRCH           (TM_ERR_BASE+3)  */
  E_PERM,              /* TM_EINTR           (TM_ERR_BASE+4)  */
  E_IO,                /* TM_EIO             (TM_ERR_BASE+5)  */
  E_NXIO,              /* TM_ENXIO           (TM_ERR_BASE+6)  */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+7)  */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+8)  */
  E_BADF,              /* TM_EBADF           (TM_ERR_BASE+9)  */
  E_PERM,              /* TM_ECHILD          (TM_ERR_BASE+10) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+11) */
  E_NOPKTS,            /* TM_ENOMEM          (TM_ERR_BASE+12) */
  E_ACCESS,            /* TM_EACCES          (TM_ERR_BASE+13) */
  E_FAULT,             /* TM_EFAULT          (TM_ERR_BASE+14) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+15) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+16) */
  E_PERM,              /* TM_EEXIST          (TM_ERR_BASE+17) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+18) */
  E_NODEV,             /* TM_ENODEV          (TM_ERR_BASE+19) */
  E_PERM,              /* TM_ENOTDIR         (TM_ERR_BASE+20) */
  E_PERM,              /* TM_EISDIR          (TM_ERR_BASE+21) */
  E_INVAL,             /* TM_EINVAL          (TM_ERR_BASE+22) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+23) */
  E_MFILE,             /* TM_EMFILE          (TM_ERR_BASE+24) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+25) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+26) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+27) */
  E_PERM               /* TM_ENOSPC          (TM_ERR_BASE+28) */

};

static const UBYTE ipTreckNetError[31] =
{
  E_WOULDBLOCK,        /* TM_EWOULDBLOCK     (TM_ERR_BASE+35) */
  E_INPROGRESS,        /* TM_EINPROGRESS     (TM_ERR_BASE+36) */
  E_INPROGRESS,        /* TM_EALREADY        (TM_ERR_BASE+37) */
  E_NOTSOCK,           /* TM_ENOTSOCK        (TM_ERR_BASE+38) */
  E_DESTADDREQ,        /* TM_EDESTADDRREQ    (TM_ERR_BASE+39) */
  E_OUTPUTFULL,        /* TM_EMSGSIZE        (TM_ERR_BASE+40) */
  E_OPNOTSUPPORT,      /* TM_EPROTOTYPE      (TM_ERR_BASE+41) */
  E_NOPROTOOPT,        /* TM_ENOPROTOOPT     (TM_ERR_BASE+42) */
  E_NOPROTOOPT,        /* TM_EPROTONOSUPPORT (TM_ERR_BASE+43) */
  E_TNOSUPPORT,        /* TM_ESOCKTNOSUPPORT (TM_ERR_BASE+44) */
  E_OPNOTSUPPORT,      /* TM_EOPNOTSUPP      (TM_ERR_BASE+45) */
  E_AFNOSUPPORT,       /* TM_EPFNOSUPPORT    (TM_ERR_BASE+46) */
  E_AFNOSUPPORT,       /* TM_EAFNOSUPPORT    (TM_ERR_BASE+47) */
  E_ADDRINUSE,         /* TM_EADDRINUSE      (TM_ERR_BASE+48) */
  E_ADDRNOTAVAIL,      /* TM_EADDRNOTAVAIL   (TM_ERR_BASE+49) */
  E_NETDOWN,           /* TM_ENETDOWN        (TM_ERR_BASE+50) */
  E_NETUNREACH,        /* TM_ENETUNREACH     (TM_ERR_BASE+51) */
  E_NOTCONN,           /* TM_ENETRESET       (TM_ERR_BASE+52) */
  E_NOTCONN,           /* TM_ECONNABORTED    (TM_ERR_BASE+53) */
  E_NOTCONN,           /* TM_ECONNRESET      (TM_ERR_BASE+54) */
  E_NOPKTS,            /* TM_ENOBUFS         (TM_ERR_BASE+55) */
  E_ISCONN,            /* TM_EISCONN         (TM_ERR_BASE+56) */
  E_NOTCONN,           /* TM_ENOTCONN        (TM_ERR_BASE+57) */
  E_SHUTDOWN,          /* TM_ESHUTDOWN       (TM_ERR_BASE+58) */
  E_PERM,              /* TM_ETOOMANYREFS    (TM_ERR_BASE+59) */
  E_TIMEDOUT,          /* TM_ETIMEDOUT       (TM_ERR_BASE+60) */
  E_CONNREFUSED,       /* TM_ECONNREFUSED    (TM_ERR_BASE+61) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+62) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+63) */
  E_PERM,              /* NOT USED           (TM_ERR_BASE+64) */
  E_NETUNREACH         /* TM_EHOSTUNREACH    (TM_ERR_BASE+65) */

};

static const UBYTE ipTreckExtError[8] =
{
/* Error extensions to handle ICMP errors */
  E_NETUNREACH,        /* TM_EXT_EHOSTUNREACH (TM_EXT_ERROR_BASE+1) */
  E_PERM,              /* TM_EXT_SRCQNCH      (TM_EXT_ERROR_BASE+2) */
  E_PERM,              /* TM_EXT_TTLTRANSIT   (TM_EXT_ERROR_BASE+3) */
  E_PERM,              /* TM_EXT_TTLREASS     (TM_EXT_ERROR_BASE+4) */

/* Additional error codes for FTP server application program interface */
  E_PERM,              /* TM_ENOTLOGIN        (TM_EXT_ERROR_BASE+5) */
  E_PERM,              /* TM_ESERVERTEMP      (TM_EXT_ERROR_BASE+6) */
  E_PERM,              /* TM_ESERVERPERM      (TM_EXT_ERROR_BASE+7) */
  E_PERM               /* TM_ESERVERSYNC      (TM_EXT_ERROR_BASE+8) */
};


/******************************************************************************
 *  Function Name : getIPerror
 *
 *  Description   : Maps Treck error code to API IP error code.
 *
 *  Input Params  : treck error code
 *  Output Params : none
 *  Returns       : error code (0 if no error)
 ******************************************************************************/
static int getIPerror( int errorCode )
{
  int ipError = TM_ENOERROR;

  if (errorCode > TM_ERR_BASE)
  {
    if (errorCode <= TM_ERR_IO_LAST)
/* First set of errors */
    {
      ipError = ipTreckBaseError[errorCode - (TM_ERR_BASE + 1)];
    }
    else
    {
      if (errorCode >= TM_EWOULDBLOCK)
      {
        if (errorCode <= TM_ERR_BASE_LAST)
/* Network errors */
        {
          ipError = ipTreckNetError[errorCode - TM_EWOULDBLOCK];
        }
        else
        {
          if (errorCode > TM_EXT_ERROR_BASE)
          {
            if (errorCode <= TM_EXT_ERROR_LAST)
            {
/* Extended errors (for ICMP, and FTP server application program interface) */
              ipError = ipTreckExtError[errorCode - (TM_EXT_ERROR_BASE + 1)];
            }
          }
        }
      }
    }
  }

  return (ipError);
}


/******************************************************************************
 *  Function Name : GetSocketError
 *
 *  Description   : This function provides a wrapper for the Treck
 *                  tfGetSocketError() function,
 *                  The Treck error codes are remapped to those in
 *                  socket.h
 *
 *  Input Params  : socket number
 *  Output Params : none
 *  Returns       : error code (0 if no error)
 ******************************************************************************/
int GetSocketError(int socket_info)
{
  int errorCode;

  /* Map the Treck error code to those in socket.h */
  errorCode = getIPerror(tfGetSocketError(socket_info));

  return (errorCode);
}


/******************************************************************************
 *  Function Name : InitIpTaskErrno
 *
 *  Description   : Initialises the IP error code for all tasks.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void InitIpTaskErrno(void)
{
  int i;

  for (i = 0; i < NO_OF_TASKS; i++)
  {
    ip_task_errno[i] = TM_ENOERROR;
  }
}


/******************************************************************************
 *  Function Name : IpSetLastError
 *
 *  Description   : This function records the last TRECK socket error for the
 *                  running task.
 *
 *  Input Params  : Treck error code
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void IpSetLastError(int errorCode)
{
  ip_task_errno[OSGetTaskID()] = errorCode;
  if ((errorCode != TM_EINPROGRESS) &&
      (errorCode != TM_EWOULDBLOCK) &&
      (errorCode != TM_ENOERROR))
  {
    DEBUG_ERROR("IpSetLastError : task, error = ", EBS_INT2, OSGetTaskID(), errorCode);
  }
}


/******************************************************************************
 *  Function Name : IpGetLastError
 *
 *  Description   : This function returns the last socket error recorded for
 *                  the running task.
 *                  The Treck error codes are remapped to those in
 *                  socket.h
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : error code (0 if no error)
 ******************************************************************************/
int IpGetLastError(void)
{
  int errorCode;

  /* Map the Treck error code to those in socket.h */
  errorCode = getIPerror(ip_task_errno[OSGetTaskID()]);
  if ((errorCode != E_INPROGRESS) &&
      (errorCode != E_NOERROR))
  {
    DEBUG_ERROR("IpGetLastError : task, error = ", EBS_INT2, OSGetTaskID(), errorCode);
  }

  return (errorCode);
}


/******************************************************************************
 *  Function Name : IpClearLastError
 *
 *  Description   : This function clears the socket error code for the
 *                  running task;
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void IpClearLastError(void)
{
  ip_task_errno[OSGetTaskID()] = TM_ENOERROR;
}


/******************************************************************************
 *  Function Name : IpGetPeerName
 *
 *  Description   : Gets the peer Ip address and port
 *
 *  Input Params  : socket - The socket number returned by socket()
 *                  peer_addr - Pointer to store address info in
 *  Output Params : none
 *  Returns       : 0 - success, -1 error
 ******************************************************************************/
int IpGetPeerName(int socket_info, PSOCKADDR peer_addr)
{
  int addr_size = sizeof(struct sockaddr_in);

  return (getpeername(socket_info, (PSOCKADDR)peer_addr, &addr_size));
}


/****************************************************************************
 *
 *  Function Name : ioctlsocket
 *  Description   : Set blocking options/
 *                  Get number of bytes available for read
 *                  Determine space available in buffer for non blocking write
 *
 *  Input Params  : socket    -   The socket number returned by socket()
 *                  command   -   Command to be performed
 *                  argp      -   Turns blocking on and off for FIONBIO
 *                                Returns number of bytes for FIONREAD/FIONWRITE
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : 0 - success, -1 error
 *
 ******************************************************************************/
int ioctlsocket(int socket_info, long command, unsigned long *argp)
{
  /* Although third arg high bits will be lost on anything bigger than 32bit
     processors this is not a problem as all arguments are always less than
     32bits for tfIoctl()  */

  /* Call the real function */
  return (tfIoctl(socket_info, command, (int*)argp));
}


/****************************************************************************
 *
 *  Function Name : send
 *  Description   : Send data. RTIP function has the buffer arg as const.
 *                    Treck potentially alters the pointer for non blocking
 *                    TCP sends, where there is not enough space in the
 *                    send buffer.
 *                    <TODO> for now we just ignore that the pointer has
 *                    changed.
 *
 *  Input Params  : socket    -    Socket returned by socket()
 *                    buffer    -    Data to be sent
 *                    buflen    -    Number of bytes to be sent
 *                    flags    -    Control flags.
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : Number of bytes sent or -1 on error
 *
 ******************************************************************************/
int send(int socket_info, PFCCHAR buffer, int buflen, int flags)
{
  PFCHAR tmp_ptr;

  /* pointing at start of buffer */
  tmp_ptr = (PFCHAR)buffer;

  /* Call renamed Treck send function */
  return (tr_send(socket_info, tmp_ptr, buflen, flags));
}


/******************************************************************************
 *  Function Name : closesocket
 *
 *  Description   : This function provides a wrapper for the Treck
 *                  tfClose() function,
 *
 *  Input Params  : socket  - socket to be closed
 *  Output Params : none
 *  Returns       : error code (0 if no error)
 ******************************************************************************/
int closesocket(int socket_info)
{
  return tfClose(socket_info);
}

/* remove treck network byte order macros and define API global functions */
#ifdef CDI
#undef treck_ntohl
#undef treck_ntohs
#undef treck_htonl
#undef treck_htons
#else
#undef ntohl
#undef ntohs
#undef htonl
#undef htons
#endif
/******************************************************************************
 *  Function Name : ntohs
 *
 *  Description   : converts word from network order
 *                  (big-endian) to host order (either-endian).
 *
 *  Input Params  : word
 *  Output Params : none
 *  Returns       : word
 ******************************************************************************/
#ifdef CDI
word treck_ntohs(word w)
#else
word ntohs(word w)
#endif
{
#ifdef TM_LITTLE_ENDIAN
  return (((w>>8) & 0xffU) | ((w<<8) & 0xff00U));
#else
  return (w);
#endif /* TM_LITTLE_ENDIAN */
}

/******************************************************************************
 *  Function Name : htons
 *
 *  Description   : converts word from host order
 *                  (either-endian) to network order (big-endian).
 *
 *  Input Params  : word
 *  Output Params : none
 *  Returns       : word
 ******************************************************************************/
#ifdef CDI
word treck_htons(word w)
#else
word htons(word w)
#endif
{
#ifdef CDI
  return (treck_ntohs(w));
#else
  return (ntohs(w));
#endif
}

/******************************************************************************
 *  Function Name : ntohl
 *
 *  Description   : converts dword from network order
 *                  (big-endian) to host order (either-endian).
 *
 *  Input Params  : dword
 *  Output Params : none
 *  Returns       : dword
 ******************************************************************************/
#ifdef CDI
dword treck_ntohl(dword dw)
#else
dword ntohl(dword dw)
#endif
{
#ifdef TM_LITTLE_ENDIAN

  return (((dw>>24) & TM_UL(0xff))
         |((dw>>8)  & TM_UL(0xff00))
         |((dw<<8)  & TM_UL(0xff0000))
         |((dw<<24) & TM_UL(0xff000000)));

#else
  return (dw);
#endif /* TM_LITTLE_ENDIAN */
}

/******************************************************************************
 *  Function Name : htonl
 *
 *  Description   : converts dword from host order
 *                  (either-endian) to network order (big-endian).
 *
 *  Input Params  : dword
 *  Output Params : none
 *  Returns       : dword
 ******************************************************************************/
#ifdef CDI
dword treck_htonl(dword dw)
#else
dword htonl(dword dw)
#endif
{
#ifdef CDI
  return (treck_ntohl(dw));
#else
  return (ntohl(dw));
#endif
}


/******************************************************************************
 *  Function Name : fdSet
 *
 *  Description   : calls treck FD_SET macro which inserts an entry in fd list
 *
 *  Input Params  : socket  - socket to be inserted in fd list
 *                  fd      - list which contains entry to be inserted
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void fdSet(int socket_info, PFDSET fd)
{
  FD_SET(socket_info,fd);
}

/******************************************************************************
 *  Function Name : fdClr
 *
 *  Description   : calls treck FD_CLR macro which deletes entry from fd list
 *
 *  Input Params  : socket  - socket to be deleted from fd list
 *                  fd      - list which contains entry to be deleted
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void fdClr(int socket_info, PFDSET fd)
{
  FD_CLR(socket_info,fd);
}

/******************************************************************************
 *  Function Name : fdIsset
 *
 *  Description   : calls treck FD_ISSET macro to check if socket is in list
 *
 *  Input Params  : socket  - socket to search for
 *                  fd      - list which should be scanned
 *  Output Params : none
 *  Returns       : Nonzero if socket is in list, otherwise, returns 0.
 ******************************************************************************/
int fdIsset(int socket_info, PFDSET fd)
{
  return ((int) FD_ISSET(socket_info,fd));
}

/******************************************************************************
 *  Function Name : fdZero
 *
 *  Description   : calls treck FD_ZERO macro which clears all entries in list
 *
 *  Input Params  : fd - list which should be cleared
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void fdZero(PFDSET fd)
{
  FD_ZERO(fd);
}


/******************************************************************************
 *  Function Name : SocketCallbackFunction
 *
 *  Description   : Socket callback function. This function is called on
 *                  completion of one or more registered socket events.
 *
 *  Input Params  : socket         - socket on which event has occurred
 *                  user_param_ptr - contains event queue to send event to
 *                  flags          - events that have occurred
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/

static void SocketCallbackFunction(int      socket_info,
                                   void     *user_param_ptr,
                                   int      flags )
{
    OS_EVENT * volatile event_queue;
    PL_SOCKET_NOTIFY  socket_notify = {0};
    volatile OS_STATUS err;

    /* event queue is stored in user parameter argument */
    event_queue = user_param_ptr;

    /* construct event */
    socket_notify.s           = socket_info;
    socket_notify.event_flags = flags;

    socket_notify.errcode = GetSocketError(socket_info);
    IpClearLastError();

    /* inform application */
    err = OSQEasyPostDlyLoop(&socket_notify, sizeof(socket_notify), event_queue, IP_TASK, APP_TASK,
                       EV_SOCKET_NOTIFY, API_WAIT_TICKS, API_TRY_TIMES);

}


/******************************************************************************
 *  Function Name : SocketRegisterEvent
 *
 *  Description   : This function permits the calling task to request that an
 *                  event relating to the state of a specified socket be posted
 *                  onto a specified event queue.
 *
 *  Input Params  : s           - Previously obtained socket
 *                  event_flags - Logical OR of the event conditions
 *                  queue       - Event queue to post socket event back to
 *
 *  Output Params : none
 *  Returns       : OK or ERROR
 ******************************************************************************/

int SocketRegisterEvent(const int s,
                        const int event_flags,
                        const OS_EVENT *queue)
{
    int ret_status = ERROR;

	if(NULL == queue)
	{
		return (ILLEGAL_PARAMETER);
	}
	
    /* ULive01115466: register socket for callback with SAL. User parameter is set to event queue */
    if ( sal_register_socket_cb_param(s, SocketCallbackFunction, (void*)queue, event_flags) == 0)
    {
        ret_status = OK;
    }

    return (ret_status);
}

#ifndef CDI
#ifdef ENABLE_IPV6_SUPPORT
#error IPV6 on HDI is not supported!!!
#endif
#endif

#ifdef CDI
static SAL_SOCKET_IF_CLASS sal_treck_socket_class = {
                                                        (SAL_FDSET)treck_fdset,
                                                        (SAL_FDCLR)treck_fdclr,
                                                        (SAL_FDISSET)treck_fdisset,
                                                        (SAL_FDZERO)treck_fdzero,

                                                        (SAL_HTONS)htons,
                                                        (SAL_NTOHS)ntohs,
                                                        (SAL_HTONL)htonl,
                                                        (SAL_NTOHL)ntohl,

                                                        (SAL_GETLASTERROR)treck_getlasterror,
                                                        (SAL_CLEARLASTERROR)treck_clearlasterror,
                                                        (SAL_GETPEERNAME)treck_ipgetpeername,
                                                        (SAL_GETSOCKNAME)treck_getsockname,
                                                        (SAL_GETWAITINGBYTES)treck_getwaitingbytes,

                                                        (SAL_GETSOCKETERROR)treck_getsocketerror,

                                                        (SAL_CLOSESOCKET)treck_closesocket,
                                                        (SAL_CREATE_SOCKET)treck_socket,
                                                        (SAL_LISTEN)treck_listen,
                                                        (SAL_ACCEPT)treck_accept,
                                                        (SAL_CONNECT)treck_connect,
                                                        (SAL_SEND)treck_send,
                                                        (SAL_RECV)treck_recv,
                                                        (SAL_IOCTLSOCKET)treck_ioctlsocket,

                                                        (SAL_SELECT)treck_select,
                                                        (SAL_SENDTO)treck_sendto,
                                                        (SAL_RECVFROM)treck_recvfrom,

                                                        (SAL_SETSOCKOPT)treck_setsockopt,
                                                        (SAL_GETSOCKOPT)treck_getsockopt,
                                                        (SAL_BIND)treck_bind,
                                                        (SAL_INET_ADDR)treck_inet_addr,
                                                        (SAL_INET_ATON)treck_inet_aton,
                                                        (SAL_INET_NTOA)treck_inet_ntoa,
                                                        (SAL_REGISTER_SOCKET_CB)treck_register_socket_cb,
                                                        NULL,
                                                        NULL,
                                                        (SAL_GETHOSTBYNAME)treck_gethostbyname,
                                                        (SAL_SETHOSTBYNAME)treck_sethostbyname,
                                                        (SAL_REGISTER_SOCKET_CB_PARAM)treck_register_socket_cb_param,
#ifdef ENABLE_IPV6_SUPPORT
                                                        NULL,  
                                                        NULL,
                                                        NULL,
                                                        NULL
#endif
                                                    };
#else
static SAL_SOCKET_IF_CLASS sal_treck_socket_class = {
                                                        (SAL_FDSET)fdSet,
                                                        (SAL_FDCLR)fdClr,
                                                        (SAL_FDISSET)fdIsset,
                                                        (SAL_FDZERO)fdZero,

                                                        (SAL_HTONS)htons,
                                                        (SAL_NTOHS)ntohs,
                                                        (SAL_HTONL)htonl,
                                                        (SAL_NTOHL)ntohl,

                                                        (SAL_GETLASTERROR)IpGetLastError,
                                                        (SAL_CLEARLASTERROR)IpClearLastError,
                                                        (SAL_GETPEERNAME)IpGetPeerName,
                                                        (SAL_GETSOCKNAME)getsockname,
                                                        (SAL_GETWAITINGBYTES)tfGetWaitingBytes,

                                                        (SAL_GETSOCKETERROR)GetSocketError,

                                                        (SAL_CLOSESOCKET)closesocket,
                                                        (SAL_CREATE_SOCKET)socket,
                                                        (SAL_LISTEN)listen,
                                                        (SAL_ACCEPT)accept,
                                                        (SAL_CONNECT)connect,
                                                        (SAL_SEND)send,
                                                        (SAL_RECV)recv,
                                                        (SAL_IOCTLSOCKET)ioctlsocket,

                                                        (SAL_SELECT)select,
                                                        (SAL_SENDTO)sendto,
                                                        (SAL_RECVFROM)recvfrom,

                                                        (SAL_SETSOCKOPT)setsockopt,
                                                        (SAL_GETSOCKOPT)getsockopt,
                                                        (SAL_BIND)bind,
                                                        (SAL_INET_ADDR)inet_addr,
                                                        (SAL_INET_ATON)inet_aton,
                                                        (SAL_INET_NTOA)inet_ntoa,
                                                        (SAL_REGISTER_SOCKET_CB)tfRegisterSocketCB,
                                                        NULL,
                                                        NULL,
                                                        (SAL_GETHOSTBYNAME)gethostbyname,
                                                        (SAL_SETHOSTBYNAME)sethostbyname,
                                                        (SAL_REGISTER_SOCKET_CB_PARAM)tfRegisterSocketCBParam
                                                    };

#endif

/* Register Linux as the socket interface with SAL */
int sal_treck_register_socket_if(void)
{
    g_ip_stack_type = TreckIPStack;
    return sal_register_socket_if(&sal_treck_socket_class);
}

