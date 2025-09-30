/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : util
**
**  COMPOSANT    : stubs.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: stubs.c,v 1.3 2004/04/13 17:17:27 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 10 Mars 2004 (20:21) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/stdarg.h>
#include <util/util.h>
#ifdef NO_EXTERNAL_LIBS
int printf (const char* format, ...) {
  return 0;
}

int sprintf(char *str, char const *fmt, ...) {
  return 0;
}

int vprintf (const char* format, va_list ap) {
  return 0;
}

int gettimeofday(struct net_timeval *tv, struct timezone *tz) {
  return 0;
}

int snprintf (char *str, net_size_t size, const char* format, ...) {
  return 0;
}

void *malloc(net_size_t size) {
  return 0;
}

void free (void *ptr) {
}

void *realloc(void* old, net_size_t size) {
  return 0;
}

#endif /* NO_EXTERNAL_LIBS */
