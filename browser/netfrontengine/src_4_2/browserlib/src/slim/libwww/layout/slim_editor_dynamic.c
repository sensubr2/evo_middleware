/*
	slim_editor_dynamic.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

slim_bool
TPageEditor_RequestRePagemake(TPageEditor *self, slim_pix in_outline_pix, slim_pix in_element_pix)
{
	TPageMaker *pmaker = TBrowserPane_PageMaker(self->fPane);
	slim_int err;

	err = TPageMaker_RequestRePagemake(pmaker, in_outline_pix, SLIM_FLAG_NONE);
	return (err == SLIM_E_OK);
}

static slim_pix
TPageEditor_ReplacedBlockOfElement(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix, block_pix;
	TEditorItem_Inline *inline_item;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	inline_item = TPageEditor_LockItem(self, box_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	block_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, inline_item->fParagraphItem));
	TPageEditor_UnlockItem(self, box_pix);
	return block_pix;
}

static slim_bool
TPageEditor_ComputeCurrentInputStyle(TPageEditor *self, slim_pix in_element_pix)
{
	TPageDepot *depot;
	TEditorStyle_InlineEx *style_ex;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Input *input;
	TPageInput_Replaced *page_input;
	TPageFont *page_font;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TPageInputValue value;
	TAWSControl control = slim_nil;
	TAWSControlInfo aws_info;
	TAWSFont aws_font, prev_aws_font;
	TColor color, bgcolor, prev_color, prev_bgcolor;
	slim_pix inline_pix, page_input_pix, page_font_pix;
	slim_bool need_reformat = slim_false;

	SLIM_UNINITIALIZE(prev_aws_font = slim_nil);
	SLIM_UNINITIALIZE(prev_color = SLIM_COLOR_BLACK);
	SLIM_UNINITIALIZE(prev_bgcolor = SLIM_COLOR_BLACK);

	depot = TPageEditor_PageDepot(self);
	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	input = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
	page_input_pix = input->fPageInput;
	TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
	TPageEditor_UnlocateItem(self, inline_pix);
	if (page_input_pix) {
		page_input = TPageDepot_LocateItem(depot, page_input_pix);
		control = page_input->fAWSControl;
		if (control) {
			style_ex = TPageEditor_LocateInlineStyleEx(self, inline_pix);
			prev_aws_font = style_ex->fAWSFont;
			TPageEditor_UnlocateInlineStyleEx(self, inline_pix);
			prev_color = page_input->fColor;
			prev_bgcolor = page_input->fBackgroundColor;
		}
		TPageDepot_UnlocateItem(depot, page_input_pix);
	}

	if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
		return slim_false;
	if (control == slim_nil)
		return slim_true;

	style_class = TPageEditor_ElementStyleClass(self);
	element = TPageEditor_LocateItem(self, in_element_pix);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
	page_font_pix = TElementStyleReader_PageFont(&reader);
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	aws_font = page_font->fAWSFont;
	TPageDepot_UnlocateItem(depot, page_font_pix);
	color = TElementStyleReader_Color(&reader);
	bgcolor = TElementStyleReader_BackgroundColor(&reader);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);

	page_input = TPageDepot_LockItem(depot, page_input_pix);
	if (prev_color != color || prev_bgcolor != bgcolor) {
		value.fValueType = SLIM_PAGEINPUT_STYLE_COLOR;
		value.u.fColor.fColor = color;
		value.u.fColor.fBackgroundColor = bgcolor;
		if (TBrowserPane_AWSSetControlValue(self->fPane, control, &value)) {
			page_input->fColor = color;
			page_input->fBackgroundColor = bgcolor;
		}
	}
	if (prev_aws_font != aws_font) {
		value.fValueType = SLIM_PAGEINPUT_STYLE_AWSFONT;
		value.u.fAWSFont = aws_font;
		if (TBrowserPane_AWSSetControlValue(self->fPane, control, &value)) {
			need_reformat = slim_true;
		}
	}
	if (need_reformat) {
		TPageDepot_InitAWSControlInfo(depot, page_input_pix, slim_nil, &aws_info);
		aws_info.fColor = page_input->fColor;
		aws_info.fBackgroundColor = page_input->fBackgroundColor;
		aws_info.fAWSFont = aws_font;
		TPageDepot_CalcInputNaturalSize(depot, page_input_pix, &aws_info);
	}
	TPageDepot_UnlockItem(depot, page_input_pix);

	return slim_true;
}

static slim_bool
TPageEditor_ComputeCurrentInputStyleX(TPageEditor *self, slim_pix in_element_pix)
{
	if (self->fClass->fComputeCurrentInputStyleProc)
		return (*self->fClass->fComputeCurrentInputStyleProc)(self, in_element_pix);
	else
		return TPageEditor_ComputeCurrentInputStyle(self, in_element_pix);
}

slim_bool
TPageEditor_ComputeElementStyle(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *elem;
	TEditorItem *item;
	slim_int bind_type;
	slim_bool ok;
	slim_pix box_pix, marker_inline_pix;

	elem = TPageEditor_LocateItem(self, in_element_pix);
	bind_type = elem->fBindType;
	box_pix = elem->fBox;
	TPageEditor_UnlocateItem(self,in_element_pix);
	switch (bind_type){
	case SLIM_EDITOR_BIND_ROOT:
		if (!TPageEditor_ComputeRootCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0RootBlockStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		TPageEditor_DetermineRootBlockStyle(self, box_pix);
		if (!TPageEditor_Compute2RootBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_INLINE:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0InlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2InlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCK:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0BlockStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		if (ok && (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER)) {
			marker_inline_pix = TPageEditor_FirstChild(self, item->uBlock.fAnonInline);
			if (marker_inline_pix != slim_pix_nil)
				ok = TPageEditor_ComputeMarkerInlineStyle(self, in_element_pix, marker_inline_pix);
		}
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute2BlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_FLOATBLOCK:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0FloatBlockStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		if (ok && (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER)) {
			marker_inline_pix = TPageEditor_FirstChild(self, item->uBlock.fAnonInline);
			if (marker_inline_pix != slim_pix_nil)
				ok = TPageEditor_ComputeMarkerInlineStyle(self, in_element_pix, marker_inline_pix);
		}
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute2FloatBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0AbsoluteBlockStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		if (ok && (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER)) {
			marker_inline_pix = TPageEditor_FirstChild(self, item->uBlock.fAnonInline);
			if (marker_inline_pix != slim_pix_nil)
				ok = TPageEditor_ComputeMarkerInlineStyle(self, in_element_pix, marker_inline_pix);
		}
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute2AbsoluteBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0ImageInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2ImageInlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		box_pix = TPageEditor_ReplacedBlockOfElement(self, in_element_pix);
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		SLIM_ASSERT((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0ImageInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type != SLIM_EDITOR_BIND_ABSOLUTEIMAGE && bind_type != SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT) {
			if (!TPageEditor_Compute2ReplacedBlockStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute2ImageInlineStyle(self, in_element_pix))
			return slim_false;
		if ((bind_type == SLIM_EDITOR_BIND_ABSOLUTEIMAGE || bind_type == SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT)
			&& !TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_element_pix))
			return slim_false;
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_BIND_CANVAS:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0CanvasInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2CanvasInlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		box_pix = TPageEditor_ReplacedBlockOfElement(self, in_element_pix);
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		SLIM_ASSERT((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0CanvasInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type != SLIM_EDITOR_BIND_ABSOLUTECANVAS) {
			if (!TPageEditor_Compute2ReplacedBlockStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute2CanvasInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_ABSOLUTECANVAS && !TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_element_pix))
			return slim_false;
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_BIND_INPUT:
		if (!TPageEditor_ComputeCurrentInputStyleX(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0InputInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2InputInlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
		if (!TPageEditor_ComputeCurrentInputStyleX(self, in_element_pix))
			return slim_false;
		box_pix = TPageEditor_ReplacedBlockOfElement(self, in_element_pix);
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		SLIM_ASSERT((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0InputInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type != SLIM_EDITOR_BIND_ABSOLUTEINPUT) {
			if (!TPageEditor_Compute2ReplacedBlockStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute2InputInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_ABSOLUTEINPUT &&
			!TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_IFRAME:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0IFrameInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2IFrameInlineStyle(self, in_element_pix, slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		box_pix = TPageEditor_ReplacedBlockOfElement(self, in_element_pix);
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		SLIM_ASSERT((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0IFrameInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type != SLIM_EDITOR_BIND_ABSOLUTEIFRAME) {
			if (!TPageEditor_Compute2ReplacedBlockStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute2IFrameInlineStyle(self, in_element_pix, slim_nil))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_ABSOLUTEIFRAME &&
			!TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_EMBED:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0EmbedInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2EmbedInlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		box_pix = TPageEditor_ReplacedBlockOfElement(self, in_element_pix);
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		SLIM_ASSERT((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0EmbedInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type != SLIM_EDITOR_BIND_ABSOLUTEEMBED) {
			if (!TPageEditor_Compute2ReplacedBlockStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute2EmbedInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_ABSOLUTEEMBED &&
			!TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_PROG:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0ProgressInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2ProgressInlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_BLOCKPROG:
	case SLIM_EDITOR_BIND_FLOATPROG:
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		box_pix = TPageEditor_ReplacedBlockOfElement(self, in_element_pix);
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		SLIM_ASSERT((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0ProgressInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type != SLIM_EDITOR_BIND_ABSOLUTEPROG) {
			if (!TPageEditor_Compute2ReplacedBlockStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute2ProgressInlineStyle(self, in_element_pix))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_ABSOLUTEPROG &&
			!TPageEditor_Compute2AbsoluteAnonBlockStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		if (!TPageEditor_ComputeCurrentStyleTable(self, in_element_pix))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_INLINETABLE) {
			if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
				return slim_false;
		}
		if (bind_type != SLIM_EDITOR_BIND_TABLE
			&& !TPageEditor_Compute0TableFloatBlockStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		TPageEditor_UnlockItem(self, box_pix);
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute0TableStyle(self, in_element_pix))
			return slim_false;
		switch (bind_type) {
		case SLIM_EDITOR_BIND_TABLE:
			if (!TPageEditor_Compute2TableStyle(self, in_element_pix))
				return slim_false;
			break;
		case SLIM_EDITOR_BIND_INLINETABLE:
			if (!TPageEditor_Compute2InlineBlockInlineStyle(self, in_element_pix))
				return slim_false;
			if (!TPageEditor_Compute2TableFloatBlockStyle(self, in_element_pix))
				return slim_false;
			break;
		case SLIM_EDITOR_BIND_FLOATTABLE:
			if (!TPageEditor_Compute2TableFloatBlockStyle(self, in_element_pix))
				return slim_false;
			break;
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			if (!TPageEditor_Compute2TableAbsoluteBlockStyle(self, in_element_pix))
				return slim_false;
			break;
		}
		break;
	case SLIM_EDITOR_BIND_TCAPTION:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0TCaptionStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		TPageEditor_UnlockItem(self, box_pix);
		if (!TPageEditor_Compute2TCaptionStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_TBODY:
	case SLIM_EDITOR_BIND_TROW:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_TCELL:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0TCellStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		TPageEditor_UnlockItem(self, box_pix);
		/* Ugh!: rules */
		if (!TPageEditor_Compute2TCellStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_INLINEBLOCK:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		TPageEditor_UnlockItem(self, box_pix);
		if (!TPageEditor_Compute0FloatBlockStyle(self, in_element_pix))	/* Ugh!: */
			return slim_false;
		if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute2FloatBlockStyle(self, in_element_pix))	/* Ugh!: */
			return slim_false;
		if (!TPageEditor_Compute2InlineBlockInlineStyle(self, in_element_pix))
			return slim_false;
		break;
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (bind_type == SLIM_EDITOR_BIND_INLINEMARQUEE || bind_type == SLIM_EDITOR_BIND_INLINESCROLL) {
			if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
				return slim_false;
		}
		if (!TPageEditor_Compute0ScrollStyle(self, in_element_pix))
			return slim_false;
		item = TPageEditor_LockItem(self, box_pix);
		ok = TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, item->uBlock.fAnonInline);
		if (ok && (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER)) {
			marker_inline_pix = TPageEditor_FirstChild(self, item->uBlock.fAnonInline);
			if (marker_inline_pix != slim_pix_nil)
				ok = TPageEditor_ComputeMarkerInlineStyle(self, in_element_pix, marker_inline_pix);
		}
		TPageEditor_UnlockItem(self, box_pix);
		switch (bind_type) {
		case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
		case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
			ok = ok && TPageEditor_Compute2AbsoluteScrollStyle(self, in_element_pix);
			break;
		case SLIM_EDITOR_BIND_INLINEMARQUEE:
		case SLIM_EDITOR_BIND_INLINESCROLL:
			ok = ok && TPageEditor_Compute2InlineBlockInlineStyle(self, in_element_pix);
			ok = ok && TPageEditor_Compute2ScrollStyle(self, in_element_pix);
			break;
		default:
			ok = ok && TPageEditor_Compute2ScrollStyle(self, in_element_pix);
			break;
		}
		if (!ok)
			return slim_false;
		if (!TPageEditor_Compute2ScrollCellBlockStyle(self, in_element_pix))
			return slim_false;
		switch (bind_type) {
		case SLIM_EDITOR_BIND_MARQUEE:
		case SLIM_EDITOR_BIND_FLOATMARQUEE:
		case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
		case SLIM_EDITOR_BIND_INLINEMARQUEE:
			box_pix = TPageEditor_ParentItem(self, box_pix);
			box_pix = TPageEditor_ParentItem(self, box_pix);
			item = TPageEditor_LockItem(self, box_pix);
			TPageDepot_StartMarquee(TPageEditor_PageDepot(self), item->uMarquee.fPageMarquee, SLIM_PAGEMARQUEE_REASON_FORMAT);
			TPageEditor_UnlockItem(self, box_pix);
			break;
		default:
			break;
		}
		break;
	case SLIM_EDITOR_BIND_LINEBREAK:
		if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
			return slim_false;
		if (!TPageEditor_Compute0LineBreakStyle(self, in_element_pix))
			return slim_false;
		break;
	}
	return slim_true;
}

static slim_int
TPageEditor_SetInlineTextDecoration(TPageEditor *self, slim_pix in_element_pix, slim_int in_decor, slim_bool in_set)
{
	slim_word decor;
	TEditorItem *item, *box, *box2;

	decor = SLIM_FLAG_NONE;

	item = TPageEditor_LocateItem(self, in_element_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT && item->uElement.fBox != slim_nil) {
		box = TPageEditor_LocateItem(self, item->uElement.fBox);
		if (box->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE) {
			if (in_set)
				box->uInline.fDisplayStyle.fTextDecor |= in_decor;
			else
				box->uInline.fDisplayStyle.fTextDecor &= ~in_decor;
			decor = box->uInline.fDisplayStyle.fTextDecor;
		} else if(box->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
			box2 = TPageEditor_LocateItem(self, box->uBlock.fAnonInline);
			if (in_set)
				box2->uInline.fDisplayStyle.fTextDecor |= in_decor;
			else
				box2->uInline.fDisplayStyle.fTextDecor &= ~in_decor;
			decor = box2->uInline.fDisplayStyle.fTextDecor;
			TPageEditor_UnlocateItem(self, box->uBlock.fAnonInline);
		}
		TPageEditor_UnlocateItem(self, item->uElement.fBox);
	}
	TPageEditor_UnlocateItem(self, in_element_pix);

	return decor;
}

#define TPageEditor_InlineTextDecoration(self, element_pix) \
	TPageEditor_SetInlineTextDecoration((self), (element_pix), SLIM_FLAG_NONE, slim_true)

static slim_int
TPageEditor_InlineTextTransform(TPageEditor *self, slim_pix in_element_pix)
{
	slim_int transform;
	TEditorItem *item, *box;
	TEditorStyle_InlineEx *style_ex;

	transform = SLIM_STYLE_ENUM_NONE;

	item = TPageEditor_LocateItem(self, in_element_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT && item->uElement.fBox != slim_nil) {
		box = TPageEditor_LocateItem(self, item->uElement.fBox);
		if (box->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE) {
			style_ex = TPageEditor_LocateInlineStyleEx(self, item->uElement.fBox);
			transform = style_ex->fTextTransform;
			TPageEditor_UnlocateInlineStyleEx(self, item->uElement.fBox);
		} else if(box->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
			style_ex = TPageEditor_LocateInlineStyleEx(self, box->uBlock.fAnonInline);
			transform = style_ex->fTextTransform;
			TPageEditor_UnlocateInlineStyleEx(self, box->uBlock.fAnonInline);
		}
		TPageEditor_UnlocateItem(self, item->uElement.fBox);
	}
	TPageEditor_UnlocateItem(self, in_element_pix);

	return transform;
}

static void
TPageEditor_PreserveBLINKSTOP(TPageEditor *self, slim_pix in_element_pix, slim_int in_prev_decor)
{
	slim_int cur_decor;

	if ((in_prev_decor & SLIM_STYLE_TEXTDECOR_BLINK) == 0 ||
		(in_prev_decor & SLIM_STYLE_TEXTDECOR_BLINKSTOP) == 0) {
		return;
	}

	cur_decor = TPageEditor_InlineTextDecoration(self, in_element_pix);
	if ((cur_decor & SLIM_STYLE_TEXTDECOR_BLINK) == 0 ||
		(cur_decor & SLIM_STYLE_TEXTDECOR_BLINKSTOP) != 0) {
		return;
	}

	TPageEditor_SetInlineTextDecoration(self, in_element_pix, SLIM_STYLE_TEXTDECOR_BLINKSTOP, slim_true);
}

slim_bool
TPageEditor_ComputeElementStyleX(TPageEditor *self, slim_pix in_element_pix, slim_int *out_flag)
{
	TPageEditorTraverse trav;
	slim_pix pix;
	slim_int dir, prev_decor, decor, flag;
	TEditorItem_Element *elem;
	slim_int prev_transform, transform;

	flag = SLIM_FLAG_NONE;
	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		elem = TPageEditor_LockItem(self, pix);
		if (dir == SLIM_DOWN && elem->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT){
			prev_decor = TPageEditor_InlineTextDecoration(self, pix);
			prev_transform = TPageEditor_InlineTextTransform(self, pix);
			if (!TPageEditor_ComputeElementStyle(self, pix))
				goto error_exit;
			TPageEditor_PreserveBLINKSTOP(self, pix, prev_decor);
			decor = TPageEditor_InlineTextDecoration(self, pix);
			transform = TPageEditor_InlineTextTransform(self, pix);
			/* text-decoration */
			if (!(prev_decor & SLIM_STYLE_TEXTDECOR_BLINK) && (decor & SLIM_STYLE_TEXTDECOR_BLINK)){
				if (TPageDepot_PreparePageBlinker(TPageEditor_PageDepot(self), in_element_pix) == slim_pix_nil)
					goto error_exit;
				flag |= SLIM_EDITOR_COMPSTYLE_MAKE_BLINK;
			} else if ((prev_decor & SLIM_STYLE_TEXTDECOR_BLINK) && !(decor & SLIM_STYLE_TEXTDECOR_BLINK)){
				TPageDepot_InvalPageBlinker(TPageEditor_PageDepot(self), in_element_pix);
			}
			/* text-transform */
			if (prev_transform != transform) {
				TPageEditor_TextTransformSideEffect(self, pix);
			}
		}
		TPageEditor_UnlockItem(self, pix);
	}
	*out_flag = flag;
	return slim_true;
error_exit:
	TPageEditor_UnlockItem(self, pix);
	return slim_false;
}

void
TPageEditor_TextTransformSideEffect(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix text_node_pix, text_pix, inline_pix, new_text_pix;
	TEditorItem_TextNode *text_node;
	TEditorItem_Text *text;
	TEditorItem_TransformedText *transformed_text;
	TEditorItem_TextFragment_Editor *text_frag;
	TEditorItem_Context *context;
	slim_int offset, length, style, type_id;
	slim_pix para_pix, pix, text_frag_pix, ancestor_context_pix, *next_pix_in_paragraph;
	slim_bool is_transformed_text = slim_false, is_contstr_editor = slim_false;
	slim_bool is_nbsp_text, is_shy_text;
	slim_int old_offset, old_length;

	pix = TPageEditor_FirstChild(self, in_element_pix);
	while (pix != slim_pix_nil) {
		if (TPageEditor_ItemTypeID(self, pix) != SLIM_EDITOR_TYPEID_TEXTNODE) {
			pix = TPageEditor_NextItem(self, pix);
			continue;
		}
		text_node_pix = pix;
		text_node = TPageEditor_LocateItem(self, text_node_pix);
		offset = text_node->fText.off;
		length = text_node->fText.len;
		TPageEditor_UnlocateItem(self, text_node_pix);

		text_pix = TPageEditor_ElementBoxPix(self, text_node_pix);
		SLIM_ASSERT(text_pix != slim_pix_nil);
		text = TPageEditor_LocateItem(self, text_pix);
		inline_pix = text->fInline;
		is_transformed_text = (text->fType->fID == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT);
		is_nbsp_text = (text->fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_NBSP);
		is_shy_text = (text->fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_SHY);
		TPageEditor_UnlocateItem(self, text_pix);
		SLIM_ASSERT(inline_pix != slim_pix_nil);
		if (is_nbsp_text || is_shy_text) {
			pix = TPageEditor_NextItem(self, pix);
			continue;
		}

		style = TPageEditor_TextTransformStyle(self, inline_pix);
		new_text_pix = TPageEditor_MakeTransformedText(self, inline_pix, offset, length,
													   style, text_node_pix);
		if (new_text_pix != slim_pix_nil) {
			para_pix = TPageEditor_ParentItem(self, text_pix);
			if (is_transformed_text) {
				transformed_text = TPageEditor_LocateItem(self, text_pix);
				old_offset = transformed_text->fText.off;
				old_length = transformed_text->fText.len;
				TPageEditor_UnlocateItem(self, text_pix);
				TPageEditor_FreeContentString(self, old_offset, old_length);
			}

			TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
			text_frag_pix = TPageEditor_FirstChild(self, text_pix);
			ancestor_context_pix = TPageEditor_FindAncestor(self, text_pix,  SLIM_EDITOR_TYPEID_CONTEXT);
			context = TPageEditor_LockItem(self, ancestor_context_pix);
			next_pix_in_paragraph = &(context->fFormatCtx.fNextPixInParagraph);
			while (text_frag_pix != slim_pix_nil) {
				type_id = TPageEditor_ItemTypeID(self, text_frag_pix);
				is_contstr_editor = (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);
				if (!is_transformed_text && is_contstr_editor) {
					text_frag = TPageEditor_LocateItem(self, text_frag_pix);
					TPageEditor_FreeContentString(self, text_frag->fText.off, text_frag->fText.len);
					TPageEditor_UnlocateItem(self, text_frag_pix);
				}
				TPageEditor_RemoveItem(self, text_frag_pix);
				if (*next_pix_in_paragraph == text_frag_pix) { /* old text_pix has been deleted, update fNextPixInParagraph */
					*next_pix_in_paragraph = TPageEditor_FirstChild(self, new_text_pix);
				}
				text_frag_pix = TPageEditor_FirstChild(self, text_pix);
			}
			TPageEditor_UnlockItem(self, ancestor_context_pix);

			TPageEditor_ChainChildBefore(self, para_pix, text_pix, new_text_pix);
			TPageEditor_UnchainItem(self, text_pix);
			TPageEditor_RemoveItem(self, text_pix);

			TPageEditor_LocateItem(self, text_node_pix);
			text_node->fBox = new_text_pix;
			TPageEditor_UnlocateItem(self, text_node_pix);
			if (TPageEditor_ItemTypeID(self, new_text_pix) == SLIM_EDITOR_TYPEID_TEXT) {
				text = TPageEditor_LocateItem(self, new_text_pix);
				text->fTextNode = text_node_pix;
				TPageEditor_UnlocateItem(self, new_text_pix);
			}
		}
		pix = TPageEditor_NextItem(self, pix);
	}
}

slim_bool
TPageEditor_ReplaceStyle(TPageEditor *self, slim_pix in_outline_pix, slim_pix in_element_pix,
						 TElementStyle *in_style, slim_bool in_update_now)
{
	TEditorItem_Element *elem;
	slim_int effect, effect_flag, flag;
	slim_bool ok, additional_inval = slim_false, size_changed, need_reformat = slim_false;
	TEditorFormatState format_state;
	TElementStyleClass *style_class;
	TRect r, rr;
	TPageDepot *depot;
	TPageLayout *layout;

	depot = TPageEditor_PageDepot(self);
	style_class = TPageEditor_ElementStyleClass(self);
	elem = TPageEditor_LockItem(self, in_element_pix);
	
	/* check diff of old style and new style */

	effect = TElementStyle_DetermineEffect(&elem->fElementStyle, in_style, style_class,
		TEditorItem_Element_IsReplaced(elem), &effect_flag, TBrowserPane_Mag(self->fPane));

	/* replace */
	ok = TElementStyle_Copy(&elem->fElementStyle, in_style, style_class);
	TPageEditor_UnlockItem(self, in_element_pix);
	if (!ok)
		return slim_false;

	if (effect == SLIM_STYLE_EFFECT_NONE && !(effect_flag & SLIM_STYLE_EFFECT_FLAG_CURSOR))
		return slim_true;	/* no change */
	if (effect == SLIM_STYLE_EFFECT_REPOSITION) {
		TPageEditor_ElementRectForInval(self, in_element_pix, &rr);
		additional_inval = slim_true;
	} else if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT
			&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		TPageEditor_ElementRectForInval(self, in_element_pix, &rr);
		additional_inval = slim_true;
	} else if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_RESIZE
			&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		TPageEditor_CheckOutlineHangs(self, in_element_pix, &need_reformat);
		if (need_reformat)
			effect = SLIM_STYLE_EFFECT_REFORMAT;
	}

	switch (effect) {
	case SLIM_STYLE_EFFECT_REDRAW:
		self->fEditorFlag |= SLIM_EDITOR_REPLACE_REDRAW;
		break;
	case SLIM_STYLE_EFFECT_REPOSITION:
		self->fEditorFlag |= SLIM_EDITOR_REPLACE_REPOSITION;
		break;
	}
	ok = TPageEditor_ComputeElementStyleX(self, in_element_pix, &flag);
	self->fEditorFlag &= ~(SLIM_EDITOR_REPLACE_REDRAW|SLIM_EDITOR_REPLACE_REPOSITION);
	if (!ok)
		return slim_false;
	if (effect == SLIM_STYLE_EFFECT_NONE)
		return SLIM_E_OK;

	if ((effect_flag & SLIM_STYLE_EFFECT_FLAG_ZINDEX)
		&& TPageEditor_AdjustZOrder(self, in_element_pix, slim_false)
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		TPageLayout_ContentRect(self->fPageLayout, &rr);
		additional_inval = slim_true;
	}

	if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OPACITY) {
#ifdef CORE_BUG_0293503
		ok = TPageEditor_AdjustOpacity(self, in_element_pix, &effect);
#else
		ok = TPageEditor_AdjustOpacity(self, in_element_pix, &need_reformat);
#endif /* CORE_BUG_0293503 */
		if (!ok) {
			return slim_false;
		}
#ifndef CORE_BUG_0293503
		if (need_reformat && effect < SLIM_STYLE_EFFECT_REFORMAT) {
			effect = SLIM_STYLE_EFFECT_REFORMAT;
		}
#endif /* CORE_BUG_0293503 */
	}

	if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		ok = TPageEditor_UpdateOutlineHangs(self, in_element_pix, &need_reformat);
		if (!ok)
			return slim_false;
		if (need_reformat)
			effect = SLIM_STYLE_EFFECT_REFORMAT;
		else
			effect = SLIM_STYLE_EFFECT_REPOSITION;
	}

	if ((flag & SLIM_EDITOR_COMPSTYLE_MAKE_BLINK) && effect < SLIM_STYLE_EFFECT_REFORMAT)
		effect = SLIM_STYLE_EFFECT_REFORMAT;
	switch (effect) {
	case SLIM_STYLE_EFFECT_REPAGEMAKE:
		SLIM_DP(("repagemake by ReplaceStyle"));
		SLIM_LOG_SIGNAL(REPAGEMAKE_BY_REPLACESTYLE);
		if (TPageEditor_RequestRePagemake(self, in_outline_pix, in_element_pix))
			break;
		/* fall through */
	case SLIM_STYLE_EFFECT_REFORMAT:
		SLIM_DP(("reformat by ReplaceStyle"));
		SLIM_LOG_SIGNAL(REFORMAT_BY_REPLACESTYLE);
		format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
		TPageEditor_ReformatFloatBase(self, in_element_pix);
		TPageEditor_FormatElement(self, in_element_pix, &format_state);
		break;
	case SLIM_STYLE_EFFECT_REPOSITION:
		layout = self->fPageLayout;
		size_changed = TPageEditor_UpdateElementScrollSize(self, in_element_pix);
		if (size_changed) {
			TPageEditor_AdjustDisplayPosition(self, layout->fDisplayLeft, layout->fDisplayTop);
			TPageLayout_CheckDelayedScroll(layout, slim_false);
		}
		TPageDepot_HideChildren(depot);
		SLIM_DP(("reposition by ReplaceStyle"));
		SLIM_LOG_SIGNAL(REPOSITION_BY_REPLACESTYLE);
		TPageDepot_MarkEventTargetListAsDirty(depot);
		TPageDepot_CollectBlinkerRect(depot);
		TPageDepot_ClearAllMarqueeSignal(depot);
		
		if (flag & SLIM_EDITOR_COMPSTYLE_MAKE_BLINK) {
			TPageDepot_RestartBlinkTimer(depot, slim_nil);
		}
		if (size_changed) {
			TPageLayout_AdjustVScroll(layout, slim_true);
			TPageLayout_AdjustHScroll(layout, slim_true);
			TPageEditor_Draw(self, slim_nil);
			TPageLayout_ScrollDone(layout);
		} else {
			/* 
			 * NFB need to invalidate both rects of old position and rects of new position.
			 * But NFB already forgot old position.
			 * So NFB must invalidate all content rect.
			 */
			TPageLayout_ContentRect(layout, &r);
			TBrowserPane_AWSInvalRect(self->fPane, &r);
			if (in_update_now) {
				TBrowserPane_AWSUpdatePane(self->fPane);
			}
		}
		break;
	case SLIM_STYLE_EFFECT_REDRAW:
		TPageDepot_HideChildren(depot);
		if (additional_inval) {
			TBrowserPane_AWSInvalRect(self->fPane, &rr);
		}
		SLIM_DP(("redraw by ReplaceStyle"));
		SLIM_LOG_SIGNAL(REDRAW_BY_REPLACESTYLE);

		layout = self->fPageLayout;
		if (in_update_now) {
			/* 
			 * NFB need to invalidate rects of all children,
			 * they may be out of rect of parent.
			 * So NFB must invalidate all content rect.
			 */
			TPageLayout_ContentRect(layout, &r);
			TBrowserPane_AWSInvalRect(self->fPane, &r);
			TBrowserPane_AWSUpdatePane(self->fPane);
		} else if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REDRAW) {
			/* 
			 * NFB need to invalidate rects of all children,
			 * they may be out of rect of parent.
			 * So NFB must invalidate all content rect.
			 */
			TPageLayout_ContentRect(layout, &r);
			TBrowserPane_AWSInvalRect(self->fPane, &r);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	TPageEditor_ElementStyleDebugDump(self, in_style, style_class);
	return slim_true;
}

/* by Abiko  2002/03/06 14:24 */
slim_bool
TPageEditor_ReadStyle(TPageEditor *self, slim_pix in_element_pix, TStyleTuple *inout_tuple)
{
	TEditorItem_Element *elem;
	TElementStyleClass *style_class;

	/*SLIM_DP(("TPageEditor_ReadStyle: name = %d", inout_tuple->uObject.fName));*/

	style_class = TPageEditor_ElementStyleClass(self);
	elem = TPageEditor_LockItem(self, in_element_pix);

	if (elem->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
		TElementStyle_ReadTuple(&elem->fCurrentStyle, style_class, inout_tuple);
	} else {
		SLIM_DP(("TPageEditor_ReadStyle: Not an editor-element."));
		inout_tuple->uObject.fEnum = SLIM_STYLE_ENUM_UNDEFINED;
	}

	TPageEditor_UnlockItem(self, in_element_pix);
	/* SLIM_DP(("TPageEditor_ReadStyle: inout_tuple = %s", InspectStyleTuple(inout_tuple))); */
	if (inout_tuple->uObject.fEnum == SLIM_STYLE_ENUM_UNDEFINED)
		return slim_false;
	else
		return slim_true;
}

void
TPageEditor_ChangeBlinkStyle(TPageEditor *self, slim_pix in_element_pix, slim_int in_flag)
{
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir;
	slim_bool blink_stop;

	blink_stop = ((in_flag & SLIM_STYLE_TEXTDECOR_BLINKSTOP) != 0 ? slim_true : slim_false);

	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN)
			TPageEditor_SetInlineTextDecoration(self, pix, SLIM_STYLE_TEXTDECOR_BLINKSTOP, blink_stop);
	}
}

slim_bool
TPageEditor_DetermineEffectAndCopyStyle(TPageEditor *self, slim_pix in_element_pix, TElementStyle *in_style,
	slim_int *inout_effect, slim_int *inout_effect_flag, TRect *out_r)
{
	TEditorItem_Element *elem;
	slim_int effect, effect_flag;
	TElementStyleClass *style_class = TPageEditor_ElementStyleClass(self);
	slim_bool ok;

	elem = TPageEditor_LockItem(self, in_element_pix);
	/* check diff of old style and new style */
	effect = TElementStyle_DetermineEffect(&elem->fElementStyle, in_style, style_class,
		TEditorItem_Element_IsReplaced(elem), &effect_flag, TBrowserPane_Mag(self->fPane));
	if (*inout_effect > effect)
		effect = *inout_effect;
	if (effect == SLIM_STYLE_EFFECT_REPOSITION) {
		if (out_r) {
			TPageEditor_ElementRectForInval(self, in_element_pix, out_r);
		} else {
			effect = SLIM_STYLE_EFFECT_REFORMAT;	/* Ugh!: */
		}
	}
	/* replace */
	ok = TElementStyle_Copy(&elem->fElementStyle, in_style, style_class);
	TPageEditor_UnlockItem(self, in_element_pix);
	if (!ok)
		return slim_false;
	*inout_effect = effect;
	*inout_effect_flag |= effect_flag;
	return slim_true;
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageEditor_ElementStyleDebugDump(TPageEditor *self, TElementStyle *in_style, TElementStyleClass *in_class)
{
	TElementStyleReader reader;
	slim_byte *p;
	TStyleTuple_Object *tuple;
	TCSSDict *dict;

	dict = &TPageEditor_PageDepot(self)->fCSSParser.fDict;
	SLIM_CSS_DICT_DP(dict, ("--ReplaceStyle--, %x", in_style->fPix));
	TElementStyleReader_Lock(&reader, in_style, in_class);
	p = reader.fBuf;
	while (p && slim_true){
		tuple = (TStyleTuple_Object *)p;
		if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
			break;
		SLIM_CSS_DICT_DP(dict, (" ** %s", cSlim_style_name_name[tuple->fName]));
		if (tuple->fEnum != SLIM_STYLE_ENUM_ANON) {
			/* enum value */
			TStyleTuple_Scalar *scalar = (TStyleTuple_Scalar *)tuple;
			SLIM_CSS_DICT_DP(dict, ("  fType        = %s (%d)",
									 cSlim_style_type_name[scalar->fType], scalar->fType));
			if (scalar->fEnum < SLIM_STYLE_ENUMS) {
				SLIM_CSS_DICT_DP(dict, ("  fEnum        = %s(%d)",
										 CSSDict_DebugStyleEnumName(scalar->fEnum), scalar->fEnum));
			} else {
				SLIM_CSS_DICT_DP(dict, ("  fEnum        = (%d)", scalar->fEnum));
			}
		} else {
			switch (tuple->fType) {
			case SLIM_STYLE_TUPLE_INTEGER:
			case SLIM_STYLE_TUPLE_FLOAT:
			case SLIM_STYLE_TUPLE_BITFLAG:
			case SLIM_STYLE_TUPLE_PIX:
			case SLIM_STYLE_TUPLE_COLOR:
				TCSSDict_DebugDumpScalar(dict, (TStyleTuple_Scalar*)p);
				break;
			case SLIM_STYLE_TUPLE_STRING:
			case SLIM_STYLE_TUPLE_URL:
				TCSSDict_DebugDumpPointer(dict, (TStyleTuple_Pointer*)p);
				break;
			case SLIM_STYLE_TUPLE_SCALARPAIR:
				TCSSDict_DebugDumpScalarPair(dict, (TStyleTuple_ScalarPair*)p);
				break;
			case SLIM_STYLE_TUPLE_CLIPRECT:
				TCSSDict_DebugDumpClipRect(dict, (TStyleTuple_ClipRect*)p);
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
		}
		p += cSlim_Style_TupleSizeTable[tuple->fType];
	}
	TElementStyleReader_Unlock(&reader);
}
#endif
