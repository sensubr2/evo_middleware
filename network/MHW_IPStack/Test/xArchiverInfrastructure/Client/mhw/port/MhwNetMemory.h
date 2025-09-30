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
**  COMPOSANT    : MhwNetMemory.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwNetMemory.h,v 1.6 2005/05/03 15:45:16 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 29 Avril 2005 (18:17) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _MEMORY_CONST_H_
#define _MEMORY_CONST_H_
/* Memory dependency */
/* ================== */
/*
 * Round p (pointer or byte index) up to a correctly-aligned value
 * for all data types (int, long, ...).   The result is unsigned int
 * and must be cast to any desired pointer type.
 */
#define _ALIGNBYTES   (sizeof(int) - 1)
#define _ALIGN(p)     (((unsigned)(p) + _ALIGNBYTES) & ~_ALIGNBYTES)
#define ALIGN(p)      _ALIGN(p)

/*
 * Constants related to network buffer management.
 * MCLBYTES must be no larger than CLBYTES (the software page size), and,
 * on machines that exchange pages of input or output buffers with mbuf
 * clusters (MAPPED_MBUFS), MCLBYTES must also be an integral multiple
 * of the hardware page size.
 */
#ifndef	MSIZE
#define MSIZE		256		/* size of an mbuf */
#endif	/* MSIZE */
#define PAGE_SHIFT    12
#ifndef	MCLSHIFT
#define MCLSHIFT	11		/* convert bytes to m_buf clusters */
#endif	/* MCLSHIFT */
#define MCLBYTES	(1 << MCLSHIFT)	/* size of an m_buf cluster */
#define MCLOFSET	(MCLBYTES - 1)	/* offset within an m_buf cluster */
#define PAGE_MASK   (PAGE_SIZE-1)
#define PAGE_SIZE   (1 << PAGE_SHIFT) /* 4096 octets */

#define      M_WAITOK        0x0000
#define      M_NOWAIT        0x0001          /* do not block */
#define      M_ZERO          0x0008          /* net_bzero the allocation */

/**
 * memory allocator API.
 */
#ifndef NET_MEM_DEBUG
void* NetMalloc (net_size_t size, net_boolean_t how);
#else
void* NetMallocDebug(unsigned int size, const char* m, const char* f, const int l);
#endif
void* NetMallocAlign (net_size_t size, net_boolean_t how, int align);
void  NetFree (void* addr);

#define	MALLOC(space, cast, size/*  , type*/, flags) \
	(space) = (cast)NetMalloc((unsigned int)(size)/*  , (type)*/, (unsigned int)(flags))
#define	FREE(addr/*  , type */) NetFree((addr)/*  , (type) */)


#endif /*_MEMORY_CONST_H_*/
