/*
	slim_pmaker_html_mutation.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/www/npglue.h>
#endif

#undef SLIM_CONFIG_DEBUG_MUTATION

static void THTMLPageMaker_RequestPartialFormat(THTMLPageMaker *self, slim_pix in_pix, slim_bool is_in_select);
static void THTMLPageMaker_AbortPartial(THTMLPageMaker *self);
static slim_bool THTMLPageMaker_UnPageMakeDone(THTMLPageMaker *self, slim_int in_flag);

#ifdef STB_PATCHES_182
static void THTMLPageMaker_NotifyIfVisible(TPageMaker*,slim_pix, TCSSPropInfo* ,slim_char* ,slim_int);
#endif

slim_bool
THTMLMutateManager_Initialize(THTMLMutateManager *self)
{
	slim_pix pix;

	if (!TTree_Initialize(&self->fTree))
		return slim_false;
	pix = TTree_ZeroNewItem(&self->fTree, 1);
	if (!pix) {
		TTree_Finalize(&self->fTree);
		return slim_false;
	}
	TTree_SetRoot(&self->fTree, pix);
	return slim_true;
}

void
THTMLMutateManager_Finalize(THTMLMutateManager *self)
{
	TTree_Finalize(&self->fTree);
}

static slim_pix
THTMLMutateManager_NewInsert(THTMLMutateManager *self, slim_pix in_parent_pix, slim_pix in_before_this,
	slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	THTMLMutateState *item;
	slim_pix pix;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(THTMLMutateState));
	if (!pix)
		return slim_pix_nil;
	item = TTree_LocateItem(&self->fTree, pix);
	item->fType = SLIM_HTMLMUTATE_INSERT;
	item->fState = SLIM_HTMLMUTATE_STATE_WAIT_START;
	item->fParentPix = in_parent_pix;
	item->fBeforeThis = in_before_this;
	item->fChildStartPix = in_child_start_pix;
	item->fChildEndPix = in_child_end_pix;
	item->fRequester = in_requester;
	TInvokerInfo_Duplicate(&item->fInvokerInfo, in_invoker);
	TTree_UnlocateItem(&self->fTree, pix);
	TTree_ChainChildLast(&self->fTree, TTree_Root(&self->fTree), pix);
	return pix;
}

static slim_pix
THTMLMutateManager_NewReplace(THTMLMutateManager *self, slim_pix in_parent_pix, slim_pix in_child_start_pix,
	slim_pix in_child_end_pix, slim_pix in_old_start_pix, slim_pix in_old_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	THTMLMutateState *item;
	slim_pix pix;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(THTMLMutateState));
	if (!pix)
		return slim_pix_nil;
	item = TTree_LocateItem(&self->fTree, pix);
	item->fType = SLIM_HTMLMUTATE_REPLACE;
	item->fState = SLIM_HTMLMUTATE_STATE_WAIT_START;
	item->fParentPix = in_parent_pix;
	item->fBeforeThis = in_old_start_pix;
	item->fChildStartPix = in_child_start_pix;
	item->fChildEndPix = in_child_end_pix;
	item->fOldStartPix = in_old_start_pix;
	item->fOldEndPix = in_old_end_pix;
	item->fRequester = in_requester;
	TInvokerInfo_Duplicate(&item->fInvokerInfo, in_invoker);
	TTree_UnlocateItem(&self->fTree, pix);
	TTree_ChainChildLast(&self->fTree, TTree_Root(&self->fTree), pix);
	return pix;
}

static slim_pix
THTMLMutateManager_NewReplaceElement(THTMLMutateManager *self, slim_pix in_parent_pix, slim_int in_replace_type,
		slim_pix in_partial_root_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	THTMLMutateState *item;
	slim_pix pix;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(THTMLMutateState));
	if (!pix)
		return slim_pix_nil;
	item = TTree_LocateItem(&self->fTree, pix);
	item->fType = SLIM_HTMLMUTATE_REPLACE_ELEMENT;
	item->fReplaceType = in_replace_type;
	item->fState = SLIM_HTMLMUTATE_STATE_WAIT_START;
	item->fParentPix = in_parent_pix;
	item->fPartialRootPix = in_partial_root_pix;
	item->fChildStartPix = in_child_start_pix;
	item->fChildEndPix = in_child_end_pix;
	item->fRequester = in_requester;
	TInvokerInfo_Duplicate(&item->fInvokerInfo, in_invoker);
	TTree_UnlocateItem(&self->fTree, pix);
	TTree_ChainChildLast(&self->fTree, TTree_Root(&self->fTree), pix);
	return pix;
}

static slim_pix
THTMLMutateManager_NewRemove(THTMLMutateManager *self, slim_pix in_parent_pix, slim_pix in_start_pix, slim_pix in_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	THTMLMutateState *item;
	slim_pix pix;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(THTMLMutateState));
	if (!pix)
		return slim_pix_nil;
	item = TTree_LocateItem(&self->fTree, pix);
	item->fType = SLIM_HTMLMUTATE_REMOVE;
	item->fState = SLIM_HTMLMUTATE_STATE_WAIT_START;
	item->fParentPix = in_parent_pix;
	item->fOldStartPix = in_start_pix;
	item->fOldEndPix = in_end_pix;
	item->fRequester = in_requester;
	TInvokerInfo_Duplicate(&item->fInvokerInfo, in_invoker);
	TTree_UnlocateItem(&self->fTree, pix);
	TTree_ChainChildLast(&self->fTree, TTree_Root(&self->fTree), pix);
	return pix;
}

static slim_pix
THTMLMutateManager_NewStyle(THTMLMutateManager *self, slim_pix in_child_pix, slim_opaque in_requester, slim_int in_flag, TInvokerInfo *in_invoker)
{
	THTMLMutateState *item;
	slim_pix pix;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(THTMLMutateState));
	if (!pix)
		return slim_pix_nil;
	item = TTree_LocateItem(&self->fTree, pix);
	item->fType = SLIM_HTMLMUTATE_STYLE;
	item->fFlag = in_flag;
	item->fState = SLIM_HTMLMUTATE_STATE_WAIT_START;
	item->fChildStartPix = in_child_pix;
	item->fChildEndPix = in_child_pix;
	item->fRequester = in_requester;
	TInvokerInfo_Duplicate(&item->fInvokerInfo, in_invoker);
	TTree_UnlocateItem(&self->fTree, pix);
	TTree_ChainChildLast(&self->fTree, TTree_Root(&self->fTree), pix);
	return pix;
}

static void
THTMLPageMaker_MutateChangeToReplace(THTMLPageMaker *self, THTMLMutateState *inout_item)
{
	slim_pix pix, end_form_pix, last_pix;

	pix = inout_item->fParentPix;
	switch(inout_item->fReplaceType & SLIM_NETDOC_REPLACE_WHERE_MASK) {
	default:
		SLIM_ASSERT(slim_false);
		/* through */
	case SLIM_NETDOC_REPLACE_WHERE_INNER:
#ifdef STB_PATCHES_234
		end_form_pix = TPageOutline_FindHTMLEndForm(THTMLPageMaker_PageOutline(self), pix);
		if (end_form_pix != slim_pix_nil) {
			last_pix = TPageMaker_PrevItem(self, end_form_pix);
		} else {
			last_pix = TPageMaker_LastChild(self, pix);
		}
		inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
		inout_item->fParentPix = pix;
		inout_item->fOldStartPix = TPageMaker_FirstChild(self, pix);
		inout_item->fOldEndPix = last_pix;
		inout_item->fBeforeThis = inout_item->fOldStartPix;
#else
		{
			slim_pix first_pix;
			first_pix = TPageMaker_FirstChild(self, pix);
			end_form_pix = TPageOutline_FindHTMLEndForm(THTMLPageMaker_PageOutline(self), pix);
			if (end_form_pix != slim_pix_nil) {
				if (first_pix == end_form_pix)
					first_pix = last_pix = slim_pix_nil;
				else
					last_pix = TPageMaker_PrevItem(self, end_form_pix);
			} else {
				last_pix = TPageMaker_LastChild(self, pix);
			}
			inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
			inout_item->fParentPix = pix;
			inout_item->fOldStartPix = first_pix;
			inout_item->fOldEndPix = last_pix;
			inout_item->fBeforeThis = inout_item->fOldStartPix;
		}
#endif
		break;
	case SLIM_NETDOC_REPLACE_WHERE_OUTER:
		inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
		inout_item->fParentPix = TPageMaker_ParentItem(self, pix);
		inout_item->fOldStartPix = pix;
		inout_item->fOldEndPix = pix;
		inout_item->fBeforeThis = inout_item->fOldStartPix;
		break;
	case SLIM_NETDOC_REPLACE_WHERE_BEFOREBEGIN:
		inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
		inout_item->fParentPix = TPageMaker_ParentItem(self, pix);
		inout_item->fOldStartPix = slim_pix_nil;
		inout_item->fOldEndPix = slim_pix_nil;
		inout_item->fBeforeThis = pix;
		break;
	case SLIM_NETDOC_REPLACE_WHERE_AFTERBEGIN:
		inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
		inout_item->fParentPix = pix;
		inout_item->fOldStartPix = slim_pix_nil;
		inout_item->fOldEndPix = slim_pix_nil;
		inout_item->fBeforeThis = TPageMaker_FirstChild(self, pix);
		break;
	case SLIM_NETDOC_REPLACE_WHERE_BEFOREEND:
		inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
		TPageOutline_PrepareHTMLAppendChild(THTMLPageMaker_PageOutline(self), pix, &inout_item->fParentPix, &inout_item->fBeforeThis);
		inout_item->fOldStartPix = slim_pix_nil;
		inout_item->fOldEndPix = slim_pix_nil;
		break;
	case SLIM_NETDOC_REPLACE_WHERE_AFTEREND:
		inout_item->fType = SLIM_HTMLMUTATE_REPLACE;
		inout_item->fParentPix = TPageMaker_ParentItem(self, pix);
		inout_item->fOldStartPix = slim_pix_nil;
		inout_item->fOldEndPix = slim_pix_nil;
		inout_item->fBeforeThis = TPageMaker_NextItem(self, pix);
		break;
	}
}

slim_pix
THTMLPageMaker_NodeEditorPix(THTMLPageMaker *self, slim_pix in_outline_pix)
{
	THTMLBox *item;
	slim_pix editor_pix;

	if (!in_outline_pix)
		return slim_pix_nil;
	item = TPageMaker_LocateItem(self, in_outline_pix);
	switch (item->uObject.fBase.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		editor_pix = item->uElement.fBase.fEditorElement;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		editor_pix = item->uText.fEditorTextNode;
		break;
	default:
		editor_pix = slim_pix_nil;
		break;
	}
	TPageMaker_UnlocateItem(self, in_outline_pix);
	return editor_pix;
}

slim_pix
THTMLPageMaker_CalcNextEditorPix(THTMLPageMaker *self, slim_pix in_partial_root_pix)
{
	slim_pix pix, editor_pix, child_pix;
	TPageEditor *editor;
	TEditorItem *item;
	slim_bool has_generated, is_after;

	pix = TPageMaker_NextItem(self, in_partial_root_pix);
	while(pix) {
		editor_pix = THTMLPageMaker_NodeEditorPix(self, pix);
		if (editor_pix)
			return editor_pix;
		pix = TPageMaker_NextItem(self, pix);
	}
	pix = TPageMaker_ParentItem(self, in_partial_root_pix);
	if (pix) {
		editor_pix = THTMLPageMaker_NodeEditorPix(self, pix);
		if (editor_pix) {
			editor = THTMLPageMaker_PageEditor(self);
			item = TPageEditor_LocateItem(editor, editor_pix);
			has_generated = (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT)
				&& (item->uElement.fElementFlag & SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_AFTER);
			TPageEditor_UnlocateItem(editor, editor_pix);
			if (has_generated) {
				child_pix = TPageEditor_LastChild(editor, editor_pix);
				item = TPageEditor_LocateItem(editor, child_pix);
				is_after = (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) &&
					(item->uObject.fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_AFTER);
				TPageEditor_UnlocateItem(editor, child_pix);
				if (is_after)
					return child_pix;
			}
		}
	}
	return slim_pix_nil;
}

void
THTMLPageMaker_CalcNextBoxPix(THTMLPageMaker *self, slim_pix in_partial_root_pix, TEditorBeforeThis *out_before_this)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	slim_pix editor_pix, box_pix, element_pix, inline_pix;
	TEditorItem_Inline *inline_item;
	TEditorItem_OpenInline *open_inline;

	TEditorBeforeThis_Initialize(out_before_this);

	element_pix = THTMLPageMaker_NodeEditorPix(self, TPageMaker_ParentItem(self, in_partial_root_pix));
	if (!element_pix)
		return;
	if (TPageEditor_ItemTypeID(editor, element_pix) != SLIM_EDITOR_TYPEID_ELEMENT) {
		SLIM_ASSERT(slim_false);
		return;
	}
	out_before_this->fPartialBlockPix = TPageEditor_ElementSelfOrAncestorBlock(editor, element_pix, slim_nil);
	if (out_before_this->fPartialBlockPix == slim_pix_nil)
		return;
	editor_pix = THTMLPageMaker_CalcNextEditorPix(self, in_partial_root_pix);
	while(editor_pix) {
		box_pix = TPageEditor_NodeBoxPixAsBeforeThis(editor, editor_pix);
		if (box_pix) {
			out_before_this->fBoxPix = box_pix;
			return;
		}
		editor_pix = TPageEditor_NextItem(editor, editor_pix);
	}
	if (TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_INLINE) {
		inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
		inline_item = TPageEditor_LocateItem(editor, inline_pix);
		open_inline = TPageEditor_LocateItem(editor, inline_item->fParagraphItem);
		SLIM_ASSERT(open_inline->fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE);
		box_pix = open_inline->fCloseInline;
		TPageEditor_UnlocateItem(editor, inline_item->fParagraphItem);
		TPageEditor_UnlocateItem(editor, inline_pix);
	} else {
		box_pix = slim_pix_nil;
	}
	out_before_this->fBoxPix = box_pix;
}

/* unformat */

void
THTMLPageMaker_StartUnformat(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_parent_pix, slim_pix in_start_pix, slim_pix in_end_pix, slim_bool in_delete_element)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TOutlineItem_Element *item;
	slim_pix element_pix;

	SLIM_ASSERT(inout_state->fUnformatStartPix == slim_pix_nil);
	TPageOutlineTraverse_Initialize(&inout_state->fTraverseUnformat, in_start_pix, SLIM_DOWN);
	inout_state->fUnformatStartPix = in_start_pix;
	inout_state->fUnformatEndPix = in_end_pix;
	inout_state->fDeleteElement = in_delete_element;
	inout_state->fStateFlag &= ~SLIM_HTMLMAKER_UNFORMAT_INSELECT;

	element_pix = editor->fElementRoot;
	if (in_parent_pix != slim_pix_nil) {
		item = TPageMaker_LocateItem(self, in_parent_pix);
		if (item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && item->fEditorElement != slim_pix_nil)
			element_pix = item->fEditorElement;
		TPageMaker_UnlocateItem(self, in_parent_pix);
	}
	TPageEditor_AbortFormatElement(editor, element_pix);
	editor->fEditorFlag |= SLIM_EDITOR_INHIBIT_FORMAT_PROGRESS;
}

static void
THTMLPageMaker_AbortUnformat(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);

	SLIM_ASSERT(inout_state->fUnformatStartPix != slim_pix_nil);
	inout_state->fUnformatStartPix = slim_pix_nil;
	inout_state->fUnformatEndPix = slim_pix_nil;
	inout_state->fDeleteElement = slim_false;
	editor->fEditorFlag &= ~SLIM_EDITOR_INHIBIT_FORMAT_PROGRESS;
	/* AbortFormatElement? */
}

void
THTMLPageMaker_UnformatGeneratedContent(THTMLPageMaker *self, slim_int in_pseudo_id, slim_pix in_element_pix)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TPageDepot *depot = TPageEditor_PageDepot(editor);
	slim_int variant_flag;
	TEditorItem_Element *editor_element;
	slim_bool has_generated, is_generated;
	slim_pix child_pix, text_pix, next_child_pix;
	slim_int item_off, item_len;

	/* Unformat generated content */
	editor_element = TPageEditor_LocateItem(editor, in_element_pix);
	if (in_pseudo_id == SLIM_TKID_CSSPD_before) {
		has_generated = (editor_element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_BEFORE);
		editor_element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_BEFORE;
		variant_flag = SLIM_EDITOR_ELEMVARIANT_BEFORE;
	} else {
		SLIM_ASSERT(in_pseudo_id == SLIM_TKID_CSSPD_after);
		has_generated = (editor_element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_AFTER);
		editor_element->fElementFlag &= ~SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_AFTER;
		variant_flag = SLIM_EDITOR_ELEMVARIANT_AFTER;
	}
	TPageEditor_UnlocateItem(editor, in_element_pix);
	if (has_generated) {
		child_pix = TPageEditor_FirstChild(editor, in_element_pix);
		while (child_pix != slim_pix_nil) {
			next_child_pix = TPageEditor_NextItem(editor, child_pix);
			editor_element = TPageEditor_LocateItem(editor, child_pix);
			is_generated = (editor_element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) &&
				(editor_element->fType->fVariantFlag & variant_flag);
			TPageEditor_UnlocateItem(editor, child_pix);
			if (is_generated) {
				text_pix = TPageEditor_FirstChild(editor, child_pix);
				if (text_pix != slim_pix_nil) {
					TEditorItem *editor_item;
					SLIM_ASSERT(TPageEditor_ItemTypeID(editor, text_pix) == SLIM_EDITOR_TYPEID_TEXTNODE);
					editor_item = TPageEditor_LocateItem(editor, text_pix);
					item_off = editor_item->uTextNode.fText.off;
					item_len = editor_item->uTextNode.fText.len;
					TPageEditor_UnlocateItem(editor, text_pix);
					TPageOutline_FreeContentString(THTMLPageMaker_PageOutline(self), item_off, item_len);
					TPageEditor_TextNodeDeleteBoxPix(editor, text_pix);
					TPageEditor_DeleteTextNode(editor, text_pix);
				}
				TPageEditor_ElementDeleteCloseBoxPix(editor, child_pix);
				TPageEditor_ElementDeleteBoxPix(editor, child_pix);
				TPageEditor_ElementInvalidateEventTarget(editor, child_pix);
				TPageDepot_DeleteNamedMapByElement(depot, child_pix);
				TPageEditor_ElementDeleteEventTarget(editor, child_pix);
				TPageEditor_DeleteElement(editor, child_pix);
			}
			child_pix = next_child_pix;
			if (child_pix == slim_pix_nil)
				break;
		}
	}
}

void
THTMLPageMaker_UnformatOpenElement(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_pix, THTMLBox *in_box)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TPageDepot *depot = TPageEditor_PageDepot(editor);
	TPageImage *page_image;
	THTMLElementInfo *element_info;
	slim_pix element_pix;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	SLIM_ASSERT(element_info != slim_nil);
	switch (element_info->fBase.fID) {
	case SLIM_TKID_HTEL_img:
		if (in_box->uImageElement.fPageImage != slim_pix_nil) {
			page_image = TPageDepot_LocateItem(depot, in_box->uImageElement.fPageImage);
			page_image->fImageElement = slim_pix_nil;
			TPageDepot_UnlocateItem(depot, in_box->uImageElement.fPageImage);
		}
		break;
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_textarea:
	case SLIM_TKID_HTEL_button:
		if (in_box->uInputElement.fPageImage != slim_pix_nil) {
			SLIM_ASSERT(element_info->fBase.fID == SLIM_TKID_HTEL_input);
			page_image = TPageDepot_LocateItem(depot, in_box->uInputElement.fPageImage);
			page_image->fImageElement = slim_pix_nil;
			TPageDepot_UnlocateItem(depot, in_box->uInputElement.fPageImage);
		}
		if (in_box->uInputElement.fPageInput != slim_pix_nil) {
			TPageDepot_UnchainPageInput(depot, in_box->uInputElement.fPageInput);
		}
		break;
	case SLIM_TKID_HTEL_output:
		if (in_box->uOutputElement.fPageOutput != slim_pix_nil) {
			TPageDepot_UnchainPageOutput(depot, in_box->uOutputElement.fPageOutput);
		}
		break;
	case SLIM_TKID_HTEL_select:
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_UNFORMAT_INSELECT;
		if (in_box->uInputElement.fPageInput != slim_pix_nil) {
			TPageDepot_UnchainPageInput(depot, in_box->uInputElement.fPageInput);
		}
		break;
	case SLIM_TKID_HTEL_option:
	case SLIM_TKID_HTEL_optgroup:
		inout_state->fStateFlag |= SLIM_HTMLMAKER_UNFORMAT_INSELECT;
		if (in_box->uInputElement.fPageInput != slim_pix_nil) {
			TPageDepot_UnchainPageInput(depot, in_box->uInputElement.fPageInput);
		}
		break;
	case SLIM_TKID_HTEL_iframe:
		if (in_box->uFrameElement.fPageFrame != slim_pix_nil) {
			TPageDepot_HidePageFrame(depot, in_box->uFrameElement.fPageFrame);
		}
		break;
	case SLIM_TKID_HTEL_embed:
		if (in_box->uEmbedElement.fPageEmbed != slim_pix_nil) {
			TPageDepot_HidePageEmbed(depot, in_box->uEmbedElement.fPageEmbed);
		}
		break;
	case SLIM_TKID_HTEL_progress:
		if (in_box->uProgElement.fPageProg != slim_pix_nil) {
			TPageDepot_HidePageProg(depot, in_box->uProgElement.fPageProg);
		}
		break;
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
		if (in_box->uEmbedElement.fPageEmbed != slim_pix_nil) {
			TPageDepot_HidePageEmbed(depot, in_box->uEmbedElement.fPageEmbed);
			if (in_box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_PREPARED) {
				in_box->uMediaElement.fState = SLIM_HTMLBOX_MEDIA_STATE_CREATED;
			}
		}
		break;
#endif
	case SLIM_TKID_HTEL_applet:
		if (in_box->uAppletElement.fPageEmbed != slim_pix_nil) {
			TPageDepot_HidePageEmbed(depot, in_box->uAppletElement.fPageEmbed);
		}
		break;
	case SLIM_TKID_HTEL_object:
		switch (in_box->uObjectElement.fObjectType) {
		case SLIM_TKID_HTEL_img:
			page_image = TPageDepot_LocateItem(depot, in_box->uObjectElement.u.fPageImage);
			page_image->fImageElement = slim_pix_nil;
			TPageDepot_UnlocateItem(depot, in_box->uObjectElement.u.fPageImage);
			break;
		case SLIM_TKID_HTEL_iframe:
			if (in_box->uObjectElement.u.fPageFrame != slim_pix_nil) {
				TPageDepot_HidePageFrame(depot, in_box->uObjectElement.u.fPageFrame);
			}
			break;
		case SLIM_TKID_HTEL_embed:
			if (in_box->uObjectElement.u.fPageEmbed != slim_pix_nil) {
				TPageDepot_HidePageEmbed(depot, in_box->uObjectElement.u.fPageEmbed);
			}
			break;
		case SLIM_TKID_HTEL_object:
			if (in_box->uObjectElement.u.fPageStandBy != slim_pix_nil) {
				TPageDepot_DeletePageStandBy(depot, in_box->uObjectElement.u.fPageStandBy);
				in_box->uObjectElement.u.fPageStandBy = slim_nil;
				in_box->uObjectElement.fObjectType = 0;
			}
			break;
		}
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
		in_box->uCanvasElement.fReplaced = slim_false;
		break;
#endif
	case SLIM_TKID_HTEL_body:
		depot->fFlag &= ~SLIM_DEPOT_ROOTELEM_LOOKEDUP;
		editor->fEditorFlag &= ~SLIM_EDITOR_ROOTISPREPARED;
		break;
	case SLIM_TKID_HTEL_frameset:
		if (TBrowserPane_EnablePseudoFrame(self->fBase.fPane)) {
			TPageEditor_DeletePseudoFrameSet(editor, in_box->uElement.fBase.fEditorElement);
		}
		break;
	case SLIM_TKID_HTEL_frame:
		if (TBrowserPane_EnablePseudoFrame(self->fBase.fPane)) {
			if (in_box->uFrameElement.fPageFrame != slim_pix_nil) {
				TPageDepot_HidePageFrame(depot, in_box->uFrameElement.fPageFrame);
			}
		}
		break;
	}
	if(!TPageDepot_IsInvalidCSSStyle(depot, in_box->uElement.fStyle)) {
		TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, in_box->uElement.fStyle);
	}
	in_box->uElement.fStyle = slim_pix_nil;
	element_pix = in_box->uElement.fBase.fEditorElement;
	if (element_pix != slim_pix_nil) {
		THTMLPageMaker_UnformatGeneratedContent(self, SLIM_TKID_CSSPD_before, element_pix);
		TPageEditor_ElementDeleteBoxPix(editor, element_pix);
		TPageEditor_ElementInvalidateEventTarget(editor, element_pix);
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_frameset:
			/* see THTMLPageMaker_OpenFRAMESET */
			{
				TPageOutline *outline = THTMLPageMaker_PageOutline(self);
				slim_pix parent_pix;
				TOutlineItem *parent;
				THTMLElementInfo *parent_info;
				parent_pix = TPageOutline_ParentItem(outline, in_pix);
				parent = TPageOutline_LocateItem(outline, parent_pix);
				parent_info = TOutlineItem_GetHTMLElementInfo(parent);
				TPageOutline_UnlocateItem(outline, parent_pix);
				if (parent_info == SLIM_TOKEN_HTEL_html) {
					if (TPageOutline_FindHTMLFrameSetElement(outline) == in_pix) {
						self->fPageMakerFlag &= ~SLIM_HTMLMAKER_FRAMING;
					}
				} else {
					if (TBrowserPane_EnablePseudoFrame(self->fBase.fPane)) {
						TPageEditor_UnchainItem(editor, element_pix);
					}
				}
			}
			break;
		case SLIM_TKID_HTEL_frame:
			if (TBrowserPane_EnablePseudoFrame(self->fBase.fPane)) {
				TPageEditor_UnchainItem(editor, element_pix);
			}
			break;
		}
		if (inout_state->fDeleteElement) {
			TPageDepot_DeleteNamedMapByElement(depot, element_pix);
			TPageEditor_ElementDeleteEventTarget(editor, element_pix);
			TPageEditor_DeleteElement(editor, element_pix);
			in_box->uElement.fBase.fEditorElement = slim_pix_nil;
		}
	}
}

void
THTMLPageMaker_UnformatCloseElement(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_pix, THTMLBox *in_box)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	THTMLElementInfo *element_info;
	slim_pix element_pix;

	element_pix = in_box->uElement.fBase.fEditorElement;
	if (element_pix) {
		element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_applet:
			if (in_box->uAppletElement.fEnable) {
				TPageEditor_ElementDeleteCloseBoxPix(editor, element_pix);
				TPageEditor_ElementDeleteBoxPix(editor, element_pix);
				break;
			}
			/* fall through */
		default:
			TPageEditor_ElementDeleteCloseBoxPix(editor, element_pix);
			break;
		}
		THTMLPageMaker_UnformatGeneratedContent(self, SLIM_TKID_CSSPD_after, element_pix);
	}
}

void
THTMLPageMaker_UnformatText(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_pix, THTMLBox *in_box)
{
	TPageEditor *editor = THTMLPageMaker_PageEditor(self);
	slim_pix text_node_pix;

	text_node_pix = in_box->uText.fEditorTextNode;
	if (!text_node_pix)
		return;
	SLIM_ASSERT(TPageEditor_ItemTypeID(editor, text_node_pix) == SLIM_EDITOR_TYPEID_TEXTNODE);
	TPageEditor_TextNodeDeleteBoxPix(editor, text_node_pix);
	if (inout_state->fDeleteElement) {
		TPageEditor_DeleteTextNode(editor, text_node_pix);
		in_box->uText.fEditorTextNode = slim_pix_nil;
	}
}

slim_int
THTMLPageMaker_UnformatProgress(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_int in_stay_time)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	THTMLBox *box;
	TPageOutlineTraverse *trav = &inout_state->fTraverseUnformat;
	slim_pix pix;
	slim_int dir, start;

	start = slimGetTickCount();
	do{
		if (TPageOutlineTraverse_Visited(trav, inout_state->fUnformatEndPix, SLIM_UP)) {
			TPageEditor *editor = THTMLPageMaker_PageEditor(self);
			inout_state->fUnformatStartPix = slim_pix_nil;
			inout_state->fUnformatEndPix = slim_pix_nil;
			inout_state->fDeleteElement = slim_false;
			editor->fEditorFlag &= ~SLIM_EDITOR_INHIBIT_FORMAT_PROGRESS;
			return SLIM_E_OK;
		}
		TPageOutlineTraverse_Next(trav, outline, &pix, &dir);
		if (dir == SLIM_UP){
			box = THTMLPageMaker_LockItem(self, pix);
			switch (box->uObject.fBase.fType->fID){
			case SLIM_OUTLINE_TYPEID_ROOT:
				break;
			case SLIM_OUTLINE_TYPEID_TEXT:
			case SLIM_OUTLINE_TYPEID_CDATASECTION:
				THTMLPageMaker_UnformatText(self, inout_state, pix, box);
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				THTMLPageMaker_UnformatCloseElement(self, inout_state, pix, box);
				THTMLPageMaker_UnformatOpenElement(self, inout_state, pix, box);
				break;
			default:
				break;
			}
			THTMLPageMaker_UnlockItem(self, pix);
		}
#ifdef SLIM_CONFIG_DEBUG_MUTATION	/* for debugging */
		if (in_stay_time >= 0) {
			break;
		}
#endif
	} while(in_stay_time < 0 || (slimGetTickCount() - start < in_stay_time && !slimIsYielding()));
	return SLIM_E_WOULDBLOCK;
}

/* parital format */

static slim_int
THTMLPageMaker_CalcFlagByAncestor(THTMLPageMaker *self, slim_pix in_parent_pix, slim_pix in_partial_pix)
{
	slim_pix pix;
	THTMLBox *box;
	THTMLElementInfo *info;
	slim_int flag;

	flag = SLIM_FLAG_NONE;
	pix = in_parent_pix;

	for (; pix != slim_pix_nil; pix = THTMLPageMaker_ParentItem(self, pix)) {
		box = THTMLPageMaker_LocateItem(self, pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		switch (info->fBase.fID) {
		case SLIM_TKID_HTEL_head:
			flag |= SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_CHECK_INHEAD;
			break;
		case SLIM_TKID_HTEL_body:
			flag |= SLIM_HTMLMAKER_FORMAT_INELEMROOT;
			break;
		case SLIM_TKID_HTEL_frameset:
			flag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
			if ((self->fPageMakerFlag & SLIM_HTMLMAKER_FRAMING) &&
				(TPageOutline_FindHTMLFrameSetElement(THTMLPageMaker_PageOutline(self)) == pix))
				flag |= SLIM_HTMLMAKER_FORMAT_INELEMROOT;
			break;
		case SLIM_TKID_HTEL_title:
		case SLIM_TKID_HTEL_script:
		case SLIM_TKID_HTEL_textarea:
			flag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
			break;
		case SLIM_TKID_HTEL_select:
			flag |= SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_FORMAT_INSELECT;
			break;
		case SLIM_TKID_HTEL_datalist:
			flag |= SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_FORMAT_INDATALIST;
			break;
		case SLIM_TKID_HTEL_object:
			if (box->uObjectElement.fObjectType != 0)
				flag |= SLIM_HTMLMAKER_PREPARE_INOBJECT|SLIM_HTMLMAKER_CHECK_INOBJECT;
			break;
		case SLIM_TKID_HTEL_applet:
			if (box->uAppletElement.fEnable)
				flag |= SLIM_HTMLMAKER_PREPARE_INOBJECT|SLIM_HTMLMAKER_CHECK_INOBJECT;
			break;
		case SLIM_TKID_HTEL_embed:
			if (box->uEmbedElement.fPageEmbed != slim_pix_nil)
				flag |= SLIM_HTMLMAKER_PREPARE_INOBJECT|SLIM_HTMLMAKER_CHECK_INOBJECT;
			break;
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_video:
		case SLIM_TKID_HTEL_audio:
			if (box->uEmbedElement.fPageEmbed != slim_pix_nil) {
				SLIM_ASSERT(box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_CREATED || box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_PREPARED);
				flag |= SLIM_HTMLMAKER_PREPARE_INOBJECT|SLIM_HTMLMAKER_CHECK_INOBJECT;
			}
			break;
#endif
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_TKID_HTEL_canvas:
			if (box->uCanvasElement.fReplaced)
				flag |= SLIM_HTMLMAKER_PREPARE_INOBJECT|SLIM_HTMLMAKER_CHECK_INOBJECT;
			break;
#endif
		case SLIM_TKID_HTEL_label:
			/* Ugh!: traverse preceding elements */
			/* flag |= SLIM_HTMLMAKER_FORMAT_INLABEL; */
			break;
		}
		THTMLPageMaker_UnlocateItem(self, pix);
	}
	/* set NOTEXT outside of body */
	if (!(flag & SLIM_HTMLMAKER_FORMAT_INELEMROOT))
		flag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
	return flag;
}

static void
THTMLPageMaker_RenumberListCounter(THTMLPageMaker *self, slim_pix in_pix, slim_bool in_update_ancestor)
{
	THTMLPageMakerProgressState *state = &self->fPrimaryState;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageOutlineTraverse trav;
	THTMLBox *box;
	THTMLElementInfo *info;
	slim_pix list_pix, pix, stop_pix;
	slim_int cmp, dir, index, stop_dir;
	TPageEditor *editor = THTMLPageMaker_PageEditor(self);
	slim_pix element_pix;
	TEditorFormatState format_state;

	stop_pix = state->fTraverseFormat.fPix;
	stop_dir = state->fTraverseFormat.fDirection;

	list_pix = THTMLPageMaker_FindListElement(self, in_pix);
	while (list_pix != slim_pix_nil) {
		cmp = TPageOutline_NodeCmp(outline, stop_pix, stop_dir, list_pix, SLIM_DOWN);
		if (cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
			return;
		}
		if (cmp == SLIM_NODE_CMP_FOLLOWING || cmp == SLIM_NODE_CMP_EQUAL) {
			TPageOutlineTraverse_Initialize(&trav, list_pix, SLIM_DOWN);
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
			box = THTMLPageMaker_LockItem(self, list_pix);
			THTMLPageMaker_InitListCounter(self, list_pix, box);
			THTMLPageMaker_UnlockItem(self, list_pix);
			for (;;) {
				if (TPageOutlineTraverse_Visited(&trav, stop_pix, stop_dir)) {
					stop_pix = list_pix;
					stop_dir = SLIM_UP;
					break;
				}
				if (TPageOutlineTraverse_Visited(&trav, list_pix, SLIM_UP)) {
					break;
				}
				TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
				if (dir == SLIM_DOWN) {
					box = THTMLPageMaker_LockItem(self, pix);
					info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
					switch (info->fBase.fID) {
					case SLIM_TKID_HTEL_ul:
					case SLIM_TKID_HTEL_ol:
					case SLIM_TKID_HTEL_dir:
					case SLIM_TKID_HTEL_menu:
						TPageOutlineTraverse_SkipDescendants(&trav);
						break;
					case SLIM_TKID_HTEL_li:
						element_pix = box->uElement.fBase.fEditorElement;
						if (element_pix == slim_pix_nil) {
							break;
						}
						index = THTMLPageMaker_IndexOfLI(self, pix, box, list_pix);
						if (TPageEditor_ElementSetMarkerValue(editor, element_pix, index)) {
							format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
							TPageEditor_FormatElement(editor, element_pix, &format_state);
						}
						THTMLPageMaker_SetIndexOfLI(self, list_pix, index + 1);
						break;
					}
					THTMLPageMaker_UnlockItem(self, pix);
				}
			}
		}
		if (!in_update_ancestor) {
			break;
		}
		list_pix = THTMLPageMaker_ParentItem(self, list_pix);
		list_pix = THTMLPageMaker_FindListElement(self, list_pix);
	}
}

static void
THTMLPageMaker_RewindState(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_start_pix, slim_int in_start_dir, slim_pix in_parent_pix, slim_pix in_child_pix)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	slim_pix rewind_pix, pix;
	slim_int rewind_dir, dir, flag, cmp;

	cmp = TPageOutline_NodeCmp(outline, inout_state->fTraversePrepare.fPix, inout_state->fTraversePrepare.fDirection, in_start_pix, in_start_dir);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
		/* [prepare] < [start, end] */
		/* no need to rewind */
		return;
	}

	SLIM_DP(("THTMLPageMaker_RewindState %x %d", in_start_pix, in_start_dir));

	rewind_pix = TPageOutline_PrevItem(outline, in_start_pix);
	if (rewind_pix != slim_pix_nil) {
		rewind_dir = SLIM_UP;
	} else {
		rewind_pix = TPageOutline_ParentItem(outline, in_start_pix);
		rewind_dir = SLIM_DOWN;
	}
	flag = THTMLPageMaker_CalcFlagByAncestor(self, in_parent_pix, in_child_pix);

	cmp = TPageOutline_NodeCmp(outline, in_start_pix, in_start_dir, inout_state->fTraverseFormat.fPix, inout_state->fTraverseFormat.fDirection);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL) {
		/* [start] <= [format] (<= [end]) */
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_MASK;
		inout_state->fStateFlag |= (flag & SLIM_HTMLMAKER_FORMAT_MASK);
		/*
			Ugh!: should rewind following members
			slim_int fPseudoA;
			slim_int fBasefontSize;
			TColor fBodyColor;	(obsolete)
		*/
		TPageOutlineTraverse_Initialize(&inout_state->fTraverseFormat, rewind_pix, rewind_dir);
		TPageOutlineTraverse_Next(&inout_state->fTraverseFormat, outline, &pix, &dir);
	}
	cmp = TPageOutline_NodeCmp(outline, in_start_pix, in_start_dir, inout_state->fFormatableBoxPix, inout_state->fFormatableBoxDir);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL) {
		inout_state->fFormatableBoxPix = rewind_pix;
		inout_state->fFormatableBoxDir = rewind_dir;
	}
	cmp = TPageOutline_NodeCmp(outline, in_start_pix, in_start_dir, inout_state->fTraverseCheck.fPix, inout_state->fTraverseCheck.fDirection);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL) {
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_MASK;
		inout_state->fStateFlag |= (flag & SLIM_HTMLMAKER_CHECK_MASK);
		/*
			TColor fBasefontColor;
		*/
		TPageOutlineTraverse_Initialize(&inout_state->fTraverseCheck, rewind_pix, rewind_dir);
		TPageOutlineTraverse_Next(&inout_state->fTraverseCheck, outline, &pix, &dir);
	}
	cmp = TPageOutline_NodeCmp(outline, in_start_pix, in_start_dir, inout_state->fCheckableBoxPix, inout_state->fCheckableBoxDir);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL) {
		inout_state->fCheckableBoxPix = rewind_pix;
		inout_state->fCheckableBoxDir = rewind_dir;
	}
	cmp = TPageOutline_NodeCmp(outline, in_start_pix, in_start_dir, inout_state->fTraversePrepare.fPix, inout_state->fTraversePrepare.fDirection);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL) {
		inout_state->fStateFlag &= ~(SLIM_HTMLMAKER_PREPARE_MASK|SLIM_HTMLMAKER_BOXTREEPREPARED);
		inout_state->fStateFlag |= (flag & SLIM_HTMLMAKER_PREPARE_MASK);
		TPageOutlineTraverse_Initialize(&inout_state->fTraversePrepare, rewind_pix, rewind_dir);
		TPageOutlineTraverse_Next(&inout_state->fTraversePrepare, outline, &pix, &dir);
	}
	inout_state->fState = SLIM_HTMLPMAKER_STATE_WAIT_DOCTREE;
	/*
		Ugh!: need callback?
		slim_int fStopFormatCount;
		slim_int fStopCheckCount;
	*/
}

static void
THTMLPageMaker_ZapMutation(THTMLPageMaker *self, slim_pix *inout_rewind_pix, slim_int *inout_rewind_dir, slim_int *inout_flag)
{
	THTMLMutateManager *manager = &self->fManager;
	slim_pix pix, zap_pix;
	THTMLMutateState *item;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	THTMLPageMakerProgressState *primary_state = &self->fPrimaryState;
	THTMLPageMakerProgressState *partial_state;
	slim_int cmp;

	pix = THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager));
	while(pix) {
		zap_pix = slim_pix_nil;
		item = THTMLMutateManager_LocateItem(manager, pix);
		switch(item->fType) {
		case SLIM_HTMLMUTATE_STYLE:
			/* check intersect the range of partrial pagemake and the range of rewind. */
			cmp = TPageOutline_NodeCmp(outline, *inout_rewind_pix, *inout_rewind_dir, item->fChildEndPix, SLIM_UP);
			if (cmp == SLIM_NODE_CMP_PRECEDING) {
				cmp = TPageOutline_NodeCmp(outline, item->fChildStartPix, SLIM_DOWN, *inout_rewind_pix, *inout_rewind_dir);
				if (cmp == SLIM_NODE_CMP_PRECEDING) {
					*inout_rewind_pix = item->fChildStartPix;
					*inout_rewind_dir = SLIM_DOWN;
				}
				*inout_flag |= item->fFlag;
				zap_pix = pix;
				SLIM_DP(("ZapMutation %x: rewind = %x %d %x", zap_pix, *inout_rewind_pix, *inout_rewind_dir, *inout_flag));
				switch(item->fState) {
				case SLIM_HTMLMUTATE_STATE_CHILD_UNFORMAT:
					SLIM_ASSERT(primary_state->fUnformatStartPix != slim_pix_nil);
					THTMLPageMaker_AbortUnformat(self, primary_state);
					SLIM_DP(("AbortUnformat"));
					break;
				case SLIM_HTMLMUTATE_STATE_OLD_UNFORMAT:
					SLIM_ASSERT(primary_state->fUnformatStartPix == slim_pix_nil);
					break;
				default:
					break;
				}
			}
			break;
		default:
			break;
		}
		THTMLMutateManager_UnlocateItem(manager, pix);
		pix = THTMLMutateManager_NextItem(manager, pix);
		if (zap_pix != slim_pix_nil) {
			THTMLMutateManager_RemoveItem(manager, zap_pix);
		}
	}
	if (self->fCurrentState == &self->fPartialState) {
		partial_state = &self->fPartialState;
		cmp = TPageOutline_NodeCmp(outline, *inout_rewind_pix, *inout_rewind_dir, partial_state->fPartialEndPix, SLIM_UP);
		if (cmp == SLIM_NODE_CMP_PRECEDING) {
			cmp = TPageOutline_NodeCmp(outline, partial_state->fPartialStartPix, SLIM_DOWN, *inout_rewind_pix, *inout_rewind_dir);
			if (cmp == SLIM_NODE_CMP_PRECEDING) {
				*inout_rewind_pix = partial_state->fPartialStartPix;
				*inout_rewind_dir = SLIM_DOWN;
			}
			SLIM_DP(("AbortPartialFormat: rewind = %x %d %x", *inout_rewind_pix, *inout_rewind_dir, *inout_flag));
			THTMLPageMaker_AbortPartial(self);
		}
	}
}

void
THTMLPageMaker_RewindState2(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_int in_rewind_outline_flag, slim_pix in_rewind_pix, slim_int in_rewind_dir)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageOutlineTraverse trav;
	slim_pix pix, stop_pix, parent_pix;
	slim_int dir, stop_dir, flag, cmp, mutate_flag;
	THTMLBox *box;

	if ((inout_state->fStateFlag & SLIM_HTMLMAKER_OUTLINETREEREADY) && !(in_rewind_outline_flag & SLIM_OUTLINE_DOCTREEREADY)) {
		in_rewind_pix = TPageOutline_Root(outline);
		in_rewind_dir = SLIM_DOWN;
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_OUTLINETREEREADY;
	}
	mutate_flag = SLIM_FLAG_NONE; /* SLIM_HTMLMUTATE_FLAG_* */
	THTMLPageMaker_ZapMutation(self, &in_rewind_pix, &in_rewind_dir, &mutate_flag);

	cmp = TPageOutline_NodeCmp(outline, inout_state->fTraversePrepare.fPix, inout_state->fTraversePrepare.fDirection, in_rewind_pix, in_rewind_dir);
	if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL || cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
		/* [prepare] <= [rewind] */
		/* no need to rewind */
		goto rewind_done;
	}

	SLIM_DP(("THTMLPageMaker_RewindState2 %x %d", in_rewind_pix, in_rewind_dir));

	if (in_rewind_dir == SLIM_DOWN) {
		parent_pix = in_rewind_pix;
	} else {
		parent_pix = TPageOutline_ParentItem(outline, in_rewind_pix);
	}
	cmp = TPageOutline_NodeCmp(outline, in_rewind_pix, in_rewind_dir, inout_state->fTraverseFormat.fPix, inout_state->fTraverseFormat.fDirection);
	if (cmp == SLIM_NODE_CMP_PRECEDING) {
		/* [rewind] < [format] */
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_UNFORMAT_INSELECT;
		TPageOutlineTraverse_Initialize(&trav, inout_state->fTraverseFormat.fPix, (inout_state->fTraverseFormat.fDirection == SLIM_DOWN) ? SLIM_UP : SLIM_DOWN);
		stop_pix = in_rewind_pix;
		stop_dir = (in_rewind_dir == SLIM_DOWN) ? SLIM_UP : SLIM_DOWN;
		for (;;) {
			if (TPageOutlineTraverse_Visited(&trav, TPageOutline_Root(outline), SLIM_UP)) {
				SLIM_ASSERT(slim_false);
				break;
			}
			TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
			if (pix == stop_pix && dir == stop_dir) {
				break;
			}
			box = THTMLPageMaker_LockItem(self, pix);
			if (dir == SLIM_DOWN) {
				switch (box->uObject.fBase.fType->fID){
				case SLIM_OUTLINE_TYPEID_ELEMENT:
					THTMLPageMaker_UnformatCloseElement(self, inout_state, pix, box);
					break;
				default:
					break;
				}
			} else {
				slim_pix element_pix;
				TEditorItem_Element *element;
				TEditorItem_Paragraph *para;
				slim_int bind_type;
				slim_pix box_pix, para_pix;
				TPageEditor *editor = THTMLPageMaker_PageEditor(self);
				switch (box->uObject.fBase.fType->fID){
				case SLIM_OUTLINE_TYPEID_ROOT:
					break;
				case SLIM_OUTLINE_TYPEID_TEXT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
					THTMLPageMaker_UnformatText(self, inout_state, pix, box);
					break;
				case SLIM_OUTLINE_TYPEID_ELEMENT:
					/* Ugh!: should move to TPageEditor_ElementDeleteBoxPix? */
					/* Refer to TPageEditor_AddBlock. */
					element_pix = box->uElement.fBase.fEditorElement;
					if (element_pix != slim_pix_nil) {
						element = TPageEditor_LocateItem(editor, element_pix);
						bind_type = element->fBindType;
						box_pix = element->fBox;
						TPageEditor_UnlocateItem(editor, element_pix);
						switch (bind_type) {
						case SLIM_EDITOR_BIND_MARQUEE:
						case SLIM_EDITOR_BIND_SCROLL:
							box_pix = TPageEditor_ParentItem(editor, box_pix);
							box_pix = TPageEditor_ParentItem(editor, box_pix);
							box_pix = TPageEditor_ParentItem(editor, box_pix);
							/* fall through */
						case SLIM_EDITOR_BIND_BLOCK:
						case SLIM_EDITOR_BIND_TABLE:
							SLIM_ASSERT(TPageEditor_ItemTypeID(editor, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
							para_pix = TPageEditor_PrevItem(editor, box_pix);
							if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH) {
								para = TPageEditor_LocateItem(editor, para_pix);
								SLIM_ASSERT(para->fParaFlag & SLIM_EDITOR_PARA_CLOSED);
								para->fParaFlag &= ~SLIM_EDITOR_PARA_CLOSED;
								TPageEditor_UnlocateItem(editor, para_pix);
							}
							break;
						default:
							break;
						}
					}
					THTMLPageMaker_UnformatOpenElement(self, inout_state, pix, box);
					break;
				default:
					break;
				}
			}
			THTMLPageMaker_UnlockItem(self, pix);
		}
		flag = THTMLPageMaker_CalcFlagByAncestor(self, parent_pix, slim_pix_nil /* not used */);
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_MASK;
		inout_state->fStateFlag |= (flag & SLIM_HTMLMAKER_FORMAT_MASK);
		/*
			Ugh!: should rewind following members
			slim_int fPseudoA;
			slim_int fBasefontSize;
			TColor fBodyColor;	(obsolete)
		*/
		TPageOutlineTraverse_Initialize(&inout_state->fTraverseFormat, in_rewind_pix, in_rewind_dir);
		TPageOutlineTraverse_Next(&inout_state->fTraverseFormat, outline, &pix, &dir);
	} else {
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_UNFORMAT_INSELECT;
		flag = THTMLPageMaker_CalcFlagByAncestor(self, parent_pix, slim_pix_nil /* not used */);
	}
	cmp = TPageOutline_NodeCmp(outline, in_rewind_pix, in_rewind_dir, inout_state->fFormatableBoxPix, inout_state->fFormatableBoxDir);
	if (cmp == SLIM_NODE_CMP_PRECEDING) {
		inout_state->fFormatableBoxPix = in_rewind_pix;
		inout_state->fFormatableBoxDir = in_rewind_dir;
	}
	cmp = TPageOutline_NodeCmp(outline, in_rewind_pix, in_rewind_dir, inout_state->fTraverseCheck.fPix, inout_state->fTraverseCheck.fDirection);
	if (cmp == SLIM_NODE_CMP_PRECEDING) {
		inout_state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_MASK;
		inout_state->fStateFlag |= (flag & SLIM_HTMLMAKER_CHECK_MASK);
		/*
			TColor fBasefontColor;
		*/
		TPageOutlineTraverse_Initialize(&inout_state->fTraverseCheck, in_rewind_pix, in_rewind_dir);
		TPageOutlineTraverse_Next(&inout_state->fTraverseCheck, outline, &pix, &dir);
	}
	cmp = TPageOutline_NodeCmp(outline, in_rewind_pix, in_rewind_dir, inout_state->fCheckableBoxPix, inout_state->fCheckableBoxDir);
	if (cmp == SLIM_NODE_CMP_PRECEDING) {
		inout_state->fCheckableBoxPix = in_rewind_pix;
		inout_state->fCheckableBoxDir = in_rewind_dir;
	}
	cmp = TPageOutline_NodeCmp(outline, in_rewind_pix, in_rewind_dir, inout_state->fTraversePrepare.fPix, inout_state->fTraversePrepare.fDirection);
	if (cmp == SLIM_NODE_CMP_PRECEDING) {
		inout_state->fStateFlag &= ~(SLIM_HTMLMAKER_PREPARE_MASK|SLIM_HTMLMAKER_BOXTREEPREPARED);
		inout_state->fStateFlag |= (flag & SLIM_HTMLMAKER_PREPARE_MASK);
		TPageOutlineTraverse_Initialize(&inout_state->fTraversePrepare, in_rewind_pix, in_rewind_dir);
		TPageOutlineTraverse_Next(&inout_state->fTraversePrepare, outline, &pix, &dir);
	}
	inout_state->fState = SLIM_HTMLPMAKER_STATE_WAIT_DOCTREE;
	/*
		Ugh!: need callback?
		slim_int fStopFormatCount;
		slim_int fStopCheckCount;
	*/
	THTMLPageMaker_RequestPartialFormat(self, parent_pix, (inout_state->fStateFlag & SLIM_HTMLMAKER_UNFORMAT_INSELECT));
	THTMLPageMaker_RenumberListCounter(self, parent_pix, slim_true);
rewind_done:
	if (!THTMLPageMaker_UnPageMakeDone(self, mutate_flag)) {
		/* no memory */
	}
}

static void
THTMLPageMaker_PropagateMutation(THTMLPageMaker *self, slim_pix in_parent_pix, slim_bool is_in_select)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLBox *box;
	slim_pix pix;
	slim_bool finish = slim_false;
	TString str;
	TPageOutline *outline;
	slim_int err;

	if (in_parent_pix == slim_pix_nil || !is_in_select)
		return;

	pix = in_parent_pix;
	while (pix != slim_pix_nil) {
		box = THTMLPageMaker_LockItem(self, pix);
		switch ((TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box))->fBase.fID) {
		case SLIM_TKID_HTEL_select:
			if (box->uInputElement.fPageInput != slim_pix_nil) {
				if (TPageDepot_CheckInputNaturalSize(depot, box->uInputElement.fPageInput))
					TPageDepot_NotifyInputSizeFixed(depot, box->uInputElement.fPageInput);
			}
			finish = slim_true;
			break;
		case SLIM_TKID_HTEL_option:
			if (box->uInputElement.fPageInput != slim_pix_nil) {
				outline = TPageMaker_PageOutline(&self->fBase);
				err = TPageOutline_CatTextChildrenZapSqueeze(outline, pix, &str, slim_nil);
				if (err == SLIM_E_OK) {
					TPageDepot_UpdateOptionText(depot, box->uInputElement.fPageInput, str);
				}
			}
			break;
		}
		THTMLPageMaker_UnlockItem(self, pix);
		if (finish)
			break;
		pix = THTMLPageMaker_ParentItem(self, pix);
	}
}

static void
THTMLPageMaker_RequestPartialFormat(THTMLPageMaker *self, slim_pix in_pix, slim_bool is_in_select)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TOutlineItem_Element *item;
	TEditorFormatState format_state;
	slim_pix element_pix;

	THTMLPageMaker_PropagateMutation(self, in_pix, is_in_select);
	element_pix = editor->fElementRoot;
	if (in_pix != slim_pix_nil) {
		item = TPageMaker_LocateItem(self, in_pix);
		if (item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && item->fEditorElement != slim_pix_nil)
			element_pix = item->fEditorElement;
		TPageMaker_UnlocateItem(self, in_pix);
	}
	format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
	TPageEditor_FormatElement(editor, element_pix, &format_state);
}

slim_bool
THTMLPageMaker_StartPartial(THTMLPageMaker *self, slim_pix in_partial_start_pix, slim_pix in_partial_end_pix,
							slim_pix in_unformat_parent_pix, slim_bool in_unformat_in_select, TInvokerInfo *in_invoker)
{
	THTMLPageMakerClass *myclass = (THTMLPageMakerClass*)self->fBase.fClass;
	THTMLPageMakerProgressState *state = &self->fPartialState;
	slim_pix parent_pix;
	TPageEditor *editor = THTMLPageMaker_PageEditor(self);
	slim_pix pix, para_pix;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis *before_this;

	SLIM_ASSERT(self->fCurrentState != &self->fPartialState);
	SLIM_ASSERT(state->fPartialStartPix == slim_pix_nil);
	parent_pix = TPageMaker_ParentItem(self, in_partial_start_pix);
	SLIM_ASSERT(TPageMaker_ParentItem(self, in_partial_end_pix) == parent_pix);
	state->fStateFlag = SLIM_HTMLMAKER_OUTLINETREEREADY;
	if (in_unformat_in_select)
		state->fStateFlag |= SLIM_HTMLMAKER_UNFORMAT_INSELECT;
	state->fState = SLIM_HTMLPMAKER_STATE_WAIT_DOCTREE;
	state->fBasefontColor = SLIM_COLOR_TRANSPARENT;
	state->fBasefontSize = myclass->fDefaultBaseFontSize;
	state->fBodyColor = SLIM_COLOR_BLACK;	/* obsolete */
	state->fStopCheckCount = state->fStopFormatCount = 0;
	state->fPseudoA = SLIM_CSS_PSEUDO_NONE;

	state->fStateFlag |= THTMLPageMaker_CalcFlagByAncestor(self, parent_pix, in_partial_start_pix);

	TPageOutlineTraverse_Initialize(&state->fTraversePrepare, in_partial_start_pix, SLIM_DOWN);
	TPageOutlineTraverse_Initialize(&state->fTraverseCheck, in_partial_start_pix, SLIM_DOWN);
	TPageOutlineTraverse_Initialize(&state->fTraverseFormat, in_partial_start_pix, SLIM_DOWN);
	state->fCheckableBoxPix = slim_pix_nil;
	state->fCheckableBoxDir = SLIM_DOWN;
	state->fFormatableBoxPix = slim_pix_nil;
	state->fFormatableBoxDir = SLIM_DOWN;
	state->fPartialParentPix = parent_pix;
	state->fPartialStartPix = in_partial_start_pix;
	state->fPartialEndPix = in_partial_end_pix;
	state->fUnformatParentPix = in_unformat_parent_pix;
	TInvokerInfo_Duplicate(&state->fInvokerInfo, in_invoker);
	THTMLPageMaker_CalcNextBoxPix(self, state->fPartialEndPix, &self->fBase.fBeforeThis);
	self->fCurrentState = &self->fPartialState;

	before_this = &self->fBase.fBeforeThis;
	para_pix = slim_pix_nil;
	if (before_this->fBoxPix != slim_pix_nil) {
		if (TPageEditor_ItemTypeID(editor, before_this->fBoxPix) == SLIM_EDITOR_TYPEID_BLOCK) {
			para_pix = TPageEditor_PrevItem(editor, before_this->fBoxPix);
		}
	} else {
		pix = THTMLPageMaker_NodeEditorPix(self, state->fPartialParentPix);
		if (pix != slim_pix_nil) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_ELEMENT);
			pix = TPageEditor_ElementBoxPix(editor, pix);
			if (pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_BLOCK) {
				para_pix = TPageEditor_LastChild(editor, pix);
			}
		}
	}
	if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH) {
		para = TPageEditor_LocateItem(editor, para_pix);
		para->fParaFlag &= ~SLIM_EDITOR_PARA_CLOSED;
		TPageEditor_UnlocateItem(editor, para_pix);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_PartialDone(THTMLPageMaker *self)
{
	THTMLMutateManager *manager = &self->fManager;
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TEditorBeforeThis *before_this = &self->fBase.fBeforeThis;
	THTMLPageMakerProgressState *state = &self->fPartialState;
	slim_pix para_pix, pix, unformat_list_pix;
	TEditorItem_Paragraph *para;

	SLIM_ASSERT(state == self->fCurrentState);
	TInvokerInfo_Initialize(&state->fInvokerInfo);
	para_pix = slim_pix_nil;
	if (before_this->fBoxPix != slim_pix_nil) {
		if (TPageEditor_ItemTypeID(editor, before_this->fBoxPix) == SLIM_EDITOR_TYPEID_BLOCK) {
			para_pix = TPageEditor_PrevItem(editor, before_this->fBoxPix);
		}
	} else {
		pix = THTMLPageMaker_NodeEditorPix(self, state->fPartialParentPix);
		if (pix != slim_pix_nil) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_ELEMENT);
			pix = TPageEditor_ElementBoxPix(editor, pix);
			if (pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_BLOCK) {
				para_pix = TPageEditor_LastChild(editor, pix);
			}
		}
	}
	if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH) {
		para = TPageEditor_LocateItem(editor, para_pix);
		para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
		TPageEditor_UnlocateItem(editor, para_pix);
	}

	THTMLPageMaker_RequestPartialFormat(self, state->fPartialParentPix,
		(state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INSELECT));
	THTMLPageMaker_RenumberListCounter(self, state->fPartialParentPix, slim_false);
	if (state->fUnformatParentPix != slim_pix_nil && state->fPartialParentPix != state->fUnformatParentPix) {
		THTMLPageMaker_RequestPartialFormat(self, state->fUnformatParentPix,
			(state->fStateFlag & SLIM_HTMLMAKER_UNFORMAT_INSELECT));
		unformat_list_pix = THTMLPageMaker_FindListElement(self, state->fUnformatParentPix);
		if (unformat_list_pix != slim_pix_nil && unformat_list_pix != THTMLPageMaker_FindListElement(self, state->fPartialParentPix)) {
			THTMLPageMaker_RenumberListCounter(self, state->fUnformatParentPix, slim_false);
		}
	}
	state->fPartialParentPix = state->fPartialStartPix
		= state->fPartialEndPix = state->fUnformatParentPix = slim_pix_nil;
	TEditorBeforeThis_Initialize(&self->fBase.fBeforeThis);
	self->fCurrentState = &self->fPrimaryState;
	SLIM_ASSERT(self->fPrimaryState.fPartialStartPix == slim_pix_nil);
	return THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager)) != slim_pix_nil;
}

static void
THTMLPageMaker_AbortPartial(THTMLPageMaker *self)
{
	THTMLPageMakerProgressState *state = &self->fPartialState;

	SLIM_ASSERT(state == self->fCurrentState);
	TInvokerInfo_Initialize(&state->fInvokerInfo);

	/* Ugh!: should consider SLIM_HTMLMAKER_FORMAT_INSELECT ? */
	state->fPartialParentPix = state->fPartialStartPix
		= state->fPartialEndPix = state->fUnformatParentPix = slim_pix_nil;
	TEditorBeforeThis_Initialize(&self->fBase.fBeforeThis);
	self->fCurrentState = &self->fPrimaryState;
	SLIM_ASSERT(self->fPrimaryState.fPartialStartPix == slim_pix_nil);
}

slim_int
THTMLPageMaker_DoChainNode(TPageMaker *in_self, slim_pix in_parent_pix,
						   slim_pix in_before_this, slim_pix in_child_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	slim_pix editor_child_pix;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_bool chain;
	slim_pix style_before_this, insert_pix, pix, page_style_pix, page_iframe_pix;
	slim_int insert_dir, dir;
	TPageOutlineTraverse trav;
	TOutlineItem *outline_item, *parent_outline_item;
	THTMLBox *box, *parent_box2;
	THTMLElementInfo *element_info, *parent_element_info;
#ifdef SLIM_CONFIG_USE_MEDIA
	THTMLBox *parent_box;
	THTMLElementInfo *parent_info;
	slim_bool ok = slim_true;
	slim_bool target_source = slim_false;
#endif /* SLIM_CONFIG_USE_MEDIA */

	editor_child_pix = THTMLPageMaker_NodeEditorPix(self, in_child_pix);
	if (editor_child_pix != slim_pix_nil) {
		TPageEditor_NotifyUnchainNode(TPageMaker_PageEditor(self), editor_child_pix);
		TPageEditor_UnchainItem(TPageMaker_PageEditor(self), editor_child_pix);
	}
#ifdef SLIM_CONFIG_USE_MEDIA
	box = TPageMaker_LockItem(self, in_child_pix);
	outline_item = (TOutlineItem*)box;
	if (outline_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
		element_info = TOutlineItem_GetHTMLElementInfo(outline_item);
		if (element_info->fBase.fID == SLIM_TKID_HTEL_source)
			target_source = slim_true;
	}
	if (target_source) {
		parent_box = TPageMaker_LockItem(self, in_parent_pix);
		outline_item = (TOutlineItem*)parent_box;
		if (outline_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
			parent_info = TOutlineItem_GetHTMLElementInfo(outline_item);
			if (parent_info->fBase.fID == SLIM_TKID_HTEL_audio ||
				parent_info->fBase.fID == SLIM_TKID_HTEL_video) {
				if (parent_box->uMediaElement.fNextCandidate == in_before_this) {
					/* a new node is inserted between the two nodes that define pointer */
					parent_box->uMediaElement.fNextCandidate = in_child_pix;
					if (parent_box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_PREPARED &&
						parent_box->uMediaElement.fBase.fPageEmbed != slim_pix_nil)
						ok = TPageDepot_NotifyMediaCandidate(depot, parent_box->uMediaElement.fBase.fPageEmbed);
				}
			}
		}
		TPageMaker_UnlockItem(self, in_parent_pix);
	}
	TPageMaker_UnlockItem(self, in_child_pix);
	if (!ok) {
		/* nothing to do with SLIM_E_NOMEM */
		return SLIM_E_NOMEM;
	}
#endif /* SLIM_CONFIG_USE_MEDIA */

	chain = TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_parent_pix);
	if (chain) {
		if (in_before_this != slim_pix_nil) {
			insert_pix = in_before_this;
			insert_dir = SLIM_DOWN;
		} else {
			insert_pix = in_parent_pix;
			insert_dir = SLIM_UP;
		}
		style_before_this = TPageDepot_FindNextPageStyle(depot, insert_pix, insert_dir);
	} else {
		style_before_this = slim_pix_nil;
	}

	TPageOutlineTraverse_Initialize(&trav, in_child_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_child_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_style_pix = slim_pix_nil;
			page_iframe_pix = slim_pix_nil;
			box = TPageMaker_LocateItem(self, pix);
			outline_item = (TOutlineItem*)box;
			switch (outline_item->uObject.fType->fID) {
			case SLIM_OUTLINE_TYPEID_TEXT:
				parent_box2 = TPageMaker_LocateItem(self, in_parent_pix);
				parent_outline_item = (TOutlineItem*)parent_box2;
				if (parent_outline_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
					parent_element_info = TOutlineItem_GetHTMLElementInfo(parent_outline_item);
					if (parent_element_info->fBase.fID == SLIM_TKID_HTEL_style) {
						page_style_pix = parent_box2->uStyleElement.fPageStyle;
					}
				}
				TPageMaker_UnlocateItem(self, in_parent_pix);
				break;
			case SLIM_OUTLINE_TYPEID_PI:
				switch (outline_item->uPI.fTargetType) {
				case SLIM_OUTLINE_PI_TARGET_XMLSTYLESHEET:
					page_style_pix = (slim_pix)outline_item->uPI.fAuxData;
					break;
				}
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				element_info = TOutlineItem_GetHTMLElementInfo(outline_item);
				switch (element_info->fBase.fID) {
				case SLIM_TKID_HTEL_iframe:
					page_iframe_pix = box->uFrameElement.fPageFrame;
					break;
				case SLIM_TKID_HTEL_object:
					switch (box->uObjectElement.fObjectType) {
					case SLIM_TKID_HTEL_iframe:
						page_iframe_pix = box->uObjectElement.u.fPageFrame;
						break;
					}
					break;
				case SLIM_TKID_HTEL_style:
					page_style_pix = box->uStyleElement.fPageStyle;
					break;
				case SLIM_TKID_HTEL_link:
					page_style_pix = box->uLinkElement.fPageStyle;
					break;
				}
				break;
			default:
				break;
			}
			TPageMaker_UnlocateItem(self, pix);
			if (page_iframe_pix != slim_pix_nil) {
				if (chain) {
				} else {
					TPageDepot_UnchainIFrame(depot, page_iframe_pix);
				}
			}
			if (page_style_pix) {
				if (chain) {
					if (style_before_this != page_style_pix) {
						TPageDepot_ChainChildBefore(depot, depot->fPageStyleTree, style_before_this, page_style_pix);
					}
					TPageDepot_MarkPageStyleMutated(depot, page_style_pix);
				} else {
					TPageDepot_UnchainPageStyle(depot, page_style_pix);
				}
				depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
			}
		}
	}
	return SLIM_E_OK;
}

static void
THTMLPageMaker_DoDeleteNodeX(THTMLPageMaker *self, slim_pix in_pix)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	TOutlineItem *outline_item;
	THTMLBox *box;
	TPageInclusion_Image *image_incl;
	TPageImageElem *page_image;
	TPageInput_Common *page_input;
	TPageOutput *page_output;
	TPageForm *page_form;
	TPageFrame *page_frame;
	THTMLElementInfo *element_info;
	slim_pix page_image_pix, page_input_pix, page_form_pix, page_frame_pix, page_embed_pix, page_style_pix;
	slim_pix editor_pix, image_incl_pix, page_iframe_pix, page_script_pix, page_standby_pix;
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_pix page_canvas_pix;
#endif /* SLIM_CONFIG_USE_CANVAS */
	slim_pix page_output_pix = slim_pix_nil;

	page_image_pix = page_input_pix = page_form_pix = page_frame_pix = page_embed_pix = page_style_pix = slim_pix_nil;
	page_iframe_pix = slim_pix_nil;
	page_script_pix = slim_pix_nil;
	page_standby_pix = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_CANVAS
	page_canvas_pix = slim_pix_nil;
#endif /* SLIM_CONFIG_USE_CANVAS */

	box = TPageOutline_LockItem(outline, in_pix);
	outline_item = (TOutlineItem *)box;
	switch (outline_item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_PI:
		switch (outline_item->uPI.fTargetType) {
		case SLIM_OUTLINE_PI_TARGET_XMLSTYLESHEET:
			page_style_pix = (slim_pix)outline_item->uPI.fAuxData;
			break;
		default:
			break;
		}
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		if(!TPageDepot_IsInvalidCSSStyle(depot, box->uElement.fStyle)) {
			TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, box->uElement.fStyle);
			box->uElement.fStyle = slim_pix_nil;
		}
		if (in_pix == depot->fInlineStyleCachingOutlinePix) {
			depot->fInlineStyleCachingOutlinePix = slim_pix_nil;
		}
		element_info = TOutlineItem_GetHTMLElementInfo(outline_item);
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_img:
			page_image_pix = box->uImageElement.fPageImage;
			break;
		case SLIM_TKID_HTEL_input:
			page_image_pix = box->uInputElement.fPageImage;
			/* fall through */
		case SLIM_TKID_HTEL_textarea:
		case SLIM_TKID_HTEL_select:
		case SLIM_TKID_HTEL_button:
		case SLIM_TKID_HTEL_option:
		case SLIM_TKID_HTEL_optgroup:
			page_input_pix = box->uInputElement.fPageInput;
			break;
		case SLIM_TKID_HTEL_form:
			page_form_pix = box->uFormElement.fPageForm;
			break;
		case SLIM_TKID_HTEL_iframe:
			page_iframe_pix = box->uFrameElement.fPageFrame;
			break;
		case SLIM_TKID_HTEL_embed:
			page_embed_pix = box->uEmbedElement.fPageEmbed;
			break;
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_video:
		case SLIM_TKID_HTEL_audio:
			page_embed_pix = box->uEmbedElement.fPageEmbed;
			break;
#endif
		case SLIM_TKID_HTEL_applet:
			page_embed_pix = box->uAppletElement.fPageEmbed;
			break;
		case SLIM_TKID_HTEL_object:
			switch (box->uObjectElement.fObjectType) {
			case SLIM_TKID_HTEL_img:
				page_image_pix = box->uObjectElement.u.fPageImage;
				break;
			case SLIM_TKID_HTEL_iframe:
				page_iframe_pix = box->uObjectElement.u.fPageFrame;
				break;
			case SLIM_TKID_HTEL_embed:
				page_embed_pix = box->uObjectElement.u.fPageEmbed;
				break;
			case SLIM_TKID_HTEL_object:
				page_standby_pix = box->uObjectElement.u.fPageStandBy;
			default:
				break;
			}
			break;
		case SLIM_TKID_HTEL_style:
			page_style_pix = box->uStyleElement.fPageStyle;
			break;
		case SLIM_TKID_HTEL_link:
			page_style_pix = box->uLinkElement.fPageStyle;
			break;
		case SLIM_TKID_HTEL_frame:
			page_frame_pix = box->uFrameElement.fPageFrame;
			break;
		case SLIM_TKID_HTEL_frameset:
			page_frame_pix = box->uFrameSetElement.fPageFrameSet;
			break;
		case SLIM_TKID_HTEL_script:
			page_script_pix = box->uScriptElement.fPageScript;
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_TKID_HTEL_canvas:
			if (TBrowserPane_EnableCanvasElement(self->fBase.fPane)) {
				page_canvas_pix = box->uCanvasElement.fPageCanvas;
			}
			break;
#endif /* SLIM_CONFIG_USE_CANVAS */
		case SLIM_TKID_HTEL_output:
			page_output_pix = box->uOutputElement.fPageOutput;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
	/* Ugh!: delete pane, input, embed window */
	TPageOutline_UnlockItem(outline, in_pix);
	if (page_standby_pix != slim_pix_nil) {
		TPageDepot_DeletePageStandBy(depot, page_standby_pix);
	}
	if (page_image_pix != slim_pix_nil) {
		page_image = TPageDepot_LocateItem(depot, page_image_pix);
		page_image->fOutlinePix = slim_pix_nil;
		page_image->fBase.fImageElement = slim_pix_nil;
		page_image->fBase.fPageImageFlag |= SLIM_PAGEIMAGE_SWAPPED_OUT;
		TPageDepot_UnlocateItem(depot, page_image_pix);
		image_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
		image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
		image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_OUT;
		TPageDepot_UnlocateItem(depot, image_incl_pix);
		depot->fFlag |= SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
		TPageDepot_DeselectFocusTargetByPageImage(depot, page_image_pix);
	}
	if (page_input_pix != slim_pix_nil) {
		page_input = TPageDepot_LockItem(depot, page_input_pix);
		page_input->fOutlinePix = slim_pix_nil;
		if (page_input->fAWSControl != slim_nil) {
			if (page_input->fControlType != SLIM_PAGEINPUT_OPTION &&
				page_input->fControlType != SLIM_PAGEINPUT_OPTGROUP) {
				SLIM_LOG_FUNCENTER(AWS, DeleteControl, 0, ("%d type=%d (DoDeleteNodeX)", page_input->fAWSControl, page_input->fControlType));
				(*TPageMaker_AWSIF(self)->fDeleteControlProc)(TPageMaker_AWSPane(self), page_input->fAWSControl, page_input->fControlType);
				SLIM_LOG_FUNCEXIT((""));
			}
			page_input->fAWSControl = slim_nil;
		}
		TPageDepot_UnlockItem(depot, page_input_pix);
		TPageDepot_DeleteEventByPageInput(depot, page_input_pix);
		TPageDepot_TidyPageInput(depot, page_input_pix);
		TPageDepot_RemoveItem(depot, page_input_pix);
	}
	if (page_output_pix != slim_pix_nil) {
		page_output = TPageDepot_LockItem(depot, page_output_pix);
		page_output->uCommon.fOutlinePix = slim_pix_nil;
		TPageDepot_UnlockItem(depot, page_output_pix);
		TPageDepot_TidyPageOutput(depot, page_output_pix);
		TPageDepot_RemoveItem(depot, page_output_pix);
	}
	if (page_form_pix != slim_pix_nil) {
		page_form = TPageDepot_LocateItem(depot, page_form_pix);
		page_form->fOutlinePix = slim_pix_nil;
		TPageDepot_UnlocateItem(depot, page_form_pix);
		TPageDepot_TidyPageForm(depot, page_form_pix);
		TPageDepot_RemoveItem(depot, page_form_pix);
	}
	if (page_frame_pix != slim_pix_nil) {
		page_frame = TPageDepot_LocateItem(depot, page_frame_pix);
		page_frame->fOutlinePix = slim_pix_nil;
		if (page_frame->fBrowserPane != slim_nil)
			page_frame->fBrowserPane->fFramePix = slim_pix_nil;
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ONLOAD_DONE;
		TPageDepot_UnlocateItem(depot, page_frame_pix);
	}
	if (page_iframe_pix != slim_pix_nil) {
		TPageDepot_DeleteIFrame(depot, page_iframe_pix);
	}
	if (page_embed_pix != slim_pix_nil) {
		TPageDepot_NotifyDeletePageEmbed(depot, page_embed_pix);
		TPageDepot_DeletePageEmbed(depot, page_embed_pix);
	}
	if (page_style_pix != slim_pix_nil) {
		TPageDepot_UnbindPageStyle(depot, page_style_pix);
		TPageDepot_DeletePageStyle(depot, page_style_pix);
	}
	if (page_script_pix != slim_pix_nil) {
		TPageDepot_DeletePageScript(depot, page_script_pix, SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED);
	}
#ifdef SLIM_CONFIG_USE_CANVAS
	if (page_canvas_pix != slim_pix_nil) {
		TPageDepot_DeletePageCanvas(depot, page_canvas_pix);
	}
#endif /* SLIM_CONFIG_USE_CANVAS */

	editor_pix = THTMLPageMaker_NodeEditorPix(self, in_pix);
	if (editor_pix != slim_pix_nil) {
#ifdef SLIM_CONFIG_DEBUG
		TEditorItem_Element *editor_element;
		editor_element = TPageEditor_LockItem(editor, editor_pix);
		SLIM_ASSERT(editor_element->fType->fID != SLIM_EDITOR_TYPEID_ELEMENT
			|| !(editor_element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD));
		TPageEditor_UnlockItem(editor, editor_pix);
#endif
		SLIM_ASSERT(TPageEditor_FirstChild(editor, editor_pix) == slim_pix_nil);
		if (TPageEditor_ItemTypeID(editor, editor_pix) == SLIM_EDITOR_TYPEID_ELEMENT) {
			TPageDepot_DeleteNamedMapByElement(depot, editor_pix);
			TPageEditor_ElementDeleteEventTarget(editor, editor_pix);
			TPageEditor_DeleteElement(editor, editor_pix);
		} else {
			TPageEditor_DeleteTextNode(editor, editor_pix);
		}
	}
	/* Ugh!: should delete depot pix */
}

static void
THTMLPageMaker_DoUnchainNodeX(THTMLPageMaker *self, slim_pix in_pix)
{
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_pix editor_pix, page_style_pix;
	TOutlineItem *outline_item;
	THTMLBox *box;
	slim_pix page_iframe_pix;
	THTMLElementInfo *element_info;
#ifdef SLIM_CONFIG_USE_MEDIA
	THTMLBox *parent_box;
	slim_pix parent_pix;
	THTMLElementInfo *parent_info;
#endif /* SLIM_CONFIG_USE_MEDIA */

	page_iframe_pix = slim_pix_nil;
	box = TPageOutline_LockItem(outline, in_pix);
	outline_item = (TOutlineItem *)box;
	switch (outline_item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_PI:
		switch (outline_item->uPI.fTargetType) {
		case SLIM_OUTLINE_PI_TARGET_XMLSTYLESHEET:
			page_style_pix = (slim_pix)outline_item->uPI.fAuxData;
			if (page_style_pix) {
				TPageDepot_UnchainPageStyle(depot, page_style_pix);
				depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
			}
			break;
		}
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		if (in_pix == depot->fInlineStyleCachingOutlinePix) {
			depot->fInlineStyleCachingOutlinePix = slim_pix_nil;
		}
		element_info = TOutlineItem_GetHTMLElementInfo(outline_item);
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_iframe:
			page_iframe_pix = box->uFrameElement.fPageFrame;
			break;
		case SLIM_TKID_HTEL_object:
			switch (box->uObjectElement.fObjectType) {
			case SLIM_TKID_HTEL_iframe:
				page_iframe_pix = box->uObjectElement.u.fPageFrame;
				break;
			}
			break;
		case SLIM_TKID_HTEL_style:
			if (box->uStyleElement.fPageStyle) {
				TPageDepot_UnchainPageStyle(depot, box->uStyleElement.fPageStyle);
				depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
			}
			break;
		case SLIM_TKID_HTEL_link:
			if (box->uLinkElement.fPageStyle) {
				TPageDepot_UnchainPageStyle(depot, box->uLinkElement.fPageStyle);
				depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
			}
			break;
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_source:
			parent_pix = TPageOutline_ParentItem(outline, in_pix);
			if (parent_pix != slim_pix_nil) {
				parent_box = TPageOutline_LocateItem(outline, parent_pix);
				parent_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem*)parent_box);
				if (parent_info == SLIM_TOKEN_HTEL_audio || parent_info == SLIM_TOKEN_HTEL_video) {
					if (parent_box->uMediaElement.fCandidate == in_pix) {
						/* the node before pointer is removed */
						/* do nothing */
					} else if (parent_box->uMediaElement.fNextCandidate == in_pix) {
						/* the node after pointer is removed */
						parent_box->uMediaElement.fNextCandidate = TPageOutline_NextItem(outline, in_pix);
					}
				}
				TPageOutline_UnlocateItem(outline, parent_pix);
			}
			break;
#endif /* SLIM_CONFIG_USE_MEDIA */
		}
		break;
	default:
		break;
	}
	TPageOutline_UnlockItem(outline, in_pix);
	if (page_iframe_pix != slim_pix_nil) {
		TPageDepot_UnchainIFrame(depot, page_iframe_pix);
	}
	editor_pix = THTMLPageMaker_NodeEditorPix(self, in_pix);
	if (editor_pix != slim_pix_nil) {
#ifdef SLIM_CONFIG_DEBUG
		TEditorItem_Element *editor_element;
		editor_element = TPageEditor_LockItem(editor, editor_pix);
		SLIM_ASSERT(editor_element->fType->fID != SLIM_EDITOR_TYPEID_ELEMENT
			|| !(editor_element->fElementFlag & SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD));
		TPageEditor_UnlockItem(editor, editor_pix);
#endif
		TPageEditor_NotifyUnchainNode(editor, editor_pix);
		TPageEditor_UnchainItem(editor, editor_pix);
	}
}

slim_int
THTMLPageMaker_DoUnchainNode(TPageMaker *in_self, slim_pix in_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;

	THTMLPageMaker_DoUnchainNodeX(self, in_pix);
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_DoDeleteNode(TPageMaker *in_self, slim_pix in_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;

	THTMLPageMaker_DoDeleteNodeX(self, in_pix);
	return SLIM_E_OK;
}

static void
THTMLPageMaker_UnbindDepotObject(THTMLPageMaker *self, slim_int in_flag)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLBox *box;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TPageEmbed *page_embed;
	THTMLElementInfo *element_info;
	slim_pix incl_pix, next_incl_pix, pix, next_pix, outline_pix;
	slim_bool remove, need_delete;

	incl_pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
	while (incl_pix) {
		remove = slim_false;
		next_incl_pix = TPageDepot_NextItem(depot, incl_pix);
		image_incl = TPageDepot_LockItem(depot, incl_pix);
		if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			if ((in_flag & SLIM_DEPOT_ABORTINCL_IMAGE) ||
				image_incl->fState == SLIM_IMAGEINC_NEEDOPEN) {
				pix = TPageDepot_FirstChild(depot, incl_pix);
				while (pix) {
					next_pix = TPageDepot_NextItem(depot, pix);
					page_image = TPageDepot_LocateItem(depot, pix);
					need_delete = (page_image->fPageImageType == SLIM_PAGEIMAGE_NORMAL
								   && ((TPageImageElem *)page_image)->fOutlinePix);
					outline_pix = ((TPageImageElem *)page_image)->fOutlinePix;
					TPageDepot_UnlocateItem(depot, pix);
					if (need_delete) {
						need_delete = slim_false;
						box = TPageOutline_LocateItem(outline, outline_pix);
						element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
						SLIM_ASSERT(element_info != slim_nil);
						switch (element_info->fBase.fID) {
						case SLIM_TKID_HTEL_img:
							if (box->uImageElement.fPageImage == pix) {
								box->uImageElement.fPageImage = slim_pix_nil;
								need_delete = slim_true;
							}
							break;
						case SLIM_TKID_HTEL_input:
							if (box->uInputElement.fPageImage == pix) {
								box->uInputElement.fPageImage = slim_pix_nil;
								need_delete = slim_true;
							}
							break;
						case SLIM_TKID_HTEL_object:
							if (box->uObjectElement.fObjectType == SLIM_TKID_HTEL_img
								&& box->uObjectElement.u.fPageImage == pix) {
								box->uObjectElement.u.fPageImage = slim_pix_nil;
								box->uObjectElement.fObjectType = 0;
								need_delete = slim_true;
							}
							break;
						default:
							break;
						}
						TPageOutline_UnlocateItem(outline, ((TPageImageElem *)page_image)->fOutlinePix);
						if (need_delete)
							TPageDepot_DeletePageImage(depot, pix);
					}
					pix = next_pix;
				}
			}

			pix = TPageDepot_FirstChild(depot, incl_pix);
			if (pix == slim_pix_nil && image_incl->fBase.fContent == slim_nil) {
				/* delete this inclusion */
				remove = TPageDepot_TidyImageInclusion(depot,
					incl_pix, image_incl, SLIM_DEPOT_RENOVATE);
				if (remove) {
					TPageDepot_TidyInclusion(depot, incl_pix, &image_incl->fBase);
				} else {
					SLIM_ASSERT(slim_false);
				}
			} else if (pix == slim_pix_nil || (image_incl->fFlag & SLIM_IMAGEINC_ANIMATION)) {
				/* delete pixmap (keep content, width, height, etc.) */
				TPageDepot_DeleteOutsidePixmap(depot, incl_pix, slim_nil, slim_false);
				/* wait to decode until somebody requests again */
				image_incl->fFlag |= SLIM_IMAGEINC_WAITREQUEST;
				if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(THTMLPageMaker_BrowserWindow(self)))
					image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
				else
					image_incl->fFlag |= SLIM_IMAGEINC_WAITDECODE;
				if (image_incl->fState != SLIM_IMAGEINC_NEEDOPEN)
					image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;
			}
		}
		TPageDepot_UnlockItem(depot, incl_pix);
		if (remove)
			TPageDepot_RemoveItem(depot, incl_pix);
		incl_pix = next_incl_pix;
	}

	if (in_flag & SLIM_DEPOT_ABORTINCL_NSP_STREAM) {
		TPageDepot_DeleteNPInstance(depot);
		TPageDepot_TidyNPStream(depot, SLIM_DEPOT_RENOVATE);
		pix = TPageDepot_FirstChild(depot, depot->fPageEmbedList);
		while (pix) {
			next_pix = TPageDepot_NextItem(depot, pix);
			page_embed = TPageDepot_LockItem(depot, pix);
			if (page_embed->fOutlinePix) {
				box = TPageOutline_LocateItem(outline, page_embed->fOutlinePix);
				element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
				SLIM_ASSERT(element_info != slim_nil);
				switch (element_info->fBase.fID) {
				case SLIM_TKID_HTEL_embed:
					if (box->uEmbedElement.fPageEmbed == pix) {
						box->uEmbedElement.fPageEmbed = slim_pix_nil;
					}
					break;
#ifdef SLIM_CONFIG_USE_MEDIA
				case SLIM_TKID_HTEL_video:
				case SLIM_TKID_HTEL_audio:
					if (box->uEmbedElement.fPageEmbed == pix) {
						box->uEmbedElement.fPageEmbed = slim_pix_nil;
					}
					break;
#endif
				case SLIM_TKID_HTEL_applet:
					if (box->uAppletElement.fPageEmbed == pix) {
						box->uAppletElement.fPageEmbed = slim_pix_nil;
						box->uAppletElement.fEnable = slim_false;
					}
					break;
				case SLIM_TKID_HTEL_object:
					if (box->uObjectElement.fObjectType == SLIM_TKID_HTEL_embed
						&& box->uObjectElement.u.fPageEmbed == pix) {
						box->uObjectElement.u.fPageEmbed = slim_pix_nil;
						box->uObjectElement.fObjectType = 0;
					}
					break;
				default:
					break;
				}
				TPageOutline_UnlocateItem(outline, page_embed->fOutlinePix);
			}
			TPageDepot_UnlockItem(depot, pix);
			TPageDepot_DeletePageEmbed(depot, pix);
			pix = next_pix;
		}
	}

	/* Ugh!: PageFrame */
}

static slim_bool
THTMLPageMaker_UnPageMakeDone(THTMLPageMaker *self, slim_int in_flag)
{
	TBrowserPane *pane = self->fBase.fPane;
	slim_int abort_flag, err, prev_max_w, prev_max_h, max_w, max_h;
	TPageDepot *depot;
	slim_pix incl_pix;
	TPageInclusion *inclusion;
	TPageInclusion_Image *image_incl;

	if (in_flag & SLIM_HTMLMUTATE_FLAG_INITPANEPREF) {
		depot = TPageMaker_PageDepot(&self->fBase);
		TPageDepot_MaxImageWidthHeight(depot, &prev_max_w, &prev_max_h);
		abort_flag = TBrowserPane_SetPagePref(pane);
		TPageDepot_MaxImageWidthHeight(depot, &max_w, &max_h);
		if (max_w > prev_max_w || max_h > prev_max_h) {
			/* image re-decoding may be required */
			incl_pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
			while (incl_pix) {
				inclusion = TPageDepot_LocateItem(depot, incl_pix);
				if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
					image_incl = (TPageInclusion_Image *)inclusion;
					image_incl->fFlag &= ~SLIM_IMAGEINC_DECODEDSIZEAVAIL;
#ifdef SLIM_CONFIG_STEERING
					TPageDepot_ResetImageInclusion(depot, incl_pix);
#if 0 /* or, these parameters' changes needed */
					image_incl->fFlag &= ~SLIM_IMAGEINC_ALLBITS;
					image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;
					TPageDepot_ChainInclusionEntry(depot, SLIM_PAGEINCL_PROCTYPE_PREPARE_IMAGE, inclusion->fProgressEntryItem);
					TWWWImage_Reset(image_incl->fImage);
#endif
#endif
				}
				TPageDepot_UnlocateItem(depot, incl_pix);
				incl_pix = TPageDepot_NextItem(depot, incl_pix);
			}
		}
		THTMLPageMaker_UnbindDepotObject(self, abort_flag);
		TPageDepot_AbortInclusion(&pane->fPageDepot, abort_flag);
	}
	if (in_flag & SLIM_HTMLMUTATE_FLAG_RESTARTCSS) {
		err = TPageDepot_ResetStyleSheets(&pane->fPageDepot);
		if (err == SLIM_E_NOMEM)
			return slim_false;
	}
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (in_flag & SLIM_HTMLMUTATE_FLAG_CHANGEDCSS) {
		err = TPageDepot_ResetStyleSheetsCache(&pane->fPageDepot);
		if (err == SLIM_E_NOMEM)
			return slim_false;
	}
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	TBrowserPane_ReadyUpdateFocusStyleForRePageMake(pane);
	return slim_true;
}

static void
THTMLPageMaker_ClearParagraphCloseFlag(THTMLPageMaker *self, slim_pix in_parent_pix)
{
	TPageEditor *editor = THTMLPageMaker_PageEditor(self);
	slim_pix pix, para_pix;
	TEditorBeforeThis *before_this;
	TEditorItem_Paragraph *para;

	before_this = &self->fBase.fBeforeThis;
	para_pix = slim_pix_nil;
	if (before_this->fBoxPix != slim_pix_nil) {
		if (TPageEditor_ItemTypeID(editor, before_this->fBoxPix) == SLIM_EDITOR_TYPEID_BLOCK) {
			para_pix = TPageEditor_PrevItem(editor, before_this->fBoxPix);
		}
	} else {
		pix = THTMLPageMaker_NodeEditorPix(self, in_parent_pix);
		if (pix != slim_pix_nil) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_ELEMENT);
			pix = TPageEditor_ElementBoxPix(editor, pix);
			if (pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, pix) == SLIM_EDITOR_TYPEID_BLOCK) {
				para_pix = TPageEditor_LastChild(editor, pix);
			}
		}
	}
	if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(editor, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH) {
		para = TPageEditor_LocateItem(editor, para_pix);
		para->fParaFlag &= ~SLIM_EDITOR_PARA_CLOSED;
		TPageEditor_UnlocateItem(editor, para_pix);
	}
}

slim_int
THTMLPageMaker_MutateProgress(THTMLPageMaker *self)
{
	THTMLMutateManager *manager = &self->fManager;
	TNetDoc *netdoc = TPageMaker_NetDoc(self);
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TBrowserPane *pane = self->fBase.fPane;
	TPageDepotClass *depot_class = pane->fClass->fPageDepotClass;
	THTMLPageMakerProgressState *primary_state = &self->fPrimaryState;
	THTMLMutateState *item;
	slim_int err, cmp, check_dir;
	slim_bool skip_partial;
	slim_pix pix, next_pix, check_pix, mutation_pix;

	err = SLIM_E_OK;
	pix = THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager));
	while(pix) {
		item = THTMLMutateManager_LockItem(manager, pix);
		switch(item->fState) {
		case SLIM_HTMLMUTATE_STATE_WAIT_START:
			item->fState = SLIM_HTMLMUTATE_STATE_START;
			/* through */
		case SLIM_HTMLMUTATE_STATE_START:
			if (item->fType == SLIM_HTMLMUTATE_REPLACE_ELEMENT)
				THTMLPageMaker_MutateChangeToReplace(self, item);
			if (item->fChildStartPix) {
				cmp = TPageOutline_NodeCmp(outline, primary_state->fTraverseFormat.fPix, primary_state->fTraverseFormat.fDirection,
					item->fChildEndPix, SLIM_UP);
				if (cmp == SLIM_NODE_CMP_FOLLOWING) {
					item->fOriginalRootPix = THTMLPageMaker_ParentItem(self, item->fChildStartPix);
					THTMLPageMaker_StartUnformat(self, primary_state, item->fOriginalRootPix, item->fChildStartPix, item->fChildEndPix, slim_false);
				} else if (cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
					/* do nothing */
				} else {
					item->fOriginalRootPix = THTMLPageMaker_ParentItem(self, item->fChildStartPix);
					THTMLPageMaker_RewindState(self, primary_state, item->fChildStartPix, SLIM_DOWN, item->fOriginalRootPix, item->fChildStartPix);
					THTMLPageMaker_StartUnformat(self, primary_state, item->fOriginalRootPix, item->fChildStartPix, item->fChildEndPix, slim_false);
				}
			}
			item->fState = SLIM_HTMLMUTATE_STATE_CHILD_UNFORMAT;
			/* through */
		case SLIM_HTMLMUTATE_STATE_CHILD_UNFORMAT:
			if (primary_state->fUnformatStartPix != slim_pix_nil) {
				SLIM_LOG_FUNCENTER(THTMLPageMaker, UnformatProgress, self, ("100 CHILD_UNFORMAT"));
				err = THTMLPageMaker_UnformatProgress(self, primary_state, THTMLPageMaker_BrowserPref(self)->fPageMakerMaxStayTime);
				SLIM_LOG_FUNCEXIT( ("ret=%d", err));
				if (err != SLIM_E_OK)
					break;
				if (primary_state->fStateFlag & SLIM_HTMLMAKER_UNFORMAT_INSELECT) {
					item->fFlag |= SLIM_HTMLMUTATE_FLAG_CHILDINSELECT;
				} else {
					item->fFlag &= ~SLIM_HTMLMUTATE_FLAG_CHILDINSELECT;
				}
			}
			if (item->fOldStartPix) {
				cmp = TPageOutline_NodeCmp(outline, primary_state->fTraverseFormat.fPix, primary_state->fTraverseFormat.fDirection,
					item->fOldEndPix, SLIM_UP);
				if (cmp == SLIM_NODE_CMP_FOLLOWING) {
					item->fTargetRootPix = THTMLPageMaker_ParentItem(self, item->fOldStartPix);
					THTMLPageMaker_StartUnformat(self, primary_state, item->fTargetRootPix, item->fOldStartPix, item->fOldEndPix, slim_false);
				} else if (cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
					/* do nothing */
				} else {
					item->fTargetRootPix = THTMLPageMaker_ParentItem(self, item->fOldStartPix);
					THTMLPageMaker_RewindState(self, primary_state, item->fOldStartPix, SLIM_DOWN, item->fTargetRootPix, slim_pix_nil);
					THTMLPageMaker_StartUnformat(self, primary_state, item->fTargetRootPix, item->fOldStartPix, item->fOldEndPix, slim_false);
				}
			}
			item->fState = SLIM_HTMLMUTATE_STATE_OLD_UNFORMAT;
			/* through */
		case SLIM_HTMLMUTATE_STATE_OLD_UNFORMAT:
			if (primary_state->fUnformatStartPix != slim_pix_nil) {
				SLIM_LOG_FUNCENTER(THTMLPageMaker, UnformatProgress, self, ("100 OLD_UNFORMAT"));
				err = THTMLPageMaker_UnformatProgress(self, primary_state, THTMLPageMaker_BrowserPref(self)->fPageMakerMaxStayTime);
				SLIM_LOG_FUNCEXIT(("ret=%d", err));
				if (err != SLIM_E_OK)
					break;
				if (primary_state->fStateFlag & SLIM_HTMLMAKER_UNFORMAT_INSELECT) {
					item->fFlag |= SLIM_HTMLMUTATE_FLAG_OLDINSELECT;
				} else {
					item->fFlag &= ~SLIM_HTMLMUTATE_FLAG_OLDINSELECT;
				}
			}
			item->fState = SLIM_HTMLMUTATE_STATE_CHAIN;
			/* through */
		case SLIM_HTMLMUTATE_STATE_CHAIN:
			skip_partial = slim_false;
			if (item->fParentPix && item->fChildStartPix && item->fType != SLIM_HTMLMUTATE_STYLE) {
				SLIM_ASSERT(item->fType == SLIM_HTMLMUTATE_INSERT || item->fType == SLIM_HTMLMUTATE_REPLACE);
				if (item->fBeforeThis) {
					check_pix = item->fBeforeThis; check_dir = SLIM_DOWN;
				} else {
					check_pix = item->fParentPix; check_dir = SLIM_UP;
				}
				cmp = TPageOutline_NodeCmp(outline, primary_state->fTraverseFormat.fPix, primary_state->fTraverseFormat.fDirection,
					check_pix, check_dir);
				if (cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
					skip_partial = slim_true;
				} else if (cmp == SLIM_NODE_CMP_PRECEDING) {
					THTMLPageMaker_RewindState(self, primary_state, check_pix, check_dir, item->fParentPix, item->fChildStartPix);
					skip_partial = slim_true;
				} else {
					/* start partial */
				}
			}
			switch(item->fType) {
			case SLIM_HTMLMUTATE_INSERT:
				PageDepot_NotifyMutation(depot_class, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, item->fParentPix, TPageOutline_ParentItem(outline, item->fChildStartPix), slim_pix_nil);
				TNetDoc_DoChainChildBefore(netdoc, item->fParentPix, item->fBeforeThis, item->fChildStartPix, item->fChildEndPix);
				break;
			case SLIM_HTMLMUTATE_REPLACE:
				mutation_pix = (item->fChildStartPix) ? TPageOutline_ParentItem(outline, item->fChildStartPix) : slim_pix_nil;
				PageDepot_NotifyMutation(depot_class, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, item->fParentPix, mutation_pix, slim_pix_nil);
				if (item->fOldStartPix)
					TNetDoc_NotifyUnchainPageDepot(netdoc, item->fOldStartPix, item->fOldEndPix);
				if (item->fChildStartPix)
					TNetDoc_DoChainChildBefore(netdoc, item->fParentPix, item->fBeforeThis, item->fChildStartPix, item->fChildEndPix);
				if (item->fOldStartPix) {
					TNetDoc_DoUnchainTreeX(netdoc, item->fOldStartPix, item->fOldEndPix, slim_false);
				}
				if (item->fPartialRootPix != slim_pix_nil) {
					SLIM_ASSERT(TPageOutline_ItemTypeID(outline, item->fPartialRootPix) == SLIM_OUTLINE_TYPEID_ROOT);
					SLIM_ASSERT(TPageOutline_FirstChild(outline, item->fPartialRootPix) == slim_pix_nil);
					TPageOutline_DeleteNode(outline, item->fPartialRootPix);
					item->fPartialRootPix = slim_pix_nil;
				}
				break;
			case SLIM_HTMLMUTATE_REMOVE:
				if (item->fParentPix) {
					cmp = TPageOutline_NodeCmp(outline, primary_state->fTraverseFormat.fPix, primary_state->fTraverseFormat.fDirection,
						item->fParentPix, SLIM_UP);
					if (cmp == SLIM_NODE_CMP_PRECEDING) {
						THTMLPageMaker_ClearParagraphCloseFlag(self, item->fParentPix);
					}
				}
				PageDepot_NotifyMutation(depot_class, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, item->fParentPix, slim_pix_nil, slim_pix_nil);
				TNetDoc_DoUnchainTree(netdoc, item->fOldStartPix, item->fOldEndPix);
				break;
			}

			if (!THTMLPageMaker_UnPageMakeDone(self, item->fFlag)) {
				err = SLIM_E_NOMEM;
				break;
			}

			err = SLIM_E_OK;
			SLIM_ASSERT(self->fCurrentState != &self->fPartialState);
			if (item->fChildStartPix) {
				if (item->fType == SLIM_HTMLMUTATE_STYLE) {
					cmp = TPageOutline_NodeCmp(outline, primary_state->fTraverseFormat.fPix, primary_state->fTraverseFormat.fDirection,
						item->fChildStartPix, SLIM_DOWN);
					if (cmp == SLIM_NODE_CMP_DIFFERENT_TREE || cmp == SLIM_NODE_CMP_PRECEDING) {
						skip_partial = slim_true;
					}
				}
				if (skip_partial) {
					if (item->fParentPix)
						THTMLPageMaker_ClearParagraphCloseFlag(self, item->fParentPix);
					if (item->fOriginalRootPix != slim_pix_nil) {
						THTMLPageMaker_RequestPartialFormat(self, item->fOriginalRootPix,
							(item->fFlag & SLIM_HTMLMUTATE_FLAG_CHILDINSELECT));
						THTMLPageMaker_RenumberListCounter(self, item->fOriginalRootPix, slim_false);
					}
				} else {
					SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), item->fChildStartPix));
					THTMLPageMaker_StartPartial(self, item->fChildStartPix, item->fChildEndPix,
						item->fOriginalRootPix, (item->fFlag & SLIM_HTMLMUTATE_FLAG_CHILDINSELECT), &item->fInvokerInfo);
				}
			} else if (item->fTargetRootPix) {
				THTMLPageMaker_RequestPartialFormat(self, item->fTargetRootPix,
					(item->fFlag & SLIM_HTMLMUTATE_FLAG_OLDINSELECT));
				THTMLPageMaker_RenumberListCounter(self, item->fTargetRootPix, slim_false);
			}
			break;
		}
		THTMLMutateManager_UnlockItem(manager, pix);
		if (err != SLIM_E_OK)
			break;
		next_pix = THTMLMutateManager_NextItem(manager, pix);
		THTMLMutateManager_RemoveItem(manager, pix);
		if (self->fCurrentState == &self->fPartialState)
			break;
		pix = next_pix;
	}
	return err;
}

static slim_bool
THTMLPageMaker_RequestChainChildBefore(THTMLPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	return THTMLMutateManager_NewInsert(&self->fManager, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, in_requester, in_invoker) != slim_pix_nil;
}

static slim_bool
THTMLPageMaker_RequestReplaceChild(THTMLPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_start_pix,
	slim_pix in_child_end_pix, slim_pix in_old_start_pix, slim_pix in_old_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	SLIM_ASSERT((in_child_start_pix == in_child_end_pix) ||TPageMaker_ParentItem(self, in_child_start_pix) == TPageMaker_ParentItem(self, in_child_end_pix));
	SLIM_ASSERT((in_old_start_pix == in_old_end_pix) || (TPageMaker_ParentItem(self, in_old_start_pix) == TPageMaker_ParentItem(self, in_old_end_pix)));
	return THTMLMutateManager_NewReplace(&self->fManager, in_parent_pix, in_child_start_pix, in_child_end_pix,
		in_old_start_pix, in_old_end_pix, in_requester, in_invoker) != slim_pix_nil;
}

static slim_bool
THTMLPageMaker_RequestReplaceElement(THTMLPageMaker *self, slim_pix in_parent_pix,
	slim_int in_replace_type, slim_pix in_partial_root_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	slim_pix first_child_pix, last_child_pix;

	first_child_pix = TPageMaker_FirstChild(self, in_partial_root_pix);
	last_child_pix = TPageMaker_LastChild(self, in_partial_root_pix);
	return THTMLMutateManager_NewReplaceElement(&self->fManager, in_parent_pix, in_replace_type,
		in_partial_root_pix, first_child_pix, last_child_pix, in_requester, in_invoker) != slim_pix_nil;
}

static slim_bool
THTMLPageMaker_RequestInsertElement(THTMLPageMaker *self, slim_pix in_parent_pix,
	slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	SLIM_ASSERT((in_child_start_pix == in_child_end_pix) ||TPageMaker_ParentItem(self, in_child_start_pix) == TPageMaker_ParentItem(self, in_child_end_pix));
	return THTMLMutateManager_NewReplaceElement(&self->fManager, in_parent_pix, in_replace_type,
		slim_pix_nil, in_child_start_pix, in_child_end_pix, slim_nil, in_invoker) != slim_pix_nil;
}

static slim_bool
THTMLPageMaker_RequestUnchain(THTMLPageMaker *self, slim_pix in_parent_pix, slim_pix in_start_pix, slim_pix in_end_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	return THTMLMutateManager_NewRemove(&self->fManager, in_parent_pix, in_start_pix, in_end_pix, in_requester, in_invoker) != slim_pix_nil;
}

static slim_bool
THTMLPageMaker_InhibitNewEditorBox(THTMLPageMaker *self)
{
	TPageDepot *depot;
	TCSSRulePrecSelInfo info;
	TStyleTuple style;
	slim_int spec;

	/* not create any editor box items until CSSParser restarts
	   by "* {display:none;}" with the strongest specificity. */
	/* Ugh!: dirty */
	depot = THTMLPageMaker_PageDepot(self);
	TCSSRulePrecSelInfo_Tidy(&info);
	info.fNextPrecSelInfo = slim_pix_nil;
	info.fType = SLIM_CSS_PRECSEL_NONE;
	style.uScalar.fType = SLIM_STYLE_TUPLE_ENUM;
	style.uScalar.fName = SLIM_STYLE_NAME_DISPLAY;
	style.uScalar.fFlag = SLIM_STYLE_READONLY;
	style.uScalar.fEnum = SLIM_STYLE_ENUM_NONE;
	spec = SLIM_FLAG_NONE;
	CSSParser_SetTypeSpecificity(&spec, SLIM_CSS_STYLE_TYPE_USER);
	CSSParser_IncSpecificity(&spec, 0xff, 0xff, 0xff);
	SLIM_CSS_SPECIFICITY_SET_IMPORTANT(spec, SLIM_CSS_STYLE_TYPE_IMPORTANT_USER);
	if (!TCSSParser_AddRule(&depot->fCSSParser, slim_nil, &info, SLIM_TOKEN_CSSP_display, &style, spec))
		return slim_false;
	depot->fFlag |= SLIM_DEPOT_INHIBIT_APPLYSTYLE;
	return slim_true;
}

slim_int
THTMLPageMaker_RequestRePagemake(TPageMaker *in_self, slim_pix in_pix, slim_int in_flag)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLMutateManager *manager;
	THTMLMutateState *item;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	slim_pix top_pix, pix;
	slim_int flag;
	slim_bool need_restart_css;

	flag = SLIM_FLAG_NONE;
	if (in_flag & SLIM_REPAGEMAKE_FLAG_INITPANEPREF)
		flag |= SLIM_HTMLMUTATE_FLAG_INITPANEPREF;
	if (in_flag & SLIM_REPAGEMAKE_FLAG_RESTARTCSS)
		flag |= SLIM_HTMLMUTATE_FLAG_RESTARTCSS;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (in_flag & SLIM_REPAGEMAKE_FLAG_CHANGEDCSS)
		flag |= SLIM_HTMLMUTATE_FLAG_CHANGEDCSS;
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

	top_pix = in_pix;
	if (top_pix == slim_pix_nil) {
		/* full repagemake */
		top_pix = TPageOutline_FindHTMLElement(outline);
	}
	if (top_pix == slim_pix_nil || !(outline->fFlag & SLIM_OUTLINE_DOCTREEREADY)) {
		/* PageMaker is not started */
		if (!THTMLPageMaker_UnPageMakeDone(self, flag))
			return SLIM_E_NOMEM;
		return SLIM_E_OK;
	}

	manager = &self->fManager;

	pix = THTMLMutateManager_LastChild(manager, THTMLMutateManager_Root(manager));
	while (pix != slim_pix_nil) {
		item = THTMLMutateManager_LocateItem(manager, pix);
		if (item->fType != SLIM_HTMLMUTATE_STYLE
			|| item->fState != SLIM_HTMLMUTATE_STATE_WAIT_START) {
			THTMLMutateManager_UnlocateItem(manager, pix);
			break;
		} else if (item->fChildStartPix == top_pix) {
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
			need_restart_css = (flag & (SLIM_HTMLMUTATE_FLAG_RESTARTCSS|SLIM_HTMLMUTATE_FLAG_CHANGEDCSS))
				&& !(item->fFlag & (SLIM_HTMLMUTATE_FLAG_RESTARTCSS|SLIM_HTMLMUTATE_FLAG_CHANGEDCSS));
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
			need_restart_css = (flag & SLIM_HTMLMUTATE_FLAG_RESTARTCSS)
				&& !(item->fFlag & SLIM_HTMLMUTATE_FLAG_RESTARTCSS);
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
			item->fFlag |= flag;
			THTMLMutateManager_UnlocateItem(manager, pix);
			if (need_restart_css) {
				if (!THTMLPageMaker_InhibitNewEditorBox(self))
					return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
		THTMLMutateManager_UnlocateItem(manager, pix);
		pix = THTMLMutateManager_PrevItem(manager, pix);
	}

#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (in_flag & (SLIM_REPAGEMAKE_FLAG_RESTARTCSS|SLIM_REPAGEMAKE_FLAG_CHANGEDCSS)) {
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	if (in_flag & SLIM_REPAGEMAKE_FLAG_RESTARTCSS) {
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
		if (!THTMLPageMaker_InhibitNewEditorBox(self))
			return SLIM_E_NOMEM;
	}
	if (!THTMLMutateManager_NewStyle(&self->fManager, top_pix, slim_nil, flag, TPageDepot_ReqInclContext(depot)))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_IsWaitForRequest(THTMLPageMaker *self, slim_pix in_outline_pix, slim_bool in_mutation)
{
	THTMLMutateManager *manager = &self->fManager;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	slim_pix pix;
	THTMLMutateState *item;

	pix = THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager));
	while(pix) {
		item = THTMLMutateManager_LocateItem(manager, pix);
		if (in_mutation && item->fType == SLIM_HTMLMUTATE_STYLE) {
			/* skip */
		} else {
			if (item->fParentPix) {
				if (TPageOutline_IsAncestorOf(outline, item->fParentPix, in_outline_pix) ||
					TPageOutline_IsAncestorOf(outline, in_outline_pix, item->fParentPix)) {
					THTMLMutateManager_UnlocateItem(manager, pix);
					return slim_true;
				}
			}
			if (item->fChildStartPix) {
				if (TPageOutline_IsDescendantOf(outline, in_outline_pix, item->fChildStartPix, item->fChildEndPix) ||
					TPageOutline_IsAncestorOf(outline, in_outline_pix, item->fChildStartPix)) {
					THTMLMutateManager_UnlocateItem(manager, pix);
					return slim_true;
				}
			}
			if (item->fOldStartPix) {
				if (TPageOutline_IsDescendantOf(outline, in_outline_pix, item->fOldStartPix, item->fOldEndPix) ||
					TPageOutline_IsAncestorOf(outline, in_outline_pix, item->fOldStartPix)) {
					THTMLMutateManager_UnlocateItem(manager, pix);
					return slim_true;
				}
			}
		}
		THTMLMutateManager_UnlocateItem(manager, pix);
		pix = THTMLMutateManager_NextItem(manager, pix);
	}
	return slim_false;
}

slim_bool
THTMLPageMaker_IsWaitForMutation(TPageMaker *in_self, slim_pix in_outline_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	return THTMLPageMaker_IsWaitForRequest(self, in_outline_pix, slim_true);
}

static slim_int
THTMLPageMaker_IsWaitForFormatAncestor(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLElementInfo *in_info)
{
	THTMLBox *box;
	slim_pix pix;
	TOutlineItem *item;
	THTMLElementInfo *info;
	slim_int ok;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);

	pix = TPageOutline_ParentItem(outline, in_outline_pix);
	while(pix) {
		item = TPageOutline_LocateItem(outline, pix);
		info = TOutlineItem_GetHTMLElementInfo(item);
		switch(info->fBase.fID) {
		case SLIM_TKID_HTEL_head:
			ok = SLIM_E_OK;
			break;
		case SLIM_TKID_HTEL_body:
			ok = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_TKID_HTEL_frameset:
			if (in_info->fFlag & SLIM_HTELEM_PARSER_FRAMER)
				ok = SLIM_E_WOULDBLOCK;
			else
				ok = SLIM_E_OK;
			break;
		default:
			box = (THTMLBox*)item;
			if (box->uElement.fBase.fEditorElement == slim_pix_nil
				|| (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE)) {
				ok = SLIM_E_INVAL;
			} else {
				ok = SLIM_E_WOULDBLOCK;
			}
			break;
		case SLIM_TKID_HTEL_UNKNOWN:
			ok = SLIM_E_INVAL;
			break;
		}
		TPageOutline_UnlocateItem(outline, pix);
		if (ok != SLIM_E_INVAL)
			return ok;
		/* undecided */
		pix = TPageOutline_ParentItem(outline, pix);
	}
	SLIM_ASSERT(slim_false);
	return SLIM_E_OK;
}

slim_bool
THTMLPageMaker_IsWaitForFormat(TPageMaker *in_self, slim_pix in_outline_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	TBrowserPane *pane = TPageMaker_Pane(in_self);
	THTMLPageMakerProgressState *primary_state = &self->fPrimaryState;
	THTMLPageMakerProgressState *partial_state = &self->fPartialState;
	TOutlineItem *item;
	slim_int ok, readable_dir, format_dir, child_id;
	slim_pix readable_pix, format_pix, pix;
	slim_bool wait;
	THTMLElementInfo *info;

	/* check partial format */
	if (self->fCurrentState == partial_state) {
		SLIM_ASSERT(partial_state->fPartialStartPix != slim_pix_nil);
		SLIM_ASSERT(partial_state->fPartialEndPix != slim_pix_nil);
		if (TPageOutline_IsDescendantOf(outline, in_outline_pix, partial_state->fPartialStartPix, partial_state->fPartialEndPix))
			return slim_true;
	}
	if (primary_state->fUnformatStartPix) {
		SLIM_ASSERT(primary_state->fUnformatEndPix != slim_pix_nil);
		if (TPageOutline_IsDescendantOf(outline, in_outline_pix, primary_state->fUnformatStartPix, primary_state->fUnformatEndPix))
			return slim_true;
	}
	if (THTMLPageMaker_IsWaitForRequest(self, in_outline_pix, slim_false))
		return slim_true;
	if (pane->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE)
		return slim_false;
	if ((TPageOutline_IsAncestorOf(outline, outline->fUnchainRoot, in_outline_pix)) ||
		(TPageOutline_IsAncestorOf(outline, outline->fDeleteRoot, in_outline_pix))) {
		/* lone items */
		return slim_false;
	}
	if (!(outline->fFlag & SLIM_OUTLINE_DOCTREEREADY)) {
		return slim_false;
	}
	if (!(outline->fFlag & SLIM_OUTLINE_CLOSEDOCUMENT)) {
		TPageOutline_Readable(outline, &readable_pix, &readable_dir);
		if (TPageOutline_NodeCmp(outline, readable_pix, readable_dir, in_outline_pix, SLIM_DOWN) == SLIM_NODE_CMP_PRECEDING) {
			/* appendChild(obj) behind script and so on. */
			return slim_false;
		}
	}
	format_pix = primary_state->fTraverseFormat.fPix;
	format_dir = primary_state->fTraverseFormat.fDirection;
	if (format_pix == THTMLPageMaker_Root(self) && format_dir == SLIM_UP) {
		/* main pagemaker is done */
	} else {
		/* whether in_outline_pix is in body or frameset */
		child_id = SLIM_TKID_HTEL_UNKNOWN;
		pix = in_outline_pix;
		while(pix) {
			item = TPageOutline_LocateItem(outline, pix);
			info = TOutlineItem_GetHTMLElementInfo(item);
			if (info->fBase.fID == SLIM_TKID_HTEL_html) {
				TPageOutline_UnlocateItem(outline, pix);
				if ((child_id == SLIM_TKID_HTEL_body)||(child_id == SLIM_TKID_HTEL_frameset)) {
					if (TPageOutline_NodeCmp(outline, format_pix, format_dir, in_outline_pix, SLIM_DOWN) == SLIM_NODE_CMP_PRECEDING)
						return slim_true;
				}
				break;
			}
			TPageOutline_UnlocateItem(outline, pix);
			child_id = info->fBase.fID;
			pix = TPageOutline_ParentItem(outline, pix);
		}
	}
	/* check formatting */
	wait = slim_false;
	item = TPageOutline_LocateItem(outline, in_outline_pix);
	if (TOutlineItem_IsHTMLElement(item)){
		info = TOutlineItem_GetHTMLElementInfo(item);
		if (item->uElement.fEditorElement == slim_pix_nil
			|| (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE)) {
			/* editor is not ready */
			/* see THTMLPageMaker_OpenElementBox() */
			switch(info->fBase.fID) {
			case SLIM_TKID_HTEL_html:
			case SLIM_TKID_HTEL_head:
			case SLIM_TKID_HTEL_title:
			case SLIM_TKID_HTEL_meta:
			case SLIM_TKID_HTEL__end_form:
			case SLIM_TKID_HTEL_script:
				wait = slim_false;
				break;
			case SLIM_TKID_HTEL_body:
			case SLIM_TKID_HTEL_frameset:
			case SLIM_TKID_HTEL_frame:
				SLIM_DP(("outline tree is ready but editor tree is not ready"));
				wait = slim_true;
				break;
			default:
				ok = THTMLPageMaker_IsWaitForFormatAncestor(self, in_outline_pix, info);
				if (ok == SLIM_E_WOULDBLOCK) {
					SLIM_DP(("outline tree is ready but editor tree is not ready"));
					wait = slim_true;
				} else
					wait = slim_false;
			}
		}
	}
	TPageOutline_UnlocateItem(outline, in_outline_pix);
	return wait;
}

static slim_bool
THTMLPageMaker_IsPartialPageMaking(THTMLPageMaker *self)
{
	TNetDoc *netdoc = self->fBase.fNetDoc;
	THTMLMutateManager *manager = &self->fManager;
	THTMLPageMakerProgressState *primary_state = &self->fPrimaryState;

	if (primary_state->fUnformatStartPix != slim_pix_nil)
		return slim_true;
	if (self->fCurrentState == &self->fPartialState)
		return slim_true;
	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return slim_true;
	if (THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager)) != slim_pix_nil)
		return slim_true;
	return slim_false;
}

slim_int
THTMLPageMaker_InsertBeforeNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_before_this,
	slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	TNetDoc *netdoc = THTMLPageMaker_NetDoc(self);
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	slim_int err;

	if (self->fPageMakerFlag & SLIM_HTMLMAKER_ERROR)
		return SLIM_E_NOMEM;
	/* check IsWaitForMutation */
	if (THTMLPageMaker_IsPartialPageMaking(self))
		return SLIM_E_WOULDBLOCK;
	if (in_before_this == slim_pix_nil) {
		/* special case */
		TPageOutline_PrepareHTMLAppendChild(outline, in_parent_pix, &in_parent_pix, &in_before_this);
	}
	err = TNetDoc_CheckInsertBefore(netdoc, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, in_invoker);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	if (!THTMLPageMaker_RequestChainChildBefore(self, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, slim_nil, in_invoker))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_ReplaceChildNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix,
	slim_pix in_old_pix, TInvokerInfo *in_invoker)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	TNetDoc *netdoc = THTMLPageMaker_NetDoc(self);
	slim_int err;

	if (self->fPageMakerFlag & SLIM_HTMLMAKER_ERROR)
		return SLIM_E_NOMEM;
	/* check IsWaitForMutation */
	if (THTMLPageMaker_IsPartialPageMaking(self))
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckReplaceChild(netdoc, in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix, in_invoker);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	if (!THTMLPageMaker_RequestReplaceChild(self, in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix, in_old_pix, slim_nil, in_invoker))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_ReplaceElement(TPageMaker *in_self, slim_pix in_parent_pix, slim_int in_replace_type,
	slim_pix in_partial_root_pix, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;

	if (self->fPageMakerFlag & SLIM_HTMLMAKER_ERROR)
		return SLIM_E_NOMEM;
	if (!THTMLPageMaker_RequestReplaceElement(self, in_parent_pix,
		in_replace_type, in_partial_root_pix, in_requester, in_invoker))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_InsertElement(TPageMaker *in_self, slim_pix in_parent_pix, slim_int in_replace_type,
	slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	TNetDoc *netdoc = THTMLPageMaker_NetDoc(self);
	slim_int err;

	if (self->fPageMakerFlag & SLIM_HTMLMAKER_ERROR)
		return SLIM_E_NOMEM;
	if (THTMLPageMaker_IsPartialPageMaking(self))
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckInsertBefore(netdoc, in_parent_pix, slim_pix_nil, in_child_start_pix, in_child_end_pix, in_invoker);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	if (!THTMLPageMaker_RequestInsertElement(self, in_parent_pix, in_replace_type, in_child_start_pix, in_child_end_pix, in_invoker))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_RemoveChildNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	THTMLPageMaker *self = (THTMLPageMaker*)in_self;
	TNetDoc *netdoc = THTMLPageMaker_NetDoc(self);
	slim_int err;

	if (self->fPageMakerFlag & SLIM_HTMLMAKER_ERROR)
		return SLIM_E_NOMEM;
	if (THTMLPageMaker_IsPartialPageMaking(self))
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckRemoveChild(netdoc, in_parent_pix, in_child_start_pix, in_child_end_pix, in_invoker);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	if (!THTMLPageMaker_RequestUnchain(self, in_parent_pix, in_child_start_pix, in_child_end_pix, slim_nil, in_invoker))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_bool
THTMLPageMaker_IsRequestingMutation(TPageMaker *in_self, slim_opaque in_requester)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	THTMLMutateManager *manager = &self->fManager;
	THTMLMutateState *item;
	slim_pix pix;

	pix = THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager));
	while(pix) {
		item = THTMLMutateManager_LocateItem(manager, pix);
		if (item->fRequester == in_requester) {
			THTMLMutateManager_UnlocateItem(manager, pix);
			return slim_true;
		}
		THTMLMutateManager_UnlocateItem(manager, pix);
		pix = THTMLMutateManager_NextItem(manager, pix);
	}
	return slim_false;
}

/* side effect */

slim_int
THTMLPageMaker_ReplaceScriptListener(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLAttrInfo *in_attr_info,
	slim_char *in_value, slim_int in_value_len)
{
	THTMLBox *box;
	slim_pix outline_pix, event_target_pix, listener_pix;
	slim_int event_type;
	TNetDoc *netdoc = TPageMaker_NetDoc(self);
	TPageOutline *outline = TPageMaker_PageOutline(self);
	TPageDepot *depot;
	THTMLElementInfo *element_info;

	box = TPageMaker_LocateItem(self, in_outline_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	TPageMaker_UnlocateItem(self, in_outline_pix);
	outline_pix = (element_info->fFlag & SLIM_HTELEM_PARSER_ADDSCRIPTTOROOT) ? TPageOutline_Root(outline) : in_outline_pix;
	event_type = THTMLElementInfo_AttrInfoAcceptEventType(element_info, in_attr_info);
	if (event_type == SLIM_PAGEEVENT_TYPEID_NONE)
		return SLIM_E_OK;
	if (!TNetDoc_OutlineEventTarget(netdoc, outline_pix, &depot, &event_target_pix))
		return SLIM_E_NOMEM;
	if (depot == slim_nil || event_target_pix == slim_pix_nil)
		return SLIM_E_OK;
	listener_pix = TPageDepot_ReplaceScriptListener(depot, event_target_pix,
		event_type, (slim_opaque)slim_nil, in_value, in_value_len);
	if (listener_pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_ReadHTMLLinkAttribute(THTMLPageMaker *self, slim_pix in_pix,
	slim_bool *out_stylesheet, slim_bool *out_css, TURLString *out_url,
	slim_int *out_media_types, TFixedString *out_title, slim_int *out_charset, slim_int *out_flag)
{
	TBrowserPane *pane = TPageMaker_Pane(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	TNetDoc *netdoc = TPageMaker_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	slim_int charset = TPageOutline_ContentStringCharSet(outline);
	slim_int attr_charset;
	TOutlineItem_Element *item;
	TOutlineAttributesReader reader;
	TURLString url = slim_nil;
	TFixedString title = slim_nil;
	slim_bool css = slim_true, stylesheet = slim_false;
	slim_bool alternate = slim_false;
	slim_int err = SLIM_E_OK, media_types, mimetype;
	slim_split_ss ss[2];
	slim_pix attr_pix;
	TCharSetInfo *charset_info;

	media_types = depot->fClass->fDefaultMediaType;
	attr_charset = SLIM_CHARSET_UNCERTAIN;
	item = TPageOutline_LocateItem(outline, in_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(outline, in_pix);
	TOutlineAttributesReader_Start(&reader, outline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)) {
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID) {
		case SLIM_TKID_HTAT_href:
			SLIM_ASSERT(url == slim_nil);
			err = slim_www_make_html_url(TNetDoc_BaseURL(netdoc),
				reader.fValue.s, reader.fValue.len, charset,
				netdoc->fContentParserStore.uContentParser.fClass->fURLSchemeInfoClass, pane, &url, slim_nil);
			break;
		case SLIM_TKID_HTAT_rel:
			ss[0] = reader.fValue;
			while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
				if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("stylesheet"), 10))
					stylesheet = slim_true;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("alternate"), 9))
					alternate = slim_true;
			}
			break;
		case SLIM_TKID_HTAT_media:
			if (reader.fValue.len > 0)
				media_types = slim_www_read_html_media(depot, reader.fValue.s, reader.fValue.len);
			break;
		case SLIM_TKID_HTAT_type:
			if (MIMEInfo_ReadContentTypeHeader(
				netdoc->fContentParserStore.uContentParser.fClass->fMIMEInfoClass,
				reader.fValue.s, reader.fValue.len, &mimetype, slim_nil)) {
				css = (mimetype == SLIM_MIME_TEXT_CSS);
			}
			break;
		case SLIM_TKID_HTAT_title:
			SLIM_ASSERT(title == slim_nil);
			title = FixedString_NewSS(reader.fValue.s, reader.fValue.len);
			if (title == slim_nil)
				err = SLIM_E_NOMEM;
			break;
		case SLIM_TKID_HTAT_charset:
			charset_info = CharSetInfo_Find(reader.fValue.s, reader.fValue.len);
			if (charset_info != slim_nil) {
				attr_charset = TCharSetInfo_InfoToID(charset_info);
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-16"), 6)) {
				attr_charset = SLIM_CHARSET_UTF_16BE;
#if 0 /* TODO: UTF-32*/
			} else if (slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32"), 6) ||
					   slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32BE"), 8) ||
					   slim_ss_istreq_ss(reader.fValue.s, reader.fValue.len, SLIM_T("UTF-32LE"), 8)) {
				attr_charset = SLIM_CHARSET_UNKNOWN;
#endif
			} else {
				attr_charset = SLIM_CHARSET_UNKNOWN;
			}
			break;
		default:
			break;
		}
		if (err == SLIM_E_NOMEM)
			break;
	}
	TOutlineAttributesReader_End(&reader);
	/* ignore href attribute of LINK tag, when SLIM_E_INVAL */
	if (err == SLIM_E_NOMEM)
		return slim_false;
	*out_stylesheet = stylesheet;
	*out_css = css;
	*out_url = url;
	*out_media_types = media_types;
	*out_title = title;
	*out_charset = attr_charset;
	*out_flag = SLIM_PAGESTYLE_SRC_LINKED;
	if (alternate)
		*out_flag |= SLIM_PAGESTYLE_FLAG_ALTERNATE;
	return slim_true;
}

static slim_int
THTMLPageMaker_UpdateStyleAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox_StyleElement *in_box)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_pix page_style_pix, before_this, body_pix;
	TFixedString title;
	slim_bool css, inbody;
	slim_int media_types, flag, err = SLIM_E_OK;

	if (!TPageDepot_ReadHTMLStyleAttribute(depot, in_outline_pix, &css, &media_types, &title, &flag))
		return SLIM_E_NOMEM;

	if (!css) {
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_DeletePageStyle(depot, in_box->fPageStyle);
			in_box->fPageStyle = slim_pix_nil;
		}
		if (title)
			TFixedString_Delete(title);
		return SLIM_E_OK;
	}

	body_pix = TPageOutline_FindHTMLBodyElement(outline);
	inbody = (in_outline_pix != body_pix) && TPageOutline_IsAncestorOf(outline, body_pix, in_outline_pix);
	if (inbody)
		flag |= SLIM_PAGESTYLE_FLAG_INBODY;

	if (in_box->fPageStyle != slim_pix_nil) {
		if (TPageDepot_ComparePageStyleParam(depot, in_box->fPageStyle,
			(slim_opaque)in_outline_pix, TNetDoc_BaseURL(TBrowserPane_NetDoc(depot->fPane)), media_types, title, flag)) {
			/* do nothing */
			if (title)
				TFixedString_Delete(title);
			return SLIM_E_OK;
		}
	}
	err = TPageDepot_RequestEmbeddedStyle(depot, in_outline_pix, media_types, title, flag, &page_style_pix);
	
	if (title)
		TFixedString_Delete(title);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	TPageDepot_UnchainPageStyle(depot, page_style_pix);

	if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_ChainChildBefore(depot, depot->fPageStyleTree, in_box->fPageStyle, page_style_pix);
			TPageDepot_UnbindPageStyle(depot, in_box->fPageStyle);
		} else {
			before_this = TPageDepot_FindNextPageStyle(depot, in_outline_pix, SLIM_DOWN);
			TPageDepot_ChainChildBefore(depot, depot->fPageStyleTree, before_this, page_style_pix);
		}
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_DeletePageStyle(depot, in_box->fPageStyle);
		}
		in_box->fPageStyle = page_style_pix;
		TPageDepot_MarkPageStyleMutated(depot, page_style_pix);
		depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
	} else {
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_DeletePageStyle(depot, in_box->fPageStyle);
		}
		in_box->fPageStyle = page_style_pix;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_UpdateLinkAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox_LinkElement *in_box)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_pix body_pix, page_style_pix, before_this;
	TURLString url;
	TFixedString title;
	slim_bool css, stylesheet, inbody;
	slim_int media_types, flag, err, charset;

	if (!THTMLPageMaker_ReadHTMLLinkAttribute(self, in_outline_pix,
		&stylesheet, &css, &url, &media_types, &title, &charset, &flag))
		return SLIM_E_NOMEM;

	if (url == slim_nil || !stylesheet || !css) {
		if (url)
			TURLString_Delete(url);
		if (title)
			TFixedString_Delete(title);
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_UnbindPageStyle(depot, in_box->fPageStyle);
			TPageDepot_DeletePageStyle(depot, in_box->fPageStyle);
			in_box->fPageStyle = slim_pix_nil;
			if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
				depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
			}
		}
		return SLIM_E_OK;
	}

	body_pix = TPageOutline_FindHTMLBodyElement(outline);
	inbody = (in_outline_pix != body_pix) && TPageOutline_IsAncestorOf(outline, body_pix, in_outline_pix);
	if (inbody)
		flag |= SLIM_PAGESTYLE_FLAG_INBODY;
	if (in_box->fPageStyle != slim_pix_nil) {
		if (TPageDepot_ComparePageStyleParam(depot, in_box->fPageStyle,
			(slim_opaque)in_outline_pix, url, media_types, title, flag)) {
			/* do nothing */
			TURLString_Delete(url);
			if (title)
				TFixedString_Delete(title);
			return SLIM_E_OK;
		}
	}
	if (charset == SLIM_CHARSET_UNCERTAIN) {
		charset = TPageOutline_OriginalCharSet(outline);
	}
	err = TPageDepot_RequestLinkedStyle(depot, in_outline_pix, url, media_types, title, flag, charset, &page_style_pix);
	TURLString_Delete(url);
	if (title)
		TFixedString_Delete(title);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	TPageDepot_UnchainPageStyle(depot, page_style_pix);

	if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_ChainChildBefore(depot, depot->fPageStyleTree, in_box->fPageStyle, page_style_pix);
			TPageDepot_UnbindPageStyle(depot, in_box->fPageStyle);
		} else {
			before_this = TPageDepot_FindNextPageStyle(depot, in_outline_pix, SLIM_DOWN);
			TPageDepot_ChainChildBefore(depot, depot->fPageStyleTree, before_this, page_style_pix);
		}
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_DeletePageStyle(depot, in_box->fPageStyle);
		}
		in_box->fPageStyle = page_style_pix;
		TPageDepot_MarkPageStyleMutated(depot, page_style_pix);
		depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
	} else {
		if (in_box->fPageStyle != slim_pix_nil) {
			TPageDepot_DeletePageStyle(depot, in_box->fPageStyle);
		}
		in_box->fPageStyle = page_style_pix;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetHrefAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box,
	TOutlineNameID *in_nameid, slim_char *in_value, slim_int in_value_len)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageOutline *outline;
	TPageEditor *editor;
	TNetDoc *netdoc;
	TOutlineItem *outline_item;
	THTMLElementInfo *element_info;
	TPageEventTarget *target;
	TPageEventListener *listener;
	slim_pix element_pix, target_pix, listener_pix, observestate_listener_pix;
	TEditorItem_Element *element;
	TURLString base_url, new_url, new_url2;
	slim_int err, flag;
	slim_bool need_sync, update;
	TRect r;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	element_pix = in_box->uElement.fBase.fEditorElement;

	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_a:
	case SLIM_TKID_HTEL_area:
		break;
	case SLIM_TKID_HTEL_link:
		return THTMLPageMaker_UpdateLinkAttribute(self, in_outline_pix, &in_box->uLinkElement);
	default:
		return SLIM_E_OK;
	}

	outline = THTMLPageMaker_PageOutline(self);
	editor = THTMLPageMaker_PageEditor(self);
	if (element_pix == slim_pix_nil || !TPageEditor_ElementIsDescendantOfRoot(editor, element_pix))
		return SLIM_E_OK;

	element = TPageEditor_LocateItem(editor, element_pix);
	target_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(editor, element_pix);
	if (target_pix == slim_pix_nil)
		return SLIM_E_OK;
	pane = TPageMaker_Pane(self);
	depot = TBrowserPane_PageDepot(pane);
	listener_pix = TPageDepot_FindEventListenerByType(depot, target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR);
	if (listener_pix == slim_pix_nil)
		return SLIM_E_OK;
	netdoc = TBrowserPane_NetDoc(pane);
	base_url = TNetDoc_BaseURL(netdoc);
	err = slim_www_make_html_url_nocdata(base_url, in_value, in_value_len,
		TPageOutline_ContentStringCharSet(outline),	TPageOutline_OriginalCharSet(outline),
		&pane->fClass->fBrowser->fURLSchemeInfoClass, &new_url, slim_nil);
	if (err != SLIM_E_OK)
		return err;

	target = TPageDepot_LockItem(depot, target_pix);
	listener = TPageDepot_LockItem(depot, listener_pix);
	outline_item = TPageOutline_LockItem(outline, in_outline_pix);
	flag = target->fEventTargetFlag;
	if (TPageMaker_IsValidURI((TPageMaker *)self, in_outline_pix, outline_item, new_url)){
		err = TURLString_MakeURLWithoutFragment(new_url,
			TBrowser_URLSchemeInfoClass(TPageMaker_Browser(self)), &new_url2);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(outline, in_outline_pix);
			TPageDepot_UnlockItem(depot, listener_pix);
			TPageDepot_UnlockItem(depot, target_pix);
			TURLString_Delete(new_url);
			return err;
		}

		element = TPageEditor_LocateItem(editor, element_pix);
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		target->fEventTargetFlag &= ~SLIM_EVT_MASK_ANCHOR;
		element->fElementFlag &= ~SLIM_EDITOR_ELEM_MASK_ANCHOR;
		if (TBrowserVisit_Find(&pane->fBrowserWindow->fClass->fBrowserVisit, new_url2)) {
			target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_VISITED;
			element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_VISITED;
		} else {
			target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
			element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
		}
		TPageEditor_UnlocateItem(editor, element_pix);
		TURLString_Delete(new_url2);
		listener->uSrcAnchor.fAcceptEventType = SLIM_PAGEEVENT_TYPEID_ACTIVATE;
		listener->uSrcAnchor.fListenerFlag = SLIM_PAGELISTENER_FLAG_TABSTOP;
		if (listener->uSrcAnchor.fURL)
			TURLString_Delete(listener->uSrcAnchor.fURL);
		listener->uSrcAnchor.fURL = new_url;
		need_sync = !(flag & SLIM_PAGEEVENT_TARGET_TABSTOP);
	} else {
		TURLString_Delete(new_url);
		if (listener->uSrcAnchor.fURL) {
			TURLString_Delete(listener->uSrcAnchor.fURL);
			listener->uSrcAnchor.fURL = slim_nil;
		}
		listener->uSrcAnchor.fAcceptEventType = SLIM_PAGEEVENT_TYPEID_NONE;
		listener->uSrcAnchor.fListenerFlag = SLIM_FLAG_NONE;
		target->fEventTargetFlag &= ~(SLIM_PAGEEVENT_TARGET_TABSTOP|SLIM_EVT_MASK_ANCHOR);
		element = TPageEditor_LocateItem(editor, element_pix);
		element->fElementFlag &= ~SLIM_EDITOR_ELEM_MASK_ANCHOR;
		TPageEditor_UnlocateItem(editor, element_pix);
		if (depot->fPane->fFocusedEventTarget == target_pix) {
			depot->fPane->fFocusedEventTarget = slim_pix_nil;
		}
		if (depot->fPane->fLastFocusedEventTarget == target_pix) {
			depot->fPane->fLastFocusedEventTarget = slim_pix_nil;
		}
		if (depot->fPane->fBackupFocusedTarget == target_pix) {
			depot->fPane->fBackupFocusedTarget = slim_pix_nil;
		}
		need_sync = (flag & SLIM_PAGEEVENT_TARGET_TABSTOP);
	}
	update = (flag != target->fEventTargetFlag);
	TPageOutline_UnlockItem(outline, in_outline_pix);
	TPageDepot_UnlockItem(depot, listener_pix);

	observestate_listener_pix = TPageDepot_FindEventListenerByType(depot, target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE);
	if (observestate_listener_pix != slim_pix_nil) {
		listener = TPageDepot_LockItem(depot, observestate_listener_pix);
		TPageDepot_HandleObserveState(depot, target, (TPageEventListener_ObserveState *)listener,
			PageDepot_GetPseudo(target->fEventTargetFlag), SLIM_PAGEEVENT_TYPEID_NONE);
		if (need_sync) {
			TPageDepot_SyncEventTargetRectX(depot, target_pix, target);
			depot->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
		}
		if (update && TPageDepot_FocusTargetInvalRect(depot, target_pix, (TPageFocusTarget *)target, &r)) {
			TRect_Offset(&r, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
			TBrowserPane_AWSInvalRect(pane, &r);
			TBrowserPane_AWSUpdatePane(pane);
		}
		TPageDepot_UnlockItem(depot, observestate_listener_pix);
	}
	TPageDepot_UnlockItem(depot, target_pix);
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_UpdateNamedItem(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, THTMLAttrInfo *in_attr_info,
	slim_char *in_value, slim_int in_value_len)
{
	TPageOutline *outline;
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_char *s;
	slim_int off, len;
	slim_pix named_map_pix, element_pix;

	element_pix = in_box->uElement.fBase.fEditorElement;
	if (element_pix == slim_pix_nil)
		return SLIM_E_OK;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch (element_info->fBase.fID) {
	case SLIM_TKID_HTEL_map:
		if ((!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_name, &off, &len) || (off < 0)) &&
			(!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_id,   &off, &len) || (off < 0))) {
			return SLIM_E_OK;
		}
		if (in_value_len > 0) {
			outline = THTMLPageMaker_PageOutline(self);
			depot = THTMLPageMaker_PageDepot(self);
			s = TPageOutline_LockContentString(outline, off);
			named_map_pix = TPageDepot_NewOrOverrideNamedMap(depot, s, len, element_pix);
			TPageOutline_UnlockContentString(outline);
			if (named_map_pix == slim_pix_nil)
				return SLIM_E_NOMEM;
		} else {
			TPageDepot_DeleteNamedMapByElement(depot, element_pix);
		}
		break;
	default:
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetNameAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	THTMLElementInfo *element_info;
	slim_bool ok;
	slim_pix depot_pix;
	TPageDepot *depot;

	depot = THTMLPageMaker_PageDepot(self);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_select:
	case SLIM_TKID_HTEL_textarea:
	case SLIM_TKID_HTEL_button:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetInputName(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	case SLIM_TKID_HTEL_output:
		depot_pix = in_box->uOutputElement.fPageOutput;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetOutputName(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	case SLIM_TKID_HTEL_form:
		depot_pix = in_box->uFormElement.fPageForm;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetFormName(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	}
	return SLIM_E_OK;
}

static slim_int
TPageDepot_PageInputType(TPageDepot *self, slim_pix in_pix)
{
	TPageInput_Common *page_input;
	slim_int type;
	
	page_input = TPageDepot_LocateItem(self, in_pix);
	type = page_input->fControlType;
	TPageDepot_UnlocateItem(self, in_pix);
	return type;
}

static slim_int
THTMLPageMaker_SetPatternAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	THTMLElementInfo *element_info;
	slim_bool ok;
	slim_pix depot_pix;
	TPageDepot *depot;
	
	depot = THTMLPageMaker_PageDepot(self);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetInputPattern(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetMinAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	THTMLElementInfo *element_info;
	slim_bool ok;
	slim_pix depot_pix;
	TPageDepot *depot;
	
	depot = THTMLPageMaker_PageDepot(self);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetInputMin(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetMaxAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	THTMLElementInfo *element_info;
	slim_bool ok;
	slim_pix depot_pix;
	TPageDepot *depot;
	slim_double max;
	
	depot = THTMLPageMaker_PageDepot(self);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetInputMax(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	case SLIM_TKID_HTEL_progress:
		HTMLPageMaker_GetPROGRESSValueMaxValue(in_value, in_value_len, 1.0, &max);
		TPageDepot_SetProgMax(depot, in_box->uProgElement.fPageProg, max);
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_UpdateBorderAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, THTMLElementInfo *in_element_info)
{
	TPageEditor *editor;
	TOutlineAttributesReader reader;
	TPageTableAttr info;
	slim_pix element_pix, box_pix;
	slim_int bindtype, err;
	TEditorItem_Table *table;
	slim_bool format;
	TEditorFormatState format_state;

	switch(in_element_info->fBase.fID) {
	case SLIM_TKID_HTEL_table:
		editor = THTMLPageMaker_PageEditor(self);
		element_pix = in_box->uElement.fBase.fEditorElement;
		if (element_pix == slim_pix_nil)
			break;
		bindtype = TPageEditor_ElementBindType(editor, element_pix);
		if (bindtype != SLIM_EDITOR_BIND_TABLE &&
			bindtype != SLIM_EDITOR_BIND_INLINETABLE &&
			bindtype != SLIM_EDITOR_BIND_FLOATTABLE &&
			bindtype != SLIM_EDITOR_BIND_ABSOLUTETABLE)
			break;
		THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
		THTMLPageMaker_InitTableAttr(self, &reader, &info);
		THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
		box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
		box_pix = TPageEditor_LastChild(editor, box_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(editor, box_pix) == SLIM_EDITOR_TYPEID_TABLE);
		table = TPageEditor_LocateItem(editor, box_pix);
		format = (table->fStyle.fFrame != info.fFrame) || (table->fStyle.fRules != info.fRules);
		table->fStyle.fFrame = info.fFrame;
		table->fStyle.fRules = info.fRules;
		TPageEditor_UnlocateItem(editor, box_pix);
		if (format) {
			format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
			TPageEditor_FormatElement(editor, element_pix, &format_state);
		}
		break;
	}
	err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
	return err;
}

static slim_int
THTMLPageMaker_SetUsemapAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageEditor *editor;
	TPageDepot *depot;
	THTMLElementInfo *element_info;
	slim_pix element_pix, depot_pix;
	slim_bool ok, check_image;
	slim_int err;

	editor = THTMLPageMaker_PageEditor(self);
	element_pix = in_box->uElement.fBase.fEditorElement;
	if (element_pix == slim_pix_nil || (TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_NONE))
		return SLIM_E_OK;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_img:
		check_image = slim_true;
		break;
	case SLIM_TKID_HTEL_object:
		check_image = (in_box->uObjectElement.fObjectType == SLIM_TKID_HTEL_img);
		break;
	case SLIM_TKID_HTEL_input:
		depot = THTMLPageMaker_PageDepot(self);
		depot_pix = in_box->uInputElement.fPageInput;
		check_image = (depot_pix && TPageDepot_PageInputType(depot, depot_pix) == SLIM_PAGEINPUT_IMAGE);
		break;
	default:
		check_image = slim_false;
	}
	if (check_image) {
		ok = THTMLPageMaker_AppendUseMapListener(self, in_outline_pix, in_box);
		if (!ok)
			return SLIM_E_NOMEM;
		err = SLIM_E_OK;
		/* Ugh!: redraw */
	} else {
		err = SLIM_E_OK;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateSizeAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	THTMLElementInfo *element_info;
	TPageDepot *depot;
	TPageOutline *outline;
	slim_pix depot_pix;
	slim_char *s, *t;
	slim_int size, n, off, slen, tlen, err;
	TEditorFormatState format_state;

	err = SLIM_E_OK;
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_select:
		depot = THTMLPageMaker_PageDepot(self);
		outline = THTMLPageMaker_PageOutline(self);
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		size = 0;
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_size, &off, &slen)) {
			s = TPageOutline_LocateContentString(outline, off);
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				size = n;
			TPageOutline_UnlocateContentString(outline);
		}
		switch(TPageDepot_PageInputType(depot, depot_pix)) {
		case SLIM_PAGEINPUT_TEXT:
		case SLIM_PAGEINPUT_PASSWORD:
		case SLIM_PAGEINPUT_FILE:
		case SLIM_PAGEINPUT_NUMBER:
		case SLIM_PAGEINPUT_DATETIME:
		case SLIM_PAGEINPUT_DATE:
		case SLIM_PAGEINPUT_MONTH:
		case SLIM_PAGEINPUT_WEEK:
		case SLIM_PAGEINPUT_TIME:
		case SLIM_PAGEINPUT_DATETIME_LOCAL:
			if (size == 0)
				size = 20;
			break;
		}
		if (TPageDepot_SetInputSize(depot, depot_pix, size)) {
			if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
				format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
				TPageEditor_FormatElement(THTMLPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement, &format_state);
			}
		}
		break;
	case SLIM_TKID_HTEL_font:
	case SLIM_TKID_HTEL_hr:
		err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
		break;
	case SLIM_TKID_HTEL_basefont:
		/* not yet implemented */
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateColsRowsAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_int in_attr_id)
{
	THTMLElementInfo *element_info;
	TPageDepot *depot;
	TPageOutline *outline;
	slim_pix depot_pix;
	slim_char *s, *t;
	slim_int value, n, off, slen, tlen;
	slim_bool need_resize;
	TEditorFormatState format_state;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_textarea:
		depot = THTMLPageMaker_PageDepot(self);
		outline = THTMLPageMaker_PageOutline(self);
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		value = 0;
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, in_attr_id, &off, &slen)) {
			s = TPageOutline_LocateContentString(outline, off);
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				value = n;
			TPageOutline_UnlocateContentString(outline);
		}
		if (in_attr_id == SLIM_TKID_HTAT_cols) {
			if (value == 0)
				value = THTMLPageMaker_BrowserPref(self)->fTextareaCols;
			need_resize = TPageDepot_SetInputColsRows(depot, depot_pix, slim_true, value);
		} else {
			if (value == 0)
				value = THTMLPageMaker_BrowserPref(self)->fTextareaRows;
			need_resize = TPageDepot_SetInputColsRows(depot, depot_pix, slim_false, value);
		}
		if (need_resize) {
			if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
				format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
				TPageEditor_FormatElement(THTMLPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement, &format_state);
			}
		}
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_UpdateValueAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int flag, err, input_type;
	slim_double value;

	err = SLIM_E_OK;
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_button:
	case SLIM_TKID_HTEL_option:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		/* Ugh!: see TPageDepot_NewPageInput */
		input_type = TPageDepot_PageInputType(depot, depot_pix);
		if ((input_type == SLIM_PAGEINPUT_TEXT) || (input_type == SLIM_PAGEINPUT_PASSWORD) || (input_type == SLIM_PAGEINPUT_FILE) ||
			(input_type == SLIM_PAGEINPUT_NUMBER) || (input_type == SLIM_PAGEINPUT_DATETIME) || (input_type == SLIM_PAGEINPUT_DATE) ||
			(input_type == SLIM_PAGEINPUT_MONTH) || (input_type == SLIM_PAGEINPUT_WEEK) || (input_type == SLIM_PAGEINPUT_TIME) ||
			(input_type == SLIM_PAGEINPUT_DATETIME_LOCAL))
			flag = SLIM_INPUT_FLAG_DEFAULT;
		else
	/*
	Fix issue Part 2:  when changing a form button value using setAttribute("value","text") the text displayed by the button is NOT changed but only the value read from the button is changed.
	*/
#ifdef STB_PATCHES_120
			flag = SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE;
#else
			flag = SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_DEFAULT;
#endif /* STB_PATCHES_120*/
		err = TPageDepot_SetInputNativeValue(depot, depot_pix, in_value, in_value_len, flag);
#ifdef STB_PATCHES_120
	/*
	Fix issue part 3: when changing a form button value using setAttribute("value","text") the text displayed by the button is changed the value read from the button is changed but the button is NOT resizing.
	Automatic resizing of a form input button when changing the value with setattribute, this code reformats the PageEditor size of the element
	*/
		
		if(err == SLIM_E_OK && input_type == SLIM_PAGEINPUT_BUTTON) {
			slim_bool need_resize;
			THTMLBox *box;
			/*slim_pix outline_pix;*/
			TEditorFormatState format_state;
			slim_pix depot_pix;
			
			box = in_box;
			
			depot_pix = box->uInputElement.fPageInput;
			need_resize = TPageDepot_CheckInputNaturalSize(depot, depot_pix);
			
			if (need_resize) {
				if (box->uElement.fBase.fEditorElement != slim_pix_nil) {
					format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
					TPageEditor_FormatElement(TBrowserPane_PageEditor(depot->fPane), box->uElement.fBase.fEditorElement, &format_state);
				}
			}
		}
#endif /* STB_PATCHES_120*/
		break;
	case SLIM_TKID_HTEL_textarea:
		/* do nothing */
		break;
	case SLIM_TKID_HTEL_progress:
		HTMLPageMaker_GetPROGRESSValueMaxValue(in_value, in_value_len, 1.0, &value);
		TPageDepot_SetProgValue(depot, in_box->uProgElement.fPageProg, value);
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateCheckedAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int err = SLIM_E_OK;
	slim_bool checked;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		checked = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_checked, slim_nil, slim_nil);
		TPageDepot_SetInputChecked(depot, depot_pix, checked, SLIM_INPUT_FLAG_DEFAULT);
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateSelectedAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int err = SLIM_E_OK;
	slim_bool selected;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_option:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		selected = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_selected, slim_nil, slim_nil);
		TPageDepot_SetOptionSelected(depot, depot_pix, selected, SLIM_INPUT_FLAG_DEFAULT);
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateDisabledAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int err = SLIM_E_OK;
	slim_bool disabled;
	TPageInputValue value;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_button:
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_select:
	case SLIM_TKID_HTEL_textarea:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		disabled = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_disabled, slim_nil, slim_nil);
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = disabled;
		TPageDepot_SetInputStyle(depot, depot_pix, &value);
		TPageInputValue_Tidy(&value, slim_false);
		if (element_info->fBase.fID == SLIM_TKID_HTEL_button)
			err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
		break;
	case SLIM_TKID_HTEL_option:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		disabled = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_disabled, slim_nil, slim_nil);
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_OPTION_DISABLED;
		value.u.fOptionDisabled.fDisabled = disabled;
		value.u.fOptionDisabled.fIndex = TPageDepot_OptionIndex(depot, depot_pix);
		TPageDepot_SetInputStyle(depot, depot_pix, &value);
		TPageInputValue_Tidy(&value, slim_false);
		break;
	case SLIM_TKID_HTEL_optgroup:
	case SLIM_TKID_HTEL_style:
	case SLIM_TKID_HTEL_link:
		/* not yet implemented */
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateReadonlyAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int err = SLIM_E_OK;
	slim_bool readonly;
	TPageInputValue value;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_textarea:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		readonly = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_readonly, slim_nil, slim_nil);
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_READONLY;
		value.u.fReadonly = readonly;
		TPageDepot_SetInputStyle(depot, depot_pix, &value);
		TPageInputValue_Tidy(&value, slim_false);
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateRequiredAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int err = SLIM_E_OK;
	slim_bool required;
	TPageInputValue value;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_textarea:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		required = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_required, slim_nil, slim_nil);
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_REQUIRED;
		value.u.fRequired = required;
		TPageDepot_SetInputStyle(depot, depot_pix, &value);
		TPageInputValue_Tidy(&value, slim_false);
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_UpdateMaxlengthAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	TPageOutline *outline;
	THTMLElementInfo *element_info;
	slim_pix depot_pix;
	slim_int err, n, maxlength, off, slen, tlen;
	slim_char *s, *t;
	TPageInputValue value;

	err = SLIM_E_OK;
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_textarea:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		maxlength = -1;
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_maxlength, &off, &slen)) {
			outline = THTMLPageMaker_PageOutline(self);
			s = TPageOutline_LocateContentString(outline, off);
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				maxlength = n;
			TPageOutline_UnlocateContentString(outline);
		}
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_STYLE_MAXLENGTH;
		value.u.fMaxLength = maxlength;
		TPageDepot_SetInputStyle(depot, depot_pix, &value);
		TPageInputValue_Tidy(&value, slim_false);
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_SetPlaceholderAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	THTMLElementInfo *element_info;
	slim_bool ok;
	slim_pix depot_pix;
	TPageDepot *depot;
	
	depot = THTMLPageMaker_PageDepot(self);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_textarea:
		depot_pix = in_box->uInputElement.fPageInput;
		if (depot_pix == slim_pix_nil)
			break;
		ok = TPageDepot_SetInputPlaceholder(depot, depot_pix, in_value, in_value_len);
		if (!ok)
			return SLIM_E_NOMEM;
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetEnctypeAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box,
								   slim_char *in_value, slim_int in_value_len)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix form_pix;
	slim_int encoding;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_form:
		form_pix = in_box->uFormElement.fPageForm;
		if (form_pix) {
			encoding = SLIM_CONTENT_POST_URLENCODED;
			if (slim_ss_istreq_ss(in_value, in_value_len, SLIM_T("text/plain"), 10))
				encoding = SLIM_CONTENT_POST_PLAINTEXT;
			else if (slim_ss_istreq_ss(in_value, in_value_len, SLIM_T("multipart/form-data"), 19))
				encoding = SLIM_CONTENT_POST_MULTIPART;
			TPageDepot_SetFormPostEncoding(depot, form_pix, encoding);
		}
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetTargetAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageEditor *editor = THTMLPageMaker_PageEditor(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix element_pix, target_pix, listener_pix, form_pix;
	TEditorItem_Element *element;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_a:
	case SLIM_TKID_HTEL_area:
		element_pix = in_box->uElement.fBase.fEditorElement;
		if (element_pix == slim_pix_nil)
			break;
		element = TPageEditor_LocateItem(editor, element_pix);
		target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);
		if (target_pix == slim_pix_nil)
			break;
		listener_pix = TPageDepot_FindEventListenerByType(depot, target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR);
		if (listener_pix == slim_pix_nil)
			break;
		if (!TPageDepot_SetSrcAnchorListenerTarget(depot, listener_pix, in_value, in_value_len))
			return SLIM_E_NOMEM;
		break;
	case SLIM_TKID_HTEL_form:
		form_pix = in_box->uFormElement.fPageForm;
		if (form_pix) {
			if (!TPageDepot_SetFormTarget(depot, form_pix, in_value, in_value_len))
				return SLIM_E_NOMEM;
		}
		break;
	case SLIM_TKID_HTEL_base:
	case SLIM_TKID_HTEL_link:
		/* not yet implemented */
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetActionAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix form_pix;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_form:
		form_pix = in_box->uFormElement.fPageForm;
		if (form_pix) {
			if (!TPageDepot_SetFormAction(depot, form_pix, in_value, in_value_len))
				return SLIM_E_NOMEM;
		}
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetMethodAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info;
	slim_pix form_pix;
	slim_int method;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_form:
		form_pix = in_box->uFormElement.fPageForm;
		if (form_pix) {
			method = slim_ss_istreq_ss(in_value, in_value_len, SLIM_T("post"), 4) ? SLIM_CONTENT_METHOD_POST : SLIM_CONTENT_METHOD_GET;
			TPageDepot_SetFormMethod(depot, form_pix, method);
		}
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_SetAcceptCharsetAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	TPageOutline *outline;
	TCharSetInfo *charset_info;
	THTMLElementInfo *element_info;
	slim_pix form_pix;
	slim_int accept_charset;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_form:
		form_pix = in_box->uFormElement.fPageForm;
		if (form_pix) {
			outline = THTMLPageMaker_PageOutline(self);
			accept_charset = TPageOutline_OriginalCharSet(outline);
			charset_info = slim_www_read_accept_charset(in_value, in_value_len, TPageOutline_ContentStringCharSet(outline));
			if (charset_info)
				accept_charset = charset_info->fBase.fID;
			TPageDepot_SetFormAcceptCharset(depot, form_pix, accept_charset);
		}
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_UpdateIFrameSrcAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TBrowserPane *target_pane, *pane = TPageMaker_Pane(self);
	TNetDoc *netdoc = TPageMaker_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TBrowser *browser = netdoc->fClass->fBrowser;
	TPageDepot *depot = TBrowserPane_PageDepot(pane);
	slim_pix page_frame_pix;
	TPageFrame *page_frame;
	slim_int off, len, chset, to_chset, err;
	slim_char *str;
	TURLString source_url;
	TContentRequest req;

	page_frame_pix = in_box->uFrameElement.fPageFrame;
	if (page_frame_pix == slim_pix_nil) {
		return SLIM_E_OK;
	}
	chset = TPageOutline_ContentStringCharSet(outline);
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &off, &len) && len > 0) {
		to_chset = TPageOutline_OriginalCharSet(outline);
		str = TPageOutline_LockContentString(outline, off);
		err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(netdoc), str, len, chset, to_chset,
			&browser->fURLSchemeInfoClass, &source_url, &chset);
		TPageOutline_UnlockContentString(outline);
		if (err != SLIM_E_OK)
			return err;
		if (!THTMLPageMaker_CheckFrameSrcURL(self, source_url)) {
			TURLString_Delete(source_url);
			source_url = slim_nil;
		}
	} else {
		source_url = slim_nil;
	}
	page_frame = TPageDepot_LocateItem(depot, page_frame_pix);
	if (page_frame->fSourceURL != slim_nil) {
		TURLString_Delete(page_frame->fSourceURL);
	}
	page_frame->fSourceURL = source_url;
	target_pane = page_frame->fBrowserPane;
	TPageDepot_UnlocateItem(depot, page_frame_pix);
	if (target_pane == slim_nil) {
		return SLIM_E_OK;
	}
	if (source_url != slim_nil) {
		source_url = URLString_NewUS(source_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (source_url == slim_nil) {
			return SLIM_E_NOMEM;
		}
#endif
	}
	if (target_pane->fSourceURL != slim_nil) {
		TURLString_Delete(target_pane->fSourceURL);
	}
	target_pane->fSourceURL = source_url;
	if (source_url != slim_nil) {
		/* Ugh!: BY_SCRIPT */
		err = TContentRequest_I18NInitializeUS(&req, &browser->fContentClass, SLIM_CONTENT_CACHE_USEDEFAULT|SLIM_CONTENT_BY_SCRIPT,
			SLIM_CONTENT_METHOD_GET, TNetDoc_BaseURL(netdoc), source_url, chset, netdoc->fContent);
		if (err == SLIM_E_OK) {
			TBrowserPane_SetLocation(target_pane, pane, &req);
			TContentRequest_Finalize(&req);
		}
	} else {
		if (TBrowserPane_OpenBlankPage(target_pane, slim_nil, SLIM_CONTENT_BY_SCRIPT)) {
			err = SLIM_E_OK;
		} else {
			err = SLIM_E_NOMEM;
		}
	}
	return err;
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_int
THTMLPageMaker_GetMediaInterface(THTMLPageMaker *self, THTMLBox *in_box, MIFuncs **out_mi, slim_opaque *out_userdata)
{
	slim_pix plugin_pix;
	TNSPlugin *plugin;
	TPageDepot *depot;
	TPageEmbed *page_embed;

	if (in_box->uMediaElement.fBase.fPageEmbed == slim_pix_nil) {
		/* editor item is not ready */
		SLIM_ASSERT(in_box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_EMPTY);
		return SLIM_E_WOULDBLOCK;
	}

	if (in_box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_EMPTY) {
		return SLIM_E_GENERIC;
	}

	depot = TPageEditor_PageDepot(THTMLPageMaker_PageEditor(self));
	page_embed = TPageDepot_LocateItem(depot, in_box->uMediaElement.fBase.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(depot, in_box->uMediaElement.fBase.fPageEmbed);
	if (plugin_pix == slim_pix_nil) {
		/* TNSPlugin_NewInstance() is not called yet */
		return SLIM_E_WOULDBLOCK;
	}

	plugin = TPageEditor_NSPlugin(THTMLPageMaker_PageEditor(self));
	return TNSPlugin_GetMIFuncs(plugin, plugin_pix, out_mi, out_userdata);
}


#endif /* SLIM_CONFIG_USE_MEDIA */

static slim_int
THTMLPageMaker_SetSrcAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	THTMLElementInfo *element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	slim_int err, off, len, type;
	slim_char *s;

	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_iframe:
		err = THTMLPageMaker_UpdateIFrameSrcAttribute(self, in_outline_pix, in_box);
		break;
	case SLIM_TKID_HTEL_img:
		if (in_value == slim_nil)
			in_value_len = -1; /* no src attribute */
		TPageDepot_SwapImage(depot, in_outline_pix, in_value, in_value_len, slim_false /* img */, &in_box->uImageElement.fPageImage);
		err = SLIM_E_OK;
		break;
	case SLIM_TKID_HTEL_input:
		if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len))
			return SLIM_E_OK;
		s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), off);
		type = slim_www_read_html_input_type(s, len);
		TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
		if (type == SLIM_PAGEINPUT_IMAGE) {
			if (in_value == slim_nil)
				in_value_len = -1; /* no src attribute */
			TPageDepot_SwapImage(depot, in_outline_pix, in_value, in_value_len, slim_true /* input */, &in_box->uInputElement.fPageImage);
		}
		err = SLIM_E_OK;
		break;
	case SLIM_TKID_HTEL_script:
		if (in_box->uScriptElement.fPageScript != slim_pix_nil) {
			TPageDepot_DeletePageScript(depot, in_box->uScriptElement.fPageScript, SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED);
			in_box->uScriptElement.fPageScript = slim_pix_nil;
		}
		if (!(in_box->uScriptElement.fScriptFlag & SLIM_HTMLBOX_SCRIPT_FLAG_EXECUTED))
			return SLIM_E_OK;
		err = THTMLPageMaker_PreparePageScript(self, in_outline_pix, in_box);
		if (err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		if (!TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
			return SLIM_E_OK;
		}
		err = TPageDepot_NewPageThread_Element(depot, SLIM_FLAG_NONE, in_box->uScriptElement.fPageScript, slim_pix_nil, slim_nil);
		if (err != SLIM_E_NOMEM)
			err = SLIM_E_OK;
		break;
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
		err =SLIM_E_OK;
		break;
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
		err = SLIM_E_OK;
		break;
	}
	return err;
}

static slim_int
THTMLPageMaker_SetAltAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLElementInfo *element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	
	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_applet:
	case SLIM_TKID_HTEL_area:
		/* not yet implemented */
		break;
	case SLIM_TKID_HTEL_img:
		if (in_box->uImageElement.fPageImage) {
			if (!TPageDepot_SetImageAltTextSS(depot, in_box->uImageElement.fPageImage, in_value, in_value_len))
				return SLIM_E_NOMEM;
		}
		break;
	case SLIM_TKID_HTEL_input:
		if (in_box->uInputElement.fPageImage) {
			if (!TPageDepot_SetImageAltTextSS(depot, in_box->uInputElement.fPageImage, in_value, in_value_len))
				return SLIM_E_NOMEM;
		}
		break;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_LookUpByStyleAttrUpdate(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_int err;
	slim_pix style_pix;
	slim_bool ok;

	style_pix = in_box->uElement.fStyle;
	if (style_pix == depot->fCSSParser.fDict.fDummyEntry) {
		style_pix = slim_pix_nil;
	}
	ok = TCSSParser_LookUpByStyleAttrUpdate(&depot->fCSSParser, &depot->fInlineStyleResolver, &style_pix);
	if (!TPageDepot_IsInvalidCSSStyle(depot, in_box->uElement.fStyle)) {
		TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, in_box->uElement.fStyle);
	}
	if (!ok) {
		in_box->uElement.fStyle = slim_pix_nil;
		err = SLIM_E_NOMEM;
	} else if (style_pix) {
		in_box->uElement.fStyle = style_pix;
		err = SLIM_E_OK;
	} else {
		in_box->uElement.fStyle = depot->fCSSParser.fDict.fDummyEntry;	/* means no style */
		err = SLIM_E_NOTFOUND;
	}
	return err;
}

static slim_int
THTMLPageMaker_ComputeHTMLBodyStyle(THTMLPageMaker *self, slim_pix in_outline_pix, slim_pix in_element_pix,
	TElementStyle *in_style, slim_int *inout_effect, slim_int *inout_effect_flag, TRect *out_r)
{
	slim_bool ignore_background, ignore_overflow, ok;
	slim_int save_pseudo, overflow_x, overflow_y;
	TElementStyle html_style, root_style;
	slim_pix parent_pix, parent_element_pix;
	THTMLBox *parent;
	TPageEditor *editor = THTMLPageMaker_PageEditor(self);
	TElementStyleClass *style_class = TPageEditor_ElementStyleClass(editor);
	THTMLPageMakerProgressState *state = self->fCurrentState;

	TElementStyle_Initialize(&html_style, style_class);
	parent_pix = TPageMaker_ParentItem(self, in_outline_pix);
	parent = TPageMaker_LockItem(self, parent_pix);
	save_pseudo = state->fPseudoA; /* Ugh!: ok? */
	state->fPseudoA = SLIM_CSS_PSEUDO_NONE;
	ok = THTMLPageMaker_PrepareElementStyle(self, parent_pix, parent, &html_style);
	state->fPseudoA = save_pseudo; /* Ugh!: ok? */
	TPageMaker_UnlockItem(self, parent_pix);
	if (!ok) {
		TElementStyle_Tidy(&html_style, style_class);
		return SLIM_E_NOMEM;
	}
	TElementStyle_Initialize(&root_style, style_class);
	ok = THTMLPageMaker_InitBODYStyle(self, &html_style, in_style, &root_style,
		&ignore_background, &ignore_overflow, &overflow_x, &overflow_y);
	parent_element_pix = TPageEditor_ParentItem(editor, in_element_pix);
	/* compare body element */
	if (ok) {
		ok = TPageEditor_DetermineEffectAndCopyStyle(editor, in_element_pix, in_style,
			inout_effect, inout_effect_flag, out_r);
	}
	/* compare root element */
	if (ok) {
		ok = TPageEditor_DetermineEffectAndCopyStyle(editor, parent_element_pix, &root_style,
			inout_effect, inout_effect_flag, out_r);
	}
	TElementStyle_Tidy(&html_style, style_class);
	TElementStyle_Tidy(&root_style, style_class);
	if (!ok)
		return SLIM_E_NOMEM;

	if (*inout_effect >= SLIM_STYLE_EFFECT_REFORMAT) {
		TPageLayout_StartBodyX(THTMLPageMaker_PageLayout(self), overflow_x, overflow_y);
	}
	THTMLPageMaker_MarkBODYAsIgnoreBackground(self, in_element_pix, ignore_background);
	return SLIM_E_OK;
}

static slim_int
TPageMaker_ComputeHTMLStyle(TPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box,
							slim_int *inout_effect, slim_int *inout_effect_flag,
							TRect *out_r, slim_bool *inout_compute_root, slim_bool in_chained)
{
	slim_bool ok;
	TElementStyle style;
	TPageEditor *editor;
	TElementStyleClass *style_class;
	slim_pix element_pix, event_target_pix;
	THTMLPageMaker *html_pmaker = (THTMLPageMaker *)self;
	THTMLPageMakerProgressState *pmaker_state = html_pmaker->fCurrentState;
	THTMLElementInfo *info;
	slim_int err, pseudo, save_pseudo, flag;
	TEditorItem_Element *element;
	TPageEventTarget *event_target;
	TPageDepot *depot;

	editor = TPageMaker_PageEditor(self);
	depot = TPageEditor_PageDepot(editor);
	style_class = TPageEditor_ElementStyleClass(editor);

	SLIM_ASSERT(self->fClass && self->fClass->fPageMakerType == SLIM_PAGEMAKER_HTML_CSS);

	if (!TOutlineItem_IsHTMLElement((TOutlineItem *)in_box))
		return SLIM_E_OK;
	if (in_box->uElement.fStyle == slim_pix_nil)
		return SLIM_E_OK;	/* PageMaker will look up later */

	if (in_outline_pix != depot->fInlineStyleCachingOutlinePix) {
		if (!TPageDepot_IsInvalidCSSStyle(depot, in_box->uElement.fStyle)) {
			TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, in_box->uElement.fStyle);
			in_box->uElement.fStyle = slim_pix_nil;
		}
		err = TPageMaker_LookUpCSSStyle(self, in_outline_pix, &in_box->uElement.fStyle);
	} else {
		if (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_REUSE_INLINESTYLE_RESOLVER) {
			err = THTMLPageMaker_LookUpByStyleAttrUpdate(html_pmaker, in_outline_pix, in_box);
		} else {
			if (!TPageDepot_IsInvalidCSSStyle(depot, in_box->uElement.fStyle)) {
				TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, in_box->uElement.fStyle);
				in_box->uElement.fStyle = slim_pix_nil;
			}
			err = TPageMaker_LookUpCSSStyle(self, in_outline_pix, &in_box->uElement.fStyle);
		}
	}

	if (err == SLIM_E_NOMEM)
		return SLIM_E_NOMEM;
	if (!in_chained)
		return SLIM_E_OK;
	element_pix = in_box->uElement.fBase.fEditorElement;
	if (!element_pix)
		return SLIM_E_OK;
	/* HTML node never reach because fEditorElement is slim_pix_nil. */

	TElementStyle_Initialize(&style, style_class);
	element = TPageEditor_LocateItem(editor, element_pix);
	event_target_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(editor, element_pix);
	pseudo = SLIM_CSS_PSEUDO_NONE;
	if (event_target_pix) {
		event_target = TPageDepot_LocateItem(depot, event_target_pix);
		flag = event_target->fEventTargetFlag;
		TPageDepot_UnlocateItem(depot, event_target_pix);
		if (flag & SLIM_PAGEEVENT_TARGET_LINK)
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
		else if (flag & SLIM_PAGEEVENT_TARGET_VISITED)
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
		if (flag & SLIM_PAGEEVENT_TARGET_HOVER)
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_hover);
		if (flag & SLIM_PAGEEVENT_TARGET_ACTIVE)
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_active);
		if (flag & SLIM_PAGEEVENT_TARGET_FOCUS)
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_focus);
	}
	save_pseudo = pmaker_state->fPseudoA;
	pmaker_state->fPseudoA = pseudo;
	ok = THTMLPageMaker_PrepareElementStyle(html_pmaker, in_outline_pix, in_box, &style);
	pmaker_state->fPseudoA = save_pseudo;
	if (!ok) {
		TElementStyle_Tidy(&style, style_class);
		return SLIM_E_NOMEM;
	}
	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(info->fBase.fID) {
	case SLIM_TKID_HTEL_body:
		err = THTMLPageMaker_ComputeHTMLBodyStyle(html_pmaker, in_outline_pix, element_pix, &style,
			inout_effect, inout_effect_flag, out_r);
		TElementStyle_Tidy(&style, style_class);
		*inout_compute_root = slim_true;
		return err;
	}
	ok = TPageEditor_DetermineEffectAndCopyStyle(editor, element_pix, &style,
		inout_effect, inout_effect_flag, out_r);
	TElementStyle_Tidy(&style, style_class);
	if (!ok)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_ApplyHTMLStyleX(THTMLPageMaker *self, slim_pix in_outline_pix,
							   slim_bool in_cascade, slim_int *out_effect)
{
	TPageOutline *outline = TPageMaker_PageOutline(self);
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TPageMaker *base = &self->fBase;
	slim_int dir, err, effect, effect_flag, flag;
	slim_bool compute_root, chained, size_changed, ok;
	slim_bool additional_inval = slim_false, need_reformat = slim_false;
	TPageOutlineTraverse trav;
	TEditorFormatState format_state;
	TRect r, rr;
	slim_pix element_pix, current_element_pix, pix;
	THTMLBox *box;
	THTMLElementInfo *element_info;
	TPageLayout *layout;
	TPageDepot *depot;
#if 0
	TElementStyleClass *style_class;
#endif

	effect = SLIM_STYLE_EFFECT_NONE;
	effect_flag = SLIM_FLAG_NONE;

	if (!TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix))
		goto finish;

	box = TPageMaker_LocateItem(self, in_outline_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	if (element_info->fBase.fID == SLIM_TKID_HTEL_html)
		element_pix = editor->fElementRoot;
	else
		element_pix = box->uElement.fBase.fEditorElement;
	TPageMaker_UnlocateItem(self, in_outline_pix);
	if (!element_pix) {
		chained = slim_false;
	} else if (TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_NONE) {
		chained = TPageEditor_IsAncestorOf(editor, editor->fElementRoot, element_pix);
	} else {
		SLIM_ASSERT(TPageEditor_IsAncestorOf(editor, editor->fElementRoot, element_pix));
		chained = slim_true;
	}

	compute_root = slim_false;
	if (in_cascade) {
		TPageOutlineTraverse_Initialize(&trav, in_outline_pix, SLIM_DOWN);
		for (;;) {
			if (TPageOutlineTraverse_Visited(&trav, in_outline_pix, SLIM_UP))
				break;
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
			if (dir == SLIM_DOWN) {
				box = TPageMaker_LockItem(self, pix);
				err = TPageMaker_ComputeHTMLStyle(base, pix, box, &effect, &effect_flag,
					slim_nil /* Ugh!: */, &compute_root, chained);
				TPageMaker_UnlockItem(self, pix);
				if (err == SLIM_E_NOMEM)
					goto memory_error;
			}
		}
		if (effect == SLIM_STYLE_EFFECT_REDRAW) {
			/* Ugh!: */
			additional_inval = slim_true;
#ifndef STB_PATCHES_179
			TPageLayout_ContentRect(base->fPageLayout, &rr);
#else
/*
LP_DEBUG invalidate only the rectangle of the element and not the whole screen
- might have side effects
- but it is much faster
*/
			TPageEditor_ElementRectForInval(editor, element_pix, &rr);
#endif
		}
	} else {
		box = TPageMaker_LockItem(self, in_outline_pix);
		element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		err = TPageMaker_ComputeHTMLStyle(base, in_outline_pix, box, &effect, &effect_flag,
			&rr, &compute_root, chained);
		TPageMaker_UnlockItem(self, in_outline_pix);
		if (err == SLIM_E_NOMEM)
			goto memory_error;
		if (element_info->fBase.fID == SLIM_TKID_HTEL_html) {
			/* compute body */
			pix = TPageOutline_FindHTMLBodyElement(outline);
			if (pix) {
				box = TPageMaker_LockItem(self, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
				TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
#else
				element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
				SLIM_ASSERT(element_info->fBase.fID == SLIM_TKID_HTEL_body);
#endif
				err = TPageMaker_ComputeHTMLStyle(&self->fBase, pix, box, &effect, &effect_flag,
					&rr, &compute_root, chained);
				TPageMaker_UnlockItem(self, pix);
				if (err == SLIM_E_NOMEM)
					goto memory_error;
			}
		}
	}

	if (!chained)
		goto finish;
	if (effect == SLIM_STYLE_EFFECT_NONE && !(effect_flag & SLIM_STYLE_EFFECT_FLAG_CURSOR))
		goto finish;
	if (effect == SLIM_STYLE_EFFECT_REPOSITION) {
		additional_inval = slim_true;
	} else if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT
			&& effect < SLIM_STYLE_EFFECT_REPOSITION) {
		if (!additional_inval) { /* avoid overwriting inval rect */
			TPageEditor_ElementRectForInval(editor, element_pix, &rr);
			additional_inval = slim_true;
		}
	} else if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_RESIZE
			&& effect < SLIM_STYLE_EFFECT_REPOSITION) {
		TPageEditor_CheckOutlineHangs(editor, element_pix, &need_reformat);
		if (need_reformat)
			effect = SLIM_STYLE_EFFECT_REFORMAT;
	}

	current_element_pix = element_pix;
	if (compute_root) {
		element_pix = editor->fElementRoot;
		in_outline_pix = TPageOutline_FindHTMLElement(outline);
		SLIM_ASSERT(in_outline_pix != slim_pix_nil);
	}
#ifdef SLIM_CONFIG_USE_HBBTV /* Ugh! it has not been reviewed yet by core team */
	switch (effect) {
	case SLIM_STYLE_EFFECT_REDRAW:
		editor->fEditorFlag |= SLIM_EDITOR_REPLACE_REDRAW;
		break;
	case SLIM_STYLE_EFFECT_REPOSITION:
		editor->fEditorFlag |= SLIM_EDITOR_REPLACE_REPOSITION;
		break;
	}
	ok = TPageEditor_ComputeElementStyleX(editor, element_pix, &flag);
	editor->fEditorFlag &= ~(SLIM_EDITOR_REPLACE_REDRAW|SLIM_EDITOR_REPLACE_REPOSITION);
	if (!ok) {
		goto memory_error;
	}
#else 
	if (!TPageEditor_ComputeElementStyleX(editor, element_pix, &flag)) {
		goto memory_error;
	}
#endif
	if (effect == SLIM_STYLE_EFFECT_NONE)
		return SLIM_E_OK;

	if ((effect_flag & SLIM_STYLE_EFFECT_FLAG_ZINDEX)
		&& TPageEditor_AdjustZOrder(editor, current_element_pix, in_cascade)
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		TPageLayout_ContentRect(editor->fPageLayout, &rr);
		additional_inval = slim_true;
	}

	if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OPACITY) {
#ifdef CORE_BUG_0293503
		ok = TPageEditor_AdjustOpacity(editor, current_element_pix, &effect);
#else
		ok = TPageEditor_AdjustOpacity(editor, current_element_pix, &need_reformat);
#endif /* CORE_BUG_0293503 */
		if (!ok) {
			goto memory_error;
		}
#ifndef CORE_BUG_0293503
		if (need_reformat && effect < SLIM_STYLE_EFFECT_REFORMAT) {
			effect = SLIM_STYLE_EFFECT_REFORMAT;
		}
#endif /* CORE_BUG_0293503 */
	}

	if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		ok = TPageEditor_UpdateOutlineHangs(editor, current_element_pix, &need_reformat);
		if (!ok)
			goto memory_error;
		if (need_reformat)
			effect = SLIM_STYLE_EFFECT_REFORMAT;
		else
			effect = SLIM_STYLE_EFFECT_REPOSITION;
	}

	if ((flag & SLIM_EDITOR_COMPSTYLE_MAKE_BLINK) && effect < SLIM_STYLE_EFFECT_REFORMAT)
		effect = SLIM_STYLE_EFFECT_REFORMAT;

	depot = TPageEditor_PageDepot(editor);

	switch (effect) {
	case SLIM_STYLE_EFFECT_REPAGEMAKE:
		SLIM_DP(("repagemake by ChangeAttribute"));
		if (TPageEditor_RequestRePagemake(editor, in_outline_pix, element_pix))
			break;
		/* fall through */
	case SLIM_STYLE_EFFECT_REFORMAT:
		SLIM_DP(("reformat by ChangeAttribute"));
		format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
		TPageEditor_ReformatFloatBase(editor, element_pix);
		TPageEditor_FormatElement(editor, element_pix, &format_state);
		break;
	case SLIM_STYLE_EFFECT_REPOSITION:
		layout = editor->fPageLayout;
		if (in_cascade) {
			size_changed = TPageEditor_UpdateDocumentSize(editor);
		} else {
			size_changed = TPageEditor_UpdateElementScrollSize(editor, element_pix);
		}
		if (size_changed) {
			TPageEditor_AdjustDisplayPosition(editor, layout->fDisplayLeft, layout->fDisplayTop);
			TPageLayout_CheckDelayedScroll(layout, slim_false);
		}
		TPageDepot_HideChildren(depot);
		SLIM_DP(("reposition by ChangeAttribute"));
		TPageDepot_MarkEventTargetListAsDirty(depot);
		TPageDepot_CollectBlinkerRect(depot);
		TPageDepot_ClearAllMarqueeSignal(depot);
		if (flag & SLIM_EDITOR_COMPSTYLE_MAKE_BLINK) {
			TPageDepot_RestartBlinkTimer(depot, slim_nil);
		}
		if (size_changed) {
			TPageLayout_AdjustVScroll(layout, slim_true);
			TPageLayout_AdjustHScroll(layout, slim_true);
			TPageEditor_Draw(editor, slim_nil);
			TPageLayout_ScrollDone(layout);
		} else {
			/* 
			 * NFB need to invalidate both rects of old position and rects of new position.
			 * But NFB already forgot old position.
			 * So NFB must invalidate all content rect.
			 */
			TPageLayout_ContentRect(editor->fPageLayout, &r);
			TBrowserPane_AWSInvalRect(editor->fPane, &r);
			TBrowserPane_AWSUpdatePane(editor->fPane);
		}
		break;
	case SLIM_STYLE_EFFECT_REDRAW:
		TPageDepot_HideChildren(depot);
		/* update_now */
		SLIM_DP(("redraw by ChangeAttribute"));
		/* 
		 * NFB need to invalidate rects of all children,
		 * they may be out of rect of parent.
		 * So NFB must invalidate all content rect.
		 */
#ifndef STB_PATCHES_179
			TPageLayout_ContentRect(editor->fPageLayout, &r);
#else
/*
LP_DEBUG invalidate only the rectangle of the element and not the whole screen
- might have side effects
- but it is much faster
*/
			TPageEditor_ElementRectForInval(editor, element_pix, &r);
#endif		
		TBrowserPane_AWSInvalRect(editor->fPane, &r);
		TBrowserPane_AWSUpdatePane(editor->fPane);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
#if 0
	style_class = TPageEditor_ElementStyleClass(editor);
	TPageEditor_ElementStyleDebugDump(editor, in_style, style_class);
#endif

finish:
	if (out_effect != slim_nil)
		*out_effect = effect;
	return SLIM_E_OK;

memory_error:
	if (out_effect != slim_nil)
		*out_effect = SLIM_STYLE_EFFECT_NONE;
	return SLIM_E_NOMEM;
}

slim_int
THTMLPageMaker_QueryModifyAttribute(TPageMaker *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	slim_pix depot_pix;
	TPageOutline *outline = TPageMaker_PageOutline(self);
	THTMLBox *box;
	THTMLElementInfo *element_info;
	THTMLAttrInfo *attr_info;
	TNetDoc *netdoc;
	slim_bool support, execute;

	box = TPageMaker_LocateItem(self, in_outline_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	TPageMaker_UnlocateItem(self, in_outline_pix);
	attr_info = TOutlineNameID_ToHTMLAttrInfo(in_nameid);

	switch (attr_info->fBase.fID) {
	case SLIM_TKID_HTAT_id:
		*out_flag = SLIM_MLAT_FLAG_ID;
		break;
	case SLIM_TKID_HTAT_name:
		*out_flag = SLIM_MLAT_FLAG_NAME;
		break;
	case SLIM_TKID_HTAT_class:
		*out_flag = SLIM_MLAT_FLAG_CLASS;
		break;
	case SLIM_TKID_HTAT_style:
		*out_flag = SLIM_MLAT_FLAG_STYLE;
		break;
	case SLIM_TKID_HTAT_lang:
		*out_flag = SLIM_MLAT_FLAG_LANG;
		break;
	case SLIM_TKID_HTAT_title:
		*out_flag = SLIM_MLAT_FLAG_TITLE;
		break;
	default:
		/* Ugh!: xml:id, xml:lang */
		*out_flag = SLIM_FLAG_NONE;
		break;
	}

	/* temporary guard for unsupported attributes */
	if (!TPageOutline_HTMLAttrIsModifiable(outline, in_outline_pix, element_info, attr_info)) {
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_input:
		case SLIM_TKID_HTEL_button:
			box = TPageMaker_LocateItem(self, in_outline_pix);
			depot_pix = box->uInputElement.fPageInput;
			TPageMaker_UnlocateItem(self, in_outline_pix);
			if (depot_pix != slim_pix_nil)
				return SLIM_E_NOTSUPPORTED;
			netdoc = TPageMaker_NetDoc(self);
			if (TNetDoc_IsWaitForFormat(netdoc, in_outline_pix))
				return SLIM_E_NOTSUPPORTED;
			break;
		case SLIM_TKID_HTEL_applet:
			box = TPageMaker_LocateItem(self, in_outline_pix);
			depot_pix = box->uAppletElement.fPageEmbed;
			TPageMaker_UnlocateItem(self, in_outline_pix);
			if (depot_pix != slim_pix_nil)
				return SLIM_E_NOTSUPPORTED;
			netdoc = TPageMaker_NetDoc(self);
			if (TNetDoc_IsWaitForFormat(netdoc, in_outline_pix))
				return SLIM_E_NOTSUPPORTED;
			break;
		case SLIM_TKID_HTEL_embed:
			box = TPageMaker_LocateItem(self, in_outline_pix);
			depot_pix = box->uEmbedElement.fPageEmbed;
			TPageMaker_UnlocateItem(self, in_outline_pix);
			if (depot_pix != slim_pix_nil)
				return SLIM_E_NOTSUPPORTED;
			netdoc = TPageMaker_NetDoc(self);
			if (TNetDoc_IsWaitForFormat(netdoc, in_outline_pix))
				return SLIM_E_NOTSUPPORTED;
			break;
		case SLIM_TKID_HTEL_object:
			box = TPageMaker_LocateItem(self, in_outline_pix);
			support = (box->uObjectElement.fObjectType == 0);
			TPageMaker_UnlocateItem(self, in_outline_pix);
			if (!support)
				return SLIM_E_NOTSUPPORTED;
#ifdef SLIM_CONFIG_USE_CANVAS
			/* Fall through */
		case SLIM_TKID_HTEL_canvas:
#endif /* SLIM_CONFIG_USE_CANVAS */
			if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix))
				return SLIM_E_NOTSUPPORTED;
			netdoc = TPageMaker_NetDoc(self);
			if (TNetDoc_IsWaitForFormat(netdoc, in_outline_pix))
				return SLIM_E_NOTSUPPORTED;
			break;
		case SLIM_TKID_HTEL_iframe:
			box = TPageMaker_LocateItem(self, in_outline_pix);
			depot_pix = box->uFrameElement.fPageFrame;
			TPageMaker_UnlocateItem(self, in_outline_pix);
			if (depot_pix != slim_pix_nil)
				return SLIM_E_NOTSUPPORTED;
			netdoc = TPageMaker_NetDoc(self);
			if (TNetDoc_IsWaitForFormat(netdoc, in_outline_pix))
				return SLIM_E_NOTSUPPORTED;
			break;
		case SLIM_TKID_HTEL_script:
			box = TPageMaker_LocateItem(self, in_outline_pix);
			execute = (box->uScriptElement.fScriptFlag & SLIM_HTMLBOX_SCRIPT_FLAG_EXECUTED);
			TPageMaker_UnlocateItem(self, in_outline_pix);
			if (execute) {
				return SLIM_E_NOTSUPPORTED;
			}
			break;
		default:
			return SLIM_E_NOTSUPPORTED;
		}
	}
	return SLIM_E_OK;
}

// FIX #0218836 -s
static slim_int
THTMLPageMaker_UpdateAccesskeyAttribute(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	TPageEditor *editor;
	TPageDepot *depot;
	TEditorItem_Element *element;
	THTMLElementInfo *element_info;
	TPageEventTarget *event_target;
	slim_pix element_pix;

	editor = THTMLPageMaker_PageEditor(self);
	depot = THTMLPageMaker_PageDepot(self);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	switch(element_info->fBase.fID) {
	case SLIM_TKID_HTEL_a:
	case SLIM_TKID_HTEL_textarea:
	case SLIM_TKID_HTEL_input:
		element_pix = in_box->uElement.fBase.fEditorElement;
		if (element_pix == slim_pix_nil)
			break;
		element = TPageEditor_LocateItem(editor, element_pix);
		event_target = TPageDepot_LockItem(depot, element->fEventTarget);
		event_target->fAccessKey = *in_value;
		TPageDepot_UnlockItem(depot, element->fEventTarget);
		TPageEditor_UnlocateItem(editor, element_pix);
		break;
	}
	return SLIM_E_OK;
}


static slim_int
THTMLPageMaker_SetStepAttribute(THTMLPageMaker *self, THTMLBox *in_box, slim_char *in_value, slim_int in_value_len)
{
	slim_pix depot_pix;
	TPageDepot *depot;
#ifdef SLIM_CONFIG_DEBUG
	THTMLElementInfo *element_info;
#endif
	
#ifdef SLIM_CONFIG_DEBUG
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	SLIM_ASSERT(element_info->fBase.fID == SLIM_TKID_HTEL_input);
#endif
	depot = THTMLPageMaker_PageDepot(self);
	depot_pix = in_box->uInputElement.fPageInput;
	if (depot_pix != slim_pix_nil)
		TPageDepot_SetInputStep(depot, depot_pix, in_value, in_value_len);
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_NotifyModifyAttribute(TPageMaker *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid,
									 slim_char *in_value, slim_int in_value_len, TInvokerInfo *in_invoker)
{
	TNetDoc *netdoc = TPageMaker_NetDoc(in_self);
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_int err;
	THTMLBox *box;
	THTMLElementInfo *element_info;
	THTMLAttrInfo *attr_info;
	slim_pix event_target_pix;

	err = SLIM_E_OK;
	box = THTMLPageMaker_LockItem(self, in_outline_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	attr_info = TOutlineNameID_ToHTMLAttrInfo(in_nameid);
	TPageDepot_SetReqInclContext(depot, in_invoker);  
	switch(attr_info->fBase.fID) {
	case SLIM_TKID_HTAT_onload:
	case SLIM_TKID_HTAT_onunload:
	case SLIM_TKID_HTAT_onerror:
	case SLIM_TKID_HTAT_onclick:
	case SLIM_TKID_HTAT_onmousedown:
	case SLIM_TKID_HTAT_onmouseup:
	case SLIM_TKID_HTAT_onmouseover:
	case SLIM_TKID_HTAT_onmousemove:
	case SLIM_TKID_HTAT_onmouseout:
	case SLIM_TKID_HTAT_onfocus:
	case SLIM_TKID_HTAT_onblur:
	case SLIM_TKID_HTAT_onkeypress:
	case SLIM_TKID_HTAT_onkeydown:
	case SLIM_TKID_HTAT_onkeyup:
	case SLIM_TKID_HTAT_onsubmit:
	case SLIM_TKID_HTAT_onreset:
	case SLIM_TKID_HTAT_onselect:
	case SLIM_TKID_HTAT_onchange:
	case SLIM_TKID_HTAT_onabort:
	case SLIM_TKID_HTAT_oncanplay:
	case SLIM_TKID_HTAT_oncanplaythrough:
	case SLIM_TKID_HTAT_ondurationchange:
	case SLIM_TKID_HTAT_onemptied:
	case SLIM_TKID_HTAT_onended:
	case SLIM_TKID_HTAT_onloadeddata:
	case SLIM_TKID_HTAT_onloadedmetadata:
	case SLIM_TKID_HTAT_onloadstart:
	case SLIM_TKID_HTAT_onpause:
	case SLIM_TKID_HTAT_onplay:
	case SLIM_TKID_HTAT_onplaying:
	case SLIM_TKID_HTAT_onpopstate:
	case SLIM_TKID_HTAT_onprogress:
	case SLIM_TKID_HTAT_onratechange:
	case SLIM_TKID_HTAT_onseeked:
	case SLIM_TKID_HTAT_onseeking:
	case SLIM_TKID_HTAT_onstalled:
	case SLIM_TKID_HTAT_onsuspend:
	case SLIM_TKID_HTAT_ontimeupdate:
	case SLIM_TKID_HTAT_onvolumechange:
	case SLIM_TKID_HTAT_onwaiting:
		/* Ugh!: remove attribute */
		err = THTMLPageMaker_ReplaceScriptListener(self, in_outline_pix, attr_info,
			in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_id:
		err = THTMLPageMaker_UpdateNamedItem(self, in_outline_pix, box, attr_info, in_value, in_value_len);
		if (err != SLIM_E_OK)
			break;
		/* through */
	case SLIM_TKID_HTAT_class:
		err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_true);
		if (err != SLIM_E_OK)
			break;
		PageDepot_NotifyMutation(depot->fClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, in_outline_pix, slim_pix_nil, slim_pix_nil);
		break;
	case SLIM_TKID_HTAT_cellpadding:
		err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_true);
		break;
	case SLIM_TKID_HTAT_name:
		err = THTMLPageMaker_UpdateNamedItem(self, in_outline_pix, box, attr_info, in_value, in_value_len);
		if (err != SLIM_E_OK)
			break;
		err = THTMLPageMaker_SetNameAttribute(self, in_outline_pix, box, in_value, in_value_len);
		if (err != SLIM_E_OK)
			break;
		PageDepot_NotifyMutation(depot->fClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, in_outline_pix, slim_pix_nil, slim_pix_nil);
		break;
	case SLIM_TKID_HTAT_pattern:
		err = THTMLPageMaker_SetPatternAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_width:
	case SLIM_TKID_HTAT_height:
#ifdef SLIM_CONFIG_USE_CANVAS
		if (element_info->fBase.fID == SLIM_TKID_HTEL_canvas && TBrowserPane_EnableCanvasElement(self->fBase.fPane)) {
			slim_pix page_canvas_pix;
			TPageCanvas *page_canvas;
			slim_int width, height;
			TRect r;

			page_canvas_pix = box->uCanvasElement.fPageCanvas;
			/* set WWWCanvas if PageCanvas exists */
			if (page_canvas_pix) {
				page_canvas = TPageDepot_LocateItem(depot, page_canvas_pix);
				width = page_canvas->fWidth;
				height = page_canvas->fHeight;
				TPageDepot_UnlocateItem(depot, page_canvas_pix);

				if (attr_info->fBase.fID == SLIM_TKID_HTAT_width) {
					HTMLPageMaker_GetCANVASWidthHeightValue(in_value, in_value_len, SLIM_EDITOR_DEFAULT_CANVAS_WIDTH, &width);
				} else {
					HTMLPageMaker_GetCANVASWidthHeightValue(in_value, in_value_len, SLIM_EDITOR_DEFAULT_CANVAS_HEIGHT, &height);
				}
				
				TPageDepot_SetCanvasSize(depot, page_canvas_pix, width, height);

				/* Make sure that region is invalidated */
				if (box->uCanvasElement.fBase.fEditorElement) {
					TPageEditor_ElementRectForInval(TPageMaker_PageEditor(self), box->uCanvasElement.fBase.fEditorElement, &r);
					TBrowserPane_AWSInvalRect(TPageMaker_Pane(self), &r);
				}
			}
		}
#endif /* SLIM_CONFIG_USE_CANVAS */
		/* fall through */
	case SLIM_TKID_HTAT_dir:
	case SLIM_TKID_HTAT_align:
	case SLIM_TKID_HTAT_noshade:
	case SLIM_TKID_HTAT_hspace:
	case SLIM_TKID_HTAT_vspace:
	case SLIM_TKID_HTAT_text:
	case SLIM_TKID_HTAT_background:
	case SLIM_TKID_HTAT_bgcolor:
	case SLIM_TKID_HTAT_bgproperties:
	case SLIM_TKID_HTAT_topmargin:
	case SLIM_TKID_HTAT_rightmargin:
	case SLIM_TKID_HTAT_bottommargin:
	case SLIM_TKID_HTAT_leftmargin:
	case SLIM_TKID_HTAT_clear:
	case SLIM_TKID_HTAT_cellspacing:
		err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
		break;
	case SLIM_TKID_HTAT_style:
		err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
		break;
	case SLIM_TKID_HTAT_marginwidth:
	case SLIM_TKID_HTAT_marginheight:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_body:
			err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
			break;
		case SLIM_TKID_HTEL_frame:
		case SLIM_TKID_HTEL_iframe:
			break;
		}
		break;
	case SLIM_TKID_HTAT_border:
		err = THTMLPageMaker_UpdateBorderAttribute(self, in_outline_pix, box, element_info);
		break;
	case SLIM_TKID_HTAT_color:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_font:
		case SLIM_TKID_HTEL_hr:
			err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
			break;
		case SLIM_TKID_HTEL_basefont:
			/* not yet implemented */
			break;
		}
		break;
	case SLIM_TKID_HTAT_face:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_font:
			err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
			break;
		case SLIM_TKID_HTEL_basefont:
			/* not yet implemented */
			break;
		}
		break;
	case SLIM_TKID_HTAT_size:
		err = THTMLPageMaker_UpdateSizeAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_cols:
	case SLIM_TKID_HTAT_rows:
		err = THTMLPageMaker_UpdateColsRowsAttribute(self, in_outline_pix, box, attr_info->fBase.fID);
		break;
	case SLIM_TKID_HTAT_href:
		/* Ugh!: remove attribute */
		err = THTMLPageMaker_SetHrefAttribute(self, in_outline_pix, box, in_nameid, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_type:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_link:
			err = THTMLPageMaker_UpdateLinkAttribute(self, in_outline_pix, &box->uLinkElement);
			break;
		case SLIM_TKID_HTEL_style:
			err = THTMLPageMaker_UpdateStyleAttribute(self, in_outline_pix, &box->uStyleElement);
			break;
		case SLIM_TKID_HTEL_ul:
		case SLIM_TKID_HTEL_ol:
		case SLIM_TKID_HTEL_dir:
		case SLIM_TKID_HTEL_menu:
		case SLIM_TKID_HTEL_li:
			err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
			break;
		}
		break;
	case SLIM_TKID_HTAT_rel:
	case SLIM_TKID_HTAT_media:
	case SLIM_TKID_HTAT_title:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_link:
			err = THTMLPageMaker_UpdateLinkAttribute(self, in_outline_pix, &box->uLinkElement);
			break;
		case SLIM_TKID_HTEL_style:
			err = THTMLPageMaker_UpdateStyleAttribute(self, in_outline_pix, &box->uStyleElement);
			break;	
		}
		break;
	case SLIM_TKID_HTAT_shape:
	case SLIM_TKID_HTAT_coords:
		/* Ugh!: remove attribute */
		/* Ugh!: update maparea */
		break;
	case SLIM_TKID_HTAT_usemap:
		/* Ugh!: remove attribute */
		err = THTMLPageMaker_SetUsemapAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_value:
		err = THTMLPageMaker_UpdateValueAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_checked:
		err = THTMLPageMaker_UpdateCheckedAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_selected:
		err = THTMLPageMaker_UpdateSelectedAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_disabled:
		err = THTMLPageMaker_UpdateDisabledAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_readonly:
		err = THTMLPageMaker_UpdateReadonlyAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_required:
		err = THTMLPageMaker_UpdateRequiredAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_maxlength:
		err = THTMLPageMaker_UpdateMaxlengthAttribute(self, in_outline_pix, box);
		break;
	case SLIM_TKID_HTAT_max:
		THTMLPageMaker_SetMaxAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_min:
		THTMLPageMaker_SetMinAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_placeholder:
		err = THTMLPageMaker_SetPlaceholderAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_enctype:
		err = THTMLPageMaker_SetEnctypeAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_target:
		err = THTMLPageMaker_SetTargetAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_action:
		err = THTMLPageMaker_SetActionAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_method:
		err = THTMLPageMaker_SetMethodAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_accept_charset:
		err = THTMLPageMaker_SetAcceptCharsetAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_src:
		err = THTMLPageMaker_SetSrcAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
	case SLIM_TKID_HTAT_alt:
		err = THTMLPageMaker_SetAltAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTAT_loop:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_audio:
		case SLIM_TKID_HTEL_video:
			err =SLIM_E_OK;
			break;
		}
		/* fall through */
#endif /* SLIM_CONFIG_USE_MEDIA */
	case SLIM_TKID_HTAT_behavior:
	case SLIM_TKID_HTAT_direction:
	case SLIM_TKID_HTAT_scrolldelay:
		err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
		break;
	case SLIM_TKID_HTAT_charset:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_link:
			err = THTMLPageMaker_UpdateLinkAttribute(self, in_outline_pix, &box->uLinkElement);
			break;
		}
		break;
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	case SLIM_TKID_HTAT_data:
		/* if object data was changed, we should re-prepare object.	*/
		if (element_info->fBase.fID == SLIM_TKID_HTEL_object) {
			slim_pix obj_pix;
			THTMLPageMakerProgressState *state = self->fCurrentState;
			/* tidy old inclusion */
			if (box->uObjectElement.fObjectType == SLIM_TKID_HTEL_object) {
				TPageStandBy *standby;
				TPageInclusion *inclusion;

				standby = TPageDepot_LocateItem(depot, box->uObjectElement.u.fPageStandBy);
				TPageDepot_UnlocateItem(depot, box->uObjectElement.u.fPageStandBy);

				inclusion = TPageDepot_LocateItem(depot, standby->fInclusionPix);
				TPageDepot_UnlocateItem(depot, standby->fInclusionPix);

				TPageDepot_ChangeInclusionType(depot, inclusion, SLIM_PAGEINCL_TYPE_BASE);
				if (!inclusion->fContent && inclusion->fRequestURL) {
					TPageDepot_TidyInclusion(depot, standby->fInclusionPix, inclusion);
					TPageDepot_RemoveItem(depot, standby->fInclusionPix);
				}

				TPageDepot_DeletePageStandBy(depot, box->uObjectElement.u.fPageStandBy);
			} else if (box->uObjectElement.fObjectType == SLIM_TKID_HTEL_img) {
				TPageInclusion_Image *image_incl;
				slim_pix incl_pix;
				slim_bool remove;

				incl_pix = TPageDepot_ParentItem(depot, box->uObjectElement.u.fPageImage);
				image_incl = TPageDepot_LocateItem(depot, incl_pix);
				TPageDepot_UnlocateItem(depot, incl_pix);

				remove = TPageDepot_TidyImageInclusion(depot, incl_pix, image_incl, SLIM_DEPOT_NORMAL);

				if (remove)	{
					TPageDepot_TidyInclusion(depot, incl_pix, (TPageInclusion *)image_incl);
					TPageDepot_RemoveItem(depot, incl_pix);
				}
			} else if (box->uObjectElement.fObjectType == SLIM_TKID_HTEL_embed) {
				TPageEmbed *embed;
				TNSPlugin *plugin;
				slim_pix incl_pix;
				TPageInclusion * incl;

				plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(depot));

				embed = TPageDepot_LocateItem(depot, box->uObjectElement.u.fPageEmbed);

				if (embed->fPluginPix) {
					TPageDepot_DeleteNPInstanceWhenObjectDataChanged(depot, embed->fPluginPix);
				}

				incl_pix = TPageDepot_PrevItem(depot, embed->fNPStreamInclusionPix);
				if (incl_pix) {
					incl = TPageDepot_LocateItem(depot, incl_pix);
					TPageDepot_TidyInclusion(depot, incl_pix, incl);
					TPageDepot_UnlocateItem(depot, incl_pix);
					TPageDepot_UnchainItem(depot, incl_pix);
				}

				TPageDepot_TidyNPStreamWhenObjectDataChanged(depot, embed->fNPStreamInclusionPix, SLIM_DEPOT_NORMAL);

				TPageDepot_UnchainItem(depot, embed->fNPStreamInclusionPix);

				embed->fNPStreamInclusionPix = slim_pix_nil;

				TPageDepot_UnlocateItem(depot, box->uObjectElement.u.fPageEmbed);
			} else {
				/* not support */
				break;
			}

			/* prepare new object's inclusion */
			err = TPageDepot_RequestObject(depot, 
				TNetDoc_BaseURL(TPageMaker_NetDoc(self)), 
				in_value, 
				in_value_len, 
				&obj_pix);
			box->uObjectElement.u.fPageStandBy = TPageDepot_NewPageStandBy(depot, 
				obj_pix, 
				in_outline_pix);
			box->uObjectElement.fObjectType = SLIM_TKID_HTEL_object;
			state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
		}
		break;
	case SLIM_TKID_HTAT_for:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_label:
			event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(in_self), box->uElement.fBase.fEditorElement, in_outline_pix);
			if (event_target_pix == slim_pix_nil)
				break;
			if(TPageDepot_ReplaceLabelListener(depot, event_target_pix, in_value, in_value_len) == slim_pix_nil)
				err = SLIM_E_NOMEM;
			break;
		}
		break;
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTAT_autoplay:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_audio:
		case SLIM_TKID_HTEL_video:
			err =SLIM_E_OK;
			break;
		}
		break;
	case SLIM_TKID_HTAT_muted:
			switch (element_info->fBase.fID) {
			case SLIM_TKID_HTEL_audio:
			case SLIM_TKID_HTEL_video:
				err =SLIM_E_OK;
				break;
			}
		break;
	case SLIM_TKID_HTAT_controls:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_audio:
			err = THTMLPageMaker_ApplyHTMLStyle(self, in_outline_pix, slim_false);
			/* fall through */
		case SLIM_TKID_HTEL_video:
			err =SLIM_E_OK;
			break;
		}
		break;
	case SLIM_TKID_HTAT_poster:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_audio:
		case SLIM_TKID_HTEL_video:
			err =SLIM_E_OK;
			break;
		}
		break;
	case SLIM_TKID_HTAT_preload:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_audio:
		case SLIM_TKID_HTEL_video:
			err =SLIM_E_OK;
			break;
		}
		break;
#endif /* SLIM_CONFIG_USE_MEDIA */
	case SLIM_TKID_HTAT_step:
		switch (element_info->fBase.fID) {
		case SLIM_TKID_HTEL_input:
			THTMLPageMaker_SetStepAttribute(self, box, in_value, in_value_len);
			break;
		}
		break;
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */
/* FIX #0218836 -s */
	case SLIM_TKID_HTAT_accesskey:
		err = THTMLPageMaker_UpdateAccesskeyAttribute(self, in_outline_pix, box, in_value, in_value_len);
		break;
/* FIX #0218836 -e */
	default:
		break;
	}
	TPageDepot_ClearReqInclContext(depot);
	THTMLPageMaker_UnlockItem(self, in_outline_pix);
	return err;
}

slim_int
TPageMaker_SetStyleProperty(TPageMaker *self, slim_pix in_outline_pix, TCSSPropInfo *in_prop, slim_char *in_value,
	slim_int in_value_len, slim_int in_charset, slim_bool in_important, TInvokerInfo *in_invoker)
{
	TPageDepot *depot = TPageMaker_PageDepot(self);
	TNetDoc *netdoc = TPageMaker_NetDoc(self);
	TCSSParser *parser;
	slim_pix first_decl_pix, last_decl_pix, style_attr_pix;
	TPageOutline *outline;
	TOutlineItem_Element *outline_item;
	TURLString base_url;
	slim_char *content_string, *s;
	TCSSStyleCascadeResolver *resolver;
	TString style_str;
	slim_bool flush_resolver = slim_false;
	slim_bool reset_resolver = slim_false;
	slim_bool ok;
	slim_int len, err, serial_no, spec;
	slim_split_ss name_ss;

	SLIM_INT_UNINITIALIZE(len);

	if (self->fClass == slim_nil || self->fClass->fPageMakerType != SLIM_PAGEMAKER_HTML_CSS || netdoc == slim_nil)
		return SLIM_E_NOTSUPPORTED; /* no support */

	parser = &depot->fCSSParser;
	resolver = &depot->fInlineStyleResolver;
	style_str = slim_nil;
	outline = &netdoc->fPageOutline;
	base_url = TNetDoc_BaseURL(netdoc);
	flush_resolver = (depot->fInlineStyleCachingOutlinePix != in_outline_pix);
	/* If serial no is too large, reset resolver to avoid overflow. */
	/* Ugh!: ">> 1" ... parsing a shorthand property will increase serial number by 2 or up */
	reset_resolver = (flush_resolver || depot->fInlineStyleCachingSerialNo > (SLIM_SHORT_MAX >> 1));

	if (reset_resolver) {
		TCSSStyleCascadeResolver_Finalize(resolver);

		serial_no = parser->fSerialNo;
		parser->fSerialNo = 0;
		TCSSDict_SetInlineStyle(&parser->fDict, slim_true);
		TCSSStyleCascadeResolver_Initialize(resolver, &parser->fDict, slim_true);
		depot->fInlineStyleCachingOutlinePix = in_outline_pix;

		outline_item = TPageOutline_LockItem(outline, in_outline_pix);
		content_string = TPageOutline_LockContentString(outline, 0);
		ok = TCSSParser_RegisterStyleAttr(parser, base_url, outline_item, content_string, outline_item->fAttrPix, &style_attr_pix);
		ok = ok && TCSSStyleCascadeResolver_OverWrite(resolver, style_attr_pix, SLIM_CSS_PSEUDO_NONE, -1, outline, in_outline_pix);
		TPageOutline_UnlockContentString(outline);
		TPageOutline_UnlockItem(outline, in_outline_pix);
		TCSSDict_DeleteDecl(&parser->fDict, style_attr_pix);
	} else {
		serial_no = parser->fSerialNo;
		parser->fSerialNo = depot->fInlineStyleCachingSerialNo;
		TCSSDict_SetInlineStyle(&parser->fDict, slim_true);
		ok = slim_true;
	}

	if (ok) {
		/* parse value */
		spec = SLIM_CSS_SPECIFICITY_NONE;
		CSSParser_SetTypeSpecificity(&spec, SLIM_CSS_STYLE_TYPE_STYLEATTR);
		parser->fBaseURL = base_url; /* just reference */
		parser->fCurSpecificity = spec;
		parser->fCurPseudo = SLIM_CSS_PSEUDO_NONE;
		parser->fSS.s = in_value;
		parser->fSS.len = in_value_len;
		parser->fCharset = in_charset;
		parser->fType = SLIM_CSS_STYLE_TYPE_STYLEATTR;

		first_decl_pix = last_decl_pix = slim_pix_nil;
		if (depot->fClass->fCSSParserClass.fParsePropValProcTable[in_prop->fBase.fID]) {
			ok = (*depot->fClass->fCSSParserClass.fParsePropValProcTable[in_prop->fBase.fID])(parser,
				in_prop->fBase.fID, &first_decl_pix, &last_decl_pix);
		} else {
			if (in_value_len > 0) {
				ok = TCSSParser_ParsePropSingleValue(parser, in_prop->fBase.fID, &first_decl_pix, &last_decl_pix);
			} else {
				/* for remove prop */
				ok = TCSSParser_AllocDefaultDecl(parser, in_prop->fBase.fID, &first_decl_pix, &last_decl_pix);
			}
		}
		if (TCSSStyleCascadeResolver_OverWrite(resolver, first_decl_pix, SLIM_CSS_PSEUDO_NONE, -1, outline, in_outline_pix)) {
			style_str = TCSSDict_MakeStyleCascadeString(&parser->fDict, resolver->fCascade, &len);
		}
		TCSSDict_DeleteDecl(&parser->fDict, first_decl_pix);
		parser->fSS.s = slim_nil;
		parser->fSS.len = 0;
	}
	TCSSDict_SetInlineStyle(&parser->fDict, slim_false);
	depot->fInlineStyleCachingSerialNo = parser->fSerialNo;
	parser->fSerialNo = serial_no;

	if (style_str == slim_nil)
		return SLIM_E_NOMEM;

	s = TString_Lock(style_str);
	SLIM_SPLIT_SS_SET(name_ss, SLIM_TKNAM_HTAT_style, SLIM_TKLEN_HTAT_style);
	if (in_value_len > 0) {
		depot->fDepotFlag2 |= SLIM_DEPOT_FLAG2_REUSE_INLINESTYLE_RESOLVER;
		err = TNetDoc_SetElementAttributeNS(netdoc, in_outline_pix, slim_nil, slim_nil, &name_ss, s, len, in_invoker);
		/*Verify if element is becoming visible: if so - notify all child nodes*/
#ifdef STB_PATCHES_182
		if( SLIM_E_OK == err )
		{
			THTMLBox *box = THTMLPageMaker_LockItem(self, in_outline_pix);
			THTMLPageMaker_NotifyIfVisible(self,box->uElement.fBase.fEditorElement,in_prop,in_value,in_value_len);
			THTMLPageMaker_UnlockItem(self, in_outline_pix);
		}
#endif
		depot->fDepotFlag2 &= ~SLIM_DEPOT_FLAG2_REUSE_INLINESTYLE_RESOLVER;
	} else {
		err = TNetDoc_SetElementAttributeNS(netdoc, in_outline_pix, slim_nil, slim_nil, &name_ss, s, len, in_invoker);
	}
	TString_Unlock(style_str);
	TString_Delete(style_str);
	return err;
}

static slim_int
THTMLPageMaker_NotifyCreateTextAreaElement(THTMLPageMaker *self, slim_pix in_outline_pix)
{
	TPageInputInfo input_info;
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_pix page_input_pix;
	THTMLBox *box;

	/* Initialize textarea info */
	TPageInputInfo_Initialize(&input_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline(self)));
	input_info.fInputType = SLIM_PAGEINPUT_TEXTAREA;
	input_info.fSize = SLIM_PAGEINPUT_WRAP_DEFAULT;
	input_info.fTabIndex = 0;
	input_info.fFormPix = slim_pix_nil;
	input_info.fSelectPix = slim_pix_nil;
	input_info.fRows = THTMLPageMaker_BrowserPref(self)->fTextareaRows;
	input_info.fCols = THTMLPageMaker_BrowserPref(self)->fTextareaCols;
	input_info.fInputRequired = slim_false;

	/* Create TPageInput */
	page_input_pix = TPageDepot_NewPageInput(depot, &input_info);
	if (page_input_pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainPageInput(depot, page_input_pix, &input_info, slim_false);

	/* Update InputElement */
	box = THTMLPageMaker_LocateItem(self, in_outline_pix);
	box->uInputElement.fPageInput = page_input_pix;
	THTMLPageMaker_UnlocateItem(self, in_outline_pix);

	/* Create new control */
	TPageDepot_NewControl(depot, page_input_pix, &input_info);
	
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_NotifyCreateElement(TPageMaker *in_self, slim_pix in_outline_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	THTMLBox *box;
	THTMLElementInfo *element_info;
	slim_short token_id;

	box = THTMLPageMaker_LocateItem(self, in_outline_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	token_id = element_info->fBase.fID;
	THTMLPageMaker_UnlocateItem(self, in_outline_pix);
	switch (token_id) {
	case SLIM_TKID_HTEL_textarea:
		return THTMLPageMaker_NotifyCreateTextAreaElement(self, in_outline_pix);
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
	{
		slim_int err;
		box = THTMLPageMaker_LockItem(self, in_outline_pix);
		err = THTMLPageMaker_PrepareCANVASX(self, in_outline_pix, box, slim_true);
		THTMLPageMaker_UnlockItem(self, in_outline_pix);
		return err;
	}
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
	{
		slim_bool ok;
		box = THTMLPageMaker_LockItem(self, in_outline_pix);
		ok = THTMLPageMaker_NotifyCreateMEDIAElement(self, in_outline_pix, box);
		THTMLPageMaker_UnlockItem(self, in_outline_pix);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	}
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
		/* Does not support other elements */
		return SLIM_E_NOTSUPPORTED;
	}
}

void
THTMLPageMaker_NotifyWakeupPageStandBy(TPageMaker *in_self, slim_pix in_outline_pix)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	THTMLBox *box;

	box = THTMLPageMaker_LocateItem(self, in_outline_pix);
	SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box) == SLIM_TOKEN_HTEL_object);
	SLIM_ASSERT(box->uObjectElement.fObjectType == SLIM_TKID_HTEL_object);
	SLIM_ASSERT(box->uObjectElement.u.fPageStandBy != slim_pix_nil);
	SLIM_ASSERT(box->uObjectElement.fInPageStandBy);
	box->uObjectElement.fInPageStandBy = slim_false;
	THTMLPageMaker_UnlocateItem(self, in_outline_pix);
}

#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_int
THTMLPageMaker_SetStyleSheetDisabled(TPageMaker *in_self, slim_pix in_page_style_pix, slim_bool in_disabled)
{
	TPageDepot *depot;

	depot = TPageMaker_PageDepot(in_self);
	if (!TPageDepot_SetDisabledPageStyle(depot, in_page_style_pix, in_disabled))
		return SLIM_E_OK;
	return TPageMaker_RequestRePagemake(in_self, slim_pix_nil, SLIM_REPAGEMAKE_FLAG_CHANGEDCSS);
}
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

#ifdef SLIM_CONFIG_DEBUG
static void
THTMLPageMaker_DebugDumpNode(THTMLPageMaker *self, slim_pix in_pix)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TOutlineItem *outline_item;
	slim_split_ss ss;

	outline_item = TPageOutline_LockItem(outline, in_pix);
	switch(outline_item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ROOT:
		SLIM_DPW(("[Root %x] ", in_pix));
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
		SLIM_DPW(("[Text %x] ", in_pix));
		break;
	case SLIM_OUTLINE_TYPEID_COMMENT:
		SLIM_DPW(("[Comment %x] ", in_pix));
		break;
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		SLIM_DPW(("[CDATASection %x]", in_pix));
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		if (TOutlineItem_IsHTMLElement(outline_item)) {
			TOutlineItem_GetHTMLElementInfoX(outline_item, &ss);
			SLIM_DPW(("[HTMLElement %x %s] ", in_pix, ss.s));
		} else {
			SLIM_DPW(("[Element %x] ", in_pix));
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
		SLIM_DPW(("[PI %x] ", in_pix));
		break;
	default:
		SLIM_DPW(("[Node %x] ", in_pix));
		break;
	}
	TPageOutline_UnlockItem(outline, in_pix);
}

void
THTMLPageMaker_DebugDumpMutateManager(THTMLPageMaker *self)
{
	THTMLMutateManager *manager = &self->fManager;
	slim_char *type;
	THTMLMutateState *item;
	slim_pix pix;

	SLIM_DP(("---- MutateManager ----"));

	pix = THTMLMutateManager_FirstChild(manager, THTMLMutateManager_Root(manager));
	while(pix) {
		item = THTMLMutateManager_LockItem(manager, pix);
		switch(item->fType) {
		case SLIM_HTMLMUTATE_INSERT: type = SLIM_T("insert"); break;
		case SLIM_HTMLMUTATE_REPLACE: type = SLIM_T("replace"); break;
		case SLIM_HTMLMUTATE_REPLACE_ELEMENT: type = SLIM_T("replace element"); break;
		case SLIM_HTMLMUTATE_REMOVE: type = SLIM_T("remove"); break;
		case SLIM_HTMLMUTATE_STYLE: type = SLIM_T("style"); break;
		default: type = SLIM_T("???"); break;
		}
		SLIM_DPW(("%s: ", type));
		if (item->fParentPix) {
			SLIM_DPW(("Parent "));
			THTMLPageMaker_DebugDumpNode(self, item->fParentPix);
		}
		if (item->fBeforeThis) {
			SLIM_DPW(("BeforeThis "));
			THTMLPageMaker_DebugDumpNode(self, item->fBeforeThis);
		}
		if (item->fPartialRootPix) {
			SLIM_DPW(("PartialRoot "));
			THTMLPageMaker_DebugDumpNode(self, item->fPartialRootPix);
		}
		if (item->fChildStartPix) {
			SLIM_DPW(("ChildStart "));
			THTMLPageMaker_DebugDumpNode(self, item->fChildStartPix);
		}
		if (item->fChildEndPix) {
			SLIM_DPW(("ChildEnd "));
			THTMLPageMaker_DebugDumpNode(self, item->fChildEndPix);
		}
		if (item->fOldStartPix) {
			SLIM_DPW(("OldStart "));
			THTMLPageMaker_DebugDumpNode(self, item->fOldStartPix);
		}
		if (item->fOldEndPix) {
			SLIM_DPW(("OldEnd "));
			THTMLPageMaker_DebugDumpNode(self, item->fOldEndPix);
		}
		if (item->fOriginalRootPix) {
			SLIM_DPW(("OriginalRoot "));
			THTMLPageMaker_DebugDumpNode(self, item->fOriginalRootPix);
		}
		if (item->fTargetRootPix) {
			SLIM_DPW(("TargetRoot "));
			THTMLPageMaker_DebugDumpNode(self, item->fTargetRootPix);
		}
		SLIM_DP(("requester = %x", item->fRequester));
		THTMLMutateManager_UnlockItem(manager, pix);
		pix = THTMLMutateManager_NextItem(manager, pix);
	}
}
#endif


#ifdef STB_PATCHES_182
static void 
THTMLPageMaker_NotifyIfVisible(TPageMaker *self,slim_pix in_element_pix, TCSSPropInfo *in_prop ,slim_char* in_val,slim_int in_val_len)
{
	if ( slim_pix_nil != in_element_pix)
	{
		slim_bool bUpdate = slim_false;
		switch(in_prop->fBase.fID)
		{
		case SLIM_TKID_CSSP_display:
			if (slim_strncmp(SLIM_T("none"),in_val,in_val_len))
				bUpdate = slim_true;
			break;
		case SLIM_TKID_CSSP_visibility:
			if (!slim_strncmp(SLIM_T("visible"),in_val,in_val_len))
				bUpdate = slim_true;
			break;
		default:
			break;
		}
		if (bUpdate)
		{
			TEditorItem *element = slim_nil;
			slim_pix element_pix = slim_nil, pix = slim_nil;
			TTreeTraverse trav;
			slim_int dir;
			
			element_pix = TPageEditor_FirstChild(self->fPageEditor,in_element_pix);
			if (slim_nil != element_pix)
			{
				do
				{
					TPageEditorTraverse_Initialize(&trav, element_pix, SLIM_DOWN);
					TPageEditorTraverse_Next(&trav,&self->fPageEditor->fTree.fBase, &pix, &dir);
					for(;;)
					{
						if (TPageEditorTraverse_Visited(&trav, element_pix, SLIM_UP))
							break;
						
						TPageEditorTraverse_Next(&trav, &self->fPageEditor->fTree.fBase, &pix, &dir);
						element = TPageEditor_LocateItem(self->fPageEditor, pix);
						if (SLIM_EDITOR_TYPEID_ELEMENT == element->uObject.fType->fID)
							element->uElement.fElementFlag |= SLIM_EDITOR_ELEM_FLAG_BECOME_VISIBLE;
						TPageEditor_UnlocateItem(self->fPageEditor, pix);
					}
					
				}while(slim_nil != (element_pix = TPageEditor_NextItem(self->fPageEditor,element_pix)));
			}
		}
	}
}
#endif /*STB_PATCHES_182*/
