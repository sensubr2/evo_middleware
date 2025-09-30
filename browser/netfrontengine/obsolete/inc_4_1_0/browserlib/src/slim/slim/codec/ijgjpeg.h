/*
	ijgjpeg.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_IJGJPEG_H
#define SLIM_CODEC_IJGJPEG_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_IJGJPEG_BUFSIZ
#if SLIM_IJGJPEG_BUFSIZ <= 0
#error "SLIM_IJGJPEG_BUFSIZ should be positive value"
#endif
#else
#define SLIM_IJGJPEG_BUFSIZ		512	/* !param! */
#endif

enum {
	SLIM_IJGJPEG_DCTMETHOD_ISLOW,
	SLIM_IJGJPEG_DCTMETHOD_IFAST,
	SLIM_IJGJPEG_DCTMETHODS
};

struct TIJGJPEGDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
	slim_int fDctMethod;
	slim_bool fDoFancyUpsampling;
};
typedef struct TIJGJPEGDecoderClass_ TIJGJPEGDecoderClass;

#define IJGJPEGDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif
