/*
	slim_idn.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#define SLIM_IDN_MAX_DOMAIN_LABEL_LEN	63
#define SLIM_IDN_ACE_PREFIX_LEN			4

#define SLIM_IDN_FLAG_NONE					0x00000000
#define SLIM_IDN_FLAG_ALLOW_UNASSIGNED		0x00000001
#define SLIM_IDN_FLAG_USE_STD3_ASCII_RULES	0x00000002

static slim_bool
slim_idn_is_ascii(slim_word *in_cp, slim_int in_len)
{
	slim_int i;

	for (i = 0; i < in_len; ++i) {
		if (in_cp[i] > 0x0000007F)
			return slim_false;
	}

	return slim_true;
}

static slim_bool
slim_idn_has_non_ldn(slim_word *in_cp, slim_int in_len)
{
	slim_int i;
	slim_word cp;

	for (i = 0; i < in_len; ++i) {
		cp = in_cp[i];
		if ((0x00000000 <= cp && cp <= 0x0000002C) ||
			(0x0000002E <= cp && cp <= 0x0000002F) ||
			(0x0000003A <= cp && cp <= 0x00000040) ||
			(0x0000005B <= cp && cp <= 0x00000060) ||
			(0x0000007B <= cp && cp <= 0x0000007F))
			return slim_true;
	}

	return slim_false;
}

static slim_bool
slim_idn_has_ace_prefix(slim_word *in_cp, slim_int in_len)
{
	if (in_len < 4)
		return slim_false;

	if (in_cp[0] != SLIM_C('x') || in_cp[1] != SLIM_C('n') ||
		in_cp[2] != SLIM_C('-') || in_cp[3] != SLIM_C('-'))
		return slim_false;

	return slim_true;
}

static void
slim_idn_to_lower(slim_word *in_cp, slim_int in_len)
{
	slim_int i;

	for (i = 0; i < in_len; ++i) {
		if (in_cp[i] >= SLIM_C('A') && in_cp[i] <= SLIM_C('Z'))
			in_cp[i] += 0x00000020;
	}
}

static slim_bool
slim_idn_split_domain(slim_split_ss *inout_ss)
{
	slim_word cp;
	slim_byte *buf;
	slim_int i, len;

	if (inout_ss[0].len <= 0)
		return slim_false;

	inout_ss[1] = inout_ss[0];

	buf = inout_ss[0].s;
	len = inout_ss[0].len;

	for (i = 0; i < len; i += 4) {
		SLIM_ASSERT(i + 4 <= len);
		cp = SLIM_PEEK_32_BE_UA(buf + i);
		if (cp == 0x0000002E || cp == 0x00003002 || cp == 0x0000FF0E || cp == 0x0000FF61) {
			/* separator */
			inout_ss[0].s = &buf[i + 4];
			inout_ss[0].len = len - (i + 4);
			inout_ss[1].len = i;
			return slim_true;
		}
	}

	inout_ss[0].len = 0;

	return slim_false;
}

/*
	Return Value:
		[1, 63]
		SLIM_E_INVAL
		SLIM_E_GENERIC
*/
static slim_int
slim_idn_to_ascii(slim_int in_flag, slim_byte *in_buf, slim_int in_len, slim_char *out_ace)
{
	slim_int i, result;
	slim_int cp_len, ace_len;
	slim_word *cp_buf;

	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT((in_len % 4) == 0);	/* UCS-4 */
	SLIM_ASSERT(out_ace != slim_nil);

	cp_buf = slim_memory_alloc(sizeof(slim_word) * in_len / 4);
	if (cp_buf == slim_nil)
		return SLIM_E_NOMEM;

	cp_len = 0;
	for (i = 0; i < in_len; i += 4) {
		cp_buf[cp_len++] = SLIM_PEEK_32_BE_UA(in_buf + i);
	}

	/*== STEP 1 ==*/
	if (slim_idn_is_ascii(cp_buf, cp_len)) {
		slim_idn_to_lower(cp_buf, cp_len);
		goto step3;
	}

	/*== STEP 2 ==*/
	cp_len = slim_nameprep(cp_buf, cp_len);
	if (cp_len < 0) {
		result = SLIM_E_INVAL;
		goto end;
	}

step3:
	/*== STEP 3 ==*/
	if ((in_flag & SLIM_IDN_FLAG_USE_STD3_ASCII_RULES) != 0) {
		/*-- STEP 3-a --*/
		if (slim_idn_has_non_ldn(cp_buf, cp_len)) {
			result = SLIM_E_INVAL;
			goto end;
		}

		/*-- STEP 3-b --*/
		if (cp_buf[0] == SLIM_C('-') || 
			cp_buf[cp_len - 1] == SLIM_C('-')) {
			result = SLIM_E_INVAL;
			goto end;
		}
	}

	/*== STEP 4 ==*/
	if (slim_idn_is_ascii(cp_buf, cp_len)) {
		if (cp_len > SLIM_IDN_MAX_DOMAIN_LABEL_LEN) {
			result = SLIM_E_INVAL;
			goto end;
		}
		for (i = 0; i < cp_len; ++i)
			out_ace[i] = (slim_char)(cp_buf[i] & 0x0000007F);
		result = cp_len;
		goto step8;
	}

	/*== STEP 5 ==*/
	if (slim_idn_has_ace_prefix(cp_buf, cp_len)) {
		result = SLIM_E_INVAL;
		goto end;
	}

	/*== STEP 6 ==*/
	ace_len = slim_punycode_encode(
				cp_buf, cp_len, 
				SLIM_IDN_MAX_DOMAIN_LABEL_LEN - SLIM_IDN_ACE_PREFIX_LEN, 
				out_ace + SLIM_IDN_ACE_PREFIX_LEN);
	if (ace_len < 0) {
		result = ace_len;
		goto end;
	}

	/*== STEP 7 ==*/
	out_ace[0] = SLIM_C('x');
	out_ace[1] = SLIM_C('n');
	out_ace[2] = SLIM_C('-');
	out_ace[3] = SLIM_C('-');
	result = 4 + ace_len;

step8:
	/*== STEP 8 ==*/
	if (result < 1 || result > SLIM_IDN_MAX_DOMAIN_LABEL_LEN)
		result = SLIM_E_INVAL;

end:
	slim_memory_free(cp_buf);

	return result;
}

/*
	Return Value:
		[0, 63]
		SLIM_E_NOMEM
		SLIM_E_INVAL
		SLIM_E_GENERIC
*/
static slim_int
slim_idn_to_unicode(slim_int in_flag, slim_byte *in_buf, slim_int in_len, slim_word *out_cp)
{
	slim_int i, cp_len, result;
	slim_int tmp_len, len;
	slim_word *cp_buf, *tmp_buf;
	slim_char *ace_buf;
	slim_byte *tmp2;

	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT((in_len % 4) == 0);	/* UCS-4 */
	SLIM_ASSERT(out_cp != slim_nil);

	cp_buf = slim_nil;
	tmp_buf = slim_nil;
	ace_buf = slim_nil;

	result = SLIM_E_NOMEM;

	cp_buf = slim_memory_alloc(sizeof(slim_word) * in_len / 4);
	if (cp_buf == slim_nil)
		goto end;

	tmp_buf = slim_memory_alloc(sizeof(slim_word) * SLIM_IDN_MAX_DOMAIN_LABEL_LEN);
	if (tmp_buf == slim_nil)
		goto end;

	ace_buf = slim_memory_alloc(SLIM_IDN_MAX_DOMAIN_LABEL_LEN);
	if (ace_buf == slim_nil)
		goto end;

	cp_len = 0;
	for (i = 0; i < in_len; i += 4) {
		cp_buf[cp_len++] = SLIM_PEEK_32_BE_UA(in_buf + i);
	}

	/*== STEP 1 ==*/
	if (slim_idn_is_ascii(cp_buf, cp_len)) {
		slim_idn_to_lower(cp_buf, cp_len);
		goto step3;
	}

	/*== STEP 2 ==*/
	cp_len = slim_nameprep(cp_buf, cp_len);
	if (cp_len < 0) {
		result = cp_len;
		goto end;
	}

step3:
	/*== STEP 3 ==*/
	if (cp_len <= SLIM_IDN_ACE_PREFIX_LEN || !slim_idn_has_ace_prefix(cp_buf, cp_len)) {
		result = SLIM_E_INVAL;
		goto end;
	}

	/*== STEP 4 ==*/
	/*== STEP 5 ==*/
	tmp_len = slim_punycode_decode(
				cp_buf + SLIM_IDN_ACE_PREFIX_LEN, 
				cp_len - SLIM_IDN_ACE_PREFIX_LEN, 
				SLIM_IDN_MAX_DOMAIN_LABEL_LEN, tmp_buf);
	if (tmp_len < 0) {
		result = tmp_len;
		goto end;
	}

	/*== STEP 6 ==*/
	tmp2 = slim_memory_alloc(tmp_len * 4);
	if (tmp2 == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}
	for (i = 0; i < tmp_len; ++i) {
		SLIM_POKE_32_BE_UA(tmp2 + i * 4, tmp_buf[i]);
	}
	len = slim_idn_to_ascii(in_flag, tmp2, tmp_len * 4, ace_buf);
	slim_memory_free(tmp2);
	if (len < 0) {
		result = len;
		goto end;
	}

	/*== STEP 7 ==*/
	if (len != cp_len) {
		result = SLIM_E_INVAL;
		goto end;
	}
	for (i = 0; i < len; ++i) {
		if (cp_buf[i] != (slim_word)ace_buf[i]) {
			result = SLIM_E_INVAL;
			goto end;
		}
	}

	slim_memcpy(out_cp, tmp_buf, sizeof(slim_word) * tmp_len);
	result = tmp_len;

end:
	if (ace_buf != slim_nil)
		slim_memory_free(ace_buf);
	if (tmp_buf != slim_nil)
		slim_memory_free(tmp_buf);
	if (cp_buf != slim_nil)
		slim_memory_free(cp_buf);

	return result;
}

static slim_int
slim_idn_percent_decode(slim_char *in_s, slim_int in_len, slim_char *out_buf)
{
	slim_split_ss ss[2];
	slim_char c;
	slim_int off;
	
	off = 0;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_splafter_char(ss, SLIM_C('%'))) {
		if (out_buf != slim_nil) {
			slim_memcpy(out_buf + off, ss[1].s, ss[1].len);
		}
		off += ss[1].len;
		if(ss[0].len > 2 && slim_ishex(ss[0].s[0]) && slim_ishex(ss[0].s[1])) {
			c = (slim_char)slim_ss_strtoui(&ss[0].s[0], 2, slim_nil, slim_nil, 16);
			if (out_buf != slim_nil) {
				slim_memcpy(out_buf + off - 1, &c, 1); /* cover "%" */
			}
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
		}
	}
	if (ss[1].s != slim_nil && ss[1].len > 0){
		if (out_buf != slim_nil) {
			slim_memcpy(out_buf + off, ss[1].s, ss[1].len);
		}
		off += ss[1].len;
	}
	
	return (off == in_len)? -1 : off;
}

slim_int
slim_convert_idn_to_ascii_x(slim_split_ss *in_ss, slim_int in_charset, TString *out_str)
{
	TString str;
	TStringFormatCookie cookie;
	slim_split_ss ss[2], ss_src;
	slim_char *buf, *ace_buf, *pctd_buf;
	slim_int err, len, ace_len, str_len, pctd_len;
	slim_bool found_separator;

	*out_str = slim_nil;
	if (in_ss->len <= 0)
		return SLIM_E_INVAL;

	/*do pencent decode */
	pctd_buf = slim_nil;
	pctd_len = slim_idn_percent_decode(in_ss->s, in_ss->len, slim_nil);
	if (pctd_len > 0) {
		pctd_buf = slim_memory_alloc(pctd_len);
		if (pctd_buf == slim_nil) {
			return SLIM_E_NOMEM;
		}
		pctd_len = slim_idn_percent_decode(in_ss->s, in_ss->len, pctd_buf);
		SLIM_SPLIT_SS_SET(ss_src, pctd_buf, pctd_len);
	} else {
		SLIM_SPLIT_SS_SET(ss_src, in_ss->s, in_ss->len);
	}

	len = CharSet_Convert(slim_nil, &ss_src, SLIM_CHARSET_UCS_4BE, in_charset);
	if (len <= 0) {
		if (pctd_buf != slim_nil) {
			slim_memory_free(pctd_buf);
		}
		return SLIM_E_INVAL;
	}

	buf = slim_memory_alloc(len + SLIM_IDN_MAX_DOMAIN_LABEL_LEN);
	if (buf == slim_nil) {
		if (pctd_buf != slim_nil) {
			slim_memory_free(pctd_buf);
		}
		return SLIM_E_NOMEM;
	}
	ace_buf = buf + len;
	str = String_NewSS(slim_nil, 0);
	if (str == slim_nil) {
		slim_memory_free(buf);
		if (pctd_buf != slim_nil) {
			slim_memory_free(pctd_buf);
		}
		return SLIM_E_NOMEM;
	}

	TString_ContinueFormat(str, &cookie, 0);
	len = CharSet_Convert(buf, &ss_src, SLIM_CHARSET_UCS_4BE, in_charset);
	if (len > 0) {
		err = SLIM_E_OK;
		SLIM_SPLIT_SS_SET(ss[0], buf, len);
		while (ss[0].len > 0) {
			found_separator = slim_idn_split_domain(&ss[0]);
			if (ss[1].len > 0) {
				ace_len = slim_idn_to_ascii(SLIM_FLAG_NONE, ss[1].s, ss[1].len, ace_buf);
				if (ace_len > 0) {
					if (!TString_FormatSS(str, &cookie, ace_buf, ace_len)) {
						err = SLIM_E_NOMEM;
						break;
					}
				} else {
					err = (ace_len == SLIM_E_NOMEM) ? SLIM_E_NOMEM : SLIM_E_INVAL;
					break;
				}
			}
			if (found_separator) {
				if (!TString_FormatChar(str, &cookie, SLIM_C('.'))) {
					err = SLIM_E_NOMEM;
					break;
				}
			}
		}
	} else {
		err = SLIM_E_INVAL;
	}
	str_len = TString_EndFormat(str, &cookie);
	slim_memory_free(buf);
	if (pctd_buf != slim_nil) {
		slim_memory_free(pctd_buf);
	}

	if (err == SLIM_E_OK) {
		*out_str = str;
		return str_len;
	}
	TString_Delete(str);
	return err;
}

slim_int
slim_convert_idn_to_unicode_x(slim_split_ss *in_ss, slim_int in_charset, TString *out_str)
{
	TString str;
	TStringFormatCookie cookie;
	slim_split_ss ss[2];
	slim_char *buf, *ace_buf;
	slim_word *uni_buf;
	slim_int err, len, uni_len, ace_len, str_len, i;
	slim_byte tmp[4];
	slim_bool found_separator;

	*out_str = slim_nil;
	if (in_ss->len <= 0)
		return SLIM_E_INVAL;

	len = CharSet_Convert(slim_nil, in_ss, SLIM_CHARSET_UCS_4BE, in_charset);
	if (len <= 0)
		return SLIM_E_INVAL;

	buf = slim_memory_alloc(len);
	if (buf == slim_nil)
		return SLIM_E_NOMEM;
	uni_buf = slim_memory_alloc(sizeof(slim_word) * SLIM_IDN_MAX_DOMAIN_LABEL_LEN);
	if (uni_buf == slim_nil) {
		slim_memory_free(buf);
		return SLIM_E_NOMEM;
	}
	ace_buf = (slim_char *)uni_buf;

	str = String_NewSS(slim_nil, 0);
	if (str == slim_nil) {
		slim_memory_free(buf);
		slim_memory_free(uni_buf);
		return SLIM_E_NOMEM;
	}

	TString_ContinueFormat(str, &cookie, 0);
	len = CharSet_Convert(buf, in_ss, SLIM_CHARSET_UCS_4BE, in_charset);
	if (len > 0) {
		err = SLIM_E_OK;
		SLIM_SPLIT_SS_SET(ss[0], buf, len);
		while (ss[0].len > 0) {
			found_separator = slim_idn_split_domain(&ss[0]);
			if (ss[1].len > 0) {
				uni_len = slim_idn_to_unicode(SLIM_FLAG_NONE, ss[1].s, ss[1].len, uni_buf);
				if (uni_len > 0) {
					for (i = 0; i < uni_len; i++) {
						SLIM_POKE_32_BE_UA(tmp, uni_buf[i]);
						if (!TString_FormatConvertedSS(str, &cookie, tmp, 4, 
							in_charset, SLIM_CHARSET_UCS_4BE, slim_nil)) {
							err = SLIM_E_NOMEM;
							break;
						}
					}
				} else if (uni_len == SLIM_E_NOMEM) {
					err = SLIM_E_NOMEM;
					break;
				} else {
					ace_len = slim_idn_to_ascii(SLIM_FLAG_NONE, ss[1].s, ss[1].len, ace_buf);
					if (ace_len > 0) {
						if (!TString_FormatConvertedSS(str, &cookie, ace_buf, ace_len, 
							in_charset, SLIM_CHARSET_US_ASCII, slim_nil)) {
							err = SLIM_E_NOMEM;
							break;
						}
					} else {
						err = (ace_len == SLIM_E_NOMEM) ? SLIM_E_NOMEM : SLIM_E_INVAL;
						break;
					}
				}
			}
			if (found_separator) {
				if (!TString_FormatChar(str, &cookie, SLIM_C('.'))) {
					err = SLIM_E_NOMEM;
					break;
				}
			}
		}
	} else {
		err = SLIM_E_INVAL;
	}
	str_len = TString_EndFormat(str, &cookie);
	slim_memory_free(uni_buf);
	slim_memory_free(buf);

	if (err == SLIM_E_OK) {
		*out_str = str;
		return str_len;
	}
	TString_Delete(str);
	return err;
}
