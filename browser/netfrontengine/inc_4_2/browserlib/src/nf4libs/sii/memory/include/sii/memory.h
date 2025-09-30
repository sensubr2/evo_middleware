/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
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

#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG
typedef sii_bool (*sii_memory_debug_intentional_fail_proc)(sii_opaque in_context, sii_int in_size);
typedef void (*sii_memory_debug_foreach_proc)(sii_opaque in_userdata, sii_opaque in_context, void *in_addr, sii_int in_size, void **in_backtrace, sii_int in_backtrace_len);
void sii_memory_debug_set_intentional_fail_proc(sii_memory_debug_intentional_fail_proc in_proc);
void sii_memory_debug_enable_backtrace(sii_bool in_enable);
sii_bool sii_memory_debug_is_backtrace_enabled(void);
void sii_memory_debug_enable_history(sii_bool in_enable);
void sii_memory_debug_enable_varbag_verification(sii_bool in_enable);
sii_bool sii_memory_debug_is_varbag_verification_enabled(void);
sii_word sii_memory_debug_get_count(void);
sii_word sii_memory_debug_get_current_usage(void);
sii_word sii_memory_debug_get_peak_usage(void);
sii_word sii_memory_debug_get_context_usage(sii_opaque in_context);
void sii_memory_debug_foreach_live_memory(sii_memory_debug_foreach_proc in_proc, sii_opaque in_userdata);
void sii_memory_debug_foreach_dead_memory(sii_memory_debug_foreach_proc in_proc, sii_opaque in_userdata);
void sii_memory_debug_dump_backtrace(void **in_backtrace, sii_int in_backtrace_len);
void sii_memory_debug_dump_addr_backtrace(void *in_addr);
void sii_memory_debug_dump_backtrace_by_addr(void *in_addr, sii_bool in_all);
/* use macro to reduce stack growth by function calls */
#define sii_memory_debug_backtrace(l,b) (sii_memory_debug_is_backtrace_enabled() ? sii_peer_debug_backtrace((l),(b)) : 0)
#define sii_memory_debug_load_symbol_info() (sii_peer_debug_load_symbol_info())
#define sii_memory_debug_unload_symbol_info(i) (sii_peer_debug_unload_symbol_info((i)))
#define sii_memory_debug_address_to_symbol(i,b,l,s) (sii_peer_debug_address_to_symbol((i),(b),(l),(s)))
#endif
#endif

#ifdef SII_CONFIG_LOOM
#define sii_memory_alloc_c(c, s) (sii_peer_memory_alloc((c), (s)))
#define sii_memory_realloc_c(c, p, s) (sii_peer_memory_realloc((c), (p), (s)))
#define sii_memory_free_c(c, p) sii_peer_memory_free((c), (p))
#else
#ifdef SII_CONFIG_DEBUG
void *sii_memory_alloc_c(sii_opaque in_context, sii_int in_size);
void *sii_memory_realloc_c(sii_opaque in_context, void *in_p, sii_int in_size);
void sii_memory_free_c(sii_opaque in_context, void *in_p);
#else
#define sii_memory_alloc_c(c, s) (sii_peer_memory_alloc((c), (s)))
#define sii_memory_realloc_c(c, p, s) (sii_peer_memory_realloc((c), (p), (s)))
#define sii_memory_free_c(c, p) sii_peer_memory_free((c), (p))
#endif
#endif
void *sii_memory_zeroalloc_c(sii_opaque in_context, sii_int in_size);

#define sii_memory_alloc(s) (sii_memory_alloc_c(0, (s)))
#define sii_memory_realloc(p, s) (sii_memory_realloc_c(0, (p), (s)))
#define sii_memory_free(p) (sii_memory_free_c(0, (p)))
#define sii_memory_zeroalloc(s) (sii_memory_zeroalloc_c(0, (s)))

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

/* obsolete */
#define sii_handle_alloc(s) ((sii_handle)sii_peer_memory_alloc((sii_int)(s)))
#define sii_handle_zeroalloc(s) ((sii_handle)sii_memory_zeroalloc((s)))
#define sii_handle_free(handle) sii_peer_memory_free(handle)
#if 0
#define sii_handle_size(handle) ((sii_int)malloc_usable_size(handle)) /* */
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

SII_END_C_LINKAGE

#endif /* SII_MEMORY_H */
