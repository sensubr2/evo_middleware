/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
    XCOMSOCKGLUE.C is ported from file IRDSOCKGLUE.C from G5.

	IRDSOCKGLUE.C provides socket backend to the standard XTV Communication
	library.
	This module was developed for XTV Simulator to test NdsCore env, but it is
	Generic enough to be ported to any other platform with an IP stack available.
	This file implements both the Client Side and the server side.
	The code differentiating client and server is mostly in COM_init()
	surrounded by #ifdef (and a little workaround in NDS_GetCOMmsg, see remarks
	below...)
	The current implementation is over TCP, we get the reliability of the protocol
	(retransmissions are dealt in protocol level)
	However:
	TCP is also maintaining the connection state
	The only reasonable place to connect is in COM_init().
	As the Send and Receive run in independent tasks so a model of per
	'RPC call' connection is harder to implement (especially given the
	fact that the communication layer in the current design is unaware to session
	so a given Send command could be either a marshal back or a marshal forward
	It's impossible to know when a session begins or ends (seesion_id passed to
	NDS_SendCOMmsg and NDS_GetCOMmsg might ease the pain...)

	in order to prevent rebooting the server every time the client is
	crashing I've introduced an auto-detection, if the server gets
	an error indicating connection reset it will re-init itself going back
	to listen mode, it's a little hacky, but it's the best I could come up with given
	the dictated interface of this module.
	see the server specific part in NDS_SendCOMmsg()

	Author: Shai Kroner, 2004

  ===========================================================================


\*****************************************************************************/
#ifdef IP_ADDRESS_PLATFORM

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h> /* sockaddr_in{} and other Internet defns */
#include <arpa/inet.h> /* inet(3) functions */
#include <fcntl.h>


#include <errno.h>
//#include "winsock2.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "ndscomglue.h"
/******************************************************************************
 *
 * CLIENT / SERVER DEFINITIONS
 *
 * the following must be defined correctly.
 * basically the server is the one that is alive first, that's all the
 * requirments, as far as this implementation cares!
 ******************************************************************************/
/* #define SOCKET_GLUE_CLIENT or #define SOCKET_GLUE_SERVER
/******************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef XCOMDBG
#define XCOMDBG printf
#endif

typedef struct _nds_rpc_protocol
{
	unsigned long		packet_size;
	unsigned char		header_size;
	unsigned char		sync_bytes[3];
	unsigned char		protocol_version;
	unsigned char		reserved1;
	unsigned char		reserved2;
	unsigned char		reserved3;
	unsigned long		session_id;
}nds_rpc_protocol_header;

#define RPC_PROTO_REMOTE_IP		"127.0.0.1"
#define RPC_PROTO_PORT			20043

#define MODULE_VER  "1.0"
#define MODULE_NAME "ird socket glue"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
static const char *HelloString = "@(#)"MODULE_NAME":"MODULE_VER" "__DATE__" " __TIME__;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int					g_socket;
static long						g_session_id = 0;
int				server_listen_socket;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS NDSCOM_Init(void)
{
//	WSADATA				wsaData;
	struct sockaddr_in	service_address, client_address;
	int				server_listen_socket;
	int					client_address_size;
	unsigned long		last_error = 0;
	int mode = 1; /* non zero value is non - blocking */

//	int iResult = WSAStartup( MAKEWORD(2,2), &wsaData );

/*	if ( iResult != NO_ERROR )
		return (X_ERROR);*/
	XCOMDBG("%s\n", HelloString);
	XCOMDBG (" NDSCOM_Init: waiting for client to connect..... \n");
	service_address.sin_family = AF_INET;
	service_address.sin_port = htons(RPC_PROTO_PORT);

#ifdef SOCKET_GLUE_CLIENT
	/*
		if it's a client we must explicitly create the socket
		we're going to use
	*/

	g_socket = socket( AF_INET, SOCK_STREAM, 0); /*IPPROTO_TCP );*/

	if ( g_socket == INVALID_SOCKET ) {
//		last_error = errno;
//		WSACleanup();
		XCOMDBG (" SOCKET_GLUE_CLIENT socket() failed \n");
		return X_ERROR;
	}

    service_address.sin_addr.s_addr = inet_addr(RPC_PROTO_REMOTE_IP);
	if(connect(g_socket, (struct sockaddr*)&service_address, sizeof(service_address))<0) {
//		last_error = WSAGetLastError();
//		WSACleanup();
		close(g_socket);
		XCOMDBG (" SOCKET_GLUE_CLIENT connect() failed \n");
		return X_ERROR;
	}

#elif defined SOCKET_GLUE_SERVER
	service_address.sin_addr.s_addr=htonl(INADDR_ANY);

	server_listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if ( server_listen_socket == -1 ) {
//		last_error = WSAGetLastError();
//		WSACleanup();
		XCOMDBG (" SOCKET_GLUE_SERVER socket() failed \n");
		return X_ERROR;
	}

	if(bind(server_listen_socket, (struct sockaddr*)&service_address, sizeof(service_address))<0) {
//		last_error = WSAGetLastError();
//		WSACleanup();
		close(server_listen_socket);
		XCOMDBG (" SOCKET_GLUE_SERVER bind() failed \n");
		return X_ERROR;
	}
	if(listen(server_listen_socket, 5)<0) {
//		last_error = WSAGetLastError();
//		WSACleanup();
		close(server_listen_socket);
		XCOMDBG (" SOCKET_GLUE_SERVER listen() failed \n");
		return X_ERROR;
    }
	/*
		if it's a server we get the socket we're going to use
		from the system call accept()
	*/
	client_address_size = sizeof(client_address);
	g_socket = accept(server_listen_socket, (struct sockaddr*)&client_address,& client_address_size);
	if(g_socket < 0)
    {
//		last_error = WSAGetLastError();
//		WSACleanup();
		close(server_listen_socket);
		XCOMDBG (" SOCKET_GLUE_SERVER accept() failed \n");
		return X_ERROR;
    }
#else

#error "SOCKET_GLUE_SERVER or SOCKET_GLUE_CLIENT mostr be defined!"

#endif
/* If mode != 0, non-blocking mode is enabled */
	fcntl(g_socket,F_SETFL,O_NONBLOCK);
//	ioctlsocket(g_socket, FIONBIO, (u_long FAR*) &mode);
//	last_error = WSAGetLastError();
	XCOMDBG ("NDSCOM_Init: SOCKET_GLUE_SERVER connection established returning %d %d\n",0,X_ERROR);
	return 0;
}

/*===========================================================================*/
XSTATUS NDSCOM_SendMsg(XUCHAR *msg)
{	int bytesSent;
	unsigned long last_error;
	bytesSent = send( g_socket, msg, HARM_MSG_DATA_LEN + 5*sizeof(XULONG), 0 );
//	XCOMDBG ("NDSCOM_SendMsg: message sent\n");
//	last_error = WSAGetLastError();
	return 0;
}

/*===========================================================================*/
XSTATUS NDSCOM_ReceiveMsg(XUCHAR *msg)
{
	int				bytesGot;
	unsigned long	last_error;

	 bytesGot = recv(g_socket, msg, HARM_MSG_DATA_LEN, 0);
//	 last_error = WSAGetLastError();

	 if (bytesGot == -1)
	 {
//	 XCOMDBG ("NDSCOM_ReceiveMsg: recieved a message\n");
		 /*	non blocking socket will return WSAEWOULDBLOCK when
			the socket buffer is empty */
		 while (bytesGot == -1)
		 {
			 /* wait a bit. this also allows the RT scheduler to kick in */
			 X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec() / 100 );
			 bytesGot = recv(g_socket, msg, HARM_MSG_DATA_LEN + 5*sizeof(XULONG), 0);
//			 last_error = WSAGetLastError();
		 }
	 }
	 if (bytesGot == 0)
	 {
		 XCOMDBG ("NDSCOM_ReceiveMsg: connection lost trying to regain connection\n");
		 close(g_socket);
		 close(server_listen_socket);
		 NDSCOM_Init();
		 /* we cant just return error as the 'receive thread' will die.
		    so we just call ourselves back, hoping we won't get
			into endless recursion
		 */
         return NDSCOM_ReceiveMsg (msg);
	}
#ifdef SOCKET_GLUE_SERVER
		/*
		if the connection was reset it might due to the client
		has crashed.. so we want to re-establish the TCP connection
		*/
/*	 if (WSAECONNRESET == last_error) {
		 WSACleanup();
         NDSCOM_Init();
		 /* we cant just return error as the 'receive thread' will die.
		    so we just call ourselves back, hoping we won't get
			into endless recursion
		 */
/*         return NDSCOM_ReceiveMsg (msg);
	 }*/
#endif
	return 0;
}

XSTATUS NDSCOM_Close(void)
{

	close(g_socket);

	return 0;
	
}

#endif // IP_ADDRESS_PLATFORM
