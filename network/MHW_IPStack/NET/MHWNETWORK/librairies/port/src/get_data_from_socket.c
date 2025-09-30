/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: get_data_from_socket.c,v 1.12 2006/12/14 16:26:32 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 14 Novembre 2006 (11:10) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

/* #ifdef LOOP_USE_TCPIP_STACK */
#ifdef USE_TCPIP_STACK

#define MULTI_STREAM_INJECTION 1
#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/chunk_interface.h>

#if !(defined(WIN32))
#include <util/net/MhwInet.h>
#include <mhwsys/socket.h>
#include <mhwcore/netinet/in.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/sockio.h>
#include <mhwsys/filio.h>

#ifndef INADDR_NONE
#define	INADDR_NONE		0xffffffff
#endif

#else  /* WIN32 */
#undef __FreeBSD__
#include <io.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#pragma warning(disable : 4201)
#include <winsock2.h>
#pragma warning(default : 4201)
#include <ws2tcpip.h>
#include <iptypes.h>
#ifdef EINPROGRESS
#undef  EINPROGRESS
#define EINPROGRESS WSAEINPROGRESS
#endif
#ifdef EAGAIN
#undef EAGAIN
#define EAGAIN WSAEWOULDBLOCK
#endif
#define EAFNOSUPPORT WSAEAFNOSUPPORT
#define ECONNREFUSED WSAECONNREFUSED
#define ECONNRESET   WSAECONNRESET
#define EMSGSIZE 40
#define NAL_SOCKLEN_T int
#define	NAL_STR_ERROR(ret) "NO STR ERROR"
#define close closesocket
typedef DWORD (*GetAdaptersInfoFuncPtr)(PIP_ADAPTER_INFO pAdapterInfo, PULONG pOutBufLen);
extern GetAdaptersInfoFuncPtr dllGetAdaptersInfo;

#define NAL_CONVERT_ERROR(VAL) -WSAGetLastError()
#define NAL_IS_ERROR(VAL, ERR) (WSAGetLastError() == ERR)
#define NAL_VAL_ERROR(VAL) WSAGetLastError()

/* #define close closesocket */
#define MHW_FIONBIO    FIONBIO

#define mhwfd_set      fd_set
#define MHWFD_ZERO     FD_ZERO
#define MHWFD_SET      FD_SET
#define MHWFD_ISSET    FD_ISSET

#define net_timeval    timeval

#define mhw_close      closesocket
#define mhw_socket     socket
#define mhw_bind       bind
#define mhw_setsockopt setsockopt
#define mhw_getsockopt getsockopt
#define mhw_recvfrom   recvfrom
#define mhw_ioctl      ioctlsocket
#define mhw_select     select

#define __FreeBSD__ 4

unsigned int WIN32_getLocalHostAddr (void);

#endif /* WIN32 */

#define DEBUG_IP_STREAM 1
#ifdef DEBUG_IP_STREAM
#define IP_DBG_STREAM(x)	MhwTraces x
#else /* DEBUG_IP_STREAM */
#define IP_DBG_STREAM(x)
#endif /* DEBUG_IP_STREAM */

#define MAX_IP_DATA_CHANNEL 8
static struct ip_data_channel {
  char           ip_addr [16];
  unsigned short  port;
#if !defined (WIN32)
  int             so_desc;
#else /* WIN32 */
  SOCKET          so_desc;
#endif /* WIN32 */
} ip_data_channel [MAX_IP_DATA_CHANNEL];

static unsigned int ip_tuner_lock = -1; /* mutex */
static unsigned int ip_tuner_sync = -1; /* mutex */

#if !defined (WIN32)
static int descriptor_to_inject = 0;
static int current_socket = -1;
static int old_socket = -1;
#else /* WIN32 */
#define WIN_MAX_FD 9
static SOCKET descriptor_to_inject[WIN_MAX_FD];
static SOCKET descriptor_zero[WIN_MAX_FD];
static SOCKET current_socket = -1;
static SOCKET old_socket = -1;
#endif /* WIN32 */

#define	ADDR_IN_CLASSD(i)		(((unsigned int)(i) & 0xf0000000) == 0xe0000000)

static struct CurrentIPService current_ip_service;
void getCurrentIPService(struct CurrentIPService* arg) {
  net_memset (arg, 0, sizeof (*arg));
  net_memcpy (arg->ipm, current_ip_service.ipm, net_strlen (current_ip_service.ipm));
  arg->port = current_ip_service.port;
}

void ip_tuner_init () {
  int i;
  current_socket = -1;
  ip_tuner_lock = net_mutex_create_0 ();
  ip_tuner_sync = net_sem_create     (0);
  net_memset(&current_ip_service, 0, sizeof (current_ip_service));
  net_memset(ip_data_channel, 0, sizeof (ip_data_channel));
  for (i = 0; i < MAX_IP_DATA_CHANNEL; i++)
	ip_data_channel[i].so_desc = -1;
#if defined (WIN32)
  net_memset (descriptor_to_inject, 0, sizeof (descriptor_to_inject));
  net_memset (descriptor_zero, 0, sizeof (descriptor_zero));
#endif /* WIN32 */
}

#if defined(WIN32)
unsigned int WIN32_getLocalHostAddr () {
  ULONG ulOutBufLen;
  PIP_ADAPTER_INFO pAdapterInfo = NULL;
  DWORD dwRetVal = 0;

  pAdapterInfo = (IP_ADAPTER_INFO *) malloc( sizeof(IP_ADAPTER_INFO) );
  ulOutBufLen = sizeof(IP_ADAPTER_INFO);

  /* Make an initial call to GetAdaptersInfo to get the necessary size into the ulOutBufLen variable*/
  if (dllGetAdaptersInfo( pAdapterInfo, &ulOutBufLen) == ERROR_BUFFER_OVERFLOW) {
	free(pAdapterInfo);
	pAdapterInfo = (IP_ADAPTER_INFO *) malloc (ulOutBufLen); 
  }

  if ((dwRetVal = dllGetAdaptersInfo( pAdapterInfo, &ulOutBufLen)) == NO_ERROR && pAdapterInfo) {
	/* We may have more than one network adapter, but WIN32_getLocalHostAddr is supposed to return 
	   the address of the first one to be in the UP status */
	IP_DBG_STREAM ((1, "### WIN32_getLocalHostAddr :%s ###\n", pAdapterInfo->IpAddressList.IpAddress.String));
	return inet_addr(pAdapterInfo->IpAddressList.IpAddress.String);
  }
  IP_DBG_STREAM ((1, "### WIN32_getLocalHostAddr :ERROR ###\n"));
  return htonl(INADDR_ANY);
}

#endif /* WIN32 */

int start_ip_service (char *group, unsigned short port);
int stop_ip_service (char *group, unsigned short port);
int get_multicast_stream (unsigned char *section, unsigned int *size, unsigned int lock);

int start_ip_service (char *group, unsigned short port) {
#if !defined (WIN32)
  int s;
#else /* WIN32 */
  SOCKET s;
#endif /* WIN32 */

#ifdef MULTI_STREAM_INJECTION
  int mode, error, recv_buff_size = 200 * 1024;
#endif /* MULTI_STREAM_INJECTION */
  struct sockaddr_in srv, cli;
  struct ip_mreq     mreq;
  int is_multicast_addresse = 0;
  IP_DBG_STREAM ((1, "### start_ip_service (%s, %d) ...###\n", group, port));
  if (old_socket != -1) {
	IP_DBG_STREAM ((1, "### start_ip_service: Fermeture de l\'ancienne socket <desc = %d> ###\n", old_socket));
	mhw_close (old_socket);
	old_socket = -1;
  }

  net_bzero(&mreq, sizeof(mreq));
  net_bzero(&cli, sizeof(cli));
  net_bzero(&srv, sizeof(srv));

  srv.sin_family = AF_INET;
  srv.sin_port = htons(port);
  if ((srv.sin_addr.s_addr = inet_addr(group)) == INADDR_NONE) {
    MhwTraces (0, "start_ip_service: inet_addr failed\n");
    current_socket = -1;
	goto out;
  }

  if (ADDR_IN_CLASSD (htonl(srv.sin_addr.s_addr)))
	is_multicast_addresse = 1; /**/

  net_mutex_lock_0 (ip_tuner_lock);

  if (current_socket != -1) /* already done */
	goto out;

  if ((s = mhw_socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    MhwTraces(0, "start_ip_service: socket failed\n");
#if defined (WIN32)
	error =  WSAGetLastError ();
	MhwTraces (0, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	goto out;
  }

  IP_DBG_STREAM ((1, "### start_ip_service : descripteur de la nouvelle socket = %d ###\n", s));
/*   MhwTraces(0, "start_ip_service : socket desc = %d\n", s); */

#if defined (WIN32)
  srv.sin_addr.s_addr = 0; /* sur WINDOWS on ne peut pas se binder avec une adresse multicast */
#endif /* WIN32 */

  if (mhw_bind(s, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
	MhwTraces (0, "start_ip_service: bind failed\n");
#if defined WIN32
	error =  WSAGetLastError ();
	MhwTraces (1, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	mhw_close (s);
	goto out;
  }

  if (mhw_setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char*)&recv_buff_size, sizeof(recv_buff_size)) < 0) {
	MhwTraces (0, "start_ip_service: setsockopt (SO_RCVBUF) failed\n");
#if defined WIN32
	error =  WSAGetLastError ();
	MhwTraces (0, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	mhw_close (s);
	goto out;
  }

  if (is_multicast_addresse) { /* multicast mode */
	if ((mreq.imr_multiaddr.s_addr = inet_addr(group)) == INADDR_NONE) {
	  MhwTraces (0, "start_ip_service: inet_addr failed\n");
	  mhw_close (s);
	  goto out;
	}
#if defined (WIN32)
	mreq.imr_interface.s_addr = WIN32_getLocalHostAddr (); /* sur WINDOWS il faut renseigner l'interface de reception*/
	IP_DBG_STREAM ((1, "### start_ip_service : host local address : %x ###\n", mreq.imr_interface.s_addr));
	
#else /* WIN32 */
	mreq.imr_interface.s_addr = htonl(INADDR_ANY);
#endif /* WIN32 */

	IP_DBG_STREAM ((1, "### start_ip_service : demande d\'Abonnement au groupe multicast : %s ... ###\n", group));
	
	MhwTraces (1, "start_ip_service: setsockopt params => <IPPROTO_IP=%d> / <IP_ADD_MEMBERSHIP=%d> / <interface=0x%x> <addr multicast=0x%x>\n", 
			   IPPROTO_IP, IP_ADD_MEMBERSHIP, (unsigned long)mreq.imr_interface.s_addr, mreq.imr_multiaddr.s_addr);
	if (mhw_setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&mreq, sizeof(mreq)) < 0) {
	  MhwTraces (0, "start_ip_service: setsockopt failed\n");
#if defined WIN32
	  error =  WSAGetLastError ();
	  MhwTraces (0, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	  mhw_close (s);
	  goto out;
	}
	IP_DBG_STREAM ((1, "### start_ip_service : Abonnement au groupe multicast : %s => OK ###\n", group));
  }

  current_socket = s;

#ifdef MULTI_STREAM_INJECTION
	mode = 1;
#if defined(WIN32)
	error = mhw_ioctl (s, MHW_FIONBIO, (unsigned long FAR*)&mode);
#else  /* !WIN32 */
	error = mhw_ioctl (s, MHW_FIONBIO, (char*)&mode);
#endif /*  WIN32 */
	if (error != 0) {
	  MhwTraces(0, "start_ip_service: mhw_ioctl (MHW_FIONBIO) failed\n");
#if defined WIN32
	error =  WSAGetLastError ();
	MhwTraces (0, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	  mhw_close (s);
	  goto out;
	}
#endif /* MULTI_STREAM_INJECTION */

  net_memcpy (current_ip_service.ipm, group, net_strlen (group));
  current_ip_service.port = port;
#if !defined (WIN32)
  descriptor_to_inject |= 1 << current_socket;
#else /* WIN32 */
  descriptor_to_inject [0] = current_socket;
#endif /* WIN32 */
  IP_DBG_STREAM ((1, "### start_ip_service : wakeup the injector ###\n"));
  net_sem_post (ip_tuner_sync);

out:
  net_mutex_unlock_0 (ip_tuner_lock);
  IP_DBG_STREAM ((1, "### start_ip_service : socket desc = %d ###\n", current_socket));
  return current_socket;
}

int stop_ip_service (char *group, unsigned short port) {
  struct ip_mreq     mreq;
  int error = -1;
#if !defined (WIN32)
  int so_desc = -1;
#else /* WIN32 */
  SOCKET so_desc = -1;
#endif /* WIN32 */
  
  struct in_addr addr;

  IP_DBG_STREAM ((1, "### stop_ip_service (%s, %d) ...###\n", group, port));

  net_mutex_lock_0 (ip_tuner_lock);

  net_memset (&current_ip_service, 0, sizeof (current_ip_service));

  if (current_socket == -1) {
	error = -1;
	goto out;
  }

#if !defined (WIN32)
  descriptor_to_inject &= ~(1 << current_socket);
#else /* WIN32 */
  if (current_socket != descriptor_to_inject [0])
	IP_DBG_STREAM ((1, "### stop_ip_service : bad socket descriptor.<current:%d / recorded:%d>###\n", current_socket, descriptor_to_inject [0]));
  descriptor_to_inject [0] = 0;
#endif /* WIN32 */

  so_desc = current_socket;
  current_socket = -1;

	if ((addr.s_addr = inet_addr(group)) == INADDR_NONE) {
    MhwTraces (0, "stop_ip_service: inet_addr failed\n");
	goto out;
  }
  if (ADDR_IN_CLASSD (htonl(addr.s_addr))) { /* multicast mode */
	mreq.imr_multiaddr = addr;
/* 	if ((mreq.imr_multiaddr.s_addr = inet_addr(group)) == INADDR_NONE) { */
/* 	  MhwTraces (0, "stop_ip_service : inet_addr failed\n"); */
/* 	  error = -1; */
/* 	  goto out; */
/* 	} */
#if defined (WIN32)
	mreq.imr_interface.s_addr = WIN32_getLocalHostAddr (); /* sur WINDOWS il faut renseigner l'interface de reception*/
	IP_DBG_STREAM ((1, "### start_ip_service : host local address : %x ###\n", mreq.imr_interface.s_addr));
	
#else /* WIN32 */
	mreq.imr_interface.s_addr = htonl(INADDR_ANY);
#endif /* WIN32 */
	
	if (mhw_setsockopt(so_desc, IPPROTO_IP, IP_DROP_MEMBERSHIP, (const char*)&mreq, sizeof(mreq)) < 0) {
	  MhwTraces (0, "stop_ip_service : setsockopt failed\n");
#if defined WIN32
	error =  WSAGetLastError ();
	MhwTraces (0, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	  error = -1;
	  goto out;
	}
  }

  error = 0;
  
 out:
/*   mhw_close (so_desc); */
  old_socket = so_desc;
/*   MhwTraces(0, "stop_ip_service : socket desc = %d\n", so_desc); */
  net_mutex_unlock_0 (ip_tuner_lock);

  IP_DBG_STREAM ((1, "### stop_ip_service: <error == %d> ###\n", error));
  return error;

}

/* datagram size*/
#define MAX_DATA_LENGTH 7*188

#ifdef MULTI_STREAM_INJECTION
static int dgm_data = 0;
/* static int dgm_av = 0; */
#define DATA_PRESENT 2
#define IO_ERROR 1

int do_select(int desc, long to);

#if !defined (WIN32)
int get_socket_error (int sock);
#else /* WIN32 */
int get_socket_error (SOCKET sock);
#endif /* WIN32 */

#endif /* MULTI_STREAM_INJECTION */

#ifndef INJ_LOCAL_STREAM
/* static int ccc = 1; */
/* static int total_frame = 0; */
/* static int error_count = 0; */
/* int udp_append_count = 0; */
/* static int ii = 1; */
int get_multicast_stream (
				 unsigned char *section,
				 unsigned int *size,
				 unsigned int lock
				 ) {
  struct sockaddr_in srv;
  int r = 0, len = sizeof(srv);
#ifdef MULTI_STREAM_INJECTION
  int error/*, i, result */;
  mhwfd_set rx/* , tx, er */;
  struct net_timeval tv;
  int write_index = 0;
#if !defined (WIN32)
  int fd, desc_to_inj = descriptor_to_inject;
#else /* WIN32 */
  int i = 0;
  SOCKET fd;
#endif /* WIN32 */

#endif /* MULTI_STREAM_INJECTION */

  net_bzero(&srv, sizeof(srv));
  srv.sin_family = AF_INET;

  for (;;) {
	net_mutex_lock_0   (ip_tuner_lock);
#if !defined (WIN32)
	if (descriptor_to_inject == 0) {
	  net_mutex_unlock_0 (ip_tuner_lock);
	  net_mutex_unlock_0 (lock);
	  net_sem_wait (ip_tuner_sync);
	  net_mutex_lock_0 (lock);
	} else {
	  net_mutex_unlock_0 (ip_tuner_lock);
	  break;
	}
#else /* WIN32 */
	if (net_bcmp (descriptor_to_inject, descriptor_zero, sizeof (descriptor_to_inject)) == 0) {
	  net_mutex_unlock_0 (ip_tuner_lock);
	  net_mutex_unlock_0 (lock);
	  net_sem_wait (ip_tuner_sync);
	  net_mutex_lock_0 (lock);
	} else {
	  net_mutex_unlock_0 (ip_tuner_lock);
	  break;
	}

#endif /* WIN32 */

  }

#ifdef MULTI_STREAM_INJECTION
  tv.tv_sec = 1; tv.tv_usec = 0; /* time out = 1 second */
  MHWFD_ZERO(&rx);  	  /* MHWFD_ZERO(&tx);      MHWFD_ZERO(&er); */ 

  net_mutex_lock_0   (ip_tuner_lock);
#if !defined (WIN32)
  desc_to_inj = descriptor_to_inject;
  for (fd = 0; desc_to_inj; fd++, desc_to_inj >>= 1) {
	if (!(desc_to_inj & 1))
	  continue;
	MHWFD_SET(fd, &rx); /* MHWFD_SET(fd, &tx); MHWFD_SET(fd, &er) */ ;
  }

  desc_to_inj = descriptor_to_inject;
#else /* WIN32 */
  for (fd = 0; i < WIN_MAX_FD; fd = descriptor_to_inject [i++]) {
	if (!fd)
	  continue;
	MHWFD_SET(fd, &rx); /* MHWFD_SET(fd, &tx); MHWFD_SET(fd, &er) */ ;
  }
#endif /* WIN32 */

  net_mutex_unlock_0 (ip_tuner_lock);
  

  net_mutex_unlock_0 (lock);
  if ((error = mhw_select(fd, &rx, NET_NULL /* &tx */, NET_NULL /* &er*/, &tv)) < 0) {
	MhwTraces (0, "get_multicast_stream : mhw_select failed : (%d)\n", error);
#if defined WIN32
	error =  WSAGetLastError ();
	MhwTraces (0, "get_multicast_stream: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	net_mutex_lock_0 (lock);
	goto get_multicast_stream_out;
  }
  net_mutex_lock_0 (lock);

  net_mutex_lock_0   (ip_tuner_lock);
  if (error == 0) {
	MhwTraces (0, "get_multicast_stream : mhw_select : T I M E O U T\n");
	net_mutex_unlock_0 (ip_tuner_lock);
#if !defined (WIN32)
	if ((current_socket != -1) && ((error = get_socket_error (current_socket)) != 0))
	  MhwTraces (0, "get_multicast_stream :  socket error (%d) \n", error);
#endif /* WIN32 */
	goto get_multicast_stream_out;	
  }
	
/*   MhwTraces (0, "get_multicast_stream : av dgm : %d / data dgm : %d\n", dgm_av, dgm_data); */
/*   if ((error = get_socket_error (current_socket)) != 0) { */
/* 	MhwTraces (0, "get_multicast_stream :  socket error (%d) \n", error); */
/* 	goto get_multicast_stream_out; */
/*   } */

#if !defined (WIN32)
  desc_to_inj &= ~(1 << current_socket);
  if (MHWFD_ISSET(current_socket, &rx)) { 
	error --;
	if ((r = mhw_recvfrom(current_socket, &section [write_index], MAX_DATA_LENGTH, 0, (struct sockaddr *)&srv, &len)) >= 0) {
/* 	  dgm_av++; */
	  write_index += r;
	  *size -= r;
	  if (((int)*size) < 0)
		MhwTraces (0, "get_multicast_stream :  size < 0 !!!!\n");
/* 	  MhwTraces (0, "%d) get_multicast_stream :  mhw_recvfrom(addr=0x%x, size=%d)\n", ii++, section, *size); */
	  net_mutex_unlock_0 (ip_tuner_lock);
	  if ((error == 0) || (*size == 0)) goto get_multicast_stream_out;
	}
  }
#endif /* WIN32 */

#if !defined (WIN32)
  for (fd = 0; desc_to_inj; fd++, desc_to_inj >>= 1) {
	if (!(desc_to_inj & 1))
	  continue;
	if (MHWFD_ISSET(fd, &rx)) {
	  error --;	  
/* 	  MhwTraces (0, "get_multicast_stream :  data section datagram !!!!\n"); */
	  if ((r = mhw_recvfrom(fd, &section [write_index], MAX_DATA_LENGTH, 0, (struct sockaddr *)&srv, &len)) >= 0) {
		dgm_data++;
		write_index += r;
		*size -= r;
		net_mutex_unlock_0 (ip_tuner_lock);
		if ((error == 0) || (*size == 0)) goto get_multicast_stream_out;
	  }
	}
  }
#else /* WIN32 */
  for (i = 0, fd = 0; i < WIN_MAX_FD; fd = descriptor_to_inject [i++]) {
	if (!fd)
	  continue;
	if (MHWFD_ISSET(fd, &rx)) {
	  error --;
	  if ((r = mhw_recvfrom(fd, &section [write_index], MAX_DATA_LENGTH, 0, (struct sockaddr *)&srv, &len)) >= 0) {
		dgm_data++;
		write_index += r;
		*size -= r;
		net_mutex_unlock_0 (ip_tuner_lock);
		if ((error == 0) || (*size == 0)) goto get_multicast_stream_out;
	  }
	}
  }
#endif /* WIN32 */

  net_mutex_unlock_0 (ip_tuner_lock);

#endif /* MULTI_STREAM_INJECTION */

/* 	total_frame ++; */
/*   MhwTraces (0, "\n ## <%d> get_dgm : recvfrom <total= %d / udp append= %d/ error= %d ##\n", ccc++, total_frame, udp_append_count, error_count); */
  
#ifdef MULTI_STREAM_INJECTION
 get_multicast_stream_out:
#endif /* MULTI_STREAM_INJECTION */
  return 0;
}
#endif /* INJ_LOCAL_STREAM */

#ifdef MULTI_STREAM_INJECTION
/*
 * read socket status (error code)
 */ 
#if !defined (WIN32)
int get_socket_error (int sock) {
#else /* WIN32 */
int get_socket_error (SOCKET sock) {
#endif /* WIN32 */
  int error, result = 0;
  unsigned int len = 4;
  error = mhw_getsockopt (sock, SOL_SOCKET, SO_ERROR, (char *)&result, &len);
  if (error != 0)
	return -1;
  return result;
}

int start_ip_data_channel (char *group, unsigned short port) {
#if !defined (WIN32)
  int s = -1;
#else /* WIN32 */
  SOCKET s = -1;
#endif /* WIN32 */
  int i = 0;
  int mode, error = 0;
  struct sockaddr_in srv, cli;
  struct ip_mreq     mreq;

  IP_DBG_STREAM ((1, "### start_ip_data_channel (%s, %d) ...###\n", group, port));
  net_bzero(&mreq, sizeof(mreq));
  net_bzero(&cli, sizeof(cli));
  net_bzero(&srv, sizeof(srv));

  srv.sin_family = AF_INET;
  srv.sin_port = htons(port);
  if ((srv.sin_addr.s_addr = inet_addr(group)) == INADDR_NONE) {
    MhwTraces (0, "start_ip_data_channel: inet_addr failed\n");
    return -1;
  }

  net_mutex_lock_0 (ip_tuner_lock);
  do {
	if (ip_data_channel [i].ip_addr [0] != 0) {
	  if ((net_strcmp (ip_data_channel [i].ip_addr, group) == 0) && (ip_data_channel [i].port == port)) {
		IP_DBG_STREAM ((1, "### start_ip_data_channel : the channel (%s, %d) is already opened / nothing to do ###\n", group, port));
		error = 1;
		goto out;
	  }
	} else {
	  if (ip_data_channel [i].so_desc != -1) {
		MhwTraces(0, "start_ip_data_channel: closing pending socket ...\n");
		mhw_close (ip_data_channel [i].so_desc);
		ip_data_channel [i].so_desc = -1;
	  }
	}
	i++;
  } while (++i < MAX_IP_DATA_CHANNEL);

  if ((s = mhw_socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    MhwTraces(0, "start_ip_data_channel: socket failed\n");
	goto out;
  }

/*   i = 1; */
/*   error = mhw_setsockopt (s, SOL_SOCKET, SO_REUSEADDR, (char *)&i, sizeof(i)); */
/*   if (error) { */
/* 	MhwTraces(0, "start_ip_data_channel: mhw_setsockopt(SO_REUSEADDR) failed\n"); */
/*   } */
/*   i = 1; */
/*   error = mhw_setsockopt (s, SOL_SOCKET, SO_REUSEPORT, (char *)&i, sizeof(i)); */
/*   if (error) { */
/* 	MhwTraces(0, "start_ip_data_channel: mhw_setsockopt(SO_REUSEPORT) failed\n"); */
/*   } */
/*   i = 0; */

  IP_DBG_STREAM ((1, "### start_ip_data_channel : new socket descriptor = %d ###\n", s));
/*   MhwTraces(0, "start_ip_data_channel : socket desc = %d\n", s); */

#if defined (WIN32)
  srv.sin_addr.s_addr = 0; /* sur WINDOWS on ne peut pas se binder avec une adresse multicast */
#endif /* WIN32 */

  if ((error = mhw_bind(s, (struct sockaddr *)&srv, sizeof(srv))) < 0) {
    MhwTraces (0, "start_ip_data_channel: bind failed\n");
#if defined WIN32
	error =  WSAGetLastError ();
	MhwTraces (1, "start_ip_service: WINDOWS SOCKET ERROR : %d\n", error);
#endif /* WIN32 */
	mhw_close (s);
	goto out;
  }

  if ((mreq.imr_multiaddr.s_addr = inet_addr(group)) == INADDR_NONE) {
    MhwTraces (0, "start_ip_data_channel: inet_addr failed\n");
	mhw_close (s);
	goto out;
  }

#if defined (WIN32)
	mreq.imr_interface.s_addr = WIN32_getLocalHostAddr (); /* sur WINDOWS il faut renseigner l'interface de reception*/
	IP_DBG_STREAM ((1, "### start_ip_service : host local address : %x ###\n", mreq.imr_interface.s_addr));
	
#else /* WIN32 */
	mreq.imr_interface.s_addr = htonl(INADDR_ANY);
#endif /* WIN32 */

  IP_DBG_STREAM ((1, "### start_ip_data_channel : demande d\'Abonnement au groupe multicast : %s ... ###\n", group));
  if ((error = mhw_setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&mreq, sizeof(mreq))) < 0) {
    MhwTraces (0, "start_ip_data_channel: setsockopt failed\n");
	mhw_close (s);
	goto out;
  }
  IP_DBG_STREAM ((1, "### start_ip_data_channel : Abonnement au groupe multicast : %s => OK ###\n", group));

#ifdef MULTI_STREAM_INJECTION
	mode = 1;

#if defined(WIN32)
	error = mhw_ioctl (s, MHW_FIONBIO, (unsigned long FAR*)&mode);
#else  /* !WIN32 */
	error = mhw_ioctl (s, MHW_FIONBIO, (char*)&mode);
#endif /*  WIN32 */

	if (error != 0) {
	  MhwTraces(0, "start_ip_data_channel: mhw_ioctl (MHW_FIONBIO) failed\n");
	  mhw_setsockopt(s, IPPROTO_IP, IP_DROP_MEMBERSHIP, (const char*)&mreq, sizeof(mreq));
	  mhw_close (s);
	  goto out;
	}
#endif /* MULTI_STREAM_INJECTION */

  i = 0;
  do {
	if (ip_data_channel [i].ip_addr [0] == 0) {
	  net_strcpy (ip_data_channel [i].ip_addr, group);
	  ip_data_channel [i].port = port;
	  ip_data_channel [i].so_desc = s;
	  MhwTraces(1, "start_ip_data_channel: index=%d / socket=%d\n", i, s);
	  break;
	}
	i++;
  } while (i < MAX_IP_DATA_CHANNEL);

  if (i == MAX_IP_DATA_CHANNEL) {
	IP_DBG_STREAM ((1, "### start_ip_data_channel : maximum number of ip data channel is reached ###\n", group, port));
	mhw_setsockopt(s, IPPROTO_IP, IP_DROP_MEMBERSHIP, (const char*)&mreq, sizeof(mreq));
	mhw_close (s);
	error = -1;
	goto out;
  }
#if !defined (WIN32)
  descriptor_to_inject |= 1 << s;
#else /* WIN32 */
  i = 1;
  while ( i < WIN_MAX_FD) {
	if (descriptor_to_inject [i] == 0) {
	  descriptor_to_inject [i] = s;
	  break;
	} else
	  i++;	  
  }
  if (i == WIN_MAX_FD) {
	IP_DBG_STREAM ((1, "### start_ip_data_channel : le nombre max de descripteur est atteint ###\n"));
	error = -1;
  }
#endif /* WIN32 */

  IP_DBG_STREAM ((1, "### start_ip_data_channel :  awake injector ###\n"));
  net_sem_post (ip_tuner_sync);

out:
  net_mutex_unlock_0 (ip_tuner_lock);
  if (error == 0)
	IP_DBG_STREAM ((1, "### start_ip_data_channel : socket desc = %d ###\n", s));
  else
	if (error < 0)
	  IP_DBG_STREAM ((1, "### start_ip_data_channel failed ###\n"));
	else
	  error = 0;
  return error;
}

int stop_ip_data_channel (char *group, unsigned short port) {
  struct ip_mreq     mreq;
  int error = -1, i = 0;
#if !defined (WIN32)
  int so_desc;
#else /* WIN32 */
  SOCKET so_desc;
#endif /* WIN32 */

  IP_DBG_STREAM ((1, "### stop_ip_data_channel (%s, %d) ...###\n", group, port));

  net_mutex_lock_0   (ip_tuner_lock);

  do {
	if (ip_data_channel [i].ip_addr [0] != 0) 
	  if ((net_strcmp (ip_data_channel [i].ip_addr, group) == 0) && (ip_data_channel [i].port == port)) {
		MhwTraces(1, "stop_ip_data_channel: index=%d / socket=%d\n", i, ip_data_channel [i].so_desc);
		ip_data_channel [i].ip_addr [0] = 0;
		ip_data_channel [i].port = 0;
		break;
	  }
	i++;
  } while (++i < MAX_IP_DATA_CHANNEL);

  if (i == MAX_IP_DATA_CHANNEL) {
	IP_DBG_STREAM ((1, "### stop_ip_data_channel : this channel is not started (%s, %d) ...###\n", group, port));
	error = -1;
	goto out;
  }

  so_desc = ip_data_channel [i].so_desc;

#if !defined (WIN32)
  descriptor_to_inject &= ~(1 << so_desc);
#else /* WIN32 */
  i = 1;
  while ( i < WIN_MAX_FD) {
	if (descriptor_to_inject [i] == so_desc) {
	  descriptor_to_inject [i] = 0;
	  break;
	} else
	  i++;	  
  }
  if (i == WIN_MAX_FD) {
	IP_DBG_STREAM ((1, "### stop_ip_data_channel : mauvais descripteur de socket ###\n"));	
	error = -1;
	goto out;
  }

#endif /* WIN32 */

  if ((mreq.imr_multiaddr.s_addr = inet_addr(group)) == INADDR_NONE) {
    MhwTraces (0, "stop_ip_data_channel : inet_addr failed\n");
	error = -1;
	goto out;
  }
  mreq.imr_interface.s_addr = htonl(INADDR_ANY);

  if (mhw_setsockopt(so_desc, IPPROTO_IP, IP_DROP_MEMBERSHIP, (const char*)&mreq, sizeof(mreq)) < 0) {
    MhwTraces (0, "stop_ip_data_channel : setsockopt failed\n");
	error = -1;
	goto out;
  }

  error = 0;
  
 out:
  net_mutex_unlock_0 (ip_tuner_lock);

  IP_DBG_STREAM ((1, "### stop_ip_data_channel: <error == %d> ###\n", error));
  return error;
}

#endif /* MULTI_STREAM_INJECTION */
/* #endif  *//* LOOP_USE_TCPIP_STACK */
#endif /* USE_TCPIP_STACK */
