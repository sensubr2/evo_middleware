#ifndef GFX_GIF_H
#define GFX_GIF_H
SLIM_BEGIN_C_LINKAGE

struct TGFXGIFDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDecodePixmapType;
	
};
typedef struct TGFXGIFDecoderClass_ TGFXGIFDecoderClass;

struct TGFXGIFGraphicControlExtension_ {
	slim_byte fDisposalMethod;
	slim_byte fUserInputFlag;
	slim_word fTransparentColorFlag;
	slim_word fTransparentColorIndex;
	slim_int fDelayTime;
};
typedef struct TGFXGIFGraphicControlExtension_ TGFXGIFGraphicControlExtension;



#define GFXGIFDecoder_SetDecodePixmapType(in_class, in_type) ((in_class)->fDecodePixmapType = (in_type))

SLIM_END_C_LINKAGE

#endif


