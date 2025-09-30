/*
	slim_parser_smil_text.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL

static slim_pix
TSMILTextParser_WriteText(TSMILTextParser *self, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;
	slim_pix pix;
	TPageOutline *outline;
	TSMILText_String *text;
	slim_int off, len;

	SLIM_ASSERT(slim_pix_nil != self->fTextFragmentRoot);
	outline = self->fBase.fPageOutline;

	ok = TPageOutline_WriteContentString(outline, in_s, in_len, &off, &len);
	if (!ok)
		return slim_pix_nil;

	pix = TPageOutline_NewItem(outline, sizeof(TSMILText_String));
	if (slim_pix_nil == pix)
		return slim_pix_nil;
	text = TPageOutline_LocateItem(outline, pix);
	text->fType = SLIM_SMIL_TEXT_TYPE_STRING;
	text->fOfflen.off = off;
	text->fOfflen.len = len;
	TPageOutline_UnlocateItem(outline, pix);

	return pix;
}

static slim_pix
TSMILTextParser_WriteLineBreak(TSMILTextParser *self)
{
	slim_pix pix;
	TPageOutline *outline;
	TSMILText_Break *text;

	SLIM_ASSERT(slim_pix_nil != self->fTextFragmentRoot);
	outline = self->fBase.fPageOutline;

	pix = TPageOutline_NewItem(outline, sizeof(TSMILText_Break));
	if (slim_pix_nil == pix)
		return slim_pix_nil;
	text = TPageOutline_LocateItem(outline, pix);
	text->fType = SLIM_SMIL_TEXT_TYPE_BREAK;
	TPageOutline_UnlocateItem(outline, pix);

	return pix;
}

static slim_pix
TSMILTextParser_AddAnchor(TSMILTextParser *self, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	slim_bool ok;
	slim_pix pix;
	TPageOutline *outline;
	TSMILText_Anchor *text;
	slim_int off, len;

	outline = self->fBase.fPageOutline;

	ok = TPageOutline_WritePreContentString(outline, in_s, in_len, &off, &len);
	if (!ok)
		return slim_pix_nil;

	pix = TPageOutline_NewItem(outline, sizeof(TSMILText_Anchor));
	if (slim_pix_nil == pix)
		return slim_pix_nil;
	text = TPageOutline_LocateItem(outline, pix);
	text->fType = SLIM_SMIL_TEXT_TYPE_ANCHOR;
	text->fOfflen.off = off;
	text->fOfflen.len = len;
	TPageOutline_UnlocateItem(outline, pix);

	self->fNumOfAnchor++;
	return pix;
}

slim_bool
TSMILTextParser_AddAnchorText(TSMILTextParser *self, slim_char *in_url, slim_int in_url_len, slim_char *in_text, slim_int in_text_len, slim_int in_offset)
{
	slim_pix str_pix;
	slim_pix anc_pix;
	TPageOutline *outline = self->fBase.fPageOutline;

	SLIM_ASSERT(slim_pix_nil != self->fTextFragmentRoot);
	anc_pix = TSMILTextParser_AddAnchor(self, in_url, in_url_len, in_offset);
	if (slim_pix_nil == anc_pix)
		return slim_false;

	str_pix = TSMILTextParser_WriteText(self, in_text, in_text_len);
	if (slim_pix_nil == str_pix)
		return slim_false;

	TPageOutline_ChainChildLast(outline, self->fTextFragmentRoot, anc_pix);
	TPageOutline_ChainChildLast(outline, anc_pix, str_pix);

	return slim_true;
}


/*
 * TTokenHandler
 */

static slim_int
TSMILTextParser_HandleText_Default(TSMILTextParser *self, TxxToken *in_token)
{
	slim_pix pix;
	slim_bool found;
	slim_bool need_append;
	slim_split_ss ss[2];
	TPageOutline *outline = self->fBase.fPageOutline;

	SLIM_ASSERT(slim_pix_nil != self->fTextFragmentRoot);

	SLIM_SPLIT_SS_SET(ss[0], in_token->fWhole.s, in_token->fWhole.len);
	found = slim_false;
	need_append = slim_false;
	do {
		if (self->fEnableLineFeed) {
			found = slim_splboth_eol(ss);
			need_append = slim_true;
		} else {
			if (ss[0].len > 0) {
				ss[1].s = ss[0].s;
				ss[1].len = ss[0].len;
				ss[0].s = slim_nil;
				ss[0].len = 0;
				found = slim_false;
				need_append = slim_true;
			} else {
				found = slim_false;
				need_append = slim_true;
				ss[1].s = ss[0].s;
				ss[1].len = ss[0].len;
			}
		}
		if (need_append) {
			if (ss[1].len > 0) {
				pix = TSMILTextParser_WriteText(self, ss[1].s, ss[1].len);
				if (slim_pix_nil == pix)
					return SLIM_TKHNDL_E_NOMEM;
				TPageOutline_ChainChildLast(outline, self->fTextFragmentRoot, pix);
			}
			if (found) {
				pix = TSMILTextParser_WriteLineBreak(self);
				TPageOutline_ChainChildLast(outline, self->fTextFragmentRoot, pix);
			}
		}
	} while (found);

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILTextParser_HandleURL_Default(TSMILTextParser *self, TxxToken *in_token)
{
	slim_int offset;

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fWhole.s);

	if (!TSMILTextParser_AddAnchorText(self, in_token->fWhole.s, in_token->fWhole.len, in_token->fWhole.s, in_token->fWhole.len, offset))
		return SLIM_TKHNDL_E_NOMEM;

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILTextParser_HandleTel_Default(TSMILTextParser *self, TxxToken *in_token)
{
	TStringFormatCookie format;
	TString href = slim_nil, tmp;
	slim_int offset;
	slim_bool nomem = slim_false;
	slim_split_ss ss;
	slim_bool has_scheme;
	slim_char *str;
	
	href = String_NewSS(slim_nil, in_token->fWhole.len);
	if(!href)
		return SLIM_TKHNDL_E_NOMEM;

	switch(TPageOutline_ContentStringCharSet(self->fBase.fPageOutline)){
	case SLIM_CHARSET_SHIFT_JIS:
	case SLIM_CHARSET_EUC_JP:
		SLIM_SPLIT_SS_SET(ss, in_token->fWhole.s, in_token->fWhole.len);
		CharSet_ConvertJapanese_ZenkakuToHankaku(
			TString_Locate(href), &ss, TPageOutline_ContentStringCharSet(self->fBase.fPageOutline));
		TString_Unlocate(href);
		break;
	default:
		if(!TString_SetSS(href, in_token->fWhole.s, in_token->fWhole.len))
			goto exit_nomem;
	}

	str = TString_Locate(href);
	has_scheme = slim_ss_iprefix_cs(str, TString_Length(href), SLIM_T("tel:"))
		|| slim_ss_iprefix_cs(str, TString_Length(href), SLIM_T("tel-av:"));
	TString_Unlocate(href);
	if(!has_scheme){
		tmp = String_NewCS(SLIM_T("tel:"));
		if(!tmp)
			goto exit_nomem;
		TString_ContinueFormat(tmp, &format, 4);
		nomem = !TString_FormatTS(tmp, &format, href);
		TString_EndFormat(tmp, &format);
		TString_Delete(href);
		href = tmp;
	}

	if(!href || nomem)
		goto exit_nomem;
	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fWhole.s);

	nomem = !TSMILTextParser_AddAnchorText(self, TString_Lock(href), TString_Length(href), in_token->fWhole.s, in_token->fWhole.len, offset);
 
	TString_Unlock(href);
	TString_Delete(href);
	if(nomem)
		return SLIM_TKHNDL_E_NOMEM;

	return SLIM_TKHNDL_E_OK;

exit_nomem:
	if(href) TString_Delete(href);
	return SLIM_TKHNDL_E_NOMEM;
}

static slim_int
TSMILTextParser_HandleMail_Default(TSMILTextParser *self, TxxToken *in_token)
{
	TStringFormatCookie format;
	TString href;
	slim_int offset;
	slim_bool nomem = slim_false;

	href = String_NewSS(slim_nil, in_token->fWhole.len);
	if(!href)
		return SLIM_TKHNDL_E_NOMEM;

	TString_ContinueFormat(href, &format, 0);
	if(!slim_ss_iprefix_ss(in_token->fWhole.s, in_token->fWhole.len, SLIM_T("mailto:"), 7)){
		nomem = !TString_FormatSS(href, &format, SLIM_T("mailto:"), 7);
	}
	if(!nomem)
		nomem = !TString_FormatSS(href, &format, in_token->fWhole.s, in_token->fWhole.len);
	TString_EndFormat(href, &format);

	if(nomem){
		TString_Delete(href);
		return SLIM_TKHNDL_E_NOMEM;
	}

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fWhole.s);

	nomem = !TSMILTextParser_AddAnchorText(self, TString_Lock(href), TString_Length(href), in_token->fWhole.s, in_token->fWhole.len, offset);
	TString_Unlock(href);
	TString_Delete(href);
	if(nomem)
		return SLIM_TKHNDL_E_NOMEM;

	return SLIM_TKHNDL_E_OK;
}

static slim_int PSMILTextTokenHandler_FindProc(TPTextTokenHandlerClass *in_class, slim_int in_type);
static SMILTextParser_HandleTokenProc PSMILTextTokenHandler_GetProc(TPTextTokenHandlerClass *in_class, slim_int in_index);

slim_int
TPSMILTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data)
{
	slim_int index;
	SMILTextParser_HandleTokenProc proc;
	TPTextTokenHandlerClass *myclass = (TPTextTokenHandlerClass *)self->fClass;

	index = PSMILTextTokenHandler_FindProc(myclass, in_token->fType);
	if(index < 0)
		return SLIM_TKHNDL_E_NOTFOUND;
	proc = PSMILTextTokenHandler_GetProc(myclass, index);
	if(!proc)
		return SLIM_TKHNDL_E_GENERIC;
	return (*proc)((TSMILTextParser *)in_user_data, in_token);
}

/* class method */
static slim_int
PSMILTextTokenHandler_FindProc(TPTextTokenHandlerClass *in_class, slim_int in_type)
{
	slim_int i, found = -1;
	TPSMILTextHandleTokenProcHolder *item;
	for(i=0; i < TSpecArray_Length(&in_class->fHandleTokenProcs); i++){
		item = TSpecArray_LocateItem(&in_class->fHandleTokenProcs, i);
		if(item->fTokenID == in_type)
			found = i;
		TSpecArray_UnlocateItem(&in_class->fHandleTokenProcs, i);
		if(found >= 0)
			return found;
	}
	return -1;
}

static SMILTextParser_HandleTokenProc
PSMILTextTokenHandler_GetProc(TPTextTokenHandlerClass *in_class, slim_int in_index)
{
	TPSMILTextHandleTokenProcHolder *item;
	SMILTextParser_HandleTokenProc proc;
	if(in_index < 0 || TSpecArray_Length(&in_class->fHandleTokenProcs) <= in_index)
		return slim_nil;
	item = TSpecArray_LocateItem(&in_class->fHandleTokenProcs, in_index);
	proc = item->fProc;
	TSpecArray_UnlocateItem(&in_class->fHandleTokenProcs, in_index);
	return proc;
}

slim_bool
PSMILTextTokenHandler_AddProc(TPTextTokenHandlerClass *in_class, slim_int in_type, SMILTextParser_HandleTokenProc in_proc)
{
	slim_int index;
	TPSMILTextHandleTokenProcHolder *item, newitem;
	index = PSMILTextTokenHandler_FindProc(in_class, in_type);
	if(index >= 0){
		item = TSpecArray_LocateItem(&in_class->fHandleTokenProcs, index);
		item->fProc = in_proc;
		TSpecArray_UnlocateItem(&in_class->fHandleTokenProcs, index);
		return slim_true;
	}

	newitem.fTokenID = in_type;
	newitem.fProc = in_proc;
	return TSpecArray_Append(&in_class->fHandleTokenProcs, &newitem) >= 0;
}

slim_bool
PSMILTextTokenHandler_Initialize(TPSMILTextTokenHandlerClass *in_class)
{
	TokenHandler_Initialize(&in_class->fBase, TPSMILTextTokenHandler_HandleToken);
	return TSpecArray_Initialize(&in_class->fHandleTokenProcs, sizeof(TPSMILTextHandleTokenProcHolder));
}


void
PSMILTextTokenHandler_Finalize(TPSMILTextTokenHandlerClass *in_class)
{
	TSpecArray_Finalize(&in_class->fHandleTokenProcs);
}

/*************************
 * TContentParser member *
 *************************/
slim_int
TSMILTextParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len,
						 slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	TSMILTextParser *self = (TSMILTextParser *)in_self;
	slim_int max_stay_time;

	max_stay_time = *in_self->fClass->fMaxStayTime;

	TPTextTokenizer_SetMaxStayTime(&self->fTokenizer, max_stay_time/2, max_stay_time);
	TReaderInput_Expand(&self->fInput, in_s, in_len, in_eod);
	TReaderInput_SetEncoding(&self->fInput, in_charset);

	switch(TReader_Parse(&self->fReader, &self->fInput, max_stay_time)){
	case SLIM_READER_E_EOF:
		self->fFlag |= SLIM_SMIL_TXT_PARSER_FLAG_DONE;
		*out_consume = TReaderInput_Length(&self->fInput);
		return SLIM_E_EOF;
	case SLIM_READER_E_WOULDBLOCK:
		*out_consume = 0;
		return SLIM_E_WOULDBLOCK;
	case SLIM_READER_E_IOSLEEP:
		*out_consume = 0;
		return SLIM_E_IOSLEEP;
	case SLIM_READER_E_NOMEM:
		self->fFlag |= SLIM_SMIL_TXT_PARSER_FLAG_ERROR_NOMEM;
		*out_consume = -1;
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
	default:
		self->fFlag |= SLIM_SMIL_TXT_PARSER_FLAG_ERROR_GENERIC;
		*out_consume = -1;
		return SLIM_E_GENERIC;
	}
}

static slim_int
TSMILTextParser_ContentRead(TContent in_content,
		       void *in_data,
		       slim_int *inout_len,
			   slim_int in_offset,
		       slim_int in_charset,
		       slim_bool in_eod,
		       slim_opaque in_arg )
{
	TSMILTextParser *self = (TSMILTextParser *)in_arg;
	slim_int input_len, len, err;

	input_len = *inout_len;
	*inout_len = 0;
	err = TSMILTextParser_Parse((TContentParser *)self, in_data, input_len, in_charset, in_eod, &len);
	if (len < 0)
		return SLIM_POLL_ERROR;

	if (self->fFlag & SLIM_SMIL_TXT_PARSER_FLAG_DONE)
		return SLIM_POLL_DONE;

	return SLIM_POLL_CONTINUE;
}

static slim_bool
TSMILTextParser_Start( TContentParser *base, TContentParserClass *in_class,
		  TContent in_content, TNetDoc *in_netdoc,
		  TPageOutline *in_outline, slim_bool in_restart)
{
	TSMILTextParser *self = (TSMILTextParser *)base;
	TSMILTextParserClass *self_class = (TSMILTextParserClass *)in_class;

	if(!TSMILTextParser_Initialize(self, self_class, in_content, in_netdoc, in_outline ))
		return slim_false;

	TContentReader_SetReadProc(&base->fContentReader.Base, TSMILTextParser_ContentRead, (slim_opaque)self);

	/* OpenDocument */

	return slim_true;
}

static slim_int
TSMILTextParser_Progress( TContentParser *in_self )
{
	slim_int sleep;
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	sleep = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	return sleep;
}

static void
TSMILTextParser_Abort( TContentParser *base)
{
	TSMILTextParser *self = (TSMILTextParser *)base;
	/* CloseAll */
	self->fFlag |= SLIM_SMIL_TXT_PARSER_FLAG_DONE;
}


/****************
 * Class method *
 ****************/

void
TSMILTextParser_Tidy( TContentParser *base )
{
	TSMILTextParser *self = (TSMILTextParser *)base;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		TReader_Tidy(&self->fReader);
		TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
		TTokenHandler_Tidy(&self->fTokenHandler.fBase);
	}
}

slim_bool
TSMILTextParser_Initialize(TSMILTextParser *self, TSMILTextParserClass *self_class, 
	TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline )
{
	slim_pix pix;

	self->fFlag = SLIM_FLAG_NONE;
	self->fMaxNumOfAnchor = self_class->fMaxNumOfAnchor;
	self->fNumOfAnchor = 0;

	pix = TPageOutline_NewItem(in_outline, 1);
	if (slim_pix_nil == pix)
		return slim_false;
	self->fTextFragmentRoot = pix;

	if(!TTokenizer_Init((TTokenizer *)&self->fTokenizer, (TTokenizerClass *)&self_class->fTokenizerClass))
		return slim_false;

	TTokenHandler_Initialize(&self->fTokenHandler.fBase, (TTokenHandlerClass *)&self_class->fTokenHandlerClass);

	TReader_Initialize(&self->fReader, (TTokenizer *)&self->fTokenizer, &self->fTokenHandler.fBase,	(slim_opaque)self);

	TReaderInput_Initialize(&self->fInput, slim_nil, 0, SLIM_CHARSET_UNKNOWN, slim_false);

	return slim_true;
}

/*
 * If you want to tokenize some string (URL, telephone number, and so on), 
 * register appropriate Tokenizer by PTextTokenizer_AddTokenizerClass.
 * See also use case of PlasticTextParser.
 */
slim_bool
SMILTextParser_Initialize(TSMILTextParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
						  TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
						  TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	slim_bool ok;
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);
	in_class->fBase.fStartProc = TSMILTextParser_Start;
	in_class->fBase.fParseProc = TSMILTextParser_Parse;
	in_class->fBase.fProgressProc = TSMILTextParser_Progress;
	in_class->fBase.fAbortProc = TSMILTextParser_Abort;
	in_class->fBase.fTidyProc = TSMILTextParser_Tidy;
	in_class->fBase.fCreateElementProc = slim_nil;
	in_class->fBase.fTidyForRestartProc = TSMILTextParser_Tidy;
	in_class->fMaxNumOfAnchor = SLIM_INT_MAX;

	if(!PTextTokenizer_Initialize(&in_class->fTokenizerClass))
		return slim_false;

	if(!PTextTokenHandler_Initialize(&in_class->fTokenHandlerClass)){
		PTextTokenizer_Finalize(&in_class->fTokenizerClass);
		return slim_false;
	}

	ok = PSMILTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_TEXT, TSMILTextParser_HandleText_Default);
	if(ok)
		ok = PSMILTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_URL, TSMILTextParser_HandleURL_Default);
	if(ok)
		ok = PSMILTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_TEL, TSMILTextParser_HandleTel_Default);
	if(ok)
		ok = PSMILTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_MAIL, TSMILTextParser_HandleMail_Default);
	if(!ok){
		PTextTokenHandler_Finalize(&in_class->fTokenHandlerClass);
		PTextTokenizer_Finalize(&in_class->fTokenizerClass);
		return slim_false;
	}

	return slim_true;
}

void
SMILTextParser_Finalize(TSMILTextParserClass *in_class)
{
	PTextTokenHandler_Finalize(&in_class->fTokenHandlerClass);
	PTextTokenizer_Finalize(&in_class->fTokenizerClass);
}

#endif
