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
**  COMPOSANT    : mhw_exit.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_exit.c,v 1.2 2004/05/18 13:01:51 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 18 Mai 2004 (14:49) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <port/types.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/os_dep.h>
#include <util/util.h>

int mhw_exit(int status) {
  MhwTraces (1, "\n > > > E X I T (%d) < < <\n", status);
  do_exit (status);
  return 0;
}
