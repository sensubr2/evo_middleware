/*
	slim_userscript.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_USERSCRIPT

#ifdef SLIM_CONFIG_DOM

/*
	pattern:
		http://foo.com/
		http://bar.com/*

	TBD:
		case sensitive or insensitive?
		.tld is NOT supported.
 */

static slim_bool
slim_userscript_match_url(slim_char *in_pattern_s, slim_int in_pattern_len, slim_char *in_text_s, slim_int in_text_len)
{
	while (in_pattern_len > 0) {
		if (in_pattern_s[0] == SLIM_C('*')) {
			return slim_true;
		}
		if (in_text_len <= 0 || in_pattern_s[0] != in_text_s[0]) {
			return slim_false;
		}
		SLIM_SS_INC(in_pattern_s, in_pattern_len);
		SLIM_SS_INC(in_text_s, in_text_len);
	}
	if (in_text_len == 0) {
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TUserScriptManager_ScriptMatchIncludeExclude(TUserScriptManager *self, slim_pix in_script_pix, TURLString in_url)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix;
	TOutlineItem *item;
	slim_bool match_include, match_exclude;
	slim_split_ss elem_ss;
	slim_int value_off, value_len, url_len;
	slim_bool found;
	slim_char *value_s, *url_s;

	value_len = value_off = 0;
	netdoc = TUserScriptManager_NetDoc(self);
	outline = TNetDoc_PageOutline(netdoc);
	match_include = slim_false;
	match_exclude = slim_false;
	url_s = TURLString_Lock(in_url);
	url_len = TURLString_Length(in_url);
	pix = TPageOutline_FirstChild(outline, in_script_pix);
	while (pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(outline, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			if (!TOutlineNameID_Lock(&item->uElement.fNameID, slim_true, &elem_ss)) {
				break;
			}
			if (match_include == slim_false && slim_ss_streq_ss(elem_ss.s, elem_ss.len, SLIM_T("include"), 7)) {
				found = TPageOutline_FindElementAttributeBySS(outline, pix, SLIM_T("url"), 3, SLIM_xxML_ANON, &value_off, &value_len);
				if (!found) {
					break;
				}
				value_s = TPageOutline_LocateContentString(outline, value_off);
				match_include = slim_userscript_match_url(value_s, value_len, url_s, url_len);
				TPageOutline_UnlocateContentString(outline);
			} else if (slim_ss_streq_ss(elem_ss.s, elem_ss.len, SLIM_T("exclude"), 7)) {
				found = TPageOutline_FindElementAttributeBySS(outline, pix, SLIM_T("url"), 3, SLIM_xxML_ANON, &value_off, &value_len);
				if (!found) {
					break;
				}
				value_s = TPageOutline_LocateContentString(outline, value_off);
				match_exclude = slim_userscript_match_url(value_s, value_len, url_s, url_len);
				TPageOutline_UnlocateContentString(outline);
			}
			TOutlineNameID_Unlock(&item->uElement.fNameID, slim_true);
			break;
		default:
			break;
		}
		TPageOutline_UnlocateItem(outline, pix);
		if (match_exclude) {
			break;
		}
		pix = TPageOutline_NextItem(outline, pix);
	}
	TURLString_Unlock(in_url);
	if (match_exclude) {
		return slim_false;
	}
	return match_include;
}

static slim_pix
TUserScriptManager_NewContentEntry(TUserScriptManager *self, slim_pix in_script_pix)
{
	TNetDoc *netdoc = TUserScriptManager_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TUserScriptContentEntry *entry;
	slim_pix entry_pix;
	slim_bool found;

	entry_pix = TPageOutline_FirstChild(outline, self->fContentEntryList);
	while (entry_pix != slim_pix_nil) {
		entry = TPageOutline_LocateItem(outline, entry_pix);
		found = (entry->fOutlinePix == in_script_pix);
		TPageOutline_UnlocateItem(outline, entry_pix);
		if (found)
			break;
		entry_pix = TPageOutline_NextItem(outline, entry_pix);
	}
	if (entry_pix == slim_pix_nil) {
		entry_pix = TPageOutline_NewItem(outline, sizeof(TUserScriptContentEntry));
		if (entry_pix == slim_pix_nil)
			return slim_pix_nil;
		entry = TPageOutline_LocateItem(outline, entry_pix);
		entry->fOutlinePix = in_script_pix;
		entry->fMIMEType = SLIM_MIME_UNKNOWN;
		entry->fContent = slim_nil;
		TPageOutline_UnlocateItem(outline, entry_pix);
		TPageOutline_ChainChildLast(outline, self->fContentEntryList, entry_pix);
	}
	return entry_pix;
}

static slim_int
TUserScriptManager_RequestContent(TUserScriptManager *self, slim_pix in_script_pix, slim_char *in_url_s, slim_int in_url_len, slim_int in_mimetype,
	slim_pix *out_content_entry_pix)
{
	TNetDoc *netdoc = TUserScriptManager_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	slim_int err, url_charset;
	slim_pix entry_pix;
	TUserScriptContentEntry *entry;
	TURLString base_url;
	TContent content;

	entry_pix = TUserScriptManager_NewContentEntry(self, in_script_pix);
	if (entry_pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	entry = TPageOutline_LocateItem(outline, entry_pix);
	content = entry->fContent;
	TPageOutline_UnlocateItem(outline, entry_pix);
	if (content != slim_nil) {
		*out_content_entry_pix = entry_pix;
		return SLIM_E_OK;
	}
	base_url = TNetDoc_BaseURL(netdoc);
	url_charset = TPageOutline_ContentStringCharSet(outline);
	err = (*self->fOpenContentProc)(self, base_url, in_url_s, in_url_len, url_charset, &content);
	if (err != SLIM_E_OK)
		return err;
	entry = TPageOutline_LocateItem(outline, entry_pix);
	entry->fContent = content;
	entry->fMIMEType = in_mimetype;
	TPageOutline_UnlocateItem(outline, entry_pix);
	*out_content_entry_pix = entry_pix;
	return SLIM_E_OK;
}

static slim_int
TUserScriptManager_ParseScript(TUserScriptManager *self, TPageDepot *in_depot, slim_pix in_page_thread_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
{
	TNetDoc *netdoc = TUserScriptManager_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TBrowserPane *author_pane;
	TPageOutline *author_outline;
	TPageThread_UserScript *page_thread;
	slim_int off, len, err;
	slim_char *str;
	slim_pix content_entry_pix, outline_pix;
	TCharSetInfo *charset_info;
	TUserScriptContentEntry *content_entry;
	TContent content;
	slim_vhandle content_vhandle;
	slim_split_ss ss;
	slim_char *src_str, *dest_str;
	slim_int mimetype, src_charset, dest_charset, src_len, dest_len;
	TURLString url;

	author_pane = TPageDepot_Pane(in_depot);
	author_outline = TBrowserPane_PageOutline(author_pane);
	if (TPageOutline_ContentStringCharSet(author_outline) < 0)
		return SLIM_E_IOSLEEP;

	page_thread = TPageDepot_LocateItem(in_depot, in_page_thread_pix);
	content_entry_pix = (slim_pix)page_thread->fUserData;
	TPageDepot_UnlocateItem(in_depot, in_page_thread_pix);

	content_entry = TPageOutline_LocateItem(outline, content_entry_pix);
	content = content_entry->fContent;
	outline_pix = content_entry->fOutlinePix;
	mimetype = content_entry->fMIMEType;
	TPageOutline_UnlocateItem(outline, content_entry_pix);

	if (content == slim_nil)
		return SLIM_E_NOTFOUND;
	if (!TContent_CheckDone(content))
		return SLIM_E_IOSLEEP;
	content_vhandle = TContent_Content(content);
	if (!content_vhandle)
		return SLIM_E_NOTFOUND;

	if (mimetype == SLIM_MIME_APPLICATION_X_BINARY_JAVASCRIPT) {
		dest_str = slim_vhandle_lock(content_vhandle);
		dest_len = TContent_ContentLength(content);
		url = TContent_URL(content);
		err = TPageDepot_ParseUserScript(in_depot, dest_str, dest_len, 1,
			SLIM_CHARSET_UNKNOWN, mimetype, slim_nil, 0, url, out_engine, out_thread);
		slim_vhandle_unlock(content_vhandle);
		return err;
	}

	off = len = 0;
	src_charset = SLIM_CHARSET_UTF_8;
	if (TPageOutline_FindElementAttributeBySS(outline, outline_pix, SLIM_T("charset"), 7, SLIM_xxML_ANON, &off, &len) && len > 0) {
		str = TPageOutline_LocateContentString(outline, off);
		charset_info = CharSetInfo_Find(str, len);
		if (charset_info)
			src_charset = charset_info->fBase.fID;
		TPageOutline_UnlocateContentString(outline);
	}
	dest_charset = TBrowserPane_InternalCharSet(author_pane);
	src_str = slim_vhandle_lock(content_vhandle);
	src_len = TContent_ContentLength(content);
	SLIM_SPLIT_SS_SET(ss, src_str, src_len);
	dest_len = CharSet_Convert(slim_nil, &ss, dest_charset, src_charset);
	dest_str = slim_memory_alloc(dest_len);
	if (!dest_str) {
		slim_vhandle_unlock(content_vhandle);
		return SLIM_E_NOMEM;
	}
	dest_len = CharSet_Convert(dest_str, &ss, dest_charset, src_charset);
	slim_vhandle_unlock(content_vhandle);
	err = TPageDepot_ParseUserScript(in_depot, dest_str, dest_len, 1,
		dest_charset, SLIM_MIME_UNKNOWN, slim_nil, 0, slim_nil, out_engine, out_thread);
	slim_memory_free(dest_str);
	return err;
}

static slim_int
UserScriptManager_ParseScriptProc(TPageDepot *in_depot, slim_pix in_page_thread_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
{
	TBrowser *browser = TPageDepot_Browser(in_depot);
	TUserScriptManager *manager = &browser->fUserScriptManager;

	return TUserScriptManager_ParseScript(manager, in_depot, in_page_thread_pix, out_engine, out_thread);
}

static slim_int
TUserScriptManager_NewPageThread(TUserScriptManager *self, slim_pix in_script_pix, slim_char *in_url_s, slim_int in_url_len, slim_int in_mimetype,
	TPageDepot *in_depot, slim_pix *inout_page_thread_pix)
{
	slim_pix content_entry_pix, page_thread_pix;
	slim_int err;

	if (in_mimetype == SLIM_MIME_APPLICATION_X_BINARY_JAVASCRIPT) {
		if (!(self->fUserScriptFlag & SLIM_USERSCRIPT_FLAG_ENABLE_BJS)) {
			return SLIM_E_NOTSUPPORTED;
		}
	}
	err = TUserScriptManager_RequestContent(self, in_script_pix, in_url_s, in_url_len, in_mimetype, &content_entry_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	err = TPageDepot_NewPageThread_UserScript(in_depot, (slim_opaque)content_entry_pix, UserScriptManager_ParseScriptProc, slim_nil, *inout_page_thread_pix, &page_thread_pix);
	if (err != SLIM_E_OK)
		return err;
	*inout_page_thread_pix = page_thread_pix;
	return err;
}

static slim_int
TUserScriptManager_SearchXMLDocument(TUserScriptManager *self, TURLString in_url, TPageDepot *in_depot, slim_pix in_page_thread_pix)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix root_pix, scriptlist_pix, script_pix;
	slim_bool found;
	slim_char *value_s, *type_s;
	slim_int value_off, value_len, type_off, type_len, mimetype, err;

	type_len = type_off = value_off = value_len = 0;
	netdoc = TUserScriptManager_NetDoc(self);
	outline = TNetDoc_PageOutline(netdoc);
	root_pix = TPageOutline_Root(outline);
	if (root_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	scriptlist_pix = TPageOutline_FirstChild(outline, root_pix);
	if (scriptlist_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	script_pix = TPageOutline_FirstChild(outline, scriptlist_pix);
	while (script_pix != slim_pix_nil) {
		if (!TUserScriptManager_ScriptMatchIncludeExclude(self, script_pix, in_url)) {
			goto next;
		}
		mimetype = SLIM_MIME_UNKNOWN;
		if (TPageOutline_FindElementAttributeBySS(outline, script_pix, SLIM_T("type"), 4, SLIM_xxML_ANON, &type_off, &type_len)) {
			type_s = TPageOutline_LockContentString(outline, type_off);
			mimetype = MIMEInfo_IDFindSS(&TPageDepot_Browser(in_depot)->fMIMEInfoClass, type_s, type_len);
			TPageOutline_UnlockContentString(outline);
		}
		found = TPageOutline_FindElementAttributeBySS(outline, script_pix, SLIM_T("src"), 3, SLIM_xxML_ANON, &value_off, &value_len);
		if (!found) {
			goto next;
		}
		value_s = TPageOutline_LockContentString(outline, value_off);
		err = TUserScriptManager_NewPageThread(self, script_pix, value_s, value_len, mimetype, in_depot, &in_page_thread_pix);
		TPageOutline_UnlockContentString(outline);
		if (err == SLIM_E_NOMEM) {
			return err;
		}
next:
		script_pix = TPageOutline_NextItem(outline, script_pix);
	}
	return SLIM_E_OK;
}

static slim_int
TUserScriptManager_Progress(TUserScriptManager *self, TPageDepot *in_depot, slim_pix in_page_thread_pix)
{
	slim_int poll, sleep, err;

	if (!(self->fUserScriptFlag & SLIM_USERSCRIPT_FLAG_DOCDONE)) {
		poll = TXHRDocument_Progress(&self->fDocument, &sleep);
		if (poll == SLIM_POLL_CONTINUE)
			return SLIM_E_IOSLEEP;
		self->fUserScriptFlag |= SLIM_USERSCRIPT_FLAG_DOCDONE;
	}
	err = TUserScriptManager_SearchXMLDocument(self, TBrowserPane_URL(in_depot->fPane), in_depot, in_page_thread_pix);
	if (err != SLIM_E_OK)
		return err;
	return SLIM_E_OK;
}

static slim_int
UserScriptManager_ProgressProc(TPageDepot *in_depot, slim_pix in_page_thread_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
{
	TBrowser *browser = TPageDepot_Browser(in_depot);
	TUserScriptManager *manager = &browser->fUserScriptManager;
	slim_int err;

	err = TUserScriptManager_Progress(manager, in_depot, in_page_thread_pix);
	if (err != SLIM_E_OK)
		return err;
	return SLIM_E_GENERIC;
}

static slim_int
TPageDepot_HandleStartDocument(TPageDepot *self)
{
	slim_int err;
	slim_pix page_thread_pix;

	if (!TBrowserPane_EnableUserScript(TPageDepot_Pane(self)))
		return SLIM_E_GENERIC;
	if (TPageDepot_Pane(self)->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED)
		return SLIM_E_GENERIC;

	err = TPageDepot_NewPageThread_UserScript(self, slim_nil, UserScriptManager_ProgressProc, slim_nil, slim_pix_nil, &page_thread_pix);
	if (err != SLIM_E_OK)
		return err;
	return err;
}
#endif

static slim_int
TUserScriptManager_Default_OpenContent(TUserScriptManager *self, TURLString in_base, slim_char *in_url_s, slim_int in_url_len, slim_int in_url_charset, TContent *out_content)
{
	TContentRequest req;
	slim_int err;

	err = TContentRequest_I18NInitializeSS(&req, self->fContentClass, SLIM_CONTENT_BY_USER, SLIM_CONTENT_METHOD_GET,
		slim_nil, in_base, in_url_s, in_url_len, in_url_charset, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	err = Content_Open(self->fContentClass, &req, out_content);
	TContentRequest_Finalize(&req);
	return err;
}

void
TUserScriptManager_Initialize(TUserScriptManager *self, TBrowser *in_browser)
{
	self->fUserScriptFlag = SLIM_FLAG_NONE;
	TXHRDocument_Initialize(&self->fDocument, in_browser);
	self->fContentClass = &in_browser->fContentClass;
	self->fOpenContentProc = TUserScriptManager_Default_OpenContent;
	self->fContentEntryList = slim_pix_nil;
}

static void
TUserScriptManager_DeleteContentEntry(TUserScriptManager *self, slim_pix in_entry_pix)
{
	TNetDoc *netdoc = TUserScriptManager_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TUserScriptContentEntry *entry;
	TContent content;

	entry = TPageOutline_LocateItem(outline, in_entry_pix);
	content = entry->fContent;
	TPageOutline_UnlocateItem(outline, in_entry_pix);
	if (content) {
		TContent_Abort(content);
		TContent_Close(content);
	}
	TPageOutline_RemoveItem(outline, in_entry_pix);
}

void
TUserScriptManager_Finalize(TUserScriptManager *self)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix, next_pix;

	if (self->fContentEntryList != slim_pix_nil) {
		netdoc = TUserScriptManager_NetDoc(self);
		outline = TNetDoc_PageOutline(netdoc);
		pix = TPageOutline_FirstChild(outline, self->fContentEntryList);
		while (pix != slim_pix_nil) {
			next_pix = TPageOutline_NextItem(outline, pix);
			TUserScriptManager_DeleteContentEntry(self, pix);
			pix = next_pix;
		}
	}
	TXHRDocument_Finalize(&self->fDocument);
}

/* API */

SLIM_API slim_int
TBrowser_SetUserScriptURL(TBrowser *self, slim_char *in_url_s, slim_int in_url_len, slim_int in_url_charset, slim_int in_flag)
{
	TUserScriptManager *manager = &self->fUserScriptManager;
	TNetDoc *netdoc = TUserScriptManager_NetDoc(manager);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TContent content;
	slim_int err;
	slim_pix pix;

#ifdef STB_PATCHES_199
	if (manager->fDocument.fContent)
		(void) TXHRDocument_ClearContent(&manager->fDocument);
#endif
	err = (*manager->fOpenContentProc)(manager, slim_nil, in_url_s, in_url_len, in_url_charset, &content);
	if (err != SLIM_E_OK)
		return err;
	TXHRDocument_SetContent(&manager->fDocument, content);
	if (!TXHRDocument_Start(&manager->fDocument))
		return SLIM_E_NOMEM;
	pix = TPageOutline_NewItem(outline, 1);
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	manager->fContentEntryList = pix;
	manager->fUserScriptFlag |= (in_flag & SLIM_USERSCRIPT_FLAG_ENABLE_BJS);
#ifdef SLIM_CONFIG_DOM
	self->fPageDepotClass.fNotifyStartDocumentProc = TPageDepot_HandleStartDocument;
#endif
	return SLIM_E_OK;
}

SLIM_API void
TBrowser_WindowSetEnableUserScript(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableUserScript(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

#endif	/* SLIM_CONFIG_USE_USERSCRIPT */
