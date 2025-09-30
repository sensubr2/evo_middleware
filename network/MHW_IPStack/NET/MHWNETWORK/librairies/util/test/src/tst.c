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
**  COMPOSANT    : tst.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: tst.c,v 1.2 2004/05/18 13:01:53 lelalem Exp $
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
#include "util.h"
#include <port/os_dep.h>

int main(int argc, char *argv[]) {
  /* crypt */
  const char *p, *key     = "toto";
  const char *setting[] = {"", "a", "ab"};
  /* random */
  long r1;
  unsigned long r2 = (unsigned long)&r1;


  /* crypt */
  p = crypt(key, setting[0]);
  MhwTraces (1, "orig : [%s] \n setting : [%s]\n crypt : [%s]\n", key, setting[0], p);
  
  p = crypt(key, setting[1]);
  MhwTraces (1, "orig : [%s] \n setting : [%s]\n crypt : [%s]\n", key, setting[1], p);
  
  p = crypt(key, setting[2]);
  MhwTraces (1, "orig : [%s] \n setting : [%s]\n crypt : [%s]\n", key, setting[2], p);

  /* random */
  srandom (r2);
  r1 = random();

  /* exit */
  mhw_exit(0);

  return 0;
}
