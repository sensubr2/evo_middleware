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
**  COMPOSANT    : NetMAlloc.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: NetMAlloc.c,v 1.13 2006/10/23 12:17:11 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 20 Octobre 2006 (13:26) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/internal.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/os_dep.h>
#include <port/rt_api.h>
#include <util/util.h>

#ifdef DBG_NET_MEM
static unsigned long allocated_mem = 0;
#endif

#if defined WIN32
unsigned int mem_alloc_lock;
#else
extern unsigned int mem_alloc_lock;
#endif /* WIN32 */

extern unsigned int mem_alloc_lock;

#ifndef NET_MEM_DEBUG
void* NetMalloc (unsigned int size, net_boolean_t how) {
  void* ptr;

#if defined WIN32
  if (mem_alloc_lock == -1) mem_alloc_lock = net_mutex_create_0 (); /* il n'est jamais detruit sur win32 <= pas de shutdown */
#endif /* WIN32 */

  if (mem_alloc_lock == -1) {
	MhwTraces(1, "\nIl Faut initialiser la stack !!\n");
	return 0;
  }
  net_mutex_lock_0 (mem_alloc_lock);
#ifdef MHWMEMORY_CHECK
  if (MhwMemCheckMemory(0) != 0) {
	MhwTraces(1, "\n\n\tNETMALLOC.NetMalloc avant :  corruption !!!!!\n", size);
  }
#endif
  ptr = do_malloc (size);
  if (ptr != NET_NULL) {
	if (how & M_ZERO)
	  net_bzero (ptr, size);
#ifdef DBG_NET_MEM
	MhwTraces(1, "NETMALLOC.NetMalloc  :  [addr : 0x%08x - size : %d - how : %s]\n", ptr, size, how ? "wait" : "no wait");
	allocated_mem += size;
	net_memset (ptr, 0, size);
#endif
  } else
	MhwTraces(1, "\n\n\tNETMALLOC.NetMalloc :  LACK OF MEMORY <requested size = %d>\n", size);
#ifdef MHWMEMORY_CHECK
  if (MhwMemCheckMemory(0) != 0) {
	MhwTraces(1, "\n\n\tNETMALLOC.NetMalloc après :  corruption !!!!!\n", size);
  }
#endif
	net_mutex_unlock_0 (mem_alloc_lock);
  return ptr;
}
#else /* ! NET_MEM_DEBUG */

/*  void* NetRealloc (void* old, unsigned int size) { */
/*    void* ptr = (void*)do_realloc (old, size); */
/*    if (ptr != NET_NULL){ */
/*  #ifdef DBG_NET_MEM */
/*  	MhwTraces(1, "\nNETREALLOC :  [addr : %x - size : %d]\n", ptr, size); */
/*  	allocated_mem += size; */
/*  #endif */
/*    } else */
/*  	MhwTraces(1, "\n\nNETREALLOC :  lack of memory\n\n"); */
/*    return ptr; */
/*  } */

void* NetMallocDebug (unsigned int size, const char* m, const char* f, const int l) {
  char *ptr;
  if (mem_alloc_lock == -1) {
	MhwTraces(1, "\nIl Faut initialiser la stack !!\n");
	return 0;
  }
  net_mutex_lock_0 (mem_alloc_lock);
#ifdef MHWMEMORY_CHECK
  if (MhwMemCheckMemory(0) != 0) {
	MhwTraces(1, "\n\n\tNETMALLOC.NetMallocDebug avant :  corruption !!!!!\n", size);
  }
#endif
  ptr =  do_malloc_debug (size, m, f, l);
  if (ptr != NET_NULL) {
	net_bzero (ptr, size);
#ifdef DBG_NET_MEM
	MhwTraces(1, "NETMALLOC.NetMallocDebug :  [addr : 0x%08x - size : %d - file : %s - ligne : %d]\n", ptr, size, f, l);
#endif
  } else
	MhwTraces(1, "\n\n\tNETMALLOC.NetMallocDebug :  LACK OF MEMORY <requested size = %d>\n", size);
  net_mutex_unlock_0 (mem_alloc_lock);
#ifdef MHWMEMORY_CHECK
  if (MhwMemCheckMemory(0) != 0) {
	MhwTraces(1, "\n\n\tNETMALLOC.NetMallocDebug après :  corruption !!!!!\n", size);
  }
#endif
  return ptr;
}
#endif /* NET_MEM_DEBUG */

void NetFree (void* addr) {
  if (mem_alloc_lock == -1) {
	MhwTraces(1, "\nIl Faut initialiser la stack !!\n");
	return;
  }
  net_mutex_lock_0 (mem_alloc_lock);
  if (addr) {
#ifdef DBG_NET_MEM
	MhwTraces(1, "NETMALLOC.NetFree :  [addr : 0x%08x - ]\n", (int)addr);
#endif
#ifdef MHWMEMORY_CHECK
	if (MhwMemCheckMemory(0) != 0)
	  MhwTraces(1, "\n\n\tNETMALLOC.NetFree avant:  corruption !!!!!\n");
#endif
	do_free (addr);
  } else
	MhwTraces(1, "\nNETMALLOC.NetFree :  NET_NULL ADDR\n");
#ifdef MHWMEMORY_CHECK
	if (MhwMemCheckMemory(0) != 0)
	  MhwTraces(1, "\n\n\tNETMALLOC.NetFree après:  corruption !!!!!\n");
#endif
	net_mutex_unlock_0 (mem_alloc_lock);
}

void* NetMallocAlign (unsigned int size, net_boolean_t how, int align) {
  void* ptr;
  if (mem_alloc_lock == -1) {
	MhwTraces(1, "\nIl Faut initialiser la stack !!\n");
	return 0;
  }
  net_mutex_lock_0 (mem_alloc_lock);
#ifdef MHWMEMORY_CHECK
  if (MhwMemCheckMemory(0) != 0) {
	MhwTraces(1, "\n\n\tNETMALLOC.NetMallocAlign avant:  corruption !!!!!\n", size);
  }
#endif
  ptr = do_malloc_align (size, align);
  if (ptr != NET_NULL) {
	if (how & M_ZERO)
	  net_bzero (ptr, size);
#ifdef DBG_NET_MEM
	MhwTraces(1, "NETMALLOC.NetMallocAlign :  [addr : 0x%08x - size : %d - how : %s]\n", ptr, size, how ? "wait" : "no wait");
	allocated_mem += size;
	net_memset (ptr, 0, size);
#endif
  } else
	MhwTraces(1, "\n\n\tNETMALLOC.NetMallocAlign :  LACK OF MEMORY <requested size = %d>\n", size);
#ifdef MHWMEMORY_CHECK
  if (MhwMemCheckMemory(0) != 0) {
	MhwTraces(1, "\n\n\tNETMALLOC.NetMallocAlign après:  corruption !!!!!\n", size);
  }
#endif
	net_mutex_unlock_0 (mem_alloc_lock);
  return ptr;
}

