/*
	slim_browser_cmd.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* declare */
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
static slim_bool TBrowser_Command_CheckVirus(TBrowser *self, TBrowserCommand *in_cmd);
static void TBrowserCommand_DetectVirus_Tidy(TBrowserCommand *in_cmd);
static void TBrowserCommand_VirusCheckError_Tidy(TBrowserCommand *in_cmd);
static void TBrowserCommand_VirusCheckLog_Tidy(TBrowserCommand *in_cmd);
static slim_bool TBrowser_ReplyToDetectVirus(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
#endif

static void TBrowserCommandQueue_ZapXRelatedCommands(TBrowserCommandQueue *self, TBRCmdMatchParam *in_param);
static void TBrowser_ZapUserBrowserCommand(TBrowser *self, TBRCmdMatchParam *in_param);

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
static slim_bool TBrowser_ReplyToWMLSAlertDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
static slim_bool TBrowser_ReplyToWMLSConfirmDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
static slim_bool TBrowser_ReplyToWMLSPromptDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

#ifdef STB_PATCHES_SOP_BLACK_LIST
extern void EBL_enableBlackList(slim_pix self,slim_bool in_enable);
extern slim_bool EBL_isBlackListEnabled(slim_pix self);
extern void EBL_addBlackFile(slim_pix self,slim_char *in_url_string);
extern slim_int EBL_blackFilesListLenght(slim_pix self);
extern void EBL_deleteBlackFile(slim_pix self,slim_char *in_url_string);
extern slim_pix EBL_getFirstBlackFilePix(slim_pix self);
extern slim_pix EBL_getLastBlackFilePix(slim_pix self);
extern slim_pix EBL_getNextBlackFilePix(slim_pix self,slim_pix in_pix);
extern slim_char* EBL_getBlackFile(slim_pix self,slim_pix in_pix);
extern void EBL_removeAllBlackList(slim_pix self);
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

/* function */


slim_bool
TBRCmdMatchParam_Equal(TBRCmdMatchParam *self, TBRCmdMatchParam *in_target)
{
	if(self->fType != in_target->fType)
		return slim_false;
	switch(self->fType){
	case SLIM_BRCMD_MATCH_ANY:
		return slim_true;
	case SLIM_BRCMD_MATCH_PANE:
		return (self->u.Pane == in_target->u.Pane);
	case SLIM_BRCMD_MATCH_ZAP_PANE:
		return (self->u.ZapPane.fPane == in_target->u.ZapPane.fPane &&
			self->u.ZapPane.fReason == in_target->u.ZapPane.fReason);
	case SLIM_BRCMD_MATCH_JS:
		return (self->u.Pane == in_target->u.Pane);
	case SLIM_BRCMD_MATCH_WINDOW:
	case SLIM_BRCMD_MATCH_ZAP_WINDOW:
		return (self->u.Window == in_target->u.Window);
	case SLIM_BRCMD_MATCH_HTTPCHANNEL:
		return (self->u.HTTPChannel == in_target->u.HTTPChannel);
	case SLIM_BRCMD_MATCH_SSL:
		return (self->u.SSLObj == in_target->u.SSLObj);
	case SLIM_BRCMD_MATCH_ZAP_HISTORYENTRY:
		return (self->u.HistoryEntry.fWindow == in_target->u.HistoryEntry.fWindow &&
			self->u.HistoryEntry.fPane == in_target->u.HistoryEntry.fPane &&
			self->u.HistoryEntry.fEntryPix == in_target->u.HistoryEntry.fEntryPix);
	case SLIM_BRCMD_MATCH_ZAP_HELPERSTREAM:
		return (self->u.HelperStreamPix == in_target->u.HelperStreamPix);
	case SLIM_BRCMD_MATCH_CALLBACK:
		return (self->u.Callback.fProc == in_target->u.Callback.fProc &&
			self->u.Callback.fArg == in_target->u.Callback.fArg);
	}
	return slim_false;
}

static slim_bool
TBrowserCommand_IsPaneRelated(TBrowserCommand *self, TBRCmdMatchParam *in_param)
{
	slim_bool match, remove, is_zap;
	TBrowserPane *pane;
#ifdef SLIM_CONFIG_USE_HTTP
	THTTPContentCache *cache;
#endif
	THistoryRequestInfo *info_list;
	slim_int i, reason = -1;

	is_zap = (in_param->fType == SLIM_BRCMD_MATCH_ZAP_PANE);
	pane = is_zap ? in_param->u.ZapPane.fPane : in_param->u.Pane;
	if(is_zap)
		reason = in_param->u.ZapPane.fReason;

	match = remove = slim_false;
	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		match = (self->u.SetLocation.fBrowserPane == pane ||
			 self->u.SetLocation.fSrcPane == pane);
		remove = (match && reason == SLIM_PANE_TIDY_DELETE);
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		match = (self->u.RequestInclusion.fBrowserPane == pane);
		remove = (match && reason >= 0);
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		if (self->u.HistoryBackForw.fReqInfoList == slim_nil)
			break;
#ifdef SLIM_CONFIG_USE_HTTP
		cache = TBrowser_Cache(TBrowserPane_Browser(pane));
#endif
		info_list = slim_handle_lock(self->u.HistoryBackForw.fReqInfoList);
		for (i = 0; i < self->u.HistoryBackForw.fRequests; ++i) {
			if (info_list[i].fPane == pane) {
				match = slim_true;
				if (reason == SLIM_PANE_TIDY_DELETE) {
#ifdef SLIM_CONFIG_USE_HTTP
					if (info_list[i].fCachePix != slim_pix_nil) {
						THTTPContentCache_Use(cache, info_list[i].fCachePix, -1);
					}
#endif
					for (i = i + 1; i < self->u.HistoryBackForw.fRequests; ++i)
						info_list[i - 1] = info_list[i];
					self->u.HistoryBackForw.fRequests--;
				}
				break;
			}
		}
		slim_handle_unlock(self->u.HistoryBackForw.fReqInfoList);
		break;
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		remove = match = (self->u.StartScript.fPane == pane);
		break;
#ifdef SLIM_CONFIG_DOM
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		match = (!self->u.JSAlertDialog.fPane ||
			 self->u.JSAlertDialog.fPane == pane);
		remove = match;
		break;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		match = (!self->u.JSConfirmDialog.fPane ||
			 self->u.JSConfirmDialog.fPane == pane);
		remove = match;
		break;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		match = (!self->u.JSPromptDialog.fPane ||
			 self->u.JSPromptDialog.fPane == pane);
		remove = match;
		break;
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
		match = remove = (self->u.JSHttpRequest.fSrcPane == pane);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
		match = remove = (self->u.JSTimeoutDialog.fPane == pane);
		break;
#endif/* SLIM_CONFIG_DOM */
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * WMLScript TODO-Future: If browser command for WMLScript uses BrowserPane, Zap here.
	 * case SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG:
	 * case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
	 * case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
	 */
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		match = remove = (self->u.OpenWindow.fSrcPane == pane);
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		match = remove = (self->u.CloseWindow.fSrcPane == pane);
		break;
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		match = remove = (self->u.StartPlugin.fPane == pane);
		break;
	case SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE:
		match = (self->u.RequestRenovate.fPane == pane);
		remove = (match && reason >= 0 && reason != SLIM_PANE_TIDY_RENOVATE);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE:
		match = (self->u.ContentState.fPane == pane);
		remove = (match && reason == SLIM_PANE_TIDY_DELETE);
		break;
	case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
		match = (self->u.PaneState.fPane == pane);
		remove = (match && reason == SLIM_PANE_TIDY_DELETE);
		break;
	case SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE:
		match = (self->u.FrameSetState.fPane == pane);
		remove = (match && reason == SLIM_PANE_TIDY_DELETE);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
		match = (self->u.ContentError.fPane == pane);
		remove = (match && reason == SLIM_PANE_TIDY_DELETE);
		break;
	case SLIM_BRCOMMAND_NOTIFY_ERROR:
		match = (self->u.Error.fPane == pane);
		remove = (match && reason == SLIM_PANE_TIDY_DELETE);
		break;
	case SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR:
		match = (self->u.InputFormatError.fPane == pane);
		remove = match;
		break;
	case SLIM_BRCOMMAND_NOTIFY_INPUT_VALIDITY_ERROR:
		match = (self->u.InputValidityError.fPane == pane);
		remove = match;
		break;
	case SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION:
		match = (self->u.ViewerWinSetLocation.fSrcPane == pane);
		remove = match;
		break;
	case SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION:
		match = remove = (self->u.ViewerWinRequestInclusion.fPane == pane);
		break;
	}
	
	if(is_zap)
		return match && remove;
	return match;
}

#ifdef SLIM_CONFIG_DOM
static slim_bool
TBrowserCommand_IsJSRelated(TBrowserCommand *self, TBrowserPane *in_pane)
{
	slim_bool match = slim_false;
	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		match = ((self->u.SetLocation.fContentRequest.fFlag & SLIM_CONTENT_BY_SCRIPT) &&
			  (self->u.SetLocation.fBrowserPane == in_pane ||
			   self->u.SetLocation.fSrcPane == in_pane));
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		match = ((self->u.RequestInclusion.fContentRequest.fFlag & SLIM_CONTENT_BY_SCRIPT) &&
			  self->u.RequestInclusion.fBrowserPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		match = (!self->u.JSAlertDialog.fPane ||
			  self->u.JSAlertDialog.fPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		match = (!self->u.JSConfirmDialog.fPane ||
			  self->u.JSConfirmDialog.fPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		match = (!self->u.JSPromptDialog.fPane ||
			  self->u.JSPromptDialog.fPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
		match = (self->u.JSHttpRequest.fSrcPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
		match = (self->u.JSTimeoutDialog.fPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		match = (self->u.OpenWindow.fBy == SLIM_BRWCMD_OPEN_WINDOW_BY_SCRIPT &&
			  self->u.OpenWindow.fSrcPane == in_pane);
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		match = (self->u.CloseWindow.fBy == SLIM_BRWCMD_CLOSE_WINDOW_BY_SCRIPT &&
			  self->u.CloseWindow.fSrcPane == in_pane);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
		match = ((self->u.ContentError.fBy & SLIM_CONTENT_BY_SCRIPT) &&
			  (self->u.ContentError.fPane == in_pane));
		break;
	}
	return match;
}
#else /*SLIM_CONFIG_DOM*/
#define TBrowserCommand_IsJSRelated(self, in_pane) (slim_false)
#endif/*SLIM_CONFIG_DOM*/

static slim_bool
TBrowserCommand_IsWindowRelated(TBrowserCommand *self, TBRCmdMatchParam *in_param)
{
#ifdef SLIM_CONFIG_USE_WIDGET
	slim_bool is_widget = slim_false;
#endif /* SLIM_CONFIG_USE_WIDGET */
	slim_bool match = slim_false;
	TBrowserWindow *win;
	
	win = in_param->u.Window;

	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		match = (self->u.SetLocation.fBrowserPane->fBrowserWindow == win ||
			  (self->u.SetLocation.fSrcPane &&
			   self->u.SetLocation.fSrcPane->fBrowserWindow == win));
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		match = (self->u.RequestInclusion.fBrowserPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		match = (self->u.HistoryBackForw.fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		match = (self->u.StartScript.fPane->fBrowserWindow == win);
		break;
#ifdef SLIM_CONFIG_DOM
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		match = (!self->u.JSAlertDialog.fPane ||
			  self->u.JSAlertDialog.fPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		match = (!self->u.JSConfirmDialog.fPane ||
			  self->u.JSConfirmDialog.fPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		match = (!self->u.JSPromptDialog.fPane ||
			  self->u.JSPromptDialog.fPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
		match = (self->u.JSHttpRequest.fSrcPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
		match = (self->u.JSTimeoutDialog.fPane->fBrowserWindow == win);
		break;
#endif/* SLIM_CONFIG_DOM */
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * WMLScript TODO-Future: If browser command for WMLScript uses BrowserPane, return 'match' here.
	 * case SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG:
	 * case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
	 * case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
	 */
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		match = (self->u.OpenWindow.fSrcPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
#ifdef SLIM_CONFIG_USE_WIDGET
		is_widget = (TBrowserWindow_WindowType(self->u.CloseWindow.fWindow) == SLIM_BRWIN_TYPE_WIDGET);
		if(is_widget)
			match = (self->u.CloseWindow.fWindow == win);
		else
			match = (self->u.CloseWindow.fWindow == win ||
				 self->u.CloseWindow.fSrcPane->fBrowserWindow == win);
#else /* !SLIM_CONFIG_USE_WIDGET */
		match = (self->u.CloseWindow.fWindow == win ||
				 self->u.CloseWindow.fSrcPane->fBrowserWindow == win);
#endif /* SLIM_CONFIG_USE_WIDGET */
		break;
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		match = (self->u.StartPlugin.fPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE:
		match = (self->u.RequestRenovate.fPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW:
		match = (self->u.DeleteWindow.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE:
		match = (self->u.ContentState.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
		match = (self->u.PaneState.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
		match = (self->u.WindowState.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE:
		match = (self->u.FrameSetState.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
		match = (self->u.ContentError.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_ERROR:
		match = (self->u.Error.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR:
		match = (self->u.InputFormatError.fWindow == win);
		break;
	case SLIM_BRCOMMAND_NOTIFY_INPUT_VALIDITY_ERROR:
		match = (self->u.InputValidityError.fWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION:
		match = (self->u.ViewerWinSetLocation.fSrcPane->fBrowserWindow == win);
		break;
	case SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION:
		match = (self->u.ViewerWinRequestInclusion.fPane->fBrowserWindow == win);
		break;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE:
		match = (self->u.BrowsingMode.fWindow == win);
		break;
#endif
	default:
		break;
	};
	return match;
}

static slim_bool
TBrowserCommand_IsHTTPChannelRelated(TBrowserCommand *self, THTTPChannel in_channel)
{
	slim_bool match = slim_false;
	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		match = (self->u.ConnectDialog.fHTTPChannel == in_channel);
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		match = (self->u.RedirectDialog.fHTTPChannel == in_channel);
		break;
	case SLIM_BRCOMMAND_QUERY_POST_DIALOG:
		match = (self->u.PostDialog.fHTTPChannel == in_channel);
		break;
	case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		match = (self->u.AuthDialog.fHTTPChannel == in_channel);
		break;
	};
	return match;
}

static slim_bool
TBrowserCommand_IsSSLRelated(TBrowserCommand *self, TSSL in_ssl)
{
	slim_bool match = slim_false;
	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
		match = (self->u.ServerCertConfirmDialog.fSSL == in_ssl);
		break;
	case SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG:
		match = (self->u.ClientCertSelectDialog.fSSL == in_ssl);
		break;
	default:
		break;
	}
	return match;
}

static slim_bool
TBrowserCommand_IsHistoryEntryRelated(TBrowserCommand *self, TBRCmdMatchParam *in_param)
{
	TBrowserWindow *win;
	TBrowserPane *pane;
	slim_pix entry_pix;
	slim_bool match = slim_false;

	win = in_param->u.HistoryEntry.fWindow;
	pane = in_param->u.HistoryEntry.fPane;
	entry_pix = in_param->u.HistoryEntry.fEntryPix;
	SLIM_ASSERT(entry_pix != slim_pix_nil);
	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		match = (self->u.SetLocation.fBrowserPane->fBrowserWindow == win &&
			(pane == slim_nil || self->u.SetLocation.fBrowserPane == pane) &&
			self->u.SetLocation.fHistoryEntryPix == entry_pix);
		break;
	default:
		break;
	}
	return match;
}

static slim_bool
TBrowserCommand_IsHelperStreamRelated(TBrowserCommand *self, slim_pix in_helper_stream_pix)
{
	slim_bool match = slim_false;
	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL:
		match = (self->u.HelperTypeAvail.fStreamPix == in_helper_stream_pix);
		break;
	case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
		match = (self->u.HelperDone.fStreamPix == in_helper_stream_pix);
		break;
	case SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO:
		match = (self->u.HelperProgressInfo.fStreamPix == in_helper_stream_pix);
		break;
	default:
		break;
	}
	return match;
}

static slim_bool
TBrowserCommand_IsInclusionRelated(TBrowserCommand *self, TBRCmdMatchParam *in_param)
{
	slim_bool match;
	TBrowserPane *pane;
	slim_pix incl_pix;

	match = slim_false;
	pane = in_param->u.ZapInclusion.fPane;
	incl_pix = in_param->u.ZapInclusion.fInclusionPix;

	switch (self->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		if (self->u.RequestInclusion.fBrowserPane == pane &&
			self->u.RequestInclusion.fInclusionPix == incl_pix) {
			match = slim_true;
		}
		break;
	default:
		break;
	}

	return match;
}

SLIM_API slim_bool
TBrowserCommand_IsMatched(TBrowserCommand *self, TBRCmdMatchParam *in_param)
{
	slim_bool match;

	switch(TBRCmdMatchParam_Type(in_param)){
	case SLIM_BRCMD_MATCH_ANY:
		match = slim_true;
		break;
	case SLIM_BRCMD_MATCH_PANE:
	case SLIM_BRCMD_MATCH_ZAP_PANE:
		match = TBrowserCommand_IsPaneRelated(self, in_param);
		break;
	case SLIM_BRCMD_MATCH_JS:
		match = TBrowserCommand_IsJSRelated(self, in_param->u.Pane);
		break;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * WMLScript TODO-Future: When WMLScript engine abort, all commands must be zaped. But now, the WMLScript engine is the only one. So do not have to zapped.
	 */
	/*
	 * case SLIM_BRCMD_MATCH_WMLSCRIPT:
	 *	match = TBrowserCommand_IsWMLScriptRelated(self, in_param->u.Pane);
	 *	break;
	 */
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_BRCMD_MATCH_WINDOW:
	case SLIM_BRCMD_MATCH_ZAP_WINDOW:
		match = TBrowserCommand_IsWindowRelated(self, in_param);
		break;
	case SLIM_BRCMD_MATCH_HTTPCHANNEL:
		match = TBrowserCommand_IsHTTPChannelRelated(self, in_param->u.HTTPChannel);
		break;
	case SLIM_BRCMD_MATCH_SSL:
		match = TBrowserCommand_IsSSLRelated(self, in_param->u.SSLObj);
		break;
	case SLIM_BRCMD_MATCH_ZAP_HISTORYENTRY:
		match = TBrowserCommand_IsHistoryEntryRelated(self, in_param);
		break;
	case SLIM_BRCMD_MATCH_ZAP_HELPERSTREAM:
		match = TBrowserCommand_IsHelperStreamRelated(self, in_param->u.HelperStreamPix);
		break;
	case SLIM_BRCMD_MATCH_ZAP_INCLUSION:
		match = TBrowserCommand_IsInclusionRelated(self, in_param);
		break;
	case SLIM_BRCMD_MATCH_CALLBACK:
		match = (*in_param->u.Callback.fProc)(self, in_param->u.Callback.fArg);
		break;
	default:
		match = slim_false;
		break;
	}

	if(match)
		return slim_true;

	if(TBrowserCommand_IsUserCommand(self)){
		if(self->u.User.fIsMatchedProc)
			match = (*self->u.User.fIsMatchedProc)(self, in_param);
	}else if(TBrowserCommand_IsOEMCommand(self)){
		if(self->u.OEM.fIsMatchedProc)
			match = (*self->u.OEM.fIsMatchedProc)(self, in_param);
	}
	return match;
}	

slim_bool
TBrowserCommand_CheckCommandID(TBrowserCommand *self, slim_opaque in_id)
{
	return (self->fCommandID == (slim_int)in_id);
}

static slim_pix
ContentRequest_KeepCacheEntry(TBrowserPane *in_pane, TContentRequest *in_req)
{
	THTTPCacheKey key;

	if (in_req == slim_nil)
		return slim_pix_nil;
	key.fURL = TContentRequest_URL(in_req);
	key.fMethod = TContentRequest_Method(in_req);
	key.fPostData = TContentRequest_PostData(in_req);
	return THTTPContentCache_KeepCacheEntry(TBrowser_Cache(TBrowserPane_Browser(in_pane)), &key);
}

static void
TBrowserCommand_TidySetLocation(TBrowserCommand *self)
{
	TContentRequest_Finalize(&self->u.SetLocation.fContentRequest);
	if (self->u.SetLocation.fCachePix) {
		THTTPContentCache_Use(TBrowser_Cache(self->u.SetLocation.fBrowser),
							  self->u.SetLocation.fCachePix, -1);
	}
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if(self->u.SetLocation.fLog)
		TVirusCheckLog_Delete(self->u.SetLocation.fLog);
#endif
}

static void
TBrowserCommand_TidyRequestInclusion(TBrowserCommand *self)
{
	TContentRequest_Finalize(&self->u.RequestInclusion.fContentRequest);
	if (self->u.RequestInclusion.fCachePix) {
		THTTPContentCache_Use(TBrowser_Cache(self->u.RequestInclusion.fBrowser),
							  self->u.RequestInclusion.fCachePix, -1);
	}
}

static void
TBrowserCommand_TidyHistoryBackForw(TBrowserCommand *self)
{
	slim_int i;
	THistoryRequestInfo *info_list;
	TBrowserCommand_HistoryBackForw *cmd = &self->u.HistoryBackForw;
#ifdef SLIM_CONFIG_USE_HTTP
	THTTPContentCache *cache = TBrowser_Cache(cmd->fBrowser);
#endif

	if (cmd->fReqInfoList != slim_nil) {
#ifdef SLIM_CONFIG_USE_HTTP
		info_list = slim_handle_lock(cmd->fReqInfoList);
		for (i = 0; i < cmd->fRequests; ++i) {
			if (info_list[i].fCachePix != slim_pix_nil)
				THTTPContentCache_Use(cache, info_list[i].fCachePix, -1);
		}
		slim_handle_unlock(cmd->fReqInfoList);
#endif
		slim_handle_free(cmd->fReqInfoList);
	}

	/* Ugh!: for backward compatibility */
	{
		if (cmd->fBeforeURL)
			TURLString_Delete(cmd->fBeforeURL);
		if (cmd->fAfterURL)
			TURLString_Delete(cmd->fAfterURL);
	}
}

static void
TBrowserCommand_TidyCookieDialog(TBrowserCommand *self)
{
	TBrowserCommand_CookieDialog *cmd = &self->u.CookieDialog;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
	if (cmd->fCookieString)
		TString_Delete(cmd->fCookieString);
}

static void
TBrowserCommand_TidyConnectDialog(TBrowserCommand *self)
{
	TBrowserCommand_ConnectDialog *cmd = &self->u.ConnectDialog;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
	if (cmd->fPostData)
		TPostData_Delete(cmd->fPostData);
}

static void
TBrowserCommand_TidyRedirectDialog(TBrowserCommand *self)
{
	TBrowserCommand_RedirectDialog *cmd = &self->u.RedirectDialog;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
	if (cmd->fNewURL)
		TURLString_Delete(cmd->fNewURL);
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if (cmd->fLog)
		TVirusCheckLog_Delete(cmd->fLog);
#endif
}

static void
TBrowserCommand_TidyPostDialog(TBrowserCommand *self)
{
	TBrowserCommand_PostDialog *cmd = &self->u.PostDialog;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
	if (cmd->fPostData)
		TPostData_Delete(cmd->fPostData);
}

static void
TBrowserCommand_TidyAuthDialog(TBrowserCommand *self)
{
	TBrowserCommand_AuthDialog *cmd = &self->u.AuthDialog;
	if (cmd->fChallenge)
		TString_Delete(cmd->fChallenge);
	if (cmd->fRealm)
		TString_Delete(cmd->fRealm);
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
	if (cmd->fProxyHost)
		TFixedString_Delete(cmd->fProxyHost);
	if (cmd->fUserName)
		TString_Delete(cmd->fUserName);
	if (cmd->fPassword)
		TString_Delete(cmd->fPassword);
}

static void
TBrowserCommand_TidyServerCertConfirmDialog(TBrowserCommand *self)
{
	if (self->u.ServerCertConfirmDialog.fCertList)
		TCertList_Delete(self->u.ServerCertConfirmDialog.fCertList);
}

static void
TBrowserCommand_TidyClientCertSelectDialog(TBrowserCommand *self)
{
	if (self->u.ClientCertSelectDialog.fList)
		TClientCertList_Delete(self->u.ClientCertSelectDialog.fList);
}

static void
TBrowserCommand_TidyJSAlertDialog(TBrowserCommand *self)
{
	TBrowserCommand_JSAlertDialog *cmd = &self->u.JSAlertDialog;
	if (cmd->fMessage)
		TString_Delete(cmd->fMessage);
}

static void
TBrowserCommand_TidyJSConfirmDialog(TBrowserCommand *self)
{
	TBrowserCommand_JSConfirmDialog *cmd = &self->u.JSConfirmDialog;
	if (cmd->fMessage)
		TString_Delete(cmd->fMessage);
	if (cmd->fPositiveLabel)
		TString_Delete(cmd->fPositiveLabel);
	if (cmd->fNegativeLabel)
		TString_Delete(cmd->fNegativeLabel);
}

static void
TBrowserCommand_TidyJSPromptDialog(TBrowserCommand *self)
{
	TBrowserCommand_JSPromptDialog *cmd = &self->u.JSPromptDialog;
	if (cmd->fMessage)
		TString_Delete(cmd->fMessage);
	if (cmd->fValue)
		TString_Delete(cmd->fValue);
}

#ifdef SLIM_CONFIG_DOM
static void
TBrowserCommand_TidyJSHttpRequest(TBrowserCommand *self)
{
	TBrowserCommand_JSHttpRequest *cmd = &self->u.JSHttpRequest;
	if (cmd->fEngineClass && cmd->fObject) {
		TDOMObj_GCUnlock(cmd->fEngineClass, cmd->fObject);
	}
#if 0
	/* Ugh!: shallow copy */
	TContentRequest_Finalize(&cmd->fContentRequest);
#endif
}
#endif

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
/* WMLScript */
static void
TBrowserCommand_TidyWMLSAlertDialog(TBrowserCommand *self)
{
	if (!WMLScript_IsKilled()) {
		TBrowserCommand_WMLSAlertDialog *cmd = &self->u.WMLSAlertDialog;
		if (cmd->fMessage)
			TString_Delete(cmd->fMessage);
	}
}

/* WMLScript */
static void
TBrowserCommand_TidyWMLSConfirmDialog(TBrowserCommand *self)
{
	if (!WMLScript_IsKilled()) {
		TBrowserCommand_WMLSConfirmDialog *cmd = &self->u.WMLSConfirmDialog;
		if (cmd->fMessage)
			TString_Delete(cmd->fMessage);
		if(cmd->fPositiveLabel)
			TString_Delete(cmd->fPositiveLabel);
		if(cmd->fNegativeLabel)
			TString_Delete(cmd->fNegativeLabel);
	}
}

/* WMLScript */
static void
TBrowserCommand_TidyWMLSPromptDialog(TBrowserCommand *self)
{
	if (!WMLScript_IsKilled()) {
		TBrowserCommand_WMLSPromptDialog *cmd = &self->u.WMLSPromptDialog;
		if (cmd->fMessage)
			TString_Delete(cmd->fMessage);
		if (cmd->fValue)
			TString_Delete(cmd->fValue);
	}
}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

static void
TBrowserCommand_TidyOpenWindow(TBrowserCommand *self)
{
	TBrowserCommand_OpenWindow *cmd = &self->u.OpenWindow;
	if (cmd->fTargetName)
		TFixedString_Delete(cmd->fTargetName);
	if (cmd->fFeature)
		TFixedString_Delete(cmd->fFeature);
	if (cmd->fWithRequest)
		TContentRequest_Finalize(&cmd->fContentRequest);
	if (self->u.OpenWindow.fCachePix) {
		THTTPContentCache_Use(TBrowser_Cache(self->u.OpenWindow.fBrowser),
							  self->u.OpenWindow.fCachePix, -1);
	}
}

static void
TBrowserCommand_TidyStartPlugin(TBrowserCommand *self)
{
	TBrowserCommand_StartPlugin *cmd = &self->u.StartPlugin;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
	if (cmd->fClassID)
		TString_Delete(cmd->fClassID);
	if (cmd->fName)
		TString_Delete(cmd->fName);
	if (cmd->fDescription)
		TString_Delete(cmd->fDescription);
}

static void
TBrowserCommand_TidyStreamState(TBrowserCommand *self)
{
	TBrowserCommand_StreamState *cmd = &self->u.StreamState;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
}

static void
TBrowserCommand_TidyContentState(TBrowserCommand *self)
{
	TBrowserCommand_ContentState *cmd = &self->u.ContentState;
	if (cmd->fURL)
		TURLString_Delete(cmd->fURL);
}

static void
TBrowserCommand_TidyError(TBrowserCommand *self)
{
	if (self->u.Error.fURL)
		TURLString_Delete(self->u.Error.fURL);
}

static void
TBrowserCommand_TidyInputFormatError(TBrowserCommand *self)
{
	if (self->u.InputFormatError.fFormat)
		TString_Delete(self->u.InputFormatError.fFormat);
	if (self->u.InputFormatError.fValue)
		TString_Delete(self->u.InputFormatError.fValue);
}

static void
TBrowserCommand_TidyInputValidityError(TBrowserCommand *self)
{
	if (self->u.InputValidityError.fMessage)
		TString_Delete(self->u.InputValidityError.fMessage);
}

#ifdef SLIM_CONFIG_USE_XML
static void
TBrowserCommand_TidyXMLSAXError(TBrowserCommand *self)
{
	TBrowserCommand_XMLSAXError *cmd = &self->u.XMLSAXError;
	TSAXParseException_Finalize(&cmd->fException);
}
#endif

static void
TBrowserCommand_TidyContentError(TBrowserCommand *self)
{
	if (self->u.ContentError.fURL)
		TURLString_Delete(self->u.ContentError.fURL);
}

static void
TBrowserCommand_TidyViewerWindowSetLocation(TBrowserCommand *self)
{
	if(self->u.ViewerWinSetLocation.fURL)
		TURLString_Delete(self->u.ViewerWinSetLocation.fURL);
	if(self->u.ViewerWinSetLocation.fTarget)
		TFixedString_Delete(self->u.ViewerWinSetLocation.fTarget);
	if(self->u.ViewerWinSetLocation.fPostData)
		TPostData_Delete(self->u.ViewerWinSetLocation.fPostData);
}

static void
TBrowserCommand_TidyViewerWindowRequestInclusion(TBrowserCommand *self)
{
	if(self->u.ViewerWinRequestInclusion.fURL)
		TURLString_Delete(self->u.ViewerWinRequestInclusion.fURL);
}

static void
TBrowserCommand_TidyOEM(TBrowserCommand *self)
{
	if (self->u.OEM.fTidyProc)
		(*self->u.OEM.fTidyProc)(self);
	if (self->u.OEM.fCommand)
		slim_memory_free(self->u.OEM.fCommand);
}

static void
TBrowserCommand_TidyUser(TBrowserCommand *self)
{
	if (self->u.User.fTidyProc)
		(*self->u.User.fTidyProc)(self);
}

static void
TBrowserCommand_Tidy(TBrowserCommand *self, slim_bool in_new)
{
	SLIM_ENTER(TBrowserCommand_Tidy);
	if (!in_new) {
		switch (self->fCommandID){
		case SLIM_BRCOMMAND_QUERY_SETLOCATION:
			TBrowserCommand_TidySetLocation(self);
			break;
		case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
			TBrowserCommand_TidyRequestInclusion(self);
			break;
		case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
			TBrowserCommand_TidyHistoryBackForw(self);
			break;
		case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG:
			TBrowserCommand_TidyCookieDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
			TBrowserCommand_TidyConnectDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
			TBrowserCommand_TidyRedirectDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_POST_DIALOG:
			TBrowserCommand_TidyPostDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
			TBrowserCommand_TidyAuthDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
			TBrowserCommand_TidyServerCertConfirmDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG:
			TBrowserCommand_TidyClientCertSelectDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
			break;
		case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
			TBrowserCommand_TidyJSAlertDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
			TBrowserCommand_TidyJSConfirmDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
			TBrowserCommand_TidyJSPromptDialog(self);
			break;
#ifdef SLIM_CONFIG_DOM
		case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
			TBrowserCommand_TidyJSHttpRequest(self);
			break;
		case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
			/* nothing to tidy */
			break;
#endif
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
		case SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG:
			TBrowserCommand_TidyWMLSAlertDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
			TBrowserCommand_TidyWMLSConfirmDialog(self);
			break;
		case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
			TBrowserCommand_TidyWMLSPromptDialog(self);
			break;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
		case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
			TBrowserCommand_TidyOpenWindow(self);
			break;
		case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
			break;
		case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
			TBrowserCommand_TidyStartPlugin(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE:
			break;
		case SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL:
			break;
		case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
			break;
		case SLIM_BRCOMMAND_NOTIFY_STREAM_STATE:
			TBrowserCommand_TidyStreamState(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE:
			TBrowserCommand_TidyContentState(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
			break;
		case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
			break;
		case SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE:
			break;
		case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
			TBrowserCommand_TidyContentError(self);
			break;
#ifdef SLIM_CONFIG_USE_XML
		case SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR:
			TBrowserCommand_TidyXMLSAXError(self);
			break;
#endif
#ifdef SLIM_CONFIG_USE_WML
		case SLIM_BRCOMMAND_NOTIFY_WML_ERROR:
			TBrowserCommand_TidyWMLError(self);
			break;
#endif
		case SLIM_BRCOMMAND_NOTIFY_ERROR:
			TBrowserCommand_TidyError(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR:
			TBrowserCommand_TidyInputFormatError(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_INPUT_VALIDITY_ERROR:
			TBrowserCommand_TidyInputValidityError(self);
			break;
		case SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION:
			TBrowserCommand_TidyViewerWindowSetLocation(self);
			break;
		case SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION:
			TBrowserCommand_TidyViewerWindowRequestInclusion(self);
			break;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
		case SLIM_BRCOMMAND_QUERY_DETECT_VIRUS:
			TBrowserCommand_DetectVirus_Tidy(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_VIRUSCHECKLOG:
			TBrowserCommand_VirusCheckLog_Tidy(self);
			break;
		case SLIM_BRCOMMAND_NOTIFY_VIRUSCHKERROR:
			TBrowserCommand_VirusCheckError_Tidy(self);
			break;
#endif
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
		case SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE:
			break;
#endif
		default:
			if (TBrowserCommand_IsUserCommand(self))
				TBrowserCommand_TidyUser(self);
			else if (TBrowserCommand_IsOEMCommand(self))
				TBrowserCommand_TidyOEM(self);
			break;
		}
	}
	slim_memset(self, 0, sizeof(TBrowserCommand));
	self->fCommandID = SLIM_BRCOMMAND_TIDIED;
}

#define TBrowserReply_InitSetLocation(self, cmd)				\
{																\
	(self)->uSetLocation.fDoRequestContent = slim_true;			\
}

#define TBrowserReply_InitRequestInclusion(self, cmd)			\
{																\
	(self)->uRequestInclusion.fDoRequestContent = slim_true;	\
}

#define TBrowserReply_InitHistoryBackForw(self, cmd)			\
{																\
	(self)->uHistoryBackForw.fDoHistoryBackForw = slim_true;	\
}

#define TBrowserReply_InitCookieDialog(self, cmd)				\
{																\
	(self)->uCookieDialog.fAcceptCookie = slim_false;			\
}

#define TBrowserReply_InitConnectDialog(self, cmd)				\
{																\
	(self)->uConnectDialog.fDoConnect = slim_false;				\
}

static void
TBrowserReply_InitRedirectDialog(TBrowserReply *self, TBrowserCommand *in_cmd)
{
	self->uRedirectDialog.fDoRedirect = slim_true;
	switch (in_cmd->u.RedirectDialog.fStatusCode) {
	case SLIM_HTTP_CODE_Temporary_Redirect:
		self->uRedirectDialog.fMethod = in_cmd->u.RedirectDialog.fMethod;
		break;
	default:
		self->uRedirectDialog.fMethod = SLIM_CONTENT_METHOD_GET;
		break;
	}
}

#define TBrowserReply_InitPostDialog(self, cmd)					\
{																\
	(self)->uPostDialog.fDoPost = slim_false;					\
}

#define TBrowserReply_InitAuthDialog(self, cmd)					\
{																\
	(self)->uAuthDialog.fConfirmed = slim_false;				\
	(self)->uAuthDialog.fUserName = slim_nil;					\
	(self)->uAuthDialog.fPassword = slim_nil;					\
}

#define TBrowserReply_InitServerCertConfirmDialog(self, cmd)	\
{																\
	(self)->uServerCertConfirmDialog.fConfirmed = slim_false;	\
}

#define TBrowserReply_InitClientCertSelectDialog(self, cmd)						\
{																				\
	(self)->uClientCertSelectDialog.fIndex = SLIM_SSL_CLIENT_CERT_SEL_CANCEL;	\
}

#define TBrowserReply_InitStartScript(self, cmd)				\
{																\
	(self)->uStartScript.fAllowStart = slim_false;				\
}

#define TBrowserReply_InitJSConfirmDialog(self, cmd)			\
{																\
	(self)->uJSConfirmDialog.fConfirmed = slim_false;			\
}

#define TBrowserReply_InitJSPromptDialog(self, cmd)				\
{																\
	(self)->uJSPromptDialog.fConfirmed = slim_false;			\
	(self)->uJSPromptDialog.fValue = slim_nil;					\
}

#ifdef SLIM_CONFIG_DOM
#define TBrowserReply_InitJSHttpRequest(self, cmd)				\
{																\
	(self)->uJSHttpRequest.fDoRequestContent = slim_true;		\
}

#define TBrowserReply_InitJSTimeoutDialog(self, cmd)			\
{																\
	(self)->uJSTimeoutDialog.fAction = SLIM_BRREPLY_JSTIMEOUT_ABORT;		\
}
#endif

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
#define TBrowserReply_InitWMLSConfirmDialog(self, cmd)			\
{																\
	(self)->uWMLSConfirmDialog.fConfirmed = slim_false;			\
}

#define TBrowserReply_InitWMLSPromptDialog(self, cmd)			\
{																\
	(self)->uWMLSPromptDialog.fConfirmed = slim_false;			\
	(self)->uWMLSPromptDialog.fValue = slim_nil;				\
}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

#define TBrowserReply_InitOpenWindow(self, cmd)					\
{																\
	(self)->uOpenWindow.fDoRequestContent = slim_true;			\
	(self)->uOpenWindow.fTargetPane = slim_nil;					\
}

#define TBrowserReply_InitCloseWindow(self, cmd)				\
{																\
	(self)->uCloseWindow.fClose = slim_true;					\
}

#define TBrowserReply_InitStartPlugin(self, cmd)				\
{																\
	(self)->uStartPlugin.fAllowStart = slim_false;				\
}

/* API */

SLIM_API void
TBrowserCommand_Initialize(TBrowserCommand *self)
{
	TBrowserCommand_Tidy(self, slim_true);
}

SLIM_API void
TBrowserCommand_Finalize(TBrowserCommand *self)
{
	TBrowserCommand_Tidy(self, slim_false);
}

SLIM_API void
TBrowserCommand_Abort(TBrowserCommand *self)
{
	SLIM_ENTER(TBrowserCommand_Abort);
	if(TBrowserCommand_IsTidied(self) || TBrowserCommand_IsZapped(self))
		return;
	if (self->fAbortProc)
		(*self->fAbortProc)(self);
}

SLIM_API void
TBrowserReply_Initialize(TBrowserReply *self, TBrowserCommand *in_cmd)
{
	SLIM_ENTER(TBrowserReply_Initialize);

	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		TBrowserReply_InitSetLocation(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		TBrowserReply_InitRequestInclusion(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		TBrowserReply_InitHistoryBackForw(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG:
		TBrowserReply_InitCookieDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		TBrowserReply_InitConnectDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		TBrowserReply_InitRedirectDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_POST_DIALOG:
		TBrowserReply_InitPostDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		TBrowserReply_InitAuthDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
		TBrowserReply_InitServerCertConfirmDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG:
		TBrowserReply_InitClientCertSelectDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		TBrowserReply_InitStartScript(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		TBrowserReply_InitJSConfirmDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		TBrowserReply_InitJSPromptDialog(self, in_cmd);
		break;
#ifdef SLIM_CONFIG_DOM
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
		TBrowserReply_InitJSHttpRequest(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
		TBrowserReply_InitJSTimeoutDialog(self, in_cmd);
		break;
#endif
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
		TBrowserReply_InitWMLSConfirmDialog(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
		TBrowserReply_InitWMLSPromptDialog(self, in_cmd);
		break;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		TBrowserReply_InitOpenWindow(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		TBrowserReply_InitCloseWindow(self, in_cmd);
		break;
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		TBrowserReply_InitStartPlugin(self, in_cmd);
		break;
	default:
		break;
	}
}

SLIM_API void
TBrowserReply_Finalize(TBrowserReply *self)
{
	SLIM_ENTER(TBrowserReply_Finalize);
}

static void
TBrowserCommand_AbortSetLocation(TBrowserCommand *self)
{
	TBrowserPane *pane;
	pane = self->u.SetLocation.fBrowserPane;
	TBrowserWindow_DecrRootDocProgressCount(pane->fBrowserWindow, pane, slim_nil);
#ifdef SLIM_CONFIG_DEBUG_LOG
	if (self->u.SetLocation.fContentRequest.fURL) {
		slim_char *str;
		str = TURLString_Lock(self->u.SetLocation.fContentRequest.fURL);
		SLIM_LOG_MSG(("* Abort %s", str));
		TURLString_Unlock(self->u.SetLocation.fContentRequest.fURL);
	}
#endif
}

slim_bool
TBrowser_PostSetLocation(TBrowser *self, TBrowserPane *in_target_pane, TBrowserPane *in_src_pane, TContentRequest *in_req,
						 slim_pix in_form_pix, slim_pix in_history_entry_pix, TInvokerInfo *in_invoker_info)
{
	TBrowserCommand cmd;
#ifdef STB_PATCHES_SOP_BLACK_LIST
	slim_char *str;
	slim_pix pix;
	slim_char *file;
	slim_int error = slim_false;
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_SETLOCATION;
	cmd.fSubType = (TContentRequest_IsFormSubmit(in_req) ? SLIM_BRWCMD_SUBTYPE_BY_FORMSUBMIT : SLIM_BRWCMD_SUBTYPE_BY_SRCANCHOR);
	cmd.fAbortProc = TBrowserCommand_AbortSetLocation;
	cmd.u.SetLocation.fBrowser = TBrowserPane_Browser(in_target_pane);
	cmd.u.SetLocation.fBrowserPane = in_target_pane;
	cmd.u.SetLocation.fSrcPane = in_src_pane;
	cmd.u.SetLocation.fFormPix = in_form_pix;
	cmd.u.SetLocation.fHistoryEntryPix = in_history_entry_pix;
	cmd.u.SetLocation.fCachePix = ContentRequest_KeepCacheEntry(in_target_pane, in_req);
	TInvokerInfo_Duplicate(&cmd.u.SetLocation.fInvokerInfo, in_invoker_info);
	TContentRequest_Move(&cmd.u.SetLocation.fContentRequest, in_req);

	if (TBrowserPane_RequestIsFragmentJump(cmd.u.SetLocation.fBrowserPane, &cmd.u.SetLocation.fContentRequest)) {
		cmd.u.SetLocation.fContentRequest.fRequestTypeFlag |= SLIM_CONTENT_REQUEST_FRAGMENT_JUMP;
	} else {
		cmd.u.SetLocation.fContentRequest.fRequestTypeFlag &= ~SLIM_CONTENT_REQUEST_FRAGMENT_JUMP;
	}

#ifdef STB_PATCHES_SOP_BLACK_LIST
	if(EBL_isBlackListEnabled((slim_pix)in_target_pane->fBrowserWindow->fUserData))
	{
		str = TURLString_Lock(cmd.u.SetLocation.fContentRequest.fURL);
		pix = EBL_getFirstBlackFilePix((slim_pix)in_target_pane->fBrowserWindow->fUserData);
		if(pix){
			/*if there is something on list we check it */
			while(pix){
				file = EBL_getBlackFile((slim_pix)in_target_pane->fBrowserWindow->fUserData,pix);
				if(slim_strncmp_nocase(str,file,slim_strlen(file))==0){ /*strncmp return value has to be 0 (matches)*/
					/*it is on list and matches the black file/url*/
					error = slim_false;/*no error*/
					break;/*out of while loop*/
				}else { /*access denied !!! if this not matching the black list check further*/
					error = slim_true;
				}
				pix=EBL_getNextBlackFilePix((slim_pix)in_target_pane->fBrowserWindow->fUserData,pix);
			}
			if(error) {/*something on the list but no match */
				TBrowser_PostContentError(self, in_target_pane, SLIM_CONTENT_E_NO_CONTENT, -1, cmd.u.SetLocation.fContentRequest.fURL, 0, slim_false, slim_false);
				TURLString_Unlock(cmd.u.SetLocation.fContentRequest.fURL);
				TBrowserCommand_Finalize(&cmd);
				return slim_false;
			}
			
		}else {/*access denied !!! if this is not on the black list */
			TBrowser_PostContentError(self, in_target_pane, SLIM_CONTENT_E_NO_CONTENT, -1, cmd.u.SetLocation.fContentRequest.fURL, 0, slim_false, slim_false);
			TURLString_Unlock(cmd.u.SetLocation.fContentRequest.fURL);
			TBrowserCommand_Finalize(&cmd);
			return slim_false;
		}
	}
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	cmd.u.SetLocation.fIsVirusURL = slim_false;
	cmd.u.SetLocation.fLog = slim_nil;
	if(!TBrowser_Command_CheckVirus(self, &cmd)){
		TBrowserCommand_Finalize(&cmd);
		return slim_false;
	}
#endif

	if (TBrowser_CommandPost(self, &cmd)){
		SLIM_PANE_SET_STATE(in_target_pane, SLIM_PANE_STATE_WAIT_REPLY);
#ifdef SLIM_CONFIG_DEBUG_LOG
		if (cmd.u.SetLocation.fContentRequest.fURL) {
			slim_char *str;
			str = TURLString_Lock(cmd.u.SetLocation.fContentRequest.fURL);
			SLIM_LOG_MSG(("* SetLocation %s", str));
			TURLString_Unlock(cmd.u.SetLocation.fContentRequest.fURL);
		}
#endif
		TBrowserWindow_IncrRootDocProgressCount(in_target_pane->fBrowserWindow, in_target_pane, slim_nil);
		return slim_true;
	}

	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToSetLocation(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	slim_int err;
	slim_bool opened, ok = slim_true;
	TBrowserPane *pane;

	pane = in_cmd->u.SetLocation.fBrowserPane;
	if (!in_reply->uSetLocation.fDoRequestContent) {
		opened = slim_false;
	} else {
		err = TBrowserPane_RequestContent(pane, &in_cmd->u.SetLocation.fContentRequest,
			&in_cmd->u.SetLocation.fInvokerInfo, in_cmd->u.SetLocation.fHistoryEntryPix, &opened);
		if (err == SLIM_E_NOMEM)
			ok = slim_false;
	}
	if (!opened) {
		TBrowserPane_AbortOnload(pane);
		SLIM_PANE_SET_STATE(pane, SLIM_PANE_STATE_DORMANT);
	} else {
		SLIM_PANE_SET_STATE(pane, SLIM_PANE_STATE_WAIT_CONTENT);
	}
	TBrowserWindow_DecrRootDocProgressCount(pane->fBrowserWindow, pane, slim_nil);
#ifdef SLIM_CONFIG_DEBUG_LOG
	if (ok && in_cmd->u.SetLocation.fContentRequest.fURL) {
		slim_char *str;
		str = TURLString_Lock(in_cmd->u.SetLocation.fContentRequest.fURL);
		SLIM_LOG_MSG(("* Opened %s", str));
		TURLString_Unlock(in_cmd->u.SetLocation.fContentRequest.fURL);
	}
#endif
	return ok;
}

static void
TBrowserCommand_AbortRequestInclusion(TBrowserCommand *self)
{
	TBrowserPane *pane;
	pane = self->u.RequestInclusion.fBrowserPane;
	TBrowserWindow_DecrInclDocProgressCount(pane->fBrowserWindow, pane, slim_nil);
}

slim_bool
TBrowser_PostRequestInclusion(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req,
							  slim_pix in_incl_pix, slim_int in_incl_type, slim_int in_mimetype,
							  TInvokerInfo *in_invoker_info)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION;
	cmd.fSubType = in_incl_type;
	cmd.fAbortProc = TBrowserCommand_AbortRequestInclusion;
	cmd.u.RequestInclusion.fBrowser = TBrowserPane_Browser(in_pane);
	cmd.u.RequestInclusion.fBrowserPane = in_pane;
	cmd.u.RequestInclusion.fInclusionPix = in_incl_pix;
	cmd.u.RequestInclusion.fSpecifiedMIMEType = in_mimetype;
	cmd.u.RequestInclusion.fCachePix = ContentRequest_KeepCacheEntry(in_pane, in_req);
	TInvokerInfo_Duplicate(&cmd.u.RequestInclusion.fInvokerInfo, in_invoker_info);
	TContentRequest_Move(&cmd.u.RequestInclusion.fContentRequest, in_req);
	if (TBrowser_CommandPost(self, &cmd)){
		TBrowserWindow_IncrInclDocProgressCount(in_pane->fBrowserWindow, in_pane, slim_nil);
		return slim_true;
	}
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToRequestInclusion(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageInclusion *incl;
	TContent content;
	slim_int err;
	slim_pix pix;
	slim_bool share, ret;

	pane = in_cmd->u.RequestInclusion.fBrowserPane;
	depot = &pane->fPageDepot;
	pix = in_cmd->u.RequestInclusion.fInclusionPix;
	content = slim_nil;
	ret = slim_true;
	if (in_reply->uRequestInclusion.fDoRequestContent) {
		err = Content_Open(pane->fClass->fContentClass, &in_cmd->u.RequestInclusion.fContentRequest, &content);
		if (err == SLIM_E_OK) {
			TBrowserWindow_IncrInclDocProgressCount(pane->fBrowserWindow, pane, content);
		} else {
			content = slim_nil;
			ret = slim_false;
		}
	}
	TBrowserWindow_DecrInclDocProgressCount(pane->fBrowserWindow, pane, slim_nil);

	incl = TPageDepot_LockItem(depot, pix);
	if (incl->fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM) {
		if (content == slim_nil) {
			if (in_reply->uRequestInclusion.fDoRequestContent) {
				TPageDepot_URLNotifyNetworkErr(depot, (TPageInclusion_NPStream *)incl);
			} else {
				TPageDepot_URLNotifyUserBreak(depot, (TPageInclusion_NPStream *)incl);
			}
		}
	}
	incl->fContent = content;
	share = incl->fInclFlag & SLIM_PAGEINCL_FLAG_WAIT_SHARE;
	TPageInclusion_ClearWaitForReply(incl);
	TPageDepot_UnlockItem(depot, pix);
	if (share)
		TPageDepot_ShareInclusionContent(depot, pix);
	return ret;
}

static void
TBrowserCommand_AbortHistoryBackForw(TBrowserCommand *in_cmd)
{
	TBrowserHistory_ClearQuerying(&in_cmd->u.HistoryBackForw.fBrowserWindow->fHistory);
}

/* Ugh!: for backward compatibility. obsolete! */
static slim_bool
TBrowserCommand_InitObsoleteHistoryBackForwMembers(TBrowserCommand *in_cmd)
{
	slim_int i, cache_type;
	slim_pix cache_pix;
	slim_pix before_pix, after_pix;
	THTTPCacheKey key;
	THistoryEntry *entry;
	THistoryNodePane *pane_node;
	THistoryNodeContent *content_node;
	TURLString url, before_url, after_url;
	THistoryRequestInfo *info_list;
	TBrowserHistory *history;

	history = &in_cmd->u.HistoryBackForw.fBrowserWindow->fHistory;

	before_pix = history->fCurrentEntry;
	after_pix = TBrowserHistory_BackForwPix(history, in_cmd->u.HistoryBackForw.fStep);
	if (!before_pix || !after_pix)
		return slim_false;
	entry = TBrowserHistory_LocateItem(history, before_pix);
	url = entry->fURL;
	TBrowserHistory_UnlocateItem(history, before_pix);
	if (!url)
		return slim_false;
	before_url = URLString_NewUS(url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!before_url)
		return slim_false;
#endif
	entry = TBrowserHistory_LockItem(history, after_pix);
	url = entry->fURL;
	pane_node = TBrowserHistory_LockItem(history, entry->fPaneNode);
	SLIM_ASSERT(THistoryNodeBase_IsPane(pane_node->fBase));
	if (pane_node->fContent != slim_pix_nil) {
		content_node = TBrowserHistory_LockItem(history, pane_node->fContent);
		key.fURL = content_node->fURL;
		key.fMethod = content_node->fMethod;
		key.fPostData = content_node->fPostData;
		cache_pix = THTTPContentCache_Find(TBrowser_Cache(history->fBrowser), slim_true, &key, &cache_type);
		TBrowserHistory_UnlockItem(history, pane_node->fContent);
	} else {
		cache_pix = slim_pix_nil;
	}
	TBrowserHistory_UnlockItem(history, entry->fPaneNode);
	TBrowserHistory_UnlockItem(history, after_pix);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(url != slim_nil);
#endif
	after_url = URLString_NewUS(url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!after_url) {
		TURLString_Delete(before_url);
		return slim_false;
	}
#endif

	in_cmd->u.HistoryBackForw.fBeforeURL = before_url;
	in_cmd->u.HistoryBackForw.fAfterURL = after_url;
	in_cmd->u.HistoryBackForw.fCachePix = slim_pix_nil;
	if (cache_pix != slim_pix_nil && in_cmd->u.HistoryBackForw.fReqInfoList != slim_nil) {
		info_list = slim_handle_locate(in_cmd->u.HistoryBackForw.fReqInfoList);
		for (i = 0; i < in_cmd->u.HistoryBackForw.fRequests; ++i) {
			if (info_list[i].fCachePix == cache_pix)
				break;
		}
		if (i < in_cmd->u.HistoryBackForw.fRequests)
			in_cmd->u.HistoryBackForw.fCachePix = cache_pix;
		slim_handle_unlocate(in_cmd->u.HistoryBackForw.fReqInfoList);
	}

	return slim_true;
}

slim_bool
TBrowser_PostHistoryBackForw(TBrowser *self, TBrowserWindow *in_window, slim_int in_step, slim_int in_by,
							 TInvokerInfo *in_invoker_info)
{
	TBrowserCommand cmd;
	slim_int requests;
	TBrowserHistory *history;
	THistoryRequestInfo *info_list;

	history = &in_window->fHistory;

	TBrowserCommand_Initialize(&cmd);

	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW;
	cmd.fAbortProc = TBrowserCommand_AbortHistoryBackForw;
	cmd.u.HistoryBackForw.fBrowser = TBrowserWindow_Browser(in_window);
	cmd.u.HistoryBackForw.fBrowserWindow = in_window;
	cmd.u.HistoryBackForw.fStep = in_step;
	cmd.u.HistoryBackForw.fBy = in_by;
	cmd.u.HistoryBackForw.fCacheMode = BrowserHistory_CacheMode(history->fClass);
	TInvokerInfo_Duplicate(&cmd.u.HistoryBackForw.fInvokerInfo, in_invoker_info);

	requests = TBrowserHistory_GetRequestInfo(history, in_step, in_by, slim_nil);
	if (requests > 0) {
		cmd.u.HistoryBackForw.fReqInfoList = slim_handle_zeroalloc(sizeof(THistoryRequestInfo) * requests);
		if (cmd.u.HistoryBackForw.fReqInfoList == slim_nil)
			goto error_exit;

		info_list = slim_handle_lock(cmd.u.HistoryBackForw.fReqInfoList);
		cmd.u.HistoryBackForw.fRequests = TBrowserHistory_GetRequestInfo(history, in_step, in_by, info_list);
		slim_handle_unlock(cmd.u.HistoryBackForw.fReqInfoList);

		if (cmd.u.HistoryBackForw.fRequests != requests)
			goto error_exit;
	} else {
		cmd.u.HistoryBackForw.fRequests = 0;
		cmd.u.HistoryBackForw.fReqInfoList = slim_nil;
	}

	/* Ugh!: for backward compatibility. obsolete! */
	if (!TBrowserCommand_InitObsoleteHistoryBackForwMembers(&cmd))
		goto error_exit;

	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;

error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToHistoryBackForw(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	slim_bool result;
	THistoryRequestInfo *info_list;

	if (in_cmd->u.HistoryBackForw.fRequests > 0)
		info_list = slim_handle_lock(in_cmd->u.HistoryBackForw.fReqInfoList);
	else
		info_list = slim_nil;

	result = TBrowserHistory_ReplyToBackForw(&in_cmd->u.HistoryBackForw.fBrowserWindow->fHistory,
											 in_cmd->u.HistoryBackForw.fStep,
											 in_cmd->u.HistoryBackForw.fRequests,
											 info_list,
											 &in_cmd->u.HistoryBackForw.fInvokerInfo,
   											 in_reply->uHistoryBackForw.fDoHistoryBackForw);

	if (info_list != slim_nil)
		slim_handle_unlock(in_cmd->u.HistoryBackForw.fReqInfoList);

	return result;
}

slim_bool
TBrowser_PostCookieDialog(TBrowser *self, THTTPCookies *in_cookies, TURLString in_url,
	slim_char *in_cookie_string, slim_int in_cookie_string_len)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG;
	cmd.u.CookieDialog.fCookies = in_cookies;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	cmd.u.CookieDialog.fURL = URLString_NewUS(in_url);
	cmd.u.CookieDialog.fCookieString = String_NewSS(in_cookie_string, in_cookie_string_len);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (cmd.u.CookieDialog.fCookieString == slim_nil)
		goto error_exit;
#else
	if (cmd.u.CookieDialog.fURL == slim_nil || cmd.u.CookieDialog.fCookieString == slim_nil)
		goto error_exit;
#endif
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToCookieDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	slim_char *cookie;

	if (!in_reply->uCookieDialog.fAcceptCookie)
		return slim_true;
	cookie = TString_Lock(in_cmd->u.CookieDialog.fCookieString);
	THTTPCookies_SetCookieX(in_cmd->u.CookieDialog.fCookies, in_cmd->u.CookieDialog.fURL,
							cookie, slim_strlen(cookie));
	TString_Unlock(in_cmd->u.CookieDialog.fCookieString);
	return slim_true;
}

static void
TBrowserCommand_AbortConnectDialog(TBrowserCommand *self)
{
	THTTPChannel_AbortConnectDialog(self->u.ConnectDialog.fHTTPChannel);
}

slim_bool
TBrowser_PostConnectDialog(TBrowser *self, THTTPChannel in_channel, TURLString in_url, slim_int in_method,
						   TPostData in_post_data)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG;
	cmd.fAbortProc = TBrowserCommand_AbortConnectDialog;
	cmd.u.ConnectDialog.fHTTPChannel = in_channel;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	cmd.u.ConnectDialog.fURL = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (cmd.u.ConnectDialog.fURL == slim_nil)
		goto error_exit;
#endif
	cmd.u.ConnectDialog.fMethod = in_method;
	if (in_post_data) {
		cmd.u.ConnectDialog.fPostData = TPostData_Duplicate(in_post_data);
		if (cmd.u.PostDialog.fPostData == slim_nil)
			goto error_exit;
	} else {
		cmd.u.ConnectDialog.fPostData = slim_nil;
	}
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToConnectDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	if (in_reply->uConnectDialog.fDoConnect)
		THTTPChannel_ConfirmConnectDialog(in_cmd->u.ConnectDialog.fHTTPChannel);
	else
		TBrowserCommand_AbortConnectDialog(in_cmd);
	return slim_true;
}

SLIM_API slim_bool
TBrowserCommand_ConnectDialog_IsReposting(TBrowserCommand_ConnectDialog *in_cmd)
{
	return (THTTPChannel_IsReposting(in_cmd->fHTTPChannel) ? slim_true : slim_false);
}

static void
TBrowserCommand_AbortRedirectDialog(TBrowserCommand *self)
{
	THTTPChannel_AbortRedirectDialog(self->u.RedirectDialog.fHTTPChannel);
}

slim_bool
TBrowser_PostRedirectDialog(TBrowser *self, THTTPChannel in_channel, 
							slim_int in_status_code, slim_int in_content_by, slim_int in_method, TURLString in_url, TURLString in_new_url)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG;
	cmd.u.RedirectDialog.fHTTPChannel = in_channel;
	cmd.u.RedirectDialog.fStatusCode = in_status_code;
	cmd.u.RedirectDialog.fContentBy = in_content_by;
	cmd.u.RedirectDialog.fMethod = in_method;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil && in_new_url != slim_nil);
#endif
	cmd.u.RedirectDialog.fURL = URLString_NewUS(in_url);
	cmd.u.RedirectDialog.fNewURL = URLString_NewUS(in_new_url);
	cmd.fAbortProc = TBrowserCommand_AbortRedirectDialog;
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!cmd.u.RedirectDialog.fURL || !cmd.u.RedirectDialog.fNewURL) {
		goto err_exit;
	}
#endif
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if(!TBrowser_Command_CheckVirus(self, &cmd)){
		goto err_exit;
	}
#endif

	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;

err_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToRedirectDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	if (in_reply->uRedirectDialog.fDoRedirect)
		THTTPChannel_ConfirmRedirectDialog(in_cmd->u.RedirectDialog.fHTTPChannel, 
										   in_reply->uRedirectDialog.fMethod, in_cmd->u.RedirectDialog.fNewURL);
	else
		THTTPChannel_AbortRedirectDialog(in_cmd->u.RedirectDialog.fHTTPChannel);
	return slim_true;
}

static void
TBrowserCommand_AbortPostDialog(TBrowserCommand *self)
{
	THTTPChannel_AbortConnectDialog(self->u.PostDialog.fHTTPChannel);
}

slim_bool
TBrowser_PostPostDialog(TBrowser *self, THTTPChannel in_channel, TURLString in_url, TPostData in_post_data)
{
	TBrowserCommand cmd;

	SLIM_ASSERT(in_post_data);
	
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_POST_DIALOG;
	cmd.fAbortProc = TBrowserCommand_AbortPostDialog;
	cmd.u.PostDialog.fHTTPChannel = in_channel;
	cmd.u.PostDialog.fURL = URLString_NewUS(in_url);
	if(in_post_data)
		cmd.u.PostDialog.fPostData = TPostData_Duplicate(in_post_data);
	if (cmd.u.PostDialog.fURL == slim_nil || cmd.u.PostDialog.fPostData == slim_nil)
		goto error_exit;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToPostDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	if (in_reply->uPostDialog.fDoPost)
		THTTPChannel_ConfirmConnectDialog(in_cmd->u.PostDialog.fHTTPChannel);
	else
		TBrowserCommand_AbortPostDialog(in_cmd);
	return slim_true;
}

static void
TBrowserCommand_AbortAuthDialog(TBrowserCommand *self)
{
	THTTPChannel_AbortAuthDialog(self->u.AuthDialog.fHTTPChannel);
}

slim_bool
TBrowser_PostAuthDialog(TBrowser *self, THTTPChannel in_channel, slim_int in_target, slim_int in_type,
	slim_split_ss *in_challenge, slim_split_ss *in_realm, TURLString in_url, TFixedString in_host, slim_int in_port)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_AUTH_DIALOG;
	cmd.fAbortProc = TBrowserCommand_AbortAuthDialog;
	cmd.u.AuthDialog.fHTTPChannel = in_channel;
	cmd.u.AuthDialog.fTarget = in_target;
	cmd.u.AuthDialog.fType = in_type;
	cmd.u.AuthDialog.fChallenge = String_NewSS(in_challenge->s, in_challenge->len);
	cmd.u.AuthDialog.fRealm = String_NewSS(in_realm->s, in_realm->len);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	cmd.u.AuthDialog.fURL = URLString_NewUS(in_url);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (cmd.u.AuthDialog.fRealm == slim_nil ||
		cmd.u.AuthDialog.fChallenge == slim_nil)
		goto error_exit;
#else
	if (cmd.u.AuthDialog.fURL == slim_nil   ||
		cmd.u.AuthDialog.fRealm == slim_nil ||
		cmd.u.AuthDialog.fChallenge == slim_nil)
		goto error_exit;
#endif
	if (in_host){
		cmd.u.AuthDialog.fProxyHost = FixedString_NewFS(in_host);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (cmd.u.AuthDialog.fProxyHost == slim_nil)
			goto error_exit;
#endif
		cmd.u.AuthDialog.fProxyPort = in_port;
	}
	HTTPStream_FindAuthCandidate(TBrowser_HTTPStreamClass(self),
		cmd.u.AuthDialog.fURL, in_target, cmd.u.AuthDialog.fProxyHost, in_port,
		&cmd.u.AuthDialog.fRealm, &cmd.u.AuthDialog.fUserName, &cmd.u.AuthDialog.fPassword,
		&cmd.u.AuthDialog.fKeepUserName, &cmd.u.AuthDialog.fKeepPassword);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToAuthDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_AuthDialog *cmd;
	TString user, pass;
	slim_char *challenge, *realm;
	slim_split_ss challenge_ss, realm_ss;

	cmd = &in_cmd->u.AuthDialog;
	if (in_reply->uAuthDialog.fConfirmed){
		user = String_NewCS(in_reply->uAuthDialog.fUserName);
		if (user == slim_nil)
			return slim_false;
		pass = String_NewCS(in_reply->uAuthDialog.fPassword);
		if (pass == slim_nil){
			TString_Delete(user);
			return slim_false;
		}
		challenge = TString_Lock(cmd->fChallenge);
		realm = TString_Lock(cmd->fRealm);
		SLIM_SPLIT_SS_SET(challenge_ss, challenge, slim_strlen(challenge));
		SLIM_SPLIT_SS_SET(realm_ss, realm, slim_strlen(realm));
		THTTPChannel_ConfirmAuthDialogX(cmd->fHTTPChannel,
			cmd->fType, cmd->fTarget, &challenge_ss, &realm_ss,
			user, pass, cmd->fProxyHost, cmd->fProxyPort,
			in_reply->uAuthDialog.fKeepUserName, in_reply->uAuthDialog.fKeepPassword);
		TString_Unlock(in_cmd->u.AuthDialog.fRealm);
		TString_Unlock(in_cmd->u.AuthDialog.fChallenge);
		TString_Delete(pass);
		TString_Delete(user);
	}else{
		TBrowserCommand_AbortAuthDialog(in_cmd);
	}
	return slim_true;
}

static void
TBrowserCommand_AbortServerCertConfirmDialog(TBrowserCommand *self)
{
	TSSL_ServerCertConfirm(self->u.ServerCertConfirmDialog.fSSL, self->u.ServerCertConfirmDialog.fVerifyResult,
		slim_false);
}

slim_bool
TBrowser_PostServerCertConfirmDialog(TBrowser *self, TSSL in_ssl, slim_int in_verify_result, TCertList in_list)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG;
	cmd.fAbortProc = TBrowserCommand_AbortServerCertConfirmDialog;
	cmd.u.ServerCertConfirmDialog.fSSL = in_ssl;
	cmd.u.ServerCertConfirmDialog.fVerifyResult = in_verify_result;
	cmd.u.ServerCertConfirmDialog.fCertList = TCertList_Clone(in_list);
	if (cmd.u.ServerCertConfirmDialog.fCertList == slim_nil)
		goto error_exit;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToServerCertConfirmDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TSSL_ServerCertConfirm(in_cmd->u.ServerCertConfirmDialog.fSSL,
		in_cmd->u.ServerCertConfirmDialog.fVerifyResult,
		in_reply->uServerCertConfirmDialog.fConfirmed);
	return slim_true;
}

static void
TBrowserCommand_AbortClientCertSelectDialog(TBrowserCommand *self)
{
	TSSL_ClientCertSelect(self->u.ClientCertSelectDialog.fSSL, -1);
}

slim_bool
TBrowser_PostClientCertSelectDialog(TBrowser *self, TSSL in_ssl, TClientCertList in_list)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG;
	cmd.fAbortProc = TBrowserCommand_AbortClientCertSelectDialog;
	cmd.u.ClientCertSelectDialog.fSSL = in_ssl;
	cmd.u.ClientCertSelectDialog.fList = TClientCertList_Clone(in_list);
	if (cmd.u.ClientCertSelectDialog.fList == slim_nil)
		goto error_exit;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToClientCertSelectDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TSSL_ClientCertSelect(in_cmd->u.ClientCertSelectDialog.fSSL, in_reply->uClientCertSelectDialog.fIndex);
	return slim_true;
}

slim_bool
TBrowser_PostStartScript(TBrowser *self, TBrowserPane *in_pane)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_START_SCRIPT;
	cmd.fAbortProc = slim_nil;
	cmd.u.StartScript.fPane = in_pane;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToStartScript(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_StartScript *cmd = &in_cmd->u.StartScript;
	TPageDepot *depot = TBrowserPane_PageDepot(cmd->fPane);

	if (in_reply->uStartScript.fAllowStart) {
		TPageDepot_SetPermitScript(depot);
	} else {
		TPageDepot_SetInhibitScript(depot);
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_DOM
slim_bool
TBrowser_PostJSAlertDialog(TBrowser *self, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len,
	TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG;
	cmd.fAbortProc = in_abort_proc;
	cmd.u.JSAlertDialog.fBind = in_bind;
	cmd.u.JSAlertDialog.fPane = in_bind->fSelfPane;
	cmd.u.JSAlertDialog.fMessage = String_NewSS(in_message, in_message_len);
	if (cmd.u.JSAlertDialog.fMessage == slim_nil)
		goto error_exit;
	TInvokerInfo_Duplicate(&cmd.u.JSAlertDialog.fInvokerInfo, in_invoker_info);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToJSAlertDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TDOMBind_ClearWaitForDialog(in_cmd->u.JSAlertDialog.fBind);
	TDOMBind_SetReturnFromDialog(in_cmd->u.JSAlertDialog.fBind);
	return slim_true;
}

slim_bool
TBrowser_PostJSConfirmDialog(TBrowser *self, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len,
							 slim_char *in_positive_label, slim_int in_positive_label_len,
							 slim_char *in_negative_label, slim_int in_negative_label_len, 
							 TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG;
	cmd.fAbortProc = in_abort_proc;
	cmd.u.JSConfirmDialog.fBind = in_bind;
	cmd.u.JSConfirmDialog.fPane = in_bind->fSelfPane;
	cmd.u.JSConfirmDialog.fMessage = String_NewSS(in_message, in_message_len);
	if (cmd.u.JSConfirmDialog.fMessage == slim_nil)
		goto error_exit;
	if (in_positive_label) {
		cmd.u.JSConfirmDialog.fPositiveLabel = String_NewSS(in_positive_label, in_positive_label_len);
		if (cmd.u.JSConfirmDialog.fPositiveLabel == slim_nil)
			goto error_exit;
	} else {
		cmd.u.JSConfirmDialog.fPositiveLabel = slim_nil;
	}
	if (in_negative_label) {
		cmd.u.JSConfirmDialog.fNegativeLabel = String_NewSS(in_negative_label, in_negative_label_len);
		if (cmd.u.JSConfirmDialog.fNegativeLabel == slim_nil)
			goto error_exit;
	} else {
		cmd.u.JSConfirmDialog.fNegativeLabel = slim_nil;
	}

	TInvokerInfo_Duplicate(&cmd.u.JSConfirmDialog.fInvokerInfo, in_invoker_info);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToJSConfirmDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TDOMBind_GetSetDialogUserData(in_cmd->u.JSConfirmDialog.fBind, (slim_opaque *)&in_reply->uJSConfirmDialog.fConfirmed);
	TDOMBind_ClearWaitForDialog(in_cmd->u.JSConfirmDialog.fBind);
	TDOMBind_SetReturnFromDialog(in_cmd->u.JSConfirmDialog.fBind);
	return slim_true;
}

slim_bool
TBrowser_PostJSPromptDialog(TBrowser *self, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_value, slim_int in_value_len,
	TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG;
	cmd.fAbortProc = in_abort_proc;
	cmd.u.JSPromptDialog.fBind = in_bind;
	cmd.u.JSPromptDialog.fPane = in_bind->fSelfPane;
	cmd.u.JSPromptDialog.fMessage = String_NewSS(in_message, in_message_len);
	if (cmd.u.JSPromptDialog.fMessage == slim_nil)
		goto error_exit;
	cmd.u.JSPromptDialog.fValue = String_NewSS(in_value, in_value_len);
	if (cmd.u.JSPromptDialog.fValue == slim_nil)
		goto error_exit;
	TInvokerInfo_Duplicate(&cmd.u.JSPromptDialog.fInvokerInfo, in_invoker_info);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToJSPromptDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TString str;
	slim_bool ok = slim_true;

	if (in_reply->uJSPromptDialog.fConfirmed){
		str = String_NewCS(in_reply->uJSPromptDialog.fValue);
		if (str)
			TDOMBind_GetSetDialogUserData(in_cmd->u.JSConfirmDialog.fBind, (slim_opaque *)&str);
		else
			ok = slim_false;
	}
	TDOMBind_ClearWaitForDialog(in_cmd->u.JSPromptDialog.fBind);
	TDOMBind_SetReturnFromDialog(in_cmd->u.JSPromptDialog.fBind);
	return ok;
}

static void
TBrowserCommand_AbortJSHttpRequest(TBrowserCommand *self)
{
	TBrowserCommand_JSHttpRequest *cmd = &self->u.JSHttpRequest;
	if (cmd->fEngineClass && cmd->fObject) {
		DOMBind_AbortHttpRequest(cmd->fEngineClass, cmd->fObject);
	}
}

slim_bool
TBrowser_PostJSHttpRequest(TBrowser *self, TScriptEngineClass *in_engine_class, TDOMObj in_object, TBrowserPane *in_src_pane,
	TContentRequest *in_req, TInvokerInfo *in_invoker_info)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST;
	cmd.fAbortProc = TBrowserCommand_AbortJSHttpRequest;
	cmd.u.JSHttpRequest.fEngineClass = in_engine_class;
	cmd.u.JSHttpRequest.fObject = in_object;
#ifdef SLIM_CONFIG_LOOM
	if (!TDOMObj_GCLock(in_engine_class, in_object)) {
		TBrowserCommand_Finalize(&cmd);
		return slim_false;
	}
#else
	TDOMObj_GCLock(in_engine_class, in_object);
#endif
	cmd.u.JSHttpRequest.fSrcPane = in_src_pane;
	TContentRequest_Move(&cmd.u.JSHttpRequest.fContentRequest, in_req);
	TInvokerInfo_Duplicate(&cmd.u.JSHttpRequest.fInvokerInfo, in_invoker_info);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
void TBrowser_WidgetLogRequestUpdateByConnection(TBrowser *self);
#endif

static slim_bool
TBrowser_ReplyToJSHttpRequest(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_JSHttpRequest *cmd = &in_cmd->u.JSHttpRequest;
#ifdef SLIM_CONFIG_USE_WIDGET
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowserWindow *window;
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */
#endif /* SLIM_CONFIG_USE_WIDGET */

	if (in_reply->uJSHttpRequest.fDoRequestContent) {
		DOMBind_PermitHttpRequest(cmd->fEngineClass, cmd->fObject);
#ifdef SLIM_CONFIG_USE_WIDGET
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
		window = TBrowserPane_BrowserWindow(in_cmd->u.JSHttpRequest.fSrcPane);
		if (TBrowserWindow_WindowType(window) == SLIM_BRWIN_TYPE_WIDGET) {
			TBrowser_WidgetLogRequestUpdateByConnection(self);
		}
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */
#endif /* SLIM_CONFIG_USE_WIDGET */
	} else {
		DOMBind_AbortHttpRequest(cmd->fEngineClass, cmd->fObject);
	}
	return slim_true;
}

static void
TBrowserCommand_AbortJSTimeoutDialog(TBrowserCommand *self)
{
	TBrowserCommand_JSTimeoutDialog *cmd = &self->u.JSTimeoutDialog;
	if (cmd->fThread) {
		TJSThread_SetFatalError(cmd->fThread);
	}
}

slim_bool
TBrowser_PostJSTimeoutDialog(slim_opaque in_thread)
{
	TBrowserCommand cmd;
	TDOMBind *bind;
	TBrowserPane *pane;

	TBrowserCommand_Initialize(&cmd);
	SLIM_ASSERT(in_thread);
	bind = TScriptEngine_GetBind((TScriptEngine)in_thread);
	pane = bind->fSelfPane;

	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG;
	cmd.fAbortProc = TBrowserCommand_AbortJSTimeoutDialog;
	cmd.u.JSTimeoutDialog.fThread = (TJSThread)in_thread;
	cmd.u.JSTimeoutDialog.fPane = pane;

	if (TBrowser_CommandPost(TBrowserPane_Browser(pane), &cmd)) {
		return slim_true;
	}

	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToJSTimeoutDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_JSTimeoutDialog *cmd = &in_cmd->u.JSTimeoutDialog;

	switch (in_reply->uJSTimeoutDialog.fAction) {
	case SLIM_BRREPLY_JSTIMEOUT_ABORT:
		if (cmd->fThread) {
			TJSThread_SetFatalError(cmd->fThread);
		}
		break;
	case SLIM_BRREPLY_JSTIMEOUT_CONTINUE_CHECK:
		if (cmd->fThread) {
			TJSThread_ResetElapsedTime(cmd->fThread);
		}
		break;
	case SLIM_BRREPLY_JSTIMEOUT_CONTINUE_NOCHECK:
		if (cmd->fThread) {
			TJSThread_SetIgnoreTimeout(cmd->fThread);
		}
		break;
	}

	return slim_true;
}

struct TBrowserCommand_IsJSTimeoutDialogArg_ {
	TJSThread fThread;
};
typedef struct TBrowserCommand_IsJSTimeoutDialogArg_ TBrowserCommand_IsJSTimeoutDialogArg;

static slim_bool
TBrowserCommand_IsJSTimeoutDialog(TBrowserCommand *in_cmd, slim_opaque in_arg)
{
	TBrowserCommand_IsJSTimeoutDialogArg *arg;

	arg = (TBrowserCommand_IsJSTimeoutDialogArg *)in_arg;
	if (in_cmd->fCommandID == SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG &&
		in_cmd->u.JSTimeoutDialog.fThread == arg->fThread) {
		return slim_true;
	}

	return slim_false;
}

void
TBrowser_ZapJSTimeoutRelatedCommands(slim_opaque in_thread)
{
	TBrowserCommand_IsJSTimeoutDialogArg arg;
	TBRCmdMatchParam param;
	TDOMBind *bind;

	SLIM_ASSERT(in_thread);
	arg.fThread = (TScriptEngine)in_thread;

	param.fType = SLIM_BRCMD_MATCH_CALLBACK;
	param.u.Callback.fArg = (slim_opaque)&arg;
	param.u.Callback.fProc = TBrowserCommand_IsJSTimeoutDialog;
	
	bind = TScriptEngine_GetBind((TScriptEngine)in_thread);
	if (bind != slim_nil && bind->fSelfPane != slim_nil) {
		TBrowser_ZapCommandsByParam(TBrowserPane_Browser(bind->fSelfPane), &param);
	}

	TBrowser_ZapUserBrowserCommand(TBrowserPane_Browser(bind->fSelfPane), &param);
}
#endif/* SLIM_CONFIG_DOM */

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
/* WMLScript */
slim_bool
TBrowser_PostWMLSAlertDialog(TBrowser *self, TString in_message, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;

	if (WMLScript_IsKilled()) {
		return slim_false;
	}

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG;
	cmd.fAbortProc = in_abort_proc;
	/*
	 * WMLScript TODO-Future: If the TWMLScript object will not be a Singleton, Set TWMLScript object to cmd.
	 * Not needed: cmd.u.WMLSAlertDialog.fBind = in_bind;
	 * Not needed: cmd.u.WMLSAlertDialog.fPane = in_bind->fSelfPane;
	 */
	cmd.u.WMLSAlertDialog.fMessage = String_NewTS(in_message);
	if (cmd.u.WMLSAlertDialog.fMessage == slim_nil) {
		goto error_exit;
	}
	if (TBrowser_CommandPost(self, &cmd)) {
		return slim_true;
	}
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

/* WMLScript */
static slim_bool
TBrowser_ReplyToWMLSAlertDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	if (WMLScript_IsKilled()) {
		return slim_true;
	}

	WMLScript_ReplyToAlertDlg();
	/*
	 * Not needed: TDOMBind_ClearWaitForAlertDialog(in_cmd->u.WMLSAlertDialog.fBind);
	 * Not needed: TDOMBind_SetReturnFromAlertDialog(in_cmd->u.WMLSAlertDialog.fBind);
	 */
	return slim_true;
}

/* WMLScript */
slim_bool
TBrowser_PostWMLSConfirmDialog(TBrowser *self, TString in_message, TString in_positiveLabel, TString in_negativeLabel, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;

	if (WMLScript_IsKilled()) {
		return slim_false;
	}

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG;
	cmd.fAbortProc = in_abort_proc;
	/*
	 * WMLScript TODO-Future: If the TWMLScript object will not be a Singleton, Set TWMLScript object to cmd.
	 * Not needed: cmd.u.WMLSConfirmDialog.fBind = in_bind;
	 * Not needed: cmd.u.WMLSConfirmDialog.fPane = in_bind->fSelfPane;
	 */
	cmd.u.WMLSConfirmDialog.fMessage = String_NewTS(in_message);
	if (cmd.u.WMLSConfirmDialog.fMessage == slim_nil) {
		goto error_exit;
	}

	cmd.u.WMLSConfirmDialog.fPositiveLabel = String_NewTS(in_positiveLabel);
	if (cmd.u.WMLSConfirmDialog.fPositiveLabel == slim_nil) {
		goto error_exit;
	}

	cmd.u.WMLSConfirmDialog.fNegativeLabel = String_NewTS(in_negativeLabel);
	if (cmd.u.WMLSConfirmDialog.fNegativeLabel == slim_nil) {
		goto error_exit;
	}
		
	if (TBrowser_CommandPost(self, &cmd)) {
		return slim_true;
	}
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}


/* WMLScript */
static slim_bool
TBrowser_ReplyToWMLSConfirmDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	if (WMLScript_IsKilled()) {
		return slim_true;
	}

	WMLScript_ReplyToConfirmDlg(in_reply->uWMLSConfirmDialog.fConfirmed);
	/*
	 * Not needed: TDOMBind_ClearWaitForConfirmDialog(in_cmd->u.WMLSConfirmDialog.fBind);
	 * Not needed: TDOMBind_SetReturnFromConfirmDialog(in_cmd->u.WMLSConfirmDialog.fBind);
	 */
	return slim_true;
}

/* WMLScript */
slim_bool
TBrowser_PostWMLSPromptDialog(TBrowser *self, TString in_message, TString in_value, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;

	if (WMLScript_IsKilled()) {
		return slim_false;
	}

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG;
	cmd.fAbortProc = in_abort_proc;
	/*
	 * WMLScript TODO-Future: If the TWMLScript object will not be a Singleton, Set TWMLScript object to cmd.
	 * Not needed: cmd.u.WMLSPromptDialog.fBind = in_bind;
	 * Not needed: cmd.u.WMLSPromptDialog.fPane = in_bind->fSelfPane;
	 */
	cmd.u.WMLSPromptDialog.fMessage = String_NewTS(in_message);
	if (cmd.u.WMLSPromptDialog.fMessage == slim_nil) {
		goto error_exit;
	}
	cmd.u.WMLSPromptDialog.fValue = String_NewTS(in_value);
	if (cmd.u.WMLSPromptDialog.fValue == slim_nil) {
		goto error_exit;
	}
	if (TBrowser_CommandPost(self, &cmd)) {
		return slim_true;
	}
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

/* WMLScript */
static slim_bool
TBrowser_ReplyToWMLSPromptDialog(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TString str;

	if (WMLScript_IsKilled()) {
		return slim_true;
	}

	str = (in_reply->uWMLSPromptDialog.fConfirmed) ? String_NewCS(in_reply->uWMLSPromptDialog.fValue) : slim_nil;
	/* WMLScript engine is resposible for disposing 'str'. */
	WMLScript_ReplyToPromptDlg(str);
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

slim_bool
TBrowser_PostOpenWindow(TBrowser *self, TBrowserPane *in_pane, TFixedString in_target_name,
						TFixedString in_feature, slim_int in_by, TContentRequest *in_req, slim_pix in_form_pix,
						TDOMBind *in_bind, TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self))
{
	TBrowserCommand cmd;
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_OPEN_WINDOW;
	cmd.fAbortProc = in_abort_proc;
	cmd.fSubType = ((in_req && TContentRequest_IsFormSubmit(in_req)) ? SLIM_BRWCMD_SUBTYPE_BY_FORMSUBMIT : SLIM_BRWCMD_SUBTYPE_BY_SRCANCHOR);
	cmd.u.OpenWindow.fSrcPane = in_pane;
	cmd.u.OpenWindow.fFormPix = in_form_pix;
	cmd.u.OpenWindow.fBrowser = TBrowserPane_Browser(in_pane);
	/*
	HTML 4.01 Specification
	in case of target="_blank" The user agent should load the designated document in a new, unnamed window.
	 */
	if (!in_target_name || TFixedString_EqualSS(in_target_name, SLIM_T("_blank"), 6)) {
		cmd.u.OpenWindow.fTargetName = slim_nil;
	} else {
		cmd.u.OpenWindow.fTargetName = FixedString_NewFS(in_target_name);
	}

	cmd.u.OpenWindow.fFeature = in_feature ? FixedString_NewFS(in_feature) : slim_nil;
	cmd.u.OpenWindow.fBy = in_by;
	cmd.u.OpenWindow.fBind = in_bind;
	TInvokerInfo_Duplicate(&cmd.u.OpenWindow.fInvokerInfo, in_invoker_info);
	cmd.u.OpenWindow.fCachePix = ContentRequest_KeepCacheEntry(in_pane, in_req);
	if (in_req) {
		cmd.u.OpenWindow.fWithRequest = slim_true;
		TContentRequest_Move(&cmd.u.OpenWindow.fContentRequest, in_req);
	} else {
		cmd.u.OpenWindow.fWithRequest = slim_false;
	}

	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToOpenWindow(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserPane *target;
	slim_int err = SLIM_E_OK;

	target = in_reply->uOpenWindow.fTargetPane;

	if (in_reply->uOpenWindow.fDoRequestContent
		&& in_cmd->u.OpenWindow.fWithRequest && target) {
		err = TBrowserPane_RequestContent(target, &in_cmd->u.OpenWindow.fContentRequest,
			&in_cmd->u.OpenWindow.fInvokerInfo, slim_pix_nil, slim_nil);
	}
	if (in_cmd->u.OpenWindow.fBy == SLIM_BRWCMD_OPEN_WINDOW_BY_SCRIPT) {
#ifdef SLIM_CONFIG_DOM
		TDOMBind_GetSetDialogUserData(in_cmd->u.OpenWindow.fBind, (slim_opaque *)&target);
		TDOMBind_ClearWaitForDialog(in_cmd->u.OpenWindow.fBind);
		TDOMBind_SetReturnFromDialog(in_cmd->u.OpenWindow.fBind);
		if(in_cmd->u.OpenWindow.fWithRequest && in_cmd->u.OpenWindow.fContentRequest.fURL && target) {
			target->fSourceURL = URLString_NewUS(in_cmd->u.OpenWindow.fContentRequest.fURL);
		}
#else
		SLIM_ASSERT(slim_false);
#endif
	}
	return (err != SLIM_E_NOMEM);
}

slim_bool
TBrowser_PostCloseWindow(TBrowser *self, TBrowserPane *in_src_pane, TBrowserWindow *in_window,
						 slim_int in_by, TInvokerInfo *in_invoker_info)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW;
	cmd.fAbortProc = slim_nil;
	cmd.u.CloseWindow.fSrcPane = in_src_pane;
	cmd.u.CloseWindow.fWindow = in_window;
	cmd.u.CloseWindow.fBy = in_by;
	TInvokerInfo_Duplicate(&cmd.u.CloseWindow.fInvokerInfo, in_invoker_info);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToCloseWindow(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_CloseWindow *cmd = &in_cmd->u.CloseWindow;
	TBrowserPane *pane;
	TPageEvent event;

	if (!in_reply->uCloseWindow.fClose)
		return slim_true;
	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Unload.fFiredBy = SLIM_PAGEEVENT_UNLOAD_BY_CLOSEWINDOW;
	event.u.Unload.fWindow = cmd->fWindow;
	event.u.Unload.fCloseBy = cmd->fBy;
	pane = cmd->fWindow->fRootPane;
	if (pane != slim_nil && TBrowserPane_FireUnloadEvent(pane, &event))
		return slim_true;
	else
		return TBrowser_PostDeleteWindow(self, cmd->fWindow);
}

slim_bool
TBrowser_PostStartPlugin(TBrowser *self, TNSPlugin *in_plugin, slim_pix in_class_pix,
	slim_pix in_instance_pix, TBrowserPane *in_pane, slim_int in_type_id, TString in_classid, TURLString in_url, TString in_name, TString in_desc)
{
	TBrowserCommand cmd;
	TURLString url;
	TString classid, name, desc;

	if (in_url) {
		url = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!url)
			return slim_false;
#endif
	} else {
		url = slim_nil;
	}

	if (in_classid) {
		classid = String_NewTS(in_classid);
		if (!classid) {
			if (url)
				TURLString_Delete(url);
			return slim_false;
		}
	} else {
		classid = slim_nil;
	}

	if (in_name) {
		name = String_NewTS(in_name);
		if (!name) {
			if (url)
				TURLString_Delete(url);
			if (classid)
				TString_Delete(classid);
			return slim_false;
		}
	} else {
		name = slim_nil;
	}

	if (in_desc) {
		desc = String_NewTS(in_desc);
		if (!desc) {
			if (url)
				TURLString_Delete(url);
			if (classid)
				TString_Delete(classid);
			if (name)
				TString_Delete(name);
			return slim_false;
		}
	} else {
		desc = slim_nil;
	}

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_START_PLUGIN;
	cmd.fAbortProc = slim_nil;
	cmd.u.StartPlugin.fNSPlugin = in_plugin;
	cmd.u.StartPlugin.fClassPix = in_class_pix;
	cmd.u.StartPlugin.fInstancePix = in_instance_pix;
	cmd.u.StartPlugin.fPane = in_pane;
	cmd.u.StartPlugin.fMIMEType = in_type_id;
	cmd.u.StartPlugin.fURL = url;
	cmd.u.StartPlugin.fClassID = classid;
	cmd.u.StartPlugin.fName = name;
	cmd.u.StartPlugin.fDescription = desc;
	if (!TBrowser_CommandPost(self, &cmd)) {
		TBrowserCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}

static slim_bool
TBrowser_ReplyToStartPlugin(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_StartPlugin *cmd = &in_cmd->u.StartPlugin;
	slim_int err, flag;

	if (in_reply->uStartPlugin.fAllowStart)
		flag = SLIM_NSPLUGIN_FLAG_PERMIT_START;
	else
		flag = SLIM_NSPLUGIN_FLAG_INHIBIT_START;
	TNSPlugin_SetInstanceFlag(cmd->fNSPlugin, cmd->fInstancePix, flag);
	err = TNSPlugin_StartInstance(cmd->fNSPlugin, cmd->fClassPix, slim_pix_nil, cmd->fClassID, cmd->fInstancePix);
	if (err == SLIM_E_OK) {
		TNSPlugin_InvalRectInstance(cmd->fNSPlugin, cmd->fInstancePix);
	}
	return err == SLIM_E_OK;
}

slim_bool
TBrowser_PostRequestRenovate(TBrowser *self, TBrowserPane *in_pane, TRenovateInfo *in_info)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE;
	cmd.u.RequestRenovate.fPane = in_pane;
	cmd.u.RequestRenovate.fRenovateInfo = *in_info;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToRequestRenovate(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserPane_Renovate(in_cmd->u.RequestRenovate.fPane, &in_cmd->u.RequestRenovate.fRenovateInfo);
	return slim_true;
}

slim_bool
TBrowser_PostHelperTypeAvail(TBrowser *self, slim_pix in_stream_pix)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL;
	cmd.u.HelperTypeAvail.fStreamPix = in_stream_pix;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostHelperDone(TBrowser *self, slim_pix in_stream_pix)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_HELPER_DONE;
	cmd.u.HelperDone.fStreamPix = in_stream_pix;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostHelperProgressInfo(TBrowser *self, slim_pix in_stream_pix)
{
	TBrowserCommand cmd;
	TStreamContent content;

	if(!(self->fHelperApp.fFlag & SLIM_HELPAPP_FLAG_NOTIFY_PROGRESSINFO))
		return slim_true;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO;
	cmd.u.HelperProgressInfo.fStreamPix = in_stream_pix;
	content = THelperApp_StreamContent(&self->fHelperApp, in_stream_pix);
	cmd.u.HelperProgressInfo.fCurrentLength = TStreamContent_CurrentLength(content);
	cmd.u.HelperProgressInfo.fContentLength = TStreamContent_ContentLength(content);
	
	if (!TBrowser_CommandPost(self, &cmd)){
		TBrowserCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TBrowser_PostDeleteWindow(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW;
	cmd.fAbortProc = slim_nil;
	cmd.u.DeleteWindow.fWindow = in_window;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostStreamState(TBrowser *self, slim_int in_state, TURLString in_url)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_STREAM_STATE;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	cmd.u.StreamState.fURL = URLString_NewUS(in_url);
	cmd.u.StreamState.fState = in_state;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
#else
	if (cmd.u.StreamState.fURL && TBrowser_CommandPost(self, &cmd))
		return slim_true;
#endif
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostContentState(TBrowser *self, TBrowserPane *in_pane, slim_int in_state, TURLString in_url)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE;
	cmd.u.ContentState.fWindow = in_pane->fBrowserWindow;
	cmd.u.ContentState.fPane = in_pane;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	cmd.u.ContentState.fURL = URLString_NewUS(in_url);
	cmd.u.ContentState.fState = in_state;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
#else
	if (cmd.u.ContentState.fURL && TBrowser_CommandPost(self, &cmd))
		return slim_true;
#endif
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostPaneState(TBrowser *self, TBrowserPane *in_pane, slim_int in_state)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_PANE_STATE;
	cmd.u.PaneState.fWindow = in_pane->fBrowserWindow;
	cmd.u.PaneState.fPane = in_pane;
	cmd.u.PaneState.fState = in_state;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostWindowState(TBrowser *self, TBrowserWindow *in_window, slim_int in_state)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE;
	cmd.u.WindowState.fWindow = in_window;
	cmd.u.WindowState.fState = in_state;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostFrameSetState(TBrowser *self, TBrowserPane *in_pane, slim_int in_state)
{
	TBrowserCommand cmd;

	if (!self->fPref.fNotifyFrameSetState)
		return slim_true;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE;
	cmd.u.FrameSetState.fWindow = in_pane->fBrowserWindow;
	cmd.u.FrameSetState.fPane = in_pane;
	cmd.u.FrameSetState.fState = in_state;
	TInvokerInfo_Duplicate(&cmd.u.FrameSetState.fInvokerInfo, &in_pane->fCurrentContentInvokerInfo);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostWindowProgressInfo(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserCommand cmd;

	if(!(self->fBrowserFlag & SLIM_BROWSER_FLAG_NOTIFY_WINDOWPROGRESSINFO))
		return slim_true;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_WINDOW_PROGRESSINFO;
	cmd.u.WindowProgressInfo.fWindow = in_window;
	cmd.u.WindowProgressInfo.fInfo = in_window->fProgressInfo;
	if (!TBrowser_CommandPost(self, &cmd)){
		TBrowserCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TBrowser_PostError(TBrowser *self, slim_int in_type, void *in_win_or_pane,
	slim_int in_code, TURLString in_url, slim_int in_param)
{
	TBrowserCommand cmd;
	TBrowserWindow *win;
	TBrowserPane *pane;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_ERROR;
	cmd.u.Error.fErrorType = in_type;
	switch (in_type){
	case SLIM_BROWSER_ERROR_TYPE_WINDOW:
		win = (TBrowserWindow *)in_win_or_pane;
		cmd.u.Error.fWindow = win;
		break;
	case SLIM_BROWSER_ERROR_TYPE_PANE:
	case SLIM_BROWSER_ERROR_TYPE_INCLUSION:
		pane = (TBrowserPane *)in_win_or_pane;
		win = pane->fBrowserWindow;
		cmd.u.Error.fWindow = win;
		cmd.u.Error.fPane = pane;
		break;
	}
	cmd.u.Error.fErrorCode = in_code;
	if (in_url){
		cmd.u.Error.fURL = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (cmd.u.Error.fURL == slim_nil)
			goto error_exit;
#endif
	}
	cmd.u.Error.fErrorParam = in_param;
	if (in_code == SLIM_BROWSER_ERROR_NOMEMORY) {
		TBrowser_CommandPostNoMemory(self, &cmd);
	} else if(in_code == SLIM_BROWSER_ERROR_NOMEMORY_IMAGE){
		TBrowser_CommandPostImageNoMemory(self, &cmd);
	}else{
		if (TBrowser_CommandPost(self, &cmd))
			return slim_true;
	}
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
error_exit:
#endif
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostInputFormatError(TBrowser *self, TBrowserPane *in_pane, TString in_format, TString in_value)
{
	TBrowserCommand cmd;
	TBrowserWindow *win;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR;
	win = in_pane->fBrowserWindow;
	cmd.u.InputFormatError.fWindow = win;
	cmd.u.InputFormatError.fPane = in_pane;
	if (in_format){
		cmd.u.InputFormatError.fFormat = String_NewTS(in_format);
		if (cmd.u.InputFormatError.fFormat == slim_nil)
			goto error_exit;
	}
	if (in_value){
		cmd.u.InputFormatError.fValue = String_NewTS(in_value);
		if (cmd.u.InputFormatError.fValue == slim_nil)
			goto error_exit;
	}
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostInputValidityError(TBrowser *self, TBrowserPane *in_pane, TString in_message)
{
	TBrowserCommand cmd;
	TBrowserWindow *win;
	
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_INPUT_VALIDITY_ERROR;
	win = in_pane->fBrowserWindow;
	cmd.u.InputValidityError.fWindow = win;
	cmd.u.InputValidityError.fPane = in_pane;

	if (in_message){
		cmd.u.InputValidityError.fMessage = String_NewTS(in_message);
		if (cmd.u.InputValidityError.fMessage == slim_nil)
			goto error_exit;
	}
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	
error_exit:
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
TBrowser_PostContentError(TBrowser *self, TBrowserPane *in_pane, slim_int in_code,
						  slim_int in_status_code, TURLString in_url, slim_int in_by, slim_bool in_inclusion, slim_bool in_next_content,TString message)
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
TBrowser_PostContentError(TBrowser *self, TBrowserPane *in_pane, slim_int in_code,
						  slim_int in_status_code, TURLString in_url, slim_int in_by, slim_bool in_inclusion, slim_bool in_next_content)
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
{
	TBrowserCommand cmd;
	TBrowserWindow *win;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR;
	cmd.u.ContentError.fErrorCode = in_code;
	if(in_code < SLIM_E_OK && in_code > SLIM_E_enum_tail){
		cmd.u.ContentError.fErrorCode = SLIM_E_GENERIC;
	}
	cmd.u.ContentError.fStatusCode = in_status_code;
	win = in_pane->fBrowserWindow;
	cmd.u.ContentError.fWindow = win;
	cmd.u.ContentError.fPane = in_pane;
	if (in_url){
		cmd.u.ContentError.fURL = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (cmd.u.ContentError.fURL == slim_nil)
			goto error_exit;
#endif
	}
	cmd.u.ContentError.fPane = in_pane;
	cmd.u.ContentError.fBy = in_by;
	cmd.u.ContentError.fInclusion = in_inclusion;
	cmd.u.ContentError.fNeedHistoryRecover = 
		(in_by & (SLIM_CONTENT_BY_HISTORYBACK|SLIM_CONTENT_BY_HISTORYFORW)) &&
		!in_inclusion && in_next_content;
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
	if(message)
		cmd.u.ContentError.fMessage =message;
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
error_exit:
#endif
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_XML
slim_bool
TBrowser_PostXMLSAXError(TBrowser *self, slim_int in_type, TSAXParseException *in_e)
{
	TBrowserCommand cmd;
	TString e_id;
	slim_int e_type;
	slim_bool ok;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR;
	cmd.fSubType = in_type;
	e_id = TSAXParseException_GetExceptionID(in_e);
	e_type = TSAXParseException_GetExceptionType(in_e);
	ok = TSAXParseException_Initialize(&cmd.u.XMLSAXError.fException, TString_Lock(e_id), TString_Length(e_id), e_type, TSAXParseException_GetLocator(in_e));
	TString_Unlock(e_id);

	if (!ok)
		return slim_false;
	if (!TBrowser_CommandPost(self, &cmd)) {
		TBrowserCommand_Finalize(&cmd);
		return slim_false;
	}
	return slim_true;
}
#endif

slim_bool
TBrowser_PostViewerWindowSetLocation(TBrowser *self, slim_int in_subtype, TBrowserCommand_ViewerWindowSetLocation *in_cmd)
{
	TBrowserCommand cmd;
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION;
	cmd.fSubType = in_subtype;
	cmd.u.ViewerWinSetLocation = *in_cmd;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

slim_bool
TBrowser_PostViewerWindowRequestInclusion(TBrowser *self, slim_int in_inclusion_type, TBrowserPane *in_pane, TURLString in_url)
{
	TBrowserCommand cmd;
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION;
	cmd.fSubType = in_inclusion_type;
	cmd.u.ViewerWinRequestInclusion.fPane = in_pane;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	cmd.u.ViewerWinRequestInclusion.fURL = URLString_NewUS(in_url);
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
slim_bool
TBrowser_PostBrowsingMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TBrowserCommand cmd;
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE;
	cmd.u.BrowsingMode.fWindow = in_window;
	cmd.u.BrowsingMode.fBrowsingMode = in_mode;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}
#endif

slim_bool
TBrowser_PostOEMCommand(TBrowser *self, slim_int in_type, slim_int in_subtype,
	BrowserCommand_AbortProc in_abort_proc,
	BrowserCommand_OEM_ReplyProc in_reply_proc,
	BrowserCommand_OEM_TidyProc in_tidy_proc,
	BrowserCommand_OEM_IsMatchedProc in_ismatched_proc,
	void *in_cmd, slim_int in_size)
{
	void *p;
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = in_type;
	cmd.fSubType = in_subtype;
	cmd.fFlag |= SLIM_BRCMD_FLAG_OEMCMD;
	cmd.fAbortProc = in_abort_proc;
	p = slim_memory_alloc(in_size);
	if (p == slim_nil)
		return slim_false;
	slim_memcpy(p, in_cmd, in_size);
	cmd.u.OEM.fCommand = p;
	cmd.u.OEM.fReplyProc = in_reply_proc;
	cmd.u.OEM.fTidyProc = in_tidy_proc;
	cmd.u.OEM.fIsMatchedProc = in_ismatched_proc;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	cmd.u.OEM.fTidyProc = slim_nil;	/* avoid freeing the original data */
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

SLIM_API slim_bool
TBrowser_PostUserCommand(TBrowser *self, slim_int in_type, slim_int in_subtype,
	BrowserCommand_AbortProc in_abort_proc,
	BrowserCommand_User_ReplyProc in_reply_proc,
	BrowserCommand_User_TidyProc in_tidy_proc,
	BrowserCommand_User_IsMatchedProc in_ismatched_proc,
	slim_opaque in_userdata )
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = in_type;
	cmd.fSubType = in_subtype;
	cmd.fFlag |= SLIM_BRCMD_FLAG_USRCMD;
	cmd.fAbortProc = in_abort_proc;
	cmd.u.User.fReplyProc = in_reply_proc;
	cmd.u.User.fTidyProc = in_tidy_proc;
	cmd.u.User.fIsMatchedProc = in_ismatched_proc;
	cmd.u.User.fUserData = in_userdata;
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	/* no need to finalize */
	return slim_false;
}


SLIM_API slim_bool
TBrowser_ReplyToCommand(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	slim_bool ok;

	if(TBrowserCommand_IsZapped(in_cmd)){
		TBrowserCommand_Finalize(in_cmd);
		return slim_true;
	}

	ok = slim_true;
	switch (in_cmd->fCommandID){
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		ok = TBrowser_ReplyToSetLocation(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		ok = TBrowser_ReplyToRequestInclusion(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		ok = TBrowser_ReplyToHistoryBackForw(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG:
		ok = TBrowser_ReplyToCookieDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		ok = TBrowser_ReplyToConnectDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		ok = TBrowser_ReplyToRedirectDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_POST_DIALOG:
		ok = TBrowser_ReplyToPostDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		ok = TBrowser_ReplyToAuthDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
		ok = TBrowser_ReplyToServerCertConfirmDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG:
		ok = TBrowser_ReplyToClientCertSelectDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		ok = TBrowser_ReplyToStartScript(self, in_cmd, in_reply);
		break;
#ifdef SLIM_CONFIG_DOM
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		ok = TBrowser_ReplyToJSAlertDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		ok = TBrowser_ReplyToJSConfirmDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		ok = TBrowser_ReplyToJSPromptDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
		ok = TBrowser_ReplyToJSHttpRequest(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
		ok = TBrowser_ReplyToJSTimeoutDialog(self, in_cmd, in_reply);
		break;
#endif
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	case SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG:
		ok = TBrowser_ReplyToWMLSAlertDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
		ok = TBrowser_ReplyToWMLSConfirmDialog(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
		ok = TBrowser_ReplyToWMLSPromptDialog(self, in_cmd, in_reply);
		break;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		ok = TBrowser_ReplyToOpenWindow(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		ok = TBrowser_ReplyToCloseWindow(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		ok = TBrowser_ReplyToStartPlugin(self, in_cmd, in_reply);
		break;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	case SLIM_BRCOMMAND_QUERY_DETECT_VIRUS:
		ok = TBrowser_ReplyToDetectVirus(self, in_cmd, in_reply);
		break;
#endif
	case SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE:
		ok = TBrowser_ReplyToRequestRenovate(self, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL:
	case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
	case SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW:
	case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
	case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
	case SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE:
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
	case SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR:
	case SLIM_BRCOMMAND_NOTIFY_WML_ERROR:
	case SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR:
	case SLIM_BRCOMMAND_NOTIFY_INPUT_VALIDITY_ERROR:
	case SLIM_BRCOMMAND_NOTIFY_ERROR:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE:
#endif
		break;
	default:
		if (TBrowserCommand_IsUserCommand(in_cmd)){
			if (in_cmd->u.User.fReplyProc)
				ok = (*in_cmd->u.User.fReplyProc)(self, in_cmd, in_reply);
		}else if (TBrowserCommand_IsOEMCommand(in_cmd)){
			if (in_cmd->u.OEM.fReplyProc)
				ok = (*in_cmd->u.OEM.fReplyProc)(self, in_cmd, in_reply);
		}
		break;
	}

	TBrowserCommand_Finalize(in_cmd);
	TBrowser_WakeUpApplication(self);
	return ok;
}

/* Zap */

void
TBrowser_ZapPaneRelatedCommands(TBrowser *self, TBrowserPane *in_pane, slim_int in_reason)
{
	TBRCmdMatchParam param;

	param.fType = SLIM_BRCMD_MATCH_ZAP_PANE;
	param.u.ZapPane.fPane = in_pane;
	param.u.ZapPane.fReason = in_reason;
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapJSRelatedCommands(TBrowser *self, TBrowserPane *in_pane)
{
	TBRCmdMatchParam param;

	TBRCmdMatchParam_InitJS(&param, in_pane);
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapWindowRelatedCommands(TBrowser *self, TBrowserWindow *in_win)
{
	TBRCmdMatchParam param;

	param.fType = SLIM_BRCMD_MATCH_ZAP_WINDOW;
	param.u.Window = in_win;
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapHTTPChannelRelatedCommands(TBrowser *self, THTTPChannel in_channel)
{
	TBRCmdMatchParam param;

	TBRCmdMatchParam_InitHTTPChannel(&param, in_channel);
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapSSLRelatedCommands(TBrowser *self, TSSL in_ssl)
{
	TBRCmdMatchParam param;

	TBRCmdMatchParam_InitSSL(&param, in_ssl);
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapHistoryEntryRelatedCommands(TBrowser *self, TBrowserWindow *in_win,
										TBrowserPane *in_pane, slim_pix in_entry_pix)
{
	TBRCmdMatchParam param;

	if (in_entry_pix == slim_pix_nil)
		return;
	param.fType = SLIM_BRCMD_MATCH_ZAP_HISTORYENTRY;
	param.u.HistoryEntry.fWindow = in_win;
	param.u.HistoryEntry.fPane = in_pane;
	param.u.HistoryEntry.fEntryPix = in_entry_pix;
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapHelperStreamRelatedCommands(TBrowser *self, slim_pix in_stream_pix)
{
	TBRCmdMatchParam param;

	param.fType = SLIM_BRCMD_MATCH_ZAP_HELPERSTREAM;
	param.u.HelperStreamPix = in_stream_pix;
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapInclusionRelatedCommands(TBrowser *self, TBrowserPane *in_pane, slim_pix in_incl_pix)
{
	TBRCmdMatchParam param;

	SLIM_ASSERT(in_pane != slim_nil);
	SLIM_ASSERT(in_incl_pix != slim_pix_nil);

	param.fType = SLIM_BRCMD_MATCH_ZAP_INCLUSION;
	param.u.ZapInclusion.fPane = in_pane;
	param.u.ZapInclusion.fInclusionPix = in_incl_pix;
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, &param);
	TBrowser_ZapUserBrowserCommand(self, &param);
}

void
TBrowser_ZapCommandsByParam(TBrowser *self, TBRCmdMatchParam *in_param)
{
	TBrowserCommandQueue_ZapXRelatedCommands(&self->fCommandQueue, in_param);
	TBrowser_ZapUserBrowserCommand(self, in_param);
}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
/* Virus Check */

static slim_bool
TBrowser_Command_CheckVirus(TBrowser *self, TBrowserCommand *in_cmd)
{
	slim_int err, charset = SLIM_CHARSET_ISO_8859_1;
	TURLString url;
	slim_bool *result;
	TVirusCheckLog **plog;

	switch(in_cmd->fCommandID){
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		result = &in_cmd->u.SetLocation.fIsVirusURL;
		plog = &in_cmd->u.SetLocation.fLog;
		url = TContentRequest_URL(&in_cmd->u.SetLocation.fContentRequest);
		if(in_cmd->u.SetLocation.fSrcPane){
			charset = TBrowserPane_CurrentCharSet(in_cmd->u.SetLocation.fSrcPane);
		}
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		result = &in_cmd->u.RedirectDialog.fIsVirusURL;
		plog = &in_cmd->u.RedirectDialog.fLog;
		url = in_cmd->u.RedirectDialog.fNewURL;
		break;
	default:
		return slim_true;
	}

	err = TBrowser_CheckURLVirus(self, TURLString_Lock(url), TURLString_Length(url), charset, plog);
	TURLString_Unlock(url);
	if(err > 0){
		*result = slim_true;
	}else if(err != SLIM_E_OK){
		return slim_false;
	}

	return slim_true;
}

slim_bool
TBrowserCommand_IsRequestedURLVirus(TBrowserCommand *in_cmd)
{
	slim_bool is_virus;
	switch(in_cmd->fCommandID){
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		is_virus = in_cmd->u.SetLocation.fIsVirusURL;
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		is_virus = in_cmd->u.RedirectDialog.fIsVirusURL;
		break;
	default:
		is_virus = slim_false;
	}
	return is_virus;
}

TVirusCheckLog *
TBrowserCommand_RobVirusCheckLog(TBrowserCommand *in_cmd)
{
	TVirusCheckLog *log;
	switch(in_cmd->fCommandID){
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		log = in_cmd->u.SetLocation.fLog;
		in_cmd->u.SetLocation.fLog = slim_nil;
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		log = in_cmd->u.RedirectDialog.fLog;
		in_cmd->u.RedirectDialog.fLog = slim_nil;
		break;
	case SLIM_BRCOMMAND_NOTIFY_VIRUSCHECKLOG:
		log = in_cmd->u.VirusCheckLog.fLog;
		in_cmd->u.VirusCheckLog.fLog = slim_nil;
		break;
	default:
		log = slim_nil;
	}

	return log;
}

slim_bool
TBrowser_PostDetectVirus(TBrowser *self, slim_int in_type, TBrowserPane *in_pane, TContent in_content, TURLString in_url, slim_int in_level)
{
	TBrowserCommand cmd;
	
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_QUERY_DETECT_VIRUS;
	cmd.fSubType = in_type;
	cmd.u.DetectVirus.fPane = in_pane;
	cmd.u.DetectVirus.fContent = in_content;
	cmd.u.DetectVirus.fURL = slim_nil;
	if(in_url)
		cmd.u.DetectVirus.fURL = URLString_NewUS(in_url);
	cmd.u.DetectVirus.fLevel = in_level;

	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static slim_bool
TBrowser_ReplyToDetectVirus(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TPageDepot *depot;
	TNetDoc *netdoc;

	depot = TBrowserPane_PageDepot(in_cmd->u.DetectVirus.fPane);
	netdoc = TBrowserPane_NetDoc(in_cmd->u.DetectVirus.fPane);
	switch(in_cmd->fSubType){
	case SLIM_BRCMD_SUBTYPE_INCLUSION_URL:
		TPageDepot_IgnoreVirus(depot, in_cmd->u.DetectVirus.fURL, in_reply->uDetectVirus.fMethod);
		depot->fVirusFlag &= ~SLIM_DEPOT_POSTED_DETECTVIRUS;
		break;
	case SLIM_BRCMD_SUBTYPE_ROOT_CONTENT:
		TNetDoc_IgnoreVirus(netdoc, in_reply->uDetectVirus.fMethod);
		netdoc->fVirusFlag &= ~SLIM_NETDOC_POSTED_DETECTVIRUS;
		break;
	}
	return slim_true;
}

static void
TBrowserCommand_DetectVirus_Tidy(TBrowserCommand *in_cmd)
{
	if(in_cmd->u.DetectVirus.fURL){
		TURLString_Delete(in_cmd->u.DetectVirus.fURL);
		in_cmd->u.DetectVirus.fURL = slim_nil;
	}
}

slim_bool
TBrowser_PostVirusCheckLog(TBrowser *self, slim_int in_type, TBrowserPane *in_pane, TContent in_cont, TVirusCheckLog *in_log)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_VIRUSCHECKLOG;
	cmd.fSubType = in_type;
	cmd.u.VirusCheckLog.fPane = in_pane;
	cmd.u.VirusCheckLog.fContent = in_cont;
	cmd.u.VirusCheckLog.fLog = in_log;

	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
	
}

static void
TBrowserCommand_VirusCheckLog_Tidy(TBrowserCommand *in_cmd)
{
	if(in_cmd->u.VirusCheckLog.fLog){
		TVirusCheckLog_Delete(in_cmd->u.VirusCheckLog.fLog);
		in_cmd->u.VirusCheckLog.fLog = slim_nil;
	}
}

slim_bool
TBrowser_PostVirusCheckError(TBrowser *self, slim_int in_type, TBrowserPane *in_pane, TContent in_cont, TURLString in_url, slim_int in_error)
{
	TBrowserCommand cmd;

	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_VIRUSCHKERROR;
	cmd.fSubType = in_type;
	
	cmd.u.VirusCheckError.fError = in_error;
	cmd.u.VirusCheckError.fPane = in_pane;
	cmd.u.VirusCheckError.fContent = in_cont;
	cmd.u.VirusCheckError.fURL = slim_nil;
	if(in_url)
		cmd.u.VirusCheckError.fURL = URLString_NewUS(in_url);
	
	if (TBrowser_CommandPost(self, &cmd))
		return slim_true;
	TBrowserCommand_Finalize(&cmd);
	return slim_false;
}

static void
TBrowserCommand_VirusCheckError_Tidy(TBrowserCommand *in_cmd)
{
	if(in_cmd->u.VirusCheckError.fURL){
		TURLString_Delete(in_cmd->u.VirusCheckError.fURL);
		in_cmd->u.VirusCheckError.fURL = slim_nil;
	}
}
#endif

/*
 * CommandQueue
 */

/* holder */
static void
TBRFetchedCommandHolder_Initialize(TBRFetchedCommandHolder *self)
{
	self->fNext = slim_nil;
	TBrowserCommand_Initialize(&self->fCommand);
}

static void
TBRFetchedCommandHolder_Finalize(TBRFetchedCommandHolder *self)
{
	TBrowserCommand_Abort(&self->fCommand);
	TBrowserCommand_Finalize(&self->fCommand);
}

#define BRFetchedCommandHolder_New0(size) (slim_memory_alloc((size)))
#define TBRFetchedCommandHolder_Delete0(self) (slim_memory_free((self)))

static TBRFetchedCommandHolder *
BRFetchedCommandHolder_New(void)
{
	TBRFetchedCommandHolder *self;

	self = BRFetchedCommandHolder_New0(sizeof(*self));
	if(!self)
		return slim_nil;
	TBRFetchedCommandHolder_Initialize(self);
	return self;
}

static void
TBRFetchedCommandHolder_Delete(TBRFetchedCommandHolder *self)
{
	TBRFetchedCommandHolder_Finalize(self);
	TBRFetchedCommandHolder_Delete0(self);
}

/* holder list */
static slim_bool
TBRFetchedCommandList_IsFixedHolder(TBRFetchedCommandList *self, TBRFetchedCommandHolder *in_holder)
{
	slim_int diff;
	diff = in_holder - self->fFixedHolder;
	return (diff >= 0 && diff < SLIM_BRCMDLIST_FIXED_HOLDERS);
}

enum {
	SLIM_BRCMDLIST_FOREACH_FIND_CMD,
	SLIM_BRCMDLIST_FOREACH_FIND_FREE,
	SLIM_BRCMDLIST_FOREACH_ZAP,
	SLIM_BRCMDLIST_FOREACH_DEL_ALL,
	SLIM_BRCMDLIST_FOREACHs
};

static TBRFetchedCommandHolder *
TBRFetchedCommandList_Foreach(TBRFetchedCommandList *self, slim_int in_type, slim_opaque in_arg, TBRFetchedCommandHolder **out_prev)
{
	TBRFetchedCommandHolder *next, *cur, *prev;
	slim_bool found;

	if(!self->fFirst)
		return slim_nil;

	prev = slim_nil;
	cur = self->fFirst;
	found = slim_false;
	while(cur){
		next = cur->fNext;
		switch(in_type){
		case SLIM_BRCMDLIST_FOREACH_FIND_CMD:
			found = (&cur->fCommand == (TBrowserCommand *)in_arg);
			break;
		case SLIM_BRCMDLIST_FOREACH_FIND_FREE:
			found = TBrowserCommand_IsTidied(&cur->fCommand);
			break;
		case SLIM_BRCMDLIST_FOREACH_ZAP:
			if(TBrowserCommand_IsMatched(&cur->fCommand, (TBRCmdMatchParam *)in_arg)){
				TBrowserCommand_Abort(&cur->fCommand);
				TBrowserCommand_SetZapped(&cur->fCommand);
			}
			break;
		case SLIM_BRCMDLIST_FOREACH_DEL_ALL:
			if(TBRFetchedCommandList_IsFixedHolder(self, cur))
				TBRFetchedCommandHolder_Finalize(cur);
			else
				TBRFetchedCommandHolder_Delete(cur);
			break;
		}
		if(found)
			break;
		prev = cur;
		cur = next;
	}
	if(out_prev)
		*out_prev = prev;
	return cur;
}

#define TBRFetchedCommandList_AppendFirst(self,hold) TBRFetchedCommandList_AppendX((self),(hold),slim_true)
#define TBRFetchedCommandList_AppendLast(self,hold) TBRFetchedCommandList_AppendX((self),(hold),slim_false)
static void
TBRFetchedCommandList_AppendX(TBRFetchedCommandList *self, TBRFetchedCommandHolder *in_holder, slim_bool in_first)
{
	SLIM_ASSERT(in_holder->fNext == slim_nil);
	if(in_first){
		in_holder->fNext = self->fFirst;
		self->fFirst = in_holder;
		if(!self->fLast)
			self->fLast = self->fFirst;
	}else{
		if(self->fLast)
			self->fLast->fNext = in_holder;
		self->fLast = in_holder;
		if(!self->fFirst)
			self->fFirst = self->fLast;
	}
}

static void
TBRFetchedCommandList_Unchain(TBRFetchedCommandList *self, TBRFetchedCommandHolder *in_holder, TBRFetchedCommandHolder *in_prev)
{
	if(in_prev){
		in_prev->fNext = in_holder->fNext;
	}else{
		self->fFirst = in_holder->fNext;
	}
	if(self->fLast == in_holder)
		self->fLast = in_prev;

	in_holder->fNext = slim_nil;
}

static TBRFetchedCommandHolder *
TBRFetchedCommandList_FindOrNewFreeHolder(TBRFetchedCommandList *self)
{
	TBRFetchedCommandHolder *holder, *prev;
	holder = TBRFetchedCommandList_Foreach(self, SLIM_BRCMDLIST_FOREACH_FIND_FREE, slim_nil, &prev);
	if(holder){
		TBRFetchedCommandList_Unchain(self, holder, prev);
	}else{
		holder = BRFetchedCommandHolder_New();
		if(!holder)
			return slim_nil;
	}
	TBRFetchedCommandList_AppendFirst(self, holder);
	
	return holder;
}

static void
TBRFetchedCommandList_Initialize(TBRFetchedCommandList *self)
{
	slim_int i;
	self->fFirst = self->fLast = slim_nil;
	for(i=0; i < SLIM_BRCMDLIST_FIXED_HOLDERS; i++){
		TBRFetchedCommandHolder_Initialize(&self->fFixedHolder[i]);
		TBRFetchedCommandList_AppendLast(self, &self->fFixedHolder[i]);
	}
}

static void
TBRFetchedCommandList_Finalize(TBRFetchedCommandList *self)
{
	TBRFetchedCommandList_Foreach(self, SLIM_BRCMDLIST_FOREACH_DEL_ALL, slim_nil, slim_nil);
	self->fFirst = self->fLast = slim_nil;
}

/* queue */

enum {
	SLIM_CMDQUEUE_ROOT_QUEUE,
	SLIM_CMDQUEUE_ROOT_PENDING,
	SLIM_CMDQUEUE_ROOT_FREE,
	SLIM_CMDQUEUE_ROOTs
};

#define TBrowserCommandQueue_IncrLength(self) TBrowserCommandQueue_IncrDecrLength((self),1,SLIM_CMDQUEUE_ROOT_QUEUE)
#define TBrowserCommandQueue_DecrLength(self) TBrowserCommandQueue_IncrDecrLength((self),-1,SLIM_CMDQUEUE_ROOT_QUEUE)
#define TBrowserCommandQueue_IncrPendingLength(self) TBrowserCommandQueue_IncrDecrLength((self),1,SLIM_CMDQUEUE_ROOT_PENDING)
#define TBrowserCommandQueue_DecrPendingLength(self) TBrowserCommandQueue_IncrDecrLength((self),-1,SLIM_CMDQUEUE_ROOT_PENDING)
#define TBrowserCommandQueue_IncrFreeLength(self) TBrowserCommandQueue_IncrDecrLength((self),1,SLIM_CMDQUEUE_ROOT_FREE)
#define TBrowserCommandQueue_DecrFreeLength(self) TBrowserCommandQueue_IncrDecrLength((self),-1,SLIM_CMDQUEUE_ROOT_FREE)

static void
TBrowserCommandQueue_IncrDecrLength(TBrowserCommandQueue *self, slim_int in_n, slim_int in_which)
{
	slim_pix root;
	slim_int *plen;
	switch(in_which){
	case SLIM_CMDQUEUE_ROOT_QUEUE:
		root = self->fQueueRoot;
		break;
	case SLIM_CMDQUEUE_ROOT_PENDING:
		root = self->fPendingRoot;
		break;
	case SLIM_CMDQUEUE_ROOT_FREE:
		root = self->fFreeRoot;
		break;
	default:
		root = slim_pix_nil;
		SLIM_ASSERT(slim_false);
		break;
	}

	plen = TDataArena_LocateItem(self->fArena, root);
	(*plen) += in_n;
	SLIM_ASSERT((*plen) >= 0);
	TDataArena_UnlocateItem(self->fArena, root);
}

#define TBrowserCommandQueue_RemoveCommand(self, pix) TBrowserCommandQueue_RemoveCommandX((self),(pix),SLIM_CMDQUEUE_ROOT_QUEUE)
#define TBrowserCommandQueue_RemovePendingCommand(self, pix) TBrowserCommandQueue_RemoveCommandX((self),(pix),SLIM_CMDQUEUE_ROOT_PENDING)
#define TBrowserCommandQueue_RemoveFreeCommand(self, pix) TBrowserCommandQueue_RemoveCommandX((self),(pix),SLIM_CMDQUEUE_ROOT_FREE)

static void
TBrowserCommandQueue_RemoveCommandX(TBrowserCommandQueue *self, slim_pix in_pix, slim_int in_which)
{
	slim_bool reuse;
	slim_int i;
	TBrowserCommand *cmd;

	switch(in_which){
	case SLIM_CMDQUEUE_ROOT_QUEUE:
		reuse = slim_true;
		break;
	case SLIM_CMDQUEUE_ROOT_PENDING:
		reuse = slim_true;
		break;
	case SLIM_CMDQUEUE_ROOT_FREE:
		reuse = slim_false;
		break;
	default:
		reuse = slim_false;
		SLIM_ASSERT(slim_false);
		break;
	}

	if(reuse){
		cmd = TDataArena_LocateItem(self->fArena, in_pix);
		TBrowserCommand_Initialize(cmd);
		TDataArena_UnlocateItem(self->fArena, in_pix);

		for(i=0; i < SLIM_CMDQUEUE_RESERVEs; i++){
			if(!self->fReservedPix[i]){
				TDataArena_UnchainItem(self->fArena, in_pix);
				self->fReservedPix[i] = in_pix;
				reuse = slim_false;
				break;
			}
		}
		if(reuse){
			TDataArena_ChainChildLast(self->fArena, self->fFreeRoot, in_pix);
			TBrowserCommandQueue_IncrDecrLength(self, 1, SLIM_CMDQUEUE_ROOT_FREE);
		}
	}else{
		TDataArena_RemoveItem(self->fArena, in_pix);
	}
	TBrowserCommandQueue_IncrDecrLength(self, -1, in_which);
}

#define TBrowserCommandQueue_NewCommand(self) TBrowserCommandQueue_NewCommandX((self), slim_false)
#define TBrowserCommandQueue_NewCmdWithoutAlloc(self) TBrowserCommandQueue_NewCommandX((self), slim_true)

static slim_pix
TBrowserCommandQueue_NewCommandX(TBrowserCommandQueue *self, slim_int in_flag)
{
	slim_pix pix = slim_pix_nil;
	slim_int reserved_i;
	TBrowserCommand *cmd;

	if(in_flag & SLIM_CMDQUEUE_APPEND_MASK_NOMEM){
		if(in_flag & SLIM_CMDQUEUE_APPEND_NOMEM){
			reserved_i = SLIM_CMDQUEUE_RESERVE_NOMEM;
		}else if(in_flag & SLIM_CMDQUEUE_APPEND_IMG_NOMEM){
			reserved_i = SLIM_CMDQUEUE_RESERVE_IMG_NOMEM;
		}else{
			reserved_i = -1;
		}
		if(reserved_i >= 0){
			pix = self->fReservedPix[reserved_i];
			self->fReservedPix[reserved_i] = slim_pix_nil;
		}
		return pix;
	}

	pix = TDataArena_FirstChild(self->fArena, self->fFreeRoot);
	if(pix){
		TDataArena_UnchainItem(self->fArena, pix);
		TBrowserCommandQueue_IncrDecrLength(self, -1, SLIM_CMDQUEUE_ROOT_FREE);
	}else{
		pix = TDataArena_NewItem(self->fArena, sizeof(TBrowserCommand));
		if(pix){
			cmd = TDataArena_LocateItem(self->fArena, pix);
			TBrowserCommand_Initialize(cmd);
			TDataArena_UnlocateItem(self->fArena, pix);
		}
	}
	return pix;
}

enum {
	SLIM_CMDQUEUE_FOREACH_FIND,
	SLIM_CMDQUEUE_FOREACH_ZAP,
	SLIM_CMDQUEUE_FOREACH_DEL_ZAPPED,
	SLIM_CMDQUEUE_FOREACH_FINALIZE,
	SLIM_CMDQUEUE_FOREACH_NTH,
	SLIM_CMDQUEUE_FOREACHs
};

static slim_pix
TBrowserCommandQueue_ForeachRemove(TBrowserCommandQueue *self, slim_int in_type, slim_opaque in_arg, slim_int in_which)
{
	slim_pix cur, next, remove, root;
	TBrowserCommand *cmd;

	switch(in_which){
	case SLIM_CMDQUEUE_ROOT_QUEUE:
		root = self->fQueueRoot;
		break;
	case SLIM_CMDQUEUE_ROOT_PENDING:
		root = self->fPendingRoot;
		break;
	case SLIM_CMDQUEUE_ROOT_FREE:
		root = self->fFreeRoot;
		break;
	default:
		root = slim_pix_nil;
		SLIM_ASSERT(slim_false);
		break;
	}

	cur = TDataArena_FirstChild(self->fArena, root);
	while(cur){
		remove = slim_pix_nil;
		next = TDataArena_NextItem(self->fArena, cur);
		cmd = TDataArena_LockItem(self->fArena, cur);
		switch(in_type){
		case SLIM_CMDQUEUE_FOREACH_DEL_ZAPPED:
			if(!TBrowserCommand_IsZapped(cmd))
				break;
			/* fall through */
		case SLIM_CMDQUEUE_FOREACH_FINALIZE:
			remove = cur;
			TBrowserCommand_Abort(cmd);
			TBrowserCommand_Finalize(cmd);
			break;
		}
		TDataArena_UnlockItem(self->fArena, cur);
		if(remove){
			TBrowserCommandQueue_RemoveCommandX(self, remove, in_which);
		}
		cur = next;
	}
	return slim_pix_nil;
}

#define TBrowserCommandQueue_Foreach(self,type,arg) TBrowserCommandQueue_XForeach((self),(type),(arg),SLIM_CMDQUEUE_ROOT_QUEUE)
#define TBrowserCommandQueue_PendingForeach(self,type,arg) TBrowserCommandQueue_XForeach((self),(type),(arg),SLIM_CMDQUEUE_ROOT_PENDING)
#define TBrowserCommandQueue_FreeForeach(self,type,arg) TBrowserCommandQueue_XForeach((self),(type),(arg),SLIM_CMDQUEUE_ROOT_FREE)

static slim_pix
TBrowserCommandQueue_XForeach(TBrowserCommandQueue *self, slim_int in_type, slim_opaque in_arg, slim_int in_which)
{
	slim_pix found, root;
	slim_int nth;
	slim_bool zapped;
	TDataArenaVisit visit;
	TBrowserCommand *cmd;

	switch(in_type){
	case SLIM_CMDQUEUE_FOREACH_DEL_ZAPPED:
	case SLIM_CMDQUEUE_FOREACH_FINALIZE:
		return TBrowserCommandQueue_ForeachRemove(self, in_type, in_arg, in_which);
	}

	switch(in_which){
	case SLIM_CMDQUEUE_ROOT_QUEUE:
		root = self->fQueueRoot;
		break;
	case SLIM_CMDQUEUE_ROOT_PENDING:
		root = self->fPendingRoot;
		break;
	case SLIM_CMDQUEUE_ROOT_FREE:
		root = self->fFreeRoot;
		break;
	default:
		root = slim_pix_nil;
		SLIM_ASSERT(slim_false);
		break;
	}

	nth = 0;
	found = slim_pix_nil;
	zapped = slim_false;
	TDataArena_BeginVisit(self->fArena, root, &visit);
	cmd = TDataArena_VisitFirstChild(self->fArena, &visit);
	while(cmd){
		switch(in_type){
		case SLIM_CMDQUEUE_FOREACH_FIND:
			if(TBrowserCommand_IsMatched(cmd, (TBRCmdMatchParam *)in_arg))
				found = visit.fIndex;
			break;
		case SLIM_CMDQUEUE_FOREACH_ZAP:
			if(!TBrowserCommand_IsMatched(cmd, (TBRCmdMatchParam *)in_arg))
				break;
			TBrowserCommand_Abort(cmd);
			TBrowserCommand_SetZapped(cmd);
			zapped = slim_true;
			break;
		case SLIM_CMDQUEUE_FOREACH_NTH:
			if(nth == (slim_int)in_arg)
				found = visit.fIndex;
			break;
		}
		if(found)
			break;
		cmd = TDataArena_VisitNext(self->fArena, &visit);
		nth++;
	}
	TDataArena_EndVisit(self->fArena, &visit);

	if(zapped){
		return TBrowserCommandQueue_ForeachRemove(self, SLIM_CMDQUEUE_FOREACH_DEL_ZAPPED, slim_nil, in_which);
	}

	return found;
}

static void
TBrowserCommandQueue_ZapXRelatedCommands(TBrowserCommandQueue *self, TBRCmdMatchParam *in_param)
{
	if(TBrowserCommandQueue_IsLocked(self))
		self->fFlag |= SLIM_CMDQUEUE_FLAG_HAS_ZAPPED;

	TBrowserCommandQueue_Foreach(self, SLIM_CMDQUEUE_FOREACH_ZAP, (slim_opaque)in_param);
	TBRFetchedCommandList_Foreach(&self->fHolderList, SLIM_BRCMDLIST_FOREACH_ZAP, (slim_opaque)in_param, slim_nil);
}

static void
TBrowser_ZapUserBrowserCommand(TBrowser *self, TBRCmdMatchParam *in_param)
{
	if (self->fZapBrowserCommandHandler) {
		(*self->fZapBrowserCommandHandler)(self->fZapBrowserCommandHandlerUserData, in_param);
	}
}

slim_int
TBrowserCommandQueue_Length(TBrowserCommandQueue *self)
{
	slim_int length;
	TDataArena_GetItem(self->fArena, self->fQueueRoot, &length, sizeof(slim_int));
	return length;
}

slim_pix
TBrowserCommandQueue_Nth(TBrowserCommandQueue *self, slim_int in_n)
{
	slim_pix pix;
	if(in_n < 2){
		pix = TDataArena_FirstChild(self->fArena, self->fQueueRoot);
		if(in_n == 0) return pix;
		pix = TDataArena_NextItem(self->fArena, pix);
		return pix;
	}
	return TBrowserCommandQueue_Foreach(self, SLIM_CMDQUEUE_FOREACH_NTH, (slim_opaque)in_n);
}

TBrowserCommand *
TBrowserCommandQueue_Lock(TBrowserCommandQueue *self, slim_pix in_pix)
{
	TBrowserCommand *cmd;
	cmd = TDataArena_LockItem(self->fArena, in_pix);
	self->fLockCount++;
	return cmd;
}

void
TBrowserCommandQueue_Unlock(TBrowserCommandQueue *self, slim_pix in_pix)
{
	TDataArena_UnlockItem(self->fArena, in_pix);
	self->fLockCount--;
	SLIM_ASSERT(self->fLockCount >= 0);
	if(self->fLockCount > 0)
		return;

	if(self->fFlag & SLIM_CMDQUEUE_FLAG_HAS_ZAPPED){
		TBrowserCommandQueue_Foreach(self, SLIM_CMDQUEUE_FOREACH_DEL_ZAPPED, slim_nil);
		self->fFlag &= ~SLIM_CMDQUEUE_FLAG_HAS_ZAPPED;
	}
	if(self->fFlag & SLIM_CMDQUEUE_FLAG_HAS_POSTED){
		slim_pix cur, next;
		slim_int length = 0;
		cur = TDataArena_FirstChild(self->fArena, self->fPendingRoot);
		while(cur){
			next = TDataArena_NextItem(self->fArena, cur);
			TDataArena_ChainChildFirst(self->fArena, self->fQueueRoot, cur);
			length++;
			cur = next;
		}
		TBrowserCommandQueue_IncrDecrLength(self, length, slim_false);
		TBrowserCommandQueue_IncrDecrLength(self, -length, slim_true);

		self->fFlag &= ~SLIM_CMDQUEUE_FLAG_HAS_POSTED;
	}
}

TBrowserCommand *
TBrowserCommandQueue_Fetch(TBrowserCommandQueue *self, slim_pix in_pix)
{
	TBRFetchedCommandHolder *holder;
	if(TBrowserCommandQueue_IsLocked(self))
		return slim_nil;
	holder = TBRFetchedCommandList_FindOrNewFreeHolder(&self->fHolderList);
	if(!holder)
		return slim_nil;
	TDataArena_GetItem(self->fArena, in_pix, &holder->fCommand, sizeof(holder->fCommand));
	TBrowserCommandQueue_RemoveWithoutTidy(self, in_pix);
	return &holder->fCommand;
}

slim_pix
TBrowserCommandQueue_Remand(TBrowserCommandQueue *self, TBrowserCommand *in_cmd)
{
	slim_pix pix;
	TBRFetchedCommandHolder *holder, *prev;

	pix = TBrowserCommandQueue_Unshift(self, in_cmd);
	if(!pix)
		return slim_pix_nil;

	holder = TBRFetchedCommandList_Foreach(&self->fHolderList, SLIM_BRCMDLIST_FOREACH_FIND_CMD, (slim_opaque)in_cmd, &prev);
	if(holder){
		TBRFetchedCommandList_Unchain(&self->fHolderList, holder, prev);
		/* do not finalize */
		TBRFetchedCommandHolder_Initialize(holder);
		TBRFetchedCommandList_AppendLast(&self->fHolderList, holder);
	}
	return pix;
}

slim_pix
TBrowserCommandQueue_AppendX(TBrowserCommandQueue *self, TBrowserCommand *in_cmd, slim_int in_flag)
{
	slim_int root_type;
	slim_pix pix;
	TBrowserCommand *cmd;

	if(TBrowserCommand_IsTidied(in_cmd) || TBrowserCommand_IsZapped(in_cmd))
		return slim_pix_nil;

	pix = TBrowserCommandQueue_NewCommandX(self, in_flag);
	if(!pix)
		return slim_pix_nil;

	cmd = TDataArena_LocateItem(self->fArena, pix);
	*cmd = *in_cmd;
	TDataArena_UnlocateItem(self->fArena, pix);
	
	root_type = SLIM_CMDQUEUE_ROOT_QUEUE;
	if(in_flag & SLIM_CMDQUEUE_APPEND_FIRST){
		if(TBrowserCommandQueue_IsLocked(self)){
			/* chain under the pending root */
			TDataArena_ChainChildLast(self->fArena, self->fPendingRoot, pix);
			root_type = SLIM_CMDQUEUE_ROOT_PENDING;
			self->fFlag |= SLIM_CMDQUEUE_FLAG_HAS_POSTED;
		}else{
			TDataArena_ChainChildFirst(self->fArena, self->fQueueRoot, pix);
		}
	}else{
		TDataArena_ChainChildLast(self->fArena, self->fQueueRoot, pix);
	}
	TBrowserCommandQueue_IncrDecrLength(self, 1, root_type);
	return pix;
}

slim_bool
TBrowserCommandQueue_RemoveX(TBrowserCommandQueue *self, slim_pix in_pix, slim_bool in_tidy)
{
	TBrowserCommand *cmd;
	if(TBrowserCommandQueue_IsLocked(self))
		return slim_false;
	
	SLIM_ASSERT(TDataArena_ParentItem(self->fArena, in_pix) == self->fQueueRoot);
	if(in_tidy){
		cmd = TDataArena_LockItem(self->fArena, in_pix);
		TBrowserCommand_Abort(cmd);
		TBrowserCommand_Finalize(cmd);
		TDataArena_UnlockItem(self->fArena, in_pix);
	}
	TBrowserCommandQueue_RemoveCommand(self, in_pix);
	return slim_true;
}


slim_pix
TBrowserCommandQueue_Find(TBrowserCommandQueue *self, TBRCmdMatchParam *in_param)
{
	return TBrowserCommandQueue_Foreach(self, SLIM_CMDQUEUE_FOREACH_FIND, (slim_opaque)in_param);
}

slim_bool
TBrowserCommandQueue_Initialize(TBrowserCommandQueue *self, TBrowser *in_browser)
{
	slim_int length = 0, i;
	slim_bool ok;

	self->fBrowser = in_browser;
	self->fArena = &in_browser->fDataArena;
	self->fFlag = SLIM_FLAG_NONE;
	self->fLockCount = 0;
	/* prepare root */
	self->fQueueRoot = TDataArena_NewItem(self->fArena, sizeof(slim_int));
	if(!self->fQueueRoot)
		return slim_false;
	self->fPendingRoot = TDataArena_NewItem(self->fArena, sizeof(slim_int));
	if(!self->fPendingRoot){
		TDataArena_RemoveItem(self->fArena, self->fQueueRoot);
		return slim_false;
	}
	self->fFreeRoot = TDataArena_NewItem(self->fArena, sizeof(slim_int));
	if(!self->fFreeRoot){
		TDataArena_RemoveItem(self->fArena, self->fQueueRoot);
		TDataArena_RemoveItem(self->fArena, self->fPendingRoot);
		return slim_false;
	}
	TDataArena_SetItem(self->fArena, self->fQueueRoot, &length, sizeof(slim_int));
	TDataArena_SetItem(self->fArena, self->fPendingRoot, &length, sizeof(slim_int));
	TDataArena_SetItem(self->fArena, self->fFreeRoot, &length, sizeof(slim_int));

	/* allocate reserved pix */
	ok = slim_true;
	for(i=0; i < SLIM_CMDQUEUE_RESERVEs; i++){
		self->fReservedPix[i] = TDataArena_NewItem(self->fArena, sizeof(TBrowserCommand));
		if(!self->fReservedPix[i]){
			for(i--; i >= 0; i--){
				TDataArena_RemoveItem(self->fArena, self->fReservedPix[i]);
			}
			ok = slim_false;
			break;
		}
	}
	if(!ok){
		TDataArena_RemoveItem(self->fArena, self->fQueueRoot);
		TDataArena_RemoveItem(self->fArena, self->fPendingRoot);
		TDataArena_RemoveItem(self->fArena, self->fFreeRoot);
		return slim_false;
	}
	TBRFetchedCommandList_Initialize(&self->fHolderList);
	return slim_true;
}

void
TBrowserCommandQueue_Finalize(TBrowserCommandQueue *self)
{
	slim_int i;
	SLIM_ASSERT(self->fLockCount == 0);

	TBRFetchedCommandList_Finalize(&self->fHolderList);

	TBrowserCommandQueue_Foreach(self, SLIM_CMDQUEUE_FOREACH_FINALIZE, slim_nil);
	TBrowserCommandQueue_PendingForeach(self, SLIM_CMDQUEUE_FOREACH_FINALIZE, slim_nil);
	TBrowserCommandQueue_FreeForeach(self, SLIM_CMDQUEUE_FOREACH_FINALIZE, slim_nil);
	for(i=0; i < SLIM_CMDQUEUE_RESERVEs; i++){
		if(self->fReservedPix[i])
			TDataArena_RemoveItem(self->fArena, self->fReservedPix[i]);
	}
	TDataArena_RemoveItem(self->fArena, self->fQueueRoot);
	TDataArena_RemoveItem(self->fArena, self->fPendingRoot);
	TDataArena_RemoveItem(self->fArena, self->fFreeRoot);
}

/*
 * BrowserCommandHandler
 */

slim_int
TBrowserCommandHandler_HandleCommand(TBrowserCommandHandler *self, TBrowserCommand *in_cmd)
{
	slim_int err;
	TBrowserReply reply;

	SLIM_ASSERT(self->fHandleCommand != slim_nil);
	TBrowserReply_Initialize(&reply, in_cmd);
	err = (*self->fHandleCommand)(self, in_cmd, &reply);
	TBrowserReply_Finalize(&reply);

	return err;
}

SLIM_API slim_bool
TBrowserCommandHandler_Initialize(TBrowserCommandHandler *self, TBrowser *in_br, BrowserCommandHandler_HandleCommandProc in_proc, slim_opaque in_userdata)
{
	SLIM_ASSERT(in_br != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);
	if(!in_br || !in_proc)
		return slim_false;
	self->fBrowser = in_br;
	self->fHandleCommand = in_proc;
	self->fUserData = in_userdata;
	return slim_true;
}

SLIM_API void
TBrowserCommandHandler_Finalize(TBrowserCommandHandler *self)
{
}


