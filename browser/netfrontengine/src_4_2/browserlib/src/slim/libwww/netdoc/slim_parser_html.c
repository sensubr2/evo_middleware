/*
	slim_parser_html.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/dom1ifid.h>
#include <slim/private/token/htat.h>
#include <slim/private/token/hten.h>

#define TTextHTMLParser_BrowserPref(self) (TBrowserPane_BrowserPref(TTextHTMLParser_BrowserPane(self)))
#define TTextHTMLParser_FrameSetThumbnail(self) (TTextHTMLParser_BrowserPref(self)->fFrameSetThumbnail)
#define TTextHTMLParser_SetDocTreeReady(self) TContentParser_SetDocTreeReady(&(self)->fBase)

#define THTMLURLExtractor_MakeInvalid(self) ((self)->fHandleURLProc = slim_nil)
#define THTMLURLExtractor_IsValid(self) ((self)->fHandleURLProc != slim_nil)
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
#define TTextHTMLParser_IsPreFetchInclusionEnabled(self) (TBrowser_IsPrefetchInclusionEnabled(TBrowserPane_Browser(TTextHTMLParser_BrowserPane((self)))))
#define TTextHTMLParser_MakePreFetcherInvalid(self) (THTMLURLExtractor_MakeInvalid(&((self)->fInclPreFetcher.fExtractor)))
#define TTextHTMLParser_IsPreFetcherValid(self) (THTMLURLExtractor_IsValid(&((self)->fInclPreFetcher.fExtractor)))
#endif

SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_UNKNOWN = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTEL_UNKNOWN, 0 },
	SLIM_HTELEM_PARSER_UNKNOWN, 0, SLIM_DOM1_IF_HTMLElement
};


SLIM_ROM THTMLAttrInfo cSlim_HTMLAttrInfo_Unknown = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTAT_UNKNOWN, 0 }
};


/* prototype */

static slim_int TTextHTMLParser_RewindSpeculativeParse(TTextHTMLParser *self);
static void TTextHTMLParser_AbortSpeculativeParse(TTextHTMLParser *self);
static void TTextHTMLParser_RemoveNSMapItem(TTextHTMLParser *self, slim_pix in_pix);
static slim_bool TTextHTMLParser_InitPrefixMapping(TTextHTMLParser *self);
static void TTextHTMLParser_TidyPrefixMapping(TTextHTMLParser *self);
static void TTextHTMLParser_SaveProgressState(TTextHTMLParser *self, TTextHTMLParserProgressState *out_state);
static void TTextHTMLParser_RestoreProgressState(TTextHTMLParser *self, TTextHTMLParserProgressState *in_state);

/* HTMLSchema */

TxxMLElementInfo *
THTMLSchema_DefaultFindHTMLElementInfoByX(slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLElementInfo *)HTMLElementInfo_FindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_HTEL_TOKENS)
		return (TxxMLElementInfo *)HTMLElementInfo_GetItem(in_len_or_id);
	return slim_nil;
}

TxxMLElementInfo *
THTMLSchema_DefaultFindDHTMLElementInfoByX(slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLElementInfo *elem_info;
	if(in_s) {
		elem_info = (TxxMLElementInfo *)HTMLElementInfo_FindSS(in_s, in_len_or_id);
		if (elem_info)
			return elem_info;
		return (TxxMLElementInfo *)SLIM_TOKEN_HTEL_UNKNOWN;
	}
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_HTEL_TOKENS)
		return (TxxMLElementInfo *)HTMLElementInfo_GetItem(in_len_or_id);
	return slim_nil;
}

TxxMLAttrInfo *
THTMLSchema_DefaultFindHTMLAttrInfoByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLAttrInfo *)HTMLAttrInfo_FindSS(in_s, in_len_or_id);
	if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_HTAT_TOKENS)
		return (TxxMLAttrInfo *)HTMLAttrInfo_GetItem(in_len_or_id);
	return slim_nil;
}

TxxMLAttrInfo *
THTMLSchema_DefaultFindDHTMLAttrInfoByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLAttrInfo *attr_info;

	if(in_s){
		attr_info = (TxxMLAttrInfo *)HTMLAttrInfo_FindSS(in_s, in_len_or_id);
		if (attr_info)
			return attr_info;
		return (TxxMLAttrInfo *)SLIM_TOKEN_HTAT_UNKNOWN;
	}
	if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_HTAT_TOKENS)
		return (TxxMLAttrInfo *)HTMLAttrInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static slim_int
THTMLSchema_FindAttr2ByX(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info)
{
	TxxMLAttrInfo *attr_info;

	if (in_attr_schema_info) {
		attr_info = TxxMLSchema_FindAttrByX(in_attr_schema_info, in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
		if (attr_info) {
			*out_schema_info = in_attr_schema_info;
			*out_attr_info = attr_info;
			return SLIM_E_OK;
		}
	}
	*out_schema_info = self;
	*out_attr_info = (*self->fFindAttrByX)(in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
	return SLIM_E_OK;
}

static slim_bool
TXHTMLSchema_DefaultIsKnownNameSpace(slim_char *in_s, slim_int in_len)
{
	TNSURIInfo *info;

	info = NSURIInfo_CaseFindSS(in_s, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_XHTML);
}

void
THTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_HTML,
#ifdef SLIM_CONFIG_DOM
		THTMLSchema_DefaultFindDHTMLElementInfoByX,
		THTMLSchema_DefaultFindDHTMLAttrInfoByX,
#else
		THTMLSchema_DefaultFindHTMLElementInfoByX,
		THTMLSchema_DefaultFindHTMLAttrInfoByX,
#endif
		slim_nil, slim_nil);
	self->fFindAttr2ByX = THTMLSchema_FindAttr2ByX;
}

void
TXHTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_XHTML,
#ifdef SLIM_CONFIG_DOM
		THTMLSchema_DefaultFindDHTMLElementInfoByX,
		THTMLSchema_DefaultFindDHTMLAttrInfoByX,
#else
		THTMLSchema_DefaultFindHTMLElementInfoByX,
		THTMLSchema_DefaultFindHTMLAttrInfoByX,
#endif
		TXHTMLSchema_DefaultIsKnownNameSpace, slim_nil);
	self->fFindAttr2ByX = THTMLSchema_FindAttr2ByX;
}

/*-----------------------
	HTML URL Extractor
 -----------------------*/
#define THTMLURLExtractor_PageDepot(self)		(&(self)->fPane->fPageDepot)
#define THTMLURLExtractor_BaseURL(self)			((self)->fBaseURL)
#define THTMLURLExtractor_UserData(self)		((self)->fUserData)

#define THTMLURLExtractor_IgnoreBASE(self)		((self)->fFlag &= ~SLIM_HTMLURLEXT_BASE)
#define THTMLURLExtractor_IgnoreFRAMESET(self)	((self)->fFlag &= ~SLIM_HTMLURLEXT_FRAMESET)

#define THTMLURLExtractor_IgnoreImage(self)		((self)->fFlag &= ~SLIM_HTMLURLEXT_IMAGE)
#define THTMLURLExtractor_IgnoreEmbed(self)		((self)->fFlag &= ~(SLIM_HTMLURLEXT_EMBED|SLIM_HTMLURLEXT_APPLET))
#define THTMLURLExtractor_IgnoreApplet(self)	((self)->fFlag &= ~SLIM_HTMLURLEXT_APPLET)
#define THTMLURLExtractor_IgnoreIFrame(self)	((self)->fFlag &= ~SLIM_HTMLURLEXT_IFRAME)
#define THTMLURLExtractor_IgnoreFrame(self)		((self)->fFlag &= ~(SLIM_HTMLURLEXT_FRAME|SLIM_HTMLURLEXT_FRAMESET))
#define THTMLURLExtractor_IgnoreScript(self)	((self)->fFlag &= ~SLIM_HTMLURLEXT_SCRIPT)
#define THTMLURLExtractor_IgnoreExtStyle(self)	((self)->fFlag &= ~SLIM_HTMLURLEXT_EXT_STYLE)
#define THTMLURLExtractor_IgnoreExtScript(self)	((self)->fFlag &= ~SLIM_HTMLURLEXT_EXT_SCRIPT)

#define THTMLURLExtractor_NoTarget(self)		(((self)->fFlag & ~SLIM_HTMLURLEXT_BASE) == 0)

#ifdef SLIM_PREFETCHER_USE_EASYSKIP
#define SLIM_HTMLURLEXT_SKIPPING_SCRIPTPART	(0x00000400)
#define THTMLURLExtractor_StartSkipScriptPart(self) ((self)->fFlag |= SLIM_HTMLURLEXT_SKIPPING_SCRIPTPART)
#define THTMLURLExtractor_EndSkipScriptPart(self) ((self)->fFlag &= ~SLIM_HTMLURLEXT_SKIPPING_SCRIPTPART)
#define THTMLURLExtractor_IsSkipScriptPart(self) ((self)->fFlag & SLIM_HTMLURLEXT_SKIPPING_SCRIPTPART)
#endif

#define slim_htmlurlext_find_elem_info(str, len)	\
	((THTMLElementInfo *)THTMLSchema_DefaultFindHTMLElementInfoByX((str), (len)))

#define slim_htmlurlext_find_attr_info(id, str, len)	\
	((THTMLAttrInfo *)THTMLSchema_DefaultFindHTMLAttrInfoByX(slim_nil, (id), (str), (len)))

static THTMLAttrInfo *
slim_htmlurlext_find_attr_val(slim_int in_elem_id, slim_int in_attr_id, 
							  slim_char *in_str, slim_int in_len, slim_split_ss out_val[1])
{
	THTMLAttrInfo *attr_info;
	slim_split_ss attr[SLIM_SPLIT_HTMLATTR_SPLITS];

	slim_www_split_html_attr_first(in_str, in_len, attr);
	while (slim_www_split_html_attr_next(attr)) {
		attr_info = slim_htmlurlext_find_attr_info(
						in_elem_id, 
						attr[SLIM_SPLIT_HTMLATTR_NAME].s, 
						attr[SLIM_SPLIT_HTMLATTR_NAME].len);
		if (attr_info != slim_nil && attr_info->fBase.fID == in_attr_id) {
			out_val[0] = attr[SLIM_SPLIT_HTMLATTR_VALUE];
			return attr_info;
		}
	}

	return slim_nil;
}

static slim_int
THTMLURLExtractor_MakeURL(THTMLURLExtractor *self, slim_char *in_url, slim_int in_len, 
						  TURLString *out_url, slim_int *out_charset)
{
	slim_int charset;

	charset = TI18NConverter_ConvertedCharSet(self->fI18NConverter);

	return slim_www_make_html_url(
				self->fBaseURL, in_url, in_len, 
				charset, self->fClass->fURLSchemeInfoClass, self->fPane, out_url, out_charset);
}

slim_int
THTMLURLExtractor_HandleURL(THTMLURLExtractor *self, slim_char *in_url, slim_int in_len, 
							THTMLElementInfo *in_elem_info, THTMLAttrInfo *in_attr_info, slim_int in_type)
{
	slim_int err;
	slim_int charset;
	TURLString url;

	if (in_len <= 0)
		return SLIM_E_OK;

	err = THTMLURLExtractor_MakeURL(self, in_url, in_len, &url, &charset);
	if (err == SLIM_E_OK) {
		err = (*self->fHandleURLProc)(self, url, charset, in_elem_info, in_attr_info, in_type);
		TURLString_Delete(url);
	}

	return err;
}

static slim_int
THTMLURLExtractor_OpenAPPLET(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_APPLET) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
	self->fModeTerminator = in_elem_info->fBase.fID;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_OpenBASE(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_int err;
	TURLString url;
	slim_split_ss val;
	THTMLAttrInfo *attr_info;

	if ((self->fFlag & SLIM_HTMLURLEXT_BASE) == 0)
		return SLIM_E_OK;

	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_href, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &val);
	if (attr_info == slim_nil)
		return SLIM_E_OK;

	err = THTMLURLExtractor_MakeURL(self, val.s, val.len, &url, slim_nil);
	if (err == SLIM_E_OK) {
		TURLString_Delete(self->fBaseURL);
		self->fBaseURL = url;
		THTMLURLExtractor_IgnoreBASE(self);
	}

	return err;
}

static slim_int
THTMLURLExtractor_OpenFRAMESET(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_FRAME) == 0)
		return SLIM_E_OK;
	if ((self->fFlag & SLIM_HTMLURLEXT_FRAMESET) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_xxMLTKNZ_FLAG_MODE_PTEXT);
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_OpenIFRAME(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_IFRAME) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
	self->fModeTerminator = in_elem_info->fBase.fID;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_OpenIMG(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_split_ss val;
	THTMLAttrInfo *attr_info;

	if ((self->fFlag & SLIM_HTMLURLEXT_IMAGE) == 0)
		return SLIM_E_OK;

	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_src, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &val);
	if (attr_info == slim_nil)
		return SLIM_E_OK;

	return THTMLURLExtractor_HandleURL(self, val.s, val.len, in_elem_info, attr_info, SLIM_HTMLURLEXT_TYPE_IMAGE);
}

static slim_int
THTMLURLExtractor_OpenINPUT(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_split_ss val;
	THTMLAttrInfo *attr_info;

	if ((self->fFlag & SLIM_HTMLURLEXT_IMAGE) == 0)
		return SLIM_E_OK;

	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_type, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &val);
	if (attr_info == slim_nil)
		return SLIM_E_OK;
	if (!slim_ss_istreq_ss(val.s, val.len, SLIM_T("image"), 5))
		return SLIM_E_OK;

	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_src, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &val);
	if (attr_info == slim_nil)
		return SLIM_E_OK;

	return THTMLURLExtractor_HandleURL(self, val.s, val.len, in_elem_info, attr_info, SLIM_HTMLURLEXT_TYPE_IMAGE);
}

static slim_int
THTMLURLExtractor_OpenLINK(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_split_ss val[2], href;
	slim_bool found_stylesheet;
	slim_bool found_alternate;
	slim_int media_types, mimetype;
	THTMLAttrInfo *attr_info;
	TPageDepot *depot;
	TMIMEInfoClass *mime_info_class;

	if ((self->fFlag & SLIM_HTMLURLEXT_EXT_STYLE) == 0)
		return SLIM_E_OK;

	/* check href */
	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_href, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, val);
	if (attr_info == slim_nil)
		return SLIM_E_OK;
	href = val[0];

	/* check rel */
	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_rel, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, val);
	if (attr_info == slim_nil)
		return SLIM_E_OK;
	found_stylesheet = found_alternate = slim_false;
	while (slim_spltoken_delim_ctype(val, SLIM_CLIB_CTYPE_WHITE)){
		if (slim_ss_istreq_ss(val[1].s, val[1].len, SLIM_T("stylesheet"), 10))
			found_stylesheet = slim_true;
		else if (slim_ss_istreq_ss(val[1].s, val[1].len, SLIM_T("alternate"), 9))
			found_alternate = slim_true;
	}
	if (!found_stylesheet || found_alternate)
		return SLIM_E_OK;

	/* check media */
	depot = THTMLURLExtractor_PageDepot(self);
	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_media,
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, val);
	if (attr_info == slim_nil)
		media_types = depot->fClass->fDefaultMediaType;
	else
		media_types = slim_www_read_html_media(depot, val[0].s, val[0].len);
	if (!TPageDepot_CanAcceptCSSMediaTypes(THTMLURLExtractor_PageDepot(self), media_types))
		return SLIM_E_OK;

	/* check type */
	mime_info_class = self->fClass->fMIMEInfoClass;
	attr_info = slim_htmlurlext_find_attr_val(
					in_elem_info->fBase.fID, SLIM_TKID_HTAT_type, 
					in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, val);

	if (attr_info != slim_nil &&
		MIMEInfo_ReadContentTypeHeader(mime_info_class, val[0].s, val[0].len, &mimetype, slim_nil) &&
		mimetype != SLIM_MIME_TEXT_CSS)
		return SLIM_E_OK;

	return THTMLURLExtractor_HandleURL(
			self, href.s, href.len, in_elem_info, 
			HTMLAttrInfo_GetItem(SLIM_TKID_HTAT_href), SLIM_HTMLURLEXT_TYPE_CSS);
}

static slim_int
THTMLURLExtractor_OpenNOEMBED(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_EMBED) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
	self->fModeTerminator = in_elem_info->fBase.fID;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_OpenNOFRAMES(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_FRAME) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
	self->fModeTerminator = in_elem_info->fBase.fID;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_OpenNOSCRIPT(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_SCRIPT) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
	self->fModeTerminator = in_elem_info->fBase.fID;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_OpenSCRIPT(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_split_ss src_val, type_val, lang_val;
	THTMLAttrInfo *src_attr_info, *type_attr_info, *lang_attr_info;
	slim_int type;

	if ((self->fFlag & SLIM_HTMLURLEXT_EXT_SCRIPT) == 0)
		return SLIM_E_OK;

	src_attr_info = slim_htmlurlext_find_attr_val(
						in_elem_info->fBase.fID, SLIM_TKID_HTAT_src, 
						in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &src_val);
	if (src_attr_info == slim_nil) {
#ifdef SLIM_PREFETCHER_USE_EASYSKIP
		/* easy check the case, this tag includes / at the end of itself: <script ... /> */
		if (in_token->fBase.fWhole.s[in_token->fBase.fWhole.len - 2] != SLIM_C('/')) {
			THTMLURLExtractor_StartSkipScriptPart(self);
		}
#endif
		return SLIM_E_OK;
	}

	type_attr_info = slim_htmlurlext_find_attr_val(
						in_elem_info->fBase.fID, SLIM_TKID_HTAT_type, 
						in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &type_val);
	if (type_attr_info != slim_nil && type_val.len > 0) {
		type = slim_www_check_script_mime(type_val.s, type_val.len);
		if (type == SLIM_SCRIPT_MIME_NOT_SCRIPT || type == SLIM_SCRIPT_MIME_PARAM_ERROR) {
			return SLIM_E_OK;
		}
	} else {
		lang_attr_info = slim_htmlurlext_find_attr_val(
							in_elem_info->fBase.fID, SLIM_TKID_HTAT_language, 
							in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, &lang_val);
		if (lang_attr_info != slim_nil && lang_val.len > 0) {
			if (!slim_www_check_script_type(lang_val.s, lang_val.len, slim_false))
				return SLIM_E_OK;
		}
	}

	return THTMLURLExtractor_HandleURL(self, src_val.s, src_val.len, in_elem_info, src_attr_info, SLIM_HTMLURLEXT_TYPE_SCRIPT);
}

static slim_int
THTMLURLExtractor_CloseAPPLET(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_APPLET) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
	self->fModeTerminator = -1;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_CloseIFRAME(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_IFRAME) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
	self->fModeTerminator = -1;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_CloseNOEMBED(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_EMBED) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
	self->fModeTerminator = -1;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_CloseNOFRAMES(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_FRAME) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
	self->fModeTerminator = -1;
	return SLIM_E_OK;
}

static slim_int
THTMLURLExtractor_CloseNOSCRIPT(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	if ((self->fFlag & SLIM_HTMLURLEXT_SCRIPT) == 0)
		return SLIM_E_OK;

	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
	self->fModeTerminator = -1;
	return SLIM_E_OK;
}

slim_int
THTMLURLExtractor_OpenElement_Default(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_int err;

	if (in_elem_info->fFlag & SLIM_HTELEM_PARSER_VISUAL)
		THTMLURLExtractor_IgnoreFRAMESET(self);

	switch (in_elem_info->fBase.fID) {
	case SLIM_TKID_HTEL_applet:
		err = THTMLURLExtractor_OpenAPPLET(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_base:
		err = THTMLURLExtractor_OpenBASE(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_frameset:
		err = THTMLURLExtractor_OpenFRAMESET(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_iframe:
		err = THTMLURLExtractor_OpenIFRAME(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_image:
	case SLIM_TKID_HTEL_img:
		err = THTMLURLExtractor_OpenIMG(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_input:
		err = THTMLURLExtractor_OpenINPUT(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_link:
		err = THTMLURLExtractor_OpenLINK(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_noembed:
		err = THTMLURLExtractor_OpenNOEMBED(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_noframes:
		err = THTMLURLExtractor_OpenNOFRAMES(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_noscript:
		err = THTMLURLExtractor_OpenNOSCRIPT(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_script:
		err = THTMLURLExtractor_OpenSCRIPT(self, in_token, in_elem_info);
		break;
	default:
		err = SLIM_E_OK;
		break;
	}
	return err;
}

slim_int
THTMLURLExtractor_CloseElement_Default(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info)
{
	slim_int err;

	if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_NORMAL
		&& in_elem_info->fBase.fID != self->fModeTerminator)
		return SLIM_E_OK;

	switch (in_elem_info->fBase.fID) {
	case SLIM_TKID_HTEL_applet:
		err = THTMLURLExtractor_CloseAPPLET(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_iframe:
		err = THTMLURLExtractor_CloseIFRAME(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_noembed:
		err = THTMLURLExtractor_CloseNOEMBED(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_noframes:
		err = THTMLURLExtractor_CloseNOFRAMES(self, in_token, in_elem_info);
		break;
	case SLIM_TKID_HTEL_noscript:
		err = THTMLURLExtractor_CloseNOSCRIPT(self, in_token, in_elem_info);
		break;
	default:
		err = SLIM_E_OK;
		break;
	}
	return err;
}

static slim_int
HTMLURLExtractor_HandleToken(TTokenHandler *self, TxxMLToken *in_token, slim_opaque in_user_data)
{
	THTMLElementInfo *elem_info;
	THTMLURLExtractor *extractor;
	slim_split_ss ss;
	slim_int err;
	slim_bool start, end;

	extractor = (THTMLURLExtractor *)in_user_data;
	switch (in_token->fBase.fType) {
	case SLIM_xxMLTOKEN_TYPE_StartTag:
		start = slim_true;
		end = slim_false;
		break;
	case SLIM_xxMLTOKEN_TYPE_EndTag:
		start = slim_false;
		end = slim_true;
		break;
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
		start = end = slim_true;
		break;
	case SLIM_xxMLTOKEN_TYPE_Comment:
	case SLIM_xxMLTOKEN_TYPE_DTD:
	case SLIM_xxMLTOKEN_TYPE_PI:
		return SLIM_TKHNDL_E_OK;
	case SLIM_xxMLTOKEN_TYPE_Text:
	case SLIM_xxMLTOKEN_TYPE_CDSect:
	case SLIM_xxMLTOKEN_TYPE_Reference:
	default:
		if ((extractor->fFlag & SLIM_HTMLURLEXT_FRAMESET) != 0
			&& THTMLTokenizer_Mode(&extractor->fTokenizer) == SLIM_HTMLTKNZ_MODE_NORMAL) {
			if (in_token->fBase.fType == SLIM_xxMLTOKEN_TYPE_Text) {
				SLIM_SPLIT_SS_SET(ss, in_token->u.Text.s, in_token->u.Text.len);
				slim_ss_skipwhite(&ss.s, &ss.len);
				if (ss.len > 0) {
					THTMLURLExtractor_IgnoreFRAMESET(extractor);
				}
			} else {
				THTMLURLExtractor_IgnoreFRAMESET(extractor);	/* Ugh!: reference of white character */
			}
		}
		return SLIM_TKHNDL_E_OK;
	}

	elem_info = slim_htmlurlext_find_elem_info(in_token->u.Tag.fName.s, in_token->u.Tag.fName.len);
	if (elem_info == slim_nil)
		return SLIM_TKHNDL_E_OK;

	if (start) {
		if (extractor->fClass->fOpenElementProc) {
			err = (*extractor->fClass->fOpenElementProc)(extractor, in_token, elem_info);
		} else {
			err = THTMLURLExtractor_OpenElement_Default(extractor, in_token, elem_info);
		}
		switch (err) {
		case SLIM_E_OK:
			break;
		case SLIM_E_NOMEM:
			return SLIM_TKHNDL_E_NOMEM;
		default:
			return SLIM_TKHNDL_E_GENERIC;
		}
	}

	if (end) {
		if (extractor->fClass->fCloseElementProc) {
			err = (*extractor->fClass->fCloseElementProc)(extractor, in_token, elem_info);
		} else {
			err = THTMLURLExtractor_CloseElement_Default(extractor, in_token, elem_info);
		}
		switch (err) {
		case SLIM_E_OK:
			break;
		case SLIM_E_NOMEM:
			return SLIM_TKHNDL_E_NOMEM;
		default:
			return SLIM_TKHNDL_E_GENERIC;
		}
	}

	return SLIM_TKHNDL_E_OK;
}

#ifdef SLIM_PREFETCHER_USE_EASYSKIP
static slim_bool
slim_splbefore_closetag(slim_split_ss *inout_ss, slim_char *in_tagname, slim_int in_name_len)
{
	slim_char *start;
	slim_int len;

	start = inout_ss[0].s; len = inout_ss[0].len;
retry:
	if (!slim_splafter_str(inout_ss, SLIM_T("</"))) {
		if (len > 0 && (*(start + len - 1) == SLIM_C('<'))) {
			inout_ss[0].s = start + len - 1; inout_ss[0].len = 1;
			inout_ss[1].s = start; inout_ss[1].len = len - 1;
		} else {
			inout_ss[0].s = start + len; inout_ss[0].len = 0;
			inout_ss[1].s = start; inout_ss[1].len = len;
		}
		return slim_false;
	}
	if (inout_ss[0].len < in_name_len) {
		inout_ss[0].s -= 2; inout_ss[0].len += 2;
		inout_ss[1].s = start; inout_ss[1].len = inout_ss[0].s - start;
		return slim_false;
	}
	if (slim_strncmp_nocase(inout_ss[0].s, in_tagname, in_name_len) != 0)
		goto retry;

	inout_ss[0].s -= 2; inout_ss[0].len += 2;
	inout_ss[1].s = start; inout_ss[1].len = inout_ss[0].s - start;
	return slim_true;
}
#endif /* SLIM_PREFETCHER_USE_EASYSKIP */

static slim_int
HTMLURLExtractor_ReaderParse(TReader *self, TReaderInput *inout_input, slim_int in_max_stay)
{
	slim_int tokenizer_result, handler_result, read_len, start;
	TxxToken *token;
#ifdef SLIM_PREFETCHER_USE_EASYSKIP
	THTMLURLExtractor *extractor;
	extractor = (THTMLURLExtractor*)self->fUserData;
#endif

	start = slimGetTickCount();
	do {
#ifdef SLIM_PREFETCHER_USE_EASYSKIP
		if (THTMLURLExtractor_IsSkipScriptPart(extractor)) {
			slim_split_ss ss[2];
			slim_bool found;

			SLIM_SPLIT_SS_SET(ss[0], TReaderInput_Ptr(inout_input), TReaderInput_Remain(inout_input));
			found = slim_splbefore_closetag(ss, SLIM_T("script"), 6);
			TReaderInput_Seek(inout_input, ss[0].s - ss[1].s, SLIM_SEEK_CUR);
			if (found) {
				THTMLURLExtractor_EndSkipScriptPart(extractor);
			} else {
				if( TReaderInput_HasEOF(inout_input) )
					return SLIM_READER_E_EOF;
				else
					return SLIM_READER_E_IOSLEEP;
			}
		}
#endif
		if( TReaderInput_Remain(inout_input) < 1 ){
			if( TReaderInput_HasEOF(inout_input) )
				return SLIM_READER_E_EOF;
			else
				return SLIM_READER_E_IOSLEEP;
		}

		TTokenizer_ResetToken(self->fTokenizer, TReaderInput_Encoding(inout_input));
		tokenizer_result = TTokenizer_Read(self->fTokenizer, inout_input);
		token = TTokenizer_CurrentToken(self->fTokenizer);
		if(!token)
			return SLIM_READER_E_GENERIC;
		read_len = TxxToken_ReadLen(token, inout_input);

		switch( tokenizer_result ){
		case SLIM_TKNZ_E_DETERMINED:
			handler_result = TTokenHandler_HandleToken(self->fHandler, token, self->fUserData);
			switch(handler_result){
			case SLIM_TKHNDL_E_OK:
			case SLIM_TKHNDL_E_NOTFOUND:
				break;
			case SLIM_TKHNDL_E_WOULDBLOCK:
				return SLIM_READER_E_WOULDBLOCK;
			case SLIM_TKHNDL_E_NOMEM:
				return SLIM_READER_E_NOMEM;
			case SLIM_TKHNDL_E_GENERIC:
			default:
				return SLIM_READER_E_GENERIC;
			}
			break;
		case SLIM_TKNZ_E_TOOSHORT:
			SLIM_ASSERT(!TReaderInput_HasEOF(inout_input));
			return SLIM_READER_E_IOSLEEP;
		case SLIM_TKNZ_E_YIELD:
			return SLIM_READER_E_WOULDBLOCK;
		case SLIM_TKNZ_E_NOMEM:
			return SLIM_READER_E_NOMEM;
		case SLIM_TKNZ_E_INVAL:
			SLIM_ASSERT(read_len > 0);
			/* skip current token */
			break;
		default:
			return SLIM_READER_E_GENERIC;
		}
		TReaderInput_Seek(inout_input, read_len, SLIM_SEEK_CUR);
	} while (in_max_stay < 0 ? slim_true : (slimGetTickCount() - start) < in_max_stay);
	if( TReaderInput_Remain(inout_input) < 1 ){
		if( TReaderInput_HasEOF(inout_input) )
			return SLIM_READER_E_EOF;
		else
			return SLIM_READER_E_IOSLEEP;
	}
	return SLIM_READER_E_WOULDBLOCK;
}

static slim_int
HTMLURLExtractor_ContentRead(TContent in_content, void *in_data, slim_int *inout_len, 
							 slim_int in_offset, slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	slim_int len1, len2, err;
	THTMLURLExtractor *extractor;

	extractor = (THTMLURLExtractor *)in_arg;
	len1 = *inout_len;

	TReaderInput_Initialize(&extractor->fReaderInput, (slim_char *)in_data, len1, in_charset, in_eod);

	/* tokenize and handle token */
	err = HTMLURLExtractor_ReaderParse(&extractor->fReader, &extractor->fReaderInput, extractor->fMaxStayTime);
	switch (err) {
	case SLIM_READER_E_EOF:
		len2 = TReaderInput_Length(&extractor->fReaderInput);
		break;
	case SLIM_READER_E_WOULDBLOCK:
	case SLIM_READER_E_IOSLEEP:
		len2 = TReaderInput_Offset(&extractor->fReaderInput);
		break;
	default:
		len2 = -1;
		break;
	}

	if (len2 < 0) {
		*inout_len = 0;
		return SLIM_POLL_ERROR;
	}

	*inout_len = len2;

	if (in_eod && len1 == len2)
		return SLIM_POLL_DONE;

	return SLIM_POLL_CONTINUE;
}

void
HTMLURLExtractor_Initialize(THTMLURLExtractorClass *in_class, TTextHTMLParserClass *in_parser_class)
{
	in_class->fFlag = SLIM_HTMLURLEXT_DEFAULT;
	in_class->fMIMEInfoClass = in_parser_class->fBase.fMIMEInfoClass;
	in_class->fURLSchemeInfoClass = in_parser_class->fBase.fURLSchemeInfoClass;
	in_class->fI18NConverterClass = in_parser_class->fBase.fI18NConverterClass;
	in_class->fContentDeterminerClass = in_parser_class->fBase.fContentDeterminerClass;
	in_class->fTokenizerClass = in_parser_class->fTokenizerClass;
	TokenHandler_Initialize(&in_class->fTokenHandlerClass, (TokenHandler_HandleTokenProc)HTMLURLExtractor_HandleToken);
	in_class->fOpenElementProc = slim_nil;
	in_class->fCloseElementProc = slim_nil;
}

void
HTMLURLExtractor_Finalize(THTMLURLExtractorClass *in_class)
{
	TokenHandler_Finalize(&in_class->fTokenHandlerClass);
	in_class->fTokenizerClass = slim_nil;
	in_class->fContentDeterminerClass = slim_nil;
	in_class->fI18NConverterClass = slim_nil;
}

slim_bool
THTMLURLExtractor_Initialize(THTMLURLExtractor *self, THTMLURLExtractorClass *in_class, TContentParser *in_parser, 
							 HTMLURLExtractor_HandleURLProc in_proc, slim_opaque in_user_data)
{
	slim_bool ok;
	TContent content;
	TURLString base_url;

	SLIM_ASSERT(in_class != slim_nil);
	SLIM_ASSERT(in_parser != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);

	content = in_parser->fContent;
	SLIM_ASSERT(content != slim_nil);

	base_url = URLString_NewUS(TContent_URL(content));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (base_url == slim_nil)
		return slim_false;
#endif

	self->fClass = in_class;
	self->fFlag = in_class->fFlag;
	self->fModeTerminator = -1;
	self->fObjectNests = 0;
	self->fMaxStayTime = -1; /* *in_parser->fClass->fMaxStayTime; */
	self->fPane = in_parser->fNetDoc->fNetDocChain->fPane;
	self->fBaseURL = base_url;
	self->fContent = content;
	self->fI18NConverter = &in_parser->fI18NConverter;
	TContentDeterminer_Start(&self->fContentDeterminer, in_class->fContentDeterminerClass, content, slim_nil);
	ok = TTextContentReader_Initialize(
			&self->fContentReader, content, HTMLURLExtractor_ContentRead, 
			(slim_opaque)self, self->fI18NConverter, &self->fContentDeterminer);
	if (!ok) {
		TContentDeterminer_Tidy(&self->fContentDeterminer);
		TURLString_Delete(base_url);
		return slim_false;
	}
	ok = TTokenizer_Init(&self->fTokenizer.fBase.fBase, &in_class->fTokenizerClass->fBase.fBase);
	if (!ok) {
		TContentReader_Finalize(&self->fContentReader.fBase);
		TContentDeterminer_Tidy(&self->fContentDeterminer);
		TURLString_Delete(base_url);
		return slim_false;
	}
	THTMLTokenizer_AutomaticModeControl(&self->fTokenizer, slim_true);
	TTokenHandler_Initialize(&self->fTokenHandler, &in_class->fTokenHandlerClass);
	TReader_Initialize(&self->fReader, &self->fTokenizer.fBase.fBase, &self->fTokenHandler, (slim_opaque)self);
	self->fHandleURLProc = in_proc;
	self->fUserData = in_user_data;
	return slim_true;
}

void
THTMLURLExtractor_Finalize(THTMLURLExtractor *self)
{
	SLIM_ASSERT(self->fBaseURL != slim_nil);

	if (!THTMLURLExtractor_IsValid(self))
		return;
	TReader_Tidy(&self->fReader);
	TTokenHandler_Tidy(&self->fTokenHandler);
	TTokenizer_Tidy(&self->fTokenizer.fBase.fBase);
	TContentReader_Finalize(&self->fContentReader.fBase);
	TContentDeterminer_Tidy(&self->fContentDeterminer);
	TURLString_Delete(self->fBaseURL);
	THTMLURLExtractor_MakeInvalid(self);
}

slim_int
THTMLURLExtractor_Progress(THTMLURLExtractor *self)
{
	slim_int result;
	if (THTMLURLExtractor_NoTarget(self))
		return SLIM_POLL_DONE;

	SLIM_LOG_FUNCENTER(TContentReader, Progress, &self->fContentReader.fBase, (""));
	result = TContentReader_Progress(&self->fContentReader.fBase);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}


/*-------------------------------
	HTML Inclusion Pre-Fetcher
 -------------------------------*/
#define THTMLInclPreFetcher_IgnoreImage(self)		THTMLURLExtractor_IgnoreImage(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreEmbed(self)		THTMLURLExtractor_IgnoreEmbed(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreApplet(self)		THTMLURLExtractor_IgnoreApplet(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreIFrame(self)		THTMLURLExtractor_IgnoreIFrame(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreFrame(self)		THTMLURLExtractor_IgnoreFrame(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreScript(self)		THTMLURLExtractor_IgnoreScript(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreExtStyle(self)	THTMLURLExtractor_IgnoreExtStyle(&(self)->fExtractor)
#define THTMLInclPreFetcher_IgnoreExtScript(self)	THTMLURLExtractor_IgnoreExtScript(&(self)->fExtractor)

static slim_int
THTMLInclPreFetcher_HandleURL(THTMLURLExtractor *self, TURLString in_url, slim_int in_charset, 
							  THTMLElementInfo *in_elem_info, THTMLAttrInfo *in_attr_info, slim_int in_type)
{
	slim_int err;
	slim_pix pix;
	TPageDepot *depot;

	SLIM_ASSERT(in_elem_info != slim_nil);
	SLIM_ASSERT(in_attr_info != slim_nil);

	depot = THTMLURLExtractor_PageDepot(self);

	switch (in_type) {
	case SLIM_HTMLURLEXT_TYPE_IMAGE:
		err = TPageDepot_RequestImageUS(depot, in_url, in_charset, SLIM_DEPOT_REQIMG_ALWAYS, &pix);
		break;
	case SLIM_HTMLURLEXT_TYPE_CSS:
		err = TPageDepot_RequestExternalCSS(depot, in_url, &pix);
		if (err == SLIM_E_OK) {
			TPageDepot_StyleSheetsInclusionRef(depot, pix);
		}
		break;
	case SLIM_HTMLURLEXT_TYPE_SCRIPT:
		err = TPageDepot_RequestExternalScript(depot, in_url, &pix);
		if (err == SLIM_E_OK) {
			TPageDepot_ScriptInclusionRef(depot, pix);
		}
		break;
	default:
		err = SLIM_E_OK;
		break;
	}

	/* ignore SLIM_E_INVAL. continue to prefetch */
	return (err == SLIM_E_INVAL ? SLIM_E_OK : err);
}

slim_bool
THTMLInclPreFetcher_Initialize(THTMLInclPreFetcher *self, THTMLURLExtractorClass *in_extractor_class, 
							   TContentParser *in_parser)
{
	slim_bool ok;

	self->fFlag = SLIM_HTMLINCLPF_FLAG_NONE;

	ok = THTMLURLExtractor_Initialize(
			&self->fExtractor, in_extractor_class, in_parser, 
			(HTMLURLExtractor_HandleURLProc)THTMLInclPreFetcher_HandleURL, (slim_opaque)self);
	if (!ok)
		return slim_false;

	return slim_true;
}

void
THTMLInclPreFetcher_Finalize(THTMLInclPreFetcher *self)
{
	THTMLURLExtractor_Finalize(&self->fExtractor);
}

slim_int
THTMLInclPreFetcher_Progress(THTMLInclPreFetcher *self)
{
	slim_int poll;

	if ((self->fFlag & SLIM_HTMLINCLPF_FLAG_DONE) != 0)
		return SLIM_POLL_DONE;
	else if ((self->fFlag & SLIM_HTMLINCLPF_FLAG_ERROR) != 0)
		return SLIM_POLL_ERROR;

	SLIM_LOG_FUNCENTER(THTMLURLExtractor, Progress, &self->fExtractor, (""));
	poll = THTMLURLExtractor_Progress(&self->fExtractor);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
	switch (poll) {
	case SLIM_POLL_DONE:
		self->fFlag |= SLIM_HTMLINCLPF_FLAG_DONE;
		break;
	case SLIM_POLL_ERROR:
		self->fFlag |= SLIM_HTMLINCLPF_FLAG_ERROR;
		break;
	default:
		break;
	}

	return poll;
}

void
THTMLInclPreFetcher_ReflectWindowSetting(THTMLInclPreFetcher *self, TBrowserWindow *in_window)
{
	/* lookup window depot flag and setup pre-fetcher */
	if ((TBrowserWindow_ImageDisables(in_window) & SLIM_DEPOT_DISABLE_IMAGE_NORMAL) != 0 ||
		TBrowserWindow_AutoLoadImageBound(in_window) != -1) {
		THTMLInclPreFetcher_IgnoreImage(self);
	}
	if ((TBrowserWindow_CSSDisables(in_window) & SLIM_DEPOT_DISABLE_CSS_LINK) != 0) {
		THTMLInclPreFetcher_IgnoreExtStyle(self);
	}
	if ((TBrowserWindow_ScriptDisables(in_window) & SLIM_DEPOT_DISABLE_SCRIPT_SRC) != 0) {
		THTMLInclPreFetcher_IgnoreExtScript(self);
	}
	if ((TBrowserWindow_ScriptDisables(in_window) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE) != 0) {
		THTMLInclPreFetcher_IgnoreScript(self);
	}
	if (!TBrowserWindow_EnableFrameSet(in_window)) {
		THTMLInclPreFetcher_IgnoreFrame(self);
	}
	if (!TBrowserWindow_EnableIFrame(in_window)) {
		THTMLInclPreFetcher_IgnoreIFrame(self);
	}
	if (!TBrowserWindow_EnableEmbed(in_window)) {
		THTMLInclPreFetcher_IgnoreEmbed(self);
	} else {
		TNSPlugin *plugin = &(TBrowserWindow_Browser(in_window)->fNSPlugin);
		slim_split_ss type_ss;

		SLIM_SPLIT_SS_SET(type_ss, SLIM_TKNAM_MIME_application_x_java, SLIM_TKLEN_MIME_application_x_java);
		if (TNSPlugin_FindClass(plugin, &type_ss, slim_nil, slim_nil, slim_nil) == slim_pix_nil)
			THTMLInclPreFetcher_IgnoreApplet(self);
	}
}

/* AttrBuilder */
static void
TTempHTMLAttrItem_Tidy(TTempHTMLAttrItem *self)
{
	TOutlineNameID_Tidy(&self->fNameID);
}

void
THTMLAttrBuilder_RemoveItem(THTMLAttrBuilder *self, slim_int in_index)
{
	TTempHTMLAttrItem *item;
	THTMLAttrInfo *info;
	item = THTMLAttrBuilder_LocateItem(self, in_index);
	if(TOutlineNameID_IsAvailable(&item->fNameID)){
		info = TOutlineNameID_ToHTMLAttrInfo(&item->fNameID);
		if(info != SLIM_TOKEN_HTAT_UNKNOWN)
			THTMLAttrBuilder_UnsetExistence(self, info->fBase.fID);
		TOutlineNameID_Tidy(&item->fNameID);
	}
	THTMLAttrBuilder_UnlocateItem(self, in_index);
}

slim_int
THTMLAttrBuilder_AddItemByX(THTMLAttrBuilder *self, slim_char *in_s, slim_int in_len_or_tkid, slim_char *in_val, slim_int in_len)
{
	TTempHTMLAttrItem new_item;
	slim_int index;
	TxxMLInfo *info;
	TToken *attr_info;
	slim_int flag;
	slim_bool use_fs = slim_false;

	if (in_s != slim_nil) {
		attr_info = (TToken *)THTMLAttrBuilder_FindAttrInfoByIDSS(self, SLIM_TKID_xxMLEL_ANON, in_s, in_len_or_tkid);
	} else {
		attr_info = (TToken *)THTMLAttrBuilder_FindAttrInfoByIDID(self, SLIM_TKID_xxMLEL_ANON, in_len_or_tkid);
		if (attr_info == slim_nil) {
			return THTMLAttrBuilder_Items(self);
		}
	}
	if (attr_info == slim_nil || attr_info->fID == SLIM_TKID_HTAT_UNKNOWN) {
		if (in_s != slim_nil)
			use_fs = slim_true;
		flag = SLIM_FLAG_NONE;
	} else {
		if (!THTMLAttrBuilder_SetExistence(self, attr_info->fID))
			return SLIM_E_GENERIC;
		switch (attr_info->fID) {
		case SLIM_TKID_HTAT_id:
			flag = SLIM_MLAT_FLAG_ID;
			break;
		case SLIM_TKID_HTAT_name:
			flag = SLIM_MLAT_FLAG_NAME;
			break;
		case SLIM_TKID_HTAT_class:
			flag = SLIM_MLAT_FLAG_CLASS;
			break;
		case SLIM_TKID_HTAT_style:
			flag = SLIM_MLAT_FLAG_STYLE;
			break;
		case SLIM_TKID_HTAT_lang:
			flag = SLIM_MLAT_FLAG_LANG;
			break;
		case SLIM_TKID_HTAT_title:
			flag = SLIM_MLAT_FLAG_TITLE;
			break;
		default:
			/* Ugh!: xml:id, xml:lang */
			flag = SLIM_FLAG_NONE;
			break;
		}
	}
	if (use_fs) {
		self->fHasFSItem = slim_true;
		if (!TOutlineNameID_FS_Init(&new_item.fNameID, &self->fClass->fSchemaStore->fAnonInfo, in_s, in_len_or_tkid))
			return SLIM_E_NOMEM;
	} else {
		info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_HTML);
		TOutlineNameID_TK_Init(&new_item.fNameID, info, attr_info);
	}
	new_item.fVal.s = in_val;
	new_item.fVal.len = in_len;
	new_item.fFlag = flag;
	index = TSpecFastArray_Append(&self->fAttrList, &new_item);
	if (index < 0) {
		TOutlineNameID_Tidy(&new_item.fNameID);
		return SLIM_E_NOMEM;
	}
	return index;
}

slim_int
THTMLAttrBuilder_FindItemByX(THTMLAttrBuilder *self, slim_char *in_s, slim_int in_len_or_tkid, slim_char **out_s, slim_int *out_len)
{
	TTempHTMLAttrItem *item;
	slim_int i;
	slim_bool found = slim_false;
	if(!in_s && !THTMLAttrBuilder_CheckExistence(self, in_len_or_tkid))
		return -1;
	for(i=0; i<THTMLAttrBuilder_Items(self); i++){
		item = THTMLAttrBuilder_LocateItem(self, i);
		if(TOutlineNameID_MatchByX(&item->fNameID, in_s, in_len_or_tkid, SLIM_xxML_HTML, slim_false)){
			found = slim_true;
			if(out_s) *out_s = item->fVal.s;
			if(out_len) *out_len = item->fVal.len;
		}
		THTMLAttrBuilder_UnlocateItem(self, i);
		if(found)
			return i;
	}
	return -2;
}

slim_int
THTMLAttrBuilder_ReadAttrs(THTMLAttrBuilder *self, THTMLElementInfo *in_elem_info, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	slim_split_ss ss[SLIM_SPLIT_HTMLATTR_SPLITS];
	slim_int index;
	TToken *info;
	THTMLAttrBuilder_Reset(self);

	slim_www_split_html_attr_first(in_s, in_len, ss);
	while (slim_www_split_html_attr_next(ss)){
		info = (TToken *)THTMLAttrBuilder_FindAttrInfoByIDSS(self, in_elem_info->fBase.fID, ss[SLIM_SPLIT_HTMLATTR_NAME].s, ss[SLIM_SPLIT_HTMLATTR_NAME].len);
		if (info == slim_nil) {
			switch (in_elem_info->fBase.fID) {
			case SLIM_TKID_HTEL_embed:
			case SLIM_TKID_HTEL_object:
			case SLIM_TKID_HTEL_applet:
#ifdef SLIM_CONFIG_USE_CANVAS
			case SLIM_TKID_HTEL_canvas:
#endif /* SLIM_CONFIG_USE_CANVAS */
				break;
			default:
				continue;
			}
		}
		if (info != slim_nil && info->fID != SLIM_TKID_HTAT_UNKNOWN) {
			index = THTMLAttrBuilder_AddItemByTKID(self, info->fID, ss[SLIM_SPLIT_HTMLATTR_VALUE].s, ss[SLIM_SPLIT_HTMLATTR_VALUE].len);
		} else {
			index = THTMLAttrBuilder_AddItemBySS(self, ss[SLIM_SPLIT_HTMLATTR_NAME].s, ss[SLIM_SPLIT_HTMLATTR_NAME].len,
							     ss[SLIM_SPLIT_HTMLATTR_VALUE].s, ss[SLIM_SPLIT_HTMLATTR_VALUE].len);
		}
		if(index == SLIM_E_NOMEM)
			return -1;
	}
	return THTMLAttrBuilder_Items(self);
}

slim_int
THTMLAttrBuilder_ReviseAttrs(THTMLAttrBuilder *self, THTMLElementInfo *in_info, slim_pix in_pix)
{
	if(self->fClass->fReviseAttrs)
		return (*self->fClass->fReviseAttrs)(self, in_info, in_pix);
	return THTMLAttrBuilder_Items(self);
}

slim_bool
THTMLAttrBuilder_BuildElementAttr(THTMLAttrBuilder *self, TPageOutline *in_outline,
								  slim_pix *out_pix, slim_int *out_flag)
{
	slim_bool ok;
	slim_int attrs, i, flag;
	TOutlineAttributesWriter writer;
	TTempHTMLAttrItem *attr_item;

	attrs = 0;
	for (i = 0; i < THTMLAttrBuilder_Items(self); i++) {
		attr_item = THTMLAttrBuilder_LocateItem(self, i);
		if (TOutlineNameID_IsAvailable(&attr_item->fNameID))
			attrs++;
		THTMLAttrBuilder_UnlocateItem(self, i);
	}

	if (attrs <= 0) {
		*out_pix = slim_pix_nil;
		*out_flag = SLIM_FLAG_NONE;
		return slim_true;
	}

	if (!TOutlineAttributesWriter_Start(&writer, in_outline))
		return slim_false;

	flag = SLIM_FLAG_NONE;
	for (i = 0; i < THTMLAttrBuilder_Items(self); i++) {
		attr_item = THTMLAttrBuilder_LockItem(self, i);
		if (TOutlineNameID_IsAvailable(&attr_item->fNameID)) {
			ok = TOutlineAttributesWriter_AppendItem(&writer, &attr_item->fNameID,
				attr_item->fVal.s, attr_item->fVal.len, attr_item->fFlag);
			if (!ok) {
				THTMLAttrBuilder_UnlockItem(self, i);
				TOutlineAttributesWriter_End(&writer, slim_nil);
				return slim_false;
			}
			flag |= attr_item->fFlag;
		}
		THTMLAttrBuilder_UnlockItem(self, i);
	}
	TOutlineAttributesWriter_End(&writer, out_pix);
	*out_flag = flag;
	return slim_true;
}

slim_bool
THTMLAttrBuilder_Init(THTMLAttrBuilder *self, THTMLAttrBuilderClass *in_class, TxxMLSchema *in_defaultschema, slim_opaque in_userdata)
{
	self->fClass = in_class;
	self->fUserData = in_userdata;
	self->fDefaultSchema = in_defaultschema;
	self->fHasFSItem = slim_false;
	TVarLenBitFlag_Initialize(&self->fExistFlag, self->fBitField, SLIM_HTMLATTRBUILDER_EXISTFLAGSIZE);
	return TSpecFastArray_Initialize(&self->fAttrList, sizeof(TTempHTMLAttrItem));
}

void
THTMLAttrBuilder_TidyX(THTMLAttrBuilder *self, slim_bool in_reset)
{
	slim_int i;
	TArrayVisit visit;
	TTempHTMLAttrItem *item;

	if(self->fHasFSItem){
		TSpecFastArray_BeginVisit(&self->fAttrList, 0, &visit);
		for(i=0; i < THTMLAttrBuilder_Items(self); i++){
			item = TSpecFastArray_VisitAt(&self->fAttrList, i, &visit);
			if(TOutlineNameID_DoesUseFS(&item->fNameID)){
				TTempHTMLAttrItem_Tidy(item);
			}
		}
		TSpecFastArray_EndVisit(&self->fAttrList, &visit);
	}
	if(in_reset){
		TSpecFastArray_MakeEmpty(&self->fAttrList);
	}else{
		TSpecFastArray_Finalize(&self->fAttrList);
	}
}

void
THTMLAttrBuilder_Reset(THTMLAttrBuilder *self)
{
	THTMLAttrBuilder_TidyX(self, slim_true);
	self->fHasFSItem = slim_false;
	TVarLenBitFlag_Initialize(&self->fExistFlag, self->fBitField, SLIM_HTMLATTRBUILDER_EXISTFLAGSIZE);	
}


void
HTMLAttrBuilder_Initialize(THTMLAttrBuilderClass *in_class, TxxMLSchemaStore *in_store)
{
	in_class->fReviseAttrs = slim_nil;
	in_class->fSchemaStore = in_store;
}

void
HTMLAttrBuilder_Finalize(THTMLAttrBuilderClass *in_class)
{
}

/* function */
static slim_bool
TTextHTMLParser_ReadAttribute(TTextHTMLParser *self, slim_pix in_outline_pix, slim_char *in_attrs_s, slim_int in_attrs_len,
							  slim_int *out_flag)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	TOutlineItem *outline_item;
	THTMLElementInfo *info;
	slim_int attrs, charset, flag;
	slim_pix pix;
	slim_bool ok;
	TxxMLSchema *elem_schema;

	outline_item = TPageOutline_LocateItem(outline, in_outline_pix);
	SLIM_ASSERT(outline_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
	info = TOutlineItem_GetHTMLElementInfo(outline_item);
	TPageOutline_UnlocateItem(outline, in_outline_pix);

	charset = TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE) {
		if (in_attrs_s)
			elem_schema = self->fElementSchema;
		else
			elem_schema = self->fBase.fDefaultSchema; /* Ugh!: assume that implicit open element */
		attrs = THTMLAttrBuilder_ReadAttrsNS(&self->fAttrBuilder, elem_schema, (TxxMLElementInfo*)info,
			in_attrs_s, in_attrs_len, charset, self);
	} else {
		attrs = THTMLAttrBuilder_ReadAttrs(&self->fAttrBuilder, info, in_attrs_s, in_attrs_len, charset);
	}

	if ((TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE)
		&& (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME)) {
		if (info == SLIM_TOKEN_HTEL_a) {
			slim_char *s;
			slim_int len;
			if (THTMLAttrBuilder_FindItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_src, &s, &len) >= 0)
				THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_href, s, len);
		} else if (info == SLIM_TOKEN_HTEL_iframe) {
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_width, SLIM_T("100%"), 4);
			/* Ugh!: the value of frameset rows attr should be used for height attr */
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_height, SLIM_T("50%"), 3);
		} else if (info == SLIM_TOKEN_HTEL_table) {
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_width, SLIM_T("100%"), 4);
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_border, SLIM_T("1"), 1);
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_frame, SLIM_T("void"), 4);
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_rules, SLIM_T("all"), 3);
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_cellspacing, SLIM_T("0"), 1);
		} else if (info == SLIM_TOKEN_HTEL_td
				   && !(TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_BY_IFRAME)) {
			THTMLAttrBuilder_AddItemByTKID(&self->fAttrBuilder, SLIM_TKID_HTAT_style, SLIM_T("background-color: #ccf0ff; border-width: 1; border-color: white;"), 64);
		}
	}

	attrs = THTMLAttrBuilder_ReviseAttrs(&self->fAttrBuilder, info, in_outline_pix);
	if (attrs < 1) {
		*out_flag = SLIM_FLAG_NONE;
		ok = slim_true;
		goto cleanup;
	}

	if (!THTMLAttrBuilder_BuildElementAttr(&self->fAttrBuilder, outline, &pix, &flag)) {
		ok = slim_false;
		goto cleanup;
	}

	outline_item = TPageOutline_LocateItem(outline, in_outline_pix);
	outline_item->uElement.fAttrPix = pix;
	TPageOutline_UnlocateItem(outline, in_outline_pix);
	*out_flag = flag;
	ok = slim_true;
cleanup:
	THTMLAttrBuilder_Reset(&self->fAttrBuilder);
	return ok;
}

static slim_bool
TTextHTMLParser_RegisterScriptListener(TTextHTMLParser *self, slim_pix in_outline_pix)
{
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_INBODY|SLIM_HTML_PARSER_FLAG_FRAME))) {
		return slim_true;
	}
	return slim_www_register_script_listener(self->fBase.fNetDoc, in_outline_pix);
}

static slim_bool TTextHTMLParser_PutTextNode(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset, slim_int in_charset, slim_bool in_all_whites);

slim_bool
TTextHTMLParser_WriteOpenElement(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	slim_int flag;
	slim_pix pix;
	TOutlineItem *item;

	if (in_info != SLIM_TOKEN_HTEL__end_form) {
		if (in_s != slim_nil) {
			pix = TPageOutline_NewHTMLElement(self->fBase.fPageOutline, in_info, slim_pix_nil, in_offset);
		} else {
			pix = TPageOutline_NewHTMLImplicitElement(self->fBase.fPageOutline, in_info, slim_pix_nil, in_offset);
		}
	} else {
		pix = TPageOutline_NewHTMLLeafElement(self->fBase.fPageOutline, in_info, slim_pix_nil, in_offset);
	}
	if (pix == slim_pix_nil)
		return slim_false;
	if ((self->fBase.fNetDoc->fFlag & SLIM_NETDOC_PARTIALPARSE) || (self->fBase.fNetDoc->fFlag & SLIM_NETDOC_SCRIPT_RUNNING)) { /* SLIM_NETDOC_PARTIALPARSE is set in TNetDoc_ReplaceElement */
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		item->uElement.fFlag |= SLIM_OUTLINEITEM_BY_SCRIPT;
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
	}
	TPageOutline_ChainChildLast(self->fBase.fPageOutline, self->fWriterPix, pix);
	if (!TTextHTMLParser_ReadAttribute(self, pix, in_s, in_len, &flag))
		return slim_false;
	if (!TTextHTMLParser_RegisterScriptListener(self, pix)) {
		return slim_false;
	}
	self->fWriterPix = pix;
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL))) {
		switch(in_info->fParserType) {
		case SLIM_HTELEM_PARSER_TITLE:
		case SLIM_HTELEM_PARSER_SCRIPT:
		case SLIM_HTELEM_PARSER_STYLE:
		case SLIM_HTELEM_PARSER_LINK:
		case SLIM_HTELEM_PARSER_META:
		case SLIM_HTELEM_PARSER_DATAISLAND:
			TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
			self->fFlag |= SLIM_HTML_PARSER_FLAG_STOPREADABLE;
			break;
		default:
			TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
			break;
		}
	}
	self->fFlag |= SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	if (flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
		if (!TPageOutline_RegisterGroupedElem(self->fBase.fPageOutline, &self->fBase.fCDATAFormatter, pix, flag))
			return slim_false;
	}
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_ELEM_PARSE, pix);
}

slim_bool
TTextHTMLParser_WriteOpenUnknownElement(TTextHTMLParser *self, slim_char *in_tagname_s, slim_int in_tagname_len, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	TxxMLInfo *mlinfo;
	TOutlineNameID nameid;
	slim_int flag;
	slim_pix pix;
	
	mlinfo = &self->fBase.fClass->fSchemaStore->fAnonInfo;
	if (!TOutlineNameID_FS_Init(&nameid, mlinfo, in_tagname_s, in_tagname_len))
		return slim_false;
	pix = TPageOutline_NewElement(self->fBase.fPageOutline, &nameid, slim_pix_nil, in_offset);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self->fBase.fPageOutline, self->fWriterPix, pix);
	if (!TTextHTMLParser_ReadAttribute(self, pix, in_s, in_len, &flag))
		return slim_false;
	if (!TTextHTMLParser_RegisterScriptListener(self, pix)) {
		return slim_false;
	}
	self->fWriterPix = pix;
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL))) {
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
	}
	self->fFlag |= SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	if (flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
		if (!TPageOutline_RegisterGroupedElem(self->fBase.fPageOutline, &self->fBase.fCDATAFormatter, pix, flag))
			return slim_false;
	}
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_ELEM_PARSE, pix);
}

void
TTextHTMLParser_WriteCloseElement(TTextHTMLParser *self)
{
	self->fWriterPix = TPageOutline_ParentItem(self->fBase.fPageOutline, self->fWriterPix);
	SLIM_ASSERT(self->fWriterPix);
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)))
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, self->fWriterPix, SLIM_UP);
	self->fFlag |= SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE;
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE)
		TTextHTMLParser_RemoveNSMapItem(self, self->fWriterPix);
}

static THTMLElementInfo *
TTextHTMLParser_ElementInfo(TTextHTMLParser *self)
{
	THTMLElementInfo *info;
	TOutlineItem *item;

	item = TPageOutline_LocateItem(self->fBase.fPageOutline, self->fWriterPix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, self->fWriterPix);
	return info;
}

static slim_bool
TTextHTMLParser_WriteText(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset)
{
	slim_pix pix, prev_pix;
	slim_int err;
	TPageOutline *outline = self->fBase.fPageOutline;

	prev_pix = TPageOutline_LastChild(outline, self->fWriterPix);
	if (prev_pix) {
		err = TNetDoc_TryAppendTextData(self->fBase.fNetDoc, prev_pix, in_s, in_len, in_flag);
		if (err != SLIM_E_GENERIC) {
			if (err == SLIM_E_NOMEM)
				return slim_false;
			return slim_true;
		}
	}

	pix = TPageOutline_AppendText(outline, self->fWriterPix, in_s, in_len, in_flag, in_input_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)))
		TPageOutline_SetUnreadable(outline, pix, SLIM_UP);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

static slim_bool
TTextHTMLParser_WriteNBSP(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix pix;

	pix = TPageOutline_AppendNBSPText(self->fBase.fPageOutline, self->fWriterPix, in_s, in_len, in_input_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)))
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

static slim_bool
TTextHTMLParser_WriteSHY(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix pix;

	pix = TPageOutline_AppendSHYText(self->fBase.fPageOutline, self->fWriterPix, in_s, in_len, in_input_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)))
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

static slim_bool
TTextHTMLParser_WriteEmptyElement(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
		return slim_false;
	TTextHTMLParser_WriteCloseElement(self);
	return slim_true;
}

static slim_pix
TTextHTMLParser_WriteEmptyElement2(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	slim_pix pix;

	if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
		return slim_pix_nil;
	pix = self->fWriterPix;
	TTextHTMLParser_WriteCloseElement(self);
	return pix;
}

static slim_bool
TTextHTMLParser_CloseInHEAD(TTextHTMLParser *self, slim_pix in_pix)
{
	TTextHTMLParser_DepthClose(self, 1);
	return slim_true;
}

static slim_bool
TTextHTMLParser_NotifyBeginParse(TTextHTMLParser *self)
{
	if (!TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self))
		|| (TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE)) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME;
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_NotifyFrameIsUsed(TTextHTMLParser *self)
{
	SLIM_ASSERT((self->fFlag & SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME) == SLIM_FLAG_NONE);
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME) == SLIM_FLAG_NONE) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_FRAME;
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_FRAMING;
		if (self->fBase.fNetDoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_SUSPEND_NOTIFYFRAME;
		} else {
			if (!TBrowserPane_NotifyFrameSetState(TTextHTMLParser_BrowserPane(self), slim_true))
				return slim_false;
		}
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_NotifyVisualContentIsAppeared(TTextHTMLParser *self)
{
	SLIM_ASSERT((self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME) == SLIM_FLAG_NONE);
	self->fFlag |= SLIM_HTML_PARSER_FLAG_VISUALCONTENT;
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME) == SLIM_FLAG_NONE) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME;
		if (self->fBase.fNetDoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_SUSPEND_NOTIFYFRAME;
		} else {
			if (!TBrowserPane_NotifyFrameSetState(TTextHTMLParser_BrowserPane(self), slim_false))
				return slim_false;
		}
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_ResumeNotifyFrame(TTextHTMLParser *self)
{
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_SUSPEND_NOTIFYFRAME) {
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME) {
			if (!TBrowserPane_NotifyFrameSetState(TTextHTMLParser_BrowserPane(self), slim_true))
				return slim_false;
		} else {
			SLIM_ASSERT(self->fFlag & SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME);
			if (!TBrowserPane_NotifyFrameSetState(TTextHTMLParser_BrowserPane(self), slim_false))
				return slim_false;
		}
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_SUSPEND_NOTIFYFRAME;
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_NotifyFinishParse(TTextHTMLParser *self)
{
	SLIM_ASSERT(!(self->fBase.fNetDoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE));
	if ((self->fFlag & (SLIM_HTML_PARSER_FLAG_FRAME|SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME)) == SLIM_FLAG_NONE) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME;
		if (!TBrowserPane_NotifyFrameSetState(TTextHTMLParser_BrowserPane(self), slim_false))
			return slim_false;
	}
	return slim_true;
}

slim_int
TTextHTMLParser_FindAncestorX(TTextHTMLParser *self, slim_opaque in_tk_or_flag, THTMLElementInfo **out_info, slim_int in_which)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int depth;
	THTMLElementInfo *info;
	slim_bool found;

	SLIM_PTR_UNINITIALIZE(info);

	pix = self->fWriterPix; SLIM_ASSERT(pix);
	depth = 1;
	while (pix){
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT){
			info = slim_nil;
			depth = 0;
		}else{
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
			info = TOutlineItem_GetHTMLElementInfo(item);
		}
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		pix = TPageOutline_ParentItem(self->fBase.fPageOutline, pix);
		if(!info)
			break;
		if(in_which & SLIM_HTMLPARSER_FINDANC_USE_FLAG){
			found = (info->fFlag & (slim_int)in_tk_or_flag);
		}else{
			found = (info == (THTMLElementInfo *)in_tk_or_flag);
		}
		if(found)
			break;
		if(in_which & SLIM_HTMLPARSER_FINDANC_TABLE_TK){
			found = (info == SLIM_TOKEN_HTEL_table);
		}else if(in_which & SLIM_HTMLPARSER_FINDANC_SELECT_TK){
			found = (info == SLIM_TOKEN_HTEL_select);
		}
		if(found)
			break;
		depth++;
	}
	if (out_info)
		*out_info = info;
	return depth;
}

static slim_int
TTextHTMLParser_ImplicitCloseDepthByA(TTextHTMLParser *self, THTMLElementInfo *in_info, THTMLElementInfo **out_info)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int depth;
	THTMLElementInfo *info;

	SLIM_PTR_UNINITIALIZE(info);

	pix = self->fWriterPix; SLIM_ASSERT(pix);
	depth = 1;
	while (pix){
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT){
			info = slim_nil;
			depth = 0;
		}else{
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
			info = TOutlineItem_GetHTMLElementInfo(item);
		}
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		if(!info || info == in_info)
			break;
		if (info->fFlag & SLIM_HTELEM_PARSER_FORBITCLOSEBYA)
			break;
		pix = TPageOutline_ParentItem(self->fBase.fPageOutline, pix);
		depth++;
	}
	if (out_info)
		*out_info = info;
	return depth;
}

static slim_bool
TTextHTMLParser_OpenDocument(TTextHTMLParser *self)
{
	TContentParserClass *parser_class;
	TString http_header;
	TFixedString content_language;
	slim_offlen valol;

	parser_class = self->fBase.fClass;

	if (!TTextHTMLParser_InitPrefixMapping(self))
		return slim_false;
	if (!TTextHTMLParser_NotifyBeginParse(self))
		return slim_false;

	if (TContent_FindHTTPHeaderByID(self->fBase.fContent, SLIM_TKID_HPHDR_Content_Language_, &valol)) {
		http_header = TContent_HTTPHeader(self->fBase.fContent);
		content_language = FixedString_NewSS(TString_Lock(http_header) + valol.off, valol.len);
		TString_Unlock(http_header);
		if (content_language == slim_nil)
			return slim_false;
		if (self->fBase.fPageOutline->fLanguage)
			TFixedString_Delete(self->fBase.fPageOutline->fLanguage);
		self->fBase.fPageOutline->fLanguage = content_language;
	}

	self->fWriterPix = TPageOutline_OpenDocument(self->fBase.fPageOutline, SLIM_MIME_TEXT_HTML);
	SLIM_ASSERT(!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)));
	TPageOutline_SetUnreadable(self->fBase.fPageOutline, self->fWriterPix, SLIM_UP);
	self->fScriptStatePix = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
	self->fStartedScripts = 0;
#endif

	if (parser_class->fNotifyStartProc)
		(*parser_class->fNotifyStartProc)(&self->fBase);

	if (!TNetDoc_StartMetainfoPool(self->fBase.fNetDoc))
		return slim_false;
	self->fEOLs = 0;
	self->fRewindOffset = -1;
	return slim_true;
}

static slim_bool
TTextHTMLParser_AppendAttribute(TTextHTMLParser *self, slim_pix in_pix,
	slim_char *in_s, slim_int in_len)
{
	slim_pix new_attr_pix, dummy_pix;
	TOutlineItem *item;
	slim_int flag;
	slim_bool ok = slim_true;

	if (in_len < 1)
		return slim_true;
	item = TPageOutline_LockItem(self->fBase.fPageOutline, in_pix);
	dummy_pix = TPageOutline_NewElement(self->fBase.fPageOutline, &item->uElement.fNameID, slim_pix_nil, -1);
	TPageOutline_UnlockItem(self->fBase.fPageOutline, in_pix);
	if (dummy_pix == slim_pix_nil)
		return slim_false;
	if (!TTextHTMLParser_ReadAttribute(self, dummy_pix, in_s, in_len, &flag)) {
		ok = slim_false;
		goto cleanup;
	}
	item = TPageOutline_LocateItem(self->fBase.fPageOutline, dummy_pix);
	new_attr_pix = item->uElement.fAttrPix;
	item->uElement.fAttrPix = slim_pix_nil; /* new_attr_pix is removed by TPageOutline_MergeElementAttribute */
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, dummy_pix);

	if (flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
		ok = TPageOutline_UnregisterGroupedElem(self->fBase.fPageOutline, &self->fBase.fCDATAFormatter, in_pix, flag);
	}
	ok = ok && TPageOutline_MergeElementAttribute(self->fBase.fPageOutline, in_pix, new_attr_pix);
cleanup:
	item = TPageOutline_LockItem(self->fBase.fPageOutline, dummy_pix);
	TOutlineItem_Element_Tidy(&item->uElement, self->fBase.fPageOutline);
	TPageOutline_UnlockItem(self->fBase.fPageOutline, dummy_pix);
	TPageOutline_RemoveItem(self->fBase.fPageOutline, dummy_pix);
	if (ok) {
		if (flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
			ok = TPageOutline_RegisterGroupedElem(self->fBase.fPageOutline, &self->fBase.fCDATAFormatter, in_pix, flag);
		}
		ok = ok && TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_ATTR_MODIFY, in_pix);
	}
	return ok;
}

static slim_bool
TTextHTMLParser_OpenHTML(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	TOutlineItem *item;
	slim_pix pix;

	/* <html> tag is found in document */
	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHTML)) {
		SLIM_ASSERT(!(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY));
		if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_html, in_s, in_len, in_offset))
			return slim_false;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_OPENHTML;
	} else {
		/* the attributes of the tag is appended to the exsiting one if appropriate */
		if (self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY)
			return slim_true;
		pix = TPageOutline_FindHTMLElement(self->fBase.fPageOutline); SLIM_ASSERT(pix);
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo(item) == SLIM_TOKEN_HTEL_html);
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		if (!TTextHTMLParser_AppendAttribute(self, pix, in_s, in_len))
			return slim_false;
		if (!TTextHTMLParser_RegisterScriptListener(self, pix)) {
			return slim_false;
		}
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_OpenHEAD(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	TOutlineItem *item;
	slim_pix pix;

	/* <head> tag is found in document. */
	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHTML)) {
		if (!TTextHTMLParser_OpenHTML(self, slim_nil, 0, in_offset))
			return slim_false;
	}
	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHEAD)) {
		SLIM_ASSERT(!(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY));
		if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_head, in_s, in_len, in_offset))
			return slim_false;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_OPENHEAD;
	} else {
		/* the attributes of the tag is appended to the exsiting one if appropriate */
		if (self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY)
			return slim_true;
		pix = TPageOutline_FindHTMLHeadElement(self->fBase.fPageOutline); SLIM_ASSERT(pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if (pix) {
#endif
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo(item) == SLIM_TOKEN_HTEL_head);
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		if (!TTextHTMLParser_AppendAttribute(self, pix, in_s, in_len))
			return slim_false;
		if (!TTextHTMLParser_RegisterScriptListener(self, pix)) {
			return slim_false;
		}
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		}
#endif
	}
	return slim_true;
}

slim_bool
TTextHTMLParser_OpenBODY(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_offset)
{
	THTMLElementInfo *info;
	slim_int depth;
	slim_pix pix;

	SLIM_ASSERT(!(self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL));

	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHEAD)) {
		if (!TTextHTMLParser_OpenHEAD(self, slim_nil, 0, in_offset))
			return slim_false;
	}
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY){
		/* <body> tag is found in document */
		/* the attributes of the tag is appended to the exsiting one if appropriate */
		pix = TPageOutline_FindHTMLBodyElement(self->fBase.fPageOutline); SLIM_ASSERT(pix);
#ifdef SLIM_CONFIG_DEBUG
		{
			TOutlineItem *item;
			item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
			SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo(item) == SLIM_TOKEN_HTEL_body);
			TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		}
#endif
		if (!TTextHTMLParser_AppendAttribute(self, pix, in_s, in_len))
			return slim_false;
		if (!TTextHTMLParser_RegisterScriptListener(self, pix)) {
			return slim_false;
		}
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_HTMLBODYREPLACED;
		return slim_true;
	}else{
		/* possibly implicit <body> tag; refer the code of callers */
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INBODY;
		depth = TTextHTMLParser_FindAncestorOrTable(self, SLIM_TOKEN_HTEL_head, &info);
		if (info == SLIM_TOKEN_HTEL_head)
			TTextHTMLParser_DepthClose(self, depth);
		return TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_body, in_s, in_len, in_offset);
	}
}

static slim_bool
TTextHTMLParser_OpenTopFRAMESET(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset, slim_int in_charset)
{
	TPageOutline *outline;
	TxxMLInfo *info;
	slim_int flag;
	slim_pix pix;
	TOutlineItem *item;

	if (!TTextHTMLParser_NotifyFrameIsUsed(self))
		return slim_false;
	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHEAD)) {
		if (!TTextHTMLParser_OpenHEAD(self, slim_nil, 0, in_input_offset))
			return slim_false;
	}
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY) {
		/* if <body> is implicitly opened but there is no visual contents,
		   then <body> is replaced with <frameset> */
		outline = self->fBase.fPageOutline;
		SLIM_ASSERT(!(outline->fFlag & SLIM_OUTLINE_DOCTREEREADY));
		pix = TPageOutline_FindHTMLBodyElement(self->fBase.fPageOutline); SLIM_ASSERT(pix);
		item = TPageOutline_LocateItem(outline, pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo(item) == SLIM_TOKEN_HTEL_body);
		TOutlineNameID_Tidy(&item->uElement.fNameID);
		info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
		TOutlineNameID_TK_Init(&item->uElement.fNameID, info, (TToken *)SLIM_TOKEN_HTEL_frameset);
		TPageOutline_UnlocateItem(outline, pix);
		if (!TTextHTMLParser_ReadAttribute(self, pix, in_s, in_len, &flag))
			return slim_false;
		if (!TTextHTMLParser_RegisterScriptListener(self, pix)) {
			return slim_false;
		}
		return slim_true;
	} else {
		TTextHTMLParser_WriteCloseElement(self);	/* close HEAD element */
		TTextHTMLParser_SetDocTreeReady(self);
		return TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_frameset, in_s, in_len, in_input_offset);
	}
}

static slim_bool
TTextHTMLParser_OpenLINK(TTextHTMLParser *self, slim_pix in_pix, slim_int in_charset)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	TBrowserPane *pane;
	TPageDepot *depot;
	THTMLBox_LinkElement *box;
	TOutlineItem_Element *item;
	TOutlineAttributesReader reader;
	TURLString url = slim_nil, referer;
	TFixedString title = slim_nil;
	TContentRequest req;
	slim_bool css = slim_true, stylesheet = slim_false;
	slim_bool alternate = slim_false;
	slim_int err = SLIM_E_OK, media_types, mimetype, flag, alt_media, charset;
	slim_split_ss ss[2];
	slim_pix attr_pix, page_style_pix = slim_pix_nil;
	TCharSetInfo *charset_info;

	pane = TTextHTMLParser_BrowserPane(self);
	depot = TTextHTMLParser_PageDepot(self);
	media_types = depot->fClass->fDefaultMediaType;
	mimetype = SLIM_MIME_UNKNOWN;
	item = TPageOutline_LocateItem(outline, in_pix);
	attr_pix = item->fAttrPix;
	charset = SLIM_CHARSET_UNCERTAIN;
	TPageOutline_UnlocateItem(outline, in_pix);
	TOutlineAttributesReader_Start(&reader, outline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)) {
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID) {
		case SLIM_TKID_HTAT_href:
			SLIM_ASSERT(url == slim_nil);
			err = slim_www_make_html_url(TNetDoc_BaseURL(self->fBase.fNetDoc),
				reader.fValue.s, reader.fValue.len, in_charset,
				self->fBase.fClass->fURLSchemeInfoClass, pane, &url, slim_nil);
			break;
		case SLIM_TKID_HTAT_rel:
			ss[0] = reader.fValue;
			while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
				if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("stylesheet"), 10))
					stylesheet = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("alternate"), 9))
					alternate = slim_true;
			}
			break;
		case SLIM_TKID_HTAT_media:
			if (reader.fValue.len > 0)
				media_types = slim_www_read_html_media(depot,reader.fValue.s, reader.fValue.len);
			break;
		case SLIM_TKID_HTAT_type:
			if (MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fMIMEInfoClass,
				reader.fValue.s, reader.fValue.len, &mimetype, slim_nil)) {
				css = (mimetype == SLIM_MIME_TEXT_CSS);
			}
			break;
		case SLIM_TKID_HTAT_title:
			SLIM_ASSERT(title == slim_nil);
			title = FixedString_NewSS(reader.fValue.s, reader.fValue.len);
			if (title == slim_nil)
				err = SLIM_E_NOMEM;
			break;
		case SLIM_TKID_HTAT_charset:
			charset_info = CharSetInfo_Find(reader.fValue.s, reader.fValue.len);
			if (charset_info != slim_nil) {
				charset = TCharSetInfo_InfoToID(charset_info);
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-16"), 6)) {
				charset = SLIM_CHARSET_UTF_16BE;
#if 0 /* TODO: UTF-32 */
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32"), 6) ||
					   slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32BE"), 8) ||
					   slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32LE"), 8)) {
				charset = SLIM_CHARSET_UNKNOWN;
#endif
			} else {
				charset = SLIM_CHARSET_UNKNOWN;
			}
			break;
		default:
			break;
		}
		if (err == SLIM_E_NOMEM)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	/* ignore href attribute of LINK tag, when SLIM_E_INVAL */
	if (url && err != SLIM_E_NOMEM) {
		if (stylesheet && css) {
			flag = SLIM_PAGESTYLE_SRC_LINKED;
			if (alternate)
				flag |= SLIM_PAGESTYLE_FLAG_ALTERNATE;
			if (self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY)
				flag |= SLIM_PAGESTYLE_FLAG_INBODY;
			if (charset == SLIM_CHARSET_UNCERTAIN) {
				charset = TPageOutline_OriginalCharSet(outline);
			}
			err = TPageDepot_RequestLinkedStyle(depot,
				in_pix, url, media_types, title, flag, charset, &page_style_pix);
		} else if (alternate && !stylesheet && !css &&
			MIMEInfo_IDIsHTML(self->fBase.fClass->fMIMEInfoClass, mimetype)) {
			/* Mobile Link Discovery */
			alt_media = TBrowserPane_AltLinkMedia(pane);
			referer = TBrowserPane_URL(pane);
			if (alt_media != SLIM_CSS_MT_ALL && (media_types & alt_media) &&
				!URLSchemeInfo_CompareURL(self->fBase.fClass->fURLSchemeInfoClass,
					url, referer, SLIM_URLSS_CMP_NOFRAGMENT)) {
				charset = TPageOutline_OriginalCharSet(outline);
				if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
					charset = SLIM_CHARSET_UTF_8;
				}
				err = TContentRequest_I18NInitializeUS(&req, &pane->fClass->fBrowser->fContentClass,
					SLIM_CONTENT_BY_ALTLINK|SLIM_CONTENT_CUR_HISTORY_INHIBIT,
					SLIM_CONTENT_METHOD_GET, referer, url, charset, pane->fContent);
				if (err == SLIM_E_OK) {
					if (!TBrowserPane_SetLocation(pane, pane, &req)) {
						err = SLIM_E_NOMEM;
					}
					TContentRequest_Finalize(&req);
				} else if (err != SLIM_E_NOMEM) {
					err = SLIM_E_OK;
				}
			} else {
				err = SLIM_E_OK;
			}
		} else {
			err = SLIM_E_OK;
		}
		if (err != SLIM_E_NOMEM) {
			box = TPageOutline_LocateItem(outline, in_pix);
			if (box->fPageStyle != slim_pix_nil) {
				TPageDepot_DeletePageStyle(depot, box->fPageStyle);
			}
			box->fPageStyle = page_style_pix;
			TPageOutline_UnlocateItem(outline, in_pix);
			if ((self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL) && (page_style_pix != slim_pix_nil))
				TPageDepot_UnchainPageStyle(depot, page_style_pix);
		}
	}
	if (url)
		TURLString_Delete(url);
	if (title)
		TFixedString_Delete(title);
	return (err != SLIM_E_NOMEM);
}

static slim_bool
TTextHTMLParser_OpenMETA(TTextHTMLParser *self, slim_pix in_pix, slim_int in_charset)
{
	slim_pix attr_pix;
	TOutlineAttributesReader reader;
	slim_bool has_equiv_content_type, has_equiv_content_lang;
	slim_int err, charset;
	TOutlineItem_Element *item;
	TI18NConvParam *convparam;
	TFixedString content_value;
	slim_char *s;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	if (self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY)
		return slim_true;
	convparam = TContentDeterminer_I18NConvParam(&self->fBase.fContentDeterminer);
	if(convparam->fRequestedCharSet >= 0 || convparam->fAutoDetectLangSet >= 0)
		return slim_true;

	item = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);
	TOutlineAttributesReader_Start( &reader,self->fBase.fPageOutline, attr_pix);
	err = SLIM_E_OK;
	has_equiv_content_type = has_equiv_content_lang = slim_false;
	content_value = slim_nil;
	charset = SLIM_CHARSET_UNKNOWN;
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)){
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID){
		case SLIM_TKID_HTAT_http_equiv:
			if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("content-type"), 12)) {
				has_equiv_content_type = slim_true;
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("content-language"), 16)) {
				has_equiv_content_lang = slim_true;
			}
			break;
		case SLIM_TKID_HTAT_content:
			SLIM_ASSERT(content_value == slim_nil);
			content_value = FixedString_NewSS(reader.fValue.s, reader.fValue.len);
			if (content_value == slim_nil)
				err = SLIM_E_NOMEM;
			break;
		}
		if (err != SLIM_E_OK)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	if (err != SLIM_E_OK)
		return slim_false;
	if (content_value == slim_nil)
		return slim_true;	/* no content attribute */
	if (has_equiv_content_type) {
		s = TFixedString_Locate(content_value);
		MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fMIMEInfoClass, s, TFixedString_Length(content_value), slim_nil, &charset);
		TFixedString_Unlocate(content_value);
		if (charset != SLIM_CHARSET_UNKNOWN && !(self->fFlag & SLIM_HTML_PARSER_FLAG_CHSETREADY)) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_CHSETREADY;
			if(TContentParser_SetDetectedCharSet(&self->fBase, charset)){
				self->fFlag |= SLIM_HTML_PARSER_FLAG_NOTIFYCHSET | SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
				self->fBase.fNetDoc->fFlag |= SLIM_NETDOC_REWIND;
			}
		}
	} else if (has_equiv_content_lang) {
		if (self->fBase.fPageOutline->fLanguage)
			TFixedString_Delete(self->fBase.fPageOutline->fLanguage);
		/* move */
		self->fBase.fPageOutline->fLanguage = content_value;
		content_value = slim_nil;
	}
	if (content_value != slim_nil)
		TFixedString_Delete(content_value);
	return slim_true;
}

static slim_bool
TTextHTMLParser_OpenBASE(TTextHTMLParser *self, slim_pix in_pix)
{
	slim_pix attr_pix;
	TOutlineAttributesReader reader;
	TNetDoc *netdoc;
	slim_int err, chset;
	TURLString url;
	slim_char *cdata;
	TFixedString target;
	TBrowserPane *pane = TTextHTMLParser_BrowserPane(self);
	TOutlineItem_Element *item;

	netdoc = self->fBase.fNetDoc;
	chset = TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter);

	item = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);
	TOutlineAttributesReader_Start( &reader,self->fBase.fPageOutline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)){
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID){
		case SLIM_TKID_HTAT_href:
			if(self->fFlag & SLIM_HTML_PARSER_FLAG_BASEURLREADY)
				break;
			err = slim_www_make_html_url(netdoc->fBaseURL, reader.fValue.s, reader.fValue.len, chset, self->fBase.fClass->fURLSchemeInfoClass, pane, &url, slim_nil);
			if (err == SLIM_E_NOMEM)
				goto error_exit;
			if (err != SLIM_E_OK)
				break;	/* ignore href attribute of BASE tag, when SLIM_E_INVAL */
			TNetDoc_SetBaseURL(netdoc, url);
			self->fFlag |= SLIM_HTML_PARSER_FLAG_BASEURLREADY;
			break;
		case SLIM_TKID_HTAT_target:
			cdata = slim_www_make_html_cdata_memory(reader.fValue.s, reader.fValue.len, pane, chset, chset, SLIM_CDATAFMT_CASE_ID);
			if (cdata == slim_nil)
				goto error_exit;
			target = FixedString_NewCS(cdata);
			slim_memory_free(cdata);
			if (target == slim_nil)
				goto error_exit;
			if (netdoc->fBaseTarget)
				TFixedString_Delete(netdoc->fBaseTarget);
			netdoc->fBaseTarget = target;
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);
	return slim_true;
error_exit:
	TOutlineAttributesReader_End(&reader);
	return slim_false;
}

static slim_int
TextHTMLParser_CountEol(slim_char *in_start, slim_char *in_end)
{
#ifndef SLIM_CONFIG_DISABLE_COUNT_SCRIPT_EOL
	slim_int eol;
	slim_char *s, *e;

	eol = 0;
	s = in_start;
	e = in_end - 1;
	while(s < e) {
		if (slim_iseol(*s)) {
			eol++;
			if (*s == 0x0d && *(s + 1) == 0x0a)
				s++;
		}
		s++;
	}
	if (s < in_end && slim_iseol(*s))
		eol++;
	return eol;
#else
	return 0;
#endif
}

slim_int
TTextHTMLParser_CalcLine(TTextHTMLParser *self)
{
	TxxToken *token;
	slim_int eol;

	eol = self->fEOLs;
	if (self->fBase.fExternalParsingContents == 0) {
		token = TTokenizer_CurrentToken((TTokenizer *)&self->fTokenizer); /* Ugh!: not always reliable */
		if (self->fBase.fInternalString < token->fWhole.s) {
			eol += TextHTMLParser_CountEol(self->fBase.fInternalString, token->fWhole.s);
		}
	}
	return eol + 1;
}

static slim_bool
TextHTMLParser_CheckPostSetLocationProc(TBrowserCommand *self, slim_opaque in_pane)
{
	slim_bool match;
	TBrowserPane *pane;
	THistoryRequestInfo *info_list;
	slim_int i;

	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		if (self->u.SetLocation.fBrowserPane == (TBrowserPane*)in_pane &&
			self->u.SetLocation.fInvokerInfo.fInvoker == SLIM_INVOKER_SCRIPT_ELEMENT) {
			return slim_true;
		}
		return slim_false;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		pane = (TBrowserPane*)in_pane;
		if (self->u.HistoryBackForw.fInvokerInfo.fInvoker != SLIM_INVOKER_SCRIPT_ELEMENT ||
			self->u.HistoryBackForw.fReqInfoList == slim_nil) {
			return slim_false;
		}
		match = slim_false;
		info_list = slim_handle_locate(self->u.HistoryBackForw.fReqInfoList);
		for (i = 0; i < self->u.HistoryBackForw.fRequests; ++i) {
			if (info_list[i].fPane == pane) {
				match = slim_true;
				break;
			}
		}
		slim_handle_unlocate(self->u.HistoryBackForw.fReqInfoList);
		return match;
	default:
		return slim_false;
	}
}

static slim_bool
TTextHTMLParser_CheckPostSetLocation(TTextHTMLParser *self)
{
	TBrowserPane *pane = TTextHTMLParser_BrowserPane(self);
	TBrowser *browser = TBrowserPane_Browser(pane);
	TBRCmdMatchParam param;

	if (pane->fNextContent && pane->fNextContentInvokerInfo.fInvoker == SLIM_INVOKER_SCRIPT_ELEMENT) {
		return slim_true;
	}
	TBRCmdMatchParam_InitCallback(&param, TextHTMLParser_CheckPostSetLocationProc, (slim_opaque)pane);
	if (TBrowserCommandQueue_Find(&browser->fCommandQueue, &param) != slim_pix_nil) {
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TTextHTMLParser_OpenSCRIPT(TTextHTMLParser *self, slim_pix in_pix)
{
	slim_pix attr_pix, inclusion_pix;
	TOutlineAttributesReader reader;
	slim_int err, chset, script_charset, open_script_line;
	TURLString url;
	TBrowserPane *pane = TTextHTMLParser_BrowserPane(self);
	THTMLBox_ScriptElement *box;
	TPageDepot *depot = TTextHTMLParser_PageDepot(self);
	slim_pix page_script_pix;
	TCharSetInfo *charset_info;

	page_script_pix = TPageDepot_NewPageScript(depot, in_pix);
	if (page_script_pix == slim_pix_nil) {
		return slim_false;
	}
	box = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
	box->fPageScript = page_script_pix;
	box->fScriptFlag |= SLIM_HTMLBOX_SCRIPT_FLAG_EXECUTED;
	attr_pix = box->fBase.fAttrPix;
	TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	if (self->fBase.fNetDoc->fScriptDepth >= SLIM_NETDOC_MAX_SCRIPT)
		return slim_true;
	if (!TPageOutline_CheckHTMLScriptType(self->fBase.fPageOutline, in_pix))
		return slim_true;
	if (TPageDepot_CheckInhibitScript(depot))
		return slim_true;

	chset = TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter);
	script_charset = SLIM_CHARSET_UNCERTAIN;
	TOutlineAttributesReader_Start( &reader,self->fBase.fPageOutline, attr_pix);
	url = slim_nil;
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)){
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID){
		case SLIM_TKID_HTAT_src:
			/* IE6 and NN7 ignore src = "" */
			if (reader.fValue.len <= 0)
				break;
			err = slim_www_make_html_url(self->fBase.fNetDoc->fBaseURL, reader.fValue.s, reader.fValue.len, chset, self->fBase.fClass->fURLSchemeInfoClass, pane, &url, slim_nil);
			if (err == SLIM_E_NOMEM)
				goto error_exit;
			/* ignore src attribute of SCRIPT tag, when SLIM_E_INVAL */
			break;
		case SLIM_TKID_HTAT_charset:
			charset_info = CharSetInfo_Find(reader.fValue.s, reader.fValue.len);
			if (charset_info != slim_nil) {
				script_charset = TCharSetInfo_InfoToID(charset_info);
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-16"), 6)) {
				script_charset = SLIM_CHARSET_UTF_16BE;
#if 0 /* TODO: UTF-32 */
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32"), 6) ||
					   slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32BE"), 8) ||
					   slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32LE"), 8)) {
				script_charset = SLIM_CHARSET_UNKNOWN;
#endif
			} else {
				script_charset = SLIM_CHARSET_UNKNOWN;
			}
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);
	if (url == slim_nil) {
		open_script_line = TTextHTMLParser_CalcLine(self);
		TPageDepot_SetPageScriptLineNumber(depot, page_script_pix, open_script_line);
		TPageDepot_SetPageScriptContent(depot, page_script_pix, SLIM_PAGESCRIPT_FLAG_EMBEDDED, slim_pix_nil);
		box = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
		if ((self->fFlag & SLIM_HTML_PARSER_FLAG_ENABLE_SPECULATIVE_PARSE) &&
			(box->fBase.fInputOffset >= 0)) {
			box->fScriptFlag |= SLIM_HTMLBOX_SCRIPT_FLAG_DELAYEDSTART;
		} else {
			SLIM_ASSERT(!(self->fBase.fNetDoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE));
		}
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);
		#ifdef SLIM_CONFIG_LOOM_DEBUG

		if(depot->fClass->fAddFile)
			depot->fClass->fAddFile(depot->fClass->fAddFileArg,depot,page_script_pix,SLIM_PAGESCRIPT_FLAG_EMBEDDED,self->fBase.fNetDoc->fBaseURL);
		#endif
		return slim_true;
	}

	err = TPageDepot_RequestIncludeScript(depot, url,  &inclusion_pix);
	#ifdef SLIM_CONFIG_LOOM_DEBUG
	if(depot->fClass->fAddFile)
		depot->fClass->fAddFile(depot->fClass->fAddFileArg,depot,page_script_pix,SLIM_PAGESCRIPT_FLAG_EXTERNAL,url);
	#endif
	TURLString_Delete(url);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	else if (err == SLIM_E_OK) {
		TPageDepot_SetPageScriptContent(depot, page_script_pix, SLIM_PAGESCRIPT_FLAG_EXTERNAL, inclusion_pix);
		TPageDepot_SetPageScriptCharset(depot, page_script_pix, script_charset);
		box = TPageOutline_LocateItem(self->fBase.fPageOutline, in_pix);
		if ((self->fFlag & SLIM_HTML_PARSER_FLAG_ENABLE_SPECULATIVE_PARSE) &&
			(box->fBase.fInputOffset >= 0)) {
			box->fScriptFlag |= SLIM_HTMLBOX_SCRIPT_FLAG_DELAYEDSTART;
		} else {
			SLIM_ASSERT(!(self->fBase.fNetDoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE));
		}
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, in_pix);
	}
	return slim_true;
error_exit:
	TOutlineAttributesReader_End(&reader);
	return slim_false;
}

static slim_bool
TTextHTMLParser_OpenFramesetThumbnail(TTextHTMLParser *self, THTMLElementInfo *in_info,
	slim_char *in_s, slim_int in_len, slim_int in_offset, slim_int in_charset)
{
	slim_split_ss ss[SLIM_SPLIT_HTMLATTR_SPLITS];
	THTMLAttrInfo *attr_info;
	slim_char *s;
	slim_int current_col, cols, len, depth;
	slim_pix pix, attr_pix;
	TOutlineAttributesReader reader;
	TOutlineItem_Element *item;
	TOutlineNameID *id;
	slim_bool found;

	depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_table, slim_nil);
	/* Ugh!: */
	if (depth > 0) {
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)
			TTextHTMLParser_WriteCloseElement(self);
		current_col = 1;
		pix = TPageOutline_FirstChild(self->fBase.fPageOutline, self->fWriterPix);
		while(pix) {
			current_col++;
			pix = TPageOutline_NextItem(self->fBase.fPageOutline, pix);
		}
		depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_table, slim_nil);
		SLIM_ASSERT(depth > 0);
		pix = self->fWriterPix;
		while(--depth > 0)
			pix = TPageOutline_ParentItem(self->fBase.fPageOutline, pix);
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		attr_pix = item->fAttrPix;
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		cols = 1;
		TOutlineAttributesReader_Start(&reader, self->fBase.fPageOutline, attr_pix);
		while (TOutlineAttributesReader_Next(&reader, &id, &s, &len)){
			switch (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
			case SLIM_TKID_HTAT_cols:
				cols = slim_www_parse_html_rows_cols(s, len, slim_nil, slim_nil);
				break;
			}
		}
		TOutlineAttributesReader_End(&reader);
		if (current_col > cols
			|| !(TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ISOMORPHIC)) {
			TTextHTMLParser_WriteCloseElement(self);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tr, slim_nil, 0, in_offset))
				return slim_false;
		}
		if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_td, slim_nil, 0, in_offset))
			return slim_false;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INTABLECELL;
	}

	if (in_info == SLIM_TOKEN_HTEL_frameset) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_FRAME;
		if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_table, in_s, in_len, in_offset))
			return slim_false;
		if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tbody, slim_nil, 0, in_offset))
			return slim_false;
		if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tr, slim_nil, 0, in_offset))
			return slim_false;
		self->fTableNests++;
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_OPENOMITWHITES;
	} else {
		if (TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_BY_IFRAME) {
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_iframe, in_s, in_len, in_offset))
				return slim_false;
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_FRAME;
		} else {
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_a, in_s, in_len, in_offset))
				return slim_false;
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_FRAME;
			found = slim_false;
			slim_www_split_html_attr_first(in_s, in_len, ss);
			while (slim_www_split_html_attr_next(ss)){
				attr_info = (THTMLAttrInfo *)TTextHTMLParser_FindAttrInfoByIDSS(self, in_info->fBase.fID, ss[SLIM_SPLIT_HTMLATTR_NAME].s, ss[SLIM_SPLIT_HTMLATTR_NAME].len);
				if(attr_info && attr_info == SLIM_TOKEN_HTAT_name && ss[SLIM_SPLIT_HTMLATTR_VALUE].len > 0) {
					if(!TTextHTMLParser_PutTextNode(self, ss[SLIM_SPLIT_HTMLATTR_VALUE].s, ss[SLIM_SPLIT_HTMLATTR_VALUE].len, in_offset, in_charset, slim_false))
						return slim_false;
					found = slim_true;
				}
			}
			if (!found) {
				slim_www_split_html_attr_first(in_s, in_len, ss);
				while (slim_www_split_html_attr_next(ss)){
					attr_info = (THTMLAttrInfo *)TTextHTMLParser_FindAttrInfoByIDSS(self, in_info->fBase.fID, ss[SLIM_SPLIT_HTMLATTR_NAME].s, ss[SLIM_SPLIT_HTMLATTR_NAME].len);
					if(attr_info && attr_info == SLIM_TOKEN_HTAT_src && ss[SLIM_SPLIT_HTMLATTR_VALUE].len > 0) {
						if(!TTextHTMLParser_PutTextNode(self, ss[SLIM_SPLIT_HTMLATTR_VALUE].s, ss[SLIM_SPLIT_HTMLATTR_VALUE].len, in_offset, in_charset, slim_false))
							return slim_false;
					}
				}
			}
		}
		TTextHTMLParser_WriteCloseElement(self);
		TTextHTMLParser_WriteCloseElement(self);
		self->fFlag |= SLIM_HTML_PARSER_FLAG_FRAME;
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_CLOSEOMITWHITES;
	}
	return slim_true;
}

slim_bool
TTextHTMLParser_DoOpenElement(TTextHTMLParser *self, THTMLElementInfo *in_info, TxxMLToken *in_token, slim_char *in_s, slim_int in_len,
							  slim_int in_offset, slim_int in_charset)
{
	slim_int depth, err;
	THTMLElementInfo *info;
	slim_pix pix;


	if (in_info == slim_nil)
		return slim_true;	/* unknown element: ignore it */

	/* CAUTION: If any modification related to img element, they should be applied to image element.  */

	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_INBODY|SLIM_HTML_PARSER_FLAG_FRAME))) {
		/* check implicit html opener */
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHTML) && !(in_info->fFlag & SLIM_HTELEM_PARSER_NOIMPLYHTML)) {
			if (!TTextHTMLParser_OpenHTML(self, slim_nil, 0, in_offset))
				return slim_false;
		}
		/* check implicit head opener */
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENHEAD) && !(in_info->fFlag & SLIM_HTELEM_PARSER_NOIMPLYHEAD)) {
			if (!TTextHTMLParser_OpenHEAD(self, slim_nil, 0, in_offset))
				return slim_false;
		}
		/* check implicit body opener */
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY) && !(in_info->fFlag & SLIM_HTELEM_PARSER_NOIMPLYBODY))
			if (!TTextHTMLParser_OpenBODY(self, slim_nil, 0, in_offset))
				return slim_false;
	} else {
		/* when framset is opened, no-freme-related elements are ignored */
		if ((self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME) && !(in_info->fFlag & SLIM_HTELEM_PARSER_FRAMER))
			return slim_true;
	}

	/* when in a table, but not in a cell, insert caption element */
	if ((TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE)
		&& (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME)) {
	} else if (self->fTableNests > 0 && !(self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)
			&& (!(in_info->fFlag & SLIM_HTELEM_PARSER_TABULAR) || in_info == SLIM_TOKEN_HTEL_script)){
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self,
				SLIM_HTELEM_PARSER_TABLE1STLEVEL|SLIM_HTELEM_PARSER_TABLEROW, &info);
		SLIM_ASSERT(info);
		if (info == SLIM_TOKEN_HTEL_tr){
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL__x_td, slim_nil, 0, in_offset))
				return slim_false;
		}else if (info->fFlag & SLIM_HTELEM_PARSER_TRGROUP) { /* <tbody> or <thead> or <tfoot> */
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL__x_tr, slim_nil, 0, in_offset))
				return slim_false;
		}else{
			if (info != SLIM_TOKEN_HTEL_table)
				TTextHTMLParser_DepthClose(self, depth);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL__x_caption, slim_nil, 0, in_offset))
				return slim_false;
		}
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INTABLECELL;
	}

	/* resolve nesting restrictions */
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT) && !(in_info->fFlag & SLIM_HTELEM_PARSER_SELECTER)){
		if(!(in_info == SLIM_TOKEN_HTEL_table || (self->fTableNests > 0 && (in_info->fFlag & SLIM_HTELEM_PARSER_TABULAR))))
			return slim_true;
	}
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_INIFRAME) && in_info != SLIM_TOKEN_HTEL_iframe)
		return slim_true;

	/* check if the element is visual */
	if (in_info->fFlag & SLIM_HTELEM_PARSER_VISUAL){
		if (!TTextHTMLParser_NotifyVisualContentIsAppeared(self))
			return slim_false;
		TTextHTMLParser_SetDocTreeReady(self);
	}

	/* determine a element that should be closed when a certain element is opened */
	if ((in_info->fFlag & SLIM_HTELEM_PARSER_PCLOSER) ||
		(in_info == SLIM_TOKEN_HTEL_table && !TTextHTMLParser_QuirksMode(self))){
		info = TTextHTMLParser_ElementInfo(self);
		if (info == SLIM_TOKEN_HTEL_p) {
			TTextHTMLParser_CloseElement(self, info, self->fWriterPix);
			TTextHTMLParser_WriteCloseElement(self);
		}
	}

	switch (in_info->fParserType){
	case SLIM_HTELEM_PARSER_IGNORE:
		return slim_true;
	case SLIM_HTELEM_PARSER_EMPTY:
		if (!TTextHTMLParser_WriteEmptyElement(self,
			(in_info == SLIM_TOKEN_HTEL_image) ? SLIM_TOKEN_HTEL_img : in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_INLINE:
	case SLIM_HTELEM_PARSER_BLOCK:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		if (in_info == SLIM_TOKEN_HTEL_q) {
			/* this is phony implementation of <q> */
			if(!TTextHTMLParser_PutTextNode(self, SLIM_T("\""), 1, in_offset, in_charset, slim_false))
				return slim_false;
		}
		break;
	case SLIM_HTELEM_PARSER_HTML:
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
			break;
		return TTextHTMLParser_OpenHTML(self, in_s, in_len, in_offset);
	case SLIM_HTELEM_PARSER_HEAD:
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
			break;
		return TTextHTMLParser_OpenHEAD(self, in_s, in_len, in_offset);
	case SLIM_HTELEM_PARSER_BASE:
		pix = TTextHTMLParser_WriteEmptyElement2(self, in_info, in_s, in_len, in_offset);
		if (pix == slim_pix_nil)
			return slim_false;
		return TTextHTMLParser_OpenBASE(self, pix);
	case SLIM_HTELEM_PARSER_BODY:
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
			break;
		if (!TTextHTMLParser_OpenBODY(self, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_TITLE:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_CDATA);
		self->fModeTerminator = in_info->fBase.fID;
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML)) {
			self->fRewindOffset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s + in_token->fBase.fWhole.len);
		}
		self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		break;
	case SLIM_HTELEM_PARSER_SCRIPT:
#ifdef SLIM_CONFIG_DOM
		err = TPageDepot_QueryStartScript(TTextHTMLParser_PageDepot(self));
		if (err == SLIM_E_WOULDBLOCK) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
			return slim_true;
		} else if (err == SLIM_E_NOMEM)
			return slim_false;
#endif
		if (self->fBase.fExternalParsingContents == 0) {
			if (TTextHTMLParser_CheckPostSetLocation(self)) {
				self->fFlag |= SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
				return slim_true;
			}
		}
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		if (!TTextHTMLParser_OpenSCRIPT(self, self->fWriterPix))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
		self->fModeTerminator = in_info->fBase.fID;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		break;
	case SLIM_HTELEM_PARSER_STYLE:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
		self->fModeTerminator = in_info->fBase.fID;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		break;
	case SLIM_HTELEM_PARSER_LINK:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		pix = self->fWriterPix;
		if (!TTextHTMLParser_CloseInHEAD(self, pix))
			return slim_false;
		if (!TTextHTMLParser_OpenLINK(self, pix, in_charset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_META:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		pix = self->fWriterPix;
		if (!TTextHTMLParser_CloseInHEAD(self, pix))
			return slim_false;
		if (!TTextHTMLParser_OpenMETA(self, pix, in_charset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_A:
		/* open <a> closes the existing open <a> */
		depth = TTextHTMLParser_ImplicitCloseDepthByA(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_TABLE:
		if(self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT){
			depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_select, &info);
			if(info == SLIM_TOKEN_HTEL_select)
				TTextHTMLParser_DepthClose(self, depth);
		}
		/* when in a table, but not in a cell, closes the table */
		if (self->fTableNests > 0){
			if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)){
				depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_table, &info); SLIM_ASSERT(depth > 0);
				TTextHTMLParser_DepthClose(self, depth);
			}else{
				depth = TTextHTMLParser_FindFlagAncestorOrTable(self,
						SLIM_HTELEM_PARSER_TABLE1STLEVEL|SLIM_HTELEM_PARSER_TABLEROW|SLIM_HTELEM_PARSER_TABLECELL, &info);
				if (info == SLIM_TOKEN_HTEL__x_caption || info == SLIM_TOKEN_HTEL__x_tr || info == SLIM_TOKEN_HTEL__x_td){
					depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_table, &info); SLIM_ASSERT(depth > 0);
					TTextHTMLParser_DepthClose(self, depth);
				}
			}
		} 
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		self->fTableNests++;
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		break;
	case SLIM_HTELEM_PARSER_CAPTION:
	case SLIM_HTELEM_PARSER_COLGROUP:
	case SLIM_HTELEM_PARSER_TBODY:
		/* check if <table> is opened */
		if (self->fTableNests == 0)
			return slim_true;	/* not inside table: ignore it */
		/* first level table elements close opend one */
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_TABLE1STLEVEL, &info);
		SLIM_ASSERT(info);
		if (info != SLIM_TOKEN_HTEL_table)
			TTextHTMLParser_DepthClose(self, depth);
		/* open the element */
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		if (in_info->fParserType == SLIM_HTELEM_PARSER_CAPTION)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_INTABLECELL;
		else
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		break;
	case SLIM_HTELEM_PARSER_COL:
		/* check if <table> is opened */
		if (self->fTableNests == 0)
			return slim_true;	/* not inside table: ignore it */
		/* <col> closes opend first level table element other than <colgroup> */
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_TABLE1STLEVEL, &info);
		SLIM_ASSERT(info);
		if (info != SLIM_TOKEN_HTEL_colgroup){
			if (info != SLIM_TOKEN_HTEL_table)
				TTextHTMLParser_DepthClose(self, depth);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_colgroup, slim_nil, 0, in_offset))
				return slim_false;
		}
		/* open the element */
		if (!TTextHTMLParser_WriteEmptyElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		break;
	case SLIM_HTELEM_PARSER_TR:
		/* check if <table> is opened */
		if (self->fTableNests == 0)
			return slim_true;	/* not inside table: ignore it */
		/* <tr> implies closing <tr> or opening <tbody> or [closing first level table element and opening <tbody>] */
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self,
			SLIM_HTELEM_PARSER_TABLE1STLEVEL|SLIM_HTELEM_PARSER_TABLEROW, &info);
		SLIM_ASSERT(info);
		if (info->fFlag & SLIM_HTELEM_PARSER_TABLEROW){
			TTextHTMLParser_DepthClose(self, depth);
		}else if (info == SLIM_TOKEN_HTEL_table){
			SLIM_ASSERT(depth == 1);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tbody, slim_nil, 0, in_offset))
				return slim_false;
		}else if (!(info->fFlag & SLIM_HTELEM_PARSER_TRGROUP)){
			TTextHTMLParser_DepthClose(self, depth);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tbody, slim_nil, 0, in_offset))
				return slim_false;
#ifdef SLIM_CONFIG_DEBUG
		}else{
			/* <tr> should be the first level child of <tbody>, <thead> or <tfoot> */
			SLIM_ASSERT(info->fFlag & SLIM_HTELEM_PARSER_TRGROUP);
			SLIM_ASSERT(depth == 1);
#endif
		}
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_THTD:
		/* check if <table> is opened */
		if (self->fTableNests == 0)
			return slim_true;	/* not inside table: ignore it */
		/* close and open ... complicated  ... */
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self,
			SLIM_HTELEM_PARSER_TABLE1STLEVEL | SLIM_HTELEM_PARSER_TABLEROW | SLIM_HTELEM_PARSER_TABLECELL, &info);
		SLIM_ASSERT(info);
		if (info->fFlag & SLIM_HTELEM_PARSER_TABLECELL){
			/* ... <td> cell <td> cell ... */
			TTextHTMLParser_DepthClose(self, depth);
		}else if (info == SLIM_TOKEN_HTEL_table){
			/* ... <table> <td> cell ... ( <tbody> and <tr> are missing )*/
			SLIM_ASSERT(depth == 1);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tbody, slim_nil, 0, in_offset))
				return slim_false;
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tr, slim_nil, 0, in_offset))
				return slim_false;
		}else if (info->fFlag & SLIM_HTELEM_PARSER_TRGROUP){
			/* ... <table> <t(body|head|foot)> <td> cell ... ( <tr> is missing ) */
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tr, slim_nil, 0, in_offset))
				return slim_false;
		}else if (info->fFlag & SLIM_HTELEM_PARSER_TABLE1STLEVEL){
			/* ... <table> <(caption|colgroup)> <td> cell ... */
			TTextHTMLParser_DepthClose(self, depth);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tbody, slim_nil, 0, in_offset))
				return slim_false;
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tr, slim_nil, 0, in_offset))
				return slim_false;
		}else if (info == SLIM_TOKEN_HTEL__x_tr) {
			/* ... <tbody> [x-tr] text <td> cell ... */
			TTextHTMLParser_DepthClose(self, depth);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL_tr, slim_nil, 0, in_offset))
				return slim_false;
		}
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INTABLECELL;
		break;
	case SLIM_HTELEM_PARSER_FRAMESET:
		if (!TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self)))
			return slim_true;
		if (TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE) {
			if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY)) {
				if (!TTextHTMLParser_OpenBODY(self, slim_nil, 0, in_offset))
					return slim_false;
			}
			if (!TTextHTMLParser_OpenFramesetThumbnail(self, in_info, in_s, in_len, in_offset, in_charset))
				return slim_false;
			return slim_true;
		}
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME){
			/* there are some <frameset>'s opened */
			if (TTextHTMLParser_ElementInfo(self) != SLIM_TOKEN_HTEL_frameset){
				/* redundant (second) top-level frameset */
				return slim_true;
			}
			return TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset);
		}
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_VISUALCONTENT){
			/* some visual content is already there, ignore <frameset> */
			SLIM_ASSERT(self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY);
			return slim_true;
		}
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
			return slim_true;
		if (!TTextHTMLParser_OpenTopFRAMESET(self, in_s, in_len, in_offset, in_charset))
			return slim_false;
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY){
			depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_frameset, slim_nil); SLIM_ASSERT(depth >= 1);
			if (depth > 1)
				TTextHTMLParser_DepthClose(self, depth - 1);
			/* if <body> is implicitly opened but there is no visual contents,
			   then <body> was replaced with <frameset> in TTextHTMLParser_OpenTopFRAMESET() */
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INBODY;
			TTextHTMLParser_SetDocTreeReady(self);
		}
		break;
	case SLIM_HTELEM_PARSER_FRAME:
		if (!TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self)))
			return slim_true;
		if (TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE) {
			if (self->fTableNests == 0)
				return slim_true;	/* not inside table: ignore it */
			if (!TTextHTMLParser_OpenFramesetThumbnail(self, in_info, in_s, in_len, in_offset, in_charset))
				return slim_false;
			return slim_true;
		}
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME))
			return slim_true;
		SLIM_ASSERT(TTextHTMLParser_ElementInfo(self) == SLIM_TOKEN_HTEL_frameset ||
			TTextHTMLParser_ElementInfo(self) == SLIM_TOKEN_HTEL_html);
		if (TTextHTMLParser_ElementInfo(self) != SLIM_TOKEN_HTEL_frameset)
			return slim_true;
		if (!TTextHTMLParser_WriteEmptyElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_IFRAME:
		if (!TBrowserPane_EnableIFrame(TTextHTMLParser_BrowserPane(self)))
			return slim_true;
		/* open <iframe> closes the existing open <iframe> */
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML)) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_INIFRAME;
		}
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_LIST:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_LI:
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_LISTING, &info);
		if (info == SLIM_TOKEN_HTEL_li)
			TTextHTMLParser_DepthClose(self, depth);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_DTDD:
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_DEFLISTING, &info);
		if (info && info->fParserType == SLIM_HTELEM_PARSER_DTDD)
			TTextHTMLParser_DepthClose(self, depth);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_FORM:
		if (self->fFormPix)
			return slim_true;	/* if <form> is opened, ignore the element (IE compatible) */
		if (self->fTableNests > 0 && !(self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)){
			pix = TTextHTMLParser_WriteEmptyElement2(self, in_info, in_s, in_len, in_offset);
			if (pix == slim_pix_nil)
				return slim_false;
			self->fFormPix = pix;
		}else{
			if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
				return slim_false;
			self->fFormPix = self->fWriterPix;
		}
		break;
	case SLIM_HTELEM_PARSER_INPUT:
		if (!TTextHTMLParser_WriteEmptyElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_LEGEND:
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_FIELDSETTER, &info);
		if (info == slim_nil || !(info->fFlag & SLIM_HTELEM_PARSER_FIELDSETTER))
			return slim_true;
		if (info == SLIM_TOKEN_HTEL_legend)
			TTextHTMLParser_DepthClose(self, depth);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_SELECT:
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT)
			return slim_true;
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INSELECT;
		break;
	case SLIM_HTELEM_PARSER_OPTION:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT))
			return slim_true;
		depth = TTextHTMLParser_FindFlagAncestorOrSelect(self, SLIM_HTELEM_PARSER_SELECTER, &info);
		SLIM_ASSERT(info);
		if (info == slim_nil) {
			return slim_true;
		}
		if (info == SLIM_TOKEN_HTEL_option)
			TTextHTMLParser_DepthClose(self, depth);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_OPTGROUP:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT))
			return slim_true;
		depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_select, &info);
		if (depth - 1 > 0)
			TTextHTMLParser_DepthClose(self, depth - 1);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_TEXTAREA:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_CDATA);
		self->fModeTerminator = in_info->fBase.fID;
		break;
	case SLIM_HTELEM_PARSER_BUTTON:
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_PLAINTEXT:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_PTEXT);
		break;
	case SLIM_HTELEM_PARSER_XMP:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
		self->fModeTerminator = in_info->fBase.fID;
		break;
	case SLIM_HTELEM_PARSER_DATAISLAND:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
		self->fModeTerminator = in_info->fBase.fID;
		self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		break;
	case SLIM_HTELEM_PARSER_PRE:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		self->fPreNests++;
		break;
	case SLIM_HTELEM_PARSER_APPLET:
		/* open <applet> closes the existing open <applet> */
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INAPPLET;
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_MAP:
		/* open <map> closes the existing open <map> */
		depth = TTextHTMLParser_FindAncestor(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INMAP;
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_AREA:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INMAP))
			return slim_true;
		if (!TTextHTMLParser_WriteEmptyElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_NOSCRIPT:
#ifdef SLIM_CONFIG_DOM
		err = TPageDepot_QueryStartScript(TTextHTMLParser_PageDepot(self));
		if (err == SLIM_E_WOULDBLOCK) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
			return slim_true;
		} else if (err == SLIM_E_NOMEM)
			return slim_false;
#endif
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
#ifdef SLIM_CONFIG_DOM
		if ((err == SLIM_E_OK) ||
			TBrowserPane_IgnoreNOSCRIPT(TTextHTMLParser_BrowserPane(self))) {
			/* permit to execute <SCRIPT> || inhibit to display <NOSCRIPT> */
			THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
			self->fModeTerminator = in_info->fBase.fID;
			self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		}
#endif
		break;
	case SLIM_HTELEM_PARSER_NOEMBED:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
#ifdef SLIM_CONFIG_USE_NSPLUGIN
		if (TBrowserPane_EnableEmbed(TTextHTMLParser_BrowserPane(self))) {
			/* embed is enabled */
			THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
			self->fModeTerminator = in_info->fBase.fID;
			self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		}
#endif
		break;
	case SLIM_HTELEM_PARSER_NOFRAMES:
		if (!TTextHTMLParser_WriteOpenElement(self, in_info, in_s, in_len, in_offset))
			return slim_false;
		if (TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self))) {
			/* frameset is enabled */
			THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_SCRIPT);
			self->fModeTerminator = in_info->fBase.fID;
			self->fFlag |= SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		}
		break;
	case SLIM_HTELEM_PARSER_UNKNOWN:
		if (!TTextHTMLParser_WriteOpenUnknownElement(self, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len, in_s, in_len, in_offset))
			return slim_false;
		break;
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_CloseTITLE(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_pix in_pix)
{
	TBrowserPane *pane;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_int err;
	TString title;

	pane = TTextHTMLParser_BrowserPane(self);
	if (pane->fTitle)
		return slim_true;
	TPageOutline_NormalizeTextChildren(outline, in_pix);
	err = TPageOutline_CatTextChildrenZapSqueeze(outline, in_pix, &title, slim_nil);
	switch (err) {
	case SLIM_E_OK:
		break;
	case SLIM_E_NOTFOUND:	/* <title></title> or <title/> */
		title = String_NewSS(slim_nil, 0);
		if (title)
			break;
		/* fall through */
	case SLIM_E_NOMEM:
		return slim_false;
	default:
		return slim_true;
	}
	/* update pane title */
	TBrowserPane_SetTitle(pane, title, TPageOutline_ContentStringCharSet(outline));
	TString_Delete(title);
	return slim_true;
}

void
slim_ss_chopwhite(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s, *t;
	slim_int len;

	SLIM_ENTER(slim_ss_chopwhite);

	s = *inout_s; len = *inout_len;
	if (len > 0){
		t = s + len;
		while (len > 0){
			t--;
			if (!slim_iswhite(*t))
				break;
			len--;
		}
	}
	*inout_s = s;
	*inout_len = len;
}

static void
TextHTMLParser_ChopComment(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s, *p;
	slim_int len, c;

	s = *inout_s;
	len = *inout_len;
	slim_ss_chopwhite(&s, &len);
	if (len < 3 || !slim_ss_streq_ss(s + len - 3, 3, SLIM_T("-->"), 3)) {
		return;
	}
	p = s + len - 4;
	for(; s < p; --p) {
		c = p[0];
		if (slim_iseol(c)) {
			goto chop;
		} else if ((c == SLIM_C('/')) && (p[-1] == SLIM_C('/'))) {
			return;
		} else if (p - s >= 4 && slim_ss_streq_ss(p - 3, 4, SLIM_T("<!--"), 4)) {
			return;
		}
	}
	if (s == p) {
		if (slim_iseol(p[0]))
			goto chop;
		--p;
	}
chop:
	*inout_s = s;
	*inout_len = (p + 1) - s;
	SLIM_ASSERT(*inout_len >= 0);
}

static slim_bool
TTextHTMLParser_CloseSCRIPT(TTextHTMLParser *self, slim_pix in_pix)
{
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_bool defer;
	TPageDepot *depot = TTextHTMLParser_PageDepot(self);
	THTMLBox_ScriptElement *script;
	slim_int err;
	slim_pix page_script_pix;
	TPageScript *page_script;

	script = TPageOutline_LocateItem(outline, in_pix);
	page_script_pix = script->fPageScript;
	TPageOutline_UnlocateItem(outline, in_pix);
	if (page_script_pix == slim_pix_nil) {
		return slim_true;
	}
	defer = TPageOutline_FindHTMLElementAttributeByTKID(outline, in_pix, SLIM_TKID_HTAT_defer, slim_nil, slim_nil);
#ifdef STB_PATCHES_211
	defer = slim_true;  /* dont execute the scripts until parsing is done! */
#endif
	if (defer) {
		page_script = TPageDepot_LocateItem(depot, page_script_pix);
		page_script->fScriptFlag |= SLIM_PAGESCRIPT_FLAG_DEFER;
		TPageDepot_UnlocateItem(depot, page_script_pix);
		return slim_true;
	}
	err = TNetDoc_NewPageThread(netdoc, page_script_pix);
	if (err == SLIM_E_NOMEM)
		return slim_false;
#ifdef SLIM_CONFIG_DEBUG
	if (err == SLIM_E_OK) {
		self->fStartedScripts++;
	}
#endif
	return slim_true;
}

slim_int
TTextHTMLParser_ParseScript(TContentParser *in_self, slim_pix in_page_script_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_char *s, *charset_param_s;
	slim_int off, len, mimetype, elem_chset, base_chset, err, open_script_line, page_script_flag, charset_param_len, charset, header_charset, header_len, type, script_charset;
	TString ts;
	TI18NConverter i18n_conv;
	TContentDeterminer determiner;
	TContentDeterminerClass *dtmnclass = self->fBase.fNetDoc->fClass->fDeterminerClass;
	TCharSetInfo *charset_info;
	TPageDepot *depot;
	TPageInclusion *incl;
	TContent cont;
	slim_pix inclusion_pix, outline_pix;
	TPageScript *page_script;
	slim_bool strict, bad_charset;
	TString header;
	slim_char *header_s;
	slim_split_ss ss[3];
#ifdef SLIM_CONFIG_LOOM_DEBUG
	TURLString html_content_url;
#endif

	strict = slim_false;
	bad_charset = slim_false;
	type = SLIM_SCRIPT_MIME_LOOSE;
	depot = TTextHTMLParser_PageDepot(self);
	page_script = TPageDepot_LocateItem(depot, in_page_script_pix);
	page_script_flag = page_script->fScriptFlag;
	outline_pix = page_script->fOutlinePix;
	inclusion_pix = page_script->fInclusionPix;
	open_script_line = page_script->fLineNumber;
	script_charset = page_script->fCharset;
	TPageDepot_UnlocateItem(depot, in_page_script_pix);

	if (page_script_flag & SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED) {
		return SLIM_E_INVAL;
	}
	if (page_script_flag & SLIM_PAGESCRIPT_FLAG_EXTERNAL) {
		if (inclusion_pix == slim_pix_nil)
			return SLIM_E_INVAL;
		if (!TPageDepot_InclusionCheckDone(depot, inclusion_pix)) {
			return SLIM_E_IOSLEEP;
		}
		incl = TPageDepot_LocateItem(depot, inclusion_pix);
		cont = incl->fContent;
		SLIM_ASSERT(!TPageInclusion_IsWaitForReply(incl));
		TPageDepot_UnlocateItem(depot, inclusion_pix);
		if (!cont)
			return SLIM_E_INVAL;
		SLIM_ASSERT(TContent_CheckDone(cont));
		if (!TContent_IsComplete(cont))
			return SLIM_E_INVAL;

		mimetype = TContent_ContentType(cont);
#ifdef SLIM_CONFIG_USE_BINARY_JAVASCRIPT
		/* experimental implementation */
		if (mimetype == SLIM_MIME_APPLICATION_X_BINARY_JAVASCRIPT) {
			slim_vhandle vhandle;
			vhandle = TContent_Content(cont);
			s = slim_vhandle_lock(vhandle);
			err = TPageDepot_ParseScript(depot,in_page_script_pix, s, TContent_ContentLength(cont), 1,
				SLIM_CHARSET_UNKNOWN, mimetype, slim_nil, 0, TContent_URL(cont), out_engine, out_thread);
			slim_vhandle_unlock(vhandle);
			return err;
		}
#endif
		s = MIMEInfo_IDToCS(self->fBase.fClass->fMIMEInfoClass, mimetype);
		if (!slim_www_check_script_type(s, slim_strlen(s), slim_true)) {
			/* avoid TContentDeterminer omit charset process in the case of unknown or not-text MIME type */
			/* Ugh!: It should be overrided at earlier time */
			TContent_SetRequestedMIMEType(cont, SLIM_MIME_TEXT_JAVASCRIPT);
		}
		elem_chset = SLIM_CHARSET_UNKNOWN;
		if (TPageOutline_FindHTMLElementAttributeByTKID(outline, outline_pix, SLIM_TKID_HTAT_type, &off, &len) && len > 0) {
			s = TPageOutline_LocateContentString(outline, off);
			type = slim_www_parse_script_mime(s, len, &charset_param_s, &charset_param_len);
			if (type == SLIM_SCRIPT_MIME_PARAM_ERROR) {
				TPageOutline_UnlocateContentString(outline);
				return SLIM_E_INVAL;
			} else if (type == SLIM_SCRIPT_MIME_STRICT) {
				strict = slim_true;
			}
			if (charset_param_s != slim_nil) {
				charset_info = CharSetInfo_Find(charset_param_s, charset_param_len);
				if (charset_info) {
					elem_chset = charset_info->fBase.fID;
				} else if (!slim_ss_istreq_ss(charset_param_s, charset_param_len, SLIM_T("UTF-16"), 6)) {
					bad_charset = slim_true;
				} 
			}
			TPageOutline_UnlocateContentString(outline);
		}
		if (TPageOutline_FindHTMLElementAttributeByTKID(outline, outline_pix, SLIM_TKID_HTAT_charset, &off, &len) && len > 0) {
			s = TPageOutline_LocateContentString(outline, off);
			charset_info = CharSetInfo_Find(s, len);
			if (charset_info) {
				elem_chset = charset_info->fBase.fID;
				bad_charset = slim_false;
			} else if (slim_ss_istreq_ss(s, len, SLIM_T("UTF-16"), 6)) {
				bad_charset = slim_false;
			} else {
				bad_charset = slim_true;
			}
			TPageOutline_UnlocateContentString(outline);
		}

		header_charset = SLIM_CHARSET_UNKNOWN;
		header = TContent_HTTPHeader(cont);
		if (header != slim_nil) {
			header_s = TString_Locate(header);
			header_len = slim_strlen(header_s);
			SLIM_SPLIT_SS_SET(ss[0], header_s, header_len);
			if (slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Type_)) {
				type = slim_www_parse_script_header_mime(ss[1].s, ss[1].len, &charset_param_s, &charset_param_len);
				if (type == SLIM_SCRIPT_MIME_PARAM_ERROR) {
					TString_Unlocate(header);
					return SLIM_E_INVAL;
				} else if (type == SLIM_SCRIPT_MIME_STRICT) {
					strict = slim_true;
				} else if (type == SLIM_SCRIPT_MIME_LOOSE) {
					strict = slim_false;
				}
				if (type != SLIM_SCRIPT_MIME_NOT_SCRIPT && charset_param_s != slim_nil) {
					charset_info = CharSetInfo_Find(charset_param_s, charset_param_len);
					if (charset_info) {
						header_charset = charset_info->fBase.fID;
					} else if (!slim_ss_istreq_ss(charset_param_s, charset_param_len, SLIM_T("UTF-16"), 6) && strict) {
						TString_Unlocate(header);
						return SLIM_E_INVAL;
					} 
				}
			}
			TString_Unlocate(header);
		}

		if (strict) {
			if (elem_chset < 0 && bad_charset && header_charset == SLIM_CHARSET_UNKNOWN) {
				return SLIM_E_INVAL;
			}
		}
		if (header_charset > SLIM_CHARSET_UNKNOWN) {
			elem_chset = header_charset;
		}
		/* Obtain base html's content information */
		if (script_charset > SLIM_CHARSET_UNKNOWN) {
			base_chset = script_charset;
		} else {
			base_chset = TPageOutline_OriginalCharSet(outline);
		}

		TI18NConverter_Initialize(dtmnclass->fI18NConverterClass, &i18n_conv);
		TContentDeterminer_Start(&determiner, dtmnclass, cont, slim_nil);
		TContentDeterminer_SkipMIMETypeProcess(&determiner);
		TContentDeterminer_SetElementCharSet(&determiner, elem_chset);
		if (!strict) {
			TContentDeterminer_SetOriginalCharSet(&determiner, base_chset);
		}
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_DETECTING, SLIM_INT_MAX);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_GUESSING, SLIM_INT_MAX);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS, SLIM_INT_MAX);
		if (strict) {
			TContentDeterminer_SkipCharsetDetectProcess(&determiner);
			TContentDeterminer_SkipCharsetGuessProcess(&determiner);
			TContentDeterminer_SetDefaultUTF8(&determiner);
		}
		if (header_charset > SLIM_CHARSET_UNKNOWN) {
			TContentDeterminer_SkipCharsetHeader(&determiner);
		}
		ts = TContent_TextContentNoConvert(cont, &i18n_conv, &determiner, &len);
		TContentDeterminer_Tidy(&determiner);
		if (ts == slim_nil)
			return SLIM_E_NOMEM;
		charset = TI18NConverter_DeterminedCharSet(&i18n_conv);
		if (strict) {
			if (charset < 0) {
				TString_Delete(ts);
				return SLIM_E_INVAL;
			}
		}
		if (charset < 0) {
			charset = TI18NConverter_ConvertedCharSet(&i18n_conv);
		}
		s = TString_Lock(ts);

		#ifdef SLIM_CONFIG_LOOM_DEBUG
		if(depot->fClass->fAppendSourceFile)
			depot->fClass->fAppendSourceFile(depot->fClass->fAppendSourceFileArg,depot,in_page_script_pix,ts);
		#endif
		TextHTMLParser_ChopComment(&s, &len);
#ifdef SLIM_CONFIG_LOOM_DEBUG
		err = TPageDepot_ParseScript(depot,in_page_script_pix, s, len, 1,
			charset, SLIM_MIME_UNKNOWN, slim_nil, 0, incl->fRequestURL, out_engine, out_thread);
#else

		err = TPageDepot_ParseScript(depot, s, len, 1,
			charset, SLIM_MIME_UNKNOWN, slim_nil, 0, slim_nil, out_engine, out_thread);
#endif

		TString_Unlock(ts);
		TString_Delete(ts);
		return err;
	} else if (page_script_flag & SLIM_PAGESCRIPT_FLAG_EMBEDDED) {
		TPageOutline_NormalizeTextChildren(outline, outline_pix);
		err = TPageOutline_CatTextChildren(outline, outline_pix, &ts, &len, SLIM_FLAG_NONE);
		if (err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		else if (err == SLIM_E_NOTFOUND)
			return SLIM_E_NOTFOUND;
		s = TString_Lock(ts);


		#ifdef SLIM_CONFIG_LOOM_DEBUG

		if(depot->fClass->fAppendSourceFile)
			depot->fClass->fAppendSourceFile(depot->fClass->fAppendSourceFileArg,depot,in_page_script_pix,slim_nil);

		#endif

		TextHTMLParser_ChopComment(&s, &len);

#ifdef SLIM_CONFIG_LOOM_DEBUG
		html_content_url = TContent_URL(in_self->fContent);		
		err = TPageDepot_ParseScript(depot,in_page_script_pix, s, len, open_script_line,
			TPageOutline_ContentStringCharSet(self->fBase.fPageOutline), SLIM_MIME_UNKNOWN, slim_nil, 0, html_content_url, out_engine, out_thread);
#else
		err = TPageDepot_ParseScript(depot, s, len, open_script_line,
			TPageOutline_ContentStringCharSet(self->fBase.fPageOutline), SLIM_MIME_UNKNOWN, slim_nil, 0, slim_nil, out_engine, out_thread);
#endif
		TString_Unlock(ts);
		TString_Delete(ts);
		return err;
	} else {
		return SLIM_E_INVAL;
	}
}

struct TTextHTMLParserProgressState_Script_ {
	TTextHTMLParserProgressState fBase;
	slim_int fCloseOffset;
	slim_int fOutlineFlag;
};
typedef struct TTextHTMLParserProgressState_Script_ TTextHTMLParserProgressState_Script;

static slim_bool
TTextHTMLParser_SaveProgressStateForScript(TTextHTMLParser *self, slim_pix in_script_pix, slim_int in_offset)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	THTMLBox *box;
	slim_pix state_pix;
	TTextHTMLParserProgressState_Script *state;

	box = TPageOutline_LocateItem(outline, in_script_pix);
	state_pix = box->uScriptElement.fStatePix;
	if (state_pix == slim_pix_nil) {
		TPageOutline_UnlocateItem(outline, in_script_pix);
		state_pix = TPageOutline_ZeroNewItem(outline, sizeof(TTextHTMLParserProgressState_Script));
		if (state_pix == slim_pix_nil) {
			return slim_false;
		}
		box = TPageOutline_LocateItem(outline, in_script_pix);
		box->uScriptElement.fStatePix = state_pix;
	}
	TPageOutline_UnlocateItem(outline, in_script_pix);
	state = TPageOutline_LocateItem(outline, state_pix);
	TTextHTMLParser_SaveProgressState(self, &state->fBase);
	state->fCloseOffset = in_offset;
	state->fOutlineFlag = outline->fFlag;
	TPageOutline_UnlocateItem(outline, state_pix);
	return slim_true;
}

static void
TTextHTMLParser_StartSpeculativeParse(TTextHTMLParser *self, slim_pix in_script_pix, slim_int in_offset)
{
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);

	SLIM_ASSERT(!(netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE));
	netdoc->fFlag |= SLIM_NETDOC_SPECULATIVE_PARSE;
	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_SUSPEND_NOTIFYFRAME;
	outline->fDOMUnreadableOffset = in_offset;
	TPageOutline_SetDOMUnreadable(outline, in_script_pix, SLIM_UP);
}

static slim_bool
TTextHTMLParser_PrepareDelayedScriptStart(TTextHTMLParser *self, slim_pix in_script_pix)
{
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	slim_pix dummy_pix, parent_pix, state_pix;
	THTMLBox_ScriptElement *script;
	TTextHTMLParserProgressState_Script *state;
	slim_int close_offset;

	SLIM_ASSERT(netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE);
	script = TPageOutline_LocateItem(outline, in_script_pix);
	state_pix = script->fStatePix;
	script->fStatePix = slim_pix_nil;
	TPageOutline_UnlocateItem(outline, in_script_pix);
	state = TPageOutline_LocateItem(outline, state_pix);
	close_offset = state->fCloseOffset;
	TPageOutline_UnlocateItem(outline, state_pix);

	dummy_pix = TPageOutline_NextItem(outline, in_script_pix);
	if (dummy_pix == slim_pix_nil) {
		/* Ugh!: workaround for DOM operation */
		parent_pix = TPageOutline_ParentItem(outline, in_script_pix);
		dummy_pix = TPageOutline_AppendComment(outline, parent_pix, SLIM_T(""), 0, close_offset);
		SLIM_DP(("new dummy CommentNode %x", dummy_pix));
	}
	if (dummy_pix != slim_pix_nil) {
		PageDepot_NotifyMutation(&netdoc->fClass->fBrowser->fPageDepotClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, in_script_pix, slim_pix_nil, slim_pix_nil);
		outline->fDOMUnreadableOffset = close_offset;
		TPageOutline_SetDOMUnreadable(outline, dummy_pix, SLIM_DOWN);
		self->fScriptStatePix = state_pix;
	}
	return slim_true;
}

void
TTextHTMLParser_EndSpeculativeParse(TTextHTMLParser *self, slim_pix in_mutation_pix)
{
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);

	SLIM_ASSERT(netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE);

	outline->fDOMUnreadableOffset = SLIM_INT_MAX;
	PageDepot_NotifyMutation(&netdoc->fClass->fBrowser->fPageDepotClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, in_mutation_pix, slim_pix_nil, slim_pix_nil);
	netdoc->fFlag &= ~SLIM_NETDOC_SPECULATIVE_PARSE;
	if (self->fScriptStatePix != slim_pix_nil) {
		TPageOutline_RemoveItem(outline, self->fScriptStatePix);
		self->fScriptStatePix = slim_pix_nil;
	}
	TTextHTMLParser_ResumeNotifyFrame(self);
}

static slim_bool
TTextHTMLParser_CloseSTYLE(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_pix in_pix)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	TPageDepot *depot;
	THTMLBox_StyleElement *box;
	TFixedString title = slim_nil;
	slim_pix page_style_pix = slim_pix_nil;
	slim_int media_types, flag, err = SLIM_E_OK;
	slim_bool css = slim_true;

	TPageOutline_NormalizeTextChildren(outline, in_pix);
	/* no need to cat text nodes because &nbsp; was not resolved. */	

	depot = TTextHTMLParser_PageDepot(self);

	if (!TPageDepot_ReadHTMLStyleAttribute(depot, in_pix, &css, &media_types, &title, &flag))
		err = SLIM_E_NOMEM;
	
	if (css && err != SLIM_E_NOMEM) {
		flag = SLIM_PAGESTYLE_SRC_EMBEDDED;
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY)
			flag |= SLIM_PAGESTYLE_FLAG_INBODY;
		err = TPageDepot_RequestEmbeddedStyle(depot, in_pix, media_types, title, flag, &page_style_pix);
	}
	if (err != SLIM_E_NOMEM) {
		box = TPageOutline_LocateItem(outline, in_pix);
		if (box->fPageStyle != slim_pix_nil) {
			TPageDepot_DeletePageStyle(depot, box->fPageStyle);
		}
		box->fPageStyle = page_style_pix;
		TPageOutline_UnlocateItem(outline, in_pix);
		if ((self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL) && (page_style_pix != slim_pix_nil))
			TPageDepot_UnchainPageStyle(depot, page_style_pix);
	}
	if (title)
		TFixedString_Delete(title);
	return (err != SLIM_E_NOMEM);
}

static slim_bool
TTextHTMLParser_CloseDataIsland(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_pix in_pix)
{
	TPageOutline_NormalizeTextChildren(self->fBase.fPageOutline, in_pix);
	return slim_true;
}

void
TTextHTMLParser_CloseElement(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_pix in_pix)
{
	switch (in_info->fParserType){
	case SLIM_HTELEM_PARSER_TITLE:
		self->fRewindOffset = -1;
		/* fall through */
	case SLIM_HTELEM_PARSER_SCRIPT:
	case SLIM_HTELEM_PARSER_STYLE:
	case SLIM_HTELEM_PARSER_DATAISLAND:
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
		self->fModeTerminator = -1;
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		break;
	case SLIM_HTELEM_PARSER_TEXTAREA:
	case SLIM_HTELEM_PARSER_XMP:
		THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
		self->fModeTerminator = -1;
		break;
#ifdef SLIM_CONFIG_DOM
	case SLIM_HTELEM_PARSER_NOSCRIPT:
		if ((TPageDepot_CheckStartScript(TTextHTMLParser_PageDepot(self)) == SLIM_E_OK) ||
			TBrowserPane_IgnoreNOSCRIPT(TTextHTMLParser_BrowserPane(self))) {
			THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
			self->fModeTerminator = -1;
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		}
		break;
#endif
#ifdef SLIM_CONFIG_USE_NSPLUGIN
	case SLIM_HTELEM_PARSER_NOEMBED:
		if (TBrowserPane_EnableEmbed(TTextHTMLParser_BrowserPane(self))) {
			THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
			self->fModeTerminator = -1;
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		}
		break;
#endif
	case SLIM_HTELEM_PARSER_NOFRAMES:
		if (TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self))) {
			THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
			self->fModeTerminator = -1;
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL;
		}
		break;
	case SLIM_HTELEM_PARSER_PRE:
		self->fPreNests--; SLIM_ASSERT(self->fPreNests >= 0);
		break;
	case SLIM_HTELEM_PARSER_TABLE:
		self->fTableNests--; SLIM_ASSERT(self->fTableNests >= 0);
		if (self->fTableNests > 0)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_INTABLECELL;
		else
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		break;
	case SLIM_HTELEM_PARSER_CAPTION:
	case SLIM_HTELEM_PARSER_COLGROUP:
	case SLIM_HTELEM_PARSER_TBODY:
	case SLIM_HTELEM_PARSER_TR:
	case SLIM_HTELEM_PARSER_THTD:
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INTABLECELL;
		break;
	case SLIM_HTELEM_PARSER_SELECT:
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INSELECT;
		break;
	case SLIM_HTELEM_PARSER_IFRAME:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML)) {
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INIFRAME;
		}
		break;
	case SLIM_HTELEM_PARSER_APPLET:
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INAPPLET;
		break;
	case SLIM_HTELEM_PARSER_MAP:
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_INMAP;
		break;
	}
}

void
TTextHTMLParser_DepthClose(TTextHTMLParser *self, slim_int in_depth)
{
	THTMLElementInfo *info;

	while (in_depth-- > 0){
		info = TTextHTMLParser_ElementInfo(self);
		SLIM_ASSERT(self->fWriterPix != self->fPartialRoot);
		TTextHTMLParser_CloseElement(self, info, self->fWriterPix);
		TTextHTMLParser_WriteCloseElement(self);
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_STOPREADABLE;
	}
}

static slim_bool
TTextHTMLParser_DoCloseElement(TTextHTMLParser *self, THTMLElementInfo *in_info, TxxMLToken *in_token)
{
	slim_int depth, err, input_offset;
	THTMLElementInfo *info;

	if (in_info == slim_nil)
		return slim_true;	/* unknown element: ignore it */

	/* when framset is opened, no-freme-related elements are ignored */
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME) && !(in_info->fFlag & SLIM_HTELEM_PARSER_FRAMER))
		return slim_true;

	/* when in a table, but not in a cell, ignore almost elements */
	if ((TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE)
		&& (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME)) {
	} else if (self->fTableNests > 0 && !(self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)
			&& !(in_info->fFlag & SLIM_HTELEM_PARSER_TABULAR) && in_info->fParserType != SLIM_HTELEM_PARSER_FORM)
		return slim_true;

	/* resolve nesting restrictions */
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT) && !(in_info->fFlag & SLIM_HTELEM_PARSER_SELECTER)){
		if(!(self->fTableNests > 0 && (in_info->fFlag & SLIM_HTELEM_PARSER_TABULAR)))
			return slim_true;
	}
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_INIFRAME) && in_info != SLIM_TOKEN_HTEL_iframe)
		return slim_true;

	switch (in_info->fParserType){
	case SLIM_HTELEM_PARSER_IGNORE:
	case SLIM_HTELEM_PARSER_EMPTY:
	case SLIM_HTELEM_PARSER_HTML:
	case SLIM_HTELEM_PARSER_HEAD:
	case SLIM_HTELEM_PARSER_BASE:
	case SLIM_HTELEM_PARSER_BODY:
	case SLIM_HTELEM_PARSER_FRAME:
	case SLIM_HTELEM_PARSER_INPUT:
	case SLIM_HTELEM_PARSER_AREA:
	case SLIM_HTELEM_PARSER_COL:
	case SLIM_HTELEM_PARSER_META:
	case SLIM_HTELEM_PARSER_LINK:
		return slim_true;
	case SLIM_HTELEM_PARSER_INLINE:
	case SLIM_HTELEM_PARSER_BLOCK:
	case SLIM_HTELEM_PARSER_PRE:
	case SLIM_HTELEM_PARSER_A:
	case SLIM_HTELEM_PARSER_BUTTON:
	case SLIM_HTELEM_PARSER_LIST:
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info){
			if(in_info == SLIM_TOKEN_HTEL_q){
				/* this is phony implementation of <q> */
				input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
				if(!TTextHTMLParser_PutTextNode(self, SLIM_T("\""), 1, input_offset, in_token->fBase.fCharSet, slim_false))
					return slim_false;
			}
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_TEXTAREA:
		if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_CDATA)
			return slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		TTextHTMLParser_ElementInfo(self);
#else
		info = TTextHTMLParser_ElementInfo(self); SLIM_ASSERT(info == in_info);
#endif
		TTextHTMLParser_CloseElement(self, in_info, self->fWriterPix);
		TTextHTMLParser_WriteCloseElement(self);
		break;
	case SLIM_HTELEM_PARSER_TITLE:
		if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_CDATA)
			return slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		TTextHTMLParser_ElementInfo(self);
#else
		info = TTextHTMLParser_ElementInfo(self); SLIM_ASSERT(info == in_info);
#endif
		if (!TTextHTMLParser_CloseTITLE(self, in_info, self->fWriterPix))
			return slim_false;
		if (!TTextHTMLParser_CloseInHEAD(self, self->fWriterPix))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_SCRIPT:
		if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT) {
			return slim_true;
		}
		SLIM_ASSERT(TTextHTMLParser_ElementInfo(self) == in_info);
		{
			TNetDoc *netdoc = self->fBase.fNetDoc;
			TPageOutline *outline = self->fBase.fPageOutline;
			THTMLBox_ScriptElement *script;
			slim_bool delayed_start;
			slim_pix script_pix = self->fWriterPix;

			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_STOPREADABLE;
			TTextHTMLParser_DepthClose(self, 1);
			script = TPageOutline_LocateItem(outline, script_pix);
			delayed_start = (script->fScriptFlag & SLIM_HTMLBOX_SCRIPT_FLAG_DELAYEDSTART);
			TPageOutline_UnlocateItem(outline, script_pix);
			if (!delayed_start) {
				if (!TTextHTMLParser_CloseSCRIPT(self, script_pix))
					return slim_false;
			} else {
				slim_int offset;
				offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s + in_token->fBase.fWhole.len);
				SLIM_ASSERT(offset >= 0);
				if (!TTextHTMLParser_SaveProgressStateForScript(self, script_pix, offset)) {
					return slim_false;
				}
				if (!(netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE)) {
					TTextHTMLParser_StartSpeculativeParse(self, script_pix, offset);
				}
			}
		}
		break;
	case SLIM_HTELEM_PARSER_STYLE:
		if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT)
			return slim_true;
		if (!TTextHTMLParser_CloseSTYLE(self, in_info, self->fWriterPix))
			return slim_false;
		if (!TTextHTMLParser_CloseInHEAD(self, self->fWriterPix))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_XMP:
		if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT)
			return slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		TTextHTMLParser_ElementInfo(self);
#else
		info = TTextHTMLParser_ElementInfo(self); SLIM_ASSERT(info == in_info);
#endif
		TTextHTMLParser_CloseElement(self, in_info, self->fWriterPix);
		TTextHTMLParser_WriteCloseElement(self);
		break;
	case SLIM_HTELEM_PARSER_TABLE:
		if (self->fTableNests == 0){
			return slim_true;
		}
		depth = TTextHTMLParser_FindAncestor(self, in_info, &info);
		SLIM_ASSERT(info == in_info);
		TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_CAPTION:
	case SLIM_HTELEM_PARSER_COLGROUP:
	case SLIM_HTELEM_PARSER_TBODY:
	case SLIM_HTELEM_PARSER_TR:
	case SLIM_HTELEM_PARSER_THTD:
		if (self->fTableNests == 0)
			return slim_true;
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info){
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_FRAMESET:
		if (!TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self)))
			return slim_true;
		if (TTextHTMLParser_FrameSetThumbnail(self) & SLIM_PREF_FRAMESETTHUMBNAIL_ENABLE) {
			if (self->fTableNests == 0)
				return slim_true;
			depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_table, &info);
			SLIM_ASSERT(info == SLIM_TOKEN_HTEL_table);
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME){
			info = TTextHTMLParser_ElementInfo(self);
			if (info == in_info){
				TTextHTMLParser_DepthClose(self, 1);
				break;
			}
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_LI:
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_LISTING, &info);
		if (info == in_info){
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_FORM:
		/* <form> should be treated specially.  Effect of <form>..</form> is independent of tree structure */
		if (self->fFormPix)
			self->fFormPix = slim_pix_nil;
		input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
		if (!TTextHTMLParser_WriteEmptyElement(self, SLIM_TOKEN_HTEL__end_form, slim_nil, 0, input_offset))
			return slim_false;
		if (self->fTableNests == 0 || (self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)){
			depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
			if (info == in_info){
				TTextHTMLParser_DepthClose(self, depth);
				break;
			}
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_DTDD:
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_DEFLISTING, &info);
		if (info == in_info){
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_LEGEND:
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self, SLIM_HTELEM_PARSER_FIELDSETTER, &info);
		if (info == in_info){
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_SELECT:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT))
			return slim_true;
		depth = TTextHTMLParser_FindAncestor(self, in_info, &info);
		SLIM_ASSERT(info == in_info);
		if (info == in_info) {
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_OPTION:
	case SLIM_HTELEM_PARSER_OPTGROUP:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT))
			return slim_true;
		depth = TTextHTMLParser_FindAncestorOrSelect(self, in_info, &info);
		SLIM_ASSERT(info);
		if (info == in_info){
			TTextHTMLParser_DepthClose(self, depth);
			break;
		}
		return slim_true;
	case SLIM_HTELEM_PARSER_IFRAME:
		if (!TBrowserPane_EnableIFrame(TTextHTMLParser_BrowserPane(self)))
			return slim_true;
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INIFRAME))
			return slim_true;
		depth = TTextHTMLParser_FindAncestor(self, in_info, &info);
		SLIM_ASSERT(info == in_info);
		TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_APPLET:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INAPPLET))
			return slim_true;
		depth = TTextHTMLParser_FindAncestor(self, in_info, &info);
		SLIM_ASSERT(info == in_info);
		TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_MAP:
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INMAP))
			return slim_true;
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_NOSCRIPT:
#ifdef SLIM_CONFIG_DOM
		err = TPageDepot_QueryStartScript(TTextHTMLParser_PageDepot(self));
		if (err == SLIM_E_WOULDBLOCK) {
			self->fFlag |= SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
			return slim_true;
		} else if (err == SLIM_E_NOMEM)
			return slim_false;
		if ((err == SLIM_E_OK) ||
			TBrowserPane_IgnoreNOSCRIPT(TTextHTMLParser_BrowserPane(self))) {
			/* permit to execute <SCRIPT> || inhibit to display <NOSCRIPT> */
			if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT)
				return slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
			TTextHTMLParser_ElementInfo(self);
#else
			info = TTextHTMLParser_ElementInfo(self); SLIM_ASSERT(info == in_info);
#endif
			TTextHTMLParser_CloseElement(self, in_info, self->fWriterPix);
			TTextHTMLParser_WriteCloseElement(self);
			return slim_true;
		}
#endif
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_NOEMBED:
#ifdef SLIM_CONFIG_USE_NSPLUGIN
		if (TBrowserPane_EnableEmbed(TTextHTMLParser_BrowserPane(self))) {
			/* embed is enabled */
			if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT)
				return slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
			TTextHTMLParser_ElementInfo(self);
#else
			info = TTextHTMLParser_ElementInfo(self); SLIM_ASSERT(info == in_info);
#endif
			TTextHTMLParser_CloseElement(self, in_info, self->fWriterPix);
			TTextHTMLParser_WriteCloseElement(self);
			return slim_true;
		}
#endif
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_NOFRAMES:
		if (TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self))) {
			/* frameset is enabled */
			if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT)
				return slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
			TTextHTMLParser_ElementInfo(self);
#else
			info = TTextHTMLParser_ElementInfo(self); SLIM_ASSERT(info == in_info);
#endif
			TTextHTMLParser_CloseElement(self, in_info, self->fWriterPix);
			TTextHTMLParser_WriteCloseElement(self);
			return slim_true;
		}
		depth = TTextHTMLParser_FindAncestorOrTable(self, in_info, &info);
		if (info == in_info)
			TTextHTMLParser_DepthClose(self, depth);
		break;
	case SLIM_HTELEM_PARSER_DATAISLAND:
		if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_SCRIPT)
			return slim_true;
		if (!TTextHTMLParser_CloseDataIsland(self, in_info, self->fWriterPix))
			return slim_false;
		if (!TTextHTMLParser_CloseInHEAD(self, self->fWriterPix))
			return slim_false;
		break;
	case SLIM_HTELEM_PARSER_UNKNOWN:
		info = TTextHTMLParser_ElementInfo(self);
		if (info == SLIM_TOKEN_HTEL_UNKNOWN){
			TOutlineItem *item;
			slim_int type_id;
			item = TPageOutline_LocateItem(self->fBase.fPageOutline, self->fWriterPix);
			type_id = item->uObject.fType->fID;
			TPageOutline_UnlocateItem(self->fBase.fPageOutline, self->fWriterPix);
			if(type_id == SLIM_OUTLINE_TYPEID_ELEMENT || type_id == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT)
				TTextHTMLParser_DepthClose(self, 1);
		}
		break;
	default:
		break;
	}
	return slim_true;
}

static slim_bool
TTextHTMLParser_DoCloseAll(TTextHTMLParser *self)
{
	slim_int depth, charset;

	if ((self->fFlag & (SLIM_HTML_PARSER_FLAG_INBODY | SLIM_HTML_PARSER_FLAG_FRAME)) == 0){
		/* if the document is "empty", open body */
		if (!TTextHTMLParser_OpenBODY(self, slim_nil, 0, -1))
			return slim_false;
	}
	if (!(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY)) {
		charset = TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter);
		TPageOutline_SetContentStringCharSet(self->fBase.fPageOutline, charset);
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEREADY;
	}
	depth = TTextHTMLParser_FindAncestor(self, SLIM_TOKEN_HTEL_html, slim_nil);
	TTextHTMLParser_DepthClose(self, depth);
	TPageOutline_CloseDocument(self->fBase.fPageOutline);
	SLIM_ASSERT(!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)));
	TPageOutline_SetUnreadable(self->fBase.fPageOutline, slim_pix_nil, SLIM_UP);
	self->fRewindOffset = -1;
	if (!TTextHTMLParser_NotifyFinishParse(self))
		return slim_false;
	SLIM_DP(("TTextHTMLParser_DoCloseAll(%x): StartedScripts = %d", self, self->fStartedScripts));
	return slim_true;
}

/* return value: -1 ... error, 1 ... the text should be ignored */
static slim_int
TTextHTMLParser_PreparePutText(TTextHTMLParser *self, slim_int in_input_offset, slim_bool in_all_whites)
{
	slim_int depth;
	THTMLElementInfo *info;

	/* when frameset document, ignore the text */
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_FRAME)
		return 1;

	/* check if the text opens body */
	SLIM_ASSERT(SLIM_IF_THEN((self->fFlag & SLIM_HTML_PARSER_FLAG_VISUALCONTENT),
		self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY));
	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_VISUALCONTENT)){
		if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY)){
			if (THTMLTokenizer_Mode(&self->fTokenizer) == SLIM_HTMLTKNZ_MODE_NORMAL){
				/* if in <head> and not in <title>, <script>, <style> etc. */
				if (in_all_whites)
					return 1;
			}
			if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL)) {
				/* this text is implicit body opener */
				if (!TTextHTMLParser_OpenBODY(self, slim_nil, 0, in_input_offset))
					return -1;
				if (!TTextHTMLParser_NotifyVisualContentIsAppeared(self))
					return -1;
				TTextHTMLParser_SetDocTreeReady(self);
			}
		}else{
			if (in_all_whites
				&& THTMLTokenizer_Mode(&self->fTokenizer) == SLIM_HTMLTKNZ_MODE_NORMAL
				&& self->fPreNests == 0)
				return 1;
			if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL)) {
				if (!TTextHTMLParser_NotifyVisualContentIsAppeared(self))
					return -1;
				TTextHTMLParser_SetDocTreeReady(self);
			}
		}
	}

	if (self->fTableNests > 0 && !(self->fFlag & SLIM_HTML_PARSER_FLAG_INTABLECELL)){
		depth = TTextHTMLParser_FindFlagAncestorOrTable(self,
				SLIM_HTELEM_PARSER_TABLE1STLEVEL|SLIM_HTELEM_PARSER_TABLEROW, &info);
		SLIM_ASSERT(info);
		if (info == SLIM_TOKEN_HTEL_tr){
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL__x_td, slim_nil, 0, in_input_offset))
				return -1;
		}else if (info->fFlag & SLIM_HTELEM_PARSER_TRGROUP) { /* <tbody> or <thead> or <tfoot> */
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL__x_tr, slim_nil, 0, in_input_offset))
				return -1;
		}else{
			if (info != SLIM_TOKEN_HTEL_table)
				TTextHTMLParser_DepthClose(self, depth);
			if (!TTextHTMLParser_WriteOpenElement(self, SLIM_TOKEN_HTEL__x_caption, slim_nil, 0, in_input_offset))
				return -1;
		}
		self->fFlag |= SLIM_HTML_PARSER_FLAG_INTABLECELL;
		return 0;
	}

	/* resolve nesting restrictions */
	if ((self->fFlag & SLIM_HTML_PARSER_FLAG_INSELECT) && TTextHTMLParser_ElementInfo(self) != SLIM_TOKEN_HTEL_option
		&& TTextHTMLParser_ElementInfo(self) != SLIM_TOKEN_HTEL_script)
		return 1;

	return 0;
}

static slim_bool
TTextHTMLParser_PutTextNode(TTextHTMLParser *self,
	slim_char *in_s, slim_int in_len, slim_int in_input_offset, slim_int in_charset, slim_bool in_all_whites)
{
	slim_int err, mode, flag;
	THTMLElementInfo *info;

	err = TTextHTMLParser_PreparePutText(self, in_input_offset, in_all_whites);
	if (err)
		return (err == -1) ? slim_false : slim_true;

	flag = SLIM_OUTLINE_TEXTFLAG_NONE;
	mode = THTMLTokenizer_Mode(&self->fTokenizer);
	info = TTextHTMLParser_ElementInfo(self);
	if (info == SLIM_TOKEN_HTEL_title) {
		/* noop */
	} else if (mode == SLIM_HTMLTKNZ_MODE_SCRIPT) {
		flag |= SLIM_OUTLINE_TEXTFLAG_PRE;
	} else if (mode != SLIM_HTMLTKNZ_MODE_NORMAL) {
		flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
	} else if (self->fPreNests <= 0) {
		/* noop */
	} else if (self->fTableNests <= 0) {
		flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
	} else {
		TTextHTMLParser_FindAncestorOrTable(self, SLIM_TOKEN_HTEL_pre, &info);
		if (info == SLIM_TOKEN_HTEL_pre)
			flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
	}
	if (mode == SLIM_HTMLTKNZ_MODE_CDATA)
		flag |= SLIM_OUTLINE_TEXTFLAG_CDATA;

	return TTextHTMLParser_WriteText(self, in_s, in_len, flag, in_input_offset);
}

static slim_bool
TTextHTMLParser_HandleXMLDecl(TTextHTMLParser *self, slim_char *in_name, slim_int in_name_len, slim_char *in_data, slim_int in_data_len, slim_int in_charset)
{
	TCharSetInfo *info;
	slim_split_ss encoding;
	slim_bool is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);
	if(is_strict_mode ? !slim_ss_streq_ss(in_name, in_name_len, SLIM_SS("xml")) : !slim_ss_istreq_ss(in_name, in_name_len, SLIM_SS("xml")))
		return slim_false;
	SLIM_SPLIT_SS_SET(encoding, slim_nil, 0);
	if(!XMLTokenizer_ParseXMLDecl(in_data, in_data_len, in_charset, is_strict_mode, slim_nil, &encoding, slim_nil))
		return slim_false;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	if (self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEREADY) {
		return slim_true;
	}
	if(self->fFlag & SLIM_HTML_PARSER_FLAG_CHSETREADY)
		return slim_true;
	info = CharSetInfo_Find(encoding.s, encoding.len);
	if( !info || info->fBase.fID == SLIM_CHARSET_UNKNOWN )
		return slim_true;
	self->fFlag |= SLIM_HTML_PARSER_FLAG_CHSETREADY;
	if(TContentParser_SetDetectedCharSet(&self->fBase, info->fBase.fID)){
		self->fFlag |= SLIM_HTML_PARSER_FLAG_NOTIFYCHSET | SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
		self->fBase.fNetDoc->fFlag |= SLIM_NETDOC_REWIND;
	}
	return slim_true;
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : value string
 * inout_ss[2] : name string
 */
static slim_bool
XMLTokenizer_ParseXMLStyleSheet(slim_split_ss *inout_ss)
{
	slim_split_ss ss[3];

	ss[0] = inout_ss[0];
	slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE_OR_EQUAL);
	inout_ss[2] = ss[1];
	if (!xxMLTokenizer_SplitAfterEq(ss))
		return slim_false;
	if (!Tokenizer_SplitQuotedText(ss))
		return slim_false;
	inout_ss[0] = ss[0];
	inout_ss[1] = ss[1];
	return slim_true;
}

static slim_bool
TTextHTMLParser_HandleXMLStyleSheet(TTextHTMLParser *self, slim_pix in_outline_pix, slim_char *in_data, slim_int in_data_len, slim_int in_charset)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	TBrowserPane *pane;
	TPageDepot *depot;
	TFixedString title = slim_nil;
	TURLString url = slim_nil;
	TCharSetInfo *charset_info;
	slim_bool css = slim_true, alternate = slim_false;
	slim_bool has_media = slim_false, has_type = slim_false, has_alternate = slim_false, has_title = slim_false, has_charset = slim_false;
	slim_int err = SLIM_E_OK, media_types, mimetype, flag, charset;
	slim_split_ss ss[3];
	slim_bool is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);
	slim_pix page_style_pix;
	TOutlineItem_PI *pi;

	pane = TTextHTMLParser_BrowserPane(self);
	depot = TTextHTMLParser_PageDepot(self);
	media_types = depot->fClass->fDefaultMediaType;
	charset = SLIM_CHARSET_UNCERTAIN;

	SLIM_SPLIT_SS_SET(ss[0], in_data, in_data_len);
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if (ss[0].len < 1)
		return slim_true;

	while(ss[0].len > 0){
		if (!XMLTokenizer_ParseXMLStyleSheet(ss))
			goto error_exit;
		if (is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("href"), 4) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("href"), 4)) {
			if (url != slim_nil)
				goto error_exit;
			err = slim_www_make_html_url(TNetDoc_BaseURL(self->fBase.fNetDoc),
				ss[1].s, ss[1].len, in_charset,
				self->fBase.fClass->fURLSchemeInfoClass, pane, &url, slim_nil);
			if (err == SLIM_E_NOMEM)
				goto error_exit;
		}else if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("media"), 5) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("media"), 5)){
			if (has_media)
				goto error_exit;
			if (ss[1].len > 0)
				media_types = slim_www_read_html_media(depot, ss[1].s, ss[1].len);
			has_media = slim_true;
		}else if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("type"), 4) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("type"), 4)){
			if (has_type)
				goto error_exit;
			css = !MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fMIMEInfoClass, ss[1].s, ss[1].len, &mimetype, slim_nil)
				|| (mimetype == SLIM_MIME_TEXT_CSS);
			has_type= slim_true;
		}else if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("alternate"), 9) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("alternate"), 9)){
			if (has_alternate)
				goto error_exit;
			alternate = (is_strict_mode ? slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_T("yes"), 3) : slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("yes"), 3));
			has_alternate = slim_true;
		}else if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("title"), 5) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("title"), 5)){
			if (has_title)
				goto error_exit;
			title = FixedString_NewSS(ss[1].s, ss[1].len);
			if (title == slim_nil)
				goto error_exit;
			has_title = slim_true;
		}else if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("charset"), 7) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("charset"), 7)){
			if (has_charset)
				goto error_exit;
			charset_info = CharSetInfo_Find(ss[1].s, ss[1].len);
			if (charset_info != slim_nil) {
				charset = TCharSetInfo_InfoToID(charset_info);
			} else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("UTF-16"), 6)) {
				charset = SLIM_CHARSET_UTF_16BE;
#if 0 /* TODO: UTF-32 */
			} else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("UTF-32"), 6) ||
					   slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("UTF-32BE"), 8) ||
					   slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("UTF-32LE"), 8)) {
				charset = SLIM_CHARSET_UNKNOWN;
#endif
			} else {
				charset = SLIM_CHARSET_UNKNOWN;
			}
			has_charset = slim_true;
		}
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	}

	/* ignore href attribute of LINK tag, when SLIM_E_INVAL */
	if (url) {
		if (css) {
			flag = SLIM_PAGESTYLE_SRC_LINKED;
			if (alternate)
				flag |= SLIM_PAGESTYLE_FLAG_ALTERNATE;
			if (self->fFlag & SLIM_HTML_PARSER_FLAG_INBODY)
				flag |= SLIM_PAGESTYLE_FLAG_INBODY;
			if (charset == SLIM_CHARSET_UNCERTAIN) {
				charset = TPageOutline_OriginalCharSet(outline);
			}
			err = TPageDepot_RequestLinkedStyle(depot,
				in_outline_pix, url, media_types, title, flag, charset, &page_style_pix);
			if (err == SLIM_E_NOMEM)
				goto error_exit;
			SLIM_ASSERT(TPageOutline_ItemTypeID(outline, in_outline_pix) == SLIM_OUTLINE_TYPEID_PI);
			pi = TPageOutline_LocateItem(outline, in_outline_pix);
			pi->fTargetType = SLIM_OUTLINE_PI_TARGET_XMLSTYLESHEET;
			pi->fAuxData = (slim_opaque)page_style_pix;
			TPageOutline_UnlocateItem(outline, in_outline_pix);
		}
		TURLString_Delete(url);
	}
	if (title)
		TFixedString_Delete(title);
	return slim_true;

error_exit:
	if (url)
		TURLString_Delete(url);
	if (title)
		TFixedString_Delete(title);
	return slim_false;
}

static slim_int
TTextHTMLParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	slim_int consume, err;
	TPageDepot *depot;

	depot = TTextHTMLParser_PageDepot(self);
	if (TPageDepot_IsWaitForReplyStartScript(depot)) {
		*out_consume = 0;
		return SLIM_E_WOULDBLOCK;
	}

	TReaderInput_Initialize(&self->fInput, in_s, in_len, in_charset, in_eod);
	switch(TReader_Parse(&self->fReader, &self->fInput, *in_self->fClass->fMaxStayTime)){
	case SLIM_READER_E_EOF:
		consume = TReaderInput_Length(&self->fInput);
		err = SLIM_E_EOF;
		break;
	case SLIM_READER_E_WOULDBLOCK:
		consume = TReaderInput_Offset(&self->fInput);
		err = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_READER_E_IOSLEEP:
		consume = TReaderInput_Offset(&self->fInput);
		err = SLIM_E_IOSLEEP;
		break;
	case SLIM_READER_E_NOMEM:
		consume = -1;
		err = SLIM_E_NOMEM;
		break;
	case SLIM_READER_E_GENERIC:
	default:
		consume = -1;
		err = SLIM_E_GENERIC;
		break;
	}
#ifdef SLIM_CONFIG_DOM
	if (!(TBrowserPane_ScriptDisables(TTextHTMLParser_BrowserPane(self)) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE)) {
		if (self->fBase.fExternalParsingContents == 0 && consume > 0) {
			if (self->fBase.fInternalString < in_s + consume)
				self->fEOLs += TextHTMLParser_CountEol(self->fBase.fInternalString, in_s + consume);
		}
	}
#endif
	*out_consume = consume;
	return err;
}

static void
TTextHTMLParser_RestartPageMaker(TTextHTMLParser *self)
{
	TBrowserPane_RestartPageMaker(TTextHTMLParser_BrowserPane(self));
}

static void
TTextHTMLParser_SetDocTypeMode(TTextHTMLParser *self, slim_int in_mode)
{
	TBrowserPane *pane;
	slim_int mode;
	slim_bool quirks, full;

	pane = TTextHTMLParser_BrowserPane(self);
	switch (TBrowserPane_DocTypeMode(pane)) {
	case SLIM_PREF_DOCTYPEMODE_QUIRKS:
		mode = SLIM_HTML_PARSER_MODE_QUIRKS;
		break;
	case SLIM_PREF_DOCTYPEMODE_ALMOST_STANDARDS:
		mode = SLIM_HTML_PARSER_MODE_ALMOST_STANDARDS;
		break;
	case SLIM_PREF_DOCTYPEMODE_FULL_STANDARDS:
		mode = SLIM_HTML_PARSER_MODE_FULL_STANDARDS;
		break;
	default:
		mode = in_mode;
		break;
	}
	quirks = (mode == SLIM_HTML_PARSER_MODE_QUIRKS);
	full = (mode == SLIM_HTML_PARSER_MODE_FULL_STANDARDS);
	if (quirks) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_QUIRKSMODE;
	} else {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_QUIRKSMODE;
	}
	TPageOutline_SetDocTypeMode(self->fBase.fPageOutline, full, quirks);
	TCSSParser_SetHTMLQuirksMode(&TTextHTMLParser_PageDepot(self)->fCSSParser, quirks);
}

static slim_int
TTextHTMLParser_RewindCharSet(TTextHTMLParser *self)
{
	slim_int rewind_offset;

	rewind_offset = self->fBase.fPageOutline->fContentLen - self->fBase.fContentReader.Base.fOffset;
	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_NOTIFYCHSET;
	TNetDoc_TidyScript(self->fBase.fNetDoc);
	TTextHTMLParser_AbortSpeculativeParse(self);
	PageDepot_NotifyDeletePane(TTextHTMLParser_PageDepot(self)->fClass, TTextHTMLParser_BrowserPane(self), slim_false);
	TNetDoc_TidyMetainfoPool(self->fBase.fNetDoc);
	TPageDepot_DeleteNPInstance(TTextHTMLParser_PageDepot(self));
	TTextHTMLParser_TidyPrefixMapping(self);
	if (!TPageOutline_Restart(self->fBase.fPageOutline))
		return SLIM_E_NOMEM;
	self->fFlag &= (SLIM_HTML_PARSER_FLAG_READYMASK|SLIM_HTML_PARSER_FLAG_IS_XHTML|SLIM_HTML_PARSER_FLAG_USE_NAMESPACE);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML)
		TTextHTMLParser_SetDocTypeMode(self, SLIM_HTML_PARSER_MODE_QUIRKS);
	else
		TTextHTMLParser_SetDocTypeMode(self, SLIM_HTML_PARSER_MODE_QUIRKS);
	THTMLTokenizer_SetMode(&self->fTokenizer, SLIM_HTMLTKNZ_MODE_NORMAL);
	self->fModeTerminator = -1;
	self->fTableNests = 0;
	self->fPreNests = 0;
	self->fFormPix = slim_pix_nil;
	if (!TTextHTMLParser_OpenDocument(self))
		return SLIM_E_NOMEM;
	TTextHTMLParser_RestartPageMaker(self);
	TBrowserPane_ClearTitle(TTextHTMLParser_BrowserPane(self));
	self->fBase.fPageOutline->fContentLen = rewind_offset;
	if (!TContentReader_Rewind(&self->fBase.fContentReader.Base, 0)) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TTextHTMLParser_Rewind(TContentParser *in_self)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TNetDoc * netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = self->fBase.fPageOutline;
	THTMLElementInfo *info;
	slim_pix pix;
	slim_int type, err, rewind_offset, reader_offset;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_NOTIFYCHSET) {
		return TTextHTMLParser_RewindCharSet(self);
	}
	if (self->fRewindOffset < 0) {
		if (netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
			return TTextHTMLParser_RewindSpeculativeParse(self);
		}
		SLIM_ASSERT(self->fRewindOffset >= 0);
		return SLIM_E_GENERIC;
	}
	SLIM_ASSERT(!(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML));
	rewind_offset = self->fRewindOffset;
	self->fRewindOffset = -1;
	info = TTextHTMLParser_ElementInfo(self);
	switch (info->fBase.fID) {
	case SLIM_TKID_HTEL_title:
		SLIM_TRACE();
		/* Empty data of text nodes */
		pix = TPageOutline_FirstChild(outline, self->fWriterPix);
		while (pix != slim_pix_nil) {
			type = TPageOutline_ItemTypeID(outline, pix);
			switch (type) {
			case SLIM_OUTLINE_TYPEID_TEXT:
				err = TNetDoc_ModifyTextData(netdoc, pix, SLIM_T(""), 0, slim_nil);
				if (err != SLIM_E_OK)
					return err;
				break;
			}
			pix = TPageOutline_NextItem(outline, pix);
		}
		/* Close title element. */
		if (!TTextHTMLParser_CloseTITLE(self, info, self->fWriterPix))
			return SLIM_E_NOMEM;
		if (!TTextHTMLParser_CloseInHEAD(self, self->fWriterPix))
			return SLIM_E_NOMEM;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	reader_offset = rewind_offset - self->fBase.fPageOutline->fContentLen + self->fBase.fContentReader.Base.fOffset;
	self->fBase.fPageOutline->fContentLen = rewind_offset;
	if (!TContentReader_Rewind(&self->fBase.fContentReader.Base, reader_offset)) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TextHTMLParser_ContentRead(TContent in_content, void *in_data, slim_int *inout_len,
						   slim_int in_offset, slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_arg;
	TPageOutline *outline;
	slim_int len1, len2, err;
	slim_char *html;
	slim_int content_len;
	slim_bool ok;

	/* pre-allocate content string */
	outline = self->fBase.fPageOutline;
	content_len = slim_vhandle_size(TContent_Content(in_content));
	ok = TContentString_Extend(&outline->fContentString, content_len);
	if (!ok) {
		return SLIM_POLL_ERROR;
	}

	html = in_data;
	len1 = *inout_len;
	SLIM_LOG_FUNCENTER(TContentParser, Parse, self, ("len1=%d, in_eod=%d (TextHTMLParser_ContentRead)", len1, in_eod));
	err = TContentParser_Parse((TContentParser*)self, html, len1,
		html + self->fBase.fContentReader.Text.fWrittenLength, in_charset, in_eod, &len2);
	SLIM_LOG_FUNCEXIT(("ret=%d, rlen=%d", err, len2));
	if (len2 < 0){
		TTextHTMLParser_DoCloseAll(self);
		*inout_len = 0;
		return SLIM_POLL_ERROR;
	}
	*inout_len = len2;
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_NOTIFYCHSET){
		return SLIM_POLL_CONTINUE;
	}
	if (in_eod && len1 == len2 && !(self->fBase.fNetDoc->fFlag & (SLIM_NETDOC_SCRIPT_RUNNING|SLIM_NETDOC_SPECULATIVE_PARSE))){
		if (self->fRewindOffset >= 0) {
			self->fBase.fNetDoc->fFlag |= SLIM_NETDOC_REWIND;
			return SLIM_POLL_CONTINUE;
		}
		TTextHTMLParser_DoCloseAll(self);
/* SLIM_D(TPageOutline_DebugDump(self->fBase.fPageOutline)); */
		return SLIM_POLL_DONE;
	}else{
		return SLIM_POLL_CONTINUE;
	}
}

slim_int
TTextHTMLParser_RewindOutlineFlag(TTextHTMLParser *self)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix state_pix;
	slim_int rewind_outline_flag;
	TTextHTMLParserProgressState_Script *state;

	SLIM_ASSERT(!(self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL));
	SLIM_ASSERT(self->fScriptStatePix != slim_pix_nil);

	state_pix = self->fScriptStatePix;
	state = TPageOutline_LocateItem(outline, state_pix);
	rewind_outline_flag = state->fOutlineFlag;
	TPageOutline_UnlocateItem(outline, state_pix);
	return rewind_outline_flag;
}

static slim_pix
TPageOutline_FindHTMLFrameSetElement2(TPageOutline *self)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int tkid;

	pix = TPageOutline_FindHTMLHeadElement(self);
	if (pix) {
		pix = TPageOutline_NextItem(self, pix);
		while(pix) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_frameset)
				break;
			pix = TPageOutline_NextItem(self, pix);
		}
	}
	return pix;
}

static void
TTextHTMLParser_RewindFrameSet(TTextHTMLParser *self)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix pix;
	TOutlineItem *item;
	THTMLBox *box;
	TxxMLInfo *info;

	pix = TPageOutline_FindHTMLFrameSetElement2(outline);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TPageOutline_LocateItem(outline, pix);
	box = (THTMLBox *)item;
	if (box->uFrameSetElement.fPageFrameSet) {
		/* delete */
	}
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
	SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo(item) == SLIM_TOKEN_HTEL_frameset);
	TOutlineNameID_Tidy(&item->uElement.fNameID);
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&item->uElement.fNameID, info, (TToken *)SLIM_TOKEN_HTEL_body);
	TPageOutline_UnlocateItem(outline, pix);

}

static slim_int
TTextHTMLParser_Rewind2(TTextHTMLParser *self, slim_pix in_rewind_pix, slim_int in_rewind_dir)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix state_pix;
	slim_int spec_flag, close_offset, reader_offset, rewind_outline_flag;
	TTextHTMLParserProgressState_Script *state;

	SLIM_ASSERT(!(self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL));
	SLIM_ASSERT(self->fScriptStatePix != slim_pix_nil);

	spec_flag = self->fFlag;
	state_pix = self->fScriptStatePix;
	state = TPageOutline_LocateItem(outline, state_pix);
	TTextHTMLParser_RestoreProgressState(self, &state->fBase);
	close_offset = state->fCloseOffset;
	rewind_outline_flag = state->fOutlineFlag;
	TPageOutline_UnlocateItem(outline, state_pix);

	if ((spec_flag & SLIM_HTML_PARSER_FLAG_FRAME) && ((self->fFlag & (SLIM_HTML_PARSER_FLAG_INBODY|SLIM_HTML_PARSER_FLAG_VISUALCONTENT)) == SLIM_HTML_PARSER_FLAG_INBODY)) {
		/* rewind frameset to implicit body */
		TTextHTMLParser_RewindFrameSet(self);
	}
	if (rewind_outline_flag & SLIM_OUTLINE_DOCTREEREADY) {
		outline->fFlag |= SLIM_OUTLINE_DOCTREEREADY;
	} else {
		outline->fFlag &= ~SLIM_OUTLINE_DOCTREEREADY;
	}
	if (rewind_outline_flag & SLIM_OUTLINE_HTMLBODYREPLACED) {
		outline->fFlag |= SLIM_OUTLINE_HTMLBODYREPLACED;
	} else {
		outline->fFlag &= ~SLIM_OUTLINE_HTMLBODYREPLACED;
	}
	TPageOutline_SetUnreadable(outline, self->fWriterPix, SLIM_UP);
	TTextHTMLParser_EndSpeculativeParse(self, in_rewind_pix);

	reader_offset = close_offset - self->fBase.fPageOutline->fContentLen + self->fBase.fContentReader.Base.fOffset;
	self->fBase.fPageOutline->fContentLen = close_offset;
	if (!TContentReader_Rewind(&self->fBase.fContentReader.Base, reader_offset)) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TTextHTMLParser_RewindSpeculativeParse(TTextHTMLParser *self)
{
	TBrowserPane *pane;
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	slim_pix rewind_pix;
	slim_int rewind_dir, err;

	SLIM_ASSERT(netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE);

	/* get prev item */
	SLIM_ASSERT(outline->fDOMUnreadableDir == SLIM_DOWN);
	rewind_pix = TPageOutline_PrevItem(outline, outline->fDOMUnreadablePix);
	rewind_dir = SLIM_UP;
	if (rewind_pix == slim_pix_nil) {
		rewind_pix = TPageOutline_ParentItem(outline, outline->fDOMUnreadablePix);
		rewind_dir = SLIM_DOWN;
	}
	SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), rewind_pix));

	pane = netdoc->fNetDocChain->fPane;
	if (pane) {
		/* rewind htmlpagemaker */
		THTMLPageMaker *html_pmaker;
		slim_int rewind_outline_flag;

		TPageEditor_AbortFormat(TBrowserPane_PageEditor(pane), TBrowserPane_PageEditor(pane)->fContextRoot);
		html_pmaker = &pane->fPageMakerStore.uHTMLPageMaker;
		rewind_outline_flag = TTextHTMLParser_RewindOutlineFlag(self);
		THTMLPageMaker_RewindState2(html_pmaker, &html_pmaker->fPrimaryState, rewind_outline_flag, rewind_pix, rewind_dir);
	}
	err = TNetDoc_RewindNode(netdoc, rewind_pix, rewind_dir);
	/* rewind parser */
	SLIM_ASSERT(!(netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE));
	err = TTextHTMLParser_Rewind2(self, rewind_pix, rewind_dir);
	return err;
}

void
TTextHTMLParser_InitCDATAFormatter(TContentParser *base)
{
	slim_int i;
	TCDATAFormatter_SetParseReferenceProc(&base->fCDATAFormatter, TTextHTMLParser_ParseReference);
	for(i=0; i < SLIM_CDATAFMT_CASEs; i++){
		TCDATAFormatter_AddFlag(&base->fCDATAFormatter, i, SLIM_CDATAFORMAT_FLAG_AsWindows1252);
	}
}

static slim_bool
TTextHTMLParser_Init(TContentParser *in_self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TTextHTMLParserClass *myclass = (TTextHTMLParserClass *)in_class;
	slim_int type;

	self->fFlag = SLIM_FLAG_NONE;
	self->fModeTerminator = -1;
	self->fTableNests = 0;
	self->fPreNests = 0;
	self->fFormPix = slim_pix_nil;
	self->fPartialRoot = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	TTextHTMLParser_MakePreFetcherInvalid(self);
#endif

	/* HTML/XHTML can use DOM methods */
	in_netdoc->fFlag |= (SLIM_NETDOC_DOMHTML_SUPPORTED | SLIM_NETDOC_DOM_SUPPORTED);

	type = TContent_ContentType(in_content);
	if (MIMEInfo_IDIsXML(TContent_MIMEInfoClass(in_content), type) && type != SLIM_MIME_APPLICATION_XHTMLMP) {
		if (myclass->fFlag & SLIM_HTML_PARSER_CLASS_FLAG_ALLOW_XHTML)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_IS_XHTML;
		if (myclass->fFlag & SLIM_HTML_PARSER_CLASS_FLAG_USE_NAMESPACE)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_USE_NAMESPACE;
	} else if (TBrowserPane_XHTMLForcedWithNS(TTextHTMLParser_BrowserPane(self))) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_USE_NAMESPACE;
	}

	if(!TTokenizer_Init(&self->fTokenizer.fBase.fBase, &myclass->fTokenizerClass->fBase.fBase))
		return slim_false;

	if(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML){
		THTMLTokenizer_SetFlag(&self->fTokenizer, SLIM_xxMLTKNZ_FLAG_AS_XML);
	}
	THTMLTokenHandler_Initialize(&self->fTokenHandler, &myclass->fTokenHandlerClass);
	TReader_Initialize(&self->fReader, &self->fTokenizer.fBase.fBase, &self->fTokenHandler.fBase, (slim_opaque)self);
	TReaderInput_Initialize(&self->fInput, slim_nil, 0, SLIM_CHARSET_UNKNOWN, slim_false);
	if(!THTMLAttrBuilder_Init(&self->fAttrBuilder, &TTextHTMLParser_Class(self)->fAttrBuilderClass, self->fBase.fDefaultSchema, (slim_opaque)self)){
		TTokenizer_Tidy(&self->fTokenizer.fBase.fBase);
		return slim_false;
	}
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML) {
		TTextHTMLParser_SetDocTypeMode(self, SLIM_HTML_PARSER_MODE_FULL_STANDARDS);
	} else {
		TTextHTMLParser_SetDocTypeMode(self, SLIM_HTML_PARSER_MODE_QUIRKS);
	}
	if (myclass->fFlag & SLIM_HTML_PARSER_CLASS_FLAG_ENABLE_SPECULATIVE_PARSE) {
		self->fFlag |= SLIM_HTML_PARSER_FLAG_ENABLE_SPECULATIVE_PARSE;
	}
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML) {
		/* DOMXHTML methods used by XHTML only */
		in_netdoc->fFlag |= SLIM_NETDOC_DOMXHTML_SUPPORTED;
		if (myclass->fFlag & SLIM_HTML_PARSER_CLASS_FLAG_ENABLE_XHTML_DOCWRITE) {
			in_netdoc->fFlag |= SLIM_NETDOC_DOCWRITE_SUPPORTED;
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_ENABLE_SPECULATIVE_PARSE;
		} else {
			in_netdoc->fFlag &= ~SLIM_NETDOC_DOCWRITE_SUPPORTED;
		}
	} else {
		in_netdoc->fFlag &= ~SLIM_NETDOC_DOMXHTML_SUPPORTED;
		in_netdoc->fFlag |= SLIM_NETDOC_DOCWRITE_SUPPORTED;
	}
	return slim_true;
}

void
TTextHTMLParser_Tidy(TContentParser *in_self)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;

	if (in_self->fFlag & SLIM_CONTPARSER_STARTED) {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_NOTIFYCHSET;
		self->fRewindOffset = -1;
		THTMLAttrBuilder_Tidy(&self->fAttrBuilder);
		TTextHTMLParser_TidyPrefixMapping(self);
		self->fScriptStatePix = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
		if (TTextHTMLParser_IsPreFetcherValid(self)) {
			THTMLInclPreFetcher_Finalize(&self->fInclPreFetcher);
		}
#endif
	}
	/* tidy() function of derived type of TContentParser() should set fClass to nil */
	self->fBase.fClass = slim_nil;
}

slim_bool
TTextHTMLParser_Start(TContentParser *in_self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc,
	TPageOutline *in_outline, slim_bool in_restart)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	TTextHTMLParserClass *classe = (TTextHTMLParserClass *)in_class;
	slim_bool ok;
#endif

	if(!TTextHTMLParser_Init(in_self, in_class, in_content, in_netdoc, in_outline))
		return slim_false;

#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	if (TTextHTMLParser_IsPreFetchInclusionEnabled(self)) {
		ok = THTMLInclPreFetcher_Initialize(&self->fInclPreFetcher, &classe->fURLExtractorClass, in_self);
		if (!ok) {
			TTextHTMLParser_Tidy(in_self);
			return slim_false;
		}
		THTMLInclPreFetcher_ReflectWindowSetting(&self->fInclPreFetcher, TBrowserPane_BrowserWindow(TContentParser_BrowserPane(in_self)));
	}
#endif

	TContentReader_SetReadProc(&in_self->fContentReader.Base, TextHTMLParser_ContentRead, (slim_opaque)self);

	if (!TTextHTMLParser_OpenDocument(self)){
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
		if (TTextHTMLParser_IsPreFetcherValid(self)) {
			THTMLInclPreFetcher_Finalize(&self->fInclPreFetcher);
		}
#endif
		TTextHTMLParser_Tidy(in_self);
		return slim_false;
	}

	return slim_true;
}

TxxMLSchema *
TTextHTMLParser_SelectDefaultSchema(TContentParser *self, slim_int in_ml_id, TxxMLSchema *in_schema)
{
	TxxMLSchema *schema;

	switch (in_ml_id) {
	case SLIM_xxML_HTML:
	case SLIM_xxML_XHTML:
	case SLIM_xxML_ANON:
		schema = TContentParser_FindSchemaBySchemaID(self, SLIM_xxMLSCHEMA_HTML);
		break;
	default:
		schema = TContentParser_FindInfoByID(self, in_ml_id)->fDefaultSchema;
		break;
	}
	return schema;
}

void
TTextHTMLParser_TidyForRestart(TContentParser *in_self)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;

	if (in_self->fFlag & SLIM_CONTPARSER_STARTED) {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_NOTIFYCHSET;
		self->fRewindOffset = -1;
		THTMLAttrBuilder_Tidy(&self->fAttrBuilder);
		TTextHTMLParser_TidyPrefixMapping(self);
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
		if (TTextHTMLParser_IsPreFetcherValid(self)) {
			THTMLInclPreFetcher_Finalize(&self->fInclPreFetcher);
		}
#endif
	}
}

slim_int
TTextHTMLParser_Progress(TContentParser *in_self)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TNetDoc *netdoc = in_self->fNetDoc;
	TPageDepot *depot;
	slim_int poll;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	slim_int pf_poll;
#endif

	depot = TTextHTMLParser_PageDepot(self);
	if (TPageDepot_IsWaitForReplyStartScript(depot))
		return SLIM_POLL_CONTINUE;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	if (TTextHTMLParser_IsPreFetcherValid(self)) {
		pf_poll = THTMLInclPreFetcher_Progress(&self->fInclPreFetcher);
	} else {
		pf_poll = SLIM_POLL_DONE;
	}
#endif
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	poll = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));

	if (netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
		if (!(netdoc->fFlag & SLIM_NETDOC_SCRIPT_RUNNING)) {
			TPageOutline *outline;
			THTMLBox_ScriptElement *script;
			TOutlineItem *item;
			THTMLElementInfo *info;
			slim_pix done_pix, pix;
			slim_int done_dir, dir;
			TPageOutlineTraverse trav;
			outline = TNetDoc_PageOutline(netdoc);
			if (self->fScriptStatePix != slim_pix_nil) {
				TPageOutline_RemoveItem(outline, self->fScriptStatePix);
				self->fScriptStatePix = slim_pix_nil;
			}
			TPageOutlineTraverse_Initialize(&trav, outline->fDOMUnreadablePix, outline->fDOMUnreadableDir);
			pix = TPageOutline_LastChild(outline, self->fWriterPix);
			if (pix == slim_pix_nil) {
				done_pix = self->fWriterPix;
				done_dir = SLIM_DOWN;
			} else {
				done_pix = pix;
				done_dir = SLIM_UP;
			}
			for(;;) {
				if (netdoc->fFlag & SLIM_NETDOC_SCRIPT_RUNNING) {
					break;
				}
				if (TPageOutlineTraverse_Visited(&trav, TPageOutline_Root(outline), SLIM_UP)) {
					SLIM_ASSERT(slim_false);
					TTextHTMLParser_EndSpeculativeParse(self, outline->fDOMUnreadablePix);
					break;
				}
				if (TPageOutlineTraverse_Visited(&trav, done_pix, done_dir)) {
					TTextHTMLParser_EndSpeculativeParse(self, outline->fDOMUnreadablePix);
					break;
				}
				TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
				if (dir == SLIM_UP) {
					item = TPageOutline_LockItem(outline, pix);
					info = TOutlineItem_GetHTMLElementInfo(item);
					switch(info->fBase.fID) {
					case SLIM_TKID_HTEL_script:
						script = (THTMLBox_ScriptElement *)item;
						if (!(script->fScriptFlag & SLIM_HTMLBOX_SCRIPT_FLAG_DELAYEDSTART)) {
							break;
						}
						if (TTextHTMLParser_CheckPostSetLocation(self)) {
							TPageOutline_UnlockItem(outline, pix);
							return poll;
						}
						if (!TTextHTMLParser_CloseSCRIPT(self, pix)) {
							TPageOutline_UnlockItem(outline, pix);
							return SLIM_POLL_ERROR;
						}
						if (netdoc->fFlag & SLIM_NETDOC_SCRIPT_RUNNING) {
							TTextHTMLParser_PrepareDelayedScriptStart(self, pix);
						}
						script->fScriptFlag &= ~SLIM_HTMLBOX_SCRIPT_FLAG_DELAYEDSTART;
						break;
					}
					TPageOutline_UnlockItem(outline, pix);
				}
			}
		}
	}
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	if (poll == SLIM_POLL_DONE && pf_poll == SLIM_POLL_CONTINUE)
		poll = pf_poll;
#endif
	return poll;
}

static void
TTextHTMLParser_AbortSpeculativeParse(TTextHTMLParser *self)
{
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline;

	if (netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
		outline = TNetDoc_PageOutline(netdoc);
		TTextHTMLParser_EndSpeculativeParse(self, outline->fDOMUnreadablePix);
	}
}

static void
TTextHTMLParser_Abort(TContentParser *in_self)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;

	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_NOTIFYCHSET;
	self->fRewindOffset = -1;
	TNetDoc_TidyScript(self->fBase.fNetDoc);
	TTextHTMLParser_AbortSpeculativeParse(self);
	TTextHTMLParser_DoCloseAll(self);
}

/* throw SLIM_E_INVAL, SLIM_E_NOMEM */
static slim_int
TTextHTMLParser_CreateElement(TContentParser *in_self, slim_char *in_tag, slim_int in_len, slim_int in_charset,
	slim_pix *out_pix)
{
	TxxMLElementInfo *eleminfo;
	slim_pix pix;
	TOutlineNameID nameid;
	TPageOutline *outline;
	TxxMLInfo *mlinfo;

	eleminfo = TContentParser_FindElementInfoBySS(in_self, slim_nil, in_tag, in_len);
	if (eleminfo == slim_nil)
		return SLIM_E_INVAL;

	outline = in_self->fPageOutline;
	if (eleminfo->fBase.fID != SLIM_TKID_xxMLEL_UNKNOWN) {
		mlinfo = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
		TOutlineNameID_TK_Init(&nameid, mlinfo, &eleminfo->fBase);
	} else {
		mlinfo = &outline->fClass->fSchemaStore->fAnonInfo;
		if (!TOutlineNameID_FS_Init(&nameid, mlinfo, in_tag, in_len)) {
			return SLIM_E_NOMEM;
		}
	}
	pix = TPageOutline_NewElement(outline, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	TPageOutline_ChainChildLast(outline, outline->fUnchainRoot, pix);
	*out_pix = pix;
	if (TxxMLInfo_IsHTML(mlinfo) && eleminfo->fBase.fID == SLIM_TKID_HTEL_form) {
		pix = TPageOutline_NewHTMLLeafElement(outline, SLIM_TOKEN_HTEL__end_form, slim_pix_nil, -1);
		if (pix == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
		TPageOutline_ChainChildLast(outline, *out_pix, pix);
	}

	return SLIM_E_OK;
}

slim_int
TTextHTMLParser_InsertBeforeNode(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_before_this,
								 slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	TPageOutline *outline = in_self->fPageOutline;
	slim_int err;

	/* check IsWaitForMutation */
	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	if (in_before_this == slim_pix_nil) {
		/* special case */
		TPageOutline_PrepareHTMLAppendChild(outline, in_parent_pix, &in_parent_pix, &in_before_this);
	}
	err = TNetDoc_CheckInsertBefore(netdoc, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;

	SII_ASSERT(TNetDoc_BrowserPane(netdoc) != slim_nil);
	/* When this assertion is violated, you should add to call PageDepot_NotifyMutation(). */

	return TNetDoc_DoChainChildBefore(netdoc, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix);
}

slim_int
TTextHTMLParser_ReplaceChildNode(TContentParser *in_self, slim_pix in_parent_pix,
								 slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	slim_int err;

	/* check IsWaitForMutation */
	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckReplaceChild(netdoc, in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;

	SII_ASSERT(TNetDoc_BrowserPane(netdoc) != slim_nil);
	/* When this assertion is violated, you should add to call PageDepot_NotifyMutation(). */

	err = TNetDoc_DoChainChildBefore(netdoc, in_parent_pix, in_old_pix, in_child_start_pix, in_child_end_pix);
	if (err != SLIM_E_OK)
		return err;
	return TNetDoc_DoUnchainTree(netdoc, in_old_pix, in_old_pix);
}

slim_int
TTextHTMLParser_RemoveChildNode(TContentParser *in_self, slim_pix in_parent_pix,
								slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	slim_int err;

	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckRemoveChild(netdoc, in_parent_pix, in_child_start_pix, in_child_end_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;

	SII_ASSERT(TNetDoc_BrowserPane(netdoc) != slim_nil);
	/* When this assertion is violated, you should add to call PageDepot_NotifyMutation(). */

	return TNetDoc_DoUnchainTree(netdoc, in_child_start_pix, in_child_end_pix);
}

slim_int
TTextHTMLParser_ReplaceElement(TContentParser *in_self, slim_pix in_parent_pix,
							   slim_int in_replace_type, slim_pix in_partial_root_pix,
							   slim_opaque in_requester)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	TPageOutline *outline = in_self->fPageOutline;
	slim_int err;
	slim_pix start_pix, end_pix;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
	if (!in_partial_root_pix) {
		return SLIM_E_GENERIC;
	}
#endif
	start_pix = TPageOutline_FirstChild(outline, in_partial_root_pix);
	end_pix = TPageOutline_LastChild(outline, in_partial_root_pix);
	err = TNetDoc_DoReplaceElement(netdoc, in_parent_pix, in_replace_type, start_pix, end_pix);
	if (err != SLIM_E_OK)
		return err;
	if (in_partial_root_pix)
		TPageOutline_DeleteNode(outline, in_partial_root_pix);
	return SLIM_E_OK;
}

slim_int
TTextHTMLParser_InsertElement(TContentParser *in_self, slim_pix in_parent_pix, slim_int in_replace_type,
	slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	slim_int err;

	/* check IsWaitForMutation */
	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	/* Ugh!: form element */
	err = TNetDoc_CheckInsertBefore(netdoc, in_parent_pix, slim_pix_nil, in_child_start_pix, in_child_end_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	return TNetDoc_DoReplaceElement(netdoc, in_parent_pix, in_replace_type, in_child_start_pix, in_child_end_pix);
}

slim_int
TTextHTMLParser_QueryUnchain(TContentParser *in_self, TInvokerInfo *in_invoker, slim_pix in_pix)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TNetDoc *netdoc = in_self->fNetDoc;
	TPageOutline *outline = in_self->fPageOutline;
	slim_pix pix;
	slim_int dir, cmp;
	TOutlineItem *item;

	if (!(outline->fFlag & SLIM_OUTLINE_CLOSEDOCUMENT)) {
		if (netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
			TPageOutline_DOMUnreadable(outline, &pix, &dir);
			cmp = TPageOutline_NodeCmp(outline, pix, dir, in_pix, SLIM_UP);
			if (cmp == SLIM_NODE_CMP_DIFFERENT_TREE || cmp == SLIM_NODE_CMP_FOLLOWING) {
				/* (in_pix, UP) is following to unreadble */
			} else {
				SLIM_DP(("TTextHTMLParser_QueryUnchain: rewind"));
				netdoc->fFlag |= SLIM_NETDOC_REWIND;
				return SLIM_E_WOULDBLOCK;
			}
		}
		if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL) {
			if (TPageOutline_IsAncestorOf(outline, in_pix, self->fSaveStorage.fWriterPix)) {
				return SLIM_E_INVAL;
			}
		} else {
			if (TPageOutline_IsAncestorOf(outline, in_pix, self->fWriterPix)) {
				return SLIM_E_INVAL;
			}
		}
	}
	item = TPageOutline_LocateItem(outline, in_pix);
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT) {
		TPageOutline_UnlocateItem(outline, in_pix);
		return SLIM_E_INVAL;
	}
	TPageOutline_UnlocateItem(outline, in_pix);
	return SLIM_E_OK;
}

slim_int
TTextHTMLParser_NotifyUnchain(TContentParser *in_self, slim_pix in_pix)
{
#ifdef SLIM_CONFIG_DEBUG
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TNetDoc *netdoc = in_self->fNetDoc;
#endif
	TPageOutline *outline = in_self->fPageOutline;
	slim_pix pix;

	if (outline->fFlag & SLIM_OUTLINE_CLOSEDOCUMENT) {
		/* parser done */
		return SLIM_E_OK;
	}
	if (TPageOutline_IsAncestorOf(outline, in_pix, outline->fUnreadablePix)) {
		SLIM_ASSERT(outline->fFlag & SLIM_OUTLINE_HOLD_UNREADABLE);
		pix = TPageOutline_NextItem(outline, in_pix);
		if (pix != slim_pix_nil) {
			TPageOutline_SetUnreadable(outline, pix, SLIM_DOWN);
		} else {
			pix = TPageOutline_ParentItem(outline, in_pix);
			SLIM_ASSERT(pix != slim_pix_nil);
			TPageOutline_SetUnreadable(outline, pix, SLIM_UP);
		}
	}
	SLIM_ASSERT(!(TPageOutline_IsAncestorOf(outline, in_pix, self->fWriterPix)));
	SLIM_ASSERT(SLIM_IF_THEN((self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL), !(TPageOutline_IsAncestorOf(outline, in_pix, self->fSaveStorage.fWriterPix))));
	SLIM_ASSERT(SLIM_IF_THEN((netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE), !(TPageOutline_IsAncestorOf(outline, in_pix, outline->fDOMUnreadablePix))));
	SLIM_ASSERT(!(TPageOutline_IsAncestorOf(outline, in_pix, outline->fUnreadablePix)));
	return SLIM_E_OK;
}

/* API */

void
TextHTMLParser_Initialize(TTextHTMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
						  TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
						  TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
						  THTMLTokenizerClass *in_tokenizer_class)
{
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);
	in_class->fBase.fStartProc = TTextHTMLParser_Start;
	in_class->fBase.fParseProc = TTextHTMLParser_Parse;
	in_class->fBase.fTidyProc = TTextHTMLParser_Tidy;
	in_class->fBase.fProgressProc = TTextHTMLParser_Progress;
	in_class->fBase.fAbortProc = TTextHTMLParser_Abort;
	in_class->fBase.fTidyForRestartProc = TTextHTMLParser_TidyForRestart;
	in_class->fBase.fRewindProc = TTextHTMLParser_Rewind;
	in_class->fBase.fInitCDATAFormatter = TTextHTMLParser_InitCDATAFormatter;
	in_class->fBase.fSelectDefaultSchema = TTextHTMLParser_SelectDefaultSchema;
	in_class->fBase.fStartPartialParseProc = TTextHTMLParser_StartPartialParse;
	in_class->fBase.fEndPartialParseProc = TTextHTMLParser_EndPartialParse;
	in_class->fBase.fCreateElementProc = TTextHTMLParser_CreateElement;
	in_class->fBase.fInsertBeforeNodeProc = TTextHTMLParser_InsertBeforeNode;
	in_class->fBase.fReplaceChildNodeProc = TTextHTMLParser_ReplaceChildNode;
	in_class->fBase.fRemoveChildNodeProc = TTextHTMLParser_RemoveChildNode;
	in_class->fBase.fReplaceElementProc = TTextHTMLParser_ReplaceElement;
	in_class->fBase.fInsertElementProc = TTextHTMLParser_InsertElement;
	in_class->fBase.fQueryUnchainProc = TTextHTMLParser_QueryUnchain;
	in_class->fBase.fNotifyUnchainProc = TTextHTMLParser_NotifyUnchain;
	in_class->fBase.fParseScriptProc = TTextHTMLParser_ParseScript;

	in_class->fTokenizerClass = in_tokenizer_class;
	in_class->fFlag = SLIM_FLAG_NONE;
#if 0
	in_class->fFlag |= SLIM_HTML_PARSER_CLASS_FLAG_ENABLE_SPECULATIVE_PARSE;
#endif
	HTMLTokenHandler_Initialize(&in_class->fTokenHandlerClass);
	/* restriction */
	HTMLAttrBuilder_Initialize(&in_class->fAttrBuilderClass, in_schema_store);
	in_class->fAttrBuilderClass.fReviseAttrs = slim_nil;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	HTMLURLExtractor_Initialize(&in_class->fURLExtractorClass, (TTextHTMLParserClass*)&in_class->fBase);
#endif
}

void
TextHTMLParser_Finalize(TTextHTMLParserClass *in_class)
{
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	HTMLURLExtractor_Finalize(&in_class->fURLExtractorClass);
#endif
}

/*
 * Util
 */
slim_bool
TTextHTMLParser_ParseReference(TCDATAFormatter *in_self, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int *out_code, slim_int in_flag)
{
	THTMLEntityInfo *info;

	if(in_s[0] == SLIM_C('#')) /* CharRef has been parsed by xxMLTokenizer_ParseReference */
		return slim_false;

	info = HTMLEntityInfo_CaseFindSS(in_s, in_len);
	if (info == slim_nil)
		return slim_false;
	if(!in_has_semicolon && !(info->fFlag & SLIM_HTMLENTITY_FLAG_NOSEMICOLON))
		return slim_false;
	*out_code = info->fCode;
	return slim_true;
}

slim_bool
TTextHTMLParser_PeekNextToken(TTextHTMLParser *self, TxxMLToken *out_next_token)
{
	slim_int err, offset;
	TReaderInput input;
	TxxMLToken *token;
	
	input = self->fInput;
	token = (TxxMLToken *)TTokenizer_CurrentToken(&self->fTokenizer.fBase.fBase);
	
	offset = token->fBase.fWhole.len + (token->fBase.fWhole.s - TReaderInput_String(&input));
	TReaderInput_Seek(&input, offset, SLIM_SEEK_SET);
	err = TxxMLTokenizer_PeekNextToken(&self->fTokenizer.fBase, &input, out_next_token);
	if(err != SLIM_TKNZ_E_DETERMINED)
		return slim_false;
	return slim_true;
}

/*
 * HTMLTokenHandler
 */

slim_int
TTextHTMLParser_HandleText(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_bool ok, only_white, pre;
	slim_split_ss ss;
	THTMLElementInfo *info;
	slim_int input_offset;

	if (THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_NORMAL) {
		pre = slim_true;
	} else if (self->fPreNests <= 0) {
		pre = slim_false;
	} else if (self->fTableNests <= 0) {
		pre = slim_true;
	} else {
		TTextHTMLParser_FindAncestorOrTable(self, SLIM_TOKEN_HTEL_pre, &info);
		pre = (info == SLIM_TOKEN_HTEL_pre);
	}

	SLIM_SPLIT_SS_SET(ss, in_token->u.Text.s, in_token->u.Text.len);
	slim_ss_skipwhite(&ss.s, &ss.len);
	only_white = (ss.len == 0);
	if(self->fFlag & (SLIM_HTML_PARSER_FLAG_OPENOMITWHITES|SLIM_HTML_PARSER_FLAG_CLOSEOMITWHITES)){
		if(!pre){
			if(only_white)
				return SLIM_TKHNDL_E_OK;
			in_token->u.Text = ss;
		}
		self->fFlag &= ~(SLIM_HTML_PARSER_FLAG_OPENOMITWHITES|SLIM_HTML_PARSER_FLAG_CLOSEOMITWHITES);
	}else if(self->fFlag & SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE){
		if(in_token->u.Text.len > 1 && in_token->u.Text.s[0] == 0x0D && in_token->u.Text.s[1] == 0x0A){
			SLIM_SS_FORWARD(in_token->u.Text.s, in_token->u.Text.len, 2);
		}else if(slim_iseol(in_token->u.Text.s[0])){
			SLIM_SS_INC(in_token->u.Text.s, in_token->u.Text.len);
		}
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE;
	}
				
	if(in_token->u.Text.len < 1)
		return SLIM_TKHNDL_E_OK;
	input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
	ok = TTextHTMLParser_PutTextNode(self, in_token->u.Text.s, in_token->u.Text.len, input_offset, in_token->fBase.fCharSet, only_white);
	return ok ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

slim_int
TTextHTMLParser_HandleStartTag(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_int offset;
	slim_bool ok;
	THTMLElementInfo *info;

	self->fFlag |= SLIM_HTML_PARSER_FLAG_ROOTELEMENTOPENED;

	if (!TxxMLInfo_IsHTML(TContentParser_FindInfoBySchema(&self->fBase, self->fElementSchema)))
		return SLIM_TKHNDL_E_OK;

	info = (THTMLElementInfo *)TTextHTMLParser_FindElementInfoBySS(self, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len);

	if (info
		&& !TBrowserPane_DisplayTable(TTextHTMLParser_BrowserPane(self))
		&& (info->fFlag & SLIM_HTELEM_PARSER_TABULAR)) {
		if(info != SLIM_TOKEN_HTEL_script) /* Ugh! why does script tag have this flag? */
			info = slim_nil;
	}
	if(!info){
		return SLIM_TKHNDL_E_OK;
	}
	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE;

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
	ok = TTextHTMLParser_DoOpenElement(self, info, in_token, in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len,
		offset, in_token->fBase.fCharSet);
	if(!ok)
		return SLIM_TKHNDL_E_NOMEM;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE){
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
		if(info->fFlag & SLIM_HTELEM_PARSER_OPENOMITWHITES)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_OPENOMITWHITES;
		if(info->fFlag & SLIM_HTELEM_PARSER_OPENOMITNEWLINE)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE;
	}
	return SLIM_TKHNDL_E_OK;
}

slim_int
TTextHTMLParser_HandleEndTag(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_bool ok;
	THTMLElementInfo *info;

	if (!TxxMLInfo_IsHTML(TContentParser_FindInfoBySchema(&self->fBase, self->fElementSchema)))
		return SLIM_TKHNDL_E_OK;

	info = (THTMLElementInfo *)TTextHTMLParser_FindElementInfoBySS(self, in_token->u.Tag.fName.s, in_token->u.Tag.fName.len);
	/* if mode is not normal and close tag is not terminator, treat the close tag as text */
	if(THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_NORMAL &&
	   (!info || info->fBase.fID != self->fModeTerminator)){
		in_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
		in_token->u.Text = in_token->fBase.fWhole;
		return TTextHTMLParser_HandleText(self, in_token);
	}
	if(!info){
		return SLIM_TKHNDL_E_OK;
	}
	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE;

	ok = TTextHTMLParser_DoCloseElement(self, info, in_token);
	if(!ok)
		return SLIM_TKHNDL_E_NOMEM;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE){
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
		if(info->fFlag & SLIM_HTELEM_PARSER_CLOSEOMITWHITES)
			self->fFlag |= SLIM_HTML_PARSER_FLAG_CLOSEOMITWHITES;
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_bool
TTextHTMLParser_WriteCDSect(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix pix;
	slim_int mode, flag;
	THTMLElementInfo *info;

	/* Need to preserve all the formats inside the CDATASection */
	/* This is a workaround that set different flag values corresponding to the parent element.
	   The correct way is to set SLIM_OUTLINE_TEXTFLAG_PRE for all conditions.
	   Then modify the wordwrap routine to handle the formats correctly. */
	flag = SLIM_OUTLINE_TEXTFLAG_NONE;
	mode = THTMLTokenizer_Mode(&self->fTokenizer);
	info = TTextHTMLParser_ElementInfo(self);
	if (info == SLIM_TOKEN_HTEL_title) {
		flag |= SLIM_OUTLINE_TEXTFLAG_PRE;
	} else if (mode == SLIM_HTMLTKNZ_MODE_SCRIPT) {
		flag |= SLIM_OUTLINE_TEXTFLAG_PRE;
	} else if (mode != SLIM_HTMLTKNZ_MODE_NORMAL) {
		flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
	} else if (self->fPreNests <= 0) {
		/* noop */
	} else if (self->fTableNests <= 0) {
		flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
	} else {
		TTextHTMLParser_FindAncestorOrTable(self, SLIM_TOKEN_HTEL_pre, &info);
		if (info == SLIM_TOKEN_HTEL_pre) {
			flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
		}
	}
	if (mode == SLIM_HTMLTKNZ_MODE_CDATA)
		flag |= SLIM_OUTLINE_TEXTFLAG_CDATA;

	pix = TPageOutline_AppendCDATASection(self->fBase.fPageOutline, self->fWriterPix, in_s, in_len, flag, in_input_offset);
	if (pix == slim_pix_nil) {
		return slim_false;
	}
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL))) {
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
	}
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL) {
		return slim_true;
	}
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

slim_int
TTextHTMLParser_HandleCDSect(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_int input_offset;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_INIFRAME) {
		return SLIM_TKHNDL_E_OK;
	}
	if ((THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_NORMAL) &&
		!(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML)) {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
		in_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
		in_token->u.Text = in_token->fBase.fWhole;
		return TTextHTMLParser_HandleText(self, in_token);
	} else {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE;
		input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
		if (!TTextHTMLParser_WriteCDSect(self, in_token->u.CDSect.s, in_token->u.CDSect.len, input_offset)) {
			return SLIM_TKHNDL_E_NOMEM;
		}
		return SLIM_TKHNDL_E_OK;
	}
}

static slim_int
TextHTMLParser_DetermineHTMLQuirksMode(slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[5];
	slim_bool url, xhtml, transitional, known_pid_label;
	slim_int q, version;

	SLIM_ASSERT(in_len >= 10);	/* "<!DOCTYPE>" */
	SLIM_ASSERT(slim_ss_iprefix_cs(in_s, in_len, SLIM_T("<!DOCTYPE")) && in_s[in_len - 1] == '>');

	version = -1; url = xhtml = transitional = slim_false;
	in_s += 9; in_len -= 10;	/* trim "<!DOCTYPE" and ">" */
	for (;;){
		slim_ss_skipwhite(&in_s, &in_len);
		if (in_len == 0)
			break;
		if (in_s[0] == '"' || in_s[0] == '\''){
			q = in_s[0];
			SLIM_SPLIT_SS_SET(ss[0], in_s + 1, in_len - 1);
			if (!slim_splbefore_char(&ss[0], q))
				break;
			if (slim_splbefore_istr(&ss[1], SLIM_T("http://"))){
				url = slim_true;
			}else{
				/* Code below is very tricky. It depends on the behavior of slim_splafter_istr() which returns false */
				if (slim_splafter_istr(&ss[2], SLIM_T(" xhtml"))){
					xhtml = known_pid_label = slim_true;
				}else{
					ss[2] = ss[3];
					known_pid_label = slim_splafter_istr(&ss[2], SLIM_T(" html"));
				}
				if (known_pid_label && ss[3].len != 0){
					slim_splbefore_char(&ss[2], '/');
					if (ss[3].len == 0){
						version = 0;
					}else if (slim_iswhite(ss[3].s[0])){
						for (;;){
							if (!slim_spltoken_delim_ctype(&ss[3], SLIM_CLIB_CTYPE_WHITE))
								break;
							if (slim_isdigit(ss[4].s[0])){
								version = slim_ss_atoui(ss[4].s, ss[4].len, slim_nil, slim_nil);
							}else if (slim_ss_istreq_ss(ss[4].s, ss[4].len, SLIM_T("transitional"), 12)
								|| slim_ss_istreq_ss(ss[4].s, ss[4].len, SLIM_T("frameset"), 8)){
								transitional = slim_true;
							}
						}
					}
				}
			}
			in_s = ss[0].s + 1; in_len = ss[0].len - 1;
		}else{
			while (in_len != 0 && !slim_iswhite(in_s[0])){
				SLIM_SS_INC(in_s, in_len);
			}
			if (in_len == 0)
				break;
		}
	}

	if (xhtml){
		if (transitional)
			return SLIM_HTML_PARSER_MODE_ALMOST_STANDARDS;
		else
			return SLIM_HTML_PARSER_MODE_FULL_STANDARDS;
	}else if (version == 4){
		if (transitional){
			if (url)
				return SLIM_HTML_PARSER_MODE_ALMOST_STANDARDS;
			else
				return SLIM_HTML_PARSER_MODE_QUIRKS;
		}else{
			return SLIM_HTML_PARSER_MODE_FULL_STANDARDS;
		}
	}else if (version == -1){
#ifdef STB_PATCHES_248
		return SLIM_HTML_PARSER_MODE_FULL_STANDARDS;
#else
		return SLIM_HTML_PARSER_MODE_QUIRKS;
#endif
	}else{
		return SLIM_HTML_PARSER_MODE_QUIRKS;
	}
}

slim_int
TTextHTMLParser_HandleDTD(TTextHTMLParser *self, TxxMLToken *in_token)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_int mode, err;

	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_ROOTELEMENTOPENED)
		return SLIM_TKHNDL_E_OK;
	mode = TextHTMLParser_DetermineHTMLQuirksMode(in_token->fBase.fWhole.s, in_token->fBase.fWhole.len);
	TTextHTMLParser_SetDocTypeMode(self, mode);
	err = TPageOutline_SetDocType(outline,
		&in_token->u.DTD.fName, &in_token->u.DTD.fPublic, &in_token->u.DTD.fSystem);
	return (err != SLIM_E_NOMEM) ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

static slim_bool
TTextHTMLParser_WriteComment(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix pix;

	pix = TPageOutline_AppendComment(self->fBase.fPageOutline, self->fWriterPix, in_s, in_len, in_input_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)))
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return slim_true;
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

slim_int
TTextHTMLParser_HandleComment(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_int input_offset;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_INIFRAME) {
		return SLIM_TKHNDL_E_OK;
	}
	if ((THTMLTokenizer_Mode(&self->fTokenizer) != SLIM_HTMLTKNZ_MODE_NORMAL) &&
		!(self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML)) {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
		in_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
		in_token->u.Text = in_token->fBase.fWhole;
		return TTextHTMLParser_HandleText(self, in_token);
	} else {
		self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE;
		input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
		if (!TTextHTMLParser_WriteComment(self, in_token->u.Comment.s, in_token->u.Comment.len, input_offset)) {
			return SLIM_TKHNDL_E_NOMEM;
		}
		return SLIM_TKHNDL_E_OK;
	}
}

static slim_pix
TTextHTMLParser_WritePI(TTextHTMLParser *self, slim_char *in_target_s, slim_int in_target_len, slim_char *in_data_s, slim_int in_data_len, slim_int in_input_offset)
{
	slim_pix pix;

	pix = TPageOutline_AppendPI(self->fBase.fPageOutline, self->fWriterPix, in_target_s, in_target_len, in_data_s, in_data_len, in_input_offset);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	if (!(self->fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)))
		TPageOutline_SetUnreadable(self->fBase.fPageOutline, pix, SLIM_UP);
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_PARTIAL)
		return pix;
	if (!TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_PI_PARSE, pix))
		return slim_pix_nil;
	return pix;
}

slim_int
TTextHTMLParser_HandlePI(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_bool is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);
	slim_pix pi_pix;
	slim_int input_offset;

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_INIFRAME) {
		return SLIM_TKHNDL_E_OK;
	}
	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
	if (is_strict_mode ? slim_ss_streq_ss(in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, SLIM_T("xml"), 3) : slim_ss_istreq_ss(in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, SLIM_T("xml"), 3)) {
		TTextHTMLParser_HandleXMLDecl(self, in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len,
			in_token->u.PI.fData.s, in_token->u.PI.fData.len, in_token->fBase.fCharSet);
		return SLIM_TKHNDL_E_OK;
	}

	if (self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML) {
		input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
		pi_pix = TTextHTMLParser_WritePI(self, in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, in_token->u.PI.fData.s, in_token->u.PI.fData.len, input_offset);
		if (pi_pix == slim_pix_nil)
			return SLIM_TKHNDL_E_NOMEM;
	} else {
		pi_pix = slim_pix_nil;
	}
	if (self->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML) {
		if(is_strict_mode ? slim_ss_prefix_ss(in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, SLIM_T("xml"), 3) : slim_ss_iprefix_ss(in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, SLIM_T("xml"), 3)){
			if(is_strict_mode ? slim_ss_streq_ss(in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, SLIM_T("xml-stylesheet"), 14) : slim_ss_istreq_ss(in_token->u.PI.fTarget.s, in_token->u.PI.fTarget.len, SLIM_T("xml-stylesheet"), 14)){
				TTextHTMLParser_HandleXMLStyleSheet(self, pi_pix,
					in_token->u.PI.fData.s, in_token->u.PI.fData.len, in_token->fBase.fCharSet);
			}
		}
	}
	return SLIM_TKHNDL_E_OK;
}

slim_int
TTextHTMLParser_HandleReference(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_bool has_semicolon, ok, found;
	slim_char buf[32]; /* Ugh! */
	slim_int len, buf_len = 32, code, err, input_offset;

	self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
	
	has_semicolon = (in_token->fBase.fWhole.s[in_token->fBase.fWhole.len -1] == SLIM_C(';'));
	found = TContentParser_ParseReference(&self->fBase, in_token->u.Ref.s, in_token->u.Ref.len, has_semicolon, &code,
		SLIM_CDATAFMT_CASE_PRESERVE);
	if (found){
		if (code == 0xA0){
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
			input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
			err = TTextHTMLParser_PreparePutText(self, input_offset, slim_false);
			if (err)
				return (err == -1) ? SLIM_TKHNDL_E_NOMEM : SLIM_TKHNDL_E_OK;
			ok = TTextHTMLParser_WriteNBSP(self, SLIM_T(" "), 1, input_offset);
			return ok ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
		}else if (code == 0xAD){
			self->fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
			input_offset = TContentParser_OffsetOfOutlineContent(&self->fBase, in_token->fBase.fWhole.s);
			err = TTextHTMLParser_PreparePutText(self, input_offset, slim_false);
			if (err)
				return (err == -1) ? SLIM_TKHNDL_E_NOMEM : SLIM_TKHNDL_E_OK;
			ok = TTextHTMLParser_WriteSHY(self, SLIM_T("-"), 1, input_offset);
			return ok ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
		}
	}

	len = TContentParser_ResolveReference(&self->fBase, slim_nil, in_token->u.Ref.s, in_token->u.Ref.len, has_semicolon, TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter), SLIM_CDATAFMT_CASE_PRESERVE);
	if(len < 0 || len > buf_len)
		goto as_text;

	len = TContentParser_ResolveReference(&self->fBase, buf, in_token->u.Ref.s, in_token->u.Ref.len, has_semicolon, TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter), SLIM_CDATAFMT_CASE_PRESERVE);

	in_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
	in_token->u.Text.s = buf;
	in_token->u.Text.len = len;
	return TTextHTMLParser_HandleText(self, in_token);

as_text:
	in_token->fBase.fType = SLIM_xxMLTOKEN_TYPE_Text;
	in_token->u.Text = in_token->fBase.fWhole;
	return TTextHTMLParser_HandleText(self, in_token);
}

#define SLIM_NSMAPITEM_FLAG_DETERMINE 0x00000001

struct TPageOutline_NSMapItem_ {
	slim_int fFlag;
	TFixedString fPrefix;
	TFixedString fURI;
	slim_pix fPix;
};
typedef struct TPageOutline_NSMapItem_ TPageOutline_NSMapItem;

static slim_pix
TPageOutline_NewNSMapItem(TPageOutline *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_pix in_pix)
{
	TFixedString prefix, uri;
	slim_pix pix;
	TPageOutline_NSMapItem *item;

	prefix = FixedString_NewSS(in_prefix->s, in_prefix->len);
	if (!prefix)
		return slim_pix_nil;
	uri = FixedString_NewSS(in_uri->s, in_uri->len);
	if (!uri) {
		TFixedString_Delete(prefix);
		return slim_pix_nil;
	}
	pix = TPageOutline_ZeroNewItem(self, sizeof(TPageOutline_NSMapItem));
	if (!pix) {
		TFixedString_Delete(prefix);
		TFixedString_Delete(uri);
		return pix;
	}
	item = TPageOutline_LocateItem(self, pix);
	item->fPrefix = prefix;
	item->fURI = uri;
	item->fPix = in_pix;
	TPageOutline_UnlocateItem(self, pix);
	return pix;
}

static void
TPageOutline_DeleteNSMapItem(TPageOutline *self, slim_pix in_pix)
{
	TPageOutline_NSMapItem *item;

	item = TPageOutline_LocateItem(self, in_pix);
	TFixedString_Delete(item->fPrefix);
	TFixedString_Delete(item->fURI);
	TPageOutline_UnlocateItem(self, in_pix);
	TPageOutline_RemoveItem(self, in_pix);
}

static slim_int
TTextHTMLParser_AppendNSMapItem(TTextHTMLParser *self, slim_split_ss *in_prefix, slim_split_ss *in_uri)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix map_pix;

	map_pix = TPageOutline_NewNSMapItem(outline, in_prefix, in_uri, self->fWriterPix);
	if (!map_pix)
		return SLIM_TKHNDL_E_NOMEM;
	TPageOutline_ChainChildFirst(outline, self->fNSMapRoot, map_pix);
	return SLIM_TKHNDL_E_OK;
}

static void
TTextHTMLParser_DetermineNSMapItem(TTextHTMLParser *self, slim_pix in_pix)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix pix;
	TPageOutline_NSMapItem *item;

	pix = TPageOutline_FirstChild(outline, self->fNSMapRoot);
	while(pix) {
		item = TPageOutline_LocateItem(outline, pix);
		if (!(item->fFlag & SLIM_NSMAPITEM_FLAG_DETERMINE)) {
			item->fFlag |= SLIM_NSMAPITEM_FLAG_DETERMINE;
			item->fPix = in_pix;
		}
		TPageOutline_UnlocateItem(outline, pix);
		pix = TPageOutline_NextItem(outline, pix);
	}
}

static void
TTextHTMLParser_RemoveNSMapItem(TTextHTMLParser *self, slim_pix in_pix)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix pix, next_pix;
	TPageOutline_NSMapItem *item;
	slim_bool remove;

	pix = TPageOutline_FirstChild(outline, self->fNSMapRoot);
	while(pix) {
		next_pix = TPageOutline_NextItem(outline, pix);
		item = TPageOutline_LocateItem(outline, pix);
		remove = (item->fPix == in_pix);
		TPageOutline_UnlocateItem(outline, pix);
		if (remove)
			TPageOutline_DeleteNSMapItem(outline, pix);
		pix = next_pix;
	}
}

static slim_bool
TTextHTMLParser_InitPrefixMapping(TTextHTMLParser *self)
{
	TPageOutline *outline = self->fBase.fPageOutline;

	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE))
		return slim_true;
	self->fNSMapRoot = TPageOutline_NewItem(outline, 1);
	if (!self->fNSMapRoot)
		return slim_false;
	return slim_true;
}

static void
TTextHTMLParser_TidyPrefixMapping(TTextHTMLParser *self)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix pix, next_pix;

	if (!(self->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE))
		return;
	if (!self->fNSMapRoot)
		return;
	pix = TPageOutline_FirstChild(outline, self->fNSMapRoot);
	while(pix) {
		next_pix = TPageOutline_NextItem(outline, pix);
		TPageOutline_DeleteNSMapItem(outline, pix);
		pix = next_pix;
	}
	TPageOutline_RemoveItem(outline, self->fNSMapRoot);
	self->fNSMapRoot = slim_pix_nil;
}

static TFixedString
TTextHTMLParser_FindURIOfPrefix(TTextHTMLParser *self, slim_split_ss *in_prefix)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix pix;
	TPageOutline_NSMapItem *item;
	TFixedString uri;
	slim_bool is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);

	pix = TPageOutline_FirstChild(outline, self->fNSMapRoot);
	while(pix) {
		item = TPageOutline_LocateItem(outline, pix);
		if (is_strict_mode ? TFixedString_EqualSS(item->fPrefix, in_prefix->s, in_prefix->len) : TFixedString_IEqualSS(item->fPrefix, in_prefix->s, in_prefix->len)) {
			uri = item->fURI;
			TPageOutline_UnlocateItem(outline, pix);
			return uri;
		}
		TPageOutline_UnlocateItem(outline, pix);
		pix = TPageOutline_NextItem(outline, pix);
	}
	return slim_nil;
}

static slim_int
TTextHTMLParser_StartPrefixMapping(TTextHTMLParser *self, slim_char *in_attr, slim_int in_len)
{
	slim_int errflag, errcode, err;
	slim_split_ss ss[3], ns_prefix;
	slim_int tokenizer_flag = self->fTokenizer.fBase.fFlag;
	slim_bool is_strict_mode = xxMLTokenizer_IsStrict(self->fTokenizer.fBase.fFlag);

	SLIM_SPLIT_SS_SET(ss[0], in_attr, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	while (ss[0].len > 0){
		if(xxMLTokenizer_SplitAttribute(ss, slim_true, tokenizer_flag, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
			break;
		if(is_strict_mode ? slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns")) : slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns"))){
			ns_prefix.s = slim_nil;
			ns_prefix.len = 0;
		}else if(is_strict_mode ? slim_ss_prefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:")) : slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:"))){
			ns_prefix.s = ss[2].s + 6;
			ns_prefix.len = ss[2].len - 6;
		}else
			continue;
		err = TTextHTMLParser_AppendNSMapItem(self, &ns_prefix, &ss[1]);
		if(err != SLIM_TKHNDL_E_OK)
			return err;
	}
	return SLIM_TKHNDL_E_OK;
}

static void
TTextHTMLParser_ParseQName(TTextHTMLParser *self, slim_char *in_s, slim_int in_len,
						   TFixedString *out_uri, slim_split_ss *out_localname)
{
	slim_split_ss ss[2];
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if(!slim_splboth_char(ss, SLIM_C(':'))){
		/* default namespace */
		ss[0] = ss[1];
		ss[1].len = 0;
	}
	*out_localname = ss[0];
	*out_uri = TTextHTMLParser_FindURIOfPrefix(self, &ss[1]);
}

static void
TTextHTMLParser_ParseAttrQName(TTextHTMLParser *self, slim_char *in_s, slim_int in_len,
							   TFixedString *out_uri, slim_split_ss *out_localname)
{
	slim_split_ss ss[2];
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splboth_char(ss, SLIM_C(':'))) {
		/* global attribute */
		*out_localname = ss[0];
		*out_uri = TTextHTMLParser_FindURIOfPrefix(self, &ss[1]);
	} else {
		/* local attribute */
		*out_localname = ss[1];
		*out_uri = slim_nil;
	}
}

static void
TTextHTMLParser_SplitQName(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_bool in_attr,
						   TxxMLSchema **out_schema, slim_split_ss *out_localname)
{
	TxxMLSchema *schema;
	TxxMLInfo *info;
	TFixedString uri;
	slim_int len;

	if (in_attr)
		TTextHTMLParser_ParseAttrQName(self, in_s, in_len, &uri, out_localname);
	else
		TTextHTMLParser_ParseQName(self, in_s, in_len, &uri, out_localname);

	schema = slim_nil;
	if (uri) {
		len = TFixedString_Length(uri);
		if (len > 0) {
			schema = TContentParser_FindSchemaByNameSpace(&self->fBase, TFixedString_Locate(uri), len);
			TFixedString_Unlocate(uri);
		}
	}
	if (schema == slim_nil) {
		*out_schema = slim_nil;
	} else if (self->fBase.fClass->fSelectDefaultSchema) {
		*out_schema = (*self->fBase.fClass->fSelectDefaultSchema)(&self->fBase, schema->fxxMLID, schema);
	} else {
		info = TContentParser_FindInfoBySchema(&self->fBase, schema);
		*out_schema = info->fDefaultSchema;
	}
}

slim_int
THTMLAttrBuilder_AddItemNSByX(THTMLAttrBuilder *self, TxxMLSchema *in_attr_schema, slim_char *in_s, slim_int in_len_or_tkid, slim_char *in_val, slim_int in_len)
{
	TTempHTMLAttrItem new_item;
	slim_int index, flag;
	TxxMLInfo *info;
	TxxMLAttrInfo *attr_info;
	slim_bool use_fs = slim_false;

	if (in_s != slim_nil) {
		attr_info = TxxMLSchema_FindAttrByIDSS(in_attr_schema, SLIM_TKID_xxMLEL_ANON, in_s, in_len_or_tkid);
	} else {
		attr_info = TxxMLSchema_FindAttrByIDID(in_attr_schema, SLIM_TKID_xxMLEL_ANON, in_len_or_tkid);
		if (attr_info == slim_nil) {
			return THTMLAttrBuilder_Items(self);
		}
	}
	info = TxxMLSchemaStore_FindInfoBySchema(self->fClass->fSchemaStore, in_attr_schema);
	if (attr_info == slim_nil || attr_info->fBase.fID == SLIM_TKID_HTAT_UNKNOWN) {
		if (in_s != slim_nil)
			use_fs = slim_true;
		flag = SLIM_FLAG_NONE;
	} else if (TxxMLInfo_IsHTML(info)) {
		if (!THTMLAttrBuilder_SetExistence(self, attr_info->fBase.fID))
			return SLIM_E_GENERIC;
		info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_HTML);
		switch (attr_info->fBase.fID) {
		case SLIM_TKID_HTAT_id:
			flag = SLIM_MLAT_FLAG_ID;
			break;
		case SLIM_TKID_HTAT_name:
			flag = SLIM_MLAT_FLAG_NAME;
			break;
		case SLIM_TKID_HTAT_class:
			flag = SLIM_MLAT_FLAG_CLASS;
			break;
		case SLIM_TKID_HTAT_style:
			flag = SLIM_MLAT_FLAG_STYLE;
			break;
		case SLIM_TKID_HTAT_lang:
			flag = SLIM_MLAT_FLAG_LANG;
			break;
		case SLIM_TKID_HTAT_title:
			flag = SLIM_MLAT_FLAG_TITLE;
			break;
		default:
			/* Ugh!: xml:id, xml:lang */
			flag = SLIM_FLAG_NONE;
			break;
		}
	} else {
		flag = SLIM_FLAG_NONE;
	}
	if (use_fs) {
		self->fHasFSItem = slim_true;
		if (!TOutlineNameID_FS_Init(&new_item.fNameID, &self->fClass->fSchemaStore->fAnonInfo, in_s, in_len_or_tkid))
			return SLIM_E_NOMEM;
	} else {
		TOutlineNameID_TK_Init(&new_item.fNameID, info, &attr_info->fBase);
	}
	new_item.fVal.s = in_val;
	new_item.fVal.len = in_len;
	new_item.fFlag = flag;
	index = TSpecFastArray_Append(&self->fAttrList, &new_item);
	if (index < 0) {
		TOutlineNameID_Tidy(&new_item.fNameID);
		return SLIM_E_NOMEM;
	}
	return index;
}

slim_int
THTMLAttrBuilder_FindItemNSByX(THTMLAttrBuilder *self, TxxMLSchema *in_attr_schema,
	slim_char *in_s, slim_int in_len_or_tkid, slim_char **out_s, slim_int *out_len)
{
	TxxMLInfo *info;
	TTempHTMLAttrItem *item;
	slim_int i;
	slim_bool found = slim_false;

	info = TxxMLSchemaStore_FindInfoBySchema(self->fClass->fSchemaStore, in_attr_schema);
	if (TxxMLInfo_IsHTML(info) && !in_s && !THTMLAttrBuilder_CheckExistence(self, in_len_or_tkid))
		return -1;
	for(i=0; i<THTMLAttrBuilder_Items(self); i++){
		item = THTMLAttrBuilder_LocateItem(self, i);
		if(TOutlineNameID_MatchByX(&item->fNameID, in_s, in_len_or_tkid, in_attr_schema->fxxMLID, slim_false)){
			found = slim_true;
			if(out_s) *out_s = item->fVal.s;
			if(out_len) *out_len = item->fVal.len;
		}
		THTMLAttrBuilder_UnlocateItem(self, i);
		if(found)
			return i;
	}
	return -2;
}

slim_int
THTMLAttrBuilder_ReadAttrsNS(THTMLAttrBuilder *self, TxxMLSchema *in_elem_schema, TxxMLElementInfo *in_elem_info,
	slim_char *in_s, slim_int in_len, slim_int in_charset, TTextHTMLParser *in_parser)
{
	slim_int errflag, errcode, index, elem_id;
	slim_split_ss ss[3], localname;
	TxxMLSchema *attr_schema;
	TxxMLInfo *info;
	TxxMLAttrInfo *attr_info;
	slim_int tokenizer_flag = in_parser->fTokenizer.fBase.fFlag;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	info = TContentParser_FindInfoBySchema(&in_parser->fBase, in_elem_schema);
	while (ss[0].len > 0) {
		if (xxMLTokenizer_SplitAttribute(ss, slim_true, tokenizer_flag, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED) {
			break;
		}
		if (xxMLTokenizer_IsStrict(tokenizer_flag) ? (slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns")) || slim_ss_prefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:"))) : 
													(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns")) || slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_SS("xmlns:")))) {
			continue;
		}
		TTextHTMLParser_SplitQName(in_parser, ss[2].s, ss[2].len, slim_true, &attr_schema, &localname);
		if (!attr_schema)
			attr_schema = in_elem_schema;

		/* Ugh!: check info? */
		if (attr_schema == in_elem_schema && in_elem_info != slim_nil)
			elem_id = in_elem_info->fBase.fID;
		else
			elem_id = SLIM_TKID_xxMLEL_ANON;
		attr_info = TxxMLSchema_FindAttrByIDSS(attr_schema, elem_id, localname.s, localname.len);
		if (attr_info == slim_nil) {
			if (TxxMLInfo_IsHTML(info) && in_elem_info != slim_nil) {
				switch (in_elem_info->fBase.fID) {
				case SLIM_TKID_HTEL_embed:
				case SLIM_TKID_HTEL_object:
				case SLIM_TKID_HTEL_applet:
#ifdef SLIM_CONFIG_USE_CANVAS
				case SLIM_TKID_HTEL_canvas:
#endif /* SLIM_CONFIG_USE_CANVAS */
					break;
				default:
					continue;
				}
			} else {
				continue;
			}
		}
		if (attr_info != slim_nil && attr_info->fBase.fID != SLIM_TKID_HTAT_UNKNOWN) {
			index = THTMLAttrBuilder_AddItemNSByTKID(self, attr_schema, attr_info->fBase.fID, ss[1].s, ss[1].len);
		} else {
			index = THTMLAttrBuilder_AddItemNSBySS(self, attr_schema, localname.s, localname.len, ss[1].s, ss[1].len);
		}
		if (index == SLIM_E_NOMEM)
			return -1;
	}
	return THTMLAttrBuilder_Items(self);
}

static slim_int 
THTMLTokenHandler_HandleToken(TTokenHandler *base, TxxToken *in_token, slim_opaque in_user_data)
{
	TTextHTMLParser *parser = (TTextHTMLParser *)in_user_data;
	TxxMLToken token;
	slim_int err;
	TxxMLElementInfo *elem_info;
	TxxMLSchema *schema;
	TxxMLInfo *info;
	slim_pix parent_pix;
	TNetDoc *netdoc;
	TPageDepot *depot;

	netdoc = parser->fBase.fNetDoc;
	depot = TTextHTMLParser_PageDepot(parser);
	if (TPageDepot_IsWaitForReplyStartScript(depot))
		return SLIM_TKHNDL_E_WOULDBLOCK;
	if (!(netdoc->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE)) {
		if ((netdoc->fFlag & (SLIM_NETDOC_SCRIPT_RUNNING|SLIM_NETDOC_PARTIALPARSE)) == SLIM_NETDOC_SCRIPT_RUNNING) {
			if (parser->fBase.fExternalParsingContents < netdoc->fScriptDepth)
				return SLIM_TKHNDL_E_WOULDBLOCK;
		}
	}

	switch(in_token->fType){
	case SLIM_xxMLTOKEN_TYPE_StartTag:
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
		token = *((TxxMLToken *)in_token);
		parser->fElementSchema = parser->fBase.fDefaultSchema;
		if (parser->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE) {
			err = TTextHTMLParser_StartPrefixMapping(parser, token.u.Tag.fAttrs.s, token.u.Tag.fAttrs.len);
			if (err != SLIM_TKHNDL_E_OK)
				break;
			TTextHTMLParser_SplitQName(parser, token.u.Tag.fName.s, token.u.Tag.fName.len,
				slim_false, &schema, &token.u.Tag.fName);
			if (schema)
				parser->fElementSchema = schema;
			elem_info = TxxMLSchema_FindElementBySS(parser->fElementSchema, token.u.Tag.fName.s, token.u.Tag.fName.len);
			parent_pix = parser->fWriterPix;
			info = TContentParser_FindInfoBySchema(&parser->fBase, parser->fElementSchema);
			if (TxxMLInfo_IsHTML(info) && (elem_info != slim_nil)) {
				switch(elem_info->fBase.fID) {
				case SLIM_TKID_HTEL_html:
					parent_pix = TPageOutline_Root(parser->fBase.fPageOutline);
					break;
				case SLIM_TKID_HTEL_head:
				case SLIM_TKID_HTEL_body:
					parent_pix = TPageOutline_FindHTMLElement(parser->fBase.fPageOutline);
					SLIM_ASSERT(parent_pix != slim_pix_nil);
					break;
				}
			}
			TTextHTMLParser_DetermineNSMapItem(parser, parent_pix);
		}
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleStartTag){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleStartTag(parser, &token);
		}else{
			err = TTextHTMLParser_HandleStartTag(parser, &token);
		}
		if(in_token->fType == SLIM_xxMLTOKEN_TYPE_StartTag ||
			!(parser->fFlag & SLIM_HTML_PARSER_FLAG_IS_XHTML) ||
			parser->fFlag & SLIM_HTML_PARSER_FLAG_NOTIFYBREAK) {
			if (parser->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE)
				TTextHTMLParser_RemoveNSMapItem(parser, parser->fWriterPix);
			break;
		}
		/* fall through */
	case SLIM_xxMLTOKEN_TYPE_EndTag:
		token = *((TxxMLToken *)in_token);
		parser->fElementSchema = parser->fBase.fDefaultSchema;
		if (parser->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE) {
			TTextHTMLParser_SplitQName(parser, token.u.Tag.fName.s, token.u.Tag.fName.len,
				slim_false, &schema, &token.u.Tag.fName);
			if (schema)
				parser->fElementSchema = schema;
		}
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleEndTag){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleEndTag(parser, &token);
		}else{
			err = TTextHTMLParser_HandleEndTag(parser, &token);
		}
		if (parser->fFlag & SLIM_HTML_PARSER_FLAG_USE_NAMESPACE) {
			TTextHTMLParser_RemoveNSMapItem(parser, parser->fWriterPix);
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_Comment:
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleComment){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleComment(parser, (TxxMLToken *)in_token);
		}else{
			err = TTextHTMLParser_HandleComment(parser, (TxxMLToken *)in_token);
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_CDSect:
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleCDSect){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleCDSect(parser, (TxxMLToken *)in_token);
		}else{
			err = TTextHTMLParser_HandleCDSect(parser, (TxxMLToken *)in_token);
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_DTD:
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleDTD){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleDTD(parser, (TxxMLToken *)in_token);
		}else{
			err = TTextHTMLParser_HandleDTD(parser, (TxxMLToken *)in_token);
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_PI:
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandlePI){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandlePI(parser, (TxxMLToken *)in_token);
		}else{
			err = TTextHTMLParser_HandlePI(parser, (TxxMLToken *)in_token);
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_Reference:
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleReference){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleReference(parser, (TxxMLToken *)in_token);
		}else{
			err = TTextHTMLParser_HandleReference(parser, (TxxMLToken *)in_token);
		}
		break;
	case SLIM_xxMLTOKEN_TYPE_Text:
	default:
		if(TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleText){
			err = TTextHTMLParser_Class(parser)->fTokenHandlerClass.fHandleText(parser, (TxxMLToken *)in_token);
		}else{
			err = TTextHTMLParser_HandleText(parser, (TxxMLToken *)in_token);
		}
		break;
	}

	if(parser->fFlag & SLIM_HTML_PARSER_FLAG_NOTIFYBREAK){
		parser->fFlag &= ~SLIM_HTML_PARSER_FLAG_NOTIFYBREAK;
		if(err == SLIM_TKHNDL_E_OK)
			err = SLIM_TKHNDL_E_WOULDBLOCK;
	}
	return err;
}

void
THTMLTokenHandler_Initialize(THTMLTokenHandler *self, THTMLTokenHandlerClass *in_class)
{
	TTokenHandler_Initialize(&self->fBase, &in_class->fBase);
}

void
THTMLTokenHandler_Tidy(THTMLTokenHandler *self)
{

}

/* class method */
void
HTMLTokenHandler_Initialize(THTMLTokenHandlerClass *in_class)
{
	TokenHandler_Initialize(&in_class->fBase, THTMLTokenHandler_HandleToken);
	in_class->fHandleText = slim_nil;
	in_class->fHandleStartTag = slim_nil;
	in_class->fHandleEndTag = slim_nil;
	in_class->fHandleCDSect = slim_nil;
	in_class->fHandleDTD = slim_nil;
	in_class->fHandleComment = slim_nil;
	in_class->fHandlePI = slim_nil;
	in_class->fHandleReference = slim_nil;

}

void
HTMLTokenHandler_Finalize(THTMLTokenHandlerClass *in_class)
{
}

static void
TTextHTMLParser_SaveProgressState(TTextHTMLParser *self, TTextHTMLParserProgressState *out_state)
{
	out_state->fFlag = self->fFlag;
	out_state->fWriterPix = self->fWriterPix;
	out_state->fTokenizerMode = THTMLTokenizer_Mode(&self->fTokenizer);
	out_state->fModeTerminator = self->fModeTerminator;
	out_state->fTableNests = self->fTableNests;
	out_state->fPreNests = self->fPreNests;
	out_state->fFormPix = self->fFormPix;
	out_state->fRewindOffset = self->fRewindOffset;
}

static void
TTextHTMLParser_RestoreProgressState(TTextHTMLParser *self, TTextHTMLParserProgressState *in_state)
{
	self->fFlag = in_state->fFlag;
	self->fWriterPix = in_state->fWriterPix;
	THTMLTokenizer_SetMode(&self->fTokenizer, in_state->fTokenizerMode);
	self->fModeTerminator = in_state->fModeTerminator;
	self->fTableNests = in_state->fTableNests;
	self->fPreNests = in_state->fPreNests;
	self->fFormPix = in_state->fFormPix;
	self->fRewindOffset = in_state->fRewindOffset;
}

static void
TTextHTMLParser_SetTokenizerByParent(TTextHTMLParser *self, THTMLElementInfo *in_parent_elem_info, slim_bool in_text_mode)
{
	slim_int mode;

	if (in_text_mode) {
		mode = SLIM_HTMLTKNZ_MODE_PTEXT;
	} else {
		mode = SLIM_HTMLTKNZ_MODE_NORMAL;
		switch (in_parent_elem_info->fParserType) {
		case SLIM_HTELEM_PARSER_TITLE:
		case SLIM_HTELEM_PARSER_TEXTAREA:
			mode = SLIM_HTMLTKNZ_MODE_CDATA;
			break;
		case SLIM_HTELEM_PARSER_SCRIPT:
		case SLIM_HTELEM_PARSER_STYLE:
		case SLIM_HTELEM_PARSER_XMP:
		case SLIM_HTELEM_PARSER_DATAISLAND:
			mode = SLIM_HTMLTKNZ_MODE_SCRIPT;
			break;
#ifdef SLIM_CONFIG_DOM
		case SLIM_HTELEM_PARSER_NOSCRIPT:
			if ((TPageDepot_CheckStartScript(TTextHTMLParser_PageDepot(self)) == SLIM_E_OK) ||
				TBrowserPane_IgnoreNOSCRIPT(TTextHTMLParser_BrowserPane(self))) {
				mode = SLIM_HTMLTKNZ_MODE_SCRIPT;
			}
			break;
#endif
#ifdef SLIM_CONFIG_USE_NSPLUGIN
		case SLIM_HTELEM_PARSER_NOEMBED:
			if (TBrowserPane_EnableEmbed(TTextHTMLParser_BrowserPane(self))) {
				mode = SLIM_HTMLTKNZ_MODE_SCRIPT;
			}
			break;
#endif
		case SLIM_HTELEM_PARSER_NOFRAMES:
			if (TBrowserPane_EnableFrameSet(TTextHTMLParser_BrowserPane(self))) {
				mode = SLIM_HTMLTKNZ_MODE_SCRIPT;
			}
			break;
		case SLIM_HTELEM_PARSER_PLAINTEXT:
			mode = SLIM_HTMLTKNZ_MODE_PTEXT;
			break;
		default:
			break;
		}
	}
	THTMLTokenizer_SetMode(&self->fTokenizer, mode);
}

slim_int
TTextHTMLParser_StartPartialParse(TContentParser *in_self, slim_pix in_parent_pix, slim_bool in_text_mode)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_int flag;
	slim_pix pix;
	THTMLElementInfo *info;
	TOutlineItem *item;

	if (self->fPartialRoot != slim_pix_nil)
		return SLIM_E_WOULDBLOCK;
	item = TPageOutline_LocateItem(outline, in_parent_pix);
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT) {
		TPageOutline_UnlocateItem(outline, in_parent_pix);
		return SLIM_E_INVAL;
	}
	info = TOutlineItem_GetHTMLElementInfo(item);
	TPageOutline_UnlocateItem(outline, in_parent_pix);
	if (info->fBase.fID == SLIM_TKID_HTEL_html)
		return SLIM_E_INVAL;
	pix = TPageOutline_NewRoot(outline);
	if (!pix)
		return SLIM_E_NOMEM;
	TPageOutline_ChainChildLast(outline, outline->fUnchainRoot, pix);
	self->fPartialRoot = pix;
	flag = (self->fFlag & (SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME|SLIM_HTML_PARSER_FLAG_IS_XHTML|SLIM_HTML_PARSER_FLAG_USE_NAMESPACE));
	TTextHTMLParser_SaveProgressState(self, &self->fSaveStorage);
	self->fFlag = flag|SLIM_HTML_PARSER_FLAG_OPENHTML|SLIM_HTML_PARSER_FLAG_OPENHEAD|
		SLIM_HTML_PARSER_FLAG_INBODY|SLIM_HTML_PARSER_FLAG_VISUALCONTENT|SLIM_HTML_PARSER_FLAG_PARTIAL;
	/* Ugh!: check ancestor of in_parent_pix */
	TTextHTMLParser_SetTokenizerByParent(self, info, in_text_mode);
	self->fModeTerminator = -1;
	self->fTableNests = 0;
	self->fPreNests = 0;
	self->fFormPix = slim_pix_nil;
	self->fWriterPix = self->fPartialRoot;
	self->fRewindOffset = -1;
	SLIM_ASSERT(TPageOutline_FirstChild(outline, self->fPartialRoot) == slim_pix_nil);
	return SLIM_E_OK;
}

void
TTextHTMLParser_EndPartialParse(TContentParser *in_self, slim_int in_err, slim_pix *out_partial_root_pix)
{
	TTextHTMLParser *self = (TTextHTMLParser *)in_self;
	slim_int depth;
	slim_pix pix;
	TPageOutline *outline = self->fBase.fPageOutline;

	depth = 0;
	pix = self->fWriterPix;
	while(pix && pix != self->fPartialRoot) {
		depth++;
		pix = TPageOutline_ParentItem(outline, pix);
	}
	SLIM_ASSERT(pix != slim_pix_nil);
	TTextHTMLParser_DepthClose(self, depth);

	*out_partial_root_pix = self->fPartialRoot;
	self->fPartialRoot = slim_pix_nil;
	TTextHTMLParser_RestoreProgressState(self, &self->fSaveStorage);
}

/* object any parser */

static slim_bool
TObjectAnyParser_WriteElements(TObjectAnyParser *self, slim_int in_mimetype, slim_bool in_is_image)
{
	TPageOutline *outline;
	TOutlineAttributes *attr;
	TOutlineNameID name;
	THTMLElementInfo *elem;
	TxxMLInfo *info;
	TURLString url;
	slim_char *s, *mimetype;
	slim_int len;
	slim_pix attr_pix, elem_pix;
	slim_bool ok;

	/* write body */
	if (in_is_image) {
		ok = TTextHTMLParser_OpenBODY(&self->fBase, slim_nil, 0, -1);
	} else {
		ok = TTextHTMLParser_OpenBODY(&self->fBase,
			SLIM_T("scroll=no marginwidth=0 marginheight=0"), 38, -1);
	}
	if (!ok) {
		return slim_false;
	}

	/* write img/object */
	outline = self->fBase.fBase.fPageOutline;
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	url = TContent_URL(self->fBase.fBase.fContent);
	s = TURLString_Lock(url);
	len = TURLString_Length(url);
	if (in_is_image) {
		elem = SLIM_TOKEN_HTEL_img;
		attr_pix = TPageOutline_NewOutlineAttributes(outline);
		ok = (attr_pix != slim_pix_nil);
		if (attr_pix != slim_pix_nil) {
			attr = TPageOutline_LockItem(outline, attr_pix);
			TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_src);
			ok = TOutlineAttributes_AppendItem(attr, outline, &name, s, len, SLIM_FLAG_NONE);
			TPageOutline_UnlockItem(outline, attr_pix);
		} else {
			ok = slim_false;
		}
	} else {
		elem = SLIM_TOKEN_HTEL_object;
		mimetype = MIMEInfo_IDToCS(self->fBase.fBase.fClass->fMIMEInfoClass, in_mimetype);
		attr_pix = TPageOutline_NewOutlineAttributes(outline);
		ok = (attr_pix != slim_pix_nil);
		if (attr_pix != slim_pix_nil) {
			attr = TPageOutline_LockItem(outline, attr_pix);
			TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_width);
			ok = TOutlineAttributes_AppendItem(attr, outline, &name, SLIM_T("100%"), 4, SLIM_FLAG_NONE);
			TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_height);
			ok = ok && TOutlineAttributes_AppendItem(attr, outline, &name, SLIM_T("100%"), 4, SLIM_FLAG_NONE);
			TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_type);
			ok = ok && TOutlineAttributes_AppendItem(attr, outline, &name, mimetype, slim_strlen(mimetype), SLIM_FLAG_NONE);
			TOutlineNameID_TK_Init(&name, info, (TToken *)SLIM_TOKEN_HTAT_data);
			ok = ok && TOutlineAttributes_AppendItem(attr, outline, &name, s, len, SLIM_FLAG_NONE);
			TPageOutline_UnlockItem(outline, attr_pix);
		} else {
			ok = slim_false;
		}
	}
	if (ok) {
		elem_pix = TPageOutline_NewHTMLElement(outline, elem, attr_pix, -1);
		if (elem_pix != slim_pix_nil) {
			TPageOutline_ChainChildLast(outline, self->fBase.fWriterPix, elem_pix);
		} else {
			ok = slim_false;
		}
	}
	TURLString_Unlock(url);
	if (!ok)
		return slim_false;
	TTextHTMLParser_DoCloseAll(&self->fBase);
	return slim_true;
}

static slim_bool
TObjectAnyParser_Start(TContentParser *in_self, TContentParserClass *in_class, TContent in_content,
					   TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart)
{
	TObjectAnyParserClass *classe = (TObjectAnyParserClass *)in_class;
	TObjectAnyParser *self = (TObjectAnyParser *)in_self;
	TBrowserPane *pane;
	slim_int mimetype;
	slim_bool is_image, display;

	if (!TTextHTMLParser_Init(in_self, in_class, in_content, in_netdoc, in_outline))
		return slim_false;

	mimetype = TContent_ContentType(in_content);
	pane = TContentParser_BrowserPane(in_self);
	is_image = (PageDepot_FindImageDecoder(pane->fPageDepot.fClass, mimetype) != slim_nil);

	if (classe->fFlag & SLIM_OBJ_PARSER_FLAG_ABORT_UNDISP_CONTENT) {
		if (is_image)
			display = TBrowserPane_DisplayImage(pane);
		else
			display = TBrowserPane_EnableEmbed(pane);
		if (!display)
			TContent_Abort(in_content);
	}

	TI18NConverter_SetDeterminedCharSet(&in_self->fI18NConverter, SLIM_CHARSET_US_ASCII);
	self->fBase.fFlag |= SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME;
	if (!TTextHTMLParser_OpenDocument(&self->fBase)) {
		TTextHTMLParser_Tidy(in_self);
		return slim_false;
	}

	if (!TObjectAnyParser_WriteElements(self, mimetype, is_image)) {
		TTextHTMLParser_Tidy(in_self);
		return slim_false;
	}
	return slim_true; 
}

static slim_int
TObjectAnyParser_Progress(TContentParser *in_self)
{
	return SLIM_POLL_DONE;
}

void
ObjectAnyParser_Initialize(TObjectAnyParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
						   TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
						   TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
						   THTMLTokenizerClass *in_tokenizer_class)
{
	TextHTMLParser_Initialize(&in_class->fBase, in_scheme_class, in_cdatafmt_class,
		in_dtmn_class, in_schema_store, in_max_stay_time, in_tokenizer_class);
	in_class->fBase.fBase.fStartProc = TObjectAnyParser_Start;
	in_class->fBase.fBase.fProgressProc = TObjectAnyParser_Progress;
	in_class->fBase.fBase.fCreateElementProc = slim_nil;
	in_class->fBase.fBase.fInsertBeforeNodeProc = slim_nil;
	in_class->fBase.fBase.fReplaceChildNodeProc = slim_nil;
	in_class->fBase.fBase.fRemoveChildNodeProc = slim_nil;
	in_class->fBase.fBase.fReplaceElementProc = slim_nil;
	in_class->fBase.fBase.fInsertElementProc = slim_nil;
	in_class->fFlag = SLIM_FLAG_NONE;
}

void
ObjectAnyParser_Finalize(TObjectAnyParserClass *in_class)
{
}



