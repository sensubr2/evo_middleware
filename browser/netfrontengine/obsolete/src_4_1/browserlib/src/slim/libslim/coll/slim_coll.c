/*
	slim_coll.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/*
 * ObjectIterator
 */
#ifdef SLIM_CONFIG_DEBUG
void
TObjectIterator_Initialize(TObjectIterator *self)
{
	slim_memset(self, 0xA5, sizeof(*self));
	self->fLockCount = 0;
}

SLIM_API void *
TObjectIterator_Lock(TObjectIterator *self)
{
	SLIM_ASSERT(self->fLockCount >= 0);
	self->fLockCount++;
	return (*self->fLock)(self);
}

SLIM_API void
TObjectIterator_Unlock(TObjectIterator *self)
{
	self->fLockCount--;
	SLIM_ASSERT(self->fLockCount >= 0);
	if(!self->fUnlock)
		return;
	(*self->fUnlock)(self);
}

SLIM_API slim_bool
TObjectIterator_Next(TObjectIterator *self)
{
	SLIM_ASSERT(self->fLockCount == 0);
	return (*self->fNext)(self);
}

SLIM_API void
TObjectIterator_Finalize(TObjectIterator *self)
{
	SLIM_ASSERT(self->fLockCount == 0);
	if(self->fTidy){
		(*self->fTidy)(self);
	}
}
#endif /* SLIM_CONFIG_DEBUG */


/*
 * ListIterator
 */
#define TListIterator_IsDone(self) ((slim_pix)(self)->fCurPos == slim_pix_nil)

static slim_bool
(TListIterator_IsDone)(TObjectIterator *in_itr)
{
	return TListIterator_IsDone(in_itr);
}

static slim_bool
TListIterator_First(TObjectIterator *in_itr)
{
	TList *self = (TList *)in_itr->fUserData;
	in_itr->fCurPos = (slim_opaque)TList_First(self);
	return !TListIterator_IsDone(in_itr);
}

static slim_bool
TListIterator_Next(TObjectIterator *in_itr)
{
	TList *self = (TList *)in_itr->fUserData;
	if(TListIterator_IsDone(in_itr))
		return slim_false;

	in_itr->fCurPos = (slim_opaque)TList_Next(self, (slim_pix)in_itr->fCurPos);
	return !TListIterator_IsDone(in_itr);
}

static void
TList_InitIterator(TList *self, TObjectIterator *out_itr)
{
	TObjectIterator_Initialize(out_itr);

	out_itr->fUserData = (slim_opaque)self;
	out_itr->fCurPos = (slim_opaque)slim_pix_nil;
	out_itr->fIsDone = TListIterator_IsDone;
	out_itr->fFirst = TListIterator_First;
	out_itr->fNext = TListIterator_Next;
	out_itr->fLock = slim_nil;
	out_itr->fUnlock = slim_nil;
	out_itr->fTidy = slim_nil;
}

/*
 * SpecListIterator
 */

static slim_opaque
TSpecListIterator_Lock(TObjectIterator *in_itr)
{
	TSpecList *self = (TSpecList *)in_itr->fUserData;
	SLIM_ASSERT(!TListIterator_IsDone(in_itr));
	return (slim_opaque)TSpecList_LockItem(self, (slim_pix)in_itr->fCurPos);
}

static void
TSpecListIterator_Unlock(TObjectIterator *in_itr)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	SLIM_ASSERT(!TListIterator_IsDone(in_itr));
	TSpecList_UnlockItem((TSpecList *)in_itr->fUserData, (slim_pix)in_itr->fCurPos);
#else
	TSpecList *self = (TSpecList *)in_itr->fUserData;

	SLIM_ASSERT(!TListIterator_IsDone(in_itr));
	TSpecList_UnlockItem(self, (slim_pix)in_itr->fCurPos);
#endif	
}

void
TSpecList_InitIterator(TSpecList *self, TObjectIterator *out_itr)
{
	TList_InitIterator(&self->fBase, out_itr);
	out_itr->fLock = TSpecListIterator_Lock;
	out_itr->fUnlock = TSpecListIterator_Unlock;
}

/*
 * OpaqueListIterator
 */
static slim_opaque
TOpaqueListIterator_Lock(TObjectIterator *in_itr)
{
	TOpaqueList *self = (TOpaqueList *)in_itr->fUserData;
	SLIM_ASSERT(!TListIterator_IsDone(in_itr));
	return TOpaqueList_GetItem(self, (slim_pix)in_itr->fCurPos);
}

void
TOpaqueList_InitIterator(TOpaqueList *self, TObjectIterator *out_itr)
{
	TList_InitIterator(&self->fBase, out_itr);
	out_itr->fLock = TOpaqueListIterator_Lock;
}
