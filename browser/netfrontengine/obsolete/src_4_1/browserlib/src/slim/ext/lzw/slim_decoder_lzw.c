/*
	slim_decoder_lzw.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/private/ext/lzw/lzw.h>

#define SLIM_GIF_E_EOI	(1)
#define SLIM_LZW_MAX_BIT	12

/* prototype */
static slim_int LZWDecompressor_NextByte(TLZWDecompressor *self, slim_byte **inout_data_head, slim_byte *in_data_tail, slim_bool in_eod);
static slim_int LZWDecompressor_NextCode(TLZWDecompressor *self, slim_byte **inout_data_head, slim_byte *in_data_tail, slim_bool in_eod);
static slim_int LZWDecompressor_PushString(TLZWDecompressor *self, slim_int in_code, slim_byte *out_dst);
static slim_int LZWDecompressor_PushStringAndByte(TLZWDecompressor *self, slim_int in_code, slim_byte *out_dst);
static void LZWDecompressor_AddString(TLZWDecompressor *self,
									  slim_int in_prefix, slim_int in_extension);
static slim_int LZWDecompressor_ConsumeData(slim_byte **inout_data_head,
											slim_byte *in_data_tail, slim_int in_len);
static slim_bool LZWDecompressor_DataAvail(slim_byte *in_data_head, slim_byte *in_data_tail, slim_int in_wanted);


/* API */
slim_int
LZWDecompressor_Size(void)
{
	return sizeof(TLZWDecompressor);
}

slim_bool
LZWDecompressor_Initialize(TLZWDecompressor *self, slim_int in_rootcodesize)
{
	TLZWBitsCutter *cutter;
	TLZWStringTable *table;
	slim_short i, j, *ptr;
	
	/*
	* if New() function deleted, this operation would be moved from New().
	*/
	self->fBitsCutter.fBlock = slim_nil;
	
	/* LZW Minimum Code Size must be less than SLIM_LZW_MAX_BIT. */
	if (in_rootcodesize >= SLIM_LZW_MAX_BIT)
		return slim_false;
	
	self->fClearCode = 1 << in_rootcodesize;
	self->fEOICode = self->fClearCode + 1;
	self->fPreviousCode = -1;
	
	cutter = &self->fBitsCutter;
	cutter->fIndex = 0;
	cutter->fBlockSize = 0;
	cutter->fRootCodeSize = in_rootcodesize;
	cutter->fCurrentCodeSize = in_rootcodesize + 1;
	cutter->fCurrentCodeMask = (1 << cutter->fCurrentCodeSize) - 1;
	cutter->fWorkingBitsData = 0;
	cutter->fWorkingBitsCount = 0;
	
	table = &self->fStringTable;
	slim_memset(table->fPrefix, 0xff, sizeof(slim_short)*4096);
	for (i = 4096, j = 0, ptr = table->fExtension; i; --i, ++j, ++ptr)
		*ptr = j;
	table->fSize = self->fEOICode + 1;
	self->fStackTop = 0;
	self->fPrevBlock = slim_false;
	
	return slim_true;
}


/*
return value:
SLIM_E_OK			.. new pixels are available
SLIM_E_WOULDBLOCK	.. want more data
SLIM_E_GENERIC .. generic error
SLIM_GIF_E_EOI		.. encounter end of info code
*/
slim_int
LZWDecompressor_GetPixel(TLZWDecompressor *self, slim_byte **inout_data_head,
						 slim_int in_data_len, slim_byte *in_dst, slim_int *out_buffer_len, slim_bool in_eod)
{
	TLZWBitsCutter *cutter;
	TLZWStringTable *table;
	slim_int code, first, err;
	slim_byte *in_data_tail = *inout_data_head + in_data_len;
	*out_buffer_len = 0;
	
	self->fStackTop = 0;
	
	cutter = &self->fBitsCutter;
	table = &self->fStringTable;
	do {
		if (cutter->fWorkingBitsCount < cutter->fCurrentCodeSize){
			err = LZWDecompressor_NextCode(self, inout_data_head, in_data_tail, in_eod);
			if (err)
				return err;
		}
		code = (slim_int)(cutter->fWorkingBitsData & cutter->fCurrentCodeMask);
		if (code > table->fSize)
			return SLIM_E_GENERIC;	/* unexpected code; larger than table size */
		cutter->fWorkingBitsData >>= cutter->fCurrentCodeSize;
		cutter->fWorkingBitsCount -= cutter->fCurrentCodeSize;
		if (code == self->fClearCode){
			cutter->fCurrentCodeSize = cutter->fRootCodeSize + 1;
			cutter->fCurrentCodeMask = (1 << cutter->fCurrentCodeSize) - 1;
			table->fSize = self->fEOICode + 1;
			self->fPreviousCode = -1;
		} else if (code == self->fEOICode){
			return SLIM_GIF_E_EOI;
		} else if (self->fPreviousCode == -1){
			if (code == table->fSize)
				return SLIM_E_GENERIC;
			LZWDecompressor_PushString(self, code, in_dst);
			self->fPreviousCode = code;
		}else{
			if (code < table->fSize)
				first = LZWDecompressor_PushString(self, code, in_dst);
			else
				first = LZWDecompressor_PushStringAndByte(self, self->fPreviousCode, in_dst);
			LZWDecompressor_AddString(self, self->fPreviousCode, first);
			self->fPreviousCode = code;
		}
	} while (self->fStackTop == 0);
	*out_buffer_len = self->fStackTop;
	return SLIM_E_OK;
}


/* function */

static slim_int
LZWDecompressor_ConsumeData(slim_byte **in_data_head, slim_byte *in_data_tail, slim_int in_len)
{
	SLIM_ASSERT(in_len >= 0);
	*in_data_head += in_len;
	SLIM_ASSERT(in_data_tail - *in_data_head >= 0);
	return SLIM_POLL_CONTINUE;
}

static slim_bool
LZWDecompressor_DataAvail(slim_byte *in_data_head, slim_byte *in_data_tail,
						  slim_int in_wanted)
{
	SLIM_ASSERT(in_wanted >= 0);
	return in_wanted <= in_data_tail - in_data_head;
}


static slim_int
LZWDecompressor_NextByte(TLZWDecompressor *self, slim_byte **inout_data_head,
						 slim_byte *in_data_tail, slim_bool in_eod)
{
	slim_byte *p;
	TLZWBitsCutter *cutter;
	
	cutter = &self->fBitsCutter;
	p = *inout_data_head;
	if (!LZWDecompressor_DataAvail(*inout_data_head, in_data_tail, 1)) {
		return in_eod ? SLIM_E_GENERIC : SLIM_E_WOULDBLOCK;
	}
	if (!LZWDecompressor_DataAvail(*inout_data_head, in_data_tail, 1 + p[0])){
		if (!in_eod)
			return SLIM_E_WOULDBLOCK;
		/* end of data */
		cutter->fBlockSize = in_data_tail - *inout_data_head;
		if (cutter->fBlockSize <= 1)	/* lack of trailer data */
			return SLIM_E_GENERIC;
	}else{
		cutter->fBlockSize = 1 + p[0];
	}
	LZWDecompressor_ConsumeData(inout_data_head, in_data_tail, cutter->fBlockSize);
	cutter->fBlock = p;
	cutter->fIndex = 1;
	return SLIM_E_OK;
}


static slim_int
LZWDecompressor_NextCode(TLZWDecompressor *self, slim_byte **inout_data_head,
						 slim_byte *in_data_tail, slim_bool in_eod)
{
	TLZWBitsCutter *cutter;
	slim_int err;
	
	cutter = &self->fBitsCutter;
	do {
		if (cutter->fIndex == cutter->fBlockSize){
			err = LZWDecompressor_NextByte(self, inout_data_head, in_data_tail, in_eod);
			if (err)
				return err;
		}
		cutter->fWorkingBitsData |= (slim_word)cutter->fBlock[cutter->fIndex++]	<< cutter->fWorkingBitsCount;
		cutter->fWorkingBitsCount += 8;
	} while (cutter->fWorkingBitsCount < cutter->fCurrentCodeSize);
	return SLIM_E_OK;
}


static slim_int
LZWDecompressor_PushString(TLZWDecompressor *self, slim_int in_code, slim_byte *out_dst)
{
	TLZWStringTable *table;
	slim_byte *ptr = out_dst + self->fStackTop;
	
	table = &self->fStringTable;
	while (table->fPrefix[in_code] != -1){
		*ptr = (slim_byte)table->fExtension[in_code];
		self->fStackTop++; ++ptr;
		in_code = table->fPrefix[in_code];
	}
	*ptr = (slim_byte)table->fExtension[in_code];
	self->fStackTop++;
	
	return table->fExtension[in_code];
}


static slim_int
LZWDecompressor_PushStringAndByte(TLZWDecompressor *self, slim_int in_code, slim_byte *out_dst)
{
	slim_int placeholder, first;
	
	placeholder = self->fStackTop;
	self->fStackTop++;
	first = LZWDecompressor_PushString(self, in_code, out_dst);
	*(out_dst+placeholder) = (slim_byte)first;
	
	return first;
}


static void
LZWDecompressor_AddString(TLZWDecompressor *self,
						  slim_int in_prefix, slim_int in_extension)
{
	TLZWStringTable *table;
	TLZWBitsCutter *cutter;
	
	table = &self->fStringTable;
	cutter = &self->fBitsCutter;
	table->fPrefix[table->fSize] = (slim_short)in_prefix;
	table->fExtension[table->fSize] = (slim_short)in_extension;
	if (table->fSize == (slim_int)cutter->fCurrentCodeMask && cutter->fCurrentCodeSize < SLIM_LZW_MAX_BIT){
		cutter->fCurrentCodeSize++;
		cutter->fCurrentCodeMask = (1 << cutter->fCurrentCodeSize) - 1;
	}
	table->fSize++;
}
