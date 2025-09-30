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
**  COMPOSANT    : net_server_rx_bench.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_server_rx_bench.c,v 1.3 2006/05/03 13:09:02 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 12 Avril 2006 (11:24) 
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
#include <port/rt_api.h>

#include <mhwcore/netinet/in.h>
#include <mhwsys/socket.h>

#define RX_SESSION_BUFFER 64*1024
static char buffer [RX_SESSION_BUFFER];

int net_server_rx_bench (struct in_addr server, unsigned short port);

/*
 * Main program
 */
int net_server_rx_bench (struct in_addr server, unsigned short port) {
	int sock = -1, sock_con;
	int rx_total_len = 0;
	struct sockaddr name;
	int nlen = sizeof (struct sockaddr), rx_len;
	int error;
/*  	struct hostent* server_name; */
/*  	struct in_addr in_server; */
/*  	char** p; */
	int i = 0, loop = 0;
	int limit, segment;
	long start, end;

	MhwTraces (0, "\n Demarage du server de reception (bench de rx) ...\n");

	sock = mhw_socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0) {
		MhwTraces (0, "SERVEUR RX : error : socket() %d\n", sock);
		return sock;
	}

	net_memset (&name, 0, sizeof (struct sockaddr));
	name.sa_family = AF_INET;
	((struct sockaddr_in*)&name)->sin_addr = server;
	((struct sockaddr_in*)&name)->sin_port = port;
	error = mhw_bind (sock, &name, nlen);
	if (error < 0) {
		MhwTraces (0, "SERVEUR RX : error : bind() %d", sock);
		mhw_close (sock);
		return sock;
	}

	MhwTraces (0, "SERVEUR RX : adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	MhwTraces (0, "SERVEUR RX : port      : %d \n", ((struct sockaddr_in*)&name)->sin_port);
	error = mhw_listen (sock, 5);
	if (error < 0) {
	  MhwTraces (0, "SERVEUR RX : error : listen() %d", error);
	  mhw_close (sock);
	  return error;
	}

	for (;;) {
		MhwTraces (0, "SERVEUR RX : Attente de demande de connection ...%d\n", ++loop);
		buffer[0] = 0;
		rx_total_len = rx_len = 0;

		sock_con = mhw_accept (sock, &name, &nlen);
		if (sock_con < 0) {
			MhwTraces (0, "SERVEUR RX : error : accept() %d\n", sock_con);
			mhw_close (sock);
			return sock_con;
		}
		MhwTraces (0, "new client :\n");
		MhwTraces (0, "\tport    : %d\n", ((struct sockaddr_in*)&name)->sin_port);
		MhwTraces (0, "\tip addr : [%s]\n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));


			rx_len = NetRead /* recv */ (sock_con, buffer, RX_SESSION_BUFFER, 0);
			if (rx_len < 0) {
				MhwTraces (0, "SERVEUR RX : error : recv() %d\n", rx_len);
				mhw_close (sock_con);
				return 0;
			}
			buffer [rx_len] = 0;
			while (buffer[i] != ';') i++;
			buffer[i] = 0;
			segment = net_atoi (buffer);
			limit   = net_atoi (&buffer[i+1]);

			if (segment > RX_SESSION_BUFFER) {
			  MhwTraces (0, "SERVEUR RX :  longueur du segment trop grande\n");
			  return 0;
			}


			rx_len = NetWrite /* send */ (sock_con, "OK", 2, 0);
			if (rx_len < 0) {
				MhwTraces (0, "SERVEUR RX : error : NetWrite() %d\n", rx_len);
				mhw_close (sock_con);
				return 0;
			}
		MhwTraces (0, "SERVEUR RX : <segment = %8d - Limit = %8d>\n", segment, limit);

		start =  MhwTime (NET_NULL);
		for (;rx_total_len < limit;) {
#ifdef THREAD_SEQ
  THREAD_SEQ_SET("APL", 3, 0);
#endif
			rx_len = NetRead /* recv */ (sock_con, buffer, segment, 0);
#ifdef THREAD_SEQ
  THREAD_SEQ_SET("APL", 3, 1);
#endif
			if (rx_len < 0) {
				MhwTraces (0, "SERVEUR RX : error : recv() %d\n", rx_len);
				mhw_close (sock_con);
				sock_con = -1;
				break;
			}
			rx_total_len += rx_len;
			 MhwTraces (0, ".");
		}
		MhwTraces (0, "\n");

		end =  MhwTime(NET_NULL);
		{
		  int m, k, l, r;
		  m = rx_total_len / (1024 * 1024);
		  l = rx_total_len % (1024 * 1024);
		  k = l / 1024;
		  r = l % 1024;
		  MhwTraces (0, "SERVEUR RX : <Total = %4d M %4d K %4d Oct) - time = %8d sec>\n", m, k, r, end - start);
		}
	}
}

