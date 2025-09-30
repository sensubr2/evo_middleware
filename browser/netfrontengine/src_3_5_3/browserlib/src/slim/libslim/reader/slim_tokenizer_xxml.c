/*
	slim_tokenizer_xxml.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#define TxxMLToken_Init(self, type, str) ((self)->fBase.fType = (type), (self)->fBase.fWhole.s = (str), (self)->fBase.fWhole.len = 0, slim_true)

void
TxxMLToken_Tidy(TxxMLToken *self)
{
	TxxToken_Tidy(&self->fBase);
	/* slim_memset(&self->u, 0, sizeof(self->u)); */
}

slim_bool
xxMLTokenizer_SplitAfterEq(slim_split_ss *inout_ss)
{
	slim_bool result;
	slim_split_ss ss;
	ss = inout_ss[0];
	slim_ss_skipwhite(&ss.s, &ss.len);
	if(ss.len < 1 || ss.s[0] != SLIM_C('=')){
		result = slim_false;
		goto determined;
	}
	SLIM_SS_INC(ss.s, ss.len);
	slim_ss_skipwhite(&ss.s, &ss.len);
	result = slim_true;
determined:
	inout_ss[1] = inout_ss[0];
	inout_ss[1].len = ss.s - inout_ss[0].s;
	inout_ss[0] = ss;
	return result;
}


slim_int
xxMLTokenizer_TokenizeAsText(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_split_ss ss[2];
	slim_char *eol = slim_nil;

	if(!out_token)
		return SLIM_TKNZ_E_GENERIC;

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_Text, in_s);

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if(ss[0].len < 1)
		goto too_short;
	if(ss[0].s[0] == SLIM_C('<') || ss[0].s[0] == SLIM_C('&'))
		SLIM_SS_INC(ss[0].s, ss[0].len);
	while(ss[0].len > 0){
		if(!slim_splbefore_delim(ss, SLIM_T("<&\x0D\x0A")))
			break;
		switch(ss[0].s[0]){
		case SLIM_C('<'):
			if(!xxMLTokenizer_PlaintextMode(in_flag)){
				out_token->fBase.fWhole.len = ss[0].s - in_s;
				goto determined;
			}
			break;
		case SLIM_C('&'):
			if(xxMLTokenizer_NormalMode(in_flag) || xxMLTokenizer_CDATAMode(in_flag)){
				out_token->fBase.fWhole.len = ss[0].s - in_s;
				goto determined;
			}
			break;
		default:
			if (ss[0].s[0] == 0x0D){
				if (ss[0].len < 2)
					goto too_short;
				eol = ss[0].s;
				if(ss[0].s[1] == 0x0A)
					SLIM_SS_INC(ss[0].s, ss[0].len);
			}else
				eol = ss[0].s;
			break;
		}
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}
too_short:
#if 1
	/* safer way */
	if(eol)
		out_token->fBase.fWhole.len = eol - in_s;
	if(in_eof)
		out_token->fBase.fWhole.len = in_len;
	else if(out_token->fBase.fWhole.len < 1)
		return SLIM_TKNZ_E_TOOSHORT;
#else
	out_token->fBase.fWhole.len = in_len;
	if(out_token->fBase.fWhole.len < 1 && !in_eof)
			return SLIM_TKNZ_E_TOOSHORT;
#endif

determined:
	out_token->u.Text = out_token->fBase.fWhole;
	return SLIM_TKNZ_E_DETERMINED;
}

static slim_int
xxMLTokenizer_InvalidToken(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *inout_token, slim_int *out_flag, slim_int *out_err, slim_char *in_current_ptr)
{
	slim_bool ignore;
	
	ignore = xxMLTokenizer_IsStrict(in_flag);
	if(!ignore && xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_MASK_IGNORE_INVALID)){
		switch(inout_token->fBase.fType){
		case SLIM_xxMLTOKEN_TYPE_StartTag:
		case SLIM_xxMLTOKEN_TYPE_EndTag:
		case SLIM_xxMLTOKEN_TYPE_EmptyTag:
			ignore = xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_TAG);
			break;
		case SLIM_xxMLTOKEN_TYPE_Comment:
			ignore = xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_COMMENT);
			break;
		case SLIM_xxMLTOKEN_TYPE_CDSect:
			ignore = xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_CDSECT);
			break;
		case SLIM_xxMLTOKEN_TYPE_PI:
			ignore = xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_PI);
			break;
		case SLIM_xxMLTOKEN_TYPE_DTD:
			ignore = xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_DTD);
			break;
		case SLIM_xxMLTOKEN_TYPE_Reference:
			ignore = xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_REF);
			break;
		}
	}

	if(ignore){
		xxMLTokenizer_SetError(*out_flag, SLIM_xxMLTKNZ_FLAG_ERR_XML_GRAMMER);
		inout_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Unknown;
		inout_token->fBase.fWhole.len = in_current_ptr - inout_token->fBase.fWhole.s;
		return SLIM_TKNZ_E_INVAL;
	}

	xxMLTokenizer_SetError(*out_flag, SLIM_FLAG_NONE);
	return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, inout_token, out_flag, out_err);
}

slim_int
xxMLTokenizer_TokenizeAsReference(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_bool is_charref = slim_false;
	slim_split_ss ss[2];

	SLIM_ASSERT(in_len > 0 && in_s[0] == SLIM_C('&'));
	if(!xxMLTokenizer_CDATAMode(in_flag) && !xxMLTokenizer_NormalMode(in_flag))
		return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);
	
	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_Reference, in_s);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	SLIM_SS_INC(ss[0].s, ss[0].len); /* skip "&" */
	out_token->u.Ref = ss[0];
	if(ss[0].len < 1){
		*out_err = SLIM_XMLERR_GV_Reference;
		goto too_short;
	}
	ss[1].len = 0;
	if(slim_isxml_name_1st(ss[0].s[0])){
		/* entity reference */
		slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_XML_NAME);
	}else if(ss[0].s[0] == SLIM_C('#')){
		is_charref = slim_true;
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(ss[0].len < 1){
			*out_err = SLIM_XMLERR_GV_CharRef;
			goto too_short;
		}
		/* character reference */
		if(slim_isdigit(ss[0].s[0])){
			slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_DIGIT);
		}else if(ss[0].s[0] == SLIM_C('x') || ss[0].s[0] == SLIM_C('X')){
			SLIM_SS_INC(ss[0].s, ss[0].len);
			if(ss[0].len < 1){
				*out_err = SLIM_XMLERR_GV_CharRef;
				goto too_short;
			}
			if(slim_isxdigit(ss[0].s[0])){
				slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_XDIGIT);
			}
		}
	}

	if(ss[0].len < 1 && !in_eof){
		*out_err = is_charref ? SLIM_XMLERR_GV_CharRef : SLIM_XMLERR_GV_EntityRef;
		goto too_short;
	}
	if(ss[1].len < 1){
		if(ss[0].len > 0 && ss[0].s[0] == SLIM_C(';'))
			SLIM_SS_INC(ss[0].s, ss[0].len);
		*out_err = is_charref ? SLIM_XMLERR_GV_CharRef : SLIM_XMLERR_GV_Reference;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}

	out_token->u.Ref.len = ss[0].s - out_token->u.Ref.s;
	out_token->fBase.fWhole.len = ss[0].s - in_s;
	if(ss[0].len > 0 && ss[0].s[0] == SLIM_C(';')){
		out_token->fBase.fWhole.len++;
	}else if(xxMLTokenizer_IsStrict(in_flag)){
		*out_err = is_charref ? SLIM_XMLERR_GV_CharRef : SLIM_XMLERR_GV_EntityRef;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}
	return SLIM_TKNZ_E_DETERMINED;
		
too_short:
	if(!in_eof)
		return SLIM_TKNZ_E_TOOSHORT;
	return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : value string
 * inout_ss[2] : name string
 */
slim_int
xxMLTokenizer_SplitAttribute(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, slim_int *out_flag, slim_int *out_err)
{
	slim_int result;
	slim_split_ss ss[3];

	ss[0] = inout_ss[0];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_XML_DELIM_ATTR_NAME);
	inout_ss[2] = ss[1];
	result = SLIM_TKNZ_E_DETERMINED;
	if(!xxMLTokenizer_SplitAfterEq(ss)){
		if(ss[0].len < 1){
			result = SLIM_TKNZ_E_TOOSHORT;
			goto exit_without_equal;
		}else{
			if(ss[0].s[0] == SLIM_C('>') && inout_ss[2].len > 1 && inout_ss[2].s[inout_ss[2].len-1] == SLIM_C('/')){
				inout_ss[2].len--;
				ss[0].s--; ss[0].len++;
			}
			goto exit_without_equal;
		}
	}
	if(ss[0].len < 1){
		result = SLIM_TKNZ_E_TOOSHORT;
		goto exit_without_value;
	}else if(ss[0].s[0] == SLIM_C('>')){
		goto exit_without_value;
	}
	if(ss[0].s[0] == SLIM_C('\'') || ss[0].s[0] == SLIM_C('"')){
		if(!Tokenizer_SplitQuotedText(ss)){
			if (!xxMLTokenizer_IsStrict(in_flag) && in_eof){
				/* unterminated quotation. try to recover */
				/* ss[1] : skip quotation mark */
				ss[0] = ss[1];
				slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_XML_DELIM_ATTR_VALUE);
				if(ss[0].len < 1){
					result = SLIM_TKNZ_E_TOOSHORT;	
				}
			}else{
				/* unterminated quotation. ignore it.*/
				result = SLIM_TKNZ_E_TOOSHORT;
				goto exit_without_value;
			}
		}
	}else if(xxMLTokenizer_IsStrict(in_flag)){
		goto exit_without_value;
	}else{
		slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_XML_DELIM_ATTR_VALUE);
		if(ss[0].len < 1)
			result = SLIM_TKNZ_E_TOOSHORT;
	}
	inout_ss[1] = ss[1];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	inout_ss[0] = ss[0];
	return in_eof ? SLIM_TKNZ_E_DETERMINED : result;

exit_without_equal:
	inout_ss[1].s = slim_nil;
	inout_ss[1].len = 0;
	inout_ss[0] = ss[0];
	goto error_exit;

exit_without_value:
	inout_ss[1].s = ss[0].s;
	inout_ss[1].len = 0;
	inout_ss[0] = ss[0];

error_exit:
	result = in_eof ? SLIM_TKNZ_E_DETERMINED : result;
	if(xxMLTokenizer_IsStrict(in_flag) && result == SLIM_TKNZ_E_DETERMINED){
		xxMLTokenizer_SetError(*out_flag, SLIM_xxMLTKNZ_FLAG_ERR_XML_GRAMMER);
		*out_err = SLIM_XMLERR_GV_Attribute;
		return SLIM_TKNZ_E_INVAL;
	}
	return result;
}

static slim_int
xxMLTokenizer_SplitAfterAttributes(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, slim_int *out_flag, slim_int *out_err)
{
	slim_int err;
	slim_split_ss ss[3];

	err = SLIM_TKNZ_E_DETERMINED;
	ss[0] = *inout_ss;
	while(ss[0].len > 0){
		err = xxMLTokenizer_SplitAttribute(ss, in_eof, in_flag, out_flag, out_err);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		if(ss[0].len < 1)
			break;
		if(ss[0].s[0] == SLIM_C('>')){
			if(xxMLTokenizer_AsXML(in_flag) && *(ss[0].s -1) == SLIM_C('/'))
				ss[0].s--; ss[0].len++;
			break;
		}
		if(ss[0].s[0] == SLIM_C('/') && ss[0].len > 1 && ss[0].s[1] == SLIM_C('>')){
			break;
		}
	}
	*inout_ss = ss[0];
	if(ss[0].len < 1){
		*out_err = SLIM_XMLERR_GV_Attribute;
		err = in_eof ? SLIM_TKNZ_E_INVAL : SLIM_TKNZ_E_TOOSHORT;
	}
	return err;
}

slim_int
xxMLTokenizer_TokenizeAsElementTag(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_int err;
	slim_bool no_attr = slim_false;
	slim_split_ss ss[3];

	SLIM_ASSERT(in_len > 0 && in_s[0] == SLIM_C('<'));

	if(xxMLTokenizer_PlaintextMode(in_flag))
		return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_Unknown, in_s);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	if(in_len < 2){
		SLIM_SS_INC(ss[0].s, ss[0].len);
		goto too_short;
	}
	if(ss[0].s[1] == SLIM_C('/')){
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2);
		out_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_EndTag;
	}else{
		if(!xxMLTokenizer_NormalMode(in_flag))
			return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);
		SLIM_SS_INC(ss[0].s, ss[0].len);
		out_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_StartTag;
	}

	/* split name */
	if(!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_XML_DELIM_ELEM_NAME)){
		goto too_short;
	}
	if(ss[0].s[0] == SLIM_C('>')){
		if(ss[1].len > 0 && ss[1].s[ss[1].len-1] == SLIM_C('/')){
			ss[1].len--;
			ss[0].s--; ss[0].len++;
		}
		no_attr = slim_true;
	}else{
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
		if(ss[0].len < 1)
			goto too_short;
		if(ss[0].s[0] == SLIM_C('>')){
			no_attr = slim_true;
		}else if(ss[0].s[0] == SLIM_C('/')){
			if(ss[0].len < 2)
				goto too_short;
			if(ss[0].s[1] == SLIM_C('>'))
				no_attr = slim_true;
		}
	}

	slim_splbefore_span_ctype(&ss[1], SLIM_CLIB_CTYPE_XML_NAME);
	if(ss[1].len > 0){
		/* invalid name */
		if(!xxMLTokenizer_NormalMode(in_flag) || xxMLTokenizer_IsStrict(in_flag)){
			goto invalid_token;
		}
		ss[2].len = 0;
	}
	out_token->u.Tag.fName = ss[2];

	/* split attributes */
	out_token->u.Tag.fAttrs = ss[0];
	if(no_attr){
		out_token->u.Tag.fAttrs.len = 0;
	}else if(out_token->fBase.fType == SLIM_xxMLTOKEN_TYPE_EndTag && xxMLTokenizer_IsStrict(in_flag)){
		*out_err = SLIM_XMLERR_GV_ETag;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}else{		
		
		err = xxMLTokenizer_SplitAfterAttributes(ss, in_eof, in_flag, out_flag, out_err);
		if(err != SLIM_TKNZ_E_DETERMINED){
			if(err == SLIM_TKNZ_E_TOOSHORT && !in_eof)
				return SLIM_TKNZ_E_TOOSHORT;
			return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
		}
		out_token->u.Tag.fAttrs.len = ss[0].s - out_token->u.Tag.fAttrs.s;
	}

	/* check empty tag */
	if(ss[0].s[0] == SLIM_C('/')){
		SLIM_ASSERT(ss[0].len > 1 && ss[0].s[1] == SLIM_C('>'));
		SLIM_SS_INC(ss[0].s, ss[0].len);
		if(xxMLTokenizer_AsXML(in_flag)){
			if(out_token->fBase.fType == SLIM_xxMLTOKEN_TYPE_StartTag)
				out_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_EmptyTag;
			else if(xxMLTokenizer_IsStrict(in_flag))
				goto invalid_token;
		}
	}
	SLIM_SS_INC(ss[0].s, ss[0].len); /* skip ">" */
	out_token->fBase.fWhole.len = ss[0].s - in_s;
	return SLIM_TKNZ_E_DETERMINED;

too_short:
	if(!in_eof)
		return SLIM_TKNZ_E_TOOSHORT;

invalid_token:
	switch(out_token->fBase.fType){
	case SLIM_xxMLTOKEN_TYPE_EndTag:
		*out_err = SLIM_XMLERR_GV_ETag;
		break;
	case SLIM_xxMLTOKEN_TYPE_StartTag:
		*out_err = SLIM_XMLERR_GV_STag;
		break;
	default:
		*out_err = SLIM_XMLERR_GV_Element;
		break;
	}
	return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);

}

slim_int
xxMLTokenizer_TokenizeAsPI(slim_char *in_s, slim_int in_len, slim_bool in_eof,  slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_split_ss ss[2];
	slim_bool ok;
	
	SLIM_ASSERT(in_len > 1 && in_s[0] == SLIM_C('<') && in_s[1] == SLIM_C('?'));
	if (!xxMLTokenizer_NormalMode(in_flag))
		return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_PI, in_s);
	
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (in_len < 3){
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, ss[0].len);
		goto too_short;
	}

	if(xxMLTokenizer_AsXML(in_flag)){
		ok = slim_splafter_str(ss, SLIM_T("?>"));
	}else{
		ok = slim_splafter_char(ss, SLIM_C('>'));
	}
	if(!ok)
		goto too_short;

	out_token->fBase.fWhole = ss[1];
	ss[0] = ss[1];
	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 2); /* skip "<?" */
	
	if(xxMLTokenizer_AsXML(in_flag) || (ss[0].len > 1 && ss[0].s[ss[0].len-2] == SLIM_C('?')))
		ss[0].len--; /* remove "?" */
	ss[0].len--; /* remove ">" */
	slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
	out_token->u.PI.fTarget = ss[1];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	out_token->u.PI.fData = ss[0];
	return SLIM_TKNZ_E_DETERMINED;

too_short:
	if(in_eof){
		*out_err = SLIM_XMLERR_GV_PI;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}
	return SLIM_TKNZ_E_TOOSHORT;
}

slim_int
xxMLTokenizer_TokenizeAsUnknownTag(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_int err;

	if(xxMLTokenizer_IsStrict(in_flag)){
		out_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Unknown;
		SLIM_SPLIT_SS_SET(out_token->fBase.fWhole, in_s, in_len);
		SLIM_SS_INC(out_token->fBase.fWhole.s, out_token->fBase.fWhole.len);
		xxMLTokenizer_SetError(*out_flag, SLIM_xxMLTKNZ_FLAG_ERR_XML_GRAMMER);
		*out_err = SLIM_XMLERR_GV_Element;
		return SLIM_TKNZ_E_INVAL;
	}
	err = xxMLTokenizer_TokenizeAsElementTag(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);
	out_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Unknown;
	return err;
}

slim_int
xxMLTokenizer_TokenizeAsComment(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_split_ss ss[3];

	/* Never tokenize as text if it is inside a script element */
	if (!xxMLTokenizer_ScriptMode(in_flag) &&
		((in_flag & (SLIM_xxMLTKNZ_FLAG_AS_HTML|SLIM_xxMLTKNZ_FLAG_AS_XML)) == SLIM_xxMLTKNZ_FLAG_AS_HTML) &&
		(in_flag & SLIM_xxMLTKNZ_MASK_MODE)) {
		return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);
	}

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_Comment, in_s);

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	if (ss[0].len < 7) {
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, ss[0].len);
		goto too_short;
	}

	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 4);
	out_token->u.Comment = ss[0];
	if (slim_splbefore_str2(ss, SLIM_T("-->"), 3)) {
		out_token->u.Comment = ss[1];
		out_token->fBase.fWhole.len = (ss[0].s + 3) - in_s;
		return SLIM_TKNZ_E_DETERMINED;
	}
	if (in_eof && !xxMLTokenizer_IsStrict(in_flag)) {
		ss[0] = out_token->u.Comment;
		if (xxMLTokenizer_ScriptMode(in_flag)) {
			return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);
		}
		if (slim_splbefore_char(ss, SLIM_C('>'))) {
			out_token->u.Comment = ss[1];
			out_token->fBase.fWhole.len = (ss[0].s + 1) - in_s;
			return SLIM_TKNZ_E_DETERMINED;
		}
	}
too_short:
	if (in_eof) {
		*out_err = SLIM_XMLERR_GV_Comment;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}
	return SLIM_TKNZ_E_TOOSHORT;
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : system literal
 * inout_ss[2] : public literal
 */
slim_int
xxMLTokenizer_SplitExternalID(slim_split_ss *inout_ss, slim_bool in_is_strict_mode, slim_bool in_system)
{
	slim_split_ss ss[3], prev;
	slim_bool ok;

	ss[0] = *inout_ss;
	if(ss[0].len < 6)
		goto too_short;
	if(in_system){
		if(in_is_strict_mode)
			ok = slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("SYSTEM"));
		else
			ok = slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_SS("SYSTEM"));
	}else{
		if(in_is_strict_mode)
			ok = slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("PUBLIC"));
		else
			ok = slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_SS("PUBLIC"));
	}
	if(!ok)
		return SLIM_TKNZ_E_INVAL;

	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 6);
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if(ss[0].len < 1)
		goto too_short;
	if(ss[0].s[0] != SLIM_C('"') && ss[0].s[0] != SLIM_C('\''))
		return SLIM_TKNZ_E_INVAL;

	if(!Tokenizer_SplitQuotedText(ss))
		goto too_short;

	if(in_system){
		inout_ss[2].len = 0;
		inout_ss[1] = ss[1];
		inout_ss[0] = ss[0];
		return SLIM_TKNZ_E_DETERMINED;
	}

	inout_ss[2] = ss[1];
	prev = ss[0];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if(ss[0].len < 1)
		goto too_short;
	if(ss[0].s[0] != SLIM_C('"') && ss[0].s[0] != SLIM_C('\'')){
		/* system literal is omitted */
		inout_ss[1].len = 0;
		inout_ss[0] = prev;
		return in_is_strict_mode ? SLIM_TKNZ_E_INVAL : SLIM_TKNZ_E_DETERMINED;
	}
	if(!Tokenizer_SplitQuotedText(ss))
		goto too_short;

	inout_ss[1] = ss[1];
	inout_ss[0] = ss[0];
	return SLIM_TKNZ_E_DETERMINED;

too_short:
	SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, inout_ss[0].len);
	return SLIM_TKNZ_E_TOOSHORT;
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : markup declaration
 */
static slim_int
xxMLTokenizer_SplitAfterMarkupDecl(slim_split_ss *inout_ss, slim_int in_flag)
{
	slim_split_ss ss[2];
	slim_int nest = 0;
	ss[0] = *inout_ss;
	SLIM_SS_INC(ss[0].s, ss[0].len); /* skip '[' */
	inout_ss[1] = ss[0];
	while(ss[0].len > 0){
		if(!slim_splbefore_delim(ss, SLIM_T("[]")))
			return SLIM_TKNZ_E_TOOSHORT;
		/* Ugh! should consider DTD syntax */
		if(ss[0].s[0] == SLIM_C('['))
			nest++;
		else{
			if(nest == 0){
				inout_ss[1].len = ss[0].s - inout_ss[1].s;
				SLIM_SS_INC(ss[0].s, ss[0].len);
				inout_ss[0] = ss[0];
				return SLIM_TKNZ_E_DETERMINED;
			}
			nest--;
		}
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}
	return SLIM_TKNZ_E_TOOSHORT;
}

slim_int
xxMLTokenizer_TokenizeAsDTD(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_split_ss ss[3];
	slim_int err;
	slim_bool is_strict_mode, is_system;

	if(!xxMLTokenizer_NormalMode(in_flag))
		return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_DTD, in_s);

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	is_strict_mode = xxMLTokenizer_IsStrict(in_flag);
	if(is_strict_mode ? !slim_splafter_str(ss, SLIM_T("<!DOCTYPE")) : !slim_splafter_istr(ss, SLIM_T("<!DOCTYPE"))){
		*out_err = SLIM_XMLERR_GV_doctypedecl;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if(!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_XML_DELIM_ELEM_NAME)){
		*out_err = SLIM_XMLERR_GV_doctypedecl;
		goto too_short;
	}
	/* Ugh! validate name */
	out_token->u.DTD.fName = ss[1];
	out_token->u.DTD.fPublic.s = slim_nil; out_token->u.DTD.fPublic.len = 0;
	out_token->u.DTD.fSystem.s = slim_nil; out_token->u.DTD.fSystem.len = 0;
	out_token->u.DTD.fMarkupDecl.s = slim_nil; out_token->u.DTD.fMarkupDecl.len = 0;

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	while(ss[0].len > 0){
		switch(ss[0].s[0]){
		case SLIM_C('S'):
		case SLIM_C('P'):
split_external_id:
			is_system = (ss[0].s[0] == SLIM_C('S'));
			if(!is_strict_mode && !is_system)
				is_system = (ss[0].s[0] == SLIM_C('s'));
			err = xxMLTokenizer_SplitExternalID(ss, is_strict_mode, is_system);
			if(err == SLIM_TKNZ_E_DETERMINED){
				out_token->u.DTD.fPublic = ss[2];
				out_token->u.DTD.fSystem = ss[1];
			}else{
				*out_err = SLIM_XMLERR_GV_ExternalID;
			}
			break;
		case SLIM_C('['):
			err = xxMLTokenizer_SplitAfterMarkupDecl(ss, in_flag);
			if(err == SLIM_TKNZ_E_DETERMINED){
				out_token->u.DTD.fMarkupDecl = ss[1];
			}else{
				*out_err = SLIM_XMLERR_GV_doctypedecl;
			}
			break;
		case SLIM_C('>'):
			out_token->fBase.fWhole.len = (ss[0].s + 1) - in_s;
			return SLIM_TKNZ_E_DETERMINED;
		case SLIM_C('s'):
		case SLIM_C('p'):
			if(!is_strict_mode)
				goto split_external_id;
			/* fall through */
		default:
			*out_err = SLIM_XMLERR_GV_doctypedecl;
			err = SLIM_TKNZ_E_INVAL;
			break;
		}		
		switch(err){
		case SLIM_TKNZ_E_TOOSHORT:
			goto too_short;
		case SLIM_TKNZ_E_INVAL:
			if(is_strict_mode){
				return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
			}
			slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_XML_DELIM_ELEM_NAME);
			break;
		case SLIM_TKNZ_E_DETERMINED:
			break;
		}
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	}
too_short:
	if(in_eof)
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	return SLIM_TKNZ_E_TOOSHORT;
}

slim_int
xxMLTokenizer_TokenizeAsCDSect(slim_char *in_s, slim_int in_len, slim_bool in_eof, slim_int in_flag, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_split_ss ss[2];
	slim_bool is_strict_mode;
	if (((in_flag & (SLIM_xxMLTKNZ_FLAG_AS_HTML|SLIM_xxMLTKNZ_FLAG_AS_XML)) == SLIM_xxMLTKNZ_FLAG_AS_HTML) &&
		(in_flag & SLIM_xxMLTKNZ_MASK_MODE))
		return xxMLTokenizer_TokenizeAsText(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err);

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_CDSect, in_s);

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	is_strict_mode = xxMLTokenizer_IsStrict(in_flag);
	if(is_strict_mode ? !slim_splafter_str(ss, SLIM_T("<![CDATA[")) : !slim_splafter_istr(ss, SLIM_T("<![CDATA["))){
		*out_err = SLIM_XMLERR_GV_CDStart;
		return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
	}
	out_token->u.CDSect = ss[0];
	if(!slim_splbefore_str(ss, SLIM_T("]]>"))){
		if(!in_eof)
			return SLIM_TKNZ_E_TOOSHORT;
		if(is_strict_mode || xxMLTokenizer_CheckFlag(in_flag, SLIM_xxMLTKNZ_FLAG_IGNORE_INVALID_CDSECT)){
			*out_err = SLIM_XMLERR_GV_CDEnd;
			return xxMLTokenizer_InvalidToken(in_s, in_len, in_eof, in_flag, out_token, out_flag, out_err, ss[0].s);
		}
	}
	out_token->u.CDSect.len = ss[0].s - out_token->u.CDSect.s;
	slim_splafter_str(ss, SLIM_T("]]>"));
	out_token->fBase.fWhole.len = ss[0].s - in_s;
	return SLIM_TKNZ_E_DETERMINED;
}

static TxxToken *
TxxMLTokenizer_CurrentToken(TTokenizer *in_base)
{
	TxxMLTokenizer *self = (TxxMLTokenizer *)in_base;
	return &self->fCurrentToken.fBase;
}


static slim_int
TxxMLTokenizer_ReadX(slim_int in_flag, TReaderInput *in_input, TxxMLToken *out_token, slim_int *out_flag, slim_int *out_err)
{
	slim_split_ss ss;
	
	SLIM_SPLIT_SS_SET(ss, TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));

	TxxMLToken_Init(out_token, SLIM_xxMLTOKEN_TYPE_Unknown, ss.s);
	
	if(ss.s[0] == SLIM_C('&'))
		return xxMLTokenizer_TokenizeAsReference(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
	if(ss.s[0] != SLIM_C('<'))
		return xxMLTokenizer_TokenizeAsText(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
	if(ss.len < 2)
		goto too_short;

	switch(ss.s[1]){
	case SLIM_C('/'):
		return xxMLTokenizer_TokenizeAsElementTag(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
	case SLIM_C('?'):
		return xxMLTokenizer_TokenizeAsPI(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
	case SLIM_C('!'):
		if(ss.len < 4)
			goto too_short;
		if(ss.s[2] == SLIM_C('-') && ss.s[3] == SLIM_C('-')){
			return xxMLTokenizer_TokenizeAsComment(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
		}
		if(ss.len < 9)
			goto too_short;
		if(xxMLTokenizer_IsStrict(in_flag) ? slim_ss_prefix_ss(ss.s, ss.len, SLIM_SS("<!DOCTYPE")) : slim_ss_iprefix_ss(ss.s, ss.len, SLIM_SS("<!DOCTYPE")))
			return xxMLTokenizer_TokenizeAsDTD(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
		if(xxMLTokenizer_IsStrict(in_flag) ? slim_ss_prefix_ss(ss.s, ss.len, SLIM_SS("<![CDATA[")) : slim_ss_iprefix_ss(ss.s, ss.len, SLIM_SS("<![CDATA[")))
			return xxMLTokenizer_TokenizeAsCDSect(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
		return xxMLTokenizer_TokenizeAsUnknownTag(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
	default:
		if(xxMLTokenizer_AsXML(in_flag)){
			if(xxMLTokenizer_IsStrict(in_flag)){
				if(slim_isxml_name_1st(ss.s[1]) || slim_isnonascii(ss.s[1])){
					return xxMLTokenizer_TokenizeAsElementTag(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
				}else{
					*out_err = SLIM_XMLERR_GV_STag;
					return SLIM_TKNZ_E_INVAL;
				}
			}else{
				return xxMLTokenizer_TokenizeAsElementTag(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
			}
		}else{
			if(slim_isalpha(ss.s[1])){
				return xxMLTokenizer_TokenizeAsElementTag(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
			}
			return xxMLTokenizer_TokenizeAsText(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err);
		}
	}
too_short:
	if(TReaderInput_HasEOF(in_input)){
		*out_err = SLIM_XMLERR_GV_Element;
		return xxMLTokenizer_InvalidToken(ss.s, ss.len, TReaderInput_HasEOF(in_input), in_flag, out_token, out_flag, out_err, ss.s + 1 /* skip '<' */);
	}
	return SLIM_TKNZ_E_TOOSHORT;
}

static slim_int
TxxMLTokenizer_Read(TTokenizer *base, TReaderInput *in_input)
{
	TxxMLTokenizer *self = (TxxMLTokenizer *)base;

	return TxxMLTokenizer_ReadX(self->fFlag, in_input, &self->fCurrentToken, &self->fFlag, &self->fErrorCode);
}

slim_int
TxxMLTokenizer_PeekNextToken(TxxMLTokenizer *self, TReaderInput *in_input, TxxMLToken *out_token)
{
	slim_int flag, errcode;
	return TxxMLTokenizer_ReadX(self->fFlag, in_input, out_token, &flag, &errcode);
}

static void
TxxMLTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TxxMLTokenizer *self = (TxxMLTokenizer *)in_base;
	TxxMLToken_Tidy(&self->fCurrentToken);
	self->fCurrentToken.fBase.fCharSet = in_charset;
}

static slim_bool
TxxMLTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	TxxMLTokenizer *self = (TxxMLTokenizer *)in_base;
	TxxMLTokenizerClass *myclass = (TxxMLTokenizerClass *)in_base_class;
	self->fFlag = myclass->fDefaultFlag;
	self->fErrorCode = SLIM_XMLERR_GV_NONE;
	return slim_true;
}

/* class method */
void
xxMLTokenizer_Initialize(TxxMLTokenizerClass *in_class)
{
	Tokenizer_Initialize(&in_class->fBase, sizeof(TxxMLTokenizer), TxxMLTokenizer_CurrentToken, TxxMLTokenizer_Read, TxxMLTokenizer_ResetToken, TxxMLTokenizer_Init, slim_nil);
	in_class->fDefaultFlag = SLIM_FLAG_NONE;
}

void
xxMLTokenizer_Finalize(TxxMLTokenizerClass *in_class)
{
}

/* Utility */
slim_bool
xxMLTokenizer_ParseReference(slim_char *in_s, slim_int in_len, slim_bool in_is_strict_mode, slim_int *out_code)
{
	slim_int code, t_len;

	if(in_len == 0){
		goto length_error;
	}

	if(in_s[0] == SLIM_C('#')){
		if(in_len == 1){
			goto length_error;
		}
		if(in_s[1] == SLIM_C('x') || in_s[1] == SLIM_C('X'))
			code = slim_ss_strtoui(in_s +2, in_len -2, slim_nil, &t_len, 16);
		else
			code = slim_ss_strtoui(in_s +1, in_len -1, slim_nil, &t_len, 10);
		if(out_code)
			*out_code = code;
		return (t_len == 0);
	}

	code = 0;
	switch(in_s[0]){
	case SLIM_C('A'):
		if(in_is_strict_mode)
			break;
		/* fall through */
	case SLIM_C('a'):
		if(in_len == 1){
			break;
		}
		if(in_s[1] == SLIM_C('p') || in_s[1] == SLIM_C('P')){
			if(in_is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_SS("apos")) : slim_ss_istreq_ss(in_s, in_len, SLIM_SS("apos")))
				code = 39;
		}else{
			if(in_is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_SS("amp")) : slim_ss_istreq_ss(in_s, in_len, SLIM_SS("amp")))
				code = 38;
		}
		break;
	case SLIM_C('Q'):
		if(in_is_strict_mode)
			break;
		/* fall through */
	case SLIM_C('q'):
		if(in_is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_SS("quot")) : slim_ss_istreq_ss(in_s, in_len, SLIM_SS("quot")))
			code = 34;
		break;
	case SLIM_C('L'):
		if(in_is_strict_mode)
			break;
		/* fall through */
	case SLIM_C('l'):
		if(in_is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_SS("lt")): slim_ss_istreq_ss(in_s, in_len, SLIM_SS("lt")))
			code = 60;
		break;
	case SLIM_C('G'):
		if(in_is_strict_mode)
			break;
		/* fall through */
	case SLIM_C('g'):
		if(in_is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_SS("gt")) : slim_ss_istreq_ss(in_s, in_len, SLIM_SS("gt")))
			code = 62;
		break;
	}

	if(out_code)
		*out_code = code;
	return (code != 0);
length_error:
	if(out_code)
		*out_code = 0;
	return slim_true;
}

/* NOTE: in_conv_class may be nil */
slim_int
xxMLTokenizer_ConvertUnicodeChar(slim_char *out_buf, slim_int in_code, slim_int in_to_charset)
{
	slim_int conv_len;
	slim_split_ss ss;
	slim_byte one_char[2];
	one_char[0] = (slim_char)((in_code & 0xFF00) >> 8);
	one_char[1] = (slim_char)(in_code & 0x00FF);
	SLIM_SPLIT_SS_SET(ss, one_char, 2);
	conv_len = CharSet_Convert(out_buf, &ss, in_to_charset, SLIM_CHARSET_UTF_16BE);
	if(conv_len > 0)
		return conv_len;
	if(in_code == 0xA0){
		one_char[0] = 0x00;
		one_char[1] = 0x20;
	}else{
		one_char[0] = 0x00;
		one_char[1] = SLIM_C('?');
	}
	SLIM_SPLIT_SS_SET(ss, one_char, 2);
	return CharSet_Convert(out_buf, &ss, in_to_charset, SLIM_CHARSET_UTF_16BE);
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : identifier-or-value string
 * inout_ss[2] : name string
 * inout_ss[3] : type string
 */
slim_int
xxMLTokenizer_SplitMarkupDecl(slim_split_ss *inout_ss, slim_int in_flag, slim_int *out_flag)
{
	slim_split_ss ss[4];
	slim_bool is_strict_mode;

	*out_flag = SLIM_FLAG_NONE;

	is_strict_mode = xxMLTokenizer_IsStrict(in_flag);

	ss[0] = inout_ss[0];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if (ss[0].len < 2 || !slim_ss_streq_ss(&ss[0].s[0], 2, SLIM_T("<!"), 2)) {
		return SLIM_TKNZ_E_INVAL;
	}
	if (!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
		return SLIM_TKNZ_E_TOOSHORT;
	}
	SLIM_SS_FORWARD(ss[1].s, ss[1].len, 2); /* skip "<!" */
	inout_ss[3] = ss[1];

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if ((is_strict_mode ? slim_ss_streq_cs(inout_ss[3].s, inout_ss[3].len, SLIM_T("ENTITY")) : slim_ss_istreq_cs(inout_ss[3].s, inout_ss[3].len, SLIM_T("ENTITY")))) {
		if (ss[0].len > 0 && ss[0].s[0] == SLIM_C('%')) {
			/* case of Parameter-entity references. */
			slim_split_ss ss2[2];
			ss2[0] = ss[0];
			SLIM_SS_INC(ss2[0].s, ss2[0].len); /* skip '%' */
			if (!slim_splbefore_span_ctype(ss2, SLIM_CLIB_CTYPE_WHITE)) {
				return SLIM_TKNZ_E_TOOSHORT;
			}
			if (!slim_splbefore_delim_ctype(ss2, SLIM_CLIB_CTYPE_WHITE)) {
				return SLIM_TKNZ_E_TOOSHORT;
			}
			inout_ss[2].s = ss[0].s;
			inout_ss[2].len = ss2[0].s - ss[0].s;
			ss[0].s = ss2[0].s;
			ss[0].len -= inout_ss[2].len;
			*out_flag |= SLIM_xxMLTKNZ_FLAG_MARKUPDECL_ENTITY_PEDECL;
		} else {
			if (!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
				return SLIM_TKNZ_E_TOOSHORT;
			}
			inout_ss[2] = ss[1];
			*out_flag |= SLIM_xxMLTKNZ_FLAG_MARKUPDECL_ENTITY_GEDECL;
		}
	} else {
		if (!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
		inout_ss[2] = ss[1];
	}

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if (!slim_splbefore_char(ss, SLIM_C('>'))) {
		return SLIM_TKNZ_E_TOOSHORT;;
	}
	SLIM_SS_INC(ss[0].s, ss[0].len); /* skip '>' */
	inout_ss[1] = ss[1];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	inout_ss[0] = ss[0];
	
	return SLIM_TKNZ_E_DETERMINED;
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : default value string
 * inout_ss[2] : default mode string
 * inout_ss[3] : attrtype string
 * inout_ss[4] : name string
 */
slim_int
xxMLTokenizer_SplitAttrDef(slim_split_ss *inout_ss, slim_int in_flag)
{
	slim_split_ss ss[5];
	slim_bool is_strict_mode;

	is_strict_mode = xxMLTokenizer_IsStrict(in_flag);

	ss[0] = inout_ss[0];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);

	if (!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
		return SLIM_TKNZ_E_TOOSHORT;
	}
	inout_ss[4] = ss[1];

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);

	if (ss[0].len < 1) {
		return SLIM_TKNZ_E_TOOSHORT;
	}

	if (ss[0].s[0] == SLIM_C('(')) {
		if (!slim_splafter_char(ss, SLIM_C(')'))) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
	} else if ((ss[0].len > 8) && (is_strict_mode ? slim_ss_streq_ss(ss[0].s, 8, SLIM_T("NOTATION"), 8) :slim_ss_istreq_ss(ss[0].s, 8, SLIM_T("NOTATION"), 8))) {
		if (!slim_splafter_char(ss, SLIM_C(')'))) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
	} else {
		if (!slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
	}
	inout_ss[3] = ss[1];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);

	if (ss[0].len < 1) {
		return SLIM_TKNZ_E_TOOSHORT;
	}

	if (ss[0].s[0] == SLIM_C('"')) {
		slim_split_ss ss2[2];
		ss2[0] = ss[0];
		SLIM_SS_INC(ss2[0].s, ss2[0].len);
		if (!slim_splboth_char(ss2, SLIM_C('"'))) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
		inout_ss[2].s = slim_nil;
		inout_ss[2].len = 0;
		inout_ss[1].s = ss[0].s;
		inout_ss[1].len = ss2[0].s - ss[0].s;
		ss[0] = ss2[0];
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
		inout_ss[0] = ss[0];

		return SLIM_TKNZ_E_DETERMINED;
	} else if ((ss[0].len > 6) && (slim_ss_streq_ss(ss[0].s, 6, SLIM_T("#FIXED"), 6))) {
		slim_split_ss ss2[2];
		ss2[0] = ss[0];
		if (!slim_splafter_char(ss2, SLIM_C('"'))) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
		if (!slim_splboth_char(ss2, SLIM_C('"'))) {
			return SLIM_TKNZ_E_TOOSHORT;
		}
		inout_ss[2].s = ss[0].s;
		inout_ss[2].len = 6;
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 6);
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
		inout_ss[1].s = ss[0].s;
		inout_ss[1].len = ss2[0].s - ss[0].s;
		ss[0] = ss2[0];
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
		inout_ss[0] = ss[0];

		return SLIM_TKNZ_E_DETERMINED;
	} else if (ss[0].s[0] == SLIM_C('#')) {
		if (slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
			inout_ss[2].s = slim_nil;
			inout_ss[2].len = 0;
			inout_ss[1] = ss[1];
			inout_ss[0] = ss[0];
			return SLIM_TKNZ_E_DETERMINED;
		}
		inout_ss[2] = ss[1];
		inout_ss[1].s = slim_nil;
		inout_ss[1].len = 0;
		inout_ss[0] = ss[0];
		return SLIM_TKNZ_E_DETERMINED;
	}

	return SLIM_TKNZ_E_INVAL;
}

/* HTMLTokenizer */

static slim_bool
THTMLTokenizer_CompareAndSetModeTerminator(THTMLTokenizer *self, TxxMLToken *in_token, slim_char *in_cs, slim_int in_len)
{
	if (slim_ss_istreq_ss(in_token->u.Tag.fName.s, in_token->u.Tag.fName.len, in_cs, in_len)) {
		self->fModeTerminator = in_cs;
		return slim_true;
	}
	return slim_false;
}

static slim_int
THTMLTokenizer_Read(TTokenizer *base, TReaderInput *in_input)
{
	slim_bool ok, as_text = slim_false;
	slim_int err;
	THTMLTokenizer *self = (THTMLTokenizer *)base;
	TxxMLToken *token;
	err = TxxMLTokenizer_Read(base, in_input);
	if(err != SLIM_TKNZ_E_DETERMINED || !self->fModeControl)
		return err;

	token = (TxxMLToken *)TTokenizer_CurrentToken(base);
	switch(token->fBase.fType){
	case SLIM_xxMLTOKEN_TYPE_StartTag:
		if(THTMLTokenizer_Mode(self) != SLIM_xxMLTKNZ_FLAG_MODE_NORMAL){
			as_text = slim_true;
			break;
		}
		switch(slim_tolower(token->u.Tag.fName.s[0])){
		case SLIM_C('t'):
			ok = THTMLTokenizer_CompareAndSetModeTerminator(self, token, SLIM_T("title"), 5);
			ok = ok || THTMLTokenizer_CompareAndSetModeTerminator(self, token, SLIM_T("textarea"), 8);
			if (ok) {
				THTMLTokenizer_SetMode(self, SLIM_xxMLTKNZ_FLAG_MODE_CDATA);
			}
			break;
		case SLIM_C('s'):
			ok = THTMLTokenizer_CompareAndSetModeTerminator(self, token, SLIM_T("script"), 6);
			ok = ok || THTMLTokenizer_CompareAndSetModeTerminator(self, token, SLIM_T("style"), 5);
			goto script_common;
		case SLIM_C('x'):
			ok = THTMLTokenizer_CompareAndSetModeTerminator(self, token, SLIM_T("xmp"), 3);
		script_common:
			if (ok) {
				THTMLTokenizer_SetMode(self, SLIM_xxMLTKNZ_FLAG_MODE_SCRIPT);
			}
			break;
		case SLIM_C('p'):
			if (THTMLTokenizer_CompareAndSetModeTerminator(self, token, SLIM_T("plaintext"), 9)) {
				THTMLTokenizer_SetMode(self, SLIM_xxMLTKNZ_FLAG_MODE_PTEXT);
			}
			break;
		default:
			break;
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_EndTag:
		if(THTMLTokenizer_Mode(self) == SLIM_xxMLTKNZ_FLAG_MODE_NORMAL)
			break;
		if(!self->fModeTerminator){
			THTMLTokenizer_SetMode(self, SLIM_xxMLTKNZ_FLAG_MODE_NORMAL);
			break;
		}
		if(slim_ss_istreq_cs(token->u.Tag.fName.s, token->u.Tag.fName.len, self->fModeTerminator)){
			self->fModeTerminator = slim_nil;
			THTMLTokenizer_SetMode(self, SLIM_xxMLTKNZ_FLAG_MODE_NORMAL);
		}else{
			as_text = slim_true;
		}
		break;
	default:
		break;
	}
	if(as_text){
		token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
		token->u.Text = token->fBase.fWhole;
	}
	return err;
}

static slim_bool
THTMLTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	THTMLTokenizer *self = (THTMLTokenizer *)in_base;
	TxxMLTokenizer_Init(in_base, in_base_class);
	TxxMLTokenizer_SetFlag(&self->fBase, SLIM_xxMLTKNZ_FLAG_AS_HTML);
	self->fModeTerminator = slim_nil;
	self->fModeControl = slim_false;
	return slim_true;
}

void
HTMLTokenizer_Initialize(THTMLTokenizerClass *in_class)
{
	xxMLTokenizer_Initialize(&in_class->fBase);
	in_class->fBase.fBase.fInit = THTMLTokenizer_Init;
	in_class->fBase.fBase.fRead = THTMLTokenizer_Read;
}

void
HTMLTokenizer_Finalize(THTMLTokenizerClass *in_class)
{
	xxMLTokenizer_Finalize(&in_class->fBase);
}

/* XMLTokenizer */

/* output:
 * inout_ss[0]: trailing string
 * inout_ss[1]: value of "encoding"
 */
static slim_bool
XMLTokenizer_ParseXMLDecl_Encoding(slim_bool in_is_strict_mode, slim_split_ss *inout_ss)
{
	slim_split_ss ss[3];
	ss[0] = inout_ss[0];
	if(in_is_strict_mode ? !slim_splafter_str(ss, SLIM_T("encoding")) : !slim_splafter_istr(ss, SLIM_T("encoding")))
		return slim_false;
	if(!xxMLTokenizer_SplitAfterEq(ss))
		return slim_false;
	if(!Tokenizer_SplitQuotedText(ss))
		return slim_false;
	inout_ss[0] = ss[0];
	inout_ss[1] = ss[1];
	if(!slim_isalpha(ss[1].s[0]))
		return slim_false;
	slim_splbefore_span_ctype(&ss[1], SLIM_CLIB_CTYPE_XML_ENCODING_NAME);
	if(ss[1].len > 0)
		return slim_false;
	return slim_true;
}

/* output:
 * inout_ss[0]: trailing string
 * inout_ss[1]: value of standalone ("yes" or "no")
 */
static slim_bool
XMLTokenizer_ParseXMLDecl_SDDecl(slim_bool in_is_strict_mode, slim_split_ss *inout_ss, slim_bool *out_standalone)
{
	slim_split_ss ss[3];
	ss[0] = inout_ss[0];
	if(in_is_strict_mode ? !slim_splafter_str(ss, SLIM_T("standalone")) : !slim_splafter_istr(ss, SLIM_T("standalone")))
		return slim_false;
	if(!xxMLTokenizer_SplitAfterEq(ss))
		return slim_false;
	if(!Tokenizer_SplitQuotedText(ss))
		return slim_false;
	inout_ss[0] = ss[0];
	inout_ss[1] = ss[1];
	if(in_is_strict_mode ? slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_SS("yes")) : slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_SS("yes"))){
		if(out_standalone) *out_standalone = slim_true;
	}else if(in_is_strict_mode ? slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_SS("no")) : slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_SS("no"))){
		if(out_standalone) *out_standalone = slim_false;
	}else
		return slim_false;
	return slim_true;
}

/* NOTE: in_str must be a data part of PI. */
slim_bool
XMLTokenizer_ParseXMLDecl(slim_char *in_str, slim_int in_len, slim_int in_charset, slim_bool in_is_strict_mode, slim_split_ss *out_version, slim_split_ss *out_encoding, slim_bool *out_standalone)
{
	slim_bool has_encoding = slim_false, has_standalone = slim_false;
	slim_split_ss ss[3];

	SLIM_SPLIT_SS_SET(ss[0], in_str, in_len);
	if(in_is_strict_mode ? !slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("version")) : !slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_SS("version")))
		return slim_false;
	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 7);
	if(!xxMLTokenizer_SplitAfterEq(ss))
		return slim_false;
	if(!Tokenizer_SplitQuotedText(ss))
		return slim_false;
	slim_splbefore_span_ctype(&ss[1], SLIM_CLIB_CTYPE_XML_VER_NUM);
	if(ss[1].len > 0)
		return slim_false;
	if(out_version){
		*out_version = ss[2];
	}

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if(ss[0].len < 1)
		return slim_true;

	while(ss[0].len > 0){
		if(in_is_strict_mode ? slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("encoding")) : slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_SS("encoding"))){
			if(has_encoding)
				return slim_false;
			if(!XMLTokenizer_ParseXMLDecl_Encoding(in_is_strict_mode, ss))
				return slim_false;
			has_encoding = slim_true;
			if(out_encoding){
				*out_encoding = ss[1];
			}
		}else if(in_is_strict_mode ? slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("standalone")) : slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_SS("standalone"))){
			if(has_standalone)
				return slim_false;
			if(!XMLTokenizer_ParseXMLDecl_SDDecl(in_is_strict_mode, ss, out_standalone))
				return slim_false;
			has_standalone = slim_true;
		}else{
			return slim_false;
		}
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	}
	return slim_true;
}

static slim_bool
TXMLTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	TXMLTokenizer *self = (TXMLTokenizer *)in_base;
	TxxMLTokenizer_Init(in_base, in_base_class);
	TxxMLTokenizer_SetFlag(&self->fBase, SLIM_xxMLTKNZ_FLAG_AS_XML | SLIM_xxMLTKNZ_FLAG_STRICT);
	return slim_true;
}

SLIM_API void
XMLTokenizer_Initialize(TXMLTokenizerClass *in_class)
{
	xxMLTokenizer_Initialize(&in_class->fBase);
	in_class->fBase.fBase.fInit = TXMLTokenizer_Init;
}

SLIM_API void
XMLTokenizer_Finalize(TXMLTokenizerClass *in_class)
{
	xxMLTokenizer_Finalize(&in_class->fBase);
}


