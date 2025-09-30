/*
    hsrmimpl.h
	Copyright(c) 2002-2006 ACCESS CO., LTD.
	All rights are reserved by and ACCESS CO., LTD. whether the whole
	or part of the source code including any modifications.
*/

#ifndef SLIM_MAIL_NF_HANDLE_STREAM_IMPL_H_PRIVATE
#define SLIM_MAIL_NF_HANDLE_STREAM_IMPL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE
/* Common Wrapper */

/* Ugh! 
#define HStream_New(name)   ((THStream)HStream_NewX((TStreamClass*)&gSlim_##name##Class, sizeof(T##name), T##name##_Init))
*/

/* FileStream */

typedef struct iTHFileImpl_ iTHFileImpl;
typedef iTHFileImpl **THFileImpl;

struct iTHFileImpl_ {
	TFileImpl fBase;
};

#define THFileImpl_Locate(self) (iTHFileImpl *)slim_handle_locate((slim_handle)(self))
#define THFileImpl_Lock(self) (iTHFileImpl *)slim_handle_lock((slim_handle)(self))
#define THFileImpl_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define THFileImpl_Unlock(self) slim_handle_unlock((slim_handle)(self))

typedef THStream THFileStream; /* dummy */

#define THFileStream_Delete(self) THStream_Delete(self)

/* CombineFileStream */

typedef THStream THCombineFileStream; /* dummy */


/* SimpleFileStream */

typedef struct iTHSimpleFileStream_ **THSimpleFileStream;
#define THSimpleFileStream_PeekHStream(self) (THStream)(slim_handle_peek_handle(((slim_handle)(self)), SLIM_OFFSETOF(iTHSimpleFileStream, fHStream)))

typedef struct iTHSimpleFileStream_{
	THStream fHStream;
	THFileImpl fHFileImpl;
}iTHSimpleFileStream;


/* RingBufStream */

typedef THStream THRingBufStream; /* dummy */

#define HRingBufStream_New(in_class)  (HStream_NewX(&(in_class)->fBase, sizeof(TRingBufStream), (TStream_InitProc)TRingBufStream_Init))

/* LockedMemStream */

typedef THStream THLockedMemStream; /* dummy */

#define HLockedMemStream_New(in_class)  (HStream_NewX(&(in_class)->fBase, sizeof(TLockedMemStream), (TStream_InitProc)TLockedMemStream_Init))

/* VHandleStream */

typedef THStream THVHandleStream; /* dummy */

#define HVHandleStream_New(in_class)  (HStream_NewX(&(in_class)->fBase, sizeof(TVHandleStream), (TStream_InitProc)TVHandleStream_Init))

SLIM_END_C_LINKAGE

#endif /* end SLIM_NF_HANDLE_STREAM_IMPL_H */
