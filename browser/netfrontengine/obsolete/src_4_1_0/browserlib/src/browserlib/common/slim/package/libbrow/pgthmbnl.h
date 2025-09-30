/*
	pgthmbnl.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   pgthmbnl.h
 * @brief  The page thumbnail module
 */

#ifndef SLIM_BLIBEX_PGTHMBNL_H
#define SLIM_BLIBEX_PGTHMBNL_H

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

/* Page Thumbnial */

enum {
	/*
	 * Don't change following value.
	 * Because the value assigned to symbol is written out to DAT file.
	 */
	SLIM_PGTHMBNL_FORMAT_RAW = 0,	/**< RAW pixel map data (not implemented, yet) */
	SLIM_PGTHMBNL_FORMAT_PNG = 1,	/**< PNG format */
	SLIM_PGTHMBNL_FORMATS
};

/**
 * Page thumbnail instance.
 *
 * You can use a page thumbnail instance to add thumbnail data into a page thumbnail cache, and to
 * get thumbnail data from the cache.
 *
 * TWWWImage instance is set to fImage member variable by TPageThumbnail_Initialize(). You don't
 * have to delete it by TWWWImage_Delete() and modify it by methods of TWWWImages. This member
 * variable is read-only.
 *
 * fFormat member variable has a image data format which is used when writing thumbnail data to DAT
 * file. Currently, we only support PNG format. SLIM_PGTHMBNL_FORMAT_PNG is set to the variable by
 * TPageThumbnail_Initialize(). Don't change its value.
 */
struct TPageThumbnail_ {
	slim_int fFormat;	/**< Image data format (SLIM_PGTHMBNL_FORMAT_XXX) */
	TWWWImage fImage;	/**< Page thumbnail image */
	slim_handle fData;	/**< Encoded image data */
	slim_int fDataSize;	/**< Bytes of fData */
};
typedef struct TPageThumbnail_ TPageThumbnail;

/**
 * Initializes a page thumbnail instance.
 *
 * @param      self            Page thumbnail instance
 * @param[in]  in_image_class  Image class
 *
 * @retval  slim_true   Successful
 * @retval  slim_false  Failure
 *
 * You have to pass TWWWImageClass instance to this API. To get TWWWImageClass instance, you can use
 * TBrowserLib_Ex_WWWImageClass().
 *
 * This API set newly created TWWWImage instance to fImage. Don't delete the TWWWImage instance
 * assigned to fImage and modify it by methods of TWWWImage. TPageThumbnail::fImage is read-only
 * member variable.
 *
 * When the page thumbnail instance becomes useless, you have to call TPageThumbnail_Finalize() to
 * finalize the instance.
 */
SLIM_API slim_bool TPageThumbnail_Initialize(TPageThumbnail *self, TWWWImageClass *in_image_class);

/**
 * Finalizes a page thumbnail instance.
 *
 * @param  self  Page thumbnail instance
 *
 * @return  None
 */
SLIM_API void TPageThumbnail_Finalize(TPageThumbnail *self);


/* Page Thumbnail Cache */

/**
 * Page thumbnail cache instance.
 *
 * Page thumbnail cache instance manages page thumbnail data. The instance provide functions to
 * store thumbnail data with page URL, and to search it by URL.
 */
typedef struct iTPageThumbnailCache_ **TPageThumbnailCache;

/**
 * Page thumbnail maker.
 *
 * Page thumbnail maker creates a page thumbnail of a browser window according to registered task
 * settings automatically.
 */
typedef struct iTPageThumbnailMaker_ **TPageThumbnailMaker;

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
typedef TAWSDrawContext(*TAWSPane_GetPageThumbnailDrawContextProc)(TAWSPane in_pane, TRect *in_r);
typedef void (*TAWSPane_ReleasePageThumbnailDrawContextProc)(TAWSPane in_pane, TAWSDrawContext in_dc);
#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_BLIBEX_PGTHMBNL_H */
