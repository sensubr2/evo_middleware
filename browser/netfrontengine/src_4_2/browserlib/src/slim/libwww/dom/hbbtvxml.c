#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#include <libwww/dom/slim_dom_ext_framework.h>


struct struc_ {
	TXHRDocument fDocument;
	TContentClass* fContentClass;
};
typedef struct struc_ struc;

struc loader;

static slim_int
TUserScriptManager_SearchXMLDocument(struc *self, TURLString in_url, TPageDepot *in_depot, slim_pix in_page_thread_pix)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix root_pix, scriptlist_pix, script_pix;
	slim_bool found;
	slim_char *value_s, *type_s;
	slim_int value_off, value_len, type_off, type_len, mimetype/*, err*/;
	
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
		mimetype = SLIM_MIME_UNKNOWN;
		if (TPageOutline_FindElementAttributeBySS(outline, script_pix, SLIM_T("testCase"), 8, SLIM_xxML_ANON, &type_off, &type_len)) {
			type_s = TPageOutline_LockContentString(outline, type_off);
			mimetype = MIMEInfo_IDFindSS(&TPageDepot_Browser(in_depot)->fMIMEInfoClass, type_s, type_len);
			TPageOutline_UnlockContentString(outline);
		}
		found = TPageOutline_FindElementAttributeBySS(outline, script_pix, SLIM_T("src"), 3, SLIM_xxML_ANON, &value_off, &value_len);
		if (!found) {
			goto next;
		}
		value_s = TPageOutline_LockContentString(outline, value_off);
/*
		err = TUserScriptManager_NewPageThread(self, script_pix, value_s, value_len, mimetype, in_depot, &in_page_thread_pix);
*/
		TPageOutline_UnlockContentString(outline);
/*
		if (err == SLIM_E_NOMEM) {
			return err;
		}*/
next:
		script_pix = TPageOutline_NextItem(outline, script_pix);
	}
	return SLIM_E_OK;
}


static slim_int
TUserScriptManager_Progress(struc *self, TPageDepot *in_depot, slim_pix in_page_thread_pix)
{
	slim_int poll, sleep, err;
	
		poll = TXHRDocument_Progress(&self->fDocument, &sleep);
		if (poll == SLIM_POLL_CONTINUE)
			return SLIM_E_IOSLEEP;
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
	
	err = TUserScriptManager_Progress(&loader, in_depot, in_page_thread_pix);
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

static slim_int
T2UserScriptManager_Default_OpenContent(struc *self, TURLString in_base, slim_char *in_url_s, slim_int in_url_len, slim_int in_url_charset, TContent *out_content)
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


slim_int loadxmlfile(TOIPFAppMgr self)
{
	TBrowser* browser;
	iTOIPFAppMgr* iself;
	TNetDoc *netdoc;
	TPageOutline *outline; 
	TContent content;
	TString str;
	slim_pix pix;
	slim_pix root_pix, scriptlist_pix, script_pix;
	slim_bool found;
	slim_char *value_s, *type_s;
	slim_int value_off, value_len, type_off, type_len, mimetype, err;
	slim_int poll, sleep;

	iself = slim_handle_lock(self);
	browser =iself->fBrowser;/* EBL_getBrowser(iself->fUserdata);*/

	slim_handle_unlock(self);
	TXHRDocument_Initialize(&loader.fDocument, browser);
	loader.fContentClass = &browser->fContentClass;
	
	browser->fPageDepotClass.fNotifyStartDocumentProc = TPageDepot_HandleStartDocument;

	netdoc = TXHRDocument_NetDoc(&loader.fDocument);
	err = T2UserScriptManager_Default_OpenContent(&loader, slim_nil, SLIM_T("file:///Z:/00000051.xml"), 23, SLIM_CHARSET_US_ASCII, &content);
	if (err != SLIM_E_OK)
		return err;
	TXHRDocument_SetContent(&loader.fDocument, content);
	if (!TXHRDocument_Start(&loader.fDocument))
		return SLIM_E_NOMEM;
	outline = TNetDoc_PageOutline(netdoc);
	pix = TPageOutline_NewItem(outline, 1);

	return SLIM_E_OK;
	poll = SLIM_POLL_CONTINUE;
	while (poll == SLIM_POLL_CONTINUE) {
		poll = TXHRDocument_Progress(&loader.fDocument, &sleep);
	}

	root_pix = TPageOutline_Root(outline);
	if (root_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	str = TPageOutline_AttributesToString(outline, root_pix);
	scriptlist_pix = TPageOutline_FirstChild(outline, root_pix);
	if (scriptlist_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	script_pix = TPageOutline_FirstChild(outline, scriptlist_pix);
	while (script_pix != slim_pix_nil) {
		mimetype = SLIM_MIME_UNKNOWN;
		if (TPageOutline_FindElementAttributeBySS(outline, script_pix, SLIM_T("type"), 4, SLIM_xxML_ANON, &type_off, &type_len)) {
			type_s = TPageOutline_LockContentString(outline, type_off);
			TPageOutline_UnlockContentString(outline);
		}
		found = TPageOutline_FindElementAttributeBySS(outline, script_pix, SLIM_T("src"), 3, SLIM_xxML_ANON, &value_off, &value_len);
		if (!found) {
			goto next;
		}
		value_s = TPageOutline_LockContentString(outline, value_off);
/*		err = TUserScriptManager_NewPageThread(self, script_pix, value_s, value_len, mimetype, in_depot, &in_page_thread_pix);*/
		TPageOutline_UnlockContentString(outline);
/*		if (err == SLIM_E_NOMEM) {
			return err;
		}*/
next:
		script_pix = TPageOutline_NextItem(outline, script_pix);
	}
	return SLIM_E_OK;

}

int g1 = 1;

void runonce (TOIPFAppMgr self)
{
	if (g1)
	{
		loadxmlfile(self);
		g1 = 0;
	}
}