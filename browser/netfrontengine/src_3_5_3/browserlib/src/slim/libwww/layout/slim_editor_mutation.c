/*
	slim_editor_dynamic.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TPageEditor_RemoveItemX(self, pix)	(TPtrTree_Remove(&(self)->fTree.fBase, (pix)))
#else
#define TPageEditor_RemoveItemX(self, pix)	(TTree_Remove(&(self)->fTree.fBase, (pix)))
#endif


void
TPageEditor_UnbindElementAndBlock(TPageEditor *self, slim_pix in_element_pix,
	slim_pix *out_block_pix, slim_pix *out_anon_inline_pix,
	slim_pix *out_marker_pix, slim_pix *out_marker_inline_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorItem_Inline *inline_item;
	slim_pix block_pix, inline_pix, marker_pix, marker_inline_pix;

	inline_pix = marker_pix = marker_inline_pix = slim_pix_nil;
	element = TPageEditor_LocateItem(self, in_element_pix);
	SLIM_ASSERT(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	block_pix = element->fBox;
	element->fBox = slim_pix_nil;
	element->fBindType = SLIM_EDITOR_BIND_NONE;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (block_pix) {
		block = TPageEditor_LocateItem(self, block_pix);
		SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
		SLIM_ASSERT(block->fElement == in_element_pix);
		inline_pix = block->fAnonInline;
		block->fElement = slim_pix_nil;
		if (block->fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) {
			marker_pix = TPageEditor_MarkerPixOfListItem(self, block_pix, &marker_inline_pix);
			SLIM_ASSERT(marker_pix != slim_pix_nil && marker_inline_pix != slim_pix_nil
			&& (TPageEditor_ItemTypeID(self, marker_pix) == SLIM_EDITOR_TYPEID_MARKER
				|| TPageEditor_ItemTypeID(self, marker_pix) == SLIM_EDITOR_TYPEID_MARKERMARK));
		}
		block->fAnonInline = slim_pix_nil;
		TPageEditor_UnlocateItem(self, block_pix);
	}
	if (inline_pix) {
		inline_item = TPageEditor_LocateItem(self, inline_pix);
		SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		SLIM_ASSERT(inline_item->fElement == in_element_pix);
		inline_item->fElement = slim_pix_nil;
		TPageEditor_UnlocateItem(self, inline_pix);
	}
	*out_block_pix = block_pix;
	*out_anon_inline_pix = inline_pix;
	*out_marker_pix = marker_pix;
	*out_marker_inline_pix = marker_inline_pix;
}

void
TPageEditor_UnbindElementAndInline(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_inline_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	slim_pix inline_pix;

	element = TPageEditor_LocateItem(self, in_element_pix);
	SLIM_ASSERT(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	inline_pix = element->fBox;
	element->fBindType = SLIM_EDITOR_BIND_NONE;
	element->fBox = slim_pix_nil;
	TPageEditor_UnlocateItem(self, in_element_pix);

	if (inline_pix) {
		inline_item = TPageEditor_LocateItem(self, inline_pix);
		SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		SLIM_ASSERT(inline_item->fElement == in_element_pix);
		inline_item->fElement = slim_pix_nil;
		TPageEditor_UnlocateItem(self, inline_pix);
	}
	*out_inline_pix = inline_pix;
}

void
TPageEditor_DeleteParagraph(TPageEditor *self, slim_pix in_para_pix)
{
	TEditorItem_Paragraph *para;
	TEditorItem_Marker *marker;
	slim_pix pix, mark_pix, para_pix, line_root_pix;
	slim_pix info_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_FirstChild(self, in_para_pix);
	if (pix != slim_pix_nil) {
		marker = TPageEditor_LocateItem(self, pix);
		if (marker->fType->fID == SLIM_EDITOR_TYPEID_MARKER) {
			mark_pix = marker->fMark;
			marker->fMark = slim_pix_nil;
		} else {
			mark_pix = slim_pix_nil;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (mark_pix != slim_pix_nil) {
			para_pix = TPageEditor_ParentItem(self, mark_pix);
			TPageEditor_RemoveItem(self, mark_pix);
			TPageEditor_ChainChildFirst(self, para_pix, pix);
			para = TPageEditor_LocateItem(self, para_pix);
			para->fParaFlag &= ~SLIM_EDITOR_PARA_FORMATTED;
			TPageEditor_UnlocateItem(self, para_pix);
		}
	}

	para = TPageEditor_LocateItem(self, in_para_pix);
	line_root_pix = para->fLineList;
	info_pix = para->fInfoEx;
	TPageEditor_UnlocateItem(self, in_para_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, line_root_pix) == SLIM_EDITOR_TYPEID_LINEROOT);
	TPageEditor_RemoveItem(self, line_root_pix);
	if (info_pix) {
#ifdef SLIM_CONFIG_DEBUG
		if (self->fItemCount)
			self->fItemCount[SLIM_EDITOR_TYPEIDS]--;
#endif
		TPageEditor_RemoveItemX(self, info_pix);
	}
	TPageEditor_RemoveItem(self, in_para_pix);
}

void
TPageEditor_DeleteEmptyAnonBox(TPageEditor *self, slim_pix in_box_pix)
{
	slim_pix pix, prev_pix, next_pix, block_pix;
	TEditorItem *item;
	slim_int box_id, flag;

	pix = in_box_pix;
	if (TPageEditor_FirstChild(self, pix) != slim_pix_nil)
		return;
retry:
	item = TPageEditor_LocateItem(self, pix);
	box_id = item->uObject.fType->fID;
	flag = item->uObject.fType->fVariantFlag;
	TPageEditor_UnlocateItem(self, pix);
	if (!(flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
		return;
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_BLOCK: /* table-cells' block */
		TPageEditor_DeleteAnonInlineOfAnonBlock(self, pix);
		pix = TPageEditor_DeleteTCell(self, pix, &prev_pix, &next_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_TROW);
		SLIM_ASSERT(!prev_pix || !(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS));
		SLIM_ASSERT(!next_pix || !(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS));
		if (prev_pix || next_pix || !(TPageEditor_ItemVariantFlag(self, pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		pix = TPageEditor_DeleteTBodyOrTRow(self, pix, &prev_pix, &next_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_TBODY);
		SLIM_ASSERT(!prev_pix || !(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS));
		SLIM_ASSERT(!next_pix || !(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS));
		if (prev_pix || next_pix || !(TPageEditor_ItemVariantFlag(self, pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		/* through */
	case SLIM_EDITOR_TYPEID_TBODY:
		pix = TPageEditor_DeleteTBodyOrTRow(self, pix, &prev_pix, &next_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_TABLE);
		SLIM_ASSERT(!(prev_pix && (TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(TPageEditor_ItemTypeID(self, prev_pix) == SLIM_EDITOR_TYPEID_TBODY)));
		SLIM_ASSERT(!(next_pix && (TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(TPageEditor_ItemTypeID(self, next_pix) == SLIM_EDITOR_TYPEID_TBODY)));
		if (prev_pix && next_pix) {
			TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			return;
		} else if (prev_pix || next_pix)
			return;
		goto retry;
	case SLIM_EDITOR_TYPEID_TABLE:
		block_pix = TPageEditor_ParentItem(self, pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		TPageEditor_DeleteTable(self, pix);
		TPageEditor_DeleteAnonInlineOfAnonBlock(self, block_pix);
		pix = TPageEditor_DeleteBlock(self, block_pix, &prev_pix, &next_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_BLOCK);
		SLIM_ASSERT(!(prev_pix && (TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(TPageEditor_ItemTypeID(self, prev_pix) == SLIM_EDITOR_TYPEID_BLOCK)));
		SLIM_ASSERT(!(next_pix && (TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(TPageEditor_ItemTypeID(self, next_pix) == SLIM_EDITOR_TYPEID_BLOCK)));
		if (prev_pix && next_pix) {
			TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			return;
		} else if (prev_pix || next_pix)
			return;
		goto retry;
	case SLIM_EDITOR_TYPEID_TCOLGROUP:
		pix = TPageEditor_DeleteTColGroupOrTCol(self, pix, &prev_pix, &next_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_TABLE);
		SLIM_ASSERT(!(prev_pix && (TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(TPageEditor_ItemTypeID(self, prev_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP)));
		SLIM_ASSERT(!(next_pix && (TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(TPageEditor_ItemTypeID(self, next_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP)));
		if (prev_pix && next_pix) {
			TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			return;
		} else if (prev_pix || next_pix)
			return;
		goto retry;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TPageEditor_MergeAnonBox(TPageEditor *self, slim_pix in_prev_pix, slim_pix in_next_pix)
{
	slim_int box_id;
	slim_pix prev_pix, next_pix, before_this, prev_floatbase_pix, prev_block_pix, next_floatbase_pix, next_block_pix,
		prev_table_pix, next_table_pix;

	prev_pix = in_prev_pix;
	next_pix = in_next_pix;
retry:
	box_id = TPageEditor_ItemTypeID(self, prev_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_BLOCK:
		if (TPageEditor_ItemTypeID(self, next_pix) != SLIM_EDITOR_TYPEID_BLOCK)
			return;
		if (!(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) ||
			!(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		prev_table_pix = TPageEditor_LastChild(self, prev_pix);
		next_table_pix = TPageEditor_LastChild(self, next_pix);
		before_this = TPageEditor_FirstChild(self, next_table_pix);
		TPageEditor_MoveTBodies(self, prev_table_pix, slim_pix_nil, next_table_pix, before_this);
		SLIM_ASSERT(TPageEditor_FirstChild(self, prev_table_pix) == slim_pix_nil);
		/* delete anonymous table */
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, prev_table_pix) == SLIM_EDITOR_TYPEID_TABLE);
		TPageEditor_DeleteTable(self, prev_table_pix);
		TPageEditor_DeleteAnonInlineOfAnonBlock(self, prev_pix);
		TPageEditor_DeleteBlock(self, prev_pix, slim_nil, slim_nil);
		next_pix = before_this;
		if (!next_pix)
			return;
		prev_pix = TPageEditor_PrevItem(self, next_pix);
		if (!prev_pix)
			return;
		goto retry;
	case SLIM_EDITOR_TYPEID_TBODY:
		if (TPageEditor_ItemTypeID(self, next_pix) != SLIM_EDITOR_TYPEID_TBODY)
			return;
		if (!(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) ||
			!(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		before_this = TPageEditor_FirstChild(self, next_pix);
		TPageEditor_MoveTRows(self, prev_pix, slim_pix_nil, next_pix, before_this);
		SLIM_ASSERT(TPageEditor_FirstChild(self, prev_pix) == slim_pix_nil);
		/* delete anonymous tbody */
		TPageEditor_RemoveItem(self, prev_pix);
		next_pix = before_this;
		if (!next_pix)
			return;
		prev_pix = TPageEditor_PrevItem(self, next_pix);
		if (!prev_pix)
			return;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		if (!(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) ||
			!(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, prev_pix) == TPageEditor_ItemTypeID(self, next_pix));
		before_this = TPageEditor_FirstChild(self, next_pix);
		TPageEditor_MoveTCells(self, prev_pix, slim_pix_nil, next_pix, before_this);
		SLIM_ASSERT(TPageEditor_FirstChild(self, prev_pix) == slim_pix_nil);
		/* delete anonymous trow */
		TPageEditor_RemoveItem(self, prev_pix);
		next_pix = before_this;
		if (!next_pix)
			return;
		prev_pix = TPageEditor_PrevItem(self, next_pix);
		if (!prev_pix)
			return;
		/* through */
	case SLIM_EDITOR_TYPEID_TCELL:
		if (!(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) ||
			!(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, prev_pix) == TPageEditor_ItemTypeID(self, next_pix));
		prev_floatbase_pix = TPageEditor_FirstChild(self, prev_pix);
		prev_block_pix = TPageEditor_FirstChild(self, prev_floatbase_pix);
		next_floatbase_pix = TPageEditor_FirstChild(self, next_pix);
		next_block_pix = TPageEditor_FirstChild(self, next_floatbase_pix);

		before_this = TPageEditor_FirstChild(self, next_block_pix);
		TPageEditor_MoveBlockChildrens(self, prev_block_pix, slim_pix_nil, next_block_pix, before_this);
		/* delete anonymous tcell */
		TPageEditor_DeleteAnonInlineOfAnonBlock(self, prev_block_pix);
		TPageEditor_DeleteBlock(self, prev_block_pix, slim_nil, slim_nil);
		TPageEditor_DeleteFloatBase(self, prev_floatbase_pix, slim_nil, slim_nil);
		next_pix = before_this;
		if (!next_pix)
			return;
		prev_pix = TPageEditor_PrevItem(self, before_this);
		if (!prev_pix)
			return;
		goto retry;
	case SLIM_EDITOR_TYPEID_TCOLGROUP:
		if (TPageEditor_ItemTypeID(self, next_pix) != SLIM_EDITOR_TYPEID_TCOLGROUP)
			break;
		if (!(TPageEditor_ItemVariantFlag(self, next_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) ||
			!(TPageEditor_ItemVariantFlag(self, prev_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
			return;
		before_this = TPageEditor_FirstChild(self, next_pix);
		TPageEditor_MoveTCols(self, prev_pix, slim_pix_nil, next_pix, before_this);
		SLIM_ASSERT(TPageEditor_FirstChild(self, prev_pix) == slim_pix_nil);
		/* delete anonymous tcolgroup */
		TPageEditor_RemoveItem(self, prev_pix);
		next_pix = before_this;
		if (!next_pix)
			return;
		prev_pix = TPageEditor_PrevItem(self, next_pix);
		if (!prev_pix)
			return;
		goto retry;
	case SLIM_EDITOR_TYPEID_PARAGRAPH:
		TPageEditor_MergeParagraphX(self, prev_pix, next_pix);
		break;
	default:
		break;
	}
}

void
TPageEditor_DeleteEmptyParagraph(TPageEditor *self, slim_pix in_para_pix)
{
	TEditorItem_Marker *marker;
	slim_pix pix, parent_pix, mark_pix = slim_pix_nil, prev_pix, next_pix;

	pix = TPageEditor_FirstChild(self, in_para_pix);
	if (pix != slim_pix_nil) {
		marker = TPageEditor_LocateItem(self, pix);
		if (marker->fType->fID == SLIM_EDITOR_TYPEID_MARKER)
			mark_pix = marker->fMark;
		TPageEditor_UnlocateItem(self, pix);
		if (mark_pix == slim_pix_nil)
			return;
		pix = TPageEditor_NextItem(self, pix);
		if (pix != slim_pix_nil)
			return;
	}
	parent_pix = TPageEditor_ParentItem(self, in_para_pix);
	prev_pix = TPageEditor_PrevItem(self, in_para_pix);
	next_pix = TPageEditor_NextItem(self, in_para_pix);
	TPageEditor_DeleteParagraph(self, in_para_pix);
	if (prev_pix && next_pix)
		TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
	else if (!prev_pix && !next_pix) 
		TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
}

void
TPageEditor_MoveParagraphItems(TPageEditor *self, slim_pix in_from_para_pix, slim_pix in_paraitem_pix,
	slim_pix in_to_para_pix)
{
	slim_pix pix, next_pix, block_pix, floatbase_pix;
	TEditorItem *item;
	TEditorItem_Paragraph *para;
	TEditorItem_FloatBase *floatbase;
	slim_int flag;
	slim_bool rechain;
	SLIM_ASSERT(!in_paraitem_pix || TPageEditor_ParentItem(self, in_paraitem_pix) == in_from_para_pix);

	para = TPageEditor_LocateItem(self, in_from_para_pix);
	flag = para->fParaFlag;
	TPageEditor_UnlocateItem(self, in_from_para_pix);

	para = TPageEditor_LocateItem(self, in_to_para_pix);
	para->fParaFlag &= ~SLIM_EDITOR_PARA_CLOSED;
	para->fParaFlag |= (flag & SLIM_EDITOR_PARA_CLOSED);
	block_pix = TPageEditor_ParentItem(self, in_to_para_pix);
	pix = in_paraitem_pix;
	while(pix) {
		next_pix = TPageEditor_NextItem(self, pix);
		TPageEditor_ChainChildLast(self, in_to_para_pix, pix);
		item = TPageEditor_LocateItem(self, pix);
		switch(item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			floatbase_pix = item->uFloatMark.fFloatBase;
			para->fParaFlag |= SLIM_EDITOR_PARA_HASFLOATMARK;
			rechain = slim_true;
			break;
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			floatbase_pix = item->uInlineBlockMark.fFloatBase;
			rechain = slim_true;
			break;
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			floatbase_pix = item->uAbsoluteMark.fFloatBase;
			rechain = slim_false;
			break;
		default:
			floatbase_pix = slim_pix_nil;
			rechain = slim_false;
			break;
		}
		if (floatbase_pix) {
			floatbase = TPageEditor_LocateItem(self, floatbase_pix);
			if (floatbase->fCoordRelativeTo == in_from_para_pix)
				floatbase->fCoordRelativeTo = in_to_para_pix;
			if (floatbase->fCoordRelativeToX == in_from_para_pix)
				floatbase->fCoordRelativeToX = in_to_para_pix;
			if (floatbase->fCoordRelativeToY == in_from_para_pix)
				floatbase->fCoordRelativeToY = in_to_para_pix;
			TPageEditor_UnlocateItem(self, floatbase_pix);
			if (rechain) {
				SLIM_ASSERT(TPageEditor_ParentItem(self, floatbase_pix) == block_pix);
				TPageEditor_ChainChildBefore(self, block_pix, in_to_para_pix, floatbase_pix);
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = next_pix;
	}
	TPageEditor_UnlocateItem(self, in_to_para_pix);
}

void
TPageEditor_MergeParagraphX(TPageEditor *self, slim_pix in_prev_para_pix, slim_pix in_next_para_pix)
{
	slim_pix prev_para_pix, next_para_pix;

	prev_para_pix = in_prev_para_pix;
	if (!prev_para_pix || TPageEditor_ItemTypeID(self, prev_para_pix) != SLIM_EDITOR_TYPEID_PARAGRAPH)
		return;
	next_para_pix = in_next_para_pix;
	while(next_para_pix && (TPageEditor_ItemTypeID(self, next_para_pix) == SLIM_EDITOR_TYPEID_FLOATBASE))
		next_para_pix = TPageEditor_NextItem(self, next_para_pix);
	if (!next_para_pix || TPageEditor_ItemTypeID(self, next_para_pix) != SLIM_EDITOR_TYPEID_PARAGRAPH)
		return;

	TPageEditor_ClearParagraphLines(self, next_para_pix, slim_nil);
	TPageEditor_MoveParagraphItems(self, next_para_pix, TPageEditor_FirstChild(self, next_para_pix), prev_para_pix);
	TPageEditor_DeleteParagraph(self, next_para_pix);
}

void
TPageEditor_DeleteMarker(TPageEditor *self, slim_pix in_marker_pix, slim_pix in_marker_inline_pix)
{
	TEditorItem *item;
	TEditorItem_Marker *marker;
	TPageImage *page_image;
	slim_pix marker_pix, mark_pix, para_pix;
	slim_pix image_incl_pix;
	TPageInclusion_Image *image_incl;
	TPageDepot *depot;
	
	if (in_marker_pix != slim_pix_nil) {
		SLIM_ASSERT(in_marker_inline_pix != slim_pix_nil);
		item = TPageEditor_LocateItem(self, in_marker_pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_MARKERMARK) {
			marker_pix = item->uMarkerMark.fMarker;
			mark_pix = in_marker_pix;
		} else {
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_MARKER);
			marker_pix = in_marker_pix;
			mark_pix = slim_pix_nil;
			SLIM_ASSERT(item->uMarker.fInline == in_marker_inline_pix);
		}
		TPageEditor_UnlocateItem(self, in_marker_pix);
		if (mark_pix != slim_pix_nil) {
			para_pix = TPageEditor_ParentItem(self, marker_pix);
			TPageEditor_ChainChildFirst(self, TPageEditor_ParentItem(self, mark_pix), marker_pix);
			TPageEditor_RemoveItem(self, mark_pix);
			TPageEditor_DeleteEmptyParagraph(self, para_pix);
		}
		marker = TPageEditor_LocateItem(self, marker_pix);
		if (marker->fPageImage != slim_pix_nil) {
			/* Ugh!: should rewrite */
			depot = TPageEditor_PageDepot(self);
			image_incl_pix = TPageDepot_ParentItem(depot, marker->fPageImage);
			image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
			image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_OUT;
			TPageDepot_UnlocateItem(depot, image_incl_pix);
			depot->fFlag |= SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
			page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), marker->fPageImage);
			page_image->fPageImageFlag |= SLIM_PAGEIMAGE_SWAPPED_OUT;
			page_image->fImageElement = slim_pix_nil;
			TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), marker->fPageImage);
			marker->fPageImage = slim_pix_nil;
		}
		TPageEditor_UnlocateItem(self, marker_pix);
		if (in_marker_inline_pix != slim_pix_nil)
			TPageEditor_DeleteReplacedInline(self, in_marker_inline_pix);
	} else if (in_marker_inline_pix != slim_pix_nil) {
		TPageEditor_RemoveItem(self, in_marker_inline_pix);
	}
}

void
TPageEditor_RemoveStyleEx(TPageEditor *self, slim_pix in_style_pix)
{
	slim_bool remove;
	TEditorStyle_Ex *ex;
	TEditorStyleExVarBag *varbag = &self->fVarBag;
	THash *hash = &self->fHash;

	ex = TEditorStyleExVarBag_LocateItem(varbag, in_style_pix);
	ex->fUseCount--;
	remove = (ex->fUseCount == 0);
	TEditorStyleExVarBag_UnlocateItem(varbag, in_style_pix);
	if (remove) {
		THash_Remove1(hash, (slim_opaque)in_style_pix);
		TEditorStyleExVarBag_Remove(varbag, in_style_pix);
	}
}

slim_pix
TPageEditor_DeleteBlock(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix pix, parent_pix;
	TEditorItem_Block *block;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	if (out_prev_pix)
		*out_prev_pix = TPageEditor_PrevItem(self, in_block_pix);
	if (out_next_pix)
		*out_next_pix = TPageEditor_NextItem(self, in_block_pix);
	parent_pix = TPageEditor_ParentItem(self, in_block_pix);
	while((pix = TPageEditor_FirstChild(self, in_block_pix)) != slim_pix_nil)
		TPageEditor_DeleteParagraph(self, pix);
	block = TPageEditor_LocateItem(self, in_block_pix);
	if (block->fInfoEx) {
		/* should be same as TPageEditor_NewEditorBlockInfoEx */
#ifdef SLIM_CONFIG_DEBUG
		if (self->fItemCount)
			self->fItemCount[SLIM_EDITOR_TYPEIDS]--;
#endif
		TPageEditor_RemoveItemX(self, block->fInfoEx);
	}
	if (block->fDisplayStyleEx) {
		disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, in_block_pix);
		if (disp_style_ex->fBackgroundImage)
			TPageDepot_DeletePageBackgroundImage(depot, disp_style_ex->fBackgroundImage);
		TPageEditor_UnlocateBlockDisplayStyleEx(self, in_block_pix);

		TPageEditor_RemoveStyleEx(self, block->fDisplayStyleEx);
	}
	if (block->fStyleEx) {
		TPageEditor_RemoveStyleEx(self, block->fStyleEx);
	}
	if (block->fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT){
		pix = TPageEditor_BlockContextOfBlock(self, in_block_pix); SLIM_ASSERT(pix);
		TPageEditor_RemoveItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_block_pix);
	TPageEditor_RemoveItem(self, in_block_pix);
	if (self->fOmitDrawBGBoxPix == in_block_pix)
		self->fOmitDrawBGBoxPix = slim_pix_nil;
	return parent_pix;
}

void
TPageEditor_DeleteAnonInline(TPageEditor *self, slim_pix in_inline_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	SLIM_ASSERT(TPageEditor_FirstChild(self, in_inline_pix) == slim_pix_nil);
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	/* Ugh!: inline_item->fStyleEx fDisplayStyleEx */
	if (inline_item->fDisplayStyleEx) {
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_inline_pix);
		if (disp_style_ex->fBackgroundImage)
			TPageDepot_DeletePageBackgroundImage(depot, disp_style_ex->fBackgroundImage);
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_inline_pix);

		TPageEditor_RemoveStyleEx(self, inline_item->fDisplayStyleEx);
	}
	if (inline_item->fStyleEx) {
		TPageEditor_RemoveStyleEx(self, inline_item->fStyleEx);
	}
	TPageEditor_UnlocateItem(self, in_inline_pix);
	TPageEditor_RemoveItem(self, in_inline_pix);
}

void
TPageEditor_DeleteAnonInlineOfAnonBlock(TPageEditor *self, slim_pix in_block_pix)
{
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_block_pix);
	if (block->fAnonInline)
		TPageEditor_DeleteAnonInline(self, block->fAnonInline);
	TPageEditor_UnlocateItem(self, in_block_pix);
}

void
TPageEditor_DeleteInline(TPageEditor *self, slim_pix in_inline_pix)
{
	TEditorItem_Inline *inline_item;
	slim_pix open_inline_pix, para_pix;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	/* Ugh!: inline_item->fStyleEx fDisplayStyleEx */
	if (inline_item->fDisplayStyleEx) {
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_inline_pix);
		if (disp_style_ex->fBackgroundImage)
			TPageDepot_DeletePageBackgroundImage(depot, disp_style_ex->fBackgroundImage);
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_inline_pix);

		TPageEditor_RemoveStyleEx(self, inline_item->fDisplayStyleEx);
	}
	if (inline_item->fStyleEx) {
		TPageEditor_RemoveStyleEx(self, inline_item->fStyleEx);
	}
	open_inline_pix = inline_item->fParagraphItem;
	if (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_HASCONTEXT) {
		TPageEditor_RemoveItem(self, inline_item->fInlineContext);
	}
	TPageEditor_UnlocateItem(self, in_inline_pix);
#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_OpenInline *open_item;
		open_item = TPageEditor_LocateItem(self, open_inline_pix);
		SLIM_ASSERT(open_item->fCloseInline == slim_pix_nil);
		TPageEditor_UnlocateItem(self, open_inline_pix);
	}
#endif
	para_pix = TPageEditor_ParentItem(self, open_inline_pix);
	TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, open_inline_pix) == SLIM_EDITOR_TYPEID_OPENINLINE);
	TPageEditor_RemoveItem(self, open_inline_pix);
	TPageEditor_RemoveItem(self, in_inline_pix);
	TPageEditor_DeleteEmptyParagraph(self, para_pix);
	if (self->fOmitDrawBGBoxPix == in_inline_pix)
		self->fOmitDrawBGBoxPix = slim_pix_nil;
}

void
TPageEditor_DeleteCloseInline(TPageEditor *self, slim_pix in_inline_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorItem_OpenInline *open_item;
	slim_pix close_inline_pix, para_pix;

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	open_item = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
	SLIM_ASSERT(open_item->fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE);
	close_inline_pix = open_item->fCloseInline;
	open_item->fCloseInline = slim_pix_nil;
	TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
	TPageEditor_UnlocateItem(self, in_inline_pix);

	if (close_inline_pix != slim_pix_nil) {
		para_pix = TPageEditor_ParentItem(self, close_inline_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, close_inline_pix) == SLIM_EDITOR_TYPEID_CLOSEINLINE);
		TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
		TPageEditor_RemoveItem(self, close_inline_pix);
		TPageEditor_DeleteEmptyParagraph(self, para_pix);
	}
}

void
TPageEditor_DeleteReplacedInline(TPageEditor *self, slim_pix in_inline_pix)
{
	TEditorItem_Inline *inline_item;
	slim_pix replaced_pix, para_pix;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	/* Ugh!: inline_item->fStyleEx fDisplayStyleEx */
	if (inline_item->fDisplayStyleEx) {
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_inline_pix);
		if (disp_style_ex->fBackgroundImage)
			TPageDepot_DeletePageBackgroundImage(depot, disp_style_ex->fBackgroundImage);
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_inline_pix);

		TPageEditor_RemoveStyleEx(self, inline_item->fDisplayStyleEx);
	}
	if (inline_item->fStyleEx) {
		TPageEditor_RemoveStyleEx(self, inline_item->fStyleEx);
	}
	replaced_pix = inline_item->fParagraphItem;
	if (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_HASCONTEXT) {
		TPageEditor_RemoveItem(self, inline_item->fInlineContext);
	}
	TPageEditor_UnlocateItem(self, in_inline_pix);

	para_pix = TPageEditor_ParentItem(self, replaced_pix);
	TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
	TPageEditor_RemoveItem(self, replaced_pix);
	TPageEditor_RemoveItem(self, in_inline_pix);
	TPageEditor_DeleteEmptyParagraph(self, para_pix);
}

slim_pix
TPageEditor_DeleteReplacedBlock(TPageEditor *self, slim_pix in_inline_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorItem_Block *block;
	slim_pix replaced_pix, para_pix, block_pix, parent_pix, anon_inline_pix;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	/* Ugh!: inline_item->fStyleEx fDisplayStyleEx */
	if (inline_item->fDisplayStyleEx) {
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_inline_pix);
		if (disp_style_ex->fBackgroundImage)
			TPageDepot_DeletePageBackgroundImage(depot, disp_style_ex->fBackgroundImage);
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_inline_pix);

		TPageEditor_RemoveStyleEx(self, inline_item->fDisplayStyleEx);
	}
	if (inline_item->fStyleEx) {
		TPageEditor_RemoveStyleEx(self, inline_item->fStyleEx);
	}
	replaced_pix = inline_item->fParagraphItem;
	TPageEditor_UnlocateItem(self, in_inline_pix);

	para_pix = TPageEditor_ParentItem(self, replaced_pix);
	block_pix = TPageEditor_ParentItem(self, para_pix);

	TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
	TPageEditor_RemoveItem(self, replaced_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	anon_inline_pix = block->fAnonInline;
	SLIM_ASSERT((block->fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) == SLIM_FLAG_NONE);
	TPageEditor_UnlocateItem(self, block_pix);
	parent_pix = TPageEditor_DeleteBlock(self, block_pix, out_prev_pix, out_next_pix);
	TPageEditor_RemoveItem(self, in_inline_pix);
	TPageEditor_DeleteAnonInline(self, anon_inline_pix);

	return parent_pix;
}

slim_pix
TPageEditor_DeleteFloatBase(TPageEditor *self, slim_pix in_floatbase_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix band_root_pix, parent_pix, band_pix, parent_parent_pix;
	TEditorItem_FloatBase *floatbase;
	TEditorItem *item;
	TEditorStyle_TCellDisplayEx *tcell_disp_style_ex;
	slim_pix page_image_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);

	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	band_root_pix = floatbase->fFloatBand;
	TPageEditor_UnlocateItem(self, in_floatbase_pix);

	parent_pix = TPageEditor_ParentItem(self, in_floatbase_pix);
	parent_parent_pix = TPageEditor_ParentItem(self, parent_pix);
	if (out_prev_pix)
		*out_prev_pix = TPageEditor_PrevItem(self, parent_pix);
	if (out_next_pix)
		*out_next_pix = TPageEditor_NextItem(self, parent_pix);

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, band_root_pix) == SLIM_EDITOR_TYPEID_FLOATROOT);
	while((band_pix = TPageEditor_FirstChild(self, band_root_pix)) != slim_pix_nil)
		TPageEditor_RemoveItem(self, band_pix);
	TPageEditor_RemoveItem(self, band_root_pix);
	TPageEditor_RemoveItem(self, in_floatbase_pix);

	/* delete tcell or tcaption */
	page_image_pix = slim_pix_nil;
	item = TPageEditor_LocateItem(self, parent_pix);
	switch(item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TCELL:
		if (item->uTCell.fDisplayStyleEx) {
			tcell_disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(self, parent_pix);
			page_image_pix = tcell_disp_style_ex->fBackgroundImage;
			TPageEditor_UnlocateTCellDisplayStyleEx(self, parent_pix);

			TPageEditor_RemoveStyleEx(self, item->uTCell.fDisplayStyleEx);
		}
		if (item->uTCell.fStyleEx) {
			TPageEditor_RemoveStyleEx(self, item->uTCell.fStyleEx);
		}
		break;
	case SLIM_EDITOR_TYPEID_TCAPTION:
		page_image_pix = item->uTCaption.fDisplayStyle.fBackgroundImage;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageEditor_UnlocateItem(self, parent_pix);
	if (page_image_pix) {
		TPageDepot_DeletePageBackgroundImage(TPageEditor_PageDepot(self), page_image_pix);
	}
	TPageEditor_RemoveItem(self, parent_pix);
	if (self->fOmitDrawBGBoxPix == parent_pix)
		self->fOmitDrawBGBoxPix = slim_pix_nil;
	return parent_parent_pix;
}

void
TPageEditor_DeleteFloatBaseAndContext(TPageEditor *self, slim_pix in_floatbase_pix)
{
	slim_pix ctx_pix, band_root_pix, mark_pix, inline_pix, band_pix, para_pix;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_AbsoluteMark *absmark;
	TEditorItem_InlineBlockMark *ibmark;
	TEditorItem_Context *ctx;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);

	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	ctx_pix = floatbase->fContext;
	mark_pix = floatbase->fMark;
	band_root_pix = floatbase->fFloatBand;
	TPageEditor_UnlocateItem(self, in_floatbase_pix);

	SLIM_ASSERT((TPageEditor_ItemTypeID(self, mark_pix) == SLIM_EDITOR_TYPEID_FLOATMARK)||
		(TPageEditor_ItemTypeID(self, mark_pix) == SLIM_EDITOR_TYPEID_ABSOLUTEMARK)||
		(TPageEditor_ItemTypeID(self, mark_pix) == SLIM_EDITOR_TYPEID_INLINEBLOCKMARK));
	switch (TPageEditor_ItemTypeID(self, mark_pix)) {
	case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
		absmark = TPageEditor_LocateItem(self, mark_pix);
		if (absmark->fDelayedFormatMark != slim_pix_nil)
			TPageEditor_RemoveItem(self, absmark->fDelayedFormatMark);
		TPageEditor_UnlocateItem(self, mark_pix);
		ctx = TPageEditor_LocateItem(self, ctx_pix);
		SLIM_ASSERT(ctx->fType->fID == SLIM_EDITOR_TYPEID_CONTEXT);
		SLIM_ASSERT(ctx->fFloatBase == in_floatbase_pix);
		if (ctx->fFormatCtx.fFormatFlag & SLIM_EDITORCTX_DIRTY) {
			self->fDirtyContexts--;
			SLIM_ASSERT(self->fDirtyContexts >= 0);
		}
#ifdef SLIM_CONFIG_USE_BIDI
		if (ctx->fFormatCtx.fParaFormatProgress.fBiDiContext != slim_nil) {
			TBiDiContext_Delete(ctx->fFormatCtx.fParaFormatProgress.fBiDiContext);
			ctx->fFormatCtx.fParaFormatProgress.fBiDiContext = slim_nil;
		}
#endif
		TPageEditor_UnlocateItem(self, ctx_pix);
		if (SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(floatbase)) {
			self->fPageLayout->fFlag |= SLIM_LAYOUT_FIXEDPOS_REMOVED;
			self->fPageLayout->fFixedPosLayers--;
			SLIM_ASSERT(self->fPageLayout->fFixedPosLayers >= 0);
		}
		break;
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		ibmark = TPageEditor_LocateItem(self, mark_pix);
		inline_pix = ibmark->fInline;
		SLIM_ASSERT(ibmark->fFloatBase == in_floatbase_pix);
		TPageEditor_UnlocateItem(self, mark_pix);
		TPageEditor_DeleteAnonInline(self, inline_pix);
		/* fall through */
	default:
#ifdef SLIM_CONFIG_DEBUG
		ctx = TPageEditor_LocateItem(self, ctx_pix);
		SLIM_ASSERT(ctx->fType->fID == SLIM_EDITOR_TYPEID_CONTEXT || ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATCONTEXT);
		SLIM_ASSERT(ctx->fFloatBase == in_floatbase_pix);
		TPageEditor_UnlocateItem(self, ctx_pix);
#endif
		break;
	}
	para_pix = TPageEditor_ParentItem(self, mark_pix);
	TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
	TPageEditor_RemoveItem(self, mark_pix);

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, band_root_pix) == SLIM_EDITOR_TYPEID_FLOATROOT);
	while((band_pix = TPageEditor_FirstChild(self, band_root_pix)) != slim_pix_nil)
		TPageEditor_RemoveItem(self, band_pix);
	TPageEditor_RemoveItem(self, band_root_pix);
	TPageEditor_RemoveItem(self, in_floatbase_pix);
	TPageEditor_RemoveItem(self, ctx_pix);
	TPageEditor_DeleteEmptyParagraph(self, para_pix);
}

slim_pix
TPageEditor_DeleteMarquee(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix floatbase_pix, marquee_pix, page_marquee_pix, outer_block_pix, outer_anon_inline_pix,
		band_root_pix, band_pix, parent_pix;
	TEditorItem_Marquee *marquee;
	TEditorItem_Block *outer_block;
	TEditorItem_FloatBase *floatbase;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	floatbase_pix = TPageEditor_ParentItem(self, in_block_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
	marquee_pix = TPageEditor_ParentItem(self, floatbase_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, marquee_pix) == SLIM_EDITOR_TYPEID_MARQUEE);
	outer_block_pix = TPageEditor_ParentItem(self, marquee_pix);
	outer_block = TPageEditor_LocateItem(self, outer_block_pix);
	SLIM_ASSERT(outer_block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	outer_anon_inline_pix = outer_block->fAnonInline;
	TPageEditor_UnlocateItem(self, outer_block_pix);

	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	band_root_pix = floatbase->fFloatBand;
	TPageEditor_UnlocateItem(self, floatbase_pix);

	TPageEditor_UnchainFromScrollTree(self, marquee_pix);

	marquee = TPageEditor_LocateItem(self, marquee_pix);
	SLIM_ASSERT(marquee->fType->fID == SLIM_EDITOR_TYPEID_MARQUEE);
	page_marquee_pix = marquee->fPageMarquee;
	marquee->fPageMarquee = slim_pix_nil;
	TPageEditor_UnlocateItem(self, marquee_pix);

	TPageEditor_DeleteBlock(self, in_block_pix, slim_nil, slim_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, band_root_pix) == SLIM_EDITOR_TYPEID_FLOATROOT);
	while((band_pix = TPageEditor_FirstChild(self, band_root_pix)) != slim_pix_nil)
		TPageEditor_RemoveItem(self, band_pix);
	TPageEditor_RemoveItem(self, band_root_pix);
	TPageEditor_RemoveItem(self, floatbase_pix);
	TPageEditor_RemoveItem(self, marquee_pix);
	parent_pix = TPageEditor_DeleteBlock(self, outer_block_pix, out_prev_pix, out_next_pix);
	if (outer_anon_inline_pix)
		TPageEditor_DeleteAnonInline(self, outer_anon_inline_pix);
	TPageDepot_InvalPageMarquee(depot, page_marquee_pix);
	return parent_pix;
}

slim_pix
TPageEditor_DeleteScroll(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix floatbase_pix, scroll_pix, outer_block_pix, outer_anon_inline_pix, band_root_pix, band_pix, parent_pix;
	TEditorItem_Block *outer_block;
	TEditorItem_FloatBase *floatbase;

	floatbase_pix = TPageEditor_ParentItem(self, in_block_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
	scroll_pix = TPageEditor_ParentItem(self, floatbase_pix);

	TPageEditor_UnchainFromScrollTree(self, scroll_pix);

	outer_block_pix = TPageEditor_ParentItem(self, scroll_pix);
	outer_block = TPageEditor_LocateItem(self, outer_block_pix);
	SLIM_ASSERT(outer_block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	outer_anon_inline_pix = outer_block->fAnonInline;
	TPageEditor_UnlocateItem(self, outer_block_pix);

	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	band_root_pix = floatbase->fFloatBand;
	TPageEditor_UnlocateItem(self, floatbase_pix);

	TPageEditor_DeleteBlock(self, in_block_pix, slim_nil, slim_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, band_root_pix) == SLIM_EDITOR_TYPEID_FLOATROOT);
	while ((band_pix = TPageEditor_FirstChild(self, band_root_pix)) != slim_pix_nil)
		TPageEditor_RemoveItem(self, band_pix);
	TPageEditor_RemoveItem(self, band_root_pix);
	TPageEditor_RemoveItem(self, floatbase_pix);
	TPageEditor_RemoveItem(self, scroll_pix);
	parent_pix = TPageEditor_DeleteBlock(self, outer_block_pix, out_prev_pix, out_next_pix);
	if (outer_anon_inline_pix)
		TPageEditor_DeleteAnonInline(self, outer_anon_inline_pix);
	return parent_pix;
}

void
TPageEditor_DeleteTable(TPageEditor *self, slim_pix in_table_pix)
{
	TEditorItem_Table *table;

	table = TPageEditor_LocateItem(self, in_table_pix);
	if (table->fTableInfo != slim_pix_nil) {
		TPageEditor_ClearTableInfo(self, table->fTableInfo);
		TPageEditor_RemoveItemX(self, table->fTableInfo);
	}
	if (table->fDisplayStyle.fBackgroundImage){
		TPageDepot_DeletePageBackgroundImage(TPageEditor_PageDepot(self), table->fDisplayStyle.fBackgroundImage);
	}
	if (table->fInfoEx) {
#ifdef SLIM_CONFIG_DEBUG
		if (self->fItemCount)
			self->fItemCount[SLIM_EDITOR_TYPEIDS]--;
#endif
		TPageEditor_RemoveItemX(self, table->fInfoEx);
	}
	TPageEditor_UnlocateItem(self, in_table_pix);
	TPageEditor_RemoveItem(self, in_table_pix);
	if (self->fOmitDrawBGBoxPix == in_table_pix)
		self->fOmitDrawBGBoxPix = slim_pix_nil;
}

slim_pix
TPageEditor_DeleteTBodyOrTRow(TPageEditor *self, slim_pix in_box_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix parent_pix;

	*out_prev_pix = TPageEditor_PrevItem(self, in_box_pix);
	*out_next_pix = TPageEditor_NextItem(self, in_box_pix);
	parent_pix = TPageEditor_ParentItem(self, in_box_pix);

	TPageEditor_RemoveItem(self, in_box_pix);
	if (self->fOmitDrawBGBoxPix == in_box_pix)
		self->fOmitDrawBGBoxPix = slim_pix_nil;
	return parent_pix;
}

slim_pix
TPageEditor_DeleteTCell(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix floatbase_pix, parent_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	floatbase_pix = TPageEditor_DeleteBlock(self, in_block_pix, slim_nil, slim_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
	parent_pix = TPageEditor_DeleteFloatBase(self, floatbase_pix, out_prev_pix, out_next_pix);
	return parent_pix;
}

slim_pix
TPageEditor_DeleteTCaption(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix floatbase_pix, parent_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	floatbase_pix = TPageEditor_DeleteBlock(self, in_block_pix, slim_nil, slim_nil);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
	parent_pix = TPageEditor_DeleteFloatBase(self, floatbase_pix, out_prev_pix, out_next_pix);
	return parent_pix;
}

slim_pix
TPageEditor_DeleteTColGroupOrTCol(TPageEditor *self, slim_pix in_box_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix)
{
	slim_pix parent_pix;

	SLIM_ASSERT((TPageEditor_ItemTypeID(self, in_box_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP) ||
		(TPageEditor_ItemTypeID(self, in_box_pix) == SLIM_EDITOR_TYPEID_TCOL));
	SLIM_ASSERT(TPageEditor_FirstChild(self, in_box_pix) == slim_pix_nil);
	*out_prev_pix = TPageEditor_PrevItem(self, in_box_pix);
	*out_next_pix = TPageEditor_NextItem(self, in_box_pix);
	parent_pix = TPageEditor_ParentItem(self, in_box_pix);
	TPageEditor_RemoveItem(self, in_box_pix);
	if (self->fOmitDrawBGBoxPix == in_box_pix)
		self->fOmitDrawBGBoxPix = slim_pix_nil;
	return parent_pix;
}

void
TPageEditor_ElementInvalidateEventTarget(TPageEditor *self, slim_pix in_element_pix)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	TPageEventTarget *evt;
	TPageEventListener *listener;
	TEditorItem_Element *elem;
	slim_pix event_target_pix, listener_pix, next_pix;
	slim_bool remove;

	elem = TPageEditor_LocateItem(self, in_element_pix);
	event_target_pix = elem->fEventTarget;
	if (event_target_pix) {
		evt = TPageDepot_LocateItem(depot, event_target_pix);
		evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INVALIDATED;
		if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_USEMAP) {
			TPageDepot_InvalidateUsemapAreaInstance(depot, event_target_pix);
			evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_INHIBITUSEMAP;
		}
		TPageDepot_UnlocateItem(depot, event_target_pix);

		listener_pix = TPageDepot_FirstChild(depot, event_target_pix);
		while (listener_pix) {
			next_pix = TPageDepot_NextItem(depot, listener_pix);
			listener = TPageDepot_LockItem(depot, listener_pix);
			if (listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE) {
				if (!TPageDepot_IsInvalidCSSStyle(depot, listener->uObserveState.fStyle)) {
					TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, listener->uObserveState.fStyle);
					listener->uObserveState.fStyle = slim_pix_nil;
				}
			}
			remove = (listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_REMOVE_CONCURRENTLY);
			if (remove)
				TPageDepot_TidyEventListener(depot, listener_pix, listener);
			TPageDepot_UnlockItem(depot, listener_pix);
			if (remove)
				TPageDepot_RemoveItem(depot, listener_pix);
			listener_pix = next_pix;
		}
	}
	TPageEditor_UnlocateItem(self, in_element_pix);
}

void
TPageEditor_ElementDeleteEventTarget(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *elem;
	slim_pix event_target_pix;
	TPageDepot *depot = TPageEditor_PageDepot(self);

	elem = TPageEditor_LocateItem(self, in_element_pix);
	event_target_pix = elem->fEventTarget;
	elem->fEventTarget = slim_pix_nil;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (!event_target_pix)
		return;
	TPageDepot_DeleteEventTarget(depot, event_target_pix);
}

void
TPageEditor_ElementDeleteBoxPix(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *element;
	slim_int bind_type;
	slim_pix block_pix, anon_inline_pix, inline_pix, para_pix;
	slim_pix floatbase_pix, box_pix, table_pix, marker_pix, marker_inline_pix;
	slim_pix parent_pix, prev_pix, next_pix;

	if (self->fCurrentSelection.fHead.fPix == in_element_pix ||
		self->fCurrentSelection.fTail.fPix == in_element_pix)
		TPageEditor_SelectNone(self, slim_false);

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	switch (bind_type){
	case SLIM_EDITOR_BIND_NONE:
		break;
	case SLIM_EDITOR_BIND_ROOT:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_EDITOR_BIND_INLINE:
		TPageEditor_UnbindElementAndInline(self, in_element_pix, &inline_pix);
		if (inline_pix)
			TPageEditor_DeleteInline(self, inline_pix);
		break;
	case SLIM_EDITOR_BIND_BLOCK:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		if (block_pix) {
			TPageEditor_DeleteMarker(self, marker_pix, marker_inline_pix);
			parent_pix = TPageEditor_DeleteBlock(self, block_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix) 
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_FLOATBLOCK:
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
	case SLIM_EDITOR_BIND_INLINEBLOCK:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		if (block_pix) {
			TPageEditor_DeleteMarker(self, marker_pix, marker_inline_pix);
			floatbase_pix = TPageEditor_DeleteBlock(self, block_pix, slim_nil, slim_nil);
			TPageEditor_DeleteFloatBaseAndContext(self, floatbase_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_EMBED:
		TPageEditor_UnbindElementAndInline(self, in_element_pix, &inline_pix);
		if (inline_pix)
			TPageEditor_DeleteReplacedInline(self, inline_pix);
		break;
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
		TPageEditor_UnbindElementAndInline(self, in_element_pix, &inline_pix);
		if (inline_pix) {
			parent_pix = TPageEditor_DeleteReplacedBlock(self, inline_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix) 
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		break;
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		TPageEditor_UnbindElementAndInline(self, in_element_pix, &inline_pix);
		if (inline_pix) {
			floatbase_pix = TPageEditor_DeleteReplacedBlock(self, inline_pix, slim_nil, slim_nil);
			TPageEditor_DeleteFloatBaseAndContext(self, floatbase_pix);
		}
		break;
	case SLIM_EDITOR_BIND_TABLE:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		SLIM_ASSERT(marker_pix == slim_pix_nil);
		SLIM_ASSERT(marker_inline_pix == slim_pix_nil);
		if (block_pix) {
			table_pix = TPageEditor_LastChild(self, block_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, table_pix) == SLIM_EDITOR_TYPEID_TABLE);
			SLIM_ASSERT(TPageEditor_FirstChild(self, table_pix) == slim_pix_nil);
			TPageEditor_DeleteTable(self, table_pix);
			parent_pix = TPageEditor_DeleteBlock(self, block_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix) 
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		SLIM_ASSERT(marker_pix == slim_pix_nil);
		SLIM_ASSERT(marker_inline_pix == slim_pix_nil);
		if (block_pix) {
			table_pix = TPageEditor_LastChild(self, block_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, table_pix) == SLIM_EDITOR_TYPEID_TABLE);
			SLIM_ASSERT(TPageEditor_FirstChild(self, table_pix) == slim_pix_nil);
			TPageEditor_DeleteTable(self, table_pix);
			box_pix = TPageEditor_DeleteBlock(self, block_pix, slim_nil, slim_nil);
			TPageEditor_DeleteAnonInlineOfAnonBlock(self, box_pix);
			floatbase_pix = TPageEditor_DeleteBlock(self, box_pix, slim_nil, slim_nil);
			TPageEditor_DeleteFloatBaseAndContext(self, floatbase_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_TBODY:
	case SLIM_EDITOR_BIND_TROW:
		element = TPageEditor_LocateItem(self, in_element_pix);
		box_pix = element->fBox;
		element->fBox = slim_pix_nil;
		element->fBindType = SLIM_EDITOR_BIND_NONE;
		TPageEditor_UnlocateItem(self, in_element_pix);
		if (box_pix) {
			SLIM_ASSERT((TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TBODY)||
				(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TROW));
			SLIM_ASSERT(TPageEditor_FirstChild(self, box_pix) == slim_pix_nil);
			parent_pix = TPageEditor_DeleteTBodyOrTRow(self, box_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix) 
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		break;
	case SLIM_EDITOR_BIND_TCOLGROUP:
	case SLIM_EDITOR_BIND_TCOL:
		element = TPageEditor_LocateItem(self, in_element_pix);
		box_pix = element->fBox;
		element->fBox = slim_pix_nil;
		element->fBindType = SLIM_EDITOR_BIND_NONE;
		TPageEditor_UnlocateItem(self, in_element_pix);
		if (box_pix) {
			parent_pix = TPageEditor_DeleteTColGroupOrTCol(self, box_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix) 
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		break;
	case SLIM_EDITOR_BIND_TCAPTION:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		SLIM_ASSERT(marker_pix == slim_pix_nil);
		SLIM_ASSERT(marker_inline_pix == slim_pix_nil);
		if (block_pix) {
			parent_pix = TPageEditor_DeleteTCaption(self, block_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix)
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_TCELL:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		SLIM_ASSERT(marker_pix == slim_pix_nil);
		SLIM_ASSERT(marker_inline_pix == slim_pix_nil);
		if (block_pix) {
			parent_pix = TPageEditor_DeleteTCell(self, block_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix)
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_MARQUEE:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		if (block_pix) {
			TPageEditor_DeleteMarker(self, marker_pix, marker_inline_pix);
			parent_pix = TPageEditor_DeleteMarquee(self, block_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix)
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
			&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		if (block_pix) {
			TPageEditor_DeleteMarker(self, marker_pix, marker_inline_pix);
			floatbase_pix = TPageEditor_DeleteMarquee(self, block_pix, slim_nil, slim_nil);
			TPageEditor_DeleteFloatBaseAndContext(self, floatbase_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_SCROLL:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
				&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		if (block_pix){
			TPageEditor_DeleteMarker(self, marker_pix, marker_inline_pix);
			parent_pix = TPageEditor_DeleteScroll(self, block_pix, &prev_pix, &next_pix);
			if (prev_pix && next_pix)
				TPageEditor_MergeAnonBox(self, prev_pix, next_pix);
			else if (!prev_pix && !next_pix)
				TPageEditor_DeleteEmptyAnonBox(self, parent_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		TPageEditor_UnbindElementAndBlock(self, in_element_pix,
				&block_pix, &anon_inline_pix, &marker_pix, &marker_inline_pix);
		if (block_pix){
			TPageEditor_DeleteMarker(self, marker_pix, marker_inline_pix);
			floatbase_pix = TPageEditor_DeleteScroll(self, block_pix, slim_nil, slim_nil);
			TPageEditor_DeleteFloatBaseAndContext(self, floatbase_pix);
		}
		if (anon_inline_pix)
			TPageEditor_DeleteAnonInline(self, anon_inline_pix);
		break;
	case SLIM_EDITOR_BIND_OPTION:
	case SLIM_EDITOR_BIND_OPTGROUP:
		element = TPageEditor_LocateItem(self, in_element_pix);
		element->fBindType = SLIM_EDITOR_BIND_NONE;
		element->fBox = slim_pix_nil;
		TPageEditor_UnlocateItem(self, in_element_pix);
		break;
	case SLIM_EDITOR_BIND_LINEBREAK:
		element = TPageEditor_LocateItem(self, in_element_pix);
		element->fBindType = SLIM_EDITOR_BIND_NONE;
		box_pix = element->fBox;
		element->fBox = slim_pix_nil;
		TPageEditor_UnlocateItem(self, in_element_pix);
		if (box_pix) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_LINEBREAK);
			para_pix = TPageEditor_ParentItem(self, box_pix);
			TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
			TPageEditor_RemoveItem(self, box_pix);
			TPageEditor_DeleteEmptyParagraph(self, para_pix);
		}
		break;
	case SLIM_EDITOR_BIND_FRAMESET:
		element = TPageEditor_LocateItem(self, in_element_pix);
		element->fBindType = SLIM_EDITOR_BIND_NONE;
		box_pix = element->fBox;
		element->fBox = slim_pix_nil;
		TPageEditor_UnlocateItem(self, in_element_pix);
		if (box_pix) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_FRAMESET);
			SLIM_ASSERT(TPageEditor_FirstChild(self, box_pix) == slim_pix_nil);
			TPageEditor_RemoveItem(self, box_pix);
		}
		break;
	case SLIM_EDITOR_BIND_FRAME:
		element = TPageEditor_LocateItem(self, in_element_pix);
		element->fBindType = SLIM_EDITOR_BIND_NONE;
		box_pix = element->fBox;
		element->fBox = slim_pix_nil;
		TPageEditor_UnlocateItem(self, in_element_pix);
		if (box_pix) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_FRAME);
			SLIM_ASSERT(TPageEditor_FirstChild(self, box_pix) == slim_pix_nil);
			TPageEditor_RemoveItem(self, box_pix);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TPageEditor_ElementDeleteCloseBoxPix(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *element;
	slim_int bind_type;
	slim_pix box_pix, para_pix;
	TEditorItem_Paragraph *para;

	element = TPageEditor_LocateItem(self, in_element_pix);
	bind_type = element->fBindType;
	box_pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_element_pix);

	switch (bind_type){
	case SLIM_EDITOR_BIND_NONE:
		break;
	case SLIM_EDITOR_BIND_ROOT:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_EDITOR_BIND_INLINE:
		if (box_pix) {
			TPageEditor_DeleteCloseInline(self, box_pix);
		}
		break;
	case SLIM_EDITOR_BIND_BLOCK:
	case SLIM_EDITOR_BIND_FLOATBLOCK:
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
	case SLIM_EDITOR_BIND_INLINEBLOCK:
#if 0
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
#endif
	case SLIM_EDITOR_BIND_TCAPTION:
	case SLIM_EDITOR_BIND_TCELL:
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
		para_pix = TPageEditor_LastChild(self, box_pix);
		if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(self, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			para = TPageEditor_LocateItem(self, para_pix);
			SLIM_ASSERT(para->fParaFlag & SLIM_EDITOR_PARA_CLOSED);
			para->fParaFlag &= ~SLIM_EDITOR_PARA_CLOSED;
			TPageEditor_UnlocateItem(self, para_pix);
		}
		break;
	default:
		break;
	}
}

void
TPageEditor_NotifyUnchainElement(TPageEditor *self, slim_pix in_element_pix)
{
	if (self->fNextClickEventElementPix == in_element_pix) {
		self->fNextClickEventElementPix = slim_pix_nil;
		self->fEditorFlag &= ~SLIM_EDITOR_MOUSEDOWNPASSED;
	}
	if (self->fLastMouseDownPix == in_element_pix) {
		self->fLastMouseDownPix = slim_pix_nil;
		self->fEditorFlag &= ~SLIM_EDITOR_MOUSEDRAGGING;
	}
	if (self->fLastMouseMovePix == in_element_pix) {
		self->fLastMouseMovePix = slim_pix_nil;
		self->fPane->fBrowserWindow->fMouseMovePane = slim_nil;
	}
	if (self->fFocusedPluginPix == in_element_pix) {
		self->fFocusedPluginPix = slim_nil;
	}
}

void
TPageEditor_DeleteElement(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *elem;
	TElementStyleClass *style_class;

	SLIM_ASSERT(TPageEditor_FirstChild(self, in_element_pix) == slim_pix_nil);
	TPageEditor_NotifyUnchainElement(self, in_element_pix);
	TPageDepot_NotifyDeleteElement(TPageEditor_PageDepot(self), in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	elem = TPageEditor_LocateItem(self, in_element_pix);
	TElementStyle_Tidy(&elem->fCurrentStyle, style_class);
	TElementStyle_Tidy(&elem->fElementStyle, style_class);
	SLIM_ASSERT(elem->fEventTarget == slim_pix_nil);
	SLIM_ASSERT(elem->fBox == slim_pix_nil);
	TPageEditor_UnlocateItem(self, in_element_pix);
	TPageEditor_RemoveItem(self, in_element_pix);
}

void
TPageEditor_TextNodeDeleteBoxPix(TPageEditor *self, slim_pix in_text_node_pix)
{
	slim_pix text_pix, textfragment_pix, para_pix;
	TEditorItem_TextNode *text_node;
	TEditorItem *item;
	TEditorItem_TextFragment *text_frag;

	if (self->fCurrentSelection.fHead.fPix == in_text_node_pix ||
		self->fCurrentSelection.fTail.fPix == in_text_node_pix)
		TPageEditor_SelectNone(self, slim_false);

	text_node = TPageEditor_LocateItem(self, in_text_node_pix);
	text_pix = text_node->fBox;
	TPageEditor_UnlocateItem(self, in_text_node_pix);

	if (text_pix) {
		para_pix = TPageEditor_ParentItem(self, text_pix);
		TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
		item = TPageEditor_LocateItem(self, text_pix);
		if (TPageEditor_ItemTypeID(self, text_pix) == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT) {
			TPageEditor_FreeContentString(self, item->uTransformedText.fText.off, item->uTransformedText.fText.len);
			textfragment_pix = TPageEditor_FirstChild(self, text_pix);
			while(textfragment_pix != slim_pix_nil) {
				TPageEditor_RemoveItem(self, textfragment_pix);
				textfragment_pix = TPageEditor_FirstChild(self, text_pix);
			}
		} else {
			textfragment_pix = TPageEditor_FirstChild(self, text_pix);
			while (textfragment_pix != slim_pix_nil) {
				text_frag = TPageEditor_LocateItem(self, textfragment_pix);
				/* some text fragment has editor content string */
				if (text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
					TPageEditor_FreeContentString(self, text_frag->fText.off, text_frag->fText.len);
				}
				TPageEditor_UnlocateItem(self, textfragment_pix);
				TPageEditor_RemoveItem(self, textfragment_pix);
				textfragment_pix = TPageEditor_FirstChild(self, text_pix);
			}
		}
		TPageEditor_UnlocateItem(self, text_pix);
		
		TPageEditor_RemoveItem(self, text_pix);
		TPageEditor_DeleteEmptyParagraph(self, para_pix);
	}
	
	text_node = TPageEditor_LocateItem(self, in_text_node_pix);
	text_node->fBox = slim_pix_nil;
	TPageEditor_UnlocateItem(self, in_text_node_pix);
}

void
TPageEditor_NotifyUnchainTextNode(TPageEditor *self, slim_pix in_text_node_pix)
{
	;
}

void
TPageEditor_DeleteTextNode(TPageEditor *self, slim_pix in_text_node_pix)
{
	TEditorItem_TextNode *text_node;

	TPageEditor_NotifyUnchainTextNode(self, in_text_node_pix);
	text_node = TPageEditor_LocateItem(self, in_text_node_pix);
	SLIM_ASSERT(text_node->fBox == slim_pix_nil);
	TPageEditor_UnlocateItem(self, in_text_node_pix);
	TPageEditor_RemoveItem(self, in_text_node_pix);
}

void
TPageEditor_NotifyUnchainNode(TPageEditor *self, slim_pix in_editor_pix)
{
	TPageDepot *depot = TPageEditor_PageDepot(self);
	slim_pix pix;
	slim_int dir;
	TPageEditorTraverse trav;
	TEditorItem *item;

	TPageEditorTraverse_Initialize(&trav, in_editor_pix, SLIM_DOWN);
	for (;;){
		if (TPageEditorTraverse_Visited(&trav, in_editor_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LocateItem(self, pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_ELEMENT:
				TPageEditor_NotifyUnchainElement(self, pix);
				item->uElement.fElementFlag &= ~SLIM_EDITOR_ELEM_MASK_DYNPSD;
				break;
			case SLIM_EDITOR_TYPEID_TEXTNODE:
				TPageEditor_NotifyUnchainTextNode(self, pix);
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}
	if (TPageEditor_ItemTypeID(self, in_editor_pix) == SLIM_EDITOR_TYPEID_ELEMENT)
		TPageDepot_AbortEventByElement(depot, in_editor_pix);
}

slim_pix
TPageEditor_NodeBoxPixAsBeforeThis(TPageEditor *self, slim_pix in_before_this)
{
	/* in_before_this is element or text pix */
	TEditorItem *item;
	TEditorItem_Inline *inline_item;
	TEditorItem_FloatBase *floatbase;
	slim_pix box_pix, inline_pix, floatbase_pix, replaced_pix;
	if (!in_before_this)
		return slim_pix_nil;
	item = TPageEditor_LocateItem(self, in_before_this);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE) {
		box_pix = item->uTextNode.fBox;
		SLIM_ASSERT(box_pix == slim_pix_nil || TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TEXT);
	} else {
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
		switch(item->uElement.fBindType) {
		case SLIM_EDITOR_BIND_NONE:
		case SLIM_EDITOR_BIND_ROOT:
			box_pix = slim_pix_nil;
			break;
		case SLIM_EDITOR_BIND_INLINE:
		case SLIM_EDITOR_BIND_IMAGE:
		case SLIM_EDITOR_BIND_CANVAS:
		case SLIM_EDITOR_BIND_INPUT:
		case SLIM_EDITOR_BIND_IMAGEINPUT:
		case SLIM_EDITOR_BIND_IFRAME:
		case SLIM_EDITOR_BIND_EMBED:
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, item->uElement.fBox) == SLIM_EDITOR_TYPEID_INLINE);
			inline_pix = item->uElement.fBox;
			inline_item = TPageEditor_LocateItem(self, inline_pix);
			box_pix = inline_item->fParagraphItem;
			TPageEditor_UnlocateItem(self, inline_pix);
			break;
		case SLIM_EDITOR_BIND_BLOCK:
			box_pix = item->uElement.fBox;
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
			break;
		case SLIM_EDITOR_BIND_FLOATBLOCK:
		case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
		case SLIM_EDITOR_BIND_INLINEBLOCK:
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, item->uElement.fBox) == SLIM_EDITOR_TYPEID_BLOCK);
			floatbase_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
			floatbase = TPageEditor_LocateItem(self, floatbase_pix);
			box_pix = floatbase->fMark;
			TPageEditor_UnlocateItem(self, floatbase_pix);
			break;
		case SLIM_EDITOR_BIND_BLOCKIMAGE:
		case SLIM_EDITOR_BIND_BLOCKCANVAS:
		case SLIM_EDITOR_BIND_BLOCKEMBED:
		case SLIM_EDITOR_BIND_BLOCKINPUT:
		case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
		case SLIM_EDITOR_BIND_BLOCKIFRAME:
			inline_item = TPageEditor_LocateItem(self, item->uElement.fBox);
			SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
			box_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
			box_pix = TPageEditor_ParentItem(self, box_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
			TPageEditor_UnlocateItem(self, item->uElement.fBox);
			break;
		case SLIM_EDITOR_BIND_FLOATIMAGE:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
		case SLIM_EDITOR_BIND_FLOATCANVAS:
		case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
		case SLIM_EDITOR_BIND_FLOATINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
		case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
		case SLIM_EDITOR_BIND_FLOATIFRAME:
		case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		case SLIM_EDITOR_BIND_FLOATEMBED:
		case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
			inline_pix = item->uElement.fBox;
			inline_item = TPageEditor_LocateItem(self, inline_pix);
			replaced_pix = inline_item->fParagraphItem;
			TPageEditor_UnlocateItem(self, inline_pix);
			floatbase_pix = TPageEditor_ParentItem(self, replaced_pix);
			floatbase_pix = TPageEditor_ParentItem(self, floatbase_pix);
			floatbase_pix = TPageEditor_ParentItem(self, floatbase_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
			floatbase = TPageEditor_LocateItem(self, floatbase_pix);
			box_pix = floatbase->fMark;
			TPageEditor_UnlocateItem(self, floatbase_pix);
			break;
		case SLIM_EDITOR_BIND_TABLE:
			box_pix = item->uElement.fBox;
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
			break;
		case SLIM_EDITOR_BIND_INLINETABLE:
		case SLIM_EDITOR_BIND_FLOATTABLE:
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, item->uElement.fBox) == SLIM_EDITOR_TYPEID_BLOCK);
			floatbase_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
			floatbase_pix = TPageEditor_ParentItem(self, floatbase_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
			floatbase = TPageEditor_LocateItem(self, floatbase_pix);
			box_pix = floatbase->fMark;
			TPageEditor_UnlocateItem(self, floatbase_pix);
			break;
		case SLIM_EDITOR_BIND_TBODY:
		case SLIM_EDITOR_BIND_TROW:
		case SLIM_EDITOR_BIND_TCOLGROUP:
		case SLIM_EDITOR_BIND_TCOL:
			box_pix = item->uElement.fBox;
			break;
		case SLIM_EDITOR_BIND_TCAPTION:
		case SLIM_EDITOR_BIND_TCELL:
			box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
			box_pix = TPageEditor_ParentItem(self, box_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TCELL ||
				TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TCAPTION);
			break;
		case SLIM_EDITOR_BIND_MARQUEE:
		case SLIM_EDITOR_BIND_SCROLL:
			box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
			box_pix = TPageEditor_ParentItem(self, box_pix);
			box_pix = TPageEditor_ParentItem(self, box_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
			break;
		case SLIM_EDITOR_BIND_FLOATMARQUEE:
		case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
		case SLIM_EDITOR_BIND_INLINEMARQUEE:
		case SLIM_EDITOR_BIND_FLOATSCROLL:
		case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
		case SLIM_EDITOR_BIND_INLINESCROLL:
			floatbase_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
			floatbase_pix = TPageEditor_ParentItem(self, floatbase_pix);
			floatbase_pix = TPageEditor_ParentItem(self, floatbase_pix);
			floatbase_pix = TPageEditor_ParentItem(self, floatbase_pix);
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, floatbase_pix) == SLIM_EDITOR_TYPEID_FLOATBASE);
			floatbase = TPageEditor_LocateItem(self, floatbase_pix);
			box_pix = floatbase->fMark;
			TPageEditor_UnlocateItem(self, floatbase_pix);
			break;
		case SLIM_EDITOR_BIND_LINEBREAK:
			box_pix = item->uElement.fBox;
			break;
		case SLIM_EDITOR_BIND_OPTION:
		case SLIM_EDITOR_BIND_OPTGROUP:
			box_pix = slim_pix_nil;
			break;
		default:
			SLIM_ASSERT(slim_false);
			box_pix = slim_pix_nil;
			break;
		}
	}
	TPageEditor_UnlocateItem(self, in_before_this);
	return box_pix;
}
