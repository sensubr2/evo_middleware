/*
	slim_editor_table.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#define SLIM_TABLE_MIN_PIECE_WIDTH 20 /* Ugh!: heuristic */

struct TEditorTableMeasureState_ {
	slim_int fMinWidth, fMaxWidth, fActMaxWidth;
	slim_int fFitWidth;
	slim_int fMargin;
};
typedef struct TEditorTableMeasureState_ TEditorTableMeasureState;

SLIM_PRIVATE SLIM_ROM slim_int gSlim_EdgeHalfInside[] = {1, 0, 0, 1};
SLIM_PRIVATE SLIM_ROM slim_int gSlim_EdgeHalfOutside[] = {0, 1, 1, 0};

#define SLIM_EDGE_HALF_INSIDE(width, edge) (((width) + gSlim_EdgeHalfInside[(edge)]) >> 1)
#define SLIM_EDGE_HALF_OUTSIDE(width, edge) (((width) + gSlim_EdgeHalfOutside[(edge)]) >> 1)
#define TEditorTColInfo_Width(col, off) (*(slim_int*)((slim_byte*)(col) + (off)))

#if 0
static void
SLIM_DP_COLINFO(TEditorTColInfo *in_col_info, slim_int in_cols)
{
	slim_int i_col;
	TEditorTColInfo *col_info = in_col_info;

	for (i_col = 0; i_col < in_cols - 1; i_col++, col_info++){
		SLIM_DPW(("[%d:%d:%d:%d(%d%%)]", col_info->fFitWidth, col_info->fMinWidth,
			col_info->fMaxWidth, col_info->fUpperWidth,
			SLIM_DECIMAL_FIXED_POINT_INT(col_info->fPerWidth)));
		SLIM_ASSERT(col_info->fFitWidth <= col_info->fMinWidth);
		SLIM_ASSERT(col_info->fMinWidth <= col_info->fMaxWidth);
	}
	SLIM_DP(("[%d:%d:%d:%d(%d%%)]", col_info->fFitWidth, col_info->fMinWidth,
		col_info->fMaxWidth, col_info->fUpperWidth,
		SLIM_DECIMAL_FIXED_POINT_INT(col_info->fPerWidth)));
	SLIM_ASSERT(col_info->fFitWidth <= col_info->fMinWidth);
	SLIM_ASSERT(col_info->fMinWidth <= col_info->fMaxWidth);
}
#else
#define SLIM_DP_COLINFO(col_info, cols) ((void)0)
#endif

static void
TEditorTColInfo_ExpandWidth(TEditorTColInfo *self, slim_int in_colspan, slim_int in_dw,
							slim_int in_offset, slim_int in_maxw)
{
	TEditorTColInfo *col_info;
	slim_int i_col, w, ww, www;
	
	SLIM_ASSERT(in_colspan > 0 && in_maxw >= 0);

	if (in_colspan <= 0)
		return;

	col_info = self;
	w = in_dw;

	if (in_maxw == 0){
		ww = w / in_colspan;
		for (i_col = 0; i_col < in_colspan - 1; i_col++, col_info++){
			TEditorTColInfo_Width(col_info, in_offset) += ww;
			w -= ww;
		}
		TEditorTColInfo_Width(col_info, in_offset) += w;
	}else{
		ww = w;
		for (i_col = 0; i_col < in_colspan - 1; i_col++, col_info++){
			www = ww * col_info->fMaxWidth / in_maxw;
			TEditorTColInfo_Width(col_info, in_offset) += www;
			w -= www;
		}
		TEditorTColInfo_Width(col_info, in_offset) += w;
	}
}

static slim_bool
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
TPageEditor_DetermineRowsCols(TPageEditor *self, slim_pix in_pix, slim_int *out_rows,
							  slim_int *out_cols, slim_int *out_anonymous_cols, slim_int *out_caps)
#else
TPageEditor_DetermineRowsCols(TPageEditor *self, slim_pix in_pix, slim_int *out_rows,
							  slim_int *out_cols, slim_int *out_caps)
#endif
{
	TIntArray iarray;
	slim_pix pix, trow_pix, tcell_pix;
	TEditorItem_TCell *tcell;
	slim_int rows, cols, caps, i_col, i_row, colspan, rowspan, i, type, cell_bottom;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	slim_int anonymous_cols, i_anonymous_col;
#endif

	if (!TIntArray_Initialize(&iarray))
		return slim_false;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&iarray, 0, sizeof(TIntArray));
#endif
	rows = 0; cols = 0;	caps = 0;
	i_col = 0; i_row = 0;

#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	anonymous_cols = 0;
	i_anonymous_col = 0;
#endif

	pix = TPageEditor_FirstChild(self, in_pix);
	while (pix){
		type = TPageEditor_ItemTypeID(self, pix);
		switch(type) {
		case SLIM_EDITOR_TYPEID_TBODY:
			trow_pix = TPageEditor_FirstChild(self, pix);
			while (trow_pix){
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, trow_pix) == SLIM_EDITOR_TYPEID_TROW);
				tcell_pix = TPageEditor_FirstChild(self, trow_pix);
				while (tcell_pix){
					tcell = TPageEditor_LockItem(self, tcell_pix);
					for (; i_col < TIntArray_Length(&iarray); i_col++)
						if (TIntArray_GetItem(&iarray, i_col) <= i_row)
							break;
					rowspan = tcell->fRowSpan; colspan = tcell->fColSpan;
					if (colspan == 0) {
						/* Ugh!: colgroup */
						colspan = 1;
					}
					cell_bottom = (rowspan > 0) ? i_row + rowspan : SLIM_INT_MAX;
					for (i = 0; i < colspan; i++){
						if (i_col + i < TIntArray_Length(&iarray)){
							if (TIntArray_GetItem(&iarray, i_col + i) < cell_bottom)
								TIntArray_SetItem(&iarray, i_col + i, cell_bottom);
						}else{
							if (TIntArray_Append(&iarray, cell_bottom) == -1){
								TIntArray_Finalize(&iarray);
								TPageEditor_UnlockItem(self, tcell_pix);
								return slim_false;
							}
						}
					}
					if (cols < i_col + 1)
						cols = i_col + 1;
					i_col += colspan;

#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	if (tcell->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
						i_anonymous_col++;	
					if (anonymous_cols < i_anonymous_col)
						anonymous_cols = i_anonymous_col;
#endif

					TPageEditor_UnlockItem(self, tcell_pix);
					tcell_pix = TPageEditor_NextItem(self, tcell_pix);
				}
				i_row++;
				i_col = 0;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
				i_anonymous_col = 0;
#endif
				trow_pix = TPageEditor_NextItem(self, trow_pix);
			}
			for(i = 0; i < TIntArray_Length(&iarray); i++) {
				if (TIntArray_GetItem(&iarray, i) == SLIM_INT_MAX)
					TIntArray_SetItem(&iarray, i, 0);
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			caps++;
			break;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
		case SLIM_EDITOR_TYPEID_TCOL:
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		pix = TPageEditor_NextItem(self, pix);
	}

	if (rows < i_row)
		rows = i_row;
	*out_rows = rows; *out_cols = cols; *out_caps = caps;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX	
	*out_anonymous_cols = anonymous_cols;
#endif
	TIntArray_Finalize(&iarray);
	return slim_true;
}

static TEditorTableInfo *
TPageEditor_LockTableInfo(TPageEditor *self, slim_pix in_pix, TEditorTableState *out_state)
{
	TEditorTableInfo *table_info;

	table_info = TPageEditor_LockItem(self, in_pix);
	out_state->fTableInfo = table_info;
	out_state->fCellArray = slim_handle_lock(table_info->fCellArray);
	out_state->fColArray = slim_handle_lock(table_info->fColArray);
	out_state->fRowArray = slim_handle_lock(table_info->fRowArray);
	out_state->fCaptionArray = slim_handle_lock(table_info->fCaptionArray);
	return table_info;
}

static void
TPageEditor_UnlockTableInfo(TPageEditor *self, slim_pix in_pix, TEditorTableState *in_state)
{
	slim_handle_unlock(in_state->fTableInfo->fCellArray);
	slim_handle_unlock(in_state->fTableInfo->fColArray);
	slim_handle_unlock(in_state->fTableInfo->fRowArray);
	slim_handle_unlock(in_state->fTableInfo->fCaptionArray);
	TPageEditor_UnlockItem(self, in_pix);
}

slim_bool
TPageEditor_MeasureFloatBase(TPageEditor *self, slim_pix in_pix, slim_int *out_max, slim_int *out_min, slim_int *out_actmax, slim_int *out_fit)
{
	slim_pix pix, block_pix, element_pix;
	TTreeTraverse trav;
	slim_int dir;
	TEditorItem *item;
	TEditorTableInfo *inner_table_info;
	TEditorTableState inner_table_state;
	slim_int mn, mx, actmx, fit, margin, borpad, style_width, flag;
	TEditorStyle_Block block_style;
	TEditorStyle_BlockEx block_style_ex;
	TEditorStyle_Table table_style;
	TEditorTableMeasureState cur;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_Block *block;
	slim_bool contain_marquee;

	floatbase = TPageEditor_LocateItem(self, in_pix);
	floatbase->fFlag |= SLIM_EDITOR_FLOATBASE_MEASURE_LOCALDONE;
	if (self->fEditorFlag & SLIM_EDITOR_DISABLE_SKIP_REFORMAT)
		floatbase->fFlag &= ~SLIM_EDITOR_FLOATBASE_MEASURE_DONE;
	if (floatbase->fFlag & SLIM_EDITOR_FLOATBASE_MEASURE_DONE) {
		TPageEditor_UnlocateItem(self, in_pix);
		return slim_true;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	contain_marquee = slim_false;
	cur.fFitWidth = cur.fMinWidth = cur.fMaxWidth = cur.fActMaxWidth = cur.fMargin = 0;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LockItem(self, pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				SLIM_ASSERT(!SLIM_EDITOR_FLOATBASE_ISROOTDOC(&item->uFloatBase) &&
					!SLIM_EDITOR_FLOATBASE_ISTABLECELL(&item->uFloatBase) &&
					!SLIM_EDITOR_FLOATBASE_ISTABLECAPTION(&item->uFloatBase));
				if (!SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase)
						&& !SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase))
					TTreeTraverse_SkipDescendants(&trav);
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				if (item->uTable.fTableInfo == slim_nil) {
					TTreeTraverse_SkipDescendants(&trav);
					break;
				}
				block_pix = TPageEditor_ParentItem(self, pix);
				block = TPageEditor_LocateItem(self, block_pix);
				element_pix = block->fElement;
				flag = block->fType->fVariantFlag;
				TPageEditor_UnlocateItem(self, block_pix);
				if (!(flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
					TPageEditor_Compute1TableStyle(self, element_pix, &table_style);
				} else {
					TPageEditor_Compute1AnonTableStyle(self, element_pix, &table_style);
				}
				inner_table_info = TPageEditor_LockTableInfo(self, item->uTable.fTableInfo, &inner_table_state);
				if (!table_style.fWidthIsAuto) {
					style_width = table_style.fWidth;
					if (inner_table_info->fMinWidth < style_width)
						inner_table_info->fMinWidth = style_width;
					inner_table_info->fMaxWidth = inner_table_info->fMinWidth;
				}
				if (cur.fFitWidth < inner_table_info->fFitWidth)
					cur.fFitWidth = inner_table_info->fFitWidth;
				mn = inner_table_info->fMinWidth;
				mx = inner_table_info->fMaxWidth;
				if (table_style.fBorderCollapse != SLIM_STYLE_ENUM_COLLAPSE) {
					mn += table_style.fPadding[SLIM_STYLE_LEFT] + table_style.fPadding[SLIM_STYLE_RIGHT];
					mx += table_style.fPadding[SLIM_STYLE_LEFT] + table_style.fPadding[SLIM_STYLE_RIGHT];
				}
				if (cur.fMinWidth < mn + cur.fMargin)
					cur.fMinWidth = mn + cur.fMargin;
				if (cur.fMaxWidth < mx + cur.fMargin)
					cur.fMaxWidth = mx + cur.fMargin;
				cur.fActMaxWidth += mx + cur.fMargin;
				TPageEditor_UnlockTableInfo(self, item->uTable.fTableInfo, &inner_table_state);
				TTreeTraverse_SkipDescendants(&trav);
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
				if ((item->uMarquee.fScrollFlag & SLIM_EDITOR_SCROLL_AUTO_WIDTH) &&
					(item->uMarquee.fScrollFlag & (SLIM_EDITOR_SCROLL_MARQUEE_ELEM | SLIM_EDITOR_SCROLL_WCSS_MARQUEE))) {
					contain_marquee = slim_true;
				}
				if (item->uMarquee.fDirection != SLIM_STYLE_ENUM_DOWN &&
					item->uMarquee.fDirection != SLIM_STYLE_ENUM_UP) {
					if (cur.fMaxWidth < item->uMarquee.fMeasureMaxWidth + cur.fMargin)
						cur.fMaxWidth = item->uMarquee.fMeasureMaxWidth + cur.fMargin;
					cur.fActMaxWidth += item->uMarquee.fMeasureMaxWidth + cur.fMargin;
					TTreeTraverse_SkipDescendants(&trav);
				}
				break;
			case SLIM_EDITOR_TYPEID_SCROLL:
				if (item->uScroll.fScrollFlag & SLIM_EDITOR_SCROLL_VSCROLLBAR) {
					cur.fMargin += TPageEditor_OverflowVScrollBarWidth(self);
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				TPageEditor_MeasureBlock(self, pix, &item->uBlock, &block_style, &block_style_ex);
				margin = block_style.fMargin[SLIM_STYLE_LEFT] + block_style.fMargin[SLIM_STYLE_RIGHT];
				borpad = block_style_ex.fBorderWidth[SLIM_STYLE_LEFT] + block_style_ex.fBorderWidth[SLIM_STYLE_RIGHT]
					+ block_style_ex.fPadding[SLIM_STYLE_LEFT] + block_style_ex.fPadding[SLIM_STYLE_RIGHT];
				margin += borpad;
				cur.fMargin += margin;
				style_width = block_style.fWidth;
				if (style_width < block_style_ex.fMinWidth)
					style_width = block_style_ex.fMinWidth;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BORDER_BOX)
					style_width -= borpad;
				if (style_width < 0)
					style_width = 0;
				margin = cur.fMargin + style_width;
				if (cur.fMinWidth < margin)
					cur.fMinWidth = margin;
				if (cur.fMaxWidth < margin)
					cur.fMaxWidth = margin;
				cur.fActMaxWidth += margin;
				if (block_style.fWidth >= 0) {
					TTreeTraverse_SkipDescendants(&trav);
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (!TPageEditor_MeasureParagraph(self, pix, &fit, &mn, &mx, &actmx)) {
					TPageEditor_UnlockItem(self, pix);
					return slim_false;
				}
				if (cur.fFitWidth < fit)
					cur.fFitWidth = fit;
				if (cur.fMinWidth < cur.fMargin + mn)
					cur.fMinWidth = cur.fMargin + mn;
				if (cur.fMaxWidth < cur.fMargin + mx)
					cur.fMaxWidth = cur.fMargin + mx;
				cur.fActMaxWidth += cur.fMargin + actmx;
				TTreeTraverse_SkipDescendants(&trav);
				break;
			default:
				break;
			}
			TPageEditor_UnlockItem(self, pix);
		} else {
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_SCROLL:
				if (item->uScroll.fScrollFlag & SLIM_EDITOR_SCROLL_VSCROLLBAR) {
					cur.fMargin -= TPageEditor_OverflowVScrollBarWidth(self);
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				TPageEditor_MeasureBlock(self, pix, &item->uBlock, &block_style, &block_style_ex);
				margin = block_style.fMargin[SLIM_STYLE_LEFT] + block_style.fMargin[SLIM_STYLE_RIGHT];
				margin += block_style_ex.fBorderWidth[SLIM_STYLE_LEFT] + block_style_ex.fBorderWidth[SLIM_STYLE_RIGHT]
					+ block_style_ex.fPadding[SLIM_STYLE_LEFT] + block_style_ex.fPadding[SLIM_STYLE_RIGHT];
				cur.fMargin -= margin;
				break;
			default:
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}

	SLIM_ASSERT(cur.fActMaxWidth >= cur.fMaxWidth);
	if (out_max)
		*out_max = cur.fMaxWidth;
	if (out_min)
		*out_min = cur.fMinWidth;
	if (out_actmax)
		*out_actmax = cur.fActMaxWidth;
	if (out_fit)
		*out_fit = cur.fFitWidth;
	floatbase = TPageEditor_LocateItem(self, in_pix);
	if (floatbase->fFlag & SLIM_EDITOR_FLOATBASE_MEASURE_START)
		floatbase->fFlag |= SLIM_EDITOR_FLOATBASE_MEASURE_DONE;
	if (contain_marquee)
		floatbase->fFlag |= SLIM_EDITOR_FLOATBASE_EXPANDWIDTH;
	else
		floatbase->fFlag &= ~SLIM_EDITOR_FLOATBASE_EXPANDWIDTH;
	TPageEditor_UnlocateItem(self, in_pix);
	return slim_true;
}

static slim_bool
TPageEditor_MeasureTCell(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table, TEditorTableState *in_state)
{
	TEditorItem_TCell *tcell;
	slim_pix floatbase_pix, block_pix, element_pix;
	TEditorItem_Block *block;
	slim_int flag;

	floatbase_pix = TPageEditor_FirstChild(self, in_pix);
	SLIM_ASSERT(floatbase_pix != slim_pix_nil);
	if (floatbase_pix == slim_pix_nil)
		return slim_false;
	block_pix = TPageEditor_FirstChild(self, floatbase_pix);
	SLIM_ASSERT(block_pix != slim_pix_nil);
	if (block_pix == slim_pix_nil)
		return slim_false;
	block = TPageEditor_LocateItem(self, block_pix);
	element_pix = block->fElement;
	flag = block->fType->fVariantFlag;
	TPageEditor_UnlocateItem(self, block_pix);
	if (!(flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		SLIM_ASSERT(element_pix != slim_pix_nil);		
		if (element_pix == slim_pix_nil)
			return slim_false;		
		if (!TPageEditor_Compute1TCellStyle(self, element_pix))
			return slim_false;
	}
	if (in_table->fStyle.fTableLayout == SLIM_STYLE_ENUM_FIXED) {
		TEditorItem_FloatBase *floatbase;
		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		floatbase->fFlag |= (SLIM_EDITOR_FLOATBASE_MEASURE_LOCALDONE|SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE);
		TPageEditor_UnlocateItem(self, floatbase_pix);
		in_state->fCurCell->fMaxWidthBP = 0;
		in_state->fCurCell->fMinWidthBP = 0;
		in_state->fCurCell->fActMaxWidthBP = 0;
		in_state->fCurCell->fFitWidthBP = 0;
		tcell = TPageEditor_LockItem(self, in_pix);
	} else {
		tcell = TPageEditor_LockItem(self, in_pix);
		if (!TPageEditor_MeasureFloatBase(self, floatbase_pix, &tcell->fMeasureMaxWidth,
			&tcell->fMeasureMinWidth, &tcell->fMeasureActMaxWidth, &tcell->fMeasureFitWidth)) {
			TPageEditor_UnlockItem(self, in_pix);
			return slim_false;
		}
		in_state->fCurCell->fMaxWidthBP = tcell->fMeasureMaxWidth;
		in_state->fCurCell->fMinWidthBP = tcell->fMeasureMinWidth;
		in_state->fCurCell->fActMaxWidthBP = tcell->fMeasureMaxWidth;
		in_state->fCurCell->fFitWidthBP = tcell->fMeasureFitWidth;
	}
	in_state->fCurCell->fUpperWidthBP = in_state->fCurCell->fColSpan;
	if (tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_WIDTH_PX) {
		in_state->fCurCell->fPxWidth = tcell->fStyle.fWidth;
	} else {
		in_state->fCurCell->fPxWidth = -1;
	}
	if (tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_WIDTH_PERCENT) {
		if (in_state->fCurCell->fPerWidth < tcell->fStyle.fWidth)
			in_state->fCurCell->fPerWidth = tcell->fStyle.fWidth;
		in_state->fCurCell->fUpperWidthBP = 0;
	}

	if (tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_NOWRAP) {
		if (TPageEditor_TableLayout(self) == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE)
			in_state->fCurCell->fMinWidthBP = in_state->fCurCell->fActMaxWidthBP;
		else if (!(tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_WIDTH_PX)) {
			in_state->fCurCell->fMinWidthBP = in_state->fCurCell->fMaxWidthBP;
		} else {
			if (in_state->fCurCell->fMinWidthBP < tcell->fStyle.fWidth)
				in_state->fCurCell->fMinWidthBP = tcell->fStyle.fWidth;
			if (in_state->fCurCell->fMaxWidthBP < tcell->fStyle.fWidth)
				in_state->fCurCell->fMaxWidthBP = tcell->fStyle.fWidth;
		}
	}

	SLIM_ASSERT(in_state->fCurCell->fMinWidthBP <= in_state->fCurCell->fMaxWidthBP);
	tcell->fMinWidth = in_state->fCurCell->fMinWidthBP;
#ifdef SLIM_CONFIG_DEBUG
	tcell->fMaxWidth = in_state->fCurCell->fMaxWidthBP;
#endif
	TPageEditor_UnlockItem(self, in_pix);
	return slim_true;
}

static slim_bool
TPageEditor_MeasureTCaption(TPageEditor *self, slim_pix in_pix, TEditorTableState *in_state)
{
	TEditorItem_TCaption *tcap;
	slim_int width;
	slim_pix floatbase_pix, block_pix, element_pix;
	TEditorItem_Block *block;
	TEditorTCaptionInfo *cap_info;

	cap_info = in_state->fCurCaption;
	floatbase_pix = TPageEditor_FirstChild(self, in_pix);
	block_pix = TPageEditor_FirstChild(self, floatbase_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	element_pix = block->fElement;
	TPageEditor_UnlocateItem(self, block_pix);
	if (!TPageEditor_Compute1TCaptionStyle(self, element_pix))
		return slim_false;
	tcap = TPageEditor_LockItem(self, in_pix);
	if (!TPageEditor_MeasureFloatBase(self, floatbase_pix, &tcap->fMeasureMaxWidth,
		&tcap->fMeasureMinWidth, slim_nil, &tcap->fMeasureFitWidth)) {
		TPageEditor_UnlockItem(self, in_pix);
		return slim_false;
	}
	cap_info->fMaxWidth = tcap->fMeasureMaxWidth;
	cap_info->fMinWidth = tcap->fMeasureMinWidth;
	cap_info->fFitWidth = tcap->fMeasureFitWidth;

	width = tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT]	+ tcap->fStyle.fPadding[SLIM_STYLE_LEFT]
		+ tcap->fStyle.fPadding[SLIM_STYLE_RIGHT] + tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT];
	cap_info->fMinWidth += width;
	cap_info->fMaxWidth += width;
	cap_info->fUpperWidth = 0;
	if (tcap->fStyle.fWidth != -1) {
		if (cap_info->fMinWidth < tcap->fStyle.fWidth)
			cap_info->fMinWidth = tcap->fStyle.fWidth;
		cap_info->fMaxWidth = SLIM_MAX(cap_info->fMinWidth,
			tcap->fStyle.fWidth);
	}
	width = tcap->fStyle.fMargin[SLIM_STYLE_LEFT] + tcap->fStyle.fMargin[SLIM_STYLE_RIGHT];
	cap_info->fMinWidth += width;
	cap_info->fMaxWidth += width;
	TPageEditor_UnlockItem(self, in_pix);
	return slim_true;
}

slim_bool
TPageEditor_MeasureMarquee(TPageEditor *self, slim_pix in_pix, TEditorItem_Marquee *in_marquee)
{
	slim_pix floatbase_pix;

	if (in_marquee->fDirection == SLIM_STYLE_ENUM_DOWN || in_marquee->fDirection == SLIM_STYLE_ENUM_UP) {
		/* do nothing */
	} else {
		floatbase_pix = TPageEditor_FirstChild(self, in_pix);
		if (!TPageEditor_MeasureFloatBase(self, floatbase_pix, &in_marquee->fMeasureMaxWidth, slim_nil, slim_nil, slim_nil))
			return slim_false;
	}
	return slim_true;
}

static slim_bool
TPageEditor_MeasureTBodyX(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table, TEditorTableState *in_state, slim_int *inout_tbody_rows, slim_int in_group_type)
{
	slim_pix trow_pix, tcell_pix;
	TEditorItem_TBody *tbody;
	TEditorItem_TCell *tcell;
	TEditorTCellInfo *cell_info;
	slim_int colspan, rowspan, i, cell_bottom, tbody_rows;

	tbody = TPageEditor_LocateItem(self, in_pix);
	if (tbody->fGroupType != in_group_type) {
		TPageEditor_UnlocateItem(self, in_pix);
		return slim_true;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	tbody_rows = *inout_tbody_rows;
	trow_pix = TPageEditor_FirstChild(self, in_pix);
	while (trow_pix){
		tbody_rows++;
		trow_pix = TPageEditor_NextItem(self, trow_pix);
	}
	trow_pix = TPageEditor_FirstChild(self, in_pix);
	while (trow_pix){
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, trow_pix) == SLIM_EDITOR_TYPEID_TROW);
		in_state->fRowArray[in_state->fCurRow].fRowBox = trow_pix;
		tcell_pix = TPageEditor_FirstChild(self, trow_pix);
		while (tcell_pix){
			tcell = TPageEditor_LockItem(self, tcell_pix);
			/* skip row-spanned cells */
			while (in_state->fColArray[in_state->fCurCol].fNextRow > in_state->fCurRow){
				in_state->fCurCol++;
				in_state->fCurCell++;
			}
			SLIM_ASSERT(in_state->fCurRow >= 0 && in_state->fCurRow < in_state->fTableInfo->fRows);
			SLIM_ASSERT(in_state->fCurCol >= 0 && in_state->fCurCol < in_state->fTableInfo->fCols);
			tcell->fCellRow = in_state->fCurRow;
			tcell->fCellCol = in_state->fCurCol;
			in_state->fCurCell->fCellFlag |= SLIM_EDITOR_TCELL_USED;
			in_state->fCurCell->fCellBox = tcell_pix;
			rowspan = tcell->fRowSpan; colspan = tcell->fColSpan;
			SLIM_ASSERT(in_state->fTableInfo->fCols - in_state->fCurCol > 0);
			if (colspan > in_state->fTableInfo->fCols - in_state->fCurCol)
				colspan = in_state->fTableInfo->fCols - in_state->fCurCol;
			in_state->fCurCell->fColSpan = colspan;
			if (colspan == 0) {
				in_state->fCurCell->fColSpan = in_state->fTableInfo->fCols - in_state->fCurCol;
				colspan = 1;
			}
			SLIM_ASSERT(tbody_rows - in_state->fCurRow > 0);
			if (rowspan > tbody_rows - in_state->fCurRow)
				rowspan = tbody_rows - in_state->fCurRow;
			in_state->fCurCell->fRowSpan = rowspan;
			cell_bottom = (rowspan > 0) ? in_state->fCurRow + rowspan : SLIM_INT_MAX;
			for (i = 0; i < colspan; i++){
				if (in_state->fColArray[in_state->fCurCol + i].fNextRow < cell_bottom) {
					in_state->fColArray[in_state->fCurCol + i].fNextRow = cell_bottom;
					in_state->fColArray[in_state->fCurCol + i].fCellInfo = in_state->fCurCell;
				}
			}

			if (!TPageEditor_MeasureTCell(self, tcell_pix, in_table, in_state)){
				TPageEditor_UnlockItem(self, tcell_pix);
				return slim_false;
			}

			in_state->fCurCol += colspan;
			in_state->fCurCell += colspan;
			TPageEditor_UnlockItem(self, tcell_pix);
			tcell_pix = TPageEditor_NextItem(self, tcell_pix);
		}
		in_state->fCurRow++;
		in_state->fCurCol = 0;
		in_state->fCurCell = in_state->fCellArray + in_state->fTableInfo->fCols * in_state->fCurRow;
		trow_pix = TPageEditor_NextItem(self, trow_pix);
	}
	SLIM_ASSERT(in_state->fCurRow == tbody_rows);
	for(i = 0; i < in_state->fTableInfo->fCols; i++) {
		cell_info = in_state->fColArray[i].fCellInfo;
		if (in_state->fColArray[i].fNextRow == SLIM_INT_MAX && cell_info) {
			tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
			in_state->fColArray[i].fCellInfo->fRowSpan = in_state->fCurRow - tcell->fCellRow;
			TPageEditor_UnlocateItem(self, cell_info->fCellBox);

			in_state->fColArray[i].fNextRow = 0;
			in_state->fColArray[i].fCellInfo = slim_nil;
		}
	}
	*inout_tbody_rows = tbody_rows;
	return slim_true;
}

static slim_bool
TPageEditor_MeasureTableX(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table, TEditorTableState *in_state)
{
	slim_pix pix, tcol_pix;
	TEditorItem_TCol *tcol;
	TEditorItem_TColGroup *tcols;
	TEditorTColInfo *col_info;
	slim_int i, type, span, tbody_rows;

	for(i = 0; i < in_state->fTableInfo->fCols; i++) {
		in_state->fColArray[i].fNextRow = 0;
		in_state->fColArray[i].fCellInfo = slim_nil;
		in_state->fColArray[i].fMultiWidth = -1;
		in_state->fColArray[i].fUpperWidth = 1; /* > 0 means auto */
		in_state->fColArray[i].fColGroupBox = slim_pix_nil;
		in_state->fColArray[i].fColBox = slim_pix_nil;
		in_state->fColArray[i].fPxWidth = -1;
	}

	in_state->fCurRow = 0; in_state->fCurCol = 0;
	in_state->fCurColGroup = 0;
	in_state->fCurCell = in_state->fCellArray;
	in_state->fCurCaption = in_state->fCaptionArray;
	tbody_rows = 0;
	if (in_table->fTableFlag & SLIM_EDITOR_TABLE_CONTAIN_THEAD) {
		pix = TPageEditor_FirstChild(self, in_pix);
		while (pix){
			type = TPageEditor_ItemTypeID(self, pix);
			switch(type) {
			case SLIM_EDITOR_TYPEID_TBODY:
				if (!TPageEditor_MeasureTBodyX(self, pix, in_table, in_state, &tbody_rows, SLIM_EDITOR_TGROUP_THEAD))
					goto error_exit;
				break;
			}
			pix = TPageEditor_NextItem(self, pix);
		}
	}
	pix = TPageEditor_FirstChild(self, in_pix);
	while (pix){
		type = TPageEditor_ItemTypeID(self, pix);
		switch(type) {
		case SLIM_EDITOR_TYPEID_TBODY:
			if (!TPageEditor_MeasureTBodyX(self, pix, in_table, in_state, &tbody_rows, SLIM_EDITOR_TGROUP_TBODY))
				goto error_exit;
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			in_state->fCurCaption->fCaptionPix = pix;
			if (!TPageEditor_MeasureTCaption(self, pix, in_state))
				goto error_exit;
			in_state->fCurCaption++;
			break;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			tcol_pix = TPageEditor_FirstChild(self, pix);
			if (!tcol_pix) {
				/* doesn't contain any col elements */
				tcols = TPageEditor_LocateItem(self, pix);
				span = tcols->fSpan;
				for(; in_state->fCurColGroup < in_state->fTableInfo->fCols && span > 0;
				in_state->fCurColGroup++, span--) {
					col_info = &in_state->fColArray[in_state->fCurColGroup];
					if (tcols->fWidth != -1) {
						if (tcols->fWUnit == SLIM_STYLE_UNIT_PX) {
							if (col_info->fMaxWidth < tcols->fWidth)
								col_info->fMaxWidth = tcols->fWidth;
						} else {
							SLIM_ASSERT(tcols->fWUnit == SLIM_STYLE_UNIT_PERCENT);
							if (col_info->fPerWidth < tcols->fWidth)
								col_info->fPerWidth = tcols->fWidth;
						}
						col_info->fUpperWidth = 0;
					}
					col_info->fMultiWidth = tcols->fMultiWidth;
					col_info->fColGroupBox = pix;
					col_info->fColBox = slim_pix_nil;
				}
				TPageEditor_UnlocateItem(self, pix);
			} else {
				/* contains some col elements */
				while(tcol_pix) {
					tcol = TPageEditor_LocateItem(self, tcol_pix);
					span = tcol->fSpan;
					for(; in_state->fCurColGroup < in_state->fTableInfo->fCols && span > 0;
					in_state->fCurColGroup++, span--) {
						col_info = &in_state->fColArray[in_state->fCurColGroup];
						if (tcol->fWidth != -1) {
							if (tcol->fWUnit == SLIM_STYLE_UNIT_PX) {
								if (col_info->fMaxWidth < tcol->fWidth)
									col_info->fMaxWidth = tcol->fWidth;
							} else {
								SLIM_ASSERT(tcol->fWUnit == SLIM_STYLE_UNIT_PERCENT);
								if (col_info->fPerWidth < tcol->fWidth)
									col_info->fPerWidth = tcol->fWidth;
							}
							col_info->fUpperWidth = 0;
						}
						col_info->fMultiWidth = tcol->fMultiWidth;
						col_info->fColGroupBox = pix;
						col_info->fColBox = tcol_pix;
					}
					TPageEditor_UnlocateItem(self, tcol_pix);
					tcol_pix = TPageEditor_NextItem(self, tcol_pix);
				}
			}
			break;
		}
		pix = TPageEditor_NextItem(self, pix);
	}
	if (in_table->fTableFlag & SLIM_EDITOR_TABLE_CONTAIN_TFOOT) {
		pix = TPageEditor_FirstChild(self, in_pix);
		while (pix){
			type = TPageEditor_ItemTypeID(self, pix);
			switch(type) {
			case SLIM_EDITOR_TYPEID_TBODY:
				if (!TPageEditor_MeasureTBodyX(self, pix, in_table, in_state, &tbody_rows, SLIM_EDITOR_TGROUP_TFOOT))
					goto error_exit;
				break;
			}
			pix = TPageEditor_NextItem(self, pix);
		}
	}
	return slim_true;
error_exit:
	return slim_false;
}

slim_int
TElementStyleReader_BackgroundColorTable(TElementStyleReader *self, TPageEditor *editor, slim_pix in_col_pix)
{
	TColor color;
	slim_int e;
	slim_bool b;
	slim_pix tcol_element_pix;
	TEditorItem *item;
	TEditorItem_Element *tcol_element;
	TElementStyleReader reader;

	b = TElementStyleReader_XColor(self, SLIM_STYLE_NAME_BACKGROUND_COLOR, &e, &color);
	SLIM_ASSERT(SLIM_IF_THEN(b, e == SLIM_STYLE_ENUM_ANON));

	if (!b && in_col_pix) {
		item = TPageEditor_LocateItem(editor, in_col_pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TCOL) {
			tcol_element_pix = item->uTCol.fElement;
		} else {
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TCOLGROUP);
			tcol_element_pix = item->uTColGroup.fElement;
		}
		TPageEditor_UnlocateItem(editor, in_col_pix);

		tcol_element = TPageEditor_LocateItem(editor, tcol_element_pix);
		TElementStyleReader_Locate(&reader, &tcol_element->fCurrentStyle, self->fClass);
		b = TElementStyleReader_XColor(&reader, SLIM_STYLE_NAME_BACKGROUND_COLOR, &e, &color);
		SLIM_ASSERT(SLIM_IF_THEN(b, e == SLIM_STYLE_ENUM_ANON));
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(editor, tcol_element_pix);
	}
	if (b)
		return color;
	else
		return self->fClass->fPreference->fBackGroundColor;
}


slim_bool
TPageEditor_ComputeTCellStyle1a(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, tcell_pix, table_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_TCell *tcell;
	TEditorItem_Table *table;
	TElementStyleReader reader, tcol_reader;
	slim_int valign, cling, framerules;
	TEditorStyle_TCellEx style_ex;
	TEditorStyle_TCellDisplayEx disp_style_ex;

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	tcell_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, block_pix));
	table_pix = TPageEditor_ParentItem(self, tcell_pix);
	table_pix = TPageEditor_ParentItem(self, table_pix);
	table_pix = TPageEditor_ParentItem(self, table_pix);
	table = TPageEditor_LocateItem(self, table_pix);
	framerules = table->fStyle.fFrame | table->fStyle.fRules;
	TPageEditor_UnlocateItem(self, table_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	element = TPageEditor_LockItem(self, in_element_pix);
	tcell = TPageEditor_LockItem(self, tcell_pix);
	cur_style = &element->fCurrentStyle;
	TPageEditor_CopyTCellStyleEx(self, tcell->fStyleEx, &style_ex);
	TPageEditor_CopyTCellDisplayStyleEx(self, tcell->fDisplayStyleEx, &disp_style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	{
		slim_byte *p;
		slim_int i;
		TStyleTuple *tuple;
		TStyleTuple_Scalar border_width[SLIM_STYLE_EDGES];
		TStyleTuple_Enum border_style[SLIM_STYLE_EDGES];

		for (i = 0; i < SLIM_STYLE_EDGES; i++){
			border_width[i].fType = SLIM_STYLE_TUPLE_INTEGER;
			border_width[i].fFlag = SLIM_FLAG_NONE;
			border_width[i].fEnum = SLIM_STYLE_ENUM_ANON;
			border_width[i].u.Integer = 4;	/* Ugh!: config */
			border_style[i].fEnum = SLIM_STYLE_ENUM_NONE;
		}

		if (((framerules & SLIM_TCELLEDGE_FLAG_RULES_MASK) == SLIM_FLAG_NONE &&
			 (framerules & SLIM_TCELLEDGE_FLAG_FRAME_MASK) == SLIM_FLAG_NONE) ||
			((framerules & SLIM_TCELLEDGE_FLAG_RULES_MASK) == SLIM_TCELLEDGE_FLAG_RULES_ALL &&
			 (framerules & SLIM_TCELLEDGE_FLAG_FRAME_MASK) == SLIM_TCELLEDGE_FLAG_FRAME_BOX))
			cling = slim_false;
		else
			cling = slim_true;

		for(i = 0; i < SLIM_STYLE_EDGES; i++) {
			tcell->fEdgeFlag[i] &= ~SLIM_TCELLEDGE_FLAG_CLING;
			if (tcell->fEdgeFlag[i] & framerules) {
				border_width[i].u.Integer = 1;
				border_style[i].fEnum = SLIM_STYLE_ENUM_INSET;
			} else {
				if (cling && !(tcell->fEdgeFlag[i] & SLIM_TCELLEDGE_FLAG_FRAME_MASK))
					tcell->fEdgeFlag[i] |= SLIM_TCELLEDGE_FLAG_CLING;
			}
		}
		p = reader.fBuf;
		while (p){
			tuple = (TStyleTuple *)p;
			if (tuple->uObject.fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if (SLIM_STYLE_ISBORDERWIDTH(tuple->uObject.fName))
				border_width[tuple->uObject.fName - SLIM_STYLE_NAME_BORDER_TOP_WIDTH] = tuple->uScalar;
			else if (SLIM_STYLE_ISBORDERSTYLE(tuple->uObject.fName))
				border_style[tuple->uObject.fName - SLIM_STYLE_NAME_BORDER_TOP_STYLE] = tuple->uEnum;
			p += cSlim_Style_TupleSizeTable[tuple->uObject.fType];
		}
		for (i = 0; i < SLIM_STYLE_EDGES; i++){
			if (border_style[i].fEnum == SLIM_STYLE_ENUM_NONE || border_style[i].fEnum == SLIM_STYLE_ENUM_HIDDEN){
				border_width[i].fEnum = SLIM_STYLE_ENUM_ANON;
				border_width[i].u.Integer = 0;
			}
		}
		/* output */
		for (i = 0; i < SLIM_STYLE_EDGES; i++){
			style_ex.fBorderWidth[i] = border_width[i].u.Integer;
			disp_style_ex.fBorderStyle[i] = border_style[i].fEnum;
		}
	}

	/* TBODY TROW TCELL */
	valign = TElementStyleReader_VerticalAlignTable(&reader);
	if (valign == SLIM_STYLE_ENUM_ANON) {
		slim_pix tcol_element_pix;
		TEditorItem *item;
		TEditorItem_Element *tcol_element;

		if (tcell->fColPix) {
			item = TPageEditor_LocateItem(self, tcell->fColPix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TCOL) {
				tcol_element_pix = item->uTCol.fElement;
			} else {
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TCOLGROUP);
				tcol_element_pix = item->uTColGroup.fElement;
			}
			TPageEditor_UnlocateItem(self, tcell->fColPix);
			tcol_element = TPageEditor_LockItem(self, tcol_element_pix);
			TElementStyleReader_Locate(&tcol_reader, &tcol_element->fCurrentStyle, style_class);
			valign = TElementStyleReader_VerticalAlignTable(&tcol_reader);
			TElementStyleReader_Unlocate(&tcol_reader);
			TPageEditor_UnlockItem(self, tcol_element_pix);
		}
	}
	if (valign == SLIM_STYLE_ENUM_ANON) {
		valign = style_class->fPreference->fVerticalAlignTable;
	}
	style_ex.fVerticalAlign = valign;
	disp_style_ex.fBackgroundColor = TElementStyleReader_BackgroundColorTable(&reader, self, tcell->fColPix);
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UpdateTCellDisplayStyleEx(self, &tcell->fDisplayStyleEx, &disp_style_ex);
	TPageEditor_UpdateTCellStyleEx(self, &tcell->fStyleEx, &style_ex);

	TPageEditor_UnlockItem(self, tcell_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
}

static void
TPageEditor_CheckTCellFrameRules(TPageEditor *self, slim_pix in_tcell_pix,
								 TEditorTableState *in_state)
{
	TEditorItem_TCell *tcell;
	TEditorTColInfo *col_info;
	TEditorTCellInfo *cell_info;
	slim_pix tr_pix;
	slim_int i;

	tcell = TPageEditor_LocateItem(self, in_tcell_pix);
	col_info = in_state->fColArray;
	cell_info = in_state->fCellArray + in_state->fTableInfo->fCols * tcell->fCellRow
		+ tcell->fCellCol;

	if (tcell->fCellRow == 0) {
		tcell->fEdgeFlag[SLIM_STYLE_TOP] = SLIM_TCELLEDGE_FLAG_FRAME_ABOVE;
	} else {
		tcell->fEdgeFlag[SLIM_STYLE_TOP] = SLIM_TCELLEDGE_FLAG_RULES_ROWS;
		/* groups top */
		tr_pix = TPageEditor_ParentItem(self, in_tcell_pix);
		if (!TPageEditor_PrevItem(self, tr_pix))
			tcell->fEdgeFlag[SLIM_STYLE_TOP] |= SLIM_TCELLEDGE_FLAG_RULES_GROUPS;
	}

	if (tcell->fCellCol + cell_info->fColSpan >= in_state->fTableInfo->fCols) {
		tcell->fEdgeFlag[SLIM_STYLE_RIGHT] = SLIM_TCELLEDGE_FLAG_FRAME_RHS;
	} else {
		tcell->fEdgeFlag[SLIM_STYLE_RIGHT] = SLIM_TCELLEDGE_FLAG_RULES_COLS;
		/* groups right */
		if (col_info[tcell->fCellCol + cell_info->fColSpan - 1].fColGroupBox != 
			col_info[tcell->fCellCol + cell_info->fColSpan].fColGroupBox)
			tcell->fEdgeFlag[SLIM_STYLE_RIGHT] |= SLIM_TCELLEDGE_FLAG_RULES_GROUPS;
	}

	if (tcell->fCellRow + cell_info->fRowSpan >= in_state->fTableInfo->fRows) {
		tcell->fEdgeFlag[SLIM_STYLE_BOTTOM] = SLIM_TCELLEDGE_FLAG_FRAME_BELOW;
	} else {
		tcell->fEdgeFlag[SLIM_STYLE_BOTTOM] = SLIM_TCELLEDGE_FLAG_RULES_ROWS;
		/* groups bottom */
		tr_pix = TPageEditor_ParentItem(self, in_tcell_pix);
		for(i = 0; i < cell_info->fRowSpan - 1 && tr_pix; i++)
			tr_pix = TPageEditor_NextItem(self, tr_pix);
		if (tr_pix == slim_pix_nil || TPageEditor_NextItem(self, tr_pix) == slim_pix_nil)
			tcell->fEdgeFlag[SLIM_STYLE_BOTTOM] |= SLIM_TCELLEDGE_FLAG_RULES_GROUPS;
	}

	if (tcell->fCellCol <= 0) {
		tcell->fEdgeFlag[SLIM_STYLE_LEFT] = SLIM_TCELLEDGE_FLAG_FRAME_LHS;
	} else {
		tcell->fEdgeFlag[SLIM_STYLE_LEFT] = SLIM_TCELLEDGE_FLAG_RULES_COLS;
		/* groups left */
		if (col_info[tcell->fCellCol].fColGroupBox != col_info[tcell->fCellCol - 1].fColGroupBox)
			tcell->fEdgeFlag[SLIM_STYLE_LEFT] |= SLIM_TCELLEDGE_FLAG_RULES_GROUPS;
	}

	if (col_info[tcell->fCellCol].fColBox)
		tcell->fColPix = col_info[tcell->fCellCol].fColBox;
	else
		tcell->fColPix = col_info[tcell->fCellCol].fColGroupBox;

	TPageEditor_UnlocateItem(self, in_tcell_pix);
}

static slim_bool
TPageEditor_FrameRules(TPageEditor *self, slim_pix in_pix, TEditorTableState *in_state)
{
	slim_pix pix, trow_pix, tcell_pix, block_pix, element_pix;
	slim_int type, bp;
	TEditorItem_Block *block;
	TEditorItem_TCell *tcell;
	TEditorTCellInfo *cur_cell;
	TEditorStyle_TCellEx *style_ex;

	pix = TPageEditor_FirstChild(self, in_pix);
	while (pix){
		type = TPageEditor_ItemTypeID(self, pix);
		switch(type) {
		case SLIM_EDITOR_TYPEID_TBODY:
			trow_pix = TPageEditor_FirstChild(self, pix);
			while (trow_pix){
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, trow_pix) == SLIM_EDITOR_TYPEID_TROW);
				tcell_pix = TPageEditor_FirstChild(self, trow_pix);
				while (tcell_pix){
					block_pix = TPageEditor_FirstChild(self, TPageEditor_FirstChild(self, tcell_pix));
					block = TPageEditor_LocateItem(self, block_pix);
					element_pix = block->fElement;
					TPageEditor_UnlocateItem(self, block_pix);
					TPageEditor_CheckTCellFrameRules(self, tcell_pix, in_state);

					if (element_pix != slim_pix_nil) {
						if (!TPageEditor_ComputeTCellStyle1a(self, element_pix))
							return slim_false;
					}

					tcell = TPageEditor_LocateItem(self, tcell_pix);
					cur_cell = in_state->fCellArray + in_state->fTableInfo->fCols * tcell->fCellRow
						+ tcell->fCellCol;
					if (tcell->fStyleEx) {
						style_ex = TPageEditor_LocateTCellStyleEx(self, tcell_pix);
						bp = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT] +
							style_ex->fPadding[SLIM_STYLE_RIGHT] + style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
						TPageEditor_UnlocateTCellStyleEx(self, tcell_pix);
						cur_cell->fMinWidthBP += bp;
						cur_cell->fMaxWidthBP += bp;
						cur_cell->fActMaxWidthBP += bp;
						if (cur_cell->fPxWidth >= 0)
							cur_cell->fPxWidth += bp;
					}
					TPageEditor_UnlocateItem(self, tcell_pix);

					tcell_pix = TPageEditor_NextItem(self, tcell_pix);
				}
				trow_pix = TPageEditor_NextItem(self, trow_pix);
			}
			break;
		}
		pix = TPageEditor_NextItem(self, pix);
	}
	return slim_true;
}

static slim_int
PageEditor_CompareBorderX(slim_int in_width1, slim_int in_style1, slim_int in_width2,
						  slim_int in_style2)
{
	slim_int style1, style2;

	if (in_style1 == SLIM_STYLE_ENUM_HIDDEN)
		return (in_style2 == SLIM_STYLE_ENUM_HIDDEN) ? 0 : 1;
	else if (in_style2 == SLIM_STYLE_ENUM_HIDDEN)
		return -1;

	if (in_style1 == SLIM_STYLE_ENUM_NONE)
		return (in_style2 == SLIM_STYLE_ENUM_NONE) ? 0 : -1;
	else if (in_style2 == SLIM_STYLE_ENUM_NONE)
		return 1;

	if (in_width1 != in_width2)
		return in_width1 - in_width2;

	/*	'double', 'solid', 'dashed', 'dotted', 'ridge', 'outset',
		'groove', and the lowest: 'inset'. */
	switch(in_style1) {
	case SLIM_STYLE_ENUM_DOUBLE:
		style1 = 7;
		break;
	case SLIM_STYLE_ENUM_SOLID:
		style1 = 6;
		break;
	case SLIM_STYLE_ENUM_DASHED:
		style1 = 5;
		break;
	case SLIM_STYLE_ENUM_DOTTED:
		style1 = 4;
		break;
	case SLIM_STYLE_ENUM_RIDGE:
		style1 = 3;
		break;
	case SLIM_STYLE_ENUM_OUTSET:
		style1 = 2;
		break;
	case SLIM_STYLE_ENUM_GROOVE:
		style1 = 1;
		break;
	case SLIM_STYLE_ENUM_INSET:
		style1 = 0;
		break;
	default:
		style1 = -1;
		break;
	}

	switch(in_style2) {
	case SLIM_STYLE_ENUM_DOUBLE:
		style2 = 7;
		break;
	case SLIM_STYLE_ENUM_SOLID:
		style2 = 6;
		break;
	case SLIM_STYLE_ENUM_DASHED:
		style2 = 5;
		break;
	case SLIM_STYLE_ENUM_DOTTED:
		style2 = 4;
		break;
	case SLIM_STYLE_ENUM_RIDGE:
		style2 = 3;
		break;
	case SLIM_STYLE_ENUM_OUTSET:
		style2 = 2;
		break;
	case SLIM_STYLE_ENUM_GROOVE:
		style2 = 1;
		break;
	case SLIM_STYLE_ENUM_INSET:
		style2 = 0;
		break;
	default:
		style2 = -1;
		break;
	}
	return style1 - style2;
}

static void
PageEditor_CompareBorder(TEditorTableState *in_state, slim_pix in_pix, slim_int in_colspan,
						 slim_int in_rowspan, slim_int *in_border_width, slim_int *in_border_style)
{
	TEditorTCellInfo *cell_info;
	slim_int i_col, i_row, cols, rows;

	if (in_colspan <= 0 || in_rowspan <= 0)
		return;

	cols = in_state->fTableInfo->fCols;
	rows = in_state->fTableInfo->fRows;

	/* top border */
	cell_info = in_state->fCurCell;
	for(i_col = 0; i_col < in_colspan; i_col++, cell_info++) {
		if (PageEditor_CompareBorderX(cell_info->fBorderWidthEx[SLIM_STYLE_TOP],
			cell_info->fBorderStyle[SLIM_STYLE_TOP],
			in_border_width[SLIM_STYLE_TOP], in_border_style[SLIM_STYLE_TOP]) < 0) {
			cell_info->fBorderWidthEx[SLIM_STYLE_TOP] = in_border_width[SLIM_STYLE_TOP];
			cell_info->fBorderStyle[SLIM_STYLE_TOP] = in_border_style[SLIM_STYLE_TOP];
			cell_info->fBorderPix[SLIM_STYLE_TOP] = in_pix;
			if (in_state->fCurRow > 0) {
				(cell_info - cols)->fBorderWidthEx[SLIM_STYLE_BOTTOM] = in_border_width[SLIM_STYLE_TOP];
				(cell_info - cols)->fBorderStyle[SLIM_STYLE_BOTTOM] = in_border_style[SLIM_STYLE_TOP];
				(cell_info - cols)->fBorderPix[SLIM_STYLE_BOTTOM] = in_pix;
			}
		}
	}
	/* bottom border */
	cell_info = in_state->fCurCell + (in_rowspan - 1) * cols;
	for(i_col = 0; i_col < in_colspan; i_col++, cell_info++) {
		if (PageEditor_CompareBorderX(cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM],
			cell_info->fBorderStyle[SLIM_STYLE_BOTTOM],
			in_border_width[SLIM_STYLE_BOTTOM], in_border_style[SLIM_STYLE_BOTTOM]) < 0) {
			cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM] = in_border_width[SLIM_STYLE_BOTTOM];
			cell_info->fBorderStyle[SLIM_STYLE_BOTTOM] = in_border_style[SLIM_STYLE_BOTTOM];
			cell_info->fBorderPix[SLIM_STYLE_BOTTOM] = in_pix;
			if (in_state->fCurRow + in_rowspan < rows) {
				(cell_info + cols)->fBorderWidthEx[SLIM_STYLE_TOP] = in_border_width[SLIM_STYLE_BOTTOM];
				(cell_info + cols)->fBorderStyle[SLIM_STYLE_TOP] = in_border_style[SLIM_STYLE_BOTTOM];
				(cell_info + cols)->fBorderPix[SLIM_STYLE_TOP] = in_pix;
			}
		}
	}
	/* left border */
	cell_info = in_state->fCurCell;
	for(i_row = 0; i_row < in_rowspan; i_row++, cell_info += cols) {
		if (PageEditor_CompareBorderX(cell_info->fBorderWidthEx[SLIM_STYLE_LEFT],
			cell_info->fBorderStyle[SLIM_STYLE_LEFT],
			in_border_width[SLIM_STYLE_LEFT], in_border_style[SLIM_STYLE_LEFT]) < 0) {
			cell_info->fBorderWidthEx[SLIM_STYLE_LEFT] = in_border_width[SLIM_STYLE_LEFT];
			cell_info->fBorderStyle[SLIM_STYLE_LEFT] = in_border_style[SLIM_STYLE_LEFT];
			cell_info->fBorderPix[SLIM_STYLE_LEFT] = in_pix;
			if (in_state->fCurCol > 0) {
				(cell_info - 1)->fBorderWidthEx[SLIM_STYLE_RIGHT] = in_border_width[SLIM_STYLE_LEFT];
				(cell_info - 1)->fBorderStyle[SLIM_STYLE_RIGHT] = in_border_style[SLIM_STYLE_LEFT];
				(cell_info - 1)->fBorderPix[SLIM_STYLE_RIGHT] = in_pix;
			}
		}
	}
	/* right border */
	cell_info = in_state->fCurCell + in_colspan - 1;
	for(i_row = 0; i_row < in_rowspan; i_row++, cell_info += cols) {
		if (PageEditor_CompareBorderX(cell_info->fBorderWidthEx[SLIM_STYLE_RIGHT],
			cell_info->fBorderStyle[SLIM_STYLE_RIGHT],
			in_border_width[SLIM_STYLE_RIGHT], in_border_style[SLIM_STYLE_RIGHT]) < 0) {
			cell_info->fBorderWidthEx[SLIM_STYLE_RIGHT] = in_border_width[SLIM_STYLE_RIGHT];
			cell_info->fBorderStyle[SLIM_STYLE_RIGHT] = in_border_style[SLIM_STYLE_RIGHT];
			cell_info->fBorderPix[SLIM_STYLE_RIGHT] = in_pix;
			if (in_state->fCurCol + in_colspan < cols) {
				(cell_info + 1)->fBorderWidthEx[SLIM_STYLE_LEFT] = in_border_width[SLIM_STYLE_RIGHT];
				(cell_info + 1)->fBorderStyle[SLIM_STYLE_LEFT] = in_border_style[SLIM_STYLE_RIGHT];
				(cell_info + 1)->fBorderPix[SLIM_STYLE_LEFT] = in_pix;
			}
		}
	}
}

static void
PageEditor_CheckBorder(TEditorTableState *in_state, slim_pix in_pix, slim_int in_colspan,
						slim_int in_rowspan, slim_int *out_flag, slim_int *out_max_width)
{
	TEditorTCellInfo *cell_info;
	slim_int i_col, i_row, cols, max, i;
	slim_bool flag;

	if (in_colspan == 0 || in_rowspan == 0) {
		for(i = 0; i < SLIM_STYLE_EDGES; i++) {
			out_flag[i] = slim_true;
			out_max_width[i] = 0;
		}
		return;
	}

	cols = in_state->fTableInfo->fCols;

	/* top border */
	max = 0;
	flag = slim_false;
	cell_info = in_state->fCurCell;
	for(i_col = 0; i_col < in_colspan; i_col++, cell_info++) {
		if (cell_info->fBorderPix[SLIM_STYLE_TOP] == in_pix)
			flag = slim_true;
		if (max < cell_info->fBorderWidthEx[SLIM_STYLE_TOP])
			max = cell_info->fBorderWidthEx[SLIM_STYLE_TOP];
	}
	out_flag[SLIM_STYLE_TOP] = flag;
	out_max_width[SLIM_STYLE_TOP] = max;
	/* bottom border */
	max = 0;
	flag = slim_false;
	cell_info = in_state->fCurCell + (in_rowspan - 1) * cols;
	for(i_col = 0; i_col < in_colspan; i_col++, cell_info++) {
		if (cell_info->fBorderPix[SLIM_STYLE_BOTTOM] == in_pix)
			flag = slim_true;
		if (max < cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM])
			max = cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM];
	}
	out_flag[SLIM_STYLE_BOTTOM] = flag;
	out_max_width[SLIM_STYLE_BOTTOM] = max;
	/* left border */
	max = 0;
	flag = slim_false;
	cell_info = in_state->fCurCell;
	for(i_row = 0; i_row < in_rowspan; i_row++, cell_info += cols) {
		if (cell_info->fBorderPix[SLIM_STYLE_LEFT] == in_pix)
			flag = slim_true;
		if (max < cell_info->fBorderWidthEx[SLIM_STYLE_LEFT])
			max = cell_info->fBorderWidthEx[SLIM_STYLE_LEFT];
	}
	out_flag[SLIM_STYLE_LEFT] = flag;
	out_max_width[SLIM_STYLE_LEFT] = max;
	/* right border */
	max = 0;
	flag = slim_false;
	cell_info = in_state->fCurCell + in_colspan - 1;
	for(i_row = 0; i_row < in_rowspan; i_row++, cell_info += cols) {
		if (cell_info->fBorderPix[SLIM_STYLE_RIGHT] == in_pix)
			flag = slim_true;
		if (max < cell_info->fBorderWidthEx[SLIM_STYLE_RIGHT])
			max = cell_info->fBorderWidthEx[SLIM_STYLE_RIGHT];
	}
	out_flag[SLIM_STYLE_RIGHT] = flag;
	out_max_width[SLIM_STYLE_RIGHT] = max;
}

static void
TPageEditor_CollapseBorder(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table)
{
	slim_int i_col, i_row, border, max[SLIM_STYLE_EDGES], flag[SLIM_STYLE_EDGES], i;
	slim_pix tcell_pix;
	TEditorTableInfo *table_info;
	TEditorTCellInfo *cell_info;
	TEditorTableState state;
	TEditorItem_Table *table;
	TEditorItem_TCell *tcell;
	TEditorStyle_TCellEx *p_style_ex, style_ex;
	TEditorStyle_TCellDisplayEx *p_disp_style_ex;

	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);

	table = TPageEditor_LockItem(self, in_pix);
	state.fCurRow = 0;
	state.fCurCol = 0;
	state.fCurCell = state.fCellArray;
	PageEditor_CompareBorder(&state, in_pix, table_info->fCols, table_info->fRows,
		table->fStyle.fBorderWidth, table->fDisplayStyle.fBorderStyle);
	TPageEditor_UnlockItem(self, in_pix);

	/* compare borders */
	cell_info = state.fCellArray;
	for(i_row = 0; i_row < table_info->fRows; i_row++) {
		for(i_col = 0; i_col < table_info->fCols; i_col++, cell_info++) {
			if (!(cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED))
				continue;
			tcell_pix = cell_info->fCellBox;
			state.fCurRow = i_row;
			state.fCurCol = i_col;
			state.fCurCell = cell_info;
			p_style_ex = TPageEditor_LockTCellStyleEx(self, tcell_pix);
			p_disp_style_ex = TPageEditor_LockTCellDisplayStyleEx(self, tcell_pix);
			PageEditor_CompareBorder(&state, tcell_pix, cell_info->fColSpan, cell_info->fRowSpan,
				p_style_ex->fBorderWidth, p_disp_style_ex->fBorderStyle);
			TPageEditor_UnlockTCellDisplayStyleEx(self, tcell_pix);
			TPageEditor_UnlockTCellStyleEx(self, tcell_pix);
		}
	}

#if 0
{
	SLIM_DP(("collapse border"));
	cell_info = state.fCellArray;
	for(i_row = 0; i_row < table_info->fRows; i_row++) {
		for(i_col = 0; i_col < table_info->fCols; i_col++, cell_info++) {
			SLIM_DPW(("(%d %d %d %d)", cell_info->fBorderWidthEx[SLIM_STYLE_TOP],
				cell_info->fBorderWidthEx[SLIM_STYLE_RIGHT],
				cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM],
				cell_info->fBorderWidthEx[SLIM_STYLE_LEFT]));
		}
		SLIM_DP((""));
	}
}
#endif

	/* compute coordinates */
	state.fCurRow = 0;
	state.fCurCol = 0;
	state.fCurCell = state.fCellArray;
	PageEditor_CheckBorder(&state, in_pix, table_info->fCols, table_info->fRows, flag, max);
	table = TPageEditor_LocateItem(self, in_pix);
	for(i = 0; i < SLIM_STYLE_EDGES; i++) {
		if (flag[i]) {
			table_info->fRectWidthEx[i] = SLIM_EDGE_HALF_OUTSIDE(table->fStyle.fBorderWidth[i], i);
		} else {
			table_info->fRectWidthEx[i] = 0;
			table->fStyle.fBorderWidth[i] = 0;
		}
		table_info->fBoundWidthEx[i] = SLIM_EDGE_HALF_OUTSIDE(max[i], i);
	}
	TPageEditor_UnlocateItem(self, in_pix);

	cell_info = state.fCellArray;
	for(i_row = 0; i_row < table_info->fRows; i_row++) {
		for(i_col = 0; i_col < table_info->fCols; i_col++, cell_info++) {
			if (!(cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED))
				continue;
			tcell_pix = cell_info->fCellBox;
			state.fCurRow = i_row;
			state.fCurCol = i_col;
			state.fCurCell = cell_info;
			PageEditor_CheckBorder(&state, tcell_pix, cell_info->fColSpan,
				cell_info->fRowSpan, flag, max);
			tcell = TPageEditor_LockItem(self, tcell_pix);
			TPageEditor_CopyTCellStyleEx(self, tcell->fStyleEx, &style_ex);
			border = style_ex.fBorderWidth[SLIM_STYLE_LEFT] +
				style_ex.fBorderWidth[SLIM_STYLE_RIGHT];
			for(i = 0; i < SLIM_STYLE_EDGES; i++) {
				if (flag[i]) {
					cell_info->fBorderWidthEx[i] =
						SLIM_EDGE_HALF_OUTSIDE(style_ex.fBorderWidth[i], i);
				} else {
					cell_info->fBorderWidthEx[i] = -SLIM_EDGE_HALF_INSIDE(max[i], i);
					style_ex.fBorderWidth[i] = 0;
				}
			}
			border = SLIM_EDGE_HALF_INSIDE(max[SLIM_STYLE_LEFT], SLIM_STYLE_LEFT)
				+ SLIM_EDGE_HALF_INSIDE(max[SLIM_STYLE_RIGHT], SLIM_STYLE_RIGHT) - border;
			cell_info->fMinWidthBP += border;
			cell_info->fMaxWidthBP += border;
			cell_info->fActMaxWidthBP += border;
			if (cell_info->fPxWidth >= 0)
				cell_info->fPxWidth += border;
			TPageEditor_UpdateTCellStyleEx(self, &tcell->fStyleEx, &style_ex);
			TPageEditor_UnlockItem(self, tcell_pix);
		}
	}

	TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
}

/* table-layout: fixed; */
static void
TPageEditor_CollectTCellInfoFixedLayout(TPageEditor *self, TEditorItem_Table *in_table, TEditorTableState *in_state)
{
	TEditorTableInfo *table_info;
	TEditorTCellInfo *cell_info;
	TEditorTColInfo *col_info;
	slim_int i_col, auto_cols, i, w, ww;

	table_info = in_state->fTableInfo;
	if (table_info->fRows < 1)
		return;
	cell_info = in_state->fCellArray;
	col_info = in_state->fColArray;
	for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++, col_info++){
		if (col_info->fUpperWidth == 0) {
			col_info->fMinWidth = col_info->fMaxWidth; /* <col width = px> */
		}
		if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) {
			if (cell_info->fPxWidth >= 0) {
				cell_info->fMaxWidthBP = SLIM_MAX(cell_info->fMinWidthBP, cell_info->fPxWidth);
				cell_info->fUpperWidthBP = 0;
			}
			if (cell_info->fColSpan == 1) {
				if (col_info->fUpperWidth > 0 && col_info->fMultiWidth < 0) {
					/* width of col is auto */
					col_info->fMinWidth = cell_info->fMaxWidthBP; /* <td width = px> */
					col_info->fMaxWidth = cell_info->fMaxWidthBP; /* <td width = px> */
					col_info->fPerWidth = cell_info->fPerWidth; /* <td width = %> */
					if (col_info->fUpperWidth > cell_info->fUpperWidthBP)
						col_info->fUpperWidth = cell_info->fUpperWidthBP;
				}
			} else if (cell_info->fColSpan > 1) {
				auto_cols = 0;
				for (i = 0; i < cell_info->fColSpan; i++){
					if (col_info[i].fUpperWidth > 0 && col_info[i].fMultiWidth < 0) {
						auto_cols++;
					}
				}
				if (auto_cols > 0) {
					w = cell_info->fMaxWidthBP;
					if (w > 0) {
						ww = w / cell_info->fColSpan;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							if (col_info[i].fUpperWidth > 0 && col_info[i].fMultiWidth < 0) {
								col_info[i].fMinWidth = ww;
								col_info[i].fMaxWidth = ww;
							}
							w -= ww;
						}
						if (col_info[i].fUpperWidth > 0 && col_info[i].fMultiWidth < 0) {
							col_info[i].fMinWidth = ww;
							col_info[i].fMaxWidth = w;
						}
					}
					w = cell_info->fPerWidth;
					if (w > 0) {
						ww = w / cell_info->fColSpan;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							if (col_info[i].fUpperWidth > 0 && col_info[i].fMultiWidth < 0) {
								col_info[i].fPerWidth = ww;
							}
							w -= ww;
						}
						if (col_info[i].fUpperWidth > 0 && col_info[i].fMultiWidth < 0) {
							col_info[i].fPerWidth = ww;
						}
					}
					for (i = 0; i < cell_info->fColSpan; i++){
						if (col_info[i].fUpperWidth > 0 && col_info[i].fMultiWidth < 0) {
							if (col_info[i].fUpperWidth > cell_info->fUpperWidthBP)
								col_info[i].fUpperWidth = cell_info->fUpperWidthBP;
						}
					}
				}
			}
		}
	}
SLIM_DP_COLINFO(in_state->fColArray, table_info->fCols);
}

/* table-layout: auto; */
static void
TPageEditor_CollectTCellInfo(TPageEditor *self, TEditorItem_Table *in_table, TEditorTableState *in_state)
{
	TEditorTableInfo *table_info;
	slim_int i_row, i_col, maxw, minw, fitw, i, w, ww, www, auto_cols, uppw;
	slim_int spacing, actmaxw, perw, per0maxw, last_i, per0cols, lower_bound, width;
	TEditorTCellInfo *cell_info;
	TEditorTColInfo *col_info;

	table_info = in_state->fTableInfo;
#if 0
	SLIM_DP(("captions = %d", table_info->fCaps));
	cell_info = in_state->fCellArray;
	for (i_row = 0; i_row < table_info->fRows; i_row++){
		col_info = in_state->fColArray;
		SLIM_DPW(("cell"));
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++, col_info++){
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) {
				SLIM_DPW(("[%d:%d:%d(%d%%)]", cell_info->fMinWidthBP, cell_info->fMaxWidthBP,
					cell_info->fUpperWidthBP, SLIM_DECIMAL_FIXED_POINT_INT(cell_info->fPerWidth)));
				SLIM_ASSERT(cell_info->fMinWidthBP <= cell_info->fMaxWidthBP);
			}
		}
		SLIM_DP((""));
	}
#endif
	col_info = in_state->fColArray;
	for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		width = -1;
		for (i_row = 0; i_row < table_info->fRows; i_row++){
			cell_info = &in_state->fCellArray[i_col + i_row * table_info->fCols];
			if ((cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) && cell_info->fColSpan == 1){
				if (col_info->fFitWidth < cell_info->fFitWidthBP)
					col_info->fFitWidth = cell_info->fFitWidthBP;
				if (col_info->fMinWidth < cell_info->fMinWidthBP)
					col_info->fMinWidth = cell_info->fMinWidthBP;
				if (col_info->fMaxWidth < cell_info->fMaxWidthBP) {
					col_info->fMaxWidth = cell_info->fMaxWidthBP;
					width = cell_info->fPxWidth;
				} else if (col_info->fMaxWidth == cell_info->fMaxWidthBP) {
					if (width < cell_info->fPxWidth)
						width = cell_info->fPxWidth;
				}
				if (col_info->fActMaxWidth < cell_info->fActMaxWidthBP)
					col_info->fActMaxWidth = cell_info->fActMaxWidthBP;
				if (col_info->fUpperWidth > cell_info->fUpperWidthBP)
					col_info->fUpperWidth = cell_info->fUpperWidthBP;
				if (col_info->fPxWidth < cell_info->fPxWidth)
					col_info->fPxWidth = cell_info->fPxWidth;
				if (col_info->fPerWidth < cell_info->fPerWidth)
					col_info->fPerWidth = cell_info->fPerWidth;
			}
		}
		if (col_info->fPxWidth >= 0) {
			if (col_info->fPxWidth >= col_info->fMaxWidth || col_info->fPxWidth == width) {
				col_info->fMaxWidth = SLIM_MAX(col_info->fMinWidth, col_info->fPxWidth);
				col_info->fUpperWidth = 0;
			}
		}
SLIM_DP_COLINFO(in_state->fColArray, table_info->fCols);
	}
	col_info = &in_state->fColArray[table_info->fCols - 1];
	for (i_col = table_info->fCols - 1; i_col >= 0; i_col--, col_info--){
		for (i_row = 0; i_row < table_info->fRows; i_row++){
			cell_info = &in_state->fCellArray[i_col + i_row * table_info->fCols];
			if ((cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) && cell_info->fColSpan > 1){
SLIM_DP_COLINFO(col_info, cell_info->fColSpan);
				if (cell_info->fPxWidth >= 0) {
					cell_info->fMaxWidthBP = SLIM_MAX(cell_info->fMinWidthBP, cell_info->fPxWidth);
					cell_info->fUpperWidthBP = 0;
				}
				spacing = in_table->fStyle.fHSpacing * (cell_info->fColSpan - 1);
				maxw = 0; uppw = 0; auto_cols = 0;
				for (i = 0; i < cell_info->fColSpan; i++){
					maxw += col_info[i].fMaxWidth;
					if (col_info[i].fUpperWidth > 0 || col_info[i].fPerWidth > 0) {	/* width is auto or percent */
						uppw += col_info[i].fMaxWidth;
						auto_cols++;
					}
				}
				lower_bound = spacing + cell_info->fColSpan;
				w = SLIM_MAX(cell_info->fMaxWidthBP, lower_bound) - (maxw + spacing);
				if (w > 0){
					if (maxw == 0){
						ww = w / cell_info->fColSpan;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							col_info[i].fMaxWidth += ww;
							w -= ww;
						}
						col_info[i].fMaxWidth += w;
					} else if (auto_cols == 0) {
						ww = w;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							www = ww * col_info[i].fMaxWidth / maxw;
							col_info[i].fMaxWidth += www;
							w -= www;
						}
						col_info[i].fMaxWidth += w;
					} else if (uppw == 0) {
						ww = w / auto_cols;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							if (col_info[i].fUpperWidth > 0 || col_info[i].fPerWidth > 0) {
								col_info[i].fMaxWidth += ww;
								w -= ww;
							}
						}
						col_info[i].fMaxWidth += w;
					}else{
						ww = w;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							if (col_info[i].fUpperWidth > 0 || col_info[i].fPerWidth > 0) {
								www = ww * col_info[i].fMaxWidth / uppw;
								col_info[i].fMaxWidth += www;
								w -= www;
							}
						}
						col_info[i].fMaxWidth += w;
					}
				}
				minw = 0; maxw = 0; actmaxw = 0;
				perw = 0; per0maxw = 0; per0cols = 0;
				for (i = 0; i < cell_info->fColSpan; i++){
					minw += col_info[i].fMinWidth;
					maxw += col_info[i].fMaxWidth;
					actmaxw += col_info[i].fActMaxWidth;
					perw += col_info[i].fPerWidth;
					if (col_info[i].fPerWidth == 0) {
						per0maxw += col_info[i].fMaxWidth;
						per0cols++;
					}
				}
				w = SLIM_MAX(cell_info->fMinWidthBP, lower_bound) - (minw + spacing);
				if (w > 0){
					SLIM_ASSERT(maxw > minw);
					if (maxw > minw){
						ww = w;
						for (i = 0; i < cell_info->fColSpan; i++){
							www = ww * (col_info[i].fMaxWidth - col_info[i].fMinWidth) / (maxw - minw);
							col_info[i].fMinWidth += www;
							w -= www;
						}
						SLIM_ASSERT(w >= 0 && w < cell_info->fColSpan);
						for (i = 0; i < cell_info->fColSpan - 1 && w > 0; i++){
							if (col_info[i].fMaxWidth > col_info[i].fMinWidth) {
								col_info[i].fMinWidth += 1;
								w -= 1;
							}
						}
						if (w > 0)
							col_info[i].fMinWidth += w;
					}
				}
				fitw = 0; minw = 0;
				for (i = 0; i < cell_info->fColSpan; i++){
					fitw += col_info[i].fFitWidth;
					minw += col_info[i].fMinWidth;
				}
				w = SLIM_MAX(cell_info->fFitWidthBP, lower_bound) - (fitw + spacing);
				if (w > 0){
					SLIM_ASSERT(minw > fitw);
					if (minw > fitw){
						ww = w;
						for (i = 0; i < cell_info->fColSpan; i++){
							www = ww * (col_info[i].fMinWidth - col_info[i].fFitWidth) / (minw - fitw);
							col_info[i].fFitWidth += www;
							w -= www;
						}
						SLIM_ASSERT(w >= 0 && w < cell_info->fColSpan);
						for (i = 0; i < cell_info->fColSpan - 1 && w > 0; i++){
							if (col_info[i].fMinWidth > col_info[i].fFitWidth) {
								col_info[i].fFitWidth += 1;
								w -= 1;
							}
						}
						if (w > 0)
							col_info[i].fFitWidth += w;
					}
				}
				w = SLIM_MAX(cell_info->fActMaxWidthBP, lower_bound) - (actmaxw + spacing);
				if (w > 0){
					if (maxw > 0){
						ww = w;
						for (i = 0; i < cell_info->fColSpan - 1; i++){
							www = ww * col_info[i].fMaxWidth / maxw;
							col_info[i].fActMaxWidth += www;
							w -= www;
						}
						col_info[i].fActMaxWidth += w;
					}
				}
				w = cell_info->fUpperWidthBP;
				if (w >= 0){
					ww = w / cell_info->fColSpan;
					for (i = 0; i < cell_info->fColSpan - 1; i++){
						if (col_info[i].fUpperWidth > ww)
							col_info[i].fUpperWidth = ww;
						w -= ww;
					}
					if (col_info[i].fUpperWidth > w)
						col_info[i].fUpperWidth = w;
				}
				w = cell_info->fPerWidth - perw;
				if (w > 0 && per0cols > 0) {
					if (per0maxw > 0) {
						ww = w;
						last_i = -1;
						for (i = 0; i < cell_info->fColSpan; i++){
							if (col_info[i].fPerWidth == 0) {
								www = ww * col_info[i].fMaxWidth / per0maxw;
								col_info[i].fPerWidth = www;
								w -= www;
								last_i = i;
							}
						}
						if (last_i >= 0)
							col_info[last_i].fPerWidth += w;
					} else {
						ww = w / per0cols;
						last_i = -1;
						for (i = 0; i < cell_info->fColSpan; i++){
							if (col_info[i].fPerWidth == 0) {
								col_info[i].fPerWidth = ww;
								w -= ww;
								last_i = i;
							}
						}
						if (last_i >= 0)
							col_info[last_i].fPerWidth += w;
					}
				}
SLIM_DP_COLINFO(col_info, cell_info->fColSpan);
			}
		}
	}
SLIM_DP_COLINFO(in_state->fColArray, table_info->fCols);
}

slim_bool
TPageEditor_MeasureTable(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table)
{
	slim_pix table_info_pix;
	TEditorTableInfo *table_info;
	slim_int rows, cols, caps, i_col, maxw, minw, fitw, i, border;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	slim_int anonymous_cols;
#endif
	TEditorTableState state;
	TEditorTColInfo *col_info;

	if (in_table->fTableInfo == slim_pix_nil) {
		table_info_pix = TPageEditor_NewItem(self, sizeof(TEditorTableInfo));
		if (table_info_pix == slim_pix_nil)
			return slim_false;
	} else {
		table_info_pix = in_table->fTableInfo;
	}
	/* clear fTableFlag for format */
	in_table->fTableFlag &= ~(SLIM_EDITOR_TABLE_SPLIT|SLIM_EDITOR_TABLE_TABLEIMAGE|SLIM_EDITOR_TABLE_CLUMPSPLIT);
	table_info = TPageEditor_LockItem(self, table_info_pix);
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	if (!TPageEditor_DetermineRowsCols(self, in_pix, &rows, &cols, &anonymous_cols, &caps))
#else
	if (!TPageEditor_DetermineRowsCols(self, in_pix, &rows, &cols, &caps))
#endif
		goto error_exit;
	table_info->fCellArray = slim_handle_zeroalloc(rows * cols * sizeof(TEditorTCellInfo));
	if (table_info->fCellArray == slim_nil)
		goto error_exit;
	table_info->fColArray = slim_handle_zeroalloc(cols * sizeof(TEditorTColInfo));
	if (table_info->fColArray == slim_nil)
		goto error_exit;
	table_info->fRowArray = slim_handle_zeroalloc(rows * sizeof(TEditorTRowInfo));
	if (table_info->fRowArray == slim_nil)
		goto error_exit;
	table_info->fCaptionArray = slim_handle_zeroalloc(caps * sizeof(TEditorTCaptionInfo));
	if (table_info->fCaptionArray == slim_nil)
		goto error_exit;
	in_table->fTableInfo = table_info_pix;
	table_info->fRows = rows; table_info->fCols = cols;
	table_info->fCaps = caps;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	table_info->fAnonymousCols = anonymous_cols; 
#endif
	TPageEditor_UnlockItem(self, table_info_pix);

	table_info = TPageEditor_LockTableInfo(self, table_info_pix, &state);
	if (!TPageEditor_MeasureTableX(self, in_pix, in_table, &state))
		goto error_exit_2;
	/* for border-collapse: separate */
	for(i = 0; i < SLIM_STYLE_EDGES; i++) {
		table_info->fBoundWidthEx[i] = in_table->fStyle.fBorderWidth[i];
		table_info->fRectWidthEx[i] = in_table->fStyle.fBorderWidth[i];
	}
	if (!TPageEditor_FrameRules(self, in_pix, &state))
		goto error_exit_2;
	TPageEditor_UnlockTableInfo(self, table_info_pix, &state);

	if (in_table->fStyle.fBorderCollapse == SLIM_STYLE_ENUM_COLLAPSE)
		TPageEditor_CollapseBorder(self, in_pix, in_table);

	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);
	if (in_table->fStyle.fTableLayout == SLIM_STYLE_ENUM_FIXED)
		TPageEditor_CollectTCellInfoFixedLayout(self, in_table, &state);
	else
		TPageEditor_CollectTCellInfo(self, in_table, &state);
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	border = (in_table->fStyle.fHSpacing) * (table_info->fCols - table_info->fAnonymousCols + 1) +
		table_info->fBoundWidthEx[SLIM_STYLE_LEFT] + table_info->fBoundWidthEx[SLIM_STYLE_RIGHT];
#else
	border = in_table->fStyle.fHSpacing * (table_info->fCols + 1) +
		table_info->fBoundWidthEx[SLIM_STYLE_LEFT] + table_info->fBoundWidthEx[SLIM_STYLE_RIGHT];
#endif
	minw = border; maxw = border;
	fitw = 0;
	col_info = state.fColArray;
	for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		fitw += col_info->fFitWidth;
		minw += col_info->fMinWidth;
		maxw += col_info->fMaxWidth;
		SLIM_ASSERT(col_info->fFitWidth <= col_info->fMinWidth);
		SLIM_ASSERT(col_info->fMinWidth <= col_info->fMaxWidth);
	}

	if (table_info->fCaps > 0) {
		slim_int cap_minw, cap_maxw, i_cap;
		TEditorTCaptionInfo *cap_info;

		cap_minw = cap_maxw = 0;
		cap_info = state.fCaptionArray;
		for(i_cap = 0; i_cap < table_info->fCaps; i_cap++, cap_info++) {
			if (fitw < cap_info->fFitWidth)
				fitw = cap_info->fFitWidth;
			if (cap_minw < cap_info->fMinWidth)
				cap_minw = cap_info->fMinWidth;
			if (cap_maxw < cap_info->fMaxWidth)
				cap_maxw = cap_info->fMaxWidth;
		}
		if (table_info->fCols > 0) { 
			if (minw < cap_minw) {
				TEditorTColInfo_ExpandWidth(state.fColArray, table_info->fCols, cap_minw - minw,
					SLIM_OFFSETOF(TEditorTColInfo, fMinWidth), maxw - border);
				minw = cap_minw;
			}
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
			border = in_table->fStyle.fHSpacing * (table_info->fCols - table_info->fAnonymousCols + 1) +
#else	
			border = in_table->fStyle.fHSpacing * (table_info->fCols + 1) +
#endif
				table_info->fBoundWidthEx[SLIM_STYLE_LEFT] + table_info->fBoundWidthEx[SLIM_STYLE_RIGHT];
			minw = border; maxw = border;
			col_info = state.fColArray;
			for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
				if (col_info->fMaxWidth < col_info->fMinWidth)
					col_info->fMaxWidth = col_info->fMinWidth;
				minw += col_info->fMinWidth;
				maxw += col_info->fMaxWidth;
			}
		} else {
			if (minw < cap_minw)
				minw = cap_minw;
			if (maxw < cap_maxw)
				maxw = cap_maxw;
		}
	}

#if 0
if (table_info->fCaps > 0) {
	TEditorTCaptionInfo *cap_info;
	slim_int i_cap;
	cap_info = state.fCaptionArray;
	SLIM_DPW(("measure caption"));
	for (i_cap = 0; i_cap < table_info->fCaps - 1; i_cap++, cap_info++){
		SLIM_DPW(("[%d:%d:%d]", cap_info->fMinWidth, cap_info->fMaxWidth,
			cap_info->fUpperWidth));
	}
	SLIM_DP(("[%d:%d:%d]", cap_info->fMinWidth, cap_info->fMaxWidth,
		cap_info->fUpperWidth));
}
#endif

	table_info->fFitWidth = fitw;
	table_info->fMinWidth = minw;
	table_info->fMaxWidth = maxw;

	SLIM_ASSERT(table_info->fMinWidth <= table_info->fMaxWidth);
	TPageEditor_UnlockTableInfo(self, table_info_pix, &state);

	return slim_true;

error_exit_2:
	slim_handle_unlock(table_info->fCellArray);
	slim_handle_unlock(table_info->fColArray);
	slim_handle_unlock(table_info->fRowArray);
	slim_handle_unlock(table_info->fCaptionArray);
error_exit:
	TPageEditor_UnlockItem(self, table_info_pix);
	TPageEditor_ClearTableInfo(self, table_info_pix);
	return slim_false;
}

static slim_int
TPageEditor_TableAvailWidth(TPageEditor *self, slim_pix in_pix, TEditorTableInfo *in_table_info)
{
	slim_pix block_pix, element_pix, containing_pix, parent_block_pix;
	TEditorItem_Block *block;
	slim_int w, h, y, y2, leftedge, rightedge, width, margin, bindtype;
	TEditorStyle_BlockEx *parent_style_ex, *style_ex;
#ifdef SLIM_CONFIG_DEBUG
	TEditorItem_Block *parent;
#endif

	width = -1;
	block_pix = TPageEditor_ParentItem(self, in_pix);
	if (block_pix){
		block = TPageEditor_LocateItem(self, block_pix);
		SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
		element_pix = block->fElement;
		if (block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			bindtype = -1;
		else
			bindtype = TPageEditor_ElementBindType(self, element_pix);
		margin = block->fStyle.fMargin[SLIM_STYLE_LEFT] + block->fStyle.fMargin[SLIM_STYLE_RIGHT];
		TPageEditor_UnlocateItem(self, block_pix);
		switch(bindtype) {
		case SLIM_EDITOR_BIND_INLINETABLE:
		case SLIM_EDITOR_BIND_FLOATTABLE:
			TPageEditor_ContainingBlockSize(self, element_pix, &w, &h, &containing_pix);
			if (containing_pix){
				block = TPageEditor_LocateItem(self, containing_pix);
				SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
				SLIM_ASSERT(!(block->fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH));
				width = w;
				TPageEditor_UnlocateItem(self, containing_pix);
			}
			break;
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			break;
		default:
			parent_block_pix = TPageEditor_ParentItem(self, block_pix);
#ifdef SLIM_CONFIG_DEBUG
			parent = TPageEditor_LocateItem(self, parent_block_pix);
			SLIM_ASSERT(!(parent->fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH));
			TPageEditor_UnlocateItem(self, parent_block_pix);
#endif
			block = TPageEditor_LocateItem(self, block_pix);
			style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
			/* available width */
			y = block->fRect.fY;
			TPageEditor_CalcAvailWidth(self, parent_block_pix, block->fRect.fY, &leftedge, &rightedge);
			width = rightedge - leftedge;
			if (style_ex->fClear != SLIM_STYLE_ENUM_BOTH && width < in_table_info->fMinWidth) {
				parent_style_ex = TPageEditor_LocateBlockStyleEx(self, parent_block_pix);
				TPageEditor_CalcBlockYPosition(self, block_pix, block, SLIM_STYLE_ENUM_BOTH, parent_block_pix, parent_style_ex, &y2);
				TPageEditor_UnlocateBlockStyleEx(self, parent_block_pix);
				if (y < y2) {
					/* experimental implementation */
					TPageEditor_CalcAvailWidth(self, parent_block_pix, y2, &leftedge, &rightedge);
					width = rightedge - leftedge;
					block->fRect.fY = y2;
					block->fBlockFlag |= SLIM_EDITOR_BLOCK_CLEARED;
				}
			}
			TPageEditor_UnlocateBlockStyleEx(self, block_pix);
			TPageEditor_UnlocateItem(self, block_pix);
			break;
		}
		if (width >= 0) {
			width -= margin;
			if (width < 0)
				width = 0;
		}
	}
	return width;
}

static slim_int
TPageEditor_AdjustTableWidth(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table, TEditorTableInfo *in_table_info,
							 slim_int in_width)
{
	slim_int avail_width;

	if ((in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) ||
		TBrowserPane_IsFitIntoPane(self->fPane)){
		avail_width = TPageEditor_TableAvailWidth(self, in_pix, in_table_info);
		if (avail_width >= 0 && in_width > avail_width)
			in_width = avail_width;
	}
	return in_width;
}

static slim_bool
TPageEditor_CheckTColWidthX(TPageEditor *self, TEditorTableState *in_state,
	slim_int in_col_l, slim_int in_col_r, slim_int in_width,
	slim_int in_tmpw)
{
	if (in_width >= in_tmpw) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static slim_bool
TPageEditor_CheckTColWidth(TPageEditor *self, TEditorItem_Table *in_table, TEditorTableState *in_state,
	slim_int in_col_l, slim_int in_col_r, slim_int in_width)
{
	slim_int i_col, maxw;
	TEditorTColInfo *col_info;

	maxw = 0;
 	col_info = in_state->fColArray;
	for (i_col = in_col_l; i_col < in_col_r; i_col++, col_info++) {
 		maxw += col_info->fMaxWidth;
	}
	return TPageEditor_CheckTColWidthX(self, in_state, in_col_l, in_col_r, in_width, maxw);
}

static void
TPageEditor_DetermineTColWidth(TPageEditor *self, TEditorTableState *in_state,
	slim_int in_col_l, slim_int in_col_r, slim_int in_width,
	slim_int in_fitw, slim_int in_minw, slim_int in_mdlw, slim_int in_maxw)
{
	slim_int use_width, w, ww, www, i_col;
	TEditorTColInfo *col_info;

	SLIM_ASSERT(in_minw <= in_mdlw && in_mdlw <= in_maxw);

	if (in_width >= in_maxw) {
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMaxWidth);
	} else if (in_width >= in_mdlw) {
		w = in_width - in_mdlw;
		ww = w;
		col_info = in_state->fColArray + in_col_l;
		for (i_col = in_col_l; i_col < in_col_r - 1; i_col++, col_info++){
			www = ww * (col_info->fMaxWidth - col_info->fMdlWidth) / (in_maxw - in_mdlw);
			col_info->fMdlWidth += www;
			w -= www;
		}
		col_info->fMdlWidth += w;
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMdlWidth);
	} else if (in_width >= in_minw) {
		w = in_width - in_minw;
		ww = w;
		col_info = in_state->fColArray + in_col_l;
		for (i_col = in_col_l; i_col < in_col_r - 1; i_col++, col_info++){
			www = ww * (col_info->fMdlWidth - col_info->fMinWidth) / (in_mdlw - in_minw);
			col_info->fMinWidth += www;
			w -= www;
		}
		col_info->fMinWidth += w;
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMinWidth);
	} else if (in_width >= in_fitw) {
		w = in_width - in_fitw;
		ww = w;
		col_info = in_state->fColArray + in_col_l;
		for (i_col = in_col_l; i_col < in_col_r - 1; i_col++, col_info++){
			www = ww * (col_info->fMinWidth - col_info->fFitWidth) / (in_minw - in_fitw);
			col_info->fFitWidth += www;
			w -= www;
		}
		col_info->fFitWidth += w;
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fFitWidth);
	} else if (in_width >= 0) {
		w = in_width;
 		ww = w;
		col_info = in_state->fColArray + in_col_l;
 		for (i_col = in_col_l; i_col < in_col_r - 1; i_col++, col_info++){
 			www = ww * col_info->fFitWidth / in_fitw;
 			col_info->fFitWidth = www;
 			w -= www;
 		}
 		col_info->fFitWidth = w;
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fFitWidth);
	} else {
		col_info = in_state->fColArray + in_col_l;
 		for (i_col = in_col_l; i_col < in_col_r; i_col++, col_info++){
 			col_info->fMinWidth = 0;
 		}
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMinWidth);
	}
	if (use_width != SLIM_OFFSETOF(TEditorTColInfo, fMinWidth)) {
		col_info = in_state->fColArray + in_col_l;
		for (i_col = in_col_l; i_col < in_col_r; i_col++, col_info++)
			col_info->fMinWidth = TEditorTColInfo_Width(col_info, use_width);
	}
}

static slim_bool
TPageEditor_SplitTCol(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table,
					  slim_int in_width)
{
	TEditorTableInfo *table_info;
	TEditorTableState state;
	TEditorTColInfo *col_info;
	slim_int i_col, j_col, fitw, minw, mdlw, maxw, maxw_rest, tmpw, tmpw_rest, limit, spacings, w, dh;
	slim_int split, split_rows, total_tmpw;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	spacings = SLIM_TABLE_MIN_PIECE_WIDTH;
#endif

	SLIM_INT_UNINITIALIZE(spacings);

	if (in_width > SLIM_TABLE_MIN_PIECE_WIDTH * 2)
		limit = SLIM_TABLE_MIN_PIECE_WIDTH;
	else if (in_width > 0)
		limit = in_width / 2;
	else
		limit = 0;

	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);
 	tmpw_rest = 0;
 	col_info = state.fColArray;
	if (in_table->fStyle.fTableLayout == SLIM_STYLE_ENUM_FIXED) {
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++) {
			col_info->fTmpWidth = col_info->fMaxWidth;
 			tmpw_rest += col_info->fTmpWidth;
		}
	} else {
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++) {
			w = SLIM_MIN(col_info->fActMaxWidth, col_info->fMaxWidth);
			if (w > in_width)
				w = in_width;
			if (w < col_info->fMinWidth)
				w = col_info->fMinWidth;
			col_info->fTmpWidth = w;
 			tmpw_rest += col_info->fTmpWidth;
			col_info->fMdlWidth = w;
		}
	}

	tmpw = 0;
	split_rows = 1;
	col_info = state.fColArray;
	for (j_col = i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		if (j_col < i_col) {
			spacings = (i_col - j_col) + 1;
 			if (tmpw > limit && tmpw_rest > limit &&
 				!TPageEditor_CheckTColWidthX(self, &state, j_col, i_col + 1, in_width - in_table->fStyle.fHSpacing * (spacings + 1),
				tmpw + col_info->fTmpWidth)) {
				j_col = i_col;
				tmpw = 0;
				split_rows++;
			}
		}
		tmpw += col_info->fTmpWidth;
 		tmpw_rest -= col_info->fTmpWidth;
	}
	if (split_rows >= 2) {
		total_tmpw = 0;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++) {
 			total_tmpw += col_info->fTmpWidth;
		}

		split = 1;
		w = total_tmpw * split / split_rows;
		tmpw = 0;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++) {
			if (w < tmpw + col_info->fTmpWidth / 2) {
				col_info->fColFlag |= SLIM_EDITOR_TCOL_WRAP;
				w = total_tmpw * ++split / split_rows;
			}
			tmpw += col_info->fTmpWidth;
		}
	}

 	maxw_rest = 0;
 	col_info = state.fColArray;
 	for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++)
 		maxw_rest += col_info->fMaxWidth;
	fitw = minw = mdlw = maxw = 0;
	split_rows = 1;
	col_info = state.fColArray;
	for (j_col = i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		if (j_col < i_col) {
			spacings = (i_col - j_col) + 1;
			if (col_info->fColFlag & SLIM_EDITOR_TCOL_WRAP) {
				if (in_table->fStyle.fHSpacing > 0) {
					w = in_width - (in_table->fStyle.fHSpacing * spacings + maxw);
					if (w < 0) {
						dh = SLIM_HOWMANY(-w, spacings);
						in_table->fStyle.fHSpacing -= dh;
						if (in_table->fStyle.fHSpacing < 0)
							in_table->fStyle.fHSpacing = 0;
					}
				}
				TPageEditor_DetermineTColWidth(self, &state, j_col, i_col, in_width - in_table->fStyle.fHSpacing * spacings, fitw, minw, mdlw, maxw);
				j_col = i_col;
				fitw = minw = mdlw = maxw = 0;
				split_rows++;
			}
		}
		fitw += col_info->fFitWidth;
		minw += col_info->fMinWidth;
		mdlw += col_info->fMdlWidth;
		maxw += col_info->fMaxWidth;
 		maxw_rest -= col_info->fMaxWidth;
	}
	if (j_col < i_col) {
		if (in_table->fStyle.fHSpacing > 0) {
			spacings = (i_col - j_col) + 1;
			w = in_width - (in_table->fStyle.fHSpacing * spacings + maxw);
			if (w < 0) {
				dh = SLIM_HOWMANY(-w, spacings);
				in_table->fStyle.fHSpacing -= dh;
				if (in_table->fStyle.fHSpacing < 0)
					in_table->fStyle.fHSpacing = 0;
			}
		}
		TPageEditor_DetermineTColWidth(self, &state, j_col, i_col, in_width - in_table->fStyle.fHSpacing * spacings, fitw, minw, mdlw, maxw);
	}
	TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
	if (split_rows >= 2)
		in_table->fTableFlag |= SLIM_EDITOR_TABLE_SPLIT;
	return slim_true;
}

static slim_int
TPageEditor_EstimateWidthPercentBase(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table, slim_int in_width, slim_int in_percent_base)
{
	TEditorTableInfo* table_info;
	TEditorTableState state;
	TEditorTColInfo *col_info;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	slim_pix element_pix, block_pix;
	TEditorItem_Block *block;
	TEditorItem_Element *element;
	slim_int style_width, unit, bp, tmpw, tmpw_rest, limit, i_col, j_col, split_rows, spacings, w;

	SLIM_INT_UNINITIALIZE(unit);

	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);

	block_pix = TPageEditor_ParentItem(self, in_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	if (block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) {
		style_width = -1;
	} else {
		element_pix = block->fElement;
		style_class = TPageEditor_ElementStyleClass(self);
		element = TPageEditor_LocateItem(self, element_pix);
		cur_style = &element->fCurrentStyle;
		TElementStyleReader_Locate(&reader, cur_style, style_class);
		style_width = TElementStyleReader_Width(&reader, &unit);
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(self, element_pix);
	}
	TPageEditor_UnlocateItem(self, block_pix);
	if (style_width != -1 && unit == SLIM_STYLE_UNIT_PX) {
		/* use style-width for % */
		if (style_width < table_info->fMinWidth)
			style_width = table_info->fMinWidth;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
		bp = in_table->fStyle.fHSpacing * (table_info->fCols - table_info->fAnonymousCols + 1)			
#else
		bp = in_table->fStyle.fHSpacing * (table_info->fCols + 1)
#endif
			+ table_info->fBoundWidthEx[SLIM_STYLE_LEFT]
			+ table_info->fBoundWidthEx[SLIM_STYLE_RIGHT];
		TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
		return style_width - bp;
	} else {
		if (in_width > SLIM_TABLE_MIN_PIECE_WIDTH * 2)
			limit = SLIM_TABLE_MIN_PIECE_WIDTH;
		else if (in_width > 0)
			limit = in_width / 2;
		else
			limit = 0;

 		tmpw_rest = 0;
 		col_info = state.fColArray;
		if (in_table->fStyle.fTableLayout == SLIM_STYLE_ENUM_FIXED) {
			for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++) {
				col_info->fTmpWidth = col_info->fMaxWidth;
 				tmpw_rest += col_info->fTmpWidth;
			}
		} else {
			for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++) {
				w = SLIM_MIN(col_info->fActMaxWidth, col_info->fMaxWidth);
				if (w < col_info->fMinWidth)
					w = col_info->fMinWidth;
				col_info->fTmpWidth = w;
 				tmpw_rest += col_info->fTmpWidth;
			}
		}
		
		split_rows = 1;
		tmpw = 0;
		col_info = state.fColArray;
		for (j_col = i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
			if (j_col < i_col) {
				spacings = (i_col - j_col) + 1;
 				if (tmpw > limit && tmpw_rest > limit &&
 					!TPageEditor_CheckTColWidthX(self, &state, j_col, i_col + 1, in_width - in_table->fStyle.fHSpacing * (spacings + 1),
					tmpw + col_info->fTmpWidth)) {
					j_col = i_col;
					tmpw = 0;
					split_rows++;
				}
			}
			tmpw += col_info->fTmpWidth;
 			tmpw_rest -= col_info->fTmpWidth;
		}
		TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
		return in_percent_base * split_rows;
	}
}

static void
TPageEditor_AlignWrappedTCells(TPageEditor *self, TEditorItem_Table *in_table, TEditorTableState *in_state, slim_int in_i_row,
   slim_int in_j_col, slim_int in_i_col, slim_int in_left, slim_int in_right, slim_bool in_unexpected, slim_int in_use_width, slim_int in_dx, slim_int in_direction)
{
	TEditorTableInfo *table_info = in_state->fTableInfo;
	TEditorTCellInfo *cell_info;
	TEditorTColInfo *col_info;
	TEditorItem_TCell *tcell;
	slim_int left, right, i_col, dx, text_align;
	slim_pix block_pix;
	TEditorStyle_BlockEx *style_ex;

	if (in_unexpected || (in_table->fStyle.fBorderCollapse == SLIM_STYLE_ENUM_COLLAPSE && in_j_col > 0)) {
		left = SLIM_INT_MAX;
		right = SLIM_INT_MIN;
		cell_info = in_state->fCellArray + in_state->fTableInfo->fCols * in_i_row + in_j_col;
		for(i_col = in_j_col; i_col < in_i_col; i_col++, cell_info++) {
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED){
				tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
				if (left > tcell->fRect.fX)
					left = tcell->fRect.fX;
				if (right < tcell->fRect.fX + tcell->fRect.fWidth)
					right = tcell->fRect.fX + tcell->fRect.fWidth;
				TPageEditor_UnlocateItem(self, cell_info->fCellBox);
			}
		}
		if (left == SLIM_INT_MAX || right == SLIM_INT_MIN)
			return;
	} else {
		left = table_info->fRectWidthEx[SLIM_STYLE_LEFT] + in_table->fStyle.fHSpacing + in_dx;
		col_info = in_state->fColArray;
		for(i_col = 0; i_col < in_j_col; i_col++, col_info++) {
			left += TEditorTColInfo_Width(col_info, in_use_width) + in_table->fStyle.fHSpacing;
		}
		right = left;
		for(; i_col < in_i_col; i_col++, col_info++) {
			right += TEditorTColInfo_Width(col_info, in_use_width) + in_table->fStyle.fHSpacing;
		}
#ifdef SLIM_CONFIG_USE_RTL
		if (in_direction == SLIM_STYLE_ENUM_RTL) {
			slim_int left2, right2;
			left2 = in_left + (in_right - right);
			right2 = in_left + (in_right - left);
			left = left2;
			right = right2;
		}
#endif
	}
	if (right - left > (in_right - in_left))
		return;

	if (in_table->fTableFlag & SLIM_EDITOR_TABLE_TABLEIMAGE) {
		text_align = SLIM_STYLE_ENUM_CENTER;
	} else {
		text_align = SLIM_STYLE_ENUM_CENTER;
		cell_info = in_state->fCellArray + in_state->fTableInfo->fCols * in_i_row + in_j_col;
		for(i_col = in_j_col; i_col < in_i_col; i_col++, cell_info++) {
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED){
				tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
				if (!(tcell->fCellFlag & SLIM_TCELL_FLAG_CONTAIN_TEXT)) {
					TPageEditor_UnlocateItem(self, cell_info->fCellBox);
					continue;
				}
				TPageEditor_UnlocateItem(self, cell_info->fCellBox);

				block_pix = TPageEditor_FirstChild(self, cell_info->fCellBox);
				block_pix = TPageEditor_FirstChild(self, block_pix);
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
				style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
				text_align = style_ex->fTextAlign;
				TPageEditor_UnlocateBlockStyleEx(self, block_pix);
				break;
			}
		}
	}
	switch(text_align) {
	case SLIM_STYLE_ENUM_X_CENTER:
	case SLIM_STYLE_ENUM_CENTER:
		dx = ((in_right - in_left) - (right + left)) / 2;
		break;
	case SLIM_STYLE_ENUM_X_RIGHT:
	case SLIM_STYLE_ENUM_RIGHT:
		dx = ((in_right - in_left) - right);
		break;
	default:
		dx = in_left - left;
		break;
	}
	if (dx == 0)
		return;
	SLIM_ASSERT(right + dx <= in_right);
	cell_info = in_state->fCellArray + in_state->fTableInfo->fCols * in_i_row + in_j_col;
	for(i_col = in_j_col; i_col < in_i_col; i_col++, cell_info++) {
		if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED){
			tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
			tcell->fRect.fX += dx;
			TPageEditor_UnlocateItem(self, cell_info->fCellBox);
		}
	}
}

static slim_bool
TPageEditor_CheckTableImage(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table)
{
	TEditorTableInfo *table_info;
	TEditorTableState state;
	TEditorTColInfo *col_info;
	TEditorTCellInfo *cell_info;
	TEditorItem_TCell *tcell;
	slim_int i_col, i_row, text, img, cells, check_alt, img_rows, img_cells;

	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);
	if (table_info->fRows <= 1) {
		TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
		return slim_false; /* split */
	}
	cells = text = img = 0;
	img_rows = 0;
	cell_info = state.fCellArray;
	for (i_row = 0; i_row < table_info->fRows; i_row++){
		img_cells = 0;
		check_alt = 0;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++, col_info++){
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) {
				tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
				if (tcell->fCellFlag & SLIM_TCELL_FLAG_CONTAIN_TEXT) {
					text++;
					if ((check_alt & 1) == 1)
						check_alt++;
					cells++;
				} else if (tcell->fCellFlag & SLIM_TCELL_FLAG_CONTAIN_LARGEIMG) {
					img++;
					if ((check_alt & 1) == 0)
						check_alt++;
					cells++;
					img_cells++;
				} else if (tcell->fCellFlag & SLIM_TCELL_FLAG_CONTAIN_IMG) {
					/* skip small image */
				} else {
					cells++;
				}
				TPageEditor_UnlocateItem(self, cell_info->fCellBox);
			}
		}
		if (check_alt >= 3) {
			/* IMG -> TEXT -> IMG */
			TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
			return slim_false; /* split */
		}
		if (img_cells > 0)
			img_rows++;
	}
	TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
	if (img_rows <= 1)
		return slim_false; /* split */
	if (img * 6 < cells * 4) /* Ugh!: magic number */
		return slim_false; /* split */
	else {
		return slim_true; /* don't split */
	}
}

#ifdef SLIM_CONFIG_USE_RTL
static slim_int
TPageEditor_TableStyleDirection(TPageEditor *self, slim_pix in_pix)
{
	slim_int direction;
	slim_pix block_pix;
	TEditorItem_Block *block;
	TEditorStyle_InlineEx *style_ex;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	block_pix = TPageEditor_ParentItem(self, in_pix);
	SLIM_ASSERT(block_pix != slim_pix_nil);

	block = TPageEditor_LocateItem(self, block_pix);
	SLIM_ASSERT(block->fAnonInline != slim_pix_nil);
	style_ex = TPageEditor_LocateInlineStyleEx(self, block->fAnonInline);
	direction = style_ex->fDirection;
	TPageEditor_UnlocateInlineStyleEx(self, block->fAnonInline);
	TPageEditor_UnlocateItem(self, block_pix);

	return direction;
}
#endif

slim_bool
TPageEditor_DetermineCellsWidth(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table)
{
	TEditorTableInfo *table_info;
	TEditorTableState state;
	TEditorTCellInfo *cell_info;
	TEditorTColInfo *col_info;
	TEditorTCaptionInfo *cap_info;
	slim_int i_row, i_col, i_cap, x, w, i, left, right, dx, j_col, temp;
	slim_int maxw, minw, uppw, mdlw, use_width, ww, www, perw, per_zero, perw_remainder,
		width, col_width, bound_width, mltw, mltcols, width2, auto_cols, bp, fitw;
	slim_int y, bottom;
	slim_pix tcell_pix, fb_pix;
	TEditorItem_TCell *tcell;
	TEditorItem_FloatBase *fb;
	TEditorItem_TCaption *tcap;
	TEditorStyle_TCellEx *style_ex;
	slim_bool set_mdl, unexpected;
	slim_int org_width;
	slim_int direction;

	SLIM_INT_UNINITIALIZE(x);
	SLIM_INT_UNINITIALIZE(w);

	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);
	if (in_table->fStyle.fBorderCollapse != SLIM_STYLE_ENUM_COLLAPSE) {
		for(i = 0; i < SLIM_STYLE_EDGES; i++) {
			table_info->fBoundWidthEx[i] = in_table->fStyle.fBorderWidth[i] + in_table->fStyle.fPadding[i];
			table_info->fRectWidthEx[i] = table_info->fBoundWidthEx[i];
		}
		bp = in_table->fStyle.fPadding[SLIM_STYLE_LEFT] + in_table->fStyle.fPadding[SLIM_STYLE_RIGHT];
		/* Ugh!: */
		table_info->fMinWidth += bp;
		table_info->fMaxWidth += bp;
	}

	bound_width = in_table->fStyle.fWidth;
	if (in_table->fStyle.fWidthIsAuto) {
		/* If width is auto, in_table->fStyle.fWidth is parent box's width */
		if (bound_width == -1 || bound_width > table_info->fMaxWidth)
			bound_width = table_info->fMaxWidth;
	}
	if (bound_width < table_info->fMinWidth)
		bound_width = table_info->fMinWidth;
	org_width = bound_width;
	bound_width = TPageEditor_AdjustTableWidth(self, in_pix, in_table, table_info, bound_width);

	in_table->fTableFlag &= ~SLIM_EDITOR_TABLE_TABLEIMAGE;
	if (TBrowserPane_IsFitIntoPane(self->fPane) || TPageEditor_TableLayout(self) == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE) {
		if (TPageEditor_CheckTableImage(self, in_pix, in_table)) {
			in_table->fTableFlag |= SLIM_EDITOR_TABLE_TABLEIMAGE;
			if (bound_width * 100 < org_width * self->fClass->fMinTableScaleThreshold)
				in_table->fTableFlag |= SLIM_EDITOR_TABLE_CLUMPSPLIT;
		}
	}

	if (table_info->fCols == 0)
		goto escape;

	/* calc % */
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	bp = in_table->fStyle.fHSpacing * (table_info->fCols - table_info->fAnonymousCols + 1)
#else
	bp = in_table->fStyle.fHSpacing * (table_info->fCols + 1)
#endif
		+ table_info->fBoundWidthEx[SLIM_STYLE_LEFT]
		+ table_info->fBoundWidthEx[SLIM_STYLE_RIGHT];
	set_mdl = slim_false;
	maxw = 0;
	perw = 0;
	per_zero = 0;
	auto_cols = 0;

	col_info = state.fColArray;
	for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		col_info->fCalcPerWidth = col_info->fPerWidth;
		perw += col_info->fCalcPerWidth;
		if (perw > 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1)) {
			col_info->fCalcPerWidth -= perw - 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1);
			perw = 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1);
		}
		if (col_info->fCalcPerWidth == 0) {
			/* px or auto */
			maxw += col_info->fMaxWidth;
			per_zero++;
			if (col_info->fUpperWidth > 0) {
				/* auto */
				auto_cols++;
			}
		}
	}
	perw_remainder = 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1) - perw;

	if (perw > 0) {
		if (auto_cols > 0) {
			perw = 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1);
		} else if (perw_remainder > 0 && per_zero > 0) {
			col_info = state.fColArray;
			w = 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1) - perw;
			if (maxw == 0) {
				ww = w / per_zero;
				for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
					if (col_info->fCalcPerWidth == 0) {
						col_info->fCalcPerWidth += ww;
						w -= ww;
					}
				}
				col_info->fCalcPerWidth += w;
			} else {
				ww = w;
				for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
					if (col_info->fCalcPerWidth == 0) {
						www = ww * col_info->fMaxWidth / maxw;
						col_info->fCalcPerWidth += www;
						w -= www;
					}
				}
				col_info->fCalcPerWidth += w;
			}
			perw = 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1);
		}

		width = bound_width - bp;
		if (in_table->fStyle.fWidthIsAuto) {
			col_info = state.fColArray;
			for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
				if (col_info->fCalcPerWidth > 0) {
					temp = slim_www_adjust_coord2(col_info->fMaxWidth,
						100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1), col_info->fCalcPerWidth);
					if (width < temp)
						width = temp;
				}
			}
			if (per_zero > 0) {
				if (perw_remainder > 0) {
					temp = slim_www_adjust_coord2(maxw,
						100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1), perw_remainder);
					if (width < temp)
						width = temp;
				} else {
					width = in_table->fStyle.fWidth;
				}
			}
			width += bp;
			if (width > table_info->fMaxWidth) {
				bound_width = in_table->fStyle.fWidth;
				/* If width is auto, in_table->fStyle.fWidth is parent box's width */
				if (bound_width == -1 || bound_width > width)
					bound_width = width;
				if (bound_width < table_info->fMinWidth)
					bound_width = table_info->fMinWidth;
				bound_width = TPageEditor_AdjustTableWidth(self, in_pix, in_table, table_info, bound_width);
				width = bound_width - bp;
			}
		}

		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
			if (col_info->fUpperWidth == 0) {
				if (col_info->fPerWidth > 0)
					col_info->fMaxWidth = col_info->fMinWidth;
				col_width = width * col_info->fCalcPerWidth / perw;
				if (col_info->fMaxWidth < col_width)
					col_info->fMaxWidth = col_width;
				col_info->fMdlWidth = col_info->fMaxWidth;
			} else {
				col_info->fMdlWidth = col_info->fMinWidth;
			}
		}
		set_mdl = slim_true;
		if (TPageEditor_TableLayout(self) == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE &&
			((in_table->fTableFlag & (SLIM_EDITOR_TABLE_TABLEIMAGE|SLIM_EDITOR_TABLE_CLUMPSPLIT)) != SLIM_EDITOR_TABLE_TABLEIMAGE)) {
			width = TPageEditor_EstimateWidthPercentBase(self, in_pix, in_table,
				bound_width - (table_info->fBoundWidthEx[SLIM_STYLE_LEFT] + table_info->fBoundWidthEx[SLIM_STYLE_RIGHT]), width);
			col_info = state.fColArray;
			for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
				if (col_info->fUpperWidth == 0) {
					col_width = width * col_info->fCalcPerWidth / perw;
					if (col_info->fMaxWidth < col_width)
						col_info->fMaxWidth = col_width;
					col_info->fMdlWidth = col_info->fMaxWidth;
				}
			}
		}
	}

	/* calc * */
	mltw = 0;
	mltcols = 0;

	col_info = state.fColArray;
	for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		if (col_info->fMultiWidth >= 0 && col_info->fUpperWidth > 0) {
			mltw += col_info->fMultiWidth;
			mltcols++;
		}
	}

	if (mltcols > 0) {

		width = width2 = 0;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
			if (col_info->fMultiWidth > 0 && col_info->fUpperWidth > 0) {
				if (width < col_info->fMaxWidth / col_info->fMultiWidth)
					width = col_info->fMaxWidth / col_info->fMultiWidth;
				if (width2 < col_info->fMinWidth / col_info->fMultiWidth)
					width2 = col_info->fMinWidth / col_info->fMultiWidth;
			}
		}

		width++; /* omajinai */

		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
			if (col_info->fMultiWidth >= 0 && col_info->fUpperWidth > 0) {
				if (col_info->fMultiWidth == 0) {
					col_info->fMaxWidth = col_info->fMinWidth;
					col_info->fMdlWidth = col_info->fMinWidth;
				}else{
					if (col_info->fMaxWidth < width * col_info->fMultiWidth)
						col_info->fMaxWidth = width * col_info->fMultiWidth;
					col_info->fMdlWidth = col_info->fMinWidth;
					if (col_info->fMdlWidth < width2 * col_info->fMultiWidth)
						col_info->fMdlWidth = width2 * col_info->fMultiWidth;
				}
				col_info->fUpperWidth = 0;
			} else if (col_info->fUpperWidth == 0)
				col_info->fMdlWidth = col_info->fMaxWidth;
			else
				col_info->fMdlWidth = col_info->fMinWidth;
		}
		set_mdl = slim_true;
	}

	fitw = 0;
	minw = 0;
	maxw = minw;
	mdlw = minw;
	uppw = 0; auto_cols = 0;
	col_info = state.fColArray;
	for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
		fitw += col_info->fFitWidth;
		minw += col_info->fMinWidth;
		maxw += col_info->fMaxWidth;
		if (col_info->fUpperWidth > 0) {
			uppw += col_info->fMaxWidth;
			auto_cols++;
		}
		if (!set_mdl) {
			if (col_info->fUpperWidth == 0)
				col_info->fMdlWidth = col_info->fMaxWidth;
			else
				col_info->fMdlWidth = col_info->fMinWidth;
		}
		mdlw += col_info->fMdlWidth;
		SLIM_ASSERT(col_info->fMinWidth <= col_info->fMdlWidth);
		SLIM_ASSERT(col_info->fMdlWidth <= col_info->fMaxWidth);
	}

	SLIM_ASSERT(minw <= mdlw && mdlw <= maxw);

	if (mltcols > 0) {
		bound_width = in_table->fStyle.fWidth;
		if (bound_width == -1 || in_table->fStyle.fWidthIsAuto) {
			if (bound_width > maxw + bp)
				bound_width = maxw + bp;
		}
		if (bound_width < table_info->fMinWidth)
			bound_width = table_info->fMinWidth;
		bound_width = TPageEditor_AdjustTableWidth(self, in_pix, in_table, table_info, bound_width);
	}
	if ((auto_cols > 0 && in_table->fStyle.fTableLayout == SLIM_STYLE_ENUM_FIXED)) {
		TElementStyle *cur_style;
		TElementStyleClass *style_class;
		TElementStyleReader reader;
		slim_pix block_pix, element_pix;
		TEditorItem_Block *block;
		TEditorItem_Element *element;
		slim_int style_width, unit;

		SLIM_INT_UNINITIALIZE(unit);

		block_pix = TPageEditor_ParentItem(self, in_pix);
		block = TPageEditor_LocateItem(self, block_pix);
		if (block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) {
			style_width = -1;
		} else {
			element_pix = block->fElement;
			style_class = TPageEditor_ElementStyleClass(self);
			element = TPageEditor_LocateItem(self, element_pix);
			cur_style = &element->fCurrentStyle;
			TElementStyleReader_Locate(&reader, cur_style, style_class);
			style_width = TElementStyleReader_Width(&reader, &unit);
			TElementStyleReader_Unlocate(&reader);
			TPageEditor_UnlocateItem(self, element_pix);
		}
		TPageEditor_UnlocateItem(self, block_pix);

		if (style_width == -1 || unit != SLIM_STYLE_UNIT_PX) {
			style_width = bound_width;
		}
		if (style_width > maxw + bp) {
			/* equally divide the remaining horizontal table space */
			col_info = state.fColArray;
			w = style_width - maxw - bp;
			ww = w / auto_cols;
			for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
				if (col_info->fUpperWidth > 0) {
					col_info->fMaxWidth += ww;
					w -= ww;
				}
				col_info->fUpperWidth = 0;
			}
			col_info->fMaxWidth += w;
			auto_cols = 0;
			maxw = style_width - bp;
		}
	}

	if (TPageEditor_TableLayout(self) == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE &&
		((in_table->fTableFlag & (SLIM_EDITOR_TABLE_TABLEIMAGE|SLIM_EDITOR_TABLE_CLUMPSPLIT)) != SLIM_EDITOR_TABLE_TABLEIMAGE) &&
		!TPageEditor_CheckTColWidth(self, in_table, &state, 0, table_info->fCols, bound_width - bp) &&
		TPageEditor_SplitTCol(self, in_pix, in_table, bound_width - (table_info->fBoundWidthEx[SLIM_STYLE_LEFT] +
							  table_info->fBoundWidthEx[SLIM_STYLE_RIGHT]))) {
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMinWidth);
	} else if (bound_width > maxw + bp) {
		col_info = state.fColArray;
		w = bound_width - maxw - bp;
		if (auto_cols > 0 && uppw > 0) {
			ww = w;
			for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
				if (col_info->fUpperWidth > 0) {
					www = ww * col_info->fMaxWidth / uppw;
					col_info->fMaxWidth += www;
					w -= www;
				}
			}
			col_info->fMaxWidth += w;
		}else if (maxw > mdlw) {
			ww = w;
			col_info = state.fColArray;
			for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
				www = ww * (col_info->fMaxWidth - col_info->fMdlWidth) / (maxw - mdlw);
				col_info->fMaxWidth += www;
				w -= www;
			}
			col_info->fMaxWidth += w;
		}else if (maxw > 0) {
			ww = w;
			col_info = state.fColArray;
			for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
				www = ww * (col_info->fMaxWidth) / (maxw);
				col_info->fMaxWidth += www;
				w -= www;
			}
			col_info->fMaxWidth += w;
		}else{
			ww = w / table_info->fCols;
			for(i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++) {
				col_info->fMaxWidth += ww;
				w -= ww;
			}
			col_info->fMaxWidth += w;
		}
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMaxWidth);
	} else if (bound_width > mdlw + bp) {
		w = bound_width - mdlw - bp;
		ww = w;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
			www = ww * (col_info->fMaxWidth - col_info->fMdlWidth) / (maxw - mdlw);
			col_info->fMdlWidth += www;
			w -= www;
		}
		col_info->fMdlWidth += w;
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMdlWidth);
	} else if (bound_width > minw + bp) {
		w = bound_width - minw - bp;
		ww = w;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
			www = ww * (col_info->fMdlWidth - col_info->fMinWidth) / (mdlw - minw);
			col_info->fMinWidth += www;
			w -= www;
		}
		col_info->fMinWidth += w;
		use_width = SLIM_OFFSETOF(TEditorTColInfo, fMinWidth);
	} else {
		if (TBrowserPane_IsFitIntoPane(self->fPane)){
			w = bound_width - (bp + minw);
			if (w < 0) {
				slim_int dh;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
				dh = SLIM_HOWMANY(-w, table_info->fCols - table_info->fAnonymousCols + 1); 
#else
				dh = SLIM_HOWMANY(-w, table_info->fCols + 1);
#endif
				in_table->fStyle.fHSpacing -= dh;
				if (in_table->fStyle.fHSpacing < 0)
					in_table->fStyle.fHSpacing = 0;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
				bp = in_table->fStyle.fHSpacing * (table_info->fCols - table_info->fAnonymousCols  + 1)
#else
				bp = in_table->fStyle.fHSpacing * (table_info->fCols + 1)
#endif
					+ table_info->fBoundWidthEx[SLIM_STYLE_LEFT]
					+ table_info->fBoundWidthEx[SLIM_STYLE_RIGHT];
			}
			w = bound_width - bp;
			col_info = state.fColArray;
			if (w < 0) {
				for (i_col = 0; i_col < table_info->fCols; i_col++, col_info++){
					col_info->fFitWidth = 0;
				}
				use_width = SLIM_OFFSETOF(TEditorTColInfo, fFitWidth);
			} else if (w < fitw) {
				ww = w;
				for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
					www = ww * col_info->fFitWidth / fitw;
					col_info->fFitWidth = www;
					w -= www;
				}
				col_info->fFitWidth = w;
				use_width = SLIM_OFFSETOF(TEditorTColInfo, fFitWidth);
			} else if (w < minw) {
				w = w - fitw;
				ww = w;
				col_info = state.fColArray;
				for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
					www = ww * (col_info->fMinWidth - col_info->fFitWidth) / (minw - fitw);
					col_info->fFitWidth += www;
					w -= www;
				}
				col_info->fFitWidth += w;
				use_width = SLIM_OFFSETOF(TEditorTColInfo, fFitWidth);
			} else {
				use_width = SLIM_OFFSETOF(TEditorTColInfo, fMinWidth);
			}
		} else {
			use_width = SLIM_OFFSETOF(TEditorTColInfo, fMinWidth);
		}
	}
#if 0
	col_info = state.fColArray;
	SLIM_DPW(("determine width %x (", in_pix));
	for (i_col = 0; i_col < table_info->fCols - 1; i_col++, col_info++){
		SLIM_DPW(("%d, ", TEditorTColInfo_Width(col_info, use_width)));
	}
	SLIM_DP(("%d)", TEditorTColInfo_Width(col_info, use_width)));
#endif

#ifdef SLIM_CONFIG_USE_RTL
	direction = TPageEditor_TableStyleDirection(self, in_pix);
#else
	direction = SLIM_STYLE_ENUM_LTR;
#endif

	cell_info = state.fCellArray;
	left = table_info->fRectWidthEx[SLIM_STYLE_LEFT] + in_table->fStyle.fHSpacing;
	right = bound_width - (table_info->fRectWidthEx[SLIM_STYLE_RIGHT] + in_table->fStyle.fHSpacing);
	y = table_info->fRectWidthEx[SLIM_STYLE_TOP] + in_table->fStyle.fVSpacing;
	bottom = y;
	for (i_row = 0; i_row < table_info->fRows; i_row++){
		unexpected = slim_false;
		x = left;
		dx = 0;
		j_col = 0;
		col_info = state.fColArray;
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++, col_info++){
			if (!(cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED)){
				if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
					if ((col_info->fColFlag & SLIM_EDITOR_TCOL_WRAP) || right - left <= 0) {
						if (j_col < i_col)
							TPageEditor_AlignWrappedTCells(self, in_table, &state, i_row, j_col, i_col, left, right, unexpected, use_width, dx, direction);
						j_col = i_col;
						dx = left - x;
						cell_info->fCellFlag |= SLIM_EDITOR_TCELL_WRAP;
					}
				}
			}else{
				w = in_table->fStyle.fHSpacing * (cell_info->fColSpan - 1);
				for (i = 0; i < cell_info->fColSpan; i++) {
					w += TEditorTColInfo_Width(&col_info[i], use_width);
					if (i > 0 && col_info[i].fColFlag & SLIM_EDITOR_TCOL_WRAP)
						unexpected = slim_true;
				}
				if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
					if ((col_info->fColFlag & SLIM_EDITOR_TCOL_WRAP) || (unexpected && (x + dx + w > right)) || right - left <= 0) {
						if (j_col < i_col)
							TPageEditor_AlignWrappedTCells(self, in_table, &state, i_row, j_col, i_col, left, right, unexpected, use_width, dx, direction);
						j_col = i_col;
						dx = left - x;
						cell_info->fCellFlag |= SLIM_EDITOR_TCELL_WRAP;
					}
				}
				tcell_pix = cell_info->fCellBox;
				fb_pix = TPageEditor_FirstChild(self, tcell_pix);
				tcell = TPageEditor_LocateItem(self, tcell_pix);
				tcell->fRect.fX = dx + x - cell_info->fBorderWidthEx[SLIM_STYLE_LEFT];
				tcell->fRect.fWidth = w + cell_info->fBorderWidthEx[SLIM_STYLE_LEFT]
					+ cell_info->fBorderWidthEx[SLIM_STYLE_RIGHT];
				/* provisional y coordinates */
				if (tcell->fCellFlag & SLIM_TCELL_FLAG_FORMATTED) {
					y = tcell->fRect.fY + cell_info->fBorderWidthEx[SLIM_STYLE_TOP];
					if (cell_info->fRowSpan  == 1) {
						bottom = tcell->fRect.fY + tcell->fRect.fHeight - cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM];
					} else {
						if (bottom < y)
							bottom = y;
					}
				} else {
					tcell->fRect.fY = y - cell_info->fBorderWidthEx[SLIM_STYLE_TOP];
				}
				fb = TPageEditor_LocateItem(self, fb_pix);
				fb->fX = 0;
				if (tcell->fStyleEx) {
					style_ex = TPageEditor_LocateTCellStyleEx(self, tcell_pix);
					fb->fX = style_ex->fBorderWidth[SLIM_STYLE_LEFT]
						+ style_ex->fPadding[SLIM_STYLE_LEFT];
					TPageEditor_UnlocateTCellStyleEx(self, tcell_pix);
				}
				if (tcell->fEdgeFlag[SLIM_STYLE_RIGHT] & SLIM_TCELLEDGE_FLAG_CLING)
					tcell->fRect.fWidth += in_table->fStyle.fHSpacing;
				if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
					if (tcell->fRect.fWidth > right - left)
						tcell->fRect.fWidth = right - left;
					if (tcell->fRect.fWidth < cell_info->fFitWidthBP)
						tcell->fRect.fWidth = cell_info->fFitWidthBP;
				}
#ifdef SLIM_CONFIG_USE_RTL
				if (direction == SLIM_STYLE_ENUM_RTL)
					tcell->fRect.fX = left + (right - (tcell->fRect.fX + tcell->fRect.fWidth));
#endif
				TPageEditor_UnlocateItem(self, fb_pix);
				TPageEditor_UnlocateItem(self, tcell_pix);
			}
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
			if (tcell->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
				x += TEditorTColInfo_Width(col_info, use_width);
			else
#endif
			x += TEditorTColInfo_Width(col_info, use_width) + in_table->fStyle.fHSpacing;
		}
		if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
			if (j_col > 0 && j_col < i_col)
				TPageEditor_AlignWrappedTCells(self, in_table, &state, i_row, j_col, i_col, left, right, unexpected, use_width, dx, direction);
			if (unexpected)
				state.fRowArray[i_row].fRowFlag |= SLIM_EDITOR_TROW_UNEXPECTED_SPLIT;
		}
		y = bottom + in_table->fStyle.fVSpacing;
		bottom = y;
	}
	w = x + table_info->fRectWidthEx[SLIM_STYLE_RIGHT];
escape:
	if (table_info->fCols == 0 || (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT)) {
		w = bound_width - (table_info->fBoundWidthEx[SLIM_STYLE_LEFT] - table_info->fRectWidthEx[SLIM_STYLE_LEFT] + 
			table_info->fBoundWidthEx[SLIM_STYLE_RIGHT] - table_info->fRectWidthEx[SLIM_STYLE_RIGHT]);
	}

	cap_info = state.fCaptionArray;
	for(i_cap = 0; i_cap < table_info->fCaps; i_cap++, cap_info++) {
		fb_pix = TPageEditor_FirstChild(self, cap_info->fCaptionPix);
		tcap = TPageEditor_LocateItem(self, cap_info->fCaptionPix);
		tcap->fRect.fX = tcap->fStyle.fMargin[SLIM_STYLE_LEFT];
		tcap->fRect.fWidth = w - (tcap->fStyle.fMargin[SLIM_STYLE_LEFT] + tcap->fStyle.fMargin[SLIM_STYLE_RIGHT]);
		fb = TPageEditor_LocateItem(self, fb_pix);
		fb->fX = tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT] + tcap->fStyle.fPadding[SLIM_STYLE_LEFT];
		TPageEditor_UnlocateItem(self, fb_pix);
		TPageEditor_UnlocateItem(self, cap_info->fCaptionPix);
	}

	in_table->fRect.fX = table_info->fBoundWidthEx[SLIM_STYLE_LEFT]
		- table_info->fRectWidthEx[SLIM_STYLE_LEFT];
	in_table->fRect.fWidth = w;

	w += in_table->fRect.fX + table_info->fBoundWidthEx[SLIM_STYLE_RIGHT]
		- table_info->fRectWidthEx[SLIM_STYLE_RIGHT];
	/* in_table->fBoundRectX = 0; */
	in_table->fBoundRectWidth = w;

	TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
	return slim_true;
}

static slim_int
TPageEditor_TCellFirstLineHeight(TPageEditor *self, slim_pix in_pix)
{
	TTreeTraverse trav;
	slim_pix pix, line_pix;
	slim_int dir;
	TEditorItem *item;
	TEditorItem_Line *line;
	slim_int h;

	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN){
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				line_pix = TPageEditor_FirstChild(self, item->uParagraph.fLineList);
				h = 0;
				if (line_pix) {
					line = TPageEditor_LocateItem(self, line_pix);
					h = line->fRect.fY + line->fRect.fHeight;
					TPageEditor_UnlocateItem(self, line_pix);
				}
				TPageEditor_UnlocateItem(self, pix);
				TPageEditor_TransCoordToFloatBase(self, pix, slim_nil, &h);
				return h;
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}
	return 0;
}

static void
TPageEditor_TableSplitCalcYPos(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table, TEditorTableState *in_state)
{
	slim_int y, clump_y, i_row, j_row, k_row, i_col, j_col, k_col, bottom, clump_bottom;
	TEditorTableInfo *table_info = in_state->fTableInfo;
	TEditorTRowInfo *row_info, *k_row_info;
	TEditorTCellInfo *cell_info, *k_cell_info;
	TEditorItem_TCell *tcell;
	
	y = table_info->fRectWidthEx[SLIM_STYLE_TOP] + in_table->fStyle.fVSpacing;
	row_info = in_state->fRowArray;
	for(i_row = 0; i_row < table_info->fRows;) {
		j_row = i_row;
		if (in_table->fTableFlag & SLIM_EDITOR_TABLE_CLUMPSPLIT) {
			while(i_row < table_info->fRows && !(row_info->fRowFlag & SLIM_EDITOR_TROW_UNEXPECTED_SPLIT)) {
				i_row++, row_info++;
			}
		}
		if (j_row == i_row) {
			i_row++, row_info++;
		}

		cell_info = in_state->fCellArray + table_info->fCols * j_row;
		for(i_col = 0; i_col < table_info->fCols;) {
			j_col = i_col;
			do {
				i_col++, cell_info++;
			} while(i_col < table_info->fCols && !(cell_info->fCellFlag & SLIM_EDITOR_TCELL_WRAP));

			clump_bottom = 0;
			clump_y = 0;
			k_row = j_row;
			k_row_info = in_state->fRowArray + k_row;
			for(; k_row < i_row; k_row++, k_row_info++) {
				k_col = j_col;
				k_cell_info = in_state->fCellArray + in_state->fTableInfo->fCols * k_row + k_col;
				for(; k_col < i_col; k_col++, k_cell_info++) {
					if (k_cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED){
						k_cell_info->fSplitY = clump_y + y;
						bottom = clump_y;
						tcell = TPageEditor_LocateItem(self, k_cell_info->fCellBox);
						bottom += tcell->fRect.fHeight;
						TPageEditor_UnlocateItem(self, k_cell_info->fCellBox);
						if (clump_bottom < bottom) {
							clump_bottom = bottom;
						}
					}
				}
				clump_y += k_row_info->fHeight + in_table->fStyle.fVSpacing;
			}
			if (!(in_table->fTableFlag & SLIM_EDITOR_TABLE_CLUMPSPLIT)) {
				SLIM_ASSERT(j_row + 1 == i_row);
				k_col = j_col;
				k_cell_info = in_state->fCellArray + in_state->fTableInfo->fCols * j_row + k_col;
				for(; k_col < i_col; k_col++, k_cell_info++) {
					if (k_cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED){
						tcell = TPageEditor_LocateItem(self, k_cell_info->fCellBox);
						if (tcell->fRect.fHeight < clump_bottom) {
							tcell->fRect.fHeight = clump_bottom;
						}
						TPageEditor_UnlocateItem(self, k_cell_info->fCellBox);
					}
				}
			}
			y += clump_bottom + in_table->fStyle.fVSpacing;
		}
	}
}

static slim_bool
TPageEditor_CheckStretchCellsHeight(TPageEditor *self, TEditorItem_Table *in_table, TEditorTableInfo *in_info,
									TEditorItem_TCell *in_tcell)
{
	slim_int policy;

	if (in_table->fTableFlag & SLIM_EDITOR_TABLE_TABLEIMAGE)
		return slim_false;
	policy = TBrowserPane_BlockHeightPolicy(self->fPane);
	switch (policy) {
	case SLIM_PREF_BLOCKHEIGHTPOLICY_FIT:
	case SLIM_PREF_BLOCKHEIGHTPOLICY_HYBRID:
		return slim_false;
	default:
		break;
	}
	if (in_tcell != slim_nil && (in_tcell->fCellFlag & SLIM_TCELL_FLAG_PSEUDO_FRAME) != SLIM_FLAG_NONE
		&& TBrowserPane_FrameHeightPolicy(self->fPane) == SLIM_PREF_FRAMEHEIGHTPOLICY_FIT)
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_DetermineCellsHeight(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table)
{
	TEditorTableInfo *table_info;
	TEditorTableState state;
	TEditorTCellInfo *cell_info;
	TEditorTRowInfo *row_info;
	TEditorTCaptionInfo *cap_info;
	slim_int i_row, i_col, i_cap, y, i, h_span, h, hh, hhh, top_y, bottom_y, h_auto, auto_rows;
	slim_int max_bottom, org_height, height, outline_ext;
	slim_int cells_min_left, cells_max_right, cells_min_top, cells_max_bottom, temp;
	slim_pix tcell_pix, fb_pix, block_pix;
	TEditorItem_TCaption *tcap;
	TEditorItem_TCell *tcell;
	TEditorItem_FloatBase *fb;
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	TEditorStyle_TCellEx *style_ex;
	TEditorStyle_TCellDisplayEx *disp_style_ex;

	cells_min_left = cells_max_right = cells_min_top = cells_max_bottom = 0;
	table_info = TPageEditor_LockTableInfo(self, in_table->fTableInfo, &state);
	if (table_info->fRows == 0) {
		if (!TPageEditor_HTMLQuirksMode(self) && in_table->fStyle.fHeight > 0 &&
			TPageEditor_CheckStretchCellsHeight(self, in_table, table_info, slim_nil)) {
			y = in_table->fStyle.fHeight;
		} else {
			y = 0;
		}
		goto escape;
	}
	cell_info = state.fCellArray;
	row_info = state.fRowArray;
	for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++){
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++){
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) {
				style_ex = TPageEditor_LocateTCellStyleEx(self, cell_info->fCellBox);
				if (style_ex->fVerticalAlign == SLIM_STYLE_ENUM_BASELINE) {
					cell_info->fFirstLineHeight = TPageEditor_TCellFirstLineHeight(self, cell_info->fCellBox)
						+ style_ex->fBorderWidth[SLIM_STYLE_TOP]
						+ style_ex->fPadding[SLIM_STYLE_TOP];
					if (row_info->fMaxFirstLineHeight < cell_info->fFirstLineHeight)
						row_info->fMaxFirstLineHeight = cell_info->fFirstLineHeight;
				}
				TPageEditor_UnlocateTCellStyleEx(self, cell_info->fCellBox);
			}
		}
	}
	cell_info = state.fCellArray;
	row_info = state.fRowArray;
	for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++){
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++){
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) {
				tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
				block_pix = TPageEditor_FirstChild(self, TPageEditor_FirstChild(self, cell_info->fCellBox));
				block = TPageEditor_LocateItem(self, block_pix);
				height = block->fRect.fY + block->fRect.fHeight;
				if (tcell->fStyleEx) {
					style_ex = TPageEditor_LocateTCellStyleEx(self, cell_info->fCellBox);
					height += style_ex->fBorderWidth[SLIM_STYLE_TOP] +
						style_ex->fPadding[SLIM_STYLE_TOP] +
						style_ex->fPadding[SLIM_STYLE_BOTTOM] +
						style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
					TPageEditor_UnlocateTCellStyleEx(self, cell_info->fCellBox);
				}
				TPageEditor_UnlocateItem(self, block_pix);

				tcell->fRect.fHeight = height;
				cell_info->fHeight = tcell->fRect.fHeight;
				if (tcell->fStyleEx) {
					style_ex = TPageEditor_LocateTCellStyleEx(self, cell_info->fCellBox);
					if (style_ex->fVerticalAlign == SLIM_STYLE_ENUM_BASELINE) {
						cell_info->fHeight += row_info->fMaxFirstLineHeight
							- cell_info->fFirstLineHeight;
					}
					TPageEditor_UnlocateTCellStyleEx(self, cell_info->fCellBox);
				}
				if (TPageEditor_CheckStretchCellsHeight(self, in_table, table_info, tcell)) {
					if (tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_HEIGHT_PX) {
						if (cell_info->fHeight < tcell->fStyle.fHeight)
							cell_info->fHeight = tcell->fStyle.fHeight;
					}
					if (tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_HEIGHT_PERCENT) {
						if (cell_info->fPerHeight < tcell->fStyle.fHeight)
							cell_info->fPerHeight = tcell->fStyle.fHeight;
					}
				}
				cell_info->fHeight -= cell_info->fBorderWidthEx[SLIM_STYLE_TOP]
					+ cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM];
				/* distribute row_info */
				if (cell_info->fRowSpan == 1) {
					if (row_info->fHeight < cell_info->fHeight)
						row_info->fHeight = cell_info->fHeight;
					if (tcell->fCellFlag & (SLIM_TCELL_FLAG_STYLE_HEIGHT_PX|SLIM_TCELL_FLAG_STYLE_HEIGHT_PERCENT))
						row_info->fRowFlag |= SLIM_EDITOR_TROW_HEIGHT_SOLID;
					if (row_info->fPerHeight < cell_info->fPerHeight)
						row_info->fPerHeight = cell_info->fPerHeight;
				}
				TPageEditor_UnlocateItem(self, cell_info->fCellBox);
			}
		}
	}
	cell_info = state.fCellArray;
	row_info = state.fRowArray;
	for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++){
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++){
			if ((cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED) && cell_info->fRowSpan > 1){
				tcell = TPageEditor_LocateItem(self, cell_info->fCellBox);
				h_span = 0;
				for (i = 0; i < cell_info->fRowSpan; i++) {
					h_span += row_info[i].fHeight;
					if (tcell->fCellFlag & (SLIM_TCELL_FLAG_STYLE_HEIGHT_PX|SLIM_TCELL_FLAG_STYLE_HEIGHT_PERCENT))
						row_info[i].fRowFlag |= SLIM_EDITOR_TROW_HEIGHT_SOLID;
				}
				h = cell_info->fHeight - h_span;
				h -= in_table->fStyle.fVSpacing * (cell_info->fRowSpan - 1);
				if (h > 0){
					if (h_span == 0){
						hh = h / cell_info->fRowSpan;
						for (i = 0; i < cell_info->fRowSpan - 1; i++){
							row_info[i].fHeight += hh;
							h -= hh;
						}
						row_info[i].fHeight += h;
					}else{
						hh = h;
						for (i = 0; i < cell_info->fRowSpan - 1; i++){
							hhh = hh * row_info[i].fHeight / h_span;
							row_info[i].fHeight += hhh;
							h -= hhh;
						}
						row_info[i].fHeight += h;
					}
				}
				/* % */
				h_span = 0;
				for (i = 0; i < cell_info->fRowSpan; i++) {
					h_span += row_info[i].fPerHeight;
				}
				h = cell_info->fPerHeight;
				if (h > 0){
					if (h_span == 0){
						hh = h / cell_info->fRowSpan;
						for (i = 0; i < cell_info->fRowSpan - 1; i++){
							row_info[i].fPerHeight += hh;
							h -= hh;
						}
						row_info[i].fPerHeight += h;
					}else{
						hh = h;
						for (i = 0; i < cell_info->fRowSpan - 1; i++){
							hhh = hh * row_info[i].fPerHeight / h_span;
							row_info[i].fPerHeight += hhh;
							h -= hhh;
						}
						row_info[i].fPerHeight += h;
					}
				}
				TPageEditor_UnlocateItem(self, cell_info->fCellBox);
			}
		}
	}
	if (TPageEditor_CheckStretchCellsHeight(self, in_table, table_info, slim_nil)) {
		/* compute % */
		if (in_table->fStyle.fHeight != -1) {
			slim_int height_per, remain;
			height = in_table->fStyle.fVSpacing * (table_info->fRows + 1) +
				table_info->fBoundWidthEx[SLIM_STYLE_TOP] + table_info->fBoundWidthEx[SLIM_STYLE_BOTTOM];
			height_per = 0;
			row_info = state.fRowArray;
			for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++) {
				height += row_info->fHeight;
				height_per += row_info->fPerHeight;
			}
			remain = in_table->fStyle.fHeight - height;
			if (height_per > 0 && remain > 0) {
				row_info = state.fRowArray;
				for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++) {
					h = slim_www_adjust_coord2(in_table->fStyle.fHeight, row_info->fPerHeight,
						100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
					hh = h - row_info->fHeight;
					if (hh > 0) {
						if (hh > remain)
							hh = remain;
						row_info->fHeight += hh;
						remain -= hh;
						if (remain <= 0)
							break;
					}
				}
			}
		}
		if (in_table->fStyle.fHeight != -1) {
			h_span = 0;
			h_auto = 0;	auto_rows = 0;
			row_info = state.fRowArray;
			for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++) {
				h_span += row_info->fHeight;
				if (!(row_info->fRowFlag & SLIM_EDITOR_TROW_HEIGHT_SOLID)) {
					h_auto += row_info->fHeight;
					auto_rows++;
				}
			}
			h = in_table->fStyle.fHeight - (h_span + table_info->fBoundWidthEx[SLIM_STYLE_TOP] + table_info->fBoundWidthEx[SLIM_STYLE_BOTTOM]
				+ in_table->fStyle.fVSpacing * (table_info->fRows + 1));
			if (h > 0) {
				row_info = state.fRowArray;
				if (auto_rows > 0 && auto_rows < table_info->fRows) {
					if (h_auto == 0) {
						hh = h / auto_rows;
						for (i_row = 0; i_row < table_info->fRows - 1; i_row++, row_info++){
							if (!(row_info->fRowFlag & SLIM_EDITOR_TROW_HEIGHT_SOLID)) {
								if (--auto_rows <= 0)
									break;
								row_info->fHeight += hh;
								h -= hh;
							}
						}
						row_info->fHeight += h;
					} else {
						hh = h;
						for (i_row = 0; i_row < table_info->fRows - 1; i_row++, row_info++){
							if (!(row_info->fRowFlag & SLIM_EDITOR_TROW_HEIGHT_SOLID)) {
								if (--auto_rows <= 0)
									break;
								hhh = hh * row_info->fHeight / h_auto;
								row_info->fHeight += hhh;
								h -= hhh;
							}
						}
						row_info->fHeight += h;
					}
				} else {
					if (h_span == 0){
						hh = h / table_info->fRows;
						for (i_row = 0; i_row < table_info->fRows - 1; i_row++, row_info++){
							row_info->fHeight += hh;
							h -= hh;
						}
						row_info->fHeight += h;
					}else{
						hh = h;
						for (i_row = 0; i_row < table_info->fRows - 1; i_row++, row_info++){
							hhh = hh * row_info->fHeight / h_span;
							row_info->fHeight += hhh;
							h -= hhh;
						}
						row_info->fHeight += h;
					}
				}
			}
		}
	}
	if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
		TPageEditor_TableSplitCalcYPos(self, in_pix, in_table, &state);
	}
	cell_info = state.fCellArray;
	row_info = state.fRowArray;
	y = table_info->fRectWidthEx[SLIM_STYLE_TOP] + in_table->fStyle.fVSpacing;
	max_bottom = 0;
	for (i_row = 0; i_row < table_info->fRows; i_row++, row_info++){
		for (i_col = 0; i_col < table_info->fCols; i_col++, cell_info++){
			if (cell_info->fCellFlag & SLIM_EDITOR_TCELL_USED){
				h = in_table->fStyle.fVSpacing * (cell_info->fRowSpan - 1);
				for (i = 0; i < cell_info->fRowSpan; i++)
					h += row_info[i].fHeight;
				tcell_pix = cell_info->fCellBox;
				fb_pix = TPageEditor_FirstChild(self, tcell_pix);
				block_pix = TPageEditor_FirstChild(self, fb_pix);
				tcell = TPageEditor_LocateItem(self, tcell_pix);
				style_ex = TPageEditor_LocateTCellStyleEx(self, tcell_pix);
				fb = TPageEditor_LocateItem(self, fb_pix);
				block = TPageEditor_LocateItem(self, block_pix);
				tcell->fCellFlag |= SLIM_TCELL_FLAG_FORMATTED;
				tcell->fRect.fY = y - cell_info->fBorderWidthEx[SLIM_STYLE_TOP];
				h += cell_info->fBorderWidthEx[SLIM_STYLE_TOP] + cell_info->fBorderWidthEx[SLIM_STYLE_BOTTOM];
				org_height = tcell->fRect.fHeight;
				tcell->fRect.fHeight = h;
				h -= block->fRect.fY + block->fRect.fHeight;
				h -= style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP]
					+ style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
				switch(style_ex->fVerticalAlign) {
				case SLIM_STYLE_ENUM_TOP:
					h = 0;
					break;
				case SLIM_STYLE_ENUM_BOTTOM:
					break;
				default:
					h /= 2;
					break;
				case SLIM_STYLE_ENUM_BASELINE:
					h = row_info->fMaxFirstLineHeight - cell_info->fFirstLineHeight;
					break;
				}
				fb->fY = style_ex->fBorderWidth[SLIM_STYLE_TOP]
					+ style_ex->fPadding[SLIM_STYLE_TOP] + h;
				if (tcell->fEdgeFlag[SLIM_STYLE_BOTTOM] & SLIM_TCELLEDGE_FLAG_CLING)
					tcell->fRect.fHeight += in_table->fStyle.fVSpacing;
				if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
					fb->fY = style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP];
					tcell->fRect.fY = cell_info->fSplitY;
					tcell->fRect.fHeight = org_height;
					if (max_bottom < tcell->fRect.fY + tcell->fRect.fHeight)
						max_bottom = tcell->fRect.fY + tcell->fRect.fHeight;
				}
				if (block->fInfoEx != slim_pix_nil && !(tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN)) {
					block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
					if (block_info_ex->fUnderhangWidth != 0) {
						temp = tcell->fRect.fX + fb->fX + block->fRect.fX - block_info_ex->fUnderhangWidth;
						if (cells_min_left > temp)
							cells_min_left = temp;
					}
					if (block_info_ex->fOverhangWidth != 0) {
						temp = tcell->fRect.fX + fb->fX + block->fRect.fX + block->fRect.fWidth + block_info_ex->fOverhangWidth;
						if (cells_max_right < temp)
							cells_max_right = temp;
					}
					if (block_info_ex->fUnderhangHeight != 0) {
						temp = tcell->fRect.fY + fb->fY + block->fRect.fY - block_info_ex->fUnderhangHeight;
						if (cells_min_top > temp)
							cells_min_top = temp;
					}
					if (block_info_ex->fOverhangHeight != 0) {
						temp = tcell->fRect.fY + fb->fY + block->fRect.fY + block->fRect.fHeight + block_info_ex->fOverhangHeight;
						if (cells_max_bottom < temp)
							cells_max_bottom = temp;
					}
					TPageEditor_UnlocateItem(self, block->fInfoEx);
				}
				TPageEditor_UnlocateItem(self, block_pix);
				TPageEditor_UnlocateItem(self, fb_pix);
				TPageEditor_UnlocateTCellStyleEx(self, tcell_pix);
				disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(self, tcell_pix);
				if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0) {
					outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
					temp = tcell->fRect.fX - outline_ext;
					if (cells_min_left > temp)
						cells_min_left = temp;
					temp = tcell->fRect.fX + tcell->fRect.fWidth + outline_ext;
					if (cells_max_right < temp)
						cells_max_right = temp;
					temp = tcell->fRect.fY - outline_ext;
					if (cells_min_top > temp)
						cells_min_top = temp;
					temp = tcell->fRect.fY + tcell->fRect.fHeight + outline_ext;
					if (cells_max_bottom < temp)
						cells_max_bottom = temp;
				}
				TPageEditor_UnlocateTCellDisplayStyleEx(self, tcell_pix);
				TPageEditor_UnlocateItem(self, tcell_pix);
			}
		}
		y += row_info->fHeight + in_table->fStyle.fVSpacing;
	}
	if (in_table->fTableFlag & SLIM_EDITOR_TABLE_SPLIT) {
		if (y < max_bottom + in_table->fStyle.fVSpacing)
			y = max_bottom + in_table->fStyle.fVSpacing;
	}
	y += table_info->fRectWidthEx[SLIM_STYLE_BOTTOM];

escape:
	in_table->fRect.fY = table_info->fBoundWidthEx[SLIM_STYLE_TOP]
		- table_info->fRectWidthEx[SLIM_STYLE_TOP];
	in_table->fRect.fHeight = y;

	/* Ugh!: margin collapse */
	cap_info = state.fCaptionArray;
	for(i_cap = 0; i_cap < table_info->fCaps; i_cap++, cap_info++) {
		tcap = TPageEditor_LocateItem(self, cap_info->fCaptionPix);
		if (tcap->fStyle.fCaptionSide != SLIM_STYLE_ENUM_BOTTOM) {
			in_table->fRect.fY += tcap->fStyle.fMargin[SLIM_STYLE_TOP] + tcap->fRect.fHeight
				+ tcap->fStyle.fMargin[SLIM_STYLE_BOTTOM];
		}
		TPageEditor_UnlocateItem(self, cap_info->fCaptionPix);
	}

	top_y = -in_table->fRect.fY;
	bottom_y = in_table->fRect.fHeight + table_info->fBoundWidthEx[SLIM_STYLE_BOTTOM]
		- table_info->fRectWidthEx[SLIM_STYLE_BOTTOM];
	cap_info = state.fCaptionArray;
	for(i_cap = 0; i_cap < table_info->fCaps; i_cap++, cap_info++) {
		tcap = TPageEditor_LocateItem(self, cap_info->fCaptionPix);
		if (tcap->fStyle.fCaptionSide != SLIM_STYLE_ENUM_BOTTOM) {
			tcap->fRect.fY = top_y + tcap->fStyle.fMargin[SLIM_STYLE_TOP];
			top_y += tcap->fStyle.fMargin[SLIM_STYLE_TOP] + tcap->fRect.fHeight
				+ tcap->fStyle.fMargin[SLIM_STYLE_BOTTOM];
		} else {
			tcap->fRect.fY = bottom_y + tcap->fStyle.fMargin[SLIM_STYLE_TOP];
			bottom_y += tcap->fStyle.fMargin[SLIM_STYLE_TOP] + tcap->fRect.fHeight
				+ tcap->fStyle.fMargin[SLIM_STYLE_BOTTOM];
		}
		fb_pix = TPageEditor_FirstChild(self, cap_info->fCaptionPix);
		block_pix = TPageEditor_FirstChild(self, fb_pix);
		fb = TPageEditor_LocateItem(self, fb_pix);
		fb->fY = tcap->fStyle.fBorderWidth[SLIM_STYLE_TOP] + tcap->fStyle.fPadding[SLIM_STYLE_TOP];
		block = TPageEditor_LocateItem(self, block_pix);
		if (block->fInfoEx) {
			block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
			if (block_info_ex->fUnderhangWidth != 0) {
				temp = tcap->fRect.fX + fb->fX + block->fRect.fX - block_info_ex->fUnderhangWidth;
				if (cells_min_left > temp)
					cells_min_left = temp;
			}
			if (block_info_ex->fOverhangWidth != 0) {
				temp = tcap->fRect.fX + fb->fX + block->fRect.fX + block->fRect.fWidth + block_info_ex->fOverhangWidth;
				if (cells_max_right < temp)
					cells_max_right = temp;
			}
			if (block_info_ex->fUnderhangHeight != 0) {
				temp = tcap->fRect.fY + fb->fY + block->fRect.fY - block_info_ex->fUnderhangHeight;
				if (cells_min_top > temp)
					cells_min_top = temp;
			}
			if (block_info_ex->fOverhangHeight != 0) {
				temp = tcap->fRect.fY + fb->fY + block->fRect.fY + block->fRect.fHeight + block_info_ex->fOverhangHeight;
				if (cells_max_bottom < temp)
					cells_max_bottom = temp;
			}
			TPageEditor_UnlocateItem(self, block->fInfoEx);
		} else {
			temp = tcap->fRect.fX;
			if (cells_min_left > temp)
				cells_min_left = temp;
			temp = tcap->fRect.fX + tcap->fRect.fWidth;
			if (cells_max_right < temp)
				cells_max_right = temp;
			temp = tcap->fRect.fY;
			if (cells_min_top > temp)
				cells_min_top = temp;
			temp = tcap->fRect.fY + tcap->fRect.fHeight;
			if (cells_max_bottom < temp)
				cells_max_bottom = temp;
		}
		TPageEditor_UnlocateItem(self, block_pix);
		TPageEditor_UnlocateItem(self, fb_pix);
		if (tcap->fDisplayStyle.fOutlineWidth > 0 && tcap->fDisplayStyle.fOutlineWidth + tcap->fDisplayStyle.fOutlineOffset > 0) {
			outline_ext = tcap->fDisplayStyle.fOutlineWidth + tcap->fDisplayStyle.fOutlineOffset;
			temp = tcap->fRect.fX - outline_ext;
			if (cells_min_left > temp)
				cells_min_left = temp;
			temp = tcap->fRect.fX + tcap->fRect.fWidth + outline_ext;
			if (cells_max_right < temp)
				cells_max_right = temp;
			temp = tcap->fRect.fY - outline_ext;
			if (cells_min_top > temp)
				cells_min_top = temp;
			temp = tcap->fRect.fY + tcap->fRect.fHeight + outline_ext;
			if (cells_max_bottom < temp)
				cells_max_bottom = temp;
		}
		TPageEditor_UnlocateItem(self, cap_info->fCaptionPix);
	}

	/* in_table->fBoundRectY = 0; */
	in_table->fBoundRectHeight = in_table->fRect.fY + bottom_y;

	TPageEditor_UnlockTableInfo(self, in_table->fTableInfo, &state);
	TPageEditor_ClearTableInfo(self, in_table->fTableInfo);

	cells_min_left += in_table->fRect.fX;
	cells_max_right += in_table->fRect.fX;
	cells_min_top += in_table->fRect.fY;
	cells_max_bottom += in_table->fRect.fY;
	if (cells_min_left < 0 || cells_min_top < 0 ||
		cells_max_right > in_table->fBoundRectWidth ||
		cells_max_bottom > in_table->fBoundRectHeight) {
		if (in_table->fInfoEx == slim_pix_nil) {
			in_table->fInfoEx = TPageEditor_NewEditorBlockInfoEx(self);
			if (in_table->fInfoEx == slim_pix_nil)
				return slim_false;
		}
		block_info_ex = TPageEditor_LocateItem(self, in_table->fInfoEx);
		block_info_ex->fUnderhangWidth = SLIM_MAX(-cells_min_left, 0);
		block_info_ex->fOverhangWidth = SLIM_MAX(cells_max_right - in_table->fBoundRectWidth, 0);
		block_info_ex->fUnderhangHeight = SLIM_MAX(-cells_min_top, 0);
		block_info_ex->fOverhangHeight = SLIM_MAX(cells_max_bottom - in_table->fBoundRectHeight, 0);
		TPageEditor_UnlocateItem(self, in_table->fInfoEx);
	}
	if (in_table->fDisplayStyle.fOutlineWidth > 0 &&
		in_table->fDisplayStyle.fOutlineWidth + in_table->fDisplayStyle.fOutlineOffset > 0) {
		outline_ext = in_table->fDisplayStyle.fOutlineWidth + in_table->fDisplayStyle.fOutlineOffset;
		if (in_table->fInfoEx == slim_pix_nil) {
			in_table->fInfoEx = TPageEditor_NewEditorBlockInfoEx(self);
			if (in_table->fInfoEx == slim_pix_nil)
				return slim_false;
		}
		block_info_ex = TPageEditor_LocateItem(self, in_table->fInfoEx);
		block_info_ex->fUnderhangWidth = SLIM_MAX(block_info_ex->fUnderhangWidth, outline_ext);
		block_info_ex->fOverhangWidth = SLIM_MAX(block_info_ex->fOverhangWidth, outline_ext);
		block_info_ex->fUnderhangHeight = SLIM_MAX(block_info_ex->fUnderhangHeight, outline_ext);
		block_info_ex->fOverhangHeight = SLIM_MAX(block_info_ex->fOverhangHeight, outline_ext);
		TPageEditor_UnlocateItem(self, in_table->fInfoEx);
	}

	return slim_true;
}

void
TPageEditor_ClearTableInfo(TPageEditor *self, slim_pix in_info_pix)
{
	TEditorTableInfo *table_info;

	table_info = TPageEditor_LocateItem(self, in_info_pix);
	if (table_info->fCellArray)
		slim_handle_free(table_info->fCellArray);
	if (table_info->fColArray)
		slim_handle_free(table_info->fColArray);
	if (table_info->fRowArray)
		slim_handle_free(table_info->fRowArray);
	if (table_info->fCaptionArray)
		slim_handle_free(table_info->fCaptionArray);
	slim_memset(table_info, 0, sizeof(TEditorTableInfo));
	TPageEditor_UnlocateItem(self, in_info_pix);
}
