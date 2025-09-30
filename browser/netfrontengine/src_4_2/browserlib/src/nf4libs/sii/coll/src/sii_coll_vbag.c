/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/coll.h>
#include <sii/clib.h>

#ifdef SII_CONFIG_LOOM
#ifndef SLIM_CONFIG_LOOM_MEMORY_DEBUG /* disable for speeding up LOOM debug */
#ifdef SII_CONFIG_DEBUG
#undef SII_CONFIG_DEBUG
#undef SII_ASSERT
#define SII_ASSERT(x)
#undef SII_ASSERT_MSG
#define SII_ASSERT_MSG(x, y)
#endif
#endif
#endif

/*
 * Implementation note:
 *
 *  + FVarBagHolder::fOffsetInPage's lower 3bits are used the flags.
 *      (0-bit:this holder is free , 1-bit:prev holder is free, 2-bit:this holder is last in page)
 *
 *  + FVarBagFreeHolder::fFreeHolderSize is actually at the bottom of free holder.
 *
 *  + If holder_size + FVarBag_PAGE_HEADER_SIZE is bigger than SII_HALF_MAX, one holder consists
 *    of one page, and other holders are not included in the page.
 *    As for such holder, FVarBagHolder::fHolderSize is 0.
 *
 */

#define FVarBag_HOLDER_HEADER_MIN_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FVarBagHolder), FVarBag_STRUCT_ALIGN))
#define FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FVarBagSmallFreeHolder), FVarBag_STRUCT_ALIGN))
#define FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE (FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE + FVarBag_SMALL_FREE_HOLDER_LISTS * FVarBag_STRUCT_ALIGN)
#define FVarBag_MEDIUM_FREE_HOLDER_MAX_SIZE (SII_HALF_MAX - FVarBag_PAGE_HEADER_SIZE)

#define FVarBag_FLAG_FREE_HOLDER      0x01
#define FVarBag_FLAG_PREV_FREE_HOLDER 0x02
#define FVarBag_FLAG_LAST_HOLDER      0x04
#define FVarBag_FLAG_MASK             (FVarBag_FLAG_FREE_HOLDER | FVarBag_FLAG_PREV_FREE_HOLDER | FVarBag_FLAG_LAST_HOLDER)

#define FVarBag_IsFreeHolder_(self, holder) ((holder)->fOffsetInPage & FVarBag_FLAG_FREE_HOLDER)
#define FVarBag_SetFreeHolderFlag_(self, holder) ((void)((holder)->fOffsetInPage |= FVarBag_FLAG_FREE_HOLDER))
#define FVarBag_ResetFreeHolderFlag_(self, holder) ((void)((holder)->fOffsetInPage &= ~FVarBag_FLAG_FREE_HOLDER))
#define FVarBag_IsFreePrevHolder_(self, holder) ((holder)->fOffsetInPage & FVarBag_FLAG_PREV_FREE_HOLDER)
#define FVarBag_SetFreePrevHolderFlag_(self, holder) ((void)((holder)->fOffsetInPage |= FVarBag_FLAG_PREV_FREE_HOLDER))
#define FVarBag_ResetFreePrevHolderFlag_(self, holder) ((void)((holder)->fOffsetInPage &= ~FVarBag_FLAG_PREV_FREE_HOLDER))
#define FVarBag_IsLastHolder_(self, holder) ((holder)->fOffsetInPage & FVarBag_FLAG_LAST_HOLDER)
#define FVarBag_SetLastHolderFlag_(self, holder) ((void)((holder)->fOffsetInPage |= FVarBag_FLAG_LAST_HOLDER))
#define FVarBag_ResetLastHolderFlag_(self, holder) ((void)((holder)->fOffsetInPage &= ~FVarBag_FLAG_LAST_HOLDER))

#define FVarBag_GetOffsetInPage_(self, holder) ((holder)->fOffsetInPage & ~FVarBag_FLAG_MASK)
#define FVarBag_GetOwnerPage_(self, holder) sii_reint_cast(FVarBagPage *, SII_PTR_BYTEDECR(holder, FVarBag_GetOffsetInPage(self, holder)))
#define FVarBag_GetPrevFreeHolderSizePtr_(self, holder) sii_reint_cast(sii_half *, SII_PTR_BYTEDECR(holder, sii_sizeof(sii_half)))
#define FVarBag_GetPageBodySize_(self, pages) (sii_mempage_pagesize(pages) - FVarBag_PAGE_HEADER_SIZE)
#define FVarBag_RoundUpItemSize_(self, item_size) sii_numeric_cast(sii_int, SII_ROUNDUP_P2(item_size, FVarBag_STRUCT_ALIGN))
#define FVarBag_GetFirstHolder_(self, page) sii_reint_cast(FVarBagHolder *, SII_PTR_BYTEINCR(page, FVarBag_PAGE_HEADER_SIZE))
#define FVarBag_GetNextHolder_(self, holder) sii_reint_cast(FVarBagHolder *, SII_PTR_BYTEINCR(holder, (holder)->fHolderSize))
#define FVarBag_HolderSizeToPages_(self, holder_size) (((holder_size) + FVarBag_PAGE_HEADER_SIZE + sii_mempage_pagesize(1) - 1) / sii_mempage_pagesize(1))

#ifdef SII_CONFIG_DEBUG

static sii_bool
FVarBag_IsFreeHolder(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_IsFreeHolder_(self, in_holder);
}

static void
FVarBag_SetFreeHolderFlag(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBag_SetFreeHolderFlag_(self, in_holder);
}

static void
FVarBag_ResetFreeHolderFlag(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBag_ResetFreeHolderFlag_(self, in_holder);
}

static sii_bool
FVarBag_IsFreePrevHolder(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_IsFreePrevHolder_(self, in_holder);
}

static void
FVarBag_SetFreePrevHolderFlag(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBag_SetFreePrevHolderFlag_(self, in_holder);
}

static void
FVarBag_ResetFreePrevHolderFlag(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBag_ResetFreePrevHolderFlag_(self, in_holder);
}

static sii_bool
FVarBag_IsLastHolder(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_IsLastHolder_(self, in_holder);
}

static void
FVarBag_SetLastHolderFlag(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBag_SetLastHolderFlag_(self, in_holder);
}

static void
FVarBag_ResetLastHolderFlag(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBag_ResetLastHolderFlag_(self, in_holder);
}

static sii_int
FVarBag_GetOffsetInPage(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_GetOffsetInPage_(self, in_holder);
}

static FVarBagPage *
FVarBag_GetOwnerPage(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_GetOwnerPage_(self, in_holder);
}

static sii_half *
FVarBag_GetPrevFreeHolderSizePtr(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_GetPrevFreeHolderSizePtr_(self, in_holder);
}

static sii_int
FVarBag_GetPageBodySize(FVarBag *self, sii_int in_pages)
{
    return FVarBag_GetPageBodySize_(self, in_pages);
}

static sii_int
FVarBag_RoundUpItemSize(FVarBag *self, sii_int in_item_size)
{
    return FVarBag_RoundUpItemSize_(self, in_item_size);
}

static FVarBagHolder *
FVarBag_GetFirstHolder(FVarBag *self, FVarBagPage *in_page)
{
    return FVarBag_GetFirstHolder_(self, in_page);
}

static FVarBagHolder *
FVarBag_GetNextHolder(FVarBag *self, FVarBagHolder *in_holder)
{
    return FVarBag_GetNextHolder_(self, in_holder);
}

static sii_int
FVarBag_HolderSizeToPages(FVarBag *self, sii_int in_holder_size)
{
    return FVarBag_HolderSizeToPages_(self, in_holder_size);
}

#else
#define FVarBag_IsFreeHolder(self, holder) FVarBag_IsFreeHolder_(self, holder)
#define FVarBag_SetFreeHolderFlag(self, holder) FVarBag_SetFreeHolderFlag_(self, holder)
#define FVarBag_ResetFreeHolderFlag(self, holder) FVarBag_ResetFreeHolderFlag_(self, holder)
#define FVarBag_IsFreePrevHolder(self, holder) FVarBag_IsFreePrevHolder_(self, holder)
#define FVarBag_SetFreePrevHolderFlag(self, holder) FVarBag_SetFreePrevHolderFlag_(self, holder)
#define FVarBag_ResetFreePrevHolderFlag(self, holder) FVarBag_ResetFreePrevHolderFlag_(self, holder)
#define FVarBag_IsLastHolder(self, holder) FVarBag_IsLastHolder_(self, holder)
#define FVarBag_SetLastHolderFlag(self, holder) FVarBag_SetLastHolderFlag_(self, holder)
#define FVarBag_ResetLastHolderFlag(self, holder) FVarBag_ResetLastHolderFlag_(self, holder)
#define FVarBag_GetOffsetInPage(self, holder) FVarBag_GetOffsetInPage_(self, holder)
#define FVarBag_GetOwnerPage(self, holder) FVarBag_GetOwnerPage_(self, holder)
#define FVarBag_GetPrevFreeHolderSizePtr(self, holder) FVarBag_GetPrevFreeHolderSizePtr_(self, holder)
#define FVarBag_GetPageBodySize(self, pages) FVarBag_GetPageBodySize_(self, pages)
#define FVarBag_RoundUpItemSize(self, item_size) FVarBag_RoundUpItemSize_(self, item_size)
#define FVarBag_GetFirstHolder(self, page) FVarBag_GetFirstHolder_(self, page)
#define FVarBag_GetNextHolder(self, holder) FVarBag_GetNextHolder_(self, holder)
#define FVarBag_HolderSizeToPages(self, holder_size) FVarBag_HolderSizeToPages_(self, holder_size)
#endif

#define FVarBag_DE_BRUIJN_MAGIC_NUMBER 0x077cb531

SII_PRIVATE SII_ROM sii_int cFVarBag_DeBruijnBitIndex[32] = {
     0,  1, 28,  2, 29, 14, 24,  3,
    30, 22, 20, 15, 25, 17,  4,  8,
    31, 27, 13, 23, 21, 19, 16,  7,
    26, 12, 18,  6, 11,  5, 10,  9
};

SII_PRIVATE SII_ROM sii_word cFVarBag_OneBitmap[32] = {
    0x00000001, 0x00000002, 0x00000004, 0x00000008, 0x00000010, 0x00000020, 0x00000040, 0x00000080,
    0x00000100, 0x00000200, 0x00000400, 0x00000800, 0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000, 0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000, 0x10000000, 0x20000000, 0x40000000, 0x80000000
};

SII_PRIVATE SII_ROM sii_word cFVarBag_ReverseOneBitmap[32] = {
    0xfffffffe, 0xfffffffd, 0xfffffffb, 0xfffffff7, 0xffffffef, 0xffffffdf, 0xffffffbf, 0xffffff7f,
    0xfffffeff, 0xfffffdff, 0xfffffbff, 0xfffff7ff, 0xffffefff, 0xffffdfff, 0xffffbfff, 0xffff7fff,
    0xfffeffff, 0xfffdffff, 0xfffbffff, 0xfff7ffff, 0xffefffff, 0xffdfffff, 0xffbfffff, 0xff7fffff,
    0xfeffffff, 0xfdffffff, 0xfbffffff, 0xf7ffffff, 0xefffffff, 0xdfffffff, 0xbfffffff, 0x7fffffff
};

SII_PRIVATE SII_ROM sii_word cFVarBag_FillBitmap[32] = {
    0xffffffff, 0xfffffffe, 0xfffffffc, 0xfffffff8, 0xfffffff0, 0xffffffe0, 0xffffffc0, 0xffffff80,
    0xffffff00, 0xfffffe00, 0xfffffc00, 0xfffff800, 0xfffff000, 0xffffe000, 0xffffc000, 0xffff8000,
    0xffff0000, 0xfffe0000, 0xfffc0000, 0xfff80000, 0xfff00000, 0xffe00000, 0xffc00000, 0xff800000,
    0xff000000, 0xfe000000, 0xfc000000, 0xf8000000, 0xf0000000, 0xe0000000, 0xc0000000, 0x80000000
};

#ifdef SII_CONFIG_DEBUG

/* debugging utility : allocation tracker */

#include <sii/memory.h>

#define FVarBag_BACKTRACE_BUFFER_MAX_SIZE 50
#define FVarBag_FNV1a32_OFFSET_BASIS 0x811c9dc5
#define FVarBag_FNV1a32_PRIME 0x01000193
#define FVarBag_FNV1a32_OP(hash, value) (((hash) ^ ((value) & 0xff)) * FVarBag_FNV1a32_PRIME)

static sii_int
FVarBag_HolderAddressToHash(FVarBag *self, FVarBagHolder *in_holder)
{
    sii_word value, hash;
    sii_int i;

    value = sii_reint_cast(sii_word, sii_reint_cast(sii_addr_word, in_holder) & SII_WORD_MAX);
    hash = FVarBag_FNV1a32_OFFSET_BASIS;
    for (i = 0; i < sii_sizeof(sii_word); i++) {
        hash = FVarBag_FNV1a32_OP(hash, value);
        value >>= 8;
    }
    return sii_reint_cast(sii_int, hash);
}

static void
FVarBag_ChainBackTraceItem(FVarBag *self, FVarBagBackTraceItem *in_item)
{
    FVarBagBackTraceItem *parent;

    in_item->fHash = FVarBag_HolderAddressToHash(self, in_item->fHolder);
    in_item->fLeft = sii_nil;
    in_item->fRight = sii_nil;

    parent = self->fBackTraceItemTreeRoot;
    if (!parent) {
        self->fBackTraceItemTreeRoot = in_item;
    } else {
        for (;;) {
            if (in_item->fHash < parent->fHash) {
                if (!parent->fLeft) {
                    parent->fLeft = in_item;
                    break;
                }
                parent = parent->fLeft;
            } else if (in_item->fHash > parent->fHash) {
                if (!parent->fRight) {
                    parent->fRight = in_item;
                    break;
                }
                parent = parent->fRight;
            } else {
                if (parent->fRight) {
                    in_item->fRight = parent->fRight;
                    in_item->fRight->fParent = in_item;
                }
                parent->fRight = in_item;
                break;
            }
        }
    }
    in_item->fParent = parent;
}

static void
FVarBag_UnchainBackTraceItem(FVarBag *self, FVarBagBackTraceItem *in_item)
{
    FVarBagBackTraceItem *parent, *subst;

    parent = in_item->fParent;
    if (!in_item->fLeft) {
        if (in_item->fRight) {
            in_item->fRight->fParent = parent;
        }
        subst = in_item->fRight;
    } else if (!in_item->fRight) {
        in_item->fLeft->fParent = parent;
        subst = in_item->fLeft;
    } else {
        subst = in_item->fRight;
        if (subst->fLeft) {
            subst = subst->fLeft;
            while (subst->fLeft) {
                subst = subst->fLeft;
            }
            if (subst->fRight) {
                subst->fRight->fParent = subst->fParent;
            }
            subst->fParent->fLeft = subst->fRight;
            subst->fRight = in_item->fRight;
            in_item->fRight->fParent = subst;
        }
        subst->fParent = parent;
        subst->fLeft = in_item->fLeft;
        in_item->fLeft->fParent = subst;
    }
    if (!parent) {
        self->fBackTraceItemTreeRoot = subst;
    } else {
        if (parent->fLeft == in_item) {
            parent->fLeft = subst;
        } else {
            SII_ASSERT(parent->fRight == in_item);
            parent->fRight = subst;
        }
    }
}

static FVarBagBackTraceItem *
FVarBag_FindBackTraceItem(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBagBackTraceItem *item;
    sii_int hash;

    hash = FVarBag_HolderAddressToHash(self, in_holder);
    item = self->fBackTraceItemTreeRoot;
    while (item) {
        if (hash < item->fHash) {
            item = item->fLeft;
        } else if (hash > item->fHash) {
            item = item->fRight;
        } else {
            if (in_holder == item->fHolder) {
                return item;
            }
            item = item->fRight;
        }
    }
    return sii_nil;
}

static void
FVarBag_DumpBackTraceItem(FVarBag *self, sii_char *in_msg, sii_opaque in_info, FVarBagBackTraceItem *in_item)
{
    sii_char buffer[256];  /* Ugh!: avoid magic number */
    sii_int i, len;

    SII_DP(("---- FVarBag %s [0x%x] (%dbytes) ----", in_msg, in_item->fHolder, in_item->fHolderSize));
    for (i = 1; i < in_item->fBufferSize; i++) { /* i = 1 is to omit FVarBag_TrackHolderXXX(). */
        len = sii_memory_debug_address_to_symbol(in_info, in_item->fBuffer[i], SII_ARRAYSIZE(buffer), buffer);
        if (len > 0) {
            SII_DP(("  %.*s", len, buffer));
        } else {
            SII_DP(("  [0x%x]", in_item->fBuffer[i]));
        }
    }
}

static void
FVarBag_TrackHolderAlloc(FVarBag *self, FVarBagHolder *in_holder)
{
    void *backtrace[FVarBag_BACKTRACE_BUFFER_MAX_SIZE];
    FVarBagBackTraceItem *item;
    sii_int n;

    SII_ASSERT(!FVarBag_FindBackTraceItem(self, in_holder));

    n = sii_memory_debug_backtrace(FVarBag_BACKTRACE_BUFFER_MAX_SIZE, backtrace);
    /* We must call peer's function directly to avoid sii_memory_alloc's intentional failure. */
    item = sii_peer_memory_alloc(sii_reint_cast(sii_opaque, 0), SII_OFFSETOF(FVarBagBackTraceItem, fBuffer) + n * sii_sizeof(void *)); SII_ASSERT(item);
    item->fHolder = in_holder;
    item->fHolderSize = FVarBag_GetHolderSize(self, in_holder);
    item->fBufferSize = n;
    sii_memcpy(item->fBuffer, backtrace, n * sii_sizeof(void *));
    FVarBag_ChainBackTraceItem(self, item);
}

static void
FVarBag_TrackHolderFree(FVarBag *self, FVarBagHolder *in_holder)
{
    FVarBagBackTraceItem *item;
    void *backtrace[FVarBag_BACKTRACE_BUFFER_MAX_SIZE];
    sii_int n;
    sii_opaque info;

    item = FVarBag_FindBackTraceItem(self, in_holder);
    if (item) {
        FVarBag_UnchainBackTraceItem(self, item);
    } else {
        n = sii_memory_debug_backtrace(FVarBag_BACKTRACE_BUFFER_MAX_SIZE, backtrace);
        /* We must call peer's function directly to avoid sii_memory_alloc's intentional failure. */
        item = sii_peer_memory_alloc(sii_reint_cast(sii_opaque, 0), SII_OFFSETOF(FVarBagBackTraceItem, fBuffer) + n * sii_sizeof(void *)); SII_ASSERT(item);
        item->fHolder = in_holder;
        item->fHolderSize = 0;
        item->fBufferSize = n;
        sii_memcpy(item->fBuffer, backtrace, n * sii_sizeof(void *));
        info = sii_memory_debug_load_symbol_info();
        FVarBag_DumpBackTraceItem(self, SII_T("detected double or invalid free"), info, item);
        sii_memory_debug_unload_symbol_info(info);
    }
    sii_peer_memory_free(sii_reint_cast(sii_opaque, 0), item); /* Just for symmetricalness with sii_peer_memory_alloc(). */
}

static void
FVarBag_DumpHolderLeaks(FVarBag *self)
{
    sii_opaque info;
    FVarBagPage *page;
    FVarBagHolder *holder;
    FVarBagBackTraceItem *item;
    sii_int leak_holders;

    info = sii_memory_debug_load_symbol_info();
    leak_holders = 0;
    page = sii_down_cast(FVarBagPage *, FPagedMemory_FirstPage(&self->fPagedMemory));
    while (page) {
        holder = FVarBag_GetFirstHolder(self, page);
        for (;;) {
            if (!FVarBag_IsFreeHolder(self, holder)) {
                leak_holders++;
                item = FVarBag_FindBackTraceItem(self, holder); SII_ASSERT(item);
                FVarBag_UnchainBackTraceItem(self, item);
                FVarBag_DumpBackTraceItem(self, SII_T("detected holder leak"), info, item);
                sii_peer_memory_free(sii_reint_cast(sii_opaque, 0), item); /* Just for symmetricalness with sii_peer_memory_alloc(). */
            }
            if (FVarBag_IsLastHolder(self, holder)) {
                page = sii_down_cast(FVarBagPage *, FPagedMemory_NextPage(&self->fPagedMemory, &page->fBase));
                break;
            } else {
                holder = FVarBag_GetNextHolder(self, holder); SII_ASSERT(holder);
            }
        }
    }
    SII_ASSERT(SII_IF_THEN(FPagedMemory_FirstPage(&self->fPagedMemory), leak_holders > 0));
    sii_memory_debug_unload_symbol_info(info);
}

/* debugging utility : holder header verifier */

static void
FVarBag_VerifyHolderHeadersInPage(FVarBag *self, FVarBagPage *in_page)
{
    FVarBagHolder *holder;
    FVarBagSmallFreeHolder *small_free_holder;
    FVarBagMediumFreeHolder *medium_free_holder;
    sii_int holder_size, total_holder_size;
    sii_bool prev_holder_is_free;

    if (!sii_memory_debug_is_varbag_verification_enabled()) {
        return;
    }

    total_holder_size = 0;
    prev_holder_is_free = sii_false;
    holder = FVarBag_GetFirstHolder(self, in_page);
    SII_ASSERT(!FVarBag_IsFreePrevHolder(self, holder));
    while (holder) {
        SII_ASSERT(in_page == FVarBag_GetOwnerPage(self, holder));
        holder_size = holder->fHolderSize;
        if (holder_size == 0) {
            SII_ASSERT(FVarBag_IsLastHolder(self, holder));
            SII_ASSERT(!FVarBag_IsFreeHolder(self, holder));
            SII_ASSERT(!FVarBag_IsFreePrevHolder(self, holder));
        } else {
            SII_ASSERT(holder_size >= FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE && holder_size % FVarBag_STRUCT_ALIGN == 0);
            if (FVarBag_IsLastHolder(self, holder)) {
                SII_ASSERT(FPagedMemory_PageTail(&self->fPagedMemory, &in_page->fBase) == SII_PTR_BYTEINCR(holder, holder_size));
            } else {
                SII_ASSERT(FPagedMemory_PageTail(&self->fPagedMemory, &in_page->fBase) > SII_PTR_BYTEINCR(holder, holder_size));
            }
            if (FVarBag_IsFreeHolder(self, holder)) {
                SII_ASSERT(!prev_holder_is_free);
                if (!FVarBag_IsLastHolder(self, holder)) {
                    SII_ASSERT(FVarBag_IsFreePrevHolder(self, FVarBag_GetNextHolder(self, holder)));
                    SII_ASSERT(*FVarBag_GetPrevFreeHolderSizePtr(self, FVarBag_GetNextHolder(self, holder)) == holder_size);
                }
                if (holder_size < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE) {
                    small_free_holder = sii_down_cast(FVarBagSmallFreeHolder *, holder);
                    if (small_free_holder->fPrev) {
                        SII_ASSERT(FVarBag_IsFreeHolder(self, &small_free_holder->fPrev->fBase));
                        SII_ASSERT(small_free_holder->fPrev->fBase.fHolderSize == holder_size);
                        SII_ASSERT(small_free_holder->fPrev->fNext == small_free_holder);
                    } else {
                        SII_ASSERT(self->fSmallListFirst[(holder_size - FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE) / FVarBag_STRUCT_ALIGN] == small_free_holder);
                    }
                    if (small_free_holder->fNext) {
                        SII_ASSERT(FVarBag_IsFreeHolder(self, &small_free_holder->fNext->fBase));
                        SII_ASSERT(small_free_holder->fNext->fBase.fHolderSize == holder_size);
                        SII_ASSERT(small_free_holder->fNext->fPrev == small_free_holder);
                    }
                } else {
                    medium_free_holder = sii_down_cast(FVarBagMediumFreeHolder *, holder);
                    if (medium_free_holder->fPrev) {
                        SII_ASSERT(FVarBag_IsFreeHolder(self, &medium_free_holder->fPrev->fBase));
                        SII_ASSERT(medium_free_holder->fPrev->fBase.fHolderSize == holder_size);
                        SII_ASSERT(medium_free_holder->fPrev->fNext == medium_free_holder);
                    } else {
                        if (medium_free_holder->fParent) {
                            SII_ASSERT(FVarBag_IsFreeHolder(self, &medium_free_holder->fParent->fBase));
                        } else {
                            SII_ASSERT(self->fMediumTreeRoot == medium_free_holder);
                        }
                        if (medium_free_holder->fLeft) {
                            SII_ASSERT(FVarBag_IsFreeHolder(self, &medium_free_holder->fLeft->fBase));
                            SII_ASSERT(medium_free_holder->fLeft->fBase.fHolderSize < holder_size);
                            SII_ASSERT(medium_free_holder->fLeft->fParent == medium_free_holder);
                        }
                        if (medium_free_holder->fRight) {
                            SII_ASSERT(FVarBag_IsFreeHolder(self, &medium_free_holder->fRight->fBase));
                            SII_ASSERT(medium_free_holder->fRight->fBase.fHolderSize > holder_size);
                            SII_ASSERT(medium_free_holder->fRight->fParent == medium_free_holder);
                        }
                    }
                    if (medium_free_holder->fNext) {
                        SII_ASSERT(FVarBag_IsFreeHolder(self, &medium_free_holder->fNext->fBase));
                        SII_ASSERT(medium_free_holder->fNext->fBase.fHolderSize == holder_size);
                        SII_ASSERT(medium_free_holder->fNext->fPrev == medium_free_holder);
                    }
                }
                prev_holder_is_free = sii_true;
            } else {
                if (!FVarBag_IsLastHolder(self, holder)) {
                    SII_ASSERT(!FVarBag_IsFreePrevHolder(self, FVarBag_GetNextHolder(self, holder)));
                }
                prev_holder_is_free = sii_false;
            }
        }
        total_holder_size += FVarBag_GetHolderSize(self, holder);
        holder = FVarBag_IsLastHolder(self, holder) ? sii_nil : FVarBag_GetNextHolder(self, holder);
    }
    SII_ASSERT(total_holder_size + FVarBag_PAGE_HEADER_SIZE == sii_mempage_pagesize(in_page->fBase.fPages));
}

/* debugging utility : page & holder iterator */

static void
FVarBag_IterHeadX(FVarBag *self, FVarBagHolder *in_holder, FVarBagIter *out_iter)
{
    FVarBagPage *page;

    if (in_holder) {
        page = FVarBag_GetOwnerPage(self, in_holder);
        out_iter->fInPage = sii_true;
    } else {
        page = FPagedMemory_FirstPage(&self->fPagedMemory);
        out_iter->fInPage = sii_false;
    }
    if (page) {
        out_iter->fType = FVarBagIter_TYPE_PAGE;
        out_iter->fSize = sii_mempage_pagesize(page->fBase.fPages);
        out_iter->fPageOrHolder = page;
    } else {
        out_iter->fType = FVarBagIter_TYPE_INVAL;
    }
}

void
FVarBag_IterHead(FVarBag *self, FVarBagIter *out_iter)
{
    FVarBag_IterHeadX(self, sii_nil, out_iter);
}

void
FVarBag_IterHeadInPage(FVarBag *self, FVarBagHolder *in_holder, FVarBagIter *out_iter)
{
    SII_ASSERT(in_holder);
    FVarBag_IterHeadX(self, in_holder, out_iter);
}

sii_bool
FVarBag_IterValid(FVarBag *self, FVarBagIter *in_iter)
{
    return (FVarBagIter_TYPE_INVAL < in_iter->fType && in_iter->fType < FVarBagIter_NTYPES);
}

void
FVarBag_IterNext(FVarBag *self, FVarBagIter *inout_iter)
{
    FVarBagPage *page;
    FVarBagHolder *holder;

    switch (inout_iter->fType) {
    default:
    case FVarBagIter_TYPE_INVAL:
        SII_ASSERT(sii_false);
        break;
    case FVarBagIter_TYPE_PAGE:
        holder = FVarBag_GetFirstHolder(self, sii_reint_cast(FVarBagPage *, inout_iter->fPageOrHolder));
        inout_iter->fSize = FVarBag_GetHolderSize(self, holder);
        inout_iter->fType = FVarBag_IsFreeHolder(self, holder) ? FVarBagIter_TYPE_FREE_HOLDER : FVarBagIter_TYPE_USED_HOLDER;
        inout_iter->fPageOrHolder = holder;
        break;
    case FVarBagIter_TYPE_FREE_HOLDER:
    case FVarBagIter_TYPE_USED_HOLDER:
        holder = sii_reint_cast(FVarBagHolder *, inout_iter->fPageOrHolder);
        if (FVarBag_IsLastHolder(self, holder)) {
            if (!inout_iter->fInPage) {
                page = FVarBag_GetOwnerPage(self, holder);
                page = FPagedMemory_NextPage(&self->fPagedMemory, &page->fBase);
                if (page) {
                    inout_iter->fType = FVarBagIter_TYPE_PAGE;
                    inout_iter->fSize = sii_mempage_pagesize(page->fBase.fPages);
                    inout_iter->fPageOrHolder = page;
                    break;
                }
            }
            inout_iter->fType = FVarBagIter_TYPE_INVAL;
            break;
        } else {
            holder = FVarBag_GetNextHolder(self, holder);
            inout_iter->fSize = FVarBag_GetHolderSize(self, holder);
            inout_iter->fType = FVarBag_IsFreeHolder(self, holder) ? FVarBagIter_TYPE_FREE_HOLDER : FVarBagIter_TYPE_USED_HOLDER;
            inout_iter->fPageOrHolder = holder;
            break;
        }
    }
}

FVarBagIter_EType
FVarBag_IterPeekType(FVarBag *self, FVarBagIter *in_iter)
{
    SII_ASSERT(FVarBagIter_TYPE_INVAL < in_iter->fType && in_iter->fType < FVarBagIter_NTYPES);
    return in_iter->fType;
}

sii_int
FVarBag_IterPeekSize(FVarBag *self, FVarBagIter *in_iter)
{
    SII_ASSERT(FVarBagIter_TYPE_INVAL < in_iter->fType && in_iter->fType < FVarBagIter_NTYPES);
    return in_iter->fSize;
}

FVarBagPage *
FVarBag_IterPeekPage(FVarBag *self, FVarBagIter *in_iter)
{
    SII_ASSERT(in_iter->fType == FVarBagIter_TYPE_PAGE);
    return sii_reint_cast(FVarBagPage *, in_iter->fPageOrHolder);
}

FVarBagHolder *
FVarBag_IterPeekHolder(FVarBag *self, FVarBagIter *in_iter)
{
    SII_ASSERT(in_iter->fType == FVarBagIter_TYPE_FREE_HOLDER || in_iter->fType == FVarBagIter_TYPE_USED_HOLDER);
    return sii_reint_cast(FVarBagHolder *, in_iter->fPageOrHolder);
}

/* debugging utility : allocation failure */

void
FVarBag_SetAllocFailure(FVarBag *self, sii_int in_count, FVarBag_AllocFailureNotifyProc in_proc, sii_opaque in_userdata)
{
    self->fAllocFailureNotifyProc = in_proc;
    self->fAllocFailureUserData = in_userdata;
    self->fAllocFailureCount = in_count;
}

static sii_bool
FVarBag_CountDownAllocFailure(FVarBag *self)
{
    if (self->fAllocFailureCount > 0) {
        if (--self->fAllocFailureCount == 0) {
            if (self->fAllocFailureNotifyProc) {
                (*self->fAllocFailureNotifyProc)(self, self->fAllocFailureUserData);
            }
            return sii_true;
        }
    }
    return sii_false;
}

#endif

static void
FVarBag_ChainSmallFreeHolder(FVarBag *self, FVarBagSmallFreeHolder *in_holder)
{
    sii_int index;

    SII_ASSERT(in_holder->fBase.fHolderSize < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE);

    index = (in_holder->fBase.fHolderSize - FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE) / FVarBag_STRUCT_ALIGN;
    in_holder->fNext = self->fSmallListFirst[index];
    self->fSmallListFirst[index] = in_holder;
    in_holder->fPrev = sii_nil;
    if (in_holder->fNext) {
        in_holder->fNext->fPrev = in_holder;
    }
    /* Set small free holder list bitmap. */
    self->fSmallListBitmap |= cFVarBag_OneBitmap[index];
}

static void
FVarBag_UnchainSmallFreeHolder(FVarBag *self, FVarBagSmallFreeHolder *in_holder)
{
    sii_int index;

    SII_ASSERT(in_holder->fBase.fHolderSize < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE);

    index = (in_holder->fBase.fHolderSize - FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE) / FVarBag_STRUCT_ALIGN;
    if (self->fSmallListFirst[index] == in_holder) {
        self->fSmallListFirst[index] = in_holder->fNext;
        if (in_holder->fNext) {
            in_holder->fNext->fPrev = sii_nil;
        } else {
            /* Reset small free holder list bitmap. */
            self->fSmallListBitmap &= cFVarBag_ReverseOneBitmap[index];
        }
    } else {
        in_holder->fPrev->fNext = in_holder->fNext;
        if (in_holder->fNext) {
            in_holder->fNext->fPrev = in_holder->fPrev;
        }
    }
}

static FVarBagSmallFreeHolder *
FVarBag_FindSmallFreeHolder(FVarBag *self, sii_int in_holder_size)
{
    sii_int index;
    sii_word bitmap;

    SII_ASSERT(in_holder_size < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE);

    index = (in_holder_size - FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE) / FVarBag_STRUCT_ALIGN;
    bitmap = self->fSmallListBitmap & cFVarBag_FillBitmap[index];
    if (bitmap) {
        /* Find the index of least set bit. (aka ffs()) */
        bitmap &= ~bitmap + 1; /* Pick up least set 1 bit. In this, the bitmap becomes a power of 2. */
        index = sii_reint_cast(sii_int, ((bitmap * FVarBag_DE_BRUIJN_MAGIC_NUMBER) >> 27) & (SII_ARRAYSIZE(cFVarBag_DeBruijnBitIndex) - 1));
        index = cFVarBag_DeBruijnBitIndex[index];
        return self->fSmallListFirst[index];
    }
    return sii_nil;
}

static void
FVarBag_ChainMediumFreeHolder(FVarBag *self, FVarBagMediumFreeHolder *in_holder)
{
    FVarBagMediumFreeHolder *parent, *sibling;
    sii_int holder_size, parent_size;

    SII_ASSERT(in_holder->fBase.fHolderSize >= FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE);

    in_holder->fPrev = sii_nil;
    in_holder->fNext = sii_nil;
    in_holder->fLeft = sii_nil;
    in_holder->fRight = sii_nil;

    parent = self->fMediumTreeRoot;
    if (!parent) {
        self->fMediumTreeRoot = in_holder;
    } else {
        holder_size = in_holder->fBase.fHolderSize;
        for (;;) {
            parent_size = parent->fBase.fHolderSize;
            if (holder_size < parent_size) {
                if (!parent->fLeft) {
                    parent->fLeft = in_holder;
                    break;
                }
                parent = parent->fLeft;
            } else if (holder_size > parent_size) {
                if (!parent->fRight) {
                    parent->fRight = in_holder;
                    break;
                }
                parent = parent->fRight;
            } else {
                sibling = parent;
                parent = sibling->fParent;
                sibling->fPrev = in_holder;
                if (!parent) {
                    self->fMediumTreeRoot = in_holder;
                } else {
                    if (parent->fLeft == sibling) {
                        parent->fLeft = in_holder;
                    } else {
                        parent->fRight = in_holder;
                    }
                }
                if (sibling->fLeft) {
                    sibling->fLeft->fParent = in_holder;
                }
                if (sibling->fRight) {
                    sibling->fRight->fParent = in_holder;
                }
                in_holder->fNext = sibling;
                in_holder->fLeft = sibling->fLeft;
                in_holder->fRight = sibling->fRight;
                break;
            }
        }
    }
    in_holder->fParent = parent;
}

static void
FVarBag_UnchainMediumFreeHolder(FVarBag *self, FVarBagMediumFreeHolder *in_holder)
{
    FVarBagMediumFreeHolder *parent, *subst;

    SII_ASSERT(in_holder->fBase.fHolderSize >= FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE);

    if (in_holder->fPrev) {
        in_holder->fPrev->fNext = in_holder->fNext;
        if (in_holder->fNext) {
            in_holder->fNext->fPrev = in_holder->fPrev;
        }
    } else {
        parent = in_holder->fParent;
        if (in_holder->fNext) {
            subst = in_holder->fNext;
            if (in_holder->fLeft) {
                in_holder->fLeft->fParent = subst;
            }
            if (in_holder->fRight) {
                in_holder->fRight->fParent = subst;
            }
            subst->fPrev = sii_nil;
            subst->fParent = parent;
            subst->fLeft = in_holder->fLeft;
            subst->fRight = in_holder->fRight;
        } else {
            if (!in_holder->fLeft) {
                if (in_holder->fRight) {
                    in_holder->fRight->fParent = parent;
                }
                subst = in_holder->fRight;
            } else if (!in_holder->fRight) {
                in_holder->fLeft->fParent = parent;
                subst = in_holder->fLeft;
            } else {
                subst = in_holder->fRight;
                if (subst->fLeft) {
                    subst = subst->fLeft;
                    while (subst->fLeft) {
                        subst = subst->fLeft;
                    }
                    if (subst->fRight) {
                        subst->fRight->fParent = subst->fParent;
                    }
                    subst->fParent->fLeft = subst->fRight;
                    subst->fRight = in_holder->fRight;
                    in_holder->fRight->fParent = subst;
                }
                subst->fParent = parent;
                subst->fLeft = in_holder->fLeft;
                in_holder->fLeft->fParent = subst;
            }
        }
        if (!parent) {
            self->fMediumTreeRoot = subst;
        } else {
            if (parent->fLeft == in_holder) {
                parent->fLeft = subst;
            } else {
                SII_ASSERT(parent->fRight == in_holder);
                parent->fRight = subst;
            }
        }
    }
}

static FVarBagMediumFreeHolder *
FVarBag_FindMediumFreeHolder(FVarBag *self, sii_int in_holder_size)
{
    FVarBagMediumFreeHolder *holder, *candidate;
    sii_int holder_size;

    /* The following is the best fitting algorithm. Maybe it's more efficient for speed and space than others. */
    holder = self->fMediumTreeRoot;
    candidate = sii_nil;
    while (holder) {
        holder_size = holder->fBase.fHolderSize;
        if (holder_size == in_holder_size) {
            candidate = holder;
            break;
        } else if (holder_size < in_holder_size) {
            holder = holder->fRight;
        } else {
            candidate = holder;
            holder = holder->fLeft;
        }
    }
    return candidate;
}

static void
FVarBag_ChainFreeHolder(FVarBag *self, FVarBagHolder *in_holder)
{
    sii_int holder_size;
    FVarBagHolder *next_holder;

    holder_size = in_holder->fHolderSize;
    if (holder_size < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE) {
        FVarBag_ChainSmallFreeHolder(self, sii_down_cast(FVarBagSmallFreeHolder *, in_holder));
    } else {
        FVarBag_ChainMediumFreeHolder(self, sii_down_cast(FVarBagMediumFreeHolder *, in_holder));
    }

    FVarBag_SetFreeHolderFlag(self, in_holder);
    if (!FVarBag_IsLastHolder(self, in_holder)) {
        next_holder = FVarBag_GetNextHolder(self, in_holder);
        FVarBag_SetFreePrevHolderFlag(self, next_holder);
        *FVarBag_GetPrevFreeHolderSizePtr(self, next_holder) = sii_numeric_cast(sii_half, holder_size);
    }
}

static void
FVarBag_UnchainFreeHolder(FVarBag *self, FVarBagHolder *in_holder)
{
    sii_int holder_size;
    FVarBagHolder *next_holder;

    holder_size = in_holder->fHolderSize;
    if (holder_size < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE) {
        FVarBag_UnchainSmallFreeHolder(self, sii_down_cast(FVarBagSmallFreeHolder *, in_holder));
    } else {
        FVarBag_UnchainMediumFreeHolder(self, sii_down_cast(FVarBagMediumFreeHolder *, in_holder));
    }

    FVarBag_ResetFreeHolderFlag(self, in_holder);
    if (!FVarBag_IsLastHolder(self, in_holder)) {
        next_holder = FVarBag_GetNextHolder(self, in_holder);
        FVarBag_ResetFreePrevHolderFlag(self, next_holder);
    }
}

static FVarBagHolder *
FVarBag_FindFreeHolder(FVarBag *self, sii_int in_holder_size)
{
    FVarBagSmallFreeHolder *small_holder;
    FVarBagMediumFreeHolder *medium_holder;

    SII_ASSERT((in_holder_size % FVarBag_STRUCT_ALIGN) == 0);

    if (in_holder_size < FVarBag_MEDIUM_FREE_HOLDER_MIN_SIZE && self->fSmallListBitmap) {
        small_holder = FVarBag_FindSmallFreeHolder(self, in_holder_size);
        if (small_holder) {
            return &small_holder->fBase;
        }
    }
    medium_holder = FVarBag_FindMediumFreeHolder(self, in_holder_size);
    if (medium_holder) {
        return &medium_holder->fBase;
    }
    return sii_nil;
}

static void
FVarBag_DivideHolderIfEnoughSize(FVarBag *self, FVarBagHolder *in_holder, sii_int in_need_holder_size)
{
    sii_int rest_holder_size;
    FVarBagHolder *rest_holder, *next_holder;

    rest_holder_size = in_holder->fHolderSize - in_need_holder_size; SII_ASSERT(rest_holder_size >= 0);
    if (rest_holder_size >= FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE) {
        /* Since the holder has enough size to hold two or more holders, divide it into two */
        rest_holder = sii_reint_cast(FVarBagHolder *, SII_PTR_BYTEINCR(in_holder, in_need_holder_size));
        rest_holder->fHolderSize = sii_numeric_cast(sii_half, rest_holder_size);
        rest_holder->fOffsetInPage = sii_numeric_cast(sii_half, FVarBag_GetOffsetInPage(self, in_holder) + in_need_holder_size);
        in_holder->fHolderSize = sii_numeric_cast(sii_half, in_need_holder_size);
        if (FVarBag_IsLastHolder(self, in_holder)) {
            FVarBag_ResetLastHolderFlag(self, in_holder);
            FVarBag_SetLastHolderFlag(self, rest_holder);
        } else {
            /* if the next holder is empty, merge the rest holder with it */
            next_holder = FVarBag_GetNextHolder(self, rest_holder);
            if (FVarBag_IsFreeHolder(self, next_holder)) {
                FVarBag_UnchainFreeHolder(self, next_holder);
                rest_holder_size += next_holder->fHolderSize;
                rest_holder->fHolderSize = sii_numeric_cast(sii_half, rest_holder_size);
                if (FVarBag_IsLastHolder(self, next_holder)) {
                    FVarBag_SetLastHolderFlag(self, rest_holder);
                }
            }
        }
        FVarBag_ChainFreeHolder(self, rest_holder);
    }
}

sii_bool
FVarBag_Initialize(FVarBag *self)
{
    sii_int i;

    if (!FPagedMemory_Initialize(&self->fPagedMemory)) {
        return sii_false;
    }
    self->fMediumTreeRoot = sii_nil;
    self->fSmallListBitmap = 0;
    for (i = 0; i < FVarBag_SMALL_FREE_HOLDER_LISTS; i++) {
        self->fSmallListFirst[i] = sii_nil;
    }
#ifdef SII_CONFIG_DEBUG
    self->fBackTraceItemTreeRoot = sii_nil;
    self->fAllocFailureNotifyProc = sii_nil;
    self->fAllocFailureUserData = sii_reint_cast(sii_opaque, sii_nil);
    self->fAllocFailureCount = 0;
#endif
    return sii_true;
}

void
FVarBag_Finalize(FVarBag *self)
{
#ifdef SII_CONFIG_DEBUG
    FVarBag_DumpHolderLeaks(self);
#endif
    FVarBag_FreeAllHolders(self);
}

void *
FVarBag_AllocHolder(FVarBag *self, sii_int in_item_header_size, sii_int in_item_size)
{
    sii_int need_holder_size, need_pages;
    FVarBagPage *new_page;
    FVarBagHolder *new_holder;

    SII_ASSERT(in_item_header_size >= FVarBag_HOLDER_HEADER_MIN_SIZE && in_item_header_size % FVarBag_STRUCT_ALIGN == 0);
    SII_ASSERT(in_item_size >= 0);

#ifdef SII_CONFIG_DEBUG
    if (FVarBag_CountDownAllocFailure(self)) {
        return sii_nil;
    }
#endif

    need_holder_size = in_item_header_size + FVarBag_RoundUpItemSize(self, in_item_size);
    if (need_holder_size > FVarBag_MEDIUM_FREE_HOLDER_MAX_SIZE) {
        need_pages = FVarBag_HolderSizeToPages(self, need_holder_size);
        new_page = sii_down_cast(FVarBagPage *, FPagedMemory_NewPage(&self->fPagedMemory, need_pages));
        if (!new_page) {
            return sii_nil;
        }
        new_holder = FVarBag_GetFirstHolder(self, new_page);
        new_holder->fHolderSize = 0;
        new_holder->fOffsetInPage = FVarBag_PAGE_HEADER_SIZE;
        FVarBag_SetLastHolderFlag(self, new_holder);
    } else {
        need_holder_size = SII_MAX(FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE, need_holder_size);
        new_holder = FVarBag_FindFreeHolder(self, need_holder_size);
        if (!new_holder) {
            need_pages = FVarBag_HolderSizeToPages(self, need_holder_size);
            new_page = sii_down_cast(FVarBagPage *, FPagedMemory_NewPage(&self->fPagedMemory, need_pages));
            if (!new_page) {
                return sii_nil;
            }
            new_holder = FVarBag_GetFirstHolder(self, new_page);
            new_holder->fHolderSize = sii_numeric_cast(sii_half, FVarBag_GetPageBodySize(self, need_pages));
            new_holder->fOffsetInPage = FVarBag_PAGE_HEADER_SIZE;
            FVarBag_SetLastHolderFlag(self, new_holder);
        } else {
            FVarBag_UnchainFreeHolder(self, new_holder);
        }
        FVarBag_DivideHolderIfEnoughSize(self, new_holder, need_holder_size);
    }
#ifdef SII_CONFIG_DEBUG
    FVarBag_TrackHolderAlloc(self, new_holder);
    FVarBag_VerifyHolderHeadersInPage(self, FVarBag_GetOwnerPage(self, new_holder));
#endif
    return new_holder;
}

void *
FVarBag_ReallocHolder(FVarBag *self, void *in_cur_holder, sii_int in_item_header_size, sii_int in_cur_item_size, sii_int in_new_item_size)
{
    sii_int cur_holder_size, need_holder_size, copy_size, need_pages;
    FVarBagHolder *cur_holder, *new_holder, *next_holder;
    FVarBagPage *cur_page, *new_page;
    void *to, *from;

    SII_ASSERT(in_cur_holder);
    SII_ASSERT(in_item_header_size >= FVarBag_HOLDER_HEADER_MIN_SIZE && in_item_header_size % FVarBag_STRUCT_ALIGN == 0);
    SII_ASSERT(in_cur_item_size >= 0);
    SII_ASSERT(in_new_item_size >= 0);

    cur_holder = in_cur_holder;
    cur_holder_size = cur_holder->fHolderSize;
    need_holder_size = in_item_header_size + FVarBag_RoundUpItemSize(self, in_new_item_size);

#ifdef SII_CONFIG_DEBUG
    /* Note that the shrinkage never fail, so dose not call FVarBag_CountDownAllocFailure(). */
    if (need_holder_size > FVarBag_GetHolderSize(self, cur_holder) && FVarBag_CountDownAllocFailure(self)) {
        return sii_nil;
    }
    FVarBag_VerifyHolderHeadersInPage(self, FVarBag_GetOwnerPage(self, cur_holder));
#endif

    if (cur_holder_size == 0) {
        if (need_holder_size > FVarBag_MEDIUM_FREE_HOLDER_MAX_SIZE) {
            cur_page = FVarBag_GetOwnerPage(self, cur_holder);
            need_pages = FVarBag_HolderSizeToPages(self, need_holder_size);
            new_page = FPagedMemory_ResizePage(&self->fPagedMemory, &cur_page->fBase, need_pages);
            if (!new_page) {
                return sii_nil;
            }
            new_holder = FVarBag_GetFirstHolder(self, new_page);
            SII_ASSERT(new_holder->fHolderSize == 0);
            SII_ASSERT(FVarBag_GetOffsetInPage(self, new_holder) == FVarBag_PAGE_HEADER_SIZE);
            SII_ASSERT(!FVarBag_IsFreeHolder(self, new_holder) && FVarBag_IsLastHolder(self, new_holder) && !FVarBag_IsFreePrevHolder(self, new_holder));
            goto realloc_exit;
        } else {
            goto alloc_copy_free_exit;
        }
    } else if (need_holder_size > FVarBag_MEDIUM_FREE_HOLDER_MAX_SIZE) {
        goto alloc_copy_free_exit;
    }

    need_holder_size = SII_MAX(FVarBag_SMALL_FREE_HOLDER_HEADER_SIZE, need_holder_size);
    if (cur_holder_size == need_holder_size) {
        new_holder = cur_holder;
        goto realloc_exit;
    } else if (cur_holder_size < need_holder_size) {
        if (!FVarBag_IsLastHolder(self, cur_holder)) {
            next_holder = FVarBag_GetNextHolder(self, cur_holder);
            if (FVarBag_IsFreeHolder(self, next_holder)) {
                cur_holder_size += next_holder->fHolderSize;
                if (cur_holder_size >= need_holder_size) {
                    FVarBag_UnchainFreeHolder(self, next_holder);
                    if (FVarBag_IsLastHolder(self, next_holder)) {
                        FVarBag_SetLastHolderFlag(self, cur_holder);
                    }
                    cur_holder->fHolderSize = sii_numeric_cast(sii_half, cur_holder_size);
                    FVarBag_DivideHolderIfEnoughSize(self, cur_holder, need_holder_size);
                    new_holder = cur_holder;
                    goto realloc_exit;
                }
            }
        }
    } else {
        FVarBag_DivideHolderIfEnoughSize(self, cur_holder, need_holder_size);
        new_holder = cur_holder;
        goto realloc_exit;
    }

alloc_copy_free_exit:
    new_holder = FVarBag_AllocHolder(self, in_item_header_size, in_new_item_size);
    if (!new_holder) {
        return in_cur_item_size >= in_new_item_size ? cur_holder : sii_nil; /* The shrinkage never fail. */
    }
    copy_size = SII_MIN(in_cur_item_size, in_new_item_size) + in_item_header_size - sii_sizeof(FVarBagHolder);
    to = SII_PTR_BYTEINCR(new_holder, sii_sizeof(FVarBagHolder));
    from = SII_PTR_BYTEINCR(cur_holder, sii_sizeof(FVarBagHolder));
    sii_memcpy(to, from, copy_size);
    FVarBag_FreeHolder(self, cur_holder);
    return new_holder;

realloc_exit:
#ifdef SII_CONFIG_DEBUG
    FVarBag_TrackHolderFree(self, cur_holder);
    FVarBag_TrackHolderAlloc(self, new_holder);
#endif
    return new_holder;
}

void
FVarBag_FreeHolder(FVarBag *self, void *in_holder)
{
    sii_int cur_holder_size, prev_holder_size;
    FVarBagPage *page;
    FVarBagHolder *cur_holder, *prev_holder, *next_holder;

    SII_ASSERT(in_holder);

    cur_holder = in_holder;
    SII_ASSERT(!FVarBag_IsFreeHolder(self, cur_holder));

#ifdef SII_CONFIG_DEBUG
    FVarBag_TrackHolderFree(self, cur_holder);
    FVarBag_VerifyHolderHeadersInPage(self, FVarBag_GetOwnerPage(self, cur_holder));
#endif

    cur_holder_size = cur_holder->fHolderSize;
    if (cur_holder_size != 0) {
        /* if the prev holder is empty, merge the current holder with it */
        if (FVarBag_IsFreePrevHolder(self, cur_holder)) {
            SII_ASSERT(FVarBag_GetOffsetInPage(self, cur_holder) > FVarBag_PAGE_HEADER_SIZE);
            prev_holder_size = *FVarBag_GetPrevFreeHolderSizePtr(self, cur_holder);
            prev_holder = sii_reint_cast(FVarBagHolder *, SII_PTR_BYTEDECR(cur_holder, prev_holder_size));
            SII_ASSERT(FVarBag_IsFreeHolder(self, prev_holder) && prev_holder->fHolderSize == prev_holder_size);
            FVarBag_UnchainFreeHolder(self, prev_holder);
            cur_holder_size += prev_holder_size;
            prev_holder->fHolderSize = sii_numeric_cast(sii_half, cur_holder_size);
            if (FVarBag_IsLastHolder(self, cur_holder)) {
                FVarBag_SetLastHolderFlag(self, prev_holder);
            }
            cur_holder = prev_holder;
        }
        /* if the next holder is empty, merge the current holder with it */
        if (!FVarBag_IsLastHolder(self, cur_holder)) {
            next_holder = FVarBag_GetNextHolder(self, cur_holder);
            if (FVarBag_IsFreeHolder(self, next_holder)) {
                FVarBag_UnchainFreeHolder(self, next_holder);
                cur_holder_size += next_holder->fHolderSize;
                cur_holder->fHolderSize = sii_numeric_cast(sii_half, cur_holder_size);
                if (FVarBag_IsLastHolder(self, next_holder)) {
                    FVarBag_SetLastHolderFlag(self, cur_holder);
                }
            }
        }
    }
    /* if the current holder consists of one page, delete the page */
    if (FVarBag_GetOffsetInPage(self, cur_holder) == FVarBag_PAGE_HEADER_SIZE && FVarBag_IsLastHolder(self, cur_holder)) {
        page = FVarBag_GetOwnerPage(self, cur_holder);
        FPagedMemory_DeletePage(&self->fPagedMemory, &page->fBase);
    } else {
        SII_ASSERT(cur_holder_size != 0);
#ifdef SII_CONFIG_DEBUG
        sii_memset(SII_PTR_BYTEINCR(cur_holder, sii_sizeof(FVarBagHolder)), 0xfd, cur_holder_size - sii_sizeof(FVarBagHolder));
#endif
        FVarBag_ChainFreeHolder(self, cur_holder);
    }
}

sii_int
FVarBag_GetHolderSize(FVarBag *self, void *in_holder)
{
    FVarBagHolder *holder;
    FVarBagPage *page;
    sii_int sz, pages;

    SII_ASSERT(in_holder);

    holder = in_holder;
    sz = holder->fHolderSize;
    if (sz == 0) {
        page = FVarBag_GetOwnerPage(self, holder);
        pages = page->fBase.fPages;
        sz = FVarBag_GetPageBodySize(self, pages);
    }
    return sz;
}

#ifdef SII_CONFIG_DEBUG

void
FVarBag_FreeAllHolders(FVarBag *self)
{
    FVarBag_FreeAllHolders_(self);
}

#endif
