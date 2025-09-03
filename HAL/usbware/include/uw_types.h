/* Modifications by Jungo Ltd. Copyright (c) 2011 Jungo Ltd. All Rights reserved */
/*
 * Copyright (c) 2004 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Lennart Augustsson (lennart@augustsson.net) and by Charles M. Hannum.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *        This product includes software developed by the NetBSD
 *        Foundation, Inc. and its contributors.
 * 4. Neither the name of The NetBSD Foundation nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _TYPES_H_
#define _TYPES_H_

#include <include/uw_errno.h>

#ifndef CONFIG_T_TYPE_SUPPORT
typedef unsigned long           uint32_t;
typedef signed long             int32_t;
typedef unsigned short          uint16_t;
typedef signed short            int16_t;
typedef unsigned char           uint8_t;
typedef signed char             int8_t;
#endif

#ifndef CONFIG_UINT_T_TYPE_SUPPORT
typedef unsigned int            uint_t;
#endif
typedef signed int              int_t;
typedef int                     bool_t;

typedef uint32_t                phys_addr;

#define UW_MAX_UINT16           (0xffff)

/* Unaligned types */
typedef uint8_t uw_u8_t;
typedef uint8_t uw_u16_t[2];
typedef uint8_t uw_u32_t[4];
typedef uint8_t uw_u64_t[8];
typedef uint8_t uw_u128_t[16];

typedef uint32_t j_size_t;

/* Transfer block descriptor */
typedef struct mem_desc_s {
    void        *vaddr;
    phys_addr   paddr;
    phys_addr   *sg_list;
} mem_desc_t;
typedef mem_desc_t *mem_desc_h;

#define MEM_DESC_SET(desc_h, _vaddr, _paddr, _sg_list) \
    do { \
        (desc_h)->vaddr = (_vaddr); \
        (desc_h)->paddr = (_paddr); \
        (desc_h)->sg_list = (_sg_list); \
    } while (0)

#define MEM_DESC_CLEAR(desc_h) \
    MEM_DESC_SET(desc_h, NULL, 0, NULL)

#define MEM_DESC_COPY(dest_h, src_h) \
    MEM_DESC_SET(dest_h, (src_h)->vaddr, (src_h)->paddr, (src_h)->sg_list)

#ifndef NULL
#define NULL    ((void *) 0)
#endif

#ifndef PAGE_SHIFT
# define PAGE_SHIFT      12              /* LOG2(PAGE_SIZE) */
#endif
#ifndef PAGE_SIZE
# define PAGE_SIZE       (1<<PAGE_SHIFT) /* bytes/page */
#endif

#endif

