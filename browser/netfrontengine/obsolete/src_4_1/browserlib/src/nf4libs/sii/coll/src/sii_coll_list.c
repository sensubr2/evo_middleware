/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/coll.h>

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

/* DD: Which location should fNext point to; Holder or item? */

sii_bool
FList_Initialize(FList *self, FVarBag *in_varbag)
{
    self->fVarBag = in_varbag;
    self->fSentinel.fNext = &self->fSentinel;
    self->fSentinel.fPrev = &self->fSentinel;
    return sii_true;
}

void
FList_Finalize(FList *self)
{
    /* Design decision: Should free all reachable items? -> No. If you want to
     * free all allocated items when finalization, only you should do is not
     * sharing varbag with other collections. */
}

void *
FList_NewItem(FList *self, sii_int in_item_size)
{
    FListHolder *holder;
    void *item;

    holder = FVarBag_AllocHolder(self->fVarBag, FList_HOLDER_SIZE, in_item_size);
    if (!holder)
        return sii_nil;
    item = FList_HolderToItem(self, holder);
    holder->fNext = holder;
    holder->fPrev = holder;
    return item;
}

void *
FList_ResizeItem(FList *self, void *in_cur_item, sii_int in_cur_item_size, sii_int in_new_item_size)
{
    FListHolder *cur_holder, *new_holder;

    /* This function behaves like sii_memory_realloc(). If in_cur_item is sii_nil, it's same as FList_NewItem(). */
    if (!in_cur_item)
        return FList_NewItem(self, in_new_item_size);

    cur_holder = FList_ItemToHolder(self, in_cur_item);
    new_holder = FVarBag_ReallocHolder(self->fVarBag, cur_holder, FList_HOLDER_SIZE, in_cur_item_size, in_new_item_size);
    if (!new_holder)
        return sii_nil;
    if (cur_holder != new_holder) {
        if (new_holder->fPrev == cur_holder) {
            SII_ASSERT(new_holder->fNext == cur_holder);
            new_holder->fPrev = new_holder;
            new_holder->fNext = new_holder;
        } else {
            new_holder->fPrev->fNext = new_holder;
            new_holder->fNext->fPrev = new_holder;
        }
    }
    return FList_HolderToItem(self, new_holder);
}

void
FList_ChainAfter(FList *self, void *in_after_this, void *in_item)
{
    FListHolder *holder, *holder_prev;

    SII_ASSERT(SII_IF_THEN(FList_IsEmpty(self), in_after_this == sii_nil));
    holder = FList_ItemToHolder(self, in_item);
    if (in_after_this == sii_nil)
        holder_prev = &self->fSentinel;
    else
        holder_prev = FList_ItemToHolder(self, in_after_this);
    holder->fPrev = holder_prev;
    holder->fNext = holder_prev->fNext;
    holder_prev->fNext->fPrev = holder;
    holder_prev->fNext = holder;
}

void
FList_ChainBefore(FList *self, void *in_before_this, void *in_item)
{
    FListHolder *holder, *holder_next;

    SII_ASSERT(SII_IF_THEN(FList_IsEmpty(self), in_before_this == sii_nil));
    holder = FList_ItemToHolder(self, in_item);
    if (in_before_this == sii_nil)
        holder_next = &self->fSentinel;
    else
        holder_next = FList_ItemToHolder(self, in_before_this);
    holder->fNext = holder_next;
    holder->fPrev = holder_next->fPrev;
    holder_next->fPrev->fNext = holder;
    holder_next->fPrev = holder;
}

void
FList_Unchain(FList *self, void *in_item)
{
    FListHolder *holder;

    holder = FList_ItemToHolder(self, in_item);
    SII_ASSERT(holder->fNext != holder);
    SII_ASSERT(!FList_IsEmpty(self));
    holder->fPrev->fNext = holder->fNext;
    holder->fNext->fPrev = holder->fPrev;
    holder->fNext = holder->fPrev = holder;
}

void *
FList_Next(FList *self, void *in_item)
{
    FListHolder *holder_next;

    holder_next = FList_ItemToHolder(self, in_item)->fNext;
    return holder_next == &self->fSentinel ? sii_nil : FList_HolderToItem(self, holder_next);
}

void *
FList_Prev(FList *self, void *in_item)
{
    FListHolder *holder_prev;

    holder_prev = FList_ItemToHolder(self, in_item)->fPrev;
    return holder_prev == &self->fSentinel ? sii_nil : FList_HolderToItem(self, holder_prev);
}

void *
FList_First(FList *self)
{
    FListHolder *holder_first;

    holder_first = self->fSentinel.fNext;
    return holder_first == &self->fSentinel ? sii_nil : FList_HolderToItem(self, holder_first);
}

void *
FList_Last(FList *self)
{
    FListHolder *holder_last;

    holder_last = self->fSentinel.fPrev;
    return holder_last == &self->fSentinel ? sii_nil : FList_HolderToItem(self, holder_last);
}

void
FList_DeleteItem(FList *self, void *in_item)
{
    FListHolder *holder;

    holder = FList_ItemToHolder(self, in_item);
    /* DD: Should we automatically unchain the item in_item?
     * -> Yes. Unchained items tend to be deleted soon.
     *    And if you want delete unchained items later (together), you need
     *    another list to remember the items. That is nonsense */
    if (holder->fNext != holder)
        FList_Unchain(self, in_item);
    FVarBag_FreeHolder(self->fVarBag, holder);
}

void
FList_MakeEmpty(FList *self)
{
    while (!FList_IsEmpty(self))
        FList_DeleteItem(self, FList_First(self));
}

#ifdef SII_CONFIG_DEBUG

void *
FList_HolderToItem(FList *self, FListHolder *in_holder)
{
    return FList_HolderToItem_(self, in_holder);
}

FListHolder *
FList_ItemToHolder(FList *self, void *in_item)
{
    return FList_ItemToHolder_(self, in_item);
}

sii_opaque
FList_GetItemUserData(FList *self, void *in_item)
{
    return FList_GetItemUserData_(self, in_item);
}

void
FList_SetItemUserData(FList *self, void *in_item, sii_opaque in_data)
{
    FList_SetItemUserData_(self, in_item, in_data);
}

sii_bool
FList_IsEmpty(FList *self)
{
    return FList_IsEmpty_(self);
}

void
FList_Append(FList *self, void *in_item)
{
    FList_Append_(self, in_item);
}

void
FList_Prepend(FList *self, void *in_item)
{
    FList_Prepend_(self, in_item);
}

sii_int
FList_GetItemHolderSize(FList *self, void *in_item)
{
    return FList_GetItemHolderSize_(self, in_item);
}

sii_int
FList_GetItemSize(FList *self, void *in_item)
{
    return FList_GetItemSize_(self, in_item);
}

#endif
