/*
	slim_pmaker_wml.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

/*
 * Utility
 */


TString
TWMLPageMaker_ConvertCharsetSS(TWMLPageMaker *self, slim_char *in_str,
			       slim_int in_len, slim_int in_tocharset)
{
	slim_int new_len;
	slim_split_ss ss;
	TString result;
	slim_int arch_charset, langset;

	arch_charset = TPageOutline_ContentStringCharSet(self->fBase.fPageOutline);
	langset = TPageOutline_ContentStringLangSet(self->fBase.fPageOutline);

	if( in_tocharset == SLIM_CHARSET_UNKNOWN
	    || arch_charset == SLIM_CHARSET_UNKNOWN
	    || arch_charset == in_tocharset )
	        return String_NewSS(in_str, in_len);

	SLIM_SPLIT_SS_SET(ss, in_str, in_len);
	new_len = CharSet_Convert(slim_nil, &ss, in_tocharset, arch_charset);
	result = String_NewSS(slim_nil, new_len);
	if( result == slim_nil ){
		return slim_nil;
	}
	
	new_len = CharSet_Convert(TString_Lock(result), &ss, in_tocharset, arch_charset);
	TString_Unlock(result);
	slim_vhandle_realloc((slim_vhandle)result, new_len + 1);

	return result;
}

TString
TWMLPageMaker_ConvertCharsetTS(TWMLPageMaker *self, TString in_str, slim_int in_tocharset)
{
	TString result;

	result = TWMLPageMaker_ConvertCharsetSS(self, TString_Lock(in_str),
						TString_Length(in_str), in_tocharset);
	TString_Unlock(in_str);
	return result;
}

TWMLElementInfo *
TWMLPageMaker_GetElementInfo( TWMLPageMaker *self, slim_pix pix )
{
	TWMLElementInfo *info;
	TWMLBoxItem *item;

	item = TPageOutline_LocateItem( self->fBase.fPageOutline, pix );

	if( item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT ){
		info = TOutlineItem_GetWMLElementInfo((TOutlineItem *)item);
	}
	else{
		info = slim_nil;
	}

	TPageOutline_UnlocateItem( self->fBase.fPageOutline, pix );

	return info;
}

slim_int
TWMLPageMaker_LastAction(TWMLPageMaker *self)
{
	slim_int flag;

	if(self->fLastAction != SLIM_WMLTRANSIT_ACTION_UNKNOWN)
		return self->fLastAction;
	flag  = TContent_RequestFlag( self->fBase.fNetDoc->fContent );
	if(flag & SLIM_CONTENT_BY_HISTORYBACK){
		return SLIM_WMLTRANSIT_ACTION_PREV;
	}else if(flag & SLIM_CONTENT_BY_HISTORYFORW){
		return SLIM_WMLTRANSIT_ACTION_FORW;
	}
	
	return SLIM_WMLTRANSIT_ACTION_UNKNOWN;
}

static slim_int
Tree_Foreach_FindHead(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TWMLElementInfo *elem_info;
	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	elem_info = TOutlineItem_GetWMLElementInfo(item);
	switch(elem_info->fBase.fID){
	case SLIM_TKID_WMLEL_wml:
		return SLIM_TREE_FOREACH_CONTINUE;
	case SLIM_TKID_WMLEL_head:
		return SLIM_TREE_FOREACH_BREAK;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}
}

slim_pix
TWMLPageMaker_HeadPix(TWMLPageMaker *self)
{
	slim_pix head_pix = slim_pix_nil;

	
	TPageOutline_Foreach1(
		self->fBase.fPageOutline, slim_pix_nil,
		Tree_Foreach_FindHead, slim_nil, &head_pix);

	return head_pix;
}

static slim_int
Tree_Foreach_FindTemplate(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TWMLElementInfo *elem_info;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;
	elem_info = TOutlineItem_GetWMLElementInfo(item);
	switch(elem_info->fBase.fID){
	case SLIM_TKID_WMLEL_wml:
		return SLIM_TREE_FOREACH_CONTINUE;
	case SLIM_TKID_WMLEL_template:
		return SLIM_TREE_FOREACH_BREAK;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}
}

slim_pix
TWMLPageMaker_TemplatePix(TWMLPageMaker *self)
{
	slim_pix templ_pix = slim_pix_nil;

	TPageOutline_Foreach1(
		self->fBase.fPageOutline, slim_pix_nil,
		Tree_Foreach_FindTemplate, slim_nil, &templ_pix);

	return templ_pix;
}

TWMLContext *
TWMLPageMaker_WMLContext(TWMLPageMaker *self)
{
	if(self->fWMLCtx)
		return self->fWMLCtx;

	self->fWMLCtx = TBrowserWindow_WMLContext(TPageMaker_Pane(self)->fBrowserWindow);
	return self->fWMLCtx;
}

/***************************
 * Additional TTree method *
 ***************************/

slim_bool
TPageOutline_MoveChildlen(TPageOutline *self, slim_pix src_pix, slim_pix dest_pix)
{
	slim_pix cur, next;

	if( !src_pix || !dest_pix )
		return slim_false;

	cur = TPageOutline_FirstChild(self, src_pix);

	while( cur ){
		next = TPageOutline_NextItem(self, cur);
		TPageOutline_ChainChildLast(self, dest_pix, cur);
		cur = next;
	}

	return slim_true;
}

slim_bool
TWMLPageMaker_FindAncestorByID(TWMLPageMaker *self, slim_pix in_pix, slim_int in_ID, slim_pix *out_pix )
{
	return TPageOutline_FindAncestorWMLElementByTKID(
		self->fBase.fPageOutline, in_pix, in_ID, out_pix );
}

slim_bool
TWMLPageMaker_FindChildByID(TWMLPageMaker *self, slim_pix in_pix, slim_int in_ID, slim_pix *out_pix )
{
	return TPageOutline_FindDescendantWMLElementByTKID(
		self->fBase.fPageOutline, in_pix, in_ID, out_pix );
}

/************************************
 * Additional TPageOutline function *
 ************************************/


slim_bool
TPageOutline_StartReadWMLAttr(TPageOutline *self, TOutlineAttributesReader *in_reader, slim_pix in_pix)
{
	TOutlineItem_Element *item;
	slim_pix attr_pix;

	item = TPageOutline_LocateItem(self, in_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(self, in_pix);

	return TOutlineAttributesReader_Start(in_reader, self, in_pix);
}

/******************************
 * Additional T*String method *
 ******************************/



/* file name */
enum {
	SLIM_SPLIT_FILENAME_DRIVE,
	SLIM_SPLIT_FILENAME_PATH,
	SLIM_SPLIT_FILENAME_FILE,
	SLIM_SPLIT_FILENAME_EXT,
	SLIM_SPLIT_FILENAME_ENUMS
};

enum {
	SLIM_SPLIT_FILENAME_DELIM_AUTO = 0,
	SLIM_SPLIT_FILENAME_DELIM_UN_X = '/',
	SLIM_SPLIT_FILENAME_DELIM_DOS = '\\',
	SLIM_SPLIT_FILENAME_DELIM_APPLE = ':',
	SLIM_SPLIT_FILENAME_DELIM_DEFAULT = SLIM_SPLIT_FILENAME_DELIM_DOS
};

static slim_int
slim_split_filename_determine_delim(slim_split_ss *in_ss)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_ss->s, in_ss->len);
	if(slim_splbefore_char(ss, SLIM_C(SLIM_SPLIT_FILENAME_DELIM_APPLE)))
		return SLIM_SPLIT_FILENAME_DELIM_APPLE;

	SLIM_SPLIT_SS_SET(ss[0], in_ss->s, in_ss->len);
	if(slim_splbefore_char(ss, SLIM_C(SLIM_SPLIT_FILENAME_DELIM_UN_X)))
		return SLIM_SPLIT_FILENAME_DELIM_UN_X;

	return SLIM_SPLIT_FILENAME_DELIM_DOS;
}

void
slim_split_filename_ss(slim_split_ss *inout_ss, slim_int in_delim)
{
	if(in_delim == SLIM_SPLIT_FILENAME_DELIM_AUTO){
		in_delim = slim_split_filename_determine_delim(inout_ss);
	}
	
	slim_ss_zapwhite(&inout_ss[0].s, &inout_ss[0].len);

	slim_rsplboth_char(inout_ss, SLIM_C('.'));
	inout_ss[SLIM_SPLIT_FILENAME_EXT] = inout_ss[1];
	slim_rsplboth_char(inout_ss, in_delim);
	inout_ss[SLIM_SPLIT_FILENAME_FILE] = inout_ss[1];
	if(in_delim == SLIM_SPLIT_FILENAME_DELIM_DOS){
		slim_rsplboth_char(inout_ss, SLIM_C(':'));
		inout_ss[SLIM_SPLIT_FILENAME_PATH] = inout_ss[1];
	}
	else{
		inout_ss[SLIM_SPLIT_FILENAME_PATH] = inout_ss[0];
		inout_ss[0].len = 0;
	}
}


/*
 * Parse progress
 */

static slim_int
TWMLPageMaker_CheckDocTree( TWMLPageMaker *self )
{
	if(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEFAILED)
		return SLIM_E_GENERIC;

	/* wait until the OutlineTree to be prepared */
	if (!(self->fBase.fPageOutline->fFlag & SLIM_OUTLINE_DOCTREEPREPARED))
		return SLIM_E_WOULDBLOCK;

	self->fFlag |= SLIM_WMLMAKER_READY_OUTLINETREE;

	return SLIM_E_OK;
}

static slim_int
TWMLPageMaker_ParseProgress(TWMLPageMaker *self)
{
	slim_int result;

	if (self->fBase.fNetDoc == slim_nil)
		return SLIM_POLL_CONTINUE;

	if(self->fFlag & SLIM_WMLMAKER_NEED_RESTART){
		TBrowserPane_RestartPageMaker(TPageMaker_Pane(&self->fBase));
		TBrowserPane_ClearTitle(TPageMaker_Pane(&self->fBase));
		return SLIM_POLL_BREAK;
	}
	
	if(self->fFlag & SLIM_WMLMAKER_READY_OUTLINETREE){
		return SLIM_POLL_DONE;
	}

	result = TWMLPageMaker_CheckDocTree( self );
	if( result != SLIM_E_OK ){
		if( result == SLIM_E_WOULDBLOCK )
			return SLIM_POLL_CONTINUE;
		else
			return SLIM_POLL_ERROR;
	}

	return SLIM_POLL_DONE;
}


/*
 * wait for image inclusion and image size.
 */
struct IncludeImage_Arg {
	TWMLPageMaker *fMaker;
	slim_char *fContStr;
	slim_int fImages;
};

static slim_int
TWMLPageMaker_NewPageImage(TWMLPageMaker *self, slim_char *in_contstr,
						   slim_pix in_pix, TWMLBoxItem_Element *in_box, slim_int in_tkid)
{
	slim_offlen src;
	TPageImageInfo imginfo;

	if(!TWMLPageMaker_FindAttribute(self, in_box, in_tkid, &src.off, &src.len ) || src.off < 0 ){
		if(in_tkid == SLIM_TKID_WMLAT_localsrc)
			return SLIM_E_NOTFOUND;
		else{ 	/* SLIM_TKID_WMLAT_src */
			imginfo.fBaseURL = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
			imginfo.fURL.s = slim_nil;
			imginfo.fURL.len = -1;
		}
	}else{
		if (in_tkid == SLIM_TKID_WMLAT_localsrc) {
			TURLString localsrc_url;
			localsrc_url = URLString_NewSS(in_contstr + src.off, src.len);
			if (localsrc_url == slim_nil)
				return SLIM_E_NOMEM;
			/* Only supports localsrc attribute that uses "pict" scheme */
			if (URLSchemeInfo_URLSchemeID(TBrowser_URLSchemeInfoClass(TPageMaker_Browser(self)), localsrc_url) != SLIM_URL_SCHEME_PICTP) {
				TURLString_Delete(localsrc_url);
				return SLIM_E_NOTFOUND;
			}
			TURLString_Delete(localsrc_url);
			imginfo.fBaseURL = slim_nil;
		} else
			imginfo.fBaseURL = TNetDoc_BaseURL(TPageMaker_NetDoc(self));
		imginfo.fURL.s = in_contstr + src.off;
		imginfo.fURL.len = src.len;
	}
	imginfo.fOutlinePix = in_pix;
	imginfo.fImageInput = slim_false;
	in_box->fDepotPix = TPageDepot_NewPageImageNoCDATA(TPageMaker_PageDepot(self), &imginfo);

	if(in_box->fDepotPix == slim_pix_nil)
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

static slim_int
Tree_Foreach_IncludeImage( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct IncludeImage_Arg *arg = (struct IncludeImage_Arg *)in_arg;
	slim_int err;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if(TOutlineItem_GetWMLElementInfo(item)->fBase.fID != SLIM_TKID_WMLEL_img )
		return SLIM_TREE_FOREACH_CONTINUE;

	err = TWMLPageMaker_NewPageImage(arg->fMaker, arg->fContStr, in_pix, (TWMLBoxItem_Element *)item, SLIM_TKID_WMLAT_localsrc);
	if(err == SLIM_E_NOTFOUND){
		err = TWMLPageMaker_NewPageImage(arg->fMaker, arg->fContStr, in_pix, (TWMLBoxItem_Element *)item, SLIM_TKID_WMLAT_src);
	}
	if(err == SLIM_E_NOMEM){
		return SLIM_TREE_FOREACH_BREAK;
	}
	if(err == SLIM_E_OK){
		arg->fImages++;
	}
	return SLIM_TREE_FOREACH_CONTINUE;
	
}

static slim_int
TWMLPageMaker_IncludeImage(TWMLPageMaker *self)
{
	slim_pix err_pix;
	struct IncludeImage_Arg arg;

	arg.fMaker = self;
	arg.fContStr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	arg.fImages = 0;

	err_pix = slim_pix_nil;
	TPageOutline_Foreach1(
		self->fBase.fPageOutline, self->fSelectedCard,
		Tree_Foreach_IncludeImage, (slim_opaque)&arg, &err_pix);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	if(err_pix){
		self->fFlag |= SLIM_WMLMAKER_ERROR_NOMEM;
		return SLIM_POLL_ERROR;
	}
	if(arg.fImages > 0){
		return SLIM_POLL_BREAK;
	}
	return SLIM_POLL_DONE;
}

static slim_int
PageOutlineForeach_WMLNode_ClearPix(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TWMLBoxItem *box = (TWMLBoxItem *)in_item;

	switch(item->uObject.fType->fID){
	case SLIM_OUTLINE_TYPEID_ROOT:
		box->uRoot.fEditorPix = slim_pix_nil;
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		item->uElement.fEditorElement = slim_pix_nil;
		box->uElement.fDepotPix = slim_pix_nil;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
		box->uText.fEditorPix = slim_pix_nil;
		break;
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}

static void
TWMLPageMaker_ClearEditorDepotPix(TWMLPageMaker *self)
{
	/* clear Editor end Depot pix */
	TPageOutline_Foreach1(TPageMaker_PageOutline(self), slim_pix_nil, PageOutlineForeach_WMLNode_ClearPix, slim_nil, slim_nil);

}

/*
 * Header 
 */


static slim_bool
TWMLPageMaker_CheckMETA(TWMLPageMaker *self, slim_pix in_head_pix)
{
	slim_pix meta_pix;
	slim_bool result = slim_true;
	TPageOutline *outline = TPageMaker_PageOutline(self);

	meta_pix = TPageOutline_FirstChild(outline, in_head_pix);
	while(meta_pix){
		if(TPageOutline_WMLElementInfo(outline, meta_pix) == SLIM_TOKEN_WMLEL_meta) {
			if(TWMLPageMaker_FindAttribute2(
				self,meta_pix,SLIM_TKID_WMLAT_http_equiv, slim_nil, slim_nil))
				result = TPageMaker_CheckMETA_http_equiv(&self->fBase, meta_pix);
			else if(TWMLPageMaker_FindAttribute2(
				self,meta_pix,SLIM_TKID_WMLAT_name, slim_nil, slim_nil))
				result = TPageMaker_CheckMETA_name(&self->fBase, meta_pix);
			if(!result)
				break;
		}
		meta_pix = TPageOutline_NextItem(outline, meta_pix);
	}

	return result;
}


static slim_int
TWMLPageMaker_ProcessHeader(TWMLPageMaker *self)
{
	slim_pix head_pix;

	head_pix = TWMLPageMaker_HeadPix(self);
	if(head_pix){
		if(!TWMLPageMaker_CheckMETA(self, head_pix))
			return SLIM_POLL_ERROR;
	}
	return SLIM_POLL_DONE;
}

struct SelectCardByID_Arg{
	TWMLPageMaker *fMaker;
	slim_split_ss fID;
	slim_pix fPix;
	slim_char *fContStr;
};

static slim_int
Tree_Foreach_SelectCardByID(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct SelectCardByID_Arg *arg = (struct SelectCardByID_Arg *)in_arg;
	slim_offlen id;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	switch(TOutlineItem_GetWMLElementInfo(item)->fBase.fID){
	case SLIM_TKID_WMLEL_card:
		if(!arg->fPix)
			arg->fPix = in_pix; /* the first card */

		if(arg->fID.len < 1){
			/* no fragment */
			return SLIM_TREE_FOREACH_BREAK;
		}

		if(TWMLPageMaker_FindAttribute(
			arg->fMaker, in_item, SLIM_TKID_WMLAT_id, &id.off, &id.len)
		   &&
		   slim_ss_streq_ss(arg->fID.s, arg->fID.len, arg->fContStr + id.off, id.len)
			){
			arg->fPix = in_pix;
			return SLIM_TREE_FOREACH_BREAK;
		}

		return SLIM_TREE_FOREACH_SKIP;
	case SLIM_TKID_WMLEL_wml:
		return SLIM_TREE_FOREACH_CONTINUE;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}

}

static slim_int
TWMLPageMaker_SelectCard(TWMLPageMaker *self)
{
	TString fragment, title;
	slim_offlen val;
	TPageOutline *outline = TPageMaker_PageOutline(self);
	struct SelectCardByID_Arg arg;

	if(TContent_Fragment(self->fBase.fNetDoc->fContent)){
		fragment = TContent_MakeUnescapedFragment(self->fBase.fNetDoc->fContent);
		if(!fragment)
			return SLIM_POLL_ERROR;
		SLIM_SPLIT_SS_SET(arg.fID, TString_Lock(fragment), TString_Length(fragment));
		SLIM_SS_INC(arg.fID.s, arg.fID.len); /* remove '#' */
	}else{
		SLIM_SPLIT_SS_SET(arg.fID, slim_nil, 0);
		fragment = slim_nil;
	}

	arg.fMaker = self;
	arg.fPix = slim_pix_nil;
	arg.fContStr = TPageOutline_LockContentString(outline, 0);
	TPageOutline_Foreach1(outline, slim_pix_nil,
		Tree_Foreach_SelectCardByID, (slim_opaque)&arg, slim_nil);
	TPageOutline_UnlockContentString(outline);

	if(fragment){
		TString_Unlock(fragment);
		TString_Delete(fragment);
	}

	if( !arg.fPix ){
		SLIM_DP(("deck has no card"));
		self->fFlag |= SLIM_WMLMAKER_ERROR_NOCARD;
	}

	if(TPageOutline_FindWMLElementAttributeByTKID(outline, arg.fPix, SLIM_TKID_WMLAT_title, &val.off, &val.len)){
		arg.fContStr = TPageOutline_LockContentString(outline, val.off);
		title = String_NewSS(arg.fContStr, val.len);
		TPageOutline_UnlockContentString(outline);
		TBrowserPane_SetTitle(TPageMaker_Pane(self), title, TPageOutline_ContentStringCharSet(outline));
		TString_Delete(title);
	}
	self->fSelectedCard = arg.fPix;
	TWMLPageMaker_SetExitTriggerPix(self, slim_pix_nil);
	TWMLPageMaker_SetExitTriggerType(self, SLIM_WMLTRANSIT_TRIGGER_UNKNOWN);
	TWMLPageMaker_SetExitTriggerFlag(self, SLIM_FLAG_NONE);
	return SLIM_POLL_DONE;	
}

static slim_int
TWMLPageMaker_ProgressDone(TWMLPageMaker *self)
{
	TPageDepot *depot = &self->fBase.fPane->fPageDepot;

	if( !TWMLPageMaker_FormatDoButton(self) ){
		self->fFlag |= SLIM_WMLMAKER_ERROR_GENERIC;
		return SLIM_POLL_ERROR;
	}

	TPageEditor_NotifyAppendFinished(TPageMaker_PageEditor(self));

	if(!TPageMaker_CheckRefreshHeader(&self->fBase))
		return SLIM_POLL_ERROR;
	TPageDepot_StartClientPullTimer(depot);
	TPageDepot_FirePostedImageEvent(depot);

	self->fFlag |= SLIM_POLL_DONEBIT;

	if (self->fFlag & SLIM_WMLMAKER_ERROR_NOCARD)
		return SLIM_POLL_ERROR;

	return SLIM_POLL_DONE;
}

static slim_int
TWMLPageMaker_ProgressDoneByOnEnterEvent(TWMLPageMaker *self)
{
	TPageEditor_NotifyAppendFinished(TPageMaker_PageEditor(self));
	self->fFlag |= SLIM_POLL_DONEBIT;

	if (self->fFlag & SLIM_WMLMAKER_ERROR_NOCARD)
		return SLIM_POLL_ERROR;

	return SLIM_POLL_DONE;
}

/********************
 * Inherited member *
 ********************/


static slim_int
TWMLPageMaker_Progress(TPageMaker *base)
{
	TWMLPageMaker *self = (TWMLPageMaker *)base;
	slim_int start, poll, max_stay_time;
	TPageEditor *editor = TPageMaker_PageEditor(self);
	slim_bool need_continue;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop;
#endif

	if (self->fFlag & SLIM_POLL_DONEBIT)
		return SLIM_POLL_DONE;
	if (self->fFlag & SLIM_WMLMAKER_ERRORMASK)
		return SLIM_POLL_ERROR;

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	max_stay_time = TPageMaker_Browser(self)->fPref.fPageMakerMaxStayTime;
	start = slimGetTickCount();
	need_continue = (max_stay_time != 0);
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	loop = 0;
#endif
	do {
		switch(self->fMode){
		case SLIM_WMLMAKER_MODE_PARSE:
			SLIM_LOG_FUNCENTER(TWMLPageMaker, ParseProgress, self, (""));
			poll = TWMLPageMaker_ParseProgress(self);
			SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
			if(poll == SLIM_POLL_DONE)
				self->fMode = SLIM_WMLMAKER_MODE_PROCESS_HEADER;
			break;
		case SLIM_WMLMAKER_MODE_PROCESS_HEADER:
			poll =  TWMLPageMaker_ProcessHeader(self);
			if(poll == SLIM_POLL_DONE)
				self->fMode = SLIM_WMLMAKER_MODE_SELECT_CARD;
			break;
		case SLIM_WMLMAKER_MODE_SELECT_CARD:
			poll =  TWMLPageMaker_SelectCard(self);
			if(poll == SLIM_POLL_DONE)
				self->fMode = SLIM_WMLMAKER_MODE_ENTER_CARD;
			break;
		case SLIM_WMLMAKER_MODE_ENTER_CARD:
			poll =  TWMLPageMaker_EnterCard(self);
			if(poll == SLIM_POLL_DONE)
				self->fMode = SLIM_WMLMAKER_MODE_INCLUDE_IMAGE;
			if (self->fFlag & SLIM_POLL_DONEBIT) {
				/* skip after process, because onenterXXX event is fired */
				poll = TWMLPageMaker_ProgressDoneByOnEnterEvent(self);
				if (poll == SLIM_POLL_DONE)
					self->fMode = SLIM_WMLMAKER_MODE_DONE;
			}
			break;
		case SLIM_WMLMAKER_MODE_INCLUDE_IMAGE:
			if (self->fFlag & SLIM_WMLMAKER_ERROR_NOCARD)
				poll = SLIM_POLL_DONE;
			else
				poll = TWMLPageMaker_IncludeImage(self);
			if(poll == SLIM_POLL_DONE ||
			   poll == SLIM_POLL_BREAK){
				self->fMode = SLIM_WMLMAKER_MODE_RENDER;
			}
			break;
		case SLIM_WMLMAKER_MODE_RENDER:
			poll = TWMLPageMaker_FormatCard(self);
			if(poll == SLIM_POLL_DONE)
				self->fMode = SLIM_WMLMAKER_MODE_START_TIMER;
			break;
		case SLIM_WMLMAKER_MODE_START_TIMER:
			if (!(self->fFlag & SLIM_WMLMAKER_ERROR_NOCARD))
				TWMLPageMaker_StartTimer(self);
			poll = TWMLPageMaker_ProgressDone(self);
			if(poll == SLIM_POLL_DONE)
				self->fMode = SLIM_WMLMAKER_MODE_DONE;
			break;
		case SLIM_WMLMAKER_MODE_DONE:
			editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
			return SLIM_POLL_DONE;
		default:
			poll = SLIM_POLL_ERROR;
			break;
		}
		if (poll != SLIM_POLL_DONE) {
			editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
			return poll;
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if (max_stay_time < 0)
			continue;
		if (max_stay_time == 0)
			break;
		if ((loop++ & SLIM_TICKYIELD_MASK) != 0)
			continue;
		need_continue = (slimGetTickCount() - start) < max_stay_time;
#else
		need_continue = (max_stay_time < 0 ? slim_true : (slimGetTickCount() - start) < max_stay_time);
#endif
	} while (need_continue);

	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	return SLIM_POLL_CONTINUE;
}

static slim_bool
TWMLPageMaker_Start(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane)
{
	TWMLPageMaker *self = (TWMLPageMaker *)in_self;

	self->fFlag = SLIM_FLAG_NONE;
	self->fMode = SLIM_WMLMAKER_MODE_PARSE;
	self->fSelectedCard = slim_pix_nil;
	self->fWMLCtx = slim_nil;
	TWMLCardInfo_Init(&self->fSelectedCardInfo);
	self->fCurrentPMode = SLIM_STYLE_ENUM_NORMAL;
	self->fLastAction = TWMLPageMaker_WMLContext(self)->fLastAction;
	self->fLastTrigger = TWMLPageMaker_WMLContext(self)->fLastTrigger;

	TWMLContext_ClearBackByError(TWMLPageMaker_WMLContext(self));
	TWMLContext_ClearRenovate(TWMLPageMaker_WMLContext(self));
	TWMLPageMaker_WMLContext(self)->fLastAction = SLIM_WMLTRANSIT_ACTION_UNKNOWN;
	TWMLPageMaker_WMLContext(self)->fLastTrigger = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;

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

	return slim_true;
}

static void
TWMLPageMaker_Abort(TPageMaker *in_self)
{
	TWMLPageMaker *self = (TWMLPageMaker *)in_self;

	self->fFlag |= SLIM_POLL_DONEBIT;
}

static slim_int
TWMLPageMaker_NotifyChangeContent(TPageMaker *in_self, TBrowserPane *in_pane, TContentRequest *in_req,
								  TInvokerInfo *in_invoker_info, slim_bool *out_need_req)
{
	TWMLPageMaker *self = (TWMLPageMaker *)in_self;
	*out_need_req = TWMLPageMaker_CanExitCard(self);
	return ((*out_need_req) ? SLIM_E_OK : SLIM_E_INVAL);
}


static slim_bool
WMLPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	TBrowserPane *pane = in_netdoc->fNetDocChain->fPane;

	return TPageMaker_Start((TPageMaker *)&pane->fPageMakerStore, &TBrowserPane_Browser(pane)->fWMLPageMakerClass.fBase, in_netdoc, pane);
}

static slim_int
WMLPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	switch (in_outline_item_type){
	case SLIM_OUTLINE_TYPEID_ROOT:
		return sizeof( TWMLBoxItem_Root );
	case SLIM_OUTLINE_TYPEID_TEXT:
		return sizeof( TWMLBoxItem_Text );
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		return sizeof( TWMLBoxItem_Element );
	default:
		return in_default_size;
	}
}


/****************
 * Class method *
 ****************/

void
TWMLCardInfo_Tidy( TWMLCardInfo *self )
{
}


void
TWMLCardInfo_Init( TWMLCardInfo *self )
{
	self->fOnEnterForward = slim_pix_nil;
	self->fOnEnterBackward = slim_pix_nil;
	self->fOnTimer = slim_pix_nil;
	self->fTimer = slim_pix_nil;
	self->fTimerExpire = -1;
	self->fExitTriggerPix = slim_pix_nil;
	self->fExitTriggerType = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
	self->fLastExitTriggerType = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
	self->fExitTriggerFlag = SLIM_FLAG_NONE;
	self->fRadioSelItems = 0;
}


static void
TWMLPageMaker_Tidy(TPageMaker *in_self, slim_int in_reason)
{
	TWMLPageMaker *self = (TWMLPageMaker *)in_self;

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * WMLScript_NotifyPageMakerTidy is used to notify
	 * "transit (exit) from current card" to WMLScript engine.
	 * This may occur when use click the anchor while WMLScript is running.
	 * OR when 'refresh' is called.
	 */
	if (!WMLScript_IsKilled()) {
		WMLScript_Notify_WMLPageMaker_Tidy(self);
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

	if(in_reason == SLIM_PANE_TIDY_DELETE ){
		if(self->fSelectedCardInfo.fTimer)
			TPageDepot_UnscheduleTimer(TPageMaker_PageDepot(self), self->fSelectedCardInfo.fTimer);
		if(self->fFlag & SLIM_WMLMAKER_READY_CARD)
			TWMLPageMaker_ClearDoButton(self);
	}else{
		TWMLPageMaker_ExitCard(self, in_reason);
		TWMLPageMaker_ClearEditorDepotPix(self);
	}
	TWMLCardInfo_Tidy(&self->fSelectedCardInfo);
}

void
WMLPageMaker_Initialize(TWMLPageMakerClass *in_class)
{
	PageMaker_Initialize(&in_class->fBase);
	in_class->fBase.fPageMakerType = SLIM_PAGEMAKER_WML;
	in_class->fBase.fStartProc = TWMLPageMaker_Start;
	in_class->fBase.fTidyProc = TWMLPageMaker_Tidy;
	in_class->fBase.fProgressProc = TWMLPageMaker_Progress;
	in_class->fBase.fAbortProc = TWMLPageMaker_Abort;
	in_class->fBase.fNotifyChangeContentProc = TWMLPageMaker_NotifyChangeContent;
	in_class->fBase.fInitStyleProc = TWMLPageMaker_Default_InitStyle;
}

void
WMLPageMaker_Finalize(TWMLPageMakerClass *in_class)
{
}

void
WMLPageMaker_InitNetDocProcessor( TNetDocProcessorClass *procclass )
{
	procclass->fStartProc = WMLPageMaker_NotifyStart;
	procclass->fItemSizeProc = WMLPageMaker_ItemSize;
}

#endif /* SLIM_CONFIG_USE_WML */

