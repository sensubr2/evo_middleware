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
**  IDENTIFIER   : $Id: net_server_rate.c,v 1.3 2006/10/04 12:00:03 lelalem Exp $
**
**  CREATION     : 24 Aout 2000 (17:17) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 02 Octobre 2006 (10:51) 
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

#define TX_SESSION_BUFFER 1024
static char tx_buffer [TX_SESSION_BUFFER];

#define min(x,y) ((x > y) ? y : x)

int constructAnswer (char* dest, int size);

/*
 * Main program
 */
int main (int argc,char *argv[]) {
	int sock = -1, sock_con;
	int tx_total_len = 0;
	struct sockaddr name;
	int nlen = sizeof (struct sockaddr), tx_len/*  , tx_len */;
	int error;
	struct timeval timeout  = {60, 0};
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
	  tx_total_len = tx_len = 0;
		printf("Attente de demande de connection ...%d\n", ++loop);
		tx_buffer[0] = 0;
		tx_total_len = tx_len = 0;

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
		constructAnswer (tx_buffer, TX_SESSION_BUFFER);
		start_time = time(NULL);
		for (;;) {
			tx_len = send (sock_con, tx_buffer, TX_SESSION_BUFFER, 0);
			if (tx_len < 0) {
			  printf ("error : send() %d\n", errno);
			  perror ("");
			  close (sock_con);
			  sock_con = -1;
			  break;
			}
			tx_total_len += tx_len;
			if (i++%15 == 0) {
			  current_time = time(NULL);
			  total_time = current_time - start_time;
			  if (total_time == 0)
				total_time = 1;
			  printf("[Total sent bytes = %10dKb%4d bytes] [elapsed time = %10d sec] \n[rate=%10d]\n", tx_total_len / 1024, tx_total_len % 1024, total_time, tx_total_len/total_time);
			}
		}
	}
}


/*
 * la taille de "dest" doit être inférieur ou égale à "size"
 * ceci est à la charge de l'appelant 
 */
int constructAnswer (char* dest, int size) {
  int i = 0;
  char c = 'A';
  for (i = 0; i < size; i++) {
	dest [i] = c + (i%26);
  }
  dest[i] = 0;
  return i;
}
