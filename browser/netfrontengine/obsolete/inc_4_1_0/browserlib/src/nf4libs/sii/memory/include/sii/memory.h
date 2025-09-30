/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_MEMORY_H
#define SII_MEMORY_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_PEER_SYSTEM_H
#include <sii/peer_system.h>
#endif

SII_BEGIN_C_LINKAGE

#ifdef SII_CONFIG_DEBUG
void *sii_memory_debug_zeroalloc(sii_opaque in_context, sii_int in_s, char *in_filename, int in_lineno);
#define sii_memory_debug_set_intentional_fail_proc(proc) sii_peer_memory_debug_set_intentional_fail_proc(proc)
#define sii_memory_alloc(s) sii_peer_memory_debug_alloc(((sii_opaque)(0)), (s), __FILE__, __LINE__)
#define sii_memory_alloc_c(c, s) sii_peer_memory_debug_alloc((c), (s), __FILE__, __LINE__)
#define sii_memory_realloc(p, s) sii_peer_memory_debug_realloc(((sii_opaque)(0)), (p), (s), __FILE__, __LINE__)
#define sii_memory_zeroalloc(s) sii_memory_debug_zeroalloc(((sii_opaque)(0)), (s), __FILE__, __LINE__)
#define sii_memory_free(p) sii_peer_memory_debug_free(((sii_opaque)(0)), (p), __FILE__, __LINE__)
#define sii_memory_free_c(c, p) sii_peer_memory_debug_free((c), (p), __FILE__, __LINE__)
#else
#define sii_memory_debug_set_intentional_fail_proc(p) ((void)0)
#define sii_memory_alloc(s) sii_peer_memory_alloc(((sii_opaque)(0)), (s))
#define sii_memory_alloc_c(c, s) sii_peer_memory_alloc(((sii_opaque)(0)), (s))
#define sii_memory_realloc(p, s) sii_peer_memory_realloc(((sii_opaque)(0)), (p), (s))
void *sii_memory_zeroalloc(sii_int in_size);
#define sii_memory_free(p) sii_peer_memory_free(((sii_opaque)(0)), (p))
#define sii_memory_free_c(c, p) sii_peer_memory_free((c), (p))
#endif

#define sii_handle_alloc(s) ((sii_handle)sii_peer_memory_alloc((sii_int)(s)))
#define sii_handle_zeroalloc(s) ((sii_handle)sii_memory_zeroalloc((s)))
#define sii_handle_free(handle) sii_peer_memory_free(handle)
#if 0
#define sii_handle_size(handle) ((sii_int)malloc_usable_size(handle)) 
#endif
#define sii_handle_lock(handle) ((void *)(handle))
#define sii_handle_unlock(handle) ((void)0)
#define sii_handle_locate(handle) ((void *)(handle))
#define sii_handle_unlocate(handle) ((void)0)

sii_vhandle sii_vhandle_alloc(sii_int in_size);
sii_vhandle sii_vhandle_zeroalloc(sii_int in_size);
void sii_vhandle_free(sii_vhandle in_vhandle);
#if 0
#define sii_vhandle_size(vhandle) (sii_int)malloc_usable_size(*(void **)(vhandle))
#endif
#define sii_vhandle_lock(vhandle) (*(void **)(vhandle))
#define sii_vhandle_unlock(vhandle) ((void)0)
sii_bool sii_vhandle_realloc(sii_vhandle in_vhandle, sii_int in_size);
#define sii_memory_disable_compact(disable) ((void)0)
#define sii_memory_compact() ((void)0)

/* allocator */
typedef void *(*sii_allocator_allocproc)(sii_opaque in_userdata, sii_int size);
typedef void (*sii_allocator_freeproc)(sii_opaque in_userdata, void *in_ptr);
struct sii_allocator_ {
    sii_allocator_allocproc fAllocProc;
    sii_allocator_freeproc fFreeProc;
    sii_opaque fUserData;
};
typedef struct sii_allocator_ sii_allocator;
void sii_allocator_initialize(sii_allocator *in_allocator, sii_allocator_allocproc in_allocproc, sii_allocator_freeproc in_free_proc, sii_opaque in_userdata);
void *sii_allocator_memory_alloc(sii_allocator *in_allocator, sii_int in_size);
void sii_allocator_memory_free(sii_allocator *in_allocator, void *in_p);

SII_END_C_LINKAGE

#endif
