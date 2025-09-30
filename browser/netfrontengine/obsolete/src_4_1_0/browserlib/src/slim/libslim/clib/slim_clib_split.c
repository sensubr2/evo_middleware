/*
	slim_clib_split.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* config */

#define SLIM_CLIB_USE_BOYERMOOR_SEARCH
#ifndef SLIM_CLIB_USE_BOYERMOOR_SEARCH
#define SLIM_CLIB_USE_BRUTE_SEARCH
#endif
	/* for slim_splxxx_str() and slim_splxxx_istr() */

#define SLIM_CLIB_USE_MEMCHR_MAGIC
	/* for slim_splxxx_char() and slim_splxxx_ichar() */

/* function */

void
slim_splxxx_split(slim_split_ss *inout_ss, slim_char *in_s, slim_int in_slen, slim_bool in_found, slim_int in_found_len, slim_int in_xxx)
{
	slim_char *t;
	slim_int tlen;
	
	t = inout_ss[0].s;
	switch (in_xxx){
	case SLIM_CLIB_SPLIT_BOTH:
		tlen = in_s - t;
		if (in_found) SLIM_SS_FORWARD(in_s, in_slen, in_found_len);
		break;
	case SLIM_CLIB_SPLIT_AFTER:
		if (in_found) SLIM_SS_FORWARD(in_s, in_slen, in_found_len);
		tlen = in_s - t;
		break;
	case SLIM_CLIB_SPLIT_BEFORE:
		tlen = in_s - t;
		break;
	default:
		tlen = 0;
		SLIM_ASSERT(slim_false);
	}
	SLIM_SPLIT_SS_SET(inout_ss[0], in_s, in_slen);
	SLIM_SPLIT_SS_SET(inout_ss[1], t, tlen);
}

/* API */

slim_bool
slim_spltoken_delim_ctype(slim_split_ss *inout_ss, slim_int in_ctype)
{
	slim_char *s, *t;
	slim_int slen, tlen;

	SLIM_ENTER(slim_spltoken_delim_ctype);

	/* skip leading delimiters */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	while (slen > 0){
		if (slim_isctype(*s, in_ctype)){
			SLIM_SS_INC(s, slen);
			continue;
		}
		break;
	}

	if (slen == 0){
		/* substring contains delimiters only */
		SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
		return slim_false;
	}

	/* find trailing delimiter */
	t = s; tlen = slen;
	while (tlen > 0){
		if (slim_isctype(*t, in_ctype))
			goto trailer_found;
		SLIM_SS_INC(t, tlen);
	}
trailer_found:
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], s, t - s);
	return slim_true;
}

slim_bool
slim_spltoken_delim_ctype_proc(slim_split_ss *inout_ss, slim_ctype_proc in_ctype_proc)
{
	slim_char *s, *t;
	slim_int slen, tlen;

	SLIM_ENTER(slim_spltoken_delim_ctype_proc);

	/* skip leading delimiters */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	while (slen > 0){
		if ((*in_ctype_proc)(*s)){
			SLIM_SS_INC(s, slen);
			continue;
		}
		break;
	}

	if (slen == 0){
		/* substring contains delimiters only */
		SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
		return slim_false;
	}

	/* find trailing delimiter */
	t = s; tlen = slen;
	while (tlen > 0){
		if ((*in_ctype_proc)(*t))
			goto trailer_found;
		SLIM_SS_INC(t, tlen);
	}
trailer_found:
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], s, t - s);
	return slim_true;
}

slim_bool
slim_spltoken_span_ctype(slim_split_ss *inout_ss, slim_int in_ctype)
{
	slim_char *s, *t;
	slim_int slen, tlen;

	SLIM_ENTER(slim_spltoken_span_ctype);

	/* skip leading delimiters */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	while (slen > 0){
		if (slim_isctype(*s, in_ctype))
				goto token_found;
		SLIM_SS_INC(s, slen);
	}
token_found:

	if (slen == 0){
		/* substring contains delimiters only */
		SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
		return slim_false;
	}

	/* find trailing delimiter */
	t = s; tlen = slen;
	while (tlen > 0){
		if (slim_isctype(*t, in_ctype)){
			SLIM_SS_INC(t, tlen);
			continue;
		}
		break;
	}
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], s, t - s);
	return slim_true;
}

slim_bool
slim_spltoken_span_ctype_proc(slim_split_ss *inout_ss, slim_ctype_proc in_ctype_proc)
{
	slim_char *s, *t;
	slim_int slen, tlen;

	SLIM_ENTER(slim_spltoken_span_ctype_proc);

	/* skip leading delimiters */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	while (slen > 0){
		if ((*in_ctype_proc)(*s))
				goto token_found;
		SLIM_SS_INC(s, slen);
	}
token_found:

	if (slen == 0){
		/* substring contains delimiters only */
		SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
		return slim_false;
	}

	/* find trailing delimiter */
	t = s; tlen = slen;
	while (tlen > 0){
		if ((*in_ctype_proc)(*t)){
			SLIM_SS_INC(t, tlen);
			continue;
		}
		break;
	}
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], s, t - s);
	return slim_true;
}

slim_bool
slim_spltoken_delim(slim_split_ss *inout_ss, slim_char *in_chars)
{
	slim_char *p;
	slim_char *s, *t;
	slim_int slen, tlen;

	SLIM_ENTER(slim_spltoken_delim);

	/* skip leading delimiters */
	s = inout_ss[0].s; slen = inout_ss[0].len;
 skip_leading_delimiters:
	while (slen > 0){
		for (p = in_chars; *p; p++){
			if (*s == *p){
				SLIM_SS_INC(s, slen);
				goto skip_leading_delimiters;
			}
		}
		break;
	}

	if (slen == 0){
		/* substring contains delimiters only */
		SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
		return slim_false;
	}

	/* find trailing delimiter */
	t = s; tlen = slen;
	while (tlen > 0){
		for (p = in_chars; *p; p++)
			if (*t == *p)
				goto trailer_found;
		SLIM_SS_INC(t, tlen);
	}
trailer_found:
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], s, t - s);
	return slim_true;
}

slim_bool
slim_spltoken_span(slim_split_ss *inout_ss, slim_char *in_chars)
{
	slim_char *p;
	slim_char *s, *t;
	slim_int slen, tlen;

	SLIM_ENTER(slim_spltoken_span);

	/* skip leading delimiters */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	while (slen > 0){
		for (p = in_chars; *p; p++)
			if (*s == *p)
				goto token_found;
		SLIM_SS_INC(s, slen);
	}
token_found:

	if (slen == 0){
		/* substring contains delimiters only */
		SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
		return slim_false;
	}

	/* find trailing delimiter */
	t = s; tlen = slen;
 find_trailing_delimiter:	
	while (tlen > 0){
		for (p = in_chars; *p; p++){
			if (*t == *p){
				SLIM_SS_INC(t, tlen);
				goto find_trailing_delimiter;
			}
		}
		break;
	}
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], s, t - s);
	return slim_true;
}

slim_bool
slim_splxxx_delim_ctype(slim_split_ss *inout_ss, slim_int in_ctype, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_delim_ctype);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if (slim_isctype(*s, in_ctype)){
			found = slim_true;
			goto delimiter_found;
		}
		SLIM_SS_INC(s, slen);
	}
delimiter_found:
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_delim_ctype_or_chars(slim_split_ss *inout_ss, slim_int in_ctype, slim_int in_xxx, slim_char *in_chars)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_delim_ctype);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if (slim_isctype(*s, in_ctype)){
			found = slim_true;
		}else if(in_chars){
			slim_char *t = in_chars;
			while(*t){
				if(*s == *t){
					found = slim_true;
					break;
				}
				t++;
			}
		}
		if(found)
			break;
		SLIM_SS_INC(s, slen);
	}
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_delim_ctype_proc(slim_split_ss *inout_ss, slim_ctype_proc in_ctype_proc, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_delim_ctype_proc);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if ((*in_ctype_proc)(*s)){
			found = slim_true;
			goto delimiter_found;
		}
		SLIM_SS_INC(s, slen);
	}
delimiter_found:
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_span_ctype(slim_split_ss *inout_ss, slim_int in_ctype, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_span_ctype);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if (slim_isctype(*s, in_ctype)){
			SLIM_SS_INC(s, slen);
			continue;
		}
		found = slim_true;
		break;
	}
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_span_ctype_or_chars(slim_split_ss *inout_ss, slim_int in_ctype, slim_int in_xxx, slim_char *in_chars)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_span_ctype);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		found = slim_true;
		if (slim_isctype(*s, in_ctype)){
			found = slim_false;
		}else if(in_chars){
			slim_char *t = in_chars;
			while(*t){
				if(*s == *t){
					found = slim_false;
					break;
				}
				t++;
			}
		}
		if(found)
			break;
		SLIM_SS_INC(s, slen);
	}
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_span_ctype_proc(slim_split_ss *inout_ss, slim_ctype_proc in_ctype_proc, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_span_ctype_proc);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if ((*in_ctype_proc)(*s)){
			SLIM_SS_INC(s, slen);
			continue;
		}
		found = slim_true;
		break;
	}
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_delim(slim_split_ss *inout_ss, slim_char *in_chars, slim_int in_xxx)
{
	slim_char *p;
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_delim);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		for (p = in_chars; *p; p++){
			if (*s == *p){
				found = slim_true;
				goto delimiter_found;
			}
		}
		SLIM_SS_INC(s, slen);
	}
delimiter_found:
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_span(slim_split_ss *inout_ss, slim_char *in_chars, slim_int in_xxx)
{
	slim_char *p;
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_span);

	/* find delimiter */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
 skip_leading_delimiters:
	while (slen > 0){
		for (p = in_chars; *p; p++){
			if (*s == *p){
				SLIM_SS_INC(s, slen);
				goto skip_leading_delimiters;
			}
		}
		found = slim_true;
		break;
	}
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_str(slim_split_ss *inout_ss, slim_char *in_str, slim_int in_xxx)
{

#ifdef SLIM_CLIB_USE_BRUTE_SEARCH

	slim_int str_len, str_len_1;
	slim_char *p, *q;
	slim_char *s;
	slim_int slen;
	slim_bool found = slim_false;

	SLIM_ENTER(slim_splxxx_str);

	/* find in_str */
	str_len = slim_strlen(in_str); str_len_1 = str_len - 1;
	s = inout_ss[0].s; slen = inout_ss[0].len;
	if(slen < str_len)
		goto never_found;
	found = slim_false;
	if (str_len <= slen){
		SLIM_SS_FORWARD(s, slen, str_len_1);
		while (slen > 0){
			p = &in_str[str_len_1]; q = s;
			for (;;){
				if (*p-- != *q--)
					break;
				if (p == in_str - 1){
					found = slim_true;
					SLIM_SS_FORWARD(s, slen, -str_len_1);
					goto str_found;
				}
			}
			SLIM_SS_INC(s, slen);
		}
str_found:
		;
	}else{
never_found:
		s += slen; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
	return found;

#endif

#ifdef SLIM_CLIB_USE_BOYERMOOR_SEARCH

	slim_byte skip[256];
	slim_int i, j, n, str_len, slen;
	slim_char *p, *s;
	slim_bool found = slim_false;

	SLIM_ENTER(slim_splxxx_str);

	str_len = slim_strlen(in_str); SLIM_ASSERT(str_len < 256);
	slen = inout_ss[0].len;
	if(slen < str_len){
		s = inout_ss[0].s + slen;
		slen = 0;
		slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
		return slim_false;
	}
	slim_memset(skip, str_len, SLIM_ARRAYSIZE(skip) * sizeof(slim_byte));
	p = in_str;
	for (j = 0; j < str_len; j++)
		skip[*p++] = (slim_byte)(str_len - j - 1);
	s = &inout_ss[0].s[str_len - 1];
	found = slim_false;
	if (str_len <= slen){ 
		for (j = str_len - 1; j < slen; ){
			for (i = str_len - 1, p = &in_str[i]; i >= 0; ){
				if (*p == *s){
					i--; j--;
					p--; s--;
				}else{
					n = SLIM_MAX(str_len - i, skip[*s]);
					j += n; s += n;
					goto outer_loop_continue;
				}
			}
			found = slim_true;
			s++; slen -= j + 1;
			goto outer_loop_found_exit;
outer_loop_continue:
			;
		}
		s = &inout_ss[0].s[slen]; slen = 0;
outer_loop_found_exit:
		;
	}else{
		s++; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
	return found;

#endif

}

slim_bool
slim_splxxx_str2(slim_split_ss *inout_ss, slim_char *in_str, slim_int in_strlen, slim_int in_xxx)
{

#ifdef SLIM_CLIB_USE_BRUTE_SEARCH

	slim_int str_len, str_len_1;
	slim_char *p, *q;
	slim_char *s;
	slim_int slen;
	slim_bool found = slim_false;

	SLIM_ENTER(slim_splxxx_str2);

	/* find in_str */
	str_len = in_strlen; str_len_1 = str_len - 1;
	s = inout_ss[0].s; slen = inout_ss[0].len;
	if(slen < str_len)
		goto never_found;
	found = slim_false;
	if (str_len <= slen){
		SLIM_SS_FORWARD(s, slen, str_len_1);
		while (slen > 0){
			p = &in_str[str_len_1]; q = s;
			for (;;){
				if (*p-- != *q--)
					break;
				if (p == in_str - 1){
					found = slim_true;
					SLIM_SS_FORWARD(s, slen, -str_len_1);
					goto str_found;
				}
			}
			SLIM_SS_INC(s, slen);
		}
str_found:
		;
	}else{
never_found:
		s += slen; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
	return found;

#endif

#ifdef SLIM_CLIB_USE_BOYERMOOR_SEARCH

	slim_byte skip[256];
	slim_int i, j, n, str_len, slen;
	slim_char *p, *s;
	slim_bool found = slim_false;

	SLIM_ENTER(slim_splxxx_str2);

	str_len = in_strlen; SLIM_ASSERT(str_len < 256);
	slen = inout_ss[0].len;
	if(slen < str_len){
		s = inout_ss[0].s + slen;
		slen = 0;
		slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
		return slim_false;
	}
	slim_memset(skip, str_len, SLIM_ARRAYSIZE(skip) * sizeof(slim_byte));
	p = in_str;
	for (j = 0; j < str_len; j++)
		skip[*p++] = (slim_byte)(str_len - j - 1);
	s = &inout_ss[0].s[str_len - 1];
	found = slim_false;
	if (str_len <= slen){ 
		for (j = str_len - 1; j < slen; ){
			for (i = str_len - 1, p = &in_str[i]; i >= 0; ){
				if (*p == *s){
					i--; j--;
					p--; s--;
				}else{
					n = SLIM_MAX(str_len - i, skip[*s]);
					j += n; s += n;
					goto outer_loop_continue;
				}
			}
			found = slim_true;
			s++; slen -= j + 1;
			goto outer_loop_found_exit;
outer_loop_continue:
			;
		}
		s = &inout_ss[0].s[slen]; slen = 0;
outer_loop_found_exit:
		;
	}else{
		s++; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
	return found;

#endif

}

slim_bool
slim_splxxx_istr(slim_split_ss *inout_ss, slim_char *in_str, slim_int in_xxx)
{

#ifdef SLIM_CLIB_USE_BRUTE_SEARCH

	slim_int str_len, str_len_1;
	slim_char *p, *q;
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_istr);

	/* find in_str */
	str_len = slim_strlen(in_str); str_len_1 = str_len - 1;
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	if (str_len <= slen){
		SLIM_SS_FORWARD(s, slen, str_len_1);
		while (slen > 0){
			p = &in_str[str_len_1]; q = s;
			for (;;){
				if (slim_tolower(*p--) != slim_tolower(*q--))
					break;
				if (p == in_str - 1){
					found = slim_true;
					SLIM_SS_FORWARD(s, slen, -str_len_1);
					goto str_found;
				}
			}
			SLIM_SS_INC(s, slen);
		}
str_found:
		;
	}else{
		s += slen; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
	return found;

#endif

#ifdef SLIM_CLIB_USE_BOYERMOOR_SEARCH

	slim_byte skip[256];
	slim_int i, j, n, str_len, slen;
	slim_char *p, *s;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_istr);

	str_len = slim_strlen(in_str); SLIM_ASSERT(str_len < 256);
	slen = inout_ss[0].len;
	slim_memset(skip, str_len, SLIM_ARRAYSIZE(skip) * sizeof(slim_byte));
	p = in_str;
	for (j = 0; j < str_len; j++)
		skip[slim_tolower(*p++)] = (slim_byte)(str_len - j - 1);
	s = &inout_ss[0].s[str_len - 1];
	found = slim_false;
	if (str_len <= slen){ 
		for (j = str_len - 1; j < slen; ){
			for (i = str_len - 1, p = &in_str[i]; i >= 0; ){
				if (slim_tolower(*p) == slim_tolower(*s)){
					i--; j--;
					p--; s--;
				}else{
					n = SLIM_MAX(str_len - i, skip[slim_tolower(*s)]);
					j += n; s += n;
					goto outer_loop_continue;
				}
			}
			found = slim_true;
			s++; slen -= j + 1;
			goto outer_loop_found_exit;
outer_loop_continue:
			;
		}
		s = &inout_ss[0].s[slen]; slen = 0;
outer_loop_found_exit:
		;
	}else{
		s++; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, found, str_len, in_xxx);
	return found;

#endif

}

slim_bool
slim_splxxx_char(slim_split_ss *inout_ss, slim_int in_c, slim_int in_xxx)
{

#ifdef SLIM_CLIB_USE_MEMCHR_MAGIC

	slim_char *p, *s;
	slim_int slen;

	SLIM_ENTER(slim_splxxx_char);

	p = slim_memchr(inout_ss[0].s, in_c, inout_ss[0].len);
	if (p){
		s = p; slen = inout_ss[0].len - (p - inout_ss[0].s);
	}else{
		s = &inout_ss[0].s[inout_ss[0].len]; slen = 0;
	}
	slim_splxxx_split(inout_ss, s, slen, p != slim_nil, 1, in_xxx);
	return p != slim_nil;

#else

	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_char);

	/* find char */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if (*s == in_c){
			found = slim_true;
			goto char_found;
		}
		SLIM_SS_INC(s, slen);
	}
char_found:
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;

#endif

}

slim_bool
slim_splxxx_ichar(slim_split_ss *inout_ss, slim_int in_c, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_ichar);

	/* find char */
	in_c = slim_tolower(in_c);
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if (slim_tolower(*s) == in_c){
			found = slim_true;
			goto char_found;
		}
		SLIM_SS_INC(s, slen);
	}
char_found:
	slim_splxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_splxxx_eol(slim_split_ss *inout_ss, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen, flen = 0;
	slim_bool found;

	SLIM_ENTER(slim_splxxx_eol);

	/* find end-of-line */
	s = inout_ss[0].s; slen = inout_ss[0].len;
	found = slim_false;
	while (slen > 0){
		if (slim_iseol(*s)){
			if (*s == 0x0D && slen > 1 && *(s + 1) == 0x0A)
				flen = 2;
			else
				flen = 1;
			found = slim_true;
			goto eol_found;
		}
		SLIM_SS_INC(s, slen);
	}
eol_found:
	slim_splxxx_split(inout_ss, s, slen, found, flen, in_xxx);
	return found;
}
