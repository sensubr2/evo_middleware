/*
	tinyhtml.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_TINYHTML_H
#define SLIM_WWW_TINYHTML_H

#include <slim/www/html.h>

SLIM_BEGIN_C_LINKAGE

/*--------------------
	TinyHTML Parser
 --------------------*/

struct TTinyHTMLParserClass_ {
	TTextHTMLParserClass fBase;
	slim_int fAltTextLimit;
	slim_int fSrcTextLimit;
	THTMLURLExtractorClass fURLExtractorClass;
};
typedef struct TTinyHTMLParserClass_ TTinyHTMLParserClass;

struct TTinyHTMLParser_ {
	TTextHTMLParser fBase;
	THTMLInclPreFetcher fInclPreFetcher;
};
typedef struct TTinyHTMLParser_ TTinyHTMLParser;


/*----------------------
	HybridHTML Parser
 ----------------------*/

typedef slim_int (*HybridHTMLParserSelectBrowsingModeProc)(TBrowserPane *in_pane);
typedef slim_bool (*HybridHTMLParserCheckChangeBrowsingModeProc)(TPageDepot *in_depot);

struct THybridHTMLParserClass_ {
	TContentParserClass fBase;
	TTextHTMLParserClass *fTextHTMLParserClass;
	TTinyHTMLParserClass *fTinyHTMLParserClass;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	HybridHTMLParserSelectBrowsingModeProc fSelectBrowsingModeProc;
	HybridHTMLParserCheckChangeBrowsingModeProc fCheckChangeBrowsingModeProc;
#endif
};
typedef struct THybridHTMLParserClass_ THybridHTMLParserClass;


/*-----------------------------------------
	TBrowser/TBrowserWindow/TBrowserPane
 -----------------------------------------*/

#define TBrowser_BrowsingMode(self)				((self)->fBrowsingMode)
#define TBrowser_TinyHTMLParserClass(self)		(&(self)->fTinyHTMLParserClass)
#define TBrowser_HybridHTMLParserClass(self)	(&(self)->fHybridHTMLParserClass)
#define TBrowserWindow_BrowsingMode(self)		((self)->fBrowsingMode)
#define TBrowserPane_BrowsingMode(self)			((self)->fBrowsingMode)

SLIM_END_C_LINKAGE

#endif /* SLIM_WWW_TINYHTML_H */
