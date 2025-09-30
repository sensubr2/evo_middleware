/*
	slim_pmaker_meta.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_FEED

static slim_bool
TMetaPageMaker_AppendElement(TMetaPageMaker *self, slim_pix in_parent_element_pix, slim_pix in_pix,
							 TOutlineItem *in_item, TElementStyle *in_style)
{
	slim_pix element_pix;
	slim_bool ok;

	element_pix = slim_pix_nil;
	ok = TPageEditor_AppendElement(self->fBase.fPageEditor,
		in_parent_element_pix, &self->fBase.fBeforeThis, in_pix, in_style, &element_pix);
	if (ok)
		in_item->uElement.fEditorElement = element_pix;
	return ok;
}

static slim_bool
TMetaPageMaker_AppendIFrameElement(TMetaPageMaker *self, slim_pix in_parent_element_pix, slim_pix in_page_frame_pix,
								   TOutlineItem *in_item, TElementStyle *in_style)
{
	slim_pix element_pix;
	slim_bool ok;

	element_pix = slim_pix_nil;
	ok = TPageEditor_AppendIFrameElement(self->fBase.fPageEditor,
		in_parent_element_pix, &self->fBase.fBeforeThis, in_style, in_page_frame_pix, &element_pix);
	if (ok)
		in_item->uElement.fEditorElement = element_pix;
	return ok;
}


static slim_int
TMetaPageMaker_LookUpCSSStyle(TMetaPageMaker *self, TOutlineItem *in_item,
							  slim_pix *out_style_pix)
{
	slim_pix style_pix, dummy_pix;
	THTMLElementInfo *dummy_token = slim_nil;
	TxxMLInfo *info;
	TxxMLElementInfo *elem_info;
	TPageOutline *outline;
	TOutlineNameID nameid;
	slim_int err;

	*out_style_pix = slim_pix_nil;
	if (in_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_E_NOTFOUND;

	elem_info = TOutlineItem_GetMetaElementInfo(in_item);
	switch (elem_info->fBase.fID) {
	case SLIM_TKID_METAEL_ANCHOR:
		dummy_token = SLIM_TOKEN_HTEL_a;
		break;
	}
	if (!dummy_token)
		return SLIM_E_NOTFOUND;

	outline = TPageMaker_PageOutline(self);
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)dummy_token);
	dummy_pix = TPageOutline_NewElement(TPageMaker_PageOutline(self), &nameid, slim_pix_nil, -1);
	if (!dummy_pix)
		return SLIM_E_NOMEM;
	err = TPageMaker_LookUpCSSStyle0(&self->fBase, dummy_pix, slim_pix_nil, &style_pix);
	TPageMaker_RemoveItem(self, dummy_pix);
	if (err != SLIM_E_OK)
		return err;
	*out_style_pix = style_pix;
	return SLIM_E_OK;
}

static slim_bool
TMetaPageMaker_StyleAnchor(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item,
						  TElementStyleInitializer *in_style_init, slim_bool in_valid)
{
	TEditorItem_Element *element;
	TPageEventTarget *evt;
	slim_pix style_pix = slim_pix_nil;
	slim_int err;
	slim_bool valid = slim_false;

	if (in_item->uElement.fEditorElement) {
		/* dynamic style change */
		element = TPageEditor_LocateItem(self->fBase.fPageEditor, in_item->uElement.fEditorElement);
		if (element->fEventTarget) {
			evt = TPageDepot_LocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
			if (evt->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED))
				valid = slim_true;
			TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
		}
		TPageEditor_UnlocateItem(self->fBase.fPageEditor, in_item->uElement.fEditorElement);
	} else {
		valid = in_valid;
	}

	if (valid) {
		err = TMetaPageMaker_LookUpCSSStyle(self, in_item, &style_pix);
		if (err == SLIM_E_NOMEM)
			return slim_false;
		if (err != SLIM_E_OK) {
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLUE);	/* Ugh!: */
			return slim_true;
		}
		TPageDepot_SetCSSStyle(TPageMaker_PageDepot(self), in_style_init, style_pix);
	}

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INLINE);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_800);
	if (!TPageDepot_IsInvalidCSSStyle(&self->fBase.fPane->fPageDepot, style_pix)) {
		TCSSDict_ReduceLookupEntry(&self->fBase.fPane->fPageDepot.fCSSParser.fDict, style_pix);
	}
	return slim_true;
}

static slim_bool
TMetaPageMaker_FormatAnchor(TMetaPageMaker *self, slim_pix in_parent_element_pix, slim_pix in_pix,
							TOutlineItem *in_item, TElementStyle *in_style)
{
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_char *s;
	slim_int len, pseudo, accept_event_type, err;
	slim_pix data_pix, event_target_pix, listener_pix, style_pix;
	slim_bool ok;
	TURLString link_url, link_url2;
	TPageEventTarget *target;
	TEditorItem_Element *element;
	TPageDepot *depot;
	TPageOutline *outline;

	SLIM_INT_UNINITIALIZE(pseudo);

	depot = TPageMaker_PageDepot(self);
	style_class = &TPageMaker_PageDepot(self)->fElementStyleClass;
	outline = TPageMaker_PageOutline(self);

	data_pix = ((TMetaBox_Anchor *)in_item)->fURLStringPix;
	SLIM_ASSERT(data_pix != slim_pix_nil);
	len = TPageOutline_GetDataPoolItemSize(outline, data_pix);
	if (len == 0)
		return slim_true;
	s = TPageOutline_LockDataPoolItem(outline, data_pix);
	link_url = URLString_NewSS(s, len);
	TPageOutline_UnlockDataPoolItem(outline, data_pix);
	if (link_url == slim_nil)
		return slim_false;

	if (!TPageMaker_IsValidURI(&self->fBase, in_pix, in_item, link_url)) {
		TURLString_Delete(link_url);
		return slim_true;
	}

	/* append pseudo class style */
	if (link_url) {
		TURLString_MakeURLWithoutFragment(link_url,
			TBrowser_URLSchemeInfoClass(TPageMaker_Browser(self)), &link_url2);
		pseudo = SLIM_CSS_PSEUDO_NONE;
		if (link_url2 && TBrowserVisit_Find(&self->fBase.fPane->fBrowserWindow->fClass->fBrowserVisit, link_url2))
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
		else
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
		if (link_url2)
			TURLString_Delete(link_url2);

		TElementStyle_Initialize(&empty_style, style_class);
		TElementStyle_Initialize(in_style, style_class);
		ok = ElementStyle_StartInit(&style_init, style_class, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER);
		if (ok) {
			ElementStyle_Init_SetPseudo(&style_init, pseudo);
			ok = TMetaPageMaker_StyleAnchor(self, in_pix, in_item, &style_init, slim_true);
			ok = ElementStyle_EndInit(&style_init) && ok;
		}
		TElementStyle_Tidy(&empty_style, style_class);
		if (!ok)
			goto error_exit;

		if (!TMetaPageMaker_AppendElement(self, in_parent_element_pix, in_pix, in_item, in_style))
			goto error_exit;
	}

	/* Create event target */
	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_item->uElement.fEditorElement, in_pix);
	if (event_target_pix == slim_pix_nil)
		goto error_exit;

	/* src anchor listener */
	listener_pix = TPageDepot_NewSrcAnchorListener(depot, link_url, slim_nil);
	TURLString_Delete(link_url);
	link_url = slim_nil;
	if (listener_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);

	target = TPageDepot_LocateItem(depot, event_target_pix);
	element = TPageEditor_LocateItem(TPageMaker_PageEditor(self), in_item->uElement.fEditorElement);
	if (CSSParser_IsPseudo(pseudo, SLIM_TKID_CSSPD_visited)){
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_VISITED;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_VISITED;
	}else if (CSSParser_IsPseudo(pseudo, SLIM_TKID_CSSPD_link)){
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
	}
	TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), in_item->uElement.fEditorElement);
	TPageDepot_UnlocateItem(depot, event_target_pix);

	/* pseudo :focus */
	accept_event_type = SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR;

	err = TMetaPageMaker_LookUpCSSStyle(self, in_item, &style_pix);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	listener_pix = TPageDepot_NewObserveStateListener(depot, accept_event_type, style_pix);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);

	return slim_true;

error_exit:
	if (link_url)
		TURLString_Delete(link_url);
	return slim_false;
}

static slim_bool
TBrowserPane_SetEmbeddedContent(TBrowserPane *self, TURLString in_url, slim_int in_content_type,
		slim_byte *in_data, slim_int in_data_len, slim_int in_charset, slim_int in_flag)
{
	slim_int err;
	TContent content;
	slim_bool ok;

	TBrowser_ZapHistoryEntryRelatedCommands(self->fBrowserWindow->fApp,
		self->fBrowserWindow, self, self->fBrowserWindow->fHistory.fCurrentEntry);
	TBrowserPane_AbortOne(self, SLIM_PANE_ABORT_CONTENT, slim_false);

	err = Content_OpenDocumentWrite(self->fClass->fContentClass, in_url, in_content_type,
		in_charset, in_flag, &content);
	if (err != SLIM_E_OK)
		return slim_false;

	if (in_data && in_data_len) {
		ok = TContent_DocumentWrite(content, in_data, in_data_len);
	}else{
		ok = slim_true;
	}
	if (ok) {
		TBrowserPane_OpenNextContent(self, content);
		TContent_CloseDocumentWrite(self->fNextContent);
	} else {
		TContent_Close(content);
		return slim_false;
	}

	/* for pane pref restriction */
	self->fNextFlag |= SLIM_PANE_PSEUDO_PLACEHOLDER;

	return slim_true;
}

static slim_bool
TMetaPageMaker_FormatIFrame(TMetaPageMaker *self, slim_pix in_parent_element_pix, slim_pix in_pix,
							TOutlineItem *in_item, TElementStyle *in_style)
{
	TPageEventTarget *target;
	TPageDepot *depot;
	TPageOutline *outline;
	TPageFrame *page_frame;
	TURLString url;
	slim_pix data_pix, base_url_pix, event_target_pix, listener_pix, page_frame_pix;
	slim_byte *p;
	slim_char *s;
	slim_int len, mimetype, chset, flag;
	slim_bool ok = slim_true;

	depot = TPageMaker_PageDepot(self);
	outline = TPageMaker_PageOutline(self);

	mimetype = ((TMetaBox_IFrame *)in_item)->fMIMEType;
	data_pix = ((TMetaBox_IFrame *)in_item)->fContentDataPix;
	SLIM_ASSERT(data_pix != slim_pix_nil);
	len = TPageOutline_GetDataPoolItemSize(outline, data_pix);
	if (len == 0)
		return slim_true;

	page_frame_pix = ((TMetaBox_IFrame *)in_item)->fPageFrame;
	if (page_frame_pix == slim_pix_nil) {
		page_frame_pix = TPageDepot_NewPageFrame(TPageMaker_PageDepot(self), in_pix);
		if (page_frame_pix == slim_pix_nil)
			return slim_false;
		TPageDepot_ChainPageFrame(TPageMaker_PageDepot(self), slim_pix_nil, slim_pix_nil, page_frame_pix);
		((TMetaBox_IFrame *)in_item)->fPageFrame = page_frame_pix;
	}
	page_frame = TPageDepot_LocateItem(depot, page_frame_pix);
	page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_IFRAME;
	TPageDepot_UnlocateItem(depot, page_frame_pix);

	if (!TMetaPageMaker_AppendIFrameElement(self, in_parent_element_pix, page_frame_pix, in_item, in_style))
		return slim_false;

	/* create event target */
	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_item->uElement.fEditorElement, in_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;

	page_frame = TPageDepot_LockItem(depot, page_frame_pix);
	if (page_frame->fBrowserPane) {
		flag = SLIM_CONTENT_BY_FRAME|SLIM_CONTENT_BY_DOCWRITE;
		if (depot->fPane->fContent && (TContent_By(depot->fPane->fContent) & SLIM_CONTENT_BY_RELOAD))
			flag |= SLIM_CONTENT_BY_RELOAD;

		base_url_pix = ((TMetaBox_IFrame *)in_item)->fBaseURLStringPix;
		if (base_url_pix != slim_pix_nil) {
			s = TPageOutline_LockDataPoolItem(outline, base_url_pix);
			url = URLString_NewSS(s, TPageOutline_GetDataPoolItemSize(outline, base_url_pix));
			TPageOutline_UnlockDataPoolItem(outline, base_url_pix);
			if (url == slim_nil) {
				ok = slim_false;
			}
		} else {
			url = TBrowserPane_URL(depot->fPane);
			SLIM_ASSERT(url);
		}
		if (ok) {
			chset = TPageOutline_ContentStringCharSet(outline);
			p = TPageOutline_LockDataPoolItem(outline, data_pix);
			ok = TBrowserPane_SetEmbeddedContent(page_frame->fBrowserPane, url, mimetype, p, len, chset, flag);
			TPageOutline_UnlockDataPoolItem(outline, data_pix);
			if (ok) {
				/* validate event target */
				target = TPageDepot_LocateItem(depot, event_target_pix);
				target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_IFRAME;
				if(TPageDepot_CheckFlag(depot, SLIM_DEPOT_DISABLE_USERACTION))
					target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
				TPageDepot_UnlocateItem(depot, event_target_pix);

				/* pseudo :focus */
				listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix,
																			SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, slim_pix_nil);
				if (listener_pix == slim_pix_nil)
					ok = slim_false;
			}
			if (base_url_pix != slim_pix_nil) {
				TURLString_Delete(url);
			}
		}
	} else {
		/* too many pane etc. */
		ok = slim_true;
	}
	TPageDepot_UnlockItem(depot, page_frame_pix);
	return ok;
}


static slim_bool
TMetaPageMaker_InitRootStyle(TMetaPageMaker *self, TElementStyle *out_root_style, TElementStyle *out_body_style)
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_int margin_width, margin_height;

#if 0
	margin_width = TPageMaker_Browser(self)->fPref.fCanvasMarginWidth;
	margin_height = TPageMaker_Browser(self)->fPref.fCanvasMarginHeight;
#else
	margin_width = margin_height = 0;
#endif
	if (TPageMaker_PageLayout(self)->fReqMarginWidth != -1)
		margin_width = TPageMaker_PageLayout(self)->fReqMarginWidth;
	if (TPageMaker_PageLayout(self)->fReqMarginHeight != -1)
		margin_height = TPageMaker_PageLayout(self)->fReqMarginHeight;

	TElementStyle_Initialize(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	if (!ElementStyle_StartInit(&style_init, &TPageMaker_PageDepot(self)->fElementStyleClass,
		out_root_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) {
		TElementStyle_Tidy(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
		return slim_false;
	}
	ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
	ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_LIGHTGRAY);
	ElementStyle_EndInit(&style_init);
	TElementStyle_Tidy(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);

	TElementStyle_Initialize(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	if (!ElementStyle_StartInit(&style_init, &TPageMaker_PageDepot(self)->fElementStyleClass,
		out_body_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) {
		TElementStyle_Tidy(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
		return slim_false;
	}
	ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
	ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, margin_height);
	ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, margin_width);
	ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, margin_height);
	ElementStyle_Init_AddInteger(&style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, margin_width);
	ElementStyle_EndInit(&style_init);
	TElementStyle_Tidy(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);

	return slim_true;
}

static slim_bool
TMetaPageMaker_InitStyleX(TPageMaker *in_self, slim_pix in_pix, TOutlineItem *in_item,
						 TElementStyleInitializer *in_style_init)
{
	TMetaPageMaker *self = (TMetaPageMaker *)in_self;
	TxxMLElementInfo *info;

	info = TOutlineItem_GetMetaElementInfo(in_item);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_METAEL_ITEM:
			if ((((TMetaBox_ItemElement *)in_item)->fFlag & SLIM_METABOX_ITEM_FLAG_INVISIBLE) == SLIM_METABOX_ITEM_FLAG_INVISIBLE) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
			} else {
				if (((TMetaBox_ItemElement *)in_item)->fFlag & SLIM_METABOX_ITEM_FLAG_DOCUMENT) {
					ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_CENTER);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, 8);
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, 8);
				}
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, 1);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX, 1);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_UNIT_PX, 1);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, SLIM_STYLE_UNIT_PX, 1);
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_WHITE);
			}
			break;
		case SLIM_TKID_METAEL_HEADER:
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
			break;
		case SLIM_TKID_METAEL_BODY:
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, 1);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX, 1);
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
			break;
		case SLIM_TKID_METAEL_FOOTER:
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
			ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SMALLER, 0);
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_RIGHT);
			break;
		case SLIM_TKID_METAEL_BLOCK:
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
			break;
		case SLIM_TKID_METAEL_ANCHOR:
			TMetaPageMaker_StyleAnchor(self, in_pix, in_item, in_style_init, slim_false);
			break;
		case SLIM_TKID_METAEL_IFRAME:
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PERCENT,
				SLIM_DECIMAL_FIXED_POINT(100, 1));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PERCENT,
				SLIM_DECIMAL_FIXED_POINT(50, 1));	/* Ugh!: */
			break;
		default:
			break;
		}
	} else {
		/* TODO: compound document */
	}
	return slim_true;
}

static slim_bool
TMetaPageMaker_InitStyle(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item, TElementStyle *out_style)
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_bool result;

	TElementStyle_Initialize(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	TElementStyle_Initialize(out_style, &TPageMaker_PageDepot(self)->fElementStyleClass);

	result = ElementStyle_StartInit(&style_init, &TPageMaker_PageDepot(self)->fElementStyleClass, out_style, &empty_style, SLIM_STYLE_TYPE_BROWSER);
	if (!result)
		goto cleanup;

	if (self->fBase.fClass->fInitStyleProc)
		result = (*self->fBase.fClass->fInitStyleProc)((TPageMaker *)self, in_pix, in_item, &style_init);
	else
		result = slim_false;

	if (result)
		result = ElementStyle_EndInit(&style_init);
	else
		ElementStyle_AbortInit(&style_init);
cleanup:
	TElementStyle_Tidy(&empty_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	return result;
}

static slim_bool
TMetaPageMaker_FormatRoot(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item)
{
	slim_pix root_element_pix, body_element_pix, body_box_pix;
	TElementStyle root_style, body_style;
	TEditorItem_Block *block;
	TEditorBeforeThis info;
	slim_bool ok = slim_false;

	TElementStyle_Initialize(&root_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	TElementStyle_Initialize(&body_style, &TPageMaker_PageDepot(self)->fElementStyleClass);

	if (TMetaPageMaker_InitRootStyle(self, &root_style, &body_style)) {
		TPageLayout_StartBody(self->fBase.fPageLayout);
		root_element_pix = TPageEditor_PrepareRoot(self->fBase.fPageEditor, &root_style);
		body_element_pix = slim_pix_nil;
		if (root_element_pix != slim_pix_nil) {
			TEditorBeforeThis_Initialize(&info);
			ok = TPageEditor_AddElement(self->fBase.fPageEditor,
				root_element_pix, slim_pix_nil, &body_style, slim_nil, slim_false, &body_element_pix);
			ok = ok && TPageEditor_ComputeCurrentStyle(self->fBase.fPageEditor, body_element_pix);
			ok = ok && TPageEditor_AppendBlock(self->fBase.fPageEditor, root_element_pix,
				&info, body_element_pix, SLIM_EDITOR_BOX_BLOCK);
			if (ok) {
				body_box_pix = TPageEditor_ElementBoxPix(self->fBase.fPageEditor, body_element_pix);
				block = TPageEditor_LocateItem(self->fBase.fPageEditor, body_box_pix);
				block->fBlockFlag |= SLIM_EDITOR_BLOCK_DOCBASE;
				TPageEditor_UnlocateItem(self->fBase.fPageEditor, body_box_pix);
			}
		}
	}

	TElementStyle_Tidy(&body_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	TElementStyle_Tidy(&root_style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	return ok;
}

static slim_bool
TMetaPageMaker_CheckElementIsFormattable(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item)
{
	TxxMLElementInfo *info;

	info = TOutlineItem_GetMetaElementInfo(in_item);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_METAEL_ITEM:
		case SLIM_TKID_METAEL_HEADER:
		case SLIM_TKID_METAEL_BODY:
		case SLIM_TKID_METAEL_FOOTER:
		case SLIM_TKID_METAEL_BLOCK:
		case SLIM_TKID_METAEL_ANCHOR:
		case SLIM_TKID_METAEL_IFRAME:
			return slim_true;
		default:
			return slim_false;
		}
	} else {
		return slim_true;
	}
}

static slim_bool
TMetaPageMaker_FormatOpenElement(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item)
{
	slim_pix parent_pix, parent_element_pix;
	TOutlineItem_Element *parent_item;
	TElementStyle style;
	slim_bool ok;
	TxxMLElementInfo *info;

	if (!TMetaPageMaker_InitStyle(self, in_pix, in_item, &style))
		return slim_false;

	parent_pix = TPageMaker_ParentItem(self, in_pix);
	if (parent_pix == TPageMaker_Root(self)) {
		parent_element_pix = TPageEditor_LastChild(self->fBase.fPageEditor, self->fBase.fPageEditor->fElementRoot);
	} else {
		parent_item = TPageMaker_LocateItem(self, parent_pix);
		parent_element_pix = parent_item->fEditorElement;
		TPageMaker_UnlocateItem(self, parent_pix);
	}
	SLIM_ASSERT(parent_element_pix != slim_pix_nil);

	info = TOutlineItem_GetMetaElementInfo(in_item);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_METAEL_ANCHOR:
			ok = TMetaPageMaker_FormatAnchor(self, parent_element_pix, in_pix, in_item, &style);
			break;
		case SLIM_TKID_METAEL_IFRAME:
			ok = TMetaPageMaker_FormatIFrame(self, parent_element_pix, in_pix, in_item, &style);
			break;
		default:
			ok = TMetaPageMaker_AppendElement(self, parent_element_pix, in_pix, in_item, &style);
			break;
		}
	} else {
		/* TODO: compound document */
		ok = TMetaPageMaker_AppendElement(self, parent_element_pix, in_pix, in_item, &style);
	}

	TElementStyle_Tidy(&style, &TPageMaker_PageDepot(self)->fElementStyleClass);
	if (!ok)
		return slim_false;
	self->fElementPix = in_item->uElement.fEditorElement;
	return slim_true;
}

static slim_bool
TMetaPageMaker_FormatCloseElement(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item)
{
	slim_pix parent_pix, parent_element_pix;
	TOutlineItem_Element *parent_item;
	slim_bool ok;
	TxxMLElementInfo *info;

	parent_pix = TPageMaker_ParentItem(self, in_pix);
	if (parent_pix == TPageMaker_Root(self)) {
		parent_element_pix = self->fBase.fPageEditor->fElementRoot;
	} else {
		parent_item = TPageMaker_LocateItem(self, parent_pix);
		parent_element_pix = parent_item->fEditorElement;
		TPageMaker_UnlocateItem(self, parent_pix);
	}
	SLIM_ASSERT(parent_element_pix != slim_pix_nil);

	SLIM_ASSERT(in_item->uElement.fEditorElement != slim_pix_nil);
	info = TOutlineItem_GetMetaElementInfo(in_item);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_METAEL_IFRAME:
			ok = slim_true;
			break;
		default:
			ok = TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), &self->fBase.fBeforeThis, in_item->uElement.fEditorElement);
			break;
		}
	} else {
		/* TODO: compound document */
		ok = TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), &self->fBase.fBeforeThis, in_item->uElement.fEditorElement);
	}

	self->fElementPix = parent_element_pix;
	return ok;
}

static slim_bool
TMetaPageMaker_FormatText(TMetaPageMaker *self, slim_pix in_pix, TOutlineItem *in_item)
{
	TMetaBox_Text *item = (TMetaBox_Text *)in_item;
	slim_pix elem_pix;

	elem_pix = 	self->fElementPix;
	if (elem_pix == slim_pix_nil)
		return slim_true;	/* Ugh!: root element is unknown */

	if (in_item->uObject.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
		return TPageEditor_AppendNBSPText(self->fBase.fPageEditor, elem_pix, &self->fBase.fBeforeThis,
			in_item->uText.fOffset, in_item->uText.fLength, &item->fEditorTextNode);
	} else if (in_item->uObject.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_SHY) {
		return TPageEditor_AppendSHYText(self->fBase.fPageEditor, elem_pix, &self->fBase.fBeforeThis,
			in_item->uText.fOffset, in_item->uText.fLength, &item->fEditorTextNode);
	} else {
		return TPageEditor_AppendText(self->fBase.fPageEditor, elem_pix, &self->fBase.fBeforeThis,
			in_item->uText.fOffset, in_item->uText.fLength, &item->fEditorTextNode);
	}
}

static slim_int
TMetaPageMaker_Progress(TPageMaker *base)
{
	TMetaPageMaker *self = (TMetaPageMaker *)base;
	slim_int start, max_stay_time, to_dir, dir;
	slim_pix to_pix, pix;
	slim_bool ok;
	TPageOutline *outline;
	TPageEditor *editor;
	TOutlineItem *item;
	
	if (self->fFlag & SLIM_METAPMAKER_FLAG_DONE)
		return SLIM_POLL_DONE;

	max_stay_time = TPageMaker_Browser(self)->fPref.fPageMakerMaxStayTime;
	start = slimGetTickCount();

	outline = TPageMaker_PageOutline(self);
	editor = TPageMaker_PageEditor(self);
	TPageOutline_Readable(outline, &to_pix, &to_dir);
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;

	ok = slim_true;
	do {
		if (TPageOutlineTraverse_Visited(&self->fTrav, to_pix, to_dir))
			break;
		TPageOutlineTraverse_Next(&self->fTrav, outline, &pix, &dir);
		
		item = TPageOutline_LockItem(outline, pix);
		switch (item->uObject.fType->fID){
		case SLIM_OUTLINE_TYPEID_ROOT:
			if (dir == SLIM_DOWN) {
				ok = TMetaPageMaker_FormatRoot(self, pix, item);
			} else {
				TPageEditor_NotifyAppendFinished(editor);
				ok = slim_true;
			}
			break;
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			if (!TMetaPageMaker_CheckElementIsFormattable(self, pix, item)) {
				if (dir == SLIM_DOWN) {
					/* assume desendants are complete and readable */
					TPageOutlineTraverse_SkipDescendants(&self->fTrav);
				}
				ok = slim_true;				
			} else {
				if (dir == SLIM_DOWN)
					ok = TMetaPageMaker_FormatOpenElement(self, pix, item);
				else
					ok = TMetaPageMaker_FormatCloseElement(self, pix, item);
			}
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
			if (dir == SLIM_DOWN) {
				ok = TMetaPageMaker_FormatText(self, pix, item);
			}
			break;
		}
		TPageOutline_UnlockItem(outline, pix);
		if (!ok) {
			self->fFlag |= SLIM_METAPMAKER_FLAG_DONE|SLIM_METAPMAKER_FLAG_ERROR;
			break;
		}
		if (TPageOutlineTraverse_Visited(&self->fTrav, TPageOutline_Root(outline), SLIM_UP)){
			self->fFlag |= SLIM_METAPMAKER_FLAG_DONE;
			break;
		}
	} while (max_stay_time < 0 ? slim_true : (slimGetTickCount() - start) < max_stay_time);

	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if (self->fFlag & SLIM_METAPMAKER_FLAG_DONE) {
		TEditorFormatState format_state;
		TPageEditor_NotifyAppendFinished(editor);
		format_state.fMode = SLIM_EDITOR_FORMAT_APPENDED;
		TPageEditor_FormatAll(editor, &format_state);
		return ok ? SLIM_POLL_DONE : SLIM_POLL_ERROR;
	}
	return ok ? SLIM_POLL_CONTINUE : SLIM_POLL_ERROR;
}

static slim_bool
TMetaPageMaker_Start(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	TMetaPageMaker *self = (TMetaPageMaker *)in_self;

	self->fFlag = SLIM_FLAG_NONE;
	self->fElementPix = slim_pix_nil;
	TPageOutlineTraverse_Initialize(&self->fTrav, TPageMaker_Root(self), SLIM_DOWN);

	if (TPageOutline_HTMLQuirksMode(TPageMaker_PageOutline(self))){
		TPageEditor_SetHTMLQuirksMode(TPageMaker_PageEditor(self), slim_true);
	}else{
		TPageEditor_SetHTMLQuirksMode(TPageMaker_PageEditor(self), slim_false);
	}
	if (TPageOutline_FullStandardsMode(TPageMaker_PageOutline(self))){
		TPageEditor_SetFullStandardsMode(TPageMaker_PageEditor(self), slim_true);
	}else{
		TPageEditor_SetFullStandardsMode(TPageMaker_PageEditor(self), slim_false);
	}

	/* inhibit client pull of children iframes */
	TPageMaker_PageDepot(in_self)->fFlag |= SLIM_DEPOT_INHIBIT_CLIENTPULL;

	return slim_true;
}

static void
TMetaPageMaker_Abort(TPageMaker *in_self)
{
	TMetaPageMaker *self = (TMetaPageMaker *)in_self;
	self->fFlag |= SLIM_METAPMAKER_FLAG_DONE;
}

static void
TMetaPageMaker_Tidy(TPageMaker *in_self, slim_int in_reason)
{
	TMetaPageMaker *self = (TMetaPageMaker *)in_self;

	self->fFlag = SLIM_FLAG_NONE;
	self->fElementPix = slim_pix_nil;
	TPageOutlineTraverse_Initialize(&self->fTrav, TPageMaker_Root(self), SLIM_DOWN);
}

void
MetaPageMaker_Initialize(TMetaPageMakerClass *in_class)
{
	PageMaker_Initialize(&in_class->fBase);
	in_class->fBase.fPageMakerType = SLIM_PAGEMAKER_META;
	in_class->fBase.fStartProc = TMetaPageMaker_Start;
	in_class->fBase.fTidyProc = TMetaPageMaker_Tidy;
	in_class->fBase.fProgressProc = TMetaPageMaker_Progress;
	in_class->fBase.fAbortProc = TMetaPageMaker_Abort;
	in_class->fBase.fInitStyleProc = TMetaPageMaker_InitStyleX;
}

void
MetaPageMaker_Finalize(TMetaPageMakerClass *in_class)
{
	;
}

static slim_bool
MetaPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	TBrowserPane *pane = in_netdoc->fNetDocChain->fPane;

	return TPageMaker_Start((TPageMaker *)&pane->fPageMakerStore, &TBrowserPane_Browser(pane)->fMetaPageMakerClass.fBase, in_netdoc, pane);
}

static slim_int
MetaPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	TxxMLElementInfo *info;

	if (in_outline_item_type == SLIM_OUTLINE_TYPEID_TEXT)
		return sizeof(TMetaBox_Text);
	if (in_outline_item_type == SLIM_OUTLINE_TYPEID_ROOT)
		return in_default_size;
	if (TOutlineNameID_IsMeta(in_nameid)) {
		info = TOutlineNameID_ToMetaElementInfoX(in_nameid, slim_nil);
		switch (info->fBase.fID) {
		case SLIM_TKID_METAEL_ITEM:
			return sizeof(TMetaBox_ItemElement);
		case SLIM_TKID_METAEL_TEXT:
			return sizeof(TMetaBox_TextElement);
		case SLIM_TKID_METAEL_LINK:
			return sizeof(TMetaBox_LinkElement);
		case SLIM_TKID_METAEL_CONTENT:
			return sizeof(TMetaBox_ContentElement);
		case SLIM_TKID_METAEL_CATEGORY:
			return sizeof(TMetaBox_CategoryElement);
		case SLIM_TKID_METAEL_PERSON:
			return sizeof(TMetaBox_PersonElement);
		case SLIM_TKID_METAEL_DATE:
			return sizeof(TMetaBox_DateElement);
		case SLIM_TKID_METAEL_INTEGER:
			return sizeof(TMetaBox_IntegerElement);
		case SLIM_TKID_METAEL_HEADER:
			return sizeof(TMetaBox_Header);
		case SLIM_TKID_METAEL_BODY:
			return sizeof(TMetaBox_Body);
		case SLIM_TKID_METAEL_FOOTER:
			return sizeof(TMetaBox_Footer);
		case SLIM_TKID_METAEL_BLOCK:
			return sizeof(TMetaBox_Block);
		case SLIM_TKID_METAEL_ANCHOR:
			return sizeof(TMetaBox_Anchor);
		case SLIM_TKID_METAEL_IFRAME:
			return sizeof(TMetaBox_IFrame);
		default:
			return sizeof(TMetaBox_Element);
		}
	}
	return in_default_size;
}

void
MetaPageMaker_InitNetDocProcessor(TNetDocProcessorClass *procclass)
{
	procclass->fStartProc = MetaPageMaker_NotifyStart;
	procclass->fItemSizeProc = MetaPageMaker_ItemSize;
}

#endif /* SLIM_CONFIG_USE_FEED */
