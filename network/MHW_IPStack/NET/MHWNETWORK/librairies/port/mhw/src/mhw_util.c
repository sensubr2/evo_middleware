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
**  COMPOSANT    : mhw_util.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_util.c,v 1.8 2006/12/15 08:46:19 lelalem Exp $
**
**  CREATION     : 10 Mars 2004 (17:47) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 10 Novembre 2006 (16:54) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdarg.h>
/*  #include <time.h> */
/*  #include <sys/time.h> */
#include <stdio.h>

#include <port/os_dep.h>

#ifndef TRACES_TO_DBG_CONSOLE
extern int proc ( char *String );
#define IO_BUFFER_LENGTH 4096
static char io_buffer [IO_BUFFER_LENGTH]; /* c'est protege par la couche au-dessus.*/
#endif

#ifdef MANUFACTURER_PRINT_METHOD
extern int manufacturer_print_method (char* message);
#endif /* MANUFACTURER_PRINT_METHOD */

int do_vprintf (const char *format, va_list ap) {
  int error = 0;
vsprintf (io_buffer, format, ap);
o_printf(io_buffer);
printf(io_buffer);
 return error;
}
