/*
	slim_pmaker_wml_input.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

/*
 * Input
 */

TString
TWMLPageMaker_GetInputValue(TWMLPageMaker *self, slim_pix elempix)
{
	TPageInputValue inputval;
	slim_pix depot_pix;
	TString result;

	depot_pix = TWMLPageMaker_GetDepotPix(self, elempix);
	if(!depot_pix)
		return slim_nil;

	TPageInputValue_Tidy( &inputval, slim_true );
	inputval.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
	if( !TPageDepot_GetInputValue(
		&self->fBase.fPane->fPageDepot, depot_pix, &inputval ) ){
		result = slim_nil;
		goto cleanup;
	}

	result = String_NewTS(inputval.u.fText.fText);

cleanup:
	TPageInputValue_Tidy(&inputval, slim_false);

	return result;
}

slim_bool
TWMLPageMaker_IsEmptyOK(TWMLPageMaker *self, slim_pix input_pix)
{
	slim_offlen format, emptyok;
	slim_char *contstr;
	slim_bool result;

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	if(TWMLPageMaker_FindAttribute2(
		self, input_pix, SLIM_TKID_WMLAT_emptyok, &emptyok.off, &emptyok.len)){
		result = slim_ss_streq_ss(contstr + emptyok.off, emptyok.len,
			SLIM_TKNAM_WMLVL_true, SLIM_TKLEN_WMLVL_true);
	}
	else{	
		format.len = 0;
		TWMLPageMaker_FindAttribute2(
			self, input_pix, SLIM_TKID_WMLAT_format, &format.off, &format.len);
		result = (slim_www_minimum_input_len(contstr + format.off, format.len) < 1);
	}
	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	return result;
}

slim_int
TWMLPageMaker_ValidateInputValue(TWMLPageMaker *self, slim_pix input_pix, TString in_text)
{
	slim_offlen format;
	slim_char *contstr;
	slim_int result = SLIM_E_OK;

	if( !in_text ){
		return SLIM_WML_E_GENERIC;
	}

	if( TString_Length(in_text) < 1 ){
		return TWMLPageMaker_IsEmptyOK(self, input_pix) 
			? SLIM_WML_E_OK : SLIM_BRCOMMAND_NOTIFY_ERROR; /* means input required */
	}

	contstr = TPageOutline_LockContentString(self->fBase.fPageOutline, 0);
	format.len = 0;
	TWMLPageMaker_FindAttribute2(
		self, input_pix, SLIM_TKID_WMLAT_format, &format.off, &format.len);

	if( !slim_www_check_input_format(
		in_text, contstr + format.off, format.len, TPageOutline_ContentStringCharSet(self->fBase.fPageOutline))){
		result = SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR;
	}

	TPageOutline_UnlockContentString(self->fBase.fPageOutline);
	return result;
}

void
TWMLPageMaker_WarnInvalidInput(TWMLPageMaker *self, TString in_text, slim_pix input_pix, slim_int in_why )
{
	slim_offlen format;
	
	if( in_why == SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR ){
		TString format_str;
		if(TWMLPageMaker_FindAttribute2(self, input_pix, SLIM_TKID_WMLAT_format, &format.off, &format.len )){
			slim_char *str;
			str = TPageOutline_LockContentString(self->fBase.fPageOutline, format.off);
			format_str = String_NewSS(str, format.len);
			TPageOutline_UnlockContentString(self->fBase.fPageOutline);
		}
		else{
			format_str = String_NewSS(SLIM_T("*M"), 2);
		}
		TBrowser_PostInputFormatError(self->fBase.fPane->fBrowserWindow->fApp, self->fBase.fPane, format_str, in_text);
		if (format_str)
			TString_Delete(format_str);
	} else if ( in_why == SLIM_BRCOMMAND_NOTIFY_ERROR ){
		TBrowser_PostError(self->fBase.fPane->fBrowserWindow->fApp, SLIM_BROWSER_ERROR_TYPE_PANE,
						   self->fBase.fPane, SLIM_BROWSER_ERROR_INPUT_REQUIRED, slim_nil, 0);
	}
}

slim_int
TWMLPageMaker_CheckInputNode(TWMLPageMaker *self, slim_pix in_pix, slim_int in_flag, TString *out_text)
{
	slim_int err, result = SLIM_E_OK;
	TString text = TWMLPageMaker_GetInputValue(self, in_pix);

	if (!text)
		return SLIM_E_NOMEM;
	if (!(in_flag & SLIM_WMLMAKER_FLAG_IGNORE_VALIDITY)) {
		err = TWMLPageMaker_ValidateInputValue(self, in_pix, text);
		if (err != SLIM_WML_E_OK) {
			if (!(in_flag & SLIM_WMLMAKER_FLAG_INHIBIT_WARNING))
				TWMLPageMaker_WarnInvalidInput(self, text, in_pix, err);
			result = SLIM_E_INVAL;
		}
	}

	if (out_text)
		*out_text = text;
	else
		TString_Delete(text);
	return result;
}

/*
 * Select 
 */

slim_bool
TWMLPageMaker_IsMultipleSelect(TWMLPageMaker *self, slim_pix elempix)
{
	slim_char *contstr;
	slim_offlen multi;
	slim_bool is_multi = slim_false;

	contstr = TPageOutline_LocateContentString(self->fBase.fPageOutline, 0);

	if( TWMLPageMaker_FindAttribute2(self, elempix,
					 SLIM_TKID_WMLAT_multiple,
					 &multi.off, &multi.len ) ){
		is_multi = slim_ss_streq_ss(contstr + multi.off, multi.len,
			SLIM_TKNAM_WMLVL_true, SLIM_TKLEN_WMLVL_true);
	}

	TPageOutline_UnlocateContentString(self->fBase.fPageOutline);

	return is_multi;
}


struct collectselectedoptions_arg {
	TWMLPageMaker *self;
	slim_pix select_pix;
	TPtrArray *options;
};


static slim_int
Tree_Findmatch_CollectSelectedOption(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct collectselectedoptions_arg *arg = (struct collectselectedoptions_arg *)in_arg;
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;
	TPageInputValue inputval;

	if( item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT )
		return SLIM_TREE_FOREACH_CONTINUE;

	if( TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID != SLIM_TKID_WMLEL_option
	    && TOutlineItem_GetWMLElementInfo((TOutlineItem *)item)->fBase.fID != SLIM_TKID_WMLEL_radioopt)
		return SLIM_TREE_FOREACH_CONTINUE;

	if( item->uElement.fDepotPix == slim_pix_nil ){
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	TPageInputValue_Tidy( &inputval, slim_true );

	if( !TPageDepot_GetInputValue(&arg->self->fBase.fPane->fPageDepot,
				      TWMLPageMaker_GetDepotPix(arg->self, in_pix),
				      &inputval) ){
		SLIM_DP(("can't get inputvalue"));
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	if( inputval.u.fOption.fSelected ){
		if (TPtrArray_Append(arg->options, in_pix) == -1) {
			TPageInputValue_Tidy(&inputval, slim_false);
			return SLIM_TREE_FOREACH_BREAK;
		}
	}

	TPageInputValue_Tidy( &inputval, slim_false );
	return SLIM_TREE_FOREACH_CONTINUE; /* find all. won't break. */
}

slim_bool
TWMLPageMaker_CollectSelectedOption(TWMLPageMaker *self, slim_pix select_pix, TPtrArray *options )
{
	struct collectselectedoptions_arg arg;

	arg.self = self;
	arg.select_pix = select_pix;
	arg.options = options;

	/* TPageOutline_Foreach1 returns slim_true when no memory in this case */
	return !TPageOutline_Foreach1(
			TWMLPageMaker_Outline(self), select_pix,
			Tree_Findmatch_CollectSelectedOption, (slim_opaque)&arg, slim_nil);
}

slim_int
TWMLPageMaker_RadioOptionIndex(TPageDepot *self, slim_pix in_element_pix, slim_pix in_page_input_pix)
{
	TPageInput_Option *input;
	TPageOutline *page_outline;
	TPageOutlineTraverse trav;
	TWMLElementInfo *info;
	slim_pix option_outline_pix, pix;
	slim_bool found;
	slim_int count, dir;

	page_outline = TPageDepot_PageOutline(self);
	input = TPageDepot_LocateItem(self, in_page_input_pix);
	option_outline_pix = input->fOutlinePix;
	TPageDepot_UnlocateItem(self, in_page_input_pix);

	TPageOutlineTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	count = 0;
	found = slim_false;
	do {
		TPageOutlineTraverse_Next(&trav, page_outline, &pix, &dir);
		if(dir != SLIM_DOWN)
			continue;
		info = TPageOutline_WMLElementInfo(page_outline, pix);
		if (info->fBase.fID == SLIM_TKID_WMLEL_radioopt){
			count++;
		}
		if(pix == option_outline_pix){
			found = slim_true;
			break;
		}
	} while(!TPageOutlineTraverse_Visited(&trav, in_element_pix, SLIM_UP));

	if(!found){
		SLIM_ASSERT(slim_false);
		return -1;
	}
	return (count - 1);
}

static slim_int
TWMLPageMaker_JoinRadioSelectedValue(TWMLPageMaker *self, slim_pix in_element_pix, slim_bool is_multi, TPtrArray *options, TString out_value, TString out_ivalue)
{
	TArrayVisit visit;
	slim_int i;
	TString value, ivalue;
	TStringFormatCookie format, iformat;
	slim_int selected_options;
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_pix depot_pix;

	value = String_NewSS(slim_nil, 0);
	if (!value) {
		return SLIM_E_NOMEM;
	}

	ivalue = String_NewSS(slim_nil, 0);
	if (!ivalue) {
		TString_Delete(value);
		return SLIM_E_NOMEM;
	}

	TString_ContinueFormat(value, &format, 0);
	TString_ContinueFormat(ivalue, &iformat, 0);

	selected_options = TPtrArray_Length(options);
	if( !is_multi ){
		selected_options = selected_options ? 1 : 0;
	}

	TPtrArray_BeginVisit(options,0,&visit);
	for( i=0; i<selected_options; i++ ){
		TPageInput_Option *option;
		slim_pix *ppix;

		ppix = (slim_pix *)TPtrArray_VisitAt(options,i,&visit);
		depot_pix = TWMLPageMaker_GetDepotPix(self,*ppix);
		option = TPageDepot_LockItem(depot, depot_pix);

		if( option->fValue && TString_Length(option->fValue) > 0){
			if( TString_Length(value) > 0 ){
				if (!TString_FormatChar(value, &format, SLIM_C(';')))
					goto cleanup;
			}
			if (!TString_FormatTS(value, &format, option->fValue ))
				goto cleanup;
		}

		if( TString_Length(ivalue) > 0 ){
			if (!TString_FormatChar(ivalue, &iformat, SLIM_C(';')))
				goto cleanup;
		}
		if (!TString_FormatInt(ivalue, &iformat, TWMLPageMaker_RadioOptionIndex(depot, in_element_pix, depot_pix) + 1))
			goto cleanup;

		TPageDepot_UnlockItem(depot, depot_pix);
	}
	TPtrArray_EndVisit(options,&visit);

	TString_EndFormat(value, &format);
	TString_EndFormat(ivalue, &iformat);


	if (!TString_SetTS(out_value, value))
		goto cleanup2;

	if (!TString_SetTS(out_ivalue,ivalue))
		goto cleanup2;

	TString_Delete(value);
	TString_Delete(ivalue);

	return SLIM_E_OK;

cleanup:
	TPageDepot_UnlockItem(depot, depot_pix);
	TPtrArray_EndVisit(options, &visit);
	TString_EndFormat(value, &format);
	TString_EndFormat(ivalue, &iformat);
cleanup2:
	TString_Delete(value);
	TString_Delete(ivalue);
	return SLIM_E_NOMEM;
}

static slim_int
TWMLPageMaker_JoinSelectedValue(TWMLPageMaker *self, slim_bool is_multi, TPtrArray *options, TString out_value, TString out_ivalue)
{
	TArrayVisit visit;
	slim_int i;
	TString value, ivalue;
	TStringFormatCookie format, iformat;
	slim_int selected_options;
	TPageDepot *depot = TPageMaker_PageDepot(self);
	slim_pix depot_pix;

	value = String_NewSS(slim_nil, 0);
	if (!value) {
		return SLIM_E_NOMEM;
	}

	ivalue = String_NewSS(slim_nil, 0);
	if (!ivalue) {
		TString_Delete(value);
		return SLIM_E_NOMEM;
	}

	TString_ContinueFormat(value, &format, 0);
	TString_ContinueFormat(ivalue, &iformat, 0);

	selected_options = TPtrArray_Length(options);
	if( !is_multi ){
		selected_options = selected_options ? 1 : 0;
	}

	TPtrArray_BeginVisit(options,0,&visit);
	for( i=0; i<selected_options; i++ ){
		TPageInput_Option *option;
		slim_pix *ppix;

		ppix = (slim_pix *)TPtrArray_VisitAt(options,i,&visit);
		depot_pix = TWMLPageMaker_GetDepotPix(self,*ppix);
		option = TPageDepot_LockItem(depot, depot_pix);

		if( option->fValue && TString_Length(option->fValue) > 0){
			if( TString_Length(value) > 0 ){
				if (!TString_FormatChar(value, &format, SLIM_C(';')))
					goto cleanup;
			}
			if (!TString_FormatTS(value, &format, option->fValue ))
				goto cleanup;
		}

		if( TString_Length(ivalue) > 0 ){
			if (!TString_FormatChar(ivalue, &iformat, SLIM_C(';')))
				goto cleanup;
		}
		if (!TString_FormatInt(ivalue, &iformat, TPageDepot_OptionIndex(depot, depot_pix) + 1))
			goto cleanup;

		TPageDepot_UnlockItem(depot, depot_pix);
	}
	TPtrArray_EndVisit(options,&visit);

	TString_EndFormat(value, &format);
	TString_EndFormat(ivalue, &iformat);


	if (!TString_SetTS(out_value, value))
		goto cleanup2;

	if (!TString_SetTS(out_ivalue,ivalue))
		goto cleanup2;

	TString_Delete(value);
	TString_Delete(ivalue);

	return SLIM_E_OK;

cleanup:
	TPageDepot_UnlockItem(depot, depot_pix);
	TPtrArray_EndVisit(options, &visit);
	TString_EndFormat(value, &format);
	TString_EndFormat(ivalue, &iformat);
cleanup2:
	TString_Delete(value);
	TString_Delete(ivalue);
	return SLIM_E_NOMEM;
}

slim_int
TWMLPageMaker_GetSelectValue(TWMLPageMaker *self, slim_pix elempix, TString out_value, TString out_ivalue)
{
	TPtrArray options;
	slim_int err;

	if (!TPtrArray_Initialize( &options ))
		return SLIM_E_NOMEM;

	if (TWMLPageMaker_CollectSelectedOption(self, elempix, &options)) {		
		if (TWMLPageMaker_GetElementInfo(self,elempix)->fBase.fID == SLIM_TKID_WMLEL_radiosel)
			err = TWMLPageMaker_JoinRadioSelectedValue(self,
					elempix,
					TWMLPageMaker_IsMultipleSelect(self, elempix),
					&options, out_value, out_ivalue );
		else
			err = TWMLPageMaker_JoinSelectedValue(self,
					TWMLPageMaker_IsMultipleSelect(self, elempix),
					&options, out_value, out_ivalue );
	} else
		err = SLIM_E_NOMEM;

	TPtrArray_Finalize( &options );

	return err;
}


/*
 * collect input values
 */

struct CollectInputValue_Arg{
	TWMLPageMaker *fMaker;
	slim_int fFlag;
	slim_bool fOK;
};

static slim_int
Tree_Foreach_CollectInputValue(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	slim_int err;
	TOutlineItem *item = (TOutlineItem *)in_item;
	struct CollectInputValue_Arg *arg = (struct CollectInputValue_Arg *)in_arg;

	if (item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_TREE_FOREACH_CONTINUE;

	err = SLIM_E_OK;
	switch (TOutlineItem_GetWMLElementInfo(item)->fBase.fID) {
	case SLIM_TKID_WMLEL_input:
		err = TWMLPageMaker_CheckInputNode(arg->fMaker, in_pix, arg->fFlag, slim_nil);
		if (err == SLIM_E_OK) {
			err = TWMLPageMaker_SetVariableByNode(arg->fMaker, in_pix);
		}
		break;
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_radiosel:
		err = TWMLPageMaker_SetVariableByNode(arg->fMaker, in_pix);
		break;
	default:
		break;
	}

	switch (err) {
	case SLIM_E_NOMEM:
		arg->fOK = slim_false;
		return SLIM_TREE_FOREACH_BREAK;
	case SLIM_E_INVAL:
		arg->fOK = slim_false;
		break;
	case SLIM_E_NOTFOUND:
	case SLIM_E_OK:
	default:
		break;
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}

slim_bool
TWMLPageMaker_CollectInputValueInCard(TWMLPageMaker *self, slim_int in_flag)
{
	struct CollectInputValue_Arg arg;
	arg.fFlag = in_flag;
	arg.fOK = slim_true;
	arg.fMaker = self;

	if (!(self->fFlag & SLIM_WMLMAKER_READY_EDITOR))
		return slim_true;

	TPageOutline_Foreach1(
		TWMLPageMaker_Outline(self), self->fSelectedCard,
		Tree_Foreach_CollectInputValue, (slim_opaque)&arg, slim_nil);

	return arg.fOK;
}

#endif /* SLIM_CONFIG_USE_WML */
