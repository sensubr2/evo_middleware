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
**  COMPOSANT    : net_server.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_server.c,v 1.11 2006/05/03 13:09:02 lelalem Exp $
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

#include <mhwcore/netinet/in.h>
#include <mhwsys/socket.h>

#define CUT_MBUFF 15
#define RX_SESSION_BUFFER 1024
#define TX_SESSION_BUFFER 1024
static char rx_buffer [RX_SESSION_BUFFER];
/*  static char tx_buffer [TX_SESSION_BUFFER]; */

/*
 * size : taille des donnees attendu
 * src  : commande
 * dest : dest : resultat du parsing, 
 * c'est un tableau de 3 string
 * 1 -> le type de l'operation
 * 2 -> l'organisation des data
 * 3 -> la longueur souhaitee 
 */
extern int constructAnswer (char* dest, char* src, int size);
int net_server (struct in_addr server, unsigned short port);

/*
 * Main program
 */
int net_server (struct in_addr server, unsigned short port) {
	int sock = -1, sock_con;
	int tx_total_len = 0, rx_total_len = 0;
	struct sockaddr name, my_address;
	int nlen = sizeof (struct sockaddr), rx_len/*  , tx_len */;
	int error;
/*  	struct hostent* server_name; */
/*  	struct in_addr in_server; */
/*  	char** p; */
	int loop = 0;

#ifdef TEST_TRACES
  	int cut_buff = CUT_MBUFF;
#endif

	long t_start = 0, t_end = 0;

/* 	MhwTraces (0, "\nServer begining ...\n"); */

	sock = mhw_socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0) {
		MhwTraces (0, "error : socket() %d\n", sock);
		return sock;
	}

	net_memset (&my_address, 0, sizeof (struct sockaddr));
	my_address.sa_family = AF_INET;
	((struct sockaddr_in*)&my_address)->sin_addr = server;
	((struct sockaddr_in*)&my_address)->sin_port = port;
	error = mhw_bind (sock, &my_address, nlen);
	if (error < 0) {
		MhwTraces (0, "error : bind() %d", sock);
		mhw_close (sock);
		return sock;
	}

	error = mhw_listen (sock, 5);
	if (error < 0) {
	  MhwTraces (0, "error : listen() %d", error);
	  mhw_close (sock);
	  return error;
	}

	for (;;) {
	  net_memset (&name, 0, sizeof (struct sockaddr));
	  MhwTraces (0, "Waiting of clients connection requests ... <count:%d> \nServer address : <%s / %d> \n",
				   ++loop, inet_ntoa(((struct sockaddr_in*)&my_address)->sin_addr), ntohs (((struct sockaddr_in*)&my_address)->sin_port));
		rx_buffer[0] = 0;
		tx_total_len = rx_total_len = rx_len = 0;

		sock_con = mhw_accept (sock, &name, &nlen);
		if (sock_con < 0) {
			MhwTraces (0, "error : accept() %d\n", sock_con);
			mhw_close (sock);
			return sock_con;
		}
		MhwTraces (0, "new client :\n");
		MhwTraces (0, "\tport    : %d\n", ((struct sockaddr_in*)&name)->sin_port);
		MhwTraces (0, "\tip addr : [%s]\n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
		t_start = MhwGetTimeOfDay (NET_NULL);
		for (;;) {
		  /* reception de la cmd */
#ifdef TEST_TRACES
			rx_buffer [0] = 0;
#endif
			rx_len = NetRead /* recv */ (sock_con, rx_buffer, RX_SESSION_BUFFER, 0);
			if (rx_len < 0) {
				MhwTraces (0, "error : recv() %d\n", rx_len);
				mhw_close (sock_con);
				sock_con = -1;
				break;
			}

#ifdef TEST_TRACES
			rx_buffer[rx_len] = 0;
#endif
			rx_total_len += rx_len;

#ifdef TEST_TRACES
			if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0;
			MhwTraces (0, "%d - Server Rx : [%9d / %9d - %s ..... ]\n", loop, rx_len, rx_total_len, rx_buffer);
#endif

			if (rx_len == 0) break;
			rx_len = NetWrite /* send */ (sock_con, rx_buffer, rx_len, 0);
			if (rx_len < 0) {
			  MhwTraces (0, "error : send() %d\n", rx_len);
			  mhw_close (sock_con);
			  sock_con = -1;
			  break;
			}
			tx_total_len += rx_len;
#ifdef TEST_TRACES
			if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0;
			MhwTraces (0, "%d - Server Tx : [%9d / %9d - %s ..... ]\n", loop, rx_len, tx_total_len, rx_buffer);
#endif
		}
		t_end = MhwGetTimeOfDay (NET_NULL);
		MhwTraces (0, "Server : [rx = %d / tx = %d / time = %d]\n", rx_total_len / (1024*1024), tx_total_len / (1024*1024), (t_end - t_start) / 100);
	}
}

