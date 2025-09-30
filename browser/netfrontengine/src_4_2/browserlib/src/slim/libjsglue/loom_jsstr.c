/*
	loom_jsstr.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

static slim_bool
TJSString_FormatReserve(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_len)
{
	slim_int sz;
	sii_char *p;

	sz = inout_cookie->fOffset + in_len + 1;
					/* One byte for C string terminator is always reserved. */
	if (sz > inout_cookie->fBufLen){
		TJSString_Unlock(self);
		sz = SLIM_MAX(sz, inout_cookie->fBufLen + inout_cookie->fIncrement);
		SLIM_FROM_PUSH(SLIM_LOOM_FROM_STRING_FORMAT);
		p = sii_memory_realloc(self->fString, sz);
		SLIM_FROM_POP();
		if (p == sii_nil){
			return slim_false;
		}
		self->fString = p;
		inout_cookie->fBufLen = sz;
		inout_cookie->fBuf = (slim_char*)p;
	}
	return slim_true;
}


/* TJSString */
TJSString
JSString_NewCS(slim_char *in_cs)
{
	return JSString_NewSS(in_cs, slim_strlen(in_cs));
}

TJSString
JSString_NewFS(TFixedString in_fs)
{
	TJSString res;
	res = JSString_NewSS(TFixedString_Lock(in_fs), TFixedString_Length(in_fs));
	TFixedString_Unlock(in_fs);
	return res;
}

TJSString
JSString_NewJS(TJSString in_js)
{
	in_js->fRef++;
	return in_js;
}

TJSString
JSString_NewSS(slim_char *in_s, slim_int in_len)
{
	iTJSString *str;
	slim_char *p;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_STRING);
	str = sii_memory_alloc(sizeof(iTJSString));
	if (str == sii_nil) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	p = sii_memory_alloc(in_len + 1); /* keep the last NULL char */
	SLIM_FROM_POP();
	if (p == sii_nil) {
		sii_memory_free(str);
		return slim_nil;
	}
	slim_memcpy((void*)p, (void*)in_s, in_len);
	((slim_char*)p)[in_len] = 0;
	str->fType = JSSTRING_TYPE_ALLOC;
	str->fRef = 1;
	str->fString = p;
	str->fLength = in_len;
	return str;
}

TJSString
JSString_NewTS(TString in_ts)
{
	TJSString res;
	res = JSString_NewSS(TString_Lock(in_ts), TString_Length(in_ts));
	TString_Unlock(in_ts);
	return res;
}

TJSString
JSString_NewUS(TURLString in_us)
{
	TJSString res;
	res = JSString_NewSS(TURLString_Lock(in_us), TURLString_Length(in_us));
	TURLString_Unlock(in_us);
	return res;
}

slim_int
TJSString_EndFormat(TJSString self, TJSStringFormatCookie *inout_cookie)
{
	inout_cookie->fBuf[inout_cookie->fOffset] = SLIM_C('\0');
	self->fLength = inout_cookie->fOffset;
	return inout_cookie->fOffset;
}

slim_bool
TJSString_EqualCS(TJSString self, slim_char *in_cs)
{
	slim_bool ans;
	ans = slim_ss_streq_cs(TJSString_Locate(self), TJSString_Length(self), in_cs);
	TJSString_Unlocate(self);
	return ans;
}

slim_bool
TJSString_EqualJS(TJSString self, TJSString in_js)
{
	slim_char *p, *q;
	slim_bool ans;
	slim_int len;
	if (self == in_js)
		return slim_true;
	len = TJSString_Length(self);
	if (len != TJSString_Length(in_js))
		return slim_false;
	p = TJSString_Locate(self);
	q = TJSString_Locate(in_js);
	ans = !slim_memcmp((void*)p, (void*)q, len);
	TJSString_Unlocate(in_js);
	TJSString_Unlocate(self);
	return ans;
}

#if 0 /* unused function */
slim_bool
TJSString_EqualTS(TJSString self, TString in_ts)
{
	slim_int len;
	slim_char *p;
	slim_bool ans;
	len = TJSString_Length(self);
	p = TString_Locate(in_ts);
	ans = !slim_memcmp((void*)TJSString_Locate(self), (void*)p, len+1); /* cmp till the last NULL */
	TString_Unlocate(in_ts);
	return ans;
}
#endif

slim_bool
TJSString_FormatCS(TJSString self, TJSStringFormatCookie *inout_cookie, slim_char *in_cs)
{
	slim_int format_len = slim_format_cs(slim_nil, in_cs);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_cs(inout_cookie->fBuf + inout_cookie->fOffset, in_cs);
	return slim_true;
}

slim_bool
TJSString_FormatChar(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_c)
{
	slim_int format_len = 1;
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_char(inout_cookie->fBuf + inout_cookie->fOffset, in_c);
	return slim_true;
}

slim_bool
TJSString_FormatFS(TJSString self, TJSStringFormatCookie *inout_cookie, TFixedString in_fs)
{
	slim_int format_len = slim_format_fs(slim_nil, in_fs);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_fs(inout_cookie->fBuf + inout_cookie->fOffset, in_fs);
	return slim_true;
}

slim_bool
TJSString_FormatInt(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_int)
{
	slim_int format_len = slim_format_int(slim_nil, in_int);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_int(inout_cookie->fBuf + inout_cookie->fOffset, in_int);
	return slim_true;
}

slim_bool
TJSString_FormatSS(TJSString self, TJSStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len)
{
	if (!TJSString_FormatReserve(self, inout_cookie, in_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_ss(inout_cookie->fBuf + inout_cookie->fOffset, in_s, in_len);
	return slim_true;
}

slim_bool
TJSString_FormatjsFValue(TJSThread in_engine, TJSString self, TJSStringFormatCookie *inout_cookie, jsFValue *in_value)
{
	slim_int format_len = js_format_jsfvalue(in_engine, slim_nil, in_value);
	if (format_len < 0)
		return slim_false;
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	format_len = js_format_jsfvalue(in_engine, inout_cookie->fBuf + inout_cookie->fOffset, in_value);
	if (format_len < 0)
		return slim_false;
	inout_cookie->fOffset += format_len;
	return slim_true;
}

slim_bool
TJSString_IEqualCS(TJSString self, slim_char *in_cs)
{
	slim_bool ans;
	ans = slim_ss_istreq_cs(TJSString_Locate(self), TJSString_Length(self), in_cs);
	TJSString_Unlocate(self);
	return ans;
}

#ifdef SLIM_CONFIG_DEBUG
slim_int
TJSString_Length(TJSString self)
{
	return self->fLength;
}

slim_char*
TJSString_Locate(TJSString self)
{
	return self->fString;
}

slim_char*
TJSString_Lock(TJSString self)
{
	return self->fString;
}
#endif /* end SLIM_CONFIG_DEBUG */

void
TJSString_StartFormat(TJSString self, TJSStringFormatCookie *inout_cookie)
{
	inout_cookie->fBufLen = self->fLength; /* don't assume NULL terminated */
	inout_cookie->fBuf = self->fString;
	inout_cookie->fIncrement = SLIM_MEMORY_BSIZE / 2 - 8;	/* this is a magic... */
	inout_cookie->fOffset = self->fLength;
}

void
TJSString_Use(TJSString self, slim_int in_c)
{
	self->fRef += in_c;
	if (self->fRef == 0) {
		switch (self->fType) {
		case JSSTRING_TYPE_ALLOC:
			sii_memory_free(self->fString);
		}
		sii_memory_free(self);
	}
}

#ifdef SLIM_CONFIG_DEBUG
void
TJSString_Unlocate(TJSString self)
{
	/* do nothing */
}

void
TJSString_Unlock(TJSString self)
{
	/* do nothing */
}
#endif /* end SLIM_CONFIG_DEBUG */

/* Loom expansion */
TJSString
JSString_DelegateSS(slim_char *in_s, slim_int in_len)
{
	iTJSString *str;

	str = sii_memory_alloc(sizeof(iTJSString));
	if (str == slim_nil)
		return slim_nil;
	str->fType = JSSTRING_TYPE_ALLOC;
	str->fRef = 1;
	str->fString = in_s;
	str->fLength = in_len;
	return str;
}
#endif /* end SLIM_CONFIG_LOOM */
