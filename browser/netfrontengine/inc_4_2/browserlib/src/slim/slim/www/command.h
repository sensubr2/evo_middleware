/*
	command.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_COMMAND_H
#define SLIM_WWW_COMMAND_H

SLIM_BEGIN_C_LINKAGE

/* declare */
typedef struct TBRCmdMatchParam_ TBRCmdMatchParam;

/*
 * BrowserCommand
 */

enum {
	SLIM_BRCOMMAND_TIDIED = -1,
	SLIM_BRCOMMAND_QUERY_SETLOCATION = 0,
	SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION,
	SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW,
	SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG,
	SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG,
	SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG,
	SLIM_BRCOMMAND_QUERY_POST_DIALOG,
	SLIM_BRCOMMAND_QUERY_AUTH_DIALOG,
	SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG,
	SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG,
	SLIM_BRCOMMAND_QUERY_START_SCRIPT,
	SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG,
	SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG,
	SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG,
	SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST,
	SLIM_BRCOMMAND_QUERY_JS_TIMEOUT_DIALOG,
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG,
	SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG,
	SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG,
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	SLIM_BRCOMMAND_QUERY_OPEN_WINDOW,
	SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW,
	SLIM_BRCOMMAND_QUERY_START_PLUGIN,
	SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE,
	SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL,
	SLIM_BRCOMMAND_NOTIFY_HELPER_DONE,
	SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO,
	SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW,
	SLIM_BRCOMMAND_NOTIFY_STREAM_STATE,
	SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE,
	SLIM_BRCOMMAND_NOTIFY_PANE_STATE,
	SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE,
	SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE,
	SLIM_BRCOMMAND_NOTIFY_WINDOW_PROGRESSINFO,
	SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR,
	SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR,
	SLIM_BRCOMMAND_NOTIFY_WML_ERROR,
	SLIM_BRCOMMAND_NOTIFY_ERROR,
	SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR,
	SLIM_BRCOMMAND_NOTIFY_INPUT_VALIDITY_ERROR,
	SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION,
	SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION, /* inclusion type is set to fSubType */
	SLIM_BRCOMMAND_QUERY_DETECT_VIRUS,
	SLIM_BRCOMMAND_NOTIFY_VIRUSCHECKLOG,
	SLIM_BRCOMMAND_NOTIFY_VIRUSCHKERROR,
	SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE,
	SLIM_BRCOMMAND_TYPES,
	SLIM_BRCOMMAND_OEM		=   100,
	SLIM_BRCOMMAND_NSPLUGIN	=  1000,
	SLIM_BRCOMMAND_NF		=  2000,
	SLIM_BRCOMMAND_USER		= 10000
};

enum {
	SLIM_BRWCMD_SUBTYPE_BY_SRCANCHOR,
	SLIM_BRWCMD_SUBTYPE_BY_FORMSUBMIT
};

struct TRenovateInfo_ {
	slim_int fReason;
	slim_int fFlag;
	slim_int fRequestCharset;
	slim_int fAutoDetectLangset;
};
typedef struct TRenovateInfo_ TRenovateInfo;


struct TBrowserCommand_SetLocation_ {
	TBrowserPane *fBrowserPane;
	TBrowserPane *fSrcPane;
	TContentRequest fContentRequest;
	TBrowser *fBrowser; /* private */
	slim_pix fFormPix; /* private */
	slim_pix fHistoryEntryPix;	/* private */
	slim_pix fCachePix;	/* private */
	TInvokerInfo fInvokerInfo;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	slim_bool fIsVirusURL; /* private */
	TVirusCheckLog *fLog; /* private */
#endif
};
typedef struct TBrowserCommand_SetLocation_ TBrowserCommand_SetLocation;
struct TBrowserReply_SetLocation_ {
	slim_bool fDoRequestContent;
};
typedef struct TBrowserReply_SetLocation_ TBrowserReply_SetLocation;

struct TBrowserCommand_RequestInclusion_ {
	TBrowserPane *fBrowserPane;
	TContentRequest fContentRequest;
	slim_pix fInclusionPix;
	slim_int fSpecifiedMIMEType;
	TBrowser *fBrowser;	/* private */
	slim_pix fCachePix;	/* private */
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_RequestInclusion_ TBrowserCommand_RequestInclusion;
struct TBrowserReply_RequestInclusion_ {
	slim_bool fDoRequestContent;
};
typedef struct TBrowserReply_RequestInclusion_ TBrowserReply_RequestInclusion;

/* history */
#define SLIM_BRWCMD_HISTORY_BACKFORW_BY_USER	0x00000001
#define SLIM_BRWCMD_HISTORY_BACKFORW_BY_SCRIPT	0x00000002
#define SLIM_BRWCMD_HISTORY_BACKFORW_BY_ERROR	0x00000004

struct TBrowserCommand_HistoryBackForw_ {
	TBrowserWindow *fBrowserWindow;
	slim_int fStep;
	slim_int fBy;				/* SLIM_BRWCMD_HISTORY_BACKFORW_BY_XXX */
	slim_int fCacheMode;		/* default: BrowserHistory_CacheMode() */
	TInvokerInfo fInvokerInfo;
	slim_int fRequests;
	TBrowser *fBrowser;			/* private */
	slim_handle fReqInfoList;	/* private: array of THistoryRequestInfo */

	/* Ugh!: obsolete */
	slim_pix fCachePix;	/* private */
	TURLString fBeforeURL, fAfterURL;
};
typedef struct TBrowserCommand_HistoryBackForw_ TBrowserCommand_HistoryBackForw;

struct TBrowserReply_HistoryBackForw_ {
	slim_bool fDoHistoryBackForw;
};
typedef struct TBrowserReply_HistoryBackForw_ TBrowserReply_HistoryBackForw;

struct TBrowserCommand_CookieDialog_ {
	THTTPCookies *fCookies;
	TURLString fURL;
	TString fCookieString;
};
typedef struct TBrowserCommand_CookieDialog_ TBrowserCommand_CookieDialog;
struct TBrowserReply_CookieDialog_ {
	slim_bool fAcceptCookie;
};
typedef struct TBrowserReply_CookieDialog_ TBrowserReply_CookieDialog;

struct TBrowserCommand_ConnectDialog_ {
	THTTPChannel fHTTPChannel;
	TURLString fURL;
	slim_int fMethod;
	TPostData fPostData;
};
typedef struct TBrowserCommand_ConnectDialog_ TBrowserCommand_ConnectDialog;

struct TBrowserReply_ConnectDialog_ {
	slim_bool fDoConnect;
};
typedef struct TBrowserReply_ConnectDialog_ TBrowserReply_ConnectDialog;

struct TBrowserCommand_RedirectDialog_ {
	THTTPChannel fHTTPChannel;
	slim_int fStatusCode;
	slim_int fContentBy;
	slim_int fMethod;
	TURLString fURL;
	TURLString fNewURL;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	slim_bool fIsVirusURL;
	TVirusCheckLog *fLog;
#endif
};
typedef struct TBrowserCommand_RedirectDialog_ TBrowserCommand_RedirectDialog;
struct TBrowserReply_RedirectDialog_ {
	slim_bool fDoRedirect;
	slim_int fMethod;
};
typedef struct TBrowserReply_RedirectDialog_ TBrowserReply_RedirectDialog;

struct TBrowserCommand_PostDialog_ {
	THTTPChannel fHTTPChannel;
	TURLString fURL;
	TPostData fPostData;
};
typedef struct TBrowserCommand_PostDialog_ TBrowserCommand_PostDialog;
struct TBrowserReply_PostDialog_ {
	slim_bool fDoPost;
};
typedef struct TBrowserReply_PostDialog_ TBrowserReply_PostDialog;

struct TBrowserCommand_AuthDialog_ {
	THTTPChannel fHTTPChannel;
	slim_int fTarget;
	slim_int fType;
	TString fChallenge;
	TString fRealm;
	TString fUserName;
	TString fPassword;
	TURLString fURL;
	TFixedString fProxyHost;
	slim_int fProxyPort;
	slim_bool fKeepUserName;
	slim_bool fKeepPassword;
};
typedef struct TBrowserCommand_AuthDialog_ TBrowserCommand_AuthDialog;
struct TBrowserReply_AuthDialog_ {
	slim_bool fConfirmed;
	slim_char *fUserName;
	slim_char *fPassword;
	slim_bool fKeepUserName;
	slim_bool fKeepPassword;
};
typedef struct TBrowserReply_AuthDialog_ TBrowserReply_AuthDialog;

struct TBrowserCommand_ServerCertConfirmDialog_ {
	TSSL fSSL;
	slim_int fVerifyResult;
	TCertList fCertList;
};
typedef struct TBrowserCommand_ServerCertConfirmDialog_ TBrowserCommand_ServerCertConfirmDialog;
struct TBrowserReply_ServerCertConfirmDialog_ {
	slim_bool fConfirmed;
};
typedef struct TBrowserReply_ServerCertConfirmDialog_ TBrowserReply_ServerCertConfirmDialog;

struct TBrowserCommand_ClientCertSelectDialog_ {
	TSSL fSSL;
	TClientCertList fList;
};
typedef struct TBrowserCommand_ClientCertSelectDialog_ TBrowserCommand_ClientCertSelectDialog;
struct TBrowserReply_ClientCertSelectDialog_ {
	slim_int fIndex;
};
typedef struct TBrowserReply_ClientCertSelectDialog_ TBrowserReply_ClientCertSelectDialog;

struct TBrowserCommand_StartScript_ {
	TBrowserPane *fPane;
};
typedef struct TBrowserCommand_StartScript_ TBrowserCommand_StartScript;
struct TBrowserReply_StartScript_ {
	slim_bool fAllowStart;
};
typedef struct TBrowserReply_StartScript_ TBrowserReply_StartScript;

struct TBrowserCommand_JSAlertDialog_ {
	TDOMBind *fBind;
	TBrowserPane *fPane;
	TString fMessage;
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_JSAlertDialog_ TBrowserCommand_JSAlertDialog;

struct TBrowserCommand_JSConfirmDialog_ {
	TDOMBind *fBind;
	TBrowserPane *fPane;
	TString fMessage;
	TString fPositiveLabel;
	TString fNegativeLabel;
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_JSConfirmDialog_ TBrowserCommand_JSConfirmDialog;
struct TBrowserReply_JSConfirmDialog_ {
	slim_bool fConfirmed;
};
typedef struct TBrowserReply_JSConfirmDialog_ TBrowserReply_JSConfirmDialog;

struct TBrowserCommand_JSPromptDialog_ {
	TDOMBind *fBind;
	TBrowserPane *fPane;
	TString fMessage;
	TString fValue;
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_JSPromptDialog_ TBrowserCommand_JSPromptDialog;
struct TBrowserReply_JSPromptDialog_ {
	slim_bool fConfirmed;
	slim_char *fValue;
};
typedef struct TBrowserReply_JSPromptDialog_ TBrowserReply_JSPromptDialog;

#ifdef SLIM_CONFIG_DOM
struct TBrowserCommand_JSHttpRequest_ {
	TScriptEngineClass *fEngineClass;
	TDOMObj fObject;
	TBrowserPane *fSrcPane;
	TContentRequest fContentRequest;
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_JSHttpRequest_ TBrowserCommand_JSHttpRequest;
struct TBrowserReply_JSHttpRequest_ {
	slim_bool fDoRequestContent;
};
typedef struct TBrowserReply_JSHttpRequest_ TBrowserReply_JSHttpRequest;
struct TBrowserCommand_JSTimeoutDialog_ {
	TJSThread fThread;
	TBrowserPane *fPane;
};
typedef struct TBrowserCommand_JSTimeoutDialog_ TBrowserCommand_JSTimeoutDialog;
enum {
	SLIM_BRREPLY_JSTIMEOUT_ABORT,
	SLIM_BRREPLY_JSTIMEOUT_CONTINUE_NOCHECK,
	SLIM_BRREPLY_JSTIMEOUT_CONTINUE_CHECK
};
struct TBrowserReply_JSTimeoutDialog_ {
	slim_int fAction;
};
typedef struct TBrowserReply_JSTimeoutDialog_ TBrowserReply_JSTimeoutDialog;
#endif

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
/*
 * TBrowserCommand and TBrowserReply for WMLScript.
 */
struct TBrowserCommand_WMLSAlertDialog_ {
	/*
	 * WMLScript TODO-Future: If gWMLScript necessary for TBrowserCommand_WMLS..., consider zapping.
	 * Not needed: TDOMBind *fBind;
	 * Not needed: TBrowserPane *fPane;
	 */
	TString fMessage;
};
typedef struct TBrowserCommand_WMLSAlertDialog_ TBrowserCommand_WMLSAlertDialog;

struct TBrowserCommand_WMLSConfirmDialog_ {
	/*
	 * WMLScript TODO-Future: If gWMLScript necessary for TBrowserCommand_WMLS..., consider zapping.
	 * Not needed: TDOMBind *fBind;
	 * Not needed: TBrowserPane *fPane;
	 */
	TString fMessage;
	TString fPositiveLabel;
	TString fNegativeLabel;
};
typedef struct TBrowserCommand_WMLSConfirmDialog_ TBrowserCommand_WMLSConfirmDialog;
struct TBrowserReply_WMLSConfirmDialog_ {
	slim_bool fConfirmed;
};
typedef struct TBrowserReply_WMLSConfirmDialog_ TBrowserReply_WMLSConfirmDialog;

struct TBrowserCommand_WMLSPromptDialog_ {
	/*
	 * WMLScript TODO-Future: If gWMLScript necessary for TBrowserCommand_WMLS..., consider zapping.
	 * Not needed: TDOMBind *fBind;
	 * Not needed: TBrowserPane *fPane;
	 */
	TString fMessage;
	TString fValue;
};
typedef struct TBrowserCommand_WMLSPromptDialog_ TBrowserCommand_WMLSPromptDialog;
struct TBrowserReply_WMLSPromptDialog_ {
	slim_bool fConfirmed;
	slim_char *fValue;
};
typedef struct TBrowserReply_WMLSPromptDialog_ TBrowserReply_WMLSPromptDialog;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

#define SLIM_BRWCMD_OPEN_WINDOW_BY_ANCHOR	0x00000001
#define SLIM_BRWCMD_OPEN_WINDOW_BY_SUBMIT	0x00000002
#define SLIM_BRWCMD_OPEN_WINDOW_BY_PLUGIN	0x00000004
#define SLIM_BRWCMD_OPEN_WINDOW_BY_SCRIPT	0x00000008
struct TBrowserCommand_OpenWindow_ {
	TBrowserPane *fSrcPane;
	TFixedString fTargetName;
	TFixedString fFeature;
	slim_int fBy;
	slim_bool fWithRequest;
	TContentRequest fContentRequest;
	TBrowser *fBrowser;	/* private */
	slim_pix fFormPix;	/* private */
	slim_pix fCachePix;	/* private */
	TInvokerInfo fInvokerInfo;
	TDOMBind *fBind;
};
typedef struct TBrowserCommand_OpenWindow_ TBrowserCommand_OpenWindow;
struct TBrowserReply_OpenWindow_ {
	TBrowserPane *fTargetPane;
	slim_bool fDoRequestContent;
};
typedef struct TBrowserReply_OpenWindow_ TBrowserReply_OpenWindow;

#define SLIM_BRWCMD_CLOSE_WINDOW_BY_USER	0x00000001
#define SLIM_BRWCMD_CLOSE_WINDOW_BY_SCRIPT	0x00000002
struct TBrowserCommand_CloseWindow_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fSrcPane;
	slim_int fBy;
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_CloseWindow_ TBrowserCommand_CloseWindow;
struct TBrowserReply_CloseWindow_ {
	slim_bool fClose;
};
typedef struct TBrowserReply_CloseWindow_ TBrowserReply_CloseWindow;

struct TBrowserCommand_StartPlugin_ {
	TNSPlugin *fNSPlugin;
	slim_pix fClassPix;
	slim_pix fInstancePix;
	TBrowserPane *fPane;
	slim_int fMIMEType;
	TString fClassID;
	TString fName;
	TString fDescription;
	TURLString fURL;
};
typedef struct TBrowserCommand_StartPlugin_ TBrowserCommand_StartPlugin;
struct TBrowserReply_StartPlugin_ {
	slim_bool fAllowStart;
};
typedef struct TBrowserReply_StartPlugin_ TBrowserReply_StartPlugin;

struct TBrowserCommand_RequestRenovate_ {
	TBrowserPane *fPane;
	TRenovateInfo fRenovateInfo;	/* private */
};
typedef struct TBrowserCommand_RequestRenovate_ TBrowserCommand_RequestRenovate;

struct TBrowserCommand_HelperTypeAvail_ {
	slim_pix fStreamPix;
};
typedef struct TBrowserCommand_HelperTypeAvail_ TBrowserCommand_HelperTypeAvail;

struct TBrowserCommand_HelperDone_ {
	slim_pix fStreamPix;
};
typedef struct TBrowserCommand_HelperDone_ TBrowserCommand_HelperDone;

struct TBrowserCommand_HelperProgressInfo_ {
	slim_pix fStreamPix;
	slim_int fCurrentLength;
	slim_int fContentLength; /* may be -1 */
};
typedef struct TBrowserCommand_HelperProgressInfo_ TBrowserCommand_HelperProgressInfo;

struct TBrowserCommand_DeleteWindow_ {
	TBrowserWindow *fWindow;
};
typedef struct TBrowserCommand_DeleteWindow_ TBrowserCommand_DeleteWindow;

enum {
	SLIM_BROWSER_STREAMSTATE_NEW					=	1 << SLIM_HTTP_STREAM_ST_NEW,
	SLIM_BROWSER_STREAMSTATE_DORMANT				=	1 << SLIM_HTTP_STREAM_ST_DORMANT,
	SLIM_BROWSER_STREAMSTATE_REQ_CREATED			=	1 << SLIM_HTTP_STREAM_ST_REQ_CREATED,
	SLIM_BROWSER_STREAMSTATE_REQ_RESOLVE			=	1 << SLIM_HTTP_STREAM_ST_REQ_RESOLVE,
	SLIM_BROWSER_STREAMSTATE_REQ_RESOLVING			=	1 << SLIM_HTTP_STREAM_ST_REQ_RESOLVING,
	SLIM_BROWSER_STREAMSTATE_REQ_OPEN				=	1 << SLIM_HTTP_STREAM_ST_REQ_OPEN,
	SLIM_BROWSER_STREAMSTATE_REQ_CONNECT			=	1 << SLIM_HTTP_STREAM_ST_REQ_CONNECT,
	SLIM_BROWSER_STREAMSTATE_REQ_CONNECTING			=	1 << SLIM_HTTP_STREAM_ST_REQ_CONNECTING,
	SLIM_BROWSER_STREAMSTATE_REQ_PROXY_CONNECT		=	1 << SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECT,
	SLIM_BROWSER_STREAMSTATE_REQ_PROXY_CONNECTING	=	1 << SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING,
	SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKING	=	1 << SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING,
	SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKED		=	1 << SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED,
	SLIM_BROWSER_STREAMSTATE_REQ_SENDING			=	1 << SLIM_HTTP_STREAM_ST_REQ_SENDING,
	SLIM_BROWSER_STREAMSTATE_REQ_SENT				=	1 << SLIM_HTTP_STREAM_ST_REQ_SENT,
	SLIM_BROWSER_STREAMSTATE_RSP_HEADER_WAITING		=	1 << SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING,
	SLIM_BROWSER_STREAMSTATE_RSP_CONTINUE			=	1 << SLIM_HTTP_STREAM_ST_RSP_CONTINUE,
	SLIM_BROWSER_STREAMSTATE_RSP_HEADER_RECEIVING	=	1 << SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING,
	SLIM_BROWSER_STREAMSTATE_RSP_HEADER_RECEIVED	=	1 << SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED,
	SLIM_BROWSER_STREAMSTATE_RSP_ENTITY_RECEIVING	=	1 << SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING,
	SLIM_BROWSER_STREAMSTATE_RSP_ENTITY_RECEIVED	=	1 << SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED,
	SLIM_BROWSER_STREAMSTATE_OBSOLETE				=	1 << SLIM_HTTP_STREAM_ST_OBSOLETE,
	SLIM_BROWSER_STREAMSTATE_DELETE					=	1 << SLIM_HTTP_STREAM_ST_DELETE
};

struct TBrowserCommand_StreamState_ {
	TBrowserWindow *fWindow;
	TURLString fURL;
	slim_int fState;
};
typedef struct TBrowserCommand_StreamState_ TBrowserCommand_StreamState;

enum {
	SLIM_BROWSER_CONTENTSTATE_OPEN			=	SLIM_CONTENTSTATE_OPEN,
	SLIM_BROWSER_CONTENTSTATE_CONNECTING	=	SLIM_CONTENTSTATE_CONNECTING,
	SLIM_BROWSER_CONTENTSTATE_SSLHANDSHAKING=	SLIM_CONTENTSTATE_SSLHANDSHAKING,
	SLIM_BROWSER_CONTENTSTATE_REQUESTING	=	SLIM_CONTENTSTATE_REQUESTING,
	SLIM_BROWSER_CONTENTSTATE_TRANSFERSTART	=	SLIM_CONTENTSTATE_TRANSFERSTART,
	SLIM_BROWSER_CONTENTSTATE_TRANSFERRING	=	SLIM_CONTENTSTATE_TRANSFERRING,
	SLIM_BROWSER_CONTENTSTATE_TRANSFERRED	=	SLIM_CONTENTSTATE_TRANSFERRED,
	SLIM_BROWSER_CONTENTSTATE_READINGCACHE	=	SLIM_CONTENTSTATE_READINGCACHE,
	SLIM_BROWSER_CONTENTSTATE_READINGFILE	=	SLIM_CONTENTSTATE_READINGFILE
};

struct TBrowserCommand_ContentState_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TURLString fURL;
	slim_int fState;
};
typedef struct TBrowserCommand_ContentState_ TBrowserCommand_ContentState;

enum {
	SLIM_BROWSER_PANESTATE_DOCSTART,
	SLIM_BROWSER_PANESTATE_DOCCHANGE,
	SLIM_BROWSER_PANESTATE_DOCDONE,
	SLIM_BROWSER_PANESTATE_STATES
};

struct TBrowserCommand_PaneState_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fState;
};
typedef struct TBrowserCommand_PaneState_ TBrowserCommand_PaneState;

enum {
	SLIM_BROWSER_WINSTATE_DOCSTART,
	SLIM_BROWSER_WINSTATE_DOCNETREAD,
	SLIM_BROWSER_WINSTATE_DOCDONE,
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
	SLIM_BROWSER_WINSTATE_DOCSTARTLOAD,
	SLIM_BROWSER_WINSTATE_DOCDONELOAD,
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
	SLIM_BROWSER_WINSTATE_STATES
};

struct TBrowserCommand_WindowState_ {
	TBrowserWindow *fWindow;
	slim_int fState;
};
typedef struct TBrowserCommand_WindowState_ TBrowserCommand_WindowState;

enum {
	SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED,
	SLIM_BROWSER_FRAMESTATE_RENOVATED,
	SLIM_BROWSER_FRAMESTATE_WITHOUT_FRAME,
	SLIM_BROWSER_FRAMESTATE_NEED_SPLIT,
	SLIM_BROWSER_FRAMESTATE_STATES
};

struct TBrowserCommand_FrameSetState_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fState;
	TInvokerInfo fInvokerInfo;
};
typedef struct TBrowserCommand_FrameSetState_ TBrowserCommand_FrameSetState;

struct TBrowserCommand_WindowProgressInfo_ {
	TBrowserWindow *fWindow;
	TBrowserWindowProgressInfo fInfo;
};
typedef struct TBrowserCommand_WindowProgressInfo_ TBrowserCommand_WindowProgressInfo;

enum {
	SLIM_BROWSER_ERROR_TYPE_APP,
	SLIM_BROWSER_ERROR_TYPE_WINDOW,
	SLIM_BROWSER_ERROR_TYPE_PANE,
	SLIM_BROWSER_ERROR_TYPE_INCLUSION,
	SLIM_BROWSER_ERROR_TYPES
};

enum {
	SLIM_BROWSER_ERROR_NOMEMORY,
	SLIM_BROWSER_ERROR_NOMEMORY_IMAGE,
	SLIM_BROWSER_ERROR_NOMEMORY_AWS,
	SLIM_BROWSER_ERROR_TOOMANY_PANES,
#ifdef STB_PATCHES_219a
	SLIM_BROWSER_ERROR_KEY_NOT_HANDLED,
#endif /* STB_PATCHES_219a */
	SLIM_BROWSER_ERROR_TOTAL_SIZEOVER,
	SLIM_BROWSER_ERROR_BADURL,
	SLIM_BROWSER_ERROR_BADMIMETYPE,
	SLIM_BROWSER_ERROR_MIXEDSECURETYPE,
	SLIM_BROWSER_ERROR_INPUTHISTORY_SIZEOVER,
	SLIM_BROWSER_ERROR_INPUT_REQUIRED,
	SLIM_BROWSER_ERRORS
};

enum {
	SLIM_BROWSER_ERROR_AWS_CONTROL,
	SLIM_BROWSER_ERROR_AWS_SPLITPANE,
	SLIM_BROWSER_ERROR_AWS_INSIDEPANE,
	SLIM_BROWSER_ERROR_AWS_EMBEDWINDOW,
	SLIM_BROWSER_ERROR_AWS_TYPES
};

struct TBrowserCommand_Error_ {
	slim_int fErrorType;
	slim_int fErrorCode;
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TURLString fURL;
	slim_int fErrorParam;
};
typedef struct TBrowserCommand_Error_ TBrowserCommand_Error;

struct TBrowserCommand_ContentError_ {
	slim_int fErrorCode;
	slim_int fStatusCode;
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TURLString fURL;
	slim_int fBy;
	slim_bool fInclusion;
	slim_bool fNeedHistoryRecover; /* obsolete */
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
	TString fMessage;
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
};
typedef struct TBrowserCommand_ContentError_ TBrowserCommand_ContentError;

struct TBrowserCommand_InputFormatError_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TString fFormat;
	TString fValue;
};
typedef struct TBrowserCommand_InputFormatError_ TBrowserCommand_InputFormatError;

struct TBrowserCommand_InputValidityError_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TString fMessage;
};
typedef struct TBrowserCommand_InputValidityError_ TBrowserCommand_InputValidityError;

typedef struct TBrowserCommand_ViewerWindowSetLocation_ TBrowserCommand_ViewerWindowSetLocation;
struct TBrowserCommand_ViewerWindowSetLocation_ {
	TBrowserPane *fSrcPane;
	TURLString fURL;
	TFixedString fTarget;
	slim_pix fOutlinePix;
	TPostData fPostData;
	slim_int fMethod;
	slim_bool fFromSystem;
};

typedef struct TBrowserCommand_ViewerWindowRequestInclusion_ TBrowserCommand_ViewerWindowRequestInclusion;
struct TBrowserCommand_ViewerWindowRequestInclusion_ {
	TBrowserPane *fPane;
	TURLString fURL;
};

#ifdef SLIM_CONFIG_USE_XML
struct TBrowserCommand_XMLSAXError_ {
	TSAXParseException fException;
};
typedef struct TBrowserCommand_XMLSAXError_ TBrowserCommand_XMLSAXError;
#endif

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER

/* virus check */
#define SLIM_BRCMD_SUBTYPE_ROOT_CONTENT	SLIM_VIRUSCHK_TYPE_CONTENT
#define SLIM_BRCMD_SUBTYPE_INCLUSION_URL	SLIM_VIRUSCHK_TYPE_URL

typedef struct TBrowserCommand_DetectVirus_ TBrowserCommand_DetectVirus;
struct TBrowserCommand_DetectVirus_ {
	TBrowserPane *fPane;
	TContent fContent;
	TURLString fURL;
	slim_int fLevel;
};

enum {
	SLIM_BRCMD_DETECTVIRUS_IGNORE_ALL = SLIM_VIRUSCHK_IGNORE_ALL,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_ONE = SLIM_VIRUSCHK_IGNORE_NEXT,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV1 = SLIM_VIRUSCHK_IGNORE_LV1,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV2 = SLIM_VIRUSCHK_IGNORE_LV2,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV3 = SLIM_VIRUSCHK_IGNORE_LV3,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV4 = SLIM_VIRUSCHK_IGNORE_LV4,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV5 = SLIM_VIRUSCHK_IGNORE_LV5,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV6 = SLIM_VIRUSCHK_IGNORE_LV6,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV7 = SLIM_VIRUSCHK_IGNORE_LV7,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV8 = SLIM_VIRUSCHK_IGNORE_LV8,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV9 = SLIM_VIRUSCHK_IGNORE_LV9,
	SLIM_BRCMD_DETECTVIRUS_IGNORE_LV10 = SLIM_VIRUSCHK_IGNORE_LV10,
	SLIM_BRCMD_DETECTVIRUS_QUIET,
	SLIM_BRCMD_DETECTVIRUS_ABORT,
	SLIM_BRCMD_DETECTVIRUS_end
};

typedef struct TBrowserReply_DetectVirus_ TBrowserReply_DetectVirus;
struct TBrowserReply_DetectVirus_ {
	slim_int fMethod;
};

typedef struct TBrowserCommand_VirusCheckLog_ TBrowserCommand_VirusCheckLog;
struct TBrowserCommand_VirusCheckLog_ {
	TBrowserPane *fPane;
	TContent fContent;
	TVirusCheckLog *fLog;
};

#define SLIM_BRCMD_VIRUSCHK_E_OBSOLETE_DB	SLIM_VIRUSCHK_E_OBSOLETE_DB
#define SLIM_BRCMD_VIRUSCHK_E_NOMEM	SLIM_E_NOMEM
#define SLIM_BRCMD_VIRUSCHK_E_GENERIC	SLIM_E_GENERIC

typedef struct TBrowserCommand_VirusCheckError_ TBrowserCommand_VirusCheckError;
struct TBrowserCommand_VirusCheckError_ {
	slim_int fError;
	TBrowserPane *fPane;
	TContent fContent;
	TURLString fURL;
};
#endif

struct TBrowserCommand_BrowsingMode_ {
	TBrowserWindow *fWindow;
	slim_int fBrowsingMode;
};
typedef struct TBrowserCommand_BrowsingMode_ TBrowserCommand_BrowsingMode;

typedef slim_bool (*BrowserCommand_OEM_ReplyProc)(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
typedef void (*BrowserCommand_OEM_TidyProc)(TBrowserCommand *in_cmd);
typedef slim_bool (*BrowserCommand_OEM_IsMatchedProc)(TBrowserCommand *in_cmd, TBRCmdMatchParam *in_param);

struct TBrowserCommand_OEM_ {
	void *fCommand;
	BrowserCommand_OEM_ReplyProc fReplyProc;
	BrowserCommand_OEM_TidyProc fTidyProc;
	BrowserCommand_OEM_IsMatchedProc fIsMatchedProc;
};
typedef struct TBrowserCommand_OEM_ TBrowserCommand_OEM;

/* User Command */
typedef slim_bool (*BrowserCommand_User_ReplyProc)(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
typedef void (*BrowserCommand_User_TidyProc)(TBrowserCommand *in_cmd);
typedef slim_bool (*BrowserCommand_User_IsMatchedProc)(TBrowserCommand *in_cmd, TBRCmdMatchParam *in_param);

struct TBrowserCommand_User_ {
	slim_opaque fUserData;
	BrowserCommand_User_ReplyProc fReplyProc;
	BrowserCommand_User_TidyProc fTidyProc;
	BrowserCommand_User_IsMatchedProc fIsMatchedProc;
};
typedef struct TBrowserCommand_User_ TBrowserCommand_User;


typedef void (*BrowserCommand_AbortProc)(TBrowserCommand *self);

#define SLIM_BRCMD_FLAG_ZAPPED	0x00000001
#define SLIM_BRCMD_FLAG_OEMCMD	0x00000002
#define SLIM_BRCMD_FLAG_USRCMD	0x00000004

struct TBrowserCommand_ {
	slim_int fCommandID;
	slim_int fSubType;
	slim_int fFlag;
	BrowserCommand_AbortProc fAbortProc;
	union {
		TBrowserCommand_SetLocation SetLocation;
		TBrowserCommand_RequestInclusion RequestInclusion;
		TBrowserCommand_HistoryBackForw HistoryBackForw;
		TBrowserCommand_CookieDialog CookieDialog;
		TBrowserCommand_ConnectDialog ConnectDialog;
		TBrowserCommand_RedirectDialog RedirectDialog;
		TBrowserCommand_PostDialog PostDialog;
		TBrowserCommand_AuthDialog AuthDialog;
		TBrowserCommand_ServerCertConfirmDialog ServerCertConfirmDialog;
		TBrowserCommand_ClientCertSelectDialog ClientCertSelectDialog;
		TBrowserCommand_StartScript StartScript;
		TBrowserCommand_JSAlertDialog JSAlertDialog;
		TBrowserCommand_JSConfirmDialog JSConfirmDialog;
		TBrowserCommand_JSPromptDialog JSPromptDialog;
#ifdef SLIM_CONFIG_DOM
		TBrowserCommand_JSHttpRequest JSHttpRequest;
		TBrowserCommand_JSTimeoutDialog JSTimeoutDialog;
#endif
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
		TBrowserCommand_WMLSAlertDialog WMLSAlertDialog;
		TBrowserCommand_WMLSConfirmDialog WMLSConfirmDialog;
		TBrowserCommand_WMLSPromptDialog WMLSPromptDialog;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
		TBrowserCommand_OpenWindow OpenWindow;
		TBrowserCommand_CloseWindow CloseWindow;
		TBrowserCommand_StartPlugin StartPlugin;
		TBrowserCommand_RequestRenovate RequestRenovate;
		TBrowserCommand_HelperTypeAvail HelperTypeAvail;
		TBrowserCommand_HelperDone HelperDone;
		TBrowserCommand_HelperProgressInfo HelperProgressInfo;
		TBrowserCommand_DeleteWindow DeleteWindow;
		TBrowserCommand_StreamState StreamState;
		TBrowserCommand_ContentState ContentState;
		TBrowserCommand_PaneState PaneState;
		TBrowserCommand_WindowState WindowState;
		TBrowserCommand_FrameSetState FrameSetState;
		TBrowserCommand_WindowProgressInfo WindowProgressInfo;
		TBrowserCommand_ContentError ContentError;
#ifdef SLIM_CONFIG_USE_XML
		TBrowserCommand_XMLSAXError XMLSAXError;
#endif
#ifdef SLIM_CONFIG_USE_WML
		TBrowserCommand_WMLError WMLError;
#endif
		TBrowserCommand_Error Error;
		TBrowserCommand_InputFormatError InputFormatError;
		TBrowserCommand_InputValidityError InputValidityError;
		TBrowserCommand_ViewerWindowSetLocation ViewerWinSetLocation;
		TBrowserCommand_ViewerWindowRequestInclusion ViewerWinRequestInclusion;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
		TBrowserCommand_DetectVirus DetectVirus;
		TBrowserCommand_VirusCheckLog VirusCheckLog;
		TBrowserCommand_VirusCheckError VirusCheckError;
#endif
		TBrowserCommand_BrowsingMode BrowsingMode;
		TBrowserCommand_OEM OEM;
		TBrowserCommand_User User;
	} u;
};

/* API */
#define TBrowserCommand_IsOEMCommand(self) (((self)->fFlag & SLIM_BRCMD_FLAG_OEMCMD) ? slim_true : slim_false)
#define TBrowserCommand_IsUserCommand(self) (((self)->fFlag & SLIM_BRCMD_FLAG_USRCMD) ? slim_true : slim_false)
#define TBrowserCommand_IsTidied(self) ((self)->fCommandID == SLIM_BRCOMMAND_TIDIED)

#define TBrowserCommand_OpenWindow_IsByScript(cmd) ((((cmd)->fBy==SLIM_BRWCMD_OPEN_WINDOW_BY_SCRIPT)||((cmd)->fWithRequest&&(TContentRequest_By(&(cmd)->fContentRequest)&SLIM_CONTENT_BY_SCRIPT)))?slim_true:slim_false)

/*
 * Reply
 */
union TBrowserReply_ {
	TBrowserReply_SetLocation uSetLocation;
	TBrowserReply_RequestInclusion uRequestInclusion;
	TBrowserReply_HistoryBackForw uHistoryBackForw;
	TBrowserReply_CookieDialog uCookieDialog;
	TBrowserReply_ConnectDialog uConnectDialog;
	TBrowserReply_RedirectDialog uRedirectDialog;
	TBrowserReply_PostDialog uPostDialog;
	TBrowserReply_AuthDialog uAuthDialog;
	TBrowserReply_ServerCertConfirmDialog uServerCertConfirmDialog;
	TBrowserReply_ClientCertSelectDialog uClientCertSelectDialog;
	TBrowserReply_StartScript uStartScript;
	TBrowserReply_JSConfirmDialog uJSConfirmDialog;
	TBrowserReply_JSPromptDialog uJSPromptDialog;
#ifdef SLIM_CONFIG_DOM
	TBrowserReply_JSHttpRequest uJSHttpRequest;
	TBrowserReply_JSTimeoutDialog uJSTimeoutDialog;
#endif
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	TBrowserReply_WMLSConfirmDialog uWMLSConfirmDialog;
	TBrowserReply_WMLSPromptDialog uWMLSPromptDialog;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	TBrowserReply_OpenWindow uOpenWindow;
	TBrowserReply_CloseWindow uCloseWindow;
	TBrowserReply_StartPlugin uStartPlugin;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	TBrowserReply_DetectVirus uDetectVirus;
#endif
};

/* API */

/*
 * CommandQueue
 */
typedef struct TBRFetchedCommandHolder_ TBRFetchedCommandHolder;
struct TBRFetchedCommandHolder_ {
	TBRFetchedCommandHolder *fNext;
	TBrowserCommand fCommand;
};

#define SLIM_BRCMDLIST_FIXED_HOLDERS 3

typedef struct TBRFetchedCommandList_ TBRFetchedCommandList;
struct TBRFetchedCommandList_ {
	TBRFetchedCommandHolder *fFirst;
	TBRFetchedCommandHolder *fLast;
	TBRFetchedCommandHolder fFixedHolder[SLIM_BRCMDLIST_FIXED_HOLDERS];
};

enum {
	SLIM_CMDQUEUE_RESERVE_NOMEM = 0,
	SLIM_CMDQUEUE_RESERVE_IMG_NOMEM,
	SLIM_CMDQUEUE_RESERVEs
};

typedef struct TBrowserCommandQueue_ TBrowserCommandQueue;
struct TBrowserCommandQueue_ {
	TBrowser *fBrowser;
	TDataArena *fArena;
	slim_short fFlag;
	slim_short fLockCount;
	slim_pix fQueueRoot, fPendingRoot, fFreeRoot;
	slim_pix fReservedPix[SLIM_CMDQUEUE_RESERVEs];
	TBRFetchedCommandList fHolderList;
};

/* 
 * BRCmdMatchParam
 */
enum {
	SLIM_BRCMD_MATCH_ANY,
	SLIM_BRCMD_MATCH_PANE,
	SLIM_BRCMD_MATCH_WINDOW,
	SLIM_BRCMD_MATCH_JS,
	SLIM_BRCMD_MATCH_HTTPCHANNEL,
	SLIM_BRCMD_MATCH_SSL,
	SLIM_BRCMD_MATCH_CALLBACK,
	SLIM_BRCMD_MATCH_ZAP_PANE,
	SLIM_BRCMD_MATCH_ZAP_WINDOW,
	SLIM_BRCMD_MATCH_ZAP_HISTORYENTRY,
	SLIM_BRCMD_MATCH_ZAP_HELPERSTREAM,
	SLIM_BRCMD_MATCH_ZAP_INCLUSION,
	SLIM_BRCMD_MATCHs
};

typedef slim_bool (*BrowserCommand_MatchProc)(TBrowserCommand *in_cmd, slim_opaque in_arg);
struct TBRCmdMatchParam_ {
	slim_int fType;
	union {
		TBrowserWindow *Window;
		TBrowserPane *Pane;
		struct {
			TBrowserPane *fPane;
			slim_int fReason;
		}ZapPane;
		THTTPChannel HTTPChannel;
		TSSL SSLObj;
		struct {
			TBrowserWindow *fWindow;
			TBrowserPane *fPane;
			slim_pix fEntryPix;
		}HistoryEntry;
		slim_pix HelperStreamPix;
		struct {
			TBrowserPane *fPane;
			slim_pix fInclusionPix;
		} ZapInclusion;
		struct {
			slim_opaque fArg;
			BrowserCommand_MatchProc fProc;
		}Callback;
	}u;
};

/* API */
#define TBRCmdMatchParam_Type(self) ((self)->fType)
#define TBRCmdMatchParam_InitAny(self) ((self)->fType = SLIM_BRCMD_MATCH_ANY, slim_true)
#define TBRCmdMatchParam_InitPane(self, pane) ((self)->fType = SLIM_BRCMD_MATCH_PANE, (self)->u.Pane = (pane), slim_true)
#define TBRCmdMatchParam_InitWindow(self, win) ((self)->fType = SLIM_BRCMD_MATCH_WINDOW, (self)->u.Window = (win), slim_true)
#define TBRCmdMatchParam_InitJS(self, pane) ((self)->fType = SLIM_BRCMD_MATCH_JS, (self)->u.Pane = (pane), slim_true)
#define TBRCmdMatchParam_InitHTTPChannel(self, http) ((self)->fType = SLIM_BRCMD_MATCH_HTTPCHANNEL, (self)->u.HTTPChannel = (http), slim_true)
#define TBRCmdMatchParam_InitSSL(self, ssl) ((self)->fType = SLIM_BRCMD_MATCH_SSL, (self)->u.SSLObj = (ssl), slim_true)
#define TBRCmdMatchParam_InitCallback(self, proc, arg) ((self)->fType = SLIM_BRCMD_MATCH_CALLBACK, (self)->u.Callback.fProc = (proc), (self)->u.Callback.fArg = (arg), slim_true)

/*
 * CommandHandler
 */

typedef struct TBrowserCommandHandler_ TBrowserCommandHandler;

typedef slim_int (*BrowserCommandHandler_HandleCommandProc)(TBrowserCommandHandler *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);

struct TBrowserCommandHandler_ {
	TBrowser *fBrowser;
	BrowserCommandHandler_HandleCommandProc fHandleCommand;
	slim_opaque fUserData;
};

/* API */

SLIM_END_C_LINKAGE

#endif
