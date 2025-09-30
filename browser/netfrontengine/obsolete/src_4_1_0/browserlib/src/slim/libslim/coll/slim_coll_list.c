/*
	slim_coll_list.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

/* function */

/*
	Chain the item in_pix just after the item in_after_that.
	When in_after_that is nil, chain the item in_pix before the first item.
*/
static void
TList_ChainAfterX(TList *self, slim_pix in_after_this, slim_pix in_pix, TListItemHolder *in_holder)
{
	TListItemHolder *holder, *holder_prev, *holder_next;

	TList_VerifyPix(self, in_pix);

	self->fLength++;
	if (in_holder == slim_nil)
		holder = TList_Locate(self, in_pix);
	else
		holder = in_holder;
	if (self->fFirst == slim_pix_nil){
		SLIM_ASSERT(in_after_this == slim_pix_nil);
		holder->fNext = in_pix; holder->fPrev = in_pix;
		self->fFirst = in_pix;
	}else{
		if (in_after_this == slim_pix_nil){
			in_after_this = TList_Last(self);
			self->fFirst = in_pix;
		}
		holder_prev = TList_Locate(self, in_after_this);
		holder_next = TList_Locate(self, holder_prev->fNext);
		holder->fPrev = in_after_this; holder->fNext = holder_prev->fNext;
		holder_prev->fNext = in_pix; holder_next->fPrev = in_pix;
		TList_Unlocate(self, holder->fNext);	/* holder->fNext holds the previous value of holder_prev->fNext */
		TList_Unlocate(self, in_after_this);
	}
	if (in_holder == slim_nil)
		TList_Unlocate(self, in_pix);
}

/*
	Chain the item in_pix just before the item in_before_that.
	When in_before_that is nil, chain the item in_pix after the last item.
*/
static void
TList_ChainBeforeX(TList *self, slim_pix in_before_this, slim_pix in_pix, TListItemHolder *in_holder)
{
	TListItemHolder *holder, *holder_prev, *holder_next;

	TList_VerifyPix(self, in_pix);

	self->fLength++;
	if (in_holder == slim_nil)
		holder = TList_Locate(self, in_pix);
	else
		holder = in_holder;
	if (self->fFirst == slim_pix_nil){
		SLIM_ASSERT(in_before_this == slim_pix_nil);
		holder->fNext = in_pix; holder->fPrev = in_pix;
		self->fFirst = in_pix;
	}else{
		if (in_before_this == self->fFirst)
			self->fFirst = in_pix;
		else if (in_before_this == slim_pix_nil)
			in_before_this = TList_First(self);
		holder_next = TList_Locate(self, in_before_this);
		holder_prev = TList_Locate(self, holder_next->fPrev);
		holder->fPrev = holder_next->fPrev; holder->fNext = in_before_this;
		holder_prev->fNext = in_pix; holder_next->fPrev = in_pix;
		TList_Unlocate(self, holder->fPrev);	/* holder->fPrev holds the previous value of holder_next->fPrev */
		TList_Unlocate(self, in_before_this);
	}
	if (in_holder == slim_nil)
		TList_Unlocate(self, in_pix);
}

/*
	Create an item and chain it just after the item in_after_this.
	When in_after_this is nil, chain the created item before the first item.
*/
static slim_pix
TList_InsertAfterX(TList *self, slim_pix in_after_this, TListItemHolder **out_holder)
{
	slim_pix pix_new;
	TListItemHolder *holder;

	pix_new = TBag_AllocHolder(&self->fBase, (TBagItemHolder **)&holder);
	if (pix_new == slim_pix_nil)
		return slim_pix_nil;
	TList_ChainAfterX(self, in_after_this, pix_new, holder);
	*out_holder = holder;
	return pix_new;
}

/*
	Create an item and chain it just before the item in_before_this.
	When in_before_this is nil, chain the created item after the last item.
*/
static slim_pix
TList_InsertBeforeX(TList *self, slim_pix in_before_this, TListItemHolder **out_holder)
{
	slim_pix pix_new;
	TListItemHolder *holder;

	pix_new = TBag_AllocHolder(&self->fBase, (TBagItemHolder **)&holder);
	if (pix_new == slim_pix_nil)
		return slim_pix_nil;
	TList_ChainBeforeX(self, in_before_this, pix_new, holder);
	*out_holder = holder;
	return pix_new;
}

#define TList_PrevX(self, pix)	(TBag_PeekPix(&(self)->fBase, (pix), SLIM_OFFSETOF(TListItemHolder, fPrev)))
#define TList_NextX(self, pix)	(TBag_PeekPix(&(self)->fBase, (pix), SLIM_OFFSETOF(TListItemHolder, fNext)))

/* API (TList) */

slim_bool
TList_Initialize(TList *self, slim_int in_header_size, slim_int in_itemsize)
{
	if (TBag_InitializeX((TBag *)self, in_header_size, in_itemsize)) {
		self->fFirst = slim_pix_nil;
		self->fLength = 0;
		return slim_true;
	}
	return slim_false;
}

slim_pix
TList_Last(TList *self)
{
	slim_pix pix;

	pix = TList_First(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	return TList_PrevX(self, pix);
}

slim_pix
TList_Next(TList *self, slim_pix in_pix)
{
	TList_VerifyPix(self, in_pix);
	in_pix = TList_NextX(self, in_pix);
	TList_VerifyPix(self, in_pix);
	if (in_pix == self->fFirst)
		return slim_pix_nil;
	return in_pix;
}

slim_pix
TList_Prev(TList *self, slim_pix in_pix)
{
	if (in_pix == self->fFirst)
		return slim_pix_nil;
	SLIM_ASSERT((slim_int)TList_PrevX(self, in_pix));
	return TList_PrevX(self, in_pix);
}

void
TList_Remove(TList *self, slim_pix in_pix)
{
	if (TList_IsChained(self, in_pix))
		TList_Unchain(self, in_pix);
	TBag_Remove(&self->fBase, in_pix);
}

void
TList_Unchain(TList *self, slim_pix in_pix)
{
	TListItemHolder *holder, *holder_prev, *holder_next;

	TList_VerifyPix(self, in_pix);

	holder = TList_Locate(self, in_pix);
	if(!holder->fPrev){
		/* already unchained */
		TList_Unlocate(self, in_pix);
		return;
	}

	self->fLength--; SLIM_ASSERT(self->fLength >= 0);
	if (in_pix == self->fFirst)
		self->fFirst = TList_Next(self, in_pix);
	holder_prev = TList_Locate(self, holder->fPrev);
	holder_next = TList_Locate(self, holder->fNext);
	holder_prev->fNext = holder->fNext;
	holder_next->fPrev = holder->fPrev;
	TList_Unlocate(self, holder->fPrev);
	TList_Unlocate(self, holder->fNext);
	holder->fPrev = slim_pix_nil;
	TList_Unlocate(self, in_pix);
}

void
TList_ChainAfter(TList *self, slim_pix in_after_this, slim_pix in_pix)
{
	TListItemHolder *holder;

	holder = TList_Locate(self, in_pix);
	if (holder->fPrev != slim_pix_nil)
		TList_Unchain(self, in_pix);
	TList_ChainAfterX(self, in_after_this, in_pix, holder);
	TList_Unlocate(self, in_pix);
}

void
TList_ChainBefore(TList *self, slim_pix in_before_this, slim_pix in_pix)
{
	TListItemHolder *holder;

	holder = TList_Locate(self, in_pix);
	if (holder->fPrev != slim_pix_nil)
		TList_Unchain(self, in_pix);
	TList_ChainBeforeX(self, in_before_this, in_pix, holder);
	TList_Unlocate(self, in_pix);
}

slim_bool
TList_IsChained(TList *self, slim_pix in_pix)
{
	TListItemHolder *holder;
	slim_bool chained;
	
	holder = TList_Locate(self, in_pix);
	chained = (holder->fPrev != slim_pix_nil);
	SLIM_ASSERT(SLIM_IF_THEN(chained, (slim_int)holder->fPrev));
	TList_Unlocate(self, in_pix);
	return chained;
}

/*
	Returns the pix of n-th item.
	The first is 0-th.
	If in_n < 0 then return the pix of (-n - 1)-th item from the tail.
		List: A  B  C  D  E
		 n    0  1  2  3  4
		     -5 -4 -3 -2 -1
*/
slim_pix
TList_Nth(TList *self, slim_int in_n)
{
	slim_pix pix;
	
	if (in_n >= 0){
		if (in_n >= self->fLength)
			return slim_pix_nil;
		pix = TList_First(self);
		if (in_n <= self->fLength / 2){
			while (in_n-- > 0)
				pix = TList_NextX(self, pix);
		}else{
			in_n = self->fLength - in_n;
			while (in_n-- > 0)
				pix = TList_PrevX(self, pix);
		}
	}else{
		in_n = -in_n;
		if (in_n > self->fLength)
			return slim_pix_nil;
		pix = TList_First(self);
		if (in_n <= self->fLength / 2){
			while (in_n-- > 0)
				pix = TList_PrevX(self, pix);
		}else{
			in_n = self->fLength - in_n;
			while (in_n-- > 0)
				pix = TList_NextX(self, pix);
		}
	}
	return pix;
}

/*
	Returns the ordinal position of the item in_pix.
	If in_pix is not found or list is empty, returns -1.
*/
slim_int
TList_Order(TList *self, slim_pix in_pix)
{
	slim_int n;
	slim_pix pix;

	TList_VerifyPix(self, in_pix);

	pix = TList_First(self);
	if (pix == slim_pix_nil)
		return -1;
	n = 0;
	while (pix){
		if (pix == in_pix)
			return n;
		n++;
		pix = TList_Next(self, pix);
	}
	return -1;
}

/* API (TSpecList) */

slim_bool
TSpecList_Initialize(TSpecList *self, slim_int in_itemsize)
{
	slim_bool result;
	SLIM_FROM_PUSH(SLIM_COLL_FROM_SPECLIST);
	result = TList_Initialize(&self->fBase, sizeof(TListItemHolder), in_itemsize);
	SLIM_FROM_POP();
	return result;
}

/*
	Insert in_item just after the item indexed by in_pix.
	When in_pix is invalid, insert in_item before the first item.
*/
slim_pix
TSpecList_InsertAfter(TSpecList *self, slim_pix in_pix, void *in_item)
{
	slim_pix pix;
	TListItemHolder *holder;
	void *p;

	pix = TList_InsertAfterX(&self->fBase, in_pix, &holder);
	if (pix){
		if (in_item){
			p = (slim_byte *)holder + self->fBase.fBase.fHeaderSize;
			slim_memcpy(p, in_item, self->fBase.fBase.fItemSize);
		}
		TList_Unlocate(&self->fBase, pix);
	}
	return pix;
}

/*
	Insert in_item just before the item indexed by in_pix.
	When in_pix is nil or is invalid, insert in_item after the last item.
*/
slim_pix
TSpecList_InsertBefore(TSpecList *self, slim_pix in_pix, void *in_item)
{
	slim_pix pix;
	TListItemHolder *holder;
	void *p;

	pix = TList_InsertBeforeX(&self->fBase, in_pix, &holder);
	if (pix){
		if (in_item){
			p = (slim_byte *)holder + self->fBase.fBase.fHeaderSize;
			slim_memcpy(p, in_item, self->fBase.fBase.fItemSize);
		}
		TList_Unlocate(&self->fBase, pix);
	}
	return pix;
}

/* API (TOpaqueList) */

slim_bool
TOpaqueList_Initialize(TOpaqueList *self)
{
	slim_bool result;
	SLIM_FROM_PUSH(SLIM_COLL_FROM_OPAQUELIST);
	result = TList_Initialize(&self->fBase, sizeof(TOpaqueListItemHolder), sizeof(slim_opaque));
	SLIM_FROM_POP();
	return result;
}

/*
	Insert in_item just after the item indexed by in_pix.
	When in_pix is invalid, insert in_item before the first item.
*/
slim_pix
TOpaqueList_InsertAfter(TOpaqueList *self, slim_pix in_pix, slim_opaque in_item)
{
	slim_pix pix;
	TOpaqueListItemHolder *holder;

	pix = TList_InsertAfterX(&self->fBase, in_pix, (TListItemHolder **)&holder);
	if (pix){
		TList_Unlocate(&self->fBase, pix);
		TOpaqueList_SetItem(self, pix, in_item);
	}
	return pix;
}

/*
	Insert in_item just before the item indexed by in_pix.
	When in_pix is nil or is invalid, insert in_item after the last item.
*/
slim_pix
TOpaqueList_InsertBefore(TOpaqueList *self, slim_pix in_pix, slim_opaque in_item)
{
	slim_pix pix;
	TOpaqueListItemHolder *holder;

	pix = TList_InsertBeforeX(&self->fBase, in_pix, (TListItemHolder **)&holder);
	if (pix){
		TList_Unlocate(&self->fBase, pix);
		TOpaqueList_SetItem(self, pix, in_item);
	}
	return pix;
}

slim_bool
TList_BeginVisit(TList *self, slim_pix in_pix, TListVisit *out_visit)
{
	slim_memset(out_visit, 0, sizeof(TListVisit));
	if (TList_IsEmpty(self))
		return slim_false;
	if (in_pix == slim_pix_nil)
		in_pix = TList_First(self);
	TList_VerifyPix(self, in_pix);
	out_visit->fIndex = in_pix;
	out_visit->fItemHolder = TMemNode_Lock(&self->fBase.fBase, (slim_int)(in_pix), &out_visit->fHandle);
	return slim_true;
}

void
TList_EndVisit(TList *self, TListVisit *in_visit)
{
	if (in_visit->fHandle) {
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase.fBase, (slim_int)(in_visit->fIndex));
#else		
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(in_visit->fHandle);
#endif		
	}
}

void *
TList_VisitAt(TList *self, slim_pix in_pix, TListVisit *inout_visit)
{
	TList_VerifyPix(self, in_pix);

	SLIM_ASSERT(inout_visit->fIndex);
	SLIM_ASSERT(inout_visit->fHandle);
	SLIM_ASSERT(inout_visit->fItemHolder);
	
	if(!in_pix)
		return slim_nil;

	if (SLIM_MEMNODE_INSAMEPAGE((slim_int)in_pix, (slim_int)inout_visit->fIndex)){
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase.fBase, (slim_int)(inout_visit->fIndex));
#endif
		inout_visit->fItemHolder = (TListItemHolder *)(
			(slim_byte *)inout_visit->fItemHolder + ((slim_int)(in_pix)
													 - (slim_int)(inout_visit->fIndex)));
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Lock(&self->fBase.fBase, (slim_int)(in_pix), &inout_visit->fHandle);
#endif
	}else{
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase.fBase, (slim_int)(inout_visit->fIndex));
#else		
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(inout_visit->fHandle);
#endif		
		inout_visit->fItemHolder = TMemNode_Lock(&self->fBase.fBase, (slim_int)(in_pix), &inout_visit->fHandle);
	}
	inout_visit->fIndex = in_pix;
	return (slim_byte *)inout_visit->fItemHolder + self->fBase.fHeaderSize;
}

void *
TList_VisitFirst(TList *self, TListVisit *inout_visit)
{
	return TList_VisitAt(self, TList_First(self), inout_visit);
}

void *
TList_VisitLast(TList *self, TListVisit *inout_visit)
{
	slim_pix pix;

	pix = TList_First(self);
	TList_VisitAt(self, pix, inout_visit);
	return TList_VisitAt(self, inout_visit->fItemHolder->fPrev, inout_visit);
}

void *
TList_VisitNext(TList *self, TListVisit *inout_visit)
{
	slim_pix pix;
	
	pix = inout_visit->fItemHolder->fNext;
	if (pix == self->fFirst)
		return slim_nil;
	return TList_VisitAt(self, pix, inout_visit);
}

void *
TList_VisitPrev(TList *self, TListVisit *inout_visit)
{
	if (inout_visit->fIndex == self->fFirst)
		return slim_nil;
	return TList_VisitAt(self, inout_visit->fItemHolder->fPrev, inout_visit);
}

#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
