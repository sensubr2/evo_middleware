/*
	slim_wwwcanvas.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/canvas.h>

#ifdef SLIM_CONFIG_USE_CANVAS

static void
TCanvasContextStack_Pop(TCanvasContextStack *self, TCanvasContext *out_item)
{
	slim_int last;

	SLIM_ASSERT(!TCanvasContextStack_IsEmpty(self));

	last = TSpecArray_Length(&self->fArray) - 1;
	if (out_item != slim_nil) {
		TSpecArray_GetItem(&self->fArray, last, out_item);
	}
	TSpecArray_RemoveLast(&self->fArray);
}

static void
iTWWWCanvas_SetDefault(iTWWWCanvas *iself)
{
	TFXPTransform_SetIdentity(&iself->fCtx.fTransform);
	TEAGLEDraw_SetTransform(&iself->fCtx.fDraw, &iself->fCtx.fTransform);
	TEAGLEDraw_SetWindMask(&iself->fCtx.fDraw, SLIM_DRAW_WINDMASK_NONZERO);
	TEAGLEDraw_SetRasterizeType(&iself->fCtx.fDraw, SLIM_DRAW_RASTERIZE_TYPE_SMOOTH);
	TEAGLEDraw_SetOpacity(&iself->fCtx.fDraw, SLIM_EAGLE_OPACITY_OPAQUE);
	TEAGLEDraw_SetFillOpacity(&iself->fCtx.fDraw, SLIM_EAGLE_OPACITY_OPAQUE);
	TEAGLEDraw_SetPaint_Solid(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL, SLIM_COLOR_BLACK);
	TEAGLEDraw_SetStrkOpacity(&iself->fCtx.fDraw, SLIM_EAGLE_OPACITY_OPAQUE);
	TEAGLEDraw_SetPaint_Solid(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK, SLIM_COLOR_BLACK);
	TEAGLEDraw_SetLineWidthInt(&iself->fCtx.fDraw, 1);
	TEAGLEDraw_SetLineCap(&iself->fCtx.fDraw, SLIM_EAGLE_STROKE_CAP_BUTT);
	TEAGLEDraw_SetLineJoin(&iself->fCtx.fDraw, SLIM_EAGLE_STROKE_JOIN_MITER);
	TEAGLEDraw_SetLineMiterLimitInt(&iself->fCtx.fDraw, 10);
	iself->fCtx.fGlobalOpacity = SLIM_WWWCANVAS_DOUBLE(1);
	iself->fCtx.fFillType = SLIM_WWWCANVAS_STYLE_COLOR;
	iself->fCtx.uFillSpec.fColor = SLIM_COLOR_BLACK;
	iself->fCtx.fStrkType = SLIM_WWWCANVAS_STYLE_COLOR;
	iself->fCtx.uStrkSpec.fColor = SLIM_COLOR_BLACK;
}

static slim_bool
iTWWWCanvas_Initialize(iTWWWCanvas *iself, TBrowserPane *in_pane, slim_int in_pixmap_type)
{
	TBrowser *browser;
	TWWWPixelMapClassPool* pmclasses;

	iself->fFlag = SLIM_WWWCANVAS_FLAG_NONE;
	if (!EAGLEDraw_Initialize(&iself->fDrawClass)) {
		goto drawclass_init_error;
	}
	iself->fPane = in_pane;
	browser = TBrowserPane_Browser(in_pane);
	pmclasses = &browser->fPageDepotClass.fWWWPixelMapClassPool;
	EAGLEDraw_SetPixelMapClasses(&iself->fDrawClass, pmclasses);
	if (!TEAGLEDraw_Initialize(&iself->fDrawClass, &iself->fCtx.fDraw)) {
		goto draw_init_error;
	}
	if (!FXPCode_Initialize(&iself->fCodeClass)) {
		goto codeclass_init_error;
	}
	TFXPCodeBuilder_Initialize(&iself->fCodeBuilder, &iself->fCodeClass, &iself->fCode);
	if (!TCanvasContextStack_Initialize(&iself->fCtxStack)) {
		goto context_stack_init_error;
	}
	iTWWWCanvas_SetDefault(iself);
	TWWWPixelMap_Initialize(&iself->fPixelMap, pmclasses);
	iself->fPixelMapType = in_pixmap_type;
	TRect_SetXYWH(&iself->fBoundRect, 0, 0, 0, 0);
	return slim_true;

context_stack_init_error:
	TFXPCodeBuilder_Finalize(&iself->fCodeBuilder);
	FXPCode_Finalize(&iself->fCodeClass);
codeclass_init_error:
	TEAGLEDraw_Finalize(&iself->fCtx.fDraw);
draw_init_error:
	EAGLEDraw_Finalize(&iself->fDrawClass);
drawclass_init_error:
	return slim_false;
}

static void
iTWWWCanvas_Finalize(iTWWWCanvas *iself)
{
	TWWWPixelMap_FreePixels(&iself->fPixelMap);
	TWWWPixelMap_Finalize(&iself->fPixelMap);
	TCanvasContextStack_Finalize(&iself->fCtxStack);
	TFXPCodeBuilder_Finalize(&iself->fCodeBuilder);
	FXPCode_Finalize(&iself->fCodeClass);
	TEAGLEDraw_Finalize(&iself->fCtx.fDraw);
	EAGLEDraw_Finalize(&iself->fDrawClass);
}

TWWWCanvas
WWWCanvas_New(TBrowserPane *in_pane, slim_int in_pixmap_type)
{
	TWWWCanvas canvas;
	iTWWWCanvas *icanvas;
	slim_bool ok;

	canvas = (TWWWCanvas)slim_handle_alloc(sizeof(iTWWWCanvas));
	if (canvas == slim_nil) {
		return slim_nil;
	}
	icanvas = TWWWCanvas_Lock(canvas);
	ok = iTWWWCanvas_Initialize(icanvas, in_pane, in_pixmap_type);
	TWWWCanvas_Unlock(canvas);
	if (!ok) {
		slim_handle_free((slim_handle)canvas);
		return slim_nil;
	}
	return canvas;
}

void
TWWWCanvas_Delete(TWWWCanvas self)
{
	iTWWWCanvas *iself;

	iself = TWWWCanvas_Lock(self);
	iTWWWCanvas_Finalize(iself);
	TWWWCanvas_Unlock(self);
	slim_handle_free((slim_handle)self);
}

slim_int
TWWWCanvas_SetSize(TWWWCanvas self, slim_int in_width, slim_int in_height)
{
	iTWWWCanvas *iself;
	TRect rect;

	if (in_width <= 0 || in_height <= 0) {
		return SLIM_E_INVAL;
	}
	iself = TWWWCanvas_Lock(self);
	if (iTWWWCanvas_IsPixelMapAllocated(iself)) {
		iTWWWCanvas_SetDefault(iself);
		TFXPCodeBuilder_Finalize(&iself->fCodeBuilder);
		FXPCode_Clear(&iself->fCodeClass);
		TFXPCodeBuilder_Initialize(&iself->fCodeBuilder, &iself->fCodeClass, &iself->fCode);
		TCanvasContextStack_MakeEmpty(&iself->fCtxStack);
		if (in_width != iself->fPixelMap.fWidth || in_height != iself->fPixelMap.fHeight) {
			TWWWPixelMap_FreePixels(&iself->fPixelMap);
			iTWWWCanvas_SetPixelMapAllocated(iself, slim_false);
		}
	}
	if (!iTWWWCanvas_IsPixelMapAllocated(iself)) {
		switch (iself->fPixelMapType) {
		case SLIM_WWWPIXMAP_ARGB16:
		case SLIM_WWWPIXMAP_ARGB16_RE:
		case SLIM_WWWPIXMAP_RGB16MASK:
		case SLIM_WWWPIXMAP_RGB16MASK_RE:
		case SLIM_WWWPIXMAP_RGAB16:
		case SLIM_WWWPIXMAP_RGB12MASK:
		case SLIM_WWWPIXMAP_RGB8MASK:
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
		case SLIM_WWWPIXMAP_SPECIAL16MASK:
		case SLIM_WWWPIXMAP_SPECIAL8MASK:
			TWWWPixelMap_SetType(&iself->fPixelMap, SLIM_WWWPIXMAP_ARGB32);
			break;
		default:
			TWWWPixelMap_SetType(&iself->fPixelMap, iself->fPixelMapType);
			break;
		}
		TWWWPixelMap_SetSize(&iself->fPixelMap, in_width, in_height);
		if (!TWWWPixelMap_AllocPixels(&iself->fPixelMap)) {
			TWWWCanvas_Unlock(self);
			return SLIM_E_NOMEM;
		}
		iTWWWCanvas_SetPixelMapAllocated(iself, slim_true);
		iself->fPixelMap.fValidLines = in_height;
		TRect_SetXYWH(&iself->fBoundRect, 0, 0, 0, 0);
	}
	TRect_SetXYWH(&rect, 0, 0, in_width, in_height);
	TWWWPixelMap_FillRectTransp(&iself->fPixelMap, &rect);
	TWWWCanvas_Unlock(self);
	return SLIM_E_OK;
}

slim_bool
TWWWCanvas_AWSDraw(TWWWCanvas self, TAWSDrawContext in_dc, TRect *in_dest_r, TRect *in_clip_r)
{
	iTWWWCanvas *iself;
	TWWWPixelMap pixmap;
	TRect rect;
	slim_int x, y;
	slim_bool ret = slim_true;

	if (TRect_IsEmpty(in_clip_r)) {
		return slim_true;
	}

	SLIM_ASSERT(TRect_IsRectIn(in_dest_r, in_clip_r));

	iself = TWWWCanvas_Lock(self);
	x = in_clip_r->fX - in_dest_r->fX;
	y = in_clip_r->fY - in_dest_r->fY;
	if ((iself->fPixelMapType == iself->fPixelMap.fPixelMapType) &&
		(in_dest_r->fWidth == iself->fPixelMap.fWidth && in_dest_r->fHeight == iself->fPixelMap.fHeight)) {
#ifdef SLIM_CONFIG_USE_PLATE
		if (TPWSContext_IsEnableDrawMag(iself->fPane->fBrowserWindow->fPlateWindowContext)) {
			ret = TBrowserPane_DrawMagBitBlt(iself->fPane, in_dc, &iself->fPixelMap, iself->fPixelMapType, in_dest_r, 0, 0);
		} else {
			TBrowserPane_AWSBitBlt(iself->fPane, in_dc, &iself->fPixelMap, in_clip_r, x, y);
		}
#else
		TBrowserPane_AWSBitBlt(iself->fPane, in_dc, &iself->fPixelMap, in_clip_r, x, y);
#endif
	} else {
		TRect_SetXYWH(&rect, x, y, in_clip_r->fWidth, in_clip_r->fHeight);
#ifdef SLIM_CONFIG_USE_PLATE
		if (TPWSContext_IsEnableDrawMag(iself->fPane->fBrowserWindow->fPlateWindowContext)) {
			ret = TBrowserPane_DrawMagPartialBitBlt(iself->fPane, in_dc, &iself->fPixelMap, iself->fPixelMapType, in_dest_r, &rect);
		} else {
#else
		{
#endif
			ret = TWWWPixelMap_InitializePartialPixelMap(&pixmap, iself->fPixelMapType,
				in_dest_r->fWidth, in_dest_r->fHeight, &rect, &iself->fPixelMap);
			if (ret) {
				TBrowserPane_AWSBitBlt(iself->fPane, in_dc, &pixmap, in_clip_r, 0, 0);
				TWWWPixelMap_Finalize(&pixmap);
			}
		}
	}
	TRect_SetRect(&iself->fBoundRect, in_dest_r);
	TRect_Offset(&iself->fBoundRect, iself->fPane->fPageLayout.fDisplayLeft, iself->fPane->fPageLayout.fDisplayTop);
	TWWWCanvas_Unlock(self);
	return ret;
}

slim_bool
TWWWCanvas_Save(TWWWCanvas self)
{
	iTWWWCanvas *iself;
	slim_int index;

	iself = TWWWCanvas_Lock(self);
	index = TCanvasContextStack_Push(&iself->fCtxStack, &iself->fCtx);
	TWWWCanvas_Unlock(self);
	return (index != -1);
}

slim_bool
TWWWCanvas_Restore(TWWWCanvas self)
{
	iTWWWCanvas *iself;

	iself = TWWWCanvas_Lock(self);
	if (TCanvasContextStack_IsEmpty(&iself->fCtxStack)) {
		TWWWCanvas_Unlock(self);
		return slim_false;
	}
	TCanvasContextStack_Pop(&iself->fCtxStack, &iself->fCtx);
	TWWWCanvas_Unlock(self);
	return slim_true;
}

slim_int
TWWWCanvas_IsPointInPath(TWWWCanvas self, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	slim_fxp x, y;
	slim_int err;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	TEAGLEDraw_SetPaint_Solid(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_FILL, SLIM_COLOR_TRANSPARENT);
	TEAGLEDraw_SetPaint_None(&iself->fCtx.fDraw, SLIM_DRAW_PAINT_TARGET_STRK);
	err = TEAGLEDraw_PointInPath(&iself->fCtx.fDraw, &iself->fCodeClass, &iself->fCode, x, y);
	TWWWCanvas_Unlock(self);
	return err;
}

#endif /* SLIM_CONFIG_USE_CANVAS */
