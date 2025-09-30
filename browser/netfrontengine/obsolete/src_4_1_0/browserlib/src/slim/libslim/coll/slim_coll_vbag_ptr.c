/*
	slim_coll_vbag_ptr.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_POINTER_MEMNODE

slim_int
TPtrMemNode_GetOff(TPtrMemNode *self, void* in_addr, void** out_page)
{
	slim_int i, off;
	off = ((slim_word)in_addr & ((1<<SLIM_MEMORY_BLOG)-1));
	in_addr = (void*)((slim_word)in_addr & ~((1<<SLIM_MEMORY_BLOG)-1));
	for (i=0; i<self->fHandleSize; i++, off+=SLIM_MEMORY_BSIZE) {
		if (self->fPtrs[i] == in_addr) {
			*out_page = in_addr;
			return off;
		}
	}
	SLIM_ASSERT(slim_false);
	return 0;
}

#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
void
TPtrVarBag_VerifyPix(TPtrVarBag *self, slim_pix in_pix)
{
	void *page;
	slim_int off;
	void *addr;

	addr = TPtrVarBag_LockItem(self, in_pix);
	off = TPtrMemNode_GetOff(&(self)->fBase, addr, &page);
	TPtrMemNode_VerifyPix(&(self)->fBase, off);
	TPtrVarBag_UnlockItem(self, in_pix);
}

void
TPtrVarBag_VerifyPixOrNil(TPtrVarBag *self, slim_pix in_pix)
{
	if (in_pix == slim_pix_nil)
		return;

	TPtrVarBag_VerifyPix(self, in_pix);
}
#endif

/* API */

#define IN_PAGE_OFFSETOF(page, holder)  ( (slim_int)((slim_byte*)(holder) - (slim_byte*)(page)) )
#define FREE_HOLDER_ADDR(pointer, offset) ((TVarBagFreeHolder*)((slim_byte*)(pointer) + (offset)))
#define NEXT_FREE_NONE	(SLIM_COLL_ROUNDUP(SLIM_MEMORY_BSIZE + 1))

slim_bool
TPtrVarBag_InitializeX(TPtrVarBag *self, slim_int in_header_sz)
{
	if (!TPtrMemNode_Initialize(&self->fBase))
		return slim_false;
	self->fItems = 0;
	self->fHeaderSize = (slim_short)(SLIM_COLL_ROUNDUP(SLIM_COLL_ROUNDUP(in_header_sz) + SLIM_PTRVARBAG_SIZE_OF_HOLDERSIZE));
	self->fAllocHint = 0;
	self->fAllocHint2 = -1;
	self->fLastPage = 0;
#ifdef SLIM_CONFIG_DEBUG
	self->fAllocatedBytes = 0;
#endif
	return slim_true;
}

slim_bool
TPtrVarBag_Initialize(TPtrVarBag *self)
{
	slim_bool result;
	
	SLIM_FROM_PUSH(SLIM_COLL_FROM_VARBAG);
	result = TPtrVarBag_InitializeX(self, 0);
	SLIM_FROM_POP();
	return result;
}

void
TPtrVarBag_Finalize(TPtrVarBag *self)
{
	TPtrMemNode_Finalize(&self->fBase);
}

/*
	Allocate a new item holder and return pseudo index of it.
	The caller may fill the area pointed by out_holder.
	Note that returned pix is left located; the caller should unlocate the pix
*/
slim_pix
TPtrVarBag_AllocHolder(TPtrVarBag *self, slim_int in_item_size, void **out_holder)
{
	slim_int off, in_page_off, first_free_page, minimal_sz;
	slim_short *pOffset = slim_nil; /* point at fNextFree or fFirstFree indicating holders or 0 */
#if 0
	slim_handle h;
#endif
	TVarBagFreeHolder *holder, *alloc_holder;
	TVarBagPage *page;
	slim_bool check_hint;
	slim_pix pix = slim_nil;
	slim_short hint, free_holder_size = 0;

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* for debug, random alloc failure */
	if (slim_memory_debug_is_alloc_failure()) {
		TPtrMemNode_DebugNotifyAlloc(&self->fBase, 0, in_item_size);
		return slim_pix_nil;
	}
#endif
	
	minimal_sz = SLIM_MAX(self->fHeaderSize + SLIM_COLL_ROUNDUP(in_item_size), sizeof(TVarBagFreeHolder));
	if (minimal_sz > SLIM_MEMORY_BSIZE - SLIM_COLL_ROUNDUP(sizeof(TVarBagPage))) {
		SLIM_ASSERT_MSG(slim_false,	"TVarBag_AllocHolder(): Item size is too big.");
		return slim_pix_nil;
	}
	SLIM_ASSERT(in_item_size > 0);

	SLIM_ASSERT_MSG(SLIM_PTRVARBAG_VALID_PIX_SIZE(minimal_sz), "TPtrVarBag_AllocHolder(): Item size is invalid.");
	if (!SLIM_PTRVARBAG_VALID_PIX_SIZE(minimal_sz)) {
		return slim_pix_nil;
	}

	/* check if the bag is empty */

	if (self->fItems == 0){
		off = 0;
	do_alloc_page:
		/* Allocate a page at the offset of 'off' */
#if 0
		h = TPtrMemNode_ZeroAlloc(&self->fBase, off);
		if (h == slim_nil)
			return slim_pix_nil;
		page = slim_handle_locate(h);
#else
		page = TPtrMemNode_ZeroAlloc(&self->fBase, off);
		if (page == slim_nil)
			return slim_pix_nil;
#endif
		/* Create a big free holder */
		page->fFree = 1;
		in_page_off = SLIM_COLL_ROUNDUP(sizeof(TVarBagPage));
		page->fFirstFree = (slim_short)in_page_off;
		pOffset = &page->fFirstFree;
		holder = FREE_HOLDER_ADDR(page, in_page_off);
		holder->fHolderSize = (slim_short)(SLIM_MEMORY_BSIZE - in_page_off);
		holder->fNextFree = NEXT_FREE_NONE;
		SLIM_ASSERT(holder->fHolderSize >= self->fHeaderSize + sizeof(TVarBagFreeHolder));
		if (off > self->fLastPage)
			self->fLastPage = off;
	do_alloc_holder:
		/* Allocate a holder at 'holder' in 'page' whose offset is 'off' */
		SLIM_ASSERT(in_page_off == IN_PAGE_OFFSETOF(page, holder));
		SLIM_ASSERT(*pOffset == in_page_off);
		/* split the holder */
		if (holder->fHolderSize - minimal_sz > SLIM_MAX(sizeof(TVarBagFreeHolder), self->fHeaderSize)) {
			/* If two or more holders can be allocated, */
			/* split the free holder into two parts. */
			/* The former part is to remain a free holder */
			/* The latter part is to become a used holder */
			alloc_holder = FREE_HOLDER_ADDR(holder, holder->fHolderSize - minimal_sz);
			alloc_holder->fHolderSize = (slim_short)minimal_sz;
			holder->fHolderSize = (slim_short)(holder->fHolderSize - minimal_sz);
			free_holder_size = holder->fHolderSize;
			holder = alloc_holder;
		}else{
			/* If only one holder can be allocated, */
			SLIM_ASSERT(page->fFree > 0);
			SLIM_ASSERT(page->fFirstFree != NEXT_FREE_NONE);
			page->fFree--;
			/* Unlink 'holder' from the free holder list */
			*pOffset = holder->fNextFree;
		}
		*out_holder = holder;
		self->fItems++;
		hint = (slim_short)(off >> SLIM_MEMORY_BLOG);
		self->fAllocHint = hint;
		if (free_holder_size >= SLIM_MEMNODE_HINT2MINSIZE) {
			if ((self->fAllocHint2 == -1) || (self->fAllocHint2 > hint)) {
				self->fAllocHint2 = hint;
			}
		}

#ifdef SLIM_CONFIG_DEBUG
		self->fAllocatedBytes += minimal_sz;
#endif
		off += IN_PAGE_OFFSETOF(page, *out_holder);
		SLIM_ASSERT(SLIM_PTRVARBAG_VALID_PIX_OFFS(off));
		SLIM_ASSERT(SLIM_PTRVARBAG_VALID_PIX_SIZE(holder->fHolderSize));
		TPtrMemNode_DebugNotifyAlloc(&self->fBase, off, minimal_sz);
		TPtrMemNode_DebugNotifyLocate(&self->fBase, off, 1);
		SLIM_ASSERT((page->fFree == 0 && page->fFirstFree == NEXT_FREE_NONE) ||
					(page->fFree > 0 && page->fFirstFree != NEXT_FREE_NONE));
		/* normal return point */

		pix = TPtrVarBag_PixByHolder(self, holder);
		TPtrVarBag_SetHolderSizeByPix(self, pix, holder->fHolderSize);
		return pix;
	}

	/* search free holder around the bag,
	   1. alloc hint block
	   2. from 0 -> self->fLastPage
	*/
	off = self->fAllocHint << SLIM_MEMORY_BLOG;
	check_hint = slim_true;
	SLIM_ASSERT(off <= self->fLastPage);
	first_free_page = -1;
	while (off <= self->fLastPage){
#if 0
		h = TPtrMemNode_GetPageHandleAndCheck(&self->fBase, off);
		if (h){
			page = slim_handle_locate(h);
#else
		page = (void*)TPtrMemNode_GetPageHandleAndCheck(&self->fBase, off);
		if (page){
#endif
			SLIM_ASSERT(page->fFree >= 0);
			if (page->fFree > 0) {
				SLIM_ASSERT(page->fFirstFree != NEXT_FREE_NONE);
				in_page_off = page->fFirstFree;
				pOffset = &page->fFirstFree;
				for (;;) {
					SLIM_ASSERT(*pOffset < NEXT_FREE_NONE);
					holder = FREE_HOLDER_ADDR(page, in_page_off);
					if ((self->fAllocHint2 == -1) && (holder->fHolderSize >= SLIM_MEMNODE_HINT2MINSIZE)) {
						self->fAllocHint2 = (slim_short)(off >> SLIM_MEMORY_BLOG);
					}
					if (minimal_sz <= holder->fHolderSize){
						goto do_alloc_holder;
					}
					if (holder->fNextFree == NEXT_FREE_NONE)
						break;
					in_page_off = holder->fNextFree;
					pOffset = &holder->fNextFree;
				}/* end of while for holders */
			}
#if 0
			slim_handle_unlocate(h);
#endif
		}else if (first_free_page == -1){
			first_free_page = off;
			/* first_free_page is the offset of the first 'hole' page */
		}
		if (check_hint) {
			/* from 0 -> self->fLastPage */
			check_hint = slim_false;
			if (minimal_sz >= SLIM_MEMNODE_HINT2MINSIZE && self->fAllocHint2 != -1) {
				off = self->fAllocHint2 << SLIM_MEMORY_BLOG;
			} else {
				off = 0;
			}
			self->fAllocHint2 = -1;
		} else {
			off += SLIM_MEMORY_BSIZE;
		}
	}/* end of while for pages */
	
	if (first_free_page != -1) {
		off = first_free_page;
	}
	if(!SLIM_VARBAG_VALID_PIX_OFFS(off)){
		return slim_pix_nil;
	}
	goto do_alloc_page;
}

void
TPtrVarBag_FreeHolder(TPtrVarBag *self, slim_pix in_pix)
{
/*	slim_handle h; */
	TVarBagFreeHolder *prev, *holder, *next;
	TVarBagPage *page;
	slim_int position_off;
	slim_short prev_off, prev_size, *prev_next_ptr, holder_off, holder_size;
	slim_short hint, free_holder_off = 0, free_holder_size = 0;
	void* addr;

	holder_size = TPtrVarBag_HolderSizeByPix(self, in_pix);
	addr = TPtrVarBag_Locate(self, in_pix);
	holder_off = (slim_short)SLIM_POSITIVE_MOD(addr, SLIM_MEMORY_BSIZE);
	position_off = TPtrMemNode_GetOff(&self->fBase, addr, (void **)&page);

	self->fItems--; SLIM_ASSERT(self->fItems >= 0);
#if 0
	h = TPtrMemNode_GetPageHandle(&self->fBase, position_off);
	SLIM_ASSERT_MSG((slim_bool)h, "TPtrVarBag_FreeHolder(): Try to free the item that does not exist.");
	page = slim_handle_locate(h);
#else
	SLIM_ASSERT_MSG((slim_bool)page, "TPtrVarBag_FreeHolder(): Try to free the item that does not exist.");
#endif
	SLIM_ASSERT((page->fFree == 0 && page->fFirstFree == NEXT_FREE_NONE) ||
				(page->fFree > 0 && page->fFirstFree != NEXT_FREE_NONE));
	holder = FREE_HOLDER_ADDR(page, holder_off);

#ifdef SLIM_CONFIG_DEBUG
	self->fAllocatedBytes -= holder_size;
#endif

	/* search position where free holder should be inserted */
	/* sentinel 0 and NEXT_FREE_NONE guarantee existence of prev and next of free holder */
	SLIM_ASSERT(0 < holder_off);
	SLIM_ASSERT(holder_off < NEXT_FREE_NONE);
	prev_off = 0;
	prev_size = 0;
	prev_next_ptr = &page->fFirstFree;
	while (*prev_next_ptr < holder_off) {
		prev_off = *prev_next_ptr;
		next = FREE_HOLDER_ADDR(page, *prev_next_ptr);
		prev_size = next->fHolderSize;
		prev_next_ptr = &next->fNextFree;
	}
	
	/* insert free holder */
	if (prev_off + prev_size == holder_off) {
		prev = FREE_HOLDER_ADDR(page, prev_off);
		if (holder_off + holder_size == *prev_next_ptr) {
			/* join, join : update new size and re-chain next */
			next = FREE_HOLDER_ADDR(page, *prev_next_ptr);
			prev->fHolderSize = (slim_short)(prev->fHolderSize + holder_size + next->fHolderSize);
			prev->fNextFree = next->fNextFree;
			page->fFree--;
			free_holder_off  = prev_off;
			free_holder_size = prev->fHolderSize;
		} else {
			/* join, chain : just update new size */
			SLIM_ASSERT(holder_off + holder_size < *prev_next_ptr);
			prev->fHolderSize = (slim_short)(prev->fHolderSize + holder_size);
			free_holder_off  = prev_off;
			free_holder_size = prev->fHolderSize;
		}
	} else {
		SLIM_ASSERT(prev_off + prev_size < holder_off);
		if (holder_off + holder_size == *prev_next_ptr) {
			/* chain, join : re-chain prev and update new size */
			next = FREE_HOLDER_ADDR(page, *prev_next_ptr);
			holder->fHolderSize = (slim_short)(holder_size + next->fHolderSize);
			holder->fNextFree = next->fNextFree;
			free_holder_off  = holder_off;
			free_holder_size = holder->fHolderSize;
		} else {
			/* chain, chain : chain to prev and next */
			SLIM_ASSERT(holder_off + holder_size < *prev_next_ptr);
			holder->fHolderSize = holder_size;
			holder->fNextFree = *prev_next_ptr;
			page->fFree++;
			free_holder_off  = holder_off;
			free_holder_size = holder->fHolderSize;
		}
		*prev_next_ptr = holder_off;
	}
	TPtrMemNode_DebugNotifyFree(&self->fBase, position_off);
	
	SLIM_ASSERT((page->fFree == 0 && page->fFirstFree == NEXT_FREE_NONE) ||
				(page->fFree > 0 && page->fFirstFree != NEXT_FREE_NONE));
	/* if page is empty, free it */
	SLIM_ASSERT(page->fFirstFree != NEXT_FREE_NONE);
	holder = FREE_HOLDER_ADDR(page, page->fFirstFree);
	if (holder->fHolderSize == SLIM_MEMORY_BSIZE - SLIM_COLL_ROUNDUP(sizeof(TVarBagPage)) ) {
		SLIM_ASSERT(page->fFree == 1);
		/* free the page */
#if 0
		slim_handle_unlocate(h);
#endif
		TPtrMemNode_Free(&self->fBase, position_off);
		self->fAllocHint = 0; /* Clear the hint */
		return;
	}
#if 0
	slim_handle_unlocate(h);
#endif

	/* maintain hint info */
	if (self->fAllocHint > (position_off >> SLIM_MEMORY_BLOG)) {
		hint = (slim_short)(position_off >> SLIM_MEMORY_BLOG);
		self->fAllocHint = hint;
		if (free_holder_size >= SLIM_MEMNODE_HINT2MINSIZE) {
			if ((self->fAllocHint2 == -1) || (self->fAllocHint2 > hint)) {
				self->fAllocHint2 = hint;
			}
		}
	}
}

void
TPtrVarBag_MakeEmpty(TPtrVarBag *self)
{
	TPtrMemNode_FreeAll(&self->fBase);
	self->fItems = 0;
	self->fAllocHint = 0;
	self->fAllocHint2 = -1;
	self->fLastPage = 0;
#ifdef SLIM_CONFIG_DEBUG
	self->fAllocatedBytes = 0;
#endif
}

slim_bool
TPtrVarBag_IsEmpty(TPtrVarBag *self)
{
	return self->fItems == 0;
}

void
TPtrVarBag_CopyOut(TPtrVarBag *self, slim_pix in_pix, slim_int in_off, slim_int in_len, void *out_buf)
{
	void *holder;
	slim_byte *p;

	TPtrVarBag_VerifyPix(self, in_pix);

	holder = TPtrVarBag_Locate(self, in_pix);
	p = (slim_byte *)holder + self->fHeaderSize;
	/*SLIM_ASSERT(in_off + in_len <= holder->fItemSize);*/
	slim_memcpy(out_buf, p + in_off, in_len);
	TPtrVarBag_Unlocate(self, in_pix);
}

void
TPtrVarBag_CopyIn(TPtrVarBag *self, slim_pix in_pix, slim_int in_off, slim_int in_len, void *in_buf)
{
	void *holder;
	slim_byte *p;

	TPtrVarBag_VerifyPix(self, in_pix);

	holder = TPtrVarBag_Locate(self, in_pix);
	p = (slim_byte *)holder + self->fHeaderSize;
	/*SLIM_ASSERT(in_off + in_len <= holder->fItemSize);*/
	slim_memcpy(p + in_off, in_buf, in_len);
	TPtrVarBag_Unlocate(self, in_pix);
}

slim_pix
TPtrVarBag_NewItem(TPtrVarBag *self, slim_int in_item_size)
{
	slim_pix pix;
	void *holder;

	pix = TPtrVarBag_AllocHolder(self, in_item_size, &holder);
	if (pix)
		TPtrVarBag_Unlocate(self, pix);
	return pix;
}

slim_pix
TPtrVarBag_ZeroNewItem(TPtrVarBag *self, slim_int in_item_size)
{
	slim_pix pix;
	void *holder;
	void *p;

	pix = TPtrVarBag_AllocHolder(self, in_item_size, &holder);
	if (pix){
		p = (slim_byte *)holder + self->fHeaderSize;
		slim_memset(p, 0, in_item_size);
		TPtrVarBag_Unlocate(self, pix);
	}
	return pix;
}

void
TPtrVarBag_Remove(TPtrVarBag *self, slim_pix in_pix)
{
	TPtrVarBag_FreeHolder(self, in_pix);
}

slim_pix
TPtrVarBag_DuplicateItem(TPtrVarBag *self, slim_pix in_pix)
{
	void *holder, *new_holder;
	slim_int itemsize;
	slim_pix pix;
	void *p, *q;

	TPtrVarBag_VerifyPix(self, in_pix);

	itemsize = TPtrVarBag_HolderSizeByPix(self, in_pix) - self->fHeaderSize;
	/* 'itemsize' is greater than or equal to a true item-size */

	pix = TPtrVarBag_NewItem(self, itemsize);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	holder = TPtrVarBag_Locate(self, in_pix);
	new_holder = TPtrVarBag_Locate(self, pix);
	p = (slim_byte *)holder + self->fHeaderSize;
	q = (slim_byte *)new_holder + self->fHeaderSize;
	slim_memcpy(q, p, itemsize);
	TPtrVarBag_Unlocate(self, in_pix);
	TPtrVarBag_Unlocate(self, pix);
	return pix;
}

#ifdef SLIM_CONFIG_DEBUG

void
TPtrVarBag_DebugOutStatisticsX(TPtrVarBag *self, slim_bool in_newline, slim_int in_header_size)
{
	slim_int bytes, page_bytes, percent, nodes, bytes_per_node, header_overhead;

	bytes = self->fAllocatedBytes;
	page_bytes = TPtrMemNode_UsedPages(&self->fBase) * SLIM_MEMORY_BSIZE;
	if (page_bytes != 0)
		percent = bytes * 100 / page_bytes;
	nodes = self->fItems;
	if (nodes != 0)
		bytes_per_node = bytes / nodes;
	if (bytes != 0)
		header_overhead = nodes * SLIM_COLL_ROUNDUP(in_header_size) * 100 / bytes;

	SLIM_ASSERT(SLIM_IF_THEN(page_bytes == 0 || nodes == 0 || bytes == 0,
		page_bytes == 0 && nodes == 0 && bytes == 0));

	if (bytes != 0){
		SLIM_DPW(("Allocated: %d/%d (%d%%); Nodes: %d (%d bytes per node); Overhead: %d%%", bytes, page_bytes, percent,
			nodes, bytes_per_node, header_overhead));
	}else{
		SLIM_DPW(("Allocated: 0/0 (--%%); Nodes: 0 (-- bytes per node); Overhead: --%%"));
	}
	if (in_newline)
		SLIM_DP((""));
}

#endif

#endif /* SLIM_CONFIG_POINTER_MEMNODE */
