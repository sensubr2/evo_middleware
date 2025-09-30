/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : mhw
**
**  COMPOSANT    : common.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: common.c,v 1.3 2004/09/01 14:46:57 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 20 Juillet 2004 (19:37) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <stdarg.h> /* fichier extern */
#include "common.h"

#ifdef DEVICE_BUFFER_DEBUG

int buffer_pool_info (int b) {
  long error_code = 0, nb_buffer = 0, nb_max_buffer = 0;

	MhwEdliPool_Info (2048, &nb_buffer, &nb_max_buffer, &error_code);
	if (error_code == 0) {
	  if (b != 0) PMESSAGE(0, "pool de <1024 octets> : %d used (max:%d)\n", nb_buffer, nb_max_buffer);
	  return nb_buffer;
	} else
	  PMESSAGE(0, "\nerror code : 0x%08x\n", error_code);
	return nb_buffer;
}

/*  void buffer_pool_info () { */
/*    int i = 0, ret; */
/*    long buffer_size [2] = {128, 2048}; */
/*    long error_code = 0, nb_buffer = 0, nb_max_buffer = 0; */

/*    PMESSAGE(0, "\nBUFFER POOL INFO :"); */
/*    PMESSAGE(0, "\n==================\n"); */
/*    for (i = 0; i < 2; i++) { */
/*  	ret = MhwEdliPool_Info (buffer_size [i], &nb_buffer, &nb_max_buffer, &error_code); */
/*  	if (error_code == 0) */
/*  	  PMESSAGE(0, "pool de <%d octets> : %d used (max:%d)\n", buffer_size [i], nb_buffer, nb_max_buffer); */
/*  	else */
/*  	  PMESSAGE(0, "\nerror code : 0x%08x\n", error_code); */
/*    } */
/*  } */
#endif /* DEVICE_BUFFER_DEBUG */

/* temporaire */
static int byte_order = 0x1;
/*
 * si BORDER == 0 => MSB first
 * si BORDER == 1 => LSB first
 */
#define B_ORDER ((*((char*)&byte_order)) == 0)

unsigned long	dev_htonl (unsigned long l) {
  if (B_ORDER)
	return l;
  else {
	char tab [4];
	tab [0] = ((char*)&l)[3];
	tab [1] = ((char*)&l)[2];
	tab [2] = ((char*)&l)[1];
	tab [3] = ((char*)&l)[0];
	l = *(int*)tab;
	return l;
  }
}

unsigned short	dev_htons (unsigned short s) {
  if (B_ORDER)
	return s;
  else {
	char tab [2];
	tab [0] = ((char*)&s)[1];
	tab [1] = ((char*)&s)[0];
	s = *(unsigned short*)tab;
	return s;
  }
}

unsigned long	dev_ntohl (unsigned long l) {
  if (B_ORDER)
	return l;
  else {
	char tab [4];
	tab [0] = ((char*)&l)[3];
	tab [1] = ((char*)&l)[2];
	tab [2] = ((char*)&l)[1];
	tab [3] = ((char*)&l)[0];
	l = *(int*)tab;
	return l;
  }
}

unsigned short	dev_ntohs (unsigned short s) {
  if (B_ORDER)
	return s;
  else {
	char tab [2];
	tab [0] = ((char*)&s)[1];
	tab [1] = ((char*)&s)[0];
	s = *(unsigned short*)tab;
	return s;
  }
}
