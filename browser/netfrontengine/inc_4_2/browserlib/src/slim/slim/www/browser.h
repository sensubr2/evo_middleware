/*
	browser.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_BROWSER_H
#define SLIM_WWW_BROWSER_H

SLIM_BEGIN_C_LINKAGE

#include <slim/www/pref0.h>
#ifdef SLIM_CONFIG_LOOM
#include <slim/private/basis/string_utf16.h>
#endif

/*
 * PagePref
 */

/* flag */
#define SLIM_PAGEPREF_FLAG_MAG							0x00000001
#define SLIM_PAGEPREF_FLAG_TEXTMAG						0x00000002
#define SLIM_PAGEPREF_FLAG_FITINTOPANE					0x00000004
#define SLIM_PAGEPREF_FLAG_DISABLE_TABULAR				0x00000008
#define SLIM_PAGEPREF_FLAG_DISABLE_EMBED				0x00000010
#define SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET				0x00000020
#define SLIM_PAGEPREF_FLAG_DISABLE_IFRAME				0x00000040
#define SLIM_PAGEPREF_FLAG_DISABLE_WORDWRAP				0x00000080
#define SLIM_PAGEPREF_FLAG_DISABLE_KINSOKU				0x00000100
#define SLIM_PAGEPREF_FLAG_SEND_COOKIE					0x00000200
#define SLIM_PAGEPREF_FLAG_SEND_REFERER					0x00000400
#define SLIM_PAGEPREF_FLAG_DISABLE_META_HTTP_EQUIV		0x00000800
#define SLIM_PAGEPREF_FLAG_DISABLE_UNCERTAIN_INCLUSION	0x00001000
#define SLIM_PAGEPREF_FLAG_FORCE_XHTML_WITH_NS			0x00002000
#define SLIM_PAGEPREF_FLAG_DISABLE_VIRTUAL_CANVAS		0x00004000

/* depot flag */
#define SLIM_DEPOT_DISABLE_IMAGE_NORMAL		0x00000001
#define SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND	0x00000002
#define SLIM_DEPOT_DISABLE_IMAGE_MARKER		0x00000004
#define SLIM_DEPOT_DISABLE_IMGRECT_ALT		0x00000008
#define SLIM_DEPOT_DISABLE_ANIMATION		0x00000010
#define SLIM_DEPOT_DISABLE_CSS_DEFAULT		0x00000020
#define SLIM_DEPOT_DISABLE_CSS_USER			0x00000040
#define SLIM_DEPOT_DISABLE_CSS_LINK			0x00000080
#define SLIM_DEPOT_DISABLE_CSS_IMPORT		0x00000100
#define SLIM_DEPOT_DISABLE_CSS_STYLETAG		0x00000200
#define SLIM_DEPOT_DISABLE_CSS_STYLEATTR	0x00000400
#define SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE	0x00000800
#define SLIM_DEPOT_DISABLE_SCRIPT_SRC		0x00001000
#define SLIM_DEPOT_DISABLE_BLINK			0x00002000
#define SLIM_DEPOT_DISABLE_MARQUEE			0x00004000
#define SLIM_DEPOT_AUTO_SET_FOCUS			0x00008000
#define SLIM_DEPOT_IGNORE_NOSCRIPT			0x00010000	/* private: depend on SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE */
#define SLIM_DEPOT_QUERY_START_SCRIPT		0x00020000
#define SLIM_DEPOT_ENABLE_USERSCRIPT		0x00040000
#define SLIM_DEPOT_ENABLE_CANVASELEMENT		0x00080000

#ifdef STB_PATCHES_118
#define SLIM_DEPOT_DISABLE_IMGRECT_FRAME                0x00100000
#define SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON         0x00200000
#endif /* STB_PATCHES_118 */

/* ext flag (experimental) */
#define SLIM_PAGEPREF_EXFLG_SLASHINGFLOAT					0x00000001
#define SLIM_PAGEPREF_EXFLG_RESTRICT_HSPACE					0x00000002
#define SLIM_PAGEPREF_EXFLG_RESTRICT_VSPACE					0x00000004
#define SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT				0x00000008
#define SLIM_PAGEPREF_EXFLG_IGNORE_DISPLAY_NONE				0x00000010
#define SLIM_PAGEPREF_EXFLG_REVISE_POSITION					0x00000020
#define SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY				0x00000040
#define SLIM_PAGEPREF_EXFLG_CLIP_CANVAS_WIDTH				0x00000080
#define SLIM_PAGEPREF_EXFLG_RELY_CSS_PREFERRED_MEDIATYPE	0x00000100
#define SLIM_PAGEPREF_EXFLG_PRELIMINARY_STYLE				0x00000200
#define SLIM_PAGEPREF_EXFLG_PSEUDOFRAME						0x00000400
#define SLIM_PAGEPREF_EXFLG_COLLAPSE_ZEROSIZE_FRAME			0x00000800
#define SLIM_PAGEPREF_EXFLG_DELETE_IMAGE_CONTENT			0x00001000
#define SLIM_PAGEPREF_EXFLG_COLUMN_RENDERING				0x00002000
#define SLIM_PAGEPREF_EXFLG_TRANSPARENT_ROOT_PANE			0x00004000

/* image placeholder flag (private) */
#define SLIM_DEPOT_IMGPH_NOICON_FOR_NOALTTEXT		0x00000001
#define SLIM_DEPOT_IMGPH_NOICON_FOR_EMPTYALTTEXT	0x00000002
#define SLIM_DEPOT_IMGPH_NOICON_FOR_VALIDALTTEXT	0x00000004
#define SLIM_DEPOT_IMGPH_NOALTTEXT					0x00000008
#define SLIM_DEPOT_IMGPH_HIDE_LOADFROMNET			0x00000010
#define SLIM_DEPOT_IMGPH_HIDE_LOADFROMLOCAL			0x00000020
#define SLIM_DEPOT_IMGPH_HIDE_NOTFOUND				0x00000040
#define SLIM_DEPOT_IMGPH_HIDE_CORRUPT				0x00000080
#define SLIM_DEPOT_IMGPH_HIDE_NOTDISPLAY			0x00000100
#define SLIM_DEPOT_IMGPH_HIDE_NOALTTEXT				0x00000200

#define SLIM_DEPOT_IMAGE_DISABLES (\
		SLIM_DEPOT_DISABLE_IMAGE_NORMAL		|\
		SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND	|\
		SLIM_DEPOT_DISABLE_IMAGE_MARKER)

#define SLIM_DEPOT_CSS_DISABLES (\
		SLIM_DEPOT_DISABLE_CSS_DEFAULT		|\
		SLIM_DEPOT_DISABLE_CSS_USER			|\
		SLIM_DEPOT_DISABLE_CSS_LINK			|\
		SLIM_DEPOT_DISABLE_CSS_IMPORT		|\
		SLIM_DEPOT_DISABLE_CSS_STYLETAG		|\
		SLIM_DEPOT_DISABLE_CSS_STYLEATTR)

#define SLIM_DEPOT_SCRIPT_DISABLES (\
		SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE	|\
		SLIM_DEPOT_DISABLE_SCRIPT_SRC)

#ifdef STB_PATCHES_118
#define SLIM_DEPOT_TEXT_BROWSING_DISABLES	(	SLIM_DEPOT_DISABLE_IMAGE_NORMAL		| \
												SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND	| \
												SLIM_DEPOT_DISABLE_IMAGE_MARKER		| \
												SLIM_DEPOT_DISABLE_IMGRECT_ALT		| \
												SLIM_DEPOT_DISABLE_IMGRECT_FRAME           |\
		                                        SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON          | \
												SLIM_DEPOT_DISABLE_ANIMATION		| \
												SLIM_DEPOT_DISABLE_CSS_USER			| \
												SLIM_DEPOT_DISABLE_CSS_LINK			| \
												SLIM_DEPOT_DISABLE_CSS_IMPORT		| \
												SLIM_DEPOT_DISABLE_CSS_STYLETAG		| \
												SLIM_DEPOT_DISABLE_CSS_STYLEATTR	| \
												SLIM_DEPOT_SCRIPT_DISABLES			)
#else
#define SLIM_DEPOT_TEXT_BROWSING_DISABLES	(	SLIM_DEPOT_DISABLE_IMAGE_NORMAL		| \
												SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND	| \
												SLIM_DEPOT_DISABLE_IMAGE_MARKER		| \
												SLIM_DEPOT_DISABLE_IMGRECT_ALT		| \
												SLIM_DEPOT_DISABLE_ANIMATION		| \
												SLIM_DEPOT_DISABLE_CSS_USER			| \
												SLIM_DEPOT_DISABLE_CSS_LINK			| \
												SLIM_DEPOT_DISABLE_CSS_IMPORT		| \
												SLIM_DEPOT_DISABLE_CSS_STYLETAG		| \
												SLIM_DEPOT_DISABLE_CSS_STYLEATTR	| \
												SLIM_DEPOT_SCRIPT_DISABLES			)
#endif /* STB_PATCHES_118 */



#define SLIM_DEPOT_SIMPLE_BROWSING_DISABLES	(	SLIM_DEPOT_DISABLE_CSS_USER			| \
												SLIM_DEPOT_DISABLE_CSS_LINK			| \
												SLIM_DEPOT_DISABLE_CSS_IMPORT		| \
												SLIM_DEPOT_DISABLE_CSS_STYLETAG		| \
												SLIM_DEPOT_DISABLE_CSS_STYLEATTR	| \
												SLIM_DEPOT_SCRIPT_DISABLES			)

struct TPagePref_ {
	slim_int fFlag;
	slim_int fDepotFlag;
	slim_fixed_point fMag;
	slim_fixed_point fTextMag;
	slim_fixed_point fImageMag;
	slim_int fMediaTypes;
	slim_int fMediaGroups;
	slim_int fTableLayout;
	slim_int fBlockHeightPolicy;
	slim_int fLineHeightPolicy;
	slim_int fCSSDPI;
	slim_int fDocTypeMode;
	slim_int fAutoLoadImageBound;
	slim_int fDeleteImageBound;
	slim_int fWaitDecodeImage;
	slim_int fQueryReqInclMask;
	slim_int fAltLinkMedia;

	/* experimental */
	slim_int fExtFlag;
	slim_int fCSSPreferredMediaType;
	slim_int fBlockWidthPolicy;
	slim_int fLuminanceThreshold;
	slim_int fPlaceHolderConfig;
	slim_int fPlaceHolderIconMargin;
	slim_int fPlaceHolderDrawMinSize;
	slim_int fMinFontSize;
	slim_int fMaxFontSize;
	slim_int fFrameWidthPolicy;
	slim_int fFrameHeightPolicy;
	slim_int fIFrameWidthPolicy;
	slim_int fIFrameHeightPolicy;
	slim_int fCanvasMarginWidth;
	slim_int fCanvasMarginHeight;
};
typedef struct TPagePref_ TPagePref;

/*
 * BRLocalParam
 */

enum {
	SLIM_BRLCPRM_UNKNOWN = 0,
	SLIM_BRLCPRM_BROWSER_start = 1,
	SLIM_BRLCPRM_WINDOW_start = 10000,
	SLIM_BRLCPRM_PANE_start = 20000,
	SLIM_BRLCPRM_DOMBIND_start = 30000,
	SLIM_BRLCPRM_USER_start = 40000
};

#ifdef SLIM_CONFIG_USE_WIDGET
enum {
	SLIM_BRLCPRM_WIDGETWINDOW = SLIM_BRLCPRM_WINDOW_start + 3823
};
#endif /*SLIM_CONFIG_USE_WIDGET*/

typedef struct TBRLocalParam_ TBRLocalParam;
typedef void (*BRLocalParam_TidyProc)(TBRLocalParam *iself);
struct TBRLocalParam_ {
	slim_int fID;
	BRLocalParam_TidyProc fTidy;
};

/* PaneLocalParam */
typedef struct TPaneLocalParam_ TPaneLocalParam;
typedef slim_bool (*PaneLocalParam_DuplicateProc)(TPaneLocalParam *self, TPaneLocalParam *out_dest);
struct TPaneLocalParam_ {
	TBRLocalParam fBase;
	slim_short fFlag;
	slim_short fObjectSize;
	PaneLocalParam_DuplicateProc fDuplicate;
};

/* DOMBindLocalParam */
struct TDOMBindLocalParam_Dialog_ {
	TBRLocalParam fBase;
	slim_int fType;
	slim_int fFlag;
	slim_opaque fThread;
	slim_opaque fUserData;
};
typedef struct TDOMBindLocalParam_Dialog_ TDOMBindLocalParam_Dialog;

struct TPaneLocalParam_JavaScriptScheme_ {
	TPaneLocalParam fBase;
	TURLString fURL;
	TInvokerInfo fInvokerInfo;
	slim_int fRequestFlag;
};
typedef struct TPaneLocalParam_JavaScriptScheme_ TPaneLocalParam_JavaScriptScheme;

/*
 * BrowserPane
 */

union TPageMakerStore_ {
	TPageMaker uPageMaker;
	THTMLPageMaker uHTMLPageMaker;
#ifdef SLIM_CONFIG_USE_FEED
	TMetaPageMaker uMetaPageMaker;
#endif
#ifdef SLIM_CONFIG_USE_WML
	TWMLPageMaker uWMLPageMaker;
#endif
#ifdef SLIM_CONFIG_USE_SMIL
	TSMILPageMaker uSMILPageMaker;
#endif
	TViewerContentPageMaker uViewerContentPageMaker;
	TAnonymousPageMaker uAnonymousPageMaker;
};
typedef union TPageMakerStore_ TPageMakerStore;
	/* only used for determining the max size of the union branches */

typedef slim_bool (*BrowserPane_CanOmitVirusCheckProc)(TBrowserPane *self);
typedef void (*BrowserPane_SetPagePrefProc)(TBrowserPane *self);
typedef void (*BrowserPane_SetRequestPagePrefProc)(TBrowserPane *self);
typedef void (*BrowserPane_SetPreferredMediaTypePagePrefProc)(TBrowserPane *self);
typedef void (*BrowserPane_NotifyRePageMakeStateProc)(TBrowserPane *self, slim_int in_state);

struct TBrowserPaneClass_ {
	TBrowser *fBrowser;
	slim_int fMaxPanes;
	void *(*fAltAllocProc)(slim_int in_size);
	void (*fAltFreeProc)(void *self);
	void (*fPaneTidyCallback)(struct TBrowserPane_ *self, slim_int in_method);
	BrowserPane_SetPagePrefProc fSetPagePrefProc;
	BrowserPane_SetRequestPagePrefProc fSetRequestPagePrefProc;
	BrowserPane_SetPreferredMediaTypePagePrefProc fSetPreferredMediaTypePagePrefProc;
	BrowserPane_NotifyRePageMakeStateProc fNotifyRePageMakeStateProc;
	void (*fInitContentRequestProc)(struct TBrowserPane_ *self, TContentRequest *in_req);
	void (*fCloseNextContentProc)(struct TBrowserPane_ *self, slim_int in_case);
	slim_int (*fRequestContentProc)(struct TBrowserPane_ *self, TContentRequest *in_req, TContent *out_cont);
	slim_int (*fRequestFrameProc)(struct TBrowserPane_ *self, TBrowserPane *in_frame_pane, slim_int in_req_flag, TURLString in_url, slim_int in_chset, slim_int in_margin_width, slim_int in_margin_height, slim_int in_scrolling);
	slim_bool (*fTransCoordToParentPaneProc)(struct TBrowserPane_ *self, TRect *inout_r);
	slim_bool (*fCheckSameOriginPolicyProc)(struct TBrowserPane_ *self, TBrowserPane *in_target_pane);
	TContentClass *fContentClass;
	TNetDocChainClass *fNetDocChainClass;
	TPageDepotClass *fPageDepotClass;
	TPageLayoutClass *fPageLayoutClass;
	TPageEditorClass *fPageEditorClass;
	TBrowserPane *fBrowserPaneStore;
	slim_int fInitialStyleGroupFlag;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	/* virus check */
	BrowserPane_CanOmitVirusCheckProc fCanOmitVirusCheck;
#endif
};
typedef struct TBrowserPaneClass_ TBrowserPaneClass;


#define SLIM_PANE_FREE							0x00000001
#define SLIM_PANE_STARTED						0x00000002
#define SLIM_PANE_FRAMESET_ROOT					0x00000004
#define SLIM_PANE_FRAMESET_NEST					0x00000008
#define SLIM_PANE_IFRAMEROOT					0x00000010
#define SLIM_PANE_IFRAME_PARENT					0x00000020
#define SLIM_PANE_NEWFRAME						0x00000040
#define SLIM_PANE_CONTENT_DONE					0x00000080
#define SLIM_PANE_NETDOCCHAIN_DONE				0x00000100
#define SLIM_PANE_PAGEMAKER_DONE				0x00000200
#define SLIM_PANE_UNLOAD_FIRED					0x00000400
#define SLIM_PANE_UNLOAD_DONE					0x00000800
#define SLIM_PANE_WINDOW_OPENED					0x00001000
#define SLIM_PANE_IN_PROGRESS					0x00002000
#define SLIM_PANE_SCRIPT_STOPPED				0x00004000
#define SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL	0x00008000
#define SLIM_PANE_UNLOAD_MARKING				0x00010000

#define SLIM_PANE_ABORT_PAGEMAKE				0x00020000
#define SLIM_PANE_ABORT_DEPOT					0x00040000
#define SLIM_PANE_ABORT_CONTENT					0x00080000
#define SLIM_PANE_HISTORYBACK_RENOVATED			0x00100000
#define SLIM_PANE_HAS_INVALIDATED_RECT			0x00200000

#define SLIM_PANE_CONTENT_BY_RENOVATING			0x00400000
#define SLIM_PANE_WAITING_REUSE					0x00800000
#define SLIM_PANE_WAITING_CHANGE_I18NPARAM		0x01000000
#define SLIM_PANE_PSEUDO_PLACEHOLDER			0x02000000
#define SLIM_PANE_FRAMESETSCHEMA_APPLIED		0x04000000
#define SLIM_PANE_FRAMESCHEMA_APPLIED			0x08000000
#define SLIM_PANE_HAS_OWN_SPLITTER				0x10000000
#define SLIM_PANE_PSEUDO_FRAME					0x20000000
#define SLIM_PANE_DUMMYPANE						0x40000000

#define SLIM_PANE_REPAGEMAKE_BYUSER				0x80000000

#define SLIM_PANE_ABORT_ALL				(SLIM_PANE_ABORT_PAGEMAKE|SLIM_PANE_ABORT_DEPOT|SLIM_PANE_ABORT_CONTENT)


/* style group */
#define SLIM_SGFLAG_LINK_PERSISTENT				0x00000001
#define SLIM_SGFLAG_LINK_PREFERRED_SELECTED		0x00000002
#define SLIM_SGFLAG_LINK_PREFERRED_DESELECTED	0x00000004
#define SLIM_SGFLAG_LINK_PSEUDO_ALTERNATE		0x00000008
#define SLIM_SGFLAG_LINK_ALTERNATE_SELECTED		0x00000010
#define SLIM_SGFLAG_LINK_ALTERNATE_DESELECTED	0x00000020
#define SLIM_SGFLAG_EMBED_PERSISTENT			0x00000040
#define SLIM_SGFLAG_EMBED_PREFERRED_SELECTED	0x00000080
#define SLIM_SGFLAG_EMBED_PREFERRED_DESELECTED	0x00000100

#define SLIM_STYLEGROUP_MODE_NONE				SLIM_FLAG_NONE
#define SLIM_STYLEGROUP_MODE_PERSISTENT			(SLIM_SGFLAG_LINK_PERSISTENT			| \
												 SLIM_SGFLAG_EMBED_PERSISTENT			)
#define SLIM_STYLEGROUP_MODE_PREFERRED			(SLIM_SGFLAG_LINK_PERSISTENT			| \
												 SLIM_SGFLAG_LINK_PREFERRED_SELECTED	| \
												 SLIM_SGFLAG_EMBED_PERSISTENT			| \
												 SLIM_SGFLAG_EMBED_PREFERRED_SELECTED	)
#define SLIM_STYLEGROUP_MODE_ALTERNATE			(SLIM_SGFLAG_LINK_PERSISTENT			| \
												 SLIM_SGFLAG_LINK_PREFERRED_SELECTED	| \
												 SLIM_SGFLAG_LINK_ALTERNATE_SELECTED	| \
												 SLIM_SGFLAG_EMBED_PERSISTENT			| \
												 SLIM_SGFLAG_EMBED_PREFERRED_SELECTED	)

#define SLIM_PANE_AUTORELOAD_RELOADABLE	0x00000001
#define SLIM_PANE_AUTORELOAD_START		0x00000002

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
#define SLIM_PANE_REWIND    					0x00000001
#endif

enum {
	SLIM_PANE_RRSTATE_DORMANT,
	SLIM_PANE_RRSTATE_WAIT_INCLUSIONS,
	SLIM_PANE_RRSTATE_READY_INCLUSIONS,
	SLIM_PANE_RRSTATE_WAIT_BROWSING_MODE,
	SLIM_PANE_RRSTATE_WAIT_RENOVATE
};

enum {
	SLIM_PANE_STATE_DORMANT,
	SLIM_PANE_STATE_WAIT_REPLY,
	SLIM_PANE_STATE_WAIT_CONTENT,
	SLIM_PANE_STATE_WAIT_PAGEMAKE,
	SLIM_PANE_STATES
};

enum {
	SLIM_PANE_MODULE_DEPOT,
	SLIM_PANE_MODULE_NETDOC,
	SLIM_PANE_MODULE_PAGEMAKE,
	SLIM_PANE_MODULE_LAYOUT,
	SLIM_PANE_MODULES
};

enum {
	SLIM_PANE_REPAGEMAKE_STATE_START,
	SLIM_PANE_REPAGEMAKE_STATE_DONE,
	SLIM_PANE_REPAGEMAKE_STATE_ABORTED,
	SLIM_PANE_REPAGEMAKE_STATES /* */
};

struct TPanePrefAdjuster_ {
	BrowserPane_SetPagePrefProc fAdjustPagePrefProc;
	BrowserPane_SetRequestPagePrefProc fAdjustRequestPagePrefProc;
};
typedef struct TPanePrefAdjuster_ TPanePrefAdjuster;

struct TPaneModuleTickCount_
{
	slim_int fStartTime;
	slim_int fElapsedTime[SLIM_PANE_STATES];
};
typedef struct TPaneModuleTickCount_ TPaneModuleTickCount;
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
struct TPaneSessionHistory_ {
	slim_opaque *fAnyData;		/* any data of session history		*/
	TString fPushTitle;			/* title of session history 		*/
	TURLString fPushURL;		/* URL of session history 			*/
	TString fAnyDataSS;			/* string to serialize of any data	*/
	slim_int fAnyDataType;		/* dom type of any data				*/
	slim_int fRefCount;
};
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
struct TBrowserPane_ {
	TBrowserPaneClass *fClass;
	slim_int fPaneFlag;
	TPagePref fPanePref;	/* inherited from window */
	TContent fContent;
	slim_int fCurrentContentState;
	TInvokerInfo fCurrentContentInvokerInfo;
	TPanePrefAdjuster *fCurrentPanePrefAdjuster;
	slim_int fNextFlag;
	TContent fNextContent;
	slim_int fNextContentState;
	TPanePrefAdjuster *fNextPanePrefAdjuster;
	TInvokerInfo fNextContentInvokerInfo;
	TBrowserPane *fParent, *fFirstChild, *fNextSibling, *fOpener;
	slim_int fPaneDepth;
	slim_pix fFramePix;	/* outline pix of <frameset> <frame> <iframe> on parent document */
	slim_pix fPageFramePix;	/* depot pix on parent document */
	TNetDocChain fNetDocChain;
	TPageDepot fPageDepot;
	TPageMakerStore fPageMakerStore;
	TPageLayout fPageLayout;
	TBrowserWindow *fBrowserWindow;
	TAWSSplitter fAWSSplitter;
	TAWSPane fAWSPane;
	slim_pix fFocusedEventTarget;	/* this pix is of TPageDepot */
	slim_pix fLastFocusedEventTarget; /* for Tabindex operation */
	slim_pix fAutofocusTarget;	/* for HTML5 autofocus attribute */
	slim_int fLastMouseDownX;
	slim_int fLastMouseDownY;
	slim_int fUpdateLockCount;
	TString fTitle;				/* document title	*/
	TFixedString fNameStr;		/* frame name		*/
#ifdef SLIM_CONFIG_LOOM
	TSharedStringUTF16 fNameStrUTF16;	/* frame name in UTF-16 */
#endif
	TURLString fSourceURL;		/* frame src url	*/
	slim_int fFrameSetFocusedPane;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
	slim_int fRewindFlag;
#endif

	TFixedString fDefaultStyleGroup;
	TFixedString fSelectedStyleGroup;
	slim_int fStyleGroupFlag;
	slim_int fAutoReloadFlag, fAutoReloadMode, fAutoReloadStart, fAutoReloadTime;
	slim_pix fBackupFocusedTarget; /* TPageEventTarget*, for after RePagemake */
	/* local param */
	slim_pix fNextLocalParams;
	slim_pix fCurrentLocalParams;
	slim_pix fNextHistoryEntry;
#ifdef SLIM_CONFIG_USE_TINYHTML
	slim_int fBrowsingMode;		/* inherit from window */
#endif
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	slim_int fRapidRenderingState;
	slim_int fNextBrowsingMode;
#endif
#ifdef SLIM_CONFIG_DEBUG
	slim_int fDebugNetDocChainMaxStayTime;
	slim_int fDebugPageMakerMaxStayTime;
	slim_int fDebugPageLayoutMaxStayTime;
	slim_int fDebugDepotMaxStayTime;
#endif
#ifdef SLIM_CONFIG_TICKCOUNT_DEBUG
	slim_int fPaneState;
	TPaneModuleTickCount fTickCount[SLIM_PANE_MODULES];
#endif
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	/* session history informaion */
	slim_bool fIsSessionHistory;
	TPaneSessionHistory *fSessionHistoryInfo;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	TSpecList fMappedApps;
};

struct TBrowserPaneTraverse_ {
	TBrowserPane *fPane;
	slim_short fDirection;
	slim_short fVisited;
};
typedef struct TBrowserPaneTraverse_ TBrowserPaneTraverse;


struct TPageStyleGroupList_ {
	TBrowserPane *fPane;
	slim_int fGroups;
	TFixedString *fList;
};
typedef struct TPageStyleGroupList_ TPageStyleGroupList;


/* API */

#define TBrowserPane_AWSPane(self)			((self)->fAWSPane)
#define TBrowserPane_BrowserWindow(self)	((self)->fBrowserWindow)
#define TBrowserPane_AWSWindow(self)		((self)->fBrowserWindow->fAWSWindow)
#define TBrowserPane_Browser(self)			((self)->fClass->fBrowser)

#define TBrowserPane_StopScript(self)	(TBrowserPane_AbortScriptX((self),slim_true))
#define TBrowserPane_AbortScript(self)	(TBrowserPane_AbortScriptX((self),slim_false))

/*
 * BrowserWindow
 */
typedef struct TBrowserWindowClass_ TBrowserWindowClass;

typedef slim_bool (*BrowserWindow_InitProc)(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type);
typedef void (*BrowserWindow_TidyProc)(TBrowserWindow *self);
typedef void (*BrowserWindow_AWSNotifyFocusProc)(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_target, TBrowserPane *in_blur_pane, slim_pix in_blur_target);
typedef slim_bool (*BrowserWindow_CheckTotalSizeProc)(TBrowserWindow *self);
typedef void (*BrowserWindow_CalcProgressInfoProc)(TBrowserWindow *self, TBrowserWindowProgressInfo *inout_info);
typedef slim_int (*BrowserWindow_ProgressProc)(TBrowser *self, TBrowserWindow *in_window);

struct TBrowserWindowClass_ {
	TBrowserPaneClass *fBrowserPaneClass;
	TBrowserHistoryClass *fBrowserHistoryClass;
	TBrowserVisit fBrowserVisit;
	TBrowserWindow *fBrowserWindow;
	TBrowserWindow *fNextProgressWindow;

	/* Ugh!: should be in config's structures or else */
	slim_int fFocusScrollAmountH, fFocusScrollAmountV;
	slim_int fTotalContentSizeLimit;

	slim_int fObjectSize;
	BrowserWindow_InitProc fInitProc;
	BrowserWindow_TidyProc fTidyProc;

	BrowserWindow_AWSNotifyFocusProc fAWSNotifyFocus;
	BrowserWindow_CheckTotalSizeProc fCheckTotalSize;
	BrowserWindow_CalcProgressInfoProc fCalcProgressInfo;
	BrowserWindow_ProgressProc fProgressProc;
};

/* window flag */
#define SLIM_BRWIN_FLAG_BATCHMODE						0x00000001
#define SLIM_BRWIN_FLAG_FORMAT_ONCE						0x00000002
#define SLIM_BRWIN_FLAG_FORMAT_PROGRESSIVE_FOR_DISPLAY	0x00000004
#define SLIM_BRWIN_FLAG_NOPROGRESSIVE	(SLIM_BRWIN_FLAG_BATCHMODE|SLIM_BRWIN_FLAG_FORMAT_ONCE)
#define SLIM_BRWIN_FLAG_PROGRESSIVE_MASK	(SLIM_BRWIN_FLAG_BATCHMODE|SLIM_BRWIN_FLAG_FORMAT_ONCE|SLIM_BRWIN_FLAG_FORMAT_PROGRESSIVE_FOR_DISPLAY)
#define SLIM_BRWIN_FLAG_VIEWERMODE						0x00000008
#define SLIM_BRWIN_FLAG_NOTIFY_DOCNETREAD				0x00000010
#define SLIM_BRWIN_FLAG_IN_PROGRESS						0x00000020
#define SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE			0x00000040
#define SLIM_BRWIN_FLAG_INHIBIT_WRITING_CACHE			0x00000080
#define SLIM_BRWIN_FLAG_DISABLE_FRAMESET_IN_IFRAME		0x00000100
#define SLIM_BRWIN_FLAG_PLATEMODE						0x00000200

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
#define SLIM_BRWIN_FLAG_REWIND							0x00000400
#define SLIM_BRWIN_FLAG_NEED_REDRAW						0x00000800
#endif

#define SLIM_BRWIN_FLAG_SUSPENDED						0x00001000
#ifdef STB_PATCHES_240
#define SLIM_BRWIN_FLAG_REDUCE_DRAW						0x00002000
#define SLIM_BRWIN_FLAG_SCRIPT_WOULDBLOCK				0x00004000
#endif /* STB_PATCHES_240 */

/* window inherit flags */
#define SLIM_BRWIN_INHERIT_MAG					0x00000001
#define SLIM_BRWIN_INHERIT_TEXTMAG				0x00000002
#define SLIM_BRWIN_INHERIT_FITINTOPANE			0x00000004
#define SLIM_BRWIN_INHERIT_TABULAR				0x00000008
#define SLIM_BRWIN_INHERIT_IMAGE_DISABLES		0x00000010
#define SLIM_BRWIN_INHERIT_IMAGERECT_ALT		0x00000020
#define SLIM_BRWIN_INHERIT_ANIMATE_IMAGE		0x00000040
#define SLIM_BRWIN_INHERIT_BLINK				0x00000080
#define SLIM_BRWIN_INHERIT_MARQUEE				0x00000100
#define SLIM_BRWIN_INHERIT_CSS_DISABLES			0x00000200
#define SLIM_BRWIN_INHERIT_SCRIPT_DISABLES		0x00000400
#define SLIM_BRWIN_INHERIT_AUTO_FOCUS			0x00000800
#define SLIM_BRWIN_INHERIT_EMBED				0x00001000
#define SLIM_BRWIN_INHERIT_TABLE_LAYOUT			0x00002000
#define SLIM_BRWIN_INHERIT_REQINCL_MASK			0x00004000
#define SLIM_BRWIN_INHERIT_IMAGEMAG				0x00008000
#define SLIM_BRWIN_INHERIT_LOAD_IMAGE			0x00010000
#define SLIM_BRWIN_INHERIT_BROWSING_MODE		0x00020000
#define SLIM_BRWIN_INHERIT_MEDIA_TYPES			0x00040000
#define SLIM_BRWIN_INHERIT_SEND_COOKIE			0x00080000
#define SLIM_BRWIN_INHERIT_SEND_REFERER			0x00100000
#define SLIM_BRWIN_INHERIT_DOCTYPEMODE			0x00200000
#define SLIM_BRWIN_INHERIT_MOBILELINKDISCOVERY	0x00400000
#define SLIM_BRWIN_INHERIT_BLOCK_HEIGHT_POLICY	0x00800000
#define SLIM_BRWIN_INHERIT_LINE_HEIGHT_POLICY	0x01000000
#define SLIM_BRWIN_INHERIT_ENABLE_USERSCRIPT	0x02000000
#define SLIM_BRWIN_INHERIT_ENABLE_CANVASELEMENT	0x04000000

#ifdef STB_PATCHES_118
#define SLIM_BRWIN_INHERIT_IMAGERECT_FRAME              0x08000000
#define SLIM_BRWIN_INHERIT_IMAGE_DISP_LOAD_ICON         0x10000000
#endif /* STB_PATCHES_118 */

#ifdef STB_PATCHES_118
#define SLIM_BRWIN_INHERIT_ALL (SLIM_BRWIN_INHERIT_MAG					| \
								SLIM_BRWIN_INHERIT_TEXTMAG				| \
								SLIM_BRWIN_INHERIT_FITINTOPANE			| \
								SLIM_BRWIN_INHERIT_TABULAR				| \
								SLIM_BRWIN_INHERIT_IMAGE_DISABLES		| \
								SLIM_BRWIN_INHERIT_IMAGERECT_ALT		| \
								SLIM_BRWIN_INHERIT_ANIMATE_IMAGE		| \
								SLIM_BRWIN_INHERIT_BLINK				| \
								SLIM_BRWIN_INHERIT_MARQUEE				| \
								SLIM_BRWIN_INHERIT_CSS_DISABLES			| \
								SLIM_BRWIN_INHERIT_SCRIPT_DISABLES		| \
								SLIM_BRWIN_INHERIT_AUTO_FOCUS			| \
								SLIM_BRWIN_INHERIT_EMBED				| \
								SLIM_BRWIN_INHERIT_TABLE_LAYOUT			| \
								SLIM_BRWIN_INHERIT_REQINCL_MASK			| \
								SLIM_BRWIN_INHERIT_IMAGEMAG				| \
								SLIM_BRWIN_INHERIT_LOAD_IMAGE			| \
								SLIM_BRWIN_INHERIT_BROWSING_MODE		| \
								SLIM_BRWIN_INHERIT_MEDIA_TYPES			| \
								SLIM_BRWIN_INHERIT_SEND_COOKIE			| \
								SLIM_BRWIN_INHERIT_SEND_REFERER			| \
								SLIM_BRWIN_INHERIT_DOCTYPEMODE			| \
								SLIM_BRWIN_INHERIT_MOBILELINKDISCOVERY	| \
								SLIM_BRWIN_INHERIT_BLOCK_HEIGHT_POLICY	| \
								SLIM_BRWIN_INHERIT_LINE_HEIGHT_POLICY	| \
								SLIM_BRWIN_INHERIT_IMAGERECT_FRAME      | \
							    SLIM_BRWIN_INHERIT_IMAGE_DISP_LOAD_ICON)
#else
#define SLIM_BRWIN_INHERIT_ALL (SLIM_BRWIN_INHERIT_MAG					| \
								SLIM_BRWIN_INHERIT_TEXTMAG				| \
								SLIM_BRWIN_INHERIT_FITINTOPANE			| \
								SLIM_BRWIN_INHERIT_TABULAR				| \
								SLIM_BRWIN_INHERIT_IMAGE_DISABLES		| \
								SLIM_BRWIN_INHERIT_IMAGERECT_ALT		| \
								SLIM_BRWIN_INHERIT_ANIMATE_IMAGE		| \
								SLIM_BRWIN_INHERIT_BLINK				| \
								SLIM_BRWIN_INHERIT_MARQUEE				| \
								SLIM_BRWIN_INHERIT_CSS_DISABLES			| \
								SLIM_BRWIN_INHERIT_SCRIPT_DISABLES		| \
								SLIM_BRWIN_INHERIT_AUTO_FOCUS			| \
								SLIM_BRWIN_INHERIT_EMBED				| \
								SLIM_BRWIN_INHERIT_TABLE_LAYOUT			| \
								SLIM_BRWIN_INHERIT_REQINCL_MASK			| \
								SLIM_BRWIN_INHERIT_IMAGEMAG				| \
								SLIM_BRWIN_INHERIT_LOAD_IMAGE			| \
								SLIM_BRWIN_INHERIT_BROWSING_MODE		| \
								SLIM_BRWIN_INHERIT_MEDIA_TYPES			| \
								SLIM_BRWIN_INHERIT_SEND_COOKIE			| \
								SLIM_BRWIN_INHERIT_SEND_REFERER			| \
								SLIM_BRWIN_INHERIT_DOCTYPEMODE			| \
								SLIM_BRWIN_INHERIT_MOBILELINKDISCOVERY	| \
								SLIM_BRWIN_INHERIT_BLOCK_HEIGHT_POLICY	| \
								SLIM_BRWIN_INHERIT_LINE_HEIGHT_POLICY	| \
								SLIM_BRWIN_INHERIT_ENABLE_USERSCRIPT	| \
								SLIM_BRWIN_INHERIT_ENABLE_CANVASELEMENT)
#endif /* STB_PATCHES_118 */


#define SLIM_BRWIN_INHERITX_WORDWRAP		0x00000001
#define SLIM_BRWIN_INHERITX_KINSOKU			0x00000002
#define SLIM_BRWIN_INHERITX_ALL (SLIM_BRWIN_INHERITX_WORDWRAP|SLIM_BRWIN_INHERITX_KINSOKU)

#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
#define SLIM_BRWIN_RENDERING_SKIP_APPENDCHCIHLD (0x00000001)
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */

#ifdef SLIM_CONFIG_USE_WIDGET
enum {
		SLIM_BRWIN_TYPE_WIDGET,
		SLIM_BRWIN_TYPE_BROWSER,
		SLIM_BRWIN_TYPES
};
#endif /* SLIM_CONFIG_USE_WIDGET */

struct TBrowserWindow_ {
	TBrowserWindowClass *fClass;
	slim_int fWindowFlag;
	TPagePref fWindowPref;
	TAWSInterface *fAWSInterface;
	TAWSEmbedInterface *fAWSEmbedInterface;
	TAWSWindow fAWSWindow;
	slim_int fPanes;
	slim_int fMaxPanesPerWindow;
	slim_int fMaxPaneDepth;
	TBrowser *fApp;
	TBrowserWindow *fNext;
	TBrowserPane *fRootPane;
	TBrowserHistory fHistory;
	TBrowserPane *fMouseDownPane;
	TBrowserPane *fMouseMovePane;
	TBrowserPane *fCursorPane;
	TBrowserPane *fFocusedPane;
	TBrowserPane *fTextSelectionPane;
	TBrowserPane *fSelectedPane;
	TBrowserPane *fPendingSelectedPane;
	slim_int fDocumentReadingCount;
	slim_int fDocumentProgressCount;
	slim_int fTotalContentSizeLimit;
	TString fStatus;
	TString fDefaultStatus;
	slim_opaque fUserData;
#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
	slim_int fUpdateWindow;
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */
	TBrowserWindowProgressInfo fProgressInfo;
	slim_pix fLocalParamRoot;
	slim_int fProgressSleepTime;
#ifdef SLIM_CONFIG_USE_TINYHTML
	slim_int fBrowsingMode;		/* text/full/rapid browsing mode */
#endif
#ifdef SLIM_CONFIG_USE_PLATE
	TPWSContext *fPlateWindowContext;
#endif
#ifdef SLIM_CONFIG_DEBUG
	TOpaqueList fDebugURLList;
#endif
#ifdef STB_PATCHES_240
	slim_int fDrawCounter;
#endif /* STB_PATCHES_240 */
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	slim_bool fCheckAutoFocusRect;
#endif
	slim_int fWinState;
	slim_pix fOipfApp;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	slim_pix fAppMgr;
#endif
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
	slim_bool	fLoading;
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
};

#if defined SLIM_CONFIG_USE_PLATE  && defined STB_EXT_OFFSCREEN

extern		TPWSOffScreen wave_GetOffScreen(TAWSPane in_pane, slim_int in_width, slim_int in_height);
extern void wave_ReleaseOffScreen		   (TPWSOffScreen self);
extern void wave_DrawText_OffScreen		   (TPWSOffScreen self, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
extern void wave_FillRect_OffScreen		   (TPWSOffScreen self, TRect *in_r, TColor in_color);
extern void wave_BitBlt_OffScreen		   (TPWSOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
extern void wave_AlphaBlend_OffScreen	   (TPWSOffScreen self, TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);
extern void wave_TilePixelMap_OffScreen	   (TPWSOffScreen self, TWWWPixelMap*in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
extern void wave_DrawBorder_OffScreen	   (TPWSOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type);
extern void wave_GetClipRect_OffScreen	   (TPWSOffScreen self, TRect *out_r);
extern void wave_SetClipRect_OffScreen	   (TPWSOffScreen self, TRect *in_r);
extern void wave_DrawFocusOutline_OffScreen(TPWSOffScreen self, TRect *in_r, slim_int in_size);
extern void wave_DrawSymbolMarker_OffScreen(TPWSOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);

/*TODO: test if the software routine is used and externalize */
extern void wave_PWSAlphaBlendOffScreen(TAWSPane in_pane, TAWSDrawContext in_dc, slim_object in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);

SLIM_PRIVATE SLIM_ROM TPWSOffScreenInterface cSlim_ExtPWSOffScreenInterface = {
	wave_GetOffScreen				/*@see PWSOffScreen_GetOffScreen*/,
	wave_ReleaseOffScreen			/*@see TPWSOffScreen_ReleaseOffScreen*/,
	wave_DrawText_OffScreen			/*@see TPWSOffScreen_DrawText*/,
	wave_FillRect_OffScreen			/*@see TPWSOffScreen_FillRect*/,
	wave_BitBlt_OffScreen			/*@see TPWSOffScreen_BitBlt*/,
	wave_AlphaBlend_OffScreen		/*@see TPWSOffScreen_AlphaBlendOffScreen*/,
	wave_TilePixelMap_OffScreen		/*@see TPWSOffScreen_TilePixelMap*/,
	wave_DrawBorder_OffScreen		/*@see TPWSOffScreen_DrawBorder*/,
	wave_GetClipRect_OffScreen		/*@see TPWSOffScreen_GetClipRect*/,
	wave_SetClipRect_OffScreen		/*@see TPWSOffScreen_SetClipRect*/,
	wave_DrawFocusOutline_OffScreen /*@see TPWSOffScreen_DrawFocusOutline*/,
 	wave_DrawSymbolMarker_OffScreen /*@see TPWSOffScreen_DrawSymbolMarker*/
};
#endif /*SLIM_CONFIG_USE_PLATE && defined STB_EXT_OFFSCREEN */

/* API */
#define TBrowserWindow_RootPane(self) ((self)->fRootPane)
#define TBrowserWindow_ProgressPercent(self) ((self)->fProgressInfo.fPercent)

#define TBrowserWindow_AWSWindow(self)		((self)->fAWSWindow)
#define TBrowserWindow_Browser(self)		((self)->fApp)

#define TBrowserWindow_SelectedPane(self)	((self)->fSelectedPane)
#define TBrowserWindow_FocusedPane(self)	((self)->fFocusedPane)

#define TBrowserWindow_MagNumer(self) ((slim_int)((self)->fWindowPref.fMag))
#define TBrowserWindow_MagDenom(self) (256)
#define TBrowserWindow_TextMagNumer(self) ((slim_int)((self)->fWindowPref.fTextMag))
#define TBrowserWindow_TextMagDenom(self) (256)
#define TBrowserWindow_ImageMagNumer(self) ((slim_int)((self)->fWindowPref.fImageMag))
#define TBrowserWindow_ImageMagDenom(self) (256)
#define TBrowserWindow_CSSMediaTypes(self) ((self)->fWindowPref.fMediaTypes)
#define TBrowserWindow_AutoLoadImageBound(self) ((self)->fWindowPref.fAutoLoadImageBound)
#define TBrowserWindow_DeleteImageBound(self) ((self)->fWindowPref.fDeleteImageBound)
#define TBrowserWindow_WaitDecodeImage(self) ((self)->fWindowPref.fWaitDecodeImage)
#define TBrowserWindow_TableLayout(self) ((self)->fWindowPref.fTableLayout)
#define TBrowserWindow_BlockHeightPolicy(self) ((self)->fWindowPref.fBlockHeightPolicy)
#define TBrowserWindow_LineHeightPolicy(self) ((self)->fWindowPref.fLineHeightPolicy)
#define TBrowserWindow_DocTypeMode(self) ((self)->fWindowPref.fDocTypeMode)
#define TBrowserWindow_QueryRequestInclMask(self) ((self)->fWindowPref.fQueryReqInclMask)
#define TBrowserWindow_MobileLinkDiscovery(self) (((self)->fWindowPref.fAltLinkMedia==SLIM_CSS_MT_HANDHELD)?slim_true:slim_false)
#define TBrowserWindow_FitIntoPane(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_FITINTOPANE)?slim_true:slim_false)
#define TBrowserWindow_DisplayTable(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_TABULAR)?slim_false:slim_true)
#define TBrowserWindow_EnableEmbed(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_EMBED)?slim_false:slim_true)
#define TBrowserWindow_EnableFrameSet(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET)?slim_false:slim_true)
#define TBrowserWindow_EnableIFrame(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_IFRAME)?slim_false:slim_true)
#define TBrowserWindow_WordWrap(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_WORDWRAP)?slim_false:slim_true)
#define TBrowserWindow_Kinsoku(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_KINSOKU)?slim_false:slim_true)
#define TBrowserWindow_SendCookie(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_SEND_COOKIE)?slim_true:slim_false)
#define TBrowserWindow_SendReferer(self) (((self)->fWindowPref.fFlag&SLIM_PAGEPREF_FLAG_SEND_REFERER)?slim_true:slim_false)

#define TBrowserWindow_ImageDisables(self) ((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_IMAGE_DISABLES)
#define TBrowserWindow_AnimateImage(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_DISABLE_ANIMATION)?slim_false:slim_true)
#define TBrowserWindow_ImageRectAlt(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_DISABLE_IMGRECT_ALT)?slim_false:slim_true)

#ifdef STB_PATCHES_118
#define TBrowserWindow_ImageRectFrame(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_DISABLE_IMGRECT_FRAME)?slim_false:slim_true)
#define TBrowserWindow_ImageDisplayLoadingIcon(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON)?slim_false:slim_true)
#endif /* STB_PATCHES_118 */

#define TBrowserWindow_EnableBlink(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_DISABLE_BLINK)?slim_false:slim_true)
#define TBrowserWindow_EnableMarquee(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_DISABLE_MARQUEE)?slim_false:slim_true)
#define TBrowserWindow_CSSDisables(self) ((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_CSS_DISABLES)
#define TBrowserWindow_ScriptDisables(self) ((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_SCRIPT_DISABLES)
#define TBrowserWindow_AutoSetFocus(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_AUTO_SET_FOCUS)?slim_true:slim_false)
#define TBrowserWindow_EnableUserScript(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_ENABLE_USERSCRIPT)?slim_true:slim_false)
#define TBrowserWindow_EnableCanvasElement(self) (((self)->fWindowPref.fDepotFlag&SLIM_DEPOT_ENABLE_CANVASELEMENT)?slim_true:slim_false)

#define TBrowserWindow_IsBrowsingModeChanged(self) (((self)->fWindowFlag&SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE)?slim_true:slim_false)
#define TBrowserWindow_IsViewerMode(self) ((self)->fWindowFlag & SLIM_BRWIN_FLAG_VIEWERMODE)
#define TBrowserWindow_IsPlateMode(self) ((self)->fWindowFlag & SLIM_BRWIN_FLAG_PLATEMODE)
#ifdef SLIM_CONFIG_USE_PLATE
#define TBrowserWindow_PWSContext(self) ((TPWSContext *)((self)->fPlateWindowContext))
#define TBrowserWindow_GetPWSContext TBrowserWindow_PWSContext
#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
#define TBrowserWindow_SkipNotifyUpdate(self) (((self->fUpdateWindow)==SLIM_FLAG_NONE)?(slim_false):(slim_true))
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */
#endif
#define TBrowserWindow_IsSuspended(self) ((self)->fWindowFlag & SLIM_BRWIN_FLAG_SUSPENDED)
#define TBrowserWindow_ProgressSleepTime(window) ((window)->fProgressSleepTime)
#define TBrowserWindow_SetProgressSleepTime(window, time) ((window)->fProgressSleepTime = (time))

/*
 * ViewerWindow
 */
typedef struct TViewerWindowClass_ TViewerWindowClass;
struct TViewerWindowClass_ {
	TBrowserWindowClass fBase;
};

#define SLIM_VIEWERWIN_FLAG_AUTO_INCLUDE	0x00000001
#define SLIM_VIEWERWIN_FLAG_ENABLE_VISITLIST	0x00000002

struct TViewerWindow_ {
	TBrowserWindow fBase;
	slim_int fFlag;
	slim_int fTotalSizeLimit;
};

/* API */
#define TViewerWindow_SetFlag(win, flag) ((win)->fFlag |= (flag))
#define TViewerWindow_ClearFlag(win, flag) ((win)->fFlag &= ~(flag))
#define TViewerWindow_CheckFlag(win, flag) (((win)->fFlag & (flag)) == (flag))
#define TViewerWindow_EnableAutomaticInclude(win) TViewerWindow_SetFlag((win), SLIM_VIEWERWIN_FLAG_AUTO_INCLUDE)
#define TViewerWindow_DisableAutomaticInclude(win) TViewerWindow_ClearFlag((win), SLIM_VIEWERWIN_FLAG_AUTO_INCLUDE)
#define TViewerWindow_IsEnabledAutomaticInclude(win) TViewerWindow_CheckFlag((win), SLIM_VIEWERWIN_FLAG_AUTO_INCLUDE)
#define TViewerWindow_EnableVisitList(win) TViewerWindow_SetFlag((win), SLIM_VIEWERWIN_FLAG_ENABLE_VISITLIST)
#define TViewerWindow_DisableVisitList(win) TViewerWindow_ClearFlag((win), SLIM_VIEWERWIN_FLAG_ENABLE_VISITLIST)
#define TViewerWindow_IsVisitListEnabled(win) TViewerWindow_CheckFlag((win), SLIM_VIEWERWIN_FLAG_ENABLE_VISITLIST)
#define TViewerWindow_DoFragmentJump(self, url) TViewerWindow_DoI18NFragmentJump((self),(url),SLIM_CHARSET_US_ASCII)

/*
 * FocusMoveInfo
 */

struct TFocusMoveInfo_ {
	TBrowserPane *fFocusedPane;
	TBrowserPane *fPane[SLIM_DIRECTIONS];
	slim_pix fFocusedEventTarget;
	slim_bool fFocusedTargetViewable;
	TRect fFocusedTargetRect;
	slim_pix fEventTarget[SLIM_EVT_DIRECTIONS];
	slim_bool fTargetViewable[SLIM_EVT_DIRECTIONS];
	TRect fTargetRect[SLIM_EVT_DIRECTIONS];
};
typedef struct TFocusMoveInfo_ TFocusMoveInfo;

/* API */
#define TFocusMoveInfo_FocusedPane(self) ((self)->fFocusedPane)
#define TFocusMoveInfo_Pane(self, dir) ((self)->fPane[(dir)])
#define TFocusMoveInfo_OverPane(self) ((self)->fPane[SLIM_UP])
#define TFocusMoveInfo_UnderPane(self) ((self)->fPane[SLIM_DOWN])
#define TFocusMoveInfo_RightPane(self) ((self)->fPane[SLIM_RIGHT])
#define TFocusMoveInfo_LeftPane(self) ((self)->fPane[SLIM_LEFT])
#define TFocusMoveInfo_FocusedTarget(self) ((self)->fFocusedEventTarget)
#define TFocusMoveInfo_IsFocusedTargetViewable(self) ((self)->fFocusedTargetViewable)
#define TFocusMoveInfo_FocusedTargetRect(self) (&(self)->fFocusedTargetRect)
#define TFocusMoveInfo_FocusTarget(self,dir) ((self)->fEventTarget[(dir)])
#define TFocusMoveInfo_NextFocusTarget(self) ((self)->fEventTarget[SLIM_EVT_NEXT])
#define TFocusMoveInfo_PrevFocusTarget(self) ((self)->fEventTarget[SLIM_EVT_PREV])
#define TFocusMoveInfo_AltNextFocusTarget(self) ((self)->fEventTarget[SLIM_EVT_NEXT_ALT])
#define TFocusMoveInfo_AltPrevFocusTarget(self) ((self)->fEventTarget[SLIM_EVT_PREV_ALT])
#define TFocusMoveInfo_IsTargetViewable(self,dir) ((self)->fTargetViewable[(dir)])
#define TFocusMoveInfo_IsNextTargetViewable(self) ((self)->fTargetViewable[SLIM_EVT_NEXT])
#define TFocusMoveInfo_IsPrevTargetViewable(self) ((self)->fTargetViewable[SLIM_EVT_PREV])
#define TFocusMoveInfo_IsAltNextTargetViewable(self) ((self)->fTargetViewable[SLIM_EVT_NEXT_ALT])
#define TFocusMoveInfo_IsAltPrevTargetViewable(self) ((self)->fTargetViewable[SLIM_EVT_PREV_ALT])
#define TFocusMoveInfo_TargetRect(self,dir) (&(self)->fTargetRect[(dir)])
#define TFocusMoveInfo_NextTargetRect(self) (&(self)->fTargetRect[SLIM_EVT_NEXT])
#define TFocusMoveInfo_PrevTargetRect(self) (&(self)->fTargetRect[SLIM_EVT_PREV])
#define TFocusMoveInfo_AltNextTargetRect(self) (&(self)->fTargetRect[SLIM_EVT_NEXT_ALT])
#define TFocusMoveInfo_AltPrevTargetRect(self) (&(self)->fTargetRect[SLIM_EVT_PREV_ALT])

/*
 * RenovateInfo
 */

enum {
	SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED,
	SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE,
	SLIM_BROWSER_RENOVATE_I18NPARAM_CHANGED,	/* do not use in TBrowser_WindowRenovate() */
#ifdef SLIM_CONFIG_USE_WML
	SLIM_BROWSER_RENOVATE_ABORT_WML,   
#endif
	SLIM_BROWSER_RENOVATE_REASONS
};

/* future use */
#define SLIM_BRRENOV_FLAG_SKIP_REPAINT			0x00000001
#define SLIM_BRRENOV_FLAG_SKIP_REFORMAT			0x00000002
#define SLIM_BRRENOV_FLAG_SKIP_RECOMPUTESTYLE	0x00000004
#define SLIM_BRRENOV_FLAG_SKIP_REPAGEMAKE		0x00000008
#define SLIM_BRRENOV_FLAG_SKIP_REPARSE			0x00000010

#define SLIM_BRRENOV_FLAG_SKIP_MASK				0x0000001F


/*
 * WWWAutoCrawler
 */
typedef struct TWWWAutoCrawler_ TWWWAutoCrawler;
struct TWWWAutoCrawler_ {
	TBrowser *fBrowser;
	TBrowserWindow *fNullWindow;
	slim_bool fContentChanged;
	slim_bool fContentDone;
	slim_int fSleepTime;
	slim_int fCacheModeSave;
	TBrowserCommandHandler *fCommandHandler;
	TBrowserCommandHandler fDefaultCommandHandler;
	slim_int (*fAutoCrawlerProgressProc)(TWWWAutoCrawler *self);
	slim_bool fCollectAnchors;
	TObjectList fList;
};

/* API */
#define TWWWAutoCrawler_SetLocation(self,url,len) (TWWWAutoCrawler_SetLocationX((self),SLIM_HTTP_METHOD_GET,(url),(len),slim_nil,SLIM_CHARSET_UNKNOWN,slim_nil,SLIM_CONTENT_BY_USER))
#define TWWWAutoCrawler_SetLocationWithReferer(self,url,len,referer) (TWWWAutoCrawler_SetLocationX((self),SLIM_HTTP_METHOD_GET,(url),(len),(referer),SLIM_CHARSET_UNKNOWN,slim_nil,SLIM_CONTENT_BY_USER))

#define TWWWAutoCrawler_SetContentChanged(self)	((self)->fContentChanged = slim_true)
#define TWWWAutoCrawler_SetContentDone(self)	((self)->fContentDone = slim_true)
#define TWWWAutoCrawler_SleepTime(self) ((self)->fSleepTime)

/*
 * WWWPrinter
 */
struct TWWWPrinter_ {
	TWWWAutoCrawler fAutoCrawler;
	TAWSPane fAWSPane;
	slim_int fDocumentHeight;
};
typedef struct TWWWPrinter_ TWWWPrinter;

/* API */

#define TWWWPrinter_BrowserWindow(self)	(TWWWAutoCrawler_BrowserWindow(&(self)->fAutoCrawler))
#define TWWWPrinter_SetCommandHandler(self, hndr) (TWWWAutoCrawler_SetCommandHandler(&(self)->fAutoCrawler,(hndr)))
#define TWWWPrinter_SetContentChanged(self)	((self)->fAutoCrawler.fContentChanged = slim_true)
#define TWWWPrinter_SetContentDone(self)	((self)->fAutoCrawler.fContentDone = slim_true)
#define TWWWPrinter_SleepTime(self) ((self)->fAutoCrawler.fSleepTime)

/*
 * BrowserTimer/BrowserTimerImpl
 */

typedef slim_opaque TBrowserTimer;
typedef void (*BrowserTimer_TimerProc)(slim_opaque in_arg);

typedef struct TBrowserTimerImpl_ TBrowserTimerImpl;
typedef TBrowserTimer (*BrowserTimerImpl_SetTimerProc)(TBrowserTimerImpl *self, slim_int in_time, BrowserTimer_TimerProc in_proc, slim_opaque in_arg);
typedef slim_bool (*BrowserTimerImpl_KillTimerProc)(TBrowserTimerImpl *self, TBrowserTimer in_timer);
struct TBrowserTimerImpl_ {
	BrowserTimerImpl_SetTimerProc fSetTimer;
	BrowserTimerImpl_KillTimerProc fKillTimer;
	slim_opaque fUserData;
};

/* API */


/*
 * Browser
 */

#ifndef SLIM_CONFIG_BROWSER_MAX_NETDOCS
#define SLIM_CONFIG_BROWSER_MAX_NETDOCS	4
#endif

#ifndef SLIM_CONFIG_BROWSER_MAX_STATIC_PANES
#define SLIM_CONFIG_BROWSER_MAX_STATIC_PANES	4
#endif

#ifndef ASE_SLIM_CONFIG_BROWSER_MAX_PANES
#define ASE_SLIM_CONFIG_BROWSER_MAX_PANES	64
#endif

#ifndef ASE_SLIM_CONFIG_BROWSER_MAX_PANES_PER_WINDOW
#define ASE_SLIM_CONFIG_BROWSER_MAX_PANES_PER_WINDOW	32
#endif

#ifndef SLIM_CONFIG_BROWSER_MAX_PANE_DEPTH
#define SLIM_CONFIG_BROWSER_MAX_PANE_DEPTH	8
#endif

/* flag for TBrowser_WindowSearchText */
#define SLIM_BROWSER_TEXTSEARCH_UPWARD		0x00000001
#define SLIM_BROWSER_TEXTSEARCH_IGNORECASE	0x00000002
#define SLIM_BROWSER_TEXTSEARCH_WORD		0x00000004
#define SLIM_BROWSER_TEXTSEARCH_ROUND       0x00000008
#define SLIM_BROWSER_TEXTSEARCH_HEAD        0x00000010
#define SLIM_BROWSER_TEXTSEARCH_TAIL        0x00000020

/* browser flag */
#define SLIM_BROWSER_IN_PROGRESS	0x00000001
#define SLIM_BROWSER_IN_SCRIPTPROGRESS	0x00000002
#define SLIM_BROWSER_FLAG_NOTIFY_WINDOWPROGRESSINFO	0x00000004
#define SLIM_BROWSER_IN_PMAKERPROGRESS	0x00000008
#define SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS	0x00000010
#define SLIM_BROWSER_FLAG_REDIRECT_SIMPLIFIED	0x00000020
#define SLIM_BROWSER_FLAG_PREFETCH_INCLUSION	0x00000040
#ifdef SLIM_MEM_CRISIS_FAILED_CHECK
#define SLIM_BROWSER_MEMCRISIS_FAILED			0x00000080
#endif /* SLIM_MEM_CRISIS_FAILED_CHECK */

/* memory crysis type */
enum {
	SLIM_BROWSER_MEMORYCRISIS_GENERIC,
	SLIM_BROWSER_MEMORYCRISIS_IMAGE
};
enum {
	SLIM_BROWSER_MEMORYCRISIS_CACHE_PROTECT,
	SLIM_BROWSER_MEMORYCRISIS_CACHE_PROTECT_WHEN_IMAGE,
	SLIM_BROWSER_MEMORYCRISIS_CACHE_NOPROTECT
};

/* reload */
enum {
	SLIM_RELOAD_MODE_NORMAL_ALL,
	SLIM_RELOAD_MODE_FORCE_ALL,
	SLIM_RELOAD_MODE_WEAK_ALL
};

/* image */
#define SLIM_BROWSER_LOADIMAGE_SHARE			0x00000001
#define SLIM_BROWSER_LOADIMAGE_SKIP_NORMAL		0x00000002
#define SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND	0x00000004
#define SLIM_BROWSER_LOADIMAGE_SKIP_MARKER		0x00000008

/* browsing mode */
enum {
	SLIM_BROWSER_FULL_BROWSING_MODE,	/* default */
	SLIM_BROWSER_TEXT_BROWSING_MODE,
	SLIM_BROWSER_RAPID_BROWSING_MODE,
	SLIM_BROWSER_SIMPLE_BROWSING_MODE	/* text + img. disable css and script */
};

/* plugin */
#define SLIM_BROWSER_NSPLUGIN_MIMETYPE_DISABLED			0x00000001
#define SLIM_BROWSER_NSPLUGIN_MIMETYPE_USE_ANYPARSER	0x00000002

#define SLIM_BROWSER_NSPLUGIN_CLASSID_DISABLED			0x00000001


typedef slim_int (*Browser_PaneHandleNextContentProc)(TBrowser *self, TBrowserPane *in_pane);
typedef slim_bool (*TBrowser_ConnectCallback)(TBrowser *self, THTTPChannel in_channel, 
					TURLString in_url, slim_int in_method, TPostData in_post_data, slim_opaque in_aux);

#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
typedef void (*SyncCommandHandler)(TBrowser *self, TBrowserCommand* in_cmd);
#endif

#ifdef SLIM_CONFIG_USE_JAVASCRIPT_EXT
typedef void (*StartJSExtHandler)(TBrowserPane* self);
#endif

typedef void (*ZapBrowserCommandHandler)(slim_opaque in_userdata, TBRCmdMatchParam *in_param);

struct TBrowser_ {
	/* flag */
	slim_int fBrowserFlag;

	Browser_PaneHandleNextContentProc fPaneHandleNextContent;

	/* classes */

	/* data arena */
	TDataArena fDataArena;

	/* MIMEInfo */
	TMIMEInfoClass fMIMEInfoClass;
	TURLSchemeInfoClass fURLSchemeInfoClass;

    /* contents, channels */
	TContentClass fContentClass;
#ifdef SLIM_CONFIG_USE_HTTP
	THTTPChannelClass fHTTPChannelClass;
#endif
	TFilepChannelClass fFilepChannelClass;
	TAboutChannelClass fAboutChannelClass;
#ifdef SLIM_CONFIG_USE_PICTP	
	TPictpChannelClass fPictpChannelClass;
#endif
#ifdef SLIM_CONFIG_USE_DATAP	
	TDatapChannelClass fDatapChannelClass;
#endif
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	TDVBChannelClass fDVBChannelClass;
#endif

	/* MultiContent implementer */
	TMultiContentChannelClass fMultiContentChannelClass;
	TMIMEMPContentClass fMIMEMPContentClass;
	TUserContentClass fUserContentClass;
#ifdef SLIM_CONFIG_USE_PAGESAVE
	TBrowserPageSaveInfoClass fPageSaveInfoClass;
	TPageSaveContentClass fPageSaveContentClass;
	TSavedPageDataFeeder *fSavedPageDataFeeder;
#endif /* SLIM_CONFIG_USE_PAGESAVE */

	/* SSL */
	TSSLClass fSSLClass;

	/* outline, NetDoc, parsers, processors */
	TPageOutlineClass fPageOutlineClass;
	TNetDocChainClass fNetDocChainClass;
	TNetDocClass fNetDocClass;
	TNetDocProcessorClass fNetDocProcessorClass;
	TPageDepotScriptEngineClass fJavaScriptClass;
#ifdef SLIM_CONFIG_DOM
	TJSClass fJavaScriptCoreClass;
#endif
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	TUserScriptManager fUserScriptManager;
#endif
	TCDATAFormatterClass fCDATAFormatterClass;
	TTextHTMLParserClass fTextHTMLParserClass;
	
	TPlasticTextParserClass fPlasticTextParserClass;
	TObjectAnyParserClass fObjectAnyParserClass;

	TViewerContentParserClass fViewerContentParserClass;
	TNetDocProcessorClass fViewerContentProcessorClass;

	TNetDoc fNetDoc[SLIM_CONFIG_BROWSER_MAX_NETDOCS];
	TI18NConverterClass fI18NConverterClass;

	/* Reader */
	TxxMLSchemaStore fSchemaStore;
	THTMLTokenizerClass fHTMLTokenizerClass;

#ifdef SLIM_CONFIG_USE_XML
	TXMLTokenizerClass fXMLTokenizerClass;
	TWBXMLTokenizerClass fWBXMLTokenizerClass;
	TTextXMLReaderClass fTextXMLReaderClass;
	TBinaryXMLReaderClass fBinaryXMLReaderClass;
#endif

	/* page */
	THTMLPageMakerClass fHTMLPageMakerClass;
	TPageDepotClass fPageDepotClass;
	TPageLayoutClass fPageLayoutClass;
	TPageEditorClass fPageEditorClass;
	TViewerContentPageMakerClass fViewerContentPageMakerClass;

	/* plain/text */
	TPTextParserClass fPTextParserClass;
	TPTextPageMakerClass fPTextPageMakerClass;
	TNetDocProcessorClass fPTextProcessorClass;

#ifdef SLIM_CONFIG_USE_FEED
	TNetDocProcessorClass fMetaProcessorClass;
	TMetaPageMakerClass fMetaPageMakerClass;
#endif
#ifdef SLIM_CONFIG_USE_RDF
	TRDFParserClass fRDFParserClass;
#endif
#ifdef SLIM_CONFIG_USE_RSS
	TRSSParserClass fRSSParserClass;
	TNetDocProcessorClass fRSSProcessorClass;
	TRSSTransformerClass fRSSTransformerClass;
	TNetDocEvaluator fRSSTransformationEvaluator;
#endif
#ifdef SLIM_CONFIG_USE_ATOM
	TAtomParserClass fAtomParserClass;
	TNetDocProcessorClass fAtomProcessorClass;
	TAtomTransformerClass fAtomTransformerClass;
	TNetDocEvaluator fAtomTransformationEvaluator;
#endif

#ifdef SLIM_CONFIG_USE_TINYHTML
	slim_int fBrowsingMode;	/* Ugh!: should be a member of TBrowserPref */
	TTinyHTMLParserClass fTinyHTMLParserClass;
	THybridHTMLParserClass fHybridHTMLParserClass;
#endif
#ifdef SLIM_CONFIG_USE_WML
	TWMLTokenResolverClass fWMLTokenResolverClass;
	TWMLParserClass fWMLParserClass;
	TNetDocProcessorClass fWMLProcessorClass;
	TWMLPageMakerClass fWMLPageMakerClass;
	TWMLContextClass fWMLContextClass;
#endif
#ifdef SLIM_CONFIG_USE_SMIL
	TSMILParserClass fSMILParserClass;
	TNetDocProcessorClass fSMILProcessorClass;
	TSMILPageMakerClass fSMILPageMakerClass;
	slim_bool fBrowserStop;
#endif

	/* image decoders */
#ifdef SLIM_CONFIG_USE_GIF
	TGIFDecoderClass fGIFDecoderClass;
#endif
#ifdef SLIM_CONFIG_USE_JPEG
	TIJGJPEGDecoderClass fIJGJPEGDecoderClass;
#endif
#ifdef SLIM_CONFIG_USE_PNG
	TLIBPNGDecoderClass fLIBPNGDecoderClass;
#endif

#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
	TGFXJPEGDecoderClass fGFXJPEGDecoderClass;
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
	TGFXGIFDecoderClass fGFXGIFDecoderClass;
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
	TGFXPNGDecoderClass fGFXPNGDecoderClass;
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */

#ifdef SLIM_CONFIG_USE_EXT_IMAGE_JPEG_DECODER
	TEXTJPEGDecoderClass fEXTJPEGDecoderClass;
#endif /* SLIM_CONFIG_USE_EXT_IMAGE_JPEG_DECODER */
#ifdef SLIM_CONFIG_USE_EXT_IMAGE_PNG_DECODER
	TEXTPNGDecoderClass fEXTPNGDecoderClass;
#endif /* SLIM_CONFIG_USE_EXT_IMAGE_PNG_DECODER */

#ifdef SLIM_CONFIG_USE_MPG
	TEXTMPGDecoderClass fEXTMPGDecoderClass;
#endif /*SLIM_CONFIG_USE_MPG*/

#ifdef SLIM_CONFIG_USE_MNG
	TMNGDecoderClass fMNGDecoderClass;
#endif
#ifdef SLIM_CONFIG_USE_WBMP
	TWBMPDecoderClass fWBMPDecoderClass;
#endif
#ifdef SLIM_CONFIG_USE_BMP
	TBMPDecoderClass fBMPDecoderClass;
#endif
#ifdef SLIM_CONFIG_USE_ICO
	TICODecoderClass fICODecoderClass;
#endif

	/* browser */
	TBrowserWindowClass fBrowserWindowClass;
	TBrowserPaneClass fBrowserPaneClass;
	TBrowserHistoryClass fBrowserHistoryClass;
	TBrowserVisitClass fBrowserVisitClass;
	TBrowserPane fBrowserPane[SLIM_CONFIG_BROWSER_MAX_STATIC_PANES];
	TAWSInterface *fAWSInterface[SLIM_AWS_DEVICE_TYPES];
	TAWSEmbedInterface *fAWSEmbedInterface[SLIM_AWS_DEVICE_TYPES];
	slim_int fPanes;

	/* viewer */
	TViewerWindowClass fViewerWindowClass;
	TViewerContentClass fViewerContentClass;

	/* plugin */
	TNSPlugin fNSPlugin;

	/* helper application */
	THelperApp fHelperApp;

	/* browser command queue */
	TBrowserCommandQueue fCommandQueue;

	/* preference */
	TBrowserPref fPref;

	/* memory crisis */
	slim_handle fMemoryCrisisReserve;
	slim_int	fMemoryCrisisType;

	/* ContentHub */
	TContentDeterminerClass fContentDeterminerClass;
	TContentHandlerClass fContentHandlerClass;

	/* progress */
	void (*fWakeUpCallback)(slim_opaque in_arg);
	slim_opaque fWakeUpCallbackAux;

	/* null window AWS */
	TDummyAWSInstance *fDummyAWS;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	/* virus check */
	TVirusCheckerFactory *fVirusCheckerFactory;
#endif

	slim_pix fLocalParamRoot;

	slim_pix fEventParamList;

	/* expired content string */
	TString fExpiredContentString;

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	TContentSpecFactory fPgSvCchSpecFactory;
	TPageSaveCache fPageSaveCache;
#endif

#ifdef SLIM_CONFIG_USE_PLATE
	TPWSGlobalContext *fPlateGlobalContext;
#endif

#ifdef SLIM_CONFIG_DEBUG
	slim_int fDebugProgressMaxStayTime;
	slim_int fDebugPaintMaxStayTime;
	slim_int fDebugProgressFrequency;
#endif

	TBrowser_ConnectCallback fConnectCallback;		/* pointer to callback function	*/
	slim_opaque fConnectCallbackAux;				/* aux data for callback		*/

#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_bool fIsYielded;
#endif

#ifdef SLIM_CONFIG_USE_CANVAS
	slim_opaque fTextDraw;
#endif
	TBrowserWindow *fCurrentProcessingWindow;
	slim_int fLastAllProgressTick;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE 
	slim_bool fEnableDrawAtOnce;
	void*	fApp;
	SyncCommandHandler fSyncCommandhandler;	 
#endif
#ifdef SLIM_CONFIG_USE_JAVASCRIPT_EXT
	StartJSExtHandler		   fStartJsExthandler; 		
#endif
	ZapBrowserCommandHandler fZapBrowserCommandHandler;
	slim_opaque fZapBrowserCommandHandlerUserData;
#ifdef MEMORY_CRISIS_STB_PATCHES
#ifdef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER
	slim_bool           fAltMemCustomHandler;
#endif
#endif
#ifdef STB_PATCHES_DISABLE_APP_CONSUMING_KEY
	slim_bool fDisableAppConsuming;
#endif /* STB_PATCHES_DISABLE_APP_CONSUMING_KEY*/
#
#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
	slim_bool fDisableHistoryBlackList;
#endif /*STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/
};

/* API */

/* out parameter of TBrowser_IsURLAlreadyRequestedX */
enum {
	SLIM_ALREADYREQURL_TYPE_NEXTCONTENT = 0,
	SLIM_ALREADYREQURL_TYPE_HELPERSTREAM,
	SLIM_ALREADYREQURL_TYPEs
};
	
typedef struct TAlreadyRequestedURLDetail_ TAlreadyRequestedURLDetail;
struct TAlreadyRequestedURLDetail_ {
	slim_int fType;
	union {
		struct {
			TBrowserPane *fPane;
		}NextContent;
		struct {
			slim_pix fPix;
		}HelperStream;
	}u;
};

#define TBrowser_PaneIsURLAlreadyRequested(self,pane,url,od) TBrowser_IsURLAlreadyRequestedX((self),(pane)->fBrowserWindow,(pane),(url),(od))
#define TBrowser_WindowIsURLAlreadyRequested(self,win,url,od) TBrowser_IsURLAlreadyRequestedX((self),(win),(win)->fRootPane,(url),(od))

/* DOM like methods */
enum {
	SLIM_PANENODETOSTR_TYPE_FOCUSTARGET,
	SLIM_PANENODETOSTR_TYPE_OUTLINE
};

#define TBrowser_PaneElementAttrValToStringByFocusTarget(self,pane,pix,name,len,ostr) TBrowser_PaneElementAttrValToStringX((self),(pane),(pix),(name),(len),SLIM_CDATAFMT_CASE_PRESERVE,(ostr),SLIM_PANENODETOSTR_TYPE_FOCUSTARGET)
#define TBrowser_PaneElementAttrValToStringByOutline(self,pane,pix,name,len,ostr) TBrowser_PaneElementAttrValToStringX((self),(pane),(pix),(name),(len),SLIM_CDATAFMT_CASE_PRESERVE,(ostr),SLIM_PANENODETOSTR_TYPE_OUTLINE)

#define TBrowser_PaneElementContentToStringByFocusTarget(self,pane,pix,ostr) TBrowser_PaneElementContentToStringX((self),(pane),(pix),(ostr),SLIM_PANENODETOSTR_TYPE_FOCUSTARGET)
#define TBrowser_PaneElementContentToStringByOutline(self,pane,pix,ostr) TBrowser_PaneElementContentToStringX((self),(pane),(pix),(ostr),SLIM_PANENODETOSTR_TYPE_OUTLINE)


/* life and death */

/* browser configuration */
#define TBrowser_SetSubstituteUnicodeProc(self, proc) ((self)->fCDATAFormatterClass.fSubstituteUnicode = (proc))

/* DOM0 settings */

#define TBrowser_SetSystemColorTable(self,in_table) ((self)->fPageDepotClass.fCSSParserClass.fSystemColorTable = (in_table))

/* window manipulation */

/* for TBrowser_WindowSetQueryRequestInclMask */
#define SLIM_BRWIN_QUERY_REQINCL_IMAGE			0x00000001
#define SLIM_BRWIN_QUERY_REQINCL_EXT_CSS		0x00000002
#define SLIM_BRWIN_QUERY_REQINCL_EXT_SCRIPT		0x00000004
#define SLIM_BRWIN_QUERY_REQINCL_NSP_STREAM		0x00000008
#define SLIM_BRWIN_QUERY_REQINCL_OBJECT			0x00000010
#define SLIM_BRWIN_QUERY_REQINCL_DOM			0x00000020

/* user action */
#define TBrowser_WindowSetLocation(self,window,url,by) (TBrowser_WindowSetLocationX((self),(window),(url),slim_nil,(by),SLIM_CHARSET_UNKNOWN))
#define TBrowser_WindowSetLocationWithReferer(self,window,url,referer,by) (TBrowser_WindowSetLocationX((self),(window),(url),(referer),(by),SLIM_CHARSET_UNKNOWN))

#define TBrowser_WindowDeselectPane(self,window) (TBrowser_WindowSelectPane((self),(window),slim_nil))

/* history */
#define TBrowser_WindowHistoryClearForward(self,win) TBrowser_WindowHistoryClear((self),(win),slim_false,slim_true)
#define TBrowser_WindowHistoryClearBackward(self,win) TBrowser_WindowHistoryClear((self),(win),slim_true,slim_false)
#define TBrowser_WindowHistoryClearAll(self,win) TBrowser_WindowHistoryClear((self),(win),slim_true,slim_true)


/* accessor */
#define TBrowser_VisitList(self) (&(self)->fBrowserWindowClass.fBrowserVisit)
#ifdef SLIM_CONFIG_USE_HTTP
#define TBrowser_Cache(self)		(&((self)->fHTTPChannelClass.fCache))
#define TBrowser_HTTPStreamClass(self)		(&((self)->fHTTPChannelClass.fStreamClass))
#define TBrowser_DNSClass(self)				(&((self)->fHTTPChannelClass.fStreamClass.fDNS))
#endif
#ifdef SLIM_CONFIG_USE_SSL
#define TBrowser_SSLClass(self)				((self)->fHTTPChannelClass.fStreamClass.fStreamPool.fSocketDesc.fSSLClass)
#endif
#define TBrowser_MIMEInfoClass(self)		(&((self)->fMIMEInfoClass))
#define TBrowser_URLSchemeInfoClass(self)	(&((self)->fURLSchemeInfoClass))
#define TBrowser_AWSInterface(self)			((self)->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])
#define TBrowser_AWSInterfaceX(self, dev)	((self)->fAWSInterface[(dev)])
#ifdef SLIM_CONFIG_USE_PLATE
#define TBrowser_PWSGlobalContext(self)		((TPWSGlobalContext *)((self)->fPlateGlobalContext))
#endif

/* UserContent */
#define TBrowser_UserContentClass(self) (&(self)->fUserContentClass)

/* Event */
#define TBrowser_WindowNotifyKeyPress(self, wnd, code, chara, modifier) TBrowser_WindowNotifyKeyPressWithParam(self, wnd, code, chara, modifier, slim_pix_nil)
#define TBrowser_WindowNotifyKeyRelease(self, wnd, code, chara, modifier) TBrowser_WindowNotifyKeyReleaseWithParam(self, wnd, code, chara, modifier, slim_pix_nil)
#define TBrowser_PageInputNotifyKeyPress(self, pane, pix, code, chara, modifier) TBrowser_PageInputNotifyKeyPressWithParam(self, pane, pix, code, chara, modifier, slim_pix_nil)
#define TBrowser_PageInputNotifyKeyRelease(self, pane, pix, code, chara, modifier) TBrowser_PageInputNotifyKeyReleaseWithParam(self, pane, pix, code, chara, modifier, slim_pix_nil)
#define TBrowser_OptionNotifyKeyPress(self, pane, pix, option_index, code, chara, modifier) TBrowser_OptionNotifyKeyPressWithParam(self, pane, pix, option_index, code, chara, modifier, slim_pix_nil)
#define TBrowser_OptionNotifyKeyRelease(self, pane, pix, option_index, code, chara, modifier) TBrowser_OptionNotifyKeyReleaseWithParam(self, pane, pix, option_index, code, chara, modifier, slim_pix_nil)
#define TBrowser_OptionNotifyMouseDown(self, pane, pix, option_index, x, y, button, modifier, detail) TBrowser_OptionNotifyMouseDownWithParam(self, pane, pix, option_index, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptionNotifyMouseUp(self, pane, pix, option_index, x, y, button, modifier, detail) TBrowser_OptionNotifyMouseUpWithParam(self, pane, pix, option_index, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptionNotifyMouseMove(self, pane, pix, option_index, x, y, modifier) TBrowser_OptionNotifyMouseMoveWithParam(self, pane, pix, option_index, x, y, modifier, slim_pix_nil)
#define TBrowser_OptionNotifyMouseWheel(self, pane, pix, option_index, x, y, modifier, wheel_delta, detail) TBrowser_OptionNotifyMouseWheelWithParam(self, pane, pix, option_index, x, y, modifier, wheel_delta, detail, slim_pix_nil)
#define TBrowser_OptionNotifyClick(self, pane, pix, option_index, x, y, button, modifier, detail) TBrowser_OptionNotifyClickWithParam(self, pane, pix, option_index, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptionNotifyDblClick(self, pane, pix, option_index, x, y, button, modifier) TBrowser_OptionNotifyDblClickWithParam(self, pane, pix, option_index, x, y, button, modifier, slim_pix_nil)
#define TBrowser_OptionNotifyContextMenu(self, pane, pix, option_index, x, y, button, modifier, detail) TBrowser_OptionNotifyContextMenuWithParam(self, pane, pix, option_index, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptGroupNotifyKeyPress(self, pane, pix, awsoptgroup, code, chara, modifier) TBrowser_OptGroupNotifyKeyPressWithParam(self, pane, pix, awsoptgroup, code, chara, modifier, slim_pix_nil)
#define TBrowser_OptGroupNotifyKeyRelease(self, pane, pix, awsoptgroup, code, chara, modifier) TBrowser_OptGroupNotifyKeyReleaseWithParam(self, pane, pix, awsoptgroup, code, chara, modifier, slim_pix_nil)
#define TBrowser_OptGroupNotifyMouseDown(self, pane, pix, awsoptgroup, x, y, button, modifier, detail) TBrowser_OptGroupNotifyMouseDownWithParam(self, pane, pix, awsoptgroup, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptGroupNotifyMouseUp(self, pane, pix, awsoptgroup, x, y, button, modifier, detail) TBrowser_OptGroupNotifyMouseUpWithParam(self, pane, pix, awsoptgroup, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptGroupNotifyMouseMove(self, pane, pix, awsoptgroup, x, y, modifier) TBrowser_OptGroupNotifyMouseMoveWithParam(self, pane, pix, awsoptgroup, x, y, modifier, slim_pix_nil)
#define TBrowser_OptGroupNotifyMouseWheel(self, pane, pix, awsoptgroup, x, y, modifier, wheel_delta, detail) TBrowser_OptGroupNotifyMouseWheelWithParam(self, pane, pix, awsoptgroup, x, y, modifier, wheel_delta, detail, slim_pix_nil)
#define TBrowser_OptGroupNotifyClick(self, pane, pix, awsoptgroup, x, y, button, modifier, detail) TBrowser_OptGroupNotifyClickWithParam(self, pane, pix, awsoptgroup, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_OptGroupNotifyDblClick(self, pane, pix, awsoptgroup, x, y, button, modifier) TBrowser_OptGroupNotifyDblClickWithParam(self, pane, pix, awsoptgroup, x, y, button, modifier, slim_pix_nil)
#define TBrowser_OptGroupNotifyContextMenu(self, pane, pix, awsoptgroup, x, y, button, modifier, detail) TBrowser_OptGroupNotifyContextMenuWithParam(self, pane, pix, awsoptgroup, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PaneNotifyMouseMove(self, pane, x, y, modifier) TBrowser_PaneNotifyMouseMoveWithParam(self, pane, x, y, modifier, slim_pix_nil)
#define TBrowser_PaneNotifyMouseDrag(self, pane, x, y, modifier) TBrowser_PaneNotifyMouseDragWithParam(self, pane, x, y, modifier, slim_pix_nil)
#define TBrowser_PaneNotifyMouseDown(self, pane, x, y, button, modifier, detail) TBrowser_PaneNotifyMouseDownWithParam(self, pane, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PaneNotifyMouseUp(self, pane, x, y, button, modifier, detail) TBrowser_PaneNotifyMouseUpWithParam(self, pane, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PaneNotifyMouseWheel(self, pane, x, y, modifier, wheel_delta, detail) TBrowser_PaneNotifyMouseWheelWithParam(self, pane, x, y, modifier, wheel_delta, detail, slim_pix_nil)
#define TBrowser_PaneNotifyClick(self, pane, x, y, button, modifier, detail) TBrowser_PaneNotifyClickWithParam(self, pane, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PaneNotifyDblClick(self, pane, x, y, button, modifier) TBrowser_PaneNotifyDblClickWithParam(self, pane, x, y, button, modifier, slim_pix_nil)
#define TBrowser_PaneNotifyContextMenu(self, pane, x, y, button, modifier, detail) TBrowser_PaneNotifyContextMenuWithParam(self, pane, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PageInputNotifyMouseDown(self, pane, pix, x, y, button, modifier, detail) TBrowser_PageInputNotifyMouseDownWithParam(self, pane, pix, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PageInputNotifyMouseUp(self, pane, pix, x, y, button, modifier, detail) TBrowser_PageInputNotifyMouseUpWithParam(self, pane, pix, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PageInputNotifyMouseMove(self, pane, pix, x, y, modifier) TBrowser_PageInputNotifyMouseMoveWithParam(self, pane, pix, x, y, modifier, slim_pix_nil)
#define TBrowser_PageInputNotifyMouseWheel(self, pane, pix, x, y, modifier, wheel_delta, detail) TBrowser_PageInputNotifyMouseWheelWithParam(self, pane, pix, x, y, modifier, wheel_delta, detail, slim_pix_nil)
#define TBrowser_PageInputNotifyClick(self, pane, pix, x, y, button, modifier, detail) TBrowser_PageInputNotifyClickWithParam(self, pane, pix, x, y, button, modifier, detail, slim_pix_nil)
#define TBrowser_PageInputNotifyDblClick(self, pane, pix, x, y, button, modifier) TBrowser_PageInputNotifyDblClickWithParam(self, pane, pix, x, y, button, modifier, slim_pix_nil)
#define TBrowser_PageInputNotifyContextMenu(self, pane, pix, x, y, button, modifier, detail) TBrowser_PageInputNotifyContextMenuWithParam(self, pane, pix, x, y, button, modifier, detail, slim_pix_nil)

SLIM_END_C_LINKAGE

#endif
