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
**  IDENTIFIER	 : $Id: net_client_http.c,v 1.4 2006/05/03 13:09:02 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 12 Avril 2006 (17:27) 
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
  int mode, debug_on = 1; /* FIONBIO => 0 : mode bloquant - 1 : mode non bloquant */
  int write_loop = 0, exception_loop = 0, i = 0;
  char c = 21;

  int result;
  char *req, *req2;
/*   char *jsp_param = "idr=1&type=rai-digitale"; */
  char *jsp_param = "type=rai-digitale&idr=1\r\n";

  int clen = net_strlen (jsp_param);

  MhwTraces (0, "\n demarage du Client : <server : %s / port : %d>\n", inet_ntoa(server), port);
  sock = mhw_socket (AF_INET, SOCK_STREAM, 0);
  if (sock < 0)
	NET_ERROR((0, "error : socket()\n"), sock);
  error = mhw_setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (char*)&debug_on, sizeof (debug_on));
  if (error < 0)
	NET_ERROR((0, "error : mhw_setsockopt ()\n"), error);
  /* programmation de la socket en mode non bloquant*/
  /*  	mode = 1; */
  /*  	error = mhw_ioctl (sock, MHW_FIONBIO, (char *)&mode); */
  /*  	if (error != 0) { */
  /*  	  mhw_close (sock); */
  /*  	  NET_ERROR((0, "error : select()\n"),error); */
  /*  	} */

  net_memset (&name, 0, sizeof (struct sockaddr));
  name.sa_family = AF_INET;
  ((struct sockaddr_in*)&name)->sin_port = port;
  ((struct sockaddr_in*)&name)->sin_addr = server;
  nlen = sizeof (struct sockaddr);

  MhwTraces (0, "Client : connection attempt N° %d \n", i);
  error = mhw_connect (sock, &name, nlen);
  if (error < 0) {
	mhw_close (sock);
	NET_ERROR ((0, "connect : error=%d\n", error), error);
  }
  /*  	MhwNetSleep (2); */
  /* wait for connect completion */
  /*  	DO_SELECT ("waiting for connect completion ...\n", sock, 4, 0); */
  /*  	if ((error = getSoError (sock)) < 0) { */
  /*  	  if (error == NET_ETIMEDOUT) */
  /*  		MhwTraces (0, "Client :  select error => timedout (%d) \n", error); */
  /*  	  else  */
  /*  		if (error == NET_ECONNREFUSED)  */
  /*  		  MhwTraces (0, "Client :  select error => Connection refused (%d) \n", error); */
  /*  		else */
  /*  		  MhwTraces (0, "Client :  select error => XXX error (%d) \n", error); */
	  
  /*  	  MhwTraces (0, "Client Not Connected\n"); */
  /*  	  return error; */
  /*  	} */

  /*  	  char *req = "GET /index.html HTTP/1.0\n\r\n"; */
  /*  	  char *req = "GET /provisionSTB/testRC HTTP/1.0\n\r\n"; */
  /*   	  char *req = "GET /votemeter/test.jsp HTTP/1.0\n\r\n"; */
  /*  	  char *req = "GET /votemeter/command.jsp?action=Vote&ProgrammeId=4&VoteNb=1 HTTP/1.0\n\r\n"; */
  /*  char *req = "GET /examples/jsp/num2/numguess5.jsp?type=3 HTTP/1.0\n\r\n"; */ /* hugo*/
  /*  	  char *req = "GET /http___81_74_239_61__8081__provision_STB_testRC.html HTTP/1.0\n\r\n"; */

  MhwTraces (0, "The client is connected \n");
  /* req = "POST /regadm/raisondaggio/sondaggio_rcconn.jsp HTTP/1.0\r\nContent-Length: 23\r\nUser-Agent: Java1.1.8\r\nHost: 195.110.125.100\r\nAccept: text/html, image/gif, image/jpeg, *; q=.2, *\/\*; q=.2\r\nConnection: keep-alive\r\nContent-type: application/x-www-form-urlencoded\r\n\r\n"; */

  /* url=http://213.92.0.51/regadm/raisondaggio/sondaggio_rcconn.jsp?type=rai-digitale&idr=1 */
  req = "POST /regadm/raisondaggio/sondaggio_rcconn.jsp HTTP/1.0\r\n";

  req2 = jsp_param;
  /*  	  char *req = "GET /regadm/raisondaggio/sondaggio_rcconn.jsp?idr=1&type=rai-digitale HTTP/1.0\n\r\n"; */
  /*    char *req = "GET /TrProc/main?APP=20031001&NODE=1&TRANS_BODY=codsondaggio%3DVideoRequest%3Brisposta%3DCC32171%3Bd HTTP/1.0\n\r\n"; */
  /*  	  char *req = "GET /provisionSTB/testRC HTTP/1.0\n\r\n"; */
  MhwTraces (0, "Client : avant le write (jsp param %d)\n", clen);
  net_memcpy (buffer, req, len = net_strlen (req));
  buffer [len] = 0;
  len = NetWrite /* send */ (sock, buffer, len, 0);
  if (len < 0) {
	MhwTraces (0, "error : send() [%x]\n", len);
	goto end;
  }
  buffer [len] = 0;
  MhwTraces (0, "Client Tx : (%d bytes)[%s]\n", len, buffer);






  net_memcpy (buffer, req2, len = net_strlen (req2));
  buffer [len] = 0;
  len = NetWrite /* send */ (sock, buffer, len, 0);
  if (len < 0) {
	MhwTraces (0, "error : send() [%x]\n", len);
	goto end;
  }
  buffer [len] = 0;
  MhwTraces (0, "Client Tx : (%d bytes)[%s]\n", len, buffer);








  do {
	MhwTraces (0, "Client =>  read (loop : %d)\n", loop++);
	len = result = 0;
	net_memset (buffer, 0, RX_SESSION_BUFFER);
	net_memset (buffer, 0, RX_SESSION_BUFFER);
	len = NetRead /* recv */ (sock, buffer, RX_SESSION_BUFFER, 0);
	if (len < 0) {
	  MhwTraces (0, "error : recv() error [%d]\n", len);
	  break;
	} else {
	  if (len == 0) {
		MhwTraces (0, "\n\t >>> la socket est vide <<<\n");
		break;
	  } else {
		buffer[len] = 0;
		MhwTraces (0, "Client Rx : [%9d / - %s .....]\n[loop : %d]\n", len, buffer, loop);
		break;
	  }
	}
  } while (1);
 end:
  mhw_close (sock);
  MhwTraces (0, "Client : E N D\n");
/*    for (;;) */
/*  	MhwNetSleep (5); */
  return 0;
}
