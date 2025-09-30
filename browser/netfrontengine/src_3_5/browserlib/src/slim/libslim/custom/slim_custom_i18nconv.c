/*
	slim_custom_i18nconv.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <libslim/custom/i18ncust.h>
#include <libslim/custom/i18ncrsl.h>

static slim_int
TI18NString_RequiredConvertBufLen(TI18NString *self, slim_int *out_read_len, slim_int in_dest_enc)
{
	slim_int chars, max_bytes;

	max_bytes = TCharSetInfo_MaxLength(CharSetInfo_IDToInfo(in_dest_enc));
	if(max_bytes == 0)
		return SLIM_E_NOTFOUND;
	*out_read_len = TI18NString_Bytes(self);
	chars = TI18NString_Chars(self);
	return max_bytes * chars;
}

static slim_int
TI18NString_ConvertEncoding(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int written_len;
	I18NConvertEncodingProc proc;
	slim_split_ss ss;
	TI18NString tmp_str;

	SLIM_ASSERT(TCharSetInfo_LangSet(self->fCharSetInfo) != SLIM_I18N_LANGSET_ANON);
	SLIM_ASSERT(TCharSetInfo_LangSet(CharSetInfo_IDToInfo(in_dest_charset)) != SLIM_I18N_LANGSET_ANON);
	SLIM_ASSERT(TCharSetInfo_LangSet(self->fCharSetInfo) == TCharSetInfo_LangSet(CharSetInfo_IDToInfo(in_dest_charset)));

	proc = Custom_FindI18NConvertEncodingProc(TCharSetInfo_LangSet(self->fCharSetInfo));

	if(!proc){
		TI18NString_Init(&tmp_str, TI18NString_String(self), TI18NString_Bytes(self), in_dest_charset);
		return TI18NString_Trim(&tmp_str, out_read_len, out_buf);
	}

	SLIM_SPLIT_SS_SET(ss, TI18NString_String(self), TI18NString_Bytes(self));
	written_len = (*proc)(out_buf, &ss, in_dest_charset, TI18NString_CharSet(self));
	*out_read_len = ss.len;
	return written_len;
}

static slim_int TI18NString_ConvertVia(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset, slim_int *in_medi_enc, slim_int in_step);

#define TI18NString_ConvertFromUCS(self,rl,ob,dc) slimUCSConvFromUCSCustom(TI18NString_String((self)), TI18NString_Bytes((self)), TI18NString_CharSet((self)), (ob), (dc), (rl))
#define TI18NString_ConvertToUCS(self,rl,ob,dc) slimUCSConvToUCSCustom(TI18NString_String((self)), TI18NString_Bytes((self)), TI18NString_CharSet((self)), (ob), (dc), (rl))

static slim_int
TI18NString_ConvertFromOrToUCS(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int src_enc0, src_enc, dest_enc0, dest_enc, via[2], step = 0;

	src_enc0 = TI18NString_CharSet(self);
	dest_enc0 = in_dest_charset;
	src_enc = src_enc0;
	dest_enc = dest_enc0;

	slimUCSSupportedEncodingCustom(&src_enc, &dest_enc);
	if(src_enc == SLIM_CHARSET_UNKNOWN || dest_enc == SLIM_CHARSET_UNKNOWN) {
		*out_read_len = TI18NString_Bytes(self);
		return 0;
	}

	if(src_enc != src_enc0){
		via[step] = src_enc;
		step++;
	}
	if(dest_enc != dest_enc0){
		via[step] = dest_enc;
		step++;
	}			

	if(step == 0){
		if(CharSetInfo_GetLangSet(in_dest_charset) == SLIM_I18N_LANGSET_UNIVERSAL){
			return TI18NString_ConvertToUCS(self, out_read_len, out_buf, in_dest_charset);
		}else{
			return TI18NString_ConvertFromUCS(self, out_read_len, out_buf, in_dest_charset);
		}
	}

	return TI18NString_ConvertVia(self, out_read_len, out_buf, in_dest_charset, via, step);
}

static slim_int
TI18NString_ConvertInterMBCS(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int ucs_encoding, via[4], src_enc, dest_enc, step = 0;

	ucs_encoding = slimUCSGetPreferredEncodingCustom();

	src_enc = TI18NString_CharSet(self);
	dest_enc = ucs_encoding;
	slimUCSSupportedEncodingCustom(&src_enc, &dest_enc);
	if(src_enc == SLIM_CHARSET_UNKNOWN || dest_enc == SLIM_CHARSET_UNKNOWN) {
		*out_read_len = TI18NString_Bytes(self);
		return 0;
	}

	if(src_enc != TI18NString_CharSet(self)){
		via[step] = src_enc;
		step++;
	}
	
	via[step] = dest_enc;
	step++;

	src_enc = dest_enc;
	dest_enc = in_dest_charset;
	slimUCSSupportedEncodingCustom(&src_enc, &dest_enc);
	if(src_enc == SLIM_CHARSET_UNKNOWN || dest_enc == SLIM_CHARSET_UNKNOWN) {
		*out_read_len = TI18NString_Bytes(self);
		return 0;
	}

	if(src_enc != via[step-1]){
		/* Ugh! should not be caused */
		via[step] = src_enc;
		step++;
	}
	if(dest_enc != in_dest_charset){
		via[step] = dest_enc;
		step++;
	}

	return TI18NString_ConvertVia(self, out_read_len, out_buf, in_dest_charset, via, step);
}

static slim_int
TI18NString_Convert0(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int src_lang, dest_lang;

	src_lang = TCharSetInfo_LangSet(self->fCharSetInfo);
	dest_lang = CharSetInfo_GetLangSet(in_dest_charset);
	if(src_lang != SLIM_I18N_LANGSET_ANON && dest_lang != SLIM_I18N_LANGSET_ANON && src_lang == dest_lang){
		return TI18NString_ConvertEncoding(self, out_read_len, out_buf, in_dest_charset);
	}

	if(src_lang == SLIM_I18N_LANGSET_UNIVERSAL){
		return TI18NString_ConvertFromUCS(self, out_read_len, out_buf, in_dest_charset);
	}
	
	if(dest_lang == SLIM_I18N_LANGSET_UNIVERSAL){
		return TI18NString_ConvertToUCS(self, out_read_len, out_buf, in_dest_charset);
	}

	return SLIM_E_GENERIC;
}

/* Ugh!: too heavy */
/* no need to unlock TExpandingBuf because of PTRTYPE_MEMORY */
static slim_int
TI18NString_ConvertVia(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset, slim_int *in_medi_enc, slim_int in_step)
{
	slim_int written_len, read_len, i;
	TExpandingBuf buf1, buf2, *src_buf, *dest_buf, *tmp_buf;
	TI18NString src_str;	

	if(in_step < 1){
		return TI18NString_Convert0(self, out_read_len, out_buf, in_dest_charset);
	}

	if(!TExpandingBuf_Initialize(&buf1, 1, SLIM_EXPBUF_PTRTYPE_MEMORY))
		return SLIM_E_NOMEM;
	if(!TExpandingBuf_Initialize(&buf2, 1, SLIM_EXPBUF_PTRTYPE_MEMORY)){
		TExpandingBuf_Finalize(&buf1);
		return SLIM_E_NOMEM;
	}
	
	src_buf = &buf1;
	dest_buf = &buf2;

	src_str = *self;

	for(i=0; i < in_step; i++){
		written_len = TI18NString_Convert0(&src_str, &read_len, slim_nil, in_medi_enc[i]);
		if(i == 0)
			*out_read_len = read_len;
		if(!TExpandingBuf_Ensure(dest_buf, written_len)){
			written_len = SLIM_E_NOMEM;
			goto clean_up;
		}
		TI18NString_Convert0(&src_str, &read_len, TExpandingBuf_Lock(dest_buf), in_medi_enc[i]);

		TI18NString_Init(&src_str, TExpandingBuf_Lock(dest_buf), written_len, in_medi_enc[i]);
		tmp_buf = src_buf;
		src_buf = dest_buf;
		dest_buf = tmp_buf;
	}

	written_len = TI18NString_Convert0(&src_str, &read_len, out_buf, in_dest_charset);

clean_up:
	TExpandingBuf_Finalize(&buf1);
	TExpandingBuf_Finalize(&buf2);
	return written_len;
}

SLIM_API slim_int
slimI18NConvertCustom(slim_byte *out_buf, slim_byte *in_s, slim_int in_len, slim_int in_dest_charset, slim_int in_src_charset, slim_int *out_read_len)
{
	slim_int src_lang, dest_lang, err, read_len, written_len, bytes, convert_len;
	slim_byte *write_ptr;
	slim_split_ss ss;
	TI18NString str, chop_str;
	TI18NStringIterator itr;

	*out_read_len = 0;
	TI18NString_Init(&str, in_s, in_len, in_src_charset);

	if(!out_buf){
		slim_int required_len;
		required_len = TI18NString_RequiredConvertBufLen(&str, out_read_len, in_dest_charset);
		if(required_len >= 0)
			return required_len;
	}

	if(TCharSetInfo_InfoToID(str.fCharSetInfo) == in_dest_charset)
		return TI18NString_Trim(&str, out_read_len, out_buf);

	src_lang = TCharSetInfo_LangSet(str.fCharSetInfo);
	dest_lang = CharSetInfo_GetLangSet(in_dest_charset);
	if(src_lang != SLIM_I18N_LANGSET_ANON && dest_lang != SLIM_I18N_LANGSET_ANON && src_lang == dest_lang){
		return TI18NString_ConvertEncoding(&str, out_read_len, out_buf, in_dest_charset);
	}

	written_len = 0;

	/* needs character set conversion */

	TI18NString_Head(&str, &itr);

	/* convert with checking invalid characters */
	while(!TI18NStringIterator_IsEnd(&itr)){
		ss.s = TI18NStringIterator_Ptr(&itr);
		err = TI18NStringIterator_StrictForwardByBytes(&itr, TI18NStringIterator_Remain(&itr), &bytes);
		ss.len = bytes;
		if(ss.len < 1){
			if(err == SLIM_E_INVAL){
				/* UCS converting always disallows invalid characters, so skip it */
				TI18NStringIterator_Next(&itr);
				continue;
			}
			break;
		}

		TI18NString_Init(&chop_str, ss.s, ss.len, TI18NString_CharSet(&str));

		if(out_buf)
			write_ptr = out_buf + written_len;
		else
			write_ptr = slim_nil;

		if(src_lang == SLIM_I18N_LANGSET_UNIVERSAL || dest_lang == SLIM_I18N_LANGSET_UNIVERSAL){
			convert_len = TI18NString_ConvertFromOrToUCS(&chop_str, &read_len, write_ptr, in_dest_charset);
		}else{
			convert_len = TI18NString_ConvertInterMBCS(&chop_str, &read_len, write_ptr, in_dest_charset);
		}
		if (convert_len < 0) {
			*out_read_len = in_len;
			return 0;
		}
		written_len += convert_len;
	}
	*out_read_len = TI18NStringIterator_Offset(&itr);
	return written_len;
}


