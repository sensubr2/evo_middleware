/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <slim/libcore.h>

#ifdef SII_CONFIG_USE_SLIMMEMORY
#include <slim/slim.h>
#else
#include <windows.h>
#include <sii/peer_system.h>
#endif

void *
sii_peer_memory_alloc(sii_opaque in_context, sii_int in_size)
{
    /* Do not call with 0. Because it cannot distinguish from allocated failure on a platform to return NULL. */
    SII_ASSERT(in_size > 0);

#ifdef SII_CONFIG_USE_SLIMMEMORY
	return slim_memory_alloc(in_size);
#else
    return malloc((size_t)in_size);
#endif
}

void *
sii_peer_memory_realloc(sii_opaque in_context, void *in_p, sii_int in_size)
{
    /* Do not call with 0. Because it's same as free() and such how to use causes confusion. */
    SII_ASSERT(in_size > 0);

#ifdef SII_CONFIG_USE_SLIMMEMORY
	if (!in_p) {
		/* Ugh!: [loom]
		 * slim_memory_realloc() doesn't handle
		 * the case in_p == slim_nil.
		 */
		return slim_memory_alloc((slim_int)in_size);
	} else {
		return slim_memory_realloc(in_p, (slim_int)in_size);
	}
#else
    return realloc(in_p, (size_t)in_size);
#endif
}

void
sii_peer_memory_free(sii_opaque in_context, void *in_p)
{
    /* Do not call with NULL. Because it does nothing and such how to use causes confusion. */
    SII_ASSERT(in_p);

#ifdef SII_CONFIG_USE_SLIMMEMORY
	slim_memory_free(in_p);
#else
    free(in_p);
#endif
}

#ifdef SII_CONFIG_DEBUG

#ifdef SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64
#include <crtdbg.h>
#endif

#ifdef SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64
extern void win32_memdbg_save_stacktrace(void *in_addr);
extern void win32_memdbg_notify_free(void *in_addr);
#endif

static sii_memory_debug_callback_proc gDebugCallbackIntentionalFailProc;

void
sii_peer_memory_debug_set_intentional_fail_proc(sii_memory_debug_callback_proc in_proc)
{
    gDebugCallbackIntentionalFailProc = in_proc;
}

void *
sii_peer_memory_debug_alloc(sii_opaque in_context, sii_int in_size, char *in_filename, int in_lineno)
{
#ifdef SII_CONFIG_USE_SLIMMEMORY
	return slim_memory_alloc(in_size);
#else
    void *addr;

    /* Do not call with 0. Because it cannot distinguish from allocated failure on a platform to return NULL. */
    SII_ASSERT(in_size > 0);

    if (gDebugCallbackIntentionalFailProc != sii_nil) {
        if ((*gDebugCallbackIntentionalFailProc)(in_size)) {
            return sii_nil;
        }
    }

    addr = _malloc_dbg((size_t)in_size, _NORMAL_BLOCK, in_filename, in_lineno);
    if (addr == NULL) {
        return NULL;
    }

#ifdef SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64
    win32_memdbg_save_stacktrace(addr);
#endif

    return addr;
#endif
}

void *
sii_peer_memory_debug_realloc(sii_opaque in_context, void *in_p, sii_int in_size, char *in_filename, int in_lineno)
{
#ifdef SII_CONFIG_USE_SLIMMEMORY
	if (!in_p) {
		/* Ugh!: [loom]
		 * slim_memory_realloc() doesn't handle
		 * the case in_p == slim_nil.
		 */
		return slim_memory_alloc((slim_int)in_size);
	} else {
		return slim_memory_realloc(in_p, (slim_int)in_size);
	}
#else
    void *addr;

    /* Do not call with 0. Because it's same as free() and such how to use causes confusion. */
    SII_ASSERT(in_size > 0);

    if (gDebugCallbackIntentionalFailProc != sii_nil) {
        if ((*gDebugCallbackIntentionalFailProc)(in_size)) {
            return sii_nil;
        }
    }

    addr = _realloc_dbg(in_p, (size_t)in_size, _NORMAL_BLOCK, in_filename, in_lineno);
    if (addr == NULL) {
        return sii_nil;
    }

#ifdef SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64
    if (in_p != sii_nil) {
        win32_memdbg_notify_free(in_p);
    }
    win32_memdbg_save_stacktrace(addr);
#endif

    return addr;
#endif
}

void
sii_peer_memory_debug_free(sii_opaque in_context, void *in_p, char *in_filename, int in_lineno)
{
#ifdef SII_CONFIG_USE_SLIMMEMORY
	slim_memory_free(in_p);
#else
    /* Do not call with NULL. Because it does nothing and such how to use causes confusion. */
    SII_ASSERT(in_p);

#ifdef SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64
    win32_memdbg_notify_free(in_p);
#endif
    _free_dbg(in_p, _NORMAL_BLOCK);
#endif
}

#endif /* SII_CONFIG_DEBUG */

