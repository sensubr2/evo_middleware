/*
	brwlibpv.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwlibpv.h
 * @brief ƒuƒ‰ƒEƒULib‚Ìƒvƒ‰ƒCƒx[ƒgƒwƒbƒ_[
 */
#ifndef __BEWLIBPV_H__
#define __BEWLIBPV_H__

#include <slim/libwww.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/nf/browser/browsaux.h>

#include <slim/private/version.h>

SLIM_BEGIN_C_LINKAGE

#ifdef STB_PATCHES_158
#ifndef SLIM_CORE_CURRENT_VERSION 
#define SLIM_CORE_CURRENT_VERSION (SLIM_VERSION_MAJOR*10000 + SLIM_VERSION_MINOR*1000 + SLIM_VERSION_PATCH)
#define SLIM_CORE_VERSION_3_3_SP009 (33009)
#define SLIM_CORE_VERSION_3_3_SP011 (33011)
#define SLIM_CORE_VERSION_3_3_SP012 (33012)
#define SLIM_CORE_VERSION_3_4_SP000 (34000)
#define SLIM_CORE_VERSION_3_4_SP001 (34001)
#define SLIM_CORE_VERSION_3_4_SP002 (34002)
#define SLIM_CORE_VERSION_3_4_SP003 (34003)
#define SLIM_CORE_VERSION_3_4_SP004 (34003)
#define SLIM_CORE_VERSION_3_4_SP005 (34005)
#define SLIM_CORE_VERSION_3_4_SP006 (34006)
#endif /*SLIM_CORE_CURRENT_VERSION */
#else /*STB_PATCHES_158*/
#define SLIM_CORE_CURRENT_VERSION (SLIM_VERSION_MAJOR*10000 + SLIM_VERSION_MINOR*1000 + SLIM_VERSION_PATCH)
#define SLIM_CORE_VERSION_3_3_SP009 (33009)
#define SLIM_CORE_VERSION_3_3_SP011 (33011)
#define SLIM_CORE_VERSION_3_3_SP012 (33012)
#define SLIM_CORE_VERSION_3_4_SP000 (34000)
#define SLIM_CORE_VERSION_3_4_SP001 (34001)
#define SLIM_CORE_VERSION_3_4_SP002 (34002)
#define SLIM_CORE_VERSION_3_4_SP003 (34003)
#define SLIM_CORE_VERSION_3_4_SP004 (34003)
#define SLIM_CORE_VERSION_3_4_SP005 (34005)
#define SLIM_CORE_VERSION_3_4_SP006 (34006)
#endif /*STB_PATCHES_158*/

/*-----Ý’è’l-----*/
/* CONSUME —LŒø–³Œøƒtƒ‰ƒO */
/* #define BROWSERLIB_USE_CONSUME */

/*-----’è”-----*/

#define BROWSERLIB_STRING_NULL	""

#define SLIM_PANEIMGS_FLAG_IMG	0x00000001
#define SLIM_PANEIMGS_FLAG_ANIM	0x00000002
#define SLIM_PANEIMGS_FLAG_DISPLAYED	0x00000008

#define HTTP_HEADER_CACHE_CONTROL			"Cache-Control"
#define HTTP_HEADER_CACHE_CONTROL_NOSTORE	"no-store"

#define SLIM_FLAG_NO_REDISTRIBUTABLE	0x00010000

#define BROWSERLIB_DEFAULT_MAX_REFRESH 3
/*-----—ñ‹“’l-----*/

enum {
	BROWSERLIB_STATE_NORMAL = 0,
	BROWSERLIB_STATE_WAIT_REPLY,
	BROWSERLIB_STATE_SUSPENDING,

	BROWSERLIB_STATES
};

enum {
	BROWSERLIB_REPLY_INIT = 0,	/* ‰Šú’l */

	/* WAITo—ˆ‚È‚¢ */
	BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT,
	BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT_DETERMIN,

	/* WAIT‚·‚é */
	BROWSERLIB_REPLYW = 1000,	/* WAITŠÖ˜A‚ÌŠJŽn’l */
	BROWSERLIB_REPLY_REQUEST_CONNECTION,
	BROWSERLIB_REPLY_REQUEST_AUTH,
	BROWSERLIB_REPLY_REQUEST_REDIRECT_CONFIRM,
	BROWSERLIB_REPLY_REQUEST_COOKIE_CONFIRM,
	BROWSERLIB_REPLY_REQUEST_HISTORY_BACK_FORW_CONFIRM,
	BROWSERLIB_REPLY_REQUEST_SERVER_CERT_CONFIRM,
	BROWSERLIB_REPLY_REQUEST_CLIENT_CERT_SELECT,
	BROWSERLIB_REPLY_REQUEST_START_SCRIPT,
	BROWSERLIB_REPLY_REQUEST_JS_CONFIRM,
	BROWSERLIB_REPLY_REQUEST_JS_PROMPT,
#ifdef SLIM_CONFIG_DOM
	BROWSERLIB_REPLY_REQUEST_JS_TIMEOUT,
#endif
	BROWSERLIB_REPLY_REQUEST_OPEN_WINDOW,
	BROWSERLIB_REPLY_REQUEST_CLOSE_WINDOW,
	BROWSERLIB_REPLY_REQUEST_POST,
	BROWSERLIB_REPLY_REQUEST_EX_SCHEME_REQUEST,
	BROWSERLIB_REPLY_REQUEST_JS_ALERT,
	BROWSERLIB_REPLY_REQUEST_DELETE_WINDOW,
	BROWSERLIB_REPLY_HELPER,
	BROWSERLIB_REPLY_HELPER_DATA,
	BROWSERLIB_REPLY_HELPER_DONE,
	BROWSERLIB_REPLY_NOTIFY_ERROR,
	BROWSERLIB_REPLY_NOTIFY_CONTENTERROR,
	BROWSERLIB_REPLY_NOTIFY_WMLERROR,
	BROWSERLIB_REPLY_NOTIFY_INPUTFORMATERROR,
	BROWSERLIB_REPLY_NOTIFY_XMLSAXERROR,
	BROWSERLIB_REPLY_REQUEST_WMLS_ALERT,
	BROWSERLIB_REPLY_REQUEST_WMLS_CONFIRM,
	BROWSERLIB_REPLY_REQUEST_WMLS_PROMPT,
	BROWSERLIB_REPLY_NOTIFY_PANE_STATE,
	BROWSERLIB_REPLY_NOTIFY_WINDOW_STATE,
	BROWSERLIB_REPLY_NOTIFY_FRAMESET_STATE,
	BROWSERLIB_REPLY_REQUEST_SEND_HTTP_REQUEST,
	BROWSERLIB_REPLY_NOTIFY_CONTENT_STATE,
	BROWSERLIB_REPLY_NOTIFY_STREAMSTATE,
	BROWSERLIB_REPLY_NOTIFY_CHANGE_BROWSING_MODE,
	BROWSERLIB_REPLY_NOTIFY_JAMATTRSINFO,
	BROWSERLIB_REPLIES	/* I—¹’l */
};

/* Reply Status*/
enum {
	BROWSERLIB_REPLY_STATES_INIT = 0,
	BROWSERLIB_REPLY_STATES_CALLBACK_PROGRESS,
	BROWSERLIB_REPLY_STATES_CALLBACK_END,
	BROWSERLIB_REPLY_STATES_REPLY_END,
	BROWSERLIB_REPLY_STATES_ALL_END,
	BROWSERLIB_REPLY_STATES
};
/** FocusMove’l
 */
enum {
	/** ƒXƒNƒ[ƒ‹‚Ì‚Ý
	 */
	BROWSERLIB_FOCUSMOVE_NOACTION = 0,
	/** ƒtƒH[ƒJƒXˆÚ“®
	 */
	BROWSERLIB_FOCUSMOVE_SCROLL,
	/** ˆÚ“®‚È‚µ
	 */
	BROWSERLIB_FOCUSMOVE_FOCUS,

	BROWSERLIB_FOCUSMOVES
};

/*-----ƒ}ƒNƒ-----*/

#define TBrowserLib_NotifyErrorProc(self,notify)((self)->fCallBacks->fNotifyErrorProc)(self,notify);
#define TBrowserLib_NotifyContentErrorProc(self,notify)((self)->fCallBacks->fNotifyContentErrorProc)(self,notify);
#define TBrowserLib_NotifyStateChangeProc(self,notify)((self)->fStateChangeProc)(self,notify);
#define TBrowserLib_RequestConnectionProc(self,request)((self)->fCallBacks->fRequestConnectionProc)(self,request);
#define TBrowserLib_RequestExSchemeProc(self,request)((self)->fCallBacks->fRequestExSchemeRequestProc)(self,request);
#define TBrowserLib_RequestAuthProc(self,request)((self)->fCallBacks->fRequestAuthProc)(self,request);
#define TBrowserLib_RequestRedirectConfirmProc(self,request)((self)->fCallBacks->fRequestRedirectConfirmProc)(self,request);
#define TBrowserLib_RequestCookieConfirmProc(self,request)((self)->fCallBacks->fRequestCookieConfirmProc)(self,request);
#define TBrowserLib_RequestHistoryBackForwConfirmProc(self,request)((self)->fCallBacks->fRequestHistoryBackForwConfirmProc)(self,request);
#define TBrowserLib_RequestServerCertConfirmProc(self,request)((self)->fCallBacks->fRequestServerCertConfirmProc)(self,request);
#define TBrowserLib_RequestClientCertSelectProc(self,request)((self)->fCallBacks->fRequestClientCertSelectProc)(self,request);
#define TBrowserLib_RequestStartScriptProc(self, request) (*(self)->fCallBacks->fRequestStartScriptProc)((self), (request))
#define TBrowserLib_HelperProc(self,request)((self)->fCallBacks->fHelperProc)(self,request);
#define TBrowserLib_HelperDataProc(self,request)((self)->fCallBacks->fHelperDataProc)(self,request);
#define TBrowserLib_HelperDoneProc(self,request)((self)->fCallBacks->fHelperDoneProc)(self,request);
#define TBrowserLib_RequestJSAlertProc(self,request)((self)->fCallBacks->fRequestJSAlertProc)(self,request);
#define TBrowserLib_RequestJSConfirmProc(self,request)((self)->fCallBacks->fRequestJSConfirmProc)(self,request);
#define TBrowserLib_RequestJSPromptProc(self,request)((self)->fCallBacks->fRequestJSPromptProc)(self,request);
#ifdef SLIM_CONFIG_DOM
#define TBrowserLib_RequestJSTimeoutProc(self,request)((self)->fCallBacks->fRequestJSTimeoutProc)(self,request);
#endif
#define TBrowserLib_RequestOpenWindowProc(self,request)((self)->fCallBacks->fRequestOpenWindowProc)(self,request);
#define TBrowserLib_RequestCloseWindowProc(self,request)((self)->fCallBacks->fRequestCloseWindowProc)(self,request);
#define TBrowserLib_RequestDeleteWindowProc(self,request)((self)->fCallBacks->fRequestDeleteWindowProc)(self,request);
#ifdef SLIM_CONFIG_USE_WML
#define TBrowserLib_NotifyWMLErrorProc(self,notify)((self)->fCallBacks->fNotifyWMLErrorProc)(self,notify);
#endif
#define TBrowserLib_NotifyInputFormatErrorProc(self,notify)((self)->fCallBacks->fNotifyInputFormatErrorProc)(self,notify);
#define TBrowserLib_NotifyXMLSAXErrorProc(self,notify)((self)->fCallBacks->fNotifyXMLSAXErrorProc)(self,notify);
#define TBrowserLib_RequestGetMediaObjectProc(self,request)((self)->fCallBacks->fRequestGetMediaObjectProc)(self,request);
#define TBrowserLib_RequestGetMediaObjectDeterminProc(self,request)((self)->fCallBacks->fRequestGetMediaObjectDetermineProc)(self,request);
#define TBrowserLib_RequestPostProc(self,request)((self)->fCallBacks->fRequestPostProc)(self,request);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
#define TBrowserLib_RequestWMLSAlertProc(self,notify)((self)->fCallBacks->fRequestWMLSAlertProc)(self,notify);
#define TBrowserLib_RequestWMLSConfirmProc(self,request)((self)->fCallBacks->fRequestWMLSConfirmProc)(self,request);
#define TBrowserLib_RequestWMLSPromptProc(self,request)((self)->fCallBacks->fRequestWMLSPromptProc)(self,request);
#endif
#define TBrowserLib_NotifyPaneStateProc(self,notify)((self)->fCallBacks->fNotifyPaneStateProc)(self,notify);
#define TBrowserLib_NotifyWindowStateProc(self,notify)((self)->fCallBacks->fNotifyWindowStateProc)(self,notify);
#define TBrowserLib_NotifyFrameSetStateProc(self,notify)((self)->fCallBacks->fNotifyFrameSetStateProc)(self,notify);
#define TBrowserLib_RequestSendHTTPRequestProc(self,request)((self)->fCallBacks->fRequestSendHTTPRequestProc)(self,request);
#define TBrowserLib_NotifyChangeBrowsingModeProc(self,notify)((self)->fCallBacks->fNotifyChangeBrowsingModeProc)(self,notify);
#define TBrowserLib_NotifyUIGuidanceProc(self,notify)((self)->fNotifyUIGuidanceProc)(self,notify);
#define TBrowserLib_NotifyStreamStateProc(self,notify)((self)->fCallBacks->fNotifyStreamStateProc)(self,notify);
#define TBrowserLib_NotifyContentStateProc(self,notify)((self)->fCallBacks->fNotifyContentStateProc)(self,notify);
#define TBrowserLib_WackUpCallBackProc(self)(self->fWakeUpCallBackProc)

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
#define TBrowserLib_SwiftNaviParam(self) (&((self)->fSwiftNaviParam))
#endif


/*-----\‘¢‘Ì-----*/

typedef struct TBrowserLib_LocalParam_ TBrowserLib_LocalParam;
struct TBrowserLib_LocalParam_ {
	TBRLocalParam fBase;
	TBrowserLib *fBrowserLib;
};

typedef struct TBrowserLibCountImageArg_ TBrowserLibCountImageArg;

struct TBrowserLibCountImageArg_ {
	TPageDepot *fDepot;
	slim_int fCount;
	slim_int fTotalCount;
	slim_int fInclusionType;
	slim_int fContentType;
	slim_int fCountType;
	slim_int fFlag;
	slim_bool fCheckValidImage;
};

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
struct TBrowserLibPageThumbnail_ {
	slim_int fState;
	slim_int fWidth;
	slim_int fHeight;
	slim_bool fWholeImage;
	TPWSOffScreen fOffscreen;
	TBrowserWindow *fWindow;
	slim_bool fPixelMapInitialized;
	TWWWPixelMap fPixelMap;
};
#endif

/*-----”ñŒöŠJŠÖ”ƒvƒƒgƒ^ƒCƒv-----*/
/* Reply */
#define TBrowserLib_Reply(self) (&self->fReply)
void TBrowserLib_ReplyStatusInit(TBrowserLib *self);
slim_int TBrowserLib_ReplyStatus(TBrowserLib *self);
void TBrowserLib_ReplySetStatus(TBrowserLib *self,slim_int set);

slim_bool TBrowserLibReplyRequestAuth_Init(TBrowserLibReplyRequestAuth *self, slim_char *in_user, slim_char *in_pass);
void TBrowserLibReplyRequestAuth_Tidy(TBrowserLibReplyRequestAuth *self);
slim_int TBrowserLib_ReplyToCommand_RequestAuth(TBrowserLib *self);

slim_bool TBrowserLibReplyRequestJSPrompt_Init(TBrowserLibReplyRequestJSPrompt *self, slim_char* in_value);
void TBrowserLibReplyRequestJSPrompt_Tidy(TBrowserLibReplyRequestJSPrompt *self);
slim_int TBrowserLib_ReplyToCommand_RequestJSPrompt(TBrowserLib *self);

#ifdef SLIM_CONFIG_DOM
void TBrowserLibReplyRequestJSTimeout_Init(TBrowserLibReplyRequestJSTimeout *self, slim_int in_action);
void TBrowserLibReplyRequestJSTimeout_Tidy(TBrowserLibReplyRequestJSTimeout *self);
slim_int TBrowserLib_ReplyToCommand_RequestJSTimeout(TBrowserLib *self);
#endif

void TBrowserLibRequestConnection_Init(TBrowserLibReplyRequestConnection *self,TBrowserLibWindow *in_libwin,TContent *in_content);
void TBrowserLibRequestConnection_Tidy(TBrowserLibReplyRequestConnection *self);
slim_int TBrowserLib_ReplyToCommand_RequestConnection(TBrowserLib *self);

slim_bool TBrowserLibReplyRequestRedirect_Init(TBrowserLibReplyRequestRedirect *self, TURLString in_newurl,TURLString in_url);
void TBrowserLibReplyRequestRedirect_Tidy(TBrowserLibReplyRequestRedirect *self);

slim_bool TBrowserLibReplyRequestHistoryBackForw_Init(TBrowserLibReplyRequestHistoryBackForw *self,TBrowser *in_browser,TBrowserCommand_HistoryBackForw *cmd);
void TBrowserLibReplyRequestHistoryBackForw_Tidy(TBrowserLibReplyRequestHistoryBackForw *self);

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
slim_bool TBrowserLibReplyRequestWMLSPrompt_Init(TBrowserLibReplyRequestWMLSPrompt *self, slim_char* in_value);
void TBrowserLibReplyRequestWMLSPrompt_Tidy(TBrowserLibReplyRequestWMLSPrompt *self);
slim_int TBrowserLib_ReplyToCommand_RequestWMLSPrompt(TBrowserLib *self);
#endif
void TBrowserLib_NotifyPaneState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_state);
void TBrowserLib_NotifyWindowState(TBrowserLib *self,TBrowserWindow *in_window, slim_int in_state);
void TBrowserLib_RequestSendHTTPRequest(TBrowserLib *self, TURLString in_url, slim_int in_method, slim_bool in_repost, TPostData in_post);
void TBrowserLib_NotifyFrameSetState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_state);
void TBrowserLib_NotifyContentState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, TURLString in_url, slim_int in_state);
void TBrowserLib_NotifyStreamState(TBrowserLib *self,TBrowserWindow *in_window, TURLString in_url, slim_int in_state);
slim_bool TBrowserLibReplyRequestOpenWindow_Init(TBrowserLibReplyRequestOpenWindow *self, TFixedString in_targetname,TFixedString in_feature);
void TBrowserLibReplyRequestOpenWindow_Tidy(TBrowserLibReplyRequestOpenWindow *self);

/*ƒR[ƒ‹ƒoƒbƒNˆø”‹zŽû*/
void TBrowserLib_RequestConnection(TBrowserLib *, TBrowserWindow *, TBrowserPane *, slim_int ,slim_int , TURLString, slim_bool, slim_int,slim_int,TBrowserLibRequestConnectionPaneList *);
void TBrowserLib_NotifyError(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_type, slim_int in_code, TURLString in_url);
slim_int TBrowserLib_NotifyStateChange(TBrowserLib *, TBrowserWindow *, slim_int , slim_bool);
void TBrowserLib_NotifyContentError(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_code, slim_int in_status, slim_int in_by, TURLString in_url,slim_int in_method,slim_int in_inclusion);
void TBrowserLib_Helper(TBrowserLib *self, slim_pix in_helperpix);
void TBrowserLib_HelperData(TBrowserLib *self, TBrowserLibDownloadInfo* in_info, slim_int in_len, TStreamContent in_content);
void TBrowserLib_HelperDone(TBrowserLib *self, TBrowserLibDownloadInfo* in_info, TStreamContent in_content);
void TBrowserLib_RequestHistoryBackForwConfirm(TBrowserLib *self, TBrowserWindow* in_window, TURLString in_url);
void TBrowserLib_RequestCookieConfirm(TBrowserLib *self, THTTPCookies *in_cookies, TURLString in_url, TString in_cookie_string);
void TBrowserLib_RequestRedirectConfirm(TBrowserLib *self, TURLString in_url, TURLString in_new_url, slim_int in_status, slim_bool in_inclusion, slim_int in_method);
void TBrowserLib_RequestPost(TBrowserLib *self, TURLString in_url ,TPostData in_postdata);
void TBrowserLib_RequestAuth(TBrowserLib *self, TString realm, TURLString in_url, TString in_user, TString in_pass, slim_int in_target, slim_int in_type, TString in_challenge);
void TBrowserLib_RequestServerCertConfirm(TBrowserLib *self, slim_int in_verify_result, TCertList in_cert_list);
void TBrowserLib_RequestClientCertSelect(TBrowserLib *self, TClientCertList in_cert_list);
void TBrowserLib_RequestStartScript(TBrowserLib *self, TBrowserPane *in_pane);
void TBrowserLib_RequestJSAlert(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TDOMBind *in_bind, TString in_message, TInvokerInfo in_invokerinfo);
void TBrowserLib_RequestJSConfirm(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TDOMBind *in_bind, TString in_message, TInvokerInfo in_invokerinfo);
void TBrowserLib_RequestJSPrompt(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TDOMBind *in_bind, TString in_message, TString in_value, TInvokerInfo in_invokerinfo);
#ifdef SLIM_CONFIG_DOM
void TBrowserLib_RequestJSTimeout(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
#endif
void TBrowserLib_RequestOpenWindow(TBrowserLib *self, TBrowserPane *in_srcpane, TFixedString in_targetname, TFixedString in_feature, slim_int in_by, slim_bool in_withrequest, TContentRequest in_contentrequest, TInvokerInfo in_invokerinfo, TDOMBind *in_bind,slim_bool in_unwanted_popup);
void TBrowserLib_RequestCloseWindow(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_srcpane, slim_int in_by, TInvokerInfo in_invokerinfo);
void TBrowserLib_RequestDeleteWindow(TBrowserLib *self, TAWSWindow in_awswindow, TBrowserWindow *in_window);
#ifdef SLIM_CONFIG_USE_WML
void TBrowserLib_NotifyWMLError(TBrowserLib *self, TURLString in_url, TURLString in_referer, TString in_domain, TString in_path, TString in_message,slim_int in_subtype);
#endif
void TBrowserLib_NotifyInputFormatError(TBrowserLib *self, TBrowserWindow *in_window , TBrowserPane *in_pane, TString in_format, TString in_value);
void TBrowserLib_NotifyXMLSAXError(TBrowserLib *self, TSAXParseException* in_exception);
#ifdef BROWSERLIB_CONFIG_USE_DRM
void TBrowserLib_RequestGetMediaObject(TBrowserLib *self, TBrowserLibMediaObject *in_object);
void TBrowserLib_RequestGetMediaObjectDetermine(TBrowserLib *self, TBrowserLibMediaObject *in_object);
#endif
void TBrowserLib_NotifyUIGuidance(TBrowserLib *self,TBrowserLibWindow *in_libwindow);
void TBrowserLib_RequestExScheme(TBrowserLib *self,TBrowserWindow *in_window,TBrowserPane *in_pane,TURLString in_url,slim_int in_by,slim_int in_subtype);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void TBrowserLib_RequestWMLSAlert(TBrowserLib *self, TString in_message);
void TBrowserLib_RequestWMLSConfirm(TBrowserLib *self, TString in_message);
void TBrowserLib_RequestWMLSPrompt(TBrowserLib *self, TString  in_message, TString in_value);
#endif
void TBrowserLib_NotifyContentState(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane, TURLString in_url, slim_int in_state);
void TBrowserLib_NotifyStreamState(TBrowserLib *self,TBrowserWindow *in_window, TURLString in_url, slim_int in_state);
void TBrowserLib_NotifyChangeBrowsingMode(TBrowserLib *self, TBrowserWindow *in_window);

TBrowserTimer BrowserLib_SetTimer(TBrowserTimerImpl *, slim_int, BrowserTimer_TimerProc , slim_opaque);
slim_bool BrowserLib_KillTimer(TBrowserTimerImpl *, TBrowserTimer);
slim_int BrowserLib_MakeAbsoluteURLSS(TURLSchemeInfoClass *, slim_char *, slim_int ,slim_char *, slim_int , void *, slim_int);
TBrowserWindow * TBrowserLib_LookupBrowserWindow(TBrowserLib *, TAWSWindow);
void TBrowserLib_SetUserAgentString(TBrowserLib *, TString);
slim_int PageInclForeach_FindImageByContent(slim_pix, TPageInclusion *, slim_opaque);
slim_bool TBrowser_PaneImageIsIFM(TBrowser *, TBrowserPane *, TContent);
slim_int BrowserLib_CountImagesProc(slim_pix , TPageInclusion *, slim_opaque);
void TBrowserLib_CheckSecureContentRequest(TBrowserLib *, TBrowserWindow *, TURLString);
void TBrowserLib_AddLibWindow(TBrowserLib *, TBrowserLibWindow *, TBrowserWindow *);
slim_int TBrowserLib_DeleteLibWindow(TBrowserLib *, TBrowserWindow *);
TBrowserLibWindow * TBrowserLib_FindLibWindow(TBrowserLib *, TBrowserWindow *);
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
void TBrowserLib_LibWindowRenovateInit(TBrowserLib *);
#endif
void TBrowserLib_AddDownloadInfo(TBrowserLib *, TBrowserLibDownloadInfo *);

slim_int TBrowserLib_DeleteDownloadInfo(TBrowserLib *, TBrowserLibDownloadInfo *);
TBrowserLibDownloadInfo * TBrowserLib_FindDownloadInfoByHelperPix(TBrowserLib *, slim_pix);
slim_int TBrowserLib_ProcessSetLocation(TBrowserLib *);
slim_int TBrowserLib_CallBrCmdHook(TBrowserLib *, TBrowserCommand *, TBrowserReply *);
void TBrowserLib_ProcessNotifyContentError(TBrowserLib *);
void TBrowserLib_ProcessStartPlugin(TBrowserLib *);
void TBrowserLib_ProcessNotifyPaneState(TBrowserLib *);
void TBrowserLib_ProcessNotifyWindowState(TBrowserLib *);
void TBrowserLib_ProcessNotifyHelperTypeAvail(TBrowserLib *);
void TBrowserLib_ProcessQueryRequestinclusion(TBrowserLib *);
slim_int TBrowserLib_ProcessNotifyHelperProgressInfo(TBrowserLib *);
void TBrowserLib_ProcessHistoryBackForw(TBrowserLib *);
slim_int BrowserLib_HandleCommand(TBrowserCommandHandler *, TBrowserCommand *, TBrowserReply *);
slim_int TBrowserLib_FocusMove(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_dir,slim_int in_key,slim_int in_char,slim_int in_modifier);
slim_int BrowserLib_FindInclusionProc(slim_pix, TPageInclusion *, slim_opaque );
slim_pix BrowserLib_FindInclusion(TPageDepot *, TURLString);
slim_int GIF_SkipDataSubblocks(slim_char *, slim_int, slim_char **, slim_int *,slim_char *);
slim_int GIF89a_IsReDistributable(slim_char *, slim_int);
slim_int JPEG_IsReDistributable(slim_char *, slim_int);
slim_bool ImageDecoder_IsReDistributable(slim_byte *, slim_int);
slim_bool TContent_IsReDistributable(TContent);
slim_bool TBrowserPane_ElementAttrValToRawString(TBrowserPane *, slim_pix, slim_char *, slim_int, TString *);
TString BrowserLib_ZapInvalidChars(TString , slim_bool (*)(TI18NChar *));
slim_bool BrowserLib_InvalidCharsForKanaAttr(TI18NChar *);
slim_bool BrowserLib_InvalidCharsForEmailAttr(TI18NChar *);
slim_bool BrowserLib_InvalidCharsForTelbookAttr(TI18NChar *);
TString BrowserLib_EncodeMailToURL(TString);
void TBrowserLib_ProcessCookieDialog(TBrowserLib *);
slim_int TBrowserLib_ProcessRedirectDialog(TBrowserLib *);
void TBrowserLib_ProcessPostDialog(TBrowserLib *);
void TBrowserLib_ProcessAuthDialog(TBrowserLib *);
void TBrowserLib_ProcessServerCertConfirmDialog(TBrowserLib *);
void TBrowserLib_ProcessClientCertSelectDialog(TBrowserLib *);
void TBrowserLib_ProcessStartScript(TBrowserLib *self);
void TBrowserLib_ProcessJSAlertDialog(TBrowserLib *);
void TBrowserLib_ProcessJSConfirmDialog(TBrowserLib *);
void TBrowserLib_ProcessJSPromptDialog(TBrowserLib *);
#ifdef SLIM_CONFIG_DOM
void TBrowserLib_ProcessJSTimeoutDialog(TBrowserLib *);
void TBrowserLib_ProcessJSHTTPRequest(TBrowserLib *self);
#endif
void TBrowserLib_ProcessOpenWindow(TBrowserLib *);
void TBrowserLib_ProcessCloseWindow(TBrowserLib *);
void TBrowserLib_ProcessNotifyDeleteWindow(TBrowserLib *);
void TBrowserLib_ProcessNotifyXMLSAXError(TBrowserLib *);
#ifdef SLIM_CONFIG_USE_WML
void TBrowserLib_ProcessNotifyWMLError(TBrowserLib *);
#endif
void TBrowserLib_ProcessNotifyError(TBrowserLib *);
void TBrowserLib_ProcessNotifyInputFormatError(TBrowserLib *);
void TBrowserLib_ProcessNotifyHelperDone(TBrowserLib *self);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void TBrowserLib_ProcessWMLSAlertDialog(TBrowserLib *);
void TBrowserLib_ProcessWMLSConfirmDialog(TBrowserLib *);
void TBrowserLib_ProcessWMLSPromptDialog(TBrowserLib *);
#endif
void TBrowserLib_ProcessNotifyFrameSet(TBrowserLib *);
void TBrowserLib_ProcessConnectDialog(TBrowserLib *);
void TBrowserLib_ProcessNotifyContentState(TBrowserLib *);
void TBrowserLib_ProcessNotifyStreamState(TBrowserLib *);
void TBrowserLib_ProcessNotifyChangeBrowsingMode(TBrowserLib *);

slim_bool TString_IsNoSave(TString);
slim_int TBrowserLib_ReplyToCommand(TBrowserLib *);
void TBrowserLib_ReplyCheckInit(TBrowserLib *, slim_int);
slim_int TBrowserLib_ReplyCheck(TBrowserLib *, slim_int);
slim_bool TBrowserLib_HandleKeyEnter(TBrowserLib *, TBrowserPane *,slim_int,slim_int,slim_int,slim_int);
slim_bool TBrowserLib_HandleKeyNum(TBrowserLib *,TBrowserPane *,slim_int,slim_int,slim_int,slim_int);
slim_int TBrowserLib_InsertFileSchemePrefix(TBrowserLib *, slim_char *, slim_char **);
void TBrowserMain_BackGroundOnTimer(slim_opaque);
slim_bool TBrowserMain_BackGroundKillTimer(TBrowserMain *);
slim_bool TBrowserMain_BackGroundSetTimer(TBrowserMain *, slim_int);
slim_bool TBrowserLib_ObjectTagInfo(TBrowserLib *, TBrowserPane *, slim_pix , slim_char *, slim_int, TString *, TBrowserLibObjectParamInfo *);
slim_int GetMediaObject(TDRMManager *, TContent, TDRMUsageContext *, TDRMMediaObject *);
slim_int Browser_HandleDRMContent(TContentHandler_Callback *, TContent , TBrowserPane *);
slim_bool TBrowser_RegisterDRMContentHandler(TBrowser *);
void TBrowserLibWindow_RefreshCountInc(TBrowserLibWindow *);
void TBrowserLibWindow_RefreshCountReset(TBrowserLibWindow *);
slim_int iTFilepChannel_DefaultDoOpen(iTFilepChannel *, TContentSpec, TURLString);
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
slim_int iTDVBChannel_DefaultDoOpen(iTDVBChannel *, TContentSpec, TURLString);
#endif
slim_int TBrowserLib_SetLocationWithPost(TBrowserLib *self, slim_char *in_url, TBrowserWindow *in_window, slim_int in_flag,	slim_int in_encoding, slim_byte *in_data, slim_int in_data_len,	slim_int in_prefered_content_type);
#ifdef BROWSERLIB_CONFIG_USE_DRM
slim_bool slim_drm_object_mimetype(slim_char *in_header, slim_int in_headerlen, slim_vhandle in_content, slim_int in_contentlen, slim_int in_contenttype, slim_int *out_mimetype, slim_int *out_drmtype);
slim_int SetMediaObject(TDRMManager *self, TContent in_cont, TDRMUsageContext *in_ctx, TDRMMediaObject *in_mediaobj,TBrowserLibMediaObject *out_libobj);
#endif
void TBrowserLib_CheckUpdateUIGuidance(TBrowserLib *self, TBrowserPane *in_pane);
slim_bool TBrowserLib_CheckHistoryCache(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n);
slim_bool TBrowserLib_IsReDistributable(TBrowserLib *self,TContent in_content);
slim_bool TBrowserLib_IgnoreHttpHeaderStatusCode(TBrowserLib *self, slim_char* in_status);
slim_int TBrowserLib_ProgressX(TBrowserLib *self);
slim_bool TBrowser_PreRenovateAbortCheck(TBrowser *in_browser);
slim_bool TBrowserLib_DownloadParam(TBrowserLib *self,TBrowserLibDownloadInfo *in_info,TBrowserLibDownloadParamInfo *out_info);
slim_bool TBrowserLib_MakeDownloadInfo(TBrowserLib *self,slim_int in_id,slim_pix in_helperpix,TBrowserLibDownloadInfo* out_info);
void TBrowserLib_PaneCountInclusionEx(TBrowserLib* self,TBrowserPane* in_pane,TBrowserLibCountImageArg *inout_arg);
void TBrowserLib_WindowCountInclusionEx(TBrowserLib* self,TBrowserWindow* in_window,TBrowserLibCountImageArg *inout_arg);
void TBrowserLib_SetLastProgressPercent(TBrowserLib *self,TBrowserWindow* in_window,slim_int in_percent);
slim_int TBrowserLib_LastProgressPercent(TBrowserLib *self,TBrowserWindow* in_window);
slim_int TBrowserLib_CheckHistoryMethod(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n);
slim_int TBrowserLib_ReplyToCommandWithStateCheck(TBrowserLib *self,slim_int in_state);
slim_bool TBrowserLib_PaneImageContentInfo(TBrowserLib *self,TBrowserPane* in_pane,TContent in_content,TBrowserLibImageInfo *out_info);
#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
slim_bool TBrowserLib_SetBGSoundInfo(TBrowserLib* self, TBrowserPane* in_pane, slim_pix in_outlinepix, TBrowserLibBGSoundInfo *outinfo,TContent in_content);
slim_int TString_GetBGSoundBalanceValue(TString in_value);
slim_int TString_GetBGSoundVoluneValue(TString in_value);
slim_int TString_GetBGSoundLoopValue(TString in_value);
slim_pix TBrowser_GetBGSoundOutlinePix(TBrowser *self, TBrowserPane *in_pane, slim_pix in_focus_target);
#endif
slim_bool TBrowserLib_WindowIsContentPageSave(TBrowserLib *self, TBrowserWindow *in_window);
TString TBrowserLib_PaneMakeTitle(TBrowserLib *self, TBrowserPane *in_pane);
slim_bool TBrowserLib_PaneIsContentPageSave(TBrowserLib *self,TBrowserPane *in_pane);
slim_bool TBrowserLib_BrowserWindow_Init(TBrowserLib *self,TBrowserWindow *in_window, TBrowserWindow *in_parent_window);
void TBrowserLib_BrowserWindow_Tidy(TBrowserLib *self,TBrowserWindow *in_window);
slim_bool BrowserWindow_Init(TBrowserWindow *self,TBrowserWindowClass *in_class,TBrowser *in_browser,TAWSWindow in_aws_mainframe,TAWSSplitter in_aws_splitter,TAWSPane in_aws_pane,TBrowserWindow *in_parent_window,slim_int in_device_type);
void BrowserWindow_Tidy(TBrowserWindow *self);
slim_bool BrowserViewerWindow_Init(TBrowserWindow *self,TBrowserWindowClass *in_class,TBrowser *in_browser,TAWSWindow in_aws_mainframe,TAWSSplitter in_aws_splitter,TAWSPane in_aws_pane,TBrowserWindow *in_parent_window,slim_int in_device_type);
void BrowserViewerWindow_Tidy(TBrowserWindow *self);
TBrowserPane* TBrowserLib_WindowSearchPrevFrame(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_bool in_ignore_iframe);
TBrowserPane* TBrowserLib_WindowSearchNextFrame(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_bool in_ignore_iframe);
TBrowserPane* TBrowserLib_WindowRootIFrame(TBrowserWindow *in_window, TBrowserPane *in_pane);
slim_bool TSavedPageDataFeeder_IsThereProc(TSavedPageDataFeeder *self, TSavedPageDataID in_id);
slim_int TSavedPageDataFeeder_FeedProc(TSavedPageDataFeeder *self, TSavedPageDataID in_id, TBrowserPageSaveInfo *inout_info);
TBrowserLibDownloadInfo * TBrowserLib_FindDownloadInfo(TBrowserLib *, slim_int);
slim_int TBrowserLib_PrepareRetryRequest(TBrowserLib *self, TContentRequest *in_request, TBrowserPane *in_src_pane, TBrowserPane *in_target_pane);

slim_bool TBrowserLib_SetFocusHandler(TBrowserLib *self,TFocusHandler *in_handler);
slim_bool TBrowserLib_SetFocusHandlerJump(TBrowserLib *self);
TFocusHandler* TBrowserLib_GetFocusHandlerJump(TBrowserLib *self);
slim_bool TBrowserLib_WindowSetFocusHandler(TBrowserLib *self,TBrowserWindow *in_window,TFocusHandler *in_handler);
TFocusHandler* TBrowserLib_FocusHandler(TBrowserLib *self);
TFocusHandler* TBrowserLib_WindowFocusHandler(TBrowserLib *self,TBrowserWindow *in_window);

#define TBrowserLib_SetRedirectURL(self, url) ((self)->fRedirectURL = (url))
#define TBrowserLib_RedirectURL(self) ((self)->fRedirectURL)

#define TBrowserLib_SetContentErrorPane(self, pane) ((self)->fContentErrorPane = (pane))
#define TBrowserLib_ContentErrorPane(self) ((self)->fContentErrorPane)

/* Main‰Šú‰» */
void TBrowserLib_SetMainInitilizeProc(TBrowserLib* self,TBrowserLib_Main_InitializeProc in_proc);

/* BrowserLibŽæ“¾—pƒAƒNƒZƒT */
TBrowserLib* TBrowser_BrowserLib(TBrowser *self);

/* ƒvƒƒpƒeƒB’l ƒ}ƒNƒ */
#define TBrowserLib_Property(self) ((self)->fProperty)
#define TBrowserLib_PropertyUserAgent(self) ((self)->fProperty.fUserAgent)
#define TBrowserLib_PropertySetUserAgent(self,in_set) ((self)->fProperty.fUserAgent = (in_set))
#define TBrowserLib_PropertyFileSchemePrefix(self) ((self)->fProperty.fFileSchemePrefix)
#define TBrowserLib_PropertySetFileSchemePrefix(self,in_set) ((self)->fProperty.fFileSchemePrefix = (in_set))
#define TBrowserLib_PropertyAuthFileName(self) ((self)->fProperty.fAuthFileName)
#define TBrowserLib_PropertySetAuthFileName(self,in_set) ((self)->fProperty.fAuthFileName = (in_set))
#define TBrowserLib_PropertyCookieFileName(self) ((self)->fProperty.fCookieFileName)
#define TBrowserLib_PropertySetCookieFileName(self,in_set) ((self)->fProperty.fCookieFileName = (in_set))
#define TBrowserLib_PropertyVisitListName(self) ((self)->fProperty.fVisitList.fVisitListName)
#define TBrowserLib_PropertyVisitListChecksum(self) ((self)->fProperty.fVisitList.fVisitListChecksum)
#define TBrowserLib_PropertyVisitListAutoSave(self) ((self)->fProperty.fVisitList.fAutoSave)
#define TBrowserLib_PropertySetVisitListName(self, in_set) ((self)->fProperty.fVisitList.fVisitListName = (in_set))
#define TBrowserLib_PropertySetVisitListChecksum(self, in_set) ((self)->fProperty.fVisitList.fVisitListChecksum = (in_set))
#define TBrowserLib_PropertySetVisitListAutoSave(self, in_set) ((self)->fProperty.fVisitList.fAutoSave = (in_set))
#define TBrowserLib_PropertySetMovePageHScroll(self,in_set)((self)->fProperty.fMovePageHScroll = (in_set))
#define TBrowserLib_PropertySetMoveHScroll(self,in_set)((self)->fProperty.fMoveHScroll = (in_set))
#define TBrowserLib_PropertySetMovePageWScroll(self,in_set)((self)->fProperty.fMovePageWScroll = (in_set))
#define TBrowserLib_PropertySetMoveWScroll(self,in_set)((self)->fProperty.fMoveWScroll = (in_set))
#define TBrowserLib_PropertySetHelperDownloadConsume(self,in_set)((self)->fProperty.fHelperDownloadConsume = (in_set))
#define TBrowserLib_PropertyHelperDownloadConsume(self)((self)->fProperty.fHelperDownloadConsume)
#define TBrowserLibWindow_PropertySetMovePageHScroll(self,in_set)((self)->fProperty.fMovePageHScroll = (in_set))
#define TBrowserLibWindow_PropertySetMoveHScroll(self,in_set)((self)->fProperty.fMoveHScroll = (in_set))
#define TBrowserLibWindow_PropertySetMovePageWScroll(self,in_set)((self)->fProperty.fMovePageWScroll = (in_set))
#define TBrowserLibWindow_PropertySetMoveWScroll(self,in_set)((self)->fProperty.fMoveWScroll = (in_set))
#define TBrowserLibWindow_PropertyMovePageHScroll(self)((self)->fProperty.fMovePageHScroll)
#define TBrowserLibWindow_PropertyMovePageWScroll(self)((self)->fProperty.fMovePageWScroll)
#define TBrowserLibWindow_PropertyMoveHScroll(self)((self)->fProperty.fMoveHScroll)
#define TBrowserLibWindow_PropertyMoveWScroll(self)((self)->fProperty.fMoveWScroll)
#define TBrowserLib_PropertyKeyRepeatInitialDelay(self) ((self)->fProperty.fKeyRepeatInitialDelay)
#define TBrowserLib_PropertyKeyRepeatDelay(self) ((self)->fProperty.fKeyRepeatDelay)
#define TBrowserLib_PropertySetKeyRepeatInitialDelay(self,in_set) ((self)->fProperty.fKeyRepeatInitialDelay = (in_set))
#define TBrowserLib_PropertySetKeyRepeatDelay(self,in_set) ((self)->fProperty.fKeyRepeatDelay = (in_set))
#define TBrowserLib_PropertyEnableHTTPByteRangeRequest(self,in_set) ((self)->fProperty.fEnableHTTPByteRangeRequest = (in_set))
#define TBrowserLib_PropertyHTTPByteRangeRequest(self) ((self)->fProperty.fEnableHTTPByteRangeRequest)

/* ƒfƒtƒHƒ‹ƒgˆ— */
slim_int TBrowserLib_DefaultWindowPageSave(TBrowserLib *self, TBrowserWindow *in_window, slim_int *inout_len, slim_char *out_buf, slim_int in_flag);
slim_int TBrowserLib_DefaultWindowSetImageSaveMode(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_op);
slim_bool TBrowserLib_DefaultPaneHandleKeyEvent(TBrowserLib *, TBrowserPane *, slim_int , slim_int, slim_int, slim_int);
slim_bool TBrowserLibWindow_DefaultEnhancingDataInitialize(TBrowserLibWindow *);
slim_bool TBrowserLibWindow_DefaultEnhancingDataTidy(TBrowserLibWindow *);
slim_int TBrowserLib_DefaultWindowPageInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TBrowserLibPageInfo *out_info);
slim_bool TBrowserLib_DefaultNeedConnection(TBrowserLib *self, TBrowserWindow* in_window, TContentRequest* in_ContentRequest);
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
void TBrowserLib_DefaultUIEventHandlerInitialize(TBrowserLib *self, TUIEventHandler *in_handler);
#endif
slim_bool TBrowserLib_DefaultIsImageNoSave(TBrowserLib *self, TBrowserPane *in_pane,TContent in_content);
slim_bool TBrowserLib_DefaultWindowDeselectFrame(TBrowserLib *self, TBrowserWindow *in_window);
slim_bool TBrowserLib_DefaultWindowSelectFrame(TBrowserLib *self,TBrowserWindow* in_window, TBrowserPane *in_pane);
void TBrowserLib_DefaultUpdateHistory(TBrowserLib *self,TBrowserHistory *in_history,TBrowserPane *in_pane,TContentRequest *in_req);
slim_bool TBrowserLib_DefaultKeyPress(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier);
slim_bool TBrowserLib_DefaultKeyRelease(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier);
slim_bool TBrowserLib_DefaultKeyChar(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier);

/*-----ƒuƒ‰ƒEƒULibŠg’£ŠÖ”ƒvƒƒgƒ^ƒCƒv-----*/
#define TBrowserLib_PvEnhancingFunc(self) ((TBrowserLibPvEnhancingFunc*)self->fEnhancingFunc)
#define TBrowserLib_Function_ProcessNotifyWindowState(self) TBrowserLib_PvEnhancingFunc(self)->fProcessNotifyWindowState(self)
#define TBrowserLib_Function_LibWindowEnhancingDataInitialize(self,in_libWindow) TBrowserLib_PvEnhancingFunc(self)->fLibWindowEnhancingDataInitialize(in_libWindow)
#define TBrowserLib_Function_LibWindowEnhancingDataTidy(self,in_libWindow)  TBrowserLib_PvEnhancingFunc(self)->fLibWindowEnhancingDataTidy(in_libWindow)
#define TBrowserLib_Function_RequestExScheme(self, in_window, in_pane, in_url,in_by,in_subtype) TBrowserLib_PvEnhancingFunc(self)->fRequestExScheme(self, in_window, in_pane, in_url,in_by,in_subtype)
#define TBrowserLib_Function_WindowPageSave(self, in_window, inout_len,out_buf,in_flag) TBrowserLib_PvEnhancingFunc(self)->fWindowPageSave(self, in_window, inout_len,out_buf,in_flag)
#define TBrowserLib_Function_IsReDistributable(self, in_content) TBrowserLib_PvEnhancingFunc(self)->fIsReDistributable(self, in_content)
#define TBrowserLib_Function_KeepObjectElement(self,in_window) TBrowserLib_PvEnhancingFunc(self)->fKeepObjectElement(self, in_window)
#define TBrowserLib_Function_RememberObjectElement(self,in_window) TBrowserLib_PvEnhancingFunc(self)->fRememberObjectElement(self, in_window)
#define TBrowserLib_Function_IsKeepObjectElement(self) TBrowserLib_PvEnhancingFunc(self)->fKeepObjectElement
#define TBrowserLib_Function_IsRememberObjectElement(self) TBrowserLib_PvEnhancingFunc(self)->fRememberObjectElement
#define TBrowserLib_Function_IgnoreHttpHeaderStatusCode(self,in_status) TBrowserLib_PvEnhancingFunc(self)->fIgnoreHttpHeaderStatusCode(self, in_status)
#define TBrowserLib_Function_IsIgnoreHttpHeaderStatusCode(self) TBrowserLib_PvEnhancingFunc(self)->fIgnoreHttpHeaderStatusCode
#define TBrowserLib_Function_Progress(self) TBrowserLib_PvEnhancingFunc(self)->fProgress(self)
#define TBrowserLib_Function_UpdateUIGuidance(self, in_pane, out_uiguidance) TBrowserLib_PvEnhancingFunc(self)->fUpdateUIGuidance(self, in_pane, out_uiguidance)
#define TBrowserLib_Function_WindowSetImageSaveMode(self, in_window, in_pane, in_op) TBrowserLib_PvEnhancingFunc(self)->fWindowSetImageSaveMode(self, in_window, in_pane, in_op)
#define TBrowserLib_Function_WindowPageInfo(self, in_window, in_pane, out_info) TBrowserLib_PvEnhancingFunc(self)->fWindowPageInfo(self, in_window, in_pane, out_info)
#define TBrowserLib_Function_RequestRedirectConfirm(self, url, newurl,status,inclusion,method) TBrowserLib_PvEnhancingFunc(self)->fRequestRedirectConfirm(self, url, newurl,status,inclusion,method)
#define TBrowserLib_Function_NeedConnection(self, window, content_request) TBrowserLib_PvEnhancingFunc(self)->fNeedConnection(self, window, content_request)
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
#define TBrowserLib_Function_UIEventHandlerInitialize(self, in_handler) TBrowserLib_PvEnhancingFunc(self)->fUIEventHandlerInitialize(self,in_handler)
#endif
#define TBrowserLib_Function_IsImageNoSave(self, pane, content) TBrowserLib_PvEnhancingFunc(self)->fIsImageNoSave(self, pane, content)
#define TBrowserLib_Function_WindowSelectFrame(self, window, pane) TBrowserLib_PvEnhancingFunc(self)->fWindowSelectFrame(self, window, pane)
#define TBrowserLib_Function_WindowDeselectFrame(self, window) TBrowserLib_PvEnhancingFunc(self)->fWindowDeselectFrame(self, window)
#define TBrowserLib_Function_UpdateHistory(self, history,pane,req) TBrowserLib_PvEnhancingFunc(self)->fUpdateHistory(self, history, pane, req)
#define TBrowserLib_Function_KeyPress(self,in_pane, in_key, in_char, in_modifier) TBrowserLib_PvEnhancingFunc(self)->fKeyPress(self,in_pane, in_key, in_char, in_modifier);
#define TBrowserLib_Function_KeyRelease(self,in_pane, in_key, in_char, in_modifier) TBrowserLib_PvEnhancingFunc(self)->fKeyRelease(self,in_pane, in_key, in_char, in_modifier);
#define TBrowserLib_Function_KeyChar(self,in_pane, in_key, in_char, in_modifier) TBrowserLib_PvEnhancingFunc(self)->fKeyChar(self,in_pane, in_key, in_char, in_modifier);

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
/* Visited Page Thumbnail */
typedef void (*TBrowserLib_GainVisitedPageThumbnailSizeProc)(TBrowserLib *self, slim_opaque in_userdata, TBrowserWindow *in_window, TRect *out_rect, slim_int *out_width, slim_int *out_height);
void TBrowserLib_SetGainVisitedPageThumbnailSizeProc(TBrowserLib *self, TBrowserLib_GainVisitedPageThumbnailSizeProc in_proc);
#endif
void TBrowserLib_CreateVisitedPageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_force);

#ifdef BROWSERLIB_CONFIG_USE_JAD
slim_bool TNSPlugin_RegisterJadClass(TNSPlugin *self);
#endif

typedef struct TBrowserLibPvEnhancingFunc_ TBrowserLibPvEnhancingFunc;

struct TBrowserLibPvEnhancingFunc_ {
	/* ƒEƒBƒ“ƒhƒEƒXƒe[ƒ^ƒX•Ï‰»Žžˆ— */
	void (*fProcessNotifyWindowState)(TBrowserLib *);
	/* ƒEƒBƒ“ƒhƒE–ˆŠg’£ƒf[ƒ^‰Šú‰»ˆ— */
	slim_bool (*fLibWindowEnhancingDataInitialize)(TBrowserLibWindow *);
	/* ƒEƒBƒ“ƒhƒE–ˆŠg’£ƒf[ƒ^I—¹ˆ— */
	slim_bool (*fLibWindowEnhancingDataTidy)(TBrowserLibWindow *);
	/* Ex ExSchemeRequest*/
	void (*fRequestExScheme)(TBrowserLib *,TBrowserWindow *, TBrowserPane *,TURLString ,slim_int,slim_int);
	/* PageSave */
	slim_int (*fWindowPageSave)(TBrowserLib *,TBrowserWindow *,slim_int *,slim_char *,slim_int);
	/* IsReDistributable */
	slim_bool (*fIsReDistributable)(TBrowserLib *,TContent);
	/* UpdateUIGuidance */
	slim_bool (*fUpdateUIGuidance)(TBrowserLib *, TBrowserPane *, slim_int *);
	/* Keep Object Element */
	slim_bool (*fKeepObjectElement)(TBrowserLib *, TBrowserWindow*);
	/* Remember Object Elemect */
	void (*fRememberObjectElement)(TBrowserLib *, TBrowserWindow*);
	/* IGNORE_HTTP_HEADER_STATUS_CODE */
	slim_bool (*fIgnoreHttpHeaderStatusCode)(TBrowserLib * ,slim_char *);
	/* Progress *//* uguu */
	slim_int (*fProgress)(TBrowserLib *);
	/* SetImageSaveMode */
	slim_int (*fWindowSetImageSaveMode)(TBrowserLib *, TBrowserWindow *, TBrowserPane *, slim_int);
	/* PageInfo */
	slim_int (*fWindowPageInfo)(TBrowserLib *,TBrowserWindow *,TBrowserPane *,TBrowserLibPageInfo *);
	/* RequestRedirectConfirm */
	void (*fRequestRedirectConfirm)(TBrowserLib *,TURLString,TURLString,slim_int,slim_bool,slim_int);
	/* NeedConnection */
	slim_bool (*fNeedConnection)(TBrowserLib *self, TBrowserWindow* in_window, TContentRequest* in_ContentRequest);
	/* UIEventHandlerInitialize */
	void (*fUIEventHandlerInitialize)(TBrowserLib *self, TUIEventHandler *in_handler);
	/* IsImageNoSave */
	slim_bool (*fIsImageNoSave)(TBrowserLib* self,TBrowserPane *in_pane,TContent in_content);
	/* WindowSelectFrame */
	slim_bool (*fWindowSelectFrame)(TBrowserLib *self,TBrowserWindow *in_window, TBrowserPane *in_pane);
	/* WindowDeselectFrame */
	slim_bool (*fWindowDeselectFrame)(TBrowserLib *self,TBrowserWindow* in_window);
	/* Update History */
	void (*fUpdateHistory)(TBrowserLib *self,TBrowserHistory *in_history,TBrowserPane *in_pane,TContentRequest *in_req);
	/* Key Press */
	slim_bool (*fKeyPress)(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier);
	/* Key Down */
	slim_bool (*fKeyRelease)(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier);
	/* Key Char */
	slim_bool (*fKeyChar)(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier);
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	/* Visited Page Thumbnail */
	TBrowserLib_GainVisitedPageThumbnailSizeProc fGainVstPageThumbnailSizeProc;
#endif
};

/* ƒRƒA‚ª’ñ‹Ÿ‚µ‚Ä‚¢‚éƒR[ƒ‹ƒoƒbƒN‚ðŽg‚¤‚Æ‚« UserData‚É“ü‚ê‚é\‘¢‘Ì */
struct TBrowserLib_CallBackUserData_ {
	TBrowserLib* fLib;
	TBrowserWindow* fWindow;
	TBrowserPane* fPane;
};
typedef struct TBrowserLib_CallBackUserData_ TBrowserLib_CallBackUserData;


/*----- ƒfƒtƒHƒ‹ƒgƒR[ƒ‹ƒoƒbƒNŠÖ” -----*/
void TBrowserLib_DefaultNotifyError(TBrowserLib *self,TBrowserLibNotifyError *in_notify);
void TBrowserLib_DefaultNotifyContentError(TBrowserLib *self,TBrowserLibNotifyContentError *in_notify);
void TBrowserLib_DefaultNotifyStateChange(TBrowserLib *self,TBrowserLibNotifyStateChange *in_notify);
void TBrowserLib_DefaultRequestConnection(TBrowserLib *self,TBrowserLibRequestConnection *in_request);
void TBrowserLib_DefaultRequestExSchemeRequest(TBrowserLib *self,TBrowserLibRequestExScheme *in_notify);
void TBrowserLib_DefaultRequestAuth(TBrowserLib *self,TBrowserLibRequestAuth *in_request);
void TBrowserLib_DefaultRequestRedirectConfirm(TBrowserLib *self,TBrowserLibRequestRedirectConfirm *in_request);
void TBrowserLib_DefaultRequestCookieConfirm(TBrowserLib *self,TBrowserLibRequestCookieConfirm *in_request);
void TBrowserLib_DefaultRequestHistoryBackForwConfirm(TBrowserLib *self,TBrowserLibRequestHistoryBackForwConfirm *in_request);
void TBrowserLib_DefaultRequestServerCertConfirm(TBrowserLib *self,TBrowserLibRequestServerCertConfirm *in_request);
void TBrowserLib_DefaultRequestClientCertSelect(TBrowserLib *self,TBrowserLibRequestClientCertSelect *in_request);
void TBrowserLib_DefaultRequestStartScript(TBrowserLib *self, TBrowserLibRequestStartScript *in_request);
void TBrowserLib_DefaultHelper(TBrowserLib *self,TBrowserLibHelper *in_request);
void TBrowserLib_DefaultRequestJSAlert(TBrowserLib *self,TBrowserLibRequestJSAlert *in_notify);
void TBrowserLib_DefaultRequestJSConfirm(TBrowserLib *self,TBrowserLibRequestJSConfirm *in_request);
void TBrowserLib_DefaultRequestJSPrompt(TBrowserLib *self,TBrowserLibRequestJSPrompt *in_request);
#ifdef SLIM_CONFIG_DOM
void TBrowserLib_DefaultRequestJSTimeout(TBrowserLib *self,TBrowserLibRequestJSTimeout *in_request);
#endif
void TBrowserLib_DefaultRequestOpenWindow(TBrowserLib *self,TBrowserLibRequestOpenWindow *in_request);
void TBrowserLib_DefaultRequestCloseWindow(TBrowserLib *self,TBrowserLibRequestCloseWindow *in_request);
void TBrowserLib_DefaultRequestDeleteWindow(TBrowserLib *self,TBrowserLibRequestDeleteWindow *in_request);
#ifdef SLIM_CONFIG_USE_WML
void TBrowserLib_DefaultNotifyWMLError(TBrowserLib *self,TBrowserLibNotifyWMLError *in_notify);
#endif
void TBrowserLib_DefaultNotifyInputFormatError(TBrowserLib *self,TBrowserLibNotifyInputFormatError *in_notify);
void TBrowserLib_DefaultNotifyXMLSAXError(TBrowserLib *self,TBrowserLibNotifyXMLSAXError *in_notify);
void TBrowserLib_DefaultRequestPost(TBrowserLib *self,TBrowserLibRequestRequestPost *in_request);
#ifdef BROWSERLIB_CONFIG_USE_DRM
void TBrowserLib_DefaultRequestGetMediaObject(TBrowserLib *self,TBrowserLibRequestGetMediaObject *in_request);
void TBrowserLib_DefaultRequestGetMediaObjectDetermine(TBrowserLib *self,TBrowserLibRequestGetMediaObjectDetermine *in_request);
#endif
void TBrowserLib_DefaultNotifyUIGuidance(TBrowserLib *self,TBrowserLibNotifyUIGuidance *in_notify);
void TBrowserLib_DefaultWakeUpCallBack(TBrowserLib *self);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void TBrowserLib_DefaultRequestWMLSAlert(TBrowserLib *self, TBrowserLibRequestWMLSAlert *in_notify);
void TBrowserLib_DefaultRequestWMLSConfirm(TBrowserLib *self, TBrowserLibRequestWMLSConfirm *in_request);
void TBrowserLib_DefaultRequestWMLSPrompt(TBrowserLib *self, TBrowserLibRequestWMLSPrompt *in_request);
#endif
void TBrowserLib_DefaultNotifyPaneState(TBrowserLib *self,TBrowserLibNotifyPaneState *in_notify);
void TBrowserLib_DefaultNotifyWindowState(TBrowserLib *self,TBrowserLibNotifyWindowState *in_notify);
void TBrowserLib_DefaultNotifyFrameSetState(TBrowserLib *self,TBrowserLibNotifyFrameSetState *in_notify);
void TBrowserLib_DefaultRequestSendHTTPRequest(TBrowserLib *self,TBrowserLibRequestSendHTTPRequest *in_request);
void TBrowserLib_DefaultNotifyContentState(TBrowserLib *self,TBrowserLibNotifyContentState *in_notify);
void TBrowserLib_DefaultNotifyStreamState(TBrowserLib *self,TBrowserLibNotifyStreamState *in_notify);
void TBrowserLib_DefaultNotifyChangeBrowsingMode(TBrowserLib *self,TBrowserLibNotifyChangeBrowsingMode *in_notify);

/* internal use only */
slim_int TBrowserMain_BackGroundProgress(TBrowserMain *self);

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
/* plate + VirtualPointer */
void TBrowserLib_PlateVP_GetVPPref(TBrowserLib *self, TPointerHandlerPref *out_pref);
void TBrowserLib_PlateVP_SetVPPref(TBrowserLib *self, TPointerHandlerPref *in_pref);
#endif

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
/* Memory Crisis Recovery */
slim_bool TBrowserLib_MemoryCrisisRecovery_Initialize(TBrowserLib *self);
void TBrowserLib_MemoryCrisisRecovery_Finalize(TBrowserLib *self);
void TBrowserLib_MemoryCrisisRecoveryInfo_SetMemoryCrisisOccurred(TBrowserLib* self, TBrowserWindow *in_window, slim_bool in_occurred);
void TBrowserLib_MemoryCrisisRecoveryInfo_UpdateInfo(TBrowserLib* self, TBrowserCommand_SetLocation *in_cmd);
void TBrowserLib_MemoryCrisisWindowAbort(TBrowserLib* self, TBrowserWindow *in_window);
void TBrowserLib_MemoryCrisisRecoveryInfo_SetSafePage(TBrowserLib* self, TBrowserCommand_SetLocation *in_cmd, slim_bool in_safe);
#endif

SLIM_END_C_LINKAGE

#endif/*__BRWLIBPV_H__*/
