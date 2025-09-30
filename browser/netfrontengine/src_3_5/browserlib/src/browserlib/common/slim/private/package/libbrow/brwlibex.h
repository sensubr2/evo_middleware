/*
	pgthmbnl.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_BLIBEX_H_PRIVATE
#define SLIM_BLIBEX_H_PRIVATE

#include <slim/package/libbrow/brwlibex.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_PAGE_THUMBNAIL_BLIBEX

/* BrowserLib Extensions */

/**
 * Attaches a page thumbnail maker instance to a browser library instance.
 *
 * @param          self      Browser library instance
 * @param[in,out]  in_maker  Page thumbnail maker instance
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_INVAL    Already bound
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 */
slim_int TBrowserLib_Ex_AttachPageThumbnailMaker(TBrowserLib *self, TPageThumbnailMaker in_maker);

/**
 * Detaches a page thumbnail maker instance from a browser library instance.
 *
 * @param          self      Browser library instance
 * @param[in,out]  in_maker  Page thumbnail maker instance
 *
 * @return  None
 */
void TBrowserLib_Ex_DetachPageThumbnailMaker(TBrowserLib *self, TPageThumbnailMaker in_maker);

#endif /* SLIM_CONFIG_USE_PAGE_THUMBNAIL_BLIBEX */

SLIM_END_C_LINKAGE

#endif /* SLIM_BLIBEX_H_PRIVATE */