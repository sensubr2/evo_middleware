/*
	wave_skin_textbox.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/skin.h>

/* macro */

/* type */
struct TTextBoxCompoSkinContext_ {
	TWndClass fTextBoxClass;
	TWndClassHandle fTextBoxClassHandle;
};
typedef struct TTextBoxCompoSkinContext_	TTextBoxCompoSkinContext;

/* variable */

/* function */
#define TWave_TextBoxCompoSkinContext(self)	((TTextBoxCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_TEXTBOX))
#define TWave_SetTextBoxCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_TEXTBOX, (slim_opaque)(ctx))


/* class's window behavior function */
SLIM_PRIVATE slim_bool
TTextBoxCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTextBoxCompoSkinContext *ctx;
	TRect r;
	slim_int part, id, skin_size, style_size;
	TTextBoxCompoSkin *skin;
	TTextBoxCompoStyle *style;
	TWave *wave;

	SLIM_ENTER(TTextBoxCompo_HandleFramePaint);

	ctx = TWave_TextBoxCompoSkinContext(TWnd_Wave(self));
	wave = TWnd_Wave(self);
	id = TWnd_SkinID(self);
	if (!skin_find(wave, id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(wave, &ctx->fTextBoxClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TTextBoxCompoSkin))
			return WAVE_OVERRIDED_WBP(wave, &ctx->fTextBoxClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(wave, &ctx->fTextBoxClass, self, in_event);

	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
			if (TTextBoxCompo_IsEditing(self))
				part = SKIN_PART_HIT;
			else
				part = SKIN_PART_FOCUSED;
		}
	} else
		part = SKIN_PART_DISABLED;

	/* content background (even items background) */
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	TWnd_ScrollDraw(self, in_g);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TTextBoxCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TTextBoxCompoSkin *skin;
	TTextBoxCompoStyle *style;
	SLIM_ENTER(TTextBoxCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TTextBoxCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fBackground, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TTextBoxCompoStyle)){
			TTextBoxCompo_SetStyle(self, style);
			TWnd_CalcContentRect(self);
		}
	} else {
		TTextBoxCompo_SetStyle(self, TWave_TextBoxCompo_ClassDefaultStyle(TWnd_Wave(self)));
		TWnd_CalcContentRect(self);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TTextBoxCompo_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	SLIM_ASSERT(in_type == WAVE_COMPO_TYPE_TEXTFIELD || in_type == WAVE_COMPO_TYPE_TEXTAREA);

	switch (in_action){
	case WAVE_TEXTBOXCOMPO_ACTION_ENTER:
	case WAVE_TEXTBOXCOMPO_ACTION_EXIT:
		TWnd_InvalFrameRect(self);	/* draw editting background */
		break;
	default:
		break;
	}
	return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_TextBoxCompoSkinContext(TWnd_Wave(self))->fTextBoxClass, self, in_event);
}

SLIM_PRIVATE slim_bool
TTextBoxCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTextBoxCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TTextBoxCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TTextBoxCompo_HandleSkinChanged);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TTextBoxCompo_HandleAction);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_TextBoxCompoSkinContext(TWnd_Wave(self))->fTextBoxClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinTextBoxCompo_RegisterClass(TWave *in_wave)
{
	TTextBoxCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TTextBoxCompoStyle *style;
	TTextBoxCompoMode *mode;

	SLIM_ENTER(SkinTextBoxCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TTextBoxCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_TextBoxCompo_ClassHandle(in_wave);
	style = TWave_TextBoxCompo_ClassStyle(in_wave);
	mode = TWave_TextBoxCompo_ClassMode(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fTextBoxClass, base, TTextBoxCompo_WndBehaviorProc);
	ctx->fTextBoxClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_TEXTBOX, sizeof(TTextBoxCompoStyle), (slim_opaque)style);
	ctx->fTextBoxClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinTextBox"));
	ctx->fTextBoxClassHandle = self;

	TWave_SetTextBoxCompoSkinContext(in_wave, ctx);
	return &ctx->fTextBoxClass;
}

void
SkinTextBoxCompo_UnregisterClass(TWave *in_wave)
{
	TTextBoxCompoSkinContext *ctx;

	ctx = TWave_TextBoxCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fTextBoxClass);
		slim_memory_free(ctx);
		TWave_SetTextBoxCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinTextBoxCompo_UpdateClassSkin(TWave *in_wave)
{
	TTextBoxCompoStyle *style;
	TTextBoxCompoSkinContext *ctx;

	ctx = TWave_TextBoxCompoSkinContext(in_wave);
	style = TWave_TextBoxCompo_ClassStyle(in_wave);
	ctx->fTextBoxClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_TEXTBOX, sizeof(TTextBoxCompoStyle), (slim_opaque)style);
}


