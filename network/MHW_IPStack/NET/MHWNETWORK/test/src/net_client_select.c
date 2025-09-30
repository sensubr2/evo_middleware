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
**  COMPOSANT    : net_client_select.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: net_client_select.c,v 1.8 2005/04/26 14:42:23 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 26 Avril 2005 (14:07) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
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
#define CUT_MBUFF 15
#define RX_SESSION_BUFFER 1400
static char buffer [RX_SESSION_BUFFER];
int constructBuffer (char* dest, int size);
int net_client_select (struct in_addr server, unsigned short port);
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
 Mhwtraces msg;\
 return error;\
}
/* 
 * what & returns :
 * 1 : error
 * 2 : rx
 * 4 : txx1
 */
#define ARGS(mask,arg) ((what&mask)?(arg):NULL)
int DO_SELECT(char * msg, int desc, int what, long to);
int DO_SELECT(char * msg, int desc, int what, long to) {
	mhwfd_set rx, tx, er;
	int error, result;
	struct net_timeval tv;
	struct net_timeval *ptv;

	tv.tv_sec = to; tv.tv_usec = 0;
	ptv = (tv.tv_sec == 0) ? NULL : &tv;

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
int net_client_select (struct in_addr server, unsigned short port) {
	int                 sock = -1;
	struct sockaddr     name;
	int                 nlen = sizeof (struct sockaddr), len, tx_len = 0, rx_len = 0;
	int                 error, loop = 0;
	int                 cut_buff = CUT_MBUFF;
	/* pour le select */
	int mode; /* FIONBIO => 0 : mode bloquant - 1 : mode non bloquant */
	int error_loop = 0, i = 0;

	MhwTraces (0, "\n demarage du Client ...\n");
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

	error = mhw_connect (sock, &name, nlen);
	switch(error) {
	case NET_EINPROGRESS :
	  break;
	default:
	  mhw_close (sock);
	  NET_ERROR ((0, "connect : error=%d\n", error), error);
	}

	/* wait for connect completion */
	DO_SELECT ("waiting for connect completion ...\n", sock, 4, 0);
	if ((error = getSoError (sock)) != 0) {
	  MhwTraces (0, "Client : connect refused (%d) \n", error);
	  return error;
	}
	MhwTraces (0, "Client : connect done \n");
	len = constructBuffer (buffer, RX_SESSION_BUFFER);
	for (; /*  (i < 10) */; i++) {
/*  	  len = constructBuffer (buffer, RX_SESSION_BUFFER); */

	  len = NetWrite /* send */ (sock, buffer, len, 0);
	  if (len < 0) {
		mhw_close (sock);
		NET_ERROR((0, "error : send() [%x]\n"), len);
	  }
/*  	  tx_len  += len; */
/*  	  if (cut_buff && cut_buff < len) buffer [cut_buff] = 0; */
/*  	  MhwTraces (0, "Client Tx : [%9d / %9d - %s .....]\n", len, tx_len, buffer); */

	  do {
		int result = DO_SELECT ("waiting data ...\n", sock, 2, 0);
		if ((error = getSoError (sock)) != 0) {
		  MhwTraces (0, "Client :  select error (%d) \n", error);
		  return error;
		}
/*  		MhwTraces (0, "Client M A S K : %x (loop : %d)\n", result, error_loop); */
		if ((result & 2) == 0) {
		  error_loop++;
		  continue;
		}
/*  		buffer [0] = 0; */
		len = NetRead /* recv */ (sock, buffer, RX_SESSION_BUFFER, 0);
		if (len < 0 && len != NET_EWOULDBLOCK) {
		  mhw_close (sock);
		  NET_ERROR((0, "error : recv() [%d]\n"), len);
		}
/*  		MhwTraces (0, "Client NetRead : %d\n", len); */
		break; /* it's ok */
	  } while (1);
/*  	  rx_len += len; */
/*  	  buffer[len] = 0; */
/*  	  if (cut_buff && cut_buff < len) buffer [cut_buff] = 0; */
/*  	  MhwTraces (0, "Client Rx : [%9d / %9d - %s .....]\n[loop : %d]\n", len, rx_len, buffer, ++loop); */
	}
	return 0;
}
