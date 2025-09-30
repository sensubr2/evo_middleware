/*
    nf_hstream.c
	Copyright(c) 2002-2006 ACCESS CO., LTD.
	All rights are reserved by and ACCESS CO., LTD. whether the whole
	or part of the source code including any modifications.
*/

#include <slim/libnf.h>

/* common API */

THStream
HStream_NewX(TStreamClass *in_class, slim_int in_size, TStream_InitProc in_init_proc)
{
	THStream obj;
	iTHStream *iobj;
	slim_int obj_size;
	slim_bool res = slim_false;

	obj_size = sizeof(iTHStream) + in_size - sizeof(TStream);
	obj = (THStream)slim_handle_zeroalloc(obj_size);
	/* asuume zore clear state filed */
	if(obj == slim_nil){
		return slim_nil;
	}
	
	if(in_init_proc != slim_nil){
		iobj = THStream_LockX(obj);
		res = (*in_init_proc)(&(iobj->fBase), in_class);
		THStream_UnlockX(obj);
	}
	if(!res){
		slim_handle_free((slim_handle)obj);
		return slim_nil;
	}
	return obj;
}

void
THStream_Delete(THStream self)
{
	iTHStream *iself;

	SLIM_ASSERT(self);

	iself =THStream_LockX(self);
	if(iself->fTidyHookProc != slim_nil){
		(*iself->fTidyHookProc)(&(iself->fBase));
	}
	else {
		TStream_Tidy(iTHStream_Base(iself));
	}
	THStream_UnlockX(self);
	slim_handle_free((slim_handle)self);
}

iTHStream *
THStream_Lock(THStream self)
{
	iTHStream *iself = THStream_LockX(self);
	if(iself->fPostLockProc){
		(*(iself->fPostLockProc))(&(iself->fBase));
	}
	return iself;
}

void
THStream_Unlock(THStream self)
{
	iTHStream *iself;
	void (*proc)(TStream *);

	iself  = THStream_LocateX(self);
	proc = iself->fPreUnlockProc;
	THStream_UnlocateX(self);
	if(proc != slim_nil){
		(*proc)(&(iself->fBase));
	}
	THStream_UnlockX(self);
}

iTHStream *
THStream_Locate(THStream self)
{
	iTHStream *iself = THStream_LocateX(self);
	if(iself->fPostLockProc){
		(*(iself->fPostLockProc))(&(iself->fBase));
	}
	return iself;
}

void
THStream_Unlocate(THStream self)
{
	iTHStream *iself;
	void (*proc)(TStream *);

	iself  = THStream_LocateX(self);
	proc = iself->fPreUnlockProc;
	THStream_UnlocateX(self);
	if(proc != slim_nil){
		(*proc)(&(iself->fBase));
	}
	THStream_UnlocateX(self);
}

/*
 *  API
 */

slim_int
THStream_Read(THStream self, slim_byte *out_buf, slim_int in_buflen,
	      slim_int *out_read_len)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_Read(iTHStream_Base(iself), out_buf, in_buflen, out_read_len);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_Write(THStream self, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_Write(iTHStream_Base(iself), in_buf, in_buflen, in_eof, out_written_len);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_SetReadWindowSize(THStream self, slim_int in_size)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_SetReadWindowSize(iTHStream_Base(iself), in_size);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_SetWriteWindowSize(THStream self, slim_int in_size)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_SetWriteWindowSize(iTHStream_Base(iself), in_size);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_LockReadWindow(THStream self, slim_byte **out_ptr, slim_int *out_len,
						slim_bool *out_eof)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_LockReadWindow(iTHStream_Base(iself), out_ptr, out_len, out_eof);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_LockWriteWindow(THStream self, slim_byte **out_ptr, slim_int *out_len,
						 slim_bool *out_eof)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_LockWriteWindow(iTHStream_Base(iself), out_ptr, out_len, out_eof);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_UnlockReadWindow(THStream self)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_UnlockReadWindow(iTHStream_Base(iself));
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_UnlockWriteWindow(THStream self, slim_bool in_sync,
						   slim_int in_sync_off, slim_int in_sync_len)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_UnlockWriteWindow(iTHStream_Base(iself), in_sync, in_sync_off, in_sync_len);
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_SeekR(THStream self, slim_int in_off, slim_int in_type,
			   slim_int *out_result_off)
{
	iTHStream *iself;
	slim_int res;

	iself = THStream_Lock(self);
	res = TStream_SeekR(iTHStream_Base(iself), in_off, in_type, out_result_off);
	THStream_Unlock(self);

	return res;
}

slim_int
THStream_SeekW(THStream self, slim_int in_off, slim_int in_type,
			   slim_int *out_result_off)
{
	iTHStream *iself;
	slim_int res;

	iself = THStream_Lock(self);
	res = TStream_SeekW(iTHStream_Base(iself), in_off, in_type, out_result_off);
	THStream_Unlock(self);

	return res;
}

slim_int
THStream_Length(THStream self)
{
	iTHStream *iself;
	slim_int res;

	SLIM_ASSERT(self);

	iself = THStream_Lock(self);
	res = TStream_Length(iTHStream_Base(iself));
	THStream_Unlock(self);
	return res;
}

slim_int
THStream_OffsetW(THStream self)
{
	iTHStream *iself;
	slim_int offset;
	SLIM_ASSERT(self);
	iself = THStream_Locate(self);
	offset = TStream_OffsetW(iTHStream_Base(iself));
	THStream_Unlocate(self);
	return offset;
}

slim_int
THStream_OffsetR(THStream self)
{
	iTHStream *iself;
	slim_int offset;
	SLIM_ASSERT(self);
	iself = THStream_Locate(self);
	offset = TStream_OffsetR(iTHStream_Base(iself));
	THStream_Unlocate(self);
	return offset;
}

slim_bool
THStream_HasEOF(THStream self)
{
	iTHStream *iself;
	slim_bool res;

	SLIM_ASSERT(self);
	iself = THStream_Locate(self);
	res = TStream_HasEOF(iTHStream_Base(iself));
	THStream_Unlocate(self);
	return res;
}


