/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : ByteOrder.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: ByteOrder.c,v 1.5 2006/10/19 12:49:14 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 19 Octobre 2006 (12:32) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#if !defined (WIN32)
#include <port/MhwEndian.h>

unsigned long	htonl (unsigned long l) {
#if NET_BYTE_ORDER == NET_BIG_ENDIAN
  return l;
#elif NET_BYTE_ORDER == NET_LITTLE_ENDIAN
  char tab [4];
  tab [0] = ((char*)&l)[3];
  tab [1] = ((char*)&l)[2];
  tab [2] = ((char*)&l)[1];
  tab [3] = ((char*)&l)[0];
  l = *(int*)tab;
  return l;
#endif
}

unsigned short	htons (unsigned short s) {
#if NET_BYTE_ORDER == NET_BIG_ENDIAN
  return s;
#elif NET_BYTE_ORDER == NET_LITTLE_ENDIAN
  char tab [2];
  tab [0] = ((char*)&s)[1];
  tab [1] = ((char*)&s)[0];
  s = *(unsigned short*)tab;
  return s;
#endif
}

unsigned long	ntohl (unsigned long l) {
#if NET_BYTE_ORDER == NET_BIG_ENDIAN
  return l;
#elif NET_BYTE_ORDER == NET_LITTLE_ENDIAN
  char tab [4];
  tab [0] = ((char*)&l)[3];
  tab [1] = ((char*)&l)[2];
  tab [2] = ((char*)&l)[1];
  tab [3] = ((char*)&l)[0];
  l = *(int*)tab;
  return l;
#endif
}

unsigned short	ntohs (unsigned short s) {
#if NET_BYTE_ORDER == NET_BIG_ENDIAN
  return s;
#elif NET_BYTE_ORDER == NET_LITTLE_ENDIAN
  char tab [2];
  tab [0] = ((char*)&s)[1];
  tab [1] = ((char*)&s)[0];
  s = *(unsigned short*)tab;
  return s;
#endif
}

#endif /* (WIN32) */
