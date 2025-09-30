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
**  COMPOSANT    : net_client_udp.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_client_udp.c,v 1.2 2004/04/13 17:26:02 lelalem Exp $
**
**  CREATION     : 24 Aout 2000 (17:17) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 19 Mars 2004 (17:54) 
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
 * Main program
 */
int main (int argc,char *argv[]) {
	int sock = -1/*  , opt = 1 */;
	int tx_total_len = 0, rx_total_len = 0;
	char rx_buffer [RX_SESSION_BUFFER+1];
	struct sockaddr name;
	int nlen = sizeof (struct sockaddr), rx_len;
	int error;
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
/*  	  ((struct sockaddr_in*)&name)->sin_addr = in_server; */
/*  	  ((struct sockaddr_in*)&name)->sin_port = atoi (argv [2]); */
	  error = bind (sock, &name, nlen);
	  if (error < 0) {
		perror ("error : bind()");
		close (sock);
		return errno;
	  }
	  /* find what port system picked for us */
	  if (getsockname(sock, (struct sockaddr*)&name, &nlen) < 0) {
		perror ("error : bind()");
		return;
	  }
	  printf ("my adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	  printf ("my port      : %d \n", ((struct sockaddr_in*)&name)->sin_port);
	  
	  printf("Attente des requetes client ...%d\n", ++loop);
	  rx_buffer[0] = 0;
	  tx_total_len = rx_total_len = rx_len = 0;
	  
	  ((struct sockaddr_in*)&name)->sin_addr = in_server;
	  ((struct sockaddr_in*)&name)->sin_port = htons (atoi (argv [2]));
	  printf ("server adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	  printf ("server port      : %d \n", ((struct sockaddr_in*)&name)->sin_port);
	  for (;;) {
		do {
		  rx_len = random () % RX_SESSION_BUFFER;
		  printf ("Client : calcul de la longueur des données à envoyées = %d\n", rx_len);
		} while (rx_len == 0);
		constructBuffer (rx_buffer, rx_len);
		
		rx_len = sendto (sock, rx_buffer, rx_len, 0, &name, sizeof (name));
		if (rx_len < 0) {
		  printf ("error : send() %d\n", errno);
		  perror ("");
		  close (sock);
		  sock = -1;
		  break;
		}
		tx_total_len += rx_len;
		rx_buffer [10] = 0; /* tronquer à 10 */
		printf("%d - Client Tx : %d - %s ... - total = %d\n", loop, rx_len, rx_buffer, tx_total_len);

		/* reception de la cmd */
		rx_buffer [0] = 0;
		rx_len = recvfrom (sock, rx_buffer, RX_SESSION_BUFFER, 0, &name, &nlen);
		if (rx_len < 0) {
		  printf ("error : recv() %d\n", errno);
		  perror ("");
		  close (sock);
		  sock = -1;
		  break;
		}

		printf ("SERVER ADDRESS (len=%d):\n", nlen);
		printf ("adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
		printf ("port      : %d \n", ((struct sockaddr_in*)&name)->sin_port);

		rx_buffer[rx_len] = 0;
		rx_total_len += rx_len;
		rx_buffer [10] = 0; /* tronquer à 10 */
		printf("%d - Server Rx : %d - %s ... - total = %d\n", loop, rx_len, rx_buffer, rx_total_len);
		if (rx_len == 0) break;
	  }
	}
}

/*
 * la taille de "dest" doit être inférieur ou égale à "size"
 * ceci est à la charge de l'appelant 
 */
static unsigned int cur_char = 0;
int constructBuffer (char* dest, int size) {
  char c = 'A';
  int i, j, k = 0;
  for (i = 0; i < size; i++) {
	j = ((i + cur_char) % 26);
	if (j == 0) k++;
	c = ((k%2) ? 'A' : 'a') + j; 
	dest [i] = c;	  
  }
  dest[i] = 0;
  cur_char += size;
  return i;
}
