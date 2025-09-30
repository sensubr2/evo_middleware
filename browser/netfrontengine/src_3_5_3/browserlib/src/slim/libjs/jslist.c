/*
	jslist.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>

#define TJSScope_Lock(pix) ((iTJSScope *)js_handle_lock((js_handle)pix))
#define TJSScope_Unlock(pix) (js_handle_unlock((js_handle)pix))
#define TJSScope_Locate(pix) ((iTJSScope *)js_handle_locate((js_handle)pix))
#define TJSScope_Unlocate(pix) (js_handle_unlocate((js_handle)pix))

static void
TJSScope_Remove(TJSScope in_scope)
{
	js_handle_free((js_handle)in_scope);
}

/* API */

TJSScope
JSScope_New(TJSObject in_car, TJSScope in_cdr)
{
	TJSScope s;
	iTJSScope *is;

	SLIM_ASSERT(in_car != js_obj_nil);
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	s = (TJSScope)js_handle_alloc(sizeof(iTJSScope));
	SLIM_FROM_POP();
	if (s) {
		is = TJSScope_Locate(s);
		is->fCar = in_car;
		is->fCdr = in_cdr;
		is->fAccessor = slim_nil;
		is->fRef = 1;
		TJSScope_Unlocate(s);
		TJSScope_Use(in_cdr, 1);
		return s;
	}
	return slim_nil;
}

TJSScope
TJSScope_Append(TJSScope self, TJSObject in_obj)
{
	TJSScope s;
	iTJSScope *iself;

	s = JSScope_New(in_obj, slim_nil);
	if (s && self) {
		iself = TJSScope_Locate(self);
		SLIM_ASSERT(iself->fCdr == slim_nil);
		iself->fCdr = s;
		TJSScope_Unlocate(self);
	}
	return s;
}

TJSObject
TJSScope_Head(TJSScope in_scope)
{
	TJSObject obj;

	obj = TJSScope_Locate(in_scope)->fCar;
	TJSScope_Unlocate(in_scope);
	return obj;
}

TJSScope
TJSScope_Tail(TJSScope in_scope)
{
	TJSScope next;

	next = TJSScope_Locate(in_scope)->fCdr;
	TJSScope_Unlocate(in_scope);
	SLIM_ASSERT(in_scope != next);
	return next;
}

void
TJSScope_HT(TJSScope self, TJSObject *out_head, TJSScope *out_tail)
{
	iTJSScope *iself;

	iself = TJSScope_Locate(self);
	*out_head = iself->fCar;
	*out_tail = iself->fCdr;
	TJSScope_Unlocate(self);
	SLIM_ASSERT(self != *out_tail);
}

slim_int
TJSScope_Use(TJSScope in_scope, slim_int in_c)
{
	TJSScope tail;
	iTJSScope *is;

	while(in_scope) {
		is = TJSScope_Locate(in_scope);
		is->fRef += in_c;
		in_c = is->fRef;
		tail = is->fCdr;
		TJSScope_Unlocate(in_scope);
		if (in_c > 0)
			return in_c;
		SLIM_ASSERT(in_c == 0);
		TJSScope_Remove(in_scope);
		in_scope = tail;
		in_c = -1;
	}
	return -1;
}

void
TJSScope_SetAccessor(TJSScope self, TJSDirectAccessor in_accessor)
{
	iTJSScope *iself;

	iself = TJSScope_Locate(self);
	iself->fAccessor = in_accessor;
	TJSScope_Unlocate(self);
}

void
TJSScopeList_Initialize(TJSScopeList *self)
{
	self->fFirst = slim_nil;
	self->fLast = slim_nil;
}

void
TJSScopeList_Finalize(TJSScopeList *self)
{
	if (self->fFirst == slim_nil) {
		SLIM_ASSERT(self->fLast == slim_nil);
	} else {
		SLIM_ASSERT(self->fLast != slim_nil);
		TJSScope_Delete(self->fFirst);
	}
}

slim_bool
TJSScopeList_Append(TJSScopeList *self, TJSObject in_object)
{
	TJSScope scope;

	if (self->fFirst == slim_nil) {
		SLIM_ASSERT(self->fLast == slim_nil);
		scope = JSScope_New(in_object, slim_nil);
		if (!scope)
			return slim_false;
		self->fFirst = scope;
		self->fLast = scope;
		return slim_true;
	} else {
		SLIM_ASSERT(self->fLast != slim_nil);
		scope = TJSScope_Append(self->fLast, in_object);
		if (!scope)
			return slim_false;
		self->fLast = scope;
		return slim_true;
	}
}

/* format */

slim_int
slim_format_js(slim_char *out_s, TJSString in_s)
{
	slim_char *s;
	slim_int r, len;

	SLIM_ENTER(slim_format_js);

	s = TJSString_Locate(in_s);
	len = TJSString_Length(in_s);
	r = slim_format_ss(out_s, s, len);
	TJSString_Unlocate(in_s);
	return r;
}

/* i18n */

#ifndef JS_CONFIG_MAKE18NINFO_THRESHOLD
#define JS_CONFIG_MAKE18NINFO_THRESHOLD (32)
#endif
#define JSSTRINGINFO_CHUNK_SIZE (32)
#define JSSTRINGINFO_CHUNK_LOG	(5)

struct iTJSStringInfo_ {
	slim_int fChars;	/* number of characters of string */
	slim_byte fBuf[1];
};
typedef struct iTJSStringInfo_ iTJSStringInfo;
typedef struct iTJSStringInfo_ **TJSStringInfo;

static void
iTJSStringInfo_Initialize(iTJSStringInfo *iself, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_bufsize)
{
	slim_char *s, *buf;
	slim_int chars, len, i, bytes, chunk_chars;
	TI18NString i18n_str;

	s = in_s;
	len = in_len;
	buf = &iself->fBuf[0];
	chars = 0;
	for(i = 0; i < in_bufsize; i++) {
		if (len <= 0)
			break;
		TI18NString_Init(&i18n_str, s, len, in_charset);
		bytes = TI18NString_CharsToBytes(&i18n_str, JSSTRINGINFO_CHUNK_SIZE, &chunk_chars, slim_nil);
		if (bytes == 0)
			break;
		SLIM_SS_FORWARD(s, len, bytes);
		chars += chunk_chars;
		buf[i] = (slim_byte)bytes;
	}
	SLIM_ASSERT(len == 0);
	SLIM_ASSERT(chars <= in_len);
	if (chars > in_len)
		chars = in_len;
	iself->fChars = chars;
}

static slim_int
iTJSStringInfo_CharsToBytes(iTJSStringInfo *iself, slim_int in_chars, slim_int *out_chars)
{
	slim_int chunk, bytes, i;

	if (in_chars > iself->fChars)
		in_chars = iself->fChars;
	chunk = (in_chars >> JSSTRINGINFO_CHUNK_LOG);
	bytes = 0;
	for(i = 0; i < chunk; i++)
		bytes += iself->fBuf[i];
	*out_chars = (chunk << JSSTRINGINFO_CHUNK_LOG);
	return bytes;
}

#define TJSStringInfo_Lock(s) ((iTJSStringInfo *)slim_handle_lock((slim_handle)(s)))
#define TJSStringInfo_Unlock(s) (slim_handle_unlock((slim_handle)(s)))
#define TJSStringInfo_Locate(s) ((iTJSStringInfo *)slim_handle_locate((slim_handle)(s)))
#define TJSStringInfo_Unlocate(s) (slim_handle_unlocate((slim_handle)(s)))

static TJSStringInfo
JSStringInfo_New(slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TJSStringInfo self;
	iTJSStringInfo *iself;
	slim_int bufsize;

	bufsize = SLIM_HOWMANY(in_len, JSSTRINGINFO_CHUNK_SIZE);
	SLIM_FROM_PUSH(SLIM_JS_FROM_TJSSTRING);
	self = (TJSStringInfo)slim_handle_zeroalloc(SLIM_OFFSETOF(iTJSStringInfo, fBuf[0]) + bufsize);
	SLIM_FROM_POP();
	if (!self)
		return slim_nil;

	iself = TJSStringInfo_Lock(self);
	iTJSStringInfo_Initialize(iself, in_s, in_len, in_charset, bufsize);
	TJSStringInfo_Unlock(self);
	return self;	
}

static void
TJSStringInfo_Delete(TJSStringInfo self)
{
	slim_handle_free((slim_handle)self);
}

static slim_int
TJSStringInfo_Chars(TJSStringInfo self)
{
	slim_int chars;
	iTJSStringInfo *iself;

	iself = TJSStringInfo_Locate(self);
	chars = iself->fChars;
	TJSStringInfo_Unlocate(self);
	return chars;
}

static slim_int
TJSStringInfo_CharsToBytes(TJSStringInfo self, slim_char *in_whole_s, slim_int in_whole_len, slim_int in_chars, slim_int in_charset)
{
	iTJSStringInfo *iself;
	slim_int bytes, chars, offset_bytes;
	TI18NString i18n_str;

	iself = TJSStringInfo_Locate(self);
	bytes = iTJSStringInfo_CharsToBytes(iself, in_chars, &chars);
	SLIM_ASSERT(bytes <= in_whole_len);
	TJSStringInfo_Unlocate(self);
	in_chars -= chars;
	SLIM_SS_FORWARD(in_whole_s, in_whole_len, bytes);
	if (in_chars > 0) {
		TI18NString_Init(&i18n_str, in_whole_s, in_whole_len, in_charset);
		offset_bytes = TI18NString_CharsToBytes(&i18n_str, in_chars, slim_nil, slim_nil);
		bytes += offset_bytes;
	}
	return bytes;
}

/* JSString */

struct iTJSString_ {
	slim_int fRefCount;
	slim_int fLength;	/* bytes of string */
	TJSStringInfo fInfo;
	slim_char fString[2048];	/* variable length */
};
typedef struct iTJSString_ iTJSString;

/* function */

#define TJSString_LockX(s) ((iTJSString *)slim_vhandle_lock((slim_vhandle)(s)))
#define TJSString_UnlockX(s) (slim_vhandle_unlock((slim_vhandle)(s)))
#define TJSString_LocateX(s) ((iTJSString *)slim_vhandle_locate((slim_vhandle)(s)))
#define TJSString_UnlocateX(s) (slim_vhandle_unlocate((slim_vhandle)(s)))

TJSString
JSString_NewSS(slim_char *in_s, slim_int in_l)
{
	TJSString obj;
	iTJSString *iobj;
	slim_char *s;

	SLIM_FROM_PUSH(SLIM_JS_FROM_TJSSTRING);
	obj = (TJSString)slim_vhandle_alloc(SLIM_OFFSETOF(iTJSString, fString[0]) + in_l + 1);
	SLIM_FROM_POP();
	if (!obj)
		return slim_nil;
	iobj = TJSString_LocateX(obj);
	iobj->fRefCount = 1;
	iobj->fLength = in_l;
	iobj->fInfo = slim_nil;
	s = &iobj->fString[0];
	if (in_s){
		slim_memcpy(s, in_s, in_l);
		s[in_l] = 0;
	}else{
		slim_memset(s, 0, in_l + 1);
	}
	TJSString_UnlocateX(obj);
	return obj;
}

TJSString
JSString_NewSSSS(slim_char *in_s1, slim_int in_l1, slim_char *in_s2, slim_int in_l2)
{
	TJSString obj;
	iTJSString *iobj;
	slim_char *s;
	slim_int len;

	len = in_l1 + in_l2;
	SLIM_FROM_PUSH(SLIM_JS_FROM_TJSSTRING);
	obj = (TJSString)slim_vhandle_alloc(SLIM_OFFSETOF(iTJSString, fString[0]) + len + 1);
	SLIM_FROM_POP();
	if (!obj)
		return slim_nil;
	iobj = TJSString_LocateX(obj);
	iobj->fRefCount = 1;
	iobj->fLength = len;
	iobj->fInfo = slim_nil;
	s = &iobj->fString[0];
	slim_memcpy(s, in_s1, in_l1);
	slim_memcpy(s + in_l1, in_s2, in_l2);
	s[len] = 0;
	TJSString_UnlocateX(obj);
	return obj;
}

slim_bool
TJSString_FormatReserve(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_len)
{
	slim_int sz;

	sz = SLIM_OFFSETOF(iTJSString, fString[0]) + inout_cookie->fOffset + in_len + 1;
					/* One byte for C string terminator is always reserved. */
	if (sz > inout_cookie->fBufLen){
		TJSString_Unlock(self);
		sz = SLIM_MAX(sz, inout_cookie->fBufLen + inout_cookie->fIncrement);
		if (!slim_vhandle_realloc((slim_vhandle)self, sz)){
			inout_cookie->fBuf = TJSString_Lock(self);
			return slim_false;
		}
		inout_cookie->fBufLen = slim_vhandle_size((slim_vhandle)self);
		inout_cookie->fBuf = TJSString_Lock(self);
	}
	return slim_true;
}

/* API */

TJSString
JSString_NewCS(slim_char *in_s)
{
	return JSString_NewSS(in_s, slim_strlen(in_s));
}

TJSString
JSString_NewTS(TString in_ts)
{
	TJSString js;
	slim_char *s;

	s = TString_Lock(in_ts);
	js = JSString_NewSS(s, slim_strlen(s));
	TString_Unlock(in_ts);
	return js;
}

TJSString
JSString_NewUS(TURLString in_us)
{
	TJSString js;
	slim_char *s;

	s = TURLString_Lock(in_us);
	js = JSString_NewSS(s, TURLString_Length(in_us));
	TURLString_Unlock(in_us);
	return js;
}

TJSString
JSString_NewFS(TFixedString in_fs)
{
	TJSString js;
	slim_char *s;

	s = TFixedString_Lock(in_fs);
	js = JSString_NewSS(s, TFixedString_Length(in_fs));
	TFixedString_Unlock(in_fs);
	return js;
}

TJSString
JSString_NewJS(TJSString in_js)
{
#ifdef JS_CONFIG_TJSSTRING_SHARE
	iTJSString *iobj;

	iobj = TJSString_LocateX(in_js);
	iobj->fRefCount++;
	TJSString_UnlocateX(in_js);
	return in_js;
#else
	return TJSString_Duplicate(in_js);
#endif
}

TJSString
TJSString_Duplicate(TJSString self)
{
	TJSString js;
	slim_char *s;
	slim_int len;

	s = TJSString_Lock(self);
	len = TJSString_Length(self);
	js = JSString_NewSS(s, len);
	TJSString_Unlock(self);
	return js;
}

slim_int
TJSString_GetRefCount(TJSString self)
{
	iTJSString *iself;
	slim_int count;

	iself = TJSString_LocateX(self);
	count = iself->fRefCount;
	TJSString_UnlocateX(self);
	return count;
}

void
TJSString_SetRefCount(TJSString self, slim_int in_c)
{
	iTJSString *iself;

	iself = TJSString_LocateX(self);
	iself->fRefCount = in_c;
	TJSString_UnlocateX(self);
}

slim_int
TJSString_Use(TJSString self, slim_int in_c)
{
	iTJSString *iself;
	slim_int count;
	TJSStringInfo info;

	iself = TJSString_LocateX(self);
	count = iself->fRefCount += in_c;
	info = iself->fInfo;
	TJSString_UnlocateX(self);
	if (count <= 0) {
		SLIM_ASSERT(count == 0);
		if (info)
			TJSStringInfo_Delete(info);
		slim_vhandle_free((slim_vhandle)self);
	}
	return count;
}

slim_char *
TJSString_Lock(TJSString self)
{
	iTJSString *iself;

	iself = TJSString_LockX(self);
	return &iself->fString[0];
}

slim_char *
TJSString_Locate(TJSString self)
{
	iTJSString *iself;

	iself = TJSString_LocateX(self);
	return &iself->fString[0];
}

slim_int
TJSString_Length(TJSString self)
{
	iTJSString *iself;
	slim_int l;

	iself = TJSString_LocateX(self);
	l = iself->fLength;
	TJSString_UnlocateX(self);
	return l;
}

slim_int
TJSString_SetLengthX(TJSString self, slim_int in_len)
{
	iTJSString *iself;

	iself = TJSString_LocateX(self);
	iself->fLength = in_len;
	TJSString_UnlocateX(self);
	return in_len;
}

/* i18n related */

slim_bool
TJSString_MakeI18NInfo(TJSString self, slim_int in_charset)
{
	iTJSString *iself;
	slim_char *s;
	slim_int len;
	TJSStringInfo info;

	iself = TJSString_LocateX(self);
	info = iself->fInfo;
	len = iself->fLength;
	TJSString_UnlocateX(self);
	if (info)
		return slim_true;
	if (len < JS_CONFIG_MAKE18NINFO_THRESHOLD)
		return slim_true;
	iself = TJSString_LockX(self);
	s = &iself->fString[0];
	info = JSStringInfo_New(s, len, in_charset);
	iself->fInfo = info;
	TJSString_UnlockX(self);
	return info ? slim_true : slim_false;
}

slim_int
TJSString_I18NChars(TJSString self, slim_int in_charset)
{
	iTJSString *iself;
	TJSStringInfo info;
	slim_char *s;
	slim_int len, chars;

	iself = TJSString_LocateX(self);
	info = iself->fInfo;
	len = iself->fLength;
	TJSString_UnlocateX(self);
	if (info)
		return TJSStringInfo_Chars(info);
	s = TJSString_Locate(self);
	chars = CharSet_StringChars(s, len, in_charset);
	TJSString_Unlocate(self);
	return chars;
}

void
TJSString_I18NCharToOfflen(TJSString self, slim_int in_char_index, slim_int in_charset, slim_int *out_off, slim_int *out_bytes)
{
	TI18NCharLenInfo charlen_info;
	iTJSString *iself;
	TJSStringInfo info;
	slim_char *s;
	slim_int len, off, bytes;

	if (in_char_index < 0) {
		*out_off = *out_bytes = 0;
		return;
	}
	iself = TJSString_LockX(self);
	info = iself->fInfo;
	s = &iself->fString[0];
	len = iself->fLength;
	if (info) {
		off = TJSStringInfo_CharsToBytes(info, s, len, in_char_index, in_charset);
	} else {
		TI18NCharLenInfo_Init(&charlen_info, in_charset);
		off = TI18NCharLenInfo_CharsToBytes(&charlen_info, s, len, in_char_index);
		if (off == SLIM_E_NOTFOUND) {
			*out_off = *out_bytes = 0;
			TJSString_UnlockX(self);
			return;
		}
	}
	SLIM_SS_FORWARD(s, len, off);
	bytes = slim_i18n_charlen(s, len, in_charset);
	*out_off = off;
	*out_bytes = bytes;
	TJSString_UnlockX(self);
}

TJSString
JSString_NewI18NSubString(TJSString self, slim_int in_start_char_index, slim_int in_end_char_index, slim_int in_charset)
{
	TI18NCharLenInfo charlen_info;
	iTJSString *iself;
	TJSString result;
	TJSStringInfo info;
	slim_char *whole_s;
	slim_int whole_len, start_off, end_off, len;

	if (in_start_char_index < 0)
		in_start_char_index = 0;

	iself = TJSString_LockX(self);
	info = iself->fInfo;
	whole_s = &iself->fString[0];
	whole_len = iself->fLength;
	if (info) {
		start_off = TJSStringInfo_CharsToBytes(info, whole_s, whole_len, in_start_char_index, in_charset);
		if (in_end_char_index > in_start_char_index) {
			end_off = TJSStringInfo_CharsToBytes(info, whole_s, whole_len, in_end_char_index, in_charset);
		} else {
			end_off = start_off;
		}
	} else {
		TI18NCharLenInfo_Init(&charlen_info, in_charset);
		start_off = TI18NCharLenInfo_CharsToBytes(&charlen_info, whole_s, whole_len, in_start_char_index);
		if (start_off == SLIM_E_NOTFOUND) {
			goto not_found;
		}
		if (in_end_char_index > in_start_char_index) {
			end_off = TI18NCharLenInfo_CharsToBytes(&charlen_info, whole_s + start_off, whole_len - start_off, in_end_char_index - in_start_char_index);
			if (end_off == SLIM_E_NOTFOUND) {
				goto not_found;
			}
			end_off += start_off;
		} else {
			end_off = start_off;
		}
	}
	len = end_off - start_off;
	SLIM_ASSERT(len >= 0);
	if (len < 0)
		len = 0;
	result = JSString_NewSS(whole_s + start_off, len);
	TJSString_UnlockX(self);
	return result;

not_found:
	result = JSString_NewSS(whole_s, 0);
	TJSString_UnlockX(self);
	return result;
}

struct TJSStringIterator_ {
	slim_int fChunkChars;
	slim_int fChunkBytes;
	slim_int fChars;
	slim_int fBytes;
};
typedef struct TJSStringIterator_ TJSStringIterator;

static slim_bool
TJSString_BytesToChars(TJSString self, slim_int in_bytes, slim_int in_charset,
	TJSStringIterator *inout_iterator, slim_int *out_chars)
{
	iTJSString *iself;
	TJSStringInfo info;
	iTJSStringInfo *iinfo;
	TI18NCharLenInfo charlen_info;
	slim_char *s, *bytes_ptr;
	slim_int len, i, chunk, charlen;

	iself = TJSString_LocateX(self);
	info = iself->fInfo;
	s = &iself->fString[0];
	len = iself->fLength;
	bytes_ptr = s + in_bytes;

	if (info) {
		iinfo = TJSStringInfo_Locate(info);
		i = inout_iterator->fChunkChars >> JSSTRINGINFO_CHUNK_LOG;
		chunk = (iinfo->fChars >> JSSTRINGINFO_CHUNK_LOG);
		for(; i < chunk; i++) {
			if (inout_iterator->fChunkBytes + iinfo->fBuf[i] > in_bytes) {
				break;
			}
			inout_iterator->fChunkBytes += iinfo->fBuf[i];
			inout_iterator->fChunkChars += JSSTRINGINFO_CHUNK_SIZE;
		}
		TJSStringInfo_Unlocate(info);
		if (inout_iterator->fChars < inout_iterator->fChunkChars) {
			inout_iterator->fChars = inout_iterator->fChunkChars;
			inout_iterator->fBytes = inout_iterator->fChunkBytes;
		} else {
			SLIM_ASSERT(inout_iterator->fBytes >= inout_iterator->fChunkBytes);
		}
	}
	SLIM_SS_FORWARD(s, len, inout_iterator->fBytes);
	if (s == bytes_ptr) {
		TJSString_UnlocateX(self);
		*out_chars = inout_iterator->fChars;
		return slim_true;
	}
	TI18NCharLenInfo_Init(&charlen_info, in_charset);
	while (s < bytes_ptr) {
		charlen = slim_i18n_fastcharlen(s, len, &charlen_info);
		if (charlen == 0) {
			SLIM_TRACE();
			break;
		}
		charlen = SLIM_ABS(charlen);
		SLIM_SS_FORWARD(s, len, charlen);
		inout_iterator->fBytes += charlen;
		inout_iterator->fChars++;
	}
	if (s == bytes_ptr) {
		TJSString_UnlocateX(self);
		*out_chars = inout_iterator->fChars;
		return slim_true;
	}
	/* invalid position */
	if (s > bytes_ptr) {
		*out_chars = inout_iterator->fChars - 1;
	} else {
		*out_chars = inout_iterator->fChars;
	}
	TJSString_UnlocateX(self);
	return slim_false;
}

slim_int
TJSString_IndexOf(TJSString self, TJSString in_str, slim_int in_pos, slim_int in_charset)
{
	iTJSString *iself;
	slim_split_ss ss[2];
	slim_char *whole_s, *pattern_s;
	slim_int whole_len, pattern_len, pos_off, bytes, chars;
	slim_bool found, valid;
	TJSStringIterator iterator;

	if (in_pos < 0)
		in_pos = 0;
	TJSString_I18NCharToOfflen(self, in_pos, in_charset, &pos_off, &bytes);

	iself = TJSString_LocateX(self);
	whole_s = &iself->fString[0];
	whole_len = iself->fLength;
	SLIM_SPLIT_SS_SET(ss[0], whole_s, whole_len);
	/* skip first pos characters */
	SLIM_SS_FORWARD(ss[0].s, ss[0].len, pos_off);
	slim_memset(&iterator, 0, sizeof(TJSStringIterator));

	pattern_len = TJSString_Length(in_str);
	if (pattern_len == 0) {
		valid = TJSString_BytesToChars(self, ss[0].s - whole_s, in_charset, &iterator, &chars);
		SLIM_ASSERT(valid);
		TJSString_UnlocateX(self);
		return chars;
	}
	pattern_s = TJSString_Locate(in_str);
	while(ss[0].len > 0) {
		found = slim_splbefore_str2(&ss[0], pattern_s, pattern_len);
		if (!found) {
			break;
		}
		valid = TJSString_BytesToChars(self, ss[0].s - whole_s, in_charset, &iterator, &chars);
		if (valid) {
			TJSString_Unlocate(in_str);
			TJSString_UnlocateX(self);
			return chars;
		}
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}
	TJSString_Unlocate(in_str);
	TJSString_UnlocateX(self);
	return -1;
}

/* format */

void
TJSString_StartFormat(TJSString self, TJSStringFormatCookie *out_cookie)
{
	iTJSString *iself;

	out_cookie->fBufLen = slim_vhandle_size((slim_vhandle)self);
	out_cookie->fBuf = TJSString_Lock(self);
	out_cookie->fIncrement = SLIM_MEMORY_BSIZE / 2 - 8;	/* this is a magic... */
	out_cookie->fOffset = TJSString_Length(self);
	iself = TJSString_LocateX(self);
	if (iself->fInfo)
		TJSStringInfo_Delete(iself->fInfo);
	iself->fInfo = slim_nil;
	TJSString_UnlocateX(self);
}

slim_int
TJSString_EndFormat(TJSString self, TJSStringFormatCookie *in_cookie)
{
	iTJSString *iself;

	in_cookie->fBuf[in_cookie->fOffset] = SLIM_C('\0');
	TJSString_Unlock(self);
	iself = TJSString_LocateX(self);
	iself->fLength = in_cookie->fOffset;
	TJSString_UnlocateX(self);
	slim_vhandle_realloc((slim_vhandle)self, SLIM_OFFSETOF(iTJSString, fString[0]) + in_cookie->fOffset + 1);
	return in_cookie->fOffset;
}

slim_bool
TJSString_FormatInt(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_n)
{
	slim_int format_len = slim_format_int(slim_nil, in_n);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_int(inout_cookie->fBuf + inout_cookie->fOffset, in_n);
	return slim_true;
}

slim_bool
TJSString_FormatIntX(TJSString self, TJSStringFormatCookie *inout_cookie, slim_word in_n, slim_int in_radix, slim_char in_padding, slim_int in_min_width, slim_bool in_upper)
{
	slim_int format_len = slim_format_uintX(
		slim_nil, in_n, in_radix, in_padding, in_min_width, in_upper);
	
	if (!TJSString_FormatReserve(self, inout_cookie, format_len)) {
		return slim_false;
	}
	
	inout_cookie->fOffset += slim_format_uintX(
		inout_cookie->fBuf + inout_cookie->fOffset,
		in_n, in_radix, in_padding, in_min_width, in_upper);
	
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
TJSString_FormatWChar(TJSString self, TJSStringFormatCookie *inout_cookie, slim_wchar in_c,
					slim_int in_charset)
{
	slim_i18n_mbsinfo mbsinfo;
	slim_i18n_getmbsinfo(&mbsinfo, in_charset);
	if (!TJSString_FormatReserve(self, inout_cookie, SLIM_I18N_MBCHAR_MAXLEN))
		return slim_false;
	inout_cookie->fOffset += slim_i18n_writewchar(in_c, inout_cookie->fBuf + inout_cookie->fOffset, SLIM_I18N_MBCHAR_MAXLEN, &mbsinfo);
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
TJSString_FormatCS(TJSString self, TJSStringFormatCookie *inout_cookie, slim_char *in_s)
{
	slim_int format_len = slim_format_cs(slim_nil, in_s);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_cs(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TJSString_FormatTS(TJSString self, TJSStringFormatCookie *inout_cookie, TString in_s)
{
	slim_int format_len = slim_format_ts(slim_nil, in_s);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_ts(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TJSString_FormatFS(TJSString self, TJSStringFormatCookie *inout_cookie, TFixedString in_s)
{
	slim_int format_len = slim_format_fs(slim_nil, in_s);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_fs(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TJSString_EqualJS(TJSString self, TJSString in_s)
{
	slim_bool result;
	if (self == in_s)
		return slim_true;
	result = slim_ss_streq_ss(TJSString_Locate(self), TJSString_Length(self), TJSString_Locate(in_s), TJSString_Length(in_s));
	TJSString_Unlocate(self);
	TJSString_Unlocate(in_s);
	return result;
}

slim_bool
TJSString_EqualCS(TJSString self, slim_char *in_s)
{
	slim_bool result;
	result = slim_ss_streq_cs(TJSString_Locate(self), TJSString_Length(self), in_s);
	TJSString_Unlocate(self);
	return result;
}

slim_bool
TJSString_IEqualCS(TJSString self, slim_char *in_s)
{
	slim_bool result;
	result = slim_ss_istreq_cs(TJSString_Locate(self), TJSString_Length(self), in_s);
	TJSString_Unlocate(self);
	return result;
}

slim_bool
TJSString_EqualTS(TJSString self, TString in_s)
{
	slim_bool result;
	result = slim_ss_streq_cs(TJSString_Locate(self), TJSString_Length(self),
		TString_Locate(in_s));
	TJSString_Unlocate(self);
	TString_Unlocate(in_s);
	return result;
}

slim_bool
TJSString_FormatJS(TJSString self, TJSStringFormatCookie *inout_cookie, TJSString in_s)
{
	slim_int format_len = slim_format_js(slim_nil, in_s);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += slim_format_js(inout_cookie->fBuf + inout_cookie->fOffset, in_s);
	return slim_true;
}

slim_bool
TJSString_FormatEscape(TJSString in_ts, TJSStringFormatCookie *inout_cookie, slim_int in_c)
{
	slim_char s[2];
	s[0] = (slim_char)slim_toupper(js_itoc((in_c >> 4) & 15));
	s[1] = (slim_char)slim_toupper(js_itoc(in_c & 15));
	return TJSString_FormatSS(in_ts, inout_cookie, s, 2);
}

slim_bool
TJSString_FormatTJSValue(TJSString self, TJSStringFormatCookie *inout_cookie, TJSValue *in_v)
{
	slim_int format_len = js_format_jsvalue(slim_nil, in_v);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += js_format_jsvalue(inout_cookie->fBuf + inout_cookie->fOffset, in_v);
	return slim_true;
}

slim_bool
TJSString_FormatTJSTokenX(TJSString self, TJSStringFormatCookie *inout_cookie, TJSToken *in_token)
{
	slim_int format_len = js_format_jstoken(slim_nil, in_token);
	if (!TJSString_FormatReserve(self, inout_cookie, format_len))
		return slim_false;
	inout_cookie->fOffset += js_format_jstoken(inout_cookie->fBuf + inout_cookie->fOffset, in_token);
	return slim_true;
}

#ifdef JS_CONFIG_CONSOLE
slim_bool
TJSString_FormatTJSRegArray(TJSString self, TJSStringFormatCookie *inout_cookie, TJSRegArray *in_reg)
{
	slim_int i;

	for(i = 0; i < TJSRegArray_Length(in_reg); i++) {
		TJSString_FormatInt(self, inout_cookie, i);
		TJSString_FormatCS(self, inout_cookie, SLIM_T(":"));
		TJSString_FormatTJSValue(self, inout_cookie, TJSRegArray_LockItem(in_reg, i));
		TJSRegArray_UnlockItem(in_reg, i);
		TJSString_FormatCS(self, inout_cookie, SLIM_T(" "));
	}
	return slim_true;
}
#endif

slim_int
TJSString_CollateJS(TJSString in_s, TJSString in_t, slim_int in_charset)
{
	slim_int c, s_len, t_len;
	slim_char *s, *t;

	s = TJSString_Locate(in_s);
	s_len = TJSString_Length(in_s);
	t = TJSString_Locate(in_t);
	t_len = TJSString_Length(in_t);
	c = CharSet_Collate(s, s_len, t, t_len, in_charset);
	TJSString_Unlocate(in_s);
	TJSString_Unlocate(in_t);
	return c;
}

/* FixedString */

TFixedString
FixedString_NewJS(TJSString in_js)
{
	TFixedString fs;
	slim_char *s;
	slim_int s_len;

	s = TJSString_Lock(in_js);
	s_len = TJSString_Length(in_js);
	fs = FixedString_NewSS(s, s_len);
	TJSString_Unlock(in_js);
	return fs;
}

TFixedString
FixedString_NewUint(slim_word in_i)
{
	slim_char buf[10];
	slim_int l;

	l = slim_format_uint(buf, in_i);
	return FixedString_NewSS(buf, l);
}

TFixedString
FixedString_NewTJSValue(TJSValue *in_v)
{
	slim_char *str, buf[64];	/* for double and nameproc */
	slim_int i, len;
	TFixedString fs;

	i = TJSValue_Type(in_v);
	switch(i) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_CCODE:
	case JS_PRM_FUNCTION:
		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		fs = FixedString_NewSS(JSPRM_GetItemName(i), JSPRM_GetItemNameLen(i));
		SLIM_FROM_POP();
		return fs;
	case JS_PRM_OBJECT:
		slim_memcpy(buf, SLIM_T("[object "), 8);
		/* Ugh!: NameProc length */
		str = TJSObject_InvokeNameProc(TJSValue_ObjClass(in_v), TJSValue_Obj(in_v));
		len = slim_strlen(str);
		SLIM_ASSERT(len <= 50);
		if (len > 50)
			len = 50;
		slim_memcpy(buf + 8, str, len);
		buf[len + 8] = SLIM_C(']');
		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		fs = FixedString_NewSS(buf, len + 9);
		SLIM_FROM_POP();
		return fs;
	case JS_PRM_DOUBLE:
		len = js_double_tostring(TJSValue_Double(in_v), 10, buf);
		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		fs = FixedString_NewSS(buf, len);
		SLIM_FROM_POP();
		return fs;
	case JS_PRM_INT:
		len = slim_format_int(buf, TJSValue_Int(in_v));
		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		fs = FixedString_NewSS(buf, len);
		SLIM_FROM_POP();
		return fs;
	case JS_PRM_BOOL:
		str = TJSValue_Bool(in_v) ? SLIM_TKNAM_JSTOKEN_true : SLIM_TKNAM_JSTOKEN_false;
		break;
	case JS_PRM_STRING:
	{
		TJSString string;

		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		string = TJSValue_JS(in_v);
		fs = FixedString_NewSS(TJSString_Lock(string), TJSString_Length(string));
		SLIM_FROM_POP();
		TJSString_Unlock(string);
		return fs;
	}
	case JS_PRM_LID:
	case JS_PRM_DID:
		SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
		fs = FixedString_NewFS(TJSValue_LID(in_v));
		SLIM_FROM_POP();
		return fs;
	default:
		str = SLIM_T("[xxxxx]");
		SLIM_ASSERT(slim_false);
		break;
	}
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	fs = FixedString_NewSS(str, slim_strlen(str));
	SLIM_FROM_POP();
	return fs;
}

/* JSContainerArray */

#define TJSContainerArray_Locate(self) ((iTJSContainerArray*)slim_vhandle_locate((slim_vhandle)(self)))
#define TJSContainerArray_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))

TJSContainerArray
JSContainerArray_New(slim_int in_item_size)
{
	TJSContainerArray self;
	iTJSContainerArray *iself;

	if (in_item_size < 1)
		in_item_size = 1;

	self = (TJSContainerArray)slim_vhandle_alloc(JSCONTAINERARRAY_INITIAL_BUFFERSIZE);
	if (!self)
		return slim_nil;
	iself = TJSContainerArray_Locate(self);
	iself->fItemSize = in_item_size;
	iself->fBaseIndex = SLIM_HOWMANY(sizeof(iTJSContainerArray), in_item_size);
	iself->fRequestBufferSize = JSCONTAINERARRAY_INITIAL_BUFFERSIZE;
	TJSContainerArray_Unlocate(self);
	return self;
}

void
TJSContainerArray_Delete(TJSContainerArray self)
{
	slim_vhandle_free((slim_vhandle)self);
}

/* compo array */

slim_bool
TJSCompoArray_Initialize(TJSCompoArray *self, TJSContainerArray in_container, TJSCompoArray *in_caller)
{
	iTJSContainerArray *icontainer;
	slim_int start_index;

	icontainer = TJSContainerArray_Locate(in_container);
	if (in_caller == slim_nil) {
		start_index = icontainer->fBaseIndex;
	} else {
		start_index = in_caller->fEndIndex;
	}
	self->fContainer = in_container;
	self->fItemSize = icontainer->fItemSize;
	self->fStartIndex = start_index;
	self->fEndIndex = start_index;
	SLIM_ASSERT(self->fItemSize * self->fEndIndex <= icontainer->fRequestBufferSize);
	TJSContainerArray_Unlocate(in_container);
	return slim_true;
}

slim_int
TJSCompoArray_AppendN(TJSCompoArray *self, void *in_item, slim_int in_n)
{
	TJSContainerArray container = self->fContainer;
	iTJSContainerArray *icontainer;
	slim_int item_offset, item_size, request_size, appended_item_index;
	void *item;

	icontainer = TJSContainerArray_Locate(container);
	SLIM_ASSERT(self->fItemSize * self->fEndIndex <= icontainer->fRequestBufferSize);
	item_offset = self->fItemSize * self->fEndIndex;
	item_size = self->fItemSize * in_n;
	request_size = item_offset + item_size;
	if (icontainer->fRequestBufferSize < request_size) {
		TJSContainerArray_Unlocate(container);
		if (!(slim_vhandle_realloc((slim_vhandle)container, request_size)))
			return -1;
		icontainer = TJSContainerArray_Locate(container);
		icontainer->fRequestBufferSize = request_size;
	}
	item = (slim_byte*)icontainer + item_offset;
	slim_memcpy(item, in_item, item_size);
	TJSContainerArray_Unlocate(container);

	appended_item_index = self->fEndIndex - self->fStartIndex;
	SLIM_ASSERT(appended_item_index >= 0);
	self->fEndIndex += in_n;
	return appended_item_index;
}

void
TJSCompoArray_GetItem(TJSCompoArray *self, slim_int in_i, void *out_item)
{
	void *item;

	SLIM_ASSERT(in_i >= 0 && in_i < TJSCompoArray_Length(self));
	item = TJSCompoArray_LocateItem(self, in_i);
	slim_memcpy(out_item, item, self->fItemSize);
	TJSCompoArray_UnlocateItem(self, in_i);
}

void
TJSCompoArray_SetItem(TJSCompoArray *self, slim_int in_i, void *in_item)
{
	void *item;

	SLIM_ASSERT(in_i >= 0 && in_i < TJSCompoArray_Length(self));
	item = TJSCompoArray_LocateItem(self, in_i);
	slim_memcpy(item, in_item, self->fItemSize);
	TJSCompoArray_UnlocateItem(self, in_i);
}

slim_int
TJSCompoArray_BeginVisit(TJSCompoArray *self, slim_int in_ix, TJSCompoArrayVisit *out_visit)
{
#ifndef SLIM_CONFIG_REDUCE_MEMSET
	slim_memset(out_visit, 0, sizeof(TJSCompoArrayVisit));
#endif
	if (TJSCompoArray_Length(self) == 0)
		return 0;
	if (in_ix < 0)
		in_ix = 0;
	SLIM_ASSERT(in_ix < TJSCompoArray_Length(self));
	out_visit->fStartBuffer = TJSCompoArray_LockBuffer(self);
	return TJSCompoArray_Length(self);
}

slim_bool
TStack_Initialize(TStack *self, slim_int in_itemsize)
{
	SLIM_ASSERT(in_itemsize <= SLIM_MEMORY_BSIZE);
	self->fItemSize = (slim_short)in_itemsize;
	self->fHolderSize = (slim_short)SLIM_COLL_ROUNDUP(in_itemsize);
	self->fAllocItems = (slim_short)(SLIM_MEMORY_BSIZE / self->fHolderSize);
	self->fItems = 0;
	self->fBuffer = slim_memory_alloc(self->fAllocItems * self->fHolderSize);
	if (!self->fBuffer)
		return slim_false;
	self->fTopItem = (slim_byte*)self->fBuffer - self->fHolderSize;
	return slim_true;
}

void
TStack_Finalize(TStack *self)
{
	slim_memory_free(self->fBuffer);
	self->fAllocItems = self->fItems = 0;
}

void *
TStack_PushSpec(TStack *self, void *in_item)
{
	void *p;
	slim_int new_alloc_items;

	SLIM_ASSERT(self->fItems <= self->fAllocItems);

	if (self->fItems >= self->fAllocItems) {
		new_alloc_items = self->fAllocItems + SLIM_MEMORY_BSIZE / self->fHolderSize;
		p = slim_memory_realloc(self->fBuffer, new_alloc_items * self->fHolderSize);
		if (!p)
			return slim_nil;
		self->fAllocItems = (slim_short)new_alloc_items;
		self->fBuffer = p;
		self->fTopItem = (slim_byte*)p + self->fHolderSize * (self->fItems - 1);
	}
	self->fItems++;
	self->fTopItem += self->fHolderSize;
	slim_memcpy(self->fTopItem, in_item, self->fItemSize);
	return self->fTopItem;
}

void *
TStack_PopSpec(TStack *self)
{
	SLIM_ASSERT(self->fItems >= 1);
	self->fItems--;
	self->fTopItem -= self->fHolderSize;
	if (self->fItems <= 0)
		return slim_nil;
	return self->fTopItem;
}

void *
TStack_PeekTopSpec(TStack *self)
{
	return self->fTopItem;
}

/* opaque container list */

slim_bool
TJSOpaqueContainerList_Initialize(TJSOpaqueContainerList *self)
{
	slim_bool b;
	SLIM_FROM_PUSH(SLIM_JS_FROM_TJSLISTCONTAINER);
	b = TOpaqueList_Initialize(&self->fBase);
	SLIM_FROM_POP();
	return b;
}

/* opaque compo list */

slim_bool
TJSOpaqueCompoList_Initialize(TJSOpaqueCompoList *self, TJSOpaqueContainerList *in_container)
{
	self->fContainer = in_container;
	self->fFirst = slim_pix_nil;
	self->fLast = slim_pix_nil;
	self->fLength = 0;
	return slim_true;
}

void
TJSOpaqueCompoList_Finalize(TJSOpaqueCompoList *self)
{
	slim_pix pix, next_pix;

	pix = self->fFirst;
	while(pix) {
		next_pix = TOpaqueList_Next(&self->fContainer->fBase, pix);
		TOpaqueList_Remove(&self->fContainer->fBase, pix);
		if (pix == self->fLast)
			break;
		pix = next_pix;
	}
	self->fContainer = slim_nil;
	self->fFirst = slim_pix_nil;
	self->fLast = slim_pix_nil;
	self->fLength = 0;
}

slim_pix
TJSOpaqueCompoList_Append(TJSOpaqueCompoList *self, slim_opaque in_opaque)
{
	slim_pix pix;

	pix = TOpaqueList_InsertAfter(&self->fContainer->fBase, self->fLast, in_opaque);
	if (pix) {
		if (!self->fFirst)
			self->fFirst = pix;
		self->fLast = pix;
		self->fLength++;
	}
	return pix;
}

/* TJSExactTime */

void
TJSExactTime_Initialize(TJSExactTime *self)
{
	self->fFlag = SLIM_FLAG_NONE;
}

static slim_bool
TJSExactTime_SyncTime(TJSExactTime *self)
{
	slim_time start, sync;

	if (!slim_time_currenttime(&start))
		return slim_false;
	do {
		if (!slim_time_currenttime(&sync))
			return slim_false;
	} while(slim_time_cmp_equal(&start, &sync));

	self->fFlag |= JS_EXACTTIME_SYNCHRONIZED;
	self->fTime = sync;
	self->fTick = slimGetTickCount();
	return slim_true;
}

slim_bool
TJSExactTime_CurrentTime(TJSExactTime *self, slim_time *out_time)
{
	slim_time current;
	slim_int diff_sec, past_time_sec, past_tick, past_tick_sec, past_tick_msec;

	if (!(self->fFlag & JS_EXACTTIME_ADUST_TIME))
		return slim_time_currenttime(out_time);

	if (!(self->fFlag & JS_EXACTTIME_SYNCHRONIZED)) {
		if (!TJSExactTime_SyncTime(self))
			return slim_false;
		*out_time = self->fTime;
		return slim_true;
	}

	if (!slim_time_currenttime(&current))
		return slim_false;

	past_time_sec = (current.day - self->fTime.day) * SLIM_TIME_SECS_PER_DAY
		+ (current.msec - self->fTime.msec) / SLIM_TIME_MSECS_PER_SEC;
	past_tick = slimGetTickCount() - self->fTick;
	past_tick_sec = past_tick / SLIM_TIME_MSECS_PER_SEC;
	past_tick_msec = past_tick % SLIM_TIME_MSECS_PER_SEC;

	diff_sec = past_time_sec - past_tick_sec;
	if (diff_sec == 1) {
		*out_time = current;
		self->fTick -= 1000 - past_tick_msec;
	} if (diff_sec == -1) {
		current.msec += 999;
		*out_time = current;
		self->fTick += past_tick_msec + 1;
	} else if (diff_sec == 0) {
		current.msec += past_tick_msec;
		*out_time = current;
	} else {
		if (!TJSExactTime_SyncTime(self))
			return slim_false;
		*out_time = self->fTime;
	}
	return slim_true;
}
