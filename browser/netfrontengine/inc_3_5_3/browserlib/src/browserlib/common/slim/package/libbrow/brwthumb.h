/*
	brwthumb.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwthumb.h
 * @brief Browser Thumbnail Helper API Header
 */
#ifndef __BRWTHUMB_H__
#define __BRWTHUMB_H__

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef  SLIM_CONFIG_USE_OFFSCREEN

SLIM_BEGIN_C_LINKAGE

struct TPageThumbnailCreator_ {
	TBrowser *fBrowser;
	TBrowserWindow *fWindow;
	TRect fScreenRect;
	slim_int fThumbnailWidth;
	slim_int fThumbnailHeight;
	TPWSOffScreen fOffscreen;
	TWWWPixelMap fPixelMap;
};
typedef struct TPageThumbnailCreator_ TPageThumbnailCreator;

SLIM_API slim_bool TPageThumbnailCreator_Initialize(TPageThumbnailCreator *self, TBrowser *in_browser);
SLIM_API void TPageThumbnailCreator_Finalize(TPageThumbnailCreator *self);

SLIM_API slim_int TPageThumbnailCreator_CreatePixelMap(TPageThumbnailCreator *self, TBrowserWindow *in_window, TRect *in_rect, slim_int in_thumbnail_width, slim_int in_thumbnail_height, TAWSDrawContext in_dc, TWWWPixelMap *out_pixmap);

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_OFFSCREEN */
#endif /* SLIM_CONFIG_USE_PLATE */
#endif /* __BRWTHUMB_H__ */
