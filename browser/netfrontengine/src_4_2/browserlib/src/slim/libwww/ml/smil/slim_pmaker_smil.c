/*
	slim_pmaker_smil.c

	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL

#include <slim/www/npglue.h>
#include <slim/private/token/htcl.h>


/*
 * utility
 */
slim_bool
slim_smil_format_pix_string(TString inout_str, slim_pix in_pix)
{
	slim_bool ok;
	TStringFormatCookie cookie;

	TString_StartFormat(inout_str, &cookie);
	ok = TString_FormatInt(inout_str, &cookie, (slim_int)in_pix);
	TString_EndFormat(inout_str, &cookie);

	return ok;
}

TSMILElementInfo *
TSMILPageMaker_GetElementInfo(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TSMILElementInfo *info;
	TSMILBox *box;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	if (SLIM_OUTLINE_TYPEID_ELEMENT == box->uElement.fBase.fType->fID)
		info = TOutlineItem_GetSMILElementInfo((TOutlineItem *)box);
	else
		info = slim_nil;
	TSMILPageMaker_UnlocateItem(self, in_box_pix);

	return info;
}

slim_bool
TSMILPageMaker_IsValidURI(TSMILPageMaker *self, slim_pix in_box_pix, TURLString in_url)
{
	slim_bool ok;
	TSMILBox *box;

	box = TSMILPageMaker_LockItem(self, in_box_pix);
	ok = TPageMaker_IsValidURI(&self->fBase, in_box_pix, (TOutlineItem *)box, in_url);
	TSMILPageMaker_UnlockItem(self, in_box_pix);

	return ok;
}

slim_int
TSMILPageMaker_GetActuateType(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TSMILBox *box;
	slim_bool found;
	slim_int off, len;
	slim_char *s;
	TSMILKeywordInfo *info;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(SLIM_TKID_SMILEL_a == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(box));
	found = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_actuate, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);
	if (found) {
		s = TSMILPageMaker_LocateContentString(self, 0);
		info = SMILKeywordInfo_CaseFindSS(s + off, len);
		TSMILPageMaker_UnlocateContentString(self);
		if (info) {
			if (SLIM_TKID_SMILKW_onLoad == info->fBase.fID)
				return SLIM_SMIL_ACTUATE_TYPE_ONLOAD;
		}
	}
	return SLIM_SMIL_ACTUATE_TYPE_ONREQUEST;
}

slim_int
TSMILPageMaker_SetLocationSS(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err, charset;
	TURLString url;
	TContentRequest req;
	TPageOutline *outline;

	outline = TSMILPageMaker_Outline(self);
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
		in_s, in_len,
		TPageOutline_ContentStringCharSet(outline),
		TPageOutline_OriginalCharSet(outline),
		TSMILPageMaker_SchemeInfoClass(self), &url, &charset);
	if (err != SLIM_E_OK) {
		SLIM_SMIL_TRACE();
		return err;
	}

	err = TContentRequest_I18NInitializeUS(&req, &self->fBase.fPane->fClass->fBrowser->fContentClass, 
		SLIM_CONTENT_BY_REFRESH | SLIM_CONTENT_CACHE_NETFIRST, SLIM_CONTENT_METHOD_GET,
		TBrowserPane_URL(self->fBase.fPane), url, charset, self->fBase.fPane->fContent);
	TURLString_Delete(url);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	if (!TBrowserPane_SetLocation(self->fBase.fPane, self->fBase.fPane, &req)) {
		/* NOMEM or virus check failure */
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}


/*
 * page make command
 */
slim_bool
TSMILPMakeCmdQueue_Initialize(TSMILPMakeCmdQueue *self)
{
	slim_bool ok;
	slim_pix pix;

	ok = TDataArena_Initialize(&self->fArena);
	if (!ok)
		return slim_false;

	pix = TDataArena_NewItem(&self->fArena, 1);
	if (slim_pix_nil == pix)
		return slim_false;

	self->fRoot = pix;
	TDataArena_SetRoot(&self->fArena, self->fRoot);
	return slim_true;
}

void
TSMILPMakeCmdQueue_Finalize(TSMILPMakeCmdQueue *self)
{
	TDataArena_RemoveItem(&self->fArena, self->fRoot);
	TDataArena_Finalize(&self->fArena);
}

slim_int
TSMILPMakeCmdQueue_Push(TSMILPMakeCmdQueue *self, TSMILPMakeCmd *in_cmd)
{
	slim_pix pix;
	TSMILPMakeCmd *cmd;

	pix = TDataArena_NewItem(&self->fArena, sizeof(TSMILPMakeCmd));
	if (slim_pix_nil == pix)
		return SLIM_E_NOMEM;

	cmd = TDataArena_LocateItem(&self->fArena, pix);
	*cmd = *in_cmd;
	TDataArena_UnlocateItem(&self->fArena, pix);
	TDataArena_ChainChildLast(&self->fArena, self->fRoot, pix);
	return SLIM_E_OK;
}

slim_int
TSMILPMakeCmdQueue_Peek(TSMILPMakeCmdQueue *self, TSMILPMakeCmd *out_cmd)
{
	slim_pix pix;
	TSMILPMakeCmd *cmd;

	pix = TDataArena_FirstChild(&self->fArena, self->fRoot);
	if (slim_pix_nil == pix)
		return SLIM_E_NOTFOUND;

	cmd = TDataArena_LocateItem(&self->fArena, pix);
	*out_cmd = *cmd;
	TDataArena_UnlocateItem(&self->fArena, pix);
	return SLIM_E_OK;
}

slim_int
TSMILPMakeCmdQueue_Get(TSMILPMakeCmdQueue *self, TSMILPMakeCmd *out_cmd)
{
	slim_pix pix;
	TSMILPMakeCmd *cmd;

	pix = TDataArena_FirstChild(&self->fArena, self->fRoot);
	if (slim_pix_nil == pix)
		return SLIM_E_NOTFOUND;

	cmd = TDataArena_LocateItem(&self->fArena, pix);
	*out_cmd = *cmd;
	TDataArena_UnlocateItem(&self->fArena, pix);
	TDataArena_RemoveItem(&self->fArena, pix);
	return SLIM_E_OK;
}

slim_bool
TSMILPMakeCmdQueue_IsEmpty(TSMILPMakeCmdQueue *self)
{
	slim_pix pix;

	pix = TDataArena_FirstChild(&self->fArena, self->fRoot);
	if (slim_pix_nil == pix)
		return slim_true;
	return slim_false;
}

slim_int
TSMILPageMaker_PostPMakeCmd(TSMILPageMaker *self, TSMILPMakeCmd *in_cmd)
{
	return TSMILPMakeCmdQueue_Push(&self->fPMakeCmdQueue, in_cmd);
}



/*
 * PageMake
 */
/* TODO: integrate with LoseFocus() */
void
TSMILPageMaker_BlurFocus(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	slim_pix elem_pix;
	slim_pix event_target_pix;
	slim_bool focused = slim_false;
	TPageEventTarget *target;

	elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	if (slim_pix_nil == elem_pix)
		return;

	pane = TSMILPageMaker_Pane(self);
	depot = TSMILPageMaker_PageDepot(self);
	event_target_pix = pane->fFocusedEventTarget;
	if (event_target_pix) {
		target = TPageDepot_LocateItem(depot, event_target_pix);
		if (elem_pix == target->fEditorElement)
			focused = slim_true;
		TPageDepot_UnlocateItem(depot, event_target_pix);
		if (focused) {
			TBrowserWindow_BlurFocus(pane->fBrowserWindow, pane, event_target_pix);
			pane->fLastFocusedEventTarget = slim_pix_nil;
		}
	}
}

static slim_int TSMILPageMaker_ValidateAccessKey(TSMILPageMaker *self, slim_char *in_s, slim_int in_len);

slim_int
TSMILPageMaker_GetAccessKeyAttr(TSMILPageMaker *self, slim_pix in_box_pix, slim_int *out_letter)
{
	slim_bool ok;
	TSMILBox *box;
	slim_int off, len;
	slim_char *s;
	slim_int letter;

	off = len = 0;
	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(SLIM_TKID_SMILEL_a == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(box));
	ok = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_accesskey, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);
	if (!ok)
		return SLIM_E_NOTFOUND;
	if (len < 1)
		return SLIM_E_NOTFOUND;

	s = TSMILPageMaker_LocateContentString(self, 0);
	letter = TSMILPageMaker_ValidateAccessKey(self, s + off, len);
	TSMILPageMaker_UnlocateContentString(self);
	*out_letter = letter;

	return SLIM_E_OK;
}

TURLString
TSMILPageMaker_GetHrefAttr(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	slim_bool ok;
	TURLString href_url;
	TSMILBox *box;
	slim_int off, len;
	slim_char *s;
	TPageOutline *outline;

	href_url = slim_nil;
	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(SLIM_TKID_SMILEL_a == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(box));
	ok =TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_href, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);
	if (!ok)
		return slim_nil;

	s = TSMILPageMaker_LockContentString(self, off);
	outline = TSMILPageMaker_Outline(self);
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
		s, len,
		TPageOutline_ContentStringCharSet(outline),
		TPageOutline_OriginalCharSet(outline),
		TSMILPageMaker_SchemeInfoClass(self), &href_url, slim_nil);
	TSMILPageMaker_UnlockContentString(self);

	if (SLIM_E_OK != err)
		return slim_nil;

	if (!TSMILPageMaker_IsValidURI(self, in_box_pix, href_url)) {
		TURLString_Delete(href_url);
		return slim_nil;
	}

	return href_url;
}

slim_int
TSMILPageMaker_GetTargetAttr(TSMILPageMaker *self, slim_pix in_box_pix, TFixedString *out_str)
{
	slim_bool found;
	TFixedString link_target;
	TSMILBox *box;
	slim_int off, len;
	slim_char *s;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(SLIM_TKID_SMILEL_a == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(box));
	found = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_target, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);

	link_target = slim_nil;
	if (found) {
		s = TSMILPageMaker_LockContentString(self, off);
		link_target = FixedString_NewSS(s, len);
		TSMILPageMaker_UnlockContentString(self);
		if (!link_target) {
			SLIM_SMIL_TRACE();
			return SLIM_E_NOMEM;
		}
	} else {
		link_target = TNetDoc_BaseTarget(self->fBase.fNetDoc);
		if (link_target)
			link_target = FixedString_NewFS(link_target);
	}

	*out_str = link_target;
	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_GetTabIndexAttr(TSMILPageMaker *self, slim_pix in_box_pix, slim_int *out_index)
{
	TSMILBox *box;
	slim_bool ok;
	slim_int off, len;
	slim_char *s;
	slim_int tab_index;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(SLIM_TKID_SMILEL_a == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(box));
	ok = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_tabindex, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);
	if (!ok)
		return SLIM_E_NOTFOUND;
	if (len < 1)
		return SLIM_E_INVAL;

	s = TSMILPageMaker_LockContentString(self, off);
	tab_index = slim_ss_atoi(s, len, slim_nil, slim_nil);
	TSMILPageMaker_UnlockContentString(self);
	if (tab_index < 0)
		return SLIM_E_INVAL;

	*out_index = tab_index;
	return SLIM_E_OK;
}

slim_pix
TSMILPageMaker_CreateAreaEventTarget(TSMILPageMaker *self, slim_pix in_box_pix, slim_int in_pseudo)
{
	slim_pix event_target_pix;
	slim_int err;
	TPageDepot *depot;
	TPageEditor *editor;
	slim_pix elem_pix;
	TPageEventTarget *target;
	TEditorItem_Element *element;
	slim_int accesskey;
	slim_int tab_index;

	depot = TSMILPageMaker_PageDepot(self);
	editor = TSMILPageMaker_Editor(self);

	elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	SLIM_ASSERT(slim_pix_nil != elem_pix);
	event_target_pix = TPageEditor_ElementEventTarget(editor, elem_pix, in_box_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_pix_nil;

	target = TPageDepot_LocateItem(depot, event_target_pix);
	err = TSMILPageMaker_GetAccessKeyAttr(self, in_box_pix, &accesskey);
	if (SLIM_E_OK == err)
		target->fAccessKey = accesskey;

	err = TSMILPageMaker_GetTabIndexAttr(self, in_box_pix, &tab_index);
	if (SLIM_E_OK == err) {
		SLIM_ASSERT(0 <= tab_index);
		target->fTabIndex = tab_index;
		(depot->fTabIndexTargets)++;
	} else if (SLIM_E_NOMEM == err) {
		/* TODO: remove created event_target_pix */
		return slim_pix_nil;
	}

	element = TPageEditor_LocateItem(editor, elem_pix);
	if (CSSParser_IsPseudo(in_pseudo, SLIM_TKID_CSSPD_visited)){
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_VISITED;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_VISITED;
	}else if (CSSParser_IsPseudo(in_pseudo, SLIM_TKID_CSSPD_link)){
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
	}
	TPageEditor_UnlocateItem(editor, elem_pix);
	TPageDepot_UnlocateItem(depot, event_target_pix);

	return event_target_pix;
}

slim_int
TSMILPageMaker_AppendAreaSrcAnchorListener(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_target_pix, TURLString in_href)
{
	slim_int err;
	TPageDepot *depot;
	slim_pix listener_pix;
	TFixedString link_target;

	depot = TSMILPageMaker_PageDepot(self);
	listener_pix = TPageDepot_FindEventListenerByType(depot,
		in_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR);
	if (listener_pix == slim_pix_nil) {
		err = TSMILPageMaker_GetTargetAttr(self, in_box_pix, &link_target);
		if (SLIM_E_OK != err) {
			SLIM_SMIL_TRACE();
			return err;
		}
		listener_pix = TPageDepot_NewSrcAnchorListener(depot, in_href, link_target);
		if (link_target)
			TFixedString_Delete(link_target);
		if (listener_pix == slim_pix_nil)
			return SLIM_E_NOMEM;
		TPageDepot_AppendEventListener(depot, in_target_pix, listener_pix);
	}

	return SLIM_E_OK;
}

slim_bool
TSMILPageMaker_HasChildElementWithTKID(TSMILPageMaker *self, slim_pix in_box_pix, slim_int in_child_tkid)
{
	slim_pix child_pix;
	slim_int tkid;

	child_pix = TSMILPageMaker_FirstChild(self, in_box_pix);
	if (slim_pix_nil == child_pix)
		return slim_false;

	while (slim_pix_nil != child_pix) {
		tkid = TSMILPageMaker_GetElementInfo(self, child_pix)->fBase.fID;
		if (in_child_tkid == tkid)
			return slim_true;
		child_pix = TSMILPageMaker_NextItem(self, child_pix);
	}
	return slim_true;
}

slim_pix
TSMILPageMaker_NewPixNamedMap(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_bool ok;
	TPageDepot *depot;
	slim_pix elem_pix;
	TString name_str;
	slim_pix named_map_pix;
	slim_char *name;
	slim_int len;

	depot = TSMILPageMaker_PageDepot(self);
	
	name_str = String_NewSS(slim_nil, 0);
	if (name_str == slim_nil) {
		SLIM_SMIL_TRACE();
		return slim_pix_nil;
	}
	ok = slim_smil_format_pix_string(name_str, in_box_pix);
	if (!ok) {
		SLIM_SMIL_TRACE();
		TString_Delete(name_str);
		return slim_pix_nil;
	}

	elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	SLIM_ASSERT(slim_pix_nil != elem_pix);
	name = TString_Lock(name_str);
	len = TString_Length(name_str);
	named_map_pix = TPageDepot_FindNamedMapSS(depot, name, len);
	if (slim_pix_nil == named_map_pix) {
		named_map_pix = TPageDepot_NewNamedMap(depot, name, len, elem_pix);
	}
	TString_Unlock(name_str);
	TString_Delete(name_str);

	if (slim_pix_nil == named_map_pix) {
		SLIM_SMIL_TRACE();
		return slim_pix_nil;
	}
	return named_map_pix;
}

slim_pix
TSMILPageMaker_FindPixNamedMap(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_bool ok;
	TPageDepot *depot;
	TString name_str;
	slim_pix named_map_pix;
	slim_char *name;
	slim_int len;

	depot = TSMILPageMaker_PageDepot(self);

	name_str = String_NewSS(slim_nil, 0);
	if (name_str == slim_nil) {
		SLIM_SMIL_TRACE();
		return slim_pix_nil;
	}
	ok = slim_smil_format_pix_string(name_str, in_box_pix);
	if (!ok) {
		SLIM_SMIL_TRACE();
		TString_Delete(name_str);
		return slim_pix_nil;
	}
	name = TString_Lock(name_str);
	len = TString_Length(name_str);
	named_map_pix = TPageDepot_FindNamedMapSS(depot, name, len);
	TString_Unlock(name_str);
	TString_Delete(name_str);

	if (slim_pix_nil == named_map_pix) {
		SLIM_SMIL_TRACE();
		return slim_pix_nil;
	}
	return named_map_pix;
}

static slim_bool
TSMILPageMaker_AppendMapListener(TSMILPageMaker *self, slim_pix in_media_box_pix)
{
	TPageDepot *depot;
	TPageEditor *editor;
	slim_pix event_target_pix, listener_pix;
	slim_char *s;
	slim_bool ok = slim_true;
	slim_int usemap_len;
	TSMILBox *box;
	TString name_str;

	depot = TSMILPageMaker_PageDepot(self);
	editor = TSMILPageMaker_Editor(self);

	name_str = String_NewSS(slim_nil, 0);
	if (!name_str) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}
	ok = slim_smil_format_pix_string(name_str, in_media_box_pix);
	if (!ok) {
		SLIM_SMIL_TRACE();
		TString_Delete(name_str);
		return slim_false;
	}

	box = TSMILPageMaker_LockItem(self, in_media_box_pix);
	if (SLIM_TKID_SMILEL_img == TSMILBox_SMIL_TKID(box) || TSMILBox_IsImageAnimation(box))
		event_target_pix = TPageEditor_ElementEventTarget(editor, box->uImageElement.fEditorImageElement, in_media_box_pix);
	else
		event_target_pix = TPageEditor_ElementEventTarget(editor, box->uElement.fBase.fEditorElement, in_media_box_pix);
	TSMILPageMaker_UnlockItem(self, in_media_box_pix);
	if (event_target_pix) {
		s = TString_Lock(name_str);
		usemap_len = TString_Length(name_str);
		listener_pix = TPageDepot_NewOrOverrideUseMapListener(depot, event_target_pix, s, usemap_len);
		TString_Unlock(name_str);
		if (listener_pix == slim_pix_nil)
			ok = slim_false;
	} else {
		ok = slim_false;
	}

	if (name_str)
		TString_Delete(name_str);

	return ok;
}

static slim_int TSMILPageMaker_LookUpCSSStyle(TSMILPageMaker *self, slim_pix in_pix, slim_pix *out_style_pix);

slim_int
TSMILPageMaker_OpenArea(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	TElementStyle empty_style, style;
	slim_int pseudo, accept_event_type;
	slim_pix event_target_pix, listener_pix;
	TURLString href_url, href_url2;
	TPageDepot *depot;
	TPageEditor *editor;
	TSMILBox *area_box;
	slim_pix parent_box_pix;
	TSMILBox *parent_box;
	slim_pix parent_elem_pix;
	slim_bool ok;
	slim_pix css_style_pix;

	SLIM_INT_UNINITIALIZE(pseudo);

	depot = TSMILPageMaker_PageDepot(self);
	editor = TSMILPageMaker_Editor(self);
	style_class = TSMILPageMaker_ElementStyleClass(self);

	href_url = TSMILPageMaker_GetHrefAttr(self, in_box_pix);

	err = TSMILPageMaker_LookUpCSSStyle(self, in_box_pix, &css_style_pix);
	if (SLIM_E_NOMEM == err){
		SLIM_SMIL_TRACE();
		goto error_exit;
	}

	TElementStyle_Initialize(&empty_style, style_class);
	TElementStyle_Initialize(&style, style_class);
	if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) {
		TElementStyle_Tidy(&style, style_class);
		TElementStyle_Tidy(&empty_style, style_class);
		err = SLIM_E_NOMEM;
		SLIM_SMIL_TRACE();
		goto error_exit;
	}

	if (href_url){
		TURLString_MakeURLWithoutFragment(href_url, TSMILPageMaker_SchemeInfoClass(self), &href_url2);
		pseudo = SLIM_CSS_PSEUDO_NONE;
		if (href_url2 && TBrowserVisit_Find(&self->fBase.fPane->fBrowserWindow->fClass->fBrowserVisit, href_url2))
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
		else
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
		ElementStyle_Init_SetPseudo(&style_init, pseudo);
		if (href_url2)
			TURLString_Delete(href_url2);
	}

	TSMILPageMaker_SetCSSStyleX(self, &style_init, css_style_pix , -1);

	if (!ElementStyle_EndInit(&style_init)) {
		TElementStyle_Tidy(&style, style_class);
		TElementStyle_Tidy(&empty_style, style_class);
		err = SLIM_E_NOMEM;
		SLIM_SMIL_TRACE();
		goto error_exit;
	}

	/* TODO: fEditorImageElement should be integrated by fBase.fEditorElement */
	parent_box_pix = TSMILPageMaker_ParentItem(self, in_box_pix);
	parent_box = TSMILPageMaker_LocateItem(self, parent_box_pix);
	if (SLIM_TKID_SMILEL_img == TSMILBox_SMIL_TKID(parent_box) || TSMILBox_IsImageAnimation(parent_box))
		parent_elem_pix = parent_box->uImageElement.fEditorImageElement;
	else
		parent_elem_pix = parent_box->uElement.fBase.fEditorElement;
	TSMILPageMaker_UnlocateItem(self, parent_box_pix);

	area_box = TSMILPageMaker_LockItem(self, in_box_pix);
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendElement(editor, parent_elem_pix, &self->fBase.fBeforeThis, in_box_pix, &style, &area_box->uElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	TSMILPageMaker_UnlockItem(self, in_box_pix);

	TElementStyle_Tidy(&style, style_class);
	TElementStyle_Tidy(&empty_style, style_class);

	if (!ok) {
		err = SLIM_E_NOMEM;
		SLIM_SMIL_TRACE();
		goto error_exit;
	}

	if (!href_url) {
		return SLIM_E_OK;
	}

	event_target_pix = TSMILPageMaker_CreateAreaEventTarget(self, in_box_pix, pseudo);
	if (slim_pix_nil == event_target_pix) {
		err = SLIM_E_NOMEM;
		SLIM_SMIL_TRACE();
		goto error_exit;
	}

	err = TSMILPageMaker_AppendAreaSrcAnchorListener(self, in_box_pix, event_target_pix, href_url);
	if (SLIM_E_OK != err) {
		err = SLIM_E_NOMEM;
		SLIM_SMIL_TRACE();
		goto error_exit;
	}

	accept_event_type = SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR;
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot,
		event_target_pix, accept_event_type, css_style_pix);

	if (!TPageDepot_IsInvalidCSSStyle(&self->fBase.fPane->fPageDepot, css_style_pix)) {
		TCSSDict_ReduceLookupEntry(&self->fBase.fPane->fPageDepot.fCSSParser.fDict, css_style_pix);
	}

	if (listener_pix == slim_pix_nil) {
		err = SLIM_E_NOMEM;
		SLIM_SMIL_TRACE();
		return SLIM_E_NOMEM;
	}

	TURLString_Delete(href_url);

	return SLIM_E_OK;

error_exit:
	if (href_url)
		TURLString_Delete(href_url);
	return err;
}

static slim_int
TSMILPageMaker_AppendAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	slim_bool found;
	slim_bool ok;
	TPageDepot *depot; 
	TPageOutline *outline;
	TSMILBox *area_box;
	slim_pix parent_box_pix;
	TSMILBox *parent_box;
	slim_pix parent_elem_pix;
	slim_pix named_map_pix;
	slim_offlen shape;
	slim_offlen coords;
	slim_offlen href;
	slim_offlen accesskey;
	slim_bool has_href;
	slim_bool has_nohref;
	slim_char *s;
	slim_pix area_elem_pix;
	slim_pix area_pix;

	depot = TSMILPageMaker_PageDepot(self);
	outline = TSMILPageMaker_Outline(self);

	parent_box_pix = TSMILPageMaker_ParentItem(self, in_box_pix);
	parent_box = TSMILPageMaker_LocateItem(self, parent_box_pix);
	SLIM_ASSERT(TSMILBox_IsMedia(parent_box));
	parent_elem_pix = parent_box->uImageElement.fEditorImageElement; /* TODO: other media? */
	TSMILPageMaker_UnlocateItem(self, parent_box_pix);
	SLIM_ASSERT(slim_pix_nil != parent_elem_pix);

	ok = TSMILPageMaker_AppendMapListener(self, parent_box_pix);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	area_box = TSMILPageMaker_LockItem(self, in_box_pix);
	found = TSMILPageMaker_FindAttribute(self, area_box, SLIM_TKID_SMILAT_shape, &shape.off, &shape.len);
	if (!found)
		shape.off = shape.len = 0;
	found = TSMILPageMaker_FindAttribute(self, area_box, SLIM_TKID_SMILAT_coords, &coords.off, &coords.len);
	if (!found)
		coords.off = coords.len = 0;
	has_href = TSMILPageMaker_FindAttribute(self, area_box, SLIM_TKID_SMILAT_href, &href.off, &href.len);
	found = TSMILPageMaker_FindAttribute(self, area_box, SLIM_TKID_SMILAT_accesskey, &accesskey.off, &accesskey.len);
	if (!found)
		accesskey.off = accesskey.len = 0;
	has_nohref = TSMILPageMaker_FindAttribute(self, area_box, SLIM_TKID_SMILAT_nohref, slim_nil, slim_nil);

	TSMILPageMaker_UnlockItem(self, in_box_pix);
	err = TSMILPageMaker_OpenArea(self, in_box_pix);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	named_map_pix = TSMILPageMaker_FindPixNamedMap(self, parent_box_pix);
	if (slim_pix_nil == named_map_pix) {
		SLIM_SMIL_TRACE();
		return SLIM_E_INVAL;
	}

	s = TPageOutline_LockContentString(outline, 0);
	area_elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	area_pix = TPageDepot_NewMapArea(depot, named_map_pix, area_elem_pix, s + shape.off, shape.len, s + coords.off, coords.len, has_href, has_nohref);
	TPageOutline_UnlockContentString(outline);

	if (slim_pix_nil == area_pix) {
		SLIM_SMIL_TRACE();
		return SLIM_E_NOMEM;
	}

	if (!TPageDepot_AddAreaInstanceByNamedMap(depot, named_map_pix)) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static void
TSMILPageMaker_RemoveSrcAnchorEvtListener(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TPageDepot *depot;
	TPageEditor *editor;
	TPageEventListener* listener;
	slim_pix elem_pix;
	slim_pix listener_pix;
	slim_pix event_target_pix;

	depot = TSMILPageMaker_PageDepot(self);
	editor = TSMILPageMaker_Editor(self);

	elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	if (slim_pix_nil == elem_pix)
		return;
	event_target_pix = TPageEditor_ElementEventTarget(editor, elem_pix, in_box_pix);
	if (slim_pix_nil == event_target_pix)
		return;

	listener_pix = TPageDepot_FindEventListenerByType(depot, event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR);
	if (slim_pix_nil != listener_pix) {
		listener = TPageDepot_LocateItem(depot, listener_pix);
		TPageDepot_TidyEventListener(depot, listener_pix, listener);
		TPageDepot_UnlocateItem(depot, listener_pix);
		TPageDepot_RemoveItem(depot, listener_pix);
	}
}

static void
TSMILPageMaker_DeletePageMapArea(TSMILPageMaker *self, slim_pix in_named_map_pix, slim_pix in_elem_pix)
{
	TPageDepot *depot;
	slim_pix pix, next_pix;
	slim_bool found;

	depot = TSMILPageMaker_PageDepot(self);

	pix = TPageDepot_FirstChild(depot, in_named_map_pix);
	found = slim_false;
	while (slim_pix_nil != pix) {
		TPageMapArea *area;
		next_pix = TPageDepot_NextItem(depot, pix);
		area = TPageDepot_LocateItem(depot, pix);
		if (in_elem_pix == area->fEditorElement) {
			found = slim_true;
		}
		TPageDepot_UnlocateItem(depot, pix);
		if (found) {
			TPageDepot_RemoveItem(depot, pix);
			break;
		}
		pix = next_pix;
	}
}

static slim_int
TSMILPageMaker_RemoveAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TPageEditor *editor;
	slim_pix event_target_pix;
	slim_pix elem_pix;
	slim_pix parent_box_pix;
	slim_pix named_map_pix;

	editor = TSMILPageMaker_Editor(self);

	elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	event_target_pix = TPageEditor_ElementEventTarget(editor, elem_pix, in_box_pix);
	if (slim_pix_nil == event_target_pix)
		return SLIM_E_OK;

	TSMILPageMaker_BlurFocus(self, in_box_pix);
	TSMILPageMaker_RemoveSrcAnchorEvtListener(self, in_box_pix);

	parent_box_pix = TSMILPageMaker_ParentItem(self, in_box_pix);
	named_map_pix = TSMILPageMaker_FindPixNamedMap(self, parent_box_pix);
	SLIM_ASSERT(slim_pix_nil != named_map_pix);
	TSMILPageMaker_DeletePageMapArea(self, named_map_pix, elem_pix);

	TPageEditor_ElementDeleteCloseBoxPix(editor, elem_pix);
	TPageEditor_ElementDeleteBoxPix(editor, elem_pix);
	TPageEditor_ElementInvalidateEventTarget(editor, elem_pix);
	TPageEditor_NotifyUnchainNode(editor, elem_pix);
	TPageEditor_UnchainItem(editor, elem_pix);

	return SLIM_E_OK;
}

static slim_int
TSMILPageMaker_ActuateAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TSMILBox *box;
	slim_bool found;
	slim_int off, len;
	slim_char *s;
	slim_int err;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(SLIM_TKID_SMILEL_a == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(box));
	found = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_href, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);
	if (!found)
		return SLIM_E_OK;
	s = TSMILPageMaker_LockContentString(self, 0);
	err = TSMILPageMaker_SetLocationSS(self, s + off, len);
	TSMILPageMaker_UnlockContentString(self);

	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

static slim_int
TSMILPageMaker_RemoveAElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TPageEditor *editor;
	slim_pix elem_pix;

	editor = TSMILPageMaker_Editor(self);

	elem_pix = TSMILPageMaker_GetEditorElement(self, in_box_pix);
	if (slim_pix_nil == elem_pix)
		return SLIM_E_OK;

	TPageEditor_ElementDeleteCloseBoxPix(editor, elem_pix);
	TPageEditor_ElementDeleteBoxPix(editor, elem_pix);
	TPageEditor_ElementInvalidateEventTarget(editor, elem_pix);
	TPageEditor_ElementDeleteEventTarget(editor, elem_pix);
	TPageEditor_NotifyUnchainNode(editor, elem_pix);
	TPageEditor_UnchainItem(editor, elem_pix);
	TPageEditor_DeleteElement(editor, elem_pix);

	TSMILPageMaker_SetEditorElement(self, in_box_pix, slim_pix_nil);

	return SLIM_E_OK;
}

/* generic */
slim_int
TSMILPageMaker_AppendElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TSMILElementInfo *info;

	info = TSMILPageMaker_GetElementInfo(self, in_box_pix);
	err = SLIM_E_OK;
	switch (info->fBase.fID) {
	case SLIM_TKID_SMILEL_area:
		err = TSMILPageMaker_AppendAreaElement(self, in_box_pix);
		break;
	default:
		/* TODO: impl */
		err = SLIM_E_INVAL;
		SLIM_ASSERT(slim_false);
	}
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

/* TODO: replace TSMILPageMaker_RemoveElement by this function */
slim_int
TSMILPageMaker_RemoveElementNEW(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TSMILElementInfo *info;

	info = TSMILPageMaker_GetElementInfo(self, in_box_pix);
	err = SLIM_E_OK;
	switch (info->fBase.fID) {
	case SLIM_TKID_SMILEL_area:
		err = TSMILPageMaker_RemoveAreaElement(self, in_box_pix);
		/* TODO: unfocus if the area is focused */
		break;
	default:
		/* TODO: impl */
		err = SLIM_E_INVAL;
		SLIM_ASSERT(slim_false);
	}
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_ActuateElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TSMILElementInfo *info;

	info = TSMILPageMaker_GetElementInfo(self, in_box_pix);
	err = SLIM_E_OK;
	switch (info->fBase.fID) {
	case SLIM_TKID_SMILEL_area:
		err = TSMILPageMaker_ActuateAreaElement(self, in_box_pix);
		break;
	default:
		/* TODO: impl */
		err = SLIM_E_INVAL;
		SLIM_ASSERT(slim_false);
	}
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_PageMakeProgress(TSMILPageMaker *self)
{
	slim_int err;
	TSMILPMakeCmdQueue *queue;
	TSMILPMakeCmd cmd;

	queue = &self->fPMakeCmdQueue;

	/* TODO: max stay */
	err = SLIM_E_OK;
	while (!TSMILPMakeCmdQueue_IsEmpty(queue)) {
		err = TSMILPMakeCmdQueue_Get(queue, &cmd);
		SLIM_ASSERT(err == SLIM_E_OK);
		switch (cmd.fType) {
		case SLIM_SMIL_PMAKE_CMD_TYPE_APPEND:
			err = TSMILPageMaker_AppendElement(self, cmd.fTargetBoxPix);
			TSMILPageMaker_NeedFormatAll(self);
			break;
		case SLIM_SMIL_PMAKE_CMD_TYPE_REMOVE:
			err = TSMILPageMaker_RemoveElementNEW(self, cmd.fTargetBoxPix);
			TSMILPageMaker_NeedFormatAll(self);
		case SLIM_SMIL_PMAKE_CMD_TYPE_FREEZE:
			break;
		case SLIM_SMIL_PMAKE_CMD_TYPE_ACTUATE:
			err = TSMILPageMaker_ActuateElement(self, cmd.fTargetBoxPix);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}

	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return SLIM_POLL_ERROR;
	}
	if (TSMILPMakeCmdQueue_IsEmpty(queue))
		return SLIM_POLL_DONE;

	return SLIM_POLL_CONTINUE;
}

/*
 * <area>
 */
/* lagacy */
static slim_bool TSMILPageMaker_NotifyBaseTime(TSMILPageMaker *self, slim_pix in_pix, slim_int in_base_time);

slim_int
TSMILPageMaker_NotifyBaseTimeToAreas(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	slim_bool ok;
	slim_pix child_box_pix;
	slim_int base_time;
	TSMILElementInfo *info;

	child_box_pix = TSMILPageMaker_FirstChild(self, in_box_pix);
	if (slim_pix_nil == child_box_pix)
		return SLIM_E_OK;

	err = SLIM_E_OK;
	base_time = TSMILPageMaker_GetDocTickCount(self);
	while (slim_pix_nil != child_box_pix) {
		info = TSMILPageMaker_GetElementInfo(self, child_box_pix);
		if (SLIM_TKID_SMILEL_area == info->fBase.fID) {
			ok = TSMILPageMaker_NotifyBaseTime(self, child_box_pix, base_time);
			if (!ok) {
				err = SLIM_E_NOMEM; /* TODO: return correct error */
				break;
			}
		}
		child_box_pix = TSMILPageMaker_NextItem(self, child_box_pix);
	}
	return err;
}

/* legacy */
/* TODO: following post functions shuld be shared by all elements */
slim_int
TSMILPageMaker_PostAppendAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TSMILPMakeCmd cmd;

	cmd.fType = SLIM_SMIL_PMAKE_CMD_TYPE_APPEND;
	cmd.fTargetBoxPix = in_box_pix;
	err = TSMILPageMaker_PostPMakeCmd(self, &cmd);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_PostRemoveAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TSMILPMakeCmd cmd;

	cmd.fType = SLIM_SMIL_PMAKE_CMD_TYPE_REMOVE;
	cmd.fTargetBoxPix = in_box_pix;
	err = TSMILPageMaker_PostPMakeCmd(self, &cmd);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_PostFreezeAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	/* do noting */
	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_PostActuateAreaElement(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int err;
	TSMILPMakeCmd cmd;

	cmd.fType = SLIM_SMIL_PMAKE_CMD_TYPE_ACTUATE;
	cmd.fTargetBoxPix = in_box_pix;
	err = TSMILPageMaker_PostPMakeCmd(self, &cmd);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

#define TSMILPageMaker_PollingInterval(self) 200 /* for testing */
#define TSMILPageMaker_MaxTextSize(self) (TSMILPageMaker_Class((self))->fMaxTextSize)
#define TSMILPageMaker_CheckNaturalDurMaxStay(self) 1000
#define TSMILPageMaker_ExpireTimerMaxStay(self) (TSMILPageMaker_Class((self))->fExpireTimerMaxStay)
#define TSMILPageMaker_AnimateDefaultDur(self) (TSMILPageMaker_Class((self))->fAnimateDefaultDur)
#define TSMILPageMaker_EnableTextAnchorStyle(self) (TSMILPageMaker_Class((self))->fEnableTextAnchorStyle)

#define TSMILBox_IsSeqOrBody(item) (TSMILBox_IsSMILElem(item) && ((TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_body) || (TSMILBox_SMIL_TKID(item)== SLIM_TKID_SMILEL_seq)))
#define TSMILBox_IsTimeContainer(box) (TSMILBox_IsSeqOrBody((box)) || (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_par))
#define TSMILBox_IsA(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_a ? slim_true : slim_false)
#define TSMILBox_RestRepeatCount(box) ((box)->uElement.fRestRepeatCount)
#define TSMILBox_DecrementRestRepeatCount(box) ((TSMILBox_RestRepeatCount(box) -= SLIM_FIXED_POINT(1, 1)))
#define TSMILBox_ResolvedBeginTickCount(box) ((box)->uElement.fResolvedBeginTickCount)
#define TSMILBox_StaticEnd(box)  ((box)->uElement.fStaticEnd)
#define TSMILBox_BaseTickCount(box) ((box)->uElement.fBaseTickCount)
#define TSMILBox_ResolvedEndTickCount(box) ((box)->uElement.fResolvedEndTickCount)
#define TSMILBox_ResolvedBeginTickCount(box) ((box)->uElement.fResolvedBeginTickCount)
#define TSMILBox_ResolvedDur(box) ((box)->uElement.fResolvedDur)
#define	TSMILBox_SetMediaToken(box) (box)->uMediaElement.fBase.fNameID.fNameItem.u.TK = (box)->uRefElement.fMediaToken;
#define	TSMILBox_SetRefToken(box) (box)->uMediaElement.fBase.fNameID.fNameItem.u.TK = (box)->uRefElement.fRefToken;
#define TSMILBox_IsRefAudio(box) ((TSMILBox_IsRef(box) && (box)->uRefElement.fMediaToken)?((box)->uRefElement.fMediaToken->fID == SLIM_TKID_SMILEL_audio) : slim_true)
#define TSMILBox_IsRefVideo(box) ((TSMILBox_IsRef(box) && (box)->uRefElement.fMediaToken)?((box)->uRefElement.fMediaToken->fID == SLIM_TKID_SMILEL_video) : slim_true)
#define TSMILBox_IsRefAnimation(box) ((TSMILBox_IsRef(box) && (box)->uRefElement.fMediaToken)?((box)->uRefElement.fMediaToken->fID == SLIM_TKID_SMILEL_animation) : slim_true)
#define TSMILBox_IsRefEmbedAnimation(box) (TSMILBox_IsRefAnimation((box)) && (box)->uAnimationElement.fIsEmbed)
#define TSMILBox_IsRefEmbed(box) (TSMILBox_IsRefAudio((box)) || TSMILBox_IsRefVideo((box)) || TSMILBox_IsRefEmbedAnimation((box)))

static void TSMILPageMaker_UnscheduleDepotTimer(TSMILPageMaker *self);
static slim_bool TPageDepot_TidyAndStartExceptForCSS(TPageDepot *self);
static slim_int TSMILPageMaker_NotifyBaseTimeToBody(TSMILPageMaker *self);
static slim_bool TTimingValueDB_Register(TTimingValueDB *self, slim_pix in_pix, TTimingParseCtx *in_value, slim_char *in_base, slim_int in_atid);
static slim_bool TTimingValueDB_Initialize(TTimingValueDB *self, TSMILPageMaker *in_maker);
static void TTimingValueDB_Finalize(TTimingValueDB *self);
static slim_bool TSMILPageMaker_AppendImageElement(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box, slim_pix *inout_element_pix);
static slim_bool TSMILPageMaker_PrepareMediaBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style, slim_pix *inout_element_pix);
static slim_int TSMILPageMaker_ValidateAccessKey(TSMILPageMaker *self, slim_char *in_s, slim_int in_len);
static slim_bool TSMILPageMaker_PeekRepeatCountX(TSMILPageMaker *self, TSMILBox *in_box, slim_fixed_point *out_res);
static slim_bool TSMILPageMaker_PeekRepeatDurX(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_res);
static slim_pix TSMILPageMaker_SearchRootLayoutPix(TSMILPageMaker *self);
static slim_int TSMILBox_ElementDefaultDur(TSMILBox *in_box);
static slim_int TSMILPageMaker_PeekMin(TSMILPageMaker *self, TSMILBox *in_box);
static slim_bool TSMILPageMaker_BoxWaitNaturalEnd(TSMILPageMaker *self, TSMILBox *in_box);
static slim_bool TSMILPageMaker_PlayPluginCommon(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style, slim_bool in_hidden);
static void TSMILPageMaker_DeleteActivePluginFromList(TSMILPageMaker *self, slim_pix in_pix);
static slim_bool TSMILPageMaker_AttrStyleIMG(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap);
static slim_int TSMILPageMaker_CTRLAction(TSMILPageMaker *self);
static void TSMILPageMaker_CTRLClearAction(TSMILPageMaker *self);
static slim_bool TSMILPageMaker_CTRLSet(TSMILPageMaker *self, TSMILControl *in_ctrl);
static void TSMILPageMaker_CTRLGet(TSMILPageMaker *self, TSMILControl *out_ctrl);
static slim_bool TSMILPageMaker_CTRLImmediately(TSMILPageMaker *self);
static slim_bool TSMILPageMaker_RescheduleShortestTimer(TSMILPageMaker *self);


static slim_pix TSMILPageMaker_GetParentEditorPix(TSMILPageMaker *self, slim_pix in_pix);
static slim_bool TSMILPageMaker_EvalTimingValue(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_pix);
static slim_bool TPageDepot_HasValidChild(TPageDepot *self, slim_pix in_incl_pix);
static slim_bool TSMILPageMaker_HasActiveChild(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static void TSMILPageMaker_HandleNotifyEndToPar(TSMILPageMaker *self, slim_pix in_pix);
static slim_bool TSMILPageMaker_BeginElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static void TSMILPageMaker_PeekMinMax(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_min, slim_int *out_max);
static slim_bool TSMILPageMaker_RewindAnimation(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static slim_pix TSMILPageMaker_AppendCorruptImageWithAlt(TSMILPageMaker *self, slim_pix in_parent_elem_pix, slim_pix in_outline_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_RewindPlugin(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_FreezePlugin(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_StartMedia(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_StopChildren(TSMILPageMaker *self, slim_pix in_start_pix, slim_bool in_remove, slim_bool in_fire_event);
static slim_bool TSMILPageMaker_NotifyBaseTimeToAnimates(TSMILPageMaker *self, slim_pix in_media_pix, TSMILBox *in_box);
static void TSMILPageMaker_UnscheduleTimerOne(TSMILPageMaker *self, slim_pix in_timer_pix);
static void TSMILPageMaker_FireEventAtOutlineElement(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILBox* in_box, slim_int in_type_id);
static void TSMILPageMaker_NotifyBeginToParent(TSMILPageMaker *self, slim_pix in_current_pix);
static slim_bool TSMILPageMaker_StartA(TSMILPageMaker *self, slim_pix in_start_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_UnscheduleTimersEventOffsetBegin(TSMILPageMaker *self, slim_pix in_target_box_pix);
static slim_bool TSMILPageMaker_UnscheduleTimersExceptBegin(TSMILPageMaker *self, slim_pix in_target_box_pix);
static slim_bool TSMILPageMaker_UnscheduleTimers(TSMILPageMaker *self, slim_pix in_target_box_pix);
static slim_bool TSMILPageMaker_UnscheduleDurTimer(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_NotifyBaseTime(TSMILPageMaker *self, slim_pix in_pix, slim_int in_base_time);
static slim_pix TSMILPageMaker_GetBodyPix(TSMILPageMaker *self);
static void TSMILPageMaker_HandleContentDone(TSMILPageMaker *self);
static slim_bool deletePluginFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
static slim_pix TPageEditor_ElementPeekEventTarget(TPageEditor *self, slim_pix in_element_pix);
static slim_int TPageEditor_GetElementID(TPageEditor *editor, slim_pix in_pix);
static slim_pix embedElementToParagraphItemPix(TPageEditor *in_editor, slim_pix in_editor_element_pix);
static slim_int TSMILPageMaker_FindMIMEIDFromURLSS(TSMILPageMaker *self, slim_char *in_s, slim_int in_len);
static slim_pix TSMILPageMaker_PluginInstancePix(TSMILPageMaker *self, slim_pix in_box_pix);

#define TSMILPageMaker_NewPageImage(self, in_contstr, in_pix, in_box) TSMILPageMaker_NewPageImageX((self), (in_contstr), (in_pix), (in_box), slim_true) 
#define TSMILPageMaker_NewPageImageNoShare(self, in_contstr, in_pix, in_box) TSMILPageMaker_NewPageImageX((self), (in_contstr), (in_pix), (in_box), slim_false) 
#define TSMILPageMaker_FireBeginEvent(self, in_pix, in_box)	TSMILPageMaker_FireEventAtOutlineElement((self), (in_pix), (in_box), SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN);
#define TSMILPageMaker_FireEndEvent(self, in_pix, in_box) TSMILPageMaker_FireEventAtOutlineElement((self), (in_pix), (in_box), SLIM_PAGEEVENT_TYPEID_SMIL_END);


#define TTimingParseCtx_CharSet(self) TPageOutline_ContentStringCharSet(TSMILPageMaker_Outline((self)->fMaker))


/* for style issue */
#define styleDisplay(init, type) ElementStyle_Init_AddEnum((init), SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, (type))
#define styleDisplayBlock( init )  styleDisplay((init), SLIM_STYLE_ENUM_BLOCK)
#define styleDisplayNone( init ) styleDisplay((init), SLIM_STYLE_ENUM_NONE)
#define styleDisplayInline( init )  styleDisplay((init), SLIM_STYLE_ENUM_INLINE)
#define styleVisibility(init, val) ElementStyle_Init_AddEnum((init), SLIM_STYLE_NAME_VISIBILITY, SLIM_FLAG_NONE, (val))
#define styleOverFlowX(init, val) ElementStyle_Init_AddEnum((init), SLIM_STYLE_NAME_OVERFLOW_X, SLIM_FLAG_NONE, (val))
#define styleOverFlowY(init, val) ElementStyle_Init_AddEnum((init), SLIM_STYLE_NAME_OVERFLOW_Y, SLIM_FLAG_NONE, (val))
#define styleWidthPX(init, width) ElementStyle_Init_AddInteger((init), SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, (width))
#define styleHeightPX(init, height) ElementStyle_Init_AddInteger((init), SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, (height))
#define styleTopPX(init, top) ElementStyle_Init_AddInteger((init), SLIM_STYLE_NAME_TOP, SLIM_STYLE_UNIT_PX, (top))
#define styleLeftPX(init, left) ElementStyle_Init_AddInteger((init), SLIM_STYLE_NAME_LEFT, SLIM_STYLE_UNIT_PX, (left))



#if 0
#define SLIM_PAGEEVENT_SMIL_NEEDFOCUS (SLIM_PAGEEVENT_ACCEPT_ACTIVATE | SLIM_PAGEEVENT_ACCEPT_BLUR | SLIM_PAGEEVENT_ACCEPT_FOCUS)
#endif
#define TNSPlugin_UncertainClass(self) (TNSPlugin_FirstChild((self), TNSPlugin_Root(self)))



enum {
	SLIM_BROWSER_ERROR_BASE = SLIM_BROWSER_ERRORS,
	SLIM_BROWSER_ERROR_SMIL
};


static void
TSMILPageMaker_PostError(TSMILPageMaker *self, slim_int in_code)
{
	TBrowser_PostError(self->fBase.fPane->fClass->fBrowser, SLIM_BROWSER_ERROR_TYPE_PANE, self->fBase.fPane, in_code, slim_nil, 0);
}


void
TSMILPageMaker_NotifyContentSizeOver(TSMILPageMaker *self)
{
	TContent content;

	content = TSMILPageMaker_NetDoc(self)->fContent;
	TBrowser_PostContentError(self->fBase.fPane->fClass->fBrowser,
							  TSMILPageMaker_Pane(self),
							  SLIM_CONTENT_E_SIZEOVER,
							  -1, TContent_URL(content), TContent_By(content),
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
							  slim_true, slim_false,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
							  slim_true, slim_false);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
}


void
TSMILPageMaker_SetError(TSMILPageMaker *self, slim_int in_flag)
{
	TContent content;

	if((in_flag & SLIM_SMILMAKER_ERROR_NOMEM) &&
	   !(self->fFlag & SLIM_SMILMAKER_ERROR_NOMEM)){
		/* ignore. because memory crisis happens and command is already posted. */
#if 0
		TSMILPageMaker_PostError(self, SLIM_BROWSER_ERROR_NOMEMORY);
#endif
	}
	if((in_flag & SLIM_SMILMAKER_ERROR_GENERIC) &&
	   !(self->fFlag & SLIM_SMILMAKER_ERROR_GENERIC)){
		TSMILPageMaker_PostError(self, SLIM_BROWSER_ERROR_SMIL);
	}

	if((in_flag & SLIM_SMILMAKER_ERROR_CONTENT_SIZEOVER) &&
	   !(self->fFlag & SLIM_SMILMAKER_ERROR_GENERIC)){
		content = TSMILPageMaker_NetDoc(self)->fContent;
		TBrowser_PostContentError(self->fBase.fPane->fClass->fBrowser,
								  TSMILPageMaker_Pane(self),
								  SLIM_CONTENT_E_SIZEOVER,
								  -1, TContent_URL(content), TContent_By(content),
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
								  slim_true, slim_false,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
								  slim_true, slim_false);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
	}

	self->fState = SLIM_SMILPMAKER_STATE_ERROR;
	self->fFlag |= in_flag;
}



slim_int
TSMILPageMaker_BlendColor(slim_int in_fg, slim_int in_bg, slim_int in_percent)
{
	slim_int res;
	SLIM_ASSERT(in_percent >= 0 && in_percent <= 100);

	res = (in_fg * (100 - in_percent) + in_bg * in_percent) / 100;

	return res;
}

static slim_bool
TSMILPageMaker_AppendTextFragment(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_box_pix, TSMILBox *in_box, slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix)
{
	slim_bool ok;

	ok = TPageEditor_AppendText(TSMILPageMaker_Editor(self), in_element_pix, &self->fBase.fBeforeThis, in_off, in_len, inout_textnode_pix);

	return ok;
}

static slim_int
TSMILPageMaker_TruncateTextSS(TSMILPageMaker *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_max_len)
{
	slim_int err;
	slim_int res_len;
	TI18NString str;
	TI18NStringIterator iter;

	if (in_len <= in_max_len) {
		return in_len;
	}

	TI18NString_Init(&str, in_s, in_len, in_charset);
	TI18NString_Head(&str, &iter);
	err = TI18NStringIterator_StrictForwardByBytes(&iter, in_max_len, &res_len);
	if (err != SLIM_E_OK) {
		SLIM_SMIL_TRACE();
		return 0;
	}

	return res_len;
}

static slim_bool TSMILPageMaker_CloseA(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box);
static slim_bool TSMILPageMaker_OpenA(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_offlen *in_href, slim_offlen *in_accesskey, slim_bool in_lookup_css, slim_pix in_element_pix, slim_pix *out_elem_pix);

static slim_bool
TSMILPageMaker_AppendTextElement(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_box_pix, TSMILBox *in_box, slim_pix *inout_element_pix)
{
	slim_bool ok;
	slim_pix root_pix;
	slim_pix fragment_pix;
	slim_pix dummy_pix;
	TPageOutline *outline = TSMILPageMaker_Outline(self);
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_bool is_anchor;
	slim_bool anchor_style;
	slim_int appended_len;
	slim_int max_len;
	TSMILText *elem;
	TSMILText *str;
	slim_pix str_pix;
	slim_offlen fragment;
	slim_char *s;
	slim_int len;
	slim_int charset;
	slim_int valid_len;

	SLIM_ASSERT(in_element_pix == in_box->uTextElement.fBase.fEditorElement);
	root_pix = in_box->uTextElement.fTextFragmentRoot;
	SLIM_ASSERT(root_pix);

	is_anchor = TSMILPageMaker_IsAnchor(self, in_box_pix);
	fragment_pix = TPageOutline_FirstChild(outline, root_pix);

	ok = slim_true;
	appended_len = 0;
	max_len = TSMILPageMaker_MaxTextSize(self);
	anchor_style = TSMILPageMaker_EnableTextAnchorStyle(self);
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	while (fragment_pix) {
		elem = TPageOutline_LockItem(outline, fragment_pix);
		switch (elem->uObject.fType) {
		case SLIM_SMIL_TEXT_TYPE_STRING:
			fragment.off = elem->uString.fOfflen.off;
			if ((appended_len > max_len) || (in_box->uTextElement.fTextLength > max_len)) {
				charset = TPageOutline_ContentStringCharSet(outline);
				s = TPageOutline_LockContentString(outline, elem->uString.fOfflen.off);
				len = elem->uString.fOfflen.len;
				valid_len = max_len - appended_len;
				fragment.len = TSMILPageMaker_TruncateTextSS(self, s, len, charset, valid_len);
				TPageOutline_UnlockContentString(outline);
			} else {
				fragment.len = elem->uString.fOfflen.len;
			}
			dummy_pix = slim_pix_nil;
			ok = TSMILPageMaker_AppendTextFragment(self, in_element_pix, in_box_pix, in_box, fragment.off, fragment.len, &dummy_pix);
			if (ok) {
				appended_len += fragment.len;
			}
			break;
		case SLIM_SMIL_TEXT_TYPE_ANCHOR:
			str_pix = TPageOutline_FirstChild(outline, fragment_pix);
			if (str_pix) {
				slim_pix elem_pix;
				elem_pix = slim_pix_nil;

				if (is_anchor) {
					/* <a> is nested. ignore anchors in the text */
					str = TPageOutline_LockItem(outline, str_pix);
					SLIM_ASSERT(SLIM_SMIL_TEXT_TYPE_STRING == str->uObject.fType);
					fragment.off = str->uString.fOfflen.off;
					fragment.len = str->uString.fOfflen.len;
					dummy_pix = slim_pix_nil;
					ok = TSMILPageMaker_AppendTextFragment(self, in_element_pix, in_box_pix, in_box, fragment.off, fragment.len, &dummy_pix);
					TPageOutline_UnlockItem(outline, str_pix);
					if (ok) {
						appended_len += fragment.len;
					}
				} else {
					ok = TSMILPageMaker_OpenA(self, in_box_pix, in_box, &elem->uAnchor.fOfflen, slim_nil, anchor_style, in_element_pix, &elem_pix);
					if (ok) {
						str = TPageOutline_LockItem(outline, str_pix);
						SLIM_ASSERT(SLIM_SMIL_TEXT_TYPE_STRING == str->uObject.fType);
						fragment.off = str->uString.fOfflen.off;
						fragment.len = str->uString.fOfflen.len;
						dummy_pix = slim_pix_nil;
						ok = TSMILPageMaker_AppendTextFragment(self, elem_pix, in_box_pix, in_box, fragment.off, fragment.len, &dummy_pix);
						TPageOutline_UnlockItem(outline, str_pix);
						if (ok) {
							appended_len += fragment.len;
							ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, elem_pix);
						}
					}
				}
			} else {
				ok = slim_false;
			}
			break;
		case SLIM_SMIL_TEXT_TYPE_BREAK:
			dummy_pix = slim_pix_nil;
			ok = TPageEditor_AppendLineBreakElement(editor, in_element_pix, &self->fBase.fBeforeThis, slim_nil, &dummy_pix);
			break;
		default:
			SLIM_ASSERT(slim_false);
			ok = slim_false;
		}

		TPageOutline_UnlockItem(outline, fragment_pix);
		if (!ok)
			break;

		fragment_pix = TPageOutline_NextItem(outline, fragment_pix);
	}
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	return ok;
}

slim_bool
TSMILPageMaker_AppendMediaElementDefault(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
										 TSMILBox *in_box, slim_pix *inout_element_pix)
{
	SLIM_ASSERT(!TSMILBox_IsEmbedAnimation(in_box));

	switch(TSMILBox_SMIL_TKID(in_box)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
		return TSMILPageMaker_AppendImageElement(self, in_element_pix, in_outline_pix, in_box, inout_element_pix);
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		return TSMILPageMaker_AppendTextElement(self, in_element_pix, in_outline_pix, in_box, inout_element_pix);
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}
	


TSMILParser *
TSMILPageMaker_Parser(TSMILPageMaker *self)
{
	return &self->fBase.fNetDoc->fContentParserStore.uSMILParser;

}


/* ugh! almost the same as THTMLPageMaker_SetCSSStyleX */
void
TSMILPageMaker_SetCSSStyleX(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_css_pix, slim_int in_type)
{
	if (!in_css_pix)
		return;
	TPageDepot_SetCSSStyleX(TSMILPageMaker_PageDepot(self), in_style_init, in_css_pix, in_type);
}


static slim_int
TSMILPageMaker_CheckDocTree( TSMILPageMaker *self )
{
	if(TSMILPageMaker_Outline(self)->fFlag & SLIM_OUTLINE_DOCTREEFAILED)
		return SLIM_E_GENERIC;
	
	/* wait until the OutlineTree to be prepared */
	if (!(TSMILPageMaker_Outline(self)->fFlag & SLIM_OUTLINE_DOCTREEPREPARED))
		return SLIM_E_WOULDBLOCK;
	
	self->fFlag |= SLIM_SMILMAKER_READY_OUTLINETREE;
	
	return SLIM_E_OK;
}


static slim_bool
TSMILPageMaker_IsDoctreeReady(TSMILPageMaker *self)
{
	slim_int result;
	if (self->fFlag & SLIM_SMILMAKER_READY_OUTLINETREE)
		return slim_true;
	if (self->fBase.fNetDoc == slim_nil)
		return slim_false;
	
	result = TSMILPageMaker_CheckDocTree( self );
	if( result != SLIM_E_OK ){
		if( result == SLIM_E_WOULDBLOCK ){
			return SLIM_POLL_CONTINUE;
		}	else{
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return SLIM_POLL_ERROR;
		}
	}
	
	self->fFlag |= SLIM_SMILMAKER_READY_OUTLINETREE;
	return slim_true;
}


static slim_int
TSMILPageMaker_LookUpCSSStyle(TSMILPageMaker *self, slim_pix in_pix, slim_pix *out_style_pix)
{
	TPageOutline *outline;
	TOutlineItem *item;
	slim_pix attr_pix, dummy_pix, style_pix;
	TOutlineNameID nameid;
	TxxMLInfo *info;
	slim_int err;

	*out_style_pix = slim_pix_nil;
	item = TSMILPageMaker_LocateItem(self, in_pix);
	SLIM_ASSERT(TOutlineItem_IsElement(item));
	if (TOutline_SMIL_TKID(item) != SLIM_TKID_SMILEL_a
			&& TOutline_SMIL_TKID(item) != SLIM_TKID_SMILEL_area
			&& TOutline_SMIL_TKID(item) != SLIM_TKID_SMILEL_text) {
		attr_pix = item->uElement.fAttrPix;
		TSMILPageMaker_UnlocateItem(self, in_pix);
		err = TPageMaker_LookUpCSSStyle0((TPageMaker*)self, in_pix, attr_pix, &style_pix);
	} else {
		TSMILPageMaker_UnlocateItem(self, in_pix);
		/*ugh! dirty! */
		outline = TPageMaker_PageOutline(self);
		info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
		TOutlineNameID_TK_Init(&nameid, info, (TToken *)SLIM_TOKEN_HTEL_a);
		dummy_pix = TPageOutline_NewElement(outline, &nameid, slim_pix_nil, -1);
		if(!dummy_pix)
			return SLIM_E_NOMEM;
		err = TPageMaker_LookUpCSSStyle0(&self->fBase, dummy_pix, slim_pix_nil, &style_pix);
		TPageMaker_RemoveItem(self, dummy_pix);
	}
	if (err != SLIM_E_OK)
		return err;
	*out_style_pix = style_pix;
	return SLIM_E_OK;
}


slim_bool
styleInit_Init(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, TElementStyle *in_style, TElementStyle *in_empty_style, slim_byte in_style_type)
{
	TElementStyle_Initialize( in_empty_style, TSMILPageMaker_ElementStyleClass(self));
	TElementStyle_Initialize(in_style, TSMILPageMaker_ElementStyleClass(self));
	if (!ElementStyle_StartInit(in_style_init, TSMILPageMaker_ElementStyleClass(self), in_style, in_empty_style, in_style_type)){
		return slim_false;
	}
	return slim_true;
}

static void
TSMILBox_SetPluginFound(TSMILBox *self, slim_bool in_value)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(self));

	if (TSMILBox_IsEmbedAnimation(self)) {
		self->uAnimationElement.fFound = in_value;
		return;
	}

	SLIM_ASSERT(TSMILBox_IsAudio(self) || TSMILBox_IsVideo(self));
	self->uEmbedElement.fFound = in_value;
	return;
}

static slim_bool
TSMILBox_IsPluginFound(TSMILBox *self)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(self) || TSMILBox_IsRefEmbed(self));

	if (TSMILBox_IsEmbedAnimation(self))
		return self->uAnimationElement.fFound;

	SLIM_ASSERT(TSMILBox_IsAudio(self) || TSMILBox_IsVideo(self) || TSMILBox_IsRefAudio(self) || TSMILBox_IsRefVideo(self));
	return self->uEmbedElement.fFound;
}

static slim_pix
TSMILBox_InclusionPix(TSMILBox *self)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(self) || TSMILBox_IsRefEmbed(self));
	if (TSMILBox_IsEmbedAnimation(self))
		return self->uAnimationElement.fInclusion;
	SLIM_ASSERT(TSMILBox_IsAudio(self) || TSMILBox_IsVideo(self) || TSMILBox_IsRefAudio(self) || TSMILBox_IsRefVideo(self));
	return self->uEmbedElement.fInclusion;
}

static void
TSMILBox_SetInclusionPix(TSMILBox *self, slim_pix in_pix)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(self));
	if (TSMILBox_IsEmbedAnimation(self)) {
		self->uAnimationElement.fInclusion = in_pix;
		return;
	}
	SLIM_ASSERT(TSMILBox_IsAudio(self) || TSMILBox_IsVideo(self));
	self->uEmbedElement.fInclusion = in_pix;
}

static slim_pix
TSMILBox_PageEmbedPix(TSMILBox *self)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(self));
	if (TSMILBox_IsEmbedAnimation(self))
		return self->uAnimationElement.fPageEmbed;
	SLIM_ASSERT(TSMILBox_IsAudio(self) || TSMILBox_IsVideo(self));
	return self->uEmbedElement.fPageEmbed;
}

static void
TSMILBox_SetPageEmbedPix(TSMILBox *self, slim_pix in_pix)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(self));
	if (TSMILBox_IsEmbedAnimation(self)) {
		self->uAnimationElement.fPageEmbed = in_pix;
		return;
	}
	SLIM_ASSERT(TSMILBox_IsAudio(self) || TSMILBox_IsVideo(self));
	self->uEmbedElement.fPageEmbed = in_pix;
}

slim_bool
styleInit_End(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, TElementStyle *in_empty_style)
{
	slim_bool res;
	res = ElementStyle_EndInit(in_style_init); 
	TElementStyle_Tidy( in_empty_style, TSMILPageMaker_ElementStyleClass(self) );
	return res;
}


/* if not found, unchange *out_val */
slim_bool
TSMILPageMaker_AttrValueToInt(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_int in_tkid, slim_int *out_val)
{
	slim_int off, len;
	if(!TSMILPageMaker_FindAttribute(self, in_box, in_tkid, &off, &len ) )
		return slim_false;
	if (len <= 0)
		return slim_false;
	*out_val = slim_www_ss_atoi(in_contstr + off, len, slim_nil, slim_nil);
	return slim_true;
}


slim_int
slim_ss_to_unit(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len)
{
	slim_int info_len;
	TCSSDimensionInfo *info;

	info = CSSDimensionInfo_FindSS(in_s, in_len);
	if (info)
		info_len = info->fBase.fLength;
	else
		info_len = 0;

	if (out_s)
		*out_s = in_s + info_len;
	if (out_len)
		*out_len = in_len - info_len;

	if (info)
		return info->fValueType;
	return SLIM_STYLE_UNIT_NONE;
}


slim_int
slim_ss_atoi_with_unit(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len, slim_int *out_unit)
{
	slim_split_ss ss;
	slim_int sign;
	slim_int res_int;
	slim_char *unit_s;
	slim_int unit_len;

	SLIM_SPLIT_SS_SET(ss, in_s, in_len);
	slim_ss_zapwhite(&ss.s, &ss.len);

	sign = 1;
	if (ss.s[1] == SLIM_C('-')) {
		sign = -1;
		SLIM_SS_INC(ss.s, ss.len);
	} else if (ss.s[1] == SLIM_C('+')) {
		sign = +1;
		SLIM_SS_INC(ss.s, ss.len);
	}

	res_int = slim_www_ss_atoi(ss.s, ss.len, &unit_s, &unit_len);
	if (out_unit)
		*out_unit = slim_ss_to_unit(unit_s, unit_len, out_s, out_len);

	return (res_int * sign);
}


/* get attribute value and unit */
slim_bool
TSMILPageMaker_FindLengthAttr(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_int in_tkid, slim_int *out_val, slim_int *out_unit)
{
 	slim_int off, len;
 	slim_char *s;
 	slim_int slen;
	slim_split_ss ss;

 	if (!TSMILPageMaker_FindAttribute(self, in_box, in_tkid, &off, &len)) {
 		return slim_false;
	}

	if (len == 0) {
		return slim_false;
	}

	SLIM_SPLIT_SS_SET(ss, in_contstr + off, len);
	slim_ss_zapwhite(&ss.s, &ss.len);

	if (*ss.s != SLIM_C('-') && *ss.s != SLIM_C('+') && !slim_isdigit(*ss.s)) {
		return slim_false;
	}

	*out_val = slim_www_ss_atoi(ss.s, ss.len, &s, &slen);
	if (slen > 0) {
		if (slen == 1 && *s == SLIM_C('%')) {
			*out_unit = SLIM_STYLE_UNIT_PERCENT;
			return slim_true;
		}
		if (slen == 2) {
			if (slim_ss_streq_ss(ss.s + ss.len - 2, 2, SLIM_T("px"), 2)) {
				*out_unit = SLIM_STYLE_UNIT_PX;
				return slim_true;
			}
			if (slim_ss_streq_ss(ss.s + ss.len - 2, 2, SLIM_T("pt"), 2)) {
				*out_unit = SLIM_STYLE_UNIT_PT;
				return slim_true;
			}
		}
		/* ignore following string */
	}

	*out_unit = SLIM_STYLE_UNIT_PX;
 	return slim_true;
}


/* if not found, unchange *out_val */
slim_bool
TSMILPageMaker_AttrValueToColor(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_int in_tkid, TColor *out_val, slim_bool *out_inherit)
{
	slim_int off, len;

	*out_inherit = slim_false;
	if(!TSMILPageMaker_FindAttribute(self, in_box, in_tkid, &off, &len))
		return slim_false;

	if (len <= 0)
		return slim_false;

	if (slim_ss_streq_ss(in_contstr + off, len, SLIM_T("inherit"), 7)) {
		*out_inherit = slim_true;
	} else if (slim_ss_streq_ss(in_contstr + off, len, SLIM_T("transparent"), 11)) {
		*out_val = SLIM_COLOR_TRANSPARENT;
	} else {
		if (!slim_www_read_css_color(in_contstr + off, len, out_val)) {
			return slim_false;
		}
	}

	return slim_true;
}

static slim_int
TSMILPageMaker_GetBGImageTuple(TSMILPageMaker *self, slim_pix in_pix, TStyleTuple *out_tuple)
{
	slim_bool ok;
	slim_int err;
	TPageDepot *depot;
	TSMILBox *box;
	slim_char *s;
	TStyleTuple style;
	slim_int off, len;
	TURLString url;

	depot = TSMILPageMaker_PageDepot(self);
	box = TSMILPageMaker_LocateItem(self, in_pix);
	ok = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_backgroundImage, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_pix);
	if (!ok)
		return SLIM_E_NOTFOUND;

	style.uPointer.fName = SLIM_STYLE_NAME_BACKGROUND_IMAGE;
	style.uPointer.fType = SLIM_STYLE_TUPLE_URL;
	style.uPointer.fFlag = SLIM_FLAG_NONE;
	style.uPointer.fEnum = SLIM_STYLE_ENUM_ANON;
	style.uPointer.u.URL = slim_nil;

	s = TSMILPageMaker_LockContentString(self, off);
	url = slim_nil;
	err = SLIM_E_OK;
	if (slim_ss_streq_ss(s, len, SLIM_T("none"), 4)) {
		style.uPointer.fEnum = SLIM_STYLE_ENUM_NONE;
		style.uPointer.u.URL = slim_nil;
 	} else if (slim_ss_streq_ss(s, len, SLIM_T("inherit"), 7)) {
		style.uPointer.fEnum = SLIM_STYLE_ENUM_INHERIT;
		style.uPointer.u.URL = slim_nil;
	} else {
		err = TPageDepot_NewURLString(depot, TNetDoc_BaseURL(self->fBase.fNetDoc), s, len, &url);
		if (err == SLIM_E_OK) {
			style.uPointer.fEnum = SLIM_STYLE_ENUM_ANON;
			style.uPointer.u.URL = url;
		}
	}
	TSMILPageMaker_UnlockContentString(self);
	if (SLIM_E_OK != err)
		return err;
	*out_tuple = style;

	return SLIM_E_OK;
}

static slim_int
TSMILPageMaker_GetBGRepeatTuple(TSMILPageMaker *self, slim_pix in_pix, TStyleTuple *out_tuple)
{
	slim_bool ok;
	slim_int err;
	TSMILBox *box;
	slim_char *s;
	TStyleTuple style;
	slim_int off, len;

	box = TSMILPageMaker_LocateItem(self, in_pix);
	ok = TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_backgroundRepeat, &off, &len);
	TSMILPageMaker_UnlocateItem(self, in_pix);
	if (!ok)
		return SLIM_E_NOTFOUND;

	style.uEnum.fName = SLIM_STYLE_NAME_BACKGROUND_REPEAT;
	style.uEnum.fType = SLIM_STYLE_TUPLE_ENUM;
	style.uEnum.fFlag = SLIM_FLAG_NONE;
	style.uEnum.fEnum = SLIM_STYLE_ENUM_ANON;

	err = SLIM_E_OK;
	s = TSMILPageMaker_LockContentString(self, off);
	if (slim_ss_streq_ss(s, len, SLIM_T("repeat"), 6)) {
		style.uEnum.fEnum = SLIM_STYLE_ENUM_REPEAT;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("repeatX"), 7)) {
		style.uEnum.fEnum = SLIM_STYLE_ENUM_REPEAT_X;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("repeatY"), 7)) {
		style.uEnum.fEnum = SLIM_STYLE_ENUM_REPEAT_Y;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("noRepeat"), 8)) {
		style.uEnum.fEnum = SLIM_STYLE_ENUM_NO_REPEAT;
 	} else if (slim_ss_streq_ss(s, len, SLIM_T("inherit"), 7)) {
		style.uEnum.fEnum = SLIM_STYLE_ENUM_INHERIT;
	} else {
		err = SLIM_E_INVAL;
	}
	TSMILPageMaker_UnlockContentString(self);
	if (err != SLIM_E_OK)
		return err;
	*out_tuple = style;

	return SLIM_E_OK;
}

static slim_int
TSMILPageMaker_PeekFit(TSMILPageMaker *self, TSMILBox *in_box) {
	slim_int off, len;
	slim_char *contstr;
	slim_int res;

	res = SLIM_E_SMIL_FIT_HIDDEN; /* default */
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_fit, &off, &len)) {
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		if (slim_ss_streq_ss(contstr + off, len, SLIM_T("fill"), 4)) {
			res = SLIM_E_SMIL_FIT_FILL;
		} else if (slim_ss_streq_ss(contstr + off, len, SLIM_T("meet"), 4)) {
			res = SLIM_E_SMIL_FIT_MEET;
		} else if (slim_ss_streq_ss(contstr + off, len, SLIM_T("slice"), 5)) {
			res = SLIM_E_SMIL_FIT_SLICE;
		} else if (slim_ss_streq_ss(contstr + off, len, SLIM_T("meetBest"), 8)) {
			res = SLIM_E_SMIL_FIT_MEETBEST;
		}
		TSMILPageMaker_UnlocateContentString(self);
	}
	return res;
}


TWWWImage
TPageDepot_PageImageToWWWImage(TPageDepot *self, slim_pix in_page_pix)
{
	TPageImage *page_image;
	slim_pix  image_incl_pix;
	TWWWImage image;
	TPageInclusion_Image *image_incl;

	page_image = TPageDepot_LocateItem(self, in_page_pix);
	image = page_image->fImage;
	TPageDepot_UnlocateItem(self, in_page_pix);
	if(!image){
		image_incl_pix = TPageDepot_ParentItem(self, in_page_pix);
		SLIM_ASSERT(image_incl_pix != self->fCorruptImageIncl && image_incl_pix != self->fNotFoundImageIncl);
		image_incl = TPageDepot_LocateItem(self, image_incl_pix);
		image = image_incl->fImage;
		TPageDepot_UnlocateItem(self, image_incl_pix);
	}
	return image;
}


static slim_bool
TSMILPageMaker_HandleFitMediaBox(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init)
{
	slim_pix region_pix;
	slim_int fit_type;
	TSMILBox *region_box;

	region_pix = TSMILPageMaker_GetRegionPix(self, in_box);
	if(!region_pix) /* just ignore */
		return slim_true;

	region_box = TSMILPageMaker_LocateItem(self, region_pix);
	fit_type = TSMILPageMaker_PeekFit(self, region_box);
	TSMILPageMaker_UnlocateItem(self, region_pix);

	if (fit_type == SLIM_E_SMIL_FIT_HIDDEN || fit_type == SLIM_E_SMIL_FIT_SLICE) {
		styleOverFlowX(in_style_init, SLIM_STYLE_ENUM_HIDDEN);
		styleOverFlowY(in_style_init, SLIM_STYLE_ENUM_HIDDEN);
	}
	return slim_true;
}


static void
TPageDepot_GetInclusionLogicalSize(TPageDepot *self, slim_pix in_page_pix, slim_int *out_width, slim_int *out_height)
{
	slim_pix  image_incl_pix;
	TPageInclusion_Image *image_incl;

	image_incl_pix = TPageDepot_ParentItem(self, in_page_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	*out_width = image_incl->fLogicalWidth;
	*out_height = image_incl->fLogicalHeight;
	TPageDepot_UnlocateItem(self, image_incl_pix);
}


slim_int
TPageDepot_ImageInclusionFlag(TPageDepot *self, slim_pix in_page_image_pix)
{
	slim_pix  image_incl_pix;
	TPageInclusion_Image *image_incl;
	slim_int res;

	image_incl_pix = TPageDepot_ParentItem(self, in_page_image_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	res = image_incl->fFlag;
	TPageDepot_UnlocateItem(self, image_incl_pix);
	return res;
}

static void
TSMILPageMaker_GetViewportSize(TSMILPageMaker *self, slim_int *out_width, slim_int *out_height)
{
	TBrowserPane *pane;
	TPageLayout *layout;

	pane = TSMILPageMaker_Pane(self);
	layout = &(pane->fPageLayout);
	*out_width = TPageLayout_ViewPortWidth(layout);
	*out_height = TPageLayout_ViewPortHeight(layout);
}

static void
TSMILPageMaker_GetRootLayoutSize(TSMILPageMaker *self, slim_bool *out_has_width, slim_int *out_width, slim_bool *out_has_height, slim_int *out_height)
{
	slim_bool found;
	slim_int width, height;
	slim_int unit;

	found = TSMILPageMaker_PeekRootLayoutAttribute(self, SLIM_TKID_SMILAT_width, &width, &unit);
	if (found) {
		if (SLIM_STYLE_UNIT_PX == unit || SLIM_STYLE_UNIT_NONE == unit) {
			*out_has_width = slim_true;
			*out_width = width;
		} else {
			SLIM_SMIL_TRACE();
			*out_has_width = slim_false;
		}
	} else {
		*out_has_width = slim_false;
	}


	found = TSMILPageMaker_PeekRootLayoutAttribute(self, SLIM_TKID_SMILAT_height, &height, &unit);
	if (found) {
		if (SLIM_STYLE_UNIT_PX == unit || SLIM_STYLE_UNIT_NONE == unit) {
			*out_has_height = slim_true;
			*out_height = height;
		} else {
			SLIM_SMIL_TRACE();
			*out_has_height = slim_false;
		}
	} else {
		*out_has_height = slim_false;
	}
}

static void
TSMILPageMaker_GetRootGeometry(TSMILPageMaker *self, slim_int *out_width, slim_int *out_height)
{
	slim_int v_width, v_height;
	slim_int r_width, r_height;
	slim_bool r_has_width, r_has_height;

	TSMILPageMaker_GetViewportSize(self, &v_width, &v_height);

	TSMILPageMaker_GetRootLayoutSize(self, &r_has_width, &r_width, &r_has_height, &r_height);
	if (r_has_width) {
		*out_width = r_width;
	} else {
		*out_width = v_width;
	}

	if (r_has_height) {
		*out_height = r_height;
	} else {
		*out_height = v_height;
	}
}

static void
TSMILPageMaker_GetRegionActualSize(TSMILPageMaker *self, slim_pix in_box_pix, slim_bool *out_has_width, slim_int *out_width, slim_bool *out_has_height, slim_int *out_height)
{
	slim_char *contstr;
	TSMILBox *box;
	slim_bool has_width, has_height;
	slim_int width, height;
	slim_int w_unit, h_unit;
	slim_int root_width, root_height;

	contstr = TSMILPageMaker_LockContentString(self, 0);
	box = TSMILPageMaker_LockItem(self, in_box_pix);
	has_width = TSMILPageMaker_FindLengthAttr(self, box, contstr, SLIM_TKID_SMILAT_width, &width, &w_unit);
	has_height = TSMILPageMaker_FindLengthAttr(self, box, contstr, SLIM_TKID_SMILAT_height, &height, &h_unit);
	TSMILPageMaker_UnlockItem(self, in_box_pix);
	TSMILPageMaker_UnlockContentString(self);

	TSMILPageMaker_GetRootGeometry(self, &root_width, &root_height);

	if (has_width) {
		*out_has_width = slim_true;
		if (SLIM_STYLE_UNIT_PERCENT == w_unit) {
			*out_width = (width * root_width) / 100;
		} else {
			*out_width = width;
		}
	} else {
		SLIM_SMIL_TRACE();
		*out_width = -1;
		*out_has_width = slim_false;
	}

	if (has_height) {
		*out_has_height = slim_true;
		if (SLIM_STYLE_UNIT_PERCENT == w_unit) {
			*out_height = (height * root_height) / 100;
		} else {
			*out_height = height;
		}
	} else {
		SLIM_SMIL_TRACE();
		*out_height = -1;
		*out_has_height = slim_false;
	}
}

static slim_bool
TSMILPageMaker_HandleFitMedia(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init)
{
	slim_pix region_pix;
	slim_int fit_type;
	TSMILBox *region_box;
	slim_int width, height;
	slim_bool has_width, has_height;
	slim_int region_height, region_width;
	slim_int image_width, image_height;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img ||
				TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation ||
				((TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_text ||
				  TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_textstream) &&
				 in_box->uMediaElement.fTransitionCtxPix != slim_pix_nil));

	if (TSMILBox_IsTextMedia(in_box)) {
		return slim_true;
	}

	region_pix = TSMILPageMaker_GetRegionPix(self, in_box);
	if(!region_pix) /* just ignore */
		return slim_true;
	region_box = TSMILPageMaker_LocateItem(self, region_pix);
	fit_type = TSMILPageMaker_PeekFit(self, region_box);
	TSMILPageMaker_UnlocateItem(self, region_pix);

	TSMILPageMaker_GetRegionActualSize(self, region_pix, &has_width, &width, &has_height, &height);
	if (has_width) {
		region_width = width;
	} else {
		region_width = -1;
	}
	if (has_height) {
		region_height = height;
	} else {
		region_height = -1;
	}

	if (!TPageDepot_IsImageInclusionSizeAvail(TSMILPageMaker_PageDepot(self), in_box->uImageElement.fPageImage)) {
		/* just ignore, treat as hidden */
		return slim_true;
	}

	TPageDepot_GetInclusionLogicalSize(TSMILPageMaker_PageDepot(self), in_box->uImageElement.fPageImage, &image_width, &image_height);
	SLIM_ASSERT(image_width >= 0 && image_height >= 0);

	switch (fit_type) {
	case SLIM_E_SMIL_FIT_HIDDEN:
		break;
	case SLIM_E_SMIL_FIT_FILL:
		if (region_width >= 0) {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		} else {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, image_width);
		}
		if (region_height >= 0) {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		} else {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, image_height);
		}
		break;
	case SLIM_E_SMIL_FIT_MEET:
		if (region_width < 0 && region_height < 0) {
			/* do nothing */
			break;
		}
		if (region_width < 0 && region_height >= 0) {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
			break;
		}
		if (region_width >= 0 && region_height < 0) {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
			break;
		}
		SLIM_ASSERT(region_width >= 0 && region_height >= 0);
		if (region_width * image_height < region_height * image_width) {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		}
		break;
	case SLIM_E_SMIL_FIT_MEETBEST:
		if (region_width < 0 && region_height < 0) {
			/* do nothing */
			break;
		}

		if (region_width < 0 && region_height >= 0) {
			if (image_height > region_height) {
				ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
					SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
			}
			break;
		}
		if (region_width >= 0 && region_height < 0) {
			if (image_width > region_width) {
				ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
					SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
			}
			break;
		}

		SLIM_ASSERT(region_width >= 0 && region_height >= 0);
		if (region_width * image_height < region_height * image_width) {
			if (image_width > region_width)
				ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
					SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		} else {
			if (image_height > region_height)
				ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
					SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		}
		break;
	case SLIM_E_SMIL_FIT_SLICE:
		if (region_width < 0 && region_height < 0) {
			/* do nothing */
			break;
		}
		if ((region_width * image_height) < (region_height * image_width)) {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
				SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_HandleFitAttr(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap)
{
	if(in_mediap)
		return TSMILPageMaker_HandleFitMedia(self, in_box_pix, in_box, in_style_init);

	return TSMILPageMaker_HandleFitMediaBox(self, in_box_pix, in_box, in_style_init);
}


static void
styleMargin(TElementStyleInitializer *in_style_init, slim_int in_t, slim_int in_b, slim_int in_l, slim_int in_r)
{
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, in_t);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, in_r);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, in_b);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, in_l);
}


static slim_bool
TPageDepot_InclusionReady(TPageDepot *self, slim_pix in_pix)
{
	TPageInclusion *inclusion;
	slim_bool result;
	inclusion = TPageDepot_LockItem(self, in_pix);
	result = inclusion->fContent == slim_nil ? slim_false : TContent_CheckDone(inclusion->fContent);
	TPageDepot_UnlockItem(self, in_pix);
	return result;
}




static slim_bool
styleRoot( TElementStyleInitializer *in_style_init )
{
	TColor color;

	color = SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR;

	styleDisplayBlock( in_style_init );
	styleMargin(in_style_init, 0, 0, 0, 0);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_RGB(0,0,0));
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
	return slim_true;
}


static slim_bool
stylePseudoA(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TURLString in_href_url, slim_bool in_lookup_css, slim_int *out_pseudo, slim_pix *out_result_pix)
{
	slim_int err, pseudo;
	TURLString href_url2;
	slim_pix result_style_pix;

	if (in_lookup_css) {
		err = TSMILPageMaker_LookUpCSSStyle(self, in_pix, &result_style_pix);
		if (err == SLIM_E_NOMEM)
			return slim_false;
	} else {
		result_style_pix = slim_pix_nil;
	}
	if(!in_href_url)
		return slim_false;

	TURLString_MakeURLWithoutFragment(in_href_url, TSMILPageMaker_SchemeInfoClass(self), &href_url2);
	pseudo = SLIM_CSS_PSEUDO_NONE;
	if(href_url2 && TBrowserVisit_Find(&self->fBase.fPane->fBrowserWindow->fClass->fBrowserVisit, href_url2))
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
	else
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
	if(href_url2)
		TURLString_Delete(href_url2);

	ElementStyle_Init_SetPseudo(in_style_init, pseudo);
	TSMILPageMaker_SetCSSStyleX(self, in_style_init, result_style_pix , -1);
	*out_pseudo = pseudo;
	*out_result_pix = result_style_pix;
	return slim_true;
}


static slim_bool
styleA(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *box)
{
	styleDisplayInline(in_style_init);
	return slim_true;
}


static slim_bool
styleAudio(TSMILPageMaker *self, TElementStyleInitializer *in_style_init)
{
	return slim_true;
}


static slim_bool
styleRootLayout(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box)
{
	TColor color;

	color = SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR;

	styleDisplayBlock( in_style_init );
	styleMargin(in_style_init, 0, 0, 0, 0);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_RGB(0,0,0));
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);

	return slim_true;

}


static slim_bool
styleIMG(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box, slim_bool in_mediap)
{
	if(in_mediap)
		styleDisplayInline( in_style_init );
	else{
		styleDisplayBlock(in_style_init);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_POSITION, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ABSOLUTE);
	}
	return slim_true;
}


static slim_bool
styleCorruptImage(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box, slim_bool in_mediap)
{
	if (in_mediap) {
		styleDisplayInline(in_style_init);
	} else {
		styleDisplayBlock(in_style_init);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_POSITION, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ABSOLUTE);
		styleOverFlowX(in_style_init, SLIM_STYLE_ENUM_HIDDEN);
		styleOverFlowY(in_style_init, SLIM_STYLE_ENUM_HIDDEN);
	}
	return slim_true;
}


static void
TSMILPageMaker_StyleFontSizeByParam(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box, TSMILMediaParam *in_param, slim_char *in_contstr)
{
	slim_int len;
	slim_int size;
	slim_int unit;
	TCSSSymValInfo *val_info;
	slim_int style_enum;
	slim_split_ss ss;

	SLIM_SPLIT_SS_SET(ss, in_param->fValue.off + in_contstr, in_param->fValue.len);
	slim_ss_zapwhite(&ss.s, &ss.len);
	if (ss.len <= 0)
		return;

	size = slim_ss_atoi_with_unit(ss.s, ss.len, slim_nil, &len, &unit);
	if (len == 0) {
		if (unit == SLIM_STYLE_UNIT_NONE)
			unit = SLIM_STYLE_UNIT_PX;
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, unit, size);
		return;
	}

	val_info = CSSSymValInfo_FindSS(ss.s, ss.len);
	if (val_info) {
		switch (val_info->fStyleEnum) {
		case SLIM_STYLE_ENUM_XX_SMALL:
			style_enum = SLIM_FONT_SIZE_XXSMALL;
			break;
		case SLIM_STYLE_ENUM_X_SMALL:
			style_enum = SLIM_FONT_SIZE_XSMALL;
			break;
		case SLIM_STYLE_ENUM_SMALL:
			style_enum = SLIM_FONT_SIZE_SMALL;
			break;
		case SLIM_STYLE_ENUM_MEDIUM:
			style_enum = SLIM_FONT_SIZE_MEDIUM;
			break;
		case SLIM_STYLE_ENUM_LARGE:
			style_enum = SLIM_FONT_SIZE_LARGE;
			break;
		case SLIM_STYLE_ENUM_X_LARGE:
			style_enum = SLIM_FONT_SIZE_XLARGE;
			break;
		case SLIM_STYLE_ENUM_XX_LARGE:
			style_enum = SLIM_FONT_SIZE_XXLARGE;
			break;
		default:
			style_enum = SLIM_FONT_SIZE_MEDIUM;
		}
		ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, style_enum);
	}
}


static void
TSMILPageMaker_StyleTextColorByParam(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box, TSMILMediaParam *in_param, slim_char *in_contstr)
{
	TColor color;

	if (slim_www_read_css_color(in_param->fValue.off + in_contstr, in_param->fValue.len, &color))
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, color);
}


static void
TSMILPageMaker_StyleTextByParam(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix param_pix;
	TSMILMediaParam *param;
	slim_char *contstr;
	TCSSPropInfo *info;

	contstr = TSMILPageMaker_LockContentString(self, 0);
	param_pix = TSMILPageMaker_FirstChild(self, in_box->uMediaElement.fParamList);
	while (param_pix) {
		param = TSMILPageMaker_LockItem(self, param_pix);
		if (0 >= param->fName.len || 0 >= param->fValue.len) {
			TSMILPageMaker_UnlockItem(self, param_pix);
			param_pix = TSMILPageMaker_NextItem(self, param_pix);
			continue;
		}
		info = CSSPropInfo_FindSS(param->fName.off + contstr, param->fName.len);
		if (info == SLIM_TOKEN_CSSP_font_size || slim_ss_streq_ss(param->fName.off + contstr, param->fName.len, SLIM_T("textsize"), 8)) {
			TSMILPageMaker_StyleFontSizeByParam(self, in_style_init, in_pix, in_box, param, contstr);
		} else if (info == SLIM_TOKEN_CSSP_color || slim_ss_streq_ss(param->fName.off + contstr, param->fName.len, SLIM_T("foreground-color"), 16)) {
			TSMILPageMaker_StyleTextColorByParam(self, in_style_init, in_pix, in_box, param, contstr);
		}
		TSMILPageMaker_UnlockItem(self, param_pix);
		param_pix = TSMILPageMaker_NextItem(self, param_pix);
	}
	TSMILPageMaker_UnlockContentString(self);
}


static slim_bool
styleSMILTextBox(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box)
{
	styleDisplayBlock(in_style_init);
	styleOverFlowX(in_style_init, SLIM_STYLE_ENUM_HIDDEN);
	styleOverFlowY(in_style_init, SLIM_STYLE_ENUM_HIDDEN);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_POSITION, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ABSOLUTE);
	return slim_true;
}


static slim_bool
stylePlugin(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box)
{
	styleDisplayInline(in_style_init);

	/* ugh! default size? */
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, 0);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, 0);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_POSITION, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ABSOLUTE);
	return slim_true;
}


static slim_bool
styleAnimation(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box, slim_bool in_mediap)
{
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	if (TSMILBox_IsEmbedAnimation(in_box)) {
		if (TSMILBox_IsPluginFound(in_box))
			return stylePlugin(self, in_style_init, in_pix, in_box);
		else
			return styleCorruptImage(self, in_style_init, in_pix, in_box, in_mediap);
	} else {
		return styleIMG(self, in_style_init, in_pix, in_box, in_mediap);
	}
}

static slim_bool
initStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *style_init, slim_bool in_mediap)
{
	slim_bool result = slim_true;
	
	SLIM_ASSERT(in_box);
	
	if( TSMILBox_TypeID(in_box) == SLIM_OUTLINE_TYPEID_ROOT ){
		styleRoot( style_init );
		return slim_true;
	}
	
	if( !TSMILBox_IsSMILElem(in_box) ){
		return slim_false;
	}
	
	switch( TSMILBox_SMIL_TKID(in_box) ){
	case SLIM_TKID_SMILEL_region:
		styleDisplayBlock(style_init);
		break;
	case SLIM_TKID_SMILEL_head:
		styleDisplayNone( style_init );
		break;
	case SLIM_TKID_SMILEL_video:
		if (TSMILBox_IsPluginFound(in_box))
			result = stylePlugin(self, style_init, in_pix, in_box);
		else
			result = styleCorruptImage(self, style_init, in_pix, in_box, in_mediap);
		break;
	case SLIM_TKID_SMILEL_img:
		result = styleIMG(self, style_init, in_pix, in_box, in_mediap);
		break;
	case SLIM_TKID_SMILEL_animation:
		result = styleAnimation(self, style_init, in_pix, in_box, in_mediap);
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		if (TSMILBox_TextElement_IsInclusionAvail(in_box, self))
			result = styleSMILTextBox(self, style_init, in_pix, in_box);
		else
			result = styleCorruptImage(self, style_init, in_pix, in_box, in_mediap);
		break;
	case SLIM_TKID_SMILEL_a:
		styleA( self, style_init, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_audio:
		if (TSMILBox_IsPluginFound(in_box))
			result = styleAudio(self, style_init);
		else
			result = styleCorruptImage(self, style_init, in_pix, in_box, in_mediap);
		break;
	case SLIM_TKID_SMILEL_root_layout:
		result = styleRootLayout(self, style_init, in_pix, in_box);
		break;
	default:
		styleDisplayNone( style_init );
		break;
	}
	
	return result;
}



slim_bool
TSMILPageMaker_InitImageElementStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;

	if(!styleInit_Init(self, &style_init, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
		return slim_false;

	styleDisplayInline(&style_init);

	if(!TSMILPageMaker_AttrStyleIMG(self, in_pix, in_box, &style_init, slim_true)){
		styleInit_End(self, &style_init, &empty_style);
		return slim_false;
	}
	
	styleInit_End(self, &style_init, &empty_style);
	return slim_true;
}


slim_bool
TSMILPageMaker_DefaultStyleDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap)
{
	return initStyle(self, in_pix, in_box, in_style_init, in_mediap);
}


slim_bool
TSMILPageMaker_DefaultStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap)
{
	return TSMILPageMaker_Class(self)->fDefaultStyleProc(self, in_pix, in_box, in_style_init, in_mediap);
}


static slim_bool
TSMILPageMaker_AttrStyleIMG(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap)
{
	TSMILPageMaker_HandleFitAttr(self, in_pix, in_box, in_style_init, in_mediap);
	return slim_true;
}


static slim_bool
TSMILPageMaker_AttrStyleAnimation(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap)
{
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	if (!TSMILBox_IsEmbedAnimation(in_box)) {
		return TSMILPageMaker_AttrStyleIMG(self, in_pix, in_box, in_style_init, in_mediap);
	}

	return slim_true;
}


slim_bool
TSMILPageMaker_AttrStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap )
{
	return TSMILPageMaker_Class(self)->fAttrStyleProc(self, in_pix, in_box, in_style_init, in_mediap );
}


static slim_bool
TSMILPageMaker_AttrStyleRootLayout(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init)
{
	slim_int err;
	slim_char *contstr;
	TColor color;
	slim_bool inherit;
	TStyleTuple style_img, style_rep;

	contstr = TSMILPageMaker_LockContentString(self, 0);
	if (TSMILPageMaker_AttrValueToColor(self, in_box, contstr, SLIM_TKID_SMILAT_backgroundColor, &color, &inherit) ||
		TSMILPageMaker_AttrValueToColor(self, in_box, contstr, SLIM_TKID_SMILAT_background_color, &color, &inherit)) {
		if (color != SLIM_COLOR_TRANSPARENT) {
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
		} else {
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR);
		}
	} else {
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR);
	}


	err = TSMILPageMaker_GetBGImageTuple(self, in_pix, &style_img);
	if (err == SLIM_E_OK) {
		ElementStyle_Init_AddTuple(in_style_init, &style_img, style_img.uObject.fFlag);
	}
	TStyleTuple_Tidy(&style_img);

	err = TSMILPageMaker_GetBGRepeatTuple(self, in_pix, &style_rep);
	if (err == SLIM_E_OK) {
		ElementStyle_Init_AddTuple(in_style_init, &style_rep, style_rep.uObject.fFlag);
	}
	TStyleTuple_Tidy(&style_rep);


	/* we don't check width and height at here */

	TSMILPageMaker_UnlockContentString(self);
	return slim_true;
}


slim_bool
TSMILPageMaker_AttrStyleDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap )
{
	if( TSMILBox_TypeID(in_box) == SLIM_OUTLINE_TYPEID_ROOT )
		return slim_true;

	if( !TSMILBox_IsSMILElem(in_box) )
		return slim_false;

	switch( TSMILBox_SMIL_TKID(in_box) ){
	case SLIM_TKID_SMILEL_img:
		return TSMILPageMaker_AttrStyleIMG(self, in_pix, in_box, in_style_init, in_mediap);
	case SLIM_TKID_SMILEL_animation:
		return TSMILPageMaker_AttrStyleAnimation(self, in_pix, in_box, in_style_init, in_mediap);
		break;
	case SLIM_TKID_SMILEL_region:
	case SLIM_TKID_SMILEL_head:
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_ref:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
	case SLIM_TKID_SMILEL_a:
	case SLIM_TKID_SMILEL_audio:
		break;
	case SLIM_TKID_SMILEL_root_layout:
		return TSMILPageMaker_AttrStyleRootLayout(self, in_pix, in_box, in_style_init);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_PluginSetSoundLevelDefault(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int *in_value)
{
	return TSMILPageMaker_PluginSetValue(self, in_outline_pix, NPNVNF3_SMIL_SOUND_LEVEL, in_value);
}

slim_int
TSMILPageMaker_SetSystemSoundVolume(TSMILPageMaker *self, slim_int in_volume)
{
	slim_int iret;

	iret = TSMILPageMaker_PluginSetValueAll(self, NPNVNF3_SMIL_SYSTEM_SOUND_VOLUME, (void*)&in_volume);
	if (iret != SLIM_E_OK)
		return iret;

	TSMILPageMaker_Class(self)->fSoundVolume = in_volume;
	return SLIM_E_OK;
}


slim_bool
TSMILPageMaker_StyleByParam(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box)
{
	if (slim_pix_nil == in_box->uMediaElement.fParamList)
		return slim_false;

	if (TSMILBox_IsTextMedia(in_box)) {
		TSMILPageMaker_StyleTextByParam(self, in_style_init, in_pix, in_box);
		return slim_true;
	}
	return slim_true;
}

slim_bool
TSMILPageMaker_InitStyle(TSMILPageMaker *self, TElementStyle *out_style, slim_pix in_pix, TSMILBox *in_box, slim_bool in_mediap)
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_int err;
	slim_pix result_style_pix = slim_pix_nil;

	if(!styleInit_Init(self, &style_init, out_style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
		return slim_false;

	if(!TSMILPageMaker_DefaultStyle(self, in_pix, in_box, &style_init, in_mediap)){
		styleInit_End(self, &style_init, &empty_style);
		return slim_false;
	}

	/* ugh! dirty */
	if(!in_mediap && (TSMILBox_TypeID(in_box) != SLIM_OUTLINE_TYPEID_ROOT)){
		err = TPageMaker_LookUpCSSStyle((TPageMaker*)self, in_pix, &result_style_pix);
		if (err == SLIM_E_NOMEM) {
			styleInit_End(self, &style_init, &empty_style);
			return slim_false;
		}
		ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_DEFAULT);
		TSMILPageMaker_SetCSSStyleX(self, &style_init, result_style_pix, SLIM_CSS_STYLE_TYPE_DEFAULT);
		ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_USER);
		TSMILPageMaker_SetCSSStyleX(self, &style_init, result_style_pix, SLIM_CSS_STYLE_TYPE_USER);
	}

	ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_BROWSER);
	if (in_box->uMediaElement.fParamList) {
		if (!TSMILPageMaker_StyleByParam(self, &style_init, in_pix, in_box)) {
			styleInit_End(self, &style_init, &empty_style);
			return slim_false;
		}
	}

	ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_MLATTR);
	if(!TSMILPageMaker_AttrStyle(self, in_pix, in_box, &style_init, in_mediap)){
		styleInit_End(self, &style_init, &empty_style);
		return slim_false;
	}
	if(!in_mediap && (TSMILBox_TypeID(in_box) != SLIM_OUTLINE_TYPEID_ROOT)) {
		ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_AUTHOR);
		TSMILPageMaker_SetCSSStyleX(self, &style_init, result_style_pix, SLIM_CSS_STYLE_TYPE_AUTHOR);
	}
	if (!TPageDepot_IsInvalidCSSStyle(&self->fBase.fPane->fPageDepot, result_style_pix)) {
		TCSSDict_ReduceLookupEntry(&self->fBase.fPane->fPageDepot.fCSSParser.fDict, result_style_pix);
	}
	
	return styleInit_End(self, &style_init, &empty_style);
}


static slim_bool
TSMILPageMaker_InitAStyle(TSMILPageMaker *self, TElementStyle *in_style, slim_pix in_pix, TURLString in_href_url, slim_bool in_lookup_css, slim_int *out_pseudo, slim_pix *out_result_pix)
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	TElementStyleClass *style_class;
	slim_bool result;
	style_class = TSMILPageMaker_ElementStyleClass(self);
	
	if(!styleInit_Init(self, &style_init, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) 
		return slim_false;
	result = stylePseudoA(self, &style_init, in_pix, in_href_url, in_lookup_css, out_pseudo, out_result_pix);
	if(result == slim_false){
		styleInit_End(self, &style_init, &empty_style);
		return slim_false;
	}
	if(!ElementStyle_EndInit(&style_init)){
		return slim_false;
	}
	TElementStyle_Tidy( &empty_style,  style_class);

	return slim_true;	
}


void
TSMILPageMaker_FormatAll(TSMILPageMaker *self)
{
	TEditorFormatState format_state;
	TPageDepot* depot;

	SLIM_DP(("formatAll"));
	format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
	TPageEditor_FormatAll(self->fBase.fPageEditor, &format_state);
	TSMILPageMaker_FormatDone(self);

	depot = TSMILPageMaker_PageDepot(self);
	if (TBrowserPane_AutoSetFocus(TSMILPageMaker_Pane(self)))
		TPageDepot_SetPendingFocus(depot);
}


static slim_bool
TSMILPageMaker_IsScrollInfoChanged(TSMILPageMaker *self)
{
	TBrowser *browser = self->fBase.fPane->fClass->fBrowser;
	TBrowserWindow *window = self->fBase.fPane->fBrowserWindow;
	slim_int document_height, document_width;
	slim_int viewport_height, viewport_width;
	slim_int display_top, display_width;

	TBrowser_WindowSMILGetScrollInfo(browser, window,
									 &document_height, &viewport_height, &display_top, 
									 &document_width, &viewport_width, &display_width);

#if 0
	SLIM_DP(("viewport: %d x %d", viewport_width, viewport_height));
	SLIM_DP(("display top: %d, left: %d", display_top, display_width));
	SLIM_DP(("document height: %d -> %d", self->fLastDocumentHeight, document_height));
#endif

	if (self->fLastDocumentHeight != document_height) {
		self->fLastDocumentHeight = document_height;
		return slim_true;
	}
	return slim_false;
}


static slim_bool
TSMILPageMaker_NotifyChangeScrollInfo(TSMILPageMaker *self, TBrowser *in_browser, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	if (TSMILPageMaker_Class(self)->fNotifyChangeScrollInfoProc) {
		return (TSMILPageMaker_Class(self)->fNotifyChangeScrollInfoProc)(in_browser, in_window, in_pane);
	}
	return slim_true;
}


void
TSMILPageMaker_FormatAllIfNecessory( TSMILPageMaker *self )
{
	if(TSMILPageMaker_IsNeedFormatAll(self)){
		TSMILPageMaker_FormatAll(self);
		TPageEditor_FormatAppendedDone(self->fBase.fPageEditor);
		if (TSMILPageMaker_IsScrollInfoChanged(self)) {
			TSMILPageMaker_NotifyChangeScrollInfo(self,
												  self->fBase.fPane->fClass->fBrowser,
												  self->fBase.fPane->fBrowserWindow,
												  self->fBase.fPane);
		}
	}
}

/* for format */

slim_pix
TSMILPageMaker_GetEditorElement( TSMILPageMaker *self,slim_pix pix )
{
	TSMILBox *box;
	slim_pix editor_pix;
	box = TSMILPageMaker_LocateItem(self, pix);
	editor_pix = box->uElement.fBase.fEditorElement;
	TSMILPageMaker_UnlocateItem(self, pix);
	return editor_pix;
}

void
TSMILPageMaker_SetEditorElement(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_elem_pix)
{
	TSMILBox *box;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	box->uElement.fBase.fEditorElement = in_elem_pix;
	TSMILPageMaker_UnlocateItem(self, in_box_pix);
}


static slim_bool
openRoot( TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TElementStyle style;
	
	if(!TSMILPageMaker_InitStyle(self, &style, in_pix, in_box, slim_false)){
		return slim_false;
	}
	
	TPageLayout_StartBody(self->fBase.fPageLayout);
	in_box->uRoot.fBase.fEditorElement = TPageEditor_PrepareRoot(
		self->fBase.fPageEditor, &style );
	
	TElementStyle_Tidy(
		&style, TSMILPageMaker_ElementStyleClass(self));
	
	return ( in_box->uElement.fBase.fEditorElement != slim_pix_nil );
}


static slim_bool
openRootLayout( TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TElementStyle style;
	slim_pix root_pix;
	TSMILBox *root_box;
	slim_bool result;

	if(!TSMILPageMaker_InitStyle(self, &style, in_pix, in_box, slim_false)){
		return slim_false;
	}

	root_pix = TSMILPageMaker_Root(self);
	root_box = TSMILPageMaker_LockItem(self, root_pix);
	if(root_box->uRoot.fBase.fEditorElement){
		/* more than one root layout. */
		TSMILPageMaker_UnlockItem(self, root_pix);
		return slim_false;
	}
	
	TPageLayout_StartBody(self->fBase.fPageLayout);
	root_box->uRoot.fBase.fEditorElement = TPageEditor_PrepareRoot(self->fBase.fPageEditor, &style);
	if (root_box->uRoot.fBase.fEditorElement == slim_pix_nil) {
		TSMILPageMaker_UnlockItem(self, root_pix);
		TElementStyle_Tidy( &style, TSMILPageMaker_ElementStyleClass(self));
		return slim_false;
	}

	root_box->uRoot.fEditorRootLayoutPix = slim_pix_nil;
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	result = TPageEditor_AppendElement(editor, root_box->uRoot.fBase.fEditorElement,
		&self->fBase.fBeforeThis, in_pix, &style, &root_box->uRoot.fEditorRootLayoutPix);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	TSMILPageMaker_UnlockItem(self, root_pix);

	TElementStyle_Tidy( &style, TSMILPageMaker_ElementStyleClass(self));

	return result;
}




struct IncludeMedia_Arg {
	TSMILPageMaker *fMaker;
	slim_char *fContStr;
};


static slim_bool
TSMILPageMaker_NewPageImageX(TSMILPageMaker *self, slim_char *in_contstr, slim_pix in_pix, TSMILBox *in_box, slim_bool in_share)
{
	slim_offlen src, alt;
	TPageImageInfo imginfo;
	slim_char *s;
	TPageDepot *depot = TPageMaker_PageDepot(self);
	TString alt_text;
	slim_bool ok;
	slim_pix page_image_pix;
	
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &src.off, &src.len ) )
		return slim_false;
	
	imginfo.fBaseURL = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
	imginfo.fURL.s = in_contstr + src.off;
	imginfo.fURL.len = src.len;
	imginfo.fOutlinePix = in_pix;
	imginfo.fImageInput = slim_false;
	if(in_share){
		in_box->uImageElement.fPageImage = TPageDepot_NewPageImageX(TPageMaker_PageDepot(self), &imginfo, SLIM_DEPOT_REQIMG_NO_CDATA);
	}else {
		in_box->uImageElement.fPageImage = TPageDepot_NewPageImageX(TPageMaker_PageDepot(self), &imginfo, SLIM_DEPOT_REQIMG_NO_CDATA | SLIM_DEPOT_REQIMG_NO_SHARE);
	}

	if(in_box->uImageElement.fPageImage == slim_pix_nil)
		return slim_false;

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_alt, &alt.off, &alt.len)) {
		page_image_pix = in_box->uImageElement.fPageImage;
		SLIM_ASSERT(in_box->uImageElement.fPageImage != slim_pix_nil);
		if (alt.len > 0) {
			s = TSMILPageMaker_LockContentString(self, alt.off);
			alt_text = String_NewSS(s, alt.len);
			TSMILPageMaker_UnlockContentString(self);
		} else {
			alt_text = String_NewSS(slim_nil, 0);
		}
		if (alt_text == slim_nil)
			return slim_false;
		ok = TPageDepot_SetImageAltText(depot, page_image_pix, alt_text);
		TString_Delete(alt_text);
		if (!ok)
			return slim_false;
	}

	SLIM_ASSERT(in_box->uImageElement.fPageImage != slim_pix_nil);
	return slim_true;
}


static slim_int
TPageDepot_RequestExternalText(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_pix *out_pix)
{
	slim_int err, charset;
	slim_pix pix;
	TURLString url;
	TContentRequest req;
	TPageOutline *outline;

	*out_pix = slim_pix_nil;

	outline = TPageDepot_PageOutline(self);
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TPageDepot_NetDoc(self)),
		in_url, in_url_len,
		TPageOutline_ContentStringCharSet(outline),
		TPageOutline_OriginalCharSet(outline),
		&(self->fPane->fClass->fBrowser->fURLSchemeInfoClass), &url, &charset);
	if(err != SLIM_E_OK)
		return err;

	err = TContentRequest_I18NInitializeUS(
			&req, &TPageDepot_Browser(self)->fContentClass,
			SLIM_CONTENT_ASTEXT|SLIM_CONTENT_CACHE_INHERIT, SLIM_CONTENT_METHOD_GET, 
			TBrowserPane_URL(self->fPane), url, charset, self->fPane->fContent);
	TURLString_Delete(url);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		return SLIM_E_INVAL;
	}

	err = TPageDepot_RequestInclusion(self, &req, SLIM_PAGEINCL_TYPE_OBJECT, SLIM_MIME_UNKNOWN, SLIM_DEPOT_REQINCL_SHARE_INCL, &pix);
	TContentRequest_Finalize(&req);

	switch (err){
	case SLIM_PAGEINCL_E_ERROR:
		return SLIM_E_NOMEM;
	case SLIM_PAGEINCL_E_INVAL:
		return SLIM_E_INVAL;
	}

	TPageDepot_ChangeInclusionTypePix(self, pix, SLIM_PAGEINCL_TYPE_OBJECT);
	*out_pix = pix;
	return SLIM_E_OK;
}


static slim_int
TSMILPageMaker_NewPageText(TSMILPageMaker *self, slim_char *in_contstr, TSMILBox *in_box)
{
	slim_offlen src;
	slim_char *s;
	slim_int len;
	TURLString url;
	
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &src.off, &src.len ) )
		return SLIM_E_INVAL;

	if (src.len <= 0)
		return SLIM_E_INVAL;
	
	url = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
	s = in_contstr + src.off;
	len = src.len;
	return TPageDepot_RequestExternalText(TPageMaker_PageDepot(self), url, s, len, &in_box->uTextElement.fPageText);
}

static slim_int
TSMILPageMaker_FindMIMEIDFromURLSS(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (!slim_rsplbefore_char(ss, SLIM_C('.'))) {
		return SLIM_MIME_UNKNOWN;
	}

	return MIMEInfo_IDFindBySuffix(TSMILPageMaker_MIMEInfoClass(self), ss[1].s, ss[1].len);
}


static void
TSMILBox_AnimationElement_CheckIsEmbed(TSMILBox *self, TSMILPageMaker *in_maker, slim_char *in_contstr)
{
	slim_offlen src;
	slim_int type;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];

	SLIM_ASSERT(TSMILBox_SMIL_TKID(self) == SLIM_TKID_SMILEL_animation);

	self->uAnimationElement.fIsEmbed = slim_false;
	if (!TSMILPageMaker_FindAttribute(in_maker, self, SLIM_TKID_SMILAT_src, &src.off, &src.len)) {
		/* error will be handled later */
		return;
	}

	if (src.len <= 0) {
		/* error will be handled later */
		return;
	}

	URLSchemeInfo_SplitURL(TSMILPageMaker_SchemeInfoClass(in_maker), in_contstr + src.off, src.len, ss);
	type = TSMILPageMaker_FindMIMEIDFromURLSS(in_maker, ss[SLIM_SPLITURL_PATH].s, ss[SLIM_SPLITURL_PATH].len);

	switch (type) {
	case SLIM_MIME_IMAGE_GIF:
		self->uAnimationElement.fIsEmbed = slim_false;
		return;
	default:
		/* ugh! */
		self->uAnimationElement.fIsEmbed = slim_true;
		return;
	}
}

static slim_int
TSMILPageMaker_RequestNPStream(TSMILPageMaker *self, slim_pix in_page_embed_pix, TSMILBox *in_box)
{
	slim_int err;
	slim_bool ok;
	TPageDepot *depot;
	TURLString base_url;
	slim_int off, len;
	slim_char *src_str;
	slim_pix incl_pix;

	SLIM_ASSERT(TSMILBox_IsEmbed(in_box));

	depot = TSMILPageMaker_PageDepot(self);
	ok = TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &off, &len);
	if (!ok) {
		return SLIM_E_OK;
	}
	base_url = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
	src_str = TSMILPageMaker_LockContentString(self, off);
	incl_pix = slim_pix_nil;
	err = TPageDepot_RequestNPStreamX(depot, base_url, src_str, len, SLIM_MIME_UNKNOWN, in_page_embed_pix, &incl_pix);
	TSMILPageMaker_UnlockContentString(self);
	if (SLIM_E_OK != err) {
		TSMILBox_SetInclusionPix(in_box, slim_pix_nil);
		TSMILBox_SetError(in_box);
		return err;
	}
		
	TSMILBox_SetInclusionPix(in_box, incl_pix);
	TSMILBox_SetGetting(in_box);
	return SLIM_E_OK;
}

static void
TSMILPageMaker_DeletePageEmbedEntry(TSMILPageMaker *self, slim_pix in_page_embed_pix)
{
	TPageDepot *depot;
	slim_pix entry_pix, next_pix;
	TPageNPStreamEntry *entry;
	slim_bool found;

	depot = TSMILPageMaker_PageDepot(self);
	entry_pix = TPageDepot_FirstChild(depot, depot->fImageEntryList);
	found = slim_false;
	while (slim_pix_nil != entry_pix) {
		next_pix = TPageDepot_NextItem(depot, entry_pix);
		entry = TPageDepot_LockItem(depot, entry_pix);
		if (SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY == entry->fCommon.fType) {
			if (in_page_embed_pix == entry->fPageEmbed) {
				found = slim_true;
			}
		}
		TPageDepot_UnlockItem(depot, entry_pix);
		if (found)
			break;
		entry_pix = next_pix;
	}

	if (found)
		TPageDepot_RemoveItem(depot, entry_pix);
}

static slim_int
TSMILPageMaker_ReRequestNPStream(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	slim_int err;
	TPageDepot *depot;
	slim_pix page_embed_pix;

	depot = TSMILPageMaker_PageDepot(self);
	page_embed_pix = TSMILBox_PageEmbedPix(in_box);

	if (slim_pix_nil != page_embed_pix) {
		TSMILPageMaker_DeletePageEmbedEntry(self, page_embed_pix);
		TPageDepot_RemoveItem(depot, page_embed_pix);
		TSMILBox_SetPageEmbedPix(in_box, slim_pix_nil);
	}

	page_embed_pix = TPageDepot_NewPageEmbed(depot, in_box_pix);
	if (slim_pix_nil == page_embed_pix) {
		return SLIM_E_NOMEM;
	}
	TSMILBox_SetPageEmbedPix(in_box, page_embed_pix);
	err = TSMILPageMaker_RequestNPStream(self, page_embed_pix, in_box);

	return err;
}

static slim_int
Tree_Foreach_RequestNPStream(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct IncludeMedia_Arg *arg = (struct IncludeMedia_Arg *)in_arg;
	slim_int err;
	TSMILPageMaker *self;
	TPageDepot *depot;
	TSMILBox *box;
	slim_pix page_embed_pix;

	self = arg->fMaker;
	depot = TSMILPageMaker_PageDepot(self);
	box = (TSMILBox *)in_item;

	SLIM_ASSERT(TSMILBox_IsEmbed(box));

	page_embed_pix = TPageDepot_NewPageEmbed(depot, in_pix);
	if (slim_pix_nil == page_embed_pix) {
		return SLIM_TREE_FOREACH_CONTINUE; /* ignore error */
	}
	TSMILBox_SetPageEmbedPix(box, page_embed_pix);

	if (TSMILPageMaker_Class(self)->fPluginNoIncl) {
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	err = TSMILPageMaker_RequestNPStream(self, page_embed_pix, box);
	if (SLIM_E_OK != err) {
		return SLIM_TREE_FOREACH_CONTINUE; /* ignore error */
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_int
Tree_Foreach_IncludeAnimation(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TSMILBox *box = (TSMILBox *)in_item;
	struct IncludeMedia_Arg *arg = (struct IncludeMedia_Arg *)in_arg;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_animation);

	TSMILBox_AnimationElement_CheckIsEmbed(box, arg->fMaker, arg->fContStr);
	if (!box->uAnimationElement.fIsEmbed) {
		if(!TSMILPageMaker_NewPageImageNoShare(arg->fMaker, arg->fContStr, in_pix, box))
			TSMILBox_SetError(box);
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	SLIM_ASSERT(box->uAnimationElement.fIsEmbed);
	return Tree_Foreach_RequestNPStream(in_pix, in_dir, in_item, in_arg);
}

static TString TSMILPageMaker_MakeEmbedMIMETypeStr(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box);

static TToken *
TSMILPageMaker_GuessMIMEType(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TString type_str;
	slim_char *s;
	slim_int slen;
	slim_char *element_code;
	slim_int element_length;
	TToken *token;

	type_str = TSMILPageMaker_MakeEmbedMIMETypeStr(self, slim_pix_nil, in_box);
	if (!type_str) {
		goto unknown_type;
	}

	s = TString_Lock(type_str);
	slen = TString_Length(type_str);
	if (slim_ss_iprefix_ss(s, slen, SLIM_SS("image/gif"))) {
		element_code = SLIM_T("animation");
	} else if (slim_ss_iprefix_ss(s, slen, SLIM_SS("image/"))) {
		element_code = SLIM_T("img");
	} else if (slim_ss_iprefix_ss(s, slen, SLIM_SS("video/"))) {
		element_code = SLIM_T("video");
	} else if (slim_ss_iprefix_ss(s, slen, SLIM_SS("text/"))) {
		element_code = SLIM_T("text");
	} else if (slim_ss_iprefix_ss(s, slen, SLIM_SS("audio/"))) {
		element_code = SLIM_T("audio");
	} else {
		TString_Unlock(type_str);
		TString_Delete(type_str);
		goto unknown_type;
	}
	TString_Unlock(type_str);
	TString_Delete(type_str);

	element_length = slim_strlen(element_code);
	token = (TToken *)SMILElementInfo_CaseFindSS(element_code, element_length);
	return token;

unknown_type:
	element_code = SLIM_T("img");
	element_length = slim_strlen(element_code);
	token = (TToken *)SMILElementInfo_CaseFindSS(element_code, element_length);
	return token;
}

static slim_int
Tree_Foreach_IncludeMedia( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TSMILBox *item = (TSMILBox *)in_item;
	struct IncludeMedia_Arg *arg = (struct IncludeMedia_Arg *)in_arg;
	slim_bool res;
	
	if( !TSMILBox_IsSMILElem(item))
		return SLIM_TREE_FOREACH_CONTINUE;
	
	if(TSMILBox_IsError(item))
		return SLIM_TREE_FOREACH_CONTINUE;
	
	if (TSMILBox_IsRef(item)) {
		TToken *token;
		token = TSMILPageMaker_GuessMIMEType(arg->fMaker, in_pix, item);
		SLIM_ASSERT(token);
		item->uRefElement.fMediaToken = token;
		item->uRefElement.fRefToken = item->uMediaElement.fBase.fNameID.fNameItem.u.TK;

		TSMILBox_SetMediaToken(item);
		res = Tree_Foreach_IncludeMedia(in_pix, in_dir, in_item, in_arg);
		TSMILBox_SetRefToken(item);
		return res;
	}

	if( TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_img ){
		if(!TSMILPageMaker_NewPageImage(arg->fMaker, arg->fContStr, in_pix, item))
			TSMILBox_SetError(item);
		return SLIM_TREE_FOREACH_CONTINUE;
	} else if( TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_animation ){
		return Tree_Foreach_IncludeAnimation(in_pix, in_dir, in_item, in_arg);
	}
	
	if(TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_text || TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_textstream){
		if(TSMILBox_IsError(item)){
			return SLIM_TREE_FOREACH_CONTINUE;
		}
		if(SLIM_E_OK != TSMILPageMaker_NewPageText(arg->fMaker, arg->fContStr, item)){
			TSMILBox_SetError(item);
			return SLIM_TREE_FOREACH_CONTINUE;
		}
		TSMILBox_SetGetting(item);
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	
	if(TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_video ||
		TSMILBox_SMIL_TKID(item) == SLIM_TKID_SMILEL_audio){
		return Tree_Foreach_RequestNPStream(in_pix, in_dir, in_item, in_arg);
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}


static slim_int
TSMILPageMaker_IncludeMedia(TSMILPageMaker *self){
	struct IncludeMedia_Arg arg;
	arg.fMaker = self;
	arg.fContStr = TSMILPageMaker_LockContentString(self, 0);
	
	TPageOutline_Foreach1(
		TSMILPageMaker_Outline(self), slim_pix_nil,
		Tree_Foreach_IncludeMedia, (slim_opaque)&arg, slim_nil);
	
	TSMILPageMaker_UnlockContentString(self);
	return SLIM_POLL_CONTINUE;
}

struct WaitMedia_Arg {
	TSMILPageMaker *fMaker;
	slim_bool fOK;
};

slim_int
TSMILPageMaker_ParseText(TSMILPageMaker *self, TContent in_content, slim_pix* out_root_pix)
{
	slim_bool ok;
	slim_int err = SLIM_E_OK;
	TSMILTextParser parser;
	TSMILParser *smil_parser = TSMILPageMaker_Parser(self);
	TSMILTextParserClass *class = &(TSMILParser_Class(smil_parser)->fTextParserClass);
	TPageOutline *outline = TSMILPageMaker_Outline(self);
	TI18NConverter cnv;
	TContentDeterminer dtmn;
	TContentDeterminerClass *dtmn_class;
	slim_int len;
	TString ts;
	slim_char *str;
	slim_int str_len;
	slim_int charset, converted_charset;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&parser, 0, sizeof(TSMILTextParser));
#endif

	if (TContent_ContentType(in_content) != SLIM_MIME_TEXT_PLAIN)
		return SLIM_E_INVAL;

	ok = TContentParser_Start(&parser.fBase, &class->fBase, in_content, TSMILPageMaker_NetDoc(self), outline);
	if (!ok)
		return SLIM_E_NOMEM;
	parser.fEnableLineFeed = TSMILPageMaker_Class(self)->fEnableLineFeed;
	parser.fFlag = SLIM_FLAG_NONE;

	dtmn_class = class->fBase.fContentDeterminerClass;
	TI18NConverter_Initialize(dtmn_class->fI18NConverterClass, &cnv);
	TContentDeterminer_Start(&dtmn, dtmn_class, in_content, slim_nil);
	TContentDeterminer_SkipMIMETypeProcess(&dtmn);
	TContentDeterminer_SetMaxGuessLen(&dtmn, SLIM_CONTDTMN_STATE_CHSET_DETECTING, SLIM_INT_MAX);
	TContentDeterminer_SetMaxGuessLen(&dtmn, SLIM_CONTDTMN_STATE_CHSET_GUESSING, SLIM_INT_MAX);
	TContentDeterminer_SetMaxGuessLen(&dtmn, SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS, SLIM_INT_MAX);
	charset = TI18NConverter_DeterminedCharSet(&cnv);
	if (charset < 0) {
		slim_int err;
		err = TContentDeterminer_Progress(&dtmn);
		if (err == SLIM_POLL_DONE) {
			TContentDeterminer_InitI18NConverter(&dtmn, &cnv);
			charset = TI18NConverter_DeterminedCharSet(&cnv);
		}
	}

	ts = TContent_TextContent(in_content, &cnv, &dtmn, &str_len);
	if (!ts)
		return SLIM_E_GENERIC;

	str = TString_Lock(ts);
	converted_charset = TI18NConverter_ConvertedCharSet(&cnv);
	do { /* ugh! should be progressive */
		err = TSMILTextParser_Parse(&parser.fBase, str, str_len, converted_charset, slim_true, &len);
		if (len < 0) {
			goto end;
		}
		if (parser.fFlag & SLIM_SMIL_TXT_PARSER_FLAG_DONE)
			break;
	} while (slim_true);

	*out_root_pix = parser.fTextFragmentRoot;
end:
	TString_Unlock(ts);
	TString_Delete(ts);
	TSMILTextParser_Tidy(&parser.fBase);

	if (err == SLIM_E_NOMEM || err == SLIM_E_GENERIC) {
		return err;
	}
	return SLIM_E_OK;
}

static slim_bool
decodeText(TSMILPageMaker *self, TSMILBox_TextElement *in_text)
{
	/*ugh! This function is no caching. Very slow! */
	slim_int err;
	TI18NConverter i18n_conv;
	TContentDeterminer determiner;
	TContentDeterminerClass *dtmnclass = TSMILPageMaker_DeterminerClass(self);
	TPageInclusion *inclusion;
	TString ts;
	
	inclusion = TPageDepot_LockItem(TSMILPageMaker_PageDepot(self), in_text->fPageText);
	if(!inclusion->fContent){
		TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(self), in_text->fPageText);
		return slim_false;
	}

	if (TContent_IsError(inclusion->fContent)) {
		TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(self), in_text->fPageText);
		return slim_false;
	}

	if (TContent_ContentType(inclusion->fContent) != SLIM_MIME_TEXT_PLAIN) {
		TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(self), in_text->fPageText);
		return slim_false;
	}

	TI18NConverter_Initialize(dtmnclass->fI18NConverterClass, &i18n_conv);
	TContentDeterminer_Start(&determiner, dtmnclass, inclusion->fContent, slim_nil);
	TContentDeterminer_SkipMIMETypeProcess(&determiner);
	TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_DETECTING, SLIM_INT_MAX);
	TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_GUESSING, SLIM_INT_MAX);
	TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS, SLIM_INT_MAX);
	ts = TContent_TextContent(inclusion->fContent, &i18n_conv, &determiner, slim_nil);

	err = SLIM_E_INVAL;
	SLIM_ASSERT(slim_pix_nil == in_text->fTextFragmentRoot);
	if (ts)
		err = TSMILPageMaker_ParseText(self, inclusion->fContent, &in_text->fTextFragmentRoot);

	TContentDeterminer_Tidy(&determiner);
	TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(self), in_text->fPageText);

	if (!ts) {
		return slim_false;
	}

	if (SLIM_E_OK != err) {
		TString_Delete(ts);
		return slim_false;
	}

	TSMILBox_SetReady((TSMILBox*)in_text);
	TString_Delete(ts);

	return slim_true;
}


static slim_int
TSMILBox_TextElement_Length(TSMILBox_TextElement *in_text, TSMILPageMaker *in_maker)
{
	TI18NConverter i18n_conv;
	TContentDeterminer determiner;
	TContentDeterminerClass *dtmnclass = TSMILPageMaker_DeterminerClass(in_maker);
	TPageInclusion *inclusion;
	TString ts;
	slim_int len;

	inclusion = TPageDepot_LockItem(TSMILPageMaker_PageDepot(in_maker), in_text->fPageText);
	if(!inclusion->fContent){
		TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(in_maker), in_text->fPageText);
		return -1;
	}

	if (TContent_IsError(inclusion->fContent)) {
		TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(in_maker), in_text->fPageText);
		return -1;
	}

	if (TContent_ContentType(inclusion->fContent) != SLIM_MIME_TEXT_PLAIN) {
		TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(in_maker), in_text->fPageText);
		return -1;
	}

	TI18NConverter_Initialize(dtmnclass->fI18NConverterClass, &i18n_conv);
	TContentDeterminer_Start(&determiner, dtmnclass, inclusion->fContent, slim_nil);
	TContentDeterminer_SkipMIMETypeProcess(&determiner);
	TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_DETECTING, SLIM_INT_MAX);
	TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_GUESSING, SLIM_INT_MAX);
	TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS, SLIM_INT_MAX);
	ts = TContent_TextContent(inclusion->fContent, &i18n_conv, &determiner, &len);
	TContentDeterminer_Tidy(&determiner);
	TPageDepot_UnlockItem(TSMILPageMaker_PageDepot(in_maker), in_text->fPageText);

	if (ts) {
		TString_Delete(ts);
		return len;
	}

	return -1;
}


static slim_int
Tree_Foreach_WaitImageMedia(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TSMILBox *box = (TSMILBox *)in_item;
	TSMILBox_ImageElement *image_box = (TSMILBox_ImageElement *)in_item;
	struct WaitMedia_Arg *arg = (struct WaitMedia_Arg *)in_arg;
	TPageDepot *depot;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_img || TSMILBox_IsImageAnimation(box));

	if (!image_box->fPageImage) {
		SLIM_DP(("memory shortage?"));
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	depot = TSMILPageMaker_PageDepot(arg->fMaker);
	if (!TPageDepot_ImageInclusionSizeReady(depot, TPageDepot_ParentItem(depot, image_box->fPageImage))) {
		arg->fOK = slim_false;
		return SLIM_TREE_FOREACH_BREAK;
	} else {
		TSMILBox_SetReady(box);
		return SLIM_TREE_FOREACH_CONTINUE;
	}
}


static slim_int
Tree_Foreach_WaitTextMedia(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TSMILBox *box = (TSMILBox *)in_item;
	TSMILBox_TextElement *text_box = (TSMILBox_TextElement *)in_item;
	struct WaitMedia_Arg *arg = (struct WaitMedia_Arg *)in_arg;
	TPageDepot *depot;
	slim_int len;

	SLIM_ASSERT(TSMILBox_IsTextMedia(box));
	SLIM_ASSERT(text_box->fPageText);

	depot = TSMILPageMaker_PageDepot(arg->fMaker);
	if (TSMILBox_StateReady(box)) {
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if (TSMILBox_StateGetting(box)) {
		if (!TPageDepot_InclusionReady(depot, text_box->fPageText)) {
			arg->fOK = slim_false;
			return SLIM_TREE_FOREACH_BREAK;
		} else {
			len = TSMILBox_TextElement_Length(text_box, arg->fMaker);
			text_box->fTextLength = len;
			if (len < 0) {
				TSMILBox_SetError(box);
				return SLIM_TREE_FOREACH_CONTINUE;
			}
			if (len > TSMILPageMaker_MaxTextSize(arg->fMaker)) {
				TSMILPageMaker_NotifyContentSizeOver(arg->fMaker);
			}

			if (TSMILBox_IsError(box)) {
				/* ugh! may be break and error */
				return SLIM_TREE_FOREACH_CONTINUE;
			}
			SLIM_ASSERT(TSMILBox_StateGetting(box) || TSMILBox_StateGot(box));
			if (decodeText(arg->fMaker, text_box)) {
				TSMILBox_SetReady(box);
				return SLIM_TREE_FOREACH_CONTINUE;
			} else {
				SLIM_DP(("decode fail"));
				TSMILBox_SetError(box);
				return SLIM_TREE_FOREACH_CONTINUE; /* ugh! */
			}
		}
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_int
Tree_Foreach_WaitEmbedMedia(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct WaitMedia_Arg *arg = (struct WaitMedia_Arg *)in_arg;
	slim_bool ready;
	TSMILPageMaker *self;
	TPageDepot *depot;
	TSMILBox *box;
	slim_pix incl_pix;
	TPageInclusion *incl;

	self = arg->fMaker;
	depot = TSMILPageMaker_PageDepot(self);
	box = (TSMILBox*)in_item;

	if (!TSMILPageMaker_Class(self)->fPluginNoIncl) {
		SLIM_ASSERT(TSMILBox_StateGetting(box));
		incl_pix = TSMILBox_InclusionPix(box);
		if (slim_pix_nil != incl_pix) {
			incl = TPageDepot_LockItem(depot, incl_pix);
			ready = slim_false;
			if (TContent_CheckDone(incl->fContent))
				ready = slim_true;
			else if (TContent_ContentType(incl->fContent) != SLIM_MIME_UNCERTAIN)
				ready = slim_true;
			else
				ready = slim_false;
			TPageDepot_UnlockItem(depot, incl_pix);
			if (!ready) {
				arg->fOK = slim_false;
				return SLIM_TREE_FOREACH_CONTINUE;
			}
		}
	}

	TSMILBox_SetReady(box);
	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_int
Tree_Foreach_WaitMedia( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TSMILBox *box = (TSMILBox*)in_item;
	slim_bool ref_checker;
	slim_int res;

	if (TSMILBox_StateReady(box))
		return SLIM_TREE_FOREACH_CONTINUE;

	if (!TOutlineItem_IsSMILElement(item))
		return SLIM_TREE_FOREACH_CONTINUE;

	if (TSMILBox_IsError(box))
		return SLIM_TREE_FOREACH_CONTINUE;
	
	ref_checker = TSMILBox_IsRef(box);
	if (ref_checker) {
		TSMILBox_SetMediaToken(box);
	}
	if (TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_img || TSMILBox_IsImageAnimation(box)) {
		res = Tree_Foreach_WaitImageMedia(in_pix, in_dir, in_item, in_arg);
		goto func_exit;
	}
	
	if (TSMILBox_IsTextMedia(box)) {
		res = Tree_Foreach_WaitTextMedia(in_pix, in_dir, in_item, in_arg);
		goto func_exit;
	}

	if (TSMILBox_IsEmbed(box)) {
		res = Tree_Foreach_WaitEmbedMedia(in_pix, in_dir, in_item, in_arg);
		goto func_exit;
	}
	res = SLIM_TREE_FOREACH_CONTINUE;

func_exit:
	if (ref_checker) {
		TSMILBox_SetRefToken(box);
	}
	return res;
}


static slim_bool
TSMILPageMaker_WaitMediaLoad(TSMILPageMaker *self){
	struct WaitMedia_Arg arg;
	arg.fOK = slim_true;
	arg.fMaker = self;
	TPageOutline_Foreach1(
		TSMILPageMaker_Outline(self), slim_pix_nil, 
		Tree_Foreach_WaitMedia, (slim_opaque)&arg, slim_nil);
	
	if(arg.fOK){
		self->fState = SLIM_SMILPMAKER_STATE_NODE_INITIALIZE;
		return slim_true;
	}
	
	return slim_false;
}


static slim_bool
typeIsTextCSS(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_char *p;
	slim_int off, len, mimetype;
	slim_bool result;
	
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_type, &off, &len)){
		return slim_false;
	}
	
	p = TSMILPageMaker_LockContentString(self, off);
	result = MIMEInfo_ReadContentTypeHeader(TSMILPageMaker_MIMEInfoClass(self), p, len, &mimetype, slim_nil)
		&& (mimetype == SLIM_MIME_TEXT_CSS);
	TSMILPageMaker_UnlockContentString(self);
	return result;
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
isLengthAttributeID(slim_int in_atid)
{
	return (in_atid == SLIM_TKID_SMILAT_top) || (in_atid == SLIM_TKID_SMILAT_left) || (in_atid == SLIM_TKID_SMILAT_width) || (in_atid == SLIM_TKID_SMILAT_height);
}
#endif

static TCSSPropInfo *
TSMILPageMaker_AttributeIDToCSSPropInfo(slim_int in_atid)
{
	switch (in_atid) {
	case SLIM_TKID_SMILAT_top:
		return SLIM_TOKEN_CSSP_top;
 		break;
	case SLIM_TKID_SMILAT_left:
		return SLIM_TOKEN_CSSP_left;
		break;
	case SLIM_TKID_SMILAT_width:
		return SLIM_TOKEN_CSSP_width;
		break;
	case SLIM_TKID_SMILAT_height:
		return SLIM_TOKEN_CSSP_height;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
}


static slim_bool
TSMILPageMaker_SetLengthToRegionBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TCSSRulePrecSelInfo *in_info, slim_int in_spec, slim_int in_value, slim_int in_unit)
{
	TPageDepot *depot;
	TStyleTuple style;
 	TCSSPropInfo *css_info;


	SLIM_ASSERT(isLengthAttributeID(in_atid));
	depot = TSMILPageMaker_PageDepot(self);

	TStyleTuple_Tidy(&style);
	if (in_unit == SLIM_STYLE_UNIT_PERCENT) {
		style.uScalar.fType = SLIM_STYLE_TUPLE_FLOAT;
		style.uScalar.fFlag = (slim_byte)in_unit;
		style.uScalar.u.Float = SLIM_DECIMAL_FIXED_POINT(in_value, 1);
	} else {
		style.uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		style.uScalar.fFlag = (slim_byte)in_unit;
		style.uScalar.u.Integer = in_value;
	}
	css_info = TSMILPageMaker_AttributeIDToCSSPropInfo(in_atid);
	if (!TCSSParser_AddRule(&depot->fCSSParser, slim_nil, in_info, css_info, &style, in_spec)) {
		TSMILPageMaker_UnlockContentString(self);
		return slim_false;
	}

	return slim_true;
}


slim_bool
TSMILPageMaker_PeekRootLayoutAttribute(TSMILPageMaker *self, slim_int in_atid, slim_int *out_value, slim_int *out_unit)
{
	slim_pix root_layout_pix;
	slim_char *contstr;
	TSMILBox *box;

	root_layout_pix = TSMILPageMaker_SearchRootLayoutPix(self);
	if (!root_layout_pix) {
		return slim_false;
	} else {
		box = TSMILPageMaker_LocateItem(self, root_layout_pix);
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		if (!TSMILPageMaker_FindLengthAttr(self, box, contstr, in_atid, out_value, out_unit)) {
			TSMILPageMaker_UnlocateContentString(self);
			TSMILPageMaker_UnlocateItem(self, root_layout_pix);
			return slim_false;
		}
		TSMILPageMaker_UnlocateContentString(self);
		TSMILPageMaker_UnlocateItem(self, root_layout_pix);
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_RegionBoxLengthPercentToPx(TSMILPageMaker *self, slim_int in_atid, slim_int *inout_value, slim_int *inout_unit)
{
	slim_int root_value, root_unit;

	SLIM_ASSERT(isLengthAttributeID(in_atid) && *inout_unit == SLIM_STYLE_UNIT_PERCENT);

	if (in_atid == SLIM_TKID_SMILAT_width || in_atid == SLIM_TKID_SMILAT_height) {
		if (!TSMILPageMaker_PeekRootLayoutAttribute(self, in_atid, &root_value, &root_unit)) {
			return slim_false;
		}
	} else if (in_atid == SLIM_TKID_SMILAT_top) {
		if (!TSMILPageMaker_PeekRootLayoutAttribute(self, SLIM_TKID_SMILAT_height, &root_value, &root_unit)) {
			return slim_false;
		}
	} else if (in_atid == SLIM_TKID_SMILAT_left) {
		if (!TSMILPageMaker_PeekRootLayoutAttribute(self, SLIM_TKID_SMILAT_width, &root_value, &root_unit)) {
			return slim_false;
		}
	} else {
		SLIM_ASSERT(slim_false);
 		return slim_false;
	}
	*inout_value = (*inout_value * root_value) / 100;
	*inout_unit = root_unit;
	return slim_true;
}


static slim_bool
TSMILPageMaker_FormatRegionBoxOne(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TCSSRulePrecSelInfo *in_info, slim_int in_spec)
{
	slim_int value, unit;
	slim_char *contstr;

	contstr = TSMILPageMaker_LockContentString(self, 0);
	if (TSMILPageMaker_FindLengthAttr(self, in_box, contstr, in_atid, &value, &unit)) {
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			if (!TSMILPageMaker_RegionBoxLengthPercentToPx(self, in_atid, &value, &unit)) {
				/* go through */
			}
		}
		if (!TSMILPageMaker_SetLengthToRegionBox(self, in_pix, in_box, in_atid, in_info, in_spec, value, unit)) {
			TSMILPageMaker_UnlockContentString(self);
			return slim_false;
		}
	}
	TSMILPageMaker_UnlockContentString(self);
	return slim_true;
}


static slim_bool
TSMILPageMaker_FormatRegionBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TCSSRulePrecSelInfo *in_info, slim_int in_spec)
{
	if (!TSMILPageMaker_FormatRegionBoxOne(self, in_pix, in_box, SLIM_TKID_SMILAT_top, in_info, in_spec)) {
		return slim_false;
	}
	if (!TSMILPageMaker_FormatRegionBoxOne(self, in_pix, in_box, SLIM_TKID_SMILAT_left, in_info, in_spec)) {
		return slim_false;
	}
	if (!TSMILPageMaker_FormatRegionBoxOne(self, in_pix, in_box, SLIM_TKID_SMILAT_width, in_info, in_spec)) {
		return slim_false;
	}
	if (!TSMILPageMaker_FormatRegionBoxOne(self, in_pix, in_box, SLIM_TKID_SMILAT_height, in_info, in_spec)) {
		return slim_false;
	}
	return slim_true;
}

static slim_int
TSMILPageMaker_StyleBackgroundImage(TSMILPageMaker *self, slim_pix in_pix, TCSSRulePrecSelInfo *in_info)
{
	slim_int err;
	TPageDepot *depot;
	TStyleTuple style_img, style_rep;
	slim_int spec;

	depot = TSMILPageMaker_PageDepot(self);
	spec = SLIM_CSS_SPECIFICITY_NONE;
	CSSParser_SetTypeSpecificity(&spec, SLIM_CSS_STYLE_TYPE_AUTHOR);

	err = TSMILPageMaker_GetBGImageTuple(self, in_pix, &style_img);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOTFOUND)
			return SLIM_E_OK;
		else
			return err;
	}
	TCSSParser_AddRule(&depot->fCSSParser, slim_nil, in_info, SLIM_TOKEN_CSSP_background_image, &style_img, spec);
	TStyleTuple_Tidy(&style_img);


	err = TSMILPageMaker_GetBGRepeatTuple(self, in_pix, &style_rep);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOTFOUND)
			return SLIM_E_OK;
		else
			return err;
	}
	TCSSParser_AddRule(&depot->fCSSParser, slim_nil, in_info, SLIM_TOKEN_CSSP_background_repeat, &style_rep, spec);
	TStyleTuple_Tidy(&style_rep);

	return SLIM_E_OK;
}

slim_bool
TSMILPageMaker_RegisterRegionBoxDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int spec;
	TPageDepot *depot;
	TCSSRulePrecSelInfo info;
	TStyleTuple style;
	slim_bool is_bg;
	slim_int z, off, len;
	TColor color;
	slim_char *p;
	slim_split_ss ss;
	slim_bool inherit;
	
	is_bg = slim_false;
	color = SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR;
	p = TSMILPageMaker_LockContentString(self, 0);
	
	if(TSMILPageMaker_AttrValueToColor(self, in_box, p, SLIM_TKID_SMILAT_backgroundColor, &color, &inherit)
		|| TSMILPageMaker_AttrValueToColor(self, in_box, p, SLIM_TKID_SMILAT_background_color, &color, &inherit)){
		is_bg = slim_true;
	}
	depot = TSMILPageMaker_PageDepot(self);
	TCSSRulePrecSelInfo_Tidy(&info);
	
	info.fNextPrecSelInfo = slim_pix_nil;
	
	/* ugh! I don't know what I did! */
	spec = SLIM_CSS_SPECIFICITY_NONE;
	CSSParser_SetTypeSpecificity(&spec, SLIM_CSS_STYLE_TYPE_AUTHOR);

	if(TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_id, &off, &len) 
	   || TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_regionName, &off, &len)){
		info.fType = SLIM_CSS_PRECSEL_ATTR_EQUAL;
		ss.s = SLIM_T("region");
		ss.len = 6;
		if (!TCSSParser_NewSSProcessEscape(&depot->fCSSParser, &ss, &info.fVal.fAttr.fAttrStr)) {
			TSMILPageMaker_UnlockContentString(self);
			return slim_false;
		}
		ss.s = p+off;
		ss.len = len;
		if (!TCSSParser_NewSSProcessEscape(&depot->fCSSParser, &ss, &info.fVal.fAttr.fValStr)) {
			TSMILPageMaker_UnlockContentString(self);
			return slim_false;
		}
		/*		TCSSParser_AddRule(&depot->fCSSParser, slim_nil, &info, SLIM_TOKEN_CSSP_left, &style, spec);*/
	}else {
		/* ugh! I don't know what I did! */
		info.fType = SLIM_CSS_PRECSEL_NONE;
	}


	TSMILPageMaker_FormatRegionBox(self, in_pix, in_box, &info, spec);

	TStyleTuple_Tidy(&style);
	if(TSMILPageMaker_AttrValueToInt(self, in_box, p, SLIM_TKID_SMILAT_z_index, &z)){
		style.uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		style.uScalar.u.Integer = z;
		TCSSParser_AddRule(&depot->fCSSParser, slim_nil, &info, SLIM_TOKEN_CSSP_z_index, &style, spec);
	}

	TStyleTuple_Tidy(&style);
	style.uScalar.fType = SLIM_STYLE_TUPLE_ENUM;
	style.uScalar.fEnum = SLIM_STYLE_ENUM_ABSOLUTE;
	TCSSParser_AddRule(&depot->fCSSParser, slim_nil, &info, SLIM_TOKEN_CSSP_position, &style, spec);

	
	if(is_bg){
		TStyleTuple_Tidy(&style);
		if (inherit) {
			style.uScalar.fEnum = SLIM_STYLE_ENUM_INHERIT;
		} else {
			style.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		}
		style.uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
		style.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
		style.uScalar.u.Color = color;
		style.uScalar.fName = SLIM_STYLE_NAME_BACKGROUND_COLOR;
		style.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		TCSSParser_AddRule(&depot->fCSSParser, slim_nil, &info, SLIM_TOKEN_CSSP_background_color, &style, spec);
	}
	
	TSMILPageMaker_StyleBackgroundImage(self, in_pix, &info);
	
	TSMILPageMaker_UnlockContentString(self);
	return slim_true;
}


slim_bool
TSMILPageMaker_RegisterRegionBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	if (TSMILPageMaker_Class(self)->fRegisterRegionBoxProc)
		return TSMILPageMaker_Class(self)->fRegisterRegionBoxProc(self, in_pix, in_box);
	else
		return TSMILPageMaker_RegisterRegionBoxDefault(self, in_pix, in_box);
}


struct RegisterRootLayout_Arg{
	TSMILPageMaker *fMaker;
	slim_bool *fIsRootLayout;
};


static slim_int
Tree_Foreach_RegisterRootLayout(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	slim_bool ok;
	TSMILBox *box = (TSMILBox *)in_item;
	TSMILPageMaker *self = ((struct RegisterRootLayout_Arg *)in_arg)->fMaker;
	slim_bool *isRootLayout = ((struct RegisterRootLayout_Arg *)in_arg)->fIsRootLayout;

	if((TSMILBox_TypeID(box) == SLIM_OUTLINE_TYPEID_TEXT)){
		/* ugh! garbage! becuase of perser omission. */
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	SLIM_ASSERT(TSMILBox_IsSMILElem(box));
	if(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_root_layout){
		ok = TSMILPageMaker_TestSystemTestAttributes(self, in_pix);
		if (!ok)
			return SLIM_TREE_FOREACH_CONTINUE;
		if(!openRootLayout(self, in_pix, (TSMILBox *) in_item)){
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return SLIM_TREE_FOREACH_BREAK;
		}

		*isRootLayout = slim_true;
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}


static slim_bool
prepareRoot_NoRootLayout(TSMILPageMaker *self)
{
	slim_pix root_pix;
	root_pix = TSMILPageMaker_Root(self);
	if(!openRoot( self, root_pix, TSMILPageMaker_LockItem(self, root_pix))){
		TSMILPageMaker_UnlockItem(self, root_pix);
		return slim_false;
	}
	TSMILPageMaker_UnlockItem(self, root_pix);
	return slim_true;
}


static slim_bool
registerRootLayout(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_bool is_root_layout;
	struct RegisterRootLayout_Arg arg;
	
	arg.fMaker = self;
	arg.fIsRootLayout = &is_root_layout;

	is_root_layout = slim_false;
	TPageOutline_Foreach1(TSMILPageMaker_Outline(self), in_pix,
		Tree_Foreach_RegisterRootLayout, (slim_opaque)&arg, slim_nil);
	if(TSMILPageMaker_IsError(self))
		return slim_false;

	if(!is_root_layout){
		return prepareRoot_NoRootLayout(self);
	}
	
	return slim_true;

}


static slim_bool
prepareRoot(TSMILPageMaker *self, slim_pix in_pix)
{
	return registerRootLayout(self, in_pix);
}


static slim_int
Tree_Foreach_RegisterStyle(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	slim_bool ok;
	TSMILBox *box = (TSMILBox *)in_item;
	TSMILPageMaker *self = (TSMILPageMaker*) in_arg;
	
	if((TSMILBox_TypeID(box) == SLIM_OUTLINE_TYPEID_TEXT)){
		/* ugh! garbage! becuase of perser omission. */
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	
	SLIM_ASSERT(TSMILBox_IsSMILElem(box));
	
	if( TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_region){
		ok = TSMILPageMaker_TestSystemTestAttributes(self, in_pix);
		if (!ok)
			return SLIM_TREE_FOREACH_SKIP;
		if(!TSMILPageMaker_RegisterRegionBox(self, in_pix, box)){
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return SLIM_TREE_FOREACH_BREAK;
		}
		return SLIM_TREE_FOREACH_SKIP;
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}



static slim_bool
registerAllStyle(TSMILPageMaker* self, slim_pix in_pix)
{
	slim_int char_set;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);

	char_set = TPageOutline_ContentStringCharSet(TSMILPageMaker_Outline(self));
	depot->fCSSParser.fCharset = char_set;

	TPageOutline_Foreach1(TSMILPageMaker_Outline(self), in_pix,
		Tree_Foreach_RegisterStyle, (slim_opaque)self, slim_nil);
	if(TSMILPageMaker_IsError(self))
		return slim_false;
	
	return slim_true;
}


static slim_int
initLayout(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int err;

	err = TPageDepot_CheckPageStyle(TSMILPageMaker_PageDepot(self), in_box->uLayoutElement.fPageStyle);
	if (err != SLIM_E_OK)
		return SLIM_E_WOULDBLOCK;

	if(!prepareRoot(self, in_pix)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return SLIM_E_GENERIC;
	}

	if (typeIsTextCSS(self, in_box))
		return SLIM_E_OK;
	else if (registerAllStyle(self, in_pix))
		return SLIM_E_OK;
	else
		return SLIM_E_GENERIC;
}

/* TODO: rewirte by elem trait */
static slim_bool
TSMILBox_HasDuration(TSMILBox *item)
{
	if( !TSMILBox_IsSMILElem(item)){
		return slim_false;
	}
	switch(TSMILBox_SMIL_TKID(item)){
	case SLIM_TKID_SMILEL_par:
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
	case SLIM_TKID_SMILEL_seq:
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_ref:
	case SLIM_TKID_SMILEL_audio:
	case SLIM_TKID_SMILEL_body:		
	case SLIM_TKID_SMILEL_animate:
	case SLIM_TKID_SMILEL_animateColor:
	case SLIM_TKID_SMILEL_area:
	case SLIM_TKID_SMILEL_switch: /* pseudo */
		return slim_true;
	default:
		return slim_false;
	}
}


static void
TSMILBox_SetBeginFlag(TSMILBox *self, slim_int in_flag) {
	SLIM_ASSERT(in_flag & SLIM_SMILBOX_BEGIN_MASK);
    TSMILBox_ClearBeginFlag(self);
	TSMILBox_SetFlag(self, in_flag);
}


static void
TSMILBox_SetEndFlag(TSMILBox *self, slim_int in_flag) {
	SLIM_ASSERT(in_flag & SLIM_SMILBOX_END_MASK);
    TSMILBox_ClearEndFlag(self);
	TSMILBox_SetFlag(self, in_flag);
}


static void
TSMILBox_SetDurFlag(TSMILBox *self, slim_int in_flag) {
	SLIM_ASSERT(in_flag & SLIM_SMILBOX_DUR_MASK);
    TSMILBox_ClearDurFlag(self);
	TSMILBox_SetFlag(self, in_flag);
}


static void
TSMILBox_SetRepeatCountFlag(TSMILBox *self, slim_int in_flag) {
	SLIM_ASSERT(in_flag & SLIM_SMILBOX_REPEATCOUNT_MASK);
    TSMILBox_ClearRepeatCountFlag(self);
	TSMILBox_SetFlag(self, in_flag);
}


static void
TSMILBox_SetRepeatDurFlag(TSMILBox *self, slim_int in_flag) {
	SLIM_ASSERT(in_flag & SLIM_SMILBOX_REPEATDUR_MASK);
    TSMILBox_ClearRepeatDurFlag(self);
	TSMILBox_SetFlag(self, in_flag);
}


static slim_int
TSMILBox_Begin(TSMILBox *in_box)
{
	if (TSMILBox_IsBeginImplicit(in_box)) {
		return 0; /* we do not support excl yet */
	}

	if (TSMILBox_IsBeginDefinite(in_box)) {
		return in_box->uElement.fStaticBegin;
	}

	if (TSMILBox_IsBeginNeedResolved(in_box)) {
		if (TSMILBox_IsBeginResolved(in_box)) {
			return TSMILBox_ResolvedBeginTickCount(in_box) - TSMILBox_BaseTickCount(in_box);
		} else {
			return SLIM_INT_MAX;
		}
	}

	SLIM_ASSERT(TSMILBox_IsBeginIndefinite(in_box));

	return SLIM_INT_MAX;
}


static slim_bool
TSMILBox_IsImplicitDurationResolved(TSMILBox *self)
{
	return TSMILBox_IsDurResolved(self);
}

/* http://www.w3.org/TR/smil20/smil-timing.html#Timing-DefiningSimpleDur */
slim_int
TSMILBox_SimpleDur(TSMILBox *in_box)
{
	if (TSMILBox_IsDurImplicit(in_box) &&
		TSMILBox_IsRepeatCountImplicit(in_box) &&
		TSMILBox_IsRepeatDurImplicit(in_box) &&
		!TSMILBox_IsEndImplicit(in_box)) {
		return SLIM_INT_MAX;
	}

	if (TSMILBox_IsDurImplicit(in_box)) {
		if (TSMILBox_IsImplicitDurationResolved(in_box)) {
			return TSMILBox_ResolvedDur(in_box);
		} else {
			return TSMILBox_ElementDefaultDur(in_box);
		}
	}

	if (TSMILBox_IsDurIndefinite(in_box)) {
		return SLIM_INT_MAX;
	}

	SLIM_ASSERT(TSMILBox_IsDurDefinite(in_box));

	return in_box->uElement.fStaticDur;
}


static void
TSMILPageMaker_InitRepeat(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_fixed_point res;

	TSMILBox_SetRepeatCountFlag(in_box, SLIM_SMILBOX_REPEATCOUNT_IMPLICIT);
	TSMILBox_SetRepeatDurFlag(in_box, SLIM_SMILBOX_REPEATDUR_IMPLICIT);
	in_box->uElement.fRepeatIteration = 0;
	if(TSMILPageMaker_PeekRepeatCountX(self, in_box, &res)){
		if (res == SLIM_INT_MAX) {
			TSMILBox_SetRepeatCountFlag(in_box, SLIM_SMILBOX_REPEATCOUNT_INDEFINITE);
		} else if (res == 0) {
			TSMILBox_SetRepeatCountFlag(in_box, SLIM_SMILBOX_REPEATCOUNT_IMPLICIT);
		} else {
			TSMILBox_SetRepeatCountFlag(in_box, SLIM_SMILBOX_REPEATCOUNT_DEFINITE);
		}
	}
	if(TSMILPageMaker_PeekRepeatDurX(self, in_box, &res)){
		if (res == SLIM_INT_MAX) {
			TSMILBox_SetRepeatDurFlag(in_box, SLIM_SMILBOX_REPEATDUR_INDEFINITE);
			TSMILBox_SetStaticRepeatDur(in_box, SLIM_INT_MAX);
		} else {
			TSMILBox_SetRepeatDurFlag(in_box, SLIM_SMILBOX_REPEATDUR_DEFINITE);
			TSMILBox_SetStaticRepeatDur(in_box, res);
		}
	}
}


static slim_int
TSMILPageMaker_DecideAutoFillBehavior(TSMILPageMaker *self, TSMILBox *in_box)
{
	if (TSMILBox_IsDurImplicit(in_box) && TSMILBox_IsEndImplicit(in_box) && TSMILBox_IsRepeatCountImplicit(in_box) && TSMILBox_IsRepeatDurImplicit(in_box)) {
		return SLIM_E_SMIL_FILL_FREEZE;
	}

	return SLIM_E_SMIL_FILL_REMOVE;
}


static slim_int
TSMILPageMaker_DecideDefaultFillBehavior(TSMILPageMaker *self, TSMILBox *in_box)
{
	return TSMILPageMaker_DecideAutoFillBehavior(self, in_box);
}


static slim_int
TSMILPageMaker_PeekFill(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_char *contstr;
	slim_int off, len;
	slim_int res;

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_fill, &off, &len)) {
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		if (slim_ss_streq_ss(contstr + off, len, SLIM_T("remove"), 6)) {
			res = SLIM_E_SMIL_FILL_REMOVE;
		} else if (slim_ss_streq_ss(contstr + off, len, SLIM_T("freeze"), 6)) {
			res = SLIM_E_SMIL_FILL_FREEZE;
		} else if (slim_ss_streq_ss(contstr + off, len, SLIM_T("auto"), 4)) {
			res = TSMILPageMaker_DecideAutoFillBehavior(self, in_box);
		} else {
			res = TSMILPageMaker_DecideDefaultFillBehavior(self, in_box);
		}
		TSMILPageMaker_UnlocateContentString(self);
		return res;
	}
	
	return TSMILPageMaker_DecideDefaultFillBehavior(self, in_box);
}


static void
TSMILBox_ResetTimingValues(TSMILBox *self)
{
	if (TSMILBox_IsBeginNeedResolved(self)) {
		TSMILBox_ClearBeginResolved(self);
		TSMILBox_ResolvedBeginTickCount(self) = 0;
	}
	if (TSMILBox_IsEndNeedResolved(self)) {
		TSMILBox_ClearEndResolved(self);
		TSMILBox_ResolvedEndTickCount(self) = 0;
	}
	if (TSMILBox_IsDurImplicit(self)) {
		TSMILBox_ClearDurResolved(self);
		TSMILBox_ResolvedDur(self) = SLIM_INT_MAX;
	}
	if (TSMILBox_IsRepeatCountDefinite(self)) {
		TSMILBox_RestRepeatCount(self) = 0;
	}
	self->uElement.fRepeatIteration = 0;
	TSMILBox_ClearPADExpired(self);
	TSMILBox_ClearStaticEndExpired(self);

	TSMILBox_BaseTickCount(self) = 0;
	TSMILBox_ClearBaseTickResolved(self);
}


static void
TSMILBox_ResetStaticTimingValue(TSMILBox *self)
{
	TSMILBox_SetStaticBegin(self, 0);
	TSMILBox_SetStaticDur(self, SLIM_INT_MAX);
	TSMILBox_SetStaticEnd(self, SLIM_INT_MAX);
	TSMILBox_SetStaticRepeatDur(self, 0);

	TSMILBox_SetBeginFlag(self, SLIM_SMILBOX_BEGIN_IMPLICIT);
	TSMILBox_SetEndFlag(self, SLIM_SMILBOX_END_IMPLICIT);
	TSMILBox_SetDurFlag(self, SLIM_SMILBOX_DUR_IMPLICIT);
	TSMILBox_SetRepeatDurFlag(self, SLIM_SMILBOX_REPEATDUR_IMPLICIT);
	TSMILBox_SetRepeatCountFlag(self, SLIM_SMILBOX_REPEATCOUNT_IMPLICIT);
}


static void
TSMILBox_ClearAllTimerPix(TSMILBox *self)
{
	TSMILBox_SetMinTimerPix(self, slim_pix_nil);
	TSMILBox_SetMaxTimerPix(self, slim_pix_nil);
	TSMILBox_SetDurTimerPix(self, slim_pix_nil);
	TSMILBox_SetRepeatDurTimerPix(self, slim_pix_nil);
}


void
TSMILBox_Tidy(TSMILBox *self)
{
	TSMILBox_SetFlag(self, SLIM_FLAG_NONE);

	TSMILBox_ResetStaticTimingValue(self);
	TSMILBox_ClearAllTimerPix(self);
	TSMILBox_ResetTimingValues(self);

	TSMILBox_SetReady(self);
	TSMILBox_Appearance(self) = SLIM_E_SMIL_APPEARANCE_NONE;

	if (TSMILBox_IsMedia(self)) {
		self->uMediaElement.fBase.fEditorElement = slim_pix_nil;
	}
}


/* ugh! different from W3C's definition */
static void
TSMILPageMaker_ReviseAnimateDur(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int dur;

	SLIM_ASSERT(TSMILBox_IsAnimate(in_box));

	dur = TSMILPageMaker_AnimateDefaultDur(self);
	if (dur != SLIM_INT_MAX && dur > 0) {
		if (TSMILBox_IsDurImplicit(in_box)) {
			SLIM_ASSERT(!TSMILBox_IsDurResolved(in_box));
			TSMILBox_ResolvedDur(in_box) = dur;
			TSMILBox_SetStaticDur(in_box, dur);
			TSMILBox_SetDurResolved(in_box);
			TSMILBox_SetDurFlag(in_box, SLIM_SMILBOX_DUR_DEFINITE);
		}
	}
}


static slim_bool
TSMILPageMaker_AppendMediaParam(TSMILPageMaker *self, TSMILBox *in_media_box, TSMILBox *in_param_box)
{
	slim_pix param_pix;
	slim_offlen name, value;
	TSMILMediaParam *param;
	slim_bool ok;

	SLIM_ASSERT(TSMILBox_IsMedia(in_media_box));
	SLIM_ASSERT(TSMILBox_IsParam(in_param_box));

	if (!in_media_box->uMediaElement.fParamList) {
		in_media_box->uMediaElement.fParamList = TSMILPageMaker_NewItem(self, 1);
		if (!in_media_box->uMediaElement.fParamList)
			return slim_false;
	}

	param_pix = TSMILPageMaker_NewItem(self, sizeof(TSMILMediaParam));
	if (!param_pix)
		return slim_false;

	ok = TSMILPageMaker_FindAttribute(self, in_param_box, SLIM_TKID_SMILAT_name, &name.off, &name.len);
	if (!ok) {
		name.off = 0;
		name.len = 0;
	}
	ok = TSMILPageMaker_FindAttribute(self, in_param_box, SLIM_TKID_SMILAT_value, &value.off, &value.len);
	if (!ok) {
		value.off = 0;
		value.len = 0;
	}

	param = TSMILPageMaker_LockItem(self, param_pix);
	param->fName.off = name.off;
	param->fName.len = name.len;
	param->fValue.off = value.off;
	param->fValue.len = value.len;
	TSMILPageMaker_UnlockItem(self, param_pix);

	TSMILPageMaker_ChainChildLast(self, in_media_box->uMediaElement.fParamList, param_pix);

	return slim_true;
}

static slim_pix
TSMILPageMaker_NewMediaInfo(TSMILPageMaker *self, TSMILBox_MediaElement *in_box)
{
	slim_pix info_pix;
	slim_char *cont_str;
	slim_int off, len;
	TSMILMediaInfo *info;
	slim_int type;
	TURLString src_url;
	TString alt_ts;

	info_pix = TSMILPageMaker_ZeroNewItem(self, sizeof(TSMILMediaInfo));
	if (slim_pix_nil == info_pix)
		return slim_pix_nil;

	switch (TSMILBox_SMIL_TKID(in_box)) {
	case SLIM_TKID_SMILEL_img:
		type = SLIM_SMIL_MEDIA_TYPE_IMAGE;
		break;
	case SLIM_TKID_SMILEL_animation:
		type = SLIM_SMIL_MEDIA_TYPE_ANIMATION;
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		type = SLIM_SMIL_MEDIA_TYPE_TEXT;
		break;
	case SLIM_TKID_SMILEL_video:
		type = SLIM_SMIL_MEDIA_TYPE_VIDEO;
		break;
	case SLIM_TKID_SMILEL_audio:
		type = SLIM_SMIL_MEDIA_TYPE_AUDIO;
		break;
	case SLIM_TKID_SMILEL_ref:
		type = SLIM_SMIL_MEDIA_TYPE_UNKNOWN;
		break;
	default:
		SLIM_ASSERT(slim_false);
		type = SLIM_SMIL_MEDIA_TYPE_UNKNOWN;
	}

	cont_str = TSMILPageMaker_LockContentString(self, 0);

	src_url = slim_nil;
	alt_ts = slim_nil;
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &off, &len)) {
		src_url = URLString_NewSS(cont_str + off, len);
		if (!src_url) {
			TSMILPageMaker_UnlockContentString(self);
			goto error_exit;
		}
	}

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_alt, &off, &len)) {
		alt_ts = String_NewSS(cont_str + off, len);
		if (!alt_ts) {
			TSMILPageMaker_UnlockContentString(self);
			goto error_exit;
		}
	}

	/* TODO: support other attributes */

	info = TSMILPageMaker_LocateItem(self, info_pix);
	info->fType = type;
	info->fState = SLIM_SMIL_MEDIA_STATE_READY;
	info->fSrc = src_url;
	info->fAlt = alt_ts;
	info->fLongdesc = slim_nil;  /* TODO: impl */
	info->fAbstract = slim_nil;  /* TODO: impl */
	info->fAuthor = slim_nil;    /* TODO: impl */
	info->fCopyright = slim_nil; /* TODO: impl */
	TSMILPageMaker_UnlocateItem(self, info_pix);
	TSMILPageMaker_UnlockContentString(self);

	return info_pix;

 error_exit:
	if (src_url)
		TURLString_Delete(src_url);
	if (alt_ts)
		TString_Delete(alt_ts);
	/* TODO: other attributes */
	return slim_pix_nil;
}

void
TSMILPageMaker_DeleteMediaInfo(TSMILPageMaker *self, TSMILBox_MediaElement *in_box)
{
	TSMILMediaInfo *info;

	if (slim_pix_nil == in_box->fMediaInfoPix)
		return;

	info = TSMILPageMaker_LocateItem(self, in_box->fMediaInfoPix);
	if (info->fSrc)
		TURLString_Delete(info->fSrc);
	if (info->fAlt)
		TString_Delete(info->fAlt);
	if (info->fLongdesc)
		TString_Delete(info->fLongdesc);
	if (info->fAbstract)
		TString_Delete(info->fAbstract);
	if (info->fAuthor)
		TString_Delete(info->fAuthor);
	if (info->fCopyright)
		TString_Delete(info->fCopyright);
	/* TODO: support other attributes */
	TSMILPageMaker_UnlocateItem(self, in_box->fMediaInfoPix);
	TSMILPageMaker_RemoveItem(self, in_box->fMediaInfoPix);
	in_box->fMediaInfoPix = slim_pix_nil;
}

static TString TSMILPageMaker_MakeEmbedMIMETypeStr(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box);

static slim_bool
TSMILPageMaker_InitEmbedNode(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	TString type_str;
	slim_pix class_pix;
	slim_split_ss type_ss, src_ss;
	slim_char *contstr;
	slim_int src_off, src_len;

	type_str = TSMILPageMaker_MakeEmbedMIMETypeStr(self, in_box_pix, in_box);
	if (type_str) {
		type_ss.s = TString_Lock(type_str);
		type_ss.len = TString_Length(type_str);
	} else {
		type_ss.s = slim_nil;
		type_ss.len = 0;
	}

	contstr = TSMILPageMaker_LockContentString(self, 0);
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &src_off, &src_len)) {
		src_ss.s = contstr + src_off;
		src_ss.len = src_len;
	} else {
		src_ss.s = slim_nil;
		src_ss.len = 0;
	}
	class_pix = TNSPlugin_FindClass(TSMILPageMaker_NSPlugin(self), &type_ss, slim_nil, &src_ss, slim_nil);
	TSMILPageMaker_UnlockContentString(self);
	if (type_str) {
		TString_Unlock(type_str);
		TString_Delete(type_str);
	}

	if (slim_pix_nil == class_pix)
		return slim_false;
	
	if (TNSPlugin_IsUncertainClass(TSMILPageMaker_NSPlugin(self), class_pix))
		return slim_false;

	return slim_true;
}

static slim_int
TSMILPageMaker_ReadEndSync(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int err;
	slim_int off, len;
	slim_char *s;

	SLIM_ASSERT(SLIM_TKID_SMILEL_par == TSMILBox_SMIL_TKID(in_box) || SLIM_TKID_SMILEL_excl == TSMILBox_SMIL_TKID(in_box) || TSMILBox_IsMedia(in_box));

	if (!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_endsync, &off, &len))
		return SLIM_E_NOTFOUND;

	s = TSMILPageMaker_LockContentString(self, off);

	if (slim_ss_streq_ss(s, len, SLIM_T("first"), 5)) {
		TSMILBox_EndSync(in_box) = SLIM_E_SMIL_ENDSYNC_FIRST;
		err = SLIM_E_OK;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("last"), 4)) {
		TSMILBox_EndSync(in_box) = SLIM_E_SMIL_ENDSYNC_LAST;
		err = SLIM_E_OK;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("all"), 3)) {
		/* not supported, ignore */
		err = SLIM_E_NOTFOUND;
	} else {
		err = SLIM_E_INVAL;
	}

	TSMILPageMaker_UnlockContentString(self);

	return err;
}

static slim_int
Tree_Foreach_NodeInitialize( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TSMILBox *box = (TSMILBox *)item;
	TSMILPageMaker *self = (TSMILPageMaker *)in_arg;
	slim_int err;
	slim_bool ref_checker;

	if(!TOutlineItem_IsSMILElement(item))
		return SLIM_TREE_FOREACH_CONTINUE;

	if (TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_smil)
		return SLIM_TREE_FOREACH_CONTINUE; /* ignore test attributes */

	TSMILBox_Tidy(box);
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_body){
		TSMILBox_SetWaitActive((TSMILBox*)item); /* body is top element. always wait active. */
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_layout){
		err = initLayout(self, in_pix, (TSMILBox*)item);
		if(err == SLIM_E_NOMEM){
			TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
			return SLIM_TREE_FOREACH_BREAK;
		}else if(err == SLIM_E_GENERIC){
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return SLIM_TREE_FOREACH_BREAK;
		}else	if(err == SLIM_E_WOULDBLOCK){
			TSMILPageMaker_SetContinue(self);
			return SLIM_TREE_FOREACH_BREAK;
		}
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_transition){
		if(!TSMILPageMaker_InitTransition(self, box, in_pix)){
			/* ignore transition */
			return SLIM_TREE_FOREACH_CONTINUE;
		}
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_animate || TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_animateColor){
		if(!TSMILPageMaker_InitAnimate(self, in_pix, box)){
			return SLIM_TREE_FOREACH_CONTINUE;
		}
	}

	ref_checker = TSMILBox_IsRef(box);
	if (ref_checker) {
		TSMILBox_SetMediaToken(box);
	}
	if (TSMILBox_HasDuration(box)) {
		TSMILPageMaker_InitRepeat(self, in_pix, box);
		if(!TSMILPageMaker_EvalTimingValue(self, box, in_pix)){
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			if (ref_checker) {
				TSMILBox_SetRefToken(box);
			}
			return SLIM_TREE_FOREACH_BREAK;
		}
		TSMILBox_Fill(box) = TSMILPageMaker_PeekFill(self, box);
		if (TSMILBox_IsAnimate(box)) {
			TSMILPageMaker_ReviseAnimateDur(self, box); /* ugh! */
		}
	}

	if (TSMILBox_IsMedia(box)) {
		slim_pix media_info_pix;
		box->uMediaElement.fCorruptImagePix = slim_pix_nil;
		media_info_pix = TSMILPageMaker_NewMediaInfo(self, &box->uMediaElement);
		if (slim_pix_nil == media_info_pix) {
			if (ref_checker) {
				TSMILBox_SetRefToken(box);
			}
			return SLIM_TREE_FOREACH_BREAK;
		}
		box->uMediaElement.fMediaInfoPix = media_info_pix;
		box->uMediaElement.fNamedMapPix = slim_pix_nil;
		if (TSMILBox_IsEmbed(box)) {
			if (!TSMILPageMaker_InitEmbedNode(self, in_pix, box))
				TSMILBox_SetPluginFound(box, slim_false);
			else
				TSMILBox_SetPluginFound(box, slim_true);
		}
	}

	if (SLIM_TKID_SMILEL_par == TSMILBox_SMIL_TKID(box) || SLIM_TKID_SMILEL_excl == TSMILBox_SMIL_TKID(box) || TSMILBox_IsMedia(box)) {
		err = TSMILPageMaker_ReadEndSync(self, box);
		if (SLIM_E_OK != err) {
			/* ignore error, set default */
			TSMILBox_EndSync(box) = SLIM_E_SMIL_ENDSYNC_LAST;
		}
	}

	if (TSMILBox_IsParam(box)) {
		slim_pix parent_pix;
		TSMILBox *parent_box;
		parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
		if (parent_pix) {
			parent_box = TSMILPageMaker_LockItem(self, parent_pix);
			if (TSMILBox_IsMedia(parent_box)) {
				if (!TSMILPageMaker_AppendMediaParam(self, parent_box, box)) {
					TSMILPageMaker_UnlockItem(self, parent_pix);
					if (ref_checker) {
						TSMILBox_SetRefToken(box);
					}
					return SLIM_TREE_FOREACH_BREAK;
				}

			}
			TSMILPageMaker_UnlockItem(self, parent_pix);
		}
	}

	if (ref_checker) {
		TSMILBox_SetRefToken(box);
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}


static slim_int
TSMILPageMaker_NodeInitialize(TSMILPageMaker *self)
{
	TPageOutline_Foreach1(TSMILPageMaker_Outline(self), slim_pix_nil,
		Tree_Foreach_NodeInitialize, (slim_opaque)self,
		slim_nil);
	
	if(TSMILPageMaker_IsError(self)){
		return SLIM_POLL_ERROR;
	}
	
	if(TSMILPageMaker_IsContinue(self)){
		self->fState = SLIM_SMILPMAKER_STATE_NODE_INITIALIZE;
		return SLIM_POLL_CONTINUE;
	}
	
	self->fState = SLIM_SMILPMAKER_STATE_RENDER;
	return SLIM_POLL_CONTINUE;
}

static slim_int
Tree_Foreach_NodeFinalize(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TSMILBox *box = (TSMILBox *)item;
	TSMILPageMaker *self = (TSMILPageMaker *)in_arg;

	if(!TOutlineItem_IsSMILElement(item))
		return SLIM_TREE_FOREACH_CONTINUE;

	if (TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_smil)
		return SLIM_TREE_FOREACH_CONTINUE; /* ignore test attributes */

	if (TSMILBox_IsMedia(box)) {
		if (box->uMediaElement.fParamList) {
			TSMILPageMaker_RemoveItem(self, box->uMediaElement.fParamList);
			box->uMediaElement.fParamList = slim_pix_nil;
		}

		if (box->uMediaElement.fMediaInfoPix) {
			TSMILPageMaker_DeleteMediaInfo(self, &box->uMediaElement);
		}
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}

static void
TSMILPageMaker_NodeFinalize(TSMILPageMaker *self)
{
	TPageOutline_Foreach1(TSMILPageMaker_Outline(self), slim_pix_nil,
		Tree_Foreach_NodeFinalize, (slim_opaque)self,
		slim_nil);
}

static slim_bool
TSMILPageMaker_CloseRoot(TSMILPageMaker *self)
{
	TPageEditor *editor;
	slim_pix pix, root_pix;
	TSMILBox *root_box;
	slim_bool ok;

	editor = TSMILPageMaker_Editor(self);

	root_pix = TSMILPageMaker_Root(self);
	root_box = TSMILPageMaker_LockItem(self, root_pix);

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	pix = root_box->uRoot.fEditorRootLayoutPix;
	if (pix != slim_pix_nil) {
		ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, pix);
		if(!ok)
			goto exit;
	}
	pix = root_box->uRoot.fBase.fEditorElement;
	if (pix == slim_pix_nil) {
		ok = slim_false;
		goto exit;
	}
	ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, pix);

exit:
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;

	TSMILPageMaker_UnlockItem(self, root_pix);
	if(!ok)
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
	return ok;

}


static void
TSMILPageMaker_DeleteUselessImgIncl(TSMILPageMaker *self)
{
	TArrayVisit visit;
	slim_int i;
	slim_pix *pix, incl_pix;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	TPageInclusion_Image *image_incl;
	slim_int flag;

	if (TSpecFastArray_Length(&self->fDeletedPageImageList) <= 0) {
		return;
	}

	TSpecFastArray_BeginVisit(&self->fDeletedPageImageList, 0, &visit);
	for (i = 0; i < TSpecFastArray_Length(&self->fDeletedPageImageList); i++) {
		pix = TSpecFastArray_VisitAt(&self->fDeletedPageImageList, i, &visit);
		if (*pix == slim_pix_nil)
			continue;
		incl_pix = TPageDepot_ParentItem(depot, *pix);
		if (incl_pix) {
			image_incl = TPageDepot_LocateItem(depot, incl_pix);
			flag = image_incl->fFlag;
			TPageDepot_UnlocateItem(depot, incl_pix);
			if (flag & (SLIM_IMAGEINC_NOTFOUND | SLIM_IMAGEINC_NOTIMAGE | SLIM_IMAGEINC_CORRUPT_IMAGE)) {
				/* do nothing */
			} else {
				if (!TPageDepot_HasValidChild(depot, incl_pix)) {
					TPageDepot_ResetImageInclusion(depot, incl_pix);
				}
			}
		}
	}
	TSpecFastArray_EndVisit(&self->fDeletedPageImageList, &visit);
	TSpecFastArray_MakeEmpty(&self->fDeletedPageImageList);
}


static slim_bool
TSMILPageMaker_ChainRemovingParPix(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_int index;

	index = TSpecFastArray_Append(&self->fRemovingParList, &in_pix);
	if (index < 0) {
		return slim_false;
	}
	return slim_true;
}


static void
TSMILPageMaker_CheckRemovingParList(TSMILPageMaker *self)
{
	slim_bool ok;
	TArrayVisit visit;
	slim_int i;
	slim_pix *pix;
	TSMILBox *box;
	slim_bool need_remove_children;

	if (TSpecFastArray_Length(&self->fRemovingParList) <= 0) {
		return;
	}

	TSpecFastArray_BeginVisit(&self->fRemovingParList, 0, &visit);
	for (i = 0; i < TSpecFastArray_Length(&self->fRemovingParList); i++) {
		pix = TSpecFastArray_VisitAt(&self->fRemovingParList, i, &visit);

		box = TSMILPageMaker_LockItem(self, *pix);
		SLIM_ASSERT(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_par);
		ok = slim_true;
		if (SLIM_E_SMIL_ENDSYNC_FIRST == TSMILBox_EndSync(box)) {
			if (SLIM_E_SMIL_FILL_FREEZE == TSMILBox_Fill(box)) {
				need_remove_children = slim_false;
			} else {
				SLIM_ASSERT(SLIM_E_SMIL_FILL_REMOVE == TSMILBox_Fill(box));
				need_remove_children = slim_true;
			}
			ok = TSMILPageMaker_StopChildren(self, *pix, need_remove_children, slim_true);
			if (!ok) {
				TSMILPageMaker_UnlockItem(self, *pix);
				TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
				break;
			}
		}
		if (!TSMILPageMaker_HasActiveChild(self, *pix, box)) {
			TSMILPageMaker_HandleNotifyEndToPar(self, *pix);
		}
		TSMILPageMaker_UnlockItem(self, *pix);
	}
	TSpecFastArray_EndVisit(&self->fRemovingParList, &visit);
	TSpecFastArray_MakeEmpty(&self->fRemovingParList);
}

slim_int
TSMILPageMaker_GetDocTickCount(TSMILPageMaker *self)
{
	if (TSMILPageMaker_IsPaused(self)) {
		return self->fSuspendedTime - self->fSuspendedDur;
	} else {
		return slimGetTickCount() - self->fSuspendedDur;
	}
}

/********************
* Inherited member *
********************/
static slim_bool TSMILPageMaker_RestoreCore(TSMILPageMaker *self);
static slim_bool TSMILPageMaker_ChangePlayNodeGeneral(TSMILPageMaker *self);

slim_int
TSMILPageMaker_Progress(TPageMaker *base)
{
	TSMILPageMaker *self = (TSMILPageMaker *)base;
	slim_int start, poll, max_stay_time;	

	if(self->fContinueOne){
		self->fContinueOne = slim_false;
		self->fFlag |= SLIM_POLL_DONEBIT;
		TSMILPageMaker_FormatAllIfNecessory(self);
		TSMILPageMaker_CheckRemovingParList(self);
		TSMILPageMaker_DeleteUselessImgIncl(self);
		return SLIM_POLL_CONTINUE;
	}

	if (self->fFlag & SLIM_POLL_DONEBIT) {
		/* TODO: rewrite progress structure */
		poll = TSMILPageMaker_PageMakeProgress(self);

		TSMILPageMaker_FormatAllIfNecessory(self);
		TSMILPageMaker_CheckRemovingParList(self);
		TSMILPageMaker_DeleteUselessImgIncl(self);

		return poll;
	}

	max_stay_time = TPageMaker_Browser(self)->fPref.fPageMakerMaxStayTime;
	start = slimGetTickCount();
	poll = SLIM_POLL_ERROR;
	do {
		switch(self->fState){
		case SLIM_SMILPMAKER_STATE_WAIT_DOCTREE:
			if (!TSMILPageMaker_IsDoctreeReady(self))
				return SLIM_POLL_CONTINUE;
			poll = SLIM_POLL_CONTINUE;
			self->fState = SLIM_SMILPMAKER_STATE_INCLUDE_MEDIA;
			break;
		case SLIM_SMILPMAKER_STATE_INCLUDE_MEDIA:
			poll = TSMILPageMaker_IncludeMedia(self);
			SLIM_ASSERT(poll == SLIM_POLL_CONTINUE);
			self->fState = SLIM_SMILPMAKER_STATE_WAIT_MEDIA_LOAD;
			break;
		case SLIM_SMILPMAKER_STATE_WAIT_MEDIA_LOAD:
			if(TSMILPageMaker_WaitMediaLoad(self)){
				poll = SLIM_POLL_CONTINUE;
			}else {
				return SLIM_POLL_SLEEP;/* get out this loop once. */
			}
			break;
		case SLIM_SMILPMAKER_STATE_NODE_INITIALIZE:
			poll = TSMILPageMaker_NodeInitialize(self);
			break;
		case SLIM_SMILPMAKER_STATE_RENDER:
			self->fState = SLIM_SMILPMAKER_STATE_DONE;
			return SLIM_POLL_CONTINUE; /* we need depot progress after register timer */
			break;
		case SLIM_SMILPMAKER_STATE_DONE:
			{
				TEditorFormatState format_state;
				TSMILPageMaker_CloseRoot(self);
				if (TSMILPageMaker_CTRLAction(self) != SLIM_SMILPMAKER_CONTROL_NONE) {
					TSMILPageMaker_Class(self)->fImmediate = slim_true;
					if (!TSMILPageMaker_ChangePlayNodeGeneral(self)) {
						self->fFlag |= SLIM_SMILMAKER_ERROR_GENERIC;
					}
				} else {
					poll = TSMILPageMaker_NotifyBaseTimeToBody(self);
					if (poll == SLIM_POLL_ERROR) {
						return SLIM_POLL_ERROR;
					}
				}
				format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
				TPageEditor_FormatAll(self->fBase.fPageEditor, &format_state);
				TPageEditor_NotifyAppendFinished(self->fBase.fPageEditor);
				self->fFlag |= SLIM_POLL_DONEBIT;
				return SLIM_POLL_DONE;
			}
		case SLIM_SMILPMAKER_STATE_ERROR:
			self->fFlag |= SLIM_SMILMAKER_ERROR_GENERIC;
			return SLIM_POLL_ERROR;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		if(poll != SLIM_POLL_CONTINUE)
			return poll;
	} while (max_stay_time < 0 ? slim_true : (slimGetTickCount() - start) < max_stay_time);
	return SLIM_POLL_CONTINUE;
}

static slim_int
SMILPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	TSMILElementInfo *element_info;
	
	switch (in_outline_item_type){
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		element_info = TOutlineNameID_ToSMILElementInfo(in_nameid);
		switch (element_info->fBase.fID){
		case SLIM_TKID_SMILEL_layout:
			return sizeof( TSMILBox_LayoutElement );
		case SLIM_TKID_SMILEL_region:
			return sizeof( TSMILBox_RegionElement );
		case SLIM_TKID_SMILEL_img:
			return sizeof( TSMILBox_ImageElement );
		case SLIM_TKID_SMILEL_animation:
			return sizeof(TSMILBox_AnimationElement);
		case SLIM_TKID_SMILEL_text:
		case SLIM_TKID_SMILEL_textstream:
			return sizeof( TSMILBox_TextElement );
		case SLIM_TKID_SMILEL_ref:
			return sizeof( TSMILBox_RefElement );
		case SLIM_TKID_SMILEL_video:
		case SLIM_TKID_SMILEL_audio:
			return sizeof( TSMILBox_EmbedElement );
		case SLIM_TKID_SMILEL_transition:
			return sizeof( TSMILBox_TransitionElement);
		case SLIM_TKID_SMILEL_animate:
		case SLIM_TKID_SMILEL_animateColor:
			return sizeof( TSMILBox_AnimateElement);
		}
		/* lazy */
		return sizeof( TSMILBox_Element );
	case SLIM_OUTLINE_TYPEID_ROOT:
		/* ugh! if mutltiple markup language support, fix here! */
		return sizeof( TSMILBox_Root );
	default:
		return in_default_size;
	}
}

static slim_bool
SMILPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	TBrowserPane *pane = in_netdoc->fNetDocChain->fPane;
	TPageDepot *depot;

	pane->fFocusedEventTarget = slim_pix_nil;
	pane->fLastFocusedEventTarget = slim_pix_nil;
	pane->fPageLayout.fTrackingFocusTarget = slim_pix_nil;
	TBrowserPane_PendingScrollAndFocus(pane, -1, -1, -1);
	TBrowserPane_TrackingTarget(pane, -1, -1, -1);
	TPageLayout_ResetDelayedScroll(&pane->fPageLayout);
	depot = TBrowserPane_PageDepot(pane);
	depot->fFlag |= SLIM_DEPOT_NO_BUILTINIMAGE_LOADING;
	return TPageMaker_Start((TPageMaker *)&pane->fPageMakerStore, &TBrowserPane_Browser(pane)->fSMILPageMakerClass.fBase, in_netdoc, pane);
}



static slim_pix
TPageDepot_NewNullPageImage(TPageDepot *self)
{
	slim_pix page_image_pix;
	TPageImageElem *page_imageelem;

	page_image_pix = TPageDepot_NewItem(self, sizeof(TPageImageElem));
	if(!page_image_pix)
		return slim_pix_nil;

	page_imageelem = TPageDepot_LocateItem(self, page_image_pix);
	page_imageelem->fBase.fPageImageType = SLIM_PAGEIMAGE_NORMAL;
	page_imageelem->fBase.fPageImageFlag = SLIM_FLAG_NONE;
	page_imageelem->fBase.fImageElement = slim_pix_nil;
	page_imageelem->fBase.fImage = slim_nil;
	page_imageelem->fOutlinePix = slim_pix_nil;
	TPageDepot_UnlocateItem(self, page_image_pix);

	return page_image_pix;
}

static slim_pix
TPageDepot_NewNullPageIncl(TPageDepot *self)
{
	slim_pix image_incl_pix, page_image_pix;
	TPageInclusion_Image *image_incl;

	page_image_pix = TPageDepot_NewNullPageImage(self);
	if(!page_image_pix)
		return slim_pix_nil;

	image_incl_pix = TPageDepot_NewItem(self, sizeof(TPageInclusion_Image));
	if(!image_incl_pix){
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}
	TPageDepot_ChainChildLast(self, image_incl_pix, page_image_pix);

	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	slim_memset(image_incl, 0, sizeof(TPageInclusion_Image));
	image_incl->fBase.fOriginalType = SLIM_PAGEINCL_TYPE_IMAGE;
	image_incl->fBase.fInclusionType = SLIM_PAGEINCL_TYPE_IMAGE;
	image_incl->fState = SLIM_IMAGEINC_DORMANT;
	image_incl->fFlag |= SLIM_IMAGEINC_SIZEAVAIL;
	image_incl->fWidth = 0;
	image_incl->fHeight = 0;
	TPageDepot_UnlocateItem(self, image_incl_pix);
	return image_incl_pix;
}


static slim_bool
TSMILPageMaker_Start(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	slim_pix pix;
	TSMILPageMaker *self = (TSMILPageMaker *)in_self;
	TSMILPageMaker_CTRLClearAction(self);	
	self->fFlag = SLIM_FLAG_NONE;
	self->fState = SLIM_SMILPMAKER_STATE_WAIT_DOCTREE;
	self->fLastActivatedPix = slim_pix_nil;
	self->fActivePluginRoot = slim_pix_nil;
	self->fActiveTransitions = slim_pix_nil;
	self->fPluginPollingTimerPix = slim_pix_nil;
	self->fActiveAnimations = slim_pix_nil;
	self->fTimerRoot = slim_pix_nil;
	self->fDepotTimerPix = slim_pix_nil;
	self->fMinTimerCount = 0;
	self->fContinueOne = slim_false;
	self->fLastDocumentHeight = 0;
	if (!TSpecFastArray_Initialize(&self->fDeletedPageImageList, sizeof(slim_pix))) {
		return slim_false;
	}
	if (!TSpecFastArray_Initialize(&self->fRemovingParList, sizeof(slim_pix))) {
		return slim_false;
	}
	TRect_SetXYWH(&self->fRootLayout, 0, 0, -1, -1);

	pix = TPageDepot_NewNullPageIncl(TSMILPageMaker_PageDepot(self));
	if(!pix)
		return slim_false;

	self->fNullPageImage = TPageDepot_FirstChild(TSMILPageMaker_PageDepot(self), pix);
	if(!TTimingValueDB_Initialize(TSMILPageMaker_TimingValueDB(self), self))
		return slim_false;

	if (!TSMILTestValueDB_Initialize(&self->fTestValueDB))
		return slim_false;

	if (!TSMILPMakeCmdQueue_Initialize(&self->fPMakeCmdQueue))
		return slim_false;

	self->fSuspendedTime = 0;
	self->fSuspendedDur = 0;

	TSMILPageMaker_ClearNoDrawArea(self);

	return slim_true;
}

static void
TSMILPageMaker_Abort(TPageMaker *in_self)
{
	TSMILPageMaker *self = (TSMILPageMaker *)in_self;
	self->fFlag |= SLIM_POLL_DONEBIT;
}


static void
TSMILPageMaker_Tidy(TPageMaker *self, slim_int in_reason)
{
	TSMILPageMaker *smil_pmaker = (TSMILPageMaker *)self;

	TSMILPageMaker_FinalizeAllActiveTransitions(smil_pmaker);
	TTimingValueDB_Finalize(TSMILPageMaker_TimingValueDB(smil_pmaker));
	/*	TPageEditor_NotifyAppendFinished(TPageMaker_PageEditor(self));*/

	TSpecFastArray_Finalize(&smil_pmaker->fDeletedPageImageList);
	TSpecFastArray_Finalize(&smil_pmaker->fRemovingParList);
	TSMILPageMaker_NodeFinalize(smil_pmaker);
	TSMILTestValueDB_Finalize(&smil_pmaker->fTestValueDB);
	TSMILPMakeCmdQueue_Finalize(&smil_pmaker->fPMakeCmdQueue);
}

static slim_int
TSMILPageMaker_RegisterStyle(TPageMaker *self, slim_pix in_pix,
							 slim_pix in_page_style_pix, slim_int in_dir)
{
	TPageOutline *outline;
	TOutlineItem_Text *text;
	slim_pix text_pix;
	slim_char *s;
	slim_int err = SLIM_E_NOTFOUND;

	if (in_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	outline = TPageMaker_PageOutline(self);
	text_pix = TPageOutline_FirstChild(outline, in_pix);
	if (text_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	text = TPageOutline_LockItem(outline, text_pix);
	if (text->fType->fID == SLIM_OUTLINE_TYPEID_TEXT) {
		s = TPageOutline_LockContentString(outline, text->fOffset);
		err = TPageDepot_ParseCSSText(TPageMaker_PageDepot(self),
			in_page_style_pix, s, text->fLength,
			TPageOutline_ContentStringCharSet(outline), in_dir);
		TPageOutline_UnlockContentString(outline);
	}
	TPageOutline_UnlockItem(outline, text_pix);
	return err;
}

/* API */

void
SMILPageMaker_InitNetDocProcessor( TNetDocProcessorClass *procclass )
{
	procclass->fStartProc = SMILPageMaker_NotifyStart;
	procclass->fItemSizeProc = SMILPageMaker_ItemSize;
}

void
TSMILPageMaker_ClearNoDrawArea(TSMILPageMaker *self)
{
	TRect_SetXYWH(&(self->fNoDrawArea), -1, -1, -1, -1);
}

void
TSMILPageMaker_SetNoDrawArea(TSMILPageMaker *self, TRect *in_rect)
{
	TSMILPageMaker_PluginSetValueAll(self, NPNVNF3_SMIL_NODRAWAREA, in_rect);

	if (!in_rect) {
		TSMILPageMaker_ClearNoDrawArea(self);
	} else {
		TRect_SetRect(&(self->fNoDrawArea), in_rect);
	}
}

slim_bool
TSMILPageMaker_HasNoDrawArea(TSMILPageMaker *self)
{
	if ((self->fNoDrawArea.fX < 0) || (self->fNoDrawArea.fY < 0) ||
		(self->fNoDrawArea.fWidth < 0) || (self->fNoDrawArea.fHeight < 0)) {
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_PlayRefDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	SLIM_DP(("ref is not supported"));
	return slim_true;
}


void
SMILPageMaker_Initialize(TSMILPageMakerClass *in_class )
{
	PageMaker_Initialize(&in_class->fBase);
	in_class->fBase.fPageMakerType = SLIM_PAGEMAKER_SMIL;
	in_class->fBase.fStartProc = TSMILPageMaker_Start;
	in_class->fBase.fTidyProc = TSMILPageMaker_Tidy;
	in_class->fBase.fProgressProc = TSMILPageMaker_Progress;
	in_class->fBase.fAbortProc = TSMILPageMaker_Abort;
	in_class->fBase.fNotifyChangeContentProc = slim_nil;
	in_class->fBase.fRegisterStyleProc = TSMILPageMaker_RegisterStyle;
	in_class->fAppendMediaProc = TSMILPageMaker_AppendMediaElementDefault;
	in_class->fPlayTextProc = TSMILPageMaker_PlayTextDefault;
	in_class->fPlayAudioProc = TSMILPageMaker_PlayAudioDefault;
	in_class->fPlayRefProc = TSMILPageMaker_PlayRefDefault;
	in_class->fDefaultStyleProc = TSMILPageMaker_DefaultStyleDefault;
	in_class->fAttrStyleProc = TSMILPageMaker_AttrStyleDefault;
	in_class->fRegisterRegionBoxProc = TSMILPageMaker_RegisterRegionBoxDefault;
	in_class->fSetSoundLevelProc = TSMILPageMaker_PluginSetSoundLevelDefault;
	in_class->fSoundVolume = 0;
	in_class->fControl.fAction = SLIM_SMILPMAKER_CONTROL_NONE;
	in_class->fImmediate = slim_false;

	in_class->fPluginNoIncl = slim_false;
	in_class->fExpireTimerMaxStay = 50;
	in_class->fAnimateDefaultDur = SLIM_INT_MAX;
	in_class->fMaxTextSize = 512;
	in_class->fEnableLineFeed = slim_false;
	in_class->fEnableTextAnchorStyle = slim_false;

	in_class->fHandleContentDoneProc = slim_nil;
	in_class->fNotifyChangeScrollInfoProc = slim_nil;
	in_class->fNotifyBeginTopLevelElemProc = slim_nil;
	in_class->fAWSDumpScreenToPixelMapProc = slim_nil;
	in_class->fAWSDrawTextToPixelMapProc = slim_nil;

	SMILPageMaker_TransitionInitialize(in_class);
}

/* SMIL Method, may not be page maker. */
static slim_bool
parseValue_EvalNumSS(slim_char *in_s, slim_int in_len, slim_int *out_val)
{
	slim_int val;
	
	if(slim_ss_streq_ss(in_s, in_len, SLIM_T("indefinite"), 10)) {
		*out_val = SLIM_INT_MAX;
		return slim_true;
	} else {
		if (slim_ss_clock_value(in_s, in_len, &val)) {
			*out_val = val;
			return slim_true;
		}
	}
	return slim_false;
}

static slim_bool
parseValue_Continue(slim_split_ss in_ss)
{
	if(in_ss.len <= 0){
		return slim_false;
	}
	return slim_true;
}

enum{
	PARSE_LEX_NUM,
	PARSE_LEX_STRING,
	PARSE_LEX_DOT,
	PARSE_LEX_SEMICOLON,
	PARSE_LEX_PLUS,
	PARSE_LEX_MINUS,
	PARSE_LEX_SHARP,
	PARSE_LEX_ASTERISK,
	PARSE_LEX_ACCESSKEY,
	PARSE_LEX_INDEFINITE,
	PARSE_LEX_PARENTHESIS_OPEN,
	PARSE_LEX_PARENTHESIS_CLOSE,
	PARSE_LEX_ID,
	PARSE_LEX_ERROR,
	PARSE_LEX_NOTYPE
};


static slim_bool
slim_splbefore_span_num(slim_split_ss *inout_ss)
{
	slim_split_ss ss[2];
	slim_bool res;
	res = slim_splbefore_span_ctype_proc(inout_ss, slim_isdigit);

	if(inout_ss[0].len >0 && *inout_ss[0].s == SLIM_C(':')){
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		SLIM_SPLIT_SS_SET(ss[0], inout_ss[0].s, inout_ss[0].len);
		slim_splbefore_span_ctype_proc(ss, slim_isdigit);
		inout_ss[1].len = inout_ss[1].len + ss[1].len + 1;
		inout_ss[0] = ss[0];

		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		SLIM_SPLIT_SS_SET(ss[0], inout_ss[0].s, inout_ss[0].len);
		slim_splbefore_span_ctype_proc(ss, slim_isdigit);
		inout_ss[1].len = inout_ss[1].len + ss[1].len + 1;
		inout_ss[0] = ss[0];
	}

	if(inout_ss[0].len >0 && *inout_ss[0].s == SLIM_C('.')){
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		SLIM_SPLIT_SS_SET(ss[0], inout_ss[0].s, inout_ss[0].len);
		slim_splbefore_span_ctype_proc(ss, slim_isdigit);
		inout_ss[1].len = inout_ss[1].len + ss[1].len + 1;
		inout_ss[0] = ss[0];
	}

	if(!res)
		return slim_false;

	if(inout_ss[0].len >0 && (*inout_ss[0].s == SLIM_C('s') || *inout_ss[0].s == SLIM_C('h'))  ){
		inout_ss[1].len++;
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	}else if(inout_ss[0].len >= 2 && slim_ss_streq_ss(inout_ss[0].s, 2, SLIM_T("ms"), 2)){
		inout_ss[1].len++;
		inout_ss[1].len++;
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	}else if(inout_ss[0].len >= 3 && slim_ss_streq_ss(inout_ss[0].s, 3, SLIM_T("min"), 3)){
		inout_ss[1].len++;
		inout_ss[1].len++;
		inout_ss[1].len++;
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	}
	return res;
}


static slim_bool
slim_is_attribute_string_delim(TI18NChar *in_char)
{
	if (in_char->fBytes > 1)
		return slim_false;

	return (slim_iscss_sel_delim(in_char->fChar[0]) || in_char->fChar[0] == SLIM_C('(') || in_char->fChar[0] == SLIM_C(')') || in_char->fChar[0] == ' ' || in_char->fChar[0] == '+' || in_char->fChar[0] == '-');
}


static slim_int
lexValue(slim_split_ss *inout_ss, slim_int in_chset)
{
	slim_char *head;

	slim_ss_zapwhite(&inout_ss[0].s, &inout_ss[0].len);

	if (inout_ss[0].len >= 9) {
		if (slim_ss_streq_ss(inout_ss[0].s, 9, SLIM_T("accesskey"), 9)) {
			if (inout_ss[0].len > 10) { /* ugh! dirty! */
				if (inout_ss[0].s[9] == SLIM_C('(')) {
					inout_ss[1].s = inout_ss[0].s;
					inout_ss[1].len = 9;
					inout_ss[0].s = inout_ss[0].s + 9;
					inout_ss[0].len = inout_ss[0].len - 9;
					return PARSE_LEX_ACCESSKEY;
				}
			}
		}
	}

	if (inout_ss[0].len >= 2) {
		if (slim_ss_streq_ss(inout_ss[0].s, 2, SLIM_T("id"), 2)) {
			if (inout_ss[0].len > 3) { /* ugh! dirty! */
				if (inout_ss[0].s[2] == SLIM_C('(')) {
					inout_ss[1].s = inout_ss[0].s;
					inout_ss[1].len = 2;
					inout_ss[0].s = inout_ss[0].s + 2;
					inout_ss[0].len = inout_ss[0].len - 2;
					return PARSE_LEX_ID;
				}
			}
		}
	}

	if(slim_isdigit(*inout_ss[0].s)){
		slim_splbefore_span_num(inout_ss);
		return PARSE_LEX_NUM;
	}

	head = inout_ss[0].s;
	if(*head == SLIM_C('#') || *head == SLIM_C('*')) {
		inout_ss[0].s++;
		inout_ss[0].len--;
		inout_ss[1].s  = head;
		inout_ss[1].len = 1;
		if (*head == SLIM_C('#')) {
			return PARSE_LEX_SHARP;
		} else if (*head == SLIM_C('*')) {
			return PARSE_LEX_ASTERISK;
		}
	}

	if(*head == SLIM_C('.') || *head == SLIM_C('+') || *head == SLIM_C('-') || *head == SLIM_C(';') || *head == SLIM_C('(') || *head == SLIM_C(')')){
		inout_ss[0].s++;
		inout_ss[0].len--;
		inout_ss[1].s  = head;
		inout_ss[1].len = 1; /* ugh! */
		if(*head == SLIM_C('.')){
			return PARSE_LEX_DOT;
		}else if(*head == SLIM_C('+')){
			return PARSE_LEX_PLUS;
		}else if(*head == SLIM_C('-')){
			return PARSE_LEX_MINUS;
		}else if (*head == SLIM_C(';')) {
			return PARSE_LEX_SEMICOLON;
		} else if (*head == SLIM_C('(')) {
			return PARSE_LEX_PARENTHESIS_OPEN;
		} else if (*head == SLIM_C(')')) {
			return PARSE_LEX_PARENTHESIS_CLOSE;
		} else {
			SLIM_ASSERT(slim_false);
		}
	}

	if (inout_ss[0].len == 10) {
		if (slim_ss_streq_ss(inout_ss[0].s, 10, SLIM_T("indefinite"), 10)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = 10;
			inout_ss[0].s = inout_ss[0].s + 10;
			inout_ss[0].len = inout_ss[0].len - 10;
			return PARSE_LEX_INDEFINITE;
		}
	}

	if(inout_ss[0].len == 0)
		return PARSE_LEX_ERROR;
	slim_i18n_splbefore_delim_ctype(inout_ss, in_chset, slim_is_attribute_string_delim);
	return PARSE_LEX_STRING;
}


#define COPY_TWO_SS(ss1, ss2)  (ss1)[0] = (ss2)[0]; (ss1)[1] = (ss2)[1];
#define SAVE_SS(ss1, ss2) COPY_TWO_SS(ss1, ss2)
#define RESTORE_SS(ss2, ss1) COPY_TWO_SS(ss1, ss2)

#define HAVE_INT 1
#define HAVE_TARGET 2
#define HAVE_EVENT 4
#define HAVE_ACCESSKEY 8
#define HAVE_INDEFINITE 16

#define HaveInt(self) ((self)->fFlag & HAVE_INT)
#define HaveTarget(self) ((self)->fFlag & HAVE_TARGET)
#define HaveEvent(self) ((self)->fFlag & HAVE_EVENT)
#define HaveAccesskey(self) ((self)->fFlag & HAVE_ACCESSKEY)
#define HaveIndefinite(self) ((self)->fFlag & HAVE_INDEFINITE)
#define HaveNothing(self) ((self)->fFlag == 0)

#define IsInt(self) ((HaveInt(self)) && !(HaveTarget(self)))

#define TValueTree_Initialize(self) TTree_Initialize(self)
#define TValueTree_Finalize(self) TTree_Finalize(self)
#define TValueTree_NewItem(self, size) TTree_ZeroNewItem((self), (size))
#define TValueTree_LockItem(self, pix) TTree_LockItem((self), (pix))
#define TValueTree_LocateItem(self, pix) TTree_LocateItem((self), (pix))
#define TValueTree_UnlockItem(self, pix) TTree_UnlockItem((self), (pix))
#define TValueTree_UnlocateItem(self, pix) TTree_UnlocateItem((self), (pix))
#define TValueTree_RemoveItem(self, pix) TTree_Remove((self), (pix))
#define TValueTree_SetRoot(self, pix) TTree_SetRoot((self), (pix))
#define TValueTree_ChainChildLast(self, parent, pix) (TTree_ChainChildLast((self), (parent), (pix)))
#define TValueTree_ChainChildBefore(self, parent, before, pix) ((TTree_ChainChildBefore((self), (parent), (before), (pix))))
#define TValueTree_Root(self) TTree_Root(self)
#define TValueTree_Next(self, pix) TTree_Next((self), (pix))
#define TValueTree_FirstChild(self, pix) TTree_FirstChild((self), (pix))

#define TTimingValueDB_PageMaker(self) ((self)->fMaker)
#define TTimingValueDB_LockContent(self) (TSMILPageMaker_LockContentString(TTimingValueDB_PageMaker(self), 0))
#define TTimingValueDB_UnlockContent(self) (TSMILPageMaker_UnlockContentString(TTimingValueDB_PageMaker(self)))
#define TTimingValueDB_NewItem(self, size) (TValueTree_NewItem(&(self)->fTree, (size)))
#define TTimingValueDB_LockItem(self, pix) (TValueTree_LockItem(&(self)->fTree, (pix)))
#define TTimingValueDB_LocateItem(self, pix) (TValueTree_LocateItem(&(self)->fTree, (pix)))
#define TTimingValueDB_UnlockItem(self, pix) (TValueTree_UnlockItem(&(self)->fTree, (pix)))
#define TTimingValueDB_UnlocateItem(self, pix) (TValueTree_UnlocateItem(&(self)->fTree, (pix)))
#define TTimingValueDB_RemoveItem(self, pix) (TValueTree_RemoveItem(&(self)->fTree, (pix)))
#define TTimingValueDB_SetRoot(self, pix) (TValueTree_SetRoot(&(self)->fTree, (pix)))
#define TTimingValueDB_AddPixToCol(self, pix) (TValueTree_ChainChildLast(&(self)->fTree, (TValueTree_Root(&(self)->fTree)), (pix)))
#define TTimingValueDB_ChainPixToCol(self, parent, pix) (TValueTree_ChainChildLast(&(self)->fTree, (parent), (pix)))
#define TTimingValueDB_Find(self, ss, out_hash) ((slim_pix)THash_Find1(&(self)->fHash, (slim_opaque)(ss), (out_hash)))
#define TTimingValueDB_Insert(self, pix, locked, in_hash) (THash_Insert1(&(self)->fHash, (slim_opaque)(pix),(void*)(locked) ,(in_hash)))
#define TTimingValueDB_Next(self, pix) (TValueTree_Next(&(self)->fTree, (pix)))
#define TTimingValueDB_FirstChild(self, pix) (TValueTree_FirstChild(&(self)->fTree, (pix)))

static slim_bool
SMILPageMaker_IsAcceptableEvent(slim_char *in_s, slim_int in_len)
{
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("activateEvent"), 13) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("focusInEvent"), 12) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("focusOutEvent"), 13) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("begin"), 5) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("end"), 3) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("beginEvent"), 10) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("endEvent"), 8) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("repeat"), 6)) {
		return slim_true;
	}
	return slim_false;
}


static slim_bool
TTimingParseCtx_ParseString(TTimingParseCtx *self, slim_split_ss *inout_ss, slim_split_ss *in_may_target)
{
	slim_int type;
	slim_int chset;

	chset = TTimingParseCtx_CharSet(self);
	type = lexValue(inout_ss, chset);
	if(type != PARSE_LEX_DOT){
		if (!SMILPageMaker_IsAcceptableEvent(in_may_target->s, in_may_target->len) &&
			!slim_ss_streq_ss(in_may_target->s, in_may_target->len, SLIM_T("indefinite"), 10)) {
			return slim_false;
		}
		self->fEvent = *in_may_target;
		self->fFlag |= HAVE_EVENT;
		return slim_true;
	}

	self->fTarget = *in_may_target;
	self->fFlag |= HAVE_TARGET;
	type = lexValue(inout_ss, chset);
	if(type != PARSE_LEX_STRING){
		return slim_false;
	}
	if (!SMILPageMaker_IsAcceptableEvent(inout_ss[1].s, inout_ss[1].len)) {
		return slim_false;
	}
	self->fEvent = inout_ss[1];
	self->fFlag |= HAVE_EVENT;
	return slim_true;
}


static slim_bool
TTimingParseCtx_ParseAccesskeyChar(TTimingParseCtx *self, slim_split_ss *inout_ss)
{
	slim_int type;
	slim_split_ss accesskey_ss;
	slim_int chset;

	chset = TTimingParseCtx_CharSet(self);
	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_PARENTHESIS_OPEN) {
		return slim_false;
	}

	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_STRING && type != PARSE_LEX_NUM &&
		type != PARSE_LEX_SHARP && type != PARSE_LEX_ASTERISK) {
		return slim_false;
	}

	accesskey_ss = inout_ss[1];
	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_PARENTHESIS_CLOSE) {
		return slim_false;
	} else {
		self->fAccesskey = TSMILPageMaker_ValidateAccessKey(self->fMaker, accesskey_ss.s, accesskey_ss.len);
		self->fFlag |= HAVE_ACCESSKEY;
		self->fFlag &= ~HAVE_INT;
		self->fInt = 0;
	}
	return slim_true;
}


static slim_bool
TTimingParseCtx_ParseAccesskeyValue(TTimingParseCtx *self, slim_split_ss *inout_ss)
{
	if (!TTimingParseCtx_ParseAccesskeyChar(self, inout_ss)) {
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TTimingParseCtx_ParseIDValueOffset(TTimingParseCtx *self, slim_split_ss *inout_ss, slim_int *out_offset)
{
	slim_int type;
	slim_int clock_value = 0;
	slim_int chset;

	chset = TTimingParseCtx_CharSet(self);
	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_PARENTHESIS_OPEN) {
		*out_offset = 0;
		return slim_true;
	}

	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_NUM) {
		return slim_false;
	}
	if (!slim_ss_timing_value(inout_ss[1].s, inout_ss[1].len, &clock_value)) {
		return slim_false;
	}

	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_PARENTHESIS_CLOSE) {
		return slim_false;
	}

	*out_offset = clock_value;
	return slim_true;
}

static slim_bool
TTimingParseCtx_ParseIDValueTarget(TTimingParseCtx *self, slim_split_ss *inout_ss, slim_split_ss *out_target)
{
	slim_int type;
	slim_split_ss target_ss;
	slim_int chset;

	chset = TTimingParseCtx_CharSet(self);
	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_PARENTHESIS_OPEN) {
		return slim_false;
	}

	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_STRING) {
		return slim_false;
	}
	target_ss = inout_ss[1];

	type = lexValue(inout_ss, chset);
	if (type != PARSE_LEX_PARENTHESIS_CLOSE) {
		return slim_false;
	}

	*out_target = target_ss;
	return slim_true;
}


static slim_bool
TTimingParseCtx_ParseIDValue(TTimingParseCtx *self, slim_split_ss *inout_ss)
{
	slim_split_ss target;
	slim_split_ss event;
	slim_int clock_value = 0;
	if (!TTimingParseCtx_ParseIDValueTarget(self, inout_ss, &target)) {
		return slim_false;
	}
	SLIM_SPLIT_SS_SET(event, SLIM_T("beginEvent"), 10);
	self->fTarget = target;
	self->fFlag |= HAVE_TARGET;
	self->fEvent = event;
	self->fFlag |= HAVE_EVENT;

	if (!TTimingParseCtx_ParseIDValueOffset(self, inout_ss, &clock_value)) {
		return slim_false;
	}
	self->fInt = clock_value;
	self->fFlag |= HAVE_INT;

	return slim_true;
}



#define IS_OPERATOR(type)  (((type) == PARSE_LEX_PLUS) || ((type) == PARSE_LEX_MINUS))

static slim_bool
is_valid(slim_int in_type, slim_int in_prev_type)
{
	if(in_type == PARSE_LEX_ERROR ||
	   in_prev_type == PARSE_LEX_ERROR)
		return slim_false;

	if(in_prev_type == PARSE_LEX_NOTYPE)
		return slim_true;

	if((in_prev_type == PARSE_LEX_NUM) && IS_OPERATOR(in_type))
		return slim_true;

	if((in_prev_type == PARSE_LEX_STRING) && IS_OPERATOR(in_type))
		return slim_true;

	if((IS_OPERATOR(in_prev_type)) && ((in_type == PARSE_LEX_NUM) || (in_type == PARSE_LEX_STRING)))
		return slim_true;

	if((in_prev_type == PARSE_LEX_ACCESSKEY) && IS_OPERATOR(in_type))
		return slim_true;

	if (in_prev_type == PARSE_LEX_INDEFINITE)
		return slim_false;

	if (in_prev_type == PARSE_LEX_STRING && in_type == PARSE_LEX_PARENTHESIS_OPEN)
		return slim_true;

	if (in_prev_type == PARSE_LEX_PARENTHESIS_CLOSE && (in_type == PARSE_LEX_PLUS || in_type == PARSE_LEX_MINUS))
		return slim_true;

	return slim_false;
	
}


static slim_bool
TTimingParseCtx_ParseOne(TTimingParseCtx *self, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	slim_int type, prev_type;
	slim_split_ss may_target_ss;
	slim_int chset;

	chset = TTimingParseCtx_CharSet(self);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	prev_type = PARSE_LEX_NOTYPE;

	/* ugh! stay time! */
	while(parseValue_Continue(ss[0])){
		type = lexValue(ss, chset);
		if(!is_valid(type, prev_type)){
			return slim_false;
		}
		switch(type){
			case PARSE_LEX_NUM:
				if(!parseValue_EvalNumSS(ss[1].s, ss[1].len, &self->fInt))
					return slim_false;
				self->fFlag |= HAVE_INT;
				break;
			case PARSE_LEX_STRING:
				may_target_ss = ss[1];
				if(!TTimingParseCtx_ParseString(self, ss, &may_target_ss)){
					return slim_false;
				}
				break;
			case PARSE_LEX_PLUS:
			case PARSE_LEX_MINUS:
#if 0
				if(HaveNothing(self)){
					return slim_false;
				}
				/* ugh! you must do validation */
#endif
				break;
			case PARSE_LEX_ACCESSKEY:
				if (!TTimingParseCtx_ParseAccesskeyValue(self, ss)) {
					return slim_false;
				}
				break;
			case PARSE_LEX_INDEFINITE:
				self->fInt = SLIM_INT_MAX;
				self->fFlag |= HAVE_INDEFINITE;
				break;
			case PARSE_LEX_ID:
				if (!TTimingParseCtx_ParseIDValue(self, ss)) {
					return slim_false;
				}
				break;
			case PARSE_LEX_PARENTHESIS_OPEN:
				if (!slim_splboth_char(ss, SLIM_C(')')))
					return slim_false;
				self->fRepeatIteration = slim_www_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
				ss[1].s = slim_nil;
				ss[1].len = 0;
				type = PARSE_LEX_PARENTHESIS_CLOSE;
				break;
			default:
				SLIM_ASSERT(slim_false);
				return slim_false;
				break;
		}
		prev_type = type;
	}
	return (self->fFlag != 0);
}


/*
	Almost the same as TPageDepot_HandleObserveState_Prepare
*/
static slim_bool
TPageDepot_SMILHandleObserveState_Prepare(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
										  TRect *out_bound_rect, slim_int *out_pseudo, slim_bool *out_update_now,
										  slim_int in_event_type)
{
	TPageEventTarget *event_target;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TEditorItem *box;
	TRect r;
	slim_int flag = SLIM_FLAG_NONE;
	slim_pix pix, box_pix;
	slim_bool is_block, replace_style;

	editor = TPageDepot_PageEditor(self);
	/* Ugh!: nf3-7252, event target should be block size when "a {display:block}" is specified */
	element = TPageEditor_LocateItem(editor, in_target->fEditorElement);
	box_pix = element->fBox;
	TPageEditor_UnlocateItem(editor, in_target->fEditorElement);
	is_block = slim_false;
	if (box_pix){
		box = TPageEditor_LocateItem(editor, box_pix);
		if (box->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK)
			is_block = slim_true;
		TPageEditor_UnlocateItem(editor, box_pix);
	}
	TPageDepot_SyncEventTargetRectOne(self, in_target_pix);
	if (is_block) {
		TPageEditor_ElementRectForInval(editor, in_target->fEditorElement, out_bound_rect);
		out_bound_rect->fX += editor->fPageLayout->fDisplayLeft;
		out_bound_rect->fY += editor->fPageLayout->fDisplayTop;
		if (TPageDepot_EventTargetBoundRect(self, in_target, &r)) {
			TRect_UnionRect(out_bound_rect, &r, out_bound_rect);
		}
	} else {
		if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FIXED_POSITION) {
			TPageEditor_CollectElementRect(editor,
				in_target->fEditorElement, out_bound_rect, slim_nil, slim_nil, slim_nil,
				(in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INCLUDESELF) != 0);
		} else if (TPageDepot_EventTargetBoundRect(self, in_target, &r)) {
			TRect_SetRect(out_bound_rect, &r);
		} else {
			TRect_SetXYWH(out_bound_rect, 0, 0, 0, 0);
		}
	}

	if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_MAPANCHOR) {
		/* get area's rect */
		/* Ugh!: waste! */
		pix = TPageDepot_FirstChild(self, self->fEventTargetList);
		while (pix){
			event_target = TPageDepot_LocateItem(self, pix);
			if ((event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE)
				&& event_target->fEditorElement == in_target->fEditorElement
				&& TPageDepot_EventTargetBoundRect(self, event_target, &r)) {
				/* for the case more than two images share one map */
				TRect_UnionRect(out_bound_rect, &r, out_bound_rect);
			}
			TPageDepot_UnlocateItem(self, pix);
			pix = TPageDepot_NextItem(self, pix);
		}
	}
	switch (in_event_type){
	case SLIM_PAGEEVENT_TYPEID_MOUSEOVER:
		flag = in_target->fEventTargetFlag | SLIM_PAGEEVENT_TARGET_HOVER;
		*out_update_now = slim_true;
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEOUT:
		flag = in_target->fEventTargetFlag & ~SLIM_PAGEEVENT_TARGET_HOVER;
		*out_update_now = slim_true;
		break;
	case SLIM_PAGEEVENT_TYPEID_FOCUS:
		flag = in_target->fEventTargetFlag | SLIM_PAGEEVENT_TARGET_FOCUS;
		*out_update_now = TPageDepot_FocusTargetInvalRect(self, in_target_pix, (TPageFocusTarget *)in_target, out_bound_rect);
		break;
	case SLIM_PAGEEVENT_TYPEID_BLUR:
		flag = in_target->fEventTargetFlag & ~SLIM_PAGEEVENT_TARGET_FOCUS;
		flag &= ~SLIM_PAGEEVENT_TARGET_ACTIVE;
		*out_update_now = TPageDepot_FocusTargetInvalRect(self, in_target_pix, (TPageFocusTarget *)in_target, out_bound_rect);
		break;
	case SLIM_PAGEEVENT_TYPEID_ACTIVATE:
		flag = in_target->fEventTargetFlag | SLIM_PAGEEVENT_TARGET_ACTIVE;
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

	return slim_true;
}


static void
TPageDepot_SMILHandleEvent_AdjustFocusRect(TPageDepot *self, TPageEventTarget *in_target, TRect *inout_rect)
{
	slim_int bw;
	slim_pix paragraph_item_pix;
	TPageEditor *editor = TPageDepot_PageEditor(self);
	slim_int id;

	paragraph_item_pix = embedElementToParagraphItemPix(editor, in_target->fEditorElement);
	if (paragraph_item_pix) {
		id = TPageEditor_GetElementID(editor, paragraph_item_pix);

		if (id == SLIM_EDITOR_TYPEID_EMBED) {
			bw = self->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN];
			TRect_Inset(inout_rect, -bw, -bw);
		}
	}
}


static void
TPageDepot_SMILHandleEvent_ObserveState(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target,
										slim_pix in_listener_pix, TPageEventListener_SMILObserveState *in_listener,
										TPageEvent *in_event)
{
	slim_int decor, dir;
	TElementStyle empty_style, style, style2;
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	slim_pix element_pix, outline_pix;
	TPageEditor *editor;
	TPageOutlineTraverse trav;
	TPageOutline *outline;
	TRect r;
	slim_bool update_now;
	slim_int pseudo;

	style_class = &self->fElementStyleClass;
	editor = TPageDepot_PageEditor(self);
	outline = TPageDepot_PageOutline(self);
	style2 = in_listener->fStyle;
	outline_pix = in_target->fCommon.fOutlinePix;
	dir = SLIM_DOWN;
	TPageOutlineTraverse_Initialize(&trav, in_target->fCommon.fOutlinePix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, outline, &outline_pix, &dir);
	outline_pix = in_target->fCommon.fOutlinePix;
	element_pix = in_target->fEditorElement;
	update_now = slim_false;

	{
		TEditorItem_Element *element;
		element = TPageEditor_LockItem(editor, element_pix);
		style2 = element->fElementStyle;
		TPageEditor_UnlockItem(editor, element_pix);
	}

	if(!TPageDepot_SMILHandleObserveState_Prepare(self, in_target_pix, in_target,
		&r, &pseudo, &update_now, in_event->u.Object.fEventType->fID))
		return;


	while (element_pix) {
		if(dir == SLIM_DOWN){
			TElementStyle_Initialize(&empty_style, style_class);
			TElementStyle_Initialize(&style, style_class);
			if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_ANON)){
				TElementStyle_Tidy(&empty_style, style_class);
				TElementStyle_Tidy(&style, style_class);
				return;
			}
			ElementStyle_Init_AddStyle(&style_init, &style2);
			if (ElementStyle_EndInit(&style_init)) {
				decor = SLIM_STYLE_TEXTDECOR_FOCUSED | SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED;
				if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS) {
					if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_ANON))
						goto exit;	
					ElementStyle_Init_SetBitFlag(&style_init, SLIM_STYLE_NAME_X_TEXT_STATE, SLIM_FLAG_NONE, decor);
					if (!ElementStyle_EndInit(&style_init)) {
						goto exit;
					}
				}else {
					if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_ANON))
						goto exit;	
					ElementStyle_Init_ClearBitFlag(&style_init, SLIM_STYLE_NAME_X_TEXT_STATE, SLIM_FLAG_NONE, decor);
					if (!ElementStyle_EndInit(&style_init)) {
						goto exit;
					}
				}
				TPageDepot_HandleObserveState_ReplaceStyle(self, outline_pix, element_pix, &style, slim_nil, slim_false);
			}
		exit:
			TElementStyle_Tidy(&empty_style, style_class);
			TElementStyle_Tidy(&style, style_class);
		}
	next:
		TPageOutlineTraverse_Next(&trav, outline, &outline_pix, &dir);
		if (TPageOutlineTraverse_Visited(&trav, in_target->fCommon.fOutlinePix, SLIM_UP))
			break;
		if (TPageOutline_ItemTypeID(outline, outline_pix) != SLIM_OUTLINE_TYPEID_ELEMENT)
			goto next;
		break;
	}
	if (update_now) {
		TPageDepot_SMILHandleEvent_AdjustFocusRect(self, in_target, &r);
		TRect_Offset(&r, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
		TBrowserPane_AWSInvalRect(self->fPane, &r);
		TBrowserPane_AWSUpdatePane(self->fPane);
	}
}

static void
TPageDepot_SMILHandleEvent_ObserveStateWrapper(TPageDepot *self, slim_pix in_listener_pix,  TPageEventListener_CallBack *in_listener,  TPageEvent *in_event)
{
	TPageEventTarget *event_target;
	slim_pix event_target_pix;
	
	event_target_pix = TPageDepot_ParentItem(self, in_listener_pix);
	event_target = TPageDepot_LockItem(self, event_target_pix);
	TPageDepot_SMILHandleEvent_ObserveState(self, event_target_pix, event_target,
		in_listener_pix, (TPageEventListener_SMILObserveState*)in_listener, in_event);
	TPageDepot_UnlockItem(self, event_target_pix);
}
  
	
static slim_pix
TPageDepot_SMILNewObserveStateListener(TPageDepot *self, slim_int in_accept_event, TElementStyle in_style)
{
	TPageEventListener_SMILObserveState *listener;
	slim_pix pix;
	pix = TPageDepot_NewCallBackListener(self, SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, SLIM_PAGELISTENER_FLAG_ACCEPT_MIX,
										 TPageDepot_SMILHandleEvent_ObserveStateWrapper, slim_nil,
										 sizeof(TPageEventListener_SMILObserveState));
	if(!pix)
		return slim_pix_nil;
	listener = TPageDepot_LocateItem(self, pix);
	listener->fTidyWhenDelete = slim_true;
	listener->fStyle = in_style;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}


static slim_bool
TPageEventListener_HandleProcCommonBegin(TPageDepot *depot, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	slim_bool ok;
	TPageEventListener_SMILAccessKey *listener;
	TSMILPageMaker *maker = (TSMILPageMaker *)&depot->fPane->fPageMakerStore;
	TSMILBox *box;

	listener = (TPageEventListener_SMILAccessKey *)in_listener;
	box = TSMILPageMaker_LockItem(maker, listener->fListenElem);

	TSMILBox_SetBeginResolved(box);
	TSMILBox_ResolvedBeginTickCount(box) = TSMILPageMaker_GetDocTickCount(maker);

	ok = TSMILPageMaker_TestSystemTestAttributes(maker, listener->fListenElem);
	if (!ok) {
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		return slim_true;
	}

	if (listener->fOffsetSec > 0) {
		if(!TSMILPageMaker_RegisterTimer(maker, listener->fListenElem, box, listener->fOffsetSec, SLIM_SMILTIMER_BEGIN_EVENT_OFFSET)) {
			TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
			TSMILPageMaker_SetError(maker, SLIM_SMILMAKER_ERROR_NOMEM);
			return slim_false;
		}
		if (!TSMILBox_StateActive(box)) {
			TSMILBox_SetWaitActive(box);
		}
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		return slim_true;
	}

	SLIM_ASSERT(listener->fOffsetSec <= 0);
	if (!TSMILBox_StateActive(box)) {
		TSMILBox_SetWaitActive(box);
	}

	/* do not call BeginElement here!! */
	if (!TSMILPageMaker_RegisterTimer(maker, listener->fListenElem, box, 0, SLIM_SMILTIMER_BEGIN_EVENT_OFFSET)) {
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		TSMILPageMaker_SetError(maker, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	maker->fContinueOne = slim_true;
	maker->fFlag &= ~SLIM_POLL_DONEBIT;

	TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
	return slim_true;
}


/* ugh! bad code! */
static slim_bool
TPageEventListener_HandleProcCommonEnd(TPageDepot *depot, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	TPageEventListener_SMILAccessKey *listener;
	TSMILPageMaker *maker = (TSMILPageMaker *)&depot->fPane->fPageMakerStore;
	TSMILBox *box;

	listener = (TPageEventListener_SMILAccessKey *)in_listener;
	box = TSMILPageMaker_LockItem(maker, listener->fListenElem);

	if (TSMILBox_IsStaticEndExpired(box)) {
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		return slim_true;
	}

	TSMILBox_SetEndResolved(box);
	if(listener->fOffsetSec >= 0) {
		TSMILBox_ResolvedEndTickCount(box) = TSMILPageMaker_GetDocTickCount(maker) + listener->fOffsetSec;
	} else {
		TSMILBox_ResolvedEndTickCount(box) = TSMILPageMaker_GetDocTickCount(maker);
	}

	if (listener->fOffsetSec > 0) {
		if (TSMILBox_ResolvedEndTickCount(box) <= (TSMILBox_ResolvedBeginTickCount(box) + TSMILPageMaker_PeekMin(maker, box))) {
			TSMILBox_SetPADExpired(box);
		} else {
			TSMILBox_ClearPADExpired(box);
		}

		if (!TSMILPageMaker_RegisterTimer(maker, listener->fListenElem, box, listener->fOffsetSec, SLIM_SMILTIMER_END_EVENT_OFFSET)) {
			TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
			TSMILPageMaker_SetError(maker, SLIM_SMILMAKER_ERROR_NOMEM);
			return slim_false;
		}
		if(!TSMILPageMaker_EventTransOut(maker, listener->fListenElem, box, listener->fOffsetSec)){
			TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
			TSMILPageMaker_SetError(maker, SLIM_SMILMAKER_ERROR_NOMEM);
			return slim_false;
		}
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		return slim_true;
	}

	SLIM_ASSERT(listener->fOffsetSec <= 0);
	if (!TSMILBox_IsBaseTickResolved(box)) {
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		return slim_true;
	}
	TSMILBox_SetPADExpired(box);
	if (!TSMILPageMaker_RegisterTimer(maker, listener->fListenElem, box, 0, SLIM_SMILTIMER_END_EVENT_OFFSET)) {
		TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
		TSMILPageMaker_SetError(maker, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	TSMILPageMaker_UnlockItem(maker, listener->fListenElem);
	maker->fContinueOne = slim_true;
	maker->fFlag &= ~SLIM_POLL_DONEBIT;

	return slim_true;
}


static slim_bool
TSMILPageMaker_IsParentActive(TSMILPageMaker *self, slim_pix in_outline_pix)
{
	slim_pix parent_pix;
	TSMILBox *parent_box;

	parent_pix = TSMILPageMaker_ParentItem(self, in_outline_pix);
	if (!parent_pix) {
		return slim_false;
	}

	parent_box = TSMILPageMaker_LocateItem(self, parent_pix);
	if (TSMILBox_IsA(parent_box)) {
		TSMILPageMaker_UnlocateItem(self, parent_pix);
		parent_pix = TSMILPageMaker_ParentItem(self, parent_pix);
		parent_box = TSMILPageMaker_LocateItem(self, parent_pix);
	}
	if (TSMILBox_StateActive(parent_box)) {
		TSMILPageMaker_UnlocateItem(self, parent_pix);
		return slim_true;
	}
	TSMILPageMaker_UnlocateItem(self, parent_pix);
	return slim_false;
}


static void
TPageEventListener_HandleProcCommon(TPageDepot *depot, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	TPageEventListener_SMILAccessKey *listener;

	listener = (TPageEventListener_SMILAccessKey *)in_listener;
	if (listener->fAtrID == SLIM_TKID_SMILAT_begin) {
		if (!TPageEventListener_HandleProcCommonBegin(depot, in_listener_pix, in_listener, in_event)) {
			/* ignore */
		}
		return;
	}

	SLIM_ASSERT(listener->fAtrID == SLIM_TKID_SMILAT_end);
	if (!TPageEventListener_HandleProcCommonEnd(depot, in_listener_pix, in_listener, in_event)) {
		/* ignore */
	}
	return;
}


static void
TPageEventListener_SMILAccesskey_HandleProc(TPageDepot *depot, slim_pix in_listener_pix,
	TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	TPageEventListener_SMILAccessKey *listener;

	listener = (TPageEventListener_SMILAccessKey *)in_listener;
	/* Ugh!: current implementation, fKeyChar is uppercase... */
	if(!( (listener->fAccessKey >= SLIM_C('0') && listener->fAccessKey <= SLIM_C('9')) 
		 || (listener->fAccessKey >= SLIM_C('A') && listener->fAccessKey <= SLIM_C('Z'))
		 || (listener->fAccessKey >= SLIM_C('a') && listener->fAccessKey <= SLIM_C('z'))
		 || listener->fAccessKey == SLIM_C('*') || listener->fAccessKey == SLIM_C('#')))
		return;
	if (in_event->u.Key.fKeyChar < 0 || in_event->u.Key.fKeyChar > 255)
		return;
	if (slim_tolower(listener->fAccessKey) != slim_tolower(in_event->u.Key.fKeyChar))
		return;
	
	SLIM_DP(("handle accesskey = %c %x", in_event->u.Key.fKeyChar, listener->fListenElem));

	TPageEventListener_HandleProcCommon(depot, in_listener_pix, in_listener, in_event);
}


static slim_pix
TPageDepot_NewSMILAccessKeyListener(TPageDepot *self)
{
	slim_pix listener_pix;

	listener_pix = TPageDepot_NewCallBackListener(self, SLIM_PAGEEVENT_TYPEID_KEYPRESS, SLIM_FLAG_NONE,
		TPageEventListener_SMILAccesskey_HandleProc, slim_nil,
		sizeof(TPageEventListener_SMILAccessKey));
	if (!listener_pix)
		return slim_pix_nil;
	return listener_pix;
}

static slim_bool
TSMILPageMaker_RegisterAccessKey(TSMILPageMaker *self, TTimingParseCtx *in_ctx, TSMILBox *in_box, slim_pix in_pix, slim_char *in_base, slim_int in_atid)
{
	TPageEventListener_SMILAccessKey *listener;
	slim_pix event_target_pix;
	TPageDepot *depot;
	slim_pix pix, root_element_pix, root_outline_pix, listener_pix;
	TPageOutline *outline;
	TPageEditor *editor = TPageMaker_PageEditor(self);

	SLIM_ASSERT((in_atid == SLIM_TKID_SMILAT_begin) || (in_atid == SLIM_TKID_SMILAT_end));

	depot = TSMILPageMaker_PageDepot(self);
	outline = TPageMaker_PageOutline(self);

	SLIM_ASSERT(HaveAccesskey(in_ctx) && (in_ctx->fAccesskey > 0));

	pix = TPageEditor_Root(editor);	SLIM_ASSERT(pix);
	root_element_pix = TPageEditor_FirstChild(editor, pix); SLIM_ASSERT(pix);
	root_outline_pix = TPageOutline_Root(outline);
	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), root_element_pix, root_outline_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;
	listener_pix = TPageDepot_NewSMILAccessKeyListener(depot);
	if (!listener_pix)
		return slim_false;
	listener = TPageDepot_LocateItem(depot, listener_pix);
	listener->fTidyWhenDelete = slim_false;
	listener->fAccessKey = in_ctx->fAccesskey;
	listener->fOffsetSec = in_ctx->fInt;
	listener->fAtrID = in_atid;
	listener->fListenElem = in_pix;
	TPageDepot_UnlocateItem(depot, listener_pix);

	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
	return slim_true;
}

static void
TSMILBox_SetIndefiniteIfImplicit(TSMILBox *in_box, slim_int in_atid)
{
	switch(in_atid){
	case SLIM_TKID_SMILAT_dur:
		if (TSMILBox_IsDurImplicit(in_box))
			TSMILBox_SetDurFlag(in_box, SLIM_SMILBOX_DUR_INDEFINITE);
		break;
	case SLIM_TKID_SMILAT_begin:
		if (TSMILBox_IsBeginImplicit(in_box))
			TSMILBox_SetBeginFlag(in_box, SLIM_SMILBOX_BEGIN_INDEFINITE);
		break;
	case SLIM_TKID_SMILAT_end:
		if (TSMILBox_IsEndImplicit(in_box))
			TSMILBox_SetEndFlag(in_box, SLIM_SMILBOX_END_INDEFINITE);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}


static void
TSMILBox_SetNeedResolveIfImplicitOrIndefinite(TSMILBox *in_box, slim_int in_atid)
{
	switch(in_atid){
	case SLIM_TKID_SMILAT_dur:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_TKID_SMILAT_begin:
		if (TSMILBox_IsBeginImplicit(in_box) ||	TSMILBox_IsBeginIndefinite(in_box)) {
			TSMILBox_SetBeginFlag(in_box, SLIM_SMILBOX_BEGIN_NEEDRESOLVED);
			TSMILBox_ClearBeginResolved(in_box);
		}
		break;
	case SLIM_TKID_SMILAT_end:
		if (TSMILBox_IsEndImplicit(in_box) || TSMILBox_IsEndIndefinite(in_box)) {
			TSMILBox_SetEndFlag(in_box, SLIM_SMILBOX_END_NEEDRESOLVED);
			TSMILBox_ClearEndResolved(in_box);
		}
		break;
	}
}



static slim_bool
TTimingParseCtx_EvalEvent(TTimingParseCtx *self, TSMILBox *in_box, slim_pix in_pix, TTimingValueDB *in_db, slim_char *in_base, slim_int in_atid)
{
	SLIM_ASSERT(HaveTarget(self) || HaveEvent(self) || HaveAccesskey(self));
	if(HaveTarget(self)){
		TSMILBox_SetNeedResolveIfImplicitOrIndefinite(in_box, in_atid);
		return TTimingValueDB_Register(in_db, in_pix, self, in_base, in_atid);
	}

	if(HaveAccesskey(self)) {
		TSMILBox_SetNeedResolveIfImplicitOrIndefinite(in_box, in_atid);
		return TSMILPageMaker_RegisterAccessKey(self->fMaker, self, in_box, in_pix, in_base, in_atid);
	}

	SLIM_DP(("invalid event"));
	return slim_false;
}

static slim_bool
TSMILBox_SetTimingValue(TSMILBox *in_box, slim_pix in_pix, TTimingValueDB *in_db, slim_char *in_base, slim_int in_atid, slim_int in_value)
{
	if(in_atid == SLIM_TKID_SMILAT_begin){
		TSMILBox_SetStaticBegin(in_box, in_value);
		TSMILBox_SetBeginFlag(in_box, SLIM_SMILBOX_BEGIN_DEFINITE);
		TSMILBox_SetBeginResolved(in_box);
	} else {
		SLIM_ASSERT(in_atid == SLIM_TKID_SMILAT_end);
		TSMILBox_SetStaticEnd(in_box, in_value);
		TSMILBox_SetEndFlag(in_box, SLIM_SMILBOX_END_DEFINITE);
		TSMILBox_SetEndResolved(in_box);
	}
	return slim_true;
}

static void
TTimingParseCtx_Clear(TTimingParseCtx *self)
{
	self->fFlag = 0;
	self->fInt = 0;
	self->fTarget.len = 0;
	self->fEvent.len = 0;
	self->fAccesskey = 0;
	self->fRepeatIteration = 0;
}


/* for Hash */
static slim_opaque
TTimingHashItem_GetHashKey(void *in_located_item)
{
	TTimingHashItem *self = (TTimingHashItem *)in_located_item;
	return (slim_opaque)&self->fTarget;
}

static slim_int
TTimingHashItem_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TTimingValueDB *db = (TTimingValueDB*)in_key_coll;
	slim_offlen *offlen = (slim_offlen*)in_item_key;
	slim_char *s;
	slim_int len, hash;
	s = TTimingValueDB_LockContent(db) + offlen->off;
	len = offlen->len;
	hash =  slim_ss_hash(s, len);
	TTimingValueDB_UnlockContent(db);
	return hash;
}

static slim_int
TTimingHashItem_ExtHash(slim_opaque in_ext_key)
{
	slim_split_ss *ss = (slim_split_ss*)in_ext_key;
	return slim_ss_hash(ss->s, ss->len);
}

static slim_bool
TTimingHashItem_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TTimingValueDB *db = (TTimingValueDB*)in_key_coll;
	slim_offlen *offlen = (slim_offlen*)in_item_key;
	slim_split_ss *ss = (slim_split_ss*)in_ext_key;
	slim_char *key;
	slim_int len;
	slim_bool res;

	key = TTimingValueDB_LockContent(db) + offlen->off;

	len = offlen->len;
	res = slim_ss_streq_ss(ss->s, ss->len, key, len);

	TTimingValueDB_UnlockContent(db);

	return res;
}

static void *
TTimingHashItem_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TTimingValueDB *db = (TTimingValueDB*)in_item_coll;
	return TTimingValueDB_LockItem(db, (slim_pix)in_item);
}

static void
TTimingHashItem_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	TTimingValueDB_UnlockItem((TTimingValueDB*)in_item_coll, (slim_pix)in_item);
#else
	TTimingValueDB *db = (TTimingValueDB*)in_item_coll;

	TTimingValueDB_UnlockItem(db, (slim_pix)in_item);
#endif	
}

/* end of hash related func */


static slim_bool
TTimingValueDB_Initialize(TTimingValueDB *self, TSMILPageMaker *in_maker)
{
	slim_bool res;
	slim_pix root;
	res = TValueTree_Initialize(&self->fTree);
	if(!res)
		return slim_false;


	root = TTimingValueDB_NewItem(self, 1);
	if(!root){
		TValueTree_Finalize(&self->fTree);
		return slim_false;
	}
	TTimingValueDB_SetRoot(self, root);

	THash_Initialize(&self->fHash, TIMING_VALUE_DB_TABLE_SIZE, 
			SLIM_OFFSETOF(TTimingHashItem, fNextPix),
			(slim_opaque)self, (slim_opaque)self, 
			TTimingHashItem_GetHashKey, TTimingHashItem_ItemHash,
			TTimingHashItem_ExtHash, TTimingHashItem_HashEqual,
			TTimingHashItem_HashLock, TTimingHashItem_HashUnlock,
			self->fHashTable);

	self->fMaker = in_maker;

	return slim_true;
}

static void
TTimingValueDB_Finalize(TTimingValueDB *self)
{
	THash_Finalize(&self->fHash);
	TValueTree_Finalize(&self->fTree);
}


#define SS_TO_OFFLEN(ss, offlen, base) \
(offlen)->off = (slim_int)((ss)->s - (base)); \
(offlen)->len = (ss)->len

static slim_bool
TTimingValueDB_Register(TTimingValueDB *self, slim_pix in_pix, TTimingParseCtx *in_ctx, slim_char *in_base, slim_int in_atid)
{
	TTimingValueItem *value;
	TTimingHashItem *item;
	slim_pix pix, pix2;
	slim_int hash;

	pix = TTimingValueDB_NewItem(self, sizeof(TTimingValueItem));
	if(!pix)
		return slim_false;

	value = TTimingValueDB_LockItem(self, pix);
	value->fFlag = in_ctx->fFlag;
	value->fInt = in_ctx->fInt;
	SS_TO_OFFLEN(&in_ctx->fTarget, &value->fTarget, in_base);
	SS_TO_OFFLEN(&in_ctx->fEvent, &value->fEvent, in_base);
	value->fReceiver = in_pix;
	value->fAtrID = in_atid;
	value->fRepeatIteration = in_ctx->fRepeatIteration;


	pix2 = TTimingValueDB_Find(self, &in_ctx->fTarget, &hash);
	if(!pix2){
		pix2 = TTimingValueDB_NewItem(self, sizeof(TTimingHashItem));
		if(!pix2){
			TTimingValueDB_UnlockItem(self, pix);
			TTimingValueDB_RemoveItem(self, pix);
			return slim_false;
		}
		item = TTimingValueDB_LockItem(self, pix2);
		item->fTarget = value->fTarget;
		TTimingValueDB_Insert(self, pix2, item, hash);
		TTimingValueDB_UnlockItem(self, pix2);
	} 

	TTimingValueDB_UnlockItem(self, pix);

	TTimingValueDB_ChainPixToCol(self, pix2, pix);
	return slim_true;
}


static slim_fixed_point 
slim_ss_atofp(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len)
{
	slim_char *s;
	slim_int i=0, len, m, n, point, denom=1, limit, base=10;
	slim_int fixed_base;
	slim_fixed_point value;
	
	limit =SLIM_INT_MAX / base;
	m = slim_www_ss_atoi(in_s, in_len, out_s, out_len);
	 
	if(in_len == *out_len)
		return 0;
	
	s = *out_s;
	len = *out_len;
   
	if(len == 0 || *out_s[0] != SLIM_C('.'))
		return SLIM_FIXED_POINT(m,1);
	n = slim_www_ss_atoi(++s, --len, out_s, out_len);
	fixed_base = SLIM_FIXED_POINT(1, 1);
	if(len +1 != *out_len){
		len -= *out_len;
		while(i< len){
			denom *= 10;
			i++;
			if(denom > fixed_base){
				if(m != 0){
					return SLIM_FIXED_POINT(m,1);
				} else{
					return 0;
				}
			}
			if(m*denom > limit)
				return SLIM_INT_MAX;
		}
	}		

	point = m*denom + n;
	if(point > limit)
		return SLIM_INT_MAX;

	SLIM_ASSERT(denom != 0);
	value = SLIM_FIXED_POINT(point,denom);

	return value;
}


static slim_bool
TSMILBox_IsParentSeq(TSMILBox *in_box, slim_pix in_pix, TSMILPageMaker *in_maker)
{
	slim_pix parent_pix;
	TSMILBox *parent_box;
	slim_bool res;

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_body) {
		return slim_false;
	}
	parent_pix = TSMILPageMaker_ParentItem(in_maker, in_pix);
	if (!parent_pix) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	parent_box = TSMILPageMaker_LocateItem(in_maker, parent_pix);
	if (TSMILBox_SMIL_TKID(parent_box) == SLIM_TKID_SMILEL_seq ||
		TSMILBox_SMIL_TKID(parent_box) == SLIM_TKID_SMILEL_body) {
		res = slim_true;
	} else {
		res = slim_false;
	}
	TSMILPageMaker_UnlocateItem(in_maker, parent_pix);

	return res;
}


static slim_bool
TSMILPageMaker_EvalTimingValueGeneric(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_char *in_s, slim_int in_len, slim_char *in_base, slim_int in_atid)
{
	slim_split_ss ss[2];
	TTimingParseCtx *value;
	TTimingParseCtx ivalue;
	TTimingValueDB *db;
	slim_int min_value;

	db = TSMILPageMaker_TimingValueDB(self);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	value = &ivalue;
	value->fMaker = self;
	min_value = SLIM_INT_MAX;

	while(slim_splboth_char(ss, SLIM_C(';'))){
		TTimingParseCtx_Clear(value);
		if(!TTimingParseCtx_ParseOne(value, ss[1].s, ss[1].len)){
			continue;
		}

		if (HaveTarget(value) || HaveEvent(value) || HaveAccesskey(value)) {
			if (TSMILBox_IsParentSeq(in_box, in_pix, self) &&
				in_atid == SLIM_TKID_SMILAT_begin) {
				/* just ignore */
			} else {
				if(!TTimingParseCtx_EvalEvent(value, in_box, in_pix, db, in_base, in_atid)){
					return slim_false;
				}
			}
		} else if (HaveIndefinite(value)) {
			if (TSMILBox_IsParentSeq(in_box, in_pix, self) && in_atid == SLIM_TKID_SMILAT_begin) {
				/* for children of seq, begin="indefinite" ignored */
			} else {
				TSMILBox_SetIndefiniteIfImplicit(in_box, in_atid);
			}
		} else {
			SLIM_ASSERT(HaveInt(value));
			min_value = SLIM_MIN(min_value, value->fInt);
		}
	}
	if(ss[1].len != 0){
		TTimingParseCtx_Clear(value);
		if(!TTimingParseCtx_ParseOne(value, ss[1].s, ss[1].len)){
			goto end;
		}

		if (HaveTarget(value) || HaveEvent(value) || HaveAccesskey(value)) {
			if (TSMILBox_IsParentSeq(in_box, in_pix, self) && in_atid == SLIM_TKID_SMILAT_begin) {
				/* do nothing */
			} else {
				if(!TTimingParseCtx_EvalEvent(value, in_box, in_pix, db, in_base, in_atid)){
					return slim_false;
				}
			}
		} else if (HaveIndefinite(value)) {
			if (TSMILBox_IsParentSeq(in_box, in_pix, self) && in_atid == SLIM_TKID_SMILAT_begin) {
				/* for children of seq, begin="indefinite" ignored */
			} else {
				TSMILBox_SetIndefiniteIfImplicit(in_box, in_atid);
			}
		} else {
			SLIM_ASSERT(HaveInt(value));
			min_value = SLIM_MIN(min_value, value->fInt);
		}
	}

 end:

	if (min_value < SLIM_INT_MAX) {
		if (!TSMILBox_SetTimingValue(in_box, in_pix, db, in_base, in_atid, min_value)) {
			return slim_false;
		}
	}

	return slim_true;
}

static slim_bool
TSMILPageMaker_EvalTimingValue(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_pix)
{
	slim_int off, len;
	slim_char *contstr;
	slim_bool res;
	slim_int value;
	slim_bool is_minus;

	TSMILBox_SetStaticDur(in_box, SLIM_INT_MAX);
	TSMILBox_SetStaticBegin(in_box, 0);
	TSMILBox_SetBeginFlag(in_box, SLIM_SMILBOX_BEGIN_IMPLICIT);
	TSMILBox_SetEndFlag(in_box, SLIM_SMILBOX_END_IMPLICIT);
	TSMILBox_SetDurFlag(in_box, SLIM_SMILBOX_DUR_IMPLICIT);

	SLIM_ASSERT(TSMILBox_HasDuration(in_box));
	if(TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_dur, &off, &len)){
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		is_minus = slim_false;
		if (*(contstr + off) == '-') {
			is_minus = slim_true;
			off++;
			len--;
		} else if (*(contstr + off) == '+') {
			is_minus = slim_false;
			off++;
			len--;
		}
		if (slim_ss_timing_value(contstr + off, len, &value)) {
			value *= is_minus ? -1 : 1;
			if(value != SLIM_INT_MAX && value > 0){ /* dur must greater than 0 */
				TSMILBox_SetStaticDur(in_box, value);
				TSMILBox_SetDurFlag(in_box, SLIM_SMILBOX_DUR_DEFINITE);
			} else if (value <= 0) {
				/* do nothing */
			} else {
				SLIM_ASSERT(value == SLIM_INT_MAX);
				TSMILBox_SetDurFlag(in_box, SLIM_SMILBOX_DUR_INDEFINITE);
			}
		}else{
			/* do nothing */
		}
		TSMILPageMaker_UnlocateContentString(self);
	}

	if(TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_begin , &off, &len)){
		if (len > 0) {
			contstr = TSMILPageMaker_LockContentString(self, 0);
			res = TSMILPageMaker_EvalTimingValueGeneric(self, in_pix, in_box,  contstr+off, len, contstr, SLIM_TKID_SMILAT_begin);
			TSMILPageMaker_UnlockContentString(self);
			if (!res) {
				TSMILBox_SetBeginFlag(in_box, SLIM_SMILBOX_BEGIN_IMPLICIT);
			}
		}
	}

	if(TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_end , &off, &len)){
		if (len > 0) {
			contstr = TSMILPageMaker_LockContentString(self, 0);
			res = TSMILPageMaker_EvalTimingValueGeneric(self, in_pix, in_box, contstr+off, len, contstr, SLIM_TKID_SMILAT_end);
			TSMILPageMaker_UnlockContentString(self);
			if (!res) {
				TSMILBox_SetBeginFlag(in_box, SLIM_SMILBOX_BEGIN_IMPLICIT);
			}
		}
	}

	return slim_true;
}

static slim_pix
TSMILPageMaker_FindTimingValueSS(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss;
	slim_int dummy;

	SLIM_SPLIT_SS_SET(ss, in_s, in_len);
	return TTimingValueDB_Find(TSMILPageMaker_TimingValueDB(self), &ss, &dummy);
}


#if 0
static void
slimDebugPrintSS(slim_char *in_s, slim_int in_len)
{
	TString str;
	slim_char *buf;
	str = String_NewSS(in_s, in_len);
	if(!str){
		SLIM_DP(("no mem"));
		return ;
	}
	buf = TString_Lock(str);
	SLIM_DP(("%s", buf));
	TString_Unlock(str);
	TString_Delete(str);
}

static void
TTimingValueItem_DP(TTimingValueItem *self, slim_char *in_base)
{
	if(HaveInt(self)){
		SLIM_DP(("int=%d", self->fInt));
	}
	if(HaveTarget(self)){
		slimDebugPrintfWPeer("target=");
		slimDebugPrintSS(self->fTarget.off + in_base, self->fTarget.len);
	}
	if(HaveEvent(self)){
		slimDebugPrintfWPeer("event=");
		slimDebugPrintSS(self->fEvent.off + in_base, self->fEvent.len);
	}
}

static void
TTimingValueDB_DP(TTimingValueDB *self, slim_pix in_start_pix, slim_char *in_base)
{
	slim_pix pix;
	TTimingValueItem *value;
	pix = TTimingValueDB_FirstChild(self, in_start_pix);
	while(pix){
		value = TTimingValueDB_LockItem(self, pix);
		TTimingValueItem_DP(value, in_base);
		TTimingValueDB_UnlockItem(self, pix);
		pix = TTimingValueDB_Next(self, pix);
	}
}
#endif


/* 
unsupport  return -1.
only support par, seq, and other media object.
*/
static slim_int
TSMILBox_RelativeBeginTime(TSMILBox *in_item)
{
	if (TSMILBox_HasDuration(in_item)) {
		return TSMILBox_Begin(in_item);
	}
	return -1;
}


static slim_bool
TSMILPageMaker_PeekRepeatCountX(TSMILPageMaker *self, TSMILBox *in_box, slim_fixed_point *out_res)
{
	slim_int off, len, out_len;
	slim_char *contstr, *out_contstr;
	slim_fixed_point res;

	*out_res = -1;
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_repeatCount, &off, &len)) {
		if (len <= 0) {
			return slim_false;
		}
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		if(slim_ss_streq_ss(contstr + off, len, SLIM_T("indefinite"), slim_strlen(SLIM_T("indefinite")))) {
			res = SLIM_INT_MAX;
		} else {
			res = slim_ss_atofp(contstr + off, len, &out_contstr, &out_len); 
			if(out_len == len) {
				TSMILPageMaker_UnlocateContentString(self);
				return slim_false;
			}
		}
		TSMILPageMaker_UnlocateContentString(self);
		*out_res =res;
		return slim_true;
	} else {
		return slim_false;
	}
}


static slim_fixed_point
TSMILPageMaker_PeekRepeatCount(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_fixed_point res;
	if(!TSMILPageMaker_PeekRepeatCountX(self, in_box, &res))
		return 0;
	return res;
}


static slim_bool
TSMILPageMaker_PeekRepeatDurX(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_res)
{
	slim_int off, len;
	slim_char *contstr;
	slim_int res;

	*out_res = SLIM_INT_MAX;

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_repeatDur, &off, &len)) {
		if (len <= 0) {
			return slim_false;
		}
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		if (!slim_ss_timing_value(contstr + off, len, &res)) {
			TSMILPageMaker_UnlocateContentString(self);
			return slim_false;
		}
		TSMILPageMaker_UnlocateContentString(self);
		*out_res = res;
		return slim_true; /* ugh! */
	} else {
		return slim_false;
	}
}


static slim_int
TSMILPageMaker_PeekRepeatDur(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int res;
	if(!TSMILPageMaker_PeekRepeatDurX(self, in_box, &res))
		return 0;
	return res;
}


/*
PAD, IAD is the term of 
http://www.w3.org/TR/smil20/smil-timing.html#Timing-ComputingActiveDur
 */
/*
 IAD : Intermediate Active Duration
  http://www.w3.org/TR/smil20/smil-timing.html#Timing-ComputingActiveDur

  In most case, the simple_dur is not determined(implicit).
  So this function may not be useful.
*/
static slim_int
TSMILBox_IAD(TSMILBox *in_box, TSMILPageMaker *in_maker)
{
	slim_int simple_dur;
	slim_int p0, p1, p2;
	slim_fixed_point repeat_count;

	simple_dur = TSMILBox_SimpleDur(in_box);

	p0 = simple_dur;
	p1 = p2 = SLIM_INT_MAX;

	if (!TSMILBox_IsRepeatCountImplicit(in_box)) {
		repeat_count = TSMILPageMaker_PeekRepeatCount(in_maker, in_box);
		if (simple_dur == SLIM_INT_MAX) {
			p1 = SLIM_INT_MAX;
		} else {
			p1 = (simple_dur * (SLIM_FIXED_POINT_INT(repeat_count) * 1000 + SLIM_FIXED_POINT_FRAC(repeat_count, 1000))) / 1000;
			if (p1 < 0 && simple_dur > 0) {
				SLIM_DP(("overflow p0=%x, p1=%x", simple_dur, p1));
				p1 = SLIM_INT_MAX;
			}
		}
	}

	if (!TSMILBox_IsRepeatDurImplicit(in_box)) {
		p2 = TSMILBox_StaticRepeatDur(in_box);
	} else {
		p2 = SLIM_INT_MAX;
	}

	if (p0 == 0) {
		return 0;
	}
	if (TSMILBox_IsRepeatCountImplicit(in_box) && TSMILBox_IsRepeatDurImplicit(in_box)) {
		return p0;
	}
	return SLIM_MIN(p1, p2);
}


static slim_int
SMILPageMaker_DurSubtract(slim_int in_value1, slim_int in_value2)
{
	if (in_value1 == SLIM_INT_MAX || in_value2 == SLIM_INT_MAX) {
		return SLIM_INT_MAX;
	}
	return in_value1 - in_value2;
}


/* PAD: The preliminary active duration of an element, before accounting for min and max  semantics.  */
static slim_int
TSMILBox_PAD(TSMILBox *in_box, TSMILPageMaker *in_maker)
{
	if (!TSMILBox_IsEndImplicit(in_box) &&
		TSMILBox_IsDurImplicit(in_box) &&
		TSMILBox_IsRepeatDurImplicit(in_box) &&
		TSMILBox_IsRepeatCountImplicit(in_box)) {
		if (TSMILBox_IsEndResolved(in_box)) {
			if (TSMILBox_IsEndDefinite(in_box)) {
				return SMILPageMaker_DurSubtract(TSMILBox_StaticEnd(in_box), TSMILBox_Begin(in_box));
			}
			SLIM_ASSERT(TSMILBox_IsEndNeedResolved(in_box));
			return TSMILBox_ResolvedEndTickCount(in_box) - TSMILBox_BaseTickCount(in_box);
		}

		if (TSMILBox_IsEndIndefinite(in_box)) {
			return SLIM_INT_MAX;
		}

		SLIM_ASSERT(TSMILBox_IsEndNeedResolved(in_box));
		if (!TSMILBox_IsEndResolved(in_box)) {
			return SLIM_INT_MAX; /* unresolved */
		}

		SLIM_ASSERT(slim_false);
	}

	if (TSMILBox_IsEndImplicit(in_box) || TSMILBox_IsEndIndefinite(in_box)) {
		return TSMILBox_IAD(in_box, in_maker);
	}

	SLIM_ASSERT(!TSMILBox_IsEndImplicit(in_box));
	SLIM_ASSERT(!TSMILBox_IsDurImplicit(in_box) ||
				!TSMILBox_IsRepeatDurImplicit(in_box) ||
				!TSMILBox_IsRepeatCountImplicit(in_box));

	return SLIM_MIN(TSMILBox_IAD(in_box, in_maker), SMILPageMaker_DurSubtract(TSMILBox_StaticEnd(in_box), TSMILBox_Begin(in_box)));
}


slim_int
TSMILBox_ActiveDur(TSMILBox *in_box, TSMILPageMaker *in_maker)
{
	slim_int pad;
	slim_int min;
	slim_int max;

	TSMILPageMaker_PeekMinMax(in_maker, in_box, &min, &max);
	pad = TSMILBox_PAD(in_box, in_maker); 
	return SLIM_MIN(max, SLIM_MAX(min, pad)); 
}


slim_int
TSMILBox_GetDisplayDuration(TSMILBox *self, TSMILPageMaker *in_maker)
{
	return SLIM_MIN(TSMILBox_ActiveDur(self, in_maker), TSMILBox_PAD(self, in_maker));
}


static slim_int
TSMILBox_ElementDefaultDur(TSMILBox *in_box)
{
	switch(TSMILBox_SMIL_TKID(in_box)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_text:
		return 0;
	case SLIM_TKID_SMILEL_animation:
		if (TSMILBox_IsEmbedAnimation(in_box)) {
			if (TSMILBox_IsPluginFound(in_box)) {
				return SLIM_INT_MAX;
			} else {
				return 0; /* corrupt image */
			}
		} else {
			return SLIM_INT_MAX;
		}
	case SLIM_TKID_SMILEL_transition:
		return 1000;
	case SLIM_TKID_SMILEL_animate:
	case SLIM_TKID_SMILEL_animateColor:
		return 1000;
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_audio:
		if(TSMILBox_IsPluginFound(in_box))
			return SLIM_INT_MAX;
		return 0; /* corrupt image */
		break;
	case SLIM_TKID_SMILEL_body:
	case SLIM_TKID_SMILEL_seq:
	case SLIM_TKID_SMILEL_par:
		return SLIM_INT_MAX;
	case SLIM_TKID_SMILEL_ref:
		return 0;
	case SLIM_TKID_SMILEL_area:
		return SLIM_INT_MAX;
	case SLIM_TKID_SMILEL_switch:
		return SLIM_INT_MAX;
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}


slim_bool
TSMILBox_IsMedia( TSMILBox *item )
{
	if(!TSMILBox_IsSMILElem(item))
		return slim_false;
	
	switch(TSMILBox_SMIL_TKID(item)){
	      case SLIM_TKID_SMILEL_img:
	      case SLIM_TKID_SMILEL_animation:
	      case SLIM_TKID_SMILEL_text:
	      case SLIM_TKID_SMILEL_textstream:
	      case SLIM_TKID_SMILEL_video:
	      case SLIM_TKID_SMILEL_ref:
	      case SLIM_TKID_SMILEL_audio:
		return slim_true;
		break;
	      default:
		return slim_false;
		break;
	}
}

slim_bool
TSMILBox_IsPlayable( TSMILBox *item )
{
	if (!TSMILBox_IsSMILElem(item))
		return slim_false;

	if (TSMILBox_IsMedia(item))
		return slim_true;

	if (TSMILBox_IsTimeContainer(item))
		return slim_true;

	if (TSMILBox_IsAnimate(item))
		return slim_true;

	if (TSMILBox_IsA(item))
		return slim_true;

	if (SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(item))
		return slim_true;

	if (SLIM_TKID_SMILEL_switch == TSMILBox_SMIL_TKID(item))
		return slim_true;

	return slim_false;
}


slim_bool
TSMILBox_IsFittable( TSMILBox *item )
{
	if(!TSMILBox_IsSMILElem(item))
		return slim_false;
	
	switch(TSMILBox_SMIL_TKID(item)){
	      case SLIM_TKID_SMILEL_img:
	      case SLIM_TKID_SMILEL_animation:
	      case SLIM_TKID_SMILEL_video:
		return slim_true;
		break;
	      default:
		return slim_false;
		break;
	}
}


struct GetRegion_Arg{
	TSMILPageMaker *fMaker;
	slim_pix result;
	slim_int len;
	slim_char *name;
};


static slim_int
Tree_Foreach_GetRegionPixFromName(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TSMILBox *box = (TSMILBox *)in_item;
	struct GetRegion_Arg *arg = (struct GetRegion_Arg *)in_arg;
	slim_int off, len;
	slim_bool result;
	slim_char *name;
	
	if( !TSMILBox_IsSMILElem(box) || !(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_region)){
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if(TSMILPageMaker_FindAttribute(arg->fMaker, box, SLIM_TKID_SMILAT_id, &off, &len)){
		name = TSMILPageMaker_LocateContentString(arg->fMaker, off);
		result = slim_ss_streq_ss(name, len, arg->name, arg->len);
		TSMILPageMaker_UnlocateContentString(arg->fMaker);		
		if(result){
			arg->result = in_pix;
			return SLIM_TREE_FOREACH_BREAK;
		}
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}

/* very slow. */
static slim_pix
TSMILPageMaker_GetRegionPixFromName(TSMILPageMaker *self, slim_char *name, slim_int len)
{
	struct GetRegion_Arg arg;
	arg.fMaker = self;
	arg.result = slim_pix_nil;
	arg.name = name;
	arg.len = len;
	TPageOutline_Foreach1(
		TSMILPageMaker_Outline(self), slim_pix_nil,
		Tree_Foreach_GetRegionPixFromName, (slim_opaque)&arg,
		slim_nil);
	return arg.result;
}


slim_pix
TSMILPageMaker_GetEditorPix( TSMILPageMaker *self, slim_pix in_pix )
{
	TSMILBox *box;
	slim_pix editorpix;
	
	if(!in_pix)
		return slim_pix_nil;
	
	box = TSMILPageMaker_LocateItem(self, in_pix );
	if(TSMILBox_TypeID(box) == SLIM_OUTLINE_TYPEID_ROOT){
		if (box->uRoot.fEditorRootLayoutPix) {
			editorpix = box->uRoot.fEditorRootLayoutPix;
		} else {
			editorpix = box->uRoot.fBase.fEditorElement;
		}
		TSMILPageMaker_UnlocateItem(self, in_pix);
		return editorpix;
	}
	
	if(!TSMILBox_IsSMILElem(box)){
		TSMILPageMaker_UnlocateItem(self, in_pix);
		SLIM_DP(("multiple markup language!"));
		return slim_pix_nil;
	}
	editorpix = box->uElement.fBase.fEditorElement;
	TSMILPageMaker_UnlocateItem(self, in_pix);
	
	return editorpix;
}


static slim_pix
TSMILPageMaker_GetParentEditorPix( TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix parent_pix;
	slim_pix pe_pix = slim_pix_nil;
	
	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	while(parent_pix){
		pe_pix = TSMILPageMaker_GetEditorPix( self, parent_pix );
		if(pe_pix)
			return pe_pix;
		parent_pix = TSMILPageMaker_ParentItem(self, parent_pix);
	}
	return pe_pix;
}


slim_pix
TSMILPageMaker_GetRegionPix(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int off, len;
	slim_char *name;
	slim_pix region_pix;
	
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_region, &off, &len)){
		return slim_pix_nil;
	}
	name = TSMILPageMaker_LockContentString(self, off);
	region_pix = TSMILPageMaker_GetRegionPixFromName(self, name, len);
	TSMILPageMaker_UnlockContentString(self);
	return region_pix;
}

slim_pix
prepareParent(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_pix)
{
	slim_pix parent_pix, result_pix;
	TSMILBox *parent_box;
	
	result_pix = slim_pix_nil;
	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	if(parent_pix){
		parent_box = TSMILPageMaker_LockItem(self, parent_pix);
		if(TSMILBox_IsSMILElem(parent_box)
			&& (TSMILBox_SMIL_TKID(parent_box) == SLIM_TKID_SMILEL_a)){
			result_pix = parent_box->uElement.fBase.fEditorElement;
		}
		TSMILPageMaker_UnlockItem(self, parent_pix);
		if(result_pix)
			return result_pix;
	}
	
	return TSMILPageMaker_GetParentEditorPix(self, in_pix);
}

static slim_bool
TSMILPageMaker_AppendImageElement(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
								  TSMILBox *in_box, slim_pix *inout_element_pix)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TElementStyle image_element_style;
	slim_bool ok;

	if (!TSMILPageMaker_InitStyle(self, &image_element_style, in_outline_pix, in_box, slim_true)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendImageElement(editor, in_element_pix, &self->fBase.fBeforeThis,
		&image_element_style, in_box->uImageElement.fPageImage, inout_element_pix);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if(!ok){
		TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
	return slim_true;
}

slim_bool
TSMILPageMaker_AppendMediaElement(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
								  TSMILBox *in_box, slim_pix *inout_element_pix)
{
	return TSMILPageMaker_Class(self)->fAppendMediaProc(self, in_element_pix, in_outline_pix, in_box, inout_element_pix);
}


static slim_bool
TSMILPageMaker_AppendToActiveAnimations(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix pix;
	slim_pix *p;
	slim_bool is_first = slim_false;

	if (!self->fActiveAnimations) {
		self->fActiveAnimations = TSMILPageMaker_NewItem(self, 1);
		if (!self->fActiveAnimations) {
			return slim_false;
		}
		is_first = slim_true;
	}
	pix = TSMILPageMaker_NewItem(self, sizeof(slim_pix));
	if (!pix) {
		return slim_false;
	}
	p = TSMILPageMaker_LockItem(self, pix);
	*p = in_pix;
	TSMILPageMaker_UnlockItem(self, pix);
	if (is_first) {
		if (!TSMILPageMaker_RegisterTimer(self, slim_pix_nil, slim_nil, TSMILPageMaker_PollingInterval(self), SLIM_SMILTIMER_POLL_ANIMATION)) {
			return slim_false;
		}
	}
	TSMILPageMaker_ChainChildLast(self, self->fActiveAnimations, pix);
	return slim_true;
}


static slim_bool
TSMILPageMaker_IsDeletedPageImage(TSMILPageMaker *self, slim_pix in_page_image_pix)
{
	TArrayVisit visit;
	slim_int i;
	slim_pix *pix;
	slim_bool found;

	found = slim_false;
	TSpecFastArray_BeginVisit(&self->fDeletedPageImageList, 0, &visit);
	for (i = 0; i < TSpecFastArray_Length(&self->fDeletedPageImageList); i++) {
		pix = TSpecFastArray_VisitAt(&self->fDeletedPageImageList, i, &visit);
		if (*pix == in_page_image_pix) {
			found = slim_true;
			goto exit;
		}
	}
 exit:
	TSpecFastArray_EndVisit(&self->fDeletedPageImageList, &visit);
	return found;
}


static void
TSMILPageMaker_UnchainDeletedPageImagePix(TSMILPageMaker *self, slim_pix in_page_image_pix)
{
	TArrayVisit visit;
	slim_int i;
	slim_pix *pix;

	TSpecFastArray_BeginVisit(&self->fDeletedPageImageList, 0, &visit);
	for (i = 0; i < TSpecFastArray_Length(&self->fDeletedPageImageList); i++) {
		pix = TSpecFastArray_VisitAt(&self->fDeletedPageImageList, i, &visit);
		if (*pix == in_page_image_pix) {
			*pix = slim_pix_nil;
			goto exit;
		}
	}
 exit:
	TSpecFastArray_EndVisit(&self->fDeletedPageImageList, &visit);
}


static slim_bool
TSMILPageMaker_PlayImage(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_bool ok;
	
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);
	SLIM_ASSERT(!TSMILBox_IsEmbedAnimation(in_box));

	if(slim_pix_nil == in_box->uImageElement.fPageImage){
		return slim_false;
	}

	in_box->uImageElement.fBase.fEditorElement = slim_pix_nil;
	if (!TSMILPageMaker_PrepareMediaBox(self, in_pix, in_box, in_style, &in_box->uImageElement.fBase.fEditorElement)) {
		return slim_false;
	}

	in_box->uImageElement.fEditorImageElement = slim_pix_nil;
	if (!TSMILPageMaker_AppendMediaElement(self, in_box->uImageElement.fBase.fEditorElement,
		in_pix, in_box, &in_box->uImageElement.fEditorImageElement)) {
		return slim_false;
	}

	TSMILBox_SetActive(in_box);

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, in_box->uImageElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if(!ok){
		return slim_false;
	}

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation) {
		if (!TSMILPageMaker_AppendToActiveAnimations(self, in_pix)) {
			return slim_false;
		}
	}

	TSMILPageMaker_NeedFormatAll(self);
	return slim_true;
}

static slim_bool
TSMILPageMaker_PrepareMediaBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style,
							   slim_pix *inout_element_pix)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_pix parent_pix;
	slim_bool ok;

	parent_pix = prepareParent(self, in_box, in_pix);
	if(parent_pix == slim_pix_nil)
		return slim_false;

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendElement(TSMILPageMaker_Editor(self), parent_pix,
		&self->fBase.fBeforeThis, slim_pix_nil, in_style, inout_element_pix);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	return ok;
}


static slim_bool
TSMILPageMaker_PlayText(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	if (TSMILBox_TextElement_IsInclusionAvail(in_box, self) && !TSMILBox_IsError(in_box) && TSMILPageMaker_Class(self)->fPlayTextProc)
		return TSMILPageMaker_Class(self)->fPlayTextProc(self, in_pix, in_box, in_style);
	else
		return TSMILPageMaker_PlayTextDefault(self, in_pix, in_box, in_style);
}


slim_bool
TSMILBox_TextElement_IsInclusionAvail(TSMILBox *self, TSMILPageMaker *in_maker)
{
	TPageDepot *depot = TSMILPageMaker_PageDepot(in_maker);
	TPageInclusion *inclusion;
	slim_bool res;

	SLIM_ASSERT(TSMILBox_IsTextMedia(self));

	if (!self->uTextElement.fPageText)
	  return slim_false;

	inclusion = TPageDepot_LocateItem(depot, self->uTextElement.fPageText);
	if (!TContent_IsError(inclusion->fContent) && TContent_ContentType(inclusion->fContent) == SLIM_MIME_TEXT_PLAIN) {
		res = slim_true;
	} else {
		res = slim_false;
	}
	TPageDepot_UnlocateItem(depot, self->uTextElement.fPageText);

	return res;
}


slim_bool
TSMILPageMaker_PlayTextDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_pix pix;
	slim_bool ok;

	SLIM_ASSERT(TSMILBox_IsTextMedia(in_box));
	SLIM_ASSERT(TSMILBox_StateReady(in_box) || TSMILBox_StateWaitActive(in_box));

	in_box->uTextElement.fBase.fEditorElement = slim_pix_nil;
	if (!TSMILPageMaker_PrepareMediaBox(self, in_pix, in_box, in_style, &in_box->uTextElement.fBase.fEditorElement)) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}

	if (TSMILBox_TextElement_IsInclusionAvail(in_box, self) && !TSMILBox_IsError(in_box)) {
		in_box->uTextElement.fEditorTextNode = slim_pix_nil;
		if (!TSMILPageMaker_AppendMediaElement(self, in_box->uTextElement.fBase.fEditorElement,
			in_pix, in_box, &in_box->uTextElement.fEditorTextNode)) {
			SLIM_DP(("ugh! editor pix == slim_pix_nil. What should I do? "));
			/* when delete, deleteEditorElement will be crash. */
			TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
			return slim_false;
		}
		TSMILBox_SetActive(in_box);
	} else {
		in_box->uTextElement.fEditorTextNode = slim_pix_nil;
		pix = TSMILPageMaker_AppendCorruptImageWithAlt(self, in_box->uTextElement.fBase.fEditorElement, in_pix, in_box);
		if (!pix) {
			return slim_false;
		}
	}

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, in_box->uTextElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if(!ok){
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}

	TSMILPageMaker_NeedFormatAll(self);
	return slim_true;
}


static slim_bool
TSMILPageMaker_AppendEmbedCommon(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILBox *in_box, TElementStyle *in_style, TPageEmbedInfo* in_info)
{
	slim_pix parent_element_pix;
	TElementStyle style;
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_bool ok;
	
	SLIM_ASSERT(TSMILBox_IsEmbed(in_box));
	SLIM_ASSERT(!TSMILBox_StateActive(in_box));
	SLIM_ASSERT(in_box->uMediaElement.fBase.fEditorElement == slim_pix_nil);
	SLIM_ASSERT(TSMILBox_IsPluginFound(in_box));
	
	parent_element_pix = prepareParent(self, in_box, in_outline_pix);
	if (parent_element_pix == slim_pix_nil) {
		return slim_false;
	}

	if (!TSMILPageMaker_InitStyle(self, &style, in_outline_pix, in_box, slim_false)) {
		return slim_false;
	}

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendEmbedElement(editor, parent_element_pix, &self->fBase.fBeforeThis,
		TSMILBox_PageEmbedPix(in_box), &style, in_info, &in_box->uMediaElement.fBase.fEditorElement);
	TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));
	if (ok) {
		ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, in_box->uMediaElement.fBase.fEditorElement);
	}
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	return ok;
}


slim_bool
TSMILPageMaker_PlayAudioDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	if (!TSMILPageMaker_PlayPluginCommon(self, in_pix, in_box, in_style, slim_true))
		return slim_false;

	return TPageEditor_HideBox(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement);
}

slim_bool
TSMILPageMaker_PlayAudio(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	if (TSMILPageMaker_Class(self)->fPlayAudioProc) {
		return TSMILPageMaker_Class(self)->fPlayAudioProc(self, in_pix, in_box, in_style);
	}

	return TSMILPageMaker_PlayTextDefault(self, in_pix, in_box, in_style);
}

static slim_bool
appendActivePluginToList(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix pix;
	slim_pix *p;
	slim_bool is_first = slim_false;
	slim_pix timer_pix;

	if (!self->fActivePluginRoot) {
		self->fActivePluginRoot = TSMILPageMaker_NewItem(self, 1);
		if (!self->fActivePluginRoot) {
			return slim_false;
		}
		is_first = slim_true;
	}
	pix = TSMILPageMaker_NewItem(self, sizeof(slim_pix));
	if (!pix) {
		return slim_false;
	}
	p = TSMILPageMaker_LockItem(self, pix);
	*p = in_pix;
	TSMILPageMaker_UnlockItem(self, pix);
	if (is_first) {
		SLIM_ASSERT(!self->fPluginPollingTimerPix);
		timer_pix = TSMILPageMaker_RegisterTimer(self, slim_pix_nil, slim_nil, TSMILPageMaker_PollingInterval(self), SLIM_SMILTIMER_POLL_PLUGIN);
		if (!timer_pix)
			return slim_false;
		self->fPluginPollingTimerPix = timer_pix;
	}
	TSMILPageMaker_ChainChildLast(self, self->fActivePluginRoot, pix);

	return slim_true;
}


static slim_pix
TPageEditor_GetEmbedPix(TPageEditor *self, slim_pix in_editor_pix)
{
	slim_pix item_pix;
	slim_pix box_pix;
	TEditorItem_Element *elem;
	TEditorItem *box_item;

	elem = TPageEditor_LocateItem(self, in_editor_pix);
	box_pix = elem->fBox;
	TPageEditor_UnlocateItem(self, in_editor_pix);

	box_item = TPageEditor_LocateItem(self, box_pix);
	if (box_item->uObject.fType->fID != SLIM_EDITOR_TYPEID_INLINE) { /* ugh! */
		TPageEditor_UnlocateItem(self, box_pix);
		return slim_pix_nil;
	}
	item_pix = box_item->uInline.fParagraphItem;
	TPageEditor_UnlocateItem(self, box_pix);

	return item_pix;
}


static slim_int
TPageEditor_PluginGetValue(TPageEditor *self, slim_pix in_embed_pix, slim_int in_type, slim_int *out_value)
{
	TEditorItem *embed_box;
	TPageEmbed *page_embed;
	TNSPlugin *plugins = TPageEditor_NSPlugin(self);
	slim_int res;
	slim_pix plugin_pix;

	embed_box = TPageEditor_LocateItem(self, in_embed_pix);
	if (!embed_box) {
		TPageEditor_UnlocateItem(self, in_embed_pix);
		return SLIM_E_NOTFOUND;
	}
	page_embed = TPageDepot_LocateItem(TPageEditor_PageDepot(self), embed_box->uEmbed.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), embed_box->uEmbed.fPageEmbed);
	TPageEditor_UnlocateItem(self, in_embed_pix);

	if (!plugin_pix) {
		return SLIM_E_NOTFOUND;
	}

	res = TNSPlugin_GetValue(plugins, plugin_pix, in_type, out_value);
	if (res == SLIM_E_NOTFOUND) {
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

slim_bool
TSMILPageMaker_PluginGetValue(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int in_type, slim_int *out_value)
{
	slim_pix embed_pix;
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TSMILBox *box;
	slim_pix editor_elem_pix;
	TNSPlugin *nsplugin;
	slim_pix instance_pix;
	slim_bool is_uncertain;

	box = TSMILPageMaker_LocateItem(self, in_outline_pix);
	SLIM_ASSERT(TSMILBox_IsEmbed(box));
	if (!TSMILBox_IsPluginFound(box)) {
		TSMILPageMaker_UnlocateItem(self, in_outline_pix);
		return slim_false;
	}
	editor_elem_pix = box->uMediaElement.fBase.fEditorElement;
	TSMILPageMaker_UnlocateItem(self, in_outline_pix);

	embed_pix = TPageEditor_GetEmbedPix(editor, editor_elem_pix);
	if (!embed_pix) {
		return slim_false;
	}

	nsplugin = TSMILPageMaker_NSPlugin(self);
	instance_pix = TSMILPageMaker_PluginInstancePix(self, in_outline_pix);
	SLIM_ASSERT(instance_pix);
	is_uncertain = TNSPlugin_IsUncertainClass(nsplugin, instance_pix);
	if (is_uncertain) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}

	if (SLIM_E_OK == TPageEditor_PluginGetValue(editor, embed_pix, in_type, out_value))
		return slim_true;
	else
		return slim_false;
}

static slim_int
TPageEditor_PluginSetValue(TPageEditor *self, slim_pix in_plugin_pix, slim_int in_type, void *in_value)
{
	TEditorItem *embed_box;
	TNSPlugin *plugins = TPageEditor_NSPlugin(self);
	TPageEmbed *page_embed;
	slim_int res;
	slim_pix plugin_pix;

	embed_box = TPageEditor_LocateItem(self, in_plugin_pix);
	if (!embed_box) {
		TPageEditor_UnlocateItem(self, in_plugin_pix);
		return SLIM_E_NOTFOUND;
	}
	page_embed = TPageDepot_LocateItem(TPageEditor_PageDepot(self), embed_box->uEmbed.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), embed_box->uEmbed.fPageEmbed);
	TPageEditor_UnlocateItem(self, in_plugin_pix);

	if (!plugin_pix) {
		return SLIM_E_NOTFOUND;
	}

	res = TNSPlugin_SetValue(plugins, plugin_pix, in_type, in_value);
	if (res == SLIM_E_NOTFOUND) {
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

slim_bool
TSMILPageMaker_PluginSetValue(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int in_type, void *in_value)
{
	slim_pix embed_pix;
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TSMILBox *box;
	slim_pix editor_elem_pix;
	TNSPlugin *nsplugin;
	slim_pix instance_pix;
	slim_bool is_uncertain;

	box = TSMILPageMaker_LocateItem(self, in_outline_pix);
	SLIM_ASSERT(TSMILBox_IsEmbed(box));
	if (!TSMILBox_IsPluginFound(box)) {
		TSMILPageMaker_UnlocateItem(self, in_outline_pix);
		return slim_false;
	}
	editor_elem_pix = box->uMediaElement.fBase.fEditorElement;
	TSMILPageMaker_UnlocateItem(self, in_outline_pix);

	embed_pix = TPageEditor_GetEmbedPix(editor, editor_elem_pix);
	if (!embed_pix) {
		return slim_false;
	}

	nsplugin = TSMILPageMaker_NSPlugin(self);
	instance_pix = TSMILPageMaker_PluginInstancePix(self, in_outline_pix);
	SLIM_ASSERT(instance_pix);
	is_uncertain = TNSPlugin_IsUncertainClass(nsplugin, instance_pix);

	if (is_uncertain) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}

	if (SLIM_E_OK == TPageEditor_PluginSetValue(editor, embed_pix, in_type, in_value))
		return slim_true;
	else
		return slim_false;
}


slim_int
TSMILPageMaker_PluginSetValueAll(TSMILPageMaker *self, slim_int in_type, void *in_value)
{
	slim_bool bret;
	slim_pix entry_pix;
	slim_pix *entry;
	slim_pix box_pix;

	if (!self->fActivePluginRoot)
		return SLIM_E_OK;

	entry_pix = TSMILPageMaker_FirstChild(self, self->fActivePluginRoot);
	while (entry_pix) {
		entry = TSMILPageMaker_LocateItem(self, entry_pix);
		box_pix = *entry;
		TSMILPageMaker_UnlocateItem(self, entry_pix);
		bret = TSMILPageMaker_PluginSetValue(self, box_pix, in_type, in_value);
		if (!bret) {
			/* ignore */
		}
		entry_pix = TSMILPageMaker_NextItem(self, entry_pix);
	}

	return SLIM_E_OK;
}




slim_bool
TSMILPageMaker_IsPluginFrozen(TSMILPageMaker *self, slim_pix in_instance)
{
	TSMILBox *box;
	slim_pix pix;
	slim_pix *outline_pix;
	slim_pix embed_pix;
	TEditorItem *embed_box;
	slim_pix plugin_pix;
	TPageEmbed *page_embed;
	TPageEditor *editor;
	slim_bool res;

	SLIM_ASSERT(self->fActivePluginRoot);

	editor = TSMILPageMaker_Editor(self);
	pix = TSMILPageMaker_FirstChild(self, self->fActivePluginRoot);
	SLIM_ASSERT(pix);
	while (pix) { /* ugh! lenear search! */
		outline_pix = TSMILPageMaker_LockItem(self, pix);
		box = TSMILPageMaker_LockItem(self, *outline_pix);
		SLIM_ASSERT(TSMILBox_IsEmbed(box));
		embed_pix = TPageEditor_GetEmbedPix(editor, box->uMediaElement.fBase.fEditorElement);
		if (embed_pix) {
			embed_box = TPageEditor_LocateItem(editor, embed_pix);
			page_embed = TPageDepot_LocateItem(TPageEditor_PageDepot(editor), embed_box->uEmbed.fPageEmbed);
			plugin_pix = page_embed->fPluginPix;
			TPageDepot_UnlocateItem(TPageEditor_PageDepot(editor), embed_box->uEmbed.fPageEmbed);
			TPageEditor_UnlocateItem(editor, embed_pix);

			if (plugin_pix && plugin_pix == in_instance) {
				res = (TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_FROZEN ? slim_true : slim_false);
				TSMILPageMaker_UnlockItem(self, *outline_pix);
				TSMILPageMaker_UnlockItem(self, pix);
				return res;
			}
		}
		TSMILPageMaker_UnlockItem(self, *outline_pix);
		TSMILPageMaker_UnlockItem(self, pix);
		pix = TSMILPageMaker_NextItem(self, pix);
	}

	SLIM_ASSERT(slim_false);
	return slim_true;
}


static slim_bool
TSMILPageMaker_PeekClipBegin(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_off, slim_int *out_len)
{
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_clipBegin, out_off, out_len)){
		if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_clip_begin, out_off, out_len)){
			return slim_false;
		}
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_GetClipBeginValue(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_val)
{
	slim_offlen attr;
	slim_char *contstr;
	slim_int value;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (!TSMILPageMaker_PeekClipBegin(self, in_box, &attr.off, &attr.len)) {
		return slim_false;
	}

	if (attr.len <= 0)
		return slim_false;

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if (!slim_ss_timing_value(contstr + attr.off, attr.len, &value)) {
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}
	TSMILPageMaker_UnlocateContentString(self);

	*out_val = value;
	return slim_true;
}


static slim_bool
TSMILPageMaker_PeekClipEnd(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_off, slim_int *out_len)
{
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_clipEnd, out_off, out_len)){
		if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_clip_end, out_off, out_len)){
			return slim_false;
		}
	}
	return slim_true;
}


/* ugh! almost same as GetClipBeginValue */
static slim_bool
TSMILPageMaker_GetClipEndValue(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_val)
{
	slim_offlen attr;
	slim_char *contstr;
	slim_int value;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (!TSMILPageMaker_PeekClipEnd(self, in_box, &attr.off, &attr.len)) {
		return slim_false;
	}

	if (attr.len <= 0)
		return slim_false;

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if (!slim_ss_timing_value(contstr + attr.off, attr.len, &value)) {
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}
	TSMILPageMaker_UnlocateContentString(self);

	*out_val = value;
	return slim_true;
}

static slim_pix
TSMILPageMaker_AppendCorruptImage(TSMILPageMaker *self, slim_pix in_parent_elem_pix, slim_pix in_outline_pix, TSMILBox *in_box)
{
	slim_pix page_image_pix;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_pix editor_element_pix;
	TElementStyle image_element_style;
	slim_bool ok;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));
	SLIM_ASSERT(!TSMILBox_StateActive(in_box));
	SLIM_ASSERT(in_box->uMediaElement.fBase.fEditorElement != slim_pix_nil);
	SLIM_ASSERT(in_box->uMediaElement.fCorruptImagePix == slim_pix_nil);

	if (!TSMILPageMaker_InitStyle(self, &image_element_style, in_outline_pix, in_box, slim_true)) {
		return slim_pix_nil;
	}

	page_image_pix = TPageDepot_NewPageImageWithInclusion(depot, depot->fCorruptImageIncl, slim_pix_nil, in_outline_pix, slim_false);
	if (!page_image_pix) {
		return slim_pix_nil;
	}
	in_box->uMediaElement.fCorruptImagePix = page_image_pix;
	editor_element_pix = slim_pix_nil;	/* Ugh!: */
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendImageElement(editor, in_parent_elem_pix, &self->fBase.fBeforeThis, &image_element_style, page_image_pix, &editor_element_pix);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
	if (!ok)
		return slim_pix_nil;

	TSMILPageMaker_NeedFormatAll(self);
	return editor_element_pix;
}


static slim_pix
TSMILPageMaker_AppendCorruptImageWithAlt(TSMILPageMaker *self, slim_pix in_parent_elem_pix, slim_pix in_outline_pix, TSMILBox *in_box)
{
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	slim_offlen alt;
	slim_pix page_image_pix;
	slim_char *str;
	TString alt_text;
	slim_pix res_pix;
	slim_bool ok;

	res_pix = TSMILPageMaker_AppendCorruptImage(self, in_parent_elem_pix, in_outline_pix, in_box);

	if (res_pix == slim_pix_nil)
		return slim_pix_nil;

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_alt, &alt.off, &alt.len)) {
		page_image_pix = in_box->uTextElement.fCorruptImagePix;
		if (alt.len > 0) {
			str = TSMILPageMaker_LockContentString(self, alt.off);
			alt_text = String_NewSS(str, alt.len);
			TSMILPageMaker_UnlockContentString(self);
		} else {
			alt_text = String_NewSS(slim_nil, 0);
		}
		if (alt_text == slim_nil)
			return slim_pix_nil;	/* memory error */
		ok = TPageDepot_SetImageAltText(depot, page_image_pix, alt_text);
		TString_Delete(alt_text);
		if (!ok)
			return slim_pix_nil;	/* memory error */
	}
	return res_pix;
}


static slim_bool
TSMILPageMaker_PlayCorruptImage(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_pix corrupt_elem_pix;
	slim_bool ok;

	SLIM_ASSERT(!in_box->uMediaElement.fBase.fEditorElement);

	if (!TSMILPageMaker_PrepareMediaBox(self, in_outline_pix, in_box, in_style, &in_box->uMediaElement.fBase.fEditorElement)) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}

	corrupt_elem_pix = TSMILPageMaker_AppendCorruptImageWithAlt(self,
		in_box->uMediaElement.fBase.fEditorElement, in_outline_pix, in_box);
	if (corrupt_elem_pix == slim_pix_nil) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, in_box->uMediaElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if(!ok){
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}

	return slim_true;
}

slim_bool
TSMILPageMaker_PluginSetSoundLevel(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int *value)
{
	return TSMILPageMaker_Class(self)->fSetSoundLevelProc(self, in_outline_pix, value);
}


slim_bool
TSMILPageMaker_PeekRegionSoundLevel(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int *out_level)
{
	slim_char *contstr;
	slim_pix region_pix;
	slim_int value, unit;
	TSMILBox *region_box;

	SLIM_ASSERT(TSMILBox_IsEmbed(in_box));

	region_pix = TSMILPageMaker_GetRegionPix(self, in_box);
	if (region_pix == slim_pix_nil) {
		return slim_false;
	}

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	region_box = TSMILPageMaker_LocateItem(self, region_pix);
	if (!TSMILPageMaker_FindLengthAttr(self, region_box, contstr, SLIM_TKID_SMILAT_soundLevel, &value, &unit)) {
		TSMILPageMaker_UnlocateItem(self, region_pix);
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}
	TSMILPageMaker_UnlocateItem(self, region_pix);
	TSMILPageMaker_UnlocateContentString(self);

	if (unit != SLIM_STYLE_UNIT_PERCENT || value < 0) {
		return slim_false;
	}

	*out_level = value;
	return slim_true;
}

slim_int
TSMILPageMaker_RegionSoundAlign(TSMILPageMaker *self, slim_pix in_box_pix, slim_int *out_align)
{
	slim_int err;
	slim_pix region_box_pix;
	TSMILBox *box;
	TSMILBox *region_box;
	slim_bool found;
	slim_int off, len;
	slim_char *s;

	box = TSMILPageMaker_LockItem(self, in_box_pix);
	region_box_pix = TSMILPageMaker_GetRegionPix(self, box);
	TSMILPageMaker_UnlockItem(self, in_box_pix);

	if (slim_pix_nil == region_box_pix)
		return SLIM_E_NOTFOUND;

	region_box = TSMILPageMaker_LockItem(self, region_box_pix);
	found = TSMILPageMaker_FindAttribute(self, region_box, SLIM_TKID_SMILAT_soundAlign, &off, &len);
	TSMILPageMaker_UnlockItem(self, region_box_pix);

	if (!found)
		return SLIM_E_NOTFOUND;

	err = SLIM_E_OK;
	s = TSMILPageMaker_LocateContentString(self, off);
	if (slim_ss_streq_ss(s, len, SLIM_T("both"), 4)) {
		*out_align = SLIM_SMIL_SOUNDALIGN_BOTH;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("left"), 4)) {
		*out_align = SLIM_SMIL_SOUNDALIGN_LEFT;
	} else if (slim_ss_streq_ss(s, len, SLIM_T("right"), 5)) {
		*out_align = SLIM_SMIL_SOUNDALIGN_RIGHT;
	} else {
		err = SLIM_E_NOTFOUND;
	}
	TSMILPageMaker_UnlocateContentString(self);

	return err;
}

/* TODO: call from RewindAnimation */
static slim_bool
TSMILPageMaker_ResetImageIncl(TSMILPageMaker *self, slim_pix in_incl_pix, TPageInclusion_Image *in_incl)
{
	SLIM_ASSERT(in_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE);

	if (in_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE))
		return slim_true;

	in_incl->fFlag &= ~SLIM_IMAGEINC_DISPLAYPERMITTED;

	if (!TPageDepot_DeleteOutsidePixmap(TSMILPageMaker_PageDepot(self), in_incl_pix, slim_nil, slim_false)) {
		/* ignore */
	}
	return slim_true;
}

static slim_bool
TSMILPageMaker_ResetAllImageIncl(TSMILPageMaker *self)
{
	slim_bool res;
	TPageDepot *depot;
	slim_pix incl_pix, next_pix;
	TPageInclusion *incl;

	depot = TSMILPageMaker_PageDepot(self);
	if (!depot->fPageInclusionList)
		return slim_true;

	incl_pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
	while (incl_pix) {
		incl = TPageDepot_LockItem(depot, incl_pix);
		res = slim_true;
		if (incl->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			res = TSMILPageMaker_ResetImageIncl(self, incl_pix, (TPageInclusion_Image *)incl);
		}
		next_pix = TPageDepotItem_NextItem(incl);
		TPageDepot_UnlockItem(depot, incl_pix);
		if (!res)
			return slim_false;
		incl_pix = next_pix;
	}

	return slim_true;
}

static slim_bool
TSMILPageMaker_MakeSrcURLString(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_offlen *in_src, TURLString *out_url)
{
	slim_int err;
	TPageOutline *outline;

	*out_url = slim_nil;
	outline = TSMILPageMaker_Outline(self);
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
		in_contstr + in_src->off, in_src->len,
		TPageOutline_ContentStringCharSet(outline),
		TPageOutline_OriginalCharSet(outline),
		TSMILPageMaker_SchemeInfoClass(self), out_url, slim_nil);
	if (err != SLIM_E_OK) {
		return slim_false;
	}

	return slim_true;
}


/* TRect -> WIDTH,HEIGHT */
static slim_bool
TSMILPageMaker_MakeRootLayoutString(TSMILPageMaker *self, TString *out_str)
{
	TStringFormatCookie cookie;
	TString str;
	slim_bool ok;

	SLIM_ASSERT(self->fRootLayout.fX == 0 && self->fRootLayout.fY == 0);

	str = String_NewSS(slim_nil, 0);
	if (!str) {
		return slim_false;
	}

	TString_ContinueFormat(str, &cookie, 0);
	ok = TString_FormatInt(str, &cookie, self->fRootLayout.fWidth);
	ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
	ok = ok && TString_FormatInt(str, &cookie, self->fRootLayout.fHeight);
	TString_EndFormat(str, &cookie);

	if (ok) {
		*out_str = str;
		return slim_true;
	}
	TString_Delete(str);
	return slim_false;
}


/* TRect -> "WIDTH,HEIGHT,X,Y" */
static slim_bool
TSMILPageMaker_MakeNoDrawAreaString(TSMILPageMaker *self, TString *out_str)
{
	TStringFormatCookie cookie;
	TString str;
	slim_bool ok;
	TRect *rect;

	rect = &(self->fNoDrawArea);

	str = String_NewSS(slim_nil, 0);
	if (!str) {
		return slim_false;
	}

	TString_ContinueFormat(str, &cookie, 0);
	ok = TString_FormatInt(str, &cookie, rect->fWidth);
	ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
	ok = ok && TString_FormatInt(str, &cookie, rect->fHeight);
	ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
	ok = ok && TString_FormatInt(str, &cookie, rect->fX);
	ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
	ok = ok && TString_FormatInt(str, &cookie, rect->fY);
	TString_EndFormat(str, &cookie);

	if (ok) {
		*out_str = str;
		return slim_true;
	}
	TString_Delete(str);
	return slim_false;
}


static slim_int
TSMILPageMaker_GetInitSoundLevel(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int res;
	slim_int value;
	TStyleTuple tuple;

	res = SLIM_SMIL_DEFAULT_SOUND_LEVEL;
	if (TSMILPageMaker_PeekRegionSoundLevel(self, in_pix, in_box, &value)) {
		res = value;
	}

	if (TSMILPageMaker_FindImmediateAnimateFrom(self, in_pix, in_box, SLIM_TKID_SMILAT_soundLevel, &tuple)) {
		SLIM_ASSERT(tuple.uScalar.fName == SLIM_STYLE_NAME_ANON);
		SLIM_ASSERT(tuple.uScalar.fType == SLIM_STYLE_TUPLE_INTEGER);
		res = tuple.uScalar.u.Integer;
	}
	return res;
}

static slim_int
TSMILPageMaker_GetInitSoundAlign(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int res;
	slim_int err;

	res = SLIM_SMIL_SOUNDALIGN_BOTH;
	err = TSMILPageMaker_RegionSoundAlign(self, in_pix, &res);
	if (SLIM_E_OK != err)
		res = SLIM_SMIL_SOUNDALIGN_BOTH;

	return res;
}

static void
TSMILEmbedInfo_Initialize(TSMILEmbedInfo *self)
{
	slim_memset(self, 0, sizeof(TSMILEmbedInfo));
	TPageEmbedInfo_Initialize(&self->fBase);
}

static slim_bool
TSMILEmbedInfo_Alloc(TSMILEmbedInfo *self)
{
	if (!TPageEmbedInfo_Alloc(&self->fBase))
		return slim_false;
	self->fSMILInfoLen = 0;
	return slim_true;
}

static void
TSMILEmbedInfo_Finalize(TSMILEmbedInfo *self)
{
	TPageEmbedInfo_Finalize(&self->fBase);
	if (self->fSrcURL)
		TURLString_Delete(self->fSrcURL);
	if (self->fClipBeginStr)
		TString_Delete(self->fClipBeginStr);
	if (self->fClipEndStr)
		TString_Delete(self->fClipEndStr);
	if (self->fSysSoundVolumeStr)
		TString_Delete(self->fSysSoundVolumeStr);
	if (self->fSoundLevelStr)
		TString_Delete(self->fSoundLevelStr);
	if (self->fSoundAlignStr)
		TString_Delete(self->fSoundAlignStr);
	if (self->fRootLayoutStr)
		TString_Delete(self->fRootLayoutStr);
	if (self->fNoDrawAreaStr)
		TString_Delete(self->fNoDrawAreaStr);
	slim_memset(self, 0, sizeof(TSMILEmbedInfo));
}

static slim_int
TSMILEmbedInfo_PrepareSMILInfo(TSMILEmbedInfo *self, TSMILPageMaker *in_pmaker, slim_pix in_pix, TSMILBox *in_box)
{
	slim_offlen src;
	TURLString src_url;
	slim_int clip_begin, clip_end;
	slim_int sound_volume;
	slim_int sound_level;
	slim_int sound_align;
	TString root_layout_str;
	TString no_draw_area_str;
	slim_char *contstr;
	TStringFormatCookie cookie;
	slim_bool bret;

	/* src */
	if (TSMILPageMaker_FindAttribute(in_pmaker, in_box, SLIM_TKID_SMILAT_src, &src.off, &src.len)) {
		src_url = slim_nil;
		contstr = TSMILPageMaker_LockContentString(in_pmaker, 0);
		if (!TSMILPageMaker_MakeSrcURLString(in_pmaker, in_box, contstr, &src, &src_url)) {
			TSMILPageMaker_UnlockContentString(in_pmaker);
			return SLIM_E_NOMEM;
		}
		self->fSrcURL = src_url;
		TSMILPageMaker_UnlockContentString(in_pmaker);
	}

	/* clipBegin */
	if (TSMILPageMaker_GetClipBeginValue(in_pmaker, in_box, &clip_begin)) {
		self->fClipBeginStr = String_NewSS(slim_nil, 0);
		if (!self->fClipBeginStr)
			return SLIM_E_NOMEM;
		TString_ContinueFormat(self->fClipBeginStr, &cookie, 0);
		bret = TString_FormatInt(self->fClipBeginStr, &cookie, clip_begin);
		TString_EndFormat(self->fClipBeginStr, &cookie);
		if (!bret)
			return SLIM_E_NOMEM;
	}

	/* clipEnd */
	if (TSMILPageMaker_GetClipEndValue(in_pmaker, in_box, &clip_end)) {
		self->fClipEndStr = String_NewSS(slim_nil, 0);
		if (!self->fClipEndStr)
			return SLIM_E_NOMEM;
		TString_ContinueFormat(self->fClipEndStr, &cookie, 0);
		bret = TString_FormatInt(self->fClipEndStr, &cookie, clip_end);
		TString_EndFormat(self->fClipEndStr, &cookie);
		if (!bret)
			return SLIM_E_NOMEM;
	}

	/* system sound volume */
	sound_volume = TSMILPageMaker_Class(in_pmaker)->fSoundVolume;
	self->fSysSoundVolumeStr = String_NewSS(slim_nil, 0);
	if (!self->fSysSoundVolumeStr)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(self->fSysSoundVolumeStr, &cookie, 0);
	bret = TString_FormatInt(self->fSysSoundVolumeStr, &cookie, sound_volume);
	TString_EndFormat(self->fSysSoundVolumeStr, &cookie);
	if (!bret)
		return SLIM_E_NOMEM;

	/* soundLevel */
	sound_level = TSMILPageMaker_GetInitSoundLevel(in_pmaker, in_pix, in_box);
	self->fSoundLevelStr = String_NewSS(slim_nil, 0);
	if (!self->fSoundLevelStr)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(self->fSoundLevelStr, &cookie, 0);
	bret = TString_FormatInt(self->fSoundLevelStr, &cookie, sound_level);
	TString_EndFormat(self->fSoundLevelStr, &cookie);
	if (!bret)
		return SLIM_E_NOMEM;

	/* soundAlign */
	sound_align = TSMILPageMaker_GetInitSoundAlign(in_pmaker, in_pix, in_box);
	self->fSoundAlignStr = String_NewSS(slim_nil, 0);
	if (!self->fSoundAlignStr)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(self->fSoundAlignStr, &cookie, 0);
	bret = TString_FormatInt(self->fSoundAlignStr, &cookie, sound_align);
	TString_EndFormat(self->fSoundAlignStr, &cookie);
	if (!bret)
		return SLIM_E_NOMEM;

	/* root-layout */
	root_layout_str = slim_nil;
	if (!TSMILPageMaker_MakeRootLayoutString(in_pmaker, &root_layout_str)) {
		return SLIM_E_NOMEM;
	}
	self->fRootLayoutStr = root_layout_str;

	/* no draw area */
	no_draw_area_str = slim_nil;
	if (TSMILPageMaker_HasNoDrawArea(in_pmaker)) {
		if (!TSMILPageMaker_MakeNoDrawAreaString(in_pmaker, &no_draw_area_str)) {
			return SLIM_E_NOMEM;
		}
		self->fNoDrawAreaStr = no_draw_area_str;
	}
	return SLIM_E_OK;
}

static void
TSMILEmbedInfo_CollectSMILInfo(TSMILEmbedInfo *self)
{
	slim_char *dest;
	slim_int vlen, dlen;

	dest = self->fBase.fAttr;

	/* src */
	if (self->fSrcURL) {
		if (self->fBase.fArgn) {
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		}
		vlen = slim_format_cs(dest, SLIM_T(SMIL_SRC_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_fs(dest, self->fSrcURL);
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* clipBegin */
	if (self->fClipBeginStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_CLIPBEGIN_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fClipBeginStr);
		if (dest)
			dest += vlen;

		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* clipEnd */
	if (self->fClipEndStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_CLIPEND_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fClipEndStr);
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* system sound volume */
	if (self->fSysSoundVolumeStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_SYSTEM_SOUND_VOLUME_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fSysSoundVolumeStr);
		if (dest)
			dest += vlen;

		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* soundLevel */
	if (self->fSoundLevelStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_SOUND_LEVEL_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fSoundLevelStr);
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* soundAlign */
	if (self->fSoundAlignStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_SOUND_ALIGN_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fSoundAlignStr);
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* root-layout */
	if (self->fRootLayoutStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_ROOT_LAYOUT_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fRootLayoutStr);
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}

	/* no draw area */
	if (self->fNoDrawAreaStr) {
		if (self->fBase.fArgn)
			self->fBase.fArgn[self->fBase.fArgc] = dest;
		vlen = slim_format_cs(dest, SLIM_T(SMIL_NO_DRAW_AERA_NAME));
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = dest;
		vlen = slim_format_ts(dest, self->fNoDrawAreaStr);
		if (dest)
			dest += vlen;
		dlen = slim_format_char(dest, SLIM_C('\0'));
		if (dest)
			dest += dlen;
		self->fBase.fAttrLen += vlen + dlen;
		self->fSMILInfoLen += vlen + dlen;

		self->fBase.fArgc++;
	}
}

/* similar to TPageEmbedInfo_CollectHTMLParam */
static void
TSMILEmbedInfo_CollectSMILParam(TSMILEmbedInfo *self, TSMILPageMaker *in_pmaker, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int vlen, dlen;
	slim_int charset;
	TSMILParser *parser;
	slim_pix param_pix;
	TSMILMediaParam *param;
	slim_char *contstr;
	slim_char *dest;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (slim_pix_nil == in_box->uMediaElement.fParamList)
		return;

	if (self->fBase.fAttr)
		dest = self->fBase.fAttr + self->fSMILInfoLen;
	else
		dest = slim_nil;
	charset = TPageOutline_ContentStringCharSet(TSMILPageMaker_Outline(in_pmaker));
	parser = TSMILPageMaker_Parser(in_pmaker);

	contstr = TSMILPageMaker_LockContentString(in_pmaker, 0);

	param_pix = TSMILPageMaker_FirstChild(in_pmaker, in_box->uMediaElement.fParamList);

	if (param_pix != slim_pix_nil) {
		if (dest) {
			if (self->fBase.fArgn) {
				self->fBase.fArgn[self->fBase.fArgc] = dest;
			}
		}
		vlen = slim_format_ss(dest, SLIM_T("PARAM"), 5 + 1 /* \0 */);
		if (dest)
			dest += vlen;
		self->fBase.fAttrLen += vlen;
		if (self->fBase.fArgv)
			self->fBase.fArgv[self->fBase.fArgc] = slim_nil;
		self->fBase.fArgc++;
	}

	while (param_pix != slim_pix_nil) {
		slim_offlen name, value;

		param = TSMILPageMaker_LocateItem(in_pmaker, param_pix);
		name = param->fName;
		value = param->fValue;

		if (name.len > 0) {
			vlen = TContentParser_FormatCDATA(&parser->fBase, dest, contstr + name.off, name.len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */);
			if (dest) {
				if (self->fBase.fArgn) {
					self->fBase.fArgn[self->fBase.fArgc] = dest;
					dest += vlen;
				}
			}
			dlen = slim_format_char(dest, SLIM_C('\0'));
			if (dest)
				dest += dlen;
			self->fBase.fAttrLen += vlen + dlen;

			if (value.len > 0) {
				vlen = TContentParser_FormatCDATA(&parser->fBase, dest, contstr + value.off, value.len, charset, charset, SLIM_CDATAFMT_CASE_PRESERVE /* Ugh!: */);
				if (dest) {
					if (self->fBase.fArgv) {
						self->fBase.fArgv[self->fBase.fArgc] = dest;
						dest += vlen;
					}
				}
				dlen = slim_format_char(dest, SLIM_C('\0'));
				if (dest)
					dest += dlen;
				self->fBase.fAttrLen += vlen + dlen;
			} else {
				if (dest) {
					if (self->fBase.fArgv) {
						self->fBase.fArgv[self->fBase.fArgc] = slim_nil;
					}
				}
			}
			self->fBase.fArgc++;
		}
		TSMILPageMaker_UnlocateItem(in_pmaker, param_pix);
		param_pix = TSMILPageMaker_NextItem(in_pmaker, param_pix);
	}

	TSMILPageMaker_UnlockContentString(in_pmaker);
}

static slim_bool
TSMILPageMaker_IsPluginInstanceCreated(TSMILPageMaker *self, TSMILBox *in_box)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TEditorItem *embed_box;
	TPageEmbed *page_embed;
	slim_pix plugin_pix;
	slim_pix embed_pix;

	SLIM_ASSERT(TSMILBox_IsEmbed(in_box));

	if (!TSMILBox_IsPluginFound(in_box))
		return slim_false;
	if (!in_box->uMediaElement.fBase.fEditorElement)
		return slim_false;

	embed_pix = TPageEditor_GetEmbedPix(editor, in_box->uEmbedElement.fBase.fEditorElement);
	if (!embed_pix)
		return slim_false;

	embed_box = TPageEditor_LocateItem(editor, embed_pix);
	if (!embed_box) {
		TPageEditor_UnlocateItem(editor, embed_pix);
		return slim_false;
	}
	page_embed = TPageDepot_LocateItem(TPageEditor_PageDepot(editor), embed_box->uEmbed.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(editor), embed_box->uEmbed.fPageEmbed);
	TPageEditor_UnlocateItem(editor, embed_pix);

	if (!plugin_pix) {
		return slim_false;
	}

	return slim_true;
}

static TString
TSMILPageMaker_MakeEmbedMIMETypeStr(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	TString str;
	TPageDepot *depot;
	slim_pix incl_pix;
	slim_bool has_type, has_src;
	slim_int src_off, src_len;
	slim_int type_off, type_len;
	slim_char *s;
	TPageInclusion *incl;
	slim_int type;
	slim_char *type_cs;

	depot = TSMILPageMaker_PageDepot(self);

	has_src = TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &src_off, &src_len);
	if (!has_src) {
		return slim_nil;
	}
	has_type = TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_type, &type_off, &type_len);

	if (has_type) {
		s = TSMILPageMaker_LockContentString(self, type_off);
		str = String_NewSS(s, type_len);
		TSMILPageMaker_UnlockContentString(self);
		return str;
	}

	type = SLIM_MIME_UNKNOWN;
	incl_pix = TSMILBox_InclusionPix(in_box);
	if (slim_pix_nil != incl_pix) {
		incl = TPageDepot_LocateItem(depot, incl_pix);
		type = TContent_ContentType(incl->fContent);
		TPageDepot_UnlocateItem(depot, incl_pix);
	}

	if (SLIM_MIME_UNKNOWN == type || SLIM_MIME_UNCERTAIN == type) {
		s = TSMILPageMaker_LockContentString(self, src_off);
		type = TSMILPageMaker_FindMIMEIDFromURLSS(self, s, src_len);
		TSMILPageMaker_UnlockContentString(self);
	}

	type_cs = MIMEInfo_IDToCS(TSMILPageMaker_MIMEInfoClass(self), type);
	str = String_NewCS(type_cs);
	return str;
}

static slim_bool
TSMILPageMaker_PlayPluginCommon(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style, slim_bool in_hidden)
{
	slim_bool ok;
	slim_int iret;
	TSMILEmbedInfo info;
	slim_char *contstr;
	slim_offlen src;
	TString type_str;
	TPageDepot *depot;
	slim_pix incl_pix;
	TPageInclusion_NPStream *incl;
	slim_int state;
	TPageEmbed *page_embed;
	slim_pix page_embed_pix;

	if (!TSMILBox_IsPluginFound(in_box)) {
		if(!in_hidden)
			return TSMILPageMaker_PlayCorruptImage(self, in_pix, in_box, in_style);
		SLIM_DP(("no audio"));
		if (!TSMILPageMaker_PlayCorruptImage(self, in_pix, in_box, in_style)) /* ugh! */
			return slim_false;
		return TPageEditor_HideBox(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement);
	}

	TSMILEmbedInfo_Initialize(&info);
	iret = TSMILEmbedInfo_PrepareSMILInfo(&info, self, in_pix, in_box);
	if (SLIM_E_OK != iret) {
		TSMILEmbedInfo_Finalize(&info);
		return slim_false;
	}
	TSMILEmbedInfo_CollectSMILInfo(&info);
	TSMILEmbedInfo_CollectSMILParam(&info, self, in_pix, in_box);

	TSMILEmbedInfo_Alloc(&info);

	info.fBase.fHidden = in_hidden;
	contstr = TSMILPageMaker_LockContentString(self, 0);
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_src, &src.off, &src.len) && src.off >= 0) {
		slim_split_ss ss[SLIM_SPLITURL_SPLITS];
		URLSchemeInfo_SplitURL(TSMILPageMaker_SchemeInfoClass(self),
			contstr + src.off, src.len, ss);
		info.fBase.fSrc.s = ss[SLIM_SPLITURL_PATH].s;
		info.fBase.fSrc.len = ss[SLIM_SPLITURL_PATH].len;
	}

	type_str = TSMILPageMaker_MakeEmbedMIMETypeStr(self, in_pix, in_box);
	if (!type_str) {
		info.fBase.fType.s = slim_nil;
		info.fBase.fType.len = 0;
	} else {
		info.fBase.fType.s = TString_Lock(type_str);
		info.fBase.fType.len = TString_Length(type_str);
	}

	TSMILPageMaker_UnlockContentString(self);
	TSMILEmbedInfo_CollectSMILInfo(&info);
	TSMILEmbedInfo_CollectSMILParam(&info, self, in_pix, in_box);

	if (!TSMILPageMaker_Class(self)->fPluginNoIncl) {
		depot = TSMILPageMaker_PageDepot(self);
		incl_pix = TSMILBox_InclusionPix(in_box);
		if (slim_pix_nil != incl_pix) {
			incl = TPageDepot_LocateItem(depot, incl_pix);
			state = incl->fState;
			TPageDepot_UnlocateItem(depot, incl_pix);
			if (SLIM_NPSTREAMINC_NEWSTREAM != state) {
				iret = TSMILPageMaker_ReRequestNPStream(self, in_pix, in_box);
				if (SLIM_E_OK != iret) {
					TSMILEmbedInfo_Finalize(&info);
					if (type_str) {
						TString_Unlock(type_str);
						TString_Delete(type_str);
					}
					return slim_false;
				}
			}
		}
	}

	depot = TSMILPageMaker_PageDepot(self);
	page_embed_pix = TSMILBox_PageEmbedPix(in_box);
	if (page_embed_pix) {
		page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
		page_embed->fEmbedFlag = SLIM_FLAG_NONE;
		TPageDepot_UnlocateItem(depot, page_embed_pix);
	}

	ok =TSMILPageMaker_AppendEmbedCommon(self, in_pix, in_box, in_style, &info.fBase);
	TSMILEmbedInfo_Finalize(&info);
	if (type_str) {
		TString_Unlock(type_str);
		TString_Delete(type_str);
	}
	if (!ok)
		return slim_false;

	SLIM_ASSERT(in_box->uMediaElement.fBase.fEditorElement);

	TSMILPageMaker_NeedFormatAll(self);

	if (!appendActivePluginToList(self, in_pix)) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	TSMILBox_SetActive(in_box);

	return slim_true;
}

static slim_bool
TSMILPageMaker_PlayVideo(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	return TSMILPageMaker_PlayPluginCommon(self, in_pix, in_box, in_style, slim_false);
}


static slim_bool
TSMILPageMaker_PlayAnimation(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	if (TSMILBox_IsEmbedAnimation(in_box)) {
		return TSMILPageMaker_PlayPluginCommon(self, in_pix, in_box, in_style, slim_false);
	} else {
		return TSMILPageMaker_PlayImage(self, in_pix, in_box, in_style);
	}
}


/* register event related */
static slim_pix
TSMILPageMaker_GetListenerListPix(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_char *s;
	slim_int off, len;
	slim_pix pix;

	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_id, &off, &len)){
		return slim_pix_nil;
	}

	SLIM_ASSERT(off > 0);
	s = TSMILPageMaker_LockContentString(self, off);
	pix = TSMILPageMaker_FindTimingValueSS(self, s, len);
	TSMILPageMaker_UnlockContentString(self);
	return pix;
}


static void
TSMILPageEventListener_Timing_TidyProc(TPageEventListener_CallBack* in_listener)
{
	/* do nothing */
}


static void
TSMILPageEventListener_Timing_HandleProc(TPageDepot *depot, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	TPageEventListener_HandleProcCommon(depot, in_listener_pix, in_listener, in_event);
}


static slim_int
TTimingValueItem_AcceptFlag(TTimingValueItem *self, TSMILPageMaker *in_pmaker)
{
	slim_char *s;
	slim_int res;
	s = TSMILPageMaker_LocateContentString(in_pmaker, self->fEvent.off);
	if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("activateEvent"), 13)){
		res = SLIM_PAGEEVENT_TYPEID_ACTIVATE;
	} else if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("focusInEvent"), 12)){
		res = SLIM_PAGEEVENT_TYPEID_FOCUS;
	} else if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("focusOutEvent"), 13)){
		res = SLIM_PAGEEVENT_TYPEID_BLUR;
	} else if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("begin"), 5)){
		res = SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN;
	} else if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("end"), 3)){
		res = SLIM_PAGEEVENT_TYPEID_SMIL_END;
	} else if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("beginEvent"), 10)){
		res = SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN;
	} else if(slim_ss_streq_ss(s, self->fEvent.len, SLIM_T("endEvent"), 8)){
		res = SLIM_PAGEEVENT_TYPEID_SMIL_END;
	} else {
		res = SLIM_PAGEEVENT_TYPEID_NONE;
	}
	TSMILPageMaker_UnlocateContentString(in_pmaker);
	return res;
}

static slim_pix
TSMILPageMaker_NewCallBackListenerFromValue(TSMILPageMaker *self, TTimingValueItem *in_value, slim_bool *out_need_focus)
{
	slim_pix listener_pix;
	TPageDepot *depot;
	TSMILPageEventListener_Timing *listener;
	slim_int accept_flag;

	depot = TSMILPageMaker_PageDepot(self);
	accept_flag = TTimingValueItem_AcceptFlag(in_value, self);
	if (accept_flag == SLIM_PAGEEVENT_TYPEID_NONE) {
		return slim_pix_nil;
	}
	listener_pix = TPageDepot_NewCallBackListener(depot,
						      accept_flag, SLIM_FLAG_NONE,
			TSMILPageEventListener_Timing_HandleProc,
			TSMILPageEventListener_Timing_TidyProc,
			sizeof(TSMILPageEventListener_Timing));
	if(!listener_pix){
		return slim_pix_nil;
	}

	listener = TPageDepot_LockItem(depot, listener_pix);
	listener->fTidyWhenDelete = slim_false;
	if(HaveInt(in_value)){
		listener->fOffsetSec = in_value->fInt;
	}else {
		listener->fOffsetSec = 0;
	}

	SLIM_ASSERT((in_value->fAtrID == SLIM_TKID_SMILAT_begin) || (in_value->fAtrID == SLIM_TKID_SMILAT_end));

	listener->fAtrID = in_value->fAtrID;
	listener->fListenElem = in_value->fReceiver;

	TPageDepot_UnlockItem(depot, listener_pix);
	if(accept_flag == SLIM_PAGEEVENT_TYPEID_ACTIVATE ||
		accept_flag == SLIM_PAGEEVENT_TYPEID_BLUR ||
		accept_flag == SLIM_PAGEEVENT_TYPEID_FOCUS)
		*out_need_focus = slim_true;
	return listener_pix;
}

static slim_bool
TSMILPageMaker_AddEventListener(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_pix in_evt_pix, TTimingValueItem *in_value, slim_bool *out_need_focus)
{
	slim_pix listener_pix;
	TPageDepot *depot;

	depot = TSMILPageMaker_PageDepot(self);
	listener_pix = TSMILPageMaker_NewCallBackListenerFromValue(self, in_value, out_need_focus);
	if(!listener_pix)
		return slim_false;
	TPageDepot_AppendEventListener(depot, in_evt_pix, listener_pix);

	return slim_true;
}


static slim_bool
TSMILPageMaker_AddTargetAndListener(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_pix in_target_root_pix)
{
	TTimingValueItem *value;
	TTimingValueDB *db;
	slim_pix pix, evt_pix, listener_pix;
	slim_bool res, need_focus;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	TPageEventTarget *target;
	slim_pix deb;
	slim_char *s;

	TEditorItem_Element *item;

	need_focus = slim_false;
	deb = TSMILPageMaker_GetEditorPix(self, in_pix);
	if (deb == slim_pix_nil) {
		return slim_false;
	}
	evt_pix = TPageEditor_ElementEventTarget(TSMILPageMaker_Editor(self), deb, in_pix);
	if (evt_pix == slim_pix_nil) {
		return slim_false;
	}

	db = TSMILPageMaker_TimingValueDB(self);
	pix = TTimingValueDB_FirstChild(db, in_target_root_pix);
	while (slim_pix_nil != pix) {
		value = TTimingValueDB_LockItem(db, pix);
		s = TSMILPageMaker_LockContentString(self, 0);
		if (slim_ss_streq_cs(value->fEvent.off + s, value->fEvent.len, SLIM_T("repeat")))
			/* repeat-value will be handled in SMILPageMaker */
			res = slim_true;
		else
			res = TSMILPageMaker_AddEventListener(self, in_pix, in_box, evt_pix, value, &need_focus);
		TSMILPageMaker_UnlockContentString(self);
		if(!res){
			TTimingValueDB_UnlockItem(db, pix);
			return slim_false;
		}

		TTimingValueDB_UnlockItem(db, pix);
		pix = TTimingValueDB_Next(db, pix);
	}
	if (need_focus && !TSMILBox_IsAudio(in_box)) {
		target = TPageDepot_LocateItem(depot, evt_pix);
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_BLOCK;
		TPageDepot_UnlocateItem(depot, evt_pix);
		item = TPageEditor_LockItem(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement);
		listener_pix = TPageDepot_SMILNewObserveStateListener(depot, SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, item->fElementStyle);
		TPageEditor_UnlockItem(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement);
		if(slim_pix_nil == listener_pix)
			return slim_false;
		TPageDepot_AppendEventListener(depot, evt_pix, listener_pix);
	}
	return slim_true;
}

static slim_bool
TSMILPageMaker_RegionHasMedia(TSMILPageMaker* self, slim_pix in_box_pix, TSMILBox *in_box)
{
	slim_bool res;
	TPageEditor *editor;
	slim_int tkid;
	slim_pix elem_pix;
	slim_pix med_elem_pix;

	editor = TSMILPageMaker_Editor(self);
	SLIM_ASSERT(TSMILBox_IsMedia(in_box));
	tkid = TSMILBox_SMIL_TKID(in_box);
	elem_pix = in_box->uElement.fBase.fEditorElement;

	if (!elem_pix) {
		return slim_false;
	}

	res = slim_false;
	switch (tkid) {
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		med_elem_pix = TPageEditor_FirstChild(editor, elem_pix);
		res = med_elem_pix ? slim_true : slim_false;
		break;
	case SLIM_TKID_SMILEL_animation:
		if (TSMILBox_IsEmbedAnimation(in_box) && TSMILBox_IsPluginFound(in_box)) {
			res = slim_true;
		} else {
			med_elem_pix = TPageEditor_FirstChild(editor, elem_pix);
			res = med_elem_pix ? slim_true : slim_false;
		}
		break;
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_audio:
		if (TSMILBox_IsPluginFound(in_box)) {
			res = slim_true;
		} else {
			med_elem_pix = TPageEditor_FirstChild(editor, elem_pix);
			res = med_elem_pix ? slim_true : slim_false;
		}
		break;
	case SLIM_TKID_SMILEL_ref:
		res = slim_false; /* not supported */
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	}

	return res;
}

static slim_bool
TSMILPageMaker_CheckTargetAndListener(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix root_pix;
	slim_pix parent_pix;
	TSMILBox *parent_box;
	slim_bool res;

	root_pix = TSMILPageMaker_GetListenerListPix(self, in_pix, in_box);
	if(slim_pix_nil == root_pix){
		return slim_true;
	}

	if (!TSMILPageMaker_RegionHasMedia(self, in_pix, in_box)) {
		return slim_true;
	}

	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	if (parent_pix) {
		parent_box = TSMILPageMaker_LockItem(self, parent_pix);
		if (TSMILBox_IsA(parent_box)) {
			res = TSMILPageMaker_AddTargetAndListener(self, parent_pix, parent_box, root_pix);
		} else {
			res = TSMILPageMaker_AddTargetAndListener(self, in_pix, in_box, root_pix);
		}
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return res;
	}

	return TSMILPageMaker_AddTargetAndListener(self, in_pix, in_box, root_pix);
}

/* legacy */
slim_int
TSMILPageMaker_FireRepeatEvent(TSMILPageMaker *self, slim_pix in_pix, slim_int in_iteration)
{
	slim_bool ok = slim_true;
	TTimingValueDB *db;
	TTimingValueItem *value;
	slim_pix root_pix;
	slim_pix listener_pix;
	TSMILBox *box;
	slim_char *s;
	slim_bool is_repeat;
	slim_int offset;
	slim_pix box_pix;
	slim_pix timer_pix;

	db = TSMILPageMaker_TimingValueDB(self);
	box = TSMILPageMaker_LockItem(self, in_pix);
	root_pix = TSMILPageMaker_GetListenerListPix(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);

	if (slim_pix_nil == root_pix)
		return SLIM_E_OK;

	listener_pix = TTimingValueDB_FirstChild(db, root_pix);
	while (listener_pix){
		value = TTimingValueDB_LockItem(db, listener_pix);
		s = TSMILPageMaker_LocateContentString(self, 0);
		is_repeat = slim_ss_streq_cs(value->fEvent.off + s, value->fEvent.len, SLIM_T("repeat"));
		TSMILPageMaker_UnlocateContentString(self);
		if (is_repeat) {
			if (in_iteration == value->fRepeatIteration) {
				offset = value->fInt;
				box_pix = value->fReceiver;
				box = TSMILPageMaker_LockItem(self, box_pix);
				switch (value->fAtrID) {
				case SLIM_TKID_SMILAT_begin:
					timer_pix = TSMILPageMaker_RegisterTimer(self, box_pix, box, offset, SLIM_SMILTIMER_BEGIN_EVENT_OFFSET);
					ok = (slim_pix_nil != timer_pix) ? slim_true : slim_false;
					break;
				case SLIM_TKID_SMILAT_end:
					timer_pix = TSMILPageMaker_RegisterTimer(self, box_pix, box, offset, SLIM_SMILTIMER_END_EVENT_OFFSET);
					ok = (slim_pix_nil != timer_pix) ? slim_true : slim_false;
					break;
				default:
					ok = slim_false;
					SLIM_ASSERT(slim_false);
					break;
				}
				TSMILPageMaker_UnlockItem(self, box_pix);
			}
		}
		TTimingValueDB_UnlockItem(db, listener_pix);
		listener_pix = TTimingValueDB_Next(db, listener_pix);
	}

	if (!ok) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TSMILPageMaker_PeekMin(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_char *contstr;
	slim_int off, len;
	slim_int min = 0;
	slim_int value;

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_min, &off, &len)){
		if (len <= 0)
			return 0;
		contstr = TSMILPageMaker_LocateContentString(self, off);
		if (!slim_ss_timing_value(contstr, len, &value)) {
			TSMILPageMaker_UnlocateContentString(self);
			return 0;
		}
		min = value;
		TSMILPageMaker_UnlocateContentString(self);
	}
	return min;
}

static slim_bool
TSMILPageMaker_RewindAnimation(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TPageDepot *depot;
	slim_pix incl_pix, image_box_pix;
	TPageEditor *editor;
	TEditorItem_Image *editor_image;
	TPageInclusion_Image *image_incl;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	if (TSMILBox_IsEmbedAnimation(in_box)) {
		return TSMILPageMaker_RewindPlugin(self, in_pix, in_box);
	}

	SLIM_ASSERT(in_box->uImageElement.fPageImage);
	if (in_box->uImageElement.fTransitionCtxPix) {
		return slim_true;
	}

	depot = TSMILPageMaker_PageDepot(self);
	incl_pix = TPageDepot_ParentItem(depot, in_box->uImageElement.fPageImage);
	image_incl = TPageDepot_LockItem(depot, incl_pix);
	if (!image_incl->fImage || (TWWWImage_Frames(image_incl->fImage) <= 1)) {
		TPageDepot_UnlockItem(depot, incl_pix);
		return slim_true;
	}

	if (image_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE)) {
		TPageDepot_UnlockItem(depot, incl_pix);
		return slim_true;
	}

	if (!TPageDepot_ResetImageInclusion(depot, incl_pix)) {
		/* ignore */
	}
	SLIM_ASSERT(!(image_incl->fFlag & SLIM_IMAGEINC_ALLBITS));
	image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
	image_incl->fNextFrameExpire = slimGetTickCount();
	TPageDepot_UnlockItem(depot, incl_pix);

	editor = TSMILPageMaker_Editor(self);
	image_box_pix = TPageDepot_PageImageBoxPix(depot, in_box->uImageElement.fPageImage);
	if (image_box_pix) {
		editor_image = TPageEditor_LocateItem(editor, image_box_pix);
		editor_image->fEditorImageFlag = SLIM_FLAG_NONE;
		TPageEditor_UnlocateItem(editor, image_box_pix);
	}

	return slim_true;
}


static slim_bool
TSMILPageMaker_RewindPlugin(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_DP(("RewindPlugin"));

	if (!TSMILBox_IsPluginFound(in_box)) {
		SLIM_ASSERT(in_box->uMediaElement.fCorruptImagePix);
		return slim_true;
	}

	if (!TSMILPageMaker_RemoveElement(self, in_pix, in_box)) {
		return slim_false;
	}
	TSMILBox_SetWaitActive(in_box);
	if (!TSMILPageMaker_StartMedia(self, in_pix, in_box)) {
		return slim_false;
	}
	if (TSMILBox_IsAnimatable(in_box)) {
		if (!TSMILPageMaker_NotifyBaseTimeToAnimates(self, in_pix, in_box)) {
			return slim_false;
		}
	}
	TSMILBox_SetActive(in_box);
	TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_ACTING;
	return slim_true;
}


static slim_bool
TSMILPageMaker_RewindTimeContainer(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	if (!TSMILPageMaker_StopChildren(self, in_pix, slim_true, slim_true)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	TSMILBox_SetReady(in_box);
	TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_ACTING;
	if (!TSMILPageMaker_StartElement(self, in_pix, in_box)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_RewindMedia(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool res;
	slim_int err;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (!TSMILPageMaker_StopChildren(self, in_pix, slim_true, slim_true)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}

	switch (TSMILBox_SMIL_TKID(in_box)) {
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		/* do nothing */
		res = slim_true;
		break;
	case SLIM_TKID_SMILEL_animation:
		res = TSMILPageMaker_RewindAnimation(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_audio:
		res = TSMILPageMaker_RewindPlugin(self, in_pix, in_box);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (!TSMILPageMaker_NotifyBaseTimeToAnimates(self, in_pix, in_box)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}

	err = TSMILPageMaker_NotifyBaseTimeToAreas(self, in_pix);
	res = SLIM_E_OK == err ? slim_true : slim_false;

	if (!res) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}

	return slim_true;
}


static slim_bool
TSMILPageMaker_RewindElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_DP(("RewindElement"));
	SLIM_ASSERT(TSMILBox_IsSMILElem(in_box));
	SLIM_ASSERT(TSMILBox_Appearance(in_box) == SLIM_E_SMIL_APPEARANCE_ACTING || TSMILBox_Appearance(in_box) == SLIM_E_SMIL_APPEARANCE_FROZEN);

	if (TSMILBox_IsTimeContainer(in_box)) {
		return TSMILPageMaker_RewindTimeContainer(self, in_pix, in_box);
	}

	if (TSMILBox_IsMedia(in_box)) {
		return TSMILPageMaker_RewindMedia(self, in_pix, in_box);
	}

	if (TSMILBox_IsAnimate(in_box)) {
		return TSMILPageMaker_RewindAnimate(self, in_pix, in_box);
	}

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_ref) {
		/* do nothing */
		return slim_true;
	}

	SLIM_ASSERT(slim_false);
	return slim_true;
}


static slim_bool
TSMILPageMaker_PlayMedia(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style)
{
	slim_bool res;

	SLIM_ASSERT(TSMILBox_IsSMILElem(in_box));
	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	switch (TSMILBox_SMIL_TKID(in_box)) {
	case SLIM_TKID_SMILEL_img:
		res = TSMILPageMaker_PlayImage(self, in_pix, in_box, in_style);
		break;
	case SLIM_TKID_SMILEL_animation:
		res = TSMILPageMaker_PlayAnimation(self, in_pix, in_box, in_style);
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		res = TSMILPageMaker_PlayText(self, in_pix, in_box, in_style);
		break;
	case SLIM_TKID_SMILEL_video:
		res = TSMILPageMaker_PlayVideo(self, in_pix, in_box, in_style);
		break;
	case SLIM_TKID_SMILEL_audio:
		res = TSMILPageMaker_PlayAudio(self, in_pix, in_box, in_style);
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	}

	if (!res) {
		return slim_false;
	}

	if (!TSMILPageMaker_CheckTargetAndListener(self, in_pix, in_box)) {
		return slim_false;
	}

	if (TSMILBox_ActiveDur(in_box, self) > 0) {
		TSMILPageMaker_CheckAnimFromExceptSound(self, in_pix, in_box);
	}

	return slim_true;
}


static slim_bool
TSMILPageMaker_ChainTimer(TSMILPageMaker *self, slim_pix in_timer_pix)
{
	slim_pix pix;
	TSMILTimer *timer;
	TSMILTimer *new_timer;
	slim_int new_timer_expire;
	slim_int expire;

	if (!self->fTimerRoot) {
		self->fTimerRoot = TSMILPageMaker_NewItem(self, 1);
		if (!self->fTimerRoot) {
			return slim_false;
		}
	}

	new_timer = TSMILPageMaker_LocateItem(self, in_timer_pix);
	new_timer_expire = new_timer->fBase.fExpire;
	TSMILPageMaker_UnlocateItem(self, in_timer_pix);

	pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	while (pix) {
		timer = TSMILPageMaker_LocateItem(self, pix);
		expire = timer->fBase.fExpire;
		TSMILPageMaker_UnlocateItem(self, pix);
		if (new_timer_expire - expire < 0) {
			break;
		}
		pix = TSMILPageMaker_NextItem(self, pix);
	}
	if (pix) {
		TSMILPageMaker_ChainChildBefore(self, self->fTimerRoot, pix, in_timer_pix);
	} else {
		TSMILPageMaker_ChainChildLast(self, self->fTimerRoot, in_timer_pix);
	}
	return slim_true;
}


static slim_pix
TSMILPageMaker_NewTimerItem(TSMILPageMaker *self, slim_pix in_pix, slim_int in_interval, slim_int in_type)
{
	slim_pix pix;
	TSMILTimer *timer;
	slim_int tick;

	SLIM_ASSERT(in_interval != SLIM_INT_MAX);

	pix = TSMILPageMaker_NewItem(self, sizeof(TSMILTimer));
	if (!pix) {
		return slim_pix_nil;
	}
	timer = TSMILPageMaker_LocateItem(self, pix);
	timer->fBase.fTimerType = SLIM_PAGETIMER_TYPE_SMILTIMER;
	timer->fBase.fTimerFlag = SLIM_FLAG_NONE;

	tick = TSMILPageMaker_GetDocTickCount(self);
	timer->fBase.fExpire = in_interval + tick;

	timer->fMaker = self;
	timer->fTarget = in_pix;
	timer->fType = in_type;
	TSMILPageMaker_UnlocateItem(self, pix);
	return pix;
}


static slim_pix
TSMILPageMaker_AppendTimer(TSMILPageMaker *self, slim_pix in_pix, slim_int in_interval, slim_int in_type)
{
	slim_pix timer_pix;
	slim_bool ok;

	timer_pix = TSMILPageMaker_NewTimerItem(self, in_pix, in_interval, in_type);
	if (timer_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	ok = TSMILPageMaker_ChainTimer(self, timer_pix);
	if (!ok) {
		TSMILPageMaker_RemoveItem(self, timer_pix);
		return slim_pix_nil;
	}
	return timer_pix;
}


static slim_pix
TSMILPageMaker_ShortestTimerPix(TSMILPageMaker *self) {
	if (!self->fTimerRoot) {
		return slim_pix_nil;
	}
	return TSMILPageMaker_FirstChild(self, self->fTimerRoot);
}


static slim_bool
TSMILPageMaker_RegisterTimerToDepot(TSMILPageMaker *self, slim_pix in_timer_pix) {
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	TSMILTimer *pmaker_timer;
	TSMILTimer *depot_timer;
	slim_pix depot_timer_pix;
	slim_int interval;

	if(self->fDepotTimerPix){
		depot_timer_pix = self->fDepotTimerPix;
	} else{
		depot_timer_pix = TPageDepot_NewTimer(depot, sizeof(TSMILTimer), 
						      SLIM_PAGETIMER_TYPE_SMILTIMER);
	}

	if (!depot_timer_pix) {
		return slim_false;
	}

	pmaker_timer = TSMILPageMaker_LocateItem(self, in_timer_pix);
	SLIM_ASSERT(pmaker_timer);
	depot_timer = TPageDepot_LocateItem(depot, depot_timer_pix);
	depot_timer->fBase.fExpire = pmaker_timer->fBase.fExpire;
	depot_timer->fMaker = pmaker_timer->fMaker;
	depot_timer->fTarget = pmaker_timer->fTarget;
	depot_timer->fType = pmaker_timer->fType;
	TSMILPageMaker_UnlocateItem(self, in_timer_pix);
	interval = depot_timer->fBase.fExpire - TSMILPageMaker_GetDocTickCount(self); /* ugh! */
	interval = SLIM_MAX(interval, 0);
	TPageDepot_ScheduleTimer(depot, depot_timer_pix, interval);
	TPageDepot_UnlocateItem(depot, depot_timer_pix);
	self->fDepotTimerPix = depot_timer_pix;

	return slim_true;
}

static void
TSMILPageMaker_UnscheduleAllTimer(TSMILPageMaker *self)
{
	slim_pix timer_pix;
	slim_pix next_pix;

	if (!self->fTimerRoot) {
		return;
	}
	TSMILPageMaker_UnscheduleDepotTimer(self);

	timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	while (timer_pix) {
		next_pix = TSMILPageMaker_NextItem(self, timer_pix);
		TSMILPageMaker_RemoveItem(self, timer_pix);
		timer_pix = next_pix;
	}
	TSMILPageMaker_RemoveItem(self, self->fTimerRoot);
	self->fTimerRoot = slim_pix_nil;
}


static slim_bool
TSMILPageMaker_ScheduleShortestTimer(TSMILPageMaker *self)
{
	slim_pix shortest_timer_pix;

	TSMILPageMaker_UnscheduleDepotTimer(self);
	shortest_timer_pix = TSMILPageMaker_ShortestTimerPix(self);
	if (!shortest_timer_pix) {
		return slim_true;
	}
	if (!TSMILPageMaker_RegisterTimerToDepot(self, shortest_timer_pix)) {
		return slim_false;
	}
	return slim_true;
}


slim_pix
TSMILPageMaker_RegisterTimer(TSMILPageMaker *self, slim_pix in_pix , TSMILBox *in_box, slim_int in_interval, slim_int in_type)
{
	slim_pix timer_pix;

	SLIM_ASSERT(in_interval >= 0 && in_interval != SLIM_INT_MAX);

	if (in_interval == SLIM_INT_MAX) {
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}

	timer_pix = TSMILPageMaker_AppendTimer(self, in_pix, in_interval, in_type);
	if (timer_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	if (in_type == SLIM_SMILTIMER_MIN) {
		SLIM_ASSERT(in_pix && in_box);
		TSMILBox_SetMinTimerPix(in_box, timer_pix);
		self->fMinTimerCount++;
	}

	TSMILPageMaker_ScheduleShortestTimer(self);

	return timer_pix;
}


slim_bool
TSMILPageMaker_UnscheduleTimer(TSMILPageMaker *self, slim_pix in_timer_pix)
{
	TSMILPageMaker_UnscheduleTimerOne(self, in_timer_pix);
	return TSMILPageMaker_RescheduleShortestTimer(self);
}

slim_bool
TSMILPageMaker_RemoveTimer(TSMILPageMaker *self, slim_pix in_timer_pix)
{
	slim_bool ok;
	ok = TSMILPageMaker_UnscheduleTimer(self, in_timer_pix);
	TSMILPageMaker_RemoveItem(self, in_timer_pix);
	return ok;
}

static slim_bool
TSMILPageMaker_RemovePluginPollingTimer(TSMILPageMaker *self)
{
	slim_bool res;

	if (!self->fPluginPollingTimerPix)
		return slim_true;

	res = TSMILPageMaker_RemoveTimer(self, self->fPluginPollingTimerPix);
	self->fPluginPollingTimerPix = slim_pix_nil;
	return res;
}


static slim_bool
TSMILPageMaker_LoseFocus(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TBrowserPane *pane;
	slim_pix target_pix;

	pane = TSMILPageMaker_Pane(self);

	if (!pane->fFocusedEventTarget)
		return slim_true;

	if (!in_box->uElement.fBase.fEditorElement)
		return slim_true;

	target_pix = TPageEditor_ElementPeekEventTarget(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement);

	if (!target_pix)
		return slim_true;

	if (pane->fFocusedEventTarget != target_pix)
		return slim_true;

	TBrowserWindow_BlurFocus(pane->fBrowserWindow, pane, target_pix);
	return slim_true;
}


static void
TSMILPageMaker_PeekMinMax(TSMILPageMaker *self, TSMILBox *in_box, slim_int *out_min, slim_int *out_max)
{
	slim_char *contstr;
	slim_int off, len;
	slim_int min = 0;
	slim_int max = SLIM_INT_MAX;
	slim_int value;

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_min, &off, &len)){
		if (!slim_ss_timing_value(contstr + off, len, &value)) {
			min = 0;
		} else {
			min = value;
		}
	}
	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_max, &off, &len)){
		if (!slim_ss_timing_value(contstr + off, len, &value)) {
			max = SLIM_INT_MAX;
		} else {
			max = value;
		}
	}
	TSMILPageMaker_UnlocateContentString(self);

	if (min <= max) {
		*out_min = min;
		*out_max = max;
	} else {
		*out_min = 0;
		*out_max = SLIM_INT_MAX;
	}
}


static slim_bool
TSMILPageMaker_HandleSimpleDur(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int dur;
	slim_pix timer_pix;

	SLIM_ASSERT(TSMILBox_DurTimerPix(in_box) == slim_pix_nil);
	if (TSMILBox_IsRepeatCountDefinite(in_box) && TSMILBox_RestRepeatCount(in_box) < SLIM_FIXED_POINT(1, 1) && TSMILBox_IsDurResolved(in_box)) {
		/* round up */
		dur = TSMILBox_SimpleDur(in_box);
	} else {
		dur = TSMILBox_SimpleDur(in_box);
	}

	if (dur < SLIM_INT_MAX) {
		SLIM_ASSERT(dur >= 0);
		timer_pix = TSMILPageMaker_RegisterTimer(self, in_pix, in_box, dur, SLIM_SMILTIMER_DUR);
		if (!timer_pix) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
		TSMILBox_SetDurTimerPix(in_box, timer_pix);
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_HandleMinMaxAttr(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int min;
	slim_int max;
	slim_pix timer_pix;

	TSMILPageMaker_PeekMinMax(self, in_box, &min, &max);
	if (min > 0) {
		timer_pix = TSMILPageMaker_RegisterTimer(self, in_pix, in_box, min, SLIM_SMILTIMER_MIN);
		if (!timer_pix) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
		TSMILBox_SetMinTimerPix(in_box, timer_pix);
	}
	if (0 < max && max < SLIM_INT_MAX) {
		timer_pix = TSMILPageMaker_RegisterTimer(self, in_pix, in_box, max, SLIM_SMILTIMER_MAX);
		if (!timer_pix) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
		TSMILBox_SetMaxTimerPix(in_box, timer_pix);
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_HandleRepeatDurAttr(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int repeatDur;
	slim_pix timer_pix;

	repeatDur = TSMILPageMaker_PeekRepeatDur(self, in_box);
	if (repeatDur > 0 && repeatDur < SLIM_INT_MAX) {
		timer_pix = TSMILPageMaker_RegisterTimer(self, in_pix, in_box, repeatDur, SLIM_SMILTIMER_REPEATDUR);
		if (!timer_pix) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
		TSMILBox_SetRepeatDurTimerPix(in_box, timer_pix);
		return slim_true;
	}
	TSMILBox_SetRepeatDurTimerPix(in_box, slim_pix_nil);
	return slim_true;
}


static slim_bool
TSMILPageMaker_HandleEndAttr(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int dur_end;

	if (TSMILBox_IsEndDefinite(in_box)) {
		dur_end = TSMILBox_StaticEnd(in_box) - TSMILBox_ResolvedBeginTickCount(in_box) + TSMILBox_BaseTickCount(in_box);
		dur_end = SLIM_MAX(dur_end, 0);
		if (!TSMILPageMaker_RegisterTimer(self, in_pix, in_box, dur_end, SLIM_SMILTIMER_END_STATIC)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_RestartElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_ASSERT(TSMILBox_Appearance(in_box) != SLIM_E_SMIL_APPEARANCE_NONE);

	if (TSMILBox_IsAnimate(in_box)) {
		return TSMILPageMaker_RestartAnimate(self, in_pix, in_box);
	}

	if (TSMILBox_IsMedia(in_box)) {
		if (TSMILBox_StateActive(in_box) && !TSMILPageMaker_SearchTransitionPix(self, in_pix, in_box, SLIM_TKID_SMILAT_transIn)) {
			return TSMILPageMaker_RewindElement(self, in_pix, in_box);
		}
	}

	if (!TSMILPageMaker_RemoveElement(self, in_pix, in_box)) {
		return slim_false;
	}
	TSMILBox_SetWaitActive(in_box);
	return TSMILPageMaker_StartElement(self, in_pix, in_box);
}


static slim_int
TSMILPageMaker_ActualDisplayDur(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int pad;
	slim_int begin_tick;
	slim_int end_tick;

	if (TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_FREEZE)
		return SLIM_INT_MAX;  /* depends on other elements */

	SLIM_ASSERT(TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_REMOVE);
	pad = TSMILBox_PAD(in_box, self);
	if (pad <= 0)
		return 0;

	if (TSMILBox_IsEndDefinite(in_box)) {
		end_tick = TSMILBox_StaticEnd(in_box) + TSMILBox_BaseTickCount(in_box);
		begin_tick = TSMILBox_ResolvedBeginTickCount(in_box);
		if (begin_tick - end_tick > 0) {
			return 0;
		}
	}
	return TSMILBox_GetDisplayDuration(in_box, self); /* not strictly */
}


static slim_bool
TSMILPageMaker_BeginElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILBox_ResolvedBeginTickCount(in_box) = TSMILPageMaker_GetDocTickCount(self);
	TSMILBox_SetBeginResolved(in_box);
	TSMILBox_RestRepeatCount(in_box) = TSMILPageMaker_PeekRepeatCount(self, in_box);
	in_box->uElement.fRepeatIteration = 0;

	self->fLastActivatedPix = in_pix;

	if (TSMILBox_IsStaticEndExpired(in_box) && !TSMILBox_MinTimerPix(in_box)) {
		return slim_true;
	}

	if (TSMILBox_StateActive(in_box)) {
		if (!TSMILPageMaker_UnscheduleTimersExceptBegin(self, in_pix)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
		if (TSMILBox_IsEndNeedResolved(in_box)) {
			TSMILBox_ClearEndResolved(in_box);
			TSMILBox_ResolvedEndTickCount(in_box) = 0;
			TSMILBox_ClearDurResolved(in_box);
			TSMILBox_ResolvedDur(in_box) = SLIM_INT_MAX;
		}
	}
	TSMILPageMaker_UnscheduleTimersEventOffsetBegin(self, in_pix);

	if (TSMILBox_IsA(in_box)) {
		if (!TSMILPageMaker_StartA(self, in_pix, in_box)) {
			return slim_false;
		}
		TSMILBox_SetActive(in_box);
		return slim_true;
	}

	if (!TSMILPageMaker_HandleSimpleDur(self, in_pix, in_box)) {
		return slim_false;
	}
	if (TSMILBox_IsRepeatCountDefinite(in_box) && (TSMILBox_RestRepeatCount(in_box) > 0)) {
		TSMILBox_DecrementRestRepeatCount(in_box);
	}

	if (!TSMILPageMaker_HandleEndAttr(self, in_pix, in_box)) {
		return slim_false;
	}

	if (!TSMILPageMaker_HandleMinMaxAttr(self, in_pix, in_box)) {
		return slim_false;
	}

	if (!TSMILPageMaker_HandleRepeatDurAttr(self, in_pix, in_box)) {
		return slim_false;
	}

	if (!TSMILPageMaker_LoseFocus(self, in_pix, in_box)) {
		return slim_false;
	}

	if (TSMILBox_Appearance(in_box) != SLIM_E_SMIL_APPEARANCE_NONE) {
		if (!TSMILPageMaker_RestartElement(self, in_pix, in_box)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
	} else {
		if (!TSMILPageMaker_StartElement(self, in_pix, in_box)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
	}

	if (TSMILPageMaker_IsTransitionAvailable(self, in_box)) {
		if (!TSMILPageMaker_RegisterTransOut(self, in_pix, in_box)) {
			/* just ignore */
		}
	}

	TSMILBox_SetActive(in_box);
	TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_ACTING;
	TSMILPageMaker_FireBeginEvent(self, in_pix, in_box);
	TSMILPageMaker_NotifyBeginToParent(self, in_pix);

	return slim_true;
}


static slim_bool
TSMILPageMaker_ExpireStaticBegin(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;

	SLIM_DP(("ExpireStaticBegin"));
	box = TSMILPageMaker_LockItem(self, in_pix);
	res = TSMILPageMaker_BeginElement(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	return res;
}


static slim_bool
TSMILPageMaker_ExpireEventBegin(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;
	slim_int dur_end;

	SLIM_DP(("ExpireEventBegin"));

	/* According to http://www.w3.org/TR/smil20/smil-timing.html#q173,
       we must ignore the event when the parent element is inactive. */
	if (!TSMILPageMaker_IsParentActive(self, in_pix)) {
		return slim_true;
	}

	box = TSMILPageMaker_LockItem(self, in_pix);
	if (TSMILBox_IsEndDefinite(box) && !TSMILBox_MinTimerPix(box)) {
		dur_end = TSMILBox_StaticEnd(box) - TSMILBox_ResolvedBeginTickCount(box) + TSMILBox_BaseTickCount(box);
		if (dur_end < 0) {
			SLIM_ASSERT(!TSMILBox_StateActive(box));
			TSMILPageMaker_UnlockItem(self, in_pix);
			return slim_true;
		}
	}
	res = TSMILPageMaker_BeginElement(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	return res;
}


slim_bool
TSMILPageMaker_FreezeAnimation(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TPageDepot *depot;
	slim_pix image_incl_pix;
	TPageInclusion_Image *image_incl;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);
	SLIM_ASSERT(TSMILBox_Appearance(in_box) != SLIM_E_SMIL_APPEARANCE_NONE);

	if (TSMILBox_IsEmbedAnimation(in_box))
		return TSMILPageMaker_FreezePlugin(self, in_pix, in_box);

	depot = TSMILPageMaker_PageDepot(self);
	image_incl_pix = TPageDepot_ParentItem(depot, in_box->uImageElement.fPageImage);
	image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
	image_incl->fNextFrameExpire = slimGetTickCount() + SLIM_INT_MAX; /* ugh! */
	TPageDepot_UnlocateItem(depot, image_incl_pix);
	return slim_true;
}


static slim_bool
TSMILPageMaker_FreezePlugin(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_ASSERT(TSMILBox_IsEmbed(in_box));

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_audio) {
		return TSMILPageMaker_RemoveElement(self, in_pix, in_box);
	}

	if (!TSMILBox_IsPluginFound(in_box)) {
		/* corrupt image, ignore */
		return slim_true;
	}

	if (!TSMILPageMaker_PluginSetValue(self, in_pix, NPNVNF3_SMIL_FREEZE, 0)) {
		/* ignore */
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_FreezeElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool res;
	TSMILMediaInfo *info;

	SLIM_ASSERT(TSMILBox_Appearance(in_box) != SLIM_E_SMIL_APPEARANCE_NONE);

	switch (TSMILBox_SMIL_TKID(in_box)) {
	case SLIM_TKID_SMILEL_body:
	case SLIM_TKID_SMILEL_seq:
	case SLIM_TKID_SMILEL_par:
		/* do nothing */
		res = slim_true;
		break;
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		/* do nothing */
		res = slim_true;
		break;
	case SLIM_TKID_SMILEL_animation:
		res = TSMILPageMaker_FreezeAnimation(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_audio:
		res = TSMILPageMaker_FreezePlugin(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_ref:
		/* do nothing */
		res = slim_true;
		break;
	case SLIM_TKID_SMILEL_animate:
	case SLIM_TKID_SMILEL_animateColor:
		res = TSMILPageMaker_FreezeAnimate(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_area:
		res = TSMILPageMaker_PostFreezeAreaElement(self, in_pix);
		break;
	case SLIM_TKID_SMILEL_switch:
		/* do nothing */
		res = slim_true;
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "unsupported element, ignore");
		res = slim_true;
		break;
	}

	TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_FROZEN;

	if (TSMILBox_IsMedia(in_box)) {
		info = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fMediaInfoPix);
		info->fState = SLIM_SMIL_MEDIA_STATE_FROZEN;
		TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fMediaInfoPix);
	}

	return res;
}


static slim_bool
TSMILPageMaker_HandleFillBehavior(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_ASSERT(TSMILBox_Appearance(in_box) != SLIM_E_SMIL_APPEARANCE_NONE);
	
	if (TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_FREEZE) {
		if (!TSMILPageMaker_FreezeElement(self, in_pix, in_box)) {
			return slim_false;
		}
		TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_FROZEN;
		return slim_true;
	}

	SLIM_ASSERT(TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_REMOVE);
	if (!TSMILPageMaker_RemoveElement(self, in_pix, in_box)) {
		return slim_false;
	}
	TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_NONE;
	return slim_true;
}


#define TSMILPageMaker_RemoveAllChildren(self, in_parent_pix) TSMILPageMaker_StopChildren((self), (in_parent_pix), slim_true, slim_false)


static slim_bool
TSMILPageMaker_StopChildren(TSMILPageMaker *self, slim_pix in_start_pix, slim_bool in_remove, slim_bool in_fire_event)
{
	TPageOutline *outline = TSMILPageMaker_Outline(self);
	TPageOutlineTraverseVisit trav;
	slim_pix cur_pix;
	slim_int dir;
	TSMILBox *box;
	slim_bool res;

	SLIM_BOOL_UNINITIALIZE(res);

	SLIM_ASSERT(in_start_pix != slim_pix_nil);
	if (!TSMILPageMaker_FirstChild(self, in_start_pix)) {
		return slim_true;
	}

	TPageOutlineTraverseVisit_Initialize(&trav, outline, in_start_pix, SLIM_DOWN);
	for (;;) {
		TPageOutlineTraverseVisit_Next(&trav, &cur_pix, &dir, (void **)&box);
		if ((cur_pix == in_start_pix) && (dir == SLIM_UP)) {
			res = slim_true;
			break;
		} else if (dir == SLIM_UP) {
			box = TSMILPageMaker_LockItem(self, cur_pix);
			if (TSMILBox_StateReady(box) && TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_NONE) {
				TSMILPageMaker_UnlockItem(self, cur_pix);
				continue;
			}
			if (in_fire_event) {
				TSMILPageMaker_FireEndEvent(self, cur_pix, box);
			}
			if (TSMILBox_Appearance(box) != SLIM_E_SMIL_APPEARANCE_NONE) {
				if (in_remove) {
					/* legacy */
					if (SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID((box))) {
						slim_int err;
						err = TSMILPageMaker_RemoveAreaElement(self, cur_pix); /* TODO: use PMake command */
						if (SLIM_E_OK != err) {
							SLIM_SMIL_TRACE();
							res = slim_false;
							break;
						} else {
							res = slim_true;
						}
					} else if (!TSMILPageMaker_RemoveElement(self, cur_pix, box)) {
						TSMILPageMaker_UnlockItem(self, cur_pix);
						res = slim_false;
						break;
					}
					TSMILBox_Appearance(box) = SLIM_E_SMIL_APPEARANCE_NONE;
				} else {
					if (!TSMILPageMaker_HandleFillBehavior(self, cur_pix, box)) {
						TSMILPageMaker_UnlockItem(self, cur_pix);
						res = slim_false;
						break;
					}
				}
			}
			if (!TSMILPageMaker_UnscheduleTimers(self, cur_pix)) {
				TSMILPageMaker_UnlockItem(self, cur_pix);
				res = slim_false;
				break;
			}

			TSMILBox_ResetTimingValues(box);
			TSMILBox_ClearAllTimerPix(box);
			TSMILBox_SetReady(box);
			TSMILPageMaker_UnlockItem(self, cur_pix);
		}
	}
	TPageOutlineTraverseVisit_Finalize(&trav);
	return res;
}


static slim_bool
TSMILPageMaker_EndElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool need_remove_children;

	if (TSMILBox_StateReady(in_box)) {
		return slim_true;
	}

	TSMILBox_SetPADExpired(in_box);
	if (TSMILBox_MinTimerPix(in_box) != slim_pix_nil) {
		SLIM_ASSERT(TSMILBox_StateActive(in_box));
		return slim_true;
	}

	if (TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_FREEZE) {
		need_remove_children = slim_false;
	} else {
		SLIM_ASSERT(TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_REMOVE);
		need_remove_children = slim_true;
	}
	if (!TSMILPageMaker_StopChildren(self, in_pix, need_remove_children, slim_true)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	TSMILPageMaker_FireEndEvent(self, in_pix, in_box);

	if (TSMILBox_Appearance(in_box) != SLIM_E_SMIL_APPEARANCE_NONE) {
		if (!TSMILPageMaker_HandleFillBehavior(self, in_pix, in_box)) {
			return slim_false;
		}
	}

	if (!TSMILPageMaker_UnscheduleTimersExceptBegin(self, in_pix)) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	TSMILBox_SetReady(in_box);
	TSMILPageMaker_NotifyEndToParent(self, in_pix);

	return slim_true;
}


static slim_bool
TSMILPageMaker_ExpireStaticEnd(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;

	SLIM_DP(("ExpireStaticEnd"));
	box = TSMILPageMaker_LockItem(self, in_pix);
	if (!TSMILBox_IsBaseTickResolved(box)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}
	TSMILBox_SetStaticEndExpired(box);
	res = TSMILPageMaker_EndElement(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	return res;
}


static slim_bool
TSMILPageMaker_ExpireEventEnd(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;

	SLIM_DP(("ExpireEventEnd"));
	box = TSMILPageMaker_LockItem(self, in_pix);
	if (!TSMILBox_StateActive(box)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}
	res = TSMILPageMaker_EndElement(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	return res;
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TSMILBox_IsRepeatDurRemaining(TSMILBox *self)
{
	if (TSMILBox_RepeatDurTimerPix(self)) {
		SLIM_ASSERT(TSMILBox_IsRepeatDurDefinite(self));
		return slim_true;
	}
	if (TSMILBox_IsRepeatDurIndefinite(self)) {
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TSMILBox_IsRepeatCountRemaining(TSMILBox *self)
{
	if (TSMILBox_IsRepeatCountIndefinite(self)) {
		return slim_true;
	}
	if (TSMILBox_RestRepeatCount(self) > 0) {
		SLIM_ASSERT(TSMILBox_IsRepeatCountDefinite(self));
		return slim_true;
	}
	return slim_false;
}
#endif

static slim_bool
TSMILBox_NeedRepeat(TSMILBox *self)
{
	SLIM_ASSERT(!TSMILBox_IsA(self));

	if (TSMILBox_IsRepeatCountImplicit(self) && TSMILBox_IsRepeatDurImplicit(self)) {
		return slim_false;
	}

	if (!TSMILBox_IsRepeatCountImplicit(self) && TSMILBox_RestRepeatCount(self) <= 0) {
		 return slim_false;
	}

	if  (TSMILBox_IsRepeatDurDefinite(self) && TSMILBox_RepeatDurTimerPix(self) == slim_pix_nil) {
		return slim_false;
	}

	if (TSMILBox_IsMedia(self) && TSMILBox_SimpleDur(self) <= 0) {
		return slim_false;
	}

	return slim_true;
}


static slim_bool
TSMILPageMaker_DoRepeat(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int err;

	SLIM_ASSERT(TSMILBox_IsRepeatCountRemaining(in_box) || TSMILBox_IsRepeatDurRemaining(in_box));

	if (!TSMILPageMaker_RewindElement(self, in_pix, in_box)) {
		return slim_false;
	}

	if (!TSMILPageMaker_HandleSimpleDur(self, in_pix, in_box)) {
		return slim_false;
	}

	if (TSMILBox_IsRepeatCountDefinite(in_box) && TSMILBox_RestRepeatCount(in_box) > 0) {
		TSMILBox_DecrementRestRepeatCount(in_box);
	}

	err = TSMILPageMaker_FireRepeatEvent(self, in_pix, in_box->uElement.fRepeatIteration + 1);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}

	in_box->uElement.fRepeatIteration++;
	return slim_true;
}


static slim_bool
TSMILPageMaker_ExpireDur(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;
	slim_bool has_min_timer;
	slim_bool need_remove_children;

	SLIM_DP(("ExpireDur"));
	box = TSMILPageMaker_LockItem(self, in_pix);
	SLIM_ASSERT(TSMILBox_StateActive(box));
	SLIM_ASSERT(TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_ACTING);

	TSMILBox_SetDurTimerPix(box, slim_pix_nil);

	if (TSMILBox_NeedRepeat(box)) {
		res = TSMILPageMaker_DoRepeat(self, in_pix, box);
		TSMILPageMaker_UnlockItem(self, in_pix);
		return res;
	}

	has_min_timer = (TSMILBox_MinTimerPix(box) != slim_pix_nil ? slim_true : slim_false);
	if (has_min_timer) {
		if (TSMILBox_IsTimeContainer(box)) {
			if (TSMILBox_Fill(box) == SLIM_E_SMIL_FILL_FREEZE) {
				need_remove_children = slim_false;
			} else {
				SLIM_ASSERT(TSMILBox_Fill(box) == SLIM_E_SMIL_FILL_REMOVE);
				need_remove_children = slim_true;
			}
			if (!TSMILPageMaker_StopChildren(self, in_pix, need_remove_children, slim_true)) {
				TSMILPageMaker_UnlockItem(self, in_pix);
				return slim_false;
			}
		}

		if (!TSMILPageMaker_HandleFillBehavior(self, in_pix, box)) {
			TSMILPageMaker_UnlockItem(self, in_pix);
			return slim_true;
		}
	}

	if (!TSMILPageMaker_EndElement(self, in_pix, box)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_false;
	}

	if (TSMILBox_RepeatDurTimerPix(box) != slim_pix_nil) {
		if (!TSMILPageMaker_RemoveTimer(self, TSMILBox_RepeatDurTimerPix(box))) {
			TSMILPageMaker_UnlockItem(self, in_pix);
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return slim_false;
		}
		TSMILBox_SetRepeatDurTimerPix(box, slim_pix_nil);
	}

	TSMILPageMaker_UnlockItem(self, in_pix);
	return slim_true;
}


static slim_bool
TSMILPageMaker_ExpireRepeatDur(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;

	SLIM_DP(("ExpireRepeatDur"));
	box = TSMILPageMaker_LockItem(self, in_pix);
	SLIM_ASSERT(TSMILBox_StateActive(box));
	SLIM_ASSERT(TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_ACTING);
	TSMILBox_SetRepeatDurTimerPix(box, slim_pix_nil);

	if (TSMILBox_MinTimerPix(box) != slim_pix_nil) {
		TSMILBox_SetPADExpired(box);
		res = TSMILPageMaker_UnscheduleDurTimer(self, in_pix, box);
		if (res) {
			res = TSMILPageMaker_HandleFillBehavior(self, in_pix, box);
		}
	} else {
		res = TSMILPageMaker_EndElement(self, in_pix, box);
	}

	TSMILPageMaker_UnlockItem(self, in_pix);
	return res;
}


static slim_bool
TSMILPageMaker_ExpireMin(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool need_remove_children;

	SLIM_DP(("ExpireMin"));
	SLIM_ASSERT(self->fMinTimerCount > 0);
	self->fMinTimerCount--;
	box = TSMILPageMaker_LockItem(self, in_pix);
	SLIM_ASSERT(TSMILBox_StateActive(box));
	TSMILBox_SetMinTimerPix(box, slim_pix_nil);

	if (TSMILBox_IsPADExpired(box)) {
		TSMILPageMaker_FireEndEvent(self, in_pix, box);

		if (TSMILBox_Fill(box) == SLIM_E_SMIL_FILL_FREEZE) {
			need_remove_children = slim_false;
		} else {
			SLIM_ASSERT(TSMILBox_Fill(box) == SLIM_E_SMIL_FILL_REMOVE);
			need_remove_children = slim_true;
		}
		if (TSMILBox_Appearance(box) != SLIM_E_SMIL_APPEARANCE_NONE) {
			if (!TSMILPageMaker_HandleFillBehavior(self, in_pix, box)) {
				TSMILPageMaker_UnlockItem(self, in_pix);
				return slim_false;
			}
		}

		if (!TSMILPageMaker_StopChildren(self, in_pix, need_remove_children, slim_true)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			TSMILPageMaker_UnlockItem(self, in_pix);
			return slim_false;
		}
		if (!TSMILPageMaker_UnscheduleTimersExceptBegin(self, in_pix)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			TSMILPageMaker_UnlockItem(self, in_pix);
			return slim_false;
		}
		TSMILBox_SetReady(box);
		TSMILPageMaker_NotifyEndToParent(self, in_pix);
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	SLIM_ASSERT(!TSMILBox_IsPADExpired(box));
	TSMILPageMaker_UnlockItem(self, in_pix);
	return slim_true;
}


static slim_bool
TSMILPageMaker_ExpireMax(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_bool res;

	SLIM_DP(("ExpireMax"));
	box = TSMILPageMaker_LockItem(self, in_pix);
	SLIM_ASSERT(TSMILBox_MaxTimerPix(box));
	SLIM_ASSERT(TSMILBox_StateActive(box));
	SLIM_ASSERT(!TSMILBox_MinTimerPix(box));
	SLIM_ASSERT(TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_ACTING || TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_FROZEN);
	TSMILBox_SetMaxTimerPix(box, slim_pix_nil);
	res = TSMILPageMaker_EndElement(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);

	return res;
}


static slim_pix 
TSMILPageMaker_MediaBoxToPluginPix(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	TEditorItem_Element *elem;
	TEditorItem *box_item;
	TEditorItem *embed_box;
	TPageEmbed *page_embed;
	slim_pix box_pix, box_parent_pix, plugin_pix;
	TPageEditor *editor = TSMILPageMaker_Editor(self);

	box = TSMILPageMaker_LocateItem(self, in_pix);
	elem = TPageEditor_LocateItem(editor, box->uElement.fBase.fEditorElement);
	box_pix = elem->fBox;
	TPageEditor_UnlocateItem(editor, box->uElement.fBase.fEditorElement);
	TSMILPageMaker_UnlocateItem(self, in_pix);

	box_item = TPageEditor_LocateItem(editor, box_pix);
	box_parent_pix = box_item->uInline.fParagraphItem;
	TPageEditor_UnlocateItem(editor, box_pix);

	embed_box = TPageEditor_LockItem(editor, box_parent_pix);
	page_embed = TPageDepot_LocateItem(TPageEditor_PageDepot(editor), embed_box->uEmbed.fPageEmbed);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(editor), embed_box->uEmbed.fPageEmbed);
	TPageEditor_UnlockItem(editor, box_parent_pix);
	return plugin_pix;
}


static void
TSMILPageMaker_CheckPlugins(TSMILPageMaker *self)
{
	slim_int err;
	slim_pix plugin_pix, *p_outline_pix;
	TSMILBox *box;
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TNSPlugin *plugins = TPageEditor_NSPlugin(editor);
	slim_int value;
	slim_pix outline_pix, pix;
	slim_int start;

	start = slimGetTickCount();
restart:
	if (slimGetTickCount() - start > TSMILPageMaker_CheckNaturalDurMaxStay(self))
		return;

	if(!self->fActivePluginRoot)
		return;

	pix = TSMILPageMaker_FirstChild(self, self->fActivePluginRoot);
	while (pix) {
		value = 0; /* means slim_false */
		p_outline_pix = TSMILPageMaker_LocateItem(self, pix);
		outline_pix = *p_outline_pix;
		TSMILPageMaker_UnlocateItem(self, pix);

		box = TSMILPageMaker_LocateItem(self, *p_outline_pix);
		SLIM_ASSERT(TSMILBox_IsEmbed(box) || TSMILBox_IsRef(box));
		if (TSMILBox_IsPluginFound(box)) {
			slim_pix plugin_class_pix;
			slim_bool ok;

			TSMILPageMaker_UnlocateItem(self, *p_outline_pix);
			plugin_pix = TSMILPageMaker_MediaBoxToPluginPix(self, outline_pix);

			plugin_class_pix = TNSPlugin_ParentItem(plugins, plugin_pix);
			ok = (plugin_class_pix != TNSPlugin_UncertainClass(plugins));

			if (ok) {
				err = TNSPlugin_GetValue(plugins, plugin_pix, NPNVNF3_SMIL_FINISH, &value);
				if (SLIM_E_OK != err)
					value = slim_false;
			} else {
				value = slim_false;
			}
		}else {
			TSMILPageMaker_UnlocateItem(self, *p_outline_pix);
			/* avoid multiple delete item */
			value = slim_true;
		}

		pix = TSMILPageMaker_NextItem(self, pix);
		if (value) {
			box = TSMILPageMaker_LockItem(self, outline_pix);
			/* ugh! Almost the same as CheckAnimations */
 			if (TSMILPageMaker_BoxWaitNaturalEnd(self, box)) {
				TSMILBox_SetDurResolved(box);
				TSMILBox_ResolvedDur(box) = TSMILPageMaker_GetDocTickCount(self) - TSMILBox_ResolvedBeginTickCount(box);
				TSMILPageMaker_ExpireDur(self, outline_pix);
				TSMILPageMaker_UnlockItem(self, outline_pix);
				/* avoid multiple delete item */
				goto restart;
			}
			TSMILPageMaker_UnlockItem(self, outline_pix);
		}
	}
}


static slim_bool
TSMILPageMaker_IsAnimationNaturalEnd(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix image_incl_pix;
	TPageDepot *depot;
	TPageInclusion_Image *incl;
	slim_bool res;

	if(in_box->uMediaElement.fTransitionCtxPix)
		return slim_false;

	depot = TSMILPageMaker_PageDepot(self);
	image_incl_pix = TPageDepot_ParentItem(depot, in_box->uImageElement.fPageImage);
	incl = TPageDepot_LocateItem(depot, image_incl_pix);
	res = incl->fFlag & SLIM_IMAGEINC_ALLBITS;
	if (incl->fFlag & (SLIM_IMAGEINC_NOTFOUND | SLIM_IMAGEINC_NOTIMAGE | SLIM_IMAGEINC_CORRUPT_IMAGE)) {
		res = slim_true;
	}
	TPageDepot_UnlocateItem(depot, image_incl_pix);
	return res;
}


static slim_bool
TSMILPageMaker_BoxWaitNaturalEnd(TSMILPageMaker *self, TSMILBox *in_box)
{
	/* ugh! 
	   According to http://www.w3.org/TR/smil20/smil-timing.html#adef-end,
	   simple dur is indefinite when an end attribute is specified but
	   none of dur, repeatCount and repeatDur are specified.  */
	if (TSMILBox_IsDurImplicit(in_box) &&
		TSMILBox_IsRepeatCountImplicit(in_box) &&
		TSMILBox_IsRepeatDurImplicit(in_box) &&
		!TSMILBox_IsEndImplicit(in_box) &&
		!TSMILBox_IsDurResolved(in_box)) {
		return slim_false;
	}

	if (TSMILBox_IsDurImplicit(in_box) && !TSMILBox_IsDurResolved(in_box))
		return slim_true;

	return slim_false;
}


static void
TSMILPageMaker_CheckAnimations(TSMILPageMaker *self)
{
	slim_pix anim_pix, box_pix;
	slim_pix *p_box_pix;
	TSMILBox *box;
	slim_int start;

	start = slimGetTickCount();

restart:
	if (slimGetTickCount() - start > TSMILPageMaker_CheckNaturalDurMaxStay(self))
		return;

	if(!self->fActiveAnimations)
		return ;

	anim_pix = TSMILPageMaker_FirstChild(self, self->fActiveAnimations);
	while (anim_pix) {
		p_box_pix = TSMILPageMaker_LocateItem(self, anim_pix);
		box_pix = *p_box_pix;
		TSMILPageMaker_UnlocateItem(self, anim_pix);

		anim_pix = TSMILPageMaker_NextItem(self, anim_pix);

		box = TSMILPageMaker_LockItem(self, box_pix);
		if(TSMILPageMaker_IsAnimationNaturalEnd(self, box_pix, box)){
			if(TSMILPageMaker_BoxWaitNaturalEnd(self, box)){
				TSMILBox_SetDurResolved(box);
				TSMILBox_ResolvedDur(box) = TSMILPageMaker_GetDocTickCount(self) - TSMILBox_ResolvedBeginTickCount(box);
				TSMILPageMaker_ExpireDur(self, box_pix);
				TSMILPageMaker_UnlockItem(self, box_pix);
				/* avoid multiple delete item */
				goto restart;
			}
		}
		TSMILPageMaker_UnlockItem(self, box_pix);
	}
}


static slim_bool
TSMILPageMaker_ExpirePoll(TSMILPageMaker *self, slim_int in_type)
{
	slim_pix timer_pix;

	SLIM_ASSERT(in_type == SLIM_SMILTIMER_POLL_ANIMATION || in_type == SLIM_SMILTIMER_POLL_PLUGIN);

	if (in_type == SLIM_SMILTIMER_POLL_ANIMATION) {
		if (self->fActiveAnimations) {
			TSMILPageMaker_CheckAnimations(self);
			if (!TSMILPageMaker_RegisterTimer(self, slim_pix_nil, slim_nil, TSMILPageMaker_PollingInterval(self), SLIM_SMILTIMER_POLL_ANIMATION)) {
				return slim_false;
			}
		}
		return slim_true;
	} else {
		SLIM_ASSERT(in_type == SLIM_SMILTIMER_POLL_PLUGIN);
		self->fPluginPollingTimerPix = slim_pix_nil;
		if (self->fActivePluginRoot) {
			TSMILPageMaker_CheckPlugins(self);
			timer_pix = TSMILPageMaker_RegisterTimer(self, slim_pix_nil, slim_nil, TSMILPageMaker_PollingInterval(self), SLIM_SMILTIMER_POLL_PLUGIN);
			if (!timer_pix)
				return slim_false;
			self->fPluginPollingTimerPix = timer_pix;
		}
		return slim_true;
	}
}


static slim_bool
TSMILPageMaker_ExpireAsIfFired(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TTimingValueItem *in_value)
{
	slim_pix listener_pix;
	TPageDepot *depot;
	TSMILPageEventListener_Timing *listener;
	slim_bool dummy;

	depot = TSMILPageMaker_PageDepot(self);
	listener_pix = TSMILPageMaker_NewCallBackListenerFromValue(self, in_value, &dummy);
	if(!listener_pix)
		return slim_false;
	listener = TPageDepot_LockItem(depot, listener_pix);
	TSMILPageEventListener_Timing_HandleProc(depot, listener_pix, (TPageEventListener_CallBack*)listener, slim_nil);
	TPageDepot_UnlockItem(depot, listener_pix);
	TPageDepot_RemoveItem(depot, listener_pix);

	return slim_true;
}


static slim_bool
TSMILPageMaker_ExpireZero(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_pix listener_root_pix, pix;
	TTimingValueDB *db;
	TTimingValueItem *value;
	slim_bool res;

	box = TSMILPageMaker_LocateItem(self, in_pix);
	listener_root_pix = TSMILPageMaker_GetListenerListPix(self, in_pix, box);
	TSMILBox_SetReady(box);
	TSMILPageMaker_UnlocateItem(self, in_pix);
	if(!listener_root_pix)
		return slim_true;
	db = TSMILPageMaker_TimingValueDB(self);
	pix = TTimingValueDB_FirstChild(db, listener_root_pix);
	while(pix){
		value = TTimingValueDB_LockItem(db, pix);

		res = TSMILPageMaker_ExpireAsIfFired(self, in_pix, box, value);
		if(!res){
			TTimingValueDB_UnlockItem(db, pix);
			return slim_false;
		}

		TTimingValueDB_UnlockItem(db, pix);
		pix = TTimingValueDB_Next(db, pix);
	}

	if (!TSMILPageMaker_IsMinTimerRegistered(self, in_pix)) {
		TSMILPageMaker_NotifyEndToParent(self, in_pix);
	}

	return slim_true;
}


static void
TSMILPageMaker_ExpireTimerOne(TSMILPageMaker *self, slim_pix in_target, slim_int in_type)
{
	slim_bool ok;

	switch (in_type) {
	case SLIM_SMILTIMER_BEGIN_STATIC:
		ok = TSMILPageMaker_ExpireStaticBegin(self, in_target);
		break;
	case SLIM_SMILTIMER_BEGIN_EVENT_OFFSET:
		ok = TSMILPageMaker_ExpireEventBegin(self, in_target);
		break;
    case SLIM_SMILTIMER_END_STATIC:
		ok = TSMILPageMaker_ExpireStaticEnd(self, in_target);
		break;
    case SLIM_SMILTIMER_END_EVENT_OFFSET:
		ok = TSMILPageMaker_ExpireEventEnd(self, in_target);
		break;
	case SLIM_SMILTIMER_DUR:
		ok = TSMILPageMaker_ExpireDur(self, in_target);
		break;
	case SLIM_SMILTIMER_REPEATDUR:
		ok = TSMILPageMaker_ExpireRepeatDur(self, in_target);
		break;
	case SLIM_SMILTIMER_MIN:
		ok = TSMILPageMaker_ExpireMin(self, in_target);
		break;
	case SLIM_SMILTIMER_MAX:
		ok = TSMILPageMaker_ExpireMax(self, in_target);
		break;
	case SLIM_SMILTIMER_TRANSITION:
		ok = TSMILPageMaker_ExpireTransition(self, in_target);
		break;
	case SLIM_SMILTIMER_TRANSOUT_START:
		ok = TSMILPageMaker_ExpireTransOutStart(self, in_target);
		break;
	case SLIM_SMILTIMER_ANIMATING:
		ok = TSMILPageMaker_ExpireAnimating(self, in_target);
		break;
	case SLIM_SMILTIMER_POLL_ANIMATION:
	case SLIM_SMILTIMER_POLL_PLUGIN:
		ok = TSMILPageMaker_ExpirePoll(self, in_type);
		break;
	case SLIM_SMILTIMER_ZERO_EXPIRE:
		ok = TSMILPageMaker_ExpireZero(self, in_target);
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "invalid timer type");
		ok = slim_false;
		break;
	}

	if (!ok) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
	}
}

static slim_int
TSMILPageMaker_ExpireTimer(TSMILPageMaker *self)
{
	TSMILTimer *timer;
	slim_int start_tick;
	slim_int expire_tick;
	slim_pix timer_pix;
	slim_bool is_expired;
	slim_int type;
	slim_pix target_pix;
	slim_bool ref_checker;
	TSMILBox *target_box;

	start_tick = slimGetTickCount();

	if(TSMILPageMaker_IsError(self)){
		return SLIM_INT_MAX;
	}

	timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);

	while (timer_pix != slim_pix_nil) {
		timer = TSMILPageMaker_LockItem(self, timer_pix);
		expire_tick = timer->fBase.fExpire;
		is_expired = slim_false;
		if (TSMILPageMaker_GetDocTickCount(self) - expire_tick >= 0) {
			is_expired = slim_true;
			type = timer->fType;
			target_pix = timer->fTarget;
			TSMILPageMaker_UnlockItem(self, timer_pix);
			TSMILPageMaker_UnchainItem(self, timer_pix);
			TSMILPageMaker_RemoveItem(self, timer_pix);

			ref_checker = slim_false;
			if (target_pix != slim_pix_nil) {
				if (SLIM_SMILTIMER_ANIMATING == type) {
					TSMILAnimateCtx *ctx;
					ctx = TSMILPageMaker_LocateItem(self, target_pix);
					if (ctx->fAnimateBox != slim_pix_nil) {
						target_box = TSMILPageMaker_LocateItem(self, ctx->fAnimateBox);
						if (TSMILBox_IsRef(target_box)) {
							TSMILBox_SetMediaToken(target_box);
							ref_checker = slim_true;
						}
						TSMILPageMaker_UnlocateItem(self, ctx->fAnimateBox);
					}
					TSMILPageMaker_UnlocateItem(self, target_pix);
				} else {
					target_box = TSMILPageMaker_LocateItem(self, target_pix);
					if (TSMILBox_IsRef(target_box)) {
						TSMILBox_SetMediaToken(target_box);
						ref_checker = slim_true;
					}
					TSMILPageMaker_UnlocateItem(self, target_pix);
				}
			}

			TSMILPageMaker_ExpireTimerOne(self, target_pix, type);
			if (ref_checker) {
				SLIM_ASSERT(target_pix != slim_pix_nil);
				if (SLIM_SMILTIMER_ANIMATING == type) {
					TSMILAnimateCtx *ctx;
					ctx = TSMILPageMaker_LocateItem(self, target_pix);
					if (ctx->fAnimateBox != slim_pix_nil) {
						target_box = TSMILPageMaker_LocateItem(self, ctx->fAnimateBox);
						TSMILBox_SetRefToken(target_box);
						TSMILPageMaker_UnlocateItem(self, ctx->fAnimateBox);
					}
					TSMILPageMaker_UnlocateItem(self, target_pix);
				} else {
					target_box = TSMILPageMaker_LocateItem(self, target_pix);
					TSMILBox_SetRefToken(target_box);
					TSMILPageMaker_UnlocateItem(self, target_pix);
				}
			}
		} else {
			TSMILPageMaker_UnlockItem(self, timer_pix);
		}

		if (!is_expired ||
			(slimGetTickCount() - start_tick > TSMILPageMaker_ExpireTimerMaxStay(self))) {
			break;
		}
		timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	}

	TSMILPageMaker_ScheduleShortestTimer(self);

	if(TSMILPageMaker_IsNeedFormatAll(self)){
		return 0;
	}
	return SLIM_INT_MAX;
}

slim_int
TSMILPageMaker_ExpireTimerBurst(TSMILPageMaker *self)
{
	slim_pix timer_pix;
	TSMILTimer *timer;
	slim_int interval;
	slim_int start_tick;

	start_tick = slimGetTickCount();
	do {
		timer_pix = TSMILPageMaker_ShortestTimerPix(self);
		if (slim_pix_nil == timer_pix)
			return SLIM_E_OK;

		timer = TSMILPageMaker_LocateItem(self, timer_pix);
		interval = timer->fBase.fExpire - TSMILPageMaker_GetDocTickCount(self);
		TSMILPageMaker_UnlocateItem(self, timer_pix);
		if (interval <= 0) {
			TSMILPageMaker_ExpireTimer(self);
		}
		if ((slimGetTickCount() - start_tick) > TSMILPageMaker_ExpireTimerMaxStay(self))
			break;
	} while (interval <= 0);

	if (interval <= 0)
		return SLIM_E_WOULDBLOCK;

	return SLIM_E_OK;
}

slim_int
TSMILTimer_Expire( TSMILTimer *self )
{
	TSMILPageMaker *pmaker;

	pmaker = self->fMaker;

	if (pmaker->fFlag & SLIM_SMILMAKER_SUSPEND)
		return SLIM_INT_MAX;

	if(TSMILPageMaker_IsError(pmaker)){
		return SLIM_INT_MAX;
	}

#ifdef SLIM_CONFIG_DEBUG
	{
		TSMILTimer *timer;
		slim_pix timer_pix;

		timer_pix = TSMILPageMaker_FirstChild(pmaker, pmaker->fTimerRoot);
		timer = TSMILPageMaker_LocateItem(pmaker, timer_pix);
		SLIM_ASSERT(timer->fType == self->fType && timer->fTarget == self->fTarget);
		TSMILPageMaker_UnlocateItem(pmaker, timer_pix);
	}
#endif

	return TSMILPageMaker_ExpireTimer(pmaker);
}


static slim_int
TSMILPageMaker_NotifyBaseTimeToBody(TSMILPageMaker *self)
{
	TSMILBox *body_box;
	slim_pix body_pix;

	body_pix = TSMILPageMaker_GetBodyPix(self);
	if (!body_pix) {
		self->fState = SLIM_SMILPMAKER_STATE_DONE;
		TSMILPageMaker_HandleContentDone(self);
		return SLIM_POLL_CONTINUE;
	}

	if (!TSMILPageMaker_FirstChild(self, body_pix)) {
		self->fState = SLIM_SMILPMAKER_STATE_DONE;
		TSMILPageMaker_HandleContentDone(self);
		return SLIM_POLL_CONTINUE;
	}

	body_box = TSMILPageMaker_LockItem(self, body_pix);
	TSMILBox_SetWaitActive(body_box);
	TSMILPageMaker_UnlockItem(self, body_pix);
	if (!TSMILPageMaker_NotifyBaseTime(self, body_pix, TSMILPageMaker_GetDocTickCount(self))) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return SLIM_POLL_ERROR;
	}
	self->fState = SLIM_SMILPMAKER_STATE_DONE;
	return SLIM_POLL_CONTINUE;
}


static slim_pix
TPageEditor_ElementPeekEventTarget(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *elem;
	slim_pix pix;
	elem = TPageEditor_LocateItem(self, in_element_pix);
	pix = elem->fEventTarget;
	TPageEditor_UnlocateItem(self, in_element_pix);
	return pix;
}


static slim_bool
TSMILPageMaker_FireEventAtTimingValueDB(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILBox *in_box, slim_int in_type_id)
{
	TTimingValueItem *value;
	TTimingValueDB *db;
	slim_pix listener_root_pix;
	slim_pix listener_pix;
	slim_int accept_flag;
	slim_int accept_type;

	SLIM_ASSERT(in_type_id == SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN || in_type_id == SLIM_PAGEEVENT_TYPEID_SMIL_END);

	listener_root_pix = TSMILPageMaker_GetListenerListPix(self, in_outline_pix, in_box);
	if (!listener_root_pix)
		return slim_true;

	if (in_type_id == SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN)
		accept_type = SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN;
	else {
		SLIM_ASSERT(in_type_id == SLIM_PAGEEVENT_TYPEID_SMIL_END);
		accept_type = SLIM_PAGEEVENT_TYPEID_SMIL_END;
	}

	db = TSMILPageMaker_TimingValueDB(self);
	listener_pix = TTimingValueDB_FirstChild(db, listener_root_pix);
	while (listener_pix) {
		value = TTimingValueDB_LockItem(db, listener_pix);
		accept_flag = TTimingValueItem_AcceptFlag(value, self);
		if (accept_flag == accept_type) {
			if (!TSMILPageMaker_ExpireAsIfFired(self, in_outline_pix, in_box, value)) {
				TTimingValueDB_UnlockItem(db, listener_pix);
				return slim_false;
			}
		}
		TTimingValueDB_UnlockItem(db, listener_pix);
		listener_pix = TTimingValueDB_Next(db, listener_pix);
	}

 	return slim_true;
}


static void
TSMILPageMaker_FireEventAtOutlineElement(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILBox *in_box, slim_int in_type_id)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_pix editor_pix, target_pix;

	SLIM_ASSERT(TSMILBox_HasDuration(in_box) || TSMILBox_IsA(in_box));
	editor_pix = TSMILPageMaker_GetEditorPix(self, in_outline_pix);
	if (!editor_pix) {
		if (!TSMILPageMaker_FireEventAtTimingValueDB(self, in_outline_pix, in_box, in_type_id)) {
			/* error ignored */
			return;
		}
		return;
	}
	target_pix = TPageEditor_ElementPeekEventTarget(editor, editor_pix);
	if (!target_pix)
		return;
	TPageEditor_FireEventAtEventTarget(editor, target_pix, in_type_id);
}


static slim_bool
TSMILPageMaker_CloseA(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_bool ok;

	if(!in_box->uElement.fBase.fEditorElement)
		return slim_true; /* no need to close */
	
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendCloseElement(TSMILPageMaker_Editor(self), &self->fBase.fBeforeThis, in_box->uElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	
	return ok;
}


static slim_pix
getARegionEditorPix(TSMILPageMaker *self, slim_pix in_a_pix)
{
	slim_pix child_pix, result_pix, region_pix;
	TSMILBox *box;
	TSMILBox *region;
	
	region_pix = result_pix = slim_pix_nil;
	child_pix = TSMILPageMaker_FirstChild(self, in_a_pix);
	if(child_pix == slim_pix_nil)
		return slim_pix_nil;
	
	box = TSMILPageMaker_LockItem(self, child_pix);
	region_pix = TSMILPageMaker_GetRegionPix(self, box);
	TSMILPageMaker_UnlockItem(self, child_pix);
	if(!region_pix)
		return slim_pix_nil;
	
	region = TSMILPageMaker_LocateItem(self, region_pix);
	if(region){
		result_pix = region->uRegionElement.fBase.fEditorElement;
	}
	TSMILPageMaker_UnlocateItem(self, region_pix);
	return result_pix;
}


/* similar to THTMLPageMaker_ValidateAccesskey */
static slim_int
TSMILPageMaker_ValidateAccessKey(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	/* Ugh! this method needs to be overridden? */
	TI18NChar one_char;
	slim_int read_len, charset;
	slim_split_ss ss;

	SLIM_SPLIT_SS_SET(ss, in_s, in_len);
	slim_ss_zapwhite(&ss.s, &ss.len);
	charset = TPageOutline_ContentStringCharSet(TSMILPageMaker_Outline(self));
	CharSet_GetChar(charset, ss.s, ss.len, &read_len, &one_char);
	if (read_len < 0)
		return 0;
	/* Ugh! how should be the multi byte character treated? */
	if (one_char.fType == SLIM_I18NCHAR_TYPE_ASCII)
		return one_char.fChar[0];
	return 0;
}

/*similar to THTMLPageMaker_OpenA */
static slim_bool
TSMILPageMaker_OpenA(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_offlen *in_href, slim_offlen *in_accesskey, slim_bool in_lookup_css, slim_pix in_element_pix, slim_pix *out_elem_pix)
{
	TElementStyle style;
	TURLString href_url;
	slim_int href_off, href_len, err;
	slim_char *s;
	slim_pix event_target_pix, listener_pix, parent_pix, result_style_pix;
	TFixedString link_target;
	TPageEventTarget *target;
	slim_int pseudo, accept_event_type;
	TPageDepot *depot;
	TPageEditor *editor;
	TPageOutline *outline;
	slim_pix elem_pix;
	TEditorItem_Element *element;
	slim_bool ok;

	result_style_pix = slim_pix_nil;
	depot = TSMILPageMaker_PageDepot(self);
	editor = TSMILPageMaker_Editor(self);
	elem_pix = slim_pix_nil;

	if (in_href) {
		href_off = in_href->off;
		href_len = in_href->len;
	} else {
		href_off = href_len = 0;
	}

	outline = TSMILPageMaker_Outline(self);
	s = TSMILPageMaker_LockContentString(self, href_off);
	href_url = slim_nil;
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
		s, href_len,
		TPageOutline_ContentStringCharSet(outline),
		TPageOutline_OriginalCharSet(outline),
		TSMILPageMaker_SchemeInfoClass(self), &href_url, slim_nil);
	TSMILPageMaker_UnlockContentString(self);
	if(err != SLIM_E_OK)
		return slim_false;

	if(!TSMILPageMaker_InitAStyle(self, &style, in_box_pix, href_url, in_lookup_css, &pseudo, &result_style_pix))
		goto error_exit;

	if (in_element_pix) {
		parent_pix = in_element_pix;		
	} else {
		parent_pix = getARegionEditorPix(self, in_box_pix);
		if (parent_pix == slim_pix_nil) {
			parent_pix = TSMILPageMaker_GetParentEditorPix(self, in_box_pix);
		}
		if (slim_pix_nil == parent_pix)
			goto error_exit;
	}

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendElement(TSMILPageMaker_Editor(self), parent_pix, &self->fBase.fBeforeThis,
		in_box_pix, &style, &elem_pix);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if(!ok)
		goto error_exit;
    *out_elem_pix = elem_pix;

	if (!in_href) {
		TURLString_Delete(href_url);
		return slim_true;
	}

	event_target_pix = TPageEditor_ElementEventTarget(TSMILPageMaker_Editor(self), elem_pix, in_box_pix);	
	if (event_target_pix == slim_pix_nil)
		goto error_exit;
	
	link_target = TNetDoc_BaseTarget(TSMILPageMaker_NetDoc(self));
	if(link_target)
		link_target = FixedString_NewFS(link_target);
	
	listener_pix = TPageDepot_NewSrcAnchorListener(depot, href_url, link_target);
	TURLString_Delete(href_url);
	href_url = slim_nil;
	if (link_target)
		TFixedString_Delete(link_target);
	
	if (listener_pix == slim_pix_nil)
		return slim_false;

	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);

	target = TPageDepot_LockItem(depot, event_target_pix);

	if (in_accesskey && in_accesskey->len > 0) {
		s = TSMILPageMaker_LockContentString(self, in_accesskey->off);
		target->fAccessKey = TSMILPageMaker_ValidateAccessKey(self, s, in_accesskey->len);
		TSMILPageMaker_UnlockContentString(self);
	}

	element = TPageEditor_LocateItem(editor, elem_pix);
	if (CSSParser_IsPseudo(pseudo, SLIM_TKID_CSSPD_visited)){
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_VISITED;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_VISITED;
	}else if (CSSParser_IsPseudo(pseudo, SLIM_TKID_CSSPD_link)){
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
	}
	TPageEditor_UnlocateItem(editor, elem_pix);

	TPageDepot_UnlockItem(depot, event_target_pix);

	/* pseudo :focus */
	accept_event_type = SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR;
	
	listener_pix = TPageDepot_NewObserveStateListener(depot, accept_event_type, result_style_pix);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	
	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
	
	return slim_true;
	
error_exit:
	if(href_url)
		TURLString_Delete(href_url);
	
	return slim_false;
}


static slim_bool
TSMILPageMaker_NotifyBaseTimeToOneAnimate(TSMILPageMaker *self, slim_pix in_pix, slim_int in_base_time)
{
	slim_bool ok;
	slim_int begin;
	TSMILBox *box;

	ok = TSMILPageMaker_TestSystemTestAttributes(self, in_pix);
	if (!ok)
		return slim_true;

	box = TSMILPageMaker_LockItem(self, in_pix);
	if(TSMILBox_SMIL_TKID(box) != SLIM_TKID_SMILEL_animate && TSMILBox_SMIL_TKID(box) != SLIM_TKID_SMILEL_animateColor){
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true; /* just ignore for param and other tag */
	}

	if (TSMILBox_IsBeginNeedResolved(box) || TSMILBox_IsBeginIndefinite(box)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	if (TSMILBox_IsStaticEndExpired(box)) {
		TSMILBox_SetReady(box);
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	TSMILBox_BaseTickCount(box) = in_base_time;
	TSMILBox_SetBaseTickResolved(box);
	begin = TSMILBox_RelativeBeginTime(box);

	begin = SLIM_MAX(begin, 0);
	if(begin == SLIM_INT_MAX){
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	if (TSMILBox_IsEndDefinite(box) && begin > TSMILBox_StaticEnd(box)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	if (!TSMILPageMaker_RegisterTimer(self, in_pix, box, begin, SLIM_SMILTIMER_BEGIN_STATIC)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_false;
	}
	TSMILBox_SetWaitActive(box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	return slim_true;
}


static slim_bool
TSMILPageMaker_NotifyBaseTimeToAnimates(TSMILPageMaker *self, slim_pix in_media_pix, TSMILBox *in_box)
{
	slim_pix child_pix;
	slim_int base_time;

	child_pix = TSMILPageMaker_FirstChild(self, in_media_pix);
	if (!child_pix) {
		return slim_true;
	}

	base_time = TSMILPageMaker_GetDocTickCount(self);
	while (child_pix) {
		if (!TSMILPageMaker_NotifyBaseTimeToOneAnimate(self, child_pix, base_time)) {
			return slim_false;
		}
		child_pix = TSMILPageMaker_NextItem(self, child_pix);
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_NotifyBaseTime(TSMILPageMaker *self, slim_pix in_pix, slim_int in_base_time)
{
	slim_bool ok;
	slim_int begin;
	TSMILBox *box;

	ok = TSMILPageMaker_TestSystemTestAttributes(self, in_pix);
	if (!ok)
		return slim_true;

	box = TSMILPageMaker_LockItem(self, in_pix);
	if (!TSMILBox_IsPlayable(box)) {
		/* just ignore */
		TSMILPageMaker_UnlockItem(self, in_pix);
		TSMILPageMaker_NotifyEndToParent(self, in_pix);
		return slim_true;
	}

	TSMILBox_ResetTimingValues(box);
	TSMILBox_BaseTickCount(box) = in_base_time;
	TSMILBox_SetBaseTickResolved(box);
	if (TSMILBox_IsA(box)) {
		begin = 0;
		TSMILBox_SetReady(box);
	} else {
		begin = TSMILBox_RelativeBeginTime(box);
	}

	begin = SLIM_MAX(begin, 0);
	if(begin == SLIM_INT_MAX){
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	if (TSMILBox_IsEndDefinite(box) && begin > TSMILBox_StaticEnd(box)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_true;
	}

	if (!TSMILPageMaker_RegisterTimer(self, in_pix, box, begin, SLIM_SMILTIMER_BEGIN_STATIC)) {
		TSMILPageMaker_UnlockItem(self, in_pix);
		return slim_false;
	}
	TSMILBox_SetWaitActive(box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	return slim_true;
}


static slim_bool
TSMILPageMaker_StartSeq(TSMILPageMaker *self, slim_pix in_start_pix, TSMILBox *in_box)
{
	slim_pix child_pix;
	slim_int base_time;

	child_pix = TSMILPageMaker_FirstChild(self, in_start_pix);
	if (!child_pix) {
		return (slim_pix_nil != TSMILPageMaker_RegisterTimer(self, in_start_pix, in_box, 0, SLIM_SMILTIMER_END_STATIC));
	}
	if(TSMILBox_SMIL_TKID(in_box) != SLIM_TKID_SMILEL_body){
		TSMILBox_SetActive(in_box);
	}


	self->fLastActivatedPix = child_pix;
	base_time = TSMILPageMaker_GetDocTickCount(self);
	if (!TSMILPageMaker_NotifyBaseTime(self, child_pix, base_time)) {
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_StartBody(TSMILPageMaker *self, slim_pix in_start_pix, TSMILBox *in_box)
{
	return TSMILPageMaker_StartSeq(self, in_start_pix, in_box);
}


static slim_bool
TSMILPageMaker_StartPar(TSMILPageMaker *self, slim_pix in_start_pix, TSMILBox *in_box)
{
	slim_pix child_pix;
	slim_int base_time;

	TSMILBox_SetActive(in_box);
	child_pix = TSMILPageMaker_FirstChild(self, in_start_pix);
	if (!child_pix) {
		return (slim_pix_nil != TSMILPageMaker_RegisterTimer(self, in_start_pix, in_box, 0, SLIM_SMILTIMER_END_STATIC));
	}

	base_time = TSMILPageMaker_GetDocTickCount(self);
	while (child_pix) {
		if (!TSMILPageMaker_NotifyBaseTime(self, child_pix, base_time)) {
			return slim_false;
		}
		child_pix = TSMILPageMaker_NextItem(self, child_pix);
	}
	return slim_true;
}

/* legacy */
static slim_bool
TSMILPageMaker_StartSwitch(TSMILPageMaker *self, slim_pix in_start_pix, TSMILBox *in_box)
{
	slim_bool passed;
	slim_pix child_pix;
	slim_int base_time;

	TSMILBox_SetActive(in_box);
	child_pix = TSMILPageMaker_FirstChild(self, in_start_pix);
	if (slim_pix_nil == child_pix) {
		return (slim_pix_nil != TSMILPageMaker_RegisterTimer(self, in_start_pix, in_box, 0, SLIM_SMILTIMER_END_STATIC));
	}

	base_time = TSMILPageMaker_GetDocTickCount(self);
	while (child_pix) {
		passed = TSMILPageMaker_TestSystemTestAttributes(self, child_pix);
		if (passed) {
			if (!TSMILPageMaker_NotifyBaseTime(self, child_pix, base_time)) {
				return slim_false;
			}
			return slim_true;
		}
		child_pix = TSMILPageMaker_NextItem(self, child_pix);
	}
	return slim_true;
}


/* ugh! dirty! */
static slim_bool
TSMILPageMaker_PlayCorruptPlugin(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TElementStyle style;
	slim_bool in_a;
	slim_pix parent_pix;
	TSMILBox *parent_box;

	SLIM_ASSERT(!TSMILPageMaker_IsPluginInstanceCreated(self, in_box));

	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	SLIM_ASSERT(parent_pix);
	parent_box = TSMILPageMaker_LockItem(self, parent_pix);

	in_a = TSMILBox_IsA(parent_box);
	if (in_a) {
		slim_offlen href, accesskey;
		slim_bool ok;
		slim_bool has_href;

		href.off = href.len = 0;
		has_href = TSMILPageMaker_FindAttribute(self, parent_box, SLIM_TKID_SMILAT_href, &href.off, &href.len);
		ok = TSMILPageMaker_FindAttribute(self, parent_box, SLIM_TKID_SMILAT_accesskey, &accesskey.off, &accesskey.len);
		if (!ok) {
			accesskey.off = accesskey.len = 0;
		}

		parent_box->uElement.fBase.fEditorElement = slim_pix_nil;
		if (has_href)
			ok = TSMILPageMaker_OpenA(self, parent_pix, parent_box, &href, &accesskey, slim_true, parent_box->uElement.fBase.fEditorElement, &parent_box->uElement.fBase.fEditorElement);
		else
			ok = TSMILPageMaker_OpenA(self, parent_pix, parent_box, slim_nil, &accesskey, slim_true, parent_box->uElement.fBase.fEditorElement, &parent_box->uElement.fBase.fEditorElement);
		if (!ok) {
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return slim_false;
		}
	}

	if (TSMILBox_Appearance(in_box) == SLIM_E_SMIL_APPEARANCE_ACTING) {
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return slim_true;
	}

	if (!TSMILPageMaker_InitStyle(self, &style, in_pix, in_box, slim_false)) {
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return slim_false;
	}

	if (!TSMILPageMaker_PlayCorruptImage(self, in_pix, in_box, &style)) {
		TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return slim_false;
	}
	TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));

	if (TSMILBox_IsAudio(in_box)) {
		if (!TPageEditor_HideBox(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement)) {
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return slim_false;
		}
	}

	if (in_a) {
		TSMILBox_SetActive(parent_box);
		TSMILBox_Appearance(parent_box) = SLIM_E_SMIL_APPEARANCE_ACTING;
		if (!TSMILPageMaker_CloseA(self, parent_pix, parent_box)) {
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return slim_false;
		}
	}
	TSMILPageMaker_UnlockItem(self, parent_pix);

	return slim_true;
}


static slim_bool
TSMILPageMaker_StartMedia(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TElementStyle style;
	slim_bool res;
	slim_bool in_a;
	slim_pix parent_pix;
	TSMILBox *parent_box;
	TSMILMediaInfo *info;

	SLIM_DP(("StartMedia"));

	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	SLIM_ASSERT(parent_pix);
	parent_box = TSMILPageMaker_LockItem(self, parent_pix);

	in_a = TSMILBox_IsA(parent_box);
	if (in_a) {
		slim_offlen href, accesskey;
		slim_bool ok;
		slim_bool has_href;

		href.off = href.len = 0;
		has_href = TSMILPageMaker_FindAttribute(self, parent_box, SLIM_TKID_SMILAT_href, &href.off, &href.len);
		ok = TSMILPageMaker_FindAttribute(self, parent_box, SLIM_TKID_SMILAT_accesskey, &accesskey.off, &accesskey.len);
		if (!ok) {
			accesskey.off = accesskey.len = 0;
		}
		parent_box->uElement.fBase.fEditorElement = slim_pix_nil;
		if (has_href)
			ok = TSMILPageMaker_OpenA(self, parent_pix, parent_box, &href, &accesskey, slim_true, parent_box->uElement.fBase.fEditorElement, &parent_box->uElement.fBase.fEditorElement);
		else
			ok = TSMILPageMaker_OpenA(self, parent_pix, parent_box, slim_nil, &accesskey, slim_true, parent_box->uElement.fBase.fEditorElement, &parent_box->uElement.fBase.fEditorElement);
		if (!ok) {
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return slim_false;
		}
	}

	if (TSMILBox_Appearance(in_box) == SLIM_E_SMIL_APPEARANCE_ACTING) {
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return slim_true;
	}
	if (!TSMILPageMaker_InitStyle(self, &style, in_pix, in_box, slim_false)) {
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return slim_false;
	}
	res = TSMILPageMaker_PlayMedia(self,  in_pix, in_box, &style);
	TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));

	if (in_a) {
		TSMILBox_SetActive(parent_box);
		TSMILBox_Appearance(parent_box) = SLIM_E_SMIL_APPEARANCE_ACTING;
		if (!TSMILPageMaker_CloseA(self, parent_pix, parent_box)) {
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return slim_false;
		}
		if (TSMILBox_IsAudio(in_box)) {
			SLIM_ASSERT(parent_box->uElement.fBase.fEditorElement);
			if (!TPageEditor_HideBox(TSMILPageMaker_Editor(self), parent_box->uElement.fBase.fEditorElement)) {
				TSMILPageMaker_UnlockItem(self, parent_pix);
				return slim_false;
			}
		}
	}
	TSMILPageMaker_UnlockItem(self, parent_pix);

	/* ugh! dirty! */
	if (TSMILBox_IsEmbed(in_box)) {
		if (!TSMILPageMaker_IsPluginInstanceCreated(self, in_box)) {
			if (slim_pix_nil == in_box->uMediaElement.fCorruptImagePix) {
				SLIM_ASSERT(in_box->uMediaElement.fBase.fEditorElement);
				TSMILPageMaker_RemoveElement(self, in_pix, in_box);
				TSMILBox_SetPluginFound(in_box, slim_false);
				SLIM_ASSERT(!in_box->uMediaElement.fBase.fEditorElement);
				res = TSMILPageMaker_PlayCorruptPlugin(self, in_pix, in_box);
				if (res)
					res = TSMILPageMaker_CheckTargetAndListener(self, in_pix, in_box);
			}
		}
	}

	if (!res) {
		TSMILBox_SetReady(in_box);
		TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_NONE;
		TSMILPageMaker_NotifyEndToParent(self, in_pix);
		return slim_true;
	}

	info = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fMediaInfoPix);
	info->fState = SLIM_SMIL_MEDIA_STATE_PLAYING;
	TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fMediaInfoPix);

	if (TSMILPageMaker_HasChildElementWithTKID(self, in_pix, SLIM_TKID_SMILEL_area)) {
		slim_pix named_map_pix;
		named_map_pix = TSMILPageMaker_NewPixNamedMap(self, in_pix);
		if (slim_pix_nil == named_map_pix) {
			SLIM_SMIL_TRACE();
			return slim_false; /* TODO: tidy */
		}
		in_box->uMediaElement.fNamedMapPix = named_map_pix;
	}

	return slim_true;
}

static slim_bool
TSMILPageMaker_DoActiveA(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int err;
	slim_int off, len;
	slim_char *s;

	SLIM_ASSERT(TSMILBox_IsA(in_box));

	if (!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_href, &off, &len)) {
		return slim_false;
	}
	s = TSMILPageMaker_LockContentString(self, 0);
	err = TSMILPageMaker_SetLocationSS(self, s + off, len);
	TSMILPageMaker_UnlockContentString(self);
	if (SLIM_E_OK != err) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_StartA(TSMILPageMaker *self, slim_pix in_start_pix, TSMILBox *in_box)
{
	slim_pix media_pix;
	slim_int base_time;

	SLIM_ASSERT(TSMILBox_IsA(in_box));

	media_pix = TSMILPageMaker_FirstChild(self, in_start_pix);
	if (!media_pix && SLIM_SMIL_ACTUATE_TYPE_ONLOAD == TSMILPageMaker_GetActuateType(self, in_start_pix)) {
		return TSMILPageMaker_DoActiveA(self, in_box);
	}

	if (!media_pix) {
		return slim_false;
	}
	base_time = TSMILPageMaker_GetDocTickCount(self);
	return TSMILPageMaker_NotifyBaseTime(self, media_pix, base_time);
}


slim_bool
TSMILPageMaker_StartElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool res;
	slim_int err;

	SLIM_DP(("StartElement"));
	SLIM_ASSERT(TSMILBox_StateReady(in_box) || TSMILBox_StateWaitActive(in_box));
	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_body) {
		res = TSMILPageMaker_StartBody(self, in_pix, in_box);
	} else if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_seq) {
		res = TSMILPageMaker_StartSeq(self, in_pix, in_box);
	} else if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_par) {
		res = TSMILPageMaker_StartPar(self, in_pix, in_box);
	} else if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_switch) {
		res = TSMILPageMaker_StartSwitch(self, in_pix, in_box);
	} else if (TSMILBox_IsMedia(in_box)) {
		if (TSMILBox_IsMedia(in_box) && TSMILPageMaker_ActualDisplayDur(self, in_box) <= 0) {
			SLIM_DP(("omit StartMedia"));
			res = slim_true;
		} else {
			res = TSMILPageMaker_StartMedia(self, in_pix, in_box);
		}
		if (TSMILBox_IsAnimatable(in_box)) {
			res = res & TSMILPageMaker_NotifyBaseTimeToAnimates(self, in_pix, in_box);
		}
		if (res) {
			err = TSMILPageMaker_NotifyBaseTimeToAreas(self, in_pix);
			res = SLIM_E_OK == err ? slim_true : slim_false;
		}
	} else if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_a) {
		res = TSMILPageMaker_StartA(self, in_pix, in_box);
	} else if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor) {
		res = TSMILPageMaker_StartAnimate(self, in_pix, in_box);
#ifdef SLIM_CONFIG_DEBUG
		if(!res)
			SLIM_DP(("animate fail, just ignore"));
#endif
		return slim_true;
	} else if (SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(in_box)) {
		err = TSMILPageMaker_PostAppendAreaElement(self, in_pix);
		if (SLIM_E_OK == err) {
			if (SLIM_SMIL_ACTUATE_TYPE_ONLOAD == TSMILPageMaker_GetActuateType(self, in_pix)) {
				err = TSMILPageMaker_PostActuateAreaElement(self, in_pix);
			}
		}
		res = (SLIM_E_OK == err ? slim_true : slim_false);
	} else {
		SLIM_ASSERT_MSG(slim_false, "invalid element, ignore");
		return slim_false;
	}
	return res;
}


static slim_int
TPageEditor_GetElementID(TPageEditor *editor, slim_pix in_pix)
{
	TEditorItem_Element *element;
	slim_int id;

	element = TPageEditor_LocateItem(editor, in_pix);
	id = element->fType->fID;
	TPageEditor_UnlocateItem(editor, in_pix);
	return id;
}


static void
TPageDepot_TidyMostListener(TPageDepot *self, slim_pix in_event_target_pix)
{
	slim_pix pix, prev_pix;
	TPageEventListener *listener;
	TSMILPageEventListener_CallBack *smil_listener;
	slim_bool tidy;

	prev_pix = pix = TPageDepot_FirstChild(self, in_event_target_pix);
	while(pix){
		prev_pix = pix;
		pix = TPageDepot_NextItem(self, pix);

		listener = TPageDepot_LockItem(self, prev_pix);
		if(listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK){
			smil_listener = (TSMILPageEventListener_CallBack *)listener;
			tidy = smil_listener->uObject.fTidyWhenDelete;
		}else {
			tidy = slim_true;
		}
		if(tidy)
			TPageDepot_TidyEventListener(self, prev_pix, listener);
		TPageDepot_UnlockItem(self, prev_pix);

		if(tidy)
			TPageDepot_UnchainItem(self, prev_pix);
	}
}


void
TPageEditor_LoseFocusTarget(TPageEditor *self, slim_pix in_editor_pix)
{
	TBrowserPane *pane;
	TEditorItem_Element *elem;
	slim_pix target_pix;
	TPageEventTarget *event_target;
	elem = TPageEditor_LocateItem(self, in_editor_pix);
	target_pix = elem->fEventTarget;
	TPageEditor_UnlocateItem(self, in_editor_pix);
	if(target_pix){
		pane = self->fPane;
#if 1
		if(pane->fFocusedEventTarget == target_pix){
			pane->fFocusedEventTarget = slim_pix_nil;
			/* ugh! lost focus, but no event or change style */
		}
#endif
		event_target = TPageDepot_LocateItem(TPageEditor_PageDepot(self), target_pix);
		event_target->fCommon.fType = SLIM_PAGEFOCUSTARGET_TYPEs; /* ugh! */
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), target_pix);
		TPageDepot_TidyMostListener(TPageEditor_PageDepot(self), target_pix);
		TPageDepot_RemoveItem(TPageEditor_PageDepot(self), target_pix);
		{
			TPageDepot *depot = TPageEditor_PageDepot(self);
			if (depot->fHeadTabbableEventTarget == target_pix)
				depot->fHeadTabbableEventTarget = slim_pix_nil;
			if (depot->fTailTabbableEventTarget == target_pix)
				depot->fTailTabbableEventTarget = slim_pix_nil;
			if (depot->fAltHeadTabbableEventTarget == target_pix)
				depot->fAltHeadTabbableEventTarget = slim_pix_nil;
			if (depot->fAltTailTabbableEventTarget == target_pix)
				depot->fAltTailTabbableEventTarget = slim_pix_nil;
		}
		elem = TPageEditor_LocateItem(self, in_editor_pix);
		elem->fEventTarget = slim_pix_nil;
		TPageEditor_UnlocateItem(self, in_editor_pix);
		if (self->fPageLayout->fTrackingFocusTarget == target_pix)
			self->fPageLayout->fTrackingFocusTarget = slim_pix_nil;
	}
}

slim_bool
TPageEditor_ChangeStyleNoFlush(TPageEditor *self, slim_pix in_element_pix, void *in_style_tuple)
{
	TEditorItem_Element *elem;
	TRect r, rr;
	slim_int box_type, effect, effect_flag, e, px, unit, flag;
	slim_bool ok, move, additional_inval = slim_false, size_changed, need_reformat = slim_false;
	TElementStyleClass *style_class;
	TElementStyle empty_style;
	TElementStyleReader reader;
	TElementStyleInitializer init;
	TEditorFormatState format_state;
	TStyleTuple *style_tuple;
	TPageLayout *layout;
	TPageDepot *depot;

	SLIM_INT_UNINITIALIZE(effect);
	SLIM_INT_UNINITIALIZE(effect_flag);

	slim_memset(&init, 0, sizeof(TElementStyleInitializer));

	elem = TPageEditor_LocateItem(self, in_element_pix);
	if (elem->fBox) {
		box_type = TPageEditor_ItemTypeID(self, elem->fBox);
	} else {
		box_type = SLIM_EDITOR_TYPEID_NONE;
	}
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (box_type == SLIM_EDITOR_TYPEID_NONE)
		return slim_true;
	style_class = TPageEditor_ElementStyleClass(self);
	style_tuple = (TStyleTuple*)in_style_tuple;
	move = slim_false;
	switch (style_tuple->uObject.fName) {
	case SLIM_STYLE_NAME_LEFT:
	case SLIM_STYLE_NAME_TOP:
	case SLIM_STYLE_NAME_RIGHT:
	case SLIM_STYLE_NAME_BOTTOM:
		if (style_tuple->uScalar.fEnum != SLIM_STYLE_ENUM_AUTO &&
			style_tuple->uScalar.fEnum != SLIM_STYLE_ENUM_INHERIT) {
			move = slim_true;
		}
		break;
	default:
		break;
	}

	TElementStyle_Initialize(&empty_style, style_class);
	elem = TPageEditor_LockItem(self, in_element_pix);
	if (move) {
		TElementStyleReader_Locate(&reader, &elem->fCurrentStyle, style_class);
		if (!TElementStyleReader_EnumOrInteger(&reader, style_tuple->uObject.fName, &e, &px, &unit) ||
		    e == SLIM_STYLE_ENUM_AUTO)
			move = slim_false;
		TElementStyleReader_Unlocate(&reader);
		if (move) {
			additional_inval = slim_true;
			TPageEditor_ElementRectForInval(self, in_element_pix, &rr);
		}
	}

	ok = ElementStyle_StartInit(&init, style_class, &elem->fElementStyle, &empty_style, SLIM_STYLE_TYPE_ANON);
	if (ok) {
		effect = ElementStyle_Init_AddTuple_DetermineEffect(&init,
			in_style_tuple, TEditorItem_Element_IsReplaced(elem), &effect_flag, TBrowserPane_Mag(self->fPane));
		ok = ElementStyle_EndInit(&init);
	}
	TPageEditor_UnlockItem(self, in_element_pix);
	if (!ok)
		return slim_false;

	if (effect == SLIM_STYLE_EFFECT_NONE)
		return slim_true;	/* no change */
	if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		additional_inval = slim_true;
		TPageEditor_ElementRectForInval(self, in_element_pix, &rr);
	} else if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_RESIZE
			&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		TPageEditor_CheckOutlineHangs(self, in_element_pix, &need_reformat);
		if (need_reformat)
			effect = SLIM_STYLE_EFFECT_REFORMAT;
	}

	if (!TPageEditor_ComputeElementStyleX(self, in_element_pix, &flag))
		return slim_false;

	if ((effect_flag & SLIM_STYLE_EFFECT_FLAG_ZINDEX)
		&& TPageEditor_AdjustZOrder(self, in_element_pix, slim_false)
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		TPageLayout_ContentRect(self->fPageLayout, &rr);
		additional_inval = slim_true;
	}

	if (effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT
		&& effect <= SLIM_STYLE_EFFECT_REPOSITION) {
		ok = TPageEditor_UpdateOutlineHangs(self, in_element_pix, &need_reformat);
		if (!ok)
			return slim_false;
		if (need_reformat)
			effect = SLIM_STYLE_EFFECT_REFORMAT;
		else
			effect = SLIM_STYLE_EFFECT_REPOSITION;
	}

	if (move)
		effect = SLIM_STYLE_EFFECT_REDRAW;

	depot = TPageEditor_PageDepot(self);

	switch (effect) {
	case SLIM_STYLE_EFFECT_REPOSITION:
		layout = self->fPageLayout;
		size_changed = TPageEditor_UpdateDocumentSize(self);
		if (size_changed) {
			TPageEditor_AdjustDisplayPosition(self, layout->fDisplayLeft, layout->fDisplayTop);
			TPageLayout_CheckDelayedScroll(layout, slim_false);
		}
		SLIM_DP(("reposition by ChangeStyle"));
		TPageDepot_HideChildren(depot);
		if (!size_changed && additional_inval) {
			TBrowserPane_AWSInvalRect(self->fPane, &rr);
		}
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		if (move) {
			TPageDepot_MarkEventTargetListAsDirty(depot);
			TPageDepot_CollectBlinkerRect(depot);
		}
#endif
		if (size_changed) {
			TPageLayout_AdjustVScroll(layout, slim_true);
			TPageLayout_AdjustHScroll(layout, slim_true);
			TPageEditor_Draw(self, slim_nil);
			TPageLayout_ScrollDone(layout);
		} else {
			TPageEditor_ElementRectForInval(self, in_element_pix, &r);
			TBrowserPane_AWSInvalRect(self->fPane, &r);
#if 0
			TBrowserPane_AWSUpdatePane(self->fPane);
#endif
		}
		break;
	case SLIM_STYLE_EFFECT_REDRAW:
		SLIM_DP(("redraw by ChangeStyle"));
		TPageDepot_HideChildren(depot);
		if (additional_inval) {
			TBrowserPane_AWSInvalRect(self->fPane, &rr);
		}
		if (move) {
			TPageDepot_MarkEventTargetListAsDirty(depot);
			TPageDepot_CollectBlinkerRect(depot);
		}
		TPageEditor_ElementRectForInval(self, in_element_pix, &r);
		TBrowserPane_AWSInvalRect(self->fPane, &r);
#if 0
		TBrowserPane_AWSUpdatePane(self->fPane);
#endif
		break;
	case SLIM_STYLE_EFFECT_REFORMAT:
		SLIM_DP(("reformat by ChangeStyle"));
		TPageEditor_ReformatFloatBase(self, in_element_pix);
		format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
		TPageEditor_FormatAll(self, &format_state);
		break;
	case SLIM_STYLE_EFFECT_REPAGEMAKE:
		SLIM_DP(("repagemake by ChangeStyle"));
		TPageEditor_ReformatFloatBase(self, in_element_pix);
		format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
		TPageEditor_FormatAll(self, &format_state);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	return slim_true;
}

/* in_elemnt_pix is region's pix (that is, uElement.fEditor) */
slim_pix
TPageEditor_ParaFromElement(TPageEditor *self, slim_pix in_element_pix)
{
	slim_int type;
	slim_pix block_pix;

	type = TPageEditor_ElementBoxTypeID(self, in_element_pix);
	switch(type){
	case SLIM_EDITOR_TYPEID_BLOCK:
		block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
		break;
	case SLIM_EDITOR_TYPEID_INLINE:
		block_pix = TPageEditor_ElementBoxPix(self, TPageEditor_AncestorBlockElement(self, in_element_pix));
		break;
	default:
		return slim_pix_nil;
	}
	return TPageEditor_LastChild(self, block_pix);
}


slim_bool
TPageEditor_DeleteBox(TPageEditor *editor, slim_pix in_editor_pix)
{
	slim_pix child_pix;
	slim_int type;
	slim_pix a_child_pix;

	SLIM_ASSERT(TPageEditor_GetElementID(editor, in_editor_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
	if (!TPageEditor_ParentItem(editor, in_editor_pix)) {
		return slim_true;
	}

	if (!TPageEditor_HideBox(editor, in_editor_pix)) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}

	child_pix = TPageEditor_FirstChild(editor, in_editor_pix);
	while (child_pix != slim_pix_nil) {
		type = TPageEditor_ItemTypeID(editor, child_pix);
		switch (type) {
		case SLIM_EDITOR_TYPEID_ELEMENT:
			a_child_pix = TPageEditor_FirstChild(editor, child_pix);
			if (a_child_pix != slim_pix_nil) {
				TPageEditor_TextNodeDeleteBoxPix(editor, a_child_pix);
				TPageEditor_DeleteTextNode(editor, a_child_pix);
			}
			TPageEditor_ElementDeleteCloseBoxPix(editor, child_pix);
			TPageEditor_ElementDeleteBoxPix(editor, child_pix);
			TPageEditor_ElementInvalidateEventTarget(editor, child_pix);
			TPageEditor_NotifyUnchainNode(editor, child_pix);
			TPageEditor_UnchainItem(editor, child_pix);
			break;
		case SLIM_EDITOR_TYPEID_TEXTNODE:
			TPageEditor_TextNodeDeleteBoxPix(editor, child_pix);
			TPageEditor_DeleteTextNode(editor, child_pix);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		child_pix = TPageEditor_FirstChild(editor, in_editor_pix);
	}

	TPageEditor_ElementDeleteCloseBoxPix(editor, in_editor_pix);
	TPageEditor_ElementDeleteBoxPix(editor, in_editor_pix);
	TPageEditor_ElementInvalidateEventTarget(editor, in_editor_pix);
	TPageEditor_ElementDeleteEventTarget(editor, in_editor_pix);
	TPageEditor_NotifyUnchainNode(editor, in_editor_pix);
	TPageEditor_UnchainItem(editor, in_editor_pix);
	TPageEditor_DeleteElement(editor, in_editor_pix);

	return slim_true;
}


slim_bool
TPageEditor_HideBox(TPageEditor *editor, slim_pix in_editor_pix)
{
	TStyleTuple_Scalar tuple;
	SLIM_ASSERT(TPageEditor_GetElementID(editor, in_editor_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
	if(!TPageEditor_ParentItem(editor, in_editor_pix)){
		SLIM_ASSERT(slim_false);
		return slim_true;
	}

	TStyleTuple_Tidy((TStyleTuple*)&tuple);
	tuple.fType = SLIM_STYLE_TUPLE_ENUM;
	tuple.fFlag = SLIM_FLAG_NONE;
	tuple.fName = SLIM_STYLE_NAME_VISIBILITY;
	tuple.fEnum = SLIM_STYLE_ENUM_HIDDEN;
	if(!TPageEditor_ChangeStyleNoFlush(editor, in_editor_pix, &tuple))
		return slim_false;
	return slim_true;
}


slim_bool
TSMILPageMaker_IsAnchor(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix parent_pix;
	TSMILBox *parent;
	slim_bool result;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	if(parent_pix == slim_pix_nil)
		return slim_false;

	parent = TSMILPageMaker_LocateItem(self, parent_pix);
	result = (TSMILBox_IsSMILElem(parent) && TSMILBox_SMIL_TKID(parent) == SLIM_TKID_SMILEL_a);
	TSMILPageMaker_UnlocateItem(self, parent_pix);
	return result;
}

static slim_bool
TPageEditor_DeleteBoxFromSMILBox(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_bool res;
	TSMILPageMaker_NeedFormatAll(self);
	if(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_text || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_textstream){
		res = TPageEditor_DeleteBox(TSMILPageMaker_Editor(self), in_box->uTextElement.fBase.fEditorElement);
		in_box->uTextElement.fBase.fEditorElement = slim_pix_nil;
		return res;
	}

	if (TSMILBox_IsEmbed(in_box) && TSMILPageMaker_IsPluginInstanceCreated(self, in_box)) {
		res = slim_true;
	} else {
		res = TPageEditor_DeleteBox(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement);
	}

	in_box->uElement.fBase.fEditorElement = slim_pix_nil;

	return res;
}

static slim_bool
TSMILPageMaker_DeleteFromEditorCommon(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILBox *in_box)
{
	slim_pix a_pix;
	TSMILBox *a_box;
	slim_bool ok;

	ok = TPageEditor_DeleteBoxFromSMILBox(self, in_box);
	if (!ok) {
		SLIM_SMIL_TRACE();
		return slim_false;
	}

	if (TSMILPageMaker_IsAnchor(self, in_outline_pix)) {
		a_pix = TSMILPageMaker_ParentItem(self, in_outline_pix);
		a_box = TSMILPageMaker_LockItem(self, a_pix);
		SLIM_ASSERT(a_box->uElement.fBase.fEditorElement != slim_pix_nil);
		ok = TPageEditor_DeleteBoxFromSMILBox(self, a_box);
		TSMILPageMaker_UnlockItem(self, a_pix);
		if (!ok) {
			SLIM_SMIL_TRACE();
			return slim_false;
		}
	}

	return slim_true;
}


static slim_bool
deleteTextFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	if(in_box->uTextElement.fBase.fEditorElement)
		return TSMILPageMaker_DeleteFromEditorCommon(self, in_pix, in_box);

	return slim_true;
}


static slim_bool
TPageDepot_HasValidChild(TPageDepot *self, slim_pix in_incl_pix)
{
	slim_pix pix, image_box_pix;
	TPageImage *page_image;
	
	pix = TPageDepot_FirstChild(self, in_incl_pix);
	while(pix){
		if (pix == TPageDepot_PageEditor(self)->fPageLayout->fCanvasStyle.fBackgroundImage) {
			return slim_true;
		}
		page_image = TPageDepot_LocateItem(self, pix);
		/* similar to TPageDepot_IsPageImgOutOfRect */
		if(page_image->fPageImageType == SLIM_PAGEIMAGE_BACKGROUND){
			image_box_pix = TPageDepot_PageImageBoxPix(self, pix);
			if(image_box_pix){
				TRect r;
				TEditorItem *editor_box;
				editor_box = TPageEditor_LockItem(TPageDepot_PageEditor(self), image_box_pix);
				switch (editor_box->uObject.fType->fID){
				case SLIM_EDITOR_TYPEID_INLINE:
					TPageEditor_ElementRectForInval(TPageDepot_PageEditor(self), editor_box->uInline.fElement, &r);
					break;
				case SLIM_EDITOR_TYPEID_BLOCK:
					r = editor_box->uBlock.fRect;
					break;
				case SLIM_EDITOR_TYPEID_TABLE:
					r = editor_box->uTable.fRect;
					break;
				case SLIM_EDITOR_TYPEID_TCELL:
					r = editor_box->uTCell.fRect;
					break;
				case SLIM_EDITOR_TYPEID_TCAPTION:
					r = editor_box->uTCaption.fRect;
					break;
				default:
					SLIM_ASSERT(slim_false);
					TRect_SetXYWH(&r, 0, 0, -1, 0);
					break;
				}
				TPageEditor_UnlockItem(TPageDepot_PageEditor(self), image_box_pix);
				if(r.fWidth > 0){
					TPageDepot_UnlocateItem(self, pix);
					return slim_true;
				}
			}
		}
		if(page_image->fDocWidth > 0){
			TPageDepot_UnlocateItem(self, pix);
			return slim_true;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_false;
}

static void
TPageDepot_DeleteCorruptImageEntry(TPageDepot *self, slim_pix in_image_pix)
{
	slim_pix entry_pix, next_pix;
	TPageImageEntry *entry;
	slim_bool found;

	entry_pix = TPageDepot_FirstChild(self, self->fImageEntryList);
	found = slim_false;
	while (slim_pix_nil != entry_pix) {
		next_pix = TPageDepot_NextItem(self, entry_pix);
		entry = TPageDepot_LocateItem(self, entry_pix);
		if (SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY == entry->fCommon.fType) {
			if (entry->fPageImage == in_image_pix)
				found = slim_true;
		}
		TPageDepot_UnlocateItem(self, entry_pix);
		if (found) {
			if (self->fSelectedImageEntry == entry_pix) {
				self->fSelectedImageEntry = slim_pix_nil;
			}
			TPageDepot_RemoveItem(self, entry_pix);
			return;
		}
		entry_pix = next_pix;
	}
	SLIM_ASSERT(slim_false);
}

static void
TPageDepot_DeletePageImageWWWImage(TPageDepot *self, slim_pix in_pix)
{
	TPageImage *page_image;

	page_image = TPageDepot_LockItem(self, in_pix);
	if(page_image->fImage){
		TWWWImage_Delete(page_image->fImage);
		page_image->fImage = slim_nil;
	}
	page_image->fDocWidth = -1;
	page_image->fImageElement = slim_pix_nil;
	TPageDepot_UnlockItem(self, in_pix);
}

static void
TPageDepot_DeleteCorruptPageImage(TPageDepot *self, slim_pix in_pix)
{
	TPageImage *page_image;

	page_image = TPageDepot_LockItem(self, in_pix);
	if (page_image->fAltText) {
		TString_Delete(page_image->fAltText);
		page_image->fAltText = slim_nil;
	}
	TPageDepot_UnlockItem(self, in_pix);
	TPageDepot_DeletePageImageWWWImage(self, in_pix);
}

static slim_bool
TSMILPageMaker_ChainDeletedPageImagePix(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_int index;

	index = TSpecFastArray_Append(&self->fDeletedPageImageList, &in_pix);
	if (index < 0) {
		return slim_false;
	}
	return slim_true;
}


void
TSMILPageMaker_DeletePageImageImmediate(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix incl_pix;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	TPageInclusion_Image *incl_img;
	slim_bool has_image;

	incl_pix = TPageDepot_ParentItem(depot, in_pix);
	incl_img = TPageDepot_LocateItem(depot, incl_pix);

	has_image = incl_img->fImage ? slim_true : slim_false;
	if (incl_img->fFlag & (SLIM_IMAGEINC_NOTFOUND | SLIM_IMAGEINC_NOTIMAGE | SLIM_IMAGEINC_CORRUPT_IMAGE)) {
		TPageDepot_UnlocateItem(depot, incl_pix);
		return;
	}
	TPageDepot_UnlocateItem(depot, incl_pix);

	if (TSMILPageMaker_IsDeletedPageImage(self, in_pix)) {
		TSMILPageMaker_UnchainDeletedPageImagePix(self, in_pix);
	}
	TPageDepot_DeletePageImageWWWImage(depot, in_pix);
	if (!TPageDepot_HasValidChild(depot, incl_pix)) {
		if (has_image) {
			TPageDepot_ResetImageInclusion(depot, incl_pix);
		}
	}
}


void
TSMILPageMaker_DeletePageImage(TSMILPageMaker *self, slim_pix in_pix)
{
	TPageDepot_DeletePageImageWWWImage(TSMILPageMaker_PageDepot(self), in_pix);

	if (!TSMILPageMaker_ChainDeletedPageImagePix(self, in_pix)) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
	}
}

static void
TSMILPageMaker_DeleteFromActiveAnimations(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix *p;
	slim_pix pix;

	pix = TSMILPageMaker_FirstChild(self, self->fActiveAnimations);
	while (pix) {
		p = TSMILPageMaker_LocateItem(self, pix);
		if (*p == in_pix) {
			TSMILPageMaker_UnlocateItem(self, pix);
			TSMILPageMaker_RemoveItem(self, pix);
			break;
		}
		TSMILPageMaker_UnlocateItem(self, pix);
		pix = TSMILPageMaker_NextItem(self, pix);
	}

	if (!TSMILPageMaker_FirstChild(self, self->fActiveAnimations)) {
		TSMILPageMaker_RemoveItem(self, self->fActiveAnimations);
		self->fActiveAnimations = slim_pix_nil;
	}
}


static slim_bool
deleteIMGFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool res;

	SLIM_ASSERT(!TSMILBox_IsEmbedAnimation(in_box));

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation) {
		TSMILPageMaker_DeleteFromActiveAnimations(self, in_pix, in_box);
	}

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation) {
		TSMILPageMaker_DeletePageImageImmediate(self, in_box->uImageElement.fPageImage);
	} else {
		SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img);
		TSMILPageMaker_DeletePageImage(self, in_box->uImageElement.fPageImage);
	}

	res = TSMILPageMaker_DeleteFromEditorCommon(self, in_pix, in_box);
	{
		TPageImage *page_image;
		page_image = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(self), in_box->uImageElement.fPageImage);
		page_image->fDocWidth = -1;
		TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(self), in_box->uImageElement.fPageImage);
	}
	return res;
}


static slim_bool
deleteAnimationFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	slim_pix incl_pix;
	TPageInclusion_Image *incl_img;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	if (TSMILBox_IsEmbedAnimation(in_box)) {
		TSMILPageMaker_DeleteActivePluginFromList(self, in_pix);
		return deletePluginFromEditor(self, in_pix, in_box);
	} else {
		if (TSMILBox_Appearance(in_box) == SLIM_E_SMIL_APPEARANCE_FROZEN) {
			incl_pix = TPageDepot_ParentItem(depot, in_box->uImageElement.fPageImage);
			incl_img = TPageDepot_LocateItem(depot, incl_pix);
			incl_img->fNextFrameExpire = slimGetTickCount();
			TPageDepot_UnlocateItem(depot, incl_pix);
		}
		return deleteIMGFromEditor(self, in_pix, in_box);
	}
}


static slim_pix
embedElementToParagraphItemPix(TPageEditor *in_editor, slim_pix in_editor_element_pix)
{
	TEditorItem *element, *inline_box;/*, *item_box;*/
	slim_pix result_pix, box_pix;/*, paragraph_pix;*/
	TPageEditor *editor = in_editor;

	element = TPageEditor_LocateItem(editor, in_editor_element_pix);
	SLIM_ASSERT(element->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	box_pix = element->uElement.fBox;
	TPageEditor_UnlocateItem(editor, in_editor_element_pix);
	

	inline_box = TPageEditor_LocateItem(editor, box_pix);
	if(inline_box->uObject.fType->fID != SLIM_EDITOR_TYPEID_INLINE){
		TPageEditor_UnlocateItem(editor, box_pix);
		return slim_pix_nil;
	}
	result_pix = inline_box->uInline.fParagraphItem;
	TPageEditor_UnlocateItem(editor, box_pix);
	return result_pix;
}

static void
TPageDepot_DeleteStreamEntry(TPageDepot *self, slim_pix in_page_embed_pix)
{
	slim_pix entry_pix;
	slim_pix next_pix;
	TPageNPStreamEntry *entry;
	slim_bool found;

	entry_pix = TPageDepot_FirstChild(self, self->fImageEntryList);
	while (slim_pix_nil != entry_pix) {
		found = slim_false;
		next_pix = TPageDepot_NextItem(self, entry_pix);
		entry = TPageDepot_LocateItem(self, entry_pix);
		if (entry->fCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY) {
			if (entry->fPageEmbed == in_page_embed_pix)
				found = slim_true;
		}
		TPageDepot_UnlocateItem(self, entry_pix);
		if (found)
			TPageDepot_RemoveItem(self, entry_pix);
		entry_pix = next_pix;
	}
}

static void
TPageDepot_DeleteNPTempFile(TPageDepot *self, slim_pix in_incl_pix)
{
	TPageInclusion_NPStream *incl;
	incl = TPageDepot_LockItem(self, in_incl_pix);
	if (incl->fTmpFile) {
		TPageDepot_NPSDeleteTmpFile(self, incl);
	}
	TPageDepot_UnlockItem(self, in_incl_pix);
}

static void
tidyFromPluginPix(TPageEditor *in_editor, slim_pix in_plugin_pix, slim_pix in_incl_pix)
{
	slim_pix  plugin_class_pix;
	TPageDepot *depot = TPageEditor_PageDepot(in_editor);
	TNSPlugin *plugin = TPageEditor_NSPlugin(in_editor);

	if (in_incl_pix != slim_pix_nil) {
		if (!TPageEditor_Browser(in_editor)->fSMILPageMakerClass.fPluginNoIncl) {
			TPageDepot_StopNPStreamOne(depot, in_incl_pix);
		}
	}

	plugin_class_pix = TNSPlugin_ParentItem(plugin, in_plugin_pix);
	SLIM_ASSERT(plugin_class_pix);

	if (plugin_class_pix != TNSPlugin_UncertainClass(plugin)){
		TNSPlugin_DeleteInstance(plugin, in_plugin_pix);
	}else {
		TNSPlugin_DeleteInstanceX(plugin, in_plugin_pix);
	}

	if (in_incl_pix != slim_pix_nil) {
		if (!TPageEditor_Browser(in_editor)->fSMILPageMakerClass.fPluginNoIncl) {
			TPageDepot_DeleteNPTempFile(depot, in_incl_pix);
		}
	}
}


/* for deletePluginFromEditor */
SLIM_PRIVATE SLIM_ROM TEditorItemType cSlim_EditorType_Dummy = {
	SLIM_EDITOR_TYPEID_NONE, SLIM_FLAG_NONE,
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("dummy"),
#endif
};


static slim_bool
tidyEmbedParagraph(TPageEditor *in_editor, slim_pix in_paragraph_item_pix, TSMILBox *in_box)
{
	slim_pix plugin_pix;
	slim_pix page_embed_pix, incl_pix;
	TPageInclusion_NPStream *incl;
	TEditorItem *item_box;
	TPageEmbed *page_embed;
	TPageEditor *editor = in_editor;
	TPageDepot *depot;

	depot = TPageEditor_PageDepot(editor);

	if(slim_pix_nil == in_paragraph_item_pix){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	item_box = TPageEditor_LocateItem(editor, in_paragraph_item_pix);
	if(item_box->uObject.fType->fID != SLIM_EDITOR_TYPEID_EMBED){
		TPageEditor_UnlocateItem(editor, in_paragraph_item_pix);
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	page_embed_pix = item_box->uEmbed.fPageEmbed;
	item_box->uObject.fType = &cSlim_EditorType_Dummy; /*ugh! */
	TPageEditor_UnlocateItem(editor, in_paragraph_item_pix);
	
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	plugin_pix = page_embed->fPluginPix;
	incl_pix = page_embed->fNPStreamInclusionPix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);

	if (!plugin_pix) {
		/* plugin instance could not be created */
		return slim_true;
	}

	TPageDepot_DeleteStreamEntry(depot, page_embed_pix);
	tidyFromPluginPix(editor, plugin_pix, incl_pix);

	if (incl_pix != slim_pix_nil) {
		if (!TPageEditor_Browser(in_editor)->fSMILPageMakerClass.fPluginNoIncl) {
			TSMILBox_SetInclusionPix(in_box, slim_pix_nil);
			incl = TPageDepot_LocateItem(depot, incl_pix);
			incl->fNPInstancePix = slim_pix_nil;
			TPageDepot_UnlocateItem(depot, incl_pix);
			TPageDepot_TidyNPStreamOne(depot, incl_pix, SLIM_DEPOT_NORMAL);
			TPageDepot_RemoveItem(depot, incl_pix);
		}
	} else {
		SLIM_ASSERT(TSMILBox_InclusionPix(in_box) == slim_pix_nil);
	}

	item_box = TPageEditor_LocateItem(editor, in_paragraph_item_pix);
	item_box->uEmbed.fPageEmbed = slim_pix_nil;
	TPageEditor_UnlocateItem(editor, in_paragraph_item_pix);

	return slim_true;
}

static void
TSMILPageMaker_DeleteActivePluginFromList(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix *p;
	slim_pix pix;

	if (!self->fActivePluginRoot)
		return;

	pix = TSMILPageMaker_FirstChild(self, self->fActivePluginRoot);
	while (pix) {
		p = TSMILPageMaker_LocateItem(self, pix);
		if (*p == in_pix) {
			TSMILPageMaker_UnlocateItem(self, pix);
			TSMILPageMaker_RemoveItem(self, pix);
			break;
		}
		TSMILPageMaker_UnlocateItem(self, pix);
		pix = TSMILPageMaker_NextItem(self, pix);
	}

	if (!TSMILPageMaker_FirstChild(self, self->fActivePluginRoot)) {
		TSMILPageMaker_RemoveItem(self, self->fActivePluginRoot);
		self->fActivePluginRoot = slim_pix_nil;
		if (!TSMILPageMaker_RemovePluginPollingTimer(self)) {
			/* ignore */
		}
	}
}


struct QueryStartPluginMatchProcArg_ {
	slim_pix fInstancePix;
};
typedef struct QueryStartPluginMatchProcArg_ QueryStartPluginMatchProcArg;

static slim_bool
CmdQueryStartPluginMatchProc(TBrowserCommand *in_cmd, slim_opaque in_arg)
{
	TBrowserCommand_StartPlugin *cmd;
	QueryStartPluginMatchProcArg *arg;

	arg = (QueryStartPluginMatchProcArg *)in_arg;

	if (SLIM_BRCOMMAND_QUERY_START_PLUGIN == in_cmd->fCommandID) {
		cmd = &(in_cmd->u.StartPlugin);
		if (cmd->fInstancePix == arg->fInstancePix)
			return slim_true;
	}

	return slim_false;
}

static void
TSMILPageMaker_ZapQueryStartPluginCmd(TSMILPageMaker *self, slim_pix in_instance_pix)
{
	TBrowser *browser;
	TBRCmdMatchParam param;
	QueryStartPluginMatchProcArg arg;

	browser = self->fBase.fPane->fClass->fBrowser;
	arg.fInstancePix = in_instance_pix;

	param.fType = SLIM_BRCMD_MATCH_CALLBACK;
	param.u.Callback.fArg = (slim_opaque)&arg;
	param.u.Callback.fProc = CmdQueryStartPluginMatchProc;

	TBrowser_ZapCommandsByParam(browser, &param);
}

static slim_pix
TSMILPageMaker_PluginInstancePix(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TSMILBox *box;
	TPageDepot *depot;
	slim_pix instance_pix;
	slim_pix page_embed_pix;
	TPageEmbed *page_embed;

	instance_pix = slim_pix_nil;
	depot = TSMILPageMaker_PageDepot(self);
	box = TSMILPageMaker_LockItem(self, in_box_pix);
	SLIM_ASSERT(TSMILBox_IsEmbed(box));
	page_embed_pix = TSMILBox_PageEmbedPix(box);
	if (page_embed_pix) {
		page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
		instance_pix = page_embed->fPluginPix;
		TPageDepot_UnlocateItem(depot, page_embed_pix);
	}
	TSMILPageMaker_UnlockItem(self, in_box_pix);

	return instance_pix;
}

static slim_bool
deletePluginFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool ok;
	TPageEditor *editor;
	slim_pix paragraph_item_pix;
	slim_pix instance_pix;

	SLIM_ASSERT(TSMILBox_IsEmbed(in_box));
	SLIM_ASSERT(in_box->uMediaElement.fBase.fEditorElement);

	editor = TSMILPageMaker_Editor(self);

	if(!TSMILBox_IsPluginFound(in_box)){
		if(in_box->uMediaElement.fBase.fEditorElement)
			return TSMILPageMaker_DeleteFromEditorCommon(self, in_pix, in_box);
		return slim_true;
	}

	instance_pix = TSMILPageMaker_PluginInstancePix(self, in_pix);
	TSMILPageMaker_ZapQueryStartPluginCmd(self, instance_pix);

	paragraph_item_pix =  embedElementToParagraphItemPix(editor, in_box->uMediaElement.fBase.fEditorElement);

	TSMILPageMaker_LoseFocus(self, in_pix, in_box);

	if (TSMILBox_IsEmbed(in_box) && TSMILPageMaker_IsPluginInstanceCreated(self, in_box)) {
		ok = tidyEmbedParagraph(editor, paragraph_item_pix, in_box);
		if (!ok) {
			SLIM_SMIL_TRACE();
			return slim_false;
		}
	}

	TPageEditor_ElementInvalidateEventTarget(editor, in_box->uMediaElement.fBase.fEditorElement);
	TPageEditor_ElementDeleteEventTarget(editor, in_box->uMediaElement.fBase.fEditorElement);
	TPageEditor_NotifyUnchainNode(editor, in_box->uMediaElement.fBase.fEditorElement);
	TPageEditor_UnchainItem(editor, in_box->uMediaElement.fBase.fEditorElement);

	if (TSMILPageMaker_IsAnchor(self, in_pix)) {
		slim_pix a_pix;
		slim_int err;

		a_pix = TSMILPageMaker_ParentItem(self, in_pix);
		err = TSMILPageMaker_RemoveAElement(self, a_pix);
		if (SLIM_E_OK != err) {
			SLIM_SMIL_TRACE();
			return slim_false;
		}
	}

	return slim_true;
}


static slim_bool
deleteRefFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	/* do nothing */
	return slim_true;
}


static slim_bool
deleteCorruptImageFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_ASSERT(in_box->uTextElement.fBase.fEditorElement);
	SLIM_ASSERT(in_box->uMediaElement.fCorruptImagePix);

	if (!TSMILPageMaker_DeleteFromEditorCommon(self, in_pix, in_box))
		return slim_false;
	TPageDepot_DeleteCorruptImageEntry(TSMILPageMaker_PageDepot(self), in_box->uMediaElement.fCorruptImagePix);
	TPageDepot_DeleteCorruptPageImage(TSMILPageMaker_PageDepot(self), in_box->uMediaElement.fCorruptImagePix);
	TPageDepot_RemoveItem(TSMILPageMaker_PageDepot(self), in_box->uMediaElement.fCorruptImagePix);
	in_box->uMediaElement.fCorruptImagePix = slim_pix_nil;
	return slim_true;
}


static slim_bool
deleteBoxFromEditor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (in_box->uMediaElement.fCorruptImagePix) {
		return deleteCorruptImageFromEditor(self, in_pix, in_box);
	}

	switch ( TSMILBox_SMIL_TKID(in_box) ){
	case SLIM_TKID_SMILEL_video:
		TSMILPageMaker_DeleteActivePluginFromList(self, in_pix);
		return deletePluginFromEditor(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_ref:
		return deleteRefFromEditor(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_img:
		return deleteIMGFromEditor(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_animation:
		return deleteAnimationFromEditor(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		return deleteTextFromEditor(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_audio:
		TSMILPageMaker_DeleteActivePluginFromList(self, in_pix);
		return deletePluginFromEditor(self, in_pix, in_box);
		break;
	default:
		SLIM_DP(("id=%d", TSMILBox_SMIL_TKID(in_box)));
		SLIM_ASSERT_MSG(slim_false, "delete unknown box");
		break;
	}
	return slim_false;
}


static slim_bool
TSMILPageMaker_RescheduleShortestTimer(TSMILPageMaker *self)
{
	TPageDepot *depot;

	depot = TSMILPageMaker_PageDepot(self);
	if (self->fDepotTimerPix) {
		TPageDepot_UnscheduleTimer(depot, self->fDepotTimerPix);
	}
	return TSMILPageMaker_ScheduleShortestTimer(self);
}


static void
TSMILPageMaker_UnscheduleTimerOne(TSMILPageMaker *self, slim_pix in_timer_pix)
{
	SLIM_ASSERT(self->fTimerRoot);
	TSMILPageMaker_UnchainItem(self, in_timer_pix);
}



/* almost same as TSMILPageMaker_UnscheduleTimers except for skipping begin timer */
static slim_bool
TSMILPageMaker_UnscheduleTimersExceptBegin(TSMILPageMaker *self, slim_pix in_target_box_pix)
{
	slim_pix timer_pix;
	slim_pix next_timer_pix = slim_pix_nil;
	TSMILTimer *timer;
	TSMILBox *box;

	if (!self->fTimerRoot) {
		SLIM_ASSERT(slim_false);
		return slim_true;
	}

	timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	if (!timer_pix) {
		return slim_true;
	}

	while (timer_pix) {
		next_timer_pix = TSMILPageMaker_NextItem(self, timer_pix);
		timer = TSMILPageMaker_LocateItem(self, timer_pix);

		if (timer->fType == SLIM_SMILTIMER_TRANSITION ||
			timer->fType == SLIM_SMILTIMER_ANIMATING ||
			timer->fType == SLIM_SMILTIMER_BEGIN_STATIC ||
			timer->fType == SLIM_SMILTIMER_BEGIN_EVENT_OFFSET) {
			TSMILPageMaker_UnlocateItem(self, timer_pix);
			timer_pix = next_timer_pix;
			continue;
		}

		if (timer->fTarget == in_target_box_pix) {
			box = TSMILPageMaker_LocateItem(self, in_target_box_pix);
			if (timer->fType == SLIM_SMILTIMER_MIN) {
				SLIM_ASSERT(TSMILBox_MinTimerPix(box));
				TSMILBox_SetMinTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_MAX) {
				SLIM_ASSERT(TSMILBox_MaxTimerPix(box));
				TSMILBox_SetMaxTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_DUR) {
				SLIM_ASSERT(TSMILBox_DurTimerPix(box));
				TSMILBox_SetDurTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_REPEATDUR) {
				SLIM_ASSERT(TSMILBox_RepeatDurTimerPix(box));
				TSMILBox_SetRepeatDurTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_TRANSOUT_START) {
				SLIM_ASSERT(TSMILBox_IsMedia(box));
				SLIM_ASSERT(TSMILBox_TransOutStartTimerPix(box));
				TSMILBox_SetTransOutStartTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_BEGIN_EVENT_OFFSET) {
				/* do nothing, just removed */
			}
			TSMILPageMaker_UnlocateItem(self, in_target_box_pix);
			TSMILPageMaker_UnlocateItem(self, timer_pix);
			TSMILPageMaker_UnscheduleTimerOne(self, timer_pix);
			TSMILPageMaker_RemoveItem(self, timer_pix);
		} else {
			TSMILPageMaker_UnlocateItem(self, timer_pix);
		}
		timer_pix = next_timer_pix;
	}

	return TSMILPageMaker_RescheduleShortestTimer(self);
}


/*
  according to 
  http://www.w3.org/TR/smil20/smil-timing.html#Timing-ClarificationsSurprisingResults
  When an element begins, any event-based begin times are cleared.
 */
static slim_bool
TSMILPageMaker_UnscheduleTimersEventOffsetBegin(TSMILPageMaker *self, slim_pix in_target_box_pix)
{
	slim_pix timer_pix;
	slim_pix next_timer_pix = slim_pix_nil;
	TSMILTimer *timer;

	if (!self->fTimerRoot) {
		SLIM_ASSERT(slim_false);
		return slim_true;
	}

	timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	if (!timer_pix) {
		return slim_true;
	}

	while (timer_pix) {
		next_timer_pix = TSMILPageMaker_NextItem(self, timer_pix);
		timer = TSMILPageMaker_LocateItem(self, timer_pix);
		if (timer->fTarget == in_target_box_pix && timer->fType == SLIM_SMILTIMER_BEGIN_EVENT_OFFSET) {
			TSMILPageMaker_UnlocateItem(self, timer_pix);
			TSMILPageMaker_UnscheduleTimerOne(self, timer_pix);
			TSMILPageMaker_RemoveItem(self, timer_pix);
		} else {
			/* keep other timers */
			TSMILPageMaker_UnlocateItem(self, timer_pix);
		}
		timer_pix = next_timer_pix;
	}

	return TSMILPageMaker_RescheduleShortestTimer(self);
}


static slim_bool
TSMILPageMaker_UnscheduleTimers(TSMILPageMaker *self, slim_pix in_target_box_pix)
{
	slim_pix timer_pix;
	slim_pix next_timer_pix = slim_pix_nil;
	TSMILTimer *timer;
	TSMILBox *box;

	if (!self->fTimerRoot) {
		return slim_true;
	}

	timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	if (!timer_pix) {
		return slim_true;
	}

	while (timer_pix) {
		next_timer_pix = TSMILPageMaker_NextItem(self, timer_pix);
		timer = TSMILPageMaker_LocateItem(self, timer_pix);

		if (timer->fType == SLIM_SMILTIMER_TRANSITION ||
			timer->fType == SLIM_SMILTIMER_ANIMATING) {
			TSMILPageMaker_UnlocateItem(self, timer_pix);
			timer_pix = next_timer_pix;
			continue;
		}

		if (timer->fTarget == in_target_box_pix) {
			box = TSMILPageMaker_LocateItem(self, in_target_box_pix);
			if (timer->fType == SLIM_SMILTIMER_MIN) {
				SLIM_ASSERT(TSMILBox_MinTimerPix(box));
				TSMILBox_SetMinTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_MAX) {
				SLIM_ASSERT(TSMILBox_MaxTimerPix(box));
				TSMILBox_SetMaxTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_DUR) {
				SLIM_ASSERT(TSMILBox_DurTimerPix(box));
				TSMILBox_SetDurTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_REPEATDUR) {
				SLIM_ASSERT(TSMILBox_RepeatDurTimerPix(box));
				TSMILBox_SetRepeatDurTimerPix(box, slim_pix_nil);
			} else if (timer->fType == SLIM_SMILTIMER_TRANSOUT_START) {
				SLIM_ASSERT(TSMILBox_IsMedia(box));
				SLIM_ASSERT(TSMILBox_TransOutStartTimerPix(box));
				TSMILBox_SetTransOutStartTimerPix(box, slim_pix_nil);
			}
			TSMILPageMaker_UnlocateItem(self, in_target_box_pix);
			TSMILPageMaker_UnlocateItem(self, timer_pix);
			TSMILPageMaker_UnscheduleTimerOne(self, timer_pix);
			TSMILPageMaker_RemoveItem(self, timer_pix);
		} else {
			TSMILPageMaker_UnlocateItem(self, timer_pix);
		}
		timer_pix = next_timer_pix;
	}

	return TSMILPageMaker_RescheduleShortestTimer(self);
}


static slim_bool
TSMILPageMaker_UnscheduleDurTimer(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix timer_pix;

	timer_pix = TSMILBox_DurTimerPix(in_box);
	if (timer_pix == slim_pix_nil) {
		return slim_true;
	}

	SLIM_ASSERT(self->fTimerRoot);
	if (!TSMILPageMaker_RemoveTimer(self, timer_pix)) {
		return slim_false;
	}
	TSMILBox_SetDurTimerPix(in_box, slim_pix_nil);

	return slim_true;
}


static slim_bool
TSMILPageMaker_RemoveCtx(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_pix timer_pix;
	slim_pix next_timer_pix = slim_pix_nil;
	TSMILTimer *timer;
	slim_pix target_pix;
	slim_int type;

	if (!self->fTimerRoot) {
		SLIM_ASSERT(slim_false);
		return slim_true;
	}

	timer_pix = TSMILPageMaker_FirstChild(self, self->fTimerRoot);
	if (!timer_pix) {
		return slim_true;
	}

	while (timer_pix) {
		next_timer_pix = TSMILPageMaker_NextItem(self, timer_pix);
		timer = TSMILPageMaker_LocateItem(self, timer_pix);
		type = timer->fType;
		target_pix = timer->fTarget;
		TSMILPageMaker_UnlocateItem(self, timer_pix);
		switch (type) {
		case SLIM_SMILTIMER_TRANSITION:
			TSMILPageMaker_TransitionRemoveCtx(self, in_box_pix, target_pix, timer_pix);
			break;
		case SLIM_SMILTIMER_ANIMATING:
			TSMILPageMaker_AnimateRemoveCtx(self, in_box_pix, target_pix, timer_pix);
			break;
		}
		timer_pix = next_timer_pix;
	}

	return TSMILPageMaker_RescheduleShortestTimer(self);
}


slim_bool
TSMILPageMaker_IsMinTimerRegistered(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;

	box = TSMILPageMaker_LocateItem(self, in_pix);
	if (TSMILBox_MinTimerPix(box)) {
		TSMILPageMaker_UnlocateItem(self, in_pix);
		return slim_true;
	}
	TSMILPageMaker_UnlocateItem(self, in_pix);
	return slim_false;
}


static void
TSMILPageMaker_DeactivatePlugins(TSMILPageMaker *self)
{
	slim_pix pix;
	slim_pix next_pix;
	slim_pix *plugin_pix;
	TSMILBox *box;

	if (!self->fActivePluginRoot)
		return;

	pix = TSMILPageMaker_FirstChild(self, self->fActivePluginRoot);
	while (pix) {
		next_pix = TSMILPageMaker_NextItem(self, pix);
		plugin_pix = TSMILPageMaker_LockItem(self, pix);
		box = TSMILPageMaker_LockItem(self, *plugin_pix);
		SLIM_ASSERT(TSMILBox_IsEmbed(box));
		if (box->uElement.fBase.fEditorElement) {
			TSMILPageMaker_RemoveChildAnimates(self, *plugin_pix, box);
			if (!deletePluginFromEditor(self, *plugin_pix, box)) {
				/* ignore */
			}
		}
		TSMILPageMaker_UnlockItem(self, *plugin_pix);
		TSMILPageMaker_UnlockItem(self, pix);
		pix = next_pix;
	}

	TSMILPageMaker_RemoveItem(self, self->fActivePluginRoot);
	self->fActivePluginRoot = slim_pix_nil;
	if (!TSMILPageMaker_RemovePluginPollingTimer(self)) {
		/* ignore */
	}
	SLIM_ASSERT(!self->fPluginPollingTimerPix);
	SLIM_ASSERT(!self->fActivePluginRoot);
}


static void
TSMILPageMaker_DeleteAllCorruptImages(TSMILPageMaker *self)
{
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	slim_pix incl_pix;
	slim_pix next_incl_pix;
	slim_pix page_image_pix;
	slim_pix next_page_image_pix;
	TPageInclusion_Image *incl;

	slim_pix entry_pix, next_pix;
	TPageImageEntry *entry;

	if (!depot->fPageInclusionList)
		return;

	entry_pix = TPageDepot_FirstChild(depot, depot->fImageEntryList);
	while (slim_pix_nil != entry_pix) {
		slim_int type;
		slim_pix image_pix;
		next_pix = TPageDepot_NextItem(depot, entry_pix);
		entry = TPageDepot_LocateItem(depot, entry_pix);
		type = entry->fCommon.fType;
		image_pix = entry->fPageImage;
		TPageDepot_UnlocateItem(depot, entry_pix);
		if (SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY == type) {
			if (depot->fCorruptImageIncl == TPageDepot_ParentItem(depot, image_pix)) {
				if (depot->fSelectedImageEntry == entry_pix) {
					depot->fSelectedImageEntry = slim_pix_nil;
				}
				TPageDepot_RemoveItem(depot, entry_pix);
			}
		}
		entry_pix = next_pix;
	}

	incl_pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
	while (incl_pix) {
		next_incl_pix = TPageDepot_NextItem(depot, incl_pix);
		incl = TPageDepot_LockItem(depot, incl_pix);
		if (incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			page_image_pix = TPageDepot_FirstChild(depot, incl_pix);
			while (page_image_pix) {
				next_page_image_pix = TPageDepot_NextItem(depot, page_image_pix);
				TSMILPageMaker_DeletePageImageImmediate(self, page_image_pix);
				page_image_pix = next_page_image_pix;
			}
		}
		TPageDepot_UnlockItem(depot, incl_pix);
		incl_pix = next_incl_pix;
	}

	incl_pix = depot->fCorruptImageIncl;
	page_image_pix = TPageDepot_FirstChild(depot, incl_pix);
	while (page_image_pix) {
		next_page_image_pix = TPageDepot_NextItem(depot, page_image_pix);
		TPageDepot_DeleteCorruptPageImage(depot, page_image_pix);
		page_image_pix = next_page_image_pix;
	}
}


slim_bool
TSMILPageMaker_RemoveElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILMediaInfo *info;

	if (TSMILBox_IsTimeContainer(in_box) || TSMILBox_IsA(in_box)) {
		return TSMILPageMaker_RemoveAllChildren(self, in_pix);
	}

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor) {
		return TSMILPageMaker_RemoveAnimate(self, in_pix, in_box);
	}

	if (SLIM_TKID_SMILEL_area == TSMILBox_SMIL_TKID(in_box)) {
		slim_int err;
		err = TSMILPageMaker_PostRemoveAreaElement(self, in_pix);
		if (SLIM_E_OK != err) {
			SLIM_SMIL_TRACE();
			return slim_false;
		}
		return slim_true;
	}

	if (SLIM_TKID_SMILEL_switch == TSMILBox_SMIL_TKID(in_box))
		return slim_true;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (in_box->uMediaElement.fMediaInfoPix) {
		info = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fMediaInfoPix);
		info->fState = SLIM_SMIL_MEDIA_STATE_REMOVED;
		TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fMediaInfoPix);
	}

	if (!TSMILPageMaker_RemoveAllChildren(self, in_pix)) {
		return slim_false;
	}
	if (!TSMILPageMaker_RemoveCtx(self, in_pix)) {
		return slim_false;
	}
	if(in_box->uElement.fBase.fEditorElement){
		TSMILPageMaker_StopTransOut(self, in_pix, in_box);
		TSMILPageMaker_TransStopAndFinalize(self, in_box);
		TSMILPageMaker_RemoveChildAnimates(self, in_pix, in_box);
		if(in_box->uElement.fBase.fEditorElement){
			if(!deleteBoxFromEditor(self, in_pix, in_box)){
				TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
				return slim_false;
			}
		}
		TSMILBox_Appearance(in_box) = SLIM_E_SMIL_APPEARANCE_NONE;
		in_box->uElement.fBase.fEditorElement = slim_pix_nil;
		return slim_true;
	}
	return slim_true;
}


slim_pix
TSMILPageMaker_GetSmilElemPix(TSMILPageMaker *self)
{
	slim_pix pix;
	pix = TSMILPageMaker_Root(self);
	if(pix == slim_pix_nil){
		return slim_pix_nil;
	}
	return TSMILPageMaker_FirstChild(self, pix);

}


static void
TSMILPageMaker_HandleContentDone(TSMILPageMaker *self) 
{
	SLIM_DP(("HandleContentDone"));
	
	if (TSMILPageMaker_Class(self)->fHandleContentDoneProc) {
		if (!TSMILPageMaker_Class(self)->fHandleContentDoneProc(self)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		}
	}
}


static void
TSMILPageMaker_ProceedNextSibling(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix next_pix;

	next_pix = TSMILPageMaker_NextItem(self, in_pix);
	if (!next_pix) {
		return;
	}
	if (!TSMILPageMaker_NotifyBaseTime(self, next_pix, TSMILPageMaker_GetDocTickCount(self))) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
	}
}


static slim_bool
TSMILBox_HasSelfEndTime(TSMILBox *self)
{
	SLIM_ASSERT(TSMILBox_IsTimeContainer(self));

	if (TSMILBox_IsEndResolved(self) || TSMILBox_IsEndDefinite(self) || TSMILBox_IsEndIndefinite(self)) {
		return slim_true;
	}

	if (TSMILBox_DurTimerPix(self) || !TSMILBox_IsDurImplicit(self)) {
		return slim_true;
	}

	return slim_false;
}


static slim_bool
TSMILPageMaker_HasActiveChild(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILBox *box;
	slim_bool result;
	TPageOutlineVisit visit;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_par);
	
	result = slim_false;
	if (TSMILPageMaker_BeginVisit(self, in_pix, &visit)) {
		for (box = TSMILPageMaker_VisitFirstChild(self, &visit); box; box = TSMILPageMaker_VisitNext(self, &visit)) {
			if (TSMILBox_IsBeginResolved(box) && TSMILBox_StateReady(box)) {
				result = slim_false;
			} else {
				result = slim_true;
				break;
			}
		}
	}
	TSMILPageMaker_EndVisit(self, &visit);
	return result;
}


static slim_bool
TSMILPageMaker_HasNextBrother(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix next_pix;

	next_pix = TSMILPageMaker_NextItem(self, in_pix);
	if (slim_pix_nil != next_pix) {
		return slim_true;
	}
	return slim_false;
}


static void
TSMILPageMaker_HandleNotifyEndToPar(TSMILPageMaker *self, slim_pix in_pix)
{
	TSMILBox *box;
	slim_pix max_timer_pix;

	box = TSMILPageMaker_LockItem(self, in_pix);
	SLIM_ASSERT(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_par);
	SLIM_ASSERT(TSMILBox_StateActive(box));
	SLIM_ASSERT(!TSMILBox_HasSelfEndTime(box));

	if (TSMILBox_NeedRepeat(box)) {
		if (!TSMILPageMaker_DoRepeat(self, in_pix, box)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		}
		TSMILPageMaker_UnlockItem(self, in_pix);
		return;
	}
	if (TSMILBox_Fill(box) == SLIM_E_SMIL_FILL_REMOVE) {
		if (!TSMILPageMaker_RemoveAllChildren(self, in_pix)) {
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		}
		TSMILBox_Appearance(box) = SLIM_E_SMIL_APPEARANCE_NONE;
	} else {
		SLIM_ASSERT(TSMILBox_Fill(box) == SLIM_E_SMIL_FILL_FREEZE);
		TSMILBox_Appearance(box) = SLIM_E_SMIL_APPEARANCE_FROZEN;
	}

	if (TSMILBox_MinTimerPix(box)) {
		TSMILBox_SetPADExpired(box);
		TSMILPageMaker_UnlockItem(self, in_pix);
		return;
	}

	max_timer_pix = TSMILBox_MaxTimerPix(box);
	if (max_timer_pix) {
		TSMILPageMaker_UnscheduleTimer(self, max_timer_pix);
		TSMILBox_SetMaxTimerPix(box, slim_pix_nil);
	}

	TSMILBox_SetReady(box);
	TSMILPageMaker_FireEndEvent(self, in_pix, box);
	TSMILPageMaker_UnlockItem(self, in_pix);
	TSMILPageMaker_NotifyEndToParent(self, in_pix);
}


void
TSMILPageMaker_NotifyEndToParent(TSMILPageMaker *self, slim_pix in_current_pix)
{
	slim_pix current_pix;
	TSMILBox *current_box;
	slim_pix parent_pix;
	TSMILBox *parent_box;
	slim_bool is_body;
	slim_pix max_timer_pix;

	current_pix = in_current_pix;
	current_box = TSMILPageMaker_LocateItem(self, current_pix);
	SLIM_ASSERT(TSMILBox_StateReady(current_box));

	if (TSMILBox_IsAnimate(current_box)) {
		/* animate will be removed from parent media element */
		TSMILBox_ClearStaticEndExpired(current_box);
		TSMILPageMaker_UnlocateItem(self, current_pix);
		return;
	}
	if (TSMILBox_IsMedia(current_box)) {
		SLIM_ASSERT(TSMILBox_Appearance(current_box) == SLIM_E_SMIL_APPEARANCE_NONE || TSMILBox_Appearance(current_box) == SLIM_E_SMIL_APPEARANCE_FROZEN);
	}
	TSMILPageMaker_UnlocateItem(self, current_pix);

 restart:
	parent_pix = TSMILPageMaker_ParentItem(self, current_pix);
	SLIM_ASSERT(parent_pix);
	parent_box = TSMILPageMaker_LockItem(self, parent_pix);
	SLIM_ASSERT(TSMILBox_StateActive(parent_box));
	SLIM_ASSERT(TSMILBox_Appearance(parent_box) == SLIM_E_SMIL_APPEARANCE_ACTING);

	if (TSMILBox_IsA(parent_box)) {
		SLIM_ASSERT(TSMILBox_StateActive(parent_box));
		TSMILBox_SetReady(parent_box);
		current_box = TSMILPageMaker_LocateItem(self, current_pix);
		TSMILBox_Appearance(parent_box) = TSMILBox_Appearance(current_box);
		TSMILPageMaker_UnlocateItem(self, current_pix);
		TSMILPageMaker_UnlockItem(self, parent_pix);
		current_pix = parent_pix;
		goto restart;
	}

	if (TSMILBox_SMIL_TKID(parent_box) == SLIM_TKID_SMILEL_smil) {
		current_box = TSMILPageMaker_LocateItem(self, current_pix);
		SLIM_ASSERT(TSMILBox_SMIL_TKID(current_box) == SLIM_TKID_SMILEL_body);
		SLIM_ASSERT(TSMILBox_StateActive(current_box));
		TSMILPageMaker_UnlocateItem(self, current_pix);
		TSMILPageMaker_UnlockItem(self, parent_pix);
		TSMILPageMaker_HandleContentDone(self);
		return;
	}

	if (TSMILBox_SMIL_TKID(parent_box) ==  SLIM_TKID_SMILEL_par) {
		if (TSMILBox_HasSelfEndTime(parent_box)) {
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return;
		}

		if (SLIM_E_SMIL_ENDSYNC_LAST == TSMILBox_EndSync(parent_box)) {
			if (TSMILPageMaker_HasActiveChild(self, parent_pix, parent_box)) {
				TSMILPageMaker_UnlockItem(self, parent_pix);
				return;
			}
		}

		TSMILPageMaker_UnlockItem(self, parent_pix);
		/* par will be checked at CheckRemovingParList in the next progress */
		if (!TSMILPageMaker_ChainRemovingParPix(self, parent_pix)) {
			TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		}
		self->fContinueOne = slim_true;
		self->fFlag &= ~SLIM_POLL_DONEBIT;
		return;
	}


	is_body = slim_false;
	if ((TSMILBox_SMIL_TKID(parent_box) == SLIM_TKID_SMILEL_body) || (TSMILBox_SMIL_TKID(parent_box)== SLIM_TKID_SMILEL_seq)) {
		if (TSMILBox_SMIL_TKID(parent_box) == SLIM_TKID_SMILEL_body) {
			is_body = slim_true;
		}
		TSMILPageMaker_UnlockItem(self, parent_pix);

		if (TSMILPageMaker_HasNextBrother(self, current_pix)) {
			TSMILPageMaker_ProceedNextSibling(self, current_pix);
			return;
		} else {
			parent_box = TSMILPageMaker_LockItem(self, parent_pix);
			SLIM_ASSERT(TSMILBox_StateActive(parent_box));

			if (TSMILBox_HasSelfEndTime(parent_box)) {
				TSMILPageMaker_UnlockItem(self, parent_pix);
				return;
			}
			if (TSMILBox_NeedRepeat(parent_box)) {
				if (!TSMILPageMaker_DoRepeat(self, parent_pix, parent_box)) {
					TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
				}
				TSMILPageMaker_UnlockItem(self, parent_pix);
				return;
			}
			if (TSMILBox_Fill(parent_box) == SLIM_E_SMIL_FILL_REMOVE) {
				if (!TSMILPageMaker_RemoveAllChildren(self, parent_pix)) {
					TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
				}
				TSMILBox_Appearance(parent_box) = SLIM_E_SMIL_APPEARANCE_NONE;
			} else {
				SLIM_ASSERT(TSMILBox_Fill(parent_box) == SLIM_E_SMIL_FILL_FREEZE);
				TSMILBox_Appearance(parent_box) = SLIM_E_SMIL_APPEARANCE_FROZEN;
			}
			if (TSMILBox_MinTimerPix(parent_box)) {
				TSMILBox_SetPADExpired(parent_box);
				TSMILPageMaker_UnlockItem(self, parent_pix);
				return;
			}
			max_timer_pix = TSMILBox_MaxTimerPix(parent_box);
			if (max_timer_pix) {
				TSMILPageMaker_UnscheduleTimer(self, max_timer_pix);
				TSMILBox_SetMaxTimerPix(parent_box, slim_pix_nil);
			}
			TSMILBox_SetReady(parent_box);
			if (is_body) {
				TSMILPageMaker_UnlockItem(self, parent_pix);
				TSMILPageMaker_HandleContentDone(self);
				return;
			} else {
				TSMILPageMaker_FireEndEvent(self, parent_pix, parent_box);
				TSMILPageMaker_UnlockItem(self, parent_pix);
				current_pix = parent_pix;
				goto restart; /* tail recursion */
			}
		}
		return;
	}

	if (SLIM_TKID_SMILEL_switch == TSMILBox_SMIL_TKID(parent_box)) {
		self->fContinueOne = slim_true;
		self->fFlag &= ~SLIM_POLL_DONEBIT;
		return;
	}

	TSMILPageMaker_UnlockItem(self, parent_pix);
}

static slim_int TSMILPageMaker_GetIndexFromTopLevelPix(TSMILPageMaker *self, slim_pix in_pix);
static void 
TSMILPageMaker_NotifyBeginToParent(TSMILPageMaker *self, slim_pix in_current_pix)
{
	slim_pix current_pix;
	TSMILBox *current_box;
	slim_pix parent_pix;
	TSMILBox *parent_box;
	slim_pix prev_sibling_pix;
	TSMILBox *prev_sibling_box;

	SLIM_DP(("NotifyBeginToParent"));

	current_pix = in_current_pix;
	current_box = TSMILPageMaker_LocateItem(self, current_pix);
	if (TSMILBox_SMIL_TKID(current_box) == SLIM_TKID_SMILEL_body) {
		TSMILPageMaker_UnlocateItem(self, current_pix);
		return;
	}
	TSMILPageMaker_UnlocateItem(self, current_pix);

	parent_pix = TSMILPageMaker_ParentItem(self, current_pix);
	parent_box = TSMILPageMaker_LockItem(self, parent_pix);
	if (TSMILBox_IsA(parent_box)) {
		if (SLIM_SMIL_ACTUATE_TYPE_ONLOAD == TSMILPageMaker_GetActuateType(self, parent_pix)) {
			if (!TSMILPageMaker_DoActiveA(self, parent_box)) {
				TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			}
			TSMILPageMaker_UnlockItem(self, parent_pix);
			return;
		}
		TSMILPageMaker_UnlockItem(self, parent_pix);
		current_pix = parent_pix;
		parent_pix = TSMILPageMaker_ParentItem(self, parent_pix);
		parent_box = TSMILPageMaker_LockItem(self, parent_pix);
	}

	SLIM_ASSERT(!TSMILBox_IsA(parent_box));
	if (!TSMILBox_IsSeqOrBody(parent_box)) {
		TSMILPageMaker_UnlockItem(self, parent_pix);
		return;
	}

	prev_sibling_pix = TSMILPageMaker_PrevItem(self, current_pix);
	if (prev_sibling_pix) {
		prev_sibling_box = TSMILPageMaker_LockItem(self, prev_sibling_pix);
		SLIM_ASSERT(TSMILBox_Appearance(prev_sibling_box) != SLIM_E_SMIL_APPEARANCE_ACTING);
		if (TSMILBox_Appearance(prev_sibling_box) == SLIM_E_SMIL_APPEARANCE_FROZEN) {
			if (!TSMILPageMaker_RemoveElement(self, prev_sibling_pix, prev_sibling_box)) {
				TSMILPageMaker_UnlockItem(self, prev_sibling_pix);
				TSMILPageMaker_UnlockItem(self, parent_pix);
				TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
				return;
			}
		}
		TSMILPageMaker_UnlockItem(self, prev_sibling_pix);
	}

	if (SLIM_TKID_SMILEL_body == TSMILBox_SMIL_TKID(parent_box)) {
		TBrowserPane *pane;
		slim_int index;

		pane = TSMILPageMaker_Pane(self);
		index = TSMILPageMaker_GetIndexFromTopLevelPix(self, current_pix);
		if (TSMILPageMaker_Class(self)->fNotifyBeginTopLevelElemProc)
			TSMILPageMaker_Class(self)->fNotifyBeginTopLevelElemProc(pane, index);
	}

	TSMILPageMaker_UnlockItem(self, parent_pix);
}



/* API related */

static slim_pix
TSMILPageMaker_SearchBrother(TSMILPageMaker *self, slim_pix in_pix, slim_int in_id)
{
	slim_bool ok;
	TSMILBox *box;
	slim_pix pix;
	pix = in_pix;

	while (pix) {
		box = TSMILPageMaker_LocateItem(self, pix);
		if (TSMILBox_SMIL_TKID(box) == in_id) {
			ok = TSMILPageMaker_TestSystemTestAttributes(self, pix);
			if (ok) {
				TSMILPageMaker_UnlocateItem(self, pix);
				return pix;
			}
		}
		TSMILPageMaker_UnlocateItem(self, pix);
		pix = TSMILPageMaker_NextItem(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
TSMILPageMaker_SearchHeadPix(TSMILPageMaker *self)
{
	slim_pix root_pix;
	slim_pix smil_pix;
	slim_pix smil_child_pix;
	slim_pix head_pix;

	root_pix = TSMILPageMaker_Root(self);
	if (root_pix == slim_pix_nil)
		return slim_pix_nil;

	/* smil element */
	smil_pix = TSMILPageMaker_FirstChild(self, root_pix);
	if (smil_pix == slim_pix_nil)
		return slim_pix_nil;

	smil_child_pix = TSMILPageMaker_FirstChild(self, smil_pix);
	if (slim_pix_nil == smil_child_pix)
		return slim_false;

	/* head element */
	head_pix = TSMILPageMaker_SearchBrother(self, smil_child_pix, SLIM_TKID_SMILEL_head);
	return head_pix;
}

static slim_pix
TSMILPageMaker_GetBodyPix(TSMILPageMaker *self)
{
	slim_pix pix;

	pix = TSMILPageMaker_SearchHeadPix(self);
	pix = TSMILPageMaker_SearchBrother(self, pix, SLIM_TKID_SMILEL_body);
	return pix;
}


static slim_pix
TSMILPageMaker_GetTopLevelFirstPix(TSMILPageMaker *self)
{
	slim_pix pix;
	pix = TSMILPageMaker_GetBodyPix(self);
	if(pix){
		return TSMILPageMaker_FirstChild(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
TSMILPageMaker_GetTopLevelLastPix(TSMILPageMaker *self)
{
	slim_pix pix;
	pix = TSMILPageMaker_GetBodyPix(self);
	if(pix){
		return TSMILPageMaker_LastChild(self, pix);
	}
	return slim_pix_nil;
}


static slim_pix
TSMILPageMaker_GetTopLevelPixFromCur(TSMILPageMaker *self, slim_pix in_cur_pix)
{
	slim_pix pix, parent_pix;
	TSMILBox *box;


	if(in_cur_pix == slim_pix_nil){
		return TSMILPageMaker_GetTopLevelFirstPix(self);
	}
	pix = in_cur_pix;

	while(pix){
		parent_pix = TSMILPageMaker_ParentItem(self, pix);
		if(parent_pix == slim_pix_nil){
			SLIM_ASSERT_MSG(slim_false, "never reached here");
			return TSMILPageMaker_GetTopLevelFirstPix(self);
		}
		box = TSMILPageMaker_LocateItem(self, parent_pix);
		if(TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_body){
			TSMILPageMaker_UnlocateItem(self, parent_pix);
			return pix;
		}
		TSMILPageMaker_UnlocateItem(self, parent_pix);
		pix = parent_pix;
	}

	SLIM_ASSERT_MSG(slim_false, "never reached here");
	return TSMILPageMaker_GetTopLevelFirstPix(self);
}

/* it depends on schema */
static slim_pix
TSMILPageMaker_SearchLayoutPix(TSMILPageMaker *self)
{
	slim_pix pix;
	slim_pix layout_pix;


	pix = TSMILPageMaker_SearchHeadPix(self);
	if(slim_pix_nil == pix){
		return slim_pix_nil;
	}
	pix = TSMILPageMaker_FirstChild(self, pix);
	if(slim_pix_nil == pix){
		return slim_pix_nil;
	}
	
	layout_pix = TSMILPageMaker_SearchBrother(self, pix, SLIM_TKID_SMILEL_layout);
	return layout_pix;
}

static slim_pix
TSMILPageMaker_SearchRootLayoutPix(TSMILPageMaker *self)
{
	slim_pix pix;

	pix = TSMILPageMaker_SearchLayoutPix(self);
	if(slim_pix_nil == pix){
		return slim_pix_nil;
	}
	pix = TSMILPageMaker_FirstChild(self, pix);
	if(slim_pix_nil == pix){
		return slim_pix_nil;
	}
	pix = TSMILPageMaker_SearchBrother(self, pix, SLIM_TKID_SMILEL_root_layout);
	return pix;
}


TColor
TSMILPageMaker_GetRootLayoutBGColor(TSMILPageMaker *self)
{
	slim_pix root_layout_pix;
	TSMILBox *root_layout_box;
	slim_char *contstr;
	TColor color;
	TColor res;
	slim_bool inherit;

	root_layout_pix = TSMILPageMaker_SearchRootLayoutPix(self);
	if (!root_layout_pix) {
		return SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR;
	}

	contstr = TSMILPageMaker_LockContentString(self, 0);
	root_layout_box = TSMILPageMaker_LockItem(self, root_layout_pix);

	if (TSMILPageMaker_AttrValueToColor(self, root_layout_box, contstr, SLIM_TKID_SMILAT_backgroundColor, &color, &inherit) || TSMILPageMaker_AttrValueToColor(self, root_layout_box, contstr, SLIM_TKID_SMILAT_background_color, &color, &inherit)) {
		if (inherit || color == SLIM_COLOR_TRANSPARENT) {
			res = SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR;
		} else {
			res = color;
		}
	} else {
		res = SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR;
	}

	TSMILPageMaker_UnlockItem(self, root_layout_pix);
	TSMILPageMaker_UnlockContentString(self);

	return res;
}


static slim_bool
reprepareRoot( TSMILPageMaker *self)
{
	slim_pix pix;
	TSMILBox *box;
	slim_bool res;

	pix = TSMILPageMaker_Root(self);
	box = TSMILPageMaker_LockItem(self, pix);
	box->uRoot.fBase.fEditorElement = slim_pix_nil;
	TSMILPageMaker_UnlockItem(self, pix);


	pix = TSMILPageMaker_SearchRootLayoutPix(self);
	if(pix){
		box = TSMILPageMaker_LockItem(self, pix);
		res = openRootLayout(self, pix, box);
		TSMILPageMaker_UnlockItem(self, pix);
		{
			TPageEditor *editor = TSMILPageMaker_Editor(self);
			TPageDepot *depot = TSMILPageMaker_PageDepot(self);
			slim_pix bgimage_pix = editor->fPageLayout->fCanvasStyle.fBackgroundImage;
			if(bgimage_pix){
				slim_pix incl_pix = TPageDepot_ParentItem(depot, bgimage_pix);
				TPageInclusion_Image *incl = TPageDepot_LockItem(depot, incl_pix);
				if(incl->fFlag & SLIM_IMAGEINC_ALLBITS)
					TPageDepot_NotifyImageUpdate(depot, incl_pix, editor->fPageLayout->fCanvasStyle.fBackgroundImage, SLIM_NOTIFYIMG_ENTIRE);
				TPageDepot_UnlockItem(depot, incl_pix);
			}
		}

		return res;
	}
	return prepareRoot_NoRootLayout(self);
}


static slim_bool
TPageMaker_Rewind(TPageMaker *self, TPageMakerClass *in_class,
		TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	self->fClass = in_class;
	self->fNetDoc = in_netdoc;
	self->fPageOutline = &in_netdoc->fPageOutline;
	self->fPane = in_pane;
	self->fPageLayout = &in_pane->fPageLayout;

	self->fAWSPane = in_pane->fAWSPane;
	self->fAWSInterface = in_pane->fBrowserWindow->fAWSInterface;
	self->fPageEditor = &in_pane->fPageLayout.fPageEditor;

	TPageEditor_SetNetDoc( self->fPageEditor, in_netdoc );

	return slim_true;
}

static void
TSMILPageMaker_DeleteCorruptImage(TSMILPageMaker *self, slim_pix in_image_pix)
{
	TPageDepot_RemoveItem(TSMILPageMaker_PageDepot(self), in_image_pix);
}

static slim_int
Tree_Foreach_NodeReset( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TSMILBox *box = (TSMILBox *)item;
	TSMILPageMaker *self = (TSMILPageMaker *)in_arg;
	TSMILMediaInfo *info;
	
	if(!TOutlineItem_IsSMILElement(item))
		return SLIM_TREE_FOREACH_CONTINUE;

	if (TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_smil)
		return SLIM_TREE_FOREACH_CONTINUE; /* ignore test attributes */

	TSMILBox_Tidy(box);
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_body){
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_layout){
		return SLIM_TREE_FOREACH_SKIP;
	}
	if(TOutline_SMIL_TKID(item) == SLIM_TKID_SMILEL_transition){
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	if (TSMILBox_HasDuration(box)) {
		TSMILPageMaker_InitRepeat(self, in_pix, box);
		if(!TSMILPageMaker_EvalTimingValue(self, box, in_pix)){
			TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
			return SLIM_TREE_FOREACH_BREAK;
		}
		if (TSMILBox_IsAnimate(box)) {
			TSMILPageMaker_ReviseAnimateDur(self, box); /* ugh! */
		}
	}

	if (TSMILBox_IsMedia(box)) {
		if (slim_pix_nil != box->uMediaElement.fCorruptImagePix) {
			TSMILPageMaker_DeleteCorruptImage(self, box->uMediaElement.fCorruptImagePix);
			box->uMediaElement.fCorruptImagePix = slim_pix_nil;
		}
		info = TSMILPageMaker_LocateItem(self, box->uMediaElement.fMediaInfoPix);
		info->fState = SLIM_SMIL_MEDIA_STATE_READY;
		TSMILPageMaker_UnlocateItem(self, box->uMediaElement.fMediaInfoPix);
	}
	
	return SLIM_TREE_FOREACH_CONTINUE;
}

static slim_int
TSMILPageMaker_NodeReset(TSMILPageMaker *self, slim_pix in_pix)
{
	TPageOutline_Foreach1(TSMILPageMaker_Outline(self), in_pix,
		Tree_Foreach_NodeReset, (slim_opaque)self,
		slim_nil);

	if(TSMILPageMaker_IsError(self))
		return SLIM_POLL_ERROR;

	return SLIM_POLL_DONE;
}



slim_bool
TSMILPageMaker_UnactivateAll(TSMILPageMaker *self)
{
	slim_pix pix;
	TPageDepot *depot;
	pix = TSMILPageMaker_GetBodyPix(self);
	if(pix == slim_pix_nil)
		return slim_false;

	depot = TSMILPageMaker_PageDepot(self);

	TSMILPageMaker_FinalizeAllActiveTransitions(self);
	TSMILPageMaker_ResetAllImageIncl(self);
	TSMILPageMaker_DeactivatePlugins(self);
	TSMILPageMaker_DeleteAllCorruptImages(self);
	TSMILPageMaker_UnscheduleAllTimer(self); 
	self->fActivePluginRoot = slim_pix_nil;
	self->fLastActivatedPix = slim_pix_nil;
	self->fActiveTransitions = slim_pix_nil;
	self->fActiveAnimations = slim_pix_nil;
	self->fPluginPollingTimerPix = slim_pix_nil;
	self->fMinTimerCount = 0;
	self->fLastDocumentHeight = 0;
	TRect_SetXYWH(&self->fRootLayout, 0, 0, -1, -1);

	TPageLayout_Tidy(self->fBase.fPageLayout);
	self->fBase.fPane->fFocusedEventTarget = slim_pix_nil;
	self->fBase.fPane->fLastFocusedEventTarget = slim_pix_nil;

	if(!TPageDepot_TidyAndStartExceptForCSS(depot)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}

	if(!TPageLayout_Start(self->fBase.fPageLayout)){
		TPageDepot_Tidy(depot, SLIM_DEPOT_NORMAL);
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	TPageLayout_ResetDelayedScroll(self->fBase.fPageLayout);

	if(!TPageMaker_Rewind(&(self->fBase), &(TSMILPageMaker_Class(self)->fBase),
						  TSMILPageMaker_NetDoc(self), TSMILPageMaker_Pane(self))) {
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}

	if(!reprepareRoot(self)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	TTimingValueDB_Finalize(TSMILPageMaker_TimingValueDB(self));
	if(!TTimingValueDB_Initialize(TSMILPageMaker_TimingValueDB(self), self)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}
	if(SLIM_POLL_DONE != TSMILPageMaker_NodeReset(self, pix)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}

	TSMILPageMaker_FormatDone(self);
	TPageEditor_FormatAppendedDone(self->fBase.fPageEditor);
	TBrowserPane_AWSUpdatePane(TSMILPageMaker_Pane(self));

	return slim_true;
}

/* only support top level element */
slim_bool
TSMILPageMaker_ActivateElement(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix body_pix;
	TSMILBox *body_box, *box;
	body_pix = TSMILPageMaker_GetBodyPix(self);
	if (body_pix == slim_pix_nil) {
		return slim_false;
	}

	body_box = TSMILPageMaker_LockItem(self, body_pix);

	SLIM_ASSERT(body_pix == TSMILPageMaker_ParentItem(self, in_pix));
	SLIM_ASSERT(TSMILBox_Appearance(body_box) == SLIM_E_SMIL_APPEARANCE_NONE);

	TSMILBox_SetActive(body_box);
	TSMILBox_Appearance(body_box) = SLIM_E_SMIL_APPEARANCE_ACTING;
	TSMILPageMaker_UnlockItem(self, body_pix);

	box = TSMILPageMaker_LocateItem(self, in_pix);

	if(!TSMILBox_StateWaitActive(box))
		TSMILBox_SetWaitActive(box);

	TSMILPageMaker_UnlocateItem(self, in_pix);

	return TSMILPageMaker_NotifyBaseTime(self, in_pix, TSMILPageMaker_GetDocTickCount(self));
}

static slim_int
TSMILPageMaker_GetIndexFromTopLevelPix(TSMILPageMaker *self, slim_pix in_pix)
{
	slim_pix pix;
	slim_int id;

	if(in_pix == slim_pix_nil)
		return -1;
	id = 0;
	pix = TSMILPageMaker_GetTopLevelFirstPix(self);
	while(pix){
		if(pix == in_pix)
			return id;
		id++;
		pix = TSMILPageMaker_NextItem(self, pix);
	}
	return -1;
}

static slim_pix
TSMILPageMaker_GetSeqPixFromIndex(TSMILPageMaker *self, slim_int in_index)
{
	slim_pix pix;
	slim_int count;
	SLIM_ASSERT(in_index >= 0);
	count = 0;
	pix = TSMILPageMaker_GetTopLevelFirstPix(self);
	while(pix && count != in_index){
		pix = TSMILPageMaker_NextItem(self, pix);
		count++;
	}
	return pix;
}


static slim_int
TSMILPageMaker_GetSeqIndexFromCur(TSMILPageMaker *self, slim_pix in_cur_pix)
{
	slim_pix pix;
	pix = TSMILPageMaker_GetTopLevelPixFromCur(self, in_cur_pix);
	return TSMILPageMaker_GetIndexFromTopLevelPix(self, pix);
}

static slim_int
TSMILPageMaker_GetOutlineIDFromPix(TSMILPageMaker *self, slim_pix in_outline_pix)
{
	TPageOutline *outline = TSMILPageMaker_Outline(self);
	TPageOutlineTraverseVisit trav;
	slim_pix start_pix, pix;
	slim_int dir, count;
	slim_bool found = slim_false;
	TSMILBox *box;

	SLIM_ASSERT(in_outline_pix != slim_pix_nil);
	start_pix = TSMILPageMaker_Root(self);
	TPageOutlineTraverseVisit_Initialize(&trav, outline, start_pix, SLIM_DOWN);
	
	count = 0;
	for (;;){
		count++;
		if (TPageOutlineTraverseVisit_Visited(&trav, start_pix, SLIM_UP))
			break;

		TPageOutlineTraverseVisit_Next(&trav, &pix, &dir, (void **)&box);
		if(pix == in_outline_pix){
			found = slim_true;
			break;
		}
	}
	TPageOutlineTraverseVisit_Finalize(&trav);
	if(found)
		return count;

	return -1;
}

static slim_pix
TSMILPageMaker_GetEventTarget(TSMILPageMaker *self, slim_pix in_outline_pix)
{
	TPageEventTarget *event_target;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	slim_pix pix, result_pix;
	pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	result_pix = slim_pix_nil;
	while(pix){
		event_target = TPageDepot_LocateItem(depot, pix);
		if(event_target->fCommon.fOutlinePix == in_outline_pix){
			result_pix = pix;
			TPageDepot_UnlocateItem(depot, pix);
			break;
		}
		TPageDepot_UnlocateItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	return result_pix;
}

static slim_pix
TSMILPageMaker_RestoreOutlinePix(TSMILPageMaker *self, slim_int in_outline_id)
{
	TPageOutline *outline = TSMILPageMaker_Outline(self);
	TPageOutlineTraverseVisit trav;
	slim_pix start_pix, pix = slim_pix_nil;
	slim_int dir, count;
	slim_bool found = slim_false;
	TSMILBox *box;

	SLIM_ASSERT(in_outline_id >= 0);
	start_pix = TSMILPageMaker_Root(self);
	TPageOutlineTraverseVisit_Initialize(&trav, outline, start_pix, SLIM_DOWN);
	
	count = 0;
	for (;;){
		count++;
		if (TPageOutlineTraverseVisit_Visited(&trav, start_pix, SLIM_UP))
			break;

		TPageOutlineTraverseVisit_Next(&trav, &pix, &dir, (void **)&box);
		if(count == in_outline_id){
			found = slim_true;
			break;
		}
	}
	TPageOutlineTraverseVisit_Finalize(&trav);
	if(found)
		return pix;

	return slim_pix_nil;
}


static void
TSMILPageMaker_FocusToID(TSMILPageMaker *self, slim_int in_target_id)
{
	slim_pix outline_pix, target_pix;

	outline_pix = slim_pix_nil;
	if(in_target_id >= 0)
		outline_pix = TSMILPageMaker_RestoreOutlinePix(self, in_target_id);
	target_pix = TSMILPageMaker_GetEventTarget(self, outline_pix);
	if(target_pix != slim_pix_nil)
		TBrowserWindow_SetFocus(self->fBase.fPane->fBrowserWindow, self->fBase.fPane, target_pix);
}

static slim_int
TSMILPageMaker_GetFocusedOutlineID(TSMILPageMaker *self)
{
	TPageEventTarget *event_target;
	TPageDepot *depot;
	slim_pix target_pix, outline_pix;

	target_pix = self->fBase.fPane->fFocusedEventTarget;
	if(target_pix == slim_pix_nil)
		return -1;
	depot = TSMILPageMaker_PageDepot(self);
	event_target = TPageDepot_LocateItem(depot, target_pix);
	outline_pix = event_target->fCommon.fOutlinePix;
	TPageDepot_UnlocateItem(depot, target_pix);
	return TSMILPageMaker_GetOutlineIDFromPix(self, outline_pix);
}

typedef slim_pix (*search_target_pix_proc)(TSMILPageMaker *self, slim_opaque in_user_data);

static slim_pix
searchCurrentNodeProc(TSMILPageMaker *self, slim_opaque in_user_data)
{
	return  TSMILPageMaker_GetTopLevelPixFromCur(self, self->fLastActivatedPix);
}


static slim_pix searchPrevNodeProc(TSMILPageMaker *self, slim_opaque in_user_data);
static slim_pix searchNextNodeProc(TSMILPageMaker *self, slim_opaque in_user_data);
static slim_pix searchIndexNodeProc(TSMILPageMaker *self, slim_opaque in_index);

static slim_bool
TSMILPageMaker_ChangePlayNodeGeneral(TSMILPageMaker *self)
{
	slim_pix pix;
	slim_bool res;
	TSMILControl ctrl;

	SLIM_ASSERT(TSMILPageMaker_CTRLAction(self) != SLIM_SMILPMAKER_CONTROL_NONE);

	if(!TSMILPageMaker_CTRLImmediately(self)){
		return slim_true;
	}
	if (self->fState != SLIM_SMILPMAKER_STATE_DONE &&
		TSMILPageMaker_CTRLAction(self) != SLIM_SMILPMAKER_CONTROL_RESTORE) {
		TSMILPageMaker_CTRLClearAction(self);
		return slim_true;
	}

	switch (TSMILPageMaker_CTRLAction(self)) {
	case SLIM_SMILPMAKER_CONTROL_REPLAY_CURRENT_NODE:
		pix = searchCurrentNodeProc(self, slim_nil);
		break;
	case SLIM_SMILPMAKER_CONTROL_PLAY_PREV_NODE:
		pix = searchPrevNodeProc(self, slim_nil);
		break;
	case SLIM_SMILPMAKER_CONTROL_PLAY_NEXT_NODE:
		pix = searchNextNodeProc(self, slim_nil);
		break;
	case SLIM_SMILPMAKER_CONTROL_PLAY_INDEX_NODE:
		TSMILPageMaker_CTRLGet(self, &ctrl);
		pix = searchIndexNodeProc(self, (slim_opaque)ctrl.fArg.uSeqIndex);
		break;
	case SLIM_SMILPMAKER_CONTROL_RESTORE:
		return TSMILPageMaker_RestoreCore(self);
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "never reached here");
		return slim_false;
	}

	TSMILPageMaker_CTRLClearAction(self);
	if (pix == slim_pix_nil) {
		return slim_false;
	}

	if(!TSMILPageMaker_UnactivateAll(self)) {
		return slim_false;
	}

	TSMILPageMaker_FormatAll(self);

	self->fLastActivatedPix = pix;
	res = TSMILPageMaker_ActivateElement(self, pix);
	TSMILPageMaker_CTRLClearAction(self);
	TPageEditor_FormatAppendedDone(self->fBase.fPageEditor);
	return res;
}


static slim_pix
searchPrevNodeProc(TSMILPageMaker *self, slim_opaque in_user_data)
{
	slim_pix pix;
	pix = TSMILPageMaker_GetTopLevelPixFromCur(self, self->fLastActivatedPix);
	if(pix){
		return TSMILPageMaker_PrevItem(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
searchNextNodeProc(TSMILPageMaker *self, slim_opaque in_user_data)
{
	slim_pix pix;
	pix = TSMILPageMaker_GetTopLevelPixFromCur(self, self->fLastActivatedPix);
	if(pix)
		return TSMILPageMaker_NextItem(self, pix);
	return slim_pix_nil;
}

static slim_pix
searchIndexNodeProc(TSMILPageMaker *self, slim_opaque in_index)
{
	slim_int index = (slim_int)in_index;
	return TSMILPageMaker_GetSeqPixFromIndex(self, index);

}

/* API */

#define TSMILPageMaker_Class2(self) (&(self)->fBase.fPane->fClass->fBrowser->fSMILPageMakerClass)
slim_bool
TSMILPageMaker_ReplayCurrentNode(TSMILPageMaker *self)
{
	TSMILControl ctrl;
	ctrl.fAction = SLIM_SMILPMAKER_CONTROL_REPLAY_CURRENT_NODE;
	TSMILPageMaker_CTRLSet(self, &ctrl);
	TSMILPageMaker_Class2(self)->fImmediate = slim_true;
	return TSMILPageMaker_ChangePlayNodeGeneral(self);
}

slim_bool
TSMILPageMaker_PrevNode( TSMILPageMaker *self)
{
	TSMILControl ctrl;
	ctrl.fAction = SLIM_SMILPMAKER_CONTROL_PLAY_PREV_NODE;
	TSMILPageMaker_CTRLSet(self, &ctrl);
	TSMILPageMaker_Class2(self)->fImmediate = slim_true;
	return TSMILPageMaker_ChangePlayNodeGeneral(self);
}


slim_bool
TSMILPageMaker_NextNode( TSMILPageMaker *self)
{
	TSMILControl ctrl;

	ctrl.fAction = SLIM_SMILPMAKER_CONTROL_PLAY_NEXT_NODE;
	TSMILPageMaker_CTRLSet(self, &ctrl);
	TSMILPageMaker_Class2(self)->fImmediate = slim_true;
	return TSMILPageMaker_ChangePlayNodeGeneral(self);
}


slim_bool
TSMILPageMaker_PlayIndexNode( TSMILPageMaker *self, slim_int in_index)
{
	TSMILControl ctrl;
	ctrl.fAction = SLIM_SMILPMAKER_CONTROL_PLAY_INDEX_NODE;
	ctrl.fArg.uSeqIndex = in_index;
	TSMILPageMaker_CTRLSet(self, &ctrl);
	TSMILPageMaker_Class2(self)->fImmediate = slim_true;
	return TSMILPageMaker_ChangePlayNodeGeneral(self);
}

slim_int
TSMILPageMaker_CurrentSeqIndex(TSMILPageMaker *self)
{
	return TSMILPageMaker_GetSeqIndexFromCur(self, self->fLastActivatedPix);
}

slim_bool
TSMILPageMaker_Save(TSMILPageMaker *self, TSMILContext *out_context)
{
	if (self->fState != SLIM_SMILPMAKER_STATE_DONE)
		return slim_false;

	out_context->fSeqID = TSMILPageMaker_GetSeqIndexFromCur(self, self->fLastActivatedPix);
	out_context->fMaxSeqID = TSMILPageMaker_TopSeqNum(self) - 1;
	out_context->fTargetID = TSMILPageMaker_GetFocusedOutlineID(self);
	out_context->fScrollLeft = self->fBase.fPane->fPageLayout.fDisplayLeft;
	out_context->fScrollTop = self->fBase.fPane->fPageLayout.fDisplayTop;

	return slim_true;
}

static slim_bool
TSMILPageMaker_RestoreCore(TSMILPageMaker *self)
{
	TSMILControl ctrl;
	SLIM_ASSERT(self->fState == SLIM_SMILPMAKER_STATE_DONE);
	SLIM_ASSERT(TSMILPageMaker_CTRLAction(self) == SLIM_SMILPMAKER_CONTROL_RESTORE);
	TSMILPageMaker_CTRLGet(self, &ctrl);
	if (!TSMILPageMaker_PlayIndexNode(self, ctrl.fArg.uContext.fSeqID)) {
		return slim_false;
	}
	TBrowserPane_PendingScrollAndFocus(self->fBase.fPane, ctrl.fArg.uContext.fScrollLeft, ctrl.fArg.uContext.fScrollTop, -1);
	TBrowserPane_TrackingTarget(self->fBase.fPane, -1, -1, -1);
	TPageLayout_ResetDelayedScroll(self->fBase.fPageLayout);
	TSMILPageMaker_FocusToID(self, ctrl.fArg.uContext.fTargetID);
	return slim_true;
}

slim_bool
TSMILPageMaker_RestoreX(TSMILPageMaker *self, TSMILContext *in_context, slim_int in_skip)
{
	TSMILControl ctrl;
	ctrl.fAction = SLIM_SMILPMAKER_CONTROL_RESTORE;
	ctrl.fArg.uContext.fSeqID = in_context->fSeqID + in_skip;
	ctrl.fArg.uContext.fTargetID = in_context->fTargetID;
	ctrl.fArg.uContext.fScrollLeft = in_context->fScrollLeft;
	ctrl.fArg.uContext.fScrollTop = in_context->fScrollTop;

	if(in_context->fMaxSeqID < ctrl.fArg.uContext.fSeqID)
		return slim_false;

	TSMILPageMaker_CTRLSet(self, &ctrl);
	return TSMILPageMaker_ChangePlayNodeGeneral(self);
}

slim_bool
TSMILPageMaker_Restore(TSMILPageMaker *self, TSMILContext *in_context)
{
	return TSMILPageMaker_RestoreX(self, in_context, 0);
}

slim_bool
TSMILPageMaker_RestoreToNext(TSMILPageMaker *self, TSMILContext *in_context)
{
	return TSMILPageMaker_RestoreX(self, in_context, 1);
}


slim_int
TSMILPageMaker_TopSeqNum(TSMILPageMaker *self)
{
	slim_int index;
	slim_pix last_pix;

	last_pix = TSMILPageMaker_GetTopLevelLastPix(self);
	if (slim_pix_nil == last_pix)
		return 0;
	index = TSMILPageMaker_GetIndexFromTopLevelPix(self, last_pix);
	if (index >= 0)
		return index + 1;
	return 0;
}


slim_int
TSMILPageMaker_GetMinTimerCount(TSMILPageMaker *self)
{
	return self->fMinTimerCount;
}


static void
TPageDepot_DeleteBackgroundPageImages(TPageDepot *self)
{
	TPageInclusion *inclusion;
	slim_pix incl_pix, next_incl_pix;
	slim_pix page_image_pix, next_page_image_pix;
	TPageImage *page_image;
	slim_bool is_bg;

	if (!self->fPageInclusionList) {
		return;
	}

	incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (incl_pix) {
		inclusion = TPageDepot_LockItem(self, incl_pix);
		if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			page_image_pix = TPageDepot_FirstChild(self, incl_pix);
			while (page_image_pix) {
				page_image = TPageDepot_LockItem(self, page_image_pix);
				is_bg = slim_false;
				if (page_image->fPageImageType == SLIM_PAGEIMAGE_BACKGROUND) {
					is_bg = slim_true;
				}
				next_page_image_pix = TPageDepotItem_NextItem(page_image);
				TPageDepot_UnlockItem(self, page_image_pix);
				if (is_bg) {
					TPageDepot_UnchainItem(self, page_image_pix);
				}
				page_image_pix = next_page_image_pix;
			}
		}
		next_incl_pix = TPageDepotItem_NextItem(inclusion);
		TPageDepot_UnlockItem(self, incl_pix);
		incl_pix = next_incl_pix;
	}
}


/* depo's methods */
static slim_bool
TPageDepot_TidyAndStartExceptForCSS(TPageDepot *self)
{
	TPageDepot_TidyNamedMapList(self);
	TPageDepot_TidyEventTargetList(self);
	TPageDepot_TidyEventList(self);
	TPageDepot_TidyScriptList(self);
	TPageDepot_RemoveItem(self,	self->fEventTargetList);
	TPageDepot_RemoveItem(self,	self->fNamedMapList);

	TPageDepot_RemoveItem(self,	self->fEventList);
	TPageDepot_RemoveItem(self,	self->fScriptList);
	TPageDepot_DeleteBackgroundPageImages(self);
	self->fEventTargetList = TPageDepot_NewItem(self, 1);
	self->fNamedMapList = TPageDepot_NewItem(self, 1);

	self->fEventList = TPageDepot_NewItem(self, 1);
	self->fScriptList = TPageDepot_NewItem(self, 1);
	/* do not care about leak, because when error, remove all memnode. */
	self->fHeadTabbableEventTarget = slim_pix_nil;
	self->fTailTabbableEventTarget = slim_pix_nil;
	self->fAltHeadTabbableEventTarget = slim_pix_nil;
	self->fAltTailTabbableEventTarget = slim_pix_nil;

	return (self->fEventTargetList && self->fNamedMapList && self->fImageEntryList && self->fEventList && self->fScriptList);
}

static void
TSMILPageMaker_UnscheduleDepotTimer(TSMILPageMaker *self)
{
	if (self->fDepotTimerPix)
		TPageDepot_UnscheduleTimer(TSMILPageMaker_PageDepot(self), self->fDepotTimerPix);
}


static slim_int
TSMILPageMaker_CTRLAction(TSMILPageMaker *self)
{
	return TSMILPageMaker_Class2(self)->fControl.fAction;
}

static slim_bool
TSMILPageMaker_CTRLImmediately(TSMILPageMaker *self)
{
	return TSMILPageMaker_Class2(self)->fImmediate;
}

static void
TSMILPageMaker_CTRLClearAction(TSMILPageMaker *self)
{
	TSMILPageMaker_Class2(self)->fControl.fAction = SLIM_SMILPMAKER_CONTROL_NONE;
	TSMILPageMaker_Class2(self)->fImmediate = slim_false;
}


static slim_bool
TSMILPageMaker_CTRLSet(TSMILPageMaker *self, TSMILControl *in_ctrl)
{
	TSMILPageMaker_Class2(self)->fControl = *in_ctrl;
	return slim_true;
}

/* this function is always success because this function called only after
  fAction != SLIM_SMILPMAKER_CONTROL_NONE
  */
static void
TSMILPageMaker_CTRLGet(TSMILPageMaker *self, TSMILControl *out_ctrl)
{
	*out_ctrl = TSMILPageMaker_Class2(self)->fControl;
}


slim_int
TSMILPageMaker_GetMetaContent(TSMILPageMaker *self, slim_char *in_s, slim_int in_len, slim_char *in_buf, slim_int in_buf_len, slim_int *out_len)
{
	slim_int iret;
	slim_pix head_pix;
	slim_pix pix;
	TSMILBox *box;
	slim_int off, len;
	slim_char *contstr;
	slim_bool found;

	SLIM_ASSERT(in_buf && in_len > 0);

	head_pix = TSMILPageMaker_SearchHeadPix(self);
	if (slim_pix_nil == head_pix)
		return SLIM_E_NOTFOUND;

	pix = TSMILPageMaker_FirstChild(self, head_pix);
	if (slim_pix_nil == pix)
		return SLIM_E_NOTFOUND;

	contstr = TSMILPageMaker_LockContentString(self, 0);
	iret = SLIM_E_NOTFOUND;
	found = slim_false;
	while (pix) {
		box = TSMILPageMaker_LocateItem(self, pix);
		if (TSMILBox_SMIL_TKID(box) == SLIM_TKID_SMILEL_meta) {
			if (TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_name, &off, &len)) {
				if (slim_ss_streq_ss(contstr + off, len, in_s, in_len)) {
					if (TSMILPageMaker_FindAttribute(self, box, SLIM_TKID_SMILAT_content, &off, &len)) {
						if (in_buf_len < len) {
							iret = SLIM_E_INVAL;
						} else {
							slim_memcpy(in_buf, contstr + off, len);
							*out_len = len;
							iret = SLIM_E_OK;
						}
						found = slim_true;
					}
				}
			}
		}
		TSMILPageMaker_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TSMILPageMaker_NextItem(self, pix);
	}
	TSMILPageMaker_UnlockContentString(self);

	return iret;
}

slim_int
TSMILPageMaker_PausePluginAll(TSMILPageMaker *self)
{
	slim_int iret;
	iret = TSMILPageMaker_PluginSetValueAll(self, NPNVNF3_SMIL_PAUSE, 0);
	return iret;
}

slim_int
TSMILPageMaker_ResumePluginAll(TSMILPageMaker *self)
{
	slim_int iret;
	iret = TSMILPageMaker_PluginSetValueAll(self, NPNVNF3_SMIL_RESUME, 0);
	return iret;
}

slim_int
TSMILPageMaker_Pause(TSMILPageMaker *self)
{
	slim_int iret;
	TPageDepot *depot;

	if (self->fFlag & SLIM_SMILMAKER_SUSPEND)
		return SLIM_E_OK;

	iret = TSMILPageMaker_PausePluginAll(self);
	if (SLIM_E_OK != iret)
		return iret;

	depot = TSMILPageMaker_PageDepot(self);
	depot->fFlag |= SLIM_DEPOT_SUSPEND_MASK;

	self->fFlag |= SLIM_SMILMAKER_SUSPEND;
	self->fSuspendedTime = slimGetTickCount();

	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_Resume(TSMILPageMaker *self)
{
	slim_int iret;
	TPageDepot *depot;

	if (0 == (self->fFlag & SLIM_SMILMAKER_SUSPEND))
		return SLIM_E_OK;

	depot = TSMILPageMaker_PageDepot(self);
	depot->fFlag &= ~SLIM_DEPOT_SUSPEND_MASK;
	TPageDepot_StartAllMarquee(depot, SLIM_PAGEMARQUEE_REASON_RESUME, slim_nil);
	TPageDepot_RestartBlinkTimer(depot, slim_nil);

	iret = TSMILPageMaker_ResumePluginAll(self);
	if (SLIM_E_OK != iret)
		return iret;

	TSMILPageMaker_ScheduleShortestTimer(self);

	self->fFlag &= ~SLIM_SMILMAKER_SUSPEND;
	self->fSuspendedDur += slimGetTickCount() - self->fSuspendedTime;

	return SLIM_E_OK;
}

slim_bool
TSMILPageMaker_IsPaused(TSMILPageMaker *self)
{
	if (0 == (self->fFlag & SLIM_SMILMAKER_SUSPEND))
		return slim_false;

	return slim_true;
}


/*
 * TSMILMediaInfo 
 */
slim_int
TSMILPageMaker_GetMediaInfoIterX(TSMILPageMaker *self, slim_pix in_box_pix, TSMILMediaInfoIterator *out_iter)
{
	SLIM_ASSERT(slim_pix_nil != in_box_pix);

	out_iter->fTopLevelSeqBoxPix = in_box_pix;
	out_iter->fPageMaker = self;

	TPageOutlineTraverse_Initialize(&out_iter->fOutlineTrav, out_iter->fTopLevelSeqBoxPix, SLIM_DOWN);
	return SLIM_E_OK;
}

slim_int
TSMILPageMaker_GetCurrMediaInfoIter(TSMILPageMaker *self, TSMILMediaInfoIterator *out_iter)
{
	slim_pix top_level_box_pix;

	if (slim_pix_nil == self->fLastActivatedPix)
		return SLIM_E_INVAL;

	top_level_box_pix = TSMILPageMaker_GetTopLevelPixFromCur(self, self->fLastActivatedPix);
	if (slim_pix_nil == top_level_box_pix)
		return SLIM_E_INVAL;

	return TSMILPageMaker_GetMediaInfoIterX(self, top_level_box_pix, out_iter);
}

slim_int
TSMILPageMaker_GetMediaInfoIterByIndex(TSMILPageMaker *self, slim_int in_index, TSMILMediaInfoIterator *out_iter)
{
	slim_pix top_level_box_pix;

	if (slim_pix_nil == self->fLastActivatedPix)
		return SLIM_E_INVAL;

	top_level_box_pix = TSMILPageMaker_GetSeqPixFromIndex(self, in_index);
	if (slim_pix_nil == top_level_box_pix)
		return SLIM_E_INVAL;

	return TSMILPageMaker_GetMediaInfoIterX(self, top_level_box_pix, out_iter);
}



#define SMIL_FULLCLOCK_HOUR_MAX (SLIM_INT_MAX / 3661000)

static slim_int
slim_build_msec(slim_int in_h, slim_int in_m, slim_int in_s, slim_int in_ms)
{
	slim_int hour_fixed;

	hour_fixed = SLIM_MIN(in_h, SMIL_FULLCLOCK_HOUR_MAX);

	return hour_fixed * 60 * 60 * 1000 + in_m * 60 * 1000 + in_s * 1000 + in_ms;
}


static slim_bool
slim_ss_split_point(slim_char *in_s, slim_int in_len, slim_int *out_s1, slim_int *out_s2)
{	
	slim_fixed_point value; 
	slim_int len;
	slim_char *s;


	value = slim_ss_atofp(in_s, in_len, &s, &len);

	if(in_len == len )
		return slim_false;

	*out_s1 = SLIM_FIXED_POINT_INT(value);
	*out_s2 = SLIM_FIXED_POINT_FRAC(value, 100);

	return slim_true;
}


static slim_bool
slim_ss_full_clock_value(slim_char *in_s, slim_int in_len, slim_int *out_result)
{
	slim_int len, i=0;
	slim_char *s;
	slim_split_ss ss[2];
	slim_int hour, min, sec, ms;
	slim_fixed_point sec_fp;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	hour = min = sec = ms = 0;
	for(i =0 ;i < 3; i++){
		slim_splboth_char(ss, SLIM_C(':'));
		if(i==0){
			hour = slim_www_ss_atoi(ss[1].s, ss[1].len, &s, &len);
		}else if(i==1) {
			min = slim_www_ss_atoi(ss[1].s, ss[1].len, &s, &len);
			if(ss[1].len != 2 || len != 0 || min >=60 || min < 0){
				return slim_false;
			}
			SLIM_ASSERT(ss[1].len == 2 && len == 0 && min <60 && min >= 0);
		}else if(i==2){
			sec_fp = slim_ss_atofp(ss[1].s, ss[1].len, &s, &len);
			sec = SLIM_FIXED_POINT_INT(sec_fp);
			ms = SLIM_FIXED_POINT_FRAC(sec_fp, 100) * 1000 / 100;
			if(len != 0 || ss[0].len != 0 || sec >= 60 || sec < 0){
				return slim_false;
			}
			SLIM_ASSERT(len == 0 && ss[0].len == 0 && sec < 60 && sec >= 0);
		}else{
			SLIM_ASSERT(slim_false);
			return slim_false;
		}
		if(ss[1].len == len)
			return slim_false;
	}

	SLIM_ASSERT(hour >= 0);
	SLIM_ASSERT(min >= 0 && min < 60);
	SLIM_ASSERT(sec >= 0 && sec < 60);
	SLIM_ASSERT(ms >= 0 && ms < 1000);

	*out_result = slim_build_msec(hour,min,sec,ms);
	return slim_true;
}


static slim_bool
slim_ss_timecount_value(slim_char *in_val, slim_int in_len, slim_int *out_result)
{
	slim_int len,integer,decimal, hour=0, min=0, sec=0, ms =0;
	slim_char *s;
	slim_bool res;

	res = slim_ss_split_point(in_val, in_len, &integer, &decimal);
	if(res == slim_false)
		return slim_false;
	
	if(slim_ss_streq_ss( (in_val+in_len-1), 1, SLIM_T("h"),1 )){
		hour = integer;
		min = decimal * 60 / 100;
		*out_result = slim_build_msec(hour, min, sec, ms);
		return slim_true;
	}else if(slim_ss_streq_ss( (in_val+in_len-2), 2, SLIM_T("ms"),2)){
		*out_result = slim_ss_atoi(in_val, in_len, &s, &len);
		if(in_len == len){
			return slim_false;
		} else {
			return slim_true;
		}
	} else if(slim_ss_streq_ss( (in_val+in_len-3), 3, SLIM_T("min"),3)){
			min = integer;
			sec = decimal * 60 / 100;
			*out_result = slim_build_msec(hour, min, sec, ms);
			return slim_true;
	}else if(slim_ss_streq_ss( (in_val+in_len-1), 1, SLIM_T("s"),1)){
		sec = integer;
		ms = decimal * 1000 / 100;
		*out_result = slim_build_msec(hour, min, sec, ms);
		return slim_true;
	}else{
		slim_ss_atofp(in_val, in_len, &s, &len);
		if(len == 0){
			sec = integer;
			ms = decimal * 1000 / 100;
			*out_result = slim_build_msec(hour, min, sec, ms);
			return slim_true;
		} else{
			return slim_false;
		}
	}
	SLIM_ASSERT(slim_false);
}


slim_bool
slim_ss_clock_value(slim_char *in_s, slim_int in_len, slim_int *out_clock_value)
{
	slim_split_ss ss[2];

	if (in_len <= 0)
		return slim_false;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	slim_splboth_char(ss,SLIM_C(':'));

	if(*ss[1].s == SLIM_C('-')){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if(in_len == ss[1].len){
		return slim_ss_timecount_value(in_s, in_len, out_clock_value);
	} else {
		return slim_ss_full_clock_value(in_s, in_len, out_clock_value);
	}
}


slim_bool
slim_ss_timing_value(slim_char *in_s, slim_int in_len, slim_int *out_clock_value)
{
	if (in_len <= 0)
		return slim_false;

	if (in_len == slim_strlen(SLIM_T("indefinite"))) {
		if (slim_ss_streq_ss(in_s, in_len, SLIM_T("indefinite"), slim_strlen(SLIM_T("indefinite")))) {
			*out_clock_value = SLIM_INT_MAX;
			return slim_true;
		}
	}

	return slim_ss_clock_value(in_s, in_len, out_clock_value);
}

#endif /*SLIM_CONFIG_USE_SMIL*/
