/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: net_client_http_select.c,v 1.2 2006/05/03 13:09:02 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 12 Avril 2006 (11:24) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <util/util.h>
#include <port/netfile.h>
#include <port/MhwMath.h>

#include <mhwsys/filio.h>
#include <mhwsys/select.h>
#include <mhwcore/netinet/in.h>
#include <mhwsys/socket.h>

/**
 * net client
 */
#define RX_SESSION_BUFFER 2048
static char buffer [RX_SESSION_BUFFER];
int constructBuffer (char* dest, int size);
int net_client_http (struct in_addr server, unsigned short port);
int getSoError (int desc);

/*
 * récupère l'erreur sur la socket et fait un clear
 */ 
int getSoError (int sock) {
  int error, result = 0;
  unsigned int len = 4;
  error = mhw_getsockopt (sock, SOL_SOCKET, SO_ERROR, (char *)&result, &len);
  if (error != 0)
	return -1;
  return result;
}

#define NET_ERROR(msg,error) {\
 MhwTraces msg;\
 return error;\
}
/* 
 * what & returns :
 * 1 : error
 * 2 : rx
 * 4 : txx1
 */
#define ARGS(mask,arg) ((what&mask)?(arg):NET_NULL)
int DO_SELECT(char * msg, int desc, int what, long to);
int DO_SELECT(char * msg, int desc, int what, long to) {
	mhwfd_set rx, tx, er;
	int error, result;
	struct net_timeval tv;
	struct net_timeval *ptv;

	tv.tv_sec = to; tv.tv_usec = 0;
	ptv = (tv.tv_sec == 0) ? NET_NULL : &tv;

	MhwTraces (0, msg);
	MHWFD_ZERO(&tx);        MHWFD_ZERO(&rx);      MHWFD_ZERO(&er);
	MHWFD_SET(desc, &rx); MHWFD_SET(desc, &tx); MHWFD_SET(desc, &er);
	if ((error = mhw_select(1+desc, ARGS(2,&rx), ARGS(4,&tx), ARGS(1,&er), ptv)) < 0) {
	  NET_ERROR ((0, "SELECT Failed : (%d)\n", error), error);
	  return error;
	}
	result = 0;
	if ((ARGS(1,&er)) && MHWFD_ISSET(desc, &er)) result |= 1;
	if ((ARGS(2,&rx)) && MHWFD_ISSET(desc, &rx)) result |= 2;
	if ((ARGS(4,&tx)) && MHWFD_ISSET(desc, &tx)) result |= 4;
	return result;
}

/*
 * Main program
 */
int net_client_http (struct in_addr server, unsigned short port) {
	int                 sock = -1;
	struct sockaddr     name;
	int                 nlen = sizeof (struct sockaddr), len;
	int                 error, loop = 0;
	/* pour le select */
	int mode; /* FIONBIO => 0 : mode bloquant - 1 : mode non bloquant */
	int write_loop = 0, exception_loop = 0, i = 0;
	char c = 21;

	MhwTraces (0, "\n demarage du Client : <server : %s / port : %d>\n", inet_ntoa(server), port);
	sock = mhw_socket (AF_INET, SOCK_STREAM, 0);
	if (sock < 0)
	  NET_ERROR((0, "error : socket()\n"), sock);

	/* programmation de la socket en mode non bloquant*/
	mode = 1;
	error = mhw_ioctl (sock, MHW_FIONBIO, (char *)&mode);
	if (error != 0) {
	  mhw_close (sock);
	  NET_ERROR((0, "error : select()\n"),error);
	}

	net_memset (&name, 0, sizeof (struct sockaddr));
	name.sa_family = AF_INET;
	((struct sockaddr_in*)&name)->sin_port = port;
	((struct sockaddr_in*)&name)->sin_addr = server;
	nlen = sizeof (struct sockaddr);

	MhwTraces (0, "Client : connection attempt N° %d \n", i);
	error = mhw_connect (sock, &name, nlen);
	switch(error) {
	case NET_EINPROGRESS :
	  break;
	default:
	  mhw_close (sock);
	  NET_ERROR ((0, "connect : error=%d\n", error), error);
	}
	MhwNetSleep (2);
	/* wait for connect completion */
	DO_SELECT ("waiting for connect completion ...\n", sock, 4, 0);
	if ((error = getSoError (sock)) < 0) {
	  if (error == NET_ETIMEDOUT)
		MhwTraces (0, "Client :  select error => timedout (%d) \n", error);
	  else 
		if (error == NET_ECONNREFUSED) 
		  MhwTraces (0, "Client :  select error => Connection refused (%d) \n", error);
		else
		  MhwTraces (0, "Client :  select error => XXX error (%d) \n", error);
	  
	  MhwTraces (0, "Client Not Connected\n");
	  return error;
	}

	MhwTraces (0, "The client is connected \n");
	for (; (i < 10); i++) {
/*  	  char *req = "GET /index.html HTTP/1.0\n\r\n"; */
/*  	  char *req = "GET /provisionSTB/testRC HTTP/1.0\n\r\n"; */
	  char *req = "GET /regadm/raisondaggio/sondaggio_rcconn.jsp?idr=1&type=rai-digitale HTTP/1.0\n\r\n";
/*   	  char *req = "GET /votemeter/test.jsp HTTP/1.0\n\r\n"; */
/*  	  char *req = "GET /votemeter/command.jsp?action=Vote&ProgrammeId=4&VoteNb=1 HTTP/1.0\n\r\n"; */
	  /*  char *req = "GET /examples/jsp/num2/numguess5.jsp?type=3 HTTP/1.0\n\r\n"; */ /* hugo*/
/*  	  char *req = "GET /http___81_74_239_61__8081__provision_STB_testRC.html HTTP/1.0\n\r\n"; */
	  net_memcpy (buffer, req, len = net_strlen (req));

	  len = NetWrite /* send */ (sock, buffer, len, 0);
	  if (len < 0) {
		mhw_close (sock);
		NET_ERROR((0, "error : send() [%x]\n"), len);
	  }
	  MhwTraces (0, "Client Tx : [%s]\n", buffer);

	  do {
		int result;
		MhwTraces (0, "Client => doing  select for read (%d) (for write : %d / for exception %d)\n", loop++, write_loop, exception_loop);
		result = DO_SELECT ("waiting data ...\n", sock, 2, 0);
		if ((error = getSoError (sock)) != 0) {
		  if (error == NET_ETIMEDOUT)
			MhwTraces (0, "Client :  select error => timedout (%d) \n", error);
		  else 
			if (error == NET_ECONNREFUSED) 
			  MhwTraces (0, "Client :  select error => Connection refused (%d) \n", error);
			else
			  MhwTraces (0, "Client :  select error => XXX error (%d) \n", error);
		  return error;
		}
		if (result & 1) {
		  MhwTraces (0, "Client :  select error\n");
		  exception_loop++;
		  break;
		}
		if (result & 4) {
		  MhwTraces (0, "Client :  select for write\n");
		  write_loop++;
		  continue;
		}
		do {
		  result = 0;
		  buffer [0] = 0;
		  len = 0;
		  if (c > 126) c = 21;
		  net_memset (buffer, 0, RX_SESSION_BUFFER);
		  len = NetRead /* recv */ (sock, buffer, RX_SESSION_BUFFER, 0);
		  if (len < 0 && len != NET_EWOULDBLOCK) {
			mhw_close (sock);
			NET_ERROR((0, "error : recv() [%d]\n"), len);
		  } else {
			if (len == NET_EWOULDBLOCK)
			  MhwTraces (0, "%c\r", c++);
			else if (len == 0) {
			  MhwTraces (0, "\n\t >>> la socket est vide <<<\n");
			  break;
			} else {
			  buffer[len] = 0;
			  MhwTraces (0, "Client Rx : [%9d / - %s .....]\n[loop : %d]\n", len, buffer, loop);
			}
		  }
		} while (1);
	  } while (1);
	  buffer[len] = 0;
	  MhwTraces (0, "Client Rx : [%9d / - %s .....]\n[loop : %d]\n", len, buffer, loop);
	  for (;;);
	}
	mhw_close (sock);
	MhwTraces (0, "Client : E N D\n");
	return 0;
}
