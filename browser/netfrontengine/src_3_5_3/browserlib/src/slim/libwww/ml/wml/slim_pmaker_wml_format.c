/*
	slim_pmaker_wml_format.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

slim_pix
TWMLPageMaker_GetEditorPix( TWMLPageMaker *self, slim_pix pix )
{
	TWMLBoxItem *box;
	slim_pix editorpix;

	if(!pix)
		return slim_pix_nil;

	box = TPageOutline_LocateItem(TWMLPageMaker_Outline(self), pix );

	switch( box->uObject.fType->fID ){
	case SLIM_OUTLINE_TYPEID_ROOT:
		editorpix = box->uRoot.fEditorPix;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
		editorpix = box->uText.fEditorPix;
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		editorpix = box->uElement.fBase.fEditorElement;
		break;
	default:
		editorpix = slim_pix_nil;
		break;
	}
	TPageOutline_UnlocateItem(TWMLPageMaker_Outline(self), pix );

	return editorpix;
}

slim_pix
TWMLPageMaker_GetDepotPix( TWMLPageMaker *self, slim_pix pix )
{
	TWMLBoxItem *box;
	slim_pix depotpix;

	box = TPageOutline_LocateItem(TWMLPageMaker_Outline(self), pix );

	if( box->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT){
		depotpix = box->uElement.fDepotPix;
	}
	else{
		depotpix = slim_pix_nil;
	}

	TPageOutline_UnlocateItem(TWMLPageMaker_Outline(self), pix );

	return depotpix;
}


slim_pix
TWMLPageMaker_GetParentEditorPix( TWMLPageMaker *self, slim_pix pix )
{
	slim_pix parent_pix, root_pix;
	slim_pix pe_pix = slim_pix_nil;

	root_pix = TPageMaker_Root(self);
	parent_pix = TPageMaker_ParentItem(self, pix);
	while(parent_pix){
		pe_pix = TWMLPageMaker_GetEditorPix( self, parent_pix );
		if(pe_pix)
			return pe_pix;
		parent_pix = TPageMaker_ParentItem(self, parent_pix);
	}
	return pe_pix;
}

static slim_int
TWMLPageMaker_CheckAnchor(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TURLString *out_url)
{
	TPageOutline *outline;
	TURLString url;
	slim_char *href_s;
	slim_offlen href;
	slim_int action_type;
	slim_pix action_pix;
	slim_int ret;

	*out_url = slim_nil;
	/* check if the anchor is shown as link or not */
	action_type = TWMLPageMaker_FindTransitAction(self, in_pix, &action_pix);
	if (action_type != SLIM_WMLTRANSIT_ACTION_GO) {
		ret = SLIM_E_OK;
	} else {
		if (!TWMLPageMaker_FindAttribute2(self, action_pix, SLIM_TKID_WMLAT_href, &href.off, &href.len)) {
			ret = SLIM_E_GENERIC;
		} else {
			outline = TPageMaker_PageOutline(self);
			href_s = TPageOutline_LockContentString(outline, href.off);
			ret = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(self->fBase.fNetDoc),
					href_s, href.len,
					TPageOutline_ContentStringCharSet(outline),
					TPageOutline_OriginalCharSet(outline),
					&self->fBase.fPane->fClass->fBrowser->fURLSchemeInfoClass,
					&url, slim_nil);
			TPageOutline_UnlockContentString(outline);
			if (ret == SLIM_E_OK) {
				if (TPageMaker_IsValidURI(&self->fBase, in_pix, (TOutlineItem *)in_item, url)) {
					ret = TURLString_MakeURLWithoutFragment(url,
						&self->fBase.fPane->fClass->fBrowser->fURLSchemeInfoClass, out_url);
				} else {
					ret = SLIM_E_GENERIC;
				}
				TURLString_Delete(url);
			}
		}
	}
	return ret;
}

/****************
 * open element *
 ****************/
slim_bool
TWMLPageMaker_OpenANY(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	return TPageEditor_AppendElement(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self,in_pix),
		&self->fBase.fBeforeThis, in_pix, in_style, &in_item->uElement.fBase.fEditorElement);
}

static slim_int
openRoot( TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item)
{
	TElementStyle style;
	TWMLPageMaker_PrepareElementStyle(self, in_pix, in_item, &style);

	TPageLayout_StartBody(self->fBase.fPageLayout);
	in_item->uRoot.fEditorPix = TPageEditor_PrepareRoot(
		self->fBase.fPageEditor, &style );

	TElementStyle_Tidy(
		&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);
		
	return ( in_item->uRoot.fEditorPix ?
		 SLIM_TREE_FOREACH_CONTINUE : SLIM_TREE_FOREACH_BREAK);
}

slim_bool
TWMLPageMaker_OpenBR(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	return TPageEditor_AppendLineBreakElement(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self,in_pix),
		&self->fBase.fBeforeThis, in_style, &in_item->uElement.fBase.fEditorElement);
}


typedef struct TWMLPageEventListener_ImageError_ TWMLPageEventListener_ImageError;
struct TWMLPageEventListener_ImageError_ {
	TPageEventListener_CallBack fBase;
	TURLString fSrcURL;
};

static void
TWMLPageEventListener_ImageError_Handle(TPageDepot *in_depot, slim_pix in_evl_pix, TPageEventListener_CallBack *in_evl, TPageEvent *in_ev)
{
	slim_pix evt_pix, outline_pix;
	TWMLBoxItem_Element *item;
	TWMLPageEventListener_ImageError *err_evl = (TWMLPageEventListener_ImageError*)in_evl;

	if(!err_evl->fSrcURL)
		return;

	evt_pix = TPageDepot_ParentItem(in_depot, in_evl_pix);
	outline_pix = TPageDepot_FocusTargetOutlinePix(in_depot, evt_pix);

	item = TPageOutline_LockItem(TPageDepot_PageOutline(in_depot), outline_pix);
	SLIM_ASSERT(item->fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);

	TPageDepot_SwapImage(in_depot, outline_pix, TURLString_Lock(err_evl->fSrcURL), TURLString_Length(err_evl->fSrcURL), slim_false, &item->fDepotPix);
	TPageDepot_LoadImage(in_depot, item->fDepotPix, slim_true);

	TURLString_Unlock(err_evl->fSrcURL);
	TPageOutline_UnlockItem(TPageDepot_PageOutline(in_depot), outline_pix);

	TURLString_Delete(err_evl->fSrcURL);
	err_evl->fSrcURL = slim_nil;
}

static void
TWMLPageEventListener_ImageError_Tidy(TPageEventListener_CallBack *in_evl)
{
	TWMLPageEventListener_ImageError *err_evl = (TWMLPageEventListener_ImageError*)in_evl;
	if(err_evl->fSrcURL)
		TURLString_Delete(err_evl->fSrcURL);
}

static slim_bool
TWMLPageMaker_SetImageErrorListener(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Element *in_box)
{
	TPageOutline *outline;
	slim_bool is_src;
	slim_int err;
	slim_char *url_s;
	TURLString url;
	slim_pix incl_pix, evt_pix, evl_pix;
	TPageInclusion_Image *img_incl;
	TWMLPageEventListener_ImageError *evl;
	slim_offlen src;

	SLIM_ASSERT(in_box->fDepotPix != slim_pix_nil);

	if(!TWMLPageMaker_FindAttribute(self, in_box, SLIM_TKID_WMLAT_src, &src.off, &src.len ) ||
	   src.off < 0 ){
		/* nothing to do */
		return slim_true;
	}

	outline = TPageMaker_PageOutline(self);
	url_s = TPageOutline_LockContentString(outline, src.off);
	/* must do as same as TPageDepot_RequestImageX does */
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TPageMaker_NetDoc(self)), url_s, src.len,
		TPageOutline_ContentStringCharSet(outline), TPageOutline_OriginalCharSet(outline),
		&TPageMaker_Browser(self)->fURLSchemeInfoClass, &url, slim_nil);
	TPageOutline_UnlockContentString(outline);
	if(err != SLIM_E_OK){
		return slim_false;
	}

	incl_pix = TPageDepot_ParentItem(TPageMaker_PageDepot(self), in_box->fDepotPix);
	img_incl = TPageDepot_LocateItem(TPageMaker_PageDepot(self), incl_pix);
	is_src = TURLString_EqualUS(url, img_incl->fBase.fRequestURL);
	TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), incl_pix);

	if(is_src){
		/* there's no localsrc or localsrc is equal to src */
		TURLString_Delete(url);
		return slim_true;
	}

	evt_pix = TPageEditor_ElementEventTarget(
		TPageMaker_PageEditor(self), in_box->fBase.fEditorElement, in_pix);
	if(!evt_pix){
		TURLString_Delete(url);
		return slim_false;
	}
	evl_pix = TPageDepot_NewCallBackListener(
		TPageMaker_PageDepot(self), SLIM_PAGEEVENT_TYPEID_ERROR, SLIM_FLAG_NONE,
		TWMLPageEventListener_ImageError_Handle,
		TWMLPageEventListener_ImageError_Tidy,
		sizeof(TWMLPageEventListener_ImageError));
	if(!evl_pix){
		TURLString_Delete(url);
		return slim_false;
	}
	evl = TPageDepot_LocateItem(TPageMaker_PageDepot(self), evl_pix);
	evl->fSrcURL = url;
	TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), evl_pix);

	TPageDepot_AppendEventListener(
		TPageMaker_PageDepot(self), evt_pix, evl_pix);

	return slim_true;
}

static slim_bool
openImage(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	slim_offlen alt;
	TString alt_s;
	slim_char *str;
	slim_bool ok;

	if(!in_item->uElement.fDepotPix)
		return slim_true;

	if (!TPageEditor_AppendImageElement(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self, in_pix),
		&self->fBase.fBeforeThis, in_style, in_item->uElement.fDepotPix, &in_item->uElement.fBase.fEditorElement))
		return slim_false;

	if (TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_alt, &alt.off, &alt.len)) {
		if (alt.off > 0) {
			str = TPageOutline_LockContentString(self->fBase.fPageOutline, alt.off);
			alt_s = String_NewSS(str, alt.len);
			TPageOutline_UnlockContentString(self->fBase.fPageOutline);
		} else {
			alt_s = String_NewSS(slim_nil, 0);
		}
		if (alt_s == slim_nil)
			return slim_false;
		ok = TPageDepot_SetImageAltText(&self->fBase.fPane->fPageDepot, in_item->uElement.fDepotPix, alt_s);
		TString_Delete(alt_s);
		if (!ok) {
			return slim_false;
		}
	}

	if(TWMLPageMaker_SetImageErrorListener(self, in_pix, &in_item->uElement)){
		return slim_true;
	}

	/* for handling localsrc error */
	
	return slim_true;
}

static slim_bool
setFocusListener(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, slim_pix in_evt_pix, slim_int in_pseudo)
{
	slim_int err;
	slim_pix style_pix, listener_pix;
	TPageEventTarget *target;
	TEditorItem_Element *element;

	err = TWMLPageMaker_LookUpCSSStyle(self, in_item, &style_pix);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	listener_pix = TPageDepot_NewObserveStateListener(
		TPageMaker_PageDepot(self), SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, style_pix);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_AppendEventListener(TPageMaker_PageDepot(self), in_evt_pix, listener_pix);

	target = TPageDepot_LocateItem(TPageMaker_PageDepot(self), in_evt_pix);
	element = TPageEditor_LocateItem(TPageMaker_PageEditor(self), in_item->uElement.fBase.fEditorElement);
	if (CSSParser_IsPseudo(in_pseudo, SLIM_TKID_CSSPD_visited)) {
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_VISITED;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_VISITED;
	} else if (CSSParser_IsPseudo(in_pseudo, SLIM_TKID_CSSPD_link)) {
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
	}
	TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), in_item->uElement.fBase.fEditorElement);
	TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), in_evt_pix);

	return slim_true;
}

static slim_bool
openAnchor(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	TURLString url;
	TPageEventTarget *evt;
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_offlen key;
	slim_int err, pseudo;
	slim_pix evt_pix, listener_pix;
	slim_bool ret;

	err = TWMLPageMaker_CheckAnchor(self, in_pix, in_item, &url);
	if (err == SLIM_E_NOMEM)
		return slim_false;

	pseudo = SLIM_CSS_PSEUDO_NONE;
	if (err == SLIM_E_OK) {
		style_class = &self->fBase.fPane->fPageDepot.fElementStyleClass;

		if (url && TBrowserVisit_Find(&self->fBase.fPane->fBrowserWindow->fClass->fBrowserVisit, url))
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
		else
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
		if (url)
			TURLString_Delete(url);
		
		TElementStyle_Initialize(&empty_style, style_class);
		TElementStyle_Initialize(in_style, style_class);
		if (!ElementStyle_StartInit(&style_init, style_class, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
			return slim_false;
		ElementStyle_Init_SetPseudo(&style_init, pseudo);
		ret = TWMLPageMaker_StyleAnchorX(self, in_pix, in_item, &style_init, slim_true);
		ElementStyle_EndInit(&style_init);
		TElementStyle_Tidy(&empty_style, style_class);
		if (!ret)
			return slim_false;
	}

	if (!TWMLPageMaker_OpenANY(self, in_pix, in_item, in_style))
		return slim_false;

	if (err != SLIM_E_OK)
		return slim_true;

	evt_pix = TPageEditor_ElementEventTarget(
		self->fBase.fPageEditor, in_item->uElement.fBase.fEditorElement, in_pix);

	if (!setFocusListener(self, in_pix, in_item, evt_pix, pseudo))
		return slim_false;

	/* for key operation */
	evt = TPageDepot_LocateItem(&self->fBase.fPane->fPageDepot, evt_pix);
	evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
	if(TPageDepot_CheckFlag(&self->fBase.fPane->fPageDepot, SLIM_DEPOT_DISABLE_USERACTION))
		evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;

	if( TWMLPageMaker_FindAttribute(
		self, &in_item->uElement, SLIM_TKID_WMLAT_accesskey, &key.off, &key.len)){
		slim_char *contstr;
		contstr = TPageOutline_LocateContentString(self->fBase.fPageOutline, key.off);
		evt->fAccessKey = contstr[0];
		TPageOutline_UnlocateContentString(self->fBase.fPageOutline);
	}
	TPageDepot_UnlocateItem(&self->fBase.fPane->fPageDepot, evt_pix);

	listener_pix = TPageDepot_NewCallBackListener(
		&self->fBase.fPane->fPageDepot,
		SLIM_PAGEEVENT_TYPEID_ACTIVATE,
		SLIM_FLAG_NONE,
		TWMLPageEventListener_Transit_HandleProc,
		TWMLPageEventListener_Transit_TidyProc,
		sizeof( TWMLPageEventListener_Transit )
		);

	{
		TWMLPageEventListener_Transit *listener;

		listener = TPageDepot_LockItem(
			&self->fBase.fPane->fPageDepot, listener_pix );
		TWMLTransitInfo_Build(
			&listener->fInfo, self, in_pix, SLIM_WMLTRANSIT_TRIGGER_ANCHOR );
		TPageDepot_UnlockItem(&self->fBase.fPane->fPageDepot, listener_pix);
	}

	TPageDepot_AppendEventListener(
		&self->fBase.fPane->fPageDepot, evt_pix, listener_pix );

	return slim_true;
}

static slim_bool
openWML(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	TEditorItem_Block *block;
	slim_pix block_pix;

	if(!TWMLPageMaker_OpenANY(self, pix, in_item, in_style))
		return slim_false;

	block_pix = TPageEditor_ElementBoxPix(self->fBase.fPageEditor,
		in_item->uElement.fBase.fEditorElement);
	block = TPageEditor_LocateItem(self->fBase.fPageEditor, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_DOCBASE;
	TPageEditor_UnlocateItem(self->fBase.fPageEditor, block_pix);
	return slim_true;
}

static slim_bool
openCard(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	TEditorItem_Block *block;
	slim_pix block_pix;
	slim_offlen title;
	TString title_s;
	slim_char *contstr;

	if(!TWMLPageMaker_OpenANY(self, pix, in_item, in_style))
		return slim_false;

	block_pix = TPageEditor_ElementBoxPix(self->fBase.fPageEditor,
		in_item->uElement.fBase.fEditorElement);
	block = TPageEditor_LocateItem(self->fBase.fPageEditor, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_DOCBASE;
	TPageEditor_UnlocateItem(self->fBase.fPageEditor, block_pix);

	if(!TWMLPageMaker_FindAttribute(
		self, &in_item->uElement, SLIM_TKID_WMLAT_title,
		&title.off, &title.len)	)
		return slim_true;

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	title_s = String_NewSS(contstr + title.off, title.len);
	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	TBrowserPane_SetTitle(
		self->fBase.fPane, title_s,
		TPageOutline_ContentStringCharSet(self->fBase.fPageOutline));

	TString_Delete(title_s);

	return slim_true;
}


static slim_int
openElementBox( TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style)
{
	slim_bool result;

	switch( TOutlineItem_GetWMLElementInfo((TOutlineItem *)in_item)->fBase.fID ){
	case SLIM_TKID_WMLEL_wml:
		result = openWML( self, in_pix, in_item, in_style );
		break;

	case SLIM_TKID_WMLEL_head:
		return SLIM_TREE_FOREACH_SKIP;

	case SLIM_TKID_WMLEL_card:
		if(in_pix != self->fSelectedCard )
			return SLIM_TREE_FOREACH_SKIP;
		result = openCard( self, in_pix, in_item, in_style );
		break;

	case SLIM_TKID_WMLEL_input:
		result = TWMLPageMaker_OpenInput( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_radiosel:
		if(!TWMLPageMaker_OpenSelect(self, in_pix, in_item, in_style))
			return SLIM_TREE_FOREACH_BREAK;
		return SLIM_TREE_FOREACH_SKIP;

	case SLIM_TKID_WMLEL_a:
	case SLIM_TKID_WMLEL_anchor:
		result = openAnchor( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_br:
		result = TWMLPageMaker_OpenBR( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_table:
		result = TWMLPageMaker_OpenTable( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_caption:
		result = TWMLPageMaker_OpenTCAPTION(self, in_pix, in_item, in_style);
		break;
	case SLIM_TKID_WMLEL_tbody:
		result = TWMLPageMaker_OpenTBody( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_tr:
		result = TWMLPageMaker_OpenTRow( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_td:
		result = TWMLPageMaker_OpenTCell( self, in_pix, in_item, in_style );
		break;
	case SLIM_TKID_WMLEL_img:
		result = openImage( self, in_pix, in_item, in_style );
		break;
	default:
		result = TWMLPageMaker_OpenANY( self, in_pix, in_item, in_style );
		break;
	}

	if( !result )
		return SLIM_TREE_FOREACH_BREAK;

	return SLIM_TREE_FOREACH_CONTINUE;
}


slim_bool
TWMLPageMaker_OpenTextBox(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *item)
{
	slim_bool ok;

	if (item->uText.fBase.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
		ok = TPageEditor_AppendNBSPText(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self,in_pix),
			&self->fBase.fBeforeThis, item->uText.fBase.fOffset, item->uText.fBase.fLength, &item->uText.fEditorPix);
	} else if (item->uText.fBase.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_SHY) {
		ok = TPageEditor_AppendSHYText(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self,in_pix),
			&self->fBase.fBeforeThis, item->uText.fBase.fOffset, item->uText.fBase.fLength, &item->uText.fEditorPix);
	} else {
		ok = TPageEditor_AppendText(self->fBase.fPageEditor, TWMLPageMaker_GetParentEditorPix(self,in_pix),
			&self->fBase.fBeforeThis, item->uText.fBase.fOffset, item->uText.fBase.fLength, &item->uText.fEditorPix);
	}
	return ok;
}

static slim_bool
TWMLPageMaker_CloseElementBox(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item)
{
	switch(TOutlineItem_GetWMLElementInfo((TOutlineItem *)in_item)->fBase.fID){
	case SLIM_TKID_WMLEL_wml:
	case SLIM_TKID_WMLEL_template:
	case SLIM_TKID_WMLEL_head:
	case SLIM_TKID_WMLEL_card:
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_radiosel:
	case SLIM_TKID_WMLEL_br:
	case SLIM_TKID_WMLEL_img:
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if (in_item->uElement.fBase.fEditorElement
		&& !TPageEditor_AppendCloseElement(
			TPageMaker_PageEditor(self), &self->fBase.fBeforeThis, in_item->uElement.fBase.fEditorElement)){
		return SLIM_TREE_FOREACH_BREAK;
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_int
Tree_Foreach_FormatCard(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;
	TWMLPageMaker *self = (TWMLPageMaker *)in_arg;

	switch( TPageOutline_ItemTypeID( self->fBase.fPageOutline, in_pix ) ){
	case SLIM_OUTLINE_TYPEID_ROOT:
		if(in_dir == SLIM_DOWN){
			return openRoot( self, in_pix, item );
		}
		return SLIM_TREE_FOREACH_CONTINUE;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		if(in_dir == SLIM_DOWN){
			TElementStyle style;
			slim_int result;
			
			TWMLPageMaker_PrepareElementStyle(self, in_pix, item, &style);
			result = openElementBox(self, in_pix, item, &style);
			TElementStyle_Tidy(
				&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);
			
			return result;
		}else{
			return TWMLPageMaker_CloseElementBox(self, in_pix, item);
		}
	case SLIM_OUTLINE_TYPEID_TEXT:
		if(in_dir == SLIM_DOWN){
			return TWMLPageMaker_OpenTextBox( self, in_pix, item ) 
				? SLIM_TREE_FOREACH_CONTINUE : SLIM_TREE_FOREACH_BREAK;
		}
		return SLIM_TREE_FOREACH_CONTINUE;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}
}

slim_int
TWMLPageMaker_FormatCard(TWMLPageMaker *self)
{
	slim_pix error_pix = slim_pix_nil;

	TPageOutline_Foreach2(
		TWMLPageMaker_Outline(self), slim_pix_nil,
		Tree_Foreach_FormatCard, (slim_opaque)self, &error_pix);

	if(error_pix){
		SLIM_DP(("failed to format"));
		self->fFlag |= SLIM_WMLMAKER_ERROR_GENERIC;
		return SLIM_POLL_ERROR;
	}
	self->fFlag |= SLIM_WMLMAKER_READY_EDITOR;
	TWMLPageMaker_SetNextMode(self, SLIM_WMLMAKER_MODE_START_TIMER);
	return SLIM_POLL_DONE;

}

#endif /*SLIM_CONFIG_USE_WML*/
