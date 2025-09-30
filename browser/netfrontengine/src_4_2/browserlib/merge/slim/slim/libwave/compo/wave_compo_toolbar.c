/*
	wave_compo_toolbar.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>

/* variables */
struct TToolBarCompoAuxData_ {
	TDialogTemplate *fTemplate;
	slim_int fFocusedItem;
	slim_int fHighlighted;
	slim_int fCaptureItem;
	slim_bool fPreserveFocus;

	TToolBarCompoStyle *fStyle;
};
typedef struct TToolBarCompoAuxData_ TToolBarCompoAuxData;

struct TToolBarCompoContext_ {
	TWndClass fToolBarCompoClass;
	TWndClassHandle fToolBarCompoClassHandle;
	TToolBarCompoStyle fToolBarCompoStyle;
};
typedef struct TToolBarCompoContext_ TToolBarCompoContext;

/* functions */
#define TToolBarCompo_LockAuxData(self, ctx)		((TToolBarCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fToolBarCompoClass)))
#define TToolBarCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TToolBarCompo_LocateAuxData(self, ctx)		((TToolBarCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fToolBarCompoClass)))
#define TToolBarCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

static slim_int TToolBarCompo_MoveItemFocus(TWnd self, slim_int in_key);

static slim_bool
TToolBarCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TToolBarCompoContext *ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	return WAVE_BASE_WBP(self, &ctx->fToolBarCompoClass, in_event);
}

static slim_bool
TToolBarCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TToolBarCompoAuxData *auxdata;
	TDialogTemplateItem *item;
	TFontMetrics met;
	TRect cr, r;
	slim_int i, font, width, focus;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TGUIStyle *style;
#endif
	TToolBarCompoContext *ctx;
	TButtonCompoStyle *button_style;
	slim_int style_id, sz, thick;
	TColor fgcolor, bgcolor;

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	style = TWave_GUIStyle_SystemStyle(TWnd_Wave(self));
#else
	TWave_GUIStyle_SystemStyle(TWnd_Wave(self));
#endif
	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);

	/* fill background */
	TWnd_ContentRect(self, &cr);
	TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
	TGraphics_FillRect(in_g, &cr);

	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}

	/* draw each items (currently,  every items are treated as push button type */
	focus = auxdata->fFocusedItem;
	if (TWave_FocusWnd(TWnd_Wave(self)) != self)
		focus = -1;
	font = 0;
	TGraphics_SetFont(in_g, font);
	TGraphics_FontMetrics(in_g, font, &met);
	style_id = -1;
	button_style = slim_nil;
	for (i = 0; i < auxdata->fTemplate->fNumItems; i++) {
		if (focus != i) {
			item = &auxdata->fTemplate->fItems[i];
			if (item->fSkinID != style_id || button_style == slim_nil) {
				if (button_style)
					DeleteStyle((slim_opaque)button_style);
				style_id = item->fSkinID;
				button_style = (TButtonCompoStyle *)GetStyle(style_id, &sz);
				if (button_style) {
					if (sz == sizeof(TButtonCompoStyle)) {
#ifndef CONFIG_USE_COVERITY_NO_BUFFER_OVERRUN_CHECK 
						/* array size of button_style->fSurfaceColor[] is 3 */
						/* array button_style->fTextColor[] follows array button_style->fSurfaceColor[] */
						fgcolor = button_style->fTextColor[0];
#else
						fgcolor = button_style->fSurfaceColor[3];
#endif
						bgcolor = button_style->fSurfaceColor[0];
					} else {
						DeleteStyle((slim_opaque)button_style);
						button_style = slim_nil;
					}
				}
			}
			if (button_style == slim_nil) {
				fgcolor = TWnd_ForegroundColor(self);
				bgcolor = TWnd_BackgroundColor(self);
			}

			TRect_SetRect(&r, &item->fRect);
			TGraphics_SetClipRect(in_g, &r);
			if (button_style) {
				TRect_InsetEdgesA(&r, button_style->fMargin);
				TGraphics_SetColor(in_g, bgcolor);
				thick = button_style->fBorder;
				if (thick > 0) {
					TGraphics_Frame3DRect(in_g, &r, slim_true, thick);
					TRect_Inset(&r, thick, thick);
				}
			} else {
				TRect_InsetEdgesA(&r, auxdata->fStyle->fMargin);
				TGraphics_SetColor(in_g, bgcolor);
				thick = auxdata->fStyle->fBorder;
				if (thick > 0) {
					TGraphics_Frame3DRect(in_g, &r, slim_true, thick);
					TRect_Inset(&r, thick, thick);
				}
			}
			TGraphics_FillRect(in_g, &r);

			TGraphics_SetColor(in_g, fgcolor);
			if (item->fFont != font) {
				font = item->fFont;
				TGraphics_SetFont(in_g, font);
				TGraphics_FontMetrics(in_g, font, &met);
			}
			if (item->fTitle) {
				slim_char *s;
				slim_int len;

				s = item->fTitle;
				len = slim_strlen(s);
				width = TGraphics_CharsWidth(in_g, item->fFont, s, 0, len);
				if (r.fWidth > width)
					r.fX += (r.fWidth - width) / 2;
				if (r.fHeight > met.fHeight)
					r.fY += (r.fHeight - met.fHeight) / 2;
				TGraphics_SetClipRect(in_g, &r);
				TGraphics_DrawChars(in_g, s, 0, len, r.fX, r.fY);
			}
		}
	}

	/* draw focus item */
	if (focus >= 0 && focus < auxdata->fTemplate->fNumItems) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		TGUIStyle *style;
#endif
		i = focus;
		item = &auxdata->fTemplate->fItems[i];

		if (item->fSkinID != style_id || button_style == slim_nil) {
			if (button_style)
				DeleteStyle((slim_opaque)button_style);
			style_id = item->fSkinID;
			button_style = (TButtonCompoStyle *)GetStyle(style_id, &sz);
			if (button_style && sz != sizeof(TButtonCompoStyle)) {
				DeleteStyle((slim_opaque)button_style);
				button_style = slim_nil;
			}
		}
		if (button_style == slim_nil) {
			fgcolor = TWnd_ForegroundColor(self);
			bgcolor = TWnd_BackgroundColor(self);
		} else {
#ifndef CONFIG_USE_COVERITY_NO_BUFFER_OVERRUN_CHECK 
			/* array size of button_style->fSurfaceColor[] is 3 */
			/* array button_style->fTextColor[] follows array button_style->fSurfaceColor[] */
			fgcolor = button_style->fTextColor[1];
#else
			fgcolor = button_style->fSurfaceColor[4];
#endif
			bgcolor = button_style->fSurfaceColor[1];
		}
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		style = TWave_GUIStyle_SystemStyle(TWnd_Wave(self));
#else
		TWave_GUIStyle_SystemStyle(TWnd_Wave(self));
#endif
		TRect_SetRect(&r, &item->fRect);
		TGraphics_SetClipRect(in_g, &r);
		if (button_style) {
			TRect_InsetEdgesA(&r, button_style->fMargin);
			TGraphics_SetColor(in_g, bgcolor);
			thick = button_style->fBorder;
			if (thick > 0) {
				TGraphics_Frame3DRect(in_g, &r, !auxdata->fHighlighted, thick);
				TRect_Inset(&r, thick, thick);
			}
		} else {
			TRect_InsetEdgesA(&r, auxdata->fStyle->fMargin);
			TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
			thick = auxdata->fStyle->fBorder;
			TGraphics_Frame3DRect(in_g, &r, !auxdata->fHighlighted, thick);
			TRect_Inset(&r, thick, thick);
		}
		TGraphics_FillRect(in_g, &r);

		TGraphics_SetColor(in_g, fgcolor);
		if (item->fFont != font) {
			font = item->fFont;
			TGraphics_SetFont(in_g, font);
			TGraphics_FontMetrics(in_g, font, &met);
		}
		if (item->fTitle) {
			slim_char *s;
			slim_int len;

			s = item->fTitle;
			len = slim_strlen(s);
			width = TGraphics_CharsWidth(in_g, item->fFont, s, 0, len);
			if (r.fWidth > width)
				r.fX += (r.fWidth - width) / 2;
			if (r.fHeight > met.fHeight)
				r.fY += (r.fHeight - met.fHeight) / 2;
			TGraphics_SetClipRect(in_g, &r);
			TGraphics_DrawChars(in_g, s, 0, len, r.fX, r.fY);
		}
	}
	if (button_style)
		DeleteStyle((slim_opaque)button_style);
	TToolBarCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TToolBarCompo_HandleFocusChange(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	/* This functions is called at LostFocus/GotFocus event */
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}
	TToolBarCompo_UnlockAuxData(self, ctx);

	TWnd_InvalFrameRect(self);
	return slim_true;
}

static slim_bool
TToolBarCompo_HandleLostFocus(TWnd self, TWnd in_got, TEvent *in_event)
{
	TWave *wave;

	wave = TWnd_Wave(self);
	if (TWave_CaptureWnd(wave) == self){
		TWave_ReleaseCapture(wave);
	}
	return TToolBarCompo_HandleFocusChange(self, in_got, in_event);
}

static slim_bool
TToolBarCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;
	slim_int focus;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}

	switch (in_keycode) {
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
		focus = TToolBarCompo_MoveItemFocus(self, in_keycode);
		if (focus == -1)
			break;

		/* invalidate previous focused item */
		if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < auxdata->fTemplate->fNumItems)
			TWnd_InvalRect(self, &auxdata->fTemplate->fItems[auxdata->fFocusedItem].fRect);
		/* set new focus */
		auxdata->fFocusedItem = focus;
		auxdata->fHighlighted = slim_false;
		TWnd_InvalRect(self, &auxdata->fTemplate->fItems[auxdata->fFocusedItem].fRect);

		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;

	case SLIM_VK_ENTER:
		if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < auxdata->fTemplate->fNumItems) {
			auxdata->fHighlighted = slim_true;
			auxdata->fCaptureItem = -1;
			if (TWave_CaptureWnd(TWnd_Wave(self)) == self)
				TWave_ReleaseCapture(TWnd_Wave(self));
			TWnd_InvalRect(self, &auxdata->fTemplate->fItems[auxdata->fFocusedItem].fRect);
		}

		{
			TEvent e;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
			slim_memset(&e, 0, sizeof(TEvent));
#endif
			/* Post Action Event */
			e.fID = SLIM_EVENT_ACTION;
			e.fTarget = self;
			e.fKeyCode = auxdata->fTemplate->fItems[auxdata->fFocusedItem].fID;
			e.fKeyChar = WAVE_COMPO_TYPE_TOOLBAR;
			e.fArg = (slim_opaque)auxdata->fTemplate->fItems[auxdata->fFocusedItem].fTitle;
			TWnd_PostEvent(self, &e);
		}

		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}
	/* throw this event to parent window */
	TToolBarCompo_UnlockAuxData(self, ctx);
	return slim_false;
}

static slim_bool
TToolBarCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}

	switch (in_keycode) {
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;

	case SLIM_VK_ENTER:
		if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < auxdata->fTemplate->fNumItems) {
			auxdata->fHighlighted = slim_false;
			auxdata->fCaptureItem = -1;
			TWnd_InvalRect(self, &auxdata->fTemplate->fItems[auxdata->fFocusedItem].fRect);
		}
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}
	/* throw this event to parent window */
	TToolBarCompo_UnlockAuxData(self, ctx);
	return slim_false;
}

static slim_bool
TToolBarCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;
	TDialogTemplateItem *item;
	TRect r;
	slim_int i;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}

	for (i = 0; i < auxdata->fTemplate->fNumItems; i++) {
		item = &auxdata->fTemplate->fItems[i];
		TRect_SetRect(&r, &item->fRect);

		if (TRect_IsPointIn(&r, in_x, in_y)) {
			if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < auxdata->fTemplate->fNumItems)
				TWnd_InvalRect(self, &auxdata->fTemplate->fItems[auxdata->fFocusedItem].fRect);
			auxdata->fFocusedItem = i;
			auxdata->fHighlighted = slim_true;
			auxdata->fCaptureItem = i;
			TWnd_InvalRect(self, &r);
			TWnd_SetCapture(self);
			break;
		}
	}
	if (!auxdata->fPreserveFocus && i == auxdata->fTemplate->fNumItems) {
		/* no item matched */
		auxdata->fFocusedItem = -1;
		auxdata->fHighlighted = slim_false;
		auxdata->fCaptureItem = -1;
	}
	TToolBarCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TToolBarCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;
	TDialogTemplateItem *item;
	TRect r;

	if (TWave_CaptureWnd(TWnd_Wave(self)) != self)
		return slim_true;
	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}

	item = &auxdata->fTemplate->fItems[auxdata->fCaptureItem];
	TRect_SetRect(&r, &item->fRect);

	if (TRect_IsPointIn(&r, in_x, in_y)) {
		TEvent e;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
		slim_memset(&e, 0, sizeof(TEvent));
#endif
		/* It's ok */
		auxdata->fHighlighted = slim_false;
		auxdata->fCaptureItem = -1;
		TWnd_InvalRect(self, &r);

		/* Post Action Event */
		e.fID = SLIM_EVENT_ACTION;
		e.fTarget = self;
		e.fKeyCode = item->fID;
		e.fKeyChar = WAVE_COMPO_TYPE_TOOLBAR;
		e.fArg = (slim_opaque)item->fTitle;
		TWnd_PostEvent(self, &e);
	}
	TWave_ReleaseCapture(TWnd_Wave(self));
	TToolBarCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TToolBarCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;
	TDialogTemplateItem *item;
	TRect r;

	if (TWave_CaptureWnd(TWnd_Wave(self)) != self)
		return slim_true;
	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}

	item = &auxdata->fTemplate->fItems[auxdata->fCaptureItem];
	TRect_SetRect(&r, &item->fRect);

	if (TRect_IsPointIn(&r, in_x, in_y)) {
		if (!auxdata->fHighlighted) {
			auxdata->fHighlighted = slim_true;
			TWnd_InvalRect(self, &r);
		}
	} else {
		if (auxdata->fHighlighted) {
			auxdata->fHighlighted = slim_false;
			TWnd_InvalRect(self, &r);
		}
	}

	TToolBarCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TToolBarCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	TToolBarCompoContext *ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	TToolBarCompoAuxData *auxdata;

	SLIM_ENTER(TToolBarCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TToolBarCompo_HandleUpdateGuidance : %08x", self)); */

	/* If someone already set guidance information, preserve this */
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate) {
		slim_int flag, mask, focus;

		flag = inout_event->fKeyCode;
		mask = inout_event->fKeyChar;

		flag &= ~(SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER);
		focus = TToolBarCompo_MoveItemFocus(self, SLIM_VK_LEFT);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_LEFT;
		focus = TToolBarCompo_MoveItemFocus(self, SLIM_VK_UP);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_UP;
		focus = TToolBarCompo_MoveItemFocus(self, SLIM_VK_RIGHT);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_RIGHT;
		focus = TToolBarCompo_MoveItemFocus(self, SLIM_VK_DOWN);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_DOWN;
		if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < auxdata->fTemplate->fNumItems)
			flag |= SLIM_GUIDANCE_ENTER;
		mask |= (SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER);

		inout_event->fKeyCode = flag;
		inout_event->fKeyChar = mask;
		inout_event->fModifiers = WAVE_COMPO_TYPE_TOOLBAR;
		inout_event->fArg = self;
	}
	TToolBarCompo_UnlockAuxData(self, ctx);

	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

static slim_bool
TToolBarCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	TToolBarCompoContext *ctx;
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TToolBarCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TToolBarCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TToolBarCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TToolBarCompo_HandleFocusChange);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TToolBarCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TToolBarCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TToolBarCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TToolBarCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TToolBarCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TToolBarCompo_HandlePaint);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TToolBarCompo_HandleUpdateGuidance);
#endif
	default:
		ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
		return WAVE_BASE_WBP(self, &ctx->fToolBarCompoClass, in_event);
	}
}

TWndClass *
TWave_ToolBarCompo_RegisterClass(TWave *in_wave)
{
	TToolBarCompoContext *ctx;
	
	ctx = (TToolBarCompoContext *)slim_memory_alloc(sizeof(TToolBarCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLBAR, (slim_opaque)ctx);

	ctx->fToolBarCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fToolBarCompoClass, -1, sizeof(TToolBarCompoAuxData), TToolBarCompo_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, ctx->fToolBarCompoClassHandle, SLIM_T("ToolBar"));

	ctx->fToolBarCompoStyle.fMargin[SLIM_EDGE_LEFT] = 2;
	ctx->fToolBarCompoStyle.fMargin[SLIM_EDGE_TOP] = 2;
	ctx->fToolBarCompoStyle.fMargin[SLIM_EDGE_RIGHT] = 2;
	ctx->fToolBarCompoStyle.fMargin[SLIM_EDGE_BOTTOM] = 2;
	ctx->fToolBarCompoStyle.fBorder = 2;
	return &ctx->fToolBarCompoClass;
}

void
TWave_ToolBarCompo_UnregisterClass(TWave *in_wave)
{
	TToolBarCompoContext *ctx;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLBAR);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLBAR, slim_nil);
}

TWnd
TWave_ToolBarCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, TDialogTemplate *in_tmpl)
{
	SLIM_ENTER(TWave_ToolBarCompo_New);
	return TWave_ToolBarCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_tmpl, 0, 0);
}

TWnd
TWave_ToolBarCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, TDialogTemplate *in_tmpl, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd ret;
	TToolBarCompoContext *ctx;
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD;
	slim_int flag;

	SLIM_ENTER(TWave_ToolBarCompo_NewWithFlag);

	ctx = (TToolBarCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLBAR);
	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fToolBarCompoClass, slim_nil, 0,
			flag, in_bounds, slim_nil);
	if (ret != slim_nil) {
		TToolBarCompoAuxData *pAuxData = TToolBarCompo_LocateAuxData(ret, ctx);
		pAuxData->fStyle = &ctx->fToolBarCompoStyle;
		pAuxData->fTemplate = in_tmpl;
		pAuxData->fFocusedItem = 0;
		pAuxData->fCaptureItem = -1;
		pAuxData->fHighlighted = slim_false;
		pAuxData->fPreserveFocus = slim_false;
		TToolBarCompo_UnlocateAuxData(ret, ctx);
	}
	return ret;
}

slim_bool
TToolBarCompo_SetTemplate(TWnd self, TDialogTemplate *in_tmpl)
{
	TToolBarCompoAuxData *auxdata;
	TToolBarCompoContext *ctx;

	SLIM_ENTER(TWave_ToolBarCompo_New);
	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate != slim_nil) {
		auxdata->fFocusedItem = 0;
		auxdata->fHighlighted = slim_false;
		auxdata->fCaptureItem = -1;
		if (TWave_CaptureWnd(TWnd_Wave(self)) == self)
			TWave_ReleaseCapture(TWnd_Wave(self));
	}
	auxdata->fTemplate = in_tmpl;
	TToolBarCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

TDialogTemplate *
TToolBarCompo_Template(TWnd self)
{
	TToolBarCompoContext *ctx;
	TDialogTemplate *ret;

	SLIM_ENTER(TWave_ToolBarCompo_New);
	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	ret = TToolBarCompo_LocateAuxData(self, ctx)->fTemplate;
	TToolBarCompo_UnlocateAuxData(self, ctx);
	return ret;
}

static slim_int
TToolBarCompo_MoveItemFocus(TWnd self, slim_int in_key)
{
	TToolBarCompoAuxData *auxdata;
	TToolBarCompoContext *ctx;
	TDialogTemplate *tmpl;
	slim_int next, i;

	SLIM_ENTER(TToolBarCompo_MoveItemFocus);
	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	if (auxdata->fTemplate == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return -1;
	}

	tmpl = auxdata->fTemplate;
	next = -1;
	if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < tmpl->fNumItems) {
		switch (in_key) {
		case SLIM_VK_LEFT:
			next = tmpl->fItems[auxdata->fFocusedItem].fFocusMove[0];
			break;
		case SLIM_VK_UP:
			next = tmpl->fItems[auxdata->fFocusedItem].fFocusMove[1];
			break;
		case SLIM_VK_RIGHT:
			next = tmpl->fItems[auxdata->fFocusedItem].fFocusMove[2];
			break;
		case SLIM_VK_DOWN:
			next = tmpl->fItems[auxdata->fFocusedItem].fFocusMove[3];
			break;
		}
	}
	if (next != -1) {
		for (i = 0; i < tmpl->fNumItems; i++) {
			if (tmpl->fItems[i].fID == next) {
				next = i;
				break;
			}
		}
		if (i == tmpl->fNumItems)
			next = -1;
	}
	TToolBarCompo_UnlockAuxData(self, ctx);
	if (next == auxdata->fFocusedItem)
		next = -1;
	return next;
}

slim_int
TToolBarCompo_FocusItem(TWnd self)
{
	TToolBarCompoContext *ctx;
	slim_int ret;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	ret = TToolBarCompo_LocateAuxData(self, ctx)->fFocusedItem;
	TToolBarCompo_UnlocateAuxData(self, ctx);

	return ret;
}

slim_bool
TToolBarCompo_SetFocusItem(TWnd self, slim_int in_focus)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;
	TDialogTemplate *tmpl;
	slim_int i;
	TRect r;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	tmpl = auxdata->fTemplate;
	if (tmpl == slim_nil) {
		TToolBarCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}

	if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < tmpl->fNumItems) {
		TRect_SetRect(&r, &tmpl->fItems[auxdata->fFocusedItem].fRect);
		TWnd_InvalRect(self, &r);
	}
	for (i = 0; i < tmpl->fNumItems; i++) {
		if (tmpl->fItems[i].fID == in_focus) {
			break;
		}
	}
	if (i != tmpl->fNumItems) {
		auxdata->fFocusedItem = i;
		if (auxdata->fFocusedItem >= 0 && auxdata->fFocusedItem < auxdata->fTemplate->fNumItems) {
			TRect_SetRect(&r, &auxdata->fTemplate->fItems[auxdata->fFocusedItem].fRect);
			TWnd_InvalRect(self, &r);
		}
	}
	TToolBarCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

slim_bool
TToolBarCompo_PreserveFocus(TWnd self, slim_bool in_flag)
{
	TToolBarCompoContext *ctx;
	TToolBarCompoAuxData *auxdata;

	ctx = (TToolBarCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLBAR);
	auxdata = TToolBarCompo_LockAuxData(self, ctx);
	auxdata->fPreserveFocus = in_flag;
	TToolBarCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

