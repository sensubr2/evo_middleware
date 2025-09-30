/*
	wave_skin_table.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/skin.h>

/* macro */

/* type */
struct TTableCompoSkinContext_ {
	TWndClass fTableClass;
	TWndClassHandle fTableClassHandle;
};
typedef struct TTableCompoSkinContext_	TTableCompoSkinContext;

/* variable */

/* function */
#define TWave_TableCompoSkinContext(self)	((TTableCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_TABLE))
#define TWave_SetTableCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_TABLE, (slim_opaque)(ctx))


static slim_bool
TTableCompo_DrawCell(TWnd self, TGraphics *in_g, TFontMetrics *in_met, TRect *in_cell, TRect *in_clip, TTableCompoCellInfo *in_cellinfo, slim_bool in_selected, slim_bool in_caret, slim_bool in_header, TTableCompoStyle *in_style)
{
	TRect cr;
	slim_int flag, cindex;

	if (in_clip == slim_nil)
		in_clip = in_cell;


	TGraphics_SetClipRect(in_g, in_clip);
	if (in_header) {
		TRect t;
		TRect_SetRect(&t, in_cell);
		TRect_Inset(&t, -in_style->fVBorderWidth, -in_style->fHBorderHeight);
		TGraphics_SetColor(in_g, in_style->fBorderColor);
		TGraphics_FrameRect(in_g, &t, 1);
	}
	TRect_SetRect(&cr, in_cell);
	flag = in_cellinfo->fFlag;
	cindex = -1;

	if (flag & WAVE_TABLECOMPO_CFLAG_COLOR){
		TGraphics_SetColor(in_g, in_cellinfo->fBackgroundColor);
		if (in_header) {
			TGraphics_Fill3DRect(in_g, &cr, slim_true, 1);
		} else {
			TGraphics_FillRect(in_g, &cr);
		}
	}

	TRect_InsetEdgesA(&cr, in_style->fPadding);

	/* draw image */
	if (in_cellinfo->fImage) {
		TRect d, s;
		TWWWPixelMap *image = in_cellinfo->fImage;

		TRect_SetRect(&d, &cr);
		if (flag & WAVE_TABLECOMPO_CFLAG_IHA_RIGHT)
			d.fX += d.fWidth - image->fWidth;
		if (flag & WAVE_TABLECOMPO_CFLAG_IVA_BOTTOM)
			d.fY += d.fHeight - image->fHeight;
		else if (flag & WAVE_TABLECOMPO_CFLAG_IVA_CENTER)
			d.fY += (d.fHeight - image->fHeight) / 2;
		if(flag & WAVE_TABLECOMPO_CFLAG_IMAGE_FOLLOWINDENT)
			d.fX += in_cellinfo->fIndent - image->fWidth;
		d.fWidth = image->fWidth;
		d.fHeight = image->fHeight;
		TRect_SetRect(&s, &d);
		TRect_Offset0(&s);

		TGraphics_BitBlt(in_g, &d, image, &s);
	}
					
	{ /* draw text */
		slim_int x, y, w, h, sw;
		slim_int len;
		slim_char *str;
		TRect clip;

		cindex = -1;
		if (flag & WAVE_TABLECOMPO_CFLAG_COLOR)
			TGraphics_SetColor(in_g, in_cellinfo->fItemTextColor);
		else if (in_header) 
			TGraphics_SetColor(in_g, in_style->fHeaderTextColor);
		else {
			cindex = 0;
			if (in_caret)
				cindex |= 1;
			if (in_selected)
				cindex |= 2;
			TGraphics_SetColor(in_g, in_style->fItemTextColor[cindex]);
		}

		x = cr.fX + in_cellinfo->fIndent;
		y = cr.fY;
		w = cr.fWidth - in_cellinfo->fIndent;
		h = cr.fHeight;
		if (in_cellinfo->fStringLength < 0) {
			str = TString_Lock(in_cellinfo->fString.fTS);
			len = TString_Length(in_cellinfo->fString.fTS);
		} else {
			str = in_cellinfo->fString.fSS;
			len = in_cellinfo->fStringLength;
		}
		if (str) {
			sw = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), str, 0, len);
			if (flag & WAVE_TABLECOMPO_CFLAG_HA_RIGHT) {
				x += w - sw;
			} else if (flag & WAVE_TABLECOMPO_CFLAG_HA_CENTER) {
				x += (w - sw) / 2;
			}
			if (flag & WAVE_TABLECOMPO_CFLAG_VA_BOTTOM) {
				y += h - in_met->fHeight;
			} else if (flag & WAVE_TABLECOMPO_CFLAG_VA_CENTER) {
				y += (h - in_met->fHeight) / 2;
			}
			TRect_SetXYWH(&clip, x, y, w, h);
			TRect_IntersectRect(&clip, in_clip, &clip);
			TGraphics_SetClipRect(in_g, &clip);
			TGraphics_DrawChars(in_g, str, 0, len, x, y);
			TGraphics_SetClipRect(in_g, in_clip);
		}
		if (in_cellinfo->fStringLength < 0)
			TString_Unlock(in_cellinfo->fString.fTS);
	}

	return slim_true;
}


/* class's window behavior function */
static slim_bool
TTableCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTableCompoSkinContext *ctx;
	TRect contents, rrow, rcol, rborder;
	TRect r;
	slim_int part;
	TTableCompoStyle *style;
	TTableCompoSkin *skin;
	TFontMetrics met;
	slim_int rheight, voff, hoff, hsize, vsize;
	slim_int id, skin_size, style_size;
	slim_bool (*cell_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	rheight = 0;
#endif

	SLIM_ENTER(TTableCompo_HandlePaint);

	ctx = TWave_TableCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTableClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TTableCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTableClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTableClass, self, in_event);

	TTableCompo_Attribute(self, slim_nil, &cell_callback);
	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);

	/* fill background */
	TWnd_FrameRectX(self, &r, self);
	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
			if (TTableCompo_IsSelecting(self))
				part = SKIN_PART_HIT;
			else
				part = SKIN_PART_FOCUSED;
		}
	} else
		part = SKIN_PART_DISABLED;
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	/* calc scrolled offset */
	voff = hoff = 0;
	TTableCompo_TotalSize(self, &hsize, &vsize);

	{
		slim_int vmin, vmax, hmin, hmax;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
				voff = vmin * vsize / TWnd_ScrollVRes(self);
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
				hoff = hmin * hsize / TWnd_ScrollHRes(self);
		}
	}
	TTableCompo_SetScrollOffset(self, hoff, voff);
	TWnd_ContentRectX(self, &contents, self);
	TRect_Offset(&contents, hoff, voff);

	/* slide X/Y origin to support scroll */
	TGraphics_SetOffset(in_g, -hoff, -voff);

	/* setup row rect */
	TRect_SetRect(&rrow, &contents);
	TRect_Offset0(&rrow);
	rrow.fWidth = SLIM_MAX(hsize, contents.fWidth);
	rrow.fHeight = 0;
	TRect_SetRect(&rborder, &rrow);
	rborder.fY -= style->fHBorderHeight;
	rborder.fHeight = style->fHBorderHeight;

	{ /* draw cells */
		slim_int nRow, nColumn, c, r;
		slim_int height, width, flag, caret_row, caret_col;
		TRect cr, tr;
		TTableCompoCellInfo itemInfo;

		nRow = TTableCompo_Rows(self);
		nColumn = TTableCompo_Columns(self);
		TTableCompo_CaretPos(self, &caret_col, &caret_row);

		for (r = 0; r < nRow; r++) {
			TTableCompo_RowAttribute(self, r, &height, &flag);
			if (height <= 0)
				continue;
			rheight = height;
			rrow.fHeight = rheight;
			if (TRect_IntersectRect(&rrow, &contents, &tr)) {
				slim_int part;
				TRect_SetRect(&rcol, &rrow);

				TGraphics_SetClipRect(in_g, &rrow); /* cancel cliping */
				part = SKIN_PART_NORMAL;
				if (caret_row == r)
					part = SKIN_PART_FOCUSED;
				skin_draw_part(in_g, &rrow, &skin->fItem[part]);
				for (c = 0; c <= nColumn; c++) {
					slim_bool selected;

					TTableCompo_ColumnAttribute(self, c, &width, &flag);
					if (width <= 0)
						continue;
					if (c == nColumn)
						width = rrow.fWidth - rcol.fX;
					if (TRect_IntersectRect(&rrow, &contents, &tr)) {
						selected = TTableCompo_IsSelected(self, c, r);
						itemInfo.fString.fSS = slim_nil;
						itemInfo.fImage = slim_nil;
						itemInfo.fFlag = 0;
						if (cell_callback && (c == nColumn || (*cell_callback)(self, c, r, &itemInfo) != 0)) {
							slim_bool caret;

							TRect_SetRect(&cr, &rcol);
							cr.fWidth = width;

							caret = (caret_col == c) && (caret_row == r);
							if (c == nColumn) {
								itemInfo.fString.fSS = SLIM_T("");
								itemInfo.fStringLength = 0;
							}
							TTableCompo_DrawCell(self, in_g, &met, &cr, slim_nil, &itemInfo, selected, caret, slim_false, style);
							if (c != nColumn)
								(*cell_callback)(self, c, r, &itemInfo);
						}
					}
					rcol.fX += width + style->fVBorderWidth;
				}
			}
			rborder.fY += rheight + style->fHBorderHeight;
			if (r + 1 != nRow || vsize < contents.fHeight) {
				TGraphics_SetColor(in_g, style->fBorderColor);
				TGraphics_SetClipRect(in_g, &rborder); /* cancel cliping */
				TGraphics_FillRect(in_g, &rborder);
			}
			rrow.fY += rheight + style->fHBorderHeight;
		}
		if (vsize < contents.fHeight) {
			for (;;) {
				if (!TRect_IntersectRect(&rrow, &contents, &tr))
					break;
				TRect_SetRect(&rcol, &rrow);

				itemInfo.fString.fSS = SLIM_T("");
				itemInfo.fStringLength = 0;
				itemInfo.fFlag = 0;
				for (c = 0; c <= nColumn; c++) {
					TTableCompo_ColumnAttribute(self, c, &width, &flag);
					if (width <= 0)
						continue;
					if (c == nColumn)
						width = rrow.fWidth - rcol.fX;
					if (TRect_IntersectRect(&rrow, &contents, &tr)) {
						if (cell_callback) {
							TRect_SetRect(&cr, &rcol);
							cr.fWidth = width;

							TTableCompo_DrawCell(self, in_g, &met, &cr, slim_nil, &itemInfo, slim_false, slim_false, slim_false, style);
						}
					}
					rcol.fX += width + style->fVBorderWidth;
				}
				rborder.fY += rheight + style->fHBorderHeight;
				if (r + 1 != nRow) {
					TGraphics_SetColor(in_g, style->fBorderColor);
					TGraphics_SetClipRect(in_g, &rborder); /* cancel cliping */
					TGraphics_FillRect(in_g, &rborder);
				}
				rrow.fY += rheight + style->fHBorderHeight;
			}
		}

		TGraphics_SetClipRect(in_g, &contents);
		if (style->fVBorderWidth) {
			TRect_SetRect(&rborder, &contents);
			rborder.fX -= hoff;
			rborder.fX -= style->fVBorderWidth;
			rborder.fWidth = style->fVBorderWidth;

			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_SetClipRect(in_g, &contents);
			for (c = 0; c <= nColumn; c++) {

				TTableCompo_ColumnAttribute(self, c, &width, &flag);
				if (width <= 0)
					continue;
				if (c == nColumn)
					width = rrow.fWidth - rborder.fX - style->fVBorderWidth;

				TRect_SetRect(&tr, &contents);
				if (TRect_IntersectRect(&rborder, &contents, &tr))
					TGraphics_FillRect(in_g, &rborder);
				rborder.fX += width + style->fVBorderWidth;
			}
			TGraphics_FillRect(in_g, &rborder);
		}
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
TTableCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTableCompoSkinContext *ctx;
	TTableCompoStyle *style;
	TTableCompoSkin *skin;
	slim_int id, skin_size, style_size;
	TTableCompoCellInfo cellinfo;
	TFontMetrics met;
	TRect cr, contents, frame;
	slim_int hoff, voff, hsize, vsize, cnt, chw, rhh, dummy, part;
	slim_bool (*cell_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *);
	TWave *wave;

	SLIM_ENTER(TTableCompo_HandleFramePaint);

	ctx = TWave_TableCompoSkinContext(TWnd_Wave(self));
	wave = TWnd_Wave(self);
	id = TWnd_SkinID(self);
	if (!skin_find(wave, id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTableClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TTableCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTableClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTableClass, self, in_event);

	TTableCompo_Attribute(self, slim_nil, &cell_callback);
	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);

	/* calc scrolled offset */
	voff = hoff = 0;
	TTableCompo_TotalSize(self, &hsize, &vsize);

	{
		slim_int vmin, vmax, hmin, hmax;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
				voff = vmin * vsize / TWnd_ScrollVRes(self);
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
				hoff = hmin * hsize / TWnd_ScrollHRes(self);
		}
	}

	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
			if (TTableCompo_IsSelecting(self))
				part = SKIN_PART_HIT;
			else
				part = SKIN_PART_FOCUSED;
		}
			part = SKIN_PART_FOCUSED;
	} else
		part = SKIN_PART_DISABLED;

	/* content background (even items background) */
	TWnd_FrameRectX(self, &frame, self);
	TRect_Offset0(&frame);
	skin_draw_part(in_g, &frame, &skin->fBackground[part]);

	/* header */
	TWnd_ContentRect(self, &contents);
	TTableCompo_RowAttribute(self, -1, &chw, &dummy);
	TTableCompo_ColumnAttribute(self, -1, &rhh, &dummy);
	if (cell_callback) {
		TRect r, tr;

		if (chw) {
			TRect rborder;
			slim_int i, nCol;

			cr.fX = style->fMargin[SLIM_EDGE_LEFT];
			cr.fY = style->fMargin[SLIM_EDGE_TOP];
			cr.fHeight = chw + style->fHBorderHeight;
			cr.fWidth = contents.fWidth;
			if (rhh)
				cr.fX += rhh + style->fVBorderWidth;
			TRect_SetRect(&r, &cr);
			if (rhh) {
				r.fX -= 1;
				r.fWidth += 1 * 2;
			} else
				r.fWidth++;
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_SetClipRect(in_g, &r);
			TGraphics_FrameRect(in_g, &r, 1);
			TRect_SetRect(&r, &cr);
			r.fX -= hoff;
			r.fHeight -= style->fHBorderHeight;
			nCol = TTableCompo_Columns(self);
			for (i = 0; i < nCol; i++) {
				slim_int width;

				TTableCompo_ColumnAttribute(self, i, &width, &dummy);
				if (width <= 0)
					continue;
				cellinfo.fString.fSS = slim_nil;
				cellinfo.fImage = slim_nil;
				if ((*cell_callback)(self, i, -1, &cellinfo)) {
					if (i == nCol && hsize < contents.fWidth) {
						r.fWidth = contents.fWidth - r.fX;
						if (rhh)
							r.fWidth += rhh + style->fVBorderWidth;
					} else
						r.fWidth = width;

					if (TRect_IntersectRect(&r, &frame, &tr)) {
						if (r.fWidth > 0) {
							TGraphics_SetClipRect(in_g, &cr);
							TRect_SetRect(&rborder, &r);
							if (i + 1 != nCol) {
								rborder.fX += rborder.fWidth;
								rborder.fWidth = style->fVBorderWidth;
								rborder.fHeight += style->fHBorderHeight;
								TGraphics_FillRect(in_g, &rborder);
							}
							TRect_SetRect(&rborder, &r);
							rborder.fY += rborder.fHeight;
							rborder.fHeight = style->fHBorderHeight;
							TGraphics_FillRect(in_g, &rborder);
							TTableCompo_DrawCell(self, in_g, &met, &r, &cr, &cellinfo, slim_false, slim_false, slim_true, style);
						}
					}
					r.fX += r.fWidth + style->fVBorderWidth;
					(*cell_callback)(self, i, -1, &cellinfo);
				}
			}
		} else {
			cr.fX = rhh + style->fMargin[SLIM_EDGE_LEFT] + style->fVBorderWidth;
			cr.fY = style->fMargin[SLIM_EDGE_TOP];
			cr.fHeight = chw + style->fHBorderHeight;
			cr.fWidth = contents.fWidth;
			TRect_SetRect(&r, &cr);
			if (rhh) {
				r.fX -= 1;
				r.fWidth += 1 * 2;
			}
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_DrawVHLine(in_g, r.fX, r.fY, r.fX + r.fWidth, r.fY, &cnt);
		}

		if (rhh) {
			TRect rborder;
			slim_int i, nRow;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
			TRect_SetXYWH(&rborder, 0, 0, 0, 0);
#endif

			cr.fX = style->fMargin[SLIM_EDGE_LEFT];
			cr.fY = style->fMargin[SLIM_EDGE_TOP];
			cr.fWidth = rhh + style->fVBorderWidth;
			cr.fHeight = contents.fHeight;
			if (chw)
				cr.fY += chw + style->fHBorderHeight;
			TRect_SetRect(&r, &cr);
			if (chw) {
				r.fY -= 1;
				r.fHeight += 1 * 2;
			} else
				r.fHeight++;
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_SetClipRect(in_g, &r);
			TGraphics_FrameRect(in_g, &r, 1);
			TRect_SetRect(&r, &cr);
			r.fWidth -= style->fVBorderWidth;
			r.fY -= voff;
			nRow = TTableCompo_Rows(self);
			for (i = 0; i < nRow; i++) {
				slim_int height;

				TTableCompo_RowAttribute(self, i, &height, &dummy);
				if (height <= 0)
					continue;
				cellinfo.fString.fSS = slim_nil;
				cellinfo.fImage = slim_nil;
				if ((*cell_callback)(self, -1, i, &cellinfo)) {
					slim_int intersect;

					r.fHeight = height;

					intersect = TRect_IntersectRect(&r, &frame, &tr);
					if (intersect) {
						TGraphics_SetClipRect(in_g, &cr);
						TRect_SetRect(&rborder, &r);
						if (i + 1 != nRow) {
							rborder.fY += rborder.fHeight;
							rborder.fHeight = style->fHBorderHeight;
							TGraphics_FillRect(in_g, &rborder);
						}
						TRect_SetRect(&rborder, &r);
					}
					rborder.fX += rborder.fWidth;
					rborder.fWidth = style->fVBorderWidth;
					rborder.fHeight += style->fHBorderHeight;
					if (intersect) {
						TGraphics_FillRect(in_g, &rborder);
						TTableCompo_DrawCell(self, in_g, &met, &r, &cr, &cellinfo, slim_false, slim_false, slim_true, style);
					}
					r.fY += r.fHeight + style->fHBorderHeight;
					(*cell_callback)(self, i, -1, &cellinfo);
				}
			}
		} else {
			cr.fX = style->fMargin[SLIM_EDGE_LEFT];
			cr.fY = style->fMargin[SLIM_EDGE_TOP] + chw + style->fHBorderHeight;
			cr.fWidth = style->fVBorderWidth;
			cr.fHeight = contents.fHeight;
			TRect_SetRect(&r, &cr);
			if (chw) {
				r.fY -= 1;
				r.fHeight += 1 * 2;
			}
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_SetClipRect(in_g, &r);
			TGraphics_DrawVHLine(in_g, r.fX, r.fY, r.fX, r.fY + r.fHeight, &cnt);
		}
	}

	TWnd_FrameRectX(self, &cr, self);
	TRect_Offset0(&cr);
	TGraphics_SetClipRect(in_g, &cr);
	TWnd_ScrollDraw(self, in_g);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TTableCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TTableCompoSkin *skin;
	TTableCompoStyle *style;
	SLIM_ENTER(TTableCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TTableCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fBackground, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TTableCompoStyle))
			TTableCompo_SetStyle(self, style);
	} else
		TTableCompo_SetStyle(self, TWave_TableCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TTableCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTableCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTableCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TTableCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TTableCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_TableCompoSkinContext(TWnd_Wave(self))->fTableClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinTableCompo_RegisterClass(TWave *in_wave)
{
	TTableCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TTableCompoStyle *style;
	TTableCompoMode *mode;

	SLIM_ENTER(SkinTableCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TTableCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}

	base = TWave_TableCompo_ClassHandle(in_wave);
	style = TWave_TableCompo_ClassStyle(in_wave);
	mode = TWave_TableCompo_ClassMode(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fTableClass, base, TTableCompo_WndBehaviorProc);
	ctx->fTableClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_TABLE, sizeof(TTableCompoStyle), (slim_opaque)style);
	ctx->fTableClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinTable"));
	ctx->fTableClassHandle = self;

	TWave_SetTableCompoSkinContext(in_wave, ctx);

	return &ctx->fTableClass;
}

void
SkinTableCompo_UnregisterClass(TWave *in_wave)
{
	TTableCompoSkinContext *ctx;

	ctx = TWave_TableCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fTableClass);
		slim_memory_free(ctx);
		TWave_SetTableCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinTableCompo_UpdateClassSkin(TWave *in_wave)
{
	TTableCompoStyle *style;
	TTableCompoSkinContext *ctx;

	ctx = TWave_TableCompoSkinContext(in_wave);
	style = TWave_TableCompo_ClassStyle(in_wave);
	ctx->fTableClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_TABLE, sizeof(TTableCompoStyle), (slim_opaque)style);
}

