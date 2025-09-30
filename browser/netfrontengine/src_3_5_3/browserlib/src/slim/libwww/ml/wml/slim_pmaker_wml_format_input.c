/*
	slim_pmaker_wml_format.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

#define SLIM_WMLINPUT_GETDEFVAL_INPUTVALUE	0
#define SLIM_WMLINPUT_GETDEFVAL_SELECTVALUE	1
#define SLIM_WMLINPUT_GETDEFVAL_SELECTIVALUE	2

static slim_bool
TWMLPageMaker_NewOrChainPageInput(TWMLPageMaker *self, TWMLBoxItem *in_item, TPageInputInfo *in_info)
{
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_bool recall;

	in_info->fNextPageInputPix = slim_pix_nil;	/* Ugh!: re-pagemake */

	if (in_item->uElement.fDepotPix == slim_pix_nil) {
		in_item->uElement.fDepotPix = TPageDepot_NewPageInput(depot, in_info);
		if (in_item->uElement.fDepotPix == slim_pix_nil)
			return slim_false;
		recall = slim_true;
	} else {
		TPageDepot_UpdatePageInput(depot, in_item->uElement.fDepotPix, in_info);
		recall = slim_false;
	}
	TPageDepot_ChainPageInput(depot, in_item->uElement.fDepotPix, in_info, recall);
	return slim_true;
}

static slim_bool
TWMLPageMaker_GetDefaultValue(
	TWMLPageMaker *self, slim_pix in_pix, slim_int in_type,
	TString out_current_value, TString out_default_value)
{
	slim_offlen name,val;
	slim_char *contstr;
	slim_int nameID, valID;
	TString c_val_s = slim_nil;

	if( in_type == SLIM_WMLINPUT_GETDEFVAL_SELECTIVALUE){
		nameID = SLIM_TKID_WMLAT_iname;
		valID = SLIM_TKID_WMLAT_ivalue;
	}
	else{
		nameID = SLIM_TKID_WMLAT_name;
		valID = SLIM_TKID_WMLAT_value;
	}

	name.len = val.len = 0;

	TWMLPageMaker_FindAttribute2(
		self, in_pix, nameID, &name.off, &name.len );

	TWMLPageMaker_FindAttribute2(
		self, in_pix, valID, &val.off, &val.len );

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0 );
	if( name.len > 0 ){
		c_val_s = TWMLPageMaker_GetVar(self, contstr + name.off, name.len);
	}

	if( out_default_value ){
		TString_SetSS(out_default_value, contstr + val.off, val.len);
	}
		
	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	if(out_current_value){
		if(c_val_s)
			TString_SetTS(out_current_value, c_val_s);
		else
			TString_SetSS(out_current_value, slim_nil, 0);
	}

	if(c_val_s) TString_Delete(c_val_s);

	return slim_true;
}

slim_bool
TWMLPageMaker_OpenInput(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item,TElementStyle *in_style )
{
#define DEFAULT_INPUT_WIDTH 10

	slim_int min_len = 0;
	slim_pix evt_pix, listener_pix;
	TString c_val, d_val, value;
	slim_bool ok, started;
	slim_offlen format;
	TOutlineAttributesReader reader;
	TPageInputValue input_value;
	TPageInputInfo input_info;

	format.len = 0;
	TWMLPageMaker_FindAttribute(
		self, &item->uElement, SLIM_TKID_WMLAT_format, &format.off, &format.len);
		
	TPageInputInfo_Initialize(&input_info, pix, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self)));
	input_info.fInputRequired = !TWMLPageMaker_IsEmptyOK(self, pix);	/* input required == !emptyok */
	input_info.fInputRestrictionArgs.s = SLIM_T("*M");
	input_info.fInputRestrictionArgs.len = 2;

	started = TOutlineAttributesReader_Start(&reader, self->fBase.fPageOutline, item->uElement.fBase.fAttrPix);
	while(TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)){
		switch(TOutlineNameID_ToWMLAttrInfo(reader.fNameID)->fBase.fID){
		case SLIM_TKID_WMLAT_size:
			input_info.fSize = slim_ss_atoi(
				reader.fValue.s, reader.fValue.len, slim_nil, slim_nil);
			break;
		case SLIM_TKID_WMLAT_maxlength:
			input_info.fMaxLength = SLIM_MAX(
				slim_ss_atoi(reader.fValue.s, reader.fValue.len, slim_nil, slim_nil),
				slim_www_minimum_input_len(reader.fContentString + format.off, format.len));
			break;
		case SLIM_TKID_WMLAT_type:
			if(slim_ss_streq_ss(reader.fValue.s, reader.fValue.len,
				SLIM_TKNAM_WMLVL_password, SLIM_TKLEN_WMLVL_password))
				input_info.fInputType = SLIM_PAGEINPUT_PASSWORD;
			else
				input_info.fInputType = SLIM_PAGEINPUT_TEXT;
			break;
		case SLIM_TKID_WMLAT_accesskey:
			input_info.fAccessKey = reader.fValue.s[0];
			break;
		case SLIM_TKID_WMLAT_tabindex:
			input_info.fTabIndex = slim_ss_atoi(reader.fValue.s, reader.fValue.len, slim_nil, slim_nil);
			break;
		case SLIM_TKID_WMLAT_format:
			input_info.fInputRestrictionArgs.s = reader.fValue.s;
			input_info.fInputRestrictionArgs.len = reader.fValue.len;
			min_len = slim_www_minimum_input_len(reader.fValue.s, reader.fValue.len);
			break;
		case SLIM_TKID_WMLAT_name:
			input_info.fName.s = reader.fValue.s;
			input_info.fName.len = reader.fValue.len;
			break;
		}
	}

	if(min_len < 0){ /* invalid input format */
		input_info.fInputRestrictionArgs.s = slim_nil;
		input_info.fInputRestrictionArgs.len = 0;
	}

	if( input_info.fSize < 1){
		input_info.fSize = DEFAULT_INPUT_WIDTH;
	}

	if(input_info.fMaxLength >= 0 && (min_len > input_info.fMaxLength)){
		/* to avoid infinite invalid input error */
		input_info.fMaxLength = min_len;
	}

	ok = TWMLPageMaker_NewOrChainPageInput(self, item, &input_info);
	if (ok) {
		ok = TPageEditor_AppendInputElement(self->fBase.fPageEditor,
			TWMLPageMaker_GetParentEditorPix(self, pix), &self->fBase.fBeforeThis, in_style,
			&input_info, item->uElement.fDepotPix, &item->uElement.fBase.fEditorElement);
	}

	if(started)
		TOutlineAttributesReader_End(&reader);

	if (!ok)
		return slim_false;
	
	c_val = String_NewSS(slim_nil,0);
	d_val = String_NewSS(slim_nil,0);
	value = slim_nil;

	if(!c_val || !d_val){
		if(c_val) TString_Delete(c_val);
		if(d_val) TString_Delete(d_val);
		return slim_false;
	}
	if(TWMLPageMaker_GetDefaultValue(self, pix, SLIM_WMLINPUT_GETDEFVAL_INPUTVALUE, c_val, d_val) ){
		if(TString_Length(c_val) > 0 && TWMLPageMaker_ValidateInputValue(self, pix, c_val) == SLIM_WML_E_OK){
			slim_int lastAction = TWMLPageMaker_LastAction(self);
			if ((lastAction == SLIM_WMLTRANSIT_ACTION_PREV ||lastAction == SLIM_WMLTRANSIT_ACTION_FORW) &&
				input_info.fInputType == SLIM_PAGEINPUT_PASSWORD) {
				if (TString_Length(d_val) > 0 && TWMLPageMaker_ValidateInputValue(self, pix, d_val) == SLIM_WML_E_OK) {
					value = d_val;
					TString_Delete(c_val);					
				} else {
					value = String_NewSS(SLIM_T(""), 0);
					TString_Delete(c_val);
					TString_Delete(d_val);
				}
			} else {
				value = c_val;
				TString_Delete(d_val);
			}
		}else if(TString_Length(d_val) > 0 && TWMLPageMaker_ValidateInputValue(self, pix, d_val) == SLIM_WML_E_OK){
			value = d_val;
			TString_Delete(c_val);
		}
	}
	if(value){
		TPageInputValue_Tidy(&input_value, slim_true);
		input_value.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
		input_value.u.fText.fText = value;
		TPageDepot_SetInputValue(
			&self->fBase.fPane->fPageDepot, item->uElement.fDepotPix, &input_value);
		TPageInputValue_Tidy(&input_value, slim_false);
		TPageDepot_RememberInputValue(TPageMaker_PageDepot(self), item->uElement.fDepotPix);
	}else{
		TString_Delete(c_val);
		TString_Delete(d_val);
	}

	evt_pix = TPageEditor_ElementEventTarget(self->fBase.fPageEditor, item->uElement.fBase.fEditorElement, pix);
	if(!evt_pix)
		return slim_false;
	/* forcus/blur */
	listener_pix = TPageDepot_NewObserveStateListener(TPageMaker_PageDepot(self),
													  SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR,
													  slim_pix_nil);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_AppendEventListener(TPageMaker_PageDepot(self), evt_pix, listener_pix);
	
	return slim_true;
}


/*
 * TWMLOptionInfo
 */
enum {
	SLIM_WMLOPTIONINFO_TYPE_OPTION,
	SLIM_WMLOPTIONINFO_TYPE_OPTGROUP
};
	
typedef struct {
	slim_int fGroupDepth; /* depth of optgroup */
	slim_pix fPix;
	TString fCDATA;
}TWMLOptionInfo;

typedef struct {
	slim_pix fPix;
	TIntArray fIndices; /* starts from 0 */
	slim_int fMaxStrlen;
}TWMLOptgroupInfo;

static void
TWMLOptionInfo_Init( TWMLOptionInfo *self, slim_int in_depth,  slim_pix in_pix )
{
	self->fGroupDepth = in_depth;
	self->fPix = in_pix;
	self->fCDATA = slim_nil;
}

static void
TWMLOptionInfo_Tidy(TWMLOptionInfo *self)
{
	if( self->fCDATA )
		TString_Delete(self->fCDATA);
}

static void
WMLOptionInfo_TidyArray(TSpecArray *in_array)
{
	TArrayVisit visit;
	slim_int i;
	
	TSpecArray_BeginVisit( in_array, 0, &visit );
	for( i=0; i<TSpecArray_Length(in_array); i++){
		TWMLOptionInfo *info;
		
		info = TSpecArray_VisitAt(in_array, i, &visit);
		TWMLOptionInfo_Tidy(info);
	}
	TSpecArray_EndVisit(in_array, &visit);
}

static slim_int
TWMLOptgroupInfo_Init(TWMLOptgroupInfo *self, slim_pix in_pix)
{
	if (!TIntArray_Initialize(&self->fIndices)) {
		return SLIM_E_NOMEM;
	}
	self->fPix = in_pix;
	self->fMaxStrlen = 0;
	return SLIM_E_OK;
}

static void
TWMLOptgroupInfo_Tidy(TWMLOptgroupInfo *self)
{
	TIntArray_Finalize(&self->fIndices);
}

static void
WMLOptgroupInfo_TidyArray(TSpecArray *in_array)
{
	TArrayVisit visit;
	slim_int i;
	
	TSpecArray_BeginVisit( in_array, 0, &visit );
	for( i=0; i<TSpecArray_Length(in_array); i++){
		TWMLOptgroupInfo *info;
		
		info = TSpecArray_VisitAt(in_array, i, &visit);
		TWMLOptgroupInfo_Tidy(info);
	}
	TSpecArray_EndVisit(in_array, &visit);
}

/*
 * Select/Option/Optgroup
 */


/*
 * Collect OptionInfo
 */

struct CollectOptions_Arg {
	TWMLPageMaker *fMaker;
	slim_pix fStartNode;
	TSpecArray *fOption;
	slim_int fCurrentDepth; /* of optgroup */
	TSpecArray *fOptgroup;
	slim_int fMaxStrlen; /* of select */
	slim_int fMaxStrlenOfAll;
	slim_char *fContStr;
	TPtrArray *fOnPickOption;
};


static slim_bool
TWMLOptionInfo_AppendCDATA(TWMLOptionInfo *self, TWMLPageMaker *in_maker, slim_pix in_pix, TWMLBoxItem_Text *in_item, slim_char *in_str)
{
	TStringFormatCookie format;
	if( self->fPix != TPageOutline_ParentItem(TWMLPageMaker_Outline(in_maker), in_pix)){
		SLIM_DP(("text is not in an option"));
		return slim_false;
	}

	if(!self->fCDATA)
		self->fCDATA = String_NewSS(slim_nil, 0);

	TString_StartFormat(self->fCDATA, &format);
	TString_FormatSS(
		self->fCDATA, &format, in_str + in_item->fBase.fOffset,
		in_item->fBase.fLength );
	TString_EndFormat(self->fCDATA, &format);
	
	return slim_true;
}

static slim_bool
TWMLPageMaker_OptionHasOnPick(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, slim_char *in_contstr)
{
	slim_offlen url, type;
	slim_pix onev;

	if(TWMLPageMaker_FindAttribute(
		self, &in_item->uElement, SLIM_TKID_WMLAT_onpick, &url.off, &url.len )
	   && url.len > 0)
		return slim_true;

	if( TWMLPageMaker_FindChildByID(
		self, in_pix, SLIM_TKID_WMLEL_onevent, &onev)){
		if(!TWMLPageMaker_FindAttribute2(
			self, onev, SLIM_TKID_WMLAT_type, &type.off, &type.len))
			return slim_false;

		return slim_ss_streq_ss(in_contstr + type.off, type.len,
			SLIM_TKNAM_WMLVL_onpick, SLIM_TKLEN_WMLVL_onpick);
	}

	return slim_false;
}

static slim_int
Tree_Foreach_CollectOptions(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct CollectOptions_Arg *arg = (struct CollectOptions_Arg *)in_arg;
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;

	switch(item->uObject.fType->fID){
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	{
		slim_bool result = slim_true;
		TWMLOptionInfo *last;
		TWMLOptgroupInfo *lastoptgroup;

		last = TSpecArray_LockLastItem(arg->fOption);
		if(last){
			result = TWMLOptionInfo_AppendCDATA(
				last, arg->fMaker, in_pix, &item->uText, arg->fContStr);
			if(!result){
				lastoptgroup = TSpecArray_LockLastItem(arg->fOptgroup);
				if(lastoptgroup){
					if(lastoptgroup->fPix == TPageOutline_ParentItem(TWMLPageMaker_Outline(arg->fMaker), in_pix)){
						TSpecArray_UnlockLastItem(arg->fOptgroup);
						TSpecArray_UnlockLastItem(arg->fOption);
						return SLIM_TREE_FOREACH_CONTINUE;
					}
				}
				TSpecArray_UnlockLastItem(arg->fOptgroup);
			}
			arg->fMaxStrlen = SLIM_MAX(
				arg->fMaxStrlen, TString_Length(last->fCDATA));
			arg->fMaxStrlenOfAll = SLIM_MAX(
				arg->fMaxStrlenOfAll, arg->fMaxStrlen);
		}
		TSpecArray_UnlockLastItem(arg->fOption);

		if(!result)
			return SLIM_TREE_FOREACH_BREAK;
		
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	default:
		SLIM_DP(("unexpected node"));
		return SLIM_TREE_FOREACH_BREAK;
	}

	switch(TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID){
	case SLIM_TKID_WMLEL_option:
	case SLIM_TKID_WMLEL_radioopt:
	{
		TWMLOptionInfo optinfo;
		TWMLOptionInfo_Init(
			&optinfo, arg->fCurrentDepth, in_pix);

		if(optinfo.fGroupDepth > 0){
			TWMLOptgroupInfo *optgrp_info;
			optgrp_info = TSpecArray_LockItem(arg->fOptgroup, optinfo.fGroupDepth - 1);
			TIntArray_Append(&optgrp_info->fIndices, TSpecArray_Length(arg->fOption) - 1);
			TSpecArray_UnlockItem(arg->fOptgroup, optinfo.fGroupDepth - 1);
		}

		TSpecArray_Append(arg->fOption, &optinfo);

		if(TWMLPageMaker_OptionHasOnPick(
			arg->fMaker, in_pix, item, arg->fContStr) ){
			TPtrArray_Append(arg->fOnPickOption, in_pix);
		}
		return SLIM_TREE_FOREACH_CONTINUE;
	}
	case SLIM_TKID_WMLEL_optgroup:
	{
		slim_pix err_pix = slim_pix_nil;
		TWMLOptgroupInfo optgrp_info;
		TWMLOptgroupInfo *oginfo;
		slim_pix save_startnode;
		slim_int save_maxstrlen;

		if( in_pix == arg->fStartNode )
			return SLIM_TREE_FOREACH_CONTINUE;

		switch (TWMLOptgroupInfo_Init(&optgrp_info, in_pix)) {
		case SLIM_E_NOMEM:
			return SLIM_TREE_FOREACH_BREAK;
		case SLIM_E_OK:
		default:
			break;
		}
		TSpecArray_Append(arg->fOptgroup, &optgrp_info);
		arg->fCurrentDepth++;

		save_startnode = arg->fStartNode;
		save_maxstrlen = arg->fMaxStrlen;

		arg->fStartNode = in_pix;
		arg->fMaxStrlen = 0;

		TPageOutline_Foreach1(
			TWMLPageMaker_Outline(arg->fMaker), in_pix,
			Tree_Foreach_CollectOptions, (slim_opaque)arg,
			&err_pix);

		if(err_pix){
			return SLIM_TREE_FOREACH_BREAK;
		}


		oginfo = TSpecArray_LocateItem(arg->fOptgroup, arg->fCurrentDepth - 1);
		oginfo->fMaxStrlen = arg->fMaxStrlen;
		TSpecArray_UnlocateItem(arg->fOptgroup, arg->fCurrentDepth - 1);
		arg->fMaxStrlen = save_maxstrlen;
		arg->fStartNode = save_startnode;

		arg->fCurrentDepth--;

		return SLIM_TREE_FOREACH_SKIP;
	}
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_radiosel:
		return SLIM_TREE_FOREACH_CONTINUE;
	default:
		return SLIM_TREE_FOREACH_SKIP;
	}

}



static slim_bool
TWMLPageMaker_PrepareOptionInfo(
	TWMLPageMaker *self, slim_pix in_select_pix, TSpecArray *out_option,
	TSpecArray *out_optgroup, TPtrArray *out_onpick, slim_int *out_max_len)
{
	struct CollectOptions_Arg arg;
	slim_pix err_pix = slim_pix_nil;

	if(!out_option || !out_optgroup || !out_onpick){
		SLIM_DP(("array is nil"));
		return slim_false;
	}
		

	arg.fMaker = self;
	arg.fStartNode = in_select_pix;
	arg.fMaxStrlen = 0;
	arg.fMaxStrlenOfAll = 0;
	arg.fOption = out_option;
	arg.fCurrentDepth = 0;
	arg.fOptgroup = out_optgroup;
	arg.fContStr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0 );
	arg.fOnPickOption = out_onpick;

	TPageOutline_Foreach1(
		self->fBase.fPageOutline,	in_select_pix,
		Tree_Foreach_CollectOptions, (slim_opaque)&arg, &err_pix );

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	if( out_max_len )
		*out_max_len = arg.fMaxStrlenOfAll;

	return (err_pix == slim_pix_nil);
}

#if 0

static slim_bool
TWMLPageMaker_OpenOptgroup(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item )
{
	TElementStyle style;
	TPageInputInfo input_info;

	TWMLPageMaker_PrepareElementStyle(self, pix, item, &style);
	TPageInputInfo_Init(&input_info);

	input_info.fInputType = SLIM_PAGEINPUT_SELECT;
	input_info.fName.s = SLIM_T("optgroup");
	input_info.fName.len = 8;

	item->uElement.fBase.fEditorElement =
		TPageEditor_AppendOptGroupElement(self->fBase.fPageEditor,
						  TWMLPageMaker_GetParentEditorPix(self,pix),
						  &style,
						  &input_info);

	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	return ( item->uElement.fBase.fEditorElement != slim_pix_nil );
}

#endif

/*
 * Append Option Element
 */

static slim_bool
TWMLPageMaker_OpenOption(
	TWMLPageMaker *self, slim_pix in_select_pix, TWMLOptionInfo *in_optinfo,
	slim_char *in_contstr )
{
	TWMLBoxItem *item;
	TPageDepot *depot;
	TPageInput_Select *page_select;
	TPageInputInfo input_info;
	TElementStyle style;
	slim_offlen val;
	slim_pix select_element_pix;
	slim_bool result;

	depot = self->fBase.fPageEditor->fPageDepot;

	/* add editor element */
	item = TPageOutline_LockItem(self->fBase.fPageOutline, in_optinfo->fPix);
	TWMLPageMaker_PrepareElementStyle(self, in_optinfo->fPix, item, &style);
	result = TPageEditor_AppendOptionElement(self->fBase.fPageEditor,
		TWMLPageMaker_GetEditorPix(self, in_select_pix), &self->fBase.fBeforeThis,
		&style, &item->uElement.fBase.fEditorElement);
	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);
	TPageOutline_UnlockItem(self->fBase.fPageOutline, in_optinfo->fPix);
	if (!result)
		return slim_false;
	
	/* build new pageinput */
	TPageInputInfo_Initialize(&input_info, in_select_pix, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self)));

	input_info.fInputType = SLIM_PAGEINPUT_OPTION;
	input_info.fDefaultSelected = slim_false;
	input_info.fSelectPix = TWMLPageMaker_GetDepotPix( self, in_select_pix );
	if (input_info.fSelectPix == slim_pix_nil)
		return slim_false;
	page_select = TPageDepot_LocateItem(depot, input_info.fSelectPix);
	input_info.fFormPix = page_select->fFormPix;
	TPageDepot_UnlocateItem(depot, input_info.fSelectPix);
	input_info.fNextPageInputPix = slim_pix_nil;	/* Ugh!: re-pagemake */
	val.len = 0;
	if (TWMLPageMaker_FindAttribute2(self,in_optinfo->fPix,SLIM_TKID_WMLAT_value, &val.off, &val.len)) {
		input_info.fDefaultValue.s = in_contstr + val.off;
		input_info.fDefaultValue.len = val.len;
	}
	if (in_optinfo->fCDATA) {
		input_info.fCDATA.s = TString_Lock(in_optinfo->fCDATA);
		input_info.fCDATA.len = TString_Length(in_optinfo->fCDATA);
	}

	item = TPageOutline_LockItem(self->fBase.fPageOutline, in_select_pix);
	select_element_pix = item->uElement.fBase.fEditorElement;
	TPageOutline_UnlockItem(self->fBase.fPageOutline, in_select_pix);

	item = TPageOutline_LockItem(self->fBase.fPageOutline, in_optinfo->fPix);
	if (item->uElement.fDepotPix == slim_pix_nil) {
		item->uElement.fDepotPix = TPageDepot_NewPageOption(depot, &input_info);
	}

	if (item->uElement.fDepotPix != slim_pix_nil) {
		TPageEditor_AppendOptionInfo(TPageMaker_PageEditor(self), &input_info, select_element_pix,
			item->uElement.fBase.fEditorElement, item->uElement.fDepotPix, slim_false);
		result = slim_true;
	} else {
		result = slim_false;
	}
	TPageOutline_UnlockItem(self->fBase.fPageOutline, in_optinfo->fPix);

	if (in_optinfo->fCDATA)
		TString_Unlock(in_optinfo->fCDATA);

	if (!result)
		return slim_false;

	return slim_true;
}


static slim_bool
TWMLPageMaker_AppendOptions(TWMLPageMaker *self, TSpecArray *in_optinfo, TSpecArray *in_optgroup, slim_pix in_select_pix)
{
	TArrayVisit visit;
	slim_int i;
	slim_bool result = slim_true;
	slim_char *contstr;

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);

	TSpecArray_BeginVisit(in_optinfo, 0, &visit);
	for(i=0; i<TSpecArray_Length(in_optinfo); i++){
		TWMLOptionInfo *item;

		item = TSpecArray_VisitAt(in_optinfo,i,&visit);
		/* TODO: support optgroup */
		if(!TWMLPageMaker_OpenOption(
			self, in_select_pix, item, contstr )){
			result = slim_false;
			break;
		}
	}
	TSpecArray_EndVisit(in_optinfo, &visit);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	return result;
}


static slim_bool
TWMLPageMaker_CreateSelect(
	TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *in_item,
	slim_int in_max_len, slim_int in_options, slim_bool is_multi)
{
	slim_pix evt_pix, listener_pix;
	slim_offlen name, tabindex;
	slim_char *contstr;
	TElementStyle style;
	TPageInputInfo input_info;
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_bool ok;

	TWMLPageMaker_PrepareElementStyle(self, pix, in_item, &style);

	TPageInputInfo_Initialize(&input_info, pix, TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self)));

	input_info.fInputType = SLIM_PAGEINPUT_SELECT;
	input_info.fMultiple = is_multi;

	input_info.fCols = in_max_len;
	input_info.fRows = in_options;

	name.off = name.len = 0;
	TWMLPageMaker_FindAttribute2(self, pix, SLIM_TKID_WMLAT_name, &name.off, &name.len );

	tabindex.off = tabindex.len = 0;
	TWMLPageMaker_FindAttribute2(self, pix, SLIM_TKID_WMLAT_tabindex, &tabindex.off, &tabindex.len );

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);

	input_info.fName.s = contstr + name.off;
	input_info.fName.len = name.len;

	input_info.fTabIndex = slim_ss_atoi(contstr + tabindex.off, tabindex.len, slim_nil, slim_nil);

	ok = TWMLPageMaker_NewOrChainPageInput(self, in_item, &input_info);
	if (ok) {
		ok = TPageEditor_AppendInputElement(self->fBase.fPageEditor,
			TWMLPageMaker_GetParentEditorPix(self,pix), &self->fBase.fBeforeThis, &style, &input_info,
			in_item->uElement.fDepotPix, &in_item->uElement.fBase.fEditorElement);
	}

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	if (!ok)
		return slim_false;

	evt_pix = TPageEditor_ElementEventTarget(
		self->fBase.fPageEditor, in_item->uElement.fBase.fEditorElement, pix);
	if(!evt_pix)
		return slim_false;

	listener_pix = TPageDepot_NewObserveStateListener(depot,
													  SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR,
													  slim_pix_nil);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_AppendEventListener(depot, evt_pix, listener_pix);
	return slim_true;
}


static slim_bool
TWMLPageMaker_OpenSelectAndOption(
	TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item,
	slim_int in_max_len, slim_bool in_multi, TSpecArray *in_option, TSpecArray *in_optgroup )
{
	TPageInput_Select *select;
	TPageDepot *depot = TPageMaker_PageDepot(self);

	if(!TWMLPageMaker_CreateSelect(self, in_pix, in_item, 0, 0, in_multi))
		return slim_false;

	if(!TWMLPageMaker_AppendOptions(self, in_option, in_optgroup, in_pix))
		return slim_false;

	if (TPageDepot_CheckInputNaturalSize(depot, in_item->uElement.fDepotPix))
		TPageDepot_NotifyInputSizeFixed(depot, in_item->uElement.fDepotPix);

	select = TPageDepot_LocateItem(depot, in_item->uElement.fDepotPix);
	select->fInputFlag |= SLIM_PAGEINPUT_FLAG_SELECT_CLOSED;
	TPageDepot_UnlocateItem(depot, in_item->uElement.fDepotPix);

	return slim_true;
}

static slim_bool
TWMLPageMaker_AddRadioOptText(TWMLPageMaker *self, slim_pix in_pix)
{
	slim_pix cur, next;
	TOutlineItem *item;
	slim_bool result = slim_true;

	cur = TPageMaker_FirstChild(self, in_pix);
	while(cur){
		next = TPageMaker_NextItem(self, cur);
		item = TPageMaker_LockItem(self, cur);
		if(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT)
			result = TWMLPageMaker_OpenTextBox(self, cur, (TWMLBoxItem *)item);
		TPageMaker_UnlockItem(self, cur);
		if(!result)
			break;
		cur = next;
	}
	return result;
}

static slim_bool
TWMLPageMaker_AppendRadioOpt(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, slim_char *in_name, slim_char *in_contstr, TWMLOptionInfo *in_opt_info)
{
	TPageOutline *outline;
	TxxMLInfo *info;
	TPageInputInfo input_info;
	TElementStyle style;
	slim_pix evt_pix, evl_pix;
	slim_offlen val;
	slim_bool ok;

	outline = TPageMaker_PageOutline(self);
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_WML);
	TOutlineNameID_Tidy(&in_item->uElement.fBase.fNameID);
	TOutlineNameID_TK_Init(&in_item->uElement.fBase.fNameID, info, (TToken *)SLIM_TOKEN_WMLEL_radioopt);

	TPageInputInfo_Initialize(&input_info, in_pix, TPageOutline_ContentStringCharSet(outline));
	input_info.fInputType = SLIM_PAGEINPUT_RADIO;
	input_info.fName.s = in_name;
	input_info.fName.len = slim_strlen(in_name);
	if(TWMLPageMaker_FindAttribute2(self,in_opt_info->fPix,SLIM_TKID_WMLAT_value, &val.off, &val.len )){
		input_info.fDefaultValue.s = in_contstr + val.off;
		input_info.fDefaultValue.len = val.len;
	}
	input_info.fLabel.s = TString_Lock(in_opt_info->fCDATA);
	input_info.fLabel.len = TString_Length(in_opt_info->fCDATA);

	TWMLPageMaker_PrepareElementStyle(self, in_pix, in_item, &style);

	ok = TWMLPageMaker_NewOrChainPageInput(self, in_item, &input_info);
	if (ok) {
		ok = TPageEditor_AppendInputElement(self->fBase.fPageEditor,
			TWMLPageMaker_GetParentEditorPix(self, in_pix), &self->fBase.fBeforeThis, &style, &input_info,
			in_item->uElement.fDepotPix, &in_item->uElement.fBase.fEditorElement);
	}

	TElementStyle_Tidy(&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);

	TString_Unlock(in_opt_info->fCDATA);

	if (!ok)
		return slim_false;

	if(!TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), &self->fBase.fBeforeThis, in_item->uElement.fBase.fEditorElement)){
		return slim_false;
	}

	evt_pix = TPageEditor_ElementEventTarget(
		self->fBase.fPageEditor, in_item->uElement.fBase.fEditorElement, in_pix);
	if(!evt_pix)
		return slim_false;
	evl_pix = TPageDepot_NewRadioListener(TPageMaker_PageDepot(self), in_item->uElement.fDepotPix);
	if(!evl_pix)
		return slim_false;
	TPageDepot_AppendEventListener(TPageMaker_PageDepot(self), evt_pix, evl_pix);

	evl_pix = TPageDepot_NewOrOverrideObserveStateListener(TPageMaker_PageDepot(self), evt_pix,
		SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, slim_pix_nil);
	if (!evl_pix)
		return slim_false;

	return slim_true;

}

static slim_bool
TWMLPageMaker_CreateRadioOpt(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, slim_char *in_name, slim_char *in_contstr, TWMLOptionInfo *in_opt_info)
{
	slim_pix dummy_element_pix = slim_pix_nil;

	if(!TWMLPageMaker_AppendRadioOpt(self, in_pix, in_item, in_name, in_contstr, in_opt_info))
		return slim_false;
	if(!TWMLPageMaker_AddRadioOptText(self, in_pix))
		return slim_false;

	return TPageEditor_AppendLineBreakElement(TPageMaker_PageEditor(self), TWMLPageMaker_GetEditorPix(self,in_pix),
		&self->fBase.fBeforeThis, slim_nil, &dummy_element_pix);
}

static slim_bool
TWMLPageMaker_CreateRadioOpts(TWMLPageMaker *self, slim_char *in_name, TSpecArray *in_option)
{
	TArrayVisit visit;
	slim_int i;
	slim_bool result = slim_true;
	TWMLOptionInfo *info;
	TWMLBoxItem *opt;
	slim_char *contstr;

	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);

	TSpecArray_BeginVisit(in_option, 0, &visit);
	for(i=0; i<TSpecArray_Length(in_option); i++){
		info = TSpecArray_VisitAt(in_option,i,&visit);
		opt = TPageMaker_LockItem(self, info->fPix);
		result = TWMLPageMaker_CreateRadioOpt(self, info->fPix, opt, in_name, contstr, info );
		TPageMaker_UnlockItem(self, info->fPix);
		if(!result)
			break;
	}
	TSpecArray_EndVisit(in_option, &visit);

	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));

	return result;
}

static slim_bool
TWMLPageMaker_OpenRadioSel(
	TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TSpecArray *in_option)
{
	TElementStyle style;
	slim_char *ptr, name[11]; /* radioselxx */
	slim_bool result;

	ptr = name; /* needed to create "<input name=radioselxx type=radio>" */
	ptr += slim_format_ss(name, SLIM_T("radiosel"), 8);
	slim_format_uint(ptr, SLIM_MAX(0, self->fSelectedCardInfo.fRadioSelItems % 100));
	name[10] = 0;

	TWMLPageMaker_PrepareElementStyle(self, in_pix, in_item, &style);
	result = TWMLPageMaker_OpenANY(self, in_pix, in_item, &style);
	TElementStyle_Tidy(
		&style, &self->fBase.fPane->fPageDepot.fElementStyleClass);
	if(!result)
		return slim_false;
	self->fSelectedCardInfo.fRadioSelItems++;
	
	result = TWMLPageMaker_CreateRadioOpts(self, name, in_option);

	return result;
	
	
}

/* set selected option */

static slim_bool
TWMLOptionInfo_MatchByValue_One(TWMLOptionInfo *self, TSpecArray *in_val_ss, slim_char *in_val, slim_int in_val_len)
{
	TArrayVisit visit;
	slim_int i;
	slim_bool result = slim_false;

	TSpecArray_BeginVisit(in_val_ss, 0, &visit);
	for(i=0; i<TSpecArray_Length(in_val_ss); i++){
		slim_split_ss *ss;
		ss = TSpecArray_VisitAt(in_val_ss, i, &visit);
		if(ss->len < 1)
			continue;
		
		if(slim_ss_streq_ss(ss->s, ss->len, in_val, in_val_len) ){
			result = slim_true;
			ss->len = 0;
			break;
		}
	}
	TSpecArray_EndVisit(in_val_ss, &visit);

	return result;
}

static slim_bool
TWMLOptionInfo_MatchByValue(TWMLPageMaker *self, TString in_str, TSpecArray *in_optinfo, slim_bool in_multi, TPtrArray *out_selection)
{
	slim_split_ss ss[2];
	TSpecArray val_ss;
	slim_char *contstr;
	TArrayVisit visit;
	slim_int i;
	slim_bool result = slim_true;

	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(in_str), TString_Length(in_str));

	if (!TSpecArray_Initialize(&val_ss, sizeof(slim_split_ss))) {
		TString_Unlock(in_str);
		return slim_false;
	}

	if(in_multi){
		while(ss[0].len > 0){
			slim_splboth_char( ss, SLIM_C(';'));
			if(ss[1].len > 0)
				TSpecArray_Append(&val_ss, &ss[1]);
		}
	}else{
		TSpecArray_Append(&val_ss, ss);
	}

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0 );

	TSpecArray_BeginVisit(in_optinfo, 0, &visit);
	for(i=0; i<TSpecArray_Length(in_optinfo); i++){
		slim_offlen val;
		TWMLOptionInfo *item;

		item = TSpecArray_VisitAt(in_optinfo, i, &visit);

		if(!TWMLPageMaker_FindAttribute2(
			self, item->fPix, SLIM_TKID_WMLAT_value, 
			&val.off, &val.len ) )
			continue;

		if(TWMLOptionInfo_MatchByValue_One(
			item, &val_ss, contstr + val.off, val.len) ){
			TPtrArray_Append(out_selection, item->fPix);
		}
	}
	TSpecArray_EndVisit(in_optinfo, &visit);

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);

	result = TPtrArray_Length(out_selection) > 0;

	TSpecArray_Finalize(&val_ss);
	TString_Unlock(in_str);
	
	return result;
}


static slim_bool
TWMLOptionInfo_MatchByIValue(TWMLPageMaker *self, TString in_str, TSpecArray *in_optinfo, slim_bool in_multi, TPtrArray *out_selection)
{
	slim_int max_index1, index1, residual_len;
	slim_split_ss ss[2];

	ss[0].s = TString_Lock(in_str);
	ss[0].len = TString_Length(in_str);

	max_index1 = TSpecArray_Length(in_optinfo);
	if(max_index1 < 1){
		TString_Unlock(in_str);
		return slim_false;
	}
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	if(!in_multi){
		ss[1] = ss[0];
		ss[0].s += ss[0].len;
		ss[0].len = 0;
		goto check_one;
	}
	while(slim_spltoken_delim( ss, SLIM_T("; "))){
check_one:
		index1 = slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, &residual_len);
		if(residual_len > 0){
			SLIM_DP(("invalid index value in ivalue"));
			continue;
		}
		
		if( 0 < index1 && index1 <= max_index1 ){
			TWMLOptionInfo *item;
			item = TSpecArray_LockItem(in_optinfo, index1 - 1);
			if(item->fPix)
				TPtrArray_Append(out_selection, item->fPix);
			TSpecArray_UnlockItem(in_optinfo, index1 - 1);
		}
	}
			
	TString_Unlock(in_str);

	return TPtrArray_Length(out_selection) > 0;
}



static slim_bool
TWMLPageMaker_DetermineDefaultSelection(TWMLPageMaker *self, slim_pix in_pix, slim_bool in_multiple, TSpecArray *in_optinfo, TPtrArray *out_selection)
{
	TString c_val, d_val;

	if(!out_selection)
		return slim_false;

	c_val = String_NewSS(slim_nil, 0);
	d_val = String_NewSS(slim_nil, 0);

	TWMLPageMaker_GetDefaultValue(
		self, in_pix, SLIM_WMLINPUT_GETDEFVAL_SELECTIVALUE,
		c_val, d_val );

	if(TWMLOptionInfo_MatchByIValue(self, c_val, in_optinfo, in_multiple, out_selection)){
		goto cleanup;
	}

	if(TWMLOptionInfo_MatchByIValue(self, d_val, in_optinfo, in_multiple, out_selection)){
		goto cleanup;
	}

	TWMLPageMaker_GetDefaultValue(
		self, in_pix, SLIM_WMLINPUT_GETDEFVAL_SELECTVALUE, c_val, d_val );

	if(TWMLOptionInfo_MatchByValue(self, c_val, in_optinfo, in_multiple, out_selection))
		goto cleanup;

	if(TWMLOptionInfo_MatchByValue(self, d_val, in_optinfo, in_multiple, out_selection))
		goto cleanup;


cleanup:
	TString_Delete(c_val);
	TString_Delete(d_val);

	return slim_true;
}

static slim_bool
TWMLPageMaker_SetDefaultSelection(
	TWMLPageMaker *self, slim_pix in_pix, TPtrArray *in_selection, slim_bool in_is_multi)
{
	TArrayVisit visit;
	slim_int i, till;
	slim_bool result = slim_true;
	TPageInputValue value;

	TPageInputValue_Tidy(&value, slim_true);
	value.fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
	value.u.fOption.fSelected = slim_true;

	till = TPtrArray_Length(in_selection);
	if(!in_is_multi)
		till = till ? 1:0;

	TPtrArray_BeginVisit(in_selection, 0, &visit);
	for(i=0; i<till; i++){
		slim_pix *pix;
		pix = (slim_pix *)TPtrArray_VisitAt(in_selection, i, &visit);

		TPageDepot_SetInputDefaultValue(
			&self->fBase.fPane->fPageDepot,
			TWMLPageMaker_GetDepotPix(self,*pix), &value );
		TPageDepot_SetInputValue(
			&self->fBase.fPane->fPageDepot,
			TWMLPageMaker_GetDepotPix(self,*pix), &value );
		TPageDepot_RememberInputValue(TPageMaker_PageDepot(self), TWMLPageMaker_GetDepotPix(self,*pix));

	}
	TPtrArray_EndVisit(in_selection, &visit);

	return result;
	
}

static slim_bool
TWMLPageMaker_AddSelectListener(TWMLPageMaker *self, slim_pix in_pix, TPtrArray *in_onpick, slim_bool in_is_multi)
{
	slim_pix listener_pix;
	slim_pix evt_pix;
	TPageEventListener_WMLOnPick *listener;
	
	evt_pix = TPageEditor_ElementEventTarget(
		TPageMaker_PageEditor(self), TWMLPageMaker_GetEditorPix(self, in_pix), in_pix );

	listener_pix = TPageDepot_NewCallBackListener(
		TPageMaker_PageDepot(self), SLIM_PAGEEVENT_TYPEID_PICK, SLIM_FLAG_NONE,
		PageEventListener_WMLOnPick_HandleProc, PageEventListener_WMLOnPick_TidyProc,
		sizeof( TPageEventListener_CallBack ) + WMLOnPickInfo_ObjectSize(TPtrArray_Length(in_onpick)));

	if(!listener_pix)
		return slim_false;
		
	listener = TPageDepot_LockItem(TPageMaker_PageDepot(self), listener_pix );
	TWMLOnPickInfo_Build(&listener->fInfo, self, in_onpick, in_is_multi);
	TPageDepot_UnlockItem(TPageMaker_PageDepot(self), listener_pix );
	
	TPageDepot_AppendEventListener(TPageMaker_PageDepot(self), evt_pix, listener_pix );
	return slim_true;
}

static slim_bool
TWMLPageMaker_AddOnPickListener(TWMLPageMaker *self, slim_pix in_pix, TPtrArray *in_onpick, slim_bool is_radio)
{
	TArrayVisit visit;
	slim_int i;
	slim_bool result = slim_true;

	TPtrArray_BeginVisit(in_onpick, 0, &visit);
	for(i=0; i<TPtrArray_Length(in_onpick); i++){
		slim_pix *pix;
		pix = (slim_pix *)TPtrArray_VisitAt(in_onpick, i, &visit);
		if(is_radio)
			result = TWMLPageMaker_AddTransitListenerX(
				self, *pix, SLIM_WMLTRANSIT_TRIGGER_PICK, SLIM_PAGEEVENT_TYPEID_CLICK);
		else
			result = TWMLPageMaker_AddTransitListener(self, *pix, SLIM_WMLTRANSIT_TRIGGER_PICK);

		if(!result)
			break;
	}
	TPtrArray_EndVisit(in_onpick, &visit);

	return result;
}

static void
TWMLPageMaker_SelectRadioOpt(TWMLPageMaker *self, TPtrArray *in_selected)
{
	slim_pix pix;
	TWMLBoxItem_Element *item;
	pix = (slim_pix)TPtrArray_GetItem(in_selected, 0);
	item = TPageMaker_LocateItem(self, pix);
	TPageDepot_SetRadioChecked(TPageMaker_PageDepot(self), item->fDepotPix);
	TPageMaker_UnlocateItem(self, pix);
}

slim_bool
TWMLPageMaker_OpenSelect(TWMLPageMaker *self, slim_pix in_pix,TWMLBoxItem *in_item, TElementStyle *in_style )
{
	TPageOutline *outline;
	TxxMLInfo *info;
	TSpecArray option;
	TSpecArray optgroup;
	TPtrArray selection;
	TPtrArray onpick;
	slim_bool is_multi;
	slim_bool result = slim_true;
	slim_int max_strlen;
	slim_char *str;
	slim_offlen type;

	if (!TSpecArray_Initialize( &option, sizeof(TWMLOptionInfo) )) {
		return slim_false;
	}
	if (!TSpecArray_Initialize( &optgroup, sizeof(TWMLOptgroupInfo) )) {
		TSpecArray_Finalize(&option);
		return slim_false;
	}
	if (!TPtrArray_Initialize( &onpick )) {
		TSpecArray_Finalize(&optgroup);
		TSpecArray_Finalize(&option);
		return slim_false;
	}
	TWMLPageMaker_PrepareOptionInfo(self, in_pix, &option, &optgroup, &onpick, &max_strlen);
				
	if (TPtrArray_Length(&option) <= 0) {
		goto cleanup;		
	}

	outline = TPageMaker_PageOutline(self);
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_WML);
	if(TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_type, &type.off, &type.len)){
		str = TPageOutline_LocateContentString(outline, type.off);
		if(slim_ss_streq_ss(str, type.len, SLIM_TKNAM_WMLVL_radio, SLIM_TKLEN_WMLVL_radio)){
			TOutlineNameID_Tidy(&in_item->uElement.fBase.fNameID);
			TOutlineNameID_TK_Init(&in_item->uElement.fBase.fNameID, info, (TToken *)SLIM_TOKEN_WMLEL_radiosel);
		}
		TPageOutline_UnlocateContentString(TPageMaker_PageOutline(self));
	}
	
	if(TOutlineItem_GetWMLElementInfo((TOutlineItem *)in_item) == SLIM_TOKEN_WMLEL_radiosel){
		is_multi = slim_false;
		result = TWMLPageMaker_OpenRadioSel(self, in_pix, in_item, &option);
	}else{
		is_multi = TWMLPageMaker_IsMultipleSelect(self,in_pix);
		result = TWMLPageMaker_OpenSelectAndOption(
			self, in_pix, in_item, max_strlen, is_multi, &option, &optgroup);
	}

	if(!result)
		goto cleanup;

	if(!TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), &self->fBase.fBeforeThis, in_item->uElement.fBase.fEditorElement)){
		goto cleanup;
	}

	
	if (!TPtrArray_Initialize(&selection)) {
		result = slim_false;
		goto cleanup;
	}
	TWMLPageMaker_DetermineDefaultSelection(self, in_pix, is_multi, &option, &selection);
	if(TPtrArray_Length(&selection) < 1){
		if(!is_multi){
			TWMLOptionInfo *item;
			item = TSpecArray_LockItem(&option, 0);
			if(item->fPix)
				TPtrArray_Append(&selection, item->fPix);
			TSpecArray_UnlockItem(&option, 0);
		}
	}
	if(TPtrArray_Length(&selection) > 0){
		if(TOutlineItem_GetWMLElementInfo((TOutlineItem *)in_item) == SLIM_TOKEN_WMLEL_radiosel)
			TWMLPageMaker_SelectRadioOpt(self, &selection);
		else
			TWMLPageMaker_SetDefaultSelection(self, in_pix, &selection, is_multi);
	}

	TPtrArray_Finalize(&selection);

	if(TOutlineItem_GetWMLElementInfo((TOutlineItem *)in_item) == SLIM_TOKEN_WMLEL_radiosel)
		result = TWMLPageMaker_AddOnPickListener(self, in_pix, &onpick, slim_true);
	else{
		result = TWMLPageMaker_AddOnPickListener(self, in_pix, &onpick, slim_false);
		if(result)
			result = TWMLPageMaker_AddSelectListener(self, in_pix, &onpick, is_multi);
	}

cleanup:
	WMLOptionInfo_TidyArray(&option);
	TSpecArray_Finalize( &option );
	WMLOptgroupInfo_TidyArray(&optgroup);
	TSpecArray_Finalize( &optgroup );
	TPtrArray_Finalize(&onpick);

	return result;
}


#endif /*SLIM_CONFIG_USE_WML*/

