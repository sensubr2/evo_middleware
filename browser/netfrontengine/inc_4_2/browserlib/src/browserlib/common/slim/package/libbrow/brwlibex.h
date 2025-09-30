/*
	pgthmbnl.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_BLIBEX_H
#define SLIM_BLIBEX_H

#include <slim/slim.h>
#include <slim/package/libbrow/brwlib.h>
#include <slim/package/libbrow/pgthmbnl.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_PAGE_THUMBNAIL_BLIBEX

/* BrowserLib Extensions */

/**
 * Gets a WWW image class instance.
 *
 * @param  self  Browser library instance
 *
 * @return  WWW image class instance
 */
SLIM_API TWWWImageClass *TBrowserLib_Ex_WWWImageClass(TBrowserLib *self);

/**
 * Creates a page thumbnail image of a specified browser window.
 *
 * @param       self            Browser library instance
 * @param[in]   in_window       Target browser window
 * @param[in]   in_width        Width of image to be created (dots)
 * @param[in]   in_height       Height of image to be created (dots)
 * @param[in]   in_whole_image  Whether to create thumbnail for the entire page
 * @param[out]  out_thumbnail   Page thumbnail instance
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_INVAL    Invalid arguments
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * You has to initialize out_thumbnail by TPageThumbnail_Initialize(). Once it is initialized,
 * you can reuse it and can call again this API with the same page thumbnail instance. This API set
 * a new image data to out_thumbnail->fImage. Therefore, you can not refer the previous image data
 * after calling this API with the same page thumbnail instance.
 *
 * When the page thumbnail instance becomes useless, caller has to call TPageThumbnail_Finalize()
 * to finalize the page thumbnail instance.
 */
SLIM_API slim_int TBrowserLib_Ex_CreatePageThumbnail(TBrowserLib *self, TBrowserWindow *in_window,
	slim_int in_width, slim_int in_height, slim_bool in_whole_image, TPageThumbnail *out_thumbnail);

#endif /* SLIM_CONFIG_USE_PAGE_THUMBNAIL_BLIBEX */

SLIM_END_C_LINKAGE

#endif /* SLIM_BLIBEX_H */
/* newline added for ST20 toolchain compatibility */

