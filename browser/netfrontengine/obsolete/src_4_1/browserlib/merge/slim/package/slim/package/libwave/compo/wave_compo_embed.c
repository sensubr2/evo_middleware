/*
	wave_compo_embed.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
#endif

typedef struct TEmbedCompoAuxData_	TEmbedCompoAuxData;
typedef struct TEmbedCompoContext_	TEmbedCompoContext;

#define	WAVE_EMBEDCOMPO_FLAG_FULL_SCREEN	0x0001

#define WAVE_EMBEDCOMPO_CLICK_THRESHOLD	5

/* variables */
struct TEmbedCompoAuxData_ {
	slim_pix fEmbedPix;
	TWnd	fPane;
	slim_int	fFlag;
	slim_int	fMouseDownX;
	slim_int	fMouseDownY;
};

struct TEmbedCompoContext_ {
	TWndClass fEmbedCompoClass;
	TWndClassHandle fEmbedCompoClassHandle;
};

/* functions */
#define TEmbedCompo_LockAuxData(self, ctx)		((TEmbedCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fEmbedCompoClass)))
#define TEmbedCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TEmbedCompo_LocateAuxData(self, ctx)	((TEmbedCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fEmbedCompoClass)))
#define TEmbedCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define	TEmbedCompo_ClassContext(self)	(TEmbedCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_EMBED)

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TEmbedCompoAuxData *auxdata;

	ctx = TEmbedCompo_ClassContext(self);
	auxdata = TEmbedCompo_LockAuxData(self, ctx);
	auxdata->fEmbedPix = slim_pix_nil;
	auxdata->fPane = slim_nil;
	auxdata->fFlag = SLIM_FLAG_NONE;
	auxdata->fMouseDownX = 0;
	auxdata->fMouseDownY = 0;
	TEmbedCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TEmbedCompoAuxData *auxdata;

	ctx = TEmbedCompo_ClassContext(self);
	auxdata = TEmbedCompo_LockAuxData(self, ctx);
	auxdata->fEmbedPix = slim_pix_nil;
	auxdata->fPane = slim_nil;
	auxdata->fFlag = SLIM_FLAG_NONE;
	TEmbedCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TRegion update = TWnd_UpdateRegion(self);
	TRegionVisit visit;
	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;
	TRect r;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);

	/* embed paint */
	if (TRegion_BeginVisit(update, &visit)) {
		TRect *rp = TRegion_VisitFirst(update, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			TWnd_TransRect(TWnd_DesktopWnd(self), &r, self);
			TRect_SetRect(&in_g->fClipRect, &r);
			TBrowser_EmbedNotifyPaint(browser, pane, embed_pix, &r, (TAWSDrawContext)in_g);

			rp = TRegion_VisitNext(update, &visit);
		}
		TRegion_EndVisit(update, &visit);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	aux->fMouseDownX = in_x;
	aux->fMouseDownY = in_y;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);

	TWnd_SetFocus(self);
	TWnd_SetCapture(self);
	TBrowser_EmbedNotifyMouseDown(browser, pane, embed_pix, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;
	TWave *wave;
	slim_int down_x;
	slim_int down_y;
	slim_int dist;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	down_x = aux->fMouseDownX;
	down_y = aux->fMouseDownY;
	aux->fMouseDownX = 0;
	aux->fMouseDownY = 0;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);
	wave = TWnd_Wave(self);

	if (TWave_CaptureWnd(wave) == self){
		TWave_ReleaseCapture(wave);
	}
	TBrowser_EmbedNotifyMouseUp(browser, pane, embed_pix, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
	dist = (in_x - down_x) * (in_x - down_x) + (in_y - down_y) * (in_y - down_y);
	if (dist < WAVE_EMBEDCOMPO_CLICK_THRESHOLD * WAVE_EMBEDCOMPO_CLICK_THRESHOLD) {
		TBrowser_EmbedNotifyClick(browser, pane, embed_pix, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;
	slim_int down_x;
	slim_int down_y;
	slim_int dist;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	down_x = aux->fMouseDownX;
	down_y = aux->fMouseDownY;
	aux->fMouseDownX = 0;
	aux->fMouseDownY = 0;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self){
		TWave_ReleaseCapture(TWnd_Wave(self));
	}
	TBrowser_EmbedNotifyMouseUp(browser, pane, embed_pix, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
	dist = (in_x - down_x) * (in_x - down_x) + (in_y - down_y) * (in_y - down_y);
	if (dist < WAVE_EMBEDCOMPO_CLICK_THRESHOLD * WAVE_EMBEDCOMPO_CLICK_THRESHOLD) {
		TBrowser_EmbedNotifyClick(browser, pane, embed_pix, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
 	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);

	TBrowser_EmbedNotifyMouseMove(browser, pane, embed_pix, in_x, in_y, in_event->fModifiers);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event) 
{
	TWaveAWSContext *awsctx;
	TEmbedCompoContext *ctx;
	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);

	awsctx = TPaneCompo_WaveAWSContext(pane_compo);
	if (awsctx && awsctx->fEmbedKeyFilterProc){
		if (!(awsctx->fEmbedKeyFilterProc)(awsctx, self, in_keycode, in_keychar, in_modifiers)){
			return slim_false;
		}
	}

	TBrowser_EmbedNotifyKeyPress(browser, pane, embed_pix, in_keycode, in_keychar, in_modifiers);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event) 
{
	TWaveAWSContext *awsctx;
	TEmbedCompoContext *ctx;
	TWnd pane_compo;
	slim_pix embed_pix;
	TEmbedCompoAuxData *aux;
	TBrowser *browser;
	TBrowserPane *pane;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);

	awsctx = TPaneCompo_WaveAWSContext(pane_compo);
	if (awsctx && awsctx->fEmbedKeyFilterProc){
		if (!(awsctx->fEmbedKeyFilterProc)(awsctx, self, in_keycode, in_keychar, in_modifiers)){
			return slim_false;
		}
	}

	TBrowser_EmbedNotifyKeyRelease(browser, pane, embed_pix, in_keycode, in_keychar, in_modifiers);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TEmbedCompo_HandleLostFocus(TWnd self, TWnd in_got, TEvent *in_event)
{
	TEmbedCompoContext *ctx;
	TEmbedCompoAuxData *aux;
	TBrowserPane *pane;
	TBrowser *browser;
	slim_pix embed_pix;
	slim_int x, y;
	TWave *wave;
	TWnd pane_compo;

	ctx = TEmbedCompo_ClassContext(self);
	aux = TEmbedCompo_LocateAuxData(self, ctx);
	pane_compo = aux->fPane;
	embed_pix = aux->fEmbedPix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
	browser = TPaneCompo_Browser(pane_compo);
	pane = TPaneCompo_BrowserPane(pane_compo);
	wave = TWnd_Wave(self);

	if (TWave_CaptureWnd(wave) == self){
		TWave_ReleaseCapture(wave);
		TWave_Event_GetMousePos(wave, &x, &y);
		TBrowser_EmbedNotifyMouseUp(browser, pane, embed_pix, x, y, SLIM_MOUSEBUTTON_LEFT/* Ugh!*/, 0/* Ugh!*/, 1);
	}

	return WAVE_BASE_WBP(self, &ctx->fEmbedCompoClass, in_event);
}

SLIM_PRIVATE slim_bool
TEmbedCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TEmbedCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TEmbedCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TEmbedCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TEmbedCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TEmbedCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TEmbedCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TEmbedCompo_HandleFrameMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TEmbedCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TEmbedCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TEmbedCompo_HandleLostFocus);
	default:
		{
			TEmbedCompoContext *ctx;
			ctx = TEmbedCompo_ClassContext(self);
			return WAVE_BASE_WBP(self, &ctx->fEmbedCompoClass, in_event);
		}
	}
}

TWndClass*
TWave_EmbedCompo_RegisterClass(TWave *in_wave)
{
	TEmbedCompoContext *ctx;

	ctx = slim_memory_zeroalloc(sizeof(TEmbedCompoContext));
	if (ctx){
		ctx->fEmbedCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fEmbedCompoClass, -1, sizeof(TEmbedCompoAuxData), TEmbedCompo_WndBehaviorProc);
		if (ctx->fEmbedCompoClassHandle != -1){
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_EMBED, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fEmbedCompoClassHandle, SLIM_T("EmbedCompo"));
			return &ctx->fEmbedCompoClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_EMBED, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_EmbedCompo_UnregisterClass(TWave *in_wave)
{
	TEmbedCompoContext *ctx;

	ctx = (TEmbedCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_EMBED);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_EMBED, slim_nil);
	}
}

TWnd
TWave_EmbedCompo_New(TWave *in_wave, TWnd in_pane, TRect *in_bounds)
{
	TEmbedCompoContext *ctx;
	TWnd embed;

	ctx = (TEmbedCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_EMBED);
 	embed = TWave_Wnd_New(in_wave, in_pane, &ctx->fEmbedCompoClass, slim_nil, 0, WAVE_WNDFLAG_CHILD |
		WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN, in_bounds, slim_nil);
	if (embed){
		TEmbedCompo_LocateAuxData(embed, ctx)->fPane = in_pane;
		TEmbedCompo_UnlocateAuxData(embed, ctx);
	}
	return embed;
}

TWndClassHandle
TWave_EmbedCompo_ClassHandle(TWave *in_wave)
{
	TEmbedCompoContext *ctx = (TEmbedCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_EMBED);

	SLIM_ASSERT(ctx);

	return ctx->fEmbedCompoClassHandle;
}

void
TEmbedCompo_BindData(TWnd self, slim_pix in_embed_pix)
{
	TEmbedCompoContext *ctx;

	ctx = TEmbedCompo_ClassContext(self);
	TEmbedCompo_LocateAuxData(self, ctx)->fEmbedPix = in_embed_pix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
}

void
TEmbedCompo_BoundData(TWnd self, slim_pix *out_pix)
{
	TEmbedCompoContext *ctx;

	ctx = TEmbedCompo_ClassContext(self);
	*out_pix = TEmbedCompo_LocateAuxData(self, ctx)->fEmbedPix;
	TEmbedCompo_UnlocateAuxData(self, ctx);
}

void
TEmbedCompo_SetFullScreen(TWnd self, slim_bool in_full_screen)
{
	TEmbedCompoContext *ctx;
	TEmbedCompoAuxData *auxdata;

	ctx = TEmbedCompo_ClassContext(self);
	auxdata = TEmbedCompo_LocateAuxData(self, ctx);
	if (in_full_screen){
		auxdata->fFlag |= WAVE_EMBEDCOMPO_FLAG_FULL_SCREEN;
	}else{
		auxdata->fFlag &= ~WAVE_EMBEDCOMPO_FLAG_FULL_SCREEN;
	}
	TEmbedCompo_UnlocateAuxData(self, ctx);	
}

slim_bool
TEmbedCompo_IsFullScreen(TWnd self)
{
	TEmbedCompoContext *ctx;
	TEmbedCompoAuxData *auxdata;
	slim_int flag;

	ctx = TEmbedCompo_ClassContext(self);
	auxdata = TEmbedCompo_LocateAuxData(self, ctx);
	flag = auxdata->fFlag;
	TEmbedCompo_UnlocateAuxData(self, ctx);	

	return (flag  & WAVE_EMBEDCOMPO_FLAG_FULL_SCREEN);
}

TWnd
TEmbedCompo_PaneCompo(TWnd self)
{
	TEmbedCompoContext *ctx;
	TEmbedCompoAuxData *auxdata;
	TWnd pane;

	ctx = TEmbedCompo_ClassContext(self);
	auxdata = TEmbedCompo_LocateAuxData(self, ctx);
	pane = auxdata->fPane;
	TEmbedCompo_UnlocateAuxData(self, ctx);	
	return pane;
}
