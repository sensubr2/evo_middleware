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
**  COMPOSANT    : net_server_dgm.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_server_dgm.c,v 1.3 2005/04/26 14:42:23 lelalem Exp $
**
**  CREATION     : 24 Aout 2000 (17:17) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 26 Avril 2005 (14:06) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#define RX_SESSION_BUFFER 1024
#define CUT_MBUFF 15

/*
 * Ce programme implemente un serveur simple.
 * recois des infos une chaine de caracteres
 * renvois la chaine recue.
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

int dgm_server  (struct in_addr server, int port);

/*
 * client / server DGM
 */
int dgm_server  (struct in_addr server, int port) {
	int sock, error, namelen = sizeof (struct sockaddr);
	struct sockaddr name;
	char rx_buffer[RX_SESSION_BUFFER];
	int tx_total_len = 0, rx_total_len = 0, rx_len = 0, loop = 0;
	int cut_buff = CUT_MBUFF;

	MhwTraces (0, "demarage du server UDP  ...\n");
	for (;;) {
	  sock = mhw_socket (AF_INET, SOCK_DGRAM, 0);
	  if (sock < 0) {
		MhwTraces (0, "error : socket() %d\n", sock);
		return sock;
	  }
	  
	  net_memset (&name, 0, sizeof (struct sockaddr));
	  name.sa_family = AF_INET;
	  ((struct sockaddr_in*)&name)->sin_addr = server;
	  ((struct sockaddr_in*)&name)->sin_port = port;
	  error = mhw_bind (sock, &name, sizeof (struct sockaddr));
	  if (error < 0) {
		MhwTraces (0, "error bind() : %d", error);
		mhw_close (sock);
		return error;
	  }

	  /* find what port system picked for us - the interface should have told 
		 me in the bind call itself, but has not been designed to */
	  if ((error = mhw_getsockname(sock, (struct sockaddr*)&name, &namelen)) < 0) {
		MhwTraces (0, "error bind() %d \n", error);
		return error;
	  }
	  MhwTraces (0, "adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	  MhwTraces (0, "port      : %d \n", ((struct sockaddr_in*)&name)->sin_port);

	  {
		int p = 0;
		int opt_ttl = 1;
		int len = 0;
		p = ntohs(((struct sockaddr_in*)(&name))->sin_port);

		opt_ttl = 0; len = 4;
		if ((error = mhw_getsockopt (sock, IPPROTO_IP, IP_TTL, (char*)&opt_ttl, &len)) < 0) {
		  MhwTraces (0, "error getsockopt () : %d\n", error);
		  return error;
		}
		MhwTraces (0, "valeur ttl : %d\n", opt_ttl);

		opt_ttl = 0xFFFFFFFF; len = 4;
		if ((error = mhw_getsockopt (sock, IPPROTO_IP, IP_MULTICAST_TTL, (char*)&opt_ttl, &len)) < 0) {
		  MhwTraces (0, "error getsockopt () %d \n", error);
		  return error;
		}
		MhwTraces (0, "valeur ttl : %d\n", opt_ttl);
	  }
	  
	  MhwTraces (0, "Attente des requetes client ...%d\n", ++loop);
	  rx_buffer[0] = 0;
	  tx_total_len = rx_total_len = rx_len = 0;
	  
	  for (;;) {
		struct sockaddr client_addr;
		int addr_len = 16;
		loop++;
		net_memset (&client_addr, 0, sizeof (client_addr));
		client_addr.sa_family = AF_INET;
		/* reception de la cmd */
		rx_buffer [0] = 0;
		rx_len = mhw_recvfrom (sock, rx_buffer, RX_SESSION_BUFFER, 0, &client_addr, &addr_len);
		if (rx_len < 0) {
		  MhwTraces (0, "error : recv() %d\n", rx_len);
		  mhw_close (sock);
		  sock = -1;
		  break;
		}

		MhwTraces (0, "\nCLIENT ADDRESS (len=%d):\n", addr_len);
		MhwTraces (0, "adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&client_addr)->sin_addr));
		MhwTraces (0, "port      : %d \n", ((struct sockaddr_in*)&client_addr)->sin_port);

		rx_buffer[rx_len] = 0;
		rx_total_len += rx_len;
		if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0;
		MhwTraces (0, "%8d> - Server Rx : [%8d / %8d - %s .....]\n", loop, rx_len, tx_total_len, rx_buffer);
		if (rx_len == 0) break;

		rx_len = mhw_sendto (sock, rx_buffer, rx_len, 0, &client_addr, sizeof (client_addr));
		if (rx_len < 0) {
		  MhwTraces (0, "error : send() %d\n", rx_len);
		  mhw_close (sock);
		  sock = -1;
		  break;
		}
		tx_total_len += rx_len;
		if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0;
		MhwTraces (0, "\n%8d> - Client Tx : [%8d / %8d - %s .....]\n", loop, rx_len, tx_total_len, rx_buffer);
	  }
	}
}

