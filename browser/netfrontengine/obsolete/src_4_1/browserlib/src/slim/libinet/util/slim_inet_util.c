/*
	slim_inet_util.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hphdr.h>

/* constant */
SLIM_ROM slim_char cSlim_MIME_CRLF[] = "\x0D\x0A";

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * inout_ss[0] = trailing string(may contains next ';')
 * inout_ss[1] = param-value
 * inout_ss[2] = param-name
 */
/* slim_true = valid parameter
 * slim_false = invalid parameter(may exist next parameter)
 */
slim_bool
slim_inet_split_header_params(slim_split_ss *inout_ss)
{
	slim_int err;
	slim_split_ss work[3];

	err = InetMsgTokenizer_SplitMIMEParameter(inout_ss, slim_true, SLIM_FLAG_NONE);
	if(err != SLIM_TKNZ_E_DETERMINED)
		return slim_false;
	slim_ss_zapwhite(&inout_ss[2].s, &inout_ss[2].len);
	slim_ss_zapwhite(&inout_ss[1].s, &inout_ss[1].len);
	work[0] = inout_ss[1];
	if(work[0].len > 0 && work[0].s[0] == SLIM_C('"')){
		if(Tokenizer_SplitQuotedText(work))
			inout_ss[1] = work[1];
	}
	return slim_true;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output;
 * inout_ss[0] : trailing string
 * inout_ss[1] : value (last eol is removed)
 * inout_ss[2] : name (exclude ':')
 */
/* slim_true = valid header-field
 * slim_false = invalid header-field(may exist next header-field)
 */
slim_bool
slim_inet_split_headers(slim_split_ss *inout_ss)
{
	slim_int err;

	err = InetMsgTokenizer_SplitRFCx822Field(inout_ss, slim_true, SLIM_FLAG_NONE);
	if(err != SLIM_TKNZ_E_DETERMINED)
		return slim_false;
	if(inout_ss[2].len == 0){
		/* must be blank line */
		slim_splafter_eol(inout_ss);
		return slim_false;
	}
	slim_ss_zapwhite(&inout_ss[1].s, &inout_ss[1].len);
	return slim_true;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output;
 * inout_ss[0] : trailing string
 * inout_ss[1] : value (last eol is removed)
 * inout_ss[2] : name (exclude ':')
 */
/* slim_true = found
 * slim_false = not found
 */
slim_bool
slim_inet_find_header(slim_split_ss *inout_ss, slim_char *in_name, slim_int in_len)
{
	while (inout_ss[0].len > 0){
		if(!slim_inet_split_headers(inout_ss))
			continue;
		if(slim_ss_istreq_ss(inout_ss[2].s, inout_ss[2].len, in_name, in_len)){
			return slim_true;
		}
	}

	inout_ss[1].s = inout_ss[0].s;
	inout_ss[1].len = 0;
	inout_ss[2] = inout_ss[1];
	return slim_false;
}


/* NOTE: inout_ss should have 3 elements.
 *
 * Output;
 * inout_ss[0] : trailing string
 * inout_ss[1] : value (last eol is removed)
 * inout_ss[2] : name (exclude ':')
 */
/* slim_true = found
 * slim_false = not found
 */
SLIM_API slim_bool
slim_inet_find_http_headerX(slim_split_ss *inout_ss, slim_char *in_name, slim_int in_len_or_id)
{
	slim_split_ss name, ss[SLIM_IMTKNZ_SS_ARRAY_MAX];
	slim_bool found;

	if(in_name){
		SLIM_SPLIT_SS_SET(name, in_name, in_len_or_id);
		if(in_name[in_len_or_id - 1] == SLIM_C(':'))
			name.len--;
	}else{
		SLIM_SPLIT_SS_SET(name, HTTPHeaderInfo_GetItemName(in_len_or_id),
			HTTPHeaderInfo_GetItemNameLen(in_len_or_id) - 1 /* exclude ':' */);
	}

	ss[0] = inout_ss[0];
	found = slim_inet_find_header(ss, name.s, name.len);
	inout_ss[2] = ss[2];
	inout_ss[1] = ss[1];
	inout_ss[0] = ss[0];
	return found;
}

/*
	BASE64 encoder

	if out_buf == slim_nil, just reutrn buffer length.
	if in_fill_column != 0, adjust buffer length by multiple of in_fill_column (multiple of 4 is recommended).
	if in_base64_table == slim_nil, use default table defined below (base64_char).

*/

SLIM_PRIVATE SLIM_ROM slim_char cSlim_base64_char[64] = {
	SLIM_C('A'),SLIM_C('B'),SLIM_C('C'),SLIM_C('D'),SLIM_C('E'),SLIM_C('F'),
	SLIM_C('G'),SLIM_C('H'),SLIM_C('I'),SLIM_C('J'),SLIM_C('K'),SLIM_C('L'),SLIM_C('M'),
	SLIM_C('N'),SLIM_C('O'),SLIM_C('P'),SLIM_C('Q'),SLIM_C('R'),SLIM_C('S'),
	SLIM_C('T'),SLIM_C('U'),SLIM_C('V'),SLIM_C('W'),SLIM_C('X'),SLIM_C('Y'),SLIM_C('Z'),
	SLIM_C('a'),SLIM_C('b'),SLIM_C('c'),SLIM_C('d'),SLIM_C('e'),SLIM_C('f'),
	SLIM_C('g'),SLIM_C('h'),SLIM_C('i'),SLIM_C('j'),SLIM_C('k'),SLIM_C('l'),SLIM_C('m'),
	SLIM_C('n'),SLIM_C('o'),SLIM_C('p'),SLIM_C('q'),SLIM_C('r'),SLIM_C('s'),
	SLIM_C('t'),SLIM_C('u'),SLIM_C('v'),SLIM_C('w'),SLIM_C('x'),SLIM_C('y'),SLIM_C('z'),
	SLIM_C('0'),SLIM_C('1'),SLIM_C('2'),SLIM_C('3'),SLIM_C('4'),SLIM_C('5'),
	SLIM_C('6'),SLIM_C('7'),SLIM_C('8'),SLIM_C('9'),SLIM_C('+'),SLIM_C('/')
};

SLIM_API slim_int
slim_format_base64(slim_char *out_buf, slim_char *in_s, slim_int in_len,
				   slim_char *in_base64_table, slim_int in_fill_column, slim_char *in_eol_code)
{
	slim_char *p;
	slim_int i, j, line, eol_len;
	slim_char c[3];

	eol_len = 0;
	if (in_eol_code)
		eol_len = slim_strlen(in_eol_code);

	if (out_buf == slim_nil){
		/* calculate length */
		if (in_len == 0)
			return 0;
		i = SLIM_ROUNDDOWN(in_len, 3);
		j = i / 3 * 4 + ((in_len - i == 0) ? 0 : 4);
		if (in_fill_column == 0)
			return j;
		i = SLIM_HOWMANY(j, in_fill_column);
		j += i * eol_len;
		return j;
	}

	if (in_base64_table == slim_nil)
		in_base64_table = (slim_char*)cSlim_base64_char;
	if (in_len == 0)
		return 0;
	p = out_buf;
	line = 0;
	for (i = 0; i < in_len - 3; i += 3){
		*p++ = in_base64_table[in_s[0] >> 2];
		*p++ = in_base64_table[((in_s[0] & 0x03) << 4) | (in_s[1] >> 4)];
		*p++ = in_base64_table[((in_s[1] & 0x0F) << 2) | (in_s[2] >> 6)];
		*p++ = in_base64_table[in_s[2] & 0x3F];
		in_s += 3;
		line += 4;
		if (in_fill_column != 0 && line >= in_fill_column){
			for (j = 0; j < eol_len; j++)
				*p++ = in_eol_code[j];
			line = 0;
		}
	}
	c[0] = c[1] = c[2] = 0;
	for (j = i; j < in_len; j++){
		c[j - i] = *in_s++;
	}
	*p++ = in_base64_table[c[0] >> 2];
	*p++ = in_base64_table[((c[0] & 0x03) << 4) | (c[1] >> 4)];
	*p++ = in_base64_table[((c[1] & 0x0F) << 2) | (c[2] >> 6)];
	*p++ = in_base64_table[c[2] & 0x3F];
	switch (in_len - i){
	case 1:
		p[-1] = p[-2] = '=';
		break;
	case 2:
		p[-1] = '=';
		break;
	}
	if (in_fill_column != 0)
		for (j = 0; j < eol_len; j++)
			*p++ = in_eol_code[j];
	return p - out_buf;
}

TString
String_NewBase64SS(slim_char *in_s, slim_int in_len)
{
	TString obj;
	slim_int len;
	
	len = slim_format_base64(slim_nil, in_s, in_len, slim_nil, 4, slim_nil);
	obj = String_NewSS(slim_nil, len);
	if (obj == slim_nil)
		return obj;
	slim_format_base64(TString_Lock(obj), in_s, in_len, slim_nil, 4, slim_nil);
	TString_Unlock(obj);
	return obj;
}

slim_bool
TString_FormatBase64SS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len)
{
	TString base64;
	slim_bool result;
	
	if ((base64 = String_NewBase64SS(in_s, in_len)) == slim_nil)
		return slim_false;
	result = TString_FormatTS(self, inout_cookie, base64);
	TString_Delete(base64);
	return result;
}

slim_bool
TString_FormatBase64CS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s)
{
	return TString_FormatBase64SS(self, inout_cookie, in_s, slim_strlen(in_s));
}


slim_bool
TString_FormatBase64TS(TString self, TStringFormatCookie *inout_cookie, TString in_s)
{
	slim_bool result;
	result = TString_FormatBase64SS(self, inout_cookie, TString_Lock(in_s), TString_Length(in_s));
	TString_Unlock(in_s);
	return result;
}

/*
	BASE64 decoder

	if out_buf == slim_nil, just reutrn buffer length.
	if in_base64_rev == slim_nil, use default table defined below (base64_rev).
*/


SLIM_PRIVATE SLIM_ROM  slim_char cSlim_base64_rev[256] = {
/* 
    This table is create by below progream from 

	slim_char tbl[256];
	slim_base64_make_revtbl(slim_nil, tbl);
	for(l = 0; l < 256; l ++) {
		printf("%3d,", tbl[l]);
	}
*/
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255, 62,255,255,255, 63,
	 52, 53, 54, 55, 56, 57, 58, 59, 60, 61,255,255,255,255,255,255,
	255,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,
	 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,255,255,255,255,255,
	255, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
	 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
	255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};

/* make base64 reverse table */

void
slim_base64_make_revtbl(slim_char *in_table, slim_char *out_table)
{
	slim_int i;
	SLIM_ASSERT(out_table != slim_nil);
	if(out_table == slim_nil)
		return;

	if(in_table == slim_nil)
	    in_table = (slim_char*)cSlim_base64_char;

	slim_memset(out_table, -1, 256);
	for (i = 0; i < 64; i++) {
		out_table[in_table[i]] = (slim_char)i;
	}
}

#define D_BASE64_CHAR1(in_s) (slim_char)((in_base64_rev[in_s[0]] << 2) | (in_base64_rev[in_s[1]] >> 4))
#define D_BASE64_CHAR2(in_s) (slim_char)(((in_base64_rev[in_s[1]] & 0xf) << 4) | (in_base64_rev[in_s[2]] >> 2))
#define D_BASE64_CHAR3(in_s) (slim_char)(((in_base64_rev[in_s[2]] & 0x3) << 6) | in_base64_rev[in_s[3]])

SLIM_API slim_int
slim_base64_decode(slim_char *in_s, slim_int in_len,
				   slim_char *out_buf, slim_int in_buflen,
				   slim_char *in_eol_code,
				   slim_char *in_base64_rev)
{
	slim_int i, j;
	slim_char c[4];
	slim_int  eol_len;

	if (in_len == 0)
		return 0;

	if(in_base64_rev == slim_nil){
		in_base64_rev = (slim_char*)cSlim_base64_rev;
	}
	eol_len = slim_strlen(in_eol_code);

	i = 0; j = 0;
	while(i < in_len){
		/* 1st char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			c[0] = in_s[i++];
		}else{
			break;
		}

		/* 2nd char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			c[1] = in_s[i++];
		}else {
			c[1] = SLIM_C('='); /* XXX ??? */
		}

		/* 3rd char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			c[2] = in_s[i++];
		}else {
			c[2] = SLIM_C('=');
		}

		/* 4th char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			c[3] = in_s[i++];
		}else {
			c[3] = SLIM_C('=');
		}

		if(out_buf != slim_nil)
			out_buf[j++] = D_BASE64_CHAR1(c);
		else
			j++;
		if( j == in_buflen) break;

		if (c[2] != '=') {
			if(out_buf != slim_nil)
				out_buf[j++] = D_BASE64_CHAR2(c);
			else
				j++;
			if( j == in_buflen) break;

			if (c[3] != '=') {
				if(out_buf != slim_nil)
					out_buf[j++] = D_BASE64_CHAR3(c);
				else
					j++;
				if( j == in_buflen) break;
			}
			else {
				break;
			}
		}
		else {
			break;
		}
	}

	return j;
}

slim_int
slim_base64_decode_oneline(
	slim_char *in_buf, slim_int in_read_len,
	slim_char *out_buf, slim_int *out_write_len)
{
	slim_int len = 0;
	slim_split_ss ss[2];
	slim_char *eol_code;
	slim_char find_code[] = {SLIM_MIME_CR, SLIM_MIME_LF, '\0'};
	slim_bool found;

	SLIM_SPLIT_SS_SET(ss[0], in_buf, in_read_len);
	found = slim_spltoken_span(ss, find_code);
	eol_code = SLIM_T("");
	if (found) {
		if (ss[1].s[0] == SLIM_MIME_CR) {
			if (ss[1].len >= 1 && ss[1].s[1] == SLIM_MIME_LF) {
				eol_code = SLIM_MIME_CRLF;
			} else {
				eol_code = SLIM_T("\x0D");
			}
		} else {
			eol_code = SLIM_T("\x0A");
		}
	}
	len = slim_base64_decode(in_buf, in_read_len,
		out_buf, len, eol_code, slim_nil);
	if(out_write_len){
		*out_write_len = len;
	}
	return in_read_len;
}

slim_int
slim_base64_percent_decode(slim_char *in_s, slim_int in_len, slim_char *out_buf, slim_int in_buflen,
						   slim_char *in_eol_code, slim_char *in_base64_rev)
{
	slim_int i, j;
	slim_char c[4];
	slim_int  eol_len;

	if (in_len == 0)
		return 0;

	if(in_base64_rev == slim_nil){
		in_base64_rev = (slim_char*)cSlim_base64_rev;
	}
	eol_len = slim_strlen(in_eol_code);

	i = 0; j = 0;
	while(i < in_len){
		/* 1st char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			if(in_s[i] == SLIM_C('%') && i+2 < in_len && slim_ishex(in_s[i+1]) && slim_ishex(in_s[i+2])) {
				c[0] = (slim_char)slim_ss_strtoui(&in_s[i+1], 2, slim_nil, slim_nil, 16);
				i += 3;
			}else{
				c[0] = in_s[i++];
			}
		}else{
			break;
		}

		/* 2nd char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			if(in_s[i] == SLIM_C('%') && i+2 < in_len && slim_ishex(in_s[i+1]) && slim_ishex(in_s[i+2])) {
				c[1] = (slim_char)slim_ss_strtoui(&in_s[i+1], 2, slim_nil, slim_nil, 16);
				i += 3;
			}else{
				c[1] = in_s[i++];
			}
		}else {
			c[1] = SLIM_C('='); /* XXX ??? */
		}

		/* 3rd char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			if(in_s[i] == SLIM_C('%') && i+2 < in_len && slim_ishex(in_s[i+1]) && slim_ishex(in_s[i+2])) {
				c[2] = (slim_char)slim_ss_strtoui(&in_s[i+1], 2, slim_nil, slim_nil, 16);
				i += 3;
			}else{
				c[2] = in_s[i++];
			}
		}else {
			c[2] = SLIM_C('=');
		}

		/* 4th char */
		if(slim_ss_prefix_ss(in_s + i, in_len - i, in_eol_code, eol_len)) {
			i += eol_len;
		}
		if(i < in_len) {
			if(in_s[i] == SLIM_C('%') && i+2 < in_len && slim_ishex(in_s[i+1]) && slim_ishex(in_s[i+2])) {
				c[3] = (slim_char)slim_ss_strtoui(&in_s[i+1], 2, slim_nil, slim_nil, 16);
				i += 3;
			}else{
				c[3] = in_s[i++];
			}
		}else {
			c[3] = SLIM_C('=');
		}

		if(out_buf != slim_nil)
			out_buf[j++] = D_BASE64_CHAR1(c);
		else
			j++;
		if( j == in_buflen) break;

		if (c[2] != '=') {
			if(out_buf != slim_nil)
				out_buf[j++] = D_BASE64_CHAR2(c);
			else
				j++;
			if( j == in_buflen) break;

			if (c[3] != '=') {
				if(out_buf != slim_nil)
					out_buf[j++] = D_BASE64_CHAR3(c);
				else
					j++;
				if( j == in_buflen) break;
			}
			else {
				break;
			}
		}
		else {
			break;
		}
	}

	return j;
}

enum {
	SLIM_INETUTIL_QP_NORMAL,
	SLIM_INETUTIL_QP_EQUAL,
	SLIM_INETUTIL_QP_TABSP,
	SLIM_INETUTIL_QPs
};

static slim_int
slim_inet_calcLineLength(slim_char *in_buf, slim_int in_len, slim_bool *out_is_eol)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_buf, in_len);
	*out_is_eol = slim_false;
	if(slim_splbefore_eol(ss)){
		if(ss[0].len >= 2 && ss[0].s[0] == SLIM_C('\x0D') && ss[0].s[1] == SLIM_C('\x0A')){
			*out_is_eol = slim_true;
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
		}
	}

	return ss[0].s - in_buf;
}

#define SLIM_MIME_ISQPNORMAL(c) ( ((((c) > 32)&&((c) < 61))||((((c) > 61)&&((c) < 127))) ) ? slim_true:slim_false)
#define SLIM_MIME_ISTABSP(c) ((((c)== 9)||((c)==32)) ? slim_true:slim_false)

slim_int
slim_quotedprintable_decode_oneline(
	slim_char *in_buf, slim_int in_read_len,
	slim_char *out_buf, slim_int *out_write_len)
{
	slim_int i, j;
	slim_int state;
	slim_char c;
	slim_bool eol;
	if((in_read_len == 0)||(out_buf == slim_nil)){
		goto error;
	}

	
	slim_inet_calcLineLength(in_buf,in_read_len,&eol);
	if(!eol) {
		goto error;
	}
	i = 0; j = 0;
	state = SLIM_INETUTIL_QP_NORMAL;
	while(i < in_read_len){
		c = in_buf[i];
		switch(state){
		case SLIM_INETUTIL_QP_NORMAL:
			if(c == SLIM_C('=')){
				state = SLIM_INETUTIL_QP_EQUAL;
				i++;
				continue;
			}else if(SLIM_MIME_ISTABSP(c)){
				state = SLIM_INETUTIL_QP_TABSP;
				continue;
			}else if(SLIM_MIME_ISQPNORMAL(c)){
				out_buf[j] = c;
				j++;
				i++;
				continue;
			}else if(c == SLIM_MIME_CR ){
				if( (i + 1 < in_read_len) && (in_buf[i+1] == SLIM_MIME_LF) ){
					out_buf[j] = SLIM_MIME_CR;
					out_buf[j + 1] = SLIM_MIME_LF;
					j += 2;
					i += 2;
					goto done;
				}
			}
		break;
		case SLIM_INETUTIL_QP_EQUAL:
			if(i + 1 < in_read_len){
				if(c == SLIM_MIME_CR ){
					if(in_buf[i+1] == SLIM_MIME_LF){
						/* softbreak */
						i += 2;
						goto done;
					}
				}else if(slim_isalnum(c)){
					if( slim_isalnum(in_buf[i+1]) ){
						out_buf[j] = (slim_char )(slim_ctoi(c) * 16 + slim_ctoi(in_buf[i+1]));
						j++;
						i += 2;
						state = SLIM_INETUTIL_QP_NORMAL;
						continue;
					}
				}
			}
			/* not required but for robustness */
			out_buf[j] = SLIM_C('=');
			j++;
			i++;
			state = SLIM_INETUTIL_QP_NORMAL;
			continue;
		break;
		case SLIM_INETUTIL_QP_TABSP:
			if(i + 2 < in_read_len){
				if((in_buf[i+1] == SLIM_MIME_CR )&&(in_buf[i+2] == SLIM_MIME_LF)){
					out_buf[j] = SLIM_MIME_CR;
					out_buf[j + 1] = SLIM_MIME_LF;
					j += 2;
					i += 3;
					goto done;
				}
			}
			out_buf[j] = c;
			j++;
			i++;
			state = SLIM_INETUTIL_QP_NORMAL;
			continue;
		break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		default:
			/* here we can not reach */
			SLIM_ASSERT(slim_false);
			goto error;
		break;
#endif
		}
		/* we discard current character */
		i++;
		continue;
	}
done:
	if(out_write_len){
		*out_write_len = j;
	}
	return i;
error:
	if(out_write_len){
		*out_write_len = 0;
	}
	return 0;
}


/* convert IPv6 address string to slim_ip_addr */
slim_bool
slim_inet_read_netaddr_v6(slim_char *in_s, slim_int in_len, slim_ip_addr *out_addr)
{
	slim_split_ss ss[2];
	slim_int i, omitted_index, max;
	slim_char* s;

	if (in_s[0] == SLIM_C('[') && in_s[in_len - 1] == SLIM_C(']')) {
		in_s++;
		in_len -= 2;
	}
	s = in_s;
	for (i=0; i<in_len; i++, s++)
		if (!slim_ishex(*s) && (*s != SLIM_C(':')))
			return slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	out_addr->fType = SLIM_IP_ADDR_TYPE_V6;
	omitted_index = -1;
	max = 8;
	for (i=0; i<max; i++) {
		if (slim_splboth_char(ss, SLIM_C(':'))) {
			slim_int val;
			if (ss[1].len == 0) {
				omitted_index = i << 1;
				i--;
				max--;
				continue;
			}
			val = slim_ss_strtoui(ss[1].s, ss[1].len, slim_nil, 0, 16);
			out_addr->fAddr[i << 1] = (slim_byte)((val >> 8) & 0xff);
			out_addr->fAddr[(i << 1) + 1] = (slim_byte)val;
			SLIM_ASSERT_TYPE(out_addr->fAddr[i << 1], slim_byte);
			SLIM_ASSERT_TYPE(out_addr->fAddr[(i << 1) + 1], slim_byte);
		} else {
			slim_int val = slim_ss_strtoui(ss[1].s, ss[1].len, slim_nil, 0, 16);
			out_addr->fAddr[i << 1] = (slim_byte)((val >> 8) & 0xff);
			out_addr->fAddr[(i << 1) + 1] = (slim_byte)val;
			SLIM_ASSERT_TYPE(out_addr->fAddr[i << 1], slim_byte);
			SLIM_ASSERT_TYPE(out_addr->fAddr[(i << 1) + 1], slim_byte);
			i++;
			break;
		}
	}
	if (i == 8)
		return slim_true;
	if (omitted_index >= 0) {
		slim_int omitted = 16 - i * 2;
		if (i) {
			slim_memmove (&out_addr->fAddr[omitted_index + omitted], &out_addr->fAddr[omitted_index], 16 - (omitted + omitted_index));
			for (i = 0; i < omitted; i++)
				out_addr->fAddr[i + omitted_index] = 0;
			return slim_true;
		}
	}
	return slim_false;
}

/* convert ip address string to slim_ip_addr */
slim_bool
slim_inet_read_netaddr(slim_char *in_s, slim_int in_len, slim_ip_addr *out_addr)
{
	slim_split_ss ss[2];
	slim_int i;
	slim_char* s;

	/* V4 */
	s = in_s;
	for (i=0; i<in_len; i++, s++)
		if (!slim_isdigit(*s) && (*s != SLIM_C('.')))
			return slim_inet_read_netaddr_v6(in_s, in_len, out_addr); /* Try IPv6 address */
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	out_addr->fType = SLIM_IP_ADDR_TYPE_V4;
	for (i=0; i<3; i++)
		if (slim_splboth_char(ss, SLIM_C('.'))) {
			out_addr->fAddr[i] = (slim_byte)slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
			SLIM_ASSERT_TYPE(out_addr->fAddr[i], slim_byte);
		} else
			return slim_false;
	if (ss[0].len > 0) {
		out_addr->fAddr[3] = (slim_byte)slim_ss_atoi(ss[0].s, ss[0].len, slim_nil, slim_nil);
		SLIM_ASSERT_TYPE(out_addr->fAddr[3], slim_byte);
		return slim_true;
	}
	return slim_false;
}

slim_int
slim_inet_read_cache_control(slim_char *in_s, slim_int in_len, slim_int *out_max_age, slim_bool *out_no_cache, slim_bool *out_no_store, slim_bool *out_must_revalidate)
{
	slim_int count = 0;
	slim_split_ss ss[3];
	slim_char *last_comma;
	/*
	  Cache-Control   = "Cache-Control" ":" 1#cache-directive

	  cache-directive = cache-request-directive
		              | cache-response-directive

	  cache-request-directive = (zapped ...)

	  cache-response-directive =
                    "public"
                  | "private" [ "=" <"> 1#field-name <"> ]
                  | "no-cache" [ "=" <"> 1#field-name <"> ]
                  | "no-store"
                  | "no-transform"
                  | "must-revalidate"
                  | "proxy-revalidate"
                  | "max-age" "=" delta-seconds
                  | cache-extension
	*/
	if(out_max_age)
		*out_max_age = -1;
	if(out_no_cache)
		*out_no_cache = slim_false;
	if(out_no_store)
		*out_no_store = slim_false;
	if(out_must_revalidate)
		*out_must_revalidate = slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	last_comma = in_s -1;
	while (ss[0].len > 0){
		slim_splbefore_delim(ss, SLIM_T(",\""));
		if(ss[0].len > 0){
			if(ss[0].s[0] == SLIM_C('"')){
				SLIM_SS_INC(ss[0].s, ss[0].len);
				slim_splafter_char(ss, SLIM_C('"'));
				continue;
			}else if(ss[0].s[0] == SLIM_C(',')){
				ss[1].s = last_comma + 1;
				ss[1].len = ss[0].s - ss[1].s;
				last_comma = ss[0].s;
				SLIM_SS_INC(ss[0].s, ss[0].len);
			}
		}else{
			ss[1].s = last_comma + 1;
			ss[1].len = ss[0].s - ss[1].s;
		}
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if(ss[1].len < 1)
			continue;
		if (slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_SS("max-age"))) {
			slim_splboth_char(&ss[1], SLIM_C('='));
			slim_ss_zapwhite(&ss[1].s, &ss[1].len);
			slim_ss_zapwhite(&ss[2].s, &ss[2].len);
			if(slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_SS("max-age")) && ss[1].len > 0){
				if(out_max_age)
					*out_max_age = slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
				count++;
			}
		} else if (slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_SS("no-cache"))) {
			slim_splbefore_char(&ss[1], SLIM_C('='));
			slim_ss_zapwhite(&ss[2].s, &ss[2].len);
			if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("no-cache"))){
				if(out_no_cache)
					*out_no_cache = slim_true;
				count++;
			}
		} else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_SS("no-store"))) {
			if(out_no_store)
				*out_no_store = slim_true;
			count++;
		} else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_SS("must-revalidate"))) {
			if(out_must_revalidate)
				*out_must_revalidate = slim_true;
			count++;
		}

	}
	return count;
}

/* inout_ss[0] = trailing string
 * inout_ss[1] = disposition-type
 * inout_ss[2] = filename
 * inout_ss[3] = creation-date
 * inout_ss[4] = modification-date
 * inout_ss[5] = read-date
 * inout_ss[6] = size
 * (ss[x].s == slim_nil) means "does not exist"
 */
slim_bool
slim_inet_split_content_disposition(slim_split_ss *inout_ss)
{
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX];

	if (inout_ss[0].len == 0)
		return slim_false;
	SLIM_SPLIT_SS_SET(ss[0], slim_nil, 0);
	inout_ss[2] = inout_ss[3] = inout_ss[4] = inout_ss[5] = inout_ss[6] = ss[0];

	ss[0] = inout_ss[0];
	slim_splbefore_char(ss, SLIM_C(';'));
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	inout_ss[1] = ss[1];

	while(ss[0].len > 0){
		if(!slim_inet_split_header_params(ss))
			continue;
		if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("filename"), 8)){
			inout_ss[2] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("creation-date"), 13)){
			inout_ss[3] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("modification-date"), 17)){
			inout_ss[4] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("read-date"), 9)){
			inout_ss[5] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("size"), 4)){
			inout_ss[6] = ss[1];
		}
	}
	inout_ss[0] = ss[0];
	return slim_true;
}

slim_bool
slim_inet_read_content_disposition(slim_split_ss *inout_ss, slim_bool *out_attachment)
{
	slim_split_ss ss[7];

	if(out_attachment)
		*out_attachment = slim_false;
	ss[0] = inout_ss[0];
	if(!slim_inet_split_content_disposition(ss))
		return slim_false;
	if(out_attachment && ss[1].len > 0 &&
	   slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("attachment"), 10))
		*out_attachment = slim_true;
	inout_ss[1] = ss[2];
	return slim_true;
}

/* output:
 * inout_ss[0] = value of "boundary"
 * inout_ss[1] = value of "type"
 * inout_ss[2] = value of "start"
 * inout_ss[3] = value of "start-info"
 */
slim_bool
slim_inet_split_multipart_x(slim_split_ss *inout_ss)
{
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX];

	ss[0] = inout_ss[0];

	inout_ss[0].s = inout_ss[0].s + inout_ss[0].len;
	inout_ss[0].len = 0;
	inout_ss[3] = inout_ss[2] = inout_ss[1] = inout_ss[0];

	if(!slim_splbefore_char(ss, SLIM_C(';')))
		return slim_false;

	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	if(!slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_T("multipart/"), 10))
		return slim_false;

	while(ss[0].len > 0){
		if(!slim_inet_split_header_params(ss))
			continue;
		if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("boundary"), 8)){
			inout_ss[0] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("type"), 4)){
			inout_ss[1] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("start"), 5)){
			inout_ss[2] = ss[1];
		}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("start-info"), 10)){
			inout_ss[3] = ss[1];
		}
	}
	return slim_true;
}

/* return HTTP status code and off-len of status line */
slim_int
slim_inet_read_http_status_line(TString in_header, slim_int *out_off, slim_int *out_len,
	slim_int *out_phrase_off, slim_int *out_phrase_len)
{
	slim_split_ss ss[4];
	slim_char *s;
	slim_int status_code = -1;

	if (out_off)
		*out_off = 0;
	if (out_len)
		*out_len = 0;

	/* off is -1 means that 'SP Reason-Phrase' is omitted. */
	if (out_phrase_off)
		*out_phrase_off = -1;
	if (out_phrase_len)
		*out_phrase_len = 0;

	if (in_header) {
		s = TString_Locate(in_header);
		SLIM_SPLIT_SS_SET(ss[0], s, slim_strlen(s));

		if (slim_splbefore_istr(ss, SLIM_T("HTTP/"))) {	/* skip leading garbage */
			if (slim_splafter_eol(ss)) {
				if (out_off)
					*out_off = ss[1].s - s;
				if (out_len)
					*out_len = ss[1].len;
				slim_splbefore_eol(&ss[1]);
				if (slim_spltoken_delim_ctype(&ss[2], SLIM_CLIB_CTYPE_WHITE)) {
					slim_ss_skipwhite(&ss[2].s, &ss[2].len);
					/* status code is represented as 3 digit */
					status_code = slim_ss_atoi(ss[2].s, 3, slim_nil, slim_nil);

					if (out_phrase_off || out_phrase_len) {
						if (slim_splboth_char(&ss[2], SLIM_C(' '))) {
							if (out_phrase_off)
								*out_phrase_off = ss[2].s - s;
							if (out_phrase_len)
								*out_phrase_len = ss[2].len;
						}
					}
				}
			}
		}

		TString_Unlocate(in_header);
	}

	return status_code;
}

/*
	HTTP/1.1(and HTTP/1.0) headers can be folded onto multiple lines if the
	continuation line begins with a space or horizontal tab. All linear
	white space, including folding, has the same semantics as SP.
	LWS = [CRLF] 1*( SP | HT )
*/

static slim_bool
slim_is_sp_or_ht(slim_int c)
{
	return 	slim_isascii_sp(c) || slim_istab(c);
}

slim_int
slim_inet_normalize_http_multiline_headers(slim_vhandle in_buf, slim_int *inout_buf_len)
{
	slim_split_ss ss[3];
	slim_char *header_buf;
	slim_int move_offset, new_buf_len;

	header_buf = slim_vhandle_locate(in_buf);
	SLIM_SPLIT_SS_SET(ss[0], header_buf, *inout_buf_len);
	new_buf_len = *inout_buf_len;

	while (slim_splboth_eol(ss) && ss[0].len > 0) {
		ss[2] = ss[1];
		move_offset = 0;
		if (slim_isascii_sp(*ss[0].s) || slim_istab(*ss[0].s)) {
			/* multiline header, replace [CRLF] 1*( SP | HT ) sequence to single SP */
			slim_splbefore_span_ctype_proc(ss, slim_is_sp_or_ht);
			move_offset = (ss[2].s + ss[2].len + 1) - ss[0].s;
			slim_memmove(ss[2].s + ss[2].len + 1, ss[0].s, ss[0].len);
			*(ss[2].s + ss[2].len) = SLIM_C(' ');
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, move_offset);
			new_buf_len += move_offset;	
		}
	}

	slim_vhandle_unlocate(in_buf);

	SLIM_ASSERT(new_buf_len <= *inout_buf_len);
	if (new_buf_len < *inout_buf_len) {
		/* shrink buffer */
		if (!slim_vhandle_realloc(in_buf, new_buf_len))
			return SLIM_E_NOMEM;
		*inout_buf_len = new_buf_len;
	}
	return SLIM_E_OK;
}

/* compare two paths and determine their relation */
slim_int
slim_inet_cmp_path(slim_char *in_path1, slim_int in_path1_len,
				   slim_char *in_path2, slim_int in_path2_len)
{
	slim_int result;

	SLIM_ENTER(slim_inet_cmp_path);

	if (in_path1 == slim_nil && in_path2 == slim_nil)
		return SLIM_INET_PATH_SAME;
	if (in_path1 == slim_nil || in_path2 == slim_nil)
		return SLIM_INET_PATH_COUSIN;

	if (in_path1_len == 0 && in_path2_len == 0)
		return SLIM_INET_PATH_SAME;
	if (in_path1_len == 0)
		return SLIM_INET_PATH_ANCESTOR;
	if (in_path2_len == 0)
		return SLIM_INET_PATH_DESCENDANT;

	if (in_path1_len == in_path2_len) {
		if (slim_ss_streq_ss(in_path1, in_path1_len, in_path2, in_path2_len))
			result = SLIM_INET_PATH_SAME;
		else
			result = SLIM_INET_PATH_COUSIN;
	} else if (in_path1_len > in_path2_len) {
		if (in_path1[in_path2_len - 1] != SLIM_C('/')) {
			result = SLIM_INET_PATH_COUSIN;
		} else if (slim_ss_prefix_ss(in_path1, in_path1_len, in_path2, in_path2_len)) {
			if (in_path1_len == in_path2_len + 1)
				result = SLIM_INET_PATH_SAME;
			else
				result = SLIM_INET_PATH_DESCENDANT;
		} else {
			result = SLIM_INET_PATH_COUSIN;
		}
	} else {	/* in_path1_len < in_path2_len */
		if (in_path2[in_path1_len - 1] != SLIM_C('/')) {
			result = SLIM_INET_PATH_COUSIN;
		} else if (slim_ss_prefix_ss(in_path2, in_path2_len, in_path1, in_path1_len)) {
			if (in_path2_len == in_path1_len + 1)
				result = SLIM_INET_PATH_SAME;
			else
				result = SLIM_INET_PATH_ANCESTOR;
		} else {
			result = SLIM_INET_PATH_COUSIN;
		}
	}

	return result;
}

slim_bool
slim_inet_check_suffix(slim_char *in_n, slim_int in_nlen, slim_char *in_s)
{
	slim_split_ss name[2], suffix[2];

	if (!in_s)
		return slim_false;

	SLIM_SPLIT_SS_SET(name[0], in_n, in_nlen);
	SLIM_SPLIT_SS_SET(suffix[0], in_s, slim_strlen(in_s));

	if (suffix[0].len == 0)
		return slim_true;

	if (!slim_rsplboth_char(name, SLIM_C('.')))
		return slim_false;

	while(suffix[0].len > 0) {
		slim_splbefore_span_ctype(suffix, SLIM_CLIB_CTYPE_WHITE_OR_COMMA);
		if (suffix[0].len <= 0)
			break;
		slim_splbefore_delim_ctype(suffix, SLIM_CLIB_CTYPE_WHITE_OR_COMMA);
		if (slim_ss_istreq_ss(name[1].s, name[1].len, suffix[1].s, suffix[1].len))
			return slim_true;
		SLIM_ASSERT(suffix[1].len > 0);
	}
	return slim_false;
}

/* it is better to make unique boundary string every time	*/
/*   this function use magic number produced by dice		*/
slim_char *
slim_inet_get_mime_boundary(slim_bool in_end)
{
	if (in_end) {
		return SLIM_T("-----------------------------3943144700513--\015\012");
	} else {
		return SLIM_T("-----------------------------3943144700513\015\012");
	}
}

/*
	boundary := 0*69<bchars> bcharsnospace

	bchars := bcharsnospace / " "

	bcharsnospace := 
		DIGIT / ALPHA / "'" / "(" / ")" /
		"+" / "_" / "," / "-" / "." /
		"/" / ":" / "=" / "?"
*/
#ifndef SLIM_MIME_BOUNDARY_SIZE
#define SLIM_MIME_BOUNDARY_SIZE	42
#endif

/*
 * For safety, we only use DIGIT and ALPHA.
 * Don't use "=" becuase some CGI scripts can't read boundary including "=".
 */
SLIM_PRIVATE SLIM_ROM slim_char cSlim_bchars[] = 
	"0123456789" "abcdefghijklmnopqrstuvwxyz" "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

TString
slim_inet_make_boundary(void)
{
	slim_int i, rand;
	TString boundary;
	slim_char *s;

	boundary = String_NewSS(slim_nil, SLIM_MIME_BOUNDARY_SIZE);
	if (boundary == slim_nil)
		return slim_nil;

	s = TString_Locate(boundary);
	for (i = 0; i < SLIM_MIME_BOUNDARY_SIZE; ++i) {
		rand = slim_random(sizeof(cSlim_bchars) - 1 /* null terminator */ );
		SLIM_ASSERT(rand >= 0 && rand < sizeof(cSlim_bchars) - 1);
		s[i] = cSlim_bchars[rand];
	}
	TString_Unlocate(boundary);

	return boundary;
}

SLIM_API slim_bool
slim_inet_read_content_range(slim_char *in_s, slim_int in_len, slim_int *out_first_byte_pos,
							 slim_int *out_last_byte_pos, slim_int *out_instance_length)
{
	slim_char *s;
	slim_int len, first, last, total;
	slim_split_ss ss[3];

	if (out_first_byte_pos)
		*out_first_byte_pos = -1;
	if (out_last_byte_pos)
		*out_last_byte_pos = -1;
	if (out_instance_length)
		*out_instance_length = -1;

	if (in_len == 0)
		return slim_false;
	s = in_s; len = in_len;
	slim_ss_zapwhite(&s, &len);
	SLIM_SPLIT_SS_SET(ss[0], s, len);

	if (!slim_splboth_char(ss, SLIM_C(' ')))
		return slim_false;
	if (!slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("bytes"), 5))
		return slim_false;
	if (!slim_splboth_char(ss, SLIM_C('/')) || ss[0].len <= 0)
		return slim_false;

	if (ss[0].len == 1 && ss[0].s[0] == SLIM_C('*')) {
		total = -1;
	} else {
		total = slim_ss_atoi(ss[0].s, ss[0].len, &s, &len);
		if (len > 0 || total <= 0)
			return slim_false;
	}

	if (ss[1].len == 1 && ss[1].s[0] == SLIM_C('*')) {
		first = last = -1;
	} else {
		if (!slim_splboth_char(&ss[1], SLIM_C('-')))
			return slim_false;
		first = slim_ss_atoi(ss[2].s, ss[2].len, &s, &len);
		if (len > 0 || first < 0)
			return slim_false;
		last = slim_ss_atoi(ss[1].s, ss[1].len, &s, &len);
		if (len > 0 || last < 0 || last < first || (total > 0 && total < last))
			return slim_false;
	}

	if (out_first_byte_pos)
		*out_first_byte_pos = first;
	if (out_last_byte_pos)
		*out_last_byte_pos = last;
	if (out_instance_length)
		*out_instance_length = total;
	
	return slim_true;
}

SLIM_API slim_int
slim_inet_check_206_headers(slim_split_ss *in_header_ss,
	slim_split_ss *in_etag_ss, slim_split_ss *in_last_mod_ss,
	slim_int in_first_byte_pos, slim_int in_last_byte_pos,
	slim_int in_content_len, slim_int in_body_len)
{
	slim_int first_pos, last_pos, bytes;
	slim_split_ss ss[3];

	SLIM_ASSERT(in_first_byte_pos >= 0);

	if (in_header_ss == slim_nil || in_header_ss->s == slim_nil || in_header_ss->len <= 0) {
		return SLIM_E_GENERIC;
	}

	if (in_etag_ss != slim_nil && in_etag_ss->s != slim_nil && in_etag_ss->len > 0) {
		ss[0] = *in_header_ss;
		if (slim_inet_split_header_id(&ss[0], SLIM_HTTPHDR_ETAG)) {
			if (!slim_ss_streq_ss(ss[1].s, ss[1].len, in_etag_ss->s, in_etag_ss->len)) {
				return SLIM_E_GENERIC;
			}
		}
	}

	if (in_last_mod_ss != slim_nil && in_last_mod_ss->s != slim_nil && in_last_mod_ss->len > 0) {
		ss[0] = *in_header_ss;
		if (slim_inet_split_header_id(&ss[0], SLIM_HTTPHDR_LAST_MODIFIED)) {
			if (!slim_ss_streq_ss(ss[1].s, ss[1].len, in_last_mod_ss->s, in_last_mod_ss->len)) {
				return SLIM_E_GENERIC;
			}
		}
	}

	ss[0] = *in_header_ss;
	if (slim_inet_split_header_id(&ss[0], SLIM_HTTPHDR_CONTENT_RANGE)) {
		if (slim_inet_read_content_range(ss[1].s, ss[1].len, &first_pos, &last_pos, &bytes)) {
			if (first_pos < 0 || last_pos < 0) {
				return SLIM_E_GENERIC;
			}
			if (bytes >= 0 && in_content_len >= 0 && in_content_len != bytes) {
				return SLIM_E_INVAL;
			}
			if (in_first_byte_pos != first_pos) {
				return SLIM_E_INVAL;
			}
			if (in_last_byte_pos >= 0 && in_last_byte_pos != last_pos) {
				return SLIM_E_INVAL;
			}
			/*
			 * Message body is chunk-encoded or compressed if in_body_len < 0.
			 * In these case this function doesn't check Content-Range because
			 * the function uses only HTTP headers.
			 */
			if (in_body_len >= 0 && in_body_len != last_pos - first_pos + 1) {
				return SLIM_E_GENERIC;
			}
		} else {
			return SLIM_E_GENERIC;
		}
	}

	return SLIM_E_OK;
}

slim_int
slim_inet_parse_content_range(TString in_header, slim_int in_status_code, slim_int in_content_length,
	slim_int *out_first_byte_pos, slim_int *out_partial_len, slim_int *out_instance_length)
{
	slim_split_ss ss[3];
	slim_int err, first, last, total;

	SLIM_INT_UNINITIALIZE(first);
	SLIM_INT_UNINITIALIZE(last);
	SLIM_INT_UNINITIALIZE(total);

	if (in_header) {
		SLIM_SPLIT_SS_SET(ss[0], TString_Locate(in_header), TString_Length(in_header));
		if (slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Range_)) {
			if (slim_inet_read_content_range(ss[1].s, ss[1].len, &first, &last, &total)) {
				if (in_status_code == SLIM_HTTP_CODE_Partial_Content && (first < 0 || last < 0))
					err = SLIM_E_INVAL;
				else
					err = SLIM_E_OK;
			} else {
				err = SLIM_E_INVAL;
			}
		} else {
			err = SLIM_E_NOTFOUND;
		}
		TString_Unlocate(in_header);
	} else {
		err =  SLIM_E_NOTFOUND;
	}

	if (err != SLIM_E_OK) {
		first = 0;
		last = in_content_length - 1;
		total = in_content_length;
	}

	if (out_first_byte_pos)
		*out_first_byte_pos = first;
	if (out_partial_len)
		*out_partial_len = last - first + 1;
	if (out_instance_length)
		*out_instance_length = total;
	return err;
}
