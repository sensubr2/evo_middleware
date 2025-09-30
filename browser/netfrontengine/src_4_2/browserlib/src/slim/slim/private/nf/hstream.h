/*
    hstream.h
	Copyright(c) 2002-2006 ACCESS CO., LTD.
	All rights are reserved by and ACCESS CO., LTD. whether the whole
	or part of the source code including any modifications.
*/

#ifndef SLIM_NF_HANDLE_STREAM_H_PRIVATE
#define SLIM_NF_HANDLE_STREAM_H_PRIVATE


SLIM_BEGIN_C_LINKAGE

typedef struct iTHStream_ iTHStream;
typedef iTHStream **THStream;

struct iTHStream_ {
	void (*fPostLockProc)(TStream *base);
	void (*fPreUnlockProc)(TStream *base);
	void (*fTidyHookProc)(TStream *base);
	TStream fBase;           /* variable length */
};

/* getter */

#define iTHStream_Base(iself) (&((iself)->fBase))
#define iTHStream_Class(iself) ((TStreamClass *)iTHStream_Base((iself))->fClass)

/* protected API */

typedef slim_bool (*TStream_InitProc)(TStream *self, TStreamClass *in_class);

#define THStream_LockX(self) (iTHStream *)slim_handle_lock((slim_handle)(self))
#define THStream_LocateX(self) (iTHStream *)slim_handle_locate((slim_handle)(self))
#define THStream_UnlockX(self) slim_handle_unlock((slim_handle)(self))
#define THStream_UnlocateX(self) slim_handle_unlocate((slim_handle)(self))

#define THStream_LockBaseX(self) (iTHStream_Base(THStream_LockX(self)))
#define THStream_LocateBaseX(self) (iTHStream_Base(THStream_LocateX(self)))
#define THStream_UnlockBaseX(self) (THStream_UnlockX(self))
#define THStream_UnlocateBaseX(self) (THStream_UnlocateX(self))

/* API */
#define THStream_LockBase(self) (iTHStream_Base(THStream_Lock(self)))
#define THStream_LocateBase(self) (iTHStream_Base(THStream_Locate(self)))
#define THStream_UnlockBase(self) (THStream_Unlock(self))
#define THStream_UnlocateBase(self) (THStream_Unlocate(self))

SLIM_END_C_LINKAGE

#endif /* end SLIM_NF_HANDLE_STREAM_H */
