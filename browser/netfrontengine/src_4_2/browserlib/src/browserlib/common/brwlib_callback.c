/*
	brwlib_callback.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwlib.c
* @brief ブラウザLib実体(CallBack)
 */
#include <slim/package/libbrow/brwlib.h>
#include <slim/private/package/libbrow/brwlibpv.h>
#ifdef BROWSERLIB_CONFIG_USE_DRM
#include <slim/package/drm/drmpeer.h>
#include <slim/package/drm/drmutil.h>
#endif
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
#include <slim/nf/browser/brwptr.h>
#include <slim/nf/browser/brwplvp.h>
#endif

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
#include <slim/private/package/libbrow/pgthmbnl.h>
#endif

#define BROWSERLIB_SCHEME_HTTP			"http:"
#define BROWSERLIB_SCHEME_HTTPS			"https:"
#define BROWSERLIB_DOWNLOAD_INVALID_ID	0

#ifdef BROWSERLIB_CONFIG_USE_JAD
static slim_int TBrowserLib_HandleJADPlugin(TBrowserLib *self);
#endif

slim_int
BrowserLib_HandleCommand(
	TBrowserCommandHandler *cmd, 
	TBrowserCommand *in_cmd, 
	TBrowserReply *in_reply)
{
	slim_int result;
	TBrowserLib *self;
	TBrowser *browser;

	browser = cmd->fBrowser;
	self = TBrowser_BrowserLib(browser);
	TBrowser_CommandRemand(browser, in_cmd);
	self->fCmd = TBrowser_CommandFetch(browser, 0);
	if (self->fCmd == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	TBrowserReply_Initialize(&self->fCmdReply, self->fCmd);

	result = TBrowserLib_CallBrCmdHook(self, self->fCmd, &self->fCmdReply);
	switch (result) {
	case BROWSERLIB_HOOKCMD_CMPLETE:
		TBrowser_ReplyToCommand(TBrowserLib_Browser(self), self->fCmd, &self->fCmdReply);
		TBrowserReply_Finalize(&self->fCmdReply);
		self->fCmd = slim_nil;
		if (self->fState == BROWSERLIB_STATE_WAIT_REPLY)
			return SLIM_E_IOSLEEP;
		return SLIM_E_OK;
	case BROWSERLIB_HOOKCMD_ABORT:
		TBrowserReply_Finalize(&self->fCmdReply);
		TBrowserCommand_Abort(self->fCmd);
		TBrowserCommand_Finalize(self->fCmd);
		self->fCmd = slim_nil;
		if (self->fState == BROWSERLIB_STATE_WAIT_REPLY)
			return SLIM_E_IOSLEEP;
		return SLIM_E_OK;
	case BROWSERLIB_HOOKCMD_REPLYCMPLETE:
		if (self->fState == BROWSERLIB_STATE_WAIT_REPLY)
			return SLIM_E_IOSLEEP;
		return SLIM_E_OK;
	case BROWSERLIB_HOOKCMD_DEFAULT:
	default:
		break;
	}

	result = SLIM_E_OK;

	switch (self->fCmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		TBrowserLib_ProcessConnectDialog(self);		
		break;
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		if (TBrowserLib_ProcessSetLocation(self) == SLIM_E_NOMEM) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		TBrowserLib_ProcessHistoryBackForw(self);
		break;
	case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG:
		TBrowserLib_ProcessCookieDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		if (TBrowserLib_ProcessRedirectDialog(self) == SLIM_E_NOMEM) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_BRCOMMAND_QUERY_POST_DIALOG:
		TBrowserLib_ProcessPostDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		TBrowserLib_ProcessAuthDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
		TBrowserLib_ProcessServerCertConfirmDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG:
		TBrowserLib_ProcessClientCertSelectDialog(self);
		break;
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		TBrowserLib_ProcessStartScript(self);
		break;
#endif
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		TBrowserLib_ProcessJSAlertDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		TBrowserLib_ProcessJSConfirmDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		TBrowserLib_ProcessJSPromptDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
#ifdef SLIM_CONFIG_DOM
		TBrowserLib_ProcessJSTimeoutDialog(self);
#endif
		break;
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
#ifdef SLIM_CONFIG_DOM
		TBrowserLib_ProcessJSHTTPRequest(self);
#endif
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		TBrowserLib_ProcessOpenWindow(self);
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		TBrowserLib_ProcessCloseWindow(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW:
		TBrowserLib_ProcessNotifyDeleteWindow(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR:
		TBrowserLib_ProcessNotifyXMLSAXError(self);
		break;
#ifdef SLIM_CONFIG_USE_WML
	case SLIM_BRCOMMAND_NOTIFY_WML_ERROR:
		TBrowserLib_ProcessNotifyWMLError(self);
		break;
#endif
	case SLIM_BRCOMMAND_NOTIFY_ERROR:
		TBrowserLib_ProcessNotifyError(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR:
		TBrowserLib_ProcessNotifyInputFormatError(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL:
		TBrowserLib_ProcessNotifyHelperTypeAvail(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO:
		result = TBrowserLib_ProcessNotifyHelperProgressInfo(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
		TBrowserLib_ProcessNotifyHelperDone(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
		TBrowserLib_ProcessNotifyPaneState(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
		TBrowserLib_Function_ProcessNotifyWindowState(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
		TBrowserLib_ProcessNotifyContentError(self);
		break;
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		TBrowserLib_ProcessStartPlugin(self);
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		TBrowserLib_ProcessQueryRequestinclusion(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE:
		TBrowser_ReplyToCommand(browser, self->fCmd, &self->fCmdReply);
		break;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	case SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG:
		TBrowserLib_ProcessWMLSAlertDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
		TBrowserLib_ProcessWMLSConfirmDialog(self);
		break;
	case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
		TBrowserLib_ProcessWMLSPromptDialog(self);
		break;
#endif
	case SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE:
		TBrowserLib_ProcessNotifyFrameSet(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_STREAM_STATE:
		TBrowserLib_ProcessNotifyStreamState(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE:
		TBrowserLib_ProcessNotifyContentState(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE:
		TBrowserLib_ProcessNotifyChangeBrowsingMode(self);
		break;
	default:
		TBrowserCommand_Abort(self->fCmd);
		TBrowserCommand_Finalize(self->fCmd);
		self->fCmd = slim_nil;
		break;
    }

	if (self->fState == BROWSERLIB_STATE_WAIT_REPLY
		|| self->fSuspend)
		result = SLIM_E_IOSLEEP;

	return result;
}

/* Process API */
void
TBrowserLib_ProcessNotifyContentError(TBrowserLib *self)
{
	TBrowserCommand_ContentError *cmd = &self->fCmd->u.ContentError;
	TBrowserWindow *bw = cmd->fWindow;
	slim_int method = SLIM_CONTENT_METHOD_GET;
	iTContentSpec *ispec;
	iTContent *icontent;
	if(cmd->fPane){
		if(cmd->fPane->fContent){
			icontent = TContent_Lock(cmd->fPane->fContent);
			if (icontent) {
				ispec = TContentSpec_Lock(icontent->fContentSpec);
				if (ispec) {
					method = ispec->fMethod;
					TContentSpec_Unlock(icontent->fContentSpec);
				}
				TContent_Unlock(cmd->fPane->fContent);
			}
		}
	}
	/* コールバック呼び出し*/
	TBrowserLib_NotifyContentError(self, bw, cmd->fPane, cmd->fErrorCode, cmd->fStatusCode, cmd->fBy,cmd->fURL,method,cmd->fInclusion);
	TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_HTTP_PROGRESS, slim_false);
	TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_LOADING, slim_false);
	if (cmd->fBy == SLIM_CONTENT_BY_INCLUSION) {
		/* インクルージョンの場合 */
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_FORMATTING, slim_false);
	}
}

void
TBrowserLib_ProcessStartPlugin(TBrowserLib *self)
{
	TBrowserReply_StartPlugin *reply;

#ifdef BROWSERLIB_CONFIG_USE_JAD
	switch (TBrowserLib_HandleJADPlugin(self)) {
	default:
		SLIM_ASSERT(0);
		/* fall through */
	case SLIM_E_NOTFOUND:
	case SLIM_E_NOMEM:
		break;
	case SLIM_E_OK:
	case SLIM_E_IOSLEEP:
		return;
	}
#endif
	reply = (TBrowserReply_StartPlugin *)&self->fCmdReply;
	reply->fAllowStart = slim_true;
	TBrowser_ReplyToCommand(TBrowserLib_Browser(self), self->fCmd, &self->fCmdReply);
}

void
TBrowserLib_ProcessNotifyPaneState(TBrowserLib *self)
{
	TBrowserCommand_PaneState *cmd = &self->fCmd->u.PaneState;
	TBrowserWindow *bw = cmd->fWindow;
	TBrowserLibWindow *libwin;

	libwin = TBrowserLib_FindLibWindow(self, bw);
	SLIM_ASSERT(libwin != slim_nil);

	switch(cmd->fState) {
	case SLIM_BROWSER_PANESTATE_DOCCHANGE:
		if(cmd->fPane->fContent)
			TBrowserLib_CheckSecureContentRequest(self, bw, TContent_URL(cmd->fPane->fContent));
#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
		if (self->fMemoryCrisisReserveContext.fMemoryCrisisReserveSize > 0) {
			if (self->fMemoryCrisisReserveContext.fMemoryCrisisReserve == slim_nil) {
				slim_handle reserve = slim_handle_alloc(self->fMemoryCrisisReserveContext.fMemoryCrisisReserveSize);
				self->fMemoryCrisisReserveContext.fMemoryCrisisReserve = reserve;
			}
		}
#endif
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_FORMATTING, slim_true);
		if ((libwin->fWindowStateFlag & BROWSERLIB_WINSTATE_DOCSTART) != BROWSERLIB_WINSTATE_DOCSTART ||
			(libwin->fWindowStateFlag & BROWSERLIB_WINSTATE_DOCDONE) == BROWSERLIB_WINSTATE_DOCDONE) {
			TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_FORMATTING, slim_false);
		}
		break;
	}
	TBrowserLib_NotifyPaneState(self,bw,cmd->fPane,cmd->fState);
}

void
TBrowserLib_ProcessNotifyWindowState(TBrowserLib *self)
{
	TBrowserCommand_WindowState *cmd = &self->fCmd->u.WindowState;
	TBrowserWindow *bw = cmd->fWindow;
	TBrowserLibWindow *libwin;

	libwin = TBrowserLib_FindLibWindow(self, bw);
	SLIM_ASSERT(libwin != slim_nil);

	switch (cmd->fState){
	case SLIM_BROWSER_WINSTATE_DOCSTART:
		libwin->fWindowStateFlag = BROWSERLIB_WINSTATE_DOCSTART;
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_LOADING, slim_true);
		TBrowserLib_NotifyWindowState(self, bw, cmd->fState);
		TBrowserLib_SetLastProgressPercent(self, bw, 0);
		break;
	case SLIM_BROWSER_WINSTATE_DOCNETREAD:
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_HTTP_PROGRESS, slim_true);
		TBrowserLib_NotifyWindowState(self, bw, cmd->fState);
		break;
	case SLIM_BROWSER_WINSTATE_DOCDONE:
		libwin->fWindowStateFlag |= BROWSERLIB_WINSTATE_DOCDONE;
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_HTTP_PROGRESS, slim_false);
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_LOADING, slim_false);
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_SECURE, TBrowserLib_IsRootDocSecure(self, bw));
		TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_FORMATTING, slim_false);
		TBrowserLib_NotifyWindowState(self, bw, cmd->fState);
		if (bw) {
			TBrowserPane *pane;
			pane = TBrowserWindow_FocusedPane(bw);
			TBrowserLib_PaneUpdateUIGuidance(self, pane);
			if ( TBrowserLib_WindowIsImageSaveMode(self,bw,pane) != slim_false )
				TBrowserLib_WindowSetImageSaveMode(self,bw,pane,BROWSERLIB_IMAGESAVE_CMD_EXIT);
		}
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
		if (self->fVstPageThumbnailEnable) {
			/* creates visit page thumbnail */
			/* Ugh!: we just ignore error */
			TPageThumbnailMaker_NotifyEvent(self->fVstPageThumbnailMaker, SLIM_PGTHMBNLMAKER_AT_DOCDONE, bw);
		}
#endif
		break;
	default:
		break;
	}
}

void
TBrowserLib_ProcessNotifyHelperTypeAvail(TBrowserLib *self)
{
	TBrowser *browser;
	TBrowserCommand_HelperTypeAvail *cmd;
	TStreamContent content;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TURLString url;
#endif
	TString header;
	slim_bool notfound;

	notfound = slim_false;
	browser = TBrowserLib_Browser(self);
	cmd = (TBrowserCommand_HelperTypeAvail *)&self->fCmd->u.HelperTypeAvail;
	content = THelperApp_StreamContent(&browser->fHelperApp, cmd->fStreamPix);

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	url = TStreamContent_URL(content);
#else
	TStreamContent_URL(content);
#endif
	if(TBrowserLib_Function_IsIgnoreHttpHeaderStatusCode(self)){
		header = TStreamContent_HTTPHeader(content);
		if (header) {
			slim_split_ss ss[2];
			SLIM_SPLIT_SS_SET(ss[0], TString_Lock(header), TString_Length(header));
			if (slim_splboth_char(ss, SLIM_C(' '))) {
				if (TBrowserLib_Function_IgnoreHttpHeaderStatusCode(self,ss[0].s))
					notfound = slim_true;
			}
			TString_Unlock(header);
		}
	}

	/* 指定されたＵＲＬにコンテンツが存在するか判定 */
	if (notfound) {
		/* 存在しない */
		TBrowser_ReplyToCommand(TBrowserLib_Browser(self), self->fCmd, &self->fCmdReply);
	}
	else {
		/* 存在する */
		TBrowserLib_Helper(self, cmd->fStreamPix);
	}
}

slim_int
TBrowserLib_ProcessNotifyHelperProgressInfo(TBrowserLib *self)
{
	TBrowser *browser;
	TBrowserLibDownloadInfo *downloadInfo;
	TStreamContent content;
	slim_int avail;
	browser = TBrowserLib_Browser(self);
	/* 該当するダウンロード情報を取得する */
	downloadInfo = TBrowserLib_FindDownloadInfoByHelperPix(
		self,
		self->fCmd->u.HelperProgressInfo.fStreamPix);
	if (downloadInfo == slim_nil) {
		TBrowser_ReplyToCommand(browser, self->fCmd, &self->fCmdReply);
		return SLIM_E_OK;
	}

	/* ダウンロード中か判定する */
	if (downloadInfo->fSuspending){
		/* ダウンロード中 */
		
		/* コマンドを差し戻しスリープを返す */
		TBrowser_CommandRemand(browser, self->fCmd);
		return SLIM_E_IOSLEEP;
	}
	/* ダウンロード情報があるか判定する */
	if (downloadInfo->fHelperPix != slim_pix_nil) {
		/* ある */

		/* コンテンツ情報を取得する */
		content = THelperApp_StreamContent(&browser->fHelperApp, downloadInfo->fHelperPix);

		/* 取得可能なストリームデータ長を取得する */
		avail = TStreamContent_AvailLength(content);

		/* データ長を判定する */
		if (avail > 0) {
			/* データ長が０以上 */
			TBrowserLib_HelperData(self, downloadInfo, avail, content);
			/* Reply関数内で行うのでここでは処理しない */
		} else if (TStreamContent_CheckDone(content)) {
			/* コンテンツ取得が終了している */
			TBrowser_ReplyToCommand(browser, self->fCmd, &self->fCmdReply);
			/*TBrowserLib_HelperDone(self, downloadInfo, content);*/
			TBrowser_PostHelperDone(browser,downloadInfo->fHelperPix);
		}
	}
	return SLIM_E_OK;
}

void 
TBrowserLib_ProcessNotifyHelperDone(TBrowserLib *self)
{
	TBrowser *browser;
	TBrowserLibDownloadInfo *downloadInfo;
	TStreamContent content;
	browser = TBrowserLib_Browser(self);
	/* 該当するダウンロード情報を取得する */
	downloadInfo = TBrowserLib_FindDownloadInfoByHelperPix(
		self,
		self->fCmd->u.HelperProgressInfo.fStreamPix);
	if (downloadInfo == slim_nil) {
		TBrowser_ReplyToCommand(browser, self->fCmd, &self->fCmdReply);
		return ;
	}

	/* ダウンロード情報があるか判定する */
	if (downloadInfo->fHelperPix != slim_pix_nil) {
		/* ある */
		/* コンテンツ情報を取得する */
		content = THelperApp_StreamContent(&browser->fHelperApp, downloadInfo->fHelperPix);
		if(content){
			if (downloadInfo->fAborted) {
				/* <artf29175> Ugh! TBrowserLib_AbortHelper has been called, but ignored */
				TBrowserLib_HelperDone(self,downloadInfo,content);
				return;
			}
			/* Abort or ErrorならばDoneへ行く*/
			if(!(TStreamContent_IsAbort(content) || TStreamContent_ErrorCode(content))){
				if(downloadInfo->fSaved < TStreamContent_ContentLength(content)){
					/* Abort or ErrorならばDone*/
					TBrowserLib_HelperData(self,downloadInfo,TStreamContent_AvailLength(content),content);
					return;
				}
			}
			TBrowserLib_HelperDone(self,downloadInfo,content);
			return;
		}
	}
	TBrowser_ReplyToCommand(browser, self->fCmd, &self->fCmdReply);
	return;
}

void 
TBrowserLib_ProcessHistoryBackForw(TBrowserLib *self)
{
    TBrowserCommand_HistoryBackForw *cmd;
	TBrowserLibWindow *libWindow;

    cmd = &self->fCmd->u.HistoryBackForw;
	libWindow = TBrowserLib_FindLibWindow(self, cmd->fBrowserWindow);
	if (libWindow == slim_nil) {
		return;
	}
	
	TBrowserLib_RequestHistoryBackForwConfirm(self, libWindow->fBrowserWindow, cmd->fAfterURL);
}

void 
TBrowserLib_ProcessQueryRequestinclusion(TBrowserLib *self)
{
	TBrowserCommand_RequestInclusion *cmd = (TBrowserCommand_RequestInclusion *)&self->fCmd->u.RequestInclusion;
	slim_bool inclusion_https = slim_false;
	slim_bool inclusion_http = slim_false;
	slim_bool referer_https = slim_false;
	slim_bool referer_http = slim_false;
	TBrowserWindow* window = cmd->fBrowserPane->fBrowserWindow;

	if (!cmd->fContentRequest.fURL || !cmd->fContentRequest.fReferer) {
		return;
	}
	inclusion_http = TURLString_IsHTTP(cmd->fContentRequest.fURL);
	inclusion_https = TURLString_IsHTTPS(cmd->fContentRequest.fURL);
	referer_http = TURLString_IsHTTP(cmd->fContentRequest.fReferer);
	referer_https = TURLString_IsHTTPS(cmd->fContentRequest.fReferer);

	if(inclusion_https && referer_http){
		/* http > https */
		TBrowserLib_NotifyStateChange(self,window,BROWSERLIB_STATECHANGE_SECURE_INCLUSION,slim_true);
	}
	else if(inclusion_http && referer_https){
		/* https > http */
		TBrowserLib_NotifyStateChange(self,window,BROWSERLIB_STATECHANGE_SECURE_INCLUSION,slim_false);
	}

	TBrowserLib_RequestConnection(
		self,
		cmd->fBrowserPane->fBrowserWindow,
		cmd->fBrowserPane,
		BROWSERLIB_EVENTTYPE_OTHER,
		TContentRequest_By(&cmd->fContentRequest),
		TContentRequest_URL(&cmd->fContentRequest),
		TBrowserLib_Function_NeedConnection(self,window,&cmd->fContentRequest),
		cmd->fContentRequest.fMethod,
		0,
		slim_nil);
}


void
TBrowserLib_ProcessCookieDialog(TBrowserLib *self)
{
	THTTPCookies *cookies;
	TURLString	 url;
	TString		 cookie_string;
    TBrowserCommand_CookieDialog *cmd;
	TBrowserReply *reply;

    cmd = &self->fCmd->u.CookieDialog;
	reply = &self->fCmdReply;
	reply->uCookieDialog.fAcceptCookie = slim_false;

	cookies = cmd->fCookies;
	url = cmd->fURL;
	cookie_string = cmd->fCookieString;

	TBrowserLib_RequestCookieConfirm(self, cookies, url, cookie_string);
}

slim_int
TBrowserLib_ProcessRedirectDialog(TBrowserLib *self)
{
    TBrowserCommand_RedirectDialog *cmd = &self->fCmd->u.RedirectDialog;

	TBrowserLib_Function_RequestRedirectConfirm(
		self, 
		cmd->fURL, 
		cmd->fNewURL, 
		cmd->fStatusCode, 
		(cmd->fContentBy & SLIM_CONTENT_BY_INCLUSION) ? slim_true : slim_false,
		cmd->fMethod);
	return SLIM_E_OK; 
}

void
TBrowserLib_ProcessPostDialog(TBrowserLib *self)
{
    TBrowserCommand_PostDialog *cmd;
	cmd = &self->fCmd->u.PostDialog;
	TBrowserLib_RequestPost(self,cmd->fURL,cmd->fPostData);
}

void
TBrowserLib_ProcessAuthDialog(TBrowserLib *self)
{
	TBrowserCommand_AuthDialog *cmd;
    cmd = &self->fCmd->u.AuthDialog;
	TBrowserLib_RequestAuth(self, cmd->fRealm, cmd->fURL, cmd->fUserName, cmd->fPassword,cmd->fTarget,cmd->fType,cmd->fChallenge);
}

void
TBrowserLib_ProcessServerCertConfirmDialog(TBrowserLib *self)
{
	TBrowserCommand_ServerCertConfirmDialog *cmd;

    cmd = &self->fCmd->u.ServerCertConfirmDialog;

	TBrowserLib_RequestServerCertConfirm(self, cmd->fVerifyResult, cmd->fCertList);
}

void
TBrowserLib_ProcessClientCertSelectDialog(TBrowserLib *self)
{
	TBrowserCommand_ClientCertSelectDialog *cmd;

    cmd = &self->fCmd->u.ClientCertSelectDialog;

	TBrowserLib_RequestClientCertSelect(self, cmd->fList);
}

#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
void
TBrowserLib_ProcessStartScript(TBrowserLib *self)
{
	TBrowserCommand_StartScript *cmd;

	cmd = &self->fCmd->u.StartScript;

	TBrowserLib_RequestStartScript(self, cmd->fPane);
}
#endif

void 
TBrowserLib_ProcessJSAlertDialog(TBrowserLib *self)
{
	TBrowserCommand_JSAlertDialog* cmd = &self->fCmd->u.JSAlertDialog;
	TBrowserLib_RequestJSAlert(
		self,
		cmd->fPane->fBrowserWindow,
		cmd->fPane,
		cmd->fBind,
		cmd->fMessage,
		cmd->fInvokerInfo);
}

void 
TBrowserLib_ProcessJSConfirmDialog(TBrowserLib *self)
{
	TBrowserCommand_JSConfirmDialog* cmd = &self->fCmd->u.JSConfirmDialog;
	TBrowserLib_RequestJSConfirm(
		self,
		cmd->fPane->fBrowserWindow,
		cmd->fPane,
		cmd->fBind,
		cmd->fMessage,
		cmd->fInvokerInfo);
}

void 
TBrowserLib_ProcessJSPromptDialog(TBrowserLib *self)
{
	TBrowserCommand_JSPromptDialog* cmd = &self->fCmd->u.JSPromptDialog;
	TBrowserLib_RequestJSPrompt(
		self,
		cmd->fPane->fBrowserWindow,
		cmd->fPane,
		cmd->fBind,
		cmd->fMessage,
		cmd->fValue,
		cmd->fInvokerInfo);
}

#ifdef SLIM_CONFIG_DOM
void 
TBrowserLib_ProcessJSTimeoutDialog(TBrowserLib *self)
{
	TBrowserCommand_JSTimeoutDialog* cmd = &self->fCmd->u.JSTimeoutDialog;
	TBrowserLib_RequestJSTimeout(
		self,
		cmd->fPane->fBrowserWindow,
		cmd->fPane);
}

void 
TBrowserLib_ProcessJSHTTPRequest(TBrowserLib *self)
{
	TBrowserCommand_JSHttpRequest *cmd = &self->fCmd->u.JSHttpRequest;
	TContentRequest *req = &cmd->fContentRequest;

	SLIM_ASSERT(cmd->fSrcPane != slim_nil);
	TBrowserLib_RequestConnection(
		self,
		cmd->fSrcPane->fBrowserWindow,
		cmd->fSrcPane,
		BROWSERLIB_EVENTTYPE_XMLHTTPREQUEST,
		TContentRequest_By(req),
		TContentRequest_URL(req),
		TBrowserLib_Function_NeedConnection(self, cmd->fSrcPane->fBrowserWindow, req),
		req->fMethod,
		0,
		slim_nil);
}
#endif /* SLIM_CONFIG_DOM */

void 
TBrowserLib_ProcessOpenWindow(TBrowserLib *self)
{
	TBrowserCommand_OpenWindow *cmd = &self->fCmd->u.OpenWindow;
	TBrowserLib_RequestOpenWindow(
		self,
		cmd->fSrcPane,
		cmd->fTargetName,
		cmd->fFeature,
		cmd->fBy,
		cmd->fWithRequest,
		cmd->fContentRequest,
		cmd->fInvokerInfo,
		cmd->fBind,
		TBrowser_DetermineUnwantedPopup(TBrowserLib_Browser(self),self->fCmd));
}

void 
TBrowserLib_ProcessCloseWindow(TBrowserLib *self)
{
	TBrowserCommand_CloseWindow *cmd = &self->fCmd->u.CloseWindow;
	TBrowserLib_RequestCloseWindow(
		self,
		cmd->fWindow,
		cmd->fSrcPane,
		cmd->fBy,
		cmd->fInvokerInfo);
}

void 
TBrowserLib_ProcessNotifyDeleteWindow(TBrowserLib *self)
{
	TBrowserCommand_DeleteWindow *cmd = &self->fCmd->u.DeleteWindow;
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
	TBrowserLib_RequestDeleteWindow(self, cmd->fWindow->fAWSWindow, cmd->fWindow);
#else
	TBrowserLib_RequestDeleteWindow(self, cmd->fAWSWindow, cmd->fWindow);
#endif
}

#ifdef SLIM_CONFIG_USE_WML
void 
TBrowserLib_ProcessNotifyWMLError(TBrowserLib *self)
{
	TBrowserCommand_WMLError* cmd = &self->fCmd->u.WMLError;
	TBrowserLib_NotifyWMLError(
		self,
		cmd->uAccess.fURL,
		cmd->uAccess.fReferer,
		cmd->uAccess.fDomain,
		cmd->uAccess.fPath,
		cmd->uGeneral.fMessage,
		self->fCmd->fSubType);
}
#endif

void 
TBrowserLib_ProcessNotifyError(TBrowserLib *self)
{
	TBrowserCommand_Error* cmd = &self->fCmd->u.Error;
	TBrowserLib_NotifyError(
		self,
		cmd->fWindow,
		cmd->fPane,
		cmd->fErrorType,
		cmd->fErrorCode,
		cmd->fURL);
}

void 
TBrowserLib_ProcessNotifyInputFormatError(TBrowserLib *self)
{
	TBrowserCommand_InputFormatError* cmd = &self->fCmd->u.InputFormatError;
	TBrowserLib_NotifyInputFormatError(
		self,
		cmd->fPane->fBrowserWindow,
		cmd->fPane,
		cmd->fFormat,
		cmd->fValue);
}

void 
TBrowserLib_ProcessNotifyXMLSAXError(TBrowserLib *self)
{
	TBrowserCommand_XMLSAXError* cmd = &self->fCmd->u.XMLSAXError;
	TBrowserLib_NotifyXMLSAXError(self,&cmd->fException);
}

#ifdef BROWSERLIB_CONFIG_USE_JAD
static slim_int
TElementAttrsInfo_Initialize(TElementAttrsInfo *self, slim_int in_argc, slim_char **in_argn, slim_char **in_argv)
{
	slim_int i, len;

	slim_memset(self, 0, sizeof(TElementAttrsInfo));
	self->fArgc = in_argc;
	self->fArgn = slim_memory_zeroalloc(in_argc * sizeof(slim_char*));
	self->fArgv = slim_memory_zeroalloc(in_argc * sizeof(slim_char*));
	if (self->fArgn == slim_nil || self->fArgv == slim_nil) {
		goto error_alloc_array;
	}

	for (i = 0; i < in_argc; i++) {
		len = slim_strlen(in_argn[i]) + 1;
		self->fArgn[i] = slim_memory_zeroalloc(len * sizeof(slim_char));
		if (self->fArgn[i] == slim_nil) {
			goto error_alloc_argn;
		}
		slim_strcpy(self->fArgn[i], in_argn[i]);

		if (in_argv[i] != slim_nil) {
			len = slim_strlen(in_argv[i]) + 1;
			self->fArgv[i] = slim_memory_zeroalloc(len * sizeof(slim_char));
			if (self->fArgv[i] == slim_nil) {
				goto error_alloc_argv;
			}
			slim_strcpy(self->fArgv[i], in_argv[i]);
		}
	}

	return SLIM_E_OK;

error_alloc_argn:
error_alloc_argv:
	for (i = 0; i < in_argc; i++) {
		if (self->fArgn[i] != slim_nil) {
			slim_memory_free(self->fArgn[i]);
		}
		if (self->fArgv[i] != slim_nil) {
			slim_memory_free(self->fArgv[i]);
		}
	}
error_alloc_array:
	if (self->fArgn != slim_nil) {
		slim_memory_free(self->fArgn);
	}
	if (self->fArgv != slim_nil) {
		slim_memory_free(self->fArgv);
	}
	return SLIM_E_NOMEM;
}

void
TElementAttrsInfo_Delete(TElementAttrsInfo *self)
{
	slim_int i;

	for (i = 0; i < self->fArgc; i++) {
		SLIM_ASSERT(self->fArgn[i]);
		slim_memory_free(self->fArgn[i]);
		if (self->fArgv[i] != slim_nil) {
			slim_memory_free(self->fArgv[i]);
		}
	}

	slim_memory_free(self->fArgn);
	slim_memory_free(self->fArgv);

	slim_memory_free(self);
}

static TElementAttrsInfo *
ElementAttrsInfo_NewByOutline(TBrowserPane *in_pane, slim_pix in_pix)
{
	THTMLBox *box;
	THTMLPageMaker *page_maker;
	TPageOutline *outline;
	TContentParser *parser;
	TPageEmbedInfo embed_info;
	TElementAttrsInfo *self;
	slim_int i;

	self = slim_memory_zeroalloc(sizeof(TElementAttrsInfo));
	if (self == slim_nil) {
		return slim_nil;
	}

	page_maker = (THTMLPageMaker *)&in_pane->fPageMakerStore;
	outline = THTMLPageMaker_PageOutline(page_maker);
	parser = &(page_maker)->fBase.fNetDoc->fContentParserStore.uContentParser;

	box = THTMLPageMaker_LockItem(page_maker, in_pix);

	TPageEmbedInfo_Initialize(&embed_info);
	TPageEmbedInfo_CollectAttr(&embed_info, parser, outline, box->uElement.fBase.fAttrPix);
	TPageEmbedInfo_CollectHTMLParam(&embed_info, page_maker, in_pix);
	if (!TPageEmbedInfo_Alloc(&embed_info)) {
		slim_memory_free(self);
		self = slim_nil;
		goto end;
	}
	TPageEmbedInfo_CollectAttr(&embed_info, parser, outline, box->uElement.fBase.fAttrPix);
	/* convert data to src */
	for (i = 0; i < embed_info.fArgc; i++) {
		if (slim_cs_istreq_cs(SLIM_T("data"), embed_info.fArgn[i])) {
			/* 
			   ugh!!!! 
			   this code is assumed that slim_strlen("data") > slim_strlen("src")...
			   (reference : THTMLPageMaker_CloseOBJECTAsEMBED) 
			*/
			slim_strcpy(embed_info.fArgn[i], SLIM_T("src"));
		}
	}
	if (embed_info.fHaveParam) {
		TPageEmbedInfo_CollectHTMLParam(&embed_info, page_maker, in_pix);
	}

	if (TElementAttrsInfo_Initialize(self, embed_info.fArgc, embed_info.fArgn, embed_info.fArgv) != SLIM_E_OK) {
		slim_memory_free(self);
		self = slim_nil;
	}

end:
	TPageEmbedInfo_Finalize(&embed_info);
	THTMLPageMaker_UnlockItem(page_maker, in_pix);
	return self;
}

static TElementAttrsInfo *
ElementAttrsInfo_NewByAttrsInfo(TBrowserPane *in_pane, slim_int in_argc, slim_char **in_argn, slim_char **in_argv)
{
	TElementAttrsInfo *self;

	self = slim_memory_zeroalloc(sizeof(TElementAttrsInfo));
	if (self == slim_nil) {
		return slim_nil;
	}
	if (TElementAttrsInfo_Initialize(self, in_argc, in_argn, in_argv) != SLIM_E_OK) {
		slim_memory_free(self);
		self = slim_nil;
	}
	return self;
}

static slim_int
slim_find_plugin_attribute_index(slim_int in_argc, slim_char **in_argn, slim_char *in_data)
{
	slim_int i;
	for (i = 0; i < in_argc; i++) {
		if (slim_cs_istreq_cs(in_data, in_argn[i])) {
			return i;
		}
	}
	return -1;
}

static slim_int
slim_find_plugin_src_attribute_index(slim_int in_argc, slim_char **in_argn)
{
	slim_int src_index, data_index, param_index;

	src_index = slim_find_plugin_attribute_index(in_argc, in_argn, SLIM_T("src"));
	data_index = slim_find_plugin_attribute_index(in_argc, in_argn, SLIM_T("data"));
	param_index = slim_find_plugin_attribute_index(in_argc, in_argn, SLIM_T("param"));
	if (param_index != -1 && src_index > param_index) {
		src_index = -1; /* ignore "src" in <param> */
	}

	if (src_index == -1 && data_index == -1) {
		return -1;
	} else if (src_index == -1) {
		SLIM_ASSERT(param_index != -1); /* data_index != -1 only when param_index != -1 because "data" in <object> converts to "src" */
		return data_index;
	} else if (data_index == -1) {
		return src_index;
	} else {
		return SLIM_MIN(src_index, data_index);
	}
}

static slim_bool
TBrowserLib_IsJADPlugin(TBrowserLib *self, slim_int in_argc, slim_char **in_argn, slim_char **in_argv)
{
	TBrowser *browser;
	TNSPlugin *nsplugin;
	TNSPlugin_Class *plugin_class;
	slim_pix plugin_class_pix;
	slim_split_ss type_ss, src_ss, classid_ss, *p_type_ss, *p_src_ss, *p_classid_ss;
	slim_int type_index, src_index, classid_index;
	slim_bool is_jad;

	browser = TBrowserLib_Browser(self);
	nsplugin = &browser->fNSPlugin;

	classid_index = slim_find_plugin_attribute_index(in_argc, in_argn, SLIM_T("classid"));
	type_index = slim_find_plugin_attribute_index(in_argc, in_argn, SLIM_T("type"));
	src_index = slim_find_plugin_src_attribute_index(in_argc, in_argn);
	
	if (classid_index != -1 && in_argv[classid_index] != slim_nil) {
		classid_ss.s = in_argv[classid_index];
		classid_ss.len = slim_strlen(in_argv[classid_index]);
		p_classid_ss = &classid_ss;
	} else {
		p_classid_ss = slim_nil;
	}

	if (type_index != -1 && in_argv[type_index] != slim_nil) {
		type_ss.s = in_argv[type_index];
		type_ss.len = slim_strlen(in_argv[type_index]);
		p_type_ss = &type_ss;
	} else {
		p_type_ss = slim_nil;
	}

	if (src_index != -1 && in_argv[src_index] != slim_nil) {
		src_ss.s = in_argv[src_index];
		src_ss.len = slim_strlen(in_argv[src_index]);
		p_src_ss = &src_ss;
	} else {
		p_src_ss = slim_nil;
	}

	plugin_class_pix = TNSPlugin_FindClass(nsplugin, p_type_ss, p_classid_ss, p_src_ss, slim_nil);
	if (plugin_class_pix == slim_pix_nil) {
		return slim_false;
	}

	plugin_class = TNSPlugin_LockItem(nsplugin, plugin_class_pix);
	if (plugin_class->fClassID == slim_nil) {
		TNSPlugin_UnlockItem(nsplugin, plugin_class_pix);
		return slim_false;
	}
	is_jad = TString_EqualCS(plugin_class->fClassID, JAD_PLUGIN_CLASSID);
	TNSPlugin_UnlockItem(nsplugin, plugin_class_pix);
	return is_jad;
}

/*
 * return value: SLIM_E_OK
 *               SLIM_E_NOMEM
 *               SLIM_E_IOSLEEP
 */
static slim_int
TBrowserLib_NotifyJAMAttrsInfo(TBrowserLib *self, TBrowserPane *in_pane, TURLString in_base_url, TElementAttrsInfo *in_info)
{
	TBrowser *browser;
	slim_char *url;

	SLIM_ASSERT(self->fNotifyJAMAttrsInfoProc != slim_nil);
	url = slim_memory_zeroalloc(sizeof(slim_char) * (TURLString_Length(in_base_url) + 1));
	if (url == slim_nil) {
		return SLIM_E_NOMEM;
	}
	slim_strcpy(url, TURLString_Lock(in_base_url));
	TURLString_Unlock(in_base_url);
	self->fJAMAttrsInfo.fBaseURL = url;
	self->fJAMAttrsInfo.fWindow = TBrowserPane_BrowserWindow(in_pane);
	self->fJAMAttrsInfo.fPane = in_pane;

	self->fJAMAttrsInfo.fObjectAttrsInfo = in_info;

	/* Trick for break from command handling loop.
	   this code cheat TBrowserMain that this command is tidied. */
	browser = TBrowserLib_Browser(self);
	TBrowser_CommandRemand(browser, self->fCmd);
	self->fCmd = TBrowser_CommandFetch(browser, 0);

	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_JAMATTRSINFO);

	(*self->fNotifyJAMAttrsInfoProc)(self, &self->fJAMAttrsInfo);

	if (self->fState == BROWSERLIB_STATE_WAIT_REPLY) {
		return SLIM_E_IOSLEEP;
	} else {
		return SLIM_E_OK;
	}
}

/*
 * return value: SLIM_E_OK
 *               SLIM_E_IOSLEEP
 *               SLIM_E_NOTFOUND
 *               SLIM_E_NOMEM
 */
static slim_int
TBrowserLib_HandleJAD(TBrowserLib *self)
{
	TBrowserReply reply;
	TBrowser *browser;
	TBrowserPane *pane;
	TBrowserCommand_SetLocation *cmd;
	TElementAttrsInfo *info;
	TContentRequest *request;
	TURLString url, cur_url, base_url;
	TString element_name;
	slim_pix pix;
	slim_char *cstr_fragment, *id;
	slim_int ret, declare_index;
	slim_bool is_equal, need_delete_info, need_reply;

	browser = TBrowserLib_Browser(self);
	cmd = &self->fCmd->u.SetLocation;
	pane = cmd->fBrowserPane;
	request = &cmd->fContentRequest;
	ret = SLIM_E_NOTFOUND;

	info = slim_nil; /* ugh!; to avoid warning */
	url = TContentRequest_URL(request);

	if (TContentRequest_Fragment(request) == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	cur_url = TBrowserPane_URL(pane);
	if (cur_url == slim_nil) {
		return SLIM_E_NOTFOUND;
	}
	is_equal = TURLString_CompareUS(request->fURL, cur_url, SLIM_URLSS_CMP_NOFRAGMENT);
	if (!is_equal) {
		return SLIM_E_NOTFOUND;
	}

	if (TBrowserPane_NetDoc(pane) && TBrowserPane_NetDoc(pane)->fFlag & SLIM_NETDOC_WAIT_RESTART)
		return SLIM_E_NOTFOUND;

	SLIM_ASSERT(TBrowserPane_PageOutline(pane)->fContentString.fContentString != slim_nil);
	if (TBrowserPane_PageOutline(pane)->fContentString.fContentString == slim_nil)
		return SLIM_E_NOTFOUND;

	/* check whether in_id originates from object tag or not */
	cstr_fragment = TString_Lock(TContentRequest_Fragment(request));
	id = cstr_fragment + 1; /* skip '#' */
	pix = TBrowser_PaneGetElementByID(browser, pane, id, slim_strlen(id), &element_name);
	TString_Unlock(TContentRequest_Fragment(request));
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	SLIM_ASSERT(element_name != slim_nil);
	is_equal = TString_IEqualCS(element_name, SLIM_T("object"));
	TString_Delete(element_name);
	if (!is_equal) {
		return SLIM_E_NOTFOUND;
	}

	info = ElementAttrsInfo_NewByOutline(pane, pix);
	if (info == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	need_delete_info = slim_true;

	if (!TBrowserLib_IsJADPlugin(self, info->fArgc, info->fArgn, info->fArgv)) {
		need_reply = slim_false;
		goto end;
	}

	need_reply = slim_true;

	declare_index = slim_find_plugin_attribute_index(info->fArgc, info->fArgn, SLIM_T("declare"));
	if (declare_index == -1) {
		need_reply = slim_false;
		goto end;
	}

	base_url = TNetDoc_BaseURL(TBrowserPane_NetDoc(pane));

	/* notify */
	SLIM_ASSERT(self->fState != BROWSERLIB_STATE_WAIT_REPLY);
	ret = TBrowserLib_NotifyJAMAttrsInfo(self, pane, base_url, info);
	if (ret != SLIM_E_NOMEM) {
		need_delete_info = slim_false;
		need_reply = slim_false;
	}

end:
	if (need_delete_info) {
		TElementAttrsInfo_Delete(info);
	}
	if (need_reply) {
		TBrowserReply_Initialize(&reply, self->fCmd);
		reply.uSetLocation.fDoRequestContent = slim_false;
		TBrowser_ReplyToCommand(browser, self->fCmd, &reply);
		TBrowserReply_Finalize(&reply);
	}
	return ret;
}

/*
 * return value: SLIM_E_OK
 *               SLIM_E_NOTFOUND
 */
static slim_int
TBrowserLib_HandleJADPlugin(TBrowserLib *self)
{
	TNSPlugin *nsplugin;
	TNSPlugin_Class *plugin_class;
	TNSPlugin_Instance *plugin_instance;
	TBrowser *browser;
	TBrowserPane *pane;
	TBrowserCommand_StartPlugin *cmd;
	TBrowserReply reply;
	TURLString base_url;
	TElementAttrsInfo *info;
	slim_pix instance_pix;
	slim_bool is_equal, need_reply;
	slim_char **argn, **argv;
	slim_int argc, declare_index;
	slim_int ret = SLIM_E_NOTFOUND;

	browser = TBrowserLib_Browser(self);
	cmd = &self->fCmd->u.StartPlugin;
	nsplugin = &browser->fNSPlugin;
	instance_pix = cmd->fInstancePix;
	pane = cmd->fPane;

	/* check whether this plugin is JAD or not */
	plugin_class = TNSPlugin_LockItem(nsplugin, cmd->fClassPix);
	if (plugin_class->fClassID == slim_nil) {
		TNSPlugin_UnlockItem(nsplugin, cmd->fClassPix);
		return SLIM_E_NOTFOUND;
	}
	is_equal = TString_EqualCS(plugin_class->fClassID, JAD_PLUGIN_CLASSID);
	TNSPlugin_UnlockItem(nsplugin, cmd->fClassPix);
	if (!is_equal) {
		return SLIM_E_NOTFOUND;
	}

	need_reply = slim_true;

	plugin_instance = TNSPlugin_LockItem(nsplugin, instance_pix);
	argc = plugin_instance->fArgc;
	argn = plugin_instance->fArgn;
	argv = plugin_instance->fArgv;

	declare_index = slim_find_plugin_attribute_index(argc, argn, SLIM_T("declare"));
	if (declare_index != -1) {
		goto end;
	}

	base_url = TNetDoc_BaseURL(TBrowserPane_NetDoc(pane));

	/* notify */
	SLIM_ASSERT(self->fState != BROWSERLIB_STATE_WAIT_REPLY);
	info = ElementAttrsInfo_NewByAttrsInfo(pane, argc, argn, argv);
	if (info == slim_nil) {
		goto end;
	}

	ret = TBrowserLib_NotifyJAMAttrsInfo(self, pane, base_url, info);
	if (ret == SLIM_E_NOMEM) {
		TElementAttrsInfo_Delete(info);
	} else {
		need_reply = slim_false;
	}

end:
	TNSPlugin_UnlockItem(nsplugin, instance_pix);
	if (need_reply) {
		/* stop plugin */
		TBrowserReply_Initialize(&reply, self->fCmd);
		reply.uStartPlugin.fAllowStart = slim_false;
		TBrowser_ReplyToCommand(browser, self->fCmd, &reply);
		TBrowserReply_Finalize(&reply);
	}

	return ret;
}

SLIM_API void
TBrowserLib_ReplyNotifyJAMAttrsInfo(TBrowserLib *self)
{
	TBrowserReply reply;
	TJAMAttrsInfo *info;

	SLIM_ASSERT(self->fState == BROWSERLIB_STATE_WAIT_REPLY);
	TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_JAMATTRSINFO); /* TODO:error handling */

	info = &self->fJAMAttrsInfo;
	TElementAttrsInfo_Delete(info->fObjectAttrsInfo);
	slim_memory_free(info->fBaseURL);
	slim_memset(info, 0, sizeof(TJAMAttrsInfo));

	TBrowserReply_Initialize(&reply, self->fCmd);
	switch (self->fCmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		reply.uStartPlugin.fAllowStart = slim_false;
		break;
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		reply.uSetLocation.fDoRequestContent = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	TBrowser_ReplyToCommand(TBrowserLib_Browser(self), self->fCmd, &reply);
	TBrowserReply_Finalize(&reply);
}
#endif /* BROWSERLIB_CONFIG_USE_JAD */

slim_int 
TBrowserLib_ProcessSetLocation(TBrowserLib *self)
{
	TBrowserCommand_SetLocation *cmd = &self->fCmd->u.SetLocation;
	TBrowserReply *reply = &self->fCmdReply;
	TBrowserLibReply *lib_reply;
	TBrowserWindow *bw = cmd->fBrowserPane->fBrowserWindow;
	TBrowserPane *pane = cmd->fBrowserPane;
	TBrowserLibWindow *libWindow = TBrowserLib_FindLibWindow(self, bw);
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *s;
	slim_int connect;
	slim_int subtype = BROWSERLIB_EXSCHEME_SUBTYPE_OTHER;
#ifdef BROWSERLIB_CONFIG_USE_JAD
	slim_int ret;
#endif

	lib_reply= TBrowserLib_Reply(self);

	/* Call TBrowserLib_CreateVisitedPageThumbnail() just for this case. */
	/* In the case of SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW, */
	/* it will be called by TBrowserLib_DeleteBrowserWindow() */
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL	
	if (!bw) {
		return SLIM_E_GENERIC;
	}
#endif
	if (pane == TBrowserWindow_RootPane(bw)) {
		TBrowserLib_CreateVisitedPageThumbnail(self, bw, slim_true);
	}

#ifdef BROWSERLIB_CONFIG_USE_JAD
	ret = TBrowserLib_HandleJAD(self);
	switch (ret) {
	default:
		SLIM_ASSERT(0);
		/* fall through */
	case SLIM_E_NOTFOUND:
	case SLIM_E_NOMEM:
		break;
	case SLIM_E_OK:
	case SLIM_E_IOSLEEP:
		return ret;
	}
#endif

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
	TBrowserLib_MemoryCrisisRecoveryInfo_UpdateInfo(self, cmd);
#endif
	if (SLIM_E_OK != TBrowserLib_PrepareRetryRequest(self, &cmd->fContentRequest, cmd->fSrcPane, cmd->fBrowserPane)) {
#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
		TBrowserLib_MemoryCrisisRecoveryInfo_SetSafePage(self, cmd, slim_false);
#endif
		return SLIM_E_GENERIC;
	}

	/* Max Refresh Check */
	self->fContentRequest = &cmd->fContentRequest;
	if ( ( TContentRequest_By( self->fContentRequest ) & SLIM_CONTENT_BY_REFRESH )
		&& ( self->fMaxRefresh >= 0 ) ){

		if ( libWindow->fCountRefresh >= self->fMaxRefresh ) {
			/* META Refresh制限数を越えたことを通知する */
			reply->uSetLocation.fDoRequestContent = slim_false;
			TBrowserLib_NotifyError( 
				self, 
				bw, 
				cmd->fBrowserPane, 
				SLIM_BROWSER_ERROR_TYPE_WINDOW,
				BROWSERLIB_ERROR_MAXREFRESH, 
				TContentRequest_URL( self->fContentRequest ) );
			
			TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_HTTP_PROGRESS, slim_false);
			TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_LOADING, slim_false);
			TBrowserLib_NotifyStateChange(self, bw, BROWSERLIB_STATECHANGE_FORMATTING, slim_false);
			if (bw) {
				TBrowserPane *pane = TBrowserWindow_FocusedPane(bw);
				TBrowserLib_PaneUpdateUIGuidance(self, pane);
				if ( TBrowserLib_WindowIsImageSaveMode(self,bw,pane) != slim_false )
					TBrowserLib_WindowSetImageSaveMode(self,bw,pane,BROWSERLIB_IMAGESAVE_CMD_EXIT);
			}
			return SLIM_E_OK;
		}
		TBrowserLibWindow_RefreshCountInc( libWindow );
	} 
	else {
		TBrowserLibWindow_RefreshCountReset( libWindow );
	}
	/* objectタグのparam要素引き継ぎ*/
	if(TBrowserLib_Function_IsKeepObjectElement(self)){
		TBrowserLib_Function_KeepObjectElement(self,bw);
	}

	/* check scheme */
	s = TURLString_Lock(TContentRequest_URL(self->fContentRequest));
	slim_split_url_ss(
		s, 
		TURLString_Length(TContentRequest_URL(self->fContentRequest)), 
		ss);
	/* httpスキーム */
	if (slim_ss_istreq_cs(
			ss[SLIM_SPLITURL_SCHEME].s, 
			ss[SLIM_SPLITURL_SCHEME].len, 
			SLIM_T(BROWSERLIB_SCHEME_HTTPS))) {
		/* https: Scheme */
		TURLString_Unlock(TContentRequest_URL(self->fContentRequest));
		reply->uSetLocation.fDoRequestContent = slim_true;
	/* https スキーム */
	} else 	if (slim_ss_istreq_cs(
			ss[SLIM_SPLITURL_SCHEME].s, 
			ss[SLIM_SPLITURL_SCHEME].len, 
			SLIM_T(BROWSERLIB_SCHEME_HTTP))) {
		/* http: Scheme */
		TURLString_Unlock(TContentRequest_URL(self->fContentRequest));
		reply->uSetLocation.fDoRequestContent = slim_true;
	/* mailto スキーム */
	} else {
		/* Other Scheme */
		TURLString_Unlock(TContentRequest_URL(self->fContentRequest));
		if(self->fCmd->fSubType == SLIM_BRWCMD_SUBTYPE_BY_SRCANCHOR){
			subtype = BROWSERLIB_EXSCHEME_SUBTYPE_SRCANCHOR;
		}
		else if(self->fCmd->fSubType == SLIM_BRWCMD_SUBTYPE_BY_FORMSUBMIT){
			subtype = BROWSERLIB_EXSCHEME_SUBTYPE_FORMSUBMIT;
		}
		TBrowserLib_Function_RequestExScheme(
			self,
			bw,
			cmd->fBrowserPane,
			TContentRequest_URL(self->fContentRequest),
			TContentRequest_By( self->fContentRequest ),
			subtype);
		return SLIM_E_OK;
/*		reply->uSetLocation.fDoRequestContent = slim_false;*/
	}
	if (reply->uSetLocation.fDoRequestContent) {
		/*本当に接続が必要か確認*/
		connect = TBrowserLib_Function_NeedConnection(self,bw,self->fContentRequest);
		TBrowserLibRequestConnection_Init(&lib_reply->u.RequestConnection,libWindow,&cmd->fBrowserPane->fNextContent);
		TBrowserLib_RequestConnection(
			self,
			bw,
			cmd->fBrowserPane,
			cmd->fSrcPane ? BROWSERLIB_EVENTTYPE_ANCHOR : BROWSERLIB_EVENTTYPE_USER,
			TContentRequest_By(self->fContentRequest),
			TContentRequest_URL(self->fContentRequest),
			connect,
			self->fContentRequest->fMethod,
			0,
			slim_nil);
	} else {
		TBrowser_ReplyToCommand(TBrowserLib_Browser(self), self->fCmd, &self->fCmdReply);
	}
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void 
TBrowserLib_ProcessWMLSAlertDialog(TBrowserLib *self)
{
	TBrowserCommand_WMLSAlertDialog *cmd = &self->fCmd->u.WMLSAlertDialog;
	TBrowserLib_RequestWMLSAlert(self,cmd->fMessage);
}

void 
TBrowserLib_ProcessWMLSConfirmDialog(TBrowserLib *self)
{
	TBrowserCommand_WMLSConfirmDialog *cmd = &self->fCmd->u.WMLSConfirmDialog;
	TBrowserLib_RequestWMLSConfirm(self,cmd->fMessage);
}

void 
TBrowserLib_ProcessWMLSPromptDialog(TBrowserLib *self)
{
	TBrowserCommand_WMLSPromptDialog *cmd = &self->fCmd->u.WMLSPromptDialog;
	TBrowserLib_RequestWMLSPrompt(self,cmd->fMessage,cmd->fValue);
}
#endif

void 
TBrowserLib_ProcessNotifyFrameSet(TBrowserLib *self)
{
	TBrowserCommand_FrameSetState *cmd = &self->fCmd->u.FrameSetState;
	TBrowserLib_NotifyFrameSetState(self,cmd->fWindow,cmd->fPane,cmd->fState);
}

void
TBrowserLib_ProcessConnectDialog(TBrowserLib *self)
{
	TBrowserCommand_ConnectDialog *cmd = &self->fCmd->u.ConnectDialog;
	TBrowserLib_RequestSendHTTPRequest(self, cmd->fURL, cmd->fMethod, TBrowserCommand_ConnectDialog_IsReposting(cmd),cmd->fPostData);
}

void
TBrowserLib_ProcessNotifyChangeBrowsingMode(TBrowserLib *self)
{
	TBrowserCommand_BrowsingMode *cmd = &self->fCmd->u.BrowsingMode;
	TBrowserLib_NotifyChangeBrowsingMode(self,cmd->fWindow);
}

void 
TBrowserLib_ProcessNotifyContentState(TBrowserLib *self)
{
	TBrowserCommand_ContentState *cmd = &self->fCmd->u.ContentState;
	TBrowserLib_NotifyContentState(self,cmd->fWindow,cmd->fPane,cmd->fURL,cmd->fState);
}

void 
TBrowserLib_ProcessNotifyStreamState(TBrowserLib *self)
{
	TBrowserCommand_StreamState *cmd = &self->fCmd->u.StreamState;
	TBrowserLib_NotifyStreamState(self,cmd->fWindow,cmd->fURL,cmd->fState);
}

/* 構造体設定 API */
void
TBrowserLib_RequestConnection(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane,
	slim_int in_eventtype,
	slim_int in_by, 
	TURLString in_url,
	slim_bool in_connect,
	slim_int in_method,
	slim_int in_requests,
	TBrowserLibRequestConnectionPaneList *in_list)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TBrowserLibReply* reply;
#endif
	TBrowserLibRequestConnection request;

	slim_memset(&request, 0, sizeof(TBrowserLibRequestConnection));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_CONNECTION);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	reply = TBrowserLib_Reply(self);
#else
	TBrowserLib_Reply(self);
#endif

	request.fBy = in_by;
	request.fConnect = in_connect;
	request.fMethod = in_method;
	request.fPane = in_pane;
	if(in_url)
		request.fURL = TURLString_Lock(in_url);
	request.fWindow = in_window;
	request.fEventType = in_eventtype;
	request.fPaneList = in_list;
	request.fPaneListLength = in_requests;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestConnectionProc(self, &request);

	if(in_url)
		TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

static slim_bool
TBrowserCommand_IsMatchedWithMemoryError(TBrowserCommand *self, slim_opaque in_arg)
{
	slim_int code;

	code = (slim_int)in_arg;
	return ((self->fCommandID == SLIM_BRCOMMAND_NOTIFY_ERROR)
		&& (self->u.Error.fErrorCode == code));
}

static void
TBrowserLib_ZapNotifyMemoryError(TBrowserLib *self, slim_int in_code)
{
	TBRCmdMatchParam param;

	param.fType = SLIM_BRCMD_MATCH_CALLBACK;
	param.u.Callback.fProc = TBrowserCommand_IsMatchedWithMemoryError;
	param.u.Callback.fArg = (slim_opaque)in_code;
	TBrowser_ZapCommandsByParam(TBrowserLib_Browser(self), &param);
}

void 
TBrowserLib_NotifyError(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	slim_int in_type,
	slim_int in_code,
	TURLString in_url)
{
	TBrowserLibNotifyError notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyError));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_ERROR);

	notify.fCode = in_code;
	notify.fPane = in_pane;
	notify.fType = in_type;
	if(in_url)
		notify.fURL = TURLString_Lock(in_url);
	notify.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);

	switch (in_code) {
	case SLIM_BROWSER_ERROR_NOMEMORY:
		TBrowserLib_ZapNotifyMemoryError(self, SLIM_BROWSER_ERROR_NOMEMORY);
		TBrowserLib_ZapNotifyMemoryError(self, SLIM_BROWSER_ERROR_NOMEMORY_IMAGE);
#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
		TBrowserLib_MemoryCrisisRecoveryInfo_SetMemoryCrisisOccurred(self, in_window, slim_true);
		/* there is recovered memory which will be freed */
		self->fMemoryCrisisReserveContext.fIsMemoryCrisisRecovered = (self->fMemoryCrisisReserveContext.fMemoryCrisisReserve != slim_nil);
		TBrowserLib_MemoryCrisisWindowAbort(self, in_window);
#endif
		break;
	case SLIM_BROWSER_ERROR_NOMEMORY_IMAGE:
		TBrowserLib_ZapNotifyMemoryError(self, SLIM_BROWSER_ERROR_NOMEMORY_IMAGE);
		 break;
	default:
		break;
	}

	TBrowserLib_NotifyErrorProc(self,&notify);

	if(in_url)
		TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

slim_int
TBrowserLib_NotifyStateChange(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int in_type, 
	slim_bool in_value)
{
	slim_int old;
	slim_int *sc;
	slim_bool ret;
	TBrowserLibWindow *libwin;

	TBrowserLibNotifyStateChange notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyStateChange));
	notify.fType = in_type;
	notify.fValue = in_value;
	notify.fWindow = in_window;
	libwin = TBrowserLib_FindLibWindow(self,in_window);
	if(!libwin){
		return slim_false;
	}

	sc = &libwin->fStateChange;
	old = *sc;

	if (in_value) {
		ret = (old & (1 << in_type)) ? slim_true : slim_false;
		*sc |= (1 << in_type);
		if (old & (1 << in_type))
			/* nop */;
		else {
			TBrowserLib_NotifyStateChangeProc(self, &notify);
		}
	} else {
		ret = (old & (1 << in_type)) ? slim_true : slim_false;
		*sc &= ~(1 << in_type);
		if (old & (1 << in_type)) {
			TBrowserLib_NotifyStateChangeProc(self, &notify);
		} else
			/* nop */;
	}
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	if(in_type == BROWSERLIB_STATECHANGE_LOADING){
		if(in_value)
			TBrowser_PlateVP_WindowSetAppState(TBrowserLib_Browser(self), in_window, SLIM_BROWSER_PLATE_VP_APP_STATE_LODING);
		else
			TBrowser_PlateVP_WindowSetAppState(TBrowserLib_Browser(self), in_window, SLIM_BROWSER_PLATE_VP_APP_STATE_NONE);
	}
#endif
	return ret;
}

void
TBrowserLib_NotifyContentError(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	slim_int in_code,
	slim_int in_status,
	slim_int in_by,
	TURLString in_url,
	slim_int in_method,
	slim_int in_inclusion)
{
	TBrowserLibNotifyContentError notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyContentError));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_CONTENTERROR);

	notify.fBy = in_by;
	notify.fCode = in_code;
	notify.fInclusion = in_inclusion;
	notify.fMethod = in_method;
	notify.fPane = in_pane;
	notify.fWindow = in_window;
	notify.fStatus = in_status;
	if(in_url)
		notify.fURL = TURLString_Lock(in_url);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyContentErrorProc(self,&notify);
	
	if(in_url)
		TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_Helper(TBrowserLib *self, slim_pix in_helperpix)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TStreamContent content;*/
#else
	TStreamContent content;
#endif
	TBrowserLibHelper helper;
	TBrowserLibDownloadInfo info;
	TBrowser* browser = TBrowserLib_Browser(self);
	slim_memset(&helper, 0, sizeof(TBrowserLibHelper));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_HELPER);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	THelperApp_StreamContent(&browser->fHelperApp, in_helperpix);
#else
	content = THelperApp_StreamContent(&browser->fHelperApp, in_helperpix);
#endif
	TBrowserLib_MakeDownloadInfo(self,0,in_helperpix,&info);
	TBrowserLib_DownloadParam(self,&info,&helper.fDownloadInfo);
	
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_HelperProc(self,&helper);

	TBrowserLib_TidyDownloadParamInfo(self,&helper.fDownloadInfo);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_HelperData(
	TBrowserLib *self, 
	TBrowserLibDownloadInfo* in_info,
	slim_int in_len,
	TStreamContent in_content)
{
	TBrowserLibHelperData helper;
#if SLIM_CORE_CURRENT_VERSION > SLIM_CORE_VERSION_3_4_SP003
	iTStreamContent *icontent = slim_nil;
	iTContentSpec *ispec = slim_nil;
	iTHTTPChannel *iself = slim_nil;
#endif
	slim_byte *ptr;
	slim_int len;
	slim_memset(&helper, 0, sizeof(TBrowserLibHelperData));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_HELPER_DATA);

	len = in_len;
	ptr = TStreamContent_LockData(in_content);
	in_info->fIsLockd = slim_true;
	if (!in_info->fHelperDownloadConsume) {
		ptr += in_info->fRcv;
		len -= in_info->fRcv;
	}
	helper.fData = ptr;
	helper.fId = in_info->fId;
	helper.fLen = len;
	helper.fReceivedLength = -1;
#if SLIM_CORE_CURRENT_VERSION > SLIM_CORE_VERSION_3_4_SP003
	icontent = TStreamContent_Lock(in_content);
	ispec = TContentSpec_Lock(icontent->fContentSpec);
	if (ispec->fContentChannel) {
		iself = THTTPChannel_Lock((THTTPChannel)ispec->fContentChannel);
		helper.fReceivedLength = iself->fBytesRecv;
		THTTPChannel_Unlock((THTTPChannel)ispec->fContentChannel);
	}
	TContentSpec_Unlock(icontent->fContentSpec);
	TStreamContent_Unlock(in_content);
#endif

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_HelperDataProc(self,&helper);

	if(in_info->fIsLockd){
		TStreamContent_UnlockData(in_content);
		in_info->fIsLockd = slim_false;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_HelperDone(TBrowserLib *self, TBrowserLibDownloadInfo* in_info, TStreamContent in_content)
{
	TBrowserLibHelperDone helper;	
	slim_memset(&helper, 0, sizeof(TBrowserLibHelperDone));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_HELPER_DONE);

	helper.fId = in_info->fId;
	if(TStreamContent_IsAbort(in_content) || in_info->fAborted){
		/* Abrot */
		helper.fCode = SLIM_CONTENT_E_ABORT;
	}
	else if(TStreamContent_IsError(in_content)){
		helper.fCode = TStreamContent_ErrorCode(in_content);
	}
	else{
		helper.fCompleted = TStreamContent_IsComplete(in_content);
		if(helper.fCompleted){
			helper.fCode = TStreamContent_StatusCode(in_content);
		}
	}
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_HelperDoneProc(self,&helper);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestHistoryBackForwConfirm(TBrowserLib *self, TBrowserWindow* in_window, TURLString in_url)
{
	TBrowserLibRequestHistoryBackForwConfirm request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestHistoryBackForwConfirm));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_HISTORY_BACK_FORW_CONFIRM);
	request.fURL = TURLString_Lock(in_url);
	request.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestHistoryBackForwConfirmProc(self,&request);

	TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestCookieConfirm(
	TBrowserLib *self,
	THTTPCookies *in_cookies,
	TURLString in_url,
	TString in_cookie_string)
{
	TBrowserLibRequestCookieConfirm request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestCookieConfirm));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_COOKIE_CONFIRM);

	request.fCookies = in_cookies;
	request.fCookieString = TString_Lock(in_cookie_string);
	request.fURL = TURLString_Lock(in_url);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestCookieConfirmProc(self,&request);

	TURLString_Unlock(in_url);
	TString_Unlock(in_cookie_string);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_RequestRedirectConfirm(
	TBrowserLib *self, 
	TURLString in_url, 
	TURLString in_new_url, 
	slim_int in_status, 
	slim_bool in_inclusion,
	slim_int in_method)
{
	TBrowserLibRequestRedirectConfirm request;
	TBrowserLibReplyRequestRedirect* reply = &TBrowserLib_Reply(self)->u.RequestRedirect;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestRedirectConfirm));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_REDIRECT_CONFIRM);

	request.fInclusion = in_inclusion;
	request.fMethod = in_method;
	request.fStatus = in_status;

	if(TBrowserLibReplyRequestRedirect_Init(reply,in_new_url,in_url)){
		SLIM_ASSERT(!TBrowserLib_RedirectURL(self));
		TBrowserLib_SetRedirectURL(self, in_new_url);

		request.fNewURL = TURLString_Lock(reply->fNewURL);
		request.fURL = TURLString_Lock(reply->fURL);
		TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
		TBrowserLib_RequestRedirectConfirmProc(self,&request);
		TURLString_Unlock(reply->fNewURL);
		TURLString_Unlock(reply->fURL);
		TBrowserLibReplyRequestRedirect_Tidy(reply);
	}
	else{
		TBrowserLib_ReplyRequestRedirectConfirm(self,slim_false,SLIM_HTTP_METHOD_GET);
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_RequestPost(TBrowserLib *self, TURLString in_url ,TPostData in_postdata)
{
	TBrowserLibRequestRequestPost request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestRequestPost));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_POST);

	request.fPostdata = in_postdata;
	request.fURL = TURLString_Lock(in_url);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestPostProc(self,&request);

	TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

static slim_int
TBrowserLib_AuthCount(TBrowserLib *self, slim_int *out_auth_count)
{
	TBrowserCommand_AuthDialog *cmd;
	iTHTTPChannel* http_channel;

	if (out_auth_count == slim_nil) {
		return SLIM_E_INVAL;
	}

	*out_auth_count = 0;

	if (self->fCmd == slim_nil || self->fCmd->fCommandID != SLIM_BRCOMMAND_QUERY_AUTH_DIALOG) {
		return SLIM_E_INVAL;
	}

	cmd = &self->fCmd->u.AuthDialog;

	if (cmd->fHTTPChannel == slim_nil) {
		return SLIM_E_GENERIC;
	}

	http_channel = THTTPChannel_Locate(cmd->fHTTPChannel);

	if (http_channel->fContentSpec == slim_nil) {
		THTTPChannel_Unlocate(cmd->fHTTPChannel);
		return SLIM_E_GENERIC;
	}
	*out_auth_count = TContentSpec_Locate(http_channel->fContentSpec)->fPageAuthCount;
	TContentSpec_Unlocate(http_channel->fContentSpec);
	THTTPChannel_Unlocate(cmd->fHTTPChannel);

	return SLIM_E_OK;
}

void 
TBrowserLib_RequestAuth(
	TBrowserLib *self,
	TString in_realm,
	TURLString in_url,
	TString in_user,
	TString in_pass,
	slim_int in_target,
	slim_int in_type,
	TString in_challenge)
{
	TBrowserLibRequestAuth request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestAuth));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_AUTH);
	request.fType = in_type; 
	request.fTarget = in_target;
	request.fURL = TURLString_Lock(in_url);
	if(in_pass)
		request.fPass = TString_Lock(in_pass);
	if(in_realm)
		request.fRealm = TString_Lock(in_realm);
	if(in_user)
		request.fUser = TString_Lock(in_user);
	if(in_challenge)
		request.fChallenge = TString_Lock(in_challenge);
	if (TBrowserLib_AuthCount(self, &request.fCount) != SLIM_E_OK) {
		SLIM_ASSERT(slim_false);
	}
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestAuthProc(self,&request);

	TURLString_Unlock(in_url);
	if(in_pass)
		TString_Unlock(in_pass);
	if(in_realm)
		TString_Unlock(in_realm);
	if(in_user)
		TString_Unlock(in_user);
	if(in_challenge)
		TString_Unlock(in_challenge);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestServerCertConfirm(TBrowserLib *self, slim_int in_verify_result, TCertList in_cert_list)
{
	TBrowserLibRequestServerCertConfirm request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestServerCertConfirm));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_SERVER_CERT_CONFIRM);
	
	request.fCertList = in_cert_list;
	request.fVerifyResult = in_verify_result;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestServerCertConfirmProc(self,&request);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestClientCertSelect(TBrowserLib *self, TClientCertList in_cert_list)
{
	TBrowserLibRequestClientCertSelect request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestClientCertSelect));
	TBrowserLib_ReplyCheckInit(self,BROWSERLIB_REPLY_REQUEST_CLIENT_CERT_SELECT);
	
	request.fCertList= in_cert_list;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestClientCertSelectProc(self,&request);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
void
TBrowserLib_RequestStartScript(TBrowserLib *self, TBrowserPane *in_pane)
{
	TBrowserLibRequestStartScript request;

	slim_memset(&request, 0, sizeof(request));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_START_SCRIPT);
	request.fPane = in_pane;
	TBrowserLib_ReplySetStatus(self, BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestStartScriptProc(self, &request);
	TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_CALLBACK_END);
}
#endif

void
TBrowserLib_RequestJSAlert(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	TDOMBind *in_bind,
	TString in_message,
	TInvokerInfo in_invokerinfo)
{
	TBrowserLibRequestJSAlert request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestJSAlert));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_JS_ALERT);

	request.fBind = in_bind;
	request.fInvokerinfo = in_invokerinfo;
	request.fMessage = TString_Lock(in_message);
	request.fPane = in_pane;
	request.fWindow = in_window;
	
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestJSAlertProc(self,&request);
	
	TString_Unlock(in_message);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestJSConfirm(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	TDOMBind *in_bind,
	TString in_message,
	TInvokerInfo in_invokerinfo)
{
	TBrowserLibRequestJSConfirm request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestJSConfirm));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_JS_CONFIRM);

	request.fBind = in_bind;
	request.fInvokerinfo = in_invokerinfo;
	request.fMessage = TString_Lock(in_message);
	request.fPane = in_pane;
	request.fWindow = in_window;
	
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestJSConfirmProc(self,&request);
	
	TString_Unlock(in_message);	
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestJSPrompt(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	TDOMBind *in_bind,
	TString in_message,
	TString in_value,
	TInvokerInfo in_invokerinfo)
{
	TBrowserLibRequestJSPrompt request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestJSPrompt));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_JS_PROMPT);

	request.fBind = in_bind;
	request.fValue = TString_Lock(in_value);
	request.fMessage = TString_Lock(in_message);
	request.fPane = in_pane;
	request.fWindow = in_window;
	request.fInvokerinfo = in_invokerinfo;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestJSPromptProc(self,&request);
	
	TString_Unlock(in_message);	
	TString_Unlock(in_value);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

#ifdef SLIM_CONFIG_DOM
void 
TBrowserLib_RequestJSTimeout(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane)
{
	TBrowserLibRequestJSTimeout request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestJSTimeout));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_JS_TIMEOUT);

	request.fPane = in_pane;
	request.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestJSTimeoutProc(self,&request);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}
#endif

void 
TBrowserLib_RequestOpenWindow(
	TBrowserLib *self,
	TBrowserPane *in_srcpane,
	TFixedString in_targetname,
	TFixedString in_feature,
	slim_int in_by,
	slim_bool in_withrequest,
	TContentRequest in_contentrequest,
	TInvokerInfo in_invokerinfo,
	TDOMBind *in_bind,
	slim_bool in_unwanted_popup)
{
	TBrowserLibReplyRequestOpenWindow* reply = &TBrowserLib_Reply(self)->u.RequestOpenWindow;
	TBrowserLibRequestOpenWindow request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestOpenWindow));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_OPEN_WINDOW);

	request.fBind = in_bind;
	request.fBy = in_by;
	request.fContentrequest = in_contentrequest;
	request.fInvokerinfo = in_invokerinfo;
	request.fSrcpane = in_srcpane;
	request.fWithrequest = in_withrequest;
	request.fIsUnwantedPopup = in_unwanted_popup;
	if(TBrowserLibReplyRequestOpenWindow_Init(reply,in_targetname,in_feature)){
		if(reply->fFeature)
			request.fFeature = TFixedString_Lock(reply->fFeature);
		if(reply->fTargetname)
			request.fTargetname = TFixedString_Lock(reply->fTargetname);
		TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
		TBrowserLib_RequestOpenWindowProc(self,&request);
		if(reply->fFeature)
			TFixedString_Unlock(reply->fFeature);
		if(reply->fTargetname)
			TFixedString_Unlock(reply->fTargetname);
		TBrowserLibReplyRequestOpenWindow_Tidy(reply);
	}
	else{
		TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
		TBrowserLib_ReplyRequestOpenWindow(self, slim_nil, slim_false);
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_RequestCloseWindow(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_srcpane,
	slim_int in_by,
	TInvokerInfo in_invokerinfo)
{
	TBrowserLibRequestCloseWindow request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestCloseWindow));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_CLOSE_WINDOW);

	request.fBy = in_by;
	request.fInvokerinfo = in_invokerinfo;
	request.fSrcpane = in_srcpane;
	request.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestCloseWindowProc(self,&request);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_RequestDeleteWindow(TBrowserLib *self, TAWSWindow in_awswindow, TBrowserWindow *in_window)
{
	TBrowserLibRequestDeleteWindow request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestDeleteWindow));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_DELETE_WINDOW);
	
	request.fAwswindow = in_awswindow;
	request.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestDeleteWindowProc(self,&request);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

#ifdef SLIM_CONFIG_USE_WML
void 
TBrowserLib_NotifyWMLError(
	TBrowserLib *self, 
	TURLString in_url,
	TURLString in_referer,
	TString in_domain,
	TString in_path,
	TString in_message,
	slim_int in_subtype)
{
	TBrowserLibNotifyWMLError notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyWMLError));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_WMLERROR);

	notify.fSubtype = in_subtype;
	switch (in_subtype) {
	case SLIM_WML_E_ACCESS_DENIED:
		notify.fURL = TURLString_Lock(in_url);
		notify.fReferrer = TURLString_Lock(in_referer);
		notify.fDomain = TString_Lock(in_domain);
		notify.fPath = TString_Lock(in_path);
		break;
	case SLIM_WML_E_INVALID_VARREF:
		notify.fMessage = TString_Lock(in_message);
		break;
	case SLIM_WML_E_LOOP:
		break;
	default:
		SLIM_ASSERT(slim_false);
		TBrowserCommand_Abort(self->fCmd);
		TBrowserCommand_Finalize(self->fCmd);
		break;
	}

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyWMLErrorProc(self,&notify);

	switch (in_subtype) {
	case SLIM_WML_E_ACCESS_DENIED:
		TURLString_Unlock(in_url);
		TURLString_Unlock(in_referer);
		TString_Unlock(in_domain);
		TString_Unlock(in_path);
		break;
	case SLIM_WML_E_INVALID_VARREF:
		TString_Unlock(in_message);
		break;
	case SLIM_WML_E_LOOP:
	default:
		break;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}
#endif

void 
TBrowserLib_NotifyInputFormatError(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	TString in_format, 
	TString in_value)
{
	TBrowserLibNotifyInputFormatError notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyInputFormatError));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_INPUTFORMATERROR);

	notify.fFormat = TString_Lock(in_format);
	notify.fValue = TString_Lock(in_value);
	notify.fPane = in_pane;
	notify.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyInputFormatErrorProc(self,&notify);

	TString_Unlock(in_format);
	TString_Unlock(in_value);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_NotifyXMLSAXError(TBrowserLib *self, TSAXParseException *in_exception)
{
	TBrowserLibNotifyXMLSAXError notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyXMLSAXError));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_XMLSAXERROR);

	notify.fException = in_exception;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyXMLSAXErrorProc(self,&notify);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_RequestExScheme(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	TURLString in_url,
	slim_int in_by,
	slim_int in_subtype)
{
	TBrowserLibRequestExScheme request;
	TURLString url;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int ret, url_len;
#else
	slim_int url_len;
#endif
	TContentClass *content_class;

	content_class = &self->fBrowser->fContentClass;

	slim_memset(&request, 0, sizeof(TBrowserLibRequestExScheme));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_EX_SCHEME_REQUEST);

	if (in_pane == slim_nil) {
		if (in_window != slim_nil) {
			request.fPane = TBrowserWindow_RootPane(in_window);
		}
	} else{
		request.fPane = in_pane;
	}
	url = URLString_NewUS(in_url);
	SLIM_ASSERT(url != slim_nil);
	request.fSubtype = in_subtype;
	request.fWindow = in_window;
	request.fURL = TURLString_Lock(url);
	url_len = TURLString_Length(url);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	if (self->fIsJSSchemeEnabled &&
		slim_ss_iprefix_ss(request.fURL, url_len, SLIM_TKNAM_SCHEME_javascript_, SLIM_TKLEN_SCHEME_javascript_)) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		ret = TBrowserLib_ReplyRequestExScheme(self, slim_false);
		SLIM_ASSERT(ret == SLIM_E_OK);
#else
		TBrowserLib_ReplyRequestExScheme(self, slim_false);
#endif
	} else if (Content_ChannelClass(content_class, slim_nil, SLIM_URL_SCHEME_FILEP) != slim_nil &&
		slim_ss_iprefix_ss(request.fURL, url_len, SLIM_TKNAM_SCHEME_file_, SLIM_TKLEN_SCHEME_file_)) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		ret = TBrowserLib_ReplyRequestExScheme(self, slim_false);
		SLIM_ASSERT(ret == SLIM_E_OK);
#else
		TBrowserLib_ReplyRequestExScheme(self, slim_false);
#endif
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	} else if (Content_ChannelClass(content_class, slim_nil, SLIM_URL_SCHEME_DVB) != slim_nil &&
		slim_ss_iprefix_ss(request.fURL, url_len, SLIM_TKNAM_SCHEME_dvb_, SLIM_TKLEN_SCHEME_dvb_)) {

		ret = TBrowserLib_ReplyRequestExScheme(self, slim_false);
		SLIM_ASSERT(ret == SLIM_E_OK);
#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/
	} else {
		TBrowserLib_RequestExSchemeProc(self,&request);
	}
	TURLString_Unlock(url);
	TURLString_Delete(url);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_NotifyUIGuidance(TBrowserLib *self,TBrowserLibWindow *in_libwindow)
{
	TBrowserLibNotifyUIGuidance notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyUIGuidance));
	notify.fValue = in_libwindow->fUIGuidance;
	notify.fWindow = in_libwindow->fBrowserWindow;

	TBrowserLib_NotifyUIGuidanceProc(self,&notify);
}

#ifdef BROWSERLIB_CONFIG_USE_DRM
void 
TBrowserLib_RequestGetMediaObject(TBrowserLib *self, TBrowserLibMediaObject *in_object)
{
	TBrowserLibRequestGetMediaObject request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestGetMediaObject));
	request.fObject = in_object;
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT);
	TBrowserLib_RequestGetMediaObjectProc(self,&request);
}

void 
TBrowserLib_RequestGetMediaObjectDetermine(TBrowserLib *self, TBrowserLibMediaObject *in_object)
{
	TBrowserLibRequestGetMediaObjectDetermine request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestGetMediaObjectDetermine));
	request.fObject = in_object;
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT_DETERMIN);
	TBrowserLib_RequestGetMediaObjectDeterminProc(self,&request);
}
#endif

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void 
TBrowserLib_RequestWMLSAlert(TBrowserLib *self, TString in_message)
{
	TBrowserLibRequestWMLSAlert request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestWMLSAlert));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_WMLS_ALERT);

	request.fMessage = TString_Lock(in_message);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestWMLSAlertProc(self,&request);

	TString_Unlock(in_message);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestWMLSConfirm(TBrowserLib *self, TString in_message)
{
	TBrowserLibRequestWMLSConfirm request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestWMLSConfirm));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_WMLS_CONFIRM);

	request.fMessage = TString_Lock(in_message);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestWMLSConfirmProc(self,&request);

	TString_Unlock(in_message);
	TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void 
TBrowserLib_RequestWMLSPrompt(TBrowserLib *self, TString  in_message, TString in_value)
{
	TBrowserLibRequestWMLSPrompt request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestWMLSPrompt));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_WMLS_PROMPT);

	request.fMessage = TString_Lock(in_message);
	request.fValue = TString_Lock(in_value);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestWMLSPromptProc(self,&request);

	TString_Unlock(in_message);
	TString_Unlock(in_value);
	TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

#endif

void 
TBrowserLib_NotifyPaneState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_state)
{
	TBrowserLibNotifyPaneState notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyPaneState));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_PANE_STATE);
	notify.fWindow = in_window;
	notify.fPane = in_pane;
	notify.fState = in_state;
	
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyPaneStateProc(self,&notify);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_NotifyWindowState(TBrowserLib *self,TBrowserWindow *in_window, slim_int in_state)
{
	TBrowserLibNotifyWindowState notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyWindowState));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_WINDOW_STATE);
	notify.fWindow = in_window;
	notify.fState = in_state;
	
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyWindowStateProc(self,&notify);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_NotifyFrameSetState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_state)
{
	TBrowserLibNotifyFrameSetState notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyFrameSetState));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_FRAMESET_STATE);

	notify.fWindow = in_window;
	notify.fPane = in_pane;
	notify.fState = in_state;
	
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyFrameSetStateProc(self,&notify);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_NotifyContentState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, TURLString in_url, slim_int in_state)
{
	TBrowserLibNotifyContentState notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyContentState));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_CONTENT_STATE);

	notify.fPane = in_pane;
	notify.fWindow = in_window;
	notify.fState = in_state;
	notify.fURL = TURLString_Lock(in_url);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyContentStateProc(self,&notify);

	TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_NotifyStreamState(TBrowserLib *self,TBrowserWindow *in_window, TURLString in_url, slim_int in_state)
{
	TBrowserLibNotifyStreamState notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyStreamState));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_STREAMSTATE);

	notify.fWindow = in_window;
	notify.fState = in_state;
	notify.fURL = TURLString_Lock(in_url);

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyStreamStateProc(self,&notify);

	TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_RequestSendHTTPRequest(TBrowserLib *self, TURLString in_url, slim_int in_method, slim_bool in_repost, TPostData in_post)
{
	TBrowserLibRequestSendHTTPRequest request;
	slim_memset(&request, 0, sizeof(TBrowserLibRequestSendHTTPRequest));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_REQUEST_SEND_HTTP_REQUEST);

	request.fMethod = in_method;
	request.fPostData = in_post;
	request.fURL = TURLString_Lock(in_url);
	request.fRePost = in_repost;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_RequestSendHTTPRequestProc(self,&request);

	TURLString_Unlock(in_url);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

void
TBrowserLib_NotifyChangeBrowsingMode(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserLibNotifyChangeBrowsingMode notify;
	slim_memset(&notify, 0, sizeof(TBrowserLibNotifyChangeBrowsingMode));
	TBrowserLib_ReplyCheckInit(self, BROWSERLIB_REPLY_NOTIFY_CHANGE_BROWSING_MODE);

	notify.fWindow = in_window;

	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS);
	TBrowserLib_NotifyChangeBrowsingModeProc(self,&notify);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
}

/* デフォルトコールバック関数 */

void 
TBrowserLib_DefaultNotifyError(TBrowserLib *self,TBrowserLibNotifyError *in_notify)
{
	TBrowserLib_ReplyNotifyError(self);
}

void 
TBrowserLib_DefaultNotifyContentError(TBrowserLib *self,TBrowserLibNotifyContentError *in_notify)
{
	TBrowserLib_ReplyNotifyContentError(self);
}

void 
TBrowserLib_DefaultNotifyStateChange(TBrowserLib *self,TBrowserLibNotifyStateChange *in_notify)
{
}

void
TBrowserLib_DefaultRequestConnection(TBrowserLib *self,TBrowserLibRequestConnection *in_request)
{
	TBrowserLib_ReplyRequestConnection(self, slim_false);
}

void
TBrowserLib_DefaultRequestExSchemeRequest(TBrowserLib *self,TBrowserLibRequestExScheme *in_notify)
{
	TBrowserLib_ReplyRequestExScheme(self,slim_true);
}

void 
TBrowserLib_DefaultRequestAuth(TBrowserLib *self,TBrowserLibRequestAuth *in_request)
{
	TBrowserLib_ReplyRequestAuth(self, slim_false, slim_nil, slim_nil,0,0);
}

void
TBrowserLib_DefaultRequestRedirectConfirm(TBrowserLib *self,TBrowserLibRequestRedirectConfirm *in_request)
{
	TBrowserLib_ReplyRequestRedirectConfirm(self, slim_false, in_request->fMethod);
}

void
TBrowserLib_DefaultRequestCookieConfirm(TBrowserLib *self,TBrowserLibRequestCookieConfirm *in_request)
{
	TBrowserLib_ReplyRequestCookieConfirm(self, slim_false);
}

void
TBrowserLib_DefaultRequestHistoryBackForwConfirm(TBrowserLib *self,TBrowserLibRequestHistoryBackForwConfirm *in_request)
{
	TBrowserLib_ReplyRequestHistoryBackForwConfirm(self, in_request->fWindow, slim_false);
}

void
TBrowserLib_DefaultRequestServerCertConfirm(TBrowserLib *self,TBrowserLibRequestServerCertConfirm *in_request)
{
	TBrowserLib_ReplyRequestServerCertConfirm(self, slim_false,slim_false);
}

void
TBrowserLib_DefaultRequestClientCertSelect(TBrowserLib *self,TBrowserLibRequestClientCertSelect *in_request)
{
	TBrowserLib_ReplyRequestClientCertSelect(self, 0);
}

void
TBrowserLib_DefaultRequestStartScript(TBrowserLib *self, TBrowserLibRequestStartScript *in_request)
{
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
	/*
	 * Inhibit to start script.
	 * It's initial value of TBrowserReply.
	 */
	TBrowserLib_ReplyRequestStartScript(self, slim_false);
#else
	SLIM_ASSERT(slim_false);
#endif
}

void
TBrowserLib_DefaultHelper(TBrowserLib *self,TBrowserLibHelper *in_request)
{
	TBrowserLib_ReplyHelper(self, -1);
}

void
TBrowserLib_DefaultRequestJSAlert(TBrowserLib *self,TBrowserLibRequestJSAlert *in_notify)
{
	TBrowserLib_ReplyRequestJSAlert(self);
}

void
TBrowserLib_DefaultRequestJSConfirm(TBrowserLib *self,TBrowserLibRequestJSConfirm *in_request)
{
	TBrowserLib_ReplyRequestJSConfirm(self,  slim_false);
}

void
TBrowserLib_DefaultRequestJSPrompt(TBrowserLib *self,TBrowserLibRequestJSPrompt *in_request)
{
	TBrowserLib_ReplyRequestJSPrompt(self, slim_false, slim_nil);
}

#ifdef SLIM_CONFIG_DOM
void
TBrowserLib_DefaultRequestJSTimeout(TBrowserLib *self,TBrowserLibRequestJSTimeout *in_request)
{
	TBrowserLib_ReplyRequestJSTimeout(self, SLIM_BRREPLY_JSTIMEOUT_CONTINUE_NOCHECK);
}
#endif

void 
TBrowserLib_DefaultRequestOpenWindow(TBrowserLib *self,TBrowserLibRequestOpenWindow *in_request)
{
	TBrowserLib_ReplyRequestOpenWindow(self, slim_nil, slim_false);
}

void
TBrowserLib_DefaultRequestCloseWindow(TBrowserLib *self,TBrowserLibRequestCloseWindow *in_request)
{
	TBrowserLib_ReplyRequestCloseWindow(self, slim_false);
}

void 
TBrowserLib_DefaultRequestDeleteWindow(TBrowserLib *self,TBrowserLibRequestDeleteWindow *in_request)
{
	TBrowserLib_ReplyRequestDeleteWindow(self);
}

#ifdef SLIM_CONFIG_USE_WML
void 
TBrowserLib_DefaultNotifyWMLError(TBrowserLib *self,TBrowserLibNotifyWMLError *in_notify)
{
	TBrowserLib_ReplyNotifyWMLError(self);
}
#endif

void
TBrowserLib_DefaultNotifyInputFormatError(TBrowserLib *self,TBrowserLibNotifyInputFormatError *in_notify)
{
	TBrowserLib_ReplyNotifyInputFormatError(self);
}

void 
TBrowserLib_DefaultNotifyXMLSAXError(TBrowserLib *self,TBrowserLibNotifyXMLSAXError *in_notify)
{
	TBrowserLib_ReplyNotifyXMLSAXError(self);
}

void 
TBrowserLib_DefaultRequestPost(TBrowserLib *self,TBrowserLibRequestRequestPost *in_request)
{
	TBrowserLib_ReplyRequestPost(self, slim_false);
}

#ifdef BROWSERLIB_CONFIG_USE_DRM
void
TBrowserLib_DefaultRequestGetMediaObject(TBrowserLib *self,TBrowserLibRequestGetMediaObject *in_request)
{
	TBrowserLib_ReplyRequestGetMediaObject(self, in_request->fObject, slim_nil, 0, 0, 0);
}

void
TBrowserLib_DefaultRequestGetMediaObjectDetermine(TBrowserLib *self,TBrowserLibRequestGetMediaObjectDetermine *in_request)
{
	TBrowserLib_ReplyRequestGetMediaObjectDetermine(self, in_request->fObject, SLIM_E_NOTFOUND, 0, 0, 0, 0);
}
#endif

void 
TBrowserLib_DefaultNotifyContentState(TBrowserLib *self,TBrowserLibNotifyContentState *in_notify)
{
	TBrowserLib_ReplyNotifyContentState(self);
}

void 
TBrowserLib_DefaultNotifyStreamState(TBrowserLib *self,TBrowserLibNotifyStreamState *in_notify)
{
	TBrowserLib_ReplyNotifyStreamState(self);
}

void
TBrowserLib_DefaultNotifyUIGuidance(TBrowserLib *self,TBrowserLibNotifyUIGuidance *in_notify)
{
}

void 
TBrowserLib_DefaultWakeUpCallBack(TBrowserLib *self)
{
}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void
TBrowserLib_DefaultRequestWMLSAlert(TBrowserLib *self, TBrowserLibRequestWMLSAlert *in_request)
{
	TBrowserLib_ReplyRequestWMLSAlert(self);
}

void
TBrowserLib_DefaultRequestWMLSConfirm(TBrowserLib *self, TBrowserLibRequestWMLSConfirm *in_request)
{
	TBrowserLib_ReplyRequestWMLSConfirm(self,slim_false);
}

void
TBrowserLib_DefaultRequestWMLSPrompt(TBrowserLib *self, TBrowserLibRequestWMLSPrompt *in_request)
{
	TBrowserLib_ReplyRequestWMLSPrompt(self,slim_false,slim_nil);
}
#endif

void
TBrowserLib_DefaultNotifyPaneState(TBrowserLib *self,TBrowserLibNotifyPaneState *in_notify)
{
	TBrowserLib_ReplyNotifyPaneState(self);
}

void
TBrowserLib_DefaultNotifyWindowState(TBrowserLib *self,TBrowserLibNotifyWindowState *in_notify)
{
	TBrowserLib_ReplyNotifyWindowState(self);
}

void
TBrowserLib_DefaultNotifyFrameSetState(TBrowserLib *self,TBrowserLibNotifyFrameSetState *in_notify)
{
	TBrowserLib_ReplyNotifyFrameSetState(self);
}

void
TBrowserLib_DefaultRequestSendHTTPRequest(TBrowserLib *self,TBrowserLibRequestSendHTTPRequest *in_request)
{
	TBrowserLib_ReplyRequestSendHTTPRequest(self,slim_false);
}

void
TBrowserLib_DefaultNotifyChangeBrowsingMode(TBrowserLib *self,TBrowserLibNotifyChangeBrowsingMode *in_notify)
{
	TBrowserLib_ReplyNotifyChangeBrowsingMode(self);
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyContentState(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_CONTENT_STATE)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyStreamState(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_STREAMSTATE)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

slim_bool
TBrowserLibWindow_DefaultEnhancingDataInitialize(TBrowserLibWindow *in_LibWindow)
{
	return slim_true;
}

slim_bool
TBrowserLibWindow_DefaultEnhancingDataTidy(TBrowserLibWindow *in_libWindow)
{
	return slim_true;
}

static slim_int
TBrowserLib_ReplyToCommand_HelperDone(TBrowserLib *self)
{
	slim_int ret;
	slim_pix helper_pix;
	TBrowserLibDownloadInfo *download_info;

	ret= SLIM_E_GENERIC;
	download_info = slim_nil;
	helper_pix = self->fCmd->u.HelperDone.fStreamPix;

	if (TBrowser_ReplyToCommand(TBrowserLib_Browser(self),self->fCmd,&self->fCmdReply)) {
		TBrowserReply_Finalize(&self->fCmdReply);
		self->fCmd = slim_nil;
		ret = SLIM_E_OK;
	}

	if (helper_pix != slim_pix_nil) {
		download_info = TBrowserLib_FindDownloadInfoByHelperPix(self, helper_pix);
	}

	if (download_info != slim_nil) {
		TBrowserLib_DeleteDownloadInfo(self, download_info);
	}

	return ret;
}

/* Reply */
slim_int
TBrowserLib_ReplyToCommand(TBrowserLib *self)
{
	if (TBrowser_ReplyToCommand(
		TBrowserLib_Browser(self),
		self->fCmd,
		&self->fCmdReply) == slim_false) {
		return SLIM_E_GENERIC;
	} else {
		return SLIM_E_OK;
	}
}

slim_int
TBrowserLib_ReplyToCommandWithStateCheck(TBrowserLib *self,slim_int in_state)
{
	slim_int stete = TBrowserLib_ReplyStatus(self);
	slim_int ret = SLIM_E_GENERIC;
	slim_bool exec_reply = slim_false;
	TBrowserLibReply* reply;
	reply = TBrowserLib_Reply(self);
	switch(stete){
		case BROWSERLIB_REPLY_STATES_CALLBACK_END:
			if(in_state == BROWSERLIB_REPLY_STATES_REPLY_END){
				exec_reply = slim_true;
				TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_ALL_END);
			} else if(in_state == BROWSERLIB_REPLY_STATES_CALLBACK_END){
				/* Replyから呼び出すコールバックでここに来る可能性が有る */
				ret = SLIM_E_OK;
			}
			break;
		case BROWSERLIB_REPLY_STATES_REPLY_END:
			if(in_state == BROWSERLIB_REPLY_STATES_CALLBACK_END){
				exec_reply = slim_true;
				TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_ALL_END);
			}
			break;
		case BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS:
			if(in_state == BROWSERLIB_REPLY_STATES_CALLBACK_END){
				TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_CALLBACK_END);
				ret = SLIM_E_OK;
			} else if(in_state == BROWSERLIB_REPLY_STATES_REPLY_END){
				TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_REPLY_END);
				ret = SLIM_E_OK;
			}
			break;
		case BROWSERLIB_REPLY_STATES_ALL_END:
			if(in_state == BROWSERLIB_REPLY_STATES_CALLBACK_END ||
				in_state == BROWSERLIB_REPLY_STATES_REPLY_END)
				ret = SLIM_E_OK;
			break;
		default:
			break;
	}
	if(exec_reply){
		switch(self->fCmd->fCommandID){
		case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
			ret = TBrowserLib_ReplyToCommand_RequestJSPrompt(self);
			TBrowserLibReplyRequestJSPrompt_Tidy(&reply->u.RequestJSPrompt);
			break;
#ifdef SLIM_CONFIG_DOM
		case SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG:
			ret = TBrowserLib_ReplyToCommand_RequestJSTimeout(self);
			TBrowserLibReplyRequestJSTimeout_Tidy(&reply->u.RequestJSTimeout);
			break;
#endif
		case SLIM_BRCOMMAND_QUERY_SETLOCATION:
			ret = TBrowserLib_ReplyToCommand_RequestConnection(self);
			TBrowserLibRequestConnection_Tidy(&reply->u.RequestConnection);
			break;
		case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
			ret = TBrowserLib_ReplyToCommand_RequestAuth(self);
			TBrowserLibReplyRequestAuth_Tidy(&reply->u.RequestAuth);
			break;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
		case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
			ret = TBrowserLib_ReplyToCommand_RequestWMLSPrompt(self);
			TBrowserLibReplyRequestWMLSPrompt_Tidy(&reply->u.RequestWMLSPrompt);
			break;
#endif
		case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
			ret = TBrowserLib_ReplyToCommand_HelperDone(self);
			break;
		case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
			TBrowserLibReplyRequestHistoryBackForw_Tidy(&reply->u.RequestHistoryBackForw);
			/* fall through */
		default:
			if (TBrowser_ReplyToCommand(TBrowserLib_Browser(self),self->fCmd,&self->fCmdReply)) {
				TBrowserReply_Finalize(&self->fCmdReply);
				self->fCmd = slim_nil;
				ret = SLIM_E_OK;
			}
		}
	}
	return ret;
}

void
TBrowserLib_ReplyCheckInit(TBrowserLib *self, slim_int in_reply)
{
	self->fReplyCheck = in_reply;

	/* WAIT関連の場合 */
	if (in_reply > BROWSERLIB_REPLYW) {
		self->fState = BROWSERLIB_STATE_WAIT_REPLY;
	}
	TBrowserLib_ReplyStatusInit(self);
}

slim_int
TBrowserLib_ReplyCheck(TBrowserLib *self, slim_int in_reply)
{
	/* Sleepに対応するReplyかをチェック */
	if (self->fReplyCheck == in_reply) {
		/* Sleep解除 */
		self->fState = BROWSERLIB_STATE_NORMAL;
		/* 初期値に戻す */
		self->fReplyCheck = BROWSERLIB_REPLY_INIT;
		return SLIM_E_OK;
	} else {
		/* Replyがかかっていたらアサート */
		SLIM_DP(("TBrowserLib_ReplyCheck in_reply [%d] self->fReplyCheck [%d]",in_reply, self->fReplyCheck));
		SLIM_ASSERT(self->fReplyCheck != BROWSERLIB_REPLY_INIT);
		return SLIM_E_GENERIC;
	}
}

void
TBrowserLib_ReplyStatusInit(TBrowserLib *self)
{
	self->fReplyStatus = BROWSERLIB_REPLY_STATES_INIT;
}

slim_int
TBrowserLib_ReplyStatus(TBrowserLib *self)
{
	return self->fReplyStatus;
}

void
TBrowserLib_ReplySetStatus(TBrowserLib *self,slim_int in_state)
{
	self->fReplyStatus = in_state;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyError(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_ERROR)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyContentError(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_CONTENTERROR)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_WML
SLIM_API slim_int
TBrowserLib_ReplyNotifyWMLError(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_WMLERROR)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}
#endif

SLIM_API slim_int
TBrowserLib_ReplyNotifyInputFormatError(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_INPUTFORMATERROR)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyXMLSAXError(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_XMLSAXERROR)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

/** ConnectRequestへの応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_doreq ConnectionRequestの要因となったコンテンツ取得を続行するかどうかのフラグ
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestConnection(
	TBrowserLib *self, 
	slim_bool in_doreq)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TBrowser *browser;*/
#else
	TBrowser *browser;
#endif

	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_CONNECTION)) {
		return SLIM_E_GENERIC;
	}
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TBrowserLib_Browser(self);
#else
	browser = TBrowserLib_Browser(self);
#endif

	if (self->fCmd == slim_nil)
		return SLIM_E_GENERIC;

	switch (self->fCmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		self->fCmdReply.uSetLocation.fDoRequestContent = in_doreq;
		TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		{
			self->fCmdReply.uHistoryBackForw.fDoHistoryBackForw = in_doreq;
			TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		}
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		self->fCmdReply.uRequestInclusion.fDoRequestContent = in_doreq;
		TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		break;
	case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
#ifdef SLIM_CONFIG_DOM
		self->fCmdReply.uJSHttpRequest.fDoRequestContent = in_doreq;
		TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
#else
		SLIM_ASSERT(!SLIM_T("SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST is dispatched though SLIM_CONFIG_DOM isn't defined."));
#endif
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		self->fCmdReply.uOpenWindow.fDoRequestContent = in_doreq;
		TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

/** NotifyExSchemProcへの応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestExScheme(TBrowserLib *self,slim_bool in_reply)
{
	slim_int connect;
	TBrowserLibReply *lib_reply;
	TBrowserLibWindow *libWindow;

	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_EX_SCHEME_REQUEST)) {
		return SLIM_E_GENERIC;
	}
	if (self->fCmd == slim_nil)
		return SLIM_E_GENERIC;
	if(TBrowserCommand_IsZapped(self->fCmd)){
		/* ZAP されていたならばステータスを変更して終わる */
		TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	switch (self->fCmd->fCommandID) {
		case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		{
			TBrowserCommand_SetLocation *cmd = &self->fCmd->u.SetLocation;
			libWindow = TBrowserLib_FindLibWindow(self,cmd->fBrowserPane->fBrowserWindow);
			lib_reply = TBrowserLib_Reply(self);
			if(!in_reply){
				connect = TBrowserLib_Function_NeedConnection(self,cmd->fBrowserPane->fBrowserWindow,self->fContentRequest);
				TBrowserLibRequestConnection_Init(&lib_reply->u.RequestConnection,libWindow,&cmd->fBrowserPane->fNextContent);
				TBrowserLib_RequestConnection(
					self,
					cmd->fBrowserPane->fBrowserWindow,
					cmd->fBrowserPane,
					cmd->fSrcPane ? BROWSERLIB_EVENTTYPE_ANCHOR : BROWSERLIB_EVENTTYPE_USER,
					TContentRequest_By(self->fContentRequest),
					TContentRequest_URL(self->fContentRequest),
					connect,
					self->fContentRequest->fMethod,
					0,
					slim_nil);
				return SLIM_E_OK;
			} else {
				self->fCmdReply.uSetLocation.fDoRequestContent = slim_false;
			}
			TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
			break;
		}
		case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		{
			if(!in_reply)
				self->fCmdReply.uRedirectDialog.fDoRedirect = slim_true;
			else
				self->fCmdReply.uRedirectDialog.fDoRedirect = slim_false;
			TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
			break;
		}
		default:
			break;
	}
	return SLIM_E_OK;
}

/** 認証要求ブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_confirmed 認証情報の有効無効を指定
 * @param in_user ユーザ名文字列へのポインタ
 * @param in_passwd パスワード文字列へのポインタ
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestAuth(
	TBrowserLib *self,
	slim_bool in_confirmed,
	slim_char *in_user,
	slim_char *in_passwd,
	slim_bool in_keep_username,
	slim_bool in_keep_password)
{
	TBrowserLibReply* reply;
	slim_int ret = SLIM_E_OK;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_AUTH)) {
		return SLIM_E_GENERIC;
	}

	reply = TBrowserLib_Reply(self);
	self->fCmdReply.uAuthDialog.fKeepUserName = in_keep_username;
	self->fCmdReply.uAuthDialog.fKeepPassword = in_keep_password;

	/* self->fCmdReply.uAuthDialog.fUserNameとfPasswordはReply直前に設定される */
	if(TBrowserLibReplyRequestAuth_Init(&reply->u.RequestAuth,in_user,in_passwd) != slim_false){
		self->fCmdReply.uAuthDialog.fConfirmed = in_confirmed;
	}
	else{
		self->fCmdReply.uAuthDialog.fConfirmed = slim_false;
		self->fCmdReply.uAuthDialog.fKeepUserName = slim_false;
		self->fCmdReply.uAuthDialog.fKeepPassword = slim_false;
		ret = SLIM_E_NOMEM;
	}

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return ret;
}

/** リダイレクト確認ブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_confirmed リダイレクト許可かどうかを指定
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestRedirectConfirm(
	TBrowserLib *self, 
	slim_bool in_confirmed,
	slim_int in_method)
{
	slim_bool secure, old_secure;
	TURLString url = slim_nil;
	TURLString cmd_url = slim_nil;

	cmd_url = self->fCmd->u.RedirectDialog.fNewURL;
	url = TBrowserLib_RedirectURL(self);
	SLIM_ASSERT(url);
	if (!TURLString_CompareUS(url, cmd_url, SLIM_URLSS_CMP_ALL)) {
		/* forcely replace redirect destination */
		TURLString_Delete(cmd_url);
		self->fCmd->u.RedirectDialog.fNewURL = url;
	}

	/* Override request method when status code 301-306 is returned. */
	if(self->fRewriteRedirectHTTPMethod && (self->fCmd->u.RedirectDialog.fStatusCode != SLIM_HTTP_CODE_Temporary_Redirect)) {
		in_method = SLIM_HTTP_METHOD_GET;
	}

	TBrowserLib_SetRedirectURL(self, slim_nil);

	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_REDIRECT_CONFIRM)) {
		return SLIM_E_GENERIC;
	}
	if(TBrowserCommand_IsZapped(self->fCmd)){
		/* ZAP されていたならばステータスを変更して終わる */
		TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	self->fCmdReply.uRedirectDialog.fDoRedirect = in_confirmed;
	self->fCmdReply.uRedirectDialog.fMethod = in_method;

	secure = slim_false;
	old_secure = slim_false;
	if (slim_ss_iprefix_ss(TURLString_Lock(url), TURLString_Length(url), SLIM_T(BROWSERLIB_SCHEME_HTTPS), 6))
		secure = slim_true;
	TURLString_Unlock(url);
	if (slim_ss_iprefix_ss(TURLString_Lock(self->fCmd->u.RedirectDialog.fURL), TURLString_Length(self->fCmd->u.RedirectDialog.fURL), SLIM_T(BROWSERLIB_SCHEME_HTTPS), 6))
		old_secure = slim_true;
	TURLString_Unlock(self->fCmd->u.RedirectDialog.fURL);
	if (in_confirmed) {
		/* "http:" "https:" 以外のスキームの時はNotifyExSchemeRequestを通知 */
		if (slim_ss_iprefix_ss(
			TURLString_Lock(url),
			TURLString_Length(url),
			SLIM_T(BROWSERLIB_SCHEME_HTTP),
			4 /* http */) == slim_false) {
			TURLString_Unlock(url);
			TBrowserLib_Function_RequestExScheme(
				self, 
				slim_nil, 
				slim_nil,
				url,
				self->fCmd->u.RedirectDialog.fContentBy,
				BROWSERLIB_EXSCHEME_SUBTYPE_REDIRECT);
			return SLIM_E_OK;
		}
		TURLString_Unlock(url);

		if (old_secure != secure) {
			if (!old_secure)
				TBrowserLib_NotifyStateChange(self, slim_nil, BROWSERLIB_STATECHANGE_HTTP_PROGRESS, slim_false);
			TBrowserLib_NotifyStateChange(self, slim_nil, BROWSERLIB_STATECHANGE_SECURE, secure);
			if (!secure)
				TBrowserLib_NotifyStateChange(self, slim_nil, BROWSERLIB_STATECHANGE_HTTP_PROGRESS, slim_true);
		}
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

/** Cookie受け入れ確認ブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_confirmed Cookie受け入れ許可かどうかを指定
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int
TBrowserLib_ReplyRequestCookieConfirm(TBrowserLib *self, slim_bool in_confirmed)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_COOKIE_CONFIRM)) {
		return SLIM_E_GENERIC;
	}
	self->fCmdReply.uCookieDialog.fAcceptCookie = in_confirmed;	
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);

	return SLIM_E_OK;
}

/** リダイレクト確認ブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_window 対象のブラウザウィンドウ
 * @param in_confirmed ヒストリ移動許可かどうかを指定
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestHistoryBackForwConfirm(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_confirmed)
{
    TBrowserCommand_HistoryBackForw *cmd;
	TBrowserWindow *bw;
	TBrowserPane *pane;
	slim_int method;
	THistoryRequestInfo *info_list;
	slim_int by;
	slim_bool connect;
	TBrowser *browser;
	TBrowserLibReplyRequestHistoryBackForw *reply;
	slim_bool ret;

	connect = slim_false;
	browser = TBrowserLib_Browser(self);
	reply = &TBrowserLib_Reply(self)->u.RequestHistoryBackForw;
	ret = slim_false;

	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_HISTORY_BACK_FORW_CONFIRM)) {
		return SLIM_E_GENERIC;
	}
	if (TBrowserCommand_IsZapped(self->fCmd)) {
		/* ZAP されていたならばステータスを変更して終わる */
		TBrowserLib_ReplySetStatus(self, BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	self->fCmdReply.uHistoryBackForw.fDoHistoryBackForw = in_confirmed;
	cmd = &self->fCmd->u.HistoryBackForw;
	bw = cmd->fBrowserWindow;

	if (cmd->fReqInfoList != slim_nil) {
		info_list = slim_handle_lock(cmd->fReqInfoList);
		ret = TBrowserLibReplyRequestHistoryBackForw_Init(reply, browser, cmd);
		slim_handle_unlock(cmd->fReqInfoList);
		if (!ret) {
			TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_REPLY_END);
			return SLIM_E_NOMEM;
		}
	} else {
		/* fReqInfoListが無い場合も存在する、その場合はRequestConnectionは出さない */
		TBrowserLibReplyRequestHistoryBackForw_Init(reply, browser, cmd);
		TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	if (!in_confirmed) {
		TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	/* need connection? */
	by = cmd->fStep < 0 ? SLIM_CONTENT_BY_HISTORYBACK : SLIM_CONTENT_BY_HISTORYFORW;
	if (!TBrowserLib_CheckHistoryCache(self, in_window, cmd->fStep)) {
		/*キャッシュに有れば接続の必要は無し*/
		connect = slim_true;
	}
	info_list = slim_handle_lock(cmd->fReqInfoList);
	pane = info_list->fPane;
	slim_handle_unlock(cmd->fReqInfoList);
	method = TBrowserLib_CheckHistoryMethod(self, in_window, cmd->fStep);
	if (method != SLIM_E_GENERIC) {
		TBrowserLib_RequestConnection(self, bw, pane, BROWSERLIB_EVENTTYPE_OTHER ,by, cmd->fAfterURL,connect,method,cmd->fRequests,reply->fPaneList);
		return SLIM_E_OK;
	} else {
		TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_INVAL;
	}
}

/** SSLサーバ証明書確認問い合わせへの応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_confirmed SSL通信続行かどうか指定
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestServerCertConfirm(
	TBrowserLib *self, 
	slim_bool in_confirmed,
	slim_int in_verifyresult)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_SERVER_CERT_CONFIRM)) {
		return SLIM_E_GENERIC;
	}
	self->fCmd->u.ServerCertConfirmDialog.fVerifyResult = in_verifyresult;
	self->fCmdReply.uServerCertConfirmDialog.fConfirmed = in_confirmed;
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);

	return SLIM_E_OK;
}

/** SSLクライアント証明書選択問い合わせへの応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_index 選択した証明書インデックス
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestClientCertSelect(
	TBrowserLib *self, 
	slim_int in_index)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_CLIENT_CERT_SELECT)) {
		return SLIM_E_GENERIC;
	}
	self->fCmdReply.uClientCertSelectDialog.fIndex = in_index;
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);

	return SLIM_E_OK;
}

/**
 * @param self is a pointer to the browser library object.
 * @param[in] in_start is a boolean meaning to allow to start script or not.
 *
 * @retval SLIM_E_OK Successful.
 * @retval SLIM_E_GENERIC Other error.
 */
SLIM_API slim_int
TBrowserLib_ReplyRequestStartScript(TBrowserLib *self, slim_bool in_start)
{
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
	if (TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_START_SCRIPT) != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	self->fCmdReply.uStartScript.fAllowStart = in_start;
	TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_REPLY_END);

	return SLIM_E_OK;
#else
	return SLIM_E_GENERIC;
#endif
}

/** コンテンツダウンロードへの応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_id ダウンロードID
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyHelper(
	TBrowserLib *self, 
	slim_int in_id)
{
	TBrowser *browser;
	slim_pix pix;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_HELPER)) {
		return SLIM_E_GENERIC;
	}
	if(TBrowserCommand_IsZapped(self->fCmd)){
		/* ZAP されていたならばステータスを変更して終わる */
		TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	pix = ((TBrowserCommand_HelperTypeAvail *)&self->fCmd->u.HelperTypeAvail)->fStreamPix;
	self->fState = BROWSERLIB_STATE_NORMAL;
	browser = TBrowserLib_Browser(self);
	if (in_id > BROWSERLIB_DOWNLOAD_INVALID_ID) {
		/* ダウンロード情報作成 */
		TBrowserLibDownloadInfo *downloadInfo;
		downloadInfo = slim_memory_alloc(sizeof(TBrowserLibDownloadInfo));
		if (downloadInfo) {
			TBrowserLib_MakeDownloadInfo(self,in_id,pix,downloadInfo);
			TBrowserLib_AddDownloadInfo(self,downloadInfo);
		} else {
			TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
			return SLIM_E_NOMEM;
		}
	} else {
		TStreamContent content = THelperApp_StreamContent(&browser->fHelperApp,pix);
		TStreamContent_DoNotCache(content);
		TStreamContent_Abort(content);
		THelperApp_DeleteStream(
			&browser->fHelperApp, 
			((TBrowserCommand_HelperTypeAvail *)&self->fCmd->u.HelperTypeAvail)->fStreamPix);
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);

	return SLIM_E_OK;
}

/** ダウンロードコンテンツデータの保存への応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_id ダウンロードID
 * @param in_rcv 保存できたデータサイズ
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyHelperData(
	TBrowserLib *self, 
	slim_int in_id,
	slim_int in_rcv)
{
	TBrowser *browser;
	TBrowserLibDownloadInfo *downloadInfo;

	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_HELPER_DATA)) {
		return SLIM_E_GENERIC;
	}
	browser = TBrowserLib_Browser(self);
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	/* ダウンロード情報の取得 */
	downloadInfo = TBrowserLib_FindDownloadInfo(self,in_id);
	if (downloadInfo == slim_nil) {
		return SLIM_E_GENERIC;
	} else {
		/* コンテンツ情報を取得する */
		TStreamContent content = THelperApp_StreamContent(
			&browser->fHelperApp, 
			downloadInfo->fHelperPix);
		downloadInfo->fRcv += in_rcv;

		if(TStreamContent_ErrorCode(content)){
			/*エラーが起きたので終了させる*/
			TBrowser_PostHelperDone(browser,downloadInfo->fHelperPix);
			return SLIM_E_OK;
		}

		/*保存済みを記憶*/
		downloadInfo->fSaved += in_rcv;

		if(downloadInfo->fCache){
			/* すべてのデータが終わったかどうか調査 */
			if(TStreamContent_IsComplete(content)){
				if(downloadInfo->fSaved >= TStreamContent_ContentLength(content)){
					TBrowser_PostHelperDone(browser,downloadInfo->fHelperPix);
				}
				else{
					TBrowser_PostHelperProgressInfo(browser,downloadInfo->fHelperPix);
				}
				return SLIM_E_OK;
			}
		}
		else{
			if (downloadInfo->fHelperDownloadConsume) {
				if (downloadInfo->fIsLockd) {
					TStreamContent_UnlockData(content);
					downloadInfo->fIsLockd = slim_false;
				}
				TStreamContent_Consume(content, in_rcv);
			}
			/* すべてのデータが終わったかどうか調査 */
			if(TStreamContent_IsComplete(content)){
				if(downloadInfo->fSaved >= TStreamContent_ContentLength(content)){
					TBrowser_PostHelperDone(browser,downloadInfo->fHelperPix);
				}
				else{
					TBrowser_PostHelperProgressInfo(browser,downloadInfo->fHelperPix);
				}
				return SLIM_E_OK;
			}
		}
	return SLIM_E_OK;
	}
}
/** ダウンロードコンテンツデータの保存への応答処理を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_id ダウンロードID
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyHelperDone(TBrowserLib *self, slim_int in_id)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_HELPER_DONE)) {
		return SLIM_E_GENERIC;
	}

	/* コマンド応答 */
	return TBrowserLib_ReplyToCommandWithStateCheck(self, BROWSERLIB_REPLY_STATES_REPLY_END);
}

/** JavaScriptの警告メッセージの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int
TBrowserLib_ReplyRequestJSAlert(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_JS_ALERT)) {
		return SLIM_E_GENERIC;
	}
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

/** JavaScriptの確認への応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_window メッセージ発生元ブラウザウィンドウ
 * @param in_confirmed 確認の結果
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestJSConfirm(
	TBrowserLib *self, 
	slim_bool in_confirmed)
{
	TBrowserReply_JSConfirmDialog *reply = &self->fCmdReply.uJSConfirmDialog;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_JS_CONFIRM)) {
		return SLIM_E_GENERIC;
	}
	reply->fConfirmed = in_confirmed;
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

/** JavaScript プロンプトブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_window リクエスト発生元ブラウザウィンドウ
 * @param in_confirmed 確認の結果
 * @param in_value ユーザによって入力された文字列（C 文字列）
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestJSPrompt(
	TBrowserLib *self, 
	slim_bool in_confirmed, 
	slim_char *in_value)
{
	TBrowserLibReply* reply;
	slim_int ret = SLIM_E_OK;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_JS_PROMPT)) {
		return SLIM_E_GENERIC;
	}
	reply = TBrowserLib_Reply(self);

	/* self->fCmdReply.uJSPromptDialog.fValueはReply直前に設定する */
	if(TBrowserLibReplyRequestJSPrompt_Init(&reply->u.RequestJSPrompt,in_value) != slim_false){
		self->fCmdReply.uJSPromptDialog.fConfirmed = in_confirmed;
	}
	else{
		self->fCmdReply.uJSPromptDialog.fConfirmed = slim_false;
		ret = SLIM_E_NOMEM;
	}

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return ret;
}

#ifdef SLIM_CONFIG_DOM
/** JavaScript タイムアウトコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_action JavaScript を続行するかどうか
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestJSTimeout(
	TBrowserLib *self, 
	slim_int in_action)
{
	TBrowserLibReply* reply;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	/*slim_int ret = SLIM_E_OK;*/
#else
	slim_int ret = SLIM_E_OK;
#endif
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_JS_TIMEOUT)) {
		return SLIM_E_GENERIC;
	}
	reply = TBrowserLib_Reply(self);

	TBrowserLibReplyRequestJSTimeout_Init(&reply->u.RequestJSTimeout,in_action);

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_DOM */

/** Window作成要求ブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_window リクエスト要求元Window
 * @param in_targetpane コンテンツの読み込み対象のペイン
 * @param in_dorequestcontent コンテンツのリクエスト実行可否
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestOpenWindow(
	TBrowserLib *self, 
	TBrowserPane *in_targetpane, 
	slim_bool in_dorequestcontent)
{
	TBrowserCommand_OpenWindow *cmd = &self->fCmd->u.OpenWindow;
	TBrowserReply_OpenWindow *reply = &self->fCmdReply.uOpenWindow;
	slim_bool connect;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_OPEN_WINDOW)) {
		return SLIM_E_GENERIC;
	}
	if (TBrowserCommand_IsZapped(self->fCmd)) {
		/* ZAP されていたならばステータスを変更して終わる */
		TBrowserLib_ReplySetStatus(self, BROWSERLIB_REPLY_STATES_REPLY_END);
		return SLIM_E_OK;
	}
	reply->fTargetPane = in_targetpane;
	reply->fDoRequestContent = in_dorequestcontent;
	if(in_dorequestcontent && cmd->fWithRequest){
		if(in_targetpane){
			connect = TBrowserLib_Function_NeedConnection(self,in_targetpane->fBrowserWindow,&cmd->fContentRequest);
			TBrowserLib_RequestConnection(self, in_targetpane->fBrowserWindow, in_targetpane, BROWSERLIB_EVENTTYPE_OTHER ,TContentRequest_By(&cmd->fContentRequest), cmd->fContentRequest.fURL,connect,cmd->fContentRequest.fMethod,0,slim_nil);
			return SLIM_E_OK;
		}
	}
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

/** Windowクローズ要求ブラウザコマンドへの応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @param in_window 閉じるウィンドウ
 * @param in_srcpane ウィンドウを閉じようとしているペイン
 * @param in_close クローズ確認の結果
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestCloseWindow(
	TBrowserLib *self, 
	slim_bool in_close)
{
	/* in_window, in_srcpane 未使用 */

	TBrowserReply_CloseWindow *reply = &self->fCmdReply.uCloseWindow;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_CLOSE_WINDOW)) {
		return SLIM_E_GENERIC;
	}
	reply->fClose = in_close;
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

/** Window削除要求への応答を行う
 * @param self ブラウザライブラリのインスタンス
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestDeleteWindow(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_DELETE_WINDOW)) {
		return SLIM_E_GENERIC;
	}
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

/** fRequestPostProcへの応答
 * @param self ブラウザライブラリのインスタンス
 * @param in_post 再送の可否
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestPost(TBrowserLib *self , slim_bool in_post)
{
	TBrowserReply_PostDialog *reply;
	reply = &self->fCmdReply.uPostDialog;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_POST)) {
		return SLIM_E_GENERIC;
	}
	reply->fDoPost = in_post;
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

#ifdef BROWSERLIB_CONFIG_USE_DRM
/** fRequestGetMediaObjectProcへの応答処理を行う。
 * @param self ブラウザライブラリのインスタンス
 * @param in_content コンテンツ
 * @param in_contentlength in_content長さ
 * @param in_contenttype コンテントタイプ
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestGetMediaObject(TBrowserLib *self , TBrowserLibMediaObject *in_object, slim_byte *in_content, slim_int in_contentlength, slim_int in_contenttype, slim_int in_drmtype)
{
	slim_vhandle data = slim_nil;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_ALL_END);
	if(in_content){
		data = slim_vhandle_alloc(in_contentlength);
		if (!data){
			return SLIM_E_NOMEM;
		}
		else{
			slim_memcpy(slim_vhandle_locate(data), in_content, in_contentlength);
			slim_vhandle_unlocate(data);
			TDRMMediaObject_SetContent(in_object->fDRMMediaObject, data);
			TDRMMediaObject_SetContentType(in_object->fDRMMediaObject, in_contenttype);
			TDRMMediaObject_SetCurrentLength(in_object->fDRMMediaObject, in_contentlength);
			TDRMMediaObject_SetContentLength(in_object->fDRMMediaObject, in_contentlength);
			TDRMMediaObject_SetUserData(in_object->fDRMMediaObject, (slim_opaque)in_drmtype);
			in_object->fOk = slim_true;
		}
	}
	return SLIM_E_OK;
}

/** fRequestGetMediaObjectdeterminProcへの応答処理を行う。
 * @param self ブラウザライブラリのインスタンス
 * @param in_actiontype 要求する行動
 * @in_contenttype コンテントタイプ
 * @retval SLIM_E_OK	成功
 * @retval 上記以外		不成功
 */
SLIM_API slim_int 
TBrowserLib_ReplyRequestGetMediaObjectDetermine(TBrowserLib *self , TBrowserLibMediaObject *in_object, slim_int in_actiontype, slim_int in_contenttype, slim_byte *in_content, slim_int in_contentlength, slim_int in_drmtype)
{
	slim_vhandle data = slim_nil;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT_DETERMIN)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_ALL_END);
	in_object->fActionType = in_actiontype;
	in_object->fSetContentType = in_contenttype;
	if(in_content){
		data = slim_vhandle_alloc(in_contentlength);
		if (!data){
			return SLIM_E_NOMEM;
		}
		else{
			slim_memcpy(slim_vhandle_locate(data), in_content, in_contentlength);
			slim_vhandle_unlocate(data);
			TDRMMediaObject_SetContent(in_object->fDRMMediaObject, data);
			TDRMMediaObject_SetContentType(in_object->fDRMMediaObject, in_contenttype);
			TDRMMediaObject_SetCurrentLength(in_object->fDRMMediaObject, in_contentlength);
			TDRMMediaObject_SetContentLength(in_object->fDRMMediaObject, in_contentlength);
			TDRMMediaObject_SetUserData(in_object->fDRMMediaObject, (slim_opaque)in_drmtype);
			in_object->fOk = slim_true;
		}
	}
	return SLIM_E_OK;
}

#endif

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
SLIM_API slim_int
TBrowserLib_ReplyRequestWMLSAlert(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_WMLS_ALERT)) {
		return SLIM_E_GENERIC;
	}
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

SLIM_API slim_int
TBrowserLib_ReplyRequestWMLSConfirm(TBrowserLib *self, slim_bool in_confirmed)
{
	TBrowserReply_WMLSConfirmDialog *reply = &self->fCmdReply.uWMLSConfirmDialog;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_WMLS_CONFIRM)) {
		return SLIM_E_GENERIC;
	}
	reply->fConfirmed = in_confirmed;
	return TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
}

SLIM_API slim_int
TBrowserLib_ReplyRequestWMLSPrompt(TBrowserLib *self, slim_bool in_confirmed, slim_char *in_value)
{
	TBrowserLibReply* reply;
	slim_int ret = SLIM_E_OK;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_WMLS_PROMPT)) {
		return SLIM_E_GENERIC;
	}
	reply = TBrowserLib_Reply(self);

	/* self->fCmdReply.uWMLPromptDialog.fValueはReply直前に設定する */
	if(TBrowserLibReplyRequestWMLSPrompt_Init(&reply->u.RequestWMLSPrompt,in_value) != slim_false){
		self->fCmdReply.uWMLSPromptDialog.fConfirmed = in_confirmed;
	}
	else{
		self->fCmdReply.uWMLSPromptDialog.fConfirmed = slim_false;
		ret = SLIM_E_NOMEM;
	}

	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return ret;
}
#endif

SLIM_API slim_int
TBrowserLib_ReplyNotifyPaneState(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_PANE_STATE)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyWindowState(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_WINDOW_STATE)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyFrameSetState(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_FRAMESET_STATE)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyRequestSendHTTPRequest(TBrowserLib *self,slim_bool in_doreq)
{
	TBrowserReply_ConnectDialog* reply = (TBrowserReply_ConnectDialog*)&self->fCmdReply;
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_REQUEST_SEND_HTTP_REQUEST)) {
		return SLIM_E_GENERIC;
	}
	reply->fDoConnect = in_doreq;
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_ReplyNotifyChangeBrowsingMode(TBrowserLib *self)
{
	if (SLIM_E_OK != TBrowserLib_ReplyCheck(self, BROWSERLIB_REPLY_NOTIFY_CHANGE_BROWSING_MODE)) {
		return SLIM_E_GENERIC;
	}
	TBrowserLib_ReplyToCommandWithStateCheck(self,BROWSERLIB_REPLY_STATES_REPLY_END);
	return SLIM_E_OK;
}

slim_int
TBrowserLib_ReplyToCommand_RequestAuth(TBrowserLib *self)
{
	slim_int ret = SLIM_E_GENERIC;
	TBrowserLibReply *reply;
	TBrowserLibReplyRequestAuth *reply_auth;
	TBrowserReply_AuthDialog *authdialog;

	reply = TBrowserLib_Reply(self);
	reply_auth = &reply->u.RequestAuth;
	authdialog = &self->fCmdReply.uAuthDialog;

	if(reply_auth->fPass)
		authdialog->fPassword = TString_Lock(reply_auth->fPass);
	else
		authdialog->fPassword = slim_nil;
	if(reply_auth->fUser)
		authdialog->fUserName = TString_Lock(reply_auth->fUser);
	else
		authdialog->fUserName = slim_nil;

	if(TBrowser_ReplyToCommand(
		TBrowserLib_Browser(self),
		self->fCmd,
		&self->fCmdReply) == slim_false) {
	} else {
		ret = SLIM_E_OK;
	}

	if(reply->u.RequestAuth.fPass)
		TString_Unlock(reply_auth->fPass);
	if(reply->u.RequestAuth.fUser)
		TString_Unlock(reply_auth->fUser);

	return ret;
}

slim_bool 
TBrowserLibReplyRequestAuth_Init(TBrowserLibReplyRequestAuth *self, slim_char *in_user, slim_char *in_pass)
{
	slim_bool ret = slim_true;
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestAuth));
	if(in_user){
		self->fUser = String_NewCS(in_user);
		if(!self->fUser){
			ret = slim_false;
		}
	}
	if(in_pass){
		self->fPass = String_NewCS(in_pass);
		if(!self->fPass){
			ret = slim_false;
		}
	}
	return ret;
}

void 
TBrowserLibReplyRequestAuth_Tidy(TBrowserLibReplyRequestAuth *self)
{
	if(self->fPass){
		TString_Delete(self->fPass);
		self->fPass = slim_nil;
	}
	if(self->fUser){
		TString_Delete(self->fUser);
		self->fUser = slim_nil;
	}
}

slim_int
TBrowserLib_ReplyToCommand_RequestJSPrompt(TBrowserLib *self)
{
	slim_int ret = SLIM_E_GENERIC;
	TBrowserLibReply *reply;
	TBrowserLibReplyRequestJSPrompt *reply_jsp;
	TBrowserReply_JSPromptDialog *jspdialog;
	
	reply = TBrowserLib_Reply(self);
	reply_jsp = &reply->u.RequestJSPrompt;
	jspdialog = &self->fCmdReply.uJSPromptDialog;

	if(reply_jsp->fValue)
		jspdialog->fValue = TString_Lock(reply_jsp->fValue);
	else
		jspdialog->fValue = slim_nil;

	if(TBrowser_ReplyToCommand(
		TBrowserLib_Browser(self),
		self->fCmd,
		&self->fCmdReply)) {
		ret = SLIM_E_OK;
	}

	if(reply_jsp->fValue)
		TString_Unlock(reply_jsp->fValue);	

	return ret;
}

slim_bool 
TBrowserLibReplyRequestJSPrompt_Init(TBrowserLibReplyRequestJSPrompt *self, slim_char* in_value)
{
	slim_bool ret = slim_true;
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestJSPrompt));
	if(in_value){
		self->fValue = String_NewCS(in_value);
		if(!self->fValue){
			ret = slim_false;
		}
	}
	return ret;
}

void
TBrowserLibReplyRequestJSPrompt_Tidy(TBrowserLibReplyRequestJSPrompt *self)
{
	if(self->fValue){
		TString_Delete(self->fValue);
		self->fValue = slim_nil;
	}
}

#ifdef SLIM_CONFIG_DOM
slim_int
TBrowserLib_ReplyToCommand_RequestJSTimeout(TBrowserLib *self)
{
	slim_int ret = SLIM_E_GENERIC;
	TBrowserLibReply *reply;
	TBrowserLibReplyRequestJSTimeout *reply_jst;
	TBrowserReply_JSTimeoutDialog *jstdialog;
	
	reply = TBrowserLib_Reply(self);
	reply_jst = &reply->u.RequestJSTimeout;
	jstdialog = &self->fCmdReply.uJSTimeoutDialog;

	jstdialog->fAction = reply_jst->fAction;

	if(TBrowser_ReplyToCommand(
		TBrowserLib_Browser(self),
		self->fCmd,
		&self->fCmdReply)) {
		ret = SLIM_E_OK;
	}

	return ret;
}

void
TBrowserLibReplyRequestJSTimeout_Init(TBrowserLibReplyRequestJSTimeout *self, slim_int in_action)
{
	self->fAction = in_action;
}

void
TBrowserLibReplyRequestJSTimeout_Tidy(TBrowserLibReplyRequestJSTimeout *self)
{
	/* nop */
}
#endif /* SLIM_CONFIG_DOM */

slim_int
TBrowserLib_ReplyToCommand_RequestConnection(TBrowserLib *self)
{
	slim_int ret = SLIM_E_GENERIC;
	TBrowserLibReplyRequestConnection *reply = &TBrowserLib_Reply(self)->u.RequestConnection;
	if(TBrowser_ReplyToCommand(
		TBrowserLib_Browser(self),
		self->fCmd,
		&self->fCmdReply)) {
		ret = SLIM_E_OK;
	}
	if(ret == SLIM_E_OK){
		if (self->fCmdReply.uSetLocation.fDoRequestContent) {
			if(TBrowserLib_Function_IsRememberObjectElement(self)){
				if(reply->fWindow){
					TBrowserLib_Function_RememberObjectElement(self,reply->fWindow);
				}
			}
			if(reply->fWindow){
				if (reply->fPreferedContentType != SLIM_MIME_UNCERTAIN) {
					if(reply->fContent){
						TContent_SetRequestedMIMEType(*reply->fContent, reply->fPreferedContentType);
						TContent_SetContentType(*reply->fContent, reply->fPreferedContentType);
					}
				}
			}
		}
	}
	return ret;
}

void 
TBrowserLibRequestConnection_Init(TBrowserLibReplyRequestConnection *self,TBrowserLibWindow *in_libwin,TContent *in_content)
{
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestConnection));
	self->fContent = in_content;
	self->fPreferedContentType = in_libwin->fPreferedContentType;
	self->fWindow = in_libwin->fBrowserWindow;
}

void
TBrowserLibRequestConnection_Tidy(TBrowserLibReplyRequestConnection *self)
{
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestConnection));
}

slim_bool 
TBrowserLibReplyRequestRedirect_Init(TBrowserLibReplyRequestRedirect *self, TURLString in_newurl,TURLString in_url)
{
	slim_bool ret = slim_true;
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestRedirect));
	self->fNewURL = URLString_NewUS(in_newurl);
	if(!self->fNewURL)
		ret = slim_false;
	self->fURL = URLString_NewUS(in_url);
	if(!self->fURL)
		ret = slim_false;
	if(!ret){
		TBrowserLibReplyRequestRedirect_Tidy(self);
	}
	return ret;
}

void 
TBrowserLibReplyRequestRedirect_Tidy(TBrowserLibReplyRequestRedirect *self)
{
	if(self->fNewURL)
		TURLString_Delete(self->fNewURL);
	if(self->fURL)
		TURLString_Delete(self->fURL);
}

slim_bool
TBrowserLibReplyRequestHistoryBackForw_Init(TBrowserLibReplyRequestHistoryBackForw *self, TBrowser *in_browser, TBrowserCommand_HistoryBackForw *in_cmd)
{
	TBrowserLibRequestConnectionPaneList *list;
	THistoryRequestInfo *info_list;
	TBrowserHistory *history; 
	THistoryEntry *entry;
	TBrowserPane *pane;
	THistoryNodePane *pane_node;
	THistoryNodeContent *content_node;
	slim_int cnt;
	slim_int step;
	slim_pix entry_pix;
	slim_pix current_pix;
	slim_pix pane_pix;
	TURLString url;
	TURLString next_url;
	TString str;
	slim_int mode, charset, err;

	slim_memset(self, 0, sizeof(TBrowserLibReplyRequestHistoryBackForw));
	
	if (in_cmd->fRequests == 0) {
		return slim_true;
	}
	
	if (in_cmd == slim_nil || in_cmd->fRequests < 1) {
		return slim_false;
	}

	list = slim_memory_zeroalloc(sizeof(TBrowserLibRequestConnectionPaneList) * in_cmd->fRequests);
	if (list == slim_nil) {
		return slim_false;
	}
	self->fPaneList = list;
	self->fPaneListLength = in_cmd->fRequests;

	history = &in_cmd->fBrowserWindow->fHistory;
	step = in_cmd->fStep;
	
	entry_pix = TBrowserHistory_MoveCurrentPosition(history, step, slim_false);
	if (entry_pix == slim_pix_nil) {
		TBrowserLibReplyRequestHistoryBackForw_Tidy(self);
		return slim_false;
	}
	history->fCurrentEntry = entry_pix;

	entry = TBrowserHistory_LocateItem(history, entry_pix);
	current_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(history, entry_pix);
		
	for (cnt = 0; cnt < in_cmd->fRequests; cnt++) {
		info_list = slim_handle_locate(in_cmd->fReqInfoList);
		pane = info_list[cnt].fPane;
		slim_handle_unlocate(in_cmd->fReqInfoList);
		list[cnt].fPane = pane;

		if (in_browser->fPref.fUseIDN) {
			mode = SLIM_URL_READABLE_DEFAULT_IDN;
		} else {
			mode = SLIM_URL_READABLE_DEFAULT_NOIDN;
		}
		charset = LangSetInfo_GetArchCharSet(in_browser->fI18NConverterClass.fArchLangSet);
		err = TBrowser_PaneMakeURLReadableString(in_browser, info_list[cnt].fPane, charset, mode, &str);
		if (err == SLIM_E_OK) {
			url = URLString_NewTS(str);
		} else {
			url = slim_nil;
		}
		
		if (url != slim_nil) {
			list[cnt].fURL = slim_memory_zeroalloc(TURLString_Length(url)+1);
			if (list[cnt].fURL == slim_nil) {
				TURLString_Delete(url);
				TString_Delete(str);
				goto error;
			}
			slim_memcpy(list[cnt].fURL, TURLString_Lock(url), TURLString_Length(url));
			TURLString_Unlock(url);
			TURLString_Delete(url);
			TString_Delete(str);
		} else {
			goto error;
		}
		/* 
		   TBrowser_PaneMakeURL() returns the current url.
		   Instead of the current url, below returns url of each Iframes  which will be transferred.
		*/
		pane_pix = TBrowserHistory_FindByPane(history, current_pix, pane);
		if (pane_pix == slim_pix_nil) {
			goto error;
		}
		pane_node = TBrowserHistory_LockItem(history, pane_pix);
		content_node = TBrowserHistory_LockItem(history, pane_node->fContent);
		next_url =  content_node->fURL;
		TBrowserHistory_UnlockItem(history, pane_node->fContent);
		TBrowserHistory_UnlockItem(history, pane_pix);
			
		if (next_url != slim_nil) {
			list[cnt].fNextURL = slim_memory_zeroalloc(TURLString_Length(next_url)+1);
			if (list[cnt].fNextURL == slim_nil) {
				goto error;
			}
			slim_memcpy(list[cnt].fNextURL, TURLString_Lock(next_url), TURLString_Length(next_url));
			TURLString_Unlock(next_url);
		} else {
			goto error;
		}
	}

	history->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(history, -step, slim_false);
	return slim_true;

error:
	history->fCurrentEntry = TBrowserHistory_MoveCurrentPosition(history, -step, slim_false);
	TBrowserLibReplyRequestHistoryBackForw_Tidy(self);
	return slim_false;
}

void
TBrowserLibReplyRequestHistoryBackForw_Tidy(TBrowserLibReplyRequestHistoryBackForw *self)
{
	slim_int cnt;
	if (self->fPaneList != slim_nil) {
		for (cnt = 0; cnt < self->fPaneListLength ; cnt++) {
			if (self->fPaneList[cnt].fURL != slim_nil) {
				slim_memory_free(self->fPaneList[cnt].fURL);
				self->fPaneList[cnt].fURL = slim_nil;
			}
			if (self->fPaneList[cnt].fNextURL != slim_nil) {
				slim_memory_free(self->fPaneList[cnt].fNextURL);
				self->fPaneList[cnt].fNextURL = slim_nil;
			}
		}
		slim_memory_free(self->fPaneList);
		self->fPaneList = slim_nil;
	}
}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
slim_bool 
TBrowserLibReplyRequestWMLSPrompt_Init(TBrowserLibReplyRequestWMLSPrompt *self, slim_char* in_value)
{
	slim_bool ret = slim_true;
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestWMLSPrompt));
	if(in_value){
		self->fValue = String_NewCS(in_value);
		if(!self->fValue){
			ret = slim_false;
		}
	}
	return ret;
}

void 
TBrowserLibReplyRequestWMLSPrompt_Tidy(TBrowserLibReplyRequestWMLSPrompt *self)
{
	if(self->fValue){
		TString_Delete(self->fValue);
		self->fValue = slim_nil;
	}
}

slim_int 
TBrowserLib_ReplyToCommand_RequestWMLSPrompt(TBrowserLib *self)
{
	slim_int ret = SLIM_E_GENERIC;
	TBrowserLibReply *reply;
	TBrowserLibReplyRequestWMLSPrompt *reply_wmls;
	TBrowserReply_WMLSPromptDialog *dialog;
	
	reply = TBrowserLib_Reply(self);
	reply_wmls = &reply->u.RequestWMLSPrompt;
	dialog = &self->fCmdReply.uWMLSPromptDialog;

	if(reply_wmls->fValue)
		dialog->fValue = TString_Lock(reply_wmls->fValue);
	else
		dialog->fValue = slim_nil;

	if(TBrowser_ReplyToCommand(
		TBrowserLib_Browser(self),
		self->fCmd,
		&self->fCmdReply)) {
		ret = SLIM_E_OK;
	}

	if(reply_wmls->fValue)
		TString_Unlock(reply_wmls->fValue);	

	return ret;
}
#endif


slim_bool 
TBrowserLibReplyRequestOpenWindow_Init(TBrowserLibReplyRequestOpenWindow *self, TFixedString in_targetname,TFixedString in_feature)
{
	slim_bool ret = slim_true;
	slim_memset(self,0,sizeof(TBrowserLibReplyRequestOpenWindow));
	if(in_targetname){
		self->fTargetname = FixedString_NewFS(in_targetname);
		if(!self->fTargetname)
			ret = slim_false;
	}
	if(in_feature){
		self->fFeature = FixedString_NewFS(in_feature);
		if(!self->fFeature)
			ret = slim_false;
	}
	if(!ret){
		TBrowserLibReplyRequestOpenWindow_Tidy(self);
	}
	return ret;
}

void 
TBrowserLibReplyRequestOpenWindow_Tidy(TBrowserLibReplyRequestOpenWindow *self)
{
	if(self->fFeature)
		TFixedString_Delete(self->fFeature);
	if(self->fTargetname)
		TFixedString_Delete(self->fTargetname);
}
