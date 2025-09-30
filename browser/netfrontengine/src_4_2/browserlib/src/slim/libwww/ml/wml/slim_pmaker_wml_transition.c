/*
	slim_pmaker_wml_transition.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

/*******************
 * TWMLTransitInfo *
 *******************/

static slim_int
Tree_Foreach_FindActionElement( slim_pix pix, slim_int in_dir,void *in_item, slim_opaque data )
{
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;
	slim_int *type = (slim_int *)data;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	switch( TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID ){
	case SLIM_TKID_WMLEL_go:
		*type = SLIM_WMLTRANSIT_ACTION_GO;
		break;
	case SLIM_TKID_WMLEL_prev:
		*type = SLIM_WMLTRANSIT_ACTION_PREV;
		break;
	case SLIM_TKID_WMLEL_refresh:
		*type = SLIM_WMLTRANSIT_ACTION_REFRESH;
		break;
	case SLIM_TKID_WMLEL_noop:
		*type = SLIM_WMLTRANSIT_ACTION_NOOP;
		break;
	default:
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	return SLIM_TREE_FOREACH_BREAK;
}

static slim_int
TWMLPageMaker_FindActionElement( TWMLPageMaker *self, slim_pix in_pix, slim_pix *out_pix )
{
	slim_int type = SLIM_WMLTRANSIT_ACTION_UNKNOWN;

	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), in_pix,
		Tree_Foreach_FindActionElement, (slim_opaque)&type, out_pix );

	return type;
}

slim_int
TWMLPageMaker_FindTransitAction( TWMLPageMaker *self, slim_pix pix, slim_pix *out_pix )
{
	TWMLElementInfo *eleminfo;

	eleminfo = TWMLPageMaker_GetElementInfo(self, pix);

	switch( eleminfo->fBase.fID ){
	case SLIM_TKID_WMLEL_card:
	case SLIM_TKID_WMLEL_template:
	case SLIM_TKID_WMLEL_a:
		if( out_pix ) *out_pix = pix;
		return SLIM_WMLTRANSIT_ACTION_GO;
	case SLIM_TKID_WMLEL_radioopt:
	case SLIM_TKID_WMLEL_option:
	{
		slim_bool found;

		found = TWMLPageMaker_FindAttribute2(
			self, pix, SLIM_TKID_WMLAT_onpick, slim_nil, slim_nil );

		if( found ){
			if( out_pix ) *out_pix = pix;
			return SLIM_WMLTRANSIT_ACTION_GO;
		}
		
		break;
	}
	default:
		break;
	}

	return TWMLPageMaker_FindActionElement(self,pix,out_pix);
}

static TURLString
prepareURL(TWMLPageMaker *self, slim_pix elempix, slim_int transit_type, slim_int *out_charset )
{
	TPageOutline *outline;
	slim_bool found;
	TWMLBoxItem *item;
	TURLString url;
	slim_int off, len, err;
	slim_char *s;

	SLIM_INT_UNINITIALIZE(off);
	SLIM_INT_UNINITIALIZE(len);

	outline = TPageMaker_PageOutline(self);
	if (TPageOutline_ItemTypeID(outline, elempix) != SLIM_OUTLINE_TYPEID_ELEMENT) {
		SLIM_DP(("not a element"));
		return slim_nil;
	}

	item = TPageOutline_LockItem(outline, elempix);
	switch (TWMLPageMaker_ExpandVarNode_Elem(self, elempix, &item->uElement, slim_nil, TPageOutline_OriginalCharSet(outline))) {
	case SLIM_E_NOMEM:
		TPageOutline_UnlockItem(outline, elempix);
		return slim_nil;
	case SLIM_E_OK:
	default:
		break;
	}

	switch( TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID ){
	case SLIM_TKID_WMLEL_go:
	case SLIM_TKID_WMLEL_a:
		found = TWMLPageMaker_FindAttribute2(
			self, elempix, SLIM_TKID_WMLAT_href, &off, &len );
		break;
	case SLIM_TKID_WMLEL_card:
	case SLIM_TKID_WMLEL_template:
	{
		slim_int id;
		switch( transit_type ){
		case SLIM_WMLTRANSIT_TRIGGER_FORWARD:
			id = SLIM_TKID_WMLAT_onenterforward;
			break;
		case SLIM_WMLTRANSIT_TRIGGER_BACKWARD:
			id = SLIM_TKID_WMLAT_onenterbackward;
			break;
		case SLIM_WMLTRANSIT_TRIGGER_TIMER:
			id = SLIM_TKID_WMLAT_ontimer;
			break;
		default:
			id = -1;
			break;
		}
		found = TWMLPageMaker_FindAttribute2(
			self, elempix, id, &off, &len );
		break;
	}
	case SLIM_TKID_WMLEL_option:
	case SLIM_TKID_WMLEL_radioopt:
		found = TWMLPageMaker_FindAttribute2(
			self, elempix, SLIM_TKID_WMLAT_onpick, &off, &len );
		break;
	default:
		found = slim_false;
		break;
	}

	TPageOutline_UnlockItem(outline, elempix);


	if( !found ){
		SLIM_DP(("no action is found"));
		return slim_nil;
	}

	s = TPageOutline_LockContentString(outline, off);
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(self->fBase.fNetDoc), s, len,
		TPageOutline_ContentStringCharSet(outline), TPageOutline_OriginalCharSet(outline),
		&self->fBase.fPane->fClass->fBrowser->fURLSchemeInfoClass, &url, out_charset);
	TPageOutline_UnlockContentString(outline);

	if(err != SLIM_E_OK)
		return slim_nil;

	return url;
}

static void
readGoAttr(TWMLTransitInfo *self, TWMLPageMaker *maker, slim_pix actionpix )
{
	slim_pix attr_pix;
	TOutlineItem_Element *item;
	TOutlineAttributesReader reader;

	if( TWMLPageMaker_GetElementInfo(maker, actionpix)->fBase.fID
	    != SLIM_TKID_WMLEL_go )
		return;

	item = TPageOutline_LocateItem(maker->fBase.fPageOutline, actionpix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(maker->fBase.fPageOutline, actionpix);
	if(TOutlineAttributesReader_Start(&reader, maker->fBase.fPageOutline, attr_pix)){
		while( TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil) ){
			switch( TOutlineNameID_ToWMLAttrInfo(reader.fNameID)->fBase.fID ){
			case SLIM_TKID_WMLAT_sendreferer:
				if( slim_ss_streq_ss(reader.fValue.s, reader.fValue.len,
					SLIM_TKNAM_WMLVL_false, SLIM_TKLEN_WMLVL_false) ){
					self->fFlag |= SLIM_WMLTRANSIT_FLAG_NOREFERER;
				}
				break;
			case SLIM_TKID_WMLAT_method:
				if( slim_ss_streq_ss(reader.fValue.s, reader.fValue.len,
					SLIM_TKNAM_WMLVL_post, SLIM_TKLEN_WMLVL_post) ){
					self->fFlag |= SLIM_WMLTRANSIT_FLAG_POST;
				}
				break;
			case SLIM_TKID_WMLAT_enctype:
				if( slim_ss_streq_ss(reader.fValue.s, reader.fValue.len,
					SLIM_TKNAM_WMLVL_multipart_form_data, SLIM_TKLEN_WMLVL_multipart_form_data) ){
					self->fFlag |= SLIM_WMLTRANSIT_FLAG_MULTIPART;
				}
				break;
			case SLIM_TKID_WMLAT_cache_control:
				if( slim_ss_streq_ss(reader.fValue.s, reader.fValue.len,
					SLIM_TKNAM_WMLVL_no_cache, SLIM_TKLEN_WMLVL_no_cache) ){
					self->fFlag |= SLIM_WMLTRANSIT_FLAG_NOCACHE;
				}
				break;
			case SLIM_TKID_WMLAT_accept_charset:
				self->fAcceptCharset = String_NewSS(
					reader.fValue.s, reader.fValue.len);
				break;
			default:
				break;
			}
		}
	}
	TOutlineAttributesReader_End(&reader);
}


void
WMLTransitInfo_Init( TWMLTransitInfo *self )
{
	self->fTrigger = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
	self->fTriggerPix = slim_pix_nil;
	self->fAction = SLIM_WMLTRANSIT_ACTION_UNKNOWN;
	self->fActionPix = slim_pix_nil;
	self->fFlag = SLIM_FLAG_NONE;
	self->fAcceptCharset = slim_nil;
}

void
TWMLTransitInfo_Build( TWMLTransitInfo *self, TWMLPageMaker *maker, slim_pix elempix, slim_int transit_trigger )
{
	WMLTransitInfo_Init( self );

	self->fTrigger = transit_trigger;
	self->fTriggerPix = elempix;

	self->fAction = TWMLPageMaker_FindTransitAction( maker, elempix, &self->fActionPix );

	if( self->fAction == SLIM_WMLTRANSIT_ACTION_GO ){
		readGoAttr( self, maker, self->fActionPix );
	}
}

void
TWMLTransitInfo_Tidy( TWMLTransitInfo *self )
{
	if( self->fAcceptCharset )
		TString_Delete(self->fAcceptCharset);
}


/****************************
 * Handling card transition *
 ****************************/

static slim_int
getSupportedCharset(TString accept_charset )
{
	slim_split_ss ss[2];
	slim_int charset_ID = SLIM_CHARSET_UNKNOWN;

	if( accept_charset == slim_nil ){
		return SLIM_CHARSET_UNKNOWN;
	}

	SLIM_SPLIT_SS_SET( ss[0], TString_Locate(accept_charset),
			   TString_Length(accept_charset) );

	while(slim_spltoken_delim(ss,SLIM_T(" ,"))){
		TCharSetInfo *info;

		info = CharSetInfo_Find(ss[1].s, ss[1].len);

		if( info != slim_nil ){
			charset_ID = info->fBase.fID;
			break;
		}
	}

	TString_Unlocate(accept_charset);
	return charset_ID;
}

struct MakeQueryString_Arg {
	TWMLPageMaker *self;
	TSpecArray *array;
	TPostData postdata;
	slim_int charset_to;
};

static slim_int
Tree_Foreach_MakeQueryData(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;
	struct MakeQueryString_Arg *arg = (struct MakeQueryString_Arg *)in_arg;
	slim_offlen name, value;
	TString name_s, value_s;
	slim_char *contstr;
	slim_int err;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID
	    != SLIM_TKID_WMLEL_postfield )
		return SLIM_TREE_FOREACH_CONTINUE;

	switch( TWMLPageMaker_ExpandVarNode_Elem(
		arg->self, in_pix, &item->uElement, arg->array, arg->charset_to) ){
	case SLIM_E_NOMEM:
		return SLIM_TREE_FOREACH_BREAK;
	case SLIM_E_OK:
	default:
		break;
	}

	if( !TWMLPageMaker_FindAttribute(
		arg->self, &item->uElement, SLIM_TKID_WMLAT_name, &name.off, &name.len)
	    ||
	    !TWMLPageMaker_FindAttribute(
		    arg->self, &item->uElement, SLIM_TKID_WMLAT_value, &value.off, &value.len) )
		return SLIM_TREE_FOREACH_CONTINUE;

	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(arg->self), 0);
	name_s = TWMLPageMaker_ConvertCharsetSS(
		arg->self, contstr + name.off, name.len, arg->charset_to );
	value_s = TWMLPageMaker_ConvertCharsetSS(
		arg->self, contstr + value.off, value.len, arg->charset_to );
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(arg->self));
	err = TPostData_AppendData(arg->postdata, TString_Lock(name_s), TString_Length(name_s), TString_Lock(value_s), TString_Length(value_s));

	TString_Unlock(name_s);
	TString_Unlock(value_s);

	TString_Delete(name_s);
	TString_Delete(value_s);

	if( err == SLIM_E_OK )
		return SLIM_TREE_FOREACH_CONTINUE;

	TPostData_Delete(arg->postdata);
	arg->postdata = slim_nil;
	return SLIM_TREE_FOREACH_BREAK;
}


static TPostData
TWMLPageMaker_MakeQueryData(TWMLPageMaker *self, TWMLTransitInfo *info)
{
	TSpecArray varinfo;
	struct MakeQueryString_Arg arg;
	slim_int encode = (info->fFlag & SLIM_WMLTRANSIT_FLAG_MULTIPART)
		? SLIM_CONTENT_POST_MULTIPART : SLIM_CONTENT_POST_URLENCODED;

	TSpecArray_Initialize(&varinfo, sizeof(TWMLVarInfoItem));

	arg.self = self;
	arg.array = &varinfo;
	arg.postdata = PostData_New(SLIM_POSTDATA_TYPE_ONDEMAND, encode);
	if(!arg.postdata)
		return slim_nil;
		
	arg.charset_to = getSupportedCharset(info->fAcceptCharset);
	if( arg.charset_to == SLIM_CHARSET_UNKNOWN )
		arg.charset_to = TPageOutline_OriginalCharSet(self->fBase.fPageOutline);

	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), info->fActionPix,
		Tree_Foreach_MakeQueryData, (slim_opaque)&arg, slim_nil );

	TSpecArray_Finalize(&varinfo);
	return arg.postdata;
}

struct FindPostfield_Arg {
	TWMLPageMaker *self;
	slim_bool has_postfield;
};

static slim_int
Tree_Foreach_FindValidPostfieldElement(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;
	struct FindPostfield_Arg *arg = (struct FindPostfield_Arg *)in_arg;
	slim_offlen name, value;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID
	    != SLIM_TKID_WMLEL_postfield )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( !TWMLPageMaker_FindAttribute(
		arg->self, &item->uElement, SLIM_TKID_WMLAT_name, &name.off, &name.len)
	    ||
	    !TWMLPageMaker_FindAttribute(
		    arg->self, &item->uElement, SLIM_TKID_WMLAT_value, &value.off, &value.len) )
		return SLIM_TREE_FOREACH_CONTINUE;

	/* valid postfiled was found */
	arg->has_postfield = slim_true;
	return SLIM_TREE_FOREACH_BREAK;
}

static slim_bool
TWMLPageMaker_FindPostfieldElement(TWMLPageMaker *self, TWMLTransitInfo *info)
{
	struct FindPostfield_Arg arg;

	arg.self = self;
	arg.has_postfield = slim_false;

	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), info->fActionPix,
		Tree_Foreach_FindValidPostfieldElement, (slim_opaque)&arg, slim_nil );

	return arg.has_postfield;
}

static void
TWMLPageMaker_WarnLoop(TWMLPageMaker *self)
{
	TBrowserCommand cmd;
	
	TBrowserCommand_Initialize(&cmd);
	cmd.fCommandID = SLIM_BRCOMMAND_NOTIFY_WML_ERROR;
	cmd.fSubType = SLIM_WML_E_LOOP;

	TBrowser_CommandPost(self->fBase.fPane->fClass->fBrowser, &cmd);
}

static slim_bool
TWMLPageMaker_GoToURL(TWMLPageMaker *self, TWMLTransitInfo *info)
{
	TContentRequest req;
	slim_int err, query_len, charset;
	slim_int method;
	slim_int flag;
	TString query = slim_nil;
	TURLString url, referer;
	TPostData postdata;

	if (info->fTrigger == SLIM_WMLTRANSIT_TRIGGER_TIMER ||
		info->fTrigger == SLIM_WMLTRANSIT_TRIGGER_FORWARD ||
		info->fTrigger == SLIM_WMLTRANSIT_TRIGGER_BACKWARD) {
		if (TWMLContext_IsLoop(TWMLPageMaker_WMLContext(self))) {
			TWMLContext_ClearLoopCount(TWMLPageMaker_WMLContext(self));
			TWMLPageMaker_WarnLoop(self);
			return slim_false;
		}
	}

	url = prepareURL(self, info->fActionPix, info->fTrigger, &charset);
	if (url == slim_nil) {
		return slim_false;
	}

	postdata = TWMLPageMaker_MakeQueryData(self, info);
	if (!postdata) {
		return slim_false;
	}
	
	method = (info->fFlag & SLIM_WMLTRANSIT_FLAG_POST) ? SLIM_CONTENT_METHOD_POST : SLIM_CONTENT_METHOD_GET;
	flag = SLIM_CONTENT_BY_USER;
	flag |= (info->fFlag & SLIM_WMLTRANSIT_FLAG_NOCACHE) ? SLIM_CONTENT_CACHE_NOCACHE : SLIM_CONTENT_CACHE_USEDEFAULT;

	if (!(info->fFlag & SLIM_WMLTRANSIT_FLAG_NOREFERER)) {
		referer = TBrowserPane_URL(self->fBase.fPane);
	} else {
		referer = slim_nil;
	}
	err = TContentRequest_I18NInitializeUS(
		&req, TContent_Class(TPageMaker_Pane(self)->fContent), flag, method, referer,
		url, charset, TPageMaker_Pane(self)->fContent);
	TURLString_Delete(url);
	if (err != SLIM_E_OK) {
		if (postdata) {
			TPostData_Delete(postdata);
		}
		return slim_false;
	}

	if (method == SLIM_CONTENT_METHOD_GET) {
		slim_int err;
		slim_vhandle vhdl;
				
		err = TPostData_MakeData(postdata, &vhdl, &query_len);
		if (err == SLIM_E_OK && vhdl) {
			query = String_NewSS(slim_vhandle_lock(vhdl), query_len);
			slim_vhandle_unlock(vhdl);
			slim_vhandle_free(vhdl);
		}
		
		if (query_len > 0 && query && !TString_IsWhite(query)) {
			if (!TBrowserPane_RequestIsFragmentJump(TPageMaker_Pane(self), &req)) {
				TContentRequest_AddQuery(&req, query);
			}
		}
		if (query) {
			TString_Delete(query);
		}
	} else {
		TContentRequest_SetPostData(&req, postdata);
	}

	TBrowserPane_SetLocation(self->fBase.fPane, self->fBase.fPane, &req);
	TContentRequest_Finalize(&req);

	TPostData_Delete(postdata);

	return slim_true;
}

void
TWMLPageMaker_SetExitTriggerPix(TWMLPageMaker *self, slim_pix in_trigger)
{
	self->fSelectedCardInfo.fExitTriggerPix = in_trigger;
}

void
TWMLPageMaker_SetExitTriggerType(TWMLPageMaker *self, slim_int in_type)
{
	self->fSelectedCardInfo.fExitTriggerType = in_type;
	self->fSelectedCardInfo.fLastExitTriggerType = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
}

void
TWMLPageMaker_SetExitTriggerFlag(TWMLPageMaker *self, slim_int in_flag)
{
	self->fSelectedCardInfo.fExitTriggerFlag = in_flag;
}

static slim_bool
TWMLPageMaker_Refresh(TWMLPageMaker *self)
{
	TContentRequest req;
	slim_bool result;
	if(TContentRequest_InitializeByContent(
		&req, SLIM_CONTENT_BY_RELOAD, self->fBase.fNetDoc->fContent)
		!= SLIM_E_OK){
		self->fFlag |= SLIM_WMLMAKER_ERROR_NOMEM;
		return slim_false;
	}
	TContentRequest_SetCacheMode(&req, SLIM_CONTENT_CACHE_CACHEFIRST);
	result = TBrowserPane_SetLocation(self->fBase.fPane, self->fBase.fPane, &req);
	TContentRequest_Finalize(&req);
	return result;
}	

slim_bool
TWMLPageMaker_Transit(TWMLPageMaker *self, TWMLTransitInfo *info )
{
	slim_bool result;
	slim_bool do_submit;
	slim_int flag;

	if( info->fAction == SLIM_WMLTRANSIT_ACTION_UNKNOWN ||
	    info->fTrigger == SLIM_WMLTRANSIT_TRIGGER_UNKNOWN
		|| info->fAction == SLIM_WMLTRANSIT_ACTION_NOOP )
		return slim_false;

	if( info->fTriggerPix == slim_pix_nil )
		SLIM_DP(("trigger pix is nil"));

	if (info->fAction == SLIM_WMLTRANSIT_ACTION_PREV &&
		!TBrowserHistory_CanBackForw(&self->fBase.fPane->fBrowserWindow->fHistory, -1))
		return slim_false;

	/* check the validity of input values only when action target has postfield. */
	do_submit = TWMLPageMaker_FindPostfieldElement(self, info);

	flag = (do_submit) ? SLIM_FLAG_NONE : (SLIM_WMLMAKER_FLAG_IGNORE_VALIDITY | SLIM_WMLMAKER_FLAG_INHIBIT_WARNING);
	if(!TWMLPageMaker_CollectInputValueInCard(self, flag))
		return slim_false;

	TWMLPageMaker_SetExitTriggerPix(self, info->fTriggerPix );
	TWMLPageMaker_SetExitTriggerType(self, info->fTrigger);
	flag = (do_submit) ? SLIM_FLAG_NONE : SLIM_WMLTRANSIT_FLAG_IGNOREVALIDITY;
	TWMLPageMaker_SetExitTriggerFlag(self, flag);

	TWMLPageMaker_SaveTimerInterval(self);

	if (TBrowserWindow_IsInProgress(self->fBase.fPane->fBrowserWindow)) {
		if (info->fTrigger == SLIM_WMLTRANSIT_TRIGGER_FORWARD || info->fTrigger == SLIM_WMLTRANSIT_TRIGGER_BACKWARD)
			TBrowserPane_Abort(self->fBase.fPane, SLIM_PANE_ABORT_PAGEMAKE);
		else /* I think this 'else' is unnessary because already trigger is ..forward or ..backward ?? */
			TBrowserPane_Abort(self->fBase.fPane, SLIM_PANE_ABORT_PAGEMAKE|SLIM_PANE_ABORT_CONTENT);
	}

	switch( info->fAction ){
	case SLIM_WMLTRANSIT_ACTION_GO:
		result = TWMLPageMaker_GoToURL( self, info );
		break;
	case SLIM_WMLTRANSIT_ACTION_PREV:
		result = TBrowserHistory_QueryBackForw(
			&self->fBase.fPane->fBrowserWindow->fHistory, -1, SLIM_BRWCMD_HISTORY_BACKFORW_BY_USER);
		break;
	case SLIM_WMLTRANSIT_ACTION_REFRESH:
		result = TWMLPageMaker_Refresh(self);
		break;
	default:
		return slim_false;
	}

	if(!result)
		return slim_false;
	TWMLPageMaker_WMLContext(self)->fLastTrigger = info->fTrigger;
	TWMLPageMaker_WMLContext(self)->fLastAction = info->fAction;
	return slim_true;
}



/*********************
 * card entry action *
 *********************/


static slim_bool
TWMLPageMaker_CheckNewContext( TWMLPageMaker *self )
{
	slim_int off,len;
	slim_bool ret;
	slim_char *s;

	if(TWMLPageMaker_LastAction(self) == SLIM_WMLTRANSIT_ACTION_UNKNOWN )
		return slim_true;
	if(TWMLPageMaker_LastAction(self) != SLIM_WMLTRANSIT_ACTION_GO )
		return slim_false;

	if(!TWMLPageMaker_FindAttribute2(
		self, self->fSelectedCard, SLIM_TKID_WMLAT_newcontext, &off, &len )
		){
		return slim_false;
	}

	s = TPageOutline_LocateContentString(self->fBase.fPageOutline, off );
	ret = slim_ss_streq_ss(s, len, SLIM_TKNAM_WMLVL_true, SLIM_TKLEN_WMLVL_true);
	TPageOutline_UnlocateContentString(self->fBase.fPageOutline );

	return ret;
}

typedef struct TPaneLocalParam_WMLVarTable_ TPaneLocalParam_WMLVarTable;
struct TPaneLocalParam_WMLVarTable_ {
	TPaneLocalParam fBase;
	TWMLVarTable *fVarTable;
};

static void
TPaneLocalParam_WMLVarTable_Tidy(TBRLocalParam *base)
{
	TPaneLocalParam_WMLVarTable *self = (TPaneLocalParam_WMLVarTable *)base;
	TWMLVarTable_Disuse(self->fVarTable);
}

static slim_bool
TPaneLocalParam_WMLVarTable_Duplicate(TPaneLocalParam *base, TPaneLocalParam *in_new_param)
{
	TPaneLocalParam_WMLVarTable *self = (TPaneLocalParam_WMLVarTable *)base;
	TPaneLocalParam_WMLVarTable *new_param = (TPaneLocalParam_WMLVarTable *)in_new_param;
	
	*new_param = *self;
	TWMLVarTable_Use(self->fVarTable);
	return slim_true;
}

static slim_bool
TWMLPageMaker_SetCurrentVarTable(TWMLPageMaker *self, slim_bool in_new_ctx)
{
	slim_pix pix;
	TBrowserPane *pane = TPageMaker_Pane(self);
	TWMLContext *ctx = TWMLPageMaker_WMLContext(self);
	TPaneLocalParam_WMLVarTable *param, new_param;

	pix = TBrowserPane_FindLocalParam(pane, SLIM_PANELCPRM_WMLVARTABLE);
	if(pix){
		param = (TPaneLocalParam_WMLVarTable *)TBrowser_LockLocalParam(TBrowserPane_Browser(pane), pix);
		if(in_new_ctx){
			TWMLVarTable_Disuse(param->fVarTable);
			param->fVarTable = TWMLContext_CurrentVarTable(ctx);
			TWMLVarTable_Use(param->fVarTable);
		}else if(param->fVarTable != TWMLContext_CurrentVarTable(ctx)){
			/* must be history navigation: restore vartable */
			TWMLContext_SetCurrentVarTable(ctx, param->fVarTable);
		}
		TBrowser_UnlockLocalParam(TBrowserPane_Browser(pane), pix);
		return slim_true;
	}

	if(!TPaneLocalParam_Init(&new_param.fBase, SLIM_PANELCPRM_WMLVARTABLE, TPaneLocalParam_WMLVarTable_Tidy,
				 sizeof(new_param), TPaneLocalParam_WMLVarTable_Duplicate)){
		return slim_false;
	}
	TPaneLocalParam_UseHistory(&new_param.fBase);
	new_param.fVarTable = TWMLContext_CurrentVarTable(ctx);
	TWMLVarTable_Use(new_param.fVarTable);
	pix = TBrowserPane_AppendLocalParam(pane, &new_param.fBase);
	if(!pix){
		TBRLocalParam_Tidy((TBRLocalParam *)&new_param);
		return slim_false;
	}
	return slim_true;
}

slim_int
TWMLPageMaker_EnterCard(TWMLPageMaker *self)
{
	slim_pix templ_pix;
	slim_bool new_context;
	templ_pix = TWMLPageMaker_TemplatePix(self);

	switch (TWMLPageMaker_LastAction(self)) {
	case SLIM_WMLTRANSIT_ACTION_GO:
		new_context = TWMLPageMaker_CheckNewContext(self);
		break;
	case SLIM_WMLTRANSIT_ACTION_PREV:
		new_context = slim_false;
		break;
	case SLIM_WMLTRANSIT_ACTION_REFRESH:
	case SLIM_WMLTRANSIT_ACTION_RENOVATE:
		new_context = slim_false;
		break;
	case SLIM_WMLTRANSIT_ACTION_BACKBYERROR:
	case SLIM_WMLTRANSIT_ACTION_FORW:
		TWMLContext_ClearPendingVar(TWMLPageMaker_WMLContext(self));
		new_context = slim_false;
		break;
	case SLIM_WMLTRANSIT_ACTION_UNKNOWN:
	default:
		/* may be requested by TBrowser_SetLocation */
		TWMLContext_ClearPendingVar(TWMLPageMaker_WMLContext(self));
		new_context = slim_true;
		break;
	}

	TWMLContext_MergePendingVar(TWMLPageMaker_WMLContext(self));

	if (new_context) {
		if (!TWMLContext_NewContext(TWMLPageMaker_WMLContext(self))) {
			self->fFlag |= SLIM_WMLMAKER_ERROR_NOMEM;
			return SLIM_POLL_ERROR;
		}
	}

	if (!TWMLPageMaker_SetCurrentVarTable(self, new_context)) {
		self->fFlag |= SLIM_WMLMAKER_ERROR_NOMEM;
		return SLIM_POLL_ERROR;
	}
	
	if (new_context) {
		TWMLPageMaker_SetVariableByTimerElement(self);
	}
	
	if (templ_pix) {
		switch (TWMLPageMaker_ExpandVarNodeInChildren(self, templ_pix)) {
		case SLIM_E_NOMEM:
			self->fFlag |= SLIM_WMLMAKER_ERROR_NOMEM;
			return SLIM_POLL_ERROR;
		case SLIM_E_INVAL:
		case SLIM_E_OK:
		default:
			break;
		}
	}
	switch (TWMLPageMaker_ExpandVarNodeInChildren(self, self->fSelectedCard)) {
	case SLIM_E_NOMEM:
		self->fFlag |= SLIM_WMLMAKER_ERROR_NOMEM;
		return SLIM_POLL_ERROR;
	case SLIM_E_INVAL:
	case SLIM_E_OK:
	default:
		break;
	}

	if (TWMLPageMaker_OnEnterEvent(self)) {
		/* omit rest of pmaker process */
		self->fFlag |= SLIM_POLL_DONEBIT;
	} else {
		self->fFlag &= ~SLIM_POLL_DONEBIT;
	}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	if (!WMLScript_IsKilled()) {
		WMLScript_Notify_WMLPageMaker_EnterCard(self);
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

	self->fFlag |= SLIM_WMLMAKER_READY_CARD;
	return SLIM_POLL_DONE;
}


/********************
 * card exit action *
 ********************/
slim_bool
TWMLPageMaker_CanExitCard(TWMLPageMaker *self)
{
	slim_bool ok;
	slim_int flag;

	if (self->fFlag & SLIM_WMLMAKER_ERRORMASK) {
		return slim_true;
	}

	switch (self->fSelectedCardInfo.fExitTriggerType) {
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	case SLIM_WMLTRANSIT_TRIGGER_SCRIPT:
		return slim_true;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_WMLTRANSIT_TRIGGER_ANCHOR:
	case SLIM_WMLTRANSIT_TRIGGER_PICK:
	case SLIM_WMLTRANSIT_TRIGGER_DO:
		flag = SLIM_FLAG_NONE;
		if (self->fSelectedCardInfo.fExitTriggerFlag & SLIM_WMLTRANSIT_FLAG_IGNOREVALIDITY) {
			flag |= (SLIM_WMLMAKER_FLAG_IGNORE_VALIDITY | SLIM_WMLMAKER_FLAG_INHIBIT_WARNING);
		}
		ok = TWMLPageMaker_CollectInputValueInCard(self, flag);
		break;
	case SLIM_WMLTRANSIT_TRIGGER_TIMER:
	case SLIM_WMLTRANSIT_TRIGGER_FORWARD:
	case SLIM_WMLTRANSIT_TRIGGER_BACKWARD:
		TWMLContext_AddLoopCount(TWMLPageMaker_WMLContext(self));
		/* fall through */
	default:
		ok = slim_true;
		break;
	}
	self->fSelectedCardInfo.fLastExitTriggerType = self->fSelectedCardInfo.fExitTriggerType;
	self->fSelectedCardInfo.fExitTriggerType = SLIM_WMLTRANSIT_TRIGGER_UNKNOWN;
	if (ok) {
		self->fFlag |= SLIM_WMLMAKER_NEED_EXITCARD;
	}

	return ok;
}

slim_bool
TWMLPageMaker_ExitCard(TWMLPageMaker *self, slim_int in_reason)
{
	if (self->fFlag & SLIM_WMLMAKER_ERRORMASK) {
		goto exit;
	}

	switch (self->fSelectedCardInfo.fLastExitTriggerType) {
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	case SLIM_WMLTRANSIT_TRIGGER_SCRIPT:
		break;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	case SLIM_WMLTRANSIT_TRIGGER_TIMER:
		TWMLPageMaker_CollectInputValueInCard(self, SLIM_WMLMAKER_FLAG_INHIBIT_WARNING);
		if (in_reason == SLIM_PANE_TIDY_RENOVATE) {
			if (!(self->fFlag & SLIM_WMLMAKER_NEED_EXITCARD)) {
				TWMLContext_Renovate(TWMLPageMaker_WMLContext(self));	/* renovate API is called */
			}
			/* else, re-pagemaking by inter-card transition */
		} else {
			TWMLContext_ClearLoopCount(TWMLPageMaker_WMLContext(self));
		}
		break;
	case SLIM_WMLTRANSIT_TRIGGER_ANCHOR:
	case SLIM_WMLTRANSIT_TRIGGER_PICK:
	case SLIM_WMLTRANSIT_TRIGGER_DO:
	case SLIM_WMLTRANSIT_TRIGGER_UNKNOWN:
		TWMLPageMaker_CollectInputValueInCard(self, SLIM_WMLMAKER_FLAG_INHIBIT_WARNING);
		if (in_reason == SLIM_PANE_TIDY_RENOVATE) {
			if (!(self->fFlag & SLIM_WMLMAKER_NEED_EXITCARD)) {
				TWMLContext_Renovate(TWMLPageMaker_WMLContext(self));	/* renovate API is called */
			}
			/* else, re-pagemaking by inter-card transition */
		}
		TWMLContext_ClearLoopCount(TWMLPageMaker_WMLContext(self));
		break;
	case SLIM_WMLTRANSIT_TRIGGER_FORWARD:
	case SLIM_WMLTRANSIT_TRIGGER_BACKWARD:
	default:
		break;
	}
	TWMLPageMaker_RemoveTimer(self);

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	if (self->fSelectedCardInfo.fExitTriggerType == SLIM_WMLTRANSIT_TRIGGER_SCRIPT) {
		/*
		 * If TWMLScript triggers to exit card,
		 * TWMLPageMaker_SetVariableByNode is not called.
		 * Because TWMLPageMaker_SetVariableByNode is already executed in TWMLScript_SetAndMergePendingVar.
		 */
		SLIM_DP(("TWMLPageMaker_ExitCard: triggered by WMLScript."));
	} else {
		TWMLPageMaker_SetVariableByNode(self, self->fSelectedCardInfo.fExitTriggerPix);
	}
#else /* !SLIM_CONFIG_USE_WMLSCRIPT */
	TWMLPageMaker_SetVariableByNode(self, self->fSelectedCardInfo.fExitTriggerPix);
#endif /* !SLIM_CONFIG_USE_WMLSCRIPT */
	TWMLPageMaker_SetExitTriggerPix(self, slim_pix_nil);
	TWMLPageMaker_SetExitTriggerType(self, SLIM_WMLTRANSIT_TRIGGER_UNKNOWN);
	TWMLPageMaker_SetExitTriggerFlag(self, SLIM_FLAG_NONE);

	if (self->fFlag & SLIM_WMLMAKER_READY_CARD) {
		TWMLPageMaker_ClearDoButton(self);
	}

	self->fFlag &= ~SLIM_WMLMAKER_READY_CARD;

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	if (!WMLScript_IsKilled()) {
		WMLScript_Notify_WMLPageMaker_ExitCard(self);
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
exit:
	self->fFlag &= ~SLIM_WMLMAKER_NEED_EXITCARD;

	return slim_true;
}

#endif /* SLIM_CONFIG_USE_WML */
