/*
	wave_skin_list.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/skin.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

/* type */
struct TListCompoSkinContext_ {
	TWndClass fListClass;
	TWndClassHandle fListClassHandle;
};
typedef struct TListCompoSkinContext_	TListCompoSkinContext;

/* variable */

/* function */
#define TWave_ListCompoSkinContext(self)	((TListCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_LIST))
#define TWave_SetListCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_LIST, (slim_opaque)(ctx))

void TListCompo_AdjustScrollPos(TWnd self);	/* Ugh! not defined in wave.h */


static void
TListCompo_DrawItems(TWnd self, TGraphics *in_g, slim_bool is_dropdown)
{
	slim_int height, index, indent, flag, line, lines, cindex, tindex, items, caret, empty_height;
	TSkinPart *skin, *item, *bkg;
	slim_opaque *skin_style;
	TListCompoStyle *style;
	TListCompoMode *mode;
	TWWWPixelMap *image;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool enabled, item_enabled, selecting, draw_empty;
#else
	slim_bool enabled, item_enabled, draw_empty;
#endif
	slim_int id, skin_size, style_size;
	slim_char *s;
	TRect r0, r1, img_r;
	TString text;
#ifdef WAVE_CONFIG_USE_MARQUEE
	slim_int marquee_offset, marque_index;
	slim_bool need_marque;
	slim_int s_width;
#endif
#ifdef WAVE_CONFIG_USE_RTL
	TString bidi_text;
	slim_int bidi_flag;
	slim_int charset;
	slim_int text_width;
	slim_int x;
#endif

	SLIM_ENTER(TListCompo_DrawItems);

	id = TWnd_SkinID(self);
	skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&skin_style, &style_size);
	if (!is_dropdown) {
		style = (TListCompoStyle *)skin_style;
		item = &((TListCompoSkin *)skin)->fItem[0];
		bkg = &((TListCompoSkin *)skin)->fBackground[0];
	} else {
		style = &((TChoiceCompoStyle *)skin_style)->fDropDownListStyle;
		item = &((TChoiceCompoSkin *)skin)->fDropdownItem[0];
		bkg = &((TChoiceCompoSkin *)skin)->fDropdownBackground[0];
	}


	TWnd_ContentRect(self, &r0);
	skin_draw_part(in_g, &r0, &bkg[0]);

	height = TListCompo_ItemHeight(self);
	enabled = TWnd_IsEnabled(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	selecting = TListCompo_IsSelecting(self);
#else
	TListCompo_IsSelecting(self);
#endif
	items = TListCompo_Items(self);
	caret = TListCompo_CaretIndex(self);
	mode = TListCompo_Mode(self);
	draw_empty = !(mode->fFlag & WAVE_LISTCOMPO_MODE_DISABLE_DRAWEMPTY);
	TRect_Offset0(&img_r);
	TListCompo_ImageSize(self, &img_r.fWidth, &img_r.fHeight);
#ifdef WAVE_CONFIG_USE_MARQUEE
	need_marque = TListCompo_MarqueeInfo(self, &marque_index, &marquee_offset);
	s_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), SLIM_T(" "), 0, 1) * marquee_offset;
#endif
	empty_height = height * SLIM_MAX(mode->fMinLines, 1);

#ifdef WAVE_CONFIG_USE_RTL
	bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
	if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
		bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
	}
	charset = TWnd_Charset(self);
#endif
	if (TGraphics_VisibleRect(in_g, &r1)) {
		index = TListCompo_ItemIndexByPosition(self, r1.fX, r1.fY);
		if (index == -1){
			r0.fHeight = empty_height;
			index = 0;
		}else{
			TListCompo_ItemRect(self, index, &r0);
		}
		while (r0.fY < r1.fY + r1.fHeight) {
			flag = TListCompo_ItemFlag(self, index);
			lines = r0.fHeight / height;

			/* draw background */
			cindex = 0;
			item_enabled = !(flag & WAVE_LISTCOMPO_ITEM_DISABLED);
			indent = WAVE_LISTCOMPO_ITEM_INDENT(flag);
			if ((flag & WAVE_LISTCOMPO_ITEM_SELECTED))
				cindex |= 1;
			if (caret == index)
				cindex |= (1 << 1);
			if (!enabled || !item_enabled || (flag & WAVE_LISTCOMPO_ITEM_SEPARATOR))
				cindex |= (1 << 2);
			tindex = cindex;
			text = TListCompo_LineInfo(self, index, 0, slim_nil);
			if (text || (!(flag & WAVE_LISTCOMPO_ITEM_SEPARATOR) && draw_empty)){
				skin_draw_part(in_g, &r0, &item[cindex]);
			}

			/* draw image */
			image = TListCompo_ItemImage(self, index);
			if (image != slim_nil) {
				TRect dst, src;

				TRect_SetXYWH(&src, 0, 0, image->fWidth, image->fHeight);
				TRect_SetXYWH(&dst, 0, 0, image->fWidth, image->fHeight);
				if (img_r.fWidth == 0 || img_r.fHeight == 0) {
					/* center align w/o stretch */
					if (img_r.fHeight == 0) {
						dst.fHeight = SLIM_MIN(height, image->fHeight);
						dst.fY = 0;
					} else {
						dst.fHeight = img_r.fHeight;
						dst.fY = 0;
					}
					src.fHeight = dst.fHeight;
					if (img_r.fWidth == 0) {
						dst.fWidth = SLIM_MIN(height, image->fWidth);
						dst.fX += (height - dst.fWidth) / 2;
					} else {
						dst.fWidth = img_r.fWidth;
						dst.fX = 0;
					}
					src.fWidth = dst.fWidth;
				} else {
					/* center align w/ stretch */
					TRect_SetRect(&dst, &img_r);
					TRect_SetXYWH(&src, 0, 0, image->fWidth, image->fHeight);
					TRect_Offset0(&src);
				}
#ifdef WAVE_CONFIG_USE_RTL
				if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
					TRect_Offset(&dst, r0.fX + r0.fWidth - style->fTextMargin[SLIM_EDGE_RIGHT] - image->fWidth, r0.fY);
				} else {
#endif
					if (flag & WAVE_LISTCOMPO_ITEM_IMAGE_RIGHT)
						TRect_Offset(&dst, r0.fX + r0.fWidth - style->fTextMargin[SLIM_EDGE_RIGHT] - image->fWidth, r0.fY);
					else {
						TRect_Offset(&dst, style->fTextMargin[SLIM_EDGE_LEFT], r0.fY);
					}
#ifdef WAVE_CONFIG_USE_RTL
				}
#endif
				switch (flag & WAVE_LISTCOMPO_ITEM_IMAGE_CENTER){
				case WAVE_LISTCOMPO_ITEM_IMAGE_TOP:
					TRect_Offset(&dst, 0, style->fTextMargin[SLIM_EDGE_TOP]);
					break;
				case WAVE_LISTCOMPO_ITEM_IMAGE_BOTTOM:
					TRect_Offset(&dst, 0, r0.fHeight - (style->fTextMargin[SLIM_EDGE_BOTTOM] + src.fHeight));
					break;
				case WAVE_LISTCOMPO_ITEM_IMAGE_CENTER:
				default: /* center */
					TRect_Offset(&dst, 0, (r0.fHeight - src.fHeight) / 2);
					break;
				}
				if (dst.fWidth == src.fWidth && dst.fHeight == src.fHeight)
					TGraphics_BitBlt(in_g, &dst, image, &src);
				else
#ifdef USE_EXT_RESIZE
					TGraphics_StretchBlt(in_g, slim_nil, &dst, image, &src);
#else /* USE_EXT_RESIZE */
					TGraphics_StretchBlt(in_g, &dst, image, &src);
#endif /* USE_EXT_RESIZE */

			}

			/* draw text */
			for (line = 0; line < lines; line++){
				TRect clip, oclip;
				slim_offlen offlen;

				text = TListCompo_LineInfo(self, index, line, &offlen);
				if (text == slim_nil)
					break;
				
				s = TString_Lock(text) + offlen.off;
#ifdef WAVE_CONFIG_USE_RTL
				slim_bidi_make_display_text(s, offlen.len, charset, bidi_flag, &bidi_text);
				if (bidi_text) {
					s = TString_Lock(bidi_text);
					offlen.len = slim_strlen(s);
				}
#endif
				TGraphics_SetColor(in_g, style->fItemTextColor[tindex]);
				TGraphics_ClipRect(in_g, &oclip);
#ifdef WAVE_CONFIG_USE_RTL
				if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
					TRect_SetXYWH(&clip,
						style->fTextMargin[SLIM_EDGE_LEFT],
						r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP],
						r0.fWidth - style->fTextMargin[SLIM_EDGE_LEFT] - style->fTextMargin[SLIM_EDGE_RIGHT] - indent,
						r0.fHeight - style->fTextMargin[SLIM_EDGE_TOP] - style->fTextMargin[SLIM_EDGE_BOTTOM]);
				} else {
#endif
					TRect_SetXYWH(&clip,
						style->fTextMargin[SLIM_EDGE_LEFT] + indent,
						r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP],
						r0.fWidth - style->fTextMargin[SLIM_EDGE_LEFT] - style->fTextMargin[SLIM_EDGE_RIGHT] - indent,
						r0.fHeight - style->fTextMargin[SLIM_EDGE_TOP] - style->fTextMargin[SLIM_EDGE_BOTTOM]);
#ifdef WAVE_CONFIG_USE_RTL
				}
#endif
				TGraphics_SetClipRect(in_g, &clip);
#ifdef WAVE_CONFIG_USE_MARQUEE
				if (need_marque && marque_index == index) {
#ifdef WAVE_CONFIG_USE_RTL
					text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, offlen.len);

					if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - indent - style->fTextMargin[SLIM_EDGE_RIGHT] + s_width;
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT] - s_width;
						}
					} else {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - style->fTextMargin[SLIM_EDGE_RIGHT] + s_width;
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT] + indent - s_width;
						}
					}
					TGraphics_DrawChars(in_g, s, 0, offlen.len,
							x, r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP]);
#else
					if (marquee_offset < 0){
						TGraphics_DrawChars(in_g, s, 0, offlen.len,
								style->fTextMargin[SLIM_EDGE_LEFT] + indent - s_width, r0.fY + style->fTextMargin[SLIM_EDGE_TOP]);
					}else{
						TGraphics_DrawChars(in_g, s, marquee_offset, offlen.len - marquee_offset,
								style->fTextMargin[SLIM_EDGE_LEFT] + indent, r0.fY + style->fTextMargin[SLIM_EDGE_TOP]);
					}
#endif /* WAVE_CONFIG_USE_RTL */
				} else {
#endif /* WAVE_CONFIG_USE_MARQUEE */
#ifdef WAVE_CONFIG_USE_RTL
					text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, offlen.len);
					if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - indent - style->fTextMargin[SLIM_EDGE_RIGHT];
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT];
						}
					} else {
						if (flag & WAVE_LISTCOMPO_ITEM_RTL) {
							x = r0.fWidth - text_width - style->fTextMargin[SLIM_EDGE_RIGHT];
						} else {
							x = style->fTextMargin[SLIM_EDGE_LEFT] + indent;
						}
					}
					TGraphics_DrawChars(in_g, s, 0, offlen.len,
							x, r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP]);
#else
					TGraphics_DrawChars(in_g, s, 0, offlen.len,
							style->fTextMargin[SLIM_EDGE_LEFT] + indent, r0.fY + height * line + style->fTextMargin[SLIM_EDGE_TOP]);
#endif
#ifdef WAVE_CONFIG_USE_MARQUEE
				}
#endif
#ifdef WAVE_CONFIG_USE_RTL
				if (bidi_text) {
					TString_Unlock(bidi_text);
					TString_Delete(bidi_text);
				}
#endif
				TGraphics_SetClipRect(in_g, &oclip);
				TString_Unlock(text);
			}
	
			/* draw separator */
			if ((flag & WAVE_LISTCOMPO_ITEM_SEPARATOR) && !TListCompo_LineInfo(self, index, 0, slim_nil)) {
				TColor lt, rb;
				TRect r;

				TRect_SetRect(&r, &r0);
				r.fY += r.fHeight / 2 - 1;
				r.fHeight = 1;
				r.fX += style->fTextMargin[SLIM_EDGE_LEFT];
				r.fWidth -= WAVE_EDGE_WIDTH(style->fTextMargin);
				TWave_Graphics_Calc3DColor(TWnd_Wave(self), style->fItemTextColor[0], slim_true, &lt, &rb);
				TGraphics_SetColor(in_g, rb);
				TGraphics_FillRect(in_g, &r);
				r.fY++;
				TGraphics_SetColor(in_g, lt);
				TGraphics_FillRect(in_g, &r);
			}
			index++;
			r0.fY += r0.fHeight;
			if (index < items){
				r0.fHeight = TListCompo_ItemHeightByIndex(self, index);
			}else{
				r0.fHeight = empty_height;
			}
		}
	}else{
		TRect_SetRect(&r1, &r0);
		r0.fHeight = height;
		while(r0.fY < r1.fHeight) {
			skin_draw_part(in_g, &r0, &item[(1 << 2)]);
			r0.fY += height;
		}
	}
}


/* class's window behavior function */
SLIM_PRIVATE slim_bool
TListCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TListCompoSkinContext *ctx;
	TSkinPart *skin;
	slim_opaque *style;
	slim_int id, skin_size, style_size;
	slim_bool is_dropdown;

	SLIM_ENTER(TListCompo_HandlePaint);

	ctx = TWave_ListCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);
	if (skin) {
		is_dropdown = slim_false;
		if (skin_size == sizeof(TChoiceCompoSkin))
			is_dropdown = slim_true;
		else if (skin_size != sizeof(TListCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);

	if (!ctx->fListClass.fClassMode)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);

	/* items */
	TListCompo_DrawItems(self, in_g, is_dropdown);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TListCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TListCompoSkinContext *ctx;
	TRect r;
	slim_int part, state;
	TSkinPart *skin;
	slim_opaque *style;
	slim_int id, skin_size, style_size;
	slim_bool is_dropdown;

	SLIM_ENTER(TListCompo_HandleFramePaint);

	ctx = TWave_ListCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);
	if (skin) {
		is_dropdown = slim_false;
		if (skin_size == sizeof(TChoiceCompoSkin))
			is_dropdown = slim_true;
		else if (skin_size != sizeof(TListCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fListClass, self, in_event);

	state = TListCompo_State(self);
	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		if (state & WAVE_LISTCOMPO_FOCUSED) {
			if (TListCompo_IsSelecting(self))
				part = SKIN_PART_HIT;
			else
				part = SKIN_PART_FOCUSED;
		}
	} else
		part = SKIN_PART_DISABLED;

	/* content background (even items background) */
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	if (!is_dropdown)
		skin_draw_part(in_g, &r, &((TListCompoSkin *)skin)->fBackground[part]);
	else
		skin_draw_part(in_g, &r, &((TChoiceCompoSkin *)skin)->fDropdownBackground[part]);

	/* scrool bar (only sets up a position. actual drawing is entrusted to window system.) */
	if (!TWnd_ScrollIsKnobDragging(self)) {
		TListCompo_AdjustScrollPos(self);
	}
	TWnd_ScrollDraw(self, in_g);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TListCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TSkinPart *skin;
	slim_opaque *style;
	TListCompoStyle *liststyle;
	SLIM_ENTER(TListCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			TSkinPart *skin_background;
			if (skin_size == sizeof(TChoiceCompoSkin)) {
				skin_background = ((TChoiceCompoSkin *)skin)->fDropdownBackground;
			} else if (skin_size == sizeof(TListCompoSkin)) {
				skin_background = ((TListCompoSkin *)skin)->fBackground;
			} else
				return slim_true;
			if (skin_part_check_transparent(skin_background, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style) {
			liststyle = slim_nil;
			if (style_size == sizeof(TChoiceCompoStyle))
				liststyle = &((TChoiceCompoStyle *)style)->fDropDownListStyle;
			else if (style_size == sizeof(TListCompoStyle))
				liststyle = (TListCompoStyle *)style;
			if (liststyle)
				TListCompo_SetStyle(self, liststyle);
		}
	} else
		TListCompo_SetStyle(self, TWave_ListCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TListCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TListCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TListCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TListCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TListCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ListCompoSkinContext(TWnd_Wave(self))->fListClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinListCompo_RegisterClass(TWave *in_wave)
{
	TListCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TListCompoStyle *style;
	TListCompoMode *mode;

	SLIM_ENTER(SkinListCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TListCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_ListCompo_ClassHandle(in_wave);
	style = TWave_ListCompo_ClassStyle(in_wave);
	mode = TWave_ListCompo_ClassMode(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fListClass, base, TListCompo_WndBehaviorProc);
	ctx->fListClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_LIST, sizeof(TListCompoStyle), (slim_opaque)style);
	ctx->fListClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinList"));
	ctx->fListClassHandle = self;

	TWave_SetListCompoSkinContext(in_wave, ctx);
	return &ctx->fListClass;
}

void
SkinListCompo_UnregisterClass(TWave *in_wave)
{
	TListCompoSkinContext *ctx;

	ctx = TWave_ListCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fListClass);
		slim_memory_free(ctx);
		TWave_SetListCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinListCompo_UpdateClassSkin(TWave *in_wave)
{
	TListCompoStyle *style;
	TListCompoSkinContext *ctx;

	ctx = TWave_ListCompoSkinContext(in_wave);
	style = TWave_ListCompo_ClassStyle(in_wave);
	ctx->fListClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_LIST, sizeof(TListCompoStyle), (slim_opaque)style);
}

