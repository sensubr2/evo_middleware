/*
	slim_stream_inflate.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#ifdef SLIM_CONFIG_USE_ZLIB
#include <ext/zlib/zlib.h>
#define SLIM_INFLATE_MAX_INBUFSIZE 4096
#define SLIM_INFLATE_MAX_OUTBUFSIZE 4096

enum {
	SLIM_INFLATE_ERROR = -1,
	SLIM_INFLATE_INITIALIZED = 0,
	SLIM_INFLATE_HEADER_MAGIC_FIRST,
	SLIM_INFLATE_HEADER_MAGIC_SECOND,
	SLIM_INFLATE_HEADER_METHOD,
	SLIM_INFLATE_HEADER_FLAGS,
	SLIM_INFLATE_HEADER_PAD1,
	SLIM_INFLATE_HEADER_EXTRAFIELD_LOW,
	SLIM_INFLATE_HEADER_EXTRAFIELD_HIGH,
	SLIM_INFLATE_HEADER_EXTRAFIELD,
	SLIM_INFLATE_HEADER_FILENAMEP,
	SLIM_INFLATE_HEADER_FILENAME,
	SLIM_INFLATE_HEADER_COMMENTP,
	SLIM_INFLATE_HEADER_COMMENT,
	SLIM_INFLATE_HEADER_CRC_LOW,
	SLIM_INFLATE_HEADER_CRC_HIGH,
	SLIM_INFLATE_BODY,
	SLIM_INFLATE_BODY_INFLATING,
	SLIM_INFLATE_EOF_STREAM,
	SLIM_INFLATE_EOF_INFLATE,
	SLIM_INFLATE_OBSOLETE
};

struct THTTPStreamInflateUseZlib_ {
	THTTPStreamInflate fBase;
	void *fZStream;

	slim_byte fInBuf[SLIM_INFLATE_MAX_INBUFSIZE];
	slim_byte fOutBuf[SLIM_INFLATE_MAX_OUTBUFSIZE];
	slim_int fInBufSize;
	slim_int fOutBufSize;
	slim_int fStored;
	slim_int fOutBufCurPtr;

	slim_int fState;
	slim_int fHeaderFlags;
	slim_int fHeaderRemains;
	slim_int fLen;	/* used to guess deflate format */
};
typedef struct THTTPStreamInflateUseZlib_ THTTPStreamInflateUseZlib;

/* function */
static slim_bool
HTTPStreamInflate_UseZlib_CreateZStream(THTTPStreamInflate *iself, slim_bool in_no_zlib_header)
{
	z_streamp zs;
	slim_int window_size;
	THTTPStreamInflateUseZlib *self;
	
	self = (THTTPStreamInflateUseZlib*)iself;
	window_size = (in_no_zlib_header ? -MAX_WBITS : MAX_WBITS);

	zs = (z_streamp)slim_memory_alloc(sizeof(z_stream));
	if (!zs)
		return slim_false;
	self->fZStream = (void *)zs;

	zs->zalloc = Z_NULL;
	zs->zfree = Z_NULL;
	zs->opaque = Z_NULL;
	zs->next_in = Z_NULL;
	zs->next_out = Z_NULL;
	zs->avail_in = 0;
	zs->avail_out = 0;
	if (inflateInit2(zs, window_size) != Z_OK) {
		slim_memory_free(self->fZStream);
		self->fZStream = slim_nil;
		return slim_false;
	}
	zs->next_in = self->fInBuf;
	zs->next_out = self->fOutBuf;

	return slim_true;
}

static slim_bool
HTTPStreamInflate_UseZlib_Initialize(THTTPStreamInflate* iself, slim_bool in_gzip)
{
	THTTPStreamInflateUseZlib* self = (THTTPStreamInflateUseZlib*)iself;

	self->fZStream = slim_nil;
	self->fInBufSize = SLIM_INFLATE_MAX_INBUFSIZE;
	self->fOutBufSize = SLIM_INFLATE_MAX_INBUFSIZE;
	self->fStored = 0;
	self->fOutBufCurPtr = 0;
	self->fLen = 0;

	if (in_gzip) {
		if (!HTTPStreamInflate_UseZlib_CreateZStream(iself, slim_true /* no zlib header */))
			return slim_false;
	}

	self->fState = SLIM_INFLATE_INITIALIZED;
	return slim_true;
}

static slim_bool
HTTPStreamInflate_Deflate_Initialize(THTTPStreamInflate *iself)
{
	return HTTPStreamInflate_UseZlib_Initialize(iself, slim_false);
}

static slim_bool
HTTPStreamInflate_Gzip_Initialize(THTTPStreamInflate *iself)
{
	return HTTPStreamInflate_UseZlib_Initialize(iself, slim_true);
}

static void
HTTPStreamInflate_UseZlib_Finalize(THTTPStreamInflate* iself)
{
	THTTPStreamInflateUseZlib* self = (THTTPStreamInflateUseZlib*)iself;
	if (self->fZStream) {
		inflateEnd(self->fZStream);
		slim_memory_free(self->fZStream);
	}
}

static slim_int
HTTPStreamInflate_Zlib_SkipHeader(THTTPStreamInflate *iself, iTHTTPStream *in_stream)
{
	slim_byte *buf;
	slim_int err, len, bufsiz;
	slim_bool no_zlib_header;
	slim_int check_sum, check_len, check_nlen;
	z_streamp zs;
	THTTPStreamInflateUseZlib *self;

	self = (THTTPStreamInflateUseZlib *)iself;
	len = 0;
	buf = self->fInBuf;
	bufsiz = self->fInBufSize;

	SLIM_ASSERT(self->fZStream == slim_nil);

	err = iTHTTPStream_DoRspEntityReceivingX(in_stream, buf + self->fLen, bufsiz - self->fLen, &len);
	if (err != SLIM_E_OK && err != SLIM_E_WOULDBLOCK && err != SLIM_E_IOSLEEP)
		return err;
	self->fLen += len;
	if (self->fLen < 2)
		return (err == SLIM_E_OK ? SLIM_E_GENERIC : err);
	no_zlib_header = slim_false;    /* default. RFC2616 compliant */
	check_sum = buf[0] * 256 + buf[1];
	if ((check_sum % 31) != 0 || (buf[0] & 0x8f) != 0x08) {
		no_zlib_header = slim_true;
	} else {
		if (self->fLen < 5)
			return (err == SLIM_E_OK ? SLIM_E_GENERIC : err);
		check_len = buf[2] * 256 + buf[1];
		check_nlen = buf[4] * 256 + buf[3];
		if (check_len + check_nlen == 0x0000ffff) {
			/* Ugh!: strongly imply that it's raw deflated data */
			no_zlib_header = slim_true;
		}
	}

	if (!HTTPStreamInflate_UseZlib_CreateZStream(iself, no_zlib_header))
		return SLIM_E_NOMEM;

	zs = (z_streamp)(self->fZStream);

	self->fState = SLIM_INFLATE_BODY;
	zs->avail_in = self->fLen;
	zs->next_in = buf;

	return SLIM_E_OK;
}

static slim_int
HTTPStreamInflate_Gzip_SkipHeader(THTTPStreamInflate* iself, iTHTTPStream *in_stream)
{
	THTTPStreamInflateUseZlib* self = (THTTPStreamInflateUseZlib *)iself;
	z_streamp zs = (z_streamp)(self->fZStream);
	slim_byte* buf = self->fInBuf;
	slim_int bufsiz = self->fInBufSize;
	slim_int state = self->fState;
	slim_int flags = self->fHeaderFlags;
	slim_int remains = self->fHeaderRemains;
	slim_int result;
	slim_int ptr, len;
	slim_byte c;

	SLIM_ASSERT(zs != slim_nil);

	result = iTHTTPStream_DoRspEntityReceivingX(in_stream, buf, bufsiz, &len);
	if (len == 0) {
		if (result<0) return result;
		if (result==0) return SLIM_E_GENERIC;
	}

	ptr=0;
	while(ptr<len && state!=SLIM_INFLATE_BODY) {
		c = buf[ptr];
		switch(state) {
		case SLIM_INFLATE_HEADER_MAGIC_FIRST:
			if (c==0x1f) state=SLIM_INFLATE_HEADER_MAGIC_SECOND;
			else goto error_end;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_MAGIC_SECOND:
			if (c==0x8b) state=SLIM_INFLATE_HEADER_METHOD;
			else goto error_end;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_METHOD:
			if (c!=Z_DEFLATED) goto error_end;
			state = SLIM_INFLATE_HEADER_FLAGS;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_FLAGS:
			flags = c;
			if ((flags&0xe0)!=0) goto error_end;
			state = SLIM_INFLATE_HEADER_PAD1;
			remains = 6;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_PAD1: /* */
			remains--;
			if (remains==0) state=SLIM_INFLATE_HEADER_EXTRAFIELD_LOW;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_EXTRAFIELD_LOW:
			if (flags&0x04) {
				remains = c;
				state = SLIM_INFLATE_HEADER_EXTRAFIELD_HIGH;
				ptr++;
			} else {
				state = SLIM_INFLATE_HEADER_FILENAMEP;
			}
			break;
		case SLIM_INFLATE_HEADER_EXTRAFIELD_HIGH:
			remains += c<<8;
			remains--;
			state = SLIM_INFLATE_HEADER_EXTRAFIELD;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_EXTRAFIELD:
			remains--;
			if (remains==0) state=SLIM_INFLATE_HEADER_FILENAMEP;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_FILENAMEP:
			if (flags&0x08) state = SLIM_INFLATE_HEADER_FILENAME;
			else {
				state = SLIM_INFLATE_HEADER_COMMENTP;
				break;
			}
		case SLIM_INFLATE_HEADER_FILENAME:
			if (c==0) state = SLIM_INFLATE_HEADER_COMMENTP;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_COMMENTP:
			if (flags&0x10) state = SLIM_INFLATE_HEADER_COMMENT;
			else {
				state = SLIM_INFLATE_HEADER_CRC_LOW;
				break;
			}
		case SLIM_INFLATE_HEADER_COMMENT:
			if (c==0) state = SLIM_INFLATE_HEADER_CRC_LOW;
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_CRC_LOW:
			if (flags&0x02) state = SLIM_INFLATE_HEADER_CRC_HIGH;
			else {
				state = SLIM_INFLATE_BODY;
				break;
			}
			ptr++;
			break;
		case SLIM_INFLATE_HEADER_CRC_HIGH:
			state = SLIM_INFLATE_BODY;
			ptr++;
			break;
		default:
			break;
		}
	}

	self->fState = state;
	self->fHeaderFlags = flags;
	self->fHeaderRemains = remains;

	if (state!=SLIM_INFLATE_BODY) return SLIM_E_WOULDBLOCK;

	/* all header skipped */
	if (ptr<len) {
		slim_memmove(buf, buf+ptr, len-ptr);
		zs->avail_in = len-ptr;
	} else {
		zs->avail_in = 0;
	}

	return SLIM_E_OK;

error_end:
	return SLIM_E_GENERIC;
}

slim_int
HTTPStreamInflate_UseZlib_Read(THTTPStreamInflate *iself, iTHTTPStream *in_stream, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	THTTPStreamInflateUseZlib *self = (THTTPStreamInflateUseZlib *)iself;
	z_streamp zs;
	slim_int ibufsiz, obufsiz;
	slim_int stored;
	slim_int result;
	slim_int state;
	slim_int len, val;
	slim_byte* buf;
	slim_bool generatable;

	SLIM_ASSERT(self);
	ibufsiz = self->fInBufSize;
	obufsiz = self->fOutBufSize;
	state = self->fState;

	/* check whether the conversion already finished */
	if (state >= SLIM_INFLATE_OBSOLETE) {
		if (out_len) *out_len = 0;
		in_stream->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED;
		return SLIM_E_WOULDBLOCK;
	}

	/* skipping gzip header if exist */
	if (state < SLIM_INFLATE_BODY) {
		if (state==0) 
			self->fState = SLIM_INFLATE_HEADER_MAGIC_FIRST;
		result = self->fBase.fSkipHeaderProc(iself, in_stream);
		if (result<0) 
			return result;
		if (result == SLIM_E_OK) {
			self->fState = SLIM_INFLATE_BODY;
			in_stream->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING;
			return SLIM_E_WOULDBLOCK;
		}
	}

	zs = (z_streamp)(self->fZStream);
	SLIM_ASSERT(zs);

	/* inflate main loop */
	stored = 0;

loop:
	result = SLIM_E_IOSLEEP;
	generatable = slim_false;

	/* 0. if there's no room for out_buf, return with wouldblock */
	if (stored>=in_len) {
		result = SLIM_E_WOULDBLOCK;
		goto last;
	}

	/* 1. if some inflated data remain in fOutBuf, copy it */
	if (self->fStored>0) {
		len = SLIM_MIN(self->fStored, in_len-stored);
		if (out_buf)
			slim_memcpy(out_buf+stored, self->fOutBuf, len);
		stored+=len;
		self->fStored-=len;
		if (self->fStored>0) {
			slim_memmove(self->fOutBuf, self->fOutBuf+len, self->fStored);
			result = SLIM_E_WOULDBLOCK;
		} else if (self->fState >= SLIM_INFLATE_EOF_INFLATE) {
			self->fState = SLIM_INFLATE_OBSOLETE;
			result = SLIM_E_WOULDBLOCK;
		}
	}

	/* 2. if zlib can generate infrated data, copy it to fOutBuf */
	len = obufsiz - self->fStored;
	if (len>0 && self->fState<SLIM_INFLATE_EOF_INFLATE) {
		/* 
			once inflate() is called, it may return some inflated data
			even if avail_in==0.
		*/
		if (zs->avail_in==0 && self->fState < SLIM_INFLATE_BODY_INFLATING)
			goto next3;

		zs->avail_out = len;
		zs->next_out = self->fOutBuf + self->fStored;
		/* do zlib's inflate() */
		val = inflate(zs, Z_NO_FLUSH);
		generatable = slim_true;
		switch (val) {
		case Z_OK:
			self->fStored += len - zs->avail_out;
			result = SLIM_E_WOULDBLOCK;
			break;

		case Z_BUF_ERROR:
			if (zs->avail_in!=0 || self->fState==SLIM_INFLATE_BODY) {
				result = SLIM_HTTP_E_CONTENT_ENCODING;
				goto error_end;
			}

			self->fStored += len - zs->avail_out;
			/* some data may available in next loop */
			if (self->fState<SLIM_INFLATE_EOF_STREAM) {
				if (self->fStored==0)
					generatable = slim_false;
				break;
			}
			/* treat as EOF: zlib's bug?  */
			if (self->fStored>0) {
				/* some data remainig: should copy to HTTPStream  */
				self->fState = SLIM_INFLATE_EOF_INFLATE;
			} else {
				/* no data available: finished processing of Inflate */
				self->fState = SLIM_INFLATE_OBSOLETE;
				generatable = slim_false;
			}
			result = SLIM_E_WOULDBLOCK;
			break;

		case Z_STREAM_END:
			self->fStored += len - zs->avail_out;
			if (self->fStored>0) {
				/* some data remainig: should copy to HTTPStream  */
				self->fState = SLIM_INFLATE_EOF_INFLATE;
			} else {
				/* no data available: finished processing of Inflate */
				self->fState = SLIM_INFLATE_OBSOLETE;
				generatable = slim_false;
			}
			result = SLIM_E_WOULDBLOCK;
			break;

		default:
			/* error */
			self->fState = SLIM_INFLATE_OBSOLETE;
			result = SLIM_HTTP_E_CONTENT_ENCODING;
			goto error_end;
		}
		if (self->fState == SLIM_INFLATE_BODY) {
			/* inflate() has started. */
			self->fState = SLIM_INFLATE_BODY_INFLATING;
		}
	}

next3:
	/* 3. if HTTPStream has data, transfer it to zlib to convert */
	if (zs->avail_in==0 && self->fState<SLIM_INFLATE_EOF_STREAM) {
		buf = (slim_byte *)(self->fInBuf);
		val = iTHTTPStream_DoRspEntityReceivingX(in_stream, buf, ibufsiz, &len);

		if (len == 0) {
			if (val==SLIM_E_WOULDBLOCK) {
				if (in_stream->fState==SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING) {
					/* simple wouldblock */
					goto last;
				}
				/* EOF of Stream */
				self->fState = SLIM_INFLATE_EOF_STREAM;
				result = SLIM_E_WOULDBLOCK;
			} else if (val==SLIM_E_OK) {
				/* EOF of Stream */
				self->fState = SLIM_INFLATE_EOF_STREAM;
				result = SLIM_E_WOULDBLOCK;
			} else if (val==SLIM_E_IOSLEEP) {
				/* IOSLEEP required, but inflate() may generate output... */
				result = SLIM_E_WOULDBLOCK;
			} else {
				/* HTTP read error */
				self->fState = SLIM_INFLATE_OBSOLETE;
				result = val;
				goto error_end;
			}
		} else {
			/* some data are available */
			zs->avail_in = len;
			zs->next_in = buf;
			generatable = slim_true;
			if (val==SLIM_E_OK) {
				/* EOF of Stream */
				self->fState = SLIM_INFLATE_EOF_STREAM;
				result = SLIM_E_WOULDBLOCK;
			} else if (val!=SLIM_E_WOULDBLOCK && val!=SLIM_E_IOSLEEP) {
				/* HTTP read error */
				result = val;
				goto error_end;
			}
			result = SLIM_E_WOULDBLOCK;
		}
		if (in_stream->fState==SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED) {
			/* EOF of Stream */
			self->fState = SLIM_INFLATE_EOF_STREAM;
			/* we should stay in RECEIVING even if HTTPStream reaches EOF */
			in_stream->fState=SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING;
		}
	}

	if (generatable) {
		goto loop;
	}

	/* finish one progress */
last:
	if (out_len) *out_len = stored;
	return result;

error_end:
	if (out_len) *out_len = 0;
	return result;	
}
#endif

static slim_bool
HTTPStreamInflate_Ident_Initialize(THTTPStreamInflate* iself)
{
	return slim_true;
}

static slim_int
HTTPStreamInflate_No_SkipHeader(THTTPStreamInflate* iself, iTHTTPStream *in_stream)
{
	return SLIM_E_OK;
}

slim_int
HTTPStreamInflate_Ident_Read(THTTPStreamInflate *iself, iTHTTPStream *in_stream, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	return iTHTTPStream_DoRspEntityReceivingX(in_stream, out_buf, in_len, out_len);
}

static void
HTTPStreamInflate_Ident_Finalize(THTTPStreamInflate* iself)
{
}

/* API */

THTTPStreamInflate *
HTTPStreamInflate_New(slim_int in_type, THTTPStreamPool *in_pool, slim_int in_desc)
{
	THTTPStreamInflate* iself = slim_nil;

	if (in_type == SLIM_INFLATE_TYPE_IDENTITY)
		iself = slim_memory_zeroalloc(sizeof(THTTPStreamInflate));
#ifdef SLIM_CONFIG_USE_ZLIB
	else
		iself = slim_memory_zeroalloc(sizeof(THTTPStreamInflateUseZlib));
#endif	
	if (!iself)
		return slim_nil;

	iself->fType = in_type;
	if (in_type == SLIM_INFLATE_TYPE_IDENTITY) {
		iself->fInitializeProc = HTTPStreamInflate_Ident_Initialize;
		iself->fSkipHeaderProc = HTTPStreamInflate_No_SkipHeader;
		iself->fReadProc = HTTPStreamInflate_Ident_Read;
		iself->fFinalizeProc = HTTPStreamInflate_Ident_Finalize;
#ifdef SLIM_CONFIG_USE_ZLIB
	} else if (in_type == SLIM_INFLATE_TYPE_DEFLATE) {
		iself->fInitializeProc = HTTPStreamInflate_Deflate_Initialize;
		iself->fSkipHeaderProc = HTTPStreamInflate_Zlib_SkipHeader;
		iself->fReadProc = HTTPStreamInflate_UseZlib_Read;
		iself->fFinalizeProc = HTTPStreamInflate_UseZlib_Finalize;
	} else if (in_type == SLIM_INFLATE_TYPE_GZIP) {
		iself->fInitializeProc = HTTPStreamInflate_Gzip_Initialize;
		iself->fSkipHeaderProc = HTTPStreamInflate_Gzip_SkipHeader;
		iself->fReadProc = HTTPStreamInflate_UseZlib_Read;
		iself->fFinalizeProc = HTTPStreamInflate_UseZlib_Finalize;
#endif		
	} else {
		SLIM_ASSERT(slim_false);
	}

	if (!iself->fInitializeProc(iself)) {
		slim_memory_free(iself);
		return slim_nil;
	}
	return iself;
}

#ifdef STB_PATCHES_TCP_LOGGING
extern void log_tcp2file(slim_byte* in_buf, slim_int in_len);
#endif

slim_int
THTTPStreamInflate_Read(THTTPStreamInflate *iself, iTHTTPStream *in_stream, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
#ifdef STB_PATCHES_TCP_LOGGING
	slim_int ret = iself->fReadProc(iself, in_stream, out_buf, in_len, out_len);
	if (ret == SLIM_E_OK)
		log_tcp2file(out_buf, *out_len);
	return ret;
#else
	return iself->fReadProc(iself, in_stream, out_buf, in_len, out_len);
#endif
}

void
THTTPStreamInflate_Delete(THTTPStreamInflate *iself)
{
	iself->fFinalizeProc(iself);
	slim_memory_free(iself);
}
