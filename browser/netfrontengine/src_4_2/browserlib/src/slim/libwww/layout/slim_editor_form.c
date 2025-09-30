/*
	slim_editor_form.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

static void
TPageEditor_SetInputStyleInfo(TPageEditor *self, TPageInputInfo *in_info,
							  slim_pix in_color_element_pix, slim_pix in_font_element_pix,
							  slim_pix in_dir_element_pix)
{
	TEditorItem_Element *element;
	TElementStyleClass *style_class;
	TElementStyleReader reader;

	style_class = TPageEditor_ElementStyleClass(self);

	if (in_color_element_pix != slim_pix_nil) {
		element = TPageEditor_LocateItem(self, in_color_element_pix);
		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
		in_info->fColor = TElementStyleReader_Color(&reader);
		in_info->fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(self, in_color_element_pix);
	}

	if (in_font_element_pix != slim_pix_nil) {
		element = TPageEditor_LocateItem(self, in_font_element_pix);
		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
		in_info->fPageFont = TElementStyleReader_PageFont(&reader);
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(self, in_font_element_pix);
	}

	if (in_dir_element_pix != slim_pix_nil) {
		element = TPageEditor_LocateItem(self, in_dir_element_pix);
		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
		in_info->fDirection = TElementStyleReader_Direction(&reader);
		in_info->fUnicodeBidi = TElementStyleReader_UnicodeBidi(&reader);
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(self, in_dir_element_pix);
	}
}

slim_pix
TPageEditor_AddInput(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_pix in_page_input)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewInput(self, in_inline, in_page_input);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

static slim_pix
TPageEditor_CreateInputElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_bind_type, slim_bool in_relative,
		slim_pix *out_input_pix, slim_pix *out_para_pix)
{
	slim_pix base_element_pix, inline_pix, para_pix, input_pix, parent_inline_pix,
		next_inline_pix, next_paraitem_pix;
	TEditorItem_Inline *inline_item;
	TPageImage *page_image;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis before_info, *base_before_info;

	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
		base_element_pix = in_parent_element_pix;
		base_before_info = in_before_info;
		break;
	default:
		base_element_pix = in_element_pix;
		TEditorBeforeThis_Initialize(&before_info);
		base_before_info = &before_info;
		break;
	}
	if (!TPageEditor_PrepareAppendInline(self, base_element_pix, base_before_info, &para_pix, &parent_inline_pix, &next_inline_pix, &next_paraitem_pix))
		return slim_pix_nil;
	if (in_relative) {
		inline_pix = TPageEditor_AddRelativeInline(self, parent_inline_pix, next_inline_pix);
	} else {
		inline_pix = TPageEditor_AddInline(self, parent_inline_pix, next_inline_pix);
	}
	if (inline_pix == slim_pix_nil)
		return slim_pix_nil;
	
	TPageEditor_BindElementAndInline(self, in_element_pix, in_bind_type, inline_pix);

	if (in_page_image_pix == slim_pix_nil)
		input_pix = TPageEditor_AddInput(self, para_pix, next_paraitem_pix, inline_pix, slim_pix_nil);
	else
		input_pix = TPageEditor_AddImage(self, para_pix, next_paraitem_pix, inline_pix, in_page_image_pix);
	if (input_pix == slim_pix_nil)
		return slim_pix_nil;
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = input_pix;
	TPageEditor_UnlocateItem(self, inline_pix);
	if (in_page_image_pix != slim_pix_nil){
		page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		page_image->fImageElement = in_element_pix;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
	}
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
		break;
	default:
		para = TPageEditor_LocateItem(self, para_pix);
		para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
		TPageEditor_UnlocateItem(self, para_pix);
		break;
	}
	*out_input_pix = input_pix;
	*out_para_pix = para_pix;
	return inline_pix;
}

static slim_bool
TPageEditor_CreateControl(TPageEditor *self, slim_pix in_input_pix, slim_pix in_element_pix,
						  TPageInputInfo *in_info, slim_pix in_depot_pix, slim_bool in_is_image)
{
	TPageDepot *depot;
	slim_pix page_input_pix, event_target_pix; 
	TPageEventTarget *event_target;
	TEditorItem_Input *input;
	TPageImageInput *page_imageinput;
	TPageInput_Common *page_input;
	TAWSControlInfo aws_info;
	TPageInputValue value;
	slim_bool focusable;

	depot = TPageEditor_PageDepot(self);
	if (in_is_image) {
		page_imageinput = TPageDepot_LocateItem(depot, in_depot_pix);
		SLIM_ASSERT(page_imageinput->fBase.fBase.fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT);
		page_input_pix = page_imageinput->fPageInput;
		TPageDepot_UnlocateItem(depot, in_depot_pix);
	} else {
		page_input_pix = in_depot_pix;
	}

	/* create control */
	TPageEditor_SetInputStyleInfo(self, in_info, in_element_pix, in_element_pix, in_element_pix);
	TPageDepot_UpdatePageInput(depot, page_input_pix, in_info);
	
	page_input = TPageDepot_LockItem(depot, page_input_pix);

	if (page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_INHIBIT_CREATE) {
		if (page_input->fAWSControl) {
			TPageDepot_InitAWSControlInfo(depot, page_input_pix, in_info, &aws_info);
			value.fValueType = SLIM_PAGEINPUT_STYLE_COLOR;
			value.u.fColor.fColor = aws_info.fColor;
			value.u.fColor.fBackgroundColor = aws_info.fBackgroundColor;
			if (TBrowserPane_AWSSetControlValue(self->fPane, page_input->fAWSControl, &value)) {
				page_input->fColor = aws_info.fColor;
				page_input->fBackgroundColor = aws_info.fBackgroundColor;
			}
			value.fValueType = SLIM_PAGEINPUT_STYLE_AWSFONT;
			value.u.fAWSFont = aws_info.fAWSFont;
			TBrowserPane_AWSSetControlValue(self->fPane, page_input->fAWSControl, &value);
			/* Ugh!: notify other style */
			TPageDepot_CalcInputNaturalSize(depot, page_input_pix, &aws_info);
		}
	} else {
		TPageDepot_NewControl(depot, page_input_pix, in_info);
		page_input->fControlFlag |= SLIM_PAGEINPUT_FLAG_INHIBIT_CREATE;
	}

	if (in_info->fInputType == SLIM_PAGEINPUT_DATALIST) {		/* datalist */
		TPageDepot_UnlockItem(depot, page_input_pix);
		return slim_true;
	}

	focusable = slim_true;
	if (in_input_pix != slim_pix_nil && !in_is_image) {
		input = TPageEditor_LocateItem(self, in_input_pix);
		input->fPageInput = page_input_pix;
		TPageEditor_UnlocateItem(self, in_input_pix);
		if (page_input->fAWSControl == slim_nil)
			focusable = slim_false;
	}
	TPageDepot_UnlockItem(depot, page_input_pix);

	/* create event target */
	event_target_pix = TPageEditor_ElementEventTarget(self, in_element_pix, in_info->fOutlinePix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;
	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	event_target->fAccessKey = in_info->fAccessKey;
	event_target->fTabIndex = in_info->fTabIndex;
	if (event_target->fTabIndex > 0)
		(depot->fTabIndexTargets)++;
	if (in_info->fInputType != SLIM_PAGEINPUT_HIDDEN){
		if(TPageDepot_CheckFlag(depot, SLIM_DEPOT_DISABLE_USERACTION))
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
		if (focusable)
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_CONTROL;
		if (in_is_image)
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_IMAGE_INPUT;
	}
	TPageDepot_UnlocateItem(depot, event_target_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_int in_box_type, TPageInputInfo *in_info, slim_pix in_page_input_pix)
{
	slim_pix inline_pix, input_pix, para_pix;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	relative = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE);
	/* create editor element and box tree */
	inline_pix = TPageEditor_CreateInputElement(self, in_parent_element_pix, in_before_info, in_element_pix,
												slim_pix_nil, SLIM_EDITOR_BIND_INPUT,
												relative, &input_pix, &para_pix);
	if (inline_pix == slim_pix_nil)
		return slim_false;

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	/* compute style */
	if (!TPageEditor_Compute0InputInlineStyle(self, in_element_pix))
		return slim_false;

	/* create control and event target */
	if (!TPageEditor_CreateControl(self, input_pix, in_element_pix, in_info, in_page_input_pix, slim_false))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendBlockInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, slim_int in_bind_type, TPageInputInfo *in_info, slim_pix in_page_input_pix)
{
	TEditorItem_Block *block;
	slim_pix block_pix, inline_pix, input_pix, para_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	/* create editor element and box tree */
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATINPUT:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
											 in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKINPUT:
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

	inline_pix = TPageEditor_CreateInputElement(self, in_parent_element_pix, in_before_info, in_element_pix,
												slim_pix_nil, in_bind_type, slim_false, &input_pix, &para_pix);
	if (inline_pix == slim_pix_nil)
		return slim_false;

	/* compute style */
	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0InputInlineStyle(self, in_element_pix))
		return slim_false;
	if (in_bind_type != SLIM_EDITOR_BIND_BLOCKINPUT)
		TPageEditor_DetermineRootBlockPosition(self, block_pix);

	/* create control and event target */
	if (!TPageEditor_CreateControl(self, input_pix, in_element_pix, in_info, in_page_input_pix, slim_false))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendImageInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_box_type, TPageInputInfo *in_input_info)
{
	slim_pix inline_pix, image_pix, para_pix;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	relative = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE);
	/* create editor element and box tree */
	inline_pix = TPageEditor_CreateInputElement(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_page_image_pix, SLIM_EDITOR_BIND_IMAGEINPUT,
												relative, &image_pix, &para_pix);
	if (image_pix == slim_pix_nil)
		return slim_false;

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	/* compute style */
	if (!TPageEditor_Compute0ImageInlineStyle(self, in_element_pix))
		return slim_false;

	/* create control and event target */
	if (!TPageEditor_CreateControl(self, image_pix, in_element_pix, in_input_info, in_page_image_pix, slim_true))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendBlockImageInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_pix in_page_image_pix, slim_int in_box_type, slim_int in_bind_type, TPageInputInfo *in_input_info)
{
	TEditorItem_Block *block;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	slim_pix block_pix, /*inline_pix,*/ image_pix, para_pix;
#else
	slim_pix block_pix, inline_pix, image_pix, para_pix;
#endif

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	/* create editor element and box tree */
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
											 in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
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

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPageEditor_CreateInputElement(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_page_image_pix, in_bind_type, slim_false, &image_pix, &para_pix);
#else
	inline_pix = TPageEditor_CreateInputElement(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_page_image_pix, in_bind_type, slim_false, &image_pix, &para_pix);
#endif
	if (image_pix == slim_pix_nil)
		return slim_false;

	/* compute style */
	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0ImageInlineStyle(self, in_element_pix))
		return slim_false;
	if (in_bind_type != SLIM_EDITOR_BIND_BLOCKIMAGEINPUT)
		TPageEditor_DetermineRootBlockPosition(self, block_pix);

	/* create control and event target */
	if (!TPageEditor_CreateControl(self, image_pix, in_element_pix, in_input_info, in_page_image_pix, slim_true))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendInputElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style,
	TPageInputInfo *in_info, slim_pix in_page_input_pix, slim_pix *inout_element_pix)
{
	slim_pix element_pix;
	slim_int box_type;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		if (!TPageEditor_CreateControl(self, slim_pix_nil, element_pix, in_info, in_page_input_pix, slim_false))
			return slim_false;
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendInput(self, in_parent_element_pix, in_before_info,
					element_pix, box_type, in_info, in_page_input_pix))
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
		if (!TPageEditor_AppendBlockInput(self, in_parent_element_pix, in_before_info, element_pix,
										  box_type, SLIM_EDITOR_BIND_FLOATINPUT,
										  in_info, in_page_input_pix)) 
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockInput(self, in_parent_element_pix, in_before_info, element_pix,
										  box_type, SLIM_EDITOR_BIND_ABSOLUTEINPUT,
										  in_info, in_page_input_pix)) 
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockInput(self, in_parent_element_pix, in_before_info, element_pix,
										  box_type, SLIM_EDITOR_BIND_BLOCKINPUT,
										  in_info, in_page_input_pix)) 
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		/* means display property is none */
		if (!TPageEditor_CreateControl(self, slim_pix_nil, element_pix, in_info, in_page_input_pix, slim_false))
			return slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

slim_bool
TPageEditor_AppendImageInputElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style,
	slim_pix in_page_image_pix, TPageInputInfo *in_input_info, slim_pix *inout_element_pix)
{
	TPageImage *page_image;
	slim_pix element_pix;
	slim_int box_type;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		page_image->fImageElement = element_pix;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendImageInput(self, in_parent_element_pix, in_before_info,
					element_pix, in_page_image_pix, box_type, in_input_info))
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
		if (!TPageEditor_AppendBlockImageInput(self, in_parent_element_pix, in_before_info, element_pix, in_page_image_pix,
				box_type, SLIM_EDITOR_BIND_FLOATIMAGEINPUT, in_input_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockImageInput(self, in_parent_element_pix, in_before_info, element_pix, in_page_image_pix,
				box_type, SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT, in_input_info)) 
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockImageInput(self, in_parent_element_pix, in_before_info, element_pix, in_page_image_pix,
				box_type, SLIM_EDITOR_BIND_BLOCKIMAGEINPUT, in_input_info)) 
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		page_image->fImageElement = element_pix;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

slim_bool
TPageEditor_AppendOptionElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								TElementStyle *in_style, slim_pix *inout_element_pix)
{
	TEditorItem_Element *element;
	slim_pix element_pix, box_pix;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	box_pix = TPageEditor_ElementBoxPix(self, in_parent_element_pix);
	if (box_pix == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	/* Ugh!: should check bindtype */
	element = TPageEditor_LocateItem(self, element_pix);
	element->fBox = box_pix;	/* box pix of select (avoid slim_pix_nil for computing style) */
	element->fBindType = SLIM_EDITOR_BIND_OPTION;
	TPageEditor_UnlocateItem(self, element_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendOptGroupElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								  TElementStyle *in_style, slim_pix *inout_element_pix)
{
	TEditorItem_Element *element;
	slim_pix element_pix, box_pix;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	box_pix = TPageEditor_ElementBoxPix(self, in_parent_element_pix);
	if (box_pix == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	/* Ugh!: should check bindtype */
	element = TPageEditor_LocateItem(self, element_pix);
	element->fBox = box_pix;	/* box pix of select (avoid slim_pix_nil for computing style) */
	element->fBindType = SLIM_EDITOR_BIND_OPTGROUP;
	TPageEditor_UnlocateItem(self, element_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendTextAreaText(TPageEditor *self, slim_char *in_s, slim_int in_len, slim_pix in_textarea_pix,
	slim_int in_set_value)
{
	TPageInputValue value;
	TString str;
	slim_bool result;
	/* find parent form tag and get depo form pix Ugh!:should be find from tree */
	TPageInputValue_Tidy(&value, slim_true);
	str = String_NewSS(in_s, in_len);
	if (str == slim_nil)
		return slim_false;
	value.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
	value.u.fText.fText = str;
	if (in_set_value)
		result = TPageDepot_SetInputDefaultValue(TPageEditor_PageDepot(self), in_textarea_pix, &value);
	else
		result = TPageDepot_SetInputOnlyDefaultValue(TPageEditor_PageDepot(self), in_textarea_pix, &value);
	/* value is specified by mark up language, it is also default value */
	TPageInputValue_Tidy(&value, slim_false);
	return result;
}

void 
TPageEditor_AppendOptionInfo(TPageEditor *self, TPageInputInfo *in_info,
							 slim_pix in_select_element_pix, slim_pix in_option_element_pix,
							 slim_pix in_page_input_pix, slim_bool in_recall)
{
	TPageEditor_SetInputStyleInfo(self, in_info, in_option_element_pix, in_select_element_pix, in_option_element_pix);
	TPageDepot_UpdatePageInput(TPageEditor_PageDepot(self), in_page_input_pix, in_info);
	TPageDepot_ChainPageInput(TPageEditor_PageDepot(self), in_page_input_pix, in_info, in_recall);
}

void 
TPageEditor_AppendOptGroupInfo(TPageEditor *self, TPageInputInfo *in_info,
							   slim_pix in_select_element_pix, slim_pix in_optgroup_element_pix,
							   slim_pix in_page_input_pix)
{
	TPageEditor_SetInputStyleInfo(self, in_info, in_optgroup_element_pix, in_select_element_pix, in_optgroup_element_pix);
	TPageDepot_UpdatePageInput(TPageEditor_PageDepot(self), in_page_input_pix, in_info);
	TPageDepot_ChainPageInput(TPageEditor_PageDepot(self), in_page_input_pix, in_info, slim_false);
}

static slim_pix
TPageEditor_AddProg(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_pix in_page_prog)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewProg(self, in_inline, in_page_prog);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

static slim_bool
TPageEditor_AppendProg(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_pageprog_pix, slim_int in_box_type)
{
	slim_pix para_pix, parent_inline_pix, inline_pix, next_inline_pix, next_paraitem_pix, prog_pix;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;
	TEditorItem_Inline *inline_item;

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
	TPageEditor_BindElementAndInline(self, in_element_pix, SLIM_EDITOR_BIND_PROG, inline_pix);

	prog_pix = TPageEditor_AddProg(self, para_pix, next_paraitem_pix, inline_pix, in_pageprog_pix);
	if (prog_pix == slim_pix_nil)
		return slim_false;
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = prog_pix;
	TPageEditor_UnlocateItem(self, inline_pix);

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	if (!TPageEditor_Compute0ProgressInlineStyle(self, in_element_pix))
		return slim_false;

	TPageDepot_NewProg(TPageEditor_PageDepot(self), in_pageprog_pix);

	return slim_true;
}


static slim_bool
TPageEditor_AppendBlockProg(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
							 slim_pix in_pageprog_pix, slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix para_pix, parent_inline_pix, inline_pix, block_pix, prog_pix;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis before_info;
	TEditorItem_Inline *inline_item;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATPROG:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
											 in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKPROG:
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

	prog_pix = TPageEditor_AddProg(self, para_pix, slim_pix_nil, inline_pix, in_pageprog_pix);
	if (prog_pix == slim_pix_nil)
		return slim_false;
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = prog_pix;
	TPageEditor_UnlocateItem(self, inline_pix);

	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
	TPageEditor_UnlocateItem(self, para_pix);

	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0ProgressInlineStyle(self, in_element_pix))
		return slim_false;
	if (in_bind_type != SLIM_EDITOR_BIND_BLOCKPROG)
		TPageEditor_DetermineRootBlockPosition(self, block_pix);

	TPageDepot_NewProg(TPageEditor_PageDepot(self), in_pageprog_pix);
	return slim_true;
}
slim_bool
TPageEditor_AppendProgElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, slim_pix in_pageprog_pix, slim_pix *inout_element_pix)
{
	slim_pix element_pix;
	slim_int box_type;

	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		return slim_true;
	}
	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;
	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendProg(self, in_parent_element_pix, in_before_info, element_pix, in_pageprog_pix, box_type)) {
			return slim_false;
		}
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendBlockProg(self, in_parent_element_pix, in_before_info, element_pix,
			in_pageprog_pix, box_type, SLIM_EDITOR_BIND_FLOATPROG))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockProg(self, in_parent_element_pix, in_before_info, element_pix,
			in_pageprog_pix, box_type, SLIM_EDITOR_BIND_ABSOLUTEPROG))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockProg(self, in_parent_element_pix, in_before_info, element_pix,
			in_pageprog_pix, box_type, SLIM_EDITOR_BIND_BLOCKPROG))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return slim_true;
}

