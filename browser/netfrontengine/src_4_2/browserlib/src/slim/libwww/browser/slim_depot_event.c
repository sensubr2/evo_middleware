/*
	slim_depot_event.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#define TPageDepot_LocateEventWait(self, in_wait_event) ((iTPageEventWait *)slim_handle_locate((slim_handle)(in_wait_event)))
#define TPageDepot_UnlocateEventWait(self, in_wait_event) (slim_handle_unlocate((slim_handle)(in_wait_event)))
#define TPageDepot_LockEventWait(self, in_wait_event) ((iTPageEventWait *)slim_handle_lock((slim_handle)(in_wait_event)))
#define TPageDepot_UnlockEventWait(self, in_wait_event) (slim_handle_unlock((slim_handle)(in_wait_event)))

static slim_bool TPageEvent_Clone(TBrowserPane *in_pane, TPageEvent *self, TPageEvent *in_event);

/* FocusTarget */

slim_pix
TPageDepot_ImageEntryGetX(TPageDepot *self, slim_pix in_entry_pix, slim_int in_which)
{
	slim_pix page_image_pix, editor_image_pix, elem_pix, evt_pix;
	TPageFocusTarget *entry;
	TPageImage *page_image;
	TEditorItem *item;
	TPageEditor *editor;
	editor = TPageDepot_PageEditor(self);

	entry = TPageDepot_LocateItem(self, in_entry_pix);
	if (entry->uCommon.fType != SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY) {
		TPageDepot_UnlocateItem(self, in_entry_pix);
		return slim_pix_nil;
	}
	page_image_pix = entry->uImageEntry.fPageImage;
	TPageDepot_UnlocateItem(self, in_entry_pix);
	if(in_which == SLIM_PAGEIMAGEENTRY_GET_PAGEIMAGE)
		return page_image_pix;

	if (in_which == SLIM_PAGEIMAGEENTRY_GET_EDITORIMAGE) {
		editor_image_pix = TPageDepot_PageImageBoxPix(self, page_image_pix);
		return editor_image_pix;
	}
	page_image = TPageDepot_LocateItem(self, page_image_pix);
	elem_pix = page_image->fImageElement;
	TPageDepot_UnlocateItem(self, page_image_pix);
	if(!elem_pix || in_which == SLIM_PAGEIMAGEENTRY_GET_EDITORELEMENT)
		return elem_pix;

	SLIM_ASSERT(in_which == SLIM_PAGEIMAGEENTRY_GET_EVENTTARGET);
	item = TPageEditor_LocateItem(editor, elem_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	evt_pix = item->uElement.fEventTarget;
	TPageEditor_UnlocateItem(editor, elem_pix);
	return evt_pix;
}

slim_pix
TPageDepot_FindFocusTargetX(TPageDepot *self, slim_pix in_pix, slim_int in_which)
{
	slim_pix cur, found = slim_pix_nil;
	TPageFocusTarget *entry;
	TPageEmbed *page_embed;

	cur = TPageDepot_FirstChild(self, self->fImageEntryList);
	while (cur) {
		entry = TPageDepot_LocateItem(self, cur);
		switch (in_which) {
		case SLIM_FINDFOCUSTARGET_BY_PAGEIMAGE:
			if (entry->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY &&
				entry->uImageEntry.fPageImage == in_pix)
				found = cur;
			break;
		case SLIM_FINDFOCUSTARGET_BY_PAGEEMBED:
			if (entry->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY &&
				entry->uNPStreamEntry.fPageEmbed == in_pix)
				found = cur;
			break;
		case SLIM_FINDFOCUSTARGET_BY_NPINST:
			if (entry->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY &&
				entry->uNPStreamEntry.fPageEmbed != slim_pix_nil){
				page_embed = TPageDepot_LocateItem(self, entry->uNPStreamEntry.fPageEmbed);
				if (page_embed->fPluginPix == in_pix)
					found = cur;
				TPageDepot_UnlocateItem(self, entry->uNPStreamEntry.fPageEmbed);
			}
			break;
		case SLIM_FINDFOCUSTARGET_BY_OUTLINE:
			if(entry->uCommon.fOutlinePix == in_pix)
				found = cur;
			break;
		}
		TPageDepot_UnlocateItem(self, cur);
		if (found)
			break;
		cur = TPageDepot_NextItem(self, cur);
	}
	return found;
}

void
TPageDepot_DeselectFocusTargetByPageImage(TPageDepot *self, slim_pix in_page_image_pix)
{
	slim_pix entry_pix;

	entry_pix = TPageDepot_FindFocusTargetByPageImage(self, in_page_image_pix);
	if (entry_pix) {
		if (self->fSelectedImageEntry == entry_pix)
			self->fSelectedImageEntry = slim_pix_nil;
	}
}

slim_int
TPageDepot_FocusTargetType(TPageDepot *self, slim_pix in_pix)
{
	slim_int type;
	TPageFocusTarget *focus_target;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	focus_target = TPageDepot_LocateItem(self, in_pix);
	type = focus_target->uCommon.fType;
	TPageDepot_UnlocateItem(self, in_pix);
	return type;
}

slim_pix
TPageDepot_FocusTargetOutlinePix(TPageDepot *self, slim_pix in_focustarget_pix)
{
	slim_pix outline_pix;
	TPageFocusTarget *focus_target;

	outline_pix = slim_pix_nil;
	focus_target = TPageDepot_LocateItem(self, in_focustarget_pix);
	outline_pix = focus_target->uCommon.fOutlinePix;
	TPageDepot_UnlocateItem(self, in_focustarget_pix);
	return outline_pix;
}

slim_int
TPageDepot_FocusTargetFocusOutlineWidth(TPageDepot *self, TPageFocusTarget *in_target)
{
	slim_int border_width = 0, mask;

	switch(in_target->uCommon.fType){
	case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
		border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN];
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
		border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET:
		mask = (SLIM_PAGEEVENT_TARGET_CONTROL|
			SLIM_PAGEEVENT_TARGET_IFRAME|
			SLIM_PAGEEVENT_TARGET_PLUGIN|
			SLIM_PAGEEVENT_TARGET_BLOCK|
			SLIM_PAGEEVENT_TARGET_AREAINSTANCE);
		switch(in_target->uEventTarget.fEventTargetFlag & mask){
		case SLIM_PAGEEVENT_TARGET_CONTROL:
			if(in_target->uEventTarget.fEventTargetFlag & SLIM_PAGEEVENT_TARGET_IMAGE_INPUT)
				border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
			else
				border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_INPUT];
			break;
		case SLIM_PAGEEVENT_TARGET_IFRAME:
			border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_IFRAME];
			break;
		case SLIM_PAGEEVENT_TARGET_PLUGIN:
			border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN];
			break;
		case SLIM_PAGEEVENT_TARGET_BLOCK:
		case SLIM_PAGEEVENT_TARGET_AREAINSTANCE:
			border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
			break;
		default:
			if (in_target->uEventTarget.fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INCLUDESELF) {
				border_width = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];
			}
			break;
		}
		break;
	}
	return border_width;
}

static slim_bool
TPageDepot_MapanchorInvalRect(TPageDepot *self, TPageEventTarget *in_target, TRect *inout_rect)
{
	slim_pix pix;
	TPageEventTarget *target;
	TRect r;

	/* Ugh! too rough */
	pix = TPageDepot_FirstChild(self, self->fEventTargetList);
	while (pix) {
		target = TPageDepot_LocateItem(self, pix);
		if ((target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE)
			&& target->fEditorElement == in_target->fEditorElement
			&& TPageDepot_EventTargetBoundRect(self, target, &r)) {
			/* for the case more than two images share one map */
			TRect_UnionRect(inout_rect, &r, inout_rect);
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	return !TRect_IsEmpty(inout_rect);
}

static slim_bool
TPageDepot_EventTargetRectX(TPageDepot *self, TPageFocusTarget *in_target, TRect *out_rect, slim_int *out_border_width, slim_int in_type)
{
	TPageEditor *editor;
	TPageEventTarget *evt;
	TEditorItem *item;
	slim_int w;
	slim_pix pix;
	slim_bool has_rect;

	editor = TPageDepot_PageEditor(self);

	evt = &in_target->uEventTarget;
	if (editor->fElementRoot == slim_pix_nil || editor->fContextRoot == slim_pix_nil){
		has_rect = slim_false;
	}else if (evt->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP|SLIM_PAGEEVENT_TARGET_INVALIDATED)){
		has_rect = slim_false;
	}else if ((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_BLOCK)
		&& in_type == SLIM_DEPOT_FOCUSTRGRCT_OUTLINE){
		has_rect = slim_true;
		pix = TPageEditor_ElementBoxPix(editor, evt->fEditorElement);
		SLIM_ASSERT(pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_BLOCK);
		item = TPageEditor_LocateItem(editor, pix);
		if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_SCELL || item->uBlock.fBlockType == SLIM_EDITOR_BOX_MCELL) {
			TPageEditor_UnlocateItem(editor, pix); /* SCell or MCell */
			pix = TPageEditor_ParentItem(editor, pix); /* FloatBase */
			pix = TPageEditor_ParentItem(editor, pix); /* Scroll or Marquee */
			pix = TPageEditor_ParentItem(editor, pix); /* Block */
			SLIM_ASSERT(pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_BLOCK);
			item = TPageEditor_LocateItem(editor, pix);
		}
		TRect_SetXYWH(out_rect, 0, 0, item->uBlock.fRect.fWidth, item->uBlock.fRect.fHeight);
		TPageEditor_UnlocateItem(editor, pix);
		TPageEditor_TransCoordToDoc(editor, pix, &out_rect->fX, &out_rect->fY);
	}else if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FIXED_POSITION) {
		has_rect = TPageEditor_CollectElementRect(editor,
			evt->fEditorElement, out_rect, slim_nil, slim_nil, slim_nil,
			(evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INCLUDESELF) != 0);
		if (in_type == SLIM_DEPOT_FOCUSTRGRCT_BOX) {
			/* always return the rect when the scroll position is (0, 0) */
			TRect_Offset(out_rect, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
		}
	}else{
		has_rect = TPageDepot_EventTargetBoundRect(self, evt, out_rect);
	}
	if(in_type == SLIM_DEPOT_FOCUSTRGRCT_INVAL &&
	   (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR || 
		evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT)){
		if(!has_rect)
			TRect_SetXYWH(out_rect, 0, 0, 0, 0);
		has_rect = TPageDepot_MapanchorInvalRect(self, evt, out_rect);
	}

	if(!has_rect)
		return slim_false;

	if (evt->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED)
		&& !(evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_BLOCK)){
		/* must be inline anchor */
		w = 0;
		if(in_type == SLIM_DEPOT_FOCUSTRGRCT_INVAL){
			/* must be same as in TPageEditor_DrawReplacedFocusOutline() */
			if((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR)
#ifdef SLIM_CONFIG_USE_CANVAS
				|| (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASCANVAS)
#endif /* SLIM_CONFIG_USE_CANVAS */
				|| (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT))
				w = SLIM_MAX(w, self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC]);
			if((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASINPUT)
				&& (self->fClass->fFlag & SLIM_DEPOT_DRAWOL_INPUTINANCHOR))
				w = SLIM_MAX(w, self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_INPUT]);
			if((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASIFRAME)
				&& (self->fClass->fFlag & SLIM_DEPOT_DRAWOL_IFRAMEINANCHOR))
				w = SLIM_MAX(w, self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_IFRAME]);
			if((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASEMBED)
				&& (self->fClass->fFlag & SLIM_DEPOT_DRAWOL_EMBEDINANCHOR))
				w = SLIM_MAX(w, self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN]);
		}
		*out_border_width = w;
	}else{
		*out_border_width = TPageDepot_FocusTargetFocusOutlineWidth(self, in_target);

		if((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_IMAGE_INPUT) &&
		 in_type != SLIM_DEPOT_FOCUSTRGRCT_BOX){
			item = TPageEditor_LocateItem(editor, evt->fEditorElement);
			pix = TPageEditor_CollectElemRect_GetBoxPix(editor, item);
			TPageEditor_UnlocateItem(editor, evt->fEditorElement);
			item = TPageEditor_LocateItem(editor, pix);
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE);
			TPageEditor_AdjustImageFocusRect(editor, &item->uImage, *out_border_width, out_rect);
			TPageEditor_UnlocateItem(editor, pix);
		}
	}
	return has_rect;
}

/* NOTE: out_border_width may be negative */
slim_bool
TPageDepot_FocusTargetRectX(TPageDepot *self, slim_pix in_target_pix, TPageFocusTarget *in_target,
							TRect *out_r, slim_int in_type)
{
	TPageEditor *editor;
	slim_int border_w;

	editor = TPageDepot_PageEditor(self);
	switch (in_target->uCommon.fType){
	case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
	case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
		if(!TPageEditor_ImgEmbedEntryRectX(editor, in_target, out_r, &border_w, in_type))
			return slim_false;
		break;
	case SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET:
		TPageDepot_SyncEventTargetRectOne(self, in_target_pix);
		if(!TPageDepot_EventTargetRectX(self, in_target, out_r, &border_w, in_type))
			return slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	
	if(in_type == SLIM_DEPOT_FOCUSTRGRCT_INVAL){
		/* negative FocusOutlineWidth means "do not invalidate" */
		if(border_w < 0)
			return slim_false;
		TRect_Inset(out_r, -border_w, -border_w);
	}

	return slim_true;
}

slim_bool
TPageDepot_FocusTargetPixRectX(TPageDepot *self, slim_pix in_pix, TRect *out_r, slim_int in_type)
{
	TPageFocusTarget *target;
	slim_bool has_rect;

	if(!in_pix)
		return slim_false;
	target = TPageDepot_LocateItem(self, in_pix);
	has_rect = TPageDepot_FocusTargetRectX(self, in_pix, target, out_r, in_type);
	TPageDepot_UnlocateItem(self, in_pix);
	return has_rect;
}

slim_bool
TPageDepot_IsFocusTargetVisible(TPageDepot *self, TPageFocusTarget *in_target)
{
	TEditorStyle_InlineDisplayEx	*display;
	TEditorStyle_BlockDisplayEx 	*block_disp_style_ex;
	TPageEditor 		*editor;
	TEditorItem_Element *element;
	TEditorItem_Inline 	*inline_item;
	TOutlineItem		*ol_item;
	slim_pix 			el_pix;
	slim_bool 			visible = slim_false;
	slim_bool 			displayNone = slim_false;

	editor = TPageDepot_PageEditor(self);
	if (editor->fElementRoot == slim_pix_nil || editor->fContextRoot == slim_pix_nil)
		return slim_false;

	el_pix = slim_pix_nil;
	if(in_target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET){
		el_pix = in_target->uEventTarget.fEditorElement;
	}else if(in_target->uCommon.fOutlinePix){
		ol_item = TPageOutline_LocateItem(TPageDepot_PageOutline(self), in_target->uCommon.fOutlinePix);
		if(ol_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT)
			el_pix = ol_item->uElement.fEditorElement;
		TPageOutline_UnlocateItem(TPageDepot_PageOutline(self), in_target->uCommon.fOutlinePix);
	}
	if(!el_pix)
		return slim_false;

	element = TPageEditor_LocateItem(editor, el_pix);
	/* element->fBox may be slim_pix_nil, when the element display is "none" */
	if (element->fBox) {
		inline_item = TPageEditor_LocateItem(editor, element->fBox);
		switch (inline_item->fType->fID) {
		case SLIM_EDITOR_TYPEID_INLINE:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
#ifdef STB_PATCHES_221
			displayNone = TPageEditor_IsDisplayNone(editor, el_pix);
#endif /* STB_PATCHES_221 */
			if ( slim_false == displayNone ) {
				display = TPageEditor_LocateInlineDisplayStyleEx(editor, element->fBox);
				visible = (display->fVisibility == SLIM_STYLE_ENUM_VISIBLE);
				TPageEditor_UnlocateInlineDisplayStyleEx(editor, element->fBox);
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
#ifdef STB_PATCHES_221
			displayNone = TPageEditor_IsDisplayNone(editor, el_pix);
#endif /* STB_PATCHES_221 */
			if ( slim_false == displayNone ) {
				block_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, element->fBox);
				visible = (block_disp_style_ex->fVisibility == SLIM_STYLE_ENUM_VISIBLE);
				TPageEditor_UnlocateBlockDisplayStyleEx(editor, element->fBox);
			}
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(editor, element->fBox);
	}
	TPageEditor_UnlocateItem(editor, el_pix);
	return visible;
}

slim_bool
TPageDepot_IsFocusTargetViewable(TPageDepot *self, slim_pix in_target_pix, TPageFocusTarget *in_target,
								 slim_int in_dx, slim_int in_dy, TRect *out_r)
{
	return (TPageDepot_IsFocusTargetVisible(self, in_target) && 
		TPageDepot_FocusTargetBoxRect(self, in_target_pix, in_target, out_r) &&
		TPageEditor_RectIsViewable(TPageDepot_PageEditor(self), out_r, in_dx, in_dy));
}

/* function */

static void
TPageDepot_EventTargetDocSizeInfo(TPageDepot *self, slim_pix in_element_pix,
		slim_int *out_doc_w, slim_int *out_doc_h, slim_int *out_disp_w, slim_int *out_disp_h)
{
	slim_pix page_image_pix;
	TEditorItem *editor_item, *editor_box_item;
	TEditorItem_Inline *editor_inline_item;
	TPageImage *page_image;
	TPageEditor *editor;

	editor = TPageDepot_PageEditor(self);
	page_image_pix = slim_pix_nil;
	editor_item = TPageEditor_LocateItem(editor, in_element_pix);
	/* element->fBox may be slim_pix_nil, when the element display is "none" */
	if (editor_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT && editor_item->uElement.fBox){
		editor_inline_item = TPageEditor_LocateItem(editor, editor_item->uElement.fBox);
		if (editor_inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE){
			if (editor_inline_item->fParagraphItem){
				editor_box_item = TPageEditor_LocateItem(editor, editor_inline_item->fParagraphItem);
				if (editor_box_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE){
					page_image_pix = editor_box_item->uImage.fPageImage;
					*out_disp_w = editor_box_item->uImage.fInnerRect.fWidth;
					*out_disp_h = editor_box_item->uImage.fInnerRect.fHeight;
				}
				TPageEditor_UnlocateItem(editor, editor_inline_item->fParagraphItem);
			}
		}
		TPageEditor_UnlocateItem(editor, editor_item->uElement.fBox);
	}
	TPageEditor_UnlocateItem(editor, in_element_pix);
	if (page_image_pix){
		page_image = TPageDepot_LocateItem(self, page_image_pix);
		if (page_image->fDocWidth > 0)
			*out_doc_w = page_image->fDocWidth;
		if (page_image->fDocHeight > 0)
			*out_doc_h = page_image->fDocHeight;
		TPageDepot_UnlocateItem(self, page_image_pix);
	}
}

static void
TPageDepot_HandleEvent_SrcAnchor(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
								 slim_pix in_listener_pix, TPageEventListener_SrcAnchor *in_listener,
								 TPageEvent *in_event)
{
	slim_int err, charset;
	TContentRequest req;
	TBrowserPane *target_pane;

	if (in_listener->fURL == slim_nil)
		return;

	in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_STOPPED;

	/* fURL sould be created by slim_www_make_html_url */
	charset = TBrowserPane_OriginalCharSet(self->fPane);
	if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		charset = SLIM_CHARSET_UTF_8;
	}
	err = TContentRequest_I18NInitializeUS(&req, &self->fPane->fClass->fBrowser->fContentClass,
		SLIM_CONTENT_BY_USER, SLIM_CONTENT_METHOD_GET, TBrowserPane_URL(self->fPane),
		in_listener->fURL, charset, self->fPane->fContent);
		
	if (err == SLIM_E_OK){
		target_pane = TBrowserWindow_FindNamedPane(self->fPane->fBrowserWindow, self->fPane, in_listener->fTarget);
		if (target_pane)
			TBrowserPane_SetLocation(target_pane, self->fPane, &req);
		else
			TBrowserPane_OpenWindow(self->fPane, in_listener->fTarget, SLIM_BRWCMD_OPEN_WINDOW_BY_ANCHOR, &req);
		TContentRequest_Finalize(&req);
	}
	/* SLIM_E_NOMEM, SLIM_E_INVAL, do nothing */
}

static TFixedString
TPageDepot_IsMapAnchorTarget(TPageDepot *self, TPageEventListener_IsMapAnchor *in_listener)
{
	TPageEventListener_SrcAnchor *src_anchor_listener;
	TFixedString target;

	SLIM_ASSERT(in_listener->fSrcAnchorListenerPix != slim_pix_nil);
	src_anchor_listener = TPageDepot_LocateItem(self, in_listener->fSrcAnchorListenerPix);
	target = src_anchor_listener->fTarget;
	TPageDepot_UnlocateItem(self, in_listener->fSrcAnchorListenerPix);
	return target;
}

static void
TPageDepot_HandleEvent_IsMapAnchor(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
								   slim_pix in_listener_pix, TPageEventListener_IsMapAnchor *in_listener,
								   TPageEvent *in_event)
{
	slim_int err, charset;
	TContentRequest req;
	TBrowserPane *target_pane;
	TString str;
	TFixedString target;
	slim_bool ok;
	TURLString url;

	in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_STOPPED;
	ok = TPageDepot_MakeIsMapAnchorString(self, in_listener_pix, in_listener,
			in_event->u.Object.fTargetX, in_event->u.Object.fTargetY, &str);
	if (!ok || str == slim_nil)
		return;

	/* fURL sould be created by slim_www_make_html_url */
	charset = TBrowserPane_OriginalCharSet(self->fPane); 

	if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		charset = SLIM_CHARSET_UTF_8;
	}
	url = URLString_NewTS(str);
	TString_Delete(str);
	if (url == slim_nil) {
		return;
	}
	err = TContentRequest_I18NInitializeUS(&req, &self->fPane->fClass->fBrowser->fContentClass, SLIM_CONTENT_BY_USER, SLIM_CONTENT_METHOD_GET,
		TBrowserPane_URL(self->fPane), url, charset, self->fPane->fContent);
		
	TURLString_Delete(url);

	target = TPageDepot_IsMapAnchorTarget(self, in_listener);
	if (err == SLIM_E_OK){
		target_pane = TBrowserWindow_FindNamedPane(self->fPane->fBrowserWindow, self->fPane, target);
		if (target_pane)
			TBrowserPane_SetLocation(target_pane, self->fPane, &req);
		else
			TBrowserPane_OpenWindow(self->fPane, target, SLIM_BRWCMD_OPEN_WINDOW_BY_ANCHOR, &req);
		TContentRequest_Finalize(&req);
	}
	/* SLIM_E_NOMEM, SLIM_E_INVAL do nothing */
}

void
TPageDepot_CalcTargetXY(TPageDepot *self, slim_pix in_element_pix, slim_int *inout_x, slim_int *inout_y)
{
	slim_int numer_w, denom_w, numer_h, denom_h, disp_w, disp_h, doc_w, doc_h;

	/* determine shrink rate */
	doc_w = doc_h = -1;
	TPageDepot_EventTargetDocSizeInfo(self, in_element_pix, &doc_w, &doc_h, &disp_w, &disp_h);
	if (disp_w == 0 || disp_h == 0) {
		*inout_x = 0;
		*inout_y = 0;
		return;
	}

	if (doc_w > 0){
		numer_w = disp_w;
		denom_w = doc_w;
	}else{
		numer_w = denom_w = 1;
	}
	if (doc_h > 0){
		numer_h = disp_h;
		denom_h = doc_h;
	}else{
		numer_h = denom_h = 1;
	}

	if (numer_w != denom_w)
		*inout_x = slim_www_adjust_coord2(*inout_x, denom_w, numer_w);
	if (numer_h != denom_h)
		*inout_y = slim_www_adjust_coord2(*inout_y, denom_h, numer_h);
	if (TBrowserPane_MagNumer(self->fPane) != TBrowserPane_MagDenom(self->fPane)){
		*inout_x = slim_www_adjust_coord2(*inout_x,
			TBrowserPane_MagDenom(self->fPane), TBrowserPane_MagNumer(self->fPane));
		*inout_y = slim_www_adjust_coord2(*inout_y,
			TBrowserPane_MagDenom(self->fPane), TBrowserPane_MagNumer(self->fPane));
	}
}

slim_bool
TPageDepot_MakeIsMapAnchorString(TPageDepot *self, slim_pix in_listener_pix,
	TPageEventListener_IsMapAnchor *in_listener, slim_int in_x, slim_int in_y,
	TString *out_str)
{
	slim_int evt_flag, x, y, url_len;
	slim_pix target_pix, element_pix;
	TPageEventTarget *event_target;
	TPageEventListener_SrcAnchor *src_anchor_listener;
	TURLString url;
	TString str;
	TStringFormatCookie cookie;
	slim_bool ok;

	*out_str = slim_nil;
	
	SLIM_ASSERT(in_listener->fSrcAnchorListenerPix != slim_pix_nil);
	src_anchor_listener = TPageDepot_LocateItem(self, in_listener->fSrcAnchorListenerPix);
	url = src_anchor_listener->fURL;
	TPageDepot_UnlocateItem(self, in_listener->fSrcAnchorListenerPix);
	if (url == slim_nil)
		return slim_true;

	target_pix = TPageDepot_ParentItem(self, in_listener->fSrcAnchorListenerPix);
	event_target = TPageDepot_LocateItem(self, target_pix);
	evt_flag = event_target->fEventTargetFlag;
	TPageDepot_UnlocateItem(self, target_pix);
	if ((evt_flag & SLIM_EVT_MASK_ANCHOR) == SLIM_FLAG_NONE)
		return slim_true;

	url_len = TURLString_Length(url);
	str = String_NewSS(TURLString_Lock(url), url_len);
	TURLString_Unlock(url);
	if (str == slim_nil)
		return slim_false;

	target_pix = TPageDepot_ParentItem(self, in_listener_pix);
	event_target = TPageDepot_LocateItem(self, target_pix);
	element_pix = event_target->fEditorElement;
	TPageDepot_UnlocateItem(self, target_pix);
	x = in_x; y = in_y;
	TPageDepot_CalcTargetXY(self, element_pix, &x, &y);
	TString_ContinueFormat(str, &cookie, url_len);
	ok = TString_FormatChar(str, &cookie, SLIM_C('?'));
	ok = ok && TString_FormatInt(str, &cookie, x);
	ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
	ok = ok && TString_FormatInt(str, &cookie, y);
	TString_EndFormat(str, &cookie);
	if (!ok) {
		TString_Delete(str);
		return slim_false;
	}
	*out_str = str;
	return slim_true;
}

slim_int
PageDepot_GetPseudo(slim_int in_flag)
{
	slim_int pseudo;

	pseudo = SLIM_CSS_PSEUDO_NONE;
	if (in_flag & SLIM_PAGEEVENT_TARGET_LINK)
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
	else if (in_flag & SLIM_PAGEEVENT_TARGET_VISITED)
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
	if (in_flag & SLIM_PAGEEVENT_TARGET_HOVER)
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_hover);
	if (in_flag & SLIM_PAGEEVENT_TARGET_ACTIVE)
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_active);
	if (in_flag & SLIM_PAGEEVENT_TARGET_FOCUS)
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_focus);
	return pseudo;
}

slim_bool
TPageDepot_HandleObserveState_Prepare(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
									  slim_pix in_listener_pix, TPageEventListener_ObserveState *in_listener,
									  TRect *out_bound_rect, slim_int *out_pseudo, slim_bool *out_update_now,
									  slim_int in_event_type)
{
	slim_int flag;
	slim_bool is_button, replace_style;

	if (!TPageDepot_FocusTargetInvalRect(self, in_target_pix, (TPageFocusTarget *)in_target, out_bound_rect))
		TRect_SetXYWH(out_bound_rect, 0, 0, 0, 0);

	flag = in_target->fEventTargetFlag;
	is_button = (flag & SLIM_PAGEEVENT_TARGET_BUTTON);
	*out_pseudo = SLIM_CSS_PSEUDO_NONE;
	*out_update_now = slim_false;
	switch (in_event_type){
	case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
		if (is_button) {
			flag |= SLIM_PAGEEVENT_TARGET_BUTTON_PUSHED;
			*out_update_now = slim_true;
		}
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
		if (is_button) {
			flag &= ~SLIM_PAGEEVENT_TARGET_BUTTON_PUSHED;
			*out_update_now = slim_true;
		}
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEOVER:
		flag |= SLIM_PAGEEVENT_TARGET_HOVER;
		*out_update_now = slim_true;
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEOUT:
		flag &= ~SLIM_PAGEEVENT_TARGET_HOVER;
		if (is_button) {
			if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_BUTTON_PUSHED) {
				flag &= ~SLIM_PAGEEVENT_TARGET_BUTTON_PUSHED;
				*out_update_now = slim_true;
			}
		} else {
			*out_update_now = slim_true;
		}
		break;
	case SLIM_PAGEEVENT_TYPEID_FOCUS:
		flag |= SLIM_PAGEEVENT_TARGET_FOCUS;
		*out_update_now = !TRect_IsEmpty(out_bound_rect);
		break;
	case SLIM_PAGEEVENT_TYPEID_BLUR:
		flag &= ~(SLIM_PAGEEVENT_TARGET_FOCUS|SLIM_PAGEEVENT_TARGET_ACTIVE);
		*out_update_now = !TRect_IsEmpty(out_bound_rect);
		break;
	case SLIM_PAGEEVENT_TYPEID_ACTIVATE:
		flag |= SLIM_PAGEEVENT_TARGET_ACTIVE;
		*out_update_now = slim_true;
		break;
	}

	if (in_target->fEventTargetFlag != flag){
		in_target->fEventTargetFlag = flag;
		replace_style = slim_true;
	}else{
		replace_style = slim_false;
	}
	if (!replace_style)
		return slim_false;
	if (!in_listener->fStyle)
		return slim_true;
	*out_pseudo = PageDepot_GetPseudo(flag);
	return slim_true;
}

void
TPageDepot_HandleObserveState_ReplaceStyle(TPageDepot *self, slim_pix in_outline_pix, slim_pix in_element_pix,
										   TElementStyle *in_style, TRect *in_bound_rect, slim_bool in_update_now)
{
	TPageEditor *editor;
	editor = TPageDepot_PageEditor(self);

	if (in_element_pix && in_style){
		TPageEditor_ReplaceStyle(editor, in_outline_pix, in_element_pix, in_style, slim_false /* do not update now */);
	}
	if (in_update_now) {
		TRect_Offset(in_bound_rect, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
		TBrowserPane_AWSInvalRect(self->fPane, in_bound_rect);
		TBrowserPane_AWSUpdatePane(self->fPane);
	}
}

void
TPageDepot_HandleObserveState(TPageDepot *self, TPageEventTarget *in_target,
	TPageEventListener_ObserveState *in_listener, slim_int in_pseudo, slim_int in_event_type)
{
	slim_word decor;
	TElementStyle empty_style, style, empty_style_without_focus, style_without_focus;
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init, style_init_without_focus;
	slim_int pseudo_without_focus;
	TPageEventTarget *target;
	slim_pix style_pix, element_pix, outline_pix, saved_outline_pix = slim_pix_nil;
	TPageEditor *editor;
	TPageOutlineTraverse trav;
	slim_int dir;
	TOutlineItem* outline_item;
	TPageOutline *outline;
	TPageMaker *pagemaker;
	TEditorItem_Element *element;
	slim_bool no_focus_pseudo = slim_true, is_equal = slim_true, need_focus_check = slim_false;

	SLIM_INT_UNINITIALIZE(pseudo_without_focus);

	style_class = &self->fElementStyleClass;
	editor = TPageDepot_PageEditor(self);
	outline = TPageDepot_PageOutline(self);
	pagemaker = &self->fPane->fPageMakerStore.uPageMaker;
	
	/* update event taret element style */
	style_pix = in_listener->fStyle;
	element_pix = in_target->fEditorElement;
	if (style_pix && TCSSParser_ContainPseudo(&self->fCSSParser, style_pix, SLIM_TKID_CSSPD_focus))
		no_focus_pseudo = slim_false;
	if ((in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS) &&
		(in_target->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED)) &&
		(in_event_type != SLIM_PAGEEVENT_TYPEID_FOCUS)) {
		need_focus_check = slim_true;
		pseudo_without_focus = in_pseudo & ~(1<<SLIM_TKID_CSSPD_focus);
	}
	dir = SLIM_DOWN;
	TPageOutlineTraverse_Initialize(&trav, in_target->fCommon.fOutlinePix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, outline, &outline_pix, &dir);
	outline_pix = in_target->fCommon.fOutlinePix;
	while (element_pix) { /* outline pix is exist, but element pix may be nil */
		if (dir == SLIM_DOWN) {
			TElementStyle_Initialize(&empty_style, style_class);
			TElementStyle_Initialize(&style, style_class);
			if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_ANON))
				goto exit;
			ElementStyle_Init_SetPseudo(&style_init, in_pseudo);
			outline_item = TPageOutline_LockItem(outline, outline_pix);
			SLIM_ASSERT(pagemaker->fClass != slim_nil);
			if ((TOutlineItem_IsHTMLElement(outline_item)
#ifdef SLIM_CONFIG_USE_WML
				|| TOutlineItem_IsWMLElement(outline_item)
#endif
#ifdef SLIM_CONFIG_USE_FEED
				|| TOutlineItem_IsMetaElement(outline_item)
#endif
				) && pagemaker->fClass->fInitStyleProc) {
				pagemaker->fClass->fInitStyleProc(pagemaker, outline_pix, outline_item, &style_init);
			} else {
				TPageDepot_SetCSSStyle(self, &style_init, style_pix);
			}
			if (!ElementStyle_EndInit(&style_init)) {
				goto exit2;
			}
			if (need_focus_check) {
				/* initialize another style without :focus pseudo class */
				TElementStyle_Initialize(&empty_style_without_focus, style_class);
				TElementStyle_Initialize(&style_without_focus, style_class);
				if (!ElementStyle_StartInit(&style_init_without_focus, style_class, &style_without_focus, &empty_style_without_focus, SLIM_STYLE_TYPE_ANON))
					goto exit3;
				ElementStyle_Init_SetPseudo(&style_init_without_focus, pseudo_without_focus);
				if ((TOutlineItem_IsHTMLElement(outline_item)
#ifdef SLIM_CONFIG_USE_WML
					|| TOutlineItem_IsWMLElement(outline_item)
#endif
#ifdef SLIM_CONFIG_USE_FEED
					|| TOutlineItem_IsMetaElement(outline_item)
#endif
					) && pagemaker->fClass->fInitStyleProc) {
					pagemaker->fClass->fInitStyleProc(pagemaker, outline_pix, outline_item, &style_init_without_focus);
				} else {
					TPageDepot_SetCSSStyle(self, &style_init_without_focus, style_pix);
				}
				if (!ElementStyle_EndInit(&style_init_without_focus)) {
					goto exit3;
				}
			}
			if ((in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS) &&
				(in_target->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED))) {
				if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR) {
					if (self->fPane->fFocusedEventTarget != slim_pix_nil) {
						target = TPageDepot_LocateItem(self, self->fPane->fFocusedEventTarget);
						if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
							TPageDepot_UnlocateItem(self, self->fPane->fFocusedEventTarget);
							goto exit3;
						}
						TPageDepot_UnlocateItem(self, self->fPane->fFocusedEventTarget);
					}
				}
				if (!no_focus_pseudo && is_equal) {
					/* save the most ancestral node replaced by different style */
					element = TPageEditor_LocateItem(editor, element_pix);
					if (need_focus_check) {
						/* compare current style without :focus with new style */
						is_equal = self->fClass->fStyleEqualProc(&style_without_focus, &style, style_class);
					} else {
						/* compare current style with new style */
						is_equal = self->fClass->fStyleEqualProc(&element->fElementStyle, &style, style_class);
					}
					TPageEditor_UnlocateItem(editor, element_pix);
					if (!is_equal)
						saved_outline_pix = outline_pix;
				}
				if (no_focus_pseudo || is_equal) {
					decor = SLIM_STYLE_TEXTDECOR_FOCUSED | SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED;
				} else {
					decor = SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED;
				}
				if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_ANON))
					goto exit3;
				ElementStyle_Init_SetBitFlag(&style_init, SLIM_STYLE_NAME_X_TEXT_STATE, SLIM_FLAG_NONE, decor);
				if (!ElementStyle_EndInit(&style_init)) {
					goto exit3;
				}
			}
			TPageDepot_HandleObserveState_ReplaceStyle(self, outline_pix, element_pix, &style, slim_nil, slim_false);
exit3:
			if (need_focus_check) {
				TElementStyle_Tidy(&empty_style_without_focus, style_class);
				TElementStyle_Tidy(&style_without_focus, style_class);
			}
exit2:
			TPageOutline_UnlockItem(outline, outline_pix);
exit:
			TElementStyle_Tidy(&empty_style, style_class);
			TElementStyle_Tidy(&style, style_class);
		} else if (outline_pix == saved_outline_pix) {
			is_equal = slim_true;
			saved_outline_pix = slim_pix_nil;
		}

		if (!(self->fClass->fFlag & SLIM_DEPOT_ENABLE_DYNPSEUDOCLASS)) {
			break;
		} else {
next:
			if (!(in_target->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED)))
				break;
			TPageOutlineTraverse_Next(&trav, outline, &outline_pix, &dir);
			if (TPageOutlineTraverse_Visited(&trav, in_target->fCommon.fOutlinePix, SLIM_UP))
				break;
			if (TPageOutline_ItemTypeID(outline, outline_pix) != SLIM_OUTLINE_TYPEID_ELEMENT)
				goto next;
			outline_item = TPageOutline_LocateItem(outline, outline_pix);
			element_pix = outline_item->uElement.fEditorElement;
			if (TOutlineItem_IsHTMLElement(outline_item)) {
				style_pix = ((THTMLBox_Element*)outline_item)->fStyle;
			} else {
				TPageOutline_UnlocateItem(outline, outline_pix);
				break;
			}
			TPageOutline_UnlocateItem(outline, outline_pix);
			no_focus_pseudo = slim_false;
		}
	}
}

void
TPageDepot_HandleEvent_ObserveState(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
									slim_pix in_listener_pix, TPageEventListener_ObserveState *in_listener,
									TPageEvent *in_event)
{
	TPageEditor *editor;
	TRect r;
	slim_int pseudo;
	slim_bool update_now;

	editor = TPageDepot_PageEditor(self);
	update_now = slim_false;
	
	if(!TPageDepot_HandleObserveState_Prepare(self, in_target_pix, in_target, in_listener_pix, in_listener,
											  &r, &pseudo, &update_now,
											  in_event->u.Object.fEventType->fID))
		return;
	TPageDepot_HandleObserveState(self, in_target, in_listener, pseudo, in_event->u.Object.fEventType->fID);
	if (update_now) {
		TRect_Offset(&r, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
		TBrowserPane_AWSInvalRect(self->fPane, &r);
		TBrowserPane_AWSUpdatePane(self->fPane);
	}
}

static void
TPageDepot_HandleEvent_Script(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
							  slim_pix in_listener_pix, TPageEventListener *in_listener, slim_pix in_event_pix,
							  TPageEvent *in_event)
{
	TPageDepot_NewPageThread_Event(self, in_target, in_listener_pix, in_listener, in_event_pix, in_event);
}

static void
TPageDepot_HandleEvent_CallBack(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
								slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener,
								TPageEvent *in_event)
{
	(*in_listener->fHandleProc)(self, in_listener_pix, in_listener, in_event);
}

#define TPageDepot_HandleEvent_Radio(self, target_pix, target, listener_pix, listener, event) (TPageDepot_SetRadioChecked((self),(listener)->fPageInput))
#define TPageDepot_HandleEvent_Checkbox(self, target_pix, target, listener_pix, listener, event) (TPageDepot_SetCheckboxChecked((self),(listener)->fPageInput))
#define TPageDepot_HandleEvent_Marquee(self, target_pix, target, listener_pix, listener, event) (TPageDepot_StartMarquee((self),(listener)->fPageMarquee,SLIM_PAGEMARQUEE_REASON_MOUSEDOWN))

/* API */

static void
TPageDepot_TidyScriptListener(TPageDepot *self, slim_pix in_pix, TPageEventListener_Script *in_listener)
{
	SLIM_ASSERT((in_listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT) ||
		(in_listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_DOM));
	if (in_listener->fScript)
		TString_Delete(in_listener->fScript);
	in_listener->fScript = slim_nil;
#ifdef SLIM_CONFIG_LOOM
	if (in_listener->fFunction)
		DOMUtil_GCUnlockEventListenerObj(TPageDepot_Browser(self), in_listener);
#endif /* end SLIM_CONFIG_LOOM */
	in_listener->fFunction = slim_nil;
}

void
TPageDepot_TidyEventListener(TPageDepot *self, slim_pix in_pix, TPageEventListener *in_listener)
{
	if (in_listener->uObject.fAcceptEventTypeName) {
		SLIM_ASSERT(in_listener->uObject.fAcceptEventType == SLIM_PAGEEVENT_TYPEID_USER);
		TFixedString_Delete(in_listener->uObject.fAcceptEventTypeName);
		in_listener->uObject.fAcceptEventTypeName = slim_nil;
	}
	switch (in_listener->uObject.fEventListenerType){
	case SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR:
		if (in_listener->uSrcAnchor.fURL)
			TURLString_Delete(in_listener->uSrcAnchor.fURL);
		if (in_listener->uSrcAnchor.fTarget)
			TFixedString_Delete(in_listener->uSrcAnchor.fTarget);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR:
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP:
		if (in_listener->uUseMap.fName)
			TFixedString_Delete(in_listener->uUseMap.fName);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_LABEL:
		if (in_listener->uLabel.fName)
			TFixedString_Delete(in_listener->uLabel.fName);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT:
	case SLIM_PAGEEVENT_LISTENER_TYPE_DOM:
		TPageDepot_TidyScriptListener(self, in_pix, &in_listener->uScript);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK:
		if( in_listener->uCallBack.fTidyProc )
			in_listener->uCallBack.fTidyProc( &in_listener->uCallBack );
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE:
		if (!TPageDepot_IsInvalidCSSStyle(self, in_listener->uObserveState.fStyle)) {
			TCSSDict_ReduceLookupEntry(&self->fCSSParser.fDict, in_listener->uObserveState.fStyle);
			in_listener->uObserveState.fStyle = slim_pix_nil;
		}
		break;
	default:
		break;
	}
}

void
TPageDepot_TidyEventTargetList(TPageDepot *self)
{
	slim_pix pix, listener_pix;
	TPageEventListener *listener;

	pix = TPageDepot_FirstChild(self, self->fEventTargetList);
	while (pix){
		listener_pix = TPageDepot_FirstChild(self, pix);
		while (listener_pix){
			listener = TPageDepot_LockItem(self, listener_pix);
			TPageDepot_TidyEventListener(self, listener_pix, listener);
			TPageDepot_UnlockItem(self, listener_pix);
			listener_pix = TPageDepot_NextItem(self, listener_pix);
		}
		pix = TPageDepot_NextItem(self, pix);
	}
}

slim_pix
TPageDepot_NewEventTarget(TPageDepot *self, slim_pix in_element_pix, slim_pix in_outline_pix, slim_int in_flag)
{
	TPageOutline *outline;
	TOutlineItem_Element *item, *item2;
	TPageEventTarget *evt, *evt2;
	slim_int i, offset;
	slim_pix pix;
	slim_bool update;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventTarget));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	evt = TPageDepot_LocateItem(self, pix);
	evt->fCommon.fType = SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET;
	evt->fCommon.fOutlinePix = in_outline_pix;
	evt->fEventTargetFlag = in_flag;
	evt->fEditorElement = in_element_pix;
	evt->fAccessKey = 0; /* A, AREA, BUTTON, INPUT, LABEL, LEGEND, TEXTAREA */
	evt->fTabIndex = 0; /* A, AREA, BUTTON, INPUT, OBJECT, SELECT, TEXTAREA */
	TRect_SetXYWH(&evt->fBoundRect, 0, 0, 0, 0);
	evt->fLeft = 0;
	evt->fBaseline = 0;
	for (i = 0; i < SLIM_EVT_DIRECTIONS; i++)
		evt->fNeighbor[i] = slim_pix_nil;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fEventTargetList, pix);

	offset = self->fPane->fPageLayout.fTrackingFocusOffset;
	if (offset >= 0 && !(in_flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE)) {
		outline = TPageDepot_PageOutline(self);
		item = TPageOutline_LocateItem(outline, in_outline_pix);
		if (item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && !(item->fType->fVariantFlag & SLIM_OUTLINE_VARIANT_IMPLICIT) &&
			item->fInputOffset >= 0) {
			if (item->fInputOffset <= offset) {
				self->fPane->fPageLayout.fTrackingFocusTarget = pix;
				if (item->fInputOffset == offset)
					self->fPane->fPageLayout.fTrackingFocusOffset = -1;
			} else if (item->fInputOffset > offset) {
				if (self->fPane->fPageLayout.fTrackingFocusTarget == slim_pix_nil) {
					update = slim_true;
				} else {
					evt2 = TPageDepot_LocateItem(self, self->fPane->fPageLayout.fTrackingFocusTarget);
					item2 = TPageOutline_LocateItem(outline, evt2->fCommon.fOutlinePix);
					update = (offset - item2->fInputOffset > item->fInputOffset - offset);
					TPageOutline_UnlocateItem(outline, evt2->fCommon.fOutlinePix);
					TPageDepot_UnlocateItem(self, self->fPane->fPageLayout.fTrackingFocusTarget);
				}
				if (update)
					self->fPane->fPageLayout.fTrackingFocusTarget = pix;
				if (item->fInputOffset == offset)
					self->fPane->fPageLayout.fTrackingFocusOffset = -1;
			}
		}
		TPageOutline_UnlocateItem(outline, in_outline_pix);
	}

	return pix;
}

void
TPageDepot_DeleteEventTarget(TPageDepot *self, slim_pix in_event_target_pix)
{
	slim_pix listener_pix;
	TPageEventTarget *evt, *prev_evt, *next_evt;
	TPageEventListener *listener;
	slim_bool removeareainstance;
	slim_pix area_instance_pix, next_pix;
	TPageEventTarget *area_evt;
	slim_pix ele_pix;

	TPageDepot_SyncEventTargetRectOne(self, in_event_target_pix);
	evt = TPageDepot_LocateItem(self, in_event_target_pix);
	if (evt->fNeighbor[SLIM_EVT_PREV] != slim_pix_nil) {
		prev_evt = TPageDepot_LocateItem(self, evt->fNeighbor[SLIM_EVT_PREV]);
		SLIM_ASSERT(prev_evt->fNeighbor[SLIM_EVT_NEXT] == in_event_target_pix);
		prev_evt->fNeighbor[SLIM_EVT_NEXT] = evt->fNeighbor[SLIM_EVT_NEXT];
		TPageDepot_UnlocateItem(self, evt->fNeighbor[SLIM_EVT_PREV]);
	}
	if (evt->fNeighbor[SLIM_EVT_NEXT] != slim_pix_nil) {
		next_evt = TPageDepot_LocateItem(self, evt->fNeighbor[SLIM_EVT_NEXT]);
		SLIM_ASSERT(next_evt->fNeighbor[SLIM_EVT_PREV] == in_event_target_pix);
		next_evt->fNeighbor[SLIM_EVT_PREV] = evt->fNeighbor[SLIM_EVT_PREV];
		TPageDepot_UnlocateItem(self, evt->fNeighbor[SLIM_EVT_NEXT]);
	}
	if (TBrowserPane_BrowserPref(self->fPane)->fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST) {
		if (evt->fNeighbor[SLIM_EVT_PREV_ALT] != slim_pix_nil) {
			prev_evt = TPageDepot_LocateItem(self, evt->fNeighbor[SLIM_EVT_PREV_ALT]);
			SLIM_ASSERT(prev_evt->fNeighbor[SLIM_EVT_NEXT_ALT] == in_event_target_pix);
			prev_evt->fNeighbor[SLIM_EVT_NEXT_ALT] = evt->fNeighbor[SLIM_EVT_NEXT_ALT];
			TPageDepot_UnlocateItem(self, evt->fNeighbor[SLIM_EVT_PREV_ALT]);
		}
		if (evt->fNeighbor[SLIM_EVT_NEXT_ALT] != slim_pix_nil) {
			next_evt = TPageDepot_LocateItem(self, evt->fNeighbor[SLIM_EVT_NEXT_ALT]);
			SLIM_ASSERT(next_evt->fNeighbor[SLIM_EVT_PREV_ALT] == in_event_target_pix);
			next_evt->fNeighbor[SLIM_EVT_PREV_ALT] = evt->fNeighbor[SLIM_EVT_PREV_ALT];
			TPageDepot_UnlocateItem(self, evt->fNeighbor[SLIM_EVT_NEXT_ALT]);
		}
	}
	removeareainstance = ((evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR) == SLIM_PAGEEVENT_TARGET_MAPANCHOR);
	ele_pix = evt->fEditorElement;
	TPageDepot_UnlocateItem(self, in_event_target_pix);

	if (removeareainstance) {
		area_instance_pix = TPageDepot_FirstChild(self, self->fEventTargetList);
		while (area_instance_pix != slim_pix_nil) {
			next_pix = TPageDepot_NextItem(self, area_instance_pix);
			if (area_instance_pix == in_event_target_pix) {
				area_instance_pix = next_pix;
				continue;
			}
			area_evt = TPageDepot_LocateItem(self, area_instance_pix);
			if (!(area_evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE)) {
				TPageDepot_UnlocateItem(self, area_instance_pix);
				area_instance_pix = next_pix;
				continue;
			}
			evt = TPageDepot_LocateItem(self, in_event_target_pix);
			if (evt->fEditorElement != area_evt->fEditorElement) {
				TPageDepot_UnlocateItem(self, in_event_target_pix);
				TPageDepot_UnlocateItem(self, area_instance_pix);
				area_instance_pix = next_pix;
				continue;
			}
			TPageDepot_UnlocateItem(self, in_event_target_pix);
			TPageDepot_UnlocateItem(self, area_instance_pix);
			
			TPageDepot_DeleteEventTarget(self, area_instance_pix);
			area_instance_pix = next_pix;
		}
		TpageDepot_DeleteMapAreaByElement(self, ele_pix);
	}

	if (self->fPane->fFocusedEventTarget == in_event_target_pix) {
		self->fPane->fFocusedEventTarget = slim_pix_nil;
	}
	if (self->fPane->fLastFocusedEventTarget == in_event_target_pix) {
		self->fPane->fLastFocusedEventTarget = slim_pix_nil;
	}
	if (self->fPane->fPageLayout.fTrackingFocusTarget == in_event_target_pix) {
		self->fPane->fPageLayout.fTrackingFocusTarget = slim_pix_nil;
	}
	if (self->fPane->fBackupFocusedTarget == in_event_target_pix) {
		self->fPane->fBackupFocusedTarget = slim_pix_nil;
	}
	if (self->fPane->fAutofocusTarget == in_event_target_pix) {
		self->fPane->fAutofocusTarget = slim_pix_nil;
	}
	if (self->fHeadTabbableEventTarget == in_event_target_pix) {
		self->fHeadTabbableEventTarget = slim_pix_nil;
		self->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
	}
	if (self->fTailTabbableEventTarget == in_event_target_pix) {
		self->fTailTabbableEventTarget = slim_pix_nil;
		self->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
	}
	if (self->fAltHeadTabbableEventTarget == in_event_target_pix) {
		self->fAltHeadTabbableEventTarget = slim_pix_nil;
		self->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
	}
	if (self->fAltTailTabbableEventTarget == in_event_target_pix) {
		self->fAltTailTabbableEventTarget = slim_pix_nil;
		self->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
	}

	listener_pix = TPageDepot_FirstChild(self, in_event_target_pix);
	while (listener_pix) {
		listener = TPageDepot_LockItem(self, listener_pix);
		TPageDepot_TidyEventListener(self, listener_pix, listener);
		TPageDepot_UnlockItem(self, listener_pix);
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
	TPageDepot_RemoveItem(self, in_event_target_pix);
}

void
TPageDepot_AppendEventListener(TPageDepot *self, slim_pix in_event_target_pix, slim_pix in_listener_pix)
{
	TPageEventTarget *event_target;
	TPageEventListener *listener;

	TPageDepot_ChainChildLast(self, in_event_target_pix, in_listener_pix);

	event_target = TPageDepot_LocateItem(self, in_event_target_pix);
	SLIM_ASSERT(event_target->fCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET);
	listener = TPageDepot_LocateItem(self, in_listener_pix);
	if(TPageDepot_CheckFlag(self, SLIM_DEPOT_DISABLE_USERACTION)){
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
	}
	if (!(event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_TABSTOP)){
		if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_TABSTOP){
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		}
	}
	if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_USECAPTURE)
		self->fFlag |= SLIM_DEPOT_USECAPTURE_LISTENER_APPENDED;
	TPageDepot_UnlocateItem(self, in_listener_pix);
	TPageDepot_UnlocateItem(self, in_event_target_pix);
}

slim_bool
TPageDepot_AddAreaInstanceByUsemap(TPageDepot *self, slim_pix in_usemap_target_pix, slim_pix in_named_map_pix)
{
	slim_pix pix, named_map_pix, event_target_pix, element_pix;
	slim_pix focused_element_pix, last_focused_element_pix, backup_focused_element_pix;
	slim_pix head_tabbable_element_pix, tail_tabbable_element_pix;
	slim_pix alt_head_tabbable_element_pix, alt_tail_tabbable_element_pix;
	TPageEventTarget *event_target;
	slim_bool br, href;
	TPageEventListener_UseMap *listener;
	TPageMapArea *area;
	TPageEditor *editor;
	TEditorItem_Element *editor_item;
	slim_int tabindex, accesskey, evt_flag;
	slim_pix outline_pix;
	slim_pix next_pix = slim_pix_nil;
	slim_pix prev_map_pix = slim_pix_nil;
	slim_bool found = slim_false;

	editor = TPageDepot_PageEditor(self);

	focused_element_pix = last_focused_element_pix = backup_focused_element_pix = slim_pix_nil;
	head_tabbable_element_pix = tail_tabbable_element_pix = slim_pix_nil;
	alt_head_tabbable_element_pix = alt_tail_tabbable_element_pix = slim_pix_nil;

	named_map_pix = slim_pix_nil;
	do {
		pix = TPageDepot_FindEventListenerByType(self, in_usemap_target_pix,
												 next_pix, SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP);
		if (pix == slim_pix_nil)
			return slim_true;
		next_pix = TPageDepot_NextItem(self, pix);
		prev_map_pix = slim_pix_nil;
		listener = TPageDepot_LocateItem(self, pix);
		if (in_named_map_pix == slim_pix_nil) {
			named_map_pix = TPageDepot_FindEachNamedMapFS(self, listener->fName, prev_map_pix);
			if (named_map_pix != slim_pix_nil)
				found = slim_true;
		} else {
			while (!found) {
				named_map_pix = TPageDepot_FindEachNamedMapFS(self, listener->fName, prev_map_pix);
				if (named_map_pix == slim_pix_nil)
					break;
				if (named_map_pix == in_named_map_pix)
					found = slim_true;
				else
					prev_map_pix = named_map_pix;
			}
		}
		TPageDepot_UnlocateItem(self, pix);
	} while (!found && next_pix != slim_pix_nil);
	if (named_map_pix == slim_pix_nil) {
		return slim_true;
	}

	event_target = TPageDepot_LocateItem(self, in_usemap_target_pix);
	TPageDepot_UnlocateItem(self, in_usemap_target_pix);
	for (;;) {
		pix = TPageDepot_PrevItem(self, in_usemap_target_pix);
		if (pix == slim_pix_nil)
			break;
		event_target = TPageDepot_LocateItem(self, pix);
		br = ((event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) == 0);
		if (br) {
			TPageDepot_UnlocateItem(self, pix);
			break;
		}
		if (self->fPane->fFocusedEventTarget == pix) {
			focused_element_pix = event_target->fEditorElement;
			self->fPane->fFocusedEventTarget = slim_pix_nil;
		}
		if (self->fPane->fLastFocusedEventTarget == pix) {
			last_focused_element_pix = event_target->fEditorElement;
			self->fPane->fLastFocusedEventTarget = slim_pix_nil;
		}
		if (self->fPane->fBackupFocusedTarget == pix) {
			backup_focused_element_pix = event_target->fEditorElement;
			self->fPane->fBackupFocusedTarget = slim_pix_nil;
		}
		if (self->fHeadTabbableEventTarget == pix) {
			head_tabbable_element_pix = event_target->fEditorElement;
			self->fHeadTabbableEventTarget = slim_pix_nil;
		}
		if (self->fTailTabbableEventTarget == pix) {
			tail_tabbable_element_pix = event_target->fEditorElement;
			self->fTailTabbableEventTarget = slim_pix_nil;
		}
		if (self->fAltHeadTabbableEventTarget == pix) {
			alt_head_tabbable_element_pix = event_target->fEditorElement;
			self->fAltHeadTabbableEventTarget = slim_pix_nil;
		}
		if (self->fAltTailTabbableEventTarget == pix) {
			alt_tail_tabbable_element_pix = event_target->fEditorElement;
			self->fAltTailTabbableEventTarget = slim_pix_nil;
		}
		TPageDepot_UnlocateItem(self, pix);
		TPageDepot_RemoveItem(self, pix);
	}

	pix = TPageDepot_FirstChild(self, named_map_pix);
	while (pix != slim_pix_nil) {
		area = TPageDepot_LocateItem(self, pix);
		element_pix = area->fEditorElement;
		href = area->fHref;
		TPageDepot_UnlocateItem(self, pix);
		editor_item = TPageEditor_LocateItem(editor, element_pix);
		event_target_pix = editor_item->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);

		if (event_target_pix != slim_pix_nil) {
			event_target = TPageDepot_LocateItem(self, event_target_pix);
			tabindex = event_target->fTabIndex;
			accesskey = event_target->fAccessKey;
			outline_pix = event_target->fCommon.fOutlinePix;
			TPageDepot_UnlocateItem(self, event_target_pix);

			evt_flag = SLIM_PAGEEVENT_TARGET_AREAINSTANCE;
			if (!href) {
				evt_flag |= SLIM_PAGEEVENT_TARGET_DISABLED;
			}
			if (TPageDepot_CheckFlag(self, SLIM_DEPOT_DISABLE_USERACTION)) {
				evt_flag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
			}
			event_target_pix = TPageDepot_NewEventTarget(self, element_pix, outline_pix, evt_flag);
			if (event_target_pix == slim_pix_nil)
				return slim_false;
			TPageDepot_ChainChildBefore(self, self->fEventTargetList, in_usemap_target_pix, event_target_pix);

			event_target = TPageDepot_LocateItem(self, event_target_pix);
			event_target->fTabIndex = tabindex;
			event_target->fAccessKey = accesskey;
			TPageDepot_UnlocateItem(self, event_target_pix);
			if (element_pix == focused_element_pix)
				self->fPane->fFocusedEventTarget = event_target_pix;
			if (element_pix == last_focused_element_pix)
				self->fPane->fLastFocusedEventTarget = event_target_pix;
			if (element_pix == backup_focused_element_pix)
				self->fPane->fBackupFocusedTarget = event_target_pix;
			if (element_pix == head_tabbable_element_pix)
				self->fHeadTabbableEventTarget = event_target_pix;
			if (element_pix == tail_tabbable_element_pix)
				self->fTailTabbableEventTarget = event_target_pix;
			if (element_pix == alt_head_tabbable_element_pix)
				self->fAltHeadTabbableEventTarget = event_target_pix;
			if (element_pix == alt_tail_tabbable_element_pix)
				self->fAltTailTabbableEventTarget = event_target_pix;
		}
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageDepot_AddAreaInstanceByNamedMap(TPageDepot *self, slim_pix in_named_map_pix)
{
	TPageEventTarget *event_target;
	slim_pix event_target_pix;
	slim_bool ok = slim_true;
	event_target_pix = TPageDepot_FirstChild(self, self->fEventTargetList);
	while (event_target_pix != slim_pix_nil) {
		event_target = TPageDepot_LockItem(self, event_target_pix);
		if ((event_target->fEventTargetFlag & SLIM_EVT_MASK_USEMAP) == SLIM_PAGEEVENT_TARGET_USEMAP) {
			ok = TPageDepot_AddAreaInstanceByUsemap(self, event_target_pix, in_named_map_pix);
		}
		TPageDepot_UnlockItem(self, event_target_pix);
		if (!ok)
			break;
		event_target_pix = TPageDepot_NextItem(self, event_target_pix);
	}
	return ok;
}

static void
TPageDepot_CalcAreaRect(TPageDepot *self, TPageMapArea *in_area, TRect *out_r)
{
	TRect r;
	slim_int i, x, y, min_x, min_y, max_x, max_y, radius;

	SLIM_ASSERT(in_area->fType != SLIM_PAGENAMEDMAP_AREA_DEFAULT);

	TRect_SetXYWH(&r, 0, 0, 0, 0);
	switch (in_area->fType) {
	case SLIM_PAGENAMEDMAP_AREA_CIRCLE:
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			radius = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[2]);
			r.fX = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[0]) - radius;
			r.fY = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[1]) - radius;
			r.fWidth = r.fHeight = radius * 2;
		} else {
			TRect_SetXYWH(&r,
				in_area->fCoords[0] - in_area->fCoords[2], in_area->fCoords[1] - in_area->fCoords[2],
				in_area->fCoords[2] * 2, in_area->fCoords[2] * 2);
		}
		break;
	case SLIM_PAGENAMEDMAP_AREA_POLY:
		SLIM_ASSERT((SLIM_POSITIVE_MOD(in_area->fCoordsLen, 2) == 0) && (in_area->fCoordsLen >= 6));
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			min_x = max_x = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[0]);
			min_y = max_y = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[1]);
		} else {
			min_x = max_x = in_area->fCoords[0];
			min_y = max_y = in_area->fCoords[1];
		}
		for (i = 2; i < in_area->fCoordsLen; i+=2) {
			if (TBrowserPane_NeedAdjustMag(self->fPane)) {
				x = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[i]);
				y = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[i+1]);
			} else {
				x = in_area->fCoords[i];
				y = in_area->fCoords[i+1];
			}
			if (min_x > x)
				min_x = x;
			if (max_x < x)
				max_x = x;
			if (min_y > y)
				min_y = y;
			if (max_y < y)
				max_y = y;
		}
		TRect_SetXYXY(&r, min_x, min_y, max_x, max_y);
		break;
	default:	/* SLIM_PAGENAMEDMAP_AREA_RECT */
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			r.fX = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[0]);
			r.fY = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[1]);
			r.fWidth = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[2]) - r.fX;
			r.fHeight = TBrowserPane_MagToExternal(self->fPane, in_area->fCoords[3]) - r.fY;
		} else {
			TRect_SetXYXY(&r, in_area->fCoords[0], in_area->fCoords[1], in_area->fCoords[2], in_area->fCoords[3]);
		}
		break;
	}
	TRect_SetRect(out_r, &r);
}

static void
TPageDepot_UpdateAreaInstanceRect(TPageDepot *self, slim_pix in_usemap_target_pix, TRect *in_usemap_r)
{
	TPageEventTarget *event_target;
	TPageEventListener_UseMap *listener;
	TPageMapArea *area;
	TRect r;
	slim_int doc_w, doc_h, disp_w, disp_h;
	slim_int numer_w, denom_w, numer_h, denom_h;
	slim_pix pix, element_pix, named_map_pix, map_area_pix;

	pix = TPageDepot_FindEventListenerByType(self, in_usemap_target_pix,
		slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP);
	if (pix == slim_pix_nil)
		return;
	listener = TPageDepot_LocateItem(self, pix);
	if (listener->fMap == slim_pix_nil) {
		listener->fMap = TPageDepot_FindNamedMapFS(self, listener->fName);	/* cache searched map */
	}
	named_map_pix = listener->fMap;
	TPageDepot_UnlocateItem(self, pix);
	if (named_map_pix == slim_pix_nil)
		return;	/* no map */

	event_target = TPageDepot_LocateItem(self, in_usemap_target_pix);
	element_pix = event_target->fEditorElement;
	TRect_SetRect(&event_target->fBoundRect, in_usemap_r);
	event_target->fLeft = in_usemap_r->fX;
	event_target->fBaseline = in_usemap_r->fY + event_target->fBoundRect.fHeight;	/* Ugh!: */
	TPageDepot_UnlocateItem(self, in_usemap_target_pix);

	/* determine shrink rate */
	doc_w = -1; doc_h = -1;
	TPageDepot_EventTargetDocSizeInfo(self, element_pix, &doc_w, &doc_h, &disp_w, &disp_h);
	if (doc_w > 0) {
		numer_w = disp_w;
		denom_w = doc_w;
	} else {
		numer_w = denom_w = 1;
	}
	if (doc_h > 0) {
		numer_h = disp_h;
		denom_h = doc_h;
	} else {
		numer_h = denom_h = 1;
	}

	pix = in_usemap_target_pix;
	map_area_pix = TPageDepot_LastChild(self, named_map_pix);
	while (map_area_pix != slim_pix_nil) {
		pix = TPageDepot_PrevItem(self, pix);
		if (pix == slim_pix_nil)
			break;
		event_target = TPageDepot_LocateItem(self, pix);
		if ((event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) == SLIM_FLAG_NONE) {
			TPageDepot_UnlocateItem(self, pix);
			break;
		}
		area = TPageDepot_LocateItem(self, map_area_pix);
		if (area->fType == SLIM_PAGENAMEDMAP_AREA_DEFAULT) {
			TRect_SetRect(&event_target->fBoundRect, in_usemap_r);
		} else {
			TPageDepot_CalcAreaRect(self, area, &r);
			if (numer_w != denom_w) {
				r.fX = slim_www_adjust_coord2(r.fX, numer_w, denom_w);
				if (r.fWidth != 0) {
					r.fWidth = slim_www_adjust_coord2(r.fWidth, numer_w, denom_w);
					if (r.fWidth == 0)
						r.fWidth = 1;
				}
			}
			if (numer_h != denom_h) {
				r.fY = slim_www_adjust_coord2(r.fY, numer_h, denom_h);
				if (r.fHeight != 0) {
					r.fHeight = slim_www_adjust_coord2(r.fHeight, numer_h, denom_h);
					if (r.fHeight == 0)
						r.fHeight = 1;
				}
			}
			TRect_Offset(&r, in_usemap_r->fX, in_usemap_r->fY);
			TRect_SetRect(&event_target->fBoundRect, &r);
		}
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		if (TRect_IsEmpty(&event_target->fBoundRect)) {
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
			event_target->fLeft = 0;
			event_target->fBaseline = 0;
		} else {
			event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
			event_target->fLeft = event_target->fBoundRect.fX;
			event_target->fBaseline = event_target->fBoundRect.fY + event_target->fBoundRect.fHeight;	/* Ugh!: */
		}
		TPageDepot_UnlocateItem(self, pix);
		TPageDepot_UnlocateItem(self, map_area_pix);
		map_area_pix = TPageDepot_PrevItem(self, map_area_pix);
	}
}

void
TPageDepot_DeleteUsemapAreaInstance(TPageDepot *self, slim_pix in_event_target_pix)
{
	slim_pix prev_pix;
	TPageEventTarget *evt, *prev_evt;
	slim_int flag, prev_flag;

	evt = TPageDepot_LocateItem(self, in_event_target_pix);
	flag = evt->fEventTargetFlag;
	TPageDepot_UnlocateItem(self, in_event_target_pix);

	if (flag & SLIM_PAGEEVENT_TARGET_USEMAP) {
		for (;;) {
			prev_pix = TPageDepot_PrevItem(self, in_event_target_pix);
			if (prev_pix == slim_pix_nil)
				break;
			prev_evt = TPageDepot_LocateItem(self, prev_pix);
			prev_flag = prev_evt->fEventTargetFlag;
			TPageDepot_UnlocateItem(self, prev_pix);
			if (!(prev_flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE))
				break;
			TPageDepot_DeleteEventTarget(self, prev_pix);
		}
	}
}

void
TPageDepot_InvalidateUsemapAreaInstance(TPageDepot *self, slim_pix in_event_target_pix)
{
	slim_pix pix;
	TPageEventTarget *evt;
	slim_int flag;
	slim_bool hit;

	evt = TPageDepot_LocateItem(self, in_event_target_pix);
	flag = evt->fEventTargetFlag;
	TPageDepot_UnlocateItem(self, in_event_target_pix);

	if (!(flag & SLIM_PAGEEVENT_TARGET_USEMAP))
		return;
	pix = TPageDepot_PrevItem(self, in_event_target_pix);
	while (pix != slim_pix_nil) {
		evt = TPageDepot_LocateItem(self, pix);
		hit = (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE);
		if (hit) {
			evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INVALIDATED;
		}
		TPageDepot_UnlocateItem(self, pix);
		if (!hit)
			break;
		pix = TPageDepot_PrevItem(self, pix);
	}
}

void
TPageDepot_ChainEVT(TPageDepot *self, slim_pix in_prev, slim_pix in_next, slim_pix in_cur, TPageEventTarget *in_evt, slim_bool in_alt)
{
	TPageEventTarget *evt;
	slim_int prev, next;

	prev = in_alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
	next = in_alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
	in_evt->fNeighbor[prev] = in_prev;
	if(in_prev){
		evt = TPageDepot_LocateItem(self, in_prev);
		evt->fNeighbor[next] = in_cur;
		TPageDepot_UnlocateItem(self, in_prev);
	}
	in_evt->fNeighbor[next] = in_next;
	if(in_next){
		evt = TPageDepot_LocateItem(self, in_next);
		evt->fNeighbor[prev] = in_cur;
		TPageDepot_UnlocateItem(self, in_next);
	}
}

slim_bool
TPageDepot_UnchainEVT(TPageDepot *self, TPageEventTargetList *in_list, slim_pix in_pix, TPageEventTarget *in_evt, slim_bool in_alt)
{
	TPageEventTarget *neighbor;
	slim_int prev, next;

	if(!in_list->fHead || !in_list->fTail)
		return (in_list->fHead == in_list->fTail);
	prev = in_alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;
	next = in_alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT;
	if(in_list->fHead == in_pix){
		if(in_list->fTail == in_pix){
			in_list->fHead = slim_pix_nil;
			in_list->fTail = slim_pix_nil;
		}else{
			if(!in_evt->fNeighbor[next])
				return slim_false;
			in_list->fHead = in_evt->fNeighbor[next];
		}
	}else if(in_list->fTail == in_pix){
		if(!in_evt->fNeighbor[prev])
			return slim_false;
		in_list->fTail = in_evt->fNeighbor[prev];
	}

	if(in_evt->fNeighbor[prev]){
		neighbor = TPageDepot_LocateItem(self, in_evt->fNeighbor[prev]);
		neighbor->fNeighbor[next] = in_evt->fNeighbor[next];
		TPageDepot_UnlocateItem(self, in_evt->fNeighbor[prev]);
	}
	if(in_evt->fNeighbor[next]){
		neighbor = TPageDepot_LocateItem(self, in_evt->fNeighbor[next]);
		neighbor->fNeighbor[prev] = in_evt->fNeighbor[prev];
		TPageDepot_UnlocateItem(self, in_evt->fNeighbor[next]);
	}
	in_evt->fNeighbor[prev] = in_evt->fNeighbor[next] = slim_pix_nil;
	return slim_true;
}

slim_bool
TPageDepot_AppendEVT(TPageDepot *self, TPageEventTargetList *in_list, slim_pix in_pix, TPageEventTarget *in_evt, slim_bool in_head, slim_bool in_alt)
{
	slim_pix prev, next;
	if(!in_list->fHead){
		if(in_list->fTail)
			return slim_false;
		in_list->fHead = in_list->fTail = in_pix;
		TPageDepot_ChainEVT(self, slim_pix_nil, slim_pix_nil, in_pix, in_evt, in_alt);
		return slim_true;
	}
	if(in_head){
		prev = slim_pix_nil;
		next = in_list->fHead;
		in_list->fHead = in_pix;
	}else{
		next = slim_pix_nil;
		prev = in_list->fTail;
		in_list->fTail = in_pix;
	}
	TPageDepot_ChainEVT(self, prev, next, in_pix, in_evt, in_alt);
	return slim_true;
}
 
slim_bool
TPageDepot_InsertEVTByTabIndex(TPageDepot *self, TPageEventTargetList *in_list, slim_pix in_pix, TPageEventTarget *in_evt)
{
	TPageEventTarget *evt;
	slim_pix pix, next, prev;
	slim_int prev_dir;
	slim_bool alt, found;

	alt = (TPageDepot_BrowserPref(self)->fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE)
		? slim_false : slim_true;
	prev_dir = alt ? SLIM_EVT_PREV_ALT : SLIM_EVT_PREV;

	if(!in_list->fHead){
		if(in_list->fTail)
			return slim_false;
		in_list->fHead = in_list->fTail = in_pix;
		in_evt->fNeighbor[prev_dir] =
			in_evt->fNeighbor[alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT] = slim_pix_nil;
		return slim_true;
	}

	pix = in_list->fHead;
	evt = TPageDepot_LocateItem(self, pix);
	found = (evt->fTabIndex > in_evt->fTabIndex);
	TPageDepot_UnlocateItem(self, pix);
	if(found){
		in_list->fHead = in_pix;
		TPageDepot_ChainEVT(self, slim_pix_nil, pix, in_pix, in_evt, alt);
		return slim_true;
	}

	pix = in_list->fTail;
	evt = TPageDepot_LocateItem(self, pix);
	found = (in_evt->fTabIndex >= evt->fTabIndex);
	prev = evt->fNeighbor[prev_dir];
	TPageDepot_UnlocateItem(self, pix);
	if(found){
		in_list->fTail = in_pix;
		TPageDepot_ChainEVT(self, pix, slim_pix_nil, in_pix, in_evt, alt);
		return slim_true;
	}
	
	next = in_list->fTail;
	pix = prev;
	while(pix){
		evt = TPageDepot_LocateItem(self, pix);
		prev = evt->fNeighbor[prev_dir];
		found = (in_evt->fTabIndex >= evt->fTabIndex);
		TPageDepot_UnlocateItem(self, pix);
		if(found){
			TPageDepot_ChainEVT(self, pix, next, in_pix, in_evt, alt);
			return slim_true;
		}
		next = pix;
		pix = prev;
	}
	return slim_false;
}

slim_bool
TPageDepot_MergeEVT(TPageDepot *self, TPageEventTargetList *in_dest, TPageEventTargetList *in_src, slim_bool in_alt)
{
	slim_pix next;
	TPageEventTarget *evt;
	if(!in_src->fHead)
		return (in_src->fHead == in_src->fTail);
	if(!in_dest->fHead){
		if(in_dest->fTail)
			return slim_false;
		*in_dest = *in_src;
	}else{
		evt = TPageDepot_LocateItem(self, in_src->fHead);
		next = evt->fNeighbor[in_alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT];
		TPageDepot_ChainEVT(self, in_dest->fTail, next, in_src->fHead, evt, in_alt);
		TPageDepot_UnlocateItem(self, in_src->fHead);
		in_dest->fTail = in_src->fTail;
	}
	in_src->fHead = in_src->fTail = slim_pix_nil;
	return slim_true;
}

void
TPageDepot_SortEventTargetByDisplayedPosition(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail)
{
	slim_pix event_target_pix, head_pix, tail_pix, pix, prev_pix, pix3;
	TPageEventTarget *event_target, *event_target_2, *event_target_3;
	TRect r;
	slim_int taborder, prev, next, left, baseline;
	slim_bool br;

	taborder = TPageDepot_BrowserPref(self)->fTabOrder;
	if (taborder & SLIM_PREF_TABORDER_USE_DOCTREE) {
		prev = SLIM_EVT_PREV_ALT; next = SLIM_EVT_NEXT_ALT;
	} else {
		prev = SLIM_EVT_PREV; next = SLIM_EVT_NEXT;
	}
	event_target_pix = TPageDepot_FirstChild(self, self->fEventTargetList);
	head_pix = slim_pix_nil; tail_pix = slim_pix_nil;
	while (event_target_pix){
		event_target = TPageDepot_LocateItem(self, event_target_pix);
		if ((event_target->fEventTargetFlag & SLIM_EVT_MASK_TABSTOP)
				== SLIM_PAGEEVENT_TARGET_TABSTOP ){
			if (tail_pix){
				r = event_target->fBoundRect;
				left = event_target->fLeft;
				baseline = event_target->fBaseline;
				pix = tail_pix;
				br = slim_false;
				if (taborder & SLIM_PREF_TABORDER_USE_BASELINE) {
					while (pix){
						event_target_2 = TPageDepot_LocateItem(self, pix);
						if (baseline > event_target_2->fBaseline){
							br = slim_true;
						}else if ((baseline == event_target_2->fBaseline) && (left > event_target_2->fLeft)){
							br = slim_true;
						}
						prev_pix = event_target_2->fNeighbor[prev];
						TPageDepot_UnlocateItem(self, pix);
						if (br)
							break;
						pix = prev_pix;
					}
				} else {
					while (pix){
						event_target_2 = TPageDepot_LocateItem(self, pix);
						if (r.fY > event_target_2->fBoundRect.fY){
							br = slim_true;
						}else if ((r.fY == event_target_2->fBoundRect.fY) && (left > event_target_2->fLeft)){
							br = slim_true;
						}
						prev_pix = event_target_2->fNeighbor[prev];
						TPageDepot_UnlocateItem(self, pix);
						if (br)
							break;
						pix = prev_pix;
					}
				}
				if (br){
					event_target_2 = TPageDepot_LocateItem(self, pix);
					pix3 = event_target_2->fNeighbor[next];
					if (pix3){
						event_target_3 = TPageDepot_LocateItem(self, pix3);
						event_target->fNeighbor[next] = pix3;
						event_target->fNeighbor[prev] = pix;
						event_target_2->fNeighbor[next] = event_target_pix;
						event_target_3->fNeighbor[prev] = event_target_pix;
						TPageDepot_UnlocateItem(self, pix3);
					}else{
						event_target_2->fNeighbor[next] = event_target_pix;
						event_target->fNeighbor[prev] = pix;
						tail_pix = event_target_pix;
						event_target->fNeighbor[next] = slim_pix_nil;
					}
					TPageDepot_UnlocateItem(self, pix);
				}else{
					event_target_2 = TPageDepot_LocateItem(self, head_pix);
					event_target_2->fNeighbor[prev] = event_target_pix;
					event_target->fNeighbor[next] = head_pix;
					TPageDepot_UnlocateItem(self, head_pix);
					head_pix = event_target_pix;
					event_target->fNeighbor[prev] = slim_pix_nil;
				}
			}else{
				head_pix = event_target_pix;
				tail_pix = event_target_pix;
				event_target->fNeighbor[next] = slim_pix_nil;
				event_target->fNeighbor[prev] = slim_pix_nil;
			}
		}
		TPageDepot_UnlocateItem(self, event_target_pix);
		event_target_pix = TPageDepot_NextItem(self, event_target_pix);
	}
	if(out_head)
		*out_head = head_pix;
	if(out_tail)
		*out_tail = tail_pix;
}

struct ForeachSortEVTByDocTreePosition_Arg {
	TPageEventTargetList fList;
	TPageDepot *fDepot;
};

static slim_int
ForeachSortEVTByDocTreePosition(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TEditorItem *item = (TEditorItem *)in_item;
	TPageEventTarget *evt;
	slim_bool alt, is_tabstop, is_usemap, is_area;
	slim_pix pix;
	struct ForeachSortEVTByDocTreePosition_Arg *arg = (struct ForeachSortEVTByDocTreePosition_Arg *)in_arg;

	alt = (TPageDepot_BrowserPref(arg->fDepot)->fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE)
		? slim_false : slim_true;

	if(item->uObject.fType->fID != SLIM_EDITOR_TYPEID_ELEMENT || !item->uElement.fEventTarget)
		return SLIM_TREE_FOREACH_CONTINUE;

	evt = TPageDepot_LocateItem(arg->fDepot, item->uElement.fEventTarget);
	is_tabstop = ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABSTOP) == SLIM_PAGEEVENT_TARGET_TABSTOP);
	is_usemap = ((evt->fEventTargetFlag & SLIM_EVT_MASK_USEMAP) == SLIM_PAGEEVENT_TARGET_USEMAP);
	if(is_tabstop)
		TPageDepot_AppendEVT(arg->fDepot, &arg->fList, item->uElement.fEventTarget, evt, slim_false, alt);
	TPageDepot_UnlocateItem(arg->fDepot, item->uElement.fEventTarget);

	if(is_usemap){
		TPageEventTargetList list;
		list.fHead = list.fTail = slim_pix_nil;
		pix = TPageDepot_PrevItem(arg->fDepot, item->uElement.fEventTarget);
		while(pix){
			evt = TPageDepot_LocateItem(arg->fDepot, pix);
			is_area = (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE);
			if (is_area &&
				(evt->fEventTargetFlag & SLIM_EVT_MASK_TABSTOP) == SLIM_PAGEEVENT_TARGET_TABSTOP)
				TPageDepot_AppendEVT(arg->fDepot, &list, pix, evt, slim_true, alt);
			TPageDepot_UnlocateItem(arg->fDepot, pix);
			if(!is_area)
				break;
			pix = TPageDepot_PrevItem(arg->fDepot, pix);
		}
		if(list.fTail){
			TPageDepot_MergeEVT(arg->fDepot, &arg->fList, &list, alt);
		}
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}

void
TPageDepot_SortEventTargetByDocTreePosition(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail)
{
	slim_pix elem_pix;
	TPageEditor *editor = TPageDepot_PageEditor(self);
	struct ForeachSortEVTByDocTreePosition_Arg arg;
	
	elem_pix = TPageEditor_ElementRoot(editor);
	SLIM_ASSERT(elem_pix);
	
	arg.fList.fHead = arg.fList.fTail = slim_pix_nil;
	arg.fDepot = self;
	TPageEditor_Foreach1(editor,elem_pix, ForeachSortEVTByDocTreePosition, (slim_opaque)&arg, slim_nil);
	if(out_head)
		*out_head = arg.fList.fHead;
	if(out_tail)
		*out_tail = arg.fList.fTail;
}

void
TPageDepot_SortEventTargetByTabIndex(TPageDepot *self, slim_pix *inout_head, slim_pix *inout_tail)
{
	TPageEventTargetList index, noindex;
	TPageEventTarget *evt;
	slim_pix cur, next;
	slim_bool alt;

	alt = (TPageDepot_BrowserPref(self)->fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE)
		? slim_false : slim_true;

	slim_memset(&index, 0, sizeof(TPageEventTargetList));

	cur = *inout_head;
	noindex.fHead = cur;
	noindex.fTail = *inout_tail;
	while(cur){
		evt = TPageDepot_LocateItem(self, cur);
		next = evt->fNeighbor[alt ? SLIM_EVT_NEXT_ALT : SLIM_EVT_NEXT];
		if(evt->fTabIndex > 0){
			TPageDepot_UnchainEVT(self, &noindex, cur, evt, alt);
			TPageDepot_InsertEVTByTabIndex(self, &index, cur, evt);
		}
		TPageDepot_UnlocateItem(self, cur);
		cur = next;
	}

	TPageDepot_MergeEVT(self, &index, &noindex, alt);
	*inout_head = index.fHead;
	*inout_tail = index.fTail;
}

void
TPageDepot_PrepareNeighborEventTarget(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail,
									  slim_pix *out_alt_head, slim_pix *out_alt_tail)
{
	slim_int taborder;
	slim_pix display_head_pix, display_tail_pix, doctree_head_pix, doctree_tail_pix;

	self->fFlag &= ~SLIM_DEPOT_SORT_EVENTTARGET;
	if (self->fClass->fPrepareNeighborEventTarget) {
		(*self->fClass->fPrepareNeighborEventTarget)(self, out_head, out_tail, out_alt_head, out_alt_tail);
		return;
	}

	taborder = TPageDepot_BrowserPref(self)->fTabOrder;
	if ((taborder & (SLIM_PREF_TABORDER_USE_DOCTREE | SLIM_PREF_TABORDER_USE_DUAL_LIST))
		!= SLIM_PREF_TABORDER_USE_DOCTREE)
		TPageDepot_SortEventTargetByDisplayedPosition(self, &display_head_pix, &display_tail_pix);
	else
		display_head_pix = display_tail_pix = slim_pix_nil;
	if (taborder & (SLIM_PREF_TABORDER_USE_DOCTREE | SLIM_PREF_TABORDER_USE_DUAL_LIST)) {
		TPageDepot_SortEventTargetByDocTreePosition(self, &doctree_head_pix, &doctree_tail_pix);
		if (TPageDepot_BrowserPref(self)->fEnableTabIndex)
			TPageDepot_SortEventTargetByTabIndex(self, &doctree_head_pix, &doctree_tail_pix);
	} else {
		doctree_head_pix = doctree_tail_pix = slim_pix_nil;
	}

	if (taborder & SLIM_PREF_TABORDER_USE_DOCTREE) {
		if (out_head)
			*out_head = doctree_head_pix;
		if (out_tail)
			*out_tail = doctree_tail_pix;
		if (out_alt_head)
			*out_alt_head = display_head_pix;
		if (out_alt_tail)
			*out_alt_tail = display_tail_pix;
	} else {
		if (out_head)
			*out_head = display_head_pix;
		if (out_tail)
			*out_tail = display_tail_pix;
		if (out_alt_head)
			*out_alt_head = doctree_head_pix;
		if (out_alt_tail)
			*out_alt_tail = doctree_tail_pix;
	}
}

slim_pix
TPageDepot_FindLowestTabIndex(TPageDepot *self, slim_bool *out_viewable, TRect *out_r,
							  slim_bool in_only_one)
{
	slim_pix cur, lowest_pix = slim_pix_nil;
	slim_int lowest = SLIM_INT_MAX;
	TPageEventTarget *evt;
	slim_bool visible;

	cur = TPageDepot_FirstChild(self, self->fEventTargetList);
	while(cur){
		evt = TPageDepot_LocateItem(self, cur);
		if ((evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP){
			visible = TPageDepot_IsFocusTargetVisible(self, (TPageFocusTarget *)evt);
			if (visible && evt->fTabIndex > 0 && evt->fTabIndex < lowest){
				lowest_pix = cur;
				lowest = evt->fTabIndex;
			}
		}
		TPageDepot_UnlocateItem(self, cur);
		cur = TPageDepot_NextItem(self, cur);
	}
	if (in_only_one && lowest != 1)
		lowest_pix = slim_pix_nil;
	if (lowest_pix) {
		evt = TPageDepot_LocateItem(self, lowest_pix);
		*out_viewable = TPageDepot_IsFocusTargetViewable(self, lowest_pix, (TPageFocusTarget *)evt, 0, 0, out_r);
		TPageDepot_UnlocateItem(self, lowest_pix);
	}
	return lowest_pix;
}

slim_int
TPageDepot_SyncEventTargetRectX(TPageDepot *self, slim_pix in_event_target_pix, TPageEventTarget *in_event_target)
{
	TCollectElementRectArg arg;
	slim_int err;
	slim_bool pos_fixed, tabstop, usemap, incl_self;

	err = SLIM_E_NOTFOUND;
	pos_fixed = slim_false;

	tabstop = ((in_event_target->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_TABSTOP|SLIM_PAGEEVENT_TARGET_AREAINSTANCE)) == SLIM_PAGEEVENT_TARGET_TABSTOP);
	usemap = ((in_event_target->fEventTargetFlag & SLIM_EVT_MASK_USEMAP) == SLIM_PAGEEVENT_TARGET_USEMAP);

	in_event_target->fNeighbor[SLIM_EVT_PREV] = in_event_target->fNeighbor[SLIM_EVT_NEXT] =
	in_event_target->fNeighbor[SLIM_EVT_PREV_ALT] = in_event_target->fNeighbor[SLIM_EVT_NEXT_ALT] = slim_pix_nil;

	if (tabstop || usemap) {
		incl_self = ((in_event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INCLUDESELF) != 0);
		TCollectElementRectArg_Initialize(&arg, SLIM_EDITOR_COLEMRARG_FOR_FOCUS);
		err = TPageEditor_CollectElementRectX(TPageDepot_PageEditor(self), in_event_target->fEditorElement, incl_self, &arg);
		SLIM_ASSERT(err != SLIM_E_NOMEM); /* because we don't set arg.fRegion. */
		if (err == SLIM_E_OK) {
			pos_fixed = (arg.fFlag & SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS);
			if (tabstop) {
				if (TRect_IsEmpty(&arg.fRect))
					in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
				else
					in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
				if (arg.fFlag & SLIM_EDITOR_COLEMRARG_HAS_IMAGE) {
					in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_HASIMAGE;
					if (arg.fFlag & SLIM_EDITOR_COLEMRARG_FOR_EXTEND)
						in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT;
					else
						in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT;
				} else {
					in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_HASIMAGE;
					in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT;
				}
				if (arg.fFlag & SLIM_EDITOR_COLEMRARG_HAS_INPUT)
					in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_HASINPUT;
				else
					in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_HASINPUT;
				if (arg.fFlag & SLIM_EDITOR_COLEMRARG_HAS_IFRAME)
					in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_HASIFRAME;
				else
					in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_HASIFRAME;
				if (arg.fFlag & SLIM_EDITOR_COLEMRARG_HAS_EMBED)
					in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_HASEMBED;
				else
					in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_HASEMBED;
			}
			if (usemap) {
				SLIM_ASSERT(!tabstop);
				TPageDepot_UpdateAreaInstanceRect(self, in_event_target_pix, &arg.fRect);
			} else {
				SLIM_ASSERT(tabstop);
				in_event_target->fBoundRect = arg.fRect;
				in_event_target->fLeft = arg.fFirstLineLeft;
				if (in_event_target->fLeft == SLIM_INT_MIN)
					in_event_target->fLeft = 0;
				in_event_target->fBaseline = arg.fTopBaseline;
			}
		}
	}
	if (pos_fixed)
		in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_FIXED_POSITION;
	else
		in_event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_FIXED_POSITION;
	if (err == SLIM_E_WOULDBLOCK)
		in_event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP;
	return err;
}

slim_bool
TPageDepot_SyncEventTargetRectOne(TPageDepot *self, slim_pix in_event_target_pix)
{
	TPageEventTarget *event_target;
	slim_pix event_target_pix;
	slim_int err;

	if ((self->fFlag & SLIM_DEPOT_RECALC_EVENTTARGET) == SLIM_FLAG_NONE)
		return slim_true;

	/* update event target rect and flag */
	/* e.g. SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP flag may be cleared */

	event_target_pix = in_event_target_pix;
	event_target = TPageDepot_LocateItem(self, event_target_pix);
	while (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
		TPageDepot_UnlocateItem(self, event_target_pix);
		event_target_pix = TPageDepot_NextItem(self, event_target_pix);
		if (event_target_pix == slim_pix_nil) {
			SLIM_ASSERT(slim_false);
			return slim_true;
		}
		event_target = TPageDepot_LocateItem(self, event_target_pix);
	}
	err = TPageDepot_SyncEventTargetRectX(self, event_target_pix, event_target);
	TPageDepot_UnlocateItem(self, event_target_pix);
	if (err == SLIM_E_WOULDBLOCK)
		return slim_false;
	return slim_true;
}

void
TPageDepot_SyncEventTargetRect(TPageDepot *self)
{
	TPageEventTarget *event_target;
	slim_int err;
	slim_pix event_target_pix;
	slim_bool complete = slim_true;

	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return;

	
	if (self->fFlag & SLIM_DEPOT_RECALC_EVENTTARGET) {
		event_target_pix = TPageDepot_FirstChild(self, self->fEventTargetList);
		while (event_target_pix != slim_pix_nil) {
			event_target = TPageDepot_LocateItem(self, event_target_pix);
			err = TPageDepot_SyncEventTargetRectX(self, event_target_pix, event_target);
			TPageDepot_UnlocateItem(self, event_target_pix);
			if (err == SLIM_E_WOULDBLOCK)
				complete = slim_false;
			event_target_pix = TPageDepot_NextItem(self, event_target_pix);
		}
		if (complete)
			self->fFlag &= ~SLIM_DEPOT_WAIT_EVENTTARGET_FORMATTED;
		else
			self->fFlag |= SLIM_DEPOT_WAIT_EVENTTARGET_FORMATTED;
		self->fFlag &= ~SLIM_DEPOT_RECALC_EVENTTARGET;
		self->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
	}
	if (self->fFlag & SLIM_DEPOT_SORT_EVENTTARGET) {
		TPageDepot_PrepareNeighborEventTarget(self,
			&self->fHeadTabbableEventTarget, &self->fTailTabbableEventTarget,
			&self->fAltHeadTabbableEventTarget, &self->fAltTailTabbableEventTarget);
		self->fFlag &= ~SLIM_DEPOT_SORT_EVENTTARGET;
	}
}

void
TPageDepot_MarkEventTargetListAsDirty(TPageDepot *self)
{
	TPageLayout *layout;
	TPageEventTarget *event_target;
	TRect old_target_r, view_r;
	slim_pix tracking_target_pix;
	slim_bool track_focus;

	self->fFlag |= SLIM_DEPOT_RECALC_EVENTTARGET;

	/* synchronize flag and bound rect of the tracking event target */
	layout = &self->fPane->fPageLayout;
	tracking_target_pix = layout->fTrackingFocusTarget;
	if (layout->fTrackingFocusOffset < 0 && tracking_target_pix != slim_pix_nil) {
		event_target = TPageDepot_LocateItem(self, tracking_target_pix);
		if (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_TABSTOP) {
			TRect_SetRect(&old_target_r, &event_target->fBoundRect);
			if (TPageDepot_SyncEventTargetRectOne(self, tracking_target_pix)) {
				if (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP) {
					track_focus = slim_false;
				} else if (self->fPane->fFocusedEventTarget == slim_pix_nil) {
					track_focus = slim_true;
				} else {
					SLIM_ASSERT(self->fPane->fFocusedEventTarget == tracking_target_pix);
					SLIM_ASSERT(!TRect_IsEmpty(&old_target_r));
					TPageLayout_ContentRect(layout, &view_r);
					TRect_Offset(&view_r, layout->fDisplayLeft, layout->fDisplayTop);
					track_focus = TRect_IsRectIn(&view_r, &old_target_r);
				}
				if (track_focus) {
					TPageDepot_SyncEventTargetRectOne(self, tracking_target_pix);
				} else {
					TPageLayout_TrackingTarget(layout, -1, -1, -1);
				}
			}
		}
		TPageDepot_UnlocateItem(self, tracking_target_pix);
	}
}

slim_bool
TPageDepot_EventTargetBoundRect(TPageDepot *self, TPageEventTarget *in_target, TRect *out_r)
{
	TCollectElementRectArg arg;
	slim_int err;

	if (self->fFlag & (SLIM_DEPOT_RECALC_EVENTTARGET|SLIM_DEPOT_WAIT_EVENTTARGET_FORMATTED)) {
		/* evt->fBoundRect may have incorrect value */
		TCollectElementRectArg_Initialize(&arg, SLIM_EDITOR_COLEMRARG_FOR_FOCUS);
		/*
		 * TPageEditor_CollectElementRectX doesn't return SLIM_E_NOMEM
		 * because we don't set arg.fRegion.
		 */
		err = TPageEditor_CollectElementRectX(TPageDepot_PageEditor(self), in_target->fEditorElement,
			(in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INCLUDESELF), &arg);
		TRect_SetRect(out_r, &arg.fRect);
		return (err != SLIM_E_WOULDBLOCK && !TRect_IsEmpty(&arg.fRect));
	} else {
		TRect_SetRect(out_r, &in_target->fBoundRect);
		return !(in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP);
	}
}

void
TPageDepot_AutoSetFocus(TPageDepot *self)
{
	slim_pix first_target, prev_target;
	TRect r;
	TPageEventTarget *event_target;
	slim_int index;
	slim_bool viewable = slim_false, tabindex;

	tabindex = (TBrowserPane_IsTabIndexEnabled(self->fPane) &&
		(TPageDepot_BrowserPref(self)->fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE));
	first_target = slim_pix_nil;
	prev_target = self->fPane->fFocusedEventTarget;
	if (!prev_target)
		prev_target = self->fPane->fLastFocusedEventTarget;
	if (tabindex) {
		if (prev_target) {
			event_target = TPageDepot_LocateItem(self, prev_target);
			if (event_target->fTabIndex > 0)
				first_target = TPageDepot_FindNeighborEventTarget(self, prev_target, SLIM_EVT_NEXT, 0, 0, &viewable, &r);
			TPageDepot_UnlocateItem(self, prev_target);
			if (first_target) {
				event_target = TPageDepot_LocateItem(self, first_target);
				index = event_target->fTabIndex;
				TPageDepot_UnlocateItem(self, first_target);
				if (index == 0)
					first_target = slim_pix_nil;
			}
		} else {
			first_target = TPageDepot_FindLowestTabIndex(self, &viewable, &r, slim_false);
		}
	}
	if (!first_target || !viewable)
		first_target = TPageDepot_FindNeighborEventTarget(self, slim_pix_nil, SLIM_EVT_NEXT, 0, 0, &viewable, &r);
	if (first_target && viewable) {
		if (self->fPane->fBrowserWindow->fFocusedPane == self->fPane) {
			TBrowserWindow_SetFocus(self->fPane->fBrowserWindow, self->fPane, first_target);
		} else {
			if (self->fPane->fFocusedEventTarget && self->fPane->fFocusedEventTarget != first_target) {
				if (self->fPane->fPageLayout.fTrackingFocusTarget == self->fPane->fFocusedEventTarget)
					self->fPane->fPageLayout.fTrackingFocusTarget = slim_pix_nil;
				self->fPane->fLastFocusedEventTarget = self->fPane->fFocusedEventTarget;
			}
			self->fPane->fFocusedEventTarget = first_target;
		}
	}
}

static void
TPageDepot_DetermineOffsetRange(TPageDepot *self, slim_pix in_pix, slim_int *out_from, slim_int *out_to)
{
	TPageOutline *outline;
	TOutlineItem_Element *item;
	TPageOutlineTraverse trav;
	slim_int off, dir;
	slim_pix pix;

	outline = TPageDepot_PageOutline(self);
	item = TPageOutline_LocateItem(outline, in_pix);
	if (item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && !(item->fType->fVariantFlag & SLIM_OUTLINE_VARIANT_IMPLICIT))
		off = item->fInputOffset;
	else
		off = -1;
	TPageOutline_UnlocateItem(outline, in_pix);

	if (off >= 0) {
		*out_from = *out_to = off;
		return;
	}

	*out_from = *out_to = -1;
	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	while (pix != slim_pix_nil) {
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_UP)
			continue;
		item = TPageOutline_LocateItem(outline, pix);
		if (item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && !(item->fType->fVariantFlag & SLIM_OUTLINE_VARIANT_IMPLICIT))
			*out_to = item->fInputOffset;
		TPageOutline_UnlocateItem(outline, pix);
		if (*out_to >= 0)
			break;
	}
	if (*out_to < 0 && (self->fPane->fPaneFlag & SLIM_PANE_NETDOCCHAIN_DONE))
		*out_to = outline->fContentLen;

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
	while (pix != slim_pix_nil) {
		TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
		if (dir == SLIM_UP)
			continue;
		item = TPageOutline_LocateItem(outline, pix);
		if (item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && !(item->fType->fVariantFlag & SLIM_OUTLINE_VARIANT_IMPLICIT))
			*out_from = item->fInputOffset;
		TPageOutline_UnlocateItem(outline, pix);
		if (*out_from >= 0)
			break;
	}
	if (*out_from < 0 && *out_to >= 0)
		*out_from = 0;
}

void
TPageDepot_FocusedEventTargetOffset(TPageDepot *self, slim_pix in_target_pix,
									slim_int *out_target_from, slim_int *out_target_to,
									slim_int *out_img_from, slim_int *out_img_to)
{
	TPageEventTarget *evt;
	slim_int flag;
	slim_pix evt_pix, outline_pix;

	*out_target_from = *out_target_to = -1;
	*out_img_from = *out_img_to = -1;

	if (in_target_pix == slim_pix_nil)
		return;
	evt = TPageDepot_LocateItem(self, in_target_pix);
	outline_pix = evt->fCommon.fOutlinePix;
	flag = evt->fEventTargetFlag;
	TPageDepot_UnlocateItem(self, in_target_pix);

	SLIM_ASSERT(outline_pix != slim_pix_nil);
	TPageDepot_DetermineOffsetRange(self, outline_pix, out_target_from, out_target_to);

	evt_pix = in_target_pix;
	while (flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
		evt_pix = TPageDepot_NextItem(self, evt_pix);
		if (evt_pix == slim_pix_nil)
			break;
		evt = TPageDepot_LocateItem(self, evt_pix);
		outline_pix = evt->fCommon.fOutlinePix;
		flag = evt->fEventTargetFlag;
		TPageDepot_UnlocateItem(self, evt_pix);
	}
	if (evt_pix == in_target_pix || evt_pix == slim_pix_nil
		|| (flag & SLIM_PAGEEVENT_TARGET_USEMAP) == SLIM_FLAG_NONE)
		return;
	SLIM_ASSERT(outline_pix != slim_pix_nil);
	TPageDepot_DetermineOffsetRange(self, outline_pix, out_img_from, out_img_to);
}

slim_int
TPageDepot_GetFocusIndex(TPageDepot *self)
{
	slim_int n;
	slim_pix focus, pix;
	TBrowserPane *pane;

	n = -1;
	pane = self->fPane;
	focus = pane->fFocusedEventTarget;
	if (focus) {
		n = 0;
		pix = TPageDepot_FirstChild(self, self->fEventTargetList);
		while (pix) {
			if (pix == focus)
				break;
			pix = TPageDepot_NextItem(self, pix);
			n++;
		}
		if (pix == slim_pix_nil)
			n = -1;
	}
	return n;
}

slim_pix
TPageDepot_FindEventTargetByIndex(TPageDepot *self, slim_int in_n)
{
	slim_pix pix, found;
	slim_int n;

	found = slim_pix_nil;
	pix = TPageDepot_FirstChild(self, self->fEventTargetList);
	n = 0;
	while (pix){
		if (n == in_n) {
			found = pix;
		}
		if (found)
			break;
		pix = TPageDepot_NextItem(self, pix);
		n++;
	}
	return found;
}

void
TPageDepot_SetPendingFocus(TPageDepot *self)
{
	slim_pix target_pix, old_target_pix;
	TPageFocusTarget *target;
	TRect r;

	old_target_pix = self->fPane->fFocusedEventTarget;

	if (self->fPane->fAutofocusTarget == slim_pix_nil && TBrowserPane_AutoSetFocus(self->fPane)) {
		/* auto blur */
		TPageDepot_AutoClearFocus(self);
	}

	if (self->fPane->fFocusedEventTarget) {
		/* there is already an event target that must be focused by user. */
		self->fPane->fPageLayout.fPendingFocusIndex = -1;
		goto finish;
	}

	target_pix = slim_pix_nil;
	if (self->fPane->fAutofocusTarget != slim_pix_nil) {
		slim_pix pix = target_pix = self->fPane->fAutofocusTarget;
		target = TPageDepot_LocateItem(self, pix);
		if (target->uEventTarget.fEventTargetFlag & SLIM_PAGEEVENT_TARGET_DISABLED)
			target_pix = slim_pix_nil;
		TPageDepot_UnlocateItem(self, pix);
	} else {
		if (self->fPane->fPageLayout.fTrackingFocusTarget != slim_pix_nil) {
			target_pix = self->fPane->fPageLayout.fTrackingFocusTarget;
		} else if (self->fPane->fPageLayout.fPendingFocusIndex >= 0) {
			target_pix = TPageDepot_FindEventTargetByIndex(self, self->fPane->fPageLayout.fPendingFocusIndex);
		}
		if (TBrowserPane_AutoSetFocus(self->fPane) && target_pix != slim_pix_nil) {
			slim_pix pix = target_pix;
			target = TPageDepot_LocateItem(self, pix);
			if(!TPageDepot_IsFocusTargetViewable(self, pix, target, 0, 0, &r))
				target_pix = slim_pix_nil;
			TPageDepot_UnlocateItem(self, pix);
		}
		self->fPane->fPageLayout.fTrackingFocusOffset = -1;
		self->fPane->fPageLayout.fPendingFocusIndex = -1;
	}
	if (target_pix){
		if (TBrowserPane_IsAllowedToFocusTo(self->fPane->fBrowserWindow->fFocusedPane, self->fPane)) {
			if (self->fPane->fAutofocusTarget != slim_pix_nil) {
				TBrowserWindow_SetFocusX(self->fPane->fBrowserWindow, self->fPane, target_pix, 0, 0,
					SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL|SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT);
			} else {
				TBrowserWindow_SetFocus(self->fPane->fBrowserWindow, self->fPane, target_pix);
			}
		} else {
			if (self->fPane->fFocusedEventTarget && self->fPane->fFocusedEventTarget != target_pix)
				self->fPane->fLastFocusedEventTarget = self->fPane->fFocusedEventTarget;
			self->fPane->fFocusedEventTarget = target_pix;
		}
		goto finish;
	}

	if (TBrowserPane_AutoSetFocus(self->fPane) &&
	    self->fPane->fFocusedEventTarget == slim_pix_nil){
		if (self->fClass->fAutoSetFocus)
			(*self->fClass->fAutoSetFocus)(self);
		else
			TPageDepot_AutoSetFocus(self);
	}

finish:
	if (self->fPane->fFocusedEventTarget != old_target_pix) {
		TPageDepot_Browser(self)->fBrowserFlag |= SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
	}
}

slim_bool
TPageDepot_AutoClearFocus(TPageDepot *self)
{
	TPageFocusTarget *ft;
	TRect r;
	slim_bool viewable = slim_false;

	if (self->fPane->fFocusedEventTarget == slim_pix_nil)
		return slim_true;

	ft = TPageDepot_LocateItem(self, self->fPane->fFocusedEventTarget);
	TPageDepot_SyncEventTargetRectOne(self, self->fPane->fFocusedEventTarget);
	SLIM_ASSERT(ft->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET);
	if ((ft->uEventTarget.fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP) {
		viewable = TPageDepot_IsFocusTargetViewable(self, self->fPane->fFocusedEventTarget, ft, 0, 0, &r);
	}
	TPageDepot_UnlocateItem(self, self->fPane->fFocusedEventTarget);
	if (viewable)
		return slim_false;

	if (self->fPane->fBrowserWindow->fFocusedPane == self->fPane) {
		TBrowserWindow_SetFocus(self->fPane->fBrowserWindow, self->fPane, slim_pix_nil);
	} else {
		self->fPane->fLastFocusedEventTarget = self->fPane->fFocusedEventTarget;
		self->fPane->fFocusedEventTarget = slim_pix_nil;
	}
	return slim_true;
}

void
TPageDepot_TrackFocusTarget(TPageDepot *self)
{
	slim_pix target_pix;

	target_pix = self->fPane->fPageLayout.fTrackingFocusTarget;
	if (target_pix == slim_pix_nil)
		return;

	self->fPane->fPageLayout.fTrackingFocusOffset = -1;

	if (self->fPane->fBrowserWindow->fFocusedPane == self->fPane) {
		TBrowserWindow_SetFocus(self->fPane->fBrowserWindow, self->fPane, target_pix);
	} else {
		if (self->fPane->fFocusedEventTarget && self->fPane->fFocusedEventTarget != target_pix)
			self->fPane->fLastFocusedEventTarget = self->fPane->fFocusedEventTarget;
		self->fPane->fFocusedEventTarget = target_pix;
	}
}

void
TPageDepot_MoveByEventTarget(TPageDepot *self, slim_pix in_pix, slim_int in_dx, slim_int in_dy)
{
	slim_pix pix;
	TPageEventTarget *target, *target2;

	if (self->fFlag & SLIM_DEPOT_RECALC_EVENTTARGET)
		return;
	target = TPageDepot_LocateItem(self, in_pix);

	if ((target->fEventTargetFlag & SLIM_EVT_MASK_TABSTOP) == SLIM_PAGEEVENT_TARGET_TABSTOP) {
		TRect_Offset(&target->fBoundRect, in_dx, in_dy);
		target->fLeft += in_dx;
		target->fBaseline += in_dy;
	}
	if ((target->fEventTargetFlag & SLIM_EVT_MASK_USEMAP) == SLIM_PAGEEVENT_TARGET_USEMAP) {
		pix = in_pix;
		for (;;){
			pix = TPageDepot_PrevItem(self, pix);
			if (pix == slim_pix_nil)
				break;
			target2 = TPageDepot_LocateItem(self, pix);
			if ((target2->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE)) {
				TRect_Offset(&target2->fBoundRect, in_dx, in_dy);
				target2->fLeft += in_dx;
				target2->fBaseline += in_dy;
				TPageDepot_UnlocateItem(self, pix);
			} else {
				TPageDepot_UnlocateItem(self, pix);
				break;
			}
		}
	}
	TPageDepot_UnlocateItem(self, in_pix);
	self->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
}

slim_pix
TPageDepot_FindNeighborEventTarget(TPageDepot *self, slim_pix in_pix, slim_int in_dir, slim_int in_dx, slim_int in_dy,
								   slim_bool *out_viewable, TRect *out_r)
{
	TRect vr;
	TPageLayout *layout;
	slim_int top, left;

	*out_viewable = slim_false;
	layout = &self->fPane->fPageLayout;
	TPageLayout_ContentRect(layout, &vr);
	TPageLayout_CalcScrolledPosition(layout, in_dx, in_dy, &left, &top);
	TRect_Offset(&vr, left, top);

	return TPageDepot_FindNeighborEventTargetX(self, in_pix, in_dir, in_dx, in_dy, &vr, out_viewable, out_r);
}

slim_pix
TPageDepot_FindNeighborEventTargetX(TPageDepot *self, slim_pix in_pix, slim_int in_dir,
									slim_int in_dx, slim_int in_dy, TRect *in_r,
									slim_bool *out_viewable, TRect *out_r)
{
	slim_pix pix, next_pix;
	TPageEventTarget *event_target;
	TRect doc_r, topleft_view_r;
	slim_bool found;

	TPageDepot_SyncEventTargetRect(self);
	*out_viewable = slim_false;
	if (in_pix){
		event_target = TPageDepot_LocateItem(self, in_pix);
		pix = event_target->fNeighbor[in_dir];
		TPageDepot_UnlocateItem(self, in_pix);
	}else{
		switch (in_dir) {
		case SLIM_EVT_NEXT:
			pix = self->fHeadTabbableEventTarget; break;
		case SLIM_EVT_PREV:
			pix = self->fTailTabbableEventTarget; break;
		case SLIM_EVT_NEXT_ALT:
			pix = self->fAltHeadTabbableEventTarget; break;
		case SLIM_EVT_PREV_ALT:
			pix = self->fAltTailTabbableEventTarget; break;
		default:
			SLIM_ASSERT(slim_false); pix = slim_pix_nil; break;
		}

		found = slim_false;
		while (pix){
			/* find the first visible TABSTOP target */
			event_target = TPageDepot_LocateItem(self, pix);
			if ((event_target->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE)
					== SLIM_PAGEEVENT_TARGET_TABSTOP){
				if (TRect_IntersectRect(in_r, &event_target->fBoundRect, slim_nil))
					found = slim_true;
			}
			next_pix = event_target->fNeighbor[in_dir];
			TPageDepot_UnlocateItem(self, pix);
			if (found)
				break;
			pix = next_pix;
		}
	}

	if (pix){
		found = slim_false;
		TRect_SetXYWH(&doc_r, 0, 0, self->fPane->fPageLayout.fDocumentWidth,
			self->fPane->fPageLayout.fDocumentHeight);
		TPageLayout_ContentRect(&self->fPane->fPageLayout, &topleft_view_r); /* for event target specified with position: fixed; */
		while (pix != slim_pix_nil) {
			event_target = TPageDepot_LocateItem(self, pix);
			next_pix = event_target->fNeighbor[in_dir];
			if (!(event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_DISABLED) &&
				TPageDepot_IsFocusTargetVisible(self, (TPageFocusTarget *)event_target) &&
				TPageDepot_FocusTargetBoxRect(self, pix, (TPageFocusTarget *)event_target, out_r)) {
				if (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FIXED_POSITION) {
					if (TRect_IntersectRect(out_r, &topleft_view_r, slim_nil))
						found = slim_true;
				} else {
					if (TRect_IntersectRect(out_r, &doc_r, slim_nil))
						found = slim_true;
				}
			}
			TPageDepot_UnlocateItem(self, pix);
			if (found) {
				*out_viewable = TPageEditor_RectIsViewable(TPageDepot_PageEditor(self), out_r, in_dx, in_dy);
				break;
			}
			pix = next_pix;
		}
	}
	return pix;
}

slim_pix
TPageDepot_FindEventListenerByType(TPageDepot *self, slim_pix in_event_target_pix, slim_pix in_from_here,
	slim_int in_type)
{
	slim_pix listener_pix;
	TPageEventListener *listener;
	slim_bool found;

	/* if in_from_here == slim_pix_nil then search from the first child */
	listener_pix = in_from_here ? in_from_here : TPageDepot_FirstChild(self, in_event_target_pix);
	found = slim_false;
	while (listener_pix != slim_pix_nil){
		listener = TPageDepot_LocateItem(self, listener_pix);
		if (listener->uObject.fEventListenerType == in_type &&
			!(listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_DISABLE))
			found = slim_true;
		TPageDepot_UnlocateItem(self, listener_pix);
		if (found)
			break;
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
	return listener_pix;
}

slim_pix
TPageDepot_FindEventListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_listener_type,
							 slim_int in_event_accept_type)
{
	slim_pix listener_pix;
	TPageEventListener *listener;

	listener_pix = TPageDepot_FirstChild(self, in_event_target_pix);
	while (listener_pix != slim_pix_nil){
		listener = TPageDepot_LocateItem(self, listener_pix);
		if (listener->uObject.fEventListenerType == in_listener_type &&
			(in_event_accept_type == listener->uObject.fAcceptEventType) &&
			!(listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_DISABLE)) {
			TPageDepot_UnlocateItem(self, listener_pix);
			break;
		}
		TPageDepot_UnlocateItem(self, listener_pix);
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
	return listener_pix;
}

slim_pix
TPageDepot_FindEventListenerEvenIfDisabled(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_listener_type,
										   slim_int in_event_accept_type)
{
	slim_pix listener_pix;
	TPageEventListener *listener;

	listener_pix = TPageDepot_FirstChild(self, in_event_target_pix);
	while (listener_pix != slim_pix_nil){
		listener = TPageDepot_LocateItem(self, listener_pix);
		if (listener->uObject.fEventListenerType == in_listener_type &&
			(in_event_accept_type == listener->uObject.fAcceptEventType)) {
			TPageDepot_UnlocateItem(self, listener_pix);
			break;
		}
		TPageDepot_UnlocateItem(self, listener_pix);
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
	return listener_pix;
}

slim_pix
TPageDepot_NewSrcAnchorListener(TPageDepot *self, TURLString in_url, TFixedString in_target)
{
	slim_pix pix;
	TPageEventListener_SrcAnchor *listener;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_SrcAnchor));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	listener = TPageDepot_LockItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("SRC");
#endif
	if (in_url) {
		listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_ACTIVATE;
		listener->fListenerFlag = SLIM_PAGELISTENER_FLAG_TABSTOP;
		listener->fURL = URLString_NewUS(in_url);
	} else {
		listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_NONE;
		listener->fListenerFlag = SLIM_FLAG_NONE;
		listener->fURL = slim_nil;
	}
	if (in_target)
		listener->fTarget = FixedString_NewFS(in_target);
	else
		listener->fTarget = in_target;
	TPageDepot_UnlockItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewOrOverrideSrcAnchorListener(TPageDepot *self, slim_pix in_event_target_pix,
										  TURLString in_url, TFixedString in_target)
{
	TPageEventListener_SrcAnchor *listener;
	slim_pix listener_pix;

	listener_pix = TPageDepot_FindEventListenerByType(self,
		in_event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR);
	if (listener_pix == slim_pix_nil) {
		listener_pix = TPageDepot_NewSrcAnchorListener(self, in_url, in_target);
		if (listener_pix == slim_pix_nil)
			return slim_pix_nil;
		TPageDepot_AppendEventListener(self, in_event_target_pix, listener_pix);
	} else {
		listener = TPageDepot_LockItem(self, listener_pix);
		if (listener->fURL)
			TURLString_Delete(listener->fURL);
		if (listener->fTarget)
			TFixedString_Delete(listener->fTarget);
		if (in_url) {
			listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_ACTIVATE;
			listener->fListenerFlag = SLIM_PAGELISTENER_FLAG_TABSTOP;
			listener->fURL = URLString_NewUS(in_url);
		} else {
			listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_NONE;
			listener->fListenerFlag = SLIM_FLAG_NONE;
			listener->fURL = slim_nil;
		}
		if (in_target)
			listener->fTarget = FixedString_NewFS(in_target);
		else
			listener->fTarget = slim_nil;
		TPageDepot_UnlockItem(self, listener_pix);
	}
	return listener_pix;
}

slim_bool
TPageDepot_SetSrcAnchorListenerTarget(TPageDepot *self, slim_pix in_listener_pix, slim_char *in_s, slim_int in_len)
{
	TFixedString target;
	TNetDoc *netdoc;
	TPageEventListener_SrcAnchor *listener;

	if (in_s) {
		target = FixedString_NewSS(in_s, in_len);
		if (!target)
			return slim_false;
	} else {
		netdoc = TPageDepot_NetDoc(self);
		target = TNetDoc_BaseTarget(netdoc);
		if (target) {
			target = FixedString_NewFS(target);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!target)
				return slim_false;
#endif
		}
	}
	listener = TPageDepot_LocateItem(self, in_listener_pix);
	if (listener->fTarget)
		TFixedString_Delete(listener->fTarget);
	listener->fTarget = target;
	TPageDepot_UnlocateItem(self, in_listener_pix);
	return slim_true;
}

slim_pix
TPageDepot_NewIsMapAnchorListener(TPageDepot *self, slim_pix in_src_anchor_listener)
{
	slim_pix pix;
	TPageEventListener_IsMapAnchor *listener;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_IsMapAnchor));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR;
	listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_ACTIVATE;
	listener->fListenerFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("ISMAP");
#endif
	listener->fSrcAnchorListenerPix = in_src_anchor_listener;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewUseMapListener(TPageDepot *self, slim_char *in_name, slim_int in_name_len)
{
	slim_pix pix;
	TPageEventListener_UseMap *listener;
	TFixedString name;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_UseMap));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	name = FixedString_NewSS(in_name, in_name_len);
	if (name == slim_nil) {
		TPageDepot_RemoveItem(self, pix);
		return slim_pix_nil;
	}
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP;
	listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_NONE;
	listener->fListenerFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("USEMAP");
#endif
	listener->fName = name;
	listener->fMap = slim_pix_nil;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewOrOverrideUseMapListener(TPageDepot *self, slim_pix in_event_target_pix, slim_char *in_name, slim_int in_name_len)
{
	slim_pix pix, ismap_pix;
	TPageEventListener_UseMap *listener;
	TFixedString name;
	TPageEventTarget *event_target;

	pix = TPageDepot_FindEventListenerByType(self, in_event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP);
	if (pix == slim_pix_nil) {
		pix = TPageDepot_NewUseMapListener(self, in_name, in_name_len);
		if (pix == slim_pix_nil)
			return slim_pix_nil;
		TPageDepot_AppendEventListener(self, in_event_target_pix, pix);
	} else {
		name = FixedString_NewSS(in_name, in_name_len);
		if (name == slim_nil)
			return slim_pix_nil;
		listener = TPageDepot_LocateItem(self, pix);
		if (listener->fName)
			TFixedString_Delete(listener->fName);
		listener->fName = name;
		listener->fMap = slim_pix_nil; /* clear cache */
		TPageDepot_UnlocateItem(self, pix);
	}
	event_target = TPageDepot_LocateItem(self, in_event_target_pix);
	event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_USEMAP;
	event_target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_INHIBITUSEMAP;
	TPageDepot_UnlocateItem(self, in_event_target_pix);
	ismap_pix = TPageDepot_FindEventListenerByType(self, in_event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR);
	if (ismap_pix != slim_pix_nil)
		TPageDepot_ChainChildBefore(self, in_event_target_pix, ismap_pix, pix);
	return pix;
}

slim_pix
TPageDepot_NewRadioListener(TPageDepot *self, slim_pix in_page_input_pix)
{
	slim_pix pix;
	TPageEventListener_Radio *listener;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_Radio));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_RADIO;
	listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_CLICK; /* this listener should be registerd before onClick */
	listener->fListenerFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("RADIO");
#endif
	listener->fPageInput = in_page_input_pix;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewCheckboxListener(TPageDepot *self, slim_pix in_page_input_pix)
{
	slim_pix pix;
	TPageEventListener_Radio *listener;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_Checkbox));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_CHECKBOX;
	listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_CLICK; /* this listener should be registerd before onClick */
	listener->fListenerFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("CHECKBOX");
#endif
	listener->fPageInput = in_page_input_pix;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewLabelListener(TPageDepot *self, slim_char *in_name, slim_int in_name_len)
{
	slim_pix pix;
	TPageEventListener_Label *listener;
	TFixedString name;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_Label));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_name_len > 0) {
		name = FixedString_NewSS(in_name, in_name_len);
		if (name == slim_nil) {
			TPageDepot_RemoveItem(self, pix);
			return slim_pix_nil;
		}
	} else {
		name = slim_nil;
	}
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_LABEL;
	listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_NONE;
	listener->fListenerFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("LABEL");
#endif
	listener->fName = name;
	listener->fControlElement = slim_pix_nil;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_ReplaceLabelListener(TPageDepot *self, slim_pix in_event_target_pix, slim_char *in_name, slim_int in_name_len)
{
	TPageEventListener_Label *listener;
	slim_pix listener_pix;
	TFixedString name;

	SLIM_ASSERT(in_event_target_pix != slim_pix_nil);

	listener_pix = TPageDepot_FindEventListenerByType(self, in_event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_LABEL);	
	if (listener_pix == slim_pix_nil) {
		listener_pix = TPageDepot_NewLabelListener(self, in_name, in_name_len);
		if (listener_pix == slim_pix_nil)
			return slim_pix_nil;
		TPageDepot_AppendEventListener(self, in_event_target_pix, listener_pix);
	} else {
		if (in_name) {
			name = FixedString_NewSS(in_name, in_name_len);
			if (name == slim_nil) {
				return slim_pix_nil;
			}
		} else {
			name = slim_nil;
		}

		listener = TPageDepot_LockItem(self, listener_pix);
		TPageDepot_TidyEventListener(self, listener_pix, (TPageEventListener *)listener);
		listener->fName = name;
		listener->fControlElement = slim_pix_nil;
		TPageDepot_UnlockItem(self, listener_pix);
	}
	return listener_pix;
}

slim_pix
TPageDepot_NewObserveStateListener(TPageDepot *self, slim_int in_accept_event, slim_pix in_style)
{
	slim_pix pix;
	TPageEventListener_ObserveState *listener;

	SLIM_ASSERT((in_accept_event & ~SLIM_PAGELISTENER_ACCEPT_MASK) == SLIM_FLAG_NONE);

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_ObserveState));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	listener = TPageDepot_LockItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE;
	listener->fAcceptEventType = in_accept_event;
	listener->fListenerFlag = SLIM_PAGELISTENER_FLAG_ACCEPT_MIX;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("OBSERVESTATE");
#endif
	listener->fStyle = in_style;
	TPageDepot_UnlockItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewOrOverrideObserveStateListener(TPageDepot *self, slim_pix in_event_target_pix,
											 slim_int in_accept_event, slim_pix in_style_pix)
{
	TPageEventListener_ObserveState *listener;
	slim_pix listener_pix;

	SLIM_ASSERT((in_accept_event & ~SLIM_PAGELISTENER_ACCEPT_MASK) == SLIM_FLAG_NONE);

	listener_pix = TPageDepot_FindEventListenerByType(self,
		in_event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE);
	if (listener_pix == slim_pix_nil) {
		listener_pix = TPageDepot_NewObserveStateListener(self, in_accept_event, in_style_pix);
		if (listener_pix == slim_pix_nil)
			return slim_pix_nil;
		TPageDepot_AppendEventListener(self, in_event_target_pix, listener_pix);
	} else {
		listener = TPageDepot_LocateItem(self, listener_pix);
		listener->fAcceptEventType = in_accept_event;
		if (!TPageDepot_IsInvalidCSSStyle(self, listener->fStyle)) {
			TCSSDict_ReduceLookupEntry(&self->fCSSParser.fDict, listener->fStyle);
		}
		listener->fStyle = in_style_pix;
		TPageDepot_UnlocateItem(self, listener_pix);
	}

	listener = TPageDepot_LocateItem(self, listener_pix);
	if (!TPageDepot_IsInvalidCSSStyle(self, listener->fStyle)) {
		TCSSDict_IncLookupEntry(&self->fCSSParser.fDict, listener->fStyle);
	}
	TPageDepot_UnlocateItem(self, listener_pix);

	return listener_pix;
}

static slim_pix
TPageDepot_NewScriptListener(TPageDepot *self, slim_int in_accept_event)
{
	slim_pix pix;
	TPageEventListener_Script *listener;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_Script));
	if (pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT;
	listener->fAcceptEventType = in_accept_event;
	listener->fListenerFlag = (slim_short)SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("SCRIPT");
#endif
	listener->fScript = slim_nil;
	listener->fFunction = (slim_opaque)slim_nil;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

void
TPageDepot_OverrideScriptListener(TPageDepot *self, slim_pix in_pix, slim_opaque in_function)
{
	TPageEventListener_Script *listener;
	slim_pix event_target_pix;
	TPageEventTarget *event_target;

	listener = TPageDepot_LockItem(self, in_pix);
	SLIM_ASSERT((listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT) ||
		(listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_DOM));
	TPageDepot_TidyScriptListener(self, in_pix, listener);
	listener->fListenerFlag |= SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION;
	/* CAUTION: in_function is always a function object or slim_nil */
	listener->fListenerFlag &= ~(SLIM_PAGELISTENER_FLAG_INITIAL_LISTENER|SLIM_PAGELISTENER_FLAG_DISABLE);
	listener->fFunction = in_function;
	if (in_function) {
		event_target_pix = TPageDepot_ParentItem(self, in_pix);
		event_target = TPageDepot_LocateItem(self, event_target_pix);
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_SCRIPT_APPENDED;
		TPageDepot_UnlocateItem(self, event_target_pix);
	}
	TPageDepot_UnlockItem(self, in_pix);
}

slim_pix
TPageDepot_ReplaceScriptListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event,
								 slim_opaque in_function, slim_char *in_value, slim_int in_value_len)
{
	return TPageDepot_ReplaceScriptListenerX(self, in_event_target_pix, in_accept_event, in_function, slim_true, in_value, in_value_len);
}

slim_pix
TPageDepot_ReplaceScriptListenerX(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event,
								  slim_opaque in_function, slim_bool in_is_func, slim_char *in_value, slim_int in_value_len)
{
	TPageEventListener_Script *listener;
	TPageEventTarget *event_target;
	slim_pix listener_pix, event_target_pix;
	TString script;

	if (in_value) {
		script = String_NewSS(in_value, in_value_len);
		if (script == slim_nil) {
			return slim_pix_nil;
		}
	} else {
		script = slim_nil;
	}
	listener_pix = TPageDepot_FindEventListenerEvenIfDisabled(self, in_event_target_pix, SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT, in_accept_event);
	if (listener_pix == slim_pix_nil) {
		listener_pix = TPageDepot_NewScriptListener(self, in_accept_event);
		if (listener_pix == slim_pix_nil) {
			if (script != slim_nil)
				TString_Delete(script);
			return slim_pix_nil;
		}
		TPageDepot_AppendEventListener(self, in_event_target_pix, listener_pix);
	}
	listener = TPageDepot_LockItem(self, listener_pix);
	SLIM_ASSERT(listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT);
	TPageDepot_TidyScriptListener(self, listener_pix, listener);
	if (script != slim_nil) {
		listener->fScript = script;
		listener->fListenerFlag &= ~(SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION|SLIM_PAGELISTENER_FLAG_DISABLE);
	} else {
		listener->fFunction = in_function;
		listener->fListenerFlag |= SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION;
		if ((in_function != (slim_opaque)slim_nil) && (!in_is_func)) {
			listener->fListenerFlag |= SLIM_PAGELISTENER_FLAG_DISABLE;
		} else {
			listener->fListenerFlag &= ~SLIM_PAGELISTENER_FLAG_DISABLE;
		}
		if ((in_function != (slim_opaque)slim_nil) && in_is_func) {
			event_target_pix = TPageDepot_ParentItem(self, listener_pix);
			event_target = TPageDepot_LocateItem(self, event_target_pix);
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_SCRIPT_APPENDED;
			TPageDepot_UnlocateItem(self, event_target_pix);
		}
	}
	TPageDepot_UnlockItem(self, listener_pix);
	return listener_pix;
}

slim_pix
TPageDepot_NewDOMListener(TPageDepot *self, slim_int in_accept_event, slim_char *in_event_name_s, slim_int in_event_name_len, slim_opaque in_function, slim_int in_flag)
{
	slim_pix pix;
	TPageEventListener_Script *listener;
	TFixedString event_name;

	if (in_accept_event == SLIM_PAGEEVENT_TYPEID_USER) {
		event_name = FixedString_NewSS(in_event_name_s, in_event_name_len);
		if (!event_name) {
			return slim_pix_nil;
		}
	} else {
		event_name = slim_nil;
	}
	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_Script));
	if (pix == slim_pix_nil) {
		if (event_name) {
			TFixedString_Delete(event_name);
		}
		return slim_pix_nil;
	}
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_DOM;
	listener->fAcceptEventType = in_accept_event;
	listener->fAcceptEventTypeName = event_name;
	listener->fListenerFlag = (slim_short)(in_flag | SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION);
	listener->fFunction = in_function;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("DOM");
#endif
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_FindDOMListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event,
	slim_char *in_event_name_s, slim_int in_event_name_len, slim_opaque in_function, slim_int in_flag)
{
	slim_pix listener_pix;
	TPageEventListener_Script *listener;

	listener_pix = TPageDepot_FirstChild(self, in_event_target_pix);
	while(listener_pix) {
		listener = TPageDepot_LocateItem(self, listener_pix);
		if ((listener->fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_DOM) &&
			(listener->fFunction == in_function) &&
			((listener->fAcceptEventType == SLIM_PAGEEVENT_TYPEID_USER) ?
			 (TFixedString_EqualSS(listener->fAcceptEventTypeName, in_event_name_s, in_event_name_len)) :
			 (listener->fAcceptEventType == in_accept_event)) &&
			(((listener->fListenerFlag) & (SLIM_PAGELISTENER_FLAG_USECAPTURE|SLIM_PAGELISTENER_FLAG_WINDOWOBJ)) == in_flag)) {
			TPageDepot_UnlocateItem(self, listener_pix);
			return listener_pix;
		}
		TPageDepot_UnlocateItem(self, listener_pix);
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
	return slim_pix_nil;
}

slim_pix
TPageDepot_NewCallBackListener(TPageDepot *self, slim_int in_accept_event, slim_int in_flag,
			       slim_event_listener_handleproc in_handleproc,
			       slim_event_listener_tidyproc in_tidyproc,
			       slim_int in_objsize )
{
	slim_pix pix;
	TPageEventListener_CallBack *listener;
	slim_int objsize;
#ifdef SLIM_CONFIG_DEBUG
	if (in_flag & SLIM_PAGELISTENER_FLAG_ACCEPT_MIX) {
		SLIM_ASSERT((in_accept_event & ~SLIM_PAGELISTENER_ACCEPT_MASK) == SLIM_FLAG_NONE);
	} else {
		SLIM_ASSERT(in_accept_event >= SLIM_PAGEEVENT_TYPEID_NONE && in_accept_event < SLIM_PAGEEVENT_TYPES);
	}
#endif

	objsize = (in_objsize < sizeof(TPageEventListener_CallBack)) ? sizeof(TPageEventListener_CallBack) : in_objsize;

	pix = TPageDepot_NewItem(self, objsize );
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK;
	listener->fAcceptEventType = in_accept_event;
	listener->fListenerFlag = (slim_short)in_flag;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("CALLBACK");
#endif
	listener->fHandleProc = in_handleproc;
	listener->fTidyProc = in_tidyproc;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewMarqueeListener(TPageDepot *self, slim_pix in_page_marquee_pix)
{
	slim_pix pix;
	TPageEventListener_Marquee *listener;

	pix = TPageDepot_NewItem(self, sizeof(TPageEventListener_Marquee));
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	listener = TPageDepot_LocateItem(self, pix);
	listener->fEventListenerType = SLIM_PAGEEVENT_LISTENER_TYPE_MARQUEE;
	listener->fAcceptEventType = SLIM_PAGEEVENT_TYPEID_MOUSEDOWN;
	listener->fListenerFlag = SLIM_PAGELISTENER_FLAG_REMOVE_CONCURRENTLY;
#ifdef SLIM_CONFIG_DEBUG
	listener->fDebugName = SLIM_T("MARQUEE");
#endif
	listener->fPageMarquee = in_page_marquee_pix;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

static slim_pix
TPageDepot_NextCapturingElement(TPageDepot *self, slim_pix in_element_pix, slim_pix in_target_pix)
{
	slim_pix pix, prev_pix;
	TPageEditor *editor;
	editor = TPageDepot_PageEditor(self);

	prev_pix = slim_pix_nil;
	pix = in_target_pix;
	while(pix) {
		if (pix == in_element_pix)
			return prev_pix;
		prev_pix = pix;
		pix = TPageEditor_ParentItem(editor, pix);
	}
	return slim_pix_nil;
}

static slim_bool
TPageDepot_CheckMouseScrollListener(TPageDepot *self, slim_pix in_target_pix)
{
	TPageEventListener *listener;
	slim_pix listener_pix;
	slim_bool found;

	listener_pix = TPageDepot_FirstChild(self, in_target_pix);
	while (listener_pix != slim_pix_nil) {
		listener = TPageDepot_LocateItem(self, listener_pix);
		/* onmousewheel is superior to nonstandard XUL DOMMouseScroll */
		found = (listener->uObject.fAcceptEventType == SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL);
		/* Ugh!: check disable flag? */
		TPageDepot_UnlocateItem(self, listener_pix);
		if (found)
			return slim_false;
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
	return slim_true;
}

#ifdef STB_PATCHES_ONCHANGE
void
TPageDepot_FireOnChange(TPageDepot *self, TPageEventTarget *in_target,slim_bool in_fired_by_set_text)
#else
static void
TPageDepot_FireOnChange(TPageDepot *self, TPageEventTarget *in_target)
#endif /* STB_PATCHES_ONCHANGE */
{
	TPageEditor *editor = TPageDepot_PageEditor(self);
	TPageEvent event;

#ifdef STB_PATCHES_ONCHANGE
	editor->fFiredOnChangeByTextInput = in_fired_by_set_text;
#endif  /*STB_PATCHES_ONCHANGE*/
	
	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Object.fTarget = in_target->fEditorElement;
	event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CHANGE];
	event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
	TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
}

static void
TPageDepot_HandleEvent_CheckControl(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
									slim_pix in_listener_pix, TPageEventListener *in_listener, TPageEvent *in_event)
{
	TPageInputValue value;
	slim_bool prev_value = slim_false;
	
	TPageInputValue_Tidy(&value, slim_true);
	
	switch (in_listener->uObject.fEventListenerType) {
	case SLIM_PAGEEVENT_LISTENER_TYPE_RADIO:
		TPageDepot_GetInputValue(self, in_listener->uRadio.fPageInput, &value);
		prev_value = value.u.fChecked;
		TPageDepot_HandleEvent_Radio(self, in_target_pix, in_target, in_listener_pix, &in_listener->uRadio, in_event);
		TPageDepot_GetInputValue(self, in_listener->uRadio.fPageInput, &value);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_CHECKBOX:
		TPageDepot_GetInputValue(self, in_listener->uCheckbox.fPageInput, &value);
		prev_value = value.u.fChecked;
		TPageDepot_HandleEvent_Checkbox(self, in_target_pix, in_target, in_listener_pix, &in_listener->uCheckbox, in_event);
		TPageDepot_GetInputValue(self, in_listener->uCheckbox.fPageInput, &value);
		break;
	}
	
	if (prev_value != value.u.fChecked) {
#ifdef STB_PATCHES_ONCHANGE
		TPageDepot_FireOnChange(self, in_target,slim_false);
#else
		TPageDepot_FireOnChange(self, in_target);
#endif /* STB_PATCHES_ONCHANGE */
	}
}

void
TPageDepot_HandleEvent(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
					   slim_pix in_listener_pix, TPageEventListener *in_listener,
					   slim_pix in_event_pix, TPageEvent *in_event)
{
	if ((in_listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_ACCEPT_MIX) &&
		!(in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_ALL)) {
		slim_bool accept;
		switch(in_event->u.Object.fEventType->fID) {
		case SLIM_PAGEEVENT_TYPEID_FOCUS:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_FOCUS);
			break;
		case SLIM_PAGEEVENT_TYPEID_BLUR:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_BLUR);
			break;
		case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_MOUSEDOWN);
			break;
		case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_MOUSEUP);
			break;
		case SLIM_PAGEEVENT_TYPEID_MOUSEOUT:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_MOUSEOUT);
			break;
		case SLIM_PAGEEVENT_TYPEID_ACTIVATE:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_ACTIVATE);
			break;
		case SLIM_PAGEEVENT_TYPEID_MOUSEOVER:
			accept = (in_listener->uObject.fAcceptEventType & SLIM_PAGELISTENER_ACCEPT_MOUSEOVER);
			break;
		default:
			accept = slim_false;
			break;
		}
		if (!accept)
			return;
	}

#ifdef SLIM_CONFIG_DEBUG_
	{
		slim_pix targetp = TPageDepot_ParentItem(self, in_listener_pix);
		TPageEventTarget *target;

		target = TPageDepot_LocateItem(self, targetp);
		SLIM_DP(("EVENT %p: handled by %s at editor element %p",
				 in_event, 
				 in_listener->uObject.fDebugName,
				 target->fEditorElement));
		TPageDepot_UnlocateItem(self, targetp);
	}
#endif	

	switch (in_listener->uObject.fEventListenerType){
	case SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR:
		TPageDepot_HandleEvent_SrcAnchor(self, in_target_pix, in_target, in_listener_pix, &in_listener->uSrcAnchor, in_event);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR:
		TPageDepot_HandleEvent_IsMapAnchor(self, in_target_pix, in_target, in_listener_pix, &in_listener->uIsMapAnchor, in_event);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_RADIO:
	case SLIM_PAGEEVENT_LISTENER_TYPE_CHECKBOX:
		TPageDepot_HandleEvent_CheckControl(self, in_target_pix, in_target, in_listener_pix, in_listener, in_event);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE:
		TPageDepot_HandleEvent_ObserveState(self, in_target_pix, in_target, in_listener_pix, &in_listener->uObserveState, in_event);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT:
	case SLIM_PAGEEVENT_LISTENER_TYPE_DOM:
		TPageDepot_HandleEvent_Script(self, in_target_pix, in_target, in_listener_pix, in_listener, in_event_pix, in_event);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK:
		TPageDepot_HandleEvent_CallBack(self, in_target_pix, in_target, in_listener_pix, &in_listener->uCallBack, in_event);
		break;
	case SLIM_PAGEEVENT_LISTENER_TYPE_MARQUEE:
		TPageDepot_HandleEvent_Marquee(self, in_target_pix, in_target, in_listener_pix, &in_listener->uMarquee, in_event);
		break;
	}
}

static void
TPageDepot_HandleDynamicPseudoClass(TPageDepot *self, TPageEvent *in_event)
{
	TPageEditor *editor;
	TEditorItem_Element *element;
	slim_pix element_pix;
	slim_int pseudo_diff;
	slim_bool bubbleup;

	editor = TPageDepot_PageEditor(self);
	element_pix = in_event->u.Object.fCurrentTarget;
	while (element_pix != slim_pix_nil) {
		pseudo_diff = SLIM_CSS_PSEUDO_NONE;
		bubbleup = slim_false;
		element = TPageEditor_LocateItem(editor, element_pix);
		if (element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
			switch (in_event->u.Object.fEventType->fID) {
			case SLIM_PAGEEVENT_TYPEID_FOCUS:
				if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_FOCUS)) {
					element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_FOCUS;
					CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_focus);
				}
				break;
			case SLIM_PAGEEVENT_TYPEID_BLUR:
				if (element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_FOCUS) {
					element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_FOCUS;
					CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_focus);
				}
				if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_PUSHED) &&
					(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_ACTIVE)) {
					element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_ACTIVE;
					CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_active);
					bubbleup = slim_true;
				}
				break;
			case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
				if (in_event->u.Mouse.fButton == SLIM_MOUSEBUTTON_LEFT) {
					if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_PUSHED)) {
						element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_PUSHED;
						bubbleup = slim_true;
					}
					if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_ACTIVE)) {
						element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_ACTIVE;
						CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_active);
						bubbleup = slim_true;
					}
				}
				break;
			case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
				if (in_event->u.Mouse.fButton == SLIM_MOUSEBUTTON_LEFT) {
					if (element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_PUSHED) {
						element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_PUSHED;
						bubbleup = slim_true;
					}
					if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_FOCUS) &&
						(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_ACTIVE)) {
						element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_ACTIVE;
						CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_active);
						bubbleup = slim_true;
					}
				}
				break;
			case SLIM_PAGEEVENT_TYPEID_MOUSEOVER:
				if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_HOVER)) {
					element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_HOVER;
					CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_hover);
					bubbleup = slim_true;
				}
				break;
			case SLIM_PAGEEVENT_TYPEID_MOUSEOUT:
				if (element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_HOVER) {
					element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_HOVER;
					CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_hover);
					bubbleup = slim_true;
				}
				break;
			case SLIM_PAGEEVENT_TYPEID_ACTIVATE:
				if (!(element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_ACTIVE)) {
					element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_ACTIVE;
					CSSParser_SetPseudo(pseudo_diff, SLIM_TKID_CSSPD_active);
					bubbleup = slim_true;
				}
				break;
			default:
				break;
			}
		}
		TPageEditor_UnlocateItem(editor, element_pix);
		if (pseudo_diff != SLIM_CSS_PSEUDO_NONE) {
			/* Ugh!: look up and replace style */
		}
		if (!bubbleup)
			break;
		element_pix = TPageEditor_ParentItem(editor, element_pix);
	}
}

static slim_bool
TPageDepot_SkipAppendedEventListener(TPageDepot *self, TPageEventListener *in_listener)
{
	slim_bool skip;

	if (in_listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_INITIAL_LISTENER) {
		skip = slim_false;
	} else {
		switch (in_listener->uObject.fEventListenerType) {
		case SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT:
		case SLIM_PAGEEVENT_LISTENER_TYPE_DOM:
			skip = slim_true;
			break;
		case SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR:
		case SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR:
		case SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP:
		case SLIM_PAGEEVENT_LISTENER_TYPE_RADIO:
		case SLIM_PAGEEVENT_LISTENER_TYPE_CHECKBOX:
		case SLIM_PAGEEVENT_LISTENER_TYPE_LABEL:
		case SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE:
		case SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK:
		case SLIM_PAGEEVENT_LISTENER_TYPE_MARQUEE:
			/* To keep backward compatibility, don't skip this event listener */
			skip = slim_false;
			break;
		default:
			SLIM_ASSERT_MSG(slim_false, "never reach.");
			skip = slim_false; /* avoid a compiler warning */
			break;
		}
	}
	return skip;
}

static void
TPageDepot_MarkInitialEventListeners(TPageDepot *self, slim_pix in_event_target_pix)
{
	slim_pix listener_pix;
	TPageEventListener *listener;

	listener_pix = TPageDepot_FirstChild(self, in_event_target_pix);
	while (listener_pix != slim_pix_nil) {
		listener = TPageDepot_LocateItem(self, listener_pix);
		listener->uObject.fListenerFlag |= SLIM_PAGELISTENER_FLAG_INITIAL_LISTENER;
		TPageDepot_UnlocateItem(self, listener_pix);
		listener_pix = TPageDepot_NextItem(self, listener_pix);
	}
}

static slim_bool
TPageDepot_CheckLoadListener(TPageDepot *self, TPageEventListener *in_listener, TPageEvent_Object *in_event_object)
{
	TPageEditor *editor;

	editor = TPageDepot_PageEditor(self);

	if ((in_event_object->fEventType->fID == SLIM_PAGEEVENT_TYPEID_LOAD) &&
		(in_event_object->fCurrentTarget == editor->fElementRoot)) {
		if (in_listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_WINDOWOBJ)
			return (in_event_object->fCurrentFlag & SLIM_PAGEEVENT_FLAG_AT_WINDOW);
		else
			return !(in_event_object->fCurrentFlag & SLIM_PAGEEVENT_FLAG_AT_WINDOW);
	}

	return slim_true;
}

slim_int
TPageDepot_EventProgress(TPageDepot *self, slim_pix in_event_pix, TPageEvent *in_event, slim_int *out_sleep)
{
	slim_pix element_pix, event_target_pix, listener_pix, page_thread_pix, next_page_thread_pix;
	slim_int poll, sleep;
	TPageEditor *editor;
	TPageEventListener *listener;
	TPageEventTarget *target;
	TEditorItem_Element *element;
	TPageThread *page_thread;
	slim_bool disabled, handle, interrupt;
	TPageEventHolder *holder;

	*out_sleep = SLIM_INT_MAX;

#ifdef STB_PATCHES_240
	self->fPane->fBrowserWindow->fWindowFlag |= SLIM_BRWIN_FLAG_SCRIPT_WOULDBLOCK;
#endif /* STB_PATCHES_240 */
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_SCRIPT_SCHEME) {
		page_thread_pix = TPageDepot_FirstChild(self, in_event_pix);
		while (page_thread_pix != slim_pix_nil) {
			page_thread = TPageDepot_LockItem(self, page_thread_pix);
			if (page_thread->uExecute.fThreadFlag & SLIM_PAGETHREAD_FLAG_MANUAL) {
				TPageDepot_UnlockItem(self, page_thread_pix);
				return SLIM_POLL_CONTINUE;
			}
			poll = TPageDepot_PageThreadProgress(self, page_thread_pix, page_thread, in_event, &sleep);
			interrupt = page_thread->uExecute.fThreadFlag & SLIM_PAGETHREAD_FLAG_INTERRUPT;
			TPageDepot_UnlockItem(self, page_thread_pix);
			if (*out_sleep > sleep)
				*out_sleep = sleep;
			if (poll == SLIM_POLL_CONTINUE)
			{
#ifdef ASE_SLIM_USE_GOOGLE_MAP_PATCH
#ifdef STB_PATCHES_166
			if(!self->fPane->fBrowserWindow->fApp->fPref.fEnableUserScript)
#endif /* STB_PATCHES_166 */
				TPageDepot_ChainChildLast(self, self->fEventList, in_event_pix);	
#endif
				return SLIM_POLL_CONTINUE;
			}

			next_page_thread_pix = TPageDepot_NextItem(self, page_thread_pix);
			TPageDepot_AbortPageThreadPix(self, page_thread_pix);
			if (interrupt) {
				TNetDoc_TidyInterruptScript(TPageDepot_NetDoc(self), page_thread_pix);
			}
			TPageDepot_RemoveItem(self, page_thread_pix);
			page_thread_pix = next_page_thread_pix;
		}
#ifdef STB_PATCHES_240
		self->fPane->fBrowserWindow->fWindowFlag &= ~SLIM_BRWIN_FLAG_SCRIPT_WOULDBLOCK;
#endif /* STB_PATCHES_240 */
		return SLIM_POLL_DONE;
	}
	holder = (TPageEventHolder*)in_event;
	if (!(holder->uCommon.fHolderFlag & SLIM_EVENTHOLDER_FLAG_PREPARED)) {
		TPageEditor_PrepareEventProgress(TPageDepot_PageEditor(self), in_event_pix, &holder->uAWSEvent.fAWSEvent, &holder->uAWSEvent.fPageEvent);
		holder->uCommon.fHolderFlag |= SLIM_EVENTHOLDER_FLAG_PREPARED;
	}
	page_thread_pix = TPageDepot_FirstChild(self, in_event_pix);
	while (page_thread_pix != slim_pix_nil) {
		page_thread = TPageDepot_LockItem(self, page_thread_pix);
		SLIM_ASSERT(!(page_thread->uExecute.fThreadFlag & SLIM_PAGETHREAD_FLAG_MANUAL));
		poll = TPageDepot_PageThreadProgress(self, page_thread_pix, page_thread, in_event, &sleep);
		if (!(page_thread->uExecute.fThreadFlag & SLIM_PAGETHREAD_FLAG_INTERRUPT)) {
			TPageDepot_UnlockItem(self, page_thread_pix);
			if (*out_sleep > sleep)
				*out_sleep = sleep;
			if (poll == SLIM_POLL_CONTINUE)
				return SLIM_POLL_CONTINUE;
			break;
		}
		if (poll == SLIM_POLL_CONTINUE) {
			TPageDepot_UnlockItem(self, page_thread_pix);
			return SLIM_POLL_CONTINUE;
		}
		next_page_thread_pix = TPageDepot_NextItem(self, page_thread_pix);
		TPageDepot_TidyThread(self, page_thread_pix, page_thread);
		TPageDepot_UnlockItem(self, page_thread_pix);
		TPageDepot_RemoveItem(self, page_thread_pix);
		TNetDoc_TidyInterruptScript(TPageDepot_NetDoc(self), page_thread_pix);
		page_thread_pix = next_page_thread_pix;
		SLIM_ASSERT(page_thread_pix != slim_pix_nil);
	}

	TPageDepot_HandleDynamicPseudoClass(self, in_event);

	editor = TPageDepot_PageEditor(self);
	element_pix = in_event->u.Object.fCurrentTarget;
	while (element_pix){
		element = TPageEditor_LockItem(editor, element_pix);
		if (element->fType->fID == SLIM_EDITOR_TYPEID_ROOT){
			TPageEditor_UnlockItem(editor, element_pix);
			break;
		}
		event_target_pix = element->fEventTarget;
		if (event_target_pix){
			target = TPageDepot_LockItem(self, event_target_pix);
			if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED) {
				TPageDepot_UnlockItem(self, event_target_pix);
				TPageEditor_UnlockItem(editor, element_pix);
				goto default_action;
			}
			disabled = ((target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_DISABLED) != 0);
			if (disabled) {
				TPageDepot_UnlockItem(self, event_target_pix);
				goto next_element;
			}

			if (!in_event->u.Object.fCurrentListener) {
				TPageDepot_MarkInitialEventListeners(self, event_target_pix); /* Mark initial event listeners before dispatching event */
				listener_pix = TPageDepot_FirstChild(self, event_target_pix);
			} else {
				listener_pix = TPageDepot_NextItem(self, in_event->u.Object.fCurrentListener);
			}
			in_event->u.Object.fCurrentListener = listener_pix;
			while (listener_pix){
				listener = TPageDepot_LockItem(self, listener_pix);
				if ((listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_ACCEPT_MIX) ||
					((in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_USER) ?
					 ((listener->uObject.fAcceptEventType == SLIM_PAGEEVENT_TYPEID_USER) && TFixedString_EqualFS(in_event->u.Object.fEventTypeName, listener->uObject.fAcceptEventTypeName)) :
					 (in_event->u.Object.fEventType->fID == listener->uObject.fAcceptEventType))) {
					if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_DISABLE) {
						handle = slim_false;
					} else if (in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
						handle = (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_USECAPTURE);
						if (handle)
							handle = TPageDepot_CheckLoadListener(self, listener, &in_event->u.Object);
					} else if (in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE) {
						handle = !(listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_USECAPTURE);
					} else {
						SLIM_ASSERT(in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_AT_TARGET);
						handle = slim_true;
					}
				} else if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL
					&& listener->uObject.fAcceptEventType == SLIM_PAGEEVENT_TYPEID_XUL_MOUSESCROLL) {
					if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_DISABLE) {
						handle = slim_false;
					} else if (in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
						handle = (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_USECAPTURE);
					} else if (in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE) {
						handle = !(listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_USECAPTURE);
					} else {
						SLIM_ASSERT(in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_AT_TARGET);
						handle = slim_true;
					}
					if (handle)
						handle = TPageDepot_CheckMouseScrollListener(self, event_target_pix);
				} else {
					handle = slim_false;
				}
				if (handle) {
					handle = !TPageDepot_SkipAppendedEventListener(self, listener); /* skip appended event handler */
				}
				if (handle) {
					listener->uObject.fListenerFlag &= ~(SLIM_PAGELISTENER_FLAG_WOULDBLOCK|SLIM_PAGELISTENER_FLAG_SCRIPTFIRED);
					TPageDepot_HandleEvent(self, event_target_pix, target, listener_pix, listener, in_event_pix, in_event);
					if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_WOULDBLOCK) {
						TPageDepot_UnlockItem(self, listener_pix);
						in_event->u.Object.fCurrentListener = TPageDepot_PrevItem(self, listener_pix);
						TPageDepot_UnlockItem(self, event_target_pix);
						TPageEditor_UnlockItem(editor, element_pix);
						*out_sleep = 0;
						return SLIM_POLL_CONTINUE;
					}
					if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_SCRIPTFIRED) {
						page_thread_pix = TPageDepot_FirstChild(self, in_event_pix);
						if (page_thread_pix) {
							page_thread = TPageDepot_LockItem(self, page_thread_pix);
							poll = TPageDepot_PageThreadProgress(self, page_thread_pix, page_thread, in_event, &sleep);
							if (*out_sleep > sleep)
								*out_sleep = sleep;
							TPageDepot_UnlockItem(self, page_thread_pix);
							if (poll == SLIM_POLL_CONTINUE) {
								TPageDepot_UnlockItem(self, listener_pix);
								TPageDepot_UnlockItem(self, event_target_pix);
								TPageEditor_UnlockItem(editor, element_pix);
								return SLIM_POLL_CONTINUE;
							}
						}
					}
				}
				if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_PROPAGATE_STOP)
					in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_STOPPED;
				if (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_DEFAULTACTION_CANCEL)
					in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_CANCELED;
				listener->uObject.fListenerFlag &= ~SLIM_PAGELISTENER_FLAG_INITIAL_LISTENER;
				TPageDepot_UnlockItem(self, listener_pix);
				listener_pix = TPageDepot_NextItem(self, listener_pix);
				in_event->u.Object.fCurrentListener = listener_pix;
			}
			TPageDepot_UnlockItem(self, event_target_pix);
		}
next_element:
		TPageEditor_UnlockItem(editor, element_pix);
		if (in_event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_STOPPED)
			goto default_action;
		if (in_event->u.Object.fEventPhase == SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
			if (in_event->u.Object.fTarget == editor->fElementRoot) {
					element_pix = editor->fElementRoot;
					in_event->u.Object.fEventPhase = SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE;
			} else {
				element_pix = TPageDepot_NextCapturingElement(self, element_pix, in_event->u.Object.fTarget);
				if (element_pix == in_event->u.Object.fTarget)
					in_event->u.Object.fEventPhase = SLIM_PAGEEVENT_PHASE_AT_TARGET;
			}
		} else if (in_event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_BUBBLESUP) {
			element_pix = TPageEditor_ParentItem(editor, element_pix);
			in_event->u.Object.fEventPhase = SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE;
		} else
			goto default_action;
		in_event->u.Object.fCurrentTarget = element_pix;
	}
default_action:
#ifdef STB_PATCHES_240
	self->fPane->fBrowserWindow->fWindowFlag &= ~SLIM_BRWIN_FLAG_SCRIPT_WOULDBLOCK;
#endif /* STB_PATCHES_240 */
	in_event->u.Object.fCurrentTarget = slim_pix_nil;
	poll = TPageEditor_EventDefaultAction(editor, in_event, &sleep);
	if (*out_sleep > sleep)
		*out_sleep = sleep;
	if (poll != SLIM_POLL_DONE) {
		return poll;
	}
	

#ifdef STB_PATCHES_101 
#ifdef EZB_USE_SDK_END_SCRIPT_CB
	/* notify event handling is finished */
	if (self->fClass->fFinishEventHandlingCallback)
	{
		/* CB parameter initialization !!! */
		self->fClass->fFinishEventHandlingCallbackAux = (slim_opaque) &(in_event->u.Object);
		self->fClass->fFinishEventHandlingCallback(self->fClass->fFinishEventHandlingCallbackAux);
	}
#endif
#endif
	/* done event */
	page_thread_pix = TPageDepot_FirstChild(self, in_event_pix);
	if (page_thread_pix) {
		page_thread = TPageDepot_LockItem(self, page_thread_pix);
#ifdef SLIM_CONFIG_USE_HBBTV
		SLIM_DP(("EVENT: done: %08X", page_thread));
#endif
		TPageDepot_TidyThread(self, page_thread_pix, page_thread);
		TPageDepot_UnlockItem(self, page_thread_pix);
		TPageDepot_RemoveItem(self, page_thread_pix);
	}
	return SLIM_POLL_DONE;
}

void
TPageDepot_InitPageEventState(TPageDepot *self, TPageEvent *inout_event)
{
	TPageEditor *editor;
	slim_pix element_pix;

#ifdef SLIM_CONFIG_DEBUG_
	SLIM_DP(("EVENT %p: type %s; target %p;", inout_event, inout_event->u.Object.fEventType->fName, inout_event->u.Object.fTarget));
#endif
	if (self->fFlag & SLIM_DEPOT_USECAPTURE_LISTENER_APPENDED) {
		editor = TPageDepot_PageEditor(self);
		element_pix = inout_event->u.Object.fTarget;
		if (element_pix != slim_pix_nil && TPageEditor_ParentItem(editor, element_pix) != slim_pix_nil) {
			inout_event->u.Object.fCurrentTarget = editor->fElementRoot;
			inout_event->u.Object.fEventPhase = SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE;
		} else {
			/* isolated element */
			inout_event->u.Object.fCurrentTarget = element_pix;
			inout_event->u.Object.fEventPhase = SLIM_PAGEEVENT_PHASE_AT_TARGET;
		}
	} else {
		inout_event->u.Object.fCurrentTarget = inout_event->u.Object.fTarget; /* element pix */
		inout_event->u.Object.fEventPhase = SLIM_PAGEEVENT_PHASE_AT_TARGET;
	}
	inout_event->u.Object.fCurrentListener = slim_pix_nil;
}

slim_bool
TPageDepot_RegisterEventX(TPageDepot *self, TPageEvent *in_event, slim_pix in_before_this, slim_bool in_forcing)
{
	TPageEventHolder *holder;
	TPageEvent *event;
	slim_pix pix, prev;
	slim_int poll, sleep;
	slim_bool zap = slim_false;
	TFixedString event_type_name;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return slim_false;

	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_USER) {
		/* Ugh!: memory leak */
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_event->u.Object.fEventTypeName != slim_nil);
#endif
		event_type_name = FixedString_NewFS(in_event->u.Object.fEventTypeName);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!event_type_name)
			return slim_false;
#endif
	} else {
		SLIM_ASSERT(in_event->u.Object.fEventTypeName == slim_nil);
		event_type_name = slim_nil;
	}

	pix = TPageDepot_NewItem(self, sizeof(TPageEventHolder_Common));
	if (pix == slim_pix_nil) {
		if (event_type_name != slim_nil) {
			TFixedString_Delete(event_type_name);
		}
		return slim_false;
	}
	holder = TPageDepot_LockItem(self, pix);
	holder->uCommon.fHolderFlag |= SLIM_EVENTHOLDER_FLAG_PREPARED;
	event = &holder->uCommon.fPageEvent;
	if (!TPageEvent_Clone(self->fPane, event, in_event)) {
		TPageDepot_UnlockItem(self, pix);
		TPageDepot_RemoveItem(self, pix);
		if (event_type_name != slim_nil) {
			TFixedString_Delete(event_type_name);
		}
		return slim_false;
	}
	event->u.Object.fEventTypeName = event_type_name;
	if(in_event->u.Object.fParamHolderPix != slim_pix_nil)
		TBrowser_EventParamHolder_AddRef(self->fPane->fClass->fBrowser, in_event->u.Object.fParamHolderPix);
	TPageDepot_InitPageEventState(self, event);
	TPageDepot_UnlockItem(self, pix);
	if (in_forcing) {
		TPageDepot_ChainChildFirst(self, self->fEventList, pix);
	} else {
		TPageDepot_ChainChildBefore(self, self->fEventList, in_before_this, pix);
	}
	if (TPageDepot_FirstChild(self, self->fEventList) == pix){
		event = TPageDepot_LockItem(self, pix);
		SLIM_LOG_FUNCENTER(TPageDepot, EventProgress, self, (""));
		poll = TPageDepot_EventProgress(self, pix, event, &sleep);
		SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), sleep));
		TPageDepot_UnlockItem(self, pix);
		if (poll == SLIM_POLL_DONE){
			TPageDepot_DeleteEvent(self, pix);
		}
	} else {
		if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_SCROLL) {
			prev = TPageDepot_PrevItem(self, pix);
			event = TPageDepot_LocateItem(self, prev);
			if ((TPageDepot_FirstChild(self, self->fEventList) != prev) && (event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_SCROLL)) {
				zap = slim_true;
			}
			TPageDepot_UnlocateItem(self, prev);
		}
		if (zap) {
			TPageDepot_TidyEvent(self, pix);
			TPageDepot_RemoveItem(self, pix);
		}
	}
	return slim_true;
}

slim_bool
TPageDepot_RegisterAWSEvent(TPageDepot *self, TAWSEvent *in_awsevent, TPageEvent *in_pageevent)
{
	TPageEventHolder *holder;
	TPageEvent *event;
	slim_int poll, sleep;
	slim_pix holder_pix, first_holder_pix, pix;
	slim_bool zap, br;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return slim_false;

	SLIM_ASSERT(in_pageevent->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_USER); /* userevent is not supported */

	holder_pix = TPageDepot_NewItem(self, sizeof(TPageEventHolder_AWSEvent));
	if (holder_pix == slim_pix_nil)
		return slim_false;
	holder = TPageDepot_LocateItem(self, holder_pix);
	holder->uCommon.fHolderFlag = SLIM_FLAG_NONE;
	slim_memcpy(&holder->uAWSEvent.fPageEvent, in_pageevent, sizeof(TPageEvent));
	slim_memcpy(&holder->uAWSEvent.fAWSEvent, in_awsevent, sizeof(TAWSEvent));
	SLIM_ASSERT(in_awsevent->fParamHolderPix == in_pageevent->u.Object.fParamHolderPix);
	if(in_awsevent->fParamHolderPix != slim_pix_nil)
		TBrowser_EventParamHolder_AddRef(self->fPane->fClass->fBrowser, in_awsevent->fParamHolderPix);
	TPageDepot_UnlocateItem(self, holder_pix);
	TPageDepot_ChainChildLast(self, self->fEventList, holder_pix);
	first_holder_pix = TPageDepot_FirstChild(self, self->fEventList);
	if (holder_pix == first_holder_pix) {
		event = TPageDepot_LockItem(self, holder_pix);
		SLIM_LOG_FUNCENTER(TPageDepot, EventProgress, self, (""));
		poll = TPageDepot_EventProgress(self, holder_pix, event, &sleep);
		SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), sleep));
		TPageDepot_UnlockItem(self, holder_pix);
		if (poll == SLIM_POLL_DONE){
			TPageDepot_DeleteEvent(self, holder_pix);
		}
	} else if (in_pageevent->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEMOVE
		&& !(self->fClass->fFlag & SLIM_DEPOT_KEEP_QUEUED_MOUSEMOVE_EVENT)) {
		pix = holder_pix;
		for (;;) {
			pix = TPageDepot_PrevItem(self, pix);
			if (pix == first_holder_pix)
				break;
			SLIM_ASSERT(pix != slim_pix_nil);
			holder = TPageDepot_LocateItem(self, pix);
			if (holder->uCommon.fHolderFlag & (SLIM_EVENTHOLDER_FLAG_PREPARED | SLIM_EVENTHOLDER_FLAG_WAIT)) {
				zap = slim_false;
				br = slim_true;
			} else {
				switch (holder->uAWSEvent.fPageEvent.u.Object.fEventType->fID) {
				case SLIM_PAGEEVENT_TYPEID_MOUSEMOVE:
					if (holder->uAWSEvent.fPageEvent.u.Mouse.fModifiers != in_pageevent->u.Mouse.fModifiers) {
						zap = slim_false;
						br = slim_true;
					} else {
						zap = br = (holder->uAWSEvent.fPageEvent.u.Mouse.fParamHolderPix == in_pageevent->u.Mouse.fParamHolderPix);
					}
					break;
				case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
				case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
					zap = slim_false;
					br = slim_true;
					break;
				default:
					zap = br = slim_false;
					break;
				}
			}
			TPageDepot_UnlocateItem(self, pix);
			if (zap) {
				TPageDepot_TidyEvent(self, pix);
				TPageDepot_RemoveItem(self, pix);
				break;
			}
			if (br)
				break;
		}
	}
	return slim_true;
}

slim_bool
TPageDepot_RegisterEventWait(TPageDepot *self, TPageEvent *in_event, TPageEventWait in_event_wait)
{
	TPageEventHolder *holder;
	TPageEvent *event;
	iTPageEventWait *ievent_wait;
	slim_pix pix;

	ievent_wait = TPageDepot_LockEventWait(self, in_event_wait);

	/* in_event_wait needs to be new */
	SLIM_ASSERT(ievent_wait->fEventPix == slim_pix_nil);
	SLIM_ASSERT(ievent_wait->fResult == SLIM_E_OK);

	if (!(self->fFlag & SLIM_DEPOT_STARTED)) {
		ievent_wait->fResult = SLIM_E_GENERIC;
		TPageDepot_UnlockEventWait(self, in_event_wait);
		return slim_false;
	}

	SLIM_ASSERT(in_event->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_USER); /* userevent is not supported */

	pix = TPageDepot_NewItem(self, sizeof(TPageEventHolder_Wait));
	if (pix == slim_pix_nil) {
		ievent_wait->fResult = SLIM_E_NOMEM;
		TPageDepot_UnlockEventWait(self, in_event_wait);
		return slim_false;
	}
	holder = TPageDepot_LocateItem(self, pix);
	holder->uWait.fHolderFlag |= SLIM_EVENTHOLDER_FLAG_PREPARED | SLIM_EVENTHOLDER_FLAG_WAIT;
	event = &holder->uWait.fPageEvent;
	slim_memcpy(event, in_event, sizeof(TPageEvent));
	holder->uWait.fPageEventWait = in_event_wait;
	if(in_event->u.Object.fParamHolderPix != slim_pix_nil)
		TBrowser_EventParamHolder_AddRef(self->fPane->fClass->fBrowser, in_event->u.Object.fParamHolderPix);
	TPageDepot_InitPageEventState(self, event);
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildFirst(self, self->fEventList, pix);
	/* process event later */
	ievent_wait->fEventPix = pix;
	ievent_wait->fResult = SLIM_E_IOSLEEP;
	TPageDepot_UnlockEventWait(self, in_event_wait);
	return slim_true;
}

void
TPageDepot_CancelEventWait(TPageDepot *self, TPageEventWait in_event_wait)
{
	TPageEvent *event;
	TPageEventHolder *holder;
	iTPageEventWait *ievent_wait;

	ievent_wait = TPageDepot_LocateEventWait(self, in_event_wait);
	if (ievent_wait->fEventPix == slim_pix_nil) {
		TPageDepot_UnlocateEventWait(self, in_event_wait);
		return;
	}
	SLIM_ASSERT(ievent_wait->fResult == SLIM_E_IOSLEEP);
	event = TPageDepot_LocateItem(self, ievent_wait->fEventPix);
	holder = (TPageEventHolder*)event;
	SLIM_ASSERT(holder->uCommon.fHolderFlag & SLIM_EVENTHOLDER_FLAG_WAIT);
	SLIM_ASSERT(holder->uWait.fPageEventWait == in_event_wait);
	holder->uWait.fPageEventWait = slim_nil;
	TPageDepot_UnlocateItem(self, ievent_wait->fEventPix);
	ievent_wait->fResult = SLIM_E_OK;
	ievent_wait->fEventPix = slim_pix_nil;
	TPageDepot_UnlocateEventWait(self, in_event_wait);
}

static void
TPageDepot_TidyEvent0(TPageDepot *self, slim_pix in_event_pix)
{
	TPageEvent *event;
	slim_pix param_holder_pix;
	TPageEventWait event_wait;
	iTPageEventWait *ievent_wait;
	TPageEventHolder *holder;
	event = TPageDepot_LocateItem(self, in_event_pix);
	if (event->u.Object.fEventTypeName)
		TFixedString_Delete(event->u.Object.fEventTypeName);
	TPageEvent_Tidy(self->fPane, event);
	holder = (TPageEventHolder*)event;
	if (holder->uCommon.fHolderFlag & SLIM_EVENTHOLDER_FLAG_WAIT) {
		event_wait = holder->uWait.fPageEventWait;
		if (event_wait) {
			ievent_wait = TPageDepot_LocateEventWait(self, event_wait);
			ievent_wait->fReturnValue = (event->u.Object.fCurrentFlag & (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED))
				!= (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED);
			ievent_wait->fEventPix = slim_pix_nil;
			ievent_wait->fResult = SLIM_E_OK;
			TPageDepot_UnlocateEventWait(self, event_wait);
		} else {
			SLIM_DP(("TPageDepot_TidyEvent0: caller thread already aborted"));
		}
	}
	param_holder_pix = event->u.Object.fParamHolderPix;
	TPageDepot_UnlocateItem(self, in_event_pix);
	if(param_holder_pix != slim_pix_nil)
		TBrowser_EventParamHolder_DelRef(self->fPane->fClass->fBrowser, param_holder_pix);
}

void
TPageDepot_DeleteEvent(TPageDepot *self, slim_pix in_event_pix)
{
	SLIM_ASSERT(TPageDepot_FirstChild(self, in_event_pix) == slim_pix_nil);
	TPageDepot_TidyEvent0(self, in_event_pix);
	TPageDepot_RemoveItem(self, in_event_pix);
}

void
TPageDepot_TidyEvent(TPageDepot *self, slim_pix in_event_pix)
{
	slim_pix page_thread_pix;
	page_thread_pix = TPageDepot_FirstChild(self, in_event_pix);
	while(page_thread_pix) {
		TPageDepot_TidyThread(self, page_thread_pix, TPageDepot_LockItem(self, page_thread_pix));
		TPageDepot_UnlockItem(self, page_thread_pix);
		page_thread_pix = TPageDepot_NextItem(self, page_thread_pix);
	}
	TPageDepot_TidyEvent0(self, in_event_pix);
}

void
TPageDepot_TidyEventList(TPageDepot *self)
{
	slim_pix event_pix;

	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	while(event_pix) {
		TPageDepot_TidyEvent(self, event_pix);
		event_pix = TPageDepot_NextItem(self, event_pix);
	}
}

void
TPageDepot_DeleteEventByPageInput(TPageDepot *self, slim_pix in_pageinput_pix)
{
	slim_pix event_pix, next_pix, pageinput_pix;
	TPageEvent *event;
	TPageEventHolder *holder;

	SLIM_ASSERT(in_pageinput_pix != slim_pix_nil);

	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	while (event_pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, event_pix);
		event = TPageDepot_LocateItem(self, event_pix);
		holder = (TPageEventHolder*)event;
		if (holder->uCommon.fHolderFlag & SLIM_EVENTHOLDER_FLAG_PREPARED) {
			TPageDepot_UnlocateItem(self, event_pix);
		} else {
			pageinput_pix = holder->uAWSEvent.fAWSEvent.fPageInputPix;
			TPageDepot_UnlocateItem(self, event_pix);
			if ((pageinput_pix != slim_pix_nil) && (pageinput_pix == in_pageinput_pix)) {
				TPageDepot_TidyEvent(self, event_pix);
				TPageDepot_RemoveItem(self, event_pix);
			}
		}
		event_pix = next_pix;
	}
}

void
TPageDepot_DeleteEventByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix event_pix, target_pix, next_pix;
	TPageEvent *event;
	TPageEditor *editor = TPageDepot_PageEditor(self);

	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	while(event_pix) {
		next_pix = TPageDepot_NextItem(self, event_pix);
		event = TPageDepot_LocateItem(self, event_pix);
		target_pix = event->u.Object.fTarget;
		TPageDepot_UnlocateItem(self, event_pix);
		if (TPageEditor_IsAncestorOf(editor, in_element_pix, target_pix)) {
			TPageDepot_TidyEvent(self, event_pix);
			TPageDepot_RemoveItem(self, event_pix);
			/* remove also script pix */
			/* Ugh!: notify script engine */
		}
		event_pix = next_pix;
	}
}

void
TPageDepot_AbortEventByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix event_pix, target_pix, next_pix;
	TPageEvent *event;
	TPageEditor *editor = TPageDepot_PageEditor(self);

	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	while(event_pix) {
		next_pix = TPageDepot_NextItem(self, event_pix);
		event = TPageDepot_LocateItem(self, event_pix);
		target_pix = event->u.Object.fTarget;
		if (TPageEditor_IsAncestorOf(editor, in_element_pix, target_pix)) {
			event->u.Object.fCurrentTarget = slim_pix_nil;
		}
		TPageDepot_UnlocateItem(self, event_pix);
		event_pix = next_pix;
	}
}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
slim_bool
TPageDepot_FireHistoryEvent(TPageDepot *self, slim_int in_type)
{
	TPageEditor *editor = TBrowserPane_PageEditor(self->fPane);
	TPageEvent event;
	slim_bool ok = slim_true;

	switch (in_type) {
		case SLIM_PAGEEVENT_TYPEID_POPSTATE:
			break;
		/* TODO: add other event relate to session history */
		default:
			SLIM_ASSERT(slim_false);
			ok = slim_false;
			break;
	}

	if (ok) {
		slim_memset(&event, 0, sizeof(TPageEvent));
		event.u.Object.fTarget = TPageEditor_FirstChild(editor, TPageEditor_Root(editor));
		event.u.Object.fEventType = &cSlim_PageEventType[in_type];
		event.u.Object.fCurrentFlag = (event.u.Object.fEventType->fFlag | SLIM_PAGEEVENT_FLAG_AT_WINDOW);
		TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
	}
	return ok;
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
slim_bool
TPageDepot_CheckDocumentOnload(TPageDepot *self)
{
	TPageEditor *editor = TPageDepot_PageEditor(self);
	TPageEvent event;

	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return slim_false;
	if ((self->fFlag & (SLIM_DEPOT_CHECK_ONLOAD|SLIM_DEPOT_ONLOAD_FIRED)) != SLIM_DEPOT_CHECK_ONLOAD)
		return slim_false;

	if (!TPageDepot_PageFrameCheckAllDone(self))
		return slim_false;

	/* fire root onload */
	self->fFlag |= SLIM_DEPOT_ONLOAD_FIRED;
	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Object.fTarget = editor->fElementRoot;
	event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_DOMCONTENTLOADED];
	event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
	TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Object.fTarget = editor->fElementRoot;
	event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_LOAD];
	event.u.Object.fCurrentFlag = (event.u.Object.fEventType->fFlag | SLIM_PAGEEVENT_FLAG_AT_WINDOW);
	TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	if (!TPageDepot_FireHistoryEvent(self, SLIM_PAGEEVENT_TYPEID_POPSTATE))
		SLIM_ASSERT(slim_false);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	return slim_true;
}

static slim_bool
TPageDepot_FireIFrameOnload(TPageDepot *self, TBrowserPane *in_pane)
{
	slim_pix outline_pix, element_pix;
	TPageFrameBase *page_frame;
	TOutlineItem_Element *item;
	TPageOutline *outline = TBrowserPane_PageOutline(self->fPane);
	TPageEditor *editor = TBrowserPane_PageEditor(self->fPane);
	TPageEvent event;

	SLIM_ASSERT(in_pane->fPageFramePix != slim_pix_nil);
	if (in_pane->fPageFramePix == slim_pix_nil)
		return slim_false;
	page_frame = TPageDepot_LocateItem(self, in_pane->fPageFramePix);
	outline_pix = page_frame->fOutlinePix;
	TPageDepot_UnlocateItem(self, in_pane->fPageFramePix);
	if (outline_pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(outline, outline_pix);
		SLIM_ASSERT(item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
		element_pix = item->fEditorElement;
		TPageOutline_UnlocateItem(outline, outline_pix);
	} else {
		element_pix = slim_pix_nil;
	}
	if (element_pix != slim_pix_nil && TPageEditor_ElementIsDescendantOfRoot(editor, element_pix)) {
		slim_memset(&event, 0, sizeof(TPageEvent));
		event.u.Object.fTarget = element_pix;
		event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_LOAD];
		event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
		TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
		return slim_true;
	} else {
		page_frame = TPageDepot_LocateItem(self, in_pane->fPageFramePix);
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ONLOAD_DONE;
		TPageDepot_UnlocateItem(self, in_pane->fPageFramePix);
		return TPageDepot_CheckDocumentOnload(self);
	}
}

static slim_bool
TPageDepot_FireFrameOnload(TPageDepot *self, TBrowserPane *in_pane)
{
	TPageOutline *outline = TBrowserPane_PageOutline(self->fPane);
	TPageEditor *editor = TBrowserPane_PageEditor(self->fPane);
	TPageEvent event;
	slim_pix outline_pix, element_pix;
	TOutlineItem_Element *outline_item;

	outline_pix = in_pane->fFramePix;

	SLIM_ASSERT(TPageOutline_ItemTypeID(outline, outline_pix) == SLIM_OUTLINE_TYPEID_ELEMENT);
	outline_item = TPageOutline_LocateItem(outline, outline_pix);
	element_pix = outline_item->fEditorElement;
	TPageOutline_UnlocateItem(outline, outline_pix);
	if (element_pix == slim_pix_nil)
		return slim_false;
	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Object.fTarget = element_pix;
	event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_LOAD];
	event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
	TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
	return slim_true;
}

void
TPageDepot_AbortOnload(TPageDepot *self, TBrowserPane *in_pane)
{
	TPageFrameBase *page_frame;

	SLIM_ASSERT(self->fFlag & SLIM_DEPOT_STARTED);
	SLIM_ASSERT(in_pane->fPageFramePix != slim_pix_nil);
	if (in_pane->fPageFramePix != slim_pix_nil) {
		page_frame = TPageDepot_LocateItem(self, in_pane->fPageFramePix);
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ONLOAD_DONE;
		TPageDepot_UnlocateItem(self, in_pane->fPageFramePix);
		TPageDepot_CheckDocumentOnload(self);
	}
}

slim_int
TPageDepot_LoadEventDefaultAction(TPageDepot *self, TPageEvent *in_event, slim_int *out_sleep)
{
	slim_int bind_type;
	TBrowserPane *pane, *parent_pane;
	slim_pix element_pix, page_frame_pix;
	TPageFrameBase *page_frame;
	TPageEditor *editor = TBrowserPane_PageEditor(self->fPane);

	*out_sleep = SLIM_INT_MAX;
	element_pix = in_event->u.Object.fTarget;
	if (element_pix == slim_pix_nil)
		return SLIM_E_OK;
	bind_type = TPageEditor_ElementBindType(editor, element_pix);
	switch(bind_type) {
	case SLIM_EDITOR_BIND_ROOT:
	case SLIM_EDITOR_BIND_FRAMESET:
		SLIM_ASSERT(element_pix == editor->fElementRoot);
		pane = self->fPane;
		parent_pane = pane->fParent;
		if (parent_pane == slim_nil)
			break;
		if (pane->fFramePix != slim_pix_nil) {
			if (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
				/* IFRAME */
				if (TPageDepot_FireIFrameOnload(&parent_pane->fPageDepot, pane))
					*out_sleep = 0;
			} else {
				/* FRAME */
				/* find frameset root */
				while(parent_pane != slim_nil) {
					if (parent_pane->fPaneFlag & SLIM_PANE_FRAMESET_ROOT) {
						if (TPageDepot_FireFrameOnload(&parent_pane->fPageDepot, pane))
							*out_sleep = 0;
						break;
					}
					SLIM_ASSERT(parent_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST);
					parent_pane = parent_pane->fParent;
				}
			}
		}
		break;
	case SLIM_EDITOR_BIND_NONE:
		/* element may be unchained */
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_FRAME:
		page_frame_pix = TPageDepot_FindPageFrameByElement(self, element_pix);
		if (page_frame_pix != slim_pix_nil) {
			page_frame = TPageDepot_LocateItem(self, page_frame_pix);
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ONLOAD_DONE;
			TPageDepot_UnlocateItem(self, page_frame_pix);
			TPageDepot_CheckDocumentOnload(self);
		}
		break;
	}
	return SLIM_E_OK;
}

static void
TPageDepot_NotifyDeleteNamedMap(TPageDepot *self, slim_pix in_named_map_pix)
{
	slim_pix pix, listener_pix;
	TPageEventTarget *target;
	TPageEventListener_UseMap *listener;
	slim_bool found;

	pix = TPageDepot_LastChild(self, self->fEventTargetList);
	while (pix != slim_pix_nil) {
		found = slim_false;
		target = TPageDepot_LocateItem(self, pix);
		if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_USEMAP) {
			listener_pix = TPageDepot_FindEventListenerByType(self, pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP);
			if (listener_pix != slim_pix_nil) {
				listener = TPageDepot_LocateItem(self, listener_pix);
				if (listener->fMap == in_named_map_pix) {
					listener->fMap = slim_pix_nil;
					found = slim_true;
				}
				TPageDepot_UnlocateItem(self, listener_pix);
			}
		}
		TPageDepot_UnlocateItem(self, pix);
		if (found) {
			TPageDepot_DeleteUsemapAreaInstance(self, pix);
		}
		pix = TPageDepot_PrevItem(self, pix);
	}
}

void
TPageDepot_DeleteNamedMapByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix pix, next_pix;
	TPageNamedMap *item;

	pix = TPageDepot_FirstChild(self, self->fNamedMapList);
	while (pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, pix);
		item = TPageDepot_LocateItem(self, pix);
		if (item->fElementPix == in_element_pix) {
			if (item->fName != slim_nil) {
				TFixedString_Delete(item->fName);
			}
			TPageDepot_UnlocateItem(self, pix);
			TPageDepot_NotifyDeleteNamedMap(self, pix);
			TPageDepot_RemoveItem(self, pix);
		} else {
			TPageDepot_UnlocateItem(self, pix);
		}
		pix = next_pix;
	}
}

void
TPageDepot_TidyNamedMapList(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageNamedMap *item;

	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fNamedMapList, &visit)) {
		item = TDepotTree_VisitFirstChild(tree, &visit);
		while (item != slim_nil) {
			if (item->fName != slim_nil) {
				TFixedString_Delete(item->fName);
			}
			item = TDepotTree_VisitNext(tree, &visit);
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

slim_pix
TPageDepot_FindNamedMapByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix pix, next_pix;
	TPageNamedMap *item;

	pix = TPageDepot_FirstChild(self, self->fNamedMapList);
	while (pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, pix);
		item = TPageDepot_LocateItem(self, pix);
		if (item->fElementPix == in_element_pix) {
			TPageDepot_UnlocateItem(self, pix);
			return pix;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = next_pix;
	}
	return pix;
}

slim_pix
TPageDepot_FindEachNamedMapSS(TPageDepot *self, slim_char *in_s, slim_int in_len, slim_pix in_continue_pix)
{
	slim_pix pix;
	TPageNamedMap *item;
	slim_bool found;

	found = slim_false;
	if (in_continue_pix == slim_pix_nil) {
		pix = TPageDepot_FirstChild(self, self->fNamedMapList);
	} else {
		pix = TPageDepot_NextItem(self, in_continue_pix);
	}
	while (pix != slim_pix_nil) {
		item = TPageDepot_LocateItem(self, pix);
		if (item->fName != slim_nil && TFixedString_IEqualSS(item->fName, in_s, in_len))
			found = slim_true;
		TPageDepot_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageDepot_NextItem(self, pix);
	}
	return pix;
}

slim_pix
TPageDepot_FindEachNamedMapFS(TPageDepot *self, TFixedString in_fs, slim_pix in_continue_pix)
{
	slim_char *s;
	slim_int len;
	slim_pix pix;

	s = TFixedString_Locate(in_fs);
	len = TFixedString_Length(in_fs);
	pix = TPageDepot_FindEachNamedMapSS(self, s, len, in_continue_pix);
	TFixedString_Unlocate(in_fs);
	return pix;
}

slim_pix
TPageDepot_NewMapArea(TPageDepot *self, slim_pix in_map, slim_pix in_editor_element_pix,
					  slim_char *in_shape, slim_int in_shape_len, slim_char *in_coords, slim_int in_coords_len,
					  slim_bool in_href, slim_bool in_nohref)
{
	slim_int type, coords, i;
	slim_pix pix;
	TPageMapArea *area;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TPageEventTarget *event_target;
	slim_split_ss ss[2];

	editor = TPageDepot_PageEditor(self);

	coords = 0;
	if (slim_ss_istreq_ss(in_shape, in_shape_len, SLIM_SS("default"))) {
		type = SLIM_PAGENAMEDMAP_AREA_DEFAULT;
	} else if (slim_ss_istreq_ss(in_shape, in_shape_len, SLIM_SS("circle"))) {
		type = SLIM_PAGENAMEDMAP_AREA_CIRCLE;
		coords = 3;
	} else if (slim_ss_iprefix_ss(in_shape, in_shape_len, SLIM_SS("poly"))) {
		type = SLIM_PAGENAMEDMAP_AREA_POLY;
		SLIM_SPLIT_SS_SET(ss[0], in_coords, in_coords_len);
		/* check polygon node count, but TPageEventTarget_Area size must be within VALID_PIX_SIZE */
		while(slim_spltoken_delim(ss, SLIM_T(",")) && (SLIM_DEPOT_MAXPOLYCOORDS >= coords))
			coords++;
		if (coords > 0 && SLIM_POSITIVE_MOD(coords, 2))
			coords--;
		if (coords < 6)
			coords=6;
	} else {
		/* other word or missing, treat as rect */
		type = SLIM_PAGENAMEDMAP_AREA_RECT;
		coords = 4;
	}
	pix = TPageDepot_NewItem(self, SLIM_OFFSETOF(TPageMapArea, fCoords[coords]));
	if (pix == slim_pix_nil)
		return slim_false;
	area = TPageDepot_LocateItem(self, pix);
	area->fType = type;
	area->fEditorElement = in_editor_element_pix;
	area->fHref = in_href;
	area->fNoHref = in_nohref;
	area->fCoordsLen = coords;
	SLIM_SPLIT_SS_SET(ss[0], in_coords, in_coords_len);
	for (i = 0; i < coords; i++) {
		SLIM_ASSERT(coords>=2);
		area->fCoords[i] = 0;
		if (slim_spltoken_delim(ss, SLIM_T(", "))){
			area->fCoords[i] = slim_www_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
		}else{
			area->fCoords[i] = area->fCoords[i%2];
		}
	}
	if (type == SLIM_PAGENAMEDMAP_AREA_RECT){
		if (area->fCoords[0] > area->fCoords[2]){
			i = area->fCoords[0];
			area->fCoords[0] = area->fCoords[2];
			area->fCoords[2] = i;
		}
		if (area->fCoords[1] > area->fCoords[3]){
			i = area->fCoords[1];
			area->fCoords[1] = area->fCoords[3];
			area->fCoords[3] = i;
		}
	}
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, in_map, pix);
	element = TPageEditor_LocateItem(editor, in_editor_element_pix);
	/* <A href="hoge" style="display:none"> or <AREA nohref> does not create an event target */
	if (element->fEventTarget != slim_pix_nil) {
		event_target = TPageDepot_LocateItem(self, element->fEventTarget);
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_MAPANCHOR;
		TPageDepot_UnlocateItem(self, element->fEventTarget);
	}
	TPageEditor_UnlocateItem(editor, in_editor_element_pix);
	return pix;
}

slim_pix
TPageDepot_FindMapArea(TPageDepot *self, slim_pix in_map_pix, slim_int in_x, slim_int in_y, slim_pix in_etarget_pix)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageMapArea *area;
	TPageEventTarget *event_target;
	slim_pix pix, element_pix;
	TRect r;
	slim_int numer_w, numer_h, denom_w, denom_h, doc_w, doc_h, disp_w, disp_h;
	slim_int i, j, hits, xi, yi, xj, yj, dx, dy, rx, ry;

	event_target = TPageDepot_LocateItem(self, in_etarget_pix);
	element_pix = event_target->fEditorElement;
	TPageDepot_UnlocateItem(self, in_etarget_pix);

	/* determine shrink rate */
	doc_w = doc_h = -1;
	TPageDepot_EventTargetDocSizeInfo(self, element_pix, &doc_w, &doc_h, &disp_w, &disp_h);
	if (doc_w > 0 && disp_w > 0) {
		numer_w = disp_w;
		denom_w = doc_w;
	} else {
		numer_w = denom_w = 1;
	}
	if (doc_h > 0 && disp_h > 0) {
		numer_h = disp_h;
		denom_h = doc_h;
	} else {
		numer_h = denom_h = 1;
	}

	/* Ugh!: you had better shrink target coords rather enlarge (in_x, in_y) */
	if (numer_w != denom_w) {
		in_x = slim_www_adjust_coord2(in_x, denom_w, numer_w);
	}
	if (numer_h != denom_h) {
		in_y = slim_www_adjust_coord2(in_y, denom_h, numer_h);
	}
	if (TBrowserPane_NeedAdjustMag(self->fPane)) {
		in_x = TBrowserPane_MagToInternal(self->fPane, in_x);
		in_y = TBrowserPane_MagToInternal(self->fPane, in_y);
	}
	pix = slim_pix_nil;
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, in_map_pix, &visit)) {
		area = TDepotTree_VisitFirstChild(tree, &visit);
		while (area != slim_nil) {
			/* check x, y according to type */
			switch (area->fType) {
			case SLIM_PAGENAMEDMAP_AREA_DEFAULT:
				/* no check, whole element is the target area */
				goto found;
			case SLIM_PAGENAMEDMAP_AREA_RECT:
				/* in the rect */
				TRect_SetXYXY(&r, area->fCoords[0], area->fCoords[1], area->fCoords[2], area->fCoords[3]);
				if (TRect_IsPointIn(&r, in_x, in_y))
					goto found;
				break;
			case SLIM_PAGENAMEDMAP_AREA_CIRCLE:
				/* in the circle */
				if (((in_x - area->fCoords[0])*(in_x - area->fCoords[0]) +
					(in_y - area->fCoords[1])*(in_y - area->fCoords[1])) < (area->fCoords[2] * area->fCoords[2])) {
					goto found;
				}
				break;
			case SLIM_PAGENAMEDMAP_AREA_POLY:
				/* in the poly */
				if (area->fCoordsLen < 6)
					break;
				hits = 0;
				for (i = 0; i < area->fCoordsLen; i += 2) {
					j = (i + 2) % area->fCoordsLen;
					xi = area->fCoords[i];
					yi = area->fCoords[i + 1];
					xj = area->fCoords[j];
					yj = area->fCoords[j + 1];
					dx = xj - xi;
					dy = yj - yi;
					rx = in_x - xi;
					ry = in_y - yi;

					/* ignore horizontal verse */
					if (dy != 0) {
						/* check half horizontal line from the point can cross with verse or not */
						/* special case point is on the verse */
						if (yi == in_y)
							ry--;
						if (yj == in_y)
							dy++;
						if (((ry >= 0 && dy >= 0) || (ry < 0 && dy < 0)) && /* same sign */
							(SLIM_ABS(ry) <= SLIM_ABS(dy)) &&			/* y vector of d is bigger */
							(SLIM_ABS(ry) * dx) > (SLIM_ABS(dy) * rx)){ /* gradient of d is smaller */
							hits++;
						}
					}
				}
				if (SLIM_POSITIVE_MOD(hits, 2) != 0)
					goto found;
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
			area = TDepotTree_VisitNext(tree, &visit);
			continue;
		found:
			/* if no href is specified, treat the area as mask (return slim_nil == not selected) */
			if (!area->fNoHref) {
				pix = TDepotTreeVisit_CurrentPix(&visit);
			}
			break;
		}
	}
	TDepotTree_EndVisit(tree, &visit);
	return pix;
}

void 
TpageDepot_DeleteMapAreaByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix pix, map_pix, next_pix, next_map_pix;
	TPageMapArea *area;
	map_pix = TPageDepot_FirstChild(self, self->fNamedMapList);
	while (map_pix != slim_pix_nil) {
		next_map_pix = TPageDepot_NextItem(self, map_pix);
		pix = TPageDepot_FirstChild(self, map_pix);
		while (pix != slim_pix_nil) {
			next_pix = TPageDepot_NextItem(self, pix);
			area = TPageDepot_LocateItem(self, pix);
			if (area->fEditorElement == in_element_pix) {
				TPageDepot_UnlocateItem(self, pix);
				TPageDepot_RemoveItem(self, pix);
				return;
			}
			TPageDepot_UnlocateItem(self, pix);
			pix = next_pix;
		}
		map_pix = next_map_pix;
	}
}

void
TPageDepot_DeleteMapAreaList(TPageDepot *self, slim_pix in_root_pix)
{
	slim_pix pix, next_pix;
	pix = TPageDepot_FirstChild(self, in_root_pix);
	while (pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, pix);
		TPageDepot_RemoveItem(self, pix);
		pix = next_pix;
	}
}

slim_pix
TPageDepot_NewNamedMap(TPageDepot *self, slim_char *in_name, slim_int in_name_len,
					   slim_pix in_element_pix)
{
	slim_pix pix;
	TFixedString name;
	TPageNamedMap *item;

	pix = TPageDepot_NewItem(self, sizeof(TPageNamedMap));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	name = FixedString_NewSS(in_name, in_name_len);
	if (name == slim_nil) {
		TPageDepot_RemoveItem(self, pix);
		return slim_pix_nil;
	}
	item = TPageDepot_LocateItem(self, pix);
	item->fName = name;
	item->fElementPix = in_element_pix;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fNamedMapList, pix);
	return pix;
}

slim_pix
TPageDepot_NewOrOverrideNamedMap(TPageDepot *self, slim_char *in_name, slim_int in_name_len,
								 slim_pix in_element_pix)
{
	slim_pix pix;
	TFixedString name;
	TPageNamedMap *item;

	pix = TPageDepot_FindNamedMapByElement(self, in_element_pix);
	if (pix == slim_pix_nil) {
		return TPageDepot_NewNamedMap(self, in_name, in_name_len, in_element_pix);
	}
	name = FixedString_NewSS(in_name, in_name_len);
	if (name == slim_nil)
		return slim_pix_nil;
	item = TPageDepot_LocateItem(self, pix);
	if (item->fName != slim_nil) {
		TFixedString_Delete(item->fName);
	}
	item->fName = name;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_bool
TPageDepot_FireOnScroll(TPageDepot *self, TBrowserPane *in_pane)
{
	TPageEditor *editor = TBrowserPane_PageEditor(self->fPane);
	TPageEvent event;
	slim_pix element_pix;

	element_pix = TPageEditor_Root(editor);

	if (element_pix == slim_pix_nil)
		return slim_false;
	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Object.fTarget = editor->fElementRoot;
	event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_SCROLL];
	event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
	TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
	return slim_true;
}

static slim_bool
TPageEvent_Clone(TBrowserPane *in_pane, TPageEvent *self, TPageEvent *in_event)
{
	slim_bool cloned;

	if (in_event->u.Object.fCloneProc) {
		cloned = (*in_event->u.Object.fCloneProc)(in_pane, self, in_event);
	} else {
		slim_memcpy(self, in_event, sizeof(TPageEvent));
		cloned = slim_true;
	}

	return cloned;
}

void
TPageEvent_Tidy(TBrowserPane *in_pane, TPageEvent *self)
{
	if (self->u.Object.fTidyProc)
		(*self->u.Object.fTidyProc)(in_pane, self);
}
