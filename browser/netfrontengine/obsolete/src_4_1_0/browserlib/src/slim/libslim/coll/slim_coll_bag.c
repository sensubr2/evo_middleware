/*
	slim_coll_bag.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

/* API */

slim_bool
TBag_InitializeX(TBag *self, slim_int in_headersize, slim_int in_itemsize)
{
	if (!TMemNode_Initialize(&self->fBase))
		return slim_false;
	
	self->fHeaderSize = (slim_short)SLIM_COLL_ROUNDUP(in_headersize);
	self->fItemSize = (slim_short)in_itemsize;
	self->fHolderSize = (slim_short)(self->fHeaderSize + SLIM_COLL_ROUNDUP(in_itemsize));
	self->fHoldersPerPage = (slim_short)((SLIM_MEMORY_BSIZE - SLIM_COLL_ROUNDUP(sizeof(TBagPage))) / self->fHolderSize);
	self->fItems = 0;
	self->fAllocHint = 0;

	SLIM_ASSERT(in_itemsize > 0);
	SLIM_ASSERT_MSG(self->fHoldersPerPage > 0, "TBag_InitializeX(): Item size is too big.");
	return slim_true;
}

slim_bool
TBag_Initialize(TBag *self, slim_int in_itemsize)
{
	slim_bool result;

	SLIM_FROM_PUSH(SLIM_COLL_FROM_BAG);
	result = TBag_InitializeX(self, 0, in_itemsize);
	SLIM_FROM_POP();

	return result;
}

void
TBag_Finalize(TBag *self)
{
	TMemNode_Finalize(&self->fBase);
}

/*
	Allocate a new item holder and return psuedo index of it.
	The caller may fill the area pointed by out_holder.
	Note that returned pix is left located; the caller should unlocate the pix
*/
slim_pix
TBag_AllocHolder(TBag *self, TBagItemHolder **out_holder)
{
	slim_handle h;
	TBagPage *page;
	slim_int off, free_item_off;

	SLIM_ENTER(TBag_AllocHolder);

	SLIM_PTR_UNINITIALIZE(page);
	SLIM_INT_UNINITIALIZE(free_item_off);

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* for debug, random alloc failure */
	if (slim_memory_debug_is_alloc_failure()) {
		TMemNode_DebugNotifyAlloc(&self->fBase, 0, self->fItemSize);
		return slim_pix_nil;
	}
#endif
	
	/* search free holder from hint, alloc hint is aligned by SLIM_MEMORY_BSIZE */
	off = self->fAllocHint;
	for (;;) {
		h = TMemNode_GetPageHandleAndCheck(&self->fBase, off);
		if (!h) {
			/* allocate a new page at 'off' of the memory node and split into free holder */
			h = TMemNode_ZeroAlloc(&self->fBase, off);
			if (h == slim_nil)
				return slim_pix_nil;
			page = slim_handle_locate(h);
			free_item_off = SLIM_COLL_ROUNDUP(sizeof(TBagPage));
			page->fToBeSplit = (slim_short)(free_item_off + self->fHolderSize);
			page->fFirstFree = 0;
			page->fFree = self->fHoldersPerPage;
			break;
		}
		/* check whether free item is availavle or not */
		page = slim_handle_locate(h);
		/* there may be free space to be split into holders */
		if (page->fToBeSplit > 0) {
			free_item_off = page->fToBeSplit;
			page->fToBeSplit = (slim_short)(free_item_off + self->fHolderSize);
			if (page->fToBeSplit <= SLIM_MEMORY_BSIZE)
				break;
			/* over frow. mark ass there is no free space to be split, and continue finding free holder */
			page->fToBeSplit = 0;
		}
		/* there is no free space to be split into holders, but free holder is chained */
		if (page->fFirstFree > 0) {
			free_item_off = page->fFirstFree;
			page->fFirstFree = (slim_short)((TBagItemHolder*)((slim_byte *)page + free_item_off))->fNext;
			break;
		}
		slim_handle_unlocate(h);
		/* go on next page */
		off += SLIM_MEMORY_BSIZE;
	}

	/* allocate a new item holder at free_item_off in page */
	self->fItems++;
	self->fAllocHint = off;
	page->fFree--;
	off += free_item_off;
	*out_holder = (TBagItemHolder*)((slim_byte *)page + free_item_off);
	TMemNode_DebugNotifyAlloc(&self->fBase, off, self->fHolderSize);
	TMemNode_DebugNotifyLocate(&self->fBase, off, 1);
	SLIM_ASSERT_MSG(((slim_int)(off) < 0xffffff), "Memnode is too big, turn off SLIM_CONFIG_MEMNODE_DEBUG_ID");
	return (slim_pix)off;
}

/*
	Free the item holder indicated by in_pix.
*/
void
TBag_FreeHolder(TBag *self, slim_pix in_pix)
{
	slim_handle h;
	TBagPage *page;
	slim_int off;

	TBag_VerifyPix(self, in_pix);
	self->fItems--;
	SLIM_ASSERT(self->fItems >= 0);
	h = TMemNode_GetPageHandle(&self->fBase, (slim_int)in_pix);
	SLIM_ASSERT_MSG(h, "TBag_FreeHolder(): Try to free the item that does not exist.");
	page = slim_handle_locate(h);
	off = SLIM_POSITIVE_MOD_P2((slim_int)in_pix, SLIM_MEMORY_BSIZE);
	((TBagItemHolder*)((slim_byte *)page + off))->fNext = page->fFirstFree;
	page->fFirstFree = (slim_short)off;
	page->fFree++;
	if (page->fFree == self->fHoldersPerPage){
		slim_handle_unlocate(h);
		TMemNode_Free(&self->fBase, (slim_int)in_pix);
		self->fAllocHint = 0;
	}else{
		slim_handle_unlocate(h);
		if (self->fAllocHint > (slim_int)in_pix)
			self->fAllocHint = SLIM_ROUNDDOWN_P2((slim_int)in_pix, SLIM_MEMORY_BSIZE);
	}
	TMemNode_DebugNotifyFree(&self->fBase, (slim_int)in_pix);
}

#ifdef SLIM_CONFIG_DEBUG

TBagItemHolder *
TBag_Locate(TBag *self, slim_pix in_pix)
{
	TBag_VerifyPix(self, in_pix);

	return (TBagItemHolder *)TMemNode_Locate(&self->fBase, (slim_int)(in_pix));
}

void
TBag_Unlocate(TBag *self, slim_pix in_pix)
{
	TBag_VerifyPix(self, in_pix);

	TMemNode_Unlocate(&self->fBase, (slim_int)(in_pix));
}

#endif

void
TBag_MakeEmpty(TBag *self)
{
	TMemNode_FreeAll(&self->fBase);
	self->fItems = 0;
	self->fAllocHint = 0;
}

void
TBag_GetSpec(TBag *self, slim_pix in_pix, void *out_item)
{
	void *p;

	TBag_VerifyPix(self, in_pix);

	p = TBag_LocateItem(self, in_pix);
	slim_memcpy(out_item, p, self->fItemSize);
	TBag_UnlocateItem(self, in_pix);
}

void
TBag_SetSpec(TBag *self, slim_pix in_pix, void *in_item)
{
	void *p;

	TBag_VerifyPix(self, in_pix);

	p = TBag_LocateItem(self, in_pix);
	slim_memcpy(p, in_item, self->fItemSize);
	TBag_UnlocateItem(self, in_pix);
}

slim_opaque
TBag_GetOpaque(TBag *self, slim_pix in_pix)
{
	void *p;
	slim_opaque v;

	TBag_VerifyPix(self, in_pix);

	p = TBag_LocateItem(self, in_pix);
	v = *(slim_opaque *)p;
	TBag_Unlocate(self, in_pix);
	return v;
}

void
TBag_SetOpaque(TBag *self, slim_pix in_pix, slim_opaque in_item)
{
	slim_opaque *p;

	TBag_VerifyPix(self, in_pix);

	p = TBag_LocateItem(self, in_pix);
	*p = in_item;
	TBag_Unlocate(self, in_pix);
}

slim_pix
TBag_NewItem(TBag *self)
{
	slim_pix pix;
	TBagItemHolder *holder;

	pix = TBag_AllocHolder(self, &holder);
	if (pix)
		TBag_Unlocate(self, pix);
	return pix;
}

slim_pix
TBag_ZeroNewItem(TBag *self)
{
	slim_pix pix;
	TBagItemHolder *holder;
	void *p;

	pix = TBag_AllocHolder(self, &holder);
	if (pix){
		p = (slim_byte *)holder + self->fHeaderSize;
		slim_memset(p, 0, self->fItemSize);
		TBag_Unlocate(self, pix);
	}
	return pix;
}

#ifdef SLIM_CONFIG_DEBUG

void *
TBag_LockItem(TBag *self, slim_pix in_pix)
{
	TBag_VerifyPix(self, in_pix);

	return (slim_byte *)TMemNode_Lock(&self->fBase, (slim_int)(in_pix), slim_nil) + self->fHeaderSize;
}

void
TBag_UnlockItem(TBag *self, slim_pix in_pix)
{
	TBag_VerifyPix(self, in_pix);

	TMemNode_Unlock(&self->fBase, (slim_int)(in_pix));
}

#endif

#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
