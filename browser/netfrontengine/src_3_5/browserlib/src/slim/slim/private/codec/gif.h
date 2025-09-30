/*
	gif.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_GIF_H_PRIVATE
#define SLIM_CODEC_GIF_H_PRIVATE

#include <slim/private/ext/lzw/lzw.h>

SLIM_BEGIN_C_LINKAGE

/* fRestoreFrame */
#define SLIM_GIF_RESTORE_FRAME_NODATA	-2
#define SLIM_GIF_RESTORE_FRAME_SELF		-1

#ifdef SLIM_CONFIG_MULTITHREAD
#define TGIFDecoder_Buffer(self)	((self)->fBuffer)
#else
#define TGIFDecoder_Buffer(self)	(((TGIFDecoderClass*)(self)->fBase.fClass)->fBuffer)
#endif

SLIM_END_C_LINKAGE

#endif
