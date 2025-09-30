/*
	slim_editor_frame.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* functions */

static slim_pix
TPageEditor_FindPseudoFrameCellElement(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_page_frame_pix)
{
	TPageFrameSet *page_frameset;
	slim_pix pix, page_frameset_pix, trow_element_pix, tcell_element_pix;
	slim_int rows, cols, n, row, col, bind_type;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	if (in_parent_element_pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_page_frame_pix == slim_pix_nil)
		return slim_pix_nil;
	page_frameset_pix = TPageDepot_ParentItem(depot, in_page_frame_pix);
	if (page_frameset_pix == slim_pix_nil)
		return slim_pix_nil;

	depot = TPageEditor_PageDepot(self);
	page_frameset = TPageDepot_LocateItem(depot, page_frameset_pix);
	rows = page_frameset->fInfo.fRows;
	cols = page_frameset->fInfo.fCols;
	TPageDepot_UnlocateItem(depot, page_frameset_pix);

	pix = in_page_frame_pix;
	for (n = 0; ; n++) {
		pix = TPageDepot_PrevItem(depot, pix);
		if (pix == slim_pix_nil)
			break;
	}
	if (n >= rows * cols)
		return slim_pix_nil;
	row = n / cols;
	col = n - row * cols;

	trow_element_pix = TPageEditor_FirstChild(self, in_parent_element_pix);
	for (;;) {
		if (trow_element_pix == slim_pix_nil)
			return slim_pix_nil;
		bind_type = TPageEditor_ElementBindType(self, trow_element_pix);
		if (bind_type == SLIM_EDITOR_BIND_TROW) {
			if (row == 0)
				break;
			row--;
		}
		trow_element_pix = TPageEditor_NextItem(self, trow_element_pix);
	}
	tcell_element_pix = TPageEditor_FirstChild(self, trow_element_pix);
	for (;;) {
		if (tcell_element_pix == slim_pix_nil)
			return slim_pix_nil;
		bind_type = TPageEditor_ElementBindType(self, tcell_element_pix);
		if (bind_type == SLIM_EDITOR_BIND_TCELL) {
			if (col == 0)
				break;
			col--;
		}
		tcell_element_pix = TPageEditor_NextItem(self, tcell_element_pix);
	}
	return tcell_element_pix;
}

static slim_pix
TPageEditor_AddFrameSet(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this,
	slim_pix in_page_frameset_pix)
{
	slim_pix pix;

	SLIM_ASSERT((TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_FRAMESET) ||
		(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK));
	pix = TPageEditor_NewFrameSet(self, in_page_frameset_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_pix)
		TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

static slim_pix
TPageEditor_AddFrame(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_page_frame_pix)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_FRAMESET);
	pix = TPageEditor_NewFrame(self, in_page_frame_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

static slim_pix
TPageEditor_AddIFrame(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_inline, slim_pix in_page_frame_pix)
{
	slim_pix pix;

	pix = TPageEditor_NewIFrame(self, in_inline, in_page_frame_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

static slim_bool
TPageEditor_MakeFrameInfo(TPageEditor *self, slim_pix in_page_frameset_pix)
{
	TBrowserPane *frameset_pane;
	TPageDepot *depot;
	TPageFrameBase *page_frame;
	TPageFrameSet *page_frameset;
	slim_pix pix;
	slim_int i, r, c, rows, cols;
	slim_handle frame_info_h;
	TFrameInfo *frameinfo;

	if (in_page_frameset_pix == slim_pix_nil)
		return slim_false;

	depot = TPageEditor_PageDepot(self);
	page_frameset = TPageDepot_LocateItem(depot, in_page_frameset_pix);
	frameset_pane = page_frameset->fBrowserPane;
	rows = page_frameset->fInfo.fRows;
	cols = page_frameset->fInfo.fCols;
	frame_info_h = page_frameset->fInfo.fFrameInfoHandle;
	TPageDepot_UnlocateItem(depot, in_page_frameset_pix);

	if (frameset_pane == slim_nil && !TBrowserPane_EnablePseudoFrame(self->fPane))
		return slim_true;	/* too many frames or number of frames are exceed rows * cols */

	if (frameset_pane != slim_nil && (frameset_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST) != SLIM_FLAG_NONE) {
		TBrowser_PostFrameSetState(TBrowserPane_Browser(frameset_pane),
			frameset_pane, SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED);
		TBrowser_PostFrameSetState(TBrowserPane_Browser(frameset_pane),
			frameset_pane, SLIM_BROWSER_FRAMESTATE_NEED_SPLIT);
	}

	frameinfo = slim_handle_locate(frame_info_h);
	pix = TPageDepot_FirstChild(depot, in_page_frameset_pix);
	for (i = c = r = 0; i < rows * cols; i++) {
		if (pix != slim_pix_nil) {
			page_frame = TPageDepot_LocateItem(depot, pix);
			if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET) {
				frameinfo[c].fBorderColor = ((TPageFrameSet *)page_frame)->fBorderColor;
				frameinfo[c].fFrameBorderStyle = (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER);

				frameinfo[cols + r].fBorderColor = ((TPageFrameSet *)page_frame)->fBorderColor;
				frameinfo[cols + r].fFrameBorderStyle = (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER);
			} else {
				frameinfo[c].fBorderColor = ((TPageFrame *)page_frame)->fBorderColor;
				frameinfo[c].fFrameBorderStyle = (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER);
				if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_NORESIZE)
					frameinfo[c].fNoResize = slim_true;

				frameinfo[cols + r].fBorderColor = ((TPageFrame *)page_frame)->fBorderColor;
				frameinfo[cols + r].fFrameBorderStyle = (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER);
				if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_NORESIZE)
					frameinfo[cols + r].fNoResize = slim_true;
			}
			TPageDepot_UnlocateItem(depot, pix);
		} else {
			frameinfo[c].fBorderColor = SLIM_COLOR_LIGHTGRAY;
			frameinfo[c].fFrameBorderStyle = slim_true;

			frameinfo[cols + r].fBorderColor = SLIM_COLOR_LIGHTGRAY;
			frameinfo[cols + r].fFrameBorderStyle = slim_true;
		}

		if (pix != slim_pix_nil)
			pix = TPageDepot_NextItem(depot, pix);
		c++;
		if (c == cols){
			c = 0;
			r++;
		}
	}
	slim_handle_unlocate(frame_info_h);

	return slim_true;
}

static slim_bool
TPageEditor_AppendFrameColPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix, box_pix;

	if (!TPageEditor_AddPseudoElement(self, in_parent_element_pix, in_before_info->fElementPix,
		in_style, slim_nil, SLIM_TKID_CSSPD_before, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	box_pix = TPageEditor_ElementBoxPix(self, in_parent_element_pix);
	if (box_pix == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;
	if (!TPageEditor_AppendTCol(self, in_parent_element_pix, in_before_info, element_pix, slim_nil))
		return slim_false;
	return slim_true;
}

static slim_bool
TPageEditor_AppendFrameRowPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix, box_pix;

	if (!TPageEditor_AddPseudoElement(self, in_parent_element_pix, in_before_info->fElementPix,
		in_style, slim_nil, SLIM_TKID_CSSPD_after, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	box_pix = TPageEditor_ElementBoxPix(self, in_parent_element_pix);
	if (box_pix == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;
	if (!TPageEditor_AppendTRow(self, in_parent_element_pix, in_before_info, element_pix, slim_nil))
		return slim_false;
	return slim_true;
}

static slim_bool
TPageEditor_AppendFrameCellPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		TElementStyle *in_style, slim_pix *inout_element_pix)
{
	TEditorItem_TCell *tcell;
	slim_pix element_pix, box_pix;

	if (!TPageEditor_AddPseudoElement(self, in_parent_element_pix, in_before_info->fElementPix,
		in_style, slim_nil, SLIM_TKID_CSSPD_after, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	box_pix = TPageEditor_ElementBoxPix(self, in_parent_element_pix);
	if (box_pix == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;
	if (!TPageEditor_AppendTCell(self, in_parent_element_pix, in_before_info, element_pix, SLIM_EDITOR_BOX_TCELL, slim_nil))
		return slim_false;
	box_pix = TPageEditor_ElementBoxPix(self, element_pix);
	if (box_pix != slim_pix_nil) {
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TCELL);
		tcell = TPageEditor_LocateItem(self, box_pix);
		tcell->fCellFlag |= SLIM_TCELL_FLAG_PSEUDO_FRAME;
		TPageEditor_UnlocateItem(self, box_pix);
	}
	return slim_true;
}

TFrameSetSchema *
TPageEditor_MakePseudoFrameSetSchema(TPageEditor *self, slim_pix in_page_frameset_pix,
									 slim_pix in_parent_page_frameset_pix)
{
	TElementStyleClass *style_class;
	TPageDepot *depot;
	TPageOutline *outline;
	TOutlineItem_Element *ol_elem;
	TEditorItem_Element *element;
	TElementStyleReader reader;
	TPageFrameSet *page_frameset;
	TFrameSetSchema *schema;
	slim_int unit, width, height;
	slim_pix cell_element_pix;

	depot = TPageEditor_PageDepot(self);
	outline = TPageEditor_PageOutline(self);
	style_class = TPageEditor_ElementStyleClass(self);
	page_frameset = TPageDepot_LockItem(depot, in_page_frameset_pix);
	schema = TFrameSetInfo_MakeFrameSetSchema(&page_frameset->fInfo);
	TPageDepot_UnlockItem(depot, in_page_frameset_pix);
	if (schema == slim_nil)
		return slim_nil;

	if (in_parent_page_frameset_pix != slim_pix_nil) {
		page_frameset = TPageDepot_LocateItem(depot, in_parent_page_frameset_pix);
		if (page_frameset->fOutlinePix != slim_pix_nil) {
			ol_elem = TPageOutline_LocateItem(outline, page_frameset->fOutlinePix);
			cell_element_pix = TPageEditor_FindPseudoFrameCellElement(self, ol_elem->fEditorElement, in_page_frameset_pix);
			TPageOutline_UnlocateItem(outline, page_frameset->fOutlinePix);
		} else {
			cell_element_pix = slim_pix_nil;
		}
		TPageDepot_UnlocateItem(depot, in_parent_page_frameset_pix);
		if (cell_element_pix == slim_pix_nil) {
			width = height = 0;
		} else {
			element = TPageEditor_LocateItem(self, cell_element_pix);
			SLIM_ASSERT((element->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_AFTER) != SLIM_FLAG_NONE);
			SLIM_ASSERT(element->fBindType == SLIM_EDITOR_BIND_TCELL || element->fBindType == SLIM_EDITOR_BIND_NONE);
			TElementStyleReader_Locate(&reader, &element->fElementStyle, style_class);
			width = TElementStyleReader_Width(&reader, &unit); SLIM_ASSERT(unit == SLIM_STYLE_UNIT_PX);
			height = TElementStyleReader_Height(&reader, &unit); SLIM_ASSERT(unit == SLIM_STYLE_UNIT_PX);
			TElementStyleReader_Unlocate(&reader);
			TPageEditor_UnlocateItem(self, cell_element_pix);
		}
	} else {
		width = TPageLayout_RootBlockWidth(self->fPageLayout);
		height = TPageLayout_RootBlockHeight(self->fPageLayout);
	}
	TFrameSetSchema_ToPixelSize(schema, width, height);
	return schema;
}

slim_bool
TPageEditor_HandlePseudoFrameSet(TPageEditor *self, slim_pix in_element_pix, TEditorBeforeThis *in_before_info,
								 slim_pix in_page_frameset_pix, slim_pix in_parent_page_frameset_pix)
{
	TElementStyleClass *style_class;
	TElementStyle empty_style, style;
	TElementStyleInitializer style_init;
	TEditorBeforeThis bt;
	TPageDepot *depot;
	TPageFrameSet *page_frameset;
	TFrameSetSchema *schema;
	slim_int i, j, rows, cols, border_width;
	slim_int wh_flag, bw_flag, bc_flag;
	slim_bool ok;
	slim_pix container_element_pix, cell_element_pix;

	if (in_page_frameset_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_MakeFrameInfo(self, in_page_frameset_pix))
		return slim_false;
	schema = TPageEditor_MakePseudoFrameSetSchema(self, in_page_frameset_pix, in_parent_page_frameset_pix);
	if (schema == slim_nil)
		return slim_false;

	style_class = TPageEditor_ElementStyleClass(self);
	depot = TPageEditor_PageDepot(self);
	page_frameset = TPageDepot_LocateItem(depot, in_page_frameset_pix);
	rows = page_frameset->fInfo.fRows;
	cols = page_frameset->fInfo.fCols;
	border_width = page_frameset->fInfo.fBorderWidth;
	TPageDepot_UnlocateItem(depot, in_page_frameset_pix);

	/* Ugh!: SLIM_STYLE_INHERITED is specified to avoid applying MAG to px-values */
	wh_flag = SLIM_STYLE_UNIT_PX | SLIM_STYLE_INHERITED;
	bw_flag = SLIM_STYLE_UNIT_PX | SLIM_STYLE_READONLY | SLIM_STYLE_INHERITED;
	bc_flag = SLIM_STYLE_COLOR_HEX | SLIM_STYLE_READONLY;

	for (i = 0; i < rows + cols; i++) {
		TElementStyle_Initialize(&empty_style, style_class);
		TElementStyle_Initialize(&style, style_class);
		bt = *in_before_info;
		bt.fElementPix = slim_pix_nil;
		container_element_pix = slim_pix_nil;
		if (i < cols) {
			ok = TPageEditor_AppendFrameColPseudoElement(self, in_element_pix, &bt, &style, &container_element_pix);
		} else {
			ok = TPageEditor_AppendFrameRowPseudoElement(self, in_element_pix, &bt, &style, &container_element_pix);
		}
		if (!ok)
			goto error_exit;
		TElementStyle_Tidy(&empty_style, style_class);
		TElementStyle_Tidy(&style, style_class);
		if (i >= cols) {
			for (j = 0; j < cols; j++) {
				TElementStyle_Initialize(&empty_style, style_class);
				TElementStyle_Initialize(&style, style_class);
				ok = ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_BROWSER);
				if (!ok)
					goto error_exit;
				ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_WIDTH, wh_flag, schema->fFrameSchema[j].fVirtualPixelSize);
				ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_HEIGHT, wh_flag, schema->fFrameSchema[i].fVirtualPixelSize);
				ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_TOP);
				if (border_width > 0) {
					slim_int top_width, right_width, bottom_width, left_width;
					TColor top_color, right_color, bottom_color, left_color;
					slim_bool top_style, right_style, bottom_style, left_style;

					top_width = left_width = border_width / 2;
					right_width = bottom_width = border_width - top_width;
					top_color = right_color = bottom_color = left_color = SLIM_COLOR_LIGHTGRAY;
					top_style = right_style = bottom_style = left_style = slim_false;

					if (TBrowserPane_FrameWidthPolicy(self->fPane) == SLIM_PREF_FRAMEWIDTHPOLICY_FILL) {
						left_width = right_width = 0;
						if (i == cols && j == 0)
							top_width = 0;
						if (i == rows + cols - 1 && j == cols - 1)
							bottom_width = 0;
						if (j > 0) {
							top_color = schema->fFrameSchema[j - 1].fBorderColor;
							top_style = schema->fFrameSchema[j - 1].fFrameBorderStyle;
						} else if (i > cols) {
							top_color = schema->fFrameSchema[i - 1].fBorderColor;
							top_style = schema->fFrameSchema[i - 1].fFrameBorderStyle;
						}
						if (j < cols - 1) {
							bottom_color = schema->fFrameSchema[j].fBorderColor;
							bottom_style = schema->fFrameSchema[j].fFrameBorderStyle;
						} else if (i < rows + cols - 1) {
							bottom_color = schema->fFrameSchema[i].fBorderColor;
							bottom_style = schema->fFrameSchema[i].fFrameBorderStyle;
						}
					} else {
						if (i == cols)
							top_width = 0;
						if (j == cols - 1)
							right_width = 0;
						if (i == rows + cols - 1)
							bottom_width = 0;
						if (j == 0)
							left_width = 0;
						if (i > cols) {
							top_color = schema->fFrameSchema[i - 1].fBorderColor;
							top_style = schema->fFrameSchema[i - 1].fFrameBorderStyle;
						}
						if (j < cols - 1) {
							right_color = schema->fFrameSchema[j].fBorderColor;
							right_style = schema->fFrameSchema[j].fFrameBorderStyle;
						}
						if (i < rows + cols - 1) {
							bottom_color = schema->fFrameSchema[i].fBorderColor;
							bottom_style = schema->fFrameSchema[i].fFrameBorderStyle;
						}
						if (j > 0) {
							left_color = schema->fFrameSchema[j - 1].fBorderColor;
							left_style = schema->fFrameSchema[j - 1].fFrameBorderStyle;
						}
					}
					if (!top_style)
						top_color = SLIM_COLOR_TRANSPARENT;
					if (!right_style)
						right_color = SLIM_COLOR_TRANSPARENT;
					if (!bottom_style)
						bottom_color = SLIM_COLOR_TRANSPARENT;
					if (!left_style)
						left_color = SLIM_COLOR_TRANSPARENT;

					ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, bw_flag, top_width);
					ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, bw_flag, right_width);
					ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, bw_flag, bottom_width);
					ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, bw_flag, left_width);
					ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, bc_flag, top_color);
					ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, bc_flag, right_color);
					ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, bc_flag, bottom_color);
					ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, bc_flag, left_color);
					ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_SOLID);
					ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_SOLID);
					ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_SOLID);
					ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_SOLID);
				}
				ok = ElementStyle_EndInit(&style_init);
				if (!ok)
					goto error_exit;
				bt = *in_before_info;
				bt.fElementPix = slim_pix_nil;
				cell_element_pix = slim_pix_nil;
				ok = TPageEditor_AppendFrameCellPseudoElement(self, container_element_pix, &bt, &style, &cell_element_pix);
				if (!ok)
					goto error_exit;
				TElementStyle_Tidy(&empty_style, style_class);
				TElementStyle_Tidy(&style, style_class);
			}
		}
	}

	slim_memory_free(schema);
	return slim_true;

error_exit:
	TElementStyle_Tidy(&empty_style, style_class);
	TElementStyle_Tidy(&style, style_class);
	slim_memory_free(schema);
	return slim_false;
}

void
TPageEditor_DeletePseudoFrameSet(TPageEditor *self, slim_pix in_element_pix)
{
	TPageDepot *depot;
	TTreeTraverse trav;
	slim_pix pix, prev_pix;
	slim_int dir, prev_dir, bind_type;
	depot = TPageEditor_PageDepot(self);

	/* delete descendant pseudo table elements */
	TTreeTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		prev_pix = pix; prev_dir = dir;
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		if (prev_pix != in_element_pix) {
			bind_type = TPageEditor_ElementBindType(self, prev_pix);
			switch(bind_type) {
			case SLIM_EDITOR_BIND_TCOL:
			case SLIM_EDITOR_BIND_TROW:
			case SLIM_EDITOR_BIND_TCELL:
				if (prev_dir == SLIM_DOWN) {
					TPageEditor_ElementDeleteCloseBoxPix(self, prev_pix);
				} else {
					TPageEditor_ElementDeleteBoxPix(self, prev_pix);
					TPageEditor_ElementInvalidateEventTarget(self, prev_pix);
					TPageDepot_DeleteNamedMapByElement(depot, prev_pix);
					TPageEditor_ElementDeleteEventTarget(self, prev_pix);
					TPageEditor_DeleteElement(self, prev_pix);
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		}
	}
}

slim_bool
TPageEditor_ResizePseudoFrameSet(TPageEditor *self, slim_pix in_page_frameset_pix, slim_pix in_parent_page_frameset_pix)
{
	TPageDepot *depot;
	TPageOutline *outline;
	TPageFrameSet *page_frameset;
	TFrameSetSchema *schema;
	TElementStyleClass *style_class;
	TElementStyle empty_style;
	TElementStyleInitializer style_init;
	TElementStyleReader reader;
	TEditorItem_Element *elem;
	TOutlineItem_Element *ol_elem;
	slim_pix frameset_elem_pix, trow_elem_pix, cell_elem_pix;
	slim_int i, j, rows, cols, width, height, unit, dummy_flag, wh_flag;
	slim_bool found, ok, need_resize;

	style_class = TPageEditor_ElementStyleClass(self);
	depot = TPageEditor_PageDepot(self);
	outline = TPageEditor_PageOutline(self);

	/* Ugh!: SLIM_STYLE_INHERITED is specified to avoid applying MAG to px-values */
	wh_flag = SLIM_STYLE_UNIT_PX | SLIM_STYLE_INHERITED;

	page_frameset = TPageDepot_LockItem(depot, in_page_frameset_pix);
	if ((page_frameset->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET) != SLIM_FLAG_NONE ||
		(page_frameset->fFrameFlag & SLIM_PAGEFRAME_FLAG_CLOSED) != SLIM_FLAG_NONE) {
		if (page_frameset->fOutlinePix != slim_pix_nil) {
			ol_elem = TPageOutline_LocateItem(outline, page_frameset->fOutlinePix);
			frameset_elem_pix = ol_elem->fEditorElement;
			TPageOutline_UnlocateItem(outline, page_frameset->fOutlinePix);
		} else {
			frameset_elem_pix = slim_pix_nil;
		}
		if (frameset_elem_pix != slim_pix_nil) {
			rows = page_frameset->fInfo.fRows;
			cols = page_frameset->fInfo.fCols;
			schema = TPageEditor_MakePseudoFrameSetSchema(self, in_page_frameset_pix, in_parent_page_frameset_pix);
			if (schema != slim_nil) {
				trow_elem_pix = TPageEditor_FirstChild(self, frameset_elem_pix);
				found = slim_false;
				while (trow_elem_pix != slim_pix_nil) {
					elem = TPageEditor_LocateItem(self, trow_elem_pix);
					found = (elem->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_AFTER);
					TPageEditor_UnlocateItem(self, trow_elem_pix);
					if (found)
						break;
					trow_elem_pix = TPageEditor_NextItem(self, trow_elem_pix);
				}
				for (i = 0; i < rows; i++) {
					if (trow_elem_pix == slim_pix_nil)
						break;
					cell_elem_pix = TPageEditor_FirstChild(self, trow_elem_pix);
					for (j = 0; j < cols; j++) {
						if (cell_elem_pix == slim_pix_nil)
							break;
						TElementStyle_Initialize(&empty_style, style_class);
						elem = TPageEditor_LockItem(self, cell_elem_pix);

						TElementStyleReader_Locate(&reader, &elem->fElementStyle, style_class);
						width = TElementStyleReader_Width(&reader, &unit); SLIM_ASSERT(unit == SLIM_STYLE_UNIT_PX);
						height = TElementStyleReader_Height(&reader, &unit); SLIM_ASSERT(unit == SLIM_STYLE_UNIT_PX);
						TElementStyleReader_Unlocate(&reader);

						need_resize = (width != schema->fFrameSchema[j].fVirtualPixelSize || height != schema->fFrameSchema[i + cols].fVirtualPixelSize);
						if (need_resize) {
							ok = ElementStyle_StartInit(&style_init, style_class, &elem->fElementStyle, &empty_style, SLIM_STYLE_TYPE_BROWSER);
							if (ok) {
								if (width != schema->fFrameSchema[j].fVirtualPixelSize) {
									ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_WIDTH, wh_flag, schema->fFrameSchema[j].fVirtualPixelSize);
								}
								if (height != schema->fFrameSchema[i + cols].fVirtualPixelSize) {
									ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_HEIGHT, wh_flag, schema->fFrameSchema[i + cols].fVirtualPixelSize);
								}
								ok = ElementStyle_EndInit(&style_init);
							}
							TElementStyle_Tidy(&empty_style, style_class);
						} else {
							ok = slim_true;
						}

						TPageEditor_UnlockItem(self, cell_elem_pix);
						if (need_resize && ok) {
							ok = TPageEditor_ComputeElementStyleX(self, cell_elem_pix, &dummy_flag);
							if (ok) {
								TPageEditor_RequestReformatPartial(self, TPageEditor_ElementBoxPix(self, cell_elem_pix), 0 /* Ugh!: */);
							}
						}
						if (!ok) {
							slim_memory_free(schema);
							TPageDepot_UnlockItem(depot, in_page_frameset_pix);
							return slim_false;
						}
						cell_elem_pix = TPageEditor_NextItem(self, cell_elem_pix);
					}
					trow_elem_pix = TPageEditor_NextItem(self, trow_elem_pix);
				}
				slim_memory_free(schema);
			}
		}
	}
	TPageDepot_UnlockItem(depot, in_page_frameset_pix);
	return slim_true;
}

/* API */

slim_bool
TPageEditor_StartFrameSet(TPageEditor *self, slim_pix in_page_frameset_pix, slim_pix *inout_element_pix)
{
	slim_pix root_element_pix, root_block_pix, element_pix, frameset_pix;
	TEditorItem_Element *element;

	root_element_pix = TPageEditor_PrepareRoot(self, slim_nil);
	if (root_element_pix == slim_pix_nil)
		return slim_false;
	root_block_pix = TPageEditor_ElementBoxPix(self, root_element_pix);
	SLIM_ASSERT(root_block_pix != slim_pix_nil && TPageEditor_ItemTypeID(self, root_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	/* add frameset element and frameset box */
	if (!TPageEditor_AddElement(self, root_element_pix, slim_pix_nil, slim_nil, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	frameset_pix = TPageEditor_AddFrameSet(self, root_block_pix, slim_pix_nil, in_page_frameset_pix);
	if (frameset_pix == slim_pix_nil)
		return slim_false;
	element_pix = *inout_element_pix;
	element = TPageEditor_LocateItem(self, element_pix);
	element->fBindType = SLIM_EDITOR_BIND_FRAMESET;
	element->fBox = frameset_pix;
	TPageEditor_UnlocateItem(self, element_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendFrameSetElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								  slim_pix in_page_frameset_pix, slim_pix *inout_element_pix)
{
	slim_pix element_pix, parent_frameset_pix, frameset_pix;
	TEditorItem_Element *element;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, slim_nil, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	if (TPageEditor_ElementBindType(self, in_parent_element_pix) != SLIM_EDITOR_BIND_FRAMESET)
		return slim_true;
	element_pix = *inout_element_pix;
	element = TPageEditor_LocateItem(self, in_parent_element_pix);
	parent_frameset_pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_parent_element_pix);
	frameset_pix = TPageEditor_AddFrameSet(self, parent_frameset_pix, slim_pix_nil, in_page_frameset_pix);
	if (frameset_pix == slim_pix_nil)
		return slim_false;
	element = TPageEditor_LocateItem(self, element_pix);
	element->fBindType = SLIM_EDITOR_BIND_FRAMESET;
	element->fBox = frameset_pix;
	TPageEditor_UnlocateItem(self, element_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendFrameElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   slim_pix in_page_frame_pix, slim_pix *inout_element_pix)
{
	slim_pix element_pix, parent_frameset_pix, frame_pix;
	TEditorItem_Element *element;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, slim_nil, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	if (TPageEditor_ElementBindType(self, in_parent_element_pix) != SLIM_EDITOR_BIND_FRAMESET)
		return slim_true;
	element_pix = *inout_element_pix;
	element = TPageEditor_LocateItem(self, in_parent_element_pix);
	parent_frameset_pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_parent_element_pix);
	frame_pix = TPageEditor_AddFrame(self, parent_frameset_pix, slim_pix_nil, in_page_frame_pix);
	if (frame_pix == slim_pix_nil)
		return slim_false;
	element = TPageEditor_LocateItem(self, element_pix);
	element->fBindType = SLIM_EDITOR_BIND_FRAME;
	element->fBox = frame_pix;
	TPageEditor_UnlocateItem(self, element_pix);
	return slim_true;
}

static slim_bool
TPageEditor_CheckNeedAllocSplitPane(TPageEditor *self, slim_pix in_page_frame_pix,
									TPageFrameBase *in_page_frame)
{
	TPageDepot *depot;
	TPageFrameSet *page_frameset;
	TPageFrameBase *page_frame;
	TBrowserPane *pane;
	slim_int i, num;
	slim_pix pix;
	slim_bool br = slim_false;

	depot = TPageEditor_PageDepot(self);
	if (in_page_frame->fBrowserPane != slim_nil)
		return slim_false;

	pix = TPageDepot_ParentItem(depot, in_page_frame_pix);
	page_frameset = TPageDepot_LocateItem(depot, pix);
	pane = page_frameset->fBrowserPane;
	num = page_frameset->fInfo.fRows * page_frameset->fInfo.fCols;
	TPageDepot_UnlocateItem(depot, pix);
	if (pane == slim_nil)
		return slim_false;

	pix = TPageDepot_FirstChild(depot, pix);
	for (i = 0; pix != in_page_frame_pix; pix = TPageDepot_NextItem(depot, pix)) {
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS		
		if (!pix)
			return slim_false;
#endif
		page_frame = TPageDepot_LocateItem(depot, pix);
		if (!(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME)) {
			i++;
			if (i >= num || page_frame->fBrowserPane == slim_nil)
				br = slim_true;
		}
		TPageDepot_UnlocateItem(depot, pix);
		if (br)
			return slim_false;
	}
	return slim_true;
}

slim_bool
TPageEditor_RequestFrame(TPageEditor *self, slim_pix in_page_frame_pix)
{
	TPageFrame *page_frame;
	TBrowserPane *frame_pane;
	TFixedString frame_name;
	TURLString source_url;
	TContent cont;
	TContentRequest req;
	slim_int err, req_flag, chset;
	slim_int margin_width, margin_height, scrolling;

	if (in_page_frame_pix == slim_pix_nil)
		return slim_false;

	page_frame = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_frame_pix);
	frame_pane = page_frame->fBrowserPane;
	frame_name = page_frame->fFrameName;
	source_url = page_frame->fSourceURL;
	margin_width = page_frame->fMarginWidth;
	margin_height = page_frame->fMarginHeight;
	scrolling = page_frame->fScrolling;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_frame_pix);

	chset = TBrowserPane_InternalCharSet(self->fPane);
	SLIM_ASSERT(chset >= 0);
	SLIM_ASSERT(chset == SLIM_CHARSET_UTF_8 || CharSetInfo_GetLangSet(chset) != SLIM_I18N_LANGSET_UNIVERSAL);

	/* too many frames or number of frames are exceed rows * cols */
	if (frame_pane == slim_nil)
		return slim_true;

	if (frame_pane->fNameStr) {
		TFixedString_Delete(frame_pane->fNameStr);
		frame_pane->fNameStr = slim_nil;
	}
	if (frame_name != slim_nil) {
		frame_pane->fNameStr = FixedString_NewFS(frame_name);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (frame_pane->fNameStr == slim_nil)
			return slim_false;
#endif
	}

	if (frame_pane->fSourceURL) {
		TURLString_Delete(frame_pane->fSourceURL);
		frame_pane->fSourceURL = slim_nil;
	}
	if (source_url != slim_nil) {
		frame_pane->fSourceURL = URLString_NewUS(source_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (frame_pane->fSourceURL == slim_nil)
			return slim_false;
#endif
	}

	cont = self->fPane->fContent;
	req_flag = TBrowserPane_CacheMode(self->fPane);
	req_flag |= (SLIM_CONTENT_BY_FRAME | (TContent_By(cont) & SLIM_CONTENT_BY_HISTORY));

	err = (*self->fPane->fClass->fRequestFrameProc)(
		self->fPane, frame_pane, req_flag, source_url, chset,
		margin_width, margin_height, scrolling);

	if (err == SLIM_E_NOTFOUND) {
		TBrowserPane_SetMarginAndScrolling(frame_pane, margin_width, margin_height, scrolling);
		if (source_url != slim_nil) {
			/* inherit root document cache control flags */
			err = TContentRequest_I18NInitializeUS(
				&req, &self->fPane->fClass->fBrowser->fContentClass, req_flag,
				SLIM_CONTENT_METHOD_GET, TContent_URL(cont), source_url, chset, cont);
			if (err == SLIM_E_OK) {
				TBrowserPane_SetLocation(frame_pane, self->fPane, &req);
				TContentRequest_Finalize(&req);
			}
		}
	}
	if (err == SLIM_E_NOMEM)
		return slim_false;
	if (err != SLIM_E_OK) {
		/* src="" or some error */
		if(!TBrowserPane_OpenBlankPage(frame_pane, source_url, SLIM_CONTENT_BY_FRAME))
			return slim_false;
		frame_pane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
	}

	return slim_true;
}

slim_bool
TPageEditor_FormatFrameSet(TPageEditor *self)
{
	TPageDepot *depot;
	TTreeTraverse trav;
	TPageFrameBase *page_frame;
	TBrowserPane *pane;
	TEditorItem *item;
	slim_pix frameset_element_pix, root_frameset_pix, page_frameset_pix, pix;
	slim_int dir, err;
	slim_bool is_frameset, ok = slim_true;

	depot = TPageEditor_PageDepot(self);

	/* inhibit format frameset until pagemaker done */
	if (self->fEditorFlag & SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET)
		return slim_true;

	if (self->fElementRoot == slim_pix_nil)
		return slim_true;
	frameset_element_pix = TPageEditor_FirstChild(self, self->fElementRoot);
	if (frameset_element_pix == slim_pix_nil)
		return slim_true;
	root_frameset_pix = TPageEditor_ElementBoxPix(self, frameset_element_pix);
	if ((root_frameset_pix == slim_pix_nil) || (TPageEditor_ItemTypeID(self, root_frameset_pix) != SLIM_EDITOR_TYPEID_FRAMESET))
		return slim_true;
	item = TPageEditor_LockItem(self, root_frameset_pix);
	page_frameset_pix = item->uFrameSet.fPageFrameSet;
	TPageEditor_UnlockItem(self, root_frameset_pix);

	/* step 1: reserve reusable frames */
	TTreeTraverse_Initialize(&trav, page_frameset_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, page_frameset_pix, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, &depot->fTree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_frame = TPageDepot_LocateItem(depot, pix);
			if (pix == page_frameset_pix) {
				SLIM_ASSERT(page_frame->fBrowserPane != slim_nil);
				page_frame->fBrowserPane->fPaneFlag |= SLIM_PANE_FRAMESET_ROOT;
			} else if (!(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_INHIBIT_CREATE)) {
				page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_INHIBIT_CREATE;
				if (!(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET)) {
					if (page_frame->fBrowserPane != slim_nil) {
						page_frame->fBrowserPane->fPageFramePix = slim_pix_nil;/*The next step will update page_frame->fBrowserPane*/
					}
					page_frame->fBrowserPane = TBrowserPane_FindReusableChildPane(self->fPane, pix);
					if (page_frame->fBrowserPane != slim_nil) {
						page_frame->fBrowserPane->fPageFramePix = pix;
						page_frame->fBrowserPane->fFramePix = page_frame->fOutlinePix;
					}
				}
			}
			TPageDepot_UnlocateItem(depot, pix);
		}
	}

	/* step 2: allocate new panes and make FrameSetInfo */
	TTreeTraverse_Initialize(&trav, page_frameset_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, page_frameset_pix, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, &depot->fTree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_frame = TPageDepot_LockItem(depot, pix);
			if (TPageEditor_CheckNeedAllocSplitPane(self, pix, page_frame)) {
				is_frameset = (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET);
				if (page_frame->fBrowserPane != slim_nil) {
					page_frame->fBrowserPane->fPageFramePix = slim_pix_nil;/*The next step will update page_frame->fBrowserPane*/
				}
				err = TBrowserPane_NewSplitPane(self->fPane, is_frameset, &page_frame->fBrowserPane);
				if (err == SLIM_E_NOMEM) {
					ok = slim_false;
				} else if (err == SLIM_E_OK) {
					SLIM_ASSERT(page_frame->fBrowserPane != slim_nil);
					page_frame->fBrowserPane->fPageFramePix = pix;
					page_frame->fBrowserPane->fFramePix = page_frame->fOutlinePix;
					if (is_frameset)
						page_frame->fBrowserPane->fPaneFlag |= SLIM_PANE_FRAMESET_NEST;
				}
			}
			if (ok && (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET)) {
				if (!TPageEditor_MakeFrameInfo(self, pix)) {
					TPageDepot_UnlockItem(depot, pix);
					ok = slim_false;
					goto error_exit;
				}
			}
			pane = page_frame->fBrowserPane;
			TPageDepot_UnlockItem(depot, pix);
			if (!ok)
				goto error_exit;
			if (pane == slim_nil)
				TTreeTraverse_SkipDescendants(&trav);
		}
	}

	/* step 3: apply FrameSetSchema */
	TTreeTraverse_Initialize(&trav, page_frameset_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, page_frameset_pix, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, &depot->fTree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_frame = TPageDepot_LockItem(depot, pix);
			pane = page_frame->fBrowserPane;
			if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET) && pane != slim_nil) {
				err = TBrowserPane_ApplyFrameSetSchema(self->fPane, pix);
				if (err == SLIM_E_NOMEM)
					ok = slim_false;
			}
			TPageDepot_UnlockItem(depot, pix);
			if (!ok)
				goto error_exit;
			if (pane == slim_nil || !(pane->fPaneFlag & SLIM_PANE_FRAMESETSCHEMA_APPLIED))
				TTreeTraverse_SkipDescendants(&trav);
		}
	}

	/* step 4: request frame contents */
	TTreeTraverse_Initialize(&trav, page_frameset_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, page_frameset_pix, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, &depot->fTree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_frame = TPageDepot_LockItem(depot, pix);
			pane = page_frame->fBrowserPane;
			if (pane != slim_nil && !(pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				if (!(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET)) {
					ok = TPageEditor_RequestFrame(self, pix);
				} else if (TContent_By(self->fPane->fContent) & SLIM_CONTENT_BY_HISTORY) {
					TBrowserHistory_SetFramePanes(TBrowserPane_History(self->fPane), pane);
				}
			}
			TPageDepot_UnlockItem(depot, pix);
			if (!ok)
				goto error_exit;
			if (pane == slim_nil || !(pane->fPaneFlag & SLIM_PANE_FRAMESETSCHEMA_APPLIED))
				TTreeTraverse_SkipDescendants(&trav);
		}
	}
error_exit:
	TBrowserPane_CleanUpFrameSet(self->fPane);
	return ok;
}

static slim_bool
TPageEditor_AppendIFrameX(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline_pix,
						  slim_pix in_page_frame_pix)
{
	slim_pix iframe_pix;
	TEditorItem_Inline *inline_item;

	/* make editor iframe */
	iframe_pix = TPageEditor_AddIFrame(self, in_para_pix, in_before_this, in_inline_pix, in_page_frame_pix);
	if (iframe_pix == slim_pix_nil)
		return slim_false;
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	inline_item->fParagraphItem = iframe_pix;
	TPageEditor_UnlocateItem(self, in_inline_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendIFrame(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
						 slim_pix in_element_pix, slim_pix in_page_frame_pix, slim_int in_box_type)
{
	slim_pix para_pix, parent_inline_pix, inline_pix, next_inline_pix, next_paraitem_pix;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &parent_inline_pix, &next_inline_pix, &next_paraitem_pix))
		return slim_false;
	relative = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE);
	if (relative) {
		inline_pix = TPageEditor_AddRelativeInline(self, parent_inline_pix, next_inline_pix);
	} else {
		inline_pix = TPageEditor_AddInline(self, parent_inline_pix, next_inline_pix);
	}
	if (inline_pix == slim_pix_nil)
		return slim_false;
	
	TPageEditor_BindElementAndInline(self, in_element_pix, SLIM_EDITOR_BIND_IFRAME, inline_pix);

	if (!TPageEditor_AppendIFrameX(self, para_pix, next_paraitem_pix, inline_pix, in_page_frame_pix))
		return slim_false;

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	if (!TPageEditor_Compute0IFrameInlineStyle(self, in_element_pix))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendBlockIFrame(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							  slim_pix in_element_pix, slim_pix in_page_frame_pix,
							  slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix block_pix, para_pix, parent_inline_pix, inline_pix;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis before_info;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATIFRAME:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
											 in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	default:
		block_pix = TPageEditor_AppendBlockX(self, in_parent_element_pix, in_before_info, in_element_pix,
											 in_box_type, in_bind_type);
		break;
	}
	if (block_pix == slim_pix_nil)
		return slim_false;

	if ((in_box_type & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_LISTITEM) {
		/* replaced element does not have a marker */
		block = TPageEditor_LocateItem(self, block_pix);
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_LISTITEM;
		TPageEditor_UnlocateItem(self, block_pix);
	}

	TEditorBeforeThis_Initialize(&before_info);
	if (!TPageEditor_PrepareAppendInline(self, in_element_pix, &before_info, &para_pix, &parent_inline_pix, slim_nil, slim_nil))
		return slim_false;
	inline_pix = TPageEditor_AddInline(self, parent_inline_pix, slim_pix_nil);
	if (inline_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_BindElementAndInline(self, in_element_pix, in_bind_type, inline_pix);

	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
	TPageEditor_UnlocateItem(self, para_pix);

	if (!TPageEditor_AppendIFrameX(self, para_pix, slim_pix_nil, inline_pix, in_page_frame_pix))
		return slim_false;
	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0IFrameInlineStyle(self, in_element_pix))
		return slim_false;
	if (in_bind_type != SLIM_EDITOR_BIND_BLOCKIFRAME)
		TPageEditor_DetermineRootBlockPosition(self, block_pix);

	return slim_true;
}

slim_bool
TPageEditor_AppendIFrameElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								TElementStyle *in_style, slim_pix in_page_frame_pix, slim_pix *inout_element_pix)
{
	slim_pix element_pix;
	slim_int box_type;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	if (!TPageDepot_CreateIFrame(depot, in_page_frame_pix, in_style))
		return slim_false;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		TPageDepot_HidePageFrame(depot, in_page_frame_pix);
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendIFrame(self, in_parent_element_pix, in_before_info,
					element_pix, in_page_frame_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendBlockIFrame(self, in_parent_element_pix, in_before_info, element_pix,
			in_page_frame_pix, box_type, SLIM_EDITOR_BIND_FLOATIFRAME))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockIFrame(self, in_parent_element_pix, in_before_info, element_pix,
			in_page_frame_pix, box_type, SLIM_EDITOR_BIND_ABSOLUTEIFRAME))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockIFrame(self, in_parent_element_pix, in_before_info, element_pix,
			in_page_frame_pix, box_type, SLIM_EDITOR_BIND_BLOCKIFRAME))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		TPageDepot_HidePageFrame(depot, in_page_frame_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

slim_bool
TPageEditor_AppendPseudoFrameElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
									TElementStyle *in_style, slim_pix in_page_frame_pix, slim_pix *inout_element_pix)
{
	TEditorBeforeThis bt;
	slim_pix tcell_element_pix, element_pix;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	tcell_element_pix = TPageEditor_FindPseudoFrameCellElement(self, in_parent_element_pix, in_page_frame_pix);
	if (tcell_element_pix == slim_pix_nil)
		return slim_true;

	if (!TPageDepot_CreateIFrame(depot, in_page_frame_pix, in_style))
		return slim_false;

	if (!TPageEditor_AddElement(self, tcell_element_pix, slim_pix_nil /* Ugh!: */, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, tcell_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		TPageDepot_HidePageFrame(depot, in_page_frame_pix);
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	/* Ugh!: */
	bt = *in_before_info;
	bt.fElementPix = slim_pix_nil;

	if (!TPageEditor_AppendIFrame(self, tcell_element_pix, &bt, element_pix, in_page_frame_pix, SLIM_EDITOR_BOX_INLINE))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendPseudoFramesetElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
									TElementStyle *in_style, slim_pix in_page_frameset_pix, slim_pix *inout_element_pix)
{
	TEditorBeforeThis bt;
	slim_pix tcell_element_pix, element_pix;

	tcell_element_pix = TPageEditor_FindPseudoFrameCellElement(self, in_parent_element_pix, in_page_frameset_pix);
	if (tcell_element_pix == slim_pix_nil)
		return slim_true;

	if (!TPageEditor_AddElement(self, tcell_element_pix, slim_pix_nil /* Ugh!: */, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, tcell_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	/* Ugh!: */
	bt = *in_before_info;
	bt.fElementPix = slim_pix_nil;

	if (!TPageEditor_AppendTable(self, tcell_element_pix, &bt, element_pix, SLIM_EDITOR_BOX_TABLE, slim_nil))
		return slim_false;
	return slim_true;
}
