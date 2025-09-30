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
**  COMPOSANT    : net_server_tcp.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_server_tcp.c,v 1.7 2006/12/15 08:42:45 lelalem Exp $
**
**  CREATION     : 24 Aout 2000 (17:17) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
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
#include <time.h>


#define CUT_MBUFF 15

#define RX_SESSION_BUFFER 1024
#define TX_SESSION_BUFFER 1024
static char rx_buffer [RX_SESSION_BUFFER];
/*  static char tx_buffer [TX_SESSION_BUFFER]; */

#define min(x,y) ((x > y) ? y : x)

int constructAnswer (char* dest, char* src, int size);

/*
 * Main program
 */
int main (int argc,char *argv[]) {
	int sock = -1, sock_con;
	int tx_total_len = 0, rx_total_len = 0, total_rx_tx;
	struct sockaddr name;
	int nlen = sizeof (struct sockaddr), rx_len/*  , tx_len */;
	int error;
	struct timeval timeout  = {120, 0};
	struct hostent* server_name;
	struct in_addr in_server;
	char** p;
	int loop = 0;
/*  	int cut_buff = CUT_MBUFF; */
	time_t start_time, current_time, total_time;

	printf ("\n Demarage du server ...\n");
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

	sock = socket (AF_INET, SOCK_STREAM, 0);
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

	printf ("adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	printf ("port      : %d \n", ntohs(((struct sockaddr_in*)&name)->sin_port));

	error = listen (sock, 5);
	if (error < 0) {
		perror ("error : listen() ");
			close (sock);
		return errno;
	}

 
	for (;;) {
	  int i = 0;
		printf("Attente de demande de connection ...%d\n", ++loop);
		rx_buffer[0] = 0;
		tx_total_len = rx_total_len = rx_len = 0;

		sock_con = accept (sock, &name, &nlen);
		perror("accept :");
		if (sock_con < 0) {
			printf ("error : accept() %d\n", errno);
			perror ("");
			close (sock);
			return errno;
		}
		printf("new client :\n");
		printf ("\tport    : %d\n", ntohs(((struct sockaddr_in*)&name)->sin_port));
		printf ("\tip addr : [%s]\n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));

		error = setsockopt(sock_con, SOL_SOCKET, SO_SNDTIMEO, (caddr_t)&timeout, sizeof (struct timeval));
		if (error < 0) {
			printf ("error : setsockopt(SO_SNDTIMEO) %d\n", errno);
			perror ("setsockopt");
			close (sock_con);
			close (sock);
			return errno;
		}
		error = setsockopt(sock_con, SOL_SOCKET, SO_RCVTIMEO, (caddr_t)&timeout, sizeof (struct timeval));
		if (error < 0) {
			printf ("error : setsockopt(SO_RCVTIMEO) %d\n", errno);
			perror ("setsockopt");
			close (sock_con);
			close (sock);
			return errno;
		}

		  start_time = time(NULL);
		for (;;) {
		  /* reception de la cmd */
			rx_buffer [0] = 0;
			rx_len = recv (sock_con, rx_buffer, RX_SESSION_BUFFER, 0);
			if (rx_len < 0) {
			  if (rx_len != 0) {
				printf ("error : recv() %d\n", errno);
				perror ("");
			  }
				close (sock_con);
				sock_con = -1;
				break;
			}
			rx_buffer[rx_len] = 0;
			rx_total_len += rx_len;

/*  			if (cut_buff && cut_buff < rx_len) rx_buffer [cut_buff] = 0; */
/*  			printf("%d - Server Rx : [%9d / %9d - %s ..... ]\n", loop, rx_len, rx_total_len, rx_buffer); */
			if (rx_len == 0) break;
/*  			tx_len = constructAnswer (tx_buffer, rx_buffer, min (rx_len, TX_SESSION_BUFFER)); */
/*  			rx_len = send (sock_con, tx_buffer, tx_len, 0); */
			rx_len = send (sock_con, rx_buffer, rx_len, 0);
			if (rx_len < 0) {
			  printf ("error : send() %d\n", errno);
			  perror ("");
			  close (sock_con);
			  sock_con = -1;
			  break;
			}
/*  			tx_total_len += rx_len; */
			tx_total_len += rx_len;
/*  			if (cut_buff && cut_buff < rx_len) tx_buffer [cut_buff] = 0; */
/*  			printf("%d - Server Tx : [%9d / %9d - %s ..... ]\n", loop, rx_len, tx_total_len, tx_buffer); */
/*  			printf("%d - Server Tx : [%9d / %9d - %s ..... ]\n", loop, rx_len, tx_total_len, tx_buffer); */
			if (i++%10 == 0) {
			  current_time = time(NULL);
			  total_rx_tx = rx_total_len+tx_total_len;
			  total_time = current_time - start_time;
			  if (total_time == 0)
				total_time = 1;
			  printf("[Total bytes exchanged bytes (TX+RX)=%10d] [elapsed time=%10d] \n[rate=%10d] \n[rx len=%10d] \n[tx len=%10d]\n", 
					 total_rx_tx, total_time, total_rx_tx/total_time, rx_total_len, tx_total_len);
			}
		}
	}
}


/*
 * la taille de "dest" doit être inférieur ou égale à "size"
 * ceci est à la charge de l'appelant 
 */
int constructAnswer (char* dest, char* src, int size) {
  int i = 0, j = 0;
  for (i = 0; i < size; i++, j++) {
	dest [i] = src [j];
  }
  dest[i] = 0;
  return i;
}
