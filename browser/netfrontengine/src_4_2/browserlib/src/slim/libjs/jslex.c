/*
	jslex.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* lex */

#define JSLEX_MAX_CHARCODE	(0x7f)
#define JSLEX_KEYWORD_BUFSIZE	32

#define JSLEX_ISCOMMENT(i) (cSlim_JSOPRTR_Precedence[i][2] & JS_RTYPE_COMMENT)
#define JSLex_IsAscii(c) (((c) & ~JSLEX_MAX_CHARCODE) == 0)
#define JSLex_IsIDPart(c) (!JSLex_IsAscii(c) || (cSlim_JSLex_ChartypeTable[c] & JS_CHARTYPE_IDPART))
#define JSLex_IsODigit(c) (JSLex_IsAscii(c) && cSlim_JSLex_ChartypeTable[c] & JS_CHARTYPE_ODIGIT)

#define JSLex_RSRV_Hash(s, l) (((s)[0] + (s)[(l) - 1] * 11 + (l) * 3) & 0x7f)

#define JS_CHAR_BS			8
#define JS_CHAR_HT			9
#define JS_CHAR_LF			10
#define JS_CHAR_VT			11
#define JS_CHAR_FF			12
#define JS_CHAR_CR			13
#define JS_CHAR_DQUOTE		(SLIM_C('\"'))
#define JS_CHAR_SQUOTE		(SLIM_C('\''))

/* Character types for lexing */

#define JS_CHARTYPE_NONE	0
#define JS_CHARTYPE_WHITE	0x01
#define JS_CHARTYPE_SPACE	JS_CHARTYPE_WHITE
#define JS_CHARTYPE_EOL		0x02
#define JS_CHARTYPE_IDSTART	0x04
#define JS_CHARTYPE_ODIGIT	0x08
#define JS_CHARTYPE_DIGIT	0x10
#define JS_CHARTYPE_PUNCT	0x20
#define JS_CHARTYPE_DOT		0x40
#define JS_CHARTYPE_QUOTE	0x80
#define JS_CHARTYPE_IDPART (JS_CHARTYPE_IDSTART | JS_CHARTYPE_ODIGIT | JS_CHARTYPE_DIGIT)

/* The structure for lex */

/* variable */

SLIM_PRIVATE SLIM_ROM slim_char cSlim_JSOPRTR_Buffer[JSLEX_MAX_CHARCODE + 2] = 
{
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, 
	0, /* 21: ! */ 
	3, 
	3, 
	3, 
	3, /* 25: % */ 
	5, /* 26: & */ 
	8, 
	8, /* 28: ( */ 
	9, /* 29: ) */ 
	10, /* 2a: * */ 
	12, /* 2b: + */ 
	15, /* 2c: , */ 
	16, /* 2d: - */ 
	19, /* 2e: . */ 
	20, /* 2f: / */ 
	24, 
	24, 
	24, 
	24, 
	24, 
	24, 
	24, 
	24, 
	24, 
	24, 
	24, /* 3a: : */ 
	25, /* 3b: ; */ 
	26, /* 3c: < */ 
	31, /* 3d: = */ 
	34, /* 3e: > */ 
	40, /* 3f: ? */ 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, 
	41, /* 5b: [ */ 
	42, 
	42, /* 5d: ] */ 
	43, /* 5e: ^ */ 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, 
	45, /* 7b: { */ 
	46, /* 7c: | */ 
	49, /* 7d: } */ 
	50, /* 7e: ~ */ 
	51, 
	51
};

SLIM_PRIVATE SLIM_ROM slim_tiny cSlim_JSRSRV_HashTable[128] =
{
-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,0,-1,-1,-1,-1,-1,
-1,-1,-1,-1,15,-1,-1,-1,
-1,-1,-1,-1,-1,-1,16,-1,
20,-1,-1,-1,-1,-1,-1,-1,
-1,13,-1,-1,-1,-1,9,6,
22,-1,-1,-1,-1,-1,-1,-1,
11,-1,-1,-1,-1,-1,17,-1,
-1,-1,-1,-1,-1,-1,1,-1,
7,-1,-1,-1,8,5,26,-1,
-1,12,3,-1,-1,10,-1,21,
-1,-1,-1,-1,24,27,-1,-1,
-1,-1,-1,-1,-1,25,-1,-1,
23,14,2,-1,-1,-1,-1,-1,
-1,19,-1,-1,-1,4,-1,-1,
-1,-1,-1,28,-1,18,-1,-1
};

/* Character types for lexing */

SLIM_ROM slim_char cSlim_JSLex_ChartypeTable[128] = {
	/* 0x00 */
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_SPACE,	JS_CHARTYPE_EOL,	JS_CHARTYPE_SPACE,
	JS_CHARTYPE_SPACE,	JS_CHARTYPE_EOL,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	/* 0x10 */
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,	JS_CHARTYPE_WHITE,
	/* 0x20 */
	JS_CHARTYPE_SPACE,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_QUOTE,	JS_CHARTYPE_NONE,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_QUOTE,
	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,
	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_DOT,	JS_CHARTYPE_PUNCT,
	/* 0x30 */
	JS_CHARTYPE_ODIGIT,	JS_CHARTYPE_ODIGIT,	JS_CHARTYPE_ODIGIT,	JS_CHARTYPE_ODIGIT,
	JS_CHARTYPE_ODIGIT,	JS_CHARTYPE_ODIGIT,	JS_CHARTYPE_ODIGIT,	JS_CHARTYPE_ODIGIT,
	JS_CHARTYPE_DIGIT,	JS_CHARTYPE_DIGIT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,
	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,
	/* 0x40 */
	JS_CHARTYPE_NONE,	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	/* 0x50 */
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_PUNCT,
	JS_CHARTYPE_NONE,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_IDSTART,
	/* 0x60 */
	JS_CHARTYPE_NONE,	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	/* 0x70 */
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,
	JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_IDSTART,JS_CHARTYPE_PUNCT,
	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_PUNCT,	JS_CHARTYPE_NONE
};

/* lex */

#define TJSLex_GetError(self) (TJSThread_CType((self)->fLexArray->fThread))

static js_ctype
TJSLex_SetSyntaxError(TJSLex *self)
{
	SLIM_JS_DP(self->fClass, ("jslex.c: syntax error, code = %.*s", SLIM_MIN(self->fLen, 60), self->fStr));
	TJSLexArray_SetSyntaxError(self->fLexArray);
	return JS_C_USERERROR;
}

static js_ctype
TJSLex_SetMemoryError(TJSLex *self)
{
	SLIM_JS_DP(self->fClass, ("jslex.c: memory error"));
	TJSLexArray_SetMemoryError(self->fLexArray);
	return JS_C_MEMORYERROR;
}

/*
	escape
	u xxxx
 */

static slim_int
JSLex_Escape(slim_char **inout_str, slim_int *inout_len, slim_int in_charset,
			 TI18NConverterClass *in_conv_class, slim_char *out_char)
{
	slim_int len, char_len;
	slim_char *str, ucs2[2];
	slim_split_ss ss;

	str = *inout_str;
	len = *inout_len;

	if (len < 5 || *str != SLIM_C('u'))
		return -1;

	if (!slim_isxdigit(str[1]) || !slim_isxdigit(str[2]) || !slim_isxdigit(str[3]) ||
		!slim_isxdigit(str[4]))
		return -1;

	ucs2[0] = (slim_char)((slim_ctoi(str[1]) << 4) + slim_ctoi(str[2]));
	ucs2[1] = (slim_char)((slim_ctoi(str[3]) << 4) + slim_ctoi(str[4]));
	SLIM_SPLIT_SS_SET(ss, ucs2, 2);
	char_len = CharSet_Convert(out_char, &ss, in_charset, SLIM_CHARSET_UCS_2BE);
	SLIM_SS_FORWARD(str, len, 5);
	*inout_str = str;
	*inout_len = len;
	return char_len;
}

/* String Literal, Escape sequence */
/*	' " \ b f n r t v 
	x d d
	u d d d d
	octal
	others
	LineTerm or End of String -> error. 
*/

static slim_int
JSLex_StringEscape(slim_char **in_str, slim_int *in_len, slim_int in_charset,
				   TI18NConverterClass *in_conv_class, slim_char *out_char)
{
	
	slim_char *str, ucs2[2];
	slim_int len, c, n, i, char_len;
	slim_split_ss ss;

	if (*in_len <= 0)
		return -1;

	c = **in_str;
	SLIM_SS_INC(*in_str, *in_len);

	switch(c) {
	case SLIM_C('b'):
		*out_char = JS_CHAR_BS; return 1;
	case SLIM_C('t'):
		*out_char = JS_CHAR_HT; return 1;
	case SLIM_C('n'):
		*out_char = JS_CHAR_LF; return 1;
	case SLIM_C('v'):
		*out_char = JS_CHAR_VT; return 1;
	case SLIM_C('f'):
		*out_char = JS_CHAR_FF; return 1;
	case SLIM_C('r'):
		*out_char = JS_CHAR_CR; return 1;
	case JS_CHAR_DQUOTE:
	case JS_CHAR_SQUOTE:
	case SLIM_C('\\'):
	default:
		*out_char = (slim_char)c; return 1;
	case JS_CHAR_CR:
		if (*in_len >= 1 && **in_str == JS_CHAR_LF) {
			SLIM_SS_INC(*in_str, *in_len);
		}
		/* through */
	case JS_CHAR_LF:
		return 0;
	case SLIM_C('x'):
		str = *in_str; len = *in_len;
		if (len < 2 || !slim_isxdigit(str[0]) || !slim_isxdigit(str[1])) {
			*out_char = (slim_char)c; return 1;
		}
		n = (slim_ctoi(str[0]) << 4) + slim_ctoi(str[1]);
		SLIM_SS_FORWARD(*in_str, *in_len, 2);
		break;
	case SLIM_C('u'):
		str = *in_str; len = *in_len;
		if (len < 4 || !slim_isxdigit(str[0]) || !slim_isxdigit(str[1])
			|| !slim_isxdigit(str[2]) || !slim_isxdigit(str[3])) {
			*out_char = (slim_char)c; return 1;
		}
		n = (slim_ctoi(str[0]) << 12) + (slim_ctoi(str[1]) << 8)
			+ (slim_ctoi(str[2]) << 4) + slim_ctoi(str[3]);
		SLIM_SS_FORWARD(*in_str, *in_len, 4);
		break;
	case SLIM_C('0'): case SLIM_C('1'): case SLIM_C('2'): case SLIM_C('3'):
	case SLIM_C('4'): case SLIM_C('5'): case SLIM_C('6'): case SLIM_C('7'):
		str = *in_str;
		len = *in_len;
		/* Oct */
		n = c - SLIM_C('0');
		for(i = 0; i < 2; i++) {
			if (len <= 0 || n >= 32)
				break;
			c = *str;
			if (!JSLex_IsODigit(c))
				break;
			n = n * 8 + c - SLIM_C('0');
			SLIM_SS_INC(str, len);
		}
		*in_str = str;
		*in_len = len;
		break;
	}

	ucs2[0] = (slim_char)(n >> 8);
	ucs2[1] = (slim_char)(n & 0xff);
	SLIM_SPLIT_SS_SET(ss, ucs2, 2);
	char_len = CharSet_Convert(out_char, &ss, in_charset, SLIM_CHARSET_UCS_2BE);
	if (char_len <= 0) {
		if (js_i18n_ucs2_isZs(n)) {
			*out_char = SLIM_C(' ');
			return 1;
		} else {
			*out_char = SLIM_C('?');
			return 1;
		}
	}
	return char_len;
}

/* read one character in js code. */

static slim_int
TJSLex_Readc(TJSLex *self)
{
	slim_char *str;
	slim_int len, i;

	str = self->fStr;
	len = self->fLen;

	if (len <= 0)
		return -1;

	if (self->fCharLen > 0)
		return self->fCharLen;

	if (*str != SLIM_C('\\')) {
		self->fCharLen = slim_i18n_fastcharlen(str, len, &self->fCharLenInfo);
		self->fRawCharLen = self->fCharLen;
		if (self->fCharLen <= 0)
			return -1;
		for(i = 0; i < self->fCharLen; i++)
			self->fChar[i] = str[i];
		return self->fCharLen;
	} else {
		SLIM_SS_INC(str, len);
		self->fCharLen = JSLex_Escape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, &self->fChar[0]);
		self->fRawCharLen = str - self->fStr;
		if (self->fCharLen == -1)
			TJSLex_SetSyntaxError(self);
		return self->fCharLen;
	}
}

#define JSLEX_INC(lex) (SLIM_SS_FORWARD((lex).fStr, (lex).fLen, (lex).fRawCharLen), (lex).fCharLen = (lex).fRawCharLen = 0)

static js_ctype
TJSLex_StringLiteral(TJSLex *self)
{
	TJSString buf;
	TJSStringFormatCookie fmt;
	slim_char *str, char_buf[16];
	slim_int len, c, char_len;
	TJSToken v;
	slim_char *start;
	TI18NCharLenInfo *info;
	slim_int flag0, flag1;
	slim_bool fin;

	JSLEX_INC(*self);

	if (self->fLen <= 0)
		return TJSLex_GetError(self);
	buf = JSString_NewSS(slim_nil, 0);
	if (!buf)
		return TJSLex_SetMemoryError(self);
	TJSString_StartFormat(buf, &fmt);

	str = self->fStr;
	len = self->fLen;
	start = str;

	info = &self->fCharLenInfo;
	switch (info->fCheckType) {
	case SLIM_I18NCHARLEN_TYPE_IGNOREALL:
	case SLIM_I18NCHARLEN_TYPE_ASCII:
		while(len > 0) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}
			SLIM_SS_FORWARD(str, len, 1 /*char_len*/);
		}
		break;
	case SLIM_I18NCHARLEN_TYPE_CTYPES:
		flag0 = info->fCTypeFlags[0]; flag1 = info->fCTypeFlags[1];
		fin = slim_false;
		while (len > 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if (slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
					start = str;
					break;
				}

				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}

			if (/*len >= 2 &&*/ slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
				SLIM_SS_FORWARD(str, len, 2);
			} else {
				SLIM_SS_FORWARD(str, len, 1);
			}
		}
		if (!fin && len == 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);

				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				/*continue;*/
			}
			SLIM_SS_FORWARD(str, len, 1);
		}
		break;
	case SLIM_I18NCHARLEN_TYPE_ASCII_AND_CTYPES:
		flag0 = info->fCTypeFlags[0]; flag1 = info->fCTypeFlags[1];
		fin = slim_false;
		while(len > 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if (str[0] & 0x80) {
					if (slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
						start = str;
						break;
					}
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}

			if (str[0] & 0x80) {
				if (slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
					SLIM_SS_FORWARD(str, len, 2);
				} else {
					SLIM_SS_FORWARD(str, len, 1);
				}
			} else {
				SLIM_SS_FORWARD(str, len, 1);
			}
		}
		if (!fin && len == 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				/*continue;*/
			}
			SLIM_SS_FORWARD(str, len, 1);
		}
		break;
	case SLIM_I18NCHARLEN_TYPE_PROC:
		while(len > 0) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
				if (char_len != 1) {
					start = str;
					break;
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}

			char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
			if (char_len == 0) {
				char_len = 1;
			} else if (char_len < 0) {
				char_len = SLIM_ABS(char_len);
			}
			SLIM_SS_FORWARD(str, len, char_len);
		}
		break;
	case SLIM_I18NCHARLEN_TYPE_ASCII_AND_PROC:
		while(len > 0) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if (str[0] & 0x80) {
					if ((*info->fCheckCharProc)(str, len, &info->fCharType) != 1) {
						start = str;
						break;
					}
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}

			if (str[0] & 0x80) {
				char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
				if (char_len == 0) {
					char_len = 1;
				} else if (char_len < 0) {
					char_len = SLIM_ABS(char_len);
				}
				SLIM_SS_FORWARD(str, len, char_len);
			} else {
				SLIM_SS_FORWARD(str, len, 1);
			}
		}
		break;
	case SLIM_I18NCHARLEN_TYPE_CTYPES_AND_PROC:
		flag0 = info->fCTypeFlags[0]; flag1 = info->fCTypeFlags[1];
		fin = slim_false;
		while(len > 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if (/*len >= 2 &&*/ slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
					start = str;
					break;
				}
				if ((*info->fCheckCharProc)(str, len, &info->fCharType) != 1) {
					start = str;
					break;
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}

			if (/*len >= 2 &&*/ slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
				SLIM_SS_FORWARD(str, len, 2);
			} else {
				char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
				if (char_len == 0) {
					char_len = 1;
				} else if (char_len < 0) {
					char_len = SLIM_ABS(char_len);
				}
				SLIM_SS_FORWARD(str, len, char_len);
			}
		}
		if (!fin && len == 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if ((*info->fCheckCharProc)(str, len, &info->fCharType) != 1) {
					start = str;
					break;
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				/*continue;*/
			}

			char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
			if (char_len == 0) {
				char_len = 1;
			} else if (char_len < 0) {
				char_len = SLIM_ABS(char_len);
			}
			SLIM_SS_FORWARD(str, len, char_len);
		}
		break;
	case SLIM_I18NCHARLEN_TYPE_ALL:
		flag0 = info->fCTypeFlags[0]; flag1 = info->fCTypeFlags[1];
		fin = slim_false;
		while(len > 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if (str[0] & 0x80) {
					if (/*len >= 2 &&*/ slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
						start = str;
						break;
					}
					if ((*info->fCheckCharProc)(str, len, &info->fCharType) != 1) {
						start = str;
						break;
					}
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				continue;
			}

			if (str[0] & 0x80) {
				if (/*len >= 2 &&*/ slim_i18n_isctype(str[0], flag0) && slim_i18n_isctype(str[1], flag1)) {
					SLIM_SS_FORWARD(str, len, 2);
				} else {
					char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
					if (char_len == 0) {
						char_len = 1;
					} else if (char_len < 0) {
						char_len = SLIM_ABS(char_len);
					}
					SLIM_SS_FORWARD(str, len, char_len);
				}
			} else {
				SLIM_SS_FORWARD(str, len, 1);
			}
		}
		if (!fin && len == 1) {
			c = *str;
			switch(c) {
			case SLIM_C('\"'):
			case SLIM_C('\''):
				if (c != self->fQuote)
					break;
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				SLIM_SS_INC(str, len);
				TJSString_EndFormat(buf, &fmt);
				/* Quotation */
				TJSValue_SetJS(&v, buf);
				TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
				if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral2;
				}

				self->fStr = str;
				self->fLen = len;
				self->fCharLen = 0;
				return JS_C_NORMAL;
			case JS_CHAR_LF:
			case JS_CHAR_CR:
				TJSLex_SetSyntaxError(self);
				goto exit_stringliteral;
			case SLIM_C('\\'):
				/* format */
				if (start < str) {
					if (!TJSString_FormatSS(buf, &fmt, start, str - start)) {
						TJSLex_SetMemoryError(self);
						goto exit_stringliteral;
					}
				}
				/* Escape sequence */
				SLIM_SS_INC(str, len);
				if (str[0] & 0x80) {
					if ((*info->fCheckCharProc)(str, len, &info->fCharType) != 1) {
						start = str;
						break;
					}
				}
				char_len = JSLex_StringEscape(&str, &len, self->fCharSet, self->fClass->fI18NConverterClass, char_buf);
				if (char_len < 0) {
					TJSLex_SetSyntaxError(self);
					goto exit_stringliteral;
				}
				if (!TJSString_FormatSS(buf, &fmt, char_buf, char_len)) {
					TJSLex_SetMemoryError(self);
					goto exit_stringliteral;
				}
				start = str;
				/*continue;*/
			}

			if (str[0] & 0x80) {
				char_len = (*info->fCheckCharProc)(str, len, &info->fCharType);
				if (char_len == 0) {
					char_len = 1;
				} else if (char_len < 0) {
					char_len = SLIM_ABS(char_len);
				}
				SLIM_SS_FORWARD(str, len, char_len);
			} else {
				SLIM_SS_FORWARD(str, len, 1);
			}
		}
		break;
	}

	/* An error occured. */
exit_stringliteral:
	TJSString_EndFormat(buf, &fmt);
exit_stringliteral2:
	TJSString_Delete(buf);
	self->fStr = str;
	self->fLen = len;
	self->fCharLen = 0;
	return TJSLex_GetError(self);
}

static js_ctype
TJSLex_NumericLiteral(TJSLex *self)
{
	slim_int c, len;
	TJSToken v;
	slim_char *str;
	TJSContext cnt;
	cnt = TJSThread_Context(self->fLexArray->fThread);

	c = *(self->fStr);
	if (!slim_isdigit(c) && c != SLIM_C('.'))
		return TJSLex_SetSyntaxError(self);

	SLIM_ASSERT(self->fRawCharLen == 1); /* Ugh!: ??? */

	c = self->fChar[0];
	if (c == SLIM_C('0') && (self->fLen == 1 || JSLex_IsODigit(self->fStr[1]))) {
		js_util_parseint(self->fStr, self->fLen, 8, cnt, &str, &len, TJSToken_Value(&v));
	} else {
		js_util_tonumber(self->fStr, self->fLen, cnt, &str, &len, TJSToken_Value(&v));
		if (self->fStr == str) {
#ifdef JS_CONFIG_NETSCAPE
			if (slim_ss_iprefix_cs(self->fStr, self->fLen, SLIM_T("0x"))) {
				TJSValue_SetInt(&v, 0);
				str = self->fStr + 2;
				len = self->fLen - 2;
			} else {
				return TJSLex_SetSyntaxError(self);
			}
#else
			return TJSLex_SetSyntaxError(self);
#endif
		}
	}
	SLIM_ASSERT(self->fStr <= str && str <= self->fStr + self->fLen);
	SLIM_ASSERT(len >= 0 && len <= self->fLen);
	TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
	self->fStr = str;
	self->fLen = len;
	self->fCharLen = 0;

	SLIM_ASSERT(!TJSValue_IsNaN(&v));
	if (TJSLexArray_Append(self->fLexArray, &v) == -1)
		return TJSLex_SetMemoryError(self);
	return JS_C_NORMAL;
}

static js_ctype
TJSLex_KeywordX(TJSLex *self)
{
	slim_char *str, *token_s;
	slim_int len, token_len, c, i;
	TJSToken v;

	str = self->fStr;
	len = self->fLen;
	while(len > 0) {
		c = *str;
		if (!JSLex_IsAscii(c) || c == SLIM_C('\\'))
			return JS_C_THROW;
		if (!JSLex_IsIDPart(c))
			break;
		SLIM_SS_INC(str, len);
	}
	token_s = self->fStr;
	token_len = str - token_s;

	i = cSlim_JSRSRV_HashTable[JSLex_RSRV_Hash(token_s, token_len)];
	if (i >= 0 && slim_ss_streq_ss(JSRSRV_GetItemName(i), JSRSRV_GetItemNameLen(i), token_s, token_len)) {
		/* Keyword */
		v.uBase.fType = i + JS_PRMS;
		switch(TJSValue_Type(&v)) {
		case JS_RSRV_UNDEFINED:
			/* undefined is not a reserved word. */
			goto identifier;
		case JS_RSRV_TRUE:
			TJSValue_SetTrue(&v);
			break;
		case JS_RSRV_FALSE:
			TJSValue_SetFalse(&v);
			break;
		case JS_RSRV_NULL:
			TJSValue_SetNull(&v);
			break;
		}
		TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
		if (TJSLexArray_Append(self->fLexArray, &v) == -1)
			return TJSLex_SetMemoryError(self);
		self->fStr = str;
		self->fLen = len;
		self->fCharLen = 0;
		return JS_C_NORMAL;
	}
identifier:
	v.uID.fType = JS_PRM_ID;
	v.uID.fIDFlag = SLIM_FLAG_NONE;
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	v.uID.fID = FixedString_NewSS(token_s, token_len);
	SLIM_FROM_POP();
	if (!v.uID.fID)
		return TJSLex_SetMemoryError(self);
	TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
	if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
		if (v.uID.fID)
			TFixedString_Delete(v.uID.fID);
		return TJSLex_SetMemoryError(self);
	}
	self->fStr = str;
	self->fLen = len;
	self->fCharLen = 0;
	return JS_C_NORMAL;
}

static js_ctype
TJSLex_Keyword(TJSLex *self)
{
	slim_int i, len2, char_len;
	slim_bool b, is_idpart;
	slim_char buf2[JSLEX_KEYWORD_BUFSIZE + 16];
	TJSToken v;
	TJSString ts;
	TJSStringFormatCookie fmt;
	js_ctype err;

	if (self->fRawCharLen == 1) {
		/* the first char is ascii and is not '\' */
		err = TJSLex_KeywordX(self);
		if (err != JS_C_THROW)
			return err;
	}
	len2 = slim_format_ss(buf2, self->fChar, self->fCharLen);
	JSLEX_INC(*self);

	while(self->fLen > 0 && len2 < JSLEX_KEYWORD_BUFSIZE - 1) {
		char_len = TJSLex_Readc(self);
		is_idpart = (char_len == 1 && JSLex_IsIDPart(self->fChar[0])) ||
			(char_len > 1 && CharSet_CheckSpace(self->fChar, char_len, self->fCharSet) <= 0);
		if (!is_idpart)
			break;
		len2 += slim_format_ss(buf2 + len2, self->fChar, self->fCharLen);
		JSLEX_INC(*self);
	}
	i = cSlim_JSRSRV_HashTable[JSLex_RSRV_Hash(buf2, len2)];
	if (i >= 0 && slim_ss_streq_ss(JSRSRV_GetItemName(i), JSRSRV_GetItemNameLen(i), buf2, len2)) {
		/* Keyword */
		v.uBase.fType = i + JS_PRMS;
		switch(TJSValue_Type(&v)) {
		case JS_RSRV_UNDEFINED:
			/* undefined is not a reserved word. */
			goto identifier;
		case JS_RSRV_TRUE:
			TJSValue_SetTrue(&v);
			break;
		case JS_RSRV_FALSE:
			TJSValue_SetFalse(&v);
			break;
		case JS_RSRV_NULL:
			TJSValue_SetNull(&v);
		}
		TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, self->fStr - self->fHead, self->fLine);
		if (TJSLexArray_Append(self->fLexArray, &v) == -1)
			return TJSLex_SetMemoryError(self);
		return JS_C_NORMAL;
	}

	/* Identifier */
identifier:

	v.uID.fType = JS_PRM_ID;
	v.uID.fIDFlag = SLIM_FLAG_NONE;
	v.uID.fID = slim_nil;
	b = slim_true;
	if (len2 < JSLEX_KEYWORD_BUFSIZE - 1) {
		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		v.uID.fID = FixedString_NewSS(buf2, len2);
		SLIM_FROM_POP();
	} else {
		ts = JSString_NewSS(buf2, len2);
		if (!ts) {
			return TJSLex_SetMemoryError(self);
		}
		TJSString_StartFormat(ts, &fmt);

		while(self->fLen > 0 && b) {
			char_len = TJSLex_Readc(self);
			is_idpart = (char_len == 1 && JSLex_IsIDPart(self->fChar[0])) ||
				(char_len > 1 && CharSet_CheckSpace(self->fChar, char_len, self->fCharSet) <= 0);
			if (!is_idpart)
				break;
			b = TJSString_FormatSS(ts, &fmt, self->fChar, self->fCharLen);
			JSLEX_INC(*self);
		}

		TJSString_EndFormat(ts, &fmt);

		if (b) {
			SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
			v.uID.fID = FixedString_NewJS(ts);
			SLIM_FROM_POP();
		}
		TJSString_Delete(ts);
	}

	TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, self->fStr - self->fHead, self->fLine);
	if (!b || !v.uID.fID || TJSLexArray_Append(self->fLexArray, &v) == -1) {
		if (v.uID.fID)
			TFixedString_Delete(v.uID.fID);
		return TJSLex_SetMemoryError(self);
	}

	return TJSLex_GetError(self);
}

static slim_bool
TJSLex_CheckRegExp(TJSLex *self)
{
	slim_int ix, type;
	TJSToken *vp;

	SLIM_ASSERT(TJSLexArray_StartIndex(self->fLexArray) == 0);

#ifdef ASE_SLIM_USE_GOOGLE_MAP_PATCH2
	if (self->fStr[0] == '^') {
		return slim_true;
	}
	if (self->fStr[0] == 'n' 
		&& self->fStr[1] == 'a'
		&& self->fStr[2] == 'm'
		&& self->fStr[3] == 'e'
		&& self->fStr[4] == '=')  {
		return slim_true;
	}
#endif
	for (ix = TJSLexArray_Length(self->fLexArray) - 1; ix >= 0; ix--) {
		vp = TJSLexArray_LocateItem(self->fLexArray, ix);
		if (vp->uBase.fType != JS_PRM_LINETERM)
			goto check_regexp;
		TJSLexArray_UnlocateItem(self->fLexArray, ix);
	}
	return slim_true;
check_regexp:
	type = vp->uBase.fType;
	TJSLexArray_UnlocateItem(self->fLexArray, ix);
	return (type != JS_OPRTR_PREINCREMENT && type != JS_OPRTR_PREDECREMENT &&
		(cSlim_JSOPRTR_Precedence[type][2] & (JS_RTYPE_STATEMENT | JS_RTYPE_NEEDTERM | JS_RTYPE_LEFTPARE))) ||
		type == JS_OPRTR_RIGHTBRACE; /* } */
}

/*
	reg_exp/[img]{1,3}
 */
static js_ctype
TJSLex_RegExp(TJSLex *self)
{
	slim_char *s, *s2;
	slim_int l, l2, err;
	TJSString source;
	TRegExp reg_exp;
	TJSToken tkn;
	TJSObject reg_obj;
	
	/* parse RegExp */
	s = self->fStr;	l = self->fLen;
	reg_exp = RegExp_NewSS(&self->fClass->fRegExpClass, s, l, self->fCharSet, SLIM_C('/'), &s2, &l2, &err);
	if (!reg_exp) {
		return (err == SLIM_REGEXP_ERR_PARSE)
			? TJSLex_SetSyntaxError(self) : TJSLex_SetMemoryError(self);
	}
	/* parse flag */
	TRegExp_SetFlag(&self->fClass->fRegExpClass, reg_exp, RegExp_ParseFlag(s2, l2, &self->fStr, &self->fLen));
	/* new RegExp object */
	source = JSString_NewSS(s, s2 - s - 1);
	if (!source) {
		TRegExp_Delete(&self->fClass->fRegExpClass, reg_exp);
		return TJSLex_SetMemoryError(self);
	}
	reg_obj = JSRegExpObject_New(self->fLexArray->fThread, TJSThread_ContextObject(self->fLexArray->fThread), JS_OBJ_GCLOCK, reg_exp, source);
	TJSString_Delete(source);
	if (reg_obj == js_obj_nil) {
		TRegExp_Delete(&self->fClass->fRegExpClass, reg_exp);
		return TJSLex_SetMemoryError(self);
	}
	TJSValue_SetObj(&tkn, self->fClass, reg_obj);
	TJSToken_SetDebugOfflen(&tkn, self->fHead - self->fScriptStr, self->fStr - self->fHead, self->fLine);
	if (TJSLexArray_Append(self->fLexArray, &tkn) == -1) {
		TJSObject_GCUnlock(self->fClass, reg_obj);
		return TJSLex_SetMemoryError(self);
	}
	self->fCharLen = 0;
	return JS_C_NORMAL;
}

static js_ctype
TJSLex_Punctuator(TJSLex *self)
{
	slim_int i, len, c;
	slim_char *str;
	TJSToken v;
	slim_split_ss ss[2];

	SLIM_ASSERT(self->fCharLen == 1);
	c = self->fChar[0];
	SLIM_ASSERT(JSLex_IsAscii(c));

	JSLEX_INC(*self);

	str = self->fStr;
	len = self->fLen;

	for(i = cSlim_JSOPRTR_Buffer[c + 1] - 1; i >= cSlim_JSOPRTR_Buffer[c]; i--) {
		if (slim_ss_prefix_ss(str, len, JSOPRTR_GetItemName(i) + 1, JSOPRTR_GetItemNameLen(i) - 1))
			break;
	}

	/* Not matched */
	if (i < cSlim_JSOPRTR_Buffer[c])
		return TJSLex_SetSyntaxError(self);
	/* Matched */
	SLIM_SS_FORWARD(str, len, JSOPRTR_GetItemNameLen(i) - 1);

	i += JS_RSRVS;
	if (!JSLEX_ISCOMMENT(i)) {
		if ((i == JS_OPRTR_DIVISION || i == JS_OPRTR_DIVISIONASSIGN) && TJSLex_CheckRegExp(self))
			return TJSLex_RegExp(self);

		v.uIntpair.fType = i;
		v.uIntpair.fInt1 = 0; /* , and ) use this value. */
		v.uIntpair.fInt2 = 0; /* New uses this value. */
		v.uIntpair.fInt3 = 0;
		switch(i) {
		case JS_OPRTR_LEFTOBJECTPARE:
			v.uIntpair.fInt3 = str - self->fScriptStr;
			break;
		case JS_OPRTR_RIGHTBRACE:
			v.uIntpair.fInt3 = self->fHead - self->fScriptStr;
			break;
		}
		TJSToken_SetDebugOfflen(&v, self->fHead - self->fScriptStr, str - self->fHead, self->fLine);
		if (TJSLexArray_Append(self->fLexArray, &v) == -1)
			return TJSLex_SetMemoryError(self);
		self->fStr = str;
		self->fLen = len;
		self->fCharLen = 0;
		return JS_C_NORMAL;
	}

	SLIM_SPLIT_SS_SET(ss[0], str, len);

	if (i == JS_OPRTR_MULTICOMMENT) {
		/* Multi line comment / * */
		slim_splafter_str2(ss, SLIM_T("*/"), 2);
		SLIM_ASSERT(ss[0].len >= 0);
		self->fStr = ss[0].s;
		self->fLen = ss[0].len;
		self->fCharLen = 0;
		return JS_C_NORMAL;
	}

	/* Single line comment / /,  <!-- */
	slim_splbefore_eol(ss);
	self->fStr = ss[0].s;
	self->fLen = ss[0].len;
	self->fCharLen = 0;
	return JS_C_NORMAL;
}

slim_int
TJSLex_Progress(TJSLex *self, TJSLexArray *in_array, slim_char *in_s, slim_int in_l, slim_int *inout_start_pos, slim_bool in_blocking)
{
	TJSToken *vp;
	slim_int tp, char_len, c, err, max_stay_steps;
	slim_char *st;

	if (inout_start_pos)
		self->fStr = in_s + *inout_start_pos;
	else
		self->fStr = in_s;
	st = self->fStr;
	if (inout_start_pos)
		self->fLen = in_l - *inout_start_pos;
	else
		self->fLen = in_l;
	self->fScriptStr = in_s;
	self->fScriptLen = in_l;
	self->fHead = in_s;
	self->fLexArray = in_array;

#ifdef JS_CONFIG_HTMLCOMMENT
	if (self->fStr = in_s && self->fLen > 0 && *self->fStr == SLIM_C('<')) {
		while(self->fLen > 0 && !slim_iseol(*self->fStr))
			SLIM_SS_INC(self->fStr, self->fLen);
	}
#endif
	if (self->fLen <= 0)
		return SLIM_E_OK;

	max_stay_steps = TJSLexArray_Length(in_array) + self->fClass->fMaxStayParseSteps;

	if (in_blocking) {
		do {
				CharSet_SkipBlank(&self->fStr, &self->fLen, self->fCharSet);
				if (self->fLen <= 0)
					break;
				c = self->fStr[0];
				if (JSLex_IsAscii(c) && c != SLIM_C('\\')) {
					tp = cSlim_JSLex_ChartypeTable[c];
					self->fCharLen = self->fRawCharLen = 1;
					self->fChar[0] = (slim_char)c;
				} else {
					self->fCharLen = 0;
					char_len = TJSLex_Readc(self);
					if (char_len <= 0) {
						TJSLex_SetSyntaxError(self);
						break;
					}

					if (char_len == 1 && JSLex_IsAscii(self->fChar[0]))
						tp = cSlim_JSLex_ChartypeTable[self->fChar[0]];
					else
						tp = JS_CHARTYPE_IDSTART;
				}
				self->fHead = self->fStr;

				switch(tp) {
				case JS_CHARTYPE_IDSTART:
					/* Keyword or Identifier */
					if (TJSLex_Keyword(self))
						goto exit_lex;
					continue;

				case JS_CHARTYPE_ODIGIT:
				case JS_CHARTYPE_DIGIT:
					/* Numeric Literal */
					if (TJSLex_NumericLiteral(self))
						goto exit_lex;
					continue;

				case JS_CHARTYPE_QUOTE:

					SLIM_ASSERT(self->fCharLen == 1);
					self->fQuote = self->fChar[0];
					if (TJSLex_StringLiteral(self))
						goto exit_lex;
					continue;

				case JS_CHARTYPE_EOL:
					/* line terminator */
					JSLEX_INC(*self);

					vp = TJSLexArray_LastToken(in_array);
					vp->uIntpair.fInt1 = ++self->fLine;
					vp->uIntpair.fInt2 = self->fStr - st;
					TJSToken_SetDebugOfflen(vp, self->fHead - self->fScriptStr, self->fStr - self->fHead, self->fLine);
					if (vp->uBase.fType == JS_PRM_LINETERM) {
						TJSLexArray_SetItem(in_array, TJSLexArray_Length(in_array) - 1, vp);
					} else {
						vp->uBase.fType = JS_PRM_LINETERM;
						if (TJSLexArray_AppendX(in_array, vp) == -1) {
							TJSLex_SetMemoryError(self);
							goto exit_lex;
						}
					}

#ifdef JS_CONFIG_HTMLCOMMENT
					/* Ignore <html>, etc. at a head of a line.  */
					if (*self->fStr == SLIM_C('<')) {
						while(self->fLen > 0 && !slim_iseol(*self->fStr))
							SLIM_SS_INC(self->fStr, self->fLen);
					}
#endif
					continue;

				case JS_CHARTYPE_DOT:

					/* . : dot operator or Numeric Literal */
					if (self->fLen > 1 && slim_isdigit(self->fStr[1])) {
						if (TJSLex_NumericLiteral(self))
							goto exit_lex;
						continue;
					}

				case JS_CHARTYPE_PUNCT:
					/* Punctuator */
					if (TJSLex_Punctuator(self))
						goto exit_lex;
					continue;

				default:
					TJSLex_SetSyntaxError(self);
					goto exit_lex;
				}
		} while(self->fLen > 0);
	} else {
		do {
				CharSet_SkipBlank(&self->fStr, &self->fLen, self->fCharSet);
				if (self->fLen <= 0)
					break;
				c = self->fStr[0];
				if (JSLex_IsAscii(c) && c != SLIM_C('\\')) {
					tp = cSlim_JSLex_ChartypeTable[c];
					self->fCharLen = self->fRawCharLen = 1;
					self->fChar[0] = (slim_char)c;
				} else {
					self->fCharLen = 0;
					char_len = TJSLex_Readc(self);
					if (char_len <= 0) {
						TJSLex_SetSyntaxError(self);
						break;
					}

					if (char_len == 1 && JSLex_IsAscii(self->fChar[0]))
						tp = cSlim_JSLex_ChartypeTable[self->fChar[0]];
					else
						tp = JS_CHARTYPE_IDSTART;
				}
				self->fHead = self->fStr;

				switch(tp) {
				case JS_CHARTYPE_IDSTART:
					/* Keyword or Identifier */
					if (TJSLex_Keyword(self))
						goto exit_lex;
					continue;

				case JS_CHARTYPE_ODIGIT:
				case JS_CHARTYPE_DIGIT:
					/* Numeric Literal */
					if (TJSLex_NumericLiteral(self))
						goto exit_lex;
					continue;

				case JS_CHARTYPE_QUOTE:

					SLIM_ASSERT(self->fCharLen == 1);
					self->fQuote = self->fChar[0];
					if (TJSLex_StringLiteral(self))
						goto exit_lex;
					continue;

				case JS_CHARTYPE_EOL:
					/* line terminator */
					JSLEX_INC(*self);

					vp = TJSLexArray_LastToken(in_array);
					vp->uIntpair.fInt1 = ++self->fLine;
					vp->uIntpair.fInt2 = self->fStr - st;
					TJSToken_SetDebugOfflen(vp, self->fHead - self->fScriptStr, self->fStr - self->fHead, self->fLine);
					if (vp->uBase.fType == JS_PRM_LINETERM) {
						TJSLexArray_SetItem(in_array, TJSLexArray_Length(in_array) - 1, vp);
					} else {
						vp->uBase.fType = JS_PRM_LINETERM;
						if (TJSLexArray_AppendX(in_array, vp) == -1) {
							TJSLex_SetMemoryError(self);
							goto exit_lex;
						}
					}

#ifdef JS_CONFIG_HTMLCOMMENT
					/* Ignore <html>, etc. at a head of a line.  */
					if (*self->fStr == SLIM_C('<')) {
						while(self->fLen > 0 && !slim_iseol(*self->fStr))
							SLIM_SS_INC(self->fStr, self->fLen);
					}
#endif
					continue;

				case JS_CHARTYPE_DOT:

					/* . : dot operator or Numeric Literal */
					if (self->fLen > 1 && slim_isdigit(self->fStr[1])) {
						if (TJSLex_NumericLiteral(self))
							goto exit_lex;
						continue;
					}

				case JS_CHARTYPE_PUNCT:
					/* Punctuator */
					if (TJSLex_Punctuator(self))
						goto exit_lex;
					continue;

				default:
					TJSLex_SetSyntaxError(self);
					goto exit_lex;
				}
		} while(self->fLen > 0 && TJSLexArray_Length(in_array) - max_stay_steps < 0 && !slimIsYielding());
	}

	
exit_lex:
	if (inout_start_pos)
		*inout_start_pos = in_l - self->fLen;
	err = TJSLex_GetError(self);
	switch (err) {
	case JS_C_NORMAL:
		if (self->fLen > 0) {
			SLIM_ASSERT(!in_blocking);
			return SLIM_E_WOULDBLOCK;
		} else {
			return SLIM_E_OK;
		}
	case JS_C_MEMORYERROR:
		return SLIM_E_NOMEM;
	case JS_C_USERERROR:
		/* Syntax error */
		return SLIM_E_GENERIC;
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(in_array->fThread);
		return SLIM_E_GENERIC;
	}
}

/* lex array */

static void TJSLexArray_DebugPrint(TJSClass *in_class, TJSLexArray *in_array, slim_bool in_f,
								   slim_char *in_source);

void
TJSToken_Delete(TJSToken *in_item)
{
	switch(in_item->uBase.fType) {
	case JS_PRM_STRING:
		TJSString_Delete(in_item->uString.fString);
		break;
	case JS_PRM_ID:
	case JS_PRM_LID:
	case JS_PRM_DID:
		TFixedString_Delete(in_item->uID.fID);
		break;
	case JS_PRM_OBJECT:
		TJSObject_GCUnlock(in_item->uObject.fClass, in_item->uObject.fObject);
	}
}

static slim_bool
TJSLexArray_Initialize(TJSThread in_thrd, TJSLexArray *self)
{
	slim_bool b;

	self->fThread = in_thrd;
	self->fParsedItems = 0;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	b = TJSLexArray_InitializeX(self);
	SLIM_FROM_POP();
	if (!b) {
		TJSThread_SetMemoryError(in_thrd);
		self->fParsedItems = -1;
		return slim_false;
	}
	return slim_true;
}

slim_bool
TJSLexArray_InitializeSS(TJSThread in_thrd, TJSLexArray *self, slim_char *in_s,
						 slim_int in_l, slim_int in_line, slim_int in_charset)
{
	TJSLex lex;
	slim_int ret;

	TJSClass *classe = TJSThread_JSClass(in_thrd);

	if (!TJSLex_Initialize(&lex, self, in_thrd, in_line, in_charset))
		return slim_false;
	ret = TJSLex_Progress(&lex, self, in_s, in_l, slim_nil, slim_true);
	TJSLexArray_DebugPrint(classe, self, slim_true, in_s);
	if (ret == SLIM_E_OK)
		return slim_true;
	TJSLexArray_Finalize(self);
	return slim_false;	/* memory error or syntax error */
}

void
TJSLexArray_Finalize(TJSLexArray *in_array)
{
	TArrayVisit visit;
	slim_int i, len;

	SLIM_ASSERT(in_array->fParsedItems != -1);
	if (in_array->fParsedItems == -1)
		return;

	len = TJSLexArray_BeginVisit(in_array, 0, &visit);
	
	SLIM_ASSERT(in_array->fParsedItems >= TJSLexArray_StartIndex(in_array));
	SLIM_ASSERT(in_array->fParsedItems <= len);
	for (i = in_array->fParsedItems; i < len; i++) {
		TJSToken_Delete(TJSLexArray_VisitAt(in_array, i, &visit));
	}
	if (len > 0)
		TJSLexArray_EndVisit(in_array, &visit);
	TJSLexArray_FinalizeX(in_array);
}

/* 
	in_f	if in_f equals true, types of tokes are displayed. 
*/

static void
TJSLexArray_DebugPrint(TJSClass *in_class, TJSLexArray *in_array, slim_bool in_type_dp,
					   slim_char *in_source)
{
	TJSToken *vp;
	TArrayVisit visit;
	slim_int len, i;
	slim_char *str;
	TJSString buf;
	TJSStringFormatCookie cookie;
	slim_bool b;

	if (in_array->fParsedItems == -1 || !(JSConsole_DisplayFlag(in_class) & JSCONSOLE_DISPLAY_LEX))
		return;

	len = TJSLexArray_BeginVisit(in_array, 0, &visit);
	b = slim_true;
	for (i = TJSLexArray_StartIndex(in_array); i < len && b; i++) {
		buf = JSString_NewSS(slim_nil, 0);
		if (!buf)
			break;
		TJSString_StartFormat(buf, &cookie);
		vp = TJSLexArray_VisitAt(in_array, i, &visit);
		b = b && TJSString_FormatCS(buf, &cookie, SLIM_T("["));
		if (in_type_dp && vp->uBase.fType < JS_PRMS) {
			b = b && TJSString_FormatSS(buf, &cookie,
				JSPRM_GetItemName(vp->uBase.fType), JSPRM_GetItemNameLen(vp->uBase.fType));
		}
		b = b && TJSString_FormatTJSToken(buf, &cookie, vp);
#ifdef SLIM_CONFIG_JS_DEBUG
		b = b && TJSString_FormatCS(buf, &cookie, SLIM_T(" - "));
		b = b && TJSString_FormatSS(buf, &cookie, in_source + vp->uDebugInfo.fOfflen.off, vp->uDebugInfo.fOfflen.len);
		b = b && TJSString_FormatCS(buf, &cookie, SLIM_T("]"));
		if (vp->uDebugInfo.fOfflen.len == 0)
			b = b && TJSString_FormatCS(buf, &cookie, SLIM_T("\n"));
#else
		b = b && TJSString_FormatCS(buf, &cookie, SLIM_T("]"));
#endif
		b = b && TJSString_FormatChar(buf, &cookie, 0);
		TJSString_EndFormat(buf, &cookie);
		str = TJSString_Lock(buf);
		SLIM_JS_DP(in_class, ("%s", str));
		TJSString_Unlock(buf);
		TJSString_Delete(buf);
	}
	if (len > 0)
		TJSLexArray_EndVisit(in_array, &visit);
}

slim_bool
TJSLex_Initialize(TJSLex *self, TJSLexArray *in_array, TJSThread in_thrd, slim_int in_line, slim_int in_charset)
{
	TJSToken v;

	if (!TJSLexArray_Initialize(in_thrd, in_array))
		return slim_false;
	self->fLexArray = in_array;
	self->fCharLen = 0;
	self->fLine = in_line; /* */
	self->fCharSet = in_charset;
	TI18NCharLenInfo_Init(&self->fCharLenInfo, in_charset);
	self->fClass = TJSThread_JSClass(in_thrd);

	v.uIntpair.fType = JS_PRM_LINETERM;
	v.uIntpair.fInt1 = self->fLine;
	v.uIntpair.fInt2 = 0;

	TJSToken_SetDebugOfflen(&v, 0, 0, self->fLine);
	if (TJSLexArray_Append(self->fLexArray, &v) == -1) {
		TJSLex_SetMemoryError(self);
		TJSLexArray_Finalize(self->fLexArray);
		return slim_false;
	}
	return slim_true;
}
#endif /* end !SLIM_CONFIG_LOOM */
