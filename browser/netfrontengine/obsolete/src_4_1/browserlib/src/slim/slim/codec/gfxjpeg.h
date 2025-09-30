#ifndef SLIM_CODEC_TEST_H
#define SLIM_CODEC_TEST_H

SLIM_BEGIN_C_LINKAGE

struct TGFXJPEGDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
};
typedef struct TGFXJPEGDecoderClass_ TGFXJPEGDecoderClass;

#define GFXJPEGDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif
