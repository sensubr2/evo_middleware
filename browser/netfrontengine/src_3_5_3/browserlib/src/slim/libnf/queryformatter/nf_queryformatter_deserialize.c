/*
	nf_queryformatter_deserialize.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libnf.h>

/*----------------------
 * Deserialize deserialize
 *----------------------*/

static slim_bool
slim_split_deserialize_attr(slim_split_ss *inout_ss)
{
	slim_int errflag, errcode;
	slim_split_ss ss[SLIM_SPLIT_QFMT_SPLITS];

	ss[0] = inout_ss[0];
	if(ss[0].len < 1)
		return slim_false;
	if(xxMLTokenizer_SplitAttribute(ss, slim_true, SLIM_FLAG_NONE, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
		return slim_false;
	inout_ss[SLIM_SPLIT_QFMT_ATTR_NAME] = ss[2];
	inout_ss[SLIM_SPLIT_QFMT_ATTR_VALUE] = ss[1];
	inout_ss[0] = ss[0];
	return slim_true;
}

static slim_int
TQueryFormatter_HandleInput(TQueryFormatter *self, TxxMLToken *in_token)
{
	TString name, value;
	slim_split_ss ss[SLIM_SPLIT_QFMT_SPLITS];
	slim_pix pix;
	slim_int ret = SLIM_E_OK;

	name = value = slim_nil;
	if (self->fPix == slim_pix_nil)
		return SLIM_E_GENERIC;
	SLIM_SPLIT_SS_SET(ss[0], in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len);
	while (slim_split_deserialize_attr(ss)) {
		if (name == slim_nil && slim_ss_istreq_ss(ss[SLIM_SPLIT_QFMT_ATTR_NAME].s, ss[SLIM_SPLIT_QFMT_ATTR_NAME].len, SLIM_T("name"), 4)) {
			name = String_NewSS(ss[SLIM_SPLIT_QFMT_ATTR_VALUE].s, ss[SLIM_SPLIT_QFMT_ATTR_VALUE].len);
			if (name == slim_nil) {
				ret = SLIM_E_NOMEM;
				break;
			}
		} else if (value == slim_nil && slim_ss_istreq_ss(ss[SLIM_SPLIT_QFMT_ATTR_NAME].s, ss[SLIM_SPLIT_QFMT_ATTR_NAME].len, SLIM_T("value"), 5)) {
			value = String_NewSS(ss[SLIM_SPLIT_QFMT_ATTR_VALUE].s, ss[SLIM_SPLIT_QFMT_ATTR_VALUE].len);
			if (value == slim_nil) {
				ret = SLIM_E_NOMEM;
				break;
			}
		}
	}

	if (ret != SLIM_E_NOMEM) {
		if (name != slim_nil && TString_Length(name) > 0) {
			pix = TQueryFormatter_AppendInputData(self, self->fPix, name, value);
			if (pix == slim_pix_nil) {
				ret = SLIM_E_NOMEM;
			}
		} else {
			ret = SLIM_E_GENERIC;
		}
	}
	if (name != slim_nil)
		TString_Delete(name);
	if (value != slim_nil)
		TString_Delete(value);
	return ret;
}

static slim_int
TQueryFormatter_HandleQuery(TQueryFormatter *self, TxxMLToken *in_token)
{
	TQueryFormatInput *input;
	TString name;
	slim_split_ss ss[SLIM_SPLIT_QFMT_SPLITS];
	slim_pix pix;
	slim_bool charset_flag = slim_false;

	name = slim_nil;
	if (self->fPix == slim_pix_nil)
		return SLIM_E_GENERIC;
	SLIM_SPLIT_SS_SET(ss[0], in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len);
	while (slim_split_deserialize_attr(ss)) {
		if (name == slim_nil && slim_ss_istreq_ss(ss[SLIM_SPLIT_QFMT_ATTR_NAME].s, ss[SLIM_SPLIT_QFMT_ATTR_NAME].len, SLIM_T("name"), 4)) {
			name = String_NewSS(ss[SLIM_SPLIT_QFMT_ATTR_VALUE].s, ss[SLIM_SPLIT_QFMT_ATTR_VALUE].len);
			if (name == slim_nil) {
				return SLIM_E_NOMEM;
			}
		} else if (!charset_flag && slim_ss_istreq_ss(ss[SLIM_SPLIT_QFMT_ATTR_NAME].s, ss[SLIM_SPLIT_QFMT_ATTR_NAME].len, SLIM_T("charset"), 7)) {
			TCharSetInfo *charset_info;
			charset_flag = slim_true;
			charset_info = CharSetInfo_Find(ss[SLIM_SPLIT_QFMT_ATTR_VALUE].s, ss[SLIM_SPLIT_QFMT_ATTR_VALUE].len);
			if (charset_info) {
				TQueryFormatSite *site;
				site = TQueryFormatter_LocateItem(self, self->fPix);
				site->fQuerycharset = charset_info->fBase.fID;
				TQueryFormatter_UnlocateItem(self, self->fPix);
			}
		}
	}
	if (name == slim_nil || TString_Length(name) <= 0) {
		if (name != slim_nil) {
			TString_Delete(name);
		}
		return SLIM_E_GENERIC;
	}

	pix = TQueryFormatter_AppendInputData(self, self->fPix, name, slim_nil);
	if (pix == slim_pix_nil) {
		TString_Delete(name);
		return SLIM_E_NOMEM;
	}
	input = TQueryFormatter_LocateItem(self, pix);
	input->fFlag = SLIM_QUERY_FLAG_USER;
	TQueryFormatter_UnlocateItem(self, pix);
	TString_Delete(name);

	return SLIM_E_OK;
}

static slim_int
TQueryFormatter_HandleSite(TQueryFormatter *self, TxxMLToken *in_token)
{
	TQueryFormatSite site;
	slim_split_ss ss[SLIM_SPLIT_QFMT_SPLITS];
	slim_char *name, *value;
	slim_int name_len, value_len;
	slim_bool charset_flag = slim_false;

	if (self->fPix != slim_pix_nil)
		return SLIM_E_OK;
	TQueryFormatSite_Initialize(&site, SLIM_CHARSET_US_ASCII);
	SLIM_SPLIT_SS_SET(ss[0], in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len);
	while (slim_split_deserialize_attr(ss)) {
		name = ss[SLIM_SPLIT_QFMT_ATTR_NAME].s;
		name_len = ss[SLIM_SPLIT_QFMT_ATTR_NAME].len;
		value = ss[SLIM_SPLIT_QFMT_ATTR_VALUE].s;
		value_len = ss[SLIM_SPLIT_QFMT_ATTR_VALUE].len;
		if (site.fName == slim_nil && slim_ss_istreq_ss(name, name_len, SLIM_T("name"), 4)) {
			site.fName = String_NewSS(value, value_len);
			if (site.fName == slim_nil) {
				TQueryFormatSite_Finalize(&site);
				return SLIM_E_NOMEM;
			}
		} else if (!charset_flag && slim_ss_istreq_ss(name, name_len, SLIM_T("SrcCharset"), 10)) {
			TCharSetInfo *charset_info;
			charset_flag = slim_true;
			charset_info = CharSetInfo_Find(value, value_len);
			if (charset_info)
				site.fCharset = charset_info->fBase.fID;
		}
	}

	if (site.fName == slim_nil || TString_Length(site.fName) <= 0) {
		if (site.fName != slim_nil) {
			TString_Delete(site.fName);
		}
		TQueryFormatSite_Finalize(&site);
		return SLIM_E_GENERIC;
	}

	self->fPix = TQueryFormatter_AppendSiteData(self, &site);
	if (self->fPix == slim_pix_nil) {
		TString_Delete(site.fName);
		TQueryFormatSite_Finalize(&site);
		return SLIM_E_NOMEM;
	}
	TQueryFormatSite_Finalize(&site);
	return SLIM_E_OK;
}

static slim_int
TQueryFormatter_HandleAction(TQueryFormatter *self, TxxMLToken *in_token)
{
	TQueryFormatSite *site;
	slim_split_ss ss[SLIM_SPLIT_QFMT_SPLITS];
	slim_char *name, *value;
	slim_int name_len, value_len, err;
	slim_bool method_flag = slim_false;
	slim_bool enctype_flag = slim_false;

	err = SLIM_E_OK;
	if (self->fPix == slim_pix_nil)
		return SLIM_E_GENERIC;
	SLIM_SPLIT_SS_SET(ss[0], in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len);
	site = TQueryFormatter_LockItem(self, self->fPix);
	while (slim_split_deserialize_attr(ss)) {
		name = ss[SLIM_SPLIT_QFMT_ATTR_NAME].s;
		name_len = ss[SLIM_SPLIT_QFMT_ATTR_NAME].len;
		value = ss[SLIM_SPLIT_QFMT_ATTR_VALUE].s;
		value_len = ss[SLIM_SPLIT_QFMT_ATTR_VALUE].len;
		if (site->fUrl == slim_nil && slim_ss_istreq_ss(name, name_len, SLIM_T("url"), 3)) {
			site->fUrl = URLString_NewSS(value, value_len);
			if (site->fUrl == slim_nil) {
				err = SLIM_E_NOMEM;
				break;
			}
		} else if (!method_flag && slim_ss_istreq_ss(name, name_len, SLIM_T("method"), 6)) {
			method_flag = slim_true;
			if(slim_ss_istreq_ss(value, value_len, SLIM_T("GET"), 3)) {
				site->fMethod = SLIM_CONTENT_METHOD_GET;
			}else if(slim_ss_istreq_ss(value, value_len, SLIM_T("POST"), 4)) {
				site->fMethod = SLIM_CONTENT_METHOD_POST;
			}
		} else if (!enctype_flag && slim_ss_istreq_ss(name, name_len, SLIM_T("enctype"), 7)) {
			enctype_flag = slim_true;
			if(slim_ss_istreq_ss(value, value_len, SLIM_T("URLEncoding"), 11)) {
				site->fEnctype = SLIM_CONTENT_POST_URLENCODED;
			} else if(slim_ss_istreq_ss(value, value_len, SLIM_T("Text"), 4)) {
				site->fEnctype = SLIM_CONTENT_POST_PLAINTEXT;
			} else if(slim_ss_istreq_ss(value, value_len, SLIM_T("Multipart"), 9)) {
				site->fEnctype = SLIM_CONTENT_POST_MULTIPART;
			}
		}
	}

	if (err != SLIM_E_NOMEM) {
		if (site->fUrl == slim_nil || TURLString_Length(site->fUrl) <= 0) {
			err = SLIM_E_GENERIC;
		}
	}

	TQueryFormatter_UnlockItem(self, self->fPix);
	return err;
}

static slim_int
TQueryFormatter_HandleElement(TQueryFormatter *self, TxxMLToken *in_token)
{
	slim_char *str;
	slim_int len;
	slim_int ret = SLIM_E_OK;

	str = in_token->u.Tag.fName.s;
	len = in_token->u.Tag.fName.len;
	SLIM_ASSERT(len>0);
	if(len <= 0)
		return SLIM_E_NOMEM;
	if(slim_ss_istreq_ss(str, len, SLIM_T("site"), 4)) {
		if(in_token->fBase.fType != SLIM_xxMLTOKEN_TYPE_EndTag) {
			return TQueryFormatter_HandleSite(self, in_token);
		}else{
			if (self->fPix != slim_pix_nil && !self->fActionFlag) {
				TQueryFormatter_TidySiteData(self, self->fPix);
				TQueryFormatter_RemoveItem(self, self->fPix);
				ret = SLIM_E_GENERIC;
			}
			self->fPix = slim_pix_nil;
			return ret;
		}
	}
	if(!self->fActionFlag && slim_ss_istreq_ss(str, len, SLIM_T("action"), 6)) {
		ret = TQueryFormatter_HandleAction(self, in_token);
		self->fActionFlag = slim_true;
	}
	if(!self->fQueryFlag && slim_ss_istreq_ss(str, len, SLIM_T("query"), 5)) {
		ret = TQueryFormatter_HandleQuery(self, in_token);
		self->fQueryFlag = slim_true;
	}
	if(slim_ss_istreq_ss(str, len, SLIM_T("input"), 5))
		ret = TQueryFormatter_HandleInput(self, in_token);

	if (ret != SLIM_E_OK && self->fPix != slim_pix_nil) {
		TQueryFormatter_TidySiteData(self, self->fPix);
		TQueryFormatter_RemoveItem(self, self->fPix);
		self->fPix = slim_pix_nil;
	}
	return ret;
}

static slim_int
TQueryFormatter_DeserializeHandleToken(TTokenHandler *in_hnd, TxxToken *in_token, slim_opaque in_user_data)
{
	TQueryFormatter *fmt;
	TxxMLToken *token;
	slim_int err;

	fmt = (TQueryFormatter *)in_user_data;
	err = SLIM_E_OK;

	if (in_token->fType != SLIM_xxMLTOKEN_TYPE_StartTag && 
		in_token->fType != SLIM_xxMLTOKEN_TYPE_EmptyTag &&
		in_token->fType != SLIM_xxMLTOKEN_TYPE_EndTag)
		return SLIM_TKHNDL_E_OK;
	token = (TxxMLToken *)in_token;
	err = TQueryFormatter_HandleElement(fmt, token);

	switch (err) {
	case SLIM_E_OK:
		return SLIM_TKHNDL_E_OK;
	case SLIM_E_NOMEM:
		return SLIM_TKHNDL_E_NOMEM;
	default:
		return SLIM_TKHNDL_E_GENERIC;
	}
}

/*-------------
 * Deserialize
 *-------------*/
SLIM_API slim_int
TQueryFormatter_Deserialize(TQueryFormatter *self, slim_char *in_buf, slim_int in_len, slim_int in_chset)
{
	/* I need Tokenizer */
	TReader reader;
	TReaderInput input;
	TxxMLTokenizer tokenizer;
	TxxMLTokenizerClass tokenizer_class;
	TTokenHandlerClass handler_class;
	TTokenHandler handler;
	slim_int result;
	slim_int ret;

	/* Tokenizer initialize */
	xxMLTokenizer_Initialize(&tokenizer_class);
	TTokenizer_Init((TTokenizer *)&tokenizer, (TTokenizerClass *)&tokenizer_class);

	/* TokenHandler initialize */
	TokenHandler_Initialize(&handler_class, &TQueryFormatter_DeserializeHandleToken);
	TTokenHandler_Initialize(&handler, &handler_class);
 
	/* Reader initialize */
	TReader_Initialize(&reader, (TTokenizer *)&tokenizer, &handler, (slim_opaque)self); 
	TReaderInput_Initialize(&input, in_buf, in_len, SLIM_CHARSET_UNKNOWN, slim_true);
 
	/* pix clear */
	self->fPix = slim_pix_nil;

	/* Tag flag clear */
	self->fActionFlag = slim_false;
	self->fQueryFlag = slim_false;

	/* Parse text */
	result = TReader_Parse(&reader, &input, -1);

	switch (result) {
	case SLIM_READER_E_WOULDBLOCK:
		ret = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_READER_E_NOMEM:
		ret = SLIM_E_NOMEM;
		break;
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		/* Tag parse check */
		if (self->fPix != slim_pix_nil && !self->fActionFlag) {
			TQueryFormatter_TidySiteData(self, self->fPix);
			TQueryFormatter_RemoveItem(self, self->fPix);
			self->fPix = slim_pix_nil;
			ret = SLIM_E_GENERIC;
		} else {
			ret = in_len;
		}
		break;
	default:
		ret = SLIM_E_GENERIC;
	}
 
	/* Finalize */
	TReader_Tidy(&reader);
	TTokenizer_Tidy((TTokenizer *)&tokenizer);
	xxMLTokenizer_Finalize(&tokenizer_class);

	return ret;
}
