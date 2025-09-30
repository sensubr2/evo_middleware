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
**  COMPOSANT    : linux_mem.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: linux_mem.c,v 1.5 2005/03/30 11:26:00 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 28 Fevrier 2005 (10:42) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdarg.h>
#include <port/os_dep.h>
#include <MhwMemory.h>

void *do_malloc (unsigned int size) {
  return  MhwMemAllocStatic (size);
/*    void* mem = malloc (size); */
/*    return mem; */
}

void do_free (void *mem) {
  MhwMemFreeStatic (mem);
/*    free (mem); */
}

void *do_malloc_align (unsigned int size, int align) {
  return MhwMemAllocStaticAlign (size, align);
}

void *do_malloc_debug (unsigned int size, const char* m, const char* f, const int l) {
  return MhwMemAllocStaticDebug (size, m, f, l);
}


