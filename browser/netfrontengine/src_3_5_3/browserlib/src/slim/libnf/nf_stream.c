/*
	nf_stream.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>

/*
 * TStream
 */

void
TStream_Init(TStream *self, TStreamClass *in_class)
{
	self->fClass = in_class;
	self->fFeatureFlag = SLIM_FLAG_NONE;
	self->fReadOff = 0;
	self->fWriteOff = 0;
	self->fHasEOF = slim_false;
}

void
TStream_Tidy(TStream *self)
{
	if(self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
	self->fClass = slim_nil;
}

void
Stream_Initialize(TStreamClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TStreamClass));
}

void
Stream_Finalize(TStreamClass *in_class)
{
}


/*
 * TStreamBuffer
 */

slim_int
TStreamBuffer_BufferLen(TStreamBuffer *self, slim_bool in_read)
{
	slim_vhandle vh;
	vh = in_read ? self->fReadBuffer : self->fWriteBuffer;
	if(!vh)
		return 0;
	return slim_vhandle_size(vh);
}

slim_bool
TStreamBuffer_SetBufferLen(TStreamBuffer *self, slim_int in_size, slim_bool in_read)
{
	slim_vhandle vh;
	vh = in_read ? self->fReadBuffer : self->fWriteBuffer;
	if(vh){
		if(in_size <= slim_vhandle_size(vh))
			return slim_true;
		return slim_vhandle_realloc(vh, in_size);
	}
	vh = slim_vhandle_alloc(SLIM_MAX(0, in_size));
	if(!vh)
		return slim_false;
	if(in_read)
		self->fReadBuffer = vh;
	else
		self->fWriteBuffer = vh;
	return slim_true;
}


slim_int
TStreamBuffer_LockBuffer(TStreamBuffer *self, slim_byte **out_buf, slim_bool in_read)
{
	slim_vhandle vh;
	slim_byte *ptr;

	if(TStreamBuffer_IsBufferLocked(self, in_read))
		return SLIM_STREAM_E_WOULDBLOCK;
	vh = in_read ? self->fReadBuffer : self->fWriteBuffer;
	if(!vh)
		return SLIM_STREAM_E_NOTSUPPORTED;
	ptr = slim_vhandle_lock(vh);
	self->fFlag |= (in_read ? SLIM_STRMBUF_FLAG_READLOCK : SLIM_STRMBUF_FLAG_WRITELOCK);
	*out_buf = ptr;
	return SLIM_STREAM_E_OK;
}

void
TStreamBuffer_UnlockBuffer(TStreamBuffer *self, slim_bool in_read)
{
	slim_vhandle vh;
	if(!TStreamBuffer_IsBufferLocked(self, in_read))
		return;
	vh = in_read ? self->fReadBuffer : self->fWriteBuffer;
	if(!vh)
		return;
	slim_vhandle_unlock(vh);
	self->fFlag &= ~(in_read ? SLIM_STRMBUF_FLAG_READLOCK : SLIM_STRMBUF_FLAG_WRITELOCK);
}


slim_int
TStreamBuffer_LockedBuffer(TStreamBuffer *self, slim_byte **out_buf, slim_bool in_read)
{
	void *ptr;
	slim_vhandle vh;
	if(!TStreamBuffer_IsBufferLocked(self, in_read))
		return SLIM_STREAM_E_NOTSUPPORTED;

	vh = in_read ? self->fReadBuffer : self->fWriteBuffer;
	if(!vh)
		return SLIM_STREAM_E_NOTSUPPORTED;

	ptr = slim_vhandle_locate(vh);
	slim_vhandle_unlocate(vh);
	*out_buf = ptr;
	return SLIM_STREAM_E_OK;
}

slim_bool
TStreamBuffer_Initialize(TStreamBuffer *self)
{
	self->fReadBuffer = slim_nil;
	self->fWriteBuffer = slim_nil;
	self->fFlag = SLIM_FLAG_NONE;
	return slim_true;
}

void
TStreamBuffer_Finalize(TStreamBuffer  *self)
{
	SLIM_ASSERT(!TStreamBuffer_IsReadBufferLocked(self));
	SLIM_ASSERT(!TStreamBuffer_IsWriteBufferLocked(self));
	if(self->fReadBuffer)
		slim_vhandle_free(self->fReadBuffer);
	if(self->fWriteBuffer)
		slim_vhandle_free(self->fWriteBuffer);
}
 
/*
 * TStreamReaderCallback
 */

slim_bool
TStreamReaderCallback_Initialize(TStreamReaderCallback *self, StreamReaderCallback_ReadProc in_proc, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
	self->fRead = slim_nil;
	self->fRead = in_proc;
	return slim_true;
}

void
TStreamReaderCallback_Finalize(TStreamReaderCallback *self)
{
	if(self->fReader)
		TStreamReader_SetCallback(self->fReader, slim_nil);
}

/*
 * TStreamReader
 */

slim_bool
TStreamReader_SetStream(TStreamReader *self, TStream *in_stream)
{
	if(!TStream_CanRead(in_stream) || !TStream_CanSeekForward(in_stream))
		return slim_false;
	self->fStream = in_stream;
	return slim_true;
}

TStreamReaderCallback *
TStreamReader_SetCallback(TStreamReader *self, TStreamReaderCallback *in_callback)
{
	TStreamReaderCallback *prev;
	prev = self->fReaderCallback;
	self->fReaderCallback = in_callback;
	if(in_callback){
		TStreamReaderCallback_SetReader(in_callback, self);
	}
	if(prev){
		TStreamReaderCallback_SetReader(prev, slim_nil);
	}
	return prev;
}


slim_int
TStreamReader_Progress(TStreamReader *self, slim_int in_max_stay)
{
	slim_int start, err, buf_len, read_len, cur_off, elapsed_time, max_stay, exit_code;
	slim_bool is_eof, use_window;
	slim_byte *buf;

	SLIM_INT_UNINITIALIZE(buf_len);
	SLIM_BOOL_UNINITIALIZE(is_eof);
	SLIM_PTR_UNINITIALIZE(buf);

	if(TStreamReader_IsDone(self))
		return SLIM_STREAM_E_EOF;
	if(TStreamReader_IsError(self))
		return SLIM_STREAM_E_GENERIC;

	if(!self->fStream){
		TStreamReader_SetError(self);
		return SLIM_STREAM_E_GENERIC;
	}

	use_window = TStream_CanUseWindow(self->fStream);
	if(!use_window && TStreamBuffer_ReadBufferLen(&self->fBuffer) == 0){
		if(!TStreamBuffer_SetReadBufferLen(&self->fBuffer, self->fDefaultBufLen)){
			exit_code = SLIM_STREAM_E_NOMEM;
			goto exit;
		}
	}
		
	start = slimGetTickCount();
	elapsed_time = 0;
	exit_code = SLIM_STREAM_E_OK;
	do {
		if(use_window){
			err = TStream_LockReadWindow(self->fStream, &buf, &buf_len, &is_eof);
			if(err != SLIM_STREAM_E_OK){
				exit_code = err;
				goto exit;
			}
		}else{
			err = TStreamBuffer_LockReadBuffer(&self->fBuffer, &buf);
			if(err != SLIM_STREAM_E_OK){
				exit_code = err;
				goto exit;
			}
			buf_len = TStreamBuffer_ReadBufferLen(&self->fBuffer);
			read_len = 0;
			if((buf_len - self->fDataLen) > 0){
				err = TStream_Read(self->fStream, buf + self->fDataLen, buf_len - self->fDataLen, &read_len);
				if(err != SLIM_STREAM_E_OK){
					TStreamBuffer_UnlockReadBuffer(&self->fBuffer);
					exit_code = err;
					goto exit;
				}
			}
			buf_len = read_len + self->fDataLen;
			cur_off =  TStream_OffsetR(self->fStream);
			SLIM_ASSERT(err == SLIM_STREAM_E_OK);
			is_eof = TStream_HasEOF(self->fStream) && (TStream_Length(self->fStream) == cur_off);
		}

		max_stay = in_max_stay < 0 ? -1 : SLIM_MAX(0, in_max_stay - elapsed_time);
		read_len = 0;
		err = TStreamReaderCallback_Read(self->fReaderCallback, buf, buf_len, is_eof, max_stay, &read_len);

		if(use_window){
			TStream_UnlockReadWindow(self->fStream);
			if(read_len > 0){
				err = TStream_SeekR(self->fStream, read_len, SLIM_SEEK_CUR, &cur_off);
				SLIM_ASSERT(err == SLIM_STREAM_E_OK);
			}
		}else{
			self->fDataLen = buf_len - read_len;
			if(read_len > 0 && self->fDataLen > 0){
				slim_memmove(buf, buf + read_len, self->fDataLen);
			}
			TStreamBuffer_UnlockReadBuffer(&self->fBuffer);
		}

		if(err != SLIM_STREAM_E_OK){
			exit_code = err;
			goto exit;
		}

		elapsed_time = (slimGetTickCount() - start);
	}while(in_max_stay < 0 || (in_max_stay - elapsed_time) > 0);

	return SLIM_STREAM_E_WOULDBLOCK;

exit:
	switch(exit_code){
	case SLIM_STREAM_E_WOULDBLOCK:
		break;
	case SLIM_STREAM_E_EOF:
		TStreamReader_SetDone(self);
		break;
	default:
		TStreamReader_SetError(self);
		break;
	}
	return exit_code;
}

#define SLIM_STRMREADER_DEFAULT_BUFLEN 4096

slim_bool
TStreamReader_Initialize(TStreamReader *self)
{
	self->fFlag = SLIM_FLAG_NONE;
	self->fStream = slim_nil;
	self->fReaderCallback = slim_nil;

	self->fDefaultBufLen = SLIM_STRMREADER_DEFAULT_BUFLEN;
	self->fDataLen = 0;
	TStreamBuffer_Initialize(&self->fBuffer);
	return slim_true;
}

void
TStreamReader_Finalize(TStreamReader *self)
{
	if(self->fReaderCallback)
		TStreamReaderCallback_SetReader(self->fReaderCallback, slim_nil);
	TStreamBuffer_Finalize(&self->fBuffer);
}

/*
 * TStreamPipe
 */

slim_bool
TStreamPipe_SetOutputStream(TStreamPipe *self, TStream *in_stream)
{
	if(!TStream_CanWrite(in_stream))
		return slim_false;
	self->fOutputStream = in_stream;
	return slim_true;
}

static slim_int
TStreamPipe_Read(TStreamReaderCallback *in_self, slim_byte *in_buf, slim_int in_len, slim_bool in_eof, slim_int in_max_stay, slim_int *out_read_len)
{
	TStreamPipe *self = (TStreamPipe *)in_self->fUserData;
	if(!self->fOutputStream)
		return SLIM_STREAM_E_GENERIC;
	return TStream_Write(self->fOutputStream, in_buf, in_len, in_eof, out_read_len);
}


slim_bool
TStreamPipe_Initialize(TStreamPipe *self)
{
	if(!TStreamReader_Initialize(&self->fBase))
		return slim_false;

	self->fOutputStream = slim_nil;
	TStreamReaderCallback_Initialize(&self->fCallback, TStreamPipe_Read, (slim_opaque)self);
	TStreamReader_SetCallback(&self->fBase, &self->fCallback);
	return slim_true;
}

void
TStreamPipe_Finalize(TStreamPipe *self)
{
	TStreamReaderCallback_Finalize(&self->fCallback);
	TStreamReader_Finalize(&self->fBase);
}
