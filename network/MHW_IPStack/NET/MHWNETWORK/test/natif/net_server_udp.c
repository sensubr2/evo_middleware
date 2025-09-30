/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : natif
**
**  COMPOSANT    : net_server_udp.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_server_udp.c,v 1.2 2004/04/13 17:26:02 lelalem Exp $
**
**  CREATION     : 24 Aout 2000 (17:17) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 19 Mars 2004 (17:55) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdio.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
#include <sys/file.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>

#define RX_SESSION_BUFFER 1024

/*
 * Ce programme implemente un serveur simple.
 * recois des infos une chaine de caracteres
 * renvois la chaine recue.
 */

char tab [4] = {
	172, 20, 11, 173
};
/*
 * Main program
 */
int main (int argc,char *argv[]) {
	int sock = -1/*  , opt = 1 */;
	int tx_total_len = 0, rx_total_len = 0;
	struct sockaddr name;
	int nlen = sizeof (struct sockaddr), rx_len;
	int error;
	char rx_buffer [RX_SESSION_BUFFER+1];
	struct hostent* server_name;
	struct in_addr in_server;
	char** p;
/*  	unsigned long ip = (unsigned long)*tab; */
/*  	struct sockaddr_in* in_name = (struct sockaddr_in*)&name; */
	int loop = 0;

	printf ("demarage du server ...\n");
	if (argc < 3) {
		printf ("\n\t usage :\t %s <serveur name> <port>\n", argv[0]);
		return -1;
	}

	server_name = gethostbyname(argv[1]);
	if (server_name == 0) {
		printf ("le serveur %s est inconu\n", argv[1]);
		return errno;
	}
	for (p = server_name->h_addr_list; *p != 0; p++) {
		struct in_addr in;
/*  		char** q; */

		memcpy (&in.s_addr, *p, sizeof (in.s_addr));
/* 		printf ("%s\t%s # ", inet_ntoa(in), server_name->h_name); */
		in_server.s_addr = in.s_addr;
		break; /* on recupere la premiere adresse et on se casss */
/* 		for (q = server_name->h_aliases; *q != 0; q++) { */
/* 			printf (" %s\n", *q); */
/* 			putchar ('\n'); */
/* 		} */
	}

	for (;;) {

	  sock = socket (AF_INET, SOCK_DGRAM, 0);
	  if (sock < 0) {
		printf ("error : socket() %d\n", errno);
		perror ("");
		return errno;
	  }
	  
	  memset (&name, 0, sizeof (struct sockaddr));
	  name.sa_family = AF_INET;
	  ((struct sockaddr_in*)&name)->sin_addr = in_server;
	  ((struct sockaddr_in*)&name)->sin_port = htons (atoi (argv [2]));
	  error = bind (sock, &name, nlen);
	  if (error < 0) {
		perror ("error : bind()");
		close (sock);
		return errno;
	  }
	  {
		int p = 0;
		int l = 16;
		int opt_ttl = 1;
		int len = 0;
		struct sockaddr_in name;
		/* find what port system picked for us - the interface should have told 
		   me in the bind call itself, but has not been designed to */
		if (getsockname(sock, (struct sockaddr*)&name, &l) < 0) {
		  perror ("error : bind()");
		  return;
		}
		p = ntohs((&name)->sin_port);

/*  		if (setsockopt (sock, IPPROTO_IP, IP_TTL, (char*)&opt_ttl, 4)) { */
/*  		  perror ("error : setsockopt ()"); */
/*  		  return; */
/*  		} */
		opt_ttl = 0; len = 4;
		if (getsockopt (sock, /*IPPROTO_IP*/0, /*IP_TTL*/4, (char*)&opt_ttl, &len)) {
		  perror ("error : setsockopt ()");
		  return;
		}
		printf ("valeur ttl : %d\n", opt_ttl);

		opt_ttl = 0xFFFFFFFF; len = 4;
		if (getsockopt (sock, /*IPPROTO_IP*/0, IP_MULTICAST_TTL, (char*)&opt_ttl, &len)) {
		  perror ("error : setsockopt ()");
		  return;
		}
		printf ("valeur ttl : %d\n", opt_ttl);

	  }
	  printf ("adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	  printf ("port      : %d \n", ((struct sockaddr_in*)&name)->sin_port);
	  
	  printf("Attente des requetes client ...%d\n", ++loop);
	  rx_buffer[0] = 0;
	  tx_total_len = rx_total_len = rx_len = 0;
	  
	  for (;;) {
		struct sockaddr client_addr;
		int addr_len = 16;
		memset (&client_addr, 0, sizeof (client_addr));
		client_addr.sa_family = AF_INET;
		/* reception de la cmd */
		rx_buffer [0] = 0;
/*  		rx_len = recv (sock, rx_buffer, RX_SESSION_BUFFER, 0); */
		rx_len = recvfrom (sock, rx_buffer, RX_SESSION_BUFFER, 0, &client_addr, &addr_len);
		if (rx_len < 0) {
		  printf ("error : recv() %d\n", errno);
		  perror ("");
		  close (sock);
		  sock = -1;
		  break;
		}

		printf ("CLIENT ADDRESS (len=%d):\n", addr_len);
		printf ("adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&client_addr)->sin_addr));
		printf ("port      : %d \n", ((struct sockaddr_in*)&client_addr)->sin_port);

		rx_buffer[rx_len] = 0;
		rx_total_len += rx_len;
		rx_buffer [10] = 0; /* tronquer à 10 */
		printf("%d - Server Rx : %d - %s ... - total = %d\n", loop, rx_len, rx_buffer, rx_total_len);
		if (rx_len == 0) break;

		rx_len = sendto (sock, rx_buffer, rx_len, 0, &client_addr, sizeof (client_addr));
		if (rx_len < 0) {
		  printf ("error : send() %d\n", errno);
		  perror ("");
		  close (sock);
		  sock = -1;
		  break;
		}
		tx_total_len += rx_len;
		rx_buffer [10] = 0; /* tronquer à 10 */
		printf("%d - Server Tx : %d - %s ... - total = %d\n", loop, rx_len, rx_buffer, tx_total_len);
	  }
	}
}

