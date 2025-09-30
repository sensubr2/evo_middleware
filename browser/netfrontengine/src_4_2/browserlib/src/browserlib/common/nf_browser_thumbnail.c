/*
	nf_browser_thumbnail.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  nf_browser_thumbnail.c
 * @brief Browser Thumbnail Helper API
 */
#include <slim/libwww.h>
#include <slim/package/libbrow/brwthumb.h>

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef  SLIM_CONFIG_USE_OFFSCREEN

static slim_int
TPWSContext_OffscreenColorType(TPWSContext *self)
{
	TPL *pl;
	pl = (TPL *)self->fImplementation;
	return pl->fOffScreenClass.fBase.fColorType;
}

static slim_bool
TBrowserPane_DocumentRect(TBrowserPane *self, TRect *out_rect)
{
	TPageLayout *layout;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_rect != slim_nil);
	if (self == slim_nil || out_rect == slim_nil)
		return slim_false;

	layout = &self->fPageLayout;
	if (TBrowserPane_IsFrameSet(self)) {
		TRect_SetXYWH(out_rect, 0, 0, layout->fViewPortWidth, layout->fViewPortHeight);
	} else {
		TRect_SetXYWH(out_rect, 0, 0, layout->fDocumentWidth, layout->fDocumentHeight);
	}

	return slim_true;
}


SLIM_API slim_bool
TPageThumbnailCreator_Initialize(TPageThumbnailCreator *self, TBrowser *in_browser)
{
	SLIM_ASSERT(in_browser != slim_nil);
	if(in_browser == slim_nil)
		return slim_false;

	slim_memset(self, 0, sizeof(TPageThumbnailCreator));
	self->fBrowser = in_browser;

	return slim_true;
}

SLIM_API void
TPageThumbnailCreator_Finalize(TPageThumbnailCreator *self)
{
	slim_memset(self, 0, sizeof(TPageThumbnailCreator));
}

static void
TPageThumbnailCreator_CopyPixelMap(TPageThumbnailCreator *self, TOffScreenCookie *in_cookie)
{
	slim_int lines, offset, pixelbytes, rowbytes;
	slim_int y;
	slim_byte *dst;
	slim_byte *pixel;

	switch(in_cookie->fColorType) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGB16:
		pixelbytes = self->fPixelMap.fPixelMapClass->fBytesPerPixel;
		rowbytes = self->fPixelMap.fRowBytes;
		y = 0;
		dst = TWWWPixelMap_LockPixel(&self->fPixelMap, slim_nil, slim_nil);
		while ((pixel = (slim_byte *)TOffScreenCookie_GetNextBlock(in_cookie, &lines, &offset)) != slim_nil){
			while (lines--){
				slim_memcpy(dst, pixel, offset * pixelbytes);
				y++;
				pixel = pixel + (offset * pixelbytes);
				dst += rowbytes;
			}
		}
		TWWWPixelMap_UnlockPixel(&self->fPixelMap);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

SLIM_API slim_int
TPageThumbnailCreator_CreatePixelMap(TPageThumbnailCreator *self, TBrowserWindow *in_window, TRect *in_rect, slim_int in_thumbnail_width, slim_int in_thumbnail_height, TAWSDrawContext in_dc, TWWWPixelMap *out_pixmap)
{
	TBrowserPane *target_pane;
	TPWSContext *ctx;
	TOffScreenCookie cookie;
	TRect doc_rect, paint_rect;
	slim_bool is_whole_image = slim_false;
	slim_int org_top, org_left;

	ctx = TBrowserWindow_GetPWSContext(in_window);
	target_pane = TBrowserWindow_SelectedPane(in_window);
	if (slim_nil == target_pane) {
		target_pane = TBrowserWindow_RootPane(in_window);
	}
	TBrowserPane_DocumentRect(target_pane, &doc_rect);

	if(TRect_IsEmpty(in_rect)){
		is_whole_image = slim_true;
	}

	self->fThumbnailWidth = in_thumbnail_width;
	self->fThumbnailHeight = in_thumbnail_height;
	TRect_SetRect(&self->fScreenRect, in_rect);

	/* prepare PixelMap */
	TWWWPixelMap_Initialize(&self->fPixelMap, &self->fBrowser->fPageDepotClass.fWWWPixelMapClassPool); /* Initialize never fails */
	TWWWPixelMap_SetType(&self->fPixelMap, TPWSContext_OffscreenColorType(ctx));
	TWWWPixelMap_SetSize(&self->fPixelMap, in_thumbnail_width, in_thumbnail_height);
	if (!TWWWPixelMap_AllocPixels(&self->fPixelMap)) {
		goto error_pixmap_alloc;
	}

	/* prepare Offscreen */
	self->fOffscreen = TPWSContext_NewOffScreen(ctx, self->fThumbnailWidth, self->fThumbnailHeight);
	if(self->fOffscreen == slim_nil)
		goto error_offscreen;
	if (is_whole_image) {
		TPWSOffScreen_SetVirtualSize(self->fOffscreen, doc_rect.fWidth, doc_rect.fHeight);
	} else {
		TPWSOffScreen_SetVirtualSize(self->fOffscreen, self->fScreenRect.fWidth, self->fScreenRect.fHeight);
	}
	TPWSOffScreen_Clear(self->fOffscreen, SLIM_COLOR_TRANSPARENT);

	/* create thumbnail */
	TPWSOffScreen_SetExclusive(self->fOffscreen, slim_true);
	TPWSOffScreen_Start(self->fOffscreen);

	org_top = target_pane->fPageLayout.fDisplayTop;
	org_left = target_pane->fPageLayout.fDisplayLeft;
	if (is_whole_image) {
		TRect_SetRect(&paint_rect, &doc_rect);
		TPageLayout_ScrollToX(&target_pane->fPageLayout, 0, 0, slim_false);
	} else {
		TRect_SetRect(&paint_rect, &self->fScreenRect);
		TRect_Offset0(&paint_rect);
		TPageLayout_ScrollToX(&target_pane->fPageLayout, self->fScreenRect.fX, self->fScreenRect.fY, slim_false);
	}
	TPWSContext_SetVirtualVisibleRect(ctx, &paint_rect);

	PWSSetClipRect(TBrowserPane_AWSPane(target_pane), in_dc, &paint_rect);
	TBrowser_PanePaintByOriginalCoordinate(self->fBrowser, target_pane, in_dc, &paint_rect);

	TPWSOffScreen_Stop(self->fOffscreen);
	TPWSContext_UnsetVirtualVisibleRect(ctx);
	TPWSOffScreen_SetExclusive(self->fOffscreen, slim_false);

	if (org_top != target_pane->fPageLayout.fDisplayTop || org_left != target_pane->fPageLayout.fDisplayLeft)
		TPageLayout_ScrollToX(&target_pane->fPageLayout,org_left, org_top, slim_false);

	/* copy out */
	TPWSOffScreen_LockAll(self->fOffscreen, &cookie);
	TPageThumbnailCreator_CopyPixelMap(self, &cookie);
	TPWSOffScreen_UnlockAll(self->fOffscreen, &cookie);

	/* Tidy */
	TPWSOffScreen_Delete(self->fOffscreen);
	self->fOffscreen = slim_nil;

	/* output */
	if(out_pixmap != slim_nil){
		slim_memcpy(out_pixmap, &self->fPixelMap, sizeof(TWWWPixelMap));
	}
	
	return SLIM_E_OK;

 error_offscreen:
 error_pixmap_alloc:
	TWWWPixelMap_Finalize(&self->fPixelMap);
	return SLIM_E_NOMEM;
}

#endif /* SLIM_CONFIG_USE_OFFSCREEN */
#endif /* SLIM_CONFIG_USE_PLATE */
