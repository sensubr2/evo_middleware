/*
	slim_coll_array.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

/* API */

slim_bool
TArray_Initialize(TArray *self, slim_int in_itemsize)
{
	slim_bool result;
	
 	if (in_itemsize > SLIM_MEMORY_BSIZE)
		return slim_false; /* ItemsPerPage = 0 and cause 0 divide */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (in_itemsize <= sizeof(slim_opaque))
		SLIM_FROM_PUSH(SLIM_COLL_FROM_OPAQUEARRAY);
	else
		SLIM_FROM_PUSH(SLIM_COLL_FROM_SPECARRAY);
#endif
	result = TMemNode_Initialize(&self->fBase);
	SLIM_FROM_POP();
	if (!result)
		return slim_false;
	self->fItemSize = (slim_short)in_itemsize;
	self->fHolderSize = (slim_short)SLIM_COLL_ROUNDUP(in_itemsize);
	self->fHoldersPerPage = (slim_short)(SLIM_MEMORY_BSIZE / self->fHolderSize);
	self->fPagePadding = (slim_short)(SLIM_MEMORY_BSIZE - self->fHolderSize * self->fHoldersPerPage);
	self->fItems = 0;
	return slim_true;
}

void
TArray_Finalize(TArray *self)
{
	TMemNode_Finalize(&self->fBase);
}

/*
	Allocate a new item at the tail.
*/
void *
TArray_AllocItem(TArray *self)
{
	slim_int off;
	slim_handle h;
	slim_byte *p;

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* for debug, random alloc failure */
	if (slim_memory_debug_is_alloc_failure()) {
		TMemNode_DebugNotifyAlloc(&self->fBase, -1, self->fItemSize);
		return slim_nil;
	}
#endif
	
	off = TArray_CalcOffset(self, self->fItems);
	h = TMemNode_ZeroAlloc(&self->fBase, off);
	if (h == slim_nil) {
		TMemNode_DebugNotifyAlloc(&self->fBase, -1, self->fItemSize);
		return slim_nil;
	}
	self->fItems++;
	p = slim_handle_locate(h);
	TMemNode_DebugNotifyAlloc(&self->fBase, off, self->fItemSize);
	TMemNode_DebugNotifyLocate(&self->fBase, off, 1);
	return p + SLIM_POSITIVE_MOD_P2(off, SLIM_MEMORY_BSIZE);
}

/*
	Free the last item.
*/
void
TArray_FreeItem(TArray *self)
{
	slim_int off;
	
	SLIM_ASSERT(self->fItems > 0);
	self->fItems--;
	off = TArray_CalcOffset(self, self->fItems);
	if (SLIM_POSITIVE_MOD_P2(off, SLIM_MEMORY_BSIZE) == 0)
		TMemNode_Free(&self->fBase, off);
	TMemNode_DebugNotifyFree(&self->fBase, off);
}

slim_int
TArray_CalcOffset(TArray *self, slim_int in_index)
{
	slim_int i_div;
	i_div = in_index / self->fHoldersPerPage;
	return in_index * self->fHolderSize + self->fPagePadding * i_div;
}

slim_int
TArray_AppendSpec(TArray *self, void *in_item)
{
	void *p;

	p = TArray_AllocItem(self);
	if (!p)
		return -1;
	if (in_item)
		slim_memcpy(p, in_item, self->fItemSize);
	TArray_UnlocateItem(self, self->fItems - 1);
	return self->fItems - 1;
}

slim_int
TArray_AppendOpaque(TArray *self, slim_opaque in_item)
{
	slim_opaque *p;

	p = TArray_AllocItem(self);
	if (!p)
		return -1;
	*p = in_item;
	TArray_UnlocateItem(self, self->fItems - 1);
	return self->fItems - 1;
}

void
TArray_GetSpec(TArray *self, slim_int in_index, void *out_item)
{
	void *p;

	p = TArray_LocateItem(self, in_index);
	slim_memcpy(out_item, p, self->fItemSize);
	TArray_UnlocateItem(self, in_index);
}

void
TArray_SetSpec(TArray *self, slim_int in_index, void *out_item)
{
	void *p;

	p = TArray_LocateItem(self, in_index);
	slim_memcpy(p, out_item, self->fItemSize);
	TArray_UnlocateItem(self, in_index);
}

slim_opaque
TArray_GetOpaque(TArray *self, slim_int in_index)
{
	slim_opaque *p;
	slim_opaque val;

	p = TArray_LocateItem(self, in_index);
	val = *p;
	TArray_UnlocateItem(self, in_index);
	return val;
}

void
TArray_SetOpaque(TArray *self, slim_int in_index, slim_opaque in_item)
{
	slim_opaque *p;

	p = TArray_LocateItem(self, in_index);
	*p = in_item;
	TArray_UnlocateItem(self, in_index);
}

slim_int
TArray_BeginVisit(TArray *self, slim_int in_index, TArrayVisit *out_visit)
{
#ifndef SLIM_CONFIG_REDUCE_MEMSET
	slim_memset(out_visit, 0, sizeof(TArrayVisit));
#endif
	if (TArray_IsEmpty(self))
		return 0;
	if (in_index < 0)
		in_index = 0;
	out_visit->fIndex = in_index;
	out_visit->fOffset = TArray_CalcOffset(self, in_index);
	out_visit->fItem = TMemNode_Lock(&self->fBase, out_visit->fOffset, &out_visit->fHandle);
	return TArray_Length(self);
}

void
TArray_EndVisit(TArray *self, TArrayVisit *out_visit)
{
	if (out_visit->fHandle) {
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase, (slim_int)out_visit->fOffset);
#else
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(out_visit->fHandle);
#endif
	}
}

void *
TArray_VisitAt(TArray *self, slim_int in_index, TArrayVisit *inout_visit)
{
	slim_int off;
	
	if (in_index < 0 || self->fItems <= in_index)
		return slim_nil;
	off = TArray_CalcOffset(self, in_index);
	if (SLIM_MEMNODE_INSAMEPAGE(off, inout_visit->fOffset)){
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase, (slim_int)inout_visit->fOffset);
#endif
		inout_visit->fItem = (slim_byte *)inout_visit->fItem + (off - inout_visit->fOffset);
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Lock(&self->fBase, off, &inout_visit->fHandle);
#endif
	}else{
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase, (slim_int)inout_visit->fOffset);
#else
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(inout_visit->fHandle);
#endif
		inout_visit->fItem = TMemNode_Lock(&self->fBase, off, &inout_visit->fHandle);
	}
	inout_visit->fIndex = in_index;
	inout_visit->fOffset = off;
	return inout_visit->fItem;
}

/* TFastArray */

slim_bool
TFastArray_Initialize(TFastArray *self, slim_int in_itemsize)
{
	slim_bool result;
	slim_int log2;
	
 	if (in_itemsize > SLIM_MEMORY_BSIZE)
		return slim_false; /* ItemsPerPage = 0 and cause 0 divide */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (in_itemsize <= sizeof(slim_opaque))
		SLIM_FROM_PUSH(SLIM_COLL_FROM_OPAQUEARRAY);
	else
		SLIM_FROM_PUSH(SLIM_COLL_FROM_SPECARRAY);
#endif
	result = TMemNode_Initialize(&self->fBase);
	SLIM_FROM_POP();
	if (!result)
		return slim_false;
	self->fItemSize = (slim_short)in_itemsize;
	log2 = 1;
	in_itemsize--;
	while ((in_itemsize >>= 1) != 0)
		log2++;
	self->fSizeLog = (slim_short)log2;
	self->fItems = 0;
	return slim_true;
}

void
TFastArray_Finalize(TFastArray *self)
{
	TMemNode_Finalize(&self->fBase);
}

/*
	Allocate a new item at the tail.
*/
void *
TFastArray_AllocItem(TFastArray *self)
{
	slim_int off;
	slim_handle h;
	slim_byte *p;

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* for debug, random alloc failure */
	if (slim_memory_debug_is_alloc_failure()) {
		TMemNode_DebugNotifyAlloc(&self->fBase, -1, self->fItemSize);
		return slim_nil;
	}
#endif
	
	off = TFastArray_CalcOffset(self, self->fItems);
	h = TMemNode_ZeroAlloc(&self->fBase, off);
	if (h == slim_nil) {
		TMemNode_DebugNotifyAlloc(&self->fBase, -1, self->fItemSize);
		return slim_nil;
	}
	self->fItems++;
	p = slim_handle_locate(h);
	TMemNode_DebugNotifyAlloc(&self->fBase, off, self->fItemSize);
	TMemNode_DebugNotifyLocate(&self->fBase, off, 1);
	return p + SLIM_POSITIVE_MOD_P2(off, SLIM_MEMORY_BSIZE);
}

/*
	Free the last item.
*/
void
TFastArray_FreeItem(TFastArray *self)
{
	slim_int off;
	
	SLIM_ASSERT(self->fItems > 0);
	self->fItems--;
	off = TFastArray_CalcOffset(self, self->fItems);
	if (SLIM_POSITIVE_MOD_P2(off, SLIM_MEMORY_BSIZE) == 0)
		TMemNode_Free(&self->fBase, off);
	TMemNode_DebugNotifyFree(&self->fBase, off);
}

slim_int
TFastArray_AppendSpec(TFastArray *self, void *in_item)
{
	void *p;

	p = TFastArray_AllocItem(self);
	if (!p)
		return -1;
	if (in_item)
		slim_memcpy(p, in_item, self->fItemSize);
	TFastArray_UnlocateItem(self, self->fItems - 1);
	return self->fItems - 1;
}

slim_int
TFastArray_AppendOpaque(TFastArray *self, slim_opaque in_item)
{
	slim_opaque *p;

	p = TFastArray_AllocItem(self);
	if (!p)
		return -1;
	*p = in_item;
	TFastArray_UnlocateItem(self, self->fItems - 1);
	return self->fItems - 1;
}

void
TFastArray_GetSpec(TFastArray *self, slim_int in_index, void *out_item)
{
	void *p;

	p = TFastArray_LocateItem(self, in_index);
	slim_memcpy(out_item, p, self->fItemSize);
	TFastArray_UnlocateItem(self, in_index);
}

void
TFastArray_SetSpec(TFastArray *self, slim_int in_index, void *out_item)
{
	void *p;

	p = TFastArray_LocateItem(self, in_index);
	slim_memcpy(p, out_item, self->fItemSize);
	TFastArray_UnlocateItem(self, in_index);
}

slim_opaque
TFastArray_GetOpaque(TFastArray *self, slim_int in_index)
{
	slim_opaque *p;
	slim_opaque val;

	p = TFastArray_LocateItem(self, in_index);
	val = *p;
	TFastArray_UnlocateItem(self, in_index);
	return val;
}

void
TFastArray_SetOpaque(TFastArray *self, slim_int in_index, slim_opaque in_item)
{
	slim_opaque *p;

	p = TFastArray_LocateItem(self, in_index);
	*p = in_item;
	TFastArray_UnlocateItem(self, in_index);
}

slim_int
TFastArray_BeginVisit(TFastArray *self, slim_int in_index, TArrayVisit *out_visit)
{
#ifndef SLIM_CONFIG_REDUCE_MEMSET
	slim_memset(out_visit, 0, sizeof(TArrayVisit));
#endif
	if (TFastArray_IsEmpty(self))
		return 0;
	if (in_index < 0)
		in_index = 0;
	out_visit->fIndex = in_index;
	out_visit->fOffset = TFastArray_CalcOffset(self, in_index);
	out_visit->fItem = TMemNode_Lock(&self->fBase, out_visit->fOffset, &out_visit->fHandle);
	return TFastArray_Length(self);
}

void
TFastArray_EndVisit(TFastArray *self, TArrayVisit *out_visit)
{
	if (out_visit->fHandle) {
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase, (slim_int)out_visit->fOffset);
#else
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(out_visit->fHandle);
#endif
	}
}

void *
TFastArray_VisitAt(TFastArray *self, slim_int in_index, TArrayVisit *inout_visit)
{
	slim_int off;
	
	if (in_index < 0 || self->fItems <= in_index)
		return slim_nil;
	off = TFastArray_CalcOffset(self, in_index);
	if (SLIM_MEMNODE_INSAMEPAGE(off, inout_visit->fOffset)){
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase, (slim_int)inout_visit->fOffset);
#endif
		inout_visit->fItem = (slim_byte *)inout_visit->fItem + (off - inout_visit->fOffset);
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Lock(&self->fBase, off, &inout_visit->fHandle);
#endif
	}else{
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TMemNode_Unlock(&self->fBase, (slim_int)inout_visit->fOffset);
#else
		/* slim_handle_unlock is faster than TMemNode_Unlock */
		slim_handle_unlock(inout_visit->fHandle);
#endif
		inout_visit->fItem = TMemNode_Lock(&self->fBase, off, &inout_visit->fHandle);
	}
	inout_visit->fIndex = in_index;
	inout_visit->fOffset = off;
	return inout_visit->fItem;
}

/* TRangedFastArray */

#ifdef SLIM_CONFIG_DEBUG
slim_int
TRangedFastArray_VerifyIndex(TRangedFastArray *self, slim_int in_index)
{
	SLIM_ASSERT(in_index >= TRangedFastArray_StartIndex(self));
	SLIM_ASSERT(in_index < TRangedFastArray_EndIndex(self));
	return in_index;
}
#endif

slim_bool
TRangedFastArray_Initialize(TRangedFastArray *self, slim_int in_itemsize)
{
	self->fStartIndex = 0;
	return TFastArray_Initialize(&self->fBase, in_itemsize);
}

void
TRangedFastArray_RemoveFirst(TRangedFastArray *self)
{
	slim_int off;
	
	SLIM_ASSERT(TRangedFastArray_StartIndex(self) < TRangedFastArray_EndIndex(self));
	off = TRangedFastArray_CalcOffset(self, self->fStartIndex + 1);
	if (SLIM_POSITIVE_MOD_P2(off, SLIM_MEMORY_BSIZE) == 0) {
		TMemNode_Free(&self->fBase.fBase, off - SLIM_MEMORY_BSIZE);
	}
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	off = TRangedFastArray_CalcOffset(self, self->fStartIndex);
	TMemNode_DebugNotifyFree(&self->fBase.fBase, off);
#endif
	self->fStartIndex++;
}

slim_int
TRangedFastArray_BeginVisit(TRangedFastArray *self, slim_int in_index, TArrayVisit *out_visit)
{
	slim_memset(out_visit, 0, sizeof(TArrayVisit));
	if (TRangedFastArray_IsEmpty(self))
		return 0;
	if (in_index < self->fStartIndex)
		in_index = self->fStartIndex;
	out_visit->fIndex = in_index;
	out_visit->fOffset = TRangedFastArray_CalcOffset(self, in_index);
	out_visit->fItem = TMemNode_Lock(&self->fBase.fBase, out_visit->fOffset, &out_visit->fHandle);
	return TRangedFastArray_Length(self);
}

#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
