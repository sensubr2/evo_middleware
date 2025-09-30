/*
	lzw.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_LZH_H_PRIVATE
#define SLIM_CODEC_LZH_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* struct */

struct TLZWBitsCutter_ {
	slim_byte *fBlock;
	slim_int fIndex;
	slim_int fBlockSize;
	slim_int fRootCodeSize;
	slim_int fCurrentCodeSize;
	slim_word fCurrentCodeMask;
	slim_word fWorkingBitsData;
	slim_int fWorkingBitsCount;
};
typedef struct TLZWBitsCutter_ TLZWBitsCutter;

struct TLZWStringTable_ {
	slim_short fPrefix[4096];
	slim_short fExtension[4096];
	slim_int fSize;
};
typedef struct TLZWStringTable_ TLZWStringTable;

struct TLZWDecompressor_ {
	TLZWStringTable fStringTable;
	TLZWBitsCutter fBitsCutter;
	slim_int fClearCode;
	slim_int fEOICode;
	slim_int fPreviousCode;
	slim_int fStackTop; /* for cache-use efficiency */
	slim_bool fPrevBlock;
};
typedef struct TLZWDecompressor_ TLZWDecompressor;

/* API */

slim_int LZWDecompressor_Size(void);
slim_bool LZWDecompressor_Initialize(TLZWDecompressor *self, slim_int in_rootcodesize);
slim_int LZWDecompressor_GetPixel(TLZWDecompressor *self, slim_byte **inout_data_head, slim_int in_data_len, slim_byte *out_buffer, slim_int *out_buffer_len, slim_bool in_eod);

SLIM_END_C_LINKAGE

#endif
