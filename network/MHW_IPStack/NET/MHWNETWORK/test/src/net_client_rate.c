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
**  IDENTIFIER   : $Id: net_client_rate.c,v 1.2 2005/05/04 14:07:35 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 04 Mai 2005 (11:28) 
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

#define RX_SESSION_BUFFER 1536
static char buffer [RX_SESSION_BUFFER];
int net_client_rate (struct in_addr server, unsigned short port);

#define NET_ERROR(msg,error) {\
 MhwTraces msg;\
 return error;\
}

/*
 * Main program
 */
int net_client_rate (struct in_addr server, unsigned short port) {
	int                 sock = -1;
	struct sockaddr     name;
	int                 nlen = sizeof (struct sockaddr), len/*  , tx_len = 0, rx_len = 0 */;
	int                 error/*  , loop = 0 */;

	MhwTraces (0, "\n demarage du Client ...\n");
	sock = mhw_socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0)
	  NET_ERROR((0,"error : socket()\n"),(sock));

	net_memset (&name, 0, sizeof (struct sockaddr));
	name.sa_family = AF_INET;
	((struct sockaddr_in*)&name)->sin_port = port;
	((struct sockaddr_in*)&name)->sin_addr = server;

	error = mhw_connect (sock, &name, nlen);
	if (error != 0) {
	  mhw_close (sock);
	  NET_ERROR((0,"error : connect()\n"),error);
	}
	for (;;) {
	  len = NetRead /* recv */ (sock, buffer, RX_SESSION_BUFFER, 0);
	  if (len < 0) {
		mhw_close (sock);
		NET_ERROR((0,"error : recv()\n"),len);
	  }
	}
}
