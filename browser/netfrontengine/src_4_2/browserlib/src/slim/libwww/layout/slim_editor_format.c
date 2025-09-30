/*
	slim_editor_format.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

static void TPageEditor_CleanUpTableBuffer(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state);

static void
TPageEditor_EnterFormatContext(TPageEditor *self, slim_pix in_context_pix, TEditorItem_Context *in_context)
{
	SLIM_ASSERT(self->fFormattingContext == slim_pix_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_context_pix) == SLIM_EDITOR_TYPEID_CONTEXT);
	slim_memcpy(&self->fFormatCtx, &in_context->fFormatCtx, sizeof(TEditorFormatCtx));
	self->fFormattingContext = in_context_pix;
}

static void
TPageEditor_LeaveFormatContext(TPageEditor *self, slim_pix in_context_pix, TEditorItem_Context *in_context)
{
	SLIM_ASSERT(self->fFormattingContext == in_context_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_context_pix) == SLIM_EDITOR_TYPEID_CONTEXT);
	slim_memcpy(&in_context->fFormatCtx, &self->fFormatCtx, sizeof(TEditorFormatCtx));
#ifdef SLIM_CONFIG_REDUCE_MEMSET
	self->fFormatCtx.fFormatFlag = SLIM_FLAG_NONE;
	self->fFormatCtx.fAppendedFormatTrav.fPix = slim_pix_nil;
	self->fFormatCtx.fNextPixInParagraph = slim_pix_nil;
	self->fFormatCtx.fParaFormatProgress.fParaFormatProgressFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_USE_BIDI
	self->fFormatCtx.fParaFormatProgress.fBiDiContext = slim_nil;
#endif
	self->fFormatCtx.fTopTablePix = slim_pix_nil;
	self->fFormatCtx.fMeasureTableTrav.fPix = slim_pix_nil;
	self->fFormatCtx.fClmnRndrngWidthCheckedFbPix = slim_pix_nil;
#else
	slim_memset(&self->fFormatCtx, 0, sizeof(TEditorFormatCtx));
#endif
	self->fFormattingContext = slim_pix_nil;
}

static void
TPageEditor_CheckDelayedFormat(TPageEditor *self, slim_pix in_block_pix)
{
	TEditorItem_DelayedFormatMark *dfmark;
	TEditorItem_Context *context;
	TEditorItem_FloatBase *fb;
	slim_pix pix;

	pix = TPageEditor_FirstChild(self, in_block_pix);
	while (pix != slim_pix_nil) {
		if (TPageEditor_ItemTypeID(self, pix) != SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK)
			break;
		dfmark = TPageEditor_LocateItem(self, pix);
		SLIM_ASSERT(dfmark->fContext != slim_pix_nil);
		context = TPageEditor_LocateItem(self, dfmark->fContext);
		SLIM_ASSERT(context->fFloatBase != slim_pix_nil);
		fb = TPageEditor_LocateItem(self, context->fFloatBase);
		SLIM_ASSERT(SLIM_EDITOR_FLOATBASE_ISABSOLUTE(fb));
		if (fb->fFlag & SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT) {
			context->fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_NEEDREFORMAT;
		}
		TPageEditor_UnlocateItem(self, context->fFloatBase);
		TPageEditor_UnlocateItem(self, dfmark->fContext);
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_NextItem(self, pix);
	}
}

static void
TPageEditor_PrepareScrollSize(TPageEditor *self, slim_pix in_scroll_pix,
							  slim_bool *inout_need_start_marquee)
{
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	slim_pix block_pix;

	block_pix = TPageEditor_FirstChild(self, in_scroll_pix);
	if (block_pix == slim_pix_nil)
		return;
	block_pix = TPageEditor_FirstChild(self, block_pix);
	if (block_pix == slim_pix_nil)
		return;

	item = TPageEditor_LocateItem(self, in_scroll_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	item->uScroll.fScrollRect.fWidth = block->fRect.fWidth;
	item->uScroll.fScrollRect.fHeight = block->fRect.fHeight;
	if (block->fInfoEx != slim_pix_nil) {
		block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
		item->uScroll.fScrollRect.fWidth += block_info_ex->fOverhangWidth;
		item->uScroll.fScrollRect.fHeight += block_info_ex->fOverhangHeight;
		if (item->uScroll.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE) {
			item->uMarquee.fUnderhangWidth = block_info_ex->fUnderhangWidth;
			item->uMarquee.fUnderhangHeight = block_info_ex->fUnderhangHeight;
		}
		TPageEditor_UnlocateItem(self, block->fInfoEx);
	} else if (item->uScroll.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE) {
		item->uMarquee.fUnderhangWidth = 0;
		item->uMarquee.fUnderhangHeight = 0;
	}
	TPageEditor_UnlocateItem(self, block_pix);
	if (item->uMarquee.fScrollFlag & SLIM_EDITOR_SCROLL_NEED_START_MARQUEE) {
		SLIM_ASSERT(item->uScroll.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE);
		*inout_need_start_marquee = slim_true;
	}
	TPageEditor_UnlocateItem(self, in_scroll_pix);
}

static void
TPageEditor_UpdateScrollSizeX(TPageEditor *self, slim_pix in_scroll_pix, slim_pix in_block_pix,
							  slim_int in_left, slim_int in_top, slim_int in_right, slim_int in_bottom)
{
	TPageLayout *layout;
	TEditorItem *item = slim_nil;
	slim_int trans_flag, l, t, r, b;
	slim_bool is_marquee = slim_false;

	layout = self->fPageLayout;
	r = in_right;
	b = in_bottom;
	trans_flag = TPageEditor_TransCoordToScroll(self, in_block_pix, &r, &b);
	l = in_left + (r - in_right);
	t = in_top + (b - in_bottom);
	if (in_scroll_pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, in_scroll_pix);
		if (item->uScroll.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE) {
			is_marquee = slim_true;
		}
	}
	if (trans_flag & SLIM_EDITOR_TRANSCOORD_INFIXED) {
		SLIM_ASSERT(in_scroll_pix == slim_pix_nil);
		if (layout->fViewPortWidth < r || layout->fRootBlockWidth < r)
			r = SLIM_MIN(layout->fViewPortWidth, layout->fRootBlockWidth);
		if (layout->fViewPortHeight < b || layout->fRootBlockHeight < b)
			b = SLIM_MIN(layout->fViewPortHeight, layout->fRootBlockHeight);
	} else if (TBrowserPane_ClipCanvasWidth(self->fPane)) {
		if (in_scroll_pix == slim_pix_nil) {
			r = SLIM_MIN(r, layout->fRootBlockWidth);
		} else if (!is_marquee) {
			r = SLIM_MIN(r, item->uScroll.fClientRect.fWidth);
		}
	}
	if (in_scroll_pix == slim_pix_nil) {
		if (layout->fDocumentWidth < r)
			layout->fDocumentWidth = r;
		if (layout->fDocumentHeight < b)
			layout->fDocumentHeight = b;
	} else {
		if (item->uScroll.fScrollRect.fWidth < r)
			item->uScroll.fScrollRect.fWidth = r;
		if (item->uScroll.fScrollRect.fHeight < b)
			item->uScroll.fScrollRect.fHeight = b;
		if (is_marquee) {
			if (item->uMarquee.fUnderhangWidth < -l)
				item->uMarquee.fUnderhangWidth = -l;
			if (item->uMarquee.fUnderhangHeight < -t)
				item->uMarquee.fUnderhangHeight = -t;
		}
		TPageEditor_UnlocateItem(self, in_scroll_pix);
	}

	/* SLIM_DP(("x=%d, y=%d", x, y)); */
}

static void
TPageEditor_UpdateScrollSize(TPageEditor *self, slim_pix in_scroll_pix, slim_bool in_all)
{
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	TTreeTraverse trav;
	slim_pix pix, block_pix, inline_pix, scroll_pix;
	slim_int dir, l, t, r, b;

	TTreeTraverse_Initialize(&trav, self->fContextRoot, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, self->fContextRoot, SLIM_UP))
			return;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			inline_pix = slim_pix_nil;
			item = TPageEditor_LocateItem(self, pix);

			/* checks display: none; */
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
			case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
			case SLIM_EDITOR_TYPEID_INLINECONTEXT:
				if (TPageEditor_IsDisplayNone(self, item->uContextBase.fElementPix)) {
					/* skip */
					TPageEditor_UnlocateItem(self, pix);
					continue;
				}
				break;
			default:
				break;
			}

			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
				SLIM_ASSERT(item->uContext.fFloatBase != slim_pix_nil);
				block_pix = TPageEditor_FirstChild(self, item->uContext.fFloatBase);
				scroll_pix = item->uContext.fScrollPix;
				break;
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				SLIM_ASSERT(item->uFloatContext.fFloatBase != slim_pix_nil);
				block_pix = TPageEditor_FirstChild(self, item->uFloatContext.fFloatBase);
				scroll_pix = item->uFloatContext.fScrollPix;
				break;
			case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
				block_pix = item->uBlockContext.fBlockPix;
				scroll_pix = item->uBlockContext.fScrollPix;
				break;
			case SLIM_EDITOR_TYPEID_INLINECONTEXT:
				block_pix = item->uInlineContext.fBlockPix;
				scroll_pix = item->uInlineContext.fScrollPix;
				inline_pix = item->uInlineContext.fInlinePix;
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				TTreeTraverse_SkipDescendants(&trav);
				/* fall through */
			default:
				block_pix = scroll_pix = slim_pix_nil;
				break;
			}

			if ((in_all || in_scroll_pix == scroll_pix) && block_pix != slim_pix_nil) {
				if (inline_pix != slim_pix_nil) {
					TPageEditor_InlineRelativeOffsetToParagraph(self, inline_pix, &l, &t);
					l += item->uInlineContext.fBoundRect.fX;
					t += item->uInlineContext.fBoundRect.fY;
					r = l + item->uInlineContext.fBoundRect.fWidth;
					b = t + item->uInlineContext.fBoundRect.fHeight;
				} else {
					block = TPageEditor_LocateItem(self, block_pix);
					SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
					r = block->fRect.fWidth;
					b = block->fRect.fHeight;
					if (block->fInfoEx == slim_pix_nil) {
						l = t = 0;
					} else {
						block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
						r += block_info_ex->fOverhangWidth;
						b += block_info_ex->fOverhangHeight;
						l = -block_info_ex->fUnderhangWidth;
						t = -block_info_ex->fUnderhangHeight;
						TPageEditor_UnlocateItem(self, block->fInfoEx);
					}
					TPageEditor_UnlocateItem(self, block_pix);
				}
				TPageEditor_UpdateScrollSizeX(self, scroll_pix, block_pix, l, t, r, b);
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}
}

slim_bool
TPageEditor_UpdateDocumentSize(TPageEditor *self)
{
	TPageLayout *layout;
	TScrollTreeTraverse scroll_trav;
	slim_pix pix, page_marquee_pix;
	TEditorItem *item;
	slim_int old_w, old_h;
	slim_bool need_start_marquees = slim_false, size_changed;

	layout = self->fPageLayout;
	old_w = layout->fDocumentWidth;
	old_h = layout->fDocumentHeight;
	layout->fDocumentWidth = 0;
	layout->fDocumentHeight = 0;

	TScrollTreeTraverse_Initialize(&scroll_trav);
	for (;;) {
		if (TPageEditor_TraverseScrollTree(self, &scroll_trav, &pix))
			break;
		if (pix != slim_pix_nil) {	/* (pix == slim_pix_nil) => viewport */
			TPageEditor_PrepareScrollSize(self, pix, &need_start_marquees);
		}
	}

	TPageEditor_UpdateScrollSize(self, slim_pix_nil, slim_true);

	if (need_start_marquees) {
		TScrollTreeTraverse_Initialize(&scroll_trav);
		for (;;) {
			if (TPageEditor_TraverseScrollTree(self, &scroll_trav, &pix))
				break;
			if (pix != slim_pix_nil) {	/* (pix == slim_pix_nil) => viewport */
				page_marquee_pix = slim_pix_nil;
				item = TPageEditor_LocateItem(self, pix);
				if (item->uScroll.fScrollFlag & SLIM_EDITOR_SCROLL_NEED_START_MARQUEE) {
					SLIM_ASSERT(item->uScroll.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE);
					item->uScroll.fScrollFlag &= ~SLIM_EDITOR_SCROLL_NEED_START_MARQUEE;
					page_marquee_pix = item->uMarquee.fPageMarquee;
				}
				TPageEditor_UnlocateItem(self, pix);
				if (page_marquee_pix != slim_pix_nil) {
					TPageDepot_StartMarquee(TPageEditor_PageDepot(self), page_marquee_pix, SLIM_PAGEMARQUEE_REASON_FORMAT);
				}
			}
		}
	}

	if (layout->fFlag & SLIM_LAYOUT_NEED_NOTIFY_DOCSIZE) {
		layout->fFlag &= ~SLIM_LAYOUT_NEED_NOTIFY_DOCSIZE;
		size_changed = slim_true;
	} else {
		size_changed = (old_h != layout->fDocumentHeight || old_w != layout->fDocumentWidth);
	}
	if (size_changed) {
		TPageLayout_NotifyFrameSizeChanged(layout);
	}
	return size_changed;
}

slim_bool
TPageEditor_UpdateElementScrollSize(TPageEditor *self, slim_pix in_element_pix)
{
	TPageLayout *layout;
	slim_pix box_pix, scroll_pix, page_marquee_pix;
	TEditorItem *item;
	slim_int old_w, old_h;
	slim_bool need_start_marquees = slim_false, size_changed;

	layout = self->fPageLayout;
	old_w = layout->fDocumentWidth;
	old_h = layout->fDocumentHeight;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (box_pix == slim_pix_nil)
		return slim_false;
	item = TPageEditor_LocateItem(self, box_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
		(item->uBlock.fBlockType == SLIM_EDITOR_BOX_MCELL ||
		 item->uBlock.fBlockType == SLIM_EDITOR_BOX_SCELL)) {
		TPageEditor_UnlocateItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);	/* floatbase */
		box_pix = TPageEditor_ParentItem(self, box_pix);	/* scroll/marquee */
		item = TPageEditor_LocateItem(self, box_pix);
		scroll_pix = item->uScroll.fParentScroll;
	} else {
		scroll_pix = TPageEditor_ParentScroll(self, box_pix);
	}
	TPageEditor_UnlocateItem(self, box_pix);

	if (scroll_pix == slim_pix_nil) {
		layout->fDocumentWidth = 0;
		layout->fDocumentHeight = 0;
	} else {
		TPageEditor_PrepareScrollSize(self, scroll_pix, &need_start_marquees);
	}

	TPageEditor_UpdateScrollSize(self, scroll_pix, slim_false);

	if (scroll_pix != slim_pix_nil) {
		page_marquee_pix = slim_pix_nil;
		item = TPageEditor_LocateItem(self, scroll_pix);
		if (item->uScroll.fScrollFlag & SLIM_EDITOR_SCROLL_NEED_START_MARQUEE) {
			SLIM_ASSERT(item->uScroll.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE);
			item->uScroll.fScrollFlag &= ~SLIM_EDITOR_SCROLL_NEED_START_MARQUEE;
			page_marquee_pix = item->uMarquee.fPageMarquee;
		}
		TPageEditor_UnlocateItem(self, scroll_pix);
		if (page_marquee_pix != slim_pix_nil) {
			TPageDepot_StartMarquee(TPageEditor_PageDepot(self), page_marquee_pix, SLIM_PAGEMARQUEE_REASON_FORMAT);
		}
	}

	size_changed = (old_h != layout->fDocumentHeight || old_w != layout->fDocumentWidth);
	if (size_changed) {
		TPageLayout_NotifyFrameSizeChanged(layout);
	}
	return size_changed;
}

slim_bool
TPageEditor_AdjustDisplayPosition(TPageEditor *self, slim_int in_left, slim_int in_top)
{
	TPageLayout *layout;
	slim_int w, h;

	layout = self->fPageLayout;
	w = TPageLayout_ContentWidth(layout);
	h = TPageLayout_ContentHeight(layout);
	if (in_left + w > layout->fDocumentWidth) {
		in_left = layout->fDocumentWidth - w;
		if (in_left < 0)
			in_left = 0;
	}
	if (in_top + h > layout->fDocumentHeight) {
		in_top = layout->fDocumentHeight - h;
		if (in_top < 0)
			in_top = 0;
	}
	if (layout->fDisplayLeft == in_left && layout->fDisplayTop == in_top)
		return slim_false;
	layout->fDisplayLeft = in_left;
	layout->fDisplayTop = in_top;
	return slim_true;
}

slim_bool
TPageEditor_FormatAll(TPageEditor *self, TEditorFormatState *in_state)
{
	slim_bool ok = slim_true;

	if (self->fContextRoot != slim_pix_nil) {
		switch (TPageEditor_ItemTypeID(self, self->fContextRoot)) {
		case SLIM_EDITOR_TYPEID_CONTEXT:
			ok = TPageEditor_FormatContext(self, self->fContextRoot, in_state);
			break;
		default:
			break;
		}
	}
	if (self->fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE)
		self->fPageLayout->fFlag &= ~SLIM_LAYOUT_EDITORFORMAT_BUSY;
	return ok;
}

slim_bool
TPageEditor_FormatElement(TPageEditor *self, slim_pix in_element_pix, TEditorFormatState *in_state)
{
	TTreeTraverse trav;
	TEditorItem *item;
	slim_int dir, type;
	slim_pix root_pix, element_pix, box_pix, pix;
#ifdef SLIM_CONFIG_DEBUG
	slim_bool loop = slim_false;
#endif

	root_pix = TPageEditor_Root(self);
	element_pix = in_element_pix;
	box_pix = slim_pix_nil;
	while (element_pix != slim_pix_nil && element_pix != root_pix) {
		pix = TPageEditor_ElementBoxPix(self, element_pix);
		if (pix != slim_pix_nil) {
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
				item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FORMATTED) {
				SLIM_ASSERT(!loop);
				item->uBlock.fBlockFlag &= ~SLIM_EDITOR_BLOCK_FORMATTED;
			}
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE)
				box_pix = item->uInline.fParagraphItem;
			else
				box_pix = pix;
			TPageEditor_UnlocateItem(self, pix);
		}
		if (box_pix != slim_pix_nil)
			break;
		element_pix = TPageEditor_ParentItem(self, element_pix);
#ifdef SLIM_CONFIG_DEBUG
		loop = slim_true;
#endif
	}
	while (box_pix != slim_pix_nil) {
		switch(TPageEditor_ItemTypeID(self, box_pix)) {
		case SLIM_EDITOR_TYPEID_CONTEXT:
			TTreeTraverse_Initialize(&trav, box_pix, SLIM_DOWN);
			for (;;) {
				if (TTreeTraverse_Visited(&trav, box_pix, SLIM_UP))
					break;
				TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
				if (dir == SLIM_UP)
					continue;
				type = TPageEditor_ItemTypeID(self, pix);
				if (type == SLIM_EDITOR_TYPEID_FLOATBASE) {
					TTreeTraverse_SkipDescendants(&trav);
					continue;
				}
				if (type != SLIM_EDITOR_TYPEID_CONTEXT) {
					SLIM_ASSERT(type == SLIM_EDITOR_TYPEID_FLOATCONTEXT
						|| type == SLIM_EDITOR_TYPEID_BLOCKCONTEXT
						|| type == SLIM_EDITOR_TYPEID_INLINECONTEXT);
					continue;
				}
				item = TPageEditor_LocateItem(self, pix);
				item->uContext.fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_NEEDREFORMAT;
				TPageEditor_UnlocateItem(self, pix);
				self->fPageLayout->fFlag |= SLIM_LAYOUT_EDITORFORMAT_BUSY;
			}
			return slim_true;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			item = TPageEditor_LocateItem(self, box_pix);
			item->uFloatBase.fFlag &= ~(SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE|SLIM_EDITOR_FLOATBASE_FORMAT_DONE);
			TPageEditor_UnlocateItem(self, box_pix);
			break;
		}
		box_pix = TPageEditor_ParentItem(self, box_pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_FormatContext(TPageEditor *self, slim_pix in_context_pix, TEditorFormatState *in_state)
{
	TPageDepot *depot;
	TPageLayout *layout;
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir, left, top, type;
	slim_bool result;

	if (in_context_pix == slim_pix_nil)
		return slim_true;
	if (in_state->fMode == SLIM_EDITOR_FORMAT_APPENDED)
		return slim_true;
	
	layout = self->fPageLayout;
	left = layout->fDisplayLeft;
	top = layout->fDisplayTop;
	layout->fDisplayLeft = layout->fDisplayTop = 0;	/* for resizing document containing position:fixed */

	result = slim_true;
	TTreeTraverse_Initialize(&trav, in_context_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_context_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP)
			continue;
		type = TPageEditor_ItemTypeID(self, pix);
		if (type == SLIM_EDITOR_TYPEID_FLOATBASE){
			TTreeTraverse_SkipDescendants(&trav);
			continue;
		}
		if (type != SLIM_EDITOR_TYPEID_CONTEXT){
			SLIM_ASSERT(type == SLIM_EDITOR_TYPEID_FLOATCONTEXT
				|| type == SLIM_EDITOR_TYPEID_BLOCKCONTEXT
				|| type == SLIM_EDITOR_TYPEID_INLINECONTEXT);
			continue;
		}
		if (!TPageEditor_FormatContextOne(self, pix, in_state)) {
			result = slim_false;
			break;
		}
	}

	TPageEditor_UpdateDocumentSize(self);
	TPageEditor_AdjustDisplayPosition(self, left, top);
	if (!(self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)) {
		depot = TPageEditor_PageDepot(self);
		TPageDepot_MarkEventTargetListAsDirty(depot);
		TPageDepot_CollectBlinkerRect(depot);
		TPageDepot_ClearAllMarqueeSignal(depot);
		TPageLayout_CheckDelayedScroll(layout, slim_false);
		TPageDepot_HideChildren(depot);
		TPageLayout_AdjustVScroll(layout, slim_true);
		TPageLayout_AdjustHScroll(layout, slim_true);
		TPageEditor_Draw(self, slim_nil);
		TPageLayout_ScrollDone(layout);
	}
	return result;
}

slim_bool
TPageEditor_FormatContextOne(TPageEditor *self, slim_pix in_context_pix, TEditorFormatState *in_state)
{
	TEditorItem_Context *context;
	slim_bool ok;

	if (in_context_pix == slim_pix_nil)
		return slim_true;
	context = TPageEditor_LockItem(self, in_context_pix);
	TPageEditor_EnterFormatContext(self, in_context_pix, context);
	SLIM_ASSERT(context->fFloatBase != slim_pix_nil);

	TPageEditor_AbortFormatPartial(self, &self->fFormatCtx);
	if (self->fFormatCtx.fFormatFlag & SLIM_EDITORCTX_DIRTY) {
		self->fDirtyContexts--;
		SLIM_ASSERT(self->fDirtyContexts >= 0);
	}
	self->fFormatCtx.fFormatFlag &=
		~(SLIM_EDITORCTX_DIRTY|SLIM_EDITORCTX_NEEDPARTIALFORMAT|SLIM_EDITORCTX_NEEDREFORMAT);
	self->fFormatCtx.fAppendedFormatTrav.fPix = slim_pix_nil;
	self->fFormatCtx.fSizeFixedImageMinY = SLIM_INT_MAX;

	do {
		in_state->fNeedRemand = slim_false;
		ok = TPageEditor_FormatFloatBase(self, context->fFloatBase, in_state);
	} while (ok && in_state->fNeedRemand);

	TPageEditor_LeaveFormatContext(self, in_context_pix, context);
	TPageEditor_UnlockItem(self, in_context_pix);
	return ok;
}

static void
TPageEditor_ReformatBlockColumnRendering(TPageEditor *self, slim_pix in_fb_pix, TEditorItem_Block *in_block, slim_pix in_pix)
{
	TEditorStyle_BlockEx *style_ex;
	TEditorItem_FloatBase *fb;
	slim_int para_width, type;
	slim_pix ancestor_fb_pix;

	style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
	para_width = in_block->fRect.fWidth - style_ex->fBorderWidth[SLIM_STYLE_LEFT] - style_ex->fBorderWidth[SLIM_STYLE_RIGHT]
		- style_ex->fPadding[SLIM_STYLE_LEFT] - style_ex->fPadding[SLIM_STYLE_RIGHT];
	TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	if (para_width <= self->fColumnRenderingResizedWidth)
		return;

	ancestor_fb_pix = TPageEditor_AncestorFloatBase(self, in_pix);
	for (;;) {
		fb = TPageEditor_LocateItem(self, ancestor_fb_pix);
		type = fb->fFlag & SLIM_EDITOR_FLOATBASE_TYPE_MASK;
		if (type == SLIM_EDITOR_FLOATBASE_TABLECELL || type == SLIM_EDITOR_FLOATBASE_FLOAT)
			fb->fFlag |= SLIM_EDITOR_FLOATBASE_NEEDREFORMAT;
		TPageEditor_UnlocateItem(self, ancestor_fb_pix);
		if (ancestor_fb_pix == in_fb_pix)
			break;
		ancestor_fb_pix = TPageEditor_AncestorFloatBase(self, ancestor_fb_pix);
	}
}

static slim_bool
TPageEditor_CheckSkipFormatOpenFloatBaseColumnRendering(TPageEditor *self, slim_pix in_pix, TEditorItem_FloatBase *in_fb)
{
	TEditorItem *item;
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir;

	if (!TBrowserPane_ColumnRendering(self->fPane) ||
		self->fColumnRenderingResizedWidth == -1 ||
		self->fFormattingContext != self->fContextRoot ||
		TPageEditor_PageLayout(self)->fClass->fColumnRenderingAvailWidth > 0 ||
		self->fFormatCtx.fClmnRndrngWidthCheckedFbPix != slim_pix_nil)
		return slim_true;

	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		if (dir == SLIM_DOWN) {
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!(item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH))
					TPageEditor_ReformatBlockColumnRendering(self, in_pix, &item->uBlock, pix);
				break;		
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				TTreeTraverse_SkipDescendants(&trav);
				break;
			default:
				break;
			}
		}
		TPageEditor_UnlockItem(self, pix);
	}
	if (in_fb->fFlag & SLIM_EDITOR_FLOATBASE_NEEDREFORMAT) {
		self->fFormatCtx.fClmnRndrngWidthCheckedFbPix = in_pix;
		return slim_false;
	} else {
		return slim_true;
	}
}

static slim_bool
TPageEditor_CheckSkipFormatOpenFloatBase(TPageEditor *self, slim_pix in_pix, TEditorItem_FloatBase *in_fb,
	TTreeTraverse *in_trav, TEditorFormatState *in_state)
{
	switch(in_fb->fFlag & SLIM_EDITOR_FLOATBASE_TYPE_MASK) {
	case SLIM_EDITOR_FLOATBASE_TABLECELL:
	case SLIM_EDITOR_FLOATBASE_TABLECAPTION:
		if (!(in_fb->fFlag & SLIM_EDITOR_FLOATBASE_MEASURE_LOCALDONE)) {
			TTreeTraverse_SkipDescendants(in_trav);
			return slim_true;
		}
		break;
	}
	if (self->fEditorFlag & SLIM_EDITOR_DISABLE_SKIP_REFORMAT) {
		in_fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_FORMAT_DONE;
		return slim_false;
	}
	switch(in_fb->fFlag & SLIM_EDITOR_FLOATBASE_TYPE_MASK) {
	case SLIM_EDITOR_FLOATBASE_TABLECELL:
		{
			slim_pix tcell_pix;
			TEditorItem_TCell *tcell;

			tcell_pix = TPageEditor_ParentItem(self, in_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcell_pix) == SLIM_EDITOR_TYPEID_TCELL);
			tcell = TPageEditor_LocateItem(self, tcell_pix);
			if (((in_fb->fFlag & (SLIM_EDITOR_FLOATBASE_FORMAT_DONE|SLIM_EDITOR_FLOATBASE_NEEDREFORMAT)) == SLIM_EDITOR_FLOATBASE_FORMAT_DONE) &&
				(tcell->fFormatWidth == tcell->fRect.fWidth) &&
				TPageEditor_CheckSkipFormatOpenFloatBaseColumnRendering(self, in_pix, in_fb)) {
				TPageEditor_UnlocateItem(self, tcell_pix);
				TTreeTraverse_SkipDescendants(in_trav);
				TPageEditor_CleanUpTableBuffer(self, in_pix, in_state); /* should consider about SLIM_EDITORCTX_EVENIMAGEHEIGHT */
				TBrowserPane_CompleteDeselectIFrame(self->fPane, in_pix);
				return slim_true;
			}
			tcell->fFormatWidth = tcell->fRect.fWidth;
			TPageEditor_UnlocateItem(self, tcell_pix);
			in_fb->fFlag &= ~(SLIM_EDITOR_FLOATBASE_FORMAT_DONE|SLIM_EDITOR_FLOATBASE_NEEDREFORMAT);
		}
		break;
	case SLIM_EDITOR_FLOATBASE_FLOAT:
		{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
			slim_pix floatmark_pix, block_pix, element_pix;
#else
			slim_pix floatmark_pix, parent_block_pix, block_pix, element_pix;
#endif
			TEditorItem_Block *block;
			TEditorItem_FloatMark *floatmark;
			slim_int cont_block_width, cont_block_height, bind_type;

			block_pix = TPageEditor_FirstChild(self, in_pix);
			SLIM_ASSERT(block_pix != slim_pix_nil);
			if (block_pix == slim_pix_nil) {
				return slim_false;
			}
			block = TPageEditor_LocateItem(self, block_pix);
			element_pix = block->fElement;
			TPageEditor_UnlocateItem(self, block_pix);
			bind_type = TPageEditor_ElementBindType(self, element_pix);

			cont_block_width = cont_block_height = SLIM_INT_MIN;
			switch(bind_type) {
			case SLIM_EDITOR_BIND_FLOATBLOCK:
				/* see TPageEditor_ComputeFloatBlockDimension */
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
				TPageEditor_AncestorContBlock(self, element_pix, &cont_block_width, &cont_block_height);
#else
				parent_block_pix = TPageEditor_AncestorContBlock(self, element_pix, &cont_block_width, &cont_block_height);
				SLIM_ASSERT(parent_block_pix != slim_pix_nil);
#endif
				break;
			default:
				break;
			}
			floatmark_pix = in_fb->fMark;
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatmark_pix) == SLIM_EDITOR_TYPEID_FLOATMARK);
			floatmark = TPageEditor_LocateItem(self, floatmark_pix);
			if (((in_fb->fFlag & (SLIM_EDITOR_FLOATBASE_FORMAT_DONE|SLIM_EDITOR_FLOATBASE_NEEDREFORMAT)) == SLIM_EDITOR_FLOATBASE_FORMAT_DONE) &&
				(cont_block_width != SLIM_INT_MIN) &&
				(floatmark->fContainingBlockWidth == cont_block_width) &&
				(floatmark->fContainingBlockHeight == cont_block_height) &&
				TPageEditor_CheckSkipFormatOpenFloatBaseColumnRendering(self, in_pix, in_fb)) {
				TPageEditor_UnlocateItem(self, floatmark_pix);
				TTreeTraverse_SkipDescendants(in_trav);
				TPageEditor_CleanUpTableBuffer(self, in_pix, in_state);
				TBrowserPane_CompleteDeselectIFrame(self->fPane, in_pix);
				return slim_true;
			}
			floatmark->fContainingBlockWidth = cont_block_width;
			floatmark->fContainingBlockHeight = cont_block_height;
			TPageEditor_UnlocateItem(self, floatmark_pix);
			in_fb->fFlag &= ~(SLIM_EDITOR_FLOATBASE_FORMAT_DONE|SLIM_EDITOR_FLOATBASE_NEEDREFORMAT);
		}
		break;
	}
	return slim_false;
}

static slim_bool
TPageEditor_FormatOpenFloatBase(TPageEditor *self, slim_pix in_pix, TEditorItem_FloatBase *in_fb,
		TTreeTraverse *in_trav, TEditorFormatState *in_state)
{
	slim_pix pix;
	TEditorItem_FloatBand *band;

	if (TPageEditor_CheckSkipFormatOpenFloatBase(self, in_pix, in_fb, in_trav, in_state))
		return slim_true;

	while ((pix = TPageEditor_FirstChild(self, in_fb->fFloatBand)) != TPageEditor_LastChild(self, in_fb->fFloatBand))
		TPageEditor_RemoveItem(self, pix);
	band = TPageEditor_LocateItem(self, pix);
	band->fTop = SLIM_INT_MIN;
	TPageEditor_UnlocateItem(self, pix);
	return slim_true;
}

static slim_bool
TPageEditor_CheckSkipFormatCloseFloatBase(TPageEditor *self, slim_pix in_pix, TEditorItem_FloatBase *in_fb,
	TTreeTraverse *in_trav, TEditorFormatState *in_state)
{
	switch(in_fb->fFlag & SLIM_EDITOR_FLOATBASE_TYPE_MASK) {
	case SLIM_EDITOR_FLOATBASE_TABLECELL:
		if (self->fFormatCtx.fClmnRndrngWidthCheckedFbPix == in_pix)
			self->fFormatCtx.fClmnRndrngWidthCheckedFbPix = slim_pix_nil;
	case SLIM_EDITOR_FLOATBASE_TABLECAPTION:
		if (!(in_fb->fFlag & SLIM_EDITOR_FLOATBASE_MEASURE_LOCALDONE))
			return slim_true;
		break;
	}
	if (self->fEditorFlag & SLIM_EDITOR_DISABLE_SKIP_REFORMAT) {
		in_fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_FORMAT_DONE;
		return slim_false;
	}
	switch(in_fb->fFlag & SLIM_EDITOR_FLOATBASE_TYPE_MASK) {
	case SLIM_EDITOR_FLOATBASE_TABLECELL:
		if (in_fb->fFlag & SLIM_EDITOR_FLOATBASE_FORMAT_DONE)
			return slim_true;
		if (in_fb->fFlag & SLIM_EDITOR_FLOATBASE_MEASURE_DONE)
			in_fb->fFlag |= SLIM_EDITOR_FLOATBASE_FORMAT_DONE;
		break;
	case SLIM_EDITOR_FLOATBASE_FLOAT:
		if (self->fFormatCtx.fClmnRndrngWidthCheckedFbPix == in_pix)
			self->fFormatCtx.fClmnRndrngWidthCheckedFbPix = slim_pix_nil;
		if (in_fb->fFlag & SLIM_EDITOR_FLOATBASE_FORMAT_DONE)
			return slim_true;
		if (in_fb->fFlag & SLIM_EDITOR_FLOATBASE_MEASURE_DONE)
			in_fb->fFlag |= SLIM_EDITOR_FLOATBASE_FORMAT_DONE;
		break;
	}
	return slim_false;
}

static slim_bool
TPageEditor_FormatCloseFloatBase(TPageEditor *self, slim_pix in_pix, TEditorItem_FloatBase *in_fb,
		TTreeTraverse *in_trav, TEditorFormatState *in_state)
{
	if (TPageEditor_CheckSkipFormatCloseFloatBase(self, in_pix, in_fb, in_trav, in_state))
		return slim_true;

	if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(in_fb) || SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(in_fb)) {
		TPageEditor_AdjustCloseFloatBasePosition(self, in_pix, in_fb);
	}
	return slim_true;
}

void
TPageEditor_ReformatFloatBase(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix pix, box_pix, box_pix2;
	slim_int dir;
	slim_byte bind_type;
	TEditorItem *item, *item2;
	TEditorItem_Inline *inline_item;
	TPageEditorTraverse trav;

	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);

	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP)
			continue;

		box_pix = box_pix2 = slim_pix_nil;
		item = TPageEditor_LocateItem(self, pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
			bind_type = item->uElement.fBindType;
			switch (bind_type) {
			case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
			case SLIM_EDITOR_BIND_TCAPTION:
			case SLIM_EDITOR_BIND_TCELL:
			case SLIM_EDITOR_BIND_MARQUEE:
			case SLIM_EDITOR_BIND_SCROLL:
			case SLIM_EDITOR_BIND_FLOATBLOCK:
			case SLIM_EDITOR_BIND_INLINEBLOCK:
				box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
				break;
			case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			case SLIM_EDITOR_BIND_FLOATTABLE:
			case SLIM_EDITOR_BIND_INLINETABLE:
				box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
				box_pix = TPageEditor_ParentItem(self, box_pix);
				break;
			case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
			case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
			case SLIM_EDITOR_BIND_INLINEMARQUEE:
			case SLIM_EDITOR_BIND_INLINESCROLL:
			case SLIM_EDITOR_BIND_FLOATMARQUEE:
			case SLIM_EDITOR_BIND_FLOATSCROLL:
				box_pix = box_pix2 = TPageEditor_ParentItem(self, item->uElement.fBox);
				box_pix2 = TPageEditor_ParentItem(self, box_pix2);
				box_pix2 = TPageEditor_ParentItem(self, box_pix2);
				box_pix2 = TPageEditor_ParentItem(self, box_pix2);
				SLIM_ASSERT(box_pix2 != slim_pix_nil);
				item2 = TPageEditor_LocateItem(self, box_pix2);
				SLIM_ASSERT(item2->uObject.fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE);
				item2->uFloatBase.fFlag &= ~(SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE|SLIM_EDITOR_FLOATBASE_FORMAT_DONE);
				TPageEditor_UnlocateItem(self, box_pix2);
				break;
			case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
			case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
			case SLIM_EDITOR_BIND_ABSOLUTEPROG:
			case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
			case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
			case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
			case SLIM_EDITOR_BIND_FLOATIMAGE:
			case SLIM_EDITOR_BIND_FLOATEMBED:
			case SLIM_EDITOR_BIND_FLOATPROG:
			case SLIM_EDITOR_BIND_FLOATINPUT:
			case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
			case SLIM_EDITOR_BIND_FLOATIFRAME:
#ifdef SLIM_CONFIG_USE_CANVAS
			case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
			case SLIM_EDITOR_BIND_FLOATCANVAS:
#endif
				if (item->uElement.fBox != slim_pix_nil) {
					inline_item = TPageEditor_LocateItem(self, item->uElement.fBox);
					box_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
					box_pix = TPageEditor_ParentItem(self, box_pix);
					box_pix = TPageEditor_ParentItem(self, box_pix);
					TPageEditor_UnlocateItem(self, item->uElement.fBox);
				}
				TPageEditorTraverse_SkipDescendants(&trav);
				break;
			case SLIM_EDITOR_BIND_NONE:
			case SLIM_EDITOR_BIND_INPUT:
				TPageEditorTraverse_SkipDescendants(&trav);
				break;
			default:
				break;
			}
		}
		TPageEditor_UnlocateItem(self, pix);

		if (box_pix != slim_pix_nil) {
			item = TPageEditor_LocateItem(self, box_pix);
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE);
			item->uFloatBase.fFlag &= ~(SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE|SLIM_EDITOR_FLOATBASE_FORMAT_DONE);
			TPageEditor_UnlocateItem(self, box_pix);
		}
	}
}

static slim_bool
TPageEditor_FormatOpenBlock(TPageEditor *self, slim_pix in_pix, TEditorItem_Block *in_block,
		TTreeTraverse *in_trav, TEditorFormatState *in_state)
{
	TEditorBlockInfoEx *block_info_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	slim_int bind_type, outline_ext;
	slim_bool ok;

	if (!(in_block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		if (in_block->fElement == slim_nil)
			return slim_false;
	}
	ok = slim_true;
	in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_FORMATTED;
	if (in_block->fInfoEx){
		block_info_ex = TPageEditor_LocateItem(self, in_block->fInfoEx);
		block_info_ex->fOverhangWidth = 0; block_info_ex->fUnderhangWidth = 0;
		block_info_ex->fOverhangHeight = 0; block_info_ex->fUnderhangHeight = 0;
		TPageEditor_UnlocateItem(self, in_block->fInfoEx);
	}
	if (in_block->fDisplayStyleEx != slim_pix_nil) {
		disp_style_ex = TPageEditor_LockBlockDisplayStyleEx(self, in_pix);
		if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0) {
			outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			if (in_block->fInfoEx == slim_pix_nil) {
				in_block->fInfoEx = TPageEditor_NewEditorBlockInfoEx(self);
				if (in_block->fInfoEx == slim_pix_nil) { /* memory error */
					TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);
					return slim_false;
				}
			}
			block_info_ex = TPageEditor_LocateItem(self, in_block->fInfoEx);
			block_info_ex->fOverhangWidth = outline_ext; block_info_ex->fUnderhangWidth = outline_ext;
			block_info_ex->fOverhangHeight = outline_ext; block_info_ex->fUnderhangHeight = outline_ext;
			TPageEditor_UnlocateItem(self, in_block->fInfoEx);
		}
		TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);
	}
	switch (in_block->fBlockType){
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_MARQUEE:
	case SLIM_EDITOR_BOX_SCROLL:
		bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
		switch (bind_type) {
		case SLIM_EDITOR_BIND_BLOCKIMAGE:
		case SLIM_EDITOR_BIND_BLOCKCANVAS:
		case SLIM_EDITOR_BIND_BLOCKINPUT:
		case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
		case SLIM_EDITOR_BIND_BLOCKIFRAME:
		case SLIM_EDITOR_BIND_BLOCKEMBED:
		case SLIM_EDITOR_BIND_BLOCKPROG:
			ok = TPageEditor_Compute2ReplacedBlockStyle(self, in_block->fElement);
			break;
		case SLIM_EDITOR_BIND_MARQUEE:
		case SLIM_EDITOR_BIND_SCROLL:
			ok = TPageEditor_Compute2ScrollStyle(self, in_block->fElement);
			break;
		default:
			ok = TPageEditor_Compute2BlockStyle(self, in_block->fElement);
			break;
		}
		if (ok) {
			if (!TPageEditor_DetermineBlockPosition(self, in_pix)) {
				ok = slim_false;
				break;
			}
			if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_USEAVAILWIDTH)
				TPageEditor_AdjustToAvailWidth(self, in_block->fElement);
		}
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
		bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
		switch (bind_type) {
		case SLIM_EDITOR_BIND_FLOATIMAGE:
		case SLIM_EDITOR_BIND_FLOATCANVAS:
		case SLIM_EDITOR_BIND_FLOATINPUT:
		case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
		case SLIM_EDITOR_BIND_FLOATIFRAME:
		case SLIM_EDITOR_BIND_FLOATEMBED:
		case SLIM_EDITOR_BIND_FLOATPROG:
			ok = TPageEditor_Compute2ReplacedBlockStyle(self, in_block->fElement);
			break;
		case SLIM_EDITOR_BIND_FLOATBLOCK:
			ok = TPageEditor_Compute2FloatBlockStyle(self, in_block->fElement);
			break;
		case SLIM_EDITOR_BIND_FLOATTABLE:
			ok = TPageEditor_Compute2TableFloatBlockStyle(self, in_block->fElement);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		if (!ok)
			break;
		TPageEditor_DetermineRootBlockPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_SCROLL_LFLOAT:
	case SLIM_EDITOR_BOX_SCROLL_RFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_LFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_RFLOAT:
		ok = TPageEditor_Compute2ScrollStyle(self, in_block->fElement);
		if (!ok)
			break;
		TPageEditor_DetermineRootBlockPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_MARQUEE_ABSOLUTE:
	case SLIM_EDITOR_BOX_SCROLL_ABSOLUTE:
		if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED){
			if (!TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_block->fElement)){
				ok = slim_false;
				break;
			}
		} else {
			bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
			switch (bind_type) {
			case SLIM_EDITOR_BIND_ABSOLUTETABLE:
				ok = TPageEditor_Compute2TableAbsoluteBlockStyle(self, in_block->fElement);
				break;
			case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
			case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
				ok = TPageEditor_Compute2AbsoluteScrollStyle(self, in_block->fElement);
				break;
			default:
				ok = TPageEditor_Compute2AbsoluteBlockStyle(self, in_block->fElement);
				break;
			}
			if (!ok)
				break;
		}
		TPageEditor_DetermineRootBlockPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_INLINEBLOCK:
		bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
		switch (bind_type){
		case SLIM_EDITOR_BIND_INLINETABLE:
			ok = TPageEditor_Compute2TableFloatBlockStyle(self, in_block->fElement);	/* Ugh!: */
			break;
		default:
			ok = TPageEditor_Compute2FloatBlockStyle(self, in_block->fElement);	/* Ugh!: */
			break;
		}
		if (!ok)
			break;
		TPageEditor_DetermineRootBlockPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_INLINEMARQUEE:
	case SLIM_EDITOR_BOX_INLINESCROLL:
		ok = TPageEditor_Compute2ScrollStyle(self, in_block->fElement);	/* Ugh!: */
		if (!ok)
			break;
		TPageEditor_DetermineRootBlockPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_TABLE:
		if (!(in_block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
			bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
			switch(bind_type) {
			case SLIM_EDITOR_BIND_TABLE:
				if (!TPageEditor_Compute2TableStyle(self, in_block->fElement)){
					ok = slim_false;
					break;
				}
				if (!TPageEditor_DetermineTableBlockPosition(self, in_pix)){
					ok = slim_false;
					break;
				}
				if (!TPageEditor_AdjustTableToAvailWidth(self, in_block->fElement)){
					ok = slim_false;
					break;
				}
				break;
			}
		} else {
			if (!TPageEditor_DetermineTableBlockPosition(self, in_pix)){
				ok = slim_false;
				break;
			}
		}
		break;
	case SLIM_EDITOR_BOX_TCELL:
		if (!(in_block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			!TPageEditor_Compute2TCellStyle(self, in_block->fElement)){
			ok = slim_false;
			break;
		}
		TPageEditor_DetermineTCellPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_TCAPTION:
		if (!TPageEditor_Compute2TCaptionStyle(self, in_block->fElement)){
			ok = slim_false;
			break;
		}
		TPageEditor_DetermineTCaptionPosition(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_MCELL:
	case SLIM_EDITOR_BOX_SCELL:
		if (!TPageEditor_Compute2ScrollCellBlockStyle(self, in_block->fElement)) {
			ok = slim_false;
			break;
		}
		TPageEditor_DetermineSCellBlockPosition(self, in_pix);
		if (in_block->fBlockType == SLIM_EDITOR_BOX_MCELL) {
			slim_pix marquee_pix;
			TEditorItem_Marquee *marquee;
			marquee_pix = TPageEditor_ParentItem(self, in_pix);
			marquee_pix = TPageEditor_ParentItem(self, marquee_pix);
			marquee = TPageEditor_LocateItem(self, marquee_pix);
			marquee->fScrollRect.fX = -32767; /* Ugh!: */
			TPageEditor_UnlocateItem(self, marquee_pix);
		}
		break;
	case SLIM_EDITOR_BOX_ROOT:
		if (!TPageEditor_Compute2RootBlockStyle(self, in_block->fElement)) {
			ok = slim_false;
			break;
		}
		TPageEditor_DetermineRootBlockPosition(self, in_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return ok;
}

static slim_bool
TPageEditor_FormatCloseBlock(TPageEditor *self, slim_pix in_pix, TEditorItem_Block *in_block,
		TTreeTraverse *in_trav, TEditorFormatState *in_state)
{
	slim_int bind_type;
	slim_bool collapse, ok;
	TEditorStyle_BlockEx *style_ex;

	ok = slim_true;

	switch (in_block->fBlockType){
	case SLIM_EDITOR_BOX_ROOT:
	case SLIM_EDITOR_BOX_TCELL:
	case SLIM_EDITOR_BOX_TCAPTION:
		if (!TPageEditor_CollapseMargin(self, in_pix, SLIM_DOWN)) {
			return slim_false;
		}
		in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_DRAWDESCENDANTS;
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
	case SLIM_EDITOR_BOX_SCROLL_LFLOAT:
	case SLIM_EDITOR_BOX_SCROLL_RFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_LFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_RFLOAT:
	case SLIM_EDITOR_BOX_INLINEBLOCK:
	case SLIM_EDITOR_BOX_INLINEMARQUEE:
	case SLIM_EDITOR_BOX_INLINESCROLL:
		style_ex = TPageEditor_LockBlockStyleEx(self, in_pix);
		if (style_ex->fHeight == -1) {
			collapse = slim_true;
		} else {
			bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
			collapse = (bind_type == SLIM_EDITOR_BIND_FLOATTABLE
				|| bind_type == SLIM_EDITOR_BIND_INLINETABLE);
		}
		if (collapse) {
			if (!TPageEditor_CollapseMargin(self, in_pix, SLIM_DOWN)) {
				TPageEditor_UnlockBlockStyleEx(self, in_pix);
				return slim_false;
			}
		}
		TPageEditor_UnlockBlockStyleEx(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_MARQUEE:
	case SLIM_EDITOR_BOX_SCROLL:
		style_ex = TPageEditor_LockBlockStyleEx(self, in_pix);
		if (style_ex->fHeight == -1 &&
			style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] + style_ex->fPadding[SLIM_STYLE_BOTTOM] != 0) {
			if (!TPageEditor_CollapseMargin(self, in_pix, SLIM_DOWN)) {
				TPageEditor_UnlockBlockStyleEx(self, in_pix);
				return slim_false;
			}
		}
		in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_DRAWDESCENDANTS;
		TPageEditor_UnlockBlockStyleEx(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_MARQUEE_ABSOLUTE:
	case SLIM_EDITOR_BOX_MARQUEE_FIXED:
	case SLIM_EDITOR_BOX_SCROLL_ABSOLUTE:
	case SLIM_EDITOR_BOX_SCROLL_FIXED:
		style_ex = TPageEditor_LockBlockStyleEx(self, in_pix);
		if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED) {
			if (!TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_block->fElement)){
				ok = slim_false;
				TPageEditor_UnlockBlockStyleEx(self, in_pix);
				break;
			}
		} else if (style_ex->fHeight == -1) {
			if (!TPageEditor_CollapseMargin(self, in_pix, SLIM_DOWN)) {
				TPageEditor_UnlockBlockStyleEx(self, in_pix);
				return slim_false;
			}
		}
		TPageEditor_UnlockBlockStyleEx(self, in_pix);
		break;
	case SLIM_EDITOR_BOX_MCELL:
	case SLIM_EDITOR_BOX_SCELL:
		if(!TPageEditor_CollapseMargin(self, in_pix, SLIM_DOWN)) {
			return slim_false;
		}
		break;
	}
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_CONTAIN_ABSOLUTE) {
		TPageEditor_CheckDelayedFormat(self, in_pix);
	}
	return ok;
}

void
TPageEditor_MeasureBlock(TPageEditor *self, slim_pix in_pix, TEditorItem_Block *in_block,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	/* for MeasureTable */
	slim_int bind_type;

#ifdef SLIM_CONFIG_DEBUG
	slim_memset(out_style, 0xcd, sizeof(TEditorStyle_Block));
	slim_memset(out_style_ex, 0xcd, sizeof(TEditorStyle_BlockEx));
	out_style_ex->fMaxWidth = 0;
#endif

	switch (in_block->fBlockType){
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_MARQUEE:
	case SLIM_EDITOR_BOX_SCROLL:
		SLIM_ASSERT(in_block->fElement != slim_pix_nil);
		if (in_block->fElement == slim_pix_nil) {
			return;
		}
		bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
		switch (bind_type){
		case SLIM_EDITOR_BIND_BLOCKIMAGE:
		case SLIM_EDITOR_BIND_BLOCKCANVAS:
		case SLIM_EDITOR_BIND_BLOCKINPUT:
		case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
		case SLIM_EDITOR_BIND_BLOCKIFRAME:
		case SLIM_EDITOR_BIND_BLOCKEMBED:
		case SLIM_EDITOR_BIND_BLOCKPROG:
			TPageEditor_Compute1AnonBlockStyle(self, in_block->fElement, out_style, out_style_ex);
			break;
		default:
			TPageEditor_Compute1BlockStyle(self, in_block->fElement, out_style, out_style_ex);
			break;
		}
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
		if (!(in_block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED)){
			SLIM_ASSERT(in_block->fElement != slim_pix_nil);
			bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
			switch (bind_type){
			case SLIM_EDITOR_BIND_FLOATBLOCK:
				TPageEditor_Compute1FloatBlockStyle(self, in_block->fElement, out_style, out_style_ex);
				break;
			case SLIM_EDITOR_BIND_FLOATTABLE:
				TPageEditor_Compute1TableFloatBlockStyle(self, in_block->fElement, out_style, out_style_ex);
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		} else {
			TPageEditor_Compute1AnonBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		}
		break;
	case SLIM_EDITOR_BOX_SCROLL_LFLOAT:
	case SLIM_EDITOR_BOX_SCROLL_RFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_LFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_RFLOAT:
		SLIM_ASSERT(in_block->fElement != slim_pix_nil);
		TPageEditor_Compute1FloatBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_MARQUEE_ABSOLUTE:
	case SLIM_EDITOR_BOX_SCROLL_ABSOLUTE:
		/* shrink-to-fit */
		/* border/padding/margin are not counted. */
		SLIM_ASSERT(in_block->fElement != slim_pix_nil);
		TPageEditor_Compute1AnonBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		break;
	case SLIM_EDITOR_BOX_TABLE:
		if (!(in_block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
			SLIM_ASSERT(in_block->fElement != slim_pix_nil);
			TPageEditor_Compute1TableBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		} else {
			TPageEditor_Compute1AnonBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		}
		break;
	case SLIM_EDITOR_BOX_TCELL:
	case SLIM_EDITOR_BOX_TCAPTION:
	case SLIM_EDITOR_BOX_MCELL:
	case SLIM_EDITOR_BOX_SCELL:
		TPageEditor_Compute1AnonBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		break;
	case SLIM_EDITOR_BOX_ROOT:
		SLIM_ASSERT(slim_false);
		TPageEditor_Compute1AnonBlockStyle(self, in_block->fElement, out_style, out_style_ex);
		out_style->fWidth = TPageLayout_RootBlockWidth(TPageEditor_PageLayout(self));
		break;
	case SLIM_EDITOR_BOX_INLINEBLOCK:
	case SLIM_EDITOR_BOX_INLINEMARQUEE:
	case SLIM_EDITOR_BOX_INLINESCROLL:
		SLIM_ASSERT(in_block->fElement != slim_pix_nil);
		bind_type = TPageEditor_ElementBindType(self, in_block->fElement);
		switch (bind_type){
		case SLIM_EDITOR_BIND_INLINETABLE:
			TPageEditor_Compute1TableFloatBlockStyle(self, in_block->fElement, out_style, out_style_ex);
			break;
		default:
			TPageEditor_Compute1InlineBlockStyle(self, in_block->fElement, out_style, out_style_ex);
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

static void
TPageEditor_FormatOpenTCell(TPageEditor *self, slim_pix in_pix, TEditorItem_TCell *in_tcell)
{
	slim_pix table_pix;
	TEditorItem_Table *table;

	if ((in_tcell->fCellFlag & (SLIM_TCELL_FLAG_CONTAIN_TEXT|SLIM_TCELL_FLAG_CONTAIN_IMG)) == SLIM_TCELL_FLAG_CONTAIN_IMG) {
		table_pix = TPageEditor_ParentItem(self, in_pix);
		table_pix = TPageEditor_ParentItem(self, table_pix);
		table_pix = TPageEditor_ParentItem(self, table_pix);
		table = TPageEditor_LocateItem(self, table_pix);
		SLIM_ASSERT(table->fType->fID == SLIM_EDITOR_TYPEID_TABLE);
		if ((table->fTableFlag & SLIM_EDITOR_TABLE_TABLEIMAGE)) {
			self->fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_EVENIMAGEHEIGHT;
			self->fFormatCtx.fTCellMinWidth = in_tcell->fMinWidth;
		}
		TPageEditor_UnlocateItem(self, table_pix);
	}
}

slim_bool
TPageEditor_FormatFloatBase(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state)
{
	TTreeTraverse trav;
	slim_pix pix, pix2, fb_pix;
	slim_int dir, y, dy, mode_save;
	TEditorItem *item;
	TEditorItem_Block *block;

	mode_save = in_state->fMode;	/* Ugh!: very dirty... this function, however, is to be obsolute... */
	fb_pix = in_pix;
	/* SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_FLOATBASE); */
	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, fb_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		SLIM_D(in_state->fDebugFormatCount++);
		item = TPageEditor_LockItem(self, pix);
		if (dir == SLIM_DOWN){
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
					TPageEditor_FormatTable(self, pix, in_state);
					TTreeTraverse_SkipDescendants(&trav);
					break;
				} else {
					item->uFloatBase.fFlag |= SLIM_EDITOR_FLOATBASE_MEASURE_DONE;
				}
				if (!TPageEditor_FormatOpenFloatBase(self, pix, &item->uFloatBase, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!TPageEditor_FormatOpenBlock(self, pix, &item->uBlock, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (!TPageEditor_DetermineParagraphPosition(self, pix)) {
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				y = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight;
				in_state->fFormatParaTimeout = -1;
				if (!TPageEditor_FormatParagraph(self, pix, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				dy = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight - y;
				if (!TPageEditor_PropagateExpand(self, pix, dy, in_state->fParaLeft, in_state->fParaRight, 0,
					in_state->fParaTop, in_state->fParaBottom)) {
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				TTreeTraverse_SkipDescendants(&trav);
				item->uParagraph.fParaFlag |= SLIM_EDITOR_PARA_FORMATTED;
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				TPageEditor_FormatTable(self, pix, in_state);
				TTreeTraverse_SkipDescendants(&trav);
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
				TPageEditor_FormatTable(self, pix, in_state);
				TTreeTraverse_SkipDescendants(&trav);
				break;
			}
		}else{
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
					break;
				}
				if (!TPageEditor_FormatCloseFloatBase(self, pix, &item->uFloatBase, &trav, in_state)) {
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!TPageEditor_FormatCloseBlock(self, pix, &item->uBlock, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				pix2 = TEditorItem_FirstChild(item);
				pix2 = TPageEditor_FirstChild(self, pix2);
				block = TPageEditor_LocateItem(self, pix2);
				dy = block->fRect.fY + block->fRect.fHeight;
				TPageEditor_UnlocateItem(self, pix2);
				if (!TPageEditor_PropagateExpand(self, pix, dy, 0, -1, 0, 0, -1)) { /* Ugh!: relayout? */
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_SCROLL)
					break;
				item->uMarquee.fScrollFlag |= SLIM_EDITOR_SCROLL_NEED_START_MARQUEE;
				break;
			}
		}
		TPageEditor_UnlockItem(self, pix);
	}

	in_state->fMode = mode_save ;	/* Ugh!: very dirty... this function, however, is to be obsolute... */
	return slim_true;
error_exit:
	in_state->fMode = mode_save ;	/* Ugh!: very dirty... this function, however, is to be obsolute... */
	return slim_false;
}

static void
TPageEditor_CleanUpTableBuffer(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state)
{
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir;
	TEditorItem *item;

	/* clean-up measure buffer */
	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
#ifdef SLIM_CONFIG_DEBUG
		if (in_state)
			in_state->fDebugSkipCount++;
#endif
		if (dir == SLIM_DOWN){
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_TABLE:
				if (item->uTable.fTableInfo != slim_pix_nil)
					TPageEditor_ClearTableInfo(self, item->uTable.fTableInfo);
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				TTreeTraverse_SkipDescendants(&trav);
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}
	self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_EVENIMAGEHEIGHT;
	self->fFormatCtx.fTableImageHeightNumer = self->fFormatCtx.fTableImageHeightDenom = -1;
}

static slim_bool
TPageEditor_FormatTable1(TPageEditor *self, TTreeTraverse *in_trav, slim_pix in_pix, TEditorFormatState *in_state, slim_int in_timeout)
{
	slim_pix pix;
	slim_int dir;
	slim_bool ok;
	TEditorItem *item;
	TEditorItem_FloatMark *floatmark;
	TEditorItem_InlineBlockMark *ibmark;
	TEditorItem_AbsoluteMark *absmark;
	slim_int t = slimGetTickCount();
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
	slim_bool check, is_yield = TPageEditor_IsYielded(self);
#endif

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TABLE ||
		TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_MARQUEE ||
		TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
	for (;;){
		if (TTreeTraverse_Visited(in_trav, in_pix, SLIM_UP)) {
			in_trav->fPix = slim_pix_nil;
			break;
		}
		TPageEditorTraverse_Next(in_trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN){
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				item->uFloatBase.fFlag |= SLIM_EDITOR_FLOATBASE_MEASURE_START;
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				TTreeTraverse_SkipDescendants(in_trav);
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
		} else {
			item = TPageEditor_LockItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_TABLE:
				if (!TPageEditor_MeasureTable(self, pix, &item->uTable)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
				if (!TPageEditor_MeasureMarquee(self, pix, &item->uMarquee)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_SCROLL:
				/* do nothing */
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (SLIM_EDITOR_FLOATBASE_ISFLOATING(&item->uFloatBase)) {
					floatmark = TPageEditor_LockItem(self, item->uFloatBase.fMark);
					ok = TPageEditor_MeasureFloatBase(self, pix, &floatmark->fMaxWidth, &floatmark->fMinWidth, slim_nil, slim_nil);
					TPageEditor_UnlockItem(self, item->uFloatBase.fMark);
					if (!ok){
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISINLINEBLOCK(&item->uFloatBase)) {
					ibmark = TPageEditor_LockItem(self, item->uFloatBase.fMark);
					ok = TPageEditor_MeasureFloatBase(self, pix, &ibmark->fMaxWidth, &ibmark->fMinWidth, slim_nil, slim_nil);
					TPageEditor_UnlockItem(self, item->uFloatBase.fMark);
					if (!ok){
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				} else if ((SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase) ||
							SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase))
					&& (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT)) {
					absmark = TPageEditor_LockItem(self, item->uFloatBase.fMark);
					ok = TPageEditor_MeasureFloatBase(self, pix, &absmark->fMeasureMaxWidth, &absmark->fMeasureMinWidth, slim_nil, slim_nil);
					TPageEditor_UnlockItem(self, item->uFloatBase.fMark);
					if (!ok){
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				}
				break;
			}
			TPageEditor_UnlockItem(self, pix);
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_timeout < 0)
			continue;
		if (in_timeout == 0 || is_yield)
			break;
		check = ((loop & SLIM_TICKYIELD_MASK) == 0);
		loop++;
		if (check) {
			is_yield = slimIsYielding();
			if (is_yield) {
				TPageEditor_SetIsYielded(self, slim_true);
				break;
			}
			if (slimGetTickCount() - t >= in_timeout)
				break;
		}
#else
		if (in_timeout >= 0 && (slimGetTickCount() - t >= in_timeout || slimIsYielding()))
			break;
#endif
	}
	return slim_true;

error_exit:
	TPageEditor_CleanUpTableBuffer(self, in_pix, slim_nil);
	return slim_false;
}

static slim_bool
TPageEditor_FormatTable2(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state)
{
	TTreeTraverse trav;
	slim_pix pix, pix2;
	slim_int dir, y, dy;
	TEditorItem *item;
	TEditorItem_Block *block;

	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		SLIM_D(in_state->fDebugFormatCount++);
		item = TPageEditor_LockItem(self, pix);
		if (dir == SLIM_DOWN){
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (!TPageEditor_FormatOpenFloatBase(self, pix, &item->uFloatBase, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!TPageEditor_FormatOpenBlock(self, pix, &item->uBlock, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if(!TPageEditor_DetermineParagraphPosition(self, pix)) {
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				y = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight;
				in_state->fFormatParaTimeout = -1;
				if (!TPageEditor_FormatParagraph(self, pix, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				dy = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight - y;
				if (!TPageEditor_PropagateExpand(self, pix, dy, in_state->fParaLeft, in_state->fParaRight, 0,
					in_state->fParaTop, in_state->fParaBottom)) {
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				TTreeTraverse_SkipDescendants(&trav);
				item->uParagraph.fParaFlag |= SLIM_EDITOR_PARA_FORMATTED;
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				if (!TPageEditor_DetermineCellsWidth(self, pix, &item->uTable)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				TPageEditor_DetermineTablePosition(self, TEditorItem_ParentItem(item));
				break;
			case SLIM_EDITOR_TYPEID_TROW:
				self->fFormatCtx.fTableImageHeightNumer = self->fFormatCtx.fTableImageHeightDenom = -1;
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				TPageEditor_FormatOpenTCell(self, pix, &item->uTCell);
				break;
			}
		}else{
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (!TPageEditor_FormatCloseFloatBase(self, pix, &item->uFloatBase, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!TPageEditor_FormatCloseBlock(self, pix, &item->uBlock, &trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				if (!TPageEditor_DetermineCellsHeight(self, pix, &item->uTable)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				{
					TEditorBlockInfoEx *block_info_ex;
					slim_int left, right, top, bottom;
					slim_pix block_pix;
					
					block_pix = TPageEditor_ParentItem(self, pix);
					block = TPageEditor_LocateItem(self, block_pix);
					SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
					block->fRect.fHeight = 0;
					TPageEditor_UnlocateItem(self, block_pix);

					left = top = 0;
					right = item->uTable.fBoundRectWidth;
					bottom = item->uTable.fBoundRectHeight;
					if (item->uTable.fInfoEx != slim_pix_nil) {
						block_info_ex = TPageEditor_LocateItem(self, item->uTable.fInfoEx);
						if (block_info_ex->fUnderhangWidth > 0)
							left -= block_info_ex->fUnderhangWidth;
						if (block_info_ex->fOverhangWidth > 0)
							right += block_info_ex->fOverhangWidth;
						if (block_info_ex->fUnderhangHeight > 0)
							top -= block_info_ex->fUnderhangHeight;
						if (block_info_ex->fOverhangHeight > 0)
							bottom += block_info_ex->fOverhangHeight;
						TPageEditor_UnlocateItem(self, item->uTable.fInfoEx);
					}
					if (!TPageEditor_PropagateExpand(self, pix,
						item->uTable.fBoundRectHeight, left, right, 0, top, bottom)) {
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				}
				break;
			case SLIM_EDITOR_TYPEID_TCAPTION:
				{
					TEditorItem_Block *block;
					slim_pix block_pix;
					slim_int padding;

					padding = item->uTCaption.fStyle.fBorderWidth[SLIM_STYLE_TOP] + item->uTCaption.fStyle.fPadding[SLIM_STYLE_TOP] +
						item->uTCaption.fStyle.fPadding[SLIM_STYLE_BOTTOM] + item->uTCaption.fStyle.fBorderWidth[SLIM_STYLE_BOTTOM];
					block_pix = TPageEditor_FirstChild(self, TEditorItem_FirstChild(item));
					block = TPageEditor_LocateItem(self, block_pix);
					item->uTCaption.fRect.fHeight = block->fRect.fHeight + padding;
					if (item->uTCaption.fRect.fHeight < item->uTCaption.fStyle.fHeight)
						item->uTCaption.fRect.fHeight = item->uTCaption.fStyle.fHeight;
					item->uTCaption.fRect.fHeight += block->fRect.fY;
					TPageEditor_UnlocateItem(self, block_pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_EVENIMAGEHEIGHT;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				pix2 = TEditorItem_FirstChild(item);
				pix2 = TPageEditor_FirstChild(self, pix2);
				block = TPageEditor_LocateItem(self, pix2);
				dy = block->fRect.fY + block->fRect.fHeight;
				TPageEditor_UnlocateItem(self, pix2);
				if (!TPageEditor_PropagateExpand(self, pix, dy, 0, -1, 0, 0, -1)) { /* Ugh!: relayout? */
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_SCROLL)
					break;
				item->uMarquee.fScrollFlag |= SLIM_EDITOR_SCROLL_NEED_START_MARQUEE;
				break;
			}
		}
		TPageEditor_UnlockItem(self, pix);
	}
	self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_EVENIMAGEHEIGHT;
	self->fFormatCtx.fTableImageHeightNumer = self->fFormatCtx.fTableImageHeightDenom = -1;
	return slim_true;
error_exit:
	TPageEditor_CleanUpTableBuffer(self, in_pix, slim_nil);
	return slim_false;
}

slim_bool
TPageEditor_FormatTable(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state)
{
	TTreeTraverse trav;

	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_EVENIMAGEHEIGHT;
	self->fFormatCtx.fTableImageHeightNumer = self->fFormatCtx.fTableImageHeightDenom = -1;
	if (!TPageEditor_FormatTable1(self, &trav, in_pix, in_state, -1))
		return slim_false;
	SLIM_ASSERT(trav.fPix == slim_pix_nil);
	if (!TPageEditor_FormatTable2(self, in_pix, in_state))
		return slim_false;
	return slim_true;
}

slim_pix
TPageEditor_TransCoordToFloatBase(TPageEditor *self, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y)
{
	slim_pix pix, parent;
	TEditorItem *item;

	pix = in_pix;
	for (;;){
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			TPageEditor_UnlocateItem(self, pix);
			return pix;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (inout_x) *inout_x += item->uBlock.fRect.fX;
			if (inout_y) *inout_y += item->uBlock.fRect.fY;
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (inout_x) *inout_x += item->uParagraph.fRect.fX;
			if (inout_y) *inout_y += item->uParagraph.fRect.fY;
			break;
		case SLIM_EDITOR_TYPEID_TABLE:
			if (inout_x) *inout_x += item->uTable.fRect.fX;
			if (inout_y) *inout_y += item->uTable.fRect.fY;
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			if (inout_x) *inout_x += item->uTCell.fRect.fX;
			if (inout_y) *inout_y += item->uTCell.fRect.fY;
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (inout_x) *inout_x += item->uTCaption.fRect.fX;
			if (inout_y) *inout_y += item->uTCaption.fRect.fY;
			break;
		}
		parent = TEditorItem_ParentItem(item);
		TPageEditor_UnlocateItem(self, pix);
		pix = parent;
	}
	return slim_pix_nil;
}

static slim_bool
TPageEditor_TransCoordToDoc3(TPageEditor *self, slim_pix in_fbmark_pix,
							 slim_pix in_next_fb_pix, slim_pix in_check_pix,
							 slim_int *inout_x, slim_int *inout_y)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	slim_pix pix;
	slim_bool found = slim_false;

	if (in_fbmark_pix == slim_pix_nil || in_next_fb_pix == slim_pix_nil)
		return slim_false;

	pix = TPageEditor_ParentItem(self, in_fbmark_pix);
	while (pix != slim_pix_nil && pix != in_next_fb_pix) {
		if (pix == in_check_pix)
			found = slim_true;
		block = TPageEditor_LocateItem(self, pix);
		if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
			(block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE)) {
			style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
			if (inout_x) *inout_x += style_ex->fRelX;
			if (inout_y) *inout_y += style_ex->fRelY;
			TPageEditor_UnlocateBlockStyleEx(self, pix);
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_ParentItem(self, pix);
	}
	SLIM_ASSERT(pix == in_next_fb_pix);
	return found;
}

static slim_bool
TPageEditor_TransCoordToDoc2(TPageEditor *self, slim_pix in_from_pix, slim_pix in_to_pix,
							 slim_int *inout_x, slim_int *inout_y)
{
	slim_pix pix, next_pix;
	TEditorItem *item;
	TEditorStyle_BlockEx *style_ex;
	slim_bool found_cont;

	/* calc "static position" */

	SLIM_ASSERT(inout_x && !inout_y || !inout_x && inout_y);

	pix = in_from_pix;
	for (;;) {
		for (;;) {
			if (pix == in_to_pix || pix == slim_pix_nil)
				return slim_true;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				TPageEditor_UnlocateItem(self, pix);
				return slim_true;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (inout_x) *inout_x += item->uFloatBase.fX;
				if (inout_y) *inout_y += item->uFloatBase.fY;
				SLIM_ASSERT(SLIM_IF_THEN(SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase),
					item->uFloatBase.fCoordRelativeTo == slim_pix_nil));
				if (inout_x && item->uFloatBase.fCoordRelativeToX) {
					next_pix = item->uFloatBase.fCoordRelativeToX;
				} else if (inout_y && item->uFloatBase.fCoordRelativeToY) {
					next_pix = item->uFloatBase.fCoordRelativeToY;
				} else if (SLIM_EDITOR_FLOATBASE_ISROOTDOC(&item->uFloatBase)
					|| SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
					next_pix = self->fContextRoot;
				} else {
					next_pix = item->uFloatBase.fCoordRelativeTo;
				}
				if (SLIM_EDITOR_FLOATBASE_ISFLOATING(&item->uFloatBase) && 
					((item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_NEEDCHECKRELATIVE) || 
					(self->fEditorFlag & SLIM_EDITOR_BLOCK_REPOSITION))) {
						found_cont = TPageEditor_TransCoordToDoc3(self,
						item->uFloatBase.fMark, next_pix, in_to_pix, inout_x, inout_y);
					if (found_cont) {
						TPageEditor_UnlocateItem(self, pix);
						return slim_false;
					}
				}
				if (next_pix != slim_pix_nil) {
					TPageEditor_UnlocateItem(self, pix);
					if (next_pix == self->fContextRoot)
						return slim_true;
					pix = next_pix;
					goto inner_loop_end;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (inout_x) *inout_x += item->uBlock.fRect.fX;
				if (inout_y) *inout_y += item->uBlock.fRect.fY;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					if (inout_x) *inout_x += style_ex->fRelX;
					if (inout_y) *inout_y += style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (inout_x) *inout_x += item->uParagraph.fRect.fX;
				if (inout_y) *inout_y += item->uParagraph.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				if (inout_x) *inout_x += item->uTable.fRect.fX;
				if (inout_y) *inout_y += item->uTable.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				if (inout_x) *inout_x += item->uTCell.fRect.fX;
				if (inout_y) *inout_y += item->uTCell.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TCAPTION:
				if (inout_x) *inout_x += item->uTCaption.fRect.fX;
				if (inout_y) *inout_y += item->uTCaption.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				/* ignore scrollLeft and scrollTop in computing static position */
				break;
			default:
				break;
			}
			next_pix = TEditorItem_ParentItem(item);
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
inner_loop_end:
		;
	}
	return slim_true;
}

slim_int
TPageEditor_TransCoordToDoc(TPageEditor *self, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y)
{
	slim_pix pix, next_pix;
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	slim_int flag;
	slim_bool check_x, check_y;

	SLIM_ASSERT(inout_x && inout_y);

	check_x = check_y = slim_true;
	/*
		If they are slim_false, skip coordinate translation to the next floatbase pix.

		Example:

			<div style="overflow: hidden;">
				<div style="position: relative;">
					<div style="float: left;">
						<div style="position: absolute;">
						</div>
					</div>
				</div>
			</div>

		TPageEditor_TransCoordToDoc2() computes the coordinate relative to the scrollable block
		because the static position of the absolute block is relative to the float block
		and the coordinate of the float block is relative to the scrollable block.
		However, This function continues the coordinate translation from the relative block
		because the containing block of the absolute block is the relative block.
		Therefore, if TPageEditor_TransCoordToDoc2() runs over the containing block due to 
		a float block on the way, the coordinate translation should be skipped to the next floatbase.
	*/

	flag = SLIM_FLAG_NONE;
	pix = in_pix;
	for (;;) {
		for (;;) {
			if (pix == slim_pix_nil)
				goto finish;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				TPageEditor_UnlocateItem(self, pix);
				goto finish;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				check_x = check_y = slim_true;
				*inout_x += item->uFloatBase.fX;
				*inout_y += item->uFloatBase.fY;
				SLIM_ASSERT(SLIM_IF_THEN(SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase),
					item->uFloatBase.fCoordRelativeTo == slim_pix_nil));
				if (SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
					flag |= SLIM_EDITOR_TRANSCOORD_INFIXED;
				}
				if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase)) {
					next_pix = item->uFloatBase.fCoordRelativeTo;
					if (next_pix != slim_pix_nil) {
						block = TPageEditor_LocateItem(self, item->uFloatBase.fCoordRelativeTo);
						if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
							(block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
							/* This absolute block, the containing block of which is 
							   scrollable (marquee, overflow:hidden;), is affected by 
							   scrollLeft and scrollTop of the containing block. */
							next_pix = TPageEditor_LastChild(self, next_pix);
						}
						TPageEditor_UnlocateItem(self, item->uFloatBase.fCoordRelativeTo);
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISROOTDOC(&item->uFloatBase)
					|| SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
					next_pix = self->fContextRoot;
				} else {
					next_pix = item->uFloatBase.fCoordRelativeTo;
				}
				if (item->uFloatBase.fCoordRelativeToX != slim_pix_nil ||
					item->uFloatBase.fCoordRelativeToY != slim_pix_nil) {
					SLIM_ASSERT(next_pix != slim_pix_nil);
					if (item->uFloatBase.fCoordRelativeToX != slim_pix_nil) {
						check_x = TPageEditor_TransCoordToDoc2(self,
							item->uFloatBase.fCoordRelativeToX, next_pix, inout_x, slim_nil);
					}
					if (item->uFloatBase.fCoordRelativeToY != slim_pix_nil) {
						check_y = TPageEditor_TransCoordToDoc2(self,
							item->uFloatBase.fCoordRelativeToY, next_pix, slim_nil, inout_y);
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISFLOATING(&item->uFloatBase) &&
					(item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_NEEDCHECKRELATIVE)) {
					TPageEditor_TransCoordToDoc3(self, item->uFloatBase.fMark, next_pix, slim_pix_nil, inout_x, inout_y);
				}
				if (next_pix != slim_pix_nil) {
					TPageEditor_UnlocateItem(self, pix);
					if (next_pix == self->fContextRoot)
						goto finish;
					pix = next_pix;
					goto inner_loop_end;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (check_x)
					*inout_x += item->uBlock.fRect.fX;
				if (check_y)
					*inout_y += item->uBlock.fRect.fY;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					if (check_x)
						*inout_x += style_ex->fRelX;
					if (check_y)
						*inout_y += style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (check_x)
					*inout_x += item->uParagraph.fRect.fX;
				if (check_y)
					*inout_y += item->uParagraph.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				SLIM_ASSERT(check_x && check_y);
				*inout_x += item->uTable.fRect.fX;
				*inout_y += item->uTable.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				SLIM_ASSERT(check_x && check_y);
				*inout_x += item->uTCell.fRect.fX;
				*inout_y += item->uTCell.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TCAPTION:
				SLIM_ASSERT(check_x && check_y);
				*inout_x += item->uTCaption.fRect.fX;
				*inout_y += item->uTCaption.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				SLIM_ASSERT(check_x && check_y);
				flag |= SLIM_EDITOR_TRANSCOORD_INMARQUEE;
				*inout_x -= item->uScroll.fScrollRect.fX;
				*inout_y -= item->uScroll.fScrollRect.fY;
				break;
			default:
				break;
			}
			next_pix = TEditorItem_ParentItem(item);
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
inner_loop_end:
		;
	}
finish:
	if (flag & SLIM_EDITOR_TRANSCOORD_INFIXED) {
		*inout_x += self->fPageLayout->fDisplayLeft;
		*inout_y += self->fPageLayout->fDisplayTop;
	}
	return flag;
}

slim_int
TPageEditor_TransCoordToScroll(TPageEditor *self, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y)
{
	slim_pix pix, next_pix;
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	slim_int flag;
	slim_bool check_x, check_y;

	SLIM_ASSERT(inout_x && inout_y);

	check_x = check_y = slim_true;
	flag = SLIM_FLAG_NONE;
	pix = in_pix;
	for (;;) {
		for (;;) {
			if (pix == slim_pix_nil)
				goto finish;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				TPageEditor_UnlocateItem(self, pix);
				goto finish;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase)) {
					TPageEditor_UnlocateItem(self, pix);
					goto finish;
				}
				check_x = check_y = slim_true;
				*inout_x += item->uFloatBase.fX;
				*inout_y += item->uFloatBase.fY;
				SLIM_ASSERT(SLIM_IF_THEN(SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase),
					item->uFloatBase.fCoordRelativeTo == slim_pix_nil));
				if (SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
					flag |= SLIM_EDITOR_TRANSCOORD_INFIXED;
				}
				if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase)) {
					next_pix = item->uFloatBase.fCoordRelativeTo;
					if (next_pix != slim_pix_nil) {
						block = TPageEditor_LocateItem(self, item->uFloatBase.fCoordRelativeTo);
						if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
							(block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
							/* This absolute block, the containing block of which is 
							   scrollable (marquee, overflow:hidden;), is affected by 
							   scrollLeft and scrollTop of the containing block. */
							next_pix = TPageEditor_LastChild(self, next_pix);
						}
						TPageEditor_UnlocateItem(self, item->uFloatBase.fCoordRelativeTo);
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISROOTDOC(&item->uFloatBase)
					|| SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
					next_pix = self->fContextRoot;
				} else {
					next_pix = item->uFloatBase.fCoordRelativeTo;
				}
				if (item->uFloatBase.fCoordRelativeToX != slim_pix_nil ||
					item->uFloatBase.fCoordRelativeToY != slim_pix_nil) {
					SLIM_ASSERT(next_pix != slim_pix_nil);
					if (item->uFloatBase.fCoordRelativeToX != slim_pix_nil) {
						check_x = TPageEditor_TransCoordToDoc2(self,
							item->uFloatBase.fCoordRelativeToX, next_pix, inout_x, slim_nil);
					}
					if (item->uFloatBase.fCoordRelativeToY != slim_pix_nil) {
						check_y = TPageEditor_TransCoordToDoc2(self,
							item->uFloatBase.fCoordRelativeToY, next_pix, slim_nil, inout_y);
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISFLOATING(&item->uFloatBase) &&
					(item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_NEEDCHECKRELATIVE)) {
					TPageEditor_TransCoordToDoc3(self, item->uFloatBase.fMark, next_pix, slim_pix_nil, inout_x, inout_y);
				}
				if (next_pix != slim_pix_nil) {
					TPageEditor_UnlocateItem(self, pix);
					if (next_pix == self->fContextRoot)
						goto finish;
					pix = next_pix;
					goto inner_loop_end;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (check_x)
					*inout_x += item->uBlock.fRect.fX;
				if (check_y)
					*inout_y += item->uBlock.fRect.fY;
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					if (check_x)
						*inout_x += style_ex->fRelX;
					if (check_y)
						*inout_y += style_ex->fRelY;
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (check_x)
					*inout_x += item->uParagraph.fRect.fX;
				if (check_y)
					*inout_y += item->uParagraph.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				SLIM_ASSERT(check_x && check_y);
				*inout_x += item->uTable.fRect.fX;
				*inout_y += item->uTable.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				SLIM_ASSERT(check_x && check_y);
				*inout_x += item->uTCell.fRect.fX;
				*inout_y += item->uTCell.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_TCAPTION:
				SLIM_ASSERT(check_x && check_y);
				*inout_x += item->uTCaption.fRect.fX;
				*inout_y += item->uTCaption.fRect.fY;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				SLIM_ASSERT(check_x && check_y);
				*inout_x -= item->uScroll.fClientRect.fX;
				*inout_y -= item->uScroll.fClientRect.fY;
				TPageEditor_UnlocateItem(self, pix);
				goto finish;
			default:
				break;
			}
			next_pix = TEditorItem_ParentItem(item);
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
inner_loop_end:
		;
	}
finish:
	if (flag & SLIM_EDITOR_TRANSCOORD_INFIXED) {
		*inout_x += self->fPageLayout->fDisplayLeft;
		*inout_y += self->fPageLayout->fDisplayTop;
	}
	return flag;
}

slim_bool
TPageEditor_TransCoordToView(TPageEditor *self, slim_pix in_pix,
							 slim_int *out_x, slim_int *out_y, TRect *out_clip_r)
{
	slim_pix pix, block_pix, next_pix;
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TEditorStyle_TCellEx *tcell_style_ex;
	TRect tmp_r;
	slim_int dx, dy;
	slim_bool check_x, check_y, fixed, avail_clip;

	*out_x = *out_y = 0;
	check_x = check_y = slim_true;
	avail_clip = fixed = slim_false;
	pix = in_pix;
	for (;;) {
		for (;;) {
			if (pix == slim_pix_nil)
				goto finish;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				TPageEditor_UnlocateItem(self, pix);
				goto finish;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_CLIPRECT) {
					block_pix = TPageEditor_LastChild(self, pix);
					block = TPageEditor_LocateItem(self, block_pix);
					disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, block_pix);
					PageEditor_IntersectRectByClip(&tmp_r, block, disp_style_ex, slim_true);
					TRect_Offset(&tmp_r, block->fRect.fX, block->fRect.fY);
					TPageEditor_UnlocateBlockDisplayStyleEx(self, block_pix);
					if (block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
						style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
						tmp_r.fX += style_ex->fRelX;
						tmp_r.fY += style_ex->fRelY;
						TPageEditor_UnlocateBlockStyleEx(self, block_pix);
					}
					TPageEditor_UnlocateItem(self, block_pix);
					if (avail_clip) {
						TRect_IntersectRect(out_clip_r, &tmp_r, out_clip_r);
					} else {
						TRect_SetRect(out_clip_r, &tmp_r);
						avail_clip = slim_true;
					}
				}
				check_x = check_y = slim_true;
				dx = item->uFloatBase.fX;
				dy = item->uFloatBase.fY;
				SLIM_ASSERT(SLIM_IF_THEN(SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase) ||
					SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase),
					item->uFloatBase.fCoordRelativeTo == slim_pix_nil));
				if (SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase))
					fixed = slim_true;
				if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase)) {
					next_pix = item->uFloatBase.fCoordRelativeTo;
					if (next_pix != slim_pix_nil) {
						block = TPageEditor_LocateItem(self, item->uFloatBase.fCoordRelativeTo);
						if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK &&
							(block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
							/* This absolute block, the containing block of which is 
							   scrollable (marquee, overflow:hidden;), is affected by 
							   scrollLeft and scrollTop of the containing block. */
							next_pix = TPageEditor_LastChild(self, next_pix);
						}
						TPageEditor_UnlocateItem(self, item->uFloatBase.fCoordRelativeTo);
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISROOTDOC(&item->uFloatBase)
					|| SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
					next_pix = self->fContextRoot;
				} else {
					next_pix = item->uFloatBase.fCoordRelativeTo;
				}
				if (item->uFloatBase.fCoordRelativeToX != slim_pix_nil ||
					item->uFloatBase.fCoordRelativeToY != slim_pix_nil) {
					SLIM_ASSERT(next_pix != slim_pix_nil);
					if (item->uFloatBase.fCoordRelativeToX != slim_pix_nil) {
						check_x = TPageEditor_TransCoordToDoc2(self,
							item->uFloatBase.fCoordRelativeToX, next_pix, &dx, slim_nil);
					}
					if (item->uFloatBase.fCoordRelativeToY != slim_pix_nil) {
						check_y = TPageEditor_TransCoordToDoc2(self,
							item->uFloatBase.fCoordRelativeToY, next_pix, slim_nil, &dy);
					}
				} else if (SLIM_EDITOR_FLOATBASE_ISFLOATING(&item->uFloatBase)
					&& (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_NEEDCHECKRELATIVE)) {
					TPageEditor_TransCoordToDoc3(self, item->uFloatBase.fMark, next_pix, slim_pix_nil, &dx, &dy);
				}
				*out_x += dx;
				*out_y += dy;
				if (avail_clip) {
					out_clip_r->fX += dx;
					out_clip_r->fY += dy;
				}
				if (next_pix != slim_pix_nil) {
					TPageEditor_UnlocateItem(self, pix);
					if (next_pix == self->fContextRoot)
						goto finish;
					pix = next_pix;
					goto inner_loop_end;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (check_x)
					*out_x += item->uBlock.fRect.fX;
				if (check_y)
					*out_y += item->uBlock.fRect.fY;
				if (avail_clip) {
					if (check_x)
						out_clip_r->fX += item->uBlock.fRect.fX;
					if (check_y)
						out_clip_r->fY += item->uBlock.fRect.fY;
				}
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
					style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
					if (check_x)
						*out_x += style_ex->fRelX;
					if (check_y)
						*out_y += style_ex->fRelY;
					if (avail_clip) {
						if (check_x)
							out_clip_r->fX += style_ex->fRelX;
						if (check_y)
							out_clip_r->fY += style_ex->fRelY;
					}
					TPageEditor_UnlocateBlockStyleEx(self, pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (check_x)
					*out_x += item->uParagraph.fRect.fX;
				if (check_y)
					*out_y += item->uParagraph.fRect.fY;
				if (avail_clip) {
					if (check_x)
						out_clip_r->fX += item->uParagraph.fRect.fX;
					if (check_y)
						out_clip_r->fY += item->uParagraph.fRect.fY;
				}
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				SLIM_ASSERT(check_x && check_y);
				*out_x += item->uTable.fRect.fX;
				*out_y += item->uTable.fRect.fY;
				if (avail_clip) {
					out_clip_r->fX += item->uTable.fRect.fX;
					out_clip_r->fY += item->uTable.fRect.fY;
				}
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				SLIM_ASSERT(check_x && check_y);
				*out_x += item->uTCell.fRect.fX;
				*out_y += item->uTCell.fRect.fY;
				if (avail_clip) {
					out_clip_r->fX += item->uTCell.fRect.fX;
					out_clip_r->fY += item->uTCell.fRect.fY;
				}
				if (item->uTCell.fCellFlag & SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN) {
					tmp_r = item->uTCell.fRect;
					tcell_style_ex = TPageEditor_LocateTCellStyleEx(self, pix);
					TRect_InsetEdges(&tmp_r,
						tcell_style_ex->fBorderWidth[SLIM_STYLE_TOP], tcell_style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
						tcell_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], tcell_style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
					TPageEditor_UnlocateTCellStyleEx(self, pix);
					if (avail_clip) {
						TRect_IntersectRect(out_clip_r, &tmp_r, out_clip_r);
					} else {
						TRect_SetRect(out_clip_r, &tmp_r);
						avail_clip = slim_true;
					}
				}
				break;
			case SLIM_EDITOR_TYPEID_TCAPTION:
				SLIM_ASSERT(check_x && check_y);
				*out_x += item->uTCaption.fRect.fX;
				*out_y += item->uTCaption.fRect.fY;
				if (avail_clip) {
					out_clip_r->fX += item->uTCaption.fRect.fX;
					out_clip_r->fY += item->uTCaption.fRect.fY;
				}
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				SLIM_ASSERT(check_x && check_y);
				*out_x -= item->uScroll.fScrollRect.fX;
				*out_y -= item->uScroll.fScrollRect.fY;
				if (avail_clip) {
					out_clip_r->fX -= item->uScroll.fScrollRect.fX;
					out_clip_r->fY -= item->uScroll.fScrollRect.fY;
					TRect_IntersectRect(out_clip_r, &item->uScroll.fClientRect, out_clip_r);
				} else {
					TRect_SetRect(out_clip_r, &item->uScroll.fClientRect);
					avail_clip = slim_true;
				}
				break;
			default:
				break;
			}
			next_pix = TEditorItem_ParentItem(item);
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
inner_loop_end:
		;
	}
finish:
	if (fixed)
		return avail_clip;
	*out_x -= self->fPageLayout->fDisplayLeft;
	*out_y -= self->fPageLayout->fDisplayTop;
	if (!avail_clip)
		return slim_false;
	TRect_Offset(out_clip_r, -self->fPageLayout->fDisplayLeft, -self->fPageLayout->fDisplayTop);
	return slim_true;
}

static slim_int
TPageEditor_MeasurePartial(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state, slim_int in_expire_time)
{
	slim_int timeout;

	if (self->fFormatCtx.fTopTablePix == slim_pix_nil) {
		self->fFormatCtx.fTopTablePix = in_pix;
		self->fEditorFlag |= SLIM_EDITOR_MEASURING_TABLE;
		TTreeTraverse_Initialize(&self->fFormatCtx.fMeasureTableTrav, in_pix, SLIM_DOWN);
		self->fFormatCtx.fFormatFlag &= ~(SLIM_EDITORCTX_EVENIMAGEHEIGHT|SLIM_EDITORCTX_MEASUREDIRTY);
		self->fFormatCtx.fTableImageHeightNumer = self->fFormatCtx.fTableImageHeightDenom = -1;
	}
	if (self->fFormatCtx.fTopTablePix == in_pix) {
		timeout = in_expire_time - slimGetTickCount();
		if (timeout < 0)
			timeout = 0;
		if (!TPageEditor_FormatTable1(self, &self->fFormatCtx.fMeasureTableTrav, in_pix, in_state, timeout)) {
			return SLIM_E_NOMEM;
		}
		if (self->fFormatCtx.fMeasureTableTrav.fPix != slim_pix_nil) {
			return SLIM_E_WOULDBLOCK;
		}
	}
	return SLIM_E_OK;
}

static void
TPageEditor_CloseMeasurePartial(TPageEditor *self, TTreeTraverse *in_trav, slim_pix in_pix)
{
	self->fFormatCtx.fTopTablePix = slim_pix_nil;
	self->fEditorFlag &= ~SLIM_EDITOR_MEASURING_TABLE;
	if (self->fFormatCtx.fFormatFlag & SLIM_EDITORCTX_MEASUREDIRTY) {
		self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_MEASUREDIRTY;
		TTreeTraverse_Initialize(in_trav, in_pix, SLIM_DOWN);
	}
}

slim_int
TPageEditor_FormatPartial(TPageEditor *self, TTreeTraverse *in_trav, slim_pix in_fb_pix,
						  TEditorFormatState *in_state, slim_int *inout_timeout)
{
	slim_pix pix, pix2, old_pix;
	slim_int dir, y, dy, t, err;
	TEditorItem_Block *block;
	TEditorItem *item;
	slim_bool draw, br;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = -1; /* to adjust the count as 0 at first loop */
	slim_bool check, is_yield = TPageEditor_IsYielded(self);
#endif

	br = slim_false;
	draw = slim_false;
	SLIM_ASSERT(in_fb_pix != slim_pix_nil);
	t = slimGetTickCount();
	for (;;) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		loop++;
#endif
		if (self->fFormatCtx.fNextPixInParagraph != slim_pix_nil){
			pix = TPageEditor_AncestorParagraph(self, self->fFormatCtx.fNextPixInParagraph);
			dir = SLIM_DOWN;
		}else if (self->fFormatCtx.fTopTablePix != slim_pix_nil
			&& self->fFormatCtx.fMeasureTableTrav.fPix != slim_pix_nil) {
			pix = self->fFormatCtx.fTopTablePix;
			dir = SLIM_DOWN;
		}else{
			if (TTreeTraverse_Visited(in_trav, in_fb_pix, SLIM_UP)){
				in_trav->fPix = slim_pix_nil;
				*inout_timeout -= slimGetTickCount() - t;
				if (*inout_timeout < 0)
					*inout_timeout = 0;
				in_state->fNeedDraw = draw;
				return SLIM_POLL_DONE;
			}
			TPageEditorTraverse_Next(in_trav, &self->fTree.fBase, &pix, &dir);
			SLIM_D(in_state->fDebugFormatCount++);
			draw = slim_true;
		}
		item = TPageEditor_LockItem(self, pix);
		SLIM_ASSERT(SLIM_IF_THEN(self->fFormatCtx.fNextPixInParagraph, item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH));
		if (dir == SLIM_DOWN){
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
					if ((self->fFormatCtx.fTopTablePix == slim_pix_nil || self->fFormatCtx.fTopTablePix == pix)) {
						err = TPageEditor_MeasurePartial(self, pix, in_state, t + *inout_timeout);
						if (err == SLIM_E_WOULDBLOCK) {
							*inout_timeout = 0;
							break;
						} else if (err == SLIM_E_NOMEM) {
							TPageEditor_UnlockItem(self, pix);
							goto error_exit;
						}
					}
				} else {
					if (self->fFormatCtx.fTopTablePix == slim_pix_nil) {
						item->uFloatBase.fFlag |= SLIM_EDITOR_FLOATBASE_MEASURE_DONE;
					}
				}
				/* check measure is done */
				if (!TPageEditor_FormatOpenFloatBase(self, pix, &item->uFloatBase, in_trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!TPageEditor_FormatOpenBlock(self, pix, &item->uBlock, in_trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				old_pix = self->fFormatCtx.fNextPixInParagraph;
				if (self->fFormatCtx.fNextPixInParagraph == slim_pix_nil) {
					if (!TPageEditor_DetermineParagraphPosition(self, pix)) {
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				}
				in_state->fNeedRemand = slim_false;
				in_state->fFormatParaTimeout = t + *inout_timeout - slimGetTickCount();
				if (in_state->fFormatParaTimeout < 0)
					in_state->fFormatParaTimeout = 0;
				y = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight;
				if (!TPageEditor_FormatParagraph(self, pix, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				if (in_state->fNeedRemand) {
					*inout_timeout = 0;
					break;
				}
				dy = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight - y;
				if (!TPageEditor_PropagateExpand(self, pix, dy, in_state->fParaLeft, in_state->fParaRight, 0,
					in_state->fParaTop, in_state->fParaBottom)) {
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				if (self->fFormatCtx.fNextPixInParagraph == slim_pix_nil){
					TTreeTraverse_SkipDescendants(in_trav);
					item->uParagraph.fParaFlag |= SLIM_EDITOR_PARA_FORMATTED;
					draw = slim_true;
				}else{
					br = slim_true;
					if (old_pix != self->fFormatCtx.fNextPixInParagraph)
						draw = slim_true;
					break;
				}
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				if (self->fFormatCtx.fTopTablePix == slim_pix_nil || self->fFormatCtx.fTopTablePix == pix) {
					err = TPageEditor_MeasurePartial(self, pix, in_state, t + *inout_timeout);
					if (err == SLIM_E_WOULDBLOCK) {
						*inout_timeout = 0;
						break;
					} else if (err == SLIM_E_NOMEM) {
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				}
				if (item->uTable.fTableInfo == slim_pix_nil) {
					TTreeTraverse_SkipDescendants(in_trav);
					break;
				}
				if (!TPageEditor_DetermineCellsWidth(self, pix, &item->uTable)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				TPageEditor_DetermineTablePosition(self, TEditorItem_ParentItem(item));
				draw = slim_true;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
				if (self->fFormatCtx.fTopTablePix == slim_pix_nil || self->fFormatCtx.fTopTablePix == pix) {
					err = TPageEditor_MeasurePartial(self, pix, in_state, t + *inout_timeout);
					if (err == SLIM_E_WOULDBLOCK) {
						*inout_timeout = 0;
						break;
					} else if (err == SLIM_E_NOMEM) {
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				}
				break;
			case SLIM_EDITOR_TYPEID_TROW:
				SLIM_ASSERT(self->fFormatCtx.fTopTablePix != slim_pix_nil);
				self->fFormatCtx.fTableImageHeightNumer = self->fFormatCtx.fTableImageHeightDenom = -1;
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				SLIM_ASSERT(self->fFormatCtx.fTopTablePix != slim_pix_nil);
				TPageEditor_FormatOpenTCell(self, pix, &item->uTCell);
				break;
			}
		}else{
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (!TPageEditor_FormatCloseFloatBase(self, pix, &item->uFloatBase, in_trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				if (self->fFormatCtx.fTopTablePix == pix) {
					TPageEditor_CloseMeasurePartial(self, in_trav, pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!TPageEditor_FormatCloseBlock(self, pix, &item->uBlock, in_trav, in_state)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				if (item->uTable.fTableInfo == slim_pix_nil) {
					break;
				}
				SLIM_ASSERT(self->fFormatCtx.fTopTablePix != slim_pix_nil);
				if (!TPageEditor_DetermineCellsHeight(self, pix, &item->uTable)){
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				{
					TEditorBlockInfoEx *block_info_ex;
					slim_int left, right, top, bottom;
					slim_pix block_pix;
					
					block_pix = TPageEditor_ParentItem(self, pix);
					block = TPageEditor_LocateItem(self, block_pix);
					SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
					block->fRect.fHeight = 0;
					TPageEditor_UnlocateItem(self, block_pix);

					left = top = 0;
					right = item->uTable.fBoundRectWidth;
					bottom = item->uTable.fBoundRectHeight;
					if (item->uTable.fInfoEx != slim_pix_nil) {
						block_info_ex = TPageEditor_LocateItem(self, item->uTable.fInfoEx);
						if (block_info_ex->fUnderhangWidth > 0)
							left -= block_info_ex->fUnderhangWidth;
						if (block_info_ex->fOverhangWidth > 0)
							right += block_info_ex->fOverhangWidth;
						if (block_info_ex->fUnderhangHeight > 0)
							top -= block_info_ex->fUnderhangHeight;
						if (block_info_ex->fOverhangHeight > 0)
							bottom += block_info_ex->fOverhangHeight;
						TPageEditor_UnlocateItem(self, item->uTable.fInfoEx);
					}
					if (!TPageEditor_PropagateExpand(self, pix,
						item->uTable.fBoundRectHeight, left, right, 0, top, bottom)) {
						TPageEditor_UnlockItem(self, pix);
						goto error_exit;
					}
				}
				if (self->fFormatCtx.fTopTablePix == pix) {
					TPageEditor_CloseMeasurePartial(self, in_trav, pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_TCAPTION:
				SLIM_ASSERT(self->fFormatCtx.fTopTablePix != slim_pix_nil);
				{
					TEditorItem_Block *block;
					slim_pix block_pix;
					slim_int padding;

					padding = item->uTCaption.fStyle.fBorderWidth[SLIM_STYLE_TOP] + item->uTCaption.fStyle.fPadding[SLIM_STYLE_TOP] +
						item->uTCaption.fStyle.fPadding[SLIM_STYLE_BOTTOM] + item->uTCaption.fStyle.fBorderWidth[SLIM_STYLE_BOTTOM];
					block_pix = TPageEditor_FirstChild(self, TEditorItem_FirstChild(item));
					block = TPageEditor_LocateItem(self, block_pix);
					item->uTCaption.fRect.fHeight = block->fRect.fHeight + padding;
					if (item->uTCaption.fRect.fHeight < item->uTCaption.fStyle.fHeight)
						item->uTCaption.fRect.fHeight = item->uTCaption.fStyle.fHeight;
					item->uTCaption.fRect.fHeight += block->fRect.fY;
					TPageEditor_UnlocateItem(self, block_pix);
				}
				break;
			case SLIM_EDITOR_TYPEID_TCELL:
				self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_EVENIMAGEHEIGHT;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				pix2 = TEditorItem_FirstChild(item);
				pix2 = TPageEditor_FirstChild(self, pix2);
				block = TPageEditor_LocateItem(self, pix2);
				dy = block->fRect.fY + block->fRect.fHeight;
				TPageEditor_UnlocateItem(self, pix2);
				if (!TPageEditor_PropagateExpand(self, pix, dy, 0, -1, 0, 0, -1)) { /* Ugh!: relayout? */
					TPageEditor_UnlockItem(self, pix);
					goto error_exit;
				}
				if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_SCROLL)
					break;
				item->uMarquee.fScrollFlag |= SLIM_EDITOR_SCROLL_NEED_START_MARQUEE;
				if (self->fFormatCtx.fTopTablePix == pix) {
					TPageEditor_CloseMeasurePartial(self, in_trav, pix);
				}
				break;
			}
		}
		TPageEditor_UnlockItem(self, pix);
#if 0
		/* check table measure phase*/
		if (self->fFormatCtx.fTopTablePix != slim_pix_nil && self->fFormatCtx.fMeasureTableTrav.fPix != slim_pix_nil)
			continue;
#endif
#if 0
		/* check table format phase*/
		if (self->fFormatCtx.fTopTablePix != slim_pix_nil && self->fFormatCtx.fMeasureTableTrav.fPix == slim_pix_nil)
			continue;
#endif
		if (br) {
			*inout_timeout -= slimGetTickCount() - t;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
			if (*inout_timeout < 0 || is_yield) {
				*inout_timeout = 0;
			} else {
				is_yield = slimIsYielding();
				if (is_yield) {
					TPageEditor_SetIsYielded(self, slim_true);
					*inout_timeout = 0;
				}
			}
#else
			if (*inout_timeout < 0 || slimIsYielding())
				*inout_timeout = 0;
#endif
			break;
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (*inout_timeout < 0)
			continue;
		if (*inout_timeout == 0 || is_yield)
			break;
		check = ((loop & SLIM_TICKYIELD_MASK) == 0);
		if (check) {
			is_yield = slimIsYielding();
			if (is_yield) {
				TPageEditor_SetIsYielded(self, slim_true);
				break;
			}
			if (slimGetTickCount() - t >= *inout_timeout)
				break;
		}
#else
		if (*inout_timeout >= 0 && (slimGetTickCount() - t >= *inout_timeout || slimIsYielding())) {
			*inout_timeout = 0;
			break;
		}
#endif
	}
	in_state->fNeedDraw = draw;
	return SLIM_POLL_BREAK;
error_exit:
	in_state->fNeedDraw = draw;
	return SLIM_POLL_ERROR;
}

void
TPageEditor_AbortFormatPartial(TPageEditor *self, TEditorFormatCtx *in_format_ctx)
{
	in_format_ctx->fAppendedFormatTrav.fPix = slim_pix_nil;
	in_format_ctx->fMeasureTableTrav.fPix = slim_pix_nil;
	in_format_ctx->fFormatFlag &= ~SLIM_EDITORCTX_MEASUREDIRTY;
	if (in_format_ctx->fTopTablePix != slim_pix_nil) {
		TPageEditor_CleanUpTableBuffer(self, in_format_ctx->fTopTablePix, slim_nil);
		in_format_ctx->fTopTablePix = slim_pix_nil;
		self->fEditorFlag &= ~SLIM_EDITOR_MEASURING_TABLE;
	}
	in_format_ctx->fNextPixInParagraph = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_BIDI
	if (in_format_ctx->fParaFormatProgress.fBiDiContext != slim_nil) {
		TBiDiContext_Delete(in_format_ctx->fParaFormatProgress.fBiDiContext);
		in_format_ctx->fParaFormatProgress.fBiDiContext = slim_nil;
	}
#endif
	in_format_ctx->fClmnRndrngWidthCheckedFbPix = slim_pix_nil;
}

void
TPageEditor_AbortFormat(TPageEditor *self, slim_pix in_context_pix)
{
	TTreeTraverse trav;
	TEditorItem_Context *context;
	slim_pix pix;
	slim_int dir, type;

	if (in_context_pix == slim_pix_nil)
		return;
	TTreeTraverse_Initialize(&trav, in_context_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_context_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP)
			continue;
		type = TPageEditor_ItemTypeID(self, pix);
		if (type == SLIM_EDITOR_TYPEID_FLOATBASE){
			TTreeTraverse_SkipDescendants(&trav);
			continue;
		}
		if (type != SLIM_EDITOR_TYPEID_CONTEXT){
			SLIM_ASSERT(type == SLIM_EDITOR_TYPEID_FLOATCONTEXT
				|| type == SLIM_EDITOR_TYPEID_BLOCKCONTEXT
				|| type == SLIM_EDITOR_TYPEID_INLINECONTEXT);
			continue;
		}
		context = TPageEditor_LocateItem(self, pix);
		TPageEditor_AbortFormatPartial(self, &context->fFormatCtx);
		TPageEditor_UnlocateItem(self, pix);
	}
}

void
TPageEditor_AbortFormatElement(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem *item;
	slim_pix root_pix, element_pix, box_pix, pix;

	root_pix = TPageEditor_Root(self);
	element_pix = in_element_pix;
	box_pix = slim_pix_nil;
	while (element_pix != slim_pix_nil && element_pix != root_pix) {
		pix = TPageEditor_ElementBoxPix(self, element_pix);
		if (pix != slim_pix_nil) {
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE)
				box_pix = item->uInline.fParagraphItem;
			else
				box_pix = pix;
			TPageEditor_UnlocateItem(self, pix);
		}
		if (box_pix != slim_pix_nil)
			break;
		element_pix = TPageEditor_ParentItem(self, element_pix);
	}
	while (box_pix != slim_pix_nil) {
		if (TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_CONTEXT) {
			TPageEditor_AbortFormat(self, box_pix);
			break;
		}
		box_pix = TPageEditor_ParentItem(self, box_pix);
	}
}

slim_pix
TPageEditor_DetermineFormatRange(TPageEditor *self, TEditorItem_Context *in_context)
{
	TTreeTraverse trav;
	slim_pix fb_pix, pix, topmost_pix, item_top_pix;
	slim_int dir, cand_item_nest, found_type;
	slim_bool topmost_is_parent;
	TEditorItem *item;

	SLIM_PIX_UNINITIALIZE(pix);

	fb_pix = in_context->fFloatBase;
	if (in_context->fFormatCtx.fFormatFlag & SLIM_EDITORCTX_NEEDREFORMAT)
		return fb_pix;
	TTreeTraverse_Initialize(&trav, fb_pix, SLIM_DOWN);
	topmost_pix = slim_pix_nil;
	item_top_pix = slim_pix_nil;
	cand_item_nest = 0;
	found_type = SLIM_EDITOR_TYPEID_NONE;
	topmost_is_parent = slim_false;
	for (;;) {
		if (TTreeTraverse_Visited(&trav, fb_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LocateItem(self, pix);
		if (dir == SLIM_DOWN){
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
					if (cand_item_nest == 0) {
						topmost_pix = pix;
						topmost_is_parent = slim_false;
					}
					cand_item_nest++;
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (!(item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FORMATTED)){
					found_type = SLIM_EDITOR_TYPEID_BLOCK;
					if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
						item_top_pix = TPageEditor_ParentItem(self, pix);
					}
				} else if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH) {
					if (cand_item_nest == 0) {
						topmost_pix = pix;
						if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
							SLIM_ASSERT(TPageEditor_ItemTypeID(self, TPageEditor_ParentItem(self, pix)) == SLIM_EDITOR_TYPEID_FLOATBASE);
							topmost_is_parent = slim_true;
						} else {
							topmost_is_parent = slim_false;
						}
					}
					cand_item_nest++;
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (!(item->uParagraph.fParaFlag & SLIM_EDITOR_PARA_FORMATTED)){
					found_type = SLIM_EDITOR_TYPEID_PARAGRAPH;
				}
				TTreeTraverse_SkipDescendants(&trav);
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
			case SLIM_EDITOR_TYPEID_MARQUEE:
				if (cand_item_nest == 0) {
					topmost_pix = pix;
					topmost_is_parent = slim_true;
				}
				cand_item_nest++;
				break;
			}
		}else{
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				if (item->uFloatBase.fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
					cand_item_nest--; SLIM_ASSERT(cand_item_nest >= 0);
					if (cand_item_nest == 0) {
						topmost_pix = slim_pix_nil;
						topmost_is_parent = slim_false;
					}
				}
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH) {
					cand_item_nest--; SLIM_ASSERT(cand_item_nest >= 0);
					if (cand_item_nest == 0) {
						topmost_pix = slim_pix_nil;
						topmost_is_parent = slim_false;
					}
				}
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
			case SLIM_EDITOR_TYPEID_MARQUEE:
				cand_item_nest--; SLIM_ASSERT(cand_item_nest >= 0);
				if (cand_item_nest == 0) {
					topmost_pix = slim_pix_nil;
					topmost_is_parent = slim_false;
				}
				break;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		if (found_type != SLIM_EDITOR_TYPEID_NONE)
			break;
	}
	if (found_type == SLIM_EDITOR_TYPEID_NONE)
		return slim_pix_nil;
	if (topmost_pix != slim_pix_nil){
		if (topmost_is_parent)
			return TPageEditor_ParentItem(self, topmost_pix);
		else
			return topmost_pix;
	}else if (item_top_pix != slim_pix_nil){
		return item_top_pix;
	}else{
		return pix;
	}
}

void
TPageEditor_RequestReformatPartial(TPageEditor *self, slim_pix in_pix, slim_int in_y)
{
	TEditorItem *item;
	slim_pix pix;
	slim_bool found = slim_false;
	slim_bool marked = slim_false;

	pix = in_pix;
	while (pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_CONTEXT:
			SLIM_ASSERT(pix != in_pix);
			item->uContext.fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_NEEDPARTIALFORMAT;
			if (self->fFormattingContext == pix)
				self->fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_NEEDPARTIALFORMAT;
			if (in_y < item->uContext.fFormatCtx.fSizeFixedImageMinY)
				item->uContext.fFormatCtx.fSizeFixedImageMinY = in_y;
			found = slim_true;
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (!marked) {
				item->uParagraph.fParaFlag &= ~SLIM_EDITOR_PARA_FORMATTED;
				marked = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (!marked || (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED)) {
				item->uBlock.fBlockFlag &= ~SLIM_EDITOR_BLOCK_FORMATTED;
				marked = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			item->uFloatBase.fFlag &= ~(SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE|SLIM_EDITOR_FLOATBASE_FORMAT_DONE);
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (found) {
			self->fPageLayout->fFlag |= SLIM_LAYOUT_EDITORFORMAT_BUSY;
			break;
		}
		pix = TPageEditor_ParentItem(self, pix);
	}
}

slim_bool
TPageEditor_RebuildFloatBandX(TPageEditor *self, slim_pix in_fb_pix, slim_pix in_end_pix, slim_pix in_pivot_pix, slim_int in_dy)
{
	TTreeTraverse trav;
	TEditorItem_FloatBase *fb;
	TEditorItem_FloatBand *band;
	TEditorItem_FloatMark *mark;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TRect r;
	slim_int dir, dy;
	slim_pix pix, band_pix, block_pix;
	slim_bool has_float, ok;

	/* check floatband */
	has_float = slim_false;
	fb = TPageEditor_LocateItem(self, in_fb_pix);
	fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_FORMAT_DONE;
	band_pix = TPageEditor_LastChild(self, fb->fFloatBand);
	for (;;) {
		pix = TPageEditor_FirstChild(self, fb->fFloatBand);
		if (pix == band_pix)
			break;
		has_float = slim_true;
		TPageEditor_RemoveItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_fb_pix);
	if (!has_float)
		return slim_true;

	/* clear floatband */
	band = TPageEditor_LocateItem(self, band_pix);
	band->fTop = SLIM_INT_MIN;
	TPageEditor_UnlocateItem(self, band_pix);

	/* add float again */
	dy = 0;
	TTreeTraverse_Initialize(&trav, in_fb_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;) {
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (pix == in_end_pix)
			break;
		if (dir == SLIM_UP)
			continue;
		if (pix == in_pivot_pix)
			dy = in_dy;
		switch (TPageEditor_ItemTypeID(self, pix)) {
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			mark = TPageEditor_LockItem(self, pix);
			if (mark->fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED) {
				fb = TPageEditor_LockItem(self, mark->fFloatBase);
				block_pix = TPageEditor_FirstChild(self, mark->fFloatBase);
				block = TPageEditor_LocateItem(self, block_pix);
				fb->fY += dy;
				r.fX = fb->fX;
				r.fY = fb->fY;
				r.fWidth = block->fStyle.fMargin[SLIM_STYLE_LEFT] + block->fRect.fWidth + block->fStyle.fMargin[SLIM_STYLE_RIGHT];
				r.fHeight = block->fStyle.fMargin[SLIM_STYLE_TOP] + block->fRect.fHeight + block->fStyle.fMargin[SLIM_STYLE_BOTTOM];
				TPageEditor_UnlocateItem(self, block_pix);
				ok = TPageEditor_AddFloat(self, fb->fCoordRelativeTo, &r, mark->fAlign);
				TPageEditor_UnlockItem(self, mark->fFloatBase);
			} else {
				SLIM_TRACE();
				ok = slim_true;
			}
			TPageEditor_UnlockItem(self, pix);
			if (!ok)
				return slim_false;
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			para = TPageEditor_LocateItem(self, pix);
			if (!(para->fParaFlag & SLIM_EDITOR_PARA_HASFLOATMARK))
				TTreeTraverse_SkipDescendants(&trav);
			TPageEditor_UnlocateItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
		case SLIM_EDITOR_TYPEID_SCROLL:
			break;
		default:
			TTreeTraverse_SkipDescendants(&trav);
			break;
		}
	}
	return slim_true;
}

static slim_bool
TPageEditor_RebuildFloatBand(TPageEditor *self, slim_pix in_context_pix, slim_pix in_end_pix)
{
	slim_pix start_pix, end_pix;

	start_pix = end_pix = in_end_pix;
	for (;;) {
		start_pix = TPageEditor_ParentItem(self, start_pix);
		if (start_pix == in_context_pix)
			break;
		if (TPageEditor_ItemTypeID(self, start_pix) == SLIM_EDITOR_TYPEID_FLOATBASE) {
			if (!TPageEditor_RebuildFloatBandX(self, start_pix, end_pix, slim_pix_nil, 0))
				return slim_false;
			end_pix = start_pix;
		}
	}
	return slim_true;
}

static slim_int
TPageEditor_PrepareFormatPartial(TPageEditor *self, slim_pix *inout_context_pix)
{
	TEditorItem_Context *context;
	TTreeTraverse trav;
	slim_pix pix, context_pix, start_pix;
	slim_int dir, cmp, poll, dirty_contexts, type;
	slim_bool ok, scrolled;

	dirty_contexts = self->fDirtyContexts;
	if (*inout_context_pix == slim_pix_nil) {
		TTreeTraverse_Initialize(&trav, self->fContextRoot, SLIM_DOWN);
	} else {
		TTreeTraverse_Initialize(&trav, *inout_context_pix, SLIM_DOWN);
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	}

	ok = slim_true;
	context_pix = slim_pix_nil;
	while (context_pix == slim_pix_nil) {
		if (TTreeTraverse_Visited(&trav, self->fContextRoot, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP)
			continue;
		type = TPageEditor_ItemTypeID(self, pix);
		if (type == SLIM_EDITOR_TYPEID_FLOATBASE){
			TTreeTraverse_SkipDescendants(&trav);
			continue;
		}
		if (type != SLIM_EDITOR_TYPEID_CONTEXT){
			SLIM_ASSERT(type == SLIM_EDITOR_TYPEID_FLOATCONTEXT
				|| type == SLIM_EDITOR_TYPEID_BLOCKCONTEXT
				|| type == SLIM_EDITOR_TYPEID_INLINECONTEXT);
			continue;
		}

		context = TPageEditor_LocateItem(self, pix);
		if (self->fEditorFlag & SLIM_EDITOR_MEASURING_TABLE) {
			if (context->fFormatCtx.fTopTablePix != slim_pix_nil)
				context_pix = pix;
		} else {
			if (context->fFormatCtx.fFormatFlag &
				(SLIM_EDITORCTX_DIRTY|SLIM_EDITORCTX_NEEDPARTIALFORMAT|SLIM_EDITORCTX_NEEDREFORMAT)) {
				start_pix = TPageEditor_DetermineFormatRange(self, context);
				if (context->fFormatCtx.fAppendedFormatTrav.fPix == slim_pix_nil) {
					cmp = SLIM_NODE_CMP_PRECEDING;
					/* format from start_pix */
				} else if (start_pix == slim_pix_nil) {
					cmp = SLIM_NODE_CMP_FOLLOWING;
					/* NOP */
				} else if (context->fFormatCtx.fFormatFlag & (SLIM_EDITORCTX_NEEDPARTIALFORMAT|SLIM_EDITORCTX_NEEDREFORMAT)) {
					cmp = TPageEditor_NodeCmp(self, start_pix, SLIM_DOWN,
						context->fFormatCtx.fAppendedFormatTrav.fPix,
						context->fFormatCtx.fAppendedFormatTrav.fDirection);
					SLIM_ASSERT(cmp != SLIM_NODE_CMP_DIFFERENT_TREE);
					/* cmp == SLIM_NODE_CMP_FOLLOWING ; start_pix is not formatted yet -> NOP */
					/* others ; start_pix has already been formatted -> REWIND */
				} else {
					cmp = SLIM_NODE_CMP_FOLLOWING;
					/* continue current traverse */
				}
				if (cmp != SLIM_NODE_CMP_FOLLOWING) {
					TPageEditor_UnlocateItem(self, pix);
					context = TPageEditor_LockItem(self, pix);
					TPageEditor_AbortFormatPartial(self, &context->fFormatCtx);
					if (context->fFormatCtx.fFormatFlag & SLIM_EDITORCTX_DIRTY) {
						context->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_DIRTY;
						self->fDirtyContexts--;
						SLIM_ASSERT(self->fDirtyContexts >= 0);
					}
					if (start_pix != slim_pix_nil) {
						TTreeTraverse_Initialize(&context->fFormatCtx.fAppendedFormatTrav, start_pix, SLIM_DOWN);
						ok = TPageEditor_RebuildFloatBand(self, context_pix, start_pix);
					}
					TPageEditor_UnlockItem(self, pix);
					context = TPageEditor_LocateItem(self, pix);
				}
				context->fFormatCtx.fFormatFlag &= ~(SLIM_EDITORCTX_NEEDPARTIALFORMAT|SLIM_EDITORCTX_NEEDREFORMAT);
			}
			if (context->fFormatCtx.fAppendedFormatTrav.fPix != slim_pix_nil)
				context_pix = pix;
		}
		TPageEditor_UnlocateItem(self, pix);
	}

	if (ok) {
		poll = SLIM_POLL_CONTINUE;
		if (context_pix == slim_pix_nil) {
			if (self->fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE) {
				poll = SLIM_POLL_DONE;
			} else if (self->fEditorFlag & SLIM_EDITOR_APPENDFINISHED) {
				TPageEditor_FormatAppendedDone(self);
				if (dirty_contexts > 0 && *inout_context_pix == slim_pix_nil) {
					scrolled = TPageLayout_CheckDelayedScroll(self->fPageLayout, slim_false);
					if (scrolled) {
						TPageDepot_HideChildren(&self->fPane->fPageDepot);
						TPageLayout_AdjustVScroll(self->fPageLayout, slim_false);
						TPageLayout_AdjustHScroll(self->fPageLayout, slim_false);
						TPageEditor_Draw(self, slim_nil);
						TPageLayout_ScrollDone(self->fPageLayout);
					}
				}
			}
		}
	} else {
		poll = SLIM_POLL_ERROR;
	}

	*inout_context_pix = context_pix;
	return poll;
}

void
TPageEditor_FormatAppendedDone(TPageEditor *self)
{
	self->fEditorFlag |= SLIM_EDITOR_FORMATAPPENDEDDONE;
	TBrowserPane_DeleteDispensableImage(self->fPane,
		slim_pix_nil /* check all image inclusions */, slim_false);
}

slim_int
TPageEditor_FormatAppendedProgress(TPageEditor *self)
{
	TEditorFormatState state;
	TEditorItem_Context *context;
	TPageLayout *layout;
	TPageDepot *depot;
	slim_int y, winflag, poll, timeout, t;
	slim_pix context_pix;
	slim_bool draw, adjusted;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	slim_bool delay_draw = slim_false;
#endif

	winflag = self->fPane->fBrowserWindow->fWindowFlag;
	if (self->fEditorFlag & SLIM_EDITOR_INHIBIT_FORMAT_PROGRESS)
		return SLIM_POLL_CONTINUE;
	if (winflag & SLIM_BRWIN_FLAG_BATCHMODE)
		return SLIM_POLL_DONE;
	if (self->fPane->fContent == slim_nil)
		return SLIM_POLL_DONE;
	if (self->fContextRoot == slim_pix_nil) {
		if (self->fEditorFlag & SLIM_EDITOR_APPENDFINISHED)
			return SLIM_POLL_DONE;
		else
			return SLIM_POLL_CONTINUE;
	}
	if (TPageEditor_ItemTypeID(self, self->fContextRoot) != SLIM_EDITOR_TYPEID_CONTEXT)
		return SLIM_POLL_DONE;
	if ((winflag & SLIM_BRWIN_FLAG_FORMAT_ONCE) && !(self->fEditorFlag & SLIM_EDITOR_APPENDFINISHED))
		return SLIM_POLL_CONTINUE;

	depot = TPageEditor_PageDepot(self);
	layout = self->fPageLayout;
	timeout = SLIM_INT_MAX;
	draw = slim_false;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	if (self->fEditorFlag & SLIM_EDITOR_DRAW_DELAYED)
		draw = slim_true;
#endif

	context_pix = slim_pix_nil;
	poll = TPageEditor_PrepareFormatPartial(self, &context_pix);
	if (poll == SLIM_POLL_ERROR)
		goto error_exit;
	if (context_pix == slim_pix_nil) {
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		if (draw)
			goto draw_document;
#endif
#endif
		if (poll != SLIM_POLL_DONE)
			return poll;
		if (self->fEditorFlag & SLIM_EDITOR_MEASURING_TABLE) {
			/* if the item is removed but flag is still SLIM_EDITOR_MEASURING_TABLE */
			/* we can not find the next context_pix in TPageEditor_PrepareFormatPartial() */
			/* we should remove the flag and find it again */
			self->fEditorFlag &= ~SLIM_EDITOR_MEASURING_TABLE;
			return SLIM_POLL_CONTINUE;
		}
		adjusted = TPageEditor_AdjustDisplayPosition(self, layout->fDisplayLeft, layout->fDisplayTop);
		if (adjusted || TPageLayout_CheckHideScroll(layout)) {
			TPageDepot_HideChildren(depot);
			TPageLayout_AdjustVScroll(layout, slim_true);
			TPageLayout_AdjustHScroll(layout, slim_true);
			TPageEditor_Draw(self, slim_nil);
			TPageLayout_ScrollDone(layout);
		}
		return SLIM_POLL_DONE;
	}

format_other_context:
	context = TPageEditor_LockItem(self, context_pix);
	TPageEditor_EnterFormatContext(self, context_pix, context);

	if (winflag & SLIM_BRWIN_FLAG_FORMAT_ONCE) {
		timeout = SLIM_INT_MAX;
	} else {
		if (self->fFormatCtx.fSizeFixedImageMinY < SLIM_INT_MAX)
			y = self->fFormatCtx.fSizeFixedImageMinY;
		else
			y = layout->fDocumentHeight;
		if (layout->fDisplayTop + TPageLayout_ContentHeight(layout) >= y)
			t = self->fClass->fMaxStayTimeFG;
		else
			t = self->fClass->fMaxStayTimeBG;
		if (t < timeout)
			timeout = t;
	}
	self->fFormatCtx.fSizeFixedImageMinY = SLIM_INT_MAX;	

	state.fMode = SLIM_EDITOR_FORMAT_APPENDED;
	SLIM_D(state.fDebugFormatCount = state.fDebugSkipCount = 0);
	poll = TPageEditor_FormatPartial(self, &self->fFormatCtx.fAppendedFormatTrav, context->fFloatBase, &state, &timeout);
#ifdef SLIM_CONFIG_DEBUG
#if 0
	if (state.fNeedDraw || state.fDebugFormatCount || state.fDebugSkipCount) {
		SLIM_DP(("%4d/%4d", state.fDebugSkipCount, state.fDebugSkipCount + state.fDebugFormatCount));
	}
#endif
#endif
	if (state.fNeedDraw)
		draw = slim_true;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	if (!(poll & SLIM_POLL_DONEBIT))	/* this condition means the editor tree is in half-finished state */
		delay_draw = slim_true;
#endif

	TPageEditor_LeaveFormatContext(self, context_pix, context);
	TPageEditor_UnlockItem(self, context_pix);

	if ((poll == SLIM_POLL_DONE || poll == SLIM_POLL_BREAK) && timeout > 0) {
		poll = TPageEditor_PrepareFormatPartial(self, &context_pix);
		if (poll != SLIM_POLL_ERROR) {
			if (context_pix != slim_pix_nil)
				goto format_other_context;
			poll = SLIM_POLL_DONE;
		}
	}
error_exit: 
	if (poll == SLIM_POLL_ERROR)
		TPageEditor_AbortFormat(self, self->fContextRoot);
	if (poll == SLIM_POLL_ERROR
		|| (poll == SLIM_POLL_DONE && timeout > 0	/* i.e. context_pix == slim_nil */
			&& (self->fEditorFlag & SLIM_EDITOR_APPENDFINISHED)
			&& self->fDirtyContexts <= 0)) {
		TPageEditor_FormatAppendedDone(self);
		draw = slim_true;
	}
	if (!draw)
		return SLIM_POLL_CONTINUE;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
draw_document:
#endif
	if (self->fClass->fDrawDelayPeriod < 0
			|| !delay_draw && slimGetTickCount() - self->fLastDrawTime > self->fClass->fDrawDelayPeriod){
		TPageEditor_UpdateDocumentSize(self);
		TPageDepot_MarkEventTargetListAsDirty(depot);
		TPageDepot_CollectBlinkerRect(depot);
		TPageDepot_ClearAllMarqueeSignal(depot);
		TPageLayout_CheckDelayedScroll(layout, slim_false);
		TPageDepot_HideChildren(depot);
		TPageLayout_AdjustVScroll(layout, slim_false);
		TPageLayout_AdjustHScroll(layout, slim_false);
		TPageEditor_Draw(self, slim_nil);
		TPageLayout_ScrollDone(layout);
		self->fLastDrawTime = slimGetTickCount();
	}else{
		self->fEditorFlag |= SLIM_EDITOR_DRAW_DELAYED;
	}
#else
	TPageEditor_UpdateDocumentSize(self);
	TPageDepot_MarkEventTargetListAsDirty(depot);
	TPageDepot_CollectBlinkerRect(depot);
	TPageDepot_ClearAllMarqueeSignal(depot);
	TPageLayout_CheckDelayedScroll(layout, slim_false);
	TPageDepot_HideChildren(depot);
	TPageLayout_AdjustVScroll(layout, slim_false);
	TPageLayout_AdjustHScroll(layout, slim_false);
	TPageEditor_Draw(self, slim_nil);
	TPageLayout_ScrollDone(layout);
#endif

	return SLIM_POLL_CONTINUE;
}

slim_pix
TPageEditor_ElementBoxPixForLayout(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix element_pix, root_pix, pix, box_pix;
	TEditorItem *item;

	root_pix = TPageEditor_Root(self);
	element_pix = in_element_pix;
	box_pix = slim_pix_nil;
	while (element_pix != slim_pix_nil && element_pix != root_pix) {
		pix = TPageEditor_ElementBoxPix(self, element_pix);
		if (pix != slim_pix_nil) {
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE)
				box_pix = item->uInline.fParagraphItem;
			else
				box_pix = pix;
			TPageEditor_UnlocateItem(self, pix);
		}
		if (box_pix != slim_pix_nil)
			break;
		element_pix = TPageEditor_ParentItem(self, element_pix);
	}
	return box_pix;
}

slim_bool
TPageEditor_ElementCheckFormatDone(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix;
	TEditorItem *item;
	slim_bool done;
	slim_int cmp;

	box_pix = TPageEditor_ElementBoxPixForLayout(self, in_element_pix);

	/* It is necessary to check fX, fY, fWidth, fHeight separately. */
	while (box_pix != slim_pix_nil) {
		item = TPageEditor_LockItem(self, box_pix);
		switch(item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_CONTEXT:
			if (item->uContext.fFormatCtx.fFormatFlag & (SLIM_EDITORCTX_NEEDPARTIALFORMAT|SLIM_EDITORCTX_NEEDREFORMAT)) {
				done = slim_false;
			} else if (item->uContext.fFormatCtx.fAppendedFormatTrav.fPix == slim_pix_nil) {
				done = slim_true;
			} else {
				cmp = TPageEditor_NodeCmp(self, box_pix, SLIM_DOWN,
					item->uContext.fFormatCtx.fAppendedFormatTrav.fPix,
					item->uContext.fFormatCtx.fAppendedFormatTrav.fDirection);
				SLIM_ASSERT(cmp != SLIM_NODE_CMP_DIFFERENT_TREE);
				if (cmp == SLIM_NODE_CMP_FOLLOWING)
					done = slim_false;
				else
					done = slim_true;
			}
			TPageEditor_UnlockItem(self, box_pix);
			return done;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (!(item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FORMATTED)) {
				TPageEditor_UnlockItem(self, box_pix);
				return slim_false;
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (!(item->uParagraph.fParaFlag & SLIM_EDITOR_PARA_FORMATTED)) {
				TPageEditor_UnlockItem(self, box_pix);
				return slim_false;
			}
			break;
		}
		TPageEditor_UnlockItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
	}
	return slim_true;
}
