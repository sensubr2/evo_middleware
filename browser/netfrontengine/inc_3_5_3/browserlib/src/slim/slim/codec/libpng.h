/*
    libpng.h
    Copyright(c) 1996-2006 ACCESS CO., LTD.
    All rights are reserved by ACCESS CO., LTD., whether the whole or
    part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_LIBPNG_H
#define SLIM_CODEC_LIBPNG_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_PNG_MAX_CONSUME_LEN
#if SLIM_PNG_MAX_CONSUME_LEN <= 0
#error "SLIM_PNG_MAX_CONSUME_LEN should be positive value"
#endif
#else
#define SLIM_PNG_MAX_CONSUME_LEN		512	/* !param! */
#endif

struct TLIBPNGDecoderClass_ {
    TImageDecoderClass fBase;
};
typedef struct TLIBPNGDecoderClass_ TLIBPNGDecoderClass;

#ifndef SLIM_CONFIG_USE_COVERITY_CONFIG
#ifdef	SLIM_CONFIG_USE_PNG_ENCODER
/* libpng-encoder */
struct TLIBPNGEncoderClass_ {
	TImageEncoderClass fBase;
};
typedef struct TLIBPNGEncoderClass_ TLIBPNGEncoderClass;
#endif
#else /* SLIM_CONFIG_USE_COVERITY_CONFIG */
/* libpng-encoder */
struct TLIBPNGEncoderClass_ {
	TImageEncoderClass fBase;
};
typedef struct TLIBPNGEncoderClass_ TLIBPNGEncoderClass;
#endif /* SLIM_CONFIG_USE_COVERITY_CONFIG */

SLIM_END_C_LINKAGE
#endif
