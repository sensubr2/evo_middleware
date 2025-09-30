/*
	slim_parser_viewercontent.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/vwrpmake.h>


/*
 * NetDocProcesser
 */
slim_bool
ViewerContentPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	TBrowserPane *pane;
	TPageMakerClass *pagemaker_class;
	TPageMaker *pagemaker;
	TBrowser *browser;

	pane = in_netdoc->fNetDocChain->fPane;
	browser = pane->fClass->fBrowser;
	pagemaker_class = (TPageMakerClass *)&browser->fViewerContentPageMakerClass;
	pagemaker = (TPageMaker *)&pane->fPageMakerStore;
	if (!TPageMaker_Start(pagemaker, pagemaker_class, in_netdoc, pane))
		return slim_false;
	return slim_true;
}

void
ViewerContentProcessor_Initialize(TNetDocProcessorClass *in_class)
{
	in_class->fStartProc = ViewerContentPageMaker_NotifyStart;
	in_class->fItemSizeProc = HTMLPageMaker_ItemSize;
}


/*
 * Misc 
 */

static void
TViewerContentPageMaker_OnOpenCloseDummy(TViewerContentPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_open, slim_int in_state)
{
	slim_int *p_mode, idx, flag;
	THTMLElementInfo *elem_info;
	TViewerContent vwrcont;

	vwrcont = TViewerContentPageMaker_GetViewerContent(self);
	SLIM_ASSERT(vwrcont != slim_nil);

	switch(in_state){
	case SLIM_HTMLPMAKER_STATE_PREPARE:
		p_mode = &self->fPrepareMode;
		break;
	case SLIM_HTMLPMAKER_STATE_CHECK:
		p_mode = &self->fCheckMode;
		break;
	case SLIM_HTMLPMAKER_STATE_FORMAT:
		p_mode = &self->fFormatMode;
		if(in_open){
			idx = TViewerContentPageMaker_GetViewerContentIndex(self, in_pix);
			flag = TViewerContent_GetFlag(vwrcont, idx);
			if(flag & SLIM_VIEWERDATA_FLAG_READONLY_MODE){
				TPageDepot_SetFlag(TPageMaker_PageDepot(self), SLIM_DEPOT_DISABLE_USERACTION);
			}
		}else{
			TPageDepot_ClearFlag(TPageMaker_PageDepot(self), SLIM_DEPOT_DISABLE_USERACTION);
		}
		break;
	default:
		p_mode = slim_nil;
		SLIM_ASSERT(slim_false);
		break;
	}

	elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	if(!in_open){
		*p_mode = -1;
	}else{
		if(elem_info == SLIM_TOKEN_HTEL_dummy_viewer_system)
			*p_mode = SLIM_TKID_HTEL_dummy_viewer_system;
		else
			*p_mode = SLIM_TKID_HTEL_dummy_viewer_user;
	}
}

slim_bool THTMLPageMaker_AttrStyle_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);

static void
TViewerContentPageMaker_StylePrepare_ViewerDummy(TViewerContentPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageOutline *outline;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_char *s;
	slim_int slen, spec;
	TColor color;
	TPageDepot *depot;
	TCSSRulePrecSelInfo info;
	TStyleTuple style;

	outline = TPageMaker_PageOutline(self);
	depot = TPageMaker_PageDepot(self);

	spec = SLIM_CSS_SPECIFICITY_NONE;
	CSSParser_SetTypeSpecificity(&spec, SLIM_CSS_STYLE_TYPE_AUTHOR);

	TCSSRulePrecSelInfo_Tidy(&info);
	info.fNextPrecSelInfo = slim_pix_nil;

	/* link, vlink, alink */
	info.fType = SLIM_CSS_PRECSEL_PSEUDO;
	style.uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
	style.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
	style.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;

	TOutlineAttributesReader_Start(&reader, outline, in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_link:
			color = slim_www_read_html_color(s, slen);
			if(color == SLIM_COLOR_TRANSPARENT)
				break;
			style.uScalar.u.Color = color;
			info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_link;
			TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
			break;
		case SLIM_TKID_HTAT_vlink:
			color = slim_www_read_html_color(s, slen);
			if(color == SLIM_COLOR_TRANSPARENT)
				break;
			style.uScalar.u.Color = color;
			info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_visited;
			TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
			break;
		case SLIM_TKID_HTAT_alink:
			color = slim_www_read_html_color(s, slen);
			if(color == SLIM_COLOR_TRANSPARENT)
				break;
			style.uScalar.u.Color = color;
			info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_active;
			TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
			info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_focus;
			TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);
}

static void
TViewerContentPageMaker_AttrStyle_ViewerDummy(TViewerContentPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TPageOutline *outline;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_char *s;
	slim_int slen, idx, flag, font_size;
	TColor color;
	TViewerContent vwrcont = TViewerContentPageMaker_GetViewerContent(self);
;

	THTMLPageMaker_AttrStyle_BODY(&self->fBase, in_pix, in_box, in_style_init);

	outline = TPageMaker_PageOutline(self);
	TOutlineAttributesReader_Start(&reader, outline, in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_text:
			color = slim_www_read_html_color(s, slen);
			if (color == SLIM_COLOR_TRANSPARENT)
				break;
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color == SLIM_COLOR_TRANSPARENT)
				break;
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);

	/* font-size */
	idx = TViewerContentPageMaker_GetViewerContentIndex(self, in_pix);
	flag = TViewerContent_GetFlag(vwrcont, idx);
	font_size = ViewerContent_FontSize(flag);
	if(font_size == 0){
		font_size = 4;
	}

	switch(font_size){
	case SLIM_VIEWERDATA_FONTSIZE_XXSMALL:
		font_size = SLIM_FONT_SIZE_XXSMALL;
		break;
	case SLIM_VIEWERDATA_FONTSIZE_XSMALL:
		font_size = SLIM_FONT_SIZE_XSMALL;
		break;
	case SLIM_VIEWERDATA_FONTSIZE_SMALL:
		font_size = SLIM_FONT_SIZE_SMALL;
		break;
	case SLIM_VIEWERDATA_FONTSIZE_MEDIUM:
		font_size = SLIM_FONT_SIZE_MEDIUM;
		break;
	case SLIM_VIEWERDATA_FONTSIZE_LARGE:
		font_size = SLIM_FONT_SIZE_LARGE;
		break;
	case SLIM_VIEWERDATA_FONTSIZE_XLARGE:
		font_size = SLIM_FONT_SIZE_XLARGE;
		break;
	case SLIM_VIEWERDATA_FONTSIZE_XXLARGE:
		font_size = SLIM_FONT_SIZE_XXLARGE;
		break;
	}

	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, font_size);
	

}

static TColor
TViewerContentPageMaker_ReadRootBGColor(THTMLPageMaker *base)
{
	slim_pix body_pix, root_pix;
	TEditorItem_Element *editem;
	TPageEditor *editor = TPageMaker_PageEditor(base);
	TElementStyleReader reader;
	THTMLBox_Element *box;
	TColor bgcolor;

	body_pix = TPageOutline_FindHTMLBodyElement(THTMLPageMaker_PageOutline(base));

	box = TPageMaker_LocateItem(base, body_pix);
	root_pix = TPageEditor_ParentItem(editor, box->fBase.fEditorElement);
	TPageMaker_UnlocateItem(base, body_pix);
	
	editem = TPageEditor_LocateItem(editor, root_pix);
	TElementStyleReader_Locate(&reader, &editem->fCurrentStyle, TPageEditor_ElementStyleClass(editor));
	bgcolor = TElementStyleReader_BackgroundColor(&reader);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(editor, root_pix);

	if(bgcolor == SLIM_COLOR_TRANSPARENT){
		bgcolor = SLIM_COLOR_WHITE;
	}
	return bgcolor;
}

slim_bool
TViewerContentPageMaker_InitStyle(TPageMaker *base, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLBox *box = (THTMLBox *)in_item;
	THTMLElementInfo *elem_info;
	slim_int err;

	elem_info = TOutlineItem_GetHTMLElementInfo(in_item);
	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
	{
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_CLEAR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BOTH);
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, TViewerContentPageMaker_ReadRootBGColor(&self->fBase));
		TViewerContentPageMaker_AttrStyle_ViewerDummy(self, in_pix, box, in_style_init);
	}
		return slim_true;
	case SLIM_TKID_HTEL_dummy_viewer_root:
		/* do nothing */
		return slim_true;
	default:
		break;
	}
	if(!box->uElement.fStyle) {
		err = TPageMaker_LookUpCSSStyle0(base, in_pix, box->uElement.fBase.fAttrPix, &box->uElement.fStyle);
		if (err == SLIM_E_NOMEM)
			return slim_false;
	}

	return THTMLPageMaker_InitStyle(base, in_pix, in_item, in_style_init);
}

slim_int
TViewerContentPageMaker_GetViewerContentIndex(TViewerContentPageMaker *self, slim_pix in_pix)
{
	slim_int index, len;
	slim_pix dummy_pix;
	TPageOutline *outline;
	TOutlineItem *item;
	THTMLElementInfo *info;

	if(in_pix == slim_pix_nil){
		return -1;
	}

	outline = TPageMaker_PageOutline(self);
	
	item = TPageOutline_LocateItem(outline, in_pix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	TPageOutline_UnlocateItem(outline, in_pix);
	dummy_pix = in_pix;
	if(info != SLIM_TOKEN_HTEL_dummy_viewer_system &&
	   info != SLIM_TOKEN_HTEL_dummy_viewer_user && 
	   !TPageOutline_FindAncestorHTMLElementByTKID(outline, in_pix, SLIM_TKID_HTEL_dummy_viewer_system, &dummy_pix) &&
	   !TPageOutline_FindAncestorHTMLElementByTKID(outline, in_pix, SLIM_TKID_HTEL_dummy_viewer_user, &dummy_pix) ){
		return -1;
	}

	if(!TPageOutline_FindHTMLElementAttributeByTKID(outline, dummy_pix, SLIM_TKID_HTAT_dummy_vwrcontent_idx, &index, &len))
		return -1;
	return index;
}

/*
 * Prepare
 */

struct FindImage_Arg {
	slim_int fMode;
	TURLString fURL;
	slim_pix fPix;
};

static slim_int
PageInclusionList_Foreach_FindImage(slim_pix in_pix, TPageInclusion *in_inclusion, slim_opaque in_arg)
{
	struct FindImage_Arg *arg = (struct FindImage_Arg *)in_arg;
	TURLString url;

	if(in_inclusion->fInclusionType != SLIM_PAGEINCL_TYPE_IMAGE)
		return SLIM_FOREACH_E_CONTINUE;
	if(!in_inclusion->fContent)
		return SLIM_FOREACH_E_CONTINUE;

	if(arg->fMode == SLIM_TKID_HTEL_dummy_viewer_system)
		url = TContent_URL(in_inclusion->fContent);
	else
		url = in_inclusion->fRequestURL;

	if(!url)
		return SLIM_FOREACH_E_CONTINUE;

	if(TURLString_EqualUS(url, arg->fURL)){
		arg->fPix = in_pix;
		return SLIM_FOREACH_E_BREAK;
	}

	return SLIM_FOREACH_E_CONTINUE;
}

static slim_int
TViewerContentPageMaker_PrepareImageFromData(TViewerContentPageMaker *self, TURLString in_url, slim_pix *out_pix)
{
	slim_int index, flag, err;
	TContent content;
	slim_pix incl_pix;
	TURLString request_url;
	slim_bool is_icon;
	TPageInclusion_Image *image_incl;
	TViewerContent vwrcont = TViewerContentPageMaker_GetViewerContent(self);

	if(!out_pix || !in_url)
		return SLIM_E_GENERIC;
	index = TViewerContent_GetIndex(vwrcont, TURLString_Locate(in_url), TURLString_Length(in_url));
	TURLString_Unlocate(in_url);
	if(index < 0)
		return SLIM_E_NOTFOUND;
	if(TViewerContent_CheckFlag(vwrcont, index, SLIM_VIEWERDATA_FLAG_NO_DATA)){
		return SLIM_E_INVAL;
	}
	if(TViewerContent_CheckFlag(vwrcont, index, SLIM_VIEWERDATA_FLAG_FOR_SYSTEM)){
		if(self->fPrepareMode != SLIM_TKID_HTEL_dummy_viewer_system)
			return SLIM_E_INVAL;
		request_url = URLString_NewSS(slim_nil, 0);
	}else
		request_url = TViewerContent_GetURL(vwrcont, index);
	if(!request_url)
		return SLIM_E_NOMEM;

	err = TViewerContent_OpenContentByIndex(vwrcont, index, &content);
	if(err != SLIM_E_OK){
		TURLString_Delete(request_url);
		return err;
	}
	flag = SLIM_FLAG_NONE;
	is_icon = TViewerContent_CheckFlag(vwrcont, index, SLIM_VIEWERDATA_FLAG_AS_ICON);
	if(is_icon)
		flag |= SLIM_IMAGEINC_FORBID_PIRACY;

	incl_pix = TPageDepot_MakeImageInclusion(TPageMaker_PageDepot(self), request_url, content, flag);
	TURLString_Delete(request_url);

	if(!incl_pix){
		TContent_Close(content);
		return SLIM_E_NOMEM;
	}
	if(is_icon){
		/* Ugh! for Message R/F Viewer. should be configurable. */
		image_incl = TPageDepot_LocateItem(TPageMaker_PageDepot(self), incl_pix);
		image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE; /* always displayed */
		TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), incl_pix);
	}
	if(TViewerContent_CheckFlag(vwrcont, index, SLIM_VIEWERDATA_FLAG_INCOMPLETE)){
		iTContentSpec *ispec; iTContent *icont;	iTContentCoreSpec *icore_spec;
		image_incl = TPageDepot_LocateItem(TPageMaker_PageDepot(self), incl_pix);
		icont = TContent_Locate(image_incl->fBase.fContent);
		ispec = TContentSpec_Locate(icont->fContentSpec);
		ispec->fFlag |= SLIM_CONTENT_ABORT;
		icore_spec = TContentCoreSpec_Locate(ispec->fCoreSpec);
		icore_spec->fOriginLength += 10; /* Ugh!: ??? */
		TContentCoreSpec_Unlocate(ispec->fCoreSpec);
		TContentSpec_Unlocate(icont->fContentSpec);
		TContent_Unlocate(image_incl->fBase.fContent);
		TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), incl_pix);
	}
	*out_pix = incl_pix;
	return SLIM_E_OK;
}

static slim_int
TViewerContentPageMaker_PrepareOpenIMG(TViewerContentPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLBox_ImageElement *item = (THTMLBox_ImageElement *)in_box;
	TPageDepot *depot;
	struct FindImage_Arg arg;
	slim_int err;
	slim_split_ss url_ss;
	slim_offlen src;
	slim_pix incl_pix;
	
	if(!TPageMaker_FindHTMLAttribute(
		&self->fBase.fBase, in_box, SLIM_TKID_HTAT_src, &src.off, &src.len) || src.len < 1)
		return SLIM_E_OK;

	arg.fMode = self->fPrepareMode;
	arg.fPix = slim_pix_nil;
	arg.fURL = slim_nil;
	url_ss.s = TPageOutline_LockContentString(TPageMaker_PageOutline(self), src.off);
	url_ss.len = src.len;
	slim_ss_zapwhite(&url_ss.s, &url_ss.len);
	err = slim_www_make_html_url(TNetDoc_BaseURL(TPageMaker_NetDoc(self)), url_ss.s, url_ss.len, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self)), &TPageMaker_Browser(self)->fURLSchemeInfoClass, TPageMaker_Pane(self), &arg.fURL, slim_nil);
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	if(err == SLIM_E_NOMEM)
		return SLIM_E_NOMEM;

	depot = TPageMaker_PageDepot(self);

	item->fPageImage = slim_pix_nil;
	/* find image from inclusion list */
	TPageDepot_InclusionList_Foreach(depot, slim_pix_nil, PageInclusionList_Foreach_FindImage, (slim_opaque)&arg);
	incl_pix = arg.fPix;
	if(!incl_pix){
		err = TViewerContentPageMaker_PrepareImageFromData(self, arg.fURL, &incl_pix);
		if(err == SLIM_E_NOMEM)
			goto cleanup;
		if(err != SLIM_E_OK){
			slim_int flag = SLIM_FLAG_NONE;
			/* make empty inclusion */
			if(err == SLIM_E_NOTFOUND)
				flag = SLIM_IMAGEINC_NOTIMAGE;
			else
				flag = SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE;
			incl_pix = TPageDepot_MakeImageInclusion(depot, arg.fURL, slim_nil, flag);
			if(!incl_pix)
				goto cleanup;
			if(TBrowserPane_DisplayImage(TPageMaker_Pane(self)) && arg.fURL)
				TBrowser_PostViewerWindowRequestInclusion(TPageMaker_Browser(self), SLIM_PAGEINCL_TYPE_IMAGE, TPageMaker_Pane(self), arg.fURL);
		}
	}
	item->fPageImage = TPageDepot_NewPageImageWithInclusion(depot, incl_pix, slim_pix_nil, in_pix, slim_false);
cleanup:
	if(arg.fURL)
		TURLString_Delete(arg.fURL);
	return item->fPageImage ? SLIM_E_OK : SLIM_E_NOMEM;
}

/*
 * Format
 */

static void
CallbackEventListener_ViewerSrcAnchor_Tidy(TPageEventListener_CallBack* in_listener)
{
	TPageEventListener_ViewerSrcAnchor *listener = (TPageEventListener_ViewerSrcAnchor *)in_listener;

	if(listener->fURL)
		TURLString_Delete(listener->fURL);
	if(listener->fTarget)
		TFixedString_Delete(listener->fTarget);
}

void
CallbackEventListener_ViewerSrcAnchor_Handle(TPageDepot* self, slim_pix in_pix, TPageEventListener_CallBack* in_listener, TPageEvent* in_event)
{
	TPageEventListener_ViewerSrcAnchor *listener = (TPageEventListener_ViewerSrcAnchor *)in_listener;
	TBrowserCommand_ViewerWindowSetLocation cmd;

	if (listener->fURL == slim_nil)
		return;

	slim_memset(&cmd, 0, sizeof(TBrowserCommand_ViewerWindowSetLocation));
	cmd.fSrcPane = self->fPane;
	cmd.fURL = URLString_NewUS(listener->fURL);
	if(listener->fTarget)
		cmd.fTarget = FixedString_NewFS(listener->fTarget);
	cmd.fOutlinePix = listener->fOutlinePix;
	cmd.fMethod = SLIM_CONTENT_METHOD_GET;

	cmd.fFromSystem = (listener->fMode == SLIM_TKID_HTEL_dummy_viewer_system);

	TBrowser_PostViewerWindowSetLocation(TPageDepot_Browser(self), SLIM_BRWCMD_SUBTYPE_BY_SRCANCHOR, &cmd);
}

static slim_pix
TViewerContentPageMaker_NewAnchorListener(TViewerContentPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_listener_pix)
{
	slim_pix new_pix;
	TPageEventListener_SrcAnchor *src_listener;
	TPageEventListener_ViewerSrcAnchor *viewer_listener;

	new_pix = TPageDepot_NewCallBackListener(
		TPageMaker_PageDepot(self), SLIM_PAGEEVENT_TYPEID_ACTIVATE, SLIM_FLAG_NONE,
		CallbackEventListener_ViewerSrcAnchor_Handle, CallbackEventListener_ViewerSrcAnchor_Tidy,
		sizeof(TPageEventListener_ViewerSrcAnchor));
	if(!new_pix)
		return slim_pix_nil;

	src_listener = TPageDepot_LockItem(TPageMaker_PageDepot(self), in_listener_pix);
	viewer_listener = TPageDepot_LockItem(TPageMaker_PageDepot(self), new_pix);
	if(src_listener->fURL)
		viewer_listener->fURL = URLString_NewUS(src_listener->fURL);
	if(src_listener->fTarget)
		viewer_listener->fTarget = FixedString_NewFS(src_listener->fTarget);
	viewer_listener->fOutlinePix = in_pix;
	viewer_listener->fMode = self->fFormatMode;
	((TPageEventListener_Object *)src_listener)->fListenerFlag |= SLIM_PAGELISTENER_FLAG_DISABLE;
	TPageDepot_UnlockItem(TPageMaker_PageDepot(self), new_pix);
	TPageDepot_UnlockItem(TPageMaker_PageDepot(self), in_listener_pix);

	return new_pix;
}

static void
CallbackEventListener_ViewerFormSubmit_Handle(TPageDepot* self, slim_pix in_pix, TPageEventListener_CallBack* in_listener, TPageEvent* in_event)
{
	slim_bool ok;
	TPageInput *page_input;
	TPageForm *form;
	TPageEventListener_ViewerFormSubmit *listener = (TPageEventListener_ViewerFormSubmit *)in_listener;
	TBrowserCommand_ViewerWindowSetLocation cmd;
	slim_int err;

	slim_memset(&cmd, 0, sizeof(TBrowserCommand_ViewerWindowSetLocation));
	cmd.fSrcPane = self->fPane;

	in_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_CANCELED;

	if(!in_event->u.Form.fFiredInput)
		return;
	page_input = TPageDepot_LocateItem(self, in_event->u.Form.fFiredInput);
	ok = !(page_input->uCommon.fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED) &&
		(page_input->uCommon.fControlType == SLIM_PAGEINPUT_SUBMIT);
	TPageDepot_UnlocateItem(self, in_event->u.Form.fFiredInput);
	if(!ok)
		return;

	err = TPageDepot_MakePageFormActionURL(self, in_event->u.Form.fForm, &cmd.fURL, slim_nil);
	if (err == SLIM_E_NOMEM)
		return;
	else if (err != SLIM_E_OK)
		cmd.fURL = slim_nil;
	form = TPageDepot_LockItem(self, in_event->u.Form.fForm);
	if(form->fTarget)
		cmd.fTarget = FixedString_NewFS(form->fTarget);
	cmd.fOutlinePix = form->fOutlinePix;
	cmd.fMethod = form->fMethod;
	cmd.fPostData = TPageDepot_MakeQueryData(
		self, in_event->u.Form.fForm, in_event->u.Form.fFiredInput,
		form->fPostEncoding, slim_false, 0, 0);
	TPageDepot_UnlockItem(self, in_event->u.Form.fForm);
	cmd.fFromSystem = (listener->fMode == SLIM_TKID_HTEL_dummy_viewer_system);
	TBrowser_PostViewerWindowSetLocation(TPageDepot_Browser(self), SLIM_BRWCMD_SUBTYPE_BY_FORMSUBMIT, &cmd);
}

static slim_pix
TViewerContentPageMaker_NewFormSubmitListener(TViewerContentPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_pix new_pix;
	TPageEventListener_ViewerFormSubmit *viewer_listener;

	new_pix = TPageDepot_NewCallBackListener(
		TPageMaker_PageDepot(self), SLIM_PAGEEVENT_TYPEID_SUBMIT, SLIM_FLAG_NONE,
		CallbackEventListener_ViewerFormSubmit_Handle, slim_nil,
		sizeof(TPageEventListener_ViewerFormSubmit));
	if(!new_pix)
		return slim_pix_nil;

	viewer_listener = TPageDepot_LockItem(TPageMaker_PageDepot(self), new_pix);
	viewer_listener->fMode = self->fFormatMode;
	TPageDepot_UnlockItem(TPageMaker_PageDepot(self), new_pix);
	return new_pix;
}

static slim_int
TViewerContentPageMaker_FormatOpenAorFORM(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	slim_pix old_pix = slim_pix_nil, evt_pix, new_pix;
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	TPageDepot *depot = TPageMaker_PageDepot(self);
	THTMLBox *parent;
	slim_pix parent_pix;
	slim_bool ok;
	TElementStyle style;
	TElementStyleClass *style_class = &TPageMaker_PageDepot(base)->fElementStyleClass;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	TElementStyle_Initialize(&style, style_class);
	if(!THTMLPageMaker_PrepareElementStyle(base, in_pix, in_box, &style)){
		TElementStyle_Tidy(&style, style_class);
		return SLIM_E_NOMEM;
	}
	parent_pix = TPageMaker_ParentItem(base, in_pix);
	parent = TPageMaker_LockItem(base, parent_pix);
	if(elem_info == SLIM_TOKEN_HTEL_a){
		ok = THTMLPageMaker_OpenA(base, parent_pix, parent, &base->fBase.fBeforeThis, in_pix, in_box, &style);
	}else{
		ok = THTMLPageMaker_OpenFORM(base, parent_pix, parent, &base->fBase.fBeforeThis, in_pix, in_box, &style);
	}
	TElementStyle_Tidy(&style, style_class);
	TPageMaker_UnlockItem(base, parent_pix);

	if(!ok)
		return SLIM_E_NOMEM;
	evt_pix = TPageEditor_ElementEventTarget(
		TPageMaker_PageEditor(base), in_box->uElement.fBase.fEditorElement, in_pix);

	if(elem_info == SLIM_TOKEN_HTEL_a){
		old_pix = TPageDepot_FindEventListener(TPageMaker_PageDepot(base), evt_pix, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR, SLIM_PAGEEVENT_TYPEID_ACTIVATE);
		if (!old_pix)
			return SLIM_E_OK;
		new_pix = TViewerContentPageMaker_NewAnchorListener(self, in_pix, in_box, old_pix);
		TPageDepot_TidyEventListener(depot, old_pix, TPageDepot_LockItem(depot, old_pix));
		TPageDepot_UnlockItem(depot, old_pix);
		TPageDepot_RemoveItem(TPageMaker_PageDepot(base), old_pix);
	}else{
		new_pix = TViewerContentPageMaker_NewFormSubmitListener(self, in_pix, in_box);
	}

	if(!new_pix)
		return SLIM_E_NOMEM;
	TPageDepot_AppendEventListener(TPageMaker_PageDepot(base), evt_pix, new_pix);
	return SLIM_E_OK;
}


static slim_int
TViewerContentPageMaker_FormatOpenDummy(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TElementStyle style;
	TElementStyleClass *style_class = &TPageMaker_PageDepot(base)->fElementStyleClass;
	slim_pix parent_editor_pix;
	slim_int result;

	parent_editor_pix = TPageMaker_FindParentEditorElement(&base->fBase, in_pix);
	if(!parent_editor_pix)
		return SLIM_E_GENERIC;

	TElementStyle_Initialize(&style, style_class);
	if(!THTMLPageMaker_PrepareElementStyle(base, in_pix, in_box, &style)){
		result = SLIM_E_NOMEM;
		goto cleanup;
	}

	if (TPageEditor_AppendElement(TPageMaker_PageEditor(base), parent_editor_pix,
		&base->fBase.fBeforeThis, in_pix, &style, &in_box->uElement.fBase.fEditorElement))
		result = SLIM_E_OK;
	else
		result = SLIM_E_NOMEM;

	SLIM_MAKER_SETDEBUGNAME(&base->fBase, in_box);
cleanup:
	TElementStyle_Tidy(&style, style_class);
	return result;
}

static slim_int
TViewerContentPageMaker_FormatCloseBody(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TElementStyle style;
	TElementStyleClass *style_class;
	TPageEditor *editor = TPageMaker_PageEditor(base);
	TElementStyleReader reader;
	TElementStyleInitializer style_init;
	TEditorItem_Element *editem;
	TColor bgcolor;
	THTMLBox_Element *last_box;
	slim_pix last_pix, root_pix;
	slim_int err;

	style_class = THTMLPageMaker_ElementStyleClass(base);

	/* replace bgcolor of BODY with of last part */
	last_pix = TPageMaker_LastChild(base, in_pix);
	SLIM_ASSERT(last_pix != slim_pix_nil);
	last_box = TPageMaker_LocateItem(base, last_pix);
	SLIM_ASSERT(last_box->fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
	SLIM_ASSERT(last_box->fBase.fEditorElement != slim_pix_nil);
	editem = TPageEditor_LocateItem(editor, last_box->fBase.fEditorElement);
	TElementStyleReader_Locate(&reader, &editem->fCurrentStyle, style_class);
	bgcolor = TElementStyleReader_BackgroundColor(&reader);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(editor, last_box->fBase.fEditorElement);
	TPageMaker_UnlocateItem(base, last_pix);
	
	if(bgcolor == TViewerContentPageMaker_ReadRootBGColor(base))
		return SLIM_E_OK;

	err = SLIM_E_NOMEM;

	root_pix = TPageEditor_ParentItem(editor, in_box->uElement.fBase.fEditorElement);
	SLIM_ASSERT(root_pix != slim_pix_nil);
	editem = TPageEditor_LockItem(editor, root_pix);
	TElementStyle_Initialize(&style, style_class);
	if (!TElementStyle_Copy(&style, &editem->fCurrentStyle, style_class)) {
		goto exit;
	}
	if (!ElementStyle_StartInit(&style_init, style_class, &style, &editem->fCurrentStyle, SLIM_STYLE_TYPE_BROWSER))
		goto exit;

	ElementStyle_Init_AddColor(&style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, bgcolor);

	ElementStyle_EndInit(&style_init);

	if(TPageEditor_ReplaceStyle(editor, in_pix, root_pix, &style, slim_true))
		err = SLIM_E_OK;
exit:
	TPageEditor_UnlockItem(editor, root_pix);
	TElementStyle_Tidy(&style, style_class);
	return err;
}

/* THTMLBoxHandler */

slim_int
TViewerContentPageMaker_PrepareOpenElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	TViewerWindow *win;

	win = (TViewerWindow *)TPageMaker_Pane(base)->fBrowserWindow;

	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
		TViewerContentPageMaker_OnOpenCloseDummy(self, in_pix, in_box, slim_true, SLIM_HTMLPMAKER_STATE_PREPARE);
		break;
	case SLIM_TKID_HTEL_img:
		if(TViewerWindow_IsEnabledAutomaticInclude(win))
			break;
		/* skip super method */
		return TViewerContentPageMaker_PrepareOpenIMG(self, in_pix, in_box);
	default:
		break;
	}

	return THTMLPageMaker_PrepareOpenElement(base, in_pix, in_box);
}

slim_int
TViewerContentPageMaker_PrepareCloseElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
		TViewerContentPageMaker_OnOpenCloseDummy(self, in_pix, in_box, slim_false, SLIM_HTMLPMAKER_STATE_PREPARE);
		break;
	default:
		break;
	}

	return THTMLPageMaker_PrepareCloseElement(base, in_pix, in_box);
}

slim_int
TViewerContentPageMaker_CheckOpenElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
		TViewerContentPageMaker_OnOpenCloseDummy(self, in_pix, in_box, slim_true, SLIM_HTMLPMAKER_STATE_CHECK);
		TViewerContentPageMaker_StylePrepare_ViewerDummy(self, in_pix, in_box);
		break;
	default:
		break;
	}
	return THTMLPageMaker_CheckOpenElement(base, in_pix, in_box);
}

slim_int
TViewerContentPageMaker_CheckCloseElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
		TViewerContentPageMaker_OnOpenCloseDummy(self, in_pix, in_box, slim_false, SLIM_HTMLPMAKER_STATE_CHECK);
		break;
	}
	return THTMLPageMaker_CheckCloseElement(base, in_pix, in_box);
}

slim_int
TViewerContentPageMaker_FormatOpenElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	THTMLPageMakerProgressState *state = base->fCurrentState;

	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_root:
		/* ignore */
		return SLIM_E_OK;
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
		TViewerContentPageMaker_OnOpenCloseDummy(self, in_pix, in_box, slim_true, SLIM_HTMLPMAKER_STATE_FORMAT);
		/* skip super method */
		return TViewerContentPageMaker_FormatOpenDummy(base, in_pix, in_box);
	case SLIM_TKID_HTEL_meta:
		/* ignore */
		return SLIM_E_OK;
	case SLIM_TKID_HTEL_head:
		state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
		break;
	case SLIM_TKID_HTEL_a:
	case SLIM_TKID_HTEL_form:
		/* skip super method */
		return TViewerContentPageMaker_FormatOpenAorFORM(base, in_pix, in_box);
	default:
		break;
	}

	return THTMLPageMaker_FormatOpenElement(base, in_pix, in_box);
}

slim_int
TViewerContentPageMaker_FormatCloseElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;
	THTMLElementInfo *elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	THTMLPageMakerProgressState *state = base->fCurrentState;
	slim_int err;
	switch(elem_info->fBase.fID){
	case SLIM_TKID_HTEL_dummy_viewer_system:
	case SLIM_TKID_HTEL_dummy_viewer_user:
		TViewerContentPageMaker_OnOpenCloseDummy(self, in_pix, in_box, slim_false, SLIM_HTMLPMAKER_STATE_FORMAT);
		break;
	case SLIM_TKID_HTEL_head:
		state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_NOTEXT;
		break;
	case SLIM_TKID_HTEL_body:
		err = TViewerContentPageMaker_FormatCloseBody(base, in_pix, in_box);
		if(err != SLIM_E_OK)
			return err;
		break;
	}
	return THTMLPageMaker_FormatCloseElement(base, in_pix, in_box);
}

/*
 * TPageMaker method
 */

static slim_bool
TViewerContentPageMaker_Start(TPageMaker *base, TPageMakerClass *in_base_class, TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	TViewerContentPageMaker *self = (TViewerContentPageMaker *)base;

	THTMLPageMaker_Start(base, in_base_class, in_netdoc, in_pane);
	self->fPrepareMode = self->fCheckMode = self->fFormatMode = -1;
	return slim_true;
}

static slim_int
TViewerContentPageMaker_NotifyChangeContent(TPageMaker *base, TBrowserPane *in_pane, TContentRequest *in_req,
											TInvokerInfo *in_invoker_info, slim_bool *out_need_req)
{
	*out_need_req = slim_false;
	return SLIM_E_INVAL;
}

static slim_int
TViewerContentPageMaker_Progress(TPageMaker *in_self)
{
	slim_int sleep;
	SLIM_LOG_FUNCENTER(THTMLPageMaker, Progress, in_self, (""));
	sleep = THTMLPageMaker_Progress(in_self);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	return sleep;
}

slim_bool
TViewerContentPageMaker_CallDefaultStyleProc(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	slim_pix olpix;
	TColor color;
	TPageOutline *outline;
	TOutlineItem *item;
	TEditorItem_Element *element;
	TElementStyleReader reader;
	TPageEditor *editor;
	THTMLElementInfo *elem_info;

	elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch (elem_info->fBase.fID) {
	case SLIM_TKID_HTEL_table:
		editor = TPageMaker_PageEditor(base);
		outline = TPageMaker_PageOutline(base);
		if ((TPageOutline_FindAncestorHTMLElementByTKID(outline, in_pix, SLIM_TKID_HTEL_dummy_viewer_user, &olpix) || 
			TPageOutline_FindAncestorHTMLElementByTKID(outline, in_pix, SLIM_TKID_HTEL_dummy_viewer_system, &olpix))) {
			item = TPageOutline_LocateItem(outline, olpix);
			element = TPageEditor_LocateItem(editor, item->uElement.fEditorElement);
			TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(editor));
			color = TElementStyleReader_Color(&reader);
			TElementStyleReader_Unlocate(&reader);
			TPageEditor_UnlocateItem(editor, item->uElement.fEditorElement);
			TPageOutline_UnlocateItem(outline, olpix);
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, color);
		}
		break;
	default:
		break;
	}

	return THTMLPageMaker_CallDefaultStyleProc(base, in_pix, in_box, in_style_init);
}

/* class method */
void
ViewerContentPageMaker_Initialize(TViewerContentPageMakerClass *in_class)
{
	HTMLPageMaker_Initialize(&in_class->fBase, slim_nil);
	in_class->fBase.fBase.fStartProc = TViewerContentPageMaker_Start;
	in_class->fBase.fBase.fProgressProc = TViewerContentPageMaker_Progress;
	in_class->fBase.fBase.fInitStyleProc = TViewerContentPageMaker_InitStyle;
	in_class->fBase.fBase.fNotifyChangeContentProc = TViewerContentPageMaker_NotifyChangeContent;
	in_class->fBase.fPrepareHandlers.fElement.fOpen = TViewerContentPageMaker_PrepareOpenElement;
	in_class->fBase.fPrepareHandlers.fElement.fClose = TViewerContentPageMaker_PrepareCloseElement;
	in_class->fBase.fCheckHandlers.fElement.fOpen = TViewerContentPageMaker_CheckOpenElement;
	in_class->fBase.fCheckHandlers.fElement.fClose = TViewerContentPageMaker_CheckCloseElement;
	in_class->fBase.fFormatHandlers.fElement.fOpen = TViewerContentPageMaker_FormatOpenElement;
	in_class->fBase.fFormatHandlers.fElement.fClose = TViewerContentPageMaker_FormatCloseElement;
	in_class->fBase.fCallDefaultStyleProc = TViewerContentPageMaker_CallDefaultStyleProc;
}


void
ViewerContentPageMaker_Finalize(TViewerContentPageMakerClass *in_class)
{
	HTMLPageMaker_Finalize(&in_class->fBase);
}

