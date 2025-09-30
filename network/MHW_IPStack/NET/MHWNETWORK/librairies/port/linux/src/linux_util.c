/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : linux
**
**  COMPOSANT    : linux_util.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: linux_util.c,v 1.3 2004/05/18 12:09:30 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 16 Avril 2004 (16:41) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <stdio.h>

#include <port/os_dep.h>

int do_vprintf (const char *format, va_list ap) {
  vprintf (format, ap);
  return fflush(stdout);
}
