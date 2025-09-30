/*
	history.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_HISTORY_H
#define SLIM_WWW_HISTORY_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_LOOM
#include <slim/private/basis/string_utf16.h>
#endif

/*					*/
/* Configuration	*/
/*					*/
#define SLIM_CONFIG_HISTORY_MAX_ENTRIES	10
#define SLIM_CONFIG_HISTORY_MAX_INPUT_PER_PAGE -1 /* no limit */
#define SLIM_CONFIG_HISTORY_CACHE_MODE SLIM_CONTENT_CACHE_CACHEFIRST
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_HISTORY_DEBUG
#endif

struct THistoryRequestInfo_ {
	TBrowserPane *fPane;
	slim_pix fCachePix;
	slim_int fRequestFlag;
};
typedef struct THistoryRequestInfo_ THistoryRequestInfo;

typedef slim_pix (*BrowserHistory_RemoveEntryProc)(TBrowserHistory *self, slim_pix in_pix);
typedef slim_bool (*BrowserHistory_DoBackForwProc)(TBrowserHistory *self, slim_int in_n, slim_int in_requets, THistoryRequestInfo *in_info_list, TInvokerInfo *in_invoker_info);
typedef void (*BrowserHistory_AddProc)(TBrowserHistory *self, TBrowserPane *in_pane);
typedef void (*BrowserHistory_UpdateProc)(TBrowserHistory *self, TBrowserPane *in_pane, TContentRequest *in_req);

struct TBrowserHistoryClass_ {
	slim_int fMaxEntries;
	slim_int fMaxInputHistoryPerPage;
	slim_int fCacheMode;
	void (*fNotifyProc)(TBrowserHistory *in_history, slim_int in_type);	/* callback procedure 			*/
	/* virtual method */
	BrowserHistory_RemoveEntryProc fRemoveEntry;
	BrowserHistory_DoBackForwProc fDoBackForw;
	BrowserHistory_AddProc fAdd;
	BrowserHistory_UpdateProc fUpdate;

	slim_int fMaxMultiContents;
};
typedef struct TBrowserHistoryClass_ TBrowserHistoryClass;

#define SLIM_BRHISTORY_DONOT_KEEP_CURRENTENTRY	0x00000001
#define SLIM_BRHISTORY_DISABLE_BACKFORW			0x00000002
#define SLIM_BRHISTORY_QUERYING	0x00000004
#define SLIM_BRHISTORY_SERIALIZING	0x00000008
#define SLIM_BRHISTORY_DESERIALIZING	0x00000010
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
#define SLIM_BRHISTORY_SESSIONHISTORY	0x00000020
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#define SLIM_BRHISTORY_SERIALIZATION_MASK	(SLIM_BRHISTORY_SERIALIZING|SLIM_BRHISTORY_DESERIALIZING)

struct TBrowserHistory_ {
	TBrowserHistoryClass *fClass;
	TBrowser *fBrowser;
	TBrowserWindow *fBrowserWindow;
	TVarBag fVarBag;
	slim_pix fHeadEntry;
	slim_pix fCurrentEntry;
	slim_int fLength;
	slim_int fFlag;
	slim_pix fRequestingEntry;
	slim_int fRequestingEntryDiff;
	slim_int fNumOfMultiContents;
	slim_pix fHeadMultiContentHolder;
};

#define SLIM_BRHISTORY_ENTRY_TOBEREMOVED	0x00000001

struct THistoryEntry_ {
	slim_pix fNext;			/* pix of next history entry						*/
	slim_pix fPrev;			/* pix of previous history entry					*/
	TURLString fURL;		/* URL of root document								*/
	slim_int fURLCharSet;
	TFixedString fFragment;
	slim_int fFragmentCharSet;
	TString fTitle;			/* window title string								*/
	slim_int fCharSet;		/* charset of title string							*/
	slim_bool fCurrent;		/* current or not									*/
	slim_pix fDiffPaneNode;	/* pane node under which diff node will be replaced */
	slim_pix fPaneNode;		/* root node (current), diff pane node				*/
	slim_int fFlag;			/* SLIM_BRHISTORY_ENTRY_XXX							*/
};
typedef struct THistoryEntry_ THistoryEntry;

#define	SLIM_BROWSER_HISTORY_NODE_PANE					0x0001	/* pane or content 		*/
#define SLIM_BROWSER_HISTORY_NODE_CURRENT				0x0002	/* current or history	*/
#define SLIM_BROWSER_HISTORY_NODE_FRAME_PARENT			0x0004
#define SLIM_BROWSER_HISTORY_NODE_DONOTKEEP				0x0008
#define SLIM_BROWSER_HISTORY_NODE_KEEP_FORWARDENTRIES	0x0010
#define SLIM_BROWSER_HISTORY_NODE_VALID_PASSWORD		0x0020

#define SLIM_BROWSER_HISTORY_NODE_PANEMASK	(SLIM_BROWSER_HISTORY_NODE_DONOTKEEP | SLIM_BROWSER_HISTORY_NODE_KEEP_FORWARDENTRIES)
#define SLIM_BROWSER_HISTORY_NODE_TOBE_REPLACED	(SLIM_BROWSER_HISTORY_NODE_DONOTKEEP | SLIM_BROWSER_HISTORY_NODE_KEEP_FORWARDENTRIES)

struct THistoryNodeBase_ {
	slim_int fFlag;
};
typedef struct THistoryNodeBase_ THistoryNodeBase;

struct THistoryNodePane_ {
	THistoryNodeBase fBase;
	TBrowserPane *fPane;			/* pointer to pane						*/
	slim_pix fFirstChild;			/* pix of first child pane				*/
	slim_pix fContent;				/* pix of content node					*/
	slim_pix fNextSibling;			/* pix of next sibling pane				*/
	TFixedString fNameStr;			/* attribute string of name of frame	*/
#ifdef SLIM_CONFIG_LOOM
	TSharedStringUTF16 fNameStrUTF16;	/* attribute string of name of frame in UTF-16 */
#endif
	slim_int fMarginWidth;			/* attribute margin width of frame		*/
	slim_int fMarginHeight;			/* attribute margin height of frame		*/
	slim_int fScrolling;			/* attribute scrolling of frame			*/
	slim_pix fPaneLocalParams;		/* pix of TBrowser::fDataArena */
#ifdef SLIM_CONFIG_USE_TINYHTML
	slim_int fBrowsingMode;
#endif
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	TPaneSessionHistory *fSessionHistoryInfo;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
};
typedef struct THistoryNodePane_ THistoryNodePane;

struct THistoryNodeContent_ {
	THistoryNodeBase fBase;
	slim_int fMethod;				/* method of URL					*/
	slim_int fByFlag;
	TURLString fURL;				/* URL of content					*/
	slim_int fURLCharSet;
	TFixedString fFragment;
	slim_int fFragmentCharSet;
	TURLString fReferer;		  	/* referer of content				*/
	slim_int fFocusedTargetIndex;	/* index of focused event target	*/
	TPostData fPostData;				/* post data						*/
	slim_int fDisplayTop;			/* top position						*/
	slim_int fDisplayLeft;			/* left position					*/
	slim_pix fFormData;				/* form data (list)					*/
	TMultiContentReviver fMultiContentReviver;
};
typedef struct THistoryNodeContent_ THistoryNodeContent;

struct THistoryFormValue_ {
	slim_pix fInput;
	slim_pix fNext;
};
typedef struct THistoryFormValue_ THistoryFormValue;

struct THistoryInputValue_ {
	slim_int fInputType;
	union {
		struct {
			TString fText;
			slim_int fCharset;
		} fText;
		slim_bool fChecked;
		slim_pix fOption;
	} u;
	slim_pix fNext;
};
typedef struct THistoryInputValue_ THistoryInputValue;

struct THistoryOptionValue_ {
	slim_bool fSelected;
	slim_pix fNext;
};
typedef struct THistoryOptionValue_ THistoryOptionValue;

SLIM_END_C_LINKAGE

#endif
