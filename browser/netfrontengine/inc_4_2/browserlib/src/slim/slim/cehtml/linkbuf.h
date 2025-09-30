/*
	listbuf.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_UTIL_LISTBUF_H
#define SLIM_UTIL_LISTBUF_H

SLIM_BEGIN_C_LINKAGE

#define SLIM_UTIL_LISTBUF_BLOCK_LEN			1024

struct TLinkBuffer_ {
	TTree fBufferList;
	slim_pix fRoot;
	slim_int fFirstOffset;
	slim_int fLastOffset;
	slim_int fSearchOffset;
	slim_byte fSearchChar;
};
typedef struct TLinkBuffer_ TLinkBuffer;

#define TLinkBuffer_TotalSize(self)		((self)->fLastOffset - (self)->fFirstOffset)
SLIM_API slim_bool TLinkBuffer_Initialize(TLinkBuffer *self);
SLIM_API void TLinkBuffer_Finalize(TLinkBuffer *self);
SLIM_API slim_int TLinkBuffer_Write(TLinkBuffer *self, slim_byte *in_data, slim_int in_data_len);
SLIM_API slim_int TLinkBuffer_FindChar(TLinkBuffer *self, slim_byte in_search_char);
SLIM_API slim_int TLinkBuffer_Read(TLinkBuffer *self, slim_byte *out_data, slim_int in_data_len);
SLIM_API TString TLinkBuffer_ReadString(TLinkBuffer *self, slim_int in_data_len);
void TLinkBuffer_MakeEmpty(TLinkBuffer *self);

SLIM_END_C_LINKAGE

#endif /* SLIM_UTIL_LISTBUF_H */
