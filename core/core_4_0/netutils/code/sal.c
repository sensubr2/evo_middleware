/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MOR
*  Task/Module Name    : Socket Anstraction Layer
*  File Name           : sal.c
*  Author              : Felix J
*  Originated          : 11/01/2008
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. CC for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 01 2008 15:15:10  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coredbg.h"

/* Intramodule includes*/
#include "coresal.h"

SAL_SOCKET_IF_CLASS socket_class_in_use = {0};

/* Register a new socket interface - this allows us to toggle between
   TRECK & Linux IP stacks */
int sal_register_socket_if(SAL_SOCKET_IF_CLASS *socket_if_class)
{
    int return_val = -1;

    if(socket_if_class)
    {
        memcpy(&socket_class_in_use, socket_if_class, sizeof(SAL_SOCKET_IF_CLASS));

        return_val = 0;

        SAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "sal_register_socket_if", "SUCCESS !! new socket class registered "));
    }
    else
    {
        SAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "sal_register_socket_if", "ERROR !! in socket class registration "));
    }

    return return_val;
}

int sal_socket(int family, int type, int protocol)
{
    return socket_class_in_use.sal_socket(family, type, protocol);
}

int sal_listen(int socketDescriptor, int backLog)
{
    return socket_class_in_use.sal_listen(socketDescriptor, backLog);
}

int sal_accept(int listenSocketDescriptor,
               SAL_PSOCKADDR peerAddressPtr,
               SAL_PFINT addressLengthPtr)
{
    return socket_class_in_use.sal_accept(listenSocketDescriptor, peerAddressPtr, addressLengthPtr);
}

int sal_connect(int socket, SAL_PCSOCKADDR addr, int addrlen)
{
    return socket_class_in_use.sal_connect(socket, addr, addrlen);
}

int sal_send(int socket, SAL_PFCCHAR buffer, int buflen, int flags)
{
    return socket_class_in_use.sal_send(socket, buffer, buflen, flags);
}

int sal_recv(int socket, SAL_PFCHAR buffer, int buflen, int flags)
{
    return socket_class_in_use.sal_recv(socket, buffer, buflen, flags);
}

int sal_select(int fd,
               SAL_PFDSET f_read,
               SAL_PFDSET f_write,
               SAL_PFDSET fexception,
               SAL_PCTIMEVAL timeout)
{
    return socket_class_in_use.sal_select(fd, f_read, f_write, fexception, timeout);
}

int sal_sendto(int socket,
               SAL_PFCCHAR buffer,
               int buflen,
               int flags,
               SAL_PCSOCKADDR to,
               int tolen)
{
    return socket_class_in_use.sal_sendto(socket, buffer, buflen, flags, to, tolen);
}

int sal_recvfrom(int socket,
                 SAL_PFCHAR buffer,
                 int buflen,
                 int flags,
                 SAL_PSOCKADDR from,
                 SAL_PFINT fromlen)
{
    return socket_class_in_use.sal_recvfrom(socket, buffer, buflen, flags, from, fromlen);
}

int sal_setsockopt(int socket,
                   int level,
                   int option_name,
                   SAL_PFCCHAR option_value,
                   int optionlen)
{
    return socket_class_in_use.sal_setsockopt(socket, level, option_name, option_value, optionlen);
}

int sal_getsockopt(int socket,
                   int level,
                   int option_name,
                   SAL_PFCCHAR option_value,
                   SAL_PFINT optionlen)
{
    return socket_class_in_use.sal_getsockopt(socket, level, option_name, option_value, optionlen);
}

int sal_bind(int socketDescriptor,SAL_PCSOCKADDR localAddressPtr, int localAddressLength)
{
    return socket_class_in_use.sal_bind(socketDescriptor, localAddressPtr, localAddressLength);
}

#ifdef ENABLE_LP64_SUPPORT
uint32_t sal_inet_addr(char *ip_address_dotted_string_ptr)
#else
unsigned long sal_inet_addr(char *ip_address_dotted_string_ptr)
#endif /* ENABLE_LP64_SUPPORT */
{
    return socket_class_in_use.sal_inet_addr(ip_address_dotted_string_ptr);
}

unsigned int sal_inet_aton(char *address)
{
    return socket_class_in_use.sal_inet_aton(address);
}

char *sal_inet_ntoa(struct sal_in_addr in)
{
    return socket_class_in_use.sal_inet_ntoa(in);
}

SAL_PFHOSTENT sal_gethostbyname(const SAL_PFCHAR name)
{
    return socket_class_in_use.sal_gethostbyname(name);
}
#ifdef ENABLE_LP64_SUPPORT
int sal_sethostbyname(SAL_PFCHAR domain_name,uint32_t ip_address)
#else
int sal_sethostbyname(SAL_PFCHAR domain_name,unsigned long ip_address)
#endif
{
    return socket_class_in_use.sal_sethostbyname(domain_name,ip_address);
}

int sal_closesocket(int socket)
{
    return socket_class_in_use.sal_closesocket(socket);
}

int sal_ioctlsocket(int socket, long command, unsigned long *argp)
{
  return socket_class_in_use.sal_ioctlsocket(socket, command, argp);
}

int sal_getlasterror(void)
{
    return socket_class_in_use.sal_getlasterror();
}

void sal_clearlasterror(void)
{
    socket_class_in_use.sal_clearlasterror();
}

int sal_getsocketerror(int socket)
{
    return socket_class_in_use.sal_getsocketerror(socket);
}
/*
 *Signature of the function is different 
 *2nd Parameter is SAL_PSOCKADDR to support both V4 and v6
 */
int sal_getpeername(int socket, SAL_PSOCKADDR peer_addr)
{
    return socket_class_in_use.sal_getpeername(socket, peer_addr);
}

int sal_getsockname(int socket,
                    struct sal_sockaddr *my_address_ptr,
                    int *address_len_ptr)
{
    return socket_class_in_use.sal_getsockname(socket,
                                               my_address_ptr,
                                               address_len_ptr);
}

int sal_getwaitingbytes(int sock_desc)
{
    return socket_class_in_use.sal_getwaitingbytes(sock_desc);
}

int sal_register_socket_cb(int sock_fd,
                           SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                           int flags)
{
    return socket_class_in_use.sal_register_socket_cb(sock_fd, sock_cb_fn_ptr, flags);
}

/*
 * Used to unregister a callback function which was registered using
 * tfRegisterSocketCB function.
 */
int sal_unregister_socket_cb(int sock_fd,
                             int flags)
{
    if (socket_class_in_use.sal_unregister_socket_cb)
        return socket_class_in_use.sal_unregister_socket_cb(sock_fd, flags);
    else
        return -1;
}

/*
 * This function is used for registering the callback for performing reading
 * on the particular socket for only once. after that it will be unregistered.
 */
int sal_one_time_sock_cb(int sock_fd,
                         SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr)
{
    if(socket_class_in_use.sal_one_time_sock_cb)
        return socket_class_in_use.sal_one_time_sock_cb(sock_fd, sock_cb_fn_ptr);
    else
        return -1;
}

/* ULive01115466
 * Used to register a function to call upon completion of any socket
 * event as set in flags. sock_cb_param_fn_ptr is a user defined pointer,
 * and is passed with an extra parameter by the call back function.
 */
int sal_register_socket_cb_param(int sock_fd,
                           SAL_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                           void *user_param_ptr,
                           int flags)
{
    return socket_class_in_use.sal_register_socket_cb_param(sock_fd, sock_cb_param_fn_ptr, user_param_ptr, flags);
}


void sal_fdset(int socket, SAL_PFDSET fd)
{
    socket_class_in_use.sal_fdset(socket, fd);
}

void sal_fdclr(int socket, SAL_PFDSET fd)
{
    socket_class_in_use.sal_fdclr(socket, fd);
}

int sal_fdisset(int socket, SAL_PFDSET fd)
{
    return socket_class_in_use.sal_fdisset(socket, fd);
}

void sal_fdzero(SAL_PFDSET fd)
{
    socket_class_in_use.sal_fdzero(fd);
}

SAL_WORD sal_htons(SAL_WORD w)
{
    return socket_class_in_use.sal_htons(w);
}

SAL_WORD sal_ntohs(SAL_WORD w)
{
    return socket_class_in_use.sal_ntohs(w);
}

SAL_DWORD sal_htonl(SAL_DWORD dw)
{
    return socket_class_in_use.sal_htonl(dw);
}

SAL_DWORD sal_ntohl(SAL_DWORD dw)
{
    return socket_class_in_use.sal_ntohl(dw);
}

#ifdef ENABLE_IPV6_SUPPORT
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
int sal_getaddrinfo (SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res)
{
    return socket_class_in_use.sal_getaddrinfo(hostname,service,hints,res);
}

void sal_freeaddrinfo (SAL_PADDRINFO src)
{
    socket_class_in_use.sal_freeaddrinfo(src);
}

SAL_PFCCHAR sal_inet_ntop(int family,SAL_PFCVOID src,SAL_PFCHAR dst,SAL_DWORD size)
{
   return socket_class_in_use.sal_inet_ntop(family,src,dst,size);
}

int sal_inet_pton(int family,SAL_PFCCHAR src,SAL_PFVOID dst)
{
   return socket_class_in_use.sal_inet_pton(family,src,dst);
}
#endif
