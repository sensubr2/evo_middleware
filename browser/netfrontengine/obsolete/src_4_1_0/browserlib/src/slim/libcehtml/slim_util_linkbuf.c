/*
	slim_util_linkbuf.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/cehtml/linkbuf.h>

SLIM_API slim_bool 
TLinkBuffer_Initialize(TLinkBuffer *self)
{
	slim_pix root_pix;
	self->fFirstOffset = 0;
	self->fLastOffset = 0;
	self->fSearchOffset = 0;
	self->fSearchChar = 0;
	if(!TTree_Initialize(&self->fBufferList)){
		return slim_false;
	}
	root_pix = TTree_NewItem(&self->fBufferList, 1);
	if(slim_nil == root_pix) 
		return slim_false;
	TTree_SetRoot(&self->fBufferList, root_pix);
	self->fRoot = root_pix;
	return slim_true;
}

SLIM_API void
TLinkBuffer_Finalize(TLinkBuffer *self)
{
	TTree_Finalize(&self->fBufferList);
}

SLIM_API slim_int 
TLinkBuffer_Write(TLinkBuffer *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int len, data_len;
	slim_byte *buffer;
	slim_pix tmp_child;
	
	data_len = in_data_len;
	tmp_child = TTree_LastChild(&self->fBufferList, self->fRoot);
	if (slim_pix_nil != tmp_child && (self->fLastOffset % SLIM_UTIL_LISTBUF_BLOCK_LEN != 0)) {

		buffer = TTree_LockItem(&self->fBufferList, tmp_child);
		if (!buffer) {
			return SLIM_E_GENERIC;
		}
		buffer += self->fLastOffset % SLIM_UTIL_LISTBUF_BLOCK_LEN;
		len = (in_data_len < (SLIM_UTIL_LISTBUF_BLOCK_LEN - (self->fLastOffset % SLIM_UTIL_LISTBUF_BLOCK_LEN)))?in_data_len:(SLIM_UTIL_LISTBUF_BLOCK_LEN - (self->fLastOffset % SLIM_UTIL_LISTBUF_BLOCK_LEN));
		slim_memcpy(buffer, in_data, len);
		TTree_UnlockItem(&self->fBufferList, tmp_child);

		self->fLastOffset += len;
		in_data += len;
		in_data_len -= len;
	}
	
	while (in_data_len > 0) {
		tmp_child = TTree_NewItem(&self->fBufferList, SLIM_UTIL_LISTBUF_BLOCK_LEN);
		if(slim_pix_nil == tmp_child){
			return SLIM_E_NOMEM;
		}
		buffer = TTree_LockItem(&self->fBufferList, tmp_child);
		if (!buffer) {
			return SLIM_E_GENERIC;
		}
		len = (in_data_len < SLIM_UTIL_LISTBUF_BLOCK_LEN)?in_data_len:SLIM_UTIL_LISTBUF_BLOCK_LEN;
		slim_memcpy(buffer, in_data, len);
		TTree_UnlockItem(&self->fBufferList, tmp_child);

		TTree_ChainChildLast(&self->fBufferList, self->fRoot, tmp_child);

		self->fLastOffset += len;
		in_data += len;
		in_data_len -= len;
	}
	return data_len;
}


SLIM_API slim_int 
TLinkBuffer_FindChar(TLinkBuffer *self, slim_byte in_search_char)
{
	slim_pix found_child;
	slim_int count;
	slim_byte *buffer = slim_nil;

	found_child = TTree_FirstChild(&self->fBufferList, self->fRoot);
	if (slim_pix_nil == found_child) {
		/*まだバッファがない*/
		return 0;
	}
	if(self->fSearchChar != in_search_char){
		self->fSearchChar = in_search_char;
		self->fSearchOffset = 0;
	}
	/*検索開始点が、バッファの最初の点より前なら検索開始点をバッファの最初の点にする*/
	if(self->fSearchOffset < self->fFirstOffset)
		self->fSearchOffset = self->fFirstOffset;
	/*検索開始点のところまでブロックを先に送る*/
	for (count = 0; count < (self->fSearchOffset / SLIM_UTIL_LISTBUF_BLOCK_LEN); count++) {
		found_child = TTree_Next(&self->fBufferList, found_child);
		if (slim_pix_nil == found_child) return 0;
	}
	/*find charactor in link buffer*/
	buffer = TTree_LockItem(&self->fBufferList, found_child);
	if (!buffer) return 0;
	buffer += (self->fSearchOffset % SLIM_UTIL_LISTBUF_BLOCK_LEN);
	for (count = self->fSearchOffset; count < self->fLastOffset; count++) {
		if (count != 0 && count % SLIM_UTIL_LISTBUF_BLOCK_LEN == 0) {
			TTree_UnlockItem(&self->fBufferList, found_child);
			found_child = TTree_Next(&self->fBufferList, found_child);
			if (slim_pix_nil == found_child) return 0;
			buffer = TTree_LockItem(&self->fBufferList, found_child);
			if (!buffer) return 0;
		}
		if (*buffer == in_search_char)
			break;/*found search char*/
		buffer++;
	}
	TTree_UnlockItem(&self->fBufferList, found_child);

	if (count >= self->fLastOffset) {
		/*not found search char*/
		self->fSearchOffset = self->fLastOffset;
		return 0;
	}
	return count - self->fFirstOffset + 1;/*バッファの最初の点からのオフセット値を返す*/
}

SLIM_API slim_int 
TLinkBuffer_Read(TLinkBuffer *self, slim_byte *out_data, slim_int in_data_len)
{
	slim_pix tmp_child;
	slim_int len, dest_len, total;
	slim_byte *src_buffer = slim_nil;
	slim_byte *dest_buffer = out_data;
	slim_bool break_copy = slim_false;
	
	tmp_child = TTree_FirstChild(&self->fBufferList, self->fRoot);
	if (slim_pix_nil == tmp_child) {
		return 0;
	}
	dest_len = in_data_len;
	total = 0;
	
	/*最初のブロックでのバッファのコピー*/
	src_buffer = TTree_LockItem(&self->fBufferList, tmp_child);
	if (!src_buffer) return 0;
	src_buffer += self->fFirstOffset;
	len = (dest_len < (SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset))?dest_len:(SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset);
	if ((self->fLastOffset - self->fFirstOffset) <= len) {
		len = (self->fLastOffset - self->fFirstOffset);
		break_copy = slim_true;
	}
	slim_memcpy(dest_buffer, src_buffer, len);
	TTree_UnlockItem(&self->fBufferList, tmp_child);
	
	/*最初のブロックの削除*/
	if((self->fFirstOffset + len) >= SLIM_UTIL_LISTBUF_BLOCK_LEN){
		TTree_Remove(&self->fBufferList, tmp_child);
		self->fSearchOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
		self->fLastOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
	}
	self->fFirstOffset = (self->fFirstOffset + len) % SLIM_UTIL_LISTBUF_BLOCK_LEN;
	dest_len -= len;
	dest_buffer += len;
	total += len;
	
	while (dest_len > 0 && !break_copy) {
		tmp_child = TTree_FirstChild(&self->fBufferList, self->fRoot);
		if(slim_pix_nil == tmp_child)
			break;
		/*次のブロックでバッファのコピー*/
		src_buffer = TTree_LockItem(&self->fBufferList, tmp_child);
		if (!src_buffer) return 0;
		len = (dest_len < SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset)?dest_len:(SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset);
		if ((self->fLastOffset - self->fFirstOffset) <= len) {
			len = (self->fLastOffset - self->fFirstOffset);
			break_copy = slim_true;
		}
		slim_memcpy(dest_buffer, src_buffer, len);
		TTree_UnlockItem(&self->fBufferList, tmp_child);

		/*必要なら次のブロックの削除*/
		if((self->fFirstOffset + len) >= SLIM_UTIL_LISTBUF_BLOCK_LEN){
			TTree_Remove(&self->fBufferList, tmp_child);
			self->fSearchOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
			self->fLastOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
		}
		self->fFirstOffset = (self->fFirstOffset + len) % SLIM_UTIL_LISTBUF_BLOCK_LEN;
		dest_len -= len;
		dest_buffer += len;
		total += len;
	}
	if(self->fSearchOffset < 0) self->fSearchOffset = 0;
	return total;
}

SLIM_API TString
TLinkBuffer_ReadString(TLinkBuffer *self, slim_int in_data_len)
{
	TString str;
	TStringFormatCookie cookie;
	slim_pix tmp_child;
	slim_int len, dest_len, total;
	slim_byte *src_buffer = slim_nil;
	slim_bool break_copy = slim_false;
	slim_bool b;

	tmp_child = TTree_FirstChild(&self->fBufferList, self->fRoot);
	if (slim_pix_nil == tmp_child) {
		return String_NewSS(slim_nil, 0);/*Empty*/
	}
	dest_len = in_data_len;
	total = 0;
	
	str = String_NewSS(slim_nil, 0);
	if(!str) {
		return slim_nil;/*no memory*/
	}
	TString_ContinueFormat(str, &cookie, 0);
	
	/*最初のブロックでのバッファのコピー*/
	src_buffer = TTree_LockItem(&self->fBufferList, tmp_child);
	if (!src_buffer) return slim_nil;
	src_buffer += self->fFirstOffset;
	len = (dest_len < (SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset))?dest_len:(SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset);
	if ((self->fLastOffset - self->fFirstOffset) <= len) {
		len = (self->fLastOffset - self->fFirstOffset);
		break_copy = slim_true;
	}
	b = TString_FormatSS(str, &cookie, src_buffer, len);
	TTree_UnlockItem(&self->fBufferList, tmp_child);
	
	/*最初のブロックの削除*/
	if((self->fFirstOffset + len) >= SLIM_UTIL_LISTBUF_BLOCK_LEN){
		TTree_Remove(&self->fBufferList, tmp_child);
		self->fSearchOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
		self->fLastOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
	}
	self->fFirstOffset = (self->fFirstOffset + len) % SLIM_UTIL_LISTBUF_BLOCK_LEN;
	dest_len -= len;
	total += len;
	
	while (dest_len > 0 && !break_copy) {
		tmp_child = TTree_FirstChild(&self->fBufferList, self->fRoot);
		if(slim_pix_nil == tmp_child)
			break;

		/*次のブロックでバッファのコピー*/
		src_buffer = TTree_LockItem(&self->fBufferList, tmp_child);
		if (!src_buffer) return slim_nil;
		len = (dest_len < SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset)?dest_len:(SLIM_UTIL_LISTBUF_BLOCK_LEN - self->fFirstOffset);
		if ((self->fLastOffset - self->fFirstOffset) <= len) {
			len = (self->fLastOffset - self->fFirstOffset);
			break_copy = slim_true;
		}
		b = b & TString_FormatSS(str, &cookie, src_buffer, len);
		TTree_UnlockItem(&self->fBufferList, tmp_child);

		/*必要なら次のブロックの削除*/
		if((self->fFirstOffset + len) >= SLIM_UTIL_LISTBUF_BLOCK_LEN){
			TTree_Remove(&self->fBufferList, tmp_child);
			self->fSearchOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
			self->fLastOffset -= SLIM_UTIL_LISTBUF_BLOCK_LEN;
		}
		self->fFirstOffset = (self->fFirstOffset + len) % SLIM_UTIL_LISTBUF_BLOCK_LEN;
		dest_len -= len;
		total += len;
	}
	if(self->fSearchOffset < 0) self->fSearchOffset = 0;
	TString_EndFormat(str, &cookie);
	if(!b) {
		if(str) TString_Delete(str);
		return slim_nil;
	}
	return str;
}

SLIM_API void
TLinkBuffer_MakeEmpty(TLinkBuffer *self)
{
	slim_pix tmp_child;

	while((tmp_child = TTree_FirstChild(&self->fBufferList, self->fRoot)) != slim_pix_nil){
		TTree_Remove(&self->fBufferList, tmp_child);
	}
	self->fFirstOffset = 0;
	self->fLastOffset = 0;
	self->fSearchOffset = 0;
	self->fSearchChar = 0;
}
