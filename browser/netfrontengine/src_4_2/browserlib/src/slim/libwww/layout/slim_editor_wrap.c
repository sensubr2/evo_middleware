/*
	slim_editor_wrap.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

enum {
	SLIM_I18N_WRAP_REPLACED = SLIM_I18N_WRAP_USER_START
};

#define TEditorFormatContext_SaveParaFormatProgress(self, ml, mr, mmr, rw, pt, pb, nw, ls, ws, ib, bb, bl, cl)	\
	{																										\
		(self)->fParaFormatProgress.fParaFormatProgressFlag = SLIM_FLAG_NONE;								\
		if (nw)																								\
			(self)->fParaFormatProgress.fParaFormatProgressFlag |= SLIM_PARAFMTCTX_NOWRAP;					\
		if (ib)																								\
			(self)->fParaFormatProgress.fParaFormatProgressFlag |= SLIM_PARAFMTCTX_IMPLICIT_BREAK;			\
		if (bb)																								\
			(self)->fParaFormatProgress.fParaFormatProgressFlag |= SLIM_PARAFMTCTX_MORE_BREAKABLE_BORDER;	\
		if (bl)																								\
			(self)->fParaFormatProgress.fParaFormatProgressFlag |= SLIM_PARAFMTCTX_BREAK_LONG_WORD;			\
		(self)->fParaFormatProgress.fMinLeft = (ml);														\
		(self)->fParaFormatProgress.fMaxRight = (mr);														\
		(self)->fParaFormatProgress.fMaxMarginRight = (mmr);												\
		(self)->fParaFormatProgress.fRectWidth = (rw);														\
		(self)->fParaFormatProgress.fParaTop = (pt);														\
		(self)->fParaFormatProgress.fParaBottom = (pb);														\
		(self)->fParaFormatProgress.fLetterSpacing = (ls);													\
		(self)->fParaFormatProgress.fStyleWordSpacing = (ws);												\
		(self)->fParaFormatProgress.fClear = (cl);															\
	}

static void
PageEditor_SetBreakablePoint(TWordWrapState *in_state, slim_int in_off, slim_int in_at, slim_int in_x)
{
	in_state->fPrevBreakablePix = in_state->fCurPix;
	in_state->fPrevBreakableTextOff = in_off;
	in_state->fPrevBreakableAt = in_at;
	in_state->fPrevBreakableType = in_state->fItem->uObject.fType->fID;
	in_state->fX = in_x;
	in_state->fBreakLongWord = slim_false;
	in_state->fMoreBreakableBorder = slim_false;
	in_state->fTailSpacePix = in_state->fPrevSpacePix;
	in_state->fTailSpaceOff = in_state->fPrevSpaceOff;
	in_state->fTailSpaceWidth = in_state->fPrevSpaceWidth;
}

static void
TPageEditor_UpdateWordWidth(TPageEditor *self, TWordWrapState *in_state, slim_char *in_s)
{
	TI18NCharLenInfo chlen_info;
	SLIM_ASSERT(in_state->fWordHead != slim_nil);
	SLIM_ASSERT(in_s != slim_nil);
	if (in_state->fWordHead == in_s)
		return;
	TI18NCharLenInfo_Init(&chlen_info, in_state->fCharSet);
	in_state->fWordWidth += TPageDepot_GetCharsWidth(TPageEditor_PageDepot(self), in_state->fLockedPageFont,
		in_state->fWordHead, (in_s - in_state->fWordHead), in_state->fCharSet, &chlen_info);
	in_state->fWordWidth += in_state->fLetters * in_state->fLetterSpacing;
	PageEditor_ClearSpacePosition(in_state);
	in_state->fWordHead = slim_nil;
	in_state->fLetters = 0;
	/* Ugh!: approximate */
	if (in_state->fFitWidth < in_state->fCurEditorItem_TextHeight)
		in_state->fFitWidth = in_state->fCurEditorItem_TextHeight;
}

static slim_bool
TPageEditor_CheckWordTail(TPageEditor *self, TWordWrapState *in_state, slim_char *in_s,
						  slim_char *in_newhead, slim_int in_wordspacing)
{
	slim_int off, text_off, break_at;
	slim_pix text_pix;

	/* wordtail */
	if (in_state->fWordHead)
		TPageEditor_UpdateWordWidth(self, in_state, in_s);
	text_pix = TEditorItem_ParentItem(in_state->fItem);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, slim_nil);
	if (in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		off = in_s - in_state->fContent;
	} else {
		off = TPageEditor_CalcTextFragOutlineOffset(self, in_state->fCurPix, in_s - in_state->fEditorContent);
	}
	break_at = in_newhead ? SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE : SLIM_EDITOR_WRAP_BREAK_TEXT_BOTH;
	if (!in_state->fNoWrap && in_state->fX + in_state->fWordWidth > in_state->fAvailWidth){
		/* wordwrap at the middle of the last word */
		if (in_state->fPrevBreakablePix == slim_pix_nil) {
			PageEditor_SetBreakablePoint(in_state, off - text_off, break_at, in_state->fX + in_state->fWordWidth);
		}
		return slim_true;
	}
	PageEditor_SetBreakablePoint(in_state, off - text_off, break_at, in_state->fX + in_state->fWordWidth);
	if (!in_state->fNoWrap && in_state->fX + in_wordspacing >= in_state->fAvailWidth){
		/* wordwrap at the spece after the last word */
		return slim_true;
	}
	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
		in_state->fX += in_wordspacing;
		in_state->fWordWidth = 0;
	}else{
		in_state->fWordWidth = in_wordspacing;
	}
	in_state->fPrevSpaceWidthInWord = 0;
	in_state->fWordHead = in_newhead;
	in_state->fLetters = 0;
	return slim_false;
}

static void
TPageEditor_ChopHeadSpace(TPageEditor *self, TWordWrapState *in_state, slim_char *in_s)
{
	slim_int off;
	slim_int diff;

	/* cut off redundant spaces, e.g. "foo <span> bar" */
	SLIM_ASSERT(in_state->fIsTextHead);
	if (in_state->fItem->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
		off = in_s - in_state->fEditorContent;
	} else {
		off = in_s - in_state->fContent;
	}
	diff = off - in_state->fItem->uTextFragmentBase.fText.off;
	in_state->fItem->uTextFragmentBase.fText.len -= diff;
	in_state->fItem->uTextFragmentBase.fText.off = off;
	if (in_state->fItem->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
		in_state->fItem->uTextFragment_Editor.fOutlineText.len -= diff;
		in_state->fItem->uTextFragment_Editor.fOutlineText.off += diff;
	}
}

static void
PageEditor_SetSpacePosition(TWordWrapState *in_state, slim_char *in_s, slim_int in_width)
{
	SLIM_ASSERT((in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
				|| (in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR));
	in_state->fPrevSpacePix = in_state->fCurPix;
	if (in_state->fItem->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
		in_state->fPrevSpaceOff = in_s - (in_state->fEditorContent + in_state->fItem->uTextFragment_Editor.fText.off);
	} else {
		in_state->fPrevSpaceOff = in_s - (in_state->fContent + in_state->fItem->uTextFragment.fText.off);
	}
	in_state->fPrevSpaceWidth = in_width;
	in_state->fPrevSpaceWidthInWord = in_width;
}

void
PageEditor_ClearSpacePosition(TWordWrapState *in_state)
{
	in_state->fPrevSpacePix = slim_pix_nil;
	in_state->fPrevSpaceOff = 0;
	in_state->fPrevSpaceWidth = 0;
	in_state->fPrevSpaceWidthInWord = 0;
}

static slim_pix
TPageEditor_BlockMarkToElement(TPageEditor *self, slim_pix in_box_pix, slim_int in_type)
{
	TEditorItem *item;
	slim_pix element_pix, floatbase_pix, block_pix;

	SLIM_ASSERT(in_box_pix != slim_pix_nil);
	element_pix = floatbase_pix = block_pix = slim_pix_nil;
	switch (in_type) {
	case SLIM_EDITOR_TYPEID_FLOATMARK:
		item = TPageEditor_LocateItem(self, in_box_pix);
		floatbase_pix = item->uFloatMark.fFloatBase;
		TPageEditor_UnlocateItem(self, in_box_pix);
		block_pix = TPageEditor_FirstChild(self, floatbase_pix);
		break;
	case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
		item = TPageEditor_LocateItem(self, in_box_pix);
		floatbase_pix = item->uAbsoluteMark.fFloatBase;
		TPageEditor_UnlocateItem(self, in_box_pix);
		block_pix = TPageEditor_FirstChild(self, floatbase_pix);
		break;
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		item = TPageEditor_LocateItem(self, in_box_pix);
		floatbase_pix = item->uInlineBlockMark.fFloatBase;
		TPageEditor_UnlocateItem(self, in_box_pix);
		block_pix = TPageEditor_FirstChild(self, floatbase_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	item = TPageEditor_LocateItem(self, block_pix);
	element_pix = item->uBlock.fElement;
	SLIM_ASSERT(element_pix != slim_pix_nil);
	TPageEditor_UnlocateItem(self, block_pix);

	return element_pix;
}

static slim_int
TPageEditor_InlineOutlineExt(TPageEditor *self, slim_pix in_inline_pix)
{
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	slim_int outline_ext;

	disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_inline_pix);
	if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
		outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
	else
		outline_ext = 0;
	TPageEditor_UnlocateInlineDisplayStyleEx(self, in_inline_pix);

	return outline_ext;
}

/* almost the same as TPageEditor_Determine2InlineVPosition() */
static void
TPageEditor_CalcLineOutlineHangHeight(TPageEditor *self, TEditorStyle_InlineEx *in_style_ex,
									  slim_int in_item_y, slim_int in_item_height, slim_int in_outline_ext,
									  slim_bool in_is_replaced, slim_int *out_item_top, slim_int *out_item_bottom)
{
	slim_int y, top, bottom;

	SLIM_ASSERT(in_outline_ext >= 0);
	y = in_item_y;

	if (in_is_replaced) {
		top = y;
		bottom = y + in_item_height;
		if (in_style_ex->fMargin[SLIM_STYLE_TOP] < in_outline_ext)
			top = top + in_style_ex->fMargin[SLIM_STYLE_TOP] - in_outline_ext;
		if (in_style_ex->fMargin[SLIM_STYLE_BOTTOM] < in_outline_ext)
			bottom = bottom - in_style_ex->fMargin[SLIM_STYLE_BOTTOM] + in_outline_ext;
	} else {
		top = y - in_outline_ext;
		bottom = y + in_item_height + in_outline_ext;
	}

	*out_item_top = top;
	*out_item_bottom = bottom;
}

static void
TPageEditor_UpdateInlineHang(TPageEditor *self, TEditorItem_Inline *in_inline_item,
							 slim_pix in_inline_pix, slim_pix in_root_inline_pix,
							 slim_int in_para_x, slim_int in_para_y, slim_bool in_open,
							 slim_int in_item_left, slim_int in_item_left_margin,
							 slim_int in_item_right, slim_int in_item_right_margin,
							 slim_int in_item_top, slim_int in_item_bottom,
							 slim_int *inout_items_left, slim_int *inout_items_right,
							 slim_int *inout_items_top, slim_int *inout_items_bottom)
{
	TEditorItem_InlineContext *inline_ctx;
	slim_pix pix;
	slim_int temp;
	slim_bool update_ctx;

	if (in_inline_item->fInlineContext != slim_pix_nil) {
		if (in_root_inline_pix == slim_pix_nil) {
			/* update all of inline contexts */
			update_ctx = slim_true;
		} else {
			/* update only inline contexts descendants of in_root_inline_pix */
			pix = in_inline_pix;
			update_ctx = slim_false;
			while (pix != slim_pix_nil) {
				if (pix == in_root_inline_pix) {
					update_ctx = slim_true;
					break;
				}
				pix = TPageEditor_ParentItem(self, pix);
			}
		}
	} else {
		update_ctx = slim_false;
	}

	if (inout_items_left != slim_nil && inout_items_right != slim_nil) {
		if (in_item_left_margin < 0)
			in_item_left += in_item_left_margin;
		if (in_item_right_margin < 0)
			in_item_right -= in_item_right_margin;

		if (*inout_items_left > in_item_left)
			*inout_items_left = in_item_left;
		if (*inout_items_right < in_item_right)
			*inout_items_right = in_item_right;

		if (update_ctx) {
			inline_ctx = TPageEditor_LocateItem(self, in_inline_item->fInlineContext);
			in_item_left += in_para_x;
			in_item_right += in_para_x;
			if (in_open && (in_inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE)) {
				inline_ctx->fBoundRect.fX = in_item_left;
				inline_ctx->fBoundRect.fWidth = in_item_right - in_item_left;
			} else {
				temp = inline_ctx->fBoundRect.fX + inline_ctx->fBoundRect.fWidth;
				inline_ctx->fBoundRect.fX = SLIM_MIN(inline_ctx->fBoundRect.fX, in_item_left);
				inline_ctx->fBoundRect.fWidth = SLIM_MAX(temp, in_item_right) - inline_ctx->fBoundRect.fX;
			}
			TPageEditor_UnlocateItem(self, in_inline_item->fInlineContext);
		}
	}
	if (inout_items_top != slim_nil && inout_items_bottom != slim_nil) {
		if (*inout_items_top > in_item_top)
			*inout_items_top = in_item_top;
		if (*inout_items_bottom < in_item_bottom)
			*inout_items_bottom = in_item_bottom;

		if (update_ctx) {
			inline_ctx = TPageEditor_LocateItem(self, in_inline_item->fInlineContext);
			in_item_top += in_para_y;
			in_item_bottom += in_para_y;
			if (in_open && (in_inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE)) {
				inline_ctx->fBoundRect.fY = in_item_top;
				inline_ctx->fBoundRect.fHeight = in_item_bottom - in_item_top;
			} else {
				temp = inline_ctx->fBoundRect.fY + inline_ctx->fBoundRect.fHeight;
				inline_ctx->fBoundRect.fY = SLIM_MIN(inline_ctx->fBoundRect.fY, in_item_top);
				inline_ctx->fBoundRect.fHeight = SLIM_MAX(temp, in_item_bottom) - inline_ctx->fBoundRect.fY;
			}
			TPageEditor_UnlocateItem(self, in_inline_item->fInlineContext);
		}
	}
}

/* this function is based on TPageEditor_Determine2InlinePosition() */
void
TPageEditor_UpdateLineOutlineHangs(TPageEditor *self, TEditorItem_Line *in_line, slim_pix in_root_inline_pix,
								   slim_int in_para_x, slim_int in_para_y, slim_int *out_left, slim_int *out_right,
								   slim_int *out_underhang, slim_int *out_overhang, slim_bool *out_need_reformat)
{
	TEditorItem *item;
	TEditorItem_Text *text;
	TEditorItem_Inline *inline_item;
	TEditorItem_CloseInline *close_item;
	TEditorStyle_InlineEx *style_ex;
	slim_int top, bottom, outline_ext;
	slim_int items_left_x, items_right_x, items_top_y, items_bottom_y;
	slim_pix pix, text_pix, element_pix;

	*out_need_reformat = slim_false;
	items_top_y = in_line->fRect.fY;
	items_bottom_y = in_line->fRect.fY + in_line->fRect.fHeight;
	items_left_x = in_line->fRect.fX;
	items_right_x = in_line->fRect.fX + in_line->fRect.fWidth;

	pix = in_line->fStartItem;
	for (;;) {
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			text_pix = TEditorItem_ParentItem(item);
			text = TPageEditor_LocateItem(self, text_pix);
			outline_ext = TPageEditor_InlineOutlineExt(self, text->fInline);
			inline_item = TPageEditor_LocateItem(self, text->fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, text->fInline);
			TPageEditor_CalcLineOutlineHangHeight(self, style_ex, item->uTextFragmentBase.fY,
				item->uTextFragmentBase.fHeight, outline_ext, slim_false, &top, &bottom);
			TPageEditor_UpdateInlineHang(self, inline_item, text->fInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_false,
				item->uTextFragmentBase.fX, 0,
				item->uTextFragmentBase.fX + item->uTextFragmentBase.fWidth, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, text->fInline);
			TPageEditor_UnlocateItem(self, text->fInline);
			TPageEditor_UnlocateItem(self, text_pix);
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			outline_ext = TPageEditor_InlineOutlineExt(self, item->uReplaced.fInline);
			inline_item = TPageEditor_LocateItem(self, item->uReplaced.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uReplaced.fInline);
			TPageEditor_CalcLineOutlineHangHeight(self, style_ex, item->uReplaced.fRect.fY,
				item->uReplaced.fRect.fHeight, outline_ext, slim_true, &top, &bottom);
			TPageEditor_UpdateInlineHang(self, inline_item, item->uReplaced.fInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_true,
				item->uReplaced.fRect.fX, style_ex->fMargin[SLIM_STYLE_LEFT] - outline_ext,
				item->uReplaced.fRect.fX + item->uReplaced.fRect.fWidth, style_ex->fMargin[SLIM_STYLE_RIGHT] - outline_ext,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, item->uReplaced.fInline);
			TPageEditor_UnlocateItem(self, item->uReplaced.fInline);
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			outline_ext = TPageEditor_InlineOutlineExt(self, item->uOpenInline.fInline);
			inline_item = TPageEditor_LocateItem(self, item->uOpenInline.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uOpenInline.fInline);
			TPageEditor_CalcLineOutlineHangHeight(self, style_ex, item->uOpenInline.fRect.fY,
				item->uOpenInline.fRect.fHeight, outline_ext, slim_false, &top, &bottom);
			TPageEditor_UpdateInlineHang(self, inline_item, item->uOpenInline.fInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_true,
				item->uOpenInline.fRect.fX, style_ex->fMargin[SLIM_STYLE_LEFT] - outline_ext,
				SLIM_MAX(item->uOpenInline.fRect.fX + item->uOpenInline.fRect.fWidth, item->uOpenInline.fBGRight) + outline_ext, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, item->uOpenInline.fInline);
			TPageEditor_UnlocateItem(self, item->uOpenInline.fInline);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			outline_ext = TPageEditor_InlineOutlineExt(self, item->uCloseInline.fInline);
			inline_item = TPageEditor_LocateItem(self, item->uCloseInline.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uCloseInline.fInline);
			/* top & bottom is already updated at OpenInline or CloseInlineBGMark */
			TPageEditor_UpdateInlineHang(self, inline_item, item->uCloseInline.fInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_false,
				SLIM_MIN(item->uCloseInline.fRect.fX, item->uCloseInline.fBGLeft) - outline_ext, 0,
				item->uCloseInline.fRect.fX + item->uCloseInline.fRect.fWidth, style_ex->fMargin[SLIM_STYLE_RIGHT] - outline_ext,
				0, 0, &items_left_x, &items_right_x, slim_nil, slim_nil);
			TPageEditor_UnlocateInlineStyleEx(self, item->uCloseInline.fInline);
			TPageEditor_UnlocateItem(self, item->uCloseInline.fInline);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
			close_item = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
			outline_ext = TPageEditor_InlineOutlineExt(self, close_item->fInline);
			inline_item = TPageEditor_LocateItem(self, close_item->fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, close_item->fInline);
			TPageEditor_CalcLineOutlineHangHeight(self, style_ex, close_item->fRect.fY,
				close_item->fRect.fHeight, outline_ext, slim_false, &top, &bottom);
			/* left & right will be updated at CloseInline */
			TPageEditor_UpdateInlineHang(self, inline_item, item->uCloseInlineBGMark.fCloseInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_false,
				0, 0, 0, 0,
				top, bottom, slim_nil, slim_nil, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, close_item->fInline);
			TPageEditor_UnlocateItem(self, close_item->fInline);
			TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
			break;
		case SLIM_EDITOR_TYPEID_LINEBGMARK:
			outline_ext = TPageEditor_InlineOutlineExt(self, item->uLineBGMark.fInline);
			inline_item = TPageEditor_LocateItem(self, item->uLineBGMark.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uLineBGMark.fInline);
			TPageEditor_CalcLineOutlineHangHeight(self, style_ex, item->uLineBGMark.fY,
				item->uLineBGMark.fHeight, outline_ext, slim_false, &top, &bottom);
			TPageEditor_UpdateInlineHang(self, inline_item, item->uLineBGMark.fInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_false,
				in_line->fRect.fX - outline_ext, 0,
				in_line->fRect.fX + in_line->fRect.fWidth + outline_ext, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, item->uLineBGMark.fInline);
			TPageEditor_UnlocateItem(self, item->uLineBGMark.fInline);
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			element_pix = TPageEditor_BlockMarkToElement(self, pix, item->uObject.fType->fID);
			if (TPageEditor_HasInheritedOutlineSize(self, element_pix)) {
				*out_need_reformat = slim_true;
				TPageEditor_UnlocateItem(self, pix);
				return;
			}
			break;
		case SLIM_EDITOR_TYPEID_MARKER:
			inline_item = TPageEditor_LocateItem(self, item->uMarker.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uMarker.fInline);
			TPageEditor_CalcLineOutlineHangHeight(self, style_ex, item->uMarker.fRect.fY,
				item->uMarker.fRect.fHeight, 0, slim_false, &top, &bottom);
			TPageEditor_UpdateInlineHang(self, inline_item, item->uMarker.fInline, in_root_inline_pix,
				in_para_x, in_para_y, slim_false,
				item->uMarker.fRect.fX, 0,
				item->uMarker.fRect.fX + item->uMarker.fRect.fWidth, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, item->uMarker.fInline);
			TPageEditor_UnlocateItem(self, item->uMarker.fInline);
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (pix == in_line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	*out_left = items_left_x;
	*out_right = items_right_x;
	*out_underhang = in_line->fRect.fY - items_top_y;
	*out_overhang = items_bottom_y - (in_line->fRect.fY + in_line->fRect.fHeight);
}

/* if you modify this function, please reflect the same change to TPageEditor_CheckParagraphOutlineHangs().*/
static slim_bool
TPageEditor_UpdateParagraphOutlineHangs(TPageEditor *self, slim_pix in_para_pix, slim_pix in_root_inline_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Paragraph *para;
	TEditorItem_Line *line;
	TEditorParagraphInfoEx *info_ex;
	slim_pix line_pix;
	slim_int left, right, uh, oh, min_left, max_right;
	slim_int para_top, para_bottom, para_left, para_right, temp_value;
	slim_bool ok, need_reformat = slim_false;

	*out_need_reformat = slim_false;
	para = TPageEditor_LockItem(self, in_para_pix);

	if (para->fInfoEx != slim_pix_nil) {
		info_ex = TPageEditor_LocateItem(self, para->fInfoEx);
		slim_memset(info_ex, 0, sizeof(TEditorParagraphInfoEx));
		TPageEditor_UnlocateItem(self, para->fInfoEx);
	}
	min_left = max_right = 0;
	para_top = para_bottom = para->fRect.fY;

	SLIM_ASSERT(TEditorItem_FirstChild(para) != slim_pix_nil);
	line_pix = TPageEditor_FirstChild(self, para->fLineList);

	if (line_pix == slim_pix_nil) {
		slim_int type;
		slim_pix pix, element_pix;
		pix = TPageEditor_FirstChild(self, in_para_pix);
		while (pix != slim_pix_nil) {
			type = TPageEditor_ItemTypeID(self, pix);
			switch (type) {
			case SLIM_EDITOR_TYPEID_FLOATMARK:
			case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
				element_pix = TPageEditor_BlockMarkToElement(self, pix, type);
				if (TPageEditor_HasInheritedOutlineSize(self, element_pix)) {
					*out_need_reformat = slim_true;
					goto normal_exit;
				}
				break;
			}
			pix = TPageEditor_NextItem(self, pix);
		}
		goto normal_exit;
	}

	while (line_pix != slim_pix_nil) {
		line = TPageEditor_LockItem(self, line_pix);
		TPageEditor_UpdateLineOutlineHangs(self, line, in_root_inline_pix,
			para->fRect.fX, para->fRect.fY, &left, &right, &uh, &oh, &need_reformat);
		if (need_reformat) {
			TPageEditor_UnlockItem(self, line_pix);
			*out_need_reformat = slim_true;
			goto normal_exit;
		}
		ok = TPageEditor_SetParagraphMaxLineHangHeight(self, in_para_pix, uh, oh);
		if (ok) {
			if (uh < 0)
				uh = 0;
			temp_value = para->fRect.fY + line->fRect.fY - uh;
			if (para_top > temp_value)
				para_top = temp_value;
			if (oh < 0)
				oh = 0;
			temp_value = para->fRect.fY + line->fRect.fY + line->fRect.fHeight + oh;
			if (para_bottom < temp_value)
				para_bottom = temp_value;
		} else {
			TPageEditor_UnlockItem(self, line_pix);
			goto error_exit;
		}
		TPageEditor_UnlockItem(self, line_pix);
		if (min_left > left)
			min_left = left;
		if (max_right < right)
			max_right = right;
		line_pix = TPageEditor_NextItem(self, line_pix);
	}
	para_left = para->fRect.fX + min_left;
	para_right = para->fRect.fX + max_right;
	if (!TPageEditor_PropagateHangs(self, in_para_pix, para_left, para_right, para_top, para_bottom)) {
		goto error_exit;
	}

normal_exit:
	TPageEditor_UnlockItem(self, in_para_pix);
	return slim_true;

error_exit:
	TPageEditor_UnlockItem(self, in_para_pix);
	return slim_false;
}

/* if you modify this function, please reflect the same change to TPageEditor_CheckInlineOutlineHangs().*/
slim_bool
TPageEditor_UpdateInlineOutlineHangs(TPageEditor *self, slim_pix in_box_pix, slim_bool *out_need_reformat)
{
	TEditorItem *item, *para_item;
	TEditorItem_InlineContext *inline_ctx;
	slim_pix inline_pix, inline_ctx_pix, para_item_pix, start_para_pix, end_para_pix, pix, element_pix;
	slim_int type;
	slim_bool need_reformat = slim_false;

	*out_need_reformat = slim_false;
	inline_pix = in_box_pix;
	item = TPageEditor_LocateItem(self, inline_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	para_item_pix = item->uInline.fParagraphItem;
	inline_ctx_pix = item->uInline.fInlineContext;
	TPageEditor_UnlocateItem(self, inline_pix);

	if (para_item_pix == slim_pix_nil)
		return slim_true;
	if (inline_ctx_pix != slim_pix_nil) {
		inline_ctx = TPageEditor_LocateItem(self, inline_ctx_pix);
		inline_pix = inline_ctx->fInlinePix;
		TPageEditor_UnlocateItem(self, inline_ctx_pix);
		item = TPageEditor_LocateItem(self, inline_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		para_item_pix = item->uInline.fParagraphItem;
		TPageEditor_UnlocateItem(self, inline_pix);
	}
	start_para_pix = end_para_pix = TPageEditor_AncestorParagraph(self, para_item_pix);
	if (start_para_pix == slim_pix_nil)
		return slim_true;
	para_item = TPageEditor_LocateItem(self, para_item_pix);
	if (para_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE) {
		if (para_item->uOpenInline.fCloseInline != slim_pix_nil) {
			end_para_pix = TPageEditor_AncestorParagraph(self, para_item->uOpenInline.fCloseInline);
			if (end_para_pix == slim_pix_nil) {
				TPageEditor_UnlocateItem(self, para_item_pix);
				return slim_true;
			}
		} else {
			end_para_pix = slim_pix_nil;
		}
	}
	TPageEditor_UnlocateItem(self, para_item_pix);

	pix = start_para_pix;
	while (pix != slim_pix_nil) {
		type = TPageEditor_ItemTypeID(self, pix);
		if (type == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			if (!TPageEditor_UpdateParagraphOutlineHangs(self, pix, inline_pix, &need_reformat))
				return slim_false;
			if (need_reformat) {
				*out_need_reformat = slim_true;
				return slim_true;
			}
		} else if (type == SLIM_EDITOR_TYPEID_BLOCK) {
			item = TPageEditor_LocateItem(self, pix);
			element_pix = item->uBlock.fElement;
			SLIM_ASSERT(element_pix != slim_pix_nil);
			TPageEditor_UnlocateItem(self, pix);
			if (TPageEditor_HasInheritedOutlineSize(self, element_pix)) {
				*out_need_reformat = slim_true;
				return slim_true;
			}
		}
		if (pix == end_para_pix)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
	return slim_true;
}

static void
TPageEditor_CheckLineOutlineHangs(TPageEditor *self, TEditorItem_Line *in_line, slim_pix in_target_inline_pix, slim_bool *out_need_reformat)
{
	TEditorItem *item;
	TEditorItem_Inline *inline_item;
	slim_pix pix, element_pix, parent_inline_pix;

	*out_need_reformat = slim_false;
	pix = in_line->fStartItem;
	for (;;) {
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			parent_inline_pix = TPageEditor_ParentItem(self, item->uReplaced.fInline);
			if (parent_inline_pix == in_target_inline_pix) {
				inline_item = TPageEditor_LocateItem(self, item->uReplaced.fInline);
				if (TPageEditor_HasInheritedOutlineSize(self, inline_item->fElement))
					*out_need_reformat = slim_true;
				TPageEditor_UnlocateItem(self, item->uReplaced.fInline);
			}
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			parent_inline_pix = TPageEditor_ParentItem(self, item->uOpenInline.fInline);
			if (parent_inline_pix == in_target_inline_pix) {
				inline_item = TPageEditor_LocateItem(self, item->uOpenInline.fInline);
				if (TPageEditor_HasInheritedOutlineSize(self, inline_item->fElement))
					*out_need_reformat = slim_true;
				TPageEditor_UnlocateItem(self, item->uReplaced.fInline);
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			element_pix = TPageEditor_BlockMarkToElement(self, pix, item->uObject.fType->fID);
			if (TPageEditor_HasInheritedOutlineSize(self, element_pix))
				*out_need_reformat = slim_true;
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (pix == in_line->fEndItem || *out_need_reformat)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
}

/* if you modify this function, please reflect the same change to TPageEditor_UpdateParagraphOutlineHangs().*/
static void
TPageEditor_CheckParagraphOutlineHangs(TPageEditor *self, slim_pix in_para_pix, slim_pix in_target_inline_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Paragraph *para;
	TEditorItem_Line *line;
	slim_pix line_pix;
	slim_bool need_reformat = slim_false;

	*out_need_reformat = slim_false;
	para = TPageEditor_LockItem(self, in_para_pix);

	SLIM_ASSERT(TEditorItem_FirstChild(para) != slim_pix_nil);
	line_pix = TPageEditor_FirstChild(self, para->fLineList);

	if (line_pix == slim_pix_nil) {
		slim_int type;
		slim_pix pix, element_pix;
		pix = TPageEditor_FirstChild(self, in_para_pix);
		while (pix != slim_pix_nil) {
			type = TPageEditor_ItemTypeID(self, pix);
			switch (type) {
			case SLIM_EDITOR_TYPEID_FLOATMARK:
			case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
				element_pix = TPageEditor_BlockMarkToElement(self, pix, type);
				if (TPageEditor_HasInheritedOutlineSize(self, element_pix)) {
					*out_need_reformat = slim_true;
					goto normal_exit;
				}
				break;
			}
			pix = TPageEditor_NextItem(self, pix);
		}
		goto normal_exit;
	}

	while (line_pix != slim_pix_nil) {
		line = TPageEditor_LockItem(self, line_pix);
		TPageEditor_CheckLineOutlineHangs(self, line, in_target_inline_pix, &need_reformat);
		if (need_reformat) {
			TPageEditor_UnlockItem(self, line_pix);
			*out_need_reformat = slim_true;
			goto normal_exit;
		}
		TPageEditor_UnlockItem(self, line_pix);
		line_pix = TPageEditor_NextItem(self, line_pix);
	}

normal_exit:
	TPageEditor_UnlockItem(self, in_para_pix);
}

/* if you modify this function, please reflect the same change to TPageEditor_UpdateInlineOutlineHangs().*/
void
TPageEditor_CheckInlineOutlineHangs(TPageEditor *self, slim_pix in_box_pix, slim_bool *out_need_reformat)
{
	TEditorItem *item, *para_item;
	slim_pix inline_pix, para_item_pix, start_para_pix, end_para_pix, pix, element_pix, target_inline_pix;
	slim_int type;
	slim_bool need_reformat = slim_false;

	*out_need_reformat = slim_false;
	inline_pix = in_box_pix;
	item = TPageEditor_LocateItem(self, inline_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	para_item_pix = item->uInline.fParagraphItem;
	TPageEditor_UnlocateItem(self, inline_pix);

	if (para_item_pix == slim_pix_nil)
		return;
	type = TPageEditor_ItemTypeID(self, para_item_pix);
	if (type != SLIM_EDITOR_TYPEID_OPENINLINE) {
		if (type == SLIM_EDITOR_TYPEID_FLOATMARK || type == SLIM_EDITOR_TYPEID_ABSOLUTEMARK ||
			type == SLIM_EDITOR_TYPEID_INLINEBLOCKMARK) {
			element_pix = TPageEditor_BlockMarkToElement(self, para_item_pix, item->uObject.fType->fID);
			if (TPageEditor_HasInheritedOutlineSize(self, element_pix))
				*out_need_reformat = slim_true;
		}
		return;
	}

	start_para_pix = end_para_pix = TPageEditor_AncestorParagraph(self, para_item_pix);
	if (start_para_pix == slim_pix_nil)
		return;
	para_item = TPageEditor_LocateItem(self, para_item_pix);
	target_inline_pix = para_item->uOpenInline.fInline;
	if (para_item->uOpenInline.fCloseInline != slim_pix_nil) {
		end_para_pix = TPageEditor_AncestorParagraph(self, para_item->uOpenInline.fCloseInline);
		if (end_para_pix == slim_pix_nil)
			end_para_pix = start_para_pix;
	}
	TPageEditor_UnlocateItem(self, para_item_pix);

	pix = start_para_pix;
	while (pix != slim_pix_nil) {
		type = TPageEditor_ItemTypeID(self, pix);
		if (type == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			TPageEditor_CheckParagraphOutlineHangs(self, pix, target_inline_pix, &need_reformat);
			if (need_reformat) {
				*out_need_reformat = slim_true;
				return;
			}
		} else if (type == SLIM_EDITOR_TYPEID_BLOCK) {
			item = TPageEditor_LocateItem(self, pix);
			element_pix = item->uBlock.fElement;
			SLIM_ASSERT(element_pix != slim_pix_nil);
			TPageEditor_UnlocateItem(self, pix);
			if (TPageEditor_HasInheritedOutlineSize(self, element_pix)) {
				*out_need_reformat = slim_true;
				return;
			}
		}
		if (pix == end_para_pix)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
}

static void
TPageEditor_ChopTailSpace(TPageEditor *self, TWordWrapState *in_state, TEditorItem_Line *in_line)
{
	slim_pix pix;
	TEditorItem *item;
	TEditorItem_FloatBase *fb;

	pix = in_state->fTailSpacePix;
	if (pix == slim_pix_nil)
		return;
	for (;;) {
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			if (pix == in_state->fTailSpacePix) {
				SLIM_ASSERT(in_state->fTailSpaceOff < item->uTextFragmentBase.fText.len);
				if (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
					item->uTextFragment_Editor.fOutlineText.len -= item->uTextFragment_Editor.fText.len - in_state->fTailSpaceOff;
				}
				item->uTextFragmentBase.fText.len = in_state->fTailSpaceOff;
				item->uTextFragmentBase.fWidth -= in_state->fTailSpaceWidth;
				SLIM_ASSERT(item->uTextFragmentBase.fWidth >= 0);
			} else {
				item->uTextFragmentBase.fX -= in_state->fTailSpaceWidth;
			}
			break;
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			item->uAbsoluteMark.fX -= in_state->fTailSpaceWidth;
			if (item->uAbsoluteMark.fFloatBase != slim_pix_nil) {
				fb = TPageEditor_LocateItem(self, item->uAbsoluteMark.fFloatBase);
				if (fb->fCoordRelativeToX == in_state->fParagraphPix)
					fb->fX -= in_state->fTailSpaceWidth;
				TPageEditor_UnlocateItem(self, item->uAbsoluteMark.fFloatBase);
			}
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			item->uInlineBase.fRect.fX -= in_state->fTailSpaceWidth;
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (pix == in_line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
	in_state->fX -= in_state->fTailSpaceWidth;
}

static slim_bool
TPageEditor_CheckWordWrapSHY(TPageEditor *self, TWordWrapState *in_state, slim_char *in_s)
{
	slim_int ww, off, text_off;
	slim_pix text_pix;

	SLIM_ASSERT(in_state->fWordHead == slim_nil);
	in_state->fWordHead = in_s;
	in_state->fLetters = 0;
	/* the implementation is very dirty... */
	/* customized CheckWordTail */
	ww = in_state->fWordWidth;
	TPageEditor_UpdateWordWidth(self, in_state, in_s + 1);
	text_pix = TEditorItem_ParentItem(in_state->fItem);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, slim_nil);

	SLIM_ASSERT(in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT);
	off = in_s + 1 - in_state->fContent;

	if (!in_state->fNoWrap && in_state->fX + in_state->fWordWidth > in_state->fAvailWidth){
		/* wordwrap at the middle of the last word */
		if (in_state->fPrevBreakablePix == slim_pix_nil){
			PageEditor_SetBreakablePoint(in_state, off - text_off, SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE,
										 in_state->fX + in_state->fWordWidth);
		}
		return slim_true;
	}
	in_state->fWordWidth = ww;
	PageEditor_SetBreakablePoint(in_state, off - text_off, SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE,
								 in_state->fX + in_state->fWordWidth);
	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
	}
	in_state->fWordWidth = 0;
	in_state->fPrevSpaceWidthInWord = 0;
	in_state->fIsTextHead = slim_false;
	PageEditor_ClearSpacePosition(in_state);
	in_state->fWordHead = in_s + 1;
	in_state->fLetters = 0;
	return slim_false;
}

static slim_bool
TPageEditor_CheckWordWrapChar(TPageEditor *self, TWordWrapState *in_state,
							  slim_char *in_s, slim_int in_len)
{
	slim_int letter, off, text_off;
	slim_pix text_pix;

	if (in_state->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_SHY)
		return TPageEditor_CheckWordWrapSHY(self, in_state, in_s);
	if (*in_s == SLIM_INTERNAL_NEWLINE) {
		in_state->fBreakAtParaSeparator = slim_true;
		if (TBrowserPane_IsFitIntoPane(self->fPane) &&
				TPageEditor_CheckWordTail(self, in_state, in_s, slim_nil, 0))
			return slim_true;
		if (in_state->fWordHead)
			TPageEditor_UpdateWordWidth(self, in_state, in_s);
		text_pix = TEditorItem_ParentItem(in_state->fItem);
		SLIM_ASSERT(text_pix != slim_pix_nil);
		TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, slim_nil);
		if (in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			off = in_s - in_state->fContent;
		} else {
			off = TPageEditor_CalcTextFragOutlineOffset(self, in_state->fCurPix, in_s - in_state->fEditorContent);
		}
		PageEditor_SetBreakablePoint(in_state, off - text_off, SLIM_EDITOR_WRAP_BREAK_TEXT_BOTH,
									 in_state->fX + in_state->fWordWidth);
		return slim_true;
	}

	letter = SLIM_I18N_WRAP_LETTER;
	if (in_state->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_NBSP) {
		/* nop */
	} else if (in_len == 1 && slim_iswhite(*in_s)) {
		if (!in_state->fPreFormat)
			letter = SLIM_I18N_WRAP_WHITE;
	} else {
		letter = CharSet_WrapClass(in_s, in_len, in_state->fCharSet, in_state->fEnableKinsoku && !in_state->fBreakLongWord && !in_state->fNoWrap);
	}

	if (letter == SLIM_I18N_WRAP_WHITE){

		/* whites */

		if (!in_state->fIsTextHead) {
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_LETTER: case SLIM_I18N_WRAP_NOT_BOL:
			case SLIM_I18N_WRAP_WIDE_LETTER: case SLIM_I18N_WRAP_WIDE_NOT_BOL:
			case SLIM_I18N_WRAP_REPLACED:
				if (!in_state->fNoWrap) {
					if (TPageEditor_CheckWordTail(self, in_state, in_s, slim_nil, in_state->fWordSpacing))
						return slim_true;
					PageEditor_SetSpacePosition(in_state, in_s, in_state->fWordSpacing);
					if (in_state->fMeasuring)
						in_state->fPrevSpaceWidthInWord = 0;
					break;
				}
				/* fall through */
			case SLIM_I18N_WRAP_NOT_EOL: case SLIM_I18N_WRAP_WIDE_NOT_EOL:
				if (in_state->fWordHead)
					TPageEditor_UpdateWordWidth(self, in_state, in_s);
				in_state->fWordWidth += in_state->fWordSpacing;
				PageEditor_SetSpacePosition(in_state, in_s, in_state->fWordSpacing);
				break;
			case SLIM_I18N_WRAP_WHITE:
				/* Ugh!: should collapse whitespace */
				break;
			}
			if (in_state->fPrevLetter != SLIM_I18N_WRAP_NONE)
				in_state->fPrevLetter = SLIM_I18N_WRAP_WHITE;	/* ignore leading whites at the beginning of the line */
		}

	}else{

		/* non-whites */

		if (in_state->fWordHead == slim_nil) {
			in_state->fWordHead = in_s;
			in_state->fLetters = 0;
		}
		if (in_state->fIsTextHead)
			TPageEditor_ChopHeadSpace(self, in_state, in_s);

		switch(letter) {
		case SLIM_I18N_WRAP_LETTER:
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_LETTER: case SLIM_I18N_WRAP_NOT_BOL:
				/* check word wrap configration */
				if (in_state->fBreakLongWord){
					/* very dirty workaround to wrap a very very very long word quickly... */
					if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0)){
						in_state->fBreakLongWord = slim_true;
						return slim_true;
					}
					in_state->fBreakLongWord = slim_true;
					break;
				}else if (in_state->fEnableWordWrap){
					break;
				}
				/* else fall through */
			case SLIM_I18N_WRAP_WIDE_LETTER: case SLIM_I18N_WRAP_WIDE_NOT_BOL:
			case SLIM_I18N_WRAP_REPLACED:
				if (in_state->fNoWrap)
					break;
				if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0))
					return slim_true;
				break;
			case SLIM_I18N_WRAP_NONE: case SLIM_I18N_WRAP_WHITE:
				break;
			}
			break;

		case SLIM_I18N_WRAP_NOT_BOL:
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_REPLACED:
				if (in_state->fNoWrap)
					break;
				if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0))
					return slim_true;
				break;
			case SLIM_I18N_WRAP_NONE: case SLIM_I18N_WRAP_WHITE:
			case SLIM_I18N_WRAP_NOT_BOL:
			case SLIM_I18N_WRAP_WIDE_NOT_BOL:
				break;
			}
			break;

		case SLIM_I18N_WRAP_NOT_EOL:
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_LETTER: case SLIM_I18N_WRAP_NOT_BOL:
				/* check word wrap configration */
				if (in_state->fBreakLongWord){
					/* very dirty workaround to wrap a very very very long word quickly... */
					if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0)){
						in_state->fBreakLongWord = slim_true;
						return slim_true;
					}
					in_state->fBreakLongWord = slim_true;
					break;
				}else if (in_state->fEnableWordWrap){
					break;
				}
				/* else fall through */
			case SLIM_I18N_WRAP_WIDE_LETTER: case SLIM_I18N_WRAP_WIDE_NOT_BOL:
			case SLIM_I18N_WRAP_REPLACED:
				if (in_state->fNoWrap)
					break;
				if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0))
					return slim_true;
				break;
			case SLIM_I18N_WRAP_NOT_EOL:
			case SLIM_I18N_WRAP_WIDE_NOT_EOL:
			case SLIM_I18N_WRAP_NONE: case SLIM_I18N_WRAP_WHITE:
				break;
			}
			break;

		case SLIM_I18N_WRAP_WIDE_LETTER:
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_LETTER: case SLIM_I18N_WRAP_NOT_BOL:
			case SLIM_I18N_WRAP_WIDE_LETTER: case SLIM_I18N_WRAP_WIDE_NOT_BOL:
			case SLIM_I18N_WRAP_REPLACED:
				if (in_state->fNoWrap)
					break;
				if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0))
					return slim_true;
				break;
			case SLIM_I18N_WRAP_NONE: case SLIM_I18N_WRAP_WHITE:
				break;
			}
			break;

		case SLIM_I18N_WRAP_WIDE_NOT_BOL:
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_REPLACED:
				if (in_state->fNoWrap)
					break;
				if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0))
					return slim_true;
				break;
			case SLIM_I18N_WRAP_NONE: case SLIM_I18N_WRAP_WHITE:
			case SLIM_I18N_WRAP_NOT_BOL:
			case SLIM_I18N_WRAP_WIDE_NOT_BOL:
				break;
			}
			break;

		case SLIM_I18N_WRAP_WIDE_NOT_EOL:
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_LETTER: case SLIM_I18N_WRAP_NOT_BOL:
			case SLIM_I18N_WRAP_WIDE_LETTER: case SLIM_I18N_WRAP_WIDE_NOT_BOL:
			case SLIM_I18N_WRAP_REPLACED:
				if (in_state->fNoWrap)
					break;
				if (TPageEditor_CheckWordTail(self, in_state, in_s, in_s, 0))
					return slim_true;
				break;
			case SLIM_I18N_WRAP_WIDE_NOT_EOL:
			case SLIM_I18N_WRAP_NOT_EOL:
			case SLIM_I18N_WRAP_NONE: case SLIM_I18N_WRAP_WHITE:
				break;
			}
			break;

		}
		in_state->fLetters++;
		in_state->fPrevLetter = letter;
		in_state->fCreateLine = slim_true;
		in_state->fCreateLineWithoutFloatMark = slim_true;
		in_state->fIsTextHead = slim_false;
	}

	return slim_false;
}

slim_bool
TPageEditor_CheckWordWrapText(TPageEditor *self, TWordWrapState *in_state)
{
	slim_char *s, *ends;
	slim_int slen, n, x, off, text_off;
	TEditorItem *text_item;
	TEditorStyle_InlineEx *style_ex;
	TPageDepot *depot;
	slim_pix text_pix, inline_pix;
	slim_bool locked = slim_false;
	TI18NCharLenInfo charlen_info;
	slim_offlen offlen_o, offlen_e;
	depot = TPageEditor_PageDepot(self);
	text_pix = TEditorItem_ParentItem(in_state->fItem);
	TI18NCharLenInfo_Init(&charlen_info, in_state->fCharSet);
	TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, slim_nil);

	/* wordwrap info caching, based on TEditorItem_Text */
	if (in_state->fCurEditorItem_Text != text_pix) {
		in_state->fCurEditorItem_Text = text_pix;
		in_state->fTextBreakedOff = 0;
		text_item = TPageEditor_LocateItem(self, text_pix);
		in_state->fVariantFlag = text_item->uTextBase.fType->fVariantFlag;
		inline_pix = text_item->uTextBase.fInline;
		TPageEditor_UnlocateItem(self, text_pix);
		if (in_state->fCurEditorItem_Inline != inline_pix) {
			in_state->fCurEditorItem_Inline = inline_pix;
			style_ex = TPageEditor_LockInlineStyleEx(self, inline_pix);
			in_state->fPageFont = style_ex->fPageFont;
			if (in_state->fPageFont == slim_pix_nil) {
				in_state->fPageFont = TPageDepot_DefaultPageFont(depot);
			}
			in_state->fLockedPageFont = TPageDepot_LockItem(depot, in_state->fPageFont);
			locked = slim_true;
			in_state->fWordSpacing = TPageDepot_GetCharsWidth(depot, in_state->fLockedPageFont,
											  SLIM_T(" "), 1, in_state->fCharSet, &charlen_info) + in_state->fStyleWordSpacing;
			in_state->fCurEditorItem_TextHeight = style_ex->fAscent + style_ex->fDescent;
			TPageEditor_UnlockInlineStyleEx(self, inline_pix);
		}
	}
	in_state->fItem->uTextFragmentBase.fHeight = in_state->fCurEditorItem_TextHeight;

	if (in_state->fMeasuring) {
		TPageEditor_CalcCombinedTextFragOffLen(self, in_state->fCurPix, &offlen_o, &offlen_e);
		if (in_state->fItem->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			slen = offlen_o.len;
			s = in_state->fContent + offlen_o.off;
			SLIM_SS_FORWARD(s, slen, in_state->fTextBreakedOff + text_off - offlen_o.off);
		} else {
			slen = offlen_e.len;
			s = in_state->fEditorContent + offlen_e.off;
			off = TPageEditor_CalcTextFragEditorOffset(self, in_state->fCurPix, in_state->fTextBreakedOff + text_off);
			SLIM_SS_FORWARD(s, slen, off - offlen_e.off);
		}
	} else {
		if (in_state->fItem->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			s = in_state->fContent + in_state->fItem->uTextFragment.fText.off;
			slen = in_state->fItem->uTextFragment.fText.len;
		} else {
			s = in_state->fEditorContent + in_state->fItem->uTextFragment_Editor.fText.off;
			slen = in_state->fItem->uTextFragment_Editor.fText.len;
		}
	}
	ends = s + slen - 1;
	in_state->fWordHead = slim_nil;
	in_state->fLetters = 0;
	x = in_state->fX + in_state->fWordWidth;
	if (!in_state->fMeasuring)
		in_state->fItem->uTextFragmentBase.fX = x;
	if (in_state->fPrevSpacePix != slim_pix_nil) {
		in_state->fIsTextHead = slim_true; /* collapse head whitespaces */
	}

	while (s < ends){
		n = slim_i18n_fastcharlen(s, ends - s + 1, &charlen_info);
		n = SLIM_ABS(n);
		if (n == 0){
			goto wordwrap_escape;
		}else {
			if (TPageEditor_CheckWordWrapChar(self, in_state, s, n))
				goto wordwrap_escape;
		}
		s += n;
	}
	if (s == ends){
		if (TPageEditor_CheckWordWrapChar(self, in_state, s, 1))
			goto wordwrap_escape;
		s++;
	}
	if (in_state->fWordHead)
		TPageEditor_UpdateWordWidth(self, in_state, s);
	if (in_state->fIsTextHead)
		TPageEditor_ChopHeadSpace(self, in_state, s);
	if (!in_state->fNoWrap && in_state->fPrevBreakablePix && in_state->fX + in_state->fWordWidth - in_state->fPrevSpaceWidth > in_state->fAvailWidth)
		goto wordwrap_escape;
	if (!in_state->fMeasuring) {
		in_state->fItem->uTextFragmentBase.fWidth = in_state->fX + in_state->fWordWidth - x;
		if (in_state->fPrevSpacePix == in_state->fCurPix) {
			SLIM_ASSERT(in_state->fItem->uTextFragmentBase.fWidth >= in_state->fPrevSpaceWidth);
			SLIM_ASSERT(in_state->fItem->uTextFragmentBase.fText.len > in_state->fPrevSpaceOff);
			/* collapse tail whitespaces */
			in_state->fItem->uTextFragmentBase.fText.len = in_state->fPrevSpaceOff + 1;
			if (in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
				off = in_state->fPrevSpaceOff + in_state->fItem->uTextFragment_Editor.fText.off;
				off = TPageEditor_CalcTextFragOutlineOffset(self, in_state->fPrevSpacePix, off);
				off -= in_state->fItem->uTextFragment_Editor.fOutlineText.off;
				in_state->fItem->uTextFragment_Editor.fOutlineText.len = off + 1;
			}
		}
	} else {
		/* need to set fTextBreakedOff to measure table width */
		if (in_state->fItem->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			off = s - in_state->fContent;
		} else {
			off = TPageEditor_CalcTextFragOutlineOffset(self, in_state->fCurPix, s - in_state->fEditorContent);
		}
		in_state->fTextBreakedOff = off - text_off;
	}
	if (locked)
		TPageDepot_UnlockItem(depot, in_state->fPageFont);
	return slim_false;

wordwrap_escape:
	if (in_state->fPrevBreakablePix == slim_pix_nil) {
		if (in_state->fPrevBreakableType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			off = ends - in_state->fContent + 1;
		} else {
			off = ends - in_state->fEditorContent;
			off = TPageEditor_CalcTextFragOutlineOffset(self, in_state->fCurPix, off);
			off += 1;
		}
		PageEditor_SetBreakablePoint(in_state, off - text_off, SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE,
									 in_state->fX + in_state->fWordWidth);
	}
	if (!in_state->fMeasuring)
		in_state->fItem->uTextFragmentBase.fWidth = in_state->fX - x;
	in_state->fImplicitBreak = slim_true;
	if (locked)
		TPageDepot_UnlockItem(depot, in_state->fPageFont);
	return slim_true;
}

static slim_bool
TPageEditor_CheckWordWrapLineBreak(TPageEditor *self, TWordWrapState *in_state)
{
	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
	} else {
		if (in_state->fItem->uLineBreak.fImplicitlyBroken)
			return slim_false;
		if (in_state->fItem->uLineBreak.fClear == SLIM_STYLE_ENUM_NONE
				&& in_state->fImplicitBreak && in_state->fX == in_state->fInitialX && in_state->fWordWidth == 0){
			in_state->fImplicitBreak = slim_false;
			in_state->fItem->uLineBreak.fImplicitlyBroken = 1;
			return slim_false;
		}
	}
	in_state->fImplicitBreak = slim_false;
	in_state->fBreakAtParaSeparator = slim_true;
	if (in_state->fNoWrap || in_state->fX + in_state->fWordWidth <= in_state->fAvailWidth
			|| in_state->fPrevBreakablePix == slim_pix_nil){
		PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER, in_state->fX + in_state->fWordWidth);
	}
	in_state->fClear = in_state->fItem->uLineBreak.fClear;
	return slim_true;
}

static slim_bool
TPageEditor_CheckWordWrapFloatMark(TPageEditor *self, TWordWrapState *in_state)
{
	TRect r;
	slim_pix floatbase_pix, block_pix;
	TEditorItem_Block *block;
	TEditorItem_FloatBase *floatbase;
	slim_int x, min, max, dy, rightedge, clear;
	slim_bool overflow;
	TEditorStyle_BlockEx *style_ex;

	if (TBrowserPane_SlashingFloat(self->fPane)) {
		in_state->fCreateLine = slim_true;
	}
	x = in_state->fX + in_state->fWordWidth;
	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
		if (in_state->fPrevLetter != SLIM_I18N_WRAP_NONE){
			PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER, x);
			in_state->fWordWidth = 0;
			in_state->fPrevSpaceWidthInWord = 0;
			in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
		}

		max = in_state->fItem->uFloatMark.fMaxWidth;
		min = in_state->fItem->uFloatMark.fMinWidth;
		if (in_state->fFloatMinWidth < min)
			in_state->fFloatMinWidth = min;
		in_state->fFloatMaxWidth += max;

		return slim_false;
	}

	if (TBrowserPane_SlashingFloat(self->fPane) && in_state->fCreateLineWithoutFloatMark) {
		PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
		in_state->fImplicitBreak = slim_true;
		return slim_true;
	}

	if ((in_state->fItem->uFloatMark.fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED)
		|| (TPageEditor_HTMLQuirksMode(self) && in_state->fCreateLineWithoutFloatMark)){
		if (in_state->fPrevLetter != SLIM_I18N_WRAP_NONE){
			PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER, in_state->fX + in_state->fWordWidth);
			in_state->fWordWidth = 0;
			in_state->fPrevSpaceWidthInWord = 0;
			in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
		}
		return slim_false;
	}

	floatbase_pix = in_state->fItem->uFloatMark.fFloatBase;
	block_pix = TPageEditor_FirstChild(self, floatbase_pix);

	block = TPageEditor_LocateItem(self, block_pix);
	r.fY = in_state->fFloatBaseY;
	r.fWidth = block->fStyle.fMargin[SLIM_STYLE_LEFT] + block->fRect.fWidth + block->fStyle.fMargin[SLIM_STYLE_RIGHT];
	r.fHeight = block->fStyle.fMargin[SLIM_STYLE_TOP] + block->fRect.fHeight + block->fStyle.fMargin[SLIM_STYLE_BOTTOM];
	TPageEditor_UnlocateItem(self, block_pix);

	style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
	clear = style_ex->fClear;
	TPageEditor_UnlocateBlockStyleEx(self, block_pix);

	rightedge = (in_state->fParaWidth == SLIM_INT_MAX) ? SLIM_INT_MAX : in_state->fFloatBaseX + in_state->fParaWidth;
	TPageEditor_DetermineFloatPosition(self, in_state->fFloatBasePix, in_state->fFloatBaseX, rightedge, &r,
			in_state->fItem->uFloatMark.fAlign, clear, &overflow);
	dy = r.fY - in_state->fFloatBaseY;

	if (!in_state->fNoWrap && in_state->fStartItem != in_state->fCurPix &&
		in_state->fCreateLineWithoutFloatMark && dy == 0){
		if (x > in_state->fAvailWidth){
			/* wordwrap at the middle of the last word */
			if (in_state->fPrevBreakablePix == slim_pix_nil){
				/* the word does not fit in the line */
				if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
					/* previous "item" is text-indent */
					goto nowrap;
				}
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
		if (x > in_state->fAvailWidth - r.fWidth){
			/* wordwrap */
			if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
				/* previous "item" is text-indent */
				goto nowrap;
			}
			PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
	}
nowrap:

	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	floatbase->fCoordRelativeTo = in_state->fFloatBasePix;
	floatbase->fX = r.fX;
	floatbase->fY = r.fY;
	TPageEditor_UnlocateItem(self, floatbase_pix);
	TPageEditor_AddFloat(self, in_state->fFloatBasePix, &r, in_state->fItem->uFloatMark.fAlign);
	in_state->fItem->uFloatMark.fFloatMarkFlag |= SLIM_EDITOR_FLOATMARK_ADDED;

	in_state->fFloatBreak = slim_true;
	in_state->fFloatRight = r.fX + r.fWidth - in_state->fFloatBaseX;
	return slim_true;
}

static slim_bool
TPageEditor_CheckWordWrapReplacedX(TPageEditor *self, TWordWrapState *in_state, slim_bool in_inline_block)
{
	TEditorStyle_InlineEx *style_ex;
	slim_int x;
	slim_bool nowrap;
	slim_int width;

	style_ex = TPageEditor_LocateInlineStyleEx(self, in_state->fItem->uReplaced.fInline);
	if (!TBrowserPane_IsFitIntoPane(self->fPane) || in_state->fMeasuring) {
		nowrap = (style_ex->fWhiteSpace != SLIM_STYLE_ENUM_NORMAL);
	} else {
		nowrap = in_state->fNoWrap;
	}
	if (in_inline_block) {
		/* For SLIM_EDITOR_TYPEID_INLINEBLOCKMARK */
		width = in_state->fItem->uInlineBlockMark.fRect.fWidth;
	} else {
		width = style_ex->fMargin[SLIM_STYLE_LEFT] +
			style_ex->fBorderWidth[SLIM_STYLE_LEFT] +
			style_ex->fPadding[SLIM_STYLE_LEFT] +
			style_ex->fPadding[SLIM_STYLE_RIGHT] +
			style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
			style_ex->fMargin[SLIM_STYLE_RIGHT];
		if (style_ex->fWidth != -1)
			width += style_ex->fWidth;
	}
	TPageEditor_UnlocateInlineStyleEx(self, in_state->fItem->uReplaced.fInline);

	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
	}
	x = in_state->fX + in_state->fWordWidth;

	if (!nowrap){
		if (x > in_state->fAvailWidth){
			/* wordwrap at the middle of the last word */
			if (in_state->fPrevBreakablePix == slim_pix_nil){
				/* the word does not fit in the line */
				if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
					/* previous "item" is text-indent */
					goto nowrap;
				}
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
		if (x + width > in_state->fAvailWidth){
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_NOT_EOL: case SLIM_I18N_WRAP_WIDE_NOT_EOL: case SLIM_I18N_WRAP_NONE:
				if (in_state->fPrevBreakablePix == slim_pix_nil){
					/* the word does not fit in the line */
					PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER,
						x + width);
					if (!in_state->fMeasuring)
						in_state->fItem->uReplaced.fRect.fX = x;
				}
				break;
			default:
				if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
					/* previous "item" is text-indent */
					goto nowrap;
				}
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
				break;
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
	}
nowrap:
	if (!in_state->fMeasuring)
		in_state->fItem->uReplaced.fRect.fX = x;
	switch (in_state->fPrevLetter){
	case SLIM_I18N_WRAP_NOT_EOL: case SLIM_I18N_WRAP_WIDE_NOT_EOL:
		in_state->fWordWidth += width;
		break;
	default:
		if (nowrap) {
			in_state->fWordWidth += width;
		} else {
			if (in_state->fMeasuring){
				if (in_state->fMinWidth < width)
					in_state->fMinWidth = width;
			}
			PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER, x + width);
			in_state->fWordWidth = 0;
			in_state->fPrevSpaceWidthInWord = 0;
			in_state->fTailSpacePix = slim_pix_nil;
		}
		break;
	}
	in_state->fIsTextHead = slim_false;
	PageEditor_ClearSpacePosition(in_state);
	in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
	in_state->fCreateLine = slim_true;
	in_state->fCreateLineWithoutFloatMark = slim_true;
	return slim_false;
}

#define TPageEditor_CheckWordWrapReplaced(self, in_state) TPageEditor_CheckWordWrapReplacedX(self, in_state, slim_false)

static slim_bool
TPageEditor_CheckWordWrapOpenInline(TPageEditor *self, TWordWrapState *in_state)
{
	slim_int x, w;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *style_ex;

	w = 0;
	inline_item = TPageEditor_LocateItem(self, in_state->fItem->uInlineBase.fInline);
	if (inline_item->fStyleEx){
		style_ex = TPageEditor_LocateInlineStyleEx(self, in_state->fItem->uInlineBase.fInline);
		w = style_ex->fMargin[SLIM_STYLE_LEFT] + style_ex->fBorderWidth[SLIM_STYLE_LEFT] +
			style_ex->fPadding[SLIM_STYLE_LEFT];
		if (style_ex->fBorderWidth[SLIM_STYLE_LEFT] != 0 ||
			style_ex->fPadding[SLIM_STYLE_LEFT] != 0) {
			in_state->fCreateLine = slim_true;
			in_state->fCreateLineWithoutFloatMark = slim_true;
		}
		TPageEditor_UnlocateInlineStyleEx(self, in_state->fItem->uInlineBase.fInline);
	}
	TPageEditor_UnlocateItem(self, in_state->fItem->uInlineBase.fInline);
	x = in_state->fX + in_state->fWordWidth;
	if (w == 0) {
		in_state->fItem->uInlineBase.fRect.fY = in_state->fY; /* to determining position for destination anchor */
		if (in_state->fNoWrap) {
			in_state->fItem->uInlineBase.fRect.fX = x;
			return slim_false;
		}
	}

	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
	}
	if (!in_state->fNoWrap){
		if (x - in_state->fPrevSpaceWidth > in_state->fAvailWidth){
			/* wordwrap at the middle of the last word */
			if (in_state->fPrevBreakablePix == slim_pix_nil){
				/* the word does not fit in the line */
				if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
					/* previous "item" is text-indent */
					goto nowrap;
				}
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
		if (x + in_state->fItem->uInlineBase.fRect.fWidth - in_state->fPrevSpaceWidth > in_state->fAvailWidth){
			switch (in_state->fPrevLetter){
			case SLIM_I18N_WRAP_NONE:
				if (in_state->fPrevBreakablePix == slim_pix_nil){
					/* the word does not fit in the line */
					PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER,
						x + in_state->fItem->uInlineBase.fRect.fWidth);
					in_state->fItem->uInlineBase.fRect.fX = x;
				}
				break;
			case SLIM_I18N_WRAP_NOT_EOL: case SLIM_I18N_WRAP_WIDE_NOT_EOL: 
				if (in_state->fPrevBreakablePix == slim_pix_nil){
					/* the word does not fit in the line */
					PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
				}
				break;
			default:
				if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
					/* previous "item" is text-indent */
					goto nowrap;
				}
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
				break;
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
	}
nowrap:
	in_state->fItem->uInlineBase.fRect.fX = x;
	switch (in_state->fPrevLetter){
	case SLIM_I18N_WRAP_NOT_EOL: case SLIM_I18N_WRAP_WIDE_NOT_EOL: case SLIM_I18N_WRAP_NONE:
		in_state->fWordWidth += in_state->fItem->uInlineBase.fRect.fWidth;
		break;
	default:
		if (in_state->fNoWrap) {
			in_state->fWordWidth += in_state->fItem->uReplaced.fRect.fWidth;
		} else {
			if (in_state->fMeasuring){
				if (in_state->fMinWidth < in_state->fItem->uInlineBase.fRect.fWidth)
					in_state->fMinWidth = in_state->fItem->uInlineBase.fRect.fWidth;
			}
			PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x + in_state->fItem->uInlineBase.fRect.fWidth);
			in_state->fWordWidth = 0;
			in_state->fPrevSpaceWidthInWord = 0;
		}
		break;
	}
	if (in_state->fBreakLongWord) {
		in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
	} else {
		in_state->fPrevLetter = SLIM_I18N_WRAP_NOT_EOL;
		in_state->fMoreBreakableBorder = slim_true;
	}
	return slim_false;
}

static slim_bool
TPageEditor_CheckWordWrapCloseInline(TPageEditor *self, TWordWrapState *in_state)
{
	slim_int x, w;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *style_ex;

	w = 0;
	inline_item = TPageEditor_LocateItem(self, in_state->fItem->uInlineBase.fInline);
	if (inline_item->fStyleEx){
		style_ex = TPageEditor_LocateInlineStyleEx(self, in_state->fItem->uInlineBase.fInline);
		w = style_ex->fMargin[SLIM_STYLE_RIGHT] + style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
			style_ex->fPadding[SLIM_STYLE_RIGHT];
		if (style_ex->fBorderWidth[SLIM_STYLE_RIGHT] != 0 ||
			style_ex->fPadding[SLIM_STYLE_RIGHT] != 0) {
			in_state->fCreateLine = slim_true;
			in_state->fCreateLineWithoutFloatMark = slim_true;
		}
		TPageEditor_UnlocateInlineStyleEx(self, in_state->fItem->uInlineBase.fInline);
	}
	TPageEditor_UnlocateItem(self, in_state->fItem->uInlineBase.fInline);
	x = in_state->fX + in_state->fWordWidth;
	if (w == 0) {
		in_state->fItem->uInlineBase.fRect.fY = in_state->fY; /* to determining position for destination anchor */
		if (in_state->fNoWrap) {
			in_state->fItem->uInlineBase.fRect.fX = x;
			return slim_false;
		}
	}

	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
	}
	if (!in_state->fNoWrap){
		if (x - in_state->fPrevSpaceWidth > in_state->fAvailWidth){
			/* wordwrap at the middle of the last word */
			if (in_state->fPrevBreakablePix == slim_pix_nil){
				/* the word does not fit in the line */
				if (TPageEditor_PrevItem(self, in_state->fCurPix) == slim_pix_nil){
					/* previous "item" is text-indent */
					goto nowrap;
				}
				if (in_state->fBreakLongWord) {
					PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
				} else {
					PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER,
						x + in_state->fItem->uInlineBase.fRect.fWidth);
					in_state->fItem->uInlineBase.fRect.fX = x;
				}
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
		if (x + in_state->fItem->uInlineBase.fRect.fWidth - in_state->fPrevSpaceWidth > in_state->fAvailWidth){
			if (in_state->fBreakLongWord && in_state->fPrevLetter != SLIM_I18N_WRAP_NONE) {
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_BEFORE, x);
			} else {
				if (in_state->fPrevBreakablePix == slim_pix_nil){
					/* the word does not fit in the line */
					PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER,
						x + in_state->fItem->uInlineBase.fRect.fWidth);
					in_state->fItem->uInlineBase.fRect.fX = x;
				}
			}
			in_state->fImplicitBreak = slim_true;
			return slim_true;
		}
	}
nowrap:
	in_state->fItem->uInlineBase.fRect.fX = x;
	switch (in_state->fPrevLetter){
	case SLIM_I18N_WRAP_NOT_EOL: case SLIM_I18N_WRAP_WIDE_NOT_EOL:
		in_state->fWordWidth += in_state->fItem->uInlineBase.fRect.fWidth;
		break;
	default:
		if (in_state->fNoWrap) {
			in_state->fWordWidth += in_state->fItem->uReplaced.fRect.fWidth;
		} else {
			if (in_state->fMeasuring){
				if (in_state->fMinWidth < in_state->fItem->uInlineBase.fRect.fWidth)
					in_state->fMinWidth = in_state->fItem->uInlineBase.fRect.fWidth;
			}
			PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER, x + in_state->fItem->uInlineBase.fRect.fWidth);
			in_state->fWordWidth = 0;
			in_state->fPrevSpaceWidthInWord = 0;
			in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
			return slim_false;
		}
		break;
	}
	if (in_state->fBreakLongWord) {
		in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
	} else {
		in_state->fPrevLetter = SLIM_I18N_WRAP_NOT_BOL;
		in_state->fMoreBreakableBorder = slim_true;
	}
	return slim_false;
}

static slim_bool
TPageEditor_CheckWordWrapMarker(TPageEditor *self, TWordWrapState *in_state)
{
	slim_int x, w;

	if (in_state->fItem->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_INSIDE) {
		x = in_state->fX + in_state->fWordWidth;
		w = in_state->fItem->uMarker.fRect.fWidth;
		if (in_state->fItem->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_PADDING) {
			/* list-style-type: is not 'none' or list-style-image: is not 'none' */
			w += in_state->fMarkerPadding;
			if (w > 0) {
				if (in_state->fMeasuring) {
					if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
						in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
					if (in_state->fMinWidth < w)
						in_state->fMinWidth = w;
				}
				PageEditor_SetBreakablePoint(in_state, 0, SLIM_EDITOR_WRAP_BREAK_AFTER, x + w);
				in_state->fWordWidth = 0;
				in_state->fPrevSpaceWidthInWord = 0;
				in_state->fTailSpacePix = slim_pix_nil;
				in_state->fPrevLetter = SLIM_I18N_WRAP_REPLACED;
			}
			in_state->fCreateLine = slim_true;
			in_state->fCreateLineWithoutFloatMark = slim_true;
		}
		in_state->fItem->uMarker.fRect.fX = x;
		in_state->fIsTextHead = slim_false;
		PageEditor_ClearSpacePosition(in_state);
	} else if (!in_state->fMeasuring) {
		in_state->fItem->uMarker.fRect.fX = in_state->fInitialX - in_state->fItem->uMarker.fRect.fWidth;
		if (in_state->fItem->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_PADDING) {
			/* list-style-type: is not 'none' or list-style-image: is not 'none' */
			in_state->fItem->uMarker.fRect.fX -= in_state->fMarkerPadding;
			in_state->fCreateLine = slim_true;
		}
	}
	return slim_false;
}

static slim_bool
TPageEditor_CheckWordWrapCloseLine(TPageEditor *self, TWordWrapState *in_state)
{
	TEditorItem *item;
	slim_pix text_pix;
	slim_int text_off, off, off_o;

	if (in_state->fMeasuring){
		if (in_state->fMinWidth < in_state->fWordWidth - in_state->fPrevSpaceWidthInWord)
			in_state->fMinWidth = in_state->fWordWidth - in_state->fPrevSpaceWidthInWord;
	}
	if (!in_state->fNoWrap && in_state->fPrevBreakablePix != slim_pix_nil &&
		in_state->fX + in_state->fWordWidth - in_state->fPrevSpaceWidth > in_state->fAvailWidth){
		in_state->fImplicitBreak = slim_true;
		return slim_true;
	}else{
		in_state->fX += in_state->fWordWidth;
		in_state->fPrevBreakablePix = TPageEditor_LastChild(self, in_state->fParagraphPix);
		in_state->fPrevBreakableType = in_state->fLastType;
		if ((in_state->fLastType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
			|| (in_state->fLastType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
			in_state->fPrevBreakablePix = TPageEditor_LastChild(self, in_state->fPrevBreakablePix);
			in_state->fPrevBreakableAt = SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE;
			item = TPageEditor_LocateItem(self, in_state->fPrevBreakablePix);
			text_pix = TEditorItem_ParentItem(item);
			SLIM_ASSERT(text_pix != slim_pix_nil);
			TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, slim_nil);
			if (in_state->fLastType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
				off_o = item->uTextFragment.fText.off + item->uTextFragment.fText.len;
			} else {
				off = item->uTextFragment_Editor.fText.off + item->uTextFragment_Editor.fText.len;
				off_o = TPageEditor_CalcTextFragOutlineOffset(self, in_state->fPrevBreakablePix, off);
			}
			in_state->fPrevBreakableTextOff = off_o - text_off;
			TPageEditor_UnlocateItem(self, in_state->fPrevBreakablePix);
		} else {
			in_state->fPrevBreakableAt = SLIM_EDITOR_WRAP_BREAK_AFTER;
			in_state->fPrevBreakableTextOff = 0;
		}
		in_state->fTailSpacePix = in_state->fPrevSpacePix;
		in_state->fTailSpaceOff = in_state->fPrevSpaceOff;
		in_state->fTailSpaceWidth = in_state->fPrevSpaceWidth;
		return slim_false;
	}
}

static void
TPageEditor_CheckWordWrapAbsoluteMark(TPageEditor *self, TWordWrapState *in_state)
{
	slim_pix floatbase_pix, block_pix;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	slim_int e_1, e_2, n, unit;
	TElementStyleReader reader;

	if (in_state->fMeasuring)
		return;
	in_state->fItem->uAbsoluteMark.fX = in_state->fX + in_state->fWordWidth;
	in_state->fItem->uAbsoluteMark.fY = in_state->fY;

	floatbase_pix = in_state->fItem->uAbsoluteMark.fFloatBase;
	if (floatbase_pix == slim_pix_nil)	/* Ugh!: temp; block: fixed */
		return;
	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	block_pix = TEditorItem_FirstChild(floatbase);
	block = TPageEditor_LocateItem(self, block_pix);
	element = TPageEditor_LocateItem(self, block->fElement);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	TElementStyleReader_Edge(&reader, SLIM_STYLE_NAME_LEFT, &e_1, &n, &unit);
	TElementStyleReader_Edge(&reader, SLIM_STYLE_NAME_RIGHT, &e_2, &n, &unit);
	if (e_1 == SLIM_STYLE_ENUM_AUTO && e_2 == SLIM_STYLE_ENUM_AUTO){
		floatbase->fCoordRelativeToX = in_state->fParagraphPix;
		floatbase->fX = in_state->fX + in_state->fWordWidth;
	}
	/* else case was computed in TPageEditor_Compute2Absolute{Block,AnonBlock}Style() */
	TElementStyleReader_Edge(&reader, SLIM_STYLE_NAME_TOP, &e_1, &n, &unit);
	TElementStyleReader_Edge(&reader, SLIM_STYLE_NAME_BOTTOM, &e_2, &n, &unit);
	if (e_1 == SLIM_STYLE_ENUM_AUTO && e_2 == SLIM_STYLE_ENUM_AUTO){
		floatbase->fCoordRelativeToY = in_state->fParagraphPix;
		floatbase->fY = in_state->fY;
	}
	/* else case was computed in TPageEditor_Compute2Absolute{Block,AnonBlock}Style() */
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, block->fElement);
	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_UnlocateItem(self, floatbase_pix);
}

static void
TPageEditor_ResetReplacedInlineY(TPageEditor *self, TWordWrapState *in_state)
{
	/* reset fY for TPageEditor_CalcAvailWidthForReplacedInline */
	in_state->fItem->uReplaced.fRect.fY = SLIM_INT_MIN;
}

static slim_int
TPageEditor_CheckWordWrap(TPageEditor *self, TWordWrapState *in_state)
{
	slim_pix pix, element_pix, parent_inline_pix;
	slim_int poll, type, letter_spacing, word_spacing;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *inline_style_ex;
	slim_bool br, nowrap;

	in_state->fX = in_state->fInitialX;
	in_state->fPrevLetter = SLIM_I18N_WRAP_NONE;
	in_state->fWordWidth = 0;
	in_state->fIsTextHead = slim_true;
	PageEditor_ClearSpacePosition(in_state);
	in_state->fTailSpacePix = slim_pix_nil;
	in_state->fClear = SLIM_STYLE_ENUM_NONE;
	in_state->fPrevBreakablePix = slim_pix_nil;
	in_state->fLastType = SLIM_EDITOR_TYPEID_NONE;
	in_state->fStartItem = in_state->fCurPix;
	in_state->fFloatBreak = slim_false;
	in_state->fFloatRight = 0;
	in_state->fCreateLine = slim_false;
	in_state->fCreateLineWithoutFloatMark = slim_false;
	in_state->fBreakAtParaSeparator = slim_false;
	in_state->fNeedRemand = slim_false;

	poll = SLIM_POLL_CONTINUE;
	pix = in_state->fCurPix;
	type = SLIM_EDITOR_TYPEID_NONE;

	while (pix != slim_pix_nil) {
		in_state->fCurPix = pix;
		in_state->fItem = TPageEditor_LockItem(self, pix);
		type = in_state->fItem->uObject.fType->fID;
		switch (type) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			if (TPageEditor_CheckWordWrapText(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			SLIM_ASSERT(in_state->fItem->uFloatMark.fFloatBase != slim_pix_nil);
			if (in_state->fItem->uFloatMark.fFloatBase != slim_pix_nil && TPageEditor_CheckWordWrapFloatMark(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			if (TPageEditor_CheckWordWrapLineBreak(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
			if (in_state->fItem->uImage.fPageImage) {
				TPageDepot_PermitImageDisplay(TPageEditor_PageDepot(self), in_state->fItem->uImage.fPageImage);
			}
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uImage.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uImage.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1ImageInlineStyle(self, element_pix);
			} else {
				if (TBrowserPane_IsFitIntoPane(self->fPane)) {
					TPageEditor_ResetReplacedInlineY(self, in_state);
				}
				TPageEditor_Compute2ImageInlineStyle(self, element_pix);
				TPageEditor_DetermineInlineReplacedPosition(self, pix);
			}
			if (TPageEditor_CheckWordWrapReplaced(self, in_state))
				goto escape;
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_EDITOR_TYPEID_CANVAS:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uCanvas.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uCanvas.fInline);
			if (in_state->fMeasuring)
				TPageEditor_Compute1CanvasInlineStyle(self, element_pix);
			else{
				if(TBrowserPane_IsFitIntoPane(self->fPane))
					TPageEditor_ResetReplacedInlineY(self, in_state);
				TPageEditor_Compute2CanvasInlineStyle(self, element_pix);
				TPageEditor_DetermineInlineReplacedPosition(self, pix);
			}
			if (TPageEditor_CheckWordWrapReplaced(self, in_state))
				goto escape;
			break;
#endif /* #ifdef SLIM_CONFIG_USE_CANVAS */
		case SLIM_EDITOR_TYPEID_INPUT:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uInput.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uInput.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1InputInlineStyle(self, element_pix);
			} else {
				if (TBrowserPane_IsFitIntoPane(self->fPane)) {
					TPageEditor_ResetReplacedInlineY(self, in_state);
				}
				TPageEditor_Compute2InputInlineStyle(self, element_pix);
				TPageEditor_DetermineInlineReplacedPosition(self, pix);
			}
			if (TPageEditor_CheckWordWrapReplaced(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_IFRAME:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uIFrame.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uIFrame.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1IFrameInlineStyle(self, element_pix);
			} else {
				if (TBrowserPane_IsFitIntoPane(self->fPane)) {
					TPageEditor_ResetReplacedInlineY(self, in_state);
				}
				TPageEditor_Compute2IFrameInlineStyle(self, element_pix, &in_state->fNeedRemand);
				TPageEditor_DetermineInlineReplacedPosition(self, pix);
			}
			if (TPageEditor_CheckWordWrapReplaced(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_EMBED:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uEmbed.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uEmbed.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1EmbedInlineStyle(self, element_pix);
			} else {
				if (TBrowserPane_IsFitIntoPane(self->fPane)) {
					TPageEditor_ResetReplacedInlineY(self, in_state);
				}
				TPageEditor_Compute2EmbedInlineStyle(self, element_pix);
				TPageEditor_DetermineInlineReplacedPosition(self, pix);
			}
			if (TPageEditor_CheckWordWrapReplaced(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_PROGRESS:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uProg.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uProg.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1ProgressInlineStyle(self, element_pix);
			} else {
				if (TBrowserPane_IsFitIntoPane(self->fPane)) {
					TPageEditor_ResetReplacedInlineY(self, in_state);
				}
				TPageEditor_Compute2ProgressInlineStyle(self, element_pix);
				TPageEditor_DetermineInlineReplacedPosition(self, pix);
			}
			if (TPageEditor_CheckWordWrapReplaced(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uOpenInline.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uOpenInline.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1InlineStyle(self, element_pix);
			} else {
				TPageEditor_Compute2InlineStyle(self, element_pix);
			}
			TPageEditor_DetermineOpenInlinePosition(self, pix);
			inline_style_ex = TPageEditor_LocateInlineStyleEx(self, in_state->fItem->uOpenInline.fInline);
			in_state->fLetterSpacing = inline_style_ex->fLetterSpacing;
			in_state->fStyleWordSpacing = inline_style_ex->fWordSpacing;
			if (!TBrowserPane_IsFitIntoPane(self->fPane) || in_state->fMeasuring) {
				nowrap = (inline_style_ex->fWhiteSpace != SLIM_STYLE_ENUM_NORMAL);
				/* can be wrapped only when normal -> nowrap */
				in_state->fNoWrap = (in_state->fNoWrap || !nowrap);
			} else {
				nowrap = in_state->fNoWrap;
			}
			TPageEditor_UnlocateInlineStyleEx(self, in_state->fItem->uOpenInline.fInline);
			br = TPageEditor_CheckWordWrapOpenInline(self, in_state);
			in_state->fNoWrap = nowrap;
			if (br)
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			TPageEditor_DetermineCloseInlinePosition(self, pix);
			parent_inline_pix = TPageEditor_ParentItem(self, in_state->fItem->uCloseInline.fInline);
			inline_style_ex = TPageEditor_LocateInlineStyleEx(self, parent_inline_pix);
			letter_spacing = inline_style_ex->fLetterSpacing;
			word_spacing = inline_style_ex->fWordSpacing;
			if (!TBrowserPane_IsFitIntoPane(self->fPane) || in_state->fMeasuring) {
				nowrap = (inline_style_ex->fWhiteSpace != SLIM_STYLE_ENUM_NORMAL);
				/* can be wrapped only when nowrap -> normal */
				in_state->fNoWrap = (!in_state->fNoWrap || nowrap);
			} else {
				nowrap = in_state->fNoWrap;
			}
			TPageEditor_UnlocateInlineStyleEx(self, parent_inline_pix);
			br = TPageEditor_CheckWordWrapCloseInline(self, in_state);
			in_state->fLetterSpacing = letter_spacing;
			in_state->fStyleWordSpacing = word_spacing;
			in_state->fNoWrap = nowrap;
			if (br)
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_MARKER:
			if (in_state->fItem->uMarker.fPageImage != slim_pix_nil) {
				TPageDepot_PermitImageDisplay(TPageEditor_PageDepot(self), in_state->fItem->uMarker.fPageImage);
			}
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uMarker.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uImage.fInline);
			TPageEditor_ComputeMarkerInlineStyle(self, element_pix, in_state->fItem->uMarker.fInline);
			if (TPageEditor_CheckWordWrapMarker(self, in_state))
				goto escape;
			break;
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			TPageEditor_CheckWordWrapAbsoluteMark(self, in_state);
			break;
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			inline_item = TPageEditor_LocateItem(self, in_state->fItem->uInlineBlockMark.fInline);
			element_pix = inline_item->fElement;
			TPageEditor_UnlocateItem(self, in_state->fItem->uInlineBlockMark.fInline);
			if (in_state->fMeasuring) {
				TPageEditor_Compute1InlineBlockInlineStyle(self, element_pix);
			} else {
				TPageEditor_Compute2InlineBlockInlineStyle(self, element_pix);
			}
			inline_style_ex = TPageEditor_LocateInlineStyleEx(self, in_state->fItem->uInlineBlockMark.fInline);
			if (in_state->fMeasuring)
				in_state->fItem->uInlineBlockMark.fRect.fWidth = in_state->fItem->uInlineBlockMark.fMaxWidth;
			else
				in_state->fItem->uInlineBlockMark.fRect.fWidth = inline_style_ex->fWidth;
			in_state->fItem->uInlineBlockMark.fRect.fHeight = inline_style_ex->fHeight;
			TPageEditor_UnlocateInlineStyleEx(self, in_state->fItem->uInlineBlockMark.fInline);
			if (TPageEditor_CheckWordWrapReplacedX(self, in_state, slim_true))
				goto escape;
			break;
		}
		TPageEditor_UnlockItem(self, pix);

		pix = TPageEditor_ParagraphNextItem(self, pix);
		if (pix != slim_pix_nil) {
			if (TPageEditor_IsItemTypeID_Text(self, pix)) {
				pix = TPageEditor_FirstChild(self, pix);
			}
		}
	}
	in_state->fCurPix = pix;
	in_state->fItem = slim_nil;
	in_state->fLastType = type;
	if (!TPageEditor_CheckWordWrapCloseLine(self, in_state))
		poll = SLIM_POLL_DONE;
	return poll;
escape:
	in_state->fLastType = type;
	TPageEditor_UnlockItem(self, pix);
	return poll;
}

struct TEditorLineBGMarks_ {
	slim_int fLineBGMarks;
	slim_int fCloseInlineBGMarks;
};
typedef struct TEditorLineBGMarks_ TEditorLineBGMarks;

struct TEditorLine_SubTreeStackItem_ {
	slim_pix fSubTreeStartPix;
	slim_pix fInlinePix;
	slim_int fComputedSubTreeTop;
	slim_int fComputedSubTreeBottom;
	slim_int fActualSubTreeTop;
	slim_int fActualSubTreeBottom;
	slim_int fSubTreesOverTop;
	slim_int fSubTreesUnderTop;
	slim_int fSubTreesOverBottom;
	slim_int fSubTreesUnderBottom;
};
typedef struct TEditorLine_SubTreeStackItem_ TEditorLine_SubTreeStackItem;

struct TEditorLine_SubTreeStack_ {
	slim_int fComputedLineBoxHeight;
	slim_int fCurIndex;
	slim_int fLineBGMarks;
	slim_int fUnclosedBGMarks; /* LineBGMark + CloseInlineBGMark which corresponding CloseInlines are not processed yet */
	TEditorLine_SubTreeStackItem *fItems;
};
typedef struct TEditorLine_SubTreeStack_ TEditorLine_SubTreeStack;

static void
TEditorLineBGMarks_Init(TEditorLineBGMarks *self)
{
	self->fLineBGMarks = 0;
	self->fCloseInlineBGMarks = 0;
}

static void
TPageEditor_SetShyTextFragmentWidth(TPageEditor *self, TEditorItem_Line *in_line, slim_pix in_pix, slim_int in_chset)
{
	TEditorItem *item;
	TEditorItem_Text *text;
	TEditorStyle_InlineEx *style_ex;
	TI18NCharLenInfo chlen_info;
	TPageFont *page_font;
	slim_pix text_pix, page_font_pix;
	TPageDepot *depot;
	/* This implementation is very dirty... */
	item = TPageEditor_LockItem(self, in_pix);
	if (in_pix != in_line->fEndItem) {
		item->uTextFragmentBase.fText.len = 0;
		item->uTextFragmentBase.fWidth = 0;
	} else {
		depot = TPageEditor_PageDepot(self);
		text_pix = TEditorItem_ParentItem(item);
		text = TPageEditor_LockItem(self, text_pix);
		style_ex = TPageEditor_LockInlineStyleEx(self, text->fInline);
		page_font_pix = style_ex->fPageFont;
		if (page_font_pix == slim_pix_nil) {
			page_font_pix = TPageDepot_DefaultPageFont(depot);
		}
		page_font = TPageDepot_LockItem(depot, page_font_pix);
		TI18NCharLenInfo_Init(&chlen_info, in_chset);
		item->uTextFragmentBase.fWidth = TPageDepot_GetCharsWidth(
			TPageEditor_PageDepot(self), page_font, SLIM_T("-"), 1, in_chset, &chlen_info);
		TPageDepot_UnlockItem(depot, page_font_pix);
		TPageEditor_UnlockInlineStyleEx(self, text->fInline);
		TPageEditor_UnlockItem(self, text_pix);
	}
	TPageEditor_UnlockItem(self, in_pix);
}

static void
TPageEditor_SaveLineSubTreeBaseY(TPageEditor *self, TEditorItem *in_item, TEditorStyle_InlineEx *in_style_ex,
								 TEditorLine_SubTreeStackItem *in_stack_item)
{
	TEditorItem *item;
	slim_int base_y;

	SLIM_ASSERT(in_stack_item->fSubTreeStartPix != slim_pix_nil);

	if (in_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
		base_y = in_stack_item->fComputedSubTreeBottom;
	else
		base_y = in_stack_item->fComputedSubTreeTop;

	item = TPageEditor_LocateItem(self, in_stack_item->fSubTreeStartPix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
	case SLIM_EDITOR_TYPEID_PROGRESS:
		item->uReplaced.fRect.fY = base_y;
		break;
	case SLIM_EDITOR_TYPEID_MARKER:
		item->uMarker.fRect.fY = base_y;
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		item->uOpenInline.fRect.fY = base_y;
		if (in_item != slim_nil) {
			SLIM_ASSERT(item->uOpenInline.fCloseInline != slim_pix_nil);
			in_item->uCloseInline.fRect.fY = base_y;
		}
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		SLIM_ASSERT(in_item != slim_nil && in_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINE);
		in_item->uCloseInline.fRect.fY = base_y;
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		item->uLineBGMark.fY = base_y;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageEditor_UnlocateItem(self, in_stack_item->fSubTreeStartPix);
}

static void
TPageEditor_Determine1InlineVPosition(TPageEditor *self, slim_pix in_pix, TEditorLine_SubTreeStackItem *in_stack_item)
{
	slim_int font_height, line_height;
	slim_int leading_top, leading_bottom;
	slim_int top, bottom;
	TEditorStyle_InlineEx *style_ex;

	style_ex = TPageEditor_LocateInlineStyleEx(self, in_pix);

	line_height = style_ex->fLineHeight;
	if (in_stack_item->fComputedSubTreeTop > style_ex->fV)
		in_stack_item->fComputedSubTreeTop = style_ex->fV;
	if (in_stack_item->fComputedSubTreeBottom < style_ex->fV + line_height)
		in_stack_item->fComputedSubTreeBottom = style_ex->fV + line_height;
	if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_NORMAL) {
		in_stack_item->fActualSubTreeTop = in_stack_item->fComputedSubTreeTop;
		in_stack_item->fActualSubTreeBottom = in_stack_item->fComputedSubTreeBottom;
	} else {
		/* stretch height of line box to height of content box */
		top = style_ex->fV;
		bottom = top + line_height;

		font_height = style_ex->fAscent + style_ex->fDescent;
		leading_top = (line_height - font_height) / 2;
		leading_bottom = line_height - font_height - leading_top;
		if (leading_top < 0)
			top += leading_top;
		if (leading_bottom < 0)
			bottom -= leading_bottom;

		if (in_stack_item->fActualSubTreeTop > top)
			in_stack_item->fActualSubTreeTop = top;
		if (in_stack_item->fActualSubTreeBottom < bottom)
			in_stack_item->fActualSubTreeBottom = bottom;
	}
	TPageEditor_UnlocateInlineStyleEx(self, in_pix);
}

static slim_int
TPageEditor_Determine2InlineVPosition(TPageEditor *self, TEditorStyle_InlineEx *in_style_ex,
									  slim_int in_item_y, slim_int in_item_height, slim_int in_outline_ext,
									  slim_bool in_is_replaced, slim_int *out_item_top, slim_int *out_item_bottom)
{
	slim_int y, top, bottom;

	SLIM_ASSERT(in_outline_ext >= 0);
	y = in_item_y;
	if (in_is_replaced) {
		top = y;
		bottom = y + in_item_height;
		if (in_style_ex->fMargin[SLIM_STYLE_TOP] < in_outline_ext)
			top = top + in_style_ex->fMargin[SLIM_STYLE_TOP] - in_outline_ext;
		if (in_style_ex->fMargin[SLIM_STYLE_BOTTOM] < in_outline_ext)
			bottom = bottom - in_style_ex->fMargin[SLIM_STYLE_BOTTOM] + in_outline_ext;
	} else {
		if (in_style_ex->fVerticalAlignEnum != SLIM_STYLE_ENUM_BOTTOM) {
			/* add leading top */
			y += (in_style_ex->fLineHeight - in_style_ex->fAscent - in_style_ex->fDescent) / 2;
		}
		top = y - in_outline_ext;
		bottom = y + in_item_height + in_outline_ext;
	}

	*out_item_top = top;
	*out_item_bottom = bottom;
	return y;
}

static slim_bool
TPageEditor_UpdateInlineYCoord(TPageEditor *self, slim_pix in_inline_pix,
							   slim_int in_top, slim_int in_height, slim_int in_offset_y,
							   slim_int *inout_y, slim_int *inout_height)
{
	TEditorStyle_InlineEx *style_ex;
	slim_int valign, y, font_height;
	slim_int cur_top, cur_bottom, min_top, max_bottom, top, bottom;

	cur_top = *inout_y;
	cur_bottom = cur_top + *inout_height;
	if (cur_top <= in_top && in_top + in_height <= cur_bottom)
		return slim_true;

	style_ex = TPageEditor_LocateInlineStyleEx(self, in_inline_pix);
	y = style_ex->fV + in_offset_y;
	valign = style_ex->fVerticalAlignEnum;
	font_height = style_ex->fAscent + style_ex->fDescent;
	if (valign != SLIM_STYLE_ENUM_BOTTOM) {
		y += (style_ex->fLineHeight - font_height) / 2;
	}
	min_top = y - style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP];
	max_bottom = y + font_height + style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	TPageEditor_UnlocateInlineStyleEx(self, in_inline_pix);

	top = SLIM_MAX(in_top, min_top);
	bottom = SLIM_MIN(in_top + in_height, max_bottom);
	if (top < bottom) {
		if (*inout_height == 0) {
			*inout_y = top;
			*inout_height = bottom - top;
		} else {
			*inout_y = SLIM_MIN(cur_top, top);
			*inout_height = SLIM_MAX(cur_bottom, bottom) - *inout_y;
		}
	}
	if (valign == SLIM_STYLE_ENUM_TOP || valign == SLIM_STYLE_ENUM_BOTTOM)
		return slim_true;
	return slim_false;
}

static void
TPageEditor_PropagateInlineYCoord(TPageEditor *self, slim_pix in_inline_pix,
								  slim_int in_top, slim_int in_height,
								  slim_int in_offset_y, slim_int in_inline_nest,
								  TEditorItem_Line *in_line, TEditorLine_SubTreeStack *in_stack)
{
	TEditorItem *item;
	TEditorItem_Inline *inline_item;
	TEditorItem_CloseInline *close_item;
	slim_pix inline_pix, bgmark_pix;
	slim_int nest, i;
	slim_bool br = slim_false;

	inline_pix = in_inline_pix;
	bgmark_pix = slim_pix_nil;
	for (nest = in_inline_nest; nest > 0; nest--) {
		if (slim_pix_nil == inline_pix) {
			/* workaround: to avoid box tree inconsistency. the paragraph is not closed. */
			break;
		}
		if (nest > in_stack->fUnclosedBGMarks) {
			inline_item = TPageEditor_LocateItem(self, inline_pix);
			if (inline_item->fParagraphItem) {
				item = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE);
				br = TPageEditor_UpdateInlineYCoord(self, inline_pix, in_top, in_height, in_offset_y,
					&item->uOpenInline.fRect.fY, &item->uOpenInline.fRect.fHeight);
				TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
			} else {
				/* workaround: to avoid box tree inconsistency. the paragraph is not closed. */
				br = slim_true;
			}
			TPageEditor_UnlocateItem(self, inline_pix);
		} else {
			if (bgmark_pix == slim_pix_nil) {
				bgmark_pix = in_line->fStartItem;
				for (i = 1; i < nest; i++) {
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
					if (!bgmark_pix)
						break;
#endif
					bgmark_pix = TPageEditor_NextItem(self, bgmark_pix);
				} 
			} else {
				bgmark_pix = TPageEditor_PrevItem(self, bgmark_pix);
			}
			SLIM_ASSERT(bgmark_pix != slim_pix_nil);
			if (nest > in_stack->fLineBGMarks) {
				item = TPageEditor_LocateItem(self, bgmark_pix);
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK);
				close_item = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
				br = TPageEditor_UpdateInlineYCoord(self, inline_pix, in_top, in_height, in_offset_y,
					&close_item->fRect.fY, &close_item->fRect.fHeight);
				TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
				TPageEditor_UnlocateItem(self, bgmark_pix);
			} else {
				item = TPageEditor_LocateItem(self, bgmark_pix);
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_LINEBGMARK);
				br = TPageEditor_UpdateInlineYCoord(self, inline_pix, in_top, in_height, in_offset_y,
					&item->uLineBGMark.fY, &item->uLineBGMark.fHeight);
				TPageEditor_UnlocateItem(self, bgmark_pix);
			}
		}
		if (br)
			break;
		inline_pix = TPageEditor_ParentItem(self, inline_pix);
	}
}

static void
TPageEditor_AdjustMarkerHPosition(TPageEditor *self, TEditorItem *in_item, TWordWrapState *in_ww_state)
{
	slim_int padding;

	if (in_item->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_PADDING)
		padding = in_ww_state->fMarkerPadding;
	else
		padding = 0;

#if defined(SLIM_CONFIG_USE_RTL) || defined(SLIM_CONFIG_USE_BIDI)
	if (in_ww_state->fDirection == SLIM_STYLE_ENUM_RTL) {
		slim_int rightedge;

		rightedge = in_ww_state->fLeftEdge + in_ww_state->fWidth;
		if (in_item->uMarker.fRect.fX + in_item->uMarker.fRect.fWidth > rightedge) {
			if (in_ww_state->fParaWidth == SLIM_INT_MAX)
				in_item->uMarker.fRect.fX = rightedge + in_ww_state->fParagraphRight;
			else
				in_item->uMarker.fRect.fX = in_ww_state->fParaWidth + in_ww_state->fParagraphRight;
			in_item->uMarker.fRect.fX = SLIM_MAX(in_item->uMarker.fRect.fX, rightedge - in_ww_state->fInitialX);
			in_item->uMarker.fRect.fX += padding;
		}
		return;
	}
#endif

	if (in_item->uMarker.fRect.fX < in_ww_state->fLeftEdge) {
		in_item->uMarker.fRect.fX = SLIM_MIN(-in_ww_state->fParagraphLeft, in_ww_state->fLeftEdge + in_ww_state->fInitialX);
		in_item->uMarker.fRect.fX -= padding + in_item->uMarker.fRect.fWidth;
	}
}

static slim_int
TPageEditor_Determine0InlinePosition(TPageEditor *self, TEditorItem_Line *in_line, TWordWrapState *in_ww_state)
{
	TEditorItem *item;
	TEditorItem_Text *text;
	TEditorItem_CloseInline *close_inline;
	TEditorStyle_InlineEx *style_ex;
	slim_pix pix, text_pix;
	slim_int subtree_nest, max_subtree_nest;
	slim_bool is_shy;

	/*
		for vertical position:
			- Count the maximum nest of aligned subtrees
			  (Subtrees are generated by inline boxes which vertical-align are top or bottom. See W3C WD-CSS21-20050613 10.8)
		for horizontal position:
			- Set width of text fragments of &shy;
			- Flip horizontal (only when RTL is enabled and BiDi is disabled)
	*/

	subtree_nest = max_subtree_nest = 1;
	pix = in_line->fStartItem;
#ifdef SLIM_CONFIG_USE_RTL
#ifndef SLIM_CONFIG_USE_BIDI
	if (in_ww_state->fDirection == SLIM_STYLE_ENUM_RTL) {
		for (;;) {
			is_shy = slim_false;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				text_pix = TEditorItem_ParentItem(item);
				text = TPageEditor_LocateItem(self, text_pix);
				is_shy = (text->fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_SHY);
				TPageEditor_UnlocateItem(self, text_pix);
				item->uTextFragmentBase.fX = in_line->fRect.fWidth - (item->uTextFragmentBase.fX + item->uTextFragmentBase.fWidth);
				break;
			case SLIM_EDITOR_TYPEID_IMAGE:
			case SLIM_EDITOR_TYPEID_CANVAS:
			case SLIM_EDITOR_TYPEID_INPUT:
			case SLIM_EDITOR_TYPEID_IFRAME:
			case SLIM_EDITOR_TYPEID_EMBED:
			case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			case SLIM_EDITOR_TYPEID_PROGRESS:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uReplaced.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					if (max_subtree_nest < subtree_nest + 1)
						max_subtree_nest = subtree_nest + 1;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uReplaced.fInline);
				item->uReplaced.fRect.fX = in_line->fRect.fWidth - (item->uReplaced.fRect.fX + item->uReplaced.fRect.fWidth);
				break;
			case SLIM_EDITOR_TYPEID_OPENINLINE:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uOpenInline.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest++;
					if (max_subtree_nest < subtree_nest)
						max_subtree_nest = subtree_nest;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uOpenInline.fInline);
				item->uOpenInline.fRect.fX = in_line->fRect.fWidth - (item->uOpenInline.fRect.fX + item->uOpenInline.fRect.fWidth);
				break;
			case SLIM_EDITOR_TYPEID_CLOSEINLINE:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uCloseInline.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest--;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uCloseInline.fInline);
				item->uCloseInline.fRect.fX = in_line->fRect.fWidth - (item->uCloseInline.fRect.fX + item->uCloseInline.fRect.fWidth);
				break;
			case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
				close_inline = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
				style_ex = TPageEditor_LocateInlineStyleEx(self, close_inline->fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest++;
					if (max_subtree_nest < subtree_nest)
						max_subtree_nest = subtree_nest;
				}
				TPageEditor_UnlocateInlineStyleEx(self, close_inline->fInline);
				TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
				break;
			case SLIM_EDITOR_TYPEID_LINEBGMARK:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uLineBGMark.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest++;
					if (max_subtree_nest < subtree_nest)
						max_subtree_nest = subtree_nest;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uLineBGMark.fInline);
				break;
			case SLIM_EDITOR_TYPEID_MARKER:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uMarker.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					if (max_subtree_nest < subtree_nest + 1)
						max_subtree_nest = subtree_nest + 1;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uMarker.fInline);
				item->uMarker.fRect.fX = in_line->fRect.fWidth - (item->uMarker.fRect.fX + item->uMarker.fRect.fWidth);
				break;
			case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
				item->uAbsoluteMark.fX = in_line->fRect.fWidth - item->uAbsoluteMark.fX;
				break;
			default:
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (is_shy) {
				/* the implementation is very dirty... */
				TPageEditor_SetShyTextFragmentWidth(self, in_line, pix, in_ww_state->fCharSet);
			}
			if (pix == in_line->fEndItem)
				break;
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}
	} else 
#endif /* SLIM_CONFIG_USE_BIDI */
#endif /* SLIM_CONFIG_USE_RTL */
	{
		for (;;) {
			is_shy = slim_false;
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
			case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
				text_pix = TEditorItem_ParentItem(item);
				text = TPageEditor_LocateItem(self, text_pix);
				is_shy = (text->fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_SHY);
				TPageEditor_UnlocateItem(self, text_pix);
				break;
			case SLIM_EDITOR_TYPEID_IMAGE:
			case SLIM_EDITOR_TYPEID_CANVAS:
			case SLIM_EDITOR_TYPEID_INPUT:
			case SLIM_EDITOR_TYPEID_IFRAME:
			case SLIM_EDITOR_TYPEID_EMBED:
			case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			case SLIM_EDITOR_TYPEID_PROGRESS:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uReplaced.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					if (max_subtree_nest < subtree_nest + 1)
						max_subtree_nest = subtree_nest + 1;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uReplaced.fInline);
				break;
			case SLIM_EDITOR_TYPEID_OPENINLINE:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uOpenInline.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest++;
					if (max_subtree_nest < subtree_nest)
						max_subtree_nest = subtree_nest;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uOpenInline.fInline);
				break;
			case SLIM_EDITOR_TYPEID_CLOSEINLINE:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uCloseInline.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest--;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uCloseInline.fInline);
				break;
			case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
				close_inline = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
				style_ex = TPageEditor_LocateInlineStyleEx(self, close_inline->fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest++;
					if (max_subtree_nest < subtree_nest)
						max_subtree_nest = subtree_nest;
				}
				TPageEditor_UnlocateInlineStyleEx(self, close_inline->fInline);
				TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
				break;
			case SLIM_EDITOR_TYPEID_LINEBGMARK:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uLineBGMark.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					subtree_nest++;
					if (max_subtree_nest < subtree_nest)
						max_subtree_nest = subtree_nest;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uLineBGMark.fInline);
				break;
			case SLIM_EDITOR_TYPEID_MARKER:
				style_ex = TPageEditor_LocateInlineStyleEx(self, item->uMarker.fInline);
				if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
					style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
					if (max_subtree_nest < subtree_nest + 1)
						max_subtree_nest = subtree_nest + 1;
				}
				TPageEditor_UnlocateInlineStyleEx(self, item->uMarker.fInline);
				break;
			default:
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (is_shy) {
				/* the implementation is very dirty... */
				TPageEditor_SetShyTextFragmentWidth(self, in_line, pix, in_ww_state->fCharSet);
			}
			if (pix == in_line->fEndItem)
				break;
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}
	}
	SLIM_ASSERT(subtree_nest >= 1);
	return max_subtree_nest;
}

static void
TPageEditor_Determine1InlinePosition(TPageEditor *self, TEditorItem_Line *in_line,
									 TWordWrapState *in_ww_state, TEditorLine_SubTreeStack *in_stack,
									 slim_int *out_computed_root_subtree_min_v, slim_int *out_computed_linebox_height,
									 slim_int *out_actual_linebox_min_v, slim_int *out_actual_linebox_height)
{
	TEditorLine_SubTreeStackItem *cur_stack_item;
	TEditorItem *item;
	TEditorItem_Text *text;
	TEditorItem_CloseInline *close_item;
	TEditorStyle_InlineEx *style_ex;
	slim_pix pix, inline_pix, text_pix, start_inline_pix, end_inline_pix;
	slim_int subtrees_over_top, subtrees_under_top, subtrees_over_bottom, subtrees_under_bottom, temp;
	slim_int subtrees_min_v, subtrees_max_v;
	slim_bool line_is_empty = slim_true;
	slim_bool exist_text_frag = slim_false;
	slim_bool full_standards;

	/*
		for vertical position:
			- Search minimum and maximum TEditorStyle_InlineEx::fV on each subtree
			- Save fV of alignment base (max for BOTTOM, min for others) to item's fY temporarily
			- Compute line's height by collecting all subtrees' heights (max fV - min fV)
			- Subtle work to prevent unexpected gaps between images that spread over lines
		for horizontal position:
			- nop here
	*/

	full_standards = TPageEditor_FullStandardsMode(self);

	in_stack->fCurIndex = 0;
	in_stack->fComputedLineBoxHeight = 0;
	cur_stack_item = &in_stack->fItems[0];
	cur_stack_item->fSubTreeStartPix = cur_stack_item->fInlinePix = slim_pix_nil;	/* means root (line itself) */
	cur_stack_item->fComputedSubTreeTop = cur_stack_item->fActualSubTreeTop = in_ww_state->fLineMinV;
	cur_stack_item->fComputedSubTreeBottom = cur_stack_item->fActualSubTreeBottom = in_ww_state->fLineMaxV;
	cur_stack_item->fSubTreesOverTop = cur_stack_item->fSubTreesOverBottom
		= cur_stack_item->fSubTreesUnderTop = cur_stack_item->fSubTreesUnderBottom = 0;

	pix = in_line->fStartItem;
	for (;;) {
		inline_pix = start_inline_pix = end_inline_pix = slim_pix_nil;
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			text_pix = TEditorItem_ParentItem(item);
			text = TPageEditor_LocateItem(self, text_pix);
			if (item->uTextFragmentBase.fWidth > 0)
				inline_pix = text->fInline;
			TPageEditor_UnlocateItem(self, text_pix);
			exist_text_frag = slim_true;
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			if (line_is_empty && pix == in_line->fEndItem)
				inline_pix = item->uLineBreak.fInline;
			/* linebreak that follows any visible elements does not contribute to the line height */
			/* this behavior prevents unexpected gap between images that spread over lines */
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uReplaced.fInline);
			inline_pix = item->uReplaced.fInline;
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
				start_inline_pix = end_inline_pix = item->uReplaced.fInline;
			TPageEditor_UnlocateInlineStyleEx(self, item->uReplaced.fInline);
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uOpenInline.fInline);
			if (item->uOpenInline.fRect.fWidth > 0
				|| style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0
				|| style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0
				|| style_ex->fPadding[SLIM_STYLE_TOP] > 0
				|| style_ex->fPadding[SLIM_STYLE_BOTTOM] > 0
				|| full_standards) {
				inline_pix = item->uOpenInline.fInline;
			}
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
				start_inline_pix = item->uOpenInline.fInline;
			TPageEditor_UnlocateInlineStyleEx(self, item->uOpenInline.fInline);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uCloseInline.fInline);
			if (item->uCloseInline.fRect.fWidth > 0
				|| style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0
				|| style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0
				|| style_ex->fPadding[SLIM_STYLE_TOP] > 0
				|| style_ex->fPadding[SLIM_STYLE_BOTTOM] > 0
				|| full_standards) {
				inline_pix = item->uCloseInline.fInline;
			}
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
				end_inline_pix = item->uCloseInline.fInline;
			TPageEditor_UnlocateInlineStyleEx(self, item->uCloseInline.fInline);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
			close_item = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, close_item->fInline);
			if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0
				|| style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0
				|| style_ex->fPadding[SLIM_STYLE_TOP] > 0
				|| style_ex->fPadding[SLIM_STYLE_BOTTOM] > 0
				|| full_standards) {
				inline_pix = close_item->fInline;
			}
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
				start_inline_pix = close_item->fInline;
			TPageEditor_UnlocateInlineStyleEx(self, close_item->fInline);
			TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
			break;
		case SLIM_EDITOR_TYPEID_LINEBGMARK:
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uLineBGMark.fInline);
			if (style_ex->fBorderWidth[SLIM_STYLE_TOP] > 0
				|| style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] > 0
				|| style_ex->fPadding[SLIM_STYLE_TOP] > 0
				|| style_ex->fPadding[SLIM_STYLE_BOTTOM] > 0
				|| full_standards) {
				inline_pix = item->uLineBGMark.fInline;
			}
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
				start_inline_pix = item->uLineBGMark.fInline;
			TPageEditor_UnlocateInlineStyleEx(self, item->uLineBGMark.fInline);
			break;
		case SLIM_EDITOR_TYPEID_MARKER:
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uMarker.fInline);
			if (item->uMarker.fRect.fHeight > 0)
				inline_pix = item->uMarker.fInline;
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM)
				start_inline_pix = end_inline_pix = item->uMarker.fInline;
			TPageEditor_UnlocateInlineStyleEx(self, item->uMarker.fInline);
			break;
		default:
			break;
		}

		if (start_inline_pix != slim_pix_nil) {
			in_stack->fCurIndex++;
			cur_stack_item = &in_stack->fItems[in_stack->fCurIndex];
			cur_stack_item->fSubTreeStartPix = pix;
			cur_stack_item->fInlinePix = start_inline_pix;
			cur_stack_item->fComputedSubTreeTop = cur_stack_item->fActualSubTreeTop = SLIM_INT_MAX;
			cur_stack_item->fComputedSubTreeBottom = cur_stack_item->fActualSubTreeBottom = SLIM_INT_MIN;
			cur_stack_item->fSubTreesOverTop = cur_stack_item->fSubTreesOverBottom
				= cur_stack_item->fSubTreesUnderTop = cur_stack_item->fSubTreesUnderBottom = 0;
		}
		if (inline_pix != slim_pix_nil) {
			TPageEditor_Determine1InlineVPosition(self, inline_pix, cur_stack_item);
			line_is_empty = slim_false;
		}
		if (end_inline_pix != slim_pix_nil) {
			SLIM_ASSERT(in_stack->fCurIndex >= 1);
			SLIM_ASSERT(end_inline_pix == cur_stack_item->fInlinePix);
			style_ex = TPageEditor_LocateInlineStyleEx(self, end_inline_pix);

			if (cur_stack_item->fActualSubTreeTop == SLIM_INT_MAX) {
				cur_stack_item->fComputedSubTreeTop = cur_stack_item->fComputedSubTreeBottom
					= cur_stack_item->fActualSubTreeTop = cur_stack_item->fActualSubTreeBottom = 0;
			}
			TPageEditor_SaveLineSubTreeBaseY(self, item, style_ex, cur_stack_item);
			temp = cur_stack_item->fComputedSubTreeBottom - cur_stack_item->fComputedSubTreeTop;
			if (in_stack->fComputedLineBoxHeight < temp)
				in_stack->fComputedLineBoxHeight = temp;

			subtrees_min_v = cur_stack_item->fActualSubTreeTop;
			temp = cur_stack_item->fComputedSubTreeTop - cur_stack_item->fSubTreesOverTop;
			if (subtrees_min_v > temp)
				subtrees_min_v = temp;
			temp = cur_stack_item->fComputedSubTreeBottom - cur_stack_item->fSubTreesOverBottom;
			if (subtrees_min_v > temp)
				subtrees_min_v = temp;
			subtrees_max_v = cur_stack_item->fActualSubTreeBottom;
			temp = cur_stack_item->fComputedSubTreeTop + cur_stack_item->fSubTreesUnderTop;
			if (subtrees_max_v < temp)
				subtrees_max_v = temp;
			temp = cur_stack_item->fComputedSubTreeBottom + cur_stack_item->fSubTreesUnderBottom;
			if (subtrees_max_v < temp)
				subtrees_max_v = temp;
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
				subtrees_over_top = subtrees_under_top = 0;
				subtrees_over_bottom = cur_stack_item->fComputedSubTreeBottom - subtrees_min_v;
				subtrees_under_bottom = subtrees_max_v - cur_stack_item->fComputedSubTreeBottom;
			} else {
				subtrees_over_top = cur_stack_item->fComputedSubTreeTop - subtrees_min_v;
				subtrees_under_top = subtrees_max_v - cur_stack_item->fComputedSubTreeTop;
				subtrees_over_bottom = subtrees_under_bottom = 0;
			}

			TPageEditor_UnlocateInlineStyleEx(self, end_inline_pix);

			in_stack->fCurIndex--;
			cur_stack_item = &in_stack->fItems[in_stack->fCurIndex];
			if (cur_stack_item->fSubTreesOverTop < subtrees_over_top)
				cur_stack_item->fSubTreesOverTop = subtrees_over_top;
			if (cur_stack_item->fSubTreesUnderTop < subtrees_under_top)
				cur_stack_item->fSubTreesUnderTop = subtrees_under_top;
			if (cur_stack_item->fSubTreesOverBottom < subtrees_over_bottom)
				cur_stack_item->fSubTreesOverBottom = subtrees_over_bottom;
			if (cur_stack_item->fSubTreesUnderBottom < subtrees_under_bottom)
				cur_stack_item->fSubTreesUnderBottom = subtrees_under_bottom;
		}

		TPageEditor_UnlocateItem(self, pix);
		if (pix == in_line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	while (in_stack->fCurIndex > 0) {
		SLIM_ASSERT(cur_stack_item->fInlinePix != slim_pix_nil);
		style_ex = TPageEditor_LocateInlineStyleEx(self, cur_stack_item->fInlinePix);

		if (cur_stack_item->fActualSubTreeTop == SLIM_INT_MAX) {
			cur_stack_item->fComputedSubTreeTop = cur_stack_item->fComputedSubTreeBottom
				= cur_stack_item->fActualSubTreeTop = cur_stack_item->fActualSubTreeBottom = 0;
		}
		TPageEditor_SaveLineSubTreeBaseY(self, slim_nil, style_ex, cur_stack_item);
		temp = cur_stack_item->fComputedSubTreeBottom - cur_stack_item->fComputedSubTreeTop;
		if (in_stack->fComputedLineBoxHeight < temp)
			in_stack->fComputedLineBoxHeight = temp;

		subtrees_min_v = cur_stack_item->fActualSubTreeTop;
		temp = cur_stack_item->fComputedSubTreeTop - cur_stack_item->fSubTreesOverTop;
		if (subtrees_min_v > temp)
			subtrees_min_v = temp;
		temp = cur_stack_item->fComputedSubTreeBottom - cur_stack_item->fSubTreesOverBottom;
		if (subtrees_min_v > temp)
			subtrees_min_v = temp;
		subtrees_max_v = cur_stack_item->fActualSubTreeBottom;
		temp = cur_stack_item->fComputedSubTreeTop + cur_stack_item->fSubTreesUnderTop;
		if (subtrees_max_v < temp)
			subtrees_max_v = temp;
		temp = cur_stack_item->fComputedSubTreeBottom + cur_stack_item->fSubTreesUnderBottom;
		if (subtrees_max_v < temp)
			subtrees_max_v = temp;
		if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
			subtrees_over_top = subtrees_under_top = 0;
			subtrees_over_bottom = cur_stack_item->fComputedSubTreeBottom - subtrees_min_v;
			subtrees_under_bottom = subtrees_max_v - cur_stack_item->fComputedSubTreeBottom;
		} else {
			subtrees_over_top = cur_stack_item->fComputedSubTreeTop - subtrees_min_v;
			subtrees_under_top = subtrees_max_v - cur_stack_item->fComputedSubTreeTop;
			subtrees_over_bottom = subtrees_under_bottom = 0;
		}

		TPageEditor_UnlocateInlineStyleEx(self, cur_stack_item->fInlinePix);

		in_stack->fCurIndex--;
		cur_stack_item = &in_stack->fItems[in_stack->fCurIndex];
		if (cur_stack_item->fSubTreesOverTop < subtrees_over_top)
			cur_stack_item->fSubTreesOverTop = subtrees_over_top;
		if (cur_stack_item->fSubTreesUnderTop < subtrees_under_top)
			cur_stack_item->fSubTreesUnderTop = subtrees_under_top;
		if (cur_stack_item->fSubTreesOverBottom < subtrees_over_bottom)
			cur_stack_item->fSubTreesOverBottom = subtrees_over_bottom;
		if (cur_stack_item->fSubTreesUnderBottom < subtrees_under_bottom)
			cur_stack_item->fSubTreesUnderBottom = subtrees_under_bottom;
	}
	SLIM_ASSERT(in_stack->fCurIndex == 0);

	if (line_is_empty && exist_text_frag) {
		/* the code below rescues the line that has only <internal-newline> */
		/* now empty text can behave as normal strut */
		pix = in_line->fStartItem;
		for (;;) {
			item = TPageEditor_LocateItem(self, pix);
			if ((item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
				|| (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
				text_pix = TEditorItem_ParentItem(item);
				text = TPageEditor_LocateItem(self, text_pix);
				inline_pix = text->fInline;
				TPageEditor_UnlocateItem(self, text_pix);
				if (inline_pix != slim_pix_nil) {
					TPageEditor_Determine1InlineVPosition(self, inline_pix, cur_stack_item);
					line_is_empty = slim_false;
					TPageEditor_UnlocateItem(self, pix);
					break;
				}
			}
			TPageEditor_UnlocateItem(self, pix);
			if (pix == in_line->fEndItem)
				break;
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}
	}

	if (cur_stack_item->fActualSubTreeTop == SLIM_INT_MAX) {
		cur_stack_item->fComputedSubTreeTop = cur_stack_item->fComputedSubTreeBottom
			= cur_stack_item->fActualSubTreeTop = cur_stack_item->fActualSubTreeBottom = 0;
	}
	temp = cur_stack_item->fComputedSubTreeBottom - cur_stack_item->fComputedSubTreeTop;
	if (in_stack->fComputedLineBoxHeight <= temp) {
		in_stack->fComputedLineBoxHeight = temp;
	} else {
		cur_stack_item->fComputedSubTreeBottom =
			cur_stack_item->fComputedSubTreeTop + in_stack->fComputedLineBoxHeight;
	}

	subtrees_min_v = cur_stack_item->fActualSubTreeTop;
	temp = cur_stack_item->fComputedSubTreeTop - cur_stack_item->fSubTreesOverTop;
	if (subtrees_min_v > temp)
		subtrees_min_v = temp;
	temp = cur_stack_item->fComputedSubTreeBottom - cur_stack_item->fSubTreesOverBottom;
	if (subtrees_min_v > temp)
		subtrees_min_v = temp;
	subtrees_max_v = cur_stack_item->fActualSubTreeBottom;
	temp = cur_stack_item->fComputedSubTreeTop + cur_stack_item->fSubTreesUnderTop;
	if (subtrees_max_v < temp)
		subtrees_max_v = temp;
	temp = cur_stack_item->fComputedSubTreeBottom + cur_stack_item->fSubTreesUnderBottom;
	if (subtrees_max_v < temp)
		subtrees_max_v = temp;

	*out_computed_root_subtree_min_v = cur_stack_item->fComputedSubTreeTop;
	*out_computed_linebox_height = in_stack->fComputedLineBoxHeight;
	*out_actual_linebox_min_v = subtrees_min_v;
	*out_actual_linebox_height = subtrees_max_v - subtrees_min_v;
}

static slim_bool
TPageEditor_Determine2InlinePosition(TPageEditor *self, slim_pix in_line_pix, TWordWrapState *in_ww_state, slim_int in_text_align,
									 slim_int in_computed_root_subtree_min_v, slim_int in_computed_linebox_height,
									 slim_int in_line_top_y, TEditorLine_SubTreeStack *in_stack, slim_int *out_left, slim_int *out_right,
									 slim_int *out_replaced_margin_right, slim_int *out_underhang, slim_int *out_overhang)
{
	TEditorItem *item;
	TEditorItem_Line *line;
	TEditorItem_Text *text;
	TEditorItem_Inline *inline_item;
	TEditorItem_OpenInline *open_item;
	TEditorItem_CloseInline *close_item;
	TEditorItem_FloatBase *fb;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TRect r;
	slim_int inline_nest, dx, top, bottom, replaced_margin_right, outline_ext;
	slim_int items_left_x, items_right_x, items_top_y, items_bottom_y, *base_y;
	slim_pix pix, text_pix;
	slim_bool need_add_float, ok = slim_true;

#ifdef SLIM_MHA_STM40_CENTERTAG_PATCH
	slim_int align, lrw, iww, iwale, iwle, lrX;
#endif
	/*
		for vertical position:
			- Determine final y-coordinate of each line item from line height and each subtree's saved fV
			- Propagate y-coordinate of an inline to ancesters in the subtree (not FullStandards mode)
		for horizontal position:
			- Adjust x-coordinate of each line item depending on text-indent
			- Adjust x-coordinate of marker additionally to prevent lapping over floats
			- Make LineBGMark referring in_line_pix to draw background of wrapped inline box
	*/

	line = TPageEditor_LockItem(self, in_line_pix);

	inline_nest = replaced_margin_right = 0;
	in_stack->fCurIndex = 0;
	base_y = &in_stack->fItems[0].fActualSubTreeTop;
	*base_y = in_computed_root_subtree_min_v;

#ifdef SLIM_MHA_STM40_CENTERTAG_PATCH
	align = in_text_align;
	lrw = line->fRect.fWidth;
	iww = in_ww_state->fAvailWidth;
	iwale = in_ww_state->fAvailLeftEdge;
	iwle = in_ww_state->fLeftEdge;
	lrX = line->fRect.fX;

	if ((align == SLIM_STYLE_ENUM_CENTER) || (align == SLIM_STYLE_ENUM_X_CENTER))
	{
			if (lrw < iww)
			{
				lrX += ((iww - lrw) / 2);
				lrX += iwale - iwle;
			}
	} 
#endif /* SLIM_MHA_STM40_CENTERTAG_PATCH */
	/*
		Absolutely irational workaround for the CENTERTAG problem on the STM40 platform of MHA
		For unknown reasons the code for SLIM_STYLE_ENUM_X_CENTER doesn't work !
		I mean this line:
		line->fRect.fX += ((in_ww_state->fWidth - line->fRect.fAvailWidth) / 2);
		gives result 0 when compiled with the STM40 compiler and executed on the MHA platform
		No matter the values of in_ww_state->fWidth line->fRect.fWidth, e.g.: 876, 198
		The code before, though it is the same, only using local variables, gives the right result.
	*/


	switch (in_text_align) {
	case SLIM_STYLE_ENUM_CENTER:
	case SLIM_STYLE_ENUM_X_CENTER:
		if (line->fRect.fWidth < in_ww_state->fWidth) {
			line->fRect.fX += (in_ww_state->fAvailWidth - line->fRect.fWidth) / 2;
			line->fRect.fX += (in_ww_state->fAvailLeftEdge - in_ww_state->fLeftEdge);
		}
		break;
	case SLIM_STYLE_ENUM_RIGHT:
	case SLIM_STYLE_ENUM_X_RIGHT:
		if (line->fRect.fWidth < in_ww_state->fWidth)
			line->fRect.fX += in_ww_state->fWidth - line->fRect.fWidth;
		break;
	default:
		break;
	}

#ifdef SLIM_MHA_STM40_CENTERTAG_PATCH
	if ((align == SLIM_STYLE_ENUM_CENTER) || (align == SLIM_STYLE_ENUM_X_CENTER))
		line->fRect.fX = lrX;
#endif

#ifdef SLIM_CONFIG_USE_BIDI
	if (in_ww_state->fDirection == SLIM_STYLE_ENUM_RTL)
		line->fRect.fX -= in_ww_state->fInitialX;
#endif
	dx = line->fRect.fX;
	line->fRect.fWidth -= in_ww_state->fInitialX;
#ifndef SLIM_CONFIG_USE_BIDI
#ifdef SLIM_CONFIG_USE_RTL
	if (in_ww_state->fDirection != SLIM_STYLE_ENUM_RTL)
#endif
#endif
		line->fRect.fX += in_ww_state->fInitialX;

	items_top_y = line->fRect.fY;
	items_bottom_y = line->fRect.fY + line->fRect.fHeight;
	items_left_x = line->fRect.fX;
	items_right_x = line->fRect.fX + line->fRect.fWidth;

	pix = line->fStartItem;
	for (;;) {
		item = TPageEditor_LocateItem(self, pix);
		need_add_float = slim_false;
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			text_pix = TEditorItem_ParentItem(item);
			text = TPageEditor_LocateItem(self, text_pix);
			inline_item = TPageEditor_LocateItem(self, text->fInline);
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, text->fInline);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			else
				outline_ext = 0;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, text->fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, text->fInline);
			item->uTextFragmentBase.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
				in_line_top_y + (style_ex->fV - (*base_y)),
				item->uTextFragmentBase.fHeight, outline_ext, slim_false, &top, &bottom);
			if (item->uTextFragmentBase.fWidth > 0 && item->uTextFragmentBase.fHeight > 0 &&
				!TPageEditor_FullStandardsMode(self)) {
				TPageEditor_PropagateInlineYCoord(self, text->fInline,
					item->uTextFragmentBase.fY, item->uTextFragmentBase.fHeight, in_line_top_y - (*base_y),
					inline_nest, line, in_stack);
			}
			TPageEditor_UnlocateInlineStyleEx(self, text->fInline);

			item->uTextFragmentBase.fX += dx;
			TPageEditor_UpdateInlineHang(self, inline_item, text->fInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_false,
				item->uTextFragmentBase.fX, 0,
				item->uTextFragmentBase.fX + item->uTextFragmentBase.fWidth, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);

			TPageEditor_UnlocateItem(self, text->fInline);
			TPageEditor_UnlocateItem(self, text_pix);
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			inline_item = TPageEditor_LocateItem(self, item->uReplaced.fInline);
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, item->uReplaced.fInline);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			else
				outline_ext = 0;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, item->uReplaced.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uReplaced.fInline);
			switch (style_ex->fVerticalAlignEnum) {
			case SLIM_STYLE_ENUM_TOP:
				item->uReplaced.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - item->uReplaced.fRect.fY),
					item->uReplaced.fRect.fHeight, outline_ext, slim_true, &top, &bottom);
				break;
			case SLIM_STYLE_ENUM_BOTTOM:
				item->uReplaced.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (item->uReplaced.fRect.fY - in_computed_linebox_height)),
					item->uReplaced.fRect.fHeight, outline_ext, slim_true, &top, &bottom);
				break;
			default:
				item->uReplaced.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)),
					item->uReplaced.fRect.fHeight, outline_ext, slim_true, &top, &bottom);
				if (item->uReplaced.fRect.fWidth > 0 && item->uReplaced.fRect.fHeight > 0 &&
					!TPageEditor_FullStandardsMode(self)) {
					TPageEditor_PropagateInlineYCoord(self, TPageEditor_ParentItem(self, item->uReplaced.fInline),
						item->uReplaced.fRect.fY, item->uReplaced.fRect.fHeight, line->fRect.fY - (*base_y),
						inline_nest, line, in_stack);
				}
				break;
			}

			item->uReplaced.fRect.fX += dx;
			TPageEditor_UpdateInlineHang(self, inline_item, item->uReplaced.fInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_true,
				item->uReplaced.fRect.fX, style_ex->fMargin[SLIM_STYLE_LEFT] - outline_ext,
				item->uReplaced.fRect.fX + item->uReplaced.fRect.fWidth, style_ex->fMargin[SLIM_STYLE_RIGHT] - outline_ext,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			/* replaced_margin_right is used for calculation of width of block-level replaced element. */
			if (replaced_margin_right < item->uReplaced.fRect.fX + item->uReplaced.fRect.fWidth)
				replaced_margin_right = item->uReplaced.fRect.fX + item->uReplaced.fRect.fWidth;

			TPageEditor_UnlocateInlineStyleEx(self, item->uReplaced.fInline);
			TPageEditor_UnlocateItem(self, item->uReplaced.fInline);

			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINEBLOCKMARK) {
				fb = TPageEditor_LocateItem(self, item->uInlineBlockMark.fFloatBase);
				fb->fX = item->uInlineBlockMark.fRect.fX;
				fb->fY = item->uInlineBlockMark.fRect.fY;
				TPageEditor_UnlocateItem(self, item->uInlineBlockMark.fFloatBase);
			}
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			inline_item = TPageEditor_LocateItem(self, item->uOpenInline.fInline);
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, item->uOpenInline.fInline);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			else
				outline_ext = 0;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, item->uOpenInline.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uOpenInline.fInline);
			switch (style_ex->fVerticalAlignEnum) {
			case SLIM_STYLE_ENUM_TOP:
				in_stack->fCurIndex++;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
				*base_y = item->uOpenInline.fRect.fY;
				item->uOpenInline.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					item->uOpenInline.fRect.fHeight, outline_ext, slim_false, &top, &bottom);
				break;
			case SLIM_STYLE_ENUM_BOTTOM:
				in_stack->fCurIndex++;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
				*base_y = item->uOpenInline.fRect.fY - in_computed_linebox_height;
				item->uOpenInline.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					item->uOpenInline.fRect.fHeight, outline_ext, slim_false, &top, &bottom);
				break;
			default:
				item->uOpenInline.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					item->uOpenInline.fRect.fHeight, outline_ext, slim_false, &top, &bottom);
				if (item->uOpenInline.fRect.fHeight > 0 && !TPageEditor_FullStandardsMode(self)) {
					TPageEditor_PropagateInlineYCoord(self, TPageEditor_ParentItem(self, item->uOpenInline.fInline),
						item->uOpenInline.fRect.fY, item->uOpenInline.fRect.fHeight, in_line_top_y - (*base_y),
						inline_nest, line, in_stack);
				}
				break;
			}

			item->uOpenInline.fRect.fX += dx;
			if (item->uOpenInline.fBGRight != SLIM_INT_MIN)
				item->uOpenInline.fBGRight += dx;
			TPageEditor_UpdateInlineHang(self, inline_item, item->uOpenInline.fInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_true,
				item->uOpenInline.fRect.fX, style_ex->fMargin[SLIM_STYLE_LEFT] - outline_ext,
				SLIM_MAX(item->uOpenInline.fRect.fX + item->uOpenInline.fRect.fWidth, item->uOpenInline.fBGRight) + outline_ext, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);
			TPageEditor_UnlocateInlineStyleEx(self, item->uOpenInline.fInline);
			TPageEditor_UnlocateItem(self, item->uOpenInline.fInline);

			inline_nest++;
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			inline_nest--;
			SLIM_ASSERT(inline_nest >= 0);
			inline_item = TPageEditor_LocateItem(self, item->uCloseInline.fInline);
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, item->uCloseInline.fInline);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			else
				outline_ext = 0;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, item->uCloseInline.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uCloseInline.fInline);
			if (inline_nest < in_stack->fUnclosedBGMarks) {
				/* corresponding CloseInlineBGMark is on the same line */
				/* item->uCloseInline.fRect.fY is already computed at CloseInlineBGMark */
				in_stack->fUnclosedBGMarks--;
			} else {
				/* corresponding OpenInline is on the same line */
				open_item = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
				if (item->uCloseInline.fRect.fHeight > open_item->fRect.fHeight) {
					item->uCloseInline.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
						in_line_top_y + (style_ex->fV - (*base_y)
							- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
						item->uCloseInline.fRect.fHeight, outline_ext, slim_false, &top, &bottom);
					if (item->uCloseInline.fRect.fHeight > 0 && !TPageEditor_FullStandardsMode(self)) {
						TPageEditor_PropagateInlineYCoord(self, TPageEditor_ParentItem(self, item->uCloseInline.fInline),
							item->uCloseInline.fRect.fY, item->uCloseInline.fRect.fHeight, in_line_top_y - (*base_y),
							inline_nest, line, in_stack);
					}
					open_item->fRect.fY = item->uCloseInline.fRect.fY;
					open_item->fRect.fHeight = item->uCloseInline.fRect.fHeight;
				} else {
					item->uCloseInline.fRect.fY = open_item->fRect.fY;
					item->uCloseInline.fRect.fHeight = open_item->fRect.fHeight;
				}
				TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
			}
			if (style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_TOP ||
				style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_BOTTOM) {
				in_stack->fCurIndex--;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
			}

			item->uCloseInline.fRect.fX += dx;
			if (item->uCloseInline.fBGLeft != SLIM_INT_MAX)
				item->uCloseInline.fBGLeft += dx;
			TPageEditor_UpdateInlineHang(self, inline_item, item->uCloseInline.fInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_false,
				SLIM_MIN(item->uCloseInline.fRect.fX, item->uCloseInline.fBGLeft) - outline_ext, 0,
				item->uCloseInline.fRect.fX + item->uCloseInline.fRect.fWidth, style_ex->fMargin[SLIM_STYLE_RIGHT] - outline_ext,
				0, 0, &items_left_x, &items_right_x, slim_nil, slim_nil);

			TPageEditor_UnlocateInlineStyleEx(self, item->uCloseInline.fInline);
			TPageEditor_UnlocateItem(self, item->uCloseInline.fInline);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
			close_item = TPageEditor_LocateItem(self, item->uCloseInlineBGMark.fCloseInline);
			inline_item = TPageEditor_LocateItem(self, close_item->fInline);
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, close_item->fInline);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			else
				outline_ext = 0;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, close_item->fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, close_item->fInline);
			switch (style_ex->fVerticalAlignEnum) {
			case SLIM_STYLE_ENUM_TOP:
				in_stack->fCurIndex++;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
				*base_y = close_item->fRect.fY;
				close_item->fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					close_item->fRect.fHeight, outline_ext, slim_false, &top, &bottom);
				break;
			case SLIM_STYLE_ENUM_BOTTOM:
				in_stack->fCurIndex++;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
				*base_y = close_item->fRect.fY - in_computed_linebox_height;
				close_item->fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					close_item->fRect.fHeight, outline_ext, slim_false, &top, &bottom);
				break;
			default:
				close_item->fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					close_item->fRect.fHeight, outline_ext, slim_false, &top, &bottom);
				if (close_item->fRect.fHeight > 0 && !TPageEditor_FullStandardsMode(self)) {
					TPageEditor_PropagateInlineYCoord(self, TPageEditor_ParentItem(self, close_item->fInline),
						close_item->fRect.fY, close_item->fRect.fHeight, in_line_top_y - (*base_y),
						inline_nest, line, in_stack);
				}
				break;
			}

			TPageEditor_UpdateInlineHang(self, inline_item, item->uCloseInlineBGMark.fCloseInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_false,
				0, 0, 0, 0,
				top, bottom, slim_nil, slim_nil, &items_top_y, &items_bottom_y);

			TPageEditor_UnlocateInlineStyleEx(self, close_item->fInline);
			TPageEditor_UnlocateItem(self, close_item->fInline);
			TPageEditor_UnlocateItem(self, item->uCloseInlineBGMark.fCloseInline);
			inline_nest++;
			break;
		case SLIM_EDITOR_TYPEID_LINEBGMARK:
			item->uLineBGMark.fLine = in_line_pix;
			inline_item = TPageEditor_LocateItem(self, item->uLineBGMark.fInline);
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, item->uLineBGMark.fInline);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
			else
				outline_ext = 0;
			TPageEditor_UnlocateInlineDisplayStyleEx(self, item->uLineBGMark.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uLineBGMark.fInline);
			switch (style_ex->fVerticalAlignEnum) {
			case SLIM_STYLE_ENUM_TOP:
				in_stack->fCurIndex++;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
				*base_y = item->uLineBGMark.fY;
				item->uLineBGMark.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					item->uLineBGMark.fHeight, outline_ext, slim_false, &top, &bottom);
				break;
			case SLIM_STYLE_ENUM_BOTTOM:
				in_stack->fCurIndex++;
				base_y = &in_stack->fItems[in_stack->fCurIndex].fActualSubTreeTop;
				*base_y = item->uLineBGMark.fY - in_computed_linebox_height;
				item->uLineBGMark.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					item->uLineBGMark.fHeight, outline_ext, slim_false, &top, &bottom);
				break;
			default:
				item->uLineBGMark.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_TOP]),
					item->uLineBGMark.fHeight, outline_ext, slim_false, &top, &bottom);
				if (item->uLineBGMark.fHeight > 0 && !TPageEditor_FullStandardsMode(self)) {
					TPageEditor_PropagateInlineYCoord(self, TPageEditor_ParentItem(self, item->uLineBGMark.fInline),
						item->uLineBGMark.fY, item->uLineBGMark.fHeight, in_line_top_y - (*base_y),
						inline_nest, line, in_stack);
				}
				break;
			}

			TPageEditor_UpdateInlineHang(self, inline_item, item->uLineBGMark.fInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_false,
				line->fRect.fX - outline_ext, 0,
				line->fRect.fX + line->fRect.fWidth + outline_ext, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);

			TPageEditor_UnlocateInlineStyleEx(self, item->uLineBGMark.fInline);
			TPageEditor_UnlocateItem(self, item->uLineBGMark.fInline);
			inline_nest++;
			break;
		case SLIM_EDITOR_TYPEID_MARKER:
			inline_item = TPageEditor_LocateItem(self, item->uMarker.fInline);
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uMarker.fInline);
			/* Ugh!: for this abnormal usage of fVerticalAlignPx, see the comment at
			 * slim_editor_style_inline.c:TPageEditor_ComputeMarkerInlineStyle() */
			switch (style_ex->fVerticalAlignEnum) {
			case SLIM_STYLE_ENUM_TOP:
				item->uMarker.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - item->uMarker.fRect.fY
						- style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fAscent - style_ex->fVerticalAlignPx),
					item->uMarker.fRect.fHeight, 0, slim_false, &top, &bottom);
				break;
			case SLIM_STYLE_ENUM_BOTTOM:
				item->uMarker.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (item->uMarker.fRect.fY - in_computed_linebox_height)
						- style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fAscent - style_ex->fVerticalAlignPx),
					item->uMarker.fRect.fHeight, 0, slim_false, &top, &bottom);
				break;
			default:
				item->uMarker.fRect.fY = TPageEditor_Determine2InlineVPosition(self, style_ex,
					in_line_top_y + (style_ex->fV - (*base_y)
						- style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fAscent - style_ex->fVerticalAlignPx),
					item->uMarker.fRect.fHeight, 0, slim_false, &top, &bottom);
				break;
			}

			item->uMarker.fRect.fX += dx;
			if (!(item->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_INSIDE))
				TPageEditor_AdjustMarkerHPosition(self, item, in_ww_state);
			TPageEditor_UpdateInlineHang(self, inline_item, item->uMarker.fInline, slim_pix_nil,
				in_ww_state->fParaX, in_ww_state->fParaY, slim_false,
				item->uMarker.fRect.fX, 0,
				item->uMarker.fRect.fX + item->uMarker.fRect.fWidth, 0,
				top, bottom, &items_left_x, &items_right_x, &items_top_y, &items_bottom_y);

			TPageEditor_UnlocateInlineStyleEx(self, item->uMarker.fInline);
			TPageEditor_UnlocateItem(self, item->uMarker.fInline);
			break;
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			/* Ugh!: need adjust uAbsoluteMark.fY by vertical-align? */
			item->uAbsoluteMark.fX += dx;
			if (item->uAbsoluteMark.fFloatBase != slim_pix_nil) {
				fb = TPageEditor_LocateItem(self, item->uAbsoluteMark.fFloatBase);
				if (fb->fCoordRelativeToX == in_ww_state->fParagraphPix)
					fb->fX = item->uAbsoluteMark.fX;
				if (fb->fCoordRelativeToY == in_ww_state->fParagraphPix)
					fb->fY = item->uAbsoluteMark.fY;
				TPageEditor_UnlocateItem(self, item->uAbsoluteMark.fFloatBase);
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			if ((item->uFloatMark.fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED) == SLIM_FLAG_NONE) {
				TEditorStyle_BlockEx *block_style_ex;
				TEditorItem_Block *block;
				slim_pix block_pix;
				slim_int clear, rightedge;
				slim_bool overflow;

				need_add_float = slim_true;
				block_pix = TPageEditor_FirstChild(self, item->uFloatMark.fFloatBase);
				block = TPageEditor_LocateItem(self, block_pix);
				r.fY = in_ww_state->fFloatBaseY + line->fRect.fHeight;
				r.fWidth = block->fStyle.fMargin[SLIM_STYLE_LEFT] + block->fRect.fWidth + block->fStyle.fMargin[SLIM_STYLE_RIGHT];
				r.fHeight = block->fStyle.fMargin[SLIM_STYLE_TOP] + block->fRect.fHeight + block->fStyle.fMargin[SLIM_STYLE_BOTTOM];
				TPageEditor_UnlocateItem(self, block_pix);
				block_style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
				clear = block_style_ex->fClear;
				TPageEditor_UnlocateBlockStyleEx(self, block_pix);
				rightedge = (in_ww_state->fParaWidth == SLIM_INT_MAX) ? SLIM_INT_MAX : in_ww_state->fFloatBaseX + in_ww_state->fParaWidth;
				TPageEditor_DetermineFloatPosition(self, in_ww_state->fFloatBasePix, in_ww_state->fFloatBaseX, rightedge, &r,
					item->uFloatMark.fAlign, clear, &overflow);
				fb = TPageEditor_LocateItem(self, item->uFloatMark.fFloatBase);
				fb->fCoordRelativeTo = in_ww_state->fFloatBasePix;
				fb->fX = r.fX;
				fb->fY = r.fY;
				TPageEditor_UnlocateItem(self, item->uFloatMark.fFloatBase);
				item->uFloatMark.fFloatMarkFlag |= SLIM_EDITOR_FLOATMARK_ADDED;
			}
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (need_add_float) {
			ok = TPageEditor_AddFloat(self, in_ww_state->fFloatBasePix, &r, item->uFloatMark.fAlign);
			if (!ok)
				break;
		}
		if (pix == line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	TPageEditor_UnlockItem(self, in_line_pix);
	if (!ok)
		return slim_false;

	SLIM_ASSERT(in_stack->fUnclosedBGMarks == in_stack->fLineBGMarks);

	*out_left = items_left_x;
	*out_right = items_right_x;
	*out_replaced_margin_right = replaced_margin_right;
	*out_underhang = line->fRect.fY - items_top_y;
	*out_overhang = items_bottom_y - (line->fRect.fY + line->fRect.fHeight);
	return slim_true;
}

#define SLIM_EDITOR_STATIC_LINESUBTREE 2

static slim_pix
TPageEditor_FormatLineX(TPageEditor *self, TEditorItem_Line *in_line,
						TWordWrapState *in_ww_state, TEditorFormatState *in_state, slim_int in_text_align, TEditorLineBGMarks *in_bgmarks,
						slim_int *out_left, slim_int *out_right, slim_int *out_replaced_margin_right, slim_int *out_height)
{
	TEditorLine_SubTreeStack stack;
	TEditorLine_SubTreeStackItem item[SLIM_EDITOR_STATIC_LINESUBTREE];
	slim_int max_subtree_nest, uh, oh, temp_value;
	slim_int computed_root_subtree_min_v, computed_linebox_height, actual_linebox_min_v;
	slim_pix line_pix;
	slim_bool ok;

	max_subtree_nest = TPageEditor_Determine0InlinePosition(self, in_line, in_ww_state);
	if (max_subtree_nest > SLIM_EDITOR_STATIC_LINESUBTREE) {
		stack.fItems = slim_memory_alloc(sizeof(TEditorLine_SubTreeStackItem) * max_subtree_nest);
		if (stack.fItems == slim_nil)
			return slim_pix_nil;
	} else {
		stack.fItems = item;
	}
	stack.fLineBGMarks = in_bgmarks->fLineBGMarks;
	stack.fUnclosedBGMarks = in_bgmarks->fLineBGMarks + in_bgmarks->fCloseInlineBGMarks;

	TPageEditor_Determine1InlinePosition(self, in_line, in_ww_state, &stack,
		&computed_root_subtree_min_v, &computed_linebox_height,
		&actual_linebox_min_v, out_height /* actual linebox height */);
	in_line->fRect.fHeight = *out_height;

	line_pix = TPageEditor_NewLine(self, in_line);
	if (line_pix != slim_pix_nil) {
		ok = TPageEditor_Determine2InlinePosition(self, line_pix, in_ww_state, in_text_align,
			computed_root_subtree_min_v, computed_linebox_height,
			in_line->fRect.fY + (computed_root_subtree_min_v - actual_linebox_min_v),
			&stack, out_left, out_right, out_replaced_margin_right, &uh, &oh);
		ok = ok && TPageEditor_SetParagraphMaxLineHangHeight(self, in_ww_state->fParagraphPix, uh, oh);
		if (ok) {
			if (uh < 0)
				uh = 0;
			temp_value = in_ww_state->fParaY + in_line->fRect.fY - uh;
			if (in_state->fParaTop > temp_value)
				in_state->fParaTop = temp_value;
			if (oh < 0)
				oh = 0;
			temp_value = in_ww_state->fParaY + in_line->fRect.fY + in_line->fRect.fHeight + oh;
			if (in_state->fParaBottom < temp_value)
				in_state->fParaBottom = temp_value;
		} else {
			TPageEditor_RemoveItem(self, line_pix);
			line_pix = slim_pix_nil;
		}
	}

	if (stack.fItems != item)
		slim_memory_free(stack.fItems);

	return line_pix;
}

#define SLIM_PARA_FLAG_KEEP_FOUNDITEM	0x00000001
#define SLIM_PARA_FLAG_KEEP_FIRSTITEM	0x00000002

struct TParaLineTraverse_ {
	slim_int fFlag;
	slim_pix fCurrentPix;
};
typedef struct TParaLineTraverse_ TParaLineTraverse;

static void
TParaLineTraverse_Initialize(TParaLineTraverse *self, slim_pix in_pix, slim_int in_flag)
{
	self->fFlag = in_flag;
	self->fCurrentPix = in_pix;
}

static slim_pix
TPageEditor_ParaNewBGMark(TPageEditor *self, TEditorItem_Line *in_line,
						  TParaLineTraverse *inout_trav, slim_pix in_inline_pix, slim_int in_left,
						  slim_pix in_open_inline_pix, TEditorLineBGMarks *inout_bgmarks)
{
	slim_pix bg_pix, pix, hint_pix;
	TEditorItem *item;
	TEditorStyle_InlineEx *style_ex;
	slim_bool close;
	slim_int left, right;

	SLIM_INT_UNINITIALIZE(right);

	style_ex = TPageEditor_LockInlineStyleEx(self, in_inline_pix);

	pix = inout_trav->fCurrentPix;
	left = in_left;
	close = slim_false;
	hint_pix = slim_pix_nil;
	while (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINE) {
			if (inout_trav->fFlag & SLIM_PARA_FLAG_KEEP_FIRSTITEM) {
				if (!hint_pix)
					hint_pix = pix; /* first closeinline pix */
			}
			if (item->uCloseInline.fInline == in_inline_pix){
				right = item->uCloseInline.fRect.fX +
					style_ex->fPadding[SLIM_STYLE_RIGHT] + style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
				close = slim_true;
				if (inout_trav->fFlag & SLIM_PARA_FLAG_KEEP_FOUNDITEM)
					hint_pix = pix; /* Ugh!: depend on tree structure */
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		if (close)
			break;
		if (pix == in_line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
	inout_trav->fCurrentPix = hint_pix;

	if (in_open_inline_pix) {
		/* left += style_ex->fMargin[SLIM_STYLE_LEFT]; */
		item = TPageEditor_LocateItem(self, in_open_inline_pix);
		item->uOpenInline.fBGRight = close ? right : in_line->fRect.fWidth;
		TPageEditor_UnlocateItem(self, in_open_inline_pix);
		bg_pix = slim_pix_nil;
	} else if (close) {
		item = TPageEditor_LocateItem(self, pix);
		item->uCloseInline.fBGLeft = left;
		TPageEditor_UnlocateItem(self, pix);
		bg_pix = TPageEditor_NewCloseInlineBGMark(self, pix);
		if (bg_pix == slim_pix_nil)
			goto error_exit;
		inout_bgmarks->fCloseInlineBGMarks++;
	} else {
		bg_pix = TPageEditor_NewLineBGMark(self, in_inline_pix);
		if (bg_pix == slim_pix_nil)
			goto error_exit;
		item = TPageEditor_LocateItem(self, bg_pix);
		item->uLineBGMark.fHeight =
			style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] +
			style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
		if (item->uLineBGMark.fHeight > 0 || TPageEditor_FullStandardsMode(self)) {
			item->uLineBGMark.fHeight += style_ex->fAscent + style_ex->fDescent;
		}
		TPageEditor_UnlocateItem(self, bg_pix);
		inout_bgmarks->fLineBGMarks++;
	}

error_exit:
	TPageEditor_UnlockInlineStyleEx(self, in_inline_pix);
	return bg_pix;
}

static slim_bool
TPageEditor_ParaCollectBGMark(TPageEditor *self, TEditorItem_Line *in_line, slim_pix in_para_pix,
							  TEditorLineBGMarks *out_bgmarks)
{
	slim_pix pix, inline_pix, after_this, para_item_pix, first_pix, parent_pix, bg_pix, next_pix;
	TEditorItem *item;
	TEditorItem_Text *text;
	TParaLineTraverse trav;
	slim_int bgmark_num = 0;

	TEditorLineBGMarks_Init(out_bgmarks);
	pix = in_line->fStartItem;
	inline_pix = para_item_pix = slim_pix_nil;
	for (;;){
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			para_item_pix = pix;
			parent_pix = TEditorItem_ParentItem(item);
			text = TPageEditor_LocateItem(self, parent_pix);
			inline_pix = text->fInline;
			TPageEditor_UnlocateItem(self, parent_pix);
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			para_item_pix = pix;
			inline_pix = item->uLineBreak.fInline;
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			para_item_pix = pix;
			inline_pix = TPageEditor_ParentItem(self, item->uReplaced.fInline);
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			para_item_pix = pix;
			inline_pix = TPageEditor_ParentItem(self, item->uInlineBase.fInline);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			para_item_pix = pix;
			inline_pix = item->uInlineBase.fInline;
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (inline_pix)
			break;
		if (pix == in_line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
	if (inline_pix == slim_pix_nil) {
		return slim_true;
	}

	pix = inline_pix;
	after_this = in_line->fStartItem;
	if (after_this){
		parent_pix = TPageEditor_ParentItem(self, after_this);
		after_this = TPageEditor_PrevItem(self, after_this);
	}else{
		parent_pix = in_para_pix;
	}
	bg_pix = slim_pix_nil;
	TParaLineTraverse_Initialize(&trav, para_item_pix, SLIM_PARA_FLAG_KEEP_FOUNDITEM);
	while (TPageEditor_ParentItem(self, pix)) {
		bg_pix = TPageEditor_ParaNewBGMark(self, in_line, &trav, pix, 0, slim_pix_nil, out_bgmarks);
		if (bg_pix == slim_pix_nil) {
			return slim_false;
		}
		bgmark_num++;
		TPageEditor_ChainChildAfter(self, parent_pix, after_this, bg_pix);
		pix = TPageEditor_ParentItem(self, pix);
	}
	if (bg_pix){
		first_pix = bg_pix;
	}else{
		first_pix = slim_pix_nil;
	}

	pix = in_line->fStartItem;
	TParaLineTraverse_Initialize(&trav, pix, SLIM_PARA_FLAG_KEEP_FIRSTITEM);
	for (;;){
		item = TPageEditor_LockItem(self, pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE) {
			TPageEditor_ParaNewBGMark(self, in_line, &trav, item->uInlineBase.fInline,
					item->uOpenInline.fRect.fX, pix, slim_nil);
		}
		TPageEditor_UnlockItem(self, pix);
		if (pix == in_line->fEndItem)
			break;
		next_pix = TPageEditor_ParagraphNextItem(self, pix);
		if (trav.fCurrentPix == pix)
			trav.fCurrentPix = next_pix;
		pix = next_pix;
	}
	if (first_pix)
		in_line->fStartItem = first_pix;

	return slim_true;
}

static slim_bool
TPageEditor_FormatLine(TPageEditor *self, TEditorItem_Paragraph *in_para, TEditorItem_Line *in_line,
	TWordWrapState *in_ww_state, slim_int in_text_align, TEditorFormatState *in_state,
	slim_int *out_left, slim_int *out_right, slim_int *out_replaced_margin_right, slim_int *out_height)
{
	TEditorLineBGMarks bgmarks;
	slim_pix line_pix;
#ifdef SLIM_CONFIG_USE_BIDI
	slim_bool reordered = slim_false;

	if (!TPageEditor_ReorderLine(self, in_line, in_ww_state, &reordered)) {
		if (TPageEditor_ContentStringCharSet(self) != SLIM_CHARSET_UNKNOWN) {
			return slim_false;
		}
	}
#endif

	if (!TPageEditor_ParaCollectBGMark(self, in_line, in_ww_state->fParagraphPix, &bgmarks))
		return slim_false;

#ifdef SLIM_CONFIG_USE_BIDI
	if (reordered) {
		if (!TPageEditor_CollectBGGaps(self, in_line)) {
			return slim_false;
		}
	}
#endif

	line_pix = TPageEditor_FormatLineX(self, in_line, in_ww_state, in_state,
		in_text_align, &bgmarks, out_left, out_right, out_replaced_margin_right, out_height);
	if (line_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_ChainChildLast(self, in_para->fLineList, line_pix);
	return slim_true;
}

static slim_pix
TPageEditor_NextItem_TextFragment(TPageEditor *self, slim_pix in_start_pix)
{
	slim_pix pix;
	slim_int type_id;

	SLIM_ASSERT(in_start_pix != slim_pix_nil);
	pix = TPageEditor_NextItem(self, in_start_pix);
	while (pix != slim_pix_nil) {
		type_id = TPageEditor_ItemTypeID(self, pix);
		if ((type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
			|| (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
			return pix;
		}
		pix = TPageEditor_NextItem(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
TPageEditor_PrevItem_TextFragment(TPageEditor *self, slim_pix in_start_pix)
{
	slim_pix pix;
	slim_int type_id;

	SLIM_ASSERT(in_start_pix != slim_pix_nil);
	pix = TPageEditor_PrevItem(self, in_start_pix);
	while (pix != slim_pix_nil) {
		type_id = TPageEditor_ItemTypeID(self, pix);
		if ((type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
			|| (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
			return pix;
		}
		pix = TPageEditor_PrevItem(self, pix);
	}
	return slim_pix_nil;
}

slim_pix
TPageEditor_CalcCombinedTextFragOffLen(TPageEditor *self, slim_pix in_head_pix,
									   slim_offlen *out_offlen_o, slim_offlen *out_offlen_e)
{
	slim_pix text_pix, cur_pix, next_pix, prev_pix;
	slim_int cur_type_id, next_type_id, prev_type_id;
	slim_offlen text, text_o, cur, cur_o, next, next_o, prev, prev_o, combine, combine_o;
	slim_bool is_find_initial = slim_false;
	slim_bool is_transformed_text;

	SLIM_ASSERT(in_head_pix != slim_pix_nil);

	text_pix = TPageEditor_ParentItem(self, in_head_pix);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	TPageEditor_Text_OffLen(self, text_pix, &text.off, &text.len);
	TPageEditor_Text_OutlineOffLen(self, text_pix, &text_o.off, &text_o.len);
	is_transformed_text = (TPageEditor_ItemTypeID(self, text_pix) == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT);
	combine.off = combine.len = combine_o.off = combine_o.len = 0;

	cur_pix = in_head_pix;
	cur_type_id = TPageEditor_ItemTypeID(self, cur_pix);
	if ((cur_type_id != SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
		&& (cur_type_id != SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
		cur_pix = TPageEditor_NextItem_TextFragment(self, cur_pix);
		if (cur_pix == slim_pix_nil) {
			SLIM_ASSERT(slim_false);
			return slim_pix_nil;
		}
	}
	/* current item */
	TPageEditor_TextFragment_OffLen(self, cur_pix, &cur.off, &cur.len);
	TPageEditor_TextFragment_OutlineOffLen(self, cur_pix, &cur_o.off, &cur_o.len);

	/* prev item */
	prev_pix = TPageEditor_PrevItem_TextFragment(self, cur_pix);
	if (prev_pix != slim_pix_nil) {
		TPageEditor_TextFragment_OffLen(self, prev_pix, &prev.off, &prev.len);
		TPageEditor_TextFragment_OutlineOffLen(self, prev_pix, &prev_o.off, &prev_o.len);
		/* initial value */
		prev_type_id = TPageEditor_ItemTypeID(self, prev_pix);
		if (cur_type_id != prev_type_id) {
			if (cur_type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
				combine.off = combine_o.off = prev_o.off + prev_o.len;
				combine.len = combine_o.len = cur.len + (cur.off - combine.off);
				is_find_initial = slim_true;
			}
		}
	} else {
		/* first item */
		if (is_transformed_text) {
			combine.off = text.off;
			combine_o.off = text_o.off;
			combine.len = cur.len + (cur.off - text.off);
			combine_o.len = cur_o.len + (cur_o.off - text_o.len);
			is_find_initial = slim_true;
		} else if (cur_type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			combine.off = combine_o.off = text.off;
			combine.len = combine_o.len = cur.len + (cur.off - text.off);
			is_find_initial = slim_true;
		}
	}
	if (!is_find_initial) {
		combine.off = cur.off;
		combine.len = cur.len;
		combine_o.off = cur_o.off;
		combine_o.len = cur_o.len;
	}

	while (cur_pix != slim_pix_nil) {
		next_pix = TPageEditor_NextItem_TextFragment(self, cur_pix);
		if (next_pix == slim_pix_nil) {
			/* last item */
			if (cur_type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
				combine.len = combine_o.len = text.off + text.len - combine.off;
			} else {
				if (is_transformed_text) {
					combine.len = text.off + text.len - combine.off;
					combine_o.len = text_o.off + text_o.len - combine_o.off;
				} else {
					/* do nothing */
				}
			}
			break;
		}
		next_type_id = TPageEditor_ItemTypeID(self, next_pix);
		TPageEditor_TextFragment_OffLen(self, next_pix, &next.off, &next.len);
		TPageEditor_TextFragment_OutlineOffLen(self, next_pix, &next_o.off, &next_o.len);
		if (cur_type_id != next_type_id) {
			/* different type id */
			if (cur_type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
				/* current : TFo, next : TFe */
				combine.len = combine_o.len = next_o.off - combine_o.off;
			} else {
				/* current : TFe, next : TFo */
				/* do nothing */
			}
			break;
		}
		/* same type id */
		combine.len = combine_o.len = next.off + next.len - combine.off;
		if (cur_type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
			combine_o.len = next_o.off + next_o.len - combine_o.off;
		}
		cur_pix = next_pix;
	}

	if (cur_type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		if (out_offlen_o) {
			out_offlen_o->off = combine.off;
			out_offlen_o->len = combine.len;
		}
		if (out_offlen_e) {
			out_offlen_e->off = combine.off; /* for Safety */
			out_offlen_e->len = combine.len; /* for Safety */
		}
	} else {
		if (out_offlen_o) {
			out_offlen_o->off = combine_o.off;
			out_offlen_o->len = combine_o.len;
		}
		if (out_offlen_e) {
			out_offlen_e->off = combine.off;
			out_offlen_e->len = combine.len;
		}
	}
	/* return last text fragment */
	return cur_pix;
}

static void
TPageEditor_CombineTextFragment(TPageEditor *self, slim_pix in_start_pix, slim_pix in_end_pix,
							 slim_offlen *in_offlen_o, slim_offlen *in_offlen_e)
{
	/* Combine all TextFragment from "in_start_pix" to "in_end_pix" into "in_end_pix" */
	slim_int type_id;
	slim_pix cur_pix, next_pix;
	TEditorItem *item;

	SLIM_ASSERT(in_start_pix != slim_nil);
	SLIM_ASSERT(in_end_pix != slim_nil);
	type_id = TPageEditor_ItemTypeID(self, in_end_pix);
	SLIM_ASSERT((type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
				|| (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR));

	cur_pix = in_start_pix;
	while (cur_pix != in_end_pix) {
		next_pix = TPageEditor_NextItem(self, cur_pix);
		if (next_pix == slim_pix_nil)
			break;
		TPageEditor_RemoveItem(self, cur_pix);
		cur_pix = next_pix;
	}
	if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		TPageEditor_TextFragment_SetOffLen(self, cur_pix, in_offlen_o->off, in_offlen_o->len);
	} else {
		TPageEditor_TextFragment_SetOffLen(self, cur_pix, in_offlen_e->off, in_offlen_e->len);
		TPageEditor_TextFragment_SetOutlineOffLen(self, cur_pix, in_offlen_o->off, in_offlen_o->len);
	}
#ifdef SLIM_CONFIG_USE_BIDI
	TPageEditor_ChangeTextFragmentDir(self, cur_pix, slim_false /* ltr */);
#endif
	item = TPageEditor_LocateItem(self, cur_pix);
	item->uTextFragmentBase.fY = SLIM_INT_MIN;	/* Ugh! dirty Y position used by CollectElementRect */
	TPageEditor_UnlocateItem(self, cur_pix);
}

static void
TPageEditor_ClearParagraphLines_Text(TPageEditor *self, slim_pix in_para_pix, slim_pix in_text_pix)
{
	slim_pix cur_pix, next_pix, last_frag_pix;
	slim_offlen offlen_o, offlen_e;

	SLIM_ASSERT(in_text_pix != slim_pix_nil);
	cur_pix = TPageEditor_FirstChild(self, in_text_pix);
	while (cur_pix != slim_pix_nil) {
		last_frag_pix = TPageEditor_CalcCombinedTextFragOffLen(self, cur_pix, &offlen_o, &offlen_e);
		if (last_frag_pix == slim_pix_nil) {
			/* remove remain items */
			while (cur_pix != slim_pix_nil) {
				next_pix = TPageEditor_NextItem(self, cur_pix);
				TPageEditor_RemoveItem(self, cur_pix);
				cur_pix = next_pix;
			}
			break;
		}
		next_pix = TPageEditor_NextItem(self, last_frag_pix);
		TPageEditor_CombineTextFragment(self, cur_pix, last_frag_pix, &offlen_o, &offlen_e);
		cur_pix = next_pix;
	}
}

void
TPageEditor_ClearParagraphLines(TPageEditor *self, slim_pix in_para_pix, TEditorFormatState *in_format_state)
{
	slim_pix pix, pix2, pix3, textnode_pix;
	TEditorItem_Paragraph *para;
	TEditorItem_TextFragment_Editor *text_frag_editor;
	TEditorItem_FloatMark *floatmark;
	TEditorItem_OpenInline *open_inline;
	TEditorItem_CloseInline *close_inline;
	TEditorItem_Replaced *replaced;
	TEditorItem_LineBreak *linebreak;
	TEditorItem_TextNode *textnode;

	para = TPageEditor_LocateItem(self, in_para_pix);
	if (!(para->fParaFlag & SLIM_EDITOR_PARA_FORMATOPENED)) {
		TPageEditor_UnlocateItem(self, in_para_pix);
		return;
	}
	para->fParaFlag &= ~SLIM_EDITOR_PARA_FORMATOPENED;
	para->fParaFlag &= ~SLIM_EDITOR_PARA_HASISOLATEDITEM;
	TPageEditor_UnlocateItem(self, in_para_pix);

	pix = TPageEditor_FirstChild(self, in_para_pix);
	while (pix) {
		switch (TPageEditor_ItemTypeID(self, pix)) {
		case SLIM_EDITOR_TYPEID_TEXT:
			TPageEditor_ClearParagraphLines_Text(self, in_para_pix, pix);
			pix = TPageEditor_NextItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
			{
				TEditorItem_TransformedText *text;
				pix2 = TPageEditor_LastChild(self, pix);
				if (pix2 != slim_pix_nil) {
					pix3 = TPageEditor_FirstChild(self, pix);
					while (pix3 != pix2) {
						TPageEditor_RemoveItem(self, pix3);
						pix3 = TPageEditor_FirstChild(self, pix);
					}
					text_frag_editor = TPageEditor_LocateItem(self, pix2);
					SLIM_ASSERT(text_frag_editor->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);
					textnode_pix = TPageEditor_BoxToElement(self, pix);
					SLIM_ASSERT(textnode_pix != slim_pix_nil);

					text = TPageEditor_LocateItem(self, pix);
					text_frag_editor->fText.off = text->fText.off;
					text_frag_editor->fText.len = text->fText.len;
					TPageEditor_UnlocateItem(self, pix);

					textnode = TPageEditor_LocateItem(self, textnode_pix);
					text_frag_editor->fOutlineText.off = textnode->fText.off;
					text_frag_editor->fOutlineText.len = textnode->fText.len;
					TPageEditor_UnlocateItem(self, textnode_pix);

					text_frag_editor->fY = SLIM_INT_MIN;	/* Ugh! dirty Y position used by CollectElementRect */
					TPageEditor_UnlocateItem(self, pix2);
#ifdef SLIM_CONFIG_USE_BIDI
					TPageEditor_ChangeTextFragmentDir(self, pix2, slim_false /* ltr */);
#endif
				}
				pix = TPageEditor_NextItem(self, pix);
			}
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		case SLIM_EDITOR_TYPEID_LINEBGMARK:
			pix3 = TPageEditor_NextItem(self, pix);
			TPageEditor_RemoveItem(self, pix);
			pix = pix3;
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			floatmark = TPageEditor_LocateItem(self, pix);
			floatmark->fFloatMarkFlag &= ~SLIM_EDITOR_FLOATMARK_ADDED;
			TPageEditor_UnlocateItem(self, pix);
			pix = TPageEditor_NextItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			for (;;) {
				pix2 = TPageEditor_FirstChild(self, pix);
				if (pix2 == slim_pix_nil) {
					break;
				}
				TPageEditor_RemoveItem(self, pix2);
			}
			open_inline = TPageEditor_LocateItem(self, pix);
			open_inline->fBGRight = SLIM_INT_MIN;
			open_inline->fRect.fY = SLIM_INT_MIN;	/* Ugh! dirty Y position used by CollectElementRect */
			TPageEditor_UnlocateItem(self, pix);
			pix = TPageEditor_NextItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			close_inline = TPageEditor_LocateItem(self, pix);
			close_inline->fBGLeft = SLIM_INT_MAX;
			close_inline->fRect.fY = SLIM_INT_MIN;	/* Ugh! dirty Y position used by CollectElementRect */
			TPageEditor_UnlocateItem(self, pix);
			pix = TPageEditor_NextItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			linebreak = TPageEditor_LocateItem(self, pix);
			linebreak->fImplicitlyBroken = 0;
			TPageEditor_UnlocateItem(self, pix);
			pix = TPageEditor_NextItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			replaced = TPageEditor_LocateItem(self, pix);
			replaced->fRect.fY = SLIM_INT_MIN;	/* Ugh! dirty Y position used by CollectElementRect */
			TPageEditor_UnlocateItem(self, pix);
			pix = TPageEditor_NextItem(self, pix);
			break;
		default:
			pix = TPageEditor_NextItem(self, pix);
			break;
		}
	}
	para = TPageEditor_LockItem(self, in_para_pix);
	while ((pix = TPageEditor_LastChild(self, para->fLineList)) != slim_pix_nil)
		TPageEditor_RemoveItem(self, pix);
	TPageEditor_UnlockItem(self, in_para_pix);

#ifdef SLIM_CONFIG_USE_BIDI
	if (self->fFormatCtx.fParaFormatProgress.fBiDiContext != slim_nil) {
		TBiDiContext_Delete(self->fFormatCtx.fParaFormatProgress.fBiDiContext);
		self->fFormatCtx.fParaFormatProgress.fBiDiContext = slim_nil;
	}
#endif
}

static void
TPageEditor_CollapseIgnoredParaItemRect(TPageEditor *self, slim_pix in_start_pix, slim_int in_y)
{
	TEditorItem_TextFragment *text_frag;
	TEditorItem_InlineBase *inline_base;
	slim_pix pix;

	pix = in_start_pix;
	while (pix != slim_pix_nil) {
		switch(TPageEditor_ItemTypeID(self, pix)) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			text_frag = TPageEditor_LocateItem(self, pix);
			text_frag->fY = in_y;
			text_frag->fHeight = 0;
			TPageEditor_UnlocateItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_OPENINLINE:
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			inline_base = TPageEditor_LocateItem(self, pix);
			inline_base->fRect.fY = in_y;
			inline_base->fRect.fHeight = 0;
			TPageEditor_UnlocateItem(self, pix);
			break;
		default:
			break;
		}
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
}

static void
TPageEditor_GetParagraphFormatParam(TPageEditor *self, slim_pix in_para_pix, TEditorItem_Paragraph *in_para,
	slim_pix *out_pix, slim_int *out_y)
{
	slim_pix pix;
	slim_int y;
	TEditorItem_Line *line;

	if (TPageEditor_LastChild(self, in_para->fLineList) == slim_pix_nil){
		pix = TPageEditor_FirstChild(self, in_para_pix);
		y = 0;
	}else{
		line = TPageEditor_LocateItem(self, TPageEditor_LastChild(self, in_para->fLineList));
		y = line->fRect.fY + line->fRect.fHeight;
		TPageEditor_UnlocateItem(self, TPageEditor_LastChild(self, in_para->fLineList));
		pix = self->fFormatCtx.fNextPixInParagraph;
	}
	if (pix != slim_pix_nil) {
		if(TPageEditor_IsItemTypeID_Text(self, pix)) {
			pix = TPageEditor_FirstChild(self, pix);
		}
	}
	*out_pix = pix; *out_y = y;
}

static slim_bool
TPageEditor_SplitTextFragment(TPageEditor *self, TWordWrapState *in_state)
{
	TEditorItem *item;
	slim_pix text_frag_pix, text_pix;
	slim_int offset_o, length_o, offset_e, length_e;
	slim_int text_off, breakable_off_o, breakable_off_e;
	slim_int frag_off_o, frag_len_o, frag_off_e, frag_len_e;

	/* fPrevBreakableTextOff is offset of breakable point from top of Text.fText.off */
	text_pix = TPageEditor_ParentItem(self, in_state->fPrevBreakablePix);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, slim_nil);

	item = TPageEditor_LockItem(self, in_state->fPrevBreakablePix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		frag_off_o = frag_off_e = item->uTextFragment.fText.off;
		frag_len_o = frag_len_e = item->uTextFragment.fText.len;
		/* set value to frag_{off,len}_e for Safety. */
	} else {
		frag_off_e = item->uTextFragment_Editor.fText.off;
		frag_len_e = item->uTextFragment_Editor.fText.len;
		frag_off_o = item->uTextFragment_Editor.fOutlineText.off;
		frag_len_o = item->uTextFragment_Editor.fOutlineText.len;
	}

	/* breakable_off is offset of brekable point from top of Outline ContentString */
	breakable_off_o = offset_o = in_state->fPrevBreakableTextOff + text_off;
	if (in_state->fPrevBreakableAt == SLIM_EDITOR_WRAP_BREAK_TEXT_BOTH)
		offset_o++;

	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		breakable_off_e = breakable_off_o; /* for safety */
	} else {
		breakable_off_e = TPageEditor_CalcTextFragEditorOffset(self, in_state->fPrevBreakablePix, breakable_off_o);
	}

	if (offset_o < frag_off_o + frag_len_o) {
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
			length_o = frag_off_o + frag_len_o - offset_o;
			text_frag_pix = TPageEditor_NewTextFragment(self, offset_o, length_o);
		} else {
			offset_e = breakable_off_e;
			if (offset_o != breakable_off_o)
				offset_e++;
			length_e = frag_off_e + frag_len_e - offset_e;
			length_o = frag_off_o + frag_len_o - offset_o;
			text_frag_pix = TPageEditor_NewTextFragment_Editor(self, offset_e, length_e, offset_o, length_o);
		}
		if (text_frag_pix == slim_pix_nil){
			TPageEditor_UnlockItem(self, in_state->fPrevBreakablePix);
			return slim_false;
		}

		TPageEditor_ChainChildAfter(self, TPageEditor_ParentItem(self, in_state->fPrevBreakablePix),
									in_state->fPrevBreakablePix, text_frag_pix);
		item->uTextFragmentBase.fWidth = in_state->fX - item->uTextFragmentBase.fX;
		/* The code above is the very tricky workaround. When breaking "aaaaa bbbbb<span>ccccc" into lines
		   occurs between the words aaaaa and bbbbb, width of the text fragment aaaaa was not calculated accurately.
		   Note that this case was occured only when an open or close tag resides in a word. */
	}
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		item->uTextFragment.fText.len = breakable_off_o - item->uTextFragment.fText.off;
	} else {
		item->uTextFragment_Editor.fText.len = breakable_off_e - item->uTextFragment_Editor.fText.off;
		item->uTextFragment_Editor.fOutlineText.len = breakable_off_o - item->uTextFragment_Editor.fOutlineText.off;
	}
	TPageEditor_UnlockItem(self, in_state->fPrevBreakablePix);
	return slim_true;
}

static void
TPageEditor_CalcLineStartEnd(TPageEditor *self, TWordWrapState *in_state, TEditorItem_Line *in_line)
{
	in_line->fStartItem = in_state->fStartItem;
	switch (in_state->fPrevBreakableAt){
	case SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE: case SLIM_EDITOR_WRAP_BREAK_TEXT_BOTH:
		in_line->fEndItem = in_state->fPrevBreakablePix;
		break;
	case SLIM_EDITOR_WRAP_BREAK_BEFORE:
		SLIM_ASSERT(in_state->fStartItem != in_state->fPrevBreakablePix);
		in_line->fEndItem = TPageEditor_PrevItem(self, in_state->fPrevBreakablePix);
		break;
	case SLIM_EDITOR_WRAP_BREAK_AFTER:
		in_line->fEndItem = in_state->fPrevBreakablePix;
		break;
	}
	
	if (TPageEditor_IsItemTypeID_Text(self, in_line->fEndItem)) {
		in_line->fEndItem = TPageEditor_LastChild(self, in_line->fEndItem);
	}
}

slim_pix
TPageEditor_ParagraphPrevItem(TPageEditor *self, slim_pix in_pix)
{
	slim_pix pix;

	switch (TPageEditor_ItemTypeID(self, in_pix)){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		pix = TPageEditor_PrevItem(self, in_pix);
		if (pix == slim_pix_nil)
			pix = TPageEditor_PrevItem(self, TPageEditor_ParentItem(self, in_pix));
		break;
	default:
		pix = TPageEditor_PrevItem(self, in_pix);
		break;
	}
	if (pix) {
		if (TPageEditor_IsItemTypeID_Text(self, pix)) {
			pix = TPageEditor_LastChild(self, pix);
		}
	}
	return pix;
}

slim_pix
TPageEditor_ParagraphNextItem(TPageEditor *self, slim_pix in_pix)
{
	slim_pix pix;

	switch (TPageEditor_ItemTypeID(self, in_pix)){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		pix = TPageEditor_NextItem(self, in_pix);
		if (pix == slim_pix_nil)
			pix = TPageEditor_NextItem(self, TPageEditor_ParentItem(self, in_pix));
		break;
	default:
		pix = TPageEditor_NextItem(self, in_pix);
		break;
	}
	if (pix) {
		if (TPageEditor_IsItemTypeID_Text(self, pix)) {
			pix = TPageEditor_FirstChild(self, pix);
		}
	}
	return pix;
}

static void 
TPageEditor_AdjustColumnRenderingWidth(TPageEditor *self, TEditorStyle_BlockEx *in_style_ex, TWordWrapState *inout_state)
{
	slim_int align, max_avail_width, leftedge, rightedge;

	leftedge = inout_state->fLeftEdge;
	rightedge = inout_state->fLeftEdge + inout_state->fWidth;
	
	max_avail_width = TPageLayout_ColumnRenderingAvailWidth(self->fPageLayout);

	if (!inout_state->fAutoWidth && inout_state->fParaWidth > max_avail_width) {
		switch (in_style_ex->fTextAlign) {
		case SLIM_STYLE_ENUM_LEFT:
		case SLIM_STYLE_ENUM_X_LEFT:
			align = SLIM_STYLE_ENUM_LEFT;
			break;
		case SLIM_STYLE_ENUM_RIGHT:
		case SLIM_STYLE_ENUM_X_RIGHT:
			align = SLIM_STYLE_ENUM_RIGHT;
			break;
		case SLIM_STYLE_ENUM_CENTER:
		case SLIM_STYLE_ENUM_X_CENTER:
			align = SLIM_STYLE_ENUM_CENTER;
			break;
		default:
			if (inout_state->fDirection == SLIM_STYLE_ENUM_RIGHT) {
				align = SLIM_STYLE_ENUM_RIGHT;
			} else {
				align = SLIM_STYLE_ENUM_LEFT;
			}
			break;
		}
		switch (align) {
		case SLIM_STYLE_ENUM_RIGHT:
			if (leftedge < inout_state->fParaWidth - max_avail_width) {
				inout_state->fAvailLeftEdge = inout_state->fParaWidth - max_avail_width;
				inout_state->fAvailWidth = rightedge - inout_state->fAvailLeftEdge;
			}
			break;
		case SLIM_STYLE_ENUM_CENTER:
			if (leftedge < (inout_state->fParaWidth - max_avail_width) / 2) {
				inout_state->fAvailLeftEdge = (inout_state->fParaWidth - max_avail_width) / 2;
			}
			if ((inout_state->fParaWidth + max_avail_width) / 2 < rightedge) {
				inout_state->fAvailWidth = (inout_state->fParaWidth + max_avail_width) / 2 - inout_state->fAvailLeftEdge;
			} else {
				inout_state->fAvailWidth = rightedge - inout_state->fAvailLeftEdge;
			}
			break;
		default:
			inout_state->fAvailWidth = SLIM_MIN(max_avail_width, rightedge) - leftedge;
			break;
		}
		if (inout_state->fAvailWidth < 0)
			inout_state->fAvailWidth = 0;
	}
}

slim_bool
TPageEditor_FormatParagraph(TPageEditor *self, slim_pix in_para_pix, TEditorFormatState *in_state)
{
	TPageOutline *outline = TPageEditor_PageOutline(self);
	TEditorFormatCtx *ctx = &self->fFormatCtx;
	slim_pix pix, block_pix, floatbase_pix, line_pix;
	slim_int y, leftedge, rightedge, poll, fb_x, fb_y, leftfloat, rightfloat;
	slim_int dy, left, right, line_h, min_left, max_right, dummy;
	slim_int replaced_margin_right, max_replaced_margin_right;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TWordWrapState state;
	TEditorItem_Line newline;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_InlineEx *inline_style_ex;
	slim_bool exist_more_breakable, retry_more_breakable;
	slim_int t, letter_spacing_save, word_spacing_save, clear_save;
	slim_bool nowrap_save, implicit_break_save, break_longword_save, more_breakable_border_save;
	slim_bool close_para = slim_false;
	slim_bool skip_adjust_width, clmn_width_avail_fully;
	slim_bool need_break;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
	slim_bool check = slim_false, is_yield;
#endif

	if (outline == slim_nil)
		return slim_false;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	is_yield = TPageEditor_IsYielded(self);
#endif
	min_left = max_right = max_replaced_margin_right = 0;
	para = TPageEditor_LockItem(self, in_para_pix);
	in_state->fParaTop = in_state->fParaBottom = para->fRect.fY;
	if (TEditorItem_FirstChild(para) == slim_pix_nil) {
		in_state->fParaLeft = para->fRect.fX;
		in_state->fParaRight = para->fRect.fX;
		para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
		TPageEditor_UnlockItem(self, in_para_pix);
		ctx->fNextPixInParagraph = slim_pix_nil;
		return slim_true;	/* no text: nothing to do */
	}
	if (in_state->fFormatParaTimeout < 0 || ctx->fNextPixInParagraph == slim_pix_nil) {
		TPageEditor_ClearParagraphLines(self, in_para_pix, in_state);
		TPageEditor_GetParagraphFormatParam(self, in_para_pix, para, &pix, &y);
	} else {
		TPageEditor_GetParagraphFormatParam(self, in_para_pix, para, &pix, &y);
		min_left = ctx->fParaFormatProgress.fMinLeft;
		max_right = ctx->fParaFormatProgress.fMaxRight;
		max_replaced_margin_right = ctx->fParaFormatProgress.fMaxMarginRight;
		para->fRect.fWidth = ctx->fParaFormatProgress.fRectWidth;
		in_state->fParaTop = ctx->fParaFormatProgress.fParaTop;
		in_state->fParaBottom = ctx->fParaFormatProgress.fParaBottom;
	}
	if (pix == slim_pix_nil) {
		in_state->fParaLeft = para->fRect.fX;
		in_state->fParaRight = para->fRect.fX;
		para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
		TPageEditor_UnlockItem(self, in_para_pix);
		ctx->fNextPixInParagraph = slim_pix_nil;
		return slim_true;
	}
	t = slimGetTickCount();

	fb_x = para->fRect.fX; fb_y = para->fRect.fY + y;
	TPageEditor_TransCoordToFloatBase(self, TEditorItem_ParentItem(para), &fb_x, &fb_y);

	block_pix = TEditorItem_ParentItem(para);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	floatbase_pix = TPageEditor_AncestorFloatBase(self, block_pix);
	block = TPageEditor_LockItem(self, block_pix);
	style_ex = TPageEditor_LockBlockStyleEx(self, block_pix);

	slim_memset(&state, 0, sizeof(state));
	state.fContent = TPageOutline_LockContentString(outline, 0);
	state.fEditorContent = TPageEditor_LockContentString(self, 0);
	state.fCharSet = TPageOutline_ContentStringCharSet(outline);
	state.fParagraphLeft = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT];
	state.fParagraphRight = style_ex->fBorderWidth[SLIM_STYLE_RIGHT] + style_ex->fPadding[SLIM_STYLE_RIGHT];
	inline_style_ex = TPageEditor_LocateInlineStyleEx(self, block->fAnonInline);
	switch (inline_style_ex->fWhiteSpace) {
	case SLIM_STYLE_ENUM_PRE:
		state.fPreFormat = slim_true;
		state.fNoWrap = slim_true;
		break;
	case SLIM_STYLE_ENUM_NOWRAP:
		state.fPreFormat = slim_false;
		state.fNoWrap = slim_true;
		break;
	default:
		state.fPreFormat = slim_false;
		state.fNoWrap = slim_false;
		break;
	}
	if (TBrowserPane_IsFitIntoPane(self->fPane))
		state.fNoWrap = slim_false;
	if (in_state->fFormatParaTimeout < 0 || ctx->fNextPixInParagraph == slim_pix_nil) {
		state.fLetterSpacing = inline_style_ex->fLetterSpacing;
		state.fStyleWordSpacing = inline_style_ex->fWordSpacing;
	} else {
		state.fLetterSpacing = ctx->fParaFormatProgress.fLetterSpacing;
		state.fStyleWordSpacing = ctx->fParaFormatProgress.fStyleWordSpacing;
		state.fImplicitBreak = (ctx->fParaFormatProgress.fParaFormatProgressFlag & SLIM_PARAFMTCTX_IMPLICIT_BREAK);
		state.fNoWrap = (ctx->fParaFormatProgress.fParaFormatProgressFlag & SLIM_PARAFMTCTX_NOWRAP);
		state.fBreakLongWord = (ctx->fParaFormatProgress.fParaFormatProgressFlag & SLIM_PARAFMTCTX_BREAK_LONG_WORD);
		state.fMoreBreakableBorder = (ctx->fParaFormatProgress.fParaFormatProgressFlag & SLIM_PARAFMTCTX_MORE_BREAKABLE_BORDER);
		state.fClear = ctx->fParaFormatProgress.fClear;
		if (state.fClear != SLIM_STYLE_ENUM_NONE) {
			dy = TPageEditor_AdjustFloat(self, floatbase_pix, fb_y, state.fClear);
			y += dy; fb_y += dy;
		}
	}
	state.fMarkerPadding = TPageEditor_Browser(self)->fPref.fListMarkerPadding;
	if (TBrowserPane_RestrictHSpace(self->fPane)) {
		state.fMarkerPadding = SLIM_MIN(state.fMarkerPadding, self->fClass->fCompactStylePref->fMarkerPadding);
	}
	if (state.fMarkerPadding < 0) {
		state.fMarkerPadding = 0;
	} else if (TBrowserPane_NeedAdjustMag(self->fPane)) {
		state.fMarkerPadding = TBrowserPane_MagToExternal(self->fPane, state.fMarkerPadding);
	}
	if (TPageEditor_FullStandardsMode(self) && (block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED) == SLIM_FLAG_NONE) {
		/*
			WD-CSS21-20050613 10.8.1
			On a block-level, table-cell, table-caption or inline-block element 
			whose content is composed of inline-level elements, 'line-height' 
			specifies the minimal height of line boxes within the element. 
			The minimum height consists of a minimum height above the block's baseline 
			and a minimum depth below it, exactly as if each line box starts 
			with a zero-width inline box with the block's font and line height properties 
			(what TEX calls a "strut"). 
		*/
		state.fLineMinV = inline_style_ex->fV;
		state.fLineMaxV = inline_style_ex->fV + inline_style_ex->fLineHeight;
	} else {
		state.fLineMinV = SLIM_INT_MAX;
		state.fLineMaxV = SLIM_INT_MIN;
	}
	state.fDirection = inline_style_ex->fDirection;
	TPageEditor_UnlocateInlineStyleEx(self, block->fAnonInline);
	state.fFloatBasePix = floatbase_pix;
	state.fParagraphPix = in_para_pix;
	state.fParaX = para->fRect.fX;
	state.fParaY = para->fRect.fY;
	if (para->fRect.fWidth >= 0) {
		state.fParaWidth = para->fRect.fWidth;
		state.fAutoWidth = slim_false;
	} else {
		state.fParaWidth = SLIM_INT_MAX;
		state.fAutoWidth = slim_true;
	}
	line_pix = TPageEditor_FirstChild(self, para->fLineList);
	if (line_pix == slim_pix_nil) {
		if (TPageEditor_ParentOfFirstParagraph(self, in_para_pix) != slim_pix_nil) {
			state.fInitialX = style_ex->fTextIndent;
			if (TBrowserPane_IsFitIntoPane(self->fPane)) {
				/* heuristics */
				if (state.fInitialX > state.fParaWidth / 2)
					state.fInitialX = state.fParaWidth / 2;
			}
			if (TBrowserPane_RestrictTextIndent(self->fPane)) {
				if (state.fInitialX < 0)
					state.fInitialX = 0;
			}
		}
	}
	ctx->fNextPixInParagraph = slim_pix_nil;
	state.fEnableWordWrap = TBrowserPane_EnableWordWrap(self->fPane)
		&& (!TBrowserPane_IsFitIntoPane(self->fPane) || !state.fPreFormat);
	state.fEnableKinsoku  = TBrowserPane_EnableKinsoku(self->fPane);
	exist_more_breakable = 
		TBrowserPane_IsFitIntoPane(self->fPane) && (state.fEnableWordWrap || state.fEnableKinsoku);
	skip_adjust_width = (self->fFormattingContext != self->fContextRoot);
	
	need_break = slim_false;
	for (;;) {
		retry_more_breakable = slim_false;
again:
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_state->fFormatParaTimeout > 0 && !check) {
			check = ((loop & SLIM_TICKYIELD_MASK) == 0);
			loop++;
		}
#endif
		para->fRect.fHeight = y;
		TPageEditor_FloatEdge(self, floatbase_pix, fb_y, &leftfloat, &rightfloat);
		if (leftfloat > fb_x)
			leftedge = leftfloat - fb_x;
		else
			leftedge = 0;
		if (state.fParaWidth == SLIM_INT_MAX && rightfloat != SLIM_INT_MAX || rightfloat < fb_x + state.fParaWidth)
			rightedge = rightfloat - fb_x;
		else
			rightedge = state.fParaWidth;
		state.fLeftEdge = leftedge;
		state.fWidth = rightedge - leftedge;
		if (state.fWidth < 0)
			state.fWidth = 0;
		state.fAvailLeftEdge = state.fLeftEdge;
		state.fAvailWidth = state.fWidth;

		if (!skip_adjust_width && TBrowserPane_ColumnRendering(self->fPane)) {
			TPageEditor_AdjustColumnRenderingWidth(self, style_ex, &state);
		}
		state.fY = y;
		state.fFloatBaseX = fb_x; state.fFloatBaseY = fb_y;
		state.fCurPix = pix;
		nowrap_save = state.fNoWrap;
		letter_spacing_save = state.fLetterSpacing;
		word_spacing_save = state.fStyleWordSpacing;
		implicit_break_save = state.fImplicitBreak;
		break_longword_save = state.fBreakLongWord;
		more_breakable_border_save = state.fMoreBreakableBorder;
		clear_save = state.fClear;
		poll = TPageEditor_CheckWordWrap(self, &state);
		if (state.fNeedRemand) {
			in_state->fNeedRemand = slim_true;
			ctx->fNextPixInParagraph = slim_pix_nil;
			break;
		}
		if (state.fFloatBreak) {
			if (max_right < state.fFloatRight)
				max_right = max_replaced_margin_right = state.fFloatRight;
			goto again;
		}
		leftedge = state.fLeftEdge; rightedge = state.fLeftEdge + state.fWidth;
		y = state.fY; fb_y = state.fFloatBaseY;
		if (poll & SLIM_POLL_DONEBIT) {
			if (in_state->fFormatParaTimeout < 0 || (para->fParaFlag & SLIM_EDITOR_PARA_CLOSED) ||
				((self->fEditorFlag & SLIM_EDITOR_APPENDFINISHED) != 0) || (ctx->fTopTablePix != slim_pix_nil)) {
				if (state.fLastType == SLIM_EDITOR_TYPEID_NONE) {
					close_para = slim_true;
					break;
				}
				if (!state.fCreateLine)	{	/* Ugh!: okay? */
					TPageEditor_CollapseIgnoredParaItemRect(self, state.fStartItem, y);
					close_para = slim_true;
					para->fParaFlag |= SLIM_EDITOR_PARA_HASISOLATEDITEM;
					break;
				}
			} else {
				ctx->fNextPixInParagraph = pix;
				TEditorFormatContext_SaveParaFormatProgress(ctx, min_left, max_right, max_replaced_margin_right,
					para->fRect.fWidth, in_state->fParaTop, in_state->fParaBottom,
					nowrap_save, letter_spacing_save, word_spacing_save, implicit_break_save,
					more_breakable_border_save, break_longword_save, clear_save);
				break;
			}
		}
		if (state.fX > state.fAvailWidth) {
			clmn_width_avail_fully = !skip_adjust_width
				&& TBrowserPane_ColumnRendering(self->fPane)
				&& (TPageLayout_ColumnRenderingAvailWidth(self->fPageLayout) == state.fAvailWidth);
			if (!clmn_width_avail_fully) {
				/* column-rendering is disabled or floats corrodes fAvailWidth */
				/* At first, try to clear floats. */
				/* If the line does not fit to fAvailWidth yet, search extra breakable points. */
				dummy = (state.fParaWidth == SLIM_INT_MAX) ? SLIM_INT_MAX : fb_x + state.fParaWidth;
				dy = TPageEditor_ClearFloat(self, floatbase_pix, fb_y, fb_x, dummy, &dummy, &dummy);
				if (dy > 0) {
					fb_y += dy; y += dy;
					goto again;
				}
			}
			if (!retry_more_breakable && (exist_more_breakable || (state.fMoreBreakableBorder && TBrowserPane_IsFitIntoPane(self->fPane)))) {
				state.fBreakLongWord = slim_true;
				retry_more_breakable = slim_true;
				goto again;
			}
			if (clmn_width_avail_fully && state.fX > state.fWidth) {
				/* column-rendering is enabled and floats corrodes not fAvailWidth but fWidth */ 
				/* At first, search extra breakable points. */
				/* If the line still overlaps some floats, try to clear them. */
				dummy = (state.fParaWidth == SLIM_INT_MAX) ? SLIM_INT_MAX : fb_x + state.fParaWidth;
				dy = TPageEditor_ClearFloat(self, floatbase_pix, fb_y, fb_x, dummy, &dummy, &dummy);
				if (dy > 0) {
					fb_y += dy; y += dy;
					goto again;
				}
			}
		}
		if (TBrowserPane_SlashingFloat(self->fPane) && state.fCreateLineWithoutFloatMark) {
			dy = TPageEditor_AdjustFloat(self, floatbase_pix, fb_y, SLIM_STYLE_ENUM_BOTH);
			if (dy > 0) {
				fb_y += dy; y += dy;
				goto again;
			}
		}
		if ((state.fPrevBreakableType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) 
			|| (state.fPrevBreakableType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
			if (!TPageEditor_SplitTextFragment(self, &state))
				goto error_exit;
		}
		TPageEditor_CalcLineStartEnd(self, &state, &newline);
		TPageEditor_ChopTailSpace(self, &state, &newline);
		TRect_SetXYWH(&newline.fRect, leftedge, y, state.fX, 0);
		if (max_right < leftedge + state.fX)
			max_right = max_replaced_margin_right = leftedge + state.fX;
		if (state.fAutoWidth)
			state.fWidth = state.fX;
		if (!TPageEditor_FormatLine(self, para, &newline, &state, style_ex->fTextAlign, in_state, &left, &right, &replaced_margin_right, &line_h))
			goto error_exit;
		if (min_left > left)
			min_left = left;
		if (max_right < right)
			max_right = right;
		if (max_replaced_margin_right < replaced_margin_right)
			max_replaced_margin_right = replaced_margin_right;
		y += line_h; fb_y += line_h;
		if (state.fClear != SLIM_STYLE_ENUM_NONE) {
			dy = TPageEditor_AdjustFloat(self, floatbase_pix, fb_y, state.fClear);
			y += dy; fb_y += dy;
		}
		if (poll & SLIM_POLL_DONEBIT) {
			close_para = slim_true;
			break;
		}
		if (state.fPrevBreakableAt != SLIM_EDITOR_WRAP_BREAK_BEFORE)
			pix = TPageEditor_ParagraphNextItem(self, state.fPrevBreakablePix);
		else
			pix = state.fPrevBreakablePix;
		state.fInitialX = 0;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_state->fFormatParaTimeout < 0) {
			need_break = slim_false;
		} else if (in_state->fFormatParaTimeout == 0 || is_yield) {
			need_break = slim_true;
		} else {
			if (!check) {
				need_break = slim_false;
			} else {
				check = slim_false;
				is_yield = slimIsYielding();
				if (is_yield) {
					TPageEditor_SetIsYielded(self, slim_true);
					need_break = slim_true;
				} else if (slimGetTickCount() - t >= in_state->fFormatParaTimeout) {
					need_break = slim_true;
				} else {
					SLIM_ASSERT(need_break == slim_false);
				}
			}
		}
#else
		need_break = in_state->fFormatParaTimeout >= 0 && (slimGetTickCount() - t >= in_state->fFormatParaTimeout || slimIsYielding());
#endif
		if (need_break) {
			ctx->fNextPixInParagraph = pix;
			if (pix != slim_pix_nil) {
				TEditorFormatContext_SaveParaFormatProgress(ctx, min_left, max_right, max_replaced_margin_right,
					para->fRect.fWidth, in_state->fParaTop, in_state->fParaBottom,
					state.fNoWrap, state.fLetterSpacing, state.fStyleWordSpacing, state.fImplicitBreak,
					state.fMoreBreakableBorder, state.fBreakLongWord, state.fClear);
			}
			break;
		}
	}
	para->fRect.fHeight = y;
	if (TBrowserPane_SlashingFloat(self->fPane) && close_para) {
		dy = TPageEditor_AdjustFloat(self, floatbase_pix, fb_y, SLIM_STYLE_ENUM_BOTH);
		if (dy > 0)
			para->fRect.fHeight += dy;
	}
	in_state->fParaLeft = para->fRect.fX + min_left;
	in_state->fParaRight = para->fRect.fX + max_right;
	if (para->fRect.fWidth < 0)
		para->fRect.fWidth = max_replaced_margin_right;
	para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
	TPageEditor_UnlockItem(self, in_para_pix);
	TPageEditor_UnlockContentString(self);
	TPageOutline_UnlockContentString(outline);
	TPageEditor_UnlockBlockStyleEx(self, block_pix);
	TPageEditor_UnlockItem(self, block_pix);
	return slim_true;
error_exit:
	para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
	TPageEditor_UnlockItem(self, in_para_pix);
	TPageEditor_UnlockContentString(self);
	TPageOutline_UnlockContentString(outline);
	TPageEditor_UnlockBlockStyleEx(self, block_pix);
	TPageEditor_UnlockItem(self, block_pix);
	return slim_false;
}

static slim_bool
TPageEditor_CheckNextTextFragment(TPageEditor *self, TWordWrapState *in_state)
{
	slim_pix text_pix;
	slim_int off, text_off, text_len;
	slim_offlen frag_o;

	SLIM_ASSERT(in_state->fPrevBreakablePix != slim_pix_nil);
	text_pix = TPageEditor_ParentItem(self, in_state->fPrevBreakablePix);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	TPageEditor_Text_OutlineOffLen(self, text_pix, &text_off, &text_len);
	off = in_state->fPrevBreakableTextOff;
	SLIM_ASSERT(off >= 0);
	if (off < 0)
		off = 0;
	if (in_state->fPrevBreakableAt == SLIM_EDITOR_WRAP_BREAK_TEXT_BOTH)
		off++;
	if (off < text_len) {
		SLIM_ASSERT(in_state->fTextBreakedOff < off);
		in_state->fTextBreakedOff = off;
		TPageEditor_CalcCombinedTextFragOffLen(self, in_state->fPrevBreakablePix, &frag_o, slim_nil);
		if (off == frag_o.off + frag_o.len - text_off) {
			return slim_true;
		}
		return slim_false;
	}
	in_state->fTextBreakedOff = 0;
	return slim_true;
}

slim_bool
TPageEditor_MeasureParagraph(TPageEditor *self, slim_pix in_para_pix, slim_int *out_fit, slim_int *out_min, slim_int *out_max, slim_int *out_actmax)
{
	TPageOutline *outline = TPageEditor_PageOutline(self);
	slim_pix pix, block_pix, floatbase_pix, last_pix;
	slim_int nowrap_x, poll;
	slim_bool prev_nowrap;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TWordWrapState state;
	TEditorStyle_InlineEx *inline_style_ex;
	slim_pix prev_pix = slim_pix_nil;

	if (!outline)
		return slim_false;
	if (out_fit) *out_fit = 0;
	if (out_min) *out_min = 0;
	if (out_max) *out_max = 0;
	if (out_actmax) *out_actmax = 0;

	para = TPageEditor_LockItem(self, in_para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_FORMATOPENED;
	pix = TEditorItem_FirstChild(para);
	if (pix == slim_pix_nil){
		TPageEditor_UnlockItem(self, in_para_pix);
		return slim_true;
	}

	pix = TEditorItem_FirstChild(para);
	if (TPageEditor_IsItemTypeID_Text(self, pix)) {
		pix = TPageEditor_FirstChild(self, pix);
	}

	block_pix = TEditorItem_ParentItem(para);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	floatbase_pix = TPageEditor_AncestorFloatBase(self, block_pix);
	block = TPageEditor_LockItem(self, block_pix);

	slim_memset(&state, 0, sizeof(state));
	state.fMeasuring = slim_true;
	state.fContent = TPageOutline_LockContentString(outline, 0);
	state.fEditorContent = TPageEditor_LockContentString(self, 0);
	state.fCharSet = TPageOutline_ContentStringCharSet(outline);
	inline_style_ex = TPageEditor_LocateInlineStyleEx(self, block->fAnonInline);
	switch (inline_style_ex->fWhiteSpace) {
	case SLIM_STYLE_ENUM_PRE:
		state.fPreFormat = slim_true;
		state.fNoWrap = slim_true;
		break;
	case SLIM_STYLE_ENUM_NOWRAP:
		state.fPreFormat = slim_false;
		state.fNoWrap = slim_true;
		break;
	default:
		state.fPreFormat = slim_false;
		state.fNoWrap = slim_false;
		break;
	}
	state.fLetterSpacing = inline_style_ex->fLetterSpacing;
	state.fStyleWordSpacing = inline_style_ex->fWordSpacing;
	TPageEditor_UnlocateInlineStyleEx(self, block->fAnonInline);
	state.fMarkerPadding = TPageEditor_Browser(self)->fPref.fListMarkerPadding;
	if (TBrowserPane_RestrictHSpace(self->fPane)) {
		state.fMarkerPadding = SLIM_MIN(state.fMarkerPadding, self->fClass->fCompactStylePref->fMarkerPadding);
	}
	if (state.fMarkerPadding < 0) {
		state.fMarkerPadding = 0;
	} else if (TBrowserPane_NeedAdjustMag(self->fPane)) {
		state.fMarkerPadding = TBrowserPane_MagToExternal(self->fPane, state.fMarkerPadding);
	}
	state.fFloatBasePix = floatbase_pix;
	state.fParagraphPix = in_para_pix;
	if (TPageEditor_ParentOfFirstParagraph(self, in_para_pix) != slim_pix_nil){
		slim_pix element_pix;
		TEditorItem_Element *element;
		TElementStyleReader reader;
		block = TPageEditor_LocateItem(self, block_pix);
		element_pix = block->fElement;
		if (!(block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED) && element_pix) {
			element = TPageEditor_LocateItem(self, element_pix);
			TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
			state.fInitialX = PageEditor_ComputeTextIndent0(&reader);
			if (TBrowserPane_RestrictTextIndent(self->fPane)) {
				if (state.fInitialX < 0)
					state.fInitialX = 0;
			}
			TElementStyleReader_Unlocate(&reader);
			TPageEditor_UnlocateItem(self, element_pix);
		} else {
			state.fInitialX = 0;
		}
		TPageEditor_UnlocateItem(self, block_pix);
	}
	state.fEnableWordWrap = TBrowserPane_EnableWordWrap(self->fPane)
		&& (!TBrowserPane_IsFitIntoPane(self->fPane) || !state.fPreFormat);
	state.fEnableKinsoku  = TBrowserPane_EnableKinsoku(self->fPane);

	nowrap_x = 0;
	prev_nowrap = state.fNoWrap;
	for (;;) {
		state.fWidth = state.fAvailWidth = SLIM_INT_MAX;
		state.fCurPix = pix;
		prev_pix = pix;
		poll = TPageEditor_CheckWordWrap(self, &state);
		if (poll & SLIM_POLL_DONEBIT){
			if (state.fLastType == SLIM_EDITOR_TYPEID_NONE)
				break;
			if (state.fPrevLetter == SLIM_I18N_WRAP_NONE)	/* Ugh!: okey? */
				break;
		}
		if (state.fTailSpacePix != slim_pix_nil)
			state.fX -= state.fTailSpaceWidth;
		if (state.fX > 0) {
			state.fActMaxWidth += state.fX;
			if (state.fMaxWidth < state.fX)
				state.fMaxWidth = state.fX;
		}
		if (prev_nowrap && !state.fNoWrap && state.fMinWidth < state.fMaxWidth - nowrap_x)
			state.fMinWidth = state.fMaxWidth - nowrap_x;
		if (state.fNoWrap && !prev_nowrap)
			nowrap_x = state.fMaxWidth;
		if (poll & SLIM_POLL_DONEBIT)
			break;
		if ((state.fPrevBreakableType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
			|| (state.fPrevBreakableType == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
			if (!TPageEditor_CheckNextTextFragment(self, &state)) {
				pix = state.fPrevBreakablePix;
			} else {
				last_pix = TPageEditor_CalcCombinedTextFragOffLen(self, state.fPrevBreakablePix, slim_nil, slim_nil);
				pix = TPageEditor_ParagraphNextItem(self, last_pix);
			}
		} else if (state.fPrevBreakableAt != SLIM_EDITOR_WRAP_BREAK_BEFORE)
			pix = TPageEditor_ParagraphNextItem(self, state.fPrevBreakablePix);
		else
			pix = state.fPrevBreakablePix;
		state.fInitialX = 0;
		prev_nowrap = state.fNoWrap;
		if (prev_pix == pix) {
			/* exit from the infinite looping */
			break;
		}
	}
	TPageEditor_UnlockItem(self, in_para_pix);
	TPageEditor_UnlockContentString(self);
	TPageOutline_UnlockContentString(outline);
	TPageEditor_UnlockItem(self, block_pix);

	if (state.fNoWrap && state.fMinWidth < state.fMaxWidth - nowrap_x)
		state.fMinWidth = state.fMaxWidth - nowrap_x;
	if (state.fMinWidth < state.fFloatMinWidth)
		state.fMinWidth = state.fFloatMinWidth;
	state.fMaxWidth += state.fFloatMaxWidth;
	state.fActMaxWidth += state.fFloatMaxWidth;
	if (state.fFitWidth > state.fMinWidth)
		state.fFitWidth = state.fMinWidth;
/* SLIM_DP(("min=%d max=%d", state.fMinWidth, state.fMaxWidth)); */
	if (out_fit) *out_fit = state.fFitWidth;
	if (out_min) *out_min = state.fMinWidth;
	if (out_max) *out_max = state.fMaxWidth;
	if (out_actmax) *out_actmax = state.fActMaxWidth;

	return slim_true;
}

void
TPageEditor_CalcInlineVPosition(TPageEditor *self, slim_pix in_pix, slim_pix in_parent_pix,
								TEditorStyle_InlineEx *inout_style_ex)
{
	slim_int ascent, descent, p_ascent, p_descent;
	slim_int leading_top, leading_bottom, p_leading_top;
	TEditorStyle_InlineEx *parent_style_ex;

	parent_style_ex = TPageEditor_LocateInlineStyleEx(self, in_parent_pix);
	
	ascent = inout_style_ex->fAscent; descent = inout_style_ex->fDescent;
	leading_top = (inout_style_ex->fLineHeight - (ascent + descent)) / 2;
	leading_bottom = inout_style_ex->fLineHeight - (ascent + descent) - leading_top;

	p_ascent = parent_style_ex->fAscent; p_descent = parent_style_ex->fDescent;
	p_leading_top = (parent_style_ex->fLineHeight - (p_ascent + p_descent)) / 2;

	inout_style_ex->fV = parent_style_ex->fV;
	switch (inout_style_ex->fVerticalAlignEnum){
	case SLIM_STYLE_ENUM_BASELINE:
		inout_style_ex->fV += p_leading_top + p_ascent - (leading_top + ascent);
		break;
	case SLIM_STYLE_ENUM_MIDDLE:
		inout_style_ex->fV += p_ascent + p_leading_top - (p_ascent + p_descent) / 4 -
			(leading_top + ascent + descent + leading_bottom) / 2;	/* Ugh!: use x-height */
		break;
	case SLIM_STYLE_ENUM_SUB:
		inout_style_ex->fV += p_leading_top + (p_ascent + p_descent) * 3 / 5 - leading_top;
		break;
	case SLIM_STYLE_ENUM_SUPER:
		inout_style_ex->fV += p_leading_top + (p_ascent + p_descent) * 3 / 5 - (leading_top + ascent + descent);
		break;
	case SLIM_STYLE_ENUM_TEXT_TOP:
		inout_style_ex->fV += p_leading_top;
		break;
	case SLIM_STYLE_ENUM_TEXT_BOTTOM:
		inout_style_ex->fV += (p_leading_top + p_ascent + p_descent) - (leading_top + ascent + descent + leading_bottom);
		break;
	case SLIM_STYLE_ENUM_TOP:
	case SLIM_STYLE_ENUM_BOTTOM:
		break;
	case SLIM_STYLE_ENUM_ANON:
		inout_style_ex->fV += p_leading_top + p_ascent - (leading_top + ascent) - inout_style_ex->fVerticalAlignPx;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	
	TPageEditor_UnlocateInlineStyleEx(self, in_parent_pix);
}
