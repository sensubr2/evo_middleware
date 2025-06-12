/*
 * copyright (c) 2006 Michael Niedermayer <michaelni@gmx.at>
 *
 * This file is part of FFmpeg.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

/**
 * @file
 * memory handling functions
 */

#ifndef AVUTIL_MEM_H
#define AVUTIL_MEM_H

#include "attributes.h"
#include "avutil.h"

#if defined(__ICC) && _ICC < 1200 || defined(__SUNPRO_C)
    #define DECLARE_ALIGNED(n,t,v)      t __attribute__ ((aligned (n))) v
    #define DECLARE_ASM_CONST(n,t,v)    const t __attribute__ ((aligned (n))) v
#elif defined(__TI_COMPILER_VERSION__)
    #define DECLARE_ALIGNED(n,t,v)                      \
        AV_PRAGMA(DATA_ALIGN(v,n))                      \
        t __attribute__((aligned(n))) v
    #define DECLARE_ASM_CONST(n,t,v)                    \
        AV_PRAGMA(DATA_ALIGN(v,n))                      \
        static const t __attribute__((aligned(n))) v
#elif defined(__GNUC__)
    #define DECLARE_ALIGNED(n,t,v)      t __attribute__ ((aligned (n))) v
    #define DECLARE_ASM_CONST(n,t,v)    static const t attribute_used __attribute__ ((aligned (n))) v
#elif defined(_MSC_VER)
    #define DECLARE_ALIGNED(n,t,v)      __declspec(align(n)) t v
    #define DECLARE_ASM_CONST(n,t,v)    __declspec(align(n)) static const t v
#else
    #define DECLARE_ALIGNED(n,t,v)      t v
    #define DECLARE_ASM_CONST(n,t,v)    static const t v
#endif

#if AV_GCC_VERSION_AT_LEAST(3,1)
    #define av_malloc_attrib __attribute__((__malloc__))
#else
    #define av_malloc_attrib
#endif

#if (!defined(__ICC) || __ICC > 1110) && AV_GCC_VERSION_AT_LEAST(4,3)
    #define av_alloc_size(n) __attribute__((alloc_size(n)))
#else
    #define av_alloc_size(n)
#endif

/**
 * Allocate a block of size bytes with alignment suitable for all
 * memory accesses (including vectors if available on the CPU).
 * @param size Size in bytes for the memory block to be allocated.
 * @return Pointer to the allocated block, NULL if the block cannot
 * be allocated.
 * @see av_mallocz()
 */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_malloc_t(unsigned int size, char *file, int line) av_malloc_attrib av_alloc_size(1);
#define av_malloc(size) av_malloc_t(size, __FILE__,__LINE__)
#else
void *av_malloc(unsigned int size)	av_malloc_attrib av_alloc_size(1);
#endif

/**
 * Allocate or reallocate a block of memory.
 * If ptr is NULL and size > 0, allocate a new block. If
 * size is zero, free the memory block pointed to by ptr.
 * @param size Size in bytes for the memory block to be allocated or
 * reallocated.
 * @param ptr Pointer to a memory block already allocated with
 * av_malloc(z)() or av_realloc() or NULL.
 * @return Pointer to a newly reallocated block or NULL if the block
 * cannot be reallocated or the function is used to free the memory block.
 * @see av_fast_realloc()
 */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_realloc_t(void *ptr, unsigned int size, char *file, int line) av_alloc_size(2);
#define av_realloc(ptr, size)	av_realloc_t(ptr, size, __FILE__,__LINE__)
#else
void *av_realloc(void *ptr, unsigned int size) av_alloc_size(2);
#endif

/**
 * Free a memory block which has been allocated with av_malloc(z)() or
 * av_realloc().
 * @param ptr Pointer to the memory block which should be freed.
 * @note ptr = NULL is explicitly allowed.
 * @note It is recommended that you use av_freep() instead.
 * @see av_freep()
 */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void av_free_t(void *ptr, char *file, int line);
#define av_free(ptr)	av_free_t(ptr, __FILE__,__LINE__)
#else
void av_free(void *ptr);
#endif

/**
 * Allocate a block of size bytes with alignment suitable for all
 * memory accesses (including vectors if available on the CPU) and
 * zero all the bytes of the block.
 * @param size Size in bytes for the memory block to be allocated.
 * @return Pointer to the allocated block, NULL if it cannot be allocated.
 * @see av_malloc()
 */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_mallocz_t(unsigned int size, char *file, int line) av_malloc_attrib av_alloc_size(1);
#define av_mallocz(size)	av_mallocz_t(size, __FILE__,__LINE__)
#else
void *av_mallocz(unsigned int size) av_malloc_attrib av_alloc_size(1);
#endif

/**
 * Duplicate the string s.
 * @param s string to be duplicated
 * @return Pointer to a newly allocated string containing a
 * copy of s or NULL if the string cannot be allocated.
 */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void *av_strdup_t(const char *s, char *file, int line) av_malloc_attrib;
#define av_strdup(s) av_strdup_t(s, __FILE__,__LINE__)
#else
char *av_strdup(const char *s) av_malloc_attrib;
#endif

/**
 * Free a memory block which has been allocated with av_malloc(z)() or
 * av_realloc() and set the pointer pointing to it to NULL.
 * @param ptr Pointer to the pointer to the memory block which should
 * be freed.
 * @see av_free()
 */
/* AVCU_CHANGE: redefine function to track who is allocating */
#if CONFIG_ANALYZE_MEM
void av_freep_t(void *ptr, char *file, int line);
#define av_freep(s) av_freep_t(s, __FILE__,__LINE__)
#else
void av_freep(void *ptr);
#endif

#endif /* AVUTIL_MEM_H */
