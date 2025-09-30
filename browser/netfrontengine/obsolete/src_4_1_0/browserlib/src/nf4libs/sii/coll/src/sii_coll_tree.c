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

sii_bool
FTree_Initialize(FTree *self, FVarBag *in_varbag)
{
    self->fVarBag = in_varbag;
    self->fRootItem = sii_nil;
    return sii_true;
}

void
FTree_Finalize(FTree *self)
{
    /* Design decision: Should free all reachable items? -> No. If you want to
     * free all allocated items when finalization, only you should do is not
     * sharing varbag with other collections. */
}

void *
FTree_NewItem(FTree *self, sii_int in_item_size)
{
    FTreeHolder *holder;

    holder = FVarBag_AllocHolder(self->fVarBag, FTree_HOLDER_SIZE, in_item_size);
    if (!holder)
        return sii_nil;
    holder->fNext = holder;
    holder->fPrev = holder;
    holder->fFirstChild = sii_nil;
    holder->fParent = sii_nil;
    return FTree_HolderToItem(self, holder);
}

void *
FTree_ResizeItem(FTree *self, void *in_cur_item, sii_int in_cur_item_size, sii_int in_new_item_size)
{
    FTreeHolder *cur_holder, *new_holder, *child_holder;

    /* This function behaves like sii_memory_realloc(). If in_cur_item is sii_nil, it's same as FTree_NewItem(). */
    if (!in_cur_item)
        return FTree_NewItem(self, in_new_item_size);

    cur_holder = FTree_ItemToHolder(self, in_cur_item);
    new_holder = FVarBag_ReallocHolder(self->fVarBag, cur_holder, FTree_HOLDER_SIZE, in_cur_item_size, in_new_item_size);
    if (!new_holder)
        return sii_nil;
    if (cur_holder != new_holder) {
        /* update sibling chain */
        if (new_holder->fPrev == cur_holder) {
            SII_ASSERT(new_holder->fNext == cur_holder);
            new_holder->fPrev = new_holder;
            new_holder->fNext = new_holder;
        } else {
            SII_ASSERT(new_holder->fNext != cur_holder);
            new_holder->fPrev->fNext = new_holder;
            new_holder->fNext->fPrev = new_holder;
        }
        /* update parent chain */
        if (!new_holder->fParent) {
            if (self->fRootItem == in_cur_item)
                self->fRootItem = FTree_HolderToItem(self, new_holder);
        } else {
            if (new_holder->fParent->fFirstChild == cur_holder)
                new_holder->fParent->fFirstChild = new_holder;
        }
        /* update child chain */
        child_holder = new_holder->fFirstChild;
        if (child_holder) {
            do {
                SII_ASSERT(child_holder->fParent == cur_holder);
                child_holder->fParent = new_holder;
                child_holder = child_holder->fNext;
            } while (child_holder != new_holder->fFirstChild);
        }
    }
    return FTree_HolderToItem(self, new_holder);
}

void
FTree_ChainChildAfter(FTree *self, void *in_parent, void *in_after_this, void *in_item)
{
    FTreeHolder *cur, *parent, *prev;

    SII_ASSERT(in_parent != sii_nil);
    SII_ASSERT(in_parent != in_after_this);
    SII_ASSERT(in_parent != in_item);
    SII_ASSERT(in_after_this != in_item);
    SII_ASSERT(in_item != sii_nil);

    cur = FTree_ItemToHolder(self, in_item);
    /* DD: Here should we check in_item already chained? */
    SII_ASSERT(!cur->fParent);
    parent = FTree_ItemToHolder(self, in_parent);
    if (!parent->fFirstChild) {
        SII_ASSERT(!in_after_this);
        parent->fFirstChild = cur;
    } else {
        if (!in_after_this) {
            prev = parent->fFirstChild->fPrev;
            parent->fFirstChild = cur;
        } else {
            prev = FTree_ItemToHolder(self, in_after_this);
        }
        cur->fNext = prev->fNext;
        cur->fPrev = prev;
        prev->fNext->fPrev = cur;
        prev->fNext = cur;
    }
    cur->fParent = parent;
}

void
FTree_ChainChildBefore(FTree *self, void *in_parent, void *in_before_this, void *in_item)
{
    FTreeHolder *cur, *parent, *next;

    SII_ASSERT(in_parent != sii_nil);
    SII_ASSERT(in_parent != in_before_this);
    SII_ASSERT(in_parent != in_item);
    SII_ASSERT(in_before_this != in_item);
    SII_ASSERT(in_item != sii_nil);

    cur = FTree_ItemToHolder(self, in_item);
    /* DD: Here should we check in_item already chained? */
    SII_ASSERT(!cur->fParent);
    parent = FTree_ItemToHolder(self, in_parent);
    if (!parent->fFirstChild) {
        SII_ASSERT(!in_before_this);
        parent->fFirstChild = cur;
    } else {
        if (!in_before_this) {
            next = parent->fFirstChild;
        } else {
            next = FTree_ItemToHolder(self, in_before_this);
            if (next == parent->fFirstChild)
                parent->fFirstChild = cur;
        }
        cur->fNext = next;
        cur->fPrev = next->fPrev;
        next->fPrev->fNext = cur;
        next->fPrev = cur;
    }
    cur->fParent = parent;
}

void
FTree_Unchain(FTree *self, void *in_item)
{
    FTreeHolder *cur, *parent;

    cur = FTree_ItemToHolder(self, in_item);
    if (!cur->fParent) {
        if (self->fRootItem == in_item)
            self->fRootItem = sii_nil;
        return;
    }
    parent = cur->fParent;
    if (cur->fNext == cur) {
        parent->fFirstChild = sii_nil;
        cur->fParent = sii_nil;
        return;
    }
    if (parent->fFirstChild == cur)
        parent->fFirstChild = cur->fNext;
    cur->fPrev->fNext = cur->fNext;
    cur->fNext->fPrev = cur->fPrev;
    cur->fNext = cur;
    cur->fPrev = cur;
    cur->fParent = sii_nil;
}

void *
FTree_Next(FTree *self, void *in_item)
{
    FTreeHolder *cur;

    /* DD: FTree_Next should be macro or not? */
    cur = FTree_ItemToHolder(self, in_item);
    if (cur->fNext == cur)
        return sii_nil;
    if (cur->fNext == cur->fParent->fFirstChild)
        return sii_nil;
    return FTree_HolderToItem(self, cur->fNext);
}

void *
FTree_Prev(FTree *self, void *in_item)
{
    FTreeHolder *cur;

    cur = FTree_ItemToHolder(self, in_item);
    if (cur->fPrev == cur)
        return sii_nil;
    if (cur == cur->fParent->fFirstChild)
        return sii_nil;
    return FTree_HolderToItem(self, cur->fPrev);
}

static void
FTree_FreeItem(FTree *self, void *in_item)
{
    FVarBag_FreeHolder(self->fVarBag, FTree_ItemToHolder(self, in_item));
}

void *
FTree_Parent(FTree *self, void *in_item)
{
    FTreeHolder *cur;

    cur = FTree_ItemToHolder(self, in_item);
    if (cur->fParent){
        return FTree_HolderToItem(self, cur->fParent);
    }else{
        return sii_nil;
    }
}

void *
FTree_FirstChild(FTree *self, void *in_item)
{
    FTreeHolder *cur;

    cur = FTree_ItemToHolder(self, in_item);
    if (cur->fFirstChild){
        return FTree_HolderToItem(self, cur->fFirstChild);
    }else{
        return sii_nil;
    }
}

void *
FTree_LastChild(FTree *self, void *in_item)
{
    FTreeHolder *cur;

    cur = FTree_ItemToHolder(self, in_item);
    if (cur->fFirstChild){
        return FTree_HolderToItem(self, cur->fFirstChild->fPrev);
    }else{
        return sii_nil;
    }
}

sii_int
FTree_CountChildren(FTree *self, void *in_item)
{
    sii_int n;
    void *item;

    n = 0;
    item = FTree_FirstChild(self, in_item);
    while (item) {
        n++;
        item = FTree_Next(self, item);
    }
    return n;
}

void
FTree_DeleteDescendantItems(FTree *self, void *in_item, FTree_TidyItemProc in_proc, sii_opaque in_arg)
{
    sii_int dir;
    void *item, *next, *prev;

    if (!in_item)
        return;
    FTree_Unchain(self, in_item);
    item = in_item;
    dir = SII_DOWN;
    prev = sii_nil;
    for (;;) {
        if (dir == SII_UP) {
            prev = item;
            if (item == in_item) {
                if (in_proc)
                    (*in_proc)(self, prev, in_arg);
                FTree_FreeItem(self, prev);
                break;
            }
        } else {
            prev = sii_nil;
        }
        if (dir == SII_DOWN) {
            next = FTree_FirstChild(self, item);
            if (next) {
                item = next;
            } else {
                dir = SII_UP;
            }
        } else {
            next = FTree_Next(self, item);
            if (next) {
                item = next;
                dir = SII_DOWN;
            } else {
                item = FTree_Parent(self, item);
            }
        }
        if (prev) {
            if (in_proc)
                (*in_proc)(self, prev, in_arg);
            FTree_FreeItem(self, prev);
        }
    }
}

#ifdef SII_CONFIG_DEBUG

void
FTree_DeleteItem(FTree *self, void *in_item)
{
    SII_ASSERT(!FTree_ItemToHolder(self, in_item)->fParent);
    FTree_DeleteItem_(self, in_item);
}

void *
FTree_HolderToItem(FTree *self, FTreeHolder *in_holder)
{
    return FTree_HolderToItem_(self, in_holder);
}

FTreeHolder *
FTree_ItemToHolder(FTree *self, void *in_item)
{
    return FTree_ItemToHolder_(self, in_item);
}

sii_opaque
FTree_GetItemUserData(FTree *self, void *in_item)
{
    return FTree_GetItemUserData_(self, in_item);
}

void
FTree_SetItemUserData(FTree *self, void *in_item, sii_opaque in_data)
{
    FTree_SetItemUserData_(self, in_item, in_data);
}

void
FTree_SetRoot(FTree *self, void *in_item)
{
    FTree_SetRoot_(self, in_item);
}

void *
FTree_Root(FTree *self)
{
    return FTree_Root_(self);
}

void
FTree_ChainChildLast(FTree *self, void *in_parent, void *in_item)
{
    FTree_ChainChildLast_(self, in_parent, in_item);
}

void
FTree_ChainChildFirst(FTree *self, void *in_parent, void *in_item)
{
    FTree_ChainChildFirst_(self, in_parent, in_item);
}

sii_int
FTree_GetItemHolderSize(FTree *self, void *in_item)
{
    return FTree_GetItemHolderSize_(self, in_item);
}

sii_int
FTree_GetItemSize(FTree *self, void *in_item)
{
    return FTree_GetItemSize_(self, in_item);
}

#endif


/* tree traverse helper */
/*   sample:
    void
    f(FTree *in_tree, sii_pix in_from_pix, sii_int in_from_dir, sii_pix in_to_pix, sii_int in_to_dir)
    {
        FTreeTraverse trav;
        sii_pix pix;
        sii_int dir;

        FTreeTraverse_Initialize(&trav, in_from_pix, in_from_dir);

        for (;;){
            if (FTreeTraverse_Visited(&trav, in_to_pix, in_to_dir))
                break;
            FTreeTraverse_Next(&trav, in_tree, &pix, &dir);

            visit pix here!

        }
    }
*/

void
FTreeTraverse_Initialize(FTreeTraverse *self, void *in_item, sii_int in_dir)
{
    self->fItem = in_item;
    self->fDirection = (sii_short)in_dir;
    self->fVisited = sii_false;
}

sii_bool
FTreeTraverse_Visited(FTreeTraverse *self, void *in_item, sii_int in_dir)
{
    if (!self->fVisited)
        return sii_false;
    else
        return (in_item == self->fItem) && (in_dir == self->fDirection);
}

sii_int
FTreeTraverse_Next(FTreeTraverse *self, FTree *in_tree, void **out_item, sii_int *out_dir)
{
    void *item;
    sii_int depth;

    depth = 0;
    if (!self->fVisited){
        self->fVisited = sii_true;
        *out_item = self->fItem;
        *out_dir = self->fDirection;
        return depth;
    }
    item = self->fItem;
    if (self->fDirection == SII_DOWN){
        item = FTree_FirstChild(in_tree, item);
        if (item){
            depth = 1;
        }else{
            item = self->fItem;
            self->fDirection = SII_UP;
        }
    }else{
        item = FTree_Next(in_tree, item);
        if (item){
            self->fDirection = SII_DOWN;
        }else{
            item = FTree_Parent(in_tree, self->fItem);
            depth = -1;
        }
    }
    self->fItem = item;
    *out_item = self->fItem;
    *out_dir = self->fDirection;
    return depth;
}

/*
    W A R N I N G:
    It is not yet inspected that FTreeTraverse_Prev() can be used safely with FTreeTraverse_Next().
*/
sii_int
FTreeTraverse_Prev(FTreeTraverse *self, FTree *in_tree, void **out_item, sii_int *out_dir)
{
    void *item;
    sii_int depth;

    depth = 0;
    if (!self->fVisited){
        self->fVisited = sii_true;
        *out_item = self->fItem;
        *out_dir = self->fDirection;
        return depth;
    }
    item = self->fItem;
    if (self->fDirection == SII_DOWN){
        item = FTree_LastChild(in_tree, item);
        if (item){
            depth = 1;
        }else{
            item = self->fItem;
            self->fDirection = SII_UP;
        }
    }else{
        item = FTree_Prev(in_tree, item);
        if (item){
            self->fDirection = SII_DOWN;
        }else{
            item = FTree_Parent(in_tree, self->fItem);
            depth = -1;
        }
    }
    self->fItem = item;
    *out_item = self->fItem;
    *out_dir = self->fDirection;
    return depth;
}

void
FTreeTraverse_LastVisited(FTreeTraverse *self, void **out_item, sii_int *out_dir)
{
    if (!self->fVisited && self->fDirection == SII_DOWN){
        *out_item = sii_nil;
    }else{
        *out_item = self->fItem;
        *out_dir = self->fDirection;
    }
}

void
FTreeTraverse_SkipDescendants(FTreeTraverse *self)
{
    SII_ASSERT(self->fDirection == SII_DOWN && self->fVisited);
    self->fDirection = SII_UP;
    self->fVisited = sii_false;
}

void
FTreeTraverse_SkipSiblings(FTreeTraverse *self, void *in_parent)
{
    SII_ASSERT(self->fDirection == SII_UP && self->fVisited && in_parent);
    self->fDirection = SII_UP;
    self->fItem = in_parent;
    self->fVisited = sii_false;
}
