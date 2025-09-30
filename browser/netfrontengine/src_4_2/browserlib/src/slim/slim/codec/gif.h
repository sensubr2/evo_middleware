/*
	gif.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_GIF_H
#define SLIM_CODEC_GIF_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_GIF_MAX_CONSUME_LEN
#if SLIM_GIF_MAX_CONSUME_LEN < 768
#error "SLIM_GIF_MAX_CONSUME_LEN.. too small value (minimum: 768)"
#endif
#else
#define SLIM_GIF_MAX_CONSUME_LEN		768	/* !param! */
#endif

struct TGIFDecoderClass_ {
	TImageDecoderClass fBase;
	slim_int fDelayTimeUnit;
	slim_int fDefaultDelayTime;
#ifndef SLIM_CONFIG_MULTITHREAD
	slim_byte fBuffer[4096];
#endif	
};
typedef struct TGIFDecoderClass_ TGIFDecoderClass;

struct TGIFLogicalScreen_ {
	slim_int fWidth;
	slim_int fHeight;
	slim_bool fGlobalCLUTFlag;
	slim_int fGlobalCLUTSize;
};
typedef struct TGIFLogicalScreen_ TGIFLogicalScreen;

struct TGIFGraphicControlExtension_ {
	slim_byte fDisposalMethod;
	slim_byte fUserInputFlag;
	slim_byte fTransparentColorFlag;
	slim_byte fTransparentColorIndex;
	slim_int fDelayTime;
};
typedef struct TGIFGraphicControlExtension_ TGIFGraphicControlExtension;

struct TGIFImageDescriptor_ {
	slim_int fLeft;
	slim_int fTop;
	slim_int fWidth;
	slim_int fHeight;
	slim_short fLocalCLUTSize;
	slim_byte fLocalCLUTFlag;
	slim_byte fInterlaceFlag;
};
typedef struct TGIFImageDescriptor_ TGIFImageDescriptor;

struct TGIFNetscapeExtension_ {
	slim_int fLoopCount;
		/* -1 means that the loop count is not specified */
};
typedef struct TGIFNetscapeExtension_ TGIFNetscapeExtension;

struct TGIFImageInfo_ {
	TGIFLogicalScreen fLogicalScreen;
	TGIFGraphicControlExtension fGraphicControlExtension;
	TGIFImageDescriptor fImageDescriptor;
	TGIFNetscapeExtension fNetscapeExtension;
	TColor fGlobalCLUT[256];
	TColor fLocalCLUT[256];
	TColor *fCLUT;
	TColor fTransparentColorSave;
};
typedef struct TGIFImageInfo_ TGIFImageInfo;

struct TGIFDecoder_ {
	iTImageDecoder fBase;
#ifdef SLIM_CONFIG_MULTITHREAD
	slim_byte fBuffer[4096];
#endif	
	TWWWImage fImage;

	slim_int fState;
	slim_int fX, fY;
	slim_int fFrames;
	slim_int fInterlaceStep;
	slim_int fOutputWidth, fOutputHeight; /* hint for reduction */
	TRect fClipRect;

	slim_byte *fDataStart;		/* start of GIF data				*/
	slim_byte *fDataNext;		/* decoder will read this byte  	*/
	slim_byte *fDataTail;		/* available data + 1	 			*/
	slim_bool fEndOfData;		/* (cur_len == whole_len)when decode*/

	slim_int fPrevLeft;
	slim_int fPrevTop;
	slim_int fPrevWidth;
	slim_int fPrevHeight;
	slim_byte fPrevDisposalMethod;

	TWWWPixelMap fRestorePixelMap;
	slim_int fRestoreFrame; /* -2 ... nodata, -1 ... decoder, >= 0 ... index */

	TGIFImageInfo fImageInfo;
	void *fLZWDecompressor;
};
typedef struct TGIFDecoder_ TGIFDecoder;

/* API */
#define GIFDecoder_SetDelayTimeUnit(cls,unit) ((cls)->fDelayTimeUnit = (unit))
#define GIFDecoder_SetDefaultDelayTime(cls,time) ((cls)->fDefaultDelayTime = (time))

SLIM_END_C_LINKAGE
#endif
