/*
	slim_content_parser.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

slim_bool
TContentParser_Start(TContentParser *self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc,
	TPageOutline *in_outline)
{
	self->fClass = in_class;
	self->fFlag = SLIM_CONTPARSER_STARTED;
	self->fContent = in_content;
	self->fContentType = TContent_ContentType(in_content);
	self->fNetDoc = in_netdoc;
	self->fPageOutline = in_outline;
	self->fDefaultSchema = slim_nil;
	self->fExternalParsingContents = 0;
	self->fInternalString = slim_nil;
	TContentDeterminer_Start(&self->fContentDeterminer, self->fClass->fContentDeterminerClass, in_content, slim_nil);
	TI18NConverter_Initialize(self->fClass->fI18NConverterClass, &self->fI18NConverter);
	TCDATAFormatter_Init(&self->fCDATAFormatter, self->fClass->fCDATAFormatterClass, (slim_opaque)self);
	if(in_class->fInitCDATAFormatter){
		(*in_class->fInitCDATAFormatter)(self);
	}
	if(in_class->fSelectDefaultSchema){
		self->fDefaultSchema = (*in_class->fSelectDefaultSchema)(self, SLIM_xxML_ANON, slim_nil);
	}
	if(!TTextContentReader_Initialize(&self->fContentReader.Text, in_content, slim_nil, slim_nil, &self->fI18NConverter, &self->fContentDeterminer)){
		goto err_exit;
	}
	if(!(*in_class->fStartProc)(self, in_class, in_content, in_netdoc, in_outline, slim_false)){
		TContentReader_Finalize(&self->fContentReader.Base);
		goto err_exit;
	}
	return slim_true;

err_exit:
	TI18NConverter_Finalize(&self->fI18NConverter);
	TCDATAFormatter_Tidy(&self->fCDATAFormatter);
	TContentDeterminer_Tidy(&self->fContentDeterminer);
	self->fFlag = SLIM_FLAG_NONE;
	return slim_false;
}

slim_bool
TContentParser_Restart(TContentParser *self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc,
	TPageOutline *in_outline, slim_bool in_reset_i18_conv_param)
{
	if (self->fClass == slim_nil)
		in_reset_i18_conv_param = slim_true;

	self->fClass = in_class;
	self->fFlag = SLIM_CONTPARSER_STARTED;
	self->fContent = in_content;
	self->fContentType = TContent_ContentType(in_content);
	self->fNetDoc = in_netdoc;
	self->fPageOutline = in_outline;
	self->fExternalParsingContents = 0;
	self->fInternalString = slim_nil;

	if (in_reset_i18_conv_param)
		TContentDeterminer_Start(&self->fContentDeterminer, self->fClass->fContentDeterminerClass, in_content, slim_nil);
	else
		TContentDeterminer_Restart(&self->fContentDeterminer, self->fClass->fContentDeterminerClass, in_content);

	if(in_class->fSelectDefaultSchema){
		self->fDefaultSchema = (*in_class->fSelectDefaultSchema)(self, SLIM_xxML_ANON, slim_nil);
	}
	if(!TTextContentReader_Initialize(&self->fContentReader.Text, in_content, slim_nil, slim_nil, &self->fI18NConverter, &self->fContentDeterminer)){
		TContentDeterminer_Tidy(&self->fContentDeterminer);
		return slim_false;
	}
	if(!(*in_class->fStartProc)(self, in_class, in_content, in_netdoc, in_outline, slim_true)){
		TContentDeterminer_Tidy(&self->fContentDeterminer);
		TContentReader_Finalize(&self->fContentReader.Base);
		return slim_false;
	}
	return slim_true;
}

void
TContentParser_Tidy(TContentParser *self)
{
	if (self->fClass == slim_nil)
		return;
	if(self->fClass->fTidyProc)
		(*self->fClass->fTidyProc)(self);
	if (!(self->fFlag & SLIM_CONTPARSER_WAIT_RESTART))
		TContentReader_Finalize(&self->fContentReader.Base);
	TI18NConverter_Finalize(&self->fI18NConverter);
	TCDATAFormatter_Tidy(&self->fCDATAFormatter);
	if (!(self->fFlag & SLIM_CONTPARSER_WAIT_RESTART))
		TContentDeterminer_Tidy(&self->fContentDeterminer);
	self->fFlag &= ~SLIM_CONTPARSER_STARTED;
	self->fClass = slim_nil;
}

void
TContentParser_TidyForRestart(TContentParser *self)
{
	if (self->fClass == slim_nil)
		return;
	if (!(self->fFlag & SLIM_CONTPARSER_STARTED))
		return;
	TContentReader_Finalize(&self->fContentReader.Base);
	TContentDeterminer_Tidy(&self->fContentDeterminer);
	if (self->fClass->fTidyForRestartProc)
		(*self->fClass->fTidyForRestartProc)(self);
	self->fFlag &= ~SLIM_CONTPARSER_STARTED;
	self->fFlag |= SLIM_CONTPARSER_WAIT_RESTART;
}

slim_int
TContentParser_Progress(TContentParser *self)
{
	slim_int result;
	if (self->fClass == slim_nil)
		return SLIM_POLL_CONTINUE;
	SLIM_LOG_FUNCENTER(TContentParserClass, ProgressProc, self, (""));
	result = (*self->fClass->fProgressProc)(self);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

void
TContentParser_Abort(TContentParser *self)
{
	if (self->fClass == slim_nil)
		return;
	(*self->fClass->fAbortProc)(self);
}

slim_int
TContentParser_Rewind(TContentParser *self)
{
	slim_int err;

	if (self->fClass == slim_nil || self->fClass->fRewindProc == slim_nil)
		return SLIM_E_GENERIC;
	SLIM_LOG_FUNCENTER(TContentParserClass, RewindProc, self, (""));
	err = (*self->fClass->fRewindProc)(self);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	return err;
}

static void
TContentParser_SetOutlineCharSet(TContentParser *self)
{
	slim_int charset;

	charset = TI18NConverter_DeterminedCharSet(&self->fI18NConverter);
	SLIM_ASSERT(charset >= 0);
	TPageOutline_SetOriginalCharSet(self->fPageOutline, charset);

	charset = TI18NConverter_ConvertedCharSet(&self->fI18NConverter);
	SLIM_ASSERT(charset >= 0);
	TPageOutline_SetContentStringCharSet(self->fPageOutline, charset);
}

void
TContentParser_SetDocTreeReady(TContentParser *self)
{

	if (self->fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY)
		return;
	TContentParser_SetOutlineCharSet(self);
	self->fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEREADY;
}

slim_int
TContentParser_CreateElement(TContentParser *self, slim_char *in_tag, slim_int in_len, slim_int in_charset,
	slim_pix *out_pix)
{
	if (self->fClass == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (self->fClass->fCreateElementProc == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (in_len == 0) {
		return SLIM_E_INVAL;
	}
	if (!slim_isxml_name_1st(in_tag[0]) && !slim_isnonascii(in_tag[0])) {
		return SLIM_E_INVAL;
	}
	return (*self->fClass->fCreateElementProc)(self, in_tag, in_len, in_charset, out_pix);
}

void
TContentParser_SetI18NConvParam(TContentParser *self, TI18NConverter *in_conv)
{
	self->fI18NConverter = *in_conv;
}

slim_bool
TContentParser_SetDetectedCharSet(TContentParser *self, slim_int in_charset)
{
	TI18NConvParam *param;
	slim_int cur_charset;

	if(in_charset == SLIM_CHARSET_UNKNOWN)
		return slim_false;

	if (TI18NConverter_DeterminedCharSet(&self->fI18NConverter) == SLIM_CHARSET_UNKNOWN){
		TI18NConverter_SetDeterminedCharSet(&self->fI18NConverter, in_charset);
		return slim_true;
	}
	param = TContentDeterminer_I18NConvParam(&self->fContentDeterminer);
	cur_charset = TI18NConverter_DeterminedCharSet(&self->fI18NConverter);
	if (param->fRequestedCharSet == SLIM_CHARSET_UNKNOWN &&
	    param->fAutoDetectLangSet == SLIM_I18N_LANGSET_ANON
	    && cur_charset != in_charset
	    && CharSetInfo_GetLangSet(cur_charset) != CharSetInfo_GetLangSet(in_charset)){
		TContentDeterminerClass *dtmcls;
		TContentDeterminer dtm;
		dtmcls = self->fClass->fContentDeterminerClass;
		TContentDeterminer_Start(&dtm, dtmcls, self->fContent, slim_nil);
		TContentDeterminer_SetDetectedCharSet(&dtm, in_charset);
		TContentDeterminer_SkipMIMETypeProcess(&dtm);
		TContentDeterminer_Progress(&dtm);
		if(TContentDeterminer_AdoptedCharSet(&dtm) == in_charset){
			TI18NConverter_SetDeterminedCharSet(&self->fI18NConverter, in_charset);
			return slim_true;
		}
	}
	return slim_false;
}

slim_int
TContentParser_Parse(TContentParser *self, slim_char *in_s, slim_int in_len, slim_char *in_internal_s, slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	slim_int err, len, internal_consume_len;

	if (self->fClass == slim_nil) {
		*out_consume = -1;
		return SLIM_E_GENERIC;
	}
	SLIM_ASSERT(SLIM_IF_THEN(self->fExternalParsingContents == 0, ((in_internal_s >= in_s) && (in_internal_s <= in_s + in_len))));

	self->fInternalString = in_internal_s;
	
	/* If it's SLIM_MIME_APPLICATION_WMLC (confirm the charset in TWMLParser_NotifyCharset()) */
	if (!(MIMEInfo_IDIsWML(TContent_MIMEInfoClass(self->fContent), self->fContentType) &&
		self->fContentType != SLIM_MIME_TEXT_WML)) {
		if (TPageOutline_ContentStringCharSet(self->fPageOutline) < 0)
			TContentParser_SetOutlineCharSet(self);
	}
	err = (*self->fClass->fParseProc)(self, in_s, in_len, in_charset, in_eod, &len);
	SLIM_LOG_MSG(("ret=%d, len=%d, ExternalParsingContents=%d", err, len, self->fExternalParsingContents));
	if (len > 0 && self->fExternalParsingContents == 0) {
		internal_consume_len = (in_s + len) - in_internal_s;
		if (internal_consume_len > 0)
			self->fPageOutline->fContentLen += internal_consume_len;
		SLIM_LOG_MSG(("consumed=%d, PageOutline->ContentLen=%d", internal_consume_len, self->fPageOutline->fContentLen));
	}
	*out_consume = len;
	return err;
}

slim_int
TContentParser_OffsetOfOutlineContent(TContentParser *self, slim_char *in_s)
{
	slim_int offset;

	if (self->fExternalParsingContents > 0) {
		offset = -1;
	} else {
		if (in_s >= self->fInternalString)
			offset = (in_s - self->fInternalString) + self->fPageOutline->fContentLen;
		else
			offset = -1;
	}
	return offset;
}

slim_int
TContentParser_SubstituteUnicode(TContentParser *self, slim_char *out_buf, slim_int in_code, slim_int in_to_chset, slim_int in_case)
{
	return TCDATAFormatter_ConvertUnicodeByCase(&self->fCDATAFormatter, out_buf, in_code, in_to_chset, in_case);
}

slim_bool
TContentParser_ParseReference(TContentParser *self, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int *out_code, slim_int in_case)
{
	return TCDATAFormatter_ParseReferenceByCase(&self->fCDATAFormatter, in_s, in_len, in_has_semicolon, out_code, in_case);
}

slim_int
TContentParser_ResolveReference(TContentParser *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int in_to_chset, slim_int in_case)
{
	return TCDATAFormatter_ResolveReferenceByCase(&self->fCDATAFormatter, out_buf, in_s, in_len, in_has_semicolon, in_to_chset, in_case);
}


/* NOTE: self may be slim_nil */
slim_int
TContentParser_FormatCDATA(TContentParser *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_to_charset, slim_int in_from_charset, slim_int in_case)
{
	slim_int len;
	TCDATAFormatterClass cdfcls;
	TCDATAFormatter *pcdf, cdf;

	if(self)
		pcdf = &self->fCDATAFormatter;
	else{
		CDATAFormatter_Initialize(&cdfcls, slim_nil);
		TCDATAFormatter_Init(&cdf, &cdfcls, slim_nil);
		pcdf = &cdf;
	}

	len = TCDATAFormatter_FormatByCase(pcdf, out_buf, in_s, in_len, in_to_charset, in_from_charset, in_case);

	if(pcdf == &cdf){
		TCDATAFormatter_Tidy(&cdf);
		CDATAFormatter_Finalize(&cdfcls);
	}
	return len;
}

TxxMLElementInfo *
TContentParser_FindElementInfoByX(TContentParser *self, TxxMLInfo *in_info, slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLSchema *schema;

	schema = slim_nil;
	if (in_info) {
		if (self->fClass->fSelectDefaultSchema)
			schema = (*self->fClass->fSelectDefaultSchema)(self, in_info->fxxMLID, slim_nil);
		else
			schema = in_info->fDefaultSchema;
	}
	if (schema == slim_nil) {
		schema = self->fDefaultSchema;
		if (schema == slim_nil)
			return slim_nil;
	}
	return TxxMLSchema_FindElementByX(schema, in_s, in_len_or_id);
}

TxxMLAttrInfo *
TContentParser_FindAttrInfoByX(TContentParser *self, TxxMLInfo *in_info, slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLSchema *schema;

	schema = slim_nil;
	if (in_info) {
		if (self->fClass->fSelectDefaultSchema)
			schema = (*self->fClass->fSelectDefaultSchema)(self, in_info->fxxMLID, slim_nil);
		else
			schema = in_info->fDefaultSchema;
	}
	if (schema == slim_nil) {
		schema = self->fDefaultSchema;
		if (schema == slim_nil)
			return slim_nil;
	}
	return TxxMLSchema_FindAttrByX(schema, in_elem_s, in_elem_len_or_id, in_s, in_len_or_id);
}

TxxMLInfo *
TContentParser_FindInfoByID(TContentParser *self, slim_int in_ml_id)
{
	switch (in_ml_id) {
	case SLIM_xxML_UNKNOWN:
		return &self->fClass->fSchemaStore->fUnknownInfo;
	case SLIM_xxML_ANON:
		return &self->fClass->fSchemaStore->fAnonInfo;
	default:
		SLIM_ASSERT(in_ml_id >= 0 && in_ml_id < SLIM_xxMLINFO_MAX_ITEMS);
		return TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, in_ml_id);
	}
}

slim_bool
TContentParser_FindInfoByX(TContentParser *self, slim_char *in_s, slim_int in_len, slim_bool in_namespace, TxxMLInfo **out_info)
{
	TxxMLSchema *schema;

	schema = TxxMLSchemaStore_FindSchemaByX(self->fClass->fSchemaStore, in_s, in_len,
		in_namespace ? SLIM_xxMLSCMSTORE_FINDBY_NAMESPACE : SLIM_xxMLSCMSTORE_FINDBY_PUBLICID);
	if (out_info)
		*out_info = TContentParser_FindInfoByID(self, schema ? schema->fxxMLID : SLIM_xxML_UNKNOWN);
	return (schema != slim_nil);
}

slim_int
TContentParser_StartPartialParse(TContentParser *self, slim_pix in_pix, slim_bool in_text_mode)
{
	if (self->fClass == slim_nil || self->fClass->fStartPartialParseProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*self->fClass->fStartPartialParseProc)(self, in_pix, in_text_mode);
}

void
TContentParser_EndPartialParse(TContentParser *self, slim_int in_err, slim_pix *out_partial_root_pix)
{
	if (self->fClass == slim_nil || self->fClass->fEndPartialParseProc == slim_nil)
		return;
	(*self->fClass->fEndPartialParseProc)(self, in_err, out_partial_root_pix);
}

slim_int
TContentParser_ParseScript(TContentParser *self, slim_pix in_page_script_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
{
	if (self->fClass == slim_nil || self->fClass->fParseScriptProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*self->fClass->fParseScriptProc)(self, in_page_script_pix, out_engine, out_thread);
}

slim_bool
TContentParser_Write(TContentParser *self, void *in_data, slim_int in_len)
{
	return TContentReader_Write(&self->fContentReader.Base, in_data, in_len);
}

void
TContentParser_SetDocTypeMode(TContentParser *self, slim_int in_override_mode, slim_int in_auto_mode)
{
	slim_int mode;

	mode = in_override_mode;
	if (mode == SLIM_PREF_DOCTYPEMODE_AUTO)
		mode = in_auto_mode;

	switch (mode) {
	case SLIM_PREF_DOCTYPEMODE_ALMOST_STANDARDS:
		TPageOutline_SetDocTypeMode(self->fPageOutline, slim_false, slim_false);
		break;
	case SLIM_PREF_DOCTYPEMODE_FULL_STANDARDS:
		TPageOutline_SetDocTypeMode(self->fPageOutline, slim_true, slim_false);
		break;
	case SLIM_PREF_DOCTYPEMODE_QUIRKS:
		TPageOutline_SetDocTypeMode(self->fPageOutline, slim_false, slim_true);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
ContentParser_Initialize(TContentParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
						 TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
						 TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time)
{
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fI18NConverterClass = in_dtmn_class->fI18NConverterClass;
	in_class->fMIMEInfoClass = in_dtmn_class->fMIMEInfoClass;
	in_class->fURLSchemeInfoClass = in_scheme_class;
	in_class->fMaxStayTime = in_max_stay_time;
	in_class->fCDATAFormatterClass = in_cdatafmt_class;
	in_class->fContentDeterminerClass = in_dtmn_class;
	in_class->fSchemaStore = in_schema_store;

	in_class->fStartProc = slim_nil;
	in_class->fNotifyStartProc = slim_nil;
	in_class->fParseProc = slim_nil;
	in_class->fTidyProc = slim_nil;
	in_class->fProgressProc = slim_nil;
	in_class->fAbortProc = slim_nil;
	in_class->fTidyForRestartProc = slim_nil;
	in_class->fRewindProc = slim_nil;
	in_class->fInitCDATAFormatter = slim_nil;
	in_class->fSelectDefaultSchema = slim_nil;
	in_class->fStartPartialParseProc = slim_nil;
	in_class->fEndPartialParseProc = slim_nil;
	in_class->fCreateElementProc = slim_nil;
	in_class->fInsertBeforeNodeProc = slim_nil;
	in_class->fReplaceChildNodeProc = slim_nil;
	in_class->fRemoveChildNodeProc = slim_nil;
	in_class->fReplaceElementProc = slim_nil;
	in_class->fInsertElementProc = slim_nil;
	in_class->fQueryUnchainProc = slim_nil;
	in_class->fNotifyUnchainProc = slim_nil;
	in_class->fQueryModifyAttributeProc = slim_nil;
	in_class->fNotifyModifyAttributeProc = slim_nil;
	in_class->fParseScriptProc = slim_nil;
}


void
ContentParser_Finalize(TContentParserClass *in_class)
{
}
