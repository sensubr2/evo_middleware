/*
	wave_compo_static.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

/* macro */

/* type */

struct TStaticCompoAuxData_ {
	TStaticCompoStyle *fStyle;
	slim_int fType;
	slim_opaque fParam;
};
typedef struct TStaticCompoAuxData_ TStaticCompoAuxData;

struct TStaticCompoContext_ {
	TWndClassHandle fStaticCompoClassHandle;
	TWndClass fStaticCompoClass;
	TStaticCompoStyle fStaticCompoClassStyle;
};
typedef struct TStaticCompoContext_ TStaticCompoContext;

/* variable */


/* function */

#define TStaticCompo_LockAuxData(self, ctx)		((TStaticCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fStaticCompoClass)))
#define TStaticCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TStaticCompo_LocateAuxData(self, ctx)	((TStaticCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fStaticCompoClass)))
#define TStaticCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

/* class's event handler function */
static slim_bool
TStaticCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);
	SLIM_ENTER(TStaticCompo_HandleInitialize);

	TStaticCompo_LocateAuxData(self, ctx)->fStyle = TWave_StaticCompo_ClassStyle(TWnd_Wave(self));
	TStaticCompo_UnlocateAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fStaticCompoClass, in_event);
}

static slim_bool
TStaticCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TStaticCompoAuxData *pAuxData;
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);

	SLIM_ENTER(TStaticCompo_HandlePaint);

	TWnd_ContentRect(self, &r);
	pAuxData = TStaticCompo_LockAuxData(self, ctx);
	switch (pAuxData->fType) {
	case WAVE_STATICCOMPO_TYPE_FILLRECT:
		TGraphics_SetColor(in_g, pAuxData->fStyle->fForegroundColor);
		TGraphics_FillRect(in_g, &r);
		break;
	case WAVE_STATICCOMPO_TYPE_FRAMERECT:
		TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
		TGraphics_FillRect(in_g, &r);
		TGraphics_SetColor(in_g, pAuxData->fStyle->fForegroundColor);
		TGraphics_FrameRect(in_g, &r, (slim_int)pAuxData->fParam & 0xff);
		break;
	case WAVE_STATICCOMPO_TYPE_FRAME3DRECT:
		TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
		TGraphics_FillRect(in_g, &r);
		TGraphics_SetColor(in_g, pAuxData->fStyle->fForegroundColor);
		TGraphics_Frame3DRect(in_g, &r, ((slim_int)pAuxData->fParam >> 8) & 0xff, (slim_int)pAuxData->fParam & 0xff);
		break;
	case WAVE_STATICCOMPO_TYPE_ETCHEDRECT:
		{
			TColor rb, lt;

			TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
			TGraphics_FillRect(in_g, &r);
			TWave_Graphics_Calc3DColor(TWnd_Wave(self), pAuxData->fStyle->fForegroundColor, slim_true, &lt, &rb);
			TGraphics_SetColor(in_g, lt);
			TGraphics_FrameRect(in_g, &r, 2);
			r.fWidth--; r.fHeight--;
			TGraphics_SetColor(in_g, rb);
			TGraphics_FrameRect(in_g, &r, 1);
		}
		break;
	case WAVE_STATICCOMPO_TYPE_BITMAP:
		if (pAuxData->fParam) {
			TWWWPixelMap *pixmap;
			TRect r2;

			if (!(TWnd_Flag(self) & WAVE_WNDFLAG_TRANSPARENT)){
				TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
				TGraphics_FillRect(in_g, &r);
			}
			pixmap = (TWWWPixelMap *)pAuxData->fParam;
			TRect_SetXYWH(&r2, 0, 0, pixmap->fWidth, pixmap->fHeight);
#ifdef USE_EXT_RESIZE
			TGraphics_StretchBlt(in_g, slim_nil, &r, pixmap, &r2);
#else /* USE_EXT_RESIZE */
			TGraphics_StretchBlt(in_g, &r, pixmap, &r2);
#endif /* USE_EXT_RESIZE */
		}
		break;
	case WAVE_STATICCOMPO_TYPE_BITMAP_HANDLE:
		if (pAuxData->fParam) {
			TWWWPixelMap *pixmap;
			TRect r2;

			if (!(TWnd_Flag(self) & WAVE_WNDFLAG_TRANSPARENT)){
				TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
				TGraphics_FillRect(in_g, &r);
			}
			pixmap = (TWWWPixelMap *)slim_handle_lock((slim_handle)pAuxData->fParam);
			TRect_SetXYWH(&r2, 0, 0, pixmap->fWidth, pixmap->fHeight);
#ifdef USE_EXT_RESIZE
			TGraphics_StretchBlt(in_g, slim_nil, &r, pixmap, &r2);
#else /* USE_EXT_RESIZE */
			TGraphics_StretchBlt(in_g, &r, pixmap, &r2);
#endif /* USE_EXT_RESIZE */
			slim_handle_unlock((slim_handle)pAuxData->fParam);
		}
		break;
	}
	TStaticCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TStaticCompo_HandleMouseEvent(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TWnd parent, sibling;
	slim_int x, y;

	/* Static Compo doesn't handle mouse event.
	 * Transfer mouse events to siblings they are behind StaticCompo.
	 */
	parent = TWnd_Parent(self);
	if (parent == slim_nil)
		return slim_false;
	sibling = TWnd_PrevSibling(self);
	while (sibling != slim_nil) {
		x = in_x; y = in_y;
		TWnd_TransPoint(self, &x, &y, sibling);
		if (TWnd_IsShowing (sibling) && TWnd_Inside (sibling, x, y)) {
			in_event->fX = x;
			in_event->fY = y;
			in_event->fTarget = sibling;
			return TWnd_SendEvent (sibling, in_event);
		}
		sibling = TWnd_PrevSibling(sibling);
	}
	return slim_false;
}

/* class's window behavior function */

static slim_bool
TStaticCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TStaticCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TStaticCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TStaticCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEMOVE, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEENTER, in_event, TStaticCompo_HandleMouseEvent);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEEXIT, in_event, TStaticCompo_HandleMouseEvent);
	default:
		{
			TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);
			return WAVE_BASE_WBP(self, &ctx->fStaticCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_StaticCompo_RegisterClass(TWave *in_wave)
{
	TStaticCompoStyle *compostyle;
	TStaticCompoContext *ctx;

	SLIM_ENTER(TWave_StaticCompo_RegisterClass);

	ctx = (TStaticCompoContext *)slim_memory_alloc(sizeof(TStaticCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fStaticCompoClassStyle;
	compostyle->fForegroundColor = SLIM_COLOR_BLACK;

	ctx->fStaticCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fStaticCompoClass, -1,
									sizeof(TStaticCompoAuxData), TStaticCompo_WndBehaviorProc);
	ctx->fStaticCompoClass.fClassStyle = (slim_opaque)&ctx->fStaticCompoClassStyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fStaticCompoClassHandle, SLIM_T("Static"));
	return &ctx->fStaticCompoClass;
}

void
TWave_StaticCompo_UnregisterClass(TWave *in_wave)
{
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC, slim_nil);
}

TStaticCompoStyle *
TWave_StaticCompo_ClassStyle(TWave *in_wave)
{
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC);
	SLIM_ENTER(TWave_StaticCompo_ClassStyle);

	return (TStaticCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fStaticCompoClassHandle);
}

TStaticCompoStyle *
TWave_StaticCompo_ClassDefaultStyle(TWave *in_wave)
{
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC);
	SLIM_ENTER(TWave_StaticCompo_ClassDefaultStyle);

	return (TStaticCompoStyle *)&ctx->fStaticCompoClassStyle;
}

TWnd
TWave_StaticCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type, slim_opaque in_param)
{
	SLIM_ENTER(TWave_StaticCompo_New);
	return TWave_StaticCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_type, in_param, 0, 0);
}

TWnd
TWave_StaticCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type, slim_opaque in_param, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd ret;
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC);
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD;
	slim_int flag;

	SLIM_ENTER(TWave_StaticCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fStaticCompoClass, slim_nil, 0,
			flag, in_bounds, slim_nil);
	if (ret != slim_nil) {
		TStaticCompo_SetParam(ret, in_type, in_param);
	}
	return ret;
}

slim_opaque
TStaticCompo_Param(TWnd self, slim_int *out_type)
{
	TStaticCompoAuxData *pAuxData;
	slim_opaque ret;
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);

	SLIM_ENTER(TStaticCompo_Param);
	pAuxData = TStaticCompo_LocateAuxData(self, ctx);
	ret = pAuxData->fParam;
	if (out_type)
		*out_type = pAuxData->fType;
	TStaticCompo_UnlocateAuxData(self, ctx);
	return ret;
}

void
TStaticCompo_SetParam(TWnd self, slim_int in_type, slim_opaque in_param)
{
	TStaticCompoAuxData *pAuxData;
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);
	TWWWPixelMap *pixmap;
	slim_bool allopaque = slim_true;

	SLIM_ENTER(TStaticCompo_SetParam);
	pAuxData = TStaticCompo_LocateAuxData(self, ctx);
	pAuxData->fType = in_type;
	pAuxData->fParam = in_param;
	TStaticCompo_UnlocateAuxData(self, ctx);

	switch (in_type){
	case WAVE_STATICCOMPO_TYPE_FILLRECT:
		break;
	case WAVE_STATICCOMPO_TYPE_FRAMERECT:
		break;
	case WAVE_STATICCOMPO_TYPE_FRAME3DRECT:
		break;
	case WAVE_STATICCOMPO_TYPE_ETCHEDRECT:
		break;
	case WAVE_STATICCOMPO_TYPE_BITMAP:
		pixmap = (TWWWPixelMap*)in_param;
		if (pixmap){
			allopaque = TWWWPixelMap_IsAllOpaque(pixmap);
		}
		break;
	case WAVE_STATICCOMPO_TYPE_BITMAP_HANDLE:
		if (in_param){
			pixmap = slim_handle_locate((slim_handle)in_param);
			allopaque = TWWWPixelMap_IsAllOpaque(pixmap);
			slim_handle_unlocate((slim_handle)in_param);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	
	if (allopaque){
		TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	}else{
		TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
	}
}

TStaticCompoStyle *
TStaticCompo_Style(TWnd self)
{
	TStaticCompoAuxData *auxdata;
	TStaticCompoStyle *compostyle;
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);

	SLIM_ENTER(TStaticCompo_Style);

	auxdata = TStaticCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TStaticCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TStaticCompoStyle *
TStaticCompo_SetStyle(TWnd self, TStaticCompoStyle *in_style)
{
	TStaticCompoAuxData *auxdata;
	TStaticCompoStyle *compostyle;
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_STATIC);

	SLIM_ENTER(TStaticCompo_SetStyle);

	auxdata = TStaticCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TStaticCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TWndClassHandle
TWave_StaticCompo_ClassHandle(TWave *in_wave)
{
	TStaticCompoContext *ctx = (TStaticCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_STATIC);
	return ctx->fStaticCompoClassHandle;
}
