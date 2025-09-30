/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_COLL_H
#define SII_COLL_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE


/*              */
/* FPagedMemory */
/*              */

#define sii_mempage_pagesize_(pages) ((pages) * 4096)
#define sii_mempage_alloc_(pages) sii_memory_alloc(sii_mempage_pagesize(pages))
#define sii_mempage_realloc_(cur_page, new_pages) sii_memory_realloc(cur_page, sii_mempage_pagesize(new_pages))
#define sii_mempage_free_(page) sii_memory_free(page)

#ifdef SII_CONFIG_DEBUG
sii_int sii_mempage_pagesize(sii_int in_pages);
void *sii_mempage_alloc(sii_int in_pages);
void *sii_mempage_realloc(void *in_cur_page, sii_int in_new_pages);
void sii_mempage_free(void *in_page);
#else
#define sii_mempage_pagesize(pages) sii_mempage_pagesize_(pages)
#define sii_mempage_alloc(pages) sii_mempage_alloc_(pages)
#define sii_mempage_realloc(cur_page, new_pages) sii_mempage_realloc_(cur_page, new_pages)
#define sii_mempage_free(page) sii_mempage_free_(page)
#endif

typedef struct FPagedMemoryPage_ FPagedMemoryPage;
typedef struct FPagedMemory_ FPagedMemory;

struct FPagedMemoryPage_ {
    FPagedMemoryPage *fPrevPage;
    FPagedMemoryPage *fNextPage;
    sii_int fPages;
};

struct FPagedMemory_ {
    FPagedMemoryPage *fFirstPage;
};

#define FPagedMemory_FirstPage_(self) sii_reint_cast(void *, (self)->fFirstPage)
#define FPagedMemory_PrevPage_(self, page) sii_reint_cast(void *, (page) == (self)->fFirstPage ? sii_nil : sii_reint_cast(FPagedMemoryPage *, page)->fPrevPage)
#define FPagedMemory_NextPage_(self, page) sii_reint_cast(void *, sii_reint_cast(FPagedMemoryPage *, page)->fNextPage != (self)->fFirstPage ? sii_reint_cast(FPagedMemoryPage *, page)->fNextPage : sii_nil)
#define FPagedMemory_PageTail_(self, page) SII_PTR_BYTEINCR(page, sii_mempage_pagesize(sii_reint_cast(FPagedMemoryPage *, page)->fPages))
#define FPagedMemory_Finalize_(self) FPagedMemory_DeleteAllPages(self)

sii_bool FPagedMemory_Initialize(FPagedMemory *in_obj);
void *FPagedMemory_NewPage(FPagedMemory *self, sii_int in_pages);
void *FPagedMemory_ResizePage(FPagedMemory *self, void *in_cur_page, sii_int in_new_pages);
void FPagedMemory_DeletePage(FPagedMemory *self, void *in_page);
void FPagedMemory_DeleteAllPages(FPagedMemory *self);
#ifdef SII_CONFIG_DEBUG
void *FPagedMemory_FirstPage(FPagedMemory *self);
void *FPagedMemory_PrevPage(FPagedMemory *self, void *in_page);
void *FPagedMemory_NextPage(FPagedMemory *self, void *in_page);
void *FPagedMemory_PageTail(FPagedMemory *self, void *in_page);
void FPagedMemory_Finalize(FPagedMemory *self);
#else
#define FPagedMemory_FirstPage(self) FPagedMemory_FirstPage_(self)
#define FPagedMemory_PrevPage(self, page) FPagedMemory_PrevPage_(self, page)
#define FPagedMemory_NextPage(self, page) FPagedMemory_NextPage_(self, page)
#define FPagedMemory_PageTail(self, page) FPagedMemory_PageTail_(self, page)
#define FPagedMemory_Finalize(self) FPagedMemory_Finalize_(self)
#endif


/*         */
/* FVarBag */
/*         */

#define FVarBag_STRUCT_ALIGN (sii_sizeof(sii_int) * 2) /* Ugh!: should use config */
#define FVarBag_PAGE_HEADER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FVarBagPage), FVarBag_STRUCT_ALIGN))
#define FVarBag_SMALL_FREE_HOLDER_LISTS 32 /* Must be sii_word's bits and less */

typedef struct FVarBagPage_ FVarBagPage;
typedef struct FVarBagHolder_ FVarBagHolder;
typedef struct FVarBagSmallFreeHolder_ FVarBagSmallFreeHolder;
typedef struct FVarBagMediumFreeHolder_ FVarBagMediumFreeHolder;
typedef struct FVarBag_ FVarBag;

struct FVarBagPage_ {
    FPagedMemoryPage fBase;
};

struct FVarBagHolder_ {
    sii_half fHolderSize;
    sii_half fOffsetInPage; /* The lower 3bits are used the flags. So FVarBag_STRUCT_ALIGN must be 8 multiples. */
};

struct FVarBagSmallFreeHolder_ {
    FVarBagHolder fBase;
    FVarBagSmallFreeHolder *fPrev, *fNext;
    sii_half fFreeHolderSize; /* Actually there is at the bottom of holder. */
};

struct FVarBagMediumFreeHolder_ {
    FVarBagHolder fBase;
    FVarBagMediumFreeHolder *fPrev, *fNext, *fParent, *fLeft, *fRight;
    sii_half fFreeHolderSize; /* Actually there is at the bottom of holder. */
};

#ifdef SII_CONFIG_DEBUG

typedef struct FVarBagBackTraceItem_ FVarBagBackTraceItem;
struct FVarBagBackTraceItem_ {
    sii_int fHash;
    FVarBagBackTraceItem *fParent, *fLeft, *fRight;
    FVarBagHolder *fHolder;
    sii_int fHolderSize;
    sii_int fBufferSize;
    void *fBuffer[1]; /* It's valiable length. */
};

sii_enum (FVarBagIter_EType) {
    FVarBagIter_TYPE_INVAL,
    FVarBagIter_TYPE_PAGE,
    FVarBagIter_TYPE_FREE_HOLDER,
    FVarBagIter_TYPE_USED_HOLDER,

    FVarBagIter_NTYPES
};

struct FVarBagIter_ {
    FVarBagIter_EType fType;
    sii_int fSize;
    void *fPageOrHolder;
    sii_bool fInPage;
};
typedef struct FVarBagIter_ FVarBagIter;

typedef void (*FVarBag_AllocFailureNotifyProc)(FVarBag *self, sii_opaque in_userdata);

#endif

struct FVarBag_ {
    FPagedMemory fPagedMemory;
    sii_word fSmallListBitmap;
    FVarBagSmallFreeHolder *fSmallListFirst[FVarBag_SMALL_FREE_HOLDER_LISTS];
    FVarBagMediumFreeHolder *fMediumTreeRoot;
#ifdef SII_CONFIG_DEBUG
    FVarBagBackTraceItem *fBackTraceItemTreeRoot;
    FVarBag_AllocFailureNotifyProc fAllocFailureNotifyProc;
    sii_opaque fAllocFailureUserData;
    sii_int fAllocFailureCount;
#endif
};

#define FVarBag_FreeAllHolders_(self) FPagedMemory_DeleteAllPages(&(self)->fPagedMemory)

sii_bool FVarBag_Initialize(FVarBag *self);
void FVarBag_Finalize(FVarBag *self);
void *FVarBag_AllocHolder(FVarBag *self, sii_int in_item_header_size, sii_int in_item_size);
void * FVarBag_ReallocHolder(FVarBag *self, void *in_cur_holder, sii_int in_item_header_size, sii_int in_cur_item_size, sii_int in_new_item_size);
void FVarBag_FreeHolder(FVarBag *self, void *in_holder);
sii_int FVarBag_GetHolderSize(FVarBag *self, void *in_holder);
#ifdef SII_CONFIG_LOOM
#ifdef SLIM_CONFIG_LOOM_MEMORY_DEBUG /* disable for speeding up LOOM debug */
#ifdef SII_CONFIG_DEBUG
void FVarBag_FreeAllHolders(FVarBag *self);
#else
#define FVarBag_FreeAllHolders(self) FVarBag_FreeAllHolders_(self)
#endif
#else
#define FVarBag_FreeAllHolders(self) FVarBag_FreeAllHolders_(self)
#endif
#endif

#ifdef SII_CONFIG_DEBUG

/* debugging utilities */

void FVarBag_IterHead(FVarBag *self, FVarBagIter *out_iter);
void FVarBag_IterHeadInPage(FVarBag *self, FVarBagHolder *in_holder, FVarBagIter *out_iter);
sii_bool FVarBag_IterValid(FVarBag *self, FVarBagIter *in_iter);
void FVarBag_IterNext(FVarBag *self, FVarBagIter *inout_iter);
FVarBagIter_EType FVarBag_IterPeekType(FVarBag *self, FVarBagIter *in_iter);
sii_int FVarBag_IterPeekSize(FVarBag *self, FVarBagIter *in_iter);
FVarBagPage *FVarBag_IterPeekPage(FVarBag *self, FVarBagIter *in_iter);
FVarBagHolder *FVarBag_IterPeekHolder(FVarBag *self, FVarBagIter *in_iter);
void FVarBag_SetAllocFailure(FVarBag *self, sii_int in_count, FVarBag_AllocFailureNotifyProc in_proc, sii_opaque in_userdata);

#endif


/*      */
/* FBag */
/*      */

typedef struct FBag_ FBag;
typedef struct FBagHolder_ FBagHolder;

struct FBagHolder_ {
    FVarBagHolder fBase;
    sii_opaque fUserData;
};

struct FBag_ {
    FVarBag *fVarBag;
};

#define FBag_HOLDER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FBagHolder), FVarBag_STRUCT_ALIGN))

#define FBag_DeleteItem_(self, item) FVarBag_FreeHolder((self)->fVarBag, FBag_ItemToHolder(self, item))
#define FBag_HolderToItem_(self, holder) sii_reint_cast(void *, SII_PTR_BYTEINCR(holder, FBag_HOLDER_SIZE))
#define FBag_ItemToHolder_(self, item) sii_reint_cast(FBagHolder *, SII_PTR_BYTEDECR(item, FBag_HOLDER_SIZE))
#define FBag_GetItemUserData_(self, item) (FBag_ItemToHolder(self, item)->fUserData)
#define FBag_SetItemUserData_(self, item, data) ((void)(FBag_ItemToHolder(self, item)->fUserData = (data)))
#define FBag_GetItemHolderSize_(self, item) FVarBag_GetHolderSize((self)->fVarBag, FBag_ItemToHolder(self, item))
#define FBag_GetItemSize_(self, item) (FBag_GetItemHolderSize(self, item) - FBag_HOLDER_SIZE)

sii_bool FBag_Initialize(FBag *in_obj, FVarBag *in_varbag);
void FBag_Finalize(FBag *self);
void *FBag_NewItem(FBag *self, sii_int in_item_size);
void *FBag_ResizeItem(FBag *self, void *in_cur_item, sii_int in_cur_item_size, sii_int in_new_item_size);
#ifdef SII_CONFIG_LOOM
#ifdef SLIM_CONFIG_LOOM_MEMORY_DEBUG /* disable for speeding up LOOM debug */
#ifdef SII_CONFIG_DEBUG
void FBag_DeleteItem(FBag *self, void *in_item);
void *FBag_HolderToItem(FBag *self, FBagHolder *in_holder);
FBagHolder *FBag_ItemToHolder(FBag *self, void *in_item);
sii_opaque FBag_GetItemUserData(FBag *self, void *in_item);
void FBag_SetItemUserData(FBag *self, void *in_item, sii_opaque in_data);
sii_int FBag_GetItemHolderSize(FBag *self, void *in_item);
sii_int FBag_GetItemSize(FBag *self, void *in_item);
#else
#define FBag_DeleteItem(self, item) FBag_DeleteItem_(self, item)
#define FBag_HolderToItem(self, holder) FBag_HolderToItem_(self, holder)
#define FBag_ItemToHolder(self, item) FBag_ItemToHolder_(self, item)
#define FBag_GetItemUserData(self, item) FBag_GetItemUserData_(self, item)
#define FBag_SetItemUserData(self, item, data) FBag_SetItemUserData_(self, item, data)
#define FBag_GetItemHolderSize(self, item) FBag_GetItemHolderSize_(self, item)
#define FBag_GetItemSize(self, item) FBag_GetItemSize_(self, item)
#endif
#else
#define FBag_DeleteItem(self, item) FBag_DeleteItem_(self, item)
#define FBag_HolderToItem(self, holder) FBag_HolderToItem_(self, holder)
#define FBag_ItemToHolder(self, item) FBag_ItemToHolder_(self, item)
#define FBag_GetItemUserData(self, item) FBag_GetItemUserData_(self, item)
#define FBag_SetItemUserData(self, item, data) FBag_SetItemUserData_(self, item, data)
#define FBag_GetItemHolderSize(self, item) FBag_GetItemHolderSize_(self, item)
#define FBag_GetItemSize(self, item) FBag_GetItemSize_(self, item)
#endif
#endif


/*       */
/* FTree */
/*       */

typedef struct FTree_ FTree;
typedef struct FTreeHolder_ FTreeHolder;
typedef void (*FTree_TidyItemProc)(FTree *in_tree, void *in_item, sii_opaque in_arg);

struct FTreeHolder_ {
    FVarBagHolder fBase;
    FTreeHolder *fNext, *fPrev, *fParent, *fFirstChild;
    sii_opaque fUserData;
};

struct FTree_ {
    FVarBag *fVarBag;
    void *fRootItem;
};

#define FTree_HOLDER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FTreeHolder), FVarBag_STRUCT_ALIGN))

#define FTree_DeleteItem_(self, item) ((void)FVarBag_FreeHolder((self)->fVarBag, FTree_ItemToHolder(self, item)))
#define FTree_HolderToItem_(self, holder) sii_reint_cast(void *, SII_PTR_BYTEINCR(holder, FTree_HOLDER_SIZE))
#define FTree_ItemToHolder_(self, item) sii_reint_cast(FTreeHolder *, SII_PTR_BYTEDECR(item, FTree_HOLDER_SIZE))
#define FTree_GetItemUserData_(self, item) (FTree_ItemToHolder(self, item)->fUserData)
#define FTree_SetItemUserData_(self, item, data) ((void)(FTree_ItemToHolder(self, item)->fUserData = (data)))
#define FTree_SetRoot_(self, item) ((void)((self)->fRootItem = (item)))
#define FTree_Root_(self) ((self)->fRootItem)
#define FTree_ChainChildLast_(self, parent, item) FTree_ChainChildBefore(self, parent, sii_nil, item)
#define FTree_ChainChildFirst_(self, parent, item) FTree_ChainChildAfter(self, parent, sii_nil, item)
#define FTree_GetItemHolderSize_(self, item) FVarBag_GetHolderSize((self)->fVarBag, FTree_ItemToHolder(self, item))
#define FTree_GetItemSize_(self, item) (FTree_GetItemHolderSize(self, item) - FTree_HOLDER_SIZE)

sii_bool FTree_Initialize(FTree *in_obj, FVarBag *in_varbag);
void FTree_Finalize(FTree *self);
void *FTree_NewItem(FTree *self, sii_int in_item_size);
void *FTree_ResizeItem(FTree *self, void *in_cur_item, sii_int in_cur_item_size, sii_int in_new_item_size);
void FTree_ChainChildAfter(FTree *self, void *in_parent, void *in_after_this, void *in_item);
void FTree_ChainChildBefore(FTree *self, void *in_parent, void *in_before_this, void *in_item);
void FTree_Unchain(FTree *self, void *in_item);
void *FTree_Next(FTree *self, void *in_item);
void *FTree_Prev(FTree *self, void *in_item);
void *FTree_Parent(FTree *self, void *in_item);
void *FTree_FirstChild(FTree *self, void *in_item);
void *FTree_LastChild(FTree *self, void *in_item);
sii_int FTree_CountChildren(FTree *self, void *in_item);
void FTree_DeleteDescendantItems(FTree *self, void *in_item, FTree_TidyItemProc in_proc, sii_opaque in_arg);
#ifdef SII_CONFIG_LOOM
#ifdef SLIM_CONFIG_LOOM_MEMORY_DEBUG /* disable for speeding up LOOM debug */
#ifdef SII_CONFIG_DEBUG
void FTree_DeleteItem(FTree *self, void *in_item);
void *FTree_HolderToItem(FTree *self, FTreeHolder *in_holder);
FTreeHolder *FTree_ItemToHolder(FTree *self, void *in_item);
sii_opaque FTree_GetItemUserData(FTree *self, void *in_item);
void FTree_SetItemUserData(FTree *self, void *in_item, sii_opaque in_data);
void FTree_SetRoot(FTree *self, void *in_item);
void *FTree_Root(FTree *self);
void FTree_ChainChildLast(FTree *self, void *in_parent, void *in_item);
void FTree_ChainChildFirst(FTree *self, void *in_parent, void *in_item);
sii_int FTree_GetItemHolderSize(FTree *self, void *in_item);
sii_int FTree_GetItemSize(FTree *self, void *in_item);
#else
#define FTree_DeleteItem(self, item) FTree_DeleteItem_(self, item)
#define FTree_HolderToItem(self, holder) FTree_HolderToItem_(self, holder)
#define FTree_ItemToHolder(self, item) FTree_ItemToHolder_(self, item)
#define FTree_GetItemUserData(self, item) FTree_GetItemUserData_(self, item)
#define FTree_SetItemUserData(self, item, data) FTree_SetItemUserData_(self, item, data)
#define FTree_SetRoot(self, item) FTree_SetRoot_(self, item)
#define FTree_Root(self) FTree_Root_(self)
#define FTree_ChainChildLast(self, parent, item) FTree_ChainChildLast_(self, parent, item)
#define FTree_ChainChildFirst(self, parent, item) FTree_ChainChildFirst_(self, parent, item)
#define FTree_GetItemHolderSize(self, item) FTree_GetItemHolderSize_(self, item)
#define FTree_GetItemSize(self, item) FTree_GetItemSize_(self, item)
#endif
#else
#define FTree_DeleteItem(self, item) FTree_DeleteItem_(self, item)
#define FTree_HolderToItem(self, holder) FTree_HolderToItem_(self, holder)
#define FTree_ItemToHolder(self, item) FTree_ItemToHolder_(self, item)
#define FTree_GetItemUserData(self, item) FTree_GetItemUserData_(self, item)
#define FTree_SetItemUserData(self, item, data) FTree_SetItemUserData_(self, item, data)
#define FTree_SetRoot(self, item) FTree_SetRoot_(self, item)
#define FTree_Root(self) FTree_Root_(self)
#define FTree_ChainChildLast(self, parent, item) FTree_ChainChildLast_(self, parent, item)
#define FTree_ChainChildFirst(self, parent, item) FTree_ChainChildFirst_(self, parent, item)
#define FTree_GetItemHolderSize(self, item) FTree_GetItemHolderSize_(self, item)
#define FTree_GetItemSize(self, item) FTree_GetItemSize_(self, item)
#endif
#endif

struct FTreeTraverse_ {
    void *fItem;
    sii_short fDirection;
    sii_bool fVisited;
};
typedef struct FTreeTraverse_ FTreeTraverse;

void FTreeTraverse_Initialize(FTreeTraverse *self, void *in_item, sii_int in_dir);
sii_bool FTreeTraverse_Visited(FTreeTraverse *self, void *in_item, sii_int in_dir);
sii_int FTreeTraverse_Next(FTreeTraverse *self, FTree *in_tree, void **out_item, sii_int *out_dir);
sii_int FTreeTraverse_Prev(FTreeTraverse *self, FTree *in_tree, void **out_item, sii_int *out_dir);
void FTreeTraverse_LastVisited(FTreeTraverse *self, void **out_item, sii_int *out_dir);
void FTreeTraverse_SkipDescendants(FTreeTraverse *self);
void FTreeTraverse_SkipSiblings(FTreeTraverse *self, void *in_parent);


/*       */
/* FList */
/*       */

typedef struct FList_ FList;
typedef struct FListHolder_ FListHolder;

struct FListHolder_ {
    FVarBagHolder fBase;
    FListHolder *fNext, *fPrev;
    sii_opaque fUserData;
};

struct FList_ {
    FVarBag *fVarBag;
    FListHolder fSentinel;
};

#define FList_HOLDER_SIZE sii_numeric_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FListHolder), FVarBag_STRUCT_ALIGN))

#define FList_HolderToItem_(self, holder) sii_reint_cast(void *, SII_PTR_BYTEINCR(holder, FList_HOLDER_SIZE))
#define FList_ItemToHolder_(self, item) sii_reint_cast(FListHolder *, SII_PTR_BYTEDECR(item, FList_HOLDER_SIZE))
#define FList_GetItemUserData_(self, item) (FList_ItemToHolder(self, item)->fUserData)
#define FList_SetItemUserData_(self, item, data) ((void)(FList_ItemToHolder(self, item)->fUserData = (data)))
#define FList_IsEmpty_(self) ((self)->fSentinel.fNext == &(self)->fSentinel)
#define FList_Append_(self, item) FList_ChainBefore(self, sii_nil, item)
#define FList_Prepend_(self, item) FList_ChainAfter(self, sii_nil, item)
#define FList_GetItemHolderSize_(self, item) FVarBag_GetHolderSize((self)->fVarBag, FList_ItemToHolder(self, item))
#define FList_GetItemSize_(self, item) (FList_GetItemHolderSize(self, item) - FList_HOLDER_SIZE)

sii_bool FList_Initialize(FList *self, FVarBag *in_varbag);
void FList_Finalize(FList *self);
void *FList_NewItem(FList *self, sii_int in_item_size);
void *FList_ResizeItem(FList *self, void *in_cur_item, sii_int in_cur_item_size, sii_int in_new_item_size);
void FList_ChainAfter(FList *self, void *in_after_this, void *in_item);
void FList_ChainBefore(FList *self, void *in_before_this, void *in_item);
void FList_Unchain(FList *self, void *in_item);
void *FList_Next(FList *self, void *in_item);
void *FList_Prev(FList *self, void *in_item);
void *FList_First(FList *self);
void *FList_Last(FList *self);
void FList_DeleteItem(FList *self, void *in_item);
void FList_MakeEmpty(FList *self);
#ifdef SII_CONFIG_LOOM
#ifdef SLIM_CONFIG_LOOM_MEMORY_DEBUG /* disable for speeding up LOOM debug */
#ifdef SII_CONFIG_DEBUG
void *FList_HolderToItem(FList *self, FListHolder *in_holder);
FListHolder *FList_ItemToHolder(FList *self, void *in_item);
sii_opaque FList_GetItemUserData(FList *self, void *in_item);
void FList_SetItemUserData(FList *self, void *in_item, sii_opaque in_data);
sii_bool FList_IsEmpty(FList *self);
void FList_Append(FList *self, void *in_item);
void FList_Prepend(FList *self, void *in_item);
sii_int FList_GetItemHolderSize(FList *self, void *in_item);
sii_int FList_GetItemSize(FList *self, void *in_item);
#else
#define FList_HolderToItem(self, holder) FList_HolderToItem_(self, holder)
#define FList_ItemToHolder(self, item) FList_ItemToHolder_(self, item)
#define FList_GetItemUserData(self, item) FList_GetItemUserData_(self, item)
#define FList_SetItemUserData(self, item, data) FList_SetItemUserData_(self, item, data)
#define FList_IsEmpty(self) FList_IsEmpty_(self)
#define FList_Append(self, item) FList_Append_(self, item)
#define FList_Prepend(self, item) FList_Prepend_(self, item)
#define FList_GetItemHolderSize(self, item) FList_GetItemHolderSize_(self, item)
#define FList_GetItemSize(self, item) FList_GetItemSize_(self, item)
#endif
#else
#define FList_HolderToItem(self, holder) FList_HolderToItem_(self, holder)
#define FList_ItemToHolder(self, item) FList_ItemToHolder_(self, item)
#define FList_GetItemUserData(self, item) FList_GetItemUserData_(self, item)
#define FList_SetItemUserData(self, item, data) FList_SetItemUserData_(self, item, data)
#define FList_IsEmpty(self) FList_IsEmpty_(self)
#define FList_Append(self, item) FList_Append_(self, item)
#define FList_Prepend(self, item) FList_Prepend_(self, item)
#define FList_GetItemHolderSize(self, item) FList_GetItemHolderSize_(self, item)
#define FList_GetItemSize(self, item) FList_GetItemSize_(self, item)
#endif
#endif


/*                                                                                              */
/* FVarBagHashMap : Yet another implementation of FHashMap.                                     */
/* It uses FVarBag to allocate FVarBagHashTableHolder and FVarBagHashPairHolder.                */
/* Ugh!: Maybe current FHashMap will be removed and FVarBagHashMap will be renamed to FHashMap. */
/*                                                                                              */

struct FVarBagHashPair_ {
    void *fItemKey;
    void *fValue;
};
typedef struct FVarBagHashPair_ FVarBagHashPair;

typedef struct FVarBagHashPairHolder_ FVarBagHashPairHolder;
struct FVarBagHashPairHolder_ {
    FVarBagHolder fBase;
    sii_int fHashCode;
    FVarBagHashPairHolder *fPrev, *fNext;
    FVarBagHashPair fHashPair;
};

typedef sii_int (*FVarBagHashMapTraits_HashCodeProc)(void *in_key);
typedef sii_bool (*FVarBagHashMapTraits_EqualProc)(void *in_key0, void *in_key1);
typedef void (*FVarBagHashMapTraits_UseUnuseProc)(void *in_data);

struct FVarBagHashMapTraits_ {
    FVarBagHashMapTraits_HashCodeProc fHashCodeByItemKeyProc; /* sii_nil is NOT permitted */
    FVarBagHashMapTraits_HashCodeProc fHashCodeByArgKeyProc;  /* ditto */
    FVarBagHashMapTraits_EqualProc fEqualByItemKeyProc;       /* ditto */
    FVarBagHashMapTraits_EqualProc fEqualByArgKeyProc;        /* ditto */
    FVarBagHashMapTraits_UseUnuseProc fUseItemKeyProc;        /* sii_nil is permitted */
    FVarBagHashMapTraits_UseUnuseProc fUnuseItemKeyProc;      /* ditto */
    FVarBagHashMapTraits_UseUnuseProc fUseValueProc;          /* ditto */
    FVarBagHashMapTraits_UseUnuseProc fUnuseValueProc;        /* ditto */
};
typedef struct FVarBagHashMapTraits_ FVarBagHashMapTraits;

struct FVarBagHashTableHolder_ {
    FVarBagHolder fBase;
    sii_int fHashTableSize;
    FVarBagHashPairHolder *fHashTable[1]; /* It's variable length. */
};
typedef struct FVarBagHashTableHolder_ FVarBagHashTableHolder;

struct FVarBagHashMap_ {
    FVarBag *fVarBag;
    SII_ROM FVarBagHashMapTraits *fTraits;
    FVarBagHashTableHolder *fHashTableHolder;
#ifdef SII_CONFIG_DEBUG
    sii_bool fIterDarty;
#endif
};
typedef struct FVarBagHashMap_ FVarBagHashMap;

struct FVarBagHashMapIter_ {
    sii_int fHashTableIndex;
    FVarBagHashPairHolder *fHashPairHolder;
};
typedef struct FVarBagHashMapIter_ FVarBagHashMapIter;

#define FVarBagHashMap_Find(self, arg_key) FVarBagHashMap_FindByArgKey(self, arg_key)     /* Ugh!: for backward compatibility, should delete it if possible */
#define FVarBagHashMap_Remove(self, arg_key) FVarBagHashMap_RemoveByArgKey(self, arg_key) /* Ugh!: ditto */

#define FVarBagHashMap_FindByItemKey_(self, item_key) FVarBagHashMap_FindByXXXKey(self, item_key, sii_false)
#define FVarBagHashMap_FindByArgKey_(self, arg_key) FVarBagHashMap_FindByXXXKey(self, arg_key, sii_true)
#define FVarBagHashMap_RemoveByItemKey_(self, item_key) FVarBagHashMap_RemoveHashPair(self, FVarBagHashMap_FindByItemKey(self, item_key))
#define FVarBagHashMap_RemoveByArgKey_(self, arg_key) FVarBagHashMap_RemoveHashPair(self, FVarBagHashMap_FindByArgKey(self, arg_key))
#define FVarBagHashMap_IterValid_(self, iter) ((iter)->fHashPairHolder != sii_nil)
#define FVarBagHashMap_IterPeekHashPairHolder_(self, iter) ((iter)->fHashPairHolder)
#define FVarBagHashMap_IterPeekHashPair_(self, iter) (&FVarBagHashMap_IterPeekHashPairHolder(self, iter)->fHashPair)

sii_bool FVarBagHashMap_Initialize(FVarBagHashMap *self, FVarBag *in_varbag, SII_ROM FVarBagHashMapTraits *in_traits, sii_int in_hash_table_size);
void FVarBagHashMap_Finalize(FVarBagHashMap *self);
sii_bool FVarBagHashMap_Insert(FVarBagHashMap *self, void *in_item_key, void *in_value);
FVarBagHashPair *FVarBagHashMap_FindByXXXKey(FVarBagHashMap *self, void *in_key, sii_bool in_key_is_arg);
void FVarBagHashMap_RemoveHashPair(FVarBagHashMap *self, FVarBagHashPair *in_pair);
void FVarBagHashMap_IterHead(FVarBagHashMap *self, FVarBagHashMapIter *out_iter);
void FVarBagHashMap_IterNext(FVarBagHashMap *self, FVarBagHashMapIter *inout_iter);
void FVarBagHashMap_IterRemove(FVarBagHashMap *self, FVarBagHashMapIter *inout_iter);
#ifdef SII_CONFIG_DEBUG
FVarBagHashPair *FVarBagHashMap_FindByItemKey(FVarBagHashMap *self, void *in_item_key);
FVarBagHashPair *FVarBagHashMap_FindByArgKey(FVarBagHashMap *self, void *in_arg_key);
void FVarBagHashMap_RemoveByItemKey(FVarBagHashMap *self, void *in_item_key);
void FVarBagHashMap_RemoveByArgKey(FVarBagHashMap *self, void *in_arg_key);
sii_bool FVarBagHashMap_IterValid(FVarBagHashMap *self, FVarBagHashMapIter *in_iter);
FVarBagHashPairHolder *FVarBagHashMap_IterPeekHashPairHolder(FVarBagHashMap *self, FVarBagHashMapIter *in_iter);
FVarBagHashPair *FVarBagHashMap_IterPeekHashPair(FVarBagHashMap *self, FVarBagHashMapIter *in_iter);
#else
#define FVarBagHashMap_FindByItemKey(self, item_key) FVarBagHashMap_FindByItemKey_(self, item_key)
#define FVarBagHashMap_FindByArgKey(self, arg_key) FVarBagHashMap_FindByArgKey_(self, arg_key)
#define FVarBagHashMap_RemoveByItemKey(self, item_key) FVarBagHashMap_RemoveByItemKey_(self, item_key)
#define FVarBagHashMap_RemoveByArgKey(self, arg_key) FVarBagHashMap_RemoveByArgKey_(self, arg_key)
#define FVarBagHashMap_IterValid(self, iter) FVarBagHashMap_IterValid_(self, iter)
#define FVarBagHashMap_IterPeekHashPairHolder(self, iter) FVarBagHashMap_IterPeekHashPairHolder_(self, iter)
#define FVarBagHashMap_IterPeekHashPair(self, iter) FVarBagHashMap_IterPeekHashPair_(self, iter)
#endif


/*                                                                 */
/* FBinTreeHashMap : Yet another implementation of FVarBagHashMap. */
/* It uses the binary tree algorithm as hash pair's chains.        */
/*                                                                 */

struct FBinTreeHashPair_ {
    void *fItemKey;
    void *fValue;
};
typedef struct FBinTreeHashPair_ FBinTreeHashPair;

typedef struct FBinTreeHashPairHolder_ FBinTreeHashPairHolder;
struct FBinTreeHashPairHolder_ {
    FVarBagHolder fBase;
    sii_int fHashCode;
    FBinTreeHashPairHolder *fParent, *fLeft, *fRight;
    FBinTreeHashPair fHashPair;
};

typedef sii_int (*FBinTreeHashMapTraits_HashCodeProc)(void *in_key);
typedef sii_bool (*FBinTreeHashMapTraits_EqualProc)(void *in_key0, void *in_key1);
typedef void (*FBinTreeHashMapTraits_UseUnuseProc)(void *in_data);

struct FBinTreeHashMapTraits_ {
    FBinTreeHashMapTraits_HashCodeProc fHashCodeByItemKeyProc; /* sii_nil is NOT permitted */
    FBinTreeHashMapTraits_HashCodeProc fHashCodeByArgKeyProc;  /* ditto */
    FBinTreeHashMapTraits_EqualProc fEqualByItemKeyProc;       /* ditto */
    FBinTreeHashMapTraits_EqualProc fEqualByArgKeyProc;        /* ditto */
    FBinTreeHashMapTraits_UseUnuseProc fUseItemKeyProc;        /* sii_nil is permitted */
    FBinTreeHashMapTraits_UseUnuseProc fUnuseItemKeyProc;      /* ditto */
    FBinTreeHashMapTraits_UseUnuseProc fUseValueProc;          /* ditto */
    FBinTreeHashMapTraits_UseUnuseProc fUnuseValueProc;        /* ditto */
};
typedef struct FBinTreeHashMapTraits_ FBinTreeHashMapTraits;

struct FBinTreeHashTableHolder_ {
    FVarBagHolder fBase;
    sii_int fHashTableSize;
    FBinTreeHashPairHolder *fHashTable[1]; /* It's variable length. */
};
typedef struct FBinTreeHashTableHolder_ FBinTreeHashTableHolder;

struct FBinTreeHashMap_ {
    FVarBag *fVarBag;
    SII_ROM FBinTreeHashMapTraits *fTraits;
    FBinTreeHashTableHolder *fHashTableHolder;
#ifdef SII_CONFIG_DEBUG
    sii_bool fIterDarty;
#endif
};
typedef struct FBinTreeHashMap_ FBinTreeHashMap;

struct FBinTreeHashMapIter_ {
    sii_int fHashTableIndex;
    FBinTreeHashPairHolder *fHashPairHolder;
};
typedef struct FBinTreeHashMapIter_ FBinTreeHashMapIter;

#define FBinTreeHashMap_Find(self, arg_key) FBinTreeHashMap_FindByArgKey(self, arg_key)     /* Ugh!: for backward compatibility, should delete it if possible */
#define FBinTreeHashMap_Remove(self, arg_key) FBinTreeHashMap_RemoveByArgKey(self, arg_key) /* Ugh!: ditto */

#define FBinTreeHashMap_FindByItemKey_(self, item_key) FBinTreeHashMap_FindByXXXKey(self, item_key, sii_false)
#define FBinTreeHashMap_FindByArgKey_(self, arg_key) FBinTreeHashMap_FindByXXXKey(self, arg_key, sii_true)
#define FBinTreeHashMap_RemoveByItemKey_(self, item_key) FBinTreeHashMap_RemoveHashPair(self, FBinTreeHashMap_FindByItemKey(self, item_key))
#define FBinTreeHashMap_RemoveByArgKey_(self, arg_key) FBinTreeHashMap_RemoveHashPair(self, FBinTreeHashMap_FindByArgKey(self, arg_key))
#define FBinTreeHashMap_IterValid_(self, iter) ((iter)->fHashPairHolder != sii_nil)
#define FBinTreeHashMap_IterPeekHashPairHolder_(self, iter) ((iter)->fHashPairHolder)
#define FBinTreeHashMap_IterPeekHashPair_(self, iter) (&FBinTreeHashMap_IterPeekHashPairHolder(self, iter)->fHashPair)

sii_bool FBinTreeHashMap_Initialize(FBinTreeHashMap *self, FVarBag *in_varbag, SII_ROM FBinTreeHashMapTraits *in_traits, sii_int in_hash_table_size);
void FBinTreeHashMap_Finalize(FBinTreeHashMap *self);
sii_bool FBinTreeHashMap_Insert(FBinTreeHashMap *self, void *in_item_key, void *in_value);
FBinTreeHashPair *FBinTreeHashMap_FindByXXXKey(FBinTreeHashMap *self, void *in_key, sii_bool in_key_is_arg);
void FBinTreeHashMap_RemoveHashPair(FBinTreeHashMap *self, FBinTreeHashPair *in_pair);
void FBinTreeHashMap_IterHead(FBinTreeHashMap *self, FBinTreeHashMapIter *out_iter);
void FBinTreeHashMap_IterNext(FBinTreeHashMap *self, FBinTreeHashMapIter *inout_iter);
void FBinTreeHashMap_IterRemove(FBinTreeHashMap *self, FBinTreeHashMapIter *inout_iter);
#ifdef SII_CONFIG_DEBUG
FBinTreeHashPair *FBinTreeHashMap_FindByItemKey(FBinTreeHashMap *self, void *in_item_key);
FBinTreeHashPair *FBinTreeHashMap_FindByArgKey(FBinTreeHashMap *self, void *in_arg_key);
void FBinTreeHashMap_RemoveByItemKey(FBinTreeHashMap *self, void *in_item_key);
void FBinTreeHashMap_RemoveByArgKey(FBinTreeHashMap *self, void *in_arg_key);
sii_bool FBinTreeHashMap_IterValid(FBinTreeHashMap *self, FBinTreeHashMapIter *in_iter);
FBinTreeHashPairHolder *FBinTreeHashMap_IterPeekHashPairHolder(FBinTreeHashMap *self, FBinTreeHashMapIter *in_iter);
FBinTreeHashPair *FBinTreeHashMap_IterPeekHashPair(FBinTreeHashMap *self, FBinTreeHashMapIter *in_iter);
#else
#define FBinTreeHashMap_FindByItemKey(self, item_key) FBinTreeHashMap_FindByItemKey_(self, item_key)
#define FBinTreeHashMap_FindByArgKey(self, arg_key) FBinTreeHashMap_FindByArgKey_(self, arg_key)
#define FBinTreeHashMap_RemoveByItemKey(self, item_key) FBinTreeHashMap_RemoveByItemKey_(self, item_key)
#define FBinTreeHashMap_RemoveByArgKey(self, arg_key) FBinTreeHashMap_RemoveByArgKey_(self, arg_key)
#define FBinTreeHashMap_IterValid(self, iter) FBinTreeHashMap_IterValid_(self, iter)
#define FBinTreeHashMap_IterPeekHashPairHolder(self, iter) FBinTreeHashMap_IterPeekHashPairHolder_(self, iter)
#define FBinTreeHashMap_IterPeekHashPair(self, iter) FBinTreeHashMap_IterPeekHashPair_(self, iter)
#endif


/*                                                                                              */
/* FHashMap                                                                                     */
/* Ugh!: Maybe current FHashMap will be removed and FVarBagHashMap will be renamed to FHashMap. */
/*                                                                                              */

struct FHashPair_ {
    void *fItemKey;
    void *fValue;
};
typedef struct FHashPair_ FHashPair;

typedef struct FHashPairBagHolder_ FHashPairBagHolder;
struct FHashPairBagHolder_ {
    FHashPair fHashPair;
    FHashPairBagHolder *fNext;
};

struct FHashPairBag_ {
    sii_int fTableSize;
    FHashPairBagHolder **fTable;
};
typedef struct FHashPairBag_ FHashPairBag;

struct FHashMapTraits_ {
    sii_int (*fHashCodeByItemKeyProc)(void *in_item_key);                     /* sii_nil is NOT permitted */
    sii_int (*fHashCodeByArgKeyProc)(void *in_arg_key);                       /* ditto */
    sii_bool (*fEqualByItemKeyProc)(void *in_item_key0, void *in_item_key1);  /* ditto */
    sii_bool (*fEqualByArgKeyProc)(void *in_item_key, void *in_arg_key);      /* ditto */
    void (*fUseItemKeyProc)(void *in_item_key);                               /* sii_nil is permitted */
    void (*fUnuseItemKeyProc)(void *in_item_key);                             /* ditto */
    void (*fDeleteItemKeyProc)(void *in_item_key);                            /* ditto */
    void (*fUseValueProc)(void *in_value);                                    /* ditto */
    void (*fUnuseValueProc)(void *in_value);                                  /* ditto */
    void (*fDeleteValueProc)(void *in_value);                                 /* ditto */
};
typedef struct FHashMapTraits_ FHashMapTraits;

struct FHashMap_ {
    FHashMapTraits *fTraits;
    FHashPairBag fBag;
};
typedef struct FHashMap_ FHashMap;

sii_bool FHashMap_Initialize(FHashMap *self, FHashMapTraits *in_traits, sii_int in_initial_size);
void FHashMap_Finalize(FHashMap *self);
FHashPair *FHashMap_FindByItemKey(FHashMap *self, void *in_item_key, sii_int *out_hash_index);
FHashPair *FHashMap_FindByArgKey(FHashMap *self, void *in_arg_key, sii_int *out_hash_index);
sii_bool FHashMap_Insert(FHashMap *self, void *in_item_key, void *in_value);
sii_bool FHashMap_Set(FHashMap *self, void *in_item_key, void *in_value);
void FHashMap_RemoveByItemKey(FHashMap *self, void *in_item_key);
void FHashMap_RemoveByArgKey(FHashMap *self, void *in_arg_key);
#define FHashMap_Find(self, arg_key) FHashMap_FindByArgKey(self, arg_key, sii_nil) /* Ugh!: for backward compatibility, should delete it if possible */
#define FHashMap_Remove(self, arg_key) FHashMap_RemoveByArgKey(self, arg_key)      /* Ugh!: ditto */

struct FHashMapIterator_ {
    FHashMap *fMap;
    sii_int fIndex;
    FHashPairBagHolder *fHolder;
};
typedef struct FHashMapIterator_ FHashMapIterator;

void FHashMapIterator_Initialize(FHashMapIterator *self, FHashMap *in_map);
void FHashMapIterator_Finalize(FHashMapIterator *self);
sii_bool FHashMapIterator_HasNext(FHashMapIterator *self);
void FHashMapIterator_Next(FHashMapIterator *self, void **out_item_key, void **out_value);

SII_END_C_LINKAGE

#endif
