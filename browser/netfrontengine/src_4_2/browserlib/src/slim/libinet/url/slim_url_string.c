/*
	slim_url_string.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/* variable */

/* function */

slim_int
slim_url_ss_scheme(slim_char *in_s, slim_int in_len, slim_split_ss *out_ss)
{
	slim_char *s;
	slim_int len, c;
	slim_bool valid_scheme, colon_found;

	/* assume that leading and trailing whitespaces is zapped by slim_ss_zapwhite() */

	out_ss->s = in_s;
	out_ss->len = 0;
	s = in_s;
	len = in_len;
	valid_scheme = colon_found = slim_false;
	while (len > 0) {
		c = *s;
		if (c == SLIM_C(':')) {
			if (valid_scheme) {
				out_ss->len = s - in_s + 1;
				return SLIM_E_OK;
			}
			colon_found = slim_true;
		} else if (c == SLIM_C('/') || c == SLIM_C('?') || c == SLIM_C('#')) {
			break;
		} else if (s == in_s) {
			valid_scheme = slim_isalpha(c);
		} else if (valid_scheme) {
			valid_scheme = (slim_isalnum(c) || c == SLIM_C('-') || c == SLIM_C('.') || c == SLIM_C('+'));
		}
		s++;
		len--;
	}
	return colon_found ? SLIM_E_INVAL : SLIM_E_NOTFOUND;
}

slim_bool
slim_url_is_absolute(slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss;
	slim_ss_zapwhite(&in_s, &in_len);
	return slim_url_ss_scheme(in_s, in_len, &ss) == SLIM_E_OK;
}

static void
slim_split_url_ss_x(slim_char *in_spec, slim_int in_len, slim_int in_flag, slim_split_ss *inout_ss)
{
	slim_split_ss ss[2];

	SLIM_ENTER(slim_split_url_ss_x);

	/* "//" authority path "?" query "#" fragment */
	/* |--AUTHORITY--|                            */	/* AUTHORITY includes "//"	 	*/
	/*               |-----FILE-----|             */
	/* 	             |PATH|                       */
	/*	                    |-QUERY-|             */	/* QUERY includes first "?"	 	*/
	/*                                |-FRAGMNET-|*/	/* FRAGMENT includes first "#"	*/

	/* check fragment */
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_FRAGMENT], in_spec + in_len, 0);
	if (in_flag & SLIM_URL_SCHEMEFLAG_HAS_FRAGMENT) {
		SLIM_SPLIT_SS_SET(ss[0], in_spec, in_len);
		if (slim_splbefore_char(ss, SLIM_C('#'))) {
			inout_ss[SLIM_SPLITURL_FRAGMENT] = ss[0];
			in_len = ss[1].len;
		}
	}

	/* check authority */
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_AUTHORITY], in_spec, 0);
	if (in_flag & SLIM_URL_SCHEMEFLAG_HIERARCHICAL) {
		SLIM_SPLIT_SS_SET(ss[0], in_spec, in_len);
		if (slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_T("//"), 2)){
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
			slim_splbefore_delim(ss, SLIM_T("/?"));
			inout_ss[SLIM_SPLITURL_AUTHORITY].s = ss[1].s - 2;
			inout_ss[SLIM_SPLITURL_AUTHORITY].len = ss[1].len + 2;
			in_spec = ss[0].s, in_len = ss[0].len;
		}
	}

	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_FILE], in_spec, in_len);
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_PATH], in_spec, in_len);
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_QUERY], in_spec + in_len, 0);
	if (in_flag & SLIM_URL_SCHEMEFLAG_HAS_QUERY) {
		SLIM_SPLIT_SS_SET(ss[0], in_spec, in_len);
		slim_splbefore_char(ss, SLIM_C('?'));
		inout_ss[SLIM_SPLITURL_PATH] = ss[1];
		inout_ss[SLIM_SPLITURL_QUERY] = ss[0];
	}
}

static void
slim_split_url_ss_authority(slim_int in_flag, slim_bool in_use_port, slim_split_ss *inout_ss)
{
	slim_split_ss ss[3], host_port;

	SLIM_ENTER(slim_split_url_ss_authority);
	
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_USERINFO], inout_ss[SLIM_SPLITURL_AUTHORITY].s, 0);
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_HOST], inout_ss[SLIM_SPLITURL_AUTHORITY].s, 0);
	SLIM_SPLIT_SS_SET(inout_ss[SLIM_SPLITURL_PORT], inout_ss[SLIM_SPLITURL_AUTHORITY].s, 0);
	if (in_flag & SLIM_URL_SCHEMEFLAG_HIERARCHICAL) {
		SLIM_SPLIT_SS_SET(ss[0], inout_ss[SLIM_SPLITURL_AUTHORITY].s, inout_ss[SLIM_SPLITURL_AUTHORITY].len);
		if (slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_T("//"), 2)){
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);

			/* userinfo */
			if (in_flag & SLIM_URL_SCHEMEFLAG_HAS_USERINFO) {
				if (slim_splboth_char(ss, SLIM_C('@'))) {
					inout_ss[SLIM_SPLITURL_USERINFO] = ss[1];
				} else {
					ss[0] = ss[1];
				}
			}

			/* host:port */
			if (in_use_port) {
				host_port = ss[0];
				if (slim_splafter_char(ss, SLIM_C('[')) && slim_splafter_char(ss, SLIM_C(']'))) {
					/* skip ':' in IPv6address */
				} else {
					ss[0] = host_port;
				}
				if (slim_splboth_char(ss, SLIM_C(':'))) {
					SLIM_ASSERT(host_port.len > 0);
					inout_ss[SLIM_SPLITURL_PORT] = ss[0];
					if (inout_ss[SLIM_SPLITURL_PORT].len > 0) {
						inout_ss[SLIM_SPLITURL_HOST].s = host_port.s;
						inout_ss[SLIM_SPLITURL_HOST].len = host_port.len - inout_ss[SLIM_SPLITURL_PORT].len - 1;
					} else if (inout_ss[SLIM_SPLITURL_PORT].len == 0) {
						/* skip ':' 
						 * [xxx:] : port num is nothing
						 * [ : ] : host is nothing && port num is nothing
						 * */
						inout_ss[SLIM_SPLITURL_HOST].s = host_port.s;
						inout_ss[SLIM_SPLITURL_HOST].len = host_port.len - 1;
					} else {
						SLIM_ASSERT(slim_false);
						inout_ss[SLIM_SPLITURL_HOST].s = host_port.s;
						inout_ss[SLIM_SPLITURL_HOST].s = 0;
					}
				} else {
					SLIM_ASSERT(ss[0].len == 0);
					inout_ss[SLIM_SPLITURL_PORT] = ss[0];
					inout_ss[SLIM_SPLITURL_HOST] = host_port;
				}
			} else {
				inout_ss[SLIM_SPLITURL_HOST] = ss[0];
				inout_ss[SLIM_SPLITURL_PORT].s = ss[0].s + ss[0].len;
				inout_ss[SLIM_SPLITURL_PORT].len = 0;
			}
		}
	}
}

static slim_int
slim_urlss_portnum(slim_split_ss *in_ss, slim_int in_default_port, slim_int *out_len)
{
	slim_char *trail, *c;
	slim_int port, len, i;

	if (in_ss[SLIM_SPLITURL_PORT].len > 0) {
		c = in_ss[SLIM_SPLITURL_PORT].s;
		for (i = 0; i < in_ss[SLIM_SPLITURL_PORT].len; i++) {
			if (!slim_isdigit(c[i])) {
				if (out_len) {
					*out_len = in_ss[SLIM_SPLITURL_PORT].len;
				}
				return -1;
			}
		}
		port = slim_ss_atoui(in_ss[SLIM_SPLITURL_PORT].s, in_ss[SLIM_SPLITURL_PORT].len, &trail, slim_nil);
		len = trail - in_ss[SLIM_SPLITURL_PORT].s;
		if (len > 0) {
			if (out_len)
				*out_len = len;
			return port;
		}
	}
	if (out_len)
		*out_len = 0;
	return in_default_port;
}

static slim_bool
slim_urlss_cmp(slim_split_ss *in_s, slim_split_ss *in_t,
			   slim_char *in_default_host_s, slim_char *in_default_host_t,
			   slim_int in_default_port_s, slim_int in_default_port_t,
			   slim_int in_flag)
{
	slim_split_ss host1, host2;
	slim_int mask, index, port1, port2, port_len1, port_len2;
	slim_bool ok, ign_case;
	
	ok = slim_false;
	for(mask = SLIM_URLSS_CMP_SCHEME; mask <= SLIM_URLSS_CMP_FRAGMENT; mask <<= 1){
		if(!(in_flag & mask))
			continue;

		ign_case = slim_false;
		switch(mask){
		case SLIM_URLSS_CMP_SCHEME:
			index = SLIM_SPLITURL_SCHEME;
			ign_case = slim_true;
			break;
		case SLIM_URLSS_CMP_USERINFO:
			index = SLIM_SPLITURL_USERINFO;
			break;
		case SLIM_URLSS_CMP_HOST:
			host1 = in_s[SLIM_SPLITURL_HOST];
			if (in_default_host_s != slim_nil &&
				in_s[SLIM_SPLITURL_USERINFO].len == 0 &&
				in_s[SLIM_SPLITURL_HOST].len == 0) {
				port1 = slim_urlss_portnum(in_s, in_default_port_s, slim_nil);
				if (port1 == in_default_port_s) {
					host1.s = in_default_host_s;
					host1.len = slim_strlen(in_default_host_s);
				}
			}
			host2 = in_t[SLIM_SPLITURL_HOST];
			if (in_default_host_t != slim_nil &&
				in_t[SLIM_SPLITURL_USERINFO].len == 0 &&
				in_t[SLIM_SPLITURL_HOST].len == 0) {
				port2 = slim_urlss_portnum(in_t, in_default_port_t, slim_nil);
				if (port2 == in_default_port_t) {
					host2.s = in_default_host_t;
					host2.len = slim_strlen(in_default_host_t);
				}
			}

			ok = slim_ss_istreq_ss(host1.s, host1.len, host2.s, host2.len);
			if (ok)
				continue;
			goto exit_loop;
		case SLIM_URLSS_CMP_PORT:
			port1 = slim_urlss_portnum(in_s, in_default_port_s, &port_len1);
			port2 = slim_urlss_portnum(in_t, in_default_port_t, &port_len2);

			if ((port1 == -1) && (port2 == -1)) {
				ok = slim_ss_istreq_ss(in_s[SLIM_SPLITURL_PORT].s, port_len1, in_t[SLIM_SPLITURL_PORT].s, port_len2);
			} else {
				ok = (port1 == port2);
			}
			if (ok)
				continue;
			goto exit_loop;
		case SLIM_URLSS_CMP_PATH:
			index = SLIM_SPLITURL_PATH;
			break;
		case SLIM_URLSS_CMP_QUERY:
			index = SLIM_SPLITURL_QUERY;
			break;
		case SLIM_URLSS_CMP_FRAGMENT:
			index = SLIM_SPLITURL_FRAGMENT;
			break;
		default:
			SLIM_ASSERT(slim_false);
			goto exit_loop;
		}

		if(ign_case)
			ok = slim_ss_istreq_ss(in_s[index].s, in_s[index].len, in_t[index].s, in_t[index].len);
		else
			ok = slim_ss_streq_ss(in_s[index].s, in_s[index].len, in_t[index].s, in_t[index].len);

		if(!ok)
			break;
	}
exit_loop:
	return ok;
}

#define URI_FRMT_BUF(s, len)	((s) != slim_nil ? (s) + (len) : slim_nil)

static slim_int
slim_format_conv_uri_part(slim_char *out_s, slim_split_ss *in_ss, slim_int in_flag)
{
	slim_char *s;
	slim_int src_len, dest_len, ch, prev_ch, pct_first_ch, pct_ch, pct_offset;
	slim_bool pct_decode;

	SLIM_INT_UNINITIALIZE(pct_first_ch);

	s = in_ss->s;
	src_len = in_ss->len;
	dest_len = 0;
	pct_offset = 0;
	prev_ch = 0;

	for (; src_len > 0; s++, src_len--) {
		ch = *s;

		/* percent-decode */
		if (pct_offset > 0) {
			if (pct_offset == 1) {
				if (slim_ishex(ch)) {
					pct_first_ch = ch;
					pct_offset = 2;
					continue;
				} else {
					pct_offset = 0;
					dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
					prev_ch = SLIM_C('%');
				}
			} else {
				SLIM_ASSERT(pct_offset == 2);
				pct_offset = 0;
				if (slim_ishex(ch)) {
					pct_ch = (slim_ctoi((slim_char)pct_first_ch) << 4) | slim_ctoi((slim_char)ch);
					if (slim_isalnum(pct_ch)) {
						pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_UNRESERVED);
					} else if (slim_isnonascii(pct_ch)) {
						pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_NONASCII);
					} else if (pct_ch == SLIM_C(' ')) {
						pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_SPACE);
					} else if (slim_iscntrl_low(pct_ch)) {
						pct_decode = slim_false;
					} else {
						SLIM_ASSERT(slim_isgraph(pct_ch));
						if (in_flag & SLIM_URI_CONV_USE_RFC2396) {
							if (slim_isrfc2396_unreserved(pct_ch)) {
								pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_UNRESERVED);
							} else if (slim_isrfc2396_reserved(pct_ch)) {
								pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_RESERVED);
							} else {
								pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_SYMBOL);
							}
						} else {
							if (slim_isrfc3986_unreserved(pct_ch)) {
								pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_UNRESERVED);
							} else if (slim_isrfc3986_reserved(pct_ch)) {
								pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_RESERVED);
							} else {
								pct_decode = (in_flag & SLIM_URI_CONV_PCTDEC_SYMBOL);
							}
						}
					}
					if (pct_decode) {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), pct_ch);
					} else {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
						if (in_flag & SLIM_URI_CONV_PCTCASE) {
							dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), slim_toupper(pct_first_ch));
							dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), slim_toupper(ch));
						} else {
							dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), pct_first_ch);
							dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), ch);
						}
					}
					prev_ch = pct_ch;
					continue;
				} else {
					dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
					if ((in_flag & SLIM_URI_CONV_LOWERCASE) && slim_isupper(pct_first_ch)) {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), slim_tolower(pct_first_ch));
					} else {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), pct_first_ch);
					}
					prev_ch = pct_first_ch;
				}
			}
		}

		/* percent-encode */
		if (slim_isgraph(ch)) {
			if (ch == SLIM_C('%')) {
				pct_offset = 1;
			} else if (ch == SLIM_C('|') && prev_ch <= 0x7F) {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('|'));
			} else if (slim_isupper(ch)) {
				if (in_flag & SLIM_URI_CONV_LOWERCASE) {
					dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), slim_tolower(ch));
				} else {
					dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), ch);
				}
			} else if (in_flag & SLIM_URI_CONV_PCTENC_SYMBOL) {
				if (in_flag & SLIM_URI_CONV_USE_RFC2396) {
					if (slim_isrfc2396_unreserved(ch) || slim_isrfc2396_reserved(ch) || ch == SLIM_C('#')) {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), ch);
					} else {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
						dest_len += slim_format_binary(URI_FRMT_BUF(out_s, dest_len), (slim_byte *)s, 1, slim_true);
					}
				} else {
					if (slim_isrfc3986_unreserved(ch) || slim_isrfc3986_reserved(ch)) {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), ch);
					} else {
						dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
						dest_len += slim_format_binary(URI_FRMT_BUF(out_s, dest_len), (slim_byte *)s, 1, slim_true);
					}
				}
			} else {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), ch);
			}
		} else if (ch >= 0x80) {
			if (in_flag & SLIM_URI_CONV_PCTENC_NONASCII) {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
				dest_len += slim_format_binary(URI_FRMT_BUF(out_s, dest_len), (slim_byte *)s, 1, slim_true);
			} else {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C(' '));
			}
		} else if (ch == SLIM_C(' ')) {
			if (in_flag & SLIM_URI_CONV_PCTENC_SPACE) {
				dest_len += slim_format_ss(URI_FRMT_BUF(out_s, dest_len), SLIM_T("%20"), 3);
			} else {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C(' '));
			}
		} else {
			SLIM_ASSERT(slim_iscntrl_low(ch));
			if (in_flag & SLIM_URI_CONV_PCTENC_CTRL) {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
				dest_len += slim_format_binary(URI_FRMT_BUF(out_s, dest_len), (slim_byte *)s, 1, slim_true);
			}
		}
		prev_ch = ch;
	}
	if (pct_offset > 0) {
		dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), SLIM_C('%'));
		if (pct_offset > 1) {
			if ((in_flag & SLIM_URI_CONV_LOWERCASE) && slim_isupper(pct_first_ch)) {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), slim_tolower(pct_first_ch));
			} else {
				dest_len += slim_format_char(URI_FRMT_BUF(out_s, dest_len), pct_first_ch);
			}
		}
	}
	return dest_len;
}

slim_bool
TString_FormatConvURIPart(TString self, TStringFormatCookie *inout_cookie,
						  slim_split_ss *in_ss, slim_int in_flag)
{
	slim_int format_len, prev_offset;

	format_len = slim_format_conv_uri_part(slim_nil, in_ss, in_flag);

	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;

	prev_offset = inout_cookie->fOffset;
	inout_cookie->fOffset = prev_offset + slim_format_conv_uri_part(
		inout_cookie->fBuf + inout_cookie->fOffset, in_ss, in_flag);

	return slim_true;
}


/* API */

/* SLIM_URL_CHECKDOT_OR_SKIP assumes that (len > idx) and (s[idx] != '/') */
#define SLIM_URL_CHECKDOT_OR_SKIP(s, len, idx) (						\
	(*((s) + (idx)) == '.')				? ((idx)++, slim_true)		:	\
	(*((s) + (idx)) != '%')				? ((idx)++, slim_false)		:	\
	((len) == (idx) + 1				||									\
	 *((s) + (idx) + 1) != '2')			? ((idx)++, slim_false)		:	\
	((len) == (idx) + 2				||									\
	 (*((s) + (idx) + 2) != 'E'	&&										\
	  *((s) + (idx) + 2) != 'e'))		? ((idx) += 2, slim_false)	:	\
										  ((idx) += 3, slim_true)		\
	)

static slim_char *
URLString_Simplify(slim_split_ss *in_base_path, slim_split_ss *inout_path)
{
	slim_char *s, *p, *q;
	slim_int slen, plen, idx;
	slim_bool ok;

	SLIM_ENTER(URLString_Simplify);

	slen = in_base_path->len + inout_path->len;
	SLIM_ASSERT(slen > 0);
	s = slim_memory_alloc(slen);
	if (s == slim_nil)
		return slim_nil;
	if (in_base_path->s != slim_nil)
		slim_memcpy(s, in_base_path->s, in_base_path->len);
	slim_memcpy(s + in_base_path->len, inout_path->s, inout_path->len);

	/* Note: SLIM_URL_CHECKDOT_OR_SKIP would modify idx */
	p = s; plen = slen;
	while (plen > 0) {
		idx = 0;
		if (p[0] == '/') {
			idx++;
			ok = (plen > idx && p[idx] != '/' && SLIM_URL_CHECKDOT_OR_SKIP(p, plen, idx));
			if (ok) {
				if (plen == idx) {							/* end with "/." => "/" */
					slen -= plen - 1; break;
				} else if (p[idx] == '/') {					/* "/./" => "/" */
					idx++;
					slim_memmove(&p[1], &p[idx], plen - idx);
					slen -= idx - 1; plen -= idx - 1; continue;
				} else {
					ok = SLIM_URL_CHECKDOT_OR_SKIP(p, plen, idx) &&
						(plen == idx || p[idx++] == '/');	/* end with "/.." or "/../" */
				}
			}
		} else if (plen == slen) {
			ok = SLIM_URL_CHECKDOT_OR_SKIP(p, plen, idx) &&
				(plen == idx || p[idx] == '/' || SLIM_URL_CHECKDOT_OR_SKIP(p, plen, idx));
			if (ok) {
				if (plen == idx) {							/* alone "." ".." => "" */
					slen = 0; break;
				} else if (p[idx++] == '/') {				/* start with "./" "../" => "" */
					slim_memmove(p, &p[idx], plen - idx);
					slen -= idx; plen -= idx; continue;
				} else {
					ok = slim_false;
				}
			}
		} else {
			idx++; ok = slim_false;
		}
		if (ok) {
			for (q = p; q > s && *(--q) != '/'; )
				;
			q[0] = '/';
			if (plen == idx) {	/* alone "????/.." => "/" ; or end with "/????/.." => "/" */
				slen = q - s + 1; break;
			} else {			/* start with "????/../" => "/" ; or start with "/????/../" => "/" */
				slim_memmove(&q[1], &p[idx], plen - idx);
				slen -= &p[idx] - &q[1];
				p = q; plen = s + slen - p;
			}
		} else {
			SLIM_SS_FORWARD(p, plen, idx);
		}
	}

	inout_path->s = s;
	inout_path->len = slen;
	return s;
}

/* throw SLIM_E_INVAL, SLIM_E_NOMEM */
slim_int
URLString_MakeAbsoluteURL(TURLString in_base, slim_char *in_s, slim_int in_len, TURLSchemeInfoClass *in_class,
	TURLString *out_url, slim_int *out_scheme_id)
{
	return URLSchemeInfo_MakeResolvedURLX(in_class, in_base, in_s, in_len,
		SLIM_CHARSET_US_ASCII /* Ugh!: */, SLIM_CHARSET_US_ASCII /* Ugh!: */,
		SLIM_URI_CONV_PCTENC_SPACE | SLIM_URI_CONV_PCTENC_NONASCII,
		SLIM_URIRSLV_FLAG_SKIP_EOL_CHECK,
		out_url, out_scheme_id, slim_nil);
}


struct TURLEscapeArg_ {
	slim_char *fPtr;
	slim_bool fEscapeNonASCII;
	slim_bool fReplaceBackSlash;
};
typedef struct TURLEscapeArg_ TURLEscapeArg;

static slim_int
StrForeach_EscapeURL(TI18NChar *in_ch, slim_opaque in_arg)
{
	TURLEscapeArg *arg;

	SLIM_ENTER(StrForeach_EscapeURL);

	arg = (TURLEscapeArg *)in_arg;

	if (arg->fEscapeNonASCII && 
		in_ch->fType != SLIM_I18NCHAR_TYPE_ASCII && in_ch->fType != SLIM_I18NCHAR_TYPE_CTRL) {
		arg->fPtr += slim_format_rfc2396_escape(arg->fPtr, in_ch->fChar, in_ch->fBytes, slim_true /* UPPER CASE */ );
	} else if (in_ch->fBytes == 1 && in_ch->fChar[0] == SLIM_C(' ')) {
		arg->fPtr += slim_format_ss(arg->fPtr, SLIM_T("%20"), 3);
	} else if (arg->fReplaceBackSlash && in_ch->fBytes == 1 && in_ch->fChar[0] == SLIM_C('\\')) {
		/* '\' is used in many site on Windows */
		arg->fPtr += slim_format_char(arg->fPtr, SLIM_C('/'));
	} else if (in_ch->fType != SLIM_I18NCHAR_TYPE_CTRL) {
		arg->fPtr += slim_format_ss(arg->fPtr, in_ch->fChar, in_ch->fBytes);
	} else {
		/* else ... control characters should be ignored */
		(void)0;
	}

	return SLIM_POLL_CONTINUE;
}

slim_int
slim_url_format_escape_ss(slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TURLEscapeArg arg;
	TI18NString str;
	slim_char *s;
	slim_int len;

	if (out_buf == slim_nil)
		return in_len * 3;

	slim_split_url_ss(in_s, in_len, ss);

	arg.fPtr = out_buf;

	/* scheme */
	if (ss[SLIM_SPLITURL_SCHEME].len > 0) {
		arg.fEscapeNonASCII = slim_false;
		arg.fReplaceBackSlash = slim_false;
		s = ss[SLIM_SPLITURL_SCHEME].s;
		len = ss[SLIM_SPLITURL_SCHEME].len;
		TI18NString_Init(&str, s, len, in_charset);
		TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);
	}

	/* authority */
	if (ss[SLIM_SPLITURL_AUTHORITY].len > 0) {
		arg.fPtr += slim_format_ss(arg.fPtr, SLIM_T("//"), 2);

		/* userinfo */
		if (ss[SLIM_SPLITURL_USERINFO].len > 0) {
			arg.fEscapeNonASCII = slim_false;
			arg.fReplaceBackSlash = slim_false;
			s = ss[SLIM_SPLITURL_USERINFO].s;
			len = ss[SLIM_SPLITURL_USERINFO].len;
			TI18NString_Init(&str, s, len, in_charset);
			TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);

			arg.fPtr += slim_format_char(arg.fPtr, SLIM_C('@'));
		}

		/* host */
		if (ss[SLIM_SPLITURL_HOST].len > 0) {
			arg.fEscapeNonASCII = slim_true;
			arg.fReplaceBackSlash = slim_true;
			s = ss[SLIM_SPLITURL_HOST].s;
			len = ss[SLIM_SPLITURL_HOST].len;
			TI18NString_Init(&str, s, len, in_charset);
			TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);
		}

		/* port */
		if (ss[SLIM_SPLITURL_PORT].len > 0) {
			arg.fPtr += slim_format_char(arg.fPtr, SLIM_C(':'));

			arg.fEscapeNonASCII = slim_false;
			arg.fReplaceBackSlash = slim_false;
			s = ss[SLIM_SPLITURL_PORT].s;
			len = ss[SLIM_SPLITURL_PORT].len;
			TI18NString_Init(&str, s, len, in_charset);
			TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);
		}
	}

	/* path */
	if (ss[SLIM_SPLITURL_PATH].len > 0) {
		arg.fEscapeNonASCII = slim_true;
		arg.fReplaceBackSlash = slim_true;
		s = ss[SLIM_SPLITURL_PATH].s;
		len = ss[SLIM_SPLITURL_PATH].len;
		TI18NString_Init(&str, s, len, in_charset);
		TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);
	}

	/* query */
	if (ss[SLIM_SPLITURL_QUERY].len > 0) {
		arg.fEscapeNonASCII = slim_true;
		arg.fReplaceBackSlash = slim_false;
		s = ss[SLIM_SPLITURL_QUERY].s;
		len = ss[SLIM_SPLITURL_QUERY].len;
		TI18NString_Init(&str, s, len, in_charset);
		TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);
	}

	/* fragment */
	if (ss[SLIM_SPLITURL_FRAGMENT].len > 0) {
		arg.fEscapeNonASCII = slim_true;
		arg.fReplaceBackSlash = slim_false;
		s = ss[SLIM_SPLITURL_FRAGMENT].s;
		len = ss[SLIM_SPLITURL_FRAGMENT].len;
		TI18NString_Init(&str, s, len, in_charset);
		TI18NString_Foreach(&str, StrForeach_EscapeURL, (slim_opaque)&arg);
	}

	return arg.fPtr - out_buf;
}

slim_int
slim_url_format_unescape_ss(slim_char *out_buf, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	slim_int written_len = 0, written_char;
	slim_char *write_ptr = out_buf;

	if(!out_buf)
		return in_len;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while(ss[0].len > 0){
		slim_splbefore_char(ss, SLIM_C('%'));
		slim_memcpy(write_ptr, ss[1].s, ss[1].len);
		write_ptr += ss[1].len;
		written_len += ss[1].len;
		if(ss[0].len == 0)
			break;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(ss[0].len < 2 || !slim_ishex(ss[0].s[0]) || !slim_ishex(ss[0].s[1])){
			written_char = SLIM_C('%');
		}else{
			written_char = slim_ss_strtoui(ss[0].s, 2, slim_nil, slim_nil, 16);
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
		}
		write_ptr[0] = (slim_char)written_char;
		write_ptr += 1;
		written_len += 1;
	}
	return written_len;
}

slim_int
URLString_MakeEscapedAbsURL(TURLString in_base, slim_char *in_s, slim_int in_len, 
	slim_int in_chset, slim_int in_to_charset, TURLSchemeInfoClass *in_scheme_class,
	TURLString *out_url, slim_int *out_url_charset)
{
	slim_int pct_conv_flag, resolve_flag;

	pct_conv_flag = SLIM_URI_CONV_PCTENC_SPACE | SLIM_URI_CONV_PCTENC_SYMBOL | SLIM_URI_CONV_PCTENC_NONASCII;
	if (in_scheme_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_IDN)
		resolve_flag = SLIM_URIRSLV_FLAG_USE_IDN;
	else
		resolve_flag = SLIM_FLAG_NONE;

	return URLSchemeInfo_MakeResolvedURLX(in_scheme_class, in_base, in_s, in_len,
		in_chset, in_to_charset, pct_conv_flag, resolve_flag,
		out_url, slim_nil, out_url_charset);
}

slim_bool
TURLString_IsSameScheme(TURLString self, slim_char *in_scheme, slim_int in_len)
{
	slim_char *s;
	slim_bool result;

	SLIM_ENTER(TURLString_IsSameScheme);
	
	s = TURLString_Locate(self);
	result = slim_ss_iprefix_ss(s, TURLString_Length(self), in_scheme, in_len);
	TURLString_Unlocate(self);
	return result;
}

SLIM_API slim_bool
TURLString_IsHTTP(TURLString self)
{
	return TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_http_, SLIM_TKLEN_SCHEME_http_);
}

SLIM_API slim_bool
TURLString_IsHTTPS(TURLString self)
{
	return TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_https_, SLIM_TKLEN_SCHEME_https_);
}
 

SLIM_API slim_bool
TURLString_IsDVB(TURLString self)
{
	return TURLString_IsSameScheme(self, SLIM_TKNAM_SCHEME_dvb_, SLIM_TKLEN_SCHEME_dvb_);
}

slim_bool
TURLString_CompareSS(TURLString self, slim_char *in_s, slim_int in_len, slim_int in_flag)
{
	TURLSchemeInfo *info;
	slim_split_ss ss_s[SLIM_SPLITURL_SPLITS], ss_t[SLIM_SPLITURL_SPLITS];
	slim_char *def_host_s, *def_host_t;
	slim_int def_port_s, def_port_t;
	slim_bool ok;
	
	slim_split_url_ss(TURLString_Locate(self), TURLString_Length(self), ss_s);
	slim_split_url_ss(in_s, in_len, ss_t);

	/* get default host/port of specific schemes (for backward compatibility) */
	def_host_s = def_host_t = slim_nil;
	def_port_s = def_port_t = -1;
	info = URLSchemeInfo_FindSS(ss_s[SLIM_SPLITURL_SCHEME].s, ss_s[SLIM_SPLITURL_SCHEME].len);
	if (info != slim_nil) {
		switch (info->fBase.fID) {
		case SLIM_TKID_SCHEME_http_:
			def_port_s = SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT;
			break;
		case SLIM_TKID_SCHEME_https_:
			def_port_s = SLIM_HTTP_STREAM_DEFAULT_HTTPS_PORT;
			break;
		case SLIM_TKID_SCHEME_file_:
			def_host_s = SLIM_T("localhost");
			break;
		case SLIM_TKID_SCHEME_pict_:
			def_host_s = SLIM_T("www.wapforum.org");
			def_port_s = SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT;
			break;
		default:
			break;
		}
	}
	info = URLSchemeInfo_FindSS(ss_t[SLIM_SPLITURL_SCHEME].s, ss_t[SLIM_SPLITURL_SCHEME].len);
	if (info != slim_nil) {
		switch (info->fBase.fID) {
		case SLIM_TKID_SCHEME_http_:
			def_port_t = SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT;
			break;
		case SLIM_TKID_SCHEME_https_:
			def_port_t = SLIM_HTTP_STREAM_DEFAULT_HTTPS_PORT;
			break;
		case SLIM_TKID_SCHEME_file_:
			def_host_t = SLIM_T("localhost");
			break;
		case SLIM_TKID_SCHEME_pict_:
			def_host_t = SLIM_T("www.wapforum.org");
			def_port_t = SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT;
			break;
		default:
			break;
		}
	}

	ok = slim_urlss_cmp(ss_s, ss_t, def_host_s, def_host_t, def_port_s, def_port_t, in_flag);

	TURLString_Unlocate(self);
	return ok;
}

slim_bool
TURLString_CompareUS(TURLString self, TURLString in_url, slim_int in_flag)
{
	slim_bool ok;

	ok = TURLString_CompareSS(self, TURLString_Locate(in_url), TURLString_Length(in_url), in_flag);
	TURLString_Unlocate(in_url);
	return ok;
}

slim_int
TURLString_MakeURLWithoutQuery(TURLString self, TURLSchemeInfoClass *in_class, TURLString *out_url)
{
	slim_bool ok;
	slim_char *str;
	slim_int len;
	TString tmp;
	TStringFormatCookie cookie;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];

	SLIM_ASSERT(out_url != slim_nil);

	*out_url = slim_nil;

	str = TURLString_Lock(self);
	len = TURLString_Length(self);

	URLSchemeInfo_SplitURL(in_class, str, len, ss);

	if (ss[SLIM_SPLITURL_QUERY].len <= 0) {
		TURLString_Unlock(self);
		*out_url = URLString_NewUS(self);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		return SLIM_E_OK;
#else
		return (*out_url != slim_nil ? SLIM_E_OK : SLIM_E_NOMEM);
#endif
	}

	tmp = String_NewSS(str, ss[SLIM_SPLITURL_PATH].s - str + ss[SLIM_SPLITURL_PATH].len);
	if (tmp == slim_nil) {
		TURLString_Unlock(self);
		return SLIM_E_NOMEM;
	}

	ok = slim_true;
	TString_ContinueFormat(tmp, &cookie, ss[SLIM_SPLITURL_PATH].s - str + ss[SLIM_SPLITURL_PATH].len);
	if (ss[SLIM_SPLITURL_FRAGMENT].len > 0) {
		ok = TString_FormatSS(tmp, &cookie, 
			ss[SLIM_SPLITURL_FRAGMENT].s, ss[SLIM_SPLITURL_FRAGMENT].len);
	}
	TString_EndFormat(tmp, &cookie);

	TURLString_Unlock(self);

	if (ok) {
		*out_url = URLString_NewTS(tmp);
	} else {
		*out_url = slim_nil;
	}
	TString_Delete(tmp);

	return (*out_url != slim_nil ? SLIM_E_OK : SLIM_E_NOMEM);
}

slim_int
TURLString_MakeFragmentString(TURLString self, TURLSchemeInfoClass *in_class, TString *out_fragment)
{
	TString fragment = slim_nil;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_int err;

	URLSchemeInfo_SplitURL(in_class, TURLString_Lock(self), TURLString_Length(self), ss);
	if (ss[SLIM_SPLITURL_FRAGMENT].len > 0) {
		fragment = String_NewSS(ss[SLIM_SPLITURL_FRAGMENT].s, ss[SLIM_SPLITURL_FRAGMENT].len);
		err = (fragment ? SLIM_E_OK : SLIM_E_NOMEM);
	} else {
		err = SLIM_E_NOTFOUND;
	}
	TURLString_Unlock(self);
	*out_fragment = fragment;
	return err;
}

slim_int
TURLString_MakeURLWithoutFragment(TURLString self, TURLSchemeInfoClass *in_class, TURLString *out_url)
{
	TURLString url = slim_nil;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *str;
	slim_int len;
	str = TURLString_Lock(self);
	len = TURLString_Length(self);
	URLSchemeInfo_SplitURL(in_class, str, len, ss);
	if(ss[SLIM_SPLITURL_FRAGMENT].len > 0){
		url = URLString_NewSS(str, len - ss[SLIM_SPLITURL_FRAGMENT].len);
	}else{
		url = URLString_NewUS(self);
	}
	TURLString_Unlock(self);
	*out_url = url;
	return url ? SLIM_E_OK : SLIM_E_NOMEM;
}

/* assume that self is an absolute url */
slim_int
TURLString_MakeCanonicalRootURL(TURLString self, TURLSchemeInfoClass *in_class, TURLString *out_url)
{
	slim_char *str, *buf, *s;
	slim_int len, err;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TURLString url;

	/* "http://aaa:bbb@ccc:1111/ddd?eee#fff" -> "http://ccc:111" */

	SLIM_UNINITIALIZE(url = slim_nil);

	SLIM_ASSERT(out_url != slim_nil);
	err = SLIM_E_INVAL;
	*out_url = slim_nil;

	str = TURLString_Lock(self);
	URLSchemeInfo_SplitURL(in_class, str, TURLString_Length(self), ss);
	len = ss[SLIM_SPLITURL_SCHEME].len + ss[SLIM_SPLITURL_HOST].len;
	if (len > 0) {
		if (ss[SLIM_SPLITURL_USERINFO].len > 0) {
			len += 2;	/* "//" */
			if (ss[SLIM_SPLITURL_PORT].len > 0)
				len += 1 + ss[SLIM_SPLITURL_PORT].len;	/* ':' */
			buf = slim_memory_alloc(len);
			if (buf == slim_nil) {
				url = slim_nil;
			} else {
				s = buf;
				slim_memcpy(s, ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len);
				s += ss[SLIM_SPLITURL_SCHEME].len;
				slim_memcpy(s, SLIM_T("//"), 2);
				s += 2;
				slim_memcpy(s, ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len);
				if (ss[SLIM_SPLITURL_PORT].len > 0) {
					s += ss[SLIM_SPLITURL_HOST].len;
					slim_memcpy(s, SLIM_T(":"), 1);
					s++;
					slim_memcpy(s, ss[SLIM_SPLITURL_PORT].s, ss[SLIM_SPLITURL_PORT].len);
				}
				url = URLString_NewSS(buf, len);
				slim_memory_free(buf);
			}
		} else {
			url = URLString_NewSS(str, ss[SLIM_SPLITURL_FILE].s - str);
		}
		err = (url != slim_nil ? SLIM_E_OK : SLIM_E_NOMEM);
	}
	TURLString_Unlock(self);

	if (err == SLIM_E_OK)
		*out_url = url;

	return err;
}

slim_int
TURLString_MakeURLWithoutUserinfo(TURLString self, TURLString *out_url)
{
	slim_char *str, *buf, *s;
	slim_int str_len, buf_len;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];

	/* "http://aaa:bbb@ccc:1111/ddd?eee#fff" -> "http://ccc:1111/ddd?eee#fff" */

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_url != slim_nil);

	str = TURLString_Lock(self);
	str_len = TURLString_Length(self);
	slim_split_url_ss(str, str_len, ss);

	buf_len = str_len - ss[SLIM_SPLITURL_USERINFO].len;
	buf = slim_memory_alloc(buf_len);
	if (buf == slim_nil) {
		*out_url = slim_nil;
	} else {
		s = buf;
		if (ss[SLIM_SPLITURL_SCHEME].len > 0) {
			slim_memcpy(s, ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len);
			s += ss[SLIM_SPLITURL_SCHEME].len;
			str += ss[SLIM_SPLITURL_SCHEME].len;
			str_len -= ss[SLIM_SPLITURL_SCHEME].len;
		}
		if (ss[SLIM_SPLITURL_AUTHORITY].len > 0) {
			slim_memcpy(s, SLIM_T("//"), 2);
			s += 2;
			str += 2;
			str_len -= 2;
			if (ss[SLIM_SPLITURL_USERINFO].len > 0) {
				buf_len -= 1; /* 1 means "@" */
				str = str + ss[SLIM_SPLITURL_USERINFO].len + 1;
				str_len = str_len - ss[SLIM_SPLITURL_USERINFO].len - 1;
			} else if ((ss[SLIM_SPLITURL_AUTHORITY].len > 2) && (ss[SLIM_SPLITURL_AUTHORITY].s[2] == SLIM_C('@'))) {
				buf_len -= 1; /* 1 means "@" */
				str += 1;
				str_len -= 1;
			}
			slim_memcpy(s, str, str_len);
		}
		*out_url = URLString_NewSS(buf, buf_len);
		slim_memory_free(buf);
	}
	TURLString_Unlock(self);

	return (*out_url != slim_nil ? SLIM_E_OK : SLIM_E_NOMEM);
}

void
slim_split_url_ss(slim_char *in_spec, slim_int in_len, slim_split_ss *out_ss)
{
	slim_int flag;

	SLIM_ENTER(slim_split_url_ss);
	
	/* zap leading and trailing whitespaces */
	slim_ss_zapwhite(&in_spec, &in_len);

	/* check scheme */
	if (slim_url_ss_scheme(in_spec, in_len, &out_ss[SLIM_SPLITURL_SCHEME]) == SLIM_E_OK) {
		in_spec = out_ss[SLIM_SPLITURL_SCHEME].s + out_ss[SLIM_SPLITURL_SCHEME].len;
		in_len -= out_ss[SLIM_SPLITURL_SCHEME].len;
	}

	/* split as http/https url */
	flag = SLIM_URL_SCHEMEFLAG_HIERARCHICAL
		| SLIM_URL_SCHEMEFLAG_CONVERT_CHSET
		| SLIM_URL_SCHEMEFLAG_HAS_FRAGMENT
		| SLIM_URL_SCHEMEFLAG_HAS_QUERY
		| SLIM_URL_SCHEMEFLAG_HAS_USERINFO
		| SLIM_URL_SCHEMEFLAG_COMPLETE_EMPTY_PATH
		| SLIM_URL_SCHEMEFLAG_USE_IDN_HOST,
	slim_split_url_ss_x(in_spec, in_len, flag, out_ss);
	slim_split_url_ss_authority(flag, slim_true, out_ss);
}

slim_int
slim_format_us(slim_char *out_s, TURLString in_s)
{
	slim_char *s;
	slim_int r;

	SLIM_ENTER(slim_format_us);

	s = TURLString_Locate(in_s);
	r = slim_format_ss(out_s, s, TURLString_Length(in_s));
	TURLString_Unlocate(in_s);
	return r;
}

TURLString
URLString_NewCIDSS(slim_char *in_cid, slim_int in_len)
{
	slim_char *buf;
	TURLString url;

	SLIM_ASSERT(in_len >= 3 && in_cid[0] == SLIM_C('<') && in_cid[in_len-1] == SLIM_C('>'));
	if(in_len < 3)
		return slim_nil;

	buf = slim_memory_alloc(in_len + 4 - 2);
	if(!buf)
		return slim_nil;

	slim_memcpy(buf, SLIM_T("cid:"), 4);
	slim_memcpy(buf + 4, in_cid + 1, in_len - 2);

	url = URLString_NewSS(buf, in_len + 4 - 2);
	slim_memory_free(buf);
	return url;
}


/*
 * URLSchemeInfo
 */

static slim_pix
URLSchemeInfo_FindPixByID(TURLSchemeInfoClass *in_class, slim_int in_id)
{
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;
	slim_bool br;

	SLIM_ASSERT(in_id >= SLIM_TOKEN_SCHEME_ENUMS);
	pix = TDataArena_FirstChild(in_class->fDataArena, in_class->fSchemeInfoList);
	br = slim_false;
	while (pix){
		uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
		if (in_id == uinfo->fID)
			br = slim_true;
		TDataArena_UnlocateItem(in_class->fDataArena, pix);
		if (br)
			break;
		pix = TDataArena_NextItem(in_class->fDataArena, pix);
	}
	return pix;
}

slim_bool
URLSchemeInfo_Initialize(TURLSchemeInfoClass *in_class, TDataArena *in_arena)
{
	slim_pix pix;

	pix = TDataArena_NewItem(in_arena, sizeof(TURLSchemeInfo));
	if (pix == slim_pix_nil)
		return slim_false;
	in_class->fDataArena = in_arena;
	in_class->fSchemeInfoList = pix;
	in_class->fNextID = SLIM_TOKEN_SCHEME_ENUMS;
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fHTTPDefaultPort = SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT;
	in_class->fHTTPSDefaultPort = SLIM_HTTP_STREAM_DEFAULT_HTTPS_PORT;
	in_class->fFilepCharSet = SLIM_CHARSET_UNCERTAIN;
	return slim_true;
}

void
URLSchemeInfo_Finalize(TURLSchemeInfoClass *in_class)
{
}

SLIM_API slim_int
URLSchemeInfo_Register(TURLSchemeInfoClass *in_class, slim_char *in_name, slim_int in_flag)
{
	slim_int id;
	slim_pix pix;
	TURLSchemeUserInfo *uinfo;

	pix = TDataArena_NewItem(in_class->fDataArena, sizeof(TURLSchemeUserInfo));
	if (pix == slim_pix_nil)
		return SLIM_URL_SCHEME_UNKNOWN;
	id = in_class->fNextID++;
	uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
	uinfo->fName = in_name;
	uinfo->fLength = (slim_short)slim_strlen(in_name);
	uinfo->fID = (slim_short)id;
	uinfo->fSchemeFlag = in_flag;
	uinfo->fDefaultHost = slim_nil;
	uinfo->fDefaultPort = -1;
	uinfo->fCharSet = SLIM_CHARSET_UNCERTAIN;
	uinfo->fMakeAbsoluteURLProc = slim_nil;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	TDataArena_ChainChildFirst(in_class->fDataArena, in_class->fSchemeInfoList, pix);
	return id;
}

SLIM_API slim_bool
URLSchemeInfo_SetDefaultHost(TURLSchemeInfoClass *in_class, slim_int in_id, slim_char *in_host)
{
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;

	if (in_id < SLIM_TOKEN_SCHEME_ENUMS)
		return slim_false;
	pix = URLSchemeInfo_FindPixByID(in_class, in_id);
	if (pix == slim_pix_nil)
		return slim_false;
	uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
	uinfo->fDefaultHost = in_host;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	return slim_true;
}

SLIM_API slim_bool
URLSchemeInfo_SetDefaultPort(TURLSchemeInfoClass *in_class, slim_int in_id, slim_int in_port)
{
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;

	if (in_id < SLIM_TOKEN_SCHEME_ENUMS)
		return slim_false;
	pix = URLSchemeInfo_FindPixByID(in_class, in_id);
	if (pix == slim_pix_nil)
		return slim_false;
	uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
	uinfo->fDefaultPort = in_port;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	return slim_true;
}

SLIM_API slim_bool
URLSchemeInfo_SetCharSet(TURLSchemeInfoClass *in_class, slim_int in_id, slim_int in_charset)
{
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;

	if (in_id < SLIM_TOKEN_SCHEME_ENUMS)
		return slim_false;
	pix = URLSchemeInfo_FindPixByID(in_class, in_id);
	if (pix == slim_pix_nil)
		return slim_false;
	uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
	uinfo->fCharSet = in_charset;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	return slim_true;
}

SLIM_API slim_bool
URLSchemeInfo_SetMakeAbsoluteURLProc(TURLSchemeInfoClass *in_class, slim_int in_id,
									 URLSchemeMakeAbsoluteProc in_proc)
{
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;

	if (in_id < SLIM_TOKEN_SCHEME_ENUMS)
		return slim_false;
	pix = URLSchemeInfo_FindPixByID(in_class, in_id);
	if (pix == slim_pix_nil)
		return slim_false;
	uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
	uinfo->fMakeAbsoluteURLProc = in_proc;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	return slim_true;
}

SLIM_API slim_int
URLSchemeInfo_URLSchemeID(TURLSchemeInfoClass *in_class, TURLString in_url)
{
	slim_split_ss ss;
	slim_char *url;
	slim_int scheme_id = SLIM_URL_SCHEME_UNKNOWN;

	url = TURLString_Locate(in_url);
	if (slim_url_ss_scheme(url, TURLString_Length(in_url), &ss) == SLIM_E_OK) {
		scheme_id = URLSchemeInfo_IDFindSS(in_class, ss.s, ss.len);
	}
	TURLString_Unlocate(in_url);
	return scheme_id;
}

SLIM_API slim_bool
URLSchemeInfo_CompareURL(TURLSchemeInfoClass *in_class, TURLString in_url, TURLString in_target_url, slim_int in_flag)
{
	slim_bool ok;

	ok = URLSchemeInfo_CompareURLSS(in_class, in_url,
		TURLString_Locate(in_target_url), TURLString_Length(in_target_url), in_flag);
	TURLString_Unlocate(in_target_url);
	return ok;
}

SLIM_API TURLString
URLSchemeInfo_MakeURLWithQuery(TURLSchemeInfoClass *in_class, TURLString in_base,
							   slim_char *in_query, slim_int in_query_len)
{
	return URLSchemeInfo_MakeURLWithQueryX(in_class, in_base, in_query, in_query_len, slim_false);
}

TString
URLSchemeInfo_CompositURL(TURLSchemeInfoClass *in_class,
	slim_split_ss *in_url_ss, slim_int in_charset, slim_int in_scheme_conv_flag,
	slim_int in_userinfo_conv_flag, slim_int in_host_conv_flag, slim_int in_port_conv_flag,
	slim_int in_path_conv_flag, slim_int in_query_conv_flag, slim_int in_fragment_conv_flag)
{
	TString str = slim_nil;
	TString idn_host_str = slim_nil;
	TStringFormatCookie cookie;
	slim_int len = 0, idn_host_len = 0;
	slim_bool zap_authority, ok = slim_true;

	if (!(in_host_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
		if (in_host_conv_flag & SLIM_URI_CONV_IDN_TO_ASCII) {
			/* in_charset is charset of in_url_ss */
			idn_host_len = slim_convert_idn_to_ascii_x(
				&in_url_ss[SLIM_SPLITURL_HOST], in_charset, &idn_host_str);
			if (idn_host_len == SLIM_E_NOMEM)
				return slim_nil;
		} else if (in_host_conv_flag & SLIM_URI_CONV_IDN_TO_UNICODE) {
			/* in_charset is charset of return value TString */
			idn_host_len = slim_convert_idn_to_unicode_x(
				&in_url_ss[SLIM_SPLITURL_HOST], in_charset, &idn_host_str);
			if (idn_host_len == SLIM_E_NOMEM)
				return slim_nil;
		}
	}

	/* at most, as 3 times as original length is enough to store the encoded */
	zap_authority = ((in_userinfo_conv_flag & in_host_conv_flag & in_port_conv_flag) & SLIM_URI_CONV_ZAP_PART);
	if (!(in_scheme_conv_flag & SLIM_URI_CONV_ZAP_PART))
		len += in_url_ss[SLIM_SPLITURL_SCHEME].len * 3;
	if (in_url_ss[SLIM_SPLITURL_AUTHORITY].len > 0 && !zap_authority) {
		len += 2; /* "//" */
		if (in_url_ss[SLIM_SPLITURL_USERINFO].len > 0 && !(in_userinfo_conv_flag & SLIM_URI_CONV_ZAP_PART))
			len += in_url_ss[SLIM_SPLITURL_USERINFO].len * 3 + 1; /* "@" */
		if (!(in_host_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
			if (idn_host_len > 0)
				len += idn_host_len;
			else
				len += in_url_ss[SLIM_SPLITURL_HOST].len * 3;
		}
		if (in_url_ss[SLIM_SPLITURL_PORT].len > 0 && !(in_port_conv_flag & SLIM_URI_CONV_ZAP_PART))
			len += in_url_ss[SLIM_SPLITURL_PORT].len * 3 + 1; /* ":" */
	}
	if (!(in_path_conv_flag & SLIM_URI_CONV_ZAP_PART))
		len += in_url_ss[SLIM_SPLITURL_PATH].len * 3;
	if (!(in_query_conv_flag & SLIM_URI_CONV_ZAP_PART))
		len += in_url_ss[SLIM_SPLITURL_QUERY].len * 3;
	if (!(in_fragment_conv_flag & SLIM_URI_CONV_ZAP_PART))
		len += in_url_ss[SLIM_SPLITURL_FRAGMENT].len * 3;


	str = String_NewSS(slim_nil, len);
	if (str == slim_nil) {
		if (idn_host_str != slim_nil)
			TString_Delete(idn_host_str);
		return slim_nil;
	}
	TString_ContinueFormat(str, &cookie, 0);

	/* scheme */
	if (in_url_ss[SLIM_SPLITURL_SCHEME].len > 0 && !(in_scheme_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
		ok = ok && TString_FormatConvURIPart(str, &cookie,
			&in_url_ss[SLIM_SPLITURL_SCHEME], in_scheme_conv_flag);
	}

	/* authority */
	if (in_url_ss[SLIM_SPLITURL_AUTHORITY].len > 0 && !zap_authority) {
		ok = ok && TString_FormatSS(str, &cookie, SLIM_T("//"), 2);

		/* userinfo */
		if (in_url_ss[SLIM_SPLITURL_USERINFO].len > 0 && !(in_userinfo_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
			ok = ok && TString_FormatConvURIPart(str, &cookie,
				&in_url_ss[SLIM_SPLITURL_USERINFO], in_userinfo_conv_flag);
			ok = ok && TString_FormatChar(str, &cookie, SLIM_C('@'));
		}

		/* host */
		if (!(in_host_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
			if (idn_host_len > 0) {
				ok = ok && TString_FormatTS(str, &cookie, idn_host_str);
			} else {
				ok = ok && TString_FormatConvURIPart(str, &cookie,
					&in_url_ss[SLIM_SPLITURL_HOST], in_host_conv_flag);
			}
		}

		/* port */
		if (in_url_ss[SLIM_SPLITURL_PORT].len > 0 && !(in_port_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
			ok = ok && TString_FormatChar(str, &cookie, SLIM_C(':'));
			ok = ok && TString_FormatConvURIPart(str, &cookie,
				&in_url_ss[SLIM_SPLITURL_PORT], in_port_conv_flag);
		}
	}

	/* path */
	if (in_url_ss[SLIM_SPLITURL_PATH].len > 0 && !(in_path_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
		ok = ok && TString_FormatConvURIPart(str, &cookie,
			&in_url_ss[SLIM_SPLITURL_PATH], in_path_conv_flag);
	}

	/* query */
	if (in_url_ss[SLIM_SPLITURL_QUERY].len > 0 && !(in_query_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
		ok = ok && TString_FormatConvURIPart(str, &cookie,
			&in_url_ss[SLIM_SPLITURL_QUERY], in_query_conv_flag);
	}

	/* fragment */
	if (in_url_ss[SLIM_SPLITURL_FRAGMENT].len > 0 && !(in_fragment_conv_flag & SLIM_URI_CONV_ZAP_PART)) {
		ok = ok && TString_FormatConvURIPart(str, &cookie,
			&in_url_ss[SLIM_SPLITURL_FRAGMENT], in_fragment_conv_flag);
	}

	TString_EndFormat(str, &cookie);

	if (idn_host_str != slim_nil)
		TString_Delete(idn_host_str);

	if (!ok) {
		TString_Delete(str);
		return slim_nil;
	}
	return str;
}

/* throw SLIM_E_INVAL, SLIM_E_NOMEM */
slim_int
URLSchemeInfo_MakeResolvedURLX(TURLSchemeInfoClass *in_class, TURLString in_base,
							   slim_char *in_s, slim_int in_len,
							   slim_int in_src_charset, slim_int in_dest_charset,
							   slim_int in_pct_conv_flag, slim_int in_resolve_flag,
							   TURLString *out_url, slim_int *out_scheme_id, slim_int *out_charset)
{
	TString url_str;
	slim_split_ss base_ss[SLIM_SPLITURL_SPLITS], target_ss[SLIM_SPLITURL_SPLITS], merge_ss[2], ss[2];
	slim_int err, len, base_len, scheme, port, port_len;
	slim_int ref_scheme = SLIM_URL_SCHEME_UNKNOWN, base_scheme = SLIM_URL_SCHEME_UNKNOWN;
	slim_int scheme_flag = SLIM_FLAG_NONE, base_flag = SLIM_FLAG_NONE;
	slim_int default_port = -1, base_port = -1;
	slim_int force_charset = SLIM_CHARSET_UNCERTAIN, base_charset = SLIM_CHARSET_UNCERTAIN;
	slim_int conv_flag, scheme_conv_flag, host_conv_flag;
	slim_char *base_host = slim_nil, *default_host = slim_nil;
	slim_char *s, *base_s, *p, *conv_url = slim_nil, *simplified = slim_nil;
	URLSchemeMakeAbsoluteProc alt_proc = slim_nil, base_alt_proc = slim_nil;
	slim_bool same_scheme;

	SLIM_INT_UNINITIALIZE(base_len);

	SLIM_ENTER(URLSchemeInfo_MakeResolvedURLX);

	*out_url = slim_nil;
	merge_ss[0].s = slim_nil; merge_ss[0].len = 0;

	SLIM_ASSERT(in_src_charset >= 0 && in_dest_charset >= 0);

	/* get scheme-specific info */
	slim_ss_zapwhite(&in_s, &in_len);
	if (slim_url_ss_scheme(in_s, in_len, &target_ss[SLIM_SPLITURL_SCHEME]) == SLIM_E_OK) {
		ref_scheme = URLSchemeInfo_IDFindSS(in_class,
			target_ss[SLIM_SPLITURL_SCHEME].s, target_ss[SLIM_SPLITURL_SCHEME].len);
		URLSchemeInfo_ItemInfo(in_class, ref_scheme, &scheme_flag,
			&default_host, &default_port, &force_charset, &alt_proc);
	}
	scheme = ref_scheme;

	if (in_base != slim_nil) {
		base_s = TURLString_Lock(in_base);
		base_len = TURLString_Length(in_base);

		slim_ss_zapwhite(&base_s, &base_len);	/* for safety */
		if (slim_url_ss_scheme(base_s, base_len, &base_ss[SLIM_SPLITURL_SCHEME]) == SLIM_E_OK) {
			base_scheme = URLSchemeInfo_IDFindSS(in_class,
				base_ss[SLIM_SPLITURL_SCHEME].s, base_ss[SLIM_SPLITURL_SCHEME].len);
			URLSchemeInfo_ItemInfo(in_class, base_scheme, &base_flag,
				&base_host, &base_port, &base_charset, &base_alt_proc);
		}

		if (target_ss[SLIM_SPLITURL_SCHEME].len == 0) {
			scheme = base_scheme;
			scheme_flag = base_flag;
			default_host = base_host;
			default_port = base_port;
			force_charset = base_charset;
			alt_proc = base_alt_proc;
		}
	}
	if (out_scheme_id)
		*out_scheme_id = scheme;

	/* convert charset */
	s = in_s; len = in_len;
	if (CharSetInfo_GetLangSet(in_dest_charset) == SLIM_I18N_LANGSET_UNIVERSAL)
		in_dest_charset = SLIM_CHARSET_UTF_8;
	/* Ugh!: guard for in_src_charset == UTF-16 or UCS */
	if (!(in_resolve_flag & SLIM_URIRSLV_FLAG_FORCE_CONV_CHARSET)) {
		if ((scheme_flag & SLIM_URL_SCHEMEFLAG_CONVCH_UTF8) &&
			(in_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_UTF8)) {
			in_dest_charset = SLIM_CHARSET_UTF_8;
		} else if (force_charset >= 0) {
			in_dest_charset = force_charset;
		} else if (!(scheme_flag & SLIM_URL_SCHEMEFLAG_CONVERT_CHSET)) {
			in_dest_charset = in_src_charset;
		}
	}
	if (out_charset)
		*out_charset = in_dest_charset;
	if (in_src_charset != in_dest_charset) {
		SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
		len = CharSet_Convert(slim_nil, ss, in_dest_charset, in_src_charset);
		s = conv_url = slim_memory_alloc(len);
		if (conv_url == slim_nil)
			return SLIM_E_NOMEM;
		len = CharSet_Convert(conv_url, ss, in_dest_charset, in_src_charset);
		/* Ugh!: re-split for invalid multibyte scheme */
		slim_url_ss_scheme(s, len, &target_ss[SLIM_SPLITURL_SCHEME]);
	}

	/* remove EOL */
	if (!(in_resolve_flag & SLIM_URIRSLV_FLAG_SKIP_EOL_CHECK) &&
		(scheme_flag & SLIM_URL_SCHEMEFLAG_KEEP_EOL) &&
		!(scheme_flag & SLIM_URL_SCHEMEFLAG_CONVERT_CHSET)) {
		if (conv_url == slim_nil) {
			s = p = conv_url = slim_memory_alloc(in_len);
			if (conv_url == slim_nil)
				return SLIM_E_NOMEM;
			slim_memcpy(p, target_ss[SLIM_SPLITURL_SCHEME].s, target_ss[SLIM_SPLITURL_SCHEME].len);
			target_ss[SLIM_SPLITURL_SCHEME].s = s;
			p += target_ss[SLIM_SPLITURL_SCHEME].len;
			ss[0].s = in_s + target_ss[SLIM_SPLITURL_SCHEME].len;
			ss[0].len = in_len - target_ss[SLIM_SPLITURL_SCHEME].len;
			while (ss[0].len > 0) {
				slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL);
				slim_memcpy(p, ss[1].s, ss[1].len);
				p += ss[1].len;
				slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_EOL);
			}
		} else {
			/* buffer has beed allocated by charset conversion */
			ss[0].s = p = s + target_ss[SLIM_SPLITURL_SCHEME].len;
			ss[0].len = len - target_ss[SLIM_SPLITURL_SCHEME].len;
			while (ss[0].len > 0) {
				slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL);
				slim_memmove(p, ss[1].s, ss[1].len);
				p += ss[1].len;
				slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_EOL);
			}
		}
		len = p - s;
	}

	if (scheme == SLIM_URL_SCHEME_FILEP) {
		/* "file:\\localhost\C|\index.html?\#\" -> "file://localhost/C|/index.html?\#\" */
		if (conv_url == slim_nil) {
			conv_url = slim_memory_alloc(in_len);
			if (conv_url == slim_nil)
				return SLIM_E_NOMEM;
			slim_memcpy(conv_url, in_s, in_len);
			target_ss[SLIM_SPLITURL_SCHEME].s = conv_url;
		}
		SLIM_SPLIT_SS_SET(ss[0],
			target_ss[SLIM_SPLITURL_SCHEME].s + target_ss[SLIM_SPLITURL_SCHEME].len,
			len - target_ss[SLIM_SPLITURL_SCHEME].len);
		slim_splbefore_delim(ss, SLIM_T("?#"));
		ss[0] = ss[1];
		while (ss[0].len > 0) {
			if (!slim_i18n_splbefore_char(ss, in_dest_charset, SLIM_T("\\"), 1, in_dest_charset))
				break;
			ss[0].s[0] = SLIM_C('/');
			SLIM_SS_INC(ss[0].s, ss[0].len);
		}
	}

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
/*TODO: change this scheme detection into a proper scheme detection for DVB or DSMCC */
	if (scheme == SLIM_URL_SCHEME_DVB) {
		/* "dvb:\\localhost\C|\index.html?\#\" -> "dvb://localhost/C|/index.html?\#\" */
		if (conv_url == slim_nil) {
			conv_url = slim_memory_alloc(in_len);
			if (conv_url == slim_nil)
				return SLIM_E_NOMEM;
			slim_memcpy(conv_url, in_s, in_len);
			target_ss[SLIM_SPLITURL_SCHEME].s = conv_url;
		}
		SLIM_SPLIT_SS_SET(ss[0],
			target_ss[SLIM_SPLITURL_SCHEME].s + target_ss[SLIM_SPLITURL_SCHEME].len,
			len - target_ss[SLIM_SPLITURL_SCHEME].len);
		slim_splbefore_delim(ss, SLIM_T("?#"));
		ss[0] = ss[1];
		while (ss[0].len > 0) {
			if (!slim_i18n_splbefore_char(ss, in_dest_charset, SLIM_T("\\"), 1, in_dest_charset))
				break;
			ss[0].s[0] = SLIM_C('/');
			SLIM_SS_INC(ss[0].s, ss[0].len);
		}
	}
#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/
	conv_flag = in_pct_conv_flag;
	if (in_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_RFC2396)
		conv_flag |= SLIM_URI_CONV_USE_RFC2396;
	scheme_conv_flag = SLIM_FLAG_NONE;
	host_conv_flag = conv_flag;

	if (!(in_resolve_flag & SLIM_URIRSLV_FLAG_SKIP_TOLOWER)) {
		scheme_conv_flag |= SLIM_URI_CONV_LOWERCASE;
		host_conv_flag |= SLIM_URI_CONV_LOWERCASE;
	}
	if ((in_resolve_flag & SLIM_URIRSLV_FLAG_USE_IDN) &&
		(scheme_flag & SLIM_URL_SCHEMEFLAG_HIERARCHICAL) &&
		(scheme_flag & SLIM_URL_SCHEMEFLAG_USE_IDN_HOST)) {
		host_conv_flag |= SLIM_URI_CONV_IDN_TO_ASCII;
	}

	if (alt_proc != slim_nil) {
		/* special scheme */
		err = SLIM_E_OK;
		if (scheme_flag & SLIM_URL_SCHEMEFLAG_CONVERT_CHSET) {
			slim_split_url_ss_x(target_ss[SLIM_SPLITURL_SCHEME].s + target_ss[SLIM_SPLITURL_SCHEME].len,
				len - target_ss[SLIM_SPLITURL_SCHEME].len, scheme_flag, target_ss);
			slim_split_url_ss_authority(scheme_flag, (default_port >= 0), target_ss);
			url_str = URLSchemeInfo_CompositURL(in_class, target_ss, in_dest_charset,
				SLIM_URI_CONV_LOWERCASE, conv_flag, host_conv_flag, SLIM_FLAG_NONE,
				conv_flag, conv_flag, conv_flag);
			if (url_str != slim_nil) {
				s = TString_Lock(url_str);
				len = slim_strlen(s);
			} else {
				err = SLIM_E_NOMEM;
			}
		} else {
			url_str = slim_nil;
		}
		if (err == SLIM_E_OK) {
			err = (*alt_proc)(in_base, s, len, out_url);
		}
		if (url_str != slim_nil) {
			TString_Unlock(url_str);
			TString_Delete(url_str);
		}
		if (in_base != slim_nil)
			TURLString_Unlock(in_base);
		if (conv_url != slim_nil)
			slim_memory_free(conv_url);
		return err;
	}

	/* RFC 3986 5.2.2. Transform References */
	slim_split_url_ss_x(target_ss[SLIM_SPLITURL_SCHEME].s + target_ss[SLIM_SPLITURL_SCHEME].len,
		len - target_ss[SLIM_SPLITURL_SCHEME].len, scheme_flag, target_ss);

	if (in_base != slim_nil) {
		if (in_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_STRICT) {
			/* strict URI parser */
			same_scheme = slim_false;
		} else {
			/* loose URI parser */
			if (base_scheme >= 0 || ref_scheme >= 0) {
				same_scheme = (base_scheme == ref_scheme);
			} else {
				same_scheme = slim_ss_istreq_ss(
					base_ss[SLIM_SPLITURL_SCHEME].s, base_ss[SLIM_SPLITURL_SCHEME].len,
					target_ss[SLIM_SPLITURL_SCHEME].s, target_ss[SLIM_SPLITURL_SCHEME].len);
			}
		}
		if (target_ss[SLIM_SPLITURL_SCHEME].len == 0 || same_scheme) {
			target_ss[SLIM_SPLITURL_SCHEME] = base_ss[SLIM_SPLITURL_SCHEME];
			if (target_ss[SLIM_SPLITURL_AUTHORITY].len == 0) {
				slim_split_url_ss_x(base_ss[SLIM_SPLITURL_SCHEME].s + base_ss[SLIM_SPLITURL_SCHEME].len,
					base_len - base_ss[SLIM_SPLITURL_SCHEME].len, scheme_flag, base_ss);
				target_ss[SLIM_SPLITURL_AUTHORITY] = base_ss[SLIM_SPLITURL_AUTHORITY];			
				if (target_ss[SLIM_SPLITURL_PATH].len > 0) {
					if (target_ss[SLIM_SPLITURL_PATH].s[0] != SLIM_C('/')) {
						if (base_ss[SLIM_SPLITURL_AUTHORITY].len > 0 && base_ss[SLIM_SPLITURL_PATH].len == 0) {
							merge_ss[0].s = SLIM_T("/");
							merge_ss[0].len = 1;
						} else {
							merge_ss[0] = base_ss[SLIM_SPLITURL_PATH];
							slim_rsplbefore_char(merge_ss, '/');
						}
					}
				} else {
					target_ss[SLIM_SPLITURL_PATH] = base_ss[SLIM_SPLITURL_PATH];
					if (target_ss[SLIM_SPLITURL_QUERY].len == 0)
						target_ss[SLIM_SPLITURL_QUERY] = base_ss[SLIM_SPLITURL_QUERY];
				}
			}
		}
	}

	if (!(in_resolve_flag & SLIM_URIRSLV_FLAG_ALLOW_NOSCHEME)
		&& target_ss[SLIM_SPLITURL_SCHEME].len <= 0) {
		/* no scheme, invalid */
		if (in_base != slim_nil)
			TURLString_Unlock(in_base);
		if (conv_url != slim_nil)
			slim_memory_free(conv_url);
		return SLIM_E_INVAL;
	} 
	if (target_ss[SLIM_SPLITURL_PATH].len == 0) {
		if (target_ss[SLIM_SPLITURL_AUTHORITY].len > 0 &&
			(scheme_flag & SLIM_URL_SCHEMEFLAG_COMPLETE_EMPTY_PATH)) {
			target_ss[SLIM_SPLITURL_PATH].s = SLIM_T("/");
			target_ss[SLIM_SPLITURL_PATH].len = 1;
		}
	} else if (scheme_flag & SLIM_URL_SCHEMEFLAG_HIERARCHICAL) {
		/* RFC 3986  5.2.3. Merge Paths, 5.2.4. Remove Dot Segments */
		simplified = URLString_Simplify(&merge_ss[0], &target_ss[SLIM_SPLITURL_PATH]);
		if (simplified == slim_nil) {
			if (in_base != slim_nil)
				TURLString_Unlock(in_base);
			if (conv_url != slim_nil)
				slim_memory_free(conv_url);
			return SLIM_E_NOMEM;
		}
	}

	slim_split_url_ss_authority(scheme_flag, (default_port >= 0), target_ss);

	if (target_ss[SLIM_SPLITURL_AUTHORITY].len > 0 &&
		!(in_resolve_flag & SLIM_URIRSLV_FLAG_SKIP_HOSTPORT_CHECK)) {
		if (default_port >= 0) {
			port = slim_urlss_portnum(target_ss, default_port, &port_len);
			if (port == default_port) {
				target_ss[SLIM_SPLITURL_PORT].len = 0;
			} else {
				target_ss[SLIM_SPLITURL_PORT].len = port_len;
			}
		}
		if (default_host != slim_nil &&
			target_ss[SLIM_SPLITURL_USERINFO].len == 0 &&
			target_ss[SLIM_SPLITURL_PORT].len == 0 &&
			slim_ss_istreq_cs(target_ss[SLIM_SPLITURL_HOST].s, target_ss[SLIM_SPLITURL_HOST].len, default_host)) {
			target_ss[SLIM_SPLITURL_HOST].len = 0;
		}
	}

	/* RFC 3986  5.3. Component Recomposition */
	url_str = URLSchemeInfo_CompositURL(in_class, target_ss, in_dest_charset,
		scheme_conv_flag, conv_flag, host_conv_flag, SLIM_FLAG_NONE,
		conv_flag, conv_flag, conv_flag);
	if (url_str) {
		*out_url = URLString_NewTS(url_str);
		TString_Delete(url_str);
	} else {
		*out_url = slim_nil;
	}

	if (simplified != slim_nil)
		slim_memory_free(simplified);
	if (in_base != slim_nil)
		TURLString_Unlock(in_base);
	if (conv_url != slim_nil)
		slim_memory_free(conv_url);
	if (*out_url == slim_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

SLIM_API slim_int
URLSchemeInfo_MakeResolvedURL(TURLSchemeInfoClass *in_class, TURLString in_base,
							  slim_char *in_s, slim_int in_len, slim_int in_src_charset,
							  slim_int in_dest_charset, slim_int in_mode,
							  TURLString *out_url, slim_int *out_scheme_id)
{
	slim_int pct_conv_flag, resolve_flag;

	pct_conv_flag = SLIM_URI_CONV_PCTENC_SPACE | SLIM_URI_CONV_PCTENC_SYMBOL | SLIM_URI_CONV_PCTENC_NONASCII;
	resolve_flag = SLIM_URIRSLV_FLAG_FORCE_CONV_CHARSET;
	if (in_mode == SLIM_URL_RESOLVE_DEFAULT_IDN) {
		resolve_flag |= SLIM_URIRSLV_FLAG_USE_IDN;
	}

	return URLSchemeInfo_MakeResolvedURLX(in_class, in_base, in_s, in_len,
		in_src_charset, in_dest_charset, pct_conv_flag, resolve_flag,
		out_url, out_scheme_id, slim_nil);
}

SLIM_API slim_int
URLSchemeInfo_MakeNormalizedURL(TURLSchemeInfoClass *in_class, slim_char *in_s, slim_int in_len,
								slim_int in_src_charset, slim_int in_dest_charset, slim_int in_mode,
								TURLString *out_url)
{
	slim_int pct_conv_flag, resolve_flag;

	pct_conv_flag = SLIM_URI_CONV_PCTENC_SPACE | SLIM_URI_CONV_PCTENC_SYMBOL | SLIM_URI_CONV_PCTENC_NONASCII
		| SLIM_URI_CONV_PCTDEC_UNRESERVED | SLIM_URI_CONV_PCTCASE;
	resolve_flag = SLIM_URIRSLV_FLAG_FORCE_CONV_CHARSET
		| SLIM_URIRSLV_FLAG_ALLOW_NOSCHEME;
	if (in_mode == SLIM_URL_NORMALIZE_DEFAULT_IDN) {
		resolve_flag |= SLIM_URIRSLV_FLAG_USE_IDN;
	}

	return URLSchemeInfo_MakeResolvedURLX(in_class, slim_nil, in_s, in_len,
		in_src_charset, in_dest_charset, pct_conv_flag, resolve_flag,
		out_url, slim_nil, slim_nil);
}

slim_int
URLSchemeInfo_ConvertURLReadableX(TURLSchemeInfoClass *in_class, TURLString in_url, slim_int in_url_charset,
								  slim_char *in_fragment, slim_int in_fragment_len, slim_int in_fragment_charset,
								  slim_int in_dest_charset, slim_int in_mode, TString *out_str)
{
	TString url_str, fragment_str, str;
	TStringFormatCookie cookie;
	slim_int scheme_id, scheme_flag = SLIM_FLAG_NONE, default_port = -1;
	slim_int err, len, host_conv_flag, fragment_conv_flag, url_conv_len, fragment_conv_len;
	slim_char *s, *url_conv_buf, *fragment_conv_buf;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS], url_conv_ss, fragment_conv_ss;
	slim_bool ok;

	url_str = fragment_str = slim_nil;
	url_conv_buf = fragment_conv_buf = slim_nil;
	*out_str = slim_nil;

	s = TURLString_Lock(in_url);
	len = TURLString_Length(in_url);

	if (slim_url_ss_scheme(s, len, &ss[SLIM_SPLITURL_SCHEME]) == SLIM_E_OK) {
		scheme_id = URLSchemeInfo_IDFindSS(in_class, ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len);
		URLSchemeInfo_ItemInfo(in_class, scheme_id, &scheme_flag, slim_nil, &default_port, slim_nil, slim_nil);
	}

	slim_split_url_ss_x(ss[SLIM_SPLITURL_SCHEME].s + ss[SLIM_SPLITURL_SCHEME].len,
		len - ss[SLIM_SPLITURL_SCHEME].len, scheme_flag, ss);
	slim_split_url_ss_authority(scheme_flag, (default_port >= 0), ss);

	host_conv_flag = SLIM_URI_CONV_LOWERCASE;
	if (in_mode == SLIM_URL_READABLE_DEFAULT_IDN) {
		host_conv_flag |= SLIM_URI_CONV_IDN_TO_UNICODE;
	}
	fragment_conv_flag = SLIM_URI_CONV_PCTDEC_UNRESERVED|SLIM_URI_CONV_PCTDEC_SYMBOL|SLIM_URI_CONV_PCTDEC_NONASCII;
	if (in_fragment != slim_nil && in_fragment_len >= 0 &&
		(scheme_flag & SLIM_URL_SCHEMEFLAG_HAS_FRAGMENT) != SLIM_FLAG_NONE) {
		fragment_conv_flag = SLIM_URI_CONV_ZAP_PART;
	} else {
		fragment_conv_flag = SLIM_URI_CONV_PCTDEC_UNRESERVED |
							 SLIM_URI_CONV_PCTDEC_SYMBOL	 |
							 SLIM_URI_CONV_PCTDEC_NONASCII;
	}
	url_str = URLSchemeInfo_CompositURL(in_class, ss, in_url_charset,
		/* scheme */	SLIM_URI_CONV_LOWERCASE,
		/* userinfo */	SLIM_URI_CONV_ZAP_PART,
		/* host */		host_conv_flag,
		/* port */		SLIM_FLAG_NONE,
		/* path */		SLIM_FLAG_NONE,
		/* query */		SLIM_FLAG_NONE,
		/* fragment */	fragment_conv_flag);
	if (url_str == slim_nil) {
		TURLString_Unlock(in_url);
		goto nomem;
	}

	if (in_fragment != slim_nil && in_fragment_len >= 0 &&
		(scheme_flag & SLIM_URL_SCHEMEFLAG_HAS_FRAGMENT) != SLIM_FLAG_NONE) {
		ss[SLIM_SPLITURL_FRAGMENT].s = in_fragment;
		ss[SLIM_SPLITURL_FRAGMENT].len = in_fragment_len;
		fragment_str = URLSchemeInfo_CompositURL(in_class, ss, in_fragment_charset,
			/* scheme */	SLIM_URI_CONV_ZAP_PART,
			/* userinfo */	SLIM_URI_CONV_ZAP_PART,
			/* host */		SLIM_URI_CONV_ZAP_PART,
			/* port */		SLIM_URI_CONV_ZAP_PART,
			/* path */		SLIM_URI_CONV_ZAP_PART,
			/* query */		SLIM_URI_CONV_ZAP_PART,
			/* fragment */	SLIM_URI_CONV_PCTDEC_UNRESERVED|SLIM_URI_CONV_PCTDEC_SYMBOL|SLIM_URI_CONV_PCTDEC_NONASCII);
		if (fragment_str == slim_nil) {
			TURLString_Unlock(in_url);
			goto nomem;
		}
	} else {
		fragment_str = slim_nil;
	}

	TURLString_Unlock(in_url);

	s = TString_Lock(url_str);
	len = slim_strlen(s);
	SLIM_SPLIT_SS_SET(url_conv_ss, s, len);
	url_conv_len = CharSet_Convert(slim_nil, &url_conv_ss, in_dest_charset, in_url_charset);
	url_conv_buf = slim_memory_alloc(url_conv_len);
	if (url_conv_buf != slim_nil) {
		url_conv_len = CharSet_Convert(url_conv_buf, &url_conv_ss, in_dest_charset, in_url_charset);
	}
	TString_Unlock(url_str);
	if (url_conv_buf == slim_nil)
		goto nomem;

	if (fragment_str != slim_nil) {
		s = TString_Lock(fragment_str);
		len = slim_strlen(s);
		SLIM_SPLIT_SS_SET(fragment_conv_ss, s, len);
		fragment_conv_len = CharSet_Convert(slim_nil, &fragment_conv_ss, in_dest_charset, in_fragment_charset);
		fragment_conv_buf = slim_memory_alloc(fragment_conv_len);
		if (fragment_conv_buf != slim_nil) {
			fragment_conv_len = CharSet_Convert(fragment_conv_buf, &fragment_conv_ss, in_dest_charset, in_fragment_charset);
		}
		TString_Unlock(fragment_str);
		if (fragment_conv_buf == slim_nil)
			goto nomem;

		str = String_NewSS(slim_nil, 0);
		if (str != slim_nil) {
			TString_ContinueFormat(str, &cookie, 0);
			ok = TString_FormatSS(str, &cookie, url_conv_buf, url_conv_len);
			ok = ok && TString_FormatSS(str, &cookie, fragment_conv_buf, fragment_conv_len);
			TString_EndFormat(str, &cookie);
			if (ok) {
				*out_str = str;
			} else {
				TString_Delete(str);
			}
		}
	} else {
		*out_str = String_NewSS(url_conv_buf, url_conv_len);
	}

	if (*out_str != slim_nil) {
		err = SLIM_E_OK;
	} else {
nomem:
		err = SLIM_E_NOMEM;
	}
	if (url_conv_buf)
		slim_memory_free(url_conv_buf);
	if (fragment_conv_buf)
		slim_memory_free(fragment_conv_buf);
	if (url_str)
		TString_Delete(url_str);
	if (fragment_str)
		TString_Delete(fragment_str);
	return err;
}

SLIM_API slim_int
URLSchemeInfo_ConvertURLReadable(TURLSchemeInfoClass *in_class, TURLString in_url,
								 slim_int in_src_charset, slim_int in_dest_charset,
								 slim_int in_mode, TString *out_str)
{
	return URLSchemeInfo_ConvertURLReadableX(in_class, in_url, in_src_charset,
		slim_nil, 0, in_src_charset, in_dest_charset, in_mode, out_str);
}

slim_int
URLSchemeInfo_IDFindSS(TURLSchemeInfoClass *in_class, slim_char *in_s, slim_int in_len)
{
	TURLSchemeInfo *info;
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;
	slim_int id;

	pix = TDataArena_FirstChild(in_class->fDataArena, in_class->fSchemeInfoList);
	id = SLIM_URL_SCHEME_UNKNOWN;
	while (pix){
		uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
		if (slim_ss_istreq_ss(in_s, in_len, uinfo->fName, uinfo->fLength))
			id = uinfo->fID;
		TDataArena_UnlocateItem(in_class->fDataArena, pix);
		if (id != SLIM_URL_SCHEME_UNKNOWN)
			break;
		pix = TDataArena_NextItem(in_class->fDataArena, pix);
	}
	if (id == SLIM_URL_SCHEME_UNKNOWN) {
		info = URLSchemeInfo_FindSS(in_s, in_len);
#ifndef SLIM_CONFIG_USE_SSL
		if (info && info->fBase.fID == SLIM_TKID_SCHEME_https_)
			return SLIM_URL_SCHEME_UNKNOWN;
#endif
#ifndef SLIM_CONFIG_USE_PICTP
		if (info && info->fBase.fID == SLIM_TKID_SCHEME_pict_)
			return SLIM_URL_SCHEME_UNKNOWN;
#endif
		if (info)
			return info->fBase.fID;
	}
	return id;
}

slim_bool
URLSchemeInfo_ItemInfo(TURLSchemeInfoClass *in_class, slim_int in_id,
					   slim_int *out_scheme_flag, slim_char **out_default_host,
					   slim_int *out_default_port, slim_int *out_charset,
					   URLSchemeMakeAbsoluteProc *out_alt_proc)
{
	TURLSchemeInfo *info;
	TURLSchemeUserInfo *uinfo;
	slim_pix pix;

	if (in_id >= 0 && in_id < SLIM_TOKEN_SCHEME_ENUMS) {
		info = URLSchemeInfo_GetItem(in_id);
		if (out_scheme_flag)
			*out_scheme_flag = info->fSchemeFlag;
		if (out_default_host) {
			switch (in_id) {
			case SLIM_URL_SCHEME_FILEP:
				*out_default_host = SLIM_T("localhost"); break;
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
			case SLIM_URL_SCHEME_DVB:
				*out_default_host = SLIM_T("localhost"); break;
#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/
			case SLIM_URL_SCHEME_PICTP:
				*out_default_host = SLIM_T("www.wapforum.org"); break;
			default:
				*out_default_host = slim_nil; break;
			}
		}
		if (out_default_port) {
			switch (in_id) {
			case SLIM_URL_SCHEME_HTTP:
			case SLIM_URL_SCHEME_PICTP:
				*out_default_port = in_class->fHTTPDefaultPort; break;
			case SLIM_URL_SCHEME_HTTPS:
				*out_default_port = in_class->fHTTPSDefaultPort; break;
			default:
				*out_default_port = -1; break;
			}
		}
		if (out_charset) {
			switch (in_id) {
			case SLIM_URL_SCHEME_FILEP:
				*out_charset = in_class->fFilepCharSet; break;
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
			case SLIM_URL_SCHEME_DVB: /*fall through*/
#endif
			case SLIM_URL_SCHEME_JAVASCRIPT:
			case SLIM_URL_SCHEME_DATAP:
			case SLIM_URL_SCHEME_ABOUT:
				*out_charset = SLIM_CHARSET_UTF_8; break;
			default:
				*out_charset = SLIM_CHARSET_UNCERTAIN; break;
			}
		}
		if (out_alt_proc)
			*out_alt_proc = slim_nil;
		return slim_true;
	}
	if (in_id < 0)
		pix = slim_pix_nil;
	else
		pix = URLSchemeInfo_FindPixByID(in_class, in_id);
	if (pix == slim_pix_nil) {
		if (out_scheme_flag)
			*out_scheme_flag = SLIM_FLAG_NONE;
		if (out_default_host)
			*out_default_host = slim_nil;
		if (out_default_port)
			*out_default_port = -1;
		if (out_charset)
			*out_charset = SLIM_CHARSET_UNCERTAIN;
		if (out_alt_proc)
			*out_alt_proc = slim_nil;
		return slim_false;
	}
	uinfo = TDataArena_LocateItem(in_class->fDataArena, pix);
	if (out_scheme_flag)
		*out_scheme_flag = uinfo->fSchemeFlag;
	if (out_default_host)
		*out_default_host = uinfo->fDefaultHost;
	if (out_default_port)
		*out_default_port = uinfo->fDefaultPort;
	if (out_charset)
		*out_charset = uinfo->fCharSet;
	if (out_alt_proc)
		*out_alt_proc = uinfo->fMakeAbsoluteURLProc;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	return slim_true;
}

void
URLSchemeInfo_SplitURLX(TURLSchemeInfoClass *in_class, slim_char *in_spec, slim_int in_len,
						slim_split_ss *out_ss, slim_int *out_scheme_id, slim_int *out_scheme_flag,
						slim_char **out_default_host, slim_int *out_default_port)
{
	slim_int scheme_id, flag, default_port;
	slim_char *default_host;
	slim_bool use_port;

	SLIM_ENTER(URLSchemeInfo_SplitURLX);
	
	/* zap leading and trailing whitespaces */
	slim_ss_zapwhite(&in_spec, &in_len);

	/* check scheme */
	if (slim_url_ss_scheme(in_spec, in_len, &out_ss[SLIM_SPLITURL_SCHEME]) == SLIM_E_OK) {
		in_spec = out_ss[SLIM_SPLITURL_SCHEME].s + out_ss[SLIM_SPLITURL_SCHEME].len;
		in_len -= out_ss[SLIM_SPLITURL_SCHEME].len;
		scheme_id = URLSchemeInfo_IDFindSS(in_class, out_ss[SLIM_SPLITURL_SCHEME].s, out_ss[SLIM_SPLITURL_SCHEME].len);
		URLSchemeInfo_ItemInfo(in_class, scheme_id, &flag, &default_host, &default_port, slim_nil, slim_nil);
		use_port = (default_port >= 0);
	} else {
		/* relative URI */
		scheme_id = SLIM_URL_SCHEME_UNKNOWN;
		flag = SLIM_URL_SCHEMEFLAG_HIERARCHICAL
			 | SLIM_URL_SCHEMEFLAG_CONVERT_CHSET
			 | SLIM_URL_SCHEMEFLAG_HAS_FRAGMENT
			 | SLIM_URL_SCHEMEFLAG_HAS_QUERY
			 | SLIM_URL_SCHEMEFLAG_HAS_USERINFO
			 | SLIM_URL_SCHEMEFLAG_COMPLETE_EMPTY_PATH
			 | SLIM_URL_SCHEMEFLAG_USE_IDN_HOST;
		default_port = -1;
		default_host = slim_nil;
		use_port = slim_true;
	}

	if (out_scheme_id)
		*out_scheme_id = scheme_id;
	if (out_scheme_flag)
		*out_scheme_flag = flag;
	if (out_default_host)
		*out_default_host = default_host;
	if (out_default_port)
		*out_default_port = default_port;
	slim_split_url_ss_x(in_spec, in_len, flag, out_ss);
	slim_split_url_ss_authority(flag, use_port, out_ss);
}

TURLString
URLSchemeInfo_MakeURLWithQueryX(TURLSchemeInfoClass *in_class, TURLString in_base,
								slim_char *in_query, slim_int in_query_len, slim_bool in_add)
{
	TURLString url;
	slim_char *s;
	TString str;
	TStringFormatCookie cookie;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_int scheme_flag;

	s = TURLString_Lock(in_base);
	if (in_class != slim_nil) {
		URLSchemeInfo_SplitURLX(in_class, s, TURLString_Length(in_base),
			ss, slim_nil, &scheme_flag, slim_nil, slim_nil);
	} else {
		/* obsolete */
		slim_split_url_ss(s, TURLString_Length(in_base), ss);
		scheme_flag = SLIM_URL_SCHEMEFLAG_HAS_QUERY;
	}
	/* check action url and remove query and add fragment, if exists */
	str = String_NewSS(s, ss[SLIM_SPLITURL_PATH].s - s + ss[SLIM_SPLITURL_PATH].len);
	if (!str) {
		TURLString_Unlock(in_base);
		return slim_nil;
	}

	TString_ContinueFormat(str, &cookie, ss[SLIM_SPLITURL_PATH].s - s + ss[SLIM_SPLITURL_PATH].len);
	if (scheme_flag & SLIM_URL_SCHEMEFLAG_HAS_QUERY) {
		if (in_add && ss[SLIM_SPLITURL_QUERY].len > 0) {
			if (!TString_FormatSS(str, &cookie, ss[SLIM_SPLITURL_QUERY].s, ss[SLIM_SPLITURL_QUERY].len))
				goto error_exit;
			if (!TString_FormatChar(str, &cookie, SLIM_C('&')))
				goto error_exit;
		} else {
			if ((in_query_len > 0) && (!TString_FormatChar(str, &cookie, SLIM_C('?'))))
				goto error_exit;
		}
		if (!TString_FormatSS(str, &cookie, in_query, in_query_len))
			goto error_exit;
	} else {
		/* not add or replace query */
	}
	if (ss[SLIM_SPLITURL_FRAGMENT].len > 0) {
		if (!TString_FormatSS(str, &cookie, ss[SLIM_SPLITURL_FRAGMENT].s, ss[SLIM_SPLITURL_FRAGMENT].len))
			goto error_exit;
	}
	TString_EndFormat(str, &cookie);
	TURLString_Unlock(in_base);
	url = URLString_NewTS(str);
	TString_Delete(str);
	return url;
	
 error_exit:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	TURLString_Unlock(in_base);
	return slim_nil;
}

slim_bool
URLSchemeInfo_CompareURLSS(TURLSchemeInfoClass *in_class, TURLString in_url,
						   slim_char *in_s, slim_int in_len, slim_int in_flag)
{
	slim_split_ss ss_s[SLIM_SPLITURL_SPLITS], ss_t[SLIM_SPLITURL_SPLITS];
	slim_int def_port_s, def_port_t;
	slim_char *def_host_s, *def_host_t;
	slim_bool ok;

	URLSchemeInfo_SplitURLX(in_class,
		TURLString_Locate(in_url), TURLString_Length(in_url),
		ss_s, slim_nil, slim_nil, &def_host_s, &def_port_s);
	URLSchemeInfo_SplitURLX(in_class, in_s, in_len,
		ss_t, slim_nil, slim_nil, &def_host_t, &def_port_t);

	ok = slim_urlss_cmp(ss_s, ss_t, def_host_s, def_host_t, def_port_s, def_port_t, in_flag);

	TURLString_Unlocate(in_url);
	return ok;
}

/*
 * mailto: scheme parser
 * cf. RFC2368
 */

static void
TMailToInfo_TidyValues(TMailToInfo *self)
{
	slim_int i;
	for (i = 0; i < SLIM_MAILTOINFO_TYPES_NUM; i++) {
		if (self->fValue[i]) {
			TString_Delete(self->fValue[i]);
			self->fValue[i] = slim_nil;
		}
	}
}

SLIM_API void
TMailToInfo_Initialize(TMailToInfo *self, slim_int in_flag)
{
	SLIM_ENTER(TMailToInfo_Initialize);

	slim_memset(self, 0, sizeof(TMailToInfo));
	self->fFlag = in_flag;
}

SLIM_API void
TMailToInfo_Finalize(TMailToInfo *self)
{
	SLIM_ENTER(TMailToInfo_Finalize);

	TMailToInfo_TidyValues(self);
	if (self->fSeparator)
		TString_Delete(self->fSeparator);
}

SLIM_API slim_bool
TMailToInfo_SetSeparator(TMailToInfo *self, slim_char *in_separator, slim_int in_separator_len)
{
	SLIM_ENTER(TMailToInfo_SetSeparator);

	if (self->fSeparator)
		TString_Delete(self->fSeparator);
	if (!in_separator) {
		self->fSeparator = slim_nil;
		return slim_true;
	}
	self->fSeparator = String_NewSS(in_separator, in_separator_len);
	return (self->fSeparator ? slim_true : slim_false);
}

SLIM_API slim_bool
TMailToInfo_MakeInfo(TMailToInfo *self, slim_char *in_spec, slim_int in_len, slim_bool in_unescape)
{
	TStringFormatCookie cookie;
	slim_char *headers[SLIM_MAILTOINFO_TYPES_NUM];
	slim_split_ss ss[2];
	slim_int i, flag;
	slim_bool query, ok = slim_true;

	SLIM_ENTER(TMailToInfo_MakeInfo);

	headers[SLIM_MAILTOINFO_TYPE_TO] = SLIM_T("to=");
	headers[SLIM_MAILTOINFO_TYPE_CC] = SLIM_T("cc=");
	headers[SLIM_MAILTOINFO_TYPE_BCC] = SLIM_T("bcc=");
	headers[SLIM_MAILTOINFO_TYPE_FROM] = SLIM_T("from=");
	headers[SLIM_MAILTOINFO_TYPE_KEYWORDS] = SLIM_T("keywords=");
	headers[SLIM_MAILTOINFO_TYPE_SUBJECT] = SLIM_T("subject=");
	headers[SLIM_MAILTOINFO_TYPE_COMMENTS] = SLIM_T("comments=");
	headers[SLIM_MAILTOINFO_TYPE_BODY] = SLIM_T("body=");

	/* zap leading and trailing whitespaces */
	slim_ss_zapwhite(&in_spec, &in_len);

	/* check scheme */
	if (self->fFlag & SLIM_MAILTOINFO_FLAG_SCHEME) {
		if (!slim_ss_iprefix_ss(in_spec, in_len, SLIM_T("mailto:"), 7))
			return slim_false;
		in_spec += 7; in_len -= 7; /* 'mailto:' */
	}

	/* initialize out parameters */
	TMailToInfo_TidyValues(self);
	for (i = 0, flag = 1; i < SLIM_MAILTOINFO_TYPES_NUM; i++, flag <<= 1) {
		if (self->fFlag & flag) {
			self->fValue[i] = String_NewSS(slim_nil, 0);
			if (!self->fValue[i]) {
				TMailToInfo_TidyValues(self);
				return slim_false;
			}
		}
	}

	/* check mailbox */
	SLIM_SPLIT_SS_SET(ss[0], in_spec, in_len);
	query = slim_splboth_char(ss, SLIM_C('?'));
	if (self->fValue[SLIM_MAILTOINFO_TYPE_TO]) {
		TString_StartFormat(self->fValue[SLIM_MAILTOINFO_TYPE_TO], &cookie);
		if (in_unescape)
			ok = ok && TString_FormatUnescapeSS(self->fValue[SLIM_MAILTOINFO_TYPE_TO], &cookie, ss[1].s, ss[1].len);
		else
			ok = ok && TString_FormatSS(self->fValue[SLIM_MAILTOINFO_TYPE_TO], &cookie, ss[1].s, ss[1].len);
		TString_EndFormat(self->fValue[SLIM_MAILTOINFO_TYPE_TO], &cookie);
	}
	/* Ugh!: using '?' twice is incorrect. check this? */

	/* check headers */
	if (ok && query && !(self->fFlag & SLIM_MAILTOINFO_FLAG_NOHEADER)) {
		while (ss[0].len > 0) {
			slim_splboth_char(ss, SLIM_C('&'));
			for (i = 0; i < SLIM_MAILTOINFO_TYPES_NUM; i++) {
				if (self->fValue[i] && slim_ss_iprefix_cs(ss[1].s, ss[1].len, (slim_char *)headers[i]))
					break;
			}
			if (i < SLIM_MAILTOINFO_TYPES_NUM) {
				SLIM_SS_FORWARD(ss[1].s, ss[1].len, slim_strlen((slim_char *)headers[i]));
				TString_StartFormat(self->fValue[i], &cookie);
				if (TStringFormatCookie_CurrentLength(&cookie) > 0) {
					if (i >= SLIM_MAILTOINFO_TYPES_CONCAT) {
						/* Subject, Comments and Body should not be concatenated */
						TString_EndFormat(self->fValue[i], &cookie);
						break;
					}
					if (self->fSeparator)
						ok = ok && TString_FormatTS(self->fValue[i], &cookie, self->fSeparator);
					else
						ok = ok && TString_FormatChar(self->fValue[i], &cookie, SLIM_C(',') /* default separator */);
				}
				if (in_unescape)
					ok = ok && TString_FormatUnescapeSS(self->fValue[i], &cookie, ss[1].s, ss[1].len);
				else
					ok = ok && TString_FormatSS(self->fValue[i], &cookie, ss[1].s, ss[1].len);
				TString_EndFormat(self->fValue[i], &cookie);
			}
		}
	}
	if (!ok)
		TMailToInfo_TidyValues(self);
	return ok;
}
