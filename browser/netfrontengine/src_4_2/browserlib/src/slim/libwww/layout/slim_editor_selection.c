/*
	slim_editor_selection.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* caret */

static slim_pix
TPageEditor_BoxToElementX(TPageEditor *self, slim_pix in_element_pix, slim_int in_typeid, slim_pix in_box_pix)
{
	TPageEditorTraverse trav;
	TEditorItem *item;
	slim_pix pix;
	slim_int dir;

	pix = TPageEditor_FirstChild(self, in_element_pix);
	while(pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		/* uElement.fBox and uTextNode.fBox are same alignment */
		if (item->uObject.fType->fID == in_typeid && item->uElement.fBox == in_box_pix) {
			TPageEditor_UnlocateItem(self, pix);
			return pix;
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_NextItem(self, pix);
	}
	/*
		Because tbody and trow doesn't have a inline_pix,
		text and br in tbody and trow may have a inline_pix of a ancestor element.
	*/
	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;){
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == in_typeid && item->uElement.fBox == in_box_pix) {
				/* uElement.fBox and uTextNode.fBox are same alignment */
				TPageEditor_UnlocateItem(self, pix);
				return pix;
			} else if ((item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT)) {
				switch(item->uElement.fBindType) {
				case SLIM_EDITOR_BIND_TBODY:
				case SLIM_EDITOR_BIND_TROW:
				case SLIM_EDITOR_BIND_LINEBREAK:
					break;
				default:
					TPageEditorTraverse_SkipDescendants(&trav);
					break;
				}
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}
	return slim_pix_nil;
}

slim_pix
TPageEditor_BoxToElement(TPageEditor *self, slim_pix in_box_pix)
{
	TEditorItem *item;
	TEditorItem_Inline *inline_item;
	slim_pix pix, element_pix;

	item = TPageEditor_LocateItem(self, in_box_pix);
	switch(item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TEXT:
	case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
		inline_item = TPageEditor_LocateItem(self, item->uTextBase.fInline);
		element_pix = inline_item->fElement;
		TPageEditor_UnlocateItem(self, item->uTextBase.fInline);
		pix = TPageEditor_BoxToElementX(self, element_pix, SLIM_EDITOR_TYPEID_TEXTNODE, in_box_pix);
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		pix = TPageEditor_AncestorElementOfAnonBox(self, in_box_pix);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_PROGRESS:
		inline_item = TPageEditor_LocateItem(self, item->uReplaced.fInline);
		pix = inline_item->fElement;
		TPageEditor_UnlocateItem(self, item->uReplaced.fInline);
		break;
	case SLIM_EDITOR_TYPEID_LINEBREAK:
		inline_item = TPageEditor_LocateItem(self, item->uLineBreak.fInline);
		element_pix = inline_item->fElement;
		TPageEditor_UnlocateItem(self, item->uLineBreak.fInline);
		pix = TPageEditor_BoxToElementX(self, element_pix, SLIM_EDITOR_TYPEID_ELEMENT, in_box_pix);
		break;
	default:
		pix = slim_pix_nil;
		break;
	}
	TPageEditor_UnlocateItem(self, in_box_pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	return pix;
}

void
TPageEditor_CaretPosToElementPos(TPageEditor *self, TEditorCaretPos *in_pos, TEditorElementPos *out_pos)
{
	TEditorItem *item;
	slim_pix pix;

	if (!TEditorCaretPos_IsValid(in_pos)) {
		TEditorElementPos_Initialize(out_pos);
		return;
	}
	pix = TPageEditor_BoxToElement(self, in_pos->fPix);
	item = TPageEditor_LocateItem(self, pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
		out_pos->fPix = pix;
		out_pos->fDir = (in_pos->fOffset == 0) ? SLIM_DOWN : SLIM_UP;
		out_pos->fOffset = 0;
	} else {
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
		out_pos->fPix = pix;
		out_pos->fDir = SLIM_DOWN;
		out_pos->fOffset = in_pos->fOffset;
	}
	TPageEditor_UnlocateItem(self, pix);
}

void
TPageEditor_ElementPosToCaretPos(TPageEditor *self, TEditorElementPos *in_pos, TEditorCaretPos *out_pos)
{
	TEditorItem *item, *item2;
	slim_pix box_pix;

	if (!TEditorElementPos_IsValid(in_pos)) {
		TEditorCaretPos_Initialize(out_pos);
		return;
	}
	item = TPageEditor_LocateItem(self, in_pos->fPix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
		box_pix = item->uElement.fBox;
		item2 = TPageEditor_LocateItem(self, box_pix);
		if (item2->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE) {
			out_pos->fPix = item2->uInline.fParagraphItem;
		} else {
			SLIM_ASSERT(item2->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK ||
				item2->uObject.fType->fID == SLIM_EDITOR_TYPEID_LINEBREAK);
			out_pos->fPix = box_pix;
		}
		TPageEditor_UnlocateItem(self, box_pix);
		out_pos->fOffset = (in_pos->fDir == SLIM_DOWN) ? 0 : 1;
	} else {
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
		out_pos->fPix = item->uTextNode.fBox;
		out_pos->fOffset = in_pos->fOffset;
		SLIM_ASSERT(in_pos->fDir == SLIM_DOWN);
	}
	TPageEditor_UnlocateItem(self, in_pos->fPix);
}

slim_int
TPageEditor_CmpElementPos(TPageEditor *self, TEditorElementPos *in_pos1, TEditorElementPos *in_pos2)
{
	slim_int cmp;

	cmp = TPageEditor_NodeCmp(self, in_pos1->fPix, in_pos1->fDir, in_pos2->fPix, in_pos2->fDir);
	if (cmp == SLIM_NODE_CMP_EQUAL) {
		if (in_pos1->fOffset <= in_pos2->fOffset)
			cmp = SLIM_NODE_CMP_PRECEDING;
		else
			cmp = SLIM_NODE_CMP_FOLLOWING;
	}
	SLIM_ASSERT(cmp != SLIM_NODE_CMP_DIFFERENT_TREE);
	return cmp;
}

static void
TPageEditor_ScrollToCaretPos(TPageEditor *self, TEditorCaretPos *in_head_pos, TEditorCaretPos *in_tail_pos)
{
	slim_int fragoff, fraglen, charset, head_caret, tail_caret, w, x, y, fragoff_ol, fraglen_ol;
	slim_char *outline_content, *content;
	TI18NCharLenInfo chlen_info;
	slim_pix page_font_pix, head_pix, tail_pix;
	slim_pix text_pix, text_frag_pix, head_frag_pix, tail_frag_pix;
	slim_pix para_pix, line_root_pix, line_pix, end_item_pix;
	TEditorItem *text_frag, *item;
	TEditorStyle_InlineEx *style_ex;
	TPageFont *page_font;
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageOutline *outline = TPageEditor_PageOutline(self);
	TRect fragment_rect, content_rect, target_rect;
	TBrowserPane *pane;
	slim_bool is_done = slim_false;
	slim_char *editor_content;
	SLIM_D(slim_int cmp);

	if (!outline)
		return;
	if (!TEditorCaretPos_IsValid(in_head_pos))
		return;
	if (!TEditorCaretPos_IsValid(in_tail_pos))
		return;
	if (!TPageEditor_IsItemTypeID_Text(self, in_head_pos->fPix))
		return;
	if (!TPageEditor_IsItemTypeID_Text(self, in_tail_pos->fPix))
		return;

	SLIM_D(cmp = TPageEditor_NodeCmp(self, in_head_pos->fPix, SLIM_DOWN, in_tail_pos->fPix, SLIM_DOWN));
	SLIM_ASSERT((cmp == SLIM_NODE_CMP_PRECEDING) || (cmp == SLIM_NODE_CMP_EQUAL));

	/* TEditor_CaretPos::fPix points TEditorItem_Text */
	head_pix = in_head_pos->fPix;  head_caret = in_head_pos->fOffset;
	tail_pix = in_tail_pos->fPix;  tail_caret = in_tail_pos->fOffset;

	/* get pix of the last formatted item in paragraph */
	para_pix = TPageEditor_ParentItem(self, head_pix);
	SLIM_ASSERT(para_pix != slim_pix_nil);
	item = TPageEditor_LocateItem(self, para_pix);
	line_root_pix = item->uParagraph.fLineList;
	TPageEditor_UnlocateItem(self, para_pix);
	line_pix = TPageEditor_LastChild(self, line_root_pix);
	if (line_pix == slim_pix_nil) {
		return;
	}
	item = TPageEditor_LocateItem(self, line_pix);
	end_item_pix = item->uLine.fEndItem;
	TPageEditor_UnlocateItem(self, line_pix);
	if (end_item_pix == slim_pix_nil) {
		return;
	}

	/* detect target rect */
	outline_content = TPageOutline_LockContentString(outline, 0);
	charset = TPageOutline_ContentStringCharSet(outline);
	TI18NCharLenInfo_Init(&chlen_info, charset);
	editor_content = TPageEditor_LockContentString(self, 0);

	TRect_SetXYWH(&target_rect, 0, 0, 0, 0);
	head_frag_pix = tail_frag_pix = slim_pix_nil;

	text_pix = head_pix;
	while (text_pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, text_pix);
		if ((item->uObject.fType->fID != SLIM_EDITOR_TYPEID_TEXT)
			&& (item->uObject.fType->fID != SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT)) {
			TPageEditor_UnlocateItem(self, text_pix);
			if (text_pix == end_item_pix)
				break;
			text_pix = TPageEditor_NextItem(self, text_pix);
			continue;
		}
		style_ex = TPageEditor_LocateInlineStyleEx(self, item->uText.fInline);
		page_font_pix = style_ex->fPageFont;
		TPageEditor_UnlocateInlineStyleEx(self, item->uText.fInline);
		TPageEditor_UnlocateItem(self, text_pix);
		if (page_font_pix == slim_pix_nil) {
			page_font_pix = TPageDepot_DefaultPageFont(depot);
		}
		page_font = TPageDepot_LockItem(depot, page_font_pix);

		text_frag_pix = TPageEditor_FirstChild(self, text_pix);
		while (text_frag_pix != slim_pix_nil && !is_done) {
			text_frag = TPageEditor_LocateItem(self, text_frag_pix);
			if ((text_frag->uObject.fType->fID != SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
				&& (text_frag->uObject.fType->fID != SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
				/* SearchText() searchs inside TextNode. And it can steps over between TextNode. */
				/* Therefore, only check TextFragment and TextFragment_Editor */
				TPageEditor_UnlocateItem(self, text_frag_pix);
				goto next_fragment;
			}
			if (text_frag->uTextFragmentBase.fY == SLIM_INT_MIN) {
				/* Skip un-formatted TextFragment. */
				TPageEditor_UnlocateItem(self, text_frag_pix);
				goto next_fragment;
			}
			TRect_SetXYWH(&fragment_rect, text_frag->uTextFragmentBase.fX, text_frag->uTextFragmentBase.fY,
						  text_frag->uTextFragmentBase.fWidth, text_frag->uTextFragmentBase.fHeight);

			fragoff = text_frag->uTextFragmentBase.fText.off;
			fraglen = text_frag->uTextFragmentBase.fText.len;
			if (text_frag->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
				fragoff_ol = text_frag->uTextFragment_Editor.fOutlineText.off;
				fraglen_ol = text_frag->uTextFragment_Editor.fOutlineText.len;
				content = editor_content;
			} else {
				fragoff_ol = fragoff;
				fraglen_ol = fraglen;
				content = outline_content;
			}
			TPageEditor_UnlocateItem(self, text_frag_pix);

			/* head_pos */
			if ((text_pix == head_pix) && (head_frag_pix == slim_pix_nil)) {
				if (fragoff_ol <= head_caret && head_caret <= fragoff_ol + fraglen_ol) {
					head_frag_pix = text_frag_pix;
					w = TPageDepot_GetCharsWidth(depot, page_font, content + fragoff,
												 head_caret - fragoff_ol, charset, &chlen_info);
					TRect_InsetEdges(&fragment_rect, 0, 0, 0, w);
					TRect_UnionRect(&target_rect, &fragment_rect, &target_rect);
				}
			}
			/* tail_pos */
			if ((text_pix == tail_pix) && (tail_frag_pix == slim_pix_nil)) {
				if (fragoff_ol <= tail_caret && tail_caret <= fragoff_ol + fraglen_ol) {
					tail_frag_pix = text_frag_pix;
					w = TPageDepot_GetCharsWidth(depot, page_font, content + tail_caret,
												 fragoff_ol + fraglen - tail_caret, charset, &chlen_info);
					TRect_InsetEdges(&fragment_rect, 0, w, 0, 0);
					if (tail_frag_pix == head_frag_pix) {
						TRect_IntersectRect(&target_rect, &fragment_rect, &target_rect);
					} else {
						TRect_UnionRect(&target_rect, &fragment_rect, &target_rect);
					}
				}
			}
			if (head_frag_pix != slim_pix_nil) {
				if (tail_frag_pix == slim_pix_nil) {
					/* TextFragment : in between head and tail */
					TRect_UnionRect(&target_rect, &fragment_rect, &target_rect);
				} else {
					/* Detected head and tail */
					is_done = slim_true;
				}
			}
		next_fragment:
			if (text_frag_pix == end_item_pix) {
				is_done = slim_true;
			}
			text_frag_pix = TPageEditor_NextItem(self, text_frag_pix);
		}
		TPageDepot_UnlockItem(depot, page_font_pix);
		if (is_done)
			break;
		if (text_pix == end_item_pix)
			break;
		text_pix = TPageEditor_NextItem(self, text_pix);
	}

	TPageOutline_UnlockContentString(outline);
	TPageEditor_UnlockContentString(self);

	if (TRect_IsEmpty(&target_rect))
		return;
	TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, head_pix),
								&target_rect.fX, &target_rect.fY);

	/* scroll */
	pane = self->fPane;
	while (pane != slim_nil) {
		if (!TBrowserPane_IsStarted(pane) || pane->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
			break;
		}
		TPageLayout_ContentRect(&pane->fPageLayout, &content_rect);
		content_rect.fX = pane->fPageLayout.fDisplayLeft;
		content_rect.fY = pane->fPageLayout.fDisplayTop;
		if (!TRect_IsRectIn(&content_rect, &target_rect)) {
			x = target_rect.fX;
			if (target_rect.fWidth < content_rect.fWidth) {
				x += (target_rect.fWidth / 2) - (content_rect.fWidth / 2);
			}

			y = target_rect.fY;
			if (target_rect.fHeight < content_rect.fHeight) {
				y += (target_rect.fHeight / 2) - (content_rect.fHeight / 2);
			}

			TPageLayout_ScrollTo(&pane->fPageLayout, x, y);

			/* clip target_rect by content_rect */
			if (target_rect.fWidth > content_rect.fWidth) {
				target_rect.fX = pane->fPageLayout.fDisplayLeft;
				target_rect.fWidth = content_rect.fWidth;
			}
			if (target_rect.fHeight > content_rect.fHeight) {
				target_rect.fY = pane->fPageLayout.fDisplayTop;
				target_rect.fHeight = content_rect.fHeight;
			}
		}
		TRect_Offset(&target_rect, -pane->fPageLayout.fDisplayLeft, -pane->fPageLayout.fDisplayTop);
		if (!TBrowserPane_TransCoordToParentPane(pane, &target_rect)) {
			break;
		}
		if (pane->fBrowserWindow->fSelectedPane == pane) {
			break;
		}
		if (pane->fParent != slim_nil) {
			TRect_Offset(&target_rect, pane->fParent->fPageLayout.fDisplayLeft,
						 pane->fParent->fPageLayout.fDisplayTop);
		}
		pane = pane->fParent;
	}
}

void
TPageEditor_ChangeSelection(TPageEditor *self, TEditorSelection *in_new_sel, slim_bool in_immed_reflect)
{
	TRect r;
	slim_bool empty;

	if (TEditorSelection_Equals(&self->fCurrentSelection, in_new_sel))
		return;
	empty = TEditorSelection_IsEmpty(&self->fCurrentSelection) &&
		TEditorSelection_IsEmpty(in_new_sel);
	self->fCurrentSelection = *in_new_sel;
	if (empty)
		return;
	if (in_immed_reflect){
		TRect_SetXYWH(&r, 0, 0,
			TPageLayout_ContentWidth(TPageEditor_PageLayout(self)),
			TPageLayout_ContentHeight(TPageEditor_PageLayout(self)));
		TBrowserPane_AWSInvalRect(self->fPane, &r);
		TBrowserPane_AWSUpdatePane(self->fPane);
		/* Ugh!: should calc minimal rect */
	}
}

void
TPageEditor_SelectNone(TPageEditor *self, slim_bool in_immed_reflect)
{
	TEditorSelection sel;
	
	TEditorSelection_MakeNone(&sel);
	TPageEditor_ChangeSelection(self, &sel, in_immed_reflect);
}

void
TPageEditor_SelectAll(TPageEditor *self, slim_bool in_immed_reflect)
{
	TEditorSelection sel;
	
	if (self->fElementRoot != slim_pix_nil) {
		sel.fHead.fPix = self->fElementRoot;
		sel.fHead.fOffset = 0;
		sel.fHead.fDir = SLIM_DOWN;
		sel.fTail.fPix = self->fElementRoot;
		sel.fTail.fOffset = 0;
		sel.fTail.fDir = SLIM_UP;
		TPageEditor_ChangeSelection(self, &sel, in_immed_reflect);
	}
}

void
TPageEditor_ClearTextSelection(TPageEditor *self)
{
	TEditorSelection sel;

	if (TEditorSelection_IsEmpty(&self->fCurrentSelection))
		return;

	TEditorSelection_Head(&self->fCurrentSelection, &sel.fHead);
	TEditorSelection_Head(&self->fCurrentSelection, &sel.fTail);
	TPageEditor_ChangeSelection(self, &sel, slim_true);
}

slim_int
TPageEditor_CalcTextFragEditorOffset(TPageEditor *self, slim_pix in_frag_pix, slim_int in_offset_o)
{
	slim_int frag_off_e, frag_off_o, frag_len_o;
	slim_int src_bytes, dst_bytes, charset, transform_style;
	TEditorItem_Text *text;
	TPageOutline *outline;
	slim_pix text_pix, inline_pix;
	slim_bool to_upper = slim_false, need_transform;
	slim_char *str;
	slim_offlen offlen_o, offlen_e;

	SLIM_ASSERT(in_frag_pix != slim_pix_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_frag_pix) == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);

	TPageEditor_CalcCombinedTextFragOffLen(self, in_frag_pix, &offlen_o, &offlen_e);
	frag_off_e = offlen_e.off;
	frag_off_o = offlen_o.off;
	frag_len_o = offlen_o.len;

	if (frag_off_o == in_offset_o) {
		return frag_off_e;
	}
	if ((in_offset_o < frag_off_o) || (frag_off_o + frag_len_o < in_offset_o)) {
		SLIM_ASSERT(slim_false);
		return frag_off_e;
	}

	text_pix = TPageEditor_ParentItem(self, in_frag_pix);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	text = TPageEditor_LocateItem(self, text_pix);
	inline_pix = text->fInline;
	TPageEditor_UnlocateItem(self, text_pix);

	SLIM_ASSERT(inline_pix != slim_pix_nil);
	transform_style = TPageEditor_TextTransformStyle(self, inline_pix);
	src_bytes = dst_bytes = in_offset_o - frag_off_o;
	need_transform = slim_true;
	switch (transform_style) {
	case SLIM_STYLE_ENUM_LOWERCASE:
		to_upper = slim_false;
		break;
	case SLIM_STYLE_ENUM_UPPERCASE:
	case SLIM_STYLE_ENUM_CAPITALIZE:
		to_upper = slim_true;
		break;
	default:
		need_transform = slim_false;
	}
	if (need_transform) {
		outline = TPageEditor_PageOutline(self);
		str = TPageOutline_LockContentString(outline, frag_off_o);
		charset = TPageOutline_ContentStringCharSet(outline);
		dst_bytes = CharSet_ChangeCase(str, src_bytes, slim_nil, charset, to_upper);
		TPageEditor_UnlockContentString(outline);
	}
	return frag_off_e + dst_bytes;
}

static slim_int
PageEditor_TextLengthBeforeCaseConvert(slim_char *in_src_str, slim_int in_src_length, slim_int in_charset,
						 slim_bool to_upper, slim_int in_cased_length)
{
	/*
	  Calculate sub-string length of "in_src_str" that changes to "in_cased_length"
	  after case conversion by "to_upper".
	 */
	slim_int dst_bytes, src_bytes, src_length, dst_length;
	TI18NCharLenInfo chlen_info;
	slim_char *src_str;
	slim_bool is_special_casing = slim_false;

	SLIM_ASSERT(in_src_length > 0);
	if (in_cased_length <= 0)
		return 0;

	dst_length = 0;
	src_str = in_src_str;
	src_length = in_src_length;
	TI18NCharLenInfo_Init(&chlen_info, in_charset);

	while (dst_length < in_cased_length && src_length > 0) {
		src_bytes = slim_i18n_fastcharlen(src_str, src_length, &chlen_info);
		if (src_bytes == 0)
			break;
		src_bytes = SLIM_ABS(src_bytes);
		is_special_casing = slim_i18n_is_special_casing(src_str, src_bytes, in_charset, to_upper);
		if (is_special_casing) {
			/* src_bytes : converted character length of {upper, lower} case. */
			dst_bytes = CharSet_ChangeCase(src_str, src_bytes, slim_nil, in_charset, to_upper);
		} else {
			/* same length */
			dst_bytes = src_bytes;
		}
		SLIM_ASSERT(dst_bytes > 0);
		dst_length += dst_bytes;
		src_str += src_bytes;
		src_length -= src_bytes;
	}
	return (src_str - in_src_str);
}

slim_int
TPageEditor_CalcTextFragOutlineOffset(TPageEditor *self, slim_pix in_frag_pix, slim_int in_offset_e)
{
	slim_int charset, target_offset_o, target_length, transform_style;
	slim_int frag_off_e, frag_len_e, frag_off_o, frag_len_o;
	TPageOutline *outline;
	slim_pix text_pix, inline_pix;
	TEditorItem_TextBase *text;
	slim_char *target_str;
	slim_bool to_upper;
	slim_offlen offlen_o, offlen_e;

	SLIM_ASSERT(in_frag_pix != slim_pix_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_frag_pix) == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);

	TPageEditor_CalcCombinedTextFragOffLen(self, in_frag_pix, &offlen_o, &offlen_e);
	frag_off_e = offlen_e.off;
	frag_len_e = offlen_e.len;
	frag_off_o = offlen_o.off;
	frag_len_o = offlen_o.len;

	if (frag_off_e == in_offset_e) {
		return frag_off_o;
	}
	text_pix = TPageEditor_ParentItem(self, in_frag_pix);
	SLIM_ASSERT(text_pix != slim_pix_nil);
	text = TPageEditor_LocateItem(self, text_pix);
	inline_pix = text->fInline;
	TPageEditor_UnlocateItem(self, text_pix);
	SLIM_ASSERT(inline_pix != slim_pix_nil);

	transform_style = TPageEditor_TextTransformStyle(self, inline_pix);
	switch (transform_style) {
	case SLIM_STYLE_ENUM_LOWERCASE:
		to_upper = slim_false;
		break;
	case SLIM_STYLE_ENUM_UPPERCASE:
	case SLIM_STYLE_ENUM_CAPITALIZE:
		to_upper = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		to_upper = slim_false; /* for safety */
	}

	target_offset_o = frag_off_o;
	SLIM_ASSERT(frag_off_e != in_offset_e);
	outline = TPageEditor_PageOutline(self);
	charset = TPageOutline_ContentStringCharSet(outline);
	/* in_offset_e indicates EditorContentString offset, convert it to OutlineContentString offset */
	SLIM_ASSERT((frag_off_e <= in_offset_e) && (in_offset_e <= frag_off_e + frag_len_e));
	target_str = TPageOutline_LocateContentString(outline, frag_off_o);
	target_length = PageEditor_TextLengthBeforeCaseConvert(target_str, frag_len_o, charset, to_upper,
														   in_offset_e - frag_off_e);
	target_offset_o += target_length;
	TPageOutline_UnlocateContentString(outline);

	return target_offset_o;
}

static slim_bool
TPageEditor_FindHeadElementPosByRect(TPageEditor *self, TRect *in_rect, TEditorElementPos *out_head)
{
	TTreeTraverse trav;
	slim_pix pix, para_pix, text_pix, inline_pix, text_frag_pix, cache_pix;
	slim_int dir, dx, dy, offset;
	TRect r;
	TEditorItem *item, *item_text;
	TEditorItem_TextFragmentBase *text_frag;
	slim_bool frag_contstr_editor;

	TEditorElementPos_Initialize(out_head);
	cache_pix = slim_pix_nil; dx = dy = 0;
	TTreeTraverse_Initialize(&trav, self->fElementRoot, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, self->fElementRoot, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LockItem(self, pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTNODE:
				text_pix = item->uTextNode.fBox;
				if (text_pix == slim_pix_nil)
					break;
				para_pix = TPageEditor_ParentItem(self, text_pix);
				if (cache_pix != para_pix) {
					dx = -self->fPageLayout->fDisplayLeft; dy = -self->fPageLayout->fDisplayTop;
					TPageEditor_TransCoordToDoc(self, para_pix, &dx, &dy);
					cache_pix = para_pix;
				}
				text_frag_pix = TPageEditor_FirstChild(self, text_pix);
				item_text = TPageEditor_LocateItem(self, text_pix);
				inline_pix = item_text->uTextBase.fInline;
				TPageEditor_UnlocateItem(self, text_pix);
				while(text_frag_pix != slim_pix_nil) {
					text_frag = TPageEditor_LockItem(self, text_frag_pix);
					if ((text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT
						|| text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)
						&& text_frag->fY != SLIM_INT_MIN) {
						frag_contstr_editor = (text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);
						TRect_SetXYWH(&r, text_frag->fX, text_frag->fY, text_frag->fWidth, text_frag->fHeight);
						TRect_Offset(&r, dx, dy);
						if (TRect_IntersectRect(&r, in_rect, slim_nil)) {
							out_head->fPix = pix;
							out_head->fDir = SLIM_DOWN;
							offset = TPageEditor_GetTextFragmentOffsetAtX(self, inline_pix, in_rect->fX, text_frag, r.fX);
							if (offset == -1) {
								if (text_frag->fText.len == 0) {
									goto search_next_node;
								}
								offset = text_frag->fText.off;
							}
							if (frag_contstr_editor) {
								offset = TPageEditor_CalcTextFragOutlineOffset(self, text_frag_pix, offset);
							}
							out_head->fOffset = offset;
							TPageEditor_UnlockItem(self, text_frag_pix);
							TPageEditor_UnlockItem(self, pix);
							return slim_true;
						}
					}
search_next_node:
					TPageEditor_UnlockItem(self, text_frag_pix);
					text_frag_pix = TPageEditor_NextItem(self, text_frag_pix);
				}
				break;
			}
			TPageEditor_UnlockItem(self, pix);
		}
	}
	return slim_false;
}

static slim_bool
TPageEditor_FindTailElementPosByRect(TPageEditor *self, TRect *in_rect, TEditorElementPos *in_head, TEditorElementPos *out_tail)
{
	TTreeTraverse trav;
	slim_pix pix, para_pix, text_pix, inline_pix, text_frag_pix, cache_pix;
	slim_int dir, dx, dy, offset;
	TRect r;
	TEditorItem *item, *item_text;
	TEditorItem_TextFragmentBase *text_frag;
	slim_bool frag_contstr_editor;

	TEditorElementPos_Initialize(out_tail);
	cache_pix = slim_pix_nil; dx = dy = 0;
	TTreeTraverse_Initialize(&trav, self->fElementRoot, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_head->fPix, SLIM_UP))
			break;
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LockItem(self, pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_TEXTNODE:
				text_pix = item->uTextNode.fBox;
				if (text_pix == slim_pix_nil)
					break;
				para_pix = TPageEditor_ParentItem(self, text_pix);
				if (cache_pix != para_pix) {
					dx = -self->fPageLayout->fDisplayLeft; dy = -self->fPageLayout->fDisplayTop;
					TPageEditor_TransCoordToDoc(self, para_pix, &dx, &dy);
					cache_pix = para_pix;
				}
				text_frag_pix = TPageEditor_LastChild(self, text_pix);
				item_text = TPageEditor_LocateItem(self, text_pix);
				inline_pix = item_text->uText.fInline;
				TPageEditor_UnlocateItem(self, text_pix);
				while(text_frag_pix != slim_pix_nil) {
					text_frag = TPageEditor_LockItem(self, text_frag_pix);
					if ((text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT
						 || text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)
						&& text_frag->fY != SLIM_INT_MIN) {
						frag_contstr_editor = (text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);
						TRect_SetXYWH(&r, text_frag->fX, text_frag->fY, text_frag->fWidth, text_frag->fHeight);
						TRect_Offset(&r, dx, dy);
						if (TRect_IntersectRect(&r, in_rect, slim_nil)) {
							out_tail->fPix = pix;
							out_tail->fDir = SLIM_DOWN;
							offset = TPageEditor_GetTextFragmentOffsetAtX(self, inline_pix, in_rect->fX + in_rect->fWidth, text_frag, r.fX);
							if (offset == -1) {
								if (text_frag->fText.len == 0) {
									goto search_prev_node;
								}
								offset = text_frag->fText.off + text_frag->fText.len;
							}
							if (frag_contstr_editor) {
								offset = TPageEditor_CalcTextFragOutlineOffset(self, text_frag_pix, offset);
							}
							out_tail->fOffset = offset;
							TPageEditor_UnlockItem(self, text_frag_pix);
							TPageEditor_UnlockItem(self, pix);
							return slim_true;
						}
					}
search_prev_node:
					TPageEditor_UnlockItem(self, text_frag_pix);
					text_frag_pix = TPageEditor_PrevItem(self, text_frag_pix);
				}
				break;
			}
			TPageEditor_UnlockItem(self, pix);
		}
	}
	return slim_false;
}

void
TPageEditor_SelectByRect(TPageEditor *self, TRect *in_rect, slim_bool in_immed_reflect)
{
	TEditorSelection sel;

	TBrowserWindow_StartTextSelection(self->fPane->fBrowserWindow, self->fPane);
	if (self->fContextRoot == slim_pix_nil || self->fElementRoot == slim_pix_nil)
		return;
	if (!TPageEditor_FindHeadElementPosByRect(self, in_rect, &sel.fHead))
		return;
	if (!TPageEditor_FindTailElementPosByRect(self, in_rect, &sel.fHead, &sel.fTail))
		return;
	TPageEditor_ChangeSelection(self, &sel, in_immed_reflect);
}

void
TPageEditor_StartTextSelection(TPageEditor *self, slim_int in_x, slim_int in_y)
{
	TEditorCaretPos pos;

	TBrowserWindow_StartTextSelection(self->fPane->fBrowserWindow, self->fPane);
	TPageEditor_FindCaretAtXY(self, in_x, in_y, &pos);
	if (TEditorCaretPos_IsValid(&pos)){
		TPageEditor_CaretPosToElementPos(self, &pos, &self->fCurrentSelection.fHead);
		self->fCurrentSelection.fTail = self->fCurrentSelection.fHead;
	}
}

void
TPageEditor_ProceedTextSelection(TPageEditor *self, slim_int in_x, slim_int in_y)
{
	TEditorSelection sel;
	TEditorCaretPos pos;

	TPageEditor_FindCaretAtXY(self, in_x, in_y, &pos);
	if (TEditorCaretPos_IsValid(&pos)) {
		sel = self->fCurrentSelection;
		TPageEditor_CaretPosToElementPos(self, &pos, &sel.fTail);
		TPageEditor_ChangeSelection(self, &sel, slim_true);
	}
}

/* search */

struct TEditorSearchInfo_ {
	TI18NPatternInfo *fPatternInfo;
	TI18NMatchInfo fMatchInfo;
	TEditorElementPos fTraverseStart;
	TEditorElementPos fTraverseEnd;
	slim_pix fMatchStartPix;
	slim_int fMatchStartIndex;
	slim_pix fMatchEndPix;
	slim_int fMatchEndIndex;
};
typedef struct TEditorSearchInfo_ TEditorSearchInfo;

static void
TEditorSearchInfo_Initialize(TEditorSearchInfo *self,
	TI18NPatternInfo *in_pattern_info)
{
	slim_memset(self, 0, sizeof(TEditorSearchInfo));
	self->fPatternInfo = in_pattern_info;
	TI18NMatchInfo_Initialize(&self->fMatchInfo);
}

static void
TPageEditor_FindStartMatchPix(TPageEditor *self, slim_pix in_end_pix, slim_int in_end_index,
	slim_int in_pattern_len, slim_pix *out_start_pix, slim_int *out_start_index)
{
	slim_pix pix;
	slim_int index, rest, text_off, text_len, dir;
	TTreeTraverse trav;
	TEditorItem_TextNode *text_node;

	pix = in_end_pix;
	index = in_end_index;
	rest = in_pattern_len;

	text_node = TPageEditor_LocateItem(self, pix);
	SLIM_ASSERT(text_node->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
	text_len = index - text_node->fText.off;
	TPageEditor_UnlocateItem(self, pix);
	if (rest <= text_len) {
		*out_start_pix = pix;
		*out_start_index = index - rest;
		return;
	}
	rest -= text_len;
	/* if rest is 0, find prev pix. */

	TTreeTraverse_Initialize(&trav, in_end_pix, SLIM_DOWN);
	TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;){
		if (TTreeTraverse_Visited(&trav, self->fElementRoot, SLIM_UP))
			break;
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			text_node = TPageEditor_LocateItem(self, pix);
			if (text_node->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE && text_node->fBox != slim_pix_nil) {
				text_off = text_node->fText.off;
				text_len = text_node->fText.len;
				if (rest <= text_len) {
					TPageEditor_UnlocateItem(self, pix);
					*out_start_pix = pix;
					*out_start_index = text_off + text_len - rest;
					return;
				}
				rest -= text_len;
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}
	SLIM_ASSERT(slim_false);
}

static slim_int
TPageEditor_SearchTextTextNode(TPageEditor *self, TEditorSearchInfo *inout_info, slim_pix in_pix,
	slim_int in_text_off, slim_char *in_text_str, slim_int in_text_len, slim_int in_text_charset)
{
	slim_int err;
	err = TI18NMatchInfo_SearchText(&inout_info->fMatchInfo, inout_info->fPatternInfo, in_text_str, in_text_len, in_text_charset);
	if (err == SLIM_E_OK) {
		inout_info->fMatchEndPix = in_pix;
		inout_info->fMatchEndIndex = in_text_off + inout_info->fMatchInfo.fTextOffset;
		if (inout_info->fMatchInfo.fMatchFlag & SLIM_I18N_MATCH_FLAG_CHECK_EOW)
			return SLIM_E_NOTFOUND;
		TPageEditor_FindStartMatchPix(self, inout_info->fMatchEndPix, inout_info->fMatchEndIndex,
			inout_info->fMatchInfo.fTextLength, &inout_info->fMatchStartPix, &inout_info->fMatchStartIndex);
	}
	return err;
}

static slim_int
TPageEditor_SearchTextDownward(TPageEditor *self, TEditorSearchInfo *inout_info)
{
	TPageOutline *outline = TPageEditor_PageOutline(self);
	slim_pix pix, text_pix;
	slim_int dir, min, max, err;
	TEditorItem *item;
	slim_char *str;
	TTreeTraverse trav;
	slim_int off, len;

	TI18NMatchInfo_ResetOffset(&inout_info->fMatchInfo);

	TTreeTraverse_Initialize(&trav, inout_info->fTraverseStart.fPix, inout_info->fTraverseStart.fDir);
	for (;;){
		if (TTreeTraverse_Visited(&trav, inout_info->fTraverseEnd.fPix, inout_info->fTraverseEnd.fDir))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		switch(item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_ELEMENT:
			switch(item->uElement.fBindType) {
			case SLIM_EDITOR_BIND_INLINE:
				/* <span> and </span> are not boundaries. */
				break;
			default:
				/* Other elements are boundaries. */
				if (inout_info->fMatchInfo.fMatchFlag & SLIM_I18N_MATCH_FLAG_CHECK_EOW) {
					SLIM_ASSERT(inout_info->fMatchInfo.fPatternOffset == inout_info->fPatternInfo->fPatternLen);
					SLIM_ASSERT(inout_info->fMatchEndPix != slim_pix_nil);
					TPageEditor_UnlockItem(self, pix);
					TPageEditor_FindStartMatchPix(self, inout_info->fMatchEndPix, inout_info->fMatchEndIndex,
						inout_info->fMatchInfo.fTextLength, &inout_info->fMatchStartPix, &inout_info->fMatchStartIndex);
					return SLIM_E_OK;
				}
				TI18NMatchInfo_ResetOffset(&inout_info->fMatchInfo);
				break;
			}
			break;
		case SLIM_EDITOR_TYPEID_TEXTNODE:
			if (dir == SLIM_DOWN) {
				text_pix = item->uTextNode.fBox;
				if (text_pix == slim_pix_nil)
					break;
				off = item->uTextNode.fText.off;
				len = item->uTextNode.fText.len;
				min = (pix == inout_info->fTraverseStart.fPix) ? inout_info->fTraverseStart.fOffset : off;
				max = (pix == inout_info->fTraverseEnd.fPix) ? inout_info->fTraverseEnd.fOffset : off + len;
				str = TPageOutline_LockContentString(outline, min);
				err = TPageEditor_SearchTextTextNode(self, inout_info, pix, min, str, max - min, TPageOutline_ContentStringCharSet(outline));
				TPageOutline_UnlockContentString(outline);
				if (err != SLIM_E_NOTFOUND) {
					TPageEditor_UnlockItem(self, pix);
					return err;
				}
			}
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}
	return SLIM_E_NOTFOUND;
}

static slim_int
TPageEditor_SearchTextUpward(TPageEditor *self, TEditorSearchInfo *inout_info)
{
	slim_int err, match_start_index, match_end_index;
	slim_pix match_start_pix, match_end_pix;

	SLIM_PIX_UNINITIALIZE(match_end_pix);
	SLIM_INT_UNINITIALIZE(match_start_index);
	SLIM_INT_UNINITIALIZE(match_end_index);

	match_start_pix = slim_pix_nil;

	inout_info->fMatchInfo.fMatchFlag &= ~SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR;
	for (;;) {
		err = TPageEditor_SearchTextDownward(self, inout_info);
		if (err != SLIM_E_OK)
			break;
		if (inout_info->fMatchEndPix == inout_info->fTraverseEnd.fPix &&
			inout_info->fMatchEndIndex == inout_info->fTraverseEnd.fOffset) {
			err = SLIM_E_NOTFOUND;
			break;
		}
		match_start_pix = inout_info->fMatchStartPix;
		match_start_index = inout_info->fMatchStartIndex;
		match_end_pix = inout_info->fMatchEndPix;
		match_end_index = inout_info->fMatchEndIndex;
		inout_info->fTraverseStart.fPix = inout_info->fMatchStartPix;
		inout_info->fTraverseStart.fDir = SLIM_DOWN;
		inout_info->fTraverseStart.fOffset = inout_info->fMatchStartIndex;
		inout_info->fMatchInfo.fMatchFlag |= SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR;
	}
	if (match_start_pix != slim_pix_nil) {
		inout_info->fMatchStartPix = match_start_pix;
		inout_info->fMatchStartIndex = match_start_index;
		inout_info->fMatchEndPix = match_end_pix;
		inout_info->fMatchEndIndex = match_end_index;
		return SLIM_E_OK;
	}
	return SLIM_E_NOTFOUND;
}

slim_bool
TPageEditor_SearchText(TPageEditor *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag)
{
	TPageOutline *outline;
	TI18NPatternInfo pattern_info;
	TEditorSearchInfo info;
	TEditorItem_TextNode *text_node;
	TEditorSelection sel;
	TEditorCaretPos head, tail;
	slim_int err;
	slim_bool from_beginning;
	slim_int pattern_flag = SLIM_FLAG_NONE;

	if (self->fContextRoot == slim_pix_nil || self->fElementRoot == slim_pix_nil)
		return slim_false;
	outline = TPageEditor_PageOutline(self);
	if (!outline)
		return slim_false;

	if (in_flag & SLIM_BROWSER_TEXTSEARCH_IGNORECASE) {
		pattern_flag |= SLIM_I18N_TEXTSEARCH_IGNORECASE;
	}
	if (in_flag & SLIM_BROWSER_TEXTSEARCH_WORD) {
		pattern_flag |= SLIM_I18N_TEXTSEARCH_WORD;
	}
	if (!TI18NPatternInfo_Initialize(&pattern_info, in_len)) {
		SLIM_TRACE();
		return slim_false;
	}
	TI18NPatternInfo_SetPatternStr(&pattern_info, in_s, in_len, in_charset, pattern_flag);

	TEditorSearchInfo_Initialize(&info, &pattern_info);

	if (!(in_flag & SLIM_BROWSER_TEXTSEARCH_UPWARD)) {
		/* downward */
		from_beginning = (in_flag & SLIM_BROWSER_TEXTSEARCH_HEAD) || !TEditorElementPos_IsValid(&self->fCurrentSelection.fHead);
		if (from_beginning) {
			info.fTraverseStart.fPix = self->fElementRoot;
			info.fTraverseStart.fDir = SLIM_DOWN;
			info.fTraverseStart.fOffset = 0;
			info.fMatchInfo.fMatchFlag &= ~SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR;
		} else {
			TEditorSelection_Head(&self->fCurrentSelection, &info.fTraverseStart);
			info.fMatchInfo.fMatchFlag |= SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR;
		}
		info.fTraverseEnd.fPix = self->fElementRoot;
		info.fTraverseEnd.fDir = SLIM_UP;
		info.fTraverseEnd.fOffset = 0;

		err = TPageEditor_SearchTextDownward(self, &info);
		if ((in_flag & SLIM_BROWSER_TEXTSEARCH_ROUND) && err == SLIM_E_NOTFOUND && !from_beginning) {
			info.fMatchInfo.fMatchFlag &= ~SLIM_I18N_MATCH_FLAG_SKIP_FIRSTCHAR;
			info.fTraverseStart.fPix = self->fElementRoot;
			info.fTraverseStart.fDir = SLIM_DOWN;
			info.fTraverseStart.fOffset = 0;
			info.fTraverseEnd.fPix = self->fElementRoot;
			info.fTraverseEnd.fDir = SLIM_UP;
			info.fTraverseEnd.fOffset = 0;
			err = TPageEditor_SearchTextDownward(self, &info);
		}
	} else {
		/* upward */
		info.fTraverseStart.fPix = self->fElementRoot;
		info.fTraverseStart.fDir = SLIM_DOWN;
		info.fTraverseStart.fOffset = 0;
		from_beginning = (in_flag & SLIM_BROWSER_TEXTSEARCH_TAIL) || !TEditorElementPos_IsValid(&self->fCurrentSelection.fTail);
		if (from_beginning) {
			info.fTraverseEnd.fPix = self->fElementRoot;
			info.fTraverseEnd.fDir = SLIM_UP;
			info.fTraverseEnd.fOffset = 0;
		} else {
			TEditorSelection_Tail(&self->fCurrentSelection, &info.fTraverseEnd);
		}
		err = TPageEditor_SearchTextUpward(self, &info);
		if ((in_flag & SLIM_BROWSER_TEXTSEARCH_ROUND) && err == SLIM_E_NOTFOUND && !from_beginning) {
			info.fTraverseStart.fPix = self->fElementRoot;
			info.fTraverseStart.fDir = SLIM_DOWN;
			info.fTraverseStart.fOffset = 0;
			info.fTraverseEnd.fPix = self->fElementRoot;
			info.fTraverseEnd.fDir = SLIM_UP;
			info.fTraverseEnd.fOffset = 0;
			err = TPageEditor_SearchTextUpward(self, &info);
		}
	}

	if (err == SLIM_E_OK) {
		text_node = TPageEditor_LocateItem(self, info.fMatchStartPix);
		SLIM_ASSERT(text_node->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
		head.fPix = text_node->fBox;
		head.fOffset = info.fMatchStartIndex;
		TPageEditor_UnlocateItem(self, info.fMatchStartPix);
		text_node = TPageEditor_LocateItem(self, info.fMatchEndPix);
		SLIM_ASSERT(text_node->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE);
		tail.fPix = text_node->fBox;
		tail.fOffset = info.fMatchEndIndex;
		TPageEditor_UnlocateItem(self, info.fMatchEndPix);
		TPageEditor_ScrollToCaretPos(self, &head, &tail);
		TPageEditor_CaretPosToElementPos(self, &head, &sel.fHead);
		TPageEditor_CaretPosToElementPos(self, &tail, &sel.fTail);
		TPageEditor_ChangeSelection(self, &sel, slim_true);
	}
	TI18NMatchInfo_Finalize(&info.fMatchInfo);
	TI18NPatternInfo_Finalize(&pattern_info);
	return err == SLIM_E_OK;
}

static slim_int
PageEditor_AppendSSWithLimit(TString in_string, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len,
	slim_int in_charset, slim_int in_limit)
{
	slim_int err, rest;

	rest = in_limit - TStringFormatCookie_CurrentLength(inout_cookie);
	if (rest >= in_len) {
		err = SLIM_E_OK;
	} else {
		in_len = CharSet_ChopString(in_s, rest, in_charset);
		err = SLIM_E_GENERIC;
	}
	if (!TString_FormatSS(in_string, inout_cookie, in_s, in_len))
		return SLIM_E_NOMEM;
	return err;
}

TString
TPageEditor_MakeSelectedString(TPageEditor *self, slim_char *in_eol, slim_int in_len)
{
	TPageOutline *outline = TPageEditor_PageOutline(self);
	TTreeTraverse trav;
	TEditorElementPos head_elem_pos, tail_elem_pos;
	TEditorItem *item;
	TEditorItem_Text *text;
	slim_int cmp, dir, min, max, eol_len, bind_type, err, charset;
	slim_pix pix, text_pix;
	TString string;
	TStringFormatCookie cookie;
	slim_char *content;
	slim_bool text_seen, skip_sp;
	TEditorStyle_InlineEx *style_ex;
	slim_int off, len;

	if (!self->fContextRoot)
		return slim_nil;
	if (!outline)
		return slim_nil;
	if (in_len < 0)
		in_len = SLIM_INT_MAX;
	if (TEditorSelection_IsEmpty(&self->fCurrentSelection))
		return slim_nil;
	cmp = TPageEditor_CmpElementPos(self, &self->fCurrentSelection.fHead, &self->fCurrentSelection.fTail);
	if (cmp == SLIM_NODE_CMP_PRECEDING) {
		TEditorSelection_Head(&self->fCurrentSelection, &head_elem_pos);
		TEditorSelection_Tail(&self->fCurrentSelection, &tail_elem_pos);
	} else if (cmp == SLIM_NODE_CMP_FOLLOWING) {
		TEditorSelection_Tail(&self->fCurrentSelection, &head_elem_pos);
		TEditorSelection_Head(&self->fCurrentSelection, &tail_elem_pos);
	} else {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

	string = String_NewSS(slim_nil, 0);
	if (!string)
		return slim_nil;
	TString_ContinueFormat(string, &cookie, 0);
	content = TPageOutline_LockContentString(outline, 0);

	eol_len = slim_strlen(in_eol);
	text_seen = slim_false;
	charset = TPageOutline_ContentStringCharSet(outline);
	TTreeTraverse_Initialize(&trav, head_elem_pos.fPix, head_elem_pos.fDir);
	for (;;){
		if (TTreeTraverse_Visited(&trav, tail_elem_pos.fPix, tail_elem_pos.fDir))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		switch(item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTNODE:
			if (dir == SLIM_DOWN) {
				text_pix = item->uTextNode.fBox;
				if (text_pix == slim_pix_nil)
					break;
				off = item->uTextNode.fText.off;
				len = item->uTextNode.fText.len;
				text = TPageEditor_LocateItem(self, text_pix);
				min = (pix == head_elem_pos.fPix) ? head_elem_pos.fOffset : off;
				max = (pix == tail_elem_pos.fPix) ? tail_elem_pos.fOffset : off + len;
				skip_sp = (!text_seen && !(text->fType->fVariantFlag & (SLIM_EDITOR_TEXTVARIANT_NBSP | SLIM_EDITOR_TEXTVARIANT_SHY)));
				if (skip_sp) {
					style_ex = TPageEditor_LocateInlineStyleEx(self, text->fInline);
					skip_sp = !(style_ex->fWhiteSpace == SLIM_STYLE_ENUM_PRE);
					TPageEditor_UnlocateInlineStyleEx(self, text->fInline);
				}
				TPageEditor_UnlocateItem(self, text_pix);

				if (skip_sp) {
					while (max > min && slim_isascii_sp(*(content + min))) {
						min++;
					}
				}
				if (max > min) {
					err = PageEditor_AppendSSWithLimit(string, &cookie, content + min, max - min, charset, in_len);
					if (err != SLIM_E_OK) {
						TPageEditor_UnlockItem(self, pix);
						goto exit_loop;
					}
					text_seen = slim_true;
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_ELEMENT:
			bind_type = TPageEditor_ElementBindType(self, pix);
			switch(bind_type) {
			case SLIM_EDITOR_BIND_BLOCK:
				if (text_seen) {
					text_seen = slim_false;
					err = PageEditor_AppendSSWithLimit(string, &cookie, in_eol, eol_len, charset, in_len);
					if (err != SLIM_E_OK) {
						TPageEditor_UnlockItem(self, pix);
						goto exit_loop;
					}
				}
				break;
			case SLIM_EDITOR_BIND_LINEBREAK:
			case SLIM_EDITOR_BIND_TROW:
				if (dir == SLIM_UP) {
					text_seen = slim_false;
					err = PageEditor_AppendSSWithLimit(string, &cookie, in_eol, eol_len, charset, in_len);
					if (err != SLIM_E_OK) {
						TPageEditor_UnlockItem(self, pix);
						goto exit_loop;
					}
				}
				break;
			case SLIM_EDITOR_BIND_TCAPTION:
			case SLIM_EDITOR_BIND_TCELL:
				if (dir == SLIM_UP) {
					text_seen = slim_false;
					err = PageEditor_AppendSSWithLimit(string, &cookie, SLIM_T(" "), 1, charset, in_len);
					if (err != SLIM_E_OK) {
						TPageEditor_UnlockItem(self, pix);
						goto exit_loop;
					}
				}
				break;
			}
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}
exit_loop:
	TPageOutline_UnlockContentString(outline);
	TString_EndFormat(string, &cookie);
	return string;
}
