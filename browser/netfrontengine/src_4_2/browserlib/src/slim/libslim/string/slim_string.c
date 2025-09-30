/*
	slim_string.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* function */
#define SLIM_STRINGFMT_BSIZE (SLIM_MEMORY_BSIZE / 2 - 8)

PeerString Peer_AllocateString( const slim_char *in_str, slim_word in_len )
{
	 return (PeerString)String_NewSS((slim_char *)in_str, in_len);
	 
}
 
slim_bool
TString_FormatReserve(TString self, TStringFormatCookie *inout_cookie, slim_int in_len)
{
	slim_int sz, buf_len;
	slim_bool ok = slim_true;

	/* One byte for C string terminator is always reserved. */
	sz = inout_cookie->fOffset + in_len + 1;
	buf_len = inout_cookie->fValidBufLen;
	if (sz > buf_len){
		TString_Unlock(self);
		sz = SLIM_MAX(sz, buf_len + SLIM_STRINGFMT_BSIZE);
		ok = slim_vhandle_realloc((slim_vhandle)self, sz);
		inout_cookie->fBuf = TString_Lock(self);
		inout_cookie->fValidBufLen = slim_vhandle_size((slim_vhandle)self);
	}
	return ok;
}

/* API */

SLIM_API TString
String_NewCS(slim_char *in_cstring)
{
	SLIM_ENTER(String_NewCS);

	return String_NewSS(in_cstring, slim_strlen(in_cstring));
}

TString
String_NewSSX(slim_char *in_s, slim_int in_len, slim_bool in_lower)
{
	slim_vhandle obj;
	slim_char *s;
	
	SLIM_ENTER(String_NewSSX);

	SLIM_FROM_PUSH(SLIM_STRING_FROM_TSTRING);
	obj = slim_vhandle_alloc(in_len + 1);
	SLIM_FROM_POP();
	if (obj == slim_nil)
		return slim_nil;
	s = slim_vhandle_locate(obj);
	if (in_s != slim_nil) {
		if (in_lower) {
			slim_format_ss_case(s, in_s, in_len, slim_true);
		} else {
			slim_memcpy(s, in_s, in_len);
		}
		s[in_len] = 0;
	} else {
		slim_memset(s, 0, in_len + 1);
	}
	slim_vhandle_unlocate(obj);
	return (TString)obj;
}

SLIM_API TString
(String_NewSS)(slim_char *in_s, slim_int in_len)
{
	return String_NewSSX(in_s, in_len, slim_false);
}

SLIM_API TString
String_NewTS(TString in_string)
{
	TString obj;

	SLIM_ENTER(String_NewTS);

	obj = String_NewCS(TString_Lock(in_string));
	TString_Unlock(in_string);
	return obj;
}

TString
TString_SetCS(TString self, slim_char *in_cs)
{
	SLIM_ENTER(TString_SetCS);
	
	return TString_SetSS(self, in_cs, slim_strlen(in_cs));
}

TString
TString_SetSS(TString self, slim_char *in_s, slim_int in_len)
{
	slim_char *s;

	SLIM_ENTER(TString_SetSS);

	if(!slim_vhandle_realloc((slim_vhandle)self, in_len + 1)){
		return slim_nil;
	}
	s = slim_vhandle_locate((slim_vhandle)self);
	if (in_s){
		slim_memcpy(s, in_s, in_len);
		s[in_len] = 0;
	}else{
		slim_memset(s, 0, in_len + 1);
	}
	slim_vhandle_unlocate((slim_vhandle)self);
	return self;
}

TString
TString_SetTS(TString self, TString in_ts)
{
	TString result;

	SLIM_ENTER(TString_SetTS);
	result = TString_SetCS(self, TString_Lock(in_ts));
	TString_Unlock(in_ts);
	return result;
}

SLIM_API slim_int
TString_Length(TString self)
{
	slim_int len;

	SLIM_ENTER(TString_Length);

	len = slim_strlen(TString_Locate(self));
	TString_Unlocate(self);
	return len;
}

slim_bool
TString_IsWhite(TString in_str)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, TString_Locate(in_str), TString_Length(in_str));

	slim_ss_zapwhite(&ss.s, &ss.len);
	TString_Unlocate(in_str);

	return ss.len == 0;
}

slim_int
TString_Hash(TString self)
{
	slim_char *s;
	slim_int hash;
	
	SLIM_ENTER(TString_Hash);

	s  = TString_Locate(self);
	hash = slim_cs_hash(s);
	TString_Unlocate(self);
	return hash;
}

slim_bool
TString_EqualCS(TString self, slim_char *in_s)
{
	SLIM_ENTER(TString_EqualCS);

	return TString_EqualSS(self, in_s, slim_strlen(in_s));
}

slim_bool
TString_EqualSS(TString self, slim_char *in_s, slim_int in_len)
{
	slim_bool eq;
	
	SLIM_ENTER(TString_EqualSS);

	eq = slim_ss_streq_cs(in_s, in_len, TString_Locate(self));
	TString_Unlocate(self);
	return eq;
}

slim_bool
TString_EqualTS(TString self, TString in_string)
{
	slim_bool eq;
	
	SLIM_ENTER(TString_EqualTS);

	eq = TString_EqualCS(self, TString_Locate(in_string));
	TString_Unlocate(in_string);
	return eq;
}

slim_bool
TString_IEqualCS(TString self, slim_char *in_s)
{
	SLIM_ENTER(TString_IEqualCS);

	return TString_IEqualSS(self, in_s, slim_strlen(in_s));
}

slim_bool
TString_IEqualSS(TString self, slim_char *in_s, slim_int in_len)
{
	slim_bool eq;
	
	SLIM_ENTER(TString_IEqualSS);

	eq = slim_ss_istreq_cs(in_s, in_len, TString_Locate(self));
	TString_Unlocate(self);
	return eq;
}

slim_bool
TString_IEqualTS(TString self, TString in_string)
{
	slim_bool eq;
	
	SLIM_ENTER(TString_IEqualTS);

	eq = TString_IEqualCS(self, TString_Locate(in_string));
	TString_Unlocate(in_string);
	return eq;
}

slim_int
TString_SpliceX(TString self, slim_int in_pos, slim_int in_len, slim_int *inout_len)
{
	slim_char *sz;
	slim_int length, new_length;

	if (inout_len) {
		length = *inout_len;
	} else {
		length = TString_Length(self);
	}
	if(in_pos >= length)
		return 0;
	
	sz = TString_Lock(self);
	if((in_pos + in_len) >= length) {
		sz[in_pos] = SLIM_C('\0');
		new_length = in_pos;
	}else{
		slim_memmove(sz + in_pos, sz + in_pos + in_len, length - in_pos - in_len + 1);
		/* move last \0 together */
		new_length = length - in_len;
	}
	TString_Unlock(self);
	slim_vhandle_realloc((slim_vhandle)self, new_length + 1);
	if (inout_len)
		*inout_len = new_length;
	return length - new_length;
}

slim_int
TString_Splice(TString self, slim_int in_pos, slim_int in_len)
{
	return TString_SpliceX(self, in_pos, in_len, slim_nil);
}

slim_bool
TString_AppendCS(TString self, slim_char *in_s)
{
	TStringFormatCookie cookie;
	slim_bool result;
	
	TString_StartFormat(self, &cookie);
	result = TString_FormatCS(self, &cookie, in_s);
	TString_EndFormat(self, &cookie);
	return result;
}

slim_bool
TString_AppendSS(TString self, slim_char *in_s, slim_int in_len)
{
	TStringFormatCookie cookie;
	slim_bool result;
	
	TString_StartFormat(self, &cookie);
	result = TString_FormatSS(self, &cookie, in_s, in_len);
	TString_EndFormat(self, &cookie);
	return result;
}

slim_bool
TString_AppendTS(TString self, TString in_s)
{
	TStringFormatCookie cookie;
	slim_bool result;
	
	TString_StartFormat(self, &cookie);
	result = TString_FormatTS(self, &cookie, in_s);
	TString_EndFormat(self, &cookie);
	return result;
}

slim_bool
TString_AppendFS(TString self, TFixedString in_s)
{
	TStringFormatCookie cookie;
	slim_bool result;
	
	TString_StartFormat(self, &cookie);
	result = TString_FormatFS(self, &cookie, in_s);
	TString_EndFormat(self, &cookie);
	return result;
}

slim_bool
TString_InsertSS(TString self, slim_int in_offset, slim_char *in_s, slim_int in_len)
{
	TStringFormatCookie cookie;
	slim_int cur_len;
	slim_bool ok;

	cur_len = TString_Length(self);
	if(in_offset < 0 || cur_len < in_offset)
		return slim_false;
	if(cur_len == in_offset)
		return TString_AppendSS(self, in_s, in_len);

	TString_ContinueFormat(self, &cookie, cur_len);
	ok = TString_FormatReserve(self, &cookie, in_len);
	if(ok){
		slim_char *ptr = cookie.fBuf;
		slim_memmove(ptr + in_offset + in_len, ptr + in_offset, cur_len - in_offset);
		slim_memcpy(ptr + in_offset, in_s, in_len);
		cookie.fOffset += in_len;
	}
	TString_EndFormat(self, &cookie);
	return ok;
}

slim_int
TString_Remove(TString self, slim_int in_c)
{
	slim_char *p, *src, *dst;

	p = TString_Locate(self);
	dst = src = p;
	while(*src) {
		if (*src != in_c)
			*dst++ = *src++;
		else
			src++;
	}
	*dst = 0;
	TString_Unlocate(self);
	slim_vhandle_realloc((slim_vhandle)self, dst - p + 1);
	return src - dst;
}

/* format */
void
TString_StartFormat(TString self, TStringFormatCookie *out_cookie)
{
	out_cookie->fBuf = TString_Lock(self);
	out_cookie->fOffset = slim_strlen(out_cookie->fBuf);
	out_cookie->fValidBufLen = slim_vhandle_size((slim_vhandle)self);
}

void
TString_ContinueFormat(TString self, TStringFormatCookie *out_cookie, slim_int in_length)
{
	out_cookie->fBuf = TString_Lock(self);
	out_cookie->fOffset = in_length;
	out_cookie->fValidBufLen = slim_vhandle_size((slim_vhandle)self);
	SLIM_ASSERT(out_cookie->fBuf != slim_nil || in_length == 0);
	SLIM_ASSERT(in_length >= 0);
	SLIM_ASSERT(out_cookie->fOffset < out_cookie->fValidBufLen);
}

slim_int
TString_EndFormat(TString self, TStringFormatCookie *in_cookie)
{
	slim_int current_len;
	current_len = TStringFormatCookie_CurrentLength(in_cookie);
	in_cookie->fBuf[current_len] = SLIM_C('\0');
	TString_Unlock(self);
	slim_vhandle_realloc((slim_vhandle)self, current_len + 1);
	return current_len;
}

slim_bool
TString_FormatObject(TString self, TStringFormatCookie *inout_cookie, slim_string_formatter in_formatter,
	slim_opaque in_obj)
{
	slim_int format_len = in_formatter(in_obj, slim_nil);
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += in_formatter(in_obj, inout_cookie->fBuf + inout_cookie->fOffset);
	return slim_true;
}

slim_bool
TString_FormatInt(TString self, TStringFormatCookie *inout_cookie, slim_int in_n)
{
	slim_int format_len = slim_format_int(slim_nil, in_n);
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_int(inout_cookie->fBuf + inout_cookie->fOffset, in_n);
	return slim_true;
}


slim_bool
TString_FormatChar(TString self, TStringFormatCookie *inout_cookie, slim_int in_c)
{
	slim_int format_len = 1;
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_char(inout_cookie->fBuf + inout_cookie->fOffset, in_c);
	return slim_true;
}

/*
slim_bool
TString_Format(TString self, TStringFormatCookie *inout_cookie, )
{
	slim_int format_len = slim_format_(slim_nil, );
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_(inout_cookie->fBuf + inout_cookie->fOffset, );
	return slim_true;
}
*/

slim_bool
TString_FormatSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len)
{
	if (!TString_FormatReserve(self, inout_cookie, in_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_ss(inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len);
	return slim_true;
}

slim_bool
TString_FormatCS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s)
{
	slim_int format_len = slim_format_cs(slim_nil, in_s);
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_cs(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TString_FormatTS(TString self, TStringFormatCookie *inout_cookie, TString in_s)
{
	slim_int format_len = slim_format_ts(slim_nil, in_s);
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_ts(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TString_FormatFS(TString self, TStringFormatCookie *inout_cookie, TFixedString in_s)
{
	slim_int format_len = slim_format_fs(slim_nil, in_s);
	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_fs(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TString_FormatSqueezedSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len, slim_bool in_zap)
{
	if (!TString_FormatReserve(self, inout_cookie, in_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_squeeze_white(inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len, in_zap);
	return slim_true;
}

#ifndef SLIM_CONFIG_CHARSET_CONVBUF_THRESHOLD
#define SLIM_CONFIG_CHARSET_CONVBUF_THRESHOLD (100 * 1024)
#endif

/* With charset conversion */
slim_bool
TString_FormatConvertedSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len, slim_int in_to_charset, slim_int in_from_charset, slim_int *out_len)
{
	slim_int len, old_offset;
	slim_int max_bytes, input_max, input_len;
	slim_char *buf;
	slim_split_ss ss;

	old_offset = inout_cookie->fOffset;

	/* workaround */
	max_bytes = TCharSetInfo_MaxLength(CharSetInfo_IDToInfo(in_to_charset));
	if (CharSetInfo_GetLangSet(in_from_charset) != SLIM_I18N_LANGSET_ANON &&
		CharSetInfo_GetLangSet(in_to_charset) != SLIM_I18N_LANGSET_ANON &&
		in_from_charset != in_to_charset && max_bytes > 0) {
		input_max = SLIM_CONFIG_CHARSET_CONVBUF_THRESHOLD / max_bytes;
		while (in_len > input_max) {
			input_len = CharSet_ChopString(in_s, input_max, in_from_charset);
			if (input_len <= 0)
				break;
			SLIM_SPLIT_SS_SET(ss, in_s, input_len);
			len = CharSet_Convert(slim_nil, &ss, in_to_charset, in_from_charset);
			if (len > 0) {
				if (!TString_FormatReserve(self, inout_cookie, len))
					return slim_false;
				buf = inout_cookie->fBuf + inout_cookie->fOffset;
				len = CharSet_Convert(buf, &ss, in_to_charset, in_from_charset);
				inout_cookie->fOffset += len;
			}
			SLIM_SS_FORWARD(in_s, in_len, input_len);
		}
	}

	SLIM_SPLIT_SS_SET(ss, in_s, in_len);
	len = CharSet_Convert(slim_nil, &ss, in_to_charset, in_from_charset);
	if(len > 0){
		if (!TString_FormatReserve(self, inout_cookie, len))
			return slim_false;
		buf = inout_cookie->fBuf + inout_cookie->fOffset;
		len = CharSet_Convert(buf, &ss, in_to_charset, in_from_charset);
		inout_cookie->fOffset += len;
	}
	if(out_len)
		*out_len = inout_cookie->fOffset - old_offset;
	return slim_true;
}


TString
String_NewArchCharsetSS(slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int *out_charset)
{
	slim_int arch_chset;
	slim_bool ok;
	TString str;
	TStringFormatCookie format;

	str = String_NewSS(slim_nil, in_len);
	if(!str)
		return slim_nil;

	arch_chset = LangSetInfo_GetArchCharSet(CharSetInfo_GetLangSet(in_charset));
	SLIM_ASSERT(arch_chset >= 0);

	TString_ContinueFormat(str, &format, 0);
	ok = TString_FormatConvertedSS(str, &format, in_s, in_len, arch_chset, in_charset, slim_nil);
	TString_EndFormat(str, &format);

	if(!ok){
		TString_Delete(str);
		return slim_nil;
	}
	if(out_charset)
		*out_charset = arch_chset;
	return str;
}


/* format int32 as like "%03u", "%-4u", "%02x", "%o" of printf. */
slim_bool
TString_FormatIntX(TString self, TStringFormatCookie *inout_cookie, slim_word in_n, slim_int in_radix, slim_char in_padding, slim_int in_min_width, slim_bool in_upper)
{
	slim_int format_len = slim_format_uintX(
		slim_nil, in_n, in_radix, in_padding, in_min_width, in_upper);

	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;

	inout_cookie->fOffset += slim_format_uintX(
		inout_cookie->fBuf + inout_cookie->fOffset,
		in_n, in_radix, in_padding, in_min_width, in_upper);

	return slim_true;
}

/* format string with URL-escaping all non RFC2396 unreserved characters. */
slim_bool
TString_FormatEscapeSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len, slim_bool in_upper)
{
	slim_int format_len;
	format_len = slim_format_rfc2396_escape(slim_nil, in_s, in_len, in_upper);

	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;

	inout_cookie->fOffset += slim_format_rfc2396_escape(
		inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len, in_upper);

	return slim_true;
}

slim_bool
TString_FormatEscapeTS(TString self, TStringFormatCookie *inout_cookie, TString in_str, slim_bool in_upper)
{
	slim_bool result;
	result = TString_FormatEscapeSS(self, inout_cookie, TString_Lock(in_str), TString_Length(in_str), in_upper);
	TString_Unlock(in_str);
	return result;
}

/* format string with URL-unescaping all RFC2396 URL-escaped characters. */
slim_bool
TString_FormatUnescapeSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len)
{
	slim_int format_len;
	format_len = slim_format_rfc2396_unescape(slim_nil, in_s, in_len);

	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;

	inout_cookie->fOffset += slim_format_rfc2396_unescape(
		inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len);

	return slim_true;
}

slim_bool
TString_FormatUnescapeTS(TString self, TStringFormatCookie *inout_cookie, TString in_str)
{
	slim_bool result;
	result = TString_FormatUnescapeSS(self, inout_cookie, TString_Lock(in_str), TString_Length(in_str));
	TString_Unlock(in_str);
	return result;
}

/* format string with percent-encoding all non RFC3986 unreserved characters. */
slim_bool
TString_FormatPctEncodeSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len, slim_bool in_upper)
{
	slim_int format_len;
	format_len = slim_format_rfc3986_pct_encode(slim_nil, in_s, in_len, in_upper);

	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;

	inout_cookie->fOffset += slim_format_rfc3986_pct_encode(
		inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len, in_upper);

	return slim_true;
}

slim_bool
TString_FormatPctEncodeTS(TString self, TStringFormatCookie *inout_cookie, TString in_str, slim_bool in_upper)
{
	slim_bool result;
	result = TString_FormatPctEncodeSS(self, inout_cookie, TString_Lock(in_str), TString_Length(in_str), in_upper);
	TString_Unlock(in_str);
	return result;
}

/* format string with percent-decoding all RFC3986 percent-encoded characters. */
slim_bool
TString_FormatPctDecodeSS(TString self, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len)
{
	slim_int format_len;
	format_len = slim_format_rfc3986_pct_decode(slim_nil, in_s, in_len);

	if (!TString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;

	inout_cookie->fOffset += slim_format_rfc3986_pct_decode(
		inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len);

	return slim_true;
}

slim_bool
TString_FormatPctDecodeTS(TString self, TStringFormatCookie *inout_cookie, TString in_str)
{
	slim_bool result;
	result = TString_FormatPctDecodeSS(self, inout_cookie, TString_Lock(in_str), TString_Length(in_str));
	TString_Unlock(in_str);
	return result;
}

slim_bool
TString_FormatBinary(TString self, TStringFormatCookie *inout_cookie, slim_byte *in_bin, slim_int in_len, slim_bool in_upper)
{
	slim_int len;

	len = slim_format_binary(slim_nil, in_bin, in_len, in_upper);
	if(!TString_FormatReserve(self, inout_cookie, len))
		return slim_false;

	inout_cookie->fOffset += slim_format_binary(
		inout_cookie->fBuf + inout_cookie->fOffset, in_bin, in_len, in_upper);
	return slim_true;
}

#ifdef SLIM_CONFIG_LOOM

/* UTF16 Strings */
TSharedStringUTF16
SharedStringUTF16_NewSS(sii_wchar *in_s, slim_int in_len)
{
	slim_vhandle handle;
	iTSharedStringUTF16 *s;

	/* TSharedStringUTF16::fRefCount(4) + ::fLength(4) + ::fString(1) + in_len * 2 */
	handle = slim_vhandle_alloc(sizeof(iTSharedStringUTF16) + in_len * sizeof(sii_wchar));
	if (handle == slim_nil) {
		return slim_nil;
	}
	s = slim_vhandle_locate(handle);
	s->fRefCount = 1;
	s->fLength = in_len;
	if (in_s != slim_nil) {
		slim_memcpy(s->fString, in_s, in_len * sizeof(sii_wchar));
		s->fString[in_len] = 0;
	} else {
		slim_memset(s->fString, 0, in_len + 1);
	}
	slim_vhandle_unlocate(handle);
	return (TSharedStringUTF16)handle;
}

TSharedStringUTF16
TSharedStringUTF16_Use(TSharedStringUTF16 self)
{
	iTSharedStringUTF16 *s;

	s = (iTSharedStringUTF16 *)slim_vhandle_locate((slim_vhandle)self);
	SLIM_ASSERT(s->fRefCount > 0);
	s->fRefCount++;
	slim_vhandle_unlocate((slim_vhandle)self);
	return self;
}

void
TSharedStringUTF16_Delete(TSharedStringUTF16 self)
{
	iTSharedStringUTF16 *s;

	s = (iTSharedStringUTF16 *)slim_vhandle_locate((slim_vhandle)self);
	SLIM_ASSERT(s->fRefCount > 0);
	s->fRefCount--;
	slim_vhandle_unlocate((slim_vhandle)self);
	if (s->fRefCount <= 0) {
		slim_vhandle_free((slim_vhandle)self);
	}
}

slim_int
TSharedStringUTF16_Length(TSharedStringUTF16 self)
{
	iTSharedStringUTF16 *s;
	slim_int len;

	s = slim_vhandle_locate((slim_vhandle)self);
	SLIM_ASSERT(s->fRefCount > 0);
	len = s->fLength;
	slim_vhandle_unlocate((slim_vhandle)self);
	return len;
}

sii_wchar *
TSharedStringUTF16_Lock(TSharedStringUTF16 self)
{
	iTSharedStringUTF16 *s;

	s = slim_vhandle_lock((slim_vhandle)self);
	SLIM_ASSERT(s->fRefCount > 0);
	return s->fString;
}

void
TSharedStringUTF16_Unlock(TSharedStringUTF16 self)
{
	slim_vhandle_unlock((slim_vhandle)self);
}

sii_wchar *
TSharedStringUTF16_Locate(TSharedStringUTF16 self)
{
	iTSharedStringUTF16 *s;

	s = slim_vhandle_locate((slim_vhandle)self);
	SLIM_ASSERT(s->fRefCount > 0);
	return s->fString;
}

void
TSharedStringUTF16_Unlocate(TSharedStringUTF16 self)
{
	slim_vhandle_unlocate((slim_vhandle)self);
}

#endif

