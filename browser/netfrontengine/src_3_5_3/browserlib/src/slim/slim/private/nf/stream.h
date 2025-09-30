/*
	stream.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_STREAM_H_PRIVATE
#define SLIM_NF_STREAM_H_PRIVATE

SLIM_BEGIN_C_LINKAGE
/*
 * Stream
 */

enum {
	SLIM_STREAM_E_OK = 0,
	SLIM_STREAM_E_NOMEM,
	SLIM_STREAM_E_WOULDBLOCK,
	SLIM_STREAM_E_IOSLEEP,
	SLIM_STREAM_E_EOF,
	SLIM_STREAM_E_NOTSUPPORTED,
	SLIM_STREAM_E_GENERIC,
	SLIM_STREAM_EXCEPTIONS
};

#define SLIM_STREAM_FEATURE_READ	0x00000001
#define SLIM_STREAM_FEATURE_WRITE	0x00000002
#define SLIM_STREAM_FEATURE_SEEKFWD	0x00000004
#define SLIM_STREAM_FEATURE_SEEKBWD	0x00000008
#define SLIM_STREAM_FEATURE_READ_WINDOW	   0x00000010
#define SLIM_STREAM_FEATURE_WRITE_WINDOW   0x00000020
#define SLIM_STREAM_FEATURE_WINDOW        (SLIM_STREAM_FEATURE_READ_WINDOW | SLIM_STREAM_FEATURE_WRITE_WINDOW)
#define SLIM_STREAM_FEATURE_ONMEMORY	0x00000040

/* API */

#define TStream_GetFeature(self, flag) (((self)->fFeatureFlag & (flag)) == (flag))
#define TStream_CanReadOrWrite(self, read) TStream_GetFeature((self), (read) ? SLIM_STREAM_FEATURE_READ : SLIM_STREAM_FEATURE_WRITE)
#define TStream_CanRead(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_READ)	
#define TStream_CanWrite(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_WRITE)	
#define TStream_CanReadWrite(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_READ|SLIM_STREAM_FEATURE_WRITE)
#define TStream_CanSeekForward(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_SEEKFWD)
#define TStream_CanSeekBackward(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_SEEKBWD)
#define TStream_CanSeekBidirection(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_SEEKFWD|SLIM_STREAM_FEATURE_SEEKBWD)
#define TStream_CanUseWindow(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_WINDOW)
#define TStream_IsOnMemory(self) TStream_GetFeature((self), SLIM_STREAM_FEATURE_ONMEMORY)

#define TStream_Read(self,out_buf,in_buflen,out_read_len) ( \
	(!(self)->fClass->fRead) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fRead)((self), (out_buf), (in_buflen), (out_read_len)) \
)
#define TStream_Write(self,in_buf,in_buflen,in_eof,out_written_len) ( \
	(!(self)->fClass->fWrite) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fWrite)((self), (in_buf), (in_buflen), (in_eof), (out_written_len)) \
)
#define TStream_SetReadWindowSize(self, in_size) ( \
	(!(self)->fClass->fSetWindowSize) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fSetWindowSize)((self), (in_size), slim_true) \
)
#define TStream_SetWriteWindowSize(self, in_size) ( \
	(!(self)->fClass->fSetWindowSize) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fSetWindowSize)((self), (in_size), slim_false) \
)
#define TStream_LockReadWindow(self, out_ptr, out_len, out_eof) ( \
	(!(self)->fClass->fLockWindow) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fLockWindow)((self), (out_ptr), (out_len), (out_eof), slim_true) \
)
#define TStream_LockWriteWindow(self, out_ptr, out_len, out_eof) ( \
	(!(self)->fClass->fLockWindow) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fLockWindow)((self), (out_ptr), (out_len), (out_eof), slim_false) \
)
#define TStream_UnlockReadWindow(self) ( \
	(!(self)->fClass->fUnlockWindow) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fUnlockWindow)((self), slim_false, 0, 0, slim_true) \
)
#define TStream_UnlockWriteWindow(self, in_sync, in_sync_off, in_sync_len) ( \
	(!(self)->fClass->fUnlockWindow) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fUnlockWindow)((self), (in_sync), (in_sync_off), (in_sync_len), slim_false) \
)
#define TStream_SeekR(self, in_off, in_type, out_result_off) ( \
	(!(self)->fClass->fSeek) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fSeek)((self), (in_off), (in_type), (out_result_off), slim_true) \
)
#define TStream_SeekW(self, in_off, in_type, out_result_off) ( \
	(!(self)->fClass->fSeek) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fSeek)((self), (in_off), (in_type), (out_result_off), slim_false) \
)
#define TStream_OffsetR(self) ((self)->fReadOff)
#define TStream_OffsetW(self) ((self)->fWriteOff)
#define TStream_Length(self) ( \
	(!(self)->fClass->fLength) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fClass->fLength)((self)) \
)
#define TStream_HasEOF(self) ((self)->fHasEOF)
#define TStream_SetEOF(self, flag) ((self)->fHasEOF = flag)


/*
 * StreamFilter
 */

typedef struct TStreamFilter_ TStreamFilter;

typedef struct TStreamFilterClass_ TStreamFilterClass;
struct TStreamFilterClass_ {
	TStreamClass fBase;
	slim_int (*fSetStream)(TStreamFilter *self, TStream *in_stream);
};

struct TStreamFilter_ {
	TStream fBase;
	slim_int fMaxStayTime;
};

#define TStreamFilter_Class(self) ((TStreamFilterClass *)(self)->fBase.fClass)
#define TStreamFilter_SetMaxStayTime(self,time) ((self)->fMaxStayTime = (time))
#define TStreamFilter_SetStream(self, stream) ( \
	(!TStreamFilter_Class((self))->fSetStream) ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*TStreamFilter_Class((self))->fSetStream)((self), (stream)) \
)

/*
 * StreamBuffer
 */
#define SLIM_STRMBUF_FLAG_READLOCK 0x00000001
#define SLIM_STRMBUF_FLAG_WRITELOCK 0x00000002
typedef struct TStreamBuffer_ TStreamBuffer;
struct TStreamBuffer_ {
	slim_int fFlag;
	slim_vhandle fReadBuffer;
	slim_vhandle fWriteBuffer;
};

#define TStreamBuffer_IsBufferLocked(self, read) ((self)->fFlag & ((read) ? SLIM_STRMBUF_FLAG_READLOCK : SLIM_STRMBUF_FLAG_WRITELOCK))
#define TStreamBuffer_IsReadBufferLocked(self) TStreamBuffer_IsBufferLocked((self), slim_true)
#define TStreamBuffer_IsWriteBufferLocked(self) TStreamBuffer_IsBufferLocked((self), slim_false)
#define TStreamBuffer_ReadBufferLen(self) TStreamBuffer_BufferLen((self), slim_true)
#define TStreamBuffer_WriteBufferLen(self) TStreamBuffer_BufferLen((self), slim_false)
#define TStreamBuffer_SetReadBufferLen(self, size) TStreamBuffer_SetBufferLen((self),(size),slim_true)
#define TStreamBuffer_SetWriteBufferLen(self, size) TStreamBuffer_SetBufferLen((self),(size),slim_false)
#define TStreamBuffer_LockReadBuffer(self,buf) TStreamBuffer_LockBuffer((self),(buf),slim_true)
#define TStreamBuffer_LockWriteBuffer(self,buf) TStreamBuffer_LockBuffer((self),(buf),slim_false)
#define TStreamBuffer_UnlockReadBuffer(self) TStreamBuffer_UnlockBuffer((self), slim_true)
#define TStreamBuffer_UnlockWriteBuffer(self) TStreamBuffer_UnlockBuffer((self), slim_false)
#define TStreamBuffer_LockedReadBuffer(self,buf) TStreamBuffer_LockedBuffer((self),(buf),slim_true)
#define TStreamBuffer_LockedWriteBuffer(self,buf) TStreamBuffer_LockedBuffer((self),(buf),slim_false)

/*
 * StreamReaderCallback interface
 */
typedef struct TStreamReader_ TStreamReader;

typedef struct TStreamReaderCallback_ TStreamReaderCallback;
typedef slim_int (*StreamReaderCallback_ReadProc)(TStreamReaderCallback *self, slim_byte *in_buf, slim_int in_len, slim_bool in_eof, slim_int in_max_stay, slim_int *out_read_len);
struct TStreamReaderCallback_ {
	slim_opaque fUserData;
	TStreamReader *fReader;
	slim_int fMaxStayTime;
	StreamReaderCallback_ReadProc fRead;
};

#define TStreamReaderCallback_Read(self,buf,len,eof,max_stay,rlen) ( \
	!(self)->fRead ? SLIM_STREAM_E_NOTSUPPORTED \
	: (*(self)->fRead)((self),(buf),(len),(eof),(max_stay),(rlen)) \
)
#define TStreamReaderCallback_SetReader(self, reader) ((self)->fReader = (reader))

/*
 * StreamReader
 */

#define SLIM_STRMREADER_FLAG_DONE	0x00000001
#define SLIM_STRMREADER_FLAG_ERROR	0x00000002

struct TStreamReader_ {
	slim_int fFlag;
	TStream *fStream;
	TStreamReaderCallback *fReaderCallback;
	/* for faking window */
	TStreamBuffer fBuffer;
	slim_int fDataLen;
	slim_int fDefaultBufLen;
};

#define TStreamReader_SetDone(self) ((self)->fFlag |= SLIM_STRMREADER_FLAG_DONE)
#define TStreamReader_IsDone(self) ((self)->fFlag & SLIM_STRMREADER_FLAG_DONE)
#define TStreamReader_SetError(self) ((self)->fFlag |= SLIM_STRMREADER_FLAG_ERROR)
#define TStreamReader_IsError(self) ((self)->fFlag & SLIM_STRMREADER_FLAG_ERROR)

/*
 * StreamPipe
 */

typedef struct TStreamPipe_ TStreamPipe;
struct TStreamPipe_ {
	TStreamReader fBase;
	TStream *fOutputStream;
	TStreamReaderCallback fCallback;
};

#define TStreamPipe_SetInputStream(self,strm) TStreamReader_SetStream(&(self)->fBase, (strm))

SLIM_END_C_LINKAGE

#endif
