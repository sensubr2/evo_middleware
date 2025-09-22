/*  ================================================================================================
    Copyright (c) 1995 - 2011 : NDS Limited

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be 
    used except in accordance with the terms of the license that you have entered into with NDS 
    Limited. Use of this material without an express license from NDS Limited shall be an 
    infringement of copyright and any other intellectual property rights that may be incorporated 
    with this material. This software is intended for internal use only and is supplied "AS-IS" with 
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

	@brief              Header file to hide differences between Berkeley socket and Winsock

    ============================================================================================= */

#ifndef H_PORT_SOCKET
#define H_PORT_SOCKET

#ifdef WINDOWS_SOCKETS
#include <winsock2.h>
#include <Ws2tcpip.h>
#include <windows.h> /* try */
#include <winsock.h> /* try */

#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#endif

#ifdef WINDOWS_SOCKETS
typedef WSADATA SOCKET_DATA_T;
typedef int SOCK_PORT_LEN_T;
static unsigned long io_value;
#define SOCK_PORT_TTL_TYPE					char 
#define SOCK_PORT_SO_ERROR_TYPE				DWORD 
#define SOCK_PORT_Startup(socket_data)		(WSAStartup(MAKEWORD(2,0), &(socket_data)))
#define SOCK_PORT_Shutdown()				(void)WSACleanup()
#define SOCK_PORT_Close(s)					closesocket(s)
#define SOCK_PORT_SetNonblocking(s)			(io_value=1UL, ioctlsocket(s, FIONBIO, &io_value))
#define SOCK_PORT_SetBlocking(s)			(io_value=0UL, ioctlsocket(s, FIONBIO, &io_value))
#define SOCK_PORT_GET_ERROR					WSAGetLastError()
#define SOCK_PORT_OBSOLETE_GET_ERROR		WSAGetLastError() 
#define SOCK_PORT_ERR_PEER_DISCONNECTED		WSAECONNRESET
#define SOCK_PORT_ERR_WOULD_BLOCK			WSAEWOULDBLOCK
#define SOCK_PORT_ERR_ADDR_NOT_AVAIL		WSAEADDRNOTAVAIL
#define SOCK_PORT_ERR_IN_PROGRESS			WSAEINPROGRESS
#else
typedef int SOCKET_DATA_T;
typedef socklen_t SOCK_PORT_LEN_T;
#define SOCK_PORT_TTL_TYPE					int
#define SOCK_PORT_SO_ERROR_TYPE				int 
#define SOCK_PORT_Startup(socket_data)		(socket_data = 0)
#define SOCK_PORT_Shutdown()
#define SOCK_PORT_Close(s)					close(s)
#define SOCK_PORT_SetNonblocking(s)			fcntl(s, F_SETFL, O_NONBLOCK)
#define SOCK_PORT_SetBlocking(s)			fcntl(s, F_SETFL, 0)
#define SOCK_PORT_GET_ERROR					errno
/* h_errno method  of returning errors is used only in connection with obsolescent functions */
#define SOCK_PORT_OBSOLETE_GET_ERROR 	    h_errno 
#define SOCK_PORT_ERR_PEER_DISCONNECTED		ECONNABORTED
#define SOCK_PORT_ERR_WOULD_BLOCK			EWOULDBLOCK
#define SOCK_PORT_ERR_ADDR_NOT_AVAIL		EADDRNOTAVAIL
#define SOCK_PORT_ERR_IN_PROGRESS			EINPROGRESS
#endif
#endif  /* H_PORT_SOCKET */


