/*
	slim_pmaker_html.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

#define THTMLPageMaker_MIMEInfoClass(self) (&(self)->fBase.fPane->fClass->fBrowser->fMIMEInfoClass)

extern slim_pix MIMEInfo_FindMIMETypePixBySS(TMIMEInfoClass *in_class, slim_char *in_s, slim_int in_len, slim_bool in_use_wildcard);


/* dummy element info */
SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_removed = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTEL_dummy_removed, 0 },
	SLIM_HTELEM_PARSER_BLOCK, 0, 0
};

SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_ignored = {
	{ 0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_HTEL_dummy_ignored, 0 },
	SLIM_HTELEM_PARSER_INLINE, 0, 0
};

SLIM_PRIVATE SLIM_ROM THTMLPageMakerStylePref cSlim_DefaultHTMLPageMakerStylePref = {
	/*
		integer value (px)
			10px	-> fXXX = 10, fXXXDenom = 0, fXXXUnit = SLIM_STYLE_UNIT_PX

		fixed point value (em, ex, pt, %)
			1em		-> fXXX = 1, fXXXDenom = 1, fXXXUnit = SLIM_STYLE_UNIT_EM
			1.5ex	-> fXXX = 15, fXXXDenom = 10, fXXXUnit = SLIM_STYLE_UNIT_EX
			12.5%	-> fXXX = 125, fXXXDenom = 10, fXXXUnit = SLIM_STYLE_UNIT_PERCENT
	*/

	40,   0, SLIM_STYLE_UNIT_PX,	/* dd { margin-start: 40px; } */
	0,    0, SLIM_STYLE_UNIT_PX,	/* dd { padding-start: 0px; } */
	0,    0, SLIM_STYLE_UNIT_PX,	/* ol, ul, dir, menu { margin-start: 0px; } */
	40,   0, SLIM_STYLE_UNIT_PX,	/* ol, ul, dir, menu { padding-start: 40px; } */
	1, 1, 1, SLIM_STYLE_UNIT_EM,	/* ol, ul, dir, menu { margin-top: 1em; margin-bottom: 1em; } */
	1, 1, 1, SLIM_STYLE_UNIT_EM,	/* p { margin-top: 1em; margin-bottom: 1em; } */
	1, 1, 1, SLIM_STYLE_UNIT_EM,	/* pre, xmp, plaintext { margin-top: 1em; margin-bottom: 1em; } */
	1,    1, SLIM_STYLE_UNIT_EM,	/* blockquote { margin-top: 1em; } */
	1,    1, SLIM_STYLE_UNIT_EM,	/* blockquote { margin-bottom: 1em; } */
	40,   0, SLIM_STYLE_UNIT_PX,	/* blockquote { margin-left: 40px; } */
	40,   0, SLIM_STYLE_UNIT_PX,	/* blockquote { margin-right: 40px; } */
	19, 19,	/* <h1> */
	19, 19,	/* <h2> */
	19, 19,	/* <h3> */
	19, 19,	/* <h4> */
	19, 19,	/* <h5> */
	19, 19,	/* <h6> */
};

SLIM_PRIVATE SLIM_ROM THTMLPageMakerCompactStylePref cSlim_DefaultHTMLPageMakerCompactStylePref = {
	/* below preferences represent upper limit of margin/padding length */
	4, 0, SLIM_STYLE_UNIT_PX,	/* body { margin-top: 4px; margin-bottom: 4px; } */
	3, 0, SLIM_STYLE_UNIT_PX,	/* body { margin-left: 3px; margin-right: 3px; } */
	1, 1, SLIM_STYLE_UNIT_EM,	/* dd { margin-start: 1em; } */
	0, 0, SLIM_STYLE_UNIT_PX,	/* dd { padding-start: 0px; } */
	0, 0, SLIM_STYLE_UNIT_PX,	/* ol, ul, dir, menu { margin-start: 0px; } */
	0, 0, SLIM_STYLE_UNIT_PX,	/* ol, ul, dir, menu { padding-start: 0px; } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* ol, ul, dir, menu { margin-top: 0.5em; margin-bottom: 0.5em; } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* p { margin-top: 0.5em; margin-bottom: 0.5em; } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* pre, xmp, plaintext { margin-top: 0.5em; margin-bottom: 0.5em; } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* blockquote { margin-top: 0.5em; margin-bottom: 0.5em; } */
	3, 2, SLIM_STYLE_UNIT_EM,	/* blockquote { margin-left: 1.5em; } */
	3, 2, SLIM_STYLE_UNIT_EM,	/* blockquote { margin-right: 1.5em; } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* h1 { margin-top: 0.5em; margin-bottom: 0.5em } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* h2 { margin-top: 0.5em; margin-bottom: 0.5em } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* h3 { margin-top: 0.5em; margin-bottom: 0.5em } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* h4 { margin-top: 0.5em; margin-bottom: 0.5em } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* h5 { margin-top: 0.5em; margin-bottom: 0.5em } */
	1, 2, SLIM_STYLE_UNIT_EM,	/* h6 { margin-top: 0.5em; margin-bottom: 0.5em } */
};

#define THTMLPageMaker_ContentParser( self ) \
        &((self)->fBase.fNetDoc->fContentParserStore.uContentParser)
/*
 * Utility
 */
struct TGetParamElemsArg {
	slim_pix fTopPix;
	TOutlineNodeList *fList;
};

static slim_int
OutlineForeach_GetParamElems(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct TGetParamElemsArg *arg = (struct TGetParamElemsArg *)in_arg;
	TOutlineItem *item = (TOutlineItem *)in_item;
	THTMLElementInfo *info;

	if(in_pix == arg->fTopPix)
		return SLIM_FOREACH_E_CONTINUE;

	info = TOutlineItem_GetHTMLElementInfo(item);
	if(info == SLIM_TOKEN_HTEL_object ||
	   info == SLIM_TOKEN_HTEL_applet){
		/* ignore descendants */
		return SLIM_FOREACH_E_SKIP;
	}
	if (info == SLIM_TOKEN_HTEL_param) {
		if(!TOutlineNodeList_Append(arg->fList, in_pix))
			return SLIM_FOREACH_E_BREAK;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

TOutlineNodeList *
TPageOutline_GetParamElements(TPageOutline *self, slim_pix in_pix)
{
	struct TGetParamElemsArg arg;
	slim_int id;

	id = TPageOutline_ItemTypeID(self, in_pix);
	if(id != SLIM_OUTLINE_TYPEID_ELEMENT &&
	   id != SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT){
		return slim_nil;
	}

	arg.fTopPix = in_pix;
	arg.fList = OutlineNodeList_New(self);
	if(arg.fList){
		if(TPageOutline_Foreach1(self, in_pix, OutlineForeach_GetParamElems, (slim_opaque)&arg, slim_nil)){
			TOutlineNodeList_Delete(arg.fList);
			arg.fList = slim_nil;
		}
	}
	return arg.fList;
}


slim_bool
TPageMaker_FindHTMLAttribute(TPageMaker *self, THTMLBox *in_box, slim_int in_id, slim_int *out_off, slim_int *out_len)
{
	if(!TOutlineItem_IsHTMLElement((TOutlineItem *)in_box))
		return slim_false;
	if (in_box->uElement.fBase.fAttrPix == slim_pix_nil)
		return slim_false;
	return TPageOutline_FindHTMLAttributeByTKID(TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix, in_id, out_off, out_len);
}

slim_pix
TPageMaker_FindParentEditorElement(TPageMaker *self, slim_pix in_pix)
{
	slim_pix pix, editor_pix = slim_pix_nil;
	TOutlineItem *item;
	pix = TPageMaker_ParentItem(self, in_pix);
	while(pix){
		item = TPageMaker_LocateItem(self, pix);
		if(TOutlineItem_IsHTMLElement(item)
		   && item->uElement.fEditorElement)
			editor_pix = item->uElement.fEditorElement;
		TPageMaker_UnlocateItem(self, pix);
		if(editor_pix)
			return editor_pix;
		pix = TPageMaker_ParentItem(self, pix);
	}
	return slim_pix_nil;
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageMaker_SetElementDebugName(TPageMaker *self, THTMLBox *in_box)
{
	TOutlineItem *item;
	slim_split_ss name;

	item = (TOutlineItem *)in_box;
	if (!TOutlineItem_IsHTMLElement(item) || !item->uElement.fEditorElement)
		return;
	TOutlineItem_GetHTMLElementInfoX(item, &name);
	TPageEditor_SetElementDebugName(TPageMaker_PageEditor(self),
		item->uElement.fEditorElement, name.s);
}
#endif

slim_int
TPageMaker_LookUpCSSStyle0(TPageMaker *self, slim_pix in_pix, slim_pix in_attr_pix, slim_pix *out_style_pix)
{
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_pix style_pix;
	slim_bool ok;

	ok = TPageDepot_CSSLookUp(depot, TPageMaker_PageOutline(self), in_pix, in_attr_pix, &style_pix);
	if (!ok) {
		if (out_style_pix)
			*out_style_pix = slim_pix_nil;
		return SLIM_E_NOMEM;
	} else if (style_pix) {
		if (out_style_pix)
			*out_style_pix = style_pix;
		return SLIM_E_OK;
	} else {
		if (out_style_pix)
			*out_style_pix = depot->fCSSParser.fDict.fDummyEntry;	/* means no style */
		return SLIM_E_NOTFOUND;
	}
}

slim_int
TPageMaker_LookUpCSSStyle(TPageMaker *self, slim_pix in_pix, slim_pix *out_style_pix)
{
	slim_pix attr_pix;
	TOutlineItem *item;

	item = TPageMaker_LocateItem(self, in_pix);
	SLIM_ASSERT(TOutlineItem_IsElement(item));
	attr_pix = item->uElement.fAttrPix;
	TPageMaker_UnlocateItem(self, in_pix);
	return TPageMaker_LookUpCSSStyle0(self, in_pix, attr_pix, out_style_pix);
}

void
THTMLPageMaker_StopResumeFormat(THTMLPageMaker *self, slim_bool in_stop)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	state->fStopFormatCount += in_stop ? 1:-1;
	if (state->fStopFormatCount < 0)
		state->fStopFormatCount = 0;
}

void
THTMLPageMaker_StopResumeCheck(THTMLPageMaker *self, slim_bool in_stop)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	state->fStopCheckCount += in_stop ? 1:-1;
	if (state->fStopCheckCount < 0)
		state->fStopCheckCount = 0;
}

/* function */

static void
THTMLPageMaker_InitState(THTMLPageMaker *self, slim_pix in_start_pix, THTMLPageMakerProgressState *out_state)
{
	THTMLPageMakerClass *myclass = (THTMLPageMakerClass*)self->fBase.fClass;

	out_state->fStateFlag = SLIM_FLAG_NONE;
	out_state->fState = SLIM_HTMLPMAKER_STATE_WAIT_DOCTREE;
	out_state->fBasefontColor = SLIM_COLOR_TRANSPARENT;
	out_state->fBasefontSize = myclass->fDefaultBaseFontSize;
	out_state->fBodyColor = SLIM_COLOR_BLACK;	/* obsolete */
	out_state->fStopCheckCount = out_state->fStopFormatCount = 0;
	out_state->fPseudoA = SLIM_CSS_PSEUDO_NONE;

	TPageOutlineTraverse_Initialize(&out_state->fTraversePrepare, in_start_pix, SLIM_DOWN);
	TPageOutlineTraverse_Initialize(&out_state->fTraverseCheck, in_start_pix, SLIM_DOWN);
	TPageOutlineTraverse_Initialize(&out_state->fTraverseFormat, in_start_pix, SLIM_DOWN);
	out_state->fCheckableBoxPix = slim_pix_nil;
	out_state->fCheckableBoxDir = SLIM_DOWN;
	out_state->fFormatableBoxPix = slim_pix_nil;
	out_state->fFormatableBoxDir = SLIM_DOWN;
	out_state->fPartialParentPix = out_state->fPartialStartPix = out_state->fPartialEndPix = slim_pix_nil;
	out_state->fUnformatParentPix = out_state->fUnformatStartPix = out_state->fUnformatEndPix = slim_pix_nil;
	out_state->fDeleteElement = slim_false;
	TInvokerInfo_Initialize(&out_state->fInvokerInfo);
}

slim_bool
THTMLPageMaker_Start(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	slim_pix root_pix;

	self->fPageMakerFlag = SLIM_FLAG_NONE;
	root_pix = TPageMaker_Root(self);
	THTMLPageMaker_InitState(self, root_pix, &self->fPrimaryState);
	self->fCurrentState = &self->fPrimaryState;
	if (!THTMLMutateManager_Initialize(&self->fManager))
		return slim_false;
	return slim_true;
}

void
THTMLPageMaker_Tidy(TPageMaker *in_self, slim_int in_reason)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	TBrowserPane *pane = TPageMaker_Pane(in_self);
	slim_pix local_pix;

	THTMLMutateManager_Finalize(&self->fManager);
	local_pix = TBrowserPane_FindLocalParam(pane, SLIM_PANELCPRM_JAVASCRIPTSCHEME);
	if (local_pix) {
		TBrowserPane_DeleteLocalParam(pane, local_pix);
	}
}

static slim_int
THTMLBoxHandlers_HandleNode(THTMLBoxHandlers *self, THTMLPageMaker *in_maker, slim_pix in_pix, slim_int in_dir)
{
	THTMLBox *box;
	slim_int err = SLIM_E_OK;
	HTMLBoxHandlers_HandleProc proc;
	
	if (!in_pix || !in_maker)
		return SLIM_E_GENERIC;

	box = TPageMaker_LockItem(in_maker, in_pix);

	switch (box->uObject.fBase.fType->fID){
	case SLIM_OUTLINE_TYPEID_ROOT:
		if (in_dir == SLIM_DOWN)
			proc =  self->fRoot.fOpen;
		else
			proc =  self->fRoot.fClose;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		if (in_dir == SLIM_DOWN)
			proc =  self->fText.fOpen;
		else
			proc =  self->fText.fClose;
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		if (in_dir == SLIM_DOWN)
			proc =  self->fElement.fOpen;
		else
			proc =  self->fElement.fClose;
		break;
	default:
		proc = slim_nil;
		break;
	}

	if (proc)
		err = (*proc)(in_maker, in_pix, box);

	TPageMaker_UnlockItem(in_maker, in_pix);
	return err;
	
}

static slim_int
THTMLPageMaker_RegisterStyle(TPageMaker *self, slim_pix in_pix,
							 slim_pix in_page_style_pix, slim_int in_dir)
{
	TPageOutline *outline;
	slim_char *s;
	TString text_content;
	slim_int err;
	slim_int s_len;

	if (in_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	outline = TPageMaker_PageOutline(self);
	err = TPageOutline_CatTextChildren(outline, in_pix, &text_content, &s_len, SLIM_FLAG_NONE);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOTFOUND || err == SLIM_E_NOMEM);
		return err;
	}
	s = TString_Lock(text_content);
	err = TPageDepot_ParseCSSText(TPageMaker_PageDepot(self),
		in_page_style_pix, s, s_len,
			TPageOutline_ContentStringCharSet(outline), in_dir);
	TString_Unlock(text_content);
	TString_Delete(text_content);
	return err;
}

/* Prepare phase */

#define THTMLPageMaker_ParserIsObjectAny(self) \
	(TPageMaker_NetDoc(self)->fContentParserStore.uContentParser.fClass == \
	 &TPageMaker_Browser(self)->fObjectAnyParserClass.fBase.fBase)

static slim_int
THTMLPageMaker_PrepareCloseRoot(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	state->fStateFlag |= SLIM_HTMLMAKER_BOXTREEPREPARED;
	state->fStopCheckCount = 0;
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_MakeInclusionForAnyParser(THTMLPageMaker *self, slim_pix in_pix,
										 THTMLBox *in_box, slim_int in_attr)
{
	TBrowserPane *pane = self->fBase.fPane;
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageDepot *depot;
	TURLString base_url, url;
	TContent content;
	slim_char *s;
	slim_int off, len, err, mimetype;
	slim_pix incl_pix;
	slim_bool remove_incl;

	depot = TPageMaker_PageDepot(self);
	depot->fFlag |= SLIM_DEPOT_BY_ANYPARSER;
	if (!TPageMaker_FindHTMLAttribute(&self->fBase, in_box, in_attr, &off, &len) || off < 0) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	base_url = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
	s = TPageOutline_LockContentString(TPageMaker_PageOutline(self), off);
	err = slim_www_make_html_url(base_url, s, len, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self)), &TPageMaker_Browser(self)->fURLSchemeInfoClass, pane, &url, slim_nil);
	if (err != SLIM_E_OK)
		goto exit;

	mimetype = TContent_ContentType(pane->fContent);
	if (PageDepot_FindImageDecoder(depot->fClass, mimetype)) {
		depot->fFlag |= SLIM_DEPOT_PANEHAS_IMAGE;
		incl_pix = TPageDepot_FindInclusionForRequest(depot, SLIM_PAGEINCL_TYPE_IMAGE, url);
		err = SLIM_E_NOMEM;
		if (incl_pix) {
			remove_incl = slim_false;
			/* Ugh!: reuse inclusion on renovate */
			incl_pix = TPageDepot_RequestImage(depot, base_url, s, len);
		} else {
			remove_incl = slim_true;
			if (TBrowserPane_DisplayImage(pane)) {
				content = TContent_Duplicate(pane->fContent);
				if (content) {
					incl_pix = TPageDepot_MakeImageInclusion(depot, url, content, SLIM_FLAG_NONE);
					if (incl_pix == slim_pix_nil)
						TContent_Close(content);
				}
			} else {
				incl_pix = TPageDepot_MakeImageInclusion(depot, url, slim_nil, SLIM_FLAG_NONE);
			}
		}
		if (incl_pix) {
			in_box->uImageElement.fPageImage =
				TPageDepot_NewPageImageWithInclusion(depot, incl_pix, slim_pix_nil, in_pix, slim_false);
			if (in_box->uImageElement.fPageImage) {
				err = SLIM_E_OK;
			} else if (remove_incl) {
				TPageDepot_TidyInclusionPix(depot, incl_pix);
				TPageDepot_RemoveItem(depot, incl_pix);
			}
		}
	} else {
		depot->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
		if (TBrowserPane_EnableEmbed(pane)) {
			if (in_box->uObjectElement.u.fPageEmbed == slim_pix_nil) {
				in_box->uObjectElement.u.fPageEmbed = TPageDepot_NewPageEmbed(TPageMaker_PageDepot(self), in_pix);
				if (in_box->uObjectElement.u.fPageEmbed == slim_pix_nil)
					err = SLIM_E_NOMEM;
			}
			if (in_box->uObjectElement.u.fPageEmbed != slim_pix_nil) {		
				incl_pix = TPageDepot_FindInclusionForRequest(depot, SLIM_PAGEINCL_TYPE_NSP_STREAM, url);
				if (incl_pix) {
					/* Ugh!: reuse inclusion on renovate */
					err = TPageDepot_RequestNPStreamX(depot, base_url, s, len, mimetype, in_box->uObjectElement.u.fPageEmbed, &incl_pix);
					if (err == SLIM_E_INVAL)
						err = SLIM_E_OK;
				} else {
					content = TContent_Duplicate(pane->fContent);
					if (content){
						incl_pix = TPageDepot_MakeNPStreamInclusion(depot, url, content, in_box->uObjectElement.u.fPageEmbed);
						if(!incl_pix){
							TContent_Close(content);
							err = SLIM_E_NOMEM;
						}
					}else{
						err = SLIM_E_NOMEM;
					}
				}
			}
			in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_embed;
			state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
		}
	}
	TURLString_Delete(url);
exit:
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	if (err == SLIM_E_NOMEM)
		return err;
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareIMG(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box,
						  slim_int in_attr, slim_bool in_input, slim_pix *inout_page_image_pix)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TURLString base_url;
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_bool dirty;
#endif
	TPageImageInfo info;
	slim_pix incl_pix;
	slim_char *s;
	slim_int off, len, err, flag;
#ifdef SLIM_CONFIG_USE_WEBGL
	TPageImageElem *image;
#endif
	if (THTMLPageMaker_ParserIsObjectAny(self))
		return THTMLPageMaker_MakeInclusionForAnyParser(self, in_pix, in_box, in_attr);

	base_url = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, in_attr, &off, &len) || off < 0) {
		/* if no src is specified, just make page image by empty URL */
		/* this kind of img tag is used for placeholder for img.src = "xxxx" */
		if (*inout_page_image_pix != slim_pix_nil)
			return SLIM_E_OK;

		info.fBaseURL = base_url;
		info.fURL.s = slim_nil;
		info.fURL.len = -1;
		info.fOutlinePix = in_pix;
		info.fImageInput = in_input;
		*inout_page_image_pix = TPageDepot_NewPageImage(TPageMaker_PageDepot(self), &info);
		if (*inout_page_image_pix == slim_pix_nil)
			return SLIM_E_NOMEM;
		err = SLIM_E_OK;
	} else {
		s = TPageOutline_LockContentString(TPageMaker_PageOutline(self), off);
		flag = state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT ? SLIM_DEPOT_REQIMG_NEVER : SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_USE_WEBGL
		incl_pix = TPageDepot_RequestImageX(TPageMaker_PageDepot(self),
			TNetDoc_BaseURL(TPageMaker_NetDoc(self)), s, len, flag, &dirty);
#else
		incl_pix = TPageDepot_RequestImageX(TPageMaker_PageDepot(self),
			TNetDoc_BaseURL(TPageMaker_NetDoc(self)), s, len, flag);
#endif
		if (incl_pix) {
			if (*inout_page_image_pix != slim_pix_nil) {
				err = SLIM_E_OK;
			} else {
				*inout_page_image_pix = TPageDepot_NewPageImageWithInclusion(
					TPageMaker_PageDepot(self), incl_pix, slim_pix_nil, in_pix, in_input);
#ifdef SLIM_CONFIG_USE_WEBGL
				if(dirty)
				{
					image=TPageDepot_LocateItem(TPageMaker_PageDepot(self), *inout_page_image_pix);
					image->fBase.fPageImageFlag|=SLIM_PAGEIMAGE_DIRTY;
					TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), *inout_page_image_pix);
				}
#endif
				if (*inout_page_image_pix) {
					err = SLIM_E_OK;
				} else {
					err = SLIM_E_NOMEM;
					if (TPageDepot_FirstChild(TPageMaker_PageDepot(self), incl_pix) == slim_pix_nil) {
						TPageDepot_TidyInclusionPix(TPageMaker_PageDepot(self), incl_pix);
						TPageDepot_RemoveItem(TPageMaker_PageDepot(self), incl_pix);
						incl_pix = slim_pix_nil;
					}
				}
			}
		} else {
			err = SLIM_E_NOMEM;
		}
		TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	}
	if (err == SLIM_E_NOMEM)
		return err;
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareINPUT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_char *s;
	slim_int off, len, type;

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len))
		return SLIM_E_OK;
	s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), off);
	type = slim_www_read_html_input_type(s, len);
	TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
	if (type != SLIM_PAGEINPUT_IMAGE)
		return SLIM_E_OK;
	return THTMLPageMaker_PrepareIMG(self, in_pix, in_box,
		SLIM_TKID_HTAT_src, slim_true, &in_box->uInputElement.fPageImage);
}

static slim_int
THTMLPageMaker_PrepareNPStream(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box,
	slim_pix in_page_embed_pix, slim_int in_mimetype, slim_int in_attr)
{
	slim_int off, len, err;
	slim_char *s;
	slim_pix incl_pix;
	TPageDepot *depot;
	TPageEmbed *page_embed;
	depot = THTMLPageMaker_PageDepot(self);

	page_embed = TPageDepot_LocateItem(depot, in_page_embed_pix);
	if (page_embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_INHIBIT_REQUEST) {
		TPageDepot_UnlocateItem(depot, in_page_embed_pix);
		return SLIM_E_OK;
	}
	page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_INHIBIT_REQUEST;
	TPageDepot_UnlocateItem(depot, in_page_embed_pix);

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, in_attr, &off, &len) || off < 0)
		return SLIM_E_OK;
	s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), off);
	err = TPageDepot_RequestNPStreamX(depot, TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
		s, len, in_mimetype, in_page_embed_pix, &incl_pix);
	TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));

	if (err != SLIM_E_OK && err != SLIM_E_INVAL)
		return err;
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareEMBED(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_char *s;
	slim_int off, len, mimetype;

	if (in_box->uEmbedElement.fPageEmbed == slim_pix_nil) {
		in_box->uEmbedElement.fPageEmbed = TPageDepot_NewPageEmbed(TPageMaker_PageDepot(self), in_pix);
		if (in_box->uEmbedElement.fPageEmbed == slim_pix_nil)
			return SLIM_E_NOMEM;
	}
	if (state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT)
		return SLIM_E_OK;

	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len) && off >= 0){
		s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), off);
		mimetype = MIMEInfo_IDFindSS(THTMLPageMaker_MIMEInfoClass(self), s, len);
		TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
	} else {
		mimetype = SLIM_MIME_UNKNOWN;
	}
	return THTMLPageMaker_PrepareNPStream(self, in_pix, in_box, in_box->uEmbedElement.fPageEmbed, mimetype, SLIM_TKID_HTAT_src);
}

static slim_int
THTMLPageMaker_PreparePROGRESS(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageDepot *depot = TPageMaker_PageDepot(self);

	if (in_box->uProgElement.fPageProg == slim_pix_nil) {
		in_box->uProgElement.fPageProg = TPageDepot_NewPageProg(depot);
		if (in_box->uProgElement.fPageProg == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareAPPLET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TBrowser *browser = TPageMaker_Browser(self);
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_split_ss type_ss;
	slim_pix pix;

	if (in_box->uAppletElement.fPageEmbed == slim_pix_nil) {
		in_box->uAppletElement.fPageEmbed = TPageDepot_NewPageEmbed(TPageMaker_PageDepot(self), in_pix);
		if (in_box->uEmbedElement.fPageEmbed == slim_pix_nil)
			return SLIM_E_NOMEM;
	}
	if (state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT)
		return SLIM_E_OK;

	type_ss.s = MIMEInfo_IDToCS(&browser->fMIMEInfoClass, SLIM_MIME_APPLICATION_X_JAVA);
	type_ss.len = slim_strlen(type_ss.s);
	pix = TNSPlugin_FindClass(&browser->fNSPlugin, &type_ss, slim_nil, slim_nil, slim_nil);
	if (pix != slim_pix_nil) {
		THTMLPageMaker_PageDepot(self)->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
		if (TBrowserPane_EnableEmbed(self->fBase.fPane)) {
			in_box->uAppletElement.fEnable = slim_true;
			state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
		}
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareOBJECT_CallHelper(THTMLPageMaker *self,  slim_pix in_pix, THTMLBox *in_box, slim_int in_mimetype)
{
	TContentRequest req;
	slim_int flag, err, chset;
	TURLString url;
	slim_char *str;
	slim_offlen data;

	if(!(THTMLPageMaker_Class(self)->fFlag & SLIM_HTMLMAKER_FLAG_ALLOWHELPEROBJECT)){
		return SLIM_E_NOTFOUND;
	}

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_data, &data.off, &data.len) || data.off < 0)
		return SLIM_E_NOTFOUND;
	chset = TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self));
	str = TPageOutline_LockContentString(TPageMaker_PageOutline(self), data.off);
	err = slim_www_make_html_url(TNetDoc_BaseURL(TPageMaker_NetDoc(self)), str, data.len, chset, &TPageMaker_Browser(self)->fURLSchemeInfoClass, self->fBase.fPane, &url, &chset);
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	if(err != SLIM_E_OK)
		return err;

	flag = SLIM_FLAG_NONE;
	flag |= TBrowserPane_CacheMode(TPageMaker_Pane(self));
	flag |= SLIM_CONTENT_BY_INCLUSION;
	err = TContentRequest_I18NInitializeUS(&req, &TPageMaker_Browser(self)->fContentClass,
		flag, SLIM_CONTENT_METHOD_GET, TBrowserPane_URL(TPageMaker_Pane(self)),
		url, chset, TPageMaker_Pane(self)->fContent);
	TURLString_Delete(url);
	if(err != SLIM_E_OK){
		TContentRequest_Finalize(&req);
		return err;
	}
	TBrowserPane_InitContentRequest(TPageMaker_Pane(self), &req);
	err = ContentHandler_OpenContentAndHandleIt(
		&TPageMaker_Browser(self)->fContentHandlerClass, &req, in_mimetype);
	TContentRequest_Finalize(&req);
	return err;
}

static slim_int
THTMLPageMaker_PrepareOBJECT_ImageIncl(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageDepot *depot;
	TPageInclusion_Image *image_incl;
	slim_int err;
	slim_pix incl_pix;
	slim_bool canceled, wait_for_reply;

	if (in_box->uObjectElement.fObjectType != 0 &&
		in_box->uObjectElement.fObjectType != SLIM_TKID_HTEL_img) {
		/* Ugh!: remove PageFrame or PageEmbed */
		in_box->uObjectElement.fObjectType = 0;
		in_box->uObjectElement.u.fPageImage = slim_pix_nil;
	}

	depot = THTMLPageMaker_PageDepot(self);
	err = THTMLPageMaker_PrepareIMG(self, in_pix, in_box, SLIM_TKID_HTAT_data, slim_false, &in_box->uObjectElement.u.fPageImage);
	if (err == SLIM_E_OK && in_box->uObjectElement.u.fPageImage != slim_pix_nil) {
		incl_pix = TPageDepot_ParentItem(depot, in_box->uObjectElement.u.fPageImage);
		image_incl = TPageDepot_LocateItem(depot, incl_pix);
		wait_for_reply = TPageInclusion_IsWaitForReply(&image_incl->fBase);
		canceled = (image_incl->fBase.fContent == slim_nil && image_incl->fState != SLIM_IMAGEINC_NEEDOPEN);
		TPageDepot_UnlocateItem(depot, incl_pix);
		if (wait_for_reply)
			return SLIM_E_WOULDBLOCK;
		if (canceled)
			return SLIM_E_OK;
	}
	if (err != SLIM_E_WOULDBLOCK) {
		in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_img;
		state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
	}
	return err;
}

static slim_int
THTMLPageMaker_PrepareOBJECT_IFRAME(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_int err;

	if (in_box->uObjectElement.fObjectType != 0 &&
		in_box->uObjectElement.fObjectType != SLIM_TKID_HTEL_iframe) {
		/* Ugh!: remove PageImage or PageEmbed */
		in_box->uObjectElement.fObjectType = 0;
		in_box->uObjectElement.u.fPageFrame = slim_pix_nil;
	}

	err = THTMLPageMaker_PrepareFRAME(self, in_pix, in_box, &in_box->uObjectElement.u.fPageFrame, slim_true);
	if (err != SLIM_E_WOULDBLOCK) {
		in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_iframe;
		state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
	}
	return err;
}

static slim_int
THTMLPageMaker_PrepareOBJECT_NPStreamIncl(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box,
										  slim_int in_specified_mimetype)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageDepot *depot;
	TPageInclusion *incl;
	TPageEmbed *page_embed;
	slim_int err;
	slim_pix incl_pix;
	slim_bool canceled, wait_for_reply;

	depot = THTMLPageMaker_PageDepot(self);

	if (in_box->uObjectElement.fObjectType != 0 &&
		in_box->uObjectElement.fObjectType != SLIM_TKID_HTEL_embed) {
		/* Ugh!: remove PageImage or PageFrame */
		in_box->uObjectElement.fObjectType = 0;
		in_box->uObjectElement.u.fPageEmbed = slim_pix_nil;
	}

	if (in_box->uObjectElement.u.fPageEmbed == slim_pix_nil) {
		in_box->uObjectElement.u.fPageEmbed = TPageDepot_NewPageEmbed(depot, in_pix);
		if (in_box->uObjectElement.u.fPageEmbed == slim_pix_nil)
			return SLIM_E_NOMEM;
	}
	err = THTMLPageMaker_PrepareNPStream(self, in_pix, in_box, in_box->uObjectElement.u.fPageEmbed, in_specified_mimetype, SLIM_TKID_HTAT_data);
	if (err == SLIM_E_OK) {
		page_embed = TPageDepot_LocateItem(depot, in_box->uObjectElement.u.fPageEmbed);
		incl_pix = page_embed->fNPStreamInclusionPix;
		TPageDepot_UnlocateItem(depot, in_box->uObjectElement.u.fPageEmbed);
	} else {
		incl_pix = slim_pix_nil;
	}
	if (incl_pix) {
		incl = TPageDepot_LocateItem(depot, incl_pix);
		wait_for_reply = TPageInclusion_IsWaitForReply(incl);
		canceled = (incl->fContent == slim_nil);
		TPageDepot_UnlocateItem(depot, incl_pix);
		if (wait_for_reply)
			return SLIM_E_WOULDBLOCK;
		if (canceled)
			return SLIM_E_OK;
		err = SLIM_E_OK;
	}
	if (err != SLIM_E_WOULDBLOCK) {
		in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_embed;
		state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
	}
	return err;
}

static slim_int
THTMLPageMaker_PrepareOBJECT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_int type;
	slim_char *s;
	slim_int off, len, err;
/* #ifdef SLIM_CONFIG_USE_HBBTV
	slim_bool found;
#else */
	slim_pix pix;
	slim_bool found, available, ready;
/* #endif */
	slim_offlen type_attr, class_attr, data_attr;
	slim_split_ss type_ss, src_ss, class_ss;
	TPageDepot *depot;
#if defined STB_PATCHES_128 || defined STB_PATCHES_129
	slim_split_ss codetype_ss;
	slim_pix type_pix;
	codetype_ss.s = slim_nil;
#endif
	type_ss.s = slim_nil;
	type_attr.off = -1;
	class_attr.off = -1;
	class_attr.len = 0;
	data_attr.off = -1;
	data_attr.len = 0;
	type_attr.len = 0;

	if (state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT)
		return SLIM_E_OK;
	if (THTMLPageMaker_ParserIsObjectAny(self))
		return THTMLPageMaker_MakeInclusionForAnyParser(self, in_pix, in_box, SLIM_TKID_HTAT_data);

	depot = THTMLPageMaker_PageDepot(self);

	type = SLIM_MIME_UNCERTAIN;
	found = slim_false;
	s = TPageOutline_LocateContentString(THTMLPageMaker_PageOutline(self), 0);
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_classid, &off, &len) && off >= 0){
		/* classid attribute */
		class_attr.off = off;
		class_attr.len = len;
		SLIM_SPLIT_SS_SET(class_ss, s + class_attr.off, class_attr.len);
		found = TNSPlugin_FindClass(&self->fBase.fPane->fClass->fBrowser->fNSPlugin, slim_nil, &class_ss, slim_nil, slim_nil) != slim_pix_nil;
	}
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len) && off >= 0){
		/* type attribute */
#ifdef STB_PATCHES_129
		SLIM_SPLIT_SS_SET(type_ss, s + off, len);
#else
		type_attr.off = off;
		type_attr.len = len;
#endif /* STB_PATCHES_129 */
		type = MIMEInfo_IDFindSS(THTMLPageMaker_MIMEInfoClass(self), s + off, len);
	} else {
#ifdef STB_PATCHES_128
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_codetype, &off, &len) && off >= 0){
			/* codetype attribute */
#ifdef STB_PATCHES_129
			SLIM_SPLIT_SS_SET(codetype_ss, s + off, len);
#endif /* STB_PATCHES_129 */
			type = MIMEInfo_IDFindSS(THTMLPageMaker_MIMEInfoClass(self), s + off, len);
		} 
#endif /* STB_PATCHES_128 */
	}

/*
	This part allow to use external plugin whose mimetype is unknown to Netront.
	It is specific to STB profile.
	On EBL standard it is not needed.
*/
#ifdef STB_PATCHES_129
	if(type_ss.s  || class_ss.s) {
		found =  (TNSPlugin_FindClass(&self->fBase.fPane->fClass->fBrowser->fNSPlugin, &type_ss, &class_ss, slim_nil, &type_pix) != slim_pix_nil);
#ifdef STB_PATCHES_128 
		if (!found && codetype_ss.s)
			found = (TNSPlugin_FindClass(&self->fBase.fPane->fClass->fBrowser->fNSPlugin, &codetype_ss, &class_ss, slim_nil, &type_pix) != slim_pix_nil);
#endif
	}
#endif /* STB_PATCHES_128 || STB_PATCHES_129 */

	TPageOutline_UnlocateContentString(THTMLPageMaker_PageOutline(self));
	if (found) {
		depot->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
		if (TBrowserPane_EnableEmbed(self->fBase.fPane))
			return THTMLPageMaker_PrepareOBJECT_NPStreamIncl(self, in_pix, in_box, type);
	}
	if (type == SLIM_MIME_UNKNOWN) {
		return SLIM_E_OK;
	}
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_data, &off, &len) && off >= 0) {
		data_attr.off = off;
		data_attr.len = len;
	} 
/* #if !defined SLIM_CONFIG_USE_HBBTV /* Ugh!: ignore content check */
	if (TBrowserPane_EnableReqUncertainIncl(self->fBase.fPane)
		&& data_attr.off >= 0) {
		/* request data and check content type of it */
		s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), data_attr.off);
		err = TPageDepot_RequestObject(depot, TNetDoc_BaseURL(TPageMaker_NetDoc(self)), s, data_attr.len, &pix);
		TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
		if (err == SLIM_E_NOMEM)
			return err;
		if (err == SLIM_E_INVAL)
			return SLIM_E_OK;
		if (type == SLIM_MIME_UNCERTAIN) {
			ready = TPageDepot_InclusionCheckDoneOrTypeAvail(depot, pix, &type, &available);
		} else {
			ready = TPageDepot_InclusionCheckDoneOrTypeAvail(depot, pix, slim_nil, &available);
		}
		if (!ready) {
			if (in_box->uObjectElement.u.fPageStandBy == slim_pix_nil) {
				in_box->uObjectElement.u.fPageStandBy = TPageDepot_NewPageStandBy(depot, pix, in_pix);
			}
			if (in_box->uObjectElement.u.fPageStandBy == slim_pix_nil)
				return SLIM_E_NOMEM;
			in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_object;
			in_box->uObjectElement.fInPageStandBy = slim_true;
			state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
			return SLIM_E_OK;
		}
		if (!available)
			return SLIM_E_OK;
	}
/* #endif /* ! SLIM_CONFIG_USE_HBBTV */
	if (type == SLIM_MIME_UNCERTAIN)
		return SLIM_E_OK;
	/* Ugh!: use preference and config */
	if (PageDepot_FindImageDecoder(depot->fClass, type)) {
		depot->fFlag |= SLIM_DEPOT_PANEHAS_IMAGE;
		if (TBrowserPane_DisplayImage(TPageMaker_Pane(self)))
			return THTMLPageMaker_PrepareOBJECT_ImageIncl(self, in_pix, in_box);
	}
	if (type == SLIM_MIME_TEXT_HTML) {
		if (TBrowserPane_EnableIFrame(TPageMaker_Pane(self)))
			return THTMLPageMaker_PrepareOBJECT_IFRAME(self, in_pix, in_box);
		return SLIM_E_OK;
	} else {
		s = TPageOutline_LocateContentString(THTMLPageMaker_PageOutline(self), 0);
		if (type_attr.off >= 0) {
			SLIM_SPLIT_SS_SET(type_ss, s + type_attr.off, type_attr.len);
		} else {
			type_ss.s = MIMEInfo_IDToCS(&self->fBase.fPane->fClass->fBrowser->fMIMEInfoClass, type);
			type_ss.len = slim_strlen(type_ss.s);
		}
		if (data_attr.off >= 0) {
			SLIM_SPLIT_SS_SET(src_ss, s + data_attr.off, data_attr.len);
		} else {
			SLIM_SPLIT_SS_SET(src_ss, slim_nil, 0);
		}
		if (class_attr.off >= 0) {
			SLIM_SPLIT_SS_SET(class_ss, s + class_attr.off, class_attr.len);
		} else {
			SLIM_SPLIT_SS_SET(class_ss, slim_nil, 0);
		}
		found = TNSPlugin_FindClass(&self->fBase.fPane->fClass->fBrowser->fNSPlugin, &type_ss, &class_ss, &src_ss, slim_nil) != slim_pix_nil;
		TPageOutline_UnlocateContentString(THTMLPageMaker_PageOutline(self));
		if (found) {
			depot->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
			if (TBrowserPane_EnableEmbed(self->fBase.fPane))
				return THTMLPageMaker_PrepareOBJECT_NPStreamIncl(self, in_pix, in_box, SLIM_MIME_UNKNOWN);
		}
	}
	/* open content and call helper application */
	err = THTMLPageMaker_PrepareOBJECT_CallHelper(self, in_pix, in_box, type);
	if (err == SLIM_E_OK) {
		in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_object;
		SLIM_ASSERT(in_box->uObjectElement.u.fPageStandBy == slim_pix_nil);
		in_box->uObjectElement.u.fPageStandBy = slim_pix_nil; /* for safety */
		state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
		return SLIM_E_OK;
	}
	if (err == SLIM_E_NOMEM)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_int
THTMLPageMaker_PrepareMEDIA(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uMediaElement.fBase.fPageEmbed == slim_pix_nil) {
		in_box->uMediaElement.fBase.fPageEmbed = TPageDepot_NewPageEmbed(TPageMaker_PageDepot(self), in_pix);
		if (in_box->uMediaElement.fBase.fPageEmbed == slim_pix_nil)
			return SLIM_E_NOMEM;
	}

	if (state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT)
		return SLIM_E_OK;

	state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
	in_box->uMediaElement.fState = SLIM_HTMLBOX_MEDIA_STATE_PREPARED;

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

static slim_int
THTMLPageMaker_PrepareSTYLE(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_pix  page_style_pix = slim_pix_nil, body_pix;
	slim_int media_types, flag, err = SLIM_E_OK;
	slim_bool inbody, css = slim_true;
	TFixedString title = slim_nil;

	if (in_box->uStyleElement.fPageStyle == slim_pix_nil) {
		if (!TPageDepot_ReadHTMLStyleAttribute(depot, in_pix, &css, &media_types, &title, &flag))
			err = SLIM_E_NOMEM;

		if (css && err != SLIM_E_NOMEM) {
			body_pix = TPageOutline_FindHTMLBodyElement(outline);
			inbody = (in_pix != body_pix) && TPageOutline_IsAncestorOf(outline, body_pix, in_pix);
			if (inbody)
				flag |= SLIM_PAGESTYLE_FLAG_INBODY;
			err = TPageDepot_RequestEmbeddedStyle(depot, in_pix, media_types, title, flag, &page_style_pix);
		}
		if (err != SLIM_E_NOMEM) {
			in_box->uStyleElement.fPageStyle = page_style_pix;
		}
		if (title)
			TFixedString_Delete(title);
	}
	
	return err;	
}

#ifdef SLIM_CONFIG_USE_CANVAS
void
HTMLPageMaker_GetCANVASWidthHeightValue(slim_char *in_value, slim_int in_value_len, slim_int in_default_value, slim_int *out_value)
{
	slim_int n;
	slim_bool percent;

	n = in_default_value;
	if (slim_www_read_width_height(in_value, in_value_len, slim_false, &n, &percent)) {
		if (percent || n <= 0) {
			/* set default again */
			n = in_default_value;
		}
		if(n>SLIM_EDITOR_MAX_CANVAS_SIZE)
			n = in_default_value;
	}

	*out_value = n;
}

static void
THTMLPageMaker_GetCANVASWidthHeight(THTMLPageMaker *self, THTMLBox *in_box, slim_int in_default_value, slim_int in_tkid, slim_int *out_value)
{
	slim_char *s;
	slim_int off, slen;

	*out_value = in_default_value;
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, in_tkid, &off, &slen)) {
		s = TPageOutline_LocateContentString(THTMLPageMaker_PageOutline(self), off);
		HTMLPageMaker_GetCANVASWidthHeightValue(s, slen, in_default_value, out_value);
		TPageOutline_UnlocateContentString(THTMLPageMaker_PageOutline(self));
	}
}

slim_int
THTMLPageMaker_PrepareCANVASX(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_create_element)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_int err, width, height;

	if (!TBrowserPane_EnableCanvasElement(self->fBase.fPane)) {
		return SLIM_E_OK;
	}

	if (in_box->uCanvasElement.fPageCanvas == slim_pix_nil) {
		/* PageCanvas is not created */
		in_box->uCanvasElement.fPageCanvas = TPageDepot_NewPageCanvas(depot);
		if (in_box->uCanvasElement.fPageCanvas == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
		err = TPageDepot_NewWWWCanvas(depot, in_box->uCanvasElement.fPageCanvas);
		if (err == SLIM_E_NOMEM) {
			TPageDepot_RemoveItem(depot, in_box->uCanvasElement.fPageCanvas);
			in_box->uCanvasElement.fPageCanvas = slim_pix_nil;
			return SLIM_E_NOMEM;
		}
		THTMLPageMaker_GetCANVASWidthHeight(self, in_box, SLIM_EDITOR_DEFAULT_CANVAS_WIDTH, SLIM_TKID_HTAT_width, &width);
		THTMLPageMaker_GetCANVASWidthHeight(self, in_box, SLIM_EDITOR_DEFAULT_CANVAS_HEIGHT, SLIM_TKID_HTAT_height, &height);
		TPageDepot_SetCanvasSize(depot, in_box->uCanvasElement.fPageCanvas, width, height);
	}
	if (state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT)
		return SLIM_E_OK;
	if (in_create_element)
		return SLIM_E_OK;
	state->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;
	in_box->uCanvasElement.fReplaced = slim_true;
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareCloseCANVAS(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uCanvasElement.fReplaced) {
		SLIM_ASSERT(state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT);
		state->fStateFlag &= ~SLIM_HTMLMAKER_PREPARE_INOBJECT;
	}
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_CANVAS */

slim_int
THTMLPageMaker_PreparePageScript(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TBrowserPane *pane = self->fBase.fPane;
	TPageDepot *depot = TBrowserPane_PageDepot(pane);
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TURLString url;
	slim_pix inclusion_pix;
	slim_int err, value_off, value_len;
	slim_char *value_s;

	if (in_box->uScriptElement.fPageScript == slim_pix_nil) {
		in_box->uScriptElement.fPageScript = TPageDepot_NewPageScript(depot, in_outline_pix);
		if (in_box->uScriptElement.fPageScript == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
	}
	if (!TPageOutline_CheckHTMLScriptType(outline, in_outline_pix) ||
		TPageDepot_CheckInhibitScript(depot)) {
		TPageDepot_SetPageScriptContent(depot, in_box->uScriptElement.fPageScript, SLIM_FLAG_NONE, slim_pix_nil);
	} else {
		url = slim_nil;
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &value_off, &value_len) && (value_len >= 0)) {
			value_s = TPageOutline_LockContentString(outline, value_off);
			err = slim_www_make_html_url(TNetDoc_BaseURL(netdoc), value_s, value_len, TPageOutline_ContentStringCharSet(outline),
				&TBrowserPane_Browser(pane)->fURLSchemeInfoClass, pane, &url, slim_nil);
			TPageOutline_UnlockContentString(outline);
			if (err != SLIM_E_OK) {
				if (err == SLIM_E_NOMEM) {
					return SLIM_E_NOMEM;
				}
				url = slim_nil;
			}
		}
		if (url == slim_nil) {
			TPageDepot_SetPageScriptContent(depot, in_box->uScriptElement.fPageScript, SLIM_PAGESCRIPT_FLAG_EMBEDDED, slim_pix_nil);
		} else {
			err = TPageDepot_RequestIncludeScript(depot, url, &inclusion_pix);
			TURLString_Delete(url);
			switch (err) {
			case SLIM_E_OK:
				TPageDepot_SetPageScriptContent(depot, in_box->uScriptElement.fPageScript, SLIM_PAGESCRIPT_FLAG_EXTERNAL, inclusion_pix);
				break;
			default:
				/* script is disabled */
				TPageDepot_SetPageScriptContent(depot, in_box->uScriptElement.fPageScript, SLIM_FLAG_NONE, slim_pix_nil);
				break;
			case SLIM_E_NOMEM:
				return SLIM_E_NOMEM;
			}
		}
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareSCRIPT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageDepot *depot;
	TNetDoc *netdoc;
	slim_int err, off, len;

	if (in_box->uScriptElement.fScriptFlag & SLIM_HTMLBOX_SCRIPT_FLAG_EXECUTED)
		return SLIM_E_OK;
	in_box->uScriptElement.fScriptFlag |= SLIM_HTMLBOX_SCRIPT_FLAG_EXECUTED;

	err = THTMLPageMaker_PreparePageScript(self, in_pix, in_box);
	if (err == SLIM_E_NOMEM) {
		return err;
	}
	netdoc = self->fBase.fNetDoc;
	if ((netdoc->fScriptType & SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_READY) 
			&& (netdoc->fAppendScriptElement == in_pix) 
			&& !(THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &off, &len) && len > 0)) {
		/* The script is called before DocDone */
		err = TNetDoc_NewPageThreadInInterrupt(netdoc, in_box->uScriptElement.fPageScript, netdoc->fCurrentEventScript);
		if (err == SLIM_E_OK) {
			netdoc->fScriptType = SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_INTERRPUTED;
		} else {
			netdoc->fScriptType = SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_ERROR;
		}
	} else {
		/* The script is called after DocDone */
		depot = THTMLPageMaker_PageDepot(self);
		err = TPageDepot_NewPageThread_Element(depot, SLIM_FLAG_NONE, in_box->uScriptElement.fPageScript, slim_pix_nil, slim_nil);
	}
	if (err != SLIM_E_NOMEM)
		err = SLIM_E_OK;
	return err;
}

slim_int
THTMLPageMaker_PrepareOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	switch (info->fBase.fID){
	case SLIM_TKID_HTEL_img:
		return THTMLPageMaker_PrepareIMG(self, in_pix, in_box,
			SLIM_TKID_HTAT_src, slim_false, &in_box->uImageElement.fPageImage);
	case SLIM_TKID_HTEL_input:
		return THTMLPageMaker_PrepareINPUT(self, in_pix, in_box);
	case SLIM_TKID_HTEL_embed:
		return THTMLPageMaker_PrepareEMBED(self, in_pix, in_box);
	case SLIM_TKID_HTEL_applet:
		return THTMLPageMaker_PrepareAPPLET(self, in_pix, in_box);
	case SLIM_TKID_HTEL_frameset:
		return THTMLPageMaker_PrepareFRAMESET(self, in_pix, in_box, &in_box->uFrameSetElement.fPageFrameSet);
	case SLIM_TKID_HTEL_frame:
		return THTMLPageMaker_PrepareFRAME(self, in_pix, in_box, &in_box->uFrameElement.fPageFrame, slim_false);
	case SLIM_TKID_HTEL_iframe:
		return THTMLPageMaker_PrepareFRAME(self, in_pix, in_box, &in_box->uFrameElement.fPageFrame, slim_true);
	case SLIM_TKID_HTEL_object:
		return THTMLPageMaker_PrepareOBJECT(self, in_pix, in_box);
	case SLIM_TKID_HTEL_bgsound:
		if (THTMLPageMaker_Class(self)->fFlag & SLIM_HTMLMAKER_FLAG_BGSOUND_ENABLED) {
			return THTMLPageMaker_PrepareOpenBGSound(self, in_pix, in_box);
		}
		break;
	case SLIM_TKID_HTEL_script:
		return THTMLPageMaker_PrepareSCRIPT(self, in_pix, in_box);
	case SLIM_TKID_HTEL_progress:
		return THTMLPageMaker_PreparePROGRESS(self, in_pix, in_box);
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
		return THTMLPageMaker_PrepareCANVAS(self, in_pix, in_box);
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
		return THTMLPageMaker_PrepareMEDIA(self, in_pix, in_box);
#endif /* SLIM_CONFIG_USE_MEDIA */
	case SLIM_TKID_HTEL_style:
		return THTMLPageMaker_PrepareSTYLE(self, in_pix, in_box);
	default:
		break;
	}

	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_PrepareCloseOBJECT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uObjectElement.fObjectType != 0) {
		SLIM_ASSERT(state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT);
		state->fStateFlag &= ~SLIM_HTMLMAKER_PREPARE_INOBJECT;
		if (in_box->uObjectElement.fObjectType == SLIM_TKID_HTEL_iframe) {
			return THTMLPageMaker_PrepareCloseFRAME(self, in_pix, in_box, in_box->uObjectElement.u.fPageFrame);
		}
	}
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_int
THTMLPageMaker_PrepareCloseMEDIA(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_PREPARED) {
		SLIM_ASSERT(state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT);
		state->fStateFlag &= ~SLIM_HTMLMAKER_PREPARE_INOBJECT;
	}
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

static slim_int
THTMLPageMaker_PrepareCloseAPPLET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uAppletElement.fEnable) {
		SLIM_ASSERT(state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT);
		state->fStateFlag &= ~SLIM_HTMLMAKER_PREPARE_INOBJECT;
	}
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_PrepareCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	switch (info->fBase.fID) {
	case SLIM_TKID_HTEL_object:
		return THTMLPageMaker_PrepareCloseOBJECT(self, in_pix, in_box);
	case SLIM_TKID_HTEL_applet:
		return THTMLPageMaker_PrepareCloseAPPLET(self, in_pix, in_box);
	case SLIM_TKID_HTEL_frameset:
		return THTMLPageMaker_PrepareCloseFRAMESET(self, in_pix, in_box, in_box->uFrameSetElement.fPageFrameSet);
	case SLIM_TKID_HTEL_frame:
	case SLIM_TKID_HTEL_iframe:
		return THTMLPageMaker_PrepareCloseFRAME(self, in_pix, in_box, in_box->uFrameElement.fPageFrame);
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
		return THTMLPageMaker_PrepareCloseCANVAS(self, in_pix, in_box);
#endif
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
		return THTMLPageMaker_PrepareCloseMEDIA(self, in_pix, in_box);
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
		break;
	}

	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_ProgressPrepare(THTMLPageMaker *self, slim_int in_stay_time)
{
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix pix, to_pix;
	slim_int dir, to_dir, err, t;
	slim_bool need_continue;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
	slim_bool check = slim_false, is_yield = THTMLPageMaker_IsYielded(self);
#endif

	TPageOutline_Readable(outline, &to_pix, &to_dir);
	SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), to_pix));

	t = slimGetTickCount();
	need_continue = (in_stay_time != 0);
	do {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (need_continue && !check) {
			check = ((loop & SLIM_TICKYIELD_MASK) == 0);
			loop++;
		}
#endif
		if (TPageOutlineTraverse_Visited(&state->fTraversePrepare, to_pix, to_dir))
			return slim_true;
		if (state->fPartialEndPix) {
			if (TPageOutlineTraverse_Visited(&state->fTraversePrepare, state->fPartialEndPix, SLIM_UP))
				return slim_true;
		}
		TPageOutlineTraverse_Next(&state->fTraversePrepare, outline, &pix, &dir);

		err = THTMLBoxHandlers_HandleNode(&THTMLPageMaker_Class(self)->fPrepareHandlers, self, pix, dir);
		switch (err){
		case SLIM_E_NOMEM:
		case SLIM_E_GENERIC:
			return slim_false;
		case SLIM_E_WOULDBLOCK:
			/* process again later */
			state->fTraversePrepare.fVisited = slim_false;
			return slim_true;
		default:
			if (!THTMLPageMaker_IsCheckStopped(state)){
				state->fCheckableBoxPix = pix;
				state->fCheckableBoxDir = dir;
			}
			break;
		}
		if (TPageOutlineTraverse_Visited(&state->fTraversePrepare,
					TPageOutline_Root(TPageMaker_PageOutline(self)), SLIM_UP))
			return slim_true;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_stay_time < 0)
			continue;
		if (in_stay_time == 0 || is_yield)
			break;
		if (!check)
			continue;
		is_yield = slimIsYielding();
		if (is_yield) {
			THTMLPageMaker_SetIsYielded(self, slim_true);
			break;
		}
		if (slimGetTickCount() - t >= in_stay_time)
			break;
		check = slim_false;
#else
		need_continue = in_stay_time < 0 || (slimGetTickCount() - t < in_stay_time && !slimIsYielding());
#endif
	} while (need_continue);
	return slim_true;
}

static slim_int
THTMLPageMaker_CheckIMG(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_image_pix)
{
	slim_int off, len;
	slim_bool image_size_ready, b;

	if (THTMLPageMaker_BrowserPref(self)->fIncrementalReflow)
		return SLIM_E_OK;
	b = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_width, &off, &len) && (off >= 0);
	b = b && THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_height, &off, &len) && (off >= 0);
	image_size_ready = TPageDepot_ImageSizeReady(THTMLPageMaker_PageDepot(self), in_page_image_pix);
	image_size_ready = image_size_ready || b;
	if (!image_size_ready)
		return SLIM_E_WOULDBLOCK;
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_CheckINPUT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_char *s;
	slim_int off, len, type;

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len))
		return SLIM_E_OK;
	s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), off);
	type = slim_www_read_html_input_type(s, len);
	TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
	if (type != SLIM_PAGEINPUT_IMAGE)
		return SLIM_E_OK;
	return THTMLPageMaker_CheckIMG(self, in_pix, in_box, in_box->uInputElement.fPageImage);
}

static slim_int
THTMLPageMaker_CheckSTYLE(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_int err;

	if (TBrowserPane_PreliminaryStyle(TPageMaker_Pane(self)))
		return SLIM_E_OK;

	err = TPageDepot_CheckPageStyle(TPageMaker_PageDepot(self), in_box->uStyleElement.fPageStyle);
	if (err == SLIM_E_OK)
		return SLIM_E_OK;
	return SLIM_E_WOULDBLOCK;
}

static slim_int
THTMLPageMaker_CheckLINK(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_int err;

	if (TBrowserPane_PreliminaryStyle(TPageMaker_Pane(self)))
		return SLIM_E_OK;

	err = TPageDepot_CheckPageStyle(TPageMaker_PageDepot(self), in_box->uLinkElement.fPageStyle);
	if (err == SLIM_E_OK)
		return SLIM_E_OK;
	return SLIM_E_WOULDBLOCK;
}

static slim_int
THTMLPageMaker_CheckLI(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TCSSLookUpCookie css_cookie;
	TStyleTuple *tuple;
	slim_pix image_incl_pix;
	slim_char *s;
	slim_int len, result;
	TPageDepot *depot;

	if (state->fStateFlag & SLIM_HTMLMAKER_CHECK_INOBJECT)
		return SLIM_E_OK;
	depot = THTMLPageMaker_PageDepot(self);
	if (TPageDepot_IsInvalidCSSStyle(depot, in_box->uElement.fStyle))
		return SLIM_E_OK;
	if (!TPageDepot_BeginCSSLookUpCookie(depot, in_box->uElement.fStyle, SLIM_CSS_PSEUDO_NONE,
										 &css_cookie))
		return SLIM_E_GENERIC;
	result = SLIM_E_OK;
	for (;;){
		tuple = (TStyleTuple *)TCSSLookUpCookie_LockNext(&css_cookie);
		if (tuple == slim_nil)
			break;
		if ((tuple->uObject.fName == SLIM_STYLE_NAME_LIST_STYLE_IMAGE) &&
			(tuple->uPointer.fEnum != SLIM_STYLE_ENUM_INHERIT) &&
			(tuple->uPointer.u.URL != slim_nil)	/* fEnum == NONE or fail to allocate memory for u.URL */
			){
			TURLString url = tuple->uPointer.u.URL;
			s = TURLString_Lock(url);
			len = TURLString_Length(url);
			image_incl_pix = TPageDepot_RequestImage(depot,
				TNetDoc_BaseURL(self->fBase.fNetDoc), s, len);
			TURLString_Unlock(url);
			TCSSLookUpCookie_Unlock(&css_cookie);
			if (image_incl_pix == slim_pix_nil) {
				result = SLIM_E_NOMEM;
				break;
			}
			if (THTMLPageMaker_BrowserPref(self)->fIncrementalReflow)
				break;
			if (!TPageDepot_ImageInclusionSizeReady(depot, image_incl_pix)) {
				result = SLIM_E_WOULDBLOCK;
				break;
			}
			break;
		}
		/* go on next */
		TCSSLookUpCookie_Unlock(&css_cookie);
	}
	TPageDepot_EndCSSLookUpCookie(depot, &css_cookie);
	return result;
}

static slim_int
THTMLPageMaker_CheckOBJECT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_open)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (!THTMLPageMaker_BrowserPref(self)->fIncrementalReflow
		&& in_box->uObjectElement.fObjectType == SLIM_TKID_HTEL_object
		&& in_box->uObjectElement.u.fPageStandBy != slim_pix_nil
		&& in_box->uObjectElement.fInPageStandBy) {
		return SLIM_E_WOULDBLOCK;
	}
	if (in_box->uObjectElement.fObjectType != 0) {
		if (in_open) {
			state->fStateFlag |= SLIM_HTMLMAKER_CHECK_INOBJECT;
			if (in_box->uObjectElement.fObjectType == SLIM_TKID_HTEL_img)
				return THTMLPageMaker_CheckIMG(self, in_pix, in_box, in_box->uObjectElement.u.fPageImage);
		} else {
			state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_INOBJECT;
		}
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_CheckAPPLET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_open)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uAppletElement.fEnable) {
		if (in_open)
			state->fStateFlag |= SLIM_HTMLMAKER_CHECK_INOBJECT;
		else
			state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_INOBJECT;
	}
	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_CheckEMBED(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_open)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_open)
		state->fStateFlag |= SLIM_HTMLMAKER_CHECK_INOBJECT;
	else
		state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_INOBJECT;
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_int
THTMLPageMaker_CheckMEDIA(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_open)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uMediaElement.fState == SLIM_HTMLBOX_MEDIA_STATE_PREPARED) {
		if (in_open)
			state->fStateFlag |= SLIM_HTMLMAKER_CHECK_INOBJECT;
		else
			state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_INOBJECT;
	}
	return SLIM_E_OK;
}
#endif

#ifdef SLIM_CONFIG_USE_CANVAS
static slim_int
THTMLPageMaker_CheckCANVAS(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_open)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (in_box->uCanvasElement.fReplaced) {
		if (in_open)
			state->fStateFlag |= SLIM_HTMLMAKER_CHECK_INOBJECT;
		else
			state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_INOBJECT;
	}
	return SLIM_E_OK;
}
#endif

static void
THTMLPageMaker_StylePrepare_BASEFONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TOutlineAttributesReader reader;
	slim_char *s;
	slim_int slen;
	TOutlineNameID *id;
	TColor color;

	if (!(state->fStateFlag & SLIM_HTMLMAKER_CHECK_INHEAD))
		return;

	TOutlineAttributesReader_Start(&reader, TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_color:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				state->fBasefontColor = color;
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);
}

slim_int
THTMLPageMaker_CheckOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_int err;
	slim_pix html_pix;
	THTMLBox *html_box;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	TPageDepot *depot = TPageMaker_PageDepot(self);

	if (info->fBase.fID == SLIM_TKID_HTEL_body){
		if (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) {
			err = TPageDepot_CheckStyleSheets(depot, slim_false);
			switch (err) {
			case SLIM_E_OK:
				depot->fInlineStyleCachingOutlinePix = slim_pix_nil;
				depot->fDepotFlag2 &= ~SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE;
				break;
			case SLIM_E_IOSLEEP:
				/* receiving external stylesheets -> pagemake only with UA and user stylesheets */
				break;
			default:
				return SLIM_E_WOULDBLOCK;
			}
		} else {
			err = TPageDepot_CheckStyleSheets(depot, slim_true);
			if (err != SLIM_E_OK)
				return SLIM_E_WOULDBLOCK;
		}
		html_pix = THTMLPageMaker_ParentItem(self, in_pix);
		html_box = THTMLPageMaker_LockItem(self, html_pix);
		if (!TPageDepot_IsInvalidCSSStyle(depot, html_box->uElement.fStyle)) {
			TCSSDict_ReduceLookupEntry(&depot->fCSSParser.fDict, html_box->uElement.fStyle);
			html_box->uElement.fStyle = slim_pix_nil;
		}
		err = TPageMaker_LookUpCSSStyle0(&self->fBase, html_pix, html_box->uElement.fBase.fAttrPix,
				&html_box->uElement.fStyle);
		THTMLPageMaker_UnlockItem(self, html_pix);
		if (err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		/* special case, add css rule for text, bgcolor, link, alink, vlink */
		THTMLPageMaker_StylePrepare_BODY(self, in_pix, in_box);
		depot->fFlag |= SLIM_DEPOT_ROOTELEM_LOOKEDUP;
	}

	if (!in_box->uElement.fStyle){
		err = TPageMaker_LookUpCSSStyle0(&self->fBase, in_pix, in_box->uElement.fBase.fAttrPix, &in_box->uElement.fStyle);
		if (err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
	}

	switch (info->fBase.fID){
	case SLIM_TKID_HTEL_head:
		state->fStateFlag |= SLIM_HTMLMAKER_CHECK_INHEAD;
		return SLIM_E_OK;
	case SLIM_TKID_HTEL_frameset:
		return THTMLPageMaker_CheckFRAMESET(self, in_pix, in_box, in_box->uFrameSetElement.fPageFrameSet);
	case SLIM_TKID_HTEL_img:
		return THTMLPageMaker_CheckIMG(self, in_pix, in_box, in_box->uImageElement.fPageImage);
	case SLIM_TKID_HTEL_input:
		return THTMLPageMaker_CheckINPUT(self, in_pix, in_box);
	case SLIM_TKID_HTEL_li:
		return THTMLPageMaker_CheckLI(self, in_pix, in_box);
	case SLIM_TKID_HTEL_basefont:
		THTMLPageMaker_StylePrepare_BASEFONT(self, in_pix, in_box);
		return SLIM_E_OK;
	case SLIM_TKID_HTEL_object:
		return THTMLPageMaker_CheckOBJECT(self, in_pix, in_box, slim_true);
	case SLIM_TKID_HTEL_applet:
		return THTMLPageMaker_CheckAPPLET(self, in_pix, in_box, slim_true);
	case SLIM_TKID_HTEL_embed:
		return THTMLPageMaker_CheckEMBED(self, in_pix, in_box, slim_true);
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
		return THTMLPageMaker_CheckMEDIA(self, in_pix, in_box, slim_true);
#endif
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
		return THTMLPageMaker_CheckCANVAS(self, in_pix, in_box, slim_true);
#endif
	default:
		return SLIM_E_OK;
	}
}

slim_int
THTMLPageMaker_CheckCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	switch (info->fBase.fID){
	case SLIM_TKID_HTEL_head:
		state->fStateFlag &= ~SLIM_HTMLMAKER_CHECK_INHEAD;
		return SLIM_E_OK;
	case SLIM_TKID_HTEL_link:
		return THTMLPageMaker_CheckLINK(self, in_pix, in_box);
	case SLIM_TKID_HTEL_style:
		return THTMLPageMaker_CheckSTYLE(self, in_pix, in_box);
	case SLIM_TKID_HTEL_object:
		return THTMLPageMaker_CheckOBJECT(self, in_pix, in_box, slim_false);
	case SLIM_TKID_HTEL_applet:
		return THTMLPageMaker_CheckAPPLET(self, in_pix, in_box, slim_false);
	case SLIM_TKID_HTEL_embed:
		return THTMLPageMaker_CheckEMBED(self, in_pix, in_box, slim_false);
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:
		return THTMLPageMaker_CheckMEDIA(self, in_pix, in_box, slim_false);
#endif
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
		return THTMLPageMaker_CheckCANVAS(self, in_pix, in_box, slim_false);
#endif
	default:
		return SLIM_E_OK;
	}
}

static slim_int
THTMLPageMaker_CheckCloseRoot(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageDepot *depot;
	TPageEditor *editor;
	
	depot = THTMLPageMaker_PageDepot(self);
	if (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) {
		editor = THTMLPageMaker_PageEditor(self);
		if (editor->fEditorFlag & SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET) {
			depot->fInlineStyleCachingOutlinePix = slim_pix_nil;
			depot->fDepotFlag2 &= ~SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE;
		} else {
			return SLIM_E_WOULDBLOCK;
		}
	}
	state->fStopFormatCount = 0;
	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_ProgressCheck(THTMLPageMaker *self, slim_int in_stay_time)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix pix, root_pix;
	slim_int dir, err, t;
	slim_bool need_continue;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
	slim_bool check = slim_false, is_yield;
#endif
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);

	if (state->fCheckableBoxPix == slim_pix_nil)
		return slim_true;

	if ((depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE)
		&& (depot->fFlag & SLIM_DEPOT_ROOTELEM_LOOKEDUP)) {
		err = TPageDepot_CheckStyleSheets(depot, slim_false);
		if (err == SLIM_E_OK) {
			/* lookup author/inline style also and repagemake */
			depot->fDepotFlag2 &= ~(SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE | SLIM_DEPOT_FLAG2_STYLETREE_APPENDED);
			if (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_STYLETREE_MUTATED) {
				depot->fDepotFlag2 &= ~SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
				err = TPageMaker_RequestRePagemake(&self->fBase, slim_pix_nil, SLIM_REPAGEMAKE_FLAG_CHANGEDCSS);
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
				err = TPageMaker_RequestRePagemake(&self->fBase, slim_pix_nil, SLIM_REPAGEMAKE_FLAG_RESTARTCSS);
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
			} else {
				root_pix = TPageOutline_FindHTMLElement(TPageMaker_PageOutline(self));
				if (root_pix != slim_pix_nil) {
					depot->fInlineStyleCachingOutlinePix = slim_pix_nil;
					err = THTMLPageMaker_ApplyHTMLStyle(self, root_pix, slim_true);
				} else {
					SLIM_ASSERT(slim_false);
					err = SLIM_E_OK;
				}
			}
			return (err != SLIM_E_NOMEM);
		}
	}

	t = slimGetTickCount();
	need_continue = slim_true;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	is_yield = THTMLPageMaker_IsYielded(self);
#endif
	do {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (!check) {
			check = ((loop & SLIM_TICKYIELD_MASK) == 0);
			loop++;
		}
#endif
		if (TPageOutlineTraverse_Visited(&state->fTraverseCheck, state->fCheckableBoxPix, state->fCheckableBoxDir))
			return slim_true;
		TPageOutlineTraverse_Next(&state->fTraverseCheck, TPageMaker_PageOutline(self), &pix, &dir);

		err = THTMLBoxHandlers_HandleNode(&THTMLPageMaker_Class(self)->fCheckHandlers, self, pix, dir);

		switch (err){
		case SLIM_E_NOMEM:
		case SLIM_E_GENERIC:
			return slim_false;
		case SLIM_E_WOULDBLOCK:
			/* process again later */
			state->fTraverseCheck.fVisited = slim_false;
			return slim_true;
		default:
			if (!THTMLPageMaker_IsFormatStopped(state)){
				state->fFormatableBoxPix = pix;
				state->fFormatableBoxDir = dir;
			}
			break;
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_stay_time < 0)
			continue;
		if (in_stay_time == 0 || is_yield)
			break;
		if (!check)
			continue;
		is_yield = slimIsYielding();
		if (is_yield) {
			THTMLPageMaker_SetIsYielded(self, slim_true);
			break;
		}
		if (slimGetTickCount() - t >= in_stay_time)
			break;
		check = slim_false;
#else
		need_continue = in_stay_time < 0 || (slimGetTickCount() - t < in_stay_time && !slimIsYielding());
#endif
	} while (need_continue);
	return slim_true;
}

slim_int
THTMLPageMaker_FormatCloseRoot(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageEditor_NotifyAppendFinished(TPageMaker_PageEditor(self));
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_FormatOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix parent_pix;
	THTMLBox *parent;
	slim_bool ok;
	TElementStyle style;

	parent_pix = TPageMaker_ParentItem(self, in_pix);
	if (!parent_pix)
		return SLIM_E_GENERIC;

	self->fBase.fBeforeThis.fElementPix = slim_pix_nil;



#ifdef CORE_BUG_PIERIS_214395
	self->fBase.fBeforeThis.fIsBefore = slim_false;
	if (state->fPartialStartPix) {
		SLIM_ASSERT(self->fCurrentState == &self->fPartialState);
		if (TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix)) {
			self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
			self->fBase.fBeforeThis.fIsBefore = slim_true;
		} else if (TPageOutline_IsAncestorOf(THTMLPageMaker_PageOutline(self), TPageMaker_ParentItem(self, state->fPartialStartPix), TPageMaker_ParentItem(self, in_pix))) {
			self->fBase.fBeforeThis.fIsBefore = slim_true;
		} else {
			SLIM_ASSERT(slim_false);
		}
	}
#else /* CORE_BUG_PIERIS_214395 */
	if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
		self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
#endif /* CORE_BUG_PIERIS_214395 */



	/*if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
		self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
*/
	TElementStyle_Initialize(&style, THTMLPageMaker_ElementStyleClass(self));
	ok = THTMLPageMaker_PrepareElementStyle(self, in_pix, in_box, &style);
	if (!ok)
		goto escape;

	parent = TPageMaker_LockItem(self, parent_pix);

	ok = THTMLPageMaker_OpenElementBox(self, parent_pix, parent, &self->fBase.fBeforeThis, in_pix, in_box, &style);

	TPageMaker_UnlockItem(self, parent_pix);
escape:
	TElementStyle_Tidy(&style, THTMLPageMaker_ElementStyleClass(self));
	return ok ? SLIM_E_OK : SLIM_E_NOMEM;

}

slim_int
THTMLPageMaker_FormatCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix parent_pix;
	THTMLBox *parent;
	slim_bool ok;

	parent_pix = TPageMaker_ParentItem(self, in_pix);
	if (!parent_pix)
		return SLIM_E_GENERIC;

	self->fBase.fBeforeThis.fElementPix = slim_pix_nil;
#ifdef CORE_BUG_PIERIS_214395
	self->fBase.fBeforeThis.fIsBefore = slim_false;
	if (state->fPartialStartPix) {
		SLIM_ASSERT(self->fCurrentState == &self->fPartialState);
		if (TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix)) {
			self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
			self->fBase.fBeforeThis.fIsBefore = slim_true;
		} else if (TPageOutline_IsAncestorOf(THTMLPageMaker_PageOutline(self), TPageMaker_ParentItem(self, state->fPartialStartPix), TPageMaker_ParentItem(self, in_pix))) {
			self->fBase.fBeforeThis.fIsBefore = slim_true;
		} else {
			SLIM_ASSERT(slim_false);
		}
	}
#else /* CORE_BUG_PIERIS_214395 */
	if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
		self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
#endif /* CORE_BUG_PIERIS_214395 */




	/*if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
		self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
*/
	parent = TPageMaker_LockItem(self, parent_pix);

	ok = THTMLPageMaker_CloseElementBox(self, parent_pix, parent, &self->fBase.fBeforeThis, in_pix, in_box);
#ifdef STB_PATCHES_182
	if(slim_pix_nil !=  in_box->uElement.fBase.fEditorElement)
	{
		TEditorItem_Element *element = TPageEditor_LockItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
		if ( element && element->fElementFlag&SLIM_EDITOR_ELEM_FLAG_FOCUS_REQUESTED )
		{
			TBrowserWindow_SetFocusX(TPageMaker_PageEditor(self)->fPane->fBrowserWindow, TPageMaker_PageEditor(self)->fPane, element->fEventTarget, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL);
			element->fElementFlag&=~SLIM_EDITOR_ELEM_FLAG_FOCUS_REQUESTED;

		}
		element->fElementFlag&=~SLIM_EDITOR_ELEM_FLAG_BECOME_VISIBLE;
		TPageEditor_UnlockItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
	}
#endif
	TPageMaker_UnlockItem(self, parent_pix);
	return ok ? SLIM_E_OK : SLIM_E_NOMEM;
}

static slim_int
THTMLPageMaker_FormatOpenText(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_bool ok;

	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_NOTEXT)
		return SLIM_E_OK;

	self->fBase.fBeforeThis.fElementPix = slim_pix_nil;
#ifdef CORE_BUG_PIERIS_214395
	self->fBase.fBeforeThis.fIsBefore = slim_false;
	if (state->fPartialStartPix) {
		SLIM_ASSERT(self->fCurrentState == &self->fPartialState);
		if (TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix)) {
			self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
			self->fBase.fBeforeThis.fIsBefore = slim_true;
		} else if (TPageOutline_IsAncestorOf(THTMLPageMaker_PageOutline(self), TPageMaker_ParentItem(self, state->fPartialStartPix), TPageMaker_ParentItem(self, in_pix))) {
			self->fBase.fBeforeThis.fIsBefore = slim_true;
		} else {
			SLIM_ASSERT(slim_false);
		}
	}
#else /* CORE_BUG_PIERIS_214395 */
	if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
		self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
#endif /* CORE_BUG_PIERIS_214395 */




	/*if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
		self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
*/
	if (in_box->uObject.fBase.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
		ok = TPageEditor_AppendNBSPText(TPageMaker_PageEditor(self), TPageMaker_FindParentEditorElement(&self->fBase, in_pix),
			&self->fBase.fBeforeThis, in_box->uText.fBase.fOffset, in_box->uText.fBase.fLength, &in_box->uText.fEditorTextNode);
	} else if (in_box->uObject.fBase.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_SHY) {
		ok = TPageEditor_AppendSHYText(TPageMaker_PageEditor(self), TPageMaker_FindParentEditorElement(&self->fBase, in_pix),
			&self->fBase.fBeforeThis, in_box->uText.fBase.fOffset, in_box->uText.fBase.fLength, &in_box->uText.fEditorTextNode);
	} else {
		ok = TPageEditor_AppendText(TPageMaker_PageEditor(self), TPageMaker_FindParentEditorElement(&self->fBase, in_pix),
			&self->fBase.fBeforeThis, in_box->uText.fBase.fOffset, in_box->uText.fBase.fLength, &in_box->uText.fEditorTextNode);
	}
	if (!ok)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_ProgressFormat(THTMLPageMaker *self, slim_int in_stay_time)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix pix;
	slim_int dir, err, t;
	THTMLBox *box;
	slim_bool need_continue;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
	slim_bool check = slim_false, is_yield;
#endif

	SLIM_INT_UNINITIALIZE(t);

	if (state->fFormatableBoxPix == slim_pix_nil)
		return slim_true;

	need_continue = (in_stay_time != 0);
	if (need_continue)
		t = slimGetTickCount();
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	is_yield = THTMLPageMaker_IsYielded(self);
#endif
	do {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_stay_time > 0 && !check) {
			check = ((loop & SLIM_TICKYIELD_MASK) == 0);
			loop++;
		}
#endif
		if (TPageOutlineTraverse_Visited(&state->fTraverseFormat, state->fFormatableBoxPix, state->fFormatableBoxDir)) {
			return slim_true;
		}
		TPageOutlineTraverse_Next(&state->fTraverseFormat, TPageMaker_PageOutline(self), &pix, &dir);

		err = THTMLBoxHandlers_HandleNode(&THTMLPageMaker_Class(self)->fFormatHandlers, self, pix, dir);

		if (err != SLIM_E_OK)
			return slim_false;
		if (dir == SLIM_UP) {
			box = THTMLPageMaker_LocateItem(self, pix);
			if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
				&& box->uElement.fBase.fEditorElement != slim_pix_nil) {
				TPageEditor *editor = TPageMaker_PageEditor(self);
				slim_int bind_type;

				bind_type = TPageEditor_ElementBindType(editor, box->uElement.fBase.fEditorElement);
				switch (bind_type) {
				case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
				case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
				case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
				case SLIM_EDITOR_BIND_ABSOLUTETABLE:
				case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
				case SLIM_EDITOR_BIND_ABSOLUTEPROG:
				case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
				case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
				case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
				case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
				case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
					editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
					break;
				default:
					break;
				}
			}
			THTMLPageMaker_UnlocateItem(self, pix);
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (in_stay_time < 0)
			continue;
		if (is_yield || in_stay_time == 0)
			break;
		if (!check)
			continue;
		is_yield = slimIsYielding();
		if (is_yield) {
			THTMLPageMaker_SetIsYielded(self, slim_true);
			break;
		}
		if (slimGetTickCount() - t >= in_stay_time)
			break;
		check = slim_false;
#else
		need_continue = in_stay_time < 0 || (slimGetTickCount() - t < in_stay_time && !slimIsYielding());
#endif
	} while (need_continue);
	return slim_true;
}

static slim_bool
THTMLPageMaker_IsDoctreeReady(THTMLPageMaker *self)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (state->fStateFlag & SLIM_HTMLMAKER_OUTLINETREEREADY)
		return slim_true;
	if (self->fBase.fNetDoc == slim_nil)
		return slim_false;
	if (!(THTMLPageMaker_PageOutline(self)->fFlag & SLIM_OUTLINE_DOCTREEREADY)){
		if(self->fBase.fNetDoc->fFlag & SLIM_POLL_DONEBIT){
			/* Ugh! */
			state->fStateFlag |= SLIM_HTMLMAKER_STATE_DONE;
		}
		return slim_false;
	}
	state->fStateFlag |= SLIM_HTMLMAKER_OUTLINETREEREADY;
	state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_INELEMROOT;
	state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
	if (TPageOutline_HTMLQuirksMode(THTMLPageMaker_PageOutline(self))){
		self->fPageMakerFlag |= SLIM_HTMLMAKER_QUIRKSMODE;
		TPageEditor_SetHTMLQuirksMode(THTMLPageMaker_PageEditor(self), slim_true);
	}else{
		self->fPageMakerFlag &= ~SLIM_HTMLMAKER_QUIRKSMODE;
		TPageEditor_SetHTMLQuirksMode(THTMLPageMaker_PageEditor(self), slim_false);
	}
	if (TPageOutline_FullStandardsMode(THTMLPageMaker_PageOutline(self))){
		TPageEditor_SetFullStandardsMode(THTMLPageMaker_PageEditor(self), slim_true);
	}else{
		TPageEditor_SetFullStandardsMode(THTMLPageMaker_PageEditor(self), slim_false);
	}
	self->fNextFormatTime = slimGetTickCount();
	return slim_true;
}

static slim_bool
THTMLPageMaker_Done(THTMLPageMaker *self)
{
	TPageDepot *depot;
	TPageEditor *editor;
	TBrowserPane *pane = TPageMaker_Pane(self);
	slim_pix local_pix;
	TPaneLocalParam_JavaScriptScheme *param;
	slim_int err;
	slim_bool ok;
	THTMLPageMakerProgressState *primary_state = &self->fPrimaryState;

	editor = TPageMaker_PageEditor(self);
	if (editor->fEditorFlag & SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET) {
		editor->fEditorFlag &= ~SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET;
		if (self->fPageMakerFlag & SLIM_HTMLMAKER_FRAMING) {
			if (!(pane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)) {
				TPageEditor_FormatFrameSet(editor);
			}
		}
	}

	if ((editor->fEditorFlag & SLIM_EDITOR_ROOTISPREPARED) &&
		(THTMLPageMaker_PageOutline(self)->fFlag & SLIM_OUTLINE_HTMLBODYREPLACED))
		THTMLPageMaker_ReplaceBODY(self);

	depot = THTMLPageMaker_PageDepot(self);
	if(!TPageMaker_CheckRefreshHeader(&self->fBase))
		return slim_false;
	TPageDepot_StartClientPullTimer(depot);

	SLIM_DP(("HTMLPageMaker Done."));

	ok = slim_true;
	if (!(primary_state->fStateFlag & SLIM_HTMLMAKER_STATE_DONE)) {
		primary_state->fStateFlag |= SLIM_HTMLMAKER_STATE_DONE;
		if (THTMLPageMaker_Class(self)->fNotifyDoneProc)
			(*THTMLPageMaker_Class(self)->fNotifyDoneProc)(self);
		TPageDepot_StartDeferedScript(depot);
		TPageDepot_FirePostedImageEvent(depot);
		local_pix = TBrowserPane_FindLocalParam(pane, SLIM_PANELCPRM_JAVASCRIPTSCHEME);
		if (local_pix) {
			param = TBrowserPane_LockLocalParam(pane, local_pix);
			err = TPageDepot_NewPageThread_Scheme(depot, param->fURL, param->fRequestFlag, &param->fInvokerInfo);
			if (err == SLIM_E_NOMEM) {
				ok = slim_false;
			}
			TBrowserPane_UnlockLocalParam(pane, local_pix);
			TBrowserPane_DeleteLocalParam(pane, local_pix);
		}
	}

	return ok;
}

static slim_bool
THTMLPageMaker_DoFormat(THTMLPageMaker *self)
{
	TEditorFormatState format_state;
	TPageLayout *layout;
	slim_int window_flag = THTMLPageMaker_WindowFlag(self);

	layout = THTMLPageMaker_PageLayout(self);
	if ((self->fPageMakerFlag & SLIM_HTMLMAKER_FRAMING) && !TBrowserPane_EnablePseudoFrame(TPageMaker_Pane(self)))
		return slim_true;
	if (window_flag & SLIM_BRWIN_FLAG_FORMAT_ONCE)
		return slim_true;
	if (slimGetTickCount() - self->fNextFormatTime <= 0)
		return slim_true;
	if ((window_flag & SLIM_BRWIN_FLAG_FORMAT_PROGRESSIVE_FOR_DISPLAY) &&
		layout->fDisplayTop + TPageLayout_ContentHeight(layout) < layout->fDocumentHeight &&
		!(self->fBase.fPane->fPaneFlag & SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL))
		return slim_true;

	self->fNextFormatTime = slimGetTickCount() + 1000;
	if ((self->fBase.fPane->fPaneFlag & SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL))
		format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
	else
		format_state.fMode = SLIM_EDITOR_FORMAT_APPENDED;
	self->fBase.fPane->fPaneFlag &= ~SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
	return TPageEditor_FormatAll(TPageMaker_PageEditor(self), &format_state);
}

slim_int
THTMLPageMaker_Progress(TPageMaker *in_self)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	THTMLPageMakerProgressState *state;
	TPageEditor *editor = TPageMaker_PageEditor(in_self);
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_int start, t, max_stay_time, err, poll;
	slim_pix root_pix;
	slim_bool done_format, set_incl_cxt = slim_false;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
	slim_bool check = slim_false, is_yield = THTMLPageMaker_IsYielded(self);
#endif

	if (self->fPageMakerFlag & SLIM_HTMLMAKER_ERROR) {
		return SLIM_POLL_ERROR;
	}
	poll = SLIM_POLL_CONTINUE;
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	max_stay_time = TPageMaker_Browser(self)->fPref.fPageMakerMaxStayTime;
	start = slimGetTickCount();
retry:
	done_format = slim_false;
	if (self->fCurrentState != &self->fPartialState) {
		SLIM_LOG_FUNCENTER(THTMLPageMaker, MutateProgress, self, (""));
		err = THTMLPageMaker_MutateProgress(self);
		SLIM_LOG_FUNCEXIT(("ret=%d", err));
		if (err != SLIM_E_OK) {
			if (err != SLIM_E_WOULDBLOCK)
				poll = SLIM_POLL_ERROR;
			goto exit;
		}
	}
	state = self->fCurrentState;
	if (state->fStateFlag & SLIM_HTMLMAKER_STATE_DONE) {
		poll = SLIM_POLL_DONE;
		goto exit;
	}
	TPageDepot_SetReqInclContext(depot, &state->fInvokerInfo);
	set_incl_cxt = slim_true;
	for (;;) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (max_stay_time > 0 && !check) {
			check = ((loop & SLIM_TICKYIELD_MASK) == 0);
			loop++;
		}
#endif
		switch(state->fState){
		case SLIM_HTMLPMAKER_STATE_WAIT_DOCTREE:
			if (!THTMLPageMaker_IsDoctreeReady(self))
				goto exit;
			state->fState = SLIM_HTMLPMAKER_STATE_PREPARE;
			break;
		case SLIM_HTMLPMAKER_STATE_PREPARE:
			if (!(state->fStateFlag & SLIM_HTMLMAKER_BOXTREEPREPARED)){
				if (!THTMLPageMaker_ProgressPrepare(self, max_stay_time)) {
					poll = SLIM_POLL_ERROR;
					goto exit;
				}
				if (state->fCheckableBoxPix == slim_pix_nil)
					goto exit;
			}
			state->fState = SLIM_HTMLPMAKER_STATE_CHECK;
			break;
		case SLIM_HTMLPMAKER_STATE_CHECK:
			if (!THTMLPageMaker_ProgressCheck(self, max_stay_time)) {
				poll = SLIM_POLL_ERROR;
				goto exit;
			}
			state->fState = SLIM_HTMLPMAKER_STATE_FORMAT;
			break;
		case SLIM_HTMLPMAKER_STATE_FORMAT:
			if (!THTMLPageMaker_ProgressFormat(self, max_stay_time)) {
				poll = SLIM_POLL_ERROR;
				goto exit;
			}
			state->fState = SLIM_HTMLPMAKER_STATE_RENDER;
			done_format = slim_true;
			break;
		case SLIM_HTMLPMAKER_STATE_RENDER:
			if (TPageOutlineTraverse_Visited(&state->fTraverseFormat, THTMLPageMaker_Root(self), SLIM_UP)){
				if (THTMLPageMaker_Done(self))
					poll = SLIM_POLL_DONE;
				else
					poll = SLIM_POLL_ERROR;
				goto exit;
			}
			if (state->fPartialEndPix) {
				if (TPageOutlineTraverse_Visited(&state->fTraverseFormat, state->fPartialEndPix, SLIM_UP)){
					if (THTMLPageMaker_PartialDone(self)) {
						/* retry mutation progress */
						if (max_stay_time >= 0){
							t = slimGetTickCount();
							max_stay_time -= t - start;
							start = t;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
							if (max_stay_time >= 0) {
								if (!is_yield) {
									is_yield = slimIsYielding();
									if (is_yield) {
										THTMLPageMaker_SetIsYielded(self, slim_true);
									}
								}
								if (!is_yield) {
									TPageDepot_ClearReqInclContext(depot);
									set_incl_cxt = slim_false;
									goto retry;
								}
							}
#else
							if (max_stay_time >= 0 && !slimIsYielding()) {
								TPageDepot_ClearReqInclContext(depot);
								set_incl_cxt = slim_false;
								goto retry;
							}
#endif
						}
					}
					state = self->fCurrentState;
					if (state->fStateFlag & SLIM_HTMLMAKER_STATE_DONE)
						poll = SLIM_POLL_DONE;
					goto exit;
				}
			}
			if (!THTMLPageMaker_DoFormat(self)) {
				poll = SLIM_POLL_ERROR;
				goto exit;
			}
			state->fState = SLIM_HTMLPMAKER_STATE_PREPARE;
			if (!done_format)
				break;
			goto exit;
		default:
			/* Ugh! */
			state->fState = SLIM_HTMLPMAKER_STATE_PREPARE;
			goto exit;
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (max_stay_time < 0)
			continue;
		if (max_stay_time == 0 || is_yield)
			break;
		if (!check)
			continue;
		is_yield = slimIsYielding();
		if (is_yield) {
			THTMLPageMaker_SetIsYielded(self, slim_true);
			break;
		}
		t = slimGetTickCount();
		max_stay_time -= t - start;
		start = t;
		if (max_stay_time < 0)
			break;
		check = slim_false;
#else
		if (max_stay_time >= 0) {
			t = slimGetTickCount();
			max_stay_time -= t - start;
			start = t;
			if (max_stay_time < 0 || slimIsYielding())
				break;
		}
#endif
	}

exit:
	state = self->fCurrentState;
	if (poll == SLIM_POLL_DONE
		&& (depot->fDepotFlag2 & (SLIM_DEPOT_FLAG2_STYLETREE_APPENDED | SLIM_DEPOT_FLAG2_STYLETREE_MUTATED)) != SLIM_FLAG_NONE
		&& (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) == SLIM_FLAG_NONE) {
		root_pix = TPageOutline_FindHTMLElement(TPageMaker_PageOutline(self));
		if (root_pix != slim_pix_nil) {
			poll = SLIM_POLL_CONTINUE;
			if (TPageDepot_CheckStyleSheets(depot, slim_false) == SLIM_E_OK) {
				if (!set_incl_cxt) {
					TPageDepot_SetReqInclContext(depot, &state->fInvokerInfo);
					set_incl_cxt = slim_true;
				}
				depot->fDepotFlag2 &= ~SLIM_DEPOT_FLAG2_STYLETREE_APPENDED;
				if (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_STYLETREE_MUTATED) {
					depot->fDepotFlag2 &= ~SLIM_DEPOT_FLAG2_STYLETREE_MUTATED;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
					err = TPageMaker_RequestRePagemake(in_self, slim_pix_nil, SLIM_REPAGEMAKE_FLAG_CHANGEDCSS);
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
					err = TPageMaker_RequestRePagemake(in_self, slim_pix_nil, SLIM_REPAGEMAKE_FLAG_RESTARTCSS);
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
				} else {
					err = THTMLPageMaker_ApplyHTMLStyle(self, root_pix, slim_true);
				}
				if (err == SLIM_E_NOMEM)
					poll = SLIM_POLL_ERROR;
			}
		}
	}
	if (set_incl_cxt)
		TPageDepot_ClearReqInclContext(depot);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if (poll == SLIM_POLL_ERROR)
		self->fPageMakerFlag |= SLIM_HTMLMAKER_ERROR;
	return poll;
}

static void
THTMLPageMaker_Abort(TPageMaker *in_self)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	THTMLPageMakerProgressState *primary_state = &self->fPrimaryState;
	primary_state->fStateFlag |= SLIM_HTMLMAKER_STATE_DONE;
}

#ifdef SLIM_CONFIG_USE_RTL
static slim_int
THTMLPageMaker_ReadParentDirectionStyle(THTMLPageMaker *self, slim_pix in_pix, TElementStyleClass *in_class)
{
	slim_int direction;
	slim_pix parent_pix;
	THTMLBox *parent;
	TEditorItem_Element *element;
	TElementStyleReader reader;

	direction = SLIM_STYLE_ENUM_UNDEFINED;

	parent_pix = THTMLPageMaker_ParentItem(self, in_pix);
	SLIM_ASSERT(parent_pix != slim_pix_nil);

	parent = THTMLPageMaker_LocateItem(self, parent_pix);
	if (parent->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT &&
		parent->uElement.fBase.fEditorElement != slim_pix_nil) {
		element = TPageEditor_LocateItem(TPageMaker_PageEditor(self), parent->uElement.fBase.fEditorElement);
		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, in_class);
		direction = TElementStyleReader_Direction(&reader);
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), parent->uElement.fBase.fEditorElement);
	}
	THTMLPageMaker_UnlocateItem(self, parent_pix);

	return direction;
}
#endif

void
THTMLPageMaker_CompleteDefaultStyle(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	THTMLElementInfo *info;
	TStyleTuple *tuple;
	slim_int style_name, style_enum, denom;
	slim_bool rtl;

	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	SLIM_ASSERT(info != slim_nil);

	/* check default direction style */
	rtl = (in_style_init->fClass->fPreference->fDirection == SLIM_STYLE_ENUM_RTL);

#ifdef SLIM_CONFIG_USE_RTL
	if (info->fBase.fID != SLIM_TKID_HTEL_html) {
		/* check direction style of parent element */
		switch (THTMLPageMaker_ReadParentDirectionStyle(self, in_pix, in_style_init->fClass)) {
		case SLIM_STYLE_ENUM_RTL:
			rtl = slim_true;
			break;
		case SLIM_STYLE_ENUM_LTR:
			rtl = slim_false;
			break;
		default:
			break;
		}
	}

	/* check direction style of current element */
	tuple = ElementStyle_Init_FindTuple(in_style_init, SLIM_STYLE_NAME_DIRECTION);
	if (tuple != slim_nil) {
		if (tuple->uEnum.fEnum == SLIM_STYLE_ENUM_RTL) {
			rtl = slim_true;
			style_enum = SLIM_STYLE_ENUM_RIGHT;
		} else {
			rtl = slim_false;
			style_enum = SLIM_STYLE_ENUM_LEFT;
		}
		/* adjust text-align */
		if (ElementStyle_Init_FindTuple(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN) == slim_nil) {
			slim_int save;
			save = ElementStyle_Init_StyleType(in_style_init);
			ElementStyle_Init_SetStyleType(in_style_init, SLIM_STYLE_TYPE_REPLACEINIT);
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, style_enum);
			ElementStyle_Init_SetStyleType(in_style_init, save);
		}
	}
#endif

	switch (info->fBase.fID) {
	case SLIM_TKID_HTEL_dir:
	case SLIM_TKID_HTEL_menu:
	case SLIM_TKID_HTEL_ol:
	case SLIM_TKID_HTEL_ul:
		style_name = (rtl ? SLIM_STYLE_NAME_MARGIN_RIGHT : SLIM_STYLE_NAME_MARGIN_LEFT);
		tuple = ElementStyle_Init_FindTuple(in_style_init, style_name);
		if (tuple == slim_nil) {
			denom = THTMLPageMaker_StylePref(self).fListStartMarginDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fListStartMarginUnit,
					THTMLPageMaker_StylePref(self).fListStartMargin);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fListStartMarginUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fListStartMargin, denom));
			}
		}
		style_name = (rtl ? SLIM_STYLE_NAME_PADDING_RIGHT : SLIM_STYLE_NAME_PADDING_LEFT);
		tuple = ElementStyle_Init_FindTuple(in_style_init, style_name);
		if (tuple == slim_nil) {
			denom = THTMLPageMaker_StylePref(self).fListStartPaddingDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fListStartPaddingUnit,
					THTMLPageMaker_StylePref(self).fListStartPadding);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fListStartPaddingUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fListStartPadding, denom));
			}
		}
		if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self))) {
			style_name = (rtl ? SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT : SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT);
			denom = THTMLPageMaker_CompactStylePref(self).fListStartMarginDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fListStartMarginUnit,
					THTMLPageMaker_CompactStylePref(self).fListStartMargin);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fListStartMarginUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fListStartMargin, denom));
			}
			style_name = (rtl ? SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT : SLIM_STYLE_NAME_X_MAX_PADDING_LEFT);
			denom = THTMLPageMaker_CompactStylePref(self).fListStartPaddingDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fListStartPaddingUnit,
					THTMLPageMaker_CompactStylePref(self).fListStartPadding);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fListStartPaddingUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fListStartPadding, denom));
			}
		}
		break;
	case SLIM_TKID_HTEL_dd:
		style_name = (rtl ? SLIM_STYLE_NAME_MARGIN_RIGHT : SLIM_STYLE_NAME_MARGIN_LEFT);
		tuple = ElementStyle_Init_FindTuple(in_style_init, style_name);
		if (tuple == slim_nil) {
			denom = THTMLPageMaker_StylePref(self).fDDStartMarginDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fDDStartMarginUnit,
					THTMLPageMaker_StylePref(self).fDDStartMargin);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fDDStartMarginUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fDDStartMargin, denom));
			}
		}
		style_name = (rtl ? SLIM_STYLE_NAME_PADDING_RIGHT : SLIM_STYLE_NAME_PADDING_LEFT);
		tuple = ElementStyle_Init_FindTuple(in_style_init, style_name);
		if (tuple == slim_nil) {
			denom = THTMLPageMaker_StylePref(self).fDDStartPaddingDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fDDStartPaddingUnit,
					THTMLPageMaker_StylePref(self).fDDStartPadding);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_StylePref(self).fDDStartPaddingUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fDDStartPadding, denom));
			}
		}
		if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self))) {
			style_name = (rtl ? SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT : SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT);
			denom = THTMLPageMaker_CompactStylePref(self).fDDStartMarginDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fDDStartMarginUnit,
					THTMLPageMaker_CompactStylePref(self).fDDStartMargin);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fDDStartMarginUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fDDStartMargin, denom));
			}
			style_name = (rtl ? SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT : SLIM_STYLE_NAME_X_MAX_PADDING_LEFT);
			denom = THTMLPageMaker_CompactStylePref(self).fDDStartPaddingDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fDDStartPaddingUnit,
					THTMLPageMaker_CompactStylePref(self).fDDStartPadding);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, style_name,
					THTMLPageMaker_CompactStylePref(self).fDDStartPaddingUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fDDStartPadding, denom));
			}
		}
		break;
	case SLIM_TKID_HTEL_li:
		if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self)) && TBrowserPane_DisplayBackgroundImage(TPageMaker_Pane(self))) {
			style_name = (rtl ? SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT : SLIM_STYLE_NAME_X_MAX_PADDING_LEFT);
			ElementStyle_Init_AddFloat(in_style_init, style_name,
				SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(2, 1));
		}
		break;
	case SLIM_TKID_HTEL_table:
		style_enum = (rtl ? SLIM_STYLE_ENUM_RIGHT : SLIM_STYLE_ENUM_LEFT);
		tuple = ElementStyle_Init_FindTuple(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN);
		if (tuple == slim_nil)
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, style_enum);
		break;
	default:
		if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self)) && TBrowserPane_DisplayBackgroundImage(TPageMaker_Pane(self))) {
			tuple = ElementStyle_Init_FindTuple(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE);
			if ((tuple == slim_nil) ||
				((tuple->uObject.fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_DEFAULT) ||
				((tuple->uObject.fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_USER) ||
				(tuple->uPointer.fEnum == SLIM_STYLE_ENUM_NONE))
				break;
			tuple = ElementStyle_Init_FindTuple(in_style_init, SLIM_STYLE_NAME_BACKGROUND_REPEAT);
			if ((tuple == slim_nil) ||
				((tuple->uObject.fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_DEFAULT) ||
				((tuple->uObject.fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_USER) ||
				(tuple->uEnum.fEnum == SLIM_STYLE_ENUM_REPEAT) || (tuple->uEnum.fEnum == SLIM_STYLE_ENUM_REPEAT_X))
				break;
			style_name = (rtl ? SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT : SLIM_STYLE_NAME_X_MAX_PADDING_LEFT);
			tuple = ElementStyle_Init_FindTuple(in_style_init, SLIM_STYLE_NAME_BACKGROUND_POSITION);
			if (tuple != slim_nil) {
				if ((tuple->uScalarPair.fEnum == SLIM_STYLE_ENUM_ANON) &&
					((tuple->uScalarPair.fFlagX & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) &&
					(SLIM_DECIMAL_FIXED_POINT_INT(tuple->uScalarPair.fX.uFloat) > 50))
					style_name = SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT;
			}
			ElementStyle_Init_AddFloat(in_style_init, style_name,
				SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(2, 1));
		}
		break;
	}
}

/* API */

void
HTMLPageMaker_Initialize(THTMLPageMakerClass *in_class, THTMLPageMakerStylePref *in_pref)
{
	PageMaker_Initialize(&in_class->fBase);
	in_class->fBase.fPageMakerType = SLIM_PAGEMAKER_HTML_CSS;
	in_class->fBase.fStartProc = THTMLPageMaker_Start;
	in_class->fBase.fTidyProc = THTMLPageMaker_Tidy;
	in_class->fBase.fProgressProc = THTMLPageMaker_Progress;
	in_class->fBase.fAbortProc = THTMLPageMaker_Abort;
	in_class->fBase.fInitStyleProc = THTMLPageMaker_InitStyle;
	in_class->fBase.fNotifyChangeContentProc = slim_nil;
	in_class->fBase.fRegisterStyleProc = THTMLPageMaker_RegisterStyle;
	in_class->fBase.fDoChainNodeProc = THTMLPageMaker_DoChainNode;
	in_class->fBase.fDoUnchainNodeProc = THTMLPageMaker_DoUnchainNode;
	in_class->fBase.fDoDeleteNodeProc = THTMLPageMaker_DoDeleteNode;
	in_class->fBase.fInsertBeforeNodeProc = THTMLPageMaker_InsertBeforeNode;
	in_class->fBase.fReplaceChildNodeProc = THTMLPageMaker_ReplaceChildNode;
	in_class->fBase.fReplaceElementProc = THTMLPageMaker_ReplaceElement;
	in_class->fBase.fInsertElementProc = THTMLPageMaker_InsertElement;
	in_class->fBase.fRemoveChildNodeProc = THTMLPageMaker_RemoveChildNode;
	in_class->fBase.fRequestRePagemakeProc = THTMLPageMaker_RequestRePagemake;
	in_class->fBase.fQueryModifyAttributeProc = THTMLPageMaker_QueryModifyAttribute;
	in_class->fBase.fNotifyModifyAttributeProc = THTMLPageMaker_NotifyModifyAttribute;
	in_class->fBase.fIsRequestingMutationProc = THTMLPageMaker_IsRequestingMutation;
	in_class->fBase.fIsWaitForMutationProc = THTMLPageMaker_IsWaitForMutation;
	in_class->fBase.fIsWaitForFormatProc = THTMLPageMaker_IsWaitForFormat;
	in_class->fBase.fNotifyCreateElementProc = THTMLPageMaker_NotifyCreateElement;
	in_class->fBase.fNotifyWakeupPageStandByProc = THTMLPageMaker_NotifyWakeupPageStandBy;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	in_class->fBase.fSetStyleSheetDisabledProc = THTMLPageMaker_SetStyleSheetDisabled;
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	if (in_pref)
		slim_memcpy(&in_class->fStylePref, in_pref, sizeof(THTMLPageMakerStylePref));
	else
		slim_memcpy(&in_class->fStylePref, (void*)&cSlim_DefaultHTMLPageMakerStylePref,
					sizeof(THTMLPageMakerStylePref));
	slim_memcpy(&in_class->fCompactStylePref, (void*)&cSlim_DefaultHTMLPageMakerCompactStylePref,
				sizeof(THTMLPageMakerCompactStylePref));

	in_class->fPrepareHandlers.fRoot.fOpen = slim_nil;
	in_class->fPrepareHandlers.fRoot.fClose = THTMLPageMaker_PrepareCloseRoot;
	in_class->fPrepareHandlers.fText.fOpen = slim_nil;
	in_class->fPrepareHandlers.fText.fClose = slim_nil;
	in_class->fPrepareHandlers.fElement.fOpen = THTMLPageMaker_PrepareOpenElement;
	in_class->fPrepareHandlers.fElement.fClose = THTMLPageMaker_PrepareCloseElement;

	in_class->fCheckHandlers.fRoot.fOpen = slim_nil;
	in_class->fCheckHandlers.fRoot.fClose = THTMLPageMaker_CheckCloseRoot;
	in_class->fCheckHandlers.fText.fOpen = slim_nil;
	in_class->fCheckHandlers.fText.fClose = slim_nil;
	in_class->fCheckHandlers.fElement.fOpen = THTMLPageMaker_CheckOpenElement;
	in_class->fCheckHandlers.fElement.fClose = THTMLPageMaker_CheckCloseElement;

	in_class->fFormatHandlers.fRoot.fOpen = slim_nil;
	in_class->fFormatHandlers.fRoot.fClose = THTMLPageMaker_FormatCloseRoot;
	in_class->fFormatHandlers.fText.fOpen = THTMLPageMaker_FormatOpenText;
	in_class->fFormatHandlers.fText.fClose = slim_nil;
	in_class->fFormatHandlers.fElement.fOpen = THTMLPageMaker_FormatOpenElement;
	in_class->fFormatHandlers.fElement.fClose = THTMLPageMaker_FormatCloseElement;

	in_class->fCallDefaultStyleProc = THTMLPageMaker_CallDefaultStyleProc;
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fDefaultBaseFontSize = 3; /* HTML 4.01 */
	in_class->fNotifyDoneProc = slim_nil;

	HTMLPageMaker_SetInitStyleProcTable(in_class);
}

void
HTMLPageMaker_Finalize(THTMLPageMakerClass *in_class)
{
}

slim_bool
HTMLPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	TBrowserPane *pane;
	TPageMakerClass *pagemaker_class;
	TPageMaker *pagemaker;

	pane = in_netdoc->fNetDocChain->fPane;
	pagemaker_class = &TBrowserPane_Browser(pane)->fHTMLPageMakerClass.fBase;
	pagemaker = (TPageMaker *)&pane->fPageMakerStore;
	if (!TPageMaker_Start(pagemaker, pagemaker_class, in_netdoc, pane))
		return slim_false;
	return slim_true;
}

slim_int
HTMLPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	slim_int sz;
	THTMLElementInfo *element_info;

	switch (in_outline_item_type) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		element_info = TOutlineNameID_ToHTMLElementInfo(in_nameid);
		if (element_info){
			switch (element_info->fBase.fID) {
			case SLIM_TKID_HTEL_link:
				sz = sizeof(THTMLBox_LinkElement);
				break;
			case SLIM_TKID_HTEL_style:
				sz = sizeof(THTMLBox_StyleElement);
				break;
			case SLIM_TKID_HTEL_img:
				sz = sizeof(THTMLBox_ImageElement);
				break;
			case SLIM_TKID_HTEL_form:
				sz = sizeof(THTMLBox_FormElement);
				break;
			case SLIM_TKID_HTEL_input:
			case SLIM_TKID_HTEL_option:
			case SLIM_TKID_HTEL_optgroup:
			case SLIM_TKID_HTEL_select:
			case SLIM_TKID_HTEL_textarea:
			case SLIM_TKID_HTEL_button:
			case SLIM_TKID_HTEL_datalist:
				sz = sizeof(THTMLBox_InputElement);
				break;
			case SLIM_TKID_HTEL_ul: case SLIM_TKID_HTEL_ol: case SLIM_TKID_HTEL_dir: case SLIM_TKID_HTEL_menu:
				sz = sizeof(THTMLBox_ListElement);
				break;
			case SLIM_TKID_HTEL_body:
				/* body may replaced by frameset, so box should have enough size for FrameSetElement */
				sz = SLIM_MAX(sizeof(THTMLBox_Element), sizeof(THTMLBox_FrameSetElement));
				break;
			case SLIM_TKID_HTEL_frameset:
				sz = sizeof(THTMLBox_FrameSetElement);
				break;
			case SLIM_TKID_HTEL_frame:
			case SLIM_TKID_HTEL_iframe:
				sz = sizeof(THTMLBox_FrameElement);
				break;
			case SLIM_TKID_HTEL_embed:
				sz = sizeof(THTMLBox_EmbedElement);
				break;
			case SLIM_TKID_HTEL_object:
				sz = sizeof(THTMLBox_ObjectElement);
				break;
			case SLIM_TKID_HTEL_applet:
				sz = sizeof(THTMLBox_AppletElement);
				break;
			case SLIM_TKID_HTEL_bgsound:
				sz = sizeof(THTMLBox_BGSoundElement);
				break;
			case SLIM_TKID_HTEL_script:
				sz = sizeof(THTMLBox_ScriptElement);
				break;
			case SLIM_TKID_HTEL_progress:
				sz = sizeof(THTMLBox_ProgElement);
				break;
#ifdef SLIM_CONFIG_USE_CANVAS
			case SLIM_TKID_HTEL_canvas:
				sz = sizeof(THTMLBox_CanvasElement);
				break;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
			case SLIM_TKID_HTEL_video:
			case SLIM_TKID_HTEL_audio:
				sz = sizeof(THTMLBox_MediaElement);
				break;
#endif /* SLIM_CONFIG_USE_MEDIA */
			case SLIM_TKID_HTEL_output:
				sz = sizeof(THTMLBox_OutputElement);
				break;
			default:
				sz = sizeof(THTMLBox_Element);
			}
		}else{
			sz = sizeof(THTMLBox_Element);
		}
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		sz = sizeof(THTMLBox_Text);
		break;
	default:
		sz = in_default_size;
		break;
	}
	return sz;
}

slim_bool
THTMLPageMaker_InitStyle(TPageMaker *in_self, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker *self = (THTMLPageMaker *)in_self;
	THTMLBox *box = (THTMLBox *)in_item;
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);

	ElementStyle_Init_SetStyleType(in_style_init, SLIM_STYLE_TYPE_DEFAULT);
	if (!THTMLPageMaker_Class(self)->fCallDefaultStyleProc(self, in_pix, box, in_style_init))
		return slim_false;
	/* SLIM_CSS_CASORDER_DEFAULT, SLIM_CSS_CASORDER_USER */
	TPageDepot_SetCSSStyleByOrder(depot, in_style_init, box->uElement.fStyle, SLIM_CSS_CASORDER_DEFAULT, SLIM_CSS_CASORDER_USER);
	/* ml attribute */
	ElementStyle_Init_SetStyleType(in_style_init, SLIM_STYLE_TYPE_MLATTR);
	if (!THTMLPageMaker_CallAttrStyleProc(self, in_pix, box, in_style_init))
		return slim_false;
	if (depot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) {
		TPageDepot_SetCSSStyleX(depot, in_style_init, box->uElement.fStyle, SLIM_CSS_CASORDER_IMPORTANT_DEFAULT);
		TPageDepot_SetCSSStyleX(depot, in_style_init, box->uElement.fStyle, SLIM_CSS_CASORDER_IMPORTANT_USER);
	} else {
		/*
			SLIM_CSS_CASORDER_AUTHOR, SLIM_CSS_CASORDER_STYLEATTR,
			SLIM_CSS_CASORDER_IMPORTANT_DEFAULT, SLIM_CSS_CASORDER_IMPORTANT_AUTHOR,
			SLIM_CSS_CASORDER_IMPORTANT_STYLEATTR, SLIM_CSS_CASORDER_IMPORTANT_USER
		*/
		TPageDepot_SetCSSStyleByOrder(depot, in_style_init, box->uElement.fStyle, SLIM_CSS_CASORDER_AUTHOR, SLIM_CSS_CASORDER_IMPORTANT_USER);
	}
	/* complete */
	ElementStyle_Init_SetStyleType(in_style_init, SLIM_STYLE_TYPE_BROWSER);
	THTMLPageMaker_CompleteDefaultStyle(self, in_pix, box, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_PrepareElementStyle(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyle *out_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TElementStyle empty_style;
	TElementStyleInitializer style_init;
	slim_bool result;

	TElementStyle_Initialize(&empty_style, THTMLPageMaker_ElementStyleClass(self));
	result = ElementStyle_StartInit(&style_init, THTMLPageMaker_ElementStyleClass(self), out_style, &empty_style, SLIM_STYLE_TYPE_BROWSER);
	if (!result)
		goto cleanup;

	ElementStyle_Init_SetPseudo(&style_init, state->fPseudoA);
	if (THTMLPageMaker_Class(self)->fBase.fInitStyleProc)
		result = THTMLPageMaker_Class(self)->fBase.fInitStyleProc((TPageMaker *)self, in_pix, (TOutlineItem *)in_box, &style_init);
	else
		result = slim_true;

	if (!result)
		ElementStyle_AbortInit(&style_init);
	else
		result = ElementStyle_EndInit(&style_init);
cleanup:
	TElementStyle_Tidy(&empty_style, THTMLPageMaker_ElementStyleClass(self));
	return result;
}

static slim_bool
THTMLPageMaker_HandleCSSBeforeAfter(THTMLPageMaker *self, slim_int in_pseudo_id, TEditorBeforeThis *in_before_info,
									slim_pix in_box_pix, THTMLBox *in_box, THTMLElementInfo *in_info,
									slim_pix in_editor_element_pix)
{
	TPageEditor *editor;
	TElementStyleClass *style_class;
	TElementStyle empty_style, style;
	TElementStyleInitializer style_init;
	slim_int pseudo;
	TElementStyleReader reader;
	TFixedString content;
	slim_bool ok;
	slim_pix editor_element_pix, editor_text_element, next_element_pix;
	slim_char *s;
	slim_int off, len, wlen;
	TEditorBeforeThis bt;
	TEditorItem_Element *editor_element;

	if (in_info == slim_nil)
		return slim_true;
	switch (in_info->fBase.fID) {
	case SLIM_TKID_HTEL_html:
	case SLIM_TKID_HTEL_head:
	case SLIM_TKID_HTEL_meta:
	case SLIM_TKID_HTEL_link:
	case SLIM_TKID_HTEL_title:
	case SLIM_TKID_HTEL_script:
	case SLIM_TKID_HTEL_style:
	case SLIM_TKID_HTEL_base:
	case SLIM_TKID_HTEL_frameset:
	case SLIM_TKID_HTEL_frame:
	case SLIM_TKID_HTEL_iframe:
	case SLIM_TKID_HTEL_img:
	case SLIM_TKID_HTEL_embed:
	case SLIM_TKID_HTEL_progress:
	case SLIM_TKID_HTEL_applet:
	case SLIM_TKID_HTEL_object:
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_TKID_HTEL_canvas:
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_TKID_HTEL_param:
	case SLIM_TKID_HTEL_input:
	case SLIM_TKID_HTEL_textarea:
	case SLIM_TKID_HTEL_button:
	case SLIM_TKID_HTEL_select:
	case SLIM_TKID_HTEL_option:
	case SLIM_TKID_HTEL_optgroup:
	case SLIM_TKID_HTEL_datalist:
		return slim_true;
	default:
		break;
	}

	editor = TPageMaker_PageEditor(self);
	style_class = THTMLPageMaker_ElementStyleClass(self);
	TElementStyle_Initialize(&empty_style, style_class);
	TElementStyle_Initialize(&style, style_class);
	if (!ElementStyle_StartInit(&style_init, style_class, &style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
		goto error_exit;
	pseudo = SLIM_CSS_PSEUDO_NONE;
	CSSParser_SetPseudo(pseudo, in_pseudo_id);
	ElementStyle_Init_SetPseudo(&style_init, pseudo);
	THTMLPageMaker_SetCSSStyleX(self, &style_init, in_box->uElement.fStyle, -1);
	if (!ElementStyle_EndInit(&style_init))
		goto error_exit;
	TElementStyleReader_Locate(&reader, &style, style_class);
	content = TElementStyleReader_Content(&reader);
	TElementStyleReader_Unlocate(&reader);
	/* if the value of content: is none or normal, even an element is not inserted */
	if (content){
		if (in_pseudo_id == SLIM_TKID_CSSPD_before)
			next_element_pix = TPageEditor_FirstChild(editor, in_editor_element_pix);
		else
			next_element_pix = slim_pix_nil;
		bt = *in_before_info;
		bt.fElementPix = next_element_pix;
		editor_element_pix = slim_pix_nil;
		ok = TPageEditor_AppendPseudoElement(editor, in_box->uElement.fBase.fEditorElement, &bt, in_box_pix,
			&style, in_pseudo_id, &editor_element_pix);
		if (ok && editor_element_pix){
			s = TFixedString_Lock(content);
			len = TFixedString_Length(content);
			ok = TPageOutline_WriteContentStringX(TPageMaker_PageOutline(self), s, len, SLIM_FLAG_NONE, &off, &wlen);
			TFixedString_Unlock(content);
			if (!ok)
				goto error_exit;
			bt.fElementPix = slim_pix_nil;
			editor_text_element = slim_pix_nil;
			ok = TPageEditor_AppendText(editor, editor_element_pix, &bt, off, len, &editor_text_element);
			if (!ok)
				goto error_exit;
			bt.fElementPix = next_element_pix;
			ok = TPageEditor_AppendCloseElement(editor, &bt, editor_element_pix);
			if (!ok)
				goto error_exit;
			editor_element = TPageEditor_LocateItem(editor, in_editor_element_pix);
			if (in_pseudo_id == SLIM_TKID_CSSPD_before) {
				editor_element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_BEFORE;
			} else {
				SLIM_ASSERT(in_pseudo_id == SLIM_TKID_CSSPD_after);
				editor_element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_AFTER;
			}
			TPageEditor_UnlocateItem(editor, in_editor_element_pix);
		}
	}
	TElementStyle_Tidy(&empty_style, style_class);
	TElementStyle_Tidy(&style, style_class);
	return slim_true;
error_exit:
	TElementStyle_Tidy(&empty_style, style_class);
	TElementStyle_Tidy(&style, style_class);
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_CANVAS
static slim_bool
THTMLPageMaker_OpenCANVAS(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TBrowserPane_EnableCanvasElement(self->fBase.fPane)) {
		slim_bool ok;
		ok = TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
				in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
		if (ok) {
			SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
		}
		return ok;
	}

	if (!TPageEditor_AppendCanvasElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, in_box->uCanvasElement.fPageCanvas, &in_box->uElement.fBase.fEditorElement)) {
		return slim_false;
	}
#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_Element *elem;
		elem = TPageEditor_LocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
		elem->fDebugOutlinePix = in_box_pix;
		TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
	}
#endif

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	/* actually if canvas tag is disabled, this statement will never be executed. */
	/* this statement is left outside of the define statement to avoid compiler warning. */
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_CANVAS */

#ifdef SLIM_CONFIG_USE_MEDIA
slim_int
slim_media_create_http_header(THTTPStreamClass *in_http_class, slim_char *in_s, slim_int in_len, TString *out_string)
{
	TString param_value;
	TString cookie;
	TURLString url;
	slim_bool ok;
	slim_pix auth_info_pix;
	slim_pix auth_node_pix;
	TString cred;
	slim_char *prefix_auth_field;
	slim_int prefix_auth_field_len;
	slim_char *line_break = SLIM_MIME_CRLF;
	slim_int line_break_len = SLIM_MIME_CRLF_LEN;

	url = URLString_NewSS(in_s, in_len);
	if (!url) {
		return SLIM_E_NOMEM;
	}
	cookie = HTTPStream_MakeCookiesString(in_http_class, url, TURLString_IsHTTPS(url));

	/* make auth string */
	auth_info_pix = HTTPStream_FindAuthInfoPix(in_http_class, SLIM_HTTP_AUTH_TARGET_PAGE, url, slim_nil, -1, slim_nil, &auth_node_pix);
	if (auth_info_pix != slim_pix_nil && auth_node_pix != slim_pix_nil) {
	    cred = THTTPAuthCache_MakeCred(&(in_http_class->fAuthCache), auth_info_pix, auth_node_pix, SLIM_T("GET"), url, slim_nil);
	} else {
		cred = slim_nil;
	}
	TURLString_Delete(url);

	param_value = slim_nil;
	if (cookie) {
		param_value = String_NewSS(SLIM_T("Cookie: "), 8);
		if (!param_value) {
			TString_Delete(cookie);
			return SLIM_E_NOMEM;
		}
		ok = TString_AppendTS(param_value, cookie);
		if (!ok) {
			TString_Delete(param_value);
			TString_Delete(cookie);
			return SLIM_E_NOMEM;
		}
		TString_Delete(cookie);
		ok = TString_AppendSS(param_value, line_break, line_break_len);
		if (!ok) {
			TString_Delete(param_value);
			return SLIM_E_NOMEM;
		}
	}
	if (cred) {
		prefix_auth_field = SLIM_T("Authorization: ");
		prefix_auth_field_len = 15;
		if (!param_value) {
			param_value = String_NewSS(prefix_auth_field, prefix_auth_field_len);
			if (!param_value) {
				TString_Delete(cred);
				return SLIM_E_NOMEM;
			}
		} else {
			ok = TString_AppendSS(param_value, prefix_auth_field, prefix_auth_field_len);
			if (!ok) {
				TString_Delete(param_value);
				TString_Delete(cred);
				return SLIM_E_NOMEM;
			}
		}
		ok = TString_AppendTS(param_value, cred);
		if (!ok) {
			TString_Delete(param_value);
			TString_Delete(cred);
			return SLIM_E_NOMEM;
		}
		TString_Delete(cred);
		ok = TString_AppendSS(param_value, line_break, line_break_len);
		if (!ok) {
			TString_Delete(param_value);
			return SLIM_E_NOMEM;
		}
	}
	*out_string = param_value;
	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_OpenMEDIA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AddElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info->fElementPix, in_style, slim_nil, slim_true, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	if (!in_box->uMediaElement.fEmbedInfo)	
	{
		in_box->uMediaElement.fEmbedInfo = slim_memory_alloc(sizeof(TPageEmbedInfo));
		TPageEmbedInfo_Initialize(in_box->uMediaElement.fEmbedInfo);
	}

	return slim_true;
}

static slim_bool
THTMLPageMaker_OpenSOURCE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
						 THTMLBox *in_box, TElementStyle *in_style)
{

	if (!TPageEditor_AddElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info->fElementPix, in_style, slim_nil, slim_true, &in_box->uElement.fBase.fEditorElement))
		return slim_false;			
	
	return slim_true;
}


static slim_bool THTMLPageMaker_PrepareEMBEDTabbable(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box);
#define TPageEmbedInfo_Media_AddParam(self, parser, dest, charset, name, name_len, value, value_len) (TPageEmbedInfo_Media_AddParamX((self), (parser), (dest), (charset), (name), (name_len), (value), (value_len), (slim_false)))
#define TPageEmbedInfo_Media_AddParamNotUseFormatCDATA(self, parser, dest, charset, name, name_len, value, value_len) (TPageEmbedInfo_Media_AddParamX((self), (parser), (dest), (charset), (name), (name_len), (value), (value_len), (slim_true)))
#define TPageEmbedInfo_Media_AddParamHTTPHeader(self, parser, dest, charset, value, value_len) (TPageEmbedInfo_Media_AddParamHTTPHeaderX((self), (parser), (dest), (charset), (value), (value_len), (slim_false)))
#define TPageEmbedInfo_Media_AddParamHTTPHeaderOfChild(self, parser, dest, charset, value, value_len) (TPageEmbedInfo_Media_AddParamHTTPHeaderX((self), (parser), (dest), (charset), (value), (value_len), (slim_true)))

static void
TPageEmbedInfo_Media_AddParamX(TPageEmbedInfo *self, TContentParser *in_parser, slim_char **inout_dest, slim_int in_charset, slim_char *in_name, slim_int in_name_len, slim_char *in_value, slim_int in_value_len, slim_bool in_is_not_use_format_cdata)
{
	slim_int len;

	SLIM_ASSERT(in_name && in_name_len > 0);

	if (self->fArgn)
		self->fArgn[self->fArgc] = *inout_dest;
	len = slim_format_ss(*inout_dest, in_name, in_name_len);
	if (*inout_dest)
		*inout_dest += len;
	self->fAttrLen += len;
	if (in_value && in_value_len >= 0) {
		if (self->fArgv)
			self->fArgv[self->fArgc] = *inout_dest;
		if (in_is_not_use_format_cdata) {
			len = slim_format_ss(*inout_dest, in_value, in_value_len);
		} else {
			len = TContentParser_FormatCDATA(in_parser, *inout_dest, in_value, in_value_len, in_charset, in_charset, SLIM_CDATAFMT_CASE_GENERIC);
		}
	} else {
		if (self->fArgv)
			self->fArgv[self->fArgc] = slim_nil;
		len = 0;
	}
	if (*inout_dest)
		*inout_dest += len;
	self->fAttrLen += len;
	len = slim_format_char(*inout_dest, 0);
	if (*inout_dest)
		*inout_dest += len;
	self->fAttrLen += len;
	self->fArgc++;
}

static slim_int
TPageEmbedInfo_Media_AddParamHTTPHeaderX(TPageEmbedInfo *self, TContentParser *in_parser, slim_char **inout_dest, slim_int in_charset, slim_char *in_value, slim_int in_value_len, slim_bool is_child)
{
	slim_char *param_name;
	slim_int param_name_len;
	TString param_value;
	THTTPStreamClass *http_class;
	slim_int err;

	if (is_child) {
		param_name = SLIM_T("child_http_header");
		param_name_len = 17 + 1 /* \0 */;
	} else {
		param_name = SLIM_T("http_header");
		param_name_len = 11 + 1 /* \0 */;
	}

	/* make cookie string */
	http_class = TBrowser_HTTPStreamClass(TContentParser_Browser(in_parser));
	SLIM_ASSERT(http_class);
	err = slim_media_create_http_header(http_class, in_value, in_value_len, &param_value);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		return SLIM_E_NOMEM;
	}
	if (!param_value) {
		TPageEmbedInfo_Media_AddParamNotUseFormatCDATA(self, in_parser, inout_dest, in_charset, param_name, param_name_len, slim_nil, 0);
	} else {
		TPageEmbedInfo_Media_AddParamNotUseFormatCDATA(self, in_parser, inout_dest, in_charset, param_name, param_name_len, TString_Lock(param_value), TString_Length(param_value));
		TString_Unlock(param_value);
		TString_Delete(param_value);
	}

	return SLIM_E_OK;
}

static void
TPageEmbedInfo_Media_AddParamTagName(TPageEmbedInfo *self, THTMLPageMaker *in_pmaker, THTMLBox *in_box)
{
	slim_char *dest;
	slim_int charset;
	TPageOutline *outline;
	TContentParser *parser;
	THTMLElementInfo *info;
	slim_char *param_name;
	slim_int param_name_len;
	slim_char *param_value;
	slim_int param_value_len;

	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	SLIM_ASSERT(info == SLIM_TOKEN_HTEL_video || info == SLIM_TOKEN_HTEL_audio);

	param_name = SLIM_T("tag_name");
	param_name_len = 8 + 1 /* \0 */;
	if (info == SLIM_TOKEN_HTEL_video) {
		param_value = SLIM_T("video");
		param_value_len = 5 + 1 /* \0 */;
	} else { /* info == SLIM_TOKEN_HTEL_audio */
		SLIM_ASSERT(info == SLIM_TOKEN_HTEL_audio);
		param_value = SLIM_T("audio");
		param_value_len = 5 + 1 /* \0 */;
	}

	outline = THTMLPageMaker_PageOutline(in_pmaker);
	charset = TPageOutline_ContentStringCharSet(outline);
	parser  = THTMLPageMaker_ContentParser( in_pmaker );

	dest = self->fAttr;
	if (dest)
		dest += self->fAttrLen;

	TPageEmbedInfo_Media_AddParamNotUseFormatCDATA(self, parser, &dest, charset, param_name, param_name_len, param_value, param_value_len);
}

static slim_int
TPageEmbedInfo_Media_CollectAttr(TPageEmbedInfo *self, TContentParser *in_parser, TPageOutline *in_outline, slim_pix in_attr_pix)
{
	slim_char *dest, *value_s;
	slim_int len, charset, value_len;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_split_ss ss;
	slim_bool is_src_attr;
	slim_int err;
	slim_bool source_attr = slim_false;

	if (in_attr_pix == slim_pix_nil)
		return SLIM_E_OK; /* no attribute */

	charset = TPageOutline_ContentStringCharSet(in_outline);
	dest = self->fAttr;
	if (dest)
		dest += self->fAttrLen;
	TOutlineAttributesReader_Start(&reader, in_outline, in_attr_pix);
	while (TOutlineAttributesReader_Next(&reader, &id, &value_s, &value_len)){
		if(TOutlineNameID_Lock(id, slim_false, &ss)){
			/* name */
			if (self->fArgn)
				self->fArgn[self->fArgc] = dest;
			len = slim_format_ss(dest, ss.s, ss.len);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			len = slim_format_char(dest, 0);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			/* value */
			if (self->fArgv)
				self->fArgv[self->fArgc] = dest;
			is_src_attr = slim_ss_istreq_ss(ss.s, ss.len, SLIM_T("src"), 3);
			if (is_src_attr) {
				source_attr = slim_true;
				/* replace to absolute URL */
				value_s = self->fSrc.s;
				value_len = self->fSrc.len;
			}
			len = TContentParser_FormatCDATA(in_parser, dest, value_s,
				value_len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			len = slim_format_char(dest, 0);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			TOutlineNameID_Unlock(id, slim_false);
			self->fArgc++;
			if (is_src_attr) {
				err = TPageEmbedInfo_Media_AddParamHTTPHeader(self, in_parser, &dest, charset, value_s, value_len);
				if (err != SLIM_E_OK) {
					TOutlineAttributesReader_End(&reader);
					return err;
				}
			}
		}

	}

	if (!source_attr)
	{		
				
		if (!(slim_nil == self->fAltSrc.s || self->fAltSrc.len <=0))
		{
				if (self->fArgn)
					self->fArgn[self->fArgc] = dest;
				len = slim_format_ss(dest, SLIM_T("src"), 3);
				if (dest)
					dest += len;
				self->fAttrLen += len;
				len = slim_format_char(dest, 0);
				if (dest)
					dest += len;
				self->fAttrLen += len;
				/* value */
				if (self->fArgv)
					self->fArgv[self->fArgc] = dest;
				
				/* replace to absolute URL */
			value_s = self->fAltSrc.s;
			value_len = self->fAltSrc.len;
				
				len = TContentParser_FormatCDATA(in_parser, dest, value_s,
					value_len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC);
				
				if (dest)
					dest += len;
				self->fAttrLen += len;
				len = slim_format_char(dest, 0);
				if (dest)
					dest += len;
				self->fAttrLen += len;
				self->fArgc++;	
				
		}			
		
	}
	TOutlineAttributesReader_End(&reader);

	return SLIM_E_OK;
}

static slim_bool
THTMLPageMaker_CloseMEDIA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent,
	TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box)
{
		
	slim_int off, len;
	slim_char *s;
	TPageOutline *outline;
	TContentParser* parser;
	TNetDoc *netdoc;
	TURLString abs_url = slim_nil;
	slim_int err;
	TPageEmbedInfo* info = in_box->uMediaElement.fEmbedInfo;

	slim_bool ok;

	outline = THTMLPageMaker_PageOutline(self);
	parser  = THTMLPageMaker_ContentParser(self);

	if (in_box->uMediaElement.fState != SLIM_HTMLBOX_MEDIA_STATE_PREPARED)
		return slim_true;

	if (!in_box->uElement.fBase.fEditorElement)
		return slim_true;

	s = TPageOutline_LockContentString(outline, 0);
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &off, &len) && off >= 0){
		netdoc = THTMLPageMaker_NetDoc(self);
		err = URLString_MakeAbsoluteURL(TNetDoc_BaseURL(netdoc), s + off, len,
			&netdoc->fClass->fBrowser->fURLSchemeInfoClass, &abs_url, slim_nil);
		if (err != SLIM_E_OK) {
			return slim_false;
		}
		SLIM_SPLIT_SS_SET(info->fSrc, TURLString_Locate(abs_url), TURLString_Length(abs_url));
		TURLString_Unlocate(abs_url);
	}
	SLIM_SPLIT_SS_SET(info->fType, SLIM_T("application/x-media-plugin"), 26);
	TPageEmbedInfo_Media_AddParamTagName(info, self, in_box);
	err = TPageEmbedInfo_Media_CollectAttr(info, parser, outline, in_box->uElement.fBase.fAttrPix);
	if (err != SLIM_E_OK) {
		return slim_false;
	}
	if (!TPageEmbedInfo_Alloc(info)) {
		if (abs_url)
			TURLString_Delete(abs_url);
		TPageEmbedInfo_Finalize(info);
		TPageOutline_UnlockContentString(outline);
		return slim_false;
	}
	TPageEmbedInfo_Media_AddParamTagName(info, self, in_box);
	err = TPageEmbedInfo_Media_CollectAttr(info, parser, outline, in_box->uElement.fBase.fAttrPix);
	if (err != SLIM_E_OK) {
		return slim_false;
	}
	SLIM_ASSERT(in_box->uEmbedElement.fPageEmbed != slim_pix_nil);
	ok = TPageEditor_AppendCloseMediaElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box->uElement.fBase.fEditorElement, in_box->uEmbedElement.fPageEmbed, info);
	if (abs_url)
		TURLString_Delete(abs_url);
	if (in_box->uMediaElement.fCandidate == slim_pix_nil) {
		/* resource selection has never been progressed, so it is safe to initialize uMediaElement.fNextCandidate here */
		in_box->uMediaElement.fNextCandidate = TPageOutline_FirstChild(outline, in_box_pix);
	}
	TPageOutline_UnlockContentString(outline);
	TPageEmbedInfo_Finalize(info);

	return ok;
}

static slim_bool
THTMLPageMaker_CloseSOURCE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent,
						  TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box)
{

	slim_int value_off, value_len;	
	slim_char * fURLStr = slim_nil;
	slim_int fURLLen;
	TURLString abs_url = slim_nil;
	slim_char * fMediaStr = slim_nil;
	slim_int fMediaLen;
	slim_int err = SLIM_E_OK;
	TNetDoc *netdoc = self->fBase.fNetDoc;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TPageEmbedInfo* info = in_parent->uMediaElement.fEmbedInfo;
	TBrowser* browser = TPageMaker_Browser(&(self->fBase));	
	TMIMEInfoClass* mime_class = &(browser->fMIMEInfoClass);	
	slim_pix mimetype_pix = slim_pix_nil;
	slim_char * fMIMEStr = slim_nil;
	slim_int fMIMELen;
	slim_bool setNewSrc = slim_true;
	
	slim_char media_types = 0;
	slim_char is_media_matched = 0;
	
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	
	if ((in_box->uElement.fBase.fEditorElement == slim_pix_nil) ||
		(!TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info,in_box->uElement.fBase.fEditorElement)))
	{
			return slim_false;
	}

	if ((slim_nil == in_parent->uMediaElement.fEmbedInfo->fAltSrc.s) || (in_parent->uMediaElement.fEmbedInfo->fAltSrc.len <=0))
	{	
		fURLStr = TPageOutline_LockContentString(outline, 0);
		if ((THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &value_off, &value_len) && value_off) >= 0)
		{

			fURLStr = TPageOutline_LockContentString(outline, 0);
			fURLLen = value_len;								
			
			netdoc = THTMLPageMaker_NetDoc(self);
			err = URLString_MakeAbsoluteURL(TNetDoc_BaseURL(netdoc), fURLStr + value_off, value_len,
				&netdoc->fClass->fBrowser->fURLSchemeInfoClass, &abs_url, slim_nil);
			if (err != SLIM_E_OK) 
				return slim_false;
			
		}
		else		
		{			
			fURLStr = slim_nil;
			fURLLen = -1;
			setNewSrc = slim_false;
		}
			
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &value_off, &value_len) && (value_off >= 0))
			{
			fMIMEStr = TPageOutline_LockContentString(outline, value_off);
			fMIMELen = value_len;	
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
			outline->fMimeType=FixedString_NewSS(fMIMEStr,fMIMELen);
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/

			mimetype_pix = MIMEInfo_FindMIMETypePixBySS(mime_class, fMIMEStr, value_len, slim_false);
			if (slim_pix_nil == mimetype_pix)
			{
				setNewSrc = slim_false;
			}
			}	
			
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_media, &value_off, &value_len) && (value_off >= 0))
		{
			fMediaStr = TPageOutline_LockContentString(outline, value_off);
			fMediaLen = value_len;

			media_types = slim_www_read_html_media(depot, fMediaStr, fMediaLen);
			TPageOutline_UnlockContentString(outline);
						
			is_media_matched = TCSSParser_CanAcceptMediaTypes(&depot->fCSSParser, media_types);

			if (!is_media_matched)
			{
				setNewSrc = slim_false;
			}
		
		}
		if (setNewSrc)
		{			
			SLIM_SPLIT_SS_SET(info->fAltSrc, TURLString_Locate(abs_url), TURLString_Length(abs_url));			
		}
		if (abs_url)
			TURLString_Unlocate(abs_url);	
	
	}

	return slim_true;	
	
}


slim_bool
THTMLPageMaker_NotifyCreateMEDIAElement(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box)
{
	TPageEmbedInfo info;
	slim_int ret;
	TPageEditor *editor;
	slim_pix plugin_pix;
	TPageEmbed *page_embed;

	SLIM_ASSERT(in_box->uEmbedElement.fPageEmbed == slim_pix_nil);
	if (in_box->uEmbedElement.fPageEmbed != slim_pix_nil) {
		/* This function is used for createElement().
		   So TPageEmbed has not been created yet.
		   For safety. */
		return slim_false;
	}

	TPageEmbedInfo_Initialize(&info);
	SLIM_SPLIT_SS_SET(info.fType, SLIM_T("application/x-media-plugin"), 26);
	TPageEmbedInfo_Media_AddParamTagName(&info, self, in_box);
	if (!TPageEmbedInfo_Alloc(&info)) {
		TPageEmbedInfo_Finalize(&info);
		return slim_false;
	}
	TPageEmbedInfo_Media_AddParamTagName(&info, self, in_box);

	in_box->uEmbedElement.fPageEmbed = TPageDepot_NewPageEmbed(TPageMaker_PageDepot(self), in_outline_pix);
	if (in_box->uEmbedElement.fPageEmbed == slim_pix_nil) {
		TPageEmbedInfo_Finalize(&info);
		return slim_false;
	}
	in_box->uMediaElement.fState = SLIM_HTMLBOX_MEDIA_STATE_CREATED;

	ret = SLIM_E_OK;
	page_embed = TPageDepot_LockItem(THTMLPageMaker_PageDepot(self), in_box->uEmbedElement.fPageEmbed);
	if (!(page_embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE)) {
		info.fWidth = 50;
		info.fHeight = 50;
		editor = TPageMaker_PageEditor(self);
		ret = TNSPlugin_NewInstance(editor->fClass->fNSPlugin, editor->fPane, in_box->uEmbedElement.fPageEmbed, &info, &plugin_pix);
		if (ret == SLIM_E_OK) {
			page_embed->fEmbedFlag |= SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE;
		}
	}	
	TPageDepot_UnlockItem(THTMLPageMaker_PageDepot(self), in_box->uEmbedElement.fPageEmbed);

	TPageEmbedInfo_Finalize(&info);

	if (ret != SLIM_E_OK) {
		return slim_false;
	}

	return slim_true;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

slim_bool
THTMLPageMaker_OpenElementBox(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style)
{
	TCSSParser *css_parser = &TPageMaker_PageDepot(self)->fCSSParser;
	THTMLPageMakerProgressState *state = self->fCurrentState;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box), *parent_info;
	slim_bool ok;
	
	if ((self->fPageMakerFlag & SLIM_HTMLMAKER_FRAMING)
			&& !(info->fFlag & SLIM_HTELEM_PARSER_FRAMER)){
		return slim_true;
	}

	ok = slim_true;
retry:
	if (!(state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT)){
		if (info) {
			switch (info->fBase.fID) {
			case SLIM_TKID_HTEL_title:
				ok = THTMLPageMaker_OpenTITLE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
				break;
			case SLIM_TKID_HTEL_meta:
				ok = THTMLPageMaker_OpenMETA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
				break;
			case SLIM_TKID_HTEL_body:
				parent_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_parent);
				if (parent_info == SLIM_TOKEN_HTEL_html) {
					state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_INELEMROOT;
					goto retry;
				}
				break;
			case SLIM_TKID_HTEL_frameset:
				parent_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_parent);
				if ((parent_info == SLIM_TOKEN_HTEL_html) &&
					(THTMLPageMaker_PageOutline(self)->fFlag & SLIM_OUTLINE_FRAMING) &&
					(TPageOutline_FindHTMLFrameSetElement(THTMLPageMaker_PageOutline(self)) == in_box_pix)) {
					state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_INELEMROOT;
					self->fPageMakerFlag |= SLIM_HTMLMAKER_FRAMING;
					goto retry;
				}
				break;
			}
		}
	} else if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_HTEL_html:
			break;
		case SLIM_TKID_HTEL_title:
			ok = THTMLPageMaker_OpenTITLE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_meta:
			ok = THTMLPageMaker_OpenMETA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_body:
			ok = THTMLPageMaker_OpenBODY(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_frameset:
			ok = THTMLPageMaker_OpenFRAMESET(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_frame:
			if (!TBrowserPane_EnablePseudoFrame(TPageMaker_Pane(self))) {
				ok = THTMLPageMaker_OpenFRAME(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
				break;
			}
			/* fall through */
		case SLIM_TKID_HTEL_iframe:
			ok = THTMLPageMaker_OpenIFRAME(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_TKID_HTEL_canvas:
			ok = THTMLPageMaker_OpenCANVAS(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_video:
		case SLIM_TKID_HTEL_audio:
			ok = THTMLPageMaker_OpenMEDIA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_source:
			ok = THTMLPageMaker_OpenSOURCE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
				
#endif /* SLIM_CONFIG_USE_MEDIA */
		case SLIM_TKID_HTEL_br:
			ok = THTMLPageMaker_OpenBR(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_form:
			ok = THTMLPageMaker_OpenFORM(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL__end_form:
			break;
		case SLIM_TKID_HTEL_input:
			ok = THTMLPageMaker_OpenINPUT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
 		case SLIM_TKID_HTEL_output:
 			ok = THTMLPageMaker_OpenOUTPUT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
 			break;
		case SLIM_TKID_HTEL_img:
			ok = THTMLPageMaker_OpenIMG(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_a:
		case SLIM_TKID_HTEL_area:
			ok = THTMLPageMaker_OpenA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_table:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTABLE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			else
				ok = THTMLPageMaker_OpenTBLOCK(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_caption:
		case SLIM_TKID_HTEL__x_caption:
		case SLIM_TKID_HTEL__x_tr:
		case SLIM_TKID_HTEL__x_td:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTCAPTION(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			else
				ok = THTMLPageMaker_OpenTBLOCK(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_tbody:
		case SLIM_TKID_HTEL_thead:
		case SLIM_TKID_HTEL_tfoot:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTBODY(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			else
				ok = THTMLPageMaker_OpenTBLOCK(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_tr:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTROW(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			else
				ok = THTMLPageMaker_OpenTINLINE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_th:
		case SLIM_TKID_HTEL_td:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTCELL(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			else
				ok = THTMLPageMaker_OpenTINLINE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_col:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTCOL(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_colgroup:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_OpenTCOLGROUP(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_marquee:
			ok = THTMLPageMaker_OpenMARQUEE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_embed:
			ok = THTMLPageMaker_OpenEMBED(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_ul:
		case SLIM_TKID_HTEL_ol:
		case SLIM_TKID_HTEL_dir:
		case SLIM_TKID_HTEL_menu:
			ok = THTMLPageMaker_OpenList(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_li:
			ok = THTMLPageMaker_OpenLI(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_button:
			ok = THTMLPageMaker_OpenBUTTON(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_object:
			ok = THTMLPageMaker_OpenOBJECT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_applet:
			ok = THTMLPageMaker_OpenAPPLET(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_hr:
			ok = THTMLPageMaker_OpenHR(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_label:
			ok = THTMLPageMaker_OpenLABEL(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_textarea:
			ok = THTMLPageMaker_OpenTEXTAREA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_script:
			ok = THTMLPageMaker_OpenSCRIPT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_select:
			ok = THTMLPageMaker_OpenSELECT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_datalist:
			ok = THTMLPageMaker_OpenDATALIST(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_option:
			ok = THTMLPageMaker_OpenOPTION(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_optgroup:
			ok = THTMLPageMaker_OpenOPTGROUP(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_progress:
			ok = THTMLPageMaker_OpenPROGRESS(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_p:
		case SLIM_TKID_HTEL_pre:
		case SLIM_TKID_HTEL_plaintext:
		case SLIM_TKID_HTEL_xmp:
			ok = THTMLPageMaker_OpenP(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		case SLIM_TKID_HTEL_wbr:
			ok = THTMLPageMaker_OpenWBR(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
			break;
		default:
			ok = TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
				in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
			if (ok)
				SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
			break;
		}
	}

	if (ok && in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
		TPageEditor_ElementValidateEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
	}
	if (ok && (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT) &&
		in_box->uElement.fBase.fEditorElement != slim_pix_nil &&
		TCSSParser_ContainPseudo(css_parser, in_box->uElement.fStyle, SLIM_TKID_CSSPD_before)) {
		ok = THTMLPageMaker_HandleCSSBeforeAfter(self, SLIM_TKID_CSSPD_before, in_before_info,
			in_box_pix, in_box, info, in_box->uElement.fBase.fEditorElement);
	}
	return ok;
}

#ifdef SLIM_CONFIG_USE_CANVAS
static slim_bool
THTMLPageMaker_CloseCANVAS(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	slim_bool ok;

	if (!TBrowserPane_EnableCanvasElement(self->fBase.fPane)) {
		if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
			ok = TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info,
				in_box->uElement.fBase.fEditorElement);
			return ok;
		}
	}

	return slim_true;
}
#endif /* SLIM_CONFIG_USE_CANVAS */

slim_bool
THTMLPageMaker_CloseElementBox(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	TCSSParser *css_parser = &TPageMaker_PageDepot(self)->fCSSParser;
	THTMLPageMakerProgressState *state = self->fCurrentState;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	slim_bool ok = slim_true;

	if ((self->fPageMakerFlag & SLIM_HTMLMAKER_FRAMING)
			&& !(info->fFlag & SLIM_HTELEM_PARSER_FRAMER)) {
		return slim_true;
	}
	
	if (!(state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT)) {
		if (info) {
			switch (info->fBase.fID) {
			case SLIM_TKID_HTEL_title:
				ok = THTMLPageMaker_CloseTITLE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
				break;
			case SLIM_TKID_HTEL_meta:
				ok = THTMLPageMaker_CloseMETA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
				break;
			}
		}
		return ok;
	}

	if (in_box->uElement.fBase.fEditorElement != slim_pix_nil &&
		TCSSParser_ContainPseudo(css_parser, in_box->uElement.fStyle, SLIM_TKID_CSSPD_after)) {
		ok = THTMLPageMaker_HandleCSSBeforeAfter(self, SLIM_TKID_CSSPD_after, in_before_info,
			in_box_pix, in_box, info, in_box->uElement.fBase.fEditorElement);
	}

	if (ok && info != slim_nil) {
		switch (info->fBase.fID){
		case SLIM_TKID_HTEL_title:
			ok = THTMLPageMaker_CloseTITLE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_body:
		case SLIM_TKID_HTEL_frameset:
			ok = THTMLPageMaker_CloseBODY(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_textarea:
			ok = THTMLPageMaker_CloseTEXTAREA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_select:
			ok = THTMLPageMaker_CloseSELECT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_datalist:
			ok = THTMLPageMaker_CloseDATALIST(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_option:
			ok = THTMLPageMaker_CloseOPTION(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_map:
			ok = THTMLPageMaker_CloseMAP(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_object:
			ok = THTMLPageMaker_CloseOBJECT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_applet:
			ok = THTMLPageMaker_CloseAPPLET(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_table:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_CloseTABLE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			else
				ok = THTMLPageMaker_CloseTBLOCK(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_caption:
		case SLIM_TKID_HTEL__x_caption:
		case SLIM_TKID_HTEL__x_tr:
		case SLIM_TKID_HTEL__x_td:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_CloseTCAPTION(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			else
				ok = THTMLPageMaker_CloseTBLOCK(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_tbody:
		case SLIM_TKID_HTEL_thead:
		case SLIM_TKID_HTEL_tfoot:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_CloseTBODY(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			else
				ok = THTMLPageMaker_CloseTBLOCK(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_tr:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_CloseTROW(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			else
				ok = THTMLPageMaker_CloseTINLINE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_th:
		case SLIM_TKID_HTEL_td:
			if (THTMLPageMaker_TableLayout(self) != SLIM_PREF_TABLELAYOUT_ASBLOCK)
				ok = THTMLPageMaker_CloseTCELL(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			else
				ok = THTMLPageMaker_CloseTINLINE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_label:
			ok = THTMLPageMaker_CloseLABEL(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_script:
			ok = THTMLPageMaker_CloseSCRIPT(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_meta:
			ok = THTMLPageMaker_CloseMETA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_TKID_HTEL_canvas:
			ok = THTMLPageMaker_CloseCANVAS(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_video:
		case SLIM_TKID_HTEL_audio:
			ok = THTMLPageMaker_CloseMEDIA(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_source:
			ok = THTMLPageMaker_CloseSOURCE(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
#endif /* SLIM_CONFIG_USE_MEDIA */
		case SLIM_TKID_HTEL_progress:
			ok = THTMLPageMaker_ClosePROGRESS(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
			break;
		case SLIM_TKID_HTEL_html:
		case SLIM_TKID_HTEL_frame:
		case SLIM_TKID_HTEL_iframe:
		case SLIM_TKID_HTEL_br:
		case SLIM_TKID_HTEL__end_form:
		case SLIM_TKID_HTEL_input:
		case SLIM_TKID_HTEL_img:
		case SLIM_TKID_HTEL_col:
		case SLIM_TKID_HTEL_colgroup:
		case SLIM_TKID_HTEL_embed:
		case SLIM_TKID_HTEL_optgroup:
			break;
		case SLIM_TKID_HTEL_a:
		case SLIM_TKID_HTEL_area:
			state->fPseudoA = SLIM_CSS_PSEUDO_NONE;
			/* go through */
		default:
			if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
				ok = TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info,
					in_box->uElement.fBase.fEditorElement);
			}
			break;
		}
	}
	return ok;
}

/* returns in_box_pix is in <head> including <head> itself */
slim_bool
THTMLPageMaker_InHead(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	slim_bool t;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	if (in_box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
			&& info == SLIM_TOKEN_HTEL_head){
		return slim_true;
	}
	in_box_pix = THTMLPageMaker_ParentItem(self, in_box_pix);
	while (in_box_pix){
		in_box = THTMLPageMaker_LocateItem(self, in_box_pix);
		t = (in_box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT &&
			info == SLIM_TOKEN_HTEL_head);
		THTMLPageMaker_UnlocateItem(self, in_box_pix);
		in_box_pix = THTMLPageMaker_ParentItem(self, in_box_pix);
		if (t)
			return slim_true;
	}
	return slim_false;
}

slim_bool
THTMLPageMaker_OpenTITLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT)
		state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
	else
		return slim_true;
	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTITLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT)
		state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_NOTEXT;
	else
		return slim_true;
	if (in_box->uElement.fBase.fEditorElement
		&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_InitBODYStyle(THTMLPageMaker *self, TElementStyle *in_html_style,
							 TElementStyle *in_style, TElementStyle *in_root_style,
							 slim_bool *out_ignore_body_background, slim_bool *out_ignore_body_overflow,
							 slim_int *out_overflow_x, slim_int *out_overflow_y)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	TElementStyleReader body_reader, html_reader, root_reader;
	TColor root_color, body_color, root_bgcolor;
	TURLString root_bgimage;
	slim_int root_overflow_x, root_overflow_y;
	
	*out_ignore_body_background = slim_false;
	*out_ignore_body_overflow = slim_false;

	style_class = THTMLPageMaker_ElementStyleClass(self);
	TElementStyle_Initialize(&empty_style, style_class);

	TElementStyleReader_Locate(&html_reader, in_html_style, style_class);
	TElementStyleReader_Locate(&body_reader, in_style, style_class);

	root_color = TElementStyleReader_Color(&html_reader);
	body_color = TElementStyleReader_Color(&body_reader);
	if (TElementStyleReader_IsInherit(&body_reader, SLIM_STYLE_NAME_COLOR))
		state->fBodyColor = root_color;	/* obsolete */
	else
		state->fBodyColor = body_color;	/* obsolete */

	root_bgcolor = TElementStyleReader_BackgroundColor(&html_reader);
	root_bgimage = TElementStyleReader_BackgroundImage(&html_reader);
	if (root_bgcolor == SLIM_COLOR_TRANSPARENT && root_bgimage == slim_nil) {
		*out_ignore_body_background = slim_true;
	}

	TElementStyleReader_OverflowXY(&html_reader, &root_overflow_x, &root_overflow_y);
	if (root_overflow_x == SLIM_STYLE_ENUM_VISIBLE) {
		SLIM_ASSERT(root_overflow_y == SLIM_STYLE_ENUM_VISIBLE);
		*out_ignore_body_overflow = slim_true;
	}

	TElementStyleReader_Unlocate(&body_reader);
	TElementStyleReader_Unlocate(&html_reader);

	if (!ElementStyle_StartInit(&style_init, style_class, in_root_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) {
		TElementStyle_Tidy(&empty_style, style_class);
		return slim_false;
	}
	ElementStyle_Init_AddStyle(&style_init, in_html_style);
	TElementStyleReader_Locate(&body_reader, in_style, style_class);
	if (*out_ignore_body_background) {
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, &body_reader);
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, &body_reader);
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT, &body_reader);
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_BACKGROUND_REPEAT, &body_reader);
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_BACKGROUND_POSITION, &body_reader);
	}
	if (*out_ignore_body_overflow) {
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_OVERFLOW_X, &body_reader);
		ElementStyle_Init_ImportTuple(&style_init, SLIM_STYLE_NAME_OVERFLOW_Y, &body_reader);
	}
	TElementStyleReader_Unlocate(&body_reader);
	if (!ElementStyle_EndInit(&style_init)) {
		TElementStyle_Tidy(&empty_style, style_class);
		return slim_false;
	}

	TElementStyleReader_Locate(&root_reader, in_root_style, style_class);
	TElementStyleReader_OverflowXY(&root_reader, out_overflow_x, out_overflow_y);
	TElementStyleReader_Unlocate(&root_reader);
	return slim_true;
}

void
THTMLPageMaker_MarkBODYAsIgnoreBackground(THTMLPageMaker *self, slim_pix in_element_pix,
	slim_bool in_ignore_background)
{
	TPageEditor *editor;

	editor = TPageMaker_PageEditor(self);
	if (in_ignore_background) {
		editor->fOmitDrawBGBoxPix = TPageEditor_ElementBGImageBoxPix(editor, in_element_pix);
	} else {
		editor->fOmitDrawBGBoxPix = slim_pix_nil;
	}
}

slim_bool
THTMLPageMaker_OpenBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TElementStyleClass *style_class;
	TElementStyle html_style, root_style;
	slim_int overflow_x, overflow_y;
	slim_bool ignore_background, ignore_overflow;

	style_class = THTMLPageMaker_ElementStyleClass(self);
	TElementStyle_Initialize(&html_style, style_class);
	TElementStyle_Initialize(&root_style, style_class);
	
	if (!THTMLPageMaker_PrepareElementStyle(self, in_parent_pix, in_parent, &html_style))
		goto error_exit;
	if (!THTMLPageMaker_InitBODYStyle(self, &html_style, in_style, &root_style,
		&ignore_background, &ignore_overflow, &overflow_x, &overflow_y))
		goto error_exit;

	/* other attribute */
	TPageLayout_StartBodyX(THTMLPageMaker_PageLayout(self), overflow_x, overflow_y);
	if (!TPageEditor_StartBody(TPageMaker_PageEditor(self), in_box_pix,
		&root_style, in_style, ignore_overflow, &in_box->uElement.fBase.fEditorElement))
		return slim_false;

	TElementStyle_Tidy(&root_style, style_class);
	TElementStyle_Tidy(&html_style, style_class);

	THTMLPageMaker_MarkBODYAsIgnoreBackground(self, in_box->uElement.fBase.fEditorElement, ignore_background);

	state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_NOTEXT;

	return slim_true;

error_exit:
	TElementStyle_Tidy(&html_style, style_class);
	TElementStyle_Tidy(&root_style, style_class);

	return slim_false;
}

slim_bool
THTMLPageMaker_ReplaceBODY(THTMLPageMaker *self)
{
	TPageOutline *outline;
	TElementStyleClass *style_class;
	TElementStyle html_style, root_style, body_style;
	slim_pix html_pix, body_pix;
	THTMLBox *html_box, *body_box;
	slim_int err, overflow_x, overflow_y;
	slim_bool ignore_background, ignore_overflow, ok = slim_true;

	outline = THTMLPageMaker_PageOutline(self);

	style_class = THTMLPageMaker_ElementStyleClass(self);
	TElementStyle_Initialize(&html_style, style_class);
	TElementStyle_Initialize(&root_style, style_class);
	TElementStyle_Initialize(&body_style, style_class);

	html_pix = TPageOutline_FindHTMLElement(outline); SLIM_ASSERT(html_pix != slim_pix_nil);
	body_pix = TPageOutline_FindHTMLBodyElement(outline); SLIM_ASSERT(body_pix != slim_pix_nil);

	html_box = THTMLPageMaker_LockItem(self, html_pix);
	body_box = THTMLPageMaker_LockItem(self, body_pix);

	THTMLPageMaker_StylePrepare_BODY(self, body_pix, body_box);
	if (!TPageDepot_IsInvalidCSSStyle(THTMLPageMaker_PageDepot(self), html_box->uElement.fStyle)) {
		TCSSDict_ReduceLookupEntry(&THTMLPageMaker_PageDepot(self)->fCSSParser.fDict, html_box->uElement.fStyle);
		html_box->uElement.fStyle = slim_pix_nil;
	}
	err = TPageMaker_LookUpCSSStyle0(&self->fBase, html_pix, html_box->uElement.fBase.fAttrPix, &html_box->uElement.fStyle);
	if (err == SLIM_E_NOMEM) {
		ok = slim_false;
		goto error_exit;
	}
	if (!TPageDepot_IsInvalidCSSStyle(THTMLPageMaker_PageDepot(self), body_box->uElement.fStyle)) {
		TCSSDict_ReduceLookupEntry(&THTMLPageMaker_PageDepot(self)->fCSSParser.fDict, body_box->uElement.fStyle);
		body_box->uElement.fStyle = slim_pix_nil;
	}
	err = TPageMaker_LookUpCSSStyle0(&self->fBase, body_pix, body_box->uElement.fBase.fAttrPix, &body_box->uElement.fStyle);
	if (err == SLIM_E_NOMEM) {
		ok = slim_false;
		goto error_exit;
	}

	if (!THTMLPageMaker_PrepareElementStyle(self, html_pix, html_box, &html_style)) {
		ok = slim_false;
		goto error_exit;
	}
	if (!THTMLPageMaker_PrepareElementStyle(self, body_pix, body_box, &body_style)) {
		ok = slim_false;
		goto error_exit;
	}

	if (!THTMLPageMaker_InitBODYStyle(self, &html_style, &body_style, &root_style,
		&ignore_background, &ignore_overflow, &overflow_x, &overflow_y)) {
		ok = slim_false;
		goto error_exit;
	}

	TPageEditor_ReplaceStyle(TPageMaker_PageEditor(self), body_pix, body_box->uElement.fBase.fEditorElement, &body_style,
		slim_true /* update now */);
	TPageEditor_ReplaceStyle(TPageMaker_PageEditor(self), html_pix /* Ugh!: */,
			TPageEditor_ParentItem(TPageMaker_PageEditor(self), body_box->uElement.fBase.fEditorElement), &root_style,
			slim_true /* update now */);

	THTMLPageMaker_MarkBODYAsIgnoreBackground(self, body_box->uElement.fBase.fEditorElement, ignore_background);

error_exit:
	TElementStyle_Tidy(&body_style, style_class);
	TElementStyle_Tidy(&root_style, style_class);
	TElementStyle_Tidy(&html_style, style_class);

	THTMLPageMaker_UnlockItem(self, body_pix);
	THTMLPageMaker_UnlockItem(self, html_pix);
	return ok;
}

slim_bool
THTMLPageMaker_CloseBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	THTMLElementInfo *parent_info;
	TPageEditor *editor = TPageMaker_PageEditor(self);
	TEditorBeforeThis before_info;
	slim_bool ok = slim_true;

	if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
		ok = TPageEditor_AppendCloseElement(editor, in_before_info, in_box->uElement.fBase.fEditorElement);
	}
	parent_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_parent);
	if (parent_info == SLIM_TOKEN_HTEL_html) {
		if (editor->fElementRoot != slim_pix_nil) {
			TEditorBeforeThis_Initialize(&before_info);
			ok = ok && TPageEditor_AppendCloseElement(editor, &before_info, editor->fElementRoot);
		}
		state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_INELEMROOT;
		state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
	}
	return ok;
}

slim_bool
THTMLPageMaker_AppendUseMapListener(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	TPageOutline *outline;
	TPageDepot *depot;
	TPageEventTarget *event_target;
	slim_pix event_target_pix, listener_pix;
	slim_char *s;
	slim_int usemap_off, usemap_len;
	slim_bool ok = slim_true;

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_usemap, &usemap_off, &usemap_len))
		return slim_true;

	outline = THTMLPageMaker_PageOutline(self);
	depot = THTMLPageMaker_PageDepot(self);
	s = TPageOutline_LockContentString(outline, usemap_off);

	/* usemap attribute; HTML 4.01: URI, XHTML 1.1: IDREF */
	/* Ugh!: zap whites and resolve entity references */
	if (usemap_len >= 1 && s[0] == '#') {
		s++;
		usemap_len--;
	}
	if (usemap_len >= 1) {
		event_target_pix = TPageEditor_ElementEventTarget(
			THTMLPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement, in_box_pix);
		if (event_target_pix) {
			listener_pix = TPageDepot_NewOrOverrideUseMapListener(depot, event_target_pix, s, usemap_len);
			if (listener_pix != slim_pix_nil) {
				ok = TPageDepot_AddAreaInstanceByUsemap(depot, event_target_pix, slim_pix_nil);
				if (ok) {
					event_target = TPageDepot_LocateItem(depot, event_target_pix);
					TPageDepot_SyncEventTargetRectX(depot, event_target_pix, event_target);
					TPageDepot_UnlocateItem(depot, event_target_pix);
					depot->fFlag |= SLIM_DEPOT_SORT_EVENTTARGET;
				}
			} else {
				ok = slim_false;
			}
		} else {
			ok = slim_false;
		}
	}

	TPageOutline_UnlockContentString(outline);
	return ok;
}

slim_bool
THTMLPageMaker_AppendIsMapListener(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	TPageDepot *depot;
	slim_pix pix, event_target_pix, a_listener_pix, listener_pix;
	THTMLBox *box;
	TPageEventListener *listener;
	THTMLElementInfo *info;
	TEditorItem_Element *element;

	depot = THTMLPageMaker_PageDepot(self);
	a_listener_pix = slim_pix_nil;
	pix = THTMLPageMaker_ParentItem(self, in_box_pix);
	while (pix){
		box = THTMLPageMaker_LockItem(self, pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (info == SLIM_TOKEN_HTEL_a){
			if (box->uElement.fBase.fEditorElement == slim_pix_nil){
				THTMLPageMaker_UnlockItem(self, pix);
				return slim_true;
			}
			element = TPageEditor_LocateItem(TPageMaker_PageEditor(self), box->uElement.fBase.fEditorElement);
			event_target_pix = element->fEventTarget;
			TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), box->uElement.fBase.fEditorElement);
			if (event_target_pix == slim_pix_nil){
				THTMLPageMaker_UnlockItem(self, pix);
				return slim_true;
			}
			a_listener_pix = TPageDepot_FirstChild(depot, event_target_pix);
			while (a_listener_pix){
				listener = TPageDepot_LocateItem(depot, a_listener_pix);
				if (listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR){
					TPageDepot_UnlocateItem(depot, a_listener_pix);
					break;
				}
				TPageDepot_UnlocateItem(depot, a_listener_pix);
				a_listener_pix = TPageDepot_NextItem(depot, a_listener_pix);
			}
			THTMLPageMaker_UnlockItem(self, pix);
			break;
		}
		THTMLPageMaker_UnlockItem(self, pix);
		pix = THTMLPageMaker_ParentItem(self, pix);
	}
	if (a_listener_pix){
		event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement,
														  in_box_pix);
		if (event_target_pix == slim_pix_nil)
			return slim_false;
		listener_pix = TPageDepot_FindEventListenerByType(depot,
			event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR);
		if (listener_pix == slim_pix_nil) {
			listener_pix = TPageDepot_NewIsMapAnchorListener(depot, a_listener_pix);
			if (listener_pix == slim_pix_nil)
				return slim_false;
			TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		}
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenIMG(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	slim_char *s;
	slim_int alt_off, alt_len;
	slim_bool ok;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_pix page_image_pix;
	TString alt_text;
	slim_int charset;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	if (info->fBase.fID == SLIM_TKID_HTEL_img) {
		page_image_pix = in_box->uImageElement.fPageImage;
	} else {
		SLIM_ASSERT(info->fBase.fID == SLIM_TKID_HTEL_object);
		page_image_pix = in_box->uObjectElement.u.fPageImage;
	}
	if (page_image_pix == slim_pix_nil)
		return slim_true;
	outline = THTMLPageMaker_PageOutline(self);
	depot = THTMLPageMaker_PageDepot(self);
	charset = TPageOutline_ContentStringCharSet(outline);

	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_alt, &alt_off, &alt_len)) {
		if (alt_len > 0) {
			s = TPageOutline_LockContentString(outline, alt_off);
			alt_text = slim_www_make_html_cdata_string(s, alt_len, self->fBase.fPane, charset, charset, SLIM_CDATAFMT_CASE_IMGALT);
			TPageOutline_UnlockContentString(outline);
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

	if (!TPageEditor_AppendImageElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, page_image_pix, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_Element *elem;
		elem = TPageEditor_LocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
		elem->fDebugOutlinePix = in_box_pix;
		TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
	}
#endif

	/* check display: none */
	if (!TPageEditor_ElementBoxPix(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement))
		return slim_true;

	if (!THTMLPageMaker_AppendUseMapListener(self, in_box_pix, in_box))
		return slim_false;

	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_ismap, slim_nil, slim_nil)){
		if (!THTMLPageMaker_AppendIsMapListener(self, in_box_pix, in_box))
			return slim_false;
	}

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	return slim_true;
}

slim_int
THTMLPageMaker_ValidateAccessKey(THTMLPageMaker *self, slim_char *in_s, slim_int in_len)
{
	/* Ugh! this method needs to be overridden? */
	TI18NChar one_char;
	slim_int read_len, charset;
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, in_s, in_len);

	slim_ss_zapwhite(&ss.s, &ss.len);
	if (ss.len != 1)
		return 0;

	charset = TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self));
	CharSet_GetChar(charset, ss.s, ss.len, &read_len, &one_char);
	/* Ugh! how should be the multi byte character treated? */
	if ((read_len == 1) && (one_char.fType == SLIM_I18NCHAR_TYPE_ASCII))
		return one_char.fChar[0];
	return 0;
}

slim_int
THTMLPageMaker_GetAccessKey(THTMLPageMaker *self, THTMLBox *in_box)
{
	slim_offlen key;
	slim_char *contstr;
	slim_int letter;

	if (!TPageMaker_FindHTMLAttribute(
		&self->fBase, in_box, SLIM_TKID_HTAT_accesskey, &key.off, &key.len)
	   || key.off < 0 || key.len < 1)
		return -1;

	contstr = TPageOutline_LocateContentString(TPageMaker_PageOutline(self), key.off);
	/* Ugh! accesskey may be given by an entity or a character reference */
	letter = THTMLPageMaker_ValidateAccessKey(self, contstr, key.len);
	TPageOutline_UnlocateContentString(TPageMaker_PageOutline(self));
	return letter;
}

slim_int
THTMLPageMaker_GetWapAccessKey(THTMLPageMaker *self, TElementStyle *in_style)
{
	slim_bool ok;
	TFixedString wap_accesskey = slim_nil;
	TElementStyleReader reader;

	if (!(THTMLPageMaker_Class(self)->fFlag & SLIM_HTMLMAKER_FLAG_USE_WAPACCESSKEY))
		return -1;

	TElementStyleReader_Locate(&reader, in_style, THTMLPageMaker_ElementStyleClass(self));
	ok = TElementStyleReader_WapAccesskey(&reader, &wap_accesskey);
	TElementStyleReader_Unlocate(&reader);

	if (!ok)
		return -1;
	if (!wap_accesskey)
		return 0;	/* SLIM_STYLE_ENUM_NONE */

	if (wap_accesskey && TFixedString_Length(wap_accesskey) > 0) {
		slim_int accesskey;

		accesskey = THTMLPageMaker_ValidateAccessKey(self, TFixedString_Lock(wap_accesskey), TFixedString_Length(wap_accesskey));
		TFixedString_Unlock(wap_accesskey);

		return accesskey;
	}
	return -1;
}

slim_bool
THTMLPageMaker_OpenA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TElementStyleClass *style_class;
	slim_char *s;
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_int pseudo, accept_event_type;
	slim_int err, href_off, href_len, target_off, target_len, accesskey, tabindex_off, tabindex_len;
	slim_pix event_target_pix, listener_pix;
	TURLString href_url, href_url2;
	TFixedString link_target;
	TEditorItem_Element *element;
	TPageEventTarget *target;
	TPageDepot *depot;
	TPageOutline *outline;

	SLIM_INT_UNINITIALIZE(pseudo);
	SLIM_UNINITIALIZE(href_url = slim_nil);

	depot = THTMLPageMaker_PageDepot(self);
	style_class = THTMLPageMaker_ElementStyleClass(self);
	outline = THTMLPageMaker_PageOutline(self);
	/* href url */
	if (TPageOutline_FindHTMLAttributeByTKID(outline, in_box->uElement.fBase.fAttrPix, SLIM_TKID_HTAT_href, &href_off, &href_len) &&
	    href_off >= 0){
		s = TPageOutline_LockContentString(outline, href_off);
		err = slim_www_make_html_url(TNetDoc_BaseURL(self->fBase.fNetDoc), s, href_len, 
			TPageOutline_ContentStringCharSet(outline),
			THTMLPageMaker_SchemeInfoClass(self), self->fBase.fPane, &href_url, slim_nil);
		TPageOutline_UnlockContentString(outline);
	}else{
		err = SLIM_E_NOTFOUND;
	}
	if(err == SLIM_E_NOMEM)
		return slim_false;
	else if(err != SLIM_E_OK)
		href_url = slim_nil;
	else if(!TPageMaker_IsValidURI(&self->fBase, in_box_pix, (TOutlineItem *)in_box, href_url)){
		TURLString_Delete(href_url);
		href_url = slim_nil;
	}

	TElementStyle_Initialize(&empty_style, style_class);
	if (!ElementStyle_StartInit(&style_init, style_class, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
		goto error_exit2;
	/* append pseudo class style */
	if (href_url){
		TURLString_MakeURLWithoutFragment(href_url,
			TBrowser_URLSchemeInfoClass(TPageMaker_Browser(self)), &href_url2);
		pseudo = SLIM_CSS_PSEUDO_NONE;
		if (href_url2 && TBrowserVisit_Find(&self->fBase.fPane->fBrowserWindow->fClass->fBrowserVisit, href_url2))
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_visited);
		else
			CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
		if (in_box->uElement.fBase.fEditorElement) {
			element = TPageEditor_LocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
			if (element->fEventTarget) {
				target = TPageDepot_LocateItem(depot, element->fEventTarget);
				if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HOVER)
					CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_hover);
				if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_ACTIVE)
					CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_active);
				if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS)
					CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_focus);
				TPageDepot_UnlocateItem(depot, element->fEventTarget);
			}
			TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
		}
		ElementStyle_Init_SetPseudo(&style_init, pseudo);
		state->fPseudoA = pseudo;
		if (href_url2)
			TURLString_Delete(href_url2);
		THTMLPageMaker_Style_AnchorX(self, in_box_pix, in_box, &style_init, slim_true);
	}
	if (!ElementStyle_EndInit(&style_init)){
		goto error_exit2;
	}
	TElementStyle_Tidy(&empty_style, style_class);

	/* append the element to the editor */
	 if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		 in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		 goto error_exit;

	/* check display: none */
	if (!TPageEditor_ElementBoxPix(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement)) {
		if (href_url)
			TURLString_Delete(href_url);
		SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
		return slim_true;
	}

	/* Create event target */
	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement, in_box_pix);
	if (event_target_pix == slim_pix_nil)
		goto error_exit;

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	/* src anchor listener */
	/* href and target */
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_target, &target_off, &target_len)
			&& (target_off >= 0)){
		s = TPageOutline_LockContentString(outline, target_off);
		link_target = FixedString_NewSS(s, target_len);
		TPageOutline_UnlockContentString(outline);
		if (link_target == slim_nil){
			goto error_exit;
		}
	} else {
		link_target = TNetDoc_BaseTarget(self->fBase.fNetDoc);
		if (link_target)
			link_target = FixedString_NewFS(link_target);
	}

	listener_pix = TPageDepot_NewOrOverrideSrcAnchorListener(depot,
		event_target_pix, href_url, link_target);
	if (link_target)
		TFixedString_Delete(link_target);
	if (listener_pix == slim_pix_nil)
		goto error_exit;

	target = TPageDepot_LocateItem(depot, event_target_pix);
	/* -wap-accesskey: */
	accesskey = THTMLPageMaker_GetWapAccessKey(self, in_style);
	if (accesskey == -1) {
		/* accesskey */
		accesskey = THTMLPageMaker_GetAccessKey(self, in_box);
	}
	if (accesskey >= 0) {
		target->fAccessKey = accesskey;
	}
	/* tabindex */
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_tabindex, &tabindex_off, &tabindex_len) &&
		(tabindex_off >= 0) && (tabindex_len > 0)){ /* name must have some characters */
		s = TPageOutline_LockContentString(outline, tabindex_off);
		target->fTabIndex = slim_ss_atoi(s, tabindex_len, slim_nil, slim_nil);
		if (target->fTabIndex > 0)
			(depot->fTabIndexTargets)++;
		TPageOutline_UnlockContentString(outline);
	}
	
	target->fEventTargetFlag &= ~(SLIM_PAGEEVENT_TARGET_TABSTOP|SLIM_EVT_MASK_ANCHOR);
	element = TPageEditor_LocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);
	element->fElementFlag &= ~SLIM_EDITOR_ELEM_MASK_ANCHOR;
	if (href_url) {
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		if (CSSParser_IsPseudo(pseudo, SLIM_TKID_CSSPD_visited)){
			target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_VISITED;
			element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_VISITED;
		}else if (CSSParser_IsPseudo(pseudo, SLIM_TKID_CSSPD_link)){
			target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
			element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
		}
		TURLString_Delete(href_url);
		href_url = slim_nil;
	}
	TPageEditor_UnlocateItem(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement);

	TPageDepot_UnlocateItem(depot, event_target_pix);

	/* pseudo :focus */
	accept_event_type = SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR;
	/* pseudo :hover */
	if (TCSSParser_ContainPseudo(&depot->fCSSParser, in_box->uElement.fStyle, SLIM_TKID_CSSPD_hover)){
		accept_event_type |= SLIM_PAGELISTENER_ACCEPT_MOUSEOVER|SLIM_PAGELISTENER_ACCEPT_MOUSEOUT;
	}
	/* pseudo :active */
	if (TCSSParser_ContainPseudo(&depot->fCSSParser, in_box->uElement.fStyle, SLIM_TKID_CSSPD_active)){
		accept_event_type |= SLIM_PAGELISTENER_ACCEPT_ACTIVATE;
		/* Ugh!: what is the matter with reverse of activate? */
	}

	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot,
		event_target_pix, accept_event_type, in_box->uElement.fStyle);
	if (listener_pix == slim_pix_nil)
		return slim_false;

	return slim_true;

error_exit2:
	TElementStyle_Tidy(&empty_style, style_class);
error_exit:
	if (href_url)
		TURLString_Delete(href_url);
	return slim_false;
}

slim_bool
THTMLPageMaker_OpenSCRIPT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;
	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseSCRIPT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (!(state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INSELECT))
		state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_NOTEXT;
	if (in_box->uElement.fBase.fEditorElement
		&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenMETA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (!TPageMaker_CheckMETA_name(&self->fBase, in_box_pix))
		return slim_false;
	if (!TPageMaker_CheckMETA_http_equiv(&self->fBase, in_box_pix))
		return slim_false;
	if (!(state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT))
		return slim_true;
	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseMETA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	if (!(state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INELEMROOT))
		return slim_true;
	if (in_box->uElement.fBase.fEditorElement
		&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenMARQUEE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendMarqueeElement(TPageMaker_PageEditor(self),
		in_parent->uElement.fBase.fEditorElement, in_before_info,
		in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

void
TPageEmbedInfo_Initialize(TPageEmbedInfo *self)
{
	slim_memset(self, 0, sizeof(TPageEmbedInfo));
}

void
TPageEmbedInfo_Finalize(TPageEmbedInfo *self)
{
	if (self->fAttr)
		slim_memory_free(self->fAttr);
	if (self->fArgn)
		slim_memory_free(self->fArgn);
	if (self->fArgv)
		slim_memory_free(self->fArgv);
	slim_memset(self, 0, sizeof(TPageEmbedInfo));
}

slim_bool
TPageEmbedInfo_Alloc(TPageEmbedInfo *self)
{
	SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
	self->fAttr = slim_memory_alloc(self->fAttrLen * sizeof(slim_char));
	self->fArgn = slim_memory_alloc(self->fArgc * sizeof(slim_char*));
	self->fArgv = slim_memory_alloc(self->fArgc * sizeof(slim_char*));
	SLIM_FROM_POP();
	if (!self->fAttr || !self->fArgn || !self->fArgv) {
		TPageEmbedInfo_Finalize(self);
		return slim_false;
	}
	self->fAttrLen = 0;
	self->fArgc = 0;
	return slim_true;
}

void
TPageEmbedInfo_CollectAttr(TPageEmbedInfo *self, TContentParser *in_parser, TPageOutline *in_outline, slim_pix in_attr_pix)
{
	slim_char *dest, *value_s;
	slim_int len, charset, value_len;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_split_ss ss;

	if (!in_attr_pix)
		return; /* no attribute */

	charset = TPageOutline_ContentStringCharSet(in_outline);
	dest = self->fAttr;
	if (dest)
		dest += self->fAttrLen;
	TOutlineAttributesReader_Start(&reader, in_outline, in_attr_pix);
	while (TOutlineAttributesReader_Next(&reader, &id, &value_s, &value_len)){
		if(TOutlineNameID_Lock(id, slim_false, &ss)){
			/* name */
			if (self->fArgn)
				self->fArgn[self->fArgc] = dest;
			len = slim_format_ss(dest, ss.s, ss.len);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			len = slim_format_char(dest, 0);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			/* value */
			if (self->fArgv)
				self->fArgv[self->fArgc] = dest;
			len = TContentParser_FormatCDATA(in_parser, dest, value_s,
				value_len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			len = slim_format_char(dest, 0);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			TOutlineNameID_Unlock(id, slim_false);
			self->fArgc++;
		}
	}
	TOutlineAttributesReader_End(&reader);
}

#ifdef STB_PATCHES_153
void
CollectAttrObject(TPageEmbedInfo *self, TContentParser *in_parser, TPageOutline *in_outline, slim_pix in_attr_pix)
{
     slim_char *dest, *value_s;
     slim_int len, charset, value_len;
     TOutlineAttributesReader reader;
     TOutlineNameID *id;
     slim_split_ss ss;

     if (!in_attr_pix)
          return; /* no attribute */

     charset = TPageOutline_ContentStringCharSet(in_outline);
     dest = self->fAttr;
     if (dest)
          dest += self->fAttrLen;
     TOutlineAttributesReader_Start(&reader, in_outline, in_attr_pix);
     while (TOutlineAttributesReader_Next(&reader, &id, &value_s, &value_len)){
          if(TOutlineNameID_Lock(id, slim_false, &ss)){
                /* name */
                if (self->fArgn)
                     self->fArgn[self->fArgc] = dest;
                len = slim_format_ss(dest, ss.s, ss.len);
                if (dest)
                     dest += len;
                self->fAttrLen += len;
                len = slim_format_char(dest, 0);
                if (dest)
                     dest += len;
                self->fAttrLen += len;
                /* value */
                if (self->fArgv)
                     self->fArgv[self->fArgc] = dest;
                len = TContentParser_FormatCDATA(in_parser, dest, value_s,
                     value_len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */);
                if (dest)
                     dest += len;
                self->fAttrLen += len;
                len = slim_format_char(dest, 0);
                if (dest)
                     dest += len;
                self->fAttrLen += len;
				TOutlineNameID_Unlock(id, slim_false);
                self->fArgc++;
				if (slim_ss_istreq_cs(SLIM_T("data"), 4, ss.s))
				{
					SLIM_SPLIT_SS_SET(ss, SLIM_T("src"), 3);
					if (self->fArgn)
						self->fArgn[self->fArgc] = dest;
					len = slim_format_ss(dest, ss.s, ss.len);
					if (dest)
					     dest += len;
					self->fAttrLen += len;
					len = slim_format_char(dest, 0);
					if (dest)
						dest += len;
					self->fAttrLen += len;
					/* value */
					if (self->fArgv)
					     self->fArgv[self->fArgc] = dest;
					len = TContentParser_FormatCDATA(in_parser, dest, value_s,
					     value_len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */);
					if (dest)
					     dest += len;
					self->fAttrLen += len;
					len = slim_format_char(dest, 0);
					if (dest)
					     dest += len;
					self->fAttrLen += len;
					TOutlineNameID_Unlock(id, slim_false);
					self->fArgc++;
			}
		}
     }
     TOutlineAttributesReader_End(&reader);
}
#endif /* STB_PATCHES_153 */

void
TPageEmbedInfo_CollectHTMLParam(TPageEmbedInfo *self, THTMLPageMaker *in_pmaker, slim_pix in_pix)
{
	slim_char *contstr, *dest;
	slim_int len, charset, i;
	slim_offlen name, value;
	TPageOutline *outline;
	TContentParser *parser;
	slim_pix pix;
	THTMLBox *box;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*THTMLElementInfo *info;*/
#else
	THTMLElementInfo *info;
#endif
	TOutlineNodeList *list;

	outline = THTMLPageMaker_PageOutline(in_pmaker);
	parser  = THTMLPageMaker_ContentParser( in_pmaker );

	dest = self->fAttr;
	if (dest)
		dest += self->fAttrLen;

	/* PARAM */
	if (self->fArgn)
		self->fArgn[self->fArgc] = dest;
	len = slim_format_ss(dest, SLIM_T("PARAM"), 5 + 1 /* \0 */);
	if (dest)
		dest += len;
	self->fAttrLen += len;
	if (self->fArgv)
		self->fArgv[self->fArgc] = slim_nil;
	self->fArgc++;

	list = TPageOutline_GetParamElements(outline, in_pix);
	if(!list)
		return;

	contstr = TPageOutline_LockContentString(outline, 0);
	charset = TPageOutline_ContentStringCharSet(outline);

	for(i = 0; i < TOutlineNodeList_Length(list); i++){
		pix = TOutlineNodeList_NthNode(list, i);

		box = TPageOutline_LocateItem(outline, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
#else
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		SLIM_ASSERT(box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT &&
			    info == SLIM_TOKEN_HTEL_param);
#endif

		if (THTMLPageMaker_FindAttribute(in_pmaker, &box->uElement, SLIM_TKID_HTAT_name, &name.off, &name.len) && name.len >= 0) {
			if (!THTMLPageMaker_FindAttribute(in_pmaker, &box->uElement, SLIM_TKID_HTAT_value, &value.off, &value.len))
				value.off = value.len = 0;
			/* name */
			if (self->fArgn)
				self->fArgn[self->fArgc] = dest;
			len = TContentParser_FormatCDATA(parser, dest, contstr + name.off, name.len, charset, charset, SLIM_CDATAFMT_CASE_GENERIC /* Ugh!: */);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			len = slim_format_char(dest, 0);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			/* value */
			if (self->fArgv)
				self->fArgv[self->fArgc] = dest;
			len = TContentParser_FormatCDATA(parser, dest, contstr + value.off, value.len, charset, charset, SLIM_CDATAFMT_CASE_PRESERVE /* Ugh!: */);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			len = slim_format_char(dest, 0);
			if (dest)
				dest += len;
			self->fAttrLen += len;
			self->fArgc++;
			self->fHaveParam = slim_true;
		}
		TPageOutline_UnlocateItem(outline, pix);
	}
	TPageOutline_UnlockContentString(outline);

	TOutlineNodeList_Delete(list);
}

static slim_bool
THTMLPageMaker_PrepareEMBEDTabbable(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	TPageDepot *depot;
	slim_pix event_target_pix, listener_pix;
	TPageEventTarget *event_target;
	depot = THTMLPageMaker_PageDepot(self);

	if (!(depot->fClass->fFlag & SLIM_DEPOT_ENABLE_PLUGIN_TABBABLE))
		return slim_true;

	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement, in_box_pix);
	if (!event_target_pix)
		return slim_false;
	/* Ugh!: plugin-listener? */
	event_target = TPageDepot_LocateItem(depot, event_target_pix);

#ifdef SLIM_CONFIG_USE_HBBTV
	event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_PLUGIN | SLIM_PAGEEVENT_TARGET_INCLUDESELF | SLIM_PAGEEVENT_TARGET_TABSTOP;
#else /* SLIM_CONFIG_USE_HBBTV */
	event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_PLUGIN | SLIM_PAGEEVENT_TARGET_INCLUDESELF 
									| SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_DISABLED;
#endif /* SLIM_CONFIG_USE_HBBTV */
	if(TPageDepot_CheckFlag(depot, SLIM_DEPOT_DISABLE_USERACTION)){
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
	}
		
	TPageDepot_UnlocateItem(depot, event_target_pix);
	/* pseudo :focus */

	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot,
		event_target_pix, SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, slim_pix_nil);
	if (listener_pix == slim_pix_nil)
		return slim_false;

	return slim_true;
}

slim_bool
THTMLPageMaker_OpenEMBED(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TPageEmbedInfo info;
	slim_int off, len;
	slim_char *s;
	TPageOutline *outline;
	TContentParser* parser;
	slim_bool ok, hidden;

	THTMLPageMaker_PageDepot(self)->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
	if (!TBrowserPane_EnableEmbed(self->fBase.fPane)) {
		ok = TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
			in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
		if (ok)
			SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
		return ok;
	}

	outline = THTMLPageMaker_PageOutline(self);
	parser  = THTMLPageMaker_ContentParser(self);

	TPageEmbedInfo_Initialize(&info);
	s = TPageOutline_LockContentString(outline, 0);
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &off, &len) && off >= 0){
		SLIM_SPLIT_SS_SET(info.fSrc, s + off, len);
	}
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len) && off >= 0){
		SLIM_SPLIT_SS_SET(info.fType, s + off, len);
	}
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_hidden, &off, &len)){
		if (off < 0 || slim_ss_istreq_ss(s + off, len, SLIM_T("true"), 4))
			info.fHidden = slim_true;
	}

	TPageEmbedInfo_CollectAttr(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
	if (!TPageEmbedInfo_Alloc(&info)) {
		TPageEmbedInfo_Finalize(&info);
		TPageOutline_UnlockContentString(outline);
		return slim_false;
	}
	TPageEmbedInfo_CollectAttr(&info, parser, outline, in_box->uElement.fBase.fAttrPix);

	SLIM_ASSERT(in_box->uEmbedElement.fPageEmbed != slim_pix_nil);
	ok = TPageEditor_AppendEmbedElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box->uEmbedElement.fPageEmbed, in_style, &info,
		&in_box->uElement.fBase.fEditorElement);
	TPageOutline_UnlockContentString(outline);

	hidden = info.fHidden;
	TPageEmbedInfo_Finalize(&info);

	if (!ok)
		return slim_false;

	if (!hidden &&
		THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_tabbable, &off, &len)) {
		if (!THTMLPageMaker_PrepareEMBEDTabbable(self, in_box_pix, in_box))
			return slim_false;
	}
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

#ifndef SLIM_CONFIG_OBJECT_FOCUS //wildcat 20100309

slim_bool
THTMLPageMaker_AddEmbedEventListener(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix)
{
	TPageDepot *depot;
	slim_pix event_target_pix, listener_pix;
	TPageEventTarget *event_target;
	depot = TPageEditor_PageDepot(self);

	event_target_pix = TPageEditor_ElementEventTarget(self, in_element_pix, in_box_pix);
	if (!event_target_pix)
		return slim_false;
	/* Ugh!: plugin-listener? */
	event_target = TPageDepot_LocateItem(depot, event_target_pix);

	event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_PLUGIN | SLIM_PAGEEVENT_TARGET_INCLUDESELF 
									| SLIM_PAGEEVENT_TARGET_TABSTOP
									| SLIM_PAGEEVENT_TARGET_FOCUS 	
									/*| SLIM_PAGEEVENT_TARGET_DISABLED*/;
	
	if(TPageDepot_CheckFlag(depot, SLIM_DEPOT_DISABLE_USERACTION)){
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
	}
		
	TPageDepot_UnlocateItem(depot, event_target_pix);
	/* pseudo :focus */
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot,
		event_target_pix, /*SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR*/SLIM_PAGELISTENER_ACCEPT_ALL, 
		slim_pix_nil);
	if (listener_pix == slim_pix_nil)
		return slim_false;

	TPageEditor_ElementValidateEventTarget(self, in_element_pix);


	return slim_true;
}
#endif  /*SLIM_CONFIG_OBJECT_FOCUS*/

slim_bool
THTMLPageMaker_OpenOBJECTAsEMBED(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendAppletElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseOBJECTAsEMBED(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent,
	TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box)
{
	TPageEmbedInfo info;
#ifndef STB_PATCHES_153
	slim_int off, len, i;
#else
	slim_int off, len;
#endif
	slim_char *s;
	TPageOutline *outline;
	TContentParser* parser;

	slim_bool ok, hidden;

#ifdef STB_PATCHES_181
	slim_int data_attr = -1;
#endif 

	outline = THTMLPageMaker_PageOutline(self);
	parser  = THTMLPageMaker_ContentParser(self);

	if (!in_box->uElement.fBase.fEditorElement)
		return slim_true;

	TPageEmbedInfo_Initialize(&info);
	s = TPageOutline_LockContentString(outline, 0);
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_data, &off, &len) && off >= 0){
		SLIM_SPLIT_SS_SET(info.fSrc, s + off, len);
	}
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &off, &len) && off >= 0){
		SLIM_SPLIT_SS_SET(info.fType, s + off, len);
	}
#ifdef STB_PATCHES_128
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_codetype, &off, &len) && off >= 0){
		SLIM_SPLIT_SS_SET(info.fType, s + off, len);
	}
#endif /* STB_PATCHES_128 */
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_classid, &off, &len) && off >= 0){
		SLIM_SPLIT_SS_SET(info.fClassID, s + off, len);
	}
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_hidden, &off, &len)){
		if (off < 0 || slim_ss_istreq_ss(s + off, len, SLIM_T("true"), 4))
			info.fHidden = slim_true;
	}
#ifdef STB_PATCHES_153
	CollectAttrObject(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
#else
	TPageEmbedInfo_CollectAttr(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
#endif /* STB_PATCHES_153 */
	TPageEmbedInfo_CollectHTMLParam(&info, self, in_box_pix);
	if (!TPageEmbedInfo_Alloc(&info)) {
		TPageEmbedInfo_Finalize(&info);
		TPageOutline_UnlockContentString(outline);
		return slim_false;
	}
#ifdef STB_PATCHES_153
	CollectAttrObject(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
#else
	TPageEmbedInfo_CollectAttr(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
#endif /* STB_PATCHES_153 */

#ifdef STB_PATCHES_181
	/* get params first */
	if (info.fHaveParam)
		TPageEmbedInfo_CollectHTMLParam(&info, self, in_box_pix);
#endif

#ifndef STB_PATCHES_153
	for(i = 0; i < info.fArgc; i++) {
		if (slim_ss_istreq_cs(SLIM_T("data"), 4, info.fArgn[i]))
#ifndef STB_PATCHES_181
			slim_strcpy(info.fArgn[i], SLIM_T("src"));
#else
		{
			/* convert data to src */
			slim_strcpy(info.fArgn[i], SLIM_T("src"));
			data_attr = i;
			break;
		}
#endif /* STB_PATCHES_181 */
	}
#endif /* STB_PATCHES_153 */
	
#ifndef STB_PATCHES_181	
	if (info.fHaveParam)
		TPageEmbedInfo_CollectHTMLParam(&info, self, in_box_pix);
#else
		/* Nasty way to request the NP Stream case "data" attribute is being defined in 
		separate tag <param>
	*/
	/* Verify if  NP Stream has been already succesfully included */
	{
		
		TPageDepot *depot = THTMLPageMaker_PageDepot(self);
		if ( slim_nil == TPageDepot_FindPrimaryNPStream(depot, in_box->uObjectElement.u.fPageEmbed))
		{
#ifdef STB_PATCHES_153
			/* Look up for "src"*/
			for(i = 0; i < info.fArgc; i++) 
			{
				if (slim_ss_istreq_cs(SLIM_T("src"), 3, info.fArgn[i]))
				{
					data_attr = i;
					break;
				}
			}
#endif
			if ( data_attr >= 0 && data_attr < info.fArgc)
			{
				slim_pix incl_pix;
				if ( slim_nil == info.fSrc.s || info.fSrc.len <=0 )
				{
					info.fSrc.s = info.fArgv[data_attr];
					info.fSrc.len = slim_strlen(info.fArgv[data_attr]);
				}
				TPageDepot_RequestNPStreamX(depot,TNetDoc_BaseURL(TPageMaker_NetDoc(self)),
					info.fArgv[data_attr],slim_strlen(info.fArgv[data_attr]),
					MIMEInfo_IDFindSS(THTMLPageMaker_MIMEInfoClass(self),info.fType.s, info.fType.len),
					in_box->uObjectElement.u.fPageEmbed ,&incl_pix);
			}
		}
	}
#endif /*STB_PATCHES_181*/
	SLIM_ASSERT(in_box->uObjectElement.u.fPageEmbed != slim_pix_nil);
	ok = TPageEditor_AppendCloseAppletElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box->uElement.fBase.fEditorElement, in_box->uObjectElement.u.fPageEmbed, &info);
	TPageOutline_UnlockContentString(outline);

	hidden = info.fHidden;
	TPageEmbedInfo_Finalize(&info);

	if (!hidden &&
		THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_tabbable, &off, &len)) {
		if (!THTMLPageMaker_PrepareEMBEDTabbable(self, in_box_pix, in_box))
			return slim_false;
	}
#ifndef SLIM_CONFIG_OBJECT_FOCUS
	if(!THTMLPageMaker_AddEmbedEventListener(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement,in_box_pix))
		return slim_false;
#endif
	return ok;
}







slim_bool
THTMLPageMaker_CloseMAP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info,
	slim_pix in_box_pix, THTMLBox *in_box)
{
	slim_char *s;
	slim_int off, len, dir;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_pix named_map_pix, area_pix, pix;
	slim_bool a_found;
	TPageOutlineTraverse trav;
	THTMLBox_Element *box;
	slim_int shape_off, shape_len, coords_off, coords_len;
	THTMLElementInfo *info;

	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;

	if ((!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_name, &off, &len) || (off < 0)) &&
		(!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_id,   &off, &len) || (off < 0)))
		return slim_true;

	outline = THTMLPageMaker_PageOutline(self);
	depot = THTMLPageMaker_PageDepot(self);
	s = TPageOutline_LockContentString(outline, 0);
	named_map_pix = TPageDepot_NewOrOverrideNamedMap(depot,
		s + off, len, in_box->uElement.fBase.fEditorElement);
	if (named_map_pix == slim_pix_nil)
		goto error_exit;

	TPageDepot_DeleteMapAreaList(depot, named_map_pix);

	/* search AREA or A, first of all check there are A with "shape" or "coords" attribute */
	a_found = slim_false;
	TPageOutlineTraverse_Initialize(&trav, in_box_pix, SLIM_DOWN);
	while (!a_found) {
		if (TPageOutlineTraverse_Visited(&trav, in_box_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, TPageMaker_PageOutline(self), &pix, &dir);
		if (dir == SLIM_DOWN) {
			box = THTMLPageMaker_LocateItem(self, pix);
			info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
			if (info == SLIM_TOKEN_HTEL_a) {
				/* find A with "shape" or "coords" */
				a_found = ((THTMLPageMaker_FindAttribute(self, box, SLIM_TKID_HTAT_shape, &off, &len) && (off >= 0)) ||
						   (THTMLPageMaker_FindAttribute(self, box, SLIM_TKID_HTAT_coords, &off, &len) && (off >= 0)));
			}
			THTMLPageMaker_UnlocateItem(self, pix);
		}
	}
	/* check AREA or A and add to MapTarget */
	TPageOutlineTraverse_Initialize(&trav, in_box_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_box_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, TPageMaker_PageOutline(self), &pix, &dir);
		if (dir == SLIM_DOWN) {
			box = THTMLPageMaker_LockItem(self, pix);
			info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
			if ((a_found && info == SLIM_TOKEN_HTEL_a)
					|| (!a_found && info == SLIM_TOKEN_HTEL_area)) {
				slim_char *shape_s, *coords_s;
				slim_bool shape, coords, href, nohref;
				shape = THTMLPageMaker_FindAttribute(self, box, SLIM_TKID_HTAT_shape, &shape_off, &shape_len);
				if (shape) {
					shape_s = s + shape_off;
				} else {
					shape_s = SLIM_T("");
					shape_len = 0;
				}
				coords = THTMLPageMaker_FindAttribute(self, box, SLIM_TKID_HTAT_coords, &coords_off, &coords_len);
				if (coords) {
					coords_s = s + coords_off;
				} else {
					coords_s = SLIM_T("");
					coords_len = 0;
				}
				href = THTMLPageMaker_FindAttribute(self, box, SLIM_TKID_HTAT_href, slim_nil, slim_nil);
				nohref = THTMLPageMaker_FindAttribute(self, box, SLIM_TKID_HTAT_nohref, slim_nil, slim_nil);
				area_pix = TPageDepot_NewMapArea(depot, named_map_pix, box->fBase.fEditorElement,
												 shape_s, shape_len, coords_s, coords_len, href, nohref);
				if (area_pix == slim_pix_nil) {
					THTMLPageMaker_UnlockItem(self, pix);
					goto error_exit;
				}
			}
			THTMLPageMaker_UnlockItem(self, pix);
		}
	}

	TPageOutline_UnlockContentString(outline);
	return TPageDepot_AddAreaInstanceByNamedMap(depot, named_map_pix);
error_exit:
	TPageOutline_UnlockContentString(outline);
	return slim_false;
}

slim_bool
THTMLPageMaker_OpenBR(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendLineBreakElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_int
THTMLPageMaker_ListDepth(THTMLPageMaker *self, slim_pix in_pix, slim_int *out_depth_dl)
{
	slim_int depth, depth_dl;
	THTMLBox *box;
	THTMLElementInfo *info;

	depth = 0; depth_dl = 0;
	while (in_pix){
		box = THTMLPageMaker_LocateItem(self, in_pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT){
			if (info == SLIM_TOKEN_HTEL_ul || info == SLIM_TOKEN_HTEL_ol
					|| info == SLIM_TOKEN_HTEL_dir || info == SLIM_TOKEN_HTEL_menu){
				depth++;
			}else if (info == SLIM_TOKEN_HTEL_dl){
				depth_dl++;
			}
		}
		THTMLPageMaker_UnlocateItem(self, in_pix);
		in_pix = THTMLPageMaker_ParentItem(self, in_pix);
	}
	if (out_depth_dl)
		*out_depth_dl = depth_dl;
	return depth;
}

slim_pix
THTMLPageMaker_FindListElement(THTMLPageMaker *self, slim_pix in_pix)
{
	slim_pix found_pix;
	THTMLBox *box;
	THTMLElementInfo *info;

	found_pix = slim_pix_nil;
	while (in_pix){
		box = THTMLPageMaker_LocateItem(self, in_pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
				&& (info == SLIM_TOKEN_HTEL_ul
					|| info == SLIM_TOKEN_HTEL_ol
					|| info == SLIM_TOKEN_HTEL_dir
					|| info == SLIM_TOKEN_HTEL_menu)){
			if (found_pix == slim_pix_nil)
				found_pix = in_pix;
		}
		THTMLPageMaker_UnlocateItem(self, in_pix);
		if (found_pix)
			break;
		in_pix = THTMLPageMaker_ParentItem(self, in_pix);
	}
	return found_pix;
}

void
THTMLPageMaker_InitListCounter(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	slim_int start_n, off, len, tlen, n;
	slim_char *s, *t;
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	SLIM_ASSERT(info == SLIM_TOKEN_HTEL_ul || info == SLIM_TOKEN_HTEL_ol || info == SLIM_TOKEN_HTEL_dir || info == SLIM_TOKEN_HTEL_menu);

	start_n = 1;
	if (info == SLIM_TOKEN_HTEL_ol) {
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_start, &off, &len) && off >= 0) {
			s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), off);
			n = slim_www_ss_atoui(s, len, &t, &tlen);
			if (s != t && n >= 0)
				start_n = n;
			TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
		}
	}
	in_box->uListElement.fCounter = start_n;
}

slim_bool
THTMLPageMaker_OpenList(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMaker_InitListCounter(self, in_box_pix, in_box);
	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

void
THTMLPageMaker_SetIndexOfLI(THTMLPageMaker *self, slim_pix in_list_pix, slim_int in_index)
{
	THTMLBox_ListElement *list_element;
	list_element = THTMLPageMaker_LocateItem(self, in_list_pix);
	list_element->fCounter = SLIM_MAX(in_index, 0);
	THTMLPageMaker_UnlocateItem(self, in_list_pix);
}

slim_int
THTMLPageMaker_IndexOfLI(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_list_pix)
{
	slim_int value = -1;
	slim_offlen val;
	slim_char *s, *t;
	THTMLBox_ListElement *list_element;

	if (THTMLPageMaker_FindAttribute(
		self, &in_box->uElement, SLIM_TKID_HTAT_value, &val.off, &val.len) && val.off >= 0){
		s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), val.off);
		value = slim_www_ss_atoui(s, val.len, &t, slim_nil);
		if (s == t || value < 0)
			value = -1;
		TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
	}
	if (in_list_pix){
		list_element = THTMLPageMaker_LocateItem(self, in_list_pix);
		if (value == -1)
			value = list_element->fCounter;
		THTMLPageMaker_UnlocateItem(self, in_list_pix);
	}
	return SLIM_MAX(value, 0);
}

slim_bool
THTMLPageMaker_OpenLI(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	slim_pix list_pix;
	slim_int index;
	slim_bool ok;

	list_pix = THTMLPageMaker_FindListElement(self, in_parent_pix);
	if (list_pix){
		index = THTMLPageMaker_IndexOfLI(self, in_box_pix, in_box, list_pix);
		ok = TPageEditor_AppendListItemElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
			in_before_info, in_box_pix, in_style, index, &in_box->uElement.fBase.fEditorElement);
		THTMLPageMaker_SetIndexOfLI(self, list_pix, index + 1);
	}else{
		ok = TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
			in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
	}
	if (!ok)
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenOBJECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	slim_bool ok = slim_true;

	switch (in_box->uObjectElement.fObjectType) {
	case 0:
		ok = TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
									   in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
		if (ok)
			SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
		break;
	case SLIM_TKID_HTEL_object:
		ok = TPageEditor_AppendHiddenElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
											 in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
		if (ok)
			SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
		break;
	case SLIM_TKID_HTEL_img:
		ok = THTMLPageMaker_OpenIMG(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
		break;
	case SLIM_TKID_HTEL_iframe:
		ok = THTMLPageMaker_OpenIFRAME(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
		break;
	case SLIM_TKID_HTEL_embed:
		ok = THTMLPageMaker_OpenOBJECTAsEMBED(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box, in_style);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ok;
}

slim_bool
THTMLPageMaker_CloseOBJECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	slim_bool ok = slim_true;

	switch (in_box->uObjectElement.fObjectType) {
	case 0:
		if (in_box->uElement.fBase.fEditorElement)
			ok = TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement);
		break;
	case SLIM_TKID_HTEL_object:
	case SLIM_TKID_HTEL_img:
	case SLIM_TKID_HTEL_iframe:
		/* nop */
		break;
	case SLIM_TKID_HTEL_embed:
		ok = THTMLPageMaker_CloseOBJECTAsEMBED(self, in_parent_pix, in_parent, in_before_info, in_box_pix, in_box);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ok;
}

slim_bool
THTMLPageMaker_OpenAPPLET(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	slim_bool ok;

	if (!in_box->uAppletElement.fEnable){
		ok = TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
			in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);
		if (ok)
			SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
		return ok;
	}

	if (!TPageEditor_AppendAppletElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseAPPLET(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	slim_bool ok;
	TPageEmbedInfo info;
	TPageOutline *outline;
	TContentParser* parser;

	outline = THTMLPageMaker_PageOutline(self);
	parser  = THTMLPageMaker_ContentParser(self);

	if (!in_box->uAppletElement.fEnable){
		ok = slim_true;
		if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
			ok = slim_false;
		return ok;
	}

	if (!in_box->uElement.fBase.fEditorElement)
		return slim_true;

	TPageEmbedInfo_Initialize(&info);
	info.fType.s = MIMEInfo_IDToCS(&self->fBase.fPane->fClass->fBrowser->fMIMEInfoClass, SLIM_MIME_APPLICATION_X_JAVA);
	info.fType.len = slim_strlen(info.fType.s);

	TPageEmbedInfo_CollectAttr(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
	TPageEmbedInfo_CollectHTMLParam(&info, self, in_box_pix);
	if (!TPageEmbedInfo_Alloc(&info)) {
		TPageEmbedInfo_Finalize(&info);
		return slim_false;
	}
	TPageEmbedInfo_CollectAttr(&info, parser, outline, in_box->uElement.fBase.fAttrPix);
	if (info.fHaveParam)
		TPageEmbedInfo_CollectHTMLParam(&info, self, in_box_pix);

	SLIM_ASSERT(in_box->uAppletElement.fPageEmbed != slim_pix_nil);
	ok = TPageEditor_AppendCloseAppletElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box->uElement.fBase.fEditorElement, in_box->uAppletElement.fPageEmbed, &info);

	TPageEmbedInfo_Finalize(&info);
	return ok;
}

slim_bool
THTMLPageMaker_OpenHR(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendHRElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenLABEL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_int for_len, for_off, accesskey;
	slim_pix event_target_pix, listener_pix;
	TPageDepot *depot;
	TPageEventTarget *target;
	slim_char *s;
#ifdef SLIM_CONFIG_USE_HBBTV
	slim_bool result;
	slim_int pseudo;
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
#endif /* SLIM_CONFIG_USE_HBBTV */

	depot = TPageMaker_PageDepot(self);

	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;

	/* create event target */
	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self),
			in_box->uElement.fBase.fEditorElement, in_box_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;

#ifdef SLIM_CONFIG_USE_HBBTV
	target = TPageDepot_LocateItem(depot, event_target_pix);
	target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
	TPageDepot_UnlocateItem(depot, event_target_pix);

	/* pseudo :focus */
	style_class = THTMLPageMaker_ElementStyleClass(self);
	TElementStyle_Initialize(&empty_style, style_class);
	if (!ElementStyle_StartInit(&style_init, style_class, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) {
		TElementStyle_Tidy(&empty_style, style_class);
		return slim_false;
	}
	pseudo = SLIM_CSS_PSEUDO_NONE;
	CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_focus);
	ElementStyle_Init_SetPseudo(&style_init, pseudo);
	result = ElementStyle_EndInit(&style_init);
	TElementStyle_Tidy(&empty_style, style_class);
	if (!result) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_HBBTV */

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	/* -wap-accesskey: */
	accesskey = THTMLPageMaker_GetWapAccessKey(self, in_style);
	if (accesskey == -1) {
		/* accesskey */
		accesskey = THTMLPageMaker_GetAccessKey(self, in_box);
	}
	if (accesskey >= 0){
		target = TPageDepot_LocateItem(depot, event_target_pix);
		target->fAccessKey = accesskey;
		TPageDepot_UnlocateItem(depot, event_target_pix);
	}

#ifdef SLIM_CONFIG_USE_HBBTV
	/* observe state listener */
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot,
		event_target_pix, SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, 
		slim_pix_nil);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
#endif /* SLIM_CONFIG_USE_HBBTV */

	/* event redirection */
	listener_pix = TPageDepot_FindEventListenerByType(depot,
		event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_LABEL);
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_for, &for_off, &for_len) &&
		for_len > 0) {
		/* FOR attribute is stronger than childen control elements */
		state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_INLABEL;
		if (listener_pix == slim_pix_nil) {
			s = TPageOutline_LockContentString(THTMLPageMaker_PageOutline(self), for_off);
			listener_pix = TPageDepot_NewLabelListener(depot, s, for_len);
			TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
			if (listener_pix == slim_pix_nil)
				return slim_false;
			TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		}
	} else {
		state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_INLABEL;
		if (listener_pix == slim_pix_nil) {
			listener_pix = TPageDepot_NewLabelListener(depot, slim_nil, 0);
			if (listener_pix == slim_pix_nil)
				return slim_false;
			TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_CloseLABEL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_INLABEL;

	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, 
					 slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style)
{
	TPageEditor *editor;
	slim_pix box_pix;
	TEditorItem *item;

	editor = TPageMaker_PageEditor(self);

	if (!TPageEditor_AppendElement(editor, in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	box_pix = TPageEditor_ElementBoxPix(editor, in_box->uElement.fBase.fEditorElement);
	if (box_pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(editor, box_pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK)
			item->uBlock.fBlockFlag |= SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN;
		TPageEditor_UnlocateItem(editor, box_pix);
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_OpenWBR(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, 
					   slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendInlineBlockElement(TPageMaker_PageEditor(self),
		in_parent->uElement.fBase.fEditorElement, in_before_info, in_box_pix,
		in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

/* temp */

void
THTMLPageMaker_BlockMoveBy(THTMLPageMaker *self, slim_pix in_box_pix, slim_int in_dx, slim_int in_dy)
{
}

/*
 * bgsound
 */
slim_int
THTMLPageMaker_PrepareOpenBGSound(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix incl_pix;
	slim_char *s;
	slim_int off, len, err;
	TPageDepot *depot;
	TPageOutline *outline;

	SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box) == SLIM_TOKEN_HTEL_bgsound);

	if (state->fStateFlag & SLIM_HTMLMAKER_PREPARE_INOBJECT)
		return SLIM_E_OK;
	if (!TPageMaker_FindHTMLAttribute(&self->fBase, in_box, SLIM_TKID_HTAT_src, &off, &len) ||
	    off < 0)
		return SLIM_E_OK;

	depot = TPageMaker_PageDepot(self);
	outline = TPageMaker_PageOutline(self);
	s = TPageOutline_LockContentString(outline, off);
	err = TPageDepot_RequestObject(depot, TNetDoc_BaseURL(TPageMaker_NetDoc(self)), s, len, &incl_pix);
	TPageOutline_UnlockContentString(outline);
	if(err == SLIM_E_NOMEM)
		return SLIM_E_NOMEM;
	if(err != SLIM_E_OK)
		return SLIM_E_OK;

	in_box->uBGSoundElement.fInclPix = incl_pix;
	return SLIM_E_OK;
}

SLIM_API void
TBrowser_HTMLEnableBGSound(TBrowser *self)
{
	HTMLPageMaker_EnableBGSound(&self->fHTMLPageMakerClass);
}

SLIM_API void
TBrowser_HTMLDisableBGSound(TBrowser *self)
{
	HTMLPageMaker_DisableBGSound(&self->fHTMLPageMakerClass);
}

SLIM_API TContent
TBrowser_PaneGetBGSoundContent(TBrowser *self, TBrowserPane *in_pane, slim_pix in_bgsound_node)
{
	TPageDepot *depot;
	TPageOutline *outline;
	THTMLBox *box;
	slim_pix incl_pix;
	TPageInclusion *incl;
	TContent cont;

	if (!in_pane || !in_bgsound_node)
		return slim_nil;

	outline = TBrowserPane_PageOutline(in_pane);
	incl_pix = slim_pix_nil;
	box = TPageOutline_LocateItem(outline, in_bgsound_node);
	if(TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box) == SLIM_TOKEN_HTEL_bgsound){
		incl_pix = box->uBGSoundElement.fInclPix;
	}
	TPageOutline_UnlocateItem(outline, in_bgsound_node);

	if (incl_pix == slim_pix_nil)
		return slim_nil;

	depot = TBrowserPane_PageDepot(in_pane);
	incl = TPageDepot_LocateItem(depot, incl_pix);
	cont = incl->fContent;
	TPageDepot_UnlocateItem(depot, incl_pix);
	return cont;
}

SLIM_API void
TBrowser_HTMLEnableWapAccesskey(TBrowser *self)
{
	HTMLPageMaker_EnableWapAccesskey(&self->fHTMLPageMakerClass);
}

SLIM_API void
TBrowser_HTMLDisableWapAccesskey(TBrowser *self)
{
	HTMLPageMaker_DisableWapAccesskey(&self->fHTMLPageMakerClass);
}

