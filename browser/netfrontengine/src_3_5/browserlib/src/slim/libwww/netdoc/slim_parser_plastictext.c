/*
	slim_parser_plastictext.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#include <slim/private/token/htat.h>

/*
 * write methods
 */

static slim_bool
TPlasticTextParser_WriteOpenElement(TPlasticTextParser *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset)
{
	TPageOutline *outline;
	TOutlineNameID nameid;
	TxxMLInfo *info;
	slim_pix pix;

	outline = self->fBase.fPageOutline;
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)in_info);
	pix = TPageOutline_NewElement(outline, &nameid, in_attr_pix, in_offset);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(outline, self->fCurrentElementPix, pix);
	self->fCurrentElementPix = pix;

	TPageOutline_SetReadable(outline, self->fCurrentElementPix, SLIM_DOWN);
	return slim_true;
}

static void
TPlasticTextParser_WriteCloseElement(TPlasticTextParser *self)
{
	TPageOutline_SetReadable(
		self->fBase.fPageOutline, self->fCurrentElementPix, SLIM_UP);

	self->fCurrentElementPix = TPageOutline_ParentItem(self->fBase.fPageOutline, self->fCurrentElementPix);
}

static slim_bool
TPlasticTextParser_WriteText(TPlasticTextParser *self, slim_char *in_s, slim_int in_len)
{
	slim_pix pix;
	pix = TPageOutline_AppendText(
		self->fBase.fPageOutline, self->fCurrentElementPix, in_s, in_len, SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB, -1);

	return (pix != slim_pix_nil);
}

static slim_int
TPlasticTextParser_AddAnchor(TPlasticTextParser *self, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	slim_pix attr_pix;
	slim_bool result;
	TOutlineAttributes *attr;

	if(self->fNumOfAnchor >= self->fMaxNumOfAnchor)
		return SLIM_E_INVAL;

	attr_pix = TPageOutline_NewOutlineAttributes(self->fBase.fPageOutline, 1);
	if(!attr_pix)
		return SLIM_E_NOMEM;
	attr = TPageOutline_LockItem(self->fBase.fPageOutline, attr_pix);
	result = TOutlineAttributes_AppendHTMLItem(
		attr, self->fBase.fPageOutline, SLIM_TOKEN_HTAT_href, in_s, in_len);
	TPageOutline_UnlockItem(self->fBase.fPageOutline, attr_pix);
	if(!result)
		return SLIM_E_NOMEM;
	if(!TPlasticTextParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_a, attr_pix, in_offset))
		return SLIM_E_NOMEM;

	self->fNumOfAnchor++;
	return SLIM_E_OK;
}

static void
TPlasticTextParser_CloseAll(TPlasticTextParser *self)
{
	slim_pix root = TPageOutline_Root(self->fBase.fPageOutline);
	while(self->fCurrentElementPix != root){
		TPlasticTextParser_WriteCloseElement(self);
	}
	TPageOutline_SetReadable(self->fBase.fPageOutline, root, SLIM_UP);
}

slim_bool
TPlasticTextParser_AddAnchorText(TPlasticTextParser *self, slim_char *in_url, slim_int in_url_len,
								 slim_char *in_text, slim_int in_text_len, slim_int in_offset)
{
	slim_int err;
	err = TPlasticTextParser_AddAnchor(self, in_url, in_url_len, in_offset);
	if(err == SLIM_E_NOMEM)
		return slim_false;
	if(!TPlasticTextParser_WriteText(self, in_text, in_text_len))
		return slim_false;
	if(err == SLIM_E_OK)
		TPlasticTextParser_WriteCloseElement(self);
	return slim_true;
}

/*
 * TTokenHandler
 */

static slim_int
TPlasticTextParser_HandleText_Default(TPlasticTextParser *self, TxxToken *in_token)
{
	if(!TPlasticTextParser_WriteText(self, in_token->fWhole.s, in_token->fWhole.len))
		return SLIM_TKHNDL_E_NOMEM;

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TPlasticTextParser_HandleURL_Default(TPlasticTextParser *self, TxxToken *in_token)
{
	slim_int offset;

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fWhole.s);

	if (!TPlasticTextParser_AddAnchorText(self,
		in_token->fWhole.s, in_token->fWhole.len, in_token->fWhole.s, in_token->fWhole.len, offset))
		return SLIM_TKHNDL_E_NOMEM;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TPlasticTextParser_HandleTel_Default(TPlasticTextParser *self, TxxToken *in_token)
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
	nomem = !TPlasticTextParser_AddAnchorText(self,
		TString_Lock(href), TString_Length(href), in_token->fWhole.s, in_token->fWhole.len, offset);
 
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
TPlasticTextParser_HandleMail_Default(TPlasticTextParser *self, TxxToken *in_token)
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
	nomem = !TPlasticTextParser_AddAnchorText(self,
		TString_Lock(href), TString_Length(href), in_token->fWhole.s, in_token->fWhole.len, offset);
	TString_Unlock(href);
	TString_Delete(href);
	if(nomem)
		return SLIM_TKHNDL_E_NOMEM;
	return SLIM_TKHNDL_E_OK;
}

static slim_int PTextTokenHandler_FindProc(TPTextTokenHandlerClass *in_class, slim_int in_type);
static PlasticTextParser_HandleTokenProc PTextTokenHandler_GetProc(TPTextTokenHandlerClass *in_class, slim_int in_index);

slim_int
TPTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data)
{
	slim_int index;
	PlasticTextParser_HandleTokenProc proc;
	TPTextTokenHandlerClass *myclass = (TPTextTokenHandlerClass *)self->fClass;

	index = PTextTokenHandler_FindProc(myclass, in_token->fType);
	if(index < 0)
		return SLIM_TKHNDL_E_NOTFOUND;
	proc = PTextTokenHandler_GetProc(myclass, index);
	if(!proc)
		return SLIM_TKHNDL_E_GENERIC;
	return (*proc)((TPlasticTextParser *)in_user_data, in_token);
}

/* class method */
static slim_int
PTextTokenHandler_FindProc(TPTextTokenHandlerClass *in_class, slim_int in_type)
{
	slim_int i, found = -1;
	TPTextHandleTokenProcHolder *item;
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

static PlasticTextParser_HandleTokenProc
PTextTokenHandler_GetProc(TPTextTokenHandlerClass *in_class, slim_int in_index)
{
	TPTextHandleTokenProcHolder *item;
	PlasticTextParser_HandleTokenProc proc;
	if(in_index < 0 || TSpecArray_Length(&in_class->fHandleTokenProcs) <= in_index)
		return slim_nil;
	item = TSpecArray_LocateItem(&in_class->fHandleTokenProcs, in_index);
	proc = item->fProc;
	TSpecArray_UnlocateItem(&in_class->fHandleTokenProcs, in_index);
	return proc;
}

slim_bool
PTextTokenHandler_AddProc(TPTextTokenHandlerClass *in_class, slim_int in_type, PlasticTextParser_HandleTokenProc in_proc)
{
	slim_int index;
	TPTextHandleTokenProcHolder *item, newitem;
	index = PTextTokenHandler_FindProc(in_class, in_type);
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
PTextTokenHandler_Initialize(TPTextTokenHandlerClass *in_class)
{
	TokenHandler_Initialize(&in_class->fBase, TPTextTokenHandler_HandleToken);
	return TSpecArray_Initialize(&in_class->fHandleTokenProcs, sizeof(TPTextHandleTokenProcHolder));
}


void
PTextTokenHandler_Finalize(TPTextTokenHandlerClass *in_class)
{
	TSpecArray_Finalize(&in_class->fHandleTokenProcs);
}

/*************************
 * TContentParser member *
 *************************/
static void
TPlasticTextParser_SetDocTreeReady(TPlasticTextParser *self)
{
	TContentParser_SetDocTreeReady(&self->fBase);
}

static slim_int
TPlasticTextParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len,
						 slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	TPlasticTextParser *self = (TPlasticTextParser *)in_self;
	slim_int max_stay_time;
	max_stay_time = *in_self->fClass->fMaxStayTime;

	TPTextTokenizer_SetMaxStayTime(&self->fTokenizer, max_stay_time/2, max_stay_time);
	TReaderInput_Expand(&self->fInput, in_s, in_len, in_eod);
	TReaderInput_SetEncoding(&self->fInput, in_charset);

	switch(TReader_Parse(&self->fReader, &self->fInput, max_stay_time)){
	case SLIM_READER_E_EOF:
		self->fFlag |= SLIM_PTXT_PARSER_FLAG_DONE;
		*out_consume = TReaderInput_Length(&self->fInput);
		return SLIM_E_EOF;
	case SLIM_READER_E_WOULDBLOCK:
		*out_consume = 0;
		return SLIM_E_WOULDBLOCK;
	case SLIM_READER_E_IOSLEEP:
		*out_consume = 0;
		return SLIM_E_IOSLEEP;
	case SLIM_READER_E_NOMEM:
		self->fFlag |= SLIM_PTXT_PARSER_FLAG_ERROR_NOMEM;
		*out_consume = -1;
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
	default:
		self->fFlag |= SLIM_PTXT_PARSER_FLAG_ERROR_GENERIC;
		*out_consume = -1;
		return SLIM_E_GENERIC;
	}
}

static slim_bool
TPlasticTextParser_OpenDocument(TPlasticTextParser *self )
{
	self->fCurrentElementPix = TPageOutline_OpenDocument(self->fBase.fPageOutline, SLIM_MIME_TEXT_HTML);

	if( self->fCurrentElementPix == slim_pix_nil )
		return slim_false;

	TPageOutline_SetReadable(self->fBase.fPageOutline,
				 self->fCurrentElementPix, SLIM_DOWN);
	if(!TPlasticTextParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_html, slim_pix_nil, -1))
		return slim_false;
	if(!TPlasticTextParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_head, slim_pix_nil, -1))
		return slim_false;
	TPlasticTextParser_WriteCloseElement(self);
	if(!TPlasticTextParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_body, slim_pix_nil, -1))
		return slim_false;
	if(!TPlasticTextParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_pre, slim_pix_nil, -1))
		return slim_false;
	return slim_true;
}

static slim_int
TPlasticTextParser_ContentRead(TContent in_content,
		       void *in_data,
		       slim_int *inout_len,
			   slim_int in_offset,
		       slim_int in_charset,
		       slim_bool in_eod,
		       slim_opaque in_arg )
{
	TPlasticTextParser *self = (TPlasticTextParser *)in_arg;
	slim_int input_len, len, err;

	if( self->fFlag & SLIM_PTXT_PARSER_FLAG_DONE )
		return SLIM_POLL_DONE;

	if( self->fFlag & SLIM_PTXT_PARSER_FLAG_ERRORMASK )
		return SLIM_POLL_ERROR;

	if(!(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY))
		TPlasticTextParser_SetDocTreeReady(self);

	input_len = *inout_len;
	*inout_len = 0;

	err = TContentParser_Parse((TContentParser *)self, in_data, input_len, in_data, in_charset, in_eod, &len);

	if (len < 0){
		/* TODO: notify error */
		return SLIM_POLL_ERROR; 
	}

	if (self->fFlag & SLIM_PTXT_PARSER_FLAG_DONE){
		TPlasticTextParser_CloseAll(self);
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEPREPARED;
		return SLIM_POLL_DONE;
	}

	return SLIM_POLL_CONTINUE;
}

static slim_bool
TPlasticTextParser_Start( TContentParser *base, TContentParserClass *in_class,
		  TContent in_content, TNetDoc *in_netdoc,
		  TPageOutline *in_outline, slim_bool in_restart)
{
	TPlasticTextParser *self = (TPlasticTextParser *)base;

	if(!TPlasticTextParser_Initialize(base, in_class, in_content, in_netdoc, in_outline ))
		return slim_false;

	TContentReader_SetReadProc(&base->fContentReader.Base, TPlasticTextParser_ContentRead, (slim_opaque)self);

	if (!TPlasticTextParser_OpenDocument(self)){
		TPlasticTextParser_Tidy(&self->fBase);
		return slim_false;
	}

	return slim_true;
}

static slim_int
TPlasticTextParser_Progress( TContentParser *in_self )
{
	slim_int result;
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	result = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

static void
TPlasticTextParser_Abort( TContentParser *base)
{
	TPlasticTextParser *self = (TPlasticTextParser *)base;
	TPlasticTextParser_CloseAll(self);
	self->fFlag |= SLIM_PTXT_PARSER_FLAG_DONE;
}


/****************
 * Class method *
 ****************/

void
TPlasticTextParser_Tidy( TContentParser *base )
{
	TPlasticTextParser *self = (TPlasticTextParser *)base;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		TReader_Tidy(&self->fReader);
		TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
		TTokenHandler_Tidy(&self->fTokenHandler.fBase);
	}
}

slim_bool
TPlasticTextParser_Initialize(
	TContentParser *base, TContentParserClass *in_class, 
	TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline )
{
	TPlasticTextParser *self = (TPlasticTextParser *)base;
	TPlasticTextParserClass *self_class = (TPlasticTextParserClass *)in_class;

	self->fFlag = SLIM_FLAG_NONE;
	self->fMaxNumOfAnchor = self_class->fMaxNumOfAnchor;
	self->fNumOfAnchor = 0;

	if(!TTokenizer_Init((TTokenizer *)&self->fTokenizer, (TTokenizerClass *)&self_class->fTokenizerClass))
		return slim_false;

	TTokenHandler_Initialize(&self->fTokenHandler.fBase, (TTokenHandlerClass *)&self_class->fTokenHandlerClass);

	TReader_Initialize(
		&self->fReader, (TTokenizer *)&self->fTokenizer, &self->fTokenHandler.fBase,
		(slim_opaque)self);

	TReaderInput_Initialize(&self->fInput, slim_nil, 0, SLIM_CHARSET_UNKNOWN, slim_false);
	return slim_true;
}

slim_bool
PlasticTextParser_Initialize(TPlasticTextParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
							 TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
							 TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	slim_bool ok;
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);
	in_class->fBase.fStartProc = TPlasticTextParser_Start;
	in_class->fBase.fParseProc = TPlasticTextParser_Parse;
	in_class->fBase.fProgressProc = TPlasticTextParser_Progress;
	in_class->fBase.fAbortProc = TPlasticTextParser_Abort;
	in_class->fBase.fTidyProc = TPlasticTextParser_Tidy;
	in_class->fBase.fCreateElementProc = slim_nil;
	in_class->fBase.fTidyForRestartProc = TPlasticTextParser_Tidy;

	in_class->fMaxNumOfAnchor = SLIM_INT_MAX;
	if(!PTextTokenizer_Initialize(&in_class->fTokenizerClass))
		return slim_false;
	if(!PTextTokenHandler_Initialize(&in_class->fTokenHandlerClass)){
		PTextTokenizer_Finalize(&in_class->fTokenizerClass);
		return slim_false;
	}
	ok = PTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_TEXT, TPlasticTextParser_HandleText_Default);
	if(ok)
		ok = PTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_URL, TPlasticTextParser_HandleURL_Default);
	if(ok)
		ok = PTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_TEL, TPlasticTextParser_HandleTel_Default);
	if(ok)
		ok = PTextTokenHandler_AddProc(&in_class->fTokenHandlerClass, SLIM_PTEXT_TKID_MAIL, TPlasticTextParser_HandleMail_Default);
	if(!ok){
		PTextTokenizer_Finalize(&in_class->fTokenizerClass);
		PTextTokenHandler_Finalize(&in_class->fTokenHandlerClass);
		return slim_false;
	}
	return slim_true;
}

void
PlasticTextParser_Finalize(TPlasticTextParserClass *in_class)
{
	PTextTokenizer_Finalize(&in_class->fTokenizerClass);
	PTextTokenHandler_Finalize(&in_class->fTokenHandlerClass);
}

