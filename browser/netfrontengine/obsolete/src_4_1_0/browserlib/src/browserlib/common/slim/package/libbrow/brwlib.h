/*
	brwlib.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwlib.h
 * @brief BrowserLib Header
 */
#ifndef __BRWLIB_H__
#define __BRWLIB_H__

/*---BrowserLibSetting---*/

#include <slim/libwww.h>
#include <slim/libnf.h>
#include <slim/www/npglue.h>
#include <slim/package/pkgutil.h>
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
#include <slim/nf/browser/brwptr.h>
#include <slim/nf/browser/brwplvp.h>
#endif
#include <slim/package/libbrow/pgthmbnl.h>
#ifdef BROWSERLIB_CONFIG_USE_JAD
#include <slim/package/libbrow/brwjad.h>
#endif
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
#include <slim/nf/browser/brswift.h>
#endif

#include <slim/package/libbrow/smfocus/smfstd.h>
#include <slim/package/libbrow/smfocus/smfvert.h>
#include <slim/package/libbrow/smfocus/smfcs.h>

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#ifdef STB_PATCHES_158
#include <slim/private/version.h>
#endif /*STB_PATCHES_158*/

SLIM_BEGIN_C_LINKAGE

#ifdef STB_PATCHES_158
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


/*-----Constant-----*/

#define BROWSERLIB_HTTP_HEADER_STATUS_NOTFOUND	"404"
#define BROWSERLIB_HTTP_HEADER_STATUS_PARTIALCONTENT	"206"

#ifndef BROWSERLIB_BROWSERTIMERIMPL_MAX_TIMER
#define BROWSERLIB_BROWSERTIMERIMPL_MAX_TIMER (34)
#endif

#define BROWSERLIB_UIGUIDANCE_UP		(1 << 0)
#define BROWSERLIB_UIGUIDANCE_DOWN		(1 << 1)
#define BROWSERLIB_UIGUIDANCE_LEFT		(1 << 2)
#define BROWSERLIB_UIGUIDANCE_RIGHT		(1 << 3)
#define BROWSERLIB_UIGUIDANCE_SELECT	(1 << 4)
#define BROWSERLIB_UIGUIDANCE_CANCEL	(1 << 5)
#define	BROWSERLIB_UIGUIDANCE_KEYMASK	((1 << 6) - 1)

#define BROWSERLIB_SCROLL_HEIGHT 20
#define BROWSERLIB_SCROLL_WIDTH 20
#define BROWSERLIB_PAGE_SCROLL_HEIGHT 100
#define BROWSERLIB_PAGE_SCROLL_WIDTH 100

/* DM */
#define SLIM_MIME_APPLICATION_VND_OMA_DRM_MESSAGE	SLIM_TKID_MIME_application_vnd_oma_drm_message
/* DCF */
#define SLIM_MIME_APPLICATION_VND_OMA_DRM_CONTENT	SLIM_TKID_MIME_application_vnd_oma_drm_content

#define BROWSERLIB_COUNT_INCLUSION_TYPE_ALL			SLIM_PAGEINCL_TYPE_BASE
#define BROWSERLIB_COUNT_INCLUSION_TYPE_IMAGE		SLIM_PAGEINCL_TYPE_IMAGE
#define BROWSERLIB_COUNT_INCLUSION_TYPE_NSP_STREAM	SLIM_PAGEINCL_TYPE_NSP_STREAM
#define	BROWSERLIB_COUNT_INCLUSION_TYPE_OBJECT		SLIM_PAGEINCL_TYPE_OBJECT
#define	BROWSERLIB_COUNT_INCLUSION_TYPE_STYLESHEET	SLIM_PAGEINCL_TYPE_STYLESHEET
#define	BROWSERLIB_COUNT_INCLUSION_TYPE_SCRIPT		SLIM_PAGEINCL_TYPE_SCRIPT

#define BROWSERLIB_ERROR_NOMEMORY		(1 << 0)
#define BROWSERLIB_ERROR_NOMEMORY_IMAGE (1 << 1)
#define BROWSERLIB_ERROR_NOMEMORY_AWS	(1 << 2)

enum {
	BROWSERLIB_MIME_TYPE_ALL = SLIM_MIME_USER_EXTEND_ID_START + 100,
	BROWSERLIB_MIME_TYPE_DNLD_DDV1,
	BROWSERLIB_MIME_TYPE_DNLD_DDV2,
	BROWSERLIB_MIME_TYPE_DNLD_JAD,
	BROWSERLIB_MIME_TYPES
};

#define BROWSERLIB_COUNT_MIME_TYPE_ALL BROWSERLIB_MIME_TYPE_ALL
#define SLIM_BROWSER_TEXTSEARCH_RECURSIVE	0x00000040

/*-----Macro-----*/

/*-----enum-----*/

enum {
	BROWSERLIB_PROPERTY_USERAGENTSTRING = 0,
	BROWSERLIB_PROPERTY_SETIMAGE,
	BROWSERLIB_PROPERTY_L2CACHE_DIR,
	BROWSERLIB_PROPERTY_FILESCHEME_PREFIX,
	BROWSERLIB_PROPERTY_ENABLE_AUTO_SAVE_VISITLIST,
	BROWSERLIB_PROPERTY_VISITLIST_FILENAME,
	BROWSERLIB_PROPERTY_AUTH_FILENAME,
	BROWSERLIB_PROPERTY_COOKIE_FILENAME,
#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
	BROWSERLIB_PROPERTY_ENABLE_BGSOUND,
#endif
	BROWSERLIB_PROPERTY_MOVE_PAGE_SCROLL,
	BROWSERLIB_PROPERTY_MOVE_SCROLL,
	BROWSERLIB_PROPERTY_ENABLE_HTTPREQUEST_PROC,
	BROWSERLIB_PROPERTY_MAX_REFRESH,
	BROWSERLIB_PROPERTY_MOVE_PAGE_W_SCROLL,
	BROWSERLIB_PROPERTY_MOVE_W_SCROLL,
	BROWSERLIB_PROPERTY_MOVE_PAGE_H_SCROLL,
	BROWSERLIB_PROPERTY_MOVE_H_SCROLL,
	BROWSERLIB_PROPERTY_BROWSING_MODE,
	BROWSERLIB_PROPERTY_HELPER_DOWNLOAD_CONSUME,
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
	BROWSERLIB_PROPERTY_DOM0_SCREEN_WIDTH,
	BROWSERLIB_PROPERTY_DOM0_SCREEN_HEIGHT,
	BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILTOP,
	BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILLEFT,
	BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILWIDTH,
	BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILHEIGHT,
#endif
	BROWSERLIB_PROPERTY_VP_SET_CURSOR_DISTANCE,
	BROWSERLIB_PROPERTY_VP_SET_CURSOR_MAX_SPEED_RATIO,
	BROWSERLIB_PROPERTY_VP_SET_DISPLAY_LENGTH_FOR_CURSOR_MAX_SPEED,
	BROWSERLIB_PROPERTY_VP_SET_FORCUS_RANGE,
	BROWSERLIB_PROPERTY_VP_FRAMESET_OPERATION_MODE,
	BROWSERLIB_PROPERTY_VP_BEHAVIOR_VERSION,
	BROWSERLIB_PROPERTY_CYCLIC_FOCUS,
	BROWSERLIB_PROPERTY_FOCUSNAVIGATION,
	BROWSERLIB_PROPERTY_ENABLE_JS_SCHEME,
	BROWSERLIB_PROPERTY_MEMORYCRISIS_RESERVE,
	BROWSERLIB_PROPERTY_KEYREPEAT_INITIALDELAY,
	BROWSERLIB_PROPERTY_KEYREPEAT_DELAY,
	BROWSERLIB_PROPERTY_HTTP_BYTE_RANGE_REQUEST,
	BROWSERLIB_PROPERTY_REWRITE_REDIRECT_HTTPMETHOD,
	BROWSERLIB_PROPERTY_COLUMN_RENDERING,
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	BROWSERLIB_PROPERTY_SWIFTNAVI_FIRSTVELOCITY,
	BROWSERLIB_PROPERTY_SWIFTNAVI_FRICTION,
	BROWSERLIB_PROPERTY_SWIFTNAVI_PROCESSCYCLE,
#endif
	BROWSERLIB_PROPERTY_PROPERTIES
};

enum {
	BROWSERLIB_CONTROLANIMATION_CMD_START = 0,
	BROWSERLIB_CONTROLANIMATION_CMD_STOP,
	BROWSERLIB_CONTROLANIMATION_CMD_PAUSE,
	BROWSERLIB_CONTROLANIMATION_CMD_RESTART,

	BROWSERLIB_CONTROLANIMATION_CMDS
};

enum {
	BROWSERLIB_IMAGESAVE_CMD_ENTER = 0,
	BROWSERLIB_IMAGESAVE_CMD_EXIT,

	BROWSERLIB_IAMGESAVE_CMDS
};

enum {
	BROWSERLIB_HEADER_FORMAT_INT = 0,
	BROWSERLIB_HEADER_FORMAT_STRING,

	BROWSERLIB_HEADER_FORMATS
};

enum {
	BROWSERLIB_STATECHANGE_LOADING = 0,
	BROWSERLIB_STATECHANGE_FORMATTING,
	BROWSERLIB_STATECHANGE_HTTP_PROGRESS,
	BROWSERLIB_STATECHANGE_SECURE,
	BROWSERLIB_STATECHANGE_SECURE_INCLUSION,

	BROWSERLIB_STATECHANGES
};

enum {
	BROWSERLIB_ANCHORTYPE_CONTROL = 0,
	BROWSERLIB_ANCHORTYPE_MAILTO,
	BROWSERLIB_ANCHORTYPE_TEL,
	BROWSERLIB_ANCHORTYPE_TELAV,
	BROWSERLIB_ANCHORTYPE_HTTP,

	BROWSERLIB_ANCHORTYPES
};

enum {
	BROWSERLIB_ERROR_MAXREFRESH = SLIM_BROWSER_ERRORS + 1,

	BROWSERLIB_ERRORS
};

enum {
	BROWSERLIB_FIND_NEXT = 0,
	BROWSERLIB_FIND_PREV,
	BROWSERLIB_FINDS
};

enum {
	SLIM_CONTENT_E_ABORT = -399
};

enum {
	BROWSERLIB_CONTENTTEXT_VIEWABLE_PANE = 0,
	BROWSERLIB_CONTENTTEXT_PANE_ALL,
	BROWSERLIB_CONTENTTEXTS
};

enum {
	BROWSERLIB_HOOKCMD_ABORT = 0,
	BROWSERLIB_HOOKCMD_CMPLETE,
	BROWSERLIB_HOOKCMD_DEFAULT,
	BROWSERLIB_HOOKCMD_REPLYCMPLETE,
	BROWSERLIB_HOOKCMDS
};

enum {
	BROWSERLIB_EVENTTYPE_USER = 0,
	BROWSERLIB_EVENTTYPE_ANCHOR,
	BROWSERLIB_EVENTTYPE_XMLHTTPREQUEST,
	BROWSERLIB_EVENTTYPE_OTHER,
	BROWSERLIB_EVENTTYPES
};

enum {
	BROWSERLIB_KEY_EVENT_PRESS = 0,
	BROWSERLIB_KEY_EVENT_RELEASE,
	BROWSERLIB_KEY_EVENT_CHAR,
	BROWSERLIB_KEY_EVENTS
};

/* BRLCPRM */
enum {
	BROWSERLIB_BRLCPRM_START = SLIM_BRLCPRM_USER_start+1,
	BROWSERLIB_BRLCPRM_BROWSER,
	BROWSERLIB_BRLCPRM_MODULE_FAVICON,
	BROWSERLIB_BRLCPRM_MODULE_FAVICON_WINDOW,
	BROWSERLIB_BRLCPRM_MODULE_FEED,
	BROWSERLIB_BRLCPRM_MODULE_WEBDATA,
	BROWSERLIB_BRLCPRMS
};

enum {
	BROWSERLIB_BRWINLCPRM_START = BROWSERLIB_BRLCPRMS+1,
	BROWSERLIB_BRWINLCPRM_MEMORYCRISIS_INFO,
	BROWSERLIB_BRWINLCPRM
};

enum {
	BROWSERLIB_COUNT_TYPE_ALL = 0,
	BROWSERLIB_COUNT_TYPE_DONE,
	BROWSERLIB_COUNT_TYPE_ABORT,
	BROWSERLIB_COUNT_TYPE_ERROR,
	BROWSERLIB_COUNT_TYPE_LOADING,
	BROWSERLIB_COUNT_TYPES
};

enum {
	BROWSERLIB_RELOAD_MODE_NORMAL_ALL = 2,
	BROWSERLIB_RELOAD_MODE_FORCE_ALL,
	BROWSERLIB_RELOAD_MODE_WEAK_ALL
};

enum {
	BROWSERLIB_EXSCHEME_SUBTYPE_OTHER = 0,
	BROWSERLIB_EXSCHEME_SUBTYPE_SRCANCHOR,
	BROWSERLIB_EXSCHEME_SUBTYPE_FORMSUBMIT,
	BROWSERLIB_EXSCHEME_SUBTYPE_REDIRECT,
	BROWSERLIB_EXSCHEME_SUBTYPES
};

enum {
	BROWSERLIB_WINSTATE_DOCSTART = 0x00000001,
	BROWSERLIB_WINSTATE_DOCDONE  = 0x00000002,
	BROWSERLIB_WINSTATE_tail
};

enum {
	BROWSERLIB_POINTERMODE_NORMAL,
	BROWSERLIB_POINTERMODE_VP,
	BROWSERLIB_POINTERMODE_DEVICE,
	BROWSERLIB_POINTERMODE_UNUSED,
	BROWSERLIB_POINTERMODES
};

enum {
	BROWSERLIB_RENDERINGMODE_DESKTOP,
	BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP,
	BROWSERLIB_RENDERINGMODE_SMARTFIT,
	BROWSERLIB_RENDERINGMODE_TEXT,
	BROWSERLIB_RENDERINGMODES
};

enum {
	BROWSERLIB_FOCUSNAVIGATION_DEFAULT,
	BROWSERLIB_FOCUSNAVIGATION_4WAYFIXED,
	BROWSERLIB_FOCUSNAVIGATIONS
};

enum {
	BROWSERLIB_CERT_NAME_C = 0,
	BROWSERLIB_CERT_NAME_S,
	BROWSERLIB_CERT_NAME_L,
	BROWSERLIB_CERT_NAME_ST,
	BROWSERLIB_CERT_NAME_O,
	BROWSERLIB_CERT_NAME_OU,
	BROWSERLIB_CERT_NAME_CN,
	BROWSERLIB_CERT_NAME_EMAIL,
	BROWSERLIB_CERT_NAMES
};

/*-----struct-----*/

typedef struct TBrowserLib_ TBrowserLib;
typedef struct TBrowserLibPageInfo_ TBrowserLibPageInfo;
typedef struct TBrowserLibImageInfo_ TBrowserLibImageInfo;
typedef struct TBrowserLibSetImage_ TBrowserLibSetImage;
typedef struct TBrowserLibBrCmdHandler_ TBrowserLibBrCmdHandler;
typedef struct TBrowserLibWindow_ TBrowserLibWindow;
typedef struct TBrowserLibDownloadInfo_ TBrowserLibDownloadInfo;
typedef struct TBrowserLibAnchorData_ TBrowserLibAnchorData;
typedef struct TBaseAttribute_ TBaseAttribute;
typedef struct TBrowserLibCallBacks_ TBrowserLibCallBacks;
typedef struct TBrowserLibDownloadParamInfo_ TBrowserLibDownloadParamInfo;
typedef struct TBrowserLibRequestConnectionPaneList_ TBrowserLibRequestConnectionPaneList;
#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
typedef struct TBrowserLibBGSoundInfo_ TBrowserLibBGSoundInfo;
#endif
typedef struct TBrowserLibWindowSelectedText_ TBrowserLibWindowSelectedText;
typedef struct TBrowserLibTextControlCallBacks_ TBrowserLibTextControlCallBacks;

typedef struct TBrowserLibNotifyError_ TBrowserLibNotifyError;
typedef struct TBrowserLibNotifyContentError_ TBrowserLibNotifyContentError;
typedef struct TBrowserLibNotifyStateChange_ TBrowserLibNotifyStateChange;
typedef struct TBrowserLibNotifyUIGuidance_ TBrowserLibNotifyUIGuidance;
typedef struct TBrowserLibRequestConnection_ TBrowserLibRequestConnection;
typedef struct TBrowserLibRequestExScheme_ TBrowserLibRequestExScheme;
typedef struct TBrowserLibRequestRedirectConfirm_ TBrowserLibRequestRedirectConfirm;
typedef struct TBrowserLibRequestCookieConfirm_ TBrowserLibRequestCookieConfirm;
typedef struct TBrowserLibRequestHistoryBackForwConfirm_ TBrowserLibRequestHistoryBackForwConfirm;
typedef struct TBrowserLibRequestServerCertConfirm_ TBrowserLibRequestServerCertConfirm;
typedef struct TBrowserLibRequestClientCertSelect_ TBrowserLibRequestClientCertSelect;
typedef struct TBrowserLibRequestStartScript_ TBrowserLibRequestStartScript;
typedef struct TBrowserLibHelper_ TBrowserLibHelper;
typedef struct TBrowserLibHelperData_ TBrowserLibHelperData;
typedef struct TBrowserLibHelperDone_ TBrowserLibHelperDone;
typedef struct TBrowserLibRequestJSAlert_ TBrowserLibRequestJSAlert;
typedef struct TBrowserLibRequestJSConfirm_ TBrowserLibRequestJSConfirm;
typedef struct TBrowserLibRequestJSPrompt_ TBrowserLibRequestJSPrompt;
#ifdef SLIM_CONFIG_DOM
typedef struct TBrowserLibRequestJSTimeout_ TBrowserLibRequestJSTimeout;
#endif
typedef struct TBrowserLibRequestOpenWindow_ TBrowserLibRequestOpenWindow;
typedef struct TBrowserLibRequestCloseWindow_ TBrowserLibRequestCloseWindow;
typedef struct TBrowserLibRequestDeleteWindow_ TBrowserLibRequestDeleteWindow;
#ifdef SLIM_CONFIG_USE_WML
typedef struct TBrowserLibNotifyWMLError_ TBrowserLibNotifyWMLError;
#endif
typedef struct TBrowserLibNotifyInputFormatError_ TBrowserLibNotifyInputFormatError;
typedef struct TBrowserLibNotifyXMLSAXError_ TBrowserLibNotifyXMLSAXError;
typedef struct TBrowserLibRequestRequestPost_ TBrowserLibRequestRequestPost;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
typedef struct TBrowserLibRequestWMLSAlert_ TBrowserLibRequestWMLSAlert;
typedef struct TBrowserLibRequestWMLSConfirm_ TBrowserLibRequestWMLSConfirm;
typedef struct TBrowserLibRequestWMLSPrompt_ TBrowserLibRequestWMLSPrompt;
#endif

typedef struct TBrowserLibObjectParamInfo_ TBrowserLibObjectParamInfo;
typedef struct TBrowserLibRequestAuth_ TBrowserLibRequestAuth;
typedef struct TBrowserLibProperty_ TBrowserLibProperty;
typedef struct TBrowserLibWindowProperty_ TBrowserLibWindowProperty;
typedef struct TBrowserLib_VisitList_ TBrowserLib_VisitList;
typedef struct TBrowserLibElementAttribute_ TBrowserLibElementAttribute;
typedef struct TBrowserLibElementName_ TBrowserLibElementName;

#ifdef BROWSERLIB_CONFIG_USE_DRM
typedef struct TBrowserLibMediaObject_ TBrowserLibMediaObject;
typedef struct TBrowserLibRequestGetMediaObject_ TBrowserLibRequestGetMediaObject;
typedef struct TBrowserLibRequestGetMediaObjectDetermine_ TBrowserLibRequestGetMediaObjectDetermine;
#endif
typedef struct TBrowserLibNotifyWindowState_ TBrowserLibNotifyWindowState;
typedef struct TBrowserLibNotifyPaneState_ TBrowserLibNotifyPaneState;
typedef struct TBrowserLibNotifyFrameSetState_ TBrowserLibNotifyFrameSetState;
typedef struct TBrowserLibRequestSendHTTPRequest_ TBrowserLibRequestSendHTTPRequest;
typedef struct TBrowserLibNotifyChangeBrowsingMode_ TBrowserLibNotifyChangeBrowsingMode;
typedef struct TBrowserLibKeyEvent_ TBrowserLibKeyEvent;
typedef struct TBrowserLibMouseEvent_ TBrowserLibMouseEvent;
typedef struct TKeyRepeatArg_ TKeyRepeatArg;

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
typedef struct TBrowserLibPageThumbnail_ TBrowserLibPageThumbnail;
typedef struct TBrowserLibThumbnail_ TBrowserLibThumbnail;
#endif

typedef struct TBrowserLibRDNInfo_ TBrowserLibRDNInfo;
typedef struct TBrowserLibSerialNumber_ TBrowserLibSerialNumber;
typedef struct TBrowserLibCertInfo_ TBrowserLibCertInfo;

/* Reply */
typedef struct TBrowserLibReplyRequestAuth_ TBrowserLibReplyRequestAuth;
typedef struct TBrowserLibReplyRequestJSPrompt_ TBrowserLibReplyRequestJSPrompt;
#ifdef SLIM_CONFIG_DOM
typedef struct TBrowserLibReplyRequestJSTimeout_ TBrowserLibReplyRequestJSTimeout;
#endif
typedef struct TBrowserLibReplyRequestConnection_ TBrowserLibReplyRequestConnection;
typedef struct TBrowserLibReplyRequestRedirect_ TBrowserLibReplyRequestRedirect;
typedef struct TBrowserLibReplyRequestHistoryBackForw_ TBrowserLibReplyRequestHistoryBackForw;
typedef struct TBrowserLibReply_ TBrowserLibReply;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
typedef struct TBrowserLibReplyRequestWMLSPrompt_ TBrowserLibReplyRequestWMLSPrompt;
#endif
typedef struct TBrowserLibReplyRequestOpenWindow_ TBrowserLibReplyRequestOpenWindow;
typedef struct TBrowserLibNotifyStreamState_ TBrowserLibNotifyStreamState;
typedef struct TBrowserLibNotifyContentState_ TBrowserLibNotifyContentState;
typedef struct TBrowserLibWindowProgressInfo_ TBrowserLibWindowProgressInfo;

/* OLD */
typedef struct TBrowserLibCmdHandlers_ TBrowserLibCmdHandlers;

struct TBrowserLibTimer_ {
	BrowserTimer_TimerProc fProc;
	slim_opaque fArg;
	slim_int fTimeout;
	slim_int fLast;
};

struct TBrowserLib_VisitList_ {
	TString fVisitListName;
	slim_int fVisitListChecksum;
	slim_bool fAutoSave;
};

struct TBrowserLibProperty_ {
	TString fUserAgent;
	TString fFileSchemePrefix;
	TBrowserLib_VisitList fVisitList;
	TString fAuthFileName;
	TString fCookieFileName;
	slim_int fMovePageHScroll;
	slim_int fMoveHScroll;
	slim_int fMovePageWScroll;
	slim_int fMoveWScroll;
	slim_bool fHelperDownloadConsume;
	slim_int fKeyRepeatInitialDelay;
	slim_int fKeyRepeatDelay;
	slim_bool fEnableHTTPByteRangeRequest;
};

struct TBrowserLibWindowProperty_ {
	slim_int fMovePageHScroll;
	slim_int fMovePageWScroll;
	slim_int fMoveHScroll;
	slim_int fMoveWScroll;
};

struct TBrowserLibReplyRequestConnection_ {
	TContent *fContent;
	TBrowserWindow *fWindow;
	slim_int fPreferedContentType;
};

struct TBrowserLibReplyRequestAuth_ {
	TString fPass;
	TString fUser;
};

struct TBrowserLibReplyRequestJSPrompt_ {
	TString fValue;
};

#ifdef SLIM_CONFIG_DOM
struct TBrowserLibReplyRequestJSTimeout_ {
	slim_int fAction;
};
#endif

struct TBrowserLibReplyRequestRedirect_ {
	TURLString fNewURL;
	TURLString fURL;
};

struct TBrowserLibReplyRequestHistoryBackForw_ {
	TBrowserLibRequestConnectionPaneList *fPaneList;
	slim_int fPaneListLength;
};

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
struct TBrowserLibReplyRequestWMLSPrompt_ {
	TString fValue;
};
#endif

struct TBrowserLibReplyRequestOpenWindow_ {
	TFixedString fTargetname;
	TFixedString fFeature;
};

struct TBrowserLibNotifyChangeBrowsingMode_ {
	TBrowserWindow *fWindow;
};

struct TBrowserLibReply_ {
	union {
		TBrowserLibReplyRequestAuth RequestAuth;
		TBrowserLibReplyRequestJSPrompt RequestJSPrompt;
#ifdef SLIM_CONFIG_DOM
		TBrowserLibReplyRequestJSTimeout RequestJSTimeout;
#endif
		TBrowserLibReplyRequestConnection RequestConnection;
		TBrowserLibReplyRequestRedirect RequestRedirect;
		TBrowserLibReplyRequestHistoryBackForw RequestHistoryBackForw;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
		TBrowserLibReplyRequestWMLSPrompt RequestWMLSPrompt;
#endif
		TBrowserLibReplyRequestOpenWindow RequestOpenWindow;
	} u;
};

struct TBrowserLibKeyEvent_ {
	slim_int fID;	/* type */
	slim_int fKeyCode;
	slim_int fKeyChar;
	slim_int fModifiers;
};

struct TBrowserLibMouseEvent_ {
	slim_int fID;
	slim_int fX;
	slim_int fY;
	slim_int fModifiers;
	slim_int fButtonID;
	slim_int fWheelDelta;
	slim_int fDetail;	/* Number of click or lines */
};

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
struct TMemoryCrisisReserveContext_ {
	slim_bool (*fBrowserWindow_BackupInitProc)(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type);
	slim_int fMemoryCrisisReserveSize;
	slim_handle fMemoryCrisisReserve;
	slim_bool fIsMemoryCrisisRecovered;
};
typedef struct TMemoryCrisisReserveContext_ TMemoryCrisisReserveContext;
#endif

/* KeyRepeat */
struct TKeyRepeatArg_ {
	TBrowserLib *fBrowserLib;
	slim_int fDelay;
	TAWSEventListener fListener;
	TUIEventHandler *fHandler;
	TBrowserLibKeyEvent fEvent;
};

struct TBrowserLibTextControlCallBacks_ {
	slim_opaque (*fEnterTextControlProc)(TAWSControl in_control, TAWSControlInfo *in_info, TRect *in_rect, slim_opaque in_arg);
	void (*fLeaveTextControlProc)(TAWSControl in_control, slim_opaque in_text_control, slim_opaque in_arg);
	void (*fMoveTextControlProc)(slim_opaque in_text_control, slim_int in_dx, slim_int in_dy, slim_opaque in_arg);
	slim_bool (*fGetTextControlValueProc)(slim_opaque in_text_control, slim_int in_charset, TString *out_string, slim_opaque in_arg);
	slim_bool (*fSetTextControlValueProc)(slim_opaque in_text_control, slim_int in_charset, TString in_string, slim_opaque in_arg);
	void (*fShowTextControlProc)(slim_opaque in_text_control, slim_bool in_show, slim_opaque in_arg);
};

/* CallBack */
typedef void (*TBrowserLib_GetPaneRectProc)(TAWSPane ,TRect *);
typedef void (*TBrowserLib_NotifyUIGuidanceProc)(TBrowserLib *,TBrowserLibNotifyUIGuidance *);
typedef void (*TBrowserLib_WakeUpCallBackProc)(TBrowserLib *);
typedef slim_int (*TBrowserLib_HookBrCmdProc)(slim_opaque in_context, TBrowserCommand *inout_cmd, TBrowserReply *inout_reply);
typedef void (*TBrowserLib_NotifyStateChangeProc)(TBrowserLib *self, TBrowserLibNotifyStateChange *in_notify);
typedef void (*TBrowserLib_NotifyFocusMoveProc)(TBrowserLib* self, TBrowserWindow* in_window);

typedef slim_bool (*TBrowserLib_Main_InitializeProc)(TBrowserMain *self, TBrowser *in_browser, TBrowserTimerImpl *in_timerimpl, slim_opaque in_user_data);
typedef slim_int (*TBrowserLib_PageSaveFeedProc)(TBrowserLib *self, slim_opaque in_id, slim_int in_len,slim_byte** out_buf, slim_int* out_len);
typedef void (*TBrowserLib_PageSaveFeedEndProc)(TBrowserLib *self, slim_opaque in_id,slim_int in_by);

#ifdef BROWSERLIB_CONFIG_USE_JAD
typedef void (*TBrowserLib_NotifyJAMAttrsInfoProc)(TBrowserLib *self, TJAMAttrsInfo *in_info);
#endif

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
typedef struct TBLibSwiftNaviParam_ TBLibSwiftNaviParam;
struct TBLibSwiftNaviParam_ {
	TSwiftNaviSetting fSetting;
	TSwiftNaviContext fContext;
	struct TBrowserLibTimer_ fTimer;
	TBrowserWindow *fLastProcessWindow;
	slim_int fMainMoveDir;
	slim_int fSubMoveDir;
	TRect fPrevFocusRect;
};
#endif /* end BROWSERLIB_CONFIG_USE_SWIFTNAVI */

struct TBrowserLib_ {
	TBrowser *fBrowser;
	TBrowserMain fBrowserMain;
	TBrowserCommandHandler fBrowserCommandHandler;
	TBrowserTimerImpl fTimerImpl;
	struct TBrowserLibTimer_ fTimers[BROWSERLIB_BROWSERTIMERIMPL_MAX_TIMER];

	TBrowserLibCallBacks *fCallBacks;
	TBrowserLibBrCmdHandler *fBrCmdHandlers;
	THTTPChannel_HeaderReceivedCallback fHTTPHeaderReceivedCallback;
	slim_opaque fHTTPHeaderReceivedCallbackAux;

	/* Property */
	TBrowserLibProperty fProperty;
	/* Internal State */
	slim_int fState;		/* All Status(not LibWindow) */
	slim_int fSuspend;
	TBrowserCommand *fCmd;
	TBrowserReply fCmdReply;
	TContentRequest *fContentRequest;
	TURLString fRequestedURL;
	TURLString fRedirectURL;

	slim_int fReplyCheck;
	slim_int fReplyStatus;
	TBrowserLibReply fReply;

	TBrowserLibWindow *fLibWindow;
	TBrowserLibDownloadInfo *fDownloadInfo;

	/* Carrier */
	slim_opaque fCarrier;

	/* FocusHandler */
	TFocusHandler fDefaultFocusHandler;
	TSmartFocusHandler fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPES];
	TFocusHandler *fFocusHandler[BROWSERLIB_RENDERINGMODES];
	TFocusHandler fFocusHandlerJump;

	/* TBrowserLib_NotifyUIGuidanceProc */
	TBrowserLib_NotifyUIGuidanceProc fNotifyUIGuidanceProc;

	/* WakeUpCallBack */
	TBrowserLib_WakeUpCallBackProc fWakeUpCallBackProc;

	/* Main Initialize*/
	TBrowserLib_Main_InitializeProc fMainInitializeProc;

	/* State change*/
	TBrowserLib_NotifyStateChangeProc fStateChangeProc;

	/* focus move */
	TBrowserLib_NotifyFocusMoveProc fNotifyFocusMoveProc;

	/* Enhancing function */
	slim_opaque fEnhancingFunc;
#ifdef BROWSERLIB_CONFIG_USE_DRM
	/* DRMManager */
	TDRMManager fDRMManager;
#endif
	/* Redirect Refresh */
	slim_int fMaxRefresh;

	/* Cachetype */
	slim_int fCacheType;
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	/*UIEventHandler*/
	TUIEventHandler *fUIEventHandler;
	UIEventHandler_FilterProc fAppEventFilterProc[SLIM_NF_BRUIEV_EVENTS];
	UIEventHandler_HandleProc fAppEventHandleProc[SLIM_NF_BRUIEV_EVENTS];
#endif
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	/* PageThumbnail */
	TBrowserLibPageThumbnail *fPageThumbnail;
	slim_bool fIsCreatingPageThumbnail;
	TAWSPane_GetPageThumbnailDrawContextProc fGetPageThumbnailDrawContextProc;
	TAWSPane_ReleasePageThumbnailDrawContextProc fReleasePageThumbnailDrawContextProc;
#endif
#ifdef BROWSERLIB_CONFIG_USE_JAD
	TJAMAttrsInfo fJAMAttrsInfo;
	TBrowserLib_NotifyJAMAttrsInfoProc fNotifyJAMAttrsInfoProc;
#endif

	/* window initproc*/
	BrowserWindow_InitProc fWindowDefaultInitProc;
	BrowserWindow_TidyProc fWindowDefaultTidyProc;
	BrowserWindow_InitProc fViewerWindowDefaultInitProc;
	BrowserWindow_TidyProc fViewerWindowDefaultTidyProc;

	/* pagesave list*/
	TSavedPageDataFeeder fSavedPageDataFeeder;
	TBrowserLib_PageSaveFeedProc fFeedProc;
	TBrowserLib_PageSaveFeedEndProc fFeedEndProc;
	BrowserHistory_UpdateProc fDefaultHistoryUpdateProc;

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	/* visited PageThumbnail */
	slim_bool fVstPageThumbnailEnable;
	slim_opaque fVstPageThumbnailTaskID;
	TPageThumbnailCache fVstPageThumbnailCache;
	TPageThumbnailMaker fVstPageThumbnailMaker;
#endif
	
	/* IME related */
	TBrowserLibTextControlCallBacks fTextControlCallBacks;
	slim_opaque fTextControlCallBackArg;

	slim_bool fIsJSSchemeEnabled;

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
	/* Memory Crisis Reserve */
	TMemoryCrisisReserveContext fMemoryCrisisReserveContext;
#endif

	/* key repeat */
	TKeyRepeatArg fKeyRepeatTimerArg;
	TBrowserTimer fKeyRepeatTimerId;

	/* RetryRequest */
	TBrowserPane* fContentErrorPane;

	/* Force call GET method when HTTP 301-306 are returned */
	slim_bool fRewriteRedirectHTTPMethod;

	slim_bool fColumnRendering;

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	/* SwiftNavi mode */
	TBLibSwiftNaviParam fSwiftNaviParam;
#endif

	slim_bool fUseInlineTextInput;

	/* UserData */
	slim_opaque fUserData;
};

struct TBrowserLibPageInfo_ {
	TURLString fURL;
	slim_int fContentType;
	slim_int fCharset;
	slim_int fInternalCharset;
	slim_int fCurrentLength;
	slim_int fContentLength;
	slim_int fOriginalLength;
	TString fTitle;
	slim_bool fIsPageSave;
	TString fHTTPHeader;
	slim_bool fNoSave;
	slim_int fHTTPStatusCode;
#ifdef BROWSERLIB_CONFIG_USE_DRM
	slim_int fDRMType;
#endif /*BROWSERLIB_CONFIG_USE_DRM*/
};

struct TBrowserLibImageInfo_ {
	slim_int fContentType;
	slim_int fContentLength;
	slim_int fCurrentLength;
	TURLString fURL;
	slim_bool fRedistributable;
	slim_bool fDecodeOK;
	TString fHTTPHeader;
	slim_bool fNoSave;
};

struct TBrowserLibObjectParamInfo_ {
	slim_int fParams; 
	TString *fName; 
	TString *fValue; 
	TString *fValueType;
};

struct TBrowserLibSetImage_ {
	slim_int fType;
	slim_int fContentType;
	slim_byte *fData;
	slim_int fSize;
};

struct TBrowserLibBrCmdHandler_ {
	struct TBrowserLibBrCmdHandler_ *fNext;
	slim_int fCode;
	slim_opaque fContext;
	slim_int (*fBrowserLibBrCmdProc)(slim_opaque in_context, TBrowserCommand *inout_cmd, TBrowserReply *inout_reply);
};

struct TBrowserLibWindow_ {
	TBrowserWindow *fBrowserWindow;
	TBrowserLibWindow *fNext;
	slim_int fState;
	slim_int fStateChange;
	slim_bool fIsRootDocSecure;
	slim_int fPreferedContentType;
	TBrowserPageSaveInfo *fPageSaveInfo;
	TBrowserPageSaveInfo *fPageLoadInfo;
	slim_int fCountRefresh;					/* RefreshCount */
	slim_opaque fEnhancingData;
	slim_int fUIGuidance;
	slim_pix fKeepObjectElement;
	slim_bool fRenovate;
	TFocusHandler *fFocusHandler[BROWSERLIB_RENDERINGMODES];
	slim_int fWindowStateFlag;	/* BROWSERLIB_WINSTATE_XXX */
	slim_int fPointerMode; /* BROWSERLIB_POINTERMODE_XXX */
	slim_int fLastRenderingMode; /* BROWSERLIB_RENDERINGMODE_XXX */
	TBrowserLibWindowProperty fProperty;
	TBrowserLibMouseEvent fLastMouseEvent;
	slim_int fLastProgressPercent;
	TAWSEventListener fKeyEventListener;
	TContent fSaveImageContent;
	slim_opaque fTextControl;
};

struct TBrowserLibDownloadInfo_ {
	TBrowserLibDownloadInfo *fNext;
	slim_int fId;							/* DownLoad ID */
	slim_int fType;							/* AncorType */
	slim_pix fHelperPix;					/* HelperIndex */
	slim_bool fSuspending;					/* Suspend Flag */
	slim_bool fCache;
	slim_int fRcv;
	slim_bool fIsLockd;
	slim_int fSaved;
	slim_opaque fUserData;
	slim_bool fHelperDownloadConsume;
	slim_bool fAborted;
};

struct TBrowserLibDownloadParamInfo_ {
	slim_int fType;
	slim_char* fHTTPHeader;
	slim_char* fURL;
	slim_bool fIsChunk;
	slim_int fStatusCode;
	slim_int fMethod;
};

struct TBrowserLibElementAttribute_ {
	slim_char *fName;
	slim_char *fValue;
};

struct TBrowserLibElementName_ {
	slim_char *fName;
};

#ifdef BROWSERLIB_CONFIG_USE_DRM
struct TBrowserLibMediaObject_ {
	TString fHttpheader;
	slim_vhandle fContent;
	slim_int fContentLength;
	slim_int fCurrentLength;
	slim_int fMimetype;
	slim_char* fUID;
	TDRMUsageContext *fDRMUsageContext;
	TDRMMediaObject *fDRMMediaObject;
	slim_int fSetContentType;
	slim_int fActionType;
	slim_bool fOk;
};
#endif

#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
struct TBrowserLibBGSoundInfo_ {
	slim_char*	fURL;
	slim_char*	fHTTPHeader;
	slim_vhandle	fContent;
	slim_int	fLength;
	slim_int	fMimeType;
	slim_int	fLoop;
	slim_int	fBalance;
	slim_int	fVolume;
	slim_bool	fNoSave;
	slim_bool	fIsComplete;
};
#endif

struct TBrowserLibWindowSelectedText_ {
	slim_char *fSelectedText;
};

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
struct TBrowserLibThumbnail_ {
	slim_bool fIsRawData;
	slim_int fMIMEType;
	TWWWImage fImage;
	slim_byte *fData;
	slim_int fLength;
};
#endif

struct TBrowserLibRDNInfo_ {
	slim_char *fName;
	slim_int fLen;
	slim_int fStrType;
};

struct TBrowserLibSerialNumber_ {
	slim_char *fNumber;
	slim_int fLen;
};

struct TBrowserLibCertInfo_ {
	slim_int fVersion;
	slim_int fSignAlgo;
	slim_time fValidityStart;
	slim_time fValidityEnd;
	slim_int fRSAPublicKeyBits;
	TBrowserLibSerialNumber fSerialNumber;
	TBrowserLibRDNInfo fIssuerRDN[BROWSERLIB_CERT_NAMES];
	TBrowserLibRDNInfo fSubjectRDN[BROWSERLIB_CERT_NAMES];
};

/* callback */
struct TBrowserLibNotifyError_ {	
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fType;
	slim_int fCode;
	slim_char *fURL;
};

struct TBrowserLibNotifyContentError_ {	
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fCode;
	slim_int fStatus;
	slim_int fBy;
	slim_char *fURL;
	slim_int fMethod;
	slim_bool fInclusion;
};

struct TBrowserLibNotifyStateChange_ {	
	TBrowserWindow *fWindow;
	slim_int fType;
	slim_bool fValue;
};

struct TBrowserLibNotifyUIGuidance_ {
	TBrowserWindow *fWindow;
	slim_int fValue;
};

struct TBrowserLibRequestConnectionPaneList_ {
	TBrowserPane* fPane;
	slim_char* fURL;
	slim_char* fNextURL;
};

struct TBrowserLibRequestConnection_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fBy;
	slim_char *fURL;
	slim_bool fConnect;	
	slim_int fMethod;
	slim_int fEventType;
	slim_int fPaneListLength;
	TBrowserLibRequestConnectionPaneList *fPaneList;
};

struct TBrowserLibRequestExScheme_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_char *fURL;
	slim_int fSubtype;
};

struct TBrowserLibRequestAuth_ {
	slim_char *fRealm;
	slim_char *fURL;
	slim_char *fUser;
	slim_char *fPass;
	slim_int fTarget;
	slim_int fType;
	slim_char *fChallenge;
	slim_int fCount;
};

struct TBrowserLibRequestRedirectConfirm_ {	
	slim_char *fURL;
	slim_char *fNewURL;
	slim_int fStatus;
	slim_bool fInclusion;
	slim_int fMethod;
};

struct TBrowserLibRequestCookieConfirm_ {
	THTTPCookies *fCookies;
	slim_char *fURL;
	slim_char *fCookieString;
};

struct TBrowserLibRequestHistoryBackForwConfirm_ {
	TBrowserWindow *fWindow;
	slim_char *fURL;
};

struct TBrowserLibRequestServerCertConfirm_ {
	slim_int fVerifyResult;
	TCertList fCertList;
};

struct TBrowserLibRequestClientCertSelect_ {
	TClientCertList fCertList;
};

struct TBrowserLibRequestStartScript_ {
	TBrowserPane *fPane;
};

struct TBrowserLibHelper_ {
	TBrowserLibDownloadParamInfo fDownloadInfo;
};

struct TBrowserLibHelperData_ {
	slim_int fId;
	slim_int fLen;
	slim_byte *fData;
	slim_int fReceivedLength;
};

struct TBrowserLibHelperDone_ {	
	slim_int fId;
	slim_bool fCompleted;
	slim_int fCode;
};

struct TBrowserLibRequestJSAlert_ {	
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TDOMBind *fBind;
	slim_char *fMessage;
	TInvokerInfo fInvokerinfo;
};

struct TBrowserLibRequestJSConfirm_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TDOMBind *fBind;
	slim_char *fMessage;
	TInvokerInfo fInvokerinfo;
};

struct TBrowserLibRequestJSPrompt_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	TDOMBind *fBind;
	slim_char *fMessage;
	slim_char *fValue;
	TInvokerInfo fInvokerinfo;
};

#ifdef SLIM_CONFIG_DOM
struct TBrowserLibRequestJSTimeout_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
};
#endif

struct TBrowserLibRequestOpenWindow_ {
	TBrowserPane *fSrcpane;
	slim_char* fTargetname;
	slim_char* fFeature;
	slim_int fBy;
	slim_bool fWithrequest;
	TContentRequest fContentrequest;
	TInvokerInfo fInvokerinfo;
	TDOMBind *fBind;
	slim_bool fIsUnwantedPopup;
};

struct TBrowserLibRequestCloseWindow_ {	
	TBrowserWindow *fWindow;
	TBrowserPane *fSrcpane;
	slim_int fBy;
	TInvokerInfo fInvokerinfo;
};

struct TBrowserLibRequestDeleteWindow_ {
	TAWSWindow fAwswindow;
	TBrowserWindow *fWindow;
};

#ifdef SLIM_CONFIG_USE_WML
struct TBrowserLibNotifyWMLError_ {
	slim_int fSubtype;
	slim_char *fURL;
	slim_char *fReferrer;
	slim_char *fDomain;
	slim_char *fPath;
	slim_char *fMessage;
};
#endif

struct TBrowserLibNotifyInputFormatError_ {	
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_char* fFormat;
	slim_char* fValue;
};

struct TBrowserLibNotifyXMLSAXError_ {	
	TSAXParseException *fException;
};

#ifdef BROWSERLIB_CONFIG_USE_DRM
struct TBrowserLibRequestGetMediaObject_ {
	TBrowserLibMediaObject *fObject;
};

struct TBrowserLibRequestGetMediaObjectDetermine_ {	
	TBrowserLibMediaObject *fObject;
};
#endif 

struct TBrowserLibRequestRequestPost_ {	
	slim_char *fURL;
	TPostData fPostdata;
};

#ifdef SLIM_CONFIG_USE_WMLSCRIPT

struct TBrowserLibRequestWMLSAlert_ {
	slim_char *fMessage;
};

struct TBrowserLibRequestWMLSConfirm_ {
	slim_char *fMessage;
};

struct TBrowserLibRequestWMLSPrompt_ {
	slim_char *fMessage;
	slim_char *fValue;
};

#endif
struct TBrowserLibNotifyPaneState_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fState;
};

struct TBrowserLibNotifyWindowState_ {
	TBrowserWindow *fWindow;
	slim_int fState;
};

struct TBrowserLibNotifyFrameSetState_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_int fState;
};

struct TBrowserLibRequestSendHTTPRequest_ {
	slim_char* fURL;
	slim_int fMethod;
	slim_bool fRePost;
	TPostData fPostData;
};

struct TBrowserLibNotifyContentState_ {
	TBrowserWindow *fWindow;
	TBrowserPane *fPane;
	slim_char *fURL;
	slim_int fState;
};

struct TBrowserLibNotifyStreamState_ {
	TBrowserWindow *fWindow;
	slim_char *fURL;
	slim_int fState;
};

struct TBrowserLibCallBacks_ {
	void (*fNotifyErrorProc)(TBrowserLib *self, TBrowserLibNotifyError *in_notify);
	void (*fNotifyContentErrorProc)(TBrowserLib *self, TBrowserLibNotifyContentError *in_notify);
	void (*fRequestConnectionProc)(TBrowserLib *self, TBrowserLibRequestConnection *in_request);
	void (*fRequestExSchemeRequestProc)(TBrowserLib *self, TBrowserLibRequestExScheme *in_notify);
	void (*fRequestAuthProc)(TBrowserLib *self, TBrowserLibRequestAuth *in_request);
	void (*fRequestRedirectConfirmProc)(TBrowserLib *self, TBrowserLibRequestRedirectConfirm *in_request);
	void (*fRequestCookieConfirmProc)(TBrowserLib *self, TBrowserLibRequestCookieConfirm *in_request);
	void (*fRequestHistoryBackForwConfirmProc)(TBrowserLib *self, TBrowserLibRequestHistoryBackForwConfirm *in_request);
	void (*fRequestServerCertConfirmProc)(TBrowserLib *self, TBrowserLibRequestServerCertConfirm *in_request);
	void (*fRequestClientCertSelectProc)(TBrowserLib *self, TBrowserLibRequestClientCertSelect *in_request);
	void (*fRequestStartScriptProc)(TBrowserLib *self, TBrowserLibRequestStartScript *in_request);
	void (*fHelperProc)(TBrowserLib *self, TBrowserLibHelper *in_request);
	void (*fHelperDataProc)(TBrowserLib *self, TBrowserLibHelperData *in_request);
	void (*fHelperDoneProc)(TBrowserLib *self, TBrowserLibHelperDone *in_request);
	void (*fRequestJSAlertProc)(TBrowserLib *self, TBrowserLibRequestJSAlert *in_notify);
	void (*fRequestJSConfirmProc)(TBrowserLib *self, TBrowserLibRequestJSConfirm *in_request);
	void (*fRequestJSPromptProc)(TBrowserLib *self, TBrowserLibRequestJSPrompt *in_request);
#ifdef SLIM_CONFIG_DOM
	void (*fRequestJSTimeoutProc)(TBrowserLib *self, TBrowserLibRequestJSTimeout *in_request);
#endif
	void (*fRequestOpenWindowProc)(TBrowserLib *self, TBrowserLibRequestOpenWindow *in_request);
	void (*fRequestCloseWindowProc)(TBrowserLib *self, TBrowserLibRequestCloseWindow *in_request);
	void (*fRequestDeleteWindowProc)(TBrowserLib *self, TBrowserLibRequestDeleteWindow *in_request);
#ifdef SLIM_CONFIG_USE_WML
	void (*fNotifyWMLErrorProc)(TBrowserLib *self, TBrowserLibNotifyWMLError *in_notify);
#endif
	void (*fNotifyInputFormatErrorProc)(TBrowserLib *self, TBrowserLibNotifyInputFormatError *in_notify);
	void (*fNotifyXMLSAXErrorProc)(TBrowserLib *self, TBrowserLibNotifyXMLSAXError *in_notify);
#ifdef BROWSERLIB_CONFIG_USE_DRM
	void (*fRequestGetMediaObjectProc)(TBrowserLib *self, TBrowserLibRequestGetMediaObject *in_request);
	void (*fRequestGetMediaObjectDetermineProc)(TBrowserLib *self, TBrowserLibRequestGetMediaObjectDetermine *in_request);
#endif
	void (*fRequestPostProc)(TBrowserLib *self, TBrowserLibRequestRequestPost *in_request);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	void (*fRequestWMLSAlertProc)(TBrowserLib *self, TBrowserLibRequestWMLSAlert *in_request);
	void (*fRequestWMLSConfirmProc)(TBrowserLib *self, TBrowserLibRequestWMLSConfirm *in_request);
	void (*fRequestWMLSPromptProc)(TBrowserLib *self, TBrowserLibRequestWMLSPrompt *in_request);
#endif
	void (*fNotifyPaneStateProc)(TBrowserLib *self, TBrowserLibNotifyPaneState *in_notify);
	void (*fNotifyWindowStateProc)(TBrowserLib *self, TBrowserLibNotifyWindowState *in_notify);
	void (*fNotifyFrameSetStateProc)(TBrowserLib *self, TBrowserLibNotifyFrameSetState *in_notify);
	void (*fRequestSendHTTPRequestProc)(TBrowserLib *self, TBrowserLibRequestSendHTTPRequest *in_request);
	void (*fNotifyContentStateProc)(TBrowserLib *self, TBrowserLibNotifyContentState *in_notify);
	void (*fNotifyStreamStateProc)(TBrowserLib *self, TBrowserLibNotifyStreamState *in_notify);
	void (*fNotifyChangeBrowsingModeProc)(TBrowserLib *self, TBrowserLibNotifyChangeBrowsingMode *in_notify);
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	TAWSPane_GetPageThumbnailDrawContextProc fGetPageThumbnailDrawContextProc;
	TAWSPane_ReleasePageThumbnailDrawContextProc fReleasePageThumbnailDrawContextProc;
#endif
};

struct TBrowserLibWindowProgressInfo_ {
	/* copied member from TBrowserWindowProgressInfo */
	slim_int fDoneFlag;
	slim_int fTotalRequestLength;
	slim_int fTotalRequestSent;
	slim_int fContents;
	slim_int fTotalCurrentLength;
	slim_int fTotalContentLength;
	slim_int fUnknownContents;
	slim_int fUnknownCurrentLength;
	slim_int fPercent;

	slim_int fTotalImages;
	slim_int fTotalLoadedImages;
	slim_int fOptimizedPercent;
};
/*-----API-----*/

/*-----Initialize and Setting----*/

SLIM_API slim_int TBrowserLib_Initialize(TBrowserLib *self, TBrowser *in_browser, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed_aws, slim_int in_pixmap_type, slim_int in_alpha_pixmap_type);
SLIM_API void TBrowserLib_Finalize(TBrowserLib *self);
SLIM_API void TBrowserLib_SetPref(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPrefSet *in_set, slim_bool in_renovate);
SLIM_API slim_int TBrowserLib_OpenCertDB(TBrowserLib *self, TCertList *out_cert);
SLIM_API void TBrowserLib_CloseCertDB(TBrowserLib *self, TCertList in_cert);
SLIM_API slim_int TBrowserLib_CertInfo(TBrowserLib *self, TCertList in_list, slim_int in_index, TBrowserLibCertInfo *out_info);
SLIM_API void TBrowserLibCertInfo_Tidy(TBrowserLibCertInfo *self);
SLIM_API slim_int TBrowserLib_FindCertListIndexByType(TBrowserLib *self, TCertList in_list, slim_int in_index, slim_int in_type);
SLIM_API TBrowserWindow *TBrowserLib_NewBrowserWindow(TBrowserLib *self, TAWSWindow in_aws_wnd, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane);
SLIM_API TBrowserWindow *TBrowserLib_NewBrowserWindowWithInherit(TBrowserLib *self, TAWSWindow in_aws_wnd, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_window);
SLIM_API void TBrowserLib_DeleteBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw);
SLIM_API TBrowser *TBrowserLib_Browser(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_SetCallBacks(TBrowserLib *self, TBrowserLibCallBacks *in_callback);
SLIM_API slim_bool TBrowserLib_HookBrowserCommand(TBrowserLib *self,slim_int in_type, TBrowserLib_HookBrCmdProc in_proc, slim_opaque in_context);
SLIM_API void TBrowserLib_SetSubstituteUnicodeProc(TBrowserLib *self,CDATAFormatter_SubstituteUnicodeProc proc);
SLIM_API slim_int TBrowserLib_MakeAbsoluteURLSS(TBrowserLib *self, slim_char *in_base, slim_int in_base_len, slim_char *in_url, slim_int in_url_len, void *out_buf, slim_int in_buf_len);
SLIM_API slim_int TBrowserLib_SetProperty(TBrowserLib *self, slim_int in_property, slim_opaque in_set);
SLIM_API slim_int TBrowserLib_WindowSetProperty(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_property, slim_opaque in_set);
SLIM_API void TBrowserLib_SetUserData(TBrowserLib *self, slim_opaque in_userdata);
SLIM_API void TBrowserLib_SetGetPaneRectProc(TBrowserLib* self,TBrowserLib_GetPaneRectProc in_proc);
SLIM_API void TBrowserLib_SetUIGuidanceProc(TBrowserLib* self, TBrowserLib_NotifyUIGuidanceProc in_proc);
SLIM_API slim_int TBrowserLib_WindowUIGuidance(TBrowserLib* self, TBrowserWindow* in_window, slim_int* out_guidance);
SLIM_API void TBrowserLib_SetNotifyFocusMoveProc(TBrowserLib* self, TBrowserLib_NotifyFocusMoveProc in_proc);
SLIM_API void TBrowserLib_SetWakeUpCallBackProc(TBrowserLib* self, TBrowserLib_WakeUpCallBackProc in_proc);
SLIM_API void TBrowserLib_SetNotifyStateChangeProc(TBrowserLib* self,TBrowserLib_NotifyStateChangeProc in_proc);
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
SLIM_API void TBrowserLib_SetUIEventHandler(TBrowserLib *self, TUIEventHandler *in_handler);
#endif
SLIM_API void TBrowserLib_SetPageSaveListCallBacks(TBrowserLib *self,TBrowserLib_PageSaveFeedProc in_feedproc,TBrowserLib_PageSaveFeedEndProc in_feedendproc);
#ifdef BROWSERLIB_CONFIG_USE_JAD
SLIM_API TJAMAttrsInfo *TBrowserLib_JAMAttrsInfo(TBrowserLib *self);
SLIM_API void TBrowserLib_SetNotifyJAMAttrsInfoProc(TBrowserLib *self, TBrowserLib_NotifyJAMAttrsInfoProc in_proc);
#endif

/*-----Browser Operation-----*/
SLIM_API slim_int TBrowserLib_Progress(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_BackGroundProgress(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_Suspend(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_Resume(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_WindowSetLocation(TBrowserLib *self, slim_char *in_url, TBrowserWindow *in_window, slim_int in_method, slim_int in_flag, slim_int in_encoding, slim_byte *in_data, slim_int in_data_len, slim_int in_prefered_content_type);
SLIM_API slim_int TBrowserLib_WindowReload(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_flag);
SLIM_API slim_int TBrowserLib_PaneReload(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_flag);
SLIM_API slim_bool TBrowserLib_WindowRetryRequest(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_PaneRetryRequest(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API slim_int TBrowserLib_WindowSetLocationPageMemoURL(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_PaneSetLocationPageMemoURL(TBrowserLib *self, TBrowserPane *in_pane);
SLIM_API slim_int TBrowserLib_WindowAbort(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_CloseAllKeepAlive(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_IsKeepAlive(TBrowserLib *self);
SLIM_API void TBrowserLib_ClearCache(TBrowserLib *self);
SLIM_API void TBrowserLib_ClearSSLSessionCache(TBrowserLib *self);
SLIM_API void TBrowserLib_ClearAuthCache(TBrowserLib *self);
SLIM_API void TBrowserLib_ClearVisitList(TBrowserLib *self);
SLIM_API void TBrowserLib_ClearDNSCache(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_WindowSetPageCharset(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_charset, slim_int in_langset);
SLIM_API slim_int TBrowserLib_WindowControlAnimation(TBrowserLib *self, TBrowserWindow* in_window, slim_int in_op);
SLIM_API slim_bool TBrowserLib_PaneHandleKeyEvent(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_key, slim_int in_char,slim_int in_modifier,slim_int in_event);
SLIM_API void TBrowserLib_PaneUpdateUIGuidance(TBrowserLib *self, TBrowserPane *in_pane);
SLIM_API slim_int TBrowserLib_WindowHistoryBackForw(TBrowserLib *self, TBrowserWindow* in_window, slim_int in_n);
SLIM_API TBrowserPane* TBrowserLib_WindowActiveBrowserPane(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_opaque TBrowserLib_UserData(TBrowserLib *self);
SLIM_API void TBrowserLib_WindowClearHistory(TBrowserLib *self,TBrowserWindow *in_window, slim_bool in_back, slim_bool in_forw);
SLIM_API void TBrowserLib_ClearCookie(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_WindowClear(TBrowserLib *,TBrowserWindow *);
SLIM_API void TBrowserLib_WindowSetZoom(TBrowserLib *self, TBrowserWindow *in_window,slim_int in_zoom, slim_bool in_renovate);
SLIM_API void TBrowserLib_WindowSetFontZoom(TBrowserLib *self, TBrowserWindow *in_window,slim_int in_zoom, slim_bool in_renovate);
SLIM_API void TBrowserLib_WindowSetImageZoom(TBrowserLib *self, TBrowserWindow *in_window,slim_int in_zoom, slim_bool in_renovate);
SLIM_API slim_int TBrowserLib_WindowZoom(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_WindowFontZoom(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_WindowImageZoom(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_WindowSelectFrame(TBrowserLib *self, TBrowserWindow *in_window,TBrowserPane *in_pane);
SLIM_API slim_bool TBrowserLib_WindowDeselectFrame(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_WindowIsFrame(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API TBrowserPane* TBrowserLib_WindowSelectedFrame(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API TBrowserPane* TBrowserLib_WindowSearchFrame(TBrowserLib *self, TBrowserWindow *in_window,TBrowserPane *in_pane,slim_int in_n);
SLIM_API TBrowserPane* TBrowserLib_WindowSearchFrameWithIFrame(TBrowserLib *self, TBrowserWindow *in_window,TBrowserPane *in_pane,slim_int in_n, slim_int in_ignore_iframe);
SLIM_API slim_bool TBrowserLib_WindowMoveFrame(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n);
SLIM_API slim_bool TBrowserLib_WindowHistoryCanBackForw(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n,TURLString *out_url, TString *out_title, slim_int *out_charset);
SLIM_API void TBrowserLib_WindowRenovate(TBrowserLib *self,TBrowserWindow *in_window,slim_int in_reason);
SLIM_API void TBrowserLib_WindowReformat(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_WindowSearchText(TBrowserLib *self, TBrowserWindow *in_window,slim_char *in_s, slim_int in_len, slim_int in_charset,slim_int in_flag);
SLIM_API slim_bool TBrowserLib_WindowIsInlineFrame(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_WindowExitInlineFrame(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API TMIMEInfoClass* TBrowserLib_MIMEInfoClass(TBrowserLib* );
SLIM_API slim_bool TBrowserLib_SaveCookieEntries(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_LoadCookieEntries(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_LoadVisitList(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_SaveVisitList(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_LoadAuth(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_SaveAuth(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_CheckWAPInputFormat(TBrowserLib *self, slim_char *in_value, slim_char *in_format, slim_int in_charset);
#ifdef SLIM_CONFIG_USE_NSPLUGIN
SLIM_API slim_bool TBrowserLib_RegisterNSPluginClass(TBrowserLib *self, TNSPlugin_Class *in_class);
#endif
SLIM_API slim_bool TBrowserLib_RegisterHelperDownloadType(TBrowserLib *self, slim_int in_mimetype);
SLIM_API slim_int TBrowserLib_CheckMemoryError(TBrowserLib *self);
SLIM_API TBrowserWindow *TBrowserLib_PaneNewWindow(TBrowserLib *self, TBrowserLibRequestOpenWindow *in_request, TBrowserPane **out_pane);
SLIM_API slim_int TBrowserLib_WindowSavedPageType(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_PaneSavedPageType(TBrowserLib *self, TBrowserPane *in_pane);
SLIM_API void TBrowserLib_WindowAbortScript(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_PaneScrollTo(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y);
SLIM_API slim_bool TBrowserLib_PaneScrollBy(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy);
SLIM_API void TBrowserLib_WindowChangeBrowsingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode, slim_bool in_renovate);
SLIM_API slim_int TBrowserLib_WindowSetPointerMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API slim_int TBrowserLib_WindowPointerMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_mode);
SLIM_API slim_int TBrowserLib_WindowSetRenderingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API slim_int TBrowserLib_WindowRenderingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_mode);
SLIM_API slim_int TBrowserLib_EnableSmartFocusHandler(TBrowserLib* self, slim_bool in_enable);
SLIM_API slim_bool TBrowserLib_IsSmartFocusHandlerEnabled(TBrowserLib* self);
SLIM_API slim_int TBrowserLib_WindowEmitKeyEvent(TBrowserLib *self, TBrowserWindow *in_window, TUIEventHandler *in_handler, TBrowserLibKeyEvent *in_event);
SLIM_API slim_int TBrowserLib_WindowEmitMouseEvent(TBrowserLib *self, TBrowserWindow *in_window, TUIEventHandler *in_handler, TBrowserLibMouseEvent *in_event);
SLIM_API slim_int TBrowserLib_WindowFocusedAnchorURL(TBrowserLib *self, TBrowserWindow *in_window, slim_char *out_buf, slim_int *inout_buf_len);
SLIM_API slim_int TBrowserLib_WindowFocusedImageInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibImageInfo *out_info);
SLIM_API slim_int TBrowserLib_WindowStartFocusedImageSave(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibImageInfo *out_info);
SLIM_API slim_int TBrowserLib_WindowFocusedImageSave(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_offset, slim_int *inout_len, slim_byte *out_buf);
SLIM_API void TBrowserLib_WindowEndFocusedImageSave(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_SetWMLLooseMode(TBrowserLib *self);

SLIM_API void TBrowserLib_ClearL0Cache(TBrowserLib *self);

/*-----PageMemo and ImageSave-----*/
SLIM_API slim_int TBrowserLib_WindowPageSave(TBrowserLib *self, TBrowserWindow *in_window, slim_int *inout_len, slim_char *out_buf, slim_int in_flag);
SLIM_API slim_int TBrowserLib_WindowPageLoad(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_len, slim_char *in_buf);
SLIM_API slim_int TBrowserLib_WindowPageLoadByID(TBrowserLib *self, TBrowserWindow *in_window, slim_opaque in_id);
SLIM_API slim_int TBrowserLib_PanePageSave(TBrowserLib *self, TBrowserPane *in_pane, slim_int *inout_len, slim_char *out_buf, slim_int in_flag);
SLIM_API slim_int TBrowserLib_WindowImageSave(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_offset, slim_int *inout_len, slim_byte *out_buf);
SLIM_API slim_int TBrowserLib_WindowSetImageSaveMode(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_op);
SLIM_API slim_bool TBrowserLib_WindowIsImageSaveMode(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API slim_int TBrowserLib_WindowBGImageSave(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_offset, slim_int *inout_len, slim_byte *out_buf);
SLIM_API slim_bool TBrowserLib_PaneIsFrameSrcChanged(TBrowserLib *self, TBrowserPane *in_pane,slim_bool in_search_child_pane);
SLIM_API slim_bool TBrowserLib_WindowIsFrameSrcChanged(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API void TBrowserLib_WindowHistoryClearBySavedPageDataID(TBrowserLib *self, TBrowserWindow *in_window, slim_opaque in_id);
SLIM_API slim_opaque TBrowserLib_WindowSavedPageID(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_PaneSelectableImages(TBrowserLib *self, TBrowserPane *in_pane);
SLIM_API slim_int TBrowserLib_WindowSelectableImages(TBrowserLib* self,TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_WindowPageLoadMHT(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_len, slim_char *in_buf);

/*-----Content Info-----*/
SLIM_API slim_int TBrowserLib_WindowCountImages(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_content_type, slim_bool in_displayed_only, slim_bool in_animation_only);
SLIM_API slim_int TBrowserLib_PaneImageInfo(TBrowserLib *self, TBrowserPane *in_pane, TBrowserLibImageInfo *out_info);
SLIM_API slim_int TBrowserLib_PaneBGImageInfo(TBrowserLib *self, TBrowserPane *in_pane, TBrowserLibImageInfo *out_info);
SLIM_API void TBrowserLib_TidyImageInfo(TBrowserLib *self, TBrowserLibImageInfo *in_info);
SLIM_API slim_int TBrowserLib_WindowPageInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TBrowserLibPageInfo *out_info);
SLIM_API void TBrowserLib_TidyPageInfo(TBrowserLib *self, TBrowserLibPageInfo *in_info);
SLIM_API TCertList TBrowserLib_PaneCertList(TBrowserLib *self, TBrowserPane *in_pane);
SLIM_API slim_bool TBrowserLib_MakeHTTPAuthInfo(TBrowserLib *self, slim_char *in_url, slim_char *in_realm, TString *out_user, TString *out_passwd, TString *out_realm);
SLIM_API slim_int TBrowserLib_WindowTotalContentSize(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_HeaderValue(TBrowserLib *self, TString in_headers, slim_char *in_name, slim_int in_format, slim_char *in_paramname, void *out_value);
SLIM_API slim_int TBrowserLib_WindowGetStateChangeInfo(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_type);
SLIM_API slim_int TBrowserLib_WindowGetUIGuidanceInfo(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API TString TBrowserLib_PaneContentText(TBrowserLib *self, TBrowserPane *in_pane, slim_char *in_ln,slim_int in_flg);
SLIM_API void TBrowserLib_WindowProgressInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserProgressInfo *out_info);
SLIM_API void TBrowserLib_WindowOptimizedProgressInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibWindowProgressInfo *out_info);
SLIM_API void TBrowserLib_TidyWindowOptimizedProgressInfo(TBrowserLib *self, TBrowserLibWindowProgressInfo *in_info);
SLIM_API slim_bool TBrowserLib_WindowIsRootDocSecure(TBrowserLib *self,TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_PaneIsDocSecure(TBrowserLib* self, TBrowserPane* in_pane);
SLIM_API slim_bool TBrowserLib_WindowFocusedAnchorObjectElementInfo(TBrowserLib *self, TBrowserWindow *in_window,slim_char* in_attname,slim_int in_attlen,TString* out_value);
SLIM_API slim_pix TBrowserLib_WindowFindNextValidImagePix(TBrowserLib *self,TBrowserWindow *in_window,TFocusMoveInfo *in_cur_info, slim_int in_dir,TFocusMoveInfo *out_next_info);
SLIM_API slim_int TBrowserLib_UsingL2CacheEntries(TBrowserLib* self);
SLIM_API TString TBrowserLib_UsingL2CacheFileName(TBrowserLib* self,slim_int in_entry);
SLIM_API slim_int TBrowserLib_PaneCountInclusion(TBrowserLib* self,TBrowserPane* in_pane,slim_int in_inclusiontype,slim_int in_mimetype,slim_int in_counttype);
SLIM_API slim_int TBrowserLib_WindowCountInclusion(TBrowserLib* self,TBrowserWindow* in_window,slim_int in_inclusiontype,slim_int in_mimetype,slim_int in_counttype);
SLIM_API slim_int TBrowserLib_WindowFocusedElementAttributeNum(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_num);
SLIM_API slim_int TBrowserLib_WindowFocusedElementAttribute(TBrowserLib *self,TBrowserWindow *in_window,slim_int in_nth,TBrowserLibElementAttribute *out_attr);
SLIM_API slim_int TBrowserLib_WindowResolveAttrCharRefs(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibElementAttribute *in_attr, TBrowserLibElementAttribute *out_attr);
SLIM_API void TBrowserLib_TidyElementAttribute(TBrowserLib *self, TBrowserLibElementAttribute *in_attr);
SLIM_API slim_int TBrowserLib_WindowFocusedElementName(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibElementName *out_elementname);
SLIM_API void TBrowserLib_TidyElementName(TBrowserLib *self, TBrowserLibElementName *in_elementname);
SLIM_API slim_bool TBrowserLib_WindowHasFocusedTaeget(TBrowserLib *self,TBrowserWindow *in_window);
#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
SLIM_API slim_int TBrowserLib_PaneBGSoundNum(TBrowserLib* self,TBrowserPane* in_pane);
SLIM_API slim_int TBrowserLib_WindowBGSoundNum(TBrowserLib* self,TBrowserWindow* in_window);
SLIM_API slim_bool TBrowserLib_PaneBGSoundInfo(TBrowserLib* self,TBrowserPane* in_pane,slim_int in_nth,TBrowserLibBGSoundInfo *outinfo);
SLIM_API slim_bool TBrowserLib_WindowBGSoundInfo(TBrowserLib* self,TBrowserWindow* in_window,slim_int in_nth,TBrowserLibBGSoundInfo *outinfo);
SLIM_API void TBrowserLib_TidyBGSoundInfo(TBrowserLib* self,TBrowserLibBGSoundInfo *in_info);
#endif
SLIM_API slim_int TBrowserLib_WindowSelectedText(TBrowserLib *self, TBrowserWindow *in_window, slim_char *in_ln, TBrowserLibWindowSelectedText *out_text);
SLIM_API void TBrowserLib_TidySelectedText(TBrowserLib *self, TBrowserLibWindowSelectedText *in_text);
SLIM_API slim_bool TBrowserLib_PaneViewRect(TBrowserLib *self, TBrowserPane *in_pane, TRect *out_rect);
SLIM_API slim_bool TBrowserLib_PaneDocumentRect(TBrowserLib *self, TBrowserPane *in_pane, TRect *out_rect);
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
SLIM_API slim_int TBrowserLib_CreatePageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_width, slim_int in_height, slim_bool in_whole_image);
SLIM_API slim_int TBrowserLib_PageThumbnailProgress(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowserLib_GetPageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, TWWWPixelMap **out_pixmap);
SLIM_API void TBrowserLib_TidyPageThumbnail(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API void TBrowserLib_TidyThumbnail(TBrowserLib *self, TBrowserLibThumbnail *in_thumbnail);
SLIM_API slim_int TBrowserLib_EnableVisitedPageThumbnail(TBrowserLib *self, slim_char *in_dirname, slim_int in_block_size, slim_int in_capacity);
SLIM_API void TBrowserLib_DisableVisitedPageThumbnail(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_GetVisitedPageThumbnail(TBrowserLib *self, slim_char *in_url, slim_bool in_decode, TBrowserLibThumbnail *out_thumbnail);
#endif
SLIM_API void TBrowserLib_EnableHTTPByteRangeRequest(TBrowserLib* self, slim_bool in_enable);
SLIM_API slim_bool TBrowserLib_HTTPByteRangeRequest(TBrowserLib* self);
SLIM_API slim_bool TBrowserLib_IsPageLayOutStarted(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_WindowIsPageLayOutStarted(TBrowserLib *self, TBrowserWindow* in_window);
SLIM_API slim_int TBrowserLib_OverwriteRedirectURL(TBrowserLib* self, slim_char *in_url);
SLIM_API void TBrowserLib_SetTextControlCallBacks(TBrowserLib *self, TBrowserLibTextControlCallBacks *in_callback, slim_opaque in_arg);
SLIM_API void TBrowserLib_InitTextControlProcs(TBrowserLib *self);

/*-----Download-----*/

SLIM_API slim_bool TBrowserLib_DownloadParamInfo(TBrowserLib *self, slim_int in_id ,TBrowserLibDownloadParamInfo *in_info);
SLIM_API void TBrowserLib_TidyDownloadParamInfo(TBrowserLib *self, TBrowserLibDownloadParamInfo *out_info);
SLIM_API slim_bool TBrowserLib_SuspendHelper(TBrowserLib *self, slim_bool in_suspend, slim_int in_id);
SLIM_API slim_int TBrowserLib_AbortHelper(TBrowserLib *self, slim_int in_id);

/*-----Reply-----*/
SLIM_API slim_int TBrowserLib_ReplyNotifyError(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_ReplyNotifyContentError(TBrowserLib *self);
#ifdef SLIM_CONFIG_USE_WML
SLIM_API slim_int TBrowserLib_ReplyNotifyWMLError(TBrowserLib *self);
#endif
SLIM_API slim_int TBrowserLib_ReplyNotifyInputFormatError(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_ReplyNotifyXMLSAXError(TBrowserLib *self);

SLIM_API slim_int TBrowserLib_ReplyRequestConnection(TBrowserLib *self, slim_bool in_doreq);
SLIM_API slim_int TBrowserLib_ReplyRequestExScheme(TBrowserLib *self,slim_bool in_reply);
SLIM_API slim_int TBrowserLib_ReplyRequestAuth(TBrowserLib *self, slim_bool in_confirmed, slim_char *in_user, slim_char *in_passwd, slim_bool in_keep_username, slim_bool in_keep_password);
SLIM_API slim_int TBrowserLib_ReplyRequestRedirectConfirm(TBrowserLib *self, slim_bool in_confirmed, slim_int in_method);
SLIM_API slim_int TBrowserLib_ReplyRequestCookieConfirm(TBrowserLib *self, slim_bool in_confirmed);
SLIM_API slim_int TBrowserLib_ReplyRequestHistoryBackForwConfirm(TBrowserLib *self, TBrowserWindow* in_window , slim_bool in_confirmed);
SLIM_API slim_int TBrowserLib_ReplyRequestServerCertConfirm(TBrowserLib *self, slim_bool in_confirmed, slim_int in_verifyresult);
SLIM_API slim_int TBrowserLib_ReplyRequestClientCertSelect(TBrowserLib *self, slim_int in_index);
SLIM_API slim_int TBrowserLib_ReplyRequestStartScript(TBrowserLib *self, slim_bool in_start);
SLIM_API slim_int TBrowserLib_ReplyHelper(TBrowserLib *self, slim_int in_id);
SLIM_API slim_int TBrowserLib_ReplyHelperData(TBrowserLib *self, slim_int in_id, slim_int in_rcv);
SLIM_API slim_int TBrowserLib_ReplyHelperDone(TBrowserLib *self, slim_int in_id);
SLIM_API slim_int TBrowserLib_ReplyRequestJSAlert(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_ReplyRequestJSConfirm(TBrowserLib *self, slim_bool in_confirmed);
SLIM_API slim_int TBrowserLib_ReplyRequestJSPrompt(TBrowserLib *self, slim_bool in_confirmed, slim_char *in_value);
#ifdef SLIM_CONFIG_DOM
SLIM_API slim_int TBrowserLib_ReplyRequestJSTimeout(TBrowserLib *self, slim_int in_action);
#endif
SLIM_API slim_int TBrowserLib_ReplyRequestOpenWindow(TBrowserLib *self, TBrowserPane *in_targetpane, slim_bool in_dorequestcontent);
SLIM_API slim_int TBrowserLib_ReplyRequestCloseWindow(TBrowserLib *self, slim_bool in_close);
SLIM_API slim_int TBrowserLib_ReplyRequestDeleteWindow(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_ReplyRequestPost(TBrowserLib *self, slim_bool in_post);
#ifdef BROWSERLIB_CONFIG_USE_DRM
SLIM_API slim_int TBrowserLib_ReplyRequestGetMediaObject(TBrowserLib *self , TBrowserLibMediaObject *in_object, slim_byte *in_content, slim_int in_contentlength, slim_int in_contenttype, slim_int in_drmtype);
SLIM_API slim_int TBrowserLib_ReplyRequestGetMediaObjectDetermine(TBrowserLib *self , TBrowserLibMediaObject *in_object, slim_int in_actiontype, slim_int in_contenttype,slim_byte *in_content, slim_int in_contentlength, slim_int in_drmtype);
#endif
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
SLIM_API slim_int TBrowserLib_ReplyRequestWMLSAlert(TBrowserLib *self);
SLIM_API slim_int TBrowserLib_ReplyRequestWMLSConfirm(TBrowserLib *self, slim_bool in_confirmed);
SLIM_API slim_int TBrowserLib_ReplyRequestWMLSPrompt(TBrowserLib *self, slim_bool in_confirmed, slim_char *in_value); 
#endif
SLIM_API slim_int TBrowserLib_ReplyNotifyPaneState(TBrowserLib *self); 
SLIM_API slim_int TBrowserLib_ReplyNotifyWindowState(TBrowserLib *self); 
SLIM_API slim_int TBrowserLib_ReplyNotifyFrameSetState(TBrowserLib *self); 
SLIM_API slim_int TBrowserLib_ReplyRequestSendHTTPRequest(TBrowserLib *self, slim_bool in_doreq);
SLIM_API slim_int TBrowserLib_ReplyNotifyContentState(TBrowserLib *self); 
SLIM_API slim_int TBrowserLib_ReplyNotifyStreamState(TBrowserLib *self); 
SLIM_API slim_int TBrowserLib_ReplyNotifyChangeBrowsingMode(TBrowserLib *self);
#ifdef BROWSERLIB_CONFIG_USE_JAD
SLIM_API void TBrowserLib_ReplyNotifyJAMAttrsInfo(TBrowserLib *self);
#endif

/*Interchangeability*/
#define TBrowserLib_WindowImageInfo(self, in_window, in_pane, out_info) \
		TBrowserLib_PaneImageInfo(self, in_pane, out_info)

#define TBrowserLib_SetLocation(self, in_url,in_window, in_method, in_flag, in_encoding, in_data, in_data_len, in_prefered_content_type) \
		TBrowserLib_WindowSetLocation(self, in_url,in_window, in_method, in_flag, in_encoding, in_data, in_data_len, in_prefered_content_type)
#define TBrowserLib_Reload(self, in_window, in_force) \
		TBrowserLib_WindowReload(self, in_window, in_force)
#define TBrowserLib_Abort(self, in_window) \
		TBrowserLib_WindowAbort(self, in_window)
#define TBrowserLib_ClearHistory(self,in_window, in_back, in_forw) \
		TBrowserLib_WindowClearHistory(self,in_window, in_back, in_forw)
#define TBrowserLib_SetPageCharset(self, in_pane, in_charset, in_langset) \
		TBrowserLib_WindowSetPageCharset(self, ((TBrowserPane*)in_pane)->fBrowserWindow, in_charset, in_langset)
#define TBrowserLib_ControlAnimation(self, in_window, in_op) \
		TBrowserLib_WindowControlAnimation(self, in_window, in_op)
#define TBrowserLib_HandleKeyEvent(self, in_pane, in_key, in_char, in_modifier, in_event) \
		TBrowserLib_PaneHandleKeyEvent(self, in_pane, in_key, in_char, in_modifier, in_event)
#define	TBrowserLib_UpdateUIGuidance(self, in_pane) \
		TBrowserLib_PaneUpdateUIGuidance(self, in_pane)
#define TBrowserLib_HistoryBackForw(self, in_window, in_n) \
		TBrowserLib_WindowHistoryBackForw(self, in_window, in_n)
#define TBrowserLib_HistoryCanBackForw(self, in_window, in_n,out_url, out_title, out_charset) \
		TBrowserLib_WindowHistoryCanBackForw(self, in_window, in_n,out_url, out_title, out_charset)
#define TBrowserLib_ActiveBrowserPane(self, in_window) \
		TBrowserLib_WindowActiveBrowserPane(self, in_window)
#define TBrowserLib_SetWindowZoom(self, in_window,in_zoom, in_renovate) \
		TBrowserLib_WindowSetZoom(self, in_window,in_zoom, in_renovate)
#define TBrowserLib_SetFontZoom(self, in_window,in_zoom, in_renovate) \
		TBrowserLib_WindowSetFontZoom(self, in_window,in_zoom, in_renovate)
#define TBrowserLib_SetImageZoom(self, in_window,in_zoom, in_renovate) \
		TBrowserLib_WindowSetImageZoom(self, in_window,in_zoom, in_renovate)
#define TBrowserLib_FontZoom(self, in_window) \
		TBrowserLib_WindowFontZoom(self, in_window)
#define TBrowserLib_ImageZoom(self, in_window) \
		TBrowserLib_WindowImageZoom(self, in_window)
#define TBrowserLib_SelectFrame(self, in_window,in_pane) \
		TBrowserLib_WindowSelectFrame(self, in_window,in_pane)
#define TBrowserLib_DeselectFrame(self, in_window) \
		TBrowserLib_WindowDeselectFrame(self, in_window)
#define TBrowserLib_IsFrame(self, in_window) \
		TBrowserLib_WindowIsFrame(self, in_window)
#define TBrowserLib_SelectedFrame(self, in_window) \
		TBrowserLib_WindowSelectedFrame(self, in_window)
#define TBrowserLib_SearchFrame(self, in_window,in_pane,in_n) \
		TBrowserLib_WindowSearchFrame(self, in_window,in_pane,in_n)
#define TBrowserLib_MoveFrame(self, in_window, in_n) \
		TBrowserLib_WindowMoveFrame(self, in_window, in_n)
#define TBrowserLib_IsInlineFrame(self, in_window) \
		TBrowserLib_WindowIsInlineFrame(self, in_window)
#define TBrowserLib_ExitInlineFrame(self, in_window) \
		TBrowserLib_WindowExitInlineFrame(self, in_window)
#define TBrowserLib_SearchText(self, in_window,in_s, in_len, in_charset,in_flag) \
		TBrowserLib_WindowSearchText(self, in_window,in_s, in_len, in_charset,in_flag)
#define TBrowserLib_PageSave(self, in_window, inout_len, out_buf, in_flag) \
		TBrowserLib_WindowPageSave(self, in_window, inout_len, out_buf, in_flag)
#define TBrowserLib_PageLoad(self, in_window, in_len, in_buf) \
		TBrowserLib_WindowPageLoad(self, in_window, in_len, in_buf)
#define TBrowserLib_ImageSave(self, in_window, in_pane, in_offset, inout_len, out_buf) \
		TBrowserLib_WindowImageSave(self, in_window, in_pane, in_offset, inout_len, out_buf)
#define TBrowserLib_SetImageSaveMode(self, in_window, in_pane, in_op) \
		TBrowserLib_WindowSetImageSaveMode(self, in_window, in_pane, in_op)
#define TBrowserLib_IsImageSaveMode(self, in_window, in_pane) \
		TBrowserLib_WindowIsImageSaveMode(self, in_window, in_pane)
#define TBrowserLib_BGImageSave(self, in_window, in_pane, in_offset, inout_len, out_buf) \
		TBrowserLib_WindowBGImageSave(self, in_window, in_pane, in_offset, inout_len, out_buf)
#define TBrowserLib_CountImages(self, in_window, in_pane, in_content_type, in_displayed_only, in_animation_only) \
		TBrowserLib_WindowCountImages(self, in_window, in_pane, in_content_type, in_displayed_only, in_animation_only)
#define TBrowserLib_ImageInfo(self, in_window, in_pane, out_info) \
		TBrowserLib_WindowImageInfo(self, in_window, in_pane, out_info)
#define TBrowserLib_PageInfo(self, in_window, in_pane, out_info) \
		TBrowserLib_WindowPageInfo(self, in_window, in_pane, out_info)
#define TBrowserLib_PageCertList(self, in_window, in_pane) \
		TBrowserLib_PaneCertList(self, in_pane)
#define TBrowserLib_TotalContentSize(self, in_window) \
		TBrowserLib_WindowTotalContentSize(self, in_window)
#define TBrowserLib_GetStateChangeInfo(self, in_window, in_type) \
		TBrowserLib_WindowGetStateChangeInfo(self, in_window, in_type)
#define TBrowserLib_GetUIGuidanceInfo(self, in_window) \
		TBrowserLib_WindowGetUIGuidanceInfo(self, in_window)
#define TBrowserLib_ContentText(self, in_pane, in_ln,in_flg) \
		TBrowserLib_PaneContentText(self, in_pane, in_ln,in_flg)
#define TBrowserLib_IsRootDocSecure(self,in_window) \
		TBrowserLib_WindowIsRootDocSecure(self,in_window)
#define TBrowserLib_FocusedAnchorObjectElementInfo(self, in_window,in_attname,in_attlen,out_value) \
		TBrowserLib_WindowFocusedAnchorObjectElementInfo(self, in_window,in_attname,in_attlen,out_value);
#define TBrowserLib_FindNextValidImagePix(self,in_window,in_cur_info, in_dir,out_next_info) \
		TBrowserLib_WindowFindNextValidImagePix(self,in_window,in_cur_info, in_dir,out_next_info)
#define TBrowserLib_WindowHasFocusedTarget(self,in_window) \
		TBrowserLib_WindowHasFocusedTaeget(self,in_window)


/* VirtualPointer */

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER

typedef void (*TBrowserLib_PlateVPNotifyPointerStatesProc)(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int in_shape, slim_bool in_show);
typedef void (*TBrowserLib_NotifyVPTextSelectedProc)(TBrowserLib *self, TBrowserWindow *in_window);

enum {
	BROWSERLIB_PLATEVP_MODE_NORMAL,
	BROWSERLIB_PLATEVP_MODE_DRAG,
	BROWSERLIB_PLATEVP_MODES
};

SLIM_API slim_bool TBrowserLib_InitializePlateVP(TBrowserLib *self);
SLIM_API void TBrowserLib_FinalizePlateVP(TBrowserLib *self);

SLIM_API void TBrowserLib_PlateVP_WindowShowVP(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_show);
SLIM_API void TBrowserLib_PlateVP_WindowSetVPOption(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_option);
SLIM_API void TBrowserLib_PlateVP_WindowGetVPStatus(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y, slim_int *out_style);
SLIM_API void TBrowserLib_PlateVP_WindowSetVPMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API void TBrowserLib_PlateVP_SetUseSoftCursor(TBrowserLib *self, slim_bool in_use);
SLIM_API void TBrowserLib_PlateVP_WindowEnableVP(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API slim_bool TBrowserLib_PlateVP_WindowIsEnableVP(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API void TBrowserLib_PlateVP_WindowClearVPState(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API void TBrowserLib_PlateVP_SetNotifyPointerStatesProc(TBrowserLib *self, TBrowserLib_PlateVPNotifyPointerStatesProc in_proc);
SLIM_API void TBrowserLib_PlateVP_SetNotifyVPTextSelectedProc(TBrowserLib *self, TBrowserLib_NotifyVPTextSelectedProc in_proc);
SLIM_API void TBrowserLib_PlateVP_WindowMoveCursorTo(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y);

SLIM_API slim_bool TBrowserLib_PlateVP_WindowFindNearlyTarget(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_pix *out_pix);
SLIM_API slim_bool TBrowserLib_PlateVP_WindowSetFocusToNearlyTarget(TBrowserLib *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowserLib_PlateVP_WindowMoveCursorToNearlyFocusedTarget(TBrowserLib *self, TBrowserWindow *in_window);

void TBrowserLib_PlateVP_PropertySetVPDistance(TBrowserLib *self, slim_int in_set);
void TBrowserLib_PlateVP_PropertySetVPMaxSpeedRatio(TBrowserLib *self, slim_int in_set);
void TBrowserLib_PlateVP_PropertySetVPDisplayLength(TBrowserLib *self, slim_int in_set);
void TBrowserLib_PlateVP_PropertySetVPFocusRange(TBrowserLib *self, slim_int in_set);
void TBrowserLib_PlateVP_PropertySetVPFramesetOperationMode(TBrowserLib *self, slim_int in_set);
void TBrowserLib_PlateVP_PropertySetVPBehaviorVersion(TBrowserLib *self, slim_int in_set);
#endif /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */

/* Memory Crisis Reserve */
#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
SLIM_API slim_bool TBrowserLib_IsRecoveringMemoryCrisis(TBrowserLib* self, TBrowserWindow* in_window);
SLIM_API slim_bool TBrowserLib_RecoverMemoryCrisis(TBrowserLib* self, TBrowserWindow* in_window);
SLIM_API slim_bool TBrowserLib_IsMemoryCrisisRecovered(TBrowserLib *self);
#endif

#ifdef SLIM_CONFIG_USE_WAPSTACK
SLIM_API slim_int TBrowserLib_UseWAPStack(TBrowserLib *self, slim_bool in_use);
#endif

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
SLIM_API TBrowserWindow_SwiftNavi_NotifyScrollProc TBrowserLib_SetSwiftNaviNotifyScrollProc(TBrowserLib *self, TBrowserWindow_SwiftNavi_NotifyScrollProc in_notify_proc);
SLIM_API TBrowserWindow_SwiftNavi_NotifyStartScrollProc TBrowserLib_SetSwiftNaviNotifyStartScrollProc(TBrowserLib *self, TBrowserWindow_SwiftNavi_NotifyStartScrollProc in_start_proc);
SLIM_API TBrowserWindow_SwiftNavi_NotifyEndScrollProc TBrowserLib_SetSwiftNaviNotifyEndScrollProc(TBrowserLib *self, TBrowserWindow_SwiftNavi_NotifyEndScrollProc in_end_proc);
SLIM_API slim_bool TBrowserLib_SwiftNaviAccelerate(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_ax, slim_int in_ay);
SLIM_API void TBrowserLib_SwiftNaviBrake(TBrowserLib *self);
SLIM_API slim_bool TBrowserLib_SwiftNaviIsActive(TBrowserLib *self);
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */

SLIM_API void TBrowserLib_WindowResize(TBrowserLib *self, TBrowserWindow *in_window);

SLIM_END_C_LINKAGE

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif /*__BRWLIB_H__*/
