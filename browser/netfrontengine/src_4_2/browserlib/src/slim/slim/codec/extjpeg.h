#ifndef EXT_JPEG_H
#define EXT_JPEG_H

SLIM_BEGIN_C_LINKAGE

struct TEXTJPEGDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
};
typedef struct TEXTJPEGDecoderClass_ TEXTJPEGDecoderClass;

#define EXTJPEGDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif
