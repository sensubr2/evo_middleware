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
**  COMPOSANT    : net_client_tcp_bench.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_client_tcp_bench.c,v 1.3 2005/04/26 14:42:19 lelalem Exp $
**
**  CREATION     : 19 Juillet 2000 (18:16) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 21 Mars 2005 (13:29) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
#include <sys/file.h>
#include <unistd.h>
#include <fcntl.h>

#define CUT_MBUFF 15

int net_client (struct in_addr server, int port);

int main (int argc,char *argv[]) {
  struct in_addr server;
  int port, ok;

	if (argc < 3) {
		printf ("\n\t usage :\t %s <serveur name> <port>\n", argv[0]);
		return -1;
	}
	ok = inet_aton (argv[1], &server);
	if (ok) {
	  port = atoi (argv[2]);
	  ok = net_client (server, port);
	} else
	  printf ("\nadresse not valid : %s\n", argv[1]);
	printf ("\n\t error : %d\n", ok);
}

#define XXX_SUN
#define MhwPrint printf
/**
 * net client
 */
#define RX_SESSION_BUFFER 1024
static char buffer [RX_SESSION_BUFFER];
int constructBuffer (char* dest, int size);

#ifdef XXX_SUN
#define NET_ERROR(msg,error) {\
 perror (msg);\
 return errno;\
}
#else
#define NET_ERROR(msg,error) {\
 MhwPrint (msg);\
 return error;\
}
#endif

/*
 * Main program
 */
int net_client (struct in_addr server, int port) {
	int                 sock = -1;
	struct sockaddr     name;
	int                 nlen = sizeof (struct sockaddr), len, tx_len = 0, rx_len = 0;
	int                 error, i;
/*  	int cut_buff = CUT_MBUFF; */

	MhwPrint ("\n demarage du Client ...\n");
	sock = socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0)
	  NET_ERROR("error : socket()\n", sock);

	memset (&name, 0, sizeof (struct sockaddr));
	name.sa_family = AF_INET;
	((struct sockaddr_in*)&name)->sin_port = htons(port);
	((struct sockaddr_in*)&name)->sin_addr = server;

	error = connect (sock, &name, nlen);
	if (error < 0) {
	  close (sock);
	  NET_ERROR("error : connect()\n",error);
	}
	MhwPrint ("\n");
	for (i=0; tx_len < 630000000; i++) { /* ~ 600 Mo*/
	  do {
		len = random () % RX_SESSION_BUFFER;
	  } while (len == 0);

	  len = send (sock, buffer, len, 0);
	  if (len < 0) {
		close (sock);
		NET_ERROR("error : send()\n", len);
	  }
	  tx_len  += len;

	  len = recv (sock, buffer, RX_SESSION_BUFFER, 0);
	  if (len < 0) {
		close (sock);
		NET_ERROR("error : recv()\n", len);
	  }
	  rx_len += len;
	  if ((i%10) == 0) MhwPrint ("%9d\r", rx_len);
	}
	close (sock);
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
