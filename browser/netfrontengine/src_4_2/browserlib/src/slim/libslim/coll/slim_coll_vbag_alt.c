/*
	slim_coll_vbag_alt.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE

/* API */

#define FREE_HOLDER_ADDR(pointer, offset) ((TVarBagFreeHolder*)((slim_byte*)(pointer) + (offset)))
#define NEXT_FREE_NONE (slim_nil)

slim_bool
TVarBag_InitializeX(TVarBag *self, slim_int in_header_sz)
{
	if (!TMemNode_Initialize(&self->fBase))
		return slim_false;
	self->fItems = 0;
	self->fHeaderSize = (slim_short)SLIM_COLL_ROUNDUP(in_header_sz);
	self->fAllocHint = 0;
	self->fLastPage = 0;
#ifdef SLIM_CONFIG_DEBUG
	self->fAllocatedBytes = 0;
#endif
	return slim_true;
}

slim_bool
TVarBag_Initialize(TVarBag *self)
{
	slim_bool result;
	
	SLIM_FROM_PUSH(SLIM_COLL_FROM_VARBAG);
	result = TVarBag_InitializeX(self, sizeof(TVarBagItemHolder));
	SLIM_FROM_POP();
	return result;
}

void
TVarBag_Finalize(TVarBag *self)
{
	TMemNode_Finalize(&self->fBase);
}

/*
	Allocate a new item holder and return psuedo index of it.
	The caller may fill the area pointed by out_holder.
	Note that returned pix is left located; the caller should unlocate the pix
*/
slim_pix
TVarBag_AllocHolder(TVarBag *self, slim_int in_item_size, void **out_holder)
{
	slim_int off, first_free_page, minimal_sz;
	TVarBagFreeHolder **pOffset = slim_nil; /* point at fNextFree or fFirstFree indicating holders or 0 */
	slim_handle h;
	TVarBagFreeHolder *holder, *alloc_holder;
	TVarBagItemHolder *item_holder;
	TVarBagPage *page;

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* for debug, random alloc failure */
	if (slim_memory_debug_is_alloc_failure()) {
		TMemNode_DebugNotifyAlloc(&self->fBase, 0, in_item_size);
		return slim_pix_nil;
	}
#endif
	
	minimal_sz = SLIM_MAX(self->fHeaderSize + SLIM_COLL_ROUNDUP(in_item_size), sizeof(TVarBagFreeHolder));
	if (minimal_sz > SLIM_MEMORY_BSIZE - SLIM_COLL_ROUNDUP(sizeof(TVarBagPage))) {
		SLIM_ASSERT_MSG(slim_false,	"TVarBag_AllocHolder(): Item size is too big.");
		return slim_pix_nil;
	}
	SLIM_ASSERT(in_item_size > 0);

	/* check if the bag is empty */

	if (self->fItems == 0) {
		off = 0;
	do_alloc_page:
		/* Allocate a page at the page number 'off' */
		h = TMemNode_ZeroAlloc(&self->fBase, off << SLIM_MEMORY_BLOG);
		if (h == slim_nil) {
			return slim_pix_nil;
		}
		page = slim_handle_locate(h);
		/* Create a big free holder */
		page->fFree = 1;
		page->fFirstFree = FREE_HOLDER_ADDR(page, SLIM_COLL_ROUNDUP(sizeof(TVarBagPage)));
		pOffset = &page->fFirstFree;
		holder = page->fFirstFree;
		holder->fHolderSize = SLIM_MEMORY_BSIZE - SLIM_COLL_ROUNDUP(sizeof(TVarBagPage));
		holder->fNextFree = NEXT_FREE_NONE;
		SLIM_ASSERT(holder->fHolderSize >= self->fHeaderSize + sizeof(TVarBagFreeHolder));
		if (off > self->fLastPage) {
			self->fLastPage = off;
		}
	do_alloc_holder:
		/* Allocate a holder at 'holder' in 'page' 'off' */
		SLIM_ASSERT(*pOffset == holder);
		/* split the free holder */
		if (holder->fHolderSize - minimal_sz > SLIM_MAX(sizeof(TVarBagFreeHolder), self->fHeaderSize)) {
			/* If two or more holders can be allocated, */
			/* split the free holder into two parts. */
			/* The former part is to remain a free holder */
			/* The latter part is to become a used holder */
			alloc_holder = FREE_HOLDER_ADDR(holder, holder->fHolderSize - minimal_sz);
			alloc_holder->fHolderSize = minimal_sz;
			holder->fHolderSize = holder->fHolderSize - minimal_sz;
			holder = alloc_holder;
		} else {
			/* If only one holder can be allocated, */
			SLIM_ASSERT(page->fFree > 0);
			SLIM_ASSERT(page->fFirstFree != NEXT_FREE_NONE);
			page->fFree--;
			/* Unlink 'holder' from the free holder list */
			*pOffset = holder->fNextFree;
		}
		*out_holder = holder;
		self->fItems++;
		self->fAllocHint = (slim_short)off;
#ifdef SLIM_CONFIG_DEBUG
		self->fAllocatedBytes += minimal_sz;
#endif

		item_holder = (TVarBagItemHolder*)holder;
		item_holder->fHolderSize = minimal_sz;
#if 0
		SLIM_ASSERT(SLIM_ALT_MEMNODE_ISSAMEPAGE(item_holder,(slim_byte*)item_holder + minimal_sz - 1));
#endif
		return (slim_pix)item_holder;
	}

	/* search free holder around the bag, from alloc hint */
	off = self->fAllocHint;
	SLIM_ASSERT(off <= self->fLastPage);
	first_free_page = -1;
	while (off <= self->fLastPage) {
		h = (off < self->fBase.fHandleSize) ? self->fBase.fHandles[off] : slim_nil;
		if (h) {
			page = slim_handle_locate(h);
			SLIM_ASSERT(page->fFree >= 0);
			if (page->fFree > 0) {
				SLIM_ASSERT(page->fFirstFree != NEXT_FREE_NONE);
				pOffset = &page->fFirstFree;
				holder = *pOffset;
				for (;;) {
					SLIM_ASSERT(*pOffset != NEXT_FREE_NONE);
					if (minimal_sz <= holder->fHolderSize) {
						goto do_alloc_holder;
					}
					if (holder->fNextFree == NEXT_FREE_NONE) {
						break;
					}
					pOffset = &holder->fNextFree;
					holder = *pOffset;
				}/* end of while for holders */
			}
			slim_handle_unlocate(h);
		} else if (first_free_page == -1) {
			first_free_page = off;
			/* first_free_page is the first 'hole' page */
		}
		off++;
	}/* end of while for pages */
	
	if (first_free_page != -1) {
		off = first_free_page;
	}
	goto do_alloc_page;
}

void
TVarBag_FreeHolder(TVarBag *self, slim_pix in_pix)
{
	slim_handle h;
	TVarBagFreeHolder *prev, *holder, *next, **prev_next_ptr;
	TVarBagPage *page;
	slim_int prev_size, holder_size, hint_page_number;

	TVarBag_VerifyPix(self, in_pix);

	holder = (TVarBagFreeHolder*)in_pix;
	holder_size = SLIM_VARBAG_PIX_SIZE(in_pix);

	self->fItems--; SLIM_ASSERT(self->fItems >= 0);
	hint_page_number = TAltMemNode_GetPageNumber(&self->fBase, (slim_int)holder);
	SLIM_ASSERT(0 <= hint_page_number);

#ifdef STB_PATCHES_206
/* [Ticket: 2011041310000107]: freeze */
	if (hint_page_number < 0)
		return;
#endif

	h = self->fBase.fHandles[hint_page_number];
	page = slim_handle_locate(h);
	SLIM_ASSERT((page->fFree == 0 && page->fFirstFree == NEXT_FREE_NONE) ||
				(page->fFree > 0 && page->fFirstFree != NEXT_FREE_NONE));

#ifdef STB_PATCHES_206
/* [Ticket: 2011041310000107]: freeze */
	if (!((page->fFree == 0 && page->fFirstFree == NEXT_FREE_NONE) || (page->fFree > 0 && page->fFirstFree != NEXT_FREE_NONE)))
		return;
#endif


#ifdef SLIM_CONFIG_DEBUG
	self->fAllocatedBytes -= holder_size;
#endif

	/* search position where free holder should be inserted */
	/* sentinel 0 and NEXT_FREE_NONE guarantee existence of prev and next of free holder */
	SLIM_ASSERT(FREE_HOLDER_ADDR(page, 0) < holder);
	SLIM_ASSERT(holder < FREE_HOLDER_ADDR(page, SLIM_MEMORY_BSIZE));

#ifdef STB_PATCHES_206
/* [Ticket: 2011041310000107]: freeze */
	if ( holder <= (FREE_HOLDER_ADDR(page, 0)) )
		return;
	if ( holder >= (FREE_HOLDER_ADDR(page, SLIM_MEMORY_BSIZE)) )
		return;
#endif

	prev = FREE_HOLDER_ADDR(page, 0);
	prev_size = 0;
	prev_next_ptr = &page->fFirstFree;
	next = *prev_next_ptr;
	while (next && next < holder) {
		prev = next;
		prev_size = prev->fHolderSize;
		prev_next_ptr = &prev->fNextFree;
		next = *prev_next_ptr;
	}
	
	/* insert free holder */
	if (FREE_HOLDER_ADDR(prev, prev_size) == holder) {
		if (FREE_HOLDER_ADDR(holder, holder_size) == next && next) {
			/* join, join : update new size and re-chain next */
			prev->fHolderSize = prev->fHolderSize + holder_size + next->fHolderSize;
			prev->fNextFree = next->fNextFree;
			page->fFree--;
		} else {
			/* join, chain : just update new size */
			SLIM_ASSERT(FREE_HOLDER_ADDR(holder, holder_size) < next || !next);
			prev->fHolderSize = prev->fHolderSize + holder_size;
		}
	} else {
		SLIM_ASSERT(FREE_HOLDER_ADDR(prev, prev_size) < holder);
		if (FREE_HOLDER_ADDR(holder, holder_size) == next && next) {
			/* chain, join : re-chain prev and update new size */
			holder->fHolderSize = holder_size + next->fHolderSize;
			holder->fNextFree = next->fNextFree;
		} else {
			/* chain, chain : chain to prev and next */
			SLIM_ASSERT(FREE_HOLDER_ADDR(holder, holder_size) < next || !next);
			holder->fHolderSize = holder_size;
			holder->fNextFree = next;
			page->fFree++;
		}
		*prev_next_ptr = holder;
	}
	TMemNode_DebugNotifyFree(&self->fBase, (slim_int)in_pix);
	
	SLIM_ASSERT((page->fFree == 0 && page->fFirstFree == NEXT_FREE_NONE) ||
				(page->fFree > 0 && page->fFirstFree != NEXT_FREE_NONE));
	/* if page is empty, free it */
	SLIM_ASSERT(page->fFirstFree != NEXT_FREE_NONE);
	holder = page->fFirstFree;
	if (holder->fHolderSize == SLIM_MEMORY_BSIZE - SLIM_COLL_ROUNDUP(sizeof(TVarBagPage))) {
		SLIM_ASSERT(page->fFree == 1);
		/* free the page */
		slim_handle_unlocate(h);
		TMemNode_Free(&self->fBase, (slim_int)in_pix);
		self->fAllocHint = 0; /* Clear the hint */
		return;
	}
	slim_handle_unlocate(h);

	/* maintain hint info */
	if (self->fAllocHint > (slim_short)hint_page_number) {
		self->fAllocHint = (slim_short)hint_page_number;
	}
}

#ifdef SLIM_CONFIG_DEBUG

void *
TVarBag_Locate(TVarBag *self, slim_pix in_pix)
{
	TVarBag_VerifyPix(self, in_pix);

	return TMemNode_Locate(&self->fBase, SLIM_VARBAG_PIX_OFFS(in_pix));
}

void
TVarBag_Unlocate(TVarBag *self, slim_pix in_pix)
{
	TVarBag_VerifyPix(self, in_pix);

	TMemNode_Unlocate(&self->fBase, SLIM_VARBAG_PIX_OFFS(in_pix));
}

#endif

void
TVarBag_MakeEmpty(TVarBag *self)
{
	TMemNode_FreeAll(&self->fBase);
	self->fItems = 0;
	self->fAllocHint = 0;
	self->fLastPage = 0;
#ifdef SLIM_CONFIG_DEBUG
	self->fAllocatedBytes = 0;
#endif
}

slim_bool
TVarBag_IsEmpty(TVarBag *self)
{
	return self->fItems == 0;
}

void
TVarBag_CopyOut(TVarBag *self, slim_pix in_pix, slim_int in_off, slim_int in_len, void *out_buf)
{
	void *holder;
	slim_byte *p;

	TVarBag_VerifyPix(self, in_pix);

	holder = TVarBag_Locate(self, in_pix);
	p = (slim_byte *)holder + self->fHeaderSize;
	/*SLIM_ASSERT(in_off + in_len <= holder->fItemSize);*/
	slim_memcpy(out_buf, p + in_off, in_len);
	TVarBag_Unlocate(self, in_pix);
}

void
TVarBag_CopyIn(TVarBag *self, slim_pix in_pix, slim_int in_off, slim_int in_len, void *in_buf)
{
	void *holder;
	slim_byte *p;

	TVarBag_VerifyPix(self, in_pix);

	holder = TVarBag_Locate(self, in_pix);
	p = (slim_byte *)holder + self->fHeaderSize;
	/*SLIM_ASSERT(in_off + in_len <= holder->fItemSize);*/
	slim_memcpy(p + in_off, in_buf, in_len);
	TVarBag_Unlocate(self, in_pix);
}

slim_pix
TVarBag_NewItem(TVarBag *self, slim_int in_item_size)
{
	slim_pix pix;
	void *holder;

	pix = TVarBag_AllocHolder(self, in_item_size, &holder);
	if (pix)
		TVarBag_Unlocate(self, pix);
	return pix;
}

slim_pix
TVarBag_ZeroNewItem(TVarBag *self, slim_int in_item_size)
{
	slim_pix pix;
	void *holder;
	void *p;

	pix = TVarBag_AllocHolder(self, in_item_size, &holder);
	if (pix){
		p = (slim_byte *)holder + self->fHeaderSize;
		slim_memset(p, 0, in_item_size);
		TVarBag_Unlocate(self, pix);
	}
	return pix;
}

void
TVarBag_Remove(TVarBag *self, slim_pix in_pix)
{
	TVarBag_FreeHolder(self, in_pix);
}

slim_pix
TVarBag_DuplicateItem(TVarBag *self, slim_pix in_pix)
{
	void *holder, *new_holder;
	slim_int itemsize;
	slim_pix pix;
	void *p, *q;

	TVarBag_VerifyPix(self, in_pix);
	
	itemsize = SLIM_VARBAG_PIX_SIZE(in_pix) - self->fHeaderSize;
	/* 'itemsize' is greater than or equal to a true item-size */

	pix = TVarBag_NewItem(self, itemsize);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	holder = TVarBag_Locate(self, in_pix);
	new_holder = TVarBag_Locate(self, pix);
	p = (slim_byte *)holder + self->fHeaderSize;
	q = (slim_byte *)new_holder + self->fHeaderSize;
	slim_memcpy(q, p, itemsize);
	TVarBag_Unlocate(self, in_pix);
	TVarBag_Unlocate(self, pix);
	return pix;
}

#ifdef SLIM_CONFIG_DEBUG

void *
TVarBag_LockItem(TVarBag *self, slim_pix in_pix)
{
	slim_int positionOff;

	TVarBag_VerifyPix(self, in_pix);

	positionOff = SLIM_VARBAG_PIX_OFFS(in_pix);
	return (slim_byte *)TMemNode_Lock(&self->fBase, positionOff, slim_nil) + self->fHeaderSize;
}

void
TVarBag_UnlockItem(TVarBag *self, slim_pix in_pix)
{
	slim_int positionOff;

	TVarBag_VerifyPix(self, in_pix);

	positionOff = SLIM_VARBAG_PIX_OFFS(in_pix);
	TMemNode_Unlock(&self->fBase, positionOff);
}

#endif

#ifdef SLIM_CONFIG_DEBUG

void
TVarBag_DebugOutStatisticsX(TVarBag *self, slim_bool in_newline, slim_int in_header_size)
{
	slim_int bytes, page_bytes, percent, nodes, bytes_per_node, header_overhead;

	percent = -1;
	bytes_per_node = -1;
	header_overhead = -1;
	bytes = self->fAllocatedBytes;
	page_bytes = TMemNode_UsedPages(&self->fBase) * SLIM_MEMORY_BSIZE;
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

#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
