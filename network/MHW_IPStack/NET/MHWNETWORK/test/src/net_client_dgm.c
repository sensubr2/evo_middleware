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
**  COMPOSANT    : net_client_dgm.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_client_dgm.c,v 1.4 2005/04/26 14:42:23 lelalem Exp $
**
**  CREATION     : 24 Aout 2000 (17:17) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 26 Avril 2005 (14:02) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <util/util.h>
#include <port/netfile.h>

#include <mhwsys/socket.h>
#include <mhwcore/netinet/in.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/sockio.h>

int constructBuffer (char* dest, int size);
int dgm_client  (struct in_addr server, int port, int conn_mode);
#define RX_SESSION_BUFFER 1024
#define CUT_MBUFF 15

/*
 * client  DGM
 */
int dgm_client  (struct in_addr dst, int port, int connection_mode) {
  int error = 0, sock, namelen = sizeof (struct sockaddr);
  struct sockaddr server;
  char rx_buffer[RX_SESSION_BUFFER];
  int tx_total_len = 0, rx_total_len = 0, rx_len = 0, loop = 0;
  int                 cut_buff = CUT_MBUFF;
  int first = 1;
  MhwTraces (0, "demarage du client UDP  ...\n");
  sock = mhw_socket (AF_INET, SOCK_DGRAM, 0);
  if (sock < 0) {
	MhwTraces (0, "error : socket() %d\n", sock);
	error = sock;
	return error;
  }
	  
  rx_buffer[0] = 0;
  tx_total_len = rx_total_len = rx_len = 0;
	  
  net_memset (&server, 0, sizeof (server));
  server.sa_family = AF_INET;
  ((struct sockaddr_in*)&server)->sin_addr = dst;
  ((struct sockaddr_in*)&server)->sin_addr = dst;
  ((struct sockaddr_in*)&server)->sin_port = port;

  for (;;) {
	loop++;
	rx_len = constructBuffer (rx_buffer, RX_SESSION_BUFFER);
	if (connection_mode) {
	  if (first) {
		MhwTraces (0, "\ntry connection to <%s>\n", inet_ntoa(((struct sockaddr_in*)(&server))->sin_addr));
		error = mhw_connect (sock, &server, sizeof (server));
		if (error < 0) {
		  MhwTraces (0, "error mhw_connect () %d\n", error);
		  mhw_close (sock);
		  sock = -1;
		  break;
		}
		first = 0;
	  }
	  rx_len = NetWrite /* mhw_send */ (sock, rx_buffer, rx_len, 0);
	  if (rx_len < 0) {
		MhwTraces (0, "error NetWrite () %d\n", rx_len);
		mhw_close (sock);
		error = rx_len;
		sock = -1;
		break;
	  }
	} else {
	  rx_len = mhw_sendto (sock, rx_buffer, rx_len, 0, &server, sizeof (server));
	  if (rx_len < 0) {
		MhwTraces (0, "error mhw_sendto () %d\n", rx_len);
		mhw_close (sock);
		error = rx_len;
		sock = -1;
		break;
	  }
	}

	tx_total_len += rx_len;
	if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0;
	MhwTraces (0, "\n%8d> - Client Tx : [%8d / %8d - %s .....]\n", loop, rx_len, tx_total_len, rx_buffer);

	/* reception */
	rx_buffer [0] = 0;
	rx_len = mhw_recvfrom (sock, rx_buffer, RX_SESSION_BUFFER, 0, &server, &namelen);
	if (rx_len < 0) {
	  MhwTraces (0, "error : recv() %d\n", rx_len);
	  mhw_close (sock);
	  sock = -1;
	  error = rx_len;
	  break;
	}

	rx_buffer[rx_len] = 0;
	rx_total_len += rx_len;
	if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0;
	MhwTraces (0, "%8d> - Client Rx : [%8d / %8d - %s .....]\n", loop, rx_len, tx_total_len, rx_buffer);
	if (rx_len == 0) break;

	MhwTraces (0, "\tSERVER ADDRESS (len=%d):\n", namelen);
	MhwTraces (0, "\tadress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&server)->sin_addr));
	MhwTraces (0, "\tport      : %d \n\n", ((struct sockaddr_in*)&server)->sin_port);

  }
  return error;
}

