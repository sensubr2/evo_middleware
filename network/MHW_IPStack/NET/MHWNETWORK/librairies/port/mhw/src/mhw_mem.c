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
**  COMPOSANT    : mhw_mem.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_mem.c,v 1.6 2005/04/29 14:26:28 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 29 Avril 2005 (10:35) 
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
  return malloc(size);
  //return  MhwMemAllocStatic (size);
}

/* fonction d'allocation de memoire aligné */
void *do_malloc_align (unsigned int size, int align) {
//for(;;);
return malloc(size);
  //return MhwMemAllocStaticAlign (size, align);
}

void do_free (void *mem) {
	return free(mem);
  //MhwMemFreeStatic (mem);
}

#ifdef NET_MEM_DEBUG
void *do_malloc_debug (unsigned int size, const char* m, const char* f, const int l) {
  return MhwMemAllocStaticDebug (size, m, f, l);
}
#endif
