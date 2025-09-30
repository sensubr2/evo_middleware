#ifndef EXT_PNG_H
#define EXT_PNG_H

SLIM_BEGIN_C_LINKAGE

struct TEXTPNGDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
};
typedef struct TEXTPNGDecoderClass_ TEXTPNGDecoderClass;

#define EXTPNGDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif
