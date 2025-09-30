/*
	slim_depot_canvas.c
	Copyright(c) 2007-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_CANVAS
#include <slim/private/www/canvas.h>
#ifdef SLIM_CONFIG_USE_WEBGL
#include <slim/webgl/webgl_peer.h>
#endif
/* config */

/* variable */

/* function */
slim_int
TPageDepot_NewWWWCanvas(TPageDepot *self, slim_pix in_page_canvas_pix)
{
	slim_int pixmap_type;
	TWWWCanvas canvas;
	TPageCanvas *page_canvas;

	/* convert to system's pixelmap type */
	pixmap_type = self->fClass->fWWWImageClass.fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType;

	canvas = WWWCanvas_New(self->fPane, pixmap_type);

	if (!canvas) {
		return SLIM_E_NOMEM;
	}

	page_canvas = TPageDepot_LocateItem(self, in_page_canvas_pix);
	page_canvas->fCanvas = canvas;
	/* initialize WWWCanvas's dimension */
	page_canvas->fWidth = -1;
	page_canvas->fHeight = -1;
	TPageDepot_UnlocateItem(self, in_page_canvas_pix);

	return SLIM_E_OK;
}

void
TPageDepot_DeleteWWWCanvas(TPageDepot *self, slim_pix in_page_canvas_pix)
{
	TPageCanvas *page_canvas;
	TWWWCanvas canvas;

	page_canvas = TPageDepot_LocateItem(self, in_page_canvas_pix);
	canvas = page_canvas->fCanvas;
	page_canvas->fCanvas = slim_nil;
	page_canvas->fWidth = -1;
	page_canvas->fHeight = -1;
	TPageDepot_UnlocateItem(self, in_page_canvas_pix);
	if (canvas) {
		TWWWCanvas_Delete(canvas);
	}
}

slim_pix
TPageDepot_NewPageCanvas(TPageDepot *self)
{
	slim_pix pix;

	pix = TPageDepot_NewItem(self, sizeof(TPageCanvas));
	if (pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	TPageDepot_ChainChildLast(self, self->fPageCanvasList, pix);

	return pix;
}

void
TPageDepot_DeletePageCanvas(TPageDepot *self, slim_pix in_page_canvas_pix)
{
	TPageCanvas *page_canvas;

	page_canvas = TPageDepot_LockItem(self, in_page_canvas_pix);
	if (page_canvas->fCanvas) {
		TWWWCanvas_Delete(page_canvas->fCanvas);
	}
	TPageDepot_UnlockItem(self, in_page_canvas_pix);

	/* remove the PageCanvas from the PageCanvas list */
	TPageDepot_RemoveItem(self, in_page_canvas_pix);
}

slim_bool
TPageDepot_SetCanvasSize(TPageDepot *self, slim_pix in_page_canvas_pix, slim_int in_width, slim_int in_height)
{
	slim_int crisis_type, err;
	TPageCanvas *page_canvas;
	TWWWCanvas canvas;
	iTWWWCanvas *icanvas;
#ifdef SLIM_CONFIG_USE_WEBGL
	TWEBGLinstanceID *iWebGLInstanceID=slim_nil;
#endif
	page_canvas = TPageDepot_LockItem(self, in_page_canvas_pix);	
	canvas=page_canvas->fCanvas;

	icanvas = TWWWCanvas_Lock(canvas);
#ifdef SLIM_CONFIG_USE_WEBGL
	if(icanvas->fwebGLid)
		iWebGLInstanceID = slim_handle_lock(icanvas->fwebGLid);
#endif
	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	err = TWWWCanvas_SetSize(canvas, in_width, in_height);
#ifdef SLIM_CONFIG_USE_WEBGL
	if(iWebGLInstanceID){
		iWebGLInstanceID->fwidth=in_width;
		iWebGLInstanceID->fheight=in_height;
#ifdef WEBGL_RTT
		iWebGLInstanceID->fneedResize=slim_true;
#endif
	}
	if(icanvas->fwebGLid)
		slim_handle_unlock(icanvas->fwebGLid);
#endif
		
	TWWWCanvas_Unlock(canvas);
	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
		
	if (err != SLIM_E_OK) {
		/* clean up WWWCanvas */
		page_canvas->fWidth = -1;
		page_canvas->fHeight = -1;
		TPageDepot_UnlockItem(self, in_page_canvas_pix);
		TPageDepot_DeleteWWWCanvas(self, in_page_canvas_pix);
		return slim_false;
	}
	page_canvas->fWidth = in_width;
	page_canvas->fHeight = in_height;
	TPageDepot_UnlockItem(self, in_page_canvas_pix);
	return slim_true;
}

void
TPageDepot_DrawCanvas(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height)
{
	slim_int crisis_type;
	TPageCanvas *page_canvas;
	TRect r, rr;

	page_canvas = TPageDepot_LockItem(self, in_pix);
	if (!(page_canvas->fCanvas)) {
		TPageDepot_UnlockItem(self, in_pix);
		return;
	}

	TRect_SetXYWH(&r, in_x, in_y, in_width, in_height);
	TRect_IntersectRect(&r, &self->fPane->fPageLayout.fClipRect, &rr);

	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	TWWWCanvas_AWSDraw(page_canvas->fCanvas, in_awsdc, &r, &rr);

	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);

	TPageDepot_UnlockItem(self, in_pix);
	return;
}

void
TPageDepot_TidyPageCanvasList(TPageDepot *self)
{
	slim_pix cur_canvas_pix, next_canvas_pix;

	cur_canvas_pix = TPageDepot_FirstChild(self, self->fPageCanvasList);
	while (cur_canvas_pix) {
		next_canvas_pix = TPageDepot_NextItem(self, cur_canvas_pix);
		TPageDepot_DeletePageCanvas(self, cur_canvas_pix);
		cur_canvas_pix = next_canvas_pix;
	}
}

SLIM_API void
TBrowser_WindowSetEnableCanvasElement(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableCanvasElement(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}
#endif /* SLIM_CONFIG_USE_CANVAS */
