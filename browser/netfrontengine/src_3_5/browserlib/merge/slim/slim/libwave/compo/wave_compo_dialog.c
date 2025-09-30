/*
	wave_compo_dialog.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

#define WAVE_DIALOGCOMPO_BORDER					1
#define WAVE_DIALOGCOMPO_TITLEBORDER			1
#define WAVE_DIALOGCOMPO_TEXTMARGIN				0
#define WAVE_DIALOGCOMPO_TEXTINDENT				0

/* type */

struct TDialogCompoAuxData_ {
	TDialogCompoStyle *fStyle;
	TDialogTemplate *fTemplate;
};
typedef struct TDialogCompoAuxData_ TDialogCompoAuxData;

struct TDialogCompoContext_ {
	TWndClassHandle fDialogCompoClassHandle;
	TWndClass fDialogCompoClass;
	TDialogCompoStyle fDialogCompoClassStyle;
};
typedef struct TDialogCompoContext_ TDialogCompoContext;

/* variable */


/* function */

#define TDialogCompo_LockAuxData(self, ctx)		((TDialogCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fDialogCompoClass)))
#define TDialogCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TDialogCompo_LocateAuxData(self, ctx)	((TDialogCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fDialogCompoClass)))
#define TDialogCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

static void
TDialogCompo_InvalTitle(TWnd self)
{
	TRect r0, r1;
	TFontMetrics met;
	TGraphics dc;
	TDialogCompoStyle *pStyle;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);

	SLIM_ENTER(TDialogCompo_InvalTitle);

	if (TWnd_Title(self) == slim_nil)
		return;
	pStyle = TDialogCompo_LocateAuxData(self, ctx)->fStyle;
	TDialogCompo_UnlocateAuxData(self, ctx);
	if (TWnd_IsShowing(self)) {
		TWnd_CreateTemporaryGraphics(self, &dc);
		TGraphics_FontMetrics(&dc, TGraphics_Font(&dc), &met);
		TWnd_FrameRectX(self, &r0, self);
		TRect_SetRect(&r1, &r0);
		TRect_Inset(&r1, pStyle->fBorder, pStyle->fBorder);
		TRect_Inset(&r1, pStyle->fTitleBorder, pStyle->fTitleBorder);
		r1.fHeight = met.fHeight + WAVE_EDGE_HEIGHT(pStyle->fTextMargin);
		TWnd_InvalRect(self, &r1);
	}
}

/* class's event handler function */
static slim_bool
TDialogCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);
	TDialogCompoStyle *style;
	TDialogCompoAuxData *auxdata;
	SLIM_ENTER(TDialogCompo_HandleInitialize);

	style = TWave_DialogCompo_ClassStyle(TWnd_Wave(self));
	TWnd_SetBackgroundColor(self, style->fBackgroundColor);
	auxdata = TDialogCompo_LocateAuxData(self, ctx);
	auxdata->fStyle = style;
	auxdata->fTemplate = slim_nil;
	TDialogCompo_UnlocateAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fDialogCompoClass, in_event);
}

static slim_bool
TDialogCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TFontMetrics met;
	TGraphics dc;
	TDialogCompoStyle *pStyle;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);

	SLIM_ENTER(TDialogCompo_HandleCalcContentRect);

	pStyle = TDialogCompo_LocateAuxData(self, ctx)->fStyle;
	TDialogCompo_UnlocateAuxData(self, ctx);
	TWnd_CreateTemporaryGraphics(self, &dc);
	TGraphics_FontMetrics(&dc, TGraphics_Font(&dc), &met);
	TRect_SetRect(out_content, in_frame);
	TRect_Inset(out_content, pStyle->fBorder, pStyle->fBorder);
	if (TWnd_Title(self)) {
		out_content->fY += pStyle->fTitleBorder * 2 + WAVE_EDGE_HEIGHT(pStyle->fTextMargin) + met.fHeight;
		out_content->fHeight -= pStyle->fTitleBorder * 2 + WAVE_EDGE_HEIGHT(pStyle->fTextMargin) + met.fHeight;
	}
	return slim_true;
}

static slim_bool
TDialogCompo_HandleFrameActivate(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TDialogCompo_HandleFrameActivate);

	SLIM_ASSERT(TWnd_IsShowing(self));
	TDialogCompo_InvalTitle(self);
	return slim_true;
}

static slim_bool
TDialogCompo_HandleFrameDeactivate(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TDialogCompo_HandleFrameDeactivate);

	TDialogCompo_InvalTitle(self);
	return slim_true;
}

static slim_bool
TDialogCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TFontMetrics met;
	slim_int x, y, width, slen;
	TString title;
	slim_char *s;
	TDialogCompoStyle *compostyle;
	TGUIStyle *wndstyle;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);

	SLIM_ENTER(TDialogCompo_HandleFramePaint);

	wndstyle = TWnd_Style(self);
	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
	TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
	TRect_Offset0(&r);
	compostyle = TDialogCompo_LocateAuxData(self, ctx)->fStyle;
	TDialogCompo_UnlocateAuxData(self, ctx);

	/* frame and 3D border */
	if (compostyle->fBorder > 0) {
		TGraphics_SetColor(in_g, wndstyle->fCompoNonFocusColor);
		TGraphics_FrameRect(in_g, &r, 1);
		TRect_Inset(&r, 1, 1);
		if (compostyle->fBorder > 1) {
			TGraphics_SetColor(in_g, compostyle->fBackgroundColor);
			TGraphics_Frame3DRect(in_g, &r, slim_true, compostyle->fBorder - 1);
			TRect_Inset(&r, 1, 1);
		}
	}
	/* background */
	TGraphics_SetColor(in_g, compostyle->fBackgroundColor);
	TGraphics_FillRect(in_g, &r);

	/* need caption? */
	if (TWnd_Title(self) == slim_nil)
		return slim_true;

	/* 3D border and background of title */
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	TRect_Inset(&r, compostyle->fBorder, compostyle->fBorder);
	r.fHeight = met.fHeight + compostyle->fTitleBorder * 2 + WAVE_EDGE_HEIGHT(compostyle->fTextMargin);
	if (TWave_ActiveWnd(TWnd_Wave(self)) == self) {
		TGraphics_SetColor(in_g, compostyle->fTitleBackgroundColor[1]);
	} else {
		TGraphics_SetColor(in_g, compostyle->fTitleBackgroundColor[0]);
	}
	if (compostyle->fTitleBorder > 0) {
		TGraphics_Frame3DRect(in_g, &r, slim_true, compostyle->fTitleBorder);
		TRect_Inset(&r, compostyle->fTitleBorder, compostyle->fTitleBorder);
	}
	TGraphics_FillRect(in_g, &r);
	TRect_InsetEdgesA(&r, compostyle->fTextMargin);
	/* title */
	title = TWnd_Title(self);
	if (title != slim_nil) {
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		if (TWave_ActiveWnd(TWnd_Wave(self)) == self)
			TGraphics_SetColor(in_g, compostyle->fTitleTextColor[1]);
		else
			TGraphics_SetColor(in_g, compostyle->fTitleTextColor[0]);
		s = TString_Lock(title);
		slen = slim_strlen(s);

#ifdef WAVE_CONFIG_USE_RTL
		bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		slim_bidi_make_display_text(s, slen, TWnd_Charset(self), bidi_flag, &bidi_text);
		if (bidi_text) {
			s = TString_Lock(bidi_text);
			slen = slim_strlen(s);
		}
#endif
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, slen);
		x = r.fWidth / 2 - width / 2 + r.fX;
		y = r.fHeight / 2 - met.fHeight / 2 + r.fY;
		TGraphics_SetClipRect(in_g, &r);
		TGraphics_DrawChars(in_g, s, 0, slen, x, y);
#ifdef WAVE_CONFIG_USE_RTL
		if (bidi_text) {
			TString_Unlock(bidi_text);
			TString_Delete(bidi_text);
		}
#endif
		TString_Unlock(title);
	}
	return slim_true;
}

static slim_bool
TDialogCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TDialogCompoStyle *compostyle;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);

	SLIM_ENTER(TDialogCompo_HandlePaint);

	compostyle = TDialogCompo_LocateAuxData(self, ctx)->fStyle;
	TDialogCompo_UnlocateAuxData(self, ctx);
	TGraphics_SetColor(in_g, compostyle->fBackgroundColor);
	TWnd_ContentRect(self, &r);
	TGraphics_FillRect(in_g, &r);
	return slim_true;
}

static slim_bool
TDialogCompo_HandleBeginDialog(TWnd self, TEvent *in_event)
{
	TWnd child, first;

	SLIM_ENTER(TDialogCompo_HandleBeginDialog);

	first = slim_nil;
	for (child = TWnd_FirstChild(self); child != slim_nil; child = TWnd_NextSibling(child)) {
		if (TWnd_IsShowing(child) && TWnd_IsEnabled(child)) {
			if (first == slim_nil)
				first = child;
			if (TWnd_Flag(child) & WAVE_WNDFLAG_DEFAULT) {
				TWnd_SetFocus(child);
				break;
			}
		}
	}
	if (child == slim_nil && first != slim_nil)
		TWnd_SetFocus(first);
	return slim_true;
}

static slim_bool
TDialogCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);
	TDialogTemplate *tmpl;

	SLIM_ENTER(TDialogCompo_HandleKeyPress);

	tmpl = TDialogCompo_LocateAuxData(self, ctx)->fTemplate;
	TDialogCompo_UnlocateAuxData(self, ctx);

	switch (in_keycode){
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
		if (tmpl) {
			slim_int focus;
			TWnd wnd;
			focus = TWnd_MoveItemFocus(self, tmpl, in_keycode);
	
			if (focus != -1) {
				wnd = TWnd_FindItem(self, focus, 0);
				if (wnd){
					TWnd_SetFocus(wnd);
				}
			}
			return slim_true;
		}
		break;
	default:
		break;
	}
	return WAVE_BASE_WBP(self, &ctx->fDialogCompoClass, in_event);
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TDialogCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	slim_int flag, mask;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);
	TDialogTemplate *tmpl = TDialogCompo_LocateAuxData(self, ctx)->fTemplate;
	TDialogCompo_UnlocateAuxData(self, ctx);

	SLIM_ENTER(TDialogCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TDialogCompo_HandleUpdateGuidance : %08x", self)); */

	/* If someone already set guidance information, preserve this */
	flag = inout_event->fKeyCode;
	mask = inout_event->fKeyChar;
	if (tmpl && (mask & SLIM_GUIDANCE_DIRECTION) == 0) {
		slim_int focus;

		flag &= ~SLIM_GUIDANCE_DIRECTION;
		focus = TWnd_MoveItemFocus(self, tmpl, SLIM_VK_LEFT);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_LEFT;
		focus = TWnd_MoveItemFocus(self, tmpl, SLIM_VK_UP);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_UP;
		focus = TWnd_MoveItemFocus(self, tmpl, SLIM_VK_RIGHT);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_RIGHT;
		focus = TWnd_MoveItemFocus(self, tmpl, SLIM_VK_DOWN);
		if (focus != -1)
			flag |= SLIM_GUIDANCE_DOWN;
		mask |= SLIM_GUIDANCE_DIRECTION;

		inout_event->fKeyCode = flag;
		inout_event->fKeyChar = mask;
	}
	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

/* class's window behavior function */

static slim_bool
TDialogCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TDialogCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TDialogCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TDialogCompo_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEACTIVATE, in_event, TDialogCompo_HandleFrameActivate);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEDEACTIVATE, in_event, TDialogCompo_HandleFrameDeactivate);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TDialogCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TDialogCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_BEGINDIALOG, in_event, TDialogCompo_HandleBeginDialog);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TDialogCompo_HandleKeyPress);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TDialogCompo_HandleUpdateGuidance);
#endif
	default:
		{
			TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);
			return WAVE_BASE_WBP(self, &ctx->fDialogCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_DialogCompo_RegisterClass(TWave *in_wave)
{
	TDialogCompoStyle *compostyle;
	TDialogCompoContext *ctx;
	
	SLIM_ENTER(TWave_DialogCompo_RegisterClass);

	ctx = (TDialogCompoContext *)slim_memory_alloc(sizeof(TDialogCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fDialogCompoClassStyle;
	compostyle->fBackgroundColor = SLIM_COLOR_LIGHTGRAY;
	compostyle->fTitleBackgroundColor[0] = SLIM_COLOR_LIGHTGRAY;
	compostyle->fTitleBackgroundColor[1] = SLIM_COLOR_RGB(0, 0, 128);
	compostyle->fTitleTextColor[0] = SLIM_COLOR_WHITE;
	compostyle->fTitleTextColor[1] = SLIM_COLOR_WHITE;
	compostyle->fBorder = WAVE_DIALOGCOMPO_BORDER;
	compostyle->fTitleBorder = WAVE_DIALOGCOMPO_TITLEBORDER;
	compostyle->fTextMargin[SLIM_EDGE_LEFT] = WAVE_DIALOGCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_TOP] = WAVE_DIALOGCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_RIGHT] = WAVE_DIALOGCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_BOTTOM] = WAVE_DIALOGCOMPO_TEXTMARGIN;

	ctx->fDialogCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fDialogCompoClass, -1,
										sizeof(TDialogCompoAuxData), TDialogCompo_WndBehaviorProc);
	ctx->fDialogCompoClass.fClassStyle = (slim_opaque)&ctx->fDialogCompoClassStyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fDialogCompoClassHandle, SLIM_T("Dialog"));
	return &ctx->fDialogCompoClass;
}

void
TWave_DialogCompo_UnregisterClass(TWave *in_wave)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG, slim_nil);
}

TDialogCompoStyle *
TWave_DialogCompo_ClassStyle(TWave *in_wave)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG);
	SLIM_ENTER(TWave_DialogCompo_ClassStyle);

	return (TDialogCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fDialogCompoClassHandle);
}

TDialogCompoStyle *
TWave_DialogCompo_ClassDefaultStyle(TWave *in_wave)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG);
	SLIM_ENTER(TWave_DialogCompo_ClassStyle);

	return (TDialogCompoStyle *)&ctx->fDialogCompoClassStyle;
}

TWnd
TWave_DialogCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen)
{
	SLIM_ENTER(TWave_DialogCompo_New);
	return TWave_DialogCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_title, in_titlelen, 0, 0);
}

TWnd
TWave_DialogCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG);
	slim_int default_flag = 0;
	slim_int flag;
	TWnd ret;

	SLIM_ENTER(TWave_DialogCompo_NewWithFlag);

	if (!(in_parent == slim_nil || TWave_ActiveDesktopWnd(in_wave) == in_parent))
		default_flag |= WAVE_WNDFLAG_CHILD;
	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fDialogCompoClass, in_title, in_titlelen,
			flag, in_bounds, slim_nil);
	if (ret)
		TWnd_SetSkinID(ret, WAVE_SKIN_DIALOG);
	return ret;
}

TDialogCompoStyle *
TDialogCompo_Style(TWnd self)
{
	TDialogCompoAuxData *auxdata;
	TDialogCompoStyle *compostyle;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);

	SLIM_ENTER(TDialogCompo_Style);

	auxdata = TDialogCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TDialogCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TDialogCompoStyle *
TDialogCompo_SetStyle(TWnd self, TDialogCompoStyle *in_style)
{
	TDialogCompoAuxData *auxdata;
	TDialogCompoStyle *compostyle;
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);

	SLIM_ENTER(TDialogCompo_SetStyle);

	auxdata = TDialogCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TDialogCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TWndClassHandle
TWave_DialogCompo_ClassHandle(TWave *in_wave)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DIALOG);
	return ctx->fDialogCompoClassHandle;
}

void
TWave_DialogCompo_MinSize(TWave *in_wave, TGUIStyle *in_wndstyle, TDialogCompoStyle *in_style, slim_int *out_width, slim_int *out_height, slim_int *out_title)
{
	slim_int title_height;
	SLIM_ENTER(TWave_DialogCompo_MinSize);

	if (in_style == slim_nil)
		in_style = TWave_DialogCompo_ClassStyle(in_wave);
	if (out_width)
		*out_width = in_style->fBorder * 2;
	title_height = in_style->fTitleBorder * 2 + WAVE_EDGE_HEIGHT(in_style->fTextMargin);
	if (out_title)
		*out_title = title_height;
	if (out_height)
		*out_height = in_style->fBorder * 2 + title_height;
}

void
TDialogCompo_AdjustContentRect(TWnd self, TRect *in_r)
{
	TRect r, frame;

	SLIM_ENTER(TDialogCompo_AdjustContentRect);

	TWnd_CalcContentRect(self);

	/* cal frame size and reflect it */
	TWnd_FrameRectX(self, &frame, TWnd_Parent(self));
	TWnd_ContentRect(self, &r);
	TRect_Offset0(&r);
	r.fWidth = in_r->fWidth + frame.fWidth - r.fWidth;
	r.fHeight = in_r->fHeight + frame.fHeight - r.fHeight;
	r.fX = frame.fX + (frame.fWidth - r.fWidth) / 2;
	r.fY = frame.fY + (frame.fHeight - r.fHeight) / 2;
	TWnd_Reshape(self, &r);
}

TWnd
TWave_DialogCompo_LoadTemplate(TWave *in_wave, TWnd in_parent, struct TDialogTemplate_ *in_tmpl)
{
	SLIM_ENTER(TDialogCompo_LoadTemplate);
	return TWave_DialogCompo_LoadTemplateWithFlag(in_wave, in_parent, in_tmpl, 0, 0);
}

TWnd
TWave_DialogCompo_LoadTemplateWithFlag(TWave *in_wave, TWnd in_parent, struct TDialogTemplate_ *in_tmpl, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd self;
	TRect r;
	slim_int caplen;
	slim_char *caption;
	SLIM_ENTER(TDialogCompo_LoadTemplateWithFlag);

	caplen = 0;
	caption = in_tmpl->fTitle;
	if (caption)
		caplen = slim_strlen(caption);
	if (caplen == 0)
		caption = slim_nil;

	TRect_SetRect(&r, &in_tmpl->fRect);
	self = TWave_DialogCompo_NewWithFlag(in_wave, in_parent, &r, caption, caplen, in_wndflag_mask, in_wndflag);
	if (self) {
		TWnd_SetSkinID(self, in_tmpl->fSkinID);
		TDialogCompo_AdjustContentRect(self, &r);
		if (!TWnd_AddItems(self, in_tmpl)){
			TWnd_Delete(self);
			return slim_nil;
		}
	}
	return self;
}

struct TDialogTemplate_ *
TDialogCompo_AttachTemplate(TWnd self, struct TDialogTemplate_ *in_tmpl)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);
	TDialogCompoAuxData *auxdata;
	TDialogTemplate *tmpl;

	SLIM_ENTER(TDialogCompo_AttachTemplate);

	auxdata = TDialogCompo_LocateAuxData(self, ctx);
	tmpl = auxdata->fTemplate;
	auxdata->fTemplate = in_tmpl;
	TDialogCompo_UnlocateAuxData(self, ctx);
	return tmpl;
}

struct TDialogTemplate_ *
TDialogCompo_DetachTemplate(TWnd self)
{
	TDialogCompoContext *ctx = (TDialogCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DIALOG);
	TDialogCompoAuxData *auxdata;
	TDialogTemplate *tmpl;

	SLIM_ENTER(TDialogCompo_DetachTemplate);

	auxdata = TDialogCompo_LocateAuxData(self, ctx);
	tmpl = auxdata->fTemplate;
	auxdata->fTemplate = slim_nil;
	TDialogCompo_UnlocateAuxData(self, ctx);
	return tmpl;
}
