/*
	slim_editor_embed.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_HBBTV
slim_bool
TDOMExt_IsMIMETypeMatchAndNonVisual(slim_char *in_ss, slim_int in_sslen);
#endif

slim_pix
TPageEditor_AddEmbed(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_pix in_page_embed_pix)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewEmbed(self, in_inline, in_page_embed_pix);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

static slim_bool
TPageEditor_AppendEmbedX(TPageEditor *self, slim_pix in_element_pix, slim_pix in_para_pix, slim_pix in_before_this,
	slim_pix in_inline_pix, slim_pix in_page_embed_pix, TPageEmbedInfo *in_info)
{
	slim_pix embed_pix, plugin_pix;
	slim_int width, height, unit;
	TEditorItem_Inline *inline_item;
	TEditorItem_Element *element;
	TElementStyleClass *style_class;
	TPageDepot *depot;
	TPageEmbed *page_embed;
	TNSPlugin *plugin;
	slim_int err;
	TElementStyleReader reader;

	depot = TPageEditor_PageDepot(self);
	plugin = self->fClass->fNSPlugin;

	page_embed = TPageDepot_LockItem(depot, in_page_embed_pix);
	if (!(page_embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE)) {
		width = 0;
		height = 0;
		if (!in_info->fHidden) {
			/* width, height */
			element = TPageEditor_LocateItem(self, in_element_pix);
			style_class = TPageEditor_ElementStyleClass(self);
			TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
			width = TElementStyleReader_Width(&reader, &unit);
			if (width == -1) {
#ifdef STB_PATCHES_161
				width = 0;
#else /* !STB_PATCHES_161 */
				width = 50;
#endif /* STB_PATCHES_161 */
			} else if (unit == SLIM_STYLE_UNIT_PERCENT) {
				width = slim_www_adjust_coord2(width,
					TPageLayout_RootBlockWidth(TPageEditor_PageLayout(self)),
					100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
			}
			height = TElementStyleReader_Height(&reader, &unit);
			if (height == -1) {
#ifdef STB_PATCHES_161
				height = 0;
#else /* !STB_PATCHES_161 */
				height = 50;
#endif /* STB_PATCHES_161 */
			} else if (unit == SLIM_STYLE_UNIT_PERCENT) {
				height = slim_www_adjust_coord2(height,
					TPageLayout_RootBlockHeight(TPageEditor_PageLayout(self)),
					100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
			}
			TElementStyleReader_Unlocate(&reader);
			TPageEditor_UnlocateItem(self, in_element_pix);
		}
		in_info->fWidth = width;
		in_info->fHeight = height;
		/* new instance */
#ifdef SLIM_CONFIG_USE_HBBTV
		if (TDOMExt_IsMIMETypeMatchAndNonVisual(in_info->fType.s, in_info->fType.len))
		{
			in_info->fWidth = 0;
			in_info->fHeight = 0;
		}
#endif
		plugin_pix = slim_pix_nil;
		err = TNSPlugin_NewInstance(plugin, self->fPane, in_page_embed_pix, in_info, &plugin_pix);
		if (err == SLIM_E_NOMEM) {
			TPageDepot_UnlockItem(depot, in_page_embed_pix);
			return slim_false;
		}
		page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE;
	} else {
		plugin_pix = page_embed->fPluginPix;
	}
	TPageDepot_UnlockItem(depot, in_page_embed_pix);
	embed_pix = TPageEditor_AddEmbed(self, in_para_pix, in_before_this, in_inline_pix, in_page_embed_pix);
	if (embed_pix == slim_pix_nil)
		return slim_false;

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	inline_item->fParagraphItem = embed_pix;
	TPageEditor_UnlocateItem(self, in_inline_pix);

	if (plugin_pix)
		in_info->fAWSEmbedWindow = TNSPlugin_Window(plugin, plugin_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendEmbed(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_pix in_page_embed_pix, slim_int in_box_type, TPageEmbedInfo *in_info)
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
	TPageEditor_BindElementAndInline(self, in_element_pix, SLIM_EDITOR_BIND_EMBED, inline_pix);

	if (!TPageEditor_AppendEmbedX(self, in_element_pix, para_pix, next_paraitem_pix, inline_pix, in_page_embed_pix, in_info))
		return slim_false;

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	if (!TPageEditor_Compute0EmbedInlineStyle(self, in_element_pix))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendBlockEmbed(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
							 slim_pix in_page_embed_pix, slim_int in_box_type, slim_int in_bind_type, TPageEmbedInfo *in_info)
{
	slim_pix para_pix, parent_inline_pix, inline_pix, block_pix;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis before_info;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATEMBED:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
											 in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
												in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKEMBED:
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

	if (!TPageEditor_AppendEmbedX(self, in_element_pix, para_pix, slim_pix_nil, inline_pix, in_page_embed_pix, in_info))
		return slim_false;

	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
	TPageEditor_UnlocateItem(self, para_pix);

	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0EmbedInlineStyle(self, in_element_pix))
		return slim_false;
	if (in_bind_type != SLIM_EDITOR_BIND_BLOCKEMBED)
		TPageEditor_DetermineRootBlockPosition(self, block_pix);

	return slim_true;
}

slim_bool
TPageEditor_AppendEmbedElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   slim_pix in_page_embed_pix, TElementStyle *in_style, TPageEmbedInfo *in_info,
							   slim_pix *inout_element_pix)
{
	slim_pix element_pix;
	slim_int box_type;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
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
		if (!TPageEditor_AppendEmbed(self, in_parent_element_pix, in_before_info,
					element_pix, in_page_embed_pix, box_type, in_info))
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
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_FLOATEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_ABSOLUTEEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_BLOCKEMBED, in_info))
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

slim_bool
TPageEditor_AppendAppletElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   TElementStyle *in_style, slim_pix *inout_element_pix)
{
	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendCloseAppletElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   slim_pix in_element_pix, slim_pix in_page_embed_pix, TPageEmbedInfo *in_info)
{
	slim_int box_type;

	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
#ifdef SLIM_CONFIG_USE_HBBTV
/*		return slim_true;*/
		TNSPlugin *plugin;
		slim_int err;
		slim_pix plugin_pix;
		
		plugin = self->fClass->fNSPlugin;
/*		in_info->fHidden = slim_true;*/
		in_info->fWidth = 0;
		in_info->fHeight = 0;
		err = TNSPlugin_NewInstance(plugin, self->fPane, in_page_embed_pix, in_info, &plugin_pix);
		if (err == SLIM_E_NOMEM)
			return slim_false;
#endif
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, in_element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendEmbed(self, in_parent_element_pix,
					in_before_info, in_element_pix, in_page_embed_pix, box_type, in_info))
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
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, in_element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_FLOATEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, in_element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_ABSOLUTEEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, in_element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_BLOCKEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
#ifdef SLIM_CONFIG_USE_HBBTV
		{
			TPageDepot *depot;
			TPageEmbed *page_embed;
			TNSPlugin *plugin;
			slim_int err;
			slim_pix plugin_pix;

			depot = TPageEditor_PageDepot(self);
			page_embed = TPageDepot_LockItem(depot, in_page_embed_pix);

			if (!(page_embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE)) {
				plugin = self->fClass->fNSPlugin;
				in_info->fWidth = 0;
				in_info->fHeight = 0;
				err = TNSPlugin_NewInstance(plugin, self->fPane, in_page_embed_pix, in_info, &plugin_pix);
				if (err == SLIM_E_NOMEM) {
					TPageDepot_UnlockItem(depot, in_page_embed_pix);
					return slim_false;
				}

				page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE;
			}
			TPageDepot_UnlockItem(depot, in_page_embed_pix);
		}
#endif
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_USE_MEDIA
slim_bool
TPageEditor_AppendCloseMediaElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   slim_pix in_element_pix, slim_pix in_page_embed_pix, TPageEmbedInfo *in_info)
{
	slim_int box_type, ret;
	TPageDepot *depot;
	slim_pix plugin_pix;
	TPageEmbed *page_embed;

	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, in_element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, in_element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendEmbed(self, in_parent_element_pix,
					in_before_info, in_element_pix, in_page_embed_pix, box_type, in_info))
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
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, in_element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_FLOATEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, in_element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_ABSOLUTEEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockEmbed(self, in_parent_element_pix, in_before_info, in_element_pix,
			in_page_embed_pix, box_type, SLIM_EDITOR_BIND_BLOCKEMBED, in_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		/* for create plugin instance, not create embed editor box */
		depot = TPageEditor_PageDepot(self);
		page_embed = TPageDepot_LockItem(depot, in_page_embed_pix);
		if (!(page_embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE)) {
			in_info->fWidth = 50;
			in_info->fHeight = 50;
			ret = TNSPlugin_NewInstance(self->fClass->fNSPlugin, self->fPane, in_page_embed_pix, in_info, &plugin_pix);
			if (ret != SLIM_E_OK) {
				TPageDepot_UnlockItem(depot, in_page_embed_pix);
				return slim_false;
			}
			if (plugin_pix)
				in_info->fAWSEmbedWindow = TNSPlugin_Window(self->fClass->fNSPlugin, plugin_pix);
			page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE;
		}
		TPageDepot_UnlockItem(depot, in_page_embed_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_MEDIA */
