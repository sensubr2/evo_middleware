/*
	slim_i18n.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#define SLIM_INCLUDED_FROM_I18N_C
#include <slim/libcore.h>

TCharSetInfo *
CharSetInfo_Find(slim_char *in_s, slim_int in_slen)
{
	TCharSetInfo *info;

	info = CharSetInfo_FindSS(in_s, in_slen);
	if (info)
		return info;

	/* check alias name */
	if (slim_ss_istreq_ss(in_s, in_slen, SLIM_T("x-euc-jp"), 8))
		return SLIM_TOKEN_CHSET_EUC_JP;
	if (slim_ss_istreq_ss(in_s, in_slen, SLIM_T("x-sjis"), 6))
		return SLIM_TOKEN_CHSET_Shift_JIS;
	if (slim_ss_istreq_ss(in_s, in_slen, SLIM_T("ISO8859-1"), 9))
		return SLIM_TOKEN_CHSET_ISO_8859_1;
#ifdef STB_PATCHES_224
	if (slim_ss_istreq_ss(in_s, in_slen, SLIM_T("latin1"), 6))
		return SLIM_TOKEN_CHSET_ISO_8859_1;
#endif /* STB_PATCHES_224 */	
	if (slim_ss_istreq_ss(in_s, in_slen, SLIM_T("Shift-JIS"), 9))
		return SLIM_TOKEN_CHSET_Shift_JIS;

	return slim_nil;
}

extern SLIM_ROM TMIBenumInfo cSlim_MIBenumInfo[];

slim_int
CharSetInfo_MIBenumToID(slim_int in_mibenum)
{
	slim_int i;
	for(i=0; i < SLIM_MIBENUM_INFO_NUM; i++){
		if(cSlim_MIBenumInfo[i].fMIBenum == in_mibenum)
			return cSlim_MIBenumInfo[i].fCharSetID;
	}
	return SLIM_CHARSET_UNKNOWN;
}

/*
 * I18NConverter
 */

void
I18NConverter_Initialize(TI18NConverterClass *in_class, slim_int in_arch_langset)
{
	in_class->fArchLangSet = in_arch_langset;
}

void
I18NConverter_Finalize(TI18NConverterClass *in_class)
{
}


void
TI18NConverter_Initialize(TI18NConverterClass *in_class, TI18NConverter *self)
{
	self->fClass = in_class;
	self->fGuessedCharSet = SLIM_CHARSET_UNKNOWN;
	self->fDeterminedCharSet = SLIM_CHARSET_UNKNOWN;
	self->fDeterminedLangSet = SLIM_I18N_LANGSET_ANON;
}

void
TI18NConverter_Finalize(TI18NConverter *self)
{
}

slim_int
TI18NConverter_Convert(TI18NConverter *self, void *out_p, slim_split_ss *inout_ss)
{
	if (self->fDeterminedLangSet == SLIM_I18N_LANGSET_ANON){
		return CharSet_ConvLeadingASCII(out_p, inout_ss);
	}else{
		return CharSet_Convert(out_p, inout_ss, LangSetInfo_GetArchCharSet(self->fDeterminedLangSet), self->fDeterminedCharSet);
	}
}

void
TI18NConverter_SetDeterminedCharSet(TI18NConverter *self, slim_int in_chset)
{
	slim_int langset;

	if(in_chset == SLIM_CHARSET_UNKNOWN)
		return;
	self->fDeterminedCharSet = (slim_short)in_chset;
	langset = CharSetInfo_GetLangSet(self->fDeterminedCharSet);
	if(langset == SLIM_I18N_LANGSET_UNIVERSAL || langset == SLIM_I18N_LANGSET_ANON){
		self->fDeterminedLangSet = (slim_short)self->fClass->fArchLangSet;
	}else{
		self->fDeterminedLangSet = (slim_short)langset;
	}
}

slim_int
TI18NConverter_ConvertedCharSet(TI18NConverter *self)
{
	if (self->fDeterminedLangSet == SLIM_I18N_LANGSET_ANON){
		return SLIM_CHARSET_US_ASCII;
	}else{
		return LangSetInfo_GetArchCharSet(self->fDeterminedLangSet);
	}
}


/*
 * TI18NStringIterator
 */

void
TI18NStringIterator_DoGetChar(TI18NStringIterator *self)
{
	if(TCharSetInfo_DoesUseISO2022(TI18NString_CharSetInfo(self->fString)))
		self->fReadLen = TI18NChar_ReadI18NStr_ISO2022(&self->fCurChar, self->fString, self->fOffset, &self->fISO2022Ctx);
	else
		TI18NChar_FastReadI18NStr(&self->fCurChar, self->fString, self->fOffset, &self->fReadLen);
}

slim_int
TI18NStringIterator_NextX(TI18NStringIterator *self, slim_bool in_strict)
{
	slim_int num;
	if(self->fReadLen < 0){
		if(self->fUseCharLenInfo){
			num = slim_i18n_fastcharlen(TI18NStringIterator_Ptr(self), TI18NStringIterator_Remain(self), &self->fCharLenInfo);
			self->fReadLen = SLIM_ABS(num);
		}else{
			num = TI18NStringIterator_CurChar(self)->fBytes;
		}
		if(num < 0 && in_strict){
			/* invalid multibyte sequence */
			return SLIM_E_INVAL;
		}
	}
	if(self->fReadLen == 0){
		/* incomplete multibyte character or end of string. */
		return SLIM_E_WOULDBLOCK;
	}

	self->fOffset += self->fReadLen;
	self->fLeadingChars++;
	self->fReadLen = -1;
	return SLIM_E_OK;
}

slim_int
TI18NStringIterator_Forward(TI18NStringIterator *self, slim_int in_incr, slim_int *out_incr, slim_bool in_chars, slim_bool in_strict)
{
	slim_int residual, fixed_len, chars, bytes, result, charlen;

	if(in_incr < 1){
		if(out_incr) *out_incr = 0;
		return SLIM_E_OK;
	}

	result = SLIM_E_OK;
	fixed_len = TCharSetInfo_FixedLength(TI18NString_CharSetInfo(self->fString));
	if(fixed_len > 0){
		self->fReadLen = -1;
		if(in_chars){
			bytes = in_incr * fixed_len;
		}else{
			bytes = in_incr;
		}
		bytes = SLIM_MIN(bytes, TI18NStringIterator_Remain(self));
		residual = bytes % fixed_len;
		bytes -= residual;
		self->fOffset += bytes;
		chars = bytes / fixed_len;
		self->fLeadingChars += chars;
		result = in_chars ? chars : bytes;
		if(out_incr) *out_incr = result;
		if(residual > 0){
			self->fReadLen = 0;
			result = SLIM_E_WOULDBLOCK;
		}
	}else{
		if (in_chars) {
			chars = 0;
			if (self->fUseCharLenInfo) {
				if (in_strict) {
					while (chars < in_incr) {
						charlen = slim_i18n_fastcharlen(TI18NStringIterator_Ptr(self), TI18NStringIterator_Remain(self), &self->fCharLenInfo);
						if (charlen < 0) {
							/* invalid multibyte sequence */
							result = SLIM_E_INVAL;
							break;
						}
						if (charlen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						self->fOffset += charlen;
						self->fLeadingChars++;
						chars++;
					}
				} else {
					while (chars < in_incr) {
						charlen = slim_i18n_fastcharlen(TI18NStringIterator_Ptr(self), TI18NStringIterator_Remain(self), &self->fCharLenInfo);
						if (charlen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						charlen = SLIM_ABS(charlen);
						self->fOffset += charlen;
						self->fLeadingChars++;
						chars++;
					}
				}
			} else { /* !self->fUseCharLenInfo */
				if (in_strict) {
					while (chars < in_incr) {
						charlen = TI18NStringIterator_CurChar(self)->fBytes;
						if (charlen < 0) {
							/* invalid multibyte sequence */
							result = SLIM_E_INVAL;
							break;
						}
						if (self->fReadLen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						self->fOffset += self->fReadLen;
						self->fLeadingChars++;
						chars++;
					}
				} else {
					while (chars < in_incr) {
						charlen = TI18NStringIterator_CurChar(self)->fBytes;
						if (self->fReadLen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						self->fOffset += self->fReadLen;
						self->fLeadingChars++;
						chars++;
					}
				}
			}
			if (out_incr) {
				*out_incr = chars;
			}
		} else { /* !in_char */
			bytes = 0;
			if (self->fUseCharLenInfo) {
				if (in_strict) {
					while (bytes < in_incr) {
						charlen = slim_i18n_fastcharlen(TI18NStringIterator_Ptr(self), TI18NStringIterator_Remain(self), &self->fCharLenInfo);
						if (charlen < 0) {
							/* invalid multibyte sequence */
							result = SLIM_E_INVAL;
							break;
						}
						if (charlen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						self->fOffset += charlen;
						self->fLeadingChars++;
						bytes += charlen;
					}
				} else {
					while (bytes < in_incr) {
						charlen = slim_i18n_fastcharlen(TI18NStringIterator_Ptr(self), TI18NStringIterator_Remain(self), &self->fCharLenInfo);
						if (charlen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						charlen = SLIM_ABS(charlen);
						self->fOffset += charlen;
						self->fLeadingChars++;
						bytes += charlen;
					}
				}
			} else { /* !self->fUseCharLenInfo */
				if (in_strict) {
					while (bytes < in_incr) {
						charlen = TI18NStringIterator_CurChar(self)->fBytes;
						if (charlen < 0) {
							/* invalid multibyte sequence */
							result = SLIM_E_INVAL;
							break;
						}
						if (self->fReadLen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						self->fOffset += self->fReadLen;
						self->fLeadingChars++;
						bytes += self->fReadLen;
					}
				} else {
					while (bytes < in_incr) {
						charlen = TI18NStringIterator_CurChar(self)->fBytes;
						if (self->fReadLen == 0) {
							/* incomplete multibyte character or end of string. */
							result = SLIM_E_WOULDBLOCK;
							break;
						}

						self->fOffset += self->fReadLen;
						self->fLeadingChars++;
						bytes += self->fReadLen;
					}
				}
			}
			if (out_incr) {
				*out_incr = bytes;
			}
		}
		self->fReadLen = -1;
	}
	return result;
}

/*
 * TI18NString
 */

void
TI18NString_Head(TI18NString *self, TI18NStringIterator *out_itr)
{
	out_itr->fString = self;
	out_itr->fOffset = 0;
	out_itr->fLeadingChars = 0;
	out_itr->fReadLen = -1;
	if(TCharSetInfo_DoesUseISO2022(self->fCharSetInfo)){
		out_itr->fUseCharLenInfo = slim_false;
		TISO2022Ctx_Init(&out_itr->fISO2022Ctx, TCharSetInfo_InfoToID(self->fCharSetInfo));
	}else{
		out_itr->fUseCharLenInfo = slim_true;
	}
	TI18NCharLenInfo_Init(&out_itr->fCharLenInfo, TCharSetInfo_InfoToID(self->fCharSetInfo));
}

slim_int
TI18NString_ForeachX(TI18NString *self, TI18NStrForeachProc in_proc, slim_opaque in_arg, slim_bool in_strict)
{
	slim_int result, err;
	TI18NChar one_ch;
	TI18NStringIterator itr;
	
	TI18NString_Head(self, &itr);

	while(!TI18NStringIterator_IsEnd(&itr)){
		one_ch = *TI18NStringIterator_CurChar(&itr);
		if(in_strict){
			err = TI18NStringIterator_StrictNext(&itr);
		}else{
			err = TI18NStringIterator_Next(&itr);
			if(one_ch.fBytes < 0){
				continue;
			}
		}
		if(err < 0)
			break;

		result = (*in_proc)(&one_ch, in_arg);
		if(result != SLIM_POLL_CONTINUE)
			break;
	}
	return TI18NStringIterator_Offset(&itr); /* read bytes */
}

slim_int
TI18NString_Trim(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf)
{
	slim_int bytes, err, written_len = 0;
	slim_byte *ptr;
	TI18NStringIterator itr;
	slim_byte *dst;
	if (!out_buf) {
		*out_read_len = TI18NString_Bytes(self);
		return TI18NString_Bytes(self);
	}

	TI18NString_Head(self, &itr);
	dst = out_buf;
	ptr = TI18NStringIterator_Ptr(&itr);
	while (!TI18NStringIterator_IsEnd(&itr)) {
		err = TI18NStringIterator_ForwardByBytes(&itr, TI18NStringIterator_Remain(&itr), &bytes);
		written_len += bytes;
				
		if (err == SLIM_E_INVAL) {
			if (written_len > 0) {
				slim_memcpy(dst, ptr, written_len);
				dst += written_len;
				written_len = 0;
			}
			err = TI18NStringIterator_Next(&itr);
			ptr = TI18NStringIterator_Ptr(&itr);
		}
		if (err == SLIM_E_WOULDBLOCK) {
			break;
		}
	}
	if (written_len > 0) {
		slim_memcpy(dst, ptr, written_len);
		dst += written_len;
	}
	*out_read_len = TI18NStringIterator_Offset(&itr);
	return dst - out_buf;
}

slim_int
TI18NString_CharsBytes(TI18NString *self, slim_int in_num, slim_int *out_chars, slim_int *out_bytes, slim_bool in_chars)
{
	TI18NStringIterator itr;
	TI18NString_Head(self, &itr);
	TI18NStringIterator_Forward(&itr, in_num, slim_nil, in_chars, slim_false);
	if(out_chars) *out_chars = TI18NStringIterator_Chars(&itr);
	if(out_bytes) *out_bytes = TI18NStringIterator_Offset(&itr);
	return !in_chars ? TI18NStringIterator_Chars(&itr) : TI18NStringIterator_Offset(&itr);
}

slim_int
TI18NString_Chop(TI18NString *self, slim_int *out_chars)
{
	TI18NStringIterator itr;
	TI18NString_Head(self, &itr);
	TI18NStringIterator_StrictForwardByBytes(&itr, TI18NString_Bytes(self), slim_nil);
	if(out_chars) *out_chars = TI18NStringIterator_Chars(&itr);
	return TI18NStringIterator_Offset(&itr);
}

slim_int
TI18NString_ConvertToLowerOrUpper(TI18NString *self, slim_int *out_read_len, slim_byte *out_s, slim_bool in_upper)
{
	slim_int read_len, num;
	slim_byte *ptr;
	TI18NChar ch;
	TI18NStringIterator itr;

	if(!out_s)
		return TI18NString_Bytes(self);
	ptr = out_s;
	TI18NString_Head(self, &itr);
	while(!TI18NStringIterator_IsEnd(&itr)){
		ch = *TI18NStringIterator_CurChar(&itr);
		read_len = TI18NStringIterator_ReadLen(&itr);
		if(read_len == 0)
			break;
		TI18NStringIterator_Next(&itr);
		if(ch.fBytes < 0)
			continue;
		if(in_upper)
			TI18NChar_ToUpper(&ch);
		else
			TI18NChar_ToLower(&ch);
		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &ch, num);
	}
	if(out_read_len) *out_read_len = TI18NStringIterator_Offset(&itr);
	return ptr - out_s;
}


slim_bool
TI18NString_IsASCII(TI18NString *self)
{
	TI18NStringIterator itr;
	TI18NString_Head(self, &itr);
	while(!TI18NStringIterator_IsEnd(&itr)){
		if(TI18NStringIterator_CurChar(&itr)->fType != SLIM_I18NCHAR_TYPE_ASCII)
			return slim_false;
		TI18NStringIterator_Next(&itr);
	}
	return slim_true;
}

slim_int
TI18NString_Chars(TI18NString *self)
{
	TI18NStringIterator itr;
	if(self->fChars < 0){
		TI18NString_Head(self, &itr);
		TI18NStringIterator_ForwardByBytes(&itr, self->fBytes, slim_nil);
		self->fChars = TI18NStringIterator_Chars(&itr);
	}
	return self->fChars;
}

void
TI18NString_Init(TI18NString *self, slim_byte *in_str, slim_int in_bytes, slim_int in_charset)
{
	self->fString = in_str;
	self->fBytes = in_bytes;
	self->fCharSetInfo = CharSetInfo_IDToInfo(in_charset);
	self->fChars = -1;
}


/*
 * Misc
 */

slim_int
CharSet_ConvLeadingASCII(void *out_p, slim_split_ss *inout_ss)
{
	slim_char *p, *endp;
	slim_int len;

	if (out_p == slim_nil)
		return inout_ss->len;
	p = inout_ss->s; endp = p + inout_ss->len;
	while (p < endp){
		if (!slim_isctype(p[0], SLIM_CLIB_CTYPE_PRINT|SLIM_CLIB_CTYPE_SPACE))
			break;
		p++;
	}
	len = p - inout_ss->s;
	slim_memcpy(out_p, inout_ss->s, len);
	inout_ss->len = len;
	return len;
}


/*
 * Wrapper
 */

slim_int
CharSet_ChopString2(slim_char *in_s, slim_int in_len, slim_int *out_chars, slim_int in_charset)
{
	TI18NString str;
	TI18NString_Init(&str, in_s, in_len, in_charset);
	return TI18NString_Chop(&str, out_chars);
}

slim_int
CharSet_StringChars(slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TI18NString str;
	TI18NString_Init(&str, in_s, in_len, in_charset);
	return TI18NString_Chars(&str);
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : specified-lengthened string
 */
static slim_int
CharSet_ToCharsOrBytes(slim_split_ss *inout_ss, slim_int in_until, slim_int in_charset, slim_bool in_chars)
{
	slim_int chars, bytes, result;
	TI18NString str;
	
	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_charset);
	result = TI18NString_CharsBytes(&str, in_until, &chars, &bytes, in_chars);

	inout_ss[1].s = inout_ss[0].s;
	inout_ss[1].len = bytes;
	SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, bytes);

	return result;
}

slim_int
CharSet_CharsToBytes(slim_split_ss *inout_ss, slim_int in_chars, slim_int in_charset)
{
	return CharSet_ToCharsOrBytes(inout_ss, in_chars, in_charset, slim_true);
}

slim_int
CharSet_BytesToChars(slim_split_ss *inout_ss, slim_int in_bytes, slim_int in_charset)
{
	return CharSet_ToCharsOrBytes(inout_ss, in_bytes, in_charset, slim_false);
}


/* Output
 * return outputed bytes
 * out_s: specified cased character
 */
slim_int
CharSet_ToUpperOrLower(slim_char *in_s, slim_int in_len, slim_char *out_s, slim_int in_charset, slim_bool in_upper)
{
	TI18NChar one_ch;

	TI18NChar_ReadString(&one_ch, in_s, in_len, in_charset);
	if(one_ch.fBytes < 1){
		return 0;
	}
	if(in_upper)
		TI18NChar_ToUpper(&one_ch);
	else
		TI18NChar_ToLower(&one_ch);
	if(one_ch.fBytes > 0){
		slim_memcpy(out_s, one_ch.fChar, one_ch.fBytes);
	}
	return SLIM_MAX(0, one_ch.fBytes);
}


slim_int
CharSet_ToUpper(slim_char *in_s, slim_int in_len, slim_char *out_s, slim_int in_charset)
{
	return CharSet_ToUpperOrLower(in_s, in_len, out_s, in_charset, slim_true);
}

slim_int
CharSet_ToLower(slim_char *in_s, slim_int in_len, slim_char *out_s, slim_int in_charset)
{
	return CharSet_ToUpperOrLower(in_s, in_len, out_s, in_charset, slim_false);
}

slim_int
CharSet_ChangeCase(slim_char *in_s, slim_int in_len, slim_char *out_s, slim_int in_charset, slim_bool in_upper)
{
	slim_int read_len, written_len;
	TI18NString str;

	TI18NString_Init(&str, in_s, in_len, in_charset);
	written_len = TI18NString_ConvertToLowerOrUpper(&str, &read_len, out_s, in_upper);
	return written_len;
}

slim_int
CharSet_Convert_SelfToSelf(void* out_p, slim_split_ss *inout_ss, slim_int in_charset)
{
	TI18NString str;

	if(!out_p)
		return inout_ss->len;

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_charset);
	return TI18NString_Trim(&str, &inout_ss->len, out_p);
}

slim_int
CharSet_Convert(void *out_p, slim_split_ss *inout_ss, slim_int in_to_chset, slim_int in_from_chset)
{
	slim_int to_lang, from_lang;

	to_lang = CharSetInfo_GetLangSet(in_to_chset);
	from_lang = CharSetInfo_GetLangSet(in_from_chset);
	if(to_lang == SLIM_I18N_LANGSET_ANON)
		in_to_chset = in_from_chset;
	if(from_lang == SLIM_I18N_LANGSET_ANON)
		in_from_chset = in_to_chset;
	if(in_to_chset == in_from_chset)
		return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_from_chset);
	
	return slimI18NConvertCustom(out_p, inout_ss->s, inout_ss->len, in_to_chset, in_from_chset, &inout_ss->len);
}

slim_int
CharSet_WrapClass(slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_kinsoku)
{
	if (in_len == 1 && in_s[0] <= 0x7F) {
		slim_int c0 = in_s[0];
		if (c0 == SLIM_C(' ')) {
			return SLIM_I18N_WRAP_WHITE;
		} else if (!in_kinsoku) {
			return SLIM_I18N_WRAP_LETTER;
		} else if (c0 == SLIM_C('(') || c0 == SLIM_C('[') || c0 == SLIM_C('{') ||
				   c0 == SLIM_C('\\') || c0 == SLIM_C('$')) {
			return SLIM_I18N_WRAP_NOT_EOL;
		} else if (c0 == SLIM_C(')') || c0 == SLIM_C(',') || c0 == SLIM_C(']') || c0 == SLIM_C('}') ||
				   c0 == SLIM_C('?') || c0 == SLIM_C('!') || c0 == SLIM_C('%') ||
				   c0 == SLIM_C(':') || c0 == SLIM_C(';') || c0 == SLIM_C('.')) {
			return SLIM_I18N_WRAP_NOT_BOL;
		}
	} else {
		TI18NChar ch;
		slim_int read_len;
		slim_int ucs2;
		TI18NChar_FastReadString(&ch, in_s, in_len, in_charset, &read_len);
		SLIM_ASSERT(read_len == in_len);
		if (!TI18NChar_Convert(&ch, SLIM_CHARSET_UCS_2BE)) {
			/* ugh! */
			if (in_charset != SLIM_CHARSET_UTF_8 && read_len > 1) {
				return SLIM_I18N_WRAP_WIDE_LETTER;
			} else {
				return SLIM_I18N_WRAP_LETTER;
			}
		}
		ucs2 = ((ch.fChar[0] << 8) & 0xFF00) | (ch.fChar[1] & 0x00FF);
		if (ucs2 < 0x300) {
			if (!in_kinsoku)
				return SLIM_I18N_WRAP_LETTER;
			if (ucs2 == 0x00A2) {
				return SLIM_I18N_WRAP_NOT_BOL;
			} else if (ucs2 == 0x00A3 || ucs2 == 0x00A5) {
				return SLIM_I18N_WRAP_NOT_EOL;
			} else if (ucs2 == 0x00AD || ucs2 == 0x00B0) {
				return SLIM_I18N_WRAP_WIDE_NOT_BOL;
			}
		} else if (ucs2 < 0x0370) {
			/* Combining characters */
			return SLIM_I18N_WRAP_NOT_BOL;
		} else if (ucs2 < 0x0E00) {
		} else if (ucs2 < 0x0E80) {
			/* Thai */
			if ((ucs2 != 0x0E32 && ucs2 >= 0x0E31 && ucs2 <= 0x0E3A) ||
				(ucs2 >= 0x0E47 && ucs2 <= 0x0E4E)) {
				return SLIM_I18N_WRAP_NOT_BOL;
			}
		} else if (ucs2 < 0x3000) {
			if (!in_kinsoku)
				return SLIM_I18N_WRAP_WIDE_LETTER;
			if (ucs2 == 0x2019 || ucs2 == 0x201D || ucs2 == 0x2030 ||
				ucs2 == 0x2032 || ucs2 == 0x2033 || ucs2 == 0x2103) {
				return SLIM_I18N_WRAP_WIDE_NOT_BOL;
			} else if (ucs2 == 0x2018 || ucs2 == 0x201C) {
				return SLIM_I18N_WRAP_WIDE_NOT_EOL;
			}
		} else if (ucs2 < 0xFB00) {
			/* full-width kanji */
			if (!in_kinsoku)
				return SLIM_I18N_WRAP_WIDE_LETTER;
			if (0x3001 <= ucs2 && ucs2 <= 0x3015) {
				if (ucs2 == 0x3003 || ucs2 == 0x3004 || ucs2 == 0x3006 ||
					ucs2 == 0x3007 || ucs2 == 0x3012 || ucs2 == 0x3013) {
				} else if (ucs2 == 0x3002) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				} else {
					return (ucs2 & 1) ? SLIM_I18N_WRAP_WIDE_NOT_BOL : SLIM_I18N_WRAP_WIDE_NOT_EOL;
				}
			} else if (0x3041 <= ucs2 && ucs2 <= 0x3100) {
				if (ucs2 < 0x304A) {
					return (ucs2 & 1) ? SLIM_I18N_WRAP_WIDE_NOT_BOL : SLIM_I18N_WRAP_WIDE_LETTER;
				} else if (ucs2 == 0x3063) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				} else if (ucs2 < 0x3083) {
				} else if (ucs2 < 0x3088) {
					return (ucs2 & 1) ? SLIM_I18N_WRAP_WIDE_NOT_BOL : SLIM_I18N_WRAP_WIDE_LETTER;
				} else if (ucs2 == 0x308E) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				} else if (ucs2 < 0x309B) {
				} else if (ucs2 < 0x309F) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				} else if (ucs2 < 0x30AA) {
					if (ucs2 == 0x309F) {
						return SLIM_I18N_WRAP_WIDE_LETTER;
					}
					return (ucs2 & 1) ? SLIM_I18N_WRAP_WIDE_NOT_BOL : SLIM_I18N_WRAP_WIDE_LETTER;
				} else if (ucs2 == 0x30C3) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				} else if (ucs2 < 0x30E3) {
				} else if (ucs2 < 0x30E8) {
					return (ucs2 & 1) ? SLIM_I18N_WRAP_WIDE_NOT_BOL : SLIM_I18N_WRAP_WIDE_LETTER;
				} else if (ucs2 == 0x30EE || ucs2 == 0x30F5 || ucs2 == 0x30F6 ) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				} else if (ucs2 < 0x30FB) {
				} else if (ucs2 < 0x30FF) {
					return SLIM_I18N_WRAP_WIDE_NOT_BOL;
				}
			}
			return SLIM_I18N_WRAP_WIDE_LETTER;
		} else if (ucs2 < 0xFF00) {
		} else if (ucs2 < 0xFF60) {
			if (!in_kinsoku)
				return SLIM_I18N_WRAP_WIDE_LETTER;
			/* fullwidth alphabets */
			if (ucs2 == 0xFF04 || ucs2 == 0xFF08 || ucs2 == 0xFF3B ||
				 ucs2 == 0xFF3C || ucs2 == 0xFF5B) {
				return SLIM_I18N_WRAP_WIDE_NOT_EOL;
			} else if (ucs2 == 0xFF01 || ucs2 == 0xFF05 || ucs2 == 0xFF09 ||
						ucs2 == 0xFF0C || ucs2 == 0xFF0E || ucs2 == 0xFF1A ||
						ucs2 == 0xFF1B || ucs2 == 0xFF1F || ucs2 == 0xFF3D ||
						ucs2 == 0xFF5D) {
				return SLIM_I18N_WRAP_WIDE_NOT_BOL;
			}
		} else if (ucs2 < 0xFFA0) {
			/* half-width katakana */
			if (ucs2 == 0xFF9E || ucs2 == 0xFF9F) {
				return SLIM_I18N_WRAP_NOT_BOL;
			}
			if (!in_kinsoku) {
				return (ucs2 == 0xFF60) ? SLIM_I18N_WRAP_WIDE_LETTER : SLIM_I18N_WRAP_LETTER;
			}
			if (ucs2 == 0xFF62) {
				return SLIM_I18N_WRAP_NOT_EOL;
			} else if (0xFF61 <= ucs2 && ucs2 <= 0xFF70 && ucs2 != 0xFF66) {
				return SLIM_I18N_WRAP_NOT_BOL;
			}
			return SLIM_I18N_WRAP_LETTER;
		} else {
			if (!in_kinsoku)
				return SLIM_I18N_WRAP_WIDE_LETTER;
			if (ucs2 == 0xFFE0 || ucs2 == 0xFFE1 || ucs2 == 0xFFE6) {
				return SLIM_I18N_WRAP_NOT_EOL;
			} else if (ucs2 == 0xFFE5) {
				return SLIM_I18N_WRAP_WIDE_NOT_EOL;
			}
		}
	}
	return SLIM_I18N_WRAP_LETTER;
}

void
TI18NGuessCtx_Init(TI18NGuessCtx *self, slim_int in_chset)
{
	self->fCharSet = in_chset;
	self->fCharTypeScore = 0;
	self->fValidBytes = 0;
	self->fAmbiguousBytes = 0;
	self->fInvalidBytes = 0;
}

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_CalcReliabilityInvalidBias[] = {
	255, 255, 250, 230, 190, 130, 80, 15, 1, 0
};

slim_int
CharSet_GuessCalcReliability(TI18NGuessCtx *in_ctx, slim_int in_len)
{
	slim_int valid_len, score, inval_ratio;

	valid_len = in_ctx->fValidBytes + in_ctx->fAmbiguousBytes;
	if(valid_len == 0)
		return 0;
	score = in_ctx->fCharTypeScore * 255 / valid_len;
	inval_ratio = in_ctx->fInvalidBytes * 9 / (valid_len + in_ctx->fInvalidBytes);
	return score * cSlim_CalcReliabilityInvalidBias[inval_ratio] / 255;
}

SLIM_API slim_int
CharSet_Guess(slim_int in_langset, void *in_s, slim_int in_len, slim_bool in_eof, slim_int *out_score)
{
	slim_int dummy;
	if(!out_score)
		out_score = &dummy;
	return slimI18NGuessCustom(in_langset, in_s, in_len, in_eof, out_score);
}

slim_bool
slim_i18n_init(void)
{
	LangSetInfo_Init();
	I18NCharProc_Init();
	return slimI18NInitCustom();
}

void
slim_i18n_tidy(void)
{
	slimI18NTidyCustom();
}

/*
 * TI18NChar
 */

slim_int
TI18NChar_ReadString(TI18NChar *self, slim_byte *in_s, slim_int in_len, slim_int in_charset)
{
	slim_int read_len;
	TCharSetInfo *info;
	info = CharSetInfo_IDToInfo(in_charset);
	if(TCharSetInfo_DoesUseISO2022(info)){
		TISO2022Ctx ctx;
		SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(info));
		TISO2022Ctx_Init(&ctx, in_charset);
		return TI18NChar_ReadString_ISO2022(self, in_s, in_len, in_charset, &ctx);
	}
	TI18NChar_FastReadString(self, in_s, in_len, in_charset, &read_len);
	return read_len;
}

void
TI18NChar_ToLowerOrUpper(TI18NChar *inout_ch, slim_bool in_upper)
{
	SLIM_ASSERT(inout_ch->fBytes > 0);
	if(inout_ch->fType == SLIM_I18NCHAR_TYPE_ASCII){
		if(in_upper)
			inout_ch->fChar[0] = (slim_char)slim_toupper(inout_ch->fChar[0]);
		else
			inout_ch->fChar[0] = (slim_char)slim_tolower(inout_ch->fChar[0]);
		return;
	}else if(inout_ch->fType == SLIM_I18NCHAR_TYPE_CTRL)
		return;

#ifdef SLIM_CONFIG_USE_UNICODE_CASE_MAPPING
	TI18NChar_Universal_ToLowerOrUpper(inout_ch, in_upper);
#else
	switch(CharSetInfo_GetLangSet(inout_ch->fCharSet)) {
	case SLIM_I18N_LANGSET_JAPANESE:
		if(in_upper)
			TI18NChar_Japanese_ToUpper(inout_ch);
		else
			TI18NChar_Japanese_ToLower(inout_ch);
		break;
	default:
		break;
	}
#endif
}

slim_bool
TI18NChar_Convert(TI18NChar *self, slim_int in_to_charset)
{
	slim_int len;
	slim_char buf[SLIM_I18NCHAR_MAXBUFLEN];
	slim_split_ss ss;

	if(self->fCharSet == in_to_charset)
		return slim_true;
	SLIM_SPLIT_SS_SET(ss, self->fChar, self->fBytes);
	len = CharSet_Convert(buf, &ss, in_to_charset, self->fCharSet);
	if(len < 1){
		if(self->fCharSet == SLIM_CHARSET_US_ASCII || self->fType == SLIM_I18NCHAR_TYPE_ASCII){
			buf[0] = self->fChar[0];
			len = TI18NChar_ReadString(self, buf, 1, in_to_charset);
			if(len > 0)
				return slim_true;
		}
		return slim_false;
	}else{
		len = TI18NChar_ReadString(self, buf, len, in_to_charset);
		return slim_true;
	}
}

slim_int
TI18NChar_CompareX(TI18NChar *self, TI18NChar *in_t, slim_int in_flag)
{
	slim_int code_s, code_t, i, diff_byte, diff_char;
	TI18NChar ch1, ch2;
	slim_bool ok;

	ch1 = *self;
	ch2 = *in_t;
	if(in_flag & SLIM_I18N_CMP_BY_UCS2){
		ok = TI18NChar_Convert(&ch1, SLIM_CHARSET_UCS_2BE);
		ok = ok && TI18NChar_Convert(&ch2, SLIM_CHARSET_UCS_2BE);
	} else {
		ok = TI18NChar_Convert(&ch2, ch1.fCharSet);
	}
	if (!ok) {
		return -1;
	}

	if(ch1.fBytes < 1 || ch2.fBytes < 1)
		return ch1.fBytes - ch1.fBytes;

	if (in_flag & SLIM_I18N_CMP_NOCASE) {
		TI18NChar_ToLower(&ch1);
		TI18NChar_ToLower(&ch2);
	}

	switch(CharSetInfo_GetLangSet(ch1.fCharSet)){
	case SLIM_I18N_LANGSET_JAPANESE:
		if(ch1.fBytes == 2)
			code_s = (ch1.fChar[0] << 8)|ch1.fChar[1];
		else
			code_s = ch1.fChar[0];
		if(ch2.fBytes == 2)
			code_t = (ch2.fChar[0] << 8)|ch2.fChar[1];
		else
			code_t = ch2.fChar[0];
		return code_s - code_t;
	case SLIM_I18N_LANGSET_UNIVERSAL:
	default:
		diff_char = 0;
		diff_byte = ch1.fBytes - ch2.fBytes;
		if (diff_byte != 0) {
			return diff_byte;
		}
		for (i = 0; i < ch1.fBytes && i < ch2.fBytes; i++){
			diff_char = ch1.fChar[i] - ch2.fChar[i];
			if (diff_char != 0) {
				return diff_char;
			}
		}
		SLIM_ASSERT((diff_char == 0) && (diff_byte == 0));
		return 0;
	}
}

/*
 * slim_i18n_ *
 */

slim_int
slim_i18n_charlen(slim_byte *in_s, slim_int in_len, slim_int in_charset)
{
	TI18NCharLenInfo info;
	TI18NCharLenInfo_Init(&info, in_charset);
	return slim_i18n_fastcharlen(in_s, in_len, &info);
}


void
slim_i18n_getch_any(slim_byte *in_str, slim_int in_len, TI18NChar *out_char, slim_int in_charset)
{
	TI18NChar_Init(out_char, in_charset);
	out_char->fBytes = slim_i18n_checkch_en_us_ascii(in_str, in_len, &out_char->fType);
	out_char->fChar[0] = in_str[0];
}

slim_int (slim_i18n_checkch_unknown)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_unknown(in_str, in_len, out_type);
}

void (slim_i18n_getch_unknown)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_unknown(in_str, in_len, out_char);
}

slim_int
slim_i18n_strcmpX(slim_char *in_s, slim_int in_slen, slim_int in_s_charset, slim_char *in_t, slim_int in_tlen, slim_int in_t_charset, slim_int *out_chars, slim_int in_flag)
{
	TI18NChar s_ch, t_ch;
	slim_bool ok;
	slim_split_ss s_ss, t_ss;
	slim_int diff, s_read_len, t_read_len, i, j, s_chars, t_chars;
	TCharSetInfo *s_info, *t_info;

	s_info = CharSetInfo_IDToInfo(in_s_charset);
	t_info = CharSetInfo_IDToInfo(in_t_charset);

	/* ISO-2022 is not supported */
	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(s_info));
	SLIM_ASSERT(!TCharSetInfo_DoesUseISO2022(t_info));

	SLIM_SPLIT_SS_SET(s_ss, in_s, in_slen);
	SLIM_SPLIT_SS_SET(t_ss, in_t, in_tlen);

	s_chars = t_chars = 0;
	if (in_slen == 0 || in_tlen == 0)
		goto finish;

	if((TCharSetInfo_FixedLength(s_info) == 1 && TCharSetInfo_FixedLength(t_info) == 1)
	   || (TCharSetInfo_DoesUseISO2022(s_info) || TCharSetInfo_DoesUseISO2022(t_info)) /* Ugh!: */
		){
		/* as single byte character */
		if(out_chars) *out_chars = SLIM_MIN(in_slen, in_tlen);
		return slim_ss_strcmpX_ss(in_s, in_slen, in_t, in_tlen, in_flag);
	}

	ok = slim_true;
	while(s_ss.len > 0 && t_ss.len > 0){
		TI18NChar_FastReadString(&s_ch, s_ss.s, s_ss.len, in_s_charset, &s_read_len);
		TI18NChar_FastReadString(&t_ch, t_ss.s, t_ss.len, in_t_charset, &t_read_len);
		if(s_read_len > 0 && s_ch.fBytes > 0)
			s_chars++;
		else
			ok = slim_false;
		if(t_read_len > 0 && t_ch.fBytes > 0)
			t_chars++;
		else
			ok = slim_false;

		diff = s_chars - t_chars;
		if(diff != 0)
			return diff;
		if(!ok){
			if(s_read_len < 1 || t_read_len < 1){
				/* diffing trailing bytes */
				while(s_ss.len > 0 && t_ss.len > 0){
					diff = s_ss.s[0] - t_ss.s[0];
					if(diff != 0)
						return diff;
					SLIM_SS_INC(s_ss.s, s_ss.len);
					SLIM_SS_INC(t_ss.s, t_ss.len);
				}
				goto finish;
			}
			/* skip invalid bytes */
			for(i=0,j=0; i < s_read_len && j < t_read_len;i++,j++){
				diff = s_ss.s[i] - t_ss.s[j];
				if(diff != 0)
					return diff;
			}
			diff = s_read_len - t_read_len;
			if(diff != 0)
				return diff;
			SLIM_SS_FORWARD(s_ss.s, s_ss.len, s_read_len);
			SLIM_SS_FORWARD(t_ss.s, t_ss.len, t_read_len);
			continue;
		}
		SLIM_SS_FORWARD(s_ss.s, s_ss.len, s_read_len);
		SLIM_SS_FORWARD(t_ss.s, t_ss.len, t_read_len);

		diff = TI18NChar_CompareX(&s_ch, &t_ch, in_flag);
		if(diff != 0)
			return diff;
	}

finish:	
	if(out_chars) *out_chars = s_chars;
	diff = s_ss.len - t_ss.len;
	if(in_flag & SLIM_I18N_CMP_PREFIX)
		return (diff >= 0) ? 0 : diff;
	return diff;
}

slim_int
slim_i18n_conv_length(slim_int in_max_dst_length, slim_char *in_src_str, slim_int in_src_length,
					  slim_int in_charset, slim_bool to_upper)
{
	slim_int dst_bytes, src_bytes, dst_length;
	TI18NCharLenInfo chlen_info;
	slim_char *src_str, *src_str_ends;
	slim_bool is_special_casing = slim_false;

	SLIM_ASSERT(in_src_length > 0);
	dst_length = 0;
	src_str = in_src_str;
	src_str_ends = in_src_str + in_src_length;
	TI18NCharLenInfo_Init(&chlen_info, in_charset);

	while (dst_length < in_max_dst_length) {
		src_bytes = slim_i18n_fastcharlen(src_str, src_str_ends - src_str, &chlen_info);
		if (src_bytes == 0)
			break;
		src_bytes = SLIM_ABS(src_bytes);
		is_special_casing = slim_i18n_is_special_casing(src_str, src_bytes, in_charset, to_upper);
		if (is_special_casing) {
			/* src_bytes : converted charactor length of {upper, lower} case. */
			dst_bytes = CharSet_ChangeCase(src_str, src_bytes, slim_nil, in_charset, to_upper);
		} else {
			/* same length */
			dst_bytes = src_bytes;
		}
		SLIM_ASSERT(dst_bytes > 0);
		dst_length += dst_bytes;
		src_str += src_bytes;
		if (src_str >= src_str_ends)
			break;
	}
	return (src_str - in_src_str);
}

slim_bool
slim_i18n_is_special_casing(slim_char *in_char, slim_int in_len, slim_int in_charset, slim_bool to_upper)
{
	/* will the character BYTE length be changed or not
	   when in_char is transformed into {upper,lower}case? */
	/* spec : http://unicode.org/Public/UNIDATA/SpecialCasing.txt */
	/* Ugh!: implement here... */
	return slim_false;
}


slim_bool
slim_i18n_is_ignorable(slim_char *in_s, slim_int in_bytes, slim_int in_charset)
{
	/* NF doesn't support Unicode separate character algorithm. */
	/* Therefore this function should return slim_false.        */
	return slim_false;
}

slim_bool
slim_i18n_is_cased(slim_char *in_s, slim_int in_bytes, slim_int in_charset)
{
	slim_bool is_same = slim_false;
	slim_int ucs2_bytes, up_bytes, lo_bytes;
	slim_char ucs2[SLIM_I18N_SPECIALCASING_MAXCHARS*2];
	slim_char ucs2_up[SLIM_I18N_SPECIALCASING_MAXCHARS*2], ucs2_lo[SLIM_I18N_SPECIALCASING_MAXCHARS*2];
	slim_split_ss ss;
	/* Ugh!: should check NFD at first... */
	/* D = UCD_lower(D) = UCD_upper(D) = UCD_title(D) */
	/*
		Normalization Form D (NFD). The normalization form that results from the
		canonical decomposition of a Unicode string.
		source:	http://www.unicode.org/glossary/#normalization_form_d
		spec:	http://www.unicode.org/reports/tr15/
	*/
	SLIM_SPLIT_SS_SET(ss, in_s, in_bytes);
	ucs2_bytes = CharSet_Convert(&ucs2[0], &ss, SLIM_CHARSET_UCS_2BE, in_charset);
	up_bytes = CharSet_ChangeCase(&ucs2[0], ucs2_bytes, &ucs2_up[0], SLIM_CHARSET_UCS_2BE, slim_true);
	lo_bytes = CharSet_ChangeCase(&ucs2[0], ucs2_bytes, &ucs2_lo[0], SLIM_CHARSET_UCS_2BE, slim_false);
	if (up_bytes == lo_bytes) {
		is_same = CharSet_SS_Streq_SS(&ucs2_up[0], up_bytes, &ucs2_lo[0], lo_bytes, SLIM_CHARSET_UCS_2BE);
	}

	return (is_same) ? slim_false : slim_true;
}

slim_bool
slim_i18n_is_separate_char(slim_char *in_s, slim_int in_bytes, slim_int in_charset)
{
	slim_int value, ucs2_bytes, lo;
	slim_char ucs2[4];
	slim_split_ss ss;
	slim_bool is_separate = slim_false;

	/* check character */
	SLIM_SPLIT_SS_SET(ss, in_s, in_bytes);
	ucs2_bytes = CharSet_Convert(&ucs2[0], &ss, SLIM_CHARSET_UCS_2BE, in_charset);
	if (ucs2_bytes == 2) {
		value = SLIM_PEEK_16_BE_UA(&ucs2[0]);
		lo = (value & 0xff);
		/* --Control-- */
		/* 0x0009...0x000d */
		/* --Unicode Control-- */
		/* 0x20, 0xa0, 0x1680, 0x180e, 0x2000...200a, 0x2028...2029, 0x202F, 0x205F, 0x3000 */
		/* --Standard Spaces-- */
		/* half-width space(0x20), full-width space(0x3000) */
		switch (value >> 8) {
		case 0x00:
			switch (lo) {
			case 0x20: case 0xa0:
			case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d:
				is_separate = slim_true;
				break;
			}
			break;
		case 0x16:
			if (lo == 0x80)
				is_separate = slim_true;
			break;
		case 0x18:
			if (lo == 0x0e)
				is_separate = slim_true;
			break;
		case 0x20:
			switch (lo) {
			case 0x00: case 0x01: case 0x02: case 0x03:
			case 0x04: case 0x05: case 0x06: case 0x07:
			case 0x08: case 0x09: case 0x0a:
			case 0x28: case 0x29:
			case 0x2f: case 0x5f:
				is_separate = slim_true;
				break;
			default:
				break;
			}
			break;
		case 0x30:
			if (lo == 0x00)
				is_separate = slim_true;
			break;
		default:
			is_separate = slim_false;
			break;
		}
	}
	return is_separate;
}

void
slim_i18n_find_lastchar(slim_char *in_str, slim_int in_off, slim_int in_len, slim_int in_charset,
						slim_offlen *out_offlen)
{
	TI18NCharLenInfo chlen_info;
	slim_int length, offset, bytes;
	slim_int last_offset;
	slim_byte *one_char;

	SLIM_ASSERT(in_str != slim_nil);
	SLIM_ASSERT((in_off >= 0) && (in_len >= 0));
	if (out_offlen == slim_nil)
		return;
	offset = in_off;
	length = in_len;
	if (in_len == 0)
		goto error_exit;

	if (in_charset == SLIM_CHARSET_UTF_8) {
		offset = in_off + in_len - 1;
		length = 1;
		while (offset > in_off) {
			one_char = in_str + offset;
			if ((one_char[0] & 0xC0) == 0x80) {
				/* not break point */
				offset--;
				length++;
			} else {
				/* break point */
				break;
			}
		}
	} else {
		TI18NCharLenInfo_Init(&chlen_info, in_charset);
		last_offset = offset + length;
		bytes = 0;
		while (offset + bytes < last_offset) {
			offset += bytes;
			length -= bytes;
			bytes = slim_i18n_fastcharlen(in_str + offset, length, &chlen_info);
			if (bytes == 0)
				break;
			bytes = SLIM_ABS(bytes);
		}
	}
error_exit:
	out_offlen->off = offset;
	out_offlen->len = length;
}

/*
 * ISO-2022
 */	

void
TISO2022Ctx_Init(TISO2022Ctx *self, slim_int in_charset)
{
	self->fGL = self->fGR = self->fG0 = SLIM_ISO2022_CHSET_ISO_646;
	self->fG1 = self->fG2 = self->fG3 = SLIM_ISO2022_CHSET_ISO_646;
	self->fPreSSCharSet = SLIM_ISO2022_CHSET_ISO_646;
	self->fSSxOn = self->fSSxOff = self->fIsSSxR = slim_false;

	switch(in_charset){
	case SLIM_CHARSET_ISO_2022_JP:
		self->fG1 = SLIM_ISO2022_CHSET_JISX0201_KANA;
		break;
	}
}

static slim_int
slim_i18n_iso2022_getcharset(slim_bool in_multi, slim_bool in_use96, slim_int in_code)
{
	if(in_multi){
		if(in_use96){
			return SLIM_ISO2022_CHSET_ISO_646;
		}else{
			switch(in_code){
			case 0x40: return SLIM_ISO2022_CHSET_JISX0208_1978;
			case 0x42: return SLIM_ISO2022_CHSET_JISX0208_1983;
			default: /* not supported */
				return SLIM_ISO2022_CHSET_ISO_646;
			}
		}
	}else{
		if(in_use96){
			return SLIM_ISO2022_CHSET_ISO_646;
		}else{
			switch(in_code){
			case 0x42: return SLIM_ISO2022_CHSET_ISO_646;
			case 0x4A: return SLIM_ISO2022_CHSET_JISX0201_LATIN;
			case 0x49: return SLIM_ISO2022_CHSET_JISX0201_KANA;
			default: /* not supported */
				return SLIM_ISO2022_CHSET_ISO_646;
			}
		}
	}
}

static void
slim_i18n_getch_iso2022_esc(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	slim_bool is_multi;

	TI18NChar_Init(out_char, out_char->fCharSet);

	if(in_len < 1)
		return;
	if(in_str[0] != 0x1B){
		switch(in_str[0]){
		case 0x8E:
			out_char->fType = SLIM_ISO2022_SHIFT_SS2R;
			break;
		case 0x8F:
			out_char->fType = SLIM_ISO2022_SHIFT_SS2R;
			break;
		case 0x0F:
			out_char->fType = SLIM_ISO2022_SHIFT_SI;
			break;
		case 0x0E:
			out_char->fType = SLIM_ISO2022_SHIFT_SO;
			break;
		}
		num = 1;
		SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
		return;
	}
	if(in_len < 2)
		return;
	if(in_str[1] == 0x22){
		out_char->fType = SLIM_ISO2022_SHIFT_LS1R;
		num = 2;
		SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
		return;
	}else if(in_str[1] == 0x24){
		if(in_len < 3)
			return;
		if((in_str[2] & 0xF0) != 0x20){
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_ESC_G0;
			out_char->fSubType = slim_i18n_iso2022_getcharset(slim_true, slim_false, in_str[2]);
			num = 3;
			SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
			return;
		}
		if(in_len < 4)
			return;
		is_multi = slim_true;
	}else{ 
		is_multi = slim_false;
	}

	if((in_str[is_multi ? 2:1] & 0xF0) == 0x20){
		if(in_len < 3)
			return;
		switch(in_str[is_multi ? 2:1] & ~0xF4){
		case 8:
			if(in_str[is_multi ? 2:1] & 0x04){
				/* illegal escape sequence */
				out_char->fBytes = is_multi ? -2:-1;
				return;
			}
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_ESC_G0;
			break;
		case 9:
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_ESC_G1;
			break;
		case 10:
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_ESC_G2;
			break;
		case 11:
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_ESC_G3;
			break;
		default:
			/* illegal escape sequence */
			out_char->fBytes = is_multi ? -2:-1;
			return;
		}
		out_char->fSubType = slim_i18n_iso2022_getcharset(is_multi, in_str[is_multi ? 2:1] & 0x04, in_str[is_multi ? 3:2]);
		num = is_multi ? 4:3;
		SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
	}else{
		switch(in_str[1]){
		case 0x6E:
			out_char->fType = SLIM_ISO2022_SHIFT_LS2;
			break;
		case 0x6F:
			out_char->fType = SLIM_ISO2022_SHIFT_LS3;
			break;
		case 0x7D:
			out_char->fType = SLIM_ISO2022_SHIFT_LS2R;
			break;
		case 0x7C:
			out_char->fType = SLIM_ISO2022_SHIFT_LS3R;
			break;
		case 0x4E:
			out_char->fType = SLIM_ISO2022_SHIFT_SS2;
			break;
		case 0x4F:
			out_char->fType = SLIM_ISO2022_SHIFT_SS3;
			break;
		default:
			/* illegal escape sequence */
			out_char->fBytes = -1;
			return;
		}
		num = 2;
		SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
	}
}


void
slim_i18n_getch_iso2022(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	if(in_len < 1)
		return;
	if(in_str[0] < 0x80){
		if(in_str[0] >= 0x20){
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GL;
			num = 1;
			SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
			return;
		}

		if(in_str[0] == 0x1B || in_str[0] == 0x0E || in_str[0] == 0x0F){
			slim_i18n_getch_iso2022_esc(in_str, in_len, out_char);
			return;
		}

		out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
		num = 1;
		SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
		return;
	}else{
		if(in_str[0] >= 0xA0){
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
			num = 1;
			SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
			return;
		}

		if(in_str[0] == 0x8E || in_str[0] == 0x8F){
			slim_i18n_getch_iso2022_esc(in_str, in_len, out_char);
			return;
		}

		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
		num = 1;
		SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
		return;
	}
}	


void
slim_i18n_iso2022_make_esc(TI18NChar *inout_char)
{
	slim_bool is_multi, use96;
	slim_int code;
	if(!inout_char)
		return;
	use96 = slim_true;
	inout_char->fChar[0] = 0x1B;
	inout_char->fBytes = 0;

	if(inout_char->fType == SLIM_I18NCHAR_TYPE_ISO_SHIFT){
		switch(inout_char->fSubType){
		case SLIM_ISO2022_SHIFT_SI:
			inout_char->fChar[0] = 0x0F;
			inout_char->fBytes = 1;
			break;
		case SLIM_ISO2022_SHIFT_SO:
			inout_char->fChar[0] = 0x0E;
			inout_char->fBytes = 1;
			break;
		case SLIM_ISO2022_SHIFT_LS2:
			inout_char->fChar[1] = 0x6E;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_LS3:
			inout_char->fChar[1] = 0x6F;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_LS1R:
			inout_char->fChar[1] = 0x22;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_LS2R:
			inout_char->fChar[1] = 0x7D;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_LS3R:
			inout_char->fChar[1] = 0x7C;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_SS2:
			inout_char->fChar[1] = 0x4E;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_SS2R:
			inout_char->fChar[0] = 0x8E;
			inout_char->fBytes = 1;
			break;
		case SLIM_ISO2022_SHIFT_SS3:
			inout_char->fChar[1] = 0x4F;
			inout_char->fBytes = 2;
			break;
		case SLIM_ISO2022_SHIFT_SS3R:
			inout_char->fChar[0] = 0x8F;
			inout_char->fBytes = 1;
			break;
		default:
			break;
		}
		return;
	}

	if(inout_char->fType != SLIM_I18NCHAR_TYPE_ISO_ESC_G0
	   && inout_char->fType != SLIM_I18NCHAR_TYPE_ISO_ESC_G1
	   && inout_char->fType != SLIM_I18NCHAR_TYPE_ISO_ESC_G2
	   && inout_char->fType != SLIM_I18NCHAR_TYPE_ISO_ESC_G3 )
		return;
	   
	switch(inout_char->fSubType){
	case SLIM_ISO2022_CHSET_JISX0201_LATIN:
		is_multi = slim_false;
		use96 = slim_false;
		code = 0x4A;
		break;
	case SLIM_ISO2022_CHSET_JISX0201_KANA:
		is_multi = slim_false;
		use96 = slim_false;
		code = 0x49;
		break;
	case SLIM_ISO2022_CHSET_JISX0208_1978:
		is_multi = slim_true;
		use96 = slim_false;
		code = 0x40;
		break;
	case SLIM_ISO2022_CHSET_JISX0208_1983:
		is_multi = slim_true;
		use96 = slim_false;
		code = 0x42;
		break;
	case SLIM_ISO2022_CHSET_ISO_646:
	default:
		is_multi = slim_false;
		use96 = slim_false;
		code = 0x42;
		break;
	}

	switch(inout_char->fType){
	case SLIM_I18NCHAR_TYPE_ISO_ESC_G0:
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : 0x28);
		inout_char->fChar[2] = (slim_char)code;
		inout_char->fBytes = 3;
		break;
	case SLIM_I18NCHAR_TYPE_ISO_ESC_G1:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : (use96 ? 0x2D:0x29));
		inout_char->fChar[2] = (slim_char)(is_multi ? (use96 ? 0x2D:0x29) : code);
#else
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : 0x29);
		inout_char->fChar[2] = (slim_char)(is_multi ? 0x29 : code);
#endif
		inout_char->fChar[3] = (slim_char)(is_multi ? code : 0);
		inout_char->fBytes = is_multi ? 4:3;
		break;
	case SLIM_I18NCHAR_TYPE_ISO_ESC_G2:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : (use96 ? 0x2E:0x2A));
		inout_char->fChar[2] = (slim_char)(is_multi ? (use96 ? 0x2E:0x2A) : code);
#else
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : 0x2A);
		inout_char->fChar[2] = (slim_char)(is_multi ? 0x2A : code);
#endif
		inout_char->fChar[3] = (slim_char)(is_multi ? code : 0);
		inout_char->fBytes = is_multi ? 4:3;
		break;
	case SLIM_I18NCHAR_TYPE_ISO_ESC_G3:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : (use96 ? 0x2F:0x2B));
		inout_char->fChar[2] = (slim_char)(is_multi ? (use96 ? 0x2F:0x2B) : code);
#else
		inout_char->fChar[1] = (slim_char)(is_multi ? 0x24 : 0x2B);
		inout_char->fChar[2] = (slim_char)(is_multi ? 0x2B : code);
#endif
		inout_char->fChar[3] = (slim_char)(is_multi ? code : 0);
		inout_char->fBytes = is_multi ? 4:3;
		break;
	}
}

/*
 * TI18NPatternInfo
 */
slim_bool
TI18NPatternInfo_Initialize(TI18NPatternInfo *self, slim_int in_len)
{
	slim_int *ptr;

	SLIM_ASSERT(in_len >= 0);

	slim_memset(self, 0, sizeof(TI18NPatternInfo));
	ptr = slim_memory_alloc((in_len + 1) * sizeof(slim_int) * 2);
	if (ptr == slim_nil) {
		return slim_false;
	}
	self->fBuffer = ptr;
	self->fBufferLen = in_len + 1;
	self->fMatchBytes = ptr + in_len + 1;
	self->fMatchBytes[0] = 0;
	return slim_true;
}

slim_bool
TI18NPatternInfo_ReallocBuffer(TI18NPatternInfo *self, slim_int in_len)
{
	slim_int *ptr;

	SLIM_ASSERT(self->fBuffer != slim_nil);

	ptr = self->fBuffer;
	ptr = slim_memory_realloc(ptr, (in_len + 1) * sizeof(slim_int) * 2);
	if (ptr == slim_nil) {
		return slim_false;
	}
	self->fBuffer = ptr;
	self->fBufferLen = in_len + 1;
	self->fMatchBytes = ptr + in_len + 1;
	self->fMatchBytes[0] = 0;
	return slim_true;
}

void
TI18NPatternInfo_SetPatternStr(TI18NPatternInfo *self, slim_char *in_str, slim_int in_len, slim_int in_charset,
							   slim_int in_search_flag)
{
	slim_int l, *buffer, i, offset, bytes;
	slim_char *s;
	slim_bool match_char, ignore_case, word_search, prev_isalnum, first_isalnum;

	SLIM_ASSERT(self->fBuffer != slim_nil);
	SLIM_ASSERT(self->fBufferLen > in_len);

	ignore_case = (in_search_flag & SLIM_I18N_TEXTSEARCH_IGNORECASE);
	word_search = (in_search_flag & SLIM_I18N_TEXTSEARCH_WORD);
	first_isalnum = prev_isalnum = slim_false;

	self->fPatternStr = in_str;
	self->fPatternLen = in_len;
	self->fPatternCharSet = in_charset;
	TI18NCharLenInfo_Init(&self->fCharLenInfo, in_charset);
	self->fSearchFlag = in_search_flag;
	if (in_len <= 0) {
		return;
	}

	s = in_str;
	l = in_len;
	buffer = self->fBuffer;

	slim_memset(buffer, 0, (in_len + 1) * sizeof(slim_int));

	/* check first char */
	i = 0;
	offset = 0;
	bytes = slim_i18n_fastcharlen(s, l, &self->fCharLenInfo);
	if (bytes == 0) {
		return;
	}
	bytes = SLIM_ABS(bytes);
	if (word_search) {
		first_isalnum = prev_isalnum = (bytes == 1 && slim_isalnum(*s));
	}
	i += bytes;
	SLIM_SS_FORWARD(s, l, bytes);
	/* buffer[i] = 0; */

	while (l > 0) {
		bytes = slim_i18n_fastcharlen(s, l, &self->fCharLenInfo);
		if (bytes == 0) {
			goto init_exit;
		}
		bytes = SLIM_ABS(bytes);
		if (offset == 0 && word_search) {
			if (first_isalnum) {
				match_char = !prev_isalnum;
			} else {
				match_char = slim_true;
			}
		} else {
			match_char = slim_true;
		}
		if (match_char) {
			SLIM_ASSERT(offset <= in_len - bytes);
			if (ignore_case) {
				match_char = slim_i18n_ss_istreq_ss_ucs2(s, bytes, in_charset, &in_str[offset], bytes, in_charset, slim_nil);
			} else {
				match_char = slim_i18n_ss_streq_ss_ucs2(s, bytes, in_charset, &in_str[offset], bytes, in_charset, slim_nil);
			}
		}
		if (match_char) {
			if (word_search) {
				prev_isalnum = (bytes == 1 && slim_isalnum(*s));
			}
			i += bytes;
			SLIM_SS_FORWARD(s, l, bytes);
			offset += bytes;
			buffer[i] = offset;
		} else if (offset == 0) {
			if (word_search) {
				prev_isalnum = (bytes == 1 && slim_isalnum(*s));
			}
			i += bytes;
			SLIM_SS_FORWARD(s, l, bytes);
			/* buffer[i] = 0; */
		} else {
			offset = buffer[offset];
		}
	}

init_exit:
	/* check first char and last char */
	if (word_search) {
		if (first_isalnum) {
			self->fPatternFlag |= SLIM_I18N_PATTERN_FLAG_FIRSTCHAR_ISALNUM;
		}
		if (prev_isalnum) {
			self->fPatternFlag |= SLIM_I18N_PATTERN_FLAG_LASTCHAR_ISALNUM;
		}
	}
}

void
TI18NPatternInfo_Finalize(TI18NPatternInfo *self)
{
	if (self->fBuffer != slim_nil) {
		slim_memory_free(self->fBuffer);
	}
	slim_memset(self, 0, sizeof(TI18NPatternInfo));
}

/*
 * TI18NMatchInfo
 */
void
TI18NMatchInfo_Initialize(TI18NMatchInfo *self)
{
	slim_memset(self, 0, sizeof(TI18NMatchInfo));
}

void
TI18NMatchInfo_Finalize(TI18NMatchInfo *self)
{
	/* do nothing */
}

void
TI18NMatchInfo_ResetOffset(TI18NMatchInfo *self)
{
	self->fPatternOffset = 0;
	self->fTextLength = 0;
	self->fMatchFlag &= ~(SLIM_I18N_MATCH_FLAG_PREVCHAR_ISALNUM|SLIM_I18N_MATCH_FLAG_CHECK_EOW);
}

slim_int
TI18NMatchInfo_SearchText(TI18NMatchInfo *self, TI18NPatternInfo *in_info,
	slim_char *in_text_str, slim_int in_text_len, slim_int in_text_charset)
{
	slim_char *s, *pattern_str;
	slim_int l, pattern_len, pattern_bytes, text_bytes, offset, new_offset, pattern_charset, matched_len;
	slim_bool match_char, ignore_case, word_search, first_isalnum, prev_isalnum;

	ignore_case = in_info->fSearchFlag & SLIM_I18N_TEXTSEARCH_IGNORECASE;
	word_search = in_info->fSearchFlag & SLIM_I18N_TEXTSEARCH_WORD;
	prev_isalnum = self->fMatchFlag & SLIM_I18N_MATCH_FLAG_PREVCHAR_ISALNUM;
	first_isalnum = in_info->fPatternFlag & SLIM_I18N_PATTERN_FLAG_FIRSTCHAR_ISALNUM;
	pattern_str = in_info->fPatternStr;
	pattern_len = in_info->fPatternLen;
	pattern_charset = in_info->fPatternCharSet;
	s = in_text_str;
	l = in_text_len;
	if (self->fMatchFlag & SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR) {
		SLIM_ASSERT(self->fPatternOffset == 0);
		if (l > 0) {
			text_bytes = slim_i18n_charlen(s, l, in_text_charset);
			if (text_bytes == 0) {
				SLIM_TRACE();
				return SLIM_E_GENERIC;
			}
			text_bytes = SLIM_ABS(text_bytes);
			if (word_search) {
				prev_isalnum = (text_bytes == 1 && slim_isalnum(*s));
			}
			SLIM_SS_FORWARD(s, l, text_bytes);
			self->fMatchFlag &= ~SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR;
		} else {
			return SLIM_E_NOTFOUND;
		}
	}

	offset = self->fPatternOffset;
	matched_len = self->fTextLength;
retry:
	while (l > 0 && offset < pattern_len) {
		text_bytes = slim_i18n_charlen(s, l, in_text_charset);
		if (text_bytes == 0) {
			SLIM_TRACE();
			return SLIM_E_GENERIC;
		}
		text_bytes = SLIM_ABS(text_bytes);

		SLIM_ASSERT(pattern_len - offset > 0);
		pattern_bytes = slim_i18n_fastcharlen(&pattern_str[offset], pattern_len - offset, &in_info->fCharLenInfo);
		if (pattern_bytes == 0) {
			SLIM_TRACE();
			return SLIM_E_GENERIC;
		}
		pattern_bytes = SLIM_ABS(pattern_bytes);

		if (offset == 0 && word_search) {
			if (first_isalnum) {
				match_char = !prev_isalnum;
			} else {
				match_char = slim_true;
			}
		} else {
			match_char = slim_true;
		}
		if (match_char) {
			SLIM_ASSERT(offset <= pattern_len - pattern_bytes);
			if (ignore_case) {
				match_char = slim_i18n_ss_istreq_ss_ucs2(s, text_bytes, in_text_charset, &pattern_str[offset], pattern_bytes, pattern_charset, slim_nil);
			} else {
				match_char = slim_i18n_ss_streq_ss_ucs2(s, text_bytes, in_text_charset, &pattern_str[offset], pattern_bytes, pattern_charset, slim_nil);
			}
		}
		if (match_char) {
			if (word_search) {
				prev_isalnum = (text_bytes == 1 && slim_isalnum(*s));
			}
			matched_len += text_bytes;
			SLIM_SS_FORWARD(s, l, text_bytes);
			offset += pattern_bytes;
			in_info->fMatchBytes[offset] = matched_len;
		} else if (offset == 0) {
			if (word_search) {
				prev_isalnum = (text_bytes == 1 && slim_isalnum(*s));
			}
			SLIM_SS_FORWARD(s, l, text_bytes);
			matched_len = 0;
		} else {
			new_offset = in_info->fBuffer[offset];
			SLIM_ASSERT(new_offset != offset);
			offset = new_offset;
			matched_len = in_info->fMatchBytes[offset];
		}
	}
	self->fPatternOffset = offset;
	self->fTextLength = matched_len;
	if (prev_isalnum) {
		self->fMatchFlag |= SLIM_I18N_MATCH_FLAG_PREVCHAR_ISALNUM;
	} else {
		self->fMatchFlag &= ~SLIM_I18N_MATCH_FLAG_PREVCHAR_ISALNUM;
	}

	if (offset == pattern_len) {
		self->fTextOffset = (s - in_text_str);
		self->fMatchFlag &= ~SLIM_I18N_MATCH_FLAG_CHECK_EOW;
		SLIM_ASSERT(!(self->fMatchFlag & SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR));
		/* check next char */
		if (word_search && (offset > 0) && (in_info->fPatternFlag & SLIM_I18N_PATTERN_FLAG_LASTCHAR_ISALNUM)) {
			if (l > 0) {
				text_bytes = slim_i18n_charlen(s, l, in_text_charset);
				if (text_bytes == 0) {
					SLIM_TRACE();
					return SLIM_E_GENERIC;
				}
				text_bytes = SLIM_ABS(text_bytes);
				/* check next char is not alnum */
				match_char = !((text_bytes == 1) && slim_isalnum(*s));
				if (!match_char) {
					new_offset = in_info->fBuffer[offset];
					SLIM_ASSERT(new_offset != offset);
					offset = new_offset;
					goto retry;
				}
			} else {
				/* traverse next element or textnode */
				self->fMatchFlag |= SLIM_I18N_MATCH_FLAG_CHECK_EOW;
			}
		}
		return SLIM_E_OK;
	}
	return SLIM_E_NOTFOUND;
}

slim_int
TI18NCharLenInfo_CharsToBytes(TI18NCharLenInfo *self, slim_char *in_s, slim_int in_len, slim_int in_chars)
{
	slim_int (*proc)(slim_char*, slim_int, slim_int*);
	slim_char *s;
	slim_int charlen, flag0, flag1, dummy;

	switch (self->fCheckType) {
	case SLIM_I18NCHARLEN_TYPE_IGNOREALL:
	case SLIM_I18NCHARLEN_TYPE_ASCII:
		return SLIM_MIN(in_len, in_chars);
	case SLIM_I18NCHARLEN_TYPE_CTYPES:
		s = in_s;
		flag0 = self->fCTypeFlags[0];
		flag1 = self->fCTypeFlags[1];
		while (in_len > 1 && in_chars > 0) {
			if (slim_i18n_isctype(s[0], flag0) && slim_i18n_isctype(s[1], flag1)) {
				SLIM_SS_FORWARD(s, in_len, 2);
			} else {
				SLIM_SS_FORWARD(s, in_len, 1);
			}
			in_chars--;
		}
		if (in_chars > 0 && in_len > 0) {
			SLIM_SS_FORWARD(s, in_len, 1);
		}
		return s - in_s;
	case SLIM_I18NCHARLEN_TYPE_ASCII_AND_CTYPES:
		s = in_s;
		flag0 = self->fCTypeFlags[0];
		flag1 = self->fCTypeFlags[1];
		while (in_len > 1 && in_chars > 0) {
			if (s[0] & 0x80) {
				if (slim_i18n_isctype(s[0], flag0) && slim_i18n_isctype(s[1], flag1)) {
					SLIM_SS_FORWARD(s, in_len, 2);
				} else {
					SLIM_SS_FORWARD(s, in_len, 1);
				}
			} else {
				SLIM_SS_FORWARD(s, in_len, 1);
			}
			in_chars--;
		}
		if (in_chars > 0 && in_len > 0) {
			SLIM_SS_FORWARD(s, in_len, 1);
		}
		return s - in_s;
	case SLIM_I18NCHARLEN_TYPE_PROC:
		s = in_s;
		proc = self->fCheckCharProc;
		while (in_len > 0 && in_chars > 0) {
			charlen = (*proc)(s, in_len, &dummy);
			SLIM_SS_FORWARD(s, in_len, charlen);
			in_chars--;
		}
		return s - in_s;
	case SLIM_I18NCHARLEN_TYPE_ASCII_AND_PROC:
		s = in_s;
		proc = self->fCheckCharProc;
		while (in_len > 0 && in_chars > 0) {
			if (s[0] & 0x80) {
				charlen = (*proc)(s, in_len, &dummy);
				SLIM_SS_FORWARD(s, in_len, charlen);
			} else {
				SLIM_SS_FORWARD(s, in_len, 1);
			}
			in_chars--;
		}
		return s - in_s;
	case SLIM_I18NCHARLEN_TYPE_CTYPES_AND_PROC:
		s = in_s;
		flag0 = self->fCTypeFlags[0];
		flag1 = self->fCTypeFlags[1];
		proc = self->fCheckCharProc;
		while (in_len > 1 && in_chars > 0) {
			if (slim_i18n_isctype(s[0], flag0) && slim_i18n_isctype(s[1], flag1)) {
				SLIM_SS_FORWARD(s, in_len, 2);
			} else {
				charlen = (*proc)(s, in_len, &dummy);
				SLIM_SS_FORWARD(s, in_len, charlen);
			}
			in_chars--;
		}
		if (in_len > 0 && in_chars > 0) {
			charlen = (*proc)(s, in_len, &dummy);
			if (charlen > 0)
				SLIM_SS_FORWARD(s, in_len, charlen);
		}
		return s - in_s;
	case SLIM_I18NCHARLEN_TYPE_ALL:
		s = in_s;
		flag0 = self->fCTypeFlags[0];
		flag1 = self->fCTypeFlags[1];
		proc = self->fCheckCharProc;
		while (in_len > 1 && in_chars > 0) {
			if (s[0] & 0x80) {
				if (slim_i18n_isctype(s[0], flag0) && slim_i18n_isctype(s[1], flag1)) {
					SLIM_SS_FORWARD(s, in_len, 2);
				} else {
					charlen = (*proc)(s, in_len, &dummy);
					SLIM_SS_FORWARD(s, in_len, charlen);
				}
			} else {
				SLIM_SS_FORWARD(s, in_len, 1);
			}
			in_chars--;
		}
		if (in_len > 0 && in_chars > 0) {
			if (s[0] & 0x80) {
				charlen = (*proc)(s, in_len, &dummy);
				if (charlen > 0)
					SLIM_SS_FORWARD(s, in_len, charlen);
			} else {
				SLIM_SS_FORWARD(s, in_len, 1);
			}
		}
		return s - in_s;
	default:
		break;
	}
	return SLIM_E_NOTFOUND;
}








