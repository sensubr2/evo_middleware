/*
	tinyhtml.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_TINYHTML_H_PRIVATE
#define SLIM_WWW_TINYHTML_H_PRIVATE

#include <slim/private/www/html.h>

SLIM_BEGIN_C_LINKAGE

/*--------------------
	TinyHTML Schema
 --------------------*/



/*-----------------------
	HTML URL Extractor
 -----------------------*/


#define HTMLURLExtractor_SetFlag(in_class, flag, set)	\
	((in_class)->fFlag = ((set) ? (in_class)->fFlag | (flag) : (in_class)->fFlag & ~(flag)))


/*-------------------------------
	HTML Inclusion Pre-Fetcher
 -------------------------------*/



/*--------------------
	TinyHTML Parser
 --------------------*/


#define TinyHTMLParser_SetAltTextLimit(in_class, limit)		((in_class)->fAltTextLimit = (limit))
#define TinyHTMLParser_SetSrcTextLimit(in_class, limit)		((in_class)->fSrcTextLimit = (limit))


/*---------------------
	RapidHTML Parser
 ---------------------*/
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING


#endif


/*-------------------------------------------
	TPageDepot/TBrowserPane/TBrowserWindow
 -------------------------------------------*/
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
#define TBrowserWindow_CanChangeBrowsingMode(self)	\
	(((self)->fWindowFlag & SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE) != 0)
#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_WWW_TINYHTML_H_PRIVATE */
