/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/clib.h>
#include <sii/memory.h>

#ifdef SII_CONFIG_DEBUG

void *
sii_memory_debug_zeroalloc(sii_opaque in_context, sii_int in_size, char *in_filename, int in_lineno)
{
    void *p;

    p = sii_peer_memory_debug_alloc(in_context, in_size, in_filename, in_lineno);
    if (p == sii_nil) {
        return sii_nil;
    }

    sii_memset(p, 0, in_size);

    return p;
}

#else

void *
sii_memory_zeroalloc(sii_int in_size)
{
    void *p;

    p = sii_memory_alloc(in_size);
    if (p == sii_nil) {
        return sii_nil;
    }

    sii_memset(p, 0, in_size);

    return p;
}

#endif /* SII_CONFIG_DEBUG */

sii_vhandle
sii_vhandle_alloc(sii_int in_size)
{
    void *p;
    void **mp;

    p = sii_memory_alloc(in_size);
    if (!p)
        return sii_nil;
    mp = sii_memory_alloc(sii_sizeof(in_size));
    if (!mp) {
        sii_memory_free(p);
        return sii_nil;
    }
    *mp = p;
    return (sii_vhandle)mp;
}

sii_vhandle
sii_vhandle_zeroalloc(sii_int in_size)
{
    void *p;
    void **mp;

    p = sii_memory_zeroalloc(in_size);
    if (!p)
        return sii_nil;
    mp = sii_memory_alloc(sii_sizeof(in_size));
    if (!mp) {
        sii_memory_free(p);
        return sii_nil;
    }
    *mp = p;
    return (sii_vhandle)mp;
}

void
sii_vhandle_free(sii_vhandle in_vhandle)
{
    sii_memory_free(*(void **)in_vhandle);
    sii_memory_free(in_vhandle);
}

sii_bool
sii_vhandle_realloc(sii_vhandle in_vhandle, sii_int in_size)
{
    void *p;

    p = sii_memory_realloc(*(void **)in_vhandle, in_size);
    if (!p)
        return sii_false;
    *(void **)in_vhandle = p;
    return sii_true;
}

/* sii_allocator */
void
sii_allocator_initialize(sii_allocator *in_allocator, sii_allocator_allocproc in_allocproc, sii_allocator_freeproc in_free_proc, sii_opaque in_userdata)
{
    in_allocator->fAllocProc = in_allocproc;
    in_allocator->fFreeProc = in_free_proc;
    in_allocator->fUserData = in_userdata;
}

void *
sii_allocator_memory_alloc(sii_allocator *in_allocator, sii_int in_size)
{
    SII_ASSERT(in_allocator != sii_nil);
    SII_ASSERT(in_allocator->fAllocProc != sii_nil);
    return (*in_allocator->fAllocProc)(in_allocator->fUserData, in_size);
}

void
sii_allocator_memory_free(sii_allocator *in_allocator, void *in_p)
{
    SII_ASSERT(in_allocator != sii_nil);
    SII_ASSERT(in_allocator->fFreeProc != sii_nil);
    (*in_allocator->fFreeProc)(in_allocator->fUserData, in_p);
}

