/*
	wave_skin_menu.c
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
struct TMenuCompoSkinContext_ {
	TWndClass fMenuClass;
	TWndClassHandle fMenuClassHandle;
};
typedef struct TMenuCompoSkinContext_	TMenuCompoSkinContext;

/* variable */

/* function */
#define TWave_MenuCompoSkinContext(self)	((TMenuCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_MENU))
#define TWave_SetMenuCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_MENU, (slim_opaque)(ctx))

static void
TMenuCompo_DrawItems(TWnd self, TGraphics *in_g)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int height, index, indent, flag, line, lines, cindex, items, caret, empty_height;
#else
	slim_int height, index, indent, flag, line, lines, cindex, items, empty_height;
#endif
	TSkinPart *skin, *item;
	slim_opaque *skin_style;
	TListCompoStyle *style;
	TListCompoMode *mode;
	TWWWPixelMap *image;
	TWWWPixelMap *submenu_image;
#ifdef WAVE_CONFIG_USE_RTL
	TWWWPixelMap *submenu_rtl_image;
#endif
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool enabled, item_enabled, selecting, draw_empty;
#else
	slim_bool enabled, item_enabled;
#endif
	slim_int id, skin_size, style_size, part;
	slim_char *s;
	TRect r0, r1, img_r;
	TString text;
#ifdef WAVE_CONFIG_USE_MARQUEE
	slim_int marquee_offset, marquee_index;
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
	submenu_image = TMenuCompo_SubMenuImage(self);
#ifdef WAVE_CONFIG_USE_RTL
	submenu_rtl_image = TMenuCompo_SubMenuRTLImage(self);
#endif

	skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&skin_style, &style_size);
	style = &((TMenuCompoStyle *)skin_style)->fListCompoStyle;
	item = &((TMenuCompoSkin *)skin)->fItem[0];

	TWnd_ContentRect(self, &r0);

	height = TListCompo_ItemHeight(self);
	enabled = TWnd_IsEnabled(self);
	items = TListCompo_Items(self);
	mode = &TMenuCompo_Mode(self)->fListCompoMode;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	selecting = TListCompo_IsSelecting(self);
	caret = TListCompo_CaretIndex(self);
	draw_empty = !(mode->fFlag & WAVE_LISTCOMPO_MODE_DISABLE_DRAWEMPTY);
#else
	TListCompo_IsSelecting(self);
	TListCompo_CaretIndex(self);
#endif
	TRect_Offset0(&img_r);
	TListCompo_ImageSize(self, &img_r.fWidth, &img_r.fHeight);
#ifdef WAVE_CONFIG_USE_MARQUEE
	need_marque = TListCompo_MarqueeInfo(self, &marquee_index, &marquee_offset);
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
			if (flag & WAVE_LISTCOMPO_ITEM_SELECTED)
				cindex |= 1;
#ifdef WAVE_CONFIG_USE_MARQUEE
			if (marquee_index == index)
				cindex |= (1 << 1);
#endif
			if (!enabled || !item_enabled)
				cindex |= (1 << 2);

			/* draw background */
			indent = WAVE_LISTCOMPO_ITEM_INDENT(flag);
			part = SKIN_PART_NORMAL;
			if (flag & WAVE_LISTCOMPO_ITEM_SEPARATOR)
				item_enabled = slim_false;
			if (flag & WAVE_LISTCOMPO_ITEM_SELECTED)
				part = SKIN_PART_FOCUSED;
			else if (!item_enabled)
				part = SKIN_PART_DISABLED;
			skin_draw_part(in_g, &r0, &item[part]);
	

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

			/* sub menu icon */
			TMenuCompo_ItemID(self, index, &id);
			if (TMenuCompo_IsSubMenu(self, id)){
				TRect dst, src;

#ifdef WAVE_CONFIG_USE_RTL
				if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
					TRect_SetXYWH(&src, 0, 0, submenu_rtl_image->fWidth, submenu_rtl_image->fHeight);
					TRect_SetXYWH(&dst, r0.fX, r0.fY, submenu_rtl_image->fWidth, submenu_rtl_image->fHeight);
					/* align horizontal right */
					TRect_Offset(&dst, r0.fX + style->fTextMargin[SLIM_EDGE_LEFT], 0);
					/* align vertical center */
					TRect_Offset(&dst, 0, (r0.fHeight - src.fHeight) / 2);

					TGraphics_BitBlt(in_g, &dst, submenu_rtl_image, &src);
				} else {
#endif
					TRect_SetXYWH(&src, 0, 0, submenu_image->fWidth, submenu_image->fHeight);
					TRect_SetXYWH(&dst, r0.fX, r0.fY, submenu_image->fWidth, submenu_image->fHeight);
					/* align horizontal right */
					TRect_Offset(&dst, r0.fWidth - style->fTextMargin[SLIM_EDGE_RIGHT] - src.fWidth, 0);
					/* align vertical center */
					TRect_Offset(&dst, 0, (r0.fHeight - src.fHeight) / 2);

					TGraphics_BitBlt(in_g, &dst, submenu_image, &src);
#ifdef WAVE_CONFIG_USE_RTL
				}
#endif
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
				TGraphics_SetColor(in_g, style->fItemTextColor[cindex]);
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
				if (need_marque && marquee_index == index) {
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
TMenuCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TMenuCompoSkinContext *ctx;
	TRect r;
	TMenuCompoSkin *skin;
	TMenuCompoStyle *style;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TMenuCompo_HandlePaint);

	ctx = TWave_MenuCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TMenuCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);

	/* content background (even items background) */
	TWnd_FrameRectX(self, &r, self);
	skin_draw_part(in_g, &r, &skin->fBackground);

	/* items */
	TMenuCompo_DrawItems(self, in_g);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TMenuCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TMenuCompoSkinContext *ctx;
	TRect r;
	TMenuCompoSkin *skin;
	TMenuCompoStyle *style;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TMenuCompo_HandleFramePaint);

	ctx = TWave_MenuCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TMenuCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);

	/* content background (no items background) */
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	skin_draw_part(in_g, &r, &skin->fBackground);

	if ((TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL)
		&& ((TMenuCompoMode *)TWave_WndClass_ClassMode(TWnd_Wave(self), TWnd_ClassHandle(self)))->fScrollBarStyle == WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC) {
		/* only when self is showing, this can be called. */
		slim_int items, maxrows, min, max, top;

		min = 0;
		max = TWnd_ScrollVRes(self);
		items = TMenuCompo_Items(self);
		top = TListCompo_TopIndex(self);
		if (items > 0) {
			min = Wnd_ScrollRatio(max, top, items);
			maxrows = TListCompo_MaxRows(self);
			if (top + maxrows < items) {
				max = Wnd_ScrollRatio(max, top + maxrows, items);
			}
		}
		TWnd_ScrollSetPos(self, slim_false, min, max);
	}
	TWnd_ScrollDraw(self, in_g);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TMenuCompo_HandleScrollPaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TMenuCompoSkinContext *ctx;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int flag, hit;
#else
	slim_int flag;
#endif
	TRect ra[WAVE_SCROLLRECTS];
	slim_int id, skin_size, style_size;
	TMenuCompoSkin *skin;
	TMenuCompoStyle *style;

	SLIM_ENTER(TMenuCompo_HandleScrollPaint);

	ctx = TWave_MenuCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TMenuCompoSkin))
				return slim_true;
		}
	}
	if (!skin)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);

	if (TMenuCompo_Mode(self)->fScrollBarStyle == WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);

	flag = TWnd_Flag(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	hit = TWnd_ScrollHit(self);
#else
	TWnd_ScrollHit(self);
#endif
	if (TWnd_ScrollBarRects(self, slim_false, slim_false, &ra[0])) {
		slim_int color;
		TListCompoStyle *pStyle;
		TRect r, ir;
		TWWWPixelMap *pixmap;
	
		pStyle = TListCompo_Style(self);
		TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
		flag |= WAVE_WNDFLAG_VSCROLL;
		color = pStyle->fItemBackgroundColor[0];
		TGraphics_SetColor(in_g, color);

		/* Less Button */
		if (skin->fScrollUp.fPixelMap) {
			pixmap = slim_handle_lock(skin->fScrollUp.fPixelMap);
			TRect_SetXYWH(&r, 0, 0, pixmap->fWidth, pixmap->fHeight);
			TRect_SetRect(&ir, &ra[WAVE_SCROLLRECT_LESSBUTTON]);
			ir.fX += (ir.fWidth - r.fWidth) / 2;
			ir.fY += (ir.fHeight - r.fHeight) / 2;
			ir.fWidth = r.fWidth;
			ir.fHeight = r.fHeight;
			TGraphics_BitBlt(in_g, &ir, pixmap, &r);
			slim_handle_unlock(skin->fScrollUp.fPixelMap);
		}

		/* More Button */
		if (skin->fScrollDown.fPixelMap) {
			pixmap = slim_handle_lock(skin->fScrollDown.fPixelMap);
			TRect_SetXYWH(&r, 0, 0, pixmap->fWidth, pixmap->fHeight);
			TRect_SetRect(&ir, &ra[WAVE_SCROLLRECT_MOREBUTTON]);
			ir.fX += (ir.fWidth - r.fWidth) / 2;
			ir.fY += (ir.fHeight - r.fHeight) / 2;
			ir.fWidth = r.fWidth;
			ir.fHeight = r.fHeight;
			TGraphics_BitBlt(in_g, &ir, pixmap, &r);
			slim_handle_unlock(skin->fScrollDown.fPixelMap);
		}
	}
	return slim_true;
}

static slim_bool
TMenuCompo_HandleCalcScrollRects(TWnd self, slim_bool in_horizontal, TRect *out_r, TRect *inout_contents, slim_int *out_result, TEvent *in_event)
{
	TMenuCompoSkinContext *ctx;
	/* out_r should point to TRect[WAVE_SCROLLRECTS] or more */
	slim_int flag, btnheight, xmargin, ymargin, itemheight;
	TRect contents, frame;
	TFontMetrics met;
	TGraphics g;
	TWave *wave;
	TWnd desktop;
	slim_int id, skin_size, style_size;
	TMenuCompoSkin *skin;
	TMenuCompoStyle *style;

	SLIM_ENTER(TMenuCompo_HandleCalcScrollRects);

	ctx = TWave_MenuCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TMenuCompoSkin))
				return slim_true;
		}
	}
	if (!skin)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);
	if (TMenuCompo_Mode(self)->fScrollBarStyle == WAVE_MENUCOMPO_SCROLLBAR_STYLE_GENERIC)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fMenuClass, self, in_event);

	wave = TWnd_Wave(self);
	desktop = TWnd_DesktopWnd(self);
	*out_result = 0;
	TWnd_CreateTemporaryGraphics(self, &g);
	TGraphics_FontMetrics(&g, TGraphics_Font(&g), &met);
	TWave_MenuCompo_MinSize(wave, TWave_GUIStyle_SystemStyle(wave), TMenuCompo_Style(self), &xmargin, &ymargin, &itemheight);
	xmargin /= 2;
	ymargin /= 2;
	itemheight += met.fHeight;
	if (skin->fScrollUp.fPixelMap) {
		TWWWPixelMap *pixmap = slim_handle_lock(skin->fScrollUp.fPixelMap);
		btnheight = pixmap->fHeight;
		slim_handle_unlock(skin->fScrollUp.fPixelMap);
	} else
		btnheight = itemheight / 2;

	flag = TWnd_Flag(self);
	if (inout_contents) {
		if (flag & WAVE_WNDFLAG_VSCROLL) {
			inout_contents->fY += btnheight;
			inout_contents->fHeight -= btnheight * 2;
		}
	}
	if ((in_horizontal && (flag & WAVE_WNDFLAG_HSCROLL) == 0)
		|| (!in_horizontal && (flag & WAVE_WNDFLAG_VSCROLL) == 0)) {
		return slim_true;
	}
	if (in_horizontal)
		return slim_true;

	TWnd_ContentRectX(self, &contents, desktop);
	TWnd_FrameRectX(self, &frame, desktop);

	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_BAR], 0, 0, frame.fWidth, frame.fHeight);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSBUTTON], contents.fX - frame.fX, 0, contents.fWidth, btnheight + ymargin);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MOREBUTTON], contents.fX - frame.fX, frame.fHeight - (ymargin + btnheight), contents.fWidth, btnheight + ymargin);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_SHAFT], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSSHAFT], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MORESHAFT], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_VIRTUALKNOB], 0, 0, 0, 0);
	TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_REALKNOB], 0, 0, 0, 0);

	*out_result = 1;
	return slim_true;
}

SLIM_PRIVATE slim_bool
TMenuCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TMenuCompoSkin *skin;
	TMenuCompoStyle *style;
	SLIM_ENTER(TMenuCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TMenuCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(&skin->fBackground, 1))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TMenuCompoStyle))
			TMenuCompo_SetStyle(self, style);
	} else
		TMenuCompo_SetStyle(self, TWave_MenuCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TMenuCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TMenuCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TMenuCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TMenuCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCSCROLLRECTS, in_event, TMenuCompo_HandleCalcScrollRects);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAINT, in_event, TMenuCompo_HandleScrollPaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TMenuCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_MenuCompoSkinContext(TWnd_Wave(self))->fMenuClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinMenuCompo_RegisterClass(TWave *in_wave)
{
	TMenuCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TMenuCompoStyle *style;
	TMenuCompoMode *mode;

	SLIM_ENTER(SkinMenuCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TMenuCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_MenuCompo_ClassHandle(in_wave);
	style = TWave_MenuCompo_ClassStyle(in_wave);
	mode = TWave_MenuCompo_ClassMode(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fMenuClass, base, TMenuCompo_WndBehaviorProc);
	ctx->fMenuClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_MENU, sizeof(TMenuCompoStyle), (slim_opaque)style);
	ctx->fMenuClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinMenu"));
	ctx->fMenuClassHandle = self;

	TWave_SetMenuCompoSkinContext(in_wave, ctx);
	return &ctx->fMenuClass;
}

void
SkinMenuCompo_UnregisterClass(TWave *in_wave)
{
	TMenuCompoSkinContext *ctx;

	ctx = TWave_MenuCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fMenuClass);
		slim_memory_free(ctx);
		TWave_SetMenuCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinMenuCompo_UpdateClassSkin(TWave *in_wave)
{
	TMenuCompoStyle *style;
	TMenuCompoSkinContext *ctx;

	ctx = TWave_MenuCompoSkinContext(in_wave);
	style = TWave_MenuCompo_ClassStyle(in_wave);
	ctx->fMenuClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_MENU, sizeof(TMenuCompoStyle), (slim_opaque)style);
}

