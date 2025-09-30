/*
    nf_hstream.c
	Copyright(c) 2002-2006 ACCESS CO., LTD.
	All rights are reserved by and ACCESS CO., LTD. whether the whole
	or part of the source code including any modifications.
*/

#include <slim/libnf.h>

/*
 * Some Useful Functions
 */

/*
 * Specific Implementation
 */

/* THFileStream */

THFileImpl
HFileImpl_New(TFileImplClass *in_class, slim_opaque in_userdata)
{
	THFileImpl obj;
	TFileImpl *iobj;

	obj = (THFileImpl)slim_handle_alloc(sizeof(iTHFileImpl));
	if(obj == slim_nil){
		return slim_nil;
	}
	iobj = THFileImpl_LockBase(obj);
	if(! TFileImpl_Init(iobj, in_class, in_userdata)){
		THFileImpl_UnlockBase(obj);
		slim_handle_free((slim_handle)obj);
		return slim_nil;
	}
	THFileImpl_UnlockBase(obj);
	return obj;
}

void
THFileImpl_Delete(THFileImpl self)
{
	TFileImpl *iself;
	iself = THFileImpl_LockBase(self);
	TFileImpl_Tidy(iself);
	THFileImpl_UnlockBase(self);
	slim_handle_free((slim_handle)self);
}

TFileImpl *
THFileImpl_LockBase(THFileImpl self)
{
	iTHFileImpl *iself;
	iself = THFileImpl_Lock(self);
	return &(iself->fBase);
}

void
THFileImpl_UnlockBase(THFileImpl self)
{
	THFileImpl_Unlock(self);
}


typedef struct TFileStreamX_ TFileStreamX;

struct TFileStreamX_ {
	TFileStream fBase;
	THFileImpl fFileImplHandle;
};

SLIM_PRIVATE void
TFileStreamX_PostLockProc(TStream *base)
{
	TFileStreamX *self = (TFileStreamX*)base;
	if(self->fFileImplHandle != slim_nil){
		self->fBase.fFileImpl = THFileImpl_LockBase(self->fFileImplHandle);
	}
}

SLIM_PRIVATE void
TFileStreamX_PreUnlockProc(TStream *base)
{
	TFileStreamX *self = (TFileStreamX*)base;
	if(self->fFileImplHandle != slim_nil){
		THFileImpl_UnlockBase(self->fFileImplHandle);
	}
	self->fBase.fFileImpl = slim_nil;
}

THStream
HFileStream_New(TFileStreamClass *in_class)
{
	THStream hs;
	iTHStream  *iself;
	
	hs = HStream_NewX((TStreamClass*)in_class, sizeof(TFileStreamX), (TStream_InitProc)TFileStream_Init);
	if(hs == slim_nil){
		return slim_nil;
	}
	iself = (iTHStream*)slim_handle_locate((slim_handle)hs);
	iself->fPostLockProc = TFileStreamX_PostLockProc;
	iself->fPreUnlockProc = TFileStreamX_PreUnlockProc;
	slim_handle_unlocate((slim_handle)hs);

	return hs;
}

slim_bool
THFileStream_SetHFileImpl(THStream self, THFileImpl in_impl)
{
	TFileStreamX *iself;
	TFileImpl *impl;
	slim_bool res;

	iself = (TFileStreamX*)THStream_LockBaseX(self);
	iself->fFileImplHandle = in_impl;

	impl = THFileImpl_LockBase(in_impl);
	res = TFileStream_SetFileImpl(&iself->fBase, impl);
	THFileImpl_UnlockBase(in_impl);

	THStream_UnlockBaseX(self);

	if(res == slim_false){
		return slim_false;
	}
	return slim_true;
}

slim_int
THFileImpl_Open(THFileImpl self, slim_char *in_name, slim_int in_flag)
{
	TFileImpl *fileImpl;
	slim_int err;
	fileImpl = THFileImpl_LockBase(self);
	err = TFileImpl_Open(fileImpl, in_name, in_flag); 
	THFileImpl_UnlockBase(self);
	return err;
}

void
THFileImpl_Close(THFileImpl self)
{
	TFileImpl *fileImpl;
	fileImpl = THFileImpl_LockBase(self);
	TFileImpl_Close(fileImpl); 
	THFileImpl_UnlockBase(self);
}

/* THCombineFileStream */

typedef struct TCombineFileStreamClass_ TCombineFileStreamClass;

struct TCombineFileStreamClass_ {
	TFileStreamClass *fStreamClass;
	TFileImplClass   *fImplClass;
	slim_opaque      fUserData;
};

typedef struct TCombineFileStream_ TCombineFileStream;

struct TCombineFileStream_ {
	TFileStream fBase;
	TFileImpl   fImpl;
};

/*
typedef struct iTHCombineFileStream_ iTHCombineFileStream;
typedef iTHCombineFileStream **THCombineFileStream;

struct iTHCombineFileStream_ {
	void (*fPostLockProc)(TStream *);
	void (*fPreUnlockProc)(TStream *);
	TCombineFileStream fBase;
};
*/

SLIM_PRIVATE void
TCombineFileStream_PostLockProc(TStream *base)
{
	TCombineFileStream *self = (TCombineFileStream*)base;
	self->fBase.fFileImpl = &self->fImpl;
}

SLIM_PRIVATE void
TCombineFileStream_PreUnlockProc(TStream *base)
{
	TCombineFileStream *self = (TCombineFileStream*)base;
	self->fBase.fFileImpl = slim_nil;
}

SLIM_PRIVATE void
TCombineFileStream_Tidy(TStream *base)
{
	TCombineFileStream *self = (TCombineFileStream*)base;
	TStream_Tidy(base); /* equal TFileStream_Tidy(&(self->fBase)); */
	TFileImpl_Tidy(&(self->fImpl));
}

SLIM_PRIVATE slim_bool
TCombineFileStream_Init(TStream *base, TStreamClass *in_class)
{
	TCombineFileStream *self = (TCombineFileStream *)base;
	TCombineFileStreamClass *class = (TCombineFileStreamClass*)in_class; 
	slim_bool cond;

	cond = TFileStream_Init(&(self->fBase), class->fStreamClass);
	if(! cond){
		return slim_false;
	}

	cond = TFileImpl_Init(&(self->fImpl), class->fImplClass, class->fUserData);
	if(! cond){
		TStream_Tidy(base); /* equal TFileStream_Tidy(&(self->fBase)); */
		return slim_false;
	}
	return slim_true;
}

THStream
HCombineFileStream_New(TFileStreamClass *in_class, TFileImplClass *in_impl_class, slim_opaque in_userdata)
{
	THStream hs;
	iTHStream  *iself;
	TCombineFileStreamClass class;

	class.fStreamClass = in_class;
	class.fImplClass   = in_impl_class;
	class.fUserData    = in_userdata; /* ugh! dirty */
	hs = HStream_NewX((TStreamClass*)&class, sizeof(TCombineFileStream), TCombineFileStream_Init);
	if(hs == slim_nil){
		return slim_nil;
	}

	/* Ugh! dirty code : hayashi (2003/04/24) -> implement setter method ?*/
	iself = THStream_LockX(hs);
	iself->fPostLockProc = TCombineFileStream_PostLockProc;
	iself->fPreUnlockProc = TCombineFileStream_PreUnlockProc;
	iself->fTidyHookProc = TCombineFileStream_Tidy;
	THStream_UnlockX(hs);

	return hs;
}

TFileImpl *
THCombineFileStream_LockImpl(THCombineFileStream self)
{
	TCombineFileStream *iself;
	iself = (TCombineFileStream*)THStream_LockBaseX(self);
	return &iself->fImpl;
}

void
THCombineFileStream_UnlockImpl(THCombineFileStream self)
{
	THStream_UnlockBaseX(self);
} 

slim_int
THCombineFileStream_Open(THCombineFileStream self,
						 slim_char *in_name, slim_int in_flag)
{
	TCombineFileStream *iself;
	slim_int err;

	iself = (TCombineFileStream*)THStream_LockBaseX(self);
	err = TFileImpl_Open(&(iself->fImpl), in_name, in_flag); 
	if(TFileImpl_IsOpened(&iself->fImpl)){
		TFileStream_SetFileImpl(&(iself->fBase), &(iself->fImpl));
	}
	THStream_UnlockBaseX(self);
	return err;
}

void
THCombineFileStream_Close(THCombineFileStream self)
{
	TFileImpl *fileImpl;
	fileImpl = THCombineFileStream_LockImpl(self);
	TFileImpl_Close(fileImpl);
	THCombineFileStream_UnlockImpl(self);
}

/* TSimpleFileStream, combine HFileStream and HFileImpl */


#define THSimpleFileStream_New0() (THSimpleFileStream)slim_handle_zeroalloc(sizeof(iTHSimpleFileStream))
#define THSimpleFileStream_Delete0(self) slim_handle_free((slim_handle)(self))
#define THSimpleFileStream_Lock(self) ((iTHSimpleFileStream*)(slim_handle_lock((slim_handle)(self))))
#define THSimpleFileStream_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define THSimpleFileStream_Locate(self) ((iTHSimpleFileStream*)(slim_handle_locate((slim_handle)(self))))
#define THSimpleFileStream_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))


THSimpleFileStream
THSimpleFileStream_New(TFileStreamClass *in_class, TFileImplClass *in_impl_class)
{
	THSimpleFileStream self;
	iTHSimpleFileStream *iself;
	self = THSimpleFileStream_New0();
	if(!self)
		return slim_nil;
	iself = THSimpleFileStream_Lock(self);
	iself->fHStream = HFileStream_New(in_class);
	if(!iself->fHStream){
		THSimpleFileStream_Unlock(self);
		THSimpleFileStream_Delete0(self);
		return slim_nil;
	}
	iself->fHFileImpl = HFileImpl_New(in_impl_class, slim_nil);
	if(!iself->fHFileImpl){
		THFileStream_Delete(iself->fHStream);
		THSimpleFileStream_Unlock(self);
		THSimpleFileStream_Delete0(self);
		return slim_nil;
	}
	THSimpleFileStream_Unlock(self);
	return self;
}

slim_bool
THSimpleFileStream_Open(THSimpleFileStream self, slim_char *in_name, slim_int in_len, slim_int in_flag)
{
	slim_char *buf;
	slim_int flag, err;
	iTHSimpleFileStream *iself;
	buf = slim_memory_alloc(in_len + 1);
	if(!buf){
		return slim_false;
	}
	slim_memcpy(buf, in_name, in_len);
	buf[in_len] = SLIM_C('\0');
	flag = in_flag;

	iself = THSimpleFileStream_Lock(self);
	err = THFileImpl_Open(iself->fHFileImpl, buf, flag);
	slim_memory_free(buf);
	if(err == -1){
		THSimpleFileStream_Unlock(self);
		return slim_false;
	}
	if(!THFileStream_SetHFileImpl(iself->fHStream, iself->fHFileImpl)){
		THFileImpl_Close(iself->fHFileImpl);
		THSimpleFileStream_Unlock(self);
		return slim_false;
	}
	THSimpleFileStream_Unlock(self);
	return slim_true;
}
void
THSimpleFileStream_Close(THSimpleFileStream self)
{
	iTHSimpleFileStream *iself;
	iself = THSimpleFileStream_Lock(self);
	THFileImpl_Close(iself->fHFileImpl);
	THSimpleFileStream_Unlock(self);
}

void
THSimpleFileStream_Delete(THSimpleFileStream self)
{
	iTHSimpleFileStream *iself;
	iself = THSimpleFileStream_Lock(self);
	THFileStream_Delete(iself->fHStream);
	THFileImpl_Delete(iself->fHFileImpl);
	THSimpleFileStream_Unlock(self);
	THSimpleFileStream_Delete0(self);
}

/*
 * RingBufStream
 */

THStream
HRingBufStream_NewWithBuffer(TRingBufStreamClass *in_class, slim_int in_size)
{
	THRingBufStream obj;
	slim_bool ret;
	obj = HRingBufStream_New(in_class);
	if(obj == slim_nil){
		return slim_nil;
	}
	ret = THRingBufStream_AllocBuffer(obj, in_size);
	if(ret == slim_false){
		THStream_Delete(obj);
		return slim_nil;
	}
	return (THStream)obj;
}

slim_bool
THRingBufStream_AllocBuffer(THRingBufStream self, slim_int in_size)
{
	TRingBufStream *iself;
	slim_bool ret;
	iself = (TRingBufStream *)THStream_LockBase(self);
	ret = TRingBufStream_AllocBuffer(iself, in_size);
	THStream_UnlockBase(self);
	return ret;
}

void
THRingBufStream_FreeBuffer(THRingBufStream self)
{
	TRingBufStream *iself;
	iself = (TRingBufStream *)THStream_LockBase(self);
	TRingBufStream_FreeBuffer(iself);
	THStream_UnlockBase(self);
}

void
THRingBufStream_ResetBuffer(THRingBufStream self)
{
	TRingBufStream *iself;
	iself = (TRingBufStream *)THStream_LocateBase(self);
	TRingBufStream_ResetBuffer(iself);
	THStream_UnlocateBase(self);
}

/*
 * LockeddMemStream
 */

slim_bool
THLockedMemStream_SetBuffer(THLockedMemStream self, slim_byte *in_buf, slim_int in_buflen, slim_int in_wpos)
{
	TLockedMemStream *iself;
	slim_bool res;
	iself = (TLockedMemStream*)THStream_LockBase(self);
	res = TLockedMemStream_SetBuffer(iself, in_buf, in_buflen, in_wpos);
	THStream_UnlockBase(self);
	return res;
}

/*
 * VHandleStream
 */

slim_bool
THVHandleStream_SetVHandle(THVHandleStream self, slim_vhandle in_vh, slim_int in_readpos, slim_int in_writepos, slim_bool in_delegate)
{
	TVHandleStream *iself;
	slim_bool res;
	iself = (TVHandleStream*)THStream_LockBase(self);
	res = TVHandleStream_SetVHandle(iself, in_vh, in_readpos, in_writepos, in_delegate);
	THStream_UnlockBase(self);
	return res;
}


