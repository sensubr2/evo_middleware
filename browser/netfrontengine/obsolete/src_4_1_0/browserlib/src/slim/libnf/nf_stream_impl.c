/*
	nf_stream_impl.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>

#if 0
/*
 * StringStream
 */

void
TStringStream_SetStringBuffer(TStringStream *self, TStringBuffer *in_buffer)
{
	self->fBase.fFeatureFlag &= ~(SLIM_STREAM_FEATURE_READ|SLIM_STREAM_FEATURE_WRITE|SLIM_STREAM_FEATURE_SEEKBWD);
	self->fStringBuffer = in_buffer;

	if(in_buffer){
		self->fBase.fFeatureFlag |= (SLIM_STREAM_FEATURE_READ|SLIM_STREAM_FEATURE_WRITE);
		if(TStringBuffer_CanSeekBackward(in_buffer))
			self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_SEEKBWD;
	}
	self->fBase.fReadOff = self->fBase.fWriteOff = 0;
}

slim_bool
TStringStream_Init(TStringStream *self, TStringStreamClass *in_class)
{
	TStream_Init(&self->fBase, &in_class->fBase);
	self->fBase.fFeatureFlag = ( 
		SLIM_STREAM_FEATURE_SEEKFWD
		| SLIM_STREAM_FEATURE_WINDOW
		| SLIM_STREAM_FEATURE_ONMEMORY
		);
	self->fStringBuffer = slim_nil;
	return slim_true;
}


/* Stream implementation */

static slim_int
TStringStream_SetWindowSize(TStream *in_self, slim_int in_size, slim_bool in_read)
{
	TStringStream *self = (TStringStream *)in_self;
	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}
	if(!in_read){
		TStringBuffer_SetReserveLen(self->fStringBuffer, in_size);
	}
	return SLIM_STREAM_E_OK;
}

static slim_int
TStringStream_LockWindow(TStream *in_self, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read)
{
	TStringStream *self = (TStringStream *)in_self;
	slim_int buf_len, err, cur_off;
	slim_byte *buf;

	*out_ptr = slim_nil;
	*out_len = 0;
	*out_eof = slim_false;

	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	cur_off = in_read ? self->fBase.fReadOff : self->fBase.fWriteOff;
	err = TStringBuffer_LockString(self->fStringBuffer, cur_off, &buf, &buf_len, in_read);
	if(err != SLIM_STREAM_E_OK)
		return err;

	*out_ptr = buf;
	*out_len = buf_len;
	if(in_read){
		*out_eof = TStream_HasEOF(in_self) && (TStringBuffer_Length(self->fStringBuffer) == (self->fBase.fReadOff + buf_len));
	}
	return SLIM_STREAM_E_OK;
}

static slim_int
TStringStream_UnlockWindow(TStream *in_self, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read)
{
	TStringStream *self = (TStringStream *)in_self;

	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	TStringBuffer_UnlockString(self->fStringBuffer);
	return SLIM_STREAM_E_OK;
}

static slim_int
TStringStream_Seek(TStream *in_self, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read)
{
	TStringStream *self = (TStringStream *)in_self;
	slim_int cur_len, cur_off, new_off, buf_len, err;
	slim_byte *buf;

	cur_off = in_read ? self->fBase.fReadOff : self->fBase.fWriteOff;
	*out_result_off = cur_off;

	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	cur_len = TStringBuffer_Length(self->fStringBuffer);

	switch(in_type){
	case SLIM_SEEK_SET:
		new_off = SLIM_MAX(0, SLIM_MIN(cur_len, in_off));
		break;
	case SLIM_SEEK_CUR:
		new_off = SLIM_MAX(0, SLIM_MIN(cur_len, cur_off + in_off));
		break;
	case SLIM_SEEK_END:
		new_off = SLIM_MAX(0, SLIM_MIN(cur_len, cur_len + in_off));
		break;
	}

	err = TStringBuffer_LockString(self->fStringBuffer, new_off, &buf, &buf_len, in_read);
	if(err != SLIM_E_OK)
		return SLIM_STREAM_E_GENERIC;
	TStringBuffer_UnlockString(self->fStringBuffer);
	if(in_read)
		self->fBase.fReadOff = new_off;
	else
		self->fBase.fWriteOff = new_off;

	*out_result_off = new_off;
	return SLIM_STREAM_E_OK;
}

static slim_int
TStringStream_Length(TStream *in_self)
{
	TStringStream *self = (TStringStream *)in_self;

	if(!self->fStringBuffer)
		return 0;
	return TStringBuffer_Length(self->fStringBuffer);
}

static slim_int
TStringStream_Read(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	slim_byte *buf;
	slim_int cur_off, err, buf_len;
	slim_bool eof;

	err = TStringStream_LockWindow(in_self, &buf, &buf_len, &eof, slim_true);
	if(err != SLIM_STREAM_E_OK){
		return err;
	}

	*out_read_len = SLIM_MIN(buf_len, in_buflen);
	slim_memcpy(out_buf, buf, *out_read_len);
	TStringStream_UnlockWindow(in_self, slim_false, 0, 0, slim_true);

	TStringStream_Seek(in_self, *out_read_len, SLIM_SEEK_CUR, &cur_off, slim_true);
	return SLIM_STREAM_E_OK;
}

static slim_int
TStringStream_Write(TStream *in_self, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	TStringStream *self = (TStringStream *)in_self;
	slim_byte *buf;
	slim_int cur_off, written_len, err, buf_len;
	slim_bool eof;

	err = TStringStream_SetWindowSize(in_self, in_buflen, slim_false);
	if(err != SLIM_STREAM_E_OK){
		return err;
	}

	err = TStringStream_LockWindow(in_self, &buf, &buf_len, &eof, slim_false);
	if(err != SLIM_STREAM_E_OK){
		return err;
	}

	written_len = SLIM_MIN(buf_len, in_buflen);
	slim_memcpy(buf, in_buf, written_len);
	*out_written_len = written_len;
	TStringStream_UnlockWindow(in_self, slim_true, 0, &written_len, slim_false);
	SLIM_ASSERT(*out_written_len == written_len);

	TStringStream_Seek(in_self, *out_written_len, SLIM_SEEK_CUR, &cur_off, slim_false);

	if(in_eof && (*out_written_len == in_buflen))
		self->fBase.fHasEOF = slim_true;
	else
		self->fBase.fHasEOF = slim_false;

	return SLIM_STREAM_E_OK;
}

void
StringStream_Initialize(TStringStreamClass *in_class)
{
	Stream_Initialize(&in_class->fBase);
	in_class->fBase.fRead = TStringStream_Read;
	in_class->fBase.fWrite = TStringStream_Write;
	in_class->fBase.fSetWindowSize = TStringStream_SetWindowSize;
	in_class->fBase.fLockWindow = TStringStream_LockWindow;
	in_class->fBase.fUnlockWindow = TStringStream_UnlockWindow;
	in_class->fBase.fSeek = TStringStream_Seek;
	in_class->fBase.fLength = TStringStream_Length;
}

void
StringStream_Finalize(TStringStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}

#endif

#ifdef SLIM_NF_CONFIG_USE_CONTENT_STREAM 
/*
 * ContentStream
 */

void
TContentStream_SetContent(TContentStream *self, TContent in_content)
{
	self->fContent = in_content;
	if(!in_content){
		self->fBase.fFeatureFlag &= ~SLIM_STREAM_FEATURE_READ;
		self->fBase.fHasEOF = slim_false;
	}else{
		self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_READ;
		self->fBase.fHasEOF = TContent_CheckDone(in_content);
	}
	self->fBase.fReadOff = 0;
}

slim_bool
TContentStream_Init(TContentStream *self, TContentStreamClass *in_class)
{
	TStream_Init(&self->fBase, &in_class->fBase);
	self->fBase.fFeatureFlag = ( 
		SLIM_STREAM_FEATURE_SEEKFWD
		| SLIM_STREAM_FEATURE_SEEKBWD
		| SLIM_STREAM_FEATURE_WINDOW
		| SLIM_STREAM_FEATURE_ONMEMORY
		);
	self->fContent = slim_nil;
	return slim_true;
}

static slim_int
TContentStream_GetVHandle(TContentStream *self, slim_vhandle *out_vh, slim_int *out_cur_len, slim_int *out_remain_len)
{
	if(!self->fContent)
		return SLIM_STREAM_E_NOTSUPPORTED;

	*out_vh = TContent_Content(self->fContent);
	*out_cur_len = TContent_CurrentLength(self->fContent);
	*out_remain_len = (*out_cur_len) - self->fBase.fReadOff;
	self->fBase.fHasEOF = TContent_CheckDone(self->fContent);
	if(!*out_vh || *out_cur_len < 1 || *out_remain_len < 1){
		return TStream_HasEOF(&self->fBase) ? SLIM_STREAM_E_EOF : SLIM_STREAM_E_WOULDBLOCK;
	}
	return SLIM_STREAM_E_OK;
}

/* Stream implementation */

static slim_int
TContentStream_Read(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	TContentStream *self = (TContentStream *)in_self;
	slim_byte *buf;
	slim_int cur_len, remain_len, read_len, err;
	slim_vhandle vh;

	*out_read_len = 0;
	if(!TStream_CanRead(in_self))
		return SLIM_STREAM_E_NOTSUPPORTED;

	err = TContentStream_GetVHandle(self, &vh, &cur_len, &remain_len);
	if(err != SLIM_STREAM_E_OK)
		return err;

	read_len = SLIM_MIN(remain_len, in_buflen);
	if(read_len > 0){
		buf = slim_vhandle_locate(vh);
		slim_memcpy(out_buf, buf + self->fBase.fReadOff, read_len);
		slim_vhandle_unlocate(vh);
	}
	*out_read_len = read_len;
	self->fBase.fReadOff += read_len;
	return SLIM_STREAM_E_OK;
}


static slim_int
TContentStream_SetWindowSize(TStream *in_self, slim_int in_size, slim_bool in_read)
{
	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}
	return SLIM_STREAM_E_OK;
}

static slim_int
TContentStream_LockWindow(TStream *in_self, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read)
{
	TContentStream *self = (TContentStream *)in_self;
	slim_vhandle vh;
	slim_int remain_len, cur_len, err;
	slim_byte *buf;

	*out_ptr = slim_nil;
	*out_len = 0;
	*out_eof = slim_false;

	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	err = TContentStream_GetVHandle(self, &vh, &cur_len, &remain_len);
	if(err != SLIM_STREAM_E_OK)
		return err;
	buf = slim_vhandle_lock(vh);
	*out_ptr = buf + self->fBase.fReadOff;
	*out_len = remain_len;
	*out_eof = TStream_HasEOF(in_self) && (cur_len == (self->fBase.fReadOff + remain_len));
	return SLIM_STREAM_E_OK;
}

static slim_int
TContentStream_UnlockWindow(TStream *in_self, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read)
{
	TContentStream *self = (TContentStream *)in_self;
	slim_vhandle vh;
	slim_int remain_len, cur_len, err;

	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}
	err = TContentStream_GetVHandle(self, &vh, &cur_len, &remain_len);
	if(err != SLIM_STREAM_E_OK)
		return err;

	slim_vhandle_unlock(vh);
	return SLIM_STREAM_E_OK;
}

static slim_int
TContentStream_Seek(TStream *in_self, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read)
{
	TContentStream *self = (TContentStream *)in_self;
	slim_int cur_len;
	*out_result_off = self->fBase.fReadOff;

	if(!TStream_CanReadOrWrite(in_self, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}
	cur_len = TContent_CurrentLength(self->fContent);

	switch(in_type){
	case SLIM_SEEK_SET:
		self->fBase.fReadOff = SLIM_MAX(0, SLIM_MIN(cur_len, in_off));
		break;
	case SLIM_SEEK_CUR:
		self->fBase.fReadOff = SLIM_MAX(0, SLIM_MIN(cur_len, self->fBase.fReadOff + in_off));
		break;
	case SLIM_SEEK_END:
		self->fBase.fReadOff = SLIM_MAX(0, SLIM_MIN(cur_len, cur_len + in_off));
		break;
	}

	*out_result_off = self->fBase.fReadOff;
	return SLIM_STREAM_E_OK;
}

static slim_int
TContentStream_Length(TStream *in_self)
{
	TContentStream *self = (TContentStream *)in_self;

	if(!self->fContent)
		return 0;
	return TContent_CurrentLength(self->fContent);
}

void
ContentStream_Initialize(TContentStreamClass *in_class)
{
	Stream_Initialize(&in_class->fBase);
	in_class->fBase.fRead = TContentStream_Read;
	in_class->fBase.fWrite = slim_nil;
	in_class->fBase.fSetWindowSize = TContentStream_SetWindowSize;
	in_class->fBase.fLockWindow = TContentStream_LockWindow;
	in_class->fBase.fUnlockWindow = TContentStream_UnlockWindow;
	in_class->fBase.fSeek = TContentStream_Seek;
	in_class->fBase.fLength = TContentStream_Length;
}

void
ContentStream_Finalize(TContentStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}
#endif /* SLIM_NF_CONFIG_USE_CONTENT_STREAM */

/*
 * FileImpl
 */

slim_bool
TFileImpl_Init(TFileImpl *self, TFileImplClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fDescriptor = -1;
	self->fOpenFlag = SLIM_FLAG_NONE;
	self->fUserData = in_userdata;
	self->fLastSeekOff = 0;
	return slim_true;
}

void
TFileImpl_Tidy(TFileImpl *self)
{
	if(self->fDescriptor != -1){
		TFileImpl_Close(self);
	}
}


slim_int
TFileImpl_Open(TFileImpl *self, slim_char *in_name, slim_int in_flag)
{
	if(self->fDescriptor != -1){
		TFileImpl_Close(self);
	}
	SLIM_LOG_FUNCENTER(TFileImpl, Open, self, ("%s flag=%d", in_name, in_flag));
	if(self->fClass->fOpen)
		self->fDescriptor = (*self->fClass->fOpen)(self, in_name, in_flag);
	else
		self->fDescriptor = slimFileOpenPeer(in_name, in_flag);
	SLIM_LOG_FUNCEXIT(("ret=%d", self->fDescriptor));
	if(self->fDescriptor == -1)
		return -1;
	self->fOpenFlag = in_flag;
	return self->fDescriptor;
}

void
TFileImpl_Close(TFileImpl *self)
{
	if(self->fDescriptor == -1)
		return;
	SLIM_LOG_FUNCENTER(TFileImpl, Close, self, (""));
	if(self->fClass->fClose)
		(*self->fClass->fClose)(self);
	else
		slimFileClosePeer(self->fDescriptor);
	SLIM_LOG_FUNCEXIT((""));
	self->fDescriptor = -1;
	self->fOpenFlag = SLIM_FLAG_NONE;
}

slim_int
TFileImpl_Read(TFileImpl *self, slim_byte *out_buf, slim_int in_len)
{
	slim_int res;

	if(self->fDescriptor == -1)
		return -1;

	SLIM_LOG_FUNCENTER(TFileImpl, Read, self, ("size=%d", in_len));
	if(self->fClass->fRead)
		res = (*self->fClass->fRead)(self, out_buf, in_len);
	else
		res =  slimFileReadPeer(self->fDescriptor, out_buf, in_len);
	SLIM_LOG_FUNCEXIT(("ret=%d", res));
	if(res > 0){
		self->fLastSeekOff += res;
	}
	return res;
}

slim_int
TFileImpl_Write(TFileImpl *self, slim_byte *in_buf, slim_int in_len)
{
	slim_int res;

	if(self->fDescriptor == -1)
		return -1;

	SLIM_LOG_FUNCENTER(TFileImpl, Write, self, ("size=%d", in_len));
	if(self->fClass->fWrite)
		res = (*self->fClass->fWrite)(self, in_buf, in_len);
	else
		res = slimFileWritePeer(self->fDescriptor, in_buf, in_len);
	SLIM_LOG_FUNCEXIT(("ret=%d", res));

	if(res > 0){
		self->fLastSeekOff += res;
	}
	return res;
}

slim_int
TFileImpl_Seek(TFileImpl *self, slim_int in_off, slim_int in_origin)
{
	slim_int res;

	if(self->fDescriptor == -1)
		return -1;

	if(in_origin == SLIM_SEEK_SET && in_off == self->fLastSeekOff){
		return self->fLastSeekOff;
	}
	if(in_origin == SLIM_SEEK_CUR && in_off == 0){
		return self->fLastSeekOff;
	}
	SLIM_LOG_FUNCENTER(TFileImpl, Seek, self, ("off=%d orig=%d", in_off, in_origin));
	if(self->fClass->fSeek)
		res =  (*self->fClass->fSeek)(self, in_off, in_origin);
	else
		res =  slimFileSeekPeer(self->fDescriptor, in_off, in_origin);
	SLIM_LOG_FUNCEXIT(("ret=%d", res));
	self->fLastSeekOff = res;
	return res;
}

void
FileImpl_Initialize(TFileImplClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TFileImplClass));
}

void
FileImpl_Finalize(TFileImplClass *in_class)
{
}


/*
 * FileStream
 */
slim_bool
TFileStream_SetFileImpl(TFileStream *self, TFileImpl *in_impl)
{
	if(in_impl && !TFileImpl_IsOpened(in_impl))
		return slim_false;
	self->fBase.fFeatureFlag &= ~(SLIM_STREAM_FEATURE_READ|SLIM_STREAM_FEATURE_WRITE);
	self->fFileImpl = in_impl;
	if(in_impl){
		if(TFileImpl_OpenFlag(in_impl) & SLIM_STREAM_READ)
			self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_READ;
		if(TFileImpl_OpenFlag(in_impl) & SLIM_STREAM_WRITE)
			self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_WRITE;
	}
	self->fBase.fReadOff = 0;
	self->fBase.fWriteOff = 0;
	return slim_true;
}

slim_bool
TFileStream_Init(TFileStream *self, TFileStreamClass *in_class)
{
	TStream_Init(&self->fBase, &in_class->fBase);
	self->fBase.fFeatureFlag = ( 
		SLIM_STREAM_FEATURE_SEEKFWD
		| SLIM_STREAM_FEATURE_SEEKBWD
		| SLIM_STREAM_FEATURE_READ_WINDOW
		);
	self->fBase.fHasEOF = slim_true;

	self->fFileImpl = slim_nil;
	if(!TStreamBuffer_Initialize(&self->fBuffer))
		return slim_false;
	return slim_true;
}

static slim_int
TFileStream_ReadFile(TFileStream *self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	slim_int read_len;
	*out_read_len = 0;
	if(!self->fFileImpl)
		return SLIM_STREAM_E_GENERIC;
	read_len = TFileImpl_Read(self->fFileImpl, out_buf, in_buflen);
	if(read_len == -1)
		return SLIM_STREAM_E_GENERIC;
	*out_read_len = read_len;
	return read_len == 0 ? SLIM_STREAM_E_EOF : SLIM_STREAM_E_OK;
}

static slim_int
TFileStream_WriteFile(TFileStream *self, slim_byte *in_buf, slim_int in_buflen, slim_int *out_written_len)
{
	slim_int written_len;
	*out_written_len = 0;
	if(!self->fFileImpl)
		return SLIM_STREAM_E_GENERIC;
	written_len = TFileImpl_Write(self->fFileImpl, in_buf, in_buflen);
	if(written_len == -1)
		return SLIM_STREAM_E_GENERIC;
	*out_written_len = written_len;
	return SLIM_STREAM_E_OK;
}

static slim_int
TFileStream_SeekFile(TFileStream *self, slim_int in_off, slim_int in_type, slim_int *out_off)
{
	slim_int cur_off;
	if(!self->fFileImpl)
		return SLIM_STREAM_E_GENERIC;
	cur_off = TFileImpl_Seek(self->fFileImpl, in_off, in_type);
	if(cur_off < 0)
		return SLIM_STREAM_E_GENERIC;
	*out_off = cur_off;
	return SLIM_STREAM_E_OK;
}

/* Stream implementation */
	
static slim_int
TFileStream_ReadWrite(TFileStream *self, slim_byte *in_buf, slim_int in_buflen, slim_int *out_len, slim_bool in_read)
{
	slim_int err, *offset, cur_off;
	if(!TStream_CanReadOrWrite(&self->fBase, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	if(TStreamBuffer_IsBufferLocked(&self->fBuffer, in_read))
		return SLIM_STREAM_E_WOULDBLOCK;

	offset = in_read ? &self->fBase.fReadOff : &self->fBase.fWriteOff;
	err = TFileStream_SeekFile(self, *offset, SLIM_SEEK_SET, &cur_off);
	if(err != SLIM_STREAM_E_OK)
		return err;
	SLIM_ASSERT(*offset == cur_off);

	if(in_read)
		err = TFileStream_ReadFile(self, in_buf, in_buflen, out_len);
	else
		err = TFileStream_WriteFile(self, in_buf, in_buflen, out_len);
	if(err != SLIM_STREAM_E_OK)
		return err;

	(*offset) += *out_len;
	return SLIM_STREAM_E_OK;
}

static slim_int
TFileStream_Read(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	TFileStream *self = (TFileStream *)in_self;
	return TFileStream_ReadWrite(self, out_buf, in_buflen, out_read_len, slim_true);
}

static slim_int
TFileStream_Write(TStream *in_self, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	TFileStream *self = (TFileStream *)in_self;
	return TFileStream_ReadWrite(self, in_buf, in_buflen, out_written_len, slim_false);
}

static slim_int
TFileStream_SetWindowSize(TStream *in_self, slim_int in_size, slim_bool in_read)
{
	TFileStream *self = (TFileStream *)in_self;
	if(!TStream_CanReadOrWrite(&self->fBase, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}
	if(!TStreamBuffer_SetBufferLen(&self->fBuffer, in_size, in_read))
		return SLIM_STREAM_E_NOMEM;
	return SLIM_STREAM_E_OK;
}

static slim_int
TFileStream_LockWindow(TStream *in_self, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read)
{
	TFileStream *self = (TFileStream *)in_self;
	slim_int read_len, buf_len, err, cur_len, off;
	slim_byte *buf;

	*out_ptr = slim_nil;
	*out_len = 0;
	*out_eof = slim_false;

	if(!TStream_CanReadOrWrite(&self->fBase, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	if(TStreamBuffer_IsBufferLocked(&self->fBuffer, in_read))
		return SLIM_STREAM_E_WOULDBLOCK;

	buf_len = TStreamBuffer_BufferLen(&self->fBuffer, in_read);
	if(buf_len == 0){
		if(!TStreamBuffer_SetBufferLen(&self->fBuffer, TFileStream_Class(self)->fDefaultBufferLen, in_read))
			return SLIM_STREAM_E_NOMEM;
		buf_len = TStreamBuffer_BufferLen(&self->fBuffer, in_read);
	}
		       
	err = TStreamBuffer_LockBuffer(&self->fBuffer, &buf, in_read);
	if(err != SLIM_STREAM_E_OK)
		return err;

	if(!in_read){
		slim_memset(buf, 0, buf_len);
		*out_ptr = buf;
		*out_len = buf_len;
		*out_eof = slim_false;
		return SLIM_STREAM_E_OK;
	}

	err = TFileStream_SeekFile(self, 0, SLIM_SEEK_END, &cur_len);
	if(err != SLIM_STREAM_E_OK){
		goto err_exit;
	}
	
	err = TFileStream_SeekFile(self, self->fBase.fReadOff, SLIM_SEEK_SET, &off);
	if(err != SLIM_STREAM_E_OK){
		goto err_exit;
	}

	err = TFileStream_ReadFile(self, buf, buf_len, &read_len);
	if(err != SLIM_STREAM_E_OK){
		goto err_exit;
	}
	
	*out_ptr = buf;
	*out_len = read_len;
	*out_eof = (cur_len <= (self->fBase.fReadOff + read_len));
	return SLIM_STREAM_E_OK;

err_exit:
	TStreamBuffer_UnlockBuffer(&self->fBuffer, in_read);
	if(err == SLIM_STREAM_E_EOF)
		*out_eof = slim_true;
	return err;
}

static slim_int
TFileStream_UnlockWindow(TStream *in_self, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read)
{
	TFileStream *self = (TFileStream *)in_self;
	slim_int write_off, off, written_len, err;
	slim_byte *buf;

	if(!TStream_CanReadOrWrite(&self->fBase, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}
	
	if(!TStreamBuffer_IsBufferLocked(&self->fBuffer, in_read)){
		return SLIM_STREAM_E_OK;
	}

	err = SLIM_STREAM_E_OK;
	if(!in_read && in_sync){
		write_off = self->fBase.fWriteOff + in_sync_off;
		err = TFileStream_SeekFile(self, write_off, SLIM_SEEK_SET, &off);
		/* Ugh! */
		SLIM_ASSERT(err == SLIM_STREAM_E_OK);
		SLIM_ASSERT(write_off == off);

		err = TStreamBuffer_LockedWriteBuffer(&self->fBuffer, &buf);
		SLIM_ASSERT(err == SLIM_STREAM_E_OK);
		err = TFileStream_WriteFile(self, buf + in_sync_off, in_sync_len, &written_len);
		if(err == SLIM_STREAM_E_OK
		   && in_sync_len != written_len){
			/* Ugh! what is right result ? */
			return SLIM_STREAM_E_WOULDBLOCK;
		}
	}
	TStreamBuffer_UnlockBuffer(&self->fBuffer, in_read);
	return err;
}

static slim_int
TFileStream_Seek(TStream *in_self, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read)
{
	TFileStream *self = (TFileStream *)in_self;
	slim_int *offset, off, err, type;

	if(!TStream_CanReadOrWrite(&self->fBase, in_read)){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	offset = in_read ? &self->fBase.fReadOff : &self->fBase.fWriteOff;
	*out_result_off = *offset;

	if(in_type == SLIM_SEEK_CUR){
		off = (*offset) + in_off;
		type = SLIM_SEEK_SET;
	}else{
		off = in_off;
		type = in_type;
	}

	err = TFileStream_SeekFile(self, off, type, out_result_off);
	if(err != SLIM_STREAM_E_OK)
		return err;
	
	*offset = *out_result_off;
	return SLIM_STREAM_E_OK;
}

static slim_int
TFileStream_Length(TStream *in_self)
{
	TFileStream *self = (TFileStream *)in_self;
	slim_int err, cur_len;

	err = TFileStream_SeekFile(self, 0, SLIM_SEEK_END, &cur_len);
	if(err != SLIM_STREAM_E_OK)
		return 0;
	return cur_len;
}

static void
TFileStream_Tidy(TStream *in_self)
{
	TFileStream *self = (TFileStream *)in_self;
	self->fFileImpl = slim_nil;
	TStreamBuffer_Finalize(&self->fBuffer);
}

/* class */

#define SLIM_FILESTRM_DEFAULTBUFLEN 4096

void
FileStream_Initialize(TFileStreamClass *in_class)
{
	Stream_Initialize(&in_class->fBase);
	in_class->fBase.fRead = TFileStream_Read;
	in_class->fBase.fWrite = TFileStream_Write;
	in_class->fBase.fSetWindowSize = TFileStream_SetWindowSize;
	in_class->fBase.fLockWindow = TFileStream_LockWindow;
	in_class->fBase.fUnlockWindow = TFileStream_UnlockWindow;
	in_class->fBase.fSeek = TFileStream_Seek;
	in_class->fBase.fLength = TFileStream_Length;
	in_class->fBase.fTidy = TFileStream_Tidy;

	in_class->fDefaultBufferLen = SLIM_FILESTRM_DEFAULTBUFLEN;
}

void
FileStream_Finalize(TFileStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}


/* 
 * RingBufStream
 */


#define TRingBufStream_LockBuffer(self) ((slim_byte *)slim_vhandle_lock((self)->fBuffer))
#define TRingBufStream_UnlockBuffer(self) (slim_vhandle_unlock((self)->fBuffer))
#define TRingBufStream_LocateBuffer(self) ((slim_byte *)slim_vhandle_locate((self)->fBuffer))
#define TRingBufStream_UnlocateBuffer(self) (slim_vhandle_unlocate((self)->fBuffer))

#define TRingBufStream_LengthX(self)  ((self)->fWritePos - (self)->fReadPos)
#define TRingBufStream_WriteRemain(self)  ((self)->fBufferSize - (self)->fWritePos)

slim_bool
TRingBufStream_AllocBuffer(TRingBufStream *self, slim_int in_size)
{
	slim_vhandle vh;
	vh = slim_vhandle_zeroalloc(in_size);
	if(vh != slim_nil){
		self->fBase.fFeatureFlag |= (SLIM_STREAM_FEATURE_READ |
									 SLIM_STREAM_FEATURE_WRITE);
		self->fBase.fReadOff = 0;
		self->fBase.fWriteOff = 0;

		self->fBuffer = vh;
#ifdef SLIM_CONFIG_DEBUG
		self->fBufferSize = in_size - 1;
#else
		self->fBufferSize = in_size;
#endif
		self->fReadPos = 0;
		self->fWritePos = 0;
		self->fPackingThreshold = in_size / 4;  /* default */
		return slim_true;
	}
	return slim_false;
}

void
TRingBufStream_FreeBuffer(TRingBufStream *self)
{
	if(self->fBuffer != slim_nil){
		slim_vhandle_free(self->fBuffer);
		self->fBuffer = slim_nil;
	} 
}

void
TRingBufStream_ResetBuffer(TRingBufStream *self)
{
	self->fBase.fReadOff = 0;
	self->fBase.fWriteOff = 0;
	self->fReadPos = 0;
	self->fWritePos = 0;
	TStream_SetEOF(&self->fBase, slim_false);
}


slim_bool
TRingBufStream_Init(TRingBufStream *self, TRingBufStreamClass *in_class)
{
	TStream_Init(&self->fBase, &in_class->fBase);
	self->fBase.fFeatureFlag = ( 
		SLIM_STREAM_FEATURE_SEEKFWD
		| SLIM_STREAM_FEATURE_WINDOW
		| SLIM_STREAM_FEATURE_ONMEMORY
		);
	self->fBuffer = slim_nil;
	return slim_true;
}

void
TRingBufStream_Tidy(TStream *self)
{
	TRingBufStream_FreeBuffer((TRingBufStream*)self);
}

static void
TRingBufStream_PackingBuffer(TRingBufStream *self)
{
	slim_byte *ptr;
	slim_int head, len;
	
	if(self->fReadPos == 0) {
		return;
	}

	head = self->fReadPos;
	len  = self->fWritePos - head;

	ptr = TRingBufStream_LocateBuffer(self);
	slim_memmove(ptr, ptr+head, len);
	TRingBufStream_UnlocateBuffer(self);

	self->fReadPos = 0;
	self->fWritePos = len;
}

static void
TRingBufStream_ResetPos(TRingBufStream *self)
{
	self->fReadPos = 0;
	self->fWritePos = 0;
}

slim_int
TRingBufStream_Read(TStream *base, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	TRingBufStream *self = (TRingBufStream*)base;
	slim_int len;
	slim_byte *buf;
  
	len = TRingBufStream_LengthX(self); 
	len = SLIM_MIN(len, in_buflen);
	if (out_buf && len > 0){
		buf = TRingBufStream_LocateBuffer(self) + self->fReadPos;
		slim_memcpy(out_buf, buf, len);
		TRingBufStream_UnlocateBuffer(self);
	}
	if (out_read_len){
		*out_read_len = len;
	}
	/* with seek */	
	self->fBase.fReadOff += len;
	self->fReadPos += len;
	if(TRingBufStream_LengthX(self) == 0) {
		TRingBufStream_ResetPos(self);
	}

	/* how to notify including EOD or not */

	return (len == in_buflen) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
}

slim_int
TRingBufStream_Write(TStream *base, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	TRingBufStream *self = (TRingBufStream*)base;
	slim_int len, wlen;
	slim_byte *buf; 

	if (TStream_HasEOF(base)){
		if (out_written_len) {
			*out_written_len = 0;
		}
		return SLIM_STREAM_E_EOF;
	}

	wlen = TRingBufStream_WriteRemain(self);
	if (wlen < in_buflen) {
		TRingBufStream_PackingBuffer(self);
		wlen = TRingBufStream_WriteRemain(self);
	}
	len = SLIM_MIN(wlen, in_buflen);
	if(len == 0){
		if (out_written_len) {
			*out_written_len = len;
		}
       	if (in_eof && in_buflen == 0) {
    		TStream_SetEOF(base, slim_true);
	    }
        return (in_buflen == 0) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
	}

	if (in_buf){
		buf = TRingBufStream_LocateBuffer(self);
		slim_memcpy(buf + self->fWritePos, in_buf, len);
		TRingBufStream_UnlocateBuffer(self);
	}
	if (out_written_len) {
		*out_written_len = len;
	}
	self->fBase.fWriteOff += len;
	self->fWritePos += len;

   	if (in_eof && len == in_buflen) {
		TStream_SetEOF(base, slim_true);
	}

	return (len == in_buflen) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
}

slim_int
TRingBufStream_SetWindowSize(TStream *base, slim_int in_size, slim_bool in_read)
{
	return SLIM_STREAM_E_NOTSUPPORTED;
}

slim_int
TRingBufStream_LockWindow(TStream *base, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read)
{
	TRingBufStream *self = (TRingBufStream*)base;
	slim_int result = SLIM_STREAM_E_OK;

	if(in_read) {
		/* Read Mode */
		if(out_ptr){
			*out_ptr = TRingBufStream_LockBuffer(self) + self->fReadPos;
		}else{
			SLIM_ASSERT(slim_false);
			result = SLIM_STREAM_E_GENERIC; /* what is correct code ? */
		}
		if(out_len){
			*out_len = TRingBufStream_LengthX(self);
		}
		if(out_eof){
			*out_eof = TStream_HasEOF(base);
		}
	} else {
		/* Write Mode */
		if(TRingBufStream_WriteRemain(self) < self->fPackingThreshold) {
			TRingBufStream_PackingBuffer(self);
		}
		if(TRingBufStream_WriteRemain(self) == 0){
			result = SLIM_STREAM_E_WOULDBLOCK;
		}

		if(out_ptr){
			*out_ptr = TRingBufStream_LockBuffer(self) + self->fWritePos;
		}
		else{
			SLIM_ASSERT(slim_false);
			result = SLIM_STREAM_E_GENERIC; /* what is correct code ? */
		}
		if(out_len){
			*out_len = TRingBufStream_WriteRemain(self);
		}
	}

	return result;
}

slim_int
TRingBufStream_UnlockWindow(TStream *base, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef TRingBufStream_UnlockBuffer
	TRingBufStream *self;
	self = (TRingBufStream*)base;
	TRingBufStream_UnlockBuffer(self);
#endif
#else
	TRingBufStream *self = (TRingBufStream*)base;
	TRingBufStream_UnlockBuffer(self);
#endif
	return SLIM_STREAM_E_OK;
}

slim_int
TRingBufStream_Seek(TStream *base, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read)
{
	TRingBufStream *self = (TRingBufStream*)base;
	slim_int off;
	slim_int res = SLIM_STREAM_E_NOTSUPPORTED;

	SLIM_ASSERT(self);

	if (in_read) {
		/* Read Seek */

		switch (in_type) {
		case SLIM_SEEK_CUR:
			if (in_off == 0) {
				res = SLIM_E_OK;
				break;
			}
			else if (in_off > 0){
				off = SLIM_MIN(TRingBufStream_LengthX(self), in_off);
				self->fReadPos += off;
				self->fBase.fReadOff += off;
				if(TRingBufStream_LengthX(self) == 0) {
					TRingBufStream_ResetPos(self);
				}
				res = (off == in_off) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
			}
			else /* if(inf < 0) */ {
				/* not implemented  */
				break;
			}
			break;
		case SLIM_SEEK_SET:
			/* not implementd */
		case SLIM_SEEK_END:
			/* not supported */
			break;
		default:
			SLIM_DP(("THStream_Seek : illegal type %d", in_type));
			res = SLIM_STREAM_E_GENERIC;
			break;
		}
		if(out_result_off){
			*out_result_off = TStream_OffsetR(base);
		}
	} else {
		/* Write Seek */

		switch (in_type) {
		case SLIM_SEEK_CUR:
			if(in_off == 0){
				res = SLIM_E_OK;
				break;
			}
			else if (in_off > 0){
				off = SLIM_MIN(TRingBufStream_WriteRemain(self), in_off);
				self->fWritePos += off;
				self->fBase.fWriteOff += off;
				res = (off == in_off) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
				break; 
			}
			else /* if(inf < 0) */ {
				/* not implemented  */
				break;
			}

			break;
		case SLIM_SEEK_SET:
			/* not implementd */
		case SLIM_SEEK_END:
			/* not supported */
			break;
		default:
			SLIM_DP(("THStream_Seek : illegal type %d", in_type));
			res = SLIM_STREAM_E_GENERIC;
			break;
		}
		if(out_result_off){
			*out_result_off = TStream_OffsetW(base);
		}
	}

	return res;
}

slim_int
TRingBufStream_Length(TStream *base)
{
  SLIM_ASSERT(base);
  return TRingBufStream_LengthX((TRingBufStream*)base);
}

/*
slim_int
TRingBufStream_WriteSpace(TStream *base)
{
	return TRingBufStream_WriteRemain((TRingBufStream*)base);
}
*/

void
RingBufStream_Initialize(TRingBufStreamClass *out_class)
{
	Stream_Initialize(&out_class->fBase);
	out_class->fBase.fRead = TRingBufStream_Read;
	out_class->fBase.fWrite = TRingBufStream_Write;
	out_class->fBase.fSetWindowSize = TRingBufStream_SetWindowSize;
	out_class->fBase.fLockWindow = TRingBufStream_LockWindow;
	out_class->fBase.fUnlockWindow = TRingBufStream_UnlockWindow;
	out_class->fBase.fSeek = TRingBufStream_Seek;
	out_class->fBase.fLength = TRingBufStream_Length;
	out_class->fBase.fTidy = TRingBufStream_Tidy;
}

void
RingBufStream_Finalize(TRingBufStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}

/* 
 * LockedMemStream
 */

static void TLockedMemStream_Tidy(TStream *self);

slim_bool
TLockedMemStream_SetBuffer(TLockedMemStream *self, slim_byte *in_buf, slim_int in_buflen, slim_int in_wpos)
{
	if(in_buf != slim_nil){
		SLIM_ASSERT(in_wpos <= in_buflen);
		self->fBase.fReadOff = 0;
		self->fBase.fWriteOff = in_wpos;
		self->fBuffer = in_buf;
		self->fLength = in_buflen;

		self->fBase.fFeatureFlag |= (SLIM_STREAM_FEATURE_READ /* | SLIM_STREAM_FEATURE_WRITE */);
		TStream_SetEOF(&self->fBase, slim_true);
	}
	else{
		TLockedMemStream_Tidy((TStream*)self);
		TLockedMemStream_Init(self, (TLockedMemStreamClass*)self->fBase.fClass);
	}
	return slim_true;
}

slim_int
TLockedMemStream_Read(TStream *base, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	TLockedMemStream *self = (TLockedMemStream*)base;
	slim_int len;

	len = (self->fBase.fWriteOff - self->fBase.fReadOff);
	len = SLIM_MIN(len, in_buflen);
	if(out_buf && len > 0){
		slim_memcpy(out_buf, self->fBuffer + self->fBase.fReadOff, len);
	}
	if(out_read_len){
		*out_read_len = len;
	}
	self->fBase.fReadOff += len;

	return (len == in_buflen) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
}

slim_int
TLockedMemStream_Write(TStream *base, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	return SLIM_STREAM_E_NOTSUPPORTED;
}

slim_int
TLockedMemStream_SetWindowSize(TStream *base, slim_int in_size, slim_bool in_read)
{
	return SLIM_STREAM_E_NOTSUPPORTED;
}

slim_int
TLockedMemStream_LockWindow(TStream *base, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read)
{
	TLockedMemStream *self = (TLockedMemStream*)base;

	if(!in_read){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	/* Read Mode */

	if(out_ptr){
		*out_ptr = self->fBuffer + self->fBase.fReadOff;
	}else{
		SLIM_ASSERT(slim_false);
	}
	if(out_len){
		*out_len = (self->fBase.fWriteOff - self->fBase.fReadOff);
	}
	if(out_eof){
		*out_eof = TStream_HasEOF(base);
	}
	return SLIM_STREAM_E_OK;
}

slim_int
TLockedMemStream_UnlockWindow(TStream *base, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read)
{
	return SLIM_STREAM_E_OK;
}

slim_int
TLockedMemStream_Seek(TStream *base, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read)
{
	TLockedMemStream *self = (TLockedMemStream*)base;
	slim_int len, res, tmp;

	if(!in_read){
		return SLIM_STREAM_E_NOTSUPPORTED;
	}

	len = (self->fBase.fWriteOff - self->fBase.fReadOff);

	switch(in_type){
	case SLIM_SEEK_CUR:
		tmp = self->fBase.fReadOff;
		if(in_off > len){
			self->fBase.fReadOff = self->fBase.fWriteOff;
		}
		else if(in_off >= 0){
			self->fBase.fReadOff += in_off;
		}
		else if(in_off < 0){
			SLIM_ASSERT(slim_false);
		} 
		res = ((tmp + in_off) == self->fBase.fReadOff) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
		break;

	case SLIM_SEEK_SET:
		/* not implementd */

	case SLIM_SEEK_END:
		/* not supported */

	default:
		SLIM_ASSERT(slim_false);
		SLIM_DP(("THStream_Seek : illegal type %d", in_type));
		res = SLIM_STREAM_E_GENERIC;
		break;
	}
	if(out_result_off){
		*out_result_off = TStream_OffsetR(base);
	}
	return res;
}

slim_int
TLockedMemStream_Length(TStream *base)
{
	return (base->fWriteOff - base->fReadOff);
}   


slim_bool
TLockedMemStream_Init(TLockedMemStream *self, TLockedMemStreamClass *in_class)
{
	TStream_Init(&self->fBase, &in_class->fBase);
	self->fBase.fFeatureFlag = ( 
		SLIM_STREAM_FEATURE_SEEKFWD
		| SLIM_STREAM_FEATURE_WINDOW
		| SLIM_STREAM_FEATURE_ONMEMORY
		);
	self->fBuffer = slim_nil;
	self->fLength = 0;
	return slim_true;
}

static void
TLockedMemStream_Tidy(TStream *self)
{
	return;
}


void
LockedMemStream_Initialize(TLockedMemStreamClass *out_class)
{
	Stream_Initialize(&out_class->fBase);
	out_class->fBase.fRead = TLockedMemStream_Read;
	out_class->fBase.fWrite = TLockedMemStream_Write;
	out_class->fBase.fSetWindowSize = TLockedMemStream_SetWindowSize;
	out_class->fBase.fLockWindow = TLockedMemStream_LockWindow;
	out_class->fBase.fUnlockWindow = TLockedMemStream_UnlockWindow;
	out_class->fBase.fSeek = TLockedMemStream_Seek;
	out_class->fBase.fLength = TLockedMemStream_Length;
	out_class->fBase.fTidy = TLockedMemStream_Tidy;
}

void
LockedMemStream_Finalize(TLockedMemStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}

/*
 * VhandleStream
 */

#define TVHandleStream_LockBuffer(self) ((slim_byte *)slim_vhandle_lock((self)->fVHandle))
#define TVHandleStream_UnlockBuffer(self) (slim_vhandle_unlock((self)->fVHandle))
#define TVHandleStream_LocateBuffer(self) ((slim_byte *)slim_vhandle_locate((self)->fVHandle))
#define TVHandleStream_UnlocateBuffer(self) (slim_vhandle_unlocate((self)->fVHandle))

#define TVHandleStream_LengthX(self)  ((self)->fBase.fWriteOff - (self)->fBase.fReadOff)
#define TVHandleStream_WriteRemain(self)  ((self)->fBufferSize - (self)->fBase.fWriteOff)

static void TVHandleStream_Tidy(TStream *self);

slim_bool
TVHandleStream_SetVHandle(TVHandleStream *self, slim_vhandle in_vh, slim_int in_readpos, slim_int in_writepos, slim_bool in_delegate)
{
	if(in_vh != slim_nil){
		if((self->fVHandle != slim_nil) && self->fIsVHandleOwner){
			slim_vhandle_free(self->fVHandle);
		}
		self->fBase.fFeatureFlag |= (SLIM_STREAM_FEATURE_READ |
									 SLIM_STREAM_FEATURE_WRITE);
		self->fBase.fReadOff = in_readpos;
		self->fBase.fWriteOff = in_writepos;

		self->fVHandle    = in_vh;
		self->fBufferSize = slim_vhandle_size(in_vh);
		self->fInflateUnit = SLIM_MEMORY_BSIZE / 2 - 8;
		if(in_delegate){
			self->fIsVHandleOwner = slim_true;
		}
		else {
			self->fIsVHandleOwner = slim_false;
		}
		return slim_true;
	}else{
		TVHandleStreamClass *class;
		class = (TVHandleStreamClass*)(self->fBase.fClass);
		TVHandleStream_Tidy((TStream*)self);
		TVHandleStream_Init(self, class);
		return slim_true;
	}
}

slim_int
TVHandleStream_Read(TStream *base, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	TVHandleStream *self = (TVHandleStream*)base;
	slim_int len;
	slim_byte *buf;

	len = TVHandleStream_LengthX(self);
	len = SLIM_MIN(len, in_buflen);
	if(out_buf && len > 0){
		buf = slim_vhandle_lock(self->fVHandle);
		slim_memcpy(out_buf, buf + self->fBase.fReadOff, len);
		slim_vhandle_unlock(self->fVHandle);
	}
	if(out_read_len){
		*out_read_len = len;
	}
	self->fBase.fReadOff += len;

	return (len == in_buflen) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
}

static slim_bool
TVHandleStream_InflateBuffer(TVHandleStream *self, slim_int in_request_len)
{
	slim_int inflate_len;
	slim_int unit;
	slim_bool result;

	result = slim_true;
	unit = self->fInflateUnit;
	inflate_len = (((in_request_len - 1)/ unit) + 1) * unit; /* XXX OK ? */
	SLIM_ASSERT(inflate_len >= in_request_len);
	if(!slim_vhandle_realloc(self->fVHandle, self->fBufferSize + inflate_len)){
		result = slim_false;
	}
	self->fBufferSize = slim_vhandle_size(self->fVHandle);
	return result;
}


slim_int
TVHandleStream_Write(TStream *base, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	TVHandleStream *self = (TVHandleStream*)base;
	slim_byte *buf;
	slim_int len;

	if (TStream_HasEOF(base)){
		if (out_written_len) {
			*out_written_len = 0;
		}
		return SLIM_STREAM_E_EOF;
	}

	len = TVHandleStream_WriteRemain(self);
	if(len < in_buflen){
		if(TVHandleStream_InflateBuffer(self, in_buflen - len)){
			len = TVHandleStream_WriteRemain(self);
		}
	}
	len = SLIM_MIN(len, in_buflen);
	if(len == 0){
		if (out_written_len) {
			*out_written_len = len;
		}
       	if (in_eof && in_buflen == 0) {
    		TStream_SetEOF(base, slim_true);
	    }
        return (in_buflen == 0) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
	}

	if(in_buf){
		buf = slim_vhandle_lock(self->fVHandle);
		slim_memcpy(buf + self->fBase.fWriteOff, in_buf, len);
		slim_vhandle_unlock(self->fVHandle);
	}
	if(out_written_len){
		*out_written_len = len;
	}
	self->fBase.fWriteOff += len;
	
   	if (in_eof && len == in_buflen) {
		TStream_SetEOF(base, slim_true);
	}

	return (len == in_buflen) ? SLIM_STREAM_E_OK : SLIM_STREAM_E_WOULDBLOCK;
}

slim_int
TVHandleStream_SetWindowSize(TStream *base, slim_int in_size, slim_bool in_read)
{
	TVHandleStream *self = (TVHandleStream*)base;
	if(!in_read){
		self->fInflateUnit = in_size;
		return SLIM_STREAM_E_OK;
	}
	return SLIM_STREAM_E_NOTSUPPORTED;
}

slim_int
TVHandleStream_LockWindow(TStream *base, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read)
{
	TVHandleStream *self = (TVHandleStream*)base;
	slim_int result;
	result = SLIM_STREAM_E_OK;

	if(in_read){
		/* Read Mode */
		if(out_ptr){
			*out_ptr = TVHandleStream_LockBuffer(self) + self->fBase.fReadOff;
		}else{
			SLIM_ASSERT(slim_false);
		}
		if(out_len){
			*out_len = (self->fBase.fWriteOff - self->fBase.fReadOff);
		}
		if(out_eof){
			*out_eof = TStream_HasEOF(base);
		}
	}
	else {
		/* Write Mode */
		slim_int len;
		len = TVHandleStream_WriteRemain(self);
		if(len < self->fInflateUnit) {
			if(TVHandleStream_InflateBuffer(self, self->fInflateUnit)){
				len = TVHandleStream_WriteRemain(self);
			}
		}
		if(len == 0){
			result = SLIM_STREAM_E_NOMEM; /* ??? */
		}
		if(out_ptr){
			*out_ptr = TVHandleStream_LockBuffer(self) + self->fBase.fWriteOff;
		}else{
			SLIM_ASSERT(slim_false);
		}
		if(out_len){
			*out_len = len;
		}
	}
	return result;
}

slim_int
TVHandleStream_UnlockWindow(TStream *base, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef TVHandleStream_UnlockBuffer
	TVHandleStream *self;
	self = (TVHandleStream*)base;
	TVHandleStream_UnlockBuffer(self);
#endif
#else
	TVHandleStream *self = (TVHandleStream*)base;
	TVHandleStream_UnlockBuffer(self);
#endif
	return SLIM_STREAM_E_OK;
}

slim_int
TVHandleStream_Seek(TStream *base, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read)
{
	TVHandleStream *self = (TVHandleStream*)base;
	slim_int res;

	if(in_read){
		/* Read Seek */
		switch(in_type){
		case SLIM_SEEK_CUR:
			in_off += self->fBase.fReadOff;
			break;
		case SLIM_SEEK_END:
			in_off += self->fBase.fWriteOff;
			break;
		case SLIM_SEEK_SET:
			/* nothing */
			break;

		default:
			SLIM_ASSERT(slim_false);
			SLIM_DP(("THStream_Seek : illegal type %d", in_type));
			res = SLIM_STREAM_E_GENERIC;
			goto on_error;
		}

		if( in_off < 0){
			res = SLIM_STREAM_E_GENERIC;
		}else if(in_off <= (self->fBase.fWriteOff)){
			self->fBase.fReadOff = in_off;
			res = SLIM_STREAM_E_OK;
		} else {
			self->fBase.fReadOff = self->fBase.fWriteOff;
			res = SLIM_STREAM_E_WOULDBLOCK;
		}
		if(out_result_off){
			*out_result_off = TStream_OffsetR(base);
		}
	}else {
		/* Write Seek */
		switch(in_type){
		case SLIM_SEEK_CUR:
		case SLIM_SEEK_END:
			in_off += self->fBase.fWriteOff;
			break;

		case SLIM_SEEK_SET:
			/* nothing */
			break;

		default:
			SLIM_ASSERT(slim_false);
			SLIM_DP(("THStream_Seek : illegal type %d", in_type));
			res = SLIM_STREAM_E_GENERIC;
			goto on_error;
		}

		if( in_off < 0){
			res = SLIM_STREAM_E_GENERIC;
		}else if(in_off <= (self->fBufferSize)){
			self->fBase.fWriteOff = in_off;
			res = SLIM_STREAM_E_OK;
		} else {
			self->fBase.fWriteOff = (self->fBufferSize);
			res = SLIM_STREAM_E_WOULDBLOCK;
		}
		if(out_result_off){
			*out_result_off = TStream_OffsetW(base);
		}
	}
 on_error:
	SLIM_ASSERT(self->fBase.fReadOff >= 0);
	SLIM_ASSERT(self->fBase.fWriteOff >= 0);
	SLIM_ASSERT(self->fBase.fReadOff <= self->fBase.fWriteOff);
	return res;
}

slim_int
TVHandleStream_Length(TStream *base)
{
	return (base->fWriteOff - base->fReadOff);
}   


slim_bool
TVHandleStream_Init(TVHandleStream *self, TVHandleStreamClass *in_class)
{
	TStream_Init(&self->fBase, &in_class->fBase);
	self->fBase.fFeatureFlag = ( 
		SLIM_STREAM_FEATURE_SEEKFWD
		| SLIM_STREAM_FEATURE_WINDOW
		| SLIM_STREAM_FEATURE_ONMEMORY
		);
	self->fVHandle = slim_nil;
	self->fBufferSize = 0;
	self->fIsVHandleOwner = slim_false;
	return slim_true;
}

static void
TVHandleStream_Tidy(TStream *base)
{
	TVHandleStream *self = (TVHandleStream*)base;
	if(self->fIsVHandleOwner){
		if(self->fVHandle != slim_nil){
			slim_vhandle_free(self->fVHandle);
		}
	}
	return;
}

void
VHandleStream_Initialize(TVHandleStreamClass *out_class)
{
	Stream_Initialize(&out_class->fBase);
	out_class->fBase.fRead = TVHandleStream_Read;
	out_class->fBase.fWrite = TVHandleStream_Write;
	out_class->fBase.fSetWindowSize = TVHandleStream_SetWindowSize;
	out_class->fBase.fLockWindow = TVHandleStream_LockWindow;
	out_class->fBase.fUnlockWindow = TVHandleStream_UnlockWindow;
	out_class->fBase.fSeek = TVHandleStream_Seek;
	out_class->fBase.fLength = TVHandleStream_Length;
	out_class->fBase.fTidy = TVHandleStream_Tidy;
}

void
VHandleStream_Finalize(TVHandleStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}


#ifdef SLIM_NF_CONFIG_USE_TCP_STREAM
#ifdef STB_PATCHES_TCP_LOGGING
extern void log_tcp2file(slim_byte* in_buf, slim_int in_len);
#endif

/* TCPStream related */
slim_int
TTCPStream_Write(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len)
{
	slim_int res;
	TTCPStream *self = (TTCPStream *)in_self;

	SLIM_LOG_FUNCENTER(TTCPStream, Write, in_self, ("size=%d eod=%d", in_buflen, in_eof));
	res = slimTCPWritePeer(self->fDesc, out_buf, in_buflen);
#ifdef STB_PATCHES_TCP_LOGGING
	log_tcp2file(out_buf, res);
#endif
	SLIM_LOG_FUNCEXIT(("ret=%d", res));
	if(res < 0)
		return res;

	*out_written_len = res;
	return SLIM_STREAM_E_OK;
}


slim_int
TTCPStream_Read(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len)
{
	slim_int res;
	TTCPStream *self = (TTCPStream *)in_self;
	SLIM_LOG_FUNCENTER(TTCPStream, Read, in_self, ("size=%d", in_buflen));
	res = slimTCPReadPeer(self->fDesc, out_buf, in_buflen);
#ifdef STB_PATCHES_TCP_LOGGING
	log_tcp2file(out_buf, res);
#endif
	SLIM_LOG_FUNCEXIT(("ret=%d", res));
	if(res > 0){
		*out_read_len = res;
		return SLIM_STREAM_E_OK;
	}
	if(res == 0)
		return SLIM_STREAM_E_EOF;

	switch(res){
	case SLIM_E_WOULDBLOCK:
		return SLIM_STREAM_E_WOULDBLOCK;
		break;
	case SLIM_E_IOSLEEP:
		return SLIM_STREAM_E_IOSLEEP;
		break;
	case SLIM_E_GENERIC:
	default:
		self->fBase.fFeatureFlag &= ~(SLIM_STREAM_FEATURE_READ|SLIM_STREAM_FEATURE_WRITE);
		return SLIM_STREAM_E_GENERIC;
		break;
	}
}



void
TTCPStream_SetDesc(TTCPStream *self, slim_int in_desc, slim_bool in_withclose)
{
	SLIM_ASSERT(in_desc != -1);

	self->fDesc = in_desc;
	self->fWithClose = in_withclose;
	self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_READ;
	self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_WRITE;
}


void
TTCPStream_Initialize(TTCPStream *self, TTCPStreamClass *in_class)
{
	self->fBase.fClass = (TStreamClass*)in_class;
}

slim_bool
TTCPStream_Open(TTCPStream *self, slim_int in_domain)
{
	SLIM_LOG_FUNCENTER(TTCPStream, Open, 0, ("domain=%d", in_domain));
	self->fDesc = slimTCPOpenPeer(in_domain);
	SLIM_LOG_FUNCEXIT(("ret=%d", self->fDesc));
	if(self->fDesc == -1)
		return slim_false;

	self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_READ;
	self->fBase.fFeatureFlag |= SLIM_STREAM_FEATURE_WRITE;
	self->fWithClose = slim_true;
	return slim_true;
}

void
TTCPStream_Tidy(TStream *in_self)
{
	TTCPStream *self = (TTCPStream*)in_self;
	if(self->fDesc != -1){

		if(self->fWithClose) {
			SLIM_LOG_FUNCENTER(TTCPStream, Tidy, in_self, (""));
			slimTCPClosePeer(self->fDesc);
			SLIM_LOG_FUNCEXIT((""));
		}

		self->fDesc = -1;
	}
	self->fBase.fFeatureFlag = SLIM_FLAG_NONE;
}

void
TCPStream_Initialize(TTCPStreamClass *in_class)
{
	Stream_Initialize(&in_class->fBase);
	in_class->fBase.fRead = TTCPStream_Read;
	in_class->fBase.fWrite = TTCPStream_Write;
	in_class->fBase.fSetWindowSize = slim_nil;
	in_class->fBase.fLockWindow = slim_nil;
	in_class->fBase.fUnlockWindow = slim_nil;
	in_class->fBase.fSeek = slim_nil;
	in_class->fBase.fLength = slim_nil;
	in_class->fBase.fTidy = TTCPStream_Tidy;

}

void
TCPStream_Finalize(TTCPStreamClass *in_class)
{
	Stream_Finalize(&in_class->fBase);
}

#endif
