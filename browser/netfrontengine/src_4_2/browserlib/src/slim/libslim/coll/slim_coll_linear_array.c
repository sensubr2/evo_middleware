/*
	slim_coll_linear_array.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/*
 * TLinearArray implementation.
 */

void*
TLinearArray_VisitAtX_Checked(TLinearArray* self, slim_int in_i, TLinearArrayVisit* in_visit)
{
	SLIM_ASSERT(0 <= in_i && in_i < self->fLength);
	return (void*)TLinearArray_VisitAtX_Direct(self, in_i, in_visit);
}

slim_bool
TLinearArray_InitializeX(TLinearArray *self, slim_int in_item_size, slim_int in_capacity)
{
	SLIM_ASSERT(0 < in_item_size);

	self->fLength   = 0;
	self->fItemSize = in_item_size;
	self->fMaxLength = 0;
	self->fRoundup = 1;
	SLIM_FROM_PUSH(SLIM_COLL_FROM_LINEARARRAY);
	self->fHandle   = slim_vhandle_alloc(in_capacity);
	SLIM_FROM_POP();

	return (slim_nil != self->fHandle);
}

void
TLinearArray_Finalize(TLinearArray *self)
{
	slim_vhandle_free(self->fHandle);
	self->fHandle = slim_nil; /* for safe */
}

void
TLinearArray_MakeEmpty(TLinearArray *self)
{
	self->fLength = 0;
}

void
TLinearArray_SetRoundup(TLinearArray *self, slim_int in_roundup)
{
	SLIM_ASSERT(SLIM_POWEROF2(in_roundup));
	self->fRoundup = in_roundup;
}

slim_bool
TLinearArray_SetLength(TLinearArray *self, slim_int in_req_len)
{
	slim_int  req_size;

	req_size = self->fItemSize*in_req_len;
	req_size = SLIM_ROUNDUP_P2(req_size, self->fRoundup);

	/* note that buffer size grows monotonically */
	if (slim_vhandle_size(self->fHandle) < req_size) {
		if (!slim_vhandle_realloc(self->fHandle, req_size)) {
			return slim_false;
		}
	}

	SLIM_ASSERT(req_size <= slim_vhandle_size(self->fHandle));
	self->fLength = in_req_len;
	if (self->fMaxLength < in_req_len)
		self->fMaxLength = in_req_len;
	return slim_true;
}

/* compatible for NF3 */

slim_int
TLinearArray_AppendN3(TLinearArray *self, void* in_item, slim_int in_n)
{
	slim_byte* buf;
	slim_int   old_len, new_len;
	slim_bool  ret;

	old_len = TLinearArray_Length(self);
	new_len = old_len + in_n;
	if (new_len <= self->fMaxLength) {
		self->fLength = new_len;
	} else {
		ret = TLinearArray_SetLength(self, new_len);
		if (!ret) {
			return -1;
		}
	}

	SLIM_ASSERT(old_len < TLinearArray_Length(self));

	buf = slim_vhandle_locate(self->fHandle);
	slim_memcpy(buf + old_len * (self->fItemSize), in_item, self->fItemSize * in_n);
	slim_vhandle_unlocate(self->fHandle);

	return old_len;
}

void
TLinearArray_GetAt(TLinearArray *self, slim_int in_i, void* out_item)
{
	void *lockedbuf;
	SLIM_ASSERT((0 <= in_i) && (in_i < self->fLength));
	lockedbuf = TLinearArray_LocateItem(self, in_i);
	slim_memcpy(out_item, lockedbuf, self->fItemSize);
	TLinearArray_UnlocateItem(self, in_i);
}

void
TLinearArray_SetItem(TLinearArray *self, slim_int in_i, void *in_item)
{
	void *lockedbuf;
	SLIM_ASSERT((0 <= in_i) && (in_i < self->fLength));
	lockedbuf = TLinearArray_LocateItem(self, in_i);
	slim_memcpy(lockedbuf, in_item, self->fItemSize);
	TLinearArray_UnlocateItem(self, in_i);
}

slim_int
TLinearArray_BeginVisit(TLinearArray *self, slim_int in_index, TLinearArrayVisit *out_visit)
{
#ifndef SLIM_CONFIG_REDUCE_MEMSET
	slim_memset(out_visit, 0, sizeof(TLinearArrayVisit));
#endif
	if (TLinearArray_IsEmpty(self))
		return 0;
	out_visit->fLockedBuffer = TLinearArray_LockBuffer(self);
	return TLinearArray_Length(self);
}
