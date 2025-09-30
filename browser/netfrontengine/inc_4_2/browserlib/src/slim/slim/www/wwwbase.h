/*
	wwwbase.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WWWBASE_H
#define SLIM_WWW_WWWBASE_H

SLIM_BEGIN_C_LINKAGE

/*                     */
/* forward declaration */
/*                     */

typedef struct TBrowser_ TBrowser;
typedef struct TBrowserWindow_ TBrowserWindow;
typedef struct TViewerWindow_ TViewerWindow;
typedef struct TBrowserPane_ TBrowserPane;
typedef struct TBrowserHistory_ TBrowserHistory;
typedef struct TPageMaker_ TPageMaker;
typedef struct TPageEditor_ TPageEditor;
typedef struct TNetDocChain_ TNetDocChain;
typedef struct TNetDoc_ TNetDoc;
typedef struct TContentParser_ TContentParser;
typedef union TContentParserStore_ TContentParserStore;
typedef struct TCSSParser_ TCSSParser;
typedef struct TCSSPropInfo_ TCSSPropInfo;
typedef struct TPageDepot_ TPageDepot;
typedef struct TPageInputValue_ TPageInputValue;
typedef struct TPageDepotScriptEngine_ TPageDepotScriptEngine;
typedef struct TPageDepotScriptEngineClass_ TPageDepotScriptEngineClass;
typedef struct TNetDocProcessorClass_ TNetDocProcessorClass;
typedef struct TFrameSetSchema_ TFrameSetSchema;
typedef struct TContentHandlerClass_ TContentHandlerClass;
typedef struct TBrowserCommand_ TBrowserCommand;
typedef union TBrowserReply_ TBrowserReply;
typedef slim_opaque TSavedPageDataID;
typedef struct TPageSaveCache_ TPageSaveCache;
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
typedef struct TPaneSessionHistory_ TPaneSessionHistory;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
/*
 * InvokerInfo
 */

struct TInvokerInfo_ {
	slim_short fInvoker;
	slim_short fOriginalInvoker;
	slim_int fInvokerExInfo;
	slim_int fOriginalInvokerExInfo;
	slim_opaque fRequester;	/* private */
	slim_int fInvokerCount;
};
typedef struct TInvokerInfo_ TInvokerInfo;

enum {
	SLIM_INVOKER_NOT_SCRIPT = 0,
	SLIM_INVOKER_SCRIPT_ELEMENT,
	SLIM_INVOKER_SCRIPT_DEFER,
	SLIM_INVOKER_SCRIPT_URL_SCHEME,
	SLIM_INVOKER_SCRIPT_EVENT_HANDLER,
	SLIM_INVOKER_SCRIPT_TIMER,
	SLIM_INVOKER_SCRIPT_USER,
	SLIM_INVOKER_enums
};

/*
 * BrowserWindowProgressInfo
 */
typedef struct TBrowserWindowProgressInfo_ TBrowserWindowProgressInfo;
typedef TBrowserWindowProgressInfo TBrowserProgressInfo; /* obsolete */

#define SLIM_BRWINPROGINFO_CONTENT_DONE		0x0001
#define SLIM_BRWINPROGINFO_PAGEMAKE_DONE	0x0002
#define SLIM_BRWINPROGINFO_INCLUDECONTENT_DONE	0x0004
#define SLIM_BRWINPROGINFO_PAGE_DONE	(SLIM_BRWINPROGINFO_CONTENT_DONE |\
	SLIM_BRWINPROGINFO_PAGEMAKE_DONE |\
	SLIM_BRWINPROGINFO_INCLUDECONTENT_DONE)

/* obsolete */
#define SLIM_BROWSER_CONTENT_DONE		SLIM_BRWINPROGINFO_CONTENT_DONE
#define SLIM_BROWSER_PAGEMAKE_DONE		SLIM_BRWINPROGINFO_PAGEMAKE_DONE
#define SLIM_BROWSER_INCLUDECONTENT_DONE	SLIM_BRWINPROGINFO_INCLUDECONTENT_DONE
#define SLIM_BROWSER_PAGE_DONE		SLIM_BRWINPROGINFO_PAGE_DONE

struct TBrowserWindowProgressInfo_ {
	slim_int fDoneFlag;
	/* request */
	slim_int fTotalRequestLength;
	slim_int fTotalRequestSent;

	/* Contents whose Content-Length is specified */
	slim_int fContents;
	slim_int fTotalCurrentLength;
	slim_int fTotalContentLength;

	/* Contents whose Content-Length is not specified */
	slim_int fUnknownContents;
	slim_int fUnknownCurrentLength;

	slim_int fPercent;
};

SLIM_END_C_LINKAGE

#endif
