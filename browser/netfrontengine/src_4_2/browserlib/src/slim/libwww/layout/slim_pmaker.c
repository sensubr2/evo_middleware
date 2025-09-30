/*
	slim_pmaker.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

static slim_bool
TPageMaker_RegisterClientPull_Default(TPageMaker *self, slim_char *in_url, slim_int in_url_len, slim_int in_time) 
{
	slim_int err, chset;
	TURLString url = slim_nil;
	TPageDepot *depot = TPageMaker_PageDepot(self);

	if (in_url_len > 0) {
		chset = TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self));
		err = slim_www_make_html_url(TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
			in_url, in_url_len, chset, &TPageMaker_Browser(self)->fURLSchemeInfoClass,
			TPageMaker_Pane(self), &url, slim_nil);
		if (err == SLIM_E_NOMEM)
			return slim_false;
	}
	if (!url) {
		/* if url is omitted or invalid, use self url */
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(TContent_URL(TPageMaker_Pane(self)->fContent) != slim_nil);
#endif
		url = URLString_NewUS(TContent_URL(TPageMaker_Pane(self)->fContent));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!url)
			return slim_false;
#endif
	}

	if (depot->fClientPullURL)
		TURLString_Delete(depot->fClientPullURL);
	depot->fClientPullURL = url;
	depot->fClientPullTime = in_time;
	if (in_time == 0)
		depot->fFlag |= SLIM_DEPOT_REPLACE_IN_CLIENTPULL;
	return slim_true;
}

/* utility */

slim_bool
TPageMaker_CheckRefreshHeader(TPageMaker *self)
{
	slim_bool ok;
	TContent cont;
	TString http_header;
	slim_offlen value;

	SLIM_OFFLEN_UNINITIALIZE(value);

	if(!TPageMaker_BrowserPref(self)->fPriorityOverMetaHTTPEquiv_refresh
	   && TPageMaker_PageDepot(self)->fClientPullTime != -1)
		return slim_true;

	cont = TPageMaker_Pane(self)->fContent;
	if(!TContent_FindHTTPHeaderByCS(cont, SLIM_T("refresh:"), &value))
		return slim_true;

	http_header = TContent_HTTPHeader(cont);
	
	ok = TPageMaker_CheckMETA_refresh(self, TString_Lock(http_header) + value.off, value.len);
	TString_Unlock(http_header);

	return ok;
}

slim_bool
TPageMaker_CheckMETA_refresh(TPageMaker *self, slim_char *in_cont, slim_int in_len)
{
	slim_int time;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[1], in_cont, in_len);

	if(!slim_www_parse_refresh(&ss[1], &time, &ss[0]))
		return slim_true;

	if (self->fClass->fRegisterClientPullProc)
		return (*self->fClass->fRegisterClientPullProc)(self, ss[0].s, ss[0].len, time);
	else
		return TPageMaker_RegisterClientPull_Default(self, ss[0].s, ss[0].len, time); 
}

static void
TPageMaker_CheckMETA_ApplyCacheControl(TPageMaker *self, slim_char *in_name, slim_int in_len, slim_time *in_expire, slim_bool in_max_age, slim_bool in_no_cache, slim_bool in_no_store, slim_bool is_must_revalidate)
{
	TContent content;
	iTContent *icontent;
	TContentSpec spec;
	slim_int pagemaker_type;

	content = TPageMaker_Pane(self)->fContent;
	pagemaker_type = self->fClass->fPageMakerType;

	if (TPageMaker_BrowserPref(self)->fPriorityOverMetaHTTPEquiv_cache_control) {
		slim_offlen val;
		if (TContent_FindHTTPHeaderBySS(content, in_name, in_len, &val)) {
			return;
		}
	}

	icontent = TContent_Locate(content);
	spec = icontent->fContentSpec;
	if (in_expire) {
		if (!(TContentSpec_IsMETAMaxAgeSpecified(spec) ||
			  ((!in_max_age) && TContentSpec_IsMETAExpiresSpecified(spec)))) {
			TContentCoreSpec corespec = TContentSpec_CoreSpec(spec);
			iTContentCoreSpec *icorespec = TContentCoreSpec_Locate(corespec);

			if (pagemaker_type != SLIM_PAGEMAKER_WML || 
				(pagemaker_type == SLIM_PAGEMAKER_WML && icorespec->fExpireType != SLIM_CONTENT_EXPIRE_MUST_REVALIDATE)) {
				TContentSpec_SetExpires(spec, in_expire);
				if (in_max_age)
					TContentSpec_SetMETAMaxAgeSpecified(spec, slim_true);
				else
					TContentSpec_SetMETAExpiresSpecified(spec, slim_true);
			}
			TContentCoreSpec_Unlocate(corespec);
		}
	}
	if (in_no_cache) {
		TContentSpec_SetHistoryOnly(spec, slim_true);
	}
	if (in_no_store) {
		TContentSpec_SetMemoryOnly(spec, slim_true);
	}
	if (pagemaker_type == SLIM_PAGEMAKER_WML && is_must_revalidate) {
		TContentSpec_SetRevalidate(spec);
	}
	TContent_Unlocate(content);
}

static slim_bool
TPageMaker_CheckMETA_robots(TPageMaker *self, slim_char *in_cont, slim_int in_len)
{
	TPageDepot *depot;
	slim_split_ss ss[2];
	slim_bool split;

	depot = TPageMaker_PageDepot(self);

	SLIM_SPLIT_SS_SET(ss[0], in_cont, in_len);
	split = slim_true;
	while (split) {
		split = slim_splboth_char(ss, SLIM_C(','));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("nofollow"), 8) ||
			slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("none"), 4))
			depot->fFlag |= SLIM_DEPOT_ROBOTS_NOFOLLOW;
	}

	return slim_true;
}

/* test case:
 * OK:
 * <meta http-equiv="refresh" content="2.88     url    = 'http://www.yahoo.co.jp "/>
 * <meta http-equiv="refresh" content="2.88  ;;;  ;;; ;;; url    = 'http://www.yahoo.co.jp "/>
 * NG:
 * <meta http-equiv="refresh" content="2; u ; url = http://www.yahoo.co.jp "/>
 * <meta http-equiv="refresh" content="; url = http://www.yahoo.co.jp "/>
 *
 * cf. see other browsers.
 */
slim_bool
TPageMaker_CheckMETA_http_equiv(TPageMaker *self, slim_pix in_meta_pix)
{
	slim_char *text;
	slim_bool result;
	slim_int err, max_age;
	slim_offlen equivol, contol;
	TURLString url;
	slim_time expire, *p_expire;
	slim_offlen off_len;
	slim_time response_time, date_header_time;
	slim_bool response_time_is_valid, date_header_is_specified, expires_is_valid;
	slim_bool max_age_specified = slim_false, no_cache = slim_false, no_store = slim_false;
	TPageOutline *outline = TPageMaker_PageOutline(self);
	TContent content = TPageMaker_Pane(self)->fContent;	
	TString header;

	SLIM_OFFLEN_UNINITIALIZE(equivol);
	SLIM_OFFLEN_UNINITIALIZE(contol);
	SLIM_UNINITIALIZE(date_header_time.day = date_header_time.msec = 0);

	if(!TBrowserPane_EnableMetaHTTPEquiv(self->fPane))
		return slim_true;

	if(!TPageOutline_FindElementAttributeBySS(outline, in_meta_pix, SLIM_T("http-equiv"), 10, SLIM_xxML_ANON, &equivol.off, &equivol.len)){
		return slim_true;
	}
	if(!TPageOutline_FindElementAttributeBySS(outline, in_meta_pix, SLIM_T("content"), 7, SLIM_xxML_ANON, &contol.off, &contol.len)){
		return slim_true;
	}
	text = TPageOutline_LockContentString(outline, 0);
		
	result = slim_true;
	TContent_Time(content, &response_time);
	response_time_is_valid = (response_time.msec != 0 || response_time.day != 0);
	header = TContent_HTTPHeader(content);
	if (header) {
		slim_char *s;
		s = TString_Locate(header);
		date_header_is_specified = TContent_FindHTTPHeaderByID(content, SLIM_TKID_HPHDR_Date_, &off_len) &&
			off_len.len > 0 &&
			slim_time_parse(s + off_len.off, off_len.len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &date_header_time);
		TString_Unlocate(header);
	} else {
		date_header_is_specified = slim_false;
	}
	
	if (slim_ss_istreq_ss(text + equivol.off, equivol.len, SLIM_SS("refresh"))){
		if(TPageMaker_PageDepot(self)->fClientPullTime == -1)
			result = TPageMaker_CheckMETA_refresh(self, text + contol.off, contol.len);
	} else if (slim_ss_istreq_ss(text + equivol.off, equivol.len, SLIM_SS("expires"))) {		
		expires_is_valid = slim_false;
		if (slim_time_parse(text + contol.off, contol.len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &expire)){			
			expires_is_valid = slim_true;
			/* find date header and calc the age value, and use current time as base time */
			if (response_time_is_valid && date_header_is_specified) {
				slim_int diff;
				diff = slim_time_difference_sec(&expire, &date_header_time);
				if (diff < 0)
					diff = 0;
				expire = response_time;
				slim_time_offset_sec(&expire, diff);
			}			
		} else if (response_time_is_valid) {
			expires_is_valid = slim_true;
			expire = response_time;			
		}
		if (expires_is_valid)
			TPageMaker_CheckMETA_ApplyCacheControl(self, text + equivol.off, equivol.len, &expire, max_age_specified, slim_false, slim_false, slim_false);
	} else if ((slim_ss_istreq_ss(text + equivol.off, equivol.len, SLIM_SS("pragma")) ||
		    slim_ss_istreq_ss(text + equivol.off, equivol.len, SLIM_SS("cache-control")))) {
		slim_bool must_validate = slim_false;
		slim_inet_read_cache_control(text + contol.off, contol.len, &max_age, &no_cache, &no_store, &must_validate);
		if(max_age >= 0){
			p_expire = &expire;
			max_age_specified = slim_true;
			/* use current time as base time, if current time is not valid, use Date: header */
			if (response_time_is_valid) {
				expire = response_time;
			} else if (date_header_is_specified) {
				expire = date_header_time;
			} else {
				/* if not, expire immediately (current time is day=msec=0) */
				expire.day = expire.msec = max_age = 0;
			}
			slim_time_offset_sec(&expire, max_age);
		}else{
			p_expire = slim_nil;
		}
		TPageMaker_CheckMETA_ApplyCacheControl(self, text + equivol.off, equivol.len, p_expire, max_age_specified, no_cache, no_store, must_validate);
	} else if (slim_ss_istreq_ss(text + equivol.off, equivol.len, SLIM_SS("Set-Cookie"))) {
		url = TContent_URL(content);
		err = THTTPCookies_SetCookie(&(TBrowser_HTTPStreamClass(TPageMaker_Browser(self))->fCookie),
					     url, text + contol.off, contol.len);
		result = (err != SLIM_E_NOMEM);
	}
	TPageOutline_UnlockContentString(outline);
	return result;
}

slim_bool
TPageMaker_CheckMETA_name(TPageMaker *self, slim_pix in_meta_pix)
{
	slim_char *text;
	slim_int result;
	slim_offlen nameol, contol;
	TPageOutline *outline;

	SLIM_OFFLEN_UNINITIALIZE(nameol);
	SLIM_OFFLEN_UNINITIALIZE(contol);

	result = slim_true;
	outline = TPageMaker_PageOutline(self);
	if(!TPageOutline_FindElementAttributeBySS(outline, in_meta_pix, SLIM_T("name"), 4, SLIM_xxML_ANON, &nameol.off, &nameol.len))
		return slim_true;
	if(!TPageOutline_FindElementAttributeBySS(outline, in_meta_pix, SLIM_T("content"), 7, SLIM_xxML_ANON, &contol.off, &contol.len))
		return slim_true;
	text = TPageOutline_LockContentString(outline, 0);
	if (slim_ss_istreq_ss(text + nameol.off, nameol.len, SLIM_SS("robots")))
		result = TPageMaker_CheckMETA_robots(self, text + contol.off, contol.len);
	TPageOutline_UnlockContentString(outline);
	return result;
}


/*
 * Class method
 */

void
PageMaker_Initialize( TPageMakerClass *in_class )
{
	slim_memset(in_class, 0, sizeof(TPageMakerClass));
}

slim_int
TPageMaker_Progress(TPageMaker *self)
{
	slim_int poll = SLIM_POLL_DONE;
	TBrowser *browser;

	if (self->fClass && self->fClass->fProgressProc) {
		browser = TPageMaker_Browser(self);
		if (browser->fBrowserFlag & SLIM_BROWSER_IN_PMAKERPROGRESS)
			return SLIM_POLL_CONTINUE;
		browser->fBrowserFlag |= SLIM_BROWSER_IN_PMAKERPROGRESS;
		SLIM_LOG_FUNCENTER(TPageMakerClass, ProgressProc, self, (""));
		poll = (*self->fClass->fProgressProc)(self);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
		browser->fBrowserFlag &= ~SLIM_BROWSER_IN_PMAKERPROGRESS;
		if (!(poll & SLIM_POLL_DONEBIT)
		   && self->fNetDoc 
		   && SLIM_POLL_FLAG(self->fNetDoc->fFlag) == SLIM_POLL_ERROR) {
			poll = SLIM_POLL_ERROR;
		}
	}
	return poll;
}

void
TPageMaker_Tidy( TPageMaker *self, slim_int in_reason )
{
	if(self->fClass && self->fClass->fTidyProc)
		self->fClass->fTidyProc(self, in_reason);
	self->fClass = slim_nil;
}

void
TPageMaker_Abort( TPageMaker *self )
{
	if(self->fClass && self->fClass->fAbortProc)
		self->fClass->fAbortProc(self);
}

slim_bool
TPageMaker_Start(TPageMaker *self, TPageMakerClass *in_class,
		TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	TPageEditor *editor = &in_pane->fPageLayout.fPageEditor;

	self->fClass = in_class;
	self->fNetDoc = in_netdoc;
	self->fPageOutline = &in_netdoc->fPageOutline;
	self->fPane = in_pane;
	self->fPageLayout = &in_pane->fPageLayout;

	self->fAWSPane = in_pane->fAWSPane;
	self->fAWSInterface = in_pane->fBrowserWindow->fAWSInterface;
	self->fPageEditor = editor;

	TPageEditor_SetNetDoc(editor, in_netdoc);
	TEditorBeforeThis_Initialize(&self->fBeforeThis);

	if (!self->fClass->fStartProc(self, in_class, in_netdoc, in_pane)) {
		self->fClass = slim_nil;
		return slim_false;
	}
	if (!TPageEditor_PrepareElementRoot(editor, slim_nil)) {
		if (self->fClass->fTidyProc) {
			(*self->fClass->fTidyProc)(self, SLIM_PANE_TIDY_DELETE);
		}
		self->fClass = slim_nil;
		return slim_false;
	}
	return slim_true;
}

slim_int
TPageMaker_DoChainNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_pix)
{
	if (!self->fClass->fDoChainNodeProc)
		return SLIM_E_GENERIC;
	return (*self->fClass->fDoChainNodeProc)(self, in_parent_pix, in_before_this, in_child_pix);
}

slim_int
TPageMaker_DoUnchainNode(TPageMaker *self, slim_pix in_pix)
{
	if (!self->fClass->fDoUnchainNodeProc)
		return SLIM_E_GENERIC;
	return (*self->fClass->fDoUnchainNodeProc)(self, in_pix);
}

slim_int
TPageMaker_DoDeleteNode(TPageMaker *self, slim_pix in_pix)
{
	if (!self->fClass->fDoDeleteNodeProc)
		return SLIM_E_GENERIC;
	return (*self->fClass->fDoDeleteNodeProc)(self, in_pix);
}

slim_int
TPageMaker_InsertBeforeNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	slim_int err;

	if (!self->fClass->fInsertBeforeNodeProc)
		return SLIM_E_GENERIC;
	err = (*self->fClass->fInsertBeforeNodeProc)(self, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, in_invoker);
	if (err == SLIM_E_OK) {
		SLIM_LOG_FUNCENTER(TPageMaker, Progress, self, ("(TPageMaker_InsertBeforeNode)"));
		TPageMaker_Progress(self);
		SLIM_LOG_FUNCEXIT((""));
	}
	return err;
}

slim_int
TPageMaker_RemoveChildNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	slim_int err;

	if (!self->fClass->fRemoveChildNodeProc)
		return SLIM_E_GENERIC;
	err = (*self->fClass->fRemoveChildNodeProc)(self, in_parent_pix, in_child_start_pix, in_child_end_pix, in_invoker);
	if (err == SLIM_E_OK) {
		SLIM_LOG_FUNCENTER(TPageMaker, Progress, self, ("(TPageMaker_RemoveChildNode)"));
		TPageMaker_Progress(self);
		SLIM_LOG_FUNCEXIT((""));
	}
	return err;
}

slim_int
TPageMaker_ReplaceChildNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker)
{
	slim_int err;

	if (!self->fClass->fReplaceChildNodeProc)
		return SLIM_E_GENERIC;
	err = (*self->fClass->fReplaceChildNodeProc)(self, in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix, in_invoker);
	if (err == SLIM_E_OK) {
		SLIM_LOG_FUNCENTER(TPageMaker, Progress, self, ("(TPageMaker_ReplaceChildNode)"));
		TPageMaker_Progress(self);
		SLIM_LOG_FUNCEXIT((""));
	}
	return err;
}

slim_int
TPageMaker_ReplaceElement(TPageMaker *self, slim_pix in_parent_pix, slim_int in_replace_type,
	slim_pix in_partial_root_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	slim_int err;

	if (!self->fClass->fReplaceElementProc)
		return SLIM_E_GENERIC;
	err = (*self->fClass->fReplaceElementProc)(self, in_parent_pix,
		in_replace_type, in_partial_root_pix, in_requester, in_invoker);
	if (TPageMaker_Browser(self)->fBrowserFlag & SLIM_BROWSER_IN_SCRIPTPROGRESS) {
		if (err == SLIM_E_OK) {
			SLIM_LOG_FUNCENTER(TPageMaker, Progress, self, ("(TPageMaker_ReplaceElement)"));
			TPageMaker_Progress(self);
			SLIM_LOG_FUNCEXIT((""));
		}
	}
	return err;
}

slim_int
TPageMaker_InsertElement(TPageMaker *self, slim_pix in_parent_pix, slim_int in_replace_type,
	slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	slim_int err;

	if (!self->fClass->fInsertElementProc)
		return SLIM_E_GENERIC;
	err = (*self->fClass->fInsertElementProc)(self, in_parent_pix,
		in_replace_type, in_child_start_pix, in_child_end_pix, in_invoker);
	if (err == SLIM_E_OK) {
		SLIM_LOG_FUNCENTER(TPageMaker, Progress, self, ("(TPageMaker_InsertElement)"));
		TPageMaker_Progress(self);
		SLIM_LOG_FUNCEXIT((""));
	}
	return err;
}

slim_int
TPageMaker_RequestRePagemake(TPageMaker *self, slim_pix in_pix, slim_int in_flag)
{
	if (!self->fClass->fRequestRePagemakeProc)
		return SLIM_E_GENERIC;
	return (*self->fClass->fRequestRePagemakeProc)(self, in_pix, in_flag);
}

slim_int
TPageMaker_QueryModifyAttribute(TPageMaker *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag)
{
	if (self->fClass->fQueryModifyAttributeProc == slim_nil)
		return SLIM_E_NOTSUPPORTED;
	return (*self->fClass->fQueryModifyAttributeProc)(self, in_outline_pix, in_nameid, out_flag);
}

slim_int
TPageMaker_NotifyModifyAttribute(TPageMaker *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_char *in_value_s, slim_int in_value_len, TInvokerInfo *in_invoker)
{
	if (!self->fClass->fNotifyModifyAttributeProc)
		return SLIM_E_OK;
	return (*self->fClass->fNotifyModifyAttributeProc)(self, in_outline_pix, in_nameid, in_value_s, in_value_len, in_invoker);
}

slim_int
TPageMaker_ModifyTextData(TPageMaker *self, slim_pix in_pix,
						  slim_int in_off, slim_int in_len, slim_int in_diff, TInvokerInfo *in_invoker)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TEditorItem_TextNode *text_node;
	TEditorItem_Paragraph *para;
	THTMLBox *box;
	slim_int y, dummy, err;
	slim_pix text_node_pix, text_pix, para_pix;

	/* Ugh!: should not use HTMLBox */
	box = TPageMaker_LocateItem(self, in_pix);
	switch(box->uObject.fBase.fType->fID) {
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		text_node_pix = box->uText.fEditorTextNode;
		break;
	default:
		text_node_pix = slim_pix_nil;
		break;
	}
	TPageMaker_UnlocateItem(self, in_pix);
	if (!text_node_pix)
		return SLIM_E_OK;

	text_node = TPageEditor_LocateItem(editor, text_node_pix);

	SLIM_ASSERT(text_node->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
	text_pix = text_node->fBox;
	TPageEditor_UnlocateItem(editor, text_node_pix);
	if (text_pix == slim_pix_nil)
		return SLIM_E_OK;

	para_pix = TPageEditor_ParentItem(editor, text_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(editor, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);

	err = TPageEditor_ModifyText(editor, text_pix, in_off, in_len, in_diff, &y, text_node_pix, slim_false);
	if (err != SLIM_E_OK) {
		return err;
	}

	para = TPageEditor_LocateItem(editor, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
	TPageEditor_UnlocateItem(editor, para_pix);
	dummy = 0;
	TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
	TPageEditor_RequestReformatPartial(editor, para_pix, y);
	return SLIM_E_OK;
}

slim_int
TPageMaker_AppendTextData(TPageMaker *self, slim_pix in_pix,
	slim_int in_off, slim_int in_len, slim_int in_old_off, slim_int in_old_len)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TEditorItem_TextNode *text_node;
	TEditorItem_Paragraph *para;
	THTMLBox *box;
	slim_int outline_diff, y, dummy, err;
	slim_pix text_node_pix, text_pix, para_pix;

	box = TPageMaker_LocateItem(self, in_pix);
	text_node_pix = box->uText.fEditorTextNode;
	TPageMaker_UnlocateItem(self, in_pix);
	if (!text_node_pix)
		return SLIM_E_OK;
	text_node = TPageEditor_LocateItem(editor, text_node_pix);
	SLIM_ASSERT(text_node->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
	text_pix = text_node->fBox;
	TPageEditor_UnlocateItem(editor, text_node_pix);
	if (text_pix == slim_pix_nil)
		return SLIM_E_OK;

	para_pix = TPageEditor_ParentItem(editor, text_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(editor, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);

	outline_diff = in_off - in_old_off;
	err = TPageEditor_ModifyText(editor, text_pix, in_off, in_len, outline_diff, &y, text_node_pix, slim_true);
	if (err != SLIM_E_OK) {
		return err;
	}
	/* check whether the last textfragment has been formatted */
	if (y != SLIM_INT_MIN) {
		para = TPageEditor_LocateItem(editor, para_pix);
		para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
		TPageEditor_UnlocateItem(editor, para_pix);
		dummy = 0;
		TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
		TPageEditor_RequestReformatPartial(editor, para_pix, y);
	}

	return SLIM_E_OK;
}

slim_bool
TPageMaker_IsRequestingMutation(TPageMaker *self, slim_opaque in_requester)
{
	if (!self->fClass->fIsRequestingMutationProc)
		return slim_false;
	return (*self->fClass->fIsRequestingMutationProc)(self, in_requester);
}

slim_bool
TPageMaker_IsWaitForMutation(TPageMaker *self, slim_pix in_outline_pix)
{
	if (!self->fClass->fIsWaitForMutationProc)
		return slim_false;
	return (*self->fClass->fIsWaitForMutationProc)(self, in_outline_pix);
}

slim_bool
TPageMaker_IsWaitForFormat(TPageMaker *self, slim_pix in_outline_pix)
{
	if (!self->fClass->fIsWaitForFormatProc)
		return slim_false;
	return (*self->fClass->fIsWaitForFormatProc)(self, in_outline_pix);
}

slim_int
TPageMaker_NotifyCreateElement(TPageMaker *self, slim_pix in_outline_pix)
{
	if (!self->fClass->fNotifyCreateElementProc) {
		return SLIM_E_OK;
	}
	return (*self->fClass->fNotifyCreateElementProc)(self, in_outline_pix);
}

void
TPageMaker_NotifyWakeupPageStandBy(TPageMaker *self, slim_pix in_outline_pix)
{
	if (!self->fClass->fNotifyWakeupPageStandByProc) {
		return;
	}
	(*self->fClass->fNotifyWakeupPageStandByProc)(self, in_outline_pix);
}

#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_int
TPageMaker_SetStyleSheetDisabled(TPageMaker *self, slim_pix in_page_style_pix, slim_bool in_disabled)
{
	if (!self->fClass->fSetStyleSheetDisabledProc) {
		return SLIM_E_OK;
	}
	return (*self->fClass->fSetStyleSheetDisabledProc)(self, in_page_style_pix, in_disabled);
}
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
