/*
	slim_editor_item.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* variable */

SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Root = {
	SLIM_EDITOR_TYPEID_ROOT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("ROOT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Context = {
	SLIM_EDITOR_TYPEID_CONTEXT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("CONTEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FloatContext = {
	SLIM_EDITOR_TYPEID_FLOATCONTEXT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FLOATCONTEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_BlockContext = {
	SLIM_EDITOR_TYPEID_BLOCKCONTEXT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("BLOCKCONTEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_InlineContext = {
	SLIM_EDITOR_TYPEID_INLINECONTEXT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INLINECONTEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FrameSet = {
	SLIM_EDITOR_TYPEID_FRAMESET, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FRAMESET"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Frame = {
	SLIM_EDITOR_TYPEID_FRAME, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FRAME"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_IFrame = {
	SLIM_EDITOR_TYPEID_IFRAME, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("IFRAME"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FloatBase = {
	SLIM_EDITOR_TYPEID_FLOATBASE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FLOATBASE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FloatBase_Anonymous = {
	SLIM_EDITOR_TYPEID_FLOATBASE, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FLOATBASE-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FloatRoot = {
	SLIM_EDITOR_TYPEID_FLOATROOT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FLOATROOT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FloatBand = {
	SLIM_EDITOR_TYPEID_FLOATBAND, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FLOATBAND"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Block = {
	SLIM_EDITOR_TYPEID_BLOCK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("BLOCK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Block_Anonymous = {
	SLIM_EDITOR_TYPEID_BLOCK, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("BLOCK-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Table = {
	SLIM_EDITOR_TYPEID_TABLE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TABLE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Table_Anonymous = {
	SLIM_EDITOR_TYPEID_TABLE, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TABLE-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TCaption = {
	SLIM_EDITOR_TYPEID_TCAPTION, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TCAPTION"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TBody = {
	SLIM_EDITOR_TYPEID_TBODY, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TBODY"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TBody_Anonymous = {
	SLIM_EDITOR_TYPEID_TBODY, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TBODY-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TRow = {
	SLIM_EDITOR_TYPEID_TROW, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TROW"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TRow_Anonymous = {
	SLIM_EDITOR_TYPEID_TROW, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TROW-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TCell = {
	SLIM_EDITOR_TYPEID_TCELL, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TCELL"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TCell_Anonymous = {
	SLIM_EDITOR_TYPEID_TCELL, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TCELL-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TCol = {
	SLIM_EDITOR_TYPEID_TCOL, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TCOL"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TColGroup = {
	SLIM_EDITOR_TYPEID_TCOLGROUP, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TCOLGROUP"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TColGroup_Anonymous = {
	SLIM_EDITOR_TYPEID_TCOLGROUP, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TCOLGROUP-ANON"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Paragraph = {
	SLIM_EDITOR_TYPEID_PARAGRAPH, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("PARAGRAPH"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Inline = {
	SLIM_EDITOR_TYPEID_INLINE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INLINE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Inline_Relative = {
	SLIM_EDITOR_TYPEID_INLINE, SLIM_EDITOR_INLINEVARIANT_RELATIVE|SLIM_EDITOR_INLINEVARIANT_HASCONTEXT,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INLINE-RELATIVE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Inline_HasContext = {
	SLIM_EDITOR_TYPEID_INLINE, SLIM_EDITOR_INLINEVARIANT_HASCONTEXT,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INLINE-HASCONTEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Text = {
	SLIM_EDITOR_TYPEID_TEXT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TransformedText = {
	SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TRANSFORMEDTEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Text_NBSP = {
	SLIM_EDITOR_TYPEID_TEXT, SLIM_EDITOR_TEXTVARIANT_NBSP,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Text_SHY = {
	SLIM_EDITOR_TYPEID_TEXT, SLIM_EDITOR_TEXTVARIANT_SHY,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TextFragment = {
	SLIM_EDITOR_TYPEID_TEXTFRAGMENT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXTFRAGMENT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_RTLTextFragment = {
	SLIM_EDITOR_TYPEID_TEXTFRAGMENT, SLIM_EDITOR_TFRAGVARIANT_RTL,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXTFRAGMENT(RTL)"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TextFragment_Editor = {
	SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXTFRAGMENT_EDITOR"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_RTLTextFragment_Editor = {
	SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR, SLIM_EDITOR_TFRAGVARIANT_RTL,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXTFRAGMENT_EDITOR(RTL)"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Image = {
	SLIM_EDITOR_TYPEID_IMAGE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("IMAGE"),
#endif
};
#ifdef SLIM_CONFIG_USE_CANVAS
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Canvas = {
	SLIM_EDITOR_TYPEID_CANVAS, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("CANVAS"),
#endif
};
#endif /* SLIM_CONFIG_USE_CANVAS */
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Input = {
	SLIM_EDITOR_TYPEID_INPUT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INPUT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Prog = {
	SLIM_EDITOR_TYPEID_PROGRESS, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("PROGRESS"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Embed = {
	SLIM_EDITOR_TYPEID_EMBED, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("EMBED"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_FloatMark = {
	SLIM_EDITOR_TYPEID_FLOATMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("FLOATMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_AbsoluteMark = {
	SLIM_EDITOR_TYPEID_ABSOLUTEMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("ABSOLUTEMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_DelayedFormatMark = {
	SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("DELAYEDFORMATMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_LineBreak = {
	SLIM_EDITOR_TYPEID_LINEBREAK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("LINEBREAK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_OpenInline = {
	SLIM_EDITOR_TYPEID_OPENINLINE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("OPENINLINE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_CloseInline = {
	SLIM_EDITOR_TYPEID_CLOSEINLINE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("CLOSEINLINE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_CloseInlineBGMark = {
	SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("CLOSEINLINEBGMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_LineBGMark = {
	SLIM_EDITOR_TYPEID_LINEBGMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("LINEBGMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_InlineBGGap = {
	SLIM_EDITOR_TYPEID_INLINEBGGAP, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INLINEBGGAP"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_InlineBlockMark = {
	SLIM_EDITOR_TYPEID_INLINEBLOCKMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("INLINEBLOCKMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Marker = {
	SLIM_EDITOR_TYPEID_MARKER, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("MARKER"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_MarkerMark = {
	SLIM_EDITOR_TYPEID_MARKERMARK, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("MARKERMARK"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Element = {
	SLIM_EDITOR_TYPEID_ELEMENT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("ELEMENT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_ElementBefore = {
	SLIM_EDITOR_TYPEID_ELEMENT, SLIM_EDITOR_ELEMVARIANT_BEFORE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("ELEMENT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_ElementAfter = {
	SLIM_EDITOR_TYPEID_ELEMENT, SLIM_EDITOR_ELEMVARIANT_AFTER,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("ELEMENT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_ReplacedElement = {
	SLIM_EDITOR_TYPEID_ELEMENT, SLIM_EDITOR_ELEMVARIANT_REPLACED,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("ELEMENT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_TextNode = {
	SLIM_EDITOR_TYPEID_TEXTNODE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("TEXTNODE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_LineRoot = {
	SLIM_EDITOR_TYPEID_LINEROOT, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("LINEROOT"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Line = {
	SLIM_EDITOR_TYPEID_LINE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("LINE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Marquee = {
	SLIM_EDITOR_TYPEID_MARQUEE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("MARQUEE"),
#endif
};
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Scroll = {
	SLIM_EDITOR_TYPEID_SCROLL, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("SCROLL"),
#endif
};

SLIM_ROM TEditorItemType*
TEditorItemTypeByID(slim_int in_type_id, slim_int in_var_flag)
{
	switch (in_type_id) {
	case SLIM_EDITOR_TYPEID_TEXT:
		if (in_var_flag & SLIM_EDITOR_TEXTVARIANT_NBSP) {
			return &cSlim_EditorType_Text_NBSP;
		} else if (in_var_flag & SLIM_EDITOR_TEXTVARIANT_SHY) {
			return &cSlim_EditorType_Text_SHY;
		} else {
			SLIM_ASSERT(in_var_flag == SLIM_FLAG_NONE);
			return &cSlim_EditorType_Text;
		}
	default:
		/* Ugh!: other type */
		return slim_nil;
	}
}
/* API */
#ifndef SLIM_CONFIG_POINTER_MEMNODE
slim_int
TPageEditor_ItemTypeID(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem *item;
	slim_int type;

	item = TPageEditor_LocateItem(self, in_pix);
	type = item->uObject.fType->fID;
	TPageEditor_UnlocateItem(self, in_pix);
	return type;
}
slim_int
TPageEditor_ItemVariantFlag(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem *item;
	slim_int type;

	item = TPageEditor_LocateItem(self, in_pix);
	type = item->uObject.fType->fVariantFlag;
	TPageEditor_UnlocateItem(self, in_pix);
	return type;
}

slim_int
TPageEditor_ElementBoxTypeID(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Element *element;
	slim_int type;

	element = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT_MSG(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT,
		"TPageEditor_ElementBoxTypeID(): Not an element.");
	type = TPageEditor_ItemTypeID(self, element->fBox);
	TPageEditor_UnlocateItem(self, in_pix);
	return type;
}

slim_pix
TPageEditor_ElementBoxPix(TPageEditor*self, slim_pix in_pix)
{
	TEditorItem_Element *element;
	slim_pix pix;

	element = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT_MSG(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT ||
		element->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE, "TPageEditor_ElementBoxPix(): Not an element.");
	pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_pix);
	return pix;
}

slim_int
TPageEditor_ElementBindType(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Element *element;
	slim_int type;

	element = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT_MSG(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT,
		"TPageEditor_ElementBoxTypeID(): Not an element.");
	type = element->fBindType;
	TPageEditor_UnlocateItem(self, in_pix);
	return type;
}
#endif /* end SLIM_CONFIG_POINTER_MEMNODE */

slim_bool
TPageEditor_IsItemTypeID_Text(TPageEditor *self, slim_pix in_pix)
{
	slim_int type;

	type = TPageEditor_ItemTypeID(self, in_pix);
	if ((type == SLIM_EDITOR_TYPEID_TEXT)
		|| (type == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT)) {
		return slim_true;
	} else {
		return slim_false;
	}
}

slim_pix
TPageEditor_NewRoot(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_Root *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Root));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Root;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity,
		slim_pix in_element_pix)
{
	slim_pix pix;
	TEditorItem_Context *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Context));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Context;
		item->fContextFlag = in_flag;
		item->fZOrder = in_z_order;
		item->fOpacity = in_opacity;
		item->fElementPix = in_element_pix;
		item->fScrollPix = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewFloatContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity,
		slim_pix in_element_pix)
{
	slim_pix pix;
	TEditorItem_FloatContext *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_FloatContext));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_FloatContext;
		item->fContextFlag = in_flag;
		item->fZOrder = in_z_order;
		item->fOpacity = in_opacity;
		item->fElementPix = in_element_pix;
		item->fScrollPix = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewBlockContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity,
		slim_pix in_element_pix, slim_pix in_block_pix)
{
	slim_pix pix;
	TEditorItem_BlockContext *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_BlockContext));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_BlockContext;
		item->fContextFlag = in_flag;
		item->fZOrder = in_z_order;
		item->fOpacity = in_opacity;
		item->fElementPix = in_element_pix;
		item->fScrollPix = slim_pix_nil;
		item->fBlockPix = in_block_pix;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewInlineContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity,
		slim_pix in_element_pix, slim_pix in_block_pix, slim_pix in_inline_pix)
{
	slim_pix pix;
	TEditorItem_InlineContext *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_InlineContext));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_InlineContext;
		item->fContextFlag = in_flag;
		item->fZOrder = in_z_order;
		item->fOpacity = in_opacity;
		item->fElementPix = in_element_pix;
		item->fScrollPix = slim_pix_nil;
		item->fBlockPix = in_block_pix;
		item->fInlinePix = in_inline_pix;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewFrameSet(TPageEditor *self, slim_pix in_page_frameset_pix)
{
	slim_pix pix;
	TEditorItem_FrameSet *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_FrameSet));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_FrameSet;
		item->fPageFrameSet = in_page_frameset_pix;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewFrame(TPageEditor *self, slim_pix in_page_frame_pix)
{
	TEditorItem_Frame *item;
	slim_pix pix;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Frame));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Frame;
		item->fPageFrame = in_page_frame_pix;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewIFrame(TPageEditor *self, slim_pix in_inline, slim_pix in_page_frame_pix)
{
	slim_pix pix;
	TEditorItem_IFrame *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_IFrame));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_IFrame;
		item->fInline = in_inline;
		item->fPageFrame = in_page_frame_pix;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewFloatBase(TPageEditor *self, slim_pix in_band_root_pix, slim_int in_variant_flag, slim_int in_fb_flag)
{
	slim_pix pix;
	TEditorItem_FloatBase *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_FloatBase));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_FloatBase_Anonymous;
		else
			item->fType = &cSlim_EditorType_FloatBase;
		item->fFlag = in_fb_flag;
		item->fContext = slim_pix_nil;
		item->fFloatBand = in_band_root_pix;
		item->fX = 0; item->fY = 0;
		item->fCoordRelativeTo = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewFloatRoot(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_FloatRoot *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_FloatRoot));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_FloatRoot;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewFloatBand(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_FloatBand *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_FloatBand));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_FloatBand;
		item->fBandFlag = SLIM_FLAG_NONE;
		item->fLeft = SLIM_INT_MIN; item->fRight = SLIM_INT_MAX;
		item->fTop = SLIM_INT_MIN; item->fHeight = -1;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewBlock(TPageEditor *self, slim_int in_block_type, slim_int in_variant_flag)
{
	slim_pix pix;
	TEditorItem_Block *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Block));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_Block_Anonymous;
		else
			item->fType = &cSlim_EditorType_Block;
		item->fBlockType = in_block_type;
		item->fBlockFlag = SLIM_FLAG_NONE;
		item->fStyle.fWidth = 0;
		item->fStyle.fMargin[SLIM_STYLE_TOP] = 0; item->fStyle.fMargin[SLIM_STYLE_RIGHT] = 0;
		item->fStyle.fMargin[SLIM_STYLE_BOTTOM] = 0; item->fStyle.fMargin[SLIM_STYLE_LEFT] = 0;
		item->fStyleEx = slim_pix_nil;
		item->fDisplayStyleEx = slim_pix_nil;
		item->fInfoEx = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTable(TPageEditor *self, slim_int in_variant_flag)
{
	slim_pix pix;
	TEditorItem_Table *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Table));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_Table_Anonymous;
		else
			item->fType = &cSlim_EditorType_Table;
		item->fInfoEx = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTCaption(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_TCaption *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TCaption));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_TCaption;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTBody(TPageEditor *self, slim_int in_variant_flag)
{
	slim_pix pix;
	TEditorItem_TBody *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TBody));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_TBody_Anonymous;
		else
			item->fType = &cSlim_EditorType_TBody;
		item->fGroupType = SLIM_EDITOR_TGROUP_TBODY;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTRow(TPageEditor *self, slim_int in_variant_flag)
{
	slim_pix pix;
	TEditorItem_TRow *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TRow));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_TRow_Anonymous;
		else
			item->fType = &cSlim_EditorType_TRow;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTCell(TPageEditor *self, slim_int in_variant_flag)
{
	slim_pix pix;
	TEditorItem_TCell *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TCell));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_TCell_Anonymous;
		else
			item->fType = &cSlim_EditorType_TCell;
		item->fRowSpan = 1; item->fColSpan = 1;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTCol(TPageEditor *self, TEditorItem_TCol *in_info)
{
	slim_pix pix;
	TEditorItem_TCol *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TCol));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_info == slim_nil) {
			item->fSpan = 1;
			item->fMultiWidth = -1;
		} else {
			*item = *in_info;
		}
		item->fType = &cSlim_EditorType_TCol;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTColGroup(TPageEditor *self, TEditorItem_TColGroup *in_info, slim_int in_variant_flag)
{
	slim_pix pix;
	TEditorItem_TColGroup *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TColGroup));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		if (in_info == slim_nil) {
			item->fSpan = 1;
			item->fMultiWidth = -1;
		} else {
			*item = *in_info;
		}
		if (in_variant_flag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
			item->fType = &cSlim_EditorType_TColGroup_Anonymous;
		else
			item->fType = &cSlim_EditorType_TColGroup;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewParagraph(TPageEditor *self, slim_pix in_line_root_pix)
{
	slim_pix pix;
	TEditorItem_Paragraph *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Paragraph));
	if (pix) {
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Paragraph;
		item->fLineList = in_line_root_pix;
		item->fInfoEx = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewInline(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_Inline *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Inline));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Inline;
		item->fStyleEx = slim_pix_nil;
		item->fDisplayStyleEx = slim_pix_nil;
		item->fParagraphItem = slim_pix_nil;
		item->fInlineContext = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewRelativeInline(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_Inline *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Inline));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Inline_Relative;
		item->fStyleEx = slim_pix_nil;
		item->fDisplayStyleEx = slim_pix_nil;
		item->fParagraphItem = slim_pix_nil;
		item->fInlineContext = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

void
TPageEditor_Inline_SetHasContext(TPageEditor *self, slim_pix in_pix, slim_bool in_has_context)
{
	TEditorItem_Inline *item;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_INLINE);
	item = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(in_has_context || !(item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE));
	if (!(item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE)) {
		if (in_has_context) {
			item->fType = &cSlim_EditorType_Inline_HasContext;
		} else {
			item->fType = &cSlim_EditorType_Inline;
		}
	}
	TPageEditor_UnlocateItem(self, in_pix);
}

slim_pix
TPageEditor_NewText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TEditorItem *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Text));

	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->uText.fType = &cSlim_EditorType_Text;
		item->uText.fTextNode = slim_pix_nil;
		item->uText.fInline = in_inline;
#ifdef SLIM_CONFIG_DEBUG
		item->uText.fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->uObject.fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTransformedText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TEditorItem *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TransformedText));

	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->uTransformedText.fType = &cSlim_EditorType_TransformedText;
		item->uTransformedText.fText.off = in_off;
		item->uTransformedText.fText.len = in_len;
		item->uTransformedText.fInline = in_inline;
#ifdef SLIM_CONFIG_DEBUG
		item->uTransformedText.fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->uObject.fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewNBSPText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TEditorItem_Text *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Text));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Text_NBSP;
		item->fTextNode = slim_pix_nil; 
		item->fInline = in_inline;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewSHYText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TEditorItem_Text *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Text));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Text_SHY;
		item->fTextNode = slim_pix_nil; 
		item->fInline = in_inline;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

void
TPageEditor_Text_OffLen(TPageEditor *self, slim_pix in_text_pix, slim_int *out_off, slim_int *out_len)
{
	TEditorItem *item;
	TEditorItem_TextNode *text_node;
	slim_pix text_node_pix;
	slim_int off, len;

	off = 0; len = 0;
	item = TPageEditor_LocateItem(self, in_text_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TEXT:
		text_node_pix = item->uText.fTextNode;
		text_node = TPageEditor_LocateItem(self, text_node_pix);
		off = text_node->fText.off;
		len = text_node->fText.len;
		TPageEditor_UnlocateItem(self, text_node_pix);
		break;
	case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
		off = item->uTransformedText.fText.off;
		len = item->uTransformedText.fText.len;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageEditor_UnlocateItem(self, in_text_pix);

	if (out_off) {
		*out_off = off;
	}
	if (out_len) {
		*out_len = len;
	}
}

void
TPageEditor_Text_OutlineOffLen(TPageEditor *self, slim_pix in_text_pix, slim_int *out_off, slim_int *out_len)
{
	TEditorItem *item;
	TEditorItem_TextNode *text_node;
	slim_pix text_node_pix = slim_pix_nil;
	slim_int off, len;

	SLIM_ASSERT(in_text_pix != slim_pix_nil);
	off = 0; len = 0;
	item = TPageEditor_LocateItem(self, in_text_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TEXT:
		text_node_pix = item->uText.fTextNode;
		break;
	case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
		text_node_pix = TPageEditor_BoxToElement(self, in_text_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageEditor_UnlocateItem(self, in_text_pix);
	SLIM_ASSERT(text_node_pix != slim_pix_nil);
	text_node = TPageEditor_LocateItem(self, text_node_pix);
	off = text_node->fText.off;
	len = text_node->fText.len;
	TPageEditor_UnlocateItem(self, text_node_pix);

	if (out_off)
		*out_off = off;
	if (out_len)
		*out_len = len;
}

slim_pix
TPageEditor_NewTextFragment(TPageEditor *self, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TEditorItem_TextFragment *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TextFragment));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_TextFragment;
		item->fText.off = in_off;
		item->fText.len = in_len;
		item->fX = 0;
		item->fY = SLIM_INT_MIN; /* Ugh! dirty Y position used by CollectElementRect */
		item->fWidth = 0; item->fHeight = 0;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewTextFragment_Editor(TPageEditor *self, slim_int in_off, slim_int in_len, slim_int in_outline_off, slim_int in_outline_len)
{
	slim_pix pix;
	TEditorItem_TextFragment_Editor *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TextFragment_Editor));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_TextFragment_Editor;
		item->fText.off = in_off;
		item->fText.len = in_len;
		item->fX = 0;
		item->fY = SLIM_INT_MIN; /* Ugh! dirty Y position used by CollectElementRect */
		item->fWidth = 0; item->fHeight = 0;
		item->fOutlineText.off = in_outline_off;
		item->fOutlineText.len = in_outline_len;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

#ifdef SLIM_CONFIG_USE_BIDI
slim_pix
TPageEditor_NewRTLTextFragment(TPageEditor *self, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TEditorItem_TextFragment *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TextFragment));
	if (pix) {
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_RTLTextFragment;
		item->fText.off = in_off;
		item->fText.len = in_len;
		item->fX = 0;
		item->fY = SLIM_INT_MIN; /* Ugh! dirty Y position used by CollectElementRect */
		item->fWidth = 0; item->fHeight = 0;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewRTLTextFragment_Editor(TPageEditor *self, slim_int in_off, slim_int in_len, slim_int in_outline_off, slim_int in_outline_len)
{
	slim_pix pix;
	TEditorItem_TextFragment_Editor *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TextFragment_Editor));
	if (pix) {
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_RTLTextFragment_Editor;
		item->fText.off = in_off;
		item->fText.len = in_len;
		item->fX = 0;
		item->fY = SLIM_INT_MIN; /* Ugh! dirty Y position used by CollectElementRect */
		item->fWidth = 0; item->fHeight = 0;
		item->fOutlineText.off = in_outline_off;
		item->fOutlineText.len = in_outline_len;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

void
TPageEditor_ChangeTextFragmentDir(TPageEditor *self, slim_pix in_pix, slim_bool in_rtl)
{
	TEditorItem *item;
	SLIM_ASSERT(in_pix != slim_pix_nil);

	item = TPageEditor_LocateItem(self, in_pix);
	if (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		if (in_rtl) {
			item->uTextFragment.fType = &cSlim_EditorType_RTLTextFragment;
		} else {
			item->uTextFragment.fType = &cSlim_EditorType_TextFragment;
		}
	} else if (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
		if (in_rtl) {
			item->uTextFragment_Editor.fType = &cSlim_EditorType_RTLTextFragment_Editor;
		} else {
			item->uTextFragment_Editor.fType = &cSlim_EditorType_TextFragment_Editor;
		}
	} else {
		SLIM_ASSERT(slim_false);
	}
	TPageEditor_UnlocateItem(self, in_pix);
}
#endif /* SLIM_CONFIG_USE_BIDI */

void
TPageEditor_TextFragment_SetOffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int in_off, slim_int in_len)
{
	TEditorItem *item;
	item = TPageEditor_LocateItem(self, in_textfrag_pix);
	item->uTextFragmentBase.fText.off = in_off;
	item->uTextFragmentBase.fText.len = in_len;
	TPageEditor_UnlocateItem(self, in_textfrag_pix);
}

void
TPageEditor_TextFragment_OffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int *out_off, slim_int *out_len)
{
	TEditorItem *item;
	slim_int off, len;
	off = 0; len = 0;
	item = TPageEditor_LocateItem(self, in_textfrag_pix);
	off = item->uTextFragmentBase.fText.off;
	len = item->uTextFragmentBase.fText.len;
	TPageEditor_UnlocateItem(self, in_textfrag_pix);

	if (out_off) {
		*out_off = off;
	}
	if (out_len) {
		*out_len = len;
	}
}

void
TPageEditor_TextFragment_OutlineOffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int *out_off, slim_int *out_len)
{
	slim_int off, len;
	TEditorItem *item;
	off = 0; len = 0;
	item = TPageEditor_LocateItem(self, in_textfrag_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		off = item->uTextFragment.fText.off;
		len = item->uTextFragment.fText.len;
	} else if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
		off = item->uTextFragment_Editor.fOutlineText.off;
		len = item->uTextFragment_Editor.fOutlineText.len;
	} else {
		SLIM_ASSERT(slim_false);
		TPageEditor_UnlocateItem(self, in_textfrag_pix);
		return;
	}
	TPageEditor_UnlocateItem(self, in_textfrag_pix);

	if (out_off) {
		*out_off = off;
	}
	if (out_len) {
		*out_len = len;
	}
}

void
TPageEditor_TextFragment_SetOutlineOffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int in_off, slim_int in_len)
{
	TEditorItem *item;
	item = TPageEditor_LocateItem(self, in_textfrag_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
		item->uTextFragment.fText.off = in_off;
		item->uTextFragment.fText.len = in_len;
	} else if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
		item->uTextFragment_Editor.fOutlineText.off = in_off;
		item->uTextFragment_Editor.fOutlineText.len = in_len;
	} else {
		SLIM_ASSERT(slim_false);
	}
	TPageEditor_UnlocateItem(self, in_textfrag_pix);
}

slim_pix
TPageEditor_NewImage(TPageEditor *self, slim_pix in_inline, slim_pix in_page_image)
{
	slim_pix pix;
	TEditorItem_Image *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Image));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Image;
		item->fInline = in_inline;
		item->fPageImage = in_page_image;
		item->fEditorImageFlag = SLIM_FLAG_NONE;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

#ifdef SLIM_CONFIG_USE_CANVAS
slim_pix
TPageEditor_NewCanvas(TPageEditor *self, slim_pix in_inline, slim_pix in_page_canvas)
{
	slim_pix pix;
	TEditorItem_Canvas *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Canvas));
	if (pix) {
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Canvas;
		item->fInline = in_inline;
		item->fPageCanvas = in_page_canvas;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount) {
			self->fItemCount[item->fType->fID]++;
		}
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}
#endif /* SLIM_CONFIG_USE_CANVAS */

slim_pix
TPageEditor_NewInput(TPageEditor *self, slim_pix in_inline, slim_pix in_page_input)
{
	slim_pix pix;
	TEditorItem_Input *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Input));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Input;
		item->fInline = in_inline;
		item->fPageInput = in_page_input;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewProg(TPageEditor *self, slim_pix in_inline, slim_pix in_page_prog)
{
	slim_pix pix;
	TEditorItem_Prog *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Prog));
	if (pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Prog;
		item->fInline = in_inline;
		item->fPageProg = in_page_prog;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewEmbed(TPageEditor *self, slim_pix in_inline, slim_pix in_page_embed)
{
	slim_pix pix;
	TEditorItem_Embed *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Embed));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Embed;
		item->fInline = in_inline;
		item->fPageEmbed = in_page_embed;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewFloatMark(TPageEditor *self, slim_int in_align)
{
	slim_pix pix;
	TEditorItem_FloatMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_FloatMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_FloatMark;
		item->fFloatMarkFlag = SLIM_FLAG_NONE;
		item->fAlign = in_align;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewAbsoluteMark(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_AbsoluteMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_AbsoluteMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_AbsoluteMark;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewDelayedFormatMark(TPageEditor *self, slim_pix in_context_pix)
{
	slim_pix pix;
	TEditorItem_DelayedFormatMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_DelayedFormatMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_DelayedFormatMark;
		item->fContext = in_context_pix;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewElement(TPageEditor *self, TElementStyle *in_style, TElementStyle *in_cur_style)
{
	slim_pix pix;
	TEditorItem_Element *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Element));
	if (pix){
		item = TPageEditor_LockItem(self, pix);
		item->fType = &cSlim_EditorType_Element;
		item->fBindType = SLIM_EDITOR_BIND_NONE;
		item->fCursorEnum = SLIM_STYLE_ENUM_AUTO;
		item->fElementFlag = SLIM_FLAG_NONE;
		TElementStyle_Initialize(&item->fElementStyle, TPageEditor_ElementStyleClass(self));
		TElementStyle_Initialize(&item->fCurrentStyle, TPageEditor_ElementStyleClass(self));
		if (in_style){
			if (!TElementStyle_Copy(&item->fElementStyle, in_style, TPageEditor_ElementStyleClass(self)))
				goto error_exit;
		}
		if (in_cur_style){
			if (!TElementStyle_Copy(&item->fCurrentStyle, in_cur_style, TPageEditor_ElementStyleClass(self)))
				goto error_exit;
		}
		item->fBox = slim_pix_nil;
		item->fEventTarget = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
		item->fDebugOutlinePix = slim_pix_nil;
#endif
		TPageEditor_UnlockItem(self, pix);
	}
	return pix;
error_exit:
	TPageEditor_UnlockItem(self, pix);
	return slim_pix_nil;
}

slim_pix
TPageEditor_NewPseudoElement(TPageEditor *self, TElementStyle *in_style, TElementStyle *in_cur_style,
							 slim_int in_pseudo_id)
{
	slim_pix pix;
	TEditorItem_Element *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Element));
	if (pix){
		item = TPageEditor_LockItem(self, pix);
		switch (in_pseudo_id) {
		case SLIM_TKID_CSSPD_before:
			item->fType = &cSlim_EditorType_ElementBefore;
			break;
		default:
			SLIM_ASSERT(slim_false);
			/* fall through */
		case SLIM_TKID_CSSPD_after:
			item->fType = &cSlim_EditorType_ElementAfter;
			break;
		}
		item->fBindType = SLIM_EDITOR_BIND_NONE;
		item->fCursorEnum = SLIM_STYLE_ENUM_AUTO;
		item->fElementFlag = SLIM_FLAG_NONE;
		TElementStyle_Initialize(&item->fElementStyle, TPageEditor_ElementStyleClass(self));
		TElementStyle_Initialize(&item->fCurrentStyle, TPageEditor_ElementStyleClass(self));
		if (in_style){
			if (!TElementStyle_Copy(&item->fElementStyle, in_style, TPageEditor_ElementStyleClass(self)))
				goto error_exit;
		}
		if (in_cur_style){
			if (!TElementStyle_Copy(&item->fCurrentStyle, in_cur_style, TPageEditor_ElementStyleClass(self)))
				goto error_exit;
		}
		item->fBox = slim_pix_nil;
		item->fEventTarget = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlockItem(self, pix);
	}
	return pix;
error_exit:
	TPageEditor_UnlockItem(self, pix);
	return slim_pix_nil;
}

slim_pix
TPageEditor_NewTextNode(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_TextNode *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_TextNode));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_TextNode;
		item->fBox = slim_pix_nil;
		item->fText.off = 0;
		item->fText.len = 0;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}

	return pix;
}

slim_pix
TPageEditor_NewLineBreak(TPageEditor *self, slim_pix in_inline, slim_int in_clear)
{
	slim_pix pix;
	TEditorItem_LineBreak *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_LineBreak));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_LineBreak;
		item->fInline = in_inline;
		item->fClear = (slim_short)in_clear;
		item->fImplicitlyBroken = 0;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewOpenInline(TPageEditor *self, slim_pix in_inline)
{
	slim_pix pix;
	TEditorItem_OpenInline *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_OpenInline));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_OpenInline;
		item->fInline = in_inline;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
		item->fCloseInline = slim_pix_nil;
		item->fBGRight = SLIM_INT_MIN;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewCloseInline(TPageEditor *self, slim_pix in_inline)
{
	slim_pix pix;
	TEditorItem_CloseInline *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_CloseInline));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_CloseInline;
		item->fInline = in_inline;
		TRect_SetXYWH(&item->fRect, 0, SLIM_INT_MIN, 0, 0); /* Ugh! dirty Y position used by CollectElementRect */
		item->fBGLeft = SLIM_INT_MAX;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewCloseInlineBGMark(TPageEditor *self, slim_pix in_close_inline)
{
	slim_pix pix;
	TEditorItem_CloseInlineBGMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_CloseInlineBGMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_CloseInlineBGMark;
		item->fCloseInline = in_close_inline;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewLineBGMark(TPageEditor *self, slim_pix in_inline)
{
	slim_pix pix;
	TEditorItem_LineBGMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_LineBGMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_LineBGMark;
		item->fInline = in_inline;
		item->fLine = slim_pix_nil;
		item->fY = item->fHeight = 0;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewInlineBGGap(TPageEditor *self, slim_int in_left, slim_int in_right)
{
	slim_pix pix;
	TEditorItem_InlineBGGap *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_InlineBGGap));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_InlineBGGap;
		item->fLeft = in_left;
		item->fRight = in_right;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewInlineBlockMark(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_InlineBlockMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_InlineBlockMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_InlineBlockMark;
		item->fFloatBase = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewMarker(TPageEditor *self, slim_pix in_inline, slim_int in_value, slim_pix in_page_image)
{
	slim_pix pix;
	TEditorItem_Marker *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Marker));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Marker;
		item->fInline = in_inline;
		TRect_SetXYWH(&item->fRect, 0, 0, 0, 0);
		item->fSymbol = SLIM_STYLE_ENUM_DISC;
		item->fMarkerFlag = SLIM_FLAG_NONE;
		item->fValue = in_value;
		item->fPageImage = in_page_image;
		item->fMark = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewMarkerMark(TPageEditor *self, slim_pix in_marker_pix)
{
	slim_pix pix;
	TEditorItem_MarkerMark *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_MarkerMark));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_MarkerMark;
		item->fMarker = in_marker_pix;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewLineRoot(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_LineRoot *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_LineRoot));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_LineRoot;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewLine(TPageEditor *self, TEditorItem_Line *in_param)
{
	slim_pix pix;
	TEditorItem_Line *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Line));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		*item = *in_param;
		item->fType = &cSlim_EditorType_Line;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewMarquee(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_Marquee *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Marquee));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Marquee;
		item->fPrevScroll = pix;
		item->fNextScroll = slim_pix_nil;
		item->fParentScroll = slim_pix_nil;
		item->fFirstChildScroll = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_NewScroll(TPageEditor *self)
{
	slim_pix pix;
	TEditorItem_Scroll *item;

	pix = TPageEditor_NewItem(self, sizeof(TEditorItem_Scroll));
	if (pix){
		item = TPageEditor_LocateItem(self, pix);
		item->fType = &cSlim_EditorType_Scroll;
		item->fPrevScroll = pix;
		item->fNextScroll = slim_pix_nil;
		item->fParentScroll = slim_pix_nil;
		item->fFirstChildScroll = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG
		item->fDebugName = SLIM_T("");
		if (self->fItemCount)
			self->fItemCount[item->fType->fID]++;
#endif
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

TEditorStyle_BlockEx *
TPageEditor_LockBlockStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fStyleEx)
		style = TEditorStyleExVarBag_LockItem(&self->fVarBag, block->fStyleEx);
	else 
		style = (TEditorStyle_BlockEx*)&cSlim_Editor_DefBlockStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_InlineEx *
TPageEditor_LockInlineStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *style;

	inline_item = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	if (inline_item->fStyleEx)
		style = TEditorStyleExVarBag_LockItem(&self->fVarBag, inline_item->fStyleEx);
	else
		style = (TEditorStyle_InlineEx*)&cSlim_Editor_DefInlineStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_BlockDisplayEx *
TPageEditor_LockBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockDisplayEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fDisplayStyleEx)
		style = TEditorStyleExVarBag_LockItem(&self->fVarBag, block->fDisplayStyleEx);
	else
		style = (TEditorStyle_BlockDisplayEx*)&cSlim_Editor_DefBlockDisplayStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_InlineDisplayEx *
TPageEditor_LockInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineDisplayEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_INLINE);
	inline_item = TPageEditor_LocateItem(self, in_pix);
	if (inline_item->fDisplayStyleEx)
		style = TEditorStyleExVarBag_LockItem(&self->fVarBag, inline_item->fDisplayStyleEx);
	else
		style = (TEditorStyle_InlineDisplayEx*)&cSlim_Editor_DefInlineDisplayStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_TCellEx *
TPageEditor_LockTCellStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;
	TEditorStyle_TCellEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fStyleEx)
		style = TEditorStyleExVarBag_LockItem(&self->fVarBag, tcell->fStyleEx);
	else
		style = (TEditorStyle_TCellEx*)&cSlim_Editor_DefTCellStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_TCellDisplayEx *
TPageEditor_LockTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;
	TEditorStyle_TCellDisplayEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fDisplayStyleEx)
		style = TEditorStyleExVarBag_LockItem(&self->fVarBag, tcell->fDisplayStyleEx);
	else
		style = (TEditorStyle_TCellDisplayEx*)&cSlim_Editor_DefTCellDisplayStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_BlockEx *
TPageEditor_LocateBlockStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fStyleEx)
		style = TEditorStyleExVarBag_LocateItem(&self->fVarBag, block->fStyleEx);
	else
		style = (TEditorStyle_BlockEx*)&cSlim_Editor_DefBlockStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_InlineEx *
TPageEditor_LocateInlineStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *style;

	inline_item = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	if (inline_item->fStyleEx)
		style = TEditorStyleExVarBag_LocateItem(&self->fVarBag, inline_item->fStyleEx);
	else
		style = (TEditorStyle_InlineEx*)&cSlim_Editor_DefInlineStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_BlockDisplayEx *
TPageEditor_LocateBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockDisplayEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fDisplayStyleEx)
		style = TEditorStyleExVarBag_LocateItem(&self->fVarBag, block->fDisplayStyleEx);
	else
		style = (TEditorStyle_BlockDisplayEx*)&cSlim_Editor_DefBlockDisplayStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_InlineDisplayEx *
TPageEditor_LocateInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineDisplayEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_INLINE);
	inline_item = TPageEditor_LocateItem(self, in_pix);
	if (inline_item->fDisplayStyleEx)
		style = TEditorStyleExVarBag_LocateItem(&self->fVarBag, inline_item->fDisplayStyleEx);
	else
		style = (TEditorStyle_InlineDisplayEx*)&cSlim_Editor_DefInlineDisplayStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_TCellEx *
TPageEditor_LocateTCellStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;
	TEditorStyle_TCellEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fStyleEx)
		style = TEditorStyleExVarBag_LocateItem(&self->fVarBag, tcell->fStyleEx);
	else
		style = (TEditorStyle_TCellEx*)&cSlim_Editor_DefTCellStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

TEditorStyle_TCellDisplayEx *
TPageEditor_LocateTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;
	TEditorStyle_TCellDisplayEx *style;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fDisplayStyleEx)
		style = TEditorStyleExVarBag_LocateItem(&self->fVarBag, tcell->fDisplayStyleEx);
	else
		style = (TEditorStyle_TCellDisplayEx*)&cSlim_Editor_DefTCellDisplayStyleEx;
	TPageEditor_UnlocateItem(self, in_pix);
	return style;
}

void
TPageEditor_UnlockBlockStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fStyleEx)
		TEditorStyleExVarBag_UnlockItem(&self->fVarBag, block->fStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlockInlineStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;

	inline_item = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	if (inline_item->fStyleEx)
		TEditorStyleExVarBag_UnlockItem(&self->fVarBag, inline_item->fStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlockBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fDisplayStyleEx)
		TEditorStyleExVarBag_UnlockItem(&self->fVarBag, block->fDisplayStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlockInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_INLINE);
	inline_item = TPageEditor_LocateItem(self, in_pix);
	if (inline_item->fDisplayStyleEx)
		TEditorStyleExVarBag_UnlockItem(&self->fVarBag, inline_item->fDisplayStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlockTCellStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fStyleEx)
		TEditorStyleExVarBag_UnlockItem(&self->fVarBag, tcell->fStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlockTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fDisplayStyleEx)
		TEditorStyleExVarBag_UnlockItem(&self->fVarBag, tcell->fDisplayStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
void
TPageEditor_UnlocateBlockStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fStyleEx)
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, block->fStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlocateInlineStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;

	inline_item = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	if (inline_item->fStyleEx)
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, inline_item->fStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlocateBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fDisplayStyleEx)
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, block->fDisplayStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlocateInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Inline *inline_item;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_INLINE);
	inline_item = TPageEditor_LocateItem(self, in_pix);
	if (inline_item->fDisplayStyleEx)
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, inline_item->fDisplayStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlocateTCellStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fStyleEx)
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, tcell->fStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnlocateTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_TCell *tcell;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_TCELL);
	tcell = TPageEditor_LocateItem(self, in_pix);
	if (tcell->fDisplayStyleEx)
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, tcell->fDisplayStyleEx);
	TPageEditor_UnlocateItem(self, in_pix);
}
#endif /* SLIM_CONFIG_MEMORY_DEBUG */

slim_pix
TPageEditor_NewEditorBlockInfoEx(TPageEditor *self)
{
	slim_pix pix;
	TEditorBlockInfoEx *info;

	pix = TPageEditor_NewItem(self, sizeof(TEditorBlockInfoEx));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	info = TPageEditor_LocateItem(self, pix);
	info->fOverhangWidth = 0; info->fUnderhangWidth = 0;
	info->fOverhangHeight = 0; info->fUnderhangHeight = 0;
	TPageEditor_UnlocateItem(self, pix);
#ifdef SLIM_CONFIG_DEBUG
	if (self->fItemCount)
		self->fItemCount[SLIM_EDITOR_TYPEIDS]++;
#endif
	return pix;
}

slim_bool
TPageEditor_SetBlockOverhangWidth(TPageEditor *self, slim_pix in_pix, slim_int in_oh_width, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *info;
	slim_pix pix;

	out_hang_arg->fOverhangWidthDecreased = slim_false;
	out_hang_arg->fPrevOverhangWidth = -1;

	SLIM_ASSERT(in_oh_width >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	pix = block->fInfoEx;
	TPageEditor_UnlocateItem(self, in_pix);
	if ((pix == slim_pix_nil) && (in_oh_width != 0)) {
		pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		block = TPageEditor_LocateItem(self, in_pix);
		block->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_oh_width >= 0) {
			if (info->fOverhangWidth > in_oh_width)
				out_hang_arg->fOverhangWidthDecreased = slim_true;
			if (info->fOverhangWidth != in_oh_width) {
				out_hang_arg->fPrevOverhangWidth = info->fOverhangWidth;
				info->fOverhangWidth = in_oh_width;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetBlockUnderhangWidth(TPageEditor *self, slim_pix in_pix, slim_int in_uh_width, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *info;
	slim_pix pix;

	out_hang_arg->fUnderhangWidthDecreased = slim_false;
	out_hang_arg->fPrevUnderhangWidth = -1;

	SLIM_ASSERT(in_uh_width >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	pix = block->fInfoEx;
	TPageEditor_UnlocateItem(self, in_pix);
	if ((pix == slim_pix_nil) && (in_uh_width != 0)) {
		pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		block = TPageEditor_LocateItem(self, in_pix);
		block->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_uh_width >= 0) {
			if (info->fUnderhangWidth > in_uh_width)
				out_hang_arg->fUnderhangWidthDecreased = slim_true;
			if (info->fUnderhangWidth != in_uh_width) {
				out_hang_arg->fPrevUnderhangWidth = info->fUnderhangWidth;
				info->fUnderhangWidth = in_uh_width;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetBlockOverhangHeight(TPageEditor *self, slim_pix in_pix, slim_int in_oh_height, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *info;
	slim_pix pix;

	out_hang_arg->fOverhangHeightDecreased = slim_false;
	out_hang_arg->fPrevOverhangHeight = -1;

	SLIM_ASSERT(in_oh_height >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	pix = block->fInfoEx;
	TPageEditor_UnlocateItem(self, in_pix);
	if ((pix == slim_pix_nil) && (in_oh_height != 0)) {
		pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		block = TPageEditor_LocateItem(self, in_pix);
		block->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_oh_height >= 0) {
			if (info->fOverhangHeight > in_oh_height)
				out_hang_arg->fOverhangHeightDecreased = slim_true;
			if (info->fOverhangHeight != in_oh_height) {
				out_hang_arg->fPrevOverhangHeight = info->fOverhangHeight;
				info->fOverhangHeight = in_oh_height;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetBlockUnderhangHeight(TPageEditor *self, slim_pix in_pix, slim_int in_uh_height, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *info;
	slim_pix pix;
	
	out_hang_arg->fUnderhangHeightDecreased = slim_false;
	out_hang_arg->fPrevUnderhangHeight = -1;

	SLIM_ASSERT(in_uh_height >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	pix = block->fInfoEx;
	TPageEditor_UnlocateItem(self, in_pix);
	if ((pix == slim_pix_nil) && (in_uh_height != 0)) {
		pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		block = TPageEditor_LocateItem(self, in_pix);
		block->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_uh_height >= 0) {
			if (info->fUnderhangHeight > in_uh_height)
				out_hang_arg->fUnderhangHeightDecreased = slim_true;
			if (info->fUnderhangHeight != in_uh_height) {
				out_hang_arg->fPrevUnderhangHeight = info->fUnderhangHeight;
				info->fUnderhangHeight = in_uh_height;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_ExpandBlockOverhangHeight(TPageEditor *self, slim_pix in_pix, slim_int in_dv)
{
	TEditorItem_Block *block;
	TEditorItem_Paragraph *paragraph;
	TEditorItem_Table *table;
	TEditorBlockInfoEx *block_info;
	TEditorParagraphInfoEx *para_info;
	slim_int parent_height, new_max_oh_height, relative_oh_height, type;
	slim_pix info_pix, child_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	SLIM_ASSERT(in_dv != 0);
	block = TPageEditor_LocateItem(self, in_pix);
	info_pix = block->fInfoEx;
	parent_height = block->fRect.fHeight;
	TPageEditor_UnlocateItem(self, in_pix);

	if (info_pix == slim_pix_nil) {
		if (in_dv < 0)
			return slim_true;
	} else {
		block_info = TPageEditor_LocateItem(self, info_pix);
		if (block_info->fOverhangHeight > 0 || in_dv < 0) {
			block_info->fOverhangHeight += in_dv;
			if (block_info->fOverhangHeight < 0)
				block_info->fOverhangHeight = 0;
			TPageEditor_UnlocateItem(self, info_pix);
			return slim_true;
		}
		TPageEditor_UnlocateItem(self, info_pix);
	}
	/* old fOverhangHeight was 0 and block height has been shrinked */

	/* Check all children's hangs */
	child_pix = TPageEditor_FirstChild(self, in_pix);
	new_max_oh_height = 0;
	while (child_pix != slim_pix_nil) {
		type = TPageEditor_ItemTypeID(self, child_pix);
		if (type == SLIM_EDITOR_TYPEID_BLOCK) {
			block = TPageEditor_LocateItem(self, child_pix);
			if (block->fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT) {
				TPageEditor_UnlocateItem(self, child_pix);
				child_pix = TPageEditor_NextItem(self, child_pix);
				continue;
			}
			relative_oh_height = block->fRect.fY + block->fRect.fHeight - parent_height;
			if (block->fInfoEx != slim_pix_nil) {
				block_info = TPageEditor_LocateItem(self, block->fInfoEx);
				relative_oh_height += block_info->fOverhangHeight;
				TPageEditor_UnlocateItem(self, block->fInfoEx);
			}
			TPageEditor_UnlocateItem(self, child_pix);
		} else if (type == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			paragraph = TPageEditor_LocateItem(self, child_pix);
			relative_oh_height = paragraph->fRect.fY + paragraph->fRect.fHeight - parent_height;
			if (paragraph->fInfoEx != slim_pix_nil) {
				para_info = TPageEditor_LocateItem(self, paragraph->fInfoEx);
				relative_oh_height += para_info->fOverhangHeight;
				TPageEditor_UnlocateItem(self, paragraph->fInfoEx);
			}
			TPageEditor_UnlocateItem(self, child_pix);
		} else if (type == SLIM_EDITOR_TYPEID_TABLE) {
			table = TPageEditor_LocateItem(self, child_pix);
			relative_oh_height = table->fBoundRectHeight - parent_height;
			if (table->fInfoEx != slim_pix_nil) {
				block_info = TPageEditor_LocateItem(self, table->fInfoEx);
				relative_oh_height += block_info->fOverhangHeight;
				TPageEditor_UnlocateItem(self, table->fInfoEx);
			}
			TPageEditor_UnlocateItem(self, child_pix);
		} else {
			child_pix = TPageEditor_NextItem(self, child_pix);
			continue;
		}

		if (new_max_oh_height < relative_oh_height)
			new_max_oh_height = relative_oh_height;
		child_pix = TPageEditor_NextItem(self, child_pix);
	}

	if (new_max_oh_height == 0)
		return slim_true;

	if (info_pix == slim_pix_nil) {
		info_pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (info_pix == slim_pix_nil)
			return slim_false; /* memory error */
		block = TPageEditor_LocateItem(self, in_pix);
		block->fInfoEx = info_pix;
		TPageEditor_UnlocateItem(self, in_pix);
	}
	block_info = TPageEditor_LocateItem(self, info_pix);
	block_info->fOverhangHeight = new_max_oh_height;
	TPageEditor_UnlocateItem(self, info_pix);
	return slim_true;
}

slim_bool
TPageEditor_RecalcBlockHangs(TPageEditor *self, slim_pix in_pix, TEditorItemHangArg *in_hang_arg)
{
	TEditorItem *item;
	TEditorItem_Block *block;
	TEditorItem_Table *table;
	TEditorBlockInfoEx *block_info;
	TEditorItem_Paragraph *paragraph;
	TEditorParagraphInfoEx *para_info;
	slim_pix parent_pix, child_pix, info_pix;
	slim_int type;
	slim_int child_oh_width, child_uh_width, child_oh_height, child_uh_height;
	slim_int parent_width, parent_height;
	slim_int relative_oh_width = 0, relative_uh_width = 0, relative_oh_height = 0, relative_uh_height = 0;
	slim_int new_max_oh_width, new_max_uh_width, new_max_oh_height, new_max_uh_height;
	slim_bool need_check_oh_width, need_check_uh_width, need_check_oh_height, need_check_uh_height;

	parent_pix = in_pix;
	need_check_oh_width = in_hang_arg->fOverhangWidthDecreased;
	need_check_uh_width = in_hang_arg->fUnderhangWidthDecreased;
	need_check_oh_height = in_hang_arg->fOverhangHeightDecreased;
	need_check_uh_height = in_hang_arg->fUnderhangHeightDecreased;
	SLIM_ASSERT(need_check_oh_width || need_check_uh_width || need_check_oh_height || need_check_uh_height);

	/* Verify parent block's condition for propagation */
	block = TPageEditor_LocateItem(self, parent_pix);
	parent_width = block->fRect.fWidth;
	parent_height = block->fRect.fHeight;
	info_pix = block->fInfoEx;
	TPageEditor_UnlocateItem(self, parent_pix);

	if (info_pix != slim_pix_nil) {
		block_info = TPageEditor_LocateItem(self, info_pix);
		new_max_oh_width = block_info->fOverhangWidth;
		new_max_uh_width = block_info->fUnderhangWidth;
		new_max_oh_height = block_info->fOverhangHeight;
		new_max_uh_height = block_info->fUnderhangHeight;
		TPageEditor_UnlocateItem(self, info_pix);
	} else {
		new_max_oh_width = new_max_uh_width = new_max_oh_height = new_max_uh_height = 0;
	}

	/* Check all children's hangs */
	child_pix = TPageEditor_FirstChild(self, parent_pix);
	while (child_pix != slim_pix_nil) {
		if (!need_check_oh_width && !need_check_uh_width && !need_check_oh_height && !need_check_uh_height)
			break;
		item = TPageEditor_LocateItem(self, child_pix);
		type = item->uObject.fType->fID;
		TPageEditor_UnlocateItem(self, child_pix);
		if (type == SLIM_EDITOR_TYPEID_BLOCK) {
			block = TPageEditor_LocateItem(self, child_pix);
			if ((block->fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT) == SLIM_FLAG_NONE) {
				info_pix = block->fInfoEx;
				if (info_pix != slim_pix_nil) {
					block_info = TPageEditor_LocateItem(self, info_pix);
					child_oh_width = block_info->fOverhangWidth;
					child_uh_width = block_info->fUnderhangWidth;
					child_oh_height = block_info->fOverhangHeight;
					child_uh_height = block_info->fUnderhangHeight;
					TPageEditor_UnlocateItem(self, info_pix);
				} else {
					child_oh_width = child_uh_width = child_oh_height = child_uh_height = 0;
				}
				relative_oh_width = block->fRect.fX + block->fRect.fWidth + child_oh_width - parent_width;
				relative_uh_width = child_uh_width - block->fRect.fX;
				relative_oh_height = block->fRect.fY + block->fRect.fHeight + child_oh_height - parent_height;
				relative_uh_height = child_uh_height - block->fRect.fY;
			}
			TPageEditor_UnlocateItem(self, child_pix);
		} else if (type == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			paragraph = TPageEditor_LocateItem(self, child_pix);
			info_pix = paragraph->fInfoEx;
			if (info_pix != slim_pix_nil) {
				para_info = TPageEditor_LocateItem(self, info_pix);
				child_oh_width = para_info->fOverhangWidth;
				child_uh_width = para_info->fUnderhangWidth;
				child_oh_height = para_info->fOverhangHeight;
				child_uh_height = para_info->fUnderhangHeight;
				TPageEditor_UnlocateItem(self, info_pix);
			} else {
				child_oh_width = child_uh_width = child_oh_height = child_uh_height = 0;
			}
			relative_oh_width = paragraph->fRect.fX + paragraph->fRect.fWidth + child_oh_width - parent_width;
			relative_uh_width = child_uh_width - paragraph->fRect.fX;
			relative_oh_height = paragraph->fRect.fY + paragraph->fRect.fHeight + child_oh_height - parent_height;
			relative_uh_height = child_uh_height - paragraph->fRect.fY;
			TPageEditor_UnlocateItem(self, child_pix);
		} else if (type == SLIM_EDITOR_TYPEID_TABLE) {
			table = TPageEditor_LocateItem(self, child_pix);
			info_pix = table->fInfoEx;
			if (info_pix != slim_pix_nil) {
				block_info = TPageEditor_LocateItem(self, info_pix);
				child_oh_width = block_info->fOverhangWidth;
				child_uh_width = block_info->fUnderhangWidth;
				child_oh_height = block_info->fOverhangHeight;
				child_uh_height = block_info->fUnderhangHeight;
				TPageEditor_UnlocateItem(self, info_pix);
			} else {
				child_oh_width = child_uh_width = child_oh_height = child_uh_height = 0;
			}
			relative_oh_width = table->fBoundRectWidth + child_oh_width - parent_width;
			relative_uh_width = child_uh_width;
			relative_oh_height = table->fBoundRectHeight + child_oh_height - parent_height;
			relative_uh_height = child_uh_height;
			TPageEditor_UnlocateItem(self, child_pix);
		} else {
			child_pix = TPageEditor_NextItem(self, child_pix);
			continue;
		}

		if (need_check_oh_width) {
			if (relative_oh_width < 0)
				relative_oh_width = 0;
			if (new_max_oh_width < relative_oh_width)
				new_max_oh_width = relative_oh_width;
			if (new_max_oh_width == in_hang_arg->fPrevOverhangWidth)
				need_check_oh_width = slim_false;
		}
		if (need_check_uh_width) {
			if (relative_uh_width < 0)
				relative_uh_width = 0;
			if (new_max_uh_width < relative_uh_width)
				new_max_uh_width = relative_uh_width;
			if (new_max_uh_width == in_hang_arg->fPrevUnderhangWidth)
				need_check_uh_width = slim_false;
		}
		if (need_check_oh_height) {
			if (relative_oh_height < 0)
				relative_oh_height = 0;
			if (new_max_oh_height < relative_oh_height)
				new_max_oh_height = relative_oh_height;
			if (new_max_oh_height == in_hang_arg->fPrevOverhangHeight)
				need_check_oh_height = slim_false;
		}
		if (need_check_uh_height) {
			if (relative_uh_height < 0)
				relative_uh_height = 0;
			if (new_max_uh_height < relative_uh_height)
				new_max_uh_height = relative_uh_height;
			if (new_max_uh_height == in_hang_arg->fPrevUnderhangHeight)
				need_check_uh_height = slim_false;
		}
		child_pix = TPageEditor_NextItem(self, child_pix);
	}

	/* Set new maximum value to parent block's hang */
	block = TPageEditor_LocateItem(self, parent_pix);
	info_pix = block->fInfoEx;
	TPageEditor_UnlocateItem(self, parent_pix);
	if (info_pix == slim_pix_nil) {
		if (new_max_oh_width == 0 && new_max_uh_width == 0 && new_max_oh_height == 0 && new_max_uh_height == 0)
			return slim_true;
		info_pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (!info_pix)
			return slim_false; /* memory error */
		block = TPageEditor_LocateItem(self, parent_pix);
		block->fInfoEx = info_pix;
		TPageEditor_UnlocateItem(self, parent_pix);
	}
	block_info = TPageEditor_LocateItem(self, info_pix);
	block_info->fOverhangWidth = new_max_oh_width;
	block_info->fUnderhangWidth = new_max_uh_width;
	block_info->fOverhangHeight = new_max_oh_height;
	block_info->fUnderhangHeight = new_max_uh_height;
	TPageEditor_UnlocateItem(self, info_pix);

	return slim_true;
}

static slim_pix
TPageEditor_NewEditorParagraphInfoEx(TPageEditor *self)
{
	slim_pix pix;
	TEditorParagraphInfoEx *info;

	pix = TPageEditor_NewItem(self, sizeof(TEditorParagraphInfoEx));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	info = TPageEditor_LocateItem(self, pix);
	info->fOverhangWidth = 0; info->fUnderhangWidth = 0;
	info->fOverhangHeight = 0; info->fUnderhangHeight = 0;
	info->fMaxLineOverhangHeight = 0; info->fMaxLineUnderhangHeight = 0;
	TPageEditor_UnlocateItem(self, pix);
#ifdef SLIM_CONFIG_DEBUG
	if (self->fItemCount)
		self->fItemCount[SLIM_EDITOR_TYPEIDS]++;
#endif		
	return pix;
}

slim_bool
TPageEditor_SetParagraphOverhangWidth(TPageEditor *self, slim_pix in_para_pix, slim_int in_oh_width, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Paragraph *paragraph;
	TEditorParagraphInfoEx *info;
	slim_pix pix;

	out_hang_arg->fOverhangWidthDecreased = slim_false;
	out_hang_arg->fPrevOverhangWidth = -1;

	SLIM_ASSERT(in_oh_width >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	paragraph = TPageEditor_LocateItem(self, in_para_pix);
	pix = paragraph->fInfoEx;
	TPageEditor_UnlocateItem(self, in_para_pix);
	if ((pix == slim_pix_nil) && (in_oh_width != 0)) {
		pix = TPageEditor_NewEditorParagraphInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		paragraph = TPageEditor_LocateItem(self, in_para_pix);
		paragraph->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_para_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_oh_width >= 0) {
			if (info->fOverhangWidth > in_oh_width)
				out_hang_arg->fOverhangWidthDecreased = slim_true;

			if (info->fOverhangWidth != in_oh_width) {
				out_hang_arg->fPrevOverhangWidth = info->fOverhangWidth;
				info->fOverhangWidth = in_oh_width;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetParagraphUnderhangWidth(TPageEditor *self, slim_pix in_para_pix, slim_int in_uh_width, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Paragraph *paragraph;
	TEditorParagraphInfoEx *info;
	slim_pix pix;
	
	out_hang_arg->fUnderhangWidthDecreased = slim_false;
	out_hang_arg->fPrevUnderhangWidth = -1;

	SLIM_ASSERT(in_uh_width >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	paragraph = TPageEditor_LocateItem(self, in_para_pix);
	pix = paragraph->fInfoEx;
	TPageEditor_UnlocateItem(self, in_para_pix);
	if ((pix == slim_pix_nil) && (in_uh_width != 0)) {
		pix = TPageEditor_NewEditorParagraphInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		paragraph = TPageEditor_LocateItem(self, in_para_pix);
		paragraph->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_para_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_uh_width >= 0) {
			if (info->fUnderhangWidth > in_uh_width)
				out_hang_arg->fUnderhangWidthDecreased = slim_true;
			if (info->fUnderhangWidth != in_uh_width) {
				out_hang_arg->fPrevUnderhangWidth = info->fUnderhangWidth;
				info->fUnderhangWidth = in_uh_width;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetParagraphOverhangHeight(TPageEditor *self, slim_pix in_para_pix, slim_int in_oh_height, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Paragraph *paragraph;
	TEditorParagraphInfoEx *info;
	slim_pix pix;
	
	out_hang_arg->fOverhangHeightDecreased = slim_false;
	out_hang_arg->fPrevOverhangHeight = -1;

	SLIM_ASSERT(in_oh_height >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	paragraph = TPageEditor_LocateItem(self, in_para_pix);
	pix = paragraph->fInfoEx;
	TPageEditor_UnlocateItem(self, in_para_pix);
	if ((pix == slim_pix_nil) && (in_oh_height != 0)) {
		pix = TPageEditor_NewEditorParagraphInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		paragraph = TPageEditor_LocateItem(self, in_para_pix);
		paragraph->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_para_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_oh_height >= 0) {
			if (info->fOverhangHeight > in_oh_height)
				out_hang_arg->fOverhangHeightDecreased = slim_true;
			if (info->fOverhangHeight != in_oh_height) {
				out_hang_arg->fPrevOverhangHeight = info->fOverhangHeight;
				info->fOverhangHeight = in_oh_height;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetParagraphUnderhangHeight(TPageEditor *self, slim_pix in_para_pix, slim_int in_uh_height, TEditorItemHangArg *out_hang_arg)
{
	TEditorItem_Paragraph *paragraph;
	TEditorParagraphInfoEx *info;
	slim_pix pix;
	
	out_hang_arg->fUnderhangHeightDecreased = slim_false;
	out_hang_arg->fPrevUnderhangHeight = -1;

	SLIM_ASSERT(in_uh_height >= 0);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	paragraph = TPageEditor_LocateItem(self, in_para_pix);
	pix = paragraph->fInfoEx;
	TPageEditor_UnlocateItem(self, in_para_pix);
	if ((pix == slim_pix_nil) && (in_uh_height != 0)) {
		pix = TPageEditor_NewEditorParagraphInfoEx(self);
		if (pix == slim_pix_nil)
			return slim_false; /* memory error */
		paragraph = TPageEditor_LocateItem(self, in_para_pix);
		paragraph->fInfoEx = pix;
		TPageEditor_UnlocateItem(self, in_para_pix);
	}
	if (pix != slim_pix_nil) {
		info = TPageEditor_LocateItem(self, pix);
		if (in_uh_height >= 0) {
			if (info->fUnderhangHeight > in_uh_height)
				out_hang_arg->fUnderhangHeightDecreased = slim_true;
			if (info->fUnderhangHeight != in_uh_height) {
				out_hang_arg->fPrevUnderhangHeight = info->fUnderhangHeight;
				info->fUnderhangHeight = in_uh_height;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

slim_bool
TPageEditor_SetParagraphMaxLineHangHeight(TPageEditor *self, slim_pix in_para_pix,
										  slim_int in_uh_height, slim_int in_oh_height)
{
	TEditorItem_Paragraph *paragraph;
	TEditorParagraphInfoEx *info;
	slim_pix pix;
	
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	if (in_uh_height > 0 || in_oh_height > 0) {
		paragraph = TPageEditor_LocateItem(self, in_para_pix);
		pix = paragraph->fInfoEx;
		TPageEditor_UnlocateItem(self, in_para_pix);
		if (pix == slim_pix_nil) {
			pix = TPageEditor_NewEditorParagraphInfoEx(self);
			if (pix == slim_pix_nil)
				return slim_false; /* memory error */
			paragraph = TPageEditor_LocateItem(self, in_para_pix);
			paragraph->fInfoEx = pix;
			TPageEditor_UnlocateItem(self, in_para_pix);
		}
		info = TPageEditor_LocateItem(self, pix);
		if (info->fMaxLineUnderhangHeight < in_uh_height)
			info->fMaxLineUnderhangHeight = in_uh_height;
		SLIM_ASSERT(info->fMaxLineUnderhangHeight >= 0);
		if (info->fMaxLineOverhangHeight < in_oh_height)
			info->fMaxLineOverhangHeight = in_oh_height;
		SLIM_ASSERT(info->fMaxLineOverhangHeight >= 0);
		TPageEditor_UnlocateItem(self, pix);
	}
	return slim_true;
}

void
TPageEditor_ChainToScrollTree(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_pix)
{
	TEditorItem_Scroll *scroll, *parent, *prev, *next;
	slim_pix first_pix;
	
	scroll = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(scroll->fParentScroll == slim_pix_nil);
	if (in_parent_pix == slim_pix_nil) {
		parent = slim_nil;
		first_pix = self->fFirstScroll;
	} else {
		parent = TPageEditor_LocateItem(self, in_parent_pix);
		first_pix = parent->fFirstChildScroll;
	}
	if (first_pix == slim_pix_nil) {
		first_pix = in_pix;
	} else {
		next = TPageEditor_LocateItem(self, first_pix);
		SLIM_ASSERT(next->fPrevScroll != slim_pix_nil);
		prev = TPageEditor_LocateItem(self, next->fPrevScroll);
		SLIM_ASSERT(next->fParentScroll == in_parent_pix);
		scroll->fPrevScroll = next->fPrevScroll;
		next->fPrevScroll = in_pix;
		scroll->fNextScroll = slim_pix_nil;
		prev->fNextScroll = in_pix;
		TPageEditor_UnlocateItem(self, scroll->fPrevScroll);
		TPageEditor_UnlocateItem(self, first_pix);
	}
	scroll->fParentScroll = in_parent_pix;
	if (parent != slim_nil) {
		parent->fFirstChildScroll = first_pix;
		TPageEditor_UnlocateItem(self, in_parent_pix);
	} else {
		self->fFirstScroll = first_pix;
	}
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_UnchainFromScrollTree(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Scroll *scroll, *parent, *prev, *next;
	slim_pix first_pix;

	if (in_pix == slim_pix_nil)
		return;
	scroll = TPageEditor_LocateItem(self, in_pix);
	if (scroll->fParentScroll == slim_pix_nil) {
		parent = slim_nil;
		first_pix = self->fFirstScroll;
	} else {
		parent = TPageEditor_LocateItem(self, scroll->fParentScroll);
		first_pix = parent->fFirstChildScroll;
	}
	if (first_pix == in_pix) {
		first_pix = scroll->fNextScroll;
	} else {
		prev = TPageEditor_LocateItem(self, scroll->fPrevScroll);
		prev->fNextScroll = scroll->fNextScroll;
		TPageEditor_UnlocateItem(self, scroll->fPrevScroll);
	}
	if (first_pix != slim_pix_nil) {
		if (scroll->fNextScroll == slim_pix_nil) {
			next = TPageEditor_LocateItem(self, first_pix);
			next->fPrevScroll = scroll->fPrevScroll;
			TPageEditor_UnlocateItem(self, first_pix);
		} else {
			next = TPageEditor_LocateItem(self, scroll->fNextScroll);
			next->fPrevScroll = scroll->fPrevScroll;
			TPageEditor_UnlocateItem(self, scroll->fNextScroll);
		}
	}
	if (parent != slim_nil) {
		parent->fFirstChildScroll = first_pix;
		TPageEditor_UnlocateItem(self, scroll->fParentScroll);
	} else {
		self->fFirstScroll = first_pix;
	}
	scroll->fNextScroll = scroll->fPrevScroll = scroll->fParentScroll = slim_pix_nil;
	TPageEditor_UnlocateItem(self, in_pix);
}

slim_bool
TPageEditor_TraverseScrollTree(TPageEditor *self, TScrollTreeTraverse *inout_trav, slim_pix *out_pix)
{
	TEditorItem_Scroll *scroll;
	slim_pix next_pix;

	for (;;) {
		if (!inout_trav->fVisited) {
			inout_trav->fVisited = 1;
		} else {
			if (inout_trav->fDirection == SLIM_DOWN) {
				if (inout_trav->fPix == slim_pix_nil) {
					next_pix = self->fFirstScroll;
				} else {
					scroll = TPageEditor_LocateItem(self, inout_trav->fPix);
					next_pix = scroll->fFirstChildScroll;
					TPageEditor_UnlocateItem(self, inout_trav->fPix);
				}
				if (next_pix == slim_pix_nil) {
					next_pix = inout_trav->fPix;
					inout_trav->fDirection = SLIM_UP;
				}
			} else {
				SLIM_ASSERT(inout_trav->fPix != slim_pix_nil);
				scroll = TPageEditor_LocateItem(self, inout_trav->fPix);
				if (scroll->fNextScroll != slim_pix_nil) {
					next_pix = scroll->fNextScroll;
					inout_trav->fDirection = SLIM_DOWN;
				} else {
					next_pix = scroll->fParentScroll;
				}
				TPageEditor_UnlocateItem(self, inout_trav->fPix);
			}
			inout_trav->fPix = next_pix;
		}
		if (inout_trav->fDirection == SLIM_DOWN)
			break;
		if (inout_trav->fPix == slim_pix_nil)
			return slim_true;	/* traverse complete */
	}
	*out_pix = inout_trav->fPix;
	return slim_false;
}

void
TEditorItem_Element_SetReplaced(TEditorItem_Element *self, slim_bool in_replaced)
{
	SLIM_ASSERT(!(self->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_BEFORE) &&
		!(self->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_AFTER));
	if (in_replaced) {
		self->fType = &cSlim_EditorType_ReplacedElement;
	} else {
		self->fType = &cSlim_EditorType_Element;
	}
}

slim_bool
TEditorItem_Element_IsReplaced(TEditorItem_Element *self)
{
	if (self->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_REPLACED) {
		return slim_true;
	} else {
		return slim_false;
	}
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageEditor_SetItemDebugName(TPageEditor *self, slim_pix in_pix, slim_char *in_name)
{
	TEditorItem *item;

	item = TPageEditor_LocateItem(self, in_pix);
	item->uObject.fDebugName = in_name;
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_SetElementDebugName(TPageEditor *self, slim_pix in_element_pix, slim_char *in_name)
{
	TEditorItem_Element *element;

	element = TPageEditor_LocateItem(self, in_element_pix);
	element->fDebugName = in_name;
	if (element->fBox)
		TPageEditor_SetItemDebugName(self, element->fBox, in_name);
	TPageEditor_UnlocateItem(self, in_element_pix);
}

static void
TPageEditor_DebugItemName(TPageEditor *self, slim_int in_typeid, slim_char **out_name, slim_int *out_size)
{
	slim_char *name;
	slim_int size;

	switch(in_typeid) {
	case SLIM_EDITOR_TYPEID_ROOT:				name = SLIM_T("ROOT                ");size = sizeof(TEditorItem_Root);			break;
	case SLIM_EDITOR_TYPEID_ELEMENT:			name = SLIM_T("ELEMENT             ");size = sizeof(TEditorItem_Element);		break;
	case SLIM_EDITOR_TYPEID_TEXTNODE:			name = SLIM_T("TEXTNODE            ");size = sizeof(TEditorItem_TextNode);		break;
	case SLIM_EDITOR_TYPEID_CONTEXT:			name = SLIM_T("CONTEXT             ");size = sizeof(TEditorItem_Context);		break;
	case SLIM_EDITOR_TYPEID_FLOATCONTEXT:		name = SLIM_T("FLOATCONTEXT        ");size = sizeof(TEditorItem_FloatContext);	break;
	case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:		name = SLIM_T("BLOCKCONTEXT        ");size = sizeof(TEditorItem_BlockContext);	break;
	case SLIM_EDITOR_TYPEID_INLINECONTEXT:		name = SLIM_T("INLINECONTEXT       ");size = sizeof(TEditorItem_InlineContext);	break;
	case SLIM_EDITOR_TYPEID_FRAMESET:			name = SLIM_T("FRAMESET            ");size = sizeof(TEditorItem_FrameSet);		break;
	case SLIM_EDITOR_TYPEID_FRAME:				name = SLIM_T("FRAME               ");size = sizeof(TEditorItem_Frame);			break;
	case SLIM_EDITOR_TYPEID_IFRAME:				name = SLIM_T("IFRAME              ");size = sizeof(TEditorItem_IFrame);		break;
	case SLIM_EDITOR_TYPEID_FLOATBASE:			name = SLIM_T("FLOATBASE           ");size = sizeof(TEditorItem_FloatBase);		break;
	case SLIM_EDITOR_TYPEID_FLOATROOT:			name = SLIM_T("FLOATROOT           ");size = sizeof(TEditorItem_FloatRoot);		break;
	case SLIM_EDITOR_TYPEID_FLOATBAND:			name = SLIM_T("FLOATBAND           ");size = sizeof(TEditorItem_FloatBand);		break;
	case SLIM_EDITOR_TYPEID_BLOCK:				name = SLIM_T("BLOCK               ");size = sizeof(TEditorItem_Block);			break;
	case SLIM_EDITOR_TYPEID_TABLE:				name = SLIM_T("TABLE               ");size = sizeof(TEditorItem_Table);			break;
	case SLIM_EDITOR_TYPEID_TCAPTION:			name = SLIM_T("TCAPTION            ");size = sizeof(TEditorItem_TCaption);		break;
	case SLIM_EDITOR_TYPEID_TBODY:				name = SLIM_T("TBODY               ");size = sizeof(TEditorItem_TBody);			break;
	case SLIM_EDITOR_TYPEID_TROW:				name = SLIM_T("TROW                ");size = sizeof(TEditorItem_TRow);			break;
	case SLIM_EDITOR_TYPEID_TCELL:				name = SLIM_T("TCELL               ");size = sizeof(TEditorItem_TCell);			break;
	case SLIM_EDITOR_TYPEID_TCOL:				name = SLIM_T("TCOL                ");size = sizeof(TEditorItem_TCol);			break;
	case SLIM_EDITOR_TYPEID_TCOLGROUP:			name = SLIM_T("TCOLGROUP           ");size = sizeof(TEditorItem_TColGroup);		break;
	case SLIM_EDITOR_TYPEID_PARAGRAPH:			name = SLIM_T("PARAGRAPH           ");size = sizeof(TEditorItem_Paragraph);		break;
	case SLIM_EDITOR_TYPEID_INLINE:				name = SLIM_T("INLINE              ");size = sizeof(TEditorItem_Inline);		break;
	case SLIM_EDITOR_TYPEID_TEXT:				name = SLIM_T("TEXT                ");size = sizeof(TEditorItem_Text);			break;
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:		name = SLIM_T("TEXTFRAGMENT        ");size = sizeof(TEditorItem_TextFragment);	break;
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:name = SLIM_T("TEXTFRAGMENT_EDITOR ");size = sizeof(TEditorItem_TextFragment_Editor);	break;
	case SLIM_EDITOR_TYPEID_IMAGE:				name = SLIM_T("IMAGE               ");size = sizeof(TEditorItem_Image);			break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:				name = SLIM_T("CANVAS              ");size = sizeof(TEditorItem_Canvas);		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_INPUT:				name = SLIM_T("INPUT               ");size = sizeof(TEditorItem_Input);			break;
	case SLIM_EDITOR_TYPEID_PROGRESS:			name = SLIM_T("PROGRESS            ");size = sizeof(TEditorItem_Prog);			break;
	case SLIM_EDITOR_TYPEID_EMBED:				name = SLIM_T("EMBED               ");size = sizeof(TEditorItem_Embed);			break;
	case SLIM_EDITOR_TYPEID_FLOATMARK:			name = SLIM_T("FLOATMARK           ");size = sizeof(TEditorItem_FloatMark);		break;
	case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:		name = SLIM_T("ABSOLUTEMARK        ");size = sizeof(TEditorItem_AbsoluteMark);	break;
	case SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK:	name = SLIM_T("DELAYEDFORMATMARK   ");size = sizeof(TEditorItem_DelayedFormatMark);break;
	case SLIM_EDITOR_TYPEID_LINEBREAK:			name = SLIM_T("LINEBREAK           ");size = sizeof(TEditorItem_LineBreak);		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:			name = SLIM_T("OPENINLINE          ");size = sizeof(TEditorItem_OpenInline);	break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINE:		name = SLIM_T("CLOSEINLINE         ");size = sizeof(TEditorItem_CloseInline);	break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:	name = SLIM_T("CLOSEINLINEBGMARK   ");size = sizeof(TEditorItem_CloseInlineBGMark);break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:			name = SLIM_T("LINEBGMARK          ");size = sizeof(TEditorItem_LineBGMark);	break;
	case SLIM_EDITOR_TYPEID_INLINEBGGAP:		name = SLIM_T("INLINEBGGAP         ");size = sizeof(TEditorItem_InlineBGGap);	break;
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:	name = SLIM_T("INLINEBLOCKMARK     ");size = sizeof(TEditorItem_InlineBlockMark);break;
	case SLIM_EDITOR_TYPEID_MARKER:				name = SLIM_T("MARKER              ");size = sizeof(TEditorItem_Marker);		break;
	case SLIM_EDITOR_TYPEID_MARKERMARK:			name = SLIM_T("MARKERMARK          ");size = sizeof(TEditorItem_MarkerMark);	break;
	case SLIM_EDITOR_TYPEID_LINEROOT:			name = SLIM_T("LINEROOT            ");size = sizeof(TEditorItem_LineRoot);		break;
	case SLIM_EDITOR_TYPEID_LINE:				name = SLIM_T("LINE                ");size = sizeof(TEditorItem_Line);			break;
	case SLIM_EDITOR_TYPEID_MARQUEE:			name = SLIM_T("MARQUEE             ");size = sizeof(TEditorItem_Marquee);		break;
	case SLIM_EDITOR_TYPEID_SCROLL:				name = SLIM_T("SCROLL              ");size = sizeof(TEditorItem_Scroll);		break;
	case SLIM_EDITOR_TYPEIDS:				    name = SLIM_T("BLOCKINFOEX         ");size = sizeof(TEditorBlockInfoEx);		break;
	default:									name = SLIM_T("????????????????????");size = 0;									break;
	}
	*out_name = name;
	*out_size = size;
}

void
TPageEditor_DumpItems(TPageEditor *self)
{
	slim_int i;
	slim_int total = 0;
	slim_char *name;
	slim_int size;
	if (self->fItemCount == slim_nil)
		return;
	SLIM_DP(("Editor Items"));
	for (i=0; i<SLIM_EDITOR_TYPEIDS + 1; i++) {
		if (self->fItemCount[i]) {
			TPageEditor_DebugItemName(self, i, &name, &size);
			SLIM_DP(("  %s, %d * (%d + 16) = (%d KB)", name, self->fItemCount[i], size, (size+16)*self->fItemCount[i]/1024));
			total += (size+16)*self->fItemCount[i]/1024;
		}
	}
	SLIM_DP(("  Total %d KB", total));
}

void
TPageEditor_DebugRemoveItem(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem *item;
	item = TPageEditor_LocateItem(self, in_pix);
	if (self->fItemCount)
		self->fItemCount[item->uObject.fType->fID]--;
	TPageEditor_UnlocateItem(self, in_pix);
}
#endif
