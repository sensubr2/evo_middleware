/*
	slim_inet_postdata.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#define PostData_WriteLen(dst, len) \
	(SLIM_POKE_32_BE_UA(*(dst), (len)), \
	*(dst) += 4)
#define PostData_WriteData(dst, str, len) \
	(slim_memcpy(*(dst), (str), (len)), \
	*(dst) += (len))
#define PostData_WriteOne(dst, str, len) \
	(PostData_WriteLen((dst), (len)), \
	PostData_WriteData((dst), (str), (len)))

#define SLIM_POSTDATA_IS_VALUE 0x01
#define SLIM_POSTDATA_IS_FILE 0x02
#define SLIM_POSTDATA_IS_SPECIALFILE 0x03

/*
	===the data structure of TPostData::fData===

	example:
		DATA DATA DATA ...

	seriate DATA with no gap between DATAs.

	DATA means one data, for example <input type="text" name="1" value="1">

	===the sequence of DATA===
	
	if(TPostData::fEncoding != multipart){
		name-len name value-len value
	}else{
		if(datatype != file){
			name-len name SLIM_POSTDATA_IS_VALUE value-len value
		}else if(!special){
			// path must be C string
			name-len name SLIM_POSTDATA_IS_FILE value-len value mimetype-len mimetype path-len path
		}else{
			name-len name SLIM_POSTDATA_IS_SPECIALFILE userdata
		}
	}
 */

SLIM_API TPostData
PostData_New(slim_int in_type, slim_int in_encoding)
{
	TPostData obj;
	iTPostData *iobj;
	slim_bool ok;

	SLIM_ASSERT(in_type == SLIM_POSTDATA_TYPE_ONDEMAND || in_type == SLIM_POSTDATA_TYPE_ACTUAL);
	SLIM_ASSERT(in_encoding == SLIM_CONTENT_POST_URLENCODED || in_encoding == SLIM_CONTENT_POST_PLAINTEXT || in_encoding == SLIM_CONTENT_POST_MULTIPART || in_encoding == SLIM_CONTENT_POST_RAW);
	
	obj = (TPostData)slim_handle_alloc(sizeof(iTPostData));
	if(!obj)
		return slim_nil;

	iobj = TPostData_Lock(obj);
	iobj->fFlag = in_type;
	iobj->fEncoding = in_encoding;
	iobj->fDataSize = 0;
	iobj->fData = slim_vhandle_alloc(0);
	iobj->fRefCount = 1;
	iobj->fFetchSpecialFileProc = slim_nil;
	iobj->fDeleteSpecialFileProc = slim_nil;
	ok = iobj->fData ? slim_true : slim_false;
	TPostData_Unlock(obj);
	
	if(ok)
		return obj;

	TPostData_Delete(obj);
	return slim_nil;
}

SLIM_API void
TPostData_Delete(TPostData self)
{
	iTPostData *iself;
	slim_int count;
	
	iself = TPostData_Lock(self);
	iself->fRefCount--;
	count = iself->fRefCount;
	if(count <= 0 && iself->fData)
		slim_vhandle_free(iself->fData);
	TPostData_Unlock(self);
	if(count <= 0)
		slim_handle_free((slim_handle)self);
}

TPostData
TPostData_Duplicate(TPostData self)
{
	iTPostData *iself;

	iself = TPostData_Locate(self);
	SLIM_ASSERT(iself->fRefCount > 0);
	iself->fRefCount++;
	TPostData_Unlocate(self);
	
	return self;
}

slim_bool
TPostData_Equal(TPostData self, TPostData in_another)
{
	iTPostData *iself, *ianother;
	slim_bool b;
	
	if(self == in_another)
		return slim_true;
	
	iself = TPostData_Locate(self);
	ianother = TPostData_Locate(in_another);

	if(iself->fFlag & SLIM_POSTDATA_HAS_FILE)
		b = slim_false;
	else if(iself->fFlag == ianother->fFlag && iself->fEncoding == ianother->fEncoding && iself->fDataSize == ianother->fDataSize){
		if(slim_memcmp(slim_vhandle_locate(iself->fData), slim_vhandle_locate(ianother->fData), iself->fDataSize) == 0)
			b = slim_true;
		else
			b = slim_false;
		slim_vhandle_unlocate(iself->fData);
		slim_vhandle_unlocate(ianother->fData);
	}else{
		b = slim_false;
	}
	
	TPostData_Unlocate(self);
	TPostData_Unlocate(in_another);

	return b;
}

SLIM_API slim_int
TPostData_AppendData(TPostData self, slim_char *in_name, slim_int in_name_len, 
					 slim_char *in_value, slim_int in_value_len)
{
	iTPostData *iself;
	slim_int new_size, err;
	slim_char *dst;

	iself = TPostData_Lock(self);
	SLIM_ASSERT(iself->fRefCount == 1);
	if(iself->fFlag & SLIM_POSTDATA_TYPE_ACTUAL){
		err = SLIM_E_GENERIC;
		goto exit;
	}
	
	new_size = iself->fDataSize + in_name_len + in_value_len + 9;
	
	if(!slim_vhandle_realloc(iself->fData, new_size)){
		err = SLIM_E_NOMEM;
		goto exit;
	}
	
	dst = slim_vhandle_locate(iself->fData);
	dst += iself->fDataSize;
	PostData_WriteOne(&dst, in_name, in_name_len);

	*dst = SLIM_POSTDATA_IS_VALUE;
	dst += 1;
	
	PostData_WriteOne(&dst, in_value, in_value_len);
	slim_vhandle_unlocate(iself->fData);
	
	iself->fDataSize = new_size;
	err = SLIM_E_OK;

 exit:
	TPostData_Unlock(self);
	return err;
}

SLIM_API slim_int
TPostData_AppendFileData(TPostData self, slim_char *in_name, slim_int in_name_len, 
						 slim_char *in_value, slim_int in_value_len, 
						 slim_char *in_mimetype, slim_int in_mimetype_len, 
						 slim_char *in_path, slim_int in_path_len)
{
	iTPostData *iself;
	slim_int new_size, err;
	slim_char *dst;

	iself = TPostData_Lock(self);
	SLIM_ASSERT(iself->fRefCount == 1);
	if (iself->fFlag & SLIM_POSTDATA_TYPE_ACTUAL || 
		(iself->fEncoding != SLIM_CONTENT_POST_MULTIPART && iself->fEncoding != SLIM_CONTENT_POST_RAW)){
		err = SLIM_E_GENERIC;
		goto exit;
	}
	
	new_size = iself->fDataSize + in_name_len + in_value_len + in_path_len + in_mimetype_len + 18;
	
	if(!slim_vhandle_realloc(iself->fData, new_size)){
		err = SLIM_E_NOMEM;
		goto exit;
	}
	
	dst = slim_vhandle_locate(iself->fData);
	dst += iself->fDataSize;

	PostData_WriteOne(&dst, in_name, in_name_len);

	/* to recognize it's file */
	*dst = SLIM_POSTDATA_IS_FILE;
	dst += 1;
	
	PostData_WriteOne(&dst, in_value, in_value_len);
	PostData_WriteOne(&dst, in_mimetype, in_mimetype_len);
	/* path must be C string */
	PostData_WriteLen(&dst, in_path_len + 1);
	PostData_WriteData(&dst, in_path, in_path_len);
	*dst = SLIM_C('\0');
	dst += 1;
	
	slim_vhandle_unlocate(iself->fData);
	
	iself->fDataSize = new_size;
	if(in_path_len > 0)
		iself->fFlag |= SLIM_POSTDATA_HAS_FILE;
	err = SLIM_E_OK;

 exit:
	TPostData_Unlock(self);
	return err;
}

slim_int
TPostData_AppendSpecialFileData(TPostData self, slim_char *in_name, slim_int in_name_len, 
								slim_char *in_value, slim_int in_value_len, 
								slim_char *in_mimetype, slim_int in_mimetype_len, 
								slim_opaque in_userdata, PostData_FetchSpecialFileProc in_fetch, 
								PostData_DeleteSpecialFileProc in_delete)
{
	iTPostData *iself;
	slim_int new_size, err;
	slim_char *dst;

	iself = TPostData_Lock(self);
	
	SLIM_ASSERT(iself->fRefCount == 1);
	SLIM_ASSERT(in_fetch && in_delete);
	SLIM_ASSERT((iself->fFetchSpecialFileProc == slim_nil && iself->fDeleteSpecialFileProc == slim_nil)
							|| (iself->fFetchSpecialFileProc == in_fetch && iself->fDeleteSpecialFileProc == in_delete));
	
	if (iself->fFlag & SLIM_POSTDATA_TYPE_ACTUAL || 
		(iself->fEncoding != SLIM_CONTENT_POST_MULTIPART && iself->fEncoding != SLIM_CONTENT_POST_RAW)){
		err = SLIM_E_GENERIC;
		goto exit;
	}
	
	new_size = iself->fDataSize + in_name_len + in_value_len + in_mimetype_len + sizeof(slim_opaque) + 13;
	
	if(!slim_vhandle_realloc(iself->fData, new_size)){
		err = SLIM_E_NOMEM;
		goto exit;
	}
	
	dst = slim_vhandle_locate(iself->fData);
	dst += iself->fDataSize;

	PostData_WriteOne(&dst, in_name, in_name_len);

	/* to recognize it's special file */
	*dst = SLIM_POSTDATA_IS_SPECIALFILE;
	dst += 1;

	PostData_WriteOne(&dst, in_value, in_value_len);	
	PostData_WriteOne(&dst, in_mimetype, in_mimetype_len);
	PostData_WriteData(&dst, in_userdata, sizeof(slim_opaque));

	slim_vhandle_unlocate(iself->fData);
	
	iself->fDataSize = new_size;
	iself->fFlag |= (SLIM_POSTDATA_HAS_FILE | SLIM_POSTDATA_HAS_SPECIAL_FILE);
	iself->fFetchSpecialFileProc = in_fetch;
	iself->fDeleteSpecialFileProc = in_delete;
	err = SLIM_E_OK;

 exit:
	TPostData_Unlock(self);
	return err;
}

slim_int
TPostData_SetData(TPostData self, slim_char *in_post_data, slim_int in_post_data_len)
{
	iTPostData *iself;
	slim_char *dst;
	slim_int err;
	slim_split_ss ss[2];
	
	iself = TPostData_Lock(self);
	SLIM_ASSERT(iself->fRefCount == 1);
	if(iself->fFlag & SLIM_POSTDATA_TYPE_ONDEMAND || iself->fDataSize != 0){
		err = SLIM_E_GENERIC;
		goto exit;
	}
	
	if(iself->fEncoding == SLIM_CONTENT_POST_MULTIPART){
		SLIM_SPLIT_SS_SET(ss[0], in_post_data, in_post_data_len);
		if(!slim_splbefore_eol(ss)){
			err = SLIM_E_GENERIC;
			goto exit;
		}

		if(ss[1].len < 2 || ss[1].s[0] != SLIM_C('-') || ss[1].s[1] != SLIM_C('-')){
			err =  SLIM_E_INVAL;
			goto exit;
		}
	}

	if(!slim_vhandle_realloc(iself->fData, in_post_data_len)){
		err = SLIM_E_NOMEM;
		goto exit;
	}

	dst = slim_vhandle_locate(iself->fData);
	slim_memcpy(dst, in_post_data, in_post_data_len);
	slim_vhandle_unlocate(iself->fData);
	
	iself->fDataSize = in_post_data_len;
	err =  SLIM_E_OK;

 exit:
	TPostData_Unlock(self);
	return err;
}

SLIM_API slim_int
TPostData_MakeData(TPostData self, slim_vhandle *out_vhdl, slim_int *out_len)
{
	TPostDataCursor *cursor;
	slim_int err, len = 0, tmp;
	slim_char *s;
	slim_vhandle vhdl;

	cursor = TPostData_Cursor(self, SLIM_POSTDATA_BUFFER_SIZE);
	if(!cursor)
		return SLIM_E_NOMEM;

	vhdl = slim_vhandle_alloc(0);
	if(!vhdl){
		TPostDataCursor_Delete(cursor);
		return SLIM_E_NOMEM;
	}
	
	do{
		err = TPostDataCursor_Fetch(cursor);
		if(err != SLIM_E_OK && err != SLIM_E_WOULDBLOCK)
			break;

		tmp = TPostDataCursor_BufferLength(cursor);
		if(!slim_vhandle_realloc(vhdl, len + tmp)){
			err =  SLIM_E_NOMEM;
			break;
		}

		s = slim_vhandle_locate(vhdl);
		s += len;
		slim_memcpy(s, TPostDataCursor_Buffer(cursor), tmp);
		slim_vhandle_unlocate(vhdl);
		len += tmp;
		TPostDataCursor_Consume(cursor, tmp);
	}while(err != SLIM_E_OK);

	TPostDataCursor_Delete(cursor);

	if(err == SLIM_E_OK){
		*out_vhdl = vhdl;
		*out_len = len;
		return SLIM_E_OK;
	}
	slim_vhandle_free(vhdl);
	return err;
}

TPostDataCursor *
TPostData_Cursor(TPostData self, slim_int in_buf_len)
{
	iTPostData *iself;
	TPostDataCursor *cursor;
	slim_split_ss ss[2];

	cursor = slim_memory_alloc(sizeof(TPostDataCursor));
	if(!cursor)
		return slim_nil;

	cursor->fBuffer = slim_memory_alloc(in_buf_len);
	if(!cursor->fBuffer){
		slim_memory_free(cursor);
		return slim_nil;
	}

	iself = TPostData_Lock(self);
	if(iself->fEncoding != SLIM_CONTENT_POST_MULTIPART){
		cursor->fBoundary = slim_nil;
	}else{
		if(iself->fFlag & SLIM_POSTDATA_TYPE_ONDEMAND){
			cursor->fBoundary = slim_inet_make_boundary();
		}else{
			SLIM_SPLIT_SS_SET(ss[0], slim_vhandle_lock(iself->fData), iself->fDataSize);
			if(!slim_splbefore_eol(ss)){
				slim_vhandle_unlock(iself->fData);
				goto err_exit;
			}

			if(ss[1].len >= 2 && ss[1].s[0] == SLIM_C('-') && ss[1].s[1] == SLIM_C('-'))
				cursor->fBoundary = String_NewSS(ss[1].s + 2, ss[1].len - 2);
			else{
				slim_vhandle_unlock(iself->fData);
				goto err_exit;
			}
			slim_vhandle_unlock(iself->fData);
		}
		if(!cursor->fBoundary)
			goto err_exit;
	}
	TPostData_Unlock(self);
	
	cursor->fState = SLIM_POSTDATACUR_ST_START;
	cursor->fPostData = TPostData_Duplicate(self);
	cursor->fPostDataOff = 0;
	cursor->fBufferSize = in_buf_len;
	cursor->fOfflen.off = cursor->fOfflen.len = 0;
	cursor->fFileDesc = -1;
	return cursor;

 err_exit:
	TPostData_Unlock(self);
	slim_memory_free(cursor->fBuffer);
	slim_memory_free(cursor);
	return slim_nil;
}

static void
TPostDataCursor_Init(TPostDataCursor *self)
{
	if(self->fFileDesc >= 0){
		SLIM_ASSERT(slim_false);
		SLIM_LOG_FUNCENTER(Fils, Close, self->fFileDesc, ("(TPostDataCursor Init)"));
		slimFileClosePeer(self->fFileDesc);
		SLIM_LOG_FUNCEXIT((""));
		self->fFileDesc = -1;
	}
	self->fState = SLIM_POSTDATACUR_ST_START;
	self->fPostDataOff = 0;
	self->fOfflen.off = self->fOfflen.len = 0;
}

static slim_int TPostDataCursor_FetchMultipart(TPostDataCursor *, iTPostData *, slim_char *, slim_char **, slim_char **, slim_bool, slim_bool);

void
TPostDataCursor_Delete(TPostDataCursor *self)
{
	iTPostData *ipost;
	slim_char *src, *src_head, *dst;
	slim_int err;
	
	ipost = TPostData_Lock(self->fPostData);
	if(ipost->fFlag & SLIM_POSTDATA_HAS_SPECIAL_FILE){
		TPostDataCursor_Init(self);
		src_head = slim_vhandle_lock(ipost->fData);
		src = src_head + self->fPostDataOff;
		dst = TPostDataCursor_Buffer(self);
		err = TPostDataCursor_FetchMultipart(self, ipost, src_head, &src, &dst, slim_false, slim_true);
		if(err != SLIM_E_OK){
			SLIM_ASSERT(slim_false);
		}
		slim_vhandle_unlock(ipost->fData);
	}
	TPostData_Unlock(self->fPostData);
	TPostData_Delete(self->fPostData);
	
	if(self->fBuffer)
		slim_memory_free(self->fBuffer);
	if(self->fFileDesc >= 0) {
		SLIM_LOG_FUNCENTER(File, Close, self->fFileDesc, ("(TPostDataCursor Delete)"));
		slimFileClosePeer(self->fFileDesc);
		SLIM_LOG_FUNCEXIT((""));
	}
	if(self->fBoundary)
		TString_Delete(self->fBoundary);
	slim_memory_free(self);
}

#define PostDataCursor_WriteEqual(s) ((*(s))[0] = SLIM_C('='), (*(s)) += 1)
#define PostDataCursor_WriteAnd(s) ((*(s))[0] = SLIM_C('&'), (*(s)) += 1)
#define PostDataCursor_WritePlus(s) ((*(s))[0] = SLIM_C('+'), (*(s)) += 1)
#define PostDataCursor_WritePercent(s) ((*(s))[0] = SLIM_C('%'), (*(s)) += 1)
#define PostDataCursor_WriteDoubleQuote(s) ((*(s))[0] = SLIM_C('"'), (*(s)) += 1)
#define PostDataCursor_WriteSpace(s) ((*(s))[0] = SLIM_C(' '), (*(s)) += 1)
#define PostDataCursor_WriteCRLF(s) ((*(s))[0] = SLIM_C('\r'), (*(s))[1] = SLIM_C('\n'), (*(s)) += 2)
#define PostDataCursor_WriteEscapedCRLF(s) ((*(s))[0] = (*(s))[3] = SLIM_C('%'), (*(s))[1] = (*(s))[4] = SLIM_C('0'), (*(s))[2] = SLIM_C('D'), (*(s))[5] = SLIM_C('A'), (*(s)) += 6)
#define PostDataCursor_WriteDoubleHyphen(s) ((*(s))[0] = SLIM_C('-'), (*(s))[1] = SLIM_C('-'), (*(s)) += 2)
#define PostDataCursor_ReadOne(src, len) (*(len) = SLIM_PEEK_32_BE_UA(*(src)), *(src) += 4)
#define PostDataCursor_WriteOne(dst, src, len) (slim_memcpy(*(dst), *(src), (len)), *(dst) += (len), *(src) += (len))
#define TPostDataCursor_RemainBufferLength(self, dst) ((self)->fBufferSize - ((dst) - (self)->fBuffer))
#define TPostDataCursor_IsWritable(self, dst, len) ((len) < TPostDataCursor_RemainBufferLength((self), (dst)))

static slim_int
PostDataCursor_WriteEscapeSS(slim_char **inout_dst, slim_char **inout_src, slim_int *inout_len, slim_int in_remain)
{
	slim_char *src, *src_end, *dst, *dst_end;
	slim_int len, tmp, err;
	slim_char c;

	src = *inout_src;
	dst = *inout_dst;
	len = *inout_len;
	src_end = src + len;
	dst_end = dst + in_remain - 1; /* '- 1' for speeding up */
	err = SLIM_E_OK;
	
	while(src < src_end && dst < dst_end){
		/* dst remains at least 2 bytes,
			 so it need to check only if writing greater than 2 bytes */
		c = *src;
		if(slim_isform_no_encode(c)){
			*dst = c;
			dst++;
		}else if(c == SLIM_C(' ')) {
			PostDataCursor_WritePlus(&dst);
		}else if(c == SLIM_C('\r')){
			if(dst + 6 <= dst_end){
				PostDataCursor_WriteEscapedCRLF(&dst);
				if(*(src + 1) == SLIM_C('\n')){
					src++;
				}
			}else{
				break;
			}
		}else if(c == SLIM_C('\n')){
			if(dst + 6 <= dst_end){
				PostDataCursor_WriteEscapedCRLF(&dst);
			}else{
				break;
			}
		}else{
			tmp = slim_format_uintX(slim_nil, c, 16, SLIM_C('0'), 2, slim_true);
			if(dst + tmp <= dst_end){
				PostDataCursor_WritePercent(&dst);
				dst += slim_format_uintX(dst, c, 16, SLIM_C('0'), 2, slim_true);
			}else{
				break;
			}
		}
		src++;
	}
	if(src < src_end)
		err = SLIM_E_WOULDBLOCK;
	
	*inout_src = src;
	*inout_dst = dst;
	*inout_len = src_end - src;
	
	return err;
}

static slim_int
PostDataCursor_LengthEscapeSS(slim_char *inout_src, slim_int in_len)
{
	/* similar to PostDataCursor_WriteEscapeSS */
	/* but just mesure the length of escaped string */
	slim_char *src;
	slim_int i, len;
	slim_char c;

	src = inout_src;
	i = len = 0;
	
	while(i < in_len){
		c = *src;
		if(slim_isform_no_encode(c) || c == SLIM_C(' ')){
			len++;
		}else if(c == SLIM_C('\r')){
			len += 6;
			if(*(src + 1) == SLIM_C('\n')){
				src++;
				i++;
			}
		}else if(c == SLIM_C('\n')){
			len += 6;
		}else{
			len += slim_format_uintX(slim_nil, c, 16, SLIM_C('0'), 2, slim_true) + 1;
		}
		src++;
		i++;
	}
	
	return len;
}

static slim_int
PostDataCursor_WriteSS(slim_char **inout_dst, slim_char **inout_src, slim_int *inout_len, slim_int in_remain)
{
	slim_int limit, err;

	if(*inout_len < in_remain){
		limit = *inout_len;
		err = SLIM_E_OK;
	}else{
		limit = in_remain;
		err = SLIM_E_WOULDBLOCK;
	}
	
	slim_memcpy(*inout_dst, *inout_src, limit);
	*inout_src += limit;
	*inout_dst += limit;
	*inout_len -= limit;
	return err;
}

static slim_int
TPostDataCursor_FetchURLEncoded(TPostDataCursor *self, iTPostData *inout_ipost, slim_char *in_src_head, slim_char **inout_src, slim_char **inout_dst, slim_bool in_write)
{
	slim_char *src, *dst;
	slim_int err, state;
	
	SLIM_INT_UNINITIALIZE(err);

	src = *inout_src;
	dst = *inout_dst;
	state = self->fState;
	do{
		switch(state){
		case SLIM_POSTDATACUR_ST_START:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_START"));
			if(inout_ipost->fDataSize <= 0){
				state = SLIM_POSTDATACUR_ST_END;
				goto end;
			}
			
			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_URL_NAME_WRITE;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_URL_NAME_WRITE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_URL_NAME_WRITE"));
			if(in_write){
				err = PostDataCursor_WriteEscapeSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += PostDataCursor_LengthEscapeSS(src, self->fLen);
				src += self->fLen;
			}
			
			state = SLIM_POSTDATACUR_ST_URL_NAME_END;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_URL_NAME_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_URL_NAME_END"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 1)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteEqual(&dst);
			}else{
				dst++;
			}
			
			self->fType = *src++;
			SLIM_ASSERT(self->fType == SLIM_POSTDATA_IS_VALUE);

			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_URL_VALUE_WRITE;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_URL_VALUE_WRITE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_URL_VALUE_WRITE"));
			if(in_write){
				err = PostDataCursor_WriteEscapeSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += PostDataCursor_LengthEscapeSS(src, self->fLen);
				src += self->fLen;
			}
			
			state = SLIM_POSTDATACUR_ST_URL_VALUE_END;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_URL_VALUE_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_URL_VALUE_END"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 1)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteAnd(&dst);
			}else{
				dst++;
			}
			
			if(src - in_src_head < inout_ipost->fDataSize){
				PostDataCursor_ReadOne(&src, &self->fLen);
				state = SLIM_POSTDATACUR_ST_URL_NAME_WRITE;
				break;
			}
			dst--; /* remove last '&' */
			state = SLIM_POSTDATACUR_ST_END;
				
			/* fall through */
		case SLIM_POSTDATACUR_ST_END:
		end:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_END"));
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto exit;
		}
	}while(state != SLIM_POSTDATACUR_ST_END);
 exit:
	*inout_src = src;
	*inout_dst = dst;
	self->fState = state;
	return err;
}

static slim_int
TPostDataCursor_FetchPlain(TPostDataCursor *self, iTPostData *inout_ipost, slim_char *in_src_head, slim_char **inout_src, slim_char **inout_dst, slim_bool in_write)
{
	slim_char *src, *dst;
	slim_int err, state;
	
	SLIM_INT_UNINITIALIZE(err);

	src = *inout_src;
	dst = *inout_dst;
	state = self->fState;
	do{
		switch(state){
		case SLIM_POSTDATACUR_ST_START:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_START"));
			if(inout_ipost->fDataSize <= 0){
				state = SLIM_POSTDATACUR_ST_END;
				goto end;
			}
			
			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_PLAIN_NAME_WRITE;

			/* fall through */
		case SLIM_POSTDATACUR_ST_PLAIN_NAME_WRITE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_PLAIN_NAME_WRITE"));
			if(in_write){
				err = PostDataCursor_WriteSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += self->fLen;
				src += self->fLen;
			}
			
			state = SLIM_POSTDATACUR_ST_PLAIN_NAME_END;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_PLAIN_NAME_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_PLAIN_NAME_END"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 1)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteEqual(&dst);
			}else{
				dst++;
			}
			
			self->fType = *src++;
			SLIM_ASSERT(self->fType == SLIM_POSTDATA_IS_VALUE);

			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_PLAIN_VALUE_WRITE;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_PLAIN_VALUE_WRITE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_PLAIN_VALUE_WRITE"));
			if(in_write){
				err = PostDataCursor_WriteSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += self->fLen;
				src += self->fLen;
			}
			
			state = SLIM_POSTDATACUR_ST_PLAIN_VALUE_END;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_PLAIN_VALUE_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_PLAIN_VALUE_END"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 2)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteCRLF(&dst);
			}else{
				dst += 2;
			}

			if(src - in_src_head < inout_ipost->fDataSize){
				PostDataCursor_ReadOne(&src, &self->fLen);
				state = SLIM_POSTDATACUR_ST_PLAIN_NAME_WRITE;
				break;
			}
			state = SLIM_POSTDATACUR_ST_END;

			/* fall through */
		case SLIM_POSTDATACUR_ST_END:
		end:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_END"));
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto exit;
		}
	}while(state != SLIM_POSTDATACUR_ST_END);
 exit:
	*inout_src = src;
	*inout_dst = dst;
	self->fState = state;
	return err;
}

static slim_int
TPostDataCursor_FetchMultipart(TPostDataCursor *self, iTPostData *inout_ipost, slim_char *in_src_head, slim_char **inout_src, slim_char **inout_dst, slim_bool in_write, slim_bool in_delete)
{
	slim_char *src, *dst, *s;
	slim_int err, len, tmp_len, state;

	SLIM_INT_UNINITIALIZE(err);
	SLIM_INT_UNINITIALIZE(len);
	SLIM_INT_UNINITIALIZE(tmp_len);

	src = *inout_src;
	dst = *inout_dst;
	state = self->fState;
	do{
		switch(state){
		case SLIM_POSTDATACUR_ST_START:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_START"));
			if(inout_ipost->fDataSize <= 0){
				state = SLIM_POSTDATACUR_ST_END;
				goto end;
			}
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_DELIMITER:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_DELIMITER"));
			s = TString_Locate(self->fBoundary);
			len = slim_strlen(s);
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, len + 4)){
					TString_Unlocate(self->fBoundary);
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
			
				PostDataCursor_WriteDoubleHyphen(&dst);
				slim_memcpy(dst, s, len);
				dst += len;
				PostDataCursor_WriteCRLF(&dst);
			}else{
				dst += len + 4;
			}
			
			TString_Unlocate(self->fBoundary);
			state = SLIM_POSTDATACUR_ST_MIME_DISPOSITION;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_DISPOSITION:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_DISPOSITION"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, SLIM_TKLEN_HPHDR_Content_Disposition_ + 18)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
			
				slim_memcpy(dst, SLIM_TKNAM_HPHDR_Content_Disposition_, SLIM_TKLEN_HPHDR_Content_Disposition_);
				dst += SLIM_TKLEN_HPHDR_Content_Disposition_;
				
				slim_memcpy(dst, SLIM_T(" form-data; name=\""), 18);
				dst += 18;
			}else{
				dst += SLIM_TKLEN_HPHDR_Content_Disposition_ + 18;
			}

			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_MIME_NAME_WRITE;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_NAME_WRITE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_NAME_WRITE"));
			if(in_write){
				err = PostDataCursor_WriteSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += self->fLen;
				src += self->fLen;
			}
			
			state = SLIM_POSTDATACUR_ST_MIME_NAME_END;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_NAME_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_NAME_END"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 1)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteDoubleQuote(&dst);
			}else{
				dst++;
			}
				
			/* check whether it's file */
			self->fType = *src;
			src += 1;
			if(self->fType != SLIM_POSTDATA_IS_VALUE){
				state = SLIM_POSTDATACUR_ST_MIME_FNAME;
				break;
			}
			state = SLIM_POSTDATACUR_ST_MIME_HEADEREND;

			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_HEADEREND:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_HEADEREND"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 4)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
			
				PostDataCursor_WriteCRLF(&dst);
				PostDataCursor_WriteCRLF(&dst);
			}else{
				dst += 4;
			}
			
			if(self->fType == SLIM_POSTDATA_IS_FILE){
				state = SLIM_POSTDATACUR_ST_MIME_READFILE;
				break;
			}else if(self->fType == SLIM_POSTDATA_IS_SPECIALFILE){
				state = SLIM_POSTDATACUR_ST_MIME_READFILE_SPECIAL;
				break;
			}
			
			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_MIME_VALUE;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_VALUE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_VALUE"));
			if(in_write){
				err = PostDataCursor_WriteSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += self->fLen;
				src += self->fLen;
			}
			
			state = SLIM_POSTDATACUR_ST_MIME_BODYEND;

			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_BODYEND:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_BODYEND"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 2)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
			
				PostDataCursor_WriteCRLF(&dst);
			}else{
				dst += 2;
			}
			
			if(src - in_src_head < inout_ipost->fDataSize){
				state = SLIM_POSTDATACUR_ST_MIME_DELIMITER;
				break;
			}
			state = SLIM_POSTDATACUR_ST_MIME_CLOSEDELIMITER;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_CLOSEDELIMITER:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_CLOSEDELIMITER"));
			s = TString_Locate(self->fBoundary);
			len = slim_strlen(s);
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, len + 6)){
					TString_Unlocate(self->fBoundary);
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteDoubleHyphen(&dst);
				slim_memcpy(dst, s, len);
				dst += len;
				PostDataCursor_WriteDoubleHyphen(&dst);
				PostDataCursor_WriteCRLF(&dst);
			}else{
				dst += len + 6;
			}
			
			TString_Unlocate(self->fBoundary);
			state = SLIM_POSTDATACUR_ST_END;

			/* fall through */
		case SLIM_POSTDATACUR_ST_END:
		end:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_END"));
			err = SLIM_E_OK;
			break;
			
		case SLIM_POSTDATACUR_ST_MIME_FNAME:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_FNAME"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 12)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				slim_memcpy(dst, SLIM_T("; filename=\""), 12);
				dst += 12;
			}else{
				dst += 12;
			}
			
			PostDataCursor_ReadOne(&src, &self->fLen);
			state = SLIM_POSTDATACUR_ST_MIME_FNAME_WRITE;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_FNAME_WRITE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_FNAME_WRITE"));
			if(in_write){
				err = PostDataCursor_WriteSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if(err != SLIM_E_OK)
					goto exit;
			}else{
				dst += self->fLen;
				src += self->fLen;
			}

			state = SLIM_POSTDATACUR_ST_MIME_FNAME_END;
			
			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_FNAME_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_FNAME_END"));
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, 3)){
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
				
				PostDataCursor_WriteDoubleQuote(&dst);
				PostDataCursor_WriteCRLF(&dst);
			}else{
				dst += 3;
			}
			
			state = SLIM_POSTDATACUR_ST_MIME_MIMETYPE;

			/* fall through */
		case SLIM_POSTDATACUR_ST_MIME_MIMETYPE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_MIMETYPE"));
			PostDataCursor_ReadOne(&src, &len);
			if(len > 0)
				tmp_len = len;
			else
				tmp_len = SLIM_TKLEN_MIME_application_octet_stream;
			
			if(in_write){
				if(!TPostDataCursor_IsWritable(self, dst, tmp_len + SLIM_TKLEN_HPHDR_Content_Type_ + 1)){
					src -= 4;
					err = SLIM_E_WOULDBLOCK;
					goto exit;
				}
			
				slim_memcpy(dst, SLIM_TKNAM_HPHDR_Content_Type_, SLIM_TKLEN_HPHDR_Content_Type_);
				dst += SLIM_TKLEN_HPHDR_Content_Type_;
				PostDataCursor_WriteSpace(&dst);
			}else{
				dst += tmp_len + SLIM_TKLEN_HPHDR_Content_Type_ + 1;
			}
			
			if(len > 0){
				if(in_write){
					PostDataCursor_WriteOne(&dst, &src, len);
				}else{
					src += len;
				}
			}else{
				/* use default MIME type if not specified */
				if(in_write){
					slim_memcpy(dst, SLIM_TKNAM_MIME_application_octet_stream, SLIM_TKLEN_MIME_application_octet_stream);
					dst += SLIM_TKLEN_MIME_application_octet_stream;
				}
			}
			state = SLIM_POSTDATACUR_ST_MIME_HEADEREND;
			break;
			
		case SLIM_POSTDATACUR_ST_MIME_READFILE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_READFILE"));
			if(self->fFileDesc == -1){
				/* file is not opened */
				PostDataCursor_ReadOne(&src, &len);
				if(len > 1) /* 1 means null character only */ {
					SLIM_LOG_FUNCENTER(File, Open, 0, ("readopen %s (TPostDataCursor FetchMultipart)", src));
					self->fFileDesc = slimFileOpenPeer(src, SLIM_STREAM_READ);
					SLIM_LOG_FUNCEXIT(("ret=%d", self->fFileDesc));
				}
				src += len;
				if(self->fFileDesc == -1){
					/* Some browsers send forms even if there is no file. */
					state = SLIM_POSTDATACUR_ST_MIME_BODYEND;
					break;
				}
			}
			
			if(in_write){
				for (;;){
					tmp_len = TPostDataCursor_RemainBufferLength(self, dst);
					if(tmp_len <= 0){
						err = SLIM_E_WOULDBLOCK;
						goto exit;
					}

					SLIM_LOG_FUNCENTER(File, Read, self->fFileDesc, ("size=%d (TPostDataCursor FetchMultipart)", tmp_len));
					len = slimFileReadPeer(self->fFileDesc, dst, tmp_len);
					SLIM_LOG_FUNCEXIT(("ret=%d", len));
					if(len <= 0){
						SLIM_LOG_FUNCENTER(File, Close, self->fFileDesc, ("(TPostDataCursor FetchMultipart)"));
						slimFileClosePeer(self->fFileDesc);
						SLIM_LOG_FUNCEXIT((""));
						self->fFileDesc = -1;
						state = SLIM_POSTDATACUR_ST_MIME_BODYEND;
						break;
					}
					dst += len;
				}
			}else{
				SLIM_LOG_FUNCENTER(File, Seek, self->fFileDesc, ("(TPostDataCursor FetchMultipart)"));
				len = slimFileSeekPeer(self->fFileDesc, 0, SLIM_SEEK_END);
				SLIM_LOG_FUNCEXIT(("ret=%d", len));
				if(len < 0){
					err = SLIM_E_GENERIC;
					goto exit;
				}

				dst += len;
				SLIM_LOG_FUNCENTER(File, Close, self->fFileDesc, ("(TPostDataCursor FetchMultipart)"));
				slimFileClosePeer(self->fFileDesc);
				SLIM_LOG_FUNCEXIT((""));
				self->fFileDesc = -1;
				state = SLIM_POSTDATACUR_ST_MIME_BODYEND;
			}
			break;
			
		case SLIM_POSTDATACUR_ST_MIME_READFILE_SPECIAL:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_MIME_READFILE_SPECIAL"));
			if(in_write){
				for (;;){
					tmp_len = TPostDataCursor_RemainBufferLength(self, dst);
					if(tmp_len <= 0){
						err = SLIM_E_WOULDBLOCK;
						goto exit;
					}
					
					if(!inout_ipost->fFetchSpecialFileProc((slim_opaque)src, dst, tmp_len, &len, in_write)){
						err = SLIM_E_GENERIC;
						goto exit;
					}
					
					if(len <= 0){
						src += sizeof(slim_opaque);
						state = SLIM_POSTDATACUR_ST_MIME_BODYEND;
						break;
					}
					dst += len;
				}
			}else{
				len = 0;
				tmp_len = 0;
				if(in_delete){
					inout_ipost->fDeleteSpecialFileProc((slim_opaque)src);
				}else if(!inout_ipost->fFetchSpecialFileProc((slim_opaque)src, dst, tmp_len, &len, in_write)){
					err = SLIM_E_GENERIC;
					goto exit;
				}

				dst += len;
				src += sizeof(slim_opaque);
				state = SLIM_POSTDATACUR_ST_MIME_BODYEND;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto exit;
		}
	}while(state != SLIM_POSTDATACUR_ST_END);
 exit:
	*inout_src = src;
	*inout_dst = dst;
	self->fState = state;
	return err;
}

static slim_int
TPostDataCursor_FetchRaw(TPostDataCursor *self, iTPostData *inout_ipost, slim_char *in_src_head,
						 slim_char **inout_src, slim_char **inout_dst, slim_bool in_write)
{
	slim_char *src, *dst;
	slim_int err, state;
	slim_int len, tmp_len;
	slim_bool do_continue = slim_true;

	SLIM_INT_UNINITIALIZE(err);

	src = *inout_src;
	dst = *inout_dst;
	state = self->fState;
	while (do_continue) {
		switch (state) {
		case SLIM_POSTDATACUR_ST_START:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_START"));
			if (inout_ipost->fDataSize <= 0) {
				state = SLIM_POSTDATACUR_ST_END;
				break;
			}

			PostDataCursor_ReadOne(&src, &self->fLen);	/* Skip name field */
			src += self->fLen;
			self->fType = *src++;
			if (self->fType == SLIM_POSTDATA_IS_VALUE) {
				state = SLIM_POSTDATACUR_ST_RAW_READVALUE;
				PostDataCursor_ReadOne(&src, &self->fLen);
			} else if (self->fType == SLIM_POSTDATA_IS_FILE) {
				state = SLIM_POSTDATACUR_ST_RAW_READFILE;
				PostDataCursor_ReadOne(&src, &self->fLen);	/* Skip value field */
				src += self->fLen;
				PostDataCursor_ReadOne(&src, &self->fLen);	/* Skip MIME type field */
				src += self->fLen;
				PostDataCursor_ReadOne(&src, &self->fLen);
			} else {
				err = SLIM_E_INVAL;
				do_continue = slim_false;
			}
			break;
		case SLIM_POSTDATACUR_ST_RAW_READVALUE:
			if (in_write) {
				err = PostDataCursor_WriteSS(&dst, &src, &self->fLen, TPostDataCursor_RemainBufferLength(self, dst));
				if (err != SLIM_E_OK)
					goto exit;
			} else {
				dst += self->fLen;
				src += self->fLen;
			}
			state = SLIM_POSTDATACUR_ST_END;
			break;
		case SLIM_POSTDATACUR_ST_RAW_READFILE:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_RAW_READ"));
			if (self->fFileDesc == -1) {
				if (self->fLen > 1) /* 1 means null character only */ {
					SLIM_LOG_FUNCENTER(File, Open, 0, ("readopen %s (TPostDataCursor FetchRaw)", src));
					self->fFileDesc = slimFileOpenPeer(src, SLIM_STREAM_READ);
					SLIM_LOG_FUNCEXIT(("ret=%d", self->fFileDesc));
				}
				src += self->fLen;
				if (self->fFileDesc == -1) {
					/* Some browsers send forms even if there is no file. */
					state = SLIM_POSTDATACUR_ST_END;
					break;
				}
			}
			
			if (in_write) {
				for (;;) {
					tmp_len = TPostDataCursor_RemainBufferLength(self, dst);
					if (tmp_len <= 0) {
						err = SLIM_E_WOULDBLOCK;
						goto exit;
					}
					
					SLIM_LOG_FUNCENTER(File, Read, self->fFileDesc, ("size=%d (TPostDataCursor FetchRaw)", tmp_len));
					len = slimFileReadPeer(self->fFileDesc, dst, tmp_len);
					SLIM_LOG_FUNCEXIT(("ret=%d", len));
					if (len <= 0) {
						SLIM_LOG_FUNCENTER(File, Close, self->fFileDesc, ("(TPostDataCursor FetchRaw)"));
						slimFileClosePeer(self->fFileDesc);
						SLIM_LOG_FUNCEXIT((""));
						self->fFileDesc = -1;
						state = SLIM_POSTDATACUR_ST_END;
						break;
					}
					dst += len;
				}
			} else {
				SLIM_LOG_FUNCENTER(File, Seek, self->fFileDesc, ("(TPostDataCursor FetchRaw)"));
				len = slimFileSeekPeer(self->fFileDesc, 0, SLIM_SEEK_END);
				SLIM_LOG_FUNCEXIT(("ret=%d", len));
				if (len < 0) {
					err = SLIM_E_GENERIC;
					goto exit;
				}

				dst += len;
				SLIM_LOG_FUNCENTER(File, Close, self->fFileDesc, ("(TPostDataCursor FetchRaw)"));
				slimFileClosePeer(self->fFileDesc);
				SLIM_LOG_FUNCEXIT((""));
				self->fFileDesc = -1;
				state = SLIM_POSTDATACUR_ST_END;
			}
			break;
		case SLIM_POSTDATACUR_ST_END:
			SLIM_POSTDATA_DP(("state : SLIM_POSTDATACUR_ST_END"));
			err = SLIM_E_OK;
			do_continue = slim_false;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			do_continue = slim_false;
		}
	}

 exit:
	*inout_src = src;
	*inout_dst = dst;
	self->fState = state;
	return err;
}

slim_int
TPostDataCursor_Fetch(TPostDataCursor *self)
{
	iTPostData *ipost;
	slim_int err, len;
	slim_char *src_head, *src, *dst;

	if(self->fOfflen.len == 0)
		self->fOfflen.off = 0;
	
	ipost = TPostData_Lock(self->fPostData);
	src_head = slim_vhandle_lock(ipost->fData);
	src = src_head + self->fPostDataOff;
	dst = TPostDataCursor_Buffer(self) + TPostDataCursor_BufferLength(self);

	if(ipost->fFlag & SLIM_POSTDATA_TYPE_ACTUAL){
		len = TPostDataCursor_RemainBufferLength(self, dst);
		if(len > ipost->fDataSize - self->fPostDataOff){
			len = ipost->fDataSize - self->fPostDataOff;
		}
		
		slim_memcpy(dst, src, len);
		src += len;
		dst += len;
		if(src - src_head < ipost->fDataSize){
			err = SLIM_E_WOULDBLOCK;
		}else{
			err = SLIM_E_OK;
		}
	}else{
		switch(ipost->fEncoding){
		case SLIM_CONTENT_POST_URLENCODED:
			err = TPostDataCursor_FetchURLEncoded(self, ipost, src_head, &src, &dst, slim_true);
			break;
		case SLIM_CONTENT_POST_MULTIPART:
			err = TPostDataCursor_FetchMultipart(self, ipost, src_head, &src, &dst, slim_true, slim_false);
			break;
		case SLIM_CONTENT_POST_PLAINTEXT:
			err = TPostDataCursor_FetchPlain(self, ipost, src_head, &src, &dst, slim_true);
			break;
		case SLIM_CONTENT_POST_RAW:
			err = TPostDataCursor_FetchRaw(self, ipost, src_head, &src, &dst, slim_true);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
		}
	}

	self->fOfflen.len = dst - self->fBuffer - self->fOfflen.off;
	if(self->fOfflen.off + self->fOfflen.len > self->fBufferSize){
		SLIM_ASSERT(slim_false);
		self->fOfflen.len = self->fBufferSize - self->fOfflen.off;
	}
	self->fPostDataOff = src - src_head;
	slim_vhandle_unlock(ipost->fData);
	TPostData_Unlock(self->fPostData);
	return err;
}

slim_int
TPostDataCursor_MeasureLength(TPostDataCursor *self)
{
	iTPostData *ipost;
	slim_int err, len;
	slim_char *src_head, *src, *dst;

	TPostDataCursor_Init(self);
	
	ipost = TPostData_Lock(self->fPostData);
	src = src_head = slim_vhandle_lock(ipost->fData);
	dst = TPostDataCursor_Buffer(self);

	if(ipost->fFlag & SLIM_POSTDATA_TYPE_ACTUAL){
		len = ipost->fDataSize;
		err = SLIM_E_OK;
	}else{
		switch(ipost->fEncoding){
		case SLIM_CONTENT_POST_URLENCODED:
			err = TPostDataCursor_FetchURLEncoded(self, ipost, src_head, &src, &dst, slim_false);
			break;
		case SLIM_CONTENT_POST_MULTIPART:
			err = TPostDataCursor_FetchMultipart(self, ipost, src_head, &src, &dst, slim_false, slim_false);
			break;
		case SLIM_CONTENT_POST_PLAINTEXT:
			err = TPostDataCursor_FetchPlain(self, ipost, src_head, &src, &dst, slim_false);
			break;
		case SLIM_CONTENT_POST_RAW:
			err = TPostDataCursor_FetchRaw(self, ipost, src_head, &src, &dst, slim_false);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
		}

		len = dst - self->fBuffer;
	}
	
	slim_vhandle_unlock(ipost->fData);
	TPostData_Unlock(self->fPostData);
	TPostDataCursor_Init(self);

	if(err == SLIM_E_OK)
		return len;
	return -1;
}

void
TPostDataCursor_Consume(TPostDataCursor *self, slim_int in_len)
{
	SLIM_ASSERT(self->fOfflen.off + self->fOfflen.len <= self->fBufferSize);
	
	if(in_len < 0){
		SLIM_ASSERT(slim_false);
		return;
	}else if(in_len > TPostDataCursor_BufferLength(self)){
		SLIM_ASSERT(slim_false);
		in_len = TPostDataCursor_BufferLength(self);
	}
	
	self->fOfflen.off += in_len;
	self->fOfflen.len -= in_len;

	if(self->fOfflen.len <= in_len){
		slim_memmove(self->fBuffer, TPostDataCursor_Buffer(self), TPostDataCursor_BufferLength(self));
		self->fOfflen.off = 0;
	}
}
