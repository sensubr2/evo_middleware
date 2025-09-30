/*
	slim_pmaker_html_form.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

/* type */

slim_pix
THTMLPageMaker_FindPageForm(THTMLPageMaker *self, slim_pix in_box_pix, slim_pix in_page_form_control_pix,
							slim_pix *out_next_page_form_control_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix, root_pix, found_pix, form_pix, form_control_pix, noform_form_control_pix;
	slim_int dir;
	THTMLBox *box;
	slim_int br;
	THTMLElementInfo *info;
	TPageDepot *depot;
	TPageInput_Common *page_input;
	TPageOutput *page_output;

	depot = TPageMaker_PageDepot(self);
	TPageOutlineTraverse_Initialize(&trav, in_box_pix, SLIM_UP);
	root_pix = THTMLPageMaker_Root(self);
	br = 0; found_pix = form_control_pix = noform_form_control_pix = slim_pix_nil;
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Prev(&trav,  TPageMaker_PageOutline(self), &pix, &dir);
		if(pix == in_box_pix)
			continue;
		box = THTMLPageMaker_LocateItem(self, pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ROOT){
			br = 1;
		}else if (info == SLIM_TOKEN_HTEL_form && dir == SLIM_UP){
			if (box->uFormElement.fPageForm != slim_pix_nil)
				found_pix = pix;
			br = 1;
		}else if (info == SLIM_TOKEN_HTEL__end_form){
			form_control_pix = slim_pix_nil;
			br = 1;
		}else if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT){
			if(((info == SLIM_TOKEN_HTEL_input) ||
				(info == SLIM_TOKEN_HTEL_select) ||
				(info == SLIM_TOKEN_HTEL_textarea) ||
				(info == SLIM_TOKEN_HTEL_button)) &&
			   dir == SLIM_UP &&
			   box->uInputElement.fPageInput) 
			{
				if (form_control_pix == slim_pix_nil)
					form_control_pix = box->uInputElement.fPageInput;
				page_input = TPageDepot_LocateItem(depot, box->uInputElement.fPageInput);
				form_pix = page_input->fFormPix;
				TPageDepot_UnlocateItem(depot, box->uInputElement.fPageInput);
				if (form_pix != slim_pix_nil) {
					THTMLPageMaker_UnlocateItem(self, pix);
					goto finish;
				} else if (noform_form_control_pix == slim_pix_nil &&
					TPageDepot_ParentItem(depot, box->uInputElement.fPageInput)
					== TPageDepot_FirstChild(depot, depot->fPageFormList)) {
					noform_form_control_pix = box->uInputElement.fPageInput;
				}
			} else if (info == SLIM_TOKEN_HTEL_output && dir == SLIM_UP && box->uOutputElement.fPageOutput) {
				if (form_control_pix == slim_pix_nil)
					form_control_pix = box->uOutputElement.fPageOutput;
				page_output = TPageDepot_LocateItem(depot, box->uOutputElement.fPageOutput);
				form_pix = page_output->uCommon.fFormPix;
				TPageDepot_UnlocateItem(depot, box->uOutputElement.fPageOutput);
				if (form_pix != slim_pix_nil) {
					THTMLPageMaker_UnlocateItem(self, pix);
					goto finish;
				} else if (noform_form_control_pix == slim_pix_nil &&
					TPageDepot_ParentItem(depot, box->uOutputElement.fPageOutput)
					== TPageDepot_FirstChild(depot, depot->fPageFormList)) {
					noform_form_control_pix = box->uOutputElement.fPageOutput;
				}
			}
		}
		THTMLPageMaker_UnlocateItem(self, pix);
		if (br)
			break;
	}
	form_pix = slim_pix_nil;
	if (found_pix != slim_pix_nil){
		THTMLBox_FormElement *form_box;
		form_box = THTMLPageMaker_LocateItem(self, found_pix);
		form_pix = form_box->fPageForm;
		THTMLPageMaker_UnlocateItem(self, found_pix);
	}
finish:
	if (out_next_page_form_control_pix) {
		if (form_pix == slim_pix_nil && noform_form_control_pix == slim_pix_nil) {
			br = 0;
			for (;;) {
				if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
					break;
				TPageOutlineTraverse_Prev(&trav,  TPageMaker_PageOutline(self), &pix, &dir);
				if (pix == in_box_pix)
					continue;
				box = THTMLPageMaker_LocateItem(self, pix);
				info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
				if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ROOT){
					br = 1;
				} else if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
					if (((info == SLIM_TOKEN_HTEL_input) ||
						 (info == SLIM_TOKEN_HTEL_select) ||
						 (info == SLIM_TOKEN_HTEL_textarea) ||
						 (info == SLIM_TOKEN_HTEL_button)) &&
						dir == SLIM_UP && box->uInputElement.fPageInput) {
						if (TPageDepot_ParentItem(depot, box->uInputElement.fPageInput)
							== TPageDepot_FirstChild(depot, depot->fPageFormList)) {
							noform_form_control_pix = box->uInputElement.fPageInput;
							br = 1;
						}
					} else if (info == SLIM_TOKEN_HTEL_output && dir == SLIM_UP && box->uOutputElement.fPageOutput) {
						if (TPageDepot_ParentItem(depot, box->uOutputElement.fPageOutput)
							== TPageDepot_FirstChild(depot, depot->fPageFormList)) {
							noform_form_control_pix = box->uOutputElement.fPageOutput;
							br = 1;
						}
					}
				}
				THTMLPageMaker_UnlocateItem(self, pix);
				if (br)
					break;
			}
		}
		if (form_pix == slim_pix_nil) {
			*out_next_page_form_control_pix = TPageDepot_NextPageFormControlPix(depot, noform_form_control_pix, slim_pix_nil);
		} else {
			*out_next_page_form_control_pix = TPageDepot_NextPageFormControlPix(depot, form_control_pix, form_pix);
		}
		if (in_page_form_control_pix != slim_pix_nil && *out_next_page_form_control_pix == in_page_form_control_pix)
			*out_next_page_form_control_pix = TPageDepot_NextPageFormControlPix(depot, *out_next_page_form_control_pix, form_pix);
	}
	return form_pix;
}

#define THTMLPageMaker_FindHTMLSelect(self,pix) THTMLPageMaker_FindHTMLSelectAndOptGroup((self),(pix),slim_nil)

static slim_pix
THTMLPageMaker_FindHTMLSelectAndOptGroup(THTMLPageMaker *self, slim_pix in_box_pix, slim_pix *out_optgroup_pix)
{
	slim_pix pix, optgroup_pix, select_pix;
	THTMLBox *box;
	THTMLElementInfo *info;

	select_pix = optgroup_pix = slim_pix_nil;
	pix = in_box_pix;
	while(pix) {
		box = THTMLPageMaker_LocateItem(self, pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		THTMLPageMaker_UnlocateItem(self, pix);

		if (info == SLIM_TOKEN_HTEL_select){
			select_pix = pix;
			break;
		}
		if(info == SLIM_TOKEN_HTEL_optgroup && !optgroup_pix)
			optgroup_pix = pix;

		pix = THTMLPageMaker_ParentItem(self, pix);
	}
	if(out_optgroup_pix)
		*out_optgroup_pix = optgroup_pix;
	return select_pix;
}

static slim_pix
THTMLPageMaker_FindNextOptionOptGroup(THTMLPageMaker *self, slim_pix in_box_pix, slim_pix in_holder_box_pix,
									  slim_pix in_parent_page_input_pix, slim_pix in_page_input_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix, opt_pix, next_input_pix;
	slim_int dir;
	THTMLBox *box;
	slim_int br;
	THTMLElementInfo *info;
	TPageDepot *depot = TPageMaker_PageDepot(self);

	/* find previous option/optgroup */
	TPageOutlineTraverse_Initialize(&trav, in_box_pix, SLIM_UP);
	br = 0; opt_pix = slim_pix_nil;
	for (;;) {
		TPageOutlineTraverse_Prev(&trav, TPageMaker_PageOutline(self), &pix, &dir);
		if (pix == in_holder_box_pix)
			break;
		if (pix == in_box_pix)
			continue;
		box = THTMLPageMaker_LocateItem(self, pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (box->uObject.fBase.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
			if (((info == SLIM_TOKEN_HTEL_option) || (info == SLIM_TOKEN_HTEL_optgroup))
				&& dir == SLIM_DOWN && box->uInputElement.fPageInput) {
				opt_pix = box->uInputElement.fPageInput;
				br = 1;
			}
		}
		THTMLPageMaker_UnlocateItem(self, pix);
		if (br)
			break;
	}

	next_input_pix = TPageDepot_NextPageFormControlPix(depot, opt_pix, in_parent_page_input_pix);
	if (in_page_input_pix != slim_pix_nil && next_input_pix == in_page_input_pix)
		next_input_pix = TPageDepot_NextPageFormControlPix(depot, next_input_pix, in_parent_page_input_pix);
	return next_input_pix;
}

void
THTMLPageMaker_ReadINPUTInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info)
{
	slim_char *s, *t;
	slim_int slen, tlen, n;
	TOutlineNameID *id;
	slim_int accesskey, tabindex, type;
	slim_double value;
	slim_split_ss inputmode;

	TPageInputInfo_Initialize(out_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline(self)));
	out_info->fSelectPix = slim_pix_nil;
	out_info->fInputType = SLIM_PAGEINPUT_TEXT;
	out_info->fTabIndex = 0;
	inputmode.s = slim_nil;
	inputmode.len = 0;
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_type:
			out_info->fInputType = slim_www_read_html_input_type(s, slen);
			break;
		case SLIM_TKID_HTAT_name:
			out_info->fName.s = s; out_info->fName.len = slen;
			break;
		case SLIM_TKID_HTAT_pattern:
			out_info->fPattern.s = s; out_info->fPattern.len = slen;
			break;
		case SLIM_TKID_HTAT_value:
			out_info->fDefaultValue.s = s; out_info->fDefaultValue.len = slen;
			break;
		case SLIM_TKID_HTAT_size:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_info->fSize = n;
			break;
		case SLIM_TKID_HTAT_maxlength:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_info->fMaxLength = n;
			break;
		case SLIM_TKID_HTAT_checked:
			out_info->fDefaultChecked = slim_true;
			break;
		case SLIM_TKID_HTAT_disabled:
			out_info->fDisabled = slim_true;
			break;
		case SLIM_TKID_HTAT_src:
			out_info->fSrc.s = s; out_info->fSrc.len = slen;
			break;
		case SLIM_TKID_HTAT_accept:
			out_info->fAccept.s = s;
			out_info->fAccept.len = slen;
			break;
		case SLIM_TKID_HTAT_accesskey:
			accesskey = THTMLPageMaker_ValidateAccessKey(self, s, slen);
			if(accesskey >= 0)
				out_info->fAccessKey = accesskey;
			break;
		case SLIM_TKID_HTAT_tabindex:
			tabindex = slim_ss_atoi(s, slen, slim_nil, slim_nil);
			if (tabindex > 0)
				out_info->fTabIndex = tabindex;
			break;
		case SLIM_TKID_HTAT_readonly:
			out_info->fReadonly = slim_true;
			break;
		case SLIM_TKID_HTAT_alt:
			out_info->fAlt.s = s; out_info->fAlt.len = slen;
			break;
		case SLIM_TKID_HTAT_inputmode:
			inputmode.s = s;
			inputmode.len = slen;
			break;
		case SLIM_TKID_HTAT_required:
			out_info->fRequired = slim_true;
			break;
		case SLIM_TKID_HTAT_autofocus:
			out_info->fAutofocus = slim_true;
			break;
		case SLIM_TKID_HTAT_max:
			out_info->fMax.s = s; out_info->fMax.len = slen;
			break;
		case SLIM_TKID_HTAT_min:
			out_info->fMin.s = s; out_info->fMin.len = slen;
			break;
		case SLIM_TKID_HTAT_step:
			type = slim_depot_parse_string_html5_step(s, slen, &value);
			out_info->fStep.fType = type;
			if (type == SLIM_PAGEINPUT_FLOAT_NUMBER)
				out_info->fStep.fValue = value;
			break;
		case SLIM_TKID_HTAT_placeholder:
			out_info->fPlaceholder.s = s;
			out_info->fPlaceholder.len = slen;
			break;
		}
	}
	switch (out_info->fInputType) {
	case SLIM_PAGEINPUT_FILE:
		out_info->fDefaultValue.s = slim_nil;
		out_info->fDefaultValue.len = 0;
		break;
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_NUMBER:
	case SLIM_PAGEINPUT_DATETIME:
	case SLIM_PAGEINPUT_DATE:
	case SLIM_PAGEINPUT_MONTH:
	case SLIM_PAGEINPUT_WEEK:
	case SLIM_PAGEINPUT_TIME:
	case SLIM_PAGEINPUT_DATETIME_LOCAL:
		out_info->fInputModeValue.s = inputmode.s;
		out_info->fInputModeValue.len = inputmode.len;
		break;
	default:
		out_info->fSize = 0;
		break;
	}
}

void
THTMLPageMaker_ReadOUTPUTInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageOutputInfo *out_info)
{
	slim_char *s;
	slim_int slen;
	TOutlineNameID *id;

	TPageOutputInfo_Initialize(out_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline(self)));
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_name:
			out_info->fName.s = s; out_info->fName.len = slen;
			break;
		}
	}
}

void
THTMLPageMaker_ReadTEXTAREAInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info)
{
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;
	slim_int accesskey, tabindex;

	TPageInputInfo_Initialize(out_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline( self)));
	out_info->fInputType = SLIM_PAGEINPUT_TEXTAREA;
	out_info->fSize = SLIM_PAGEINPUT_WRAP_DEFAULT;
	out_info->fTabIndex = 0;
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_name:
			out_info->fName.s = s; out_info->fName.len = slen;
			break;
		case SLIM_TKID_HTAT_rows:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_info->fRows = n;
			break;
		case SLIM_TKID_HTAT_cols:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_info->fCols = n;
			break;
		case SLIM_TKID_HTAT_disabled:
			out_info->fDisabled = slim_true;
			break;
		case SLIM_TKID_HTAT_accesskey:
			accesskey = THTMLPageMaker_ValidateAccessKey(self, s, slen);
			if(accesskey >= 0)
				out_info->fAccessKey = accesskey;
			break;
		case SLIM_TKID_HTAT_tabindex:
			tabindex = slim_ss_atoi(s, slen, slim_nil, slim_nil);
			if (tabindex > 0)
				out_info->fTabIndex = tabindex;
			break;
		case SLIM_TKID_HTAT_readonly:
			out_info->fReadonly = slim_true;
			break;
		case SLIM_TKID_HTAT_required:
			out_info->fRequired = slim_true;
			break;
		case SLIM_TKID_HTAT_wrap:
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("off"))) {
				out_info->fSize = SLIM_PAGEINPUT_WRAP_OFF;
			} else if (slim_ss_istreq_ss(s, slen, SLIM_SS("soft")) ||
					   slim_ss_istreq_ss(s, slen, SLIM_SS("virtual"))) {
				out_info->fSize = SLIM_PAGEINPUT_WRAP_SOFT;
			} else if (slim_ss_istreq_ss(s, slen, SLIM_SS("hard")) ||
					   slim_ss_istreq_ss(s, slen, SLIM_SS("physical"))) {
				out_info->fSize = SLIM_PAGEINPUT_WRAP_HARD;
			}
			break;
		case SLIM_TKID_HTAT_inputmode:
			out_info->fInputModeValue.s = s;
			out_info->fInputModeValue.len = slen;
			break;
		case SLIM_TKID_HTAT_placeholder:
			out_info->fPlaceholder.s = s;
			out_info->fPlaceholder.len = slen;
			break;
		case SLIM_TKID_HTAT_autofocus:
			out_info->fAutofocus = slim_true;
			break;
		default:
			/* Ugh!: other attributes .... */
			break;
		}
	}
}

static void
THTMLPageMaker_ReadSELECTInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info)
{
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;
	slim_int accesskey, tabindex;

	TPageInputInfo_Initialize(out_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline( self)));
	out_info->fInputType = SLIM_PAGEINPUT_SELECT;
	out_info->fTabIndex = 0;
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_name:
			out_info->fName.s = s; out_info->fName.len = slen;
			break;
		case SLIM_TKID_HTAT_size:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_info->fSize = n;
			break;
		case SLIM_TKID_HTAT_multiple:
			out_info->fMultiple = slim_true;
			break;
		case SLIM_TKID_HTAT_disabled:
			out_info->fDisabled = slim_true;
			break;
		case SLIM_TKID_HTAT_accesskey:
			accesskey = THTMLPageMaker_ValidateAccessKey(self, s, slen);
			if(accesskey >= 0)
				out_info->fAccessKey = accesskey;
			break;
		case SLIM_TKID_HTAT_tabindex:
			tabindex = slim_ss_atoi(s, slen, slim_nil, slim_nil);
			if (tabindex > 0)
				out_info->fTabIndex = tabindex;
			break;
		case SLIM_TKID_HTAT_autofocus:
			out_info->fAutofocus = slim_true;
			break;
		default:
			/* Ugh!: other attributes, readonly .... */
			break;
		}
	}
}

static void
THTMLPageMaker_ReadOPTIONInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info)
{
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen;

	TPageInputInfo_Initialize(out_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline( self)));
	out_info->fInputType = SLIM_PAGEINPUT_OPTION;
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_label:
			out_info->fLabel.s = s; out_info->fLabel.len = slen;
			break;
		case SLIM_TKID_HTAT_value:
			out_info->fDefaultValue.s = s; out_info->fDefaultValue.len = slen;
			break;
		case SLIM_TKID_HTAT_disabled:
			out_info->fDisabled = slim_true;
			break;
		case SLIM_TKID_HTAT_selected:
			out_info->fDefaultSelected = slim_true;
			break;
		default:
			/* Ugh!: other attributes .... */
			break;
		}
	}
}

static void
THTMLPageMaker_ReadOPTGROUPInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info)
{
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen;

	TPageInputInfo_Initialize(out_info, in_outline_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline( self)));
	out_info->fInputType = SLIM_PAGEINPUT_OPTGROUP;
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_label:
			out_info->fLabel.s = s; out_info->fLabel.len = slen;
			break;
		case SLIM_TKID_HTAT_disabled:
			out_info->fDisabled = slim_true;
			break;
		default:
			/* Ugh!: other attributes, readonly .... */
			break;
		}
	}
}

slim_bool
THTMLPageMaker_OpenFORM(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageForm form;
	slim_char *s, *action_s, *accept_s;
	TOutlineNameID *id;
	slim_int  slen, action_len, accept_len, chset;
	slim_bool result = slim_false;
	TPageOutline *outline = THTMLPageMaker_PageOutline(self);
	TCharSetInfo *charset_info;

	SLIM_PTR_UNINITIALIZE(action_s);
	SLIM_PTR_UNINITIALIZE(accept_s);

	action_len = -1;
	accept_len = 0;
	slim_memset(&form, 0, sizeof(TPageForm));
	form.fAcceptCharSet = TPageOutline_OriginalCharSet(outline); /* default, use content original charset */
	form.fMethod = SLIM_CONTENT_METHOD_GET; /* default method is GET */
	form.fPostEncoding = SLIM_CONTENT_POST_URLENCODED; /* default encoding is urlencodec */
	form.fOutlinePix = in_box_pix;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_action:
			action_s = s;
			action_len = slen;
			break;
		case SLIM_TKID_HTAT_name:
			form.fFormName = String_NewSS(s, slen);
			if(!form.fFormName)
				goto error_exit;
			break;
		case SLIM_TKID_HTAT_id:
			form.fFormID = String_NewSS(s, slen);
			if(!form.fFormID)
				goto error_exit;
			break;
		case SLIM_TKID_HTAT_target:
			form.fTarget = FixedString_NewSS(s, slen);
			if(!form.fTarget)
				goto error_exit;
			break;
		case SLIM_TKID_HTAT_method:
			form.fMethod = (slim_short)(slim_ss_istreq_ss(s, slen, SLIM_SS("post")) ?
								SLIM_CONTENT_METHOD_POST : SLIM_CONTENT_METHOD_GET);
			break;
		case SLIM_TKID_HTAT_enctype:
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("application/x-www-form-urlencoded")))
				form.fPostEncoding = SLIM_CONTENT_POST_URLENCODED;
			else if (slim_ss_istreq_ss(s, slen, SLIM_SS("text/plain")))
				form.fPostEncoding = SLIM_CONTENT_POST_PLAINTEXT;
			else if (slim_ss_istreq_ss(s, slen, SLIM_SS("multipart/form-data")))
				form.fPostEncoding = SLIM_CONTENT_POST_MULTIPART;
			break;
		case SLIM_TKID_HTAT_accept:
			accept_s = s;
			accept_len = slen;
			break;
		case SLIM_TKID_HTAT_accept_charset:
			charset_info = slim_www_read_accept_charset(s, slen, TPageOutline_ContentStringCharSet(outline));
			if (charset_info)
				form.fAcceptCharSet = charset_info->fBase.fID;
			break;
		}
	}
	/* check consistency, if method is GET, always urlencoded */
	if (form.fMethod == SLIM_CONTENT_METHOD_GET) {
		form.fPostEncoding = SLIM_CONTENT_POST_URLENCODED;
	}
	if ((form.fTarget == slim_nil) && TNetDoc_BaseTarget(self->fBase.fNetDoc)) {
		form.fTarget = FixedString_NewFS(TNetDoc_BaseTarget(self->fBase.fNetDoc));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if(!form.fTarget)
			goto error_exit;
#endif
	}
	if (action_len >= 0) {
		chset = TPageOutline_ContentStringCharSet(outline);
		form.fActionURL = slim_www_make_html_cdata_fstring(action_s, action_len, self->fBase.fPane, chset, chset, SLIM_CDATAFMT_CASE_URL);
		if(!form.fActionURL)
			goto error_exit;
	} else {
		/* if action is not specified, use URL of base or itself */
		form.fActionURL = URLString_NewSS(slim_nil, 0);
		if(!form.fActionURL)
			goto error_exit;
	}
	if (accept_len > 0) {
		form.fAccept = String_NewSS(accept_s, accept_len);
		if(!form.fAccept)
			goto error_exit;
	}
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		goto exit;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	
	form.fEditorElement = in_box->uElement.fBase.fEditorElement;
	if (in_box->uFormElement.fPageForm == slim_pix_nil) {
		in_box->uFormElement.fPageForm = TPageDepot_NewPageForm(THTMLPageMaker_PageDepot(self), &form);
		if (in_box->uFormElement.fPageForm == slim_pix_nil)
			goto exit;
	}

	result = slim_true;
	goto exit;

error_exit:
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
exit:
	if (form.fActionURL)
		TURLString_Delete(form.fActionURL);
	if (form.fFormName)
		TString_Delete(form.fFormName);
	if (form.fFormID)
		TString_Delete(form.fFormID);
	if (form.fTarget)
		TFixedString_Delete(form.fTarget);
	if (form.fAccept)
		TString_Delete(form.fAccept);
	return result;
}

#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
static void
THTMLPageMaker_GetInputFormatCSS(THTMLPageMaker *self, TElementStyle *in_style, slim_int *out_restric)
{
	TElementStyleReader reader;
	slim_int input_restrict;
	
	TElementStyleReader_Locate(&reader, in_style, THTMLPageMaker_ElementStyleClass(self));
	input_restrict = TElementStyleReader_InputFormatCSS(&reader);
	TElementStyleReader_Unlocate(&reader);
	switch (input_restrict) {
		
	case SLIM_STYLE_ENUM_NONE:
		{
			/*[CEA-2014-A]as defined in [Req. 5.4.1.j]. The default
				value is Oalpha-numericP. */
			input_restrict = SLIM_STYLE_ENUM_ALPHA_NUMERIC;
		}
		break;
	case SLIM_STYLE_ENUM_NUMERIC:
		
		break;
	case SLIM_STYLE_ENUM_ALPHA_NUMERIC:
		
		break;
	}

	*out_restric = input_restrict;
	return ;

}
#endif
static TFixedString
THTMLPageMaker_GetInputFormat(THTMLPageMaker *self, TElementStyle *in_style, slim_bool *out_required)
{
	TFixedString input_format = slim_nil;
	slim_int input_required, min_len;
	TElementStyleReader reader;

	TElementStyleReader_Locate(&reader, in_style, THTMLPageMaker_ElementStyleClass(self));
	input_required = TElementStyleReader_InputRequired(&reader);
	TElementStyleReader_InputFormat(&reader, &input_format);
	TElementStyleReader_Unlocate(&reader);
	switch (input_required) {
	case SLIM_STYLE_ENUM_NONE:
		*out_required = slim_false;
		if (input_format) {
			min_len = slim_www_minimum_input_len(TFixedString_Lock(input_format), TFixedString_Length(input_format));
			TFixedString_Unlock(input_format);

			if (min_len > 0)
				*out_required = slim_true;
		}
		break;
	case SLIM_STYLE_ENUM_TRUE:
		*out_required = slim_true;
		break;
	case SLIM_STYLE_ENUM_FALSE:
		*out_required = slim_false;
		break;
	}
	return input_format;
}

static slim_bool
THTMLPageMaker_NewOrChainPageInput(THTMLPageMaker *self, THTMLBox *in_box, TPageInputInfo *in_info)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	slim_bool recall;

	if (in_box->uInputElement.fPageInput == slim_pix_nil) {
		in_box->uInputElement.fPageInput = TPageDepot_NewPageInput(depot, in_info);
		if (in_box->uInputElement.fPageInput == slim_pix_nil)
			return slim_false;
		recall = slim_true;
		if (in_box->uElement.fBase.fFlag & SLIM_OUTLINEITEM_BY_SCRIPT) {
			recall = slim_false;
		}
	} else {
		TPageDepot_UpdatePageInput(depot, in_box->uInputElement.fPageInput, in_info);
		recall = slim_false;
	}
	TPageDepot_ChainPageInput(depot, in_box->uInputElement.fPageInput, in_info, recall);
	return slim_true;
}

static slim_bool
THTMLPageMaker_NewOrChainPageOutput(THTMLPageMaker *self, THTMLBox *in_box, TPageOutputInfo *in_info)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	
	if (in_box->uOutputElement.fPageOutput == slim_pix_nil) {
		in_box->uOutputElement.fPageOutput = TPageDepot_NewPageOutput(depot, in_info);
		if (in_box->uOutputElement.fPageOutput == slim_pix_nil)
			return slim_false;
	} else {
		TPageDepot_UpdatePageOutput(depot, in_box->uOutputElement.fPageOutput, in_info);
	}
	TPageDepot_ChainPageOutput(depot, in_box->uOutputElement.fPageOutput, in_info);
	return slim_true;
}

static slim_pix
THTMLPageMaker_BindLabelElement(THTMLPageMaker *self, slim_pix in_element_pix)
{
	TPageEditor *editor;
	TPageDepot *depot;
	TEditorItem_Element *item;
	TPageEventListener_Label *listener;
	slim_pix element_pix, listener_pix;

	editor = TPageMaker_PageEditor(self);
	depot = TPageMaker_PageDepot(self);
	element_pix = TPageEditor_ParentItem(editor, in_element_pix);
	while (element_pix != slim_pix_nil && element_pix != editor->fElementRoot) {
		item = TPageEditor_LocateItem(editor, element_pix);
		if (item->fEventTarget) {
			listener_pix = TPageDepot_FindEventListenerByType(depot, item->fEventTarget,
								slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_LABEL);
			if (listener_pix != slim_pix_nil) {
				listener = TPageDepot_LocateItem(depot, listener_pix);
				if (listener->fName == slim_nil &&
					listener->fControlElement == slim_pix_nil)
					listener->fControlElement = in_element_pix;
				TPageDepot_UnlocateItem(depot, listener_pix);
				TPageEditor_UnlocateItem(editor, element_pix);
				return element_pix;
			}
		}
		TPageEditor_UnlocateItem(editor, element_pix);
		element_pix = TPageEditor_ParentItem(editor, element_pix);
	}
	return slim_pix_nil;
}

slim_bool
THTMLPageMaker_DoOpenINPUT(THTMLPageMaker *self, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style, TPageInputInfo *in_info)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageEditor *editor;
	slim_pix listener_pix, event_target_pix, page_input_pix;
	TPageDepot *depot;
	TString alt_text, form_accept = slim_nil;
	TPageInput *page_input;
	TPageImageInput *page_imageinput;
	TPageEventTarget *event_target;
	TFixedString input_format = slim_nil;
	TPageForm *page_form;
	slim_bool ok;
	slim_int off, len;
	slim_char *s;
	slim_pix pix;
	THTMLBox *box;
	THTMLElementInfo *info;
	TPageOutline *outline;

	editor = TPageMaker_PageEditor(self);
	depot = THTMLPageMaker_PageDepot(self);

	/* special case, if type = hidden and value is not specified or incomplete, treat as "" */
	if (in_info->fInputType == SLIM_PAGEINPUT_HIDDEN) {
		if (in_info->fDefaultValue.s == slim_nil) {
			in_info->fDefaultValue.s = SLIM_T("");
			in_info->fDefaultValue.len = 0;
		}
	}
	SLIM_ASSERT(in_info->fInputType != SLIM_PAGEINPUT_TEXTAREA);
	SLIM_ASSERT(in_info->fInputType != SLIM_PAGEINPUT_SELECT);
	switch (in_info->fInputType){
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_NUMBER:
	case SLIM_PAGEINPUT_DATETIME:
	case SLIM_PAGEINPUT_DATE:
	case SLIM_PAGEINPUT_MONTH:
	case SLIM_PAGEINPUT_WEEK:
	case SLIM_PAGEINPUT_TIME:
	case SLIM_PAGEINPUT_DATETIME_LOCAL:
		if (in_info->fSize == 0)
			in_info->fSize = 20;	/* Ugh!: config */
		break;
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		break;
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_BUTTON:
		break;
	case SLIM_PAGEINPUT_FILE:
		if (in_info->fSize == 0)
			in_info->fSize = 20;	/* Ugh!: config */
		break;
	case SLIM_PAGEINPUT_HIDDEN:
		break;
	case SLIM_PAGEINPUT_IMAGE:
		break;
	default:
		break;
	}

	input_format = THTMLPageMaker_GetInputFormat(self, in_style, &in_info->fInputRequired);
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	THTMLPageMaker_GetInputFormatCSS(self,in_style,&in_info->fInputRestriction);
#endif
	if(input_format){
		in_info->fInputRestrictionArgs.s = TFixedString_Lock(input_format);
		in_info->fInputRestrictionArgs.len = TFixedString_Length(input_format);
	}
	if (!in_info->fAccept.len && in_info->fFormPix) {
		page_form = TPageDepot_LockItem(depot, in_info->fFormPix);
		if (page_form->fAccept) {
			in_info->fAccept.s = TString_Lock(page_form->fAccept);
			in_info->fAccept.len = TString_Length(page_form->fAccept);
			form_accept = page_form->fAccept;
		}
		TPageDepot_UnlockItem(depot, in_info->fFormPix);
	}

	if (!THTMLPageMaker_NewOrChainPageInput(self, in_box, in_info)) {
		if (input_format)
			TFixedString_Unlock(input_format);
		if (form_accept)
			TString_Unlock(form_accept);
		return slim_false;
	} else if (in_info->fInputType == SLIM_PAGEINPUT_IMAGE) {
		SLIM_ASSERT(in_box->uInputElement.fPageImage != slim_pix_nil);
		page_imageinput = TPageDepot_LocateItem(depot, in_box->uInputElement.fPageImage);
		SLIM_ASSERT(page_imageinput->fBase.fBase.fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT);
		page_imageinput->fPageInput = in_box->uInputElement.fPageInput;
		TPageDepot_UnlocateItem(depot, in_box->uInputElement.fPageImage);
	}

	/* check list attribute */
	pix = slim_pix_nil;
	outline = THTMLPageMaker_PageOutline(self);
	ok = TPageOutline_FindElementAttributeByTKID(outline, in_box_pix,
	SLIM_TKID_HTAT_list, SLIM_xxML_HTML, &off, &len);
	if (!ok) {
		goto check_list_attr_end;	/* not list attribute */
	}
	s = TPageOutline_LockContentString(outline, off);
	pix = TBrowserPane_GetElementByID(self->fBase.fPane, s, len, slim_nil);
					TPageOutline_UnlockContentString(outline);
	if(pix == slim_pix_nil) {
		goto check_list_attr_end;
	}
	box = THTMLPageMaker_LocateItem(self, pix);
	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	THTMLPageMaker_UnlocateItem(self, pix);
	if (info == SLIM_TOKEN_HTEL_datalist) {
		page_input = TPageDepot_LocateItem(depot, in_box->uInputElement.fPageInput);
		page_input->uInputCommon.fDataListPix = pix;
		TPageDepot_UnlocateItem(depot, in_box->uInputElement.fPageInput);
	}

check_list_attr_end:
	if (in_info->fInputType == SLIM_PAGEINPUT_HIDDEN) {
		/* special case, hidden */
		ok = TPageEditor_AddElement(editor, in_parent->uElement.fBase.fEditorElement,
			in_before_info->fElementPix, in_style, slim_nil, slim_true, &in_box->uElement.fBase.fEditorElement);
	} else if (in_info->fInputType != SLIM_PAGEINPUT_IMAGE) {
		ok = TPageEditor_AppendInputElement(editor, in_parent->uElement.fBase.fEditorElement,
			in_before_info, in_style, in_info,
			in_box->uInputElement.fPageInput, &in_box->uElement.fBase.fEditorElement);
	} else {
		/* special case, image input */
		ok = TPageEditor_AppendImageInputElement(editor, in_parent->uElement.fBase.fEditorElement,
			in_before_info, in_style,
			in_box->uInputElement.fPageImage, in_info, &in_box->uElement.fBase.fEditorElement);
		if (ok && in_info->fAlt.s) {
			alt_text = slim_www_make_html_cdata_string(in_info->fAlt.s, in_info->fAlt.len, self->fBase.fPane, in_info->fCharset, in_info->fCharset, SLIM_CDATAFMT_CASE_IMGALT);
			if (alt_text) {
				TPageDepot_SetImageAltText(depot, in_box->uInputElement.fPageImage, alt_text);
				TString_Delete(alt_text);
			}
			/* if memory error, ignore it */
		}
	}
		
	if (input_format)
		TFixedString_Unlock(input_format);
	if (form_accept)
		TString_Unlock(form_accept);
	
	if (!ok)
		return slim_false;

	/* for label element */
	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INLABEL) {
		state->fStateFlag &= ~ SLIM_HTMLMAKER_FORMAT_INLABEL;
		THTMLPageMaker_BindLabelElement(self, in_box->uElement.fBase.fEditorElement);
	}

	page_input_pix = in_box->uInputElement.fPageInput;
	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement,
		in_box_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;

	/* event target */
	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	if (in_info->fDisabled)
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLED;
	TPageDepot_UnlocateItem(depot, event_target_pix);

	listener_pix = slim_pix_nil;
	switch (in_info->fInputType){
	case SLIM_PAGEINPUT_RADIO:
		listener_pix = TPageDepot_FindEventListenerByType(depot,
			event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_RADIO);
		if (listener_pix == slim_pix_nil) {
			listener_pix = TPageDepot_NewRadioListener(depot, page_input_pix);
			if (listener_pix == slim_pix_nil)
				return slim_false;
			TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		}
		/* see checked (because value may be rememberd by history) */
		page_input = TPageDepot_LockItem(depot, page_input_pix);
		if (page_input->uCommon.fControlFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED)
			TPageDepot_SetRadioChecked(depot, page_input_pix);
		TPageDepot_UnlockItem(depot, page_input_pix);
		break;
	case SLIM_PAGEINPUT_CHECKBOX:
		listener_pix = TPageDepot_FindEventListenerByType(depot,
			event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_CHECKBOX);
		if (listener_pix == slim_pix_nil) {
			listener_pix = TPageDepot_NewCheckboxListener(depot, page_input_pix);
			if (listener_pix == slim_pix_nil)
				return slim_false;
			TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		}
		break;
	}
	
	/* pseudo :focus */
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix,
		SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, in_box->uElement.fStyle);
	if (listener_pix == slim_pix_nil)
		return slim_false;

	/* check display: none */
	if (TPageEditor_ElementBoxPix(editor, in_box->uElement.fBase.fEditorElement)) {
		/* image map */
		if (in_info->fInputType == SLIM_PAGEINPUT_IMAGE) {
			if (!THTMLPageMaker_AppendUseMapListener(self, in_box_pix, in_box))
				return slim_false;
			if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_ismap, slim_nil, slim_nil)){
				if (!THTMLPageMaker_AppendIsMapListener(self, in_box_pix, in_box))
					return slim_false;
			}
		}
	}

	if (in_info->fInputType == SLIM_PAGEINPUT_RADIO || in_info->fInputType == SLIM_PAGEINPUT_CHECKBOX) {
		listener_pix = TPageDepot_FindEventListener(depot, event_target_pix, SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT, SLIM_PAGEEVENT_TYPEID_CLICK);
		if (listener_pix != slim_pix_nil) {
			TPageDepot_UnchainItem(depot, listener_pix);
			TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		}
	}

	if (in_info->fAutofocus) {
		TBrowserPane *pane = TPageDepot_Pane(depot);
		TPageDepot_AutoClearFocus(depot);
		pane->fLastFocusedEventTarget = slim_pix_nil;
		pane->fAutofocusTarget = event_target_pix;
 	}
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	return slim_true;
}

slim_bool
THTMLPageMaker_OpenINPUT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageInputInfo input_info;
	slim_bool ok;
	slim_int accesskey;
	TPageDepot *depot;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadINPUTInfo(self, &reader, in_box_pix, &input_info);
	input_info.fFormPix = THTMLPageMaker_FindPageForm(self,
		in_box_pix, in_box->uInputElement.fPageInput, &input_info.fNextPageInputPix);
	/* -wap-accesskey: */
	accesskey = THTMLPageMaker_GetWapAccessKey(self, in_style);
	if (accesskey >= 0)
		input_info.fAccessKey = accesskey;
	ok = THTMLPageMaker_DoOpenINPUT(self, in_parent, in_before_info, in_box_pix, in_box, in_style, &input_info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	depot = THTMLPageMaker_PageDepot(self);
	/* ToDo: Check SLIM_E_NOMEM after merge 0260927 */
	TPageDepot_CheckInputValidity(depot, in_box->uInputElement.fPageInput);

	return ok;
}

slim_bool
THTMLPageMaker_OpenOUTPUT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
						 THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageOutputInfo output_info;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadOUTPUTInfo(self, &reader, in_box_pix, &output_info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	output_info.fFormPix = THTMLPageMaker_FindPageForm(self, in_box_pix, in_box->uOutputElement.fPageOutput, &output_info.fNextPageOutputPix);

	if (!THTMLPageMaker_NewOrChainPageOutput(self, in_box, &output_info)) {
		return slim_false;	}

	if (!TPageEditor_AppendElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement)) {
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

	return slim_true;
}

slim_bool
THTMLPageMaker_DoOpenTEXTAREA(THTMLPageMaker *self, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style, TPageInputInfo *in_info)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_pix event_target_pix, listener_pix;
	TPageEventTarget *event_target;
	TPageDepot *depot;
	TFixedString input_format;
	slim_bool ok;

	depot = THTMLPageMaker_PageDepot(self);
	state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT;

	in_info->fFormPix = THTMLPageMaker_FindPageForm(self,
		in_box_pix, in_box->uInputElement.fPageInput, &in_info->fNextPageInputPix);
	in_info->fSelectPix = slim_pix_nil;

	if(in_info->fRows == 0)
		in_info->fRows = THTMLPageMaker_BrowserPref(self)->fTextareaRows;
	if(in_info->fCols == 0)
		in_info->fCols = THTMLPageMaker_BrowserPref(self)->fTextareaCols;

	input_format = THTMLPageMaker_GetInputFormat(self, in_style, &in_info->fInputRequired);
	if(input_format){
		in_info->fInputRestrictionArgs.s = TFixedString_Lock(input_format);
		in_info->fInputRestrictionArgs.len = TFixedString_Length(input_format);
	}
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	THTMLPageMaker_GetInputFormatCSS(self,in_style,&in_info->fInputRestriction);
#endif

	if (!THTMLPageMaker_NewOrChainPageInput(self, in_box, in_info)) {
		if (input_format)
			TFixedString_Unlock(input_format);
		return slim_false;
	}

	ok = TPageEditor_AppendInputElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, in_info,
		in_box->uInputElement.fPageInput, &in_box->uElement.fBase.fEditorElement);
	
	if (input_format)
		TFixedString_Unlock(input_format);
	
	if (!ok)
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement,
		in_box_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;

	/* for label element */
	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INLABEL) {
		state->fStateFlag &= ~ SLIM_HTMLMAKER_FORMAT_INLABEL;
		THTMLPageMaker_BindLabelElement(self, in_box->uElement.fBase.fEditorElement);
	}

	/* event target */
	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	if (in_info->fDisabled)
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLED;
	TPageDepot_UnlocateItem(depot, event_target_pix);

	/* pseudo :focus */
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix,
		SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, in_box->uElement.fStyle);
	if (listener_pix == slim_pix_nil)
		return slim_false;

	if (in_info->fAutofocus) {
		TBrowserPane *pane = TPageDepot_Pane(depot);
		TPageDepot_AutoClearFocus(depot);
		pane->fLastFocusedEventTarget = slim_pix_nil;
		pane->fAutofocusTarget = event_target_pix;
	}

	/* ToDo: Check SLIM_E_NOMEM after merge 0260927 */
	TPageDepot_CheckInputValidity(depot, in_box->uInputElement.fPageInput);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTEXTAREA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageInputInfo input_info;
	slim_bool ok;
	slim_int accesskey;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadTEXTAREAInfo(self, &reader, in_box_pix, &input_info);
	/* -wap-accesskey: */
	accesskey = THTMLPageMaker_GetWapAccessKey(self, in_style);
	if (accesskey >= 0)
		input_info.fAccessKey = accesskey;
	ok = THTMLPageMaker_DoOpenTEXTAREA(self, in_parent, in_before_info, in_box_pix, in_box, in_style, &input_info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	return ok;
}

slim_bool
THTMLPageMaker_CloseTEXTAREA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_bool ok, need_value;
	slim_char *s;
	slim_int len, err;
	TString str;
	TPageInput_Common *page_input;

	depot = THTMLPageMaker_PageDepot(self);
	state->fStateFlag &= ~SLIM_HTMLMAKER_FORMAT_NOTEXT;

	if (depot->fClass->fFlag & SLIM_DEPOT_DISABLE_REMEMBER_FORM) {
		need_value = slim_true;
	} else {
		/* form value has been recalled if exists in history */
		page_input = TPageDepot_LocateItem(depot, in_box->uInputElement.fPageInput);
		need_value = (page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_VALUE_RECALLED) ? slim_false : slim_true;
		TPageDepot_UnlocateItem(depot, in_box->uInputElement.fPageInput);
	}

	/* CDATA of TEXTAREA if exists */
	outline = THTMLPageMaker_PageOutline(self);
	TPageOutline_NormalizeTextChildren(outline, in_box_pix);
	err = TPageOutline_CatTextChildren(outline, in_box_pix, &str, &len, SLIM_FLAG_NONE);
	/* SLIM_E_OK or SLIM_E_NOMEM or SLIM_E_NOTFOUND */
	if (err == SLIM_E_NOMEM)
		return slim_false;
	else if (err == SLIM_E_NOTFOUND)
		return slim_true;

	s = TString_Lock(str);
	ok = TPageEditor_AppendTextAreaText(TPageMaker_PageEditor(self), s, len, in_box->uInputElement.fPageInput, need_value);
	TString_Unlock(str);
	TString_Delete(str);
	if (ok && need_value)
		TPageDepot_RememberInputValue(depot, in_box->uInputElement.fPageInput);
	return ok;
}

void
HTMLPageMaker_GetPROGRESSValueMaxValue(slim_char *in_value, slim_int in_value_len, slim_double in_default_value, slim_double *out_value)
{
	slim_double value;

    if (!slim_depot_parse_string_html5_floatingpointnumber(in_value, in_value_len, &value))
		goto default_value;
	if (value < 0.0)
		goto default_value;

	*out_value = value;
	return;

default_value:
	*out_value = in_default_value;
	return;
}

static void
THTMLPageMaker_GetPROGRESSValueMax(THTMLPageMaker *self, THTMLBox *in_box, slim_double in_default_value, slim_int in_tkid, slim_double *out_value)
{
	slim_char *s;
	slim_int off, slen;

	*out_value = in_default_value;
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, in_tkid, &off, &slen)) {
		s = TPageOutline_LocateContentString(THTMLPageMaker_PageOutline(self), off);
		HTMLPageMaker_GetPROGRESSValueMaxValue(s, slen, in_default_value, out_value);
		TPageOutline_UnlocateContentString(THTMLPageMaker_PageOutline(self));
	}
}

slim_bool
THTMLPageMaker_OpenPROGRESS(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AddElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement, in_before_info->fElementPix, in_style, slim_nil, slim_true, &in_box->uElement.fBase.fEditorElement))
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

	return slim_true;
}

slim_bool
THTMLPageMaker_ClosePROGRESS(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	TPageDepot *depot;
    TPageProg *page_prog;
	slim_pix page_prog_pix;
	slim_double value, max;

	page_prog_pix = in_box->uProgElement.fPageProg;
	if (page_prog_pix == slim_pix_nil)
		return slim_true;
	depot = THTMLPageMaker_PageDepot(self);

    page_prog = TPageDepot_LocateItem(depot, page_prog_pix);
	page_prog->fFormPix = THTMLPageMaker_FindPageForm(self, in_box_pix, slim_pix_nil, slim_nil);
    TPageDepot_UnlocateItem(depot, page_prog_pix);

	if (!TPageEditor_AppendProgElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement, in_before_info, in_box_pix, page_prog_pix, &in_box->uElement.fBase.fEditorElement)) {
		return slim_false;
	}
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	THTMLPageMaker_GetPROGRESSValueMax(self, in_box, -1.0, SLIM_TKID_HTAT_value, &value);
	THTMLPageMaker_GetPROGRESSValueMax(self, in_box, 1.0, SLIM_TKID_HTAT_max, &max);
	/* if the parsed value was less than or equal to zero, then the maximum value of the progress bar is 1.0. */
	if (max <= 0.0) {
		max = 1.0;
	}
	TPageDepot_SetProgValueMax(depot, in_box->uProgElement.fPageProg, value, max);
	

	return slim_true;
}

slim_bool
THTMLPageMaker_OpenSELECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TOutlineAttributesReader reader;
	TPageInputInfo input_info;
	slim_pix event_target_pix;
	TPageEventTarget *event_target;
	TPageDepot *depot;
	slim_pix listener_pix;
	slim_int accesskey;
	slim_bool ok;

	depot = THTMLPageMaker_PageDepot(self);

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadSELECTInfo(self, &reader, in_box_pix, &input_info);
	/* -wap-accesskey: */
	accesskey = THTMLPageMaker_GetWapAccessKey(self, in_style);
	if (accesskey >= 0)
		input_info.fAccessKey = accesskey;
	input_info.fCols = 0; input_info.fRows = 0;
	input_info.fFormPix = THTMLPageMaker_FindPageForm(self,
		in_box_pix, in_box->uInputElement.fPageInput, &input_info.fNextPageInputPix);
	input_info.fSelectPix = slim_pix_nil;

	if (!THTMLPageMaker_NewOrChainPageInput(self, in_box, &input_info)) {
		THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
		return slim_false;
	}

	ok = TPageEditor_AppendInputElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &input_info,
		in_box->uInputElement.fPageInput, &in_box->uElement.fBase.fEditorElement);

	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!ok)
		return slim_false;

	/* for label element */
	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INLABEL) {
		state->fStateFlag &= ~ SLIM_HTMLMAKER_FORMAT_INLABEL;
		THTMLPageMaker_BindLabelElement(self, in_box->uElement.fBase.fEditorElement);
	}

	event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self), in_box->uElement.fBase.fEditorElement,
		in_box_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;

	/* event target */
	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	if (input_info.fDisabled)
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLED;
	TPageDepot_UnlocateItem(depot, event_target_pix);

	/* pseudo :focus */
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix,
		SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, in_box->uElement.fStyle);
	if (listener_pix == slim_pix_nil)
		return slim_false;

	state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_FORMAT_INSELECT;

	if (input_info.fAutofocus) {
		TBrowserPane *pane = TPageDepot_Pane(depot);
		TPageDepot_AutoClearFocus(depot);
		pane->fLastFocusedEventTarget = slim_pix_nil;
		pane->fAutofocusTarget = event_target_pix;
	}
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenDATALIST(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
						  THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	slim_bool ok;
	TPageInputInfo input_info;

	TPageInputInfo_Initialize(&input_info, in_box_pix,TPageOutline_ContentStringCharSet(THTMLPageMaker_PageOutline(self)));
	input_info.fInputType = SLIM_PAGEINPUT_DATALIST;
	if (!THTMLPageMaker_NewOrChainPageInput(self, in_box, &input_info)) {
		return slim_false;
	}

	ok = TPageEditor_AppendInputElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &input_info,
		in_box->uInputElement.fPageInput, &in_box->uElement.fBase.fEditorElement);
	state->fStateFlag |= SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_FORMAT_INDATALIST;

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return ok;
}

static slim_pix
THTMLPageMaker_FindAncestorDataListElement(THTMLPageMaker *self, slim_pix in_parent_pix, slim_pix in_opt_pix)
{
	slim_pix parent_pix, root_pix;
	slim_bool found;
	TOutlineItem *item;
	TPageOutline *outline;

	outline = TPageMaker_PageOutline(self);
	if (in_parent_pix != slim_pix_nil) {
		parent_pix = in_parent_pix;
	} else {
		parent_pix = TPageOutline_ParentItem(outline, in_opt_pix);
	}

	found = slim_false;
	root_pix = TPageOutline_Root(outline);
	while (parent_pix && (parent_pix != root_pix)) {
		item = TPageOutline_LocateItem(outline, parent_pix);
		if (TOutlineItem_IsHTMLElement(item)){
			if (TOutlineItem_GetHTMLElementInfo(item)->fBase.fID == SLIM_TKID_HTEL_datalist) {
				found = slim_true;
				TPageOutline_UnlocateItem(outline, parent_pix);
				break;
			}
		}
		TPageOutline_UnlocateItem(outline, parent_pix);
		parent_pix = TPageOutline_ParentItem(outline, parent_pix);
	}
	
	if (found) {
		return parent_pix;
	} else {
		return slim_pix_nil;
	}
}

slim_bool
THTMLPageMaker_OpenOPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	slim_pix select_pix;

	select_pix = THTMLPageMaker_FindHTMLSelect(self, in_box_pix);
	if (select_pix == slim_pix_nil) {
		select_pix = THTMLPageMaker_FindAncestorDataListElement(self, in_parent_pix, in_box_pix);
		if (select_pix == slim_pix_nil) {
			return slim_true;
		}
	}

	if (!TPageEditor_AppendOptionElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		 in_before_info, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	return slim_true;
}

slim_bool
THTMLPageMaker_OpenOPTGROUP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageInputInfo info;
	slim_pix select_pix, select_element_pix;
	THTMLBox_InputElement *select;
	TPageInput_Select *page_select;
	TPageDepot *depot = TPageMaker_PageDepot(self);

	select_pix = THTMLPageMaker_FindHTMLSelect(self, in_box_pix);
	if (select_pix == slim_pix_nil) {
		select_pix = THTMLPageMaker_FindAncestorDataListElement(self, in_parent_pix, in_box_pix);
		if (select_pix == slim_pix_nil) {
			return slim_true;
		}
	}

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadOPTGROUPInfo(self, &reader, in_box_pix, &info);
	
	select = THTMLPageMaker_LocateItem(self, select_pix);
	select_element_pix = select->fBase.fEditorElement;
	info.fSelectPix = select->fPageInput;
	THTMLPageMaker_UnlocateItem(self, select_pix);
	info.fNextPageInputPix = THTMLPageMaker_FindNextOptionOptGroup(self,
		in_box_pix, select_pix, info.fSelectPix, in_box->uInputElement.fPageInput);

	page_select = TPageDepot_LocateItem(depot, info.fSelectPix);
	info.fFormPix = page_select->fFormPix;
	TPageDepot_UnlocateItem(depot, info.fSelectPix);

	if (!TPageEditor_AppendOptGroupElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &in_box->uElement.fBase.fEditorElement)) {
		THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
		return slim_false;
	}

	if (in_box->uInputElement.fPageInput == slim_pix_nil) {
		in_box->uInputElement.fPageInput = TPageDepot_NewPageOptGroup(depot, &info);
		if (in_box->uInputElement.fPageInput == slim_pix_nil) {
			THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
			return slim_false;
		}
	}
	TPageEditor_AppendOptGroupInfo(TPageMaker_PageEditor(self), &info, select_element_pix,
			in_box->uElement.fBase.fEditorElement, in_box->uInputElement.fPageInput);

	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);

	return slim_true;
}

slim_bool
THTMLPageMaker_CloseOPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	TOutlineAttributesReader reader;
	TPageInputInfo input_info;
	TString str, cdata_value;
	slim_int off, len, err;
	slim_bool recall, ok = slim_true;
	TPageDepot *depot;
	TPageInput_Select *page_input;
	slim_pix select_box_pix, option_pix, optgroup_pix, select_element_pix;
	THTMLBox *box;
	slim_int str_len;
	slim_bool is_datalist;
	depot = THTMLPageMaker_PageDepot(self);
	cdata_value = slim_nil;
	is_datalist = slim_false;

	select_box_pix = THTMLPageMaker_FindHTMLSelectAndOptGroup(self, in_box_pix, &optgroup_pix);
	if (select_box_pix == slim_pix_nil) {
		select_box_pix = THTMLPageMaker_FindAncestorDataListElement(self, in_parent_pix, in_box_pix);
		if (select_box_pix == slim_pix_nil) {
			return slim_true;
		}
		is_datalist = slim_true;
	}

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadOPTIONInfo(self, &reader, in_box_pix, &input_info);

	/* Read value attribute, if value is specified but no value is specified such as <option value> or <option value=>
	   treat as value=""
	 */
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_value, &off, &len)) {
		if (off == -1) {
			input_info.fDefaultValue.s = SLIM_T("");
			input_info.fDefaultValue.len = 0;
		}
	}

	box = THTMLPageMaker_LocateItem(self, select_box_pix);
	select_element_pix = box->uElement.fBase.fEditorElement;
	input_info.fSelectPix = box->uInputElement.fPageInput;
	THTMLPageMaker_UnlocateItem(self, select_box_pix);

	if (optgroup_pix != slim_pix_nil) {
		box = THTMLPageMaker_LocateItem(self, optgroup_pix);
		input_info.fOptGroupPix = box->uInputElement.fPageInput;
		THTMLPageMaker_UnlocateItem(self, optgroup_pix);
		input_info.fNextPageInputPix = THTMLPageMaker_FindNextOptionOptGroup(self,
			in_box_pix, optgroup_pix, input_info.fOptGroupPix, in_box->uInputElement.fPageInput);
	} else {
		input_info.fNextPageInputPix = THTMLPageMaker_FindNextOptionOptGroup(self,
			in_box_pix, select_box_pix, input_info.fSelectPix, in_box->uInputElement.fPageInput);
	}

	page_input = TPageDepot_LocateItem(depot, input_info.fSelectPix);
	input_info.fFormPix = page_input->fFormPix;
	TPageDepot_UnlocateItem(depot, input_info.fSelectPix);

	if (input_info.fDefaultValue.s) {
		cdata_value = slim_www_make_html_cdata_string(input_info.fDefaultValue.s, input_info.fDefaultValue.len, self->fBase.fPane, input_info.fCharset, input_info.fCharset, SLIM_CDATAFMT_CASE_INPUTVALUE);
		if (!cdata_value) {
			ok = slim_false;
			goto finish;
		}
		input_info.fDefaultValue.s = TString_Lock(cdata_value);
		input_info.fDefaultValue.len = TString_Length(cdata_value);
	}

	input_info.fInputType = SLIM_PAGEINPUT_OPTION;
	input_info.fCDATA.s = slim_nil;
	input_info.fCDATA.len = 0;

	TPageOutline_NormalizeTextChildren(TPageMaker_PageOutline(&self->fBase), in_box_pix);
	err = TPageOutline_CatTextChildrenZapSqueeze(TPageMaker_PageOutline(&self->fBase), in_box_pix, &str, &str_len);
	if (err == SLIM_E_NOMEM) {
		ok = slim_false;
		goto finish;
	}

	if (is_datalist) {	/* datalist */
		input_info.fCDATA.s = input_info.fDefaultValue.s;
		input_info.fCDATA.len = input_info.fDefaultValue.len;
	} else if (err == SLIM_E_OK) {
		input_info.fCDATA.s = TString_Lock(str);
		input_info.fCDATA.len = str_len;
	}

	if (in_box->uInputElement.fPageInput == slim_pix_nil) {
		in_box->uInputElement.fPageInput = TPageDepot_NewPageOption(depot, &input_info);
		recall = slim_true;
		if (in_box->uElement.fBase.fFlag & SLIM_OUTLINEITEM_BY_SCRIPT) {
			recall = slim_false;
		}
	} else {
		recall = slim_false;
	}
	if (in_box->uInputElement.fPageInput != slim_pix_nil) {
		TPageEditor_AppendOptionInfo(TPageMaker_PageEditor(self), &input_info, select_element_pix,
			in_box->uElement.fBase.fEditorElement, in_box->uInputElement.fPageInput, recall);
		ok = slim_true;
	} else {
		ok = slim_false;
	}

	if (err == SLIM_E_OK) {
		if (!is_datalist) {
			TString_Unlock(str);
		}
		TString_Delete(str);
	}
finish:
	if (cdata_value) {
		TString_Unlock(cdata_value);
		TString_Delete(cdata_value);
	}
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	if (!ok)
		return slim_false;

	/* remember selected item for onChange because mouse operation may change selection before set focus */
	page_input = TPageDepot_LockItem(depot, input_info.fSelectPix);
	if (input_info.fNextPageInputPix == slim_pix_nil) {
		page_input->fOptIndexCookie = page_input->fLength - 1;
	}
	option_pix = in_box->uInputElement.fPageInput;
	SLIM_ASSERT(option_pix);
	if (!is_datalist) {	/* for datalist, it is not need to call it */
		TPageDepot_RememberInputValue(depot, option_pix);
	}
	page_input->fOptIndexCookie = -1;
	TPageDepot_UnlockItem(depot, input_info.fSelectPix);

	return ok;
}

slim_bool
THTMLPageMaker_CloseSELECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	TPageDepot *depot = THTMLPageMaker_PageDepot(self);
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TPageInput_Select *select;

	state->fStateFlag &= ~(SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_FORMAT_INSELECT);

	if (TPageDepot_CheckInputNaturalSize(depot, in_box->uInputElement.fPageInput))
		TPageDepot_NotifyInputSizeFixed(depot, in_box->uInputElement.fPageInput);

	select = TPageDepot_LocateItem(depot, in_box->uInputElement.fPageInput);
	select->fControlFlag |= SLIM_PAGEINPUT_FLAG_SELECT_CLOSED;
	TPageDepot_UnlocateItem(depot, in_box->uInputElement.fPageInput);

	/* Don't remove this code. this code is for updating SLIM_PAGEINPUT_FLAG_INITIAL_SELECTED flag */
	TPageDepot_RememberInputValue(depot, in_box->uInputElement.fPageInput);

	return slim_true;
}

slim_bool
THTMLPageMaker_CloseDATALIST(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
						   THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;

	state->fStateFlag &= ~(SLIM_HTMLMAKER_FORMAT_NOTEXT|SLIM_HTMLMAKER_FORMAT_INDATALIST);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenBUTTON(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TOutlineAttributesReader reader;
	slim_pix event_target_pix, listener_pix;
	slim_int accesskey;
	TPageDepot *depot;
	TPageEditor *editor;
	TPageEventTarget *event_target;
	TPageInputInfo input_info;
	TEditorItem_Element *element;
	TElementStyleReader style_reader;
	slim_bool ok;

	depot = THTMLPageMaker_PageDepot(self);
	editor = TPageMaker_PageEditor(self);

	/* add input */
	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_ReadINPUTInfo(self, &reader, in_box_pix, &input_info);
	input_info.fFormPix = THTMLPageMaker_FindPageForm(self,
		in_box_pix, in_box->uInputElement.fPageInput, &input_info.fNextPageInputPix);

	/* -wap-accesskey: */
	accesskey = THTMLPageMaker_GetWapAccessKey(self, in_style);
	if (accesskey >= 0)
		input_info.fAccessKey = accesskey;

	 /* default value is submit */
	if ((input_info.fInputType != SLIM_PAGEINPUT_BUTTON) &&
		(input_info.fInputType != SLIM_PAGEINPUT_RESET))
		input_info.fInputType = SLIM_PAGEINPUT_SUBMIT;

	if (!THTMLPageMaker_NewOrChainPageInput(self, in_box, &input_info)) {
		THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
		return slim_false;
	}
	
	ok = TPageEditor_AppendInlineButtonElement(editor, in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement);

	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!ok)
		return slim_false;

	if (state->fStateFlag & SLIM_HTMLMAKER_FORMAT_INLABEL) {
		state->fStateFlag &= ~ SLIM_HTMLMAKER_FORMAT_INLABEL;
		THTMLPageMaker_BindLabelElement(self, in_box->uElement.fBase.fEditorElement);
	}

	element = TPageEditor_LocateItem(editor, in_box->uElement.fBase.fEditorElement);
	TElementStyleReader_Locate(&style_reader, &element->fCurrentStyle, THTMLPageMaker_ElementStyleClass(self));
	input_info.fPageFont = TElementStyleReader_PageFont(&style_reader);
	TElementStyleReader_Unlocate(&style_reader);
	TPageEditor_UnlocateItem(editor, in_box->uElement.fBase.fEditorElement);

	event_target_pix =
		TPageEditor_ElementEventTarget(editor, in_box->uElement.fBase.fEditorElement, in_box_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;
	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	event_target->fAccessKey = input_info.fAccessKey;
	event_target->fTabIndex = input_info.fTabIndex;
	if (event_target->fTabIndex > 0)
		(depot->fTabIndexTargets)++;
	if (input_info.fDisabled)
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLED;
	event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_BUTTON|SLIM_PAGEEVENT_TARGET_INCLUDESELF;
	if(TPageDepot_CheckFlag(depot, SLIM_DEPOT_DISABLE_USERACTION)){
		event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
	}
	TPageDepot_UnlocateItem(depot, event_target_pix);

	/* pseudo :focus */
	listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix,
		SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR|
		SLIM_PAGELISTENER_ACCEPT_MOUSEDOWN|SLIM_PAGELISTENER_ACCEPT_MOUSEUP|
		SLIM_PAGELISTENER_ACCEPT_MOUSEOUT,
		in_box->uElement.fStyle);
	if (listener_pix == slim_pix_nil)
		return slim_false;
	
	if (input_info.fAutofocus) {
		TBrowserPane *pane = TPageDepot_Pane(depot);
		TPageDepot_AutoClearFocus(depot);
		pane->fLastFocusedEventTarget = slim_pix_nil;
		pane->fAutofocusTarget = event_target_pix;
 	}
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}
