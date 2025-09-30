/*
	slim_i18n_split.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/*
	A multi-byte version of slim_splxxx_char. 
	Note:	return chars of the former part. 
			If not found, return -1.
*/

slim_int
CharSet_Splxxx_CharOrIChar(slim_split_ss *inout_ss, slim_int in_c, slim_int in_charset,
			   slim_int in_xxx, slim_bool in_ignore_case)
{
	slim_int chars, bytes, i, flag;
	slim_bool found, be;
	slim_char buf[4];
	TCharSetInfo *info;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	flag = SLIM_I18NSPL_FLAG_BOTH;
#endif

	SLIM_INT_UNINITIALIZE(flag);

	info = CharSetInfo_IDToInfo(in_charset);

	bytes = TCharSetInfo_FixedLength(info);
	if(bytes >= 1){
		bytes = SLIM_MIN(4, bytes);
		switch(in_charset){
		case SLIM_CHARSET_UCS_2LE:
		case SLIM_CHARSET_UTF_16LE:
		case SLIM_CHARSET_UCS_4LE:
			be = slim_false;
			break;
		case SLIM_CHARSET_UCS_2BE:
		case SLIM_CHARSET_UTF_16BE:
		case SLIM_CHARSET_UCS_4BE:
		default:
			be = slim_true;
			break;
		}
	}else{
		be = slim_true;
		if((in_c >> 8) == 0)
			bytes = 1;
		else if((in_c >> 16) == 0)
			bytes = 2;
		else if((in_c >> 24) == 0)
			bytes = 3;
		else
			bytes = 4;
	}
	for(i=0; i < bytes; i++){
		buf[be ? bytes - i -1 : i] = (slim_char)((in_c >> (8*i)) & 0x00FF);
	}

	switch(in_xxx){
	case SLIM_CLIB_SPLIT_AFTER:
		flag = SLIM_I18NSPL_FLAG_AFTER;
		break;
	case SLIM_CLIB_SPLIT_BOTH:
		flag = SLIM_I18NSPL_FLAG_BOTH;
		break;
	case SLIM_CLIB_SPLIT_BEFORE:
		flag = SLIM_I18NSPL_FLAG_BEFORE;
		break;
	}
	if(in_ignore_case)
		flag |= SLIM_I18NSPL_FLAG_IGNORECASE;

	found = slim_i18n_splxxx_char_or_ichar(inout_ss, in_charset, buf, bytes, in_charset, &chars, flag);
	return found ? chars : -1;
}

/*
	A multi-byte version of slim_splxxx_str. 
	Note:	return chars of the former part. 
			If not found, return -1.
*/

slim_int
CharSet_Splxxx_StrOrIStr(slim_split_ss *inout_ss, slim_char *in_p, slim_int in_charset,
		    slim_int in_xxx, slim_bool in_ignore_case)
{
	slim_int len, chars, flag;
	slim_bool found;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
    flag = SLIM_I18NSPL_FLAG_BOTH;
#endif

	SLIM_INT_UNINITIALIZE(flag);

	len = slim_strlen(in_p);
	if (len == 0) {
		inout_ss[1].s = inout_ss[0].s;
		inout_ss[1].len = 0;
		return 0;
	}

	switch(in_xxx){
	case SLIM_CLIB_SPLIT_AFTER:
		flag = SLIM_I18NSPL_FLAG_AFTER;
		break;
	case SLIM_CLIB_SPLIT_BOTH:
		flag = SLIM_I18NSPL_FLAG_BOTH;
		break;
	case SLIM_CLIB_SPLIT_BEFORE:
		flag = SLIM_I18NSPL_FLAG_BEFORE;
		break;
	}
	if(in_ignore_case)
		flag |= SLIM_I18NSPL_FLAG_IGNORECASE;

	found = slim_i18n_splxxx_str_or_istr(inout_ss, in_charset, in_p, len, in_charset, &chars, flag);
	return found ? chars : -1;
}


/*
	split in_ss[0] into the first (in_chars)-chars and the rest part. 
	return chars of the former part(in_ss[1]). 
 */

slim_int
CharSet_Spl_Chars(slim_split_ss *inout_ss, slim_int in_chars, slim_int in_charset)
{
	slim_int chars, bytes;
	TI18NString str;

	TI18NString_Init(&str, inout_ss[0].s, inout_ss[0].len, in_charset);
	TI18NString_CharsToBytes(&str, in_chars, &chars, &bytes);
	inout_ss[1] = inout_ss[0];
	inout_ss[1].len = bytes;
	SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, bytes);
	return chars;
}


/*
 * i18n_splxxx 
 */

static void
slim_i18n_splxxx_notfound(slim_split_ss *inout_ss, slim_int in_charset, slim_int in_type, slim_int *out_chars)
{
	slim_split_ss ss;
	ss = inout_ss[0];
	SLIM_SS_FORWARD(ss.s, ss.len, inout_ss[0].len);
	slim_splxxx_split(inout_ss, ss.s, ss.len, slim_false, 0, in_type);
	if(out_chars){
		TI18NString str;
		TI18NString_Init(&str, inout_ss[1].s, inout_ss[1].len, in_charset);
		*out_chars = TI18NString_Chars(&str);
	}
}

slim_bool
slim_i18n_splxxx_char_or_ichar(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_char, slim_int in_len, slim_int in_char_charset, slim_int *out_chars, slim_int in_flag)
{
	slim_int read_len, chars, type;
	slim_bool found = slim_false;
	slim_split_ss ss;
	TI18NChar s_ch, t_ch;

	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_char_charset)));
	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset)));

	type = slim_i18n_spl_type(in_flag);
	if(TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset))){
		slim_i18n_splxxx_notfound(inout_ss, in_charset, type, out_chars);
		return slim_false;
	}

	read_len = TI18NChar_ReadString(&t_ch, in_char, in_len, in_char_charset);

	if(read_len == 0 || t_ch.fBytes < 0 || !TI18NChar_Convert(&t_ch, in_charset)){
		/* unable to compare */
		slim_i18n_splxxx_notfound(inout_ss, in_charset, type, out_chars);
		return slim_false;
	}

	if((CharSetInfo_IDToInfo(in_charset)->fLangSet == SLIM_I18N_LANGSET_WESTERN
	    || in_charset == SLIM_CHARSET_UNKNOWN) &&
	   (CharSetInfo_IDToInfo(in_char_charset)->fLangSet == SLIM_I18N_LANGSET_WESTERN
	    || in_char_charset == SLIM_CHARSET_UNKNOWN
	    || t_ch.fType == SLIM_I18NCHAR_TYPE_ASCII) ){
		if(slim_i18n_spl_is_ignorecase(in_flag))
			found = slim_splxxx_ichar(inout_ss, (slim_int)in_char[0], type);
		else
			found =slim_splxxx_char(inout_ss, (slim_int)in_char[0], type);
		if(out_chars)
			*out_chars = inout_ss[1].len;
		return found;
	}

	read_len = 0;
	found = slim_false;
	chars = 0;
	ss = inout_ss[0];
	while(ss.len > 0){
		TI18NChar_FastReadString(&s_ch, ss.s, ss.len, in_charset, &read_len);
		if(read_len == 0){
			/* incomplete */
			if(slim_i18n_spl_skipincomplete(in_flag))
				SLIM_SS_FORWARD(ss.s, ss.len, ss.len);
			break;
		}
		if(s_ch.fBytes < 1){
			/* invalid */
			SLIM_SS_FORWARD(ss.s, ss.len, read_len);
			chars++; /* ? */
			continue;
		}
		if(slim_i18n_spl_is_ignorecase(in_flag))
			found = (TI18NChar_ICompare(&s_ch, &t_ch) == 0);
		else
			found = (TI18NChar_Compare(&s_ch, &t_ch) == 0);
		if(found)
			break;
		
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		chars++;
	}
	slim_splxxx_split(inout_ss, ss.s, ss.len, found, read_len, type);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if(found && (type == SLIM_CLIB_SPLIT_AFTER))
		chars++;
#endif
	if(out_chars)
		*out_chars = chars;
	return found;
}

static slim_bool
slim_i18n_splxxx_convert_if_need(slim_split_ss *out_ss, slim_byte *in_str, slim_int in_len, slim_int in_dest_charset, slim_int in_src_charset, slim_byte **inout_bufptr)
{
	TI18NString str;
	slim_int len;
	if(in_src_charset != in_dest_charset){
		TI18NString_Init(&str, in_str, in_len, in_src_charset);
		if(TCharSetInfo_IsGLASCII(CharSetInfo_IDToInfo(in_dest_charset)) && 
		   (in_src_charset == SLIM_CHARSET_US_ASCII || TI18NString_IsASCII(&str))){
			SLIM_SPLIT_SS_SET(*out_ss, in_str, in_len);
		}else{
			slim_split_ss work_ss;
			SLIM_SPLIT_SS_SET(work_ss, in_str, in_len);
			SLIM_SPLIT_SS_SET(*out_ss, slim_nil, 0);
			len = CharSet_Convert(slim_nil, &work_ss, in_dest_charset, in_src_charset);
			if(len < 1)
				return slim_true;
			*inout_bufptr = slim_memory_alloc(len);
			if(!*inout_bufptr)
				return slim_false;
			len = CharSet_Convert(*inout_bufptr, &work_ss, in_dest_charset, in_src_charset);
			if(len < 1)
				return slim_true;
			SLIM_SPLIT_SS_SET(*out_ss, *inout_bufptr, len);
		}
	}else{
		SLIM_SPLIT_SS_SET(*out_ss, in_str, in_len);
	}
	return slim_true;
}

/* NOTE: non locate-safe
 * it's recommended that in_str has been converted to in_charset. */
slim_bool
slim_i18n_splxxx_str_or_istr(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_str, slim_int in_len, slim_int in_str_charset, slim_int *out_chars, slim_int in_flag)
{
	slim_int read_len, chars, str_chars, tmp_chars, type, splchar_flag;
	slim_bool found = slim_false, use_ascii;
	slim_char *conv_str = slim_nil;
	slim_split_ss ss[2], t_ss;
	TI18NChar t_ch;
	TI18NString str;

	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_str_charset)));
	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset)));

	type = slim_i18n_spl_type(in_flag);

	if((CharSetInfo_IDToInfo(in_charset)->fLangSet == SLIM_I18N_LANGSET_WESTERN
	    || in_charset == SLIM_CHARSET_UNKNOWN)){
		if(CharSetInfo_IDToInfo(in_str_charset)->fLangSet == SLIM_I18N_LANGSET_WESTERN
		   || in_str_charset == SLIM_CHARSET_UNKNOWN){
			use_ascii = slim_true;
		}else{
			TI18NString_Init(&str, in_str, in_len, in_str_charset);
			use_ascii = TI18NString_IsASCII(&str);
		}
		if(use_ascii){
			if(slim_i18n_spl_is_ignorecase(in_flag))
				found = slim_splxxx_istr(inout_ss, in_str, type);
			else
				found = slim_splxxx_str(inout_ss, in_str, type);
			if(out_chars){
				TI18NString_Init(&str, inout_ss[1].s, inout_ss[1].len, in_charset);
				*out_chars = TI18NString_Chars(&str);
			}
			return found;
		}
	}

	if(!slim_i18n_splxxx_convert_if_need(&t_ss, in_str, in_len, in_charset, in_str_charset, &conv_str)
	   || t_ss.len < 1){
		goto not_found;
	}

	read_len = TI18NChar_ReadString(&t_ch, t_ss.s, t_ss.len, in_charset);
	if(read_len == 0 || t_ch.fBytes < 0)
		goto not_found;

	
	splchar_flag = SLIM_I18NSPL_FLAG_BEFORE | (in_flag & ~SLIM_I18NSPL_MASK_TYPE);

	chars = 0;
	found = slim_false;
	ss[0] = inout_ss[0];
	while(ss[0].len > 0){
		found = slim_i18n_splxxx_char_or_ichar(ss, in_charset, t_ch.fChar, t_ch.fBytes, in_charset, &tmp_chars, splchar_flag);
		chars += tmp_chars;
		if(!found)
			break;

		if(slim_i18n_spl_is_ignorecase(in_flag))
			found = slim_i18n_ss_iprefix_ss(ss[0].s, ss[0].len, in_charset, t_ss.s, t_ss.len, in_charset, &str_chars);
		else
			found = slim_i18n_ss_prefix_ss(ss[0].s, ss[0].len, in_charset, t_ss.s, t_ss.len, in_charset, &str_chars);
		if(found){
			if(type == SLIM_CLIB_SPLIT_AFTER)
				chars += str_chars;
			break;
		}

		SLIM_SS_FORWARD(ss[0].s, ss[0].len, t_ch.fBytes);
		chars++;
	}
	slim_splxxx_split(inout_ss, ss[0].s, ss[0].len, found, t_ss.len, type);
	if(conv_str)
		slim_memory_free(conv_str);
	if(out_chars)
		*out_chars = chars;
	return found;

not_found:
	slim_i18n_splxxx_notfound(inout_ss, in_charset, type, out_chars);
	if(conv_str)
		slim_memory_free(conv_str);
	return slim_false;
}

slim_bool
slim_i18n_splxxx_delim_or_span_chars_or_ctype(slim_split_ss *inout_ss, slim_int in_charset, slim_char *in_chars, slim_int in_len, slim_int in_chars_charset, slim_i18n_ctype_proc in_proc, slim_int *out_chars, slim_int in_flag)
{
	slim_int read_len, chars, type;
	slim_char *conv_str = slim_nil;
	slim_bool found, use_ascii;
	slim_split_ss ss, t_ss, tmp_ss[2];
	TI18NChar s_ch;
	TI18NString str;

	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_chars_charset)));
	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset)));

	type = slim_i18n_spl_type(in_flag);

	if((CharSetInfo_IDToInfo(in_charset)->fLangSet == SLIM_I18N_LANGSET_WESTERN
	    || in_charset == SLIM_CHARSET_UNKNOWN)){
		if(CharSetInfo_IDToInfo(in_chars_charset)->fLangSet == SLIM_I18N_LANGSET_WESTERN
		   || in_chars_charset == SLIM_CHARSET_UNKNOWN){
			use_ascii = slim_true;
		}else{
			TI18NString_Init(&str, in_chars, in_len, in_chars_charset);
			use_ascii = TI18NString_IsASCII(&str);
		}
		if(use_ascii){
			if(slim_i18n_spl_is_delim(in_flag))
				found = slim_splxxx_delim(inout_ss, in_chars, type);
			else
				found = slim_splxxx_span(inout_ss, in_chars, type);
			if(out_chars)
				*out_chars = inout_ss[1].len;
			return found;
		}
	}


	if(!slim_i18n_splxxx_convert_if_need(&t_ss, in_chars, in_len, in_charset, in_chars_charset, &conv_str)
	   || t_ss.len < 1){
		goto not_found;
	}

	read_len = 0;
	chars = 0;
	found = slim_false;
	ss = inout_ss[0];

	if(TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset))){
		goto not_found;
	}

	while(ss.len > 0){
		TI18NChar_FastReadString(&s_ch, ss.s, ss.len, in_charset, &read_len);
		if(read_len == 0){
			if(slim_i18n_spl_skipincomplete(in_flag))
				SLIM_SS_FORWARD(ss.s, ss.len, ss.len);
			break;
		}
		if(s_ch.fBytes < 1){
			SLIM_SS_FORWARD(ss.s, ss.len, read_len);
			chars++; /* ? */
			continue;
		}
		tmp_ss[0] = t_ss;
		found = slim_i18n_splboth_char(tmp_ss, in_charset, s_ch.fChar, s_ch.fBytes, in_charset);
		found = slim_i18n_spl_is_delim(in_flag) ? found : !found;
		if(found)
			break;
		if(in_proc){
			found = (*in_proc)(&s_ch);
			found = slim_i18n_spl_is_delim(in_flag) ? found : !found;
			if(found)
				break;
		}
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		chars++;
	}

	slim_splxxx_split(inout_ss, ss.s, ss.len, found, read_len, type);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if(found && type == SLIM_CLIB_SPLIT_AFTER)
		chars++;
#endif
	if(conv_str)
		slim_memory_free(conv_str);
	if(out_chars)
		*out_chars = chars;
	return found;

not_found:
	slim_i18n_splxxx_notfound(inout_ss, in_charset, type, out_chars);
	if(conv_str)
		slim_memory_free(conv_str);
	return slim_false;
}

slim_bool
slim_i18n_splxxx_delim_or_span_ctype(slim_split_ss *inout_ss, slim_int in_charset, slim_i18n_ctype_proc in_proc, slim_int *out_chars, slim_int in_flag)
{
	slim_int read_len, chars, type;
	slim_bool found = slim_false, match;
	slim_split_ss ss;
	TI18NChar s_ch;

	type = slim_i18n_spl_type(in_flag);

	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset)));
	if(TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_charset))){
		slim_i18n_splxxx_notfound(inout_ss, in_charset, type, out_chars);
		return slim_false;
	}

	read_len = 0;
	chars = 0;
	ss = inout_ss[0];
	while(ss.len > 0){
		TI18NChar_FastReadString(&s_ch, ss.s, ss.len, in_charset, &read_len);
		if(read_len == 0){
			if(slim_i18n_spl_skipincomplete(in_flag))
				SLIM_SS_FORWARD(ss.s, ss.len, ss.len);
			break;
		}
		if(s_ch.fBytes < 0){
			SLIM_SS_FORWARD(ss.s, ss.len, read_len);
			chars++; /* ? */
			continue;
		}
		match = (*in_proc)(&s_ch);
		found = slim_i18n_spl_is_delim(in_flag) ? match : !match;
		if(found)
			break;
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		chars++;
	}
	slim_splxxx_split(inout_ss, ss.s, ss.len, found, read_len, type);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if(found && (type == SLIM_CLIB_SPLIT_AFTER))
		chars++;
#endif
	if(out_chars)
		*out_chars = chars;
	return found;
}
