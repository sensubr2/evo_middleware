/*
	slim_page_thumbnail.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   slim_page_thumbnail.c
 * @brief  Implementation of the page thumbnail module
 */

#include <slim/slim.h>
#include <slim/package/libbrow/brwthumb.h>
#include <slim/package/libbrow/pgthmbnl.h>

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
#include <slim/private/package/libbrow/pgthmbnl.h>

/* Configurations */

#define SLIM_PGTHMBNL_BYTE_BITS		8
#define SLIM_PGTHMBNL_WORD_BITS		(sizeof(slim_word) * SLIM_PGTHMBNL_BYTE_BITS)
#define SLIM_PGTHMBNL_WORD_ALL_BITS	(~0)
#define SLIM_PGTHMBNL_WORD_MSB		(1 << (SLIM_PGTHMBNL_WORD_BITS - 1))

/* Converts SLIM_PGTHMBNLCACHE_MD_ALGO_XXX to SLIM_CRYPT_MD_ALGO_XXX */
SLIM_PRIVATE SLIM_ROM slim_int cSlim_CryptMDType[] = {
	SLIM_CRYPT_MD_ALGO_NULL,
	SLIM_CRYPT_MD_ALGO_MD5
};


/* Object Serializer */

struct TObjectSerializer_ {
	slim_byte *fBuf;
	slim_int fLen;
	slim_byte *fCurPtr;
	slim_int fCurLen;

	/* Message Digest */
	TMD fMD;
	slim_byte *fDataToBeHashed;
	slim_word fDataLenToBeHashed;
	slim_int fMDType;
};
typedef struct TObjectSerializer_ TObjectSerializer;

#define SLIM_OBJSERIALIZER_CHUNK_SIZE		4096
#define SLIM_OBJSERIALIZER_IMAGE_CHUNK_SIZE	4096
#define SLIM_OBJSERIALIZER_TAG_BYTES		4
#define SLIM_OBJSERIALIZER_LEN_BYTES		4
#define SLIM_OBJSERIALIZER_HEADER_BYTES		(SLIM_OBJSERIALIZER_TAG_BYTES + SLIM_OBJSERIALIZER_LEN_BYTES)

/**
 * Initializes an object serializer instance.
 *
 * @param  self  Object serializer instance
 *
 * @retval  SLIM_E_OK  Successful
 * @retval  SLIM_E_NOMEM  Insufficient memory
 *
 * Object serializer has a buffer to output serialized data.
 */
static slim_int
TObjectSerializer_Initialize(TObjectSerializer *self)
{
	SLIM_ASSERT(self != slim_nil);

	self->fBuf = slim_memory_alloc(SLIM_OBJSERIALIZER_CHUNK_SIZE);
	if (self->fBuf == slim_nil) {
		return SLIM_E_NOMEM;
	}

	self->fLen = SLIM_OBJSERIALIZER_CHUNK_SIZE;
	self->fCurPtr = self->fBuf;
	self->fCurLen = 0;

	self->fDataToBeHashed = slim_nil;
	self->fDataLenToBeHashed = 0;
	self->fMDType = SLIM_PGTHMBNLCACHE_MD_ALGO_MD5;

	return SLIM_E_OK;
}

static void
TObjectSerializer_Finalize(TObjectSerializer *self)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(self->fBuf != slim_nil);

	slim_memory_free(self->fBuf);
}

static slim_int
TObjectSerializer_PrepareBuffer(TObjectSerializer *self, slim_int in_len)
{
	slim_byte *p;
	slim_int len;

	if (self->fCurLen + in_len <= self->fLen) {
		return SLIM_E_OK;
	}

	len = self->fCurLen + SLIM_OBJSERIALIZER_HEADER_BYTES + SLIM_OBJSERIALIZER_CHUNK_SIZE;
	len = SLIM_ROUNDUP(len, SLIM_OBJSERIALIZER_CHUNK_SIZE);

	p = slim_memory_realloc(self->fBuf, len);
	if (p == slim_nil) {
		return SLIM_E_NOMEM;
	}

	self->fBuf = p;
	self->fLen = len;
	self->fCurPtr = p + self->fCurLen;

	return SLIM_E_OK;
}

static slim_int
TObjectSerializer_FillPaddingBySize(TObjectSerializer *self, slim_int in_size)
{
	slim_byte *p;
	slim_int len;

	if (self->fCurLen > in_size) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	if (self->fCurLen == in_size) {
		return SLIM_E_OK;
	}

	len = SLIM_ROUNDUP(in_size, SLIM_OBJSERIALIZER_CHUNK_SIZE);
	if (self->fLen < len) {
		p = slim_memory_realloc(self->fBuf, len);
		if (p == slim_nil) {
			return SLIM_E_NOMEM;
		}

		self->fBuf = p;
		self->fLen = len;
		self->fCurPtr = p + self->fCurLen;
	}

	slim_memset(self->fCurPtr, 0, in_size - self->fCurLen);

	self->fCurPtr = self->fBuf + in_size;
	self->fCurLen = in_size;

	return SLIM_E_OK;
}

static slim_int
TObjectSerializer_WriteEmpty(TObjectSerializer *self, slim_int in_tag)
{
	slim_int result;

	result = TObjectSerializer_PrepareBuffer(self, SLIM_OBJSERIALIZER_HEADER_BYTES);
	if (result != SLIM_E_OK) {
		return result;
	}

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_tag);
	self->fCurPtr += SLIM_OBJSERIALIZER_TAG_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_TAG_BYTES;

	SLIM_POKE_32_BE_UA(self->fCurPtr, 0);
	self->fCurPtr += SLIM_OBJSERIALIZER_LEN_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_LEN_BYTES;

	return SLIM_E_OK;
}

static slim_int
TObjectSerializer_WriteInt(TObjectSerializer *self, slim_int in_tag, slim_int in_value)
{
	slim_int result;

	result = TObjectSerializer_PrepareBuffer(self, SLIM_OBJSERIALIZER_HEADER_BYTES + 4);
	if (result != SLIM_E_OK) {
		return result;
	}

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_tag);
	self->fCurPtr += SLIM_OBJSERIALIZER_TAG_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_TAG_BYTES;

	SLIM_POKE_32_BE_UA(self->fCurPtr, 4);
	self->fCurPtr += SLIM_OBJSERIALIZER_LEN_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_LEN_BYTES;

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_value);
	self->fCurPtr += 4;
	self->fCurLen += 4;

	return SLIM_E_OK;
}

/**
 * Serializer doesn't write NULL.
 *
 * in_len is rounded up by 4 (bytes).
 */
static slim_int
TObjectSerializer_WriteString(TObjectSerializer *self, slim_int in_tag, slim_char *in_str,
	slim_int in_len)
{
	slim_int result, len;

	len = SLIM_ROUNDUP(in_len, 4);

	result = TObjectSerializer_PrepareBuffer(self, SLIM_OBJSERIALIZER_HEADER_BYTES + len);
	if (result != SLIM_E_OK) {
		return result;
	}

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_tag);
	self->fCurPtr += SLIM_OBJSERIALIZER_TAG_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_TAG_BYTES;

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_len);
	self->fCurPtr += SLIM_OBJSERIALIZER_LEN_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_LEN_BYTES;

	slim_memcpy(self->fCurPtr, in_str, in_len);
	if (len > in_len) {
		slim_memset(self->fCurPtr + in_len, 0, len - in_len);
	}
	self->fCurPtr += len;
	self->fCurLen += len;

	return SLIM_E_OK;
}

static slim_int
TObjectSerializer_WriteMD(TObjectSerializer *self, slim_int in_tag)
{
	slim_int result, len, digest_size;
	slim_byte *digest;

	SLIM_ASSERT(self->fMDType >= SLIM_PGTHMBNLCACHE_MD_ALGO_NULL && self->fMDType < SLIM_PGTHMBNLCACHE_MD_ALGOS);

	digest_size = MD_DigestSize(cSlim_CryptMDType[self->fMDType]);

	len = SLIM_ROUNDUP(digest_size, 4);

	result = TObjectSerializer_PrepareBuffer(self, SLIM_OBJSERIALIZER_HEADER_BYTES + len);
	if (result != SLIM_E_OK) {
		return result;
	}

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_tag);
	self->fCurPtr += SLIM_OBJSERIALIZER_TAG_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_TAG_BYTES;

	SLIM_POKE_32_BE_UA(self->fCurPtr, digest_size);
	self->fCurPtr += SLIM_OBJSERIALIZER_LEN_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_LEN_BYTES;

	if (self->fMDType != SLIM_PGTHMBNLCACHE_MD_ALGO_NULL) {
		digest = slim_memory_alloc(digest_size);
		if (digest == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TMD_Initialize(&self->fMD, cSlim_CryptMDType[self->fMDType]);
		TMD_Generate(&self->fMD, self->fDataToBeHashed, self->fDataLenToBeHashed, digest);
		TMD_Finalize(&self->fMD);

		slim_memcpy(self->fCurPtr, digest, digest_size);
		if (len > digest_size) {
			slim_memset(self->fCurPtr + digest_size, 0, len - digest_size);
		}
		self->fCurPtr += len;
		self->fCurLen += len;

		slim_memory_free(digest);
	}

	return SLIM_E_OK;
}

static slim_int
TObjectSerializer_WriteImage(TObjectSerializer *self, slim_int in_tag, slim_int in_format,
	TWWWImage in_image)
{
	slim_int result, poll = 0;
	slim_int total, len, len_ofs;
#ifdef SLIM_CONFIG_USE_IMAGE_ENCODER
	TImageEncoder encoder;
	TLIBPNGEncoderClass encoder_class;
#endif

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_format == SLIM_PGTHMBNL_FORMAT_PNG);
	SLIM_ASSERT(in_image != slim_nil);

	result = TObjectSerializer_PrepareBuffer(self, SLIM_OBJSERIALIZER_HEADER_BYTES);
	if (result != SLIM_E_OK) {
		return result;
	}

	SLIM_POKE_32_BE_UA(self->fCurPtr, in_tag);
	self->fCurPtr += SLIM_OBJSERIALIZER_TAG_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_TAG_BYTES;

	/* delay to write length of encoded image data */
	len_ofs = self->fCurLen;
	self->fCurPtr += SLIM_OBJSERIALIZER_LEN_BYTES;
	self->fCurLen += SLIM_OBJSERIALIZER_LEN_BYTES;

#ifdef SLIM_CONFIG_USE_IMAGE_ENCODER
	LIBPNGEncoder_Initialize(&encoder_class);
	encoder = ImageEncoder_New((TImageEncoderClass *)&encoder_class);
	if (encoder == slim_nil) {
		return SLIM_E_NOMEM;
	}
#endif
	total = 0;
	for (;;) {
		result = TObjectSerializer_PrepareBuffer(self, SLIM_OBJSERIALIZER_IMAGE_CHUNK_SIZE);
		if (result != SLIM_E_OK) {
			break;
		}
		/**
		 * @remarks  In current image encoder implementaion, out_written_len is updated only when
		 *           some data is written out to out_buf.
		 */
		len = 0;
#ifdef SLIM_CONFIG_USE_IMAGE_ENCODER
		poll = TImageEncoder_Progress(encoder, in_image, self->fCurPtr,
			SLIM_OBJSERIALIZER_IMAGE_CHUNK_SIZE, &len, -1);
#endif
		if (poll == SLIM_POLL_DONE) {
			total += len;
			self->fCurPtr += len;
			self->fCurLen += len;
			break;
		} else if (poll == SLIM_POLL_CONTINUE) {
			total += len;
			self->fCurPtr += len;
			self->fCurLen += len;
		} else {
			SLIM_ASSERT(poll == SLIM_POLL_ERROR);
			result = SLIM_E_GENERIC;
			break;
		}
	}
#ifdef SLIM_CONFIG_USE_IMAGE_ENCODER
	TImageEncoder_Delete(encoder);
	LIBPNGEncoder_Finalize(&encoder_class);
#endif

	if (result != SLIM_E_OK) {
		return result;
	}

	SLIM_POKE_32_BE_UA(self->fBuf + len_ofs, total);

	len = SLIM_ROUNDUP_P2(self->fCurLen, 4);
	if (len > self->fCurLen) {
		slim_memset(self->fCurPtr, 0, len - self->fCurLen);
	}
	self->fCurPtr = SLIM_ROUNDUP_A_P2(self->fCurPtr, 4);
	self->fCurLen = len;

	return SLIM_E_OK;
}


/** Object Deserializer */

struct TObjectDeserializer_ {
	slim_byte *fBuf;
	slim_int fLen;
	slim_byte *fCurPtr;
	slim_int fRestLen;

	/* Message Digest */
	TMD fMD;
	slim_byte *fDataToBeHashed;
	slim_word fDataLenToBeHashed;
	slim_int fMDType;
};
typedef struct TObjectDeserializer_ TObjectDeserializer;

static void
TObjectDeserializer_Initialize(TObjectDeserializer *self, slim_byte *in_buf, slim_int in_len)
{
	self->fBuf = in_buf;
	self->fLen = in_len;
	self->fCurPtr = in_buf;
	self->fRestLen = in_len;
	self->fDataToBeHashed = slim_nil;
	self->fDataLenToBeHashed = 0;
	self->fMDType = SLIM_PGTHMBNLCACHE_MD_ALGO_NULL;
}

static void
TObjectDeserializer_Finalize(TObjectDeserializer *self)
{
}

static slim_int
TObjectDeserializer_PeekTag(TObjectDeserializer *self, slim_word *out_tag)
{
	SLIM_ASSERT(out_tag != slim_nil);

	if (self->fRestLen == 0) {
		return SLIM_E_EOF;
	}

	if (self->fRestLen < SLIM_OBJSERIALIZER_HEADER_BYTES) {
		return SLIM_E_GENERIC;
	}

	*out_tag = SLIM_PEEK_32_BE_UA(self->fCurPtr);

	return SLIM_E_OK;
}

static slim_int
TObjectDeserializer_ReadField(TObjectDeserializer *self, slim_word *out_tag, slim_int *out_len,
	void **out_ptr)
{
	slim_word tag;
	slim_int len, round;

	if (self->fRestLen == 0) {
		return SLIM_E_EOF;
	}

	if (self->fRestLen < SLIM_OBJSERIALIZER_HEADER_BYTES) {
		return SLIM_E_GENERIC;
	}

	tag = SLIM_PEEK_32_BE_UA(self->fCurPtr);
	SLIM_SS_FORWARD(self->fCurPtr, self->fRestLen, SLIM_OBJSERIALIZER_TAG_BYTES);

	len = (slim_int)SLIM_PEEK_32_BE_UA(self->fCurPtr);
	SLIM_SS_FORWARD(self->fCurPtr, self->fRestLen, SLIM_OBJSERIALIZER_LEN_BYTES);

	round = SLIM_ROUNDUP(len, 4);

	if (self->fRestLen < round) {
		return SLIM_E_GENERIC;
	}

	if (out_tag != slim_nil) {
		*out_tag = tag;
	}
	if (out_len != slim_nil) {
		*out_len = len;
	}
	if (out_ptr != slim_nil) {
		*out_ptr = self->fCurPtr;
	}

	SLIM_SS_FORWARD(self->fCurPtr, self->fRestLen, round);

	return SLIM_E_OK;
}

static slim_int
TObjectDeserializer_VerifyMD(TObjectDeserializer *self, slim_byte *in_buf)
{
	slim_int result, digest_size;
	slim_byte *digest;

	SLIM_ASSERT(self->fMDType >= SLIM_PGTHMBNLCACHE_MD_ALGO_NULL && self->fMDType < SLIM_PGTHMBNLCACHE_MD_ALGOS);

	digest_size = MD_DigestSize(cSlim_CryptMDType[self->fMDType]);
	digest = slim_memory_alloc(digest_size);
	if (digest == slim_nil) {
		return SLIM_E_NOMEM;
	}
	TMD_Initialize(&self->fMD, cSlim_CryptMDType[self->fMDType]);
	TMD_Generate(&self->fMD, self->fDataToBeHashed, self->fDataLenToBeHashed, digest);
	TMD_Finalize(&self->fMD);

	result = slim_memcmp(in_buf, digest, digest_size);
	slim_memory_free(digest);
	if (result == 0) {
		return SLIM_E_OK;
	} else {
		return SLIM_PGTHMBNLCACHE_E_INVAL_MD;
	}
}


/* Null Disk Cache Device */

static slim_int
slim_null_device_open_map(slim_opaque in_user_data, slim_int in_flag, slim_opaque *out_desc)
{
	return SLIM_E_OK;
}

static void
slim_null_device_close_map(slim_opaque in_user_data, slim_opaque in_desc)
{
}

static slim_int
slim_null_device_open_dat(slim_opaque in_user_data, slim_int in_flag, slim_opaque *out_desc)
{
	return SLIM_E_OK;
}

static void
slim_null_device_close_dat(slim_opaque in_user_data, slim_opaque in_desc)
{
}

static slim_int
slim_null_device_seek(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_offset,
	slim_int in_origin, slim_int *out_offset)
{
	if (out_offset != slim_nil) {
		*out_offset = 0;
	}

	return SLIM_E_OK;
}

static slim_int
slim_null_device_read(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_len, void *out_buf,
	slim_int *out_len)
{
	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(out_len != slim_nil);

	*out_len = 0;
	return SLIM_E_EOF;
}

static slim_int
slim_null_device_write(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_len, void *in_buf,
	slim_int *out_len)
{
	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(out_len != slim_nil);

	*out_len = in_len;
	return SLIM_E_OK;
}

static slim_int
slim_null_device_clear(slim_opaque in_user_data)
{
	return SLIM_E_OK;
}

static void
slim_null_device_notify_attach(slim_opaque in_user_data)
{
}

static void
slim_null_device_notify_detach(slim_opaque in_user_data)
{
}

static void
DiskCacheDevice_SetNullDevice(TDiskCacheDevice *out_device)
{
	SLIM_ASSERT(out_device != slim_nil);

	out_device->fUserData = (slim_opaque)0;
	out_device->fBlockSize = 1;
	out_device->fCapacity = SLIM_INT_MAX;
	out_device->fOpenMapProc = slim_null_device_open_map;
	out_device->fCloseMapProc = slim_null_device_close_map;
	out_device->fOpenDatProc = slim_null_device_open_dat;
	out_device->fCloseDatProc = slim_null_device_close_dat;
	out_device->fSeekProc = slim_null_device_seek;
	out_device->fReadProc = slim_null_device_read;
	out_device->fWriteProc = slim_null_device_write;
	out_device->fClearProc = slim_null_device_clear;
	out_device->fNotifyAttachProc = slim_null_device_notify_attach;
	out_device->fNotifyDetachProc = slim_null_device_notify_detach;
}


/* Implementation of TDiskCacheDevice I/F with SLIM file peer */

struct iTSLIMFileDevice_ {
	TString fMapFile;
	TString fDatFile;
};
typedef struct iTSLIMFileDevice_ iTSLIMFileDevice;
typedef struct iTSLIMFileDevice_ **TSLIMFileDevice;

#define TSLIMFileDevice_Lock(self)		((iTSLIMFileDevice *)slim_handle_lock((slim_handle)(self)))
#define TSLIMFileDevice_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TSLIMFileDevice_Locate(self)	((iTSLIMFileDevice *)slim_handle_locate((slim_handle)(self)))
#define TSLIMFileDevice_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))
#define TSLIMFileDevice_MapFile(self)	((TString)slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTSLIMFileDevice, fMapFile)))
#define TSLIMFileDevice_DatFile(self)	((TString)slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTSLIMFileDevice, fDatFile)))

static TSLIMFileDevice
SLIMFileDevice_New(slim_char *in_dir_name)
{
	slim_bool ok;
	slim_handle obj;
	TStringFormatCookie cookie;
	TString map_file, dat_file;
	iTSLIMFileDevice *iobj;

	SLIM_ASSERT(in_dir_name != slim_nil);

	obj = slim_nil;
	map_file = slim_nil;
	dat_file = slim_nil;

	obj = slim_handle_alloc(sizeof(iTSLIMFileDevice));
	if (obj == slim_nil) {
		return slim_nil;
	}

	map_file = String_NewCS(in_dir_name);
	if (map_file == slim_nil) {
		goto err;
	}
	TString_StartFormat(map_file, &cookie);
	ok = TString_FormatCS(map_file, &cookie, SLIM_T("thmbnl.map"));
	TString_EndFormat(map_file, &cookie);
	if (!ok) {
		goto err;
	}

	dat_file = String_NewCS(in_dir_name);
	if (dat_file == slim_nil) {
		goto err;
	}
	TString_StartFormat(dat_file, &cookie);
	ok = TString_FormatCS(dat_file, &cookie, SLIM_T("thmbnl01.dat"));
	TString_EndFormat(dat_file, &cookie);
	if (!ok) {
		goto err;
	}

	iobj = (iTSLIMFileDevice *)slim_handle_locate(obj);
	iobj->fMapFile = map_file;
	iobj->fDatFile = dat_file;
	slim_handle_unlocate(obj);

	return (TSLIMFileDevice)obj;

err:
	if (dat_file != slim_nil) {
		TString_Delete(dat_file);
	}
	if (map_file != slim_nil) {
		TString_Delete(map_file);
	}
	slim_handle_free(obj);

	return slim_nil;
}

static void
TSLIMFileDevice_Delete(TSLIMFileDevice self)
{
	iTSLIMFileDevice *iself;

	iself = TSLIMFileDevice_Lock(self);
	SLIM_ASSERT(iself->fMapFile != slim_nil);
	SLIM_ASSERT(iself->fDatFile != slim_nil);
	TString_Delete(iself->fMapFile);
	TString_Delete(iself->fDatFile);
	TSLIMFileDevice_Unlock(self);

	slim_handle_free((slim_handle)self);
}

static slim_int
slim_file_device_open_map(slim_opaque in_user_data, slim_int in_flag, slim_opaque *out_desc)
{
	slim_char *file;
	slim_int desc;
	TString map_file;
	TSLIMFileDevice device;

	SLIM_ASSERT(out_desc != slim_nil);

	device = (TSLIMFileDevice)in_user_data;
	SLIM_ASSERT(device != slim_nil);

	map_file = TSLIMFileDevice_MapFile(device);
	SLIM_ASSERT(map_file != slim_nil);

	file = TString_Lock(map_file);
	desc = slimFileOpenPeer(file, in_flag);
	TString_Unlock(map_file);
	if (desc == -1) {
		return SLIM_E_GENERIC;
	}

	*out_desc = (slim_opaque)desc;

	return SLIM_E_OK;
}

/*
 * We don't check if in_desc is file descriptor for the map file.
 */
static void
slim_file_device_close_map(slim_opaque in_user_data, slim_opaque in_desc)
{
	slimFileClosePeer((slim_int)in_desc);
}

static slim_int
slim_file_device_open_dat(slim_opaque in_user_data, slim_int in_flag, slim_opaque *out_desc)
{
	slim_char *file;
	slim_int desc;
	TString dat_file;
	TSLIMFileDevice device;

	SLIM_ASSERT(out_desc != slim_nil);

	device = (TSLIMFileDevice)in_user_data;
	SLIM_ASSERT(device != slim_nil);

	dat_file = TSLIMFileDevice_DatFile(device);
	SLIM_ASSERT(dat_file != slim_nil);

	file = TString_Lock(dat_file);
	desc = slimFileOpenPeer(file, in_flag);
	TString_Unlock(dat_file);
	if (desc == -1) {
		return SLIM_E_GENERIC;
	}

	*out_desc = (slim_opaque)desc;

	return SLIM_E_OK;
}

/*
 * We don't check if in_desc is file descriptor for the dat file.
 */
static void
slim_file_device_close_dat(slim_opaque in_user_data, slim_opaque in_desc)
{
	slimFileClosePeer((slim_int)in_desc);
}

static slim_int
slim_file_device_seek(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_offset,
	slim_int in_origin, slim_int *out_offset)
{
	slim_int result;

	result = slimFileSeekPeer((slim_int)in_desc, in_offset, in_origin);
	if (result < 0) {
		if (out_offset != slim_nil) {
			*out_offset = -1;
		}
		return SLIM_E_GENERIC;
	}

	if (out_offset != slim_nil) {
		*out_offset = result;
	}

	return SLIM_E_OK;
}

static slim_int
slim_file_device_read(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_len, void *out_buf,
	slim_int *out_len)
{
	slim_int len;

	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(out_len != slim_nil);

	len = slimFileReadPeer((slim_int)in_desc, out_buf, in_len);
	if (len <= -1) {
		SLIM_ASSERT(len == -1);
		*out_len = 0;
		return SLIM_E_GENERIC;
	}
	if (len == 0) {
		*out_len = 0;
		return SLIM_E_EOF;
	}

	*out_len = len;
	return SLIM_E_OK;
}

static slim_int
slim_file_device_write(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_len, void *in_buf,
	slim_int *out_len)
{
	slim_int len;

	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(out_len != slim_nil);

	len = slimFileWritePeer((slim_int)in_desc, in_buf, in_len);
	if (len <= -1) {
		SLIM_ASSERT(len == -1);
		*out_len = 0;
		return SLIM_E_GENERIC;
	}

	*out_len = len;
	return SLIM_E_OK;
}

static slim_int
slim_file_device_clear(slim_opaque in_user_data)
{
	slim_char *file;
	TSLIMFileDevice device;
	iTSLIMFileDevice *idevice;
	TString map_file, dat_file;

	device = (TSLIMFileDevice)in_user_data;
	SLIM_ASSERT(device != slim_nil);

	idevice = TSLIMFileDevice_Locate(device);
	map_file = idevice->fMapFile;
	dat_file = idevice->fDatFile;
	TSLIMFileDevice_Unlocate(device);
	SLIM_ASSERT(map_file != slim_nil);
	SLIM_ASSERT(dat_file != slim_nil);

	file = TString_Lock(map_file);
	(void)slimFileDeletePeer(file);
	TString_Unlock(map_file);

	file = TString_Lock(dat_file);
	(void)slimFileDeletePeer(file);
	TString_Unlock(dat_file);

	return SLIM_E_OK;
}

static void
slim_file_device_notify_attach(slim_opaque in_user_data)
{
	/* nothing to do */
}

static void
slim_file_device_notify_detach(slim_opaque in_user_data)
{
	TSLIMFileDevice device;

	device = (TSLIMFileDevice)in_user_data;
	SLIM_ASSERT(device != slim_nil);

	TSLIMFileDevice_Delete(device);
}

/*
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 */
static slim_int
SLIMFileDevice_CreateObject(slim_char *in_dir_name, slim_int in_block_size, slim_int in_capacity,
	TDiskCacheDevice *out_device)
{
	TSLIMFileDevice device;

	SLIM_ASSERT(in_dir_name != slim_nil);
	SLIM_ASSERT(in_block_size > 0);
	SLIM_ASSERT(in_capacity > 0);

	device = SLIMFileDevice_New(in_dir_name);
	if (device == slim_nil) {
		return SLIM_E_NOMEM;
	}

	out_device->fUserData = (slim_opaque)device;
	out_device->fBlockSize = in_block_size;
	out_device->fCapacity = in_capacity;
	out_device->fOpenMapProc = slim_file_device_open_map;
	out_device->fCloseMapProc = slim_file_device_close_map;
	out_device->fOpenDatProc = slim_file_device_open_dat;
	out_device->fCloseDatProc = slim_file_device_close_dat;
	out_device->fSeekProc = slim_file_device_seek;
	out_device->fReadProc = slim_file_device_read;
	out_device->fWriteProc = slim_file_device_write;
	out_device->fClearProc = slim_file_device_clear;
	out_device->fNotifyAttachProc = slim_file_device_notify_attach;
	out_device->fNotifyDetachProc = slim_file_device_notify_detach;

	return SLIM_E_OK;
}


/* Page Thumbnail */

static slim_int
TPageThumbnail_SerializeHeader(TPageThumbnail *self, TObjectSerializer *inout_serializer)
{
	slim_int result;

	SLIM_ASSERT(inout_serializer != slim_nil);

	/* start */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0x00000000);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* signature */
	result = TObjectSerializer_WriteString(inout_serializer, 0x00000001, SLIM_T("pgthmbnl.dat"), 12);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* major version */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00000002, 1);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* minor version */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00000003, 0);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* Message Digest */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00000004, inout_serializer->fMDType);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* end */
	return TObjectSerializer_WriteEmpty(inout_serializer, 0x0000FFFF);
}

static slim_int
TPageThumbnail_SerializeBody(TPageThumbnail *self, TObjectSerializer *inout_serializer)
{
	slim_int result, md_begin_len;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(self->fImage != slim_nil);

	md_begin_len = inout_serializer->fCurLen;

	/* thumbnail - start */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0x00010000);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* thumbnail - format */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00010001, self->fFormat);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* thumbnail - end */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0x0001FFFF);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* encoded image - start */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0x00020000);
	if (result != SLIM_E_OK) {
		return result;
	}

	/** encoded image - data */
	result = TObjectSerializer_WriteImage(inout_serializer, 0x00020001, self->fFormat, self->fImage);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* encoded image - end */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0x0002FFFF);
	if (result != SLIM_E_OK) {
		return result;
	}

	inout_serializer->fDataToBeHashed = inout_serializer->fBuf + md_begin_len;
	inout_serializer->fDataLenToBeHashed = inout_serializer->fCurPtr - inout_serializer->fDataToBeHashed;

	return result;
}

static slim_int
TPageThumbnail_SerializeFooter(TPageThumbnail *self, TObjectSerializer *inout_serializer)
{
	slim_int result;

	SLIM_ASSERT(inout_serializer != slim_nil);

	/* start */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0xFFFF0000);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* MD */
	result = TObjectSerializer_WriteMD(inout_serializer, 0xFFFF0001);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* end */
	return TObjectSerializer_WriteEmpty(inout_serializer, 0xFFFFFFFF);
}

static slim_int
TPageThumbnail_Serialize(TPageThumbnail *self, TObjectSerializer *inout_serializer)
{
	slim_int result;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(self->fImage != slim_nil);
	SLIM_ASSERT(inout_serializer != slim_nil);

	result = TPageThumbnail_SerializeHeader(self, inout_serializer);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TPageThumbnail_SerializeBody(self, inout_serializer);
	if (result != SLIM_E_OK) {
		return result;
	}

	return TPageThumbnail_SerializeFooter(self, inout_serializer);
}

static slim_int
TPageThumbnail_Deserialize(TPageThumbnail *self, slim_bool in_decode,
	TObjectDeserializer *inout_deserializer)
{
	void *ptr, *data;
	slim_bool ok;
	slim_int result, poll, len, md_type, image_format;
	slim_word tag;
	TImageDecoder decoder;
	TLIBPNGDecoderClass decoder_class;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(inout_deserializer != slim_nil);

	LIBPNGDecoder_Initialize(&decoder_class);

	for (;;) {
		result = TObjectDeserializer_ReadField(inout_deserializer, &tag, &len, &ptr);
		if (result == SLIM_E_EOF) {
			result = SLIM_E_OK;
			break;
		}
		if (result != SLIM_E_OK) {
			break;
		}

		/* get or check information from MAP file, but we don't check order is corrected */
		switch (tag) {
		case 0x00000001:
			ok = slim_ss_streq_cs(ptr, 12, SLIM_T("pgthmbnl.dat"));
			if (!ok) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE;
			}
			break;
		case 0x00000004:
			md_type = (slim_int)SLIM_PEEK_32_BE_UA(ptr);
			if (md_type < SLIM_PGTHMBNLCACHE_MD_ALGO_NULL || md_type >= SLIM_PGTHMBNLCACHE_MD_ALGOS) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE;
				break;
			}
			inout_deserializer->fMDType = md_type;
			break;
		case 0x0000FFFF:
			inout_deserializer->fDataToBeHashed = inout_deserializer->fCurPtr;
			break;
		case 0x00010001:
			image_format = (slim_int)SLIM_PEEK_32_BE_UA(ptr);
			if (image_format < SLIM_PGTHMBNL_FORMAT_RAW || image_format >= SLIM_PGTHMBNL_FORMATS) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_IMG_FORMAT;
			}
			break;
		case 0x00020001:
			TWWWImage_Reset(self->fImage);
			if (self->fData != slim_nil) {
				slim_handle_free(self->fData);
				self->fData = slim_nil;
				self->fDataSize = 0;
			}
			if (in_decode) {
				decoder = ImageDecoder_New(&decoder_class);
				if (decoder == slim_nil) {
					result = SLIM_E_NOMEM;
					break;
				}
				for (;;) {
					poll = TImageDecoder_Progress(decoder, self->fImage, ptr, len, len, -1, -1);
					if (poll != SLIM_POLL_CONTINUE) {
						break;
					}
				}
				TImageDecoder_Delete(decoder);
			} else {
				self->fData = slim_handle_alloc(len);
				if (self->fData == slim_nil) {
					result = SLIM_E_NOMEM;
					break;
				}
				data = slim_handle_lock(self->fData);
				slim_memcpy(data, ptr, len);
				slim_handle_unlock(self->fData);
				self->fDataSize = len;
			}
			break;
		case 0x0002FFFF:
			inout_deserializer->fDataLenToBeHashed = inout_deserializer->fCurPtr - inout_deserializer->fDataToBeHashed;
			SLIM_ASSERT(inout_deserializer->fDataLenToBeHashed >= 0);
			break;
		case 0xFFFF0001:
			if (inout_deserializer->fMDType != SLIM_PGTHMBNLCACHE_MD_ALGO_NULL) {
				result = TObjectDeserializer_VerifyMD(inout_deserializer, ptr);
				if (result != SLIM_E_OK) {
					break;
				}
			}
			break;
		default:
			/* do nothing */
			break;
		}
		
		if (result != SLIM_E_OK) {
			break;
		}
	}

	LIBPNGDecoder_Finalize(&decoder_class);

	return result;
}

slim_int
TPageThumbnail_AppendFirstFrame(TPageThumbnail *self, TWWWPixelMap *in_pixmap)
{
	slim_bool ok;
	TWWWImage image;
	TWWWPixelMap *dest_pixmap;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(self->fImage != slim_nil);
	SLIM_ASSERT(in_pixmap != slim_nil);

	image = self->fImage;
	TWWWImage_Reset(image);

	/*
	 * Public API TWWWImage_AppendFirstFrame() requires decoder source type (SLIM_WWWIMAGE_SRC_XXX),
	 * and we can get pixel map type (SLIM_WWWPIXMAP_XXX) from pixmap. So we use private API
	 * TWWWImage_AppendFirstFrame2() to append a pixel map.
	 */
	ok = TWWWImage_AppendFirstFrame2(image, in_pixmap->fPixelMapType, in_pixmap->fWidth,
		in_pixmap->fHeight);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	/*
	 * At present, TWWWImage doesn't provide a method to append a pixel map directly.
	 * Therefore, we have to use private API TWWWPixelMap_CopyAllToSameType() after calling
	 * TWWWImage_AppendFirstFrame2().
	 */
	dest_pixmap = TWWWImage_LockPixelMap(image, 0);
	TWWWPixelMap_CopyAllToSameType(in_pixmap, dest_pixmap);
	TWWWImage_UnlockPixelMap(image, 0);

	return SLIM_E_OK;
}

SLIM_API slim_bool
TPageThumbnail_Initialize(TPageThumbnail *self, TWWWImageClass *in_image_class)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_image_class != slim_nil);

	self->fFormat = SLIM_PGTHMBNL_FORMAT_PNG;

	self->fImage = WWWImage_New(in_image_class);
	if (self->fImage == slim_nil) {
		return slim_false;
	}

	self->fData = slim_nil;
	self->fDataSize = 0;

	return slim_true;
}

SLIM_API void
TPageThumbnail_Finalize(TPageThumbnail *self)
{
	SLIM_ASSERT(self != slim_nil);

	if (self->fImage != slim_nil) {
		TWWWImage_Delete(self->fImage);
	}

	if (self->fData != slim_nil) {
		slim_handle_free(self->fData);
	}

	/* for safety */
	self->fFormat = SLIM_PGTHMBNL_FORMAT_PNG;
	self->fImage = slim_nil;
	self->fData = slim_nil;
	self->fDataSize = 0;
}


/* Page Thumbnail Cache */

#define SLIM_PGTHMBNL_HASHSIZE		32
#define SLIM_PGTHMBNL_BMAP_WORDS	1024

struct TPageThumbnailCacheItem_ {
	slim_opaque fHashNext;
	TURLString fURL;
	slim_int fDataOffset;
	slim_int fDataSize;
};
typedef struct TPageThumbnailCacheItem_ TPageThumbnailCacheItem;

/**
 * @todo  Should we define TPageThumbnailCacheClass to override behaviors?
 */
struct iTPageThumbnailCache_ {
	slim_int fMaxItems;

	/* Device I/F */
	TDiskCacheDevice fDevice;

	/* Block Map */
	slim_vhandle fBlockMap;		/* Array of slim_word */
	slim_int fBlockMapWords;	/* Words of fBlockMap */

	/* URL Map */
	TSpecList fItemList;	/* LRU list of TPageThumbnailCacheItem */
	THash fHash;
	slim_opaque fHashTable[SLIM_PGTHMBNL_HASHSIZE];

	/* Current File Size */
	slim_int fMapDataSize;	/* this member to calculate MapFileSize when increase or decrease */
	slim_int fDatFileSize;

	/* Rewrite File */
	slim_bool fIsInconsistent;
};
typedef struct iTPageThumbnailCache_ iTPageThumbnailCache;

#define TPageThumbnailCache_Lock(self)		((iTPageThumbnailCache *)slim_handle_lock((slim_handle)(self)))
#define TPageThumbnailCache_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TPageThumbnailCache_Locate(self)	((iTPageThumbnailCache *)slim_handle_locate((slim_handle)(self)))
#define TPageThumbnailCache_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

static void
PageThumbnailCache_MakeEmptyItemList(TSpecList *in_list)
{
	slim_pix pix;
	TPageThumbnailCacheItem *item;

	SLIM_ASSERT(in_list != slim_nil);

	pix = TSpecList_First(in_list);
	while (pix != slim_pix_nil) {
		item = TSpecList_LockItem(in_list, pix);
		SLIM_ASSERT(item->fURL != slim_nil);
		TURLString_Delete(item->fURL);
		TSpecList_UnlockItem(in_list, pix);
		pix = TSpecList_Next(in_list, pix);
	}

	TSpecList_MakeEmpty(in_list);
}

static slim_opaque
PageThumbnailCache_GetHashKey(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static slim_int
PageThumbnailCache_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TPageThumbnailCacheItem *item;

	item = (TPageThumbnailCacheItem *)in_item_key;
	SLIM_ASSERT(item != slim_nil);
	SLIM_ASSERT(item->fURL != slim_nil);

	return TURLString_Hash(item->fURL);
}

static slim_int
PageThumbnailCache_ExtHash(slim_opaque in_ext_key)
{
	TPageThumbnailCacheKey *key;

	key = (TPageThumbnailCacheKey *)in_ext_key;
	SLIM_ASSERT(key != slim_nil);
	SLIM_ASSERT(key->fURL != slim_nil);

	return TURLString_Hash(key->fURL);
}

static slim_bool
PageThumbnailCache_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key,
	slim_opaque in_ext_key, slim_int in_full_hash)
{
	TPageThumbnailCacheItem *item;
	TPageThumbnailCacheKey *key;

	item = (TPageThumbnailCacheItem *)in_item_key;
	SLIM_ASSERT(item != slim_nil);
	SLIM_ASSERT(item->fURL != slim_nil);

	key = (TPageThumbnailCacheKey *)in_ext_key;
	SLIM_ASSERT(key != slim_nil);
	SLIM_ASSERT(key->fURL != slim_nil);

	return TURLString_EqualUS(item->fURL, key->fURL);
}

static void *
PageThumbnailCache_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TPageThumbnailCache obj;
	iTPageThumbnailCache *iobj;
	void *ret;

	obj = (TPageThumbnailCache)in_item_coll;
	iobj = TPageThumbnailCache_Locate(obj);
	ret = TSpecList_LockItem(&iobj->fItemList, (slim_pix)in_item);
	TPageThumbnailCache_Unlocate(obj);
	return ret;
}

static void
PageThumbnailCache_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TPageThumbnailCache obj;
	iTPageThumbnailCache *iobj;

	obj = (TPageThumbnailCache)in_item_coll;
	iobj = TPageThumbnailCache_Locate(obj);
	TSpecList_UnlockItem(&iobj->fItemList, (slim_pix)in_item);
	TPageThumbnailCache_Unlocate(obj);
}

static slim_pix
TPageThumbnailCache_FindItem(TPageThumbnailCache self, TPageThumbnailCacheKey *in_key, slim_int *out_hash)
{
	slim_pix pix;
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key->fURL != slim_nil);

	iself = TPageThumbnailCache_Lock(self);
	pix = (slim_pix)THash_Find1(&iself->fHash, (slim_opaque)in_key, out_hash);
	TPageThumbnailCache_Unlock(self);

	return pix;
}

static slim_int
iTPageThumbnailCache_MarkDatBlock(iTPageThumbnailCache *iself, slim_int in_offset, slim_int in_size, slim_bool in_mark)
{
	slim_bool ok;
	slim_int i, block_index, blocks, words;
	slim_int word_index, bit_offset, new_words;
	slim_word *block_map, mask;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(iself->fDevice.fBlockSize > 0);
	SLIM_ASSERT(iself->fBlockMap != slim_nil);
	SLIM_ASSERT(iself->fBlockMapWords > 0);

	SLIM_ASSERT((in_offset % iself->fDevice.fBlockSize) == 0);
	block_index = in_offset / iself->fDevice.fBlockSize;		/* index of block which starts from 0 */
	blocks = SLIM_HOWMANY(in_size, iself->fDevice.fBlockSize);	/* number of used blocks */
	words = SLIM_HOWMANY(blocks, SLIM_PGTHMBNL_WORD_BITS);

	word_index = block_index / SLIM_PGTHMBNL_WORD_BITS;	/* index of map word array */
	bit_offset = block_index % SLIM_PGTHMBNL_WORD_BITS;	/* offset in the word pointed by word_index */

	if (in_mark) {
		if (word_index + words > iself->fBlockMapWords) {
			new_words = SLIM_ROUNDUP(word_index + words, SLIM_PGTHMBNL_BMAP_WORDS);
			ok = slim_vhandle_realloc(iself->fBlockMap, new_words * sizeof(slim_word));
			if (!ok) {
				return SLIM_E_NOMEM;
			}
			block_map = slim_vhandle_lock(iself->fBlockMap);
			slim_memset(&block_map[iself->fBlockMapWords], 0,
				(new_words - iself->fBlockMapWords) * sizeof(slim_word));
			slim_vhandle_unlock(iself->fBlockMap);
			iself->fBlockMapWords = new_words;
		}
	}

	mask = (1 << bit_offset);
	block_map = slim_vhandle_locate(iself->fBlockMap);
	for (i = 0; i < blocks; i++) {
		if (in_mark) {
			SLIM_ASSERT((block_map[word_index] & mask) == 0);
			block_map[word_index] |= mask;
		} else {
			SLIM_ASSERT((block_map[word_index] & mask) != 0);
			block_map[word_index] &= ~mask;
		}
		if (mask == 0x80000000) {
			mask = 0x00000001;
			word_index++;
		} else {
			mask <<= 1;
		}
	}
	slim_vhandle_unlocate(iself->fBlockMap);

	return SLIM_E_OK;
}

static slim_int
iTPageThumbnailCache_CalcMapHeaderSize(iTPageThumbnailCache *iself)
{
	slim_int size = 0;

	/* start */
	size += SLIM_OBJSERIALIZER_HEADER_BYTES;

	/* signature */
	size += (SLIM_OBJSERIALIZER_HEADER_BYTES + 12);

	/* major version */
	size += (SLIM_OBJSERIALIZER_HEADER_BYTES + 4);

	/* minor version */
	size += (SLIM_OBJSERIALIZER_HEADER_BYTES + 4);

	/* Message Digest */
	size += (SLIM_OBJSERIALIZER_HEADER_BYTES + 4);

	/* end */
	size += SLIM_OBJSERIALIZER_HEADER_BYTES;

	return size;
}

static slim_int
iTPageThumbnailCache_CalcMapItemSize(iTPageThumbnailCache *iself, TURLString in_url)
{
	slim_int map_size, url_len;

	/* architecture of map file(TPageThumbnailCacheItem)
	 *
	 * ---- tag ---- len ---- value
	 * 00010000 00000000 start of TPageThumbnailCacheItem data
	 * 00010001 00000004 TPageThumbnailCacheItem::fDataOffset
	 * 00010002 00000004 TPageThumbnailCacheItem::fDataSize
	 * 00010003 ???????? length of URL
	 * 0001FFFF 00000000 end of TPageThumbnailCacheItem data
	 */
	url_len = TURLString_Length(in_url);
	/* url_len is rounded up by 4 (bytes). */
	url_len = SLIM_ROUNDUP(url_len, 4);
	map_size = (SLIM_OBJSERIALIZER_HEADER_BYTES * 5)	/* header size to add map file(a part of TPageThumbnailCacheItem) */
		+ (4 * 2)										/* bytes for TPageThumbnailCacheItem::fDataOffset, fDataSize */
		+ url_len;					/* URL length */

	return map_size;
}

static slim_int
iTPageThumbnailCache_CalcMapFooterSize(iTPageThumbnailCache *iself, TObjectSerializer *in_serializer)
{
	slim_int size = 0;

	SLIM_ASSERT(in_serializer->fMDType >= SLIM_PGTHMBNLCACHE_MD_ALGO_NULL && in_serializer->fMDType < SLIM_PGTHMBNLCACHE_MD_ALGOS);

	/* start */
	size += SLIM_OBJSERIALIZER_HEADER_BYTES;

	/* MD */
	size += SLIM_OBJSERIALIZER_HEADER_BYTES;
	size += MD_DigestSize(cSlim_CryptMDType[in_serializer->fMDType]);

	/* end */
	size += SLIM_OBJSERIALIZER_HEADER_BYTES;

	return size;
}

/**
 * Removes an item specified by a pix.
 *
 * @remarks  This function doesn't update the map file. The map file should be updated by caller.
 */
static void
iTPageThumbnailCache_RemoveItem(iTPageThumbnailCache *iself, slim_pix in_pix)
{
	TPageThumbnailCacheItem *item;
	slim_int remove_dat_size;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_pix != slim_pix_nil);

	item = TSpecList_LockItem(&iself->fItemList, in_pix);
	THash_Remove1(&iself->fHash, (slim_opaque)in_pix);
	iTPageThumbnailCache_MarkDatBlock(iself, item->fDataOffset, item->fDataSize, slim_false);
	iself->fMapDataSize -= iTPageThumbnailCache_CalcMapItemSize(iself, item->fURL);
	remove_dat_size = SLIM_ROUNDUP(item->fDataSize, iself->fDevice.fBlockSize);
	iself->fDatFileSize -= remove_dat_size;
	TURLString_Delete(item->fURL);
	TSpecList_UnlockItem(&iself->fItemList, in_pix);

	TSpecList_Remove(&iself->fItemList, in_pix);
}

static slim_int
iTPageThumbnailCache_ReadMapHeader(iTPageThumbnailCache *iself, TObjectDeserializer *inout_deserializer)
{
	void * ptr;
	slim_int result;
	slim_int len, md_type;
	slim_bool ok;
	slim_word tag;

	/* get or check information from MAP file, but we don't check order is corrected */
	for (;;) {
		result = TObjectDeserializer_ReadField(inout_deserializer, &tag, &len, &ptr);
		if (result != SLIM_E_OK) {
			return result;
		}
		if (tag == 0x0000FFFF) {
			break;
		}
		switch (tag) {
		case 0x00000001:
			ok = slim_ss_streq_cs(ptr, 12, SLIM_T("pgthmbnl.map"));
			if (!ok) {
				return SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE;
			}
			break;
		case 0x00000004:
			md_type = (slim_int)SLIM_PEEK_32_BE_UA(ptr);
			if (md_type < SLIM_PGTHMBNLCACHE_MD_ALGO_NULL || md_type >= SLIM_PGTHMBNLCACHE_MD_ALGOS) {
				return SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE;
			}
			inout_deserializer->fMDType = md_type;
			break;
		default:
			/* do nothing */
			break;
		}
	}

	return SLIM_E_OK;
}

static slim_int
iTPageThumbnailCache_ReadMapItem(iTPageThumbnailCache *iself, TObjectDeserializer *inout_deserializer)
{
	void * ptr;
	slim_int result;
	slim_int len;
	slim_int hash;
	slim_word tag;
	slim_pix pix;
	TPageThumbnailCacheItem item;
	TPageThumbnailCacheKey key;

	result = SLIM_E_OK;

	item.fDataOffset = -1;
	item.fDataSize = -1;
	item.fURL = slim_nil;

	inout_deserializer->fDataToBeHashed = inout_deserializer->fCurPtr;

	/**
	 * @remarks  In current implementation, we don't take care of order of items.
	 *
	 * @remarks  item.fURL is deleted at the end of this function.
	 */
	for (;;) {
		result = TObjectDeserializer_PeekTag(inout_deserializer, &tag);
		if (result != SLIM_E_OK) {
			break;
		}
		if ((tag & 0xFFFF0000) == 0xFFFF0000) {
			/* end of body */
			inout_deserializer->fDataLenToBeHashed = inout_deserializer->fCurPtr
				- inout_deserializer->fDataToBeHashed;
			SLIM_ASSERT(inout_deserializer->fDataLenToBeHashed >= 0);
			SLIM_ASSERT(result == SLIM_E_OK);
			break;
		}

		result = TObjectDeserializer_ReadField(inout_deserializer, &tag, &len, &ptr);
		if (result != SLIM_E_OK) {
			break;
		}
		switch (tag) {
		case 0x00010000:	/* start */
			if (item.fDataOffset != -1 || item.fDataSize != -1 || item.fURL != slim_nil) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			if (len != 0) {
				SLIM_ASSERT(len == 0);
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
			}
			break;
		case 0x00010001:	/* offset */
			if (item.fDataOffset >= 0) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			if (len != 4) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			item.fDataOffset = (slim_int)SLIM_PEEK_32_BE_UA(ptr);
			if (item.fDataOffset < 0) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			break;
		case 0x00010002:	/* size */
			if (item.fDataSize > 0) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			if (len != 4) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			item.fDataSize = (slim_int)SLIM_PEEK_32_BE_UA(ptr);
			if (item.fDataSize <= 0) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			break;
		case 0x00010003:	/* URL */
			if (item.fURL != slim_nil) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			if (len < 0) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			item.fURL = URLString_NewSS(ptr, len);
			if (item.fURL == slim_nil) {
				result = SLIM_E_NOMEM;
				break;
			}
			break;
		case 0x0001FFFF:	/* end */
			if (item.fDataOffset < 0 || item.fDataSize <= 0 || item.fURL == slim_nil) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}
			if (len != 0) {
				result = SLIM_PGTHMBNLCACHE_E_INVAL_ITEM;
				break;
			}

			pix = TSpecList_Prepend(&iself->fItemList, slim_nil);
			if (pix == slim_pix_nil) {
				/* item.fURL is deleted at the end of this function */
				result = SLIM_E_NOMEM;
				break;
			}

			result = iTPageThumbnailCache_MarkDatBlock(iself, item.fDataOffset, item.fDataSize, slim_true);
			if (result != SLIM_E_OK) {
				TSpecList_Remove(&iself->fItemList, pix);
				/* item.fURL is deleted at end of this function */
				break;
			}

			key.fURL = item.fURL;
			THash_Find1(&iself->fHash, (slim_opaque)&key, &hash);
			THash_Insert1(&iself->fHash, (slim_opaque)pix, &item, hash);
			TSpecList_SetItem(&iself->fItemList, pix, &item);
			iself->fDatFileSize += SLIM_ROUNDUP(item.fDataSize, iself->fDevice.fBlockSize);

			/* reset item */
			item.fDataOffset = -1;
			item.fDataSize = -1;
			item.fURL = slim_nil;
			break;
		default:
			break;
		}

		if (result != SLIM_E_OK) {
			break;
		}
	}

	if (item.fURL != slim_nil) {
		TURLString_Delete(item.fURL);
	}

	return result;
}

static slim_int
iTPageThumbnailCache_ReadMapFooter(iTPageThumbnailCache *iself, TObjectDeserializer *inout_deserializer)
{
	void * ptr;
	slim_int result;
	slim_int len;
	slim_word tag;

	/* get or check information from MAP file, but we don't check order is corrected */
	for (;;) {
		result = TObjectDeserializer_ReadField(inout_deserializer, &tag, &len, &ptr);
		if (result != SLIM_E_OK) {
			return result;
		}
		if (tag == 0xFFFFFFFF) {
			break;
		}
		switch (tag) {
		case 0xFFFF0001:
			if (inout_deserializer->fMDType != SLIM_PGTHMBNLCACHE_MD_ALGO_NULL) {
				result = TObjectDeserializer_VerifyMD(inout_deserializer, ptr);
				if (result != SLIM_E_OK) {
					return result;
				}
			}
			break;
		default:
			/* do nothing */
			break;
		}
	}

	return SLIM_E_OK;
}

static slim_int
iTPageThumbnailCache_ReadMapFile(iTPageThumbnailCache *iself, TObjectDeserializer *inout_deserializer)
{
	slim_int result;

	SLIM_ASSERT(iself != slim_nil);

	result = iTPageThumbnailCache_ReadMapHeader(iself, inout_deserializer);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = iTPageThumbnailCache_ReadMapItem(iself, inout_deserializer);
	if (result != SLIM_E_OK) {
		return result;
	}

	return iTPageThumbnailCache_ReadMapFooter(iself, inout_deserializer);
}

/**
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_INVAL
 * @retval  SLIM_E_NOMEM
 * @retval  SLIM_E_GENERIC
 */
static slim_int
iTPageThumbnailCache_LoadMapFile(iTPageThumbnailCache *iself)
{
	slim_int result;
	slim_int total, len;
	slim_opaque desc;
	slim_vhandle hdl;
	slim_byte *buf;
	TObjectDeserializer deserializer;
	slim_pix pix;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(iself->fDevice.fOpenMapProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fCloseMapProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fClearProc != slim_nil);

	hdl = slim_nil;	/* for safety */

	result = (*iself->fDevice.fOpenMapProc)(iself->fDevice.fUserData,
		SLIM_STREAM_READ, &desc);
	if (result != SLIM_E_OK) {
		(*iself->fDevice.fClearProc)(iself->fDevice.fUserData);
		return SLIM_E_OK;	/* just ignore */
	}

	hdl = slim_vhandle_alloc(4096);
	if (hdl == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

	total = 0;
	for (;;) {
		buf = slim_vhandle_lock(hdl);
		result = (*iself->fDevice.fReadProc)(iself->fDevice.fUserData, desc, 4096, buf + total, &len);
		slim_vhandle_unlock(hdl);
		if (result != SLIM_E_OK) {
			if (result == SLIM_E_GENERIC) {
				goto end;
			}
			break;
		}
		total += len;
		if (slim_vhandle_size(hdl) < total + 4096) {
			if (!slim_vhandle_realloc(hdl, total + 4096)) {
				result = SLIM_E_NOMEM;
				break;
			}
		}
	}

	if (result != SLIM_E_EOF) {
		goto end;
	}

	if (total <= 0) {
		result = SLIM_E_GENERIC;
		goto end;
	}

	buf = slim_vhandle_lock(hdl);
	TObjectDeserializer_Initialize(&deserializer, buf, total);
	result = iTPageThumbnailCache_ReadMapFile(iself, &deserializer);
	TObjectDeserializer_Finalize(&deserializer);
	slim_vhandle_unlock(hdl);

	iself->fMapDataSize = total;

end:
	if (hdl != slim_nil) {
		slim_vhandle_free(hdl);
	}
	(*iself->fDevice.fCloseMapProc)(iself->fDevice.fUserData, desc);

	switch (result) {
	case SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE:
	case SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE:
	case SLIM_PGTHMBNLCACHE_E_INVAL_MD:
	case SLIM_PGTHMBNLCACHE_E_INVAL_ITEM:
	case SLIM_E_GENERIC:
		(*iself->fDevice.fClearProc)(iself->fDevice.fUserData);
		for (;;) {
			pix = TSpecList_Last(&iself->fItemList);
			if (pix == slim_pix_nil) {
				break;
			}
			iTPageThumbnailCache_RemoveItem(iself, pix);
		}

		/* for safety */
		buf = slim_vhandle_lock(iself->fBlockMap);
		slim_memset(buf, 0, iself->fBlockMapWords * sizeof(slim_word));
		slim_vhandle_unlock(iself->fBlockMap);
		slim_memset(&iself->fHashTable, 0, sizeof(slim_opaque) * SLIM_PGTHMBNL_HASHSIZE);

		/* we ignore error about Map File */
		result = SLIM_E_OK;
		break;
	default:
		break;
	}

	return result;
}

/**
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 *
 * 72 bytes
 * ---- tag ---- len ---- value
 * 00000000 00000000
 * 00000001 0000000C "pgthmbnl.map"
 * 00000002 00000004 1
 * 00000003 00000004 0
 * 00000004 00000004 SLIM_PGTHMBNLCACHE_MD_ALGO_XXX
 * 0000FFFF 00000000
 */
static slim_int
iTPageThumbnailCache_WriteMapHeader(iTPageThumbnailCache *iself, TObjectSerializer *inout_serializer)
{
	slim_int result;

	/* start */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0x00000000);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* signature */
	result = TObjectSerializer_WriteString(inout_serializer, 0x00000001, SLIM_T("pgthmbnl.map"), 12);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* major version */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00000002, 1);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* minor version */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00000003, 0);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* Message Digest */
	result = TObjectSerializer_WriteInt(inout_serializer, 0x00000004, inout_serializer->fMDType);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* end */
	return TObjectSerializer_WriteEmpty(inout_serializer, 0x0000FFFF);
}

/**
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 */
static slim_int
iTPageThumbnailCache_WriteMapBody(iTPageThumbnailCache *iself, TObjectSerializer *inout_serializer)
{
	slim_char *str;
	slim_pix pix;
	slim_int result, len, md_begin_len;
	TPageThumbnailCacheItem item;

	md_begin_len = inout_serializer->fCurLen;

	pix = TSpecList_First(&iself->fItemList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fItemList, pix, &item);
		SLIM_ASSERT(item.fDataOffset >= 0);
		SLIM_ASSERT(item.fDataSize > 0);
		SLIM_ASSERT(item.fURL != slim_nil);

		/* start */
		result = TObjectSerializer_WriteEmpty(inout_serializer, 0x00010000);
		if (result != SLIM_E_OK) {
			return result;
		}

		/* offset */
		result = TObjectSerializer_WriteInt(inout_serializer, 0x00010001, item.fDataOffset);
		if (result != SLIM_E_OK) {
			return result;
		}

		/* size */
		result = TObjectSerializer_WriteInt(inout_serializer, 0x00010002, item.fDataSize);
		if (result != SLIM_E_OK) {
			return result;
		}

		/* URL */
		str = TURLString_Lock(item.fURL);
		len = TURLString_Length(item.fURL);
		result = TObjectSerializer_WriteString(inout_serializer, 0x00010003, str, len);
		TURLString_Unlock(item.fURL);
		if (result != SLIM_E_OK) {
			return result;
		}

		/* end */
		result = TObjectSerializer_WriteEmpty(inout_serializer, 0x0001FFFF);
		if (result != SLIM_E_OK) {
			return result;
		}

		pix = TSpecList_Next(&iself->fItemList, pix);
	}

	inout_serializer->fDataToBeHashed = inout_serializer->fBuf + md_begin_len;
	inout_serializer->fDataLenToBeHashed = inout_serializer->fCurPtr - inout_serializer->fDataToBeHashed;

	return SLIM_E_OK;
}

/**
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 */
static slim_int
iTPageThumbnailCache_WriteMapFooter(iTPageThumbnailCache *iself, TObjectSerializer *inout_serializer)
{
	slim_int result;

	/* start */
	result = TObjectSerializer_WriteEmpty(inout_serializer, 0xFFFF0000);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* MD */
	result = TObjectSerializer_WriteMD(inout_serializer, 0xFFFF0001);
	if (result != SLIM_E_OK) {
		return result;
	}

	/* end */
	return TObjectSerializer_WriteEmpty(inout_serializer, 0xFFFFFFFF);
}

/**
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 */
static slim_int
iTPageThumbnailCache_SaveMapFile(iTPageThumbnailCache *iself)
{
	slim_int result;
	slim_int len, total;
	slim_opaque desc;
	TObjectSerializer serializer;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(iself->fDevice.fOpenMapProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fCloseMapProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fWriteProc != slim_nil);

	result = TObjectSerializer_Initialize(&serializer);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = iTPageThumbnailCache_WriteMapHeader(iself, &serializer);
	if (result != SLIM_E_OK) {
		goto end;
	}

	result = iTPageThumbnailCache_WriteMapBody(iself, &serializer);
	if (result != SLIM_E_OK) {
		goto end;
	}

	result = iTPageThumbnailCache_WriteMapFooter(iself, &serializer);
	if (result != SLIM_E_OK) {
		goto end;
	}

	result = (*iself->fDevice.fOpenMapProc)(iself->fDevice.fUserData,
		SLIM_STREAM_WRITE | SLIM_STREAM_CREATE, &desc);
	if (result != SLIM_E_OK) {
		goto end;
	}

	total = 0;
	while (total < serializer.fCurLen) {
		result = (*iself->fDevice.fWriteProc)(iself->fDevice.fUserData, desc,
			serializer.fCurLen - total, serializer.fBuf + total, &len);
		if (result != SLIM_E_OK) {
			break;
		}
		total += len;
		SLIM_ASSERT(total <= serializer.fCurLen);
	}

	(*iself->fDevice.fCloseMapProc)(iself->fDevice.fUserData, desc);

end:
	TObjectSerializer_Finalize(&serializer);

	return result;
}

static slim_int
iTPageThumbnailCache_ReadPageThumbnail(iTPageThumbnailCache *iself, slim_int in_flag,
	TPageThumbnailCacheItem *in_item, TPageThumbnail *out_thumbnail)
{
	slim_bool need_decode;
	slim_byte *buf;
	slim_int len, total;
	slim_int result;
	slim_opaque desc;
	TObjectDeserializer deserializer;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(iself->fDevice.fOpenDatProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fCloseDatProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fSeekProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fReadProc != slim_nil);
	SLIM_ASSERT(in_item != slim_nil);
	SLIM_ASSERT(in_item->fDataOffset >= 0);
	SLIM_ASSERT(in_item->fDataSize > 0);
	SLIM_ASSERT(out_thumbnail != slim_nil);

	buf = slim_nil;

	result = (*iself->fDevice.fOpenDatProc)(iself->fDevice.fUserData, SLIM_STREAM_READ, &desc);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = (*iself->fDevice.fSeekProc)(iself->fDevice.fUserData, desc, in_item->fDataOffset,
		SLIM_SEEK_SET, slim_nil);
	if (result != SLIM_E_OK) {
		goto end;
	}

	buf = slim_memory_alloc(in_item->fDataSize);
	if (buf == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

	total = 0;
	while (total < in_item->fDataSize) {
		result = (*iself->fDevice.fReadProc)(iself->fDevice.fUserData, desc,
			in_item->fDataSize - total, buf + total, &len);
		total += len;
		if (result != SLIM_E_OK) {
			break;
		}
	}
	if (total != in_item->fDataSize) {
		SLIM_ASSERT(total < in_item->fDataSize);
		result = SLIM_E_GENERIC;
		goto end;
	}

	if ((in_flag & SLIM_PGTHMBNLCACHE_FLAG_ENCODED_IMAGE) != 0) {
		need_decode = slim_false;
	} else {
		need_decode = slim_true;
	}

	TObjectDeserializer_Initialize(&deserializer, buf, total);
	result = TPageThumbnail_Deserialize(out_thumbnail, need_decode, &deserializer);
	TObjectDeserializer_Finalize(&deserializer);

end:
	if (buf != slim_nil) {
		slim_memory_free(buf);
	}
	(*iself->fDevice.fCloseDatProc)(iself->fDevice.fUserData, desc);

	return result;
}

static slim_int
iTPageThumbnailCache_WritePageThumbnail(iTPageThumbnailCache *iself,
	TPageThumbnailCacheItem *in_item, slim_byte *in_buf, slim_int in_len)
{
	slim_int len, total;
	slim_int result;
	slim_opaque desc;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(iself->fDevice.fOpenDatProc != slim_nil);
	SLIM_ASSERT(iself->fDevice.fCloseDatProc != slim_nil);
	SLIM_ASSERT(in_item != slim_nil);
	SLIM_ASSERT(in_item->fDataOffset >= 0);
	SLIM_ASSERT(in_item->fDataSize > 0);
	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(in_len >= in_item->fDataSize);

	result = (*iself->fDevice.fOpenDatProc)(iself->fDevice.fUserData,
		SLIM_STREAM_WRITE | SLIM_STREAM_CREATE, &desc);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = (*iself->fDevice.fSeekProc)(iself->fDevice.fUserData, desc, in_item->fDataOffset,
		SLIM_SEEK_SET, slim_nil);
	if (result != SLIM_E_OK) {
		goto end;
	}

	total = 0;
	while (total < in_len) {
		result = (*iself->fDevice.fWriteProc)(iself->fDevice.fUserData, desc,
			in_len - total, in_buf + total, &len);
		total += len;
		if (result != SLIM_E_OK) {
			break;
		}
	}
	if (total != in_len) {
		SLIM_ASSERT(total < in_len);
		result = SLIM_E_GENERIC;
		goto end;
	}

	SLIM_ASSERT(result == SLIM_E_OK);
	result = SLIM_E_OK;	/* for safety */

end:
	(*iself->fDevice.fCloseDatProc)(iself->fDevice.fUserData, desc);

	return result;
}

/**
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 * @retval  SLIM_E_NOTSUPPORTED
 */
static slim_int
iTPageThumbnailCache_FindFreeDatBlock(iTPageThumbnailCache *iself, slim_int in_size, slim_int *out_offset)
{
	slim_bool ok;
	slim_int i, j;
	slim_int blocks, found_blocks;
	slim_int start_word_index, start_bit_offset;
	slim_word *block_map, mask;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(iself->fDevice.fBlockSize > 0);
	SLIM_ASSERT(iself->fBlockMap != slim_nil);
	SLIM_ASSERT(iself->fBlockMapWords > 0);
	SLIM_ASSERT(in_size > 0);
	SLIM_ASSERT(out_offset != slim_nil);

	*out_offset = -1;

	blocks = SLIM_HOWMANY(in_size, iself->fDevice.fBlockSize);
	SLIM_ASSERT(blocks > 0);

	found_blocks = 0;
	start_word_index = -1;
	start_bit_offset = -1;

	block_map = slim_vhandle_locate(iself->fBlockMap);
	for (i = 0; i < iself->fBlockMapWords; i++) {
		if (block_map[i] == SLIM_PGTHMBNL_WORD_ALL_BITS) {
			found_blocks = 0;
			start_word_index = -1;
			start_bit_offset = -1;
			continue;
		}

		for (j = 0, mask = 1; j < SLIM_PGTHMBNL_WORD_BITS; j++, mask <<= 1) {
			if ((block_map[i] & mask) == 0) {
				found_blocks++;
				if (start_word_index < 0) {
					SLIM_ASSERT(start_bit_offset < 0);
					start_word_index = i;
					start_bit_offset = j;
				}
				if (found_blocks == blocks) {
					break;
				}
			} else {
				found_blocks = 0;
				start_word_index = -1;
				start_bit_offset = -1;
			}
			SLIM_ASSERT(found_blocks < blocks);
		}

		if (found_blocks == blocks) {
			break;
		}
	}
	slim_vhandle_unlocate(iself->fBlockMap);

	if (i == iself->fBlockMapWords) {
		/* need to allocate more blocks */
		slim_int alloc_words;
		alloc_words = SLIM_HOWMANY(blocks - found_blocks, SLIM_PGTHMBNL_WORD_BITS);
		alloc_words = SLIM_ROUNDUP(alloc_words, SLIM_PGTHMBNL_BMAP_WORDS);
		ok = slim_vhandle_realloc(iself->fBlockMap,
			(iself->fBlockMapWords + alloc_words) * sizeof(slim_word));
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		iself->fBlockMapWords += alloc_words;

		block_map = slim_vhandle_lock(iself->fBlockMap);
		slim_memset(&block_map[i], 0, alloc_words * sizeof(slim_word));
		slim_vhandle_unlock(iself->fBlockMap);
	}

	*out_offset =
		(start_word_index * SLIM_PGTHMBNL_WORD_BITS + start_bit_offset) * iself->fDevice.fBlockSize;

	SLIM_ASSERT(*out_offset >= 0);

	return iTPageThumbnailCache_MarkDatBlock(iself, *out_offset, in_size, slim_true);	/* never fail */
}

static slim_int
iTPageThumbnailCache_PrependNewItem(iTPageThumbnailCache *iself, slim_int in_flag,
	TURLString in_url, TPageThumbnail *in_thumbnail, slim_int in_hash)
{
	slim_pix pix;
	slim_int result, size, required_size;
	slim_int map_data_size, map_file_size, minimum_map_size;
	slim_bool only_one;
	TPageThumbnailCacheItem item;
	TObjectSerializer serializer;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_url != slim_nil);
	SLIM_ASSERT(in_thumbnail != slim_nil);

	only_one = slim_false;

	result = TObjectSerializer_Initialize(&serializer);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TPageThumbnail_Serialize(in_thumbnail, &serializer);
	if (result != SLIM_E_OK) {
		goto end;
	}

	item.fURL = in_url;
	item.fDataSize = serializer.fCurLen;
	SLIM_ASSERT(item.fDataSize > 0);

	/*
	 * @remarks  To access data in dat file with block size unit, we have to round-up thumbnail data
	 *           size with device block size because we can not access data beyond the file size by
	 *           slimFileSeekPeer().
	 */
	size = SLIM_ROUNDUP(item.fDataSize, iself->fDevice.fBlockSize);
	result = TObjectSerializer_FillPaddingBySize(&serializer, size);
	if (result != SLIM_E_OK) {
		goto end;
	}

	/* calculates minimum amounts of MAP file size */
	minimum_map_size = iTPageThumbnailCache_CalcMapHeaderSize(iself) 
		+ iTPageThumbnailCache_CalcMapItemSize(iself, in_url) 
		+ iTPageThumbnailCache_CalcMapFooterSize(iself, &serializer);
	map_file_size = SLIM_ROUNDUP(minimum_map_size, iself->fDevice.fBlockSize);
	if ((size + map_file_size) > iself->fDevice.fCapacity) {
		result = SLIM_PGTHMBNLCACHE_E_NOSPACE;
		goto end;
	}

	for (;;) {
		map_data_size = iself->fMapDataSize + iTPageThumbnailCache_CalcMapItemSize(iself, in_url);
		map_file_size = SLIM_ROUNDUP(map_data_size, iself->fDevice.fBlockSize);
		required_size = map_file_size 
			+ iself->fDatFileSize 
			+ size;
		pix = TSpecList_Last(&iself->fItemList);
		if (pix == slim_pix_nil) {
			SLIM_ASSERT(required_size <= iself->fDevice.fCapacity);
			only_one = slim_true;
			break;
		}
		if (required_size <= iself->fDevice.fCapacity) {
			break;
		}
		iTPageThumbnailCache_RemoveItem(iself, pix);
	}

	result = iTPageThumbnailCache_FindFreeDatBlock(iself, size, &item.fDataOffset);
	if (result == SLIM_E_NOTSUPPORTED) {
		result = SLIM_PGTHMBNLCACHE_E_NOSPACE;
		goto end;
	}
	if (item.fDataOffset < 0) {
		SLIM_ASSERT(item.fDataOffset == -1);
		result = SLIM_PGTHMBNLCACHE_E_NOSPACE;
		goto end;
	}

	pix = TSpecList_Prepend(&iself->fItemList, slim_nil);
	if (pix == slim_pix_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}
	iself->fDatFileSize += size;
	if (only_one) {
		iself->fMapDataSize = minimum_map_size;
	} else {
		iself->fMapDataSize = map_data_size;
	}

	result = iTPageThumbnailCache_WritePageThumbnail(iself, &item, serializer.fBuf, size);
	if (result != SLIM_E_OK) {
		TSpecList_Remove(&iself->fItemList, pix);
		iTPageThumbnailCache_MarkDatBlock(iself, item.fDataOffset, item.fDataSize, slim_false);
		goto end;
	}

	THash_Insert1(&iself->fHash, (slim_opaque)pix, &item, in_hash);
	TSpecList_SetItem(&iself->fItemList, pix, &item);

end:
	TObjectSerializer_Finalize(&serializer);

	return result;
}

static slim_int
TPageThumbnailCache_PrependNewItem(TPageThumbnailCache self, slim_int in_flag,
	TPageThumbnailCacheKey *in_key, TPageThumbnail *in_thumbnail, slim_int in_hash)
{
	slim_int result;
	TURLString url;
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key->fURL != slim_nil);
	SLIM_ASSERT(in_thumbnail != slim_nil);
	SLIM_ASSERT(in_thumbnail->fImage != slim_nil);

	url = URLString_NewUS(in_key->fURL);
	if (url == slim_nil) {
		return SLIM_E_NOMEM;
	}

	iself = TPageThumbnailCache_Lock(self);
	result = iTPageThumbnailCache_PrependNewItem(iself, in_flag, url, in_thumbnail, in_hash);
	TPageThumbnailCache_Unlock(self);
	if (result != SLIM_E_OK) {
		TURLString_Delete(url);
	}

	return result;
}

static slim_int
TPageThumbnailCache_UpdateItem(TPageThumbnailCache self, slim_int in_flag, slim_pix in_pix,
	TPageThumbnailCacheKey *in_key, TPageThumbnail *in_thumbnail, slim_int in_hash)
{
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key->fURL != slim_nil);
	SLIM_ASSERT(in_thumbnail != slim_nil);
	SLIM_ASSERT(in_thumbnail->fImage != slim_nil);

	iself = TPageThumbnailCache_Lock(self);
	iTPageThumbnailCache_RemoveItem(iself, in_pix);
	TPageThumbnailCache_Unlock(self);

	return TPageThumbnailCache_PrependNewItem(self, in_flag, in_key, in_thumbnail, in_hash);
}

TPageThumbnailCache
PageThumbnailCache_New(void)
{
	slim_bool ok;
	slim_handle obj;
	iTPageThumbnailCache *iobj;

	obj = slim_handle_zeroalloc(sizeof(iTPageThumbnailCache));
	if (obj == slim_nil) {
		return slim_nil;
	}

	iobj = (iTPageThumbnailCache *)slim_handle_lock(obj);

	iobj->fBlockMap = slim_vhandle_zeroalloc(SLIM_PGTHMBNL_BMAP_WORDS * sizeof(slim_word));
	if (iobj->fBlockMap == slim_nil) {
		goto error_exit;
	}
	iobj->fBlockMapWords = SLIM_PGTHMBNL_BMAP_WORDS;

	ok = TSpecList_Initialize(&iobj->fItemList, sizeof(TPageThumbnailCacheItem));
	if (!ok) {
		goto error_exit;
	}

	THash_Initialize(&iobj->fHash, SLIM_PGTHMBNL_HASHSIZE,
		SLIM_OFFSETOF(TPageThumbnailCacheItem, fHashNext), (slim_opaque)obj,
		slim_nil, PageThumbnailCache_GetHashKey, PageThumbnailCache_ItemHash,
		PageThumbnailCache_ExtHash, PageThumbnailCache_HashEqual, PageThumbnailCache_HashLock,
		PageThumbnailCache_HashUnlock, &iobj->fHashTable[0]);
	DiskCacheDevice_SetNullDevice(&iobj->fDevice);

	slim_handle_unlock(obj);

	return (TPageThumbnailCache)obj;

error_exit:
	if (iobj->fBlockMap != slim_nil) {
		slim_vhandle_free(iobj->fBlockMap);
	}
	slim_handle_unlock(obj);
	slim_handle_free(obj);

	return slim_nil;
}

void
TPageThumbnailCache_Delete(TPageThumbnailCache self)
{
	iTPageThumbnailCache *iself;
	slim_int result;

	SLIM_ASSERT(self != slim_nil);

	iself = TPageThumbnailCache_Lock(self);
	/* maintain consistency of MAP file with DAT file */
	if (iself->fIsInconsistent) {
		result = iTPageThumbnailCache_SaveMapFile(iself);
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(iself->fDevice.fClearProc != slim_nil);
			(*iself->fDevice.fClearProc)(iself->fDevice.fUserData);
		}
	}
	SLIM_ASSERT(iself->fDevice.fNotifyDetachProc != slim_nil);
	(*iself->fDevice.fNotifyDetachProc)(iself->fDevice.fUserData);
	THash_Finalize(&iself->fHash);
	PageThumbnailCache_MakeEmptyItemList(&iself->fItemList);
	TSpecList_Finalize(&iself->fItemList);
	slim_vhandle_free(iself->fBlockMap);
	TPageThumbnailCache_Unlock(self);

	slim_handle_free((slim_handle)self);
}

slim_int
TPageThumbnailCache_SetDevice(TPageThumbnailCache self, TDiskCacheDevice *in_device)
{
	slim_int result;
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_device != slim_nil);

	if (in_device->fBlockSize <= 0 ||
		in_device->fCapacity <= 0 ||
		in_device->fOpenMapProc == slim_nil ||
		in_device->fCloseMapProc == slim_nil ||
		in_device->fOpenDatProc == slim_nil ||
		in_device->fCloseDatProc == slim_nil ||
		in_device->fSeekProc == slim_nil ||
		in_device->fReadProc == slim_nil ||
		in_device->fWriteProc == slim_nil ||
		in_device->fClearProc == slim_nil ||
		in_device->fNotifyAttachProc == slim_nil ||
		in_device->fNotifyDetachProc == slim_nil) {
		return SLIM_E_INVAL;
	}

	iself = TPageThumbnailCache_Lock(self);
	PageThumbnailCache_MakeEmptyItemList(&iself->fItemList);
	SLIM_ASSERT(iself->fDevice.fNotifyDetachProc != slim_nil);
	(*iself->fDevice.fNotifyDetachProc)(iself->fDevice.fUserData);
	slim_memcpy(&iself->fDevice, in_device, sizeof(TDiskCacheDevice));
	(*iself->fDevice.fNotifyAttachProc)(iself->fDevice.fUserData);
	result = iTPageThumbnailCache_LoadMapFile(iself);
	TPageThumbnailCache_Unlock(self);

	return result;
}

slim_int
TPageThumbnailCache_SetSLIMFileDevice(TPageThumbnailCache self, slim_char *in_dir_name,
	slim_int in_block_size, slim_int in_capacity)
{
	slim_int result;
	TDiskCacheDevice device;

	SLIM_ASSERT(self != slim_nil);

	if (in_dir_name == slim_nil || in_block_size <= 0 || in_capacity <= 0) {
		return SLIM_E_INVAL;
	}

	result = SLIMFileDevice_CreateObject(in_dir_name, in_block_size, in_capacity, &device);
	if (result == SLIM_E_OK) {
		result = TPageThumbnailCache_SetDevice(self, &device);
		SLIM_ASSERT(result == SLIM_E_OK);
	}

	return result;
}

slim_int
TPageThumbnailCache_Prepend(TPageThumbnailCache self, slim_int in_flag,
	TPageThumbnailCacheKey *in_key, TPageThumbnail *in_thumbnail)
{
	slim_pix pix;
	slim_int hash;
	slim_int result;
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);

	if (in_key == slim_nil || in_key->fURL == slim_nil ||
		in_thumbnail == slim_nil || in_thumbnail->fImage == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	pix = TPageThumbnailCache_FindItem(self, in_key, &hash);
	if (pix == slim_pix_nil) {
		result = TPageThumbnailCache_PrependNewItem(self, in_flag, in_key, in_thumbnail, hash);
	} else {
		result = TPageThumbnailCache_UpdateItem(self, in_flag, pix, in_key, in_thumbnail, hash);
	}

	if (result == SLIM_E_OK) {
		iself = TPageThumbnailCache_Lock(self);
		result = iTPageThumbnailCache_SaveMapFile(iself);
		if (result != SLIM_E_OK) {
			iself->fIsInconsistent = slim_true;
		} else {
			if (iself->fIsInconsistent) {
				iself->fIsInconsistent = slim_false;
			}
		}
		TPageThumbnailCache_Unlock(self);
	}

	return result;
}

slim_int
TPageThumbnailCache_Lookup(TPageThumbnailCache self, slim_int in_flag,
	TPageThumbnailCacheKey *in_key, TPageThumbnail *out_thumbnail)
{
	slim_pix pix;
	slim_int result;
	iTPageThumbnailCache *iself;
	TPageThumbnailCacheItem item;

	SLIM_ASSERT(self != slim_nil);

	if (in_key == slim_nil || in_key->fURL == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	pix = TPageThumbnailCache_FindItem(self, in_key, slim_nil);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}

	if (out_thumbnail != slim_nil) {
		iself = TPageThumbnailCache_Lock(self);
		TSpecList_GetItem(&iself->fItemList, pix, &item);
		result = iTPageThumbnailCache_ReadPageThumbnail(iself, in_flag, &item, out_thumbnail);
		switch (result) {
		case SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE:
		case SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE:
		case SLIM_PGTHMBNLCACHE_E_INVAL_MD:
		case SLIM_PGTHMBNLCACHE_E_INVAL_IMG_FORMAT:
			iTPageThumbnailCache_RemoveItem(iself, pix);
			break;
		default:
			break;
		}
		TPageThumbnailCache_Unlock(self);
		if (result != SLIM_E_OK) {
			return result;
		}
	}

	if ((in_flag & SLIM_PGTHMBNLCACHE_FLAG_UPDATE_LRU) == SLIM_PGTHMBNLCACHE_FLAG_UPDATE_LRU) {
		iself = TPageThumbnailCache_Lock(self);
		TSpecList_ChainFirst(&iself->fItemList, pix);
		result = iTPageThumbnailCache_SaveMapFile(iself);
		if (result != SLIM_E_OK) {
			iself->fIsInconsistent = slim_true;
		} else {
			if (iself->fIsInconsistent) {
				iself->fIsInconsistent = slim_false;
			}
		}
		TPageThumbnailCache_Unlock(self);

		/* just ignore error about file */
		if (result == SLIM_E_NOMEM) {
			return result;
		}
	}

	return SLIM_E_OK;
}

slim_int
TPageThumbnailCache_Remove(TPageThumbnailCache self, TPageThumbnailCacheKey *in_key)
{
	slim_pix pix;
	slim_int result;
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);

	if (in_key == slim_nil || in_key->fURL == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	pix = TPageThumbnailCache_FindItem(self, in_key, slim_nil);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}

	iself = TPageThumbnailCache_Lock(self);
	iTPageThumbnailCache_RemoveItem(iself, pix);
	result = iTPageThumbnailCache_SaveMapFile(iself);
	if (result != SLIM_E_OK) {
		iself->fIsInconsistent = slim_true;
	} else {
		if (iself->fIsInconsistent) {
			iself->fIsInconsistent = slim_false;
		}
	}
	TPageThumbnailCache_Unlock(self);

	/* just ignore error about file */
	if (result == SLIM_E_NOMEM) {
		return result;
	}

	return SLIM_E_OK;
}

void
TPageThumbnailCache_MakeEmpty(TPageThumbnailCache self)
{
	iTPageThumbnailCache *iself;

	SLIM_ASSERT(self != slim_nil);

	iself = TPageThumbnailCache_Lock(self);
	SLIM_ASSERT(iself->fDevice.fClearProc != slim_nil);
	(*iself->fDevice.fClearProc)(iself->fDevice.fUserData);
	TPageThumbnailCache_Unlock(self);
}


/* Browser Extensions */

slim_int
TBrowser_Ex_CreatePageThumbnail(TBrowser *self, TBrowserWindow *in_window, TRect *in_rect,
	slim_int in_width, slim_int in_height, TAWSDrawContext in_dc, TPageThumbnail *out_thumbnail)
{
	slim_bool ok;
	slim_int result;
	TPageThumbnailCreator creator;
	TWWWPixelMap pixmap;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_rect != slim_nil);
	SLIM_ASSERT(in_rect->fWidth > 0);
	SLIM_ASSERT(in_rect->fHeight > 0);
	SLIM_ASSERT(in_width > 0);
	SLIM_ASSERT(in_height > 0);
	SLIM_ASSERT(out_thumbnail != slim_nil);

	ok = TPageThumbnailCreator_Initialize(&creator, self);
	SLIM_ASSERT(ok);	/* never fail */
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	result = TPageThumbnailCreator_CreatePixelMap(&creator, in_window, in_rect, in_width, in_height, in_dc, &pixmap);
	TPageThumbnailCreator_Finalize(&creator);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TPageThumbnail_AppendFirstFrame(out_thumbnail, &pixmap);
	TWWWPixelMap_Finalize(&pixmap);

	return result;
}


/* Page Thumbnail Info */

#define TPageThumbnailInfo_Clear(self)	(slim_memset((self), 0, sizeof(TPageThumbnailInfo)))


/* Page Thumbnail Maker Task */

void
TPageThumbnailMakerTask_Initialize(TPageThumbnailMakerTask *self)
{
	self->fInvokeAt = SLIM_PGTHMBNLMAKER_AT_DOCDONE;
	self->fGetInfoProc = slim_nil;
	self->fGetInfoUserData = (slim_opaque)0;
	self->fPrependFlag = SLIM_FLAG_NONE;
	self->fCache = slim_nil;
}

void
TPageThumbnailMakerTask_Finalize(TPageThumbnailMakerTask *self)
{
}


/* Page Thumbnail Maker */

#define SLIM_PGTHMBNLMAKER_MAX_TASKS	4

struct iTPageThumbnailMaker_ {
	TPageThumbnailMakerTask fTaskList[SLIM_PGTHMBNLMAKER_MAX_TASKS];
	TAWSPane_GetPageThumbnailDrawContextProc fGetPageThumbnailDrawContextProc;
	TAWSPane_ReleasePageThumbnailDrawContextProc fReleasePageThumbnailDrawContextProc;
};
typedef struct iTPageThumbnailMaker_ iTPageThumbnailMaker;

#define TPageThumbnailMaker_Lock(self)		((iTPageThumbnailMaker *)slim_handle_lock((slim_handle)(self)))
#define TPageThumbnailMaker_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TPageThumbnailMaker_Locate(self)	((iTPageThumbnailMaker *)slim_handle_locate((slim_handle)(self)))
#define TPageThumbnailMaker_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

TPageThumbnailMaker
PageThumbnailMaker_New(void)
{
	slim_handle obj;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	iTPageThumbnailMaker *iobj;
#endif

	obj = slim_handle_zeroalloc(sizeof(iTPageThumbnailMaker));
	if (obj == slim_nil) {
		return slim_nil;
	}

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	iobj = (iTPageThumbnailMaker *)slim_handle_lock(obj);
#else
	slim_handle_lock(obj);
#endif
	slim_handle_unlock(obj);

	return (TPageThumbnailMaker)obj;
}

void
TPageThumbnailMaker_Delete(TPageThumbnailMaker self)
{
	SLIM_ASSERT(self != slim_nil);

	slim_handle_free((slim_handle)self);
}

static slim_int
iTPageThumbnailMaker_FindFreeTask(iTPageThumbnailMaker *iself)
{
	slim_int i;

	for (i = 0; i < SLIM_PGTHMBNLMAKER_MAX_TASKS; i++) {
		if (iself->fTaskList[i].fCache == slim_nil) {
			return i;
		}
	}

	return -1;
}

static slim_int
PageThumbnail_GetDefaultInfo(slim_opaque in_user_data, slim_opaque in_task_id,
	TBrowserWindow *in_window, TPageThumbnailInfo *out_info)
{
	TBrowserPane *root_pane;
	TPageLayout *layout;

	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(out_info != slim_nil);

	root_pane = TBrowserWindow_RootPane(in_window);
	SLIM_ASSERT(root_pane != slim_nil);

	layout = &root_pane->fPageLayout;

	out_info->fWidth = TPageLayout_ContentWidth(layout);
	out_info->fHeight = TPageLayout_ContentHeight(layout);
	out_info->fWholeImage = slim_false;
	TRect_SetXYWH(&out_info->fRect, 0, 0, out_info->fWidth, out_info->fHeight);

	return SLIM_E_OK;
}

slim_int
TPageThumbnailMaker_AddTask(TPageThumbnailMaker self, TPageThumbnailMakerTask *in_task,
	slim_opaque *out_id)
{
	slim_int id;
	slim_int result;
	iTPageThumbnailMaker *iself;
	TPageThumbnailMakerTask *task;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_task != slim_nil);

	/* Following condition depends on value of SLIM_PGTHMBNLMAKER_AT_XXX. */
	if (in_task->fInvokeAt < SLIM_PGTHMBNLMAKER_AT_DOCDONE ||
		in_task->fInvokeAt >= SLIM_PGTHMBNLMAKER_ATS) {
		return SLIM_E_INVAL;
	}

	iself = TPageThumbnailMaker_Lock(self);
	id = iTPageThumbnailMaker_FindFreeTask(iself);
	if (id >= 0) {
		task = &iself->fTaskList[id];
		slim_memcpy(task, in_task, sizeof(TPageThumbnailMakerTask));
		if (task->fGetInfoProc == slim_nil) {
			/* using default proc */
			task->fGetInfoProc = PageThumbnail_GetDefaultInfo;
			task->fGetInfoUserData = (slim_opaque)0;
		}
		result = SLIM_E_OK;
	} else {
		result = SLIM_E_NOTFOUND;
	}
	TPageThumbnailMaker_Unlock(self);

	if (out_id != slim_nil) {
		*out_id = (slim_opaque)id;
	}

	return result;
}

void
TPageThumbnailMaker_SetGetInfoProc(TPageThumbnailMaker self, PageThumbnailGetInfoProc in_proc, slim_opaque in_user_data, slim_opaque in_id)
{
	iTPageThumbnailMaker *iself;
	TPageThumbnailMakerTask *task;

	iself = TPageThumbnailMaker_Lock(self);
	task = &iself->fTaskList[(slim_int)in_id];
	task->fGetInfoProc = in_proc;
	task->fGetInfoUserData = in_user_data;

	TPageThumbnailMaker_Unlock(self);
}

slim_int
TPageThumbnailMaker_RemoveTask(TPageThumbnailMaker self, slim_opaque in_id)
{
	slim_int i;
	iTPageThumbnailMaker *iself;

	SLIM_ASSERT(self != slim_nil);

	i = (slim_int)in_id;
	if (i < 0 || i >= SLIM_PGTHMBNLMAKER_MAX_TASKS) {
		return SLIM_E_NOTFOUND;
	}

	iself = TPageThumbnailMaker_Locate(self);
	iself->fTaskList[i].fCache = slim_nil;
	TPageThumbnailMaker_Unlocate(self);

	return SLIM_E_OK;
}

#if 0
slim_int
TPageThumbnailMaker_Progress(TPageThumbnailMaker self)
{
	SLIM_ASSERT(self != slim_nil);

	return SLIM_E_GENERIC;
}
#endif

static slim_int
iTPageThumbnailMaker_InvokeTask(iTPageThumbnailMaker *iself, slim_opaque in_task_id,
	TPageThumbnailMakerTask *in_task, TBrowserWindow *in_window)
{
	slim_int result;
	TBrowser *browser;
	TWWWImageClass *image_class;
	TBrowserPane *root_pane;
	TPageThumbnail thumbnail;
	TPageThumbnailCacheKey key;
	TPageThumbnailInfo info;
	TURLSchemeInfoClass *scheme_info;
	TAWSDrawContext dc;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_task != slim_nil);
	SLIM_ASSERT(in_task->fGetInfoProc != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);

	root_pane = TBrowserWindow_RootPane(in_window);
	SLIM_ASSERT(root_pane != slim_nil);

	/**
	 * @note  Don't use TBrowser_PaneMakeURLReadableString() instead of TBrowserPane_URL().
	 *        URLs added to visit/history are got by TBrowserPane_URL().
	 */
	key.fURL = TBrowserPane_URL(root_pane);
	if (key.fURL == slim_nil) {
		return SLIM_E_GENERIC;
	}

	browser = TBrowserWindow_Browser(in_window);
	scheme_info = TBrowser_URLSchemeInfoClass(browser);
	result = URLSchemeInfo_URLSchemeID(scheme_info, key.fURL);
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	if (	(result != SLIM_URL_SCHEME_HTTP) 
		&&	(result != SLIM_URL_SCHEME_HTTPS)
		&&	(result != SLIM_URL_SCHEME_FILEP)
		&&	(result != SLIM_URL_SCHEME_DVB)
		) {
#else
	if (result != SLIM_URL_SCHEME_HTTP && result != SLIM_URL_SCHEME_HTTPS && result != SLIM_URL_SCHEME_FILEP) {
#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/
		return SLIM_E_NOTSUPPORTED;
	}

	if ((iself->fGetPageThumbnailDrawContextProc == slim_nil) || (iself->fReleasePageThumbnailDrawContextProc == slim_nil)) {
		return SLIM_E_GENERIC;
	}

	image_class = &browser->fPageDepotClass.fWWWImageClass;
	if (!TPageThumbnail_Initialize(&thumbnail, image_class)) {
		return SLIM_E_NOMEM;
	}

	TPageThumbnailInfo_Clear(&info);
	result = (*in_task->fGetInfoProc)(in_task->fGetInfoUserData, in_task_id, in_window, &info);
	if (result != SLIM_E_OK) {
		goto end;
	}

	dc = (*iself->fGetPageThumbnailDrawContextProc)(TBrowserPane_AWSPane(root_pane), slim_nil);
	result = TBrowser_Ex_CreatePageThumbnail(browser, in_window, &info.fRect, info.fWidth, info.fHeight, dc, &thumbnail);
	(*iself->fReleasePageThumbnailDrawContextProc)(TBrowserPane_AWSPane(root_pane), dc);
	if (result != SLIM_E_OK) {
		goto end;
	}

	result = TPageThumbnailCache_Prepend(in_task->fCache, SLIM_FLAG_NONE, &key, &thumbnail);

end:
	TPageThumbnail_Finalize(&thumbnail);

	return result;
}

slim_int
TPageThumbnailMaker_NotifyEvent(TPageThumbnailMaker self, slim_int in_at, TBrowserWindow *in_window)
{
	slim_int i;
	iTPageThumbnailMaker *iself;
	TPageThumbnailMakerTask *task;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_at >= SLIM_PGTHMBNLMAKER_AT_DOCDONE);
	SLIM_ASSERT(in_at < SLIM_PGTHMBNLMAKER_ATS);
	SLIM_ASSERT(in_window != slim_nil);

	iself = TPageThumbnailMaker_Lock(self);

	for (i = 0; i < SLIM_PGTHMBNLMAKER_MAX_TASKS; i++) {
		task = &iself->fTaskList[i];
		if (task->fCache != slim_nil) {
			if (task->fInvokeAt == in_at) {
				/* we just ignore error */
				(void)iTPageThumbnailMaker_InvokeTask(iself, (slim_opaque)i, task, in_window);
			}
		}
	}

	TPageThumbnailMaker_Unlock(self);

	return SLIM_E_OK;
}

void
TPageThumbnailMaker_SetCallback(TPageThumbnailMaker self, TAWSPane_GetPageThumbnailDrawContextProc in_get_proc, TAWSPane_ReleasePageThumbnailDrawContextProc in_release_proc)
{
	iTPageThumbnailMaker *iself;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_get_proc != slim_nil);
	SLIM_ASSERT(in_release_proc != slim_nil);

	iself = TPageThumbnailMaker_Lock(self);
	iself->fGetPageThumbnailDrawContextProc = in_get_proc;
	iself->fReleasePageThumbnailDrawContextProc = in_release_proc;
	TPageThumbnailMaker_Unlock(self);
}

/* Unit Test */

#ifdef SLIM_CONFIG_PGTHMBNL_DEBUG

static void
TPageThumbnail_TEST(void)
{
	TPageThumbnail thumbnail;

	TPageThumbnail_Initialize(&thumbnail, slim_nil);
	TPageThumbnail_Finalize(&thumbnail);
}

/* valid empty map file */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile01[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04,
	0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile02[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* invalid empty map file, signature is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile03[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "hogehoge.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x68, 0x6f, 0x67, 0x65, 0x68, 0x6f, 0x67, 0x65,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04,
	0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* invalid empty map file, MD type is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile04[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - invalid */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x02,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04,
	0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* invalid empty map file, MD type is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile05[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - invalid */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0xFF, 0xFF, 0xFF, 0xFF,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04,
	0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* invalid map file containing one item, item - start is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile06[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start invalid */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, item - offset is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile07[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 invalid*/
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, item - offset is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile08[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int -1 invalid */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0xFF, 0xFF, 0xFF, 0xFF,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, item - size is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile09[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 invalid */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x03,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, item - size is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile10[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0 invalid */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, item - URL is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile11[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" invalid */
	0x00, 0x01, 0x00, 0x03, 0xFF, 0xFF, 0xFF, 0xFF,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, item - end is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile12[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "http://norbert.access.co.jp/" */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end invalid */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x03,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

/* valid map file containing one item, MD5 is invalid */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_TEST_MapFile13[] ={
	/* header - start */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* header - signature - "pgthmbnl.map" */
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c,
	0x70, 0x67, 0x74, 0x68, 0x6d, 0x62, 0x6e, 0x6c,
	0x2e, 0x6d, 0x61, 0x70,
	/* header - major version - int 1 */
	0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - minor version - int 0 */
	0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* header - message digest type - md5 */
	0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x01,
	/* header - end */
	0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* item - start */
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* item - offset - int 0 */
	0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00,
	/* item - size - int 0x610 */
	0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x06, 0x10,
	/* item - URL - "hoge://norbert.access.co.jp/" invalid */
	0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x1c,
	0x68, 0x6f, 0x67, 0x65, 0x3a, 0x2f, 0x2f, 0x6e,
	0x6f, 0x72, 0x62, 0x65, 0x72, 0x74, 0x2e, 0x61,
	0x63, 0x63, 0x65, 0x73, 0x73, 0x2e, 0x63, 0x6f,
	0x2e, 0x6a, 0x70, 0x2f,
	/* item - end */
	0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,

	/* footer - start */
	0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* footer - message digest - md5 */
	0xff, 0xff, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10,
	0x21, 0xd3, 0xe3, 0xe0, 0xff, 0xe3, 0x76, 0xc8,
	0xa7, 0xaa, 0x55, 0x69, 0x62, 0x28, 0x90, 0x90,
	/* footer - end */
	0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
};

static void
TPageThumbnailCache_TEST_PrintDAT(iTPageThumbnailCache *iself)
{
	slim_word *block_map, mask;
	slim_int i, j;

	block_map = slim_vhandle_locate(iself->fBlockMap);
	for (i = 0; i < 2; i++) {
		mask = 1;
		for (j = 0; j < SLIM_PGTHMBNL_WORD_BITS; j++) {
			SLIM_DPW(("%d", (block_map[i] & mask) != 0));
			mask <<= 1;
		}
		SLIM_DPW(("\n"));
	}
	slim_vhandle_unlocate(iself->fBlockMap);
}

static void
TPageThumbnailCache_TEST(void)
{
	slim_int result, size, offset;
	TPageThumbnailCache cache;
	iTPageThumbnailCache *icache;
	TObjectDeserializer deserializer;
	TObjectSerializer serializer;
	TPageThumbnailCacheItem item;
	TURLString str;
	slim_pix pix;

	cache = PageThumbnailCache_New();
	if (cache != slim_nil) {
		TPageThumbnailCache_Delete(cache);
	}

	cache = PageThumbnailCache_New();

	icache = TPageThumbnailCache_Locate(cache);
	TPageThumbnailCache_Unlocate(cache);

	icache = TPageThumbnailCache_Lock(cache);
	TPageThumbnailCache_Unlock(cache);

	icache = TPageThumbnailCache_Lock(cache);
	iTPageThumbnailCache_LoadMapFile(icache);
	iTPageThumbnailCache_SaveMapFile(icache);
	TPageThumbnailCache_Unlock(cache);

	TPageThumbnailCache_Delete(cache);


	/* iTPageThumbnailCache_ReadMapFile */

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile01, sizeof(cSlim_TEST_MapFile01));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile01");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile02, sizeof(cSlim_TEST_MapFile02));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile02");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile03, sizeof(cSlim_TEST_MapFile03));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile03");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile04, sizeof(cSlim_TEST_MapFile04));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile04");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile05, sizeof(cSlim_TEST_MapFile05));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile05");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile06, sizeof(cSlim_TEST_MapFile06));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile06");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile07, sizeof(cSlim_TEST_MapFile07));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile07");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile08, sizeof(cSlim_TEST_MapFile08));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile08");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile09, sizeof(cSlim_TEST_MapFile09));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile09");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile10, sizeof(cSlim_TEST_MapFile10));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile10");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile11, sizeof(cSlim_TEST_MapFile11));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile11");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile12, sizeof(cSlim_TEST_MapFile12));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_ITEM) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile12");
	}

	TObjectDeserializer_Initialize(&deserializer,
		(slim_byte *)cSlim_TEST_MapFile13, sizeof(cSlim_TEST_MapFile13));
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	result = iTPageThumbnailCache_ReadMapFile(icache, &deserializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
	TObjectDeserializer_Finalize(&deserializer);
	if (result != SLIM_PGTHMBNLCACHE_E_INVAL_MD) {
		SLIM_ASSERT_MSG(slim_false, "cSlim_TEST_MapFile13");
	}


	/* write map file */
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);

	item.fDataOffset = 0;
	item.fDataSize = 1552;
	item.fURL = URLString_NewCS(SLIM_T("http://norbert.access.co.jp/"));
	TSpecList_Prepend(&icache->fItemList, &item);

	TObjectSerializer_Initialize(&serializer);
	iTPageThumbnailCache_WriteMapHeader(icache, &serializer);
	iTPageThumbnailCache_WriteMapBody(icache, &serializer);
	iTPageThumbnailCache_WriteMapFooter(icache, &serializer);

	result = slim_memcmp(serializer.fBuf, (void *)cSlim_TEST_MapFile02, sizeof(cSlim_TEST_MapFile02));
	if (result != 0) {
		SLIM_ASSERT_MSG(slim_false, "Write Map file is failed");
	}
	TObjectSerializer_Finalize(&serializer);

	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);


	/* calculate map size */
	cache = PageThumbnailCache_New();
	icache = TPageThumbnailCache_Lock(cache);
	TObjectSerializer_Initialize(&serializer);
	size = 0;
	str = URLString_NewCS(SLIM_T("http://norbert.access.co.jp/"));

	size += iTPageThumbnailCache_CalcMapHeaderSize(icache);
	size += iTPageThumbnailCache_CalcMapItemSize(icache, str);
	size += iTPageThumbnailCache_CalcMapFooterSize(icache, &serializer);
	if (size != sizeof(cSlim_TEST_MapFile02)) {
		SLIM_ASSERT_MSG(slim_false, "Calculate map size is failed");
	}

	TURLString_Delete(str);
	TObjectSerializer_Finalize(&serializer);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);


	/* MarkDATBlock, FindFreeDatBlock*/
	cache = PageThumbnailCache_New();
	TPageThumbnailCache_SetSLIMFileDevice(cache, SLIM_T("vpt\\"), 4096, 128 * 1024);
	icache = TPageThumbnailCache_Lock(cache);
	/* clear block map */
	for (;;) {
		pix = TSpecList_Last(&icache->fItemList);
		if (pix == slim_pix_nil) {
			break;
		}
		iTPageThumbnailCache_RemoveItem(icache, pix);
	}
	iTPageThumbnailCache_FindFreeDatBlock(icache, 4000, &offset);
	SLIM_DP(("Find (file size is 4000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	if (offset != 0) {
		SLIM_ASSERT_MSG(slim_false, "FreeDatBlock is failed");
	}
	iTPageThumbnailCache_FindFreeDatBlock(icache, 118000, &offset);
	SLIM_DP(("Find (file size is 118000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	if (offset != 0x00001000) {
		SLIM_ASSERT_MSG(slim_false, "FreeDatBlock is failed");
	}
	iTPageThumbnailCache_FindFreeDatBlock(icache, 16000, &offset);
	SLIM_DP(("Find (file size is 16000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	if (offset != 0x0001e000) {
		SLIM_ASSERT_MSG(slim_false, "FreeDatBlock is failed");
	}
	iTPageThumbnailCache_FindFreeDatBlock(icache, 8000, &offset);
	SLIM_DP(("Find (file size is 8000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	if (offset != 0x00022000) {
		SLIM_ASSERT_MSG(slim_false, "FreeDatBlock is failed");
	}
	iTPageThumbnailCache_MarkDatBlock(icache, 4096, 118000, slim_false);
	SLIM_DP(("Remove (offset is 4096, file size is 118000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 122880, 16000, slim_false);
	SLIM_DP(("Remove (offset is 122880, file size is 16000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 139264, 8000, slim_false);
	SLIM_DP(("Remove (offset is 139264, file size is 8000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 4000, slim_false);
	SLIM_DP(("Remove (offset is 0, file size is 4000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);

	iTPageThumbnailCache_MarkDatBlock(icache, 0, 4000, slim_true);
	SLIM_DP(("Mark (offset is 0, file size is 4000) by iTPageThumbnailCache_MarkDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 8192, 4000, slim_true);
	SLIM_DP(("Mark (offset is 8192, file size is 4000) by iTPageThumbnailCache_MarkDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_FindFreeDatBlock(icache, 8000, &offset);
	SLIM_DP(("Find (file size is 8000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_FindFreeDatBlock(icache, 4000, &offset);
	SLIM_DP(("Find (file size is 4000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 20480, 131072, slim_true);
	SLIM_DP(("Mark (offset is 20480, file size is 131072) by iTPageThumbnailCache_MarkDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 151000, slim_false);
	SLIM_DP(("Remove (offset is 0, file size is 151000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	/* use 33 bit */
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 135000, slim_true);
	SLIM_DP(("Mark (offset is 0, file size is 135000) by iTPageThumbnailCache_MarkDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 135000, slim_false);
	SLIM_DP(("Remove (offset is 0, file size is 135000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_FindFreeDatBlock(icache, 135000, &offset);
	SLIM_DP(("Find (file size is 135000) by iTPageThumbnailCache_FindFreeDatBlock"));
	TPageThumbnailCache_TEST_PrintDAT(icache);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 135000, slim_false);
	SLIM_DP(("Remove (offset is 0, file size is 135000)"));
	TPageThumbnailCache_TEST_PrintDAT(icache);

	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);

	/* over 1024 blocks */
	cache = PageThumbnailCache_New();
	TPageThumbnailCache_SetSLIMFileDevice(cache, SLIM_T("vpt\\"), 4096, 128 * 1024);
	icache = TPageThumbnailCache_Lock(cache);
	iTPageThumbnailCache_FindFreeDatBlock(icache, 134218000, &offset);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 134218000, slim_false);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);

	cache = PageThumbnailCache_New();
	TPageThumbnailCache_SetSLIMFileDevice(cache, SLIM_T("vpt\\"), 4096, 128 * 1024);
	icache = TPageThumbnailCache_Lock(cache);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 134218000, slim_true);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 134218000, slim_false);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);

	cache = PageThumbnailCache_New();
	TPageThumbnailCache_SetSLIMFileDevice(cache, SLIM_T("vpt\\"), 4096, 128 * 1024);
	icache = TPageThumbnailCache_Lock(cache);
	iTPageThumbnailCache_FindFreeDatBlock(icache, 268436000, &offset);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 268436000, slim_false);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);

	cache = PageThumbnailCache_New();
	TPageThumbnailCache_SetSLIMFileDevice(cache, SLIM_T("vpt\\"), 4096, 128 * 1024);
	icache = TPageThumbnailCache_Lock(cache);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 268436000, slim_true);
	iTPageThumbnailCache_MarkDatBlock(icache, 0, 268436000, slim_false);
	TPageThumbnailCache_Unlock(cache);
	TPageThumbnailCache_Delete(cache);
}

static void
TPageThumbnailMaker_TEST(void)
{
}

void
PageThumbnail_TEST(void)
{
	TPageThumbnail_TEST();
	TPageThumbnailCache_TEST();
	TPageThumbnailMaker_TEST();
}

#endif /* SLIM_CONFIG_PGTHMBNL_DEBUG */

#else
typedef slim_int slim_dummy;	/* in order to avoid compile error */
#endif /* BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL */
