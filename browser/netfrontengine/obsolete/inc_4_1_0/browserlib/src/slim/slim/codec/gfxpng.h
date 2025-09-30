#ifndef GFX_PNG_H
#define GFX_PNG_H
SLIM_BEGIN_C_LINKAGE

struct TGFXPNGDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
};
typedef struct TGFXPNGDecoderClass_ TGFXPNGDecoderClass;

#define GFXPNGDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif


