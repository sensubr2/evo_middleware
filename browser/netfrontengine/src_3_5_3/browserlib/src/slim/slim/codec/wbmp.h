/*
    wbmp.h
    Copyright(c) 1996-2006 ACCESS CO., LTD.
    All rights are reserved by ACCESS CO., LTD., whether the whole or
    part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_WBMP_H
#define SLIM_CODEC_WBMP_H

SLIM_BEGIN_C_LINKAGE

typedef struct TWBMPDecoderClass_ TWBMPDecoderClass;
struct TWBMPDecoderClass_ {
	TImageDecoderClass fBase;
};

typedef struct TWBMPDecoder_ TWBMPDecoder;
struct TWBMPDecoder_ {
	iTImageDecoder fBase;
	slim_int fWidth;
	slim_int fHeight;
	slim_int fOutputWidth;
	slim_int fOutputHeight;
	slim_int fHeaderSize;
	slim_int fBytesPerLine;
	slim_int fCurHeight;
};

SLIM_END_C_LINKAGE
#endif
