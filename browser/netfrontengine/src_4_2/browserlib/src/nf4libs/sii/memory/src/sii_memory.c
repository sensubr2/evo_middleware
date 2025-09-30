/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/clib.h>
#include <sii/global.h>
#include <sii/memory.h>

#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG

typedef struct FMemoryBlockInfo_ FMemoryBlockInfo;

#define FMemory_MAXBACKTRACELEN (50)
#define FMemory_MAXSYMBOLLEN (512)

struct FMemoryBlockInfo_ {
    FMemoryBlockInfo *fPrev;
    FMemoryBlockInfo *fNext;
    sii_opaque fContext;
    void *fAddr;
    sii_int fSize;
    sii_int fBacktraceLen;
    void *fBacktrace[1]; /* variable length */
};

struct FMemoryBlock_ {
    FMemoryBlockInfo *fInfo;
    sii_byte fData[1]; /* variable length */
};
typedef struct FMemoryBlock_ FMemoryBlock;

struct FMemory_ {
    sii_memory_debug_intentional_fail_proc fIntentionalFailProc;
    sii_bool fEnableBacktrace;
    sii_bool fEnableHistory;
    sii_bool fEnableVarBagVerification;
    sii_word fCount;
    sii_word fCurrentUsage;
    sii_word fPeakUsage;
    sii_word fLiveInfoListLen;
    FMemoryBlockInfo fLiveInfoHead;
    FMemoryBlockInfo fDeadInfoHead;
};
typedef struct FMemory_ FMemory;

static void
sii_memory_dump_data(void *in_addr, sii_int in_size)
{
    sii_int i, n;
    sii_char *p, c;

    n = SII_MIN(in_size, 32);
    p = sii_reint_cast(sii_char *, in_addr);

    SII_DPW(("  BYTE:"));
    for (i = 0; i < n; i++) {
        SII_DPW((" %.2X", p[i]));
    }
    SII_DP((""));

    SII_DPW(("  CHAR: "));
    for (i = 0; i < n; i++) {
        c = p[i];
        if (sii_ac_isprint(c)) {
            SII_DPW(("%c", c));
        } else {
            SII_DPW((" ", c));
        }
    }
    SII_DP((""));
}

static void
sii_memory_dump_backtrace(sii_opaque in_symbol_info, void **in_backtrace, sii_int in_backtrace_len)
{
    sii_int i, len;
    sii_char buf[FMemory_MAXSYMBOLLEN];

    SII_ASSERT(in_backtrace != sii_nil);

    for (i = 1; i < in_backtrace_len; i++) { /* skip the top frame */
        len = sii_peer_debug_address_to_symbol(in_symbol_info, in_backtrace[i], FMemory_MAXSYMBOLLEN, buf);
        SII_DP(("  %.*s", len, buf));
    }
}

static void
sii_memory_dump_backtrace_by_addr(sii_char *in_label, FMemoryBlockInfo *in_head, sii_opaque in_symbol_info, void *in_addr)
{
    FMemoryBlockInfo *info;

    SII_ASSERT(in_head != sii_nil);
    SII_ASSERT(in_addr != sii_nil);

    for (info = in_head->fNext; info != in_head; info = info->fNext) {
        if (in_addr < info->fAddr || in_addr >= SII_PTR_BYTEINCR(info->fAddr, info->fSize)) {
            continue;
        }
        SII_DP(("---- Dump %s memory [%X:%p] (%d bytes) ----", in_label, info->fContext, info->fAddr, info->fSize));
        sii_memory_dump_data(info->fAddr, info->fSize);
        sii_memory_dump_backtrace(in_symbol_info, info->fBacktrace, info->fBacktraceLen);
    }
}

static void
sii_memory_dump_current_backtrace(void)
{
    sii_opaque symbol_info;
    void *backtrace[FMemory_MAXBACKTRACELEN];
    sii_int len;

    len = sii_peer_debug_backtrace(FMemory_MAXBACKTRACELEN, backtrace);
    symbol_info = sii_peer_debug_load_symbol_info();
    sii_memory_dump_backtrace(symbol_info, backtrace, len);
    sii_peer_debug_unload_symbol_info(symbol_info);
}

static void
sii_memory_chain_block_info(FMemoryBlockInfo *in_head, FMemoryBlockInfo *in_info)
{
    in_info->fPrev = in_head;
    in_info->fNext = in_head->fNext;
    in_head->fNext->fPrev = in_info;
    in_head->fNext = in_info;
}

static void
sii_memory_unchain_block_info(FMemoryBlockInfo *in_info)
{
    in_info->fPrev->fNext = in_info->fNext;
    in_info->fNext->fPrev = in_info->fPrev;
}

static void
sii_memory_empty_block_info_list(FMemoryBlockInfo *in_head)
{
    FMemoryBlockInfo *info;

    SII_ASSERT(in_head != sii_nil);

    info = in_head->fNext;
    SII_ASSERT(info != sii_nil);
    while (info != in_head) {
        sii_memory_unchain_block_info(info);
        sii_peer_memory_free(0, info);
        info = in_head->fNext;
        SII_ASSERT(info != sii_nil);
    }
}

static void
sii_memory_foreach_block_info(FMemoryBlockInfo *in_head, sii_memory_debug_foreach_proc in_proc, sii_opaque in_userdata)
{
    FMemoryBlockInfo *info;

    SII_ASSERT(in_head != sii_nil);
    SII_ASSERT(in_proc != sii_nil);

    for (info = in_head->fNext; info != in_head; info = info->fNext) {
        (*in_proc)(in_userdata, info->fContext, info->fAddr, info->fSize, info->fBacktrace, info->fBacktraceLen);
    }
}

#define FMemory_GetInstance() sii_reint_cast(FMemory *, sii_global_variable_get(SII_PACKAGE_GLOBAL_MEMORY))
#define FMemory_AddrToBlock(addr) sii_reint_cast(FMemoryBlock *, SII_PTR_BYTEDECR(addr, SII_OFFSETOF(FMemoryBlock, fData)))

static FMemory *
FMemory_New(void)
{
    FMemory *obj;

    obj = sii_peer_memory_alloc(0, sii_sizeof(FMemory));
    if (obj == sii_nil) {
        return sii_nil;
    }

    sii_memset(obj, 0, sii_sizeof(FMemory));
#ifndef SII_CONFIG_ENABLE_UNITTEST /** @todo [GM] */
    obj->fEnableBacktrace = sii_true;
#endif
    obj->fLiveInfoHead.fPrev = &obj->fLiveInfoHead;
    obj->fLiveInfoHead.fNext = &obj->fLiveInfoHead;
    obj->fDeadInfoHead.fPrev = &obj->fDeadInfoHead;
    obj->fDeadInfoHead.fNext = &obj->fDeadInfoHead;

    return obj;
}

static void
FMemory_Delete(FMemory *self)
{
    sii_memory_empty_block_info_list(&self->fLiveInfoHead);
    sii_memory_empty_block_info_list(&self->fDeadInfoHead);
    sii_peer_memory_free(0, self);
}

static FMemoryBlockInfo *
FMemory_AllocBlockInfo(FMemory *self)
{
    void *backtrace[FMemory_MAXBACKTRACELEN];
    sii_int len;
    FMemoryBlockInfo *info;

    if (self->fEnableBacktrace) {
        len = sii_peer_debug_backtrace(FMemory_MAXBACKTRACELEN, backtrace);
    } else {
        len = 0;
    }
    info = sii_peer_memory_alloc(0, SII_OFFSETOF(FMemoryBlockInfo, fBacktrace) + (sii_sizeof(void *) * len));
    if (info == sii_nil) {
        return sii_nil;
    }

    info->fBacktraceLen = len;
    sii_memcpy(info->fBacktrace, backtrace, sii_sizeof(void *) * len);

    return info;
}

static void
FMemory_FreeBlockInfo(FMemory *self, FMemoryBlockInfo *in_info)
{
    sii_peer_memory_free(0, in_info);
}

static void
FMemory_SetBlockInfo(FMemory *self, FMemoryBlockInfo *in_info, sii_opaque in_context, void *in_addr, sii_int in_size)
{
    FMemoryBlockInfo *info = in_info;

    SII_ASSERT(info != sii_nil);
    info->fContext = in_context;
    info->fAddr = in_addr;
    info->fSize = in_size;
    sii_memory_chain_block_info(&self->fLiveInfoHead, info);
    self->fLiveInfoListLen++;

    self->fCount++;
    self->fCurrentUsage += in_size;
    if (self->fPeakUsage < self->fCurrentUsage) {
        self->fPeakUsage = self->fCurrentUsage;
    }
}

static void
FMemory_NotifyFree(FMemory *self, FMemoryBlockInfo *in_info)
{
    SII_ASSERT(in_info != sii_nil);

    self->fCurrentUsage -= in_info->fSize;
    self->fLiveInfoListLen--;
    sii_memory_unchain_block_info(in_info);

    if (self->fEnableHistory) {
        sii_memory_chain_block_info(&self->fDeadInfoHead, in_info);
        return;
    }

    sii_peer_memory_free(0, in_info);
}

static void
FMemory_DumpStat(FMemory *self)
{
    SII_DP(("memory: STAT: Count: %d", self->fCount));
    SII_DP(("memory: STAT: Peak Usage: %d", self->fPeakUsage));
    SII_DP(("memory: STAT: Leaks: %d", self->fLiveInfoListLen));
}

static void
FMemory_DumpLeaks(FMemory *self)
{
    sii_opaque symbol_info;
    FMemoryBlockInfo *head, *info;

    head = &self->fLiveInfoHead;

    symbol_info = sii_peer_debug_load_symbol_info();
    for  (info = head->fNext; info != head; info = info->fNext) {
        SII_ASSERT(info != sii_nil);
        SII_DP(("---- Detected memory leak [%X:%p] (%d bytes) ----", info->fContext, info->fAddr, info->fSize));
        sii_memory_dump_data(info->fAddr, info->fSize);
        sii_memory_dump_backtrace(symbol_info, info->fBacktrace, info->fBacktraceLen);
    }
    sii_peer_debug_unload_symbol_info(symbol_info);
}

#endif /* SII_CONFIG_DEBUG */
#endif /* !SII_CONFIG_LOOM */

/* public */

#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG

void
sii_memory_debug_set_intentional_fail_proc(sii_memory_debug_intentional_fail_proc in_proc)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    memory->fIntentionalFailProc = in_proc;
}

void
sii_memory_debug_enable_backtrace(sii_bool in_enable)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    memory->fEnableBacktrace = in_enable;
}

sii_bool
sii_memory_debug_is_backtrace_enabled(void)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    return memory->fEnableBacktrace;
}

void
sii_memory_debug_enable_history(sii_bool in_enable)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    memory->fEnableHistory = in_enable;
}

void
sii_memory_debug_enable_varbag_verification(sii_bool in_enable)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    memory->fEnableVarBagVerification = in_enable;
}

sii_bool
sii_memory_debug_is_varbag_verification_enabled(void)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    return memory->fEnableVarBagVerification;
}

sii_word
sii_memory_debug_get_count(void)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    return memory->fCount;
}

sii_word
sii_memory_debug_get_current_usage(void)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    return memory->fCurrentUsage;
}

sii_word
sii_memory_debug_get_peak_usage(void)
{
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    return memory->fPeakUsage;
}

sii_word
sii_memory_debug_get_context_usage(sii_opaque in_context)
{
    sii_word sum = 0;
    FMemory *memory;
    FMemoryBlockInfo *head, *info;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    head = &memory->fLiveInfoHead;

    for (info = head->fNext; info != head; info = info->fNext) {
        SII_ASSERT(info != sii_nil);
        if (info->fContext == in_context) {
            sum += info->fSize;
        }
    }

    return sum;
}

void
sii_memory_debug_foreach_live_memory(sii_memory_debug_foreach_proc in_proc, sii_opaque in_userdata)
{
    FMemory *memory;

    SII_ASSERT(in_proc != sii_nil);

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    sii_memory_foreach_block_info(&memory->fLiveInfoHead, in_proc, in_userdata);
}

void
sii_memory_debug_foreach_dead_memory(sii_memory_debug_foreach_proc in_proc, sii_opaque in_userdata)
{
    FMemory *memory;

    SII_ASSERT(in_proc != sii_nil);

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    sii_memory_foreach_block_info(&memory->fDeadInfoHead, in_proc, in_userdata);
}

void
sii_memory_debug_dump_backtrace(void **in_backtrace, sii_int in_backtrace_len)
{
    sii_opaque symbol_info;

    SII_ASSERT(in_backtrace != sii_nil);

    symbol_info = sii_peer_debug_load_symbol_info();
    sii_memory_dump_backtrace(symbol_info, in_backtrace, in_backtrace_len);
    sii_peer_debug_unload_symbol_info(symbol_info);
}

void
sii_memory_debug_dump_addr_backtrace(void *in_addr)
{
    FMemoryBlock *block;

    SII_ASSERT(in_addr != sii_nil);

    block = FMemory_AddrToBlock(in_addr);
    if (block->fInfo == sii_nil || block->fInfo->fAddr != in_addr) {
        return;
    }

    sii_memory_dump_data(block->fInfo->fAddr, block->fInfo->fSize);
    sii_memory_debug_dump_backtrace(block->fInfo->fBacktrace, block->fInfo->fBacktraceLen);
}

void
sii_memory_debug_dump_backtrace_by_addr(void *in_addr, sii_bool in_all)
{
    FMemory *memory;
    sii_opaque symbol_info;

    if (in_addr == sii_nil) {
        return;
    }

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    symbol_info = sii_peer_debug_load_symbol_info();
    sii_memory_dump_backtrace_by_addr(SII_T("live"), &memory->fLiveInfoHead, symbol_info, in_addr);
    if (in_all) {
        sii_memory_dump_backtrace_by_addr(SII_T("dead"), &memory->fDeadInfoHead, symbol_info, in_addr);
    }
    sii_peer_debug_unload_symbol_info(symbol_info);
}

void *
sii_memory_alloc_c(sii_opaque in_context, sii_int in_size)
{
    FMemory *memory;
    FMemoryBlock *block;
    FMemoryBlockInfo *info;

    SII_ASSERT(in_size > 0);

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    if (memory->fIntentionalFailProc != sii_nil) {
        if ((*memory->fIntentionalFailProc)(in_context, in_size)) {
            return sii_nil;
        }
    }

    info = FMemory_AllocBlockInfo(memory);
    if (info == sii_nil) {
        return sii_nil;
    }

    block = sii_peer_memory_alloc(in_context, SII_OFFSETOF(FMemoryBlock, fData) + in_size);
    if (block == sii_nil) {
        FMemory_FreeBlockInfo(memory, info);
        return sii_nil;
    }

    block->fInfo = info;
    FMemory_SetBlockInfo(memory, block->fInfo, in_context, block->fData, in_size);

    return block->fData;
}

void *
sii_memory_realloc_c(sii_opaque in_context, void *in_p, sii_int in_size)
{
    FMemory *memory;
    FMemoryBlock *block, *new_block;
    FMemoryBlockInfo *info, *new_info;

    /* in_p could be sii_nil */
    SII_ASSERT(in_size > 0);

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    if (memory->fIntentionalFailProc != sii_nil) {
        if ((*memory->fIntentionalFailProc)(in_context, in_size)) {
            return sii_nil;
        }
    }

    if (in_p != sii_nil) {
        block = FMemory_AddrToBlock(in_p);
        info = block->fInfo;
        SII_ASSERT(info != sii_nil);
        if (info->fAddr != in_p) {
            SII_DP(("---- Detected invalid realloc [%X:%p] ----", in_context, in_p));
            if (memory->fEnableBacktrace) {
                sii_memory_dump_current_backtrace();
            }
            SII_ASSERT(sii_false); /** @todo [TBD] should break */
        }
    } else {
        block = sii_nil;
        info = sii_nil;
    }

    new_info = FMemory_AllocBlockInfo(memory);
    if (new_info == sii_nil) {
        return sii_nil;
    }

    new_block = sii_peer_memory_realloc(in_context, block, SII_OFFSETOF(FMemoryBlock, fData) + in_size);
    if (new_block == sii_nil) {
        FMemory_FreeBlockInfo(memory, new_info);
        return sii_nil;
    }

    if (info != sii_nil) {
        FMemory_NotifyFree(memory, info);
    }
    new_block->fInfo = new_info;
    FMemory_SetBlockInfo(memory, new_block->fInfo, in_context, new_block->fData, in_size);

    return new_block->fData;
}

void
sii_memory_free_c(sii_opaque in_context, void *in_p)
{
    FMemory *memory;
    FMemoryBlock *block;
    FMemoryBlockInfo *info;

    SII_ASSERT(in_p != sii_nil);

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    block = FMemory_AddrToBlock(in_p);
    info = block->fInfo;
    SII_ASSERT(info != sii_nil);

    if (info->fAddr != in_p) {
        SII_DP(("---- Detected invalid free [%X:%p] ----", in_context, in_p));
        if (memory->fEnableBacktrace) {
            sii_memory_dump_current_backtrace();
        }
        SII_ASSERT(sii_false); /** @todo [TBD] should break */
    }

    sii_peer_memory_free(in_context, block);
    FMemory_NotifyFree(memory, info);
}

#endif /* SII_CONFIG_DEBUG */
#endif /* !SII_CONFIG_LOOM */

void *
sii_memory_zeroalloc_c(sii_opaque in_context, sii_int in_size)
{
    void *p;

    p = sii_memory_alloc_c(in_context, in_size);
    if (p == sii_nil) {
        return sii_nil;
    }

    sii_memset(p, 0, in_size);

    return p;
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

/* package initialize and finalize */

sii_bool
sii_package_memory_initialize(void)
{
#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG
    FMemory *memory;

    memory = FMemory_New();
    if (memory == sii_nil) {
        return sii_false;
    }

    sii_global_variable_set(SII_PACKAGE_GLOBAL_MEMORY, memory);
#endif
#endif
    return sii_true;
}

void
sii_package_memory_finalize(void)
{
#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG
    FMemory *memory;

    memory = FMemory_GetInstance();
    SII_ASSERT(memory != sii_nil);

    FMemory_DumpStat(memory);
    FMemory_DumpLeaks(memory);
    FMemory_Delete(memory);

    sii_global_variable_set(SII_PACKAGE_GLOBAL_MEMORY, sii_nil);
#endif
#endif
}

/* obsolete */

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
