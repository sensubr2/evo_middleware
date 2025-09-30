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
**  COMPOSANT    : net_client_tcp.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_client_http.c,v 1.1 2005/04/26 14:42:19 lelalem Exp $
**
**  CREATION     : 19 Juillet 2000 (18:16) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 30 Mars 2005 (18:51) 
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

int net_client (struct in_addr server, int port, int url_type);

int main (int argc,char *argv[]) {
  struct in_addr server;
  int port, ok, url_type;

  if (argc < 4) {
	printf ("\n\t usage :\t %s <serveur name> <port> <url type>\n", argv[0]);
	return -1;
  }
  ok = inet_aton (argv[1], &server);
  if (ok) {
	port = atoi (argv[2]);
	url_type = atoi (argv[3]);
	ok = net_client (server, port, url_type);
  } else
	printf ("\nadresse not valid : %s / error %d\n", argv[1], ok);
  printf ("\n\n\n\n\n\n");
}

#define XXX_SUN
#define MhwPrint printf
/**
 * net client
 */
#define RX_SESSION_BUFFER 2048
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
int net_client (struct in_addr server, int port, int url_type) {
  int                 sock = -1;
  struct sockaddr     name;
  int                 nlen = sizeof (struct sockaddr), len;
  int                 error, i = 0, flgs;
  struct timeval timeout  = {60, 0};
  char *req;

  if (url_type == 0)
	req = "GET /votemeter/test.jsp HTTP/1.0\n\r\n";
  else if (url_type == 1)
	req = "GET /votemeter/command.jsp?action=Vote&ProgrammeId=4&VoteNb=1 HTTP/1.0\n\r\n";
  else if (url_type == 3)
	req = "GET /examples/jsp/num2/numguess5.jsp?type=3 HTTP/1.0\n\r\n";
  else {
	MhwPrint ("\nle type de l'URL est inconnu \n");
	return -1;
  }
  MhwPrint ("\n demarage du Client ...\n");
  sock = socket (AF_INET, SOCK_STREAM, 0);
  if (sock < 0)
	NET_ERROR("error : socket()\n", sock);

  memset (&name, 0, sizeof (struct sockaddr));
  name.sa_family = AF_INET;
  ((struct sockaddr_in*)&name)->sin_port = htons(port);
  ((struct sockaddr_in*)&name)->sin_addr = server;

  error = setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (caddr_t)&timeout, sizeof (struct timeval));
  if (error < 0) {
	perror ("setsockopt(SO_RCVTIMEO)");
	close (sock);
	return error;
  }

  /* recuperer le flag courant de la socket */
  flgs = fcntl (sock, F_GETFL, 0);
  /* set blocking mode */
  error = fcntl (sock,F_SETFL,flgs & ~O_NDELAY);

  MhwPrint ("Client : essai connection\n");
  error = connect (sock, &name, nlen);
  if (error < 0) {
	close (sock);
	NET_ERROR("error : connect()\n\r",error);
  }
  /*   	  char *req = "GET /votemeter/test.jsp HTTP/1.0\r\n"; */
  /*  	  char *req = "GET /votemeter/command.jsp?action=Vote&ProgrammeId=4&VoteNb=1 HTTP/1.0\n\r\n"; */
  /*  	  char *req = "GET  http://216.239.59.104:80/index.html HTTP/1.1\n\r\n"; */
  for (;;) {
	memcpy (buffer, req, len = strlen (req));
	len = send (sock, buffer, len, 0);
	if (len < 0) {
	  close (sock);
	  NET_ERROR("error : send()\n", len);
	}
	MhwPrint ("\n\n\n\n=======================================================================================\n");
	buffer [len] = 0;
	MhwPrint ("Client Tx : %s] (len=%d)\n", buffer, len);
	buffer [0] = 0;
	do {
	  len = recv (sock, buffer, RX_SESSION_BUFFER, 0);
	  if (len < 0) {
		close (sock);
		NET_ERROR("error : recv()\n", len);
	  }
	  MhwPrint ("\n\t\t*** E M P T Y  S O C K E T ***\n");
	} while (len == 0);
	buffer[len] = 0;
	MhwPrint ("\nClient Rx : \n[%9d - %s]\n", len, buffer);
	MhwPrint ("\n\n=======================================================================================\n");
	break;
  }
  MhwPrint ("Client test : E N D.\n");
  return len;
}
