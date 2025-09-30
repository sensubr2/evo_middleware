#ifndef EXT_MPG_H
#define EXT_MPG_H

SLIM_BEGIN_C_LINKAGE

struct TEXTMPGDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
};
typedef struct TEXTMPGDecoderClass_ TEXTMPGDecoderClass;

#define EXTMPGDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif
