/*
	strmimpl.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBINET_H_PRIVATE
#include <slim/libinet.h>
#endif

#ifndef SLIM_NF_STREAM_IMPLEMENTATION_H_PRIVATE
#define SLIM_NF_STREAM_IMPLEMENTATION_H_PRIVATE


SLIM_BEGIN_C_LINKAGE

#if 0
/*
 * StringBuffer
 */
typedef struct TStringBuffer_ TStringBuffer;
typedef struct TStringBufferClass_ TStringBufferClass;
struct TStringBufferClass_ {
	slim_int fDefaultReserveLen;
	slim_int (*fLockString)(TStringBuffer *self, slim_int in_offset, slim_byte *out_ptr, slim_int *out_len, slim_bool in_read);
	void (*fUnlockString)(TStringBuffer *self);
	slim_bool (*fReserve)(TStringBuffer *self, slim_int in_offser, slim_int in_len);
};

struct TStringBuffer_ {
	TStringBufferClass *fClass;
	slim_int fFlag;
};

/*
 * StringStream
 */

typedef struct TStringStreamClass_ TStringStreamClass;
struct TStringStreamClass_ {
	TStreamClass fBase;
};

typedef struct TStringStream_ TStringStream;
struct TStringStream_ {
	TStream fBase;
	TStringBuffer *fStringBuffer;
};

#endif

/*
 * ContentStream
 */

typedef struct TContentStreamClass_ TContentStreamClass;
struct TContentStreamClass_ {
	TStreamClass fBase;
};

typedef struct TContentStream_ TContentStream;
struct TContentStream_ {
	TStream fBase;
	TContent fContent;
};

#define TContentStream_Class(self) ((TContentStreamClass *)(self)->fClass)

/*
 * FileImpl
 */
typedef struct TFileImpl_ TFileImpl;

typedef struct TFileImplClass_ TFileImplClass;
struct TFileImplClass_ {
	slim_int (*fOpen)(TFileImpl *self, slim_char *in_path, slim_int in_flag);
	void (*fClose)(TFileImpl *self);
	slim_int (*fRead)(TFileImpl *self, void *out_buf, slim_int in_len);
	slim_int (*fWrite)(TFileImpl *self, void *in_buf, slim_int in_len);
	slim_int (*fSeek)(TFileImpl *self, slim_int in_offset, slim_int in_origin);
};

struct TFileImpl_ {
	TFileImplClass *fClass;
	slim_int fDescriptor;
	slim_int fOpenFlag;
	slim_int fLastSeekOff;
	slim_opaque fUserData;
};

#define TFileImpl_IsOpened(self) ((self)->fDescriptor != -1)
#define TFileImpl_OpenFlag(self) ((self)->fOpenFlag)

/*
 * FileStream
 */
typedef struct TFileStream_ TFileStream;
typedef struct TFileStreamClass_ TFileStreamClass;

struct TFileStreamClass_ {
	TStreamClass fBase;
	slim_int fDefaultBufferLen;
};

struct TFileStream_ {
	TStream fBase;
	TStreamBuffer fBuffer;
	TFileImpl *fFileImpl;
};

#define TFileStream_Class(self) ((TFileStreamClass *)(self)->fBase.fClass)

/*
 * RingBufStream
 */

typedef struct TRingBufStreamClass_ TRingBufStreamClass;
struct TRingBufStreamClass_ {
	TStreamClass fBase;
};

typedef struct TRingBufStream_ TRingBufStream;
struct TRingBufStream_ {
	TStream fBase;
	slim_int fBufferSize;    /* current size */
	slim_vhandle fBuffer;    /* fixed size buffer */
	slim_int fReadPos;       /* actually offset of current ReadPosition */
	slim_int fWritePos;      /* actually offset of current ReadPosition */
	slim_int fPackingThreshold;
};

/*
 * LockedMemStream
 */

typedef struct TLockedMemStreamClass_ TLockedMemStreamClass;
struct TLockedMemStreamClass_ {
	TStreamClass fBase;
};

typedef struct TLockedMemStream_ TLockedMemStream;
struct TLockedMemStream_ {
	TStream fBase;
	slim_byte *fBuffer;      /* Locked Buffer */
	slim_int  fLength;       /* Buffer Length */
};

SLIM_END_C_LINKAGE
#endif

