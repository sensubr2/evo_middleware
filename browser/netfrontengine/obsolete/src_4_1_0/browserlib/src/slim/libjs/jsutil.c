/*
	jsutil.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* utility function */

/* Some functions will be inserted in slim */

/*
		category Zs
		0020          ; Grapheme_Base # Zs       SPACE
		00A0          ; Grapheme_Base # Zs       NO-BREAK SPACE
		1680          ; Grapheme_Base # Zs       OGHAM SPACE MARK
		2000..200B    ; Grapheme_Base # Zs  [12] EN QUAD..ZERO WIDTH SPACE
		202F          ; Grapheme_Base # Zs       NARROW NO-BREAK SPACE
		205F          ; Grapheme_Base # Zs       MEDIUM MATHEMATICAL SPACE
		3000          ; Grapheme_Base # Zs       IDEOGRAPHIC SPACE
*/

slim_int
js_i18n_ucs2_ctype(slim_int in_value)
{
	slim_int lo;

	switch(in_value >> 8) {
	case 0x00:
		switch(in_value & 0xff) {
		case 0x20: case 0xa0:
			return JS_CTYPE_Zs;
		case 0x0a: case 0x0d:
			return JS_CTYPE_LINETERMINATOR;
		}
		break;
	case 0x16:
		lo = (in_value & 0xff);
		if (lo == 0x80)
			return JS_CTYPE_Zs;
		break;
	case 0x20:
		switch(in_value & 0xff) {
		case 0x00: case 0x01: case 0x02: case 0x03:
		case 0x04: case 0x05: case 0x06: case 0x07:
		case 0x08: case 0x09: case 0x0a: case 0x0b:
		case 0x2f: case 0x5f:
			return JS_CTYPE_Zs;
		case 0x28: case 0x29:
			return JS_CTYPE_LINETERMINATOR;
		}
		break;
	case 0x30:
		lo = (in_value & 0xff);
		if (lo == 0x00)
			return JS_CTYPE_Zs;
		break;
	}
	return SLIM_FLAG_NONE;
}

slim_int
CharSet_CheckSpace(slim_char *in_s, slim_int in_l, slim_int in_charset)
{
	slim_int c0, c1, c2, bytes, ucs2_bytes, value;
	slim_char ucs2[4];
	slim_split_ss ss;

	if (in_l <= 0)
		return 0;
	if (slim_isspace(*in_s))
		return 1;
	if (*in_s <= 0x7f)
		return 0;
	switch(in_charset) {
	case SLIM_CHARSET_SHIFT_JIS:
		if (in_l >= 2 && in_s[0] == 0x81 && in_s[1] == 0x40)
			return 2;
		break;
	case SLIM_CHARSET_EUC_JP:
		if (in_l >= 2 && in_s[0] == 0xa1 && in_s[1] == 0xa1)
			return 2;
		break;
	case SLIM_CHARSET_UTF_8:
		c0 = in_s[0];
		if (c0 == 0xc2) {
			if ((in_l >= 2) && (in_s[1] == 0xa0))
				return 2; /* nbsp */
			return 0;
		}
		if (in_l >= 3) {
			c1 = in_s[1]; c2 = in_s[2];
			if ((c0 == 0xe1 && c1 == 0x9a && c2 == 0x80) ||
				(c0 == 0xe2 && c1 == 0x80 && ((c2 >= 0x80 && c2 <= 0x8b) || c2 == 0xaf)) ||
				(c0 == 0xe2 && c1 == 0x81 && c2 == 0x9f) ||
				(c0 == 0xe3 && c1 == 0x80 && c2 == 0x80) ||
				(c0 == 0xef && c1 == 0xbb && c2 == 0xbf))
				return 3;
		}
		return 0;
	default:
		bytes = slim_i18n_charlen(in_s, in_l, in_charset);
		if (bytes <= 0)
			break;
		SLIM_SPLIT_SS_SET(ss, in_s, bytes);
		ucs2_bytes = CharSet_Convert(&ucs2[0], &ss, SLIM_CHARSET_UCS_2BE, in_charset);
		if (ucs2_bytes == 2) {
			value = SLIM_PEEK_16_BE_UA(&ucs2[0]);
			if (js_i18n_ucs2_isZs(value))
				return bytes;
		}
		break;
	}
	return 0;
}

/*	skip space, except eol  */

void
CharSet_SkipBlank(slim_char **inout_s, slim_int *inout_l, slim_int in_charset)
{
	slim_char *s;
	slim_int l, char_len;

	s = *inout_s;
	l = *inout_l;

	while(l > 0) {
		if (slim_iseol(*s))
			break;
		if (!slim_isspace(*s))
			break;
		SLIM_SS_INC(s, l);
	}
	if (l > 0 && *s >= 0x80) {
		while(l > 0) {
			if (slim_iseol(*s))
				break;
			char_len = CharSet_CheckSpace(s, l, in_charset);
			if (char_len <= 0)
				break;
			SLIM_SS_FORWARD(s, l, char_len);
		}
	}
	*inout_s = s;
	*inout_l = l;
}

void
js_i18n_skipspace(slim_char **inout_s, slim_int *inout_len, slim_int in_charset)
{
	slim_char *s;
	slim_int len, char_len;

	s = *inout_s;
	len = *inout_len;

	while(len > 0) {
		if (!slim_isspace(*s))
			break;
		SLIM_SS_INC(s, len);
	}
	if (len > 0 && *s >= 0x80) {
		while(len > 0) {
			char_len = CharSet_CheckSpace(s, len, in_charset);
			if (char_len <= 0)
				break;
			SLIM_SS_FORWARD(s, len, char_len);
		}
	}
	*inout_s = s;
	*inout_len = len;
}

void
slim_ss_chopchar(slim_char **inout_s, slim_int *inout_l, slim_int in_c)
{
	slim_char *s, *t;
	slim_int l;

	SLIM_ENTER(slim_ss_chopchar);

	s = *inout_s; l = *inout_l;
	if (l > 0){
		t = s + l;
		while (l > 0){
			t--;
			if (*t != in_c)
				break;
			l--;
		}
	}
	*inout_s = s;
	*inout_l = l;
}

slim_double
js_util_exp10i(slim_int in_n)
{
#ifdef JS_CONFIG_USE_EXTERNAL_EXP10I
	return js_exp10i(in_n);
#else
	slim_double v, base;
	slim_bool neg;

	neg = slim_false;

	if (in_n < 0) {
		in_n = - in_n;
		neg = slim_true;
	}

	v = JS_DBL(1);
	base = JS_DBL(10);

	while(in_n > 0) {
		if (in_n & 1)
			v *= base;
		in_n >>= 1;
		base = base * base;
	}

	return neg ? 1 / v : v;
#endif
}

static void
js_util_parseint32(slim_char *in_s, slim_int in_l, slim_int in_radix, TJSContext in_cnt, 
				 slim_char **out_s, slim_int *out_l, TJSValue *out_v)
{
	slim_char *s;
	slim_int n, l;

	n = slim_ss_strtoi(in_s, in_l, &s, &l, in_radix);
	if (out_s) *out_s = s;
	if (out_l) *out_l = l;
	if (in_s < s) {
		TJSValue_SetInt(out_v, n);
	} else {
		TJSValue_SetNaN(out_v);
	}
}

/*
	parseInt (see ECMA262-3, 15.1.2.2)
	0[d]
	0x[h]
	''	->	NaN
 */

void
js_util_parseint(slim_char *in_s, slim_int in_l, slim_int in_radix, TJSContext in_cnt, 
				 slim_char **out_s, slim_int *out_l, TJSValue *out_v)
{
	slim_bool pos;
	slim_int l, d;
	slim_char *s, *p;
	slim_double dbl;

	if (!TJSContext_CheckUseDouble(in_cnt)) {
		js_util_parseint32(in_s, in_l, in_radix, in_cnt, out_s, out_l, out_v);
		return;
	}

	s = in_s;
	l = in_l;

	js_i18n_skipspace(&s, &l, TJSContext_CharSet(in_cnt));

	pos = slim_true;
	if (l > 0 && (s[0] == SLIM_C('+') || s[0] == SLIM_C('-'))) {
		if (s[0] == SLIM_C('-'))
			pos = slim_false;
		SLIM_SS_INC(s, l);
	}

	if (in_radix == 0 || in_radix == 16) {
		if (in_radix == 0) {
			in_radix = 10;
			if (l > 0 && s[0] == SLIM_C('0'))
				in_radix = 8; /* ecma3 says that you may leave radix unchanged. */
		}
		if (slim_ss_iprefix_ss(s, l, SLIM_T("0x"), 2)) {
			in_radix = 16;
			SLIM_SS_FORWARD(s, l, 2);
		}
	}

	p = s;
	dbl = JS_DBL(0);
	while(l > 0) {
		d = slim_ctoi(*s);
		if (d < 0 || d >= in_radix)
			break;
		SLIM_SS_INC(s, l);
		/* Ugh!: overflow? */
		dbl = dbl * in_radix + d;
	}

	if (s > p) {
		if (out_s) *out_s = s;
		if (out_l) *out_l = l;
		if (dbl == JS_DBL(0) && !pos) {
			TJSValue_SetMinusZero(out_v);
		} else {
			if (!pos)
				dbl = -dbl;
			TJSValue_FromDouble(out_v, JS_PRM_INT, dbl);
		}
	}else{
		if (out_s) *out_s = in_s;
		if (out_l) *out_l = in_l;
		TJSValue_SetNaN(out_v);
	}
}

static void
js_util_parsefloat_nodouble(slim_char *in_s, slim_int in_l, TJSContext in_cnt, slim_char **out_s, slim_int *out_l,
				   TJSValue *out_v)
{
	slim_char *s, *s2;
	slim_int n, l, l2;
	slim_bool dig;

	n = slim_ss_strtoi(in_s, in_l, &s, &l, 10);
	dig = (in_s != s);
	if (l > 0 && *s == SLIM_C('.')) {
		SLIM_SS_INC(s, l);
		if (l > 0 && slim_isdigit(*s)) {
			slim_ss_strtoi(s, l, &s, &l, 10);
			dig = slim_true;
		}
	}
	if (!dig) {
		if (out_s) *out_s = in_s;
		if (out_l) *out_l = in_l;
		TJSValue_SetNaN(out_v);
		return;
	}
	if (l >= 2 && slim_tolower(*s) == SLIM_C('e')) {
		slim_ss_strtoi(s + 1, l - 1, &s2, &l2, 10);
		if (s + 1 != s2) {
			s = s2; l = l2;
		}
	}
	if (out_s) *out_s = s;
	if (out_l) *out_l = l;
	TJSValue_SetInt(out_v, n);
}

/*
	parseFloat()
	StrDecimalLiteral (see ECMA262-3, 9.3.1, 15.1.2.3)
  [+/-] Decimal . [Decimal] [e [+/-] Decimal]
  [+/-] . Decimal [e [+/-] Decimal]
  [+/-] Decimal [e [+/-] Decimal]
  [+/-] Infinity
  '' => NaN
 */

void
js_util_parsefloat(slim_char *in_s, slim_int in_l, TJSContext in_cnt, slim_char **out_s, slim_int *out_l,
				   TJSValue *out_v)
{
	slim_bool pos, dig;
	slim_double dbl;
	slim_int l, dec, i, e, l2, e2;
	slim_char *s, *s2;

	if (!TJSContext_CheckUseDouble(in_cnt)) {
		js_util_parsefloat_nodouble(in_s, in_l, in_cnt, out_s, out_l, out_v);
		return;
	}

	s = in_s;
	l = in_l;

	js_i18n_skipspace(&s, &l, TJSContext_CharSet(in_cnt));

	pos = slim_true;
	if (l > 0 && (*s == SLIM_C('+') || *s == SLIM_C('-'))) {
		if (*s == SLIM_C('-'))
			pos = slim_false;
		SLIM_SS_INC(s, l);
	}

	if (slim_ss_prefix_ss(s, l, SLIM_TKNAM_JSTOKEN_Infinity, SLIM_TKLEN_JSTOKEN_Infinity)) {
		SLIM_SS_FORWARD(s, l, SLIM_TKLEN_JSTOKEN_Infinity);
		if (out_s) *out_s = s;
		if (out_l) *out_l = l;
		if (pos) {
			TJSValue_SetPositiveInfinity(out_v);
		} else {
			TJSValue_SetNegativeInfinity(out_v);
		}
		return;
	}

	dbl = JS_DBL(0);
	dig = slim_false;
	dec = SLIM_INT_MAX;
	while(l > 0) {
		if (*s == SLIM_C('.')) {
			if (dec > 0) {
				dec = 0;	/* first '.' */
				SLIM_SS_INC(s, l);
				continue;
			} else {
				break;/* second '.' */
			}
		}
		i = slim_ctoi(*s);
		if (i < 0 || i > 9)
			break;
		/* Ugh!: overflow */
		dbl = dbl * 10 + i;
		dec--;
		dig = slim_true;
		SLIM_SS_INC(s, l);
	}
	if (dec > 0)
		dec = 0;

	if (!dig) {
		if (out_s) *out_s = in_s;
		if (out_l) *out_l = in_l;
		TJSValue_SetNaN(out_v);
		return;
	}

	e = 0;
	if (l >= 2 && slim_tolower(*s) == SLIM_C('e')) {
		e = slim_ss_strtoi(s + 1, l - 1, &s2, &l2, 10);
		if (s + 1 != s2) {
			s = s2;
			l = l2;
		} else {
			e = 0;
		}
	}

	e2 = dec + e; 
	if (e2 >= 0) {
		dbl *= js_util_exp10i(e2);
	} else if (e2 >= -JS_DBL_MAX_10_EXP) {
		dbl /= js_util_exp10i(-e2);
	} else {
		dbl /= js_util_exp10i(-e2 - JS_DBL_MAX_10_EXP);
		dbl /= js_util_exp10i(JS_DBL_MAX_10_EXP);
	}

	if (out_s) *out_s = s;
	if (out_l) *out_l = l;

	if (dbl == JS_DBL(0) && !pos) {
		TJSValue_SetMinusZero(out_v);
	} else {
		if (!pos)
			dbl = -dbl;
		if (dec + e >= 0) {
			TJSValue_FromDouble(out_v, JS_PRM_INT, dbl);
		} else {
			TJSValue_SetDouble(out_v, dbl);
		}
	}
}

/*
	ToNumber()
	StrNumericLiteral (see ECMA262-3, 9.3.1)
	= StrDecimalLiteral
	| 0xHexDigit
	| ''( => 0)
 */

void
js_util_tonumber(slim_char *in_s, slim_int in_l, TJSContext in_cnt, slim_char **out_s, slim_int *out_l,
				 TJSValue *out_v)
{
	slim_char *s;
	slim_int l;

	s = in_s;
	l = in_l;

	js_i18n_skipspace(&s, &l, TJSContext_CharSet(in_cnt));

	if (l == 0) {
		if (out_s) *out_s = s;
		if (out_l) *out_l = l;
		TJSValue_SetInt(out_v, 0);
	} else if (slim_ss_iprefix_ss(s, l, SLIM_T("0x"), 2)) {
		js_util_parseint(s, l, 16, in_cnt, out_s, out_l, out_v);
	} else {
		js_util_parsefloat(s, l, in_cnt, out_s, out_l, out_v);
	}
}

/*
	Note:	the return value is a double type. 
 */

slim_double
js_double_tointeger(slim_double in_dbl)
{
	return  js_sign(in_dbl) * js_floor(js_fabs(in_dbl));
}

slim_char
js_itoc(slim_int i)
{
	return SLIM_T("0123456789abcdefghijklmnopqrstuvwxyz")[i];
}

#if 0
static void
js_util_double_debug_print(slim_double in_dbl)
{
	slim_int i;
	slim_char *s;

	SLIM_DPW(("%e: ", in_dbl));
	s = (slim_char*)&in_dbl;
	for(i = 0; i < sizeof(slim_double) - 1; i++, s++) {
		SLIM_DPW(("%x ", *s));
	}
	SLIM_DP(("%x ", *s));
}
#endif

/*
return dbl such that
	in_dbl = dbl * in_radix ^ *out_n
  and
	1.0 <= dbl < in_radix
 */

static slim_double
js_util_double_norm(slim_double in_dbl, slim_int in_radix, slim_int *out_n)
{
	slim_int n, n4;
	slim_double dbl, r, r4, r_4;

	SLIM_ASSERT(in_dbl > JS_DBL(0) && in_dbl < JS_DBL(1));

	dbl = in_dbl;
	r = r4 = in_radix;
	r4 *= r4;
	r4 *= r4;
	n4 = 4;
	/* r ^ n4 == r4 */

	n = 0;
	r_4 = 1 / r4;

	while(dbl < r_4 && n >= -1074) {
		dbl *= r4;
		n -= n4;
	}

	while(dbl < JS_DBL(1) && n >= -1074) {
		dbl *= r;
		n--;
	}
	*out_n = n;
	return dbl;
}

/*
return: base such that 
	base <= in_dbl < base * in_radix, where base is in_radix ^ *out_n. 
 */

static slim_double
js_util_double_calc_base(slim_double in_dbl, slim_int in_radix, slim_int *out_n)
{
	slim_double base, tmp, r, r4;
	slim_int n, n4;
	slim_bool div = slim_false;

	SLIM_ASSERT(in_dbl >= JS_DBL(1));
	SLIM_ASSERT(in_radix >= 2 && in_radix <= 36);

	r = r4 = in_radix;
	r4 *= r4;
	r4 *= r4;
	n4 = 4;
	/* r ^ n4 == r4 */

	base = JS_DBL(1);
	n = 0;

	if (in_dbl > r4) {
		if (in_dbl > JS_DBL_MAX / r4) {
			in_dbl /= r4;
			div = slim_true;
		}
		for(; n <= 1024; n += n4) {
			tmp = base * r4;
			if (tmp > in_dbl)
				break;
			base = tmp;
		}
	}

	for(; n <= 1024; n++) {
		tmp = base * r;
		if (tmp > in_dbl)
			break;
		base = tmp;
	}
	if (!div) {
		*out_n = n;
		return base;
	} else {
		*out_n = n + n4;
		return base * r4;
	}
}

static void
js_util_double_inc(slim_char *inout_s, slim_int in_count, slim_int in_radix,
				   slim_int *inout_n)
{
	slim_char *s;
	slim_int c;

	s = inout_s + in_count - 1;

	c = js_itoc(in_radix - 1);
	while(s >= inout_s) {
		if (*s == c) {
			*s = SLIM_C('0');
			s--;
			continue;
		}
		*s = js_itoc(slim_ctoi(*s) + 1);
		return;
	}
	*inout_s = SLIM_C('1');
	++*inout_n;
}

/*
output:
	slim_bool *out_sign		slim_false	positive
							slim_true	negative
Note:
	This function doesn't add to a last '\0'. 
 */

static slim_int
js_util_ecvt(slim_double in_dbl, slim_int in_radix, slim_int in_count,
			slim_int *out_dec, slim_bool *out_sign, slim_char *out_s)
{
	slim_double dbl, base;
	slim_char *s;
	slim_int l, i, n, lsb;

	SLIM_ASSERT(in_count > 0);

	dbl = in_dbl;
	s = out_s;
	l = in_count;

	*out_sign = slim_false;
	if (dbl < 0) {
		*out_sign = slim_true;
		dbl = -dbl;
	}

	/* Ugh!: 0? */
	if (dbl == JS_DBL(0)) {
		for(; l > 0; l--)
			*s++ = SLIM_C('0');
		*out_dec = 0;
		return in_count;
	} else if (dbl < JS_DBL(1)) {
		dbl = js_util_double_norm(dbl, in_radix, &n);
		SLIM_ASSERT(dbl >= JS_DBL(1));
		base = JS_DBL(1);
	} else {
		base = js_util_double_calc_base(dbl, in_radix, &n);
		if (base >= JS_DBL_MAX / in_radix) {
			dbl /= in_radix;
			base /= in_radix;
		}
	}

	i = 0;
	while(l > 0) {
		i = js_dtoi(dbl / base);
		*s++ = js_itoc(i);
		l--;
		dbl = (dbl - i * base) * in_radix;
	}
	lsb = i;
	i = js_dtoi(dbl / base);
	/* Ugh!: */
	if ((in_count < 15 && i * 2 >= in_radix) ||
		(in_count >= 15 && ((lsb & 1) == 1 && (i * 2 >= in_radix) ||
							(lsb == in_radix - 1 && i > 0))))
		js_util_double_inc(out_s, in_count, in_radix, &n);
	*out_dec = n + 1;
	return in_count;
}

/*
	This function is unlike _fcvt(). 
	This function generates leading '0's. 

input:
    (in_dbl, in_count)	= (0.0123, 3)
output:
	(out_dec, out_s)	= (1, '0012')

Note:
	This function doesn't add to a last '\0'. 
*/

static slim_int
js_util_fcvt(slim_double in_dbl, slim_int in_radix, slim_int in_count,
			slim_int *out_dec, slim_bool *out_sign, slim_char *out_s)
{
	slim_double dbl, base;
	slim_char *s;
	slim_int l, i, n, lsb;

	SLIM_ASSERT(in_count >= 0);

	dbl = in_dbl;
	s = out_s;
	l = in_count;

	if (dbl < JS_DBL(1)) {
		n = 0;
		l = in_count + 1;
		base = JS_DBL(1);
	} else {
		base = js_util_double_calc_base(dbl, in_radix, &n);
		l += n + 1;
		if (base >= JS_DBL_MAX / in_radix) {
			dbl /= in_radix;
			base /= in_radix;
		}
	}

	i = 0;
	while(l > 0) {
		i = js_dtoi(dbl / base);
		*s++ = js_itoc(i);
		l--;
		dbl = (dbl - i * base) * in_radix;
	}
	lsb = i;
	i = js_dtoi(dbl / base);
	/* Ugh!: */
	if ((in_count < 15 && i * 2 >= in_radix) ||
		(in_count >= 15 && ((lsb & 1) == 1 && (i * 2 >= in_radix) ||
							(lsb == in_radix - 1 && i > 0))))
		js_util_double_inc(out_s, s - out_s, in_radix, &n);
	*out_dec = n + 1;
	return s - out_s;
}

/*
	longest
		fixed	- 123456789012345678901.1234567890123456 \0
			1 + 21 + 1 + (16) + 1= 40 bytes
		exp		- 1.234567890123456 e+100 \0
			1 + (16) + 1 + 5 + 1 = 24 bytes
*/

slim_int
js_double_tostring(slim_double in_dbl, slim_int in_radix, slim_char *out_s)
{
	slim_char *s, *end_s;
	slim_int l, dec;
	slim_bool sign;

	SLIM_ASSERT(in_radix >= 2 && in_radix <= 36);
	s = out_s;
	if (in_dbl < 0) {
		*s++ = SLIM_C('-');
		in_dbl = -in_dbl;
	}
	l = js_util_ecvt(in_dbl, in_radix, JS_DBL_DIG + 1, &dec, &sign, s);
	slim_ss_chopchar(&s, &l, SLIM_C('0'));
	if (l == 0) {
		/* 0 */
		*s++ = SLIM_C('0');
	} else if (dec <= -6 || dec > 21) {
		/* 1.23e+100 */
		slim_ss_chopchar(&s, &l, SLIM_C('0'));
		SLIM_ASSERT(l > 0);
		if (l > 1) {
			slim_memmove(s + 2, s + 1, l - 1);
			s[1] = SLIM_C('.');
			l++;
		}
		s += l;
		*s++ = SLIM_C('e');
		dec--;
		if (dec >= 0)
			*s++ = SLIM_C('+');
		s += slim_format_int(s, dec);
	} else if (dec >= l) {
		/* 12300 (l is 3, dec is 5) */
		end_s = s + dec;
		s += l;
		while(s < end_s)
			*s++ = SLIM_C('0');
	} else if (dec > 0) {
		/* 1.23 (l is 3, dec is 1) */
		slim_memmove(s + dec + 1, s + dec, l - dec);
		s[dec] = SLIM_C('.');
		s += l + 1;
	} else {
		SLIM_ASSERT(dec <= 0);
		/* 0.0123 (l is 3, dec is -1) */
		slim_memmove(s + 2 - dec, s, l);
		*s++ = SLIM_C('0');
		*s++ = SLIM_C('.');
		end_s = s - dec;
		while(s < end_s)
			*s++ = SLIM_C('0');
		s += l;
	}
	*s = 0;
	return s - out_s;
}

/*
	in_dbl => " [-] ddd . ddd \0 "
	Note:	
		out_s needs (1 + log10(in_dbl) + 1 ( + 1?)  + 1 + in_count + 1) bytes;
	return length;

  descriptions in ecma3a. 
  15.7.4.5 Number.prototype.toFixed (fractionDigits)
	Return a string containing the number represented in fixed-point notation 
	with fractionDigits digits after the decimal point. 
 */
slim_int
js_double_tofixed(slim_double in_dbl, slim_int in_count, slim_char *out_s)
{
	slim_char *s;
	slim_int l, dec;
	slim_bool sign;

	SLIM_ASSERT(in_count >= 0);

	s = out_s;
	if (in_dbl < 0) {
		*s++ = SLIM_C('-');
		in_dbl = -in_dbl;
	}
	l = js_util_fcvt(in_dbl, 10, in_count, &dec, &sign, s);
	if (l < dec + in_count) {
		s[l++] = SLIM_C('0');
	}
	SLIM_ASSERT(l == dec + in_count);
	if (in_count == 0) {
		s += l;
	} else if (dec > 0) {
		slim_memmove(s + dec + 1, s + dec, l - dec);
		s[dec] = SLIM_C('.');
		s += l + 1;
	}
	*s = 0;
	return s - out_s;
}

/*
	in_dbl ->	" [-] d . ddd e [+/-] ddd \0 "
	out_s needs in_count + 9 byte. 
				(if in_count == -1, 29 bytes. )
	return length

	if (in_count == -1) => cut tail '0's
		Example: 0.100e10 => 0.1e10

description in ecma3a. 
15.7.4.6 Number.prototype.toExponential (fractionDigits)
	Return a string containing the number represented in exponential notation 
	with one digit before the significand's decimal point and fractionDigits digits 
	after the significand's decimal point. 
 */

slim_int
js_double_toexponential(slim_double in_dbl, slim_int in_count, slim_char *out_s)
{
	slim_char *s;
	slim_int dec, l, count;
	slim_bool sign;

	SLIM_ASSERT(in_count >= -1);

	s = out_s;
	if (in_dbl < 0) {
		*s++ = SLIM_C('-');
		in_dbl = -in_dbl;
	}
	count = (in_count != -1) ? in_count : JS_DBL_DIG;
	l = js_util_ecvt(in_dbl, 10, count + 1, &dec, &sign, s);
	SLIM_ASSERT(l > 0);
	if (*s == SLIM_C('0'))
		dec = 0;	/* in_dbl is 0.0 */
	else
		dec--;
	if (in_count == -1) {
		s++; l--;
		slim_ss_chopchar(&s, &l, SLIM_C('0'));
		s--; l++;
	}
	if (l > 1) {
		slim_memmove(s + 2, s + 1, l - 1);
		s[1] = SLIM_C('.');
		l++;
	}
	s += l;
	*s++ = SLIM_C('e');
	if (dec >= 0)
		*s++ = SLIM_C('+');
	s += slim_format_int(s, dec);
	*s = 0;
	return s - out_s;
}

/*
Description in ecma3a.

15.7.4.7 Number.prototype.toPrecision (precision)
Return a string containing the number represented either in exponential notation 
with one digit before the significand's decimal point and precision-1 digits 
after the significand's decimal point or in fixed notation with precision significant digits. If precision is undefined, call ToString (section 9.8.1) instead. Specifically, perform the following steps:	
*/

slim_int
js_double_toprecision(slim_double in_dbl, slim_int in_pre, slim_char *out_s)
{
	slim_char *s;
	slim_int l, dec, e, zeros;
	slim_bool sign;

	s = out_s;
	if (in_dbl < 0) {
		*s++ = SLIM_C('-');
		in_dbl = -in_dbl;
	}
	l = js_util_ecvt(in_dbl, 10, in_pre, &dec, &sign, s);
	SLIM_ASSERT(l > 0);
	if (*s == SLIM_C('0'))
		dec = 1;
	e = dec - 1;
	if (e < -6 || e >= in_pre) {
		/* d.dddde+d */
		if (l > 1) {
			slim_memmove(s + 2, s + 1, l - 1);
			s[1] = SLIM_C('.');
			l++;
		}
		s += l;
		*s++ = SLIM_C('e');
		if (e >= 0)
			*s++ = SLIM_C('+');
		s += slim_format_int(s, e);
		*s = 0;
		return s - out_s;
	} else if (e == in_pre - 1) {
		/* ddddd */
		s += l;
		*s = 0;
		return s - out_s;
	} else if (e >= 0) {
		/*
			d.dddd (e == 0)
			dddd.d (e == in_pre - 2)
		 */
		slim_memmove(s + dec + 1, s + dec, l - dec);
		s[dec] = SLIM_C('.');
		s += l + 1;
		*s = 0;
		return s - out_s;
	} else {
		SLIM_ASSERT(e >= -6 && e < 0);
		/* 0.00ddddd */
		zeros = -dec;
		slim_memmove(s + zeros + 2, s, l);
		*s++ = SLIM_C('0');
		*s++ = SLIM_C('.');
		for(; zeros > 0; zeros--) {
			*s++ = SLIM_C('0');
		}
		s += l;
		*s = 0;
		return s - out_s;
	}
}

static slim_bool
js_util_is_none_escape(slim_int in_c)
{
	return slim_isalnum(in_c) || slim_memchr(SLIM_T("@*_+-./"), in_c, 7);
}

TJSString
js_util_escape(slim_char *in_s, slim_int in_l, slim_int in_charset,
			   TI18NConverterClass *in_conv_class)
{
	slim_char *s, ucs2[4];
	slim_int len, char_len, ucs2_len, i;
	slim_split_ss ss;
	TJSString escaped;
	TJSStringFormatCookie cookie;

	s = in_s;
	len = in_l;
	escaped = JSString_NewSS(slim_nil, 0);
	if (!escaped)
		return slim_nil;
	TJSString_StartFormat(escaped, &cookie);

	while(len > 0) {
		char_len = CharSet_CheckMultiByte(s, len, in_charset);
		if (char_len <= 0)
			char_len = 1;
		if (char_len == 1 && js_util_is_none_escape(*s)) {
			if (!TJSString_FormatChar(escaped, &cookie, *s))
				goto mem_err;
		} else {
			SLIM_SPLIT_SS_SET(ss, s, char_len);
			ucs2_len = CharSet_Convert(ucs2, &ss, SLIM_CHARSET_UCS_2BE, in_charset);
			if (ucs2_len == 2 && ucs2[0] == 0) {
				if (!TJSString_FormatChar(escaped, &cookie, SLIM_C('%')))
					goto mem_err;
				if (!TJSString_FormatEscape(escaped, &cookie, ucs2[1]))
					goto mem_err;
			} else {
				for(i = 0; i < ucs2_len; i += 2) {
					if (!TJSString_FormatSS(escaped, &cookie, SLIM_T("%u"), 2))
						goto mem_err;
					if (!TJSString_FormatEscape(escaped, &cookie, ucs2[i]))
						goto mem_err;
					if (!TJSString_FormatEscape(escaped, &cookie, ucs2[i + 1]))
						goto mem_err;
				}
			}
		}
		SLIM_SS_FORWARD(s, len, char_len);
	} /* end while */
	TJSString_EndFormat(escaped, &cookie);
	return escaped;

mem_err:
	TJSString_EndFormat(escaped, &cookie);
	TJSString_Delete(escaped);
	return slim_nil;
}

TJSString
js_util_unescape(slim_char *in_s, slim_int in_l, slim_int in_arch_charset,
				 slim_int in_org_charset, TI18NConverterClass *in_conv_class)
{
	slim_split_ss ss;
	TJSString ts;
	TJSStringFormatCookie cookie;
	slim_char *s, ucs2_buf[2], dest_buf[16];
	slim_int len, bytes, dest_len;

	s = in_s;
	len = in_l;
	ts = JSString_NewSS(slim_nil, 0);
	if (!ts)
		return slim_nil;
	TJSString_StartFormat(ts, &cookie);

	while(len > 0) {
		bytes = CharSet_CheckMultiByte(s, len, in_arch_charset);
		SLIM_ASSERT(bytes != 0);
		if (bytes == 0)
			break;
		if (bytes < 0)
			bytes = 1;
		if (bytes != 1 || s[0] != SLIM_C('%')) {
			if (!TJSString_FormatSS(ts, &cookie, s, bytes))
				goto mem_err;
			SLIM_SS_FORWARD(s, len, bytes);
		} else {
			SLIM_SS_FORWARD(s, len, 1);
			if (len >= 5 && s[0] == SLIM_C('u') && slim_isxdigit(s[1]) && slim_isxdigit(s[2])
				&& slim_isxdigit(s[3]) && slim_isxdigit(s[4])) {
				ucs2_buf[0] = (slim_char)((slim_ctoi(s[1]) << 4) + slim_ctoi(s[2]));
				ucs2_buf[1] = (slim_char)((slim_ctoi(s[3]) << 4) + slim_ctoi(s[4]));
				SLIM_SPLIT_SS_SET(ss, ucs2_buf, 2);
				dest_len = CharSet_Convert(dest_buf, &ss, in_arch_charset, SLIM_CHARSET_UCS_2BE);
				if (!TJSString_FormatSS(ts, &cookie, dest_buf, dest_len))
					goto mem_err;
				SLIM_SS_FORWARD(s, len, 5);
			} else if (len >= 2 && slim_isxdigit(s[0]) && slim_isxdigit(s[1])) {
				ucs2_buf[0] = 0;
				ucs2_buf[1] = (slim_char)((slim_ctoi(s[0]) << 4) + slim_ctoi(s[1]));
				SLIM_SPLIT_SS_SET(ss, ucs2_buf, 2);
				dest_len = CharSet_Convert(dest_buf, &ss, in_arch_charset, SLIM_CHARSET_UCS_2BE);
				if (!TJSString_FormatSS(ts, &cookie, dest_buf, dest_len))
					goto mem_err;
				SLIM_SS_FORWARD(s, len, 2);
			} else {
				if (!TJSString_FormatChar(ts, &cookie, SLIM_C('%')))
					goto mem_err;
			}
		}
	}
	TJSString_EndFormat(ts, &cookie);
	return ts;

mem_err:
	TJSString_EndFormat(ts, &cookie);
	TJSString_Delete(ts);
	return slim_nil;
}

/*
	hex hex [ % hex hex % hex hex % hex hex ]
	return value < 0 => an error occured. 
*/

static slim_int
js_util_parse_utf8(slim_char *in_s, slim_int in_l, slim_char **out_s, slim_int *out_l,
				   slim_char *out_utf8)
{
	slim_int n, l, code;
	slim_char c0, c1;

	if (in_l < 2)
		return -1;
	c0 = in_s[0]; c1 = in_s[1];
	if (!slim_isxdigit(c0) || !slim_isxdigit(c1))
		return -1;
	code = ((slim_ctoi(c0) << 4) + slim_ctoi(c1));
	if ((code & 0x80) == 0) {
		n = 0;
	} else if ((code & 0x40) == 0) {
		n = 1;
	} else if ((code & 0x20) == 0) {
		n = 2;
	} else if ((code & 0x10) == 0) {
		n = 3;
	} else if ((code & 0x08) == 0) {
		n = 4;
	} else {
		n = 5;
	}
	if (n == 1 || n > 4)
		return -1;

	l = 0;
	out_utf8[l++] = (slim_char)code;

	SLIM_SS_FORWARD(in_s, in_l, 2);

	while(l < n) {
		if (in_l < 3)
			return -1;
		if (in_s[0] != SLIM_C('%'))
			return -1;
		if (!slim_isxdigit(in_s[1]) || !slim_isxdigit(in_s[2]))
			return -1;
		code = (slim_ctoi(in_s[1]) << 4) + slim_ctoi(in_s[2]);
		if ((code & 0xc0) != 0x80)
			return -1;
		out_utf8[l++] = (slim_char)code;
		SLIM_SS_FORWARD(in_s, in_l, 3);
	}
	if (out_s)
		*out_s = in_s;
	if (out_l)
		*out_l = in_l;
	return l;
}

static slim_int
js_util_to_utf8(slim_char *in_s, slim_int in_l, slim_int in_charset,
				TI18NConverterClass *in_conv_class, slim_char *out_utf8)
{
	slim_split_ss ss;

	SLIM_SPLIT_SS_SET(ss, in_s, in_l);
	return CharSet_Convert(out_utf8, &ss, SLIM_CHARSET_UTF_8, in_charset);
}

slim_int
js_util_encodeuri(slim_char *in_s, slim_int in_l, slim_int in_charset, TI18NConverterClass *in_conv_class,
	slim_ctype_proc in_none_escape_proc, TJSString *out_encoded)
{
	slim_char *s, utf8[16];
	slim_int len, char_len, utf8_len, err, i;
	TJSString encoded;
	TJSStringFormatCookie cookie;

	*out_encoded = slim_nil;
	encoded = JSString_NewSS(slim_nil, 0);
	if (!encoded)
		return SLIM_E_NOMEM;
	TJSString_StartFormat(encoded, &cookie);

	s = in_s;
	len = in_l;

	while(len > 0) {
		char_len = CharSet_CheckMultiByte(s, len, in_charset);
		if (char_len <= 0) {
			err = SLIM_E_INVAL;
			goto error_exit;
		} else if (char_len == 1 && ((*in_none_escape_proc)(*s))) {
			if (!TJSString_FormatChar(encoded, &cookie, *s)) {
				err = SLIM_E_NOMEM;
				goto error_exit;
			}
		} else {
			utf8_len = js_util_to_utf8(s, char_len, in_charset, in_conv_class, utf8);
			if (utf8_len <= 0) {
				err = SLIM_E_INVAL;
				goto error_exit;
			}
			for(i = 0; i < utf8_len; i++) {
				if (!TJSString_FormatChar(encoded, &cookie, SLIM_C('%'))) {
					err = SLIM_E_NOMEM;
					goto error_exit;
				}
				if (!TJSString_FormatEscape(encoded, &cookie, utf8[i])) {
					err = SLIM_E_NOMEM;
					goto error_exit;
				}
			}
		}
		SLIM_SS_FORWARD(s, len, char_len);
	} /* end while */
	TJSString_EndFormat(encoded, &cookie);
	*out_encoded = encoded;
	return SLIM_E_OK;

error_exit:
	TJSString_EndFormat(encoded, &cookie);
	TJSString_Delete(encoded);
	return err;
}

static slim_int
js_util_from_utf8(slim_char *in_utf8, slim_int in_l, slim_int in_charset,
				  TI18NConverterClass *in_conv_class, slim_char *out_buf)
{
	slim_split_ss ss;
	slim_int len;

	SLIM_SPLIT_SS_SET(ss, in_utf8, in_l);
	len = CharSet_Convert(out_buf, &ss, in_charset, SLIM_CHARSET_UTF_8);
	if (len <= 0) {
		*out_buf = SLIM_C('?'); len = 1;
	}
	return len;
}

/* Decode (ECMA3 15.1.3) */

slim_int
js_util_decodeuri(slim_char *in_s, slim_int in_l, slim_int in_charset, TI18NConverterClass *in_conv_class,
	slim_bool (*in_is_reserved_proc)(slim_int in_c), TJSString *out_decoded)
{
	slim_split_ss ss[2];
	TJSString decoded;
	TJSStringFormatCookie cookie;
	slim_int err;
	slim_char utf8[4], buf[4], *end_s;
	slim_int utf8_l, buf_l, end_l;

	*out_decoded = slim_nil;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_l);
	decoded = JSString_NewSS(slim_nil, 0);
	if (!decoded)
		return SLIM_E_NOMEM;
	TJSString_StartFormat(decoded, &cookie);

	while(slim_splboth_char(ss, SLIM_C('%'))) {
		if (!TJSString_FormatSS(decoded, &cookie, ss[1].s, ss[1].len)) {
			err = SLIM_E_NOMEM;
			goto decode_err;
		}
		utf8_l = js_util_parse_utf8(ss[0].s, ss[0].len, &end_s, &end_l, utf8);
		if (utf8_l <= 0) {
			err = SLIM_E_INVAL;
			goto decode_err;
		}
		buf_l = js_util_from_utf8(utf8, utf8_l, in_charset, in_conv_class, buf);
		if (buf_l <= 0) {
			err = SLIM_E_INVAL;
			goto decode_err;
		}
		if (buf_l == 1 && in_is_reserved_proc(buf[0])) {
			if (!TJSString_FormatChar(decoded, &cookie, SLIM_C('%')) ||
				!TJSString_FormatSS(decoded, &cookie, ss[0].s, end_s - ss[0].s)) {
				err = SLIM_E_NOMEM;
				goto decode_err;
			}
		} else {
			if (!TJSString_FormatSS(decoded, &cookie, buf, buf_l)) {
				err = SLIM_E_NOMEM;
				goto decode_err;
			}
		}
		SLIM_SPLIT_SS_SET(ss[0], end_s, end_l);
	}
	if (!TJSString_FormatSS(decoded, &cookie, ss[1].s, ss[1].len)) {
		err = SLIM_E_NOMEM;
		goto decode_err;
	}
	TJSString_EndFormat(decoded, &cookie);
	*out_decoded = decoded;
	return SLIM_E_OK;

decode_err:
	TJSString_EndFormat(decoded, &cookie);
	TJSString_Delete(decoded);
	return err;
}

/*
	%d	slim_int
	%s	slim_char *
	%F	TFixedString
*/

slim_int
js_util_format(slim_char *out_s, slim_int out_l, slim_char *in_format,
			   slim_opaque in_arg)
{
	slim_int rest, n, arg_i, arg_l;

	if (out_s) {
		rest = out_l;
	} else {
		rest = 0;
	}
	arg_i = 0;
	arg_l = 1;
	while(!out_s || rest > 0) {
		switch(*in_format) {
		case SLIM_C('\0'):
			goto exit;
		default:
			if (out_s)
				*out_s++ = *in_format;
			in_format++;
			rest--;
			break;
		case SLIM_C('%'):
			in_format++;
			if (arg_i >= arg_l)
				goto exit;
			switch(*in_format++){
			case SLIM_C('\0'):
				goto exit;
			case SLIM_C('%'):
				if (out_s)
					*out_s++ = SLIM_C('%');
				rest--;
				break;
			case SLIM_C('d'):
				n = slim_format_int(slim_nil, (slim_int)(in_arg));
				if (out_s) {
					if (rest < n)
						goto exit;
					n = slim_format_int(out_s, (slim_int)(in_arg));
					out_s += n;
				}
				rest -= n;
				arg_i++;
				break;
			case SLIM_C('s'):
				n = slim_format_cs(slim_nil, (slim_char*)(in_arg));
				if (out_s) {
					if (rest < n)
						goto exit;
					n = slim_format_cs(out_s, (slim_char*)(in_arg));
					out_s += n;
				}
				rest -= n;
				arg_i++;
				break;
			case SLIM_C('F'):
				if (in_arg) {
					n = slim_format_fs(slim_nil, (TFixedString)(in_arg));
					if (out_s) {
						if (rest < n)
							goto exit;
						n = slim_format_fs(out_s, (TFixedString)(in_arg));
						out_s += n;
					}
				} else {
					n = 0;
				}
				rest -= n;
				arg_i++;
				break;
			}
			break;
		}
	}
exit:
	if (!out_s)
		return -rest;
	else if (rest > 0) {
		*out_s = 0;
		return out_l - rest;
	} else {
		return 0;
	}
}

void
slim_jsutil_offlen_union(slim_offlen *in_offlen1, slim_offlen *in_offlen2,
						 slim_offlen *out_offlen)
{
	slim_int head, tail;
	if (in_offlen1->len == 0) {
		*out_offlen = *in_offlen2;
	} else if (in_offlen2->len == 0) {
		*out_offlen = *in_offlen2;
	} else {
		head = SLIM_MIN(in_offlen1->off, in_offlen2->off);
		tail = SLIM_MAX(in_offlen1->off + in_offlen1->len,
			in_offlen2->off + in_offlen2->len);
		out_offlen->off = head;
		out_offlen->len = tail - head;
	}
}
#endif /* end !SLIM_CONFIG_LOOM */
