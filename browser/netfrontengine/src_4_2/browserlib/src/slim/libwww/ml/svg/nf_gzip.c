/*
  nf_gzip.c
  Copyright(c) 1996-2006 ACCESS CO., LTD.
  All rights are reserved by ACCESS CO., LTD., whether the whole or
  part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/private/www/ml/svg/gzip.h>

/* TGZipInflater
 *  see also HTTPStreamInflate */

#ifdef SLIM_CONFIG_USE_ZLIB

static slim_int
TGZipInflater_SkipHeader(TGZipInflater *self, TGZipInflaterStream *inout_input)
{
	slim_int state = self->fState;
	slim_int flags = self->fHeaderFlags;
	slim_int remains = self->fHeaderRemains;
	slim_int idx;
	slim_int err;
	slim_byte c;

	err = SLIM_E_OK;
	idx = 0;
	while (state != SLIM_GZIP_INFLATE_BODY) {

		if (idx == inout_input->fLen) {
			err = SLIM_E_IOSLEEP;
			break;
		}

		c = inout_input->fData[idx];
		switch (state) {
		case SLIM_GZIP_INFLATE_INITIALIZED:
		case SLIM_GZIP_INFLATE_HEADER_MAGIC_FIRST:
			if (c == 0x1f) state=SLIM_GZIP_INFLATE_HEADER_MAGIC_SECOND;
			else goto error_end;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_MAGIC_SECOND:
			if (c == 0x8b) state=SLIM_GZIP_INFLATE_HEADER_METHOD;
			else goto error_end;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_METHOD:
			if (c != Z_DEFLATED) goto error_end;
			state = SLIM_GZIP_INFLATE_HEADER_FLAGS;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_FLAGS:
			flags = c;
			if (flags & 0xe0) goto error_end;
			state = SLIM_GZIP_INFLATE_HEADER_PAD1;
			remains = 6;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_PAD1: /* */
			remains--;
			if (remains == 0) state=SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD_LOW;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD_LOW:
			if (flags & 0x04) {
				remains = c;
				state = SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD_HIGH;
				idx++;
			} else {
				state = SLIM_GZIP_INFLATE_HEADER_FILENAMEP;
			}
			break;
		case SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD_HIGH:
			remains += c<<8;
			remains--;
			state = SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD:
			remains--;
			if (remains == 0) state=SLIM_GZIP_INFLATE_HEADER_FILENAMEP;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_FILENAMEP:
			if (flags & 0x08) state = SLIM_GZIP_INFLATE_HEADER_FILENAME;
			else {
				state = SLIM_GZIP_INFLATE_HEADER_COMMENTP;
				break;
			}
		case SLIM_GZIP_INFLATE_HEADER_FILENAME:
			if (c == 0) state = SLIM_GZIP_INFLATE_HEADER_COMMENTP;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_COMMENTP:
			if (flags & 0x10) state = SLIM_GZIP_INFLATE_HEADER_COMMENT;
			else {
				state = SLIM_GZIP_INFLATE_HEADER_CRC_LOW;
				break;
			}
		case SLIM_GZIP_INFLATE_HEADER_COMMENT:
			if (c == 0) state = SLIM_GZIP_INFLATE_HEADER_CRC_LOW;
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_CRC_LOW:
			if (flags & 0x02) state = SLIM_GZIP_INFLATE_HEADER_CRC_HIGH;
			else {
				state = SLIM_GZIP_INFLATE_BODY;
				err = SLIM_E_OK;
				break;
			}
			idx++;
			break;
		case SLIM_GZIP_INFLATE_HEADER_CRC_HIGH:
			state = SLIM_GZIP_INFLATE_BODY;
			err = SLIM_E_OK;
			idx++;
			break;
		default:
			break;
		}
	}

	inout_input->fData += idx;
	inout_input->fLen  -= idx;

	self->fState = state;
	self->fHeaderFlags = flags;
	self->fHeaderRemains = remains;

	return err;

 error_end:
	return SLIM_E_INVAL;
}

slim_int
TGZipInflater_Initialize(TGZipInflater *self)
{
	z_streamp zs;

    zs = &self->fZStream;

	zs->zalloc = Z_NULL;
	zs->zfree = Z_NULL;
	zs->opaque = Z_NULL;
	zs->next_in = Z_NULL;
	zs->next_out = Z_NULL;
	zs->avail_in = 0;
	zs->avail_out = 0;
	if (inflateInit2_(zs, -MAX_WBITS, ZLIB_VERSION, sizeof(z_stream)) != Z_OK) {
/*		SLIM_SVG_TRACE();*/ /* 2004/09/13*/
		return SLIM_E_NOMEM;
	}
	self->fState = SLIM_GZIP_INFLATE_INITIALIZED;
	return SLIM_E_OK;
}

void
TGZipInflater_Finalize(TGZipInflater *self)
{
	inflateEnd(&self->fZStream);
}

slim_int
TGZipInflater_Process(TGZipInflater *self, TGZipInflaterStream *inout_input, TGZipInflaterStream *inout_output)
{
	z_streamp zs;
	slim_int  err;
	int zerr;

	zs = &self->fZStream;

	/* skipping header */
	if (self->fState < SLIM_GZIP_INFLATE_BODY) {
		err = TGZipInflater_SkipHeader(self, inout_input);
		if (err != SLIM_E_OK)
			return err;
	}
	/* Inflate */
	zs->next_in  = inout_input->fData;
	zs->avail_in = inout_input->fLen;
	zs->next_out  = inout_output->fData;
	zs->avail_out = inout_output->fLen;

	zerr = inflate(zs, Z_SYNC_FLUSH);

	inout_input->fData = zs->next_in;
	inout_input->fLen = zs->avail_in;
	inout_output->fData = zs->next_out;
	inout_output->fLen = zs->avail_out;

	switch (zerr) {
	case Z_OK:
		if (0 == zs->avail_in && TGZipInflaterStream_EOF(inout_input)
			|| 0 == zs->avail_out && TGZipInflaterStream_EOF(inout_output)) {
			err = SLIM_E_INVAL;
			self->fState = SLIM_GZIP_INFLATE_EOF_INFLATE;
		} else {
			err = SLIM_E_IOSLEEP;
		}
		break;
	case Z_STREAM_END:
		self->fState = SLIM_GZIP_INFLATE_EOF_INFLATE;
		err = SLIM_E_OK;
		break;
	case Z_MEM_ERROR:
/*		SLIM_SVG_TRACE();*/ /* 2004/09/13 */
		err = SLIM_E_NOMEM;
		break;
	case Z_DATA_ERROR:
	case Z_NEED_DICT:
/*		SLIM_SVG_TRACE();*/ /* 2004/09/13 */
		err = SLIM_E_INVAL;
		break;
	default:
/*		SLIM_SVG_TRACE();*/ /* 2004/09/13 */
		err = SLIM_E_GENERIC;
		break;
	}
	return err;
}

#endif /* SLIM_CONFIG_USE_ZLIB */
