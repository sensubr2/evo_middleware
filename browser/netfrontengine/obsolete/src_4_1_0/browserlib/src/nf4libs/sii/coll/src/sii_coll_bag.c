/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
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

sii_bool
FBag_Initialize(FBag *self, FVarBag *in_varbag)
{
    self->fVarBag = in_varbag;
    return sii_true;
}

void
FBag_Finalize(FBag *self)
{
    /* Design decision: Should free all reachable items? -> No. If you want to
     * free all allocated items when finalization, only you should do is not
     * sharing varbag with other collections. */
}

void *
FBag_NewItem(FBag *self, sii_int in_item_size)
{
    FBagHolder *holder;

    /* Actually 0 does not become the problem, but makes its behavior same as sii_memory_alloc(). */
    SII_ASSERT(in_item_size > 0);

    holder = FVarBag_AllocHolder(self->fVarBag, FBag_HOLDER_SIZE, in_item_size);
    if (!holder)
        return sii_nil;
    return FBag_HolderToItem(self, holder);
}

void *
FBag_ResizeItem(FBag *self, void *in_cur_item, sii_int in_cur_item_size, sii_int in_new_item_size)
{
    FBagHolder *new_holder;

    /* This function behaves like sii_memory_realloc(). If in_cur_item is sii_nil, it's same as FBag_NewItem(). */
    if (!in_cur_item)
        return FBag_NewItem(self, in_new_item_size);

    new_holder = FVarBag_ReallocHolder(self->fVarBag, FBag_ItemToHolder(self, in_cur_item), FBag_HOLDER_SIZE, in_cur_item_size, in_new_item_size);
    if (!new_holder)
        return sii_nil;
    return FBag_HolderToItem(self, new_holder);
}

#ifdef SII_CONFIG_DEBUG

void
FBag_DeleteItem(FBag *self, void *in_item)
{
    SII_ASSERT(in_item);
    FBag_DeleteItem_(self, in_item);
}

void *
FBag_HolderToItem(FBag *self, FBagHolder *in_holder)
{
    return FBag_HolderToItem_(self, in_holder);
}

FBagHolder *
FBag_ItemToHolder(FBag *self, void *in_item)
{
    return FBag_ItemToHolder_(self, in_item);
}

sii_opaque
FBag_GetItemUserData(FBag *self, void *in_item)
{
    return FBag_GetItemUserData_(self, in_item);
}

void
FBag_SetItemUserData(FBag *self, void *in_item, sii_opaque in_data)
{
    FBag_SetItemUserData_(self, in_item, in_data);
}

sii_int
FBag_GetItemHolderSize(FBag *self, void *in_item)
{
    return FBag_GetItemHolderSize_(self, in_item);
}

sii_int
FBag_GetItemSize(FBag *self, void *in_item)
{
    return FBag_GetItemSize_(self, in_item);
}

#endif
