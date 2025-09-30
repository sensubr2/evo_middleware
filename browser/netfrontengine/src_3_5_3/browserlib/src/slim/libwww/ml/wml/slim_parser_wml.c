/*
	slim_parser_wml.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

#define TWMLParser_SetDocTreeReady(self) TContentParser_SetDocTreeReady(&(self)->fBase)

/* WMLSchema for SLIM_xxMLSCHEMA_WML */
static TxxMLElementInfo *
WMLSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLElementInfo *info = slim_nil;
	
	if(in_s)
		info = (TxxMLElementInfo *)WMLElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_WMLEL_TOKENS)
		info = (TxxMLElementInfo *)WMLElementInfo_GetItem(in_len_or_id);

	if(!info)
		return info;
	
	switch(info->fBase.fID){
		case SLIM_TKID_WMLEL_font:
			info = slim_nil;
			break;
	}

	return info;
}

static TxxMLAttrInfo *
WMLSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLAttrInfo *info = slim_nil;
	
	if(in_s)
		info = (TxxMLAttrInfo *)WMLAttrInfo_CaseFindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_WMLEL_TOKENS)
		info = (TxxMLAttrInfo *)WMLAttrInfo_GetItem(in_len_or_id);

	if(!info)
		return info;
	
	switch(info->fBase.fID){
		case SLIM_TKID_WMLAT_color:
		case SLIM_TKID_WMLAT_border:
		case SLIM_TKID_WMLAT_bgcolor:
			info = slim_nil;
			break;
	}
	
	return info;
}

static slim_bool
WMLSchema_DefaultIsKnownPublicID(slim_char *in_s, slim_int in_len)
{
	return (slim_ss_streq_cs(in_s, in_len, WBXMLTokenizer_GetWellKnownPublicID(10))
		|| slim_ss_streq_cs(in_s, in_len, WBXMLTokenizer_GetWellKnownPublicID(9))
		|| slim_ss_streq_cs(in_s, in_len, WBXMLTokenizer_GetWellKnownPublicID(4))
		|| slim_ss_streq_cs(in_s, in_len, WBXMLTokenizer_GetWellKnownPublicID(2)));
}

/* WMLSchema for SLIM_xxMLSCHEMA_WML_LOOSE */
static TxxMLElementInfo *
WMLSchema_LooseFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLElementInfo *)WMLElementInfo_FindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_WMLEL_TOKENS)
		return (TxxMLElementInfo *)WMLElementInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static TxxMLAttrInfo *
WMLSchema_LooseFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLAttrInfo *)WMLAttrInfo_FindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_WMLEL_TOKENS)
		return (TxxMLAttrInfo *)WMLAttrInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static slim_bool
WMLSchema_LooseIsKnownPublicID(slim_char *in_s, slim_int in_len)
{
	return slim_true;
}

void
TWMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	if(in_schema_id == SLIM_xxMLSCHEMA_WML_LOOSE){
		TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_WML,
			WMLSchema_LooseFindElementByX, WMLSchema_LooseFindAttrByX,
			slim_nil, WMLSchema_LooseIsKnownPublicID);	
	}else{
		TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_WML,
			WMLSchema_DefaultFindElementByX, WMLSchema_DefaultFindAttrByX,
			slim_nil, WMLSchema_DefaultIsKnownPublicID);
	}
}

/******************
 * Private member *
 ******************/

#define TWMLParser_ContentIsWMLC(self) ((self)->fContentType != SLIM_MIME_TEXT_WML)

/*
 * write methods
 */

static slim_bool
TWMLParser_WriteOpenImplicitElement(TWMLParser *self, TWMLElementInfo *in_info, slim_int in_offset)
{
	slim_pix pix;

	pix = TPageOutline_NewWMLElement(self->fBase.fPageOutline, in_info, slim_pix_nil, in_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self->fBase.fPageOutline, self->fContext.fCurrentElement, pix);
	self->fContext.fCurrentElement = pix;
	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_ELEM_PARSE, pix);
}

static slim_bool
TWMLParser_WriteOpenElement(TWMLParser *self, TOutlineNameID *in_elem_nameid, slim_pix in_attr_pix, slim_int in_offset)
{
	slim_pix pix;

	pix = TPageOutline_NewElement(self->fBase.fPageOutline, in_elem_nameid, in_attr_pix, in_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self->fBase.fPageOutline, self->fContext.fCurrentElement, pix);
	self->fContext.fCurrentElement = pix;
	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_ELEM_PARSE, pix);
}

static slim_bool
TWMLParser_WriteCloseElement(TWMLParser *self)
{
	TPageOutline_NormalizeTextChildren(
		self->fBase.fPageOutline, self->fContext.fCurrentElement);

	self->fContext.fCurrentElement = 
		TPageOutline_ParentItem(self->fBase.fPageOutline,
					self->fContext.fCurrentElement);

	return ( self->fContext.fCurrentElement != slim_pix_nil );
}

static slim_bool
TWMLParser_WriteText(TWMLParser *self, slim_char *in_s, slim_int in_len, slim_bool in_preserve)
{
	slim_pix pix, prev_pix;
	slim_int flag, err;
	TPageOutline *outline = self->fBase.fPageOutline;

	flag = SLIM_OUTLINE_TEXTFLAG_NONE;
	if (in_preserve)
		flag |= (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB);

	prev_pix = TPageOutline_LastChild(outline, self->fContext.fCurrentElement);
	if (prev_pix) {
		err = TNetDoc_TryAppendTextData(self->fBase.fNetDoc, prev_pix, in_s, in_len, flag);
		if (err != SLIM_E_GENERIC) {
			if (err == SLIM_E_NOMEM)
				return slim_false;
			return slim_true;
		}
	}
	
	pix = TPageOutline_AppendText(self->fBase.fPageOutline,
				      self->fContext.fCurrentElement,
				      in_s, in_len, flag, -1);
	if (pix == slim_pix_nil)
		return slim_false;

	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

static slim_bool
TWMLParser_WriteNBSP(TWMLParser *self, slim_char *in_s, slim_int in_len)
{
	slim_pix pix;
	pix = TPageOutline_AppendNBSPText(self->fBase.fPageOutline,
					  self->fContext.fCurrentElement,
					  in_s, in_len, -1);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

static slim_bool
TWMLParser_WriteSHY(TWMLParser *self, slim_char *in_s, slim_int in_len)
{
	slim_pix pix;
	pix = TPageOutline_AppendSHYText(self->fBase.fPageOutline,
					  self->fContext.fCurrentElement,
					  in_s, in_len, -1);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_SetReadable(self->fBase.fPageOutline, pix, SLIM_DOWN);
	return TNetDoc_NotifyMetainfoPool(self->fBase.fNetDoc, SLIM_NETDOC_NTFY_TEXT_PARSE, pix);
}

static slim_int
TWMLParser_NotifyCharset(TWMLParser *self, slim_int in_charset)
{
	slim_bool set;
	set = TContentParser_SetDetectedCharSet(&self->fBase, in_charset);
	if (!set || TWMLParser_ContentIsWMLC(self))
		return SLIM_TKHNDL_E_OK;
	self->fFlag |= SLIM_WML_PARSER_FLAG_NOTIFYCHSET;
	return SLIM_TKHNDL_E_WOULDBLOCK;
}

/*
 * SAX event handler
 */

static slim_int
TWMLParser_HandleEndDocument(TXMLContentHandler *in_self)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;

	self->fFlag |= SLIM_WML_PARSER_FLAG_DONE;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TWMLParser_PrepareElementAttr(TWMLParser *self, TOutlineNameID *in_elem_nameid, TXMLAttributes *in_attr,
							  slim_pix *out_pix, slim_int *out_flag)
{
	slim_pix attr_pix = slim_pix_nil;
	slim_int elem_tkid, i, kind;
	slim_int result = SLIM_TKHNDL_E_OK;
	slim_int flag = SLIM_FLAG_NONE;
	slim_bool ok;
	slim_split_ss ss;
	TWMLAttrInfo *attrinfo;
	TOutlineAttributes *wmlattr;

	attr_pix = TPageOutline_NewOutlineAttributes(self->fBase.fPageOutline);
	if (attr_pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;

	SLIM_ASSERT(!TOutlineNameID_DoesUseFS(in_elem_nameid));
	SLIM_ASSERT(TOutlineNameID_xxMLID(in_elem_nameid) == SLIM_xxML_WML);
	elem_tkid = in_elem_nameid->fNameItem.u.TK->fID;

	wmlattr = TPageOutline_LockItem(self->fBase.fPageOutline, attr_pix);
	TXMLAttributes_StartRead(in_attr);
	for (i = 0; i < TXMLAttributes_GetLength(in_attr); i++) {
		TXMLAttributes_GetQName(in_attr, i, &ss.s, &ss.len);
		attrinfo = (TWMLAttrInfo *)TWMLParser_FindAttrInfoByIDSS(self, elem_tkid, ss.s, ss.len);
		if (attrinfo == slim_nil) {
			if (!TWMLParser_DoesIgnoreUnknowns(self)) {
				result = SLIM_SAXHNDL_E_PARSE;
				break;
			} else {
				SLIM_DP(("** recover from unknown attribute error **"));
				continue;
			}
		}
		TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len);
		ok = TOutlineAttributes_AppendWMLItem(wmlattr, self->fBase.fPageOutline, in_elem_nameid, attrinfo, ss.s, ss.len, &kind);
		if (!ok) {
			result = SLIM_TKHNDL_E_NOMEM;
			break;
		}
		flag |= kind;
	}
	TXMLAttributes_EndRead(in_attr);
	TPageOutline_UnlockItem(self->fBase.fPageOutline, attr_pix);

	if (out_pix != slim_nil)
		*out_pix = attr_pix;
	if (out_flag != slim_nil)
		*out_flag = flag;
	return result;
}

static slim_int
TWMLParser_CheckHttpEquiv(TWMLParser *self, slim_pix in_attr_pix)
{
	slim_offlen offlen;
	slim_int charset = SLIM_CHARSET_UNKNOWN;
	slim_int result = SLIM_TKHNDL_E_OK;
	slim_char *contstr;
	slim_split_ss ss;

	if( !TPageOutline_FindWMLAttributeByTKID(
		self->fBase.fPageOutline, in_attr_pix,
		SLIM_TKID_WMLAT_http_equiv, &offlen.off, &offlen.len) )
		return SLIM_TKHNDL_E_OK;

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	SLIM_SPLIT_SS_SET(ss, contstr + offlen.off, offlen.len);
	slim_ss_zapwhite(&ss.s, &ss.len);
	if( !slim_ss_istreq_ss(ss.s, ss.len, SLIM_TKNAM_WMLVL_Content_Type, SLIM_TKLEN_WMLVL_Content_Type) )
		goto cleanup;
	if( !TPageOutline_FindWMLAttributeByTKID(
		self->fBase.fPageOutline,in_attr_pix,
		SLIM_TKID_WMLAT_content, &offlen.off, &offlen.len) )
		goto cleanup;
	MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fMIMEInfoClass, contstr + offlen.off, offlen.len,
				    slim_nil, &charset);
	if(charset != SLIM_CHARSET_UNKNOWN && !(self->fFlag & SLIM_WML_PARSER_FLAG_CHSETREADY)){
		self->fFlag |= SLIM_WML_PARSER_FLAG_CHSETREADY;
		result = TWMLParser_NotifyCharset(self, charset);
	}
cleanup:
	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	return result;
}


/* access */

static slim_bool
TWMLParser_AllowedDomainPath(TWMLParser *self, slim_pix in_attr_pix, slim_int in_ID, slim_split_ss *in_url_ss)
{
	slim_char *val;
	slim_bool allowed;
	slim_int off,len;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_split_ss url_ss[2], dp_ss[2];

	if(!TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, in_ID, &off, &len) || len < 1){
		return slim_true;
	}
	
	if(in_url_ss->len < len){
		/* never match */
		return slim_false;
	}

	val = TPageOutline_LocateContentString(outline, off );
	SLIM_SPLIT_SS_SET(dp_ss[0], val, len);
	slim_ss_zapwhite(&dp_ss[0].s, &dp_ss[0].len);

	if(dp_ss[0].len < 1){
		allowed = slim_true;
		goto cleanup;
	}

	url_ss[0] = *in_url_ss;
	allowed = slim_false;
	while( url_ss[0].len > 0 && dp_ss[0].len > 0){
		if( in_ID == SLIM_TKID_WMLAT_domain ){
			slim_rsplboth_char(dp_ss, SLIM_C('.') );
			slim_rsplboth_char(url_ss, SLIM_C('.') );
		}else{
			slim_splboth_char(dp_ss, SLIM_C('/') );
			slim_splboth_char(url_ss, SLIM_C('/') );
		}

		if(slim_ss_streq_ss(dp_ss[1].s, dp_ss[1].len, url_ss[1].s, url_ss[1].len)){
			allowed = slim_true;
		}else{
			allowed = slim_false;
			break;
		}
	}

cleanup:
	TPageOutline_UnlocateContentString(outline);

	return allowed;
}

static void
TWMLParser_NotifyAccessDenied(TWMLParser *self, slim_pix in_attr_pix)
{
	TBrowserCommand cmd;
	slim_char *str;
	slim_offlen domain, path;
	TURLString referer;
	TPageOutline *outline = self->fBase.fPageOutline;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_WML_ERROR;
	cmd.fSubType = SLIM_WML_E_ACCESS_DENIED;

	cmd.u.WMLError.uAccess.fURL = URLString_NewUS(TContent_URL(self->fBase.fContent));

	referer = TContent_RefererX(self->fBase.fContent);
	if(referer)
		cmd.u.WMLError.uAccess.fReferer = URLString_NewUS(referer);
	else
		cmd.u.WMLError.uAccess.fReferer = URLString_NewSS(slim_nil, 0);

	domain.len = path.len = 0;
	TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, SLIM_TKID_WMLAT_domain,
				    &domain.off, &domain.len );
	TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, SLIM_TKID_WMLAT_path,
				    &path.off, &path.len );
	str = TPageOutline_LockContentString(outline, 0);
	cmd.u.WMLError.uAccess.fDomain = String_NewSS(str + domain.off, domain.len);
	cmd.u.WMLError.uAccess.fPath = String_NewSS(str + path.off, path.len);
	TPageOutline_UnlockContentString(outline);

	TBrowser_CommandPost(TContentParser_Browser(&self->fBase), &cmd);
}

void
TWMLParser_BackByError(TWMLParser *self)
{
	slim_int n;
	TBrowserWindow *win = TContentParser_BrowserPane(&self->fBase)->fBrowserWindow;
	TWMLContext *wmlctx;
	wmlctx = TBrowserWindow_WMLContext(win);

	if(wmlctx->fFlag & SLIM_WMLCTX_FLAG_BACKBYERROR)
		return;

	if( TContent_By(self->fBase.fContent) & SLIM_CONTENT_BY_HISTORYBACK){
		n = 1;
	}else if(TContent_By(self->fBase.fContent) & SLIM_CONTENT_BY_HISTORYFORW){
		n = -1;
	}else{
		TBrowserHistory_DoNotKeepCurrentEntry(&win->fHistory);
		n = -1;
	}
	TBrowserHistory_QueryBackForw(&win->fHistory, n, SLIM_BRWCMD_HISTORY_BACKFORW_BY_ERROR);

	wmlctx->fFlag |= SLIM_WMLCTX_FLAG_BACKBYERROR;
	wmlctx->fLastAction = SLIM_WMLTRANSIT_ACTION_BACKBYERROR;
}

static slim_int
TWMLParser_CheckAccess(TWMLParser *self, slim_pix in_attr_pix)
{
	slim_bool allowed;
	TURLString referer;
	slim_split_ss url_ss[SLIM_SPLITURL_SPLITS], ss;
	referer = TContent_RefererX(self->fBase.fContent);
	if(referer){
		SLIM_SPLIT_SS_SET(ss, TURLString_Locate(referer), TURLString_Length(referer));
	}else{
		SLIM_SPLIT_SS_SET(ss, slim_nil, 0);
	}
	URLSchemeInfo_SplitURL(self->fBase.fClass->fURLSchemeInfoClass, ss.s, ss.len, url_ss);

	allowed = (TWMLParser_AllowedDomainPath(self, in_attr_pix, SLIM_TKID_WMLAT_domain, &url_ss[SLIM_SPLITURL_HOST]) &&
		TWMLParser_AllowedDomainPath(self, in_attr_pix, SLIM_TKID_WMLAT_path, &url_ss[SLIM_SPLITURL_PATH]));

	if(referer)
		TURLString_Unlocate(referer);
	if(allowed)
		return SLIM_TKHNDL_E_OK;

	self->fFlag |= SLIM_WML_PARSER_FLAG_ERROR_PARSER;
	TWMLParser_NotifyAccessDenied(self, in_attr_pix);
	TWMLParser_BackByError(self);
	return SLIM_TKHNDL_E_WOULDBLOCK;
}

static slim_bool
TWMLParser_AlreadyHasTask(TWMLParser *self)
{
	TWMLElementInfo *info;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_pix pix;
	pix = TPageOutline_FirstChild(outline, self->fContext.fCurrentElement);
	while(pix){
		info = TPageOutline_WMLElementInfo(outline, pix);
		if(info){
			switch(info->fBase.fID){
			case SLIM_TKID_WMLEL_go:
			case SLIM_TKID_WMLEL_prev:
			case SLIM_TKID_WMLEL_refresh:
			case SLIM_TKID_WMLEL_noop:
				return slim_true;
			}
		}
		pix = TPageOutline_NextItem(outline, pix);
	}
	return slim_false;
}

static slim_bool
TWMLParser_AlreadyHasSameTypedOnEvent(TWMLParser *self, slim_pix in_attr_pix)
{
	slim_pix pix;
	TWMLElementInfo *info;
	slim_char *contstr;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_bool found = slim_false;
	slim_offlen type;
	slim_split_ss ss1, ss2;

	if(!TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, SLIM_TKID_WMLAT_type, &type.off, &type.len))
		return slim_false;
	contstr = TPageOutline_LocateContentString(outline, 0);
	SLIM_SPLIT_SS_SET(ss1, contstr + type.off, type.len);
	slim_ss_zapwhite(&ss1.s, &ss1.len);
	pix = TPageOutline_FirstChild(outline, self->fContext.fCurrentElement);
	while(pix){
		info = TPageOutline_WMLElementInfo(outline, pix);
		if(info == SLIM_TOKEN_WMLEL_onevent){
			if(!TPageOutline_FindWMLElementAttributeByTKID(outline, pix, SLIM_TKID_WMLAT_type, &type.off, &type.len))
				goto next;
			SLIM_SPLIT_SS_SET(ss2, contstr + type.off, type.len);
			slim_ss_zapwhite(&ss2.s, &ss2.len);
			found = slim_ss_streq_ss(ss1.s, ss1.len, ss2.s, ss2.len);
			if(found)
				break;
		}
	next:
		pix = TPageOutline_NextItem(outline, pix);
	}
	TPageOutline_UnlocateContentString(outline);
	return found;
}

static slim_bool
TWMLParser_AlreadyHasSameNamedDo(TWMLParser *self, slim_pix in_attr_pix)
{
	slim_pix pix;
	slim_char *contstr;
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_bool found = slim_false;
	slim_offlen name;
	slim_split_ss ss1;

	/* If 'do' doesn't have 'name', name = type (TWMLDoInfo_Build()) */
	if(!TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, SLIM_TKID_WMLAT_name, &name.off, &name.len) &&
		!TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, SLIM_TKID_WMLAT_type, &name.off, &name.len))
			return slim_false;
	
	contstr = TPageOutline_LocateContentString(outline, 0);
	SLIM_SPLIT_SS_SET(ss1, contstr + name.off, name.len);
	slim_ss_zapwhite(&ss1.s, &ss1.len);
	pix = TPageOutline_FirstChild(outline, self->fContext.fCurrentElement);
	while(pix){
		TWMLElementInfo *info;
		info = TPageOutline_WMLElementInfo(outline, pix);
		if(info == SLIM_TOKEN_WMLEL_do){
			slim_split_ss ss2;
			if(TPageOutline_FindWMLElementAttributeByTKID(outline, pix, SLIM_TKID_WMLAT_name, &name.off, &name.len) ||
				TPageOutline_FindWMLElementAttributeByTKID(outline, pix, SLIM_TKID_WMLAT_type, &name.off, &name.len)) {
				SLIM_SPLIT_SS_SET(ss2, contstr + name.off, name.len);
				slim_ss_zapwhite(&ss2.s, &ss2.len);
				found = slim_ss_streq_ss(ss1.s, ss1.len, ss2.s, ss2.len);
				if(found)
					break;
			}
		}
		pix = TPageOutline_NextItem(outline, pix);
	}
	TPageOutline_UnlocateContentString(outline);
	return found;
}

static slim_bool
TWMLParser_IsValidTableColumns(TWMLParser *self, slim_pix in_attr_pix)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_offlen val;
	slim_split_ss ss;
	slim_bool valid;
	
	if(!TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, SLIM_TKID_WMLAT_columns, &val.off, &val.len))
		return slim_false;
	SLIM_SPLIT_SS_SET(ss, TPageOutline_LocateContentString(outline, val.off), val.len);
	slim_ss_zapwhite(&ss.s, &ss.len);
	valid = !(slim_ss_atoi(ss.s, ss.len, slim_nil, &val.len) < 1 || val.len > 0);
	TPageOutline_UnlocateContentString(outline);
	return valid;
}

static slim_bool
TWMLParser_HasAttrByTKID(TWMLParser *self, slim_pix in_attr_pix, slim_int in_attr_tkid)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	slim_split_ss ss;
	slim_offlen val;
	if(!TPageOutline_FindWMLAttributeByTKID(outline, in_attr_pix, in_attr_tkid, &val.off, &val.len))
		return slim_false;
	SLIM_SPLIT_SS_SET(ss, TPageOutline_LocateContentString(outline, val.off), val.len);
	slim_ss_zapwhite(&ss.s, &ss.len);
	TPageOutline_UnlocateContentString(outline);
	return ss.len > 0;
}

static slim_int
TWMLParser_CheckOpenElement(TWMLParser *self, TWMLElementInfo *in_elem_info, slim_pix in_attr_pix, slim_bool in_omit_val)
{
	TWMLElementInfo *current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);
	slim_int err = SLIM_E_OK;
	
	/* check parent-child relation */
	if(current){
		switch(current->fBase.fID){
		case SLIM_TKID_WMLEL_wml:
			switch(in_elem_info->fBase.fID){
			case SLIM_TKID_WMLEL_head:
			case SLIM_TKID_WMLEL_template:
			case SLIM_TKID_WMLEL_card:
				break;
			default:
				err = SLIM_E_INVAL;
			}
			break;
		case SLIM_TKID_WMLEL_card:
			switch(in_elem_info->fBase.fID){
			case SLIM_TKID_WMLEL_onevent:
			case SLIM_TKID_WMLEL_timer:
			case SLIM_TKID_WMLEL_do:
			case SLIM_TKID_WMLEL_p:
			case SLIM_TKID_WMLEL_pre:
				break;
			default:
				err = SLIM_E_INVAL;
			}
			break;
		case SLIM_TKID_WMLEL_do:
		case SLIM_TKID_WMLEL_onevent:
			switch(in_elem_info->fBase.fID){
			case SLIM_TKID_WMLEL_prev:
			case SLIM_TKID_WMLEL_go:
			case SLIM_TKID_WMLEL_noop:
			case SLIM_TKID_WMLEL_refresh:
				break;
			default:
				err = SLIM_E_GENERIC;
			}
			break;
		case SLIM_TKID_WMLEL_go:
			switch(in_elem_info->fBase.fID){
			case SLIM_TKID_WMLEL_postfield:
			case SLIM_TKID_WMLEL_setvar:
				break;
			case SLIM_TKID_WMLEL_p:
				err = SLIM_E_INVAL;
				break;
			default:
				err = SLIM_E_GENERIC;				
			}
			break;
		case SLIM_TKID_WMLEL_refresh:
		case SLIM_TKID_WMLEL_prev:
			if (in_elem_info->fBase.fID != SLIM_TKID_WMLEL_setvar)
				err = SLIM_E_GENERIC;
			break;
		case SLIM_TKID_WMLEL_table:
			if(in_elem_info->fBase.fID != SLIM_TKID_WMLEL_tr)
				err = SLIM_E_INVAL;
			break;
		case SLIM_TKID_WMLEL_tr:
			if(in_elem_info->fBase.fID != SLIM_TKID_WMLEL_td)
				err = SLIM_E_INVAL;
			break;
		case SLIM_TKID_WMLEL_td:
			switch(in_elem_info->fBase.fID){
			case SLIM_TKID_WMLEL_br:
			case SLIM_TKID_WMLEL_img:
			case SLIM_TKID_WMLEL_anchor:
			case SLIM_TKID_WMLEL_a:
				break;
			default:
				err = SLIM_E_INVAL;
			}
			break;
		case SLIM_TKID_WMLEL_select:
		case SLIM_TKID_WMLEL_optgroup:
			switch(in_elem_info->fBase.fID){
			case SLIM_TKID_WMLEL_optgroup:
			case SLIM_TKID_WMLEL_option:
				break;
			default:
				err = SLIM_E_INVAL;
			}
			break;
		/* empty elements (should be closed) */
		case SLIM_TKID_WMLEL_access:
		case SLIM_TKID_WMLEL_meta:
		case SLIM_TKID_WMLEL_noop:
		case SLIM_TKID_WMLEL_postfield:
		case SLIM_TKID_WMLEL_setvar:
		case SLIM_TKID_WMLEL_input:
		case SLIM_TKID_WMLEL_timer:
		case SLIM_TKID_WMLEL_img:
		case SLIM_TKID_WMLEL_br:
			err = SLIM_E_INVAL;
			break;
		}
	}

	if (err == SLIM_E_GENERIC){
		return err;
	}

	/* check current context */
	switch(in_elem_info->fBase.fID){
	case SLIM_TKID_WMLEL_wml:
		if(TWMLParser_Ctx_InWML(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_head:
		if(!TWMLParser_Ctx_InWML(self) || TWMLParser_Ctx_InHEAD(self))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_meta:
		if(!TWMLParser_Ctx_InHEAD(self))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_access:
		if(!TWMLParser_Ctx_InHEAD(self))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_template:
		if(!TWMLParser_Ctx_InWML(self) || TWMLParser_Ctx_InTEMPLATE(self) || TWMLParser_Ctx_InCARD(self)){
			err = SLIM_E_GENERIC;
		}else if(TWMLParser_Ctx_InHEAD(self)){
			err = SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_WMLEL_card:
		if(!TWMLParser_Ctx_InWML(self) 
			|| TWMLParser_Ctx_InHEAD(self)
			|| TWMLParser_Ctx_InTEMPLATE(self)
			|| TWMLParser_Ctx_InCARD(self)){
			err = SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_WMLEL_p:
	case SLIM_TKID_WMLEL_pre:
		if(!TWMLParser_Ctx_InCARD(self)
			|| TWMLParser_Ctx_InP(self)
			|| TWMLParser_Ctx_InPRE(self)){
			err = SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_WMLEL_onevent:
		if(!TWMLParser_Ctx_InCARD(self) && !TWMLParser_Ctx_InTEMPLATE(self))
			err = SLIM_E_GENERIC;
		if(TWMLParser_Ctx_InNAVELEM(self))
			err = SLIM_E_GENERIC;
		if(TWMLParser_AlreadyHasSameTypedOnEvent(self, in_attr_pix))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_do:
		if(!TWMLParser_Ctx_InCARD(self) && !TWMLParser_Ctx_InTEMPLATE(self))
			err = SLIM_E_GENERIC;
		if(TWMLParser_Ctx_InNAVELEM(self))
			err = SLIM_E_GENERIC;
		if(!TWMLParser_HasAttrByTKID(self, in_attr_pix, SLIM_TKID_WMLAT_type))
			err = SLIM_E_INVAL;
		if(TWMLParser_AlreadyHasSameNamedDo(self, in_attr_pix))
			err = SLIM_E_INVAL;
		break;	
	case SLIM_TKID_WMLEL_anchor:
		if(!TWMLParser_Ctx_InCARD(self) && !TWMLParser_Ctx_InTEMPLATE(self))
			err = SLIM_E_GENERIC;
		if(TWMLParser_Ctx_InNAVELEM(self))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_go:
	case SLIM_TKID_WMLEL_prev:
	case SLIM_TKID_WMLEL_refresh:
	case SLIM_TKID_WMLEL_noop:
		if(!TWMLParser_Ctx_InNAVELEM(self) || TWMLParser_Ctx_InTASK(self))
			err = SLIM_E_INVAL;
		if(TWMLParser_AlreadyHasTask(self))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_setvar:
	case SLIM_TKID_WMLEL_postfield:
		if(!TWMLParser_Ctx_InTASK(self))
			err = SLIM_E_GENERIC;
		break;
	case SLIM_TKID_WMLEL_timer:
		if(!TWMLParser_Ctx_InCARD(self))
			err = SLIM_E_GENERIC;
		if(TWMLParser_Ctx_CheckFlag(self, SLIM_WMLPARSER_CTXFLAG_TIMER_EXIST))
			err = SLIM_E_GENERIC;
		if(TWMLParser_Ctx_InP(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_table:
		if(TWMLParser_Ctx_InTABLE(self) || !TWMLParser_IsValidTableColumns(self, in_attr_pix))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_tr:
		if(!TWMLParser_Ctx_InCARD(self))
			err = SLIM_E_GENERIC;
		else if (!TWMLParser_Ctx_InTABLE(self) || TWMLParser_Ctx_InTR(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_td:
		if(!TWMLParser_Ctx_InCARD(self))
			err = SLIM_E_GENERIC;
		else if (!TWMLParser_Ctx_InTABLE(self) || !TWMLParser_Ctx_InTR(self) || TWMLParser_Ctx_InTD(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_a:
		if(TWMLParser_Ctx_InA(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_input:
		if(!TWMLParser_HasAttrByTKID(self, in_attr_pix, SLIM_TKID_WMLAT_name))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_select:
		if(TWMLParser_Ctx_InSELECT(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_optgroup:
		if(!TWMLParser_Ctx_InSELECT(self))
			err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_option:
		if(!TWMLParser_Ctx_InSELECT(self) || TWMLParser_Ctx_InOPTION(self) )
			err = SLIM_E_INVAL;
		break;
	default:
		break;
	}

	/* if strict mode, override SLIM_E_INVAL to SLIM_E_GENERIC */
	if (!in_omit_val && (err == SLIM_E_INVAL))
		err = SLIM_E_GENERIC;

	return err;
}

static slim_int
TWMLParser_CheckCloseElement(TWMLParser *self, TWMLElementInfo *in_elem_info, slim_bool in_omit_val)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	TWMLElementInfo *current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);
	slim_int err = SLIM_E_OK;

	/* check parent-child relation */
	if(current != in_elem_info){
		err = SLIM_E_INVAL;
	}
	
	switch(in_elem_info->fBase.fID){
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_optgroup:
		if(!TPageOutline_FindDescendantWMLElementByTKID(outline, self->fContext.fCurrentElement, SLIM_TKID_WMLEL_option, slim_nil)
			&& !TPageOutline_FindDescendantWMLElementByTKID(outline, self->fContext.fCurrentElement, SLIM_TKID_WMLEL_optgroup, slim_nil))
			err = SLIM_E_INVAL;
		break;
	}

	/* if strict mode, override SLIM_E_INVAL to SLIM_E_GENERIC */
	if (!in_omit_val && (err == SLIM_E_INVAL))
		err = SLIM_E_GENERIC;

	return err;
}

static slim_int
TWMLParser_CheckWriteText(TWMLParser *self, slim_bool in_omit_val)
{
	TWMLElementInfo *current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);

	if(current){
		switch(current->fBase.fID){
		case SLIM_TKID_WMLEL_p:
		case SLIM_TKID_WMLEL_pre:
		case SLIM_TKID_WMLEL_a:
		case SLIM_TKID_WMLEL_anchor:
		case SLIM_TKID_WMLEL_option:
		case SLIM_TKID_WMLEL_td:
		case SLIM_TKID_WMLEL_small:
		case SLIM_TKID_WMLEL_big:
		case SLIM_TKID_WMLEL_u:
		case SLIM_TKID_WMLEL_i:
		case SLIM_TKID_WMLEL_b:
		case SLIM_TKID_WMLEL_strong:
		case SLIM_TKID_WMLEL_em:
		case SLIM_TKID_WMLEL_fieldset:
		case SLIM_TKID_WMLEL_CDSECT:
			break;
		default:
			/* if strict mode, override SLIM_E_INVAL to SLIM_E_GENERIC */
			if (!in_omit_val)
				return SLIM_E_GENERIC;
			else
				return SLIM_E_INVAL;
		}
	}
	
	return SLIM_E_OK;
}

static slim_int
TWMLParser_PrepareOpenElement(TWMLParser *self, TWMLElementInfo *in_elem_info)
{
	TWMLElementInfo *current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);
	TWMLElementInfo *dummy;
	slim_int err, depth;

	if (current != slim_nil) {
		switch (current->fBase.fID) {
		/* empty elements (should be closed) */
		case SLIM_TKID_WMLEL_access:
		case SLIM_TKID_WMLEL_meta:
		case SLIM_TKID_WMLEL_noop:
		case SLIM_TKID_WMLEL_postfield:
		case SLIM_TKID_WMLEL_setvar:
		case SLIM_TKID_WMLEL_input:
		case SLIM_TKID_WMLEL_timer:
		case SLIM_TKID_WMLEL_img:
		case SLIM_TKID_WMLEL_br:
			TWMLParser_WriteCloseElement(self);
			break;
		default:
			break;
		}
	}
	
	err = SLIM_E_OK;
	
	switch (in_elem_info->fBase.fID) {
	case SLIM_TKID_WMLEL_wml:
		/* ignore wml element */
		err = SLIM_E_INVAL;
		break;		
	case SLIM_TKID_WMLEL_template:
		/* close head element */
		depth = TWMLParser_FindAncestor(self, SLIM_TOKEN_WMLEL_head, slim_nil);
		TWMLParser_DepthClose(self, depth);
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_HEAD);
		break;
	case SLIM_TKID_WMLEL_card:
		if (!TWMLParser_Ctx_InWML(self)) {
			/* open wml element implicitly */
			dummy = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, SLIM_T("wml"), 3);
			if (!TWMLParser_WriteOpenImplicitElement(self, dummy, -1))
				return SLIM_E_NOMEM;
			TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_WML);
		} else if (TWMLParser_Ctx_InHEAD(self)) {
			/* close head element */
			depth = TWMLParser_FindAncestor(self, SLIM_TOKEN_WMLEL_head, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_HEAD);
		} else if (TWMLParser_Ctx_InTEMPLATE(self)) {
			/* close template element */
			depth = TWMLParser_FindAncestor(self, SLIM_TOKEN_WMLEL_template, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE);
		} else if (TWMLParser_Ctx_InCARD(self)) {
			/* ignore card element (accept for a nested card element) */
			err = SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_WMLEL_p:
	case SLIM_TKID_WMLEL_pre:
		if (TWMLParser_Ctx_InP(self)) {
			/* close p element */
			depth = TWMLParser_FindAncestor(self, SLIM_TOKEN_WMLEL_p, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
		} else if(TWMLParser_Ctx_InPRE(self)) {
			/* close pre element */
			depth = TWMLParser_FindAncestor(self, SLIM_TOKEN_WMLEL_pre, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_PRE);
		}
		break;
	case SLIM_TKID_WMLEL_a:
	case SLIM_TKID_WMLEL_anchor:
		if (!TWMLParser_Ctx_InCARD(self)) {
			/* open card element implicitly */
			dummy = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, SLIM_T("card"), 4);
			if (!TWMLParser_WriteOpenImplicitElement(self, dummy, -1))
				return SLIM_E_NOMEM;
			TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_CARD);
		}
		if (!TWMLParser_Ctx_InP(self)) {
			/* open p element implicitly */
			dummy = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, SLIM_T("p"), 1);
			if (!TWMLParser_WriteOpenImplicitElement(self, dummy, -1))
				return SLIM_E_NOMEM;
			TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
		}
		if (TWMLParser_Ctx_InA(self)) {
			/* close a element implicitly */
			depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_A);
		}
		break;
	case SLIM_TKID_WMLEL_prev:
		/* ignore this element */
		err = SLIM_E_INVAL;
		break;
	case SLIM_TKID_WMLEL_timer:
		if(TWMLParser_Ctx_InP(self)){
			/* close p element */
			depth = TWMLParser_FindAncestor(self, SLIM_TOKEN_WMLEL_p, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
		}
		break;		
	case SLIM_TKID_WMLEL_table:
		if (TWMLParser_Ctx_InTABLE(self)) {
			/* close a element implicitly */
			depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TABLE);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TR);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TD);
		}
		break;
	case SLIM_TKID_WMLEL_tr:
		if (TWMLParser_Ctx_InTR(self)) {
			/* close a element implicitly */
			depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TR);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TD);
		}
		break;
	case SLIM_TKID_WMLEL_td:
		if (TWMLParser_Ctx_InTD(self)) {
			/* close a element implicitly */
			depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TD);
		}
		break;
	case SLIM_TKID_WMLEL_select:
		if(TWMLParser_Ctx_InSELECT(self)){
			/* close a element implicitly */
			depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_SELECT);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTION);
		}
		break;
	case SLIM_TKID_WMLEL_optgroup:
		if(!TWMLParser_Ctx_InSELECT(self)){
			/* open select element implicitly */
			dummy = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, SLIM_T("select"), 6);
			if (!TWMLParser_WriteOpenImplicitElement(self, dummy, -1))
				return SLIM_E_NOMEM;
			TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_SELECT);
		}
		break;
	case SLIM_TKID_WMLEL_option:
		if(!TWMLParser_Ctx_InSELECT(self)){
			/* open select element implicitly */
			dummy = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, SLIM_T("select"), 6);
			if (!TWMLParser_WriteOpenImplicitElement(self, dummy, -1))
				return SLIM_E_NOMEM;
			TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_SELECT);
		}
		if(TWMLParser_Ctx_InOPTION(self)){
			/* close a element implicitly */
			depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
			TWMLParser_DepthClose(self, depth);
			TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTION);
		}		
		break;
	default:
		break;
	}
	return err;
}

static slim_int
TWMLParser_PrepareCloseElement(TWMLParser *self, TWMLElementInfo *in_elem_info)
{
	TWMLElementInfo *current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);

	if (current == SLIM_TOKEN_WMLEL_UNKNOWN)
		return SLIM_E_INVAL;

	if (current != in_elem_info) {
		/* -1 : close for only missed close-tag */
		slim_int depth = TWMLParser_FindAncestor(self, in_elem_info, slim_nil);
		if (depth == 0)
			return SLIM_E_INVAL;
		depth -= 1;
		while (depth-- > 0) {
			switch (current->fBase.fID) {
			case SLIM_TKID_WMLEL_wml:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_WML);
				TWMLParser_SetDocTreeReady(self);
				break;
			case SLIM_TKID_WMLEL_head:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_HEAD);
				TWMLParser_SetDocTreeReady(self);
				break;
			case SLIM_TKID_WMLEL_template:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE);
				break;
			case SLIM_TKID_WMLEL_card:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_CARD);
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_TIMER_EXIST);
				break;
			case SLIM_TKID_WMLEL_pre:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_PRE);
				break;
			case SLIM_TKID_WMLEL_p:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
				break;
			case SLIM_TKID_WMLEL_a:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_A);
				break;
			case SLIM_TKID_WMLEL_onevent:
			case SLIM_TKID_WMLEL_do:
			case SLIM_TKID_WMLEL_anchor:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_NAVELEM);
				break;
			case SLIM_TKID_WMLEL_go:
			case SLIM_TKID_WMLEL_prev:
			case SLIM_TKID_WMLEL_refresh:
			case SLIM_TKID_WMLEL_noop:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TASK);
				break;
			case SLIM_TKID_WMLEL_table:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TABLE);
				break;				
			case SLIM_TKID_WMLEL_tr:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TR);
				break;
			case SLIM_TKID_WMLEL_td:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TD);
				break;
			case SLIM_TKID_WMLEL_select:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_SELECT);
				break;			
			case SLIM_TKID_WMLEL_optgroup:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP);
				break;
			case SLIM_TKID_WMLEL_option:
				TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTION);
				break;
			default:
				break;
			}
			TWMLParser_WriteCloseElement(self);
			current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);
			SLIM_ASSERT(current != slim_nil);
		}
		
	}
	return SLIM_E_OK;	
}

/* This function is for the WML loose mode. */
/* A new element(<p> will be created and some texts will be appended in this element */
static slim_int
TWMLParser_PrepareWriteText(TWMLParser *self)
{
	TWMLElementInfo *current = slim_nil, *dummy = slim_nil;

	current = TPageOutline_WMLElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);
	if (current == slim_nil)
		return SLIM_E_GENERIC;
	
	/* In loose mode, do not open p element when the current element is an optgroup */
	if(current->fBase.fID == SLIM_TKID_WMLEL_optgroup || current->fBase.fID == SLIM_TKID_WMLEL_select)
		return SLIM_E_INVAL;

	if (!TWMLParser_Ctx_InP(self)) {
		/* open p element implicitly */
		dummy = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, SLIM_T("p"), 1);
		if (dummy == slim_nil)
			return SLIM_E_GENERIC;
		if (!TWMLParser_WriteOpenImplicitElement(self, dummy, -1))
			return SLIM_E_NOMEM;
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
	}

	return SLIM_E_OK;
}

slim_int
TWMLParser_FindAncestorX(TWMLParser *self, slim_opaque in_tk_or_flag, TWMLElementInfo **out_info, slim_int in_which)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int depth;
	TWMLElementInfo *info;
	slim_bool found;

	SLIM_PTR_UNINITIALIZE(info);

	pix = self->fContext.fCurrentElement;
	depth = 1;
	while (pix){
		item = TPageOutline_LocateItem(self->fBase.fPageOutline, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT){
			info = slim_nil;
			depth = 0;
		}else{
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
			info = TOutlineItem_GetWMLElementInfo(item);
		}
		TPageOutline_UnlocateItem(self->fBase.fPageOutline, pix);
		pix = TPageOutline_ParentItem(self->fBase.fPageOutline, pix);
		if(!info)
			break;
		found = (info == (TWMLElementInfo *)in_tk_or_flag);
		if(found)
			break;
		depth++;
	}
	if (out_info)
		*out_info = info;
	return depth;
}

void
TWMLParser_DepthClose(TWMLParser *self, slim_int in_depth)
{
	while (in_depth-- > 0){
		TWMLParser_WriteCloseElement(self);
	}

}

static void
TWMLParser_NewAndHandleSAXParseException(TWMLParser *self, slim_int in_type, slim_opaque in_id)
{
	TXMLReader_NewAndHandleSAXParseException(&self->fXMLReader.uReader, in_type, in_id);
}

static slim_int
TWMLParser_HandleStartElement(TXMLContentHandler *in_self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;
	TPageOutline *outline;
	TWMLElementInfo *eleminfo;
	TxxMLInfo *ml_info;
	TOutlineNameID nameid;
	slim_pix attr_pix = slim_pix_nil;
	slim_int offset, result, err, attrs_flag = SLIM_FLAG_NONE;

	eleminfo = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, in_qname->s, in_qname->len);
	if (eleminfo == slim_nil) {
		if (!TWMLParser_DoesIgnoreUnknowns(self)) {
			SLIM_DP(("** unknown element error **"));
			TWMLParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
			return SLIM_SAXHNDL_E_PARSE;
		} else {
			SLIM_DP(("** recover from unknown element error **"));
			return SLIM_SAXHNDL_E_OK;
		}
	}

	outline = TWMLParser_PageOutline(self);
	ml_info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_WML);
	TOutlineNameID_TK_Init(&nameid, ml_info, &eleminfo->fBase);

	if (TXMLAttributes_GetLength(in_attr) > 0) {
		result = TWMLParser_PrepareElementAttr(self, &nameid, in_attr, &attr_pix, &attrs_flag);
		if (result == SLIM_SAXHNDL_E_PARSE) {
			if (!TWMLParser_DoesOmitValidation(self)) {
				SLIM_DP(("** invalid attributes error **"));
				TWMLParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("attribute"));
				TOutlineNameID_Tidy(&nameid);
				return SLIM_SAXHNDL_E_PARSE;
			} else {
				SLIM_DP(("** recover from invalid attributes error **"));
			}
		} else if (result != SLIM_TKHNDL_E_OK) {
			TOutlineNameID_Tidy(&nameid);
			return result;
		}
	}

	err = TWMLParser_CheckOpenElement(self, eleminfo, attr_pix, TWMLParser_DoesOmitValidation(self));
	if (err == SLIM_E_INVAL) {
		err = TWMLParser_PrepareOpenElement(self, eleminfo);
	}
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_INVAL) {
			SLIM_DP(("** recover from element nesting error, skip open element **"));
			TOutlineNameID_Tidy(&nameid);
			return SLIM_TKHNDL_E_OK;
		} else {
			SLIM_DP(("** element nesting error **"));
			TWMLParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
			TOutlineNameID_Tidy(&nameid);
			return SLIM_SAXHNDL_E_PARSE;
		}
	}

	SLIM_ASSERT(err == SLIM_E_OK);

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, self->fToken->fWhole.s);

	if (!TWMLParser_WriteOpenElement(self, &nameid, attr_pix, offset)) {
		TOutlineNameID_Tidy(&nameid);
		return SLIM_TKHNDL_E_NOMEM;
	}
	if (attrs_flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
		if (!TPageOutline_RegisterGroupedElem(outline, &self->fBase.fCDATAFormatter, self->fContext.fCurrentElement, attrs_flag)) {
			TOutlineNameID_Tidy(&nameid);
			return SLIM_TKHNDL_E_NOMEM;
		}
	}

	/* set flag */
	switch(eleminfo->fBase.fID) {
	case SLIM_TKID_WMLEL_wml:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_WML);
		break;
	case SLIM_TKID_WMLEL_head:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_HEAD);
		break;
	case SLIM_TKID_WMLEL_template:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE);
		TWMLParser_SetDocTreeReady(self);
		break;
	case SLIM_TKID_WMLEL_card:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_CARD);
		TWMLParser_SetDocTreeReady(self);
		break;
	case SLIM_TKID_WMLEL_pre:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_PRE);
		break;
	case SLIM_TKID_WMLEL_p:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
		break;
	case SLIM_TKID_WMLEL_a:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_A);
		break;
	case SLIM_TKID_WMLEL_onevent:
	case SLIM_TKID_WMLEL_do:
	case SLIM_TKID_WMLEL_anchor:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_NAVELEM);
		break;
	case SLIM_TKID_WMLEL_go:
	case SLIM_TKID_WMLEL_prev:
	case SLIM_TKID_WMLEL_refresh:
	case SLIM_TKID_WMLEL_noop:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TASK);
		break;
	case SLIM_TKID_WMLEL_timer:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_TIMER_EXIST);
		break;
	case SLIM_TKID_WMLEL_table:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TABLE);
		break;
	case SLIM_TKID_WMLEL_tr:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TR);
		break;
	case SLIM_TKID_WMLEL_td:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TD);
		break;
	case SLIM_TKID_WMLEL_select:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_SELECT);
		break;
	case SLIM_TKID_WMLEL_optgroup:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP);
		break;
	case SLIM_TKID_WMLEL_option:
		TWMLParser_Ctx_SetFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTION);
		break;
	default:
		break;
	}

	TOutlineNameID_Tidy(&nameid);

	/* misc process */
	switch (eleminfo->fBase.fID) {
	case SLIM_TKID_WMLEL_access:
		return TWMLParser_CheckAccess(self, attr_pix);
	case SLIM_TKID_WMLEL_meta:
		return TWMLParser_CheckHttpEquiv(self, attr_pix);
	default:
		return SLIM_TKHNDL_E_OK;
	}
}

static slim_int
TWMLParser_HandleEndElement(TXMLContentHandler *in_self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;
	TWMLElementInfo *eleminfo;
	slim_int err;

	eleminfo = (TWMLElementInfo *)TWMLParser_FindElementInfoBySS(self, in_qname->s, in_qname->len);
	if( !eleminfo ){
		if(!TWMLParser_DoesIgnoreUnknowns(self)){
			SLIM_DP(("** unknown element error **"));
			TWMLParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
			return SLIM_SAXHNDL_E_PARSE;
		}else{
			SLIM_DP(("** recover from unknown element error **"));
			return SLIM_SAXHNDL_E_OK;
		}
	}

	err = TWMLParser_CheckCloseElement(self, eleminfo, TWMLParser_DoesOmitValidation(self));
	if (err == SLIM_E_INVAL)
		err = TWMLParser_PrepareCloseElement(self, eleminfo);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_INVAL) {
			SLIM_DP(("** recover from element nesting error, skip close element **"));
			return SLIM_TKHNDL_E_OK;
		} else if(err == SLIM_E_GENERIC) {
			SLIM_DP(("** element nesting error **"));
			TWMLParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
			return SLIM_SAXHNDL_E_PARSE;
		}
	}

	SLIM_ASSERT(err == SLIM_E_OK);

	if(!TWMLParser_WriteCloseElement(self))
		return SLIM_TKHNDL_E_NOMEM;

	switch(eleminfo->fBase.fID){
	case SLIM_TKID_WMLEL_wml:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_WML);
		TWMLParser_SetDocTreeReady(self);
		break;
	case SLIM_TKID_WMLEL_head:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_HEAD);
		TWMLParser_SetDocTreeReady(self);
		break;
	case SLIM_TKID_WMLEL_template:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TEMPLATE);
		break;
	case SLIM_TKID_WMLEL_card:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_CARD);
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_TIMER_EXIST);
		break;
	case SLIM_TKID_WMLEL_pre:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_PRE);
		break;
	case SLIM_TKID_WMLEL_p:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P);
		break;
	case SLIM_TKID_WMLEL_a:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_A);
		break;
	case SLIM_TKID_WMLEL_onevent:
	case SLIM_TKID_WMLEL_do:
	case SLIM_TKID_WMLEL_anchor:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_NAVELEM);
		break;
	case SLIM_TKID_WMLEL_go:
	case SLIM_TKID_WMLEL_prev:
	case SLIM_TKID_WMLEL_refresh:
	case SLIM_TKID_WMLEL_noop:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TASK);
		break;
	case SLIM_TKID_WMLEL_table:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TABLE);
		break;
	case SLIM_TKID_WMLEL_tr:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TR);
		break;
	case SLIM_TKID_WMLEL_td:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_TD);
		break;
	case SLIM_TKID_WMLEL_select:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_SELECT);
		break;		
	case SLIM_TKID_WMLEL_optgroup:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTGROUP);
		break;		
	case SLIM_TKID_WMLEL_option:
		TWMLParser_Ctx_ClearFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_OPTION);
		break;
	default:
		break;
	}

	return SLIM_TKHNDL_E_OK;
}

static slim_bool
slim_i18n_splboth_shy(slim_split_ss *inout_ss, slim_int in_charset)
{
	slim_int langset, result;
	slim_char shy_char[3];	/* currently, at most 2bytes + NULL */

	langset = CharSetInfo_GetLangSet(in_charset);

	switch(langset){
	case SLIM_I18N_LANGSET_WESTERN:
	case SLIM_I18N_LANGSET_BALTIC:
	case SLIM_I18N_LANGSET_CELTIC:
	case SLIM_I18N_LANGSET_CENTRAL_EUROPEAN:
	case SLIM_I18N_LANGSET_CYRILLIC:
	case SLIM_I18N_LANGSET_GREEK:
	case SLIM_I18N_LANGSET_NORDIC:
	case SLIM_I18N_LANGSET_SOUTH_EUROPEAN:
	case SLIM_I18N_LANGSET_TURKISH:
	case SLIM_I18N_LANGSET_ARABIC:
	case SLIM_I18N_LANGSET_HEBREW:
		shy_char[0] = 0xAD;
		shy_char[1] = 0x00;
		result = slim_splboth_str(&inout_ss[0], shy_char);
		break;
	case SLIM_I18N_LANGSET_UNIVERSAL:
		switch(in_charset){
		case SLIM_CHARSET_UTF_8:
			shy_char[0] = 0xC2;
			shy_char[1] = 0xAD;
			shy_char[2] = 0x00;
			result = slim_splboth_str(&inout_ss[0], shy_char);
			break;
		default:
			/* Ugh!: currently, other charsets isn't supported
			because these include NULL character */
			inout_ss[1] = inout_ss[0];
			inout_ss[0].s = slim_nil;
			inout_ss[0].len = 0;
			result = slim_false;
			break;
		}
		break;
	default:
		/* hyphenation isn't used in these langsets */
		inout_ss[1] = inout_ss[0];
		inout_ss[0].s = slim_nil;
		inout_ss[0].len = 0;
		result = slim_false;
		break;
	}

	return result;
}

static slim_int
TWMLParser_HandleCharacters(TXMLContentHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len )
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;
	slim_bool result;
	slim_int err, charset;
	slim_split_ss ss[2];
	
	SLIM_SPLIT_SS_SET(ss[0], in_str + in_off, in_len);

	if (!TWMLParser_Ctx_CheckFlag(self, SLIM_WMLPARSER_CTXFLAG_IS_REFERENCE) &&
		!TWMLParser_Ctx_CheckFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_PRE) &&
		!TWMLParser_Ctx_CheckFlag(self, SLIM_WMLPARSER_CTXFLAG_IN_P))
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);

	if(ss[0].len < 1)
		return SLIM_TKHNDL_E_OK;

	err = TWMLParser_CheckWriteText(self, TWMLParser_DoesOmitValidation(self));
	if(err != SLIM_E_OK){
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
		if(ss[0].len == 0)
			return SLIM_TKHNDL_E_OK;
		
		if(err == SLIM_E_INVAL)
			err = TWMLParser_PrepareWriteText(self);
		if(err != SLIM_E_OK){
			if(err == SLIM_E_INVAL){
				SLIM_DP(("** recover from unexpected text error **"));
				return SLIM_TKHNDL_E_OK;
			}else{
				SLIM_DP(("** unexpected text error **"));
				TWMLParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
				return SLIM_SAXHNDL_E_PARSE;
			}
		}
	}

	SLIM_ASSERT(err == SLIM_E_OK);

	SLIM_SPLIT_SS_SET(ss[0], in_str + in_off, in_len);
	charset = TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter);
	result = slim_true;
	while(slim_i18n_splboth_shy(ss, charset)){
		if(ss[1].len > 0){
			if(!TWMLParser_WriteText(self, ss[1].s, ss[1].len, TWMLParser_Ctx_InPRE(self)))
				return SLIM_TKHNDL_E_NOMEM;
		}
		if(!TWMLParser_WriteSHY(self, SLIM_T("-"), 1))
			return SLIM_TKHNDL_E_NOMEM;
	}
	if(ss[1].len > 0)
		result = TWMLParser_WriteText(self, ss[1].s, ss[1].len, TWMLParser_Ctx_InPRE(self));

	return result ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

static slim_int
TWMLParser_HandleIgnorableWhitespace(TXMLContentHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;
	slim_bool result = slim_true;

	if( TWMLParser_Ctx_InPRE(self) )
		result = TWMLParser_WriteText( self, in_str + in_off, in_len, slim_true );

	return result ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

static slim_int
TWMLParser_HandleStartCDATA(TXMLLexicalHandler *in_self)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;

	if (!TWMLParser_WriteOpenImplicitElement( self, SLIM_TOKEN_WMLEL_CDSECT, -1))
		return SLIM_TKHNDL_E_NOMEM;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TWMLParser_HandleEndCDATA(TXMLLexicalHandler *in_self)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;
	if(!TWMLParser_WriteCloseElement(self))
		return SLIM_TKHNDL_E_NOMEM;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TWMLParser_HandleStartDTD(TXMLLexicalHandler *in_self, slim_split_ss *in_name,
						  slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;
	slim_int err;

	err = TPageOutline_SetDocType(self->fBase.fPageOutline, in_name, in_pubid, in_sysid);
	return (err != SLIM_E_NOMEM) ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

static slim_int
TWMLParser_HandleFatalError(TXMLErrorHandler *in_self, TSAXParseException *in_e)
{
	TWMLParser *self = (TWMLParser *)in_self->fUserData;

	self->fFlag |= SLIM_WML_PARSER_FLAG_ERROR_SYNTAX;
	if (!TBrowser_PostXMLSAXError(TContentParser_Browser(&self->fBase), SLIM_XMLREADER_E_PARSE, in_e)) 
		return SLIM_TKHNDL_E_NOMEM;
	TWMLParser_BackByError(self);
	return SLIM_TKHNDL_E_OK;
}

/* Misc */
static slim_bool
TWMLParser_ParseReference(TCDATAFormatter *in_self, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int *out_code, slim_int in_flag)
{
	slim_bool is_strict_mode = CDATAFormatter_xxMLTokenizer_IsStrictMode(in_flag);

	if(in_s[0] == SLIM_C('#')) /* CharRef has been parsed by xxMLTokenizer_ParseReference */
		return slim_false;
	if(is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_T("nbsp"), 4) : slim_ss_istreq_ss(in_s, in_len, SLIM_T("nbsp"), 4)){
		*out_code = 0xA0;
	}else if(is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_T("shy"), 3) : slim_ss_istreq_ss(in_s, in_len, SLIM_T("shy"), 3)){
		*out_code = 0xAD;
	}else if(!is_strict_mode){
		THTMLEntityInfo * info = HTMLEntityInfo_FindSS(in_s, in_len);
		if(info)
			*out_code = info->fCode;
		else
			return slim_false;
	}else
		return slim_false;
	return slim_true;
}

/* called for handling of xml encoding-declaration  */
static void
TXMLReader_WML_NotifyEncoding(TXMLReaderCallbacks *in_self, slim_int in_charset)
{
	TWMLParser *parser = (TWMLParser *)in_self->fUserData;

	if(parser->fFlag & SLIM_WML_PARSER_FLAG_CHSETREADY)
		return;

	parser->fFlag |= SLIM_WML_PARSER_FLAG_CHSETREADY;
	TWMLParser_NotifyCharset(parser, in_charset);
	if(TWMLParser_ContentIsWMLC(parser)){
		TBinaryXMLReader_SetOutputEncoding(&parser->fXMLReader.uBinary, TI18NConverter_ConvertedCharSet(&parser->fBase.fI18NConverter));
	}
}

static slim_int
TXMLReader_WML_HandleReference(TXMLReaderCallbacks *in_self, slim_char *out_buf,
		slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_case)
{
	TWMLParser *parser = (TWMLParser *)in_self->fUserData;
	TCDATAFormatter *formatter;
	slim_int code, len, err, ret;
	slim_bool omit, post_ignorable;
	slim_split_ss ss[2];

	formatter = &parser->fBase.fCDATAFormatter;
	TWMLParser_Ctx_SetFlag(parser, SLIM_WMLPARSER_CTXFLAG_IS_REFERENCE);

	TCDATAFormatter_ParseReferenceByCase(formatter, in_s, in_len, slim_true, &code, in_case);
	if(code != 0xA0 && code != 0xAD){
		len = TCDATAFormatter_ConvertUnicodeByCase(formatter, out_buf, code, in_charset, in_case);
		ret = TXMLReader_HandleToken_HandleLeadingSpace(&parser->fXMLReader.uReader, out_buf, len, &ss[0]);
		if(ret != SLIM_TKHNDL_E_OK){
			goto exit;
		}
		post_ignorable = XMLReader_HandleToken_VerifyTrailingSpace(&parser->fXMLReader.uText.fTokenizer.fBase,
			parser->fToken, &parser->fInput.fBase, ss);
		TXMLReader_HandleToken_VerifyBeforeAfterRoot(&parser->fXMLReader.uReader, &ret);
		if(ret != SLIM_TKHNDL_E_OK){
			goto exit;
		}
		if(ss[0].len > 0){
			ret = TXMLContentHandler_Characters(&parser->fContentHandler, ss[0].s, 0, ss[0].len);
			if(ret != SLIM_TKHNDL_E_OK)
				goto exit;
			else
				TXMLReader_SetState(&parser->fXMLReader.uReader, SLIM_XML_SAX_STATE_Content);
		}
		if(post_ignorable && ss[1].len > 0){
			ret = TXMLContentHandler_IgnorableWhitespace(&parser->fContentHandler, ss[1].s, 0, ss[1].len);
		}
	}else{
		omit = TWMLParser_DoesOmitValidation(parser);
		err = TWMLParser_CheckWriteText(parser, omit);
		if(err == SLIM_E_INVAL)
			err = TWMLParser_PrepareWriteText(parser);
		if(err != SLIM_E_OK){
			if(err == SLIM_E_INVAL){
				SLIM_DP(("** recover from unexpected text error **"));
				ret = SLIM_TKHNDL_E_OK;
			}else{
				SLIM_DP(("** unexpected text error **"));
				TWMLParser_NewAndHandleSAXParseException(parser, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
				ret = SLIM_SAXHNDL_E_PARSE;
			}
		}

		SLIM_ASSERT(err == SLIM_E_OK);

		if(code == 0xA0){
			if(TWMLParser_WriteNBSP(parser, SLIM_T(" "), 1))
				ret = SLIM_TKHNDL_E_OK;
			else
				ret = SLIM_TKHNDL_E_NOMEM;
		}else{
			if(TWMLParser_WriteSHY(parser, SLIM_T("-"), 1))
				ret = SLIM_TKHNDL_E_OK;
			else
				ret = SLIM_TKHNDL_E_NOMEM;
		}
	}

exit:
	TWMLParser_Ctx_ClearFlag(parser, SLIM_WMLPARSER_CTXFLAG_IS_REFERENCE);
	return ret;
}

static slim_int
TXMLReader_WML_HandleEntity(TXMLReaderCallbacks *in_self, slim_int in_code)
{
	TWMLParser *parser = (TWMLParser *)in_self->fUserData;
	slim_bool omit;
	slim_int ret, err;

	if(in_code != 0xA0 && in_code != 0xAD) {
		ret = TBinaryXMLReader_HandleEntity(&parser->fXMLReader.uBinary, in_code);
	} else {
		omit = TWMLParser_DoesOmitValidation(parser);
		err = TWMLParser_CheckWriteText(parser, omit);
		if (err == SLIM_E_INVAL)
			err = TWMLParser_PrepareWriteText(parser);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_INVAL) {
				SLIM_DP(("** recover from unexpected text error **"));
				ret = SLIM_TKHNDL_E_OK;
			} else {
				SLIM_DP(("** unexpected text error **"));
				TWMLParser_NewAndHandleSAXParseException(parser, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
				ret = SLIM_SAXHNDL_E_PARSE;
			}
		}
		
		SLIM_ASSERT(err == SLIM_E_OK);

		if (in_code == 0xA0) {
			if (TWMLParser_WriteNBSP(parser, SLIM_T(" "), 1))
				ret = SLIM_TKHNDL_E_OK;
			else
				ret = SLIM_TKHNDL_E_NOMEM;
		} else {
			if (TWMLParser_WriteSHY(parser, SLIM_T("-"), 1))
				ret = SLIM_TKHNDL_E_OK;
			else
				ret = SLIM_TKHNDL_E_NOMEM;
		}
	}

	return ret;
}

/*************************
 * TContentParser member *
 *************************/

static slim_bool
closeAll(TWMLParser *self)
{
	TPageOutline_SetReadable(
		self->fBase.fPageOutline,
		TPageOutline_Root(self->fBase.fPageOutline), SLIM_UP);
	return slim_true;
}


static slim_int
TWMLParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	TWMLParser *self = (TWMLParser *)in_self;
	slim_int max_stay_time;

	max_stay_time = *in_self->fClass->fMaxStayTime;

	TReaderInput_Expand(&self->fInput.fBase, in_s, in_len, in_eod);

	switch(TXMLReader_Parse(&self->fXMLReader.uReader, &self->fInput, max_stay_time)){
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		*out_consume = TReaderInput_Length(&self->fInput.fBase);
		return SLIM_E_EOF;
	case SLIM_READER_E_WOULDBLOCK:
		*out_consume = 0;
		return SLIM_E_WOULDBLOCK;
	case SLIM_READER_E_NOMEM:
		self->fFlag |= SLIM_WML_PARSER_FLAG_ERROR_NOMEM;
		*out_consume = -1;
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
	default:
		self->fFlag |= SLIM_WML_PARSER_FLAG_ERROR_PARSER;
		*out_consume = -1;
		return SLIM_E_GENERIC;
	}
}



static slim_bool
TWMLParser_OpenDocument(TWMLParser *self )
{
	TContentParserClass *parser_class;

	parser_class = self->fBase.fClass;

	self->fContext.fCurrentElement = TPageOutline_OpenDocument(self->fBase.fPageOutline, SLIM_MIME_TEXT_WML);
	if( self->fContext.fCurrentElement == slim_pix_nil )
		return slim_false;

	TPageOutline_SetReadable(self->fBase.fPageOutline,
				 self->fContext.fCurrentElement, SLIM_DOWN);

	if (parser_class->fNotifyStartProc)
		(*(parser_class->fNotifyStartProc))(&self->fBase);

	if (!TNetDoc_StartMetainfoPool(self->fBase.fNetDoc))
		return slim_false;

	return slim_true;
}


static slim_int
TWMLParser_ContentReadX(TContent in_content, void *in_data, slim_int *inout_len, slim_int in_offset,
						slim_int in_charset, slim_bool in_eod, slim_opaque in_arg, slim_bool in_text)
{
	TWMLParser *self = (TWMLParser *)in_arg;
	slim_int input_len, len, err;

	if( self->fFlag & SLIM_WML_PARSER_FLAG_DONE )
		return SLIM_POLL_DONE;

	if( self->fFlag & SLIM_WML_PARSER_FLAG_ERRORMASK )
		return SLIM_POLL_ERROR;

	if(in_text){
		if (self->fFlag & SLIM_WML_PARSER_FLAG_NOTIFYRESTART){
			self->fFlag &= ~SLIM_WML_PARSER_FLAG_NOTIFYRESTART;
		}
	}

	input_len = *inout_len;
	*inout_len = 0;

	TReaderInput_SetEncoding(&self->fInput.fBase, in_charset);
	err = TContentParser_Parse((TContentParser *)self, in_data, input_len, in_data, in_charset, in_eod, &len);

	if (len < 0 || (self->fFlag & SLIM_WML_PARSER_FLAG_ERRORMASK)){
		closeAll(self);
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEFAILED;
		return SLIM_POLL_ERROR; 
	}

	if(in_text){
		if (self->fFlag & SLIM_WML_PARSER_FLAG_NOTIFYCHSET){
			self->fFlag &= ~SLIM_WML_PARSER_FLAG_NOTIFYCHSET;
			TNetDoc_TidyMetainfoPool(self->fBase.fNetDoc);
			if (!TPageOutline_Restart(self->fBase.fPageOutline)) {
				return SLIM_POLL_ERROR;
			}
			TWMLParser_Restart(self);
			self->fFlag |= SLIM_WML_PARSER_FLAG_DETERMINEDCHSET;
			if (!TWMLParser_OpenDocument(self))
				return SLIM_POLL_ERROR;
			TBrowserPane_RestartPageMaker(TContentParser_BrowserPane(&self->fBase));
			TBrowserPane_ClearTitle(TContentParser_BrowserPane(&self->fBase));
			return SLIM_CONTREADER_NOTIFYRESTART;
		}
	}

	if(TReaderInput_EOF(&self->fInput.fBase))
		self->fFlag |= SLIM_WML_PARSER_FLAG_DONE;
	
	if (self->fFlag & SLIM_WML_PARSER_FLAG_DONE){
		closeAll(self);
		self->fBase.fPageOutline->fFlag |= SLIM_OUTLINE_DOCTREEPREPARED;
		if(TWMLParser_Class(self)->fReviseProc){
			if(TWMLParser_Class(self)->fReviseProc(self) == SLIM_E_NOMEM){
				self->fFlag |= SLIM_WML_PARSER_FLAG_ERROR_NOMEM;
				return SLIM_POLL_ERROR;
			}
		}
		return SLIM_POLL_DONE;
	}

	return SLIM_POLL_CONTINUE;
}

static slim_int
TWMLParser_TextContentRead(TContent in_content, void *in_data, slim_int *inout_len, slim_int in_offset,
						   slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	return TWMLParser_ContentReadX(in_content, in_data, inout_len, in_offset, in_charset, in_eod, in_arg, slim_true);
}

static slim_int
TWMLParser_BinaryContentRead(TContent in_content, void *in_data, slim_int *inout_len, slim_int in_offset,
							 slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	return TWMLParser_ContentReadX(in_content, in_data, inout_len, in_offset, in_charset, in_eod, in_arg, slim_false);
}


static slim_bool TWMLParser_Initialize( TContentParser *base, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline );

static slim_bool
TWMLParser_Start( TContentParser *base, TContentParserClass *in_class,
		  TContent in_content, TNetDoc *in_netdoc,
		  TPageOutline *in_outline, slim_bool in_restart)
{
	TWMLParser *self = (TWMLParser *)base;
	if(!TWMLParser_Initialize( base, in_class, in_content, in_netdoc, in_outline ))
		return slim_false;

	TContentParser_SetDocTypeMode(base, SLIM_PREF_DOCTYPEMODE_QUIRKS,
		TBrowserPane_DocTypeMode(TContentParser_BrowserPane(base)));

	if(TWMLParser_ContentIsWMLC(self)){
		TContentReader_Finalize(&base->fContentReader.Base);
		if(!TBinaryContentReader_Initialize(&base->fContentReader.Binary, in_content, TWMLParser_BinaryContentRead, (slim_opaque)self)){
			TWMLParser_Tidy(base);
			return slim_false;
		}
	}else{
		TContentReader_SetReadProc(&base->fContentReader.Base, TWMLParser_TextContentRead, (slim_opaque)self);
	}

	if (!TWMLParser_OpenDocument(self)){
		TWMLParser_Tidy(base);
		return slim_false;
	}

	return slim_true;
}

static slim_int
TWMLParser_Progress( TContentParser *in_self )
{
	slim_int result;
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	result = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

static void
TWMLParser_Abort( TContentParser *base)
{
	TWMLParser *self = (TWMLParser *)base;

	closeAll( self );
}

/* init/tidy */
static slim_int
TextWMLParser_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	TXMLReader *reader;
	TWMLParser *parser;
	TWMLParserClass *classe;
	slim_int ret;

	reader = (TXMLReader *)in_self->fUserData;
	parser = (TWMLParser *)reader->fContentHandler->fUserData;
	classe = (TWMLParserClass *)parser->fBase.fClass;

	parser->fToken = in_token;
	ret = (*classe->fTextXMLHandleTokenProc)(in_self, in_token, in_input);
	parser->fToken = slim_nil;
	return ret;
}

static slim_int
BinaryWMLParser_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	TXMLReader *reader;
	TWMLParser *parser;
	TWMLParserClass *classe;
	slim_int ret;

	reader = (TXMLReader *)in_self->fUserData;
	parser = (TWMLParser *)reader->fContentHandler->fUserData;
	classe = (TWMLParserClass *)parser->fBase.fClass;

	parser->fToken = in_token;
	ret = (*classe->fBinaryXMLHandleTokenProc)(in_self, in_token, in_input);
	parser->fToken = slim_nil;
	return ret;
}

static void
TWMLParser_InitHandlers(TWMLParser *self)
{
	TWMLParserClass *myclass = (TWMLParserClass *)self->fBase.fClass;
	TXMLErrorHandler_Init(&self->fErrorHandler, &myclass->fErrorHandlerClass, (slim_opaque)self);
	TXMLContentHandler_Init(&self->fContentHandler, &myclass->fContentHandlerClass, (slim_opaque)self);
	TXMLLexicalHandler_Init(&self->fLexicalHandler, &myclass->fLexicalHandlerClass, (slim_opaque)self);
}

static slim_bool
TWMLParser_InitReader(TWMLParser *self)
{
	TWMLParserClass *myclass = (TWMLParserClass *)self->fBase.fClass;
	slim_char *name;
	slim_int i;

	self->fToken = slim_nil;
	if(TWMLParser_ContentIsWMLC(self)){
		if(!TBinaryXMLReader_Init(&self->fXMLReader.uBinary, myclass->fBinaryXMLReaderClass, &self->fTokenResolver.fBase, (slim_opaque)self))
			return slim_false;
		self->fXMLReader.uBinary.fTokenizeModule.fHandleToken = BinaryWMLParser_HandleToken;
	}else{
		if(!TTextXMLReader_Init(&self->fXMLReader.uText, myclass->fTextXMLReaderClass, (slim_opaque)self))
			return slim_false;
		self->fXMLReader.uText.fTokenizeModule.fHandleToken = TextWMLParser_HandleToken;
	}

	TXMLReader_SetContentHandler(&self->fXMLReader.uReader, &self->fContentHandler);
	TXMLReader_SetErrorHandler(&self->fXMLReader.uReader, &self->fErrorHandler);
	name = SLIM_T("http://xml.org/sax/properties/lexical-handler");
	TXMLReader_SetProperty(&self->fXMLReader.uReader, name, slim_strlen(name), (slim_opaque)&self->fLexicalHandler);

	self->fCallbacks.fUserData = (slim_opaque)self;
	self->fCallbacks.fNotifyEncoding = TXMLReader_WML_NotifyEncoding;
	self->fCallbacks.fHandleReferenceProc = TXMLReader_WML_HandleReference;
	self->fCallbacks.fHandleEntityProc = TXMLReader_WML_HandleEntity;

	name = SLIM_T("http://access.co.jp/sax/properties/callbacks");
	TXMLReader_SetProperty(&self->fXMLReader.uReader, name, slim_strlen(name), (slim_opaque)&self->fCallbacks);

	name = SLIM_T("http://access.co.jp/sax/properties/cdata-formatter");
	TXMLReader_SetProperty(&self->fXMLReader.uReader, name, slim_strlen(name), (slim_opaque)&self->fBase.fCDATAFormatter);

	if(TWMLParser_DoesIgnoreGrammarError(self)){
		name = SLIM_T("http://access.co.jp/sax/features/ignore-grammer-error");
		TXMLReader_SetFeature(&self->fXMLReader.uReader, name, slim_strlen(name), slim_true);
	}
	if(TWMLParser_DoesPermitInvalidReference(self)){
		name = SLIM_T("http://access.co.jp/sax/features/permit-invalid-reference");
		TXMLReader_SetFeature(&self->fXMLReader.uReader, name, slim_strlen(name), slim_true);

		if(!TWMLParser_ContentIsWMLC(self)){
			TXMLTokenizer *xmltokenizer = (TXMLTokenizer *)&self->fXMLReader.uText.fTokenizer;
			TxxMLTokenizer_ClearFlag(&xmltokenizer->fBase, SLIM_xxMLTKNZ_FLAG_STRICT);

			for(i=0; i < SLIM_CDATAFMT_CASEs; i++){
				TCDATAFormatter_AddFlag(&self->fBase.fCDATAFormatter, i, SLIM_CDATAFORMAT_FLAG_PermitInvalidRef);
			}
		}
	}
	return slim_true;
}

static void
TWMLParserContext_Initialize(TWMLParserContext *self)
{
	self->fCurrentElement = slim_pix_nil;
	self->fFlag = SLIM_FLAG_NONE;
}

static void
TWMLParser_InitCDATAFormatter(TContentParser *base)
{
	slim_int i;
	TCDATAFormatter_SetParseReferenceProc(&base->fCDATAFormatter, TWMLParser_ParseReference);
	for(i=0; i < SLIM_CDATAFMT_CASEs; i++){
		TCDATAFormatter_AddFlag(&base->fCDATAFormatter, i, SLIM_CDATAFORMAT_FLAG_AsXML);
	}
}

static slim_bool
TWMLParser_Initialize( TContentParser *base, TContentParserClass *in_class,
		       TContent in_content, TNetDoc *in_netdoc,
		       TPageOutline *in_outline )
{
	TWMLParser *self = ( TWMLParser *)base;
	TWMLParserClass *myclass = (TWMLParserClass *)in_class;
	TURLString url;

	self->fFlag = SLIM_FLAG_NONE;
	self->fContentType = TContent_ContentType(self->fBase.fContent);
		
	TWMLParserContext_Initialize(&self->fContext);

	TWMLParser_InitHandlers(self);
	TWMLTokenResolver_Init(&self->fTokenResolver, myclass->fTokenResolverClass, (slim_opaque)self);
	if(!TWMLParser_InitReader(self))
		return slim_false;
	TXMLReaderInput_Initialize(&self->fInput, slim_nil, 0,
				   TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter),
				   slim_false);
	url = TContent_URL(in_content);
	TXMLReaderInput_SetSystemID(&self->fInput, TURLString_Lock(url), TURLString_Length(url));
	TURLString_Unlock(url);

	return slim_true;
}

static TxxMLSchema *
TWMLParser_SelectDefaultSchema(TContentParser *self, slim_int in_ml_id, TxxMLSchema *in_schema)
{
	TxxMLSchema *schema;

	switch (in_ml_id) {
	case SLIM_xxML_WML:
	case SLIM_xxML_ANON:
		if (TWMLParser_DoesIgnoreUnknowns((TWMLParser*)self)) {
			schema = TContentParser_FindSchemaBySchemaID(self, SLIM_xxMLSCHEMA_WML_LOOSE);
		} else {
			schema = TContentParser_FindSchemaBySchemaID(self, SLIM_xxMLSCHEMA_WML);
		}
		break;
	default:
		schema = TContentParser_FindInfoByID(self, in_ml_id)->fDefaultSchema;
		break;
	}
	return schema;
}

void
TWMLParser_Restart(TWMLParser *self)
{
	self->fFlag = SLIM_FLAG_NONE;
	TWMLParserContext_Initialize(&self->fContext);

	TReaderInput_Seek(&self->fInput.fBase, 0, SLIM_SEEK_SET);
	TReaderInput_SetEncoding(&self->fInput.fBase, TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter));
	TXMLReader_Tidy(&self->fXMLReader.uReader);
	TWMLParser_InitReader(self);
}

void
TWMLParser_Tidy( TContentParser *base )
{
	TWMLParser *self = (TWMLParser *)base;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		TXMLReader_Tidy(&self->fXMLReader.uReader);
		TXMLReaderInput_Finalize(&self->fInput);
	}
}

/****************
 * Class method *
 ****************/

static void
WMLParser_InitHandlerClasses(TWMLParserClass *in_class)
{
	XMLErrorHandler_Initialize(&in_class->fErrorHandlerClass);
	in_class->fErrorHandlerClass.fFatalError = TWMLParser_HandleFatalError;

	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);
	in_class->fContentHandlerClass.fEndDocument = TWMLParser_HandleEndDocument;
	in_class->fContentHandlerClass.fStartElement = TWMLParser_HandleStartElement;
	in_class->fContentHandlerClass.fEndElement = TWMLParser_HandleEndElement;
	in_class->fContentHandlerClass.fCharacters = TWMLParser_HandleCharacters;
	in_class->fContentHandlerClass.fIgnorableWhitespace = TWMLParser_HandleIgnorableWhitespace;
	
	XMLLexicalHandler_Initialize(&in_class->fLexicalHandlerClass);
	in_class->fLexicalHandlerClass.fStartCDATA = TWMLParser_HandleStartCDATA;
	in_class->fLexicalHandlerClass.fEndCDATA = TWMLParser_HandleEndCDATA;
	in_class->fLexicalHandlerClass.fStartDTD = TWMLParser_HandleStartDTD;
	in_class->fLexicalHandlerClass.fEndDTD = slim_nil;
	in_class->fLexicalHandlerClass.fComment = slim_nil;
	in_class->fLexicalHandlerClass.fStartEntity = slim_nil;
	in_class->fLexicalHandlerClass.fEndEntity = slim_nil;
}

void
WMLParser_Initialize(TWMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
					 TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
					 TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
					 TTextXMLReaderClass *in_textxmlreader, TBinaryXMLReaderClass *in_binaryxmlreader,
					 TWMLTokenResolverClass *in_tokenresolver_class)
{
	ContentParser_Initialize((TContentParserClass *)in_class, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);

	in_class->fBase.fStartProc = TWMLParser_Start;
	in_class->fBase.fParseProc = TWMLParser_Parse;
	in_class->fBase.fProgressProc = TWMLParser_Progress;
	in_class->fBase.fAbortProc = TWMLParser_Abort;
	in_class->fBase.fTidyProc = TWMLParser_Tidy;
	in_class->fBase.fTidyForRestartProc = TWMLParser_Tidy;
	in_class->fBase.fInitCDATAFormatter = TWMLParser_InitCDATAFormatter;
	in_class->fBase.fSelectDefaultSchema = TWMLParser_SelectDefaultSchema;

	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fReviseProc = slim_nil;
	WMLParser_InitHandlerClasses(in_class);
	in_class->fTextXMLReaderClass = in_textxmlreader;
	in_class->fBinaryXMLReaderClass = in_binaryxmlreader;
	in_class->fTokenResolverClass = in_tokenresolver_class;

	in_class->fTextXMLHandleTokenProc = TTextXMLReader_HandleToken;
	in_class->fBinaryXMLHandleTokenProc = TBinaryXMLReader_HandleToken;
}

void
WMLParser_Finalize(TWMLParserClass *in_class)
{
}

/*
 * WMLTokenResolver
 */

static slim_bool
TWMLTokenResolver_SetPublicID(TWBXMLTokenResolver *in_self, slim_char *in_s, slim_int in_len)
{
	if(!WMLSchema_DefaultIsKnownPublicID(in_s, in_len)){
		TWMLParser *parser = (TWMLParser *)TWBXMLTokenResolver_GetUserData(in_self);
		if(TWMLParser_DoesIgnoreUnknowns(parser)){
			SLIM_DP(("** recover from unknown public id **"));
			return slim_true;
		}
		return slim_false;
	}
	return slim_true;
}

SLIM_PRIVATE SLIM_ROM slim_int cSlim_WBXML_WMLTagTKID[] = {
/* 1B */	SLIM_TKID_WMLEL_pre,
/* 1C */	SLIM_TKID_WMLEL_a,
/* 1D */	SLIM_TKID_WMLEL_td,
/* 1E */	SLIM_TKID_WMLEL_tr,
/* 1F */	SLIM_TKID_WMLEL_table,
/* 20 */	SLIM_TKID_WMLEL_p,
/* 21 */	SLIM_TKID_WMLEL_postfield,
/* 22 */	SLIM_TKID_WMLEL_anchor,
/* 23 */	SLIM_TKID_WMLEL_access,
/* 24 */	SLIM_TKID_WMLEL_b,
/* 25 */	SLIM_TKID_WMLEL_big,
/* 26 */	SLIM_TKID_WMLEL_br,
/* 27 */	SLIM_TKID_WMLEL_card,
/* 28 */	SLIM_TKID_WMLEL_do,
/* 29 */	SLIM_TKID_WMLEL_em,
/* 2A */	SLIM_TKID_WMLEL_fieldset,
/* 2B */	SLIM_TKID_WMLEL_go,
/* 2C */	SLIM_TKID_WMLEL_head,
/* 2D */	SLIM_TKID_WMLEL_i,
/* 2E */	SLIM_TKID_WMLEL_img,
/* 2F */	SLIM_TKID_WMLEL_input,
/* 30 */	SLIM_TKID_WMLEL_meta,
/* 31 */	SLIM_TKID_WMLEL_noop,
/* 32 */	SLIM_TKID_WMLEL_prev,
/* 33 */	SLIM_TKID_WMLEL_onevent,
/* 34 */	SLIM_TKID_WMLEL_optgroup,
/* 35 */	SLIM_TKID_WMLEL_option,
/* 36 */	SLIM_TKID_WMLEL_refresh,
/* 37 */	SLIM_TKID_WMLEL_select,
/* 38 */	SLIM_TKID_WMLEL_small,
/* 39 */	SLIM_TKID_WMLEL_strong,
/* 3A */ -1,
/* 3B */	SLIM_TKID_WMLEL_template,
/* 3C */	SLIM_TKID_WMLEL_timer,
/* 3D */	SLIM_TKID_WMLEL_u,
/* 3E */	SLIM_TKID_WMLEL_setvar,
/* 3F */	SLIM_TKID_WMLEL_wml
};

static slim_bool
TWMLTokenResolver_GetTagString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *str;
	slim_int tkid, len;

	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0 ||
		inout_arg->fID < 0x1B || 0x3F < inout_arg->fID){
		str = SLIM_T(">UNKNOWN<"); len = 9;
		SLIM_DP(("** avoid unknown tag ID error **"));
	}else{
		tkid = cSlim_WBXML_WMLTagTKID[inout_arg->fID - 0x1B];
		if (tkid >= 0) {
			str = WMLElementInfo_GetItemName(tkid);
			len = WMLElementInfo_GetItemNameLen(tkid);
		} else {
			str = SLIM_T(""); len = 0;
		}
	}
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, len);
	inout_arg->fOutput.fAllocated = slim_false;
	return slim_true;
}

struct TWBXML_WMLAttrStartMapping_ {
	slim_short fName;	/* WML attribute TKID */
	slim_short fValPrefix;
};
typedef struct TWBXML_WMLAttrStartMapping_ TWBXML_WMLAttrStartMapping;

SLIM_PRIVATE SLIM_ROM TWBXML_WMLAttrStartMapping cSlim_WBXML_WMLAttrStartMapping[] = {
/* 05 */	{ SLIM_TKID_WMLAT_accept_charset, -1 },
/* 06 */	{ SLIM_TKID_WMLAT_align, SLIM_TKID_WMLVL_bottom },
/* 07 */	{ SLIM_TKID_WMLAT_align, SLIM_TKID_WMLVL_center },
/* 08 */	{ SLIM_TKID_WMLAT_align, SLIM_TKID_WMLVL_left },
/* 09 */	{ SLIM_TKID_WMLAT_align, SLIM_TKID_WMLVL_middle },
/* 0A */	{ SLIM_TKID_WMLAT_align, SLIM_TKID_WMLVL_right },
/* 0B */	{ SLIM_TKID_WMLAT_align, SLIM_TKID_WMLVL_top },
/* 0C */	{ SLIM_TKID_WMLAT_alt, -1 },
/* 0D */	{ SLIM_TKID_WMLAT_content, -1 },
/* 0E */ { -1, -1 },
/* 0F */	{ SLIM_TKID_WMLAT_domain, -1 },
/* 10 */	{ SLIM_TKID_WMLAT_emptyok, SLIM_TKID_WMLVL_false },
/* 11 */	{ SLIM_TKID_WMLAT_emptyok, SLIM_TKID_WMLVL_true },
/* 12 */	{ SLIM_TKID_WMLAT_format, -1 },
/* 13 */	{ SLIM_TKID_WMLAT_height, -1 },
/* 14 */	{ SLIM_TKID_WMLAT_hspace, -1 },
/* 15 */	{ SLIM_TKID_WMLAT_ivalue, -1 },
/* 16 */	{ SLIM_TKID_WMLAT_iname, -1 },
/* 17 */ { -1, -1 },
/* 18 */	{ SLIM_TKID_WMLAT_label, -1 },
/* 19 */	{ SLIM_TKID_WMLAT_localsrc, -1 },
/* 1A */	{ SLIM_TKID_WMLAT_maxlength, -1 },
/* 1B */	{ SLIM_TKID_WMLAT_method, SLIM_TKID_WMLVL_get },
/* 1C */	{ SLIM_TKID_WMLAT_method, SLIM_TKID_WMLVL_post },
/* 1D */	{ SLIM_TKID_WMLAT_mode, SLIM_TKID_WMLVL_nowrap },
/* 1E */	{ SLIM_TKID_WMLAT_mode, SLIM_TKID_WMLVL_wrap },
/* 1F */	{ SLIM_TKID_WMLAT_multiple, SLIM_TKID_WMLVL_false },
/* 20 */	{ SLIM_TKID_WMLAT_multiple, SLIM_TKID_WMLVL_true },
/* 21 */	{ SLIM_TKID_WMLAT_name, -1 },
/* 22 */	{ SLIM_TKID_WMLAT_newcontext, SLIM_TKID_WMLVL_false },
/* 23 */	{ SLIM_TKID_WMLAT_newcontext, SLIM_TKID_WMLVL_true },
/* 24 */	{ SLIM_TKID_WMLAT_onpick, -1 },
/* 25 */	{ SLIM_TKID_WMLAT_onenterbackward, -1 },
/* 26 */	{ SLIM_TKID_WMLAT_onenterforward, -1 },
/* 27 */	{ SLIM_TKID_WMLAT_ontimer, -1 },
/* 28 */	{ SLIM_TKID_WMLAT_optional, SLIM_TKID_WMLVL_false },
/* 29 */	{ SLIM_TKID_WMLAT_optional, SLIM_TKID_WMLVL_true },
/* 2A */	{ SLIM_TKID_WMLAT_path, -1 },
/* 2B */ { -1, -1 },
/* 2C */ { -1, -1 },
/* 2D */ { -1, -1 },
/* 2E */	{ SLIM_TKID_WMLAT_scheme, -1 },
/* 2F */	{ SLIM_TKID_WMLAT_sendreferer, SLIM_TKID_WMLVL_false },
/* 30 */	{ SLIM_TKID_WMLAT_sendreferer, SLIM_TKID_WMLVL_true },
/* 31 */	{ SLIM_TKID_WMLAT_size, -1 },
/* 32 */	{ SLIM_TKID_WMLAT_src, -1 },
/* 33 */	{ SLIM_TKID_WMLAT_ordered, SLIM_TKID_WMLVL_true },
/* 34 */	{ SLIM_TKID_WMLAT_ordered, SLIM_TKID_WMLVL_false },
/* 35 */	{ SLIM_TKID_WMLAT_tabindex, -1 },
/* 36 */	{ SLIM_TKID_WMLAT_title, -1 },
/* 37 */	{ SLIM_TKID_WMLAT_type, -1 },
/* 38 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_accept },
/* 39 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_delete },
/* 3A */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_help },
/* 3B */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_password },
/* 3C */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_onpick },
/* 3D */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_onenterbackward },
/* 3E */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_onenterforward },
/* 3F */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_ontimer },
/* 40 */ { -1, -1 },
/* 41 */ { -1, -1 },
/* 42 */ { -1, -1 },
/* 43 */ { -1, -1 },
/* 44 */ { -1, -1 },
/* 45 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_options },
/* 46 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_prev },
/* 47 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_reset },
/* 48 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_text },
/* 49 */	{ SLIM_TKID_WMLAT_type, SLIM_TKID_WMLVL_vnd_ },
/* 4A */	{ SLIM_TKID_WMLAT_href, -1 },
/* 4B */	{ SLIM_TKID_WMLAT_href, SLIM_TKID_WMLVL_http___ },
/* 4C */	{ SLIM_TKID_WMLAT_href, SLIM_TKID_WMLVL_https___ },
/* 4D */	{ SLIM_TKID_WMLAT_value, -1 },
/* 4E */	{ SLIM_TKID_WMLAT_vspace, -1 },
/* 4F */	{ SLIM_TKID_WMLAT_width, -1 },
/* 50 */	{ SLIM_TKID_WMLAT_xml_lang, -1 },
/* 51 */ { -1, -1 },
/* 52 */	{ SLIM_TKID_WMLAT_align, -1 },
/* 53 */	{ SLIM_TKID_WMLAT_columns, -1 },
/* 54 */	{ SLIM_TKID_WMLAT_class, -1 },
/* 55 */	{ SLIM_TKID_WMLAT_id, -1 },
/* 56 */	{ SLIM_TKID_WMLAT_forua, SLIM_TKID_WMLVL_false },
/* 57 */	{ SLIM_TKID_WMLAT_forua, SLIM_TKID_WMLVL_true },
/* 58 */	{ SLIM_TKID_WMLAT_src, SLIM_TKID_WMLVL_http___ },
/* 59 */	{ SLIM_TKID_WMLAT_src, SLIM_TKID_WMLVL_https___ },
/* 5A */	{ SLIM_TKID_WMLAT_http_equiv, -1 },
/* 5B */	{ SLIM_TKID_WMLAT_http_equiv, SLIM_TKID_WMLVL_Content_Type },
/* 5C */	{ SLIM_TKID_WMLAT_content, SLIM_TKID_WMLVL_application_vnd_wap_wmlc_charset_ },
/* 5D */	{ SLIM_TKID_WMLAT_http_equiv, SLIM_TKID_WMLVL_Expires },
/* 5E */	{ SLIM_TKID_WMLAT_accesskey, -1 },
/* 5F */	{ SLIM_TKID_WMLAT_enctype, -1 },
/* 60 */	{ SLIM_TKID_WMLAT_enctype, SLIM_TKID_WMLVL_application_x_www_form_urlencoded },
/* 61 */	{ SLIM_TKID_WMLAT_enctype, SLIM_TKID_WMLVL_multipart_form_data },
/* 62 */	{ SLIM_TKID_WMLAT_xml_space, SLIM_TKID_WMLVL_preserve },
/* 63 */	{ SLIM_TKID_WMLAT_xml_space, SLIM_TKID_WMLVL_default },
/* 64 */	{ SLIM_TKID_WMLAT_cache_control, SLIM_TKID_WMLVL_no_cache },
};

static slim_bool
TWMLTokenResolver_GetAttrStartString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *attr_str, *val_str;
	slim_int tkid, attr_len, val_len;

	inout_arg->fOutput.fCharSet =  SLIM_CHARSET_US_ASCII;
	inout_arg->fValPrefix.fCharSet =  SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0 || inout_arg->fID < 0x05 || 0x64 < inout_arg->fID){
		attr_str = SLIM_T(">UNKNOWN<"); attr_len = 9;
		val_str = SLIM_T(""); val_len = 0;
		SLIM_DP(("** recover from unknown startAttr ID error **"));
	}else{
		tkid = cSlim_WBXML_WMLAttrStartMapping[inout_arg->fID - 0x05].fName;
		if (tkid >= 0) {
			attr_str = WMLAttrInfo_GetItemName(tkid);
			attr_len = WMLAttrInfo_GetItemNameLen(tkid);
		} else {
			attr_str = SLIM_T(""); attr_len = 0;
		}
		tkid = cSlim_WBXML_WMLAttrStartMapping[inout_arg->fID - 0x05].fValPrefix;
		if (tkid >= 0) {
			val_str = WMLAttrValInfo_GetItemName(tkid);
			val_len = WMLAttrValInfo_GetItemNameLen(tkid);
		} else {
			val_str = SLIM_T(""); val_len = 0;
		}
	}
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, attr_str, attr_len);
	SLIM_SPLIT_SS_SET(inout_arg->fValPrefix.fString, val_str, val_len);
	inout_arg->fOutput.fAllocated = slim_false;
	inout_arg->fValPrefix.fAllocated = slim_false;
	return slim_true;
}

SLIM_PRIVATE SLIM_ROM slim_int cSlim_WBXML_WMLAttrValTKID[] = {
/* 85 */	SLIM_TKID_WMLVL__com_,
/* 86 */	SLIM_TKID_WMLVL__edu_,
/* 87 */	SLIM_TKID_WMLVL__net_,
/* 88 */	SLIM_TKID_WMLVL__org_,
/* 89 */	SLIM_TKID_WMLVL_accept,
/* 8A */	SLIM_TKID_WMLVL_bottom,
/* 8B */	SLIM_TKID_WMLVL_clear,
/* 8C */	SLIM_TKID_WMLVL_delete,
/* 8D */	SLIM_TKID_WMLVL_help,
/* 8E */	SLIM_TKID_WMLVL_http___,
/* 8F */	SLIM_TKID_WMLVL_http___www_,
/* 90 */	SLIM_TKID_WMLVL_https___,
/* 91 */	SLIM_TKID_WMLVL_https___www_,
/* 92 */ -1,
/* 93 */	SLIM_TKID_WMLVL_middle,
/* 94 */	SLIM_TKID_WMLVL_nowrap,
/* 95 */	SLIM_TKID_WMLVL_onpick,
/* 96 */	SLIM_TKID_WMLVL_onenterbackward,
/* 97 */	SLIM_TKID_WMLVL_onenterforward,
/* 98 */	SLIM_TKID_WMLVL_ontimer,
/* 99 */	SLIM_TKID_WMLVL_options,
/* 9A */	SLIM_TKID_WMLVL_password,
/* 9B */	SLIM_TKID_WMLVL_reset,
/* 9C */ -1,
/* 9D */	SLIM_TKID_WMLVL_text,
/* 9E */	SLIM_TKID_WMLVL_top,
/* 9F */	SLIM_TKID_WMLVL_unknown,
/* A0 */	SLIM_TKID_WMLVL_wrap,
/* A1 */	SLIM_TKID_WMLVL_www_,
};

static slim_bool
TWMLTokenResolver_GetAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *str;
	slim_int tkid, len;

	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0 ||
		inout_arg->fID < 0x85 || 0xA1 < inout_arg->fID){
		str = SLIM_T(">UNKNOWN<"); len = 9;
		SLIM_DP(("** recover from unknown attrValue ID error **"));
	}else{
		tkid = cSlim_WBXML_WMLAttrValTKID[inout_arg->fID - 0x85];
		if (tkid >= 0) {
			str = WMLAttrValInfo_GetItemName(tkid);
			len = WMLAttrValInfo_GetItemNameLen(tkid);
		} else {
			str = SLIM_T(""); len = 0;
		}
	}
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, len);
	inout_arg->fOutput.fAllocated = slim_false;
	return slim_true;
}

static slim_int
TWMLTokenResolver_GetExtensionAttrVal(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_int len;
	slim_char *str;
	slim_split_ss ss;

	if(inout_arg->fPage != 0 || inout_arg->fExt.fString.len < 0 ||
		inout_arg->fExt.fNum < 0 || inout_arg->fExt.fNum > 2)
		return SLIM_E_INVAL;

	/* just accept $() case. It will be handled in WMLPageMaker*/
	if(inout_arg->fExt.fString.len == 0)
		inout_arg->fExt.fNum = -1;				
 
	ss = inout_arg->fExt.fString;
	len = 9 + ss.len;
	str = slim_memory_alloc(len);
	if(!str)
		return SLIM_E_NOMEM;

	len = 0;
	len += slim_format_ss(str, SLIM_T("$("), 2);
	len += slim_format_ss(str + len, ss.s, ss.len);
	switch(inout_arg->fExt.fNum){
	case 0:
		SLIM_SPLIT_SS_SET(ss, SLIM_T(":esc)"), 5);
		break;
	case 1:
		SLIM_SPLIT_SS_SET(ss, SLIM_T(":unesc)"), 7);
		break;
	case 2:
		SLIM_SPLIT_SS_SET(ss, SLIM_T(":noesc)"), 7);
		break;
	default:
		SLIM_SPLIT_SS_SET(ss, SLIM_T(")"), 1);
		break;
	}
	len += slim_format_ss(str + len, ss.s, ss.len);

	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, len);
	inout_arg->fOutput.fAllocated = slim_true;
	return SLIM_E_OK;
}

static slim_int
slim_format_dollar_escape(slim_char *out_s, slim_char *in_s, slim_int in_len)
{
	slim_int count, i, j;
	SLIM_ASSERT(in_s);
	SLIM_ASSERT(in_len > 0);
	count = 0;
	for (i = j = 0; i < in_len; j++, i++) {
		if (out_s)
			out_s[j] = in_s[i];
		if (in_s[i] == SLIM_C('$')) {
			count++;
			if (out_s) {
				j++;
				out_s[j] = SLIM_C('$');
			}			
		}		
	}
	return in_len + count;
	
}

static slim_int
TWMLTokenResolver_ResolveString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_byte* buf;
	slim_int escaped_len;
	
	escaped_len = slim_format_dollar_escape(slim_nil, inout_arg->fStr.fString.s, inout_arg->fStr.fString.len);
	if (escaped_len == inout_arg->fStr.fString.len) {
		inout_arg->fOutput.fString = inout_arg->fStr.fString;
		inout_arg->fOutput.fCharSet = inout_arg->fStr.fCharSet;
		inout_arg->fOutput.fAllocated = slim_false;
		return SLIM_E_OK;
	}
	buf = slim_memory_alloc(escaped_len);
	if (!buf)
		return SLIM_E_NOMEM;
	slim_format_dollar_escape(buf, inout_arg->fStr.fString.s, inout_arg->fStr.fString.len);
	
	inout_arg->fOutput.fString.s = buf;
	inout_arg->fOutput.fString.len = escaped_len;	
	inout_arg->fOutput.fCharSet = inout_arg->fStr.fCharSet;
	inout_arg->fOutput.fAllocated = slim_true;
	return SLIM_E_OK;
}

static slim_int
TWMLTokenResolver_ResolveEntity(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_split_ss ss;
	slim_byte one_char[4];
	slim_int len, escaped_len, encoding;
	slim_char* buf;	
	TWMLParser *parser = (TWMLParser *)TWBXMLTokenResolver_GetUserData(in_self);
	encoding = TBinaryXMLReader_GetOutputEncoding(&parser->fXMLReader.uBinary);

	one_char[0] = (slim_char)((inout_arg->fEnt.fEntCode & 0xFF000000) >> 24);
	one_char[1] = (slim_char)((inout_arg->fEnt.fEntCode & 0x00FF0000) >> 16);
	one_char[2] = (slim_char)((inout_arg->fEnt.fEntCode & 0x0000FF00) >> 8);
	one_char[3] = (slim_char)(inout_arg->fEnt.fEntCode & 0x000000FF);

	SLIM_SPLIT_SS_SET(ss, one_char, 4);
	len = CharSet_Convert(slim_nil, &ss, encoding, inout_arg->fEnt.fCharSet);

	if (len < 1)
		return SLIM_E_INVAL;
	buf = slim_memory_alloc(len);
	if (!buf)
		return SLIM_E_NOMEM;
	len = CharSet_Convert(buf, &ss, encoding, inout_arg->fEnt.fCharSet);
	escaped_len = slim_format_dollar_escape(slim_nil, buf, len);
	if (escaped_len != len) {
		slim_char* ptr;
		ptr = slim_memory_alloc(escaped_len);
		if (!ptr) {
			slim_memory_free(buf);
			return SLIM_E_NOMEM;
		}
		slim_format_dollar_escape(ptr, buf, len);
		slim_memory_free(buf);
		len = escaped_len;
		buf = ptr;
	}
	inout_arg->fOutput.fAllocated = slim_true;
	inout_arg->fOutput.fCharSet = encoding;
	inout_arg->fOutput.fString.s = buf;
	inout_arg->fOutput.fString.len = len;
	return SLIM_E_OK;
}

static slim_int
TWMLTokenResolver_HandleExtensionTag(TWBXMLTokenResolver *in_self, TBinaryXMLReader *in_reader, TWBXMLTokenResolverArg *inout_arg)
{
	slim_int err;
	TWBXMLTokenResolverArg arg;

	arg = *inout_arg;
	
	err = TWMLTokenResolver_GetExtensionAttrVal(in_self, &arg);
	if(err == SLIM_E_NOMEM){
		err = SLIM_TKHNDL_E_NOMEM;
	}
	else if(err != SLIM_E_OK){
		TXMLReader_NewAndHandleSAXParseException(&in_reader->fBase, SLIM_XMLERR_TYPE_GRAMMAR,
			(slim_opaque)SLIM_XMLERR_GV_content);
		err = SLIM_SAXHNDL_E_PARSE;
	}
	else{
		err = TXMLContentHandler_Characters(TXMLReader_GetContentHandler(&in_reader->fBase), arg.fOutput.fString.s, 0, arg.fOutput.fString.len);
		TWBXMLTokenResolverArg_Tidy(&arg);
	}
	return err;
}

void
TWMLTokenResolver_Init(TWMLTokenResolver *self, TWMLTokenResolverClass *in_class, slim_opaque in_userdata)
{
	TWBXMLTokenResolver_Init(&self->fBase, &in_class->fBase, in_userdata);
}

void
WMLTokenResolver_Initialize(TWMLTokenResolverClass *in_class)
{
	WBXMLTokenResolver_Initialize(&in_class->fBase);
	in_class->fBase.fSetPublicID = TWMLTokenResolver_SetPublicID;
	in_class->fBase.fGetTagString = TWMLTokenResolver_GetTagString;
	in_class->fBase.fGetAttrStartString = TWMLTokenResolver_GetAttrStartString;
	in_class->fBase.fGetAttrValString = TWMLTokenResolver_GetAttrValString;
	in_class->fBase.fHandleExtensionTag = TWMLTokenResolver_HandleExtensionTag;
	in_class->fBase.fGetExtensionAttrValString = TWMLTokenResolver_GetExtensionAttrVal;
	in_class->fBase.fResolveStringInContent = TWMLTokenResolver_ResolveString;
	in_class->fBase.fResolveStringAttrVal = TWMLTokenResolver_ResolveString;
	in_class->fBase.fResolveEntity = TWMLTokenResolver_ResolveEntity;
}

void
WMLTokenResolver_Finalize(TWMLTokenResolverClass *in_class)
{
}

#endif /*SLIM_CONFIG_USE_WML*/
