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
*  Project Name        : Core
*  Task/Module Name    : Socket Abstraction Layer
*  File Name           : trsal.h
*  Author              : Felix J
*  Originated          : 11 Jan 2008
*
*  Description         : Socket Abstraction Layer - Linux implementation.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 17 2007 15:12:10  $
*
******************************************************************************/
#ifndef _SALFORLX_H
#define _SALFORLX_H

extern void sal_lnx_fdset(int sal_sock_info, SAL_PFDSET fd);
extern void sal_lnx_fdclr(int sal_sock_info, SAL_PFDSET fd);
extern int  sal_lnx_fdisset(int sal_sock_info, SAL_PFDSET fd);
extern void sal_lnx_fdzero(SAL_PFDSET fd);

extern SAL_WORD sal_lnx_htons(SAL_WORD w);
extern SAL_WORD sal_lnx_ntohs(SAL_WORD w);
extern SAL_DWORD sal_lnx_htonl(SAL_DWORD dw);
extern SAL_DWORD sal_lnx_ntohl(SAL_DWORD dw);

extern int sal_lnx_getlasterror(void);
extern void sal_lnx_clearlasterror(void);

/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
extern int sal_lnx_getpeername(int sal_sock_info, SAL_PSOCKADDR peer_addr);

extern int sal_lnx_getsockname(int sal_sock_info,
                               struct sal_sockaddr *my_address_ptr,
                               int *address_len_ptr);

extern int sal_lnx_getwaitingbytes(int sock_desc);

extern int sal_lnx_getsocketerror(int sal_sock_info);

extern int sal_lnx_closesocket(int sal_sock_info);
extern int sal_lnx_socket(int family, int type, int protocol);
extern int sal_lnx_listen(int socketDescriptor, int backLog);
extern int sal_lnx_accept(int listenSocketDescriptor, SAL_PSOCKADDR peerAddressPtr, SAL_PFINT addressLengthPtr);
extern int sal_lnx_connect(int sal_sock_info, SAL_PCSOCKADDR addr, int addrlen);
extern int sal_lnx_send(int sal_sock_info, SAL_PFCCHAR buffer, int buflen, int flags);
extern int sal_lnx_recv(int sal_sock_info, SAL_PFCHAR buffer, int buflen, int flags);
extern int sal_lnx_ioctlsocket(int sal_sock_info, long command, unsigned long *argp);

/* NOTE: The fd parameter of select MUST be at least one greater
         than the maximum socket number being tested and <= FD_SETSIZE.
         e.g. if testing socket number 0, fd must be at least 1.
 */
extern int sal_lnx_select(int fd, SAL_PFDSET f_read, SAL_PFDSET f_write,
                      SAL_PFDSET fexception,  SAL_PCTIMEVAL timeout);

extern int sal_lnx_sendto(int sal_sock_info, SAL_PFCCHAR buffer, int buflen, int flags,
                      SAL_PCSOCKADDR to, int tolen);

/*
    The behaviour of this function is different to that documented
    in the Treck manuals. If the next datagram to be read is too long to
    fit in the supplied buffer, and MSG_PEEK is not set in the flags
    argument, then buflen bytes will be copied and the remaining bytes
    will be discarded. The function will return -1 and will set the
    socket error code to TM_EMSGSIZE as before.
*/
extern int sal_lnx_recvfrom(int sal_sock_info, SAL_PFCHAR buffer, int buflen, int flags,
                        SAL_PSOCKADDR from, SAL_PFINT fromlen);

extern int sal_lnx_setsockopt(int sal_sock_info, int level, int option_name,
                      SAL_PFCCHAR option_value, int optionlen);

extern int sal_lnx_getsockopt(int sal_sock_info, int level, int option_name,
                      SAL_PFCHAR option_value, SAL_PFINT optionlen);

extern int sal_lnx_bind(int socketDescriptor,
                SAL_PCSOCKADDR localAddressPtr,
                int localAddressLength);

extern unsigned long sal_lnx_inet_addr(char *ip_address_dotted_string_ptr);
extern unsigned int sal_lnx_inet_aton(char *address);
extern char *sal_lnx_inet_ntoa(struct sal_in_addr in);

/*
 * Used to register a function to call upon completion of any socket
 * event as set in flags.
 */
extern int sal_lnx_register_socket_cb(int sock_fd,
                                  SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                                  int flags);

/*
 * Used to unregister a callback function which was registered using
 * tfRegisterSocketCB function.
 */
extern int sal_lnx_unregister_socket_cb(int sock_fd,
                                    int flags);

/*
 * This function is used for registering the callback for performing reading
 * on the particular socket for only once. after that it will be unregistered.
 */
extern int sal_lnx_one_time_sock_cb(int sock_fd,
                                SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr);

/* ULive01115466
 * Used to register a function to call upon completion of any socket
 * event as set in flags. sock_cb_param_fn_ptr is a user defined pointer,
 * and is passed with an extra parameter by the call back function.
 */
extern int sal_lnx_register_socket_cb_param(int sock_fd,
                               SAL_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                               void *user_param_ptr,
                               int flags);

extern SAL_PFHOSTENT sal_lnx_gethostbyname(const SAL_PFCHAR name);

extern int sal_lnx_sethostbyname(SAL_PFCHAR domain_name,unsigned long ip_address);

#ifdef ENABLE_IPV6_SUPPORT
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
extern int sal_lnx_getaddrinfo (SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res);

extern void sal_lnx_freeaddrinfo (SAL_PADDRINFO src);

extern SAL_PFCCHAR sal_lnx_inet_ntop(int family,SAL_PFCVOID src,SAL_PFCHAR dst,size_t cnt);

extern int sal_lnx_inet_pton(int family,SAL_PFCCHAR src,SAL_PFVOID dst);
#endif

#endif

