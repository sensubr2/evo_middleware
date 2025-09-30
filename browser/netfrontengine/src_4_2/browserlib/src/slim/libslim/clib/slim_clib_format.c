/*
	slim_clib_format.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

SLIM_PRIVATE SLIM_ROM slim_char c_slim_format_upper_hex[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
SLIM_PRIVATE SLIM_ROM slim_char c_slim_format_lowser_hex[] = "0123456789abcdefghijklmnopqrstuvwxyz";

/* API */

slim_int
slim_format_int(slim_char *out_s, slim_int in_n)
{
	slim_char buf[11];	/* the longest is "-2147483648" */
	slim_char *p, *endp;
	slim_word n;

	SLIM_ENTER(slim_format_int);

	p = &buf[11]; endp = p;
	if (in_n < 0)
		n = (slim_word) (-in_n); /* Is -2147483648 safe ? */
	else
		n = (slim_word) in_n;
	do {
		*--p = (slim_char)(n % 10 + SLIM_C('0'));
		n /= 10;
	}while (n != 0);
	if (in_n < 0)
		*--p = SLIM_C('-');
	if (out_s)
		return slim_format_ss(out_s, p, endp - p);
	else
		return endp - p;
}

slim_int
slim_format_uint(slim_char *out_s, slim_word in_n)
{
	slim_char buf[10];	/* the longest is "4294967295" */
	slim_char *p, *endp;

	SLIM_ENTER(slim_format_uint);

	p = &buf[10]; endp = p;
	do {
		*--p = (slim_char)(in_n % 10 + SLIM_C('0'));
		in_n /= 10;
	}while (in_n != 0);
	if (out_s)
		return slim_format_ss(out_s, p, endp - p);
	else
		return endp - p;
}

slim_int
slim_format_char(slim_char *out_s, slim_int in_c)
{
	SLIM_ENTER(slim_format_char);

	if (out_s)
		*out_s = (slim_char)in_c;
	return 1;
}

slim_int
slim_format_ss_case(slim_char *out_s, slim_char *in_s, slim_int in_len, slim_bool in_lower)
{
	slim_int i;
	SLIM_ENTER(slim_format_ss_case);
	if(!out_s)
		return in_len;
	for(i=0; i < in_len; i++){
		if(in_lower)
			out_s[i] = (slim_char)slim_tolower(in_s[i]);
		else
			out_s[i] = (slim_char)slim_toupper(in_s[i]);
	}
	return in_len;
}


slim_int
slim_format_ss(slim_char *out_s, slim_char *in_s, slim_int in_len)
{
	SLIM_ENTER(slim_format_ss);

	if (out_s)
		slim_memcpy(out_s, in_s, in_len);
	return in_len;
}

slim_int
slim_format_cs(slim_char *out_s, slim_char *in_s)
{
	SLIM_ENTER(slim_format_cs);

	return slim_format_ss(out_s, in_s, slim_strlen(in_s));
}

slim_int
slim_format_printf(slim_char *out_s, slim_char *in_format, ...)
{
	SLIM_ENTER(slim_format_printf);

	return 0;
}

slim_int
slim_format_ts(slim_char *out_s, TString in_s)
{
	slim_char *s;
	slim_int r;

	SLIM_ENTER(slim_format_ts);

	s = TString_Locate(in_s);
	r = slim_format_ss(out_s, s, TString_Length(in_s));
	TString_Unlocate(in_s);
	return r;
}

slim_int
slim_format_fs(slim_char *out_s, TFixedString in_s)
{
	slim_char *s;
	slim_int r;

	SLIM_ENTER(slim_format_fs);

	s = TFixedString_Locate(in_s);
	r = slim_format_ss(out_s, s, TFixedString_Length(in_s));
	TFixedString_Unlocate(in_s);
	return r;
}

#define SLIM_FORMAT_INT2_BUFLEN 33

slim_int
slim_format_int_radix_case(slim_char *out_s, slim_int in_n, slim_int in_radix, slim_bool in_upper)
{
	slim_char buf[SLIM_FORMAT_INT2_BUFLEN], *hex; 
	slim_char *ptr, *endptr;
	slim_word n;

	if(in_radix < 2 || in_radix > 36)
		return 0;

	hex = (slim_char *)(in_upper ? c_slim_format_upper_hex : c_slim_format_lowser_hex);
	endptr = ptr = &buf[SLIM_FORMAT_INT2_BUFLEN];
	if (in_n < 0)
		n = (slim_word) (-in_n);
	else
		n = (slim_word) in_n;
	do {
		*--ptr = hex[n % in_radix];
		n /= in_radix;
	}while (n != 0);
	if (in_n < 0)
		*--ptr = SLIM_C('-');
	if (out_s)
		return slim_format_ss(out_s, ptr, endptr - ptr);
	else
		return endptr - ptr;
}

/*
 * format unsigned int by any radix(from 2 to 36).
 */
slim_int
slim_format_uint_any(slim_char *out_s, slim_word in_n, slim_int in_radix, slim_bool in_upper)
{
#define SLIM_FORMAT_UINT2_BUFLEN 32	
	slim_char buf[SLIM_FORMAT_UINT2_BUFLEN], *hex; 
	slim_char *ptr, *endptr;

	if( in_radix < 2 || in_radix > 36)
		return 0;

	hex = (slim_char *)(in_upper ? c_slim_format_upper_hex : c_slim_format_lowser_hex);
	endptr = ptr = &buf[SLIM_FORMAT_UINT2_BUFLEN];
	do {
		*--ptr = hex[in_n % in_radix];
		in_n /= in_radix;
	}while (in_n != 0);
	if (out_s)
		return slim_format_ss(out_s, ptr, endptr - ptr );
	else
		return endptr - ptr;
}

/* NOTE: output is aligned to left if in_min_width is negative,
 * else to right.
 */
slim_int
slim_format_uintX(slim_char *out_s, slim_word in_n, slim_int in_radix,
		  slim_char in_padding, slim_int in_min_width, slim_bool in_upper)
{
	slim_int actual_len;
	slim_int format_len;
	slim_char *ptr;
	slim_int tmplen;

	if(!slim_isprint(in_padding))
		in_min_width = 0;

	if( in_min_width == 0 )
		return slim_format_uint_any(out_s, in_n, in_radix, in_upper);

	actual_len = slim_format_uint_any(slim_nil, in_n, in_radix, in_upper);
	format_len = SLIM_MAX(actual_len, SLIM_ABS(in_min_width));
	if( !out_s )
		return format_len;

	ptr = out_s;

	if( in_min_width < 0 ){
		/* left-aligned */
		tmplen = slim_format_uint_any(ptr, in_n, in_radix, in_upper);
		ptr += tmplen;
	}

	tmplen = format_len - actual_len;
	if( tmplen > 0 ){
		slim_memset(ptr, in_padding, tmplen );
		ptr += tmplen;
	}

	if( in_min_width > 0){
		/* right-aligned */
		tmplen = slim_format_uint_any(ptr, in_n, in_radix, in_upper);
		ptr += tmplen;
	}

	return format_len;
}

slim_int
slim_format_rfc2396_escape(slim_char *out_s, slim_char *in_s, slim_int in_len, slim_bool in_upper)
{
	slim_split_ss ss[2];
	slim_int out_len = 0, tmplen;
	slim_char *write_ptr = out_s;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while(ss[0].len > 0){
		slim_int i;
		slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_RFC2396_UNRESERVED);
		if(out_s){
			slim_memcpy(write_ptr, ss[1].s, ss[1].len);
			write_ptr += ss[1].len;
		}
		out_len += ss[1].len;
		if(ss[0].len < 1)
			break;

		slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_RFC2396_UNRESERVED);
		for( i=0; i<ss[1].len; i++){
			if(out_s){
				write_ptr[0] = SLIM_C('%');
				write_ptr++;
			}
			out_len++;
			tmplen = slim_format_uintX(write_ptr, ss[1].s[i], 16, SLIM_C('0'), 2, in_upper);
			if(out_s)
				write_ptr += tmplen;
			out_len += tmplen;
		}
	}
	return out_len;
}

slim_int
slim_format_rfc2396_unescape(slim_char *out_s, slim_char *in_s, slim_int in_len)
{
	return slim_format_rfc3986_pct_decode(out_s, in_s, in_len);
}

slim_int
slim_format_rfc3986_pct_encode(slim_char *out_s, slim_char *in_s, slim_int in_len, slim_bool in_upper)
{
	slim_split_ss ss[2];
	slim_int out_len = 0, tmplen;
	slim_char *write_ptr = out_s;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while(ss[0].len > 0){
		slim_int i;
		slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_RFC3986_UNRESERVED);
		if(out_s){
			slim_memcpy(write_ptr, ss[1].s, ss[1].len);
			write_ptr += ss[1].len;
		}
		out_len += ss[1].len;
		if(ss[0].len < 1)
			break;

		slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_RFC3986_UNRESERVED);
		for( i=0; i<ss[1].len; i++){
			if(out_s){
				write_ptr[0] = SLIM_C('%');
				write_ptr++;
			}
			out_len++;
			tmplen = slim_format_uintX(write_ptr, ss[1].s[i], 16, SLIM_C('0'), 2, in_upper);
			if(out_s)
				write_ptr += tmplen;
			out_len += tmplen;
		}
	}
	return out_len;
}

slim_int
slim_format_rfc3986_pct_decode(slim_char *out_s, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	slim_int out_len = 0;
	slim_char *write_ptr = out_s;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while(ss[0].len > 0){
		slim_splbefore_char(ss, SLIM_C('%'));
		if(out_s){
			slim_memcpy(write_ptr, ss[1].s, ss[1].len);
			write_ptr += ss[1].len;
		}
		out_len += ss[1].len;
		if(ss[0].len < 3){
			if(out_s){
				slim_memcpy(write_ptr, ss[0].s, ss[0].len);
				write_ptr += ss[0].len;
			}
			out_len += ss[0].len;
			break;
		}
		/* Ugh! should be aborted? */
		if(!slim_ishex(ss[0].s[1])){
			if(out_s){
				slim_memcpy(write_ptr, ss[0].s, 1);
				write_ptr += 1;
			}
			out_len += 1;
			SLIM_SS_INC(ss[0].s, ss[0].len);
			continue;
		}
		if(!slim_ishex(ss[0].s[2])){
			if(out_s){
				slim_memcpy(write_ptr, ss[0].s, 2);
				write_ptr += 2;
			}
			out_len += 2;
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
			continue;
		}

		if(out_s){
			write_ptr[0] = (slim_char)slim_ss_strtoui(
				&ss[0].s[1], 2, slim_nil, slim_nil, 16);
			write_ptr += 1;
		}
		out_len += 1;
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 3);
	}
	return out_len;
}

slim_int
slim_format_squeeze_white(slim_char *out_s, slim_char *in_s, slim_int in_len, slim_bool in_zap)
{
	slim_int written_len = 0;
	slim_split_ss ss[2];
	slim_char *ptr = out_s;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if(in_zap)
		slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	if(ss[0].len < 1 && in_len > 0)
		SLIM_SPLIT_SS_SET(ss[0], in_s, 1);
	while (ss[0].len > 0){
		slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
		if(ss[1].len > 0){
			if(ptr){
				*ptr = SLIM_C(' ');
				ptr++;
			}
			written_len++;
		}
		if(ss[0].len < 1)
			break;
		slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
		if(ss[1].len > 0){
			if(ptr){
				slim_memcpy(ptr, ss[1].s, ss[1].len);
				ptr += ss[1].len;
			}
			written_len += ss[1].len;
		}
	}

	return written_len;
}

/* format as hexadecimal */
slim_int
slim_format_binary(slim_char *out_s, slim_byte *in_bin, slim_int in_len, slim_bool in_upper)
{
	slim_byte *ptr, *buf;
	slim_char *hex;
	slim_int i;

	if(!out_s)
		return in_len * 2;

	if(in_upper)
		hex = SLIM_T("0123456789ABCDEF");
	else
		hex = SLIM_T("0123456789abcdef");

	ptr = in_bin;
	buf = out_s;

	for(i=0; i< in_len; i++) {
		*buf++ = hex[(*ptr >> 4) & 0xf];
		*buf++ = hex[*ptr & 0xf];
		ptr++;
	}
	return buf - out_s;
}
