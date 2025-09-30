/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/coll.h>
#include <sii/memory.h> /* Ugh!: It's only used by FHashMap. */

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

/*                                                                                              */
/* FHashMap :                                             .                                     */
/* It uses FVarBag to allocate FHashTableHolder and FHashPairHolder.                            */
/*                                                                                              */

#define FHashMap_HASH_PAIR_HOLDER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FHashPairHolder), FVarBag_STRUCT_ALIGN))

#define FHashMap_UseItemKey_(self, item_key) ((self)->fTraits->fUseItemKeyProc ? ((*((self)->fTraits->fUseItemKeyProc))(item_key)) : ((void)0))
#define FHashMap_UnuseItemKey_(self, item_key) ((self)->fTraits->fUnuseItemKeyProc ? ((*((self)->fTraits->fUnuseItemKeyProc))(item_key)) : ((void)0))
#define FHashMap_UseValue_(self, value) ((self)->fTraits->fUseValueProc ? ((*((self)->fTraits->fUseValueProc))(value)) : ((void)0))
#define FHashMap_UnuseValue_(self, value) ((self)->fTraits->fUnuseValueProc ? ((*((self)->fTraits->fUnuseValueProc))(value)) : ((void)0))
#define FHashMap_HashTableIndex_(self, hash_code) SII_POSITIVE_MOD(hash_code, (self)->fHashTableHolder->fHashTableSize)
#define FHashMap_HashPairToHolder_(self, hash_pair) sii_reint_cast(FHashPairHolder *, SII_PTR_BYTEDECR(hash_pair, SII_OFFSETOF(FHashPairHolder, fHashPair)))

#ifdef SII_CONFIG_DEBUG

static void
FHashMap_UseItemKey(FHashMap *self, void *in_item_key)
{
    FHashMap_UseItemKey_(self, in_item_key);
}

static void
FHashMap_UnuseItemKey(FHashMap *self, void *in_item_key)
{
    FHashMap_UnuseItemKey_(self, in_item_key);
}

static void
FHashMap_UseValue(FHashMap *self, void *in_value)
{
    FHashMap_UseValue_(self, in_value);
}

static void
FHashMap_UnuseValue(FHashMap *self, void *in_value)
{
    FHashMap_UnuseValue_(self, in_value);
}

static sii_int
FHashMap_HashTableIndex(FHashMap *self, sii_int in_hash_code)
{
    return FHashMap_HashTableIndex_(self, in_hash_code);
}

static FHashPairHolder *
FHashMap_HashPairToHolder(FHashMap *self, FHashPair *in_hash_pair)
{
    return FHashMap_HashPairToHolder_(self, in_hash_pair);
}

#else
#define FHashMap_UseItemKey(self, item_key) FHashMap_UseItemKey_(self, item_key)
#define FHashMap_UnuseItemKey(self, item_key) FHashMap_UnuseItemKey_(self, item_key)
#define FHashMap_UseValue(self, value) FHashMap_UseValue_(self, value)
#define FHashMap_UnuseValue(self, value) FHashMap_UnuseValue_(self, value)
#define FHashMap_HashTableIndex(self, hash_code) FHashMap_HashTableIndex_(self, hash_code)
#define FHashMap_HashPairToHolder(self, hash_pair) FHashMap_HashPairToHolder_(self, hash_pair)
#endif

static void
FHashMap_ChainHashPairHolder(FHashMap *self, FHashPairHolder *in_holder)
{
    sii_int hash_table_index;

    hash_table_index = FHashMap_HashTableIndex(self,in_holder->fHashCode);
    in_holder->fPrev = sii_nil;
    in_holder->fNext = self->fHashTableHolder->fHashTable[hash_table_index];
    self->fHashTableHolder->fHashTable[hash_table_index] = in_holder;
    if (in_holder->fNext) {
        in_holder->fNext->fPrev = in_holder;
    }
}

static void
FHashMap_UnchainHashPairHolder(FHashMap *self, FHashPairHolder *in_holder)
{
    sii_int hash_table_index;

    if (in_holder->fPrev) {
        in_holder->fPrev->fNext = in_holder->fNext;
    } else {
        hash_table_index = FHashMap_HashTableIndex(self, in_holder->fHashCode);
        self->fHashTableHolder->fHashTable[hash_table_index] = in_holder->fNext;
    }
    if (in_holder->fNext) {
        in_holder->fNext->fPrev = in_holder->fPrev;
    }
}

sii_bool
FHashMap_Initialize(FHashMap *self, FVarBag *in_varbag, SII_ROM FHashMapTraits *in_traits, sii_int in_hash_table_size)
{
    sii_int sz, i;

    SII_ASSERT(in_hash_table_size > 0);
    sz = SII_OFFSETOF(FHashTableHolder, fHashTable) + in_hash_table_size * sii_sizeof(FHashPairHolder *);
    sz = sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sz, FVarBag_STRUCT_ALIGN));
    self->fHashTableHolder = FVarBag_AllocHolder(in_varbag, sz, 0);
    if (!self->fHashTableHolder) {
        return sii_false;
    }
    for (i = 0; i < in_hash_table_size; i++) {
        self->fHashTableHolder->fHashTable[i] = sii_nil;
    }
    self->fHashTableHolder->fHashTableSize = in_hash_table_size;
    self->fVarBag = in_varbag;
    self->fTraits = in_traits;
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_true;
#endif
    return sii_true;
}

void
FHashMap_Finalize(FHashMap *self)
{
    FHashPairHolder *cur, *next;
    sii_int i;

    for (i = 0; i < self->fHashTableHolder->fHashTableSize; i++) {
        cur = self->fHashTableHolder->fHashTable[i];
        while (cur) {
            FHashMap_UnuseItemKey(self, cur->fHashPair.fItemKey);
            FHashMap_UnuseValue(self, cur->fHashPair.fValue);
            next = cur->fNext;
            FVarBag_FreeHolder(self->fVarBag, cur);
            cur = next;
        }
    }
    FVarBag_FreeHolder(self->fVarBag, self->fHashTableHolder);
}

sii_bool
FHashMap_Insert(FHashMap *self, void *in_item_key, void *in_value)
{
    FHashPairHolder *holder;

    SII_ASSERT(!FHashMap_FindByItemKey(self, in_item_key));
    holder = FVarBag_AllocHolder(self->fVarBag, FHashMap_HASH_PAIR_HOLDER_SIZE, 0);
    if (!holder) {
        return sii_false;
    }
    FHashMap_UseItemKey(self, in_item_key);
    FHashMap_UseValue(self, in_value);
    holder->fHashCode = (*self->fTraits->fHashCodeByItemKeyProc)(in_item_key);
    holder->fHashPair.fItemKey = in_item_key;
    holder->fHashPair.fValue = in_value;
    FHashMap_ChainHashPairHolder(self, holder);
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_true;
#endif
    return sii_true;
}

FHashPair *
FHashMap_FindByXXXKey(FHashMap *self, void *in_key, sii_bool in_key_is_arg)
{
    FHashPairHolder *holder;
    FHashMapTraits_HashCodeProc hash_code_proc;
    FHashMapTraits_EqualProc equal_proc;
    sii_int hash_code, hash_table_index;

    if (in_key_is_arg) {
        hash_code_proc = self->fTraits->fHashCodeByArgKeyProc;
        equal_proc = self->fTraits->fEqualByArgKeyProc;
    } else {
        hash_code_proc = self->fTraits->fHashCodeByItemKeyProc;
        equal_proc = self->fTraits->fEqualByItemKeyProc;
    }
    hash_code = (*hash_code_proc)(in_key);
    hash_table_index = FHashMap_HashTableIndex(self, hash_code);
    holder = self->fHashTableHolder->fHashTable[hash_table_index];
    while (holder) {
        if (hash_code == holder->fHashCode && (*equal_proc)(holder->fHashPair.fItemKey, in_key)) {
            return &holder->fHashPair;
        }
        holder = holder->fNext;
    }
    return sii_nil;
}

void
FHashMap_RemoveHashPair(FHashMap *self, FHashPair *in_pair)
{
    FHashPairHolder *holder;

    SII_ASSERT(in_pair && FHashMap_FindByItemKey(self, in_pair->fItemKey) == in_pair);
    FHashMap_UnuseItemKey(self, in_pair->fItemKey);
    FHashMap_UnuseValue(self, in_pair->fValue);
    holder = FHashMap_HashPairToHolder(self, in_pair);
    FHashMap_UnchainHashPairHolder(self, holder);
    FVarBag_FreeHolder(self->fVarBag, holder);
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_true;
#endif
}

static void
FHashMap_IterInnerHead(FHashMap *self, FHashMapIter *inout_iter)
{
    FHashPairHolder *holder;
    sii_int i;

    holder = sii_nil;
    for (i = inout_iter->fHashTableIndex + 1; i < self->fHashTableHolder->fHashTableSize; i++) {
        holder = self->fHashTableHolder->fHashTable[i];
        if (holder) {
            break;
        }
    }
    inout_iter->fHashTableIndex = i;
    inout_iter->fHashPairHolder = holder;
}

void
FHashMap_IterHead(FHashMap *self, FHashMapIter *out_iter)
{
    out_iter->fHashTableIndex = -1;
    FHashMap_IterInnerHead(self, out_iter);
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_false;
#endif
}

void
FHashMap_IterNext(FHashMap *self, FHashMapIter *inout_iter)
{
    FHashPairHolder *holder;

    SII_ASSERT(FHashMap_IterValid(self, inout_iter));
    holder = inout_iter->fHashPairHolder->fNext;
    if (holder) {
        inout_iter->fHashPairHolder = holder;
    } else {
        FHashMap_IterInnerHead(self, inout_iter);
    }
}

void
FHashMap_IterRemove(FHashMap *self, FHashMapIter *inout_iter)
{
    /* Note that this function moves inout_iter to next automatically. */

    FHashPairHolder *holder;

    SII_ASSERT(FHashMap_IterValid(self, inout_iter));
    /* save current holder */
    holder = inout_iter->fHashPairHolder;
    /* move iterator to next */
    FHashMap_IterNext(self, inout_iter);
    /* remove current holder */
    FHashMap_RemoveHashPair(self, &holder->fHashPair);
#ifdef SII_CONFIG_DEBUG
    /* IterNext is a pre-order type iterator of linked list, so RemoveHashPair of the current dose not dirty the iterator. */
    self->fIterDarty = sii_false;
#endif
}

#ifdef SII_CONFIG_DEBUG

FHashPair *
FHashMap_FindByItemKey(FHashMap *self, void *in_item_key)
{
    return FHashMap_FindByItemKey_(self, in_item_key);
}

FHashPair *
FHashMap_FindByArgKey(FHashMap *self, void *in_arg_key)
{
    return FHashMap_FindByArgKey_(self, in_arg_key);
}

void
FHashMap_RemoveByItemKey(FHashMap *self, void *in_item_key)
{
    FHashMap_RemoveByItemKey_(self, in_item_key);
}

void
FHashMap_RemoveByArgKey(FHashMap *self, void *in_arg_key)
{
    FHashMap_RemoveByArgKey_(self, in_arg_key);
}

sii_bool
FHashMap_IterValid(FHashMap *self, FHashMapIter *in_iter)
{
    SII_ASSERT_MSG(!self->fIterDarty, "FHashMapIter was dirtied by inserting or removing");
    return FHashMap_IterValid_(self, in_iter);
}

FHashPairHolder *
FHashMap_IterPeekHashPairHolder(FHashMap *self, FHashMapIter *in_iter)
{
    SII_ASSERT(FHashMap_IterValid(self, in_iter));
    return FHashMap_IterPeekHashPairHolder_(self, in_iter);
}

FHashPair *
FHashMap_IterPeekHashPair(FHashMap *self, FHashMapIter *in_iter)
{
    SII_ASSERT(FHashMap_IterValid(self, in_iter));
    return FHashMap_IterPeekHashPair_(self, in_iter);
}

#endif


/*                                                           */
/* FBinTreeHashMap : Yet another implementation of FHashMap. */
/* It uses the binary tree algorithm as hash pair's chains.  */
/*                                                           */

#define FBinTreeHashMap_HASH_PAIR_HOLDER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FBinTreeHashPairHolder), FVarBag_STRUCT_ALIGN))

#define FBinTreeHashMap_UseItemKey_(self, item_key) ((self)->fTraits->fUseItemKeyProc ? ((*((self)->fTraits->fUseItemKeyProc))(item_key)) : ((void)0))
#define FBinTreeHashMap_UnuseItemKey_(self, item_key) ((self)->fTraits->fUnuseItemKeyProc ? ((*((self)->fTraits->fUnuseItemKeyProc))(item_key)) : ((void)0))
#define FBinTreeHashMap_UseValue_(self, value) ((self)->fTraits->fUseValueProc ? ((*((self)->fTraits->fUseValueProc))(value)) : ((void)0))
#define FBinTreeHashMap_UnuseValue_(self, value) ((self)->fTraits->fUnuseValueProc ? ((*((self)->fTraits->fUnuseValueProc))(value)) : ((void)0))
#define FBinTreeHashMap_HashTableIndex_(self, hash_code) SII_POSITIVE_MOD(hash_code, (self)->fHashTableHolder->fHashTableSize)
#define FBinTreeHashMap_HashPairToHolder_(self, hash_pair) sii_reint_cast(FBinTreeHashPairHolder *, SII_PTR_BYTEDECR(hash_pair, SII_OFFSETOF(FBinTreeHashPairHolder, fHashPair)))

#ifdef SII_CONFIG_DEBUG

static void
FBinTreeHashMap_UseItemKey(FBinTreeHashMap *self, void *in_item_key)
{
    FBinTreeHashMap_UseItemKey_(self, in_item_key);
}

static void
FBinTreeHashMap_UnuseItemKey(FBinTreeHashMap *self, void *in_item_key)
{
    FBinTreeHashMap_UnuseItemKey_(self, in_item_key);
}

static void
FBinTreeHashMap_UseValue(FBinTreeHashMap *self, void *in_value)
{
    FBinTreeHashMap_UseValue_(self, in_value);
}

static void
FBinTreeHashMap_UnuseValue(FBinTreeHashMap *self, void *in_value)
{
    FBinTreeHashMap_UnuseValue_(self, in_value);
}

static sii_int
FBinTreeHashMap_HashTableIndex(FBinTreeHashMap *self, sii_int in_hash_code)
{
    return FBinTreeHashMap_HashTableIndex_(self, in_hash_code);
}

static FBinTreeHashPairHolder *
FBinTreeHashMap_HashPairToHolder(FBinTreeHashMap *self, FBinTreeHashPair *in_hash_pair)
{
    return FBinTreeHashMap_HashPairToHolder_(self, in_hash_pair);
}

#else
#define FBinTreeHashMap_UseItemKey(self, item_key) FBinTreeHashMap_UseItemKey_(self, item_key)
#define FBinTreeHashMap_UnuseItemKey(self, item_key) FBinTreeHashMap_UnuseItemKey_(self, item_key)
#define FBinTreeHashMap_UseValue(self, value) FBinTreeHashMap_UseValue_(self, value)
#define FBinTreeHashMap_UnuseValue(self, value) FBinTreeHashMap_UnuseValue_(self, value)
#define FBinTreeHashMap_HashTableIndex(self, hash_code) FBinTreeHashMap_HashTableIndex_(self, hash_code)
#define FBinTreeHashMap_HashPairToHolder(self, hash_pair) FBinTreeHashMap_HashPairToHolder_(self, hash_pair)
#endif

static void
FBinTreeHashMap_ChainHashPairHolder(FBinTreeHashMap *self, FBinTreeHashPairHolder *in_holder)
{
    FBinTreeHashPairHolder *parent;
    sii_int hash_table_index;

    in_holder->fLeft = sii_nil;
    in_holder->fRight = sii_nil;
    hash_table_index = FBinTreeHashMap_HashTableIndex(self, in_holder->fHashCode);
    parent = self->fHashTableHolder->fHashTable[hash_table_index];
    if (!parent) {
        self->fHashTableHolder->fHashTable[hash_table_index] = in_holder;
    } else {
        for (;;) {
            if (in_holder->fHashCode < parent->fHashCode) {
                if (!parent->fLeft) {
                    parent->fLeft = in_holder;
                    break;
                }
                parent = parent->fLeft;
            } else if (in_holder->fHashCode > parent->fHashCode) {
                if (!parent->fRight) {
                    parent->fRight = in_holder;
                    break;
                }
                parent = parent->fRight;
            } else {
                if (parent->fRight) {
                    in_holder->fRight = parent->fRight;
                    in_holder->fRight->fParent = in_holder;
                }
                parent->fRight = in_holder;
                break;
            }
        }
    }
    in_holder->fParent = parent;
}

static void
FBinTreeHashMap_UnchainHashPairHolder(FBinTreeHashMap *self, FBinTreeHashPairHolder *in_holder)
{
    FBinTreeHashPairHolder *parent, *subst;
    sii_int hash_table_index;

    parent = in_holder->fParent;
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
    if (!parent) {
        hash_table_index = FBinTreeHashMap_HashTableIndex(self, in_holder->fHashCode);
        self->fHashTableHolder->fHashTable[hash_table_index] = subst;
    } else {
        if (parent->fLeft == in_holder) {
            parent->fLeft = subst;
        } else {
            SII_ASSERT(parent->fRight == in_holder);
            parent->fRight = subst;
        }
    }
}

static FBinTreeHashPairHolder *
FBinTreeHashMap_PostOrderNextInTree(FBinTreeHashMap *self, FBinTreeHashPairHolder *in_inner, FBinTreeHashPairHolder *in_prev)
{
    FBinTreeHashPairHolder *cur, *prev;

    cur = in_inner;
    prev = in_prev;
    while (cur) {
        if (prev == cur->fParent) {
            if (cur->fLeft) {
                prev = cur;
                cur = cur->fLeft;
                continue;
            } else {
                prev = sii_nil;
            }
        }
        if (prev == cur->fLeft) {
            if (cur->fRight) {
                prev = cur;
                cur = cur->fRight;
                continue;
            } else {
                prev = sii_nil;
            }
        }
        if (prev == cur->fRight) {
            return cur;
        }
    }
    return sii_nil;
}

sii_bool
FBinTreeHashMap_Initialize(FBinTreeHashMap *self, FVarBag *in_varbag, SII_ROM FBinTreeHashMapTraits *in_traits, sii_int in_hash_table_size)
{
    sii_int sz, i;

    SII_ASSERT(in_hash_table_size > 0);
    sz = SII_OFFSETOF(FBinTreeHashTableHolder, fHashTable) + in_hash_table_size * sii_sizeof(FBinTreeHashPairHolder *);
    sz = sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sz, FVarBag_STRUCT_ALIGN));
    self->fHashTableHolder = FVarBag_AllocHolder(in_varbag, sz, 0);
    if (!self->fHashTableHolder) {
        return sii_false;
    }
    for (i = 0; i < in_hash_table_size; i++) {
        self->fHashTableHolder->fHashTable[i] = sii_nil;
    }
    self->fHashTableHolder->fHashTableSize = in_hash_table_size;
    self->fVarBag = in_varbag;
    self->fTraits = in_traits;
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_true;
#endif
    return sii_true;
}

void
FBinTreeHashMap_Finalize(FBinTreeHashMap *self)
{
    FBinTreeHashPairHolder *cur, *inner;
    sii_int i;

    for (i = 0; i < self->fHashTableHolder->fHashTableSize; i++) {
        cur = sii_nil;
        inner = self->fHashTableHolder->fHashTable[i];
        for (;;) {
            cur = FBinTreeHashMap_PostOrderNextInTree(self, inner, cur);
            if (cur) {
                FBinTreeHashMap_UnuseItemKey(self, cur->fHashPair.fItemKey);
                FBinTreeHashMap_UnuseValue(self, cur->fHashPair.fValue);
                inner = cur->fParent;
                FVarBag_FreeHolder(self->fVarBag, cur);
            } else {
                break;
            }
        }
    }
    FVarBag_FreeHolder(self->fVarBag, self->fHashTableHolder);
}

sii_bool
FBinTreeHashMap_Insert(FBinTreeHashMap *self, void *in_item_key, void *in_value)
{
    FBinTreeHashPairHolder *holder;

    SII_ASSERT(!FBinTreeHashMap_FindByItemKey(self, in_item_key));
    holder = FVarBag_AllocHolder(self->fVarBag, FBinTreeHashMap_HASH_PAIR_HOLDER_SIZE, 0);
    if (!holder) {
        return sii_false;
    }
    FBinTreeHashMap_UseItemKey(self, in_item_key);
    FBinTreeHashMap_UseValue(self, in_value);
    holder->fHashCode = (*self->fTraits->fHashCodeByItemKeyProc)(in_item_key);
    holder->fHashPair.fItemKey = in_item_key;
    holder->fHashPair.fValue = in_value;
    FBinTreeHashMap_ChainHashPairHolder(self, holder);
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_true;
#endif
    return sii_true;
}

FBinTreeHashPair *
FBinTreeHashMap_FindByXXXKey(FBinTreeHashMap *self, void *in_key, sii_bool in_key_is_arg)
{
    FBinTreeHashPairHolder *holder;
    FBinTreeHashMapTraits_HashCodeProc hash_code_proc;
    FBinTreeHashMapTraits_EqualProc equal_proc;
    sii_int hash_code, hash_table_index;

    if (in_key_is_arg) {
        hash_code_proc = self->fTraits->fHashCodeByArgKeyProc;
        equal_proc = self->fTraits->fEqualByArgKeyProc;
    } else {
        hash_code_proc = self->fTraits->fHashCodeByItemKeyProc;
        equal_proc = self->fTraits->fEqualByItemKeyProc;
    }
    hash_code = (*hash_code_proc)(in_key);
    hash_table_index = FBinTreeHashMap_HashTableIndex(self, hash_code);
    holder = self->fHashTableHolder->fHashTable[hash_table_index];
    while (holder) {
        if (holder->fHashCode > hash_code) {
            holder = holder->fLeft;
        } else if (holder->fHashCode < hash_code) {
            holder = holder->fRight;
        } else {
            if ((*equal_proc)(holder->fHashPair.fItemKey, in_key)) {
                return &holder->fHashPair;
            }
            holder = holder->fRight;
        }
    }
    return sii_nil;
}

void
FBinTreeHashMap_RemoveHashPair(FBinTreeHashMap *self, FBinTreeHashPair *in_pair)
{
    FBinTreeHashPairHolder *holder;

    SII_ASSERT(in_pair && FBinTreeHashMap_FindByItemKey(self, in_pair->fItemKey) == in_pair);
    FBinTreeHashMap_UnuseItemKey(self, in_pair->fItemKey);
    FBinTreeHashMap_UnuseValue(self, in_pair->fValue);
    holder = FBinTreeHashMap_HashPairToHolder(self, in_pair);
    FBinTreeHashMap_UnchainHashPairHolder(self, holder);
    FVarBag_FreeHolder(self->fVarBag, holder);
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_true;
#endif
}

static void
FBinTreeHashMap_IterInnerHead(FBinTreeHashMap *self, FBinTreeHashMapIter *inout_iter)
{
    FBinTreeHashPairHolder *holder;
    sii_int i;

    holder = sii_nil;
    for (i = inout_iter->fHashTableIndex + 1; i < self->fHashTableHolder->fHashTableSize; i++) {
        holder = FBinTreeHashMap_PostOrderNextInTree(self, self->fHashTableHolder->fHashTable[i], sii_nil);
        if (holder) {
            break;
        }
    }
    inout_iter->fHashTableIndex = i;
    inout_iter->fHashPairHolder = holder;
}

void
FBinTreeHashMap_IterHead(FBinTreeHashMap *self, FBinTreeHashMapIter *out_iter)
{
    out_iter->fHashTableIndex = -1;
    FBinTreeHashMap_IterInnerHead(self, out_iter);
#ifdef SII_CONFIG_DEBUG
    self->fIterDarty = sii_false;
#endif
}

void
FBinTreeHashMap_IterNext(FBinTreeHashMap *self, FBinTreeHashMapIter *inout_iter)
{
    FBinTreeHashPairHolder *holder;

    SII_ASSERT(FBinTreeHashMap_IterValid(self, inout_iter));
    holder = FBinTreeHashMap_PostOrderNextInTree(self, inout_iter->fHashPairHolder->fParent, inout_iter->fHashPairHolder);
    if (holder) {
        inout_iter->fHashPairHolder = holder;
    } else {
        FBinTreeHashMap_IterInnerHead(self, inout_iter);
    }
}

void
FBinTreeHashMap_IterRemove(FBinTreeHashMap *self, FBinTreeHashMapIter *inout_iter)
{
    /* Note that this function moves inout_iter to next automatically. */

    FBinTreeHashPairHolder *holder;

    SII_ASSERT(FBinTreeHashMap_IterValid(self, inout_iter));
    /* save current holder */
    holder = inout_iter->fHashPairHolder;
    /* move iterator to next */
    FBinTreeHashMap_IterNext(self, inout_iter);
    /* remove current holder */
    FBinTreeHashMap_RemoveHashPair(self, &holder->fHashPair);
#ifdef SII_CONFIG_DEBUG
    /* IterNext is a post-order type iterator of binary tree, so RemoveHashPair of the current dose not dirty the iterator. */
    self->fIterDarty = sii_false;
#endif
}

#ifdef SII_CONFIG_DEBUG

FBinTreeHashPair *
FBinTreeHashMap_FindByItemKey(FBinTreeHashMap *self, void *in_item_key)
{
    return FBinTreeHashMap_FindByItemKey_(self, in_item_key);
}

FBinTreeHashPair *
FBinTreeHashMap_FindByArgKey(FBinTreeHashMap *self, void *in_arg_key)
{
    return FBinTreeHashMap_FindByArgKey_(self, in_arg_key);
}

void
FBinTreeHashMap_RemoveByItemKey(FBinTreeHashMap *self, void *in_item_key)
{
    FBinTreeHashMap_RemoveByItemKey_(self, in_item_key);
}

void
FBinTreeHashMap_RemoveByArgKey(FBinTreeHashMap *self, void *in_arg_key)
{
    FBinTreeHashMap_RemoveByArgKey_(self, in_arg_key);
}

sii_bool
FBinTreeHashMap_IterValid(FBinTreeHashMap *self, FBinTreeHashMapIter *in_iter)
{
    SII_ASSERT_MSG(!self->fIterDarty, "FBinTreeHashMapIter was dirtied by inserting or removing");
    return FBinTreeHashMap_IterValid_(self, in_iter);
}

FBinTreeHashPairHolder *
FBinTreeHashMap_IterPeekHashPairHolder(FBinTreeHashMap *self, FBinTreeHashMapIter *in_iter)
{
    SII_ASSERT(FBinTreeHashMap_IterValid(self, in_iter));
    return FBinTreeHashMap_IterPeekHashPairHolder_(self, in_iter);
}

FBinTreeHashPair *
FBinTreeHashMap_IterPeekHashPair(FBinTreeHashMap *self, FBinTreeHashMapIter *in_iter)
{
    SII_ASSERT(FBinTreeHashMap_IterValid(self, in_iter));
    return FBinTreeHashMap_IterPeekHashPair_(self, in_iter);
}

#endif

