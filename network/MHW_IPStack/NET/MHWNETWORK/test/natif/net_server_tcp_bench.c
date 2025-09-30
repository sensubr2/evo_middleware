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
**  COMPOSANT    : net_server_tcp_bench.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_server_tcp_bench.c,v 1.3 2006/10/04 11:59:39 lelalem Exp $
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

#define RX_SESSION_BUFFER 64*1024
static char buffer [RX_SESSION_BUFFER];

#define MhwPrint printf

#define min(x,y) ((x > y) ? y : x)

/*
 * Main program
 */
int main (int argc,char *argv[]) {
	int sock = -1, sock_con;
	int rx_total_len = 0, rx_len;
	struct sockaddr name;
	int nlen = sizeof (struct sockaddr);
	int error;
	struct timeval timeout  = {120, 0};
	struct hostent* server_name;
	struct in_addr in_server;
	char** p;
	int i = 0, loop = 0;
	time_t start, end;
	int limit, segment;

	MhwPrint ("\n Demarage du server de reception ...\n");
	if (argc < 3) {
		MhwPrint ("\n\t usage :\t %s <serveur name> <port>\n", argv[0]);
		return -1;
	}

	server_name = gethostbyname(argv[1]);
	if (server_name == 0) {
		MhwPrint ("le serveur %s est inconu\n", argv[1]);
		return errno;
	}
	for (p = server_name->h_addr_list; *p != 0; p++) {
		struct in_addr in;
/*  		char** q; */

		memcpy (&in.s_addr, *p, sizeof (in.s_addr));
/* 		MhwPrint ("%s\t%s # ", inet_ntoa(in), server_name->h_name); */
		in_server.s_addr = in.s_addr;
		break; /* on recupere la premiere adresse et on se casss */
/* 		for (q = server_name->h_aliases; *q != 0; q++) { */
/* 			MhwPrint (" %s\n", *q); */
/* 			putchar ('\n'); */
/* 		} */
	}

	sock = socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0) {
		MhwPrint ("error : socket() %d\n", errno);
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

	MhwPrint ("adress ip : [%s] \n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));
	MhwPrint ("port      : %d \n", ntohs(((struct sockaddr_in*)&name)->sin_port));

	error = listen (sock, 5);
	if (error < 0) {
		perror ("error : listen() ");
			close (sock);
		return errno;
	}

	for (;;) {
		MhwPrint("Attente de demande de connection ...%d\n", ++loop);
		rx_total_len = rx_len = 0;

		sock_con = accept (sock, &name, &nlen);
		perror("accept :");
		if (sock_con < 0) {
			MhwPrint ("error : accept() %d\n", errno);
			perror ("");
			close (sock);
			return errno;
		}
		MhwPrint("new client :\n");
		MhwPrint ("\tport    : %d\n", ntohs(((struct sockaddr_in*)&name)->sin_port));
		MhwPrint ("\tip addr : [%s]\n", inet_ntoa(((struct sockaddr_in*)&name)->sin_addr));

		error = setsockopt(sock_con, SOL_SOCKET, SO_SNDTIMEO, (caddr_t)&timeout, sizeof (struct timeval));
		if (error < 0) {
			MhwPrint ("error : setsockopt(SO_SNDTIMEO) %d\n", errno);
			perror ("setsockopt");
			close (sock_con);
			close (sock);
			return errno;
		}
		error = setsockopt(sock_con, SOL_SOCKET, SO_RCVTIMEO, (caddr_t)&timeout, sizeof (struct timeval));
		if (error < 0) {
			MhwPrint ("error : setsockopt(SO_RCVTIMEO) %d\n", errno);
			perror ("setsockopt");
			close (sock_con);
			close (sock);
			return errno;
		}

		/* Echanges d'infos entre le server et le client */
		rx_len = recv (sock_con, buffer, RX_SESSION_BUFFER, 0);
		if (rx_len < 0) {
		  perror ("recv");
		  close (sock);
		  return 0;
		}
		buffer [rx_len] = 0;
		while (buffer[i] != ';') i++;
		buffer[i] = 0;
		segment = atoi (buffer);
		limit   = atoi (&buffer[i+1]);
		
		if (segment > RX_SESSION_BUFFER) {
		  MhwPrint ("CLIENT : longueur du segment trop grande\n");
		  return 0;
		}
	  
		rx_len = send (sock_con, "OK", 2, 0);
		if (rx_len < 0) {
		  perror ("send");
		  close (sock);
		  return 0;
		}

		MhwPrint ("SERVER TCP : <segment = %8d - Limit = %8d>\n", segment, limit);

		start =  time(NULL);
		for (;rx_total_len < limit;) {
		  rx_len = recv (sock_con, buffer, segment, 0);
		  if (rx_len < 0) {
			perror ("send");
			close (sock);
			return 0;	  
		  }
		  rx_total_len += rx_len;
		}
		end =  time(NULL);
		{
		  int m, k, l, r;
		  m = rx_total_len / (1024 * 1024);
		  l = rx_total_len % (1024 * 1024);
		  k = l / 1024;
		  r = l % 1024;
		  MhwPrint ("CLIENT TCP : <Total = %4d M %4d K %4d Oct) - time = %8d sec>\n", m, k, r, end - start);
		}
	}
	return 0;
}

