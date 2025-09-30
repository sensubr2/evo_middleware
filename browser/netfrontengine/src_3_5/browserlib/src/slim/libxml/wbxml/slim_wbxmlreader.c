/*
	slim_xmlreader.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libxml.h>

/* BinaryXMLReader */

#define TBinaryXMLReader_TokenResolver(self) ((self)->fTokenResolver)

#define TBinaryXMLReader_SetPublicID(self,s,len) TWBXMLTokenResolver_SetPublicID((self)->fTokenResolver,(s),(len))

static slim_bool
BinaryXMLReader_EnsureBuffer(slim_split_ss *inout_buffer, slim_int in_len)
{
	if(in_len > inout_buffer->len){
		void *new_buf = slim_memory_realloc(inout_buffer->s, in_len);
		if(!new_buf)
			return slim_false;
		inout_buffer->s = new_buf;
		inout_buffer->len = in_len;
	}
	return slim_true;
}

static slim_int
TBinaryXMLReader_GetTagString(TBinaryXMLReader *self, TWBXMLToken *in_token, slim_split_ss *out_ss)
{
	TWBXMLTokenResolver *resolver = TBinaryXMLReader_TokenResolver(self);
	TWBXMLStringTable *strtable = TWBXMLTokenizer_StringTable(&self->fTokenizer);
	slim_int err, len, str_charset;
	slim_split_ss ss;
	TWBXMLTokenResolverArg arg;

	if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_LiteralTag){
		if(!TWBXMLStringTable_Lock(strtable, in_token->u.Tag.u.Offset, &ss.s, &ss.len))
			return SLIM_E_INVAL;
		str_charset = TWBXMLStringTable_CharSet(strtable);
	}else{
		TWBXMLTokenResolverArg_Init(&arg);
		arg.fPage = in_token->u.Tag.fTagPage;
		arg.fID = in_token->u.Tag.u.ID;
		if(!TWBXMLTokenResolver_GetTagString(resolver, &arg))
			return SLIM_E_NOTFOUND;
		str_charset = arg.fOutput.fCharSet;
		ss = arg.fOutput.fString;
	}

	err = SLIM_E_OK;
	len = CharSet_Convert(slim_nil, &ss, self->fOutputEncoding, str_charset);
	if(BinaryXMLReader_EnsureBuffer(&self->fTagStr, len)){
		len = CharSet_Convert(self->fTagStr.s, &ss, self->fOutputEncoding, str_charset);
	}else
		err = SLIM_E_NOMEM;

	SLIM_SPLIT_SS_SET(*out_ss, self->fTagStr.s, len);

	if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_LiteralTag)
		TWBXMLStringTable_Unlock(strtable);
	else
		TWBXMLTokenResolverArg_Tidy(&arg);
	return err;
}

static slim_int
TBinaryXMLReader_GetAttrStartString(TBinaryXMLReader *self, TWBXMLToken *in_token, slim_split_ss *out_name, slim_split_ss *out_val)
{
	slim_int err, name_len, val_len, name_charset, val_charset;
	TWBXMLTokenResolver *resolver = TBinaryXMLReader_TokenResolver(self);
	TWBXMLStringTable *strtable = TWBXMLTokenizer_StringTable(&self->fTokenizer);
	TWBXMLTokenResolverArg arg;

	if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_LiteralAttrStart){
		if(!TWBXMLStringTable_Lock(strtable, in_token->u.Attr.u.Offset, &out_name->s, &out_name->len)){
			return SLIM_E_INVAL;
		}
		name_charset = TWBXMLTokenizer_CharSet(&self->fTokenizer);
		out_val->len = 0;
		val_charset = self->fOutputEncoding;
	}else{
		TWBXMLTokenResolverArg_Init(&arg);
		arg.fPage = in_token->u.Attr.fPage;
		arg.fID = in_token->u.Attr.u.ID;
		if(!TWBXMLTokenResolver_GetAttrStartString(resolver, &arg))
			return SLIM_E_NOTFOUND;
		name_charset = arg.fOutput.fCharSet;
		*out_name = arg.fOutput.fString;
		val_charset = arg.fValPrefix.fCharSet;
		*out_val = arg.fValPrefix.fString;
	}

	err = SLIM_E_OK;
	name_len = CharSet_Convert(slim_nil, out_name, self->fOutputEncoding, name_charset);
	val_len = CharSet_Convert(slim_nil, out_val, self->fOutputEncoding, val_charset);
	if(!BinaryXMLReader_EnsureBuffer(&self->fAttrStartStr, name_len + val_len))
		err = SLIM_E_NOMEM;
	else{
		name_len = CharSet_Convert(self->fAttrStartStr.s, out_name, self->fOutputEncoding, name_charset);
		val_len = CharSet_Convert(self->fAttrStartStr.s + name_len, out_val, self->fOutputEncoding, val_charset);
	}
	SLIM_SPLIT_SS_SET(*out_name, self->fAttrStartStr.s, name_len);
	SLIM_SPLIT_SS_SET(*out_val, self->fAttrStartStr.s + name_len, val_len);

	if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_LiteralAttrStart)
		TWBXMLStringTable_Unlock(strtable);
	else{
		TWBXMLTokenResolverArg_Tidy(&arg);
	}
	return err;
}

static slim_int
TBinaryXMLReader_GetAttrValString(TBinaryXMLReader *self, TWBXMLToken *in_token, slim_split_ss *out_ss, slim_int *out_charset)
{
	TWBXMLTokenResolver *resolver = TBinaryXMLReader_TokenResolver(self);
	slim_int len, err;
	TWBXMLTokenResolverArg arg;

	TWBXMLTokenResolverArg_Init(&arg);
	arg.fPage = in_token->u.Attr.fPage;
	arg.fID = in_token->u.Attr.u.ID;

	if(!TWBXMLTokenResolver_GetAttrValString(resolver, &arg))
		return SLIM_E_NOTFOUND;
	*out_ss = arg.fOutput.fString;

	len = CharSet_Convert(slim_nil, out_ss, self->fOutputEncoding, arg.fOutput.fCharSet);
	if(!BinaryXMLReader_EnsureBuffer(&self->fAttrValStr, len)){
		err = SLIM_E_NOMEM;
		goto cleanup;
	}
	len = CharSet_Convert(self->fAttrValStr.s, out_ss, self->fOutputEncoding, arg.fOutput.fCharSet);
	SLIM_SPLIT_SS_SET(*out_ss, self->fAttrValStr.s, len);
	err = SLIM_E_OK;
cleanup:
	TWBXMLTokenResolverArg_Tidy(&arg);
	return err;
}

static slim_int
TBinaryXMLReader_PrepareExtension(TBinaryXMLReader *self, TWBXMLToken *in_token, TWBXMLStringTable *in_strtable, slim_split_ss *inout_buf, slim_int *out_id, slim_split_ss *out_ss)
{
	slim_int len, from_charset;
	slim_bool ok;

	if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_Ext){
		*out_id = in_token->u.Ext.u.ID;
		SLIM_SPLIT_SS_SET(*out_ss, slim_nil, 0);
	}else{
		if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_Ext_T){
			if(!TWBXMLStringTable_Lock(in_strtable, in_token->u.Ext.u.Offset, &out_ss->s, &out_ss->len))
				return SLIM_E_INVAL;
		}else{
			*out_ss = in_token->u.Ext.u.Inline;
		}
		from_charset = TWBXMLTokenizer_CharSet(&self->fTokenizer);
		len = CharSet_Convert(slim_nil, out_ss, self->fOutputEncoding, from_charset);
		ok = BinaryXMLReader_EnsureBuffer(inout_buf, len);
		if(ok)
			len = CharSet_Convert(inout_buf->s, out_ss, self->fOutputEncoding, from_charset);
		if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_Ext_T)
			TWBXMLStringTable_Unlock(in_strtable);
		if(!ok)
			return SLIM_E_NOMEM;
		SLIM_SPLIT_SS_SET(*out_ss, inout_buf->s, len);
		*out_id = -1;
	}
	return SLIM_E_OK;
}

static slim_int 
TBinaryXMLReader_HandleExtensionTag(TBinaryXMLReader *self, TWBXMLToken *in_token, TWBXMLStringTable *in_strtable)
{
	TWBXMLTokenResolver *resolver = TBinaryXMLReader_TokenResolver(self);
	slim_int id, err;
	slim_split_ss ss;
	TWBXMLTokenResolverArg arg;

	err = TBinaryXMLReader_PrepareExtension(self, in_token, in_strtable, &self->fTagStr, &id, &ss);
	if(err == SLIM_E_NOMEM)
		return SLIM_TKHNDL_E_NOMEM;
	else if(err != SLIM_E_OK){
		if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR,
				(slim_opaque)SLIM_XMLERR_GV_content);
			return SLIM_SAXHNDL_E_PARSE;
		}else{
			SLIM_DP(("** avoid unknown extention element tag error **"));
			return SLIM_TKHNDL_E_OK;
		}
	}
 
	TWBXMLTokenResolverArg_Init(&arg);
	arg.fPage = in_token->u.Ext.fPage;
	arg.fID = id;
	arg.fExt.fNum = in_token->u.Ext.fNum;
	arg.fExt.fString = ss;
	arg.fExt.fCharSet = self->fOutputEncoding;
	return TWBXMLTokenResolver_HandleExtensionTag(resolver, self, &arg);
}

static slim_int
TBinaryXMLReader_FormatExtensionAttrVal(TBinaryXMLReader *self, TWBXMLToken *in_token, TWBXMLStringTable *in_strtable, TString inout_str, TStringFormatCookie *inout_format, slim_int *out_len)
{
	TWBXMLTokenResolver *resolver = TBinaryXMLReader_TokenResolver(self);
	slim_int id, err;
	slim_split_ss ss;
	TWBXMLTokenResolverArg arg;

	err = TBinaryXMLReader_PrepareExtension(self, in_token, in_strtable, &self->fAttrValStr, &id, &ss);
	if(err != SLIM_E_OK){
		if(err != SLIM_E_NOMEM){
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR,
					(slim_opaque)SLIM_XMLERR_GV_Attribute);
			}else{
				SLIM_DP(("** avoid unknown extention startAttr tag error **"));
				*out_len = 0;
				err = SLIM_E_OK;
			}
		}
		return err;
	}

	TWBXMLTokenResolverArg_Init(&arg);
	arg.fPage = in_token->u.Ext.fPage;
	arg.fID = id;
	arg.fExt.fNum = in_token->u.Ext.fNum;
	arg.fExt.fString = ss;
	arg.fExt.fCharSet = self->fOutputEncoding;

	err = TWBXMLTokenResolver_GetExtensionAttrValString(resolver, &arg);
	if(err == SLIM_E_OK){
		*out_len = arg.fOutput.fString.len;
		if(!TString_FormatSS(inout_str, inout_format, arg.fOutput.fString.s, arg.fOutput.fString.len))
			err = SLIM_E_NOMEM;
		TWBXMLTokenResolverArg_Tidy(&arg);
	}
	return err;
}

#define TBinaryXMLReader_FormatConvertedSS(self, inout_str, inout_format, in_s, in_len, out_len) \
	TString_FormatConvertedSS((inout_str), (inout_format), (in_s), (in_len), (self)->fOutputEncoding, TWBXMLTokenizer_CharSet(&(self)->fTokenizer), (out_len))

static slim_int
TBinaryXMLReader_FormatOpaqueAttrVal(TBinaryXMLReader *self, slim_split_ss *in_name, TString inout_str, TStringFormatCookie *inout_format, TWBXMLToken* in_token, slim_int *out_written_len)
{
	slim_int err;
	TWBXMLTokenResolverArg arg;
	TWBXMLTokenResolver *resolver = TBinaryXMLReader_TokenResolver(self);

	*out_written_len = 0;

	TWBXMLTokenResolverArg_Init(&arg);
	arg.fOpaque.fAttrName = *in_name;
	arg.fOpaque.fCharSet = TWBXMLTokenizer_CharSet(&self->fTokenizer);
	arg.fOpaque.fData = in_token->u.Opaque.s;
	arg.fOpaque.fLen = in_token->u.Opaque.len;

	err = TWBXMLTokenResolver_FormatOpaqueAttrVal(resolver, &arg);
	if (err != SLIM_E_OK) {
		TWBXMLTokenResolverArg_Tidy(&arg);
		return err;
	}

	if (!TBinaryXMLReader_FormatConvertedSS(self, inout_str, inout_format, arg.fOutput.fString.s, arg.fOutput.fString.len, out_written_len))
		err = SLIM_E_NOMEM;

	TWBXMLTokenResolverArg_Tidy(&arg);
	return err;
}

static slim_int
TBinaryXMLReader_HandleHeader(TBinaryXMLReader *self, TWBXMLToken *in_token, TXMLReaderInput *in_input)
{
	TFixedString pub_id;
	slim_bool ok;

	if(self->fOutputEncoding == SLIM_CHARSET_UNKNOWN)
		self->fOutputEncoding = TWBXMLTokenizer_CharSet(&self->fTokenizer);
	TXMLReader_NotifyEncoding(&self->fBase, TWBXMLTokenizer_CharSet(&self->fTokenizer));

	pub_id = TWBXMLTokenizer_PublicID(&self->fTokenizer);
	if(!pub_id){
		if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR,
				(slim_opaque)SLIM_XMLERR_GV_ExternalID);
			return SLIM_SAXHNDL_E_PARSE;
		}else{
			SLIM_DP(("** avoid invalid ExtID error **"));
			ok = TBinaryXMLReader_SetPublicID(self, SLIM_T(""), 0);
		}
	}else{
		ok = TBinaryXMLReader_SetPublicID(self, TFixedString_Lock(pub_id), TFixedString_Length(pub_id));
		TFixedString_Unlock(pub_id);
	}
	if(!ok){
		TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_VALIDITY,
			(slim_opaque)SLIM_T("RootElementType"));
		return SLIM_SAXHNDL_E_PARSE;
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TBinaryXMLReader_ResolveEntity(TBinaryXMLReader *self, slim_char *out_buf, slim_int *inout_len, slim_int in_code, slim_int in_case)
{	
	slim_int err;
	TWBXMLTokenResolver *resolver;	
	TWBXMLTokenResolverArg arg;
	
	resolver = TBinaryXMLReader_TokenResolver(self);	
	
	if (resolver->fClass->fResolveEntity) {
		TWBXMLTokenResolverArg_Init(&arg);
		arg.fEnt.fEntCode = in_code;
		arg.fEnt.fCharSet = SLIM_CHARSET_UCS_4BE;
		err = TWBXMLTokenResolver_ResolveEntity(resolver, &arg);
		if (err == SLIM_E_OK) {
			if (arg.fOutput.fString.len > *inout_len) {
				err = SLIM_E_INVAL;		
			} else {
				slim_memcpy(out_buf, arg.fOutput.fString.s, arg.fOutput.fString.len);
				*inout_len = arg.fOutput.fString.len;
			}			
		}	
		TWBXMLTokenResolverArg_Tidy(&arg);
		return err;
	} else {
		slim_int len;
		len = TXMLReader_ConvertUnicode(&self->fBase, slim_nil, in_code, self->fOutputEncoding, in_case);
		if(len < 1 || len > *inout_len)
			return SLIM_E_INVAL;
		len = TXMLReader_ConvertUnicode(&self->fBase, out_buf, in_code, self->fOutputEncoding, in_case);
		*inout_len = len;
		return SLIM_E_OK;
	}
}

static slim_int
TBinaryXMLReader_ResolveEntityInAttrVal(TBinaryXMLReader *self, TWBXMLToken *in_token, TStringFormatCookie *in_format, slim_int *out_val_len)
{
	slim_int len, formatter_case, err;
	slim_char buf[SLIM_XMLREADER_RESOLVE_REF_BUF_LEN];
	
	formatter_case = SLIM_CDATAFMT_CASE_PRESERVE;
	len = SLIM_XMLREADER_RESOLVE_REF_BUF_LEN;
	err = TBinaryXMLReader_ResolveEntity(self, buf, &len, in_token->u.Entcode, formatter_case);
	if (err != SLIM_E_OK)
		return err;
	*out_val_len += len;
	if(!TString_FormatSS(self->fStrBuf, in_format, buf, len))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
TBinaryXMLReader_FormatStringAttrVal(TBinaryXMLReader* self, TString inout_str, TStringFormatCookie *inout_format, slim_char *in_s, slim_int in_len, slim_int *out_len)
{
	slim_bool ok;
	slim_char *s;
	slim_int len, err;
	TWBXMLTokenResolverArg arg;
	TWBXMLTokenResolver *resolver;
	
	if (out_len)
		*out_len = 0;

	if (!in_s || in_len < 1)
		return SLIM_E_OK;
	
	resolver = TBinaryXMLReader_TokenResolver(self);
	
	TWBXMLTokenResolverArg_Init(&arg);
	if (resolver->fClass->fResolveStringAttrVal) {		
		arg.fStr.fString.s = in_s;
		arg.fStr.fString.len = in_len;
		arg.fStr.fCharSet = TWBXMLTokenizer_CharSet(&self->fTokenizer);
		err = TWBXMLTokenResolver_ResolveStringAttrVal(resolver, &arg);
		if (err != SLIM_E_OK) 
			goto exit;
		s = arg.fOutput.fString.s;
		len = arg.fOutput.fString.len;
	} else {
		s = in_s;
		len = in_len;
	}
	ok = TBinaryXMLReader_FormatConvertedSS(self, self->fStrBuf, inout_format, s, len, out_len);
	if (ok)
		err = SLIM_E_OK;
	else
		err = SLIM_E_NOMEM;
exit:
	TWBXMLTokenResolverArg_Tidy(&arg);	
	return err;
}

static slim_int
TBinaryXMLReader_ReadOneAttribute(TBinaryXMLReader *self, slim_split_ss *inout_ss, slim_int *inout_page, slim_int *out_name_len, slim_int *out_val_len)
{
	slim_int err, dummy = 0, page, prev_page, str_charset, written_len;
	slim_int charset = TWBXMLTokenizer_CharSet(&self->fTokenizer);
	slim_char *termchar = TWBXMLTokenizer_TermChar(&self->fTokenizer);
	slim_bool ok;
	TWBXMLStringTable *strtable = TWBXMLTokenizer_StringTable(&self->fTokenizer);
	slim_split_ss ss, prev_ss, name, val;
	TWBXMLToken token;
	TStringFormatCookie format;

	ss = *inout_ss;
	page = *inout_page;

	/* reset fStrBuf */
	TString_SetSS(self->fStrBuf, slim_nil, 0);

	err = WBXMLTokenizer_ReadAttribute(&ss, slim_true, charset, termchar, &dummy, &page, &token);
	if(err != SLIM_TKNZ_E_DETERMINED){
		if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_GRAMMAR,
				(slim_opaque)SLIM_XMLERR_GV_Attribute);
			return SLIM_E_INVAL;
		}else{
			SLIM_DP(("** avoid invalid attributes error **"));
			SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, inout_ss->len);
			*out_name_len = *out_val_len = 0;
			return SLIM_E_OK;
		}
	}
	token.fBase.fCharSet = charset;

	err = TBinaryXMLReader_GetAttrStartString(self, &token, &name, &val);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOTFOUND){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase,
				SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("AttrValType"));
		}else if(err == SLIM_E_INVAL){
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase,
					SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
			}else{
				SLIM_DP(("** avoid invalid startAttr tag error **"));
				SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, inout_ss->len);
				*out_name_len = *out_val_len = 0;
				err = SLIM_E_OK;
			}
		}
		return err;
	}

	TString_StartFormat(self->fStrBuf, &format);
	ok = TString_FormatSS(self->fStrBuf, &format, name.s, name.len);
	*out_name_len = name.len;
	ok = ok && TString_FormatSS(self->fStrBuf, &format, val.s, val.len);
	*out_val_len = val.len;
	if(!ok){
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	while(ss.len > 0){
		prev_ss = ss;
		prev_page = page;
		err = WBXMLTokenizer_ReadAttribute(&ss, slim_false, charset, termchar, &dummy, &page, &token);
		token.fBase.fCharSet = charset;
		if(err != SLIM_TKNZ_E_DETERMINED){
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase,
					SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
				err = SLIM_E_INVAL;
			}else{
				SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, inout_ss->len);
				*out_name_len = *out_val_len = 0;
				err = SLIM_E_OK;
			}
			goto err_exit;
		}

		if(token.fBase.fType == SLIM_WBXMLTK_TYPE_AttrStart ||
		   token.fBase.fType == SLIM_WBXMLTK_TYPE_LiteralAttrStart){
			ss = prev_ss;
			page = prev_page;
			break;
		}
		
		switch(token.fBase.fType){
		case SLIM_WBXMLTK_TYPE_AttrVal:
			err = TBinaryXMLReader_GetAttrValString(self, &token, &val, &str_charset);
			if(err != SLIM_E_OK){
				if(err == SLIM_E_NOTFOUND){
					TXMLReader_NewAndHandleSAXParseException(&self->fBase,
						SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("AttrValType"));
				}
				goto err_exit;
			}
			ok = TString_FormatSS(self->fStrBuf, &format, val.s, val.len);
			*out_val_len += val.len;
			break;
		case SLIM_WBXMLTK_TYPE_Inline:
			err = TBinaryXMLReader_FormatStringAttrVal(self, self->fStrBuf, &format, token.u.Inline.s, token.u.Inline.len, &written_len);
			if(err == SLIM_E_INVAL){
				if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
					TXMLReader_NewAndHandleSAXParseException(&self->fBase,
						SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
					goto err_exit;
				}else{
					SLIM_DP(("** avoid invalid inline attribute error **"));
					written_len = 0;
				}
			}else if(err != SLIM_E_OK){
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				goto err_exit;
			}
			*out_val_len += written_len;
			break;
		case SLIM_WBXMLTK_TYPE_TableRef:
			if(!TWBXMLStringTable_Lock(strtable, token.u.Offset, &val.s, &val.len)){
				if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
					err = SLIM_E_INVAL;
					TXMLReader_NewAndHandleSAXParseException(&self->fBase,
						SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
					goto err_exit;
				}else{
					SLIM_DP(("** avoid invalid table ref error **"));
				}
			}else{
				err = TBinaryXMLReader_FormatStringAttrVal(self, self->fStrBuf, &format, val.s, val.len, &written_len);
				TWBXMLStringTable_Unlock(strtable);
				if(err == SLIM_E_INVAL){
					if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
						TXMLReader_NewAndHandleSAXParseException(&self->fBase,
							SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
						goto err_exit;
					}else{
						SLIM_DP(("** avoid invalid table ref attribute error **"));
						written_len = 0;
					}
				}else if(err != SLIM_E_OK){
					SLIM_ASSERT(err == SLIM_E_NOMEM);
					goto err_exit;
				}
				*out_val_len += written_len;
			}
			break;
		case SLIM_WBXMLTK_TYPE_Entity:
			err = TBinaryXMLReader_ResolveEntityInAttrVal(self, &token, &format, out_val_len);
			if (err == SLIM_E_INVAL) {
				if (!TXMLReader_DoesIgnoreGrammerError(&self->fBase)) {
					TXMLReader_NewAndHandleSAXParseException(&self->fBase,
						SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Reference);
					goto err_exit;
				} else {
					SLIM_DP(("** avoid invalid reference in attribute error **"));
				}
			} else if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				goto err_exit;
			}
			break;
		case SLIM_WBXMLTK_TYPE_Opaque:
			err = TBinaryXMLReader_FormatOpaqueAttrVal(self, &name, self->fStrBuf, &format, &token, &written_len);
			if (err == SLIM_E_INVAL) {
				if (!TXMLReader_DoesIgnoreGrammerError(&self->fBase)) {
					TXMLReader_NewAndHandleSAXParseException(&self->fBase,
						SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
					goto err_exit;
				} else {
					SLIM_DP(("** avoid invalid opaque in attribute error **"));
					written_len = 0;
				}
			} else if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				goto err_exit;
			}
			*out_val_len += written_len;
			break;
		case SLIM_WBXMLTK_TYPE_Ext_I:
		case SLIM_WBXMLTK_TYPE_Ext_T:
		case SLIM_WBXMLTK_TYPE_Ext:
			err = TBinaryXMLReader_FormatExtensionAttrVal(self, &token, strtable, self->fStrBuf, &format, &written_len);
			*out_val_len += written_len;
			if(err != SLIM_E_OK)
				goto err_exit;
			break;
		default:
			/* fatal */
			TXMLReader_NewAndHandleSAXParseException(&self->fBase,
				SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Attribute);
			err = SLIM_E_INVAL;
			goto err_exit;
		}
		if(!ok){
			err = SLIM_E_NOMEM;
			goto err_exit;
		}
	}

	TString_EndFormat(self->fStrBuf, &format);

	*inout_ss = ss;
	*inout_page = page;
	return SLIM_E_OK;

err_exit:
	TString_EndFormat(self->fStrBuf, &format);
	return err;
}

static slim_int
TBinaryXMLReader_HandlePI(TBinaryXMLReader *self, TWBXMLToken *in_token, TXMLReaderInput *in_input)
{
	slim_int err, name_len, val_len;
	slim_char *str;
	slim_split_ss name_ss, val_ss;

	err = TBinaryXMLReader_ReadOneAttribute(self, &in_token->u.PI.fAttr, &in_token->u.PI.fPage, &name_len, &val_len);
	if(err == SLIM_E_NOMEM)
		return SLIM_TKHNDL_E_NOMEM;
	else if(err != SLIM_E_OK)
		return SLIM_SAXHNDL_E_PARSE;
	
	str = TString_Lock(self->fStrBuf);
	SLIM_SPLIT_SS_SET(name_ss, str, name_len);
	SLIM_SPLIT_SS_SET(val_ss, str + name_len, val_len);
	err = TXMLContentHandler_ProcessingInstruction(self->fBase.fContentHandler, &name_ss, &val_ss);
	TString_Unlock(self->fStrBuf);
	return err;
}

static slim_int
TBinaryXMLReader_BuildAttributes(TBinaryXMLReader *self, TXMLAttributes *out_attrs, TWBXMLToken *in_token)
{
	slim_int err, page, name_len, val_len, index;
	slim_char *str;
	slim_split_ss attr_ss, name_ss, val_ss;
	

	attr_ss = in_token->u.Tag.fAttrs;
	page = in_token->u.Tag.fAttrPage;
	while(attr_ss.len > 0){
		err = TBinaryXMLReader_ReadOneAttribute(self, &attr_ss, &page, &name_len, &val_len);
		if(err == SLIM_E_NOMEM)
			return SLIM_TKHNDL_E_NOMEM;
		else if(err != SLIM_E_OK)
			return SLIM_SAXHNDL_E_PARSE;

		str = TString_Lock(self->fStrBuf);
		SLIM_SPLIT_SS_SET(name_ss, str, name_len);
		SLIM_SPLIT_SS_SET(val_ss, str + name_len, val_len);
		index = TXMLAttributes_Append(out_attrs, slim_nil, &name_ss, &name_ss, &val_ss);
		TString_Unlock(self->fStrBuf);
		if(index < 0){
			switch (index) {
			case SLIM_XMLATTR_E_NOMEM:
				return SLIM_READER_E_NOMEM;
			case SLIM_XMLATTR_E_COLLISION:
				if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
					TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_WELLFORMEDNESS, (slim_opaque)SLIM_T("UniqueAttSpec"));
					return SLIM_XMLREADER_E_PARSE;
				}else{
					SLIM_DP(("** avoid attribute collision error **"));
				}
				break;
			case SLIM_XMLATTR_E_INVAL:
			default:
				TXMLReader_NewAndHandleSAXParseException(&self->fBase, SLIM_XMLERR_TYPE_WELLFORMEDNESS, (slim_opaque)SLIM_T(""));
				return SLIM_XMLREADER_E_PARSE;
			}
		}
	}			
	return SLIM_READER_E_OK;		
}

static slim_int
TBinaryXMLReader_HandleElement(TBinaryXMLReader *self, TWBXMLToken *in_token, TXMLReaderInput *in_input)
{
	slim_int err = SLIM_E_OK;
	slim_split_ss tag, uri;
	TXMLAttributes attrs;
	

	SLIM_SPLIT_SS_SET(uri, slim_nil, 0);
	if(in_token->fBase.fType != SLIM_WBXMLTK_TYPE_ContentEnd){
		err = TBinaryXMLReader_GetTagString(self, in_token, &tag);
		if(err == SLIM_E_NOMEM)
			return SLIM_TKHNDL_E_NOMEM;
		else if(err != SLIM_E_OK){
			if(err == SLIM_E_NOTFOUND){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase,
					SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("ElementValid"));
			}else if(err == SLIM_E_INVAL){
				if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
					TXMLReader_NewAndHandleSAXParseException(&self->fBase,
						SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Element);
				}else{
					SLIM_DP(("** avoid invalid element tag error **"));
					return SLIM_TKHNDL_E_OK;
				}
			}
			return SLIM_SAXHNDL_E_PARSE;
		}

		if(!TXMLReader_PushElement(&self->fBase, tag.s, tag.len))
			return SLIM_E_NOMEM;
		if(!TXMLAttributes_Initialize(&attrs))
			return SLIM_E_NOMEM;
		err = TBinaryXMLReader_BuildAttributes(self, &attrs, in_token);
		if(err == SLIM_READER_E_NOMEM)
			err = SLIM_TKHNDL_E_NOMEM;
		else if(err != SLIM_READER_E_OK)
			err = SLIM_SAXHNDL_E_PARSE;
		else{
			err = TXMLContentHandler_StartElement(self->fBase.fContentHandler, &uri, &tag, &tag, &attrs);
		}
		TXMLAttributes_Finalize(&attrs);

		if(err != SLIM_TKHNDL_E_OK)
			return err;
		TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_StartTag);
	}

	if(in_token->fBase.fType == SLIM_WBXMLTK_TYPE_ContentEnd || !in_token->u.Tag.fHasContent){
		TFixedString qname = TXMLReader_CurrentElementQName(&self->fBase);
		if(!qname){
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase,
					SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_ETag);
				return SLIM_SAXHNDL_E_PARSE;
			}else{
				SLIM_DP(("** avoid mismatch close element error **"));
				err = SLIM_TKHNDL_E_OK;
			}
		}else{
			SLIM_SPLIT_SS_SET(tag, TFixedString_Lock(qname), TFixedString_Length(qname));
			err = TXMLContentHandler_EndElement(self->fBase.fContentHandler, &uri, &tag, &tag);
			TFixedString_Unlock(qname);
			if(err != SLIM_TKHNDL_E_OK)
				return err;
			TXMLReader_PopElement(&self->fBase);
		}
		if(TXMLReader_ElementStackDepth(&self->fBase) == 0){
			TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_AfterRoot);
		}else{
			TXMLReader_SetState(&self->fBase, SLIM_XML_SAX_STATE_EndTag);
		}
	}

	return err;
}

slim_int
TBinaryXMLReader_HandleEntity(TBinaryXMLReader *self, slim_int in_code)
{
	slim_int len, formatter_case, err;
	slim_char buf[SLIM_XMLREADER_RESOLVE_REF_BUF_LEN];
	
	formatter_case = SLIM_CDATAFMT_CASE_PRESERVE;
	len = SLIM_XMLREADER_RESOLVE_REF_BUF_LEN;
	err = TBinaryXMLReader_ResolveEntity(self, buf, &len, in_code, formatter_case);
	if(err == SLIM_E_NOMEM)
		return SLIM_TKHNDL_E_NOMEM;
	else if(err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_INVAL);
		if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
			TXMLReader_NewAndHandleSAXParseException(&self->fBase,
				SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Reference);
		return SLIM_SAXHNDL_E_PARSE;
		}else{
			SLIM_DP(("** avoid invalid reference in content error **"));
			return SLIM_TKHNDL_E_OK;
		}
	}
	return TXMLContentHandler_Characters(self->fBase.fContentHandler, buf, 0, len);
}

static slim_int
TBinaryXMLReader_ResolveAndHandleEntityInContent(TBinaryXMLReader *self, TWBXMLToken *in_token)
{
	TXMLReader *base = (TXMLReader *)&self->fBase;

	TXMLReaderCallbacks *callbacks = TXMLReader_GetACSProperty_Callbacks(base);

	if(callbacks && callbacks->fHandleEntityProc)
		return (*callbacks->fHandleEntityProc)(callbacks, in_token->u.Entcode);
	return TBinaryXMLReader_HandleEntity(self, in_token->u.Entcode);
}

static slim_int
TBinaryXMLReader_HandleCharacters(TBinaryXMLReader *self, slim_char *in_s, slim_int in_len)
{
	slim_int len, err;
	slim_bool ok;
	slim_char *str;
	TStringFormatCookie format;
	
	TString_SetSS(self->fStrBuf, slim_nil, 0);
	TString_StartFormat(self->fStrBuf, &format);
	ok = TBinaryXMLReader_FormatConvertedSS(self, self->fStrBuf, &format, in_s, in_len, &len);
	TString_EndFormat(self->fStrBuf, &format);
	if(!ok)
		return SLIM_TKHNDL_E_NOMEM;
	str = TString_Lock(self->fStrBuf);
	err = TXMLContentHandler_Characters(self->fBase.fContentHandler, str, 0, len);
	TString_Unlock(self->fStrBuf);
	return err;
}

static slim_int
TBinaryXMLReader_HandleStringInContent(TBinaryXMLReader *self, slim_char *in_s, slim_int in_len)
{
	slim_int err, len;
	slim_char *s;	
	TWBXMLTokenResolverArg arg;
	TWBXMLTokenResolver *resolver;

	resolver = TBinaryXMLReader_TokenResolver(self);	
	
	TWBXMLTokenResolverArg_Init(&arg);
	if (resolver->fClass->fResolveStringInContent) {		
		arg.fStr.fString.s = in_s;
		arg.fStr.fString.len = in_len;
		arg.fStr.fCharSet = TWBXMLTokenizer_CharSet(&self->fTokenizer);	
		err = TWBXMLTokenResolver_ResolveStringInContent(resolver, &arg);
		if (err == SLIM_E_NOMEM) {
			err = SLIM_TKHNDL_E_NOMEM;
			goto exit;
		} else if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_INVAL);
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase,
					SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_content);
				err = SLIM_SAXHNDL_E_PARSE;
				goto exit;
			}else{
				SLIM_DP(("** avoid invalid content string error **"));
				err = SLIM_TKHNDL_E_OK;
				goto exit;
			}
		}					
		s = arg.fOutput.fString.s;
		len = arg.fOutput.fString.len;
	} else {
		s = in_s;
		len = in_len;
	}
	err = TBinaryXMLReader_HandleCharacters(self, s, len);
exit:
	TWBXMLTokenResolverArg_Tidy(&arg);
	return err;
}

slim_int
TBinaryXMLReader_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	slim_int err;
	TBinaryXMLReader *self = (TBinaryXMLReader *)in_self->fUserData;
	TWBXMLToken *token = (TWBXMLToken *)in_token;
	slim_split_ss ss;
	TWBXMLStringTable *strtable = TWBXMLTokenizer_StringTable(&self->fTokenizer);

	in_token->fCharSet = TWBXMLTokenizer_CharSet(&self->fTokenizer);

	switch(token->fBase.fType){
	case SLIM_WBXMLTK_TYPE_Header:
		return TBinaryXMLReader_HandleHeader(self, token, in_input);
	case SLIM_WBXMLTK_TYPE_PI:
		return TBinaryXMLReader_HandlePI(self, token, in_input);
	case SLIM_WBXMLTK_TYPE_Tag:
	case SLIM_WBXMLTK_TYPE_LiteralTag:
	case SLIM_WBXMLTK_TYPE_ContentEnd:
		return TBinaryXMLReader_HandleElement(self, token, in_input);
	case SLIM_WBXMLTK_TYPE_Inline:
		return TBinaryXMLReader_HandleStringInContent(self, token->u.Inline.s, token->u.Inline.len);
	case SLIM_WBXMLTK_TYPE_TableRef:
		if(!TWBXMLStringTable_Lock(strtable, token->u.Offset, &ss.s, &ss.len)){
			if(!TXMLReader_DoesIgnoreGrammerError(&self->fBase)){
				TXMLReader_NewAndHandleSAXParseException(&self->fBase,
					SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_content);
				return SLIM_SAXHNDL_E_PARSE;
			}else{
				SLIM_DP(("** avoid invalid table ref error **"));
				return SLIM_TKHNDL_E_OK;
			}
		}
		err = TBinaryXMLReader_HandleStringInContent(self, ss.s, ss.len);
		TWBXMLStringTable_Unlock(strtable);
		return err;
	case SLIM_WBXMLTK_TYPE_Ext_I:
	case SLIM_WBXMLTK_TYPE_Ext_T:
	case SLIM_WBXMLTK_TYPE_Ext:
		return TBinaryXMLReader_HandleExtensionTag(self, token, strtable);
	case SLIM_WBXMLTK_TYPE_Entity:
		return TBinaryXMLReader_ResolveAndHandleEntityInContent(self, token);
	case SLIM_WBXMLTK_TYPE_Opaque:
		/* Ugh! needs handle proc */
		break;
	default:
		/* fatal */
		TXMLReader_NewAndHandleSAXParseException(&self->fBase,
			SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_content);
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_TKHNDL_E_NOTFOUND;
}

static slim_int
TBinaryXMLReader_ParseOne(TXMLReader *in_self, TXMLReaderInput *inout_input)
{
	TBinaryXMLReader *self = (TBinaryXMLReader *)in_self;

	return TXMLTokenizeModule_ParseOne(&self->fTokenizeModule, inout_input);
}

static slim_bool
TBinaryXMLReader_InitBuffers(TBinaryXMLReader *self)
{
	slim_int buf_size = 64;

	self->fStrBuf = String_NewSS(slim_nil, buf_size * 4);
	if(self->fStrBuf){
		self->fTagStr.len = buf_size;
		self->fTagStr.s = slim_memory_alloc(buf_size);
		if(self->fTagStr.s){
			self->fAttrStartStr.len = buf_size*2;
			self->fAttrStartStr.s = slim_memory_alloc(buf_size*2);
			if(self->fAttrStartStr.s){
				self->fAttrValStr.s = slim_memory_alloc(buf_size);
				self->fAttrValStr.len = buf_size;
				if(self->fAttrValStr.s)
					return slim_true;
				slim_memory_free(self->fAttrStartStr.s);
			}
			slim_memory_free(self->fTagStr.s);
		}
		TString_Delete(self->fStrBuf);
	}
	return slim_false;
}

static void
TBinaryXMLReader_TidyBuffers(TBinaryXMLReader *self)
{
	TString_Delete(self->fStrBuf);
	slim_memory_free(self->fTagStr.s);
	slim_memory_free(self->fAttrStartStr.s);
	slim_memory_free(self->fAttrValStr.s);
}

static slim_int
TBinaryXMLReader_HandleInvalidToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	TBinaryXMLReader *self = (TBinaryXMLReader *)in_self->fUserData;
	TXMLReader_NewAndHandleSAXParseException(&self->fBase,
			SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_content);
	return SLIM_TKHNDL_E_OK;
}

SLIM_API slim_bool
TBinaryXMLReader_Init(TBinaryXMLReader *self, TBinaryXMLReaderClass *in_class, TWBXMLTokenResolver* in_resolver, slim_opaque in_userdata)
{
	slim_char *name;

	if(!TXMLReader_Init(&self->fBase, &in_class->fBase, in_userdata))
		return slim_false;
	SLIM_ASSERT(in_resolver);
	if (!in_resolver)
		return slim_false;
	self->fTokenResolver = in_resolver;
	self->fOutputEncoding = SLIM_CHARSET_UNKNOWN;

	if(!TBinaryXMLReader_InitBuffers(self)){
		TXMLReader_Super_Tidy(&self->fBase);
		return slim_false;
	}

	if(!TTokenizer_Init((TTokenizer *)&self->fTokenizer, (TTokenizerClass *)in_class->fTokenizerClass)){
		TBinaryXMLReader_TidyBuffers(self);
		TXMLReader_Super_Tidy(&self->fBase);
		return slim_false;
	}

	self->fTokenizeModule.fUserData = (slim_opaque)self;
	self->fTokenizeModule.fTokenizer = (TTokenizer *)&self->fTokenizer;
	self->fTokenizeModule.fHandleToken = TBinaryXMLReader_HandleToken;
	self->fTokenizeModule.fHandleInvalidToken = TBinaryXMLReader_HandleInvalidToken;

	name = SLIM_T("http://access.co.jp/sax/features/wbxml");
	TXMLReader_SetFeature(&self->fBase, name, slim_strlen(name), slim_true);

	return slim_true;
}

SLIM_API slim_int
TBinaryXMLReader_GetCharacterEncoding(TBinaryXMLReader *self)
{
	return TWBXMLTokenizer_CharSet(&self->fTokenizer);
}

static void
TBinaryXMLReader_Tidy(TXMLReader *base)
{
	TBinaryXMLReader *self = (TBinaryXMLReader *)base;
	TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
	TBinaryXMLReader_TidyBuffers(self);
}

SLIM_API void
BinaryXMLReader_Initialize(TBinaryXMLReaderClass *in_class, TWBXMLTokenizerClass *in_tokenizer_class)
{
	XMLReader_Initialize(&in_class->fBase, TBinaryXMLReader_Tidy, TBinaryXMLReader_ParseOne);
	in_class->fTokenizerClass = in_tokenizer_class;
}

SLIM_API void
BinaryXMLReader_Finalize(TBinaryXMLReaderClass *in_class)
{
	XMLReader_Finalize(&in_class->fBase);
}


/*
 * WBXMLTokenResolver
 */

SLIM_API void
TWBXMLTokenResolverArg_Init(TWBXMLTokenResolverArg *self)
{
	slim_split_ss ss;
	self->fOutput.fAllocated = self->fValPrefix.fAllocated = slim_false;
	self->fOutput.fCharSet = self->fValPrefix.fCharSet = self->fStr.fCharSet = self->fExt.fCharSet = self->fOpaque.fCharSet = SLIM_CHARSET_UNKNOWN;
	SLIM_SPLIT_SS_SET(ss, slim_nil, 0);
	self->fOutput.fString = self->fValPrefix.fString = self->fStr.fString = ss;
}

SLIM_API void
TWBXMLTokenResolverArg_Tidy(TWBXMLTokenResolverArg *self)
{
	if(self->fOutput.fAllocated)
		slim_memory_free(self->fOutput.fString.s);
	if(self->fValPrefix.fAllocated)
		slim_memory_free(self->fValPrefix.fString.s);
}

slim_bool
TWBXMLTokenResolver_SetPublicID(TWBXMLTokenResolver *in_self, slim_char *in_s, slim_int in_len)
{
	if(in_self->fClass->fSetPublicID)
		return (*in_self->fClass->fSetPublicID)(in_self, in_s, in_len);
	else
		return slim_false;
}

slim_int
TWBXMLTokenResolver_HandleExtensionTag(TWBXMLTokenResolver *in_self, TBinaryXMLReader *in_reader, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fHandleExtensionTag)
		return (*in_self->fClass->fHandleExtensionTag)(in_self, in_reader, in_arg);
	else
		return SLIM_SAXHNDL_E_OK;
}

slim_int
TWBXMLTokenResolver_GetExtensionAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fGetExtensionAttrValString)
		return (*in_self->fClass->fGetExtensionAttrValString)(in_self, in_arg);
	else
		return SLIM_SAXHNDL_E_OK;
}

slim_bool
TWBXMLTokenResolver_GetTagString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fGetTagString)
		return (*in_self->fClass->fGetTagString)(in_self, in_arg);
	else
		return slim_false;
}

slim_bool
TWBXMLTokenResolver_GetAttrStartString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fGetAttrStartString)
		return (*in_self->fClass->fGetAttrStartString)(in_self, in_arg);
	else
		return slim_false;
}

slim_bool
TWBXMLTokenResolver_GetAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fGetAttrValString)
		return (*in_self->fClass->fGetAttrValString)(in_self, in_arg);
	else
		return slim_false;
}

slim_int
TWBXMLTokenResolver_ResolveStringInContent(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fResolveStringInContent)
		return (*in_self->fClass->fResolveStringInContent)(in_self, in_arg);
	else
		return SLIM_SAXHNDL_E_OK;
}

slim_int
TWBXMLTokenResolver_ResolveStringAttrVal(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fResolveStringAttrVal)
		return (*in_self->fClass->fResolveStringAttrVal)(in_self, in_arg);
	else
		return SLIM_SAXHNDL_E_OK;
}

slim_int
TWBXMLTokenResolver_ResolveEntity(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fResolveEntity)
		return (*in_self->fClass->fResolveEntity)(in_self, in_arg);
	else
		return SLIM_SAXHNDL_E_OK;
}

slim_int
TWBXMLTokenResolver_FormatOpaqueAttrVal(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *in_arg)
{
	if(in_self->fClass->fFormatOpaqueAttrVal)
		return (*in_self->fClass->fFormatOpaqueAttrVal)(in_self, in_arg);
	else
		return SLIM_SAXHNDL_E_OK;
}

SLIM_API slim_bool
TWBXMLTokenResolver_Init(TWBXMLTokenResolver *self, TWBXMLTokenResolverClass *in_class, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
	return slim_true;
}

SLIM_API void
TWBXMLTokenResolver_Tidy(TWBXMLTokenResolver *self)
{
	if(self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

SLIM_API void
WBXMLTokenResolver_Initialize(TWBXMLTokenResolverClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TWBXMLTokenResolverClass));
}

SLIM_API void
WBXMLTokenResolver_Finalize(TWBXMLTokenResolverClass *in_class)
{
}
