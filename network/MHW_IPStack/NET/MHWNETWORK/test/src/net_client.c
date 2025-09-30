/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : test
**
**  COMPOSANT    : net_client.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_client.c,v 1.9 2006/12/15 08:42:06 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 22 Novembre 2006 (09:47) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <util/util.h>
#include <port/netfile.h>
#include <port/MhwMath.h>

#include <mhwcore/netinet/in.h>
#include <mhwsys/socket.h>

/**
 * net client
 */
#define CUT_MBUFF 15
#define RX_SESSION_BUFFER 1024
static char buffer [RX_SESSION_BUFFER + 1];
extern int constructBuffer (char* dest, int size);
int net_client (struct in_addr server, unsigned short port);

#define NET_ERROR(msg,error) {\
 MhwTraces (1, msg);\
 return error;\
}

/*
 * Main program
 */
int net_client (struct in_addr server, unsigned short port) {
	int                 sock = -1;
	struct sockaddr     name;
	int                 nlen = sizeof (struct sockaddr), len, tx_len = 0, rx_len = 0;
	int                 error, loop = 0;
	int                 cut_buff = CUT_MBUFF;

	MhwTraces (0, "\n demarage du Client ...\n");
	sock = mhw_socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0)
	  NET_ERROR("error : socket()\n", sock);

	net_memset (&name, 0, sizeof (struct sockaddr));
	name.sa_family = AF_INET;
	((struct sockaddr_in*)&name)->sin_port = port;
	((struct sockaddr_in*)&name)->sin_addr = server;

	error = mhw_connect (sock, &name, nlen);
	if (error != 0) {
	  mhw_close (sock);
	  NET_ERROR("error : connect()\n",error);
	}
	MhwTraces (0, "Client connecté\n");
	for (;;) {
	  len = constructBuffer (buffer, RX_SESSION_BUFFER);

	  len = NetWrite /* send */ (sock, buffer, len, 0);
	  if (len < 0) {
		mhw_close (sock);
		NET_ERROR("error : send()\n", len);
	  }
	  tx_len  += len;
	  if (cut_buff && cut_buff < len) buffer [cut_buff] = 0;
	  MhwTraces (0, "Client Tx : [%9d / %9d - %s]\n", len, tx_len, buffer);

	  buffer [0] = 0;
	  len = NetRead /* recv */ (sock, buffer, RX_SESSION_BUFFER, 0);
	  if (len < 0) {
		mhw_close (sock);
		NET_ERROR("error : recv()\n", len);
	  }
	  rx_len += len;
	  buffer[len] = 0;
	  if (cut_buff && cut_buff < len) buffer [cut_buff] = 0;
	  MhwTraces (0, "Client Rx : [%9d / %9d - %s ...]\n[loop : %d]\n", len, rx_len, buffer, ++loop);
	}
}
