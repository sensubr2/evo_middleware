/*
	slim_parser_tinyhtml.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_TINYHTML

/*--------------------
	TinyHTML Schema
 --------------------*/

void
TTinyHTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_HTML,
		TTinyHTMLSchema_FindHTMLElementInfoByX, TTinyHTMLSchema_FindHTMLAttrInfoByX,
		slim_nil, slim_nil);
}

TxxMLElementInfo *
TTinyHTMLSchema_FindHTMLElementInfoByX(slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLElementInfo *info;

	info = THTMLSchema_DefaultFindHTMLElementInfoByX(in_s, in_len_or_id);
	if (info == slim_nil)
		return slim_nil;

	switch (info->fBase.fID) {
	case SLIM_TKID_HTEL_a:
	case SLIM_TKID_HTEL_b:
	case SLIM_TKID_HTEL_base:
	case SLIM_TKID_HTEL_body:
	case SLIM_TKID_HTEL_br:
	case SLIM_TKID_HTEL_button:
	case SLIM_TKID_HTEL_center:
	case SLIM_TKID_HTEL_dir:
	case SLIM_TKID_HTEL_div:
	case SLIM_TKID_HTEL_dl:
	case SLIM_TKID_HTEL_dd:
	case SLIM_TKID_HTEL_dt:
	case SLIM_TKID_HTEL_fieldset:
	case SLIM_TKID_HTEL_font:
	case SLIM_TKID_HTEL_form:
	case SLIM_TKID_HTEL__end_form:
	case SLIM_TKID_HTEL_frame:
	case SLIM_TKID_HTEL_frameset:
	case SLIM_TKID_HTEL_iframe:
	case SLIM_TKID_HTEL_h1:
	case SLIM_TKID_HTEL_h2:
	case SLIM_TKID_HTEL_h3:
	case SLIM_TKID_HTEL_h4:
	case SLIM_TKID_HTEL_h5:
	case SLIM_TKID_HTEL_h6:
	case SLIM_TKID_HTEL_head:
	case SLIM_TKID_HTEL_hr:
	case SLIM_TKID_HTEL_html:
	case SLIM_TKID_HTEL_i:
	case SLIM_TKID_HTEL_image:
	case SLIM_TKID_HTEL_img:
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_label:
	case SLIM_TKID_HTEL_li:
	case SLIM_TKID_HTEL_link:
	case SLIM_TKID_HTEL_menu:
	case SLIM_TKID_HTEL_meta:
	case SLIM_TKID_HTEL_nobr:
	case SLIM_TKID_HTEL_noembed:		
	case SLIM_TKID_HTEL_noframes:
	case SLIM_TKID_HTEL_noscript:
	case SLIM_TKID_HTEL_ol:
	case SLIM_TKID_HTEL_optgroup:
	case SLIM_TKID_HTEL_option:
	case SLIM_TKID_HTEL_p:
	case SLIM_TKID_HTEL_q:
	case SLIM_TKID_HTEL_s:
	case SLIM_TKID_HTEL_select:
	case SLIM_TKID_HTEL_style:
	case SLIM_TKID_HTEL_textarea:
	case SLIM_TKID_HTEL_tr:
	case SLIM_TKID_HTEL_th:
	case SLIM_TKID_HTEL_td:
	case SLIM_TKID_HTEL_title:
	case SLIM_TKID_HTEL_ul:
	case SLIM_TKID_HTEL_script:
	case SLIM_TKID_HTEL__x_caption:
	case SLIM_TKID_HTEL__x_td:
		break;
	default:
		info = slim_nil;
		break;
	}

	return info;
}

TxxMLAttrInfo *
TTinyHTMLSchema_FindHTMLAttrInfoByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, 
									slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLAttrInfo *info;

	info = THTMLSchema_DefaultFindHTMLAttrInfoByX(in_elem_s, in_elem_len_or_id, in_s, in_len_or_id);
	if (info == slim_nil)
		return slim_nil;

	switch(info->fBase.fID) {
	case SLIM_TKID_HTAT_accept_charset:
	case SLIM_TKID_HTAT_accept:
	case SLIM_TKID_HTAT_accesskey:
	case SLIM_TKID_HTAT_action:
	case SLIM_TKID_HTAT_alt:
	case SLIM_TKID_HTAT_border:
	case SLIM_TKID_HTAT_bordercolor:
	case SLIM_TKID_HTAT_charset:
	case SLIM_TKID_HTAT_checked:
	case SLIM_TKID_HTAT_cols:
	case SLIM_TKID_HTAT_content:
	case SLIM_TKID_HTAT_dir:
	case SLIM_TKID_HTAT_disabled:
	case SLIM_TKID_HTAT_enctype:
	case SLIM_TKID_HTAT_for:
	case SLIM_TKID_HTAT_frameborder:
	case SLIM_TKID_HTAT_height:
	case SLIM_TKID_HTAT_hidden:
	case SLIM_TKID_HTAT_href:
	case SLIM_TKID_HTAT_http_equiv:
	case SLIM_TKID_HTAT_id:
	case SLIM_TKID_HTAT_label:
	case SLIM_TKID_HTAT_lang:
	case SLIM_TKID_HTAT_language:
	case SLIM_TKID_HTAT_marginheight:
	case SLIM_TKID_HTAT_marginwidth:
	case SLIM_TKID_HTAT_maxlength:
	case SLIM_TKID_HTAT_media:
	case SLIM_TKID_HTAT_method:
	case SLIM_TKID_HTAT_multiple:
	case SLIM_TKID_HTAT_name:
	case SLIM_TKID_HTAT_noresize:
	case SLIM_TKID_HTAT_readonly:
	case SLIM_TKID_HTAT_rel:
	case SLIM_TKID_HTAT_rows:
	case SLIM_TKID_HTAT_scrolling:
	case SLIM_TKID_HTAT_selected:
	case SLIM_TKID_HTAT_size:
	case SLIM_TKID_HTAT_src:
	case SLIM_TKID_HTAT_start:
	case SLIM_TKID_HTAT_tabbable:
	case SLIM_TKID_HTAT_tabindex:
	case SLIM_TKID_HTAT_target:
	case SLIM_TKID_HTAT_title:
	case SLIM_TKID_HTAT_type:
	case SLIM_TKID_HTAT_value:
	case SLIM_TKID_HTAT_width:
	case SLIM_TKID_HTAT_wrap:
	case SLIM_TKID_HTAT_xmlns:
	case SLIM_TKID_HTAT_inputmode:
		break;
	default:
		info = slim_nil;
		break;
	}

	return info;
}

/*--------------------
	TinyXHTML Schema
 --------------------*/

void
TTinyXHTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_XHTML,
		TTinyHTMLSchema_FindHTMLElementInfoByX, TTinyHTMLSchema_FindHTMLAttrInfoByX,
		slim_nil, slim_nil);
	/* Ugh!: DefaultKnownNameSpace may be same as SLIM_xxMLSCHEMA_XHTML */
}

/*--------------------
	TinyHTML Parser
 --------------------*/

#define SLIM_TINYHTML_DEFAULT_ALT_TEXT_LIMIT	26
#define SLIM_TINYHTML_DEFAULT_SRC_TEXT_LIMIT	26

static TxxMLSchema *
TTinyHTMLParser_SelectDefaultSchema(TContentParser *self, slim_int in_ml_id, TxxMLSchema *in_schema)
{
	TxxMLSchema *schema;

	switch (in_ml_id) {
	case SLIM_xxML_HTML:
	case SLIM_xxML_XHTML:
	case SLIM_xxML_ANON:
		schema = TContentParser_FindSchemaBySchemaID(self, SLIM_xxMLSCHEMA_TINYHTML);
		break;
	default:
		schema = TContentParser_FindInfoByID(self, in_ml_id)->fDefaultSchema;
		break;
	}
	SLIM_ASSERT(schema != slim_nil);
	return schema;
}

#define TTinyHTMLParser_WriterPix(self)		((self)->fBase.fWriterPix)
#define TTinyHTMLParser_PageOutline(self)	((self)->fBase.fBase.fPageOutline)

static slim_int
TTinyHTMLParser_FindAncestor(TTinyHTMLParser *self, slim_int in_id)
{
	slim_pix pix;
	slim_int depth;
	TPageOutline *outline;
	TOutlineItem *item;
	THTMLElementInfo *info;

	SLIM_ASSERT(TTinyHTMLParser_WriterPix(self) != slim_pix_nil);

	depth = 1;
	pix = TTinyHTMLParser_WriterPix(self);
	outline = TTinyHTMLParser_PageOutline(self);

	while (pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(outline, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT) {
			info = slim_nil;
			depth = 0;
		} else {
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
			info = TOutlineItem_GetHTMLElementInfo(item);
		}
		TPageOutline_UnlocateItem(outline, pix);

		pix = TPageOutline_ParentItem(outline, pix);

		if (info == slim_nil || info->fBase.fID == in_id)
			break;

		depth++;
	}

	return depth;
}

#define TTinyHTMLParser_TokenizerMode(self)	(TxxMLTokenizer_Mode(&(self)->fBase.fTokenizer.fBase))

static slim_bool
TTinyHTMLParser_WriteText(TTinyHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_flag)
{
	slim_pix pix;
	TPageOutline *outline;

	outline = TTinyHTMLParser_PageOutline(self);

	pix = TPageOutline_AppendText(outline, self->fBase.fWriterPix, in_s, in_len, in_flag, -1);
	if (pix == slim_pix_nil)
		return slim_false;

	if ((self->fBase.fFlag & (SLIM_HTML_PARSER_FLAG_STOPREADABLE|SLIM_HTML_PARSER_FLAG_PARTIAL)) == 0)
		TPageOutline_SetUnreadable(outline, pix, SLIM_UP);

	return slim_true;
}

static slim_bool
TTinyHTMLParser_PutTextNode(TTinyHTMLParser *self, TString in_str)
{
	slim_char *str;
	slim_int len, mode, flag;
	slim_bool ok;

	mode = TTinyHTMLParser_TokenizerMode(self);

	flag = SLIM_OUTLINE_TEXTFLAG_NONE;
	if (mode != SLIM_HTMLTKNZ_MODE_NORMAL || self->fBase.fPreNests > 0)
		flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);
	if (mode == SLIM_HTMLTKNZ_MODE_CDATA)
		flag |= SLIM_OUTLINE_TEXTFLAG_CDATA;

	str = TString_Lock(in_str);
	len = TString_Length(in_str);
	ok = TTinyHTMLParser_WriteText(self, str, len, flag);
	TString_Unlock(in_str);

	return ok;
}

enum {
	SLIM_TINYHTML_MAKETEXTSTR_NONE = 0,
	SLIM_TINYHTML_MAKETEXTSTR_ALT,
	SLIM_TINYHTML_MAKETEXTSTR_SRC
};

static TString
TTinyHTMLParser_MakeTextString(TTinyHTMLParser *self, slim_int in_type, slim_split_ss *in_ss)
{
	TString str;
	TStringFormatCookie cookie;
	TTinyHTMLParserClass *parser_class;
	slim_split_ss url[SLIM_SPLITURL_SPLITS];

	/* prevent appending when frames - dangerous in Rapid-Rendering, 
		plus obviously unnecessary since TextBrowse doesnt support frames */
	if ((self->fBase.fFlag & SLIM_HTML_PARSER_FLAG_FRAME) != 0)
		return slim_nil;

	parser_class = (TTinyHTMLParserClass *)self->fBase.fBase.fClass;

	switch (in_type) {
	case SLIM_TINYHTML_MAKETEXTSTR_NONE:
		str = String_NewSS(SLIM_T(" "), 1);
		break;
	case SLIM_TINYHTML_MAKETEXTSTR_ALT:
		SLIM_ASSERT(in_ss->len > 0);
		str = String_NewCS(SLIM_T(""));
		if (str == slim_nil)
			break;

		TString_ContinueFormat(str, &cookie, 0);
		if (in_ss->len > parser_class->fAltTextLimit) {
			if (!TString_FormatSS(str, &cookie, SLIM_T(" "), 1))
				goto formatting_err;
			if (!TString_FormatSS(str, &cookie, in_ss->s, parser_class->fAltTextLimit))
				goto formatting_err;
			if (!TString_FormatSS(str, &cookie, SLIM_T("..."), 3))
				goto formatting_err;
			if (!TString_FormatSS(str, &cookie, SLIM_T(" "), 1))
				goto formatting_err;
		} else {
			if (!TString_FormatSS(str, &cookie, SLIM_T(" "), 1))
				goto formatting_err;
			if (!TString_FormatSS(str, &cookie, in_ss->s, in_ss->len))
				goto formatting_err;
			if (!TString_FormatSS(str, &cookie, SLIM_T(" "), 1))
				goto formatting_err;
		}
		TString_EndFormat(str, &cookie);
		break;
	case SLIM_TINYHTML_MAKETEXTSTR_SRC:
		SLIM_ASSERT(in_ss->len > 0);
		str = String_NewCS(SLIM_T(""));
		if (str == slim_nil)
			break;

		/* get filename. example "ddd" from "http://aaa/bbb/ccc/ddd.eee" */

		URLSchemeInfo_SplitURL(self->fBase.fBase.fClass->fURLSchemeInfoClass, in_ss->s, in_ss->len, url);
		slim_rsplbefore_char(&url[SLIM_SPLITURL_PATH], SLIM_C('/'));
		slim_rsplafter_char(&url[SLIM_SPLITURL_PATH + 1], SLIM_C('.'));

		TString_ContinueFormat(str, &cookie, 0);
		if (!TString_FormatCS(str, &cookie, SLIM_T("["))) 
			goto formatting_err;
		if (url[SLIM_SPLITURL_PATH + 1].len > parser_class->fSrcTextLimit) {
			if (!TString_FormatSS(str, &cookie, url[SLIM_SPLITURL_PATH + 1].s, parser_class->fSrcTextLimit))
				goto formatting_err;
			if (!TString_FormatSS(str, &cookie, SLIM_T("..."), 3))
				goto formatting_err;
		} else {
			if (!TString_FormatSS(str, &cookie, url[SLIM_SPLITURL_PATH + 1].s, url[SLIM_SPLITURL_PATH + 1].len))
				goto formatting_err;
		}
		if (!TString_FormatCS(str, &cookie, SLIM_T("]")))
			goto formatting_err;
		TString_EndFormat(str, &cookie);
		break;
	default:
		SLIM_ASSERT(slim_false);
		str = slim_nil;
		break;
	}

	return str;

formatting_err:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);

	return slim_nil;
}

#define TTinyHTMLParser_BaseFindElementInfo(self, token)		\
	((THTMLElementInfo *)TTextHTMLParser_FindElementInfoBySS(	\
							&(self)->fBase, (token)->u.Tag.fName.s, (token)->u.Tag.fName.len))

#define TTinyHTMLParser_BrowserPane(self)	(TTextHTMLParser_BrowserPane(&(self)->fBase))

static THTMLElementInfo *
TTinyHTMLParser_FindElementInfo(TTinyHTMLParser *self, TxxMLToken *in_token)
{
	THTMLElementInfo *info;

	SLIM_ASSERT(in_token != slim_nil);

	info = TTinyHTMLParser_BaseFindElementInfo(self, in_token);
	if (info == slim_nil)
		return slim_nil;

	if (!TBrowserPane_DisplayTable(TTinyHTMLParser_BrowserPane(self))
		&& (info->fFlag & SLIM_HTELEM_PARSER_TABULAR)) {
		if (info != SLIM_TOKEN_HTEL_script)	{
			/* Ugh!: why does script tag have this flag? */
			return slim_nil;
		}
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_HTEL_tr:
		info = (THTMLElementInfo *)THTMLSchema_DefaultFindHTMLElementInfoByX(SLIM_T("div"), 3);
		break;
	case SLIM_TKID_HTEL_td:
	case SLIM_TKID_HTEL_th:
		info = (THTMLElementInfo *)THTMLSchema_DefaultFindHTMLElementInfoByX(SLIM_T("span"), 4);
		break;
	default:
		break;
	}

	SLIM_ASSERT(info != slim_nil);

	return info;
}

static slim_int
TinyHTMLParser_ReviseINPUTAttrs(THTMLAttrBuilder *in_builder)
{
	slim_int attrs, index;
	slim_char *val_str;
	slim_int val_len;
	TBrowserPane *pane;

	attrs = THTMLAttrBuilder_Items(in_builder);

	pane = (TBrowserPane *)in_builder->fUserData;
	if (TBrowserPane_BrowsingMode(pane) == SLIM_BROWSER_SIMPLE_BROWSING_MODE)
		return attrs;

	/* check type */
	index = THTMLAttrBuilder_FindItemByTKID(in_builder, SLIM_TKID_HTAT_type, &val_str, &val_len);
	if (index >= 0 && val_str != slim_nil && slim_ss_istreq_ss(val_str, val_len, SLIM_T("image"), 5)) {
		/* type="image" ==> type="submit" */
		THTMLAttrBuilder_RemoveItem(in_builder, index);
		if (THTMLAttrBuilder_AddItemByTKID(in_builder, SLIM_TKID_HTAT_type, SLIM_T("submit"), 6) < 0)
			attrs--;
		index = THTMLAttrBuilder_FindItemByTKID(in_builder, SLIM_TKID_HTAT_alt, &val_str, &val_len);
		if (index >= 0 && val_str != slim_nil && val_len > 0) {
			index = THTMLAttrBuilder_FindItemByTKID(in_builder, SLIM_TKID_HTAT_value, slim_nil, slim_nil);
			if (index >= 0) {
				THTMLAttrBuilder_RemoveItem(in_builder, index);
				attrs--;
			}
			/* append alt-text as value-text */
			if (THTMLAttrBuilder_AddItemByTKID(in_builder, SLIM_TKID_HTAT_value, val_str, val_len) >= 0)
				attrs++;
		}
		/* Ugh!: usemap, ismap... */
	}

	return attrs;
}

static slim_int
TinyHTMLParser_ReviseAttrs(THTMLAttrBuilder *in_builder, THTMLElementInfo *in_info, slim_pix in_pix)
{
	slim_int attrs;

	switch (in_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
		attrs = TinyHTMLParser_ReviseINPUTAttrs(in_builder);;
		break;
	default:
		attrs = THTMLAttrBuilder_Items(in_builder);
		break;
	}

	return attrs;
}

#define TTinyHTMLParser_BaseDoOpenElement(self, info, token, offset)	\
	(TTextHTMLParser_DoOpenElement(										\
		&(self)->fBase, (info),	(token),								\
		(token)->u.Tag.fAttrs.s, (token)->u.Tag.fAttrs.len, (offset), (token)->fBase.fCharSet))

static slim_bool
TTinyHTMLParser_OpenIMG(TTinyHTMLParser *self, THTMLElementInfo *in_info, TxxMLToken *in_token, slim_int in_offset)
{
	slim_int type;
	slim_bool ok, found_alt, found_src;
	slim_split_ss attr_ss[SLIM_SPLIT_HTMLATTR_SPLITS];
	slim_split_ss alt_ss, src_ss, *str_ss;
	TString str;

	found_alt = found_src = slim_false;
	SLIM_SPLIT_SS_UNINITIALIZE(alt_ss);
	SLIM_SPLIT_SS_UNINITIALIZE(src_ss);

	slim_www_split_html_attr_first(in_token->u.Tag.fAttrs.s, in_token->u.Tag.fAttrs.len, attr_ss);
	while (slim_www_split_html_attr_next(attr_ss)) {
		if (slim_ss_istreq_ss(attr_ss[SLIM_SPLIT_HTMLATTR_NAME].s, attr_ss[SLIM_SPLIT_HTMLATTR_NAME].len, SLIM_T("alt"), 3)) {
			found_alt = slim_true;
			SLIM_SPLIT_SS_SET(alt_ss, attr_ss[SLIM_SPLIT_HTMLATTR_VALUE].s, attr_ss[SLIM_SPLIT_HTMLATTR_VALUE].len);
		} else if (slim_ss_istreq_ss(attr_ss[SLIM_SPLIT_HTMLATTR_NAME].s, attr_ss[SLIM_SPLIT_HTMLATTR_NAME].len, SLIM_T("src"), 3)) {
			found_src = slim_true;
			SLIM_SPLIT_SS_SET(src_ss, attr_ss[SLIM_SPLIT_HTMLATTR_VALUE].s, attr_ss[SLIM_SPLIT_HTMLATTR_VALUE].len);
		}  
	}

	if (found_alt && alt_ss.len > 0) {
		type = SLIM_TINYHTML_MAKETEXTSTR_ALT;
		str_ss = &alt_ss;
	} else if (found_src && src_ss.len > 0 && TTinyHTMLParser_FindAncestor(self, SLIM_TKID_HTEL_a) > 0) {
		type = SLIM_TINYHTML_MAKETEXTSTR_SRC;
		str_ss = &src_ss;
	} else {
		type = SLIM_TINYHTML_MAKETEXTSTR_NONE;
		str_ss = slim_nil;
	}

	str = TTinyHTMLParser_MakeTextString(self, type, str_ss);
	if (str == slim_nil)
		return slim_false;

	ok = TTinyHTMLParser_PutTextNode(self, str);
	TString_Delete(str);

	return ok;
}

static slim_bool
TTinyHTMLParser_OpenINPUT(TTinyHTMLParser *self, THTMLElementInfo *in_info, TxxMLToken *in_token, slim_int in_offset)
{
	/* Ugh!: translate <input type=image> -> <input type=submit> */
	return TTinyHTMLParser_BaseDoOpenElement(self, in_info, in_token, in_offset);
}

static slim_bool
TTinyHTMLParser_DoOpenElement(TTinyHTMLParser *self, THTMLElementInfo *in_info, TxxMLToken *in_token, slim_int in_offset)
{
	slim_bool ok;

	SLIM_ASSERT(in_info != slim_nil);
	SLIM_ASSERT(in_token != slim_nil);

	switch (in_info->fBase.fID) {
	case SLIM_TKID_HTEL_image:
	case SLIM_TKID_HTEL_img:
		ok = TTinyHTMLParser_OpenIMG(self, in_info, in_token, in_offset);
		break;
	case SLIM_TKID_HTEL_input:
		ok = TTinyHTMLParser_OpenINPUT(self, in_info, in_token, in_offset);
		break;
	default:
		ok = TTinyHTMLParser_BaseDoOpenElement(self, in_info, in_token, in_offset);
		break;
	}

	return ok;
}

static slim_int
TTinyHTMLParser_HandleStartTag(TTinyHTMLParser *self, TxxMLToken *in_token)
{
	slim_int offset;
	slim_bool ok;
	TBrowserPane *pane;
	THTMLElementInfo *info;

	SLIM_ASSERT(in_token != slim_nil);

	info = TTinyHTMLParser_FindElementInfo(self, in_token);
	if (info == slim_nil)
		return SLIM_TKHNDL_E_OK;

	pane = TContentParser_BrowserPane((TContentParser *)self);

	self->fBase.fFlag &= ~SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE;

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase.fBase, in_token->fBase.fWhole.s);

	switch (TBrowserPane_BrowsingMode(pane)) {
	case SLIM_BROWSER_TEXT_BROWSING_MODE:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BROWSER_RAPID_BROWSING_MODE:
#endif
		ok = TTinyHTMLParser_DoOpenElement(self, info, in_token, offset);
		break;
	case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		ok = TTinyHTMLParser_BaseDoOpenElement(self, info, in_token, offset);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_TKHNDL_E_GENERIC;
	}

	if (!ok)
		return SLIM_TKHNDL_E_NOMEM;

	if ((self->fBase.fFlag & SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE) != 0) {
		self->fBase.fFlag &= ~SLIM_HTML_PARSER_FLAG_OMITMASK;
		if ((info->fFlag & SLIM_HTELEM_PARSER_OPENOMITWHITES) != 0)
			self->fBase.fFlag |= SLIM_HTML_PARSER_FLAG_OPENOMITWHITES;
		if ((info->fFlag & SLIM_HTELEM_PARSER_OPENOMITNEWLINE) != 0)
			self->fBase.fFlag |= SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE;
	}

	return SLIM_TKHNDL_E_OK;
}

static slim_bool
TTinyHTMLParser_Start(TContentParser *in_self, TContentParserClass *in_class, 
					  TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart)
{
	slim_bool ok;
	TTinyHTMLParser *self;
	TTinyHTMLParserClass *classe;
	TBrowserPane *pane;

	self = (TTinyHTMLParser *)in_self;
	classe = (TTinyHTMLParserClass *)in_class;

	ok = TTextHTMLParser_Start(in_self, in_class, in_content, in_netdoc, in_outline, in_restart);
	if (!ok)
		return slim_false;

	ok = THTMLInclPreFetcher_Initialize(&self->fInclPreFetcher, &classe->fURLExtractorClass, in_self);
	if (!ok) {
		TTextHTMLParser_Tidy(in_self);
		return slim_false;
	}

	pane = TContentParser_BrowserPane(in_self);

	switch (TBrowserPane_BrowsingMode(pane)) {
	case SLIM_BROWSER_TEXT_BROWSING_MODE:
	case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		THTMLInclPreFetcher_IgnoreAll(&self->fInclPreFetcher);
		break;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BROWSER_RAPID_BROWSING_MODE:
		THTMLInclPreFetcher_ReflectWindowSetting(&self->fInclPreFetcher, TBrowserPane_BrowserWindow(pane));
		break;
#endif
	default:
		SLIM_ASSERT(slim_false);
		THTMLInclPreFetcher_Finalize(&self->fInclPreFetcher);
		TTextHTMLParser_Tidy(in_self);
		return slim_false;
	}

	/* Ugh!: fUserData may be used by someone... */
	self->fBase.fAttrBuilder.fUserData = (slim_opaque)pane;

	return slim_true;
}

static slim_int
TTinyHTMLParser_Progress(TContentParser *in_self)
{
	slim_int pf_poll, poll;
	TTinyHTMLParser *self;

	self = (TTinyHTMLParser *)in_self;

	SLIM_LOG_FUNCENTER(THTMLInclPreFetcher, Progress, &self->fInclPreFetcher, (""));
	pf_poll = THTMLInclPreFetcher_Progress(&self->fInclPreFetcher);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(pf_poll)));

	SLIM_LOG_FUNCENTER(TTextHTMLParser, Progress, in_self, (""));
	poll = TTextHTMLParser_Progress(in_self);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
	if (poll == SLIM_POLL_DONE && pf_poll == SLIM_POLL_CONTINUE)
		poll = pf_poll;

	return poll;
}

static void
TTinyHTMLParser_Tidy(TContentParser *in_self)
{
	TTinyHTMLParser *self;

	if (in_self->fFlag & SLIM_CONTPARSER_STARTED) {
		self = (TTinyHTMLParser *)in_self;
		THTMLInclPreFetcher_Finalize(&self->fInclPreFetcher);
	}

	TTextHTMLParser_Tidy(in_self);
}

static void
TTinyHTMLParser_TidyForRestart(TContentParser *in_self)
{
	TTinyHTMLParser *self;

	if (in_self->fFlag & SLIM_CONTPARSER_STARTED) {
		self = (TTinyHTMLParser *)in_self;
		THTMLInclPreFetcher_Finalize(&self->fInclPreFetcher);
	}

	TTextHTMLParser_TidyForRestart(in_self);
}

void
TinyHTMLParser_Initialize(TTinyHTMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, 
						  TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, 
						  TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
						  THTMLTokenizerClass *in_tokenizer_class)
{
	TextHTMLParser_Initialize(&in_class->fBase, in_scheme_class, in_cdatafmt_class, 
		in_dtmn_class, in_schema_store, in_max_stay_time, in_tokenizer_class);

	in_class->fAltTextLimit = SLIM_TINYHTML_DEFAULT_ALT_TEXT_LIMIT;
	in_class->fSrcTextLimit = SLIM_TINYHTML_DEFAULT_SRC_TEXT_LIMIT;

	HTMLURLExtractor_Initialize(&in_class->fURLExtractorClass, &in_class->fBase);

	/* override */
	in_class->fBase.fBase.fStartProc = TTinyHTMLParser_Start;
	in_class->fBase.fBase.fProgressProc = TTinyHTMLParser_Progress;
	in_class->fBase.fBase.fTidyProc = TTinyHTMLParser_Tidy;
	in_class->fBase.fBase.fTidyForRestartProc = TTinyHTMLParser_TidyForRestart;
	in_class->fBase.fBase.fSelectDefaultSchema = TTinyHTMLParser_SelectDefaultSchema;
	in_class->fBase.fAttrBuilderClass.fReviseAttrs = (HTMLAttrBuilder_ReviseAttrsProc)TinyHTMLParser_ReviseAttrs;
	in_class->fBase.fTokenHandlerClass.fHandleStartTag = (TextHTMLParser_HandleTokenProc)TTinyHTMLParser_HandleStartTag;
}

void
TinyHTMLParser_Finalize(TTinyHTMLParserClass *in_class)
{
	HTMLURLExtractor_Finalize(&in_class->fURLExtractorClass);
	TextHTMLParser_Finalize(&in_class->fBase);
}


/*--------------------------
	HybridHTMLParserClass
 --------------------------*/

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING

#define TBrowserPane_IsPageMakerDone(self)		(((self)->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE) != 0)
#define TBrowserPane_IsNestedFrameSet(self)		(((self)->fPaneFlag & SLIM_PANE_FRAMESET_NEST) != 0)
#define TBrowserPane_IsIFrameRoot(self)			(((self)->fPaneFlag & SLIM_PANE_IFRAMEROOT) != 0)
#define TBrowserPane_IsAborted(self)			(((self)->fPaneFlag & SLIM_PANE_ABORT_ALL) != 0)
#define TBrowserPane_RapidRenderingState(self)	((self)->fRapidRenderingState)

static slim_bool
TBrowserPane_IsIFrameSelfOrDecendant(TBrowserPane *self)
{
	TBrowserPane *pane;

	SLIM_ASSERT(self != slim_nil);

	for (pane = self; pane != slim_nil; pane = pane->fParent) {
		if (TBrowserPane_IsIFrameParent(pane))
			return slim_true;
	}

	return slim_false;
}

slim_int
HybridHTMLParser_SelectBrowsingMode(TBrowserPane *in_pane)
{
	slim_int mode;
	TContent content;

	content = in_pane->fContent;

	if ((TContent_By(content) & SLIM_CONTENT_BY_HISTORY) != 0) {
		mode  = in_pane->fBrowsingMode;
	} else if (!MIMEInfo_IDIsHTML(TBrowser_MIMEInfoClass(TBrowserPane_Browser(in_pane)), TContent_ContentType(content))) {
		mode = SLIM_BROWSER_FULL_BROWSING_MODE;
	} else if (TBrowserPane_IsIFrameSelfOrDecendant(in_pane) && 
		(TContent_By(content) & SLIM_CONTENT_BY_USER) == 0) {
		mode = in_pane->fParent->fBrowsingMode;
	} else {
		mode = in_pane->fBrowserWindow->fBrowsingMode;
	}

	return mode;
}

slim_bool
HybridHTMLParser_CheckChangeBrowsingMode(TPageDepot *in_depot)
{
	slim_int type;
	slim_int inclusions;
	slim_int done_inclusions;
	slim_pix pix;
	TBrowserPane *pane;
	TPageLayout *layout;
	TTinyHTMLParser *parser;
	TPageInclusion *inclusion;

	pane = in_depot->fPane;
	layout = &pane->fPageLayout;

	if (TBrowserPane_IsAborted(pane) || 
		TBrowserPane_RapidRenderingState(pane) != SLIM_PANE_RRSTATE_WAIT_INCLUSIONS)
		return slim_false;

	/* wait until the whole HTML document is parsed by Pre-Fetcher */
	parser = &(TPageDepot_NetDoc(in_depot)->fContentParserStore.uTinyHTMLParser);
	if (!THTMLInclPreFetcher_CheckDone(&parser->fInclPreFetcher))
		return slim_false;

	inclusions = done_inclusions = 0;
	pix = TPageDepot_FirstChild(in_depot, in_depot->fPageInclusionList);
	while (pix != slim_pix_nil) {
		inclusion = TPageDepot_LocateItem(in_depot, pix);
		type = inclusion->fInclusionType;
		TPageDepot_UnlocateItem(in_depot, pix);
		switch (type) {
		case SLIM_PAGEINCL_TYPE_IMAGE:
		case SLIM_PAGEINCL_TYPE_SCRIPT:
		case SLIM_PAGEINCL_TYPE_STYLESHEET:
			if (TPageDepot_InclusionCheckDone(in_depot, pix))
				++done_inclusions;
			++inclusions;
			break;
		default:
			break;
		}
		pix = TPageDepot_NextItem(in_depot, pix);
	}

	if (inclusions == 0) {
		if (!TBrowserPane_IsPageMakerDone(pane) &&
			layout->fDisplayTop + TPageLayout_ContentHeight(layout) >= layout->fDocumentHeight)
			return slim_false;
	} else {
		if (inclusions > done_inclusions)
			return slim_false;
		/* all requested image/css/script are acquired */
	}

	return slim_true;
}

#endif /* SLIM_CONFIG_USE_RAPID_RENDERING */

slim_bool
HybridHTMLParser_Start(TContentParser *base, TContentParserClass *in_class, TContent in_content, 
					   TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart)
{
	TBrowserPane *pane;
	THybridHTMLParserClass *parser_class;
	TContentParserClass *selected_class;

	pane = in_netdoc->fNetDocChain->fPane;
	parser_class = (THybridHTMLParserClass *)in_class;

	switch (pane->fBrowsingMode) {
	case SLIM_BROWSER_FULL_BROWSING_MODE:
		selected_class = (TContentParserClass *)parser_class->fTextHTMLParserClass;
		break;
	case SLIM_BROWSER_TEXT_BROWSING_MODE:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BROWSER_RAPID_BROWSING_MODE:
#endif
	case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		selected_class = (TContentParserClass *)parser_class->fTinyHTMLParserClass;
		break;
	default:
		SLIM_ASSERT(slim_false);
		selected_class = slim_nil;
		break;
	}

	if (selected_class == slim_nil)
		return slim_false;

	base->fClass = selected_class;
	if (selected_class->fInitCDATAFormatter){
		(*selected_class->fInitCDATAFormatter)(base);
	}
	if (selected_class->fSelectDefaultSchema){
		base->fDefaultSchema = (*selected_class->fSelectDefaultSchema)(base, SLIM_xxML_ANON, slim_nil);
	}

	return (*selected_class->fStartProc)(base, selected_class, in_content, in_netdoc, in_outline, in_restart);
}

void
HybridHTMLParser_Initialize(THybridHTMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, 
							TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, 
							TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
							TTextHTMLParserClass *in_parser_class, TTinyHTMLParserClass *in_tiny_parser_class)
{
	ContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);

	in_class->fTextHTMLParserClass = in_parser_class;
	in_class->fTinyHTMLParserClass = in_tiny_parser_class;

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	in_class->fSelectBrowsingModeProc = HybridHTMLParser_SelectBrowsingMode;
	in_class->fCheckChangeBrowsingModeProc = HybridHTMLParser_CheckChangeBrowsingMode;
#endif

	/* override */
	in_class->fBase.fStartProc = HybridHTMLParser_Start;
}

void
HybridHTMLParser_Finalize(THybridHTMLParserClass *in_class)
{
	ContentParser_Finalize(&in_class->fBase);
}


/*-------------------------------------------
	TPageDepot/TBrowserPane/TBrowserWindow
 -------------------------------------------*/

void
TBrowserPane_SelectBrowsingMode(TBrowserPane *self)
{
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	slim_int mode;
	THybridHTMLParserClass *parser_class;

	if (self->fContent == slim_nil)
		return;

	parser_class = TBrowser_HybridHTMLParserClass(TBrowserPane_Browser(self));

	SLIM_ASSERT(parser_class->fSelectBrowsingModeProc != slim_nil);

	mode = (*parser_class->fSelectBrowsingModeProc)(self);

	if (mode == SLIM_BROWSER_RAPID_BROWSING_MODE)
		self->fRapidRenderingState = SLIM_PANE_RRSTATE_WAIT_INCLUSIONS;
	else
		self->fRapidRenderingState = SLIM_PANE_RRSTATE_DORMANT;

	self->fBrowsingMode = self->fNextBrowsingMode = mode;
#else
	if (self->fContent == slim_nil)
		return;
	self->fBrowsingMode = self->fBrowserWindow->fBrowsingMode;
#endif
}

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING

#define TPageDepot_NotifyPaneChangeBrowsingMode(self, pane)	\
	((pane)->fRapidRenderingState = SLIM_PANE_RRSTATE_READY_INCLUSIONS)

void
TPageDepot_CheckChangeBrowsingMode(TPageDepot *self)
{
	TBrowserPane *pane;
	THybridHTMLParserClass *parser_class;

	pane = self->fPane;

	if (TBrowserPane_BrowsingMode(pane) != SLIM_BROWSER_RAPID_BROWSING_MODE)
		return;

	parser_class = TBrowser_HybridHTMLParserClass(TBrowserPane_Browser(pane));

	SLIM_ASSERT(parser_class->fCheckChangeBrowsingModeProc != slim_nil);

	if ((*parser_class->fCheckChangeBrowsingModeProc)(self))
		TPageDepot_NotifyPaneChangeBrowsingMode(self, self->fPane);
}

void
TBrowserWindow_ChangeBrowsingMode(TBrowserWindow *self)
{
	slim_int dir;
	slim_int panes;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	TRenovateInfo info;

	SLIM_ASSERT((self->fWindowFlag & SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE) != 0);

	root = self->fRootPane;
	if (root == slim_nil || root->fContent == slim_nil)
		goto exit;

	panes = 0;

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_UP &&
			!(pane->fPaneFlag & (SLIM_PANE_FRAMESET_NEST|SLIM_PANE_NEWFRAME|SLIM_PANE_WAITING_REUSE)) &&
			pane->fBrowsingMode == SLIM_BROWSER_RAPID_BROWSING_MODE &&
			pane->fRapidRenderingState == SLIM_PANE_RRSTATE_WAIT_RENOVATE) {
			panes++;
		}
	}

	if (panes <= 0)
		goto exit;

	TBrowserHistory_RememberFormValue(&self->fHistory);

	info.fReason = SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE;
	info.fFlag = SLIM_FLAG_NONE;
	info.fRequestCharset = SLIM_CHARSET_UNKNOWN;
	info.fAutoDetectLangset = SLIM_I18N_LANGSET_ANON;

	TBrowserPane_Renovate(root, &info);

exit:
	self->fWindowFlag &= ~SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE;
}

void
TBrowserWindow_CheckChangeBrowsingMode(TBrowserWindow *self)
{
	slim_int dir;
	slim_int rapid_panes;
	slim_int ready_panes;
	slim_int dormant_panes;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;

	if ((self->fWindowFlag & SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE) != 0)
		return;

	root = self->fRootPane;

	if (root == slim_nil || root->fContent == slim_nil)
		return;

	rapid_panes = ready_panes = dormant_panes = 0;

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (pane->fBrowsingMode == SLIM_BROWSER_RAPID_BROWSING_MODE) {
			if (dir == SLIM_UP) {
				rapid_panes++;
				if (pane->fRapidRenderingState == SLIM_PANE_RRSTATE_DORMANT) {
					dormant_panes++;
				} else if (pane->fRapidRenderingState == SLIM_PANE_RRSTATE_READY_INCLUSIONS) {
					ready_panes++;
				}
			} else {
				if (pane->fNextContent != slim_nil)
					return;
				if (TBrowserPane_IsFrameSet(pane) && !TBrowserPane_IsPageMakerDone(pane))
					return;
			}
		}
	}

	if (rapid_panes <= 0 ||							/* no rapid browsing mode panes */
		dormant_panes == rapid_panes ||				/* no available rapid browsing mode panes */
		dormant_panes + ready_panes < rapid_panes)	/* wait to ready */
		return;

	if (!TBrowser_PostBrowsingMode(TBrowserWindow_Browser(self), self, SLIM_BROWSER_FULL_BROWSING_MODE))
		return;

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_UP &&
			pane->fBrowsingMode == SLIM_BROWSER_RAPID_BROWSING_MODE &&
			pane->fRapidRenderingState == SLIM_PANE_RRSTATE_READY_INCLUSIONS) {
			pane->fRapidRenderingState = SLIM_PANE_RRSTATE_WAIT_BROWSING_MODE;
		}
	}
}

#endif /* SLIM_CONFIG_USE_RAPID_RENDERING */


/*----------------------
	Set Browsing Mode
 ----------------------*/

SLIM_API void
TBrowser_SetBrowsingMode(TBrowser *self, slim_int in_mode)
{
	switch (in_mode) {
	case SLIM_BROWSER_FULL_BROWSING_MODE:
	case SLIM_BROWSER_TEXT_BROWSING_MODE:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BROWSER_RAPID_BROWSING_MODE:
#endif
	case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		self->fBrowsingMode = in_mode;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

SLIM_API void
TBrowser_WindowSetBrowsingMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode)
{
	slim_int dir;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);

	switch (in_mode) {
	case SLIM_BROWSER_FULL_BROWSING_MODE:
	case SLIM_BROWSER_TEXT_BROWSING_MODE:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BROWSER_RAPID_BROWSING_MODE:
#endif
	case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		in_window->fBrowsingMode = in_mode;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}

	root = in_window->fRootPane;
	if (root == slim_nil || root->fContent == slim_nil)
		return;

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_UP) {
			pane->fBrowsingMode = in_mode;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
			pane->fNextBrowsingMode = in_mode;
			if (TBrowserPane_IsFrameSet(pane))
				pane->fRapidRenderingState = SLIM_PANE_RRSTATE_READY_INCLUSIONS;
			else
				pane->fRapidRenderingState = SLIM_PANE_RRSTATE_WAIT_INCLUSIONS;
#endif
		}
	}
}

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
SLIM_API void
TBrowser_WindowChangeBrowsingMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode)
{
	slim_int dir, panes;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;

	SLIM_ASSERT((in_window->fWindowFlag & SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE) == 0);

	root = in_window->fRootPane;
	if (root == slim_nil || root->fContent == slim_nil)
		return;

	panes = 0;

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_UP && 
			pane->fBrowsingMode == SLIM_BROWSER_RAPID_BROWSING_MODE &&
			pane->fRapidRenderingState == SLIM_PANE_RRSTATE_WAIT_BROWSING_MODE) {
			panes++;
			pane->fNextBrowsingMode = in_mode;
			pane->fRapidRenderingState = SLIM_PANE_RRSTATE_WAIT_RENOVATE;
		}
	}

	SLIM_ASSERT(panes > 0);
	if (panes > 0)
		in_window->fWindowFlag |= SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE;
}
#endif /* SLIM_CONFIG_USE_RAPID_RENDERING */

#endif /* SLIM_CONFIG_USE_TINYHTML */
