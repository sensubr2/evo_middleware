/*
	gzip.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_SVG_ZLIB_H_PRIVATE
#define SLIM_NF_SVG_ZLIB_H_PRIVATE

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_ZLIB
#include <ext/zlib/zlib.h>
#endif

SLIM_BEGIN_C_LINKAGE

/* TGZipInflaterStream */
typedef struct TGZipInflaterStream_ TGZipInflaterStream;
struct TGZipInflaterStream_ {
	slim_byte *fData;
	slim_int   fLen;
	slim_bool  fEOF;
};

#define TGZipInflaterStream_FORWARD(self, d) ((self)->fLen -= (d), (self)->fData += (d))
#define TGZipInflaterStream_INC(self) TGZipInflaterStream_FORWARD((self), 1)
#define TGZipInflaterStream_EOF(self) (0 == (self)->fLen && (self)->fEOF)

/* GZipInflater
 *  see also HTTPStreamInflate */

enum {
    SLIM_GZIP_INFLATE_ERROR = -1,
	SLIM_GZIP_INFLATE_INITIALIZED = 0,
	SLIM_GZIP_INFLATE_HEADER_MAGIC_FIRST,
	SLIM_GZIP_INFLATE_HEADER_MAGIC_SECOND,
	SLIM_GZIP_INFLATE_HEADER_METHOD,
	SLIM_GZIP_INFLATE_HEADER_FLAGS,
	SLIM_GZIP_INFLATE_HEADER_PAD1,
	SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD_LOW,
	SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD_HIGH,
	SLIM_GZIP_INFLATE_HEADER_EXTRAFIELD,
	SLIM_GZIP_INFLATE_HEADER_FILENAMEP,
	SLIM_GZIP_INFLATE_HEADER_FILENAME,
	SLIM_GZIP_INFLATE_HEADER_COMMENTP,
	SLIM_GZIP_INFLATE_HEADER_COMMENT,
	SLIM_GZIP_INFLATE_HEADER_CRC_LOW,
	SLIM_GZIP_INFLATE_HEADER_CRC_HIGH,
	SLIM_GZIP_INFLATE_BODY,
	SLIM_GZIP_INFLATE_BODY_INFLATING,
	SLIM_GZIP_INFLATE_EOF_STREAM,
	SLIM_GZIP_INFLATE_EOF_INFLATE,
	SLIM_GZIP_INFLATE_OBSOLETE
};

#ifdef SLIM_CONFIG_USE_ZLIB

typedef struct TGZipInflater_ TGZipInflater;
struct TGZipInflater_ {
	z_stream  fZStream;
	slim_int  fState;
	slim_int  fHeaderFlags;
	slim_int  fHeaderRemains;
};

slim_int TGZipInflater_Initialize(TGZipInflater *self);
void TGZipInflater_Finalize(TGZipInflater *self);
slim_int TGZipInflater_Process(TGZipInflater *self, TGZipInflaterStream *in_input, TGZipInflaterStream *inout_output);

#else

typedef struct TGZipInflater_ TGZipInflater;
struct TGZipInflater_ {
	slim_int  fDummy;
};

#define TGZipInflater_Initialize(self) SLIM_E_GENERIC
#define TGZipInflater_Finalize(self)
#define TGZipInflater_Process(self, in_input, inout_output) SLIM_E_GENERIC

#endif

SLIM_END_C_LINKAGE

#endif /*SLIM_WWW_SVG_ZLIB_H_PRIVATE*/
