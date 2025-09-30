/*
	wave_compo_table.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

/* macro */
#define WAVE_TABLECOMPO_HBORDERWIDTH			1
#define WAVE_TABLECOMPO_VBORDERWIDTH			1
#define WAVE_TABLECOMPO_MARGIN				1
#define WAVE_TABLECOMPO_ITEMPADDING_TOP		3
#define WAVE_TABLECOMPO_ITEMPADDING_BOTTOM	2
#define WAVE_TABLECOMPO_ITEMPADDING_LEFT		2
#define WAVE_TABLECOMPO_ITEMPADDING_RIGHT 	2

/* type */
typedef TSpecList TTableCompoRowList;
typedef TListVisit TTableCompoRowListVisit;
typedef TSpecList TTableCompoColumnList;
typedef TListVisit TTableCompoColumnListVisit;

struct TTableCompoRow_ {
	slim_int fHeight;
	slim_int fFlag;
};
typedef struct TTableCompoRow_ TTableCompoRow;

struct TTableCompoColumn_ {
	slim_int fWidth;
	slim_int fFlag;
};
typedef struct TTableCompoColumn_ TTableCompoColumn;

struct TTableCompoAuxData_ {
	TTableCompoRowList fRows;
	TTableCompoColumnList fColumns;
	TTableCompoStyle *fStyle;
	TTableCompoMode *fMode;
	slim_bool (*fCellCallback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *);
	slim_vhandle fSelectionMap;
	slim_int fFlag;
	slim_int fCaretColumn;
	slim_int fCaretRow;
	slim_bool fEditing;
	slim_int fTotalColumnWidth;
	slim_int fTotalRowHeight;
	slim_int fLastHOffset;
	slim_int fLastVOffset;
	slim_int fColumnHeaderHeight;
	slim_int fRowHeaderWidth;
};
typedef struct TTableCompoAuxData_ TTableCompoAuxData;

struct TTableCompoContext_ {
	TTableCompoStyle fTableCompoStyle;
	TTableCompoMode fTableCompoMode;
	TWndClassHandle fTableCompoClassHandle;
	TWndClass fTableCompoClass;
};
typedef struct TTableCompoContext_ TTableCompoContext;

/* variable */

/* function */
#define TTableCompo_LockAuxData(self, ctx)		((TTableCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fTableCompoClass)))
#define TTableCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TTableCompo_LocateAuxData(self, ctx)		((TTableCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fTableCompoClass)))
#define TTableCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

#define TableCompo_RowListInitialize(list) 				(TSpecList_Initialize((list), sizeof(TTableCompoRow)))
#define TableCompo_RowListFinalize(list)				{TSpecList_Finalize((list));}
#define TableCompo_RowListIsEmpty(list)					(TSpecList_IsEmpty((list)))
#define TableCompo_RowListLength(list)					(TSpecList_Length((list)))
#define TableCompo_RowListNth(list, n)					(TSpecList_Nth((list), (n)))
#define TableCompo_RowListLockItem(list, pix)			((TTableCompoRow *)(TSpecList_LockItem((list), (pix))))
#define TableCompo_RowListUnlockItem(list, pix)			(TSpecList_UnlockItem((list), (pix)))
#define TableCompo_RowListLocateItem(list, pix)			((TTableCompoRow *)(TSpecList_LocateItem((list), (pix))))
#define TableCompo_RowListUnlocateItem(list, pix)		(TSpecList_UnlocateItem((list), (pix)))
#define TableCompo_RowListPrepend(list, item)			(TSpecList_Prepend((list), (item)))
#define TableCompo_RowListInsertBefore(list, pix, item)	(TSpecList_InsertBefore((list), (pix), (item)))
#define TableCompo_RowListAppend(list, item)			(TSpecList_Append((list), (item)))
#define TableCompo_RowListRemove(list, pix)				(TSpecList_Remove((list), (pix)))
#define TableCompo_RowListBeginVisit(list, pix, visit)	(TSpecList_BeginVisit((list), (pix), (visit)))
#define TableCompo_RowListEndVisit(list, visit)			(TSpecList_EndVisit((list), (visit)))
#define TableCompo_RowListVisitAt(list, pix, visit)		((TTableCompoRow *)(TSpecList_VisitAt((list), (pix), (visit))))
#define TableCompo_RowListVisitFirst(list, visit)		((TTableCompoRow *)(TSpecList_VisitFirst((list), (visit))))
#define TableCompo_RowListVisitNext(list, visit)		((TTableCompoRow *)(TSpecList_VisitNext((list), (visit))))

#define TableCompo_ColumnListInitialize(list) 				(TSpecList_Initialize((list), sizeof(TTableCompoColumn)))
#define TableCompo_ColumnListFinalize(list)				{TSpecList_Finalize((list));}
#define TableCompo_ColumnListIsEmpty(list)					(TSpecList_IsEmpty((list)))
#define TableCompo_ColumnListLength(list)					(TSpecList_Length((list)))
#define TableCompo_ColumnListNth(list, n)					(TSpecList_Nth((list), (n)))
#define TableCompo_ColumnListLockItem(list, pix)			((TTableCompoColumn *)(TSpecList_LockItem((list), (pix))))
#define TableCompo_ColumnListUnlockItem(list, pix)			(TSpecList_UnlockItem((list), (pix)))
#define TableCompo_ColumnListLocateItem(list, pix)			((TTableCompoColumn *)(TSpecList_LocateItem((list), (pix))))
#define TableCompo_ColumnListUnlocateItem(list, pix)		(TSpecList_UnlocateItem((list), (pix)))
#define TableCompo_ColumnListPrepend(list, item)			(TSpecList_Prepend((list), (item)))
#define TableCompo_ColumnListInsertBefore(list, pix, item)	(TSpecList_InsertBefore((list), (pix), (item)))
#define TableCompo_ColumnListAppend(list, item)			(TSpecList_Append((list), (item)))
#define TableCompo_ColumnListRemove(list, pix)				(TSpecList_Remove((list), (pix)))
#define TableCompo_ColumnListBeginVisit(list, pix, visit)	(TSpecList_BeginVisit((list), (pix), (visit)))
#define TableCompo_ColumnListEndVisit(list, visit)			(TSpecList_EndVisit((list), (visit)))
#define TableCompo_ColumnListVisitAt(list, pix, visit)		((TTableCompoColumn *)(TSpecList_VisitAt((list), (pix), (visit))))
#define TableCompo_ColumnListVisitFirst(list, visit)		((TTableCompoColumn *)(TSpecList_VisitFirst((list), (visit))))
#define TableCompo_ColumnListVisitNext(list, visit)		((TTableCompoColumn *)(TSpecList_VisitNext((list), (visit))))

static slim_bool TTableCompo_SelectCell(TWnd self, slim_int in_col, slim_int in_row, slim_bool in_selected);
static slim_bool TableCompo_RebuildSelectionMap(TTableCompoAuxData *auxdata, slim_bool in_row, slim_bool in_delete, slim_int in_pos);

/* class's window behavior function */
static slim_bool
TTableCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TTableCompoAuxData *auxdata;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_HandleInitialize);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	auxdata->fStyle = TWave_TableCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_TableCompo_ClassMode(TWnd_Wave(self));
	TableCompo_RowListInitialize(&auxdata->fRows);
	TableCompo_ColumnListInitialize(&auxdata->fColumns);
	auxdata->fSelectionMap = slim_nil;
	auxdata->fCaretColumn = 0;
	auxdata->fCaretRow = 0;
	auxdata->fEditing = slim_false;
	auxdata->fTotalColumnWidth = -auxdata->fStyle->fVBorderWidth;
	auxdata->fTotalRowHeight = -auxdata->fStyle->fHBorderHeight;
	auxdata->fLastVOffset = 0;
	auxdata->fLastHOffset = 0;
	auxdata->fColumnHeaderHeight = 0;
	auxdata->fRowHeaderWidth = 0;
	if (auxdata->fMode->fDisableScrollBar)
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	TTableCompo_UnlockAuxData(self, ctx);

	/* Base Compo's InitializeHandler must be called */
	ret = WAVE_BASE_WBP(self, &ctx->fTableCompoClass, in_event);
	return ret;
}

static slim_bool
TTableCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_HandleFinalize);
	auxdata = TTableCompo_LockAuxData(self, ctx);
	TableCompo_RowListFinalize(&auxdata->fRows);
	TableCompo_ColumnListFinalize(&auxdata->fColumns);
	if (auxdata->fSelectionMap){
		slim_vhandle_free(auxdata->fSelectionMap);
		auxdata->fSelectionMap = slim_nil;
	}
	TTableCompo_UnlockAuxData(self, ctx);

	/* Base Compo's FinalizeHandler must be called */
	return WAVE_BASE_WBP(self, &ctx->fTableCompoClass, in_event);
}

static slim_bool
TTableCompo_CellRect(TWnd self, slim_int in_col, slim_int in_row, slim_int in_flag, TRect *out_rect)
{
	TTableCompoAuxData *auxdata;
	TRect contents, rrow, rcol, rborder;
	TTableCompoStyle *style;
	slim_int voff, hoff;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_CellRect);
	auxdata = TTableCompo_LockAuxData(self, ctx);
	style = auxdata->fStyle;

	/* calc scrolled offset */
	{
		slim_int vmin, vmax, hmin, hmax;

		voff = hoff = 0;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
				voff = vmin * auxdata->fTotalRowHeight / TWnd_ScrollVRes(self);
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
				hoff = hmin * auxdata->fTotalColumnWidth / TWnd_ScrollHRes(self);
		}
	}

	TWnd_ContentRectX(self, &contents, self);

	{ /* setup row rect */
		TRect_SetRect(&rrow, &contents);
		rrow.fWidth = SLIM_MAX(auxdata->fTotalColumnWidth, contents.fWidth);
		TRect_SetRect(&rborder, &rrow);
		rrow.fHeight = 0;
	}

	if (in_row >= TableCompo_RowListLength(&auxdata->fRows) || in_row < -1) {
		TTableCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}
	if (in_flag & WAVE_TABLECOMPO_SFLAG_ALLCOLUMN) {
		slim_int r;
		TTableCompoRow *row;
		TTableCompoRowListVisit rv;
		if (!TableCompo_RowListBeginVisit(&auxdata->fRows, slim_pix_nil, &rv)) {
			TTableCompo_UnlockAuxData(self, ctx);
			return slim_false;
		}
		row = TableCompo_RowListVisitFirst(&auxdata->fRows, &rv);
		for (r = 0; r < in_row; r++) {
			if (row->fHeight > 0)
				rrow.fY += (row->fHeight + style->fHBorderHeight);
			row = TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
		}
		rrow.fHeight = row->fHeight;
		TableCompo_RowListEndVisit(&auxdata->fRows, &rv);
		TRect_SetRect(out_rect, &rrow);
	} else {
		slim_int nColumn, c, r;
		TTableCompoColumn *col;
		TTableCompoColumnListVisit cv;

		if (in_flag & WAVE_TABLECOMPO_SFLAG_ALLROW) {
			TTableCompoRow *row;
			TTableCompoRowListVisit rv;
			slim_int nRow = TableCompo_RowListLength(&auxdata->fRows);
			if (!TableCompo_RowListBeginVisit(&auxdata->fRows, slim_pix_nil, &rv)) {
				TTableCompo_UnlockAuxData(self, ctx);
				return slim_false;
			}
			rrow.fHeight = 0;
			row = TableCompo_RowListVisitFirst(&auxdata->fRows, &rv);
			for (r = 0; r < nRow; r++) {
				if (row && row->fHeight)
					rrow.fHeight += row->fHeight;
				row = TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
			}
			TableCompo_RowListEndVisit(&auxdata->fRows, &rv);
		} else {
			TTableCompoRow *row;
			TTableCompoRowListVisit rv;
			if (!TableCompo_RowListBeginVisit(&auxdata->fRows, slim_pix_nil, &rv)) {
				TTableCompo_UnlockAuxData(self, ctx);
				return slim_false;
			}
			row = TableCompo_RowListVisitFirst(&auxdata->fRows, &rv);
			rrow.fHeight = row->fHeight;
			for (r = 0; r < in_row; r++) {
				rrow.fY += rrow.fHeight + style->fHBorderHeight;
				row = TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
				if (row->fHeight <= 0) {
					rrow.fHeight = -style->fHBorderHeight;
				} else
					rrow.fHeight = row->fHeight;
			}
			TableCompo_RowListEndVisit(&auxdata->fRows, &rv);
		}

		nColumn = TableCompo_ColumnListLength(&auxdata->fColumns);
		if (in_col >= nColumn || in_col < -1) {
			TTableCompo_UnlockAuxData(self, ctx);
			return slim_false;
		}
		if (!TableCompo_ColumnListBeginVisit(&auxdata->fColumns, slim_pix_nil, &cv)) {
			TTableCompo_UnlockAuxData(self, ctx);
			return slim_false;
		}
		col = TableCompo_ColumnListVisitFirst(&auxdata->fColumns, &cv);
		TRect_SetRect(&rcol, &rrow);
		for (c = 0; c <= in_col; c++) {
			slim_int width;

			width = col->fWidth;
			TRect_SetRect(out_rect, &rcol);
			out_rect->fWidth = width;

			rcol.fX += width + style->fVBorderWidth;
			col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
		}
		TableCompo_ColumnListEndVisit(&auxdata->fColumns, &cv);
	}

	TRect_Offset(out_rect, -hoff, -voff);
	TTableCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

static slim_bool
TTableCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TTableCompo_HandleMouseDown);
	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	return slim_true;
}

static slim_bool
TTableCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int c, r, flag, cflag;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_bool o;
#endif
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleMouseUp);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	cflag = TTableCompo_LocateAuxData(self, ctx)->fFlag;
	TTableCompo_UnlocateAuxData(self, ctx);
	TTableCompo_SetEditMode(self, slim_true);
	if (TTableCompo_CellByPosition(self, in_x, in_y, &c, &r)) {
		flag = WAVE_TABLECOMPO_SFLAG_CLEARALL;
		if (in_event->fModifiers & SLIM_SHIFT_MASK)
			;
		if ((in_event->fModifiers & SLIM_CTRL_MASK)
			&& cflag & WAVE_TABLECOMPO_FLAG_MULTISELECT)
			flag &= ~WAVE_TABLECOMPO_SFLAG_CLEARALL;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		o = TTableCompo_IsSelected(self, c, r);
#else
		TTableCompo_IsSelected(self, c, r);
#endif
		TTableCompo_Select(self, c, r, flag);
		flag = 0;
		if (cflag & WAVE_TABLECOMPO_FLAG_ROWSELECT)
			flag |= WAVE_TABLECOMPO_SFLAG_ALLROW;
		else if (cflag & WAVE_TABLECOMPO_FLAG_COLUMNSELECT)
			flag |= WAVE_TABLECOMPO_SFLAG_ALLCOLUMN;
		TTableCompo_Select(self, c, r, flag);
		TTableCompo_SetCaretPos(self, c, r);
	}

	return slim_true;
}

static slim_bool
TTableCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TTableCompoAuxData *auxdata;
	slim_int c, r, nCol, nRow, editing, cflag;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_HandleKeyPress);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	c = auxdata->fCaretColumn;
	r = auxdata->fCaretRow;
	editing = auxdata->fEditing;
	cflag = auxdata->fFlag;
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	TTableCompo_UnlockAuxData(self, ctx);
	ret = slim_false;
	switch (in_keycode) {
	case SLIM_VK_ESCAPE:
		if (editing) {
			TTableCompo_SetEditMode(self, slim_false);
			ret = slim_true;
		}
		break;
	case SLIM_VK_UP:
		if (editing) {
			ret = slim_true;
			for (r--; r >= 0; r--) {
				slim_int flag, height;

				TTableCompo_RowAttribute(self, r, &height, &flag);
				if (height > 0) {
					TTableCompo_SetCaretPos(self, c, r);
					break;
				}
			}
		}
		break;
	case SLIM_VK_LEFT:
		if (editing) {
			ret = slim_true;
			for (c--; c >= 0; c--) {
				slim_int flag, width;

				TTableCompo_ColumnAttribute(self, c, &width, &flag);
				if (width > 0) {
					TTableCompo_SetCaretPos(self, c, r);
					break;
				}
			}
		}
		break;
	case SLIM_VK_DOWN:
		if (editing) {
			ret = slim_true;
			for (r++; r < nRow; r++) {
				slim_int flag, height;

				TTableCompo_RowAttribute(self, r, &height, &flag);
				if (height > 0) {
					TTableCompo_SetCaretPos(self, c, r);
					break;
				}
			}
		}
		break;
	case SLIM_VK_RIGHT:
		if (editing) {
			ret = slim_true;
			for (c++ ;c < nCol; c++) {
				slim_int flag, width;

				TTableCompo_ColumnAttribute(self, c, &width, &flag);
				if (width > 0) {
					TTableCompo_SetCaretPos(self, c, r);
					break;
				}
			}
		}
		break;
	case SLIM_VK_ENTER:
		if (!editing) {
			TTableCompo_SetEditMode(self, slim_true);
			ret = slim_true;
		}
		break;
	case SLIM_VK_SPACE:
		if (editing) {
			slim_bool o;
			slim_int flag = WAVE_TABLECOMPO_SFLAG_CLEARALL;

			ret = slim_true;
			if (in_event->fModifiers & SLIM_CTRL_MASK)
				flag = 0;
			o =	TTableCompo_IsSelected(self, c, r);
			TTableCompo_Select(self, c, r, flag);
			flag = 0;
			if (cflag & WAVE_TABLECOMPO_FLAG_ROWSELECT)
				flag |= WAVE_TABLECOMPO_SFLAG_ALLROW;
			else if (cflag & WAVE_TABLECOMPO_FLAG_COLUMNSELECT)
				flag |= WAVE_TABLECOMPO_SFLAG_ALLCOLUMN;
			if (o == slim_false)
				TTableCompo_Select(self, c, r, flag);
			else
				TTableCompo_SelectCell(self, c, r, slim_false);
		}
		break;
	default:
		ret = slim_false;
	}
	return ret;
}

static slim_bool
TTableCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TTableCompo_HandleLostFocus);

	TWnd_InvalFrameRect(self);
	TTableCompo_SetEditMode(self, slim_false);

	return slim_true;
}

static slim_bool
TTableCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TTableCompo_HandleGotFocus);

	TWnd_InvalFrameRect(self);

	return slim_true;
}

static slim_bool
TTableCompo_DrawCell(TWnd self, TGraphics *in_g, TFontMetrics *in_met, TRect *in_cell, TRect *in_clip, TTableCompoCellInfo *in_cellinfo, slim_bool in_selected, slim_bool in_caret, slim_bool in_header)
{
	TRect cr;
	slim_int flag, cindex;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	if (in_clip == slim_nil)
		in_clip = in_cell;
	TGraphics_SetClipRect(in_g, in_clip);
	auxdata = TTableCompo_LockAuxData(self, ctx);
	if (in_header) {
		TRect t;
		TRect_SetRect(&t, in_cell);
		TRect_Inset(&t, -auxdata->fStyle->fVBorderWidth, -auxdata->fStyle->fHBorderHeight);
		TGraphics_SetColor(in_g, auxdata->fStyle->fBorderColor);
		TGraphics_FrameRect(in_g, &t, 1);
	}
	TRect_SetRect(&cr, in_cell);
	flag = in_cellinfo->fFlag;
	cindex = -1;
	if (flag & WAVE_TABLECOMPO_CFLAG_COLOR)
		TGraphics_SetColor(in_g, in_cellinfo->fBackgroundColor);
	else {
		if (in_header) {
			TGraphics_SetColor(in_g, auxdata->fStyle->fHeaderBackgroundColor);
		} else {
			cindex = 0;
			if (in_caret)
				cindex |= 1;
			if (in_selected)
				cindex |= 2;
			TGraphics_SetColor(in_g, auxdata->fStyle->fItemBackgroundColor[cindex]);
		}
	}

	if (in_header) {
		TGraphics_Fill3DRect(in_g, &cr, slim_true, 1);
	} else
		TGraphics_FillRect(in_g, &cr);

	TRect_InsetEdgesA(&cr, auxdata->fStyle->fPadding);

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

		if (flag & WAVE_TABLECOMPO_CFLAG_COLOR)
			TGraphics_SetColor(in_g, in_cellinfo->fItemTextColor);
		else if (in_header)
			TGraphics_SetColor(in_g, auxdata->fStyle->fHeaderTextColor);
		else
			TGraphics_SetColor(in_g, auxdata->fStyle->fItemTextColor[cindex]);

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
		if (in_cellinfo->fStringLength < 0)
			TString_Unlock(in_cellinfo->fString.fTS);
	}

	TTableCompo_UnlockAuxData(self, ctx);

	return slim_true;
}


static slim_bool
TTableCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTableCompoAuxData *auxdata;
	TTableCompoStyle *style;
	TTableCompoCellInfo cellinfo;
	TFontMetrics met;
	TRect cr, contents, frame;
	slim_int hoff, voff, cnt, thick;
	TColor color;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_HandleFramePaint);
	auxdata = TTableCompo_LockAuxData(self, ctx);
	style = auxdata->fStyle;

	/* calc scrolled offset */
	voff = hoff = 0;
	{
		slim_int vmin, vmax, hmin, hmax;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
				voff = vmin * auxdata->fTotalRowHeight / TWnd_ScrollVRes(self);
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
				hoff = hmin * auxdata->fTotalColumnWidth / TWnd_ScrollHRes(self);
		}
	}

	/* focused condition */
	TWnd_FrameRectX(self, &frame, self);
	TRect_Offset0(&frame);
	thick = WAVE_EDGE_MIN(style->fMargin);
	if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
		color = TWave_GUIStyle_SystemStyle(TWnd_Wave(self))->fCompoFocusColor;
	} else {
		color = TWnd_BackgroundColor(self);
	}
	TGraphics_SetColor(in_g, color);
	TGraphics_FrameRect(in_g, &frame, thick);
	TRect_Inset(&frame, thick, thick);

	/* Frame margin */
	TGraphics_SetColor(in_g, style->fMarginColor);
	TGraphics_FrameRect(in_g, &frame, WAVE_EDGE_MAX(style->fMargin));

	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
	TWnd_ContentRect(self, &contents);
	if (auxdata->fCellCallback) {
		TRect r, tr;

		if (auxdata->fColumnHeaderHeight) {
			TRect rborder;
			TTableCompoColumnListVisit visit;
			TTableCompoColumnList *list;
			TTableCompoColumn *col;
			slim_int i, nCol;

			cr.fX = style->fMargin[SLIM_EDGE_LEFT];
			cr.fY = style->fMargin[SLIM_EDGE_TOP];
			cr.fHeight = auxdata->fColumnHeaderHeight + style->fHBorderHeight;
			cr.fWidth = contents.fWidth;
			if (auxdata->fRowHeaderWidth)
				cr.fX += auxdata->fRowHeaderWidth + style->fVBorderWidth;
			TRect_SetRect(&r, &cr);
			if (auxdata->fRowHeaderWidth) {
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
			list = &auxdata->fColumns;
			nCol = TableCompo_ColumnListLength(list);
			if (TableCompo_ColumnListBeginVisit(list, slim_pix_nil, &visit)) {
				col = TableCompo_ColumnListVisitFirst(list, &visit);
				for (i = 0; i < nCol; i++) {
					if (col->fWidth <= 0) {
						col = TableCompo_ColumnListVisitNext(list, &visit);
						continue;
					}
					cellinfo.fString.fSS = slim_nil;
					cellinfo.fImage = slim_nil;
					if ((*auxdata->fCellCallback)(self, i, -1, &cellinfo)) {
						if (i == nCol && auxdata->fTotalColumnWidth < contents.fWidth) {
							r.fWidth = contents.fWidth - r.fX;
							if (auxdata->fRowHeaderWidth)
								r.fWidth += auxdata->fRowHeaderWidth + style->fVBorderWidth;
						} else
							r.fWidth = col->fWidth;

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
								TTableCompo_DrawCell(self, in_g, &met, &r, &cr, &cellinfo, slim_false, slim_false, slim_true);
							}
						}
						r.fX += r.fWidth + style->fVBorderWidth;
						(*auxdata->fCellCallback)(self, i, -1, &cellinfo);
					}
					col = TableCompo_ColumnListVisitNext(list, &visit);
				}
				TableCompo_ColumnListEndVisit(list, &visit);
			}
		} else {
			cr.fX = auxdata->fRowHeaderWidth + style->fMargin[SLIM_EDGE_LEFT] + style->fVBorderWidth;
			cr.fY = style->fMargin[SLIM_EDGE_TOP];
			cr.fHeight = auxdata->fColumnHeaderHeight + style->fHBorderHeight;
			cr.fWidth = contents.fWidth;
			TRect_SetRect(&r, &cr);
			if (auxdata->fRowHeaderWidth) {
				r.fX -= 1;
				r.fWidth += 1 * 2;
			}
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_DrawVHLine(in_g, r.fX, r.fY, r.fX + r.fWidth, r.fY, &cnt);
		}

		if (auxdata->fRowHeaderWidth) {
			TRect rborder;
			TTableCompoRowListVisit visit;
			TTableCompoRowList *list;
			TTableCompoRow *row;
			slim_int i, nRow;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
			TRect_SetXYWH(&rborder, 0, 0, 0, 0);
#endif

			cr.fX = style->fMargin[SLIM_EDGE_LEFT];
			cr.fY = style->fMargin[SLIM_EDGE_TOP];
			cr.fWidth = auxdata->fRowHeaderWidth + style->fVBorderWidth;
			cr.fHeight = contents.fHeight;
			if (auxdata->fColumnHeaderHeight)
				cr.fY += auxdata->fColumnHeaderHeight + style->fHBorderHeight;
			TRect_SetRect(&r, &cr);
			if (auxdata->fColumnHeaderHeight) {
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
			list = &auxdata->fRows;
			nRow = TableCompo_RowListLength(list);
			if (TableCompo_RowListBeginVisit(list, slim_pix_nil, &visit)) {
				row = TableCompo_RowListVisitFirst(list, &visit);
				for (i = 0; i < nRow; i++) {
					if (row->fHeight <= 0) {
						row = TableCompo_RowListVisitNext(list, &visit);
						continue;
					}
					cellinfo.fString.fSS = slim_nil;
					cellinfo.fImage = slim_nil;
					if ((*auxdata->fCellCallback)(self, -1, i, &cellinfo)) {
						slim_int intersect;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
						if (row)
#endif
							r.fHeight = row->fHeight;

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
							TTableCompo_DrawCell(self, in_g, &met, &r, &cr, &cellinfo, slim_false, slim_false, slim_true);
						}
						r.fY += r.fHeight + style->fHBorderHeight;
						(*auxdata->fCellCallback)(self, i, -1, &cellinfo);
					}
					row = TableCompo_RowListVisitNext(list, &visit);
				}
				TableCompo_RowListEndVisit(list, &visit);
			}
		} else {
			cr.fX = style->fMargin[SLIM_EDGE_LEFT];
			cr.fY = style->fMargin[SLIM_EDGE_TOP] + auxdata->fColumnHeaderHeight + style->fHBorderHeight;
			cr.fWidth = style->fVBorderWidth;
			cr.fHeight = contents.fHeight;
			TRect_SetRect(&r, &cr);
			if (auxdata->fColumnHeaderHeight) {
				r.fY -= 1;
				r.fHeight += 1 * 2;
			}
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_SetClipRect(in_g, &r);
			TGraphics_DrawVHLine(in_g, r.fX, r.fY, r.fX, r.fY + r.fHeight, &cnt);
		}
	}
	TTableCompo_UnlockAuxData(self, ctx);

	TWnd_FrameRectX(self, &cr, self);
	TRect_Offset0(&cr);
	TGraphics_SetClipRect(in_g, &cr);
	TWnd_ScrollDraw(self, in_g);

	return slim_true;
}

static slim_bool
TTableCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTableCompoAuxData *auxdata;
	TRect contents, rrow, rcol, rborder;
	TTableCompoStyle *style;
	TFontMetrics met;
	slim_int rheight, voff, hoff;
	slim_bool (*cell_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *);
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	rheight = 0;
#endif

	SLIM_ENTER(TTableCompo_HandlePaint);
	auxdata = TTableCompo_LockAuxData(self, ctx);
	style = auxdata->fStyle;
	cell_callback = auxdata->fCellCallback;
	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);

	/* fill background */
	TWnd_ContentRectX(self, &contents, self);
	TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
	TGraphics_FillRect(in_g, &contents);

	/* calc scrolled offset */
	voff = hoff = 0;
	{
		slim_int vmin, vmax, hmin, hmax;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
				voff = vmin * auxdata->fTotalRowHeight / TWnd_ScrollVRes(self);
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
				hoff = hmin * auxdata->fTotalColumnWidth / TWnd_ScrollHRes(self);
		}
	}
	auxdata->fLastHOffset = hoff;
	auxdata->fLastVOffset = voff;
	TRect_Offset(&contents, hoff, voff);

	/* slide X/Y origin to support scroll */
	TGraphics_SetOffset(in_g, -hoff, -voff);

	{ /* setup row rect */
		TRect_SetRect(&rrow, &contents);
		TRect_Offset0(&rrow);
		rrow.fWidth = SLIM_MAX(auxdata->fTotalColumnWidth, contents.fWidth);
		rrow.fHeight = 0;
		TRect_SetRect(&rborder, &rrow);
		rborder.fY -= style->fHBorderHeight;
		rborder.fHeight = style->fHBorderHeight;
	}

	{ /* draw cells */
		slim_int nRow, nColumn, c, r;
		TTableCompoRow *row;
		TTableCompoRowListVisit rv;
		TTableCompoColumn *col;
		TTableCompoColumnListVisit cv;
		TRect cr, tr;
		TTableCompoCellInfo itemInfo;

		nRow = TableCompo_RowListLength(&auxdata->fRows);
		nColumn = TableCompo_ColumnListLength(&auxdata->fColumns);
		if (!TableCompo_RowListBeginVisit(&auxdata->fRows, slim_pix_nil, &rv)
			|| !TableCompo_ColumnListBeginVisit(&auxdata->fColumns, slim_pix_nil, &cv)) {
			TTableCompo_UnlockAuxData(self, ctx);
			return slim_true;
		}
		row = TableCompo_RowListVisitFirst(&auxdata->fRows, &rv);
		for (r = 0; r < nRow; r++) {
			if (row->fHeight <= 0) {
				row = TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
				continue;
			}
			rheight = row->fHeight;
			rrow.fHeight = rheight;
			if (TRect_IntersectRect(&rrow, &contents, &tr)) {
				TRect_SetRect(&rcol, &rrow);
				col = TableCompo_ColumnListVisitFirst(&auxdata->fColumns, &cv);
				for (c = 0; c <= nColumn; c++) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
					slim_int width, flag;
#else
					slim_int width;
#endif
					slim_bool selected;

					if (col) {
						width = col->fWidth;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
						flag = col->fFlag;
#endif
						if (width <= 0) {
							col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
							continue;
						}
					}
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

							caret = (auxdata->fCaretColumn == c) && (auxdata->fCaretRow == r);
							if (c == nColumn) {
								itemInfo.fString.fSS = SLIM_T("");
								itemInfo.fStringLength = 0;
							}
							TTableCompo_DrawCell(self, in_g, &met, &cr, slim_nil, &itemInfo, selected, caret, slim_false);
							if (c != nColumn)
								(*cell_callback)(self, c, r, &itemInfo);
						}
					}
					rcol.fX += width + style->fVBorderWidth;
					col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
				}
			}
			rborder.fY += rheight + style->fHBorderHeight;
			if (r + 1 != nRow || auxdata->fTotalRowHeight < contents.fHeight) {
				TGraphics_SetColor(in_g, style->fBorderColor);
				TGraphics_SetClipRect(in_g, &rborder); /* cancel cliping */
				TGraphics_FillRect(in_g, &rborder);
			}
			rrow.fY += rheight + style->fHBorderHeight;
			row = TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
		}
		if (auxdata->fTotalRowHeight < contents.fHeight) {
			for (;;) {
				if (!TRect_IntersectRect(&rrow, &contents, &tr))
					break;
				TRect_SetRect(&rcol, &rrow);
				col = TableCompo_ColumnListVisitFirst(&auxdata->fColumns, &cv);
				itemInfo.fString.fSS = SLIM_T("");
				itemInfo.fStringLength = 0;
				itemInfo.fFlag = 0;
				for (c = 0; c <= nColumn; c++) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
					slim_int width, flag;
#else
					slim_int width;
#endif

					if (col) {
						width = col->fWidth;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
						flag = col->fFlag;
#endif
						if (width <= 0) {
							col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
							continue;
						}
					}
					if (c == nColumn)
						width = rrow.fWidth - rcol.fX;

					if (TRect_IntersectRect(&rrow, &contents, &tr)) {
						if (cell_callback) {
							TRect_SetRect(&cr, &rcol);
							cr.fWidth = width;

							TTableCompo_DrawCell(self, in_g, &met, &cr, slim_nil, &itemInfo, slim_false, slim_false, slim_false);
						}
					}
					rcol.fX += width + style->fVBorderWidth;
					col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
				}
				rborder.fY += rheight + style->fHBorderHeight;
				if (r + 1 != nRow) {
					TGraphics_SetColor(in_g, style->fBorderColor);
					TGraphics_SetClipRect(in_g, &rborder); /* cancel cliping */
					TGraphics_FillRect(in_g, &rborder);
				}
				rrow.fY += rheight + style->fHBorderHeight;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
				TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
#else
				row = TableCompo_RowListVisitNext(&auxdata->fRows, &rv);
#endif
			}
		}

		if (style->fVBorderWidth) {
			TRect_SetRect(&rborder, &contents);
			rborder.fX -= hoff;
			rborder.fX -= style->fVBorderWidth;
			rborder.fWidth = style->fVBorderWidth;
			col = TableCompo_ColumnListVisitFirst(&auxdata->fColumns, &cv);
			TGraphics_SetColor(in_g, style->fBorderColor);
			TGraphics_SetClipRect(in_g, &contents);
			for (c = 0; c <= nColumn; c++) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
				slim_int width, flag;
#else
				slim_int width;
#endif

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
				width = 0;
#endif

				if (col) {
					width = col->fWidth;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
					flag = col->fFlag;
#endif
					if (width <= 0) {
						col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
						continue;
					}
				}
				if (c == nColumn)
					width = rrow.fWidth - rborder.fX - style->fVBorderWidth;

				TRect_SetRect(&tr, &contents);
				if (TRect_IntersectRect(&rborder, &contents, &tr))
					TGraphics_FillRect(in_g, &rborder);
				rborder.fX += width + style->fVBorderWidth;
				col = TableCompo_ColumnListVisitNext(&auxdata->fColumns, &cv);
			}
			TGraphics_FillRect(in_g, &rborder);
		}
		TableCompo_RowListEndVisit(&auxdata->fRows, &rv);
		TableCompo_ColumnListEndVisit(&auxdata->fColumns, &cv);
	}


	TTableCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

static slim_bool
TTableCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleCalcContentRect);

	auxdata = TTableCompo_LocateAuxData(self, ctx);
	TRect_SetRect(out_content, in_frame);
	TRect_InsetEdgesA(out_content, auxdata->fStyle->fMargin);
	if (auxdata->fRowHeaderWidth) {
		out_content->fX += auxdata->fRowHeaderWidth + auxdata->fStyle->fVBorderWidth;
		out_content->fWidth -= auxdata->fRowHeaderWidth + auxdata->fStyle->fVBorderWidth;
	}
	if (auxdata->fColumnHeaderHeight) {
		out_content->fY += auxdata->fColumnHeaderHeight + auxdata->fStyle->fHBorderHeight;
		out_content->fHeight -= auxdata->fColumnHeaderHeight + auxdata->fStyle->fHBorderHeight;
	}
	TTableCompo_UnlocateAuxData(self, ctx);
	return slim_true;
}

static slim_bool
TTableCompo_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	slim_int min, max;
	TTableCompoAuxData *auxdata;
	TRect cr;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleScrollLineUp);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	TWnd_ContentRect(self, &cr);
	if (in_horizontal) {
		min = auxdata->fLastHOffset;
		min -= cr.fWidth / 10;
		if (min < 0)
			min = 0;
		max = min + cr.fWidth;
		max = Wnd_ScrollRatio(TWnd_ScrollHRes(self), max, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
		min = Wnd_ScrollRatio(TWnd_ScrollHRes(self), min, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
	} else {
		min = auxdata->fLastVOffset;
		min -= cr.fHeight / 10;
		if (min < 0)
			min = 0;
		max = min + cr.fHeight;
		max = Wnd_ScrollRatio(TWnd_ScrollVRes(self), max, auxdata->fTotalRowHeight + auxdata->fStyle->fVBorderWidth);
		min = Wnd_ScrollRatio(TWnd_ScrollVRes(self), min, auxdata->fTotalRowHeight + auxdata->fStyle->fVBorderWidth);
	}
	TTableCompo_UnlockAuxData(self, ctx);
	TWnd_ScrollSetPos(self, in_horizontal, min, max);

	{ /* Post ScrollAbsolute */
		TEvent e;

		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = (slim_int)in_horizontal;
		e.fArg = (slim_opaque)min;
		TWnd_SendEvent(self, &e);
	}

	return slim_true;
}

static slim_bool
TTableCompo_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	slim_int min, max;
	TTableCompoAuxData *auxdata;
	TRect cr;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleScrollLineDown);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	TWnd_ContentRect(self, &cr);
	if (in_horizontal) {
		min = auxdata->fLastHOffset;
		min += cr.fWidth / 10;
		if (min + cr.fWidth > auxdata->fTotalColumnWidth)
			min = auxdata->fTotalColumnWidth - cr.fWidth;
		max = min + cr.fWidth;
		max = Wnd_ScrollRatio(TWnd_ScrollHRes(self), max, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
		min = Wnd_ScrollRatio(TWnd_ScrollHRes(self), min, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
	} else {
		min = auxdata->fLastVOffset;
		min += cr.fHeight / 10;
		if (min + cr.fHeight > auxdata->fTotalRowHeight)
			min = auxdata->fTotalRowHeight - cr.fHeight;
		max = min + cr.fHeight;
		max = Wnd_ScrollRatio(TWnd_ScrollVRes(self), max, auxdata->fTotalRowHeight + auxdata->fStyle->fVBorderWidth);
		min = Wnd_ScrollRatio(TWnd_ScrollVRes(self), min, auxdata->fTotalRowHeight + auxdata->fStyle->fVBorderWidth);
	}
	TTableCompo_UnlockAuxData(self, ctx);
	TWnd_ScrollSetPos(self, in_horizontal, min, max);

	{ /* Post ScrollAbsolute */
		TEvent e;

		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = (slim_int)in_horizontal;
		e.fArg = (slim_opaque)min;
		TWnd_SendEvent(self, &e);
	}

	return slim_true;
}

static slim_bool
TTableCompo_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	slim_int min, max;
	TTableCompoAuxData *auxdata;
	TRect cr;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleScrollPageUp);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	TWnd_ContentRect(self, &cr);
	if (in_horizontal) {
		min = auxdata->fLastHOffset;
		min -= cr.fWidth;
		if (min < 0)
			min = 0;
		max = min + cr.fWidth;
		max = Wnd_ScrollRatio(TWnd_ScrollHRes(self), max, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
		min = Wnd_ScrollRatio(TWnd_ScrollHRes(self), min, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
	} else {
		min = auxdata->fLastVOffset;
		min -= cr.fHeight;
		if (min < 0)
			min = 0;
		max = min + cr.fHeight;
		max = Wnd_ScrollRatio(TWnd_ScrollVRes(self), max, auxdata->fTotalRowHeight + auxdata->fStyle->fVBorderWidth);
		min = Wnd_ScrollRatio(TWnd_ScrollVRes(self), min, auxdata->fTotalRowHeight + auxdata->fStyle->fVBorderWidth);
	}
	TTableCompo_UnlockAuxData(self, ctx);
	TWnd_ScrollSetPos(self, in_horizontal, min, max);

	{ /* Post ScrollAbsolute */
		TEvent e;

		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = (slim_int)in_horizontal;
		e.fArg = (slim_opaque)min;
		TWnd_SendEvent(self, &e);
	}

	return slim_true;
}

static slim_bool
TTableCompo_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	slim_int min, max;
	TTableCompoAuxData *auxdata;
	TRect cr;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleScrollPageDown);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	TWnd_ContentRect(self, &cr);
	if (in_horizontal) {
		min = auxdata->fLastHOffset;
		min += cr.fWidth;
		if (min + cr.fWidth > auxdata->fTotalColumnWidth)
			min = auxdata->fTotalColumnWidth - cr.fWidth;
		max = min + cr.fWidth;
		max = Wnd_ScrollRatio(TWnd_ScrollHRes(self), max, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
		min = Wnd_ScrollRatio(TWnd_ScrollHRes(self), min, auxdata->fTotalColumnWidth + auxdata->fStyle->fHBorderHeight);
	} else {
		min = auxdata->fLastVOffset;
		min += cr.fHeight;
		if (min + cr.fHeight > auxdata->fTotalRowHeight)
			min = auxdata->fTotalRowHeight - cr.fHeight;
		max = min + cr.fHeight;
		max = Wnd_ScrollRatio(TWnd_ScrollVRes(self), max, auxdata->fTotalRowHeight/* + auxdata->fStyle->fVBorderWidth*/);
		min = Wnd_ScrollRatio(TWnd_ScrollVRes(self), min, auxdata->fTotalRowHeight/* + auxdata->fStyle->fVBorderWidth*/);
	}
	TTableCompo_UnlockAuxData(self, ctx);
	TWnd_ScrollSetPos(self, in_horizontal, min, max);

	{ /* Post ScrollAbsolute */
		TEvent e;

		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = (slim_int)in_horizontal;
		e.fArg = (slim_opaque)min;
		TWnd_SendEvent(self, &e);
	}

	return slim_true;
}

static slim_bool
TTableCompo_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event)
{
	TRect ir;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int off, min, max;
#else
	slim_int min, max;
#endif
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_HandleScrollAbsolute);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	if (in_horizontal) {
		TWnd_ScrollPos(self, in_horizontal, &min, &max);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		off = in_pos * auxdata->fTotalColumnWidth / TWnd_ScrollHRes(self);
#endif
		TWnd_ContentRect(self, &ir);
		TWnd_InvalRect(self, &ir);

		if (auxdata->fColumnHeaderHeight) {
			TWnd_FrameRectX(self, &ir, self);
			ir.fY += auxdata->fStyle->fMargin[SLIM_EDGE_TOP];
			ir.fHeight = auxdata->fColumnHeaderHeight + auxdata->fStyle->fHBorderHeight;
			ir.fX += auxdata->fStyle->fMargin[SLIM_EDGE_LEFT] + auxdata->fRowHeaderWidth + auxdata->fStyle->fVBorderWidth;
			ir.fWidth -= WAVE_EDGE_WIDTH(auxdata->fStyle->fMargin) + auxdata->fRowHeaderWidth + auxdata->fStyle->fVBorderWidth;

			TWnd_InvalRect(self, &ir);
		}
	} else {
		TWnd_ScrollPos(self, in_horizontal, &min, &max);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		off = in_pos * auxdata->fTotalRowHeight / TWnd_ScrollVRes(self);
#endif
		TWnd_ContentRect(self, &ir);
		TWnd_InvalRect(self, &ir);
		if (auxdata->fRowHeaderWidth) {
			TWnd_FrameRectX(self, &ir, self);
			ir.fX += auxdata->fStyle->fMargin[SLIM_EDGE_LEFT];
			ir.fWidth = auxdata->fRowHeaderWidth + auxdata->fStyle->fVBorderWidth;
			ir.fY += auxdata->fStyle->fMargin[SLIM_EDGE_TOP] + auxdata->fColumnHeaderHeight + auxdata->fStyle->fHBorderHeight;
			ir.fHeight -= WAVE_EDGE_HEIGHT(auxdata->fStyle->fMargin) + auxdata->fColumnHeaderHeight + auxdata->fStyle->fHBorderHeight;

			TWnd_InvalRect(self, &ir);
		}
	}
	TTableCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TTableCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	slim_bool editing;
	slim_int c, r, nCol, nRow, flag, mask;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TTableCompo_HandleUpdateGuidance : %08x", self)); */

	auxdata = TTableCompo_LockAuxData(self, ctx);
	editing = auxdata->fEditing;
	c = auxdata->fCaretColumn;
	r = auxdata->fCaretRow;
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	TTableCompo_UnlockAuxData(self, ctx);

	/* If someone already set guidance information, preserve this */
	flag = inout_event->fKeyCode;
	mask = inout_event->fKeyChar;
	if (editing) {
		flag &= ~(SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
		if (nRow > 1) {
			if (r > 0)
				flag |= SLIM_GUIDANCE_UP;
			if (r < nRow)
				flag |= SLIM_GUIDANCE_DOWN;
		}
		if (nCol > 1) {
			if (c > 0)
				flag |= SLIM_GUIDANCE_LEFT;
			if (c < nCol)
				flag |= SLIM_GUIDANCE_RIGHT;
		}
		flag |= SLIM_GUIDANCE_CANCEL;
		mask |= (SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
	} else {
		flag &= ~(SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_CANCEL);
		flag |= SLIM_GUIDANCE_ENTER;
		mask |= (SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
	}
	inout_event->fKeyCode = flag;
	inout_event->fKeyChar = mask;
	inout_event->fModifiers = WAVE_COMPO_TYPE_TABLE;
	inout_event->fArg = self;

	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

static slim_bool
TTableCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTableCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TTableCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TTableCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TTableCompo_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTableCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TTableCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TTableCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TTableCompo_HandleMouseUp);
/*	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TTableCompo_HandleKeyRelease); */
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TTableCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TTableCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TTableCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEUP, in_event, TTableCompo_HandleScrollLineUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEDOWN, in_event, TTableCompo_HandleScrollLineDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEUP, in_event, TTableCompo_HandleScrollPageUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEDOWN, in_event, TTableCompo_HandleScrollPageDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLABSOLUTE, in_event, TTableCompo_HandleScrollAbsolute);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TTableCompo_HandleUpdateGuidance);
#endif
	default:
		{
			TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
			return WAVE_BASE_WBP(self, &ctx->fTableCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_TableCompo_RegisterClass(TWave *in_wave)
{
	TTableCompoContext *ctx;
	SLIM_ENTER(TWave_TableCompo_RegisterClass);

	ctx = (TTableCompoContext *)slim_memory_alloc(sizeof(TTableCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE, (slim_opaque)ctx);
	ctx->fTableCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fTableCompoClass, -1,
									sizeof(TTableCompoAuxData), TTableCompo_WndBehaviorProc);
	ctx->fTableCompoClass.fClassStyle = (slim_opaque)&ctx->fTableCompoStyle;
	ctx->fTableCompoClass.fClassMode = (slim_opaque)&ctx->fTableCompoMode;
	TWave_WndClass_SetClassName(in_wave, ctx->fTableCompoClassHandle, SLIM_T("TableCompo"));

	ctx->fTableCompoStyle.fMarginColor = SLIM_COLOR_BLACK;
	ctx->fTableCompoStyle.fBorderColor = SLIM_COLOR_BLACK;
	ctx->fTableCompoStyle.fHeaderBackgroundColor = SLIM_COLOR_LIGHTGRAY;
	ctx->fTableCompoStyle.fHeaderTextColor = SLIM_COLOR_BLACK;

	ctx->fTableCompoStyle.fItemBackgroundColor[0] = SLIM_COLOR_WHITE;
	ctx->fTableCompoStyle.fItemBackgroundColor[1] = SLIM_COLOR_ORANGE;
	ctx->fTableCompoStyle.fItemBackgroundColor[2] = SLIM_COLOR_BLACK;
	ctx->fTableCompoStyle.fItemBackgroundColor[3] = SLIM_COLOR_ORANGE;
	ctx->fTableCompoStyle.fItemTextColor[0] = SLIM_COLOR_BLACK;
	ctx->fTableCompoStyle.fItemTextColor[1] = SLIM_COLOR_BLACK;
	ctx->fTableCompoStyle.fItemTextColor[2] = SLIM_COLOR_WHITE;
	ctx->fTableCompoStyle.fItemTextColor[3] = SLIM_COLOR_BLACK;

	ctx->fTableCompoStyle.fVBorderWidth = WAVE_TABLECOMPO_VBORDERWIDTH;
	ctx->fTableCompoStyle.fHBorderHeight = WAVE_TABLECOMPO_HBORDERWIDTH;
	ctx->fTableCompoStyle.fMargin[SLIM_EDGE_LEFT] = WAVE_TABLECOMPO_MARGIN;
	ctx->fTableCompoStyle.fMargin[SLIM_EDGE_TOP] = WAVE_TABLECOMPO_MARGIN;
	ctx->fTableCompoStyle.fMargin[SLIM_EDGE_RIGHT] = WAVE_TABLECOMPO_MARGIN;
	ctx->fTableCompoStyle.fMargin[SLIM_EDGE_BOTTOM] = WAVE_TABLECOMPO_MARGIN;
	ctx->fTableCompoStyle.fPadding[SLIM_EDGE_LEFT] = WAVE_TABLECOMPO_ITEMPADDING_LEFT;
	ctx->fTableCompoStyle.fPadding[SLIM_EDGE_TOP] = WAVE_TABLECOMPO_ITEMPADDING_TOP;
	ctx->fTableCompoStyle.fPadding[SLIM_EDGE_RIGHT] = WAVE_TABLECOMPO_ITEMPADDING_RIGHT;
	ctx->fTableCompoStyle.fPadding[SLIM_EDGE_BOTTOM] = WAVE_TABLECOMPO_ITEMPADDING_BOTTOM;
	ctx->fTableCompoMode.fDisableScrollBar = slim_false;
	ctx->fTableCompoMode.fNoHideVScrollBar = slim_false;
	ctx->fTableCompoMode.fNoHideHScrollBar = slim_false;

	return &ctx->fTableCompoClass;
}

void
TWave_TableCompo_UnregisterClass(TWave *in_wave)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE, slim_nil);
}

TTableCompoStyle *
TWave_TableCompo_ClassStyle(TWave *in_wave)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TWave_TableCompo_ClassStyle);

	return (TTableCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fTableCompoClassHandle);
}

TTableCompoStyle *
TWave_TableCompo_ClassDefaultStyle(TWave *in_wave)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TWave_TableCompo_ClassDefaultStyle);

	return (TTableCompoStyle *)&ctx->fTableCompoStyle;
}

TTableCompoMode *
TWave_TableCompo_ClassMode(TWave *in_wave)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TWave_TableCompo_ClassMode);

	return (TTableCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fTableCompoClassHandle);
}

TWndClassHandle
TWave_TableCompo_ClassHandle(TWave *in_wave)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE);
	return ctx->fTableCompoClassHandle;
}

TWnd
TWave_TableCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_flag, slim_bool (*in_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *))
{
	SLIM_ENTER(TWave_TableCompo_New);
	return TWave_TableCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_flag, in_callback, 0, 0);
}

TWnd
TWave_TableCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_flag, slim_bool (*in_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *), slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TABLE);
	slim_int default_flag = WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN | WAVE_WNDFLAG_VISIBLE;
	slim_int flag;

	SLIM_ENTER(TWave_TableCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fTableCompoClass, slim_nil, 0,
			flag, in_bounds, slim_nil);
	if (ret) {
		TTableCompoAuxData *pAuxData = TTableCompo_LocateAuxData(ret, ctx);
		
		pAuxData->fFlag = in_flag;
		pAuxData->fCellCallback = in_callback;
		TTableCompo_UnlocateAuxData(ret, ctx);
		TWnd_SetSkinID(ret, WAVE_SKIN_TABLE);
	}

	return ret;
}

slim_bool
TTableCompo_SetAttribute(TWnd self, slim_int in_flag, slim_bool (*in_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *))
{
	TTableCompoAuxData *pAuxData;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_SetAttribute);

	pAuxData = TTableCompo_LocateAuxData(self, ctx);
	pAuxData->fFlag = in_flag;
	pAuxData->fCellCallback = in_callback;
	TTableCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

slim_bool
TTableCompo_Attribute(TWnd self, slim_int *out_flag, slim_bool (**out_callback)(TWnd, slim_int, slim_int, TTableCompoCellInfo *))
{
	TTableCompoAuxData *pAuxData;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_Attribute);

	pAuxData = TTableCompo_LocateAuxData(self, ctx);
	if (out_flag)
		*out_flag = pAuxData->fFlag;
	if (out_callback)
		*out_callback = pAuxData->fCellCallback;
	TTableCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

slim_bool
TTableCompo_UpdateScrollStatus(TWnd self)
{
	TRect cr;
	slim_int flag;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	TTableCompoAuxData *auxdata = TTableCompo_LockAuxData(self, ctx);

	TWnd_AndFlag(self, ~WAVE_WNDFLAG_VSCROLL);
	TWnd_CalcContentRect(self);
	TWnd_ContentRect(self, &cr);
	if (cr.fHeight < auxdata->fTotalRowHeight) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
		TWnd_ScrollSetPos(self, slim_false, 0, Wnd_ScrollRatio(TWnd_ScrollVRes(self), cr.fHeight, auxdata->fTotalRowHeight + auxdata->fStyle->fHBorderHeight));
		TWnd_CalcContentRect(self);
	} else if (auxdata->fMode->fNoHideVScrollBar) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
		TWnd_ScrollSetPos(self, slim_false, 0, 0);
		TWnd_CalcContentRect(self);
	}

	TWnd_AndFlag(self, ~WAVE_WNDFLAG_HSCROLL);
	TWnd_CalcContentRect(self);
	TWnd_ContentRect(self, &cr);
	if (cr.fWidth < auxdata->fTotalColumnWidth) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_HSCROLL);
		TWnd_ScrollSetPos(self, slim_true, 0, Wnd_ScrollRatio(TWnd_ScrollHRes(self), cr.fWidth, auxdata->fTotalColumnWidth + auxdata->fStyle->fVBorderWidth));
		TWnd_CalcContentRect(self);
	} else if (auxdata->fMode->fNoHideHScrollBar) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_HSCROLL);
		TWnd_ScrollSetPos(self, slim_true, 0, 0);
		TWnd_CalcContentRect(self);
	}

	TTableCompo_UnlockAuxData(self, ctx);
	flag = TWnd_Flag(self);
	if ((flag & WAVE_WNDFLAG_HSCROLL)
		&& !(flag & WAVE_WNDFLAG_VSCROLL))
		return slim_true;
	return slim_false;
}

slim_bool
TTableCompo_RowNew(TWnd self, slim_int in_pos, slim_int in_height, slim_int in_flag)
{
	slim_pix pix;
	TTableCompoAuxData *auxdata;
	TTableCompoRowList *list;
	TTableCompoRow item;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_RowNew);

	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);

	if (in_pos == -1) {
		auxdata->fColumnHeaderHeight = in_height;
		TTableCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}

	list = &auxdata->fRows;
	item.fHeight = in_height;
	item.fFlag = in_flag;
	if (in_pos < 0) {
		SLIM_ASSERT(in_pos == -1);
		in_pos = TableCompo_RowListLength(list);
		pix = TableCompo_RowListAppend(list, &item);
	} else {
		if (in_pos == 0) {
			pix = TableCompo_RowListPrepend(list, &item);
		} else {
			SLIM_ASSERT(in_pos >= 0 && in_pos <= TableCompo_RowListLength(list));
			pix = TableCompo_RowListNth(list, in_pos);
			pix = TableCompo_RowListInsertBefore(list, pix, &item);
		}
	}
	if (pix != slim_pix_nil) {
		if (in_height)
			auxdata->fTotalRowHeight += in_height + auxdata->fStyle->fHBorderHeight;
		TableCompo_RebuildSelectionMap(auxdata, slim_true, slim_false, in_pos);
	}

	TTableCompo_UnlockAuxData(self, ctx);

	/* update scroll bar status */
	if (TTableCompo_UpdateScrollStatus(self))
		TTableCompo_UpdateScrollStatus(self);
	
	return pix != slim_pix_nil ? slim_true : slim_false;
}

slim_bool
TTableCompo_RowDelete(TWnd self, slim_int in_pos)
{
	TTableCompoAuxData *auxdata;
	TTableCompoRowList *list;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_RowDelete);

	SLIM_ASSERT(self != slim_nil);

	ret = slim_false;
	if (in_pos >= 0) {
		TTableCompoRow *row;
		slim_pix pix;
		slim_int height;

		auxdata = TTableCompo_LockAuxData(self, ctx);
		list = &auxdata->fRows;
		pix = TableCompo_RowListNth(list, in_pos);
		if (pix != slim_pix_nil) {
			row = TableCompo_RowListLocateItem(list, pix);
			height = row->fHeight;
			TableCompo_RowListUnlocateItem(list, pix);
			TableCompo_RowListRemove(list, pix);
			ret = slim_true;
			if (height)
				auxdata->fTotalRowHeight -= height + auxdata->fStyle->fHBorderHeight;
			TableCompo_RebuildSelectionMap(auxdata, slim_true, slim_true, in_pos);
		}
		TTableCompo_UnlockAuxData(self, ctx);
		if (TTableCompo_UpdateScrollStatus(self))
			TTableCompo_UpdateScrollStatus(self);
	}
	return ret;
}

slim_bool
TTableCompo_RowAttribute(TWnd self, slim_int in_pos, slim_int *out_height, slim_int *out_flag)
{
	TTableCompoAuxData *auxdata;
	TTableCompoRowList *list;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_RowAttribute);

	SLIM_ASSERT(self != slim_nil);

	ret = slim_false;
	if (in_pos >= 0) {
		TTableCompoRow *row;
		slim_pix pix;

		auxdata = TTableCompo_LockAuxData(self, ctx);
		list = &auxdata->fRows;
		pix = TableCompo_RowListNth(list, in_pos);
		if (pix != slim_pix_nil) {
			row = TableCompo_RowListLocateItem(list, pix);
			*out_height = row->fHeight;
			*out_flag = row->fFlag;
			TableCompo_RowListUnlocateItem(list, pix);
			ret = slim_true;
		}
		TTableCompo_UnlockAuxData(self, ctx);
	} else if (in_pos == -1) {
		*out_height = TTableCompo_LocateAuxData(self, ctx)->fColumnHeaderHeight;
		TTableCompo_UnlocateAuxData(self, ctx);
		*out_flag = 0;
		ret = slim_true;
	}
	return ret;
}

slim_bool
TTableCompo_RowSetAttribute(TWnd self, slim_int in_pos, slim_int in_height, slim_int in_flag)
{
	TTableCompoAuxData *auxdata;
	TTableCompoRowList *list;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_SetRowAttribute);

	SLIM_ASSERT(self != slim_nil);

	ret = slim_false;
	if (in_pos >= 0) {
		TTableCompoRow *row;
		slim_pix pix;

		auxdata = TTableCompo_LockAuxData(self, ctx);
		list = &auxdata->fRows;
		pix = TableCompo_RowListNth(list, in_pos);
		if (pix != slim_pix_nil) {
			row = TableCompo_RowListLocateItem(list, pix);
			auxdata->fTotalRowHeight -= row->fHeight;
			row->fHeight = in_height;
			row->fFlag = in_flag;
			auxdata->fTotalRowHeight += row->fHeight;
			TableCompo_RowListUnlocateItem(list, pix);
			ret = slim_true;
		}
		TTableCompo_UnlockAuxData(self, ctx);
	}
	return ret;
}

slim_bool
TTableCompo_ColumnNew(TWnd self, slim_int in_pos, slim_int in_width, slim_int in_flag)
{
	slim_pix pix;
	TTableCompoAuxData *auxdata;
	TTableCompoColumnList *list;
	TTableCompoColumn col;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_ColumnNew);

	SLIM_ASSERT(self != slim_nil);
	auxdata = TTableCompo_LockAuxData(self, ctx);
	if (in_pos == -1) {
		auxdata->fRowHeaderWidth = in_width;
		TTableCompo_UnlockAuxData(self, ctx);
		return slim_true;
	}
	list = &auxdata->fColumns;

	col.fWidth = in_width;
	col.fFlag = in_flag;
	if (in_pos < 0) {
		SLIM_ASSERT(in_pos == -1);
		in_pos = TableCompo_ColumnListLength(list);
		pix = TableCompo_ColumnListAppend(list, &col);
	} else {
		if (in_pos == 0) {
			pix = TableCompo_ColumnListPrepend(list, &col);
		} else {
			SLIM_ASSERT(in_pos >= 0 && in_pos <= TableCompo_ColumnListLength(list));
			pix = TableCompo_ColumnListNth(list, in_pos);
			pix = TableCompo_ColumnListInsertBefore(list, pix, &col);
		}
	}
	if (pix != slim_pix_nil) {
		if (in_width)
			auxdata->fTotalColumnWidth += in_width + auxdata->fStyle->fVBorderWidth;
		TableCompo_RebuildSelectionMap(auxdata, slim_false, slim_false, in_pos);
	}

	TTableCompo_UnlockAuxData(self, ctx);
	if (!TTableCompo_UpdateScrollStatus(self))
		TTableCompo_UpdateScrollStatus(self);

	return pix != slim_pix_nil ? slim_true : slim_false;
}

slim_bool
TTableCompo_ColumnDelete(TWnd self, slim_int in_pos)
{
	TTableCompoAuxData *auxdata;
	TTableCompoColumnList *list;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_ColumnDelete);

	SLIM_ASSERT(self != slim_nil);

	ret = slim_false;
	if (in_pos >= 0) {
		slim_pix pix;
		slim_int width;
		TTableCompoColumn *col;

		auxdata = TTableCompo_LockAuxData(self, ctx);
		list = &auxdata->fColumns;
		pix = TableCompo_ColumnListNth(list, in_pos);
		if (pix != slim_pix_nil) {
			col = TableCompo_ColumnListLocateItem(list, pix);
			width = col->fWidth;
			TableCompo_ColumnListUnlocateItem(list, pix);
			TableCompo_ColumnListRemove(list, pix);
			ret = slim_true;
			if (width)
				auxdata->fTotalColumnWidth -= width + auxdata->fStyle->fVBorderWidth;
			TableCompo_RebuildSelectionMap(auxdata, slim_false, slim_true, in_pos);
		}
		TTableCompo_UnlockAuxData(self, ctx);
		if (!TTableCompo_UpdateScrollStatus(self))
			TTableCompo_UpdateScrollStatus(self);
	}
	return ret;
}

slim_bool
TTableCompo_ColumnAttribute(TWnd self, slim_int in_pos, slim_int *out_width, slim_int *out_flag)
{
	TTableCompoAuxData *auxdata;
	TTableCompoColumnList *list;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_ColumnAttribute);

	SLIM_ASSERT(self != slim_nil);

	ret = slim_false;
	if (in_pos >= 0) {
		TTableCompoColumn *col;
		slim_pix pix;

		auxdata = TTableCompo_LockAuxData(self, ctx);
		list = &auxdata->fColumns;
		pix = TableCompo_ColumnListNth(list, in_pos);
		if (pix != slim_pix_nil) {
			col = TableCompo_ColumnListLocateItem(list, pix);
			*out_width = col->fWidth;
			*out_flag = col->fFlag;
			TableCompo_ColumnListUnlocateItem(list, pix);
			ret = slim_true;
		}
		TTableCompo_UnlockAuxData(self, ctx);
	} else if (in_pos == -1) {
		*out_width = TTableCompo_LocateAuxData(self, ctx)->fRowHeaderWidth;
		TTableCompo_UnlocateAuxData(self, ctx);
		*out_flag = 0;
		ret = slim_true;
	}
	return ret;
}

slim_bool
TTableCompo_ColumnSetAttribute(TWnd self, slim_int in_pos, slim_int in_width, slim_int in_flag)
{
	TTableCompoAuxData *auxdata;
	TTableCompoColumnList *list;
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_SetColumnAttribute);

	SLIM_ASSERT(self != slim_nil);

	ret = slim_false;
	if (in_pos >= 0) {
		TTableCompoColumn *col;
		slim_pix pix;

		auxdata = TTableCompo_LockAuxData(self, ctx);
		list = &auxdata->fColumns;
		pix = TableCompo_ColumnListNth(list, in_pos);
		if (pix != slim_pix_nil) {
			col = TableCompo_ColumnListLocateItem(list, pix);
			auxdata->fTotalColumnWidth -= col->fWidth;
			col->fWidth = in_width;
			col->fFlag = in_flag;
			auxdata->fTotalColumnWidth += col->fWidth;
			TableCompo_ColumnListUnlocateItem(list, pix);
			ret = slim_true;
		}
		TTableCompo_UnlockAuxData(self, ctx);
	}
	return ret;
}

slim_int
TTableCompo_Rows(TWnd self)
{
	slim_int ret;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_Rows);

	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	ret = TableCompo_RowListLength(&auxdata->fRows);
	TTableCompo_UnlockAuxData(self, ctx);
	
	return ret;
}


slim_int
TTableCompo_Columns(TWnd self)
{
	slim_int ret;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_Columns);

	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	ret = TableCompo_ColumnListLength(&auxdata->fColumns);
	TTableCompo_UnlockAuxData(self, ctx);
	
	return ret;
}
void
TWave_TableCompo_MinSize(TWave *in_wave, TGUIStyle *in_wndstyle, TTableCompoStyle *in_style, slim_int *out_width, slim_int *out_height, slim_int *out_itemwidth, slim_int *out_itemheight)
{
	SLIM_ENTER(TWave_TableCompo_MinSize);

	if (in_style == slim_nil)
		in_style = TWave_TableCompo_ClassStyle(in_wave);
	if (out_width)
		*out_width = WAVE_EDGE_WIDTH(in_style->fMargin);
	if (out_height)
		*out_height = WAVE_EDGE_HEIGHT(in_style->fMargin);
	if (out_itemwidth)
		*out_itemwidth = WAVE_EDGE_WIDTH(in_style->fPadding);
	if (out_itemheight)
		*out_itemheight = WAVE_EDGE_HEIGHT(in_style->fPadding);
}

static slim_bool
TTableCompo_SelectCell(TWnd self, slim_int in_col, slim_int in_row, slim_bool in_selected)
{
	slim_int nCol, nRow;
	slim_bool ret;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_SelectedCell);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	ret = slim_false;
	if ((in_col >= 0 && in_col < nCol)
		&& (in_row >= 0 && in_row < nRow)) {

		if (auxdata->fSelectionMap == slim_nil) {
			auxdata->fSelectionMap = slim_vhandle_zeroalloc(nCol * nRow * sizeof(slim_byte));
		}
		if (auxdata->fSelectionMap) {
			slim_byte *p;
			
			p = slim_vhandle_locate(auxdata->fSelectionMap);
			p[nCol * in_row + in_col] = (slim_byte)in_selected;
			slim_vhandle_unlocate(auxdata->fSelectionMap);
			ret = slim_true;
		}
	}
	TTableCompo_UnlockAuxData(self, ctx);
	return ret;
}

/* Rebuild selection map */
static slim_bool
TableCompo_RebuildSelectionMap(TTableCompoAuxData *auxdata, slim_bool in_row, slim_bool in_delete, slim_int in_pos)
{
	slim_byte *p;
	slim_int i, nCol, nRow;

	/* If there is not,  nothing to do */
	if (auxdata->fSelectionMap == slim_nil)
		return slim_true;
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	if (nRow == 0 || nCol == 0) {
		/* If result table come to be empty,  delete selection map */
		slim_vhandle_free(auxdata->fSelectionMap);
		auxdata->fSelectionMap = slim_nil;
		return slim_true;
	}

	if (in_row) {
		if (in_delete) {
			if (in_pos != nRow) {
				p = slim_vhandle_locate(auxdata->fSelectionMap);
				p = &p[nCol * in_pos];
				slim_memmove(p, &p[nCol], nCol * (nRow - in_pos) * sizeof(slim_byte));
				slim_vhandle_unlocate(auxdata->fSelectionMap);
			}
			if (!slim_vhandle_realloc(auxdata->fSelectionMap, nCol * nRow * sizeof(slim_byte)))
				/* TODO */;
		} else {
			if (!slim_vhandle_realloc(auxdata->fSelectionMap, nCol * nRow * sizeof(slim_byte)))
				return slim_false;
			if (in_pos != nRow - 1) {
				p = slim_vhandle_locate(auxdata->fSelectionMap);
				p = &p[nCol * in_pos];
				slim_memmove(&p[nCol], p, nCol * (nRow - 1 - in_pos) * sizeof(slim_byte));
				slim_memset(p, 0, nCol * sizeof(slim_byte));
				slim_vhandle_unlocate(auxdata->fSelectionMap);
			} else {
				p = slim_vhandle_locate(auxdata->fSelectionMap);
				p = &p[nCol * in_pos];
				slim_memset(p, 0, nCol * sizeof(slim_byte));
				slim_vhandle_unlocate(auxdata->fSelectionMap);
			}
		}
	} else {
		if (in_delete) {
			p = slim_vhandle_locate(auxdata->fSelectionMap);
			p = &p[in_pos];
			for (i = 0; i < nRow - 1; i++) {
				slim_memmove(p, p + i + 1, nCol * sizeof(slim_byte));
				p += nCol;
			}
			slim_memmove(p, p + i + 1, (nCol - in_pos) * sizeof(slim_byte));
			slim_vhandle_unlocate(auxdata->fSelectionMap);
			if (!slim_vhandle_realloc(auxdata->fSelectionMap, nCol * nRow * sizeof(slim_byte)))
				/* TODO */;
		} else {
			if (!slim_vhandle_realloc(auxdata->fSelectionMap, nCol * nRow * sizeof(slim_byte)))
				return slim_false;
			p = slim_vhandle_locate(auxdata->fSelectionMap);
			p = &p[(nRow - 1) * (nCol - 1) + in_pos];
			i = nRow - 1;
			slim_memmove(p + i + 1, p, ((nCol - 1) - in_pos) * sizeof(slim_byte));
			*(p + i) = 0;
			p -= nCol - 1;
			i--;
			for (/* nop */; i >= 0; i--) {
				slim_memmove(p + i + 1, p, (nCol - 1) * sizeof(slim_byte));
				*(p + i) = 0;
				p -= nCol - 1;
			}
			slim_vhandle_unlocate(auxdata->fSelectionMap);
		}
	}
	return slim_true;
}

slim_bool
TTableCompo_IsSelected(TWnd self, slim_int in_col, slim_int in_row)
{
	slim_int nCol, nRow;
	slim_bool ret;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_IsSelected);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	ret = slim_false;
	if ((in_col >= 0 && in_col < nCol)
		&& (in_row >= 0 && in_row < nRow)) {

		if (auxdata->fSelectionMap) {
			slim_byte *p;

			p = slim_vhandle_locate(auxdata->fSelectionMap);
			ret = p[nCol * in_row + in_col];
			slim_vhandle_unlocate(auxdata->fSelectionMap);
		}
	}
	TTableCompo_UnlockAuxData(self, ctx);
	return ret;
}


slim_bool
TTableCompo_Select(TWnd self, slim_int in_col, slim_int in_row, slim_int in_flag)
{
	TRect ir;
	TTableCompoAuxData *auxdata;
	slim_int nCol, nRow, c, r;
	slim_bool bSel, bNewSel;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_Select);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);

	if (in_flag & WAVE_TABLECOMPO_SFLAG_CLEARALL) {
		for (c = 0; c < nCol; c++) {
			for (r = 0; r < nRow; r++) {
				bSel = TTableCompo_IsSelected(self, c, r);
				if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)
					bNewSel = bSel ? slim_false : slim_true;
				else
					bNewSel = slim_false;
				if (bSel != bNewSel) {
					TTableCompo_SelectCell(self, c, r, bNewSel);
					TTableCompo_CellRect(self, c, r, 0, &ir);
					TWnd_InvalRect(self, &ir);
				}
			}
		}
	}
	if (in_flag & WAVE_TABLECOMPO_SFLAG_ALLROW) {
		for (r = 0; r < nRow; r++) {
			bSel = TTableCompo_IsSelected(self, in_col, r);
			if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)
				bNewSel = bSel ? slim_false : slim_true;
			else
				bNewSel = slim_true;
			if (bNewSel != bSel) {
				TTableCompo_SelectCell(self, in_col, r, bNewSel);
				if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE) {
					TTableCompo_CellRect(self, in_col, r, 0, &ir);
					TWnd_InvalRect(self, &ir);
				}
			}
		}
		if (!(in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)) {
			TTableCompo_CellRect(self, in_col, 0, WAVE_TABLECOMPO_SFLAG_ALLROW, &ir);
			TWnd_InvalRect(self, &ir);
		}
	} else {
		bSel = TTableCompo_IsSelected(self, in_col, in_row);
		if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)
			bNewSel = bSel ? slim_false : slim_true;
		else
			bNewSel = slim_true;
		if (bNewSel != bSel) {
			TTableCompo_SelectCell(self, in_col, in_row, bNewSel);
			TTableCompo_CellRect(self, in_col, in_row, 0, &ir);
			TWnd_InvalRect(self, &ir);
		}
	}
	if (in_flag & WAVE_TABLECOMPO_SFLAG_ALLCOLUMN) {
		for (c = 0; c < nCol; c++) {
			bSel = TTableCompo_IsSelected(self, c, in_row);
			if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)
				bNewSel = bSel ? slim_false : slim_true;
			else
				bNewSel = slim_true;
			if (bNewSel != bSel) {
				TTableCompo_SelectCell(self, c, in_row, bNewSel);
				if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE) {
					TTableCompo_CellRect(self, c, in_row, 0, &ir);
					TWnd_InvalRect(self, &ir);
				}
			}
			if (!(in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)) {
				TTableCompo_CellRect(self, 0, in_row, WAVE_TABLECOMPO_SFLAG_ALLCOLUMN, &ir);
				TWnd_InvalRect(self, &ir);
			}
		}
	} else {
		bSel = TTableCompo_IsSelected(self, in_col, in_row);
		if (in_flag & WAVE_TABLECOMPO_SFLAG_TOGGLE)
			bNewSel = bSel ? slim_false : slim_true;
		else
			bNewSel = slim_true;
		if (bNewSel != bSel) {
			TTableCompo_SelectCell(self, in_col, in_row, bNewSel);
			TTableCompo_CellRect(self, in_col, in_row, 0, &ir);
			TWnd_InvalRect(self, &ir);
		}
	}
	TTableCompo_EnsureVisible(self, in_col, in_row);
	TTableCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTableCompo_CellByPosition(TWnd self, slim_int in_x, slim_int in_y, slim_int *out_c, slim_int *out_r)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int r, c, nColumn, nRow, flag;
#else
	slim_int r, c, nColumn, nRow;
#endif
	TRect cr;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_CellByPosition);

	auxdata = TTableCompo_LockAuxData(self, ctx);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	flag = auxdata->fFlag;
#endif

	/* calc scrolled offset */
	{
		slim_int vmin, vmax, hmin, hmax;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		slim_int voff, hoff;

		voff = hoff = 0;
#endif
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
				voff = vmin * auxdata->fTotalRowHeight / TWnd_ScrollVRes(self);
#else
			    TWnd_ScrollVRes(self);
#endif
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
				hoff = hmin * auxdata->fTotalColumnWidth / TWnd_ScrollHRes(self);
#else
				TWnd_ScrollHRes(self);
#endif
		}
	}

	nColumn = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	TTableCompo_UnlockAuxData(self, ctx);
	for (r = 0; r < nRow; r++) {
		TTableCompo_CellRect(self, 0, r, 0, &cr);
		if (in_y < cr.fY)
			return slim_false;
		if (in_y > cr.fY + cr.fHeight) 
			continue;

		for (c = 0; c < nColumn; c++) {
			TTableCompo_CellRect(self, c, r, 0, &cr);
			if (in_x < cr.fX)
				return slim_false;
			if (in_x > cr.fX + cr.fWidth)
				continue;

			*out_c = c;
			*out_r = r;
			return slim_true;
		}
	}
	return slim_false;
}

slim_bool
TTableCompo_CaretPos(TWnd self, slim_int *out_col, slim_int *out_row)
{
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_CaretPos);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	*out_col = auxdata->fCaretColumn;
	*out_row = auxdata->fCaretRow;
	TTableCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTableCompo_SetCaretPos(TWnd self, slim_int in_col, slim_int in_row)
{
	slim_int nCol, nRow;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_CaretPos);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LockAuxData(self, ctx);
	nCol = TableCompo_ColumnListLength(&auxdata->fColumns);
	nRow = TableCompo_RowListLength(&auxdata->fRows);
	if ((in_col < 0 || in_col >= nCol)
		|| (in_row < 0 || in_row >= nRow)) {
		TTableCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}
	if (auxdata->fCaretColumn != in_col
		|| auxdata->fCaretRow != in_row) {
		TRect ir;
		TTableCompo_CellRect(self, auxdata->fCaretColumn, auxdata->fCaretRow, 0, &ir);
		TWnd_InvalRect(self, &ir);
		auxdata->fCaretColumn = in_col;
		auxdata->fCaretRow = in_row;
		TTableCompo_CellRect(self, in_col, in_row, 0, &ir);
		TWnd_InvalRect(self, &ir);
	}
	TTableCompo_UnlockAuxData(self, ctx);
	TTableCompo_EnsureVisible(self, in_col, in_row);
	return slim_true;
}

slim_bool
TTableCompo_EditMode(TWnd self)
{
	slim_bool ret;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_EditMode);
	SLIM_ASSERT(self != slim_nil);

	ret = TTableCompo_LocateAuxData(self, ctx)->fEditing;
	TTableCompo_UnlocateAuxData(self, ctx);

	return ret;
}

slim_bool
TTableCompo_SetEditMode(TWnd self, slim_bool in_editing)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	SLIM_ENTER(TTableCompo_SetEditMode);
	SLIM_ASSERT(self != slim_nil);

	TTableCompo_LocateAuxData(self, ctx)->fEditing = in_editing;
	TTableCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

slim_bool
TTableCompo_EnsureVisible(TWnd self, slim_int in_col, slim_int in_row)
{
	TRect r, cr, tr;
	slim_int voff, hoff;
	TTableCompoAuxData *auxdata;
	TEvent e;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);

	SLIM_ENTER(TTableCompo_EnsureVisible);

	TWnd_ContentRect(self, &cr);
	if (!TTableCompo_CellRect(self, in_col, in_row, 0, &r))
		return slim_false;

	auxdata = TTableCompo_LockAuxData(self, ctx);

	/* adjust edge cell case */
	if (cr.fWidth < auxdata->fTotalColumnWidth && in_col + 1 ==  TableCompo_ColumnListLength(&auxdata->fColumns)) {
		r.fWidth += auxdata->fStyle->fVBorderWidth;
	}
	if (cr.fHeight < auxdata->fTotalRowHeight && in_row + 1 ==  TableCompo_RowListLength(&auxdata->fRows)) {
		r.fHeight += auxdata->fStyle->fHBorderHeight;
	}

	/* calc scrolled offset */
	{
		slim_int vmin, vmax, hmin, hmax;

		voff = hoff = 0;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_VSCROLL) {
			TWnd_ScrollPos(self, slim_false, &vmin, &vmax);
			if (vmin)
				voff = vmin * auxdata->fTotalRowHeight / TWnd_ScrollVRes(self);
		}
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL) {
			TWnd_ScrollPos(self, slim_true, &hmin, &hmax);
			if (hmin)
				hoff = hmin * auxdata->fTotalColumnWidth / TWnd_ScrollHRes(self);
		}
	}

	if (!TRect_IntersectRect(&r, &cr, &tr)) {
		TRect_SetRect(&tr, &cr);
		if (cr.fX >= r.fX + r.fWidth || cr.fX + cr.fWidth < r.fX) {
			if (cr.fX + cr.fWidth < r.fX)
				tr.fX -= (tr.fX + tr.fWidth) - (r.fX + r.fWidth);
			else /* if (cr.fX > r.fX + r.fWidth) */
				tr.fX = r.fX;
		}
		if (cr.fY >= r.fY + r.fHeight || cr.fY + cr.fHeight < r.fY) {
			if (cr.fY + cr.fHeight < r.fY)
				tr.fY -= (tr.fY + tr.fHeight) - (r.fY + r.fHeight);
			else /* if (cr.fY > r.fY + r.fHeight) */
				tr.fY = r.fY;
		}
	} else if (!TRect_IsEqual(&r, &tr)) {
		TRect_SetRect(&tr, &cr);
		if (cr.fX < r.fX) {
			if (cr.fX + cr.fWidth < r.fX + r.fWidth)
				tr.fX -= (tr.fX + tr.fWidth) - (r.fX + r.fWidth);
		} else if (cr.fX > r.fX) {
			tr.fX = r.fX;
		}
		if (cr.fY < r.fY) {
			if (cr.fY + cr.fHeight < r.fY + r.fHeight)
				tr.fY -= (tr.fY + tr.fHeight) - (r.fY + r.fHeight);
		} else if (cr.fY > r.fY) {
			tr.fY = r.fY;
		}
	} else {
		/* we can see this cell */
		TTableCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}

	tr.fX += hoff;
	tr.fY += voff;
	if (hoff != tr.fX) {
		slim_int min, max;

		min = tr.fX;
		max = min + tr.fWidth;
		max = Wnd_ScrollRatio(TWnd_ScrollHRes(self), max, auxdata->fTotalColumnWidth + auxdata->fStyle->fVBorderWidth);
		min = Wnd_ScrollRatio(TWnd_ScrollHRes(self), min, auxdata->fTotalColumnWidth + auxdata->fStyle->fVBorderWidth);
		TWnd_ScrollSetPos(self, slim_true, min, max);

		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = slim_true;
		e.fArg = (slim_opaque)min;
		TWnd_SendEvent(self, &e);
	}
	if (voff != tr.fY) {
		slim_int min, max;

		min = tr.fY;
		max = min + tr.fHeight;
		max = Wnd_ScrollRatio(TWnd_ScrollVRes(self), max, auxdata->fTotalRowHeight + auxdata->fStyle->fHBorderHeight);
		min = Wnd_ScrollRatio(TWnd_ScrollVRes(self), min, auxdata->fTotalRowHeight + auxdata->fStyle->fHBorderHeight);
		TWnd_ScrollSetPos(self, slim_false, min, max);

		e.fID = SLIM_EVENT_SCROLLABSOLUTE;
		e.fTarget = self;
		e.fKeyCode = slim_false;
		e.fArg = (slim_opaque)min;
		TWnd_SendEvent(self, &e);
	}

	TTableCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTableCompo_TotalSize(TWnd self, slim_int *out_width, slim_int *out_height)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	TTableCompoAuxData *auxdata;
	SLIM_ENTER(TTableCompo_TotalSize);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LocateAuxData(self, ctx);
	if (out_width)
		*out_width = auxdata->fTotalColumnWidth;
	if (out_height)
		*out_height = auxdata->fTotalRowHeight;
	TTableCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

slim_bool
TTableCompo_SetScrollOffset(TWnd self, slim_int in_hoff, slim_int in_voff)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	TTableCompoAuxData *auxdata;
	SLIM_ENTER(TTableCompo_SetScrollOffset);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LocateAuxData(self, ctx);
	auxdata->fLastHOffset = in_hoff;
	auxdata->fLastVOffset = in_voff;
	TTableCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

slim_bool
TTableCompo_ScrollOffset(TWnd self, slim_int *out_hoff, slim_int *out_voff)
{
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	TTableCompoAuxData *auxdata;
	SLIM_ENTER(TTableCompo_ScrollOffset);
	SLIM_ASSERT(self != slim_nil);

	auxdata = TTableCompo_LocateAuxData(self, ctx);
	*out_hoff = auxdata->fLastHOffset;
	*out_voff = auxdata->fLastVOffset;
	TTableCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

TTableCompoStyle *
TTableCompo_Style(TWnd self)
{
	TTableCompoStyle *compostyle;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	
	SLIM_ENTER(TTableCompo_Style);
	auxdata = TTableCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TTableCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}


TTableCompoStyle *
TTableCompo_SetStyle(TWnd self, TTableCompoStyle *in_style)
{
	TTableCompoAuxData *auxdata;
	TTableCompoStyle *compostyle;
	TTableCompoContext *ctx;

	SLIM_ENTER(TTableCompo_SetStyle);

	ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	auxdata = TTableCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TTableCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TTableCompoMode *
TTableCompo_Mode(TWnd self)
{
	TTableCompoMode *mode;
	TTableCompoAuxData *auxdata;
	TTableCompoContext *ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	
	SLIM_ENTER(TTableCompo_Mode);
	auxdata = TTableCompo_LocateAuxData(self, ctx);
	mode = auxdata->fMode;
	TTableCompo_UnlocateAuxData(self, ctx);
	return mode;
}

TTableCompoMode *
TTableCompo_SetMode(TWnd self, TTableCompoMode *in_mode)
{
	TTableCompoAuxData *auxdata;
	TTableCompoMode *mode;
	TTableCompoContext *ctx;

	SLIM_ENTER(TTableCompo_SetMode);

	ctx = (TTableCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TABLE);
	auxdata = TTableCompo_LocateAuxData(self, ctx);
	mode = auxdata->fMode;
	auxdata->fMode = in_mode;
	TTableCompo_UnlocateAuxData(self, ctx);
	/* update scrollbar mode */
	if (in_mode->fDisableScrollBar) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	} else {
		TWnd_AndFlag(self, ~(WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL));
	}
	return mode;
}
