/*
	ico.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_ICO_H
#define SLIM_CODEC_ICO_H

SLIM_BEGIN_C_LINKAGE

struct TICODecoderClass_ {
	TImageDecoderClass fBase;
};
typedef struct TICODecoderClass_ TICODecoderClass;

struct TICODecoder_ {
	iTImageDecoder fBase;
	TWWWImage fImage;

	slim_int fState;

	slim_byte *fDataStart;		/* start of ICO data */
	slim_byte *fDataNext;		/* decoder will read this byte */
	slim_byte *fDataTail;		/* available data + 1 */
	slim_bool fEndOfData;		/* (cur_len == whole_len) when decode */

	slim_int fCount;			/* number of Icons in the file */
	slim_int fWidth;
	slim_int fHeight;
	slim_int fOutputWidth;
	slim_int fOutputHeight;
	slim_byte *fOffBits;
	slim_int fBitCount;
	slim_int fClrUsed;
	TColor fCLUT[256];
	slim_int fCurrentX;
	slim_int fCurrentY;
};
typedef struct TICODecoder_ TICODecoder;

SLIM_END_C_LINKAGE
#endif
