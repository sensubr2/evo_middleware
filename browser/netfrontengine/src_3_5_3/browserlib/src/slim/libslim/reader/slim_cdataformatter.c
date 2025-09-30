/*
	slim_cdataformatter.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*
 * CDATAFormatter
 */

static slim_int
CDATAFormatter_FormatUnicodeChar(slim_char *out_buf, slim_int in_code, slim_int in_to_charset)
{
	slim_split_ss ss;
	slim_byte one_char[2];
	one_char[0] = (slim_char)((in_code & 0xFF00) >> 8);
	one_char[1] = (slim_char)(in_code & 0x00FF);
	SLIM_SPLIT_SS_SET(ss, one_char, 2);
	return CharSet_Convert(out_buf, &ss, in_to_charset, SLIM_CHARSET_UTF_16BE);
}

static slim_int
TCDATAFormatter_SubstituteUnicode(TCDATAFormatter *self, slim_char *out_buf, slim_int in_code, slim_int in_to_chset)
{
	slim_char *subst_s;
	slim_int subst_len;

	if(!self->fClass->fSubstituteUnicode)
		return 0;
	if(!(*self->fClass->fSubstituteUnicode)(in_code, in_to_chset, &subst_s, &subst_len))
		return 0;
	if(out_buf)
		slim_memcpy(out_buf, subst_s, subst_len);
	return subst_len;
}

slim_int
TCDATAFormatter_ConvertUnicode(TCDATAFormatter *self, slim_char *out_buf, slim_int in_code, slim_int in_to_chset, slim_int in_flag)
{
	slim_int written_len = 0;
	TI18NChar from_ch, to_ch;
	TCharSetInfo *chset_info;

	if(in_code == 0 && !(in_flag & SLIM_CDATAFORMAT_FLAG_AllowNull)){
		return -1;
	}
	
	written_len = TCDATAFormatter_SubstituteUnicode(self, out_buf, in_code, in_to_chset);
	if(written_len > 0)
		return written_len;

	/* default treatment */
	chset_info = CharSetInfo_IDToInfo(in_to_chset);
	switch(in_code){
	case 0xA0:
		if(in_flag & SLIM_CDATAFORMAT_FLAG_NBSPToSpace){
			in_code = 0x20;
		}else if(chset_info->fLangSet != SLIM_I18N_LANGSET_WESTERN
			 && chset_info->fLangSet != SLIM_I18N_LANGSET_UNIVERSAL){
			if((in_flag & SLIM_CDATAFORMAT_FLAG_PreserveNBSP)){
				/* Ugh! may cause problem */
				if(out_buf)
					out_buf[0] = (slim_byte)in_code;
				return 1;
			}
			in_code = 0x20;
		}
		break;
	case 0x09:
		if(in_flag & SLIM_CDATAFORMAT_FLAG_PreserveTab){
			break;
		}
		/* fall through */
	case 0x0D:
	case 0x0A:
		if(in_flag & SLIM_CDATAFORMAT_FLAG_WhiteToSpace){
			in_code = 0x20;
		}
		break;
	case 0xFEFF: /* interim - mantis:0003015 */
		if (in_flag & SLIM_CDATAFORMAT_FLAG_SecurityURL) {
			/* in_code is converted by percent encording as it is.  */
			in_code = 0x2060; /* in_code = 0xFEFF; interim - mantis:0003015 */
		}
		/* fall through */
	default:
		if(in_code < 0x20 && (in_flag & SLIM_CDATAFORMAT_FLAG_CtrlToSpace)){
			in_code = 0x20;
		}else if((0x80 <= in_code && in_code < 0xA0)
			 && (in_flag & SLIM_CDATAFORMAT_FLAG_AsWindows1252)){

			/* assume as windows-1252 */
			TI18NChar_Init(&from_ch, SLIM_CHARSET_WINDOWS_1252);
			from_ch.fChar[0] = (slim_char)in_code;
			from_ch.fBytes = 1;
			from_ch.fType = SLIM_I18NCHAR_TYPE_ISO_CR;
			slim_i18n_convch_ucs_windows1252_to_ucs2be(&from_ch, &to_ch);
			if(to_ch.fBytes < 1) {
				if (in_flag & SLIM_CDATAFORMAT_FLAG_SecurityURL) { /* interim - mantis:0003015 */
					in_code = 0xFFFD;
					return CDATAFormatter_FormatUnicodeChar(out_buf, in_code, in_to_chset);
				}
				return 0;
			}
			
			in_code = slim_i18n_ucs_ucs2_to_int(&to_ch);
			written_len = TCDATAFormatter_SubstituteUnicode(self, out_buf, in_code, in_to_chset);
			if(written_len > 0)
				return written_len;
		} else if (in_flag & SLIM_CDATAFORMAT_FLAG_SecurityURL) {
			if (0xd800 <= in_code && in_code <= 0xdfff) { /* interim - mantis:0003015 */
				in_code = 0xFFFD;
				return CDATAFormatter_FormatUnicodeChar(out_buf, in_code, in_to_chset);
			} else if (0x0000 <= in_code && in_code < 0x0020) { /* interim - mantis:0003015 */
				/* in_code is converted by percent encording as it is.  */
				in_code = 0xFFFD;
				return CDATAFormatter_FormatUnicodeChar(out_buf, in_code, in_to_chset);
			}
		}
		break;
	}

	return CDATAFormatter_FormatUnicodeChar(out_buf, in_code, in_to_chset);
}

slim_bool
TCDATAFormatter_ParseReference(TCDATAFormatter *self, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int *out_code, slim_int in_flag)
{
	slim_bool found, is_strict_mode;
	if(!in_has_semicolon && (in_flag & SLIM_CDATAFORMAT_FLAG_StrictSemicolon)){
		return slim_false;
	}
	is_strict_mode = CDATAFormatter_xxMLTokenizer_IsStrictMode(in_flag);
	if(!xxMLTokenizer_ParseReference(in_s, in_len, is_strict_mode, out_code)){
		if(self->fParseReference)
			found = (*self->fParseReference)(self, in_s, in_len, in_has_semicolon, out_code, in_flag);
		else
			found = slim_false;
		if(!found)
			return slim_false;
	}
		
	if(*out_code == 0 && !(in_flag & SLIM_CDATAFORMAT_FLAG_AllowNull))
		return slim_false;

	return slim_true;
}

slim_int
TCDATAFormatter_ResolveReference(TCDATAFormatter *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int in_to_chset, slim_int in_flag)
{
	slim_int code;
	slim_int len, err;
	slim_bool is_strict_mode;

	if(self->fResolveReference)
		return (*self->fResolveReference)(self, out_buf, in_s, in_len, in_has_semicolon, in_to_chset, in_flag);
	else{
		/* default */
		if (!TCDATAFormatter_ParseReference(self, in_s, in_len, in_has_semicolon, &code, in_flag)) {
			if (TCDATAFormatter_UseEntityResolver(self)) {
				is_strict_mode = CDATAFormatter_xxMLTokenizer_IsStrictMode(in_flag);
				err = TCDATAEntityResolver_ResolveEntity(&self->fEntityResolver, in_s, in_len, is_strict_mode, out_buf, &len);
				if (err != SLIM_E_OK) {
					SLIM_ASSERT(err == SLIM_E_NOTFOUND);
					return -1;
				}
				return len;
			} else {
				return -1;
			}
		}
		return TCDATAFormatter_ConvertUnicode(self, out_buf, code, in_to_chset, in_flag);
	}
}

static slim_int
TCDATAFormatter_Format_Ref(TCDATAFormatter *self, slim_char *out_buf, slim_int in_offset, TxxMLToken *in_token, slim_int in_to_charset, slim_int in_flag)
{
	slim_int len;
	slim_bool semicolon;
	slim_char *write_ptr;

	if(out_buf)
		write_ptr = out_buf + in_offset;
	else
		write_ptr = slim_nil;

	semicolon = (in_token->fBase.fWhole.s[in_token->fBase.fWhole.len-1] == SLIM_C(';'));
	len = TCDATAFormatter_ResolveReference(self, write_ptr, in_token->u.Ref.s, in_token->u.Ref.len, semicolon, in_to_charset, in_flag);
	if(len < 1 || !write_ptr)
		return len;

	/* Ugh! should consider unicode */
	if(len == 1 && slim_iswhite(write_ptr[0])){
		if((in_flag & SLIM_CDATAFORMAT_FLAG_SqueezeWhite)
		   && self->fLastCharIsSpace){
			return 0;
		}
		self->fLastCharIsSpace = slim_true;
	}else{
		self->fLastCharIsSpace = slim_false;
	}
	return len;
}

static slim_int
TCDATAFormatter_Format_Text(TCDATAFormatter *self, slim_char *out_buf, slim_int in_offset, TxxMLToken *in_token, slim_int in_to_charset, slim_int in_from_charset, slim_int in_flag, slim_bool in_eof)
{
	slim_int written_len, code, tmp_len;
	slim_char char_buf[4], *write_ptr;
	slim_split_ss ss[2], conv_ss;
	slim_bool preserve_tab, need_chset_conv, white_to_space, ctrl_to_space, squeeze;

	if(out_buf)
		write_ptr = out_buf + in_offset;
	else
		write_ptr = slim_nil;

	need_chset_conv = (in_to_charset != in_from_charset && in_to_charset != SLIM_CHARSET_UNKNOWN && in_from_charset != SLIM_CHARSET_UNKNOWN);

	if(!(in_flag & SLIM_CDATAFORMAT_MASK_MODIFYSPACE) || !write_ptr){
		if(need_chset_conv)
			return CharSet_Convert(write_ptr, &in_token->u.Text, in_to_charset, in_from_charset);
		else{
			if(write_ptr) slim_memcpy(write_ptr, in_token->u.Text.s, in_token->u.Text.len);
			return in_token->u.Text.len;
		}
	}

	preserve_tab = (in_flag & SLIM_CDATAFORMAT_FLAG_PreserveTab);
	white_to_space = (in_flag & SLIM_CDATAFORMAT_FLAG_WhiteToSpace);
	ctrl_to_space = (in_flag & SLIM_CDATAFORMAT_FLAG_CtrlToSpace);
	squeeze = (in_flag & SLIM_CDATAFORMAT_FLAG_SqueezeWhite);

	ss[0] = in_token->u.Text;
	written_len = 0;
	while(ss[0].len > 0){
		code = ss[0].s[0];
		if(slim_iswhite(code)){
			switch(code){
			case 0x09:
				if(preserve_tab){
					break;
				}
				/* fall through */
			case 0x0D:
			case 0x0A:
				if(white_to_space)
					code = 0x20;
				break;
			default:
				if(code < 0x20 && ctrl_to_space){
					code = 0x20;
				}
				break;
			}
			if(squeeze && self->fLastCharIsSpace){
				slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
				continue;
			}
			self->fLastCharIsSpace = slim_true;
			SLIM_SS_INC(ss[0].s, ss[0].len);
			char_buf[0] = (slim_char)code;
			SLIM_SPLIT_SS_SET(conv_ss, char_buf, 1);
		}else{
			self->fLastCharIsSpace = slim_false;
			slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
			conv_ss = ss[1];
		}

		if(need_chset_conv){
			tmp_len = CharSet_Convert(write_ptr, &conv_ss, in_to_charset, in_from_charset);
		}else{
			slim_memcpy(write_ptr, conv_ss.s, conv_ss.len);
			tmp_len = conv_ss.len;
		}
		write_ptr += tmp_len;
		written_len += tmp_len;
	}
	return written_len;

}

slim_int
TCDATAFormatter_Format(TCDATAFormatter *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_to_charset, slim_int in_from_charset, slim_int in_flag)
{
	TxxMLToken token;
	slim_int err, written_len, temp_len, tknz_flag, errflag, errcode;
	slim_bool eof;
	slim_split_ss ss;

	self->fLastCharIsSpace = slim_false;

	tknz_flag = SLIM_xxMLTKNZ_FLAG_MODE_CDATA;
	if(in_flag & SLIM_CDATAFORMAT_FLAG_AsXML) {
		tknz_flag |= SLIM_xxMLTKNZ_FLAG_AS_XML;
		if(!(in_flag & SLIM_CDATAFORMAT_FLAG_PermitInvalidRef))
			tknz_flag |= SLIM_xxMLTKNZ_FLAG_STRICT;
	}
	if(in_flag & SLIM_CDATAFORMAT_FLAG_AsHTML)
		tknz_flag |= SLIM_xxMLTKNZ_FLAG_AS_HTML;

	TxxMLToken_Tidy(&token);

	written_len = 0;
	SLIM_SPLIT_SS_SET(ss, in_s, in_len);
	while(ss.len > 0){
		if(ss.s[0] == SLIM_C('&')){
			err = xxMLTokenizer_TokenizeAsReference(ss.s, ss.len, slim_true, tknz_flag, &token, &errflag, &errcode);
		}else{
			err = xxMLTokenizer_TokenizeAsText(ss.s, ss.len, slim_true, tknz_flag, &token, &errflag, &errcode);
		}
		if(err != SLIM_TKNZ_E_DETERMINED){
			if(xxMLTokenizer_AsXML(tknz_flag)){
				return SLIM_E_INVAL;
			}
			break;
		}
		SLIM_SS_FORWARD(ss.s, ss.len, token.fBase.fWhole.len);
		if(token.fBase.fType == SLIM_xxMLTOKEN_TYPE_Reference){
			temp_len = TCDATAFormatter_Format_Ref(self, out_buf, written_len, &token, in_to_charset, in_flag);
			if(temp_len < 0){
				if (!(in_flag & SLIM_CDATAFORMAT_FLAG_PermitInvalidRef) && xxMLTokenizer_AsXML(tknz_flag)){
					return SLIM_E_INVAL;
				}
				token.fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
				token.u.Text = token.fBase.fWhole;
			}else{
				written_len += temp_len;
			}
		}
		if(token.fBase.fType == SLIM_xxMLTOKEN_TYPE_Text){
			eof = ss.len < 1;
			written_len += TCDATAFormatter_Format_Text(self, out_buf, written_len, &token, in_to_charset, in_from_charset, in_flag, eof);
		}
	}
	return written_len;
}

slim_bool
TCDATAFormatter_InitEntityResolver(TCDATAFormatter *self)
{
	slim_bool ok;

	ok = TCDATAEntityResolver_Initialize(&self->fEntityResolver);
	if (!ok) {
		return slim_false;
	}

	TCDATAFormatter_AddFlag(self, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */, SLIM_CDATAFORMAT_FLAG_UseEntityResolver);
	return slim_true;
}

void
TCDATAFormatter_TidyEntityResolver(TCDATAFormatter *self)
{
	TCDATAEntityResolver_Finalize(&self->fEntityResolver);
	TCDATAFormatter_RemoveFlag(self, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */, SLIM_CDATAFORMAT_FLAG_UseEntityResolver);
}

void
TCDATAFormatter_Init(TCDATAFormatter *self, TCDATAFormatterClass *in_class, slim_opaque in_userdata)
{
	slim_int i;

	self->fClass = in_class;
	for(i=0; i < SLIM_CDATAFMT_CASEs; i++){
		self->fFlags[i] = in_class->fDefaultFlags[i];
	}
	self->fUserData = in_userdata;
	self->fParseReference = slim_nil;
	self->fResolveReference = slim_nil;
	self->fLastCharIsSpace = slim_false;
}

void
TCDATAFormatter_Tidy(TCDATAFormatter *self)
{
}

void
CDATAFormatter_Initialize(TCDATAFormatterClass *in_class, TI18NConverterClass *in_conv_class)
{
	in_class->fConvClass = in_conv_class;
	in_class->fSubstituteUnicode = slim_nil;

	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_GENERIC] = (SLIM_CDATAFORMAT_FLAG_SqueezeWhite|SLIM_CDATAFORMAT_FLAG_WhiteToSpace);
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_PRESERVE] = SLIM_FLAG_NONE;
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_INPUTTEXT] = (SLIM_CDATAFORMAT_FLAG_WhiteToSpace);
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_INPUTVALUE] = (SLIM_CDATAFORMAT_FLAG_PreserveNBSP|SLIM_CDATAFORMAT_FLAG_PreserveTab);
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_INPUTNAME] = (in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_INPUTVALUE]);
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_IMGALT] = SLIM_FLAG_NONE;
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_ID] = SLIM_FLAG_NONE;
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_URL] = SLIM_CDATAFORMAT_FLAG_SecurityURL;
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_SCRIPT] = SLIM_FLAG_NONE;
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_STYLE] = SLIM_FLAG_NONE;
	in_class->fDefaultFlags[SLIM_CDATAFMT_CASE_TEMP] = SLIM_FLAG_NONE;
}

void
CDATAFormatter_Finalize(TCDATAFormatterClass *in_class)
{
}
