/*
	wave_compo_focuslayer.c
	Copyright(c) 2003-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>
#include <slim/private/package/wave/focuspol.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you don't use PLATE, you mustn't compile this file.
#endif

/* #define WAVE_FOCUSLAYER_CLIPBYPANE */

typedef struct TFocusLayerCompoAuxData_	TFocusLayerCompoAuxData;
typedef struct TFocusLayerCompoContext_	TFocusLayerCompoContext;

struct TFocusLayerCompoAuxData_ {
	TRegion fFocusRegion;
	TRect fClipRect;
	slim_int fWidth;
	TColor *fColors;
};

struct TFocusLayerCompoContext_ {
	TWndClass fFocusLayerCompoClass;
	TWndClassHandle fFocusLayerCompoClassHandle;
};

/* functions */
#define TFocusLayerCompo_LockAuxData(self, ctx)		((TFocusLayerCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fFocusLayerCompoClass)))
#define TFocusLayerCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TFocusLayerCompo_LocateAuxData(self, ctx)	((TFocusLayerCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fFocusLayerCompoClass)))
#define TFocusLayerCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define	TFocusLayerCompo_ClassContext(self)	((TFocusLayerCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_FOCUSLAYER))

SLIM_ROM SLIM_PRIVATE slim_int dir_tab[][2] = {
	{ 0, -1}, /* SLIM_UP */
	{ 0,  1}, /* SLIM_DOWN */
	{-1,  0}, /* SLIM_LEFT */
	{ 1,  0}  /* SLIM_RIGHT */
};

#if 1 /* Ugh! */
SLIM_ROM SLIM_PRIVATE TColor cWave_FocusLayer_DefaultColors[] = {
	SLIM_COLOR_RGB(36,26,102),
	SLIM_COLOR_RGB(34,102,187),
	SLIM_COLOR_RGB(0,255,255),
	SLIM_COLOR_RGB(34,102,187),
	SLIM_COLOR_RGB(36,26,102)
};
#endif

static void
TFocusLayerCompo_DrawFocusLayer(TWnd self, TGraphics *in_g, 
								TRegion in_region,
								slim_int in_width,
								TColor *in_colors)
{
	slim_int turn, prev_turn;
	slim_int x0, y0, x1, y1, dx, dy, dir, len;
	TRegionOutliner outliner;
	TRect r;
	slim_int i;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&outliner, 0, sizeof(outliner));
#endif
	TRegionOutliner_Initialize(&outliner, in_region, in_width);
	prev_turn = 1;

	if (in_colors == slim_nil) {
		TGraphics_SetColor(in_g, TWnd_ForegroundColor(self));
	}	
	
	for (;;) {
		len = TRegionOutliner_NextEdge(&outliner, &x0, &y0, &dir, &turn);
		if (len < 0) break;
		
		dx = dir_tab[dir][0]; dy = dir_tab[dir][1];

		x1 = x0; y1 = y0;
		x1 += dx * len; 
		y1 += dy * len;

		for (i = 0; i < in_width; i++) {
			x1 +=  dy + (turn * dx);
			y1 += -dx + (turn * dy);
			TRect_SetXYXY(&r, SLIM_MIN(x0, x1), SLIM_MIN(y0, y1),
						  SLIM_MAX(x0, x1), SLIM_MAX(y0, y1));
			if (in_colors) {
				TGraphics_SetColor(in_g, in_colors[i]);
			}
			TGraphics_FillRect(in_g, &r);
			x0 +=  dy - (prev_turn * dx); 
			y0 += -dx - (prev_turn * dy);
		}
		prev_turn = turn;
	}
	TRegionOutliner_Finalize(&outliner);
}


SLIM_PRIVATE slim_bool
TFocusLayerCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TFocusLayerCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TFocusLayerCompoContext *ctx = TFocusLayerCompo_ClassContext(self);
	TFocusLayerCompoAuxData *aux = TFocusLayerCompo_LockAuxData(self, ctx);
	if (aux->fFocusRegion) {
		TRegion_Delete(aux->fFocusRegion);
		aux->fFocusRegion = slim_nil;
	}
	TFocusLayerCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TFocusLayerCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TFocusLayerCompoContext *ctx = TFocusLayerCompo_ClassContext(self);
	TFocusLayerCompoAuxData *aux = TFocusLayerCompo_LockAuxData(self, ctx);
	if (aux->fFocusRegion) {
		TRegion region = TRegion_Duplicate(aux->fFocusRegion);
		if (region) {
			TGraphics_SetClipRect(in_g, &aux->fClipRect);
			TFocusLayerCompo_DrawFocusLayer(self, in_g, 
											region,
											aux->fWidth,
											aux->fColors);
		}
	}
	TFocusLayerCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TFocusLayerCompo_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	/* Ignore Event */
	return slim_true;
}

SLIM_PRIVATE slim_bool
TFocusLayerCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TFocusLayerCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TFocusLayerCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TFocusLayerCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TFocusLayerCompo_HandleReshape);
	}
	return WAVE_BASE_WBP(self, &TFocusLayerCompo_ClassContext(self)->fFocusLayerCompoClass, in_event);
}


/* API */
TWndClass*
TWave_FocusLayerCompo_RegisterClass(TWave *in_wave)
{
	TFocusLayerCompoContext *ctx;

	ctx = slim_memory_zeroalloc(sizeof(TFocusLayerCompoContext));
	if (ctx){
		ctx->fFocusLayerCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fFocusLayerCompoClass, -1, sizeof(TFocusLayerCompoAuxData), TFocusLayerCompo_WndBehaviorProc);
		if (ctx->fFocusLayerCompoClassHandle != -1){
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_FOCUSLAYER, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fFocusLayerCompoClassHandle, SLIM_T("FocusLayerCompo"));
			return &ctx->fFocusLayerCompoClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_FOCUSLAYER, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_FocusLayerCompo_UnregisterClass(TWave *in_wave)
{
	TFocusLayerCompoContext *ctx;

	ctx = (TFocusLayerCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_FOCUSLAYER);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_FOCUSLAYER, slim_nil);
	}
}

TWndClassHandle
TWave_FocusLayerCompo_ClassHandle(TWave *in_wave)
{
	TFocusLayerCompoContext *ctx;

	ctx = (TFocusLayerCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_FOCUSLAYER);
	return ctx->fFocusLayerCompoClassHandle;
}

TWnd
TWave_FocusLayerCompo_New(TWave *in_wave, TWnd in_pane, TRect *in_bounds)
{
	TFocusLayerCompoContext *ctx;
	TFocusLayerCompoAuxData *auxdata;
	TWnd compo;

	ctx = (TFocusLayerCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_FOCUSLAYER);
 	compo = TWave_Wnd_New(in_wave, in_pane, &ctx->fFocusLayerCompoClass, slim_nil, 0, WAVE_WNDFLAG_CHILD |
		WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_TRANSPARENT, in_bounds, slim_nil);
	if (compo){
		auxdata = TFocusLayerCompo_LocateAuxData(compo, ctx);
		auxdata->fFocusRegion = slim_nil;
		auxdata->fWidth = SLIM_ARRAYSIZE(cWave_FocusLayer_DefaultColors);
		auxdata->fColors = (TColor*)cWave_FocusLayer_DefaultColors;
		TRect_SetXYWH(&auxdata->fClipRect, 0, 0, 99999, 99999); /* Ugh! */
		TFocusLayerCompo_UnlocateAuxData(compo, ctx);
	}
	return compo;
}

/* Note: in_region is stored in self. Caller must not delete it. 
 * in_region is based on PaneCompo. */
void
TFocusLayerCompo_SetFocusRegion(TWnd self, TRegion in_region)
{
	TFocusLayerCompoContext *ctx;
	TFocusLayerCompoAuxData *aux;
	TRect bound, newbound;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	TRect_SetXYWH(&bound, 0, 0, 0, 0);
	TRect_SetXYWH(&newbound, 0, 0, 0, 0);
#endif
	ctx = TFocusLayerCompo_ClassContext(self);

	newbound.fWidth = newbound.fHeight = 0;
	aux = TFocusLayerCompo_LockAuxData(self, ctx);
	if (aux->fFocusRegion) {
		TRegion_Delete(aux->fFocusRegion);
		aux->fFocusRegion = slim_nil;
	}
	if (TWnd_IsShowing(self)) {
		TWnd_BoundRect(self, &bound);
	}
#ifdef WAVE_FOCUSLAYER_CLIPBYPANE
	if (in_region) { /* Clip by BrowserPane */
		TRect r;
		TWnd_ContentRect(TWnd_Parent(self), &r);
		TRect_Inset(&r, 
					aux->fWidth, aux->fWidth);
		if (TRegion_IntersectRect(in_region, &r) &&
			TRegion_IsEmpty(in_region)) {
			TRegion_Delete(in_region);
			in_region = slim_nil;
		}
	}
#endif
	if (in_region) {
		TRegion_Sup_BoundRect(in_region, &newbound);
		TRect_Inset(&newbound,
					-aux->fWidth, -aux->fWidth);
		TRegion_Offset(in_region, -newbound.fX, -newbound.fY);
	}		
	aux->fFocusRegion = in_region;
	TFocusLayerCompo_UnlockAuxData(self, ctx);
	if (!TRect_IsEqual(&bound, &newbound)) {
		TWnd_Reshape(self, &newbound);
	}
	if (in_region) {
		TWnd_Show(self);
	}
}

void
TFocusLayerCompo_ChangeParent(TWnd self, TWnd in_pane)
{
	TWnd_Hide(self);
	TWnd_AddChild(in_pane, self, -1);
}

void
TFocusLayerCompo_SetColors(TWnd self, slim_int in_width, TColor *in_colors)
{
	TFocusLayerCompoContext *ctx;
	TFocusLayerCompoAuxData *aux;
	ctx = TFocusLayerCompo_ClassContext(self);

	aux = TFocusLayerCompo_LocateAuxData(self, ctx);
	aux->fWidth = in_width;
	aux->fColors = in_colors;
	TFocusLayerCompo_UnlocateAuxData(self, ctx);
}

void
TFocusLayerCompo_SetClipRect(TWnd self, TRect *in_rect)
{
	TFocusLayerCompoContext *ctx;
	TFocusLayerCompoAuxData *aux;
	ctx = TFocusLayerCompo_ClassContext(self);

	aux = TFocusLayerCompo_LocateAuxData(self, ctx);
	aux->fClipRect = *in_rect;
	TFocusLayerCompo_UnlocateAuxData(self, ctx);
}
