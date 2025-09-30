/*
	loom_jsstr.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_STR_H
#define LOOM_JS_STR_H

SLIM_BEGIN_C_LINKAGE

enum {
    JSSTRING_TYPE_REFER = 0, /* no need to free */
    JSSTRING_TYPE_ALLOC,
    JSSTRING_TYPES
};

struct iTJSString_ {
    slim_int fType;
    slim_int fRef;
    slim_char *fString;
    slim_int fLength;
};

struct TJSStringFormatCookie_ {
	slim_char *fBuf;
	slim_int fBufLen;
	slim_int fIncrement;
	slim_int fOffset;
};

/* TJSString */
TJSString JSString_NewCS(slim_char *in_cs);
TJSString JSString_NewFS(TFixedString in_fs);
TJSString JSString_NewJS(TJSString in_js);
TJSString JSString_NewSS(slim_char *in_s, slim_int in_len);
TJSString JSString_NewTS(TString in_ts);
TJSString JSString_NewUS(TURLString in_us);
slim_int TJSString_EndFormat(TJSString self, TJSStringFormatCookie *in_cookie);
slim_bool TJSString_EqualCS(TJSString self, slim_char *in_cs);
slim_bool TJSString_EqualJS(TJSString self, TJSString in_js);
slim_bool TJSString_FormatCS(TJSString self, TJSStringFormatCookie *in_cookie, slim_char *in_cs);
slim_bool TJSString_FormatChar(TJSString self, TJSStringFormatCookie *in_cookie, slim_int in_c);
slim_bool TJSString_FormatFS(TJSString self, TJSStringFormatCookie *in_cookie, TFixedString in_fs);
slim_bool TJSString_FormatInt(TJSString self, TJSStringFormatCookie *in_cookie, slim_int in_int);
slim_bool TJSString_FormatSS(TJSString self, TJSStringFormatCookie *in_cookie, slim_char *in_s, slim_int in_len);
/*slim_bool TJSString_FormatTJSValue(TJSString self, TJSStringFormatCookie *in_cookie, TJSValue *in_value);*/ /* be obsolete */
slim_bool TJSString_IEqualCS(TJSString self, slim_char *in_cs);
void TJSString_StartFormat(TJSString self, TJSStringFormatCookie *in_cookie);
void TJSString_Use(TJSString self, slim_int in_c);

#ifdef SLIM_CONFIG_DEBUG
slim_int TJSString_Length(TJSString self);
slim_char* TJSString_Locate(TJSString self);
slim_char* TJSString_Lock(TJSString self);
void TJSString_Unlocate(TJSString self);
void TJSString_Unlock(TJSString self);
#else /* else SLIM_CONFIG_DEBUG */
#define TJSString_Length(self) ((self)->fLength)
#define TJSString_Locate(self) ((self)->fString)
#define TJSString_Lock(self) ((self)->fString)
#define TJSString_Unlocate(self) {}
#define TJSString_Unlock(self) {}
#endif /* end SLIM_CONFIG_DEBUG */

/* Loom expansion */
slim_bool TJSString_FormatjsFValue(TJSThread in_thread, TJSString self, TJSStringFormatCookie *inout_cookie, jsFValue *in_value);
TJSString JSString_DelegateSS(slim_char *in_s, slim_int in_len);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_STR_H */
