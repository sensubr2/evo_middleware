/*
	slim_depot_form.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/hphdr.h>

void
TPageInputInfo_Initialize(TPageInputInfo *self, slim_pix in_outline_pix, slim_int in_charset)
{
	slim_memset(self, 0, sizeof(TPageInputInfo));
	self->fOutlinePix = in_outline_pix;
	self->fInputType = SLIM_PAGEINPUT_TEXT;	/* default is TEXT */
	self->fCharset = in_charset;
	self->fMaxLength = -1;
	self->fColor = SLIM_COLOR_BLACK; /* Ugh!: initial value */
	self->fBackgroundColor = SLIM_COLOR_TRANSPARENT; /* Ugh!: initial value */
	self->fDirection = SLIM_STYLE_ENUM_LTR; /* Ugh!: initial value */
	self->fUnicodeBidi = SLIM_STYLE_ENUM_NORMAL; /* Ugh!: initial value */
}

slim_pix
TPageDepot_NewPageForm(TPageDepot *self, TPageForm *in_form)
{
	slim_pix pix;
	TPageForm *form;

	pix = TPageDepot_NewItem(self, sizeof(TPageForm));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	form = TPageDepot_LockItem(self, pix);
	slim_memset(form, 0, sizeof(TPageForm));
	if (in_form) {
		if (in_form->fActionURL) {
			form->fActionURL = FixedString_NewFS(in_form->fActionURL);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!form->fActionURL)
				goto error_exit;
#endif
		}
		if (in_form->fFormName) {
			form->fFormName = String_NewTS(in_form->fFormName);
			if (!form->fFormName)
				goto error_exit;
		}
		if (in_form->fFormID) {
			form->fFormID = String_NewTS(in_form->fFormID);
			if (!form->fFormID)
				goto error_exit;
		}
		if (in_form->fTarget) {
			form->fTarget = FixedString_NewFS(in_form->fTarget);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!form->fTarget)
				goto error_exit;
#endif
		}
		if (in_form->fAccept) {
			form->fAccept = String_NewTS(in_form->fAccept);
			if (!form->fAccept)
				goto error_exit;
		}
		form->fAcceptCharSet = in_form->fAcceptCharSet;
		form->fMethod = in_form->fMethod;
		form->fPostEncoding = in_form->fPostEncoding;
		form->fOutlinePix = in_form->fOutlinePix;
		form->fEditorElement = in_form->fEditorElement;
	}
	TPageDepot_UnlockItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageFormList, pix);
	return pix;
	
 error_exit:
	if (form->fActionURL)
		TFixedString_Delete(form->fActionURL);
	if (form->fFormName)
		TString_Delete(form->fFormName);
	if (form->fFormID)
		TString_Delete(form->fFormID);
	if (form->fTarget)
		TFixedString_Delete(form->fTarget);
	if (form->fAccept)
		TString_Delete(form->fAccept);
	TPageDepot_UnlockItem(self, pix);
	TPageDepot_RemoveItem(self, pix);
	return slim_pix_nil;
}

slim_bool
TPageDepot_SetFormName(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len)
{
	TString name;
	TPageForm *page_form;

	if (in_str) {
		name = String_NewSS(in_str, in_len);
		if (!name)
			return slim_false;
	} else {
		name = slim_nil;
	}

	page_form = TPageDepot_LocateItem(self, in_pix);
	if (page_form->fFormName)
		TString_Delete(page_form->fFormName);
	page_form->fFormName = name;
	TPageDepot_UnlocateItem(self, in_pix);
	return slim_true;
}

slim_bool
TPageDepot_SetFormTarget(TPageDepot *self, slim_pix in_form_pix, slim_char *in_s, slim_int in_len)
{
	TFixedString target;
	TNetDoc *netdoc;
	TPageForm *page_form;

	if (in_s) {
		target = FixedString_NewSS(in_s, in_len);
		if (!target)
			return slim_false;
	} else {
		netdoc = TPageDepot_NetDoc(self);
		target = TNetDoc_BaseTarget(netdoc);
		if (target) {
			target = FixedString_NewFS(target);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!target)
				return slim_false;
#endif
		}
	}
	page_form = TPageDepot_LocateItem(self, in_form_pix);
	if (page_form->fTarget)
		TFixedString_Delete(page_form->fTarget);
	page_form->fTarget = target;
	TPageDepot_UnlocateItem(self, in_form_pix);
	return slim_true;
}

slim_bool
TPageDepot_SetFormAction(TPageDepot *self, slim_pix in_form_pix, slim_char *in_s, slim_int in_len)
{
	TFixedString action;
	TPageForm *page_form;

	action = FixedString_NewSS(in_s, in_len);
	if (!action)
		return slim_false;

	page_form = TPageDepot_LocateItem(self, in_form_pix);
	if (page_form->fActionURL)
		TFixedString_Delete(page_form->fActionURL);
	page_form->fActionURL = action;
	TPageDepot_UnlocateItem(self, in_form_pix);
	return slim_true;
}

void
TPageDepot_SetFormMethod(TPageDepot *self, slim_pix in_form_pix, slim_int in_method)
{
	TPageForm *page_form;

	page_form = TPageDepot_LocateItem(self, in_form_pix);
	page_form->fMethod = (slim_short)in_method;
	TPageDepot_UnlocateItem(self, in_form_pix);
}

void
TPageDepot_SetFormPostEncoding(TPageDepot *self, slim_pix in_form_pix, slim_int in_encoding)
{
	TPageForm *page_form;

	page_form = TPageDepot_LocateItem(self, in_form_pix);
	page_form->fPostEncoding = (slim_short)in_encoding;
	TPageDepot_UnlocateItem(self, in_form_pix);
}

void
TPageDepot_SetFormAcceptCharset(TPageDepot *self, slim_pix in_form_pix, slim_int in_accept_charset)
{
	TPageForm *page_form;

	page_form = TPageDepot_LocateItem(self, in_form_pix);
	page_form->fAcceptCharSet = in_accept_charset;
	TPageDepot_UnlocateItem(self, in_form_pix);
}

static void
TPageDepot_FormInputNum(TPageDepot *self, slim_pix in_form_pix, slim_pix in_page_input_pix,
						slim_int *out_form, slim_int *out_input)
{
	/* get form_num and input_num to recover value from history */
	slim_pix pix;

	*out_form = 0;
	*out_input = 0;

	if (in_form_pix == slim_pix_nil){
		in_form_pix = TPageDepot_FirstChild(self, self->fPageFormList);
	} else {
		pix = TPageDepot_FirstChild(self, self->fPageFormList);
		while (pix && (pix != in_form_pix)) {
			(*out_form)++;
			pix = TPageDepot_NextItem(self, pix);
		}
	}
	pix = TPageDepot_FirstChild(self, in_form_pix);
	while (pix && (pix != in_page_input_pix)) {
		(*out_input)++;
		pix = TPageDepot_NextItem(self, pix);
	}
}

slim_int
TPageDepot_MakePageFormActionURL(TPageDepot *self, slim_pix in_pix, TURLString *out_url, slim_int *out_charset)
{
	TPageForm *form;
	slim_char *s;
	slim_int len, err;
	TBrowserPane *pane;
	TPageOutline *outline;

	/* fActionURL */
	form = TPageDepot_LockItem(self, in_pix);
	s = TFixedString_Lock(form->fActionURL);
	len = TFixedString_Length(form->fActionURL);
	pane = self->fPane;
	outline = TBrowserPane_PageOutline(pane);
	SLIM_ASSERT(outline);
	err = slim_www_make_html_url_nocdata(TNetDoc_BaseURL(TBrowserPane_NetDoc(pane)), s, len,
		TPageOutline_ContentStringCharSet(outline), TPageOutline_OriginalCharSet(outline),
		&TBrowserPane_Browser(pane)->fURLSchemeInfoClass, out_url, out_charset);
	TFixedString_Unlock(form->fActionURL);
	TPageDepot_UnlockItem(self, in_pix);
	return err;
}

TString
TPageDepot_MakeButtonText(TPageDepot *self, slim_int in_type, slim_int in_chset)
{
	static SLIM_ROM slim_char label_submit_ja[] = {
		0x90, 0x01, 0x4F, 0xE1 }; /* UTF-16BE */
	static SLIM_ROM slim_char label_reset_ja[] = {
		0x30, 0xEA, 0x30, 0xBB, 0x30, 0xC3, 0x30, 0xC8 }; /* UTF-16BE */
	static SLIM_ROM slim_char label_submit_en[] = "Submit";
	static SLIM_ROM slim_char label_reset_en[] = "Reset";
	slim_int langset, written_len;
	slim_char buffer[20];
	slim_split_ss ss;

	if(in_chset == SLIM_CHARSET_UNKNOWN)
		langset = SLIM_I18N_LANGSET_WESTERN;
	else
		langset = CharSetInfo_GetItem(in_chset)->fLangSet;

	if (!TBrowserPane_AWSGetButtonLabel(self->fPane, in_type, in_chset, &ss.s, &ss.len)) {
		/* default label name */
		switch(langset){
		case SLIM_I18N_LANGSET_JAPANESE:
			if(in_type == SLIM_PAGEINPUT_RESET){
				SLIM_SPLIT_SS_SET(ss, (slim_char *)label_reset_ja, sizeof(label_reset_ja));
			}else{
				SLIM_SPLIT_SS_SET(ss, (slim_char *)label_submit_ja, sizeof(label_submit_ja));
			}
			written_len = CharSet_Convert(buffer, &ss, in_chset, SLIM_CHARSET_UTF_16BE);
			SLIM_SPLIT_SS_SET(ss, buffer, written_len);
			break;
		default:
			if(in_type == SLIM_PAGEINPUT_RESET){
				SLIM_SPLIT_SS_SET(ss, (slim_char *)label_reset_en, sizeof(label_reset_en));
			}else{
				SLIM_SPLIT_SS_SET(ss, (slim_char *)label_submit_en, sizeof(label_submit_en));
			}
			break;
		}
	}
	return String_NewSS(ss.s, ss.len);
}

void
TPageDepot_InitAWSControlInfo(TPageDepot *self, slim_pix in_pix, TPageInputInfo *in_info,
	TAWSControlInfo *out_aws_info)
{
	TBrowserWindow *window;
	TPageFont *page_font;
	TPageInput *page_input;
	TPageInput_OptGroup *optgroup;
	slim_pix page_font_pix, optgroup_pix;

	window = self->fPane->fBrowserWindow;

	slim_memset(out_aws_info, 0, sizeof(TAWSControlInfo));
	out_aws_info->fPageInputPix = in_pix;
	out_aws_info->fAWSPane = self->fPane->fAWSPane;
	out_aws_info->fAWSWindow = window->fAWSWindow;

	page_input = TPageDepot_LockItem(self, in_pix);
	out_aws_info->fInputType = page_input->uCommon.fInputType;
	out_aws_info->fFormPix = page_input->uCommon.fFormPix;
	out_aws_info->fName = page_input->uCommon.fName;	/* just reference, so no need to free it */
	out_aws_info->fText = page_input->uCommon.fValue;	/* just reference, so no need to free it */
	out_aws_info->fCharset = page_input->uCommon.fCharset;
	out_aws_info->fColor = page_input->uCommon.fColor;
	out_aws_info->fBackgroundColor = page_input->uCommon.fBackgroundColor;

	out_aws_info->fReadonly = (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_READONLY) ? slim_true : slim_false;
	out_aws_info->fDisabled = (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED) ? slim_true : slim_false;
	out_aws_info->fChecked = (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED) ? slim_true : slim_false;
		/* may be remenberd by history */
	out_aws_info->fSelected = (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED) ? slim_true : slim_false;
		/* may be remenberd by history */
	out_aws_info->fMultiple = (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_MULTIPLE) ? slim_true : slim_false;
	out_aws_info->fInputRequired = (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_INPUT_REQUIRED) ? slim_true : slim_false;

	if (in_info) {
		page_font_pix = in_info->fPageFont;
		if (page_font_pix) {
			page_font = TPageDepot_LocateItem(self, page_font_pix);
			out_aws_info->fAWSFont = page_font->fAWSFont;
			TPageDepot_UnlocateItem(self, page_font_pix);
		}
		out_aws_info->fInputRestriction = in_info->fInputRestriction;
		out_aws_info->fMode = slim_www_style_to_aws_mode(in_info->fDirection, in_info->fUnicodeBidi);
	}

	switch (page_input->uCommon.fInputType) {
	case SLIM_PAGEINPUT_FILE:
		out_aws_info->fAccept = page_input->uFile.fAccept;	/* just reference, so no need to free it */
		/* through */
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_HIDDEN:
		out_aws_info->fSize = page_input->uString.fSize;
		out_aws_info->fMaxLength = page_input->uString.fMaxLength;
		out_aws_info->fInputRestrictionArgs = page_input->uString.fInputRestrictionArgs;	/* just reference, so no need to free it */
		if (page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXTAREA) {
			out_aws_info->fRows = page_input->uTextArea.fRows;
			out_aws_info->fCols = page_input->uTextArea.fCols;
		}
		break;
	case SLIM_PAGEINPUT_SELECT:
		out_aws_info->fSize = page_input->uSelect.fSize;
		out_aws_info->fRows = page_input->uSelect.fLength;
		if (out_aws_info->fSize == 0) {
			if (out_aws_info->fMultiple)
				out_aws_info->fSize = TPageDepot_BrowserPref(self)->fMultipleSelectDefaultSize;
			else
				out_aws_info->fSize = TPageDepot_BrowserPref(self)->fSingleSelectDefaultSize;
		}
		break;
	case SLIM_PAGEINPUT_OPTION:
		out_aws_info->fCDATA = page_input->uOption.fCDATA;	/* just reference, so no need to free it */
		/* through */
	case SLIM_PAGEINPUT_OPTGROUP:
		out_aws_info->fLabel = page_input->uSelectItem.fLabel;	/* just reference, so no need to free it */
		optgroup_pix = TPageDepot_ParentItem(self, in_pix);
		optgroup = TPageDepot_LocateItem(self, optgroup_pix);
		if (optgroup->fInputType == SLIM_PAGEINPUT_OPTGROUP) {
			out_aws_info->fOptGroupPix = optgroup_pix;
			out_aws_info->fAWSOptGroup = optgroup->fAWSOptGroup;
		} else {
			SLIM_ASSERT(optgroup->fInputType == SLIM_PAGEINPUT_SELECT);
			out_aws_info->fOptGroupPix = slim_pix_nil;
			out_aws_info->fAWSOptGroup = slim_nil;
		}
		TPageDepot_UnlocateItem(self, optgroup_pix);
		break;
	}
	if (page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXT || page_input->uCommon.fInputType == SLIM_PAGEINPUT_PASSWORD ||
		page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXTAREA) {
		out_aws_info->fInputModeValue = page_input->uString.fInputModeValue;	/* just reference, so no need to free it */
	}
	TPageDepot_UnlockItem(self, in_pix);
}

void
TPageDepot_InitAWSNextSelectItemInfo(TPageDepot *self, slim_pix in_next_page_input_pix,
									 slim_pix in_holder_pix, slim_pix in_select_pix,
									 TAWSNextSelectItemInfo *out_next_info)
{
	TDepotTreeTraverse trav;
	TPageInput *input;
	slim_pix pix;
	slim_int dir;
	slim_bool visited_parent;

	out_next_info->fOptGroupPix = out_next_info->fOptionPix = slim_pix_nil;
	out_next_info->fAWSOptGroup = slim_nil;
	out_next_info->fOptionIndex = -1;
	out_next_info->fOptionIsDescendantOfParent = slim_false;

	if (in_next_page_input_pix == slim_pix_nil)
		return;

	visited_parent = slim_false;
	TDepotTreeTraverse_Initialize(&trav, in_next_page_input_pix, SLIM_DOWN);
	do {
		TDepotTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
		if (pix == in_holder_pix) {
			SLIM_ASSERT(dir == SLIM_UP);
			visited_parent = slim_true;
		}
		if (dir != SLIM_DOWN)
			continue;

		input = TPageDepot_LocateItem(self, pix);
		switch (input->uCommon.fInputType) {
		case SLIM_PAGEINPUT_OPTION:
			if (out_next_info->fOptionPix == slim_pix_nil) {
				out_next_info->fOptionPix = pix;
				out_next_info->fOptionIndex = TPageDepot_OptionIndex(self, pix);
				out_next_info->fOptionIsDescendantOfParent = visited_parent ? slim_false : slim_true;
			}
			break;
		case SLIM_PAGEINPUT_OPTGROUP:
			if (out_next_info->fOptGroupPix == slim_pix_nil
				&& input->uOptGroup.fAWSOptGroup != slim_nil
				&& !visited_parent) {
				out_next_info->fOptGroupPix = pix;
				out_next_info->fAWSOptGroup = input->uOptGroup.fAWSOptGroup;
			}
			break;
		default:
			break;
		}
		TPageDepot_UnlocateItem(self, pix);

		if (out_next_info->fOptionPix != slim_pix_nil)
			break;
	} while (!TDepotTreeTraverse_Visited(&trav, in_select_pix, SLIM_UP));
}

slim_pix
TPageDepot_NewPageInput(TPageDepot *self, TPageInputInfo *in_info)
{
	slim_pix pix;
	TString name, value, default_value, rest, accept, inputmode;
	TPageInput *page_input;
	slim_int cdata_mode, size;

	name = value = default_value = rest = accept = inputmode = slim_nil;
	
	switch(in_info->fInputType) {
	case SLIM_PAGEINPUT_TEXT:	size = sizeof(TPageInput_Text);	break;
	case SLIM_PAGEINPUT_PASSWORD:	size = sizeof(TPageInput_Password);	break;
	case SLIM_PAGEINPUT_TEXTAREA:	size = sizeof(TPageInput_TextArea);	break;
	case SLIM_PAGEINPUT_HIDDEN:	size = sizeof(TPageInput_Hidden);	break;
	case SLIM_PAGEINPUT_FILE:	size = sizeof(TPageInput_File);	break;
	case SLIM_PAGEINPUT_SUBMIT:	size = sizeof(TPageInput_Submit);	break;
	case SLIM_PAGEINPUT_RESET:	size = sizeof(TPageInput_Reset);	break;
	case SLIM_PAGEINPUT_BUTTON:	size = sizeof(TPageInput_Button);	break;
	case SLIM_PAGEINPUT_IMAGE:	size = sizeof(TPageInput_Image);	break;
	case SLIM_PAGEINPUT_CHECKBOX:	size = sizeof(TPageInput_CheckBox);	break;
	case SLIM_PAGEINPUT_RADIO:	size = sizeof(TPageInput_Radio);	break;
	case SLIM_PAGEINPUT_SELECT:	size = sizeof(TPageInput_Select);	break;
	default: SLIM_ASSERT(slim_false); return slim_pix_nil;
	}
	pix = TPageDepot_NewItem(self, size);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	if (in_info->fName.s){
		name = slim_www_make_html_cdata_string(in_info->fName.s, in_info->fName.len, self->fPane, in_info->fCharset, in_info->fCharset, SLIM_CDATAFMT_CASE_INPUTNAME);
		if (name == slim_nil)
			goto error_exit;
	}
	if (in_info->fInputType == SLIM_PAGEINPUT_FILE) {
		value = slim_nil;
	} else if (in_info->fDefaultValue.s){
		switch(in_info->fInputType){
		case SLIM_PAGEINPUT_PASSWORD:
		case SLIM_PAGEINPUT_TEXT:
		case SLIM_PAGEINPUT_SUBMIT:
		case SLIM_PAGEINPUT_RESET:
		case SLIM_PAGEINPUT_BUTTON:
			cdata_mode = SLIM_CDATAFMT_CASE_INPUTTEXT;
			break;
		default:
			cdata_mode = SLIM_CDATAFMT_CASE_INPUTVALUE;
			break;
		}
		value = slim_www_make_html_cdata_string(in_info->fDefaultValue.s, in_info->fDefaultValue.len, self->fPane, in_info->fCharset, in_info->fCharset, cdata_mode);
		if (value == slim_nil)
			goto error_exit;
		switch(in_info->fInputType) {
		case SLIM_PAGEINPUT_PASSWORD: /* single-line text */
		case SLIM_PAGEINPUT_TEXT:
			TString_Remove(value, SLIM_INTERNAL_NEWLINE);
			break;
		}
	} else {
		if ((in_info->fInputType == SLIM_PAGEINPUT_SUBMIT) || (in_info->fInputType == SLIM_PAGEINPUT_RESET)) {
			value = TPageDepot_MakeButtonText(self, in_info->fInputType, in_info->fCharset);
			if (value == slim_nil)
				goto error_exit;
		} else if ((in_info->fInputType == SLIM_PAGEINPUT_RADIO) || (in_info->fInputType == SLIM_PAGEINPUT_CHECKBOX)) {
			value = String_NewCS(SLIM_T("on"));
			if (value == slim_nil)
				goto error_exit;
		}
	}
	if (value != slim_nil) {
		default_value = String_NewTS(value);
		if (default_value == slim_nil)
			goto error_exit;
	}
	switch(in_info->fInputType) {
	case SLIM_PAGEINPUT_FILE:
		if (in_info->fAccept.s) {
			accept = String_NewSS(in_info->fAccept.s, in_info->fAccept.len);
			if (accept == slim_nil)
				goto error_exit;
		}
		/* through */
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_TEXTAREA:
		if (in_info->fInputRestrictionArgs.s){
			rest = String_NewSS(in_info->fInputRestrictionArgs.s, in_info->fInputRestrictionArgs.len);
			if (rest == slim_nil)
				goto error_exit;
		}
		break;
	}
	if (in_info->fInputType == SLIM_PAGEINPUT_TEXT || in_info->fInputType == SLIM_PAGEINPUT_PASSWORD || in_info->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
		if (in_info->fInputModeValue.s != slim_nil) {
			inputmode = String_NewSS(in_info->fInputModeValue.s, in_info->fInputModeValue.len);
			if (inputmode == slim_nil) {
				goto error_exit;
			}
		}
	}

	/* set info */
	page_input = TPageDepot_LockItem(self, pix);
	page_input->uCommon.fInputFlag = SLIM_FLAG_NONE;
	page_input->uCommon.fOutlinePix = in_info->fOutlinePix;
	page_input->uCommon.fFormPix = in_info->fFormPix;
	page_input->uCommon.fInputType = in_info->fInputType;
	page_input->uCommon.fAWSControl = slim_nil;
	page_input->uCommon.fCharset = in_info->fCharset;
	page_input->uCommon.fValue = value;
	page_input->uCommon.fDefaultValue = default_value;
	page_input->uCommon.fName = name;
	page_input->uCommon.fColor = in_info->fColor;
	page_input->uCommon.fBackgroundColor = in_info->fBackgroundColor;
	page_input->uReplaced.fWidth = -1;
	page_input->uReplaced.fHeight = -1;
	page_input->uReplaced.fNaturalWidth = -1;
	page_input->uReplaced.fNaturalHeight = -1;
	switch(in_info->fInputType) {
	case SLIM_PAGEINPUT_FILE:
		page_input->uFile.fAccept = accept;
		/* through */
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_TEXTAREA:
		page_input->uString.fSize = in_info->fSize;
		page_input->uString.fMaxLength = in_info->fMaxLength;
		page_input->uString.fInputRestrictionArgs = rest;
		if (in_info->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
			page_input->uTextArea.fRows = in_info->fRows;
			page_input->uTextArea.fCols = in_info->fCols;
		}
		break;
	case SLIM_PAGEINPUT_SELECT:
		page_input->uSelect.fSize = in_info->fSize;
		page_input->uSelect.fOptIndexCookie = -1;
		break;
	}
	if (in_info->fInputType == SLIM_PAGEINPUT_TEXT || in_info->fInputType == SLIM_PAGEINPUT_PASSWORD || in_info->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
		if (inputmode != slim_nil) {
			page_input->uString.fInputModeValue = inputmode;
		}
	}

	if(TPageDepot_CheckFlag(self, SLIM_DEPOT_DISABLE_USERACTION)){
		in_info->fReadonly = slim_true;
		in_info->fDisabled = slim_true;
	}
		
	if (in_info->fReadonly)
		page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_READONLY;
	if (in_info->fDisabled)
		page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_DISABLED;

	if (in_info->fDefaultChecked)
		page_input->uCommon.fInputFlag |= (SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED|SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED);
	if (in_info->fMultiple)
		page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_MULTIPLE;
	if (in_info->fInputRequired)
		page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_INPUT_REQUIRED;

	TPageDepot_UnlockItem(self, pix);
	
	return pix;

error_exit:
	if (name) TString_Delete(name);
	if (value) TString_Delete(value);
	if (default_value) TString_Delete(default_value);
	if (rest) TString_Delete(rest);
	if (accept) TString_Delete(accept);
	if (inputmode) TString_Delete(inputmode);
	TPageDepot_RemoveItem(self, pix);
	return slim_pix_nil;
}

slim_bool
TPageDepot_SetInputName(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len)
{
	TString name;
	TPageInput_Common *page_input;

	/* Ugh!: see TPageDepot_NewPageInput() */
	if (in_str) {
		name = String_NewSS(in_str, in_len);
		if (!name)
			return slim_false;
	} else {
		name = slim_nil;
	}

	page_input = TPageDepot_LocateItem(self, in_pix);
	if (page_input->fName)
		TString_Delete(page_input->fName);
	page_input->fName = name;
	TPageDepot_UnlocateItem(self, in_pix);
	return slim_true;
}

slim_bool
TPageDepot_SetInputSize(TPageDepot *self, slim_pix in_pix, slim_int in_size)
{
	TPageInput *page_input;
	slim_bool need_resize;
#ifdef SLIM_CONFIG_USE_HBBTV
	slim_bool isselect = slim_false;
#endif

	page_input = TPageDepot_LocateItem(self, in_pix);
	switch(page_input->uCommon.fInputType) {
	case SLIM_PAGEINPUT_FILE:
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
		need_resize = (page_input->uString.fSize != in_size);
		page_input->uString.fSize = in_size;
		break;
	case SLIM_PAGEINPUT_SELECT:
		need_resize = (page_input->uSelect.fSize != in_size);
		page_input->uSelect.fSize = in_size;
#ifdef SLIM_CONFIG_USE_HBBTV
		isselect = slim_true;
#endif
		break;
	default:
		need_resize = slim_false;
		break;
	}
	TPageDepot_UnlocateItem(self, in_pix);
#ifdef SLIM_CONFIG_USE_HBBTV
	if (need_resize && !isselect)
#else
	if (need_resize)
#endif
		need_resize = TPageDepot_CheckInputNaturalSize(self, in_pix);
	return need_resize;
}

slim_bool
TPageDepot_SetInputColsRows(TPageDepot *self, slim_pix in_pix, slim_bool in_which, slim_int in_value)
{
	TPageInput *page_input;
	slim_bool need_resize;

	page_input = TPageDepot_LocateItem(self, in_pix);
	switch(page_input->uCommon.fInputType) {
	case SLIM_PAGEINPUT_TEXTAREA:
		if (in_which) {
			need_resize = (page_input->uTextArea.fCols != in_value);
			page_input->uTextArea.fCols = in_value;
		} else {
			need_resize = (page_input->uTextArea.fRows != in_value);
			page_input->uTextArea.fRows = in_value;
		}
		break;
	default:
		need_resize = slim_false;
		break;
	}
	TPageDepot_UnlocateItem(self, in_pix);
	if (need_resize)
		need_resize = TPageDepot_CheckInputNaturalSize(self, in_pix);
	return need_resize;
}

void
TPageDepot_UpdatePageInput(TPageDepot *self, slim_pix in_page_input_pix, TPageInputInfo *in_info)
{
	TPageInput *page_input, *select;

	page_input = TPageDepot_LocateItem(self, in_page_input_pix);
	page_input->uCommon.fFormPix = in_info->fFormPix;
	page_input->uCommon.fColor = in_info->fColor;
	page_input->uCommon.fBackgroundColor = in_info->fBackgroundColor;
	switch (page_input->uCommon.fInputType) {
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_OPTGROUP:
		page_input->uSelectItem.fSelectPix = in_info->fSelectPix;
		page_input->uSelectItem.fOptGroupPix = in_info->fOptGroupPix;
		if (in_info->fSelectPix != slim_pix_nil) {
			select = TPageDepot_LocateItem(self, in_info->fSelectPix);
			page_input->uCommon.fAWSControl = select->uCommon.fAWSControl;
			TPageDepot_UnlocateItem(self, in_info->fSelectPix);
		}
		break;
	}
	TPageDepot_UnlocateItem(self, in_page_input_pix);
}

void
TPageDepot_NewControl(TPageDepot *self, slim_pix in_page_input_pix, TPageInputInfo *in_info)
{
	TAWSInterface *awsif;
	TAWSControlInfo aws_info;
	TPageInput *page_input;
	TPageInputValue input_value;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	if (in_info->fInputType != SLIM_PAGEINPUT_HIDDEN && in_info->fInputType != SLIM_PAGEINPUT_IMAGE) {
		awsif = TPageDepot_AWSIF(self);
		TPageDepot_InitAWSControlInfo(self, in_page_input_pix, in_info, &aws_info);

		SLIM_LOG_FUNCENTER(AWS, NewControl, 0, (""));
		page_input->uCommon.fAWSControl = (*awsif->fNewControlProc)(&aws_info);
		SLIM_LOG_FUNCEXIT(("ans=%d", page_input->uCommon.fAWSControl));
		if (page_input->uCommon.fAWSControl) {
			input_value.fValueType = SLIM_PAGEINPUT_STYLE_NATURALSIZE;
			input_value.u.fNaturalSize.fAWSControlInfo = &aws_info;
			if (TBrowserPane_AWSGetControlValue(self->fPane, page_input->uCommon.fAWSControl, &input_value)) {
				page_input->uReplaced.fWidth = page_input->uReplaced.fNaturalWidth = input_value.u.fNaturalSize.fWidth;
				page_input->uReplaced.fHeight = page_input->uReplaced.fNaturalHeight = input_value.u.fNaturalSize.fHeight;
			} else {
				page_input->uReplaced.fWidth = page_input->uReplaced.fNaturalWidth = 0;
				page_input->uReplaced.fHeight = page_input->uReplaced.fNaturalHeight = 0;
			}
		} else {
			TBrowser_PostError(TPageDepot_Browser(self), SLIM_BROWSER_ERROR_TYPE_APP, slim_nil,
				SLIM_BROWSER_ERROR_NOMEMORY_AWS, slim_nil, SLIM_BROWSER_ERROR_AWS_CONTROL);
		}
	} else {
		page_input->uCommon.fAWSControl = slim_nil;
	}
	if (!page_input->uCommon.fAWSControl) {
		page_input->uReplaced.fWidth = page_input->uReplaced.fNaturalWidth =
			page_input->uReplaced.fHeight = page_input->uReplaced.fNaturalHeight = 0;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
}

slim_bool
TPageDepot_CalcInputNaturalSize(TPageDepot *self, slim_pix in_pix, TAWSControlInfo *in_info)
{
	TPageInput *page_input;
	TPageInputValue input_value;
	slim_bool need_resize = slim_false;

	page_input = TPageDepot_LockItem(self, in_pix);
	input_value.fValueType = SLIM_PAGEINPUT_STYLE_NATURALSIZE;
	input_value.u.fNaturalSize.fAWSControlInfo = in_info;
	if (page_input->uCommon.fAWSControl &&
		TBrowserPane_AWSGetControlValue(self->fPane, page_input->uCommon.fAWSControl, &input_value)) {
		if (page_input->uReplaced.fNaturalWidth != input_value.u.fNaturalSize.fWidth
				|| page_input->uReplaced.fNaturalHeight != input_value.u.fNaturalSize.fHeight)
			need_resize = slim_true;

		page_input->uReplaced.fWidth = page_input->uReplaced.fNaturalWidth = input_value.u.fNaturalSize.fWidth;
		page_input->uReplaced.fHeight = page_input->uReplaced.fNaturalHeight = input_value.u.fNaturalSize.fHeight;
	}
	TPageDepot_UnlockItem(self, in_pix);
	return need_resize;
}

slim_bool
TPageDepot_CheckInputNaturalSize(TPageDepot *self, slim_pix in_page_input_pix)
{
	TAWSControlInfo aws_info;
	TPageFont *page_font;
	TPageEditor *editor;
	TPageInput_Common *page_input;
	TEditorItem_Element *element;
	TElementStyleClass *style_class;
	TElementStyleReader style_reader;
	TOutlineItem_Element *item;
	slim_int style_width, style_height, unit;
	slim_pix page_font_pix, element_pix = slim_pix_nil;
	slim_bool need_resize;

	editor = TPageDepot_PageEditor(self);

	page_input = TPageDepot_LocateItem(self, in_page_input_pix);
	if (page_input->fOutlinePix != slim_pix_nil) {
		item = TPageOutline_LocateItem(TPageDepot_PageOutline(self), page_input->fOutlinePix);
		element_pix = item->fEditorElement;
		TPageOutline_UnlocateItem(TPageDepot_PageOutline(self), page_input->fOutlinePix);
	}
	TPageDepot_UnlocateItem(self, in_page_input_pix);
	if (element_pix == slim_pix_nil)
		return slim_false;

	style_class = TPageEditor_ElementStyleClass(editor);
	element = TPageEditor_LocateItem(editor, element_pix);
	TElementStyleReader_Locate(&style_reader, &element->fCurrentStyle, style_class);
	page_font_pix = TElementStyleReader_PageFont(&style_reader);
	style_width = TElementStyleReader_Width(&style_reader, &unit);
	if (style_width != -1 && unit == SLIM_STYLE_UNIT_PERCENT)
		style_width = -1;
	style_height = TElementStyleReader_Height(&style_reader, &unit);
	if (style_height != -1 && unit == SLIM_STYLE_UNIT_PERCENT)
		style_height = -1;
	TElementStyleReader_Unlocate(&style_reader);
	TPageEditor_UnlocateItem(editor, element_pix);

	TPageDepot_InitAWSControlInfo(self, in_page_input_pix, slim_nil, &aws_info);
	if (page_font_pix) {
		page_font = TPageDepot_LocateItem(self, page_font_pix);
		aws_info.fAWSFont = page_font->fAWSFont;
		TPageDepot_UnlocateItem(self, page_font_pix);
	}
	need_resize = TPageDepot_CalcInputNaturalSize(self, in_page_input_pix, &aws_info);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if (style_width != -1 && style_height != -1)
		return slim_false;
#endif
	return need_resize;
}

void
TPageDepot_NotifyInputSizeFixed(TPageDepot *self, slim_pix in_page_input_pix)
{
	slim_pix inline_pix, para_pix, element_pix = slim_pix_nil;
	TOutlineItem_Element *item;
	TPageInput_Common *page_input;
	TEditorItem_Inline *inline_item;
	TEditorItem_Input *input;
	slim_int y, rdx, rdy, dummy;
	TPageEditor *editor;

	editor = TPageDepot_PageEditor(self);

	page_input = TPageDepot_LocateItem(self, in_page_input_pix);
	if (page_input->fOutlinePix != slim_pix_nil) {
		item = TPageOutline_LocateItem(TPageDepot_PageOutline(self), page_input->fOutlinePix);
		element_pix = item->fEditorElement;
		TPageOutline_UnlocateItem(TPageDepot_PageOutline(self), page_input->fOutlinePix);
	}
	TPageDepot_UnlocateItem(self, in_page_input_pix);
	if (!element_pix)
		return;

	inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
	if (!inline_pix)
		return;
	inline_item = TPageEditor_LocateItem(editor, inline_pix);
	para_pix = TPageEditor_ParentItem(editor, inline_item->fParagraphItem);
	input = TPageEditor_LocateItem(editor, inline_item->fParagraphItem);
	SLIM_ASSERT(input->fType->fID == SLIM_EDITOR_TYPEID_INPUT);
	y = input->fRect.fY;
	TPageEditor_InlineRelativeOffsetToParagraph(editor, inline_pix, &rdx, &rdy);
	y += rdy;
	dummy = 0;
	TPageEditor_UnlocateItem(editor, inline_item->fParagraphItem);
	TPageEditor_UnlocateItem(editor, inline_pix);
	TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
	TPageEditor_RequestReformatPartial(editor, para_pix, y);
}

void
TPageDepot_ChainPageInput(TPageDepot *self, slim_pix in_page_input_pix, TPageInputInfo *in_info, slim_bool in_recall)
{
	TAWSControlInfo aws_info;
	TAWSNextSelectItemInfo next_info;
	TPageInput *page_input;
	TPageInput_Select *select;
	slim_pix form_pix, input_pix, holder_pix;
	slim_int form_num, input_num, opt_num;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);

	form_pix = page_input->uCommon.fFormPix;
	if (form_pix == slim_pix_nil)
		form_pix = TPageDepot_FirstChild(self, self->fPageFormList);
	switch (in_info->fInputType) {
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_OPTGROUP:
		if (page_input->uSelectItem.fOptGroupPix != slim_pix_nil)
			holder_pix = page_input->uSelectItem.fOptGroupPix;
		else
			holder_pix = page_input->uSelectItem.fSelectPix;
		input_pix = page_input->uSelectItem.fSelectPix;
		TPageDepot_InitAWSNextSelectItemInfo(self,
			in_info->fNextPageInputPix, holder_pix, in_info->fSelectPix, &next_info);
		break;
	default:
		holder_pix = form_pix;
		input_pix = in_page_input_pix;
		break;
	}
	if (in_info->fNextPageInputPix)
		TPageDepot_ChainChildBefore(self, holder_pix, in_info->fNextPageInputPix, in_page_input_pix);
	else
		TPageDepot_ChainChildLast(self, holder_pix, in_page_input_pix);

	if (in_info->fInputType == SLIM_PAGEINPUT_OPTION) {
		select = TPageDepot_LocateItem(self, in_info->fSelectPix);
		select->fLength++;
		if (in_info->fNextPageInputPix) {
			opt_num = TPageDepot_OptionIndex(self, in_page_input_pix);
		} else {
			opt_num = select->fLength - 1;
		}
		TPageDepot_UnlocateItem(self, in_info->fSelectPix);
	} else {
		opt_num = 0;
	}

	if (in_recall && !(self->fClass->fFlag & SLIM_DEPOT_DISABLE_REMEMBER_FORM)) {
		TPageDepot_FormInputNum(self, form_pix, input_pix, &form_num, &input_num);
		if (TBrowserHistory_RecallFormValue(&self->fPane->fBrowserWindow->fHistory,
			self->fPane, page_input, form_num, input_num, opt_num)) {
			page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_VALUE_RECALLED;
		}
	}

	switch (in_info->fInputType) {
	case SLIM_PAGEINPUT_OPTION:
		if (page_input->uCommon.fAWSControl) {
			TPageDepot_InitAWSControlInfo(self, in_page_input_pix, in_info, &aws_info);
			if (!TBrowserPane_AWSAddSelectItem(self->fPane, page_input->uCommon.fAWSControl, &aws_info, &next_info)) {
				TBrowser_PostError(TPageDepot_Browser(self), SLIM_BROWSER_ERROR_TYPE_APP, slim_nil,
						SLIM_BROWSER_ERROR_NOMEMORY_AWS, slim_nil, SLIM_BROWSER_ERROR_AWS_CONTROL);
			}
		}
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
		SLIM_ASSERT(!in_recall);
		if (page_input->uCommon.fAWSControl) {
			TPageDepot_InitAWSControlInfo(self, in_page_input_pix, in_info, &aws_info);
			if (!TBrowserPane_AWSAddOptGroup(self->fPane,
				page_input->uCommon.fAWSControl, &aws_info, &next_info, &page_input->uOptGroup.fAWSOptGroup)) {
				TBrowser_PostError(TPageDepot_Browser(self), SLIM_BROWSER_ERROR_TYPE_APP, slim_nil,
						SLIM_BROWSER_ERROR_NOMEMORY_AWS, slim_nil, SLIM_BROWSER_ERROR_AWS_CONTROL);
			}
		}
		break;
	default:
		break;
	}

	TPageDepot_UnlockItem(self, in_page_input_pix);
}

slim_pix
TPageDepot_NextPageInputPix(TPageDepot *self, slim_pix in_page_input_pix, slim_pix in_parent_page_input_pix)
{
	if (in_parent_page_input_pix == slim_pix_nil)
		in_parent_page_input_pix = TPageDepot_FirstChild(self, self->fPageFormList);

	if (in_page_input_pix == slim_pix_nil) {
		return TPageDepot_FirstChild(self, in_parent_page_input_pix);
	} else {
		SLIM_ASSERT(TPageDepot_ParentItem(self, in_page_input_pix) == in_parent_page_input_pix);
		return TPageDepot_NextItem(self, in_page_input_pix);
	}
}

void
TPageDepot_UnchainPageInput(TPageDepot *self, slim_pix in_page_input_pix)
{
	TPageInput *page_input;
	TPageInput_Select *select;
	slim_int index;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch (page_input->uCommon.fInputType) {
	case SLIM_PAGEINPUT_OPTION:
		if (page_input->uCommon.fAWSControl) {
			index = TPageDepot_OptionIndex(self, in_page_input_pix);
			TBrowserPane_AWSRemoveSelectItem(self->fPane,
				page_input->uCommon.fAWSControl, in_page_input_pix, index);
		}
		if (page_input->uSelectItem.fSelectPix) {
			select = TPageDepot_LocateItem(self, page_input->uSelectItem.fSelectPix);
			select->fLength--;
			TPageDepot_UnlocateItem(self, page_input->uSelectItem.fSelectPix);
		}
		page_input->uCommon.fFormPix = slim_pix_nil;
		page_input->uCommon.fAWSControl = slim_nil;
		page_input->uSelectItem.fSelectPix = slim_pix_nil;
		page_input->uSelectItem.fOptGroupPix = slim_pix_nil;
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
		if (page_input->uCommon.fAWSControl && page_input->uOptGroup.fAWSOptGroup) {
			TBrowserPane_AWSRemoveOptGroup(self->fPane,
				page_input->uCommon.fAWSControl, in_page_input_pix, page_input->uOptGroup.fAWSOptGroup);
		}
		page_input->uCommon.fAWSControl = slim_nil;
		page_input->uCommon.fFormPix = slim_pix_nil;
		page_input->uSelectItem.fSelectPix = slim_pix_nil;
		page_input->uSelectItem.fOptGroupPix = slim_pix_nil;
		page_input->uOptGroup.fAWSOptGroup = slim_nil;
		break;
	default:
		TPageDepot_HidePageInput(self, in_page_input_pix);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);

	/* Ugh!: */
	TPageDepot_ChainChildLast(self, TPageDepot_FirstChild(self, self->fPageFormList), in_page_input_pix);
}

slim_pix
TPageDepot_NewPageOptGroup(TPageDepot *self, TPageInputInfo *in_info)
{
	TPageInput_OptGroup *page_input;
	TPageInput_Select *select;
	TString label;
	slim_pix pix;

	label = slim_nil;
	pix = slim_pix_nil;
	
	if (in_info->fLabel.s){
		label = String_NewSS(in_info->fLabel.s, in_info->fLabel.len);
		if (label == slim_nil)
			goto error_exit;
	}

	pix = TPageDepot_NewItem(self, sizeof(TPageInput_OptGroup));
	if (pix == slim_pix_nil)
		goto error_exit;

	/* set info */
	page_input = TPageDepot_LockItem(self, pix);
	page_input->fInputType = SLIM_PAGEINPUT_OPTGROUP;
	page_input->fInputFlag = SLIM_FLAG_NONE;
	page_input->fOutlinePix = in_info->fOutlinePix;
	page_input->fFormPix = in_info->fFormPix;
	page_input->fSelectPix = in_info->fSelectPix;
	page_input->fOptGroupPix = in_info->fOptGroupPix;
	page_input->fCharset = in_info->fCharset;
	page_input->fLabel = label;

	if (in_info->fDisabled)
		page_input->fInputFlag |= SLIM_PAGEINPUT_FLAG_DISABLED;

	select = TPageDepot_LocateItem(self, in_info->fSelectPix);
	page_input->fAWSControl = select->fAWSControl;
	TPageDepot_UnlocateItem(self, in_info->fSelectPix);

	TPageDepot_UnlockItem(self, pix);

	return pix;
	
error_exit:
	if (pix) TPageDepot_RemoveItem(self, pix);
	if (label) TString_Delete(label);
	return slim_false;

}

slim_pix
TPageDepot_NewPageOption(TPageDepot *self, TPageInputInfo *in_info)
{
	TPageInput_Option *page_input;
	TPageInput_Select *select;
	TString label, value, default_value, cdata;
	slim_pix pix;

	label = slim_nil; default_value = slim_nil; value = slim_nil; cdata = slim_nil;
	pix = slim_pix_nil;
	
	if (in_info->fLabel.s){
		label = String_NewSS(in_info->fLabel.s, in_info->fLabel.len);
		if (label == slim_nil)
			goto error_exit;
	}
	if (in_info->fDefaultValue.s){
		value = String_NewSS(in_info->fDefaultValue.s, in_info->fDefaultValue.len);
		if (value == slim_nil)
			goto error_exit;
		default_value = String_NewTS(value);
		if (default_value == slim_nil)
			goto error_exit;
	}
	cdata = String_NewSS(in_info->fCDATA.s, in_info->fCDATA.len);
	if (cdata == slim_nil)
		goto error_exit;

	pix = TPageDepot_NewItem(self, sizeof(TPageInput_Option));
	if (pix == slim_pix_nil)
		goto error_exit;

	/* set info */
	page_input = TPageDepot_LockItem(self, pix);
	page_input->fInputType = SLIM_PAGEINPUT_OPTION;
	page_input->fInputFlag = SLIM_FLAG_NONE;
	page_input->fOutlinePix = in_info->fOutlinePix;
	page_input->fFormPix = in_info->fFormPix;
	page_input->fSelectPix = in_info->fSelectPix;
	page_input->fOptGroupPix = in_info->fOptGroupPix;
	page_input->fCharset = in_info->fCharset;
	page_input->fLabel = label;
	page_input->fValue = value;
	page_input->fDefaultValue = default_value;
	page_input->fCDATA = cdata;

	if (in_info->fDisabled)
		page_input->fInputFlag |= SLIM_PAGEINPUT_FLAG_DISABLED;
	if (in_info->fDefaultSelected)
		page_input->fInputFlag |= (SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED|SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED);

	if (in_info->fSelectPix) {
		select = TPageDepot_LocateItem(self, in_info->fSelectPix);
		page_input->fAWSControl = select->fAWSControl;
		TPageDepot_UnlocateItem(self, in_info->fSelectPix);
	}

	TPageDepot_UnlockItem(self, pix);

	return pix;
	
error_exit:
	if (pix) TPageDepot_RemoveItem(self, pix);
	if (label) TString_Delete(label);
	if (value) TString_Delete(value);
	if (default_value) TString_Delete(default_value);
	if (cdata) TString_Delete(cdata);
	return slim_pix_nil;
}

void
TPageDepot_DeleteOption(TPageDepot *self, slim_pix in_optpix, slim_pix *out_pix)
{
	TPageInput_Option *opt;

	TPageDepot_UnchainPageInput(self, in_optpix);
	opt = TPageDepot_LocateItem(self, in_optpix);
	SLIM_ASSERT(opt->fInputType == SLIM_PAGEINPUT_OPTION);
	if(opt->fLabel)
		TString_Delete(opt->fLabel);
	if(opt->fValue)
		TString_Delete(opt->fValue);
	if(opt->fDefaultValue)
		TString_Delete(opt->fDefaultValue);
	if(opt->fCDATA)
		TString_Delete(opt->fCDATA);
	slim_memset(opt, 0, sizeof(TPageInput_Option)); /* Ugh!: */
	opt->fInputType = SLIM_PAGEINPUT_OPTION;
	TPageDepot_UnlocateItem(self, in_optpix);
	TPageDepot_UnchainItem(self, in_optpix);

	if(!out_pix){
		TPageDepot_RemoveItem(self, in_optpix);
	}else{
		/* just unchain */
		*out_pix = in_optpix;
	}
}

void
TPageDepot_HidePageInput(TPageDepot *self, slim_pix in_page_input)
{
	TPageInput_Common *page_input;
	TAWSInterface *awsif;
	TPageEditor *editor;

	editor = TPageDepot_PageEditor(self);
	if (editor->fCursorPageInputPix == in_page_input) {
		TPageEditor_ClearCursorContextShape(editor);
	}

	awsif = TPageDepot_AWSIF(self);
	page_input = TPageDepot_LockItem(self, in_page_input);
	if (page_input->fAWSControl){
		page_input->fInputFlag &= ~SLIM_PAGEINPUT_FLAG_VISIBLE_VIEWABLE;
		SLIM_LOG_FUNCENTER(AWS, ShowControl, page_input->fAWSControl, ("type=%d false", page_input->fInputType));
		(*awsif->fShowControlProc)
			(self->fPane->fAWSPane, slim_nil, page_input->fAWSControl, page_input->fInputType, slim_false);
		SLIM_LOG_FUNCEXIT((""));
	}
	TPageDepot_UnlockItem(self, in_page_input);
}

static void
TPageDepot_HidePageInputs(TPageDepot *self, slim_pix in_page_form)
{
	TPageOutline *outline;
	TOutlineItem_Element *item;
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageInput_Common *page_input;
	TAWSInterface *awsif;
	TPageEditor *editor;
	TPageLayout *layout;
	TRect r;
	slim_pix element_pix, inline_pix;

	outline = TPageDepot_PageOutline(self);
	editor = TPageDepot_PageEditor(self);
	layout = editor->fPageLayout;
	TPageLayout_ContentRect(layout, &r);
	TRect_Offset(&r, layout->fDisplayLeft, layout->fDisplayTop);
	awsif = TPageDepot_AWSIF(self);
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, in_page_form, &visit)){
		for (page_input = TDepotTree_VisitFirstChild(tree, &visit); page_input; page_input = TDepotTree_VisitNext(tree, &visit)){
			if (page_input->fAWSControl
				&& page_input->fOutlinePix != slim_pix_nil
				&& (page_input->fInputFlag & SLIM_PAGEINPUT_FLAG_VISIBLE_VIEWABLE)) {
				item = TPageOutline_LocateItem(outline, page_input->fOutlinePix);
				element_pix = item->fEditorElement;
				TPageOutline_UnlocateItem(outline, page_input->fOutlinePix);
				if (element_pix != slim_pix_nil) {
					inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
					if (inline_pix == slim_pix_nil
						|| !TPageEditor_ChildIsViewable(editor, inline_pix, &r)) {
						SLIM_LOG_FUNCENTER(AWS, ShowControl, page_input->fAWSControl, ("type=%d false", page_input->fInputType));
						(*awsif->fShowControlProc)(self->fPane->fAWSPane,
												   slim_nil, page_input->fAWSControl, page_input->fInputType, slim_false);
						SLIM_LOG_FUNCEXIT((""));
						page_input->fInputFlag &= ~SLIM_PAGEINPUT_FLAG_VISIBLE_VIEWABLE;
						if (editor->fCursorPageInputPix == TTreeVisit_CurrentPix(&visit)) {
							TPageEditor_ClearCursorContextShape(editor);
						}
					}
				}
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

void
TPageDepot_HidePageForms(TPageDepot *self)
{
	slim_pix pix;

	pix = TPageDepot_FirstChild(self, self->fPageFormList);
	while (pix){
		TPageDepot_HidePageInputs(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
}

static TString
TPageDepot_MakeConvertedStringSpecial(TPageDepot *self, TString in_arch_str, slim_int in_arch_charset, slim_int in_accept_charset, slim_int in_fmt_flag)
{
	slim_int accept_lang, chlen;
	slim_bool use_iso2022, invalid, ok;
	TString value_str;
	TStringFormatCookie format;
	TI18NCharLenInfo chleninfo;
	slim_split_ss ss[2], inval_ss;

	ss[0].len = TString_Length(in_arch_str);
	value_str = String_NewSS(slim_nil, ss[0].len);
	if(!value_str)
		return slim_nil;

	use_iso2022 = TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_accept_charset));
	accept_lang = CharSetInfo_GetLangSet(in_accept_charset);
	TI18NCharLenInfo_Init(&chleninfo, in_arch_charset);

	TString_ContinueFormat(value_str, &format, 0);
	ss[0].s = TString_Lock(in_arch_str);
	ss[1].s = ss[0].s;
	ss[1].len = 0;
	ok = slim_true;
	while(ss[0].len > 0) {
		chlen = slim_i18n_fastcharlen(ss[0].s, ss[0].len, &chleninfo);
		chlen = SLIM_ABS(chlen);
		invalid = slim_false;
		if(chlen == 1){
			if(use_iso2022){
				switch(ss[0].s[0]){
				case 0xA0: case 0x1B:
				case 0x0E: case 0x0F:
					invalid = slim_true;
					break;
				}
			}else{
				invalid = (ss[0].s[0] == 0xA0);
			}
		}else if(chlen == 0){
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, ss[0].len);
		}
		if(!invalid){
			ss[1].len += chlen;
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, chlen);
		}
		if(invalid || ss[0].len < 1){
			if(ss[1].len > 0){
				ok = TString_FormatConvertedSS(value_str, &format, ss[1].s, ss[1].len,
					in_accept_charset, in_arch_charset, slim_nil);
				if(!ok)
					break;
			}
			if(ss[0].len < 1)
				break;
		}
		if(invalid){
			if(use_iso2022 && ss[0].s[0] != 0xA0){
				ok = TString_FormatSS(value_str, &format, ss[0].s, chlen);
			}else if (accept_lang != SLIM_I18N_LANGSET_WESTERN &&
				  accept_lang != SLIM_I18N_LANGSET_UNIVERSAL){
				if(in_fmt_flag & SLIM_CDATAFORMAT_FLAG_PreserveNBSP){
					inval_ss.s = ss[0].s;
					inval_ss.len = chlen;
				}else{
					SLIM_SPLIT_SS_SET(inval_ss, SLIM_T(" "), 1);
				}
				ok = TString_FormatSS(value_str, &format, inval_ss.s, inval_ss.len);
			}else{
				ok = TString_FormatConvertedSS(value_str, &format, ss[0].s, chlen,
					in_accept_charset, SLIM_CHARSET_ISO_8859_1, slim_nil);
			}
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, chlen);
			ss[1].s = ss[0].s;
			ss[1].len = 0;
			if(!ok)
				break;
		}
	}

	TString_Unlock(in_arch_str);
	TString_EndFormat(value_str, &format);
	if(!ok){
		TString_Delete(value_str);
		return slim_nil;
	}
	return value_str;
}


static TString
TPageDepot_MakeConvertedString(TPageDepot *self, TString in_arch_str, slim_int in_accept_charset, slim_int in_preserv_flag)
{
	slim_int arch_charset, langset;
	slim_bool ok, has_invalid;
	TString value_str;
	TStringFormatCookie format;
	slim_split_ss ss[2];

	TPageOutline *outline = TPageDepot_PageOutline(self);
	arch_charset = TPageOutline_ContentStringCharSet(outline);
	langset = TPageOutline_ContentStringLangSet(outline);
	has_invalid = slim_false;
	/* convert text from arch_charset to original_charset in original_langset */
	if (langset != SLIM_I18N_LANGSET_WESTERN && langset != SLIM_I18N_LANGSET_UNIVERSAL) {
		/* rough counting */
		SLIM_SPLIT_SS_SET(ss[0], TString_Locate(in_arch_str), TString_Length(in_arch_str));
		if(TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_accept_charset))){
			has_invalid = slim_splbefore_delim(ss, SLIM_T("\xA0\x1B\x0E\x0F"));
		}else{
			has_invalid = slim_splbefore_char(ss, 0xA0);
		}
		TString_Unlocate(in_arch_str);
	}

	if (langset == SLIM_I18N_LANGSET_ANON
	    || (in_accept_charset == arch_charset && !has_invalid)) {
		return String_NewTS(in_arch_str);
	}

	if(!has_invalid){
		value_str = String_NewSS(slim_nil, TString_Length(in_arch_str));
		if(!value_str)
			return slim_nil;
		if(CharSetInfo_GetLangSet(in_accept_charset) == SLIM_I18N_LANGSET_UNIVERSAL)
			in_accept_charset = SLIM_CHARSET_UTF_8;

		TString_ContinueFormat(value_str, &format, 0);
		ok = TString_FormatConvertedSS(value_str, &format, TString_Lock(in_arch_str), TString_Length(in_arch_str),
					       in_accept_charset, arch_charset, slim_nil);
		TString_Unlock(in_arch_str);
		TString_EndFormat(value_str, &format);
		if(!ok){
			TString_Delete(value_str);
			return slim_nil;
		}
		return value_str;
	}
	
	return TPageDepot_MakeConvertedStringSpecial(self, in_arch_str, arch_charset, in_accept_charset, in_preserv_flag);
}

static slim_int
TPageDepot_GetCDATAFormatterFlag(TPageDepot *self, slim_int in_mode)
{
	TCDATAFormatter *fmt;

	fmt = &TPageDepot_NetDoc(self)->fContentParserStore.uContentParser.fCDATAFormatter;
	return TCDATAFormatter_Flag(fmt, in_mode);
}

struct TDepotTreeForeachOptAppendQueryArg {
	TPageDepot *fDepot;
	slim_bool fOK;
	slim_int fCharset;
	TString fName;
	slim_int fEncoding;
	TPostData fPostData;
};

static slim_int
DepotTree_ForeachOption_AppendQuery(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TString arch_str, value_str;
	TPageInputValue value;
	TPageInput_Option *input = (TPageInput_Option *)in_item;
	struct TDepotTreeForeachOptAppendQueryArg *arg = (struct TDepotTreeForeachOptAppendQueryArg *)in_arg;
	slim_int err;

	if(input->fInputType != SLIM_PAGEINPUT_OPTION)
		return SLIM_FOREACH_E_CONTINUE;

	arg->fOK = TPageDepot_GetInputValue(arg->fDepot, in_pix, &value);
	if(!arg->fOK){
		return SLIM_FOREACH_E_BREAK;
	}
		
	SLIM_ASSERT(value.fValueType == SLIM_PAGEINPUT_VALUE_SELECTED);
	if(!value.u.fOption.fSelected)
		return SLIM_FOREACH_E_CONTINUE;

	/* if OPTION has no value, use CDATA as submit value */
	if (input->fValue)
		arch_str = input->fValue;
	else if (input->fCDATA)
		arch_str = input->fCDATA;
	else
		arch_str = slim_nil;

	if(!arch_str)
		return SLIM_FOREACH_E_CONTINUE;
		
	value_str = TPageDepot_MakeConvertedString(arg->fDepot, arch_str, arg->fCharset,
		TPageDepot_GetCDATAFormatterFlag(arg->fDepot, SLIM_CDATAFMT_CASE_INPUTVALUE));

	if (!value_str) {
		arg->fOK = slim_false;
		return SLIM_FOREACH_E_BREAK;
	}

	err = TPostData_AppendData(arg->fPostData, TString_Lock(arg->fName), TString_Length(arg->fName), TString_Lock(value_str), TString_Length(value_str));
	TString_Unlock(arg->fName);
	TString_Unlock(value_str);
	arg->fOK = (err == SLIM_E_OK) ? slim_true : slim_false;
		
	TString_Delete(value_str);
	if(!arg->fOK)
		return SLIM_FOREACH_E_BREAK;
	return SLIM_FOREACH_E_CONTINUE;
}

static slim_bool
TPageDepot_CheckSpecialFileControlValue(TPageDepot *self, slim_char *in_str, slim_int in_len)
{
	if (!self->fClass->fCheckSpecialFileControlValueCallBack)
		return slim_false;
	return (*self->fClass->fCheckSpecialFileControlValueCallBack)(self, in_str, in_len);
}

static slim_bool
TPageDepot_CheckInputRestriction(TPageDepot *self, TPageInput *in_page_input, TPageInputValue *in_value)
{
	slim_bool result;
		
	result= slim_true;
	switch(in_page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_FILE:
		if ((in_page_input->uString.fInputFlag & SLIM_PAGEINPUT_FLAG_INPUT_REQUIRED) &&
			(TString_Length(in_value->u.fText.fText) == 0)) {
			TBrowser_PostError(self->fPane->fBrowserWindow->fApp, SLIM_BROWSER_ERROR_TYPE_PANE,
							   self->fPane, SLIM_BROWSER_ERROR_INPUT_REQUIRED, slim_nil, 0);
			return slim_false;
		}
		if (in_page_input->uString.fInputRestrictionArgs) {
			result = slim_www_check_input_format(in_value->u.fText.fText,
												   TString_Lock(in_page_input->uString.fInputRestrictionArgs),
												   TString_Length(in_page_input->uString.fInputRestrictionArgs), in_value->u.fText.fCharset);
			TString_Unlock(in_page_input->uString.fInputRestrictionArgs);
			
			/*  check input required, in order to determine the set of valid values of the input element. */
			if (TString_Length(in_value->u.fText.fText) == 0) {
				if (result && (in_page_input->uString.fInputFlag & SLIM_PAGEINPUT_FLAG_INPUT_REQUIRED)) {
					result = slim_false;
				} else if (!result && !(in_page_input->uString.fInputFlag & SLIM_PAGEINPUT_FLAG_INPUT_REQUIRED)) {
					result = slim_true;
				}
			}

			if (!result){
				TBrowser_PostInputFormatError(self->fPane->fBrowserWindow->fApp, self->fPane,
											  in_page_input->uString.fInputRestrictionArgs, in_value->u.fText.fText);
				return slim_false;
			}
		}
		break;
	default:
		break;
	}

	return result;
}

static slim_bool
TPageDepot_AppendQueryDataSet(TPageDepot *self, TPageInput *in_page_input, slim_pix in_input_pix, slim_int in_charset, slim_int in_encoding, TPostData in_post)
{
	TPageInputValue value;
	TAWSInterface *awsif = TPageDepot_AWSIF(self);
	slim_bool result = slim_true;
	TString name_str, value_str;
	slim_int fmtflag, mimetype_len, err;
	slim_char *mimetype;

	name_str = slim_nil;
	if (in_page_input->uCommon.fName && TString_Length(in_page_input->uCommon.fName) != 0) {
		fmtflag = TPageDepot_GetCDATAFormatterFlag(self, SLIM_CDATAFMT_CASE_INPUTNAME);
		name_str = TPageDepot_MakeConvertedString(self, in_page_input->uCommon.fName, in_charset, fmtflag);
		if (!name_str)
			return slim_false;
	}

	switch(in_page_input->uCommon.fInputType){

	case SLIM_PAGEINPUT_TEXTAREA:
		/* If wrap mode is HARD, newlines should be inserted by AWS. */ 
		value.u.fText.fSubmit = slim_true;
		/* fall through */
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_FILE:
		value.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
		value.u.fText.fCharset = in_page_input->uString.fCharset;
		if (!in_page_input->uString.fAWSControl)
			break;
		SLIM_LOG_FUNCENTER(AWS, GetControlValue, in_page_input->uString.fAWSControl, ("text"));
		result = (*awsif->fGetControlValueProc)(in_page_input->uString.fAWSControl, &value);
		SLIM_LOG_FUNCEXIT(("ret=%d", result));
		if (result) {
			if (!TPageDepot_CheckInputRestriction(self, in_page_input, &value)) {
				if (name_str)
					TString_Delete(name_str);
				TString_Delete(value.u.fText.fText);
				return slim_false;
			}
			if (!name_str) {
				TString_Delete(value.u.fText.fText);			
				/* just skip it */
				return slim_true;
			}
			value_str = TPageDepot_MakeConvertedString(self, value.u.fText.fText, in_charset,
				TPageDepot_GetCDATAFormatterFlag(self, SLIM_CDATAFMT_CASE_INPUTTEXT));
			if (!value_str) {
				TString_Delete(name_str);
				TString_Delete(value.u.fText.fText);			
				return slim_false;
			}

			if (in_page_input->uCommon.fInputType == SLIM_PAGEINPUT_FILE) {
				TString_Delete(value.u.fText.fText);
				
				TPageInputValue_Tidy(&value, slim_true);
				value.fValueType = SLIM_PAGEINPUT_VALUE_FILE_FULLPATH;
				SLIM_LOG_FUNCENTER(AWS, GetControlValue, in_page_input->uFile.fAWSControl, ("file fullpath"));
				result = (*awsif->fGetControlValueProc)(in_page_input->uFile.fAWSControl, &value);
				SLIM_LOG_FUNCEXIT(("ret=%d", result));
				if (!result) {
					TPageInputValue_Tidy(&value, slim_false);
					TString_Delete(name_str);
					TString_Delete(value_str);
					return slim_false;
				}
				if (in_page_input->uString.fValue)
					TString_Delete(in_page_input->uString.fValue);
				/* move from value.u.fFullPath to in_page_input->uString.fValue */
				in_page_input->uString.fValue = value.u.fFullPath;
				value.u.fFullPath = slim_nil;
				TPageInputValue_Tidy(&value, slim_false);
			} else {
				if (in_page_input->uString.fValue)
					TString_Delete(in_page_input->uString.fValue);
				/* move from value.u.fText.fText to in_page_input->uString.fValue */
				in_page_input->uString.fValue = value.u.fText.fText;
				value.u.fText.fText = slim_nil;
			}

			if (!result) {
				/* nop */
			} else if (in_page_input->uString.fInputType == SLIM_PAGEINPUT_FILE
					   && in_encoding == SLIM_CONTENT_POST_MULTIPART) {
				/* Ugh!: convert filename? */
				slim_bool special = slim_false;
				if (self->fClass->fPrepareSpecialFileQueryDataSetCallBack && in_page_input->uString.fValue) {
					special = TPageDepot_CheckSpecialFileControlValue(self, TString_Lock(in_page_input->uString.fValue), TString_Length(in_page_input->uString.fValue));
					TString_Unlock(in_page_input->uString.fValue);
				}
				if (special) {
					result = (*self->fClass->fPrepareSpecialFileQueryDataSetCallBack)(self, in_post, name_str, in_page_input->uString.fValue);
				} else {
					TPageInputValue_Tidy(&value, slim_true);
					value.fValueType = SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE;
					SLIM_LOG_FUNCENTER(AWS, GetControlValue, in_page_input->uFile.fAWSControl, ("file mimetype"));
					result = (*awsif->fGetControlValueProc)(in_page_input->uFile.fAWSControl, &value);
					SLIM_LOG_FUNCEXIT(("ret=%d", result));
					if (result) {
						if (value.u.fMIMEType != slim_nil) {
							mimetype = TString_Lock(value.u.fMIMEType);
							mimetype_len = TString_Length(value.u.fMIMEType);
						} else {
							mimetype = slim_nil;
							mimetype_len = 0;
						}
						if (in_page_input->uString.fValue != slim_nil) {
							err = TPostData_AppendFileData(in_post, TString_Lock(name_str), TString_Length(name_str),
								TString_Lock(value_str), TString_Length(value_str), mimetype, mimetype_len,
								TString_Lock(in_page_input->uString.fValue) /* full path */,
								TString_Length(in_page_input->uString.fValue));
							
						} else {
							err = TPostData_AppendFileData(in_post, TString_Lock(name_str), TString_Length(name_str),
								TString_Lock(value_str), TString_Length(value_str), mimetype, mimetype_len,
								SLIM_T(""), 0);
						}
						result = (err == SLIM_E_OK);
						if (in_page_input->uString.fValue != slim_nil) {
							TString_Unlock(in_page_input->uString.fValue);
						}
						TString_Unlock(name_str);
						TString_Unlock(value_str);
						if (mimetype)
							TString_Unlock(value.u.fMIMEType);
					}
					TPageInputValue_Tidy(&value, slim_false);
				}
			} else {
				err = TPostData_AppendData(in_post,
					TString_Lock(name_str), TString_Length(name_str),
					TString_Lock(value_str), TString_Length(value_str));
				result = (err == SLIM_E_OK);
				TString_Unlock(name_str);
				TString_Unlock(value_str);
			}
			TString_Delete(value_str);
		}
		break;
	case SLIM_PAGEINPUT_SELECT:
	{
		struct TDepotTreeForeachOptAppendQueryArg arg;
		
		if (!name_str)
			/* just skip it */
			return slim_true;

		if (!in_page_input->uSelect.fAWSControl)
			break;

		arg.fDepot = self;
		arg.fCharset = in_charset;
		arg.fOK = slim_true;
		arg.fName = name_str;
		arg.fEncoding = in_encoding;
		arg.fPostData = in_post;

		/* select, traverse all option and check selected and make "select_name=option_value" */
		TDepotTree_Foreach1(&self->fTree, in_input_pix, DepotTree_ForeachOption_AppendQuery,
			(slim_opaque)&arg, slim_nil);
		result = arg.fOK;
	}
		break;
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
		if (!name_str)
			/* just skip it */
			return slim_true;

		if(in_page_input->uCommon.fName && in_page_input->uCommon.fValue){
			value_str = TPageDepot_MakeConvertedString(self, in_page_input->uCommon.fValue, in_charset, TPageDepot_GetCDATAFormatterFlag(self, SLIM_CDATAFMT_CASE_INPUTVALUE));
			if (!value_str) {
				TString_Delete(name_str);
				return slim_false;
			}
			result = (TPostData_AppendData(in_post, TString_Lock(name_str), TString_Length(name_str), TString_Lock(value_str), TString_Length(value_str)) == SLIM_E_OK);
			TString_Unlock(name_str);
			TString_Unlock(value_str);
			TString_Delete(value_str);
		}
		break;


	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		if (!name_str)
			/* just skip it */
			return slim_true;

		value.fValueType = SLIM_PAGEINPUT_VALUE_CHECKED;
		if (!in_page_input->uCommon.fAWSControl)
			break;
		SLIM_LOG_FUNCENTER(AWS, GetControlValue, in_page_input->uCommon.fAWSControl, ("checked"));
		result = (*awsif->fGetControlValueProc)(in_page_input->uCommon.fAWSControl, &value);
		SLIM_LOG_FUNCEXIT(("ret=%d", result));
		if (result == slim_true) {
			if(value.u.fChecked)
				in_page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
			else
				in_page_input->uCommon.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
			if(value.u.fChecked && in_page_input->uCommon.fValue && in_page_input->uCommon.fName){
				value_str = TPageDepot_MakeConvertedString(self, in_page_input->uCommon.fValue, in_charset, TPageDepot_GetCDATAFormatterFlag(self, SLIM_CDATAFMT_CASE_INPUTVALUE));
				if (!value_str) {
					TString_Delete(name_str);
					return slim_false;
				}
				result = (TPostData_AppendData(in_post, TString_Lock(name_str), TString_Length(name_str), TString_Lock(value_str), TString_Length(value_str)) == SLIM_E_OK);
				TString_Unlock(name_str);
				TString_Unlock(value_str);
				TString_Delete(value_str);
			}
		}
		break;
	default:
		break;
	}

	if (name_str)
		TString_Delete(name_str);
	return result;
}

static slim_bool
PageDepot_AppendXY(TPostData in_post, TString in_name, slim_int in_x, slim_int in_y)
{
	slim_char *s;
	slim_int len;
	TString name_x, name_y, x, y;
	slim_bool result = slim_true;
	TStringFormatCookie tmp_cookie;

	if (in_name) {
		s = TString_Lock(in_name);
		len = slim_strlen(s);
	} else {
		s = slim_nil;
		len = 0;
	}
	
	name_x = String_NewSS(s, len);
	name_y = String_NewSS(s, len);
	x = String_NewSS(slim_nil, 0);
	y = String_NewSS(slim_nil, 0);
	if ((name_x && name_y && x && y)) {
		TString_ContinueFormat(name_x, &tmp_cookie, len);
		if (len)
			result = result && TString_FormatChar(name_x, &tmp_cookie, SLIM_C('.'));
		result = result && TString_FormatChar(name_x, &tmp_cookie, SLIM_C('x'));
		TString_EndFormat(name_x, &tmp_cookie);
		
		TString_ContinueFormat(name_y, &tmp_cookie, len);
		if (len)
			result = result && TString_FormatChar(name_y, &tmp_cookie, SLIM_C('.'));
		result = result && TString_FormatChar(name_y, &tmp_cookie, SLIM_C('y'));
		TString_EndFormat(name_y, &tmp_cookie);
			
		TString_ContinueFormat(x, &tmp_cookie, 0);
		result = result && TString_FormatInt(x, &tmp_cookie, in_x);
		TString_EndFormat(x, &tmp_cookie);
			
		TString_ContinueFormat(y, &tmp_cookie, 0);
		result = result && TString_FormatInt(y, &tmp_cookie, in_y);
		TString_EndFormat(y, &tmp_cookie);
			
		if(TPostData_AppendData(in_post, TString_Lock(name_x), TString_Length(name_x), TString_Lock(x), TString_Length(x)) != SLIM_E_OK)
			result = slim_false;
		TString_Unlock(name_x);
		TString_Unlock(x);
		
		if(TPostData_AppendData(in_post, TString_Lock(name_y), TString_Length(name_y), TString_Lock(y), TString_Length(y)) != SLIM_E_OK)
			result = slim_false;
		TString_Unlock(name_y);
		TString_Unlock(y);
	} else
		result = slim_false;
	
	if (name_x)
		TString_Delete(name_x);
	if (name_y)
		TString_Delete(name_y);
	if (x)
		TString_Delete(x);
	if (y)
		TString_Delete(y);
	if (in_name)
		TString_Unlock(in_name);
	return result;
}

TPostData 
TPageDepot_MakeQueryData(TPageDepot *self, slim_pix in_page_form, slim_pix in_fired_input,
	slim_int in_encoding, slim_bool in_with_xy, slim_int in_x, slim_int in_y)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageForm *form;
	TPageInput_Common *page_input;
	slim_bool result = slim_true;
	TString name;
	slim_int charset;
	TPostData post;
	
	post = PostData_New(SLIM_POSTDATA_TYPE_ONDEMAND, in_encoding);
	if(!post)
		return slim_nil;
	
	tree = &self->fTree;
	
	form = TPageDepot_LocateItem(self, in_page_form);
	charset = form->fAcceptCharSet;
	TPageDepot_UnlocateItem(self, in_page_form);
	
	/* successful input

	   Controls that are disabled cannot be successful.

	   If a form contains more than one submit button, only the
	   activated submit button is successful.
	   
	   All "on" checkboxes may be successful.
	   
	   For radio buttons that share the same value of the name
	   attribute, only the "on" radio button may be successful.
	   
	   For menus, the control name is provided by a SELECT element and
	   values are provided by OPTION elements. Only selected options
	   may be successful. When no options are selected, the control is
	   not successful and neither the name nor any values are
	   submitted to the server when the form is submitted.

	   The current value of a file select is a list of one or more
	   file names. Upon submission of the form, the contents of each
	   file are submitted with the rest of the form data. The file
	   contents are packaged according to the form's content type.
	   
	   The current value of an object control is determined by the
	   object's implementation.
	*/

	if (TDepotTree_BeginVisit(tree, in_page_form, &visit)){
		for (page_input = TDepotTree_VisitFirstChild(tree, &visit); page_input; page_input = TDepotTree_VisitNext(tree, &visit)){
			if (!(page_input->fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED) &&
				(page_input->fInputType != SLIM_PAGEINPUT_SUBMIT || in_fired_input == visit.fIndex)) {
				if (!TPageDepot_AppendQueryDataSet(self, (TPageInput*)page_input, visit.fIndex, charset, in_encoding, post)) {
					TPostData_Delete(post);
					result = slim_false;
					break;
				}
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
	
	/* if image input, add &name.x=x&name.y.y */
	if (result && in_with_xy) {
		page_input = TPageDepot_LocateItem(self, in_fired_input);
		name = page_input->fName;
		TPageDepot_UnlocateItem(self, in_fired_input);
		
		if (!PageDepot_AppendXY(post, name, in_x, in_y)){
			TPostData_Delete(post);
			return slim_nil;
		}
	}

	if (result) {
		return post;
	}
	return slim_nil;
}

slim_bool
TPageDepot_SubmitFormContentRequestWithXY(TPageDepot *self, TContentRequest *in_req,
										  slim_pix in_page_form, slim_pix in_fired_input,
										  slim_bool in_with_xy,	slim_int in_x, slim_int in_y,
										  slim_bool in_by_script)
{
	TPostData postdata;
	TString query = slim_nil;
	slim_int flag, url_charset;
	TPageForm *form;
	TBrowserPane *pane;
	slim_bool result;
	TURLString action_url;

	pane = self->fPane;
	SLIM_ASSERT(in_page_form);
	if (in_page_form == slim_pix_nil)
		return slim_false;

	if (TPageDepot_MakePageFormActionURL(self, in_page_form, &action_url, &url_charset) != SLIM_E_OK)
		return slim_false;
	form = TPageDepot_LockItem(self, in_page_form);

	result = slim_false;
	postdata = TPageDepot_MakeQueryData(self, in_page_form, in_fired_input, form->fPostEncoding,
									   in_with_xy, in_x, in_y);
	if (postdata) {
		if (form->fMethod == SLIM_HTTP_METHOD_GET)
			flag = SLIM_CONTENT_CACHE_USEDEFAULT;
		else
			flag = SLIM_CONTENT_CACHE_NOCACHE;
		if (in_by_script)
			flag |= SLIM_CONTENT_BY_SCRIPT;
		else
			flag |= SLIM_CONTENT_BY_USER;
		if (TContentRequest_I18NInitializeUS(in_req, &self->fPane->fClass->fBrowser->fContentClass, flag, form->fMethod,
			TContent_URL(pane->fContent), action_url, url_charset, self->fPane->fContent) == SLIM_E_OK) {
			if (form->fMethod == SLIM_CONTENT_METHOD_GET) {
				slim_int err, len;
				slim_vhandle vhdl;
				
				err = TPostData_MakeData(postdata, &vhdl, &len);
				if (err == SLIM_E_OK && vhdl) {
					query = String_NewSS(slim_vhandle_lock(vhdl), len);
					slim_vhandle_unlock(vhdl);
					slim_vhandle_free(vhdl);
				}

				if (query) {
					result = TContentRequest_SetQuery(in_req, query);
					TString_Delete(query);
				} else
					result = slim_false;
			} else {
				SLIM_ASSERT(form->fMethod == SLIM_CONTENT_METHOD_POST);
				result = TContentRequest_SetPostData(in_req, postdata);
			}
			if (!result)
				TContentRequest_Finalize(in_req);
		} else {
			/* SLIM_E_NOMEM, SLIM_E_INVAL, do nothing */
		}
		in_req->fRequestTypeFlag |= SLIM_CONTENT_REQUEST_FORM_SUBMIT;
		TPostData_Delete(postdata);
	}
	TPageDepot_UnlockItem(self, in_page_form);
	TURLString_Delete(action_url);
	return result;
}

void
TPageDepot_SubmitFormWithXY(TPageDepot *self, slim_pix in_page_form, slim_pix in_fired_input,
							slim_bool in_with_xy, slim_int in_x, slim_int in_y,
							slim_bool in_by_script, TInvokerInfo *in_invoker_info)
{
	TBrowserPane *pane;
	TContentRequest req;
	TPageForm *form;
	TPageOutline *outline;

	outline = TPageDepot_PageOutline(self);
	pane = self->fPane;
	if (pane == slim_nil) {
		return;
	}
	form = TPageDepot_LockItem(self, in_page_form);
	if (form->fOutlinePix != slim_pix_nil && TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), form->fOutlinePix)) {
		if (TPageDepot_SubmitFormContentRequestWithXY(self, &req, in_page_form, in_fired_input,
													  in_with_xy, in_x, in_y, in_by_script)) {
			if (form->fTarget) {
				pane = TBrowserWindow_FindNamedPane(pane->fBrowserWindow, pane, form->fTarget);
			}
			if (pane) {
				TBrowserPane_SetLocationX(pane, self->fPane, &req, in_page_form, in_invoker_info);
			} else {
				TBrowserPane_InitContentRequest(self->fPane, &req);
				TBrowser_PostOpenWindow(self->fPane->fBrowserWindow->fApp, self->fPane,
										form->fTarget, slim_nil, SLIM_BRWCMD_OPEN_WINDOW_BY_SUBMIT, &req, in_page_form,
										slim_nil, in_invoker_info, slim_nil);
			}
			TContentRequest_Finalize(&req);
		}
	}
	TPageDepot_UnlockItem(self, in_page_form);
}

void
TPageDepot_ResetForm(TPageDepot *self, slim_pix in_page_form)
{
	TDepotTree *tree;
	slim_pix pix;
	TPageInput *input;
	slim_bool is_select, is_single;
	TPageInputValue value;
	slim_pix option = slim_pix_nil, default_selected;
	slim_pix initially_selected;
	slim_int dir;
	TDepotTreeTraverse trav;

	SLIM_BOOL_UNINITIALIZE(is_single);

	if (!in_page_form)
		return;
	
	tree = &self->fTree;
	pix = TDepotTree_FirstChild(tree, in_page_form);
	while (pix) {
		TPageDepot_ResetInputValue(self, pix);
		input = TPageDepot_LocateItem(self, pix);
		is_select = (input->uCommon.fInputType == SLIM_PAGEINPUT_SELECT);
		if(is_select){
			is_single = !(input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_MULTIPLE);
			option = TDepotTree_FirstChild(tree, pix);
		}
		TPageDepot_UnlocateItem(self, pix);
		if (is_select && option) {
			default_selected = slim_pix_nil;
			initially_selected = slim_pix_nil;

			TDepotTreeTraverse_Initialize(&trav, pix, SLIM_DOWN);
			do {
				TDepotTreeTraverse_Next(&trav, tree, &option, &dir);

				if(dir != SLIM_DOWN)
					continue;

				input = TPageDepot_LocateItem(self, option);
				if (input->uCommon.fInputType == SLIM_PAGEINPUT_OPTION) {
					if (initially_selected == slim_pix_nil)
						initially_selected = option;
					if (input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED)
						default_selected = option;
				}
				TPageDepot_UnlocateItem(self, option);

				TPageDepot_ResetInputValue(self, option);
			} while (!TDepotTreeTraverse_Visited(&trav, pix, SLIM_UP));

			if (is_single && !default_selected) {
				value.fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
				value.u.fOption.fIndex = 0;
				value.u.fOption.fSelected = slim_true;
				option = (initially_selected) ? initially_selected : TDepotTree_FirstChild(tree, pix);
				TPageDepot_SetInputValue(self, option, &value);
			}
		}
		pix = TDepotTree_NextItem(tree, pix);
	}
}

void
TPageDepot_RememberInputValue(TPageDepot *self, slim_pix in_input_pix)
{
	TPageInput *page_input;
	TString str;
	TPageInputValue value;
	slim_pix opt_pix;

	TPageInputValue_Tidy(&value, slim_true);
	if (TPageDepot_GetInputValue(self, in_input_pix, &value))
		TPageDepot_SetInputValueX(self, in_input_pix, &value, SLIM_INPUT_FLAG_VALUE | SLIM_INPUT_FLAG_ACCESS_FILE);
	TPageInputValue_Tidy(&value, slim_false);
	page_input = TPageDepot_LockItem(self, in_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_FILE:
	case SLIM_PAGEINPUT_TEXTAREA:
		if (page_input->uString.fValue) {
			str = String_NewTS(page_input->uString.fValue);
		} else {
			str = slim_nil;
		}
		if (page_input->uString.fInitialValue)
			TString_Delete(page_input->uString.fInitialValue);
		page_input->uString.fInitialValue = str;
		break;
	
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		if (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED)
			page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_INITIAL_CHECKED;
		else
			page_input->uCommon.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_INITIAL_CHECKED;
		break;
		
	case SLIM_PAGEINPUT_OPTION:
		if (page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED)
			page_input->uOption.fInputFlag |= SLIM_PAGEINPUT_FLAG_INITIAL_SELECTED;
		else
			page_input->uOption.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_INITIAL_SELECTED;
		break;

	case SLIM_PAGEINPUT_SELECT:
		opt_pix = TPageDepot_NthOption(self, in_input_pix, 0);
		page_input->uSelect.fOptIndexCookie = 0;
		while(opt_pix){
			TPageDepot_RememberInputValue(self, opt_pix);
			opt_pix = TPageDepot_NextOption(self, opt_pix);
			page_input->uSelect.fOptIndexCookie++;
		}
		page_input->uSelect.fOptIndexCookie = -1;
		break;
	default:
		/* otherwise, do not affect to the user interface control */
		break;
	}
	TPageDepot_UnlockItem(self, in_input_pix);
}

slim_bool
TPageDepot_CheckChangeInputValue(TPageDepot *self, slim_pix in_input_pix)
{
	/* returns slim_true, if value is changed */
	TPageInput *page_input;
	slim_bool result;
	TPageInputValue value;
	slim_pix opt_pix;

	TPageInputValue_Tidy(&value, slim_true);
	if (TPageDepot_GetInputValue(self, in_input_pix, &value))
		TPageDepot_SetInputValueX(self, in_input_pix, &value, SLIM_INPUT_FLAG_VALUE | SLIM_INPUT_FLAG_ACCESS_FILE);
	TPageInputValue_Tidy(&value, slim_false);
	page_input = TPageDepot_LockItem(self, in_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_FILE:
	case SLIM_PAGEINPUT_TEXTAREA:
		if (page_input->uString.fValue) {
			if (page_input->uString.fInitialValue)
				result = !TString_EqualTS(page_input->uString.fValue, page_input->uString.fInitialValue);
			else
				result = (TString_Length(page_input->uString.fValue) != 0);
		} else {
			if (page_input->uString.fInitialValue)
				result = (TString_Length(page_input->uString.fInitialValue) != 0);
			else
				result = slim_false;
		}
		break;
	
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		result = (((page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_INITIAL_CHECKED) ? slim_true : slim_false) !=
				  ((page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED) ? slim_true : slim_false));
		break;
		
	case SLIM_PAGEINPUT_OPTION:
		result = (((page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_INITIAL_SELECTED) ? slim_true : slim_false) !=
				  ((page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED) ? slim_true : slim_false));
		break;

	case SLIM_PAGEINPUT_SELECT:
		result = slim_false;
		if (!(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_SELECT_CLOSED) &&
			!(self->fPane->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE))
			break;
		opt_pix = TPageDepot_NthOption(self, in_input_pix, 0);
		while(opt_pix){
			result = TPageDepot_CheckChangeInputValue(self, opt_pix);
			if(result)
				break;
			opt_pix = TPageDepot_NextOption(self, opt_pix);
		}
		if (result) {
			/* special case, if selected item is changed, remember value every time,
				because onChange of select occurs without blur */
			TPageDepot_RememberInputValue(self, in_input_pix);
		}
		break;
	default:
		result = slim_false;
		break;
	}
	TPageDepot_UnlockItem(self, in_input_pix);
	if (result)
		self->fFlag |= SLIM_DEPOT_FORMCHANGED;
	return result;
}

static void
TPageDepot_UpdateFormInputValue(TPageDepot *self, slim_pix in_input_pix, TPageInput *in_page_input)
{
	TPageInputValue value;
	TAWSInterface *awsif = TPageDepot_AWSIF(self);

	if (!in_page_input->uCommon.fAWSControl)
		return;
	switch(in_page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
	/*
	Additional fix: the text displayed by the button is NOT changed but only the value read from the button is changed.
	This fix update the value displayed by the button.
	*/
#ifdef STB_PATCHES_120
	case SLIM_PAGEINPUT_BUTTON:
#endif /* STB_PATCHES_120 */
		value.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
		value.u.fText.fText = in_page_input->uString.fValue;
		value.u.fText.fCharset = in_page_input->uString.fCharset;
		SLIM_LOG_FUNCENTER(AWS, SetControlValue, in_page_input->uString.fAWSControl, ("text"));
		(*awsif->fSetControlValueProc)(in_page_input->uString.fAWSControl, &value);
		SLIM_LOG_FUNCEXIT((""));
		break;

	case SLIM_PAGEINPUT_FILE:
		value.fValueType = SLIM_PAGEINPUT_VALUE_FILE_FULLPATH;
		value.u.fFullPath = in_page_input->uString.fValue;
		SLIM_LOG_FUNCENTER(AWS, SetControlValue, in_page_input->uString.fAWSControl, ("file fullpath"));
		(*awsif->fSetControlValueProc)(in_page_input->uString.fAWSControl, &value);
		SLIM_LOG_FUNCEXIT((""));
		break;

	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		value.fValueType = SLIM_PAGEINPUT_VALUE_CHECKED;
		value.u.fChecked =
			(in_page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED) ? slim_true : slim_false;
		SLIM_LOG_FUNCENTER(AWS, SetControlValue, in_page_input->uCommon.fAWSControl, ("checked"));
		(*awsif->fSetControlValueProc)(in_page_input->uCommon.fAWSControl, &value);
		SLIM_LOG_FUNCEXIT((""));
		break;
		
	case SLIM_PAGEINPUT_OPTION:
		value.fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
		value.u.fOption.fIndex = TPageDepot_OptionIndex(self, in_input_pix);
		value.u.fOption.fSelected =
			(in_page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED) ? slim_true : slim_false;;
		SLIM_LOG_FUNCENTER(AWS, SetControlValue, in_page_input->uOption.fAWSControl, ("selected"));
		(*awsif->fSetControlValueProc)(in_page_input->uOption.fAWSControl, &value);
		SLIM_LOG_FUNCEXIT((""));
		break;

	case SLIM_PAGEINPUT_SELECT:
	default:
		/* otherwise, do not affect to the user interface control */
		break;
	}
}

slim_bool
TPageDepot_ResetInputValue(TPageDepot *self, slim_pix in_page_input)
{
	TPageInput *page_input;
	slim_int flag = SLIM_INPUT_FLAG_UPDATE;
	slim_bool result = slim_true;
	TString default_str;

	page_input = TPageDepot_LockItem(self, in_page_input);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_RADIO:
		if (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED) {
			TPageDepot_SetRadioChecked(self, in_page_input);
			flag &= ~SLIM_INPUT_FLAG_UPDATE;
			break;
		}
		/* through */
	case SLIM_PAGEINPUT_CHECKBOX:
		if (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED)
			page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
		else
			page_input->uCommon.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
		break;
		
	case SLIM_PAGEINPUT_OPTION:
		if (page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED)
			page_input->uOption.fInputFlag |= SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
		else
			page_input->uOption.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
		break;

	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
		if (page_input->uCommon.fDefaultValue) {
			default_str = String_NewTS(page_input->uCommon.fDefaultValue);
		} else {
			default_str = String_NewSS(slim_nil, 0);
		}
		if (default_str) {
			if (page_input->uCommon.fValue)
				TString_Delete(page_input->uCommon.fValue);
			page_input->uCommon.fValue = default_str;
		}
		break;

	case SLIM_PAGEINPUT_FILE:
		default_str = String_NewSS(slim_nil, 0);
		if (default_str) {
			if (page_input->uFile.fValue)
				TString_Delete(page_input->uFile.fValue);
			page_input->uFile.fValue = default_str;
		}
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
		/* label, disabled */
		break;
	case SLIM_PAGEINPUT_SELECT:
		/* Ugh!: SELECT */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (flag & SLIM_INPUT_FLAG_UPDATE)
		TPageDepot_UpdateFormInputValue(self, in_page_input, page_input);
	TPageDepot_UnlockItem(self, in_page_input);
	return result;
}

slim_int
TPageDepot_SetInputNativeValue(TPageDepot *self, slim_pix in_page_input_pix, slim_char *in_str, slim_int in_len, slim_int in_flag)
{
	TPageInput *page_input;
	TString str, default_str;
	slim_int err;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
		if (in_flag & SLIM_INPUT_FLAG_DEFAULT) {
			default_str = String_NewSS(in_str, in_len);
			if (default_str == slim_nil) {
				err = SLIM_E_NOMEM;
				goto escape;
			}
			if (page_input->uCommon.fDefaultValue)
				TString_Delete(page_input->uCommon.fDefaultValue);
			page_input->uCommon.fDefaultValue = default_str;
		}
		if (in_flag & SLIM_INPUT_FLAG_VALUE) {
			str = String_NewSS(in_str, in_len);
			if (str == slim_nil) {
				err = SLIM_E_NOMEM;
				goto escape;
			}
			if (page_input->uCommon.fValue)
				TString_Delete(page_input->uCommon.fValue);
			page_input->uCommon.fValue = str;
		}
		break;

	case SLIM_PAGEINPUT_FILE:
		if (in_flag & SLIM_INPUT_FLAG_ACCESS_FILE) {
			if (in_flag & SLIM_INPUT_FLAG_VALUE) {
				str = String_NewSS(in_str, in_len);
				if (str == slim_nil) {
					err = SLIM_E_NOMEM;
					goto escape;
				}
				if (page_input->uFile.fValue)
					TString_Delete(page_input->uFile.fValue);
				page_input->uFile.fValue = str;

				if ((in_flag & SLIM_INPUT_FLAG_UPDATE) == SLIM_INPUT_FLAG_UPDATE) {
					slim_bool check;
					check = TPageDepot_CheckSpecialFileControlValue(self, TString_Lock(str), TString_Length(str));
					TString_Unlock(str);
					if (check) {
						TPageDepot_UpdateFormInputValue(self, in_page_input_pix, page_input);
					}
					in_flag &= ~SLIM_INPUT_FLAG_UPDATE;
				}
			}
		}
		break;

	case SLIM_PAGEINPUT_OPTGROUP:
	case SLIM_PAGEINPUT_SELECT:
	default:
		err = SLIM_E_OK;
		SLIM_ASSERT(slim_false);
		break;
	}
	if (in_flag & SLIM_INPUT_FLAG_UPDATE)
		TPageDepot_UpdateFormInputValue(self, in_page_input_pix, page_input);
	err = SLIM_E_OK;
escape:
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return err;
}

slim_int
TPageDepot_GetInputNativeValue(TPageDepot *self, slim_pix in_page_input_pix, slim_int in_flag, TString *out_str)
{
	TAWSInterface *awsif = TPageDepot_AWSIF(self);
	TPageInputValue value;
	TPageInput *page_input;
	slim_bool result;
	slim_int err;

	SLIM_ASSERT((in_flag & (SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_DEFAULT)) != SLIM_FLAG_NONE);

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_FILE:
		if (in_flag & SLIM_INPUT_FLAG_VALUE) {
			if (!page_input->uString.fAWSControl) {
				err = SLIM_E_GENERIC;
				break;
			}
			TPageInputValue_Tidy(&value, slim_true);
			value.fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
			value.u.fText.fCharset = page_input->uString.fCharset;
			value.u.fText.fSubmit = slim_false; /* for textarea */
			SLIM_LOG_FUNCENTER(AWS, GetControlValue, page_input->uString.fAWSControl, ("text"));
			result = (*awsif->fGetControlValueProc)(page_input->uString.fAWSControl, &value);
			SLIM_LOG_FUNCEXIT(("ret=%d", result));
			if (result && value.u.fText.fText) {
				*out_str = value.u.fText.fText;
				value.u.fText.fText = slim_nil;
				err = SLIM_E_OK;
			} else {
				err = SLIM_E_GENERIC;
			}
			TPageInputValue_Tidy(&value, slim_false);
			break;
		}
		/* through */
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
		if (in_flag & SLIM_INPUT_FLAG_VALUE) {
			if (page_input->uString.fValue)
				*out_str = String_NewTS(page_input->uString.fValue);
			else
				*out_str = String_NewSS(slim_nil, 0);
		} else {
			if (page_input->uString.fDefaultValue)
				*out_str = String_NewTS(page_input->uString.fDefaultValue);
			else
				*out_str = String_NewSS(slim_nil, 0);
		}
		err = (*out_str) ? SLIM_E_OK : SLIM_E_NOMEM;
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
	case SLIM_PAGEINPUT_SELECT:
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return err;
}

slim_int
TPageDepot_SetInputChecked(TPageDepot *self, slim_pix in_page_input_pix, slim_bool in_checked, slim_int in_flag)
{
	TPageInput *page_input;
	slim_int err, mask = SLIM_FLAG_NONE;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
	case SLIM_PAGEINPUT_FILE:
		in_flag &= ~SLIM_INPUT_FLAG_UPDATE;
		/* through */
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		if (in_flag & SLIM_INPUT_FLAG_DEFAULT)
			mask |= SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED;
		if (in_flag & SLIM_INPUT_FLAG_VALUE)
			mask |= SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
		if (in_checked)
			page_input->uCommon.fInputFlag |= mask;
		else
			page_input->uCommon.fInputFlag &= ~mask;
		err = SLIM_E_OK;
		break;

	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_OPTGROUP:
	case SLIM_PAGEINPUT_SELECT:
	default:
		err = SLIM_E_OK;
		SLIM_ASSERT(slim_false);
		break;
	}
	if (in_flag & SLIM_INPUT_FLAG_UPDATE)
		TPageDepot_UpdateFormInputValue(self, in_page_input_pix, page_input);
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return err;
}

slim_int
TPageDepot_GetInputChecked(TPageDepot *self, slim_pix in_page_input_pix, slim_bool *out_checked, slim_int in_flag)
{
	TPageInput *page_input;
	slim_int err;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
	case SLIM_PAGEINPUT_FILE:
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		if (in_flag & SLIM_INPUT_FLAG_DEFAULT) {
			*out_checked =
				(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED) ? slim_true : slim_false;
		} else {
			/* CHECKBOX and RADIO 's value is managed by page_input */
			*out_checked =
				(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED) ? slim_true : slim_false;
		}
		err = SLIM_E_OK;
		break;

	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_OPTGROUP:
	case SLIM_PAGEINPUT_SELECT:
	default:
		err = SLIM_E_GENERIC;
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return err;
}

slim_int
TPageDepot_SetOptionSelected(TPageDepot *self, slim_pix in_page_input_pix, slim_bool in_selected, slim_int in_flag)
{
	TPageInput *page_input;
	slim_int err, mask = SLIM_FLAG_NONE;
	
	err = SLIM_E_GENERIC;
	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_OPTION:
		if (in_flag & SLIM_INPUT_FLAG_DEFAULT)
			mask |= SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED;
		if (in_flag & SLIM_INPUT_FLAG_VALUE)
			mask |= SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
		if (in_selected)
			page_input->uOption.fInputFlag |= mask;
		else
			page_input->uOption.fInputFlag &= ~mask;
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (in_flag & SLIM_INPUT_FLAG_UPDATE)
		TPageDepot_UpdateFormInputValue(self, in_page_input_pix, page_input);
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return err;
}

slim_int
TPageDepot_GetOptionSelected(TPageDepot *self, slim_pix in_page_input_pix, slim_bool *out_selected, slim_int in_flag)
{
	TPageInput *page_input;
	slim_int err = SLIM_E_GENERIC;
	slim_bool result;
	TPageInputValue value;
	TAWSInterface *awsif = TPageDepot_AWSIF(self);

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_OPTION:
		if (in_flag & SLIM_INPUT_FLAG_DEFAULT) {
			*out_selected =
				(page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED) ? slim_true : slim_false;
			err = SLIM_E_OK;
		} else if (page_input->uOption.fAWSControl) {
			TPageInputValue_Tidy(&value, slim_true);
			value.fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
			value.u.fOption.fIndex = TPageDepot_OptionIndex(self, in_page_input_pix);
			SLIM_LOG_FUNCENTER(AWS, GetControlValue, page_input->uOption.fAWSControl, ("selected"));
			result = (*awsif->fGetControlValueProc)(page_input->uOption.fAWSControl, &value);
			SLIM_LOG_FUNCEXIT((""));
			if (result) {
				err = SLIM_E_OK;
				*out_selected = value.u.fOption.fSelected;
			}
			TPageInputValue_Tidy(&value, slim_false);
		}
		break;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return err;
}

slim_bool
TPageDepot_SetInputValueX(TPageDepot *self, slim_pix in_page_input, TPageInputValue *in_value, slim_int in_flag)
{
	TPageInput *page_input;
	slim_int mask = SLIM_FLAG_NONE;
	slim_bool result = slim_true;
	TString str, default_str;

	/* if in_defualt is specified, set default and current, if not, set current only */
	page_input = TPageDepot_LockItem(self, in_page_input);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		if (in_value->fValueType == SLIM_PAGEINPUT_VALUE_CHECKED) {
			if (in_flag & SLIM_INPUT_FLAG_DEFAULT)
				mask |= SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED;
			if (in_flag & SLIM_INPUT_FLAG_VALUE)
				mask |= SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED;
			if (in_value->u.fChecked)
				page_input->uCommon.fInputFlag |= mask;
			else
				page_input->uCommon.fInputFlag &= ~mask;
			break;
		}
		/* through */
	case SLIM_PAGEINPUT_OPTION: /* selected = checked */
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
		if (in_value->fValueType == SLIM_PAGEINPUT_VALUE_TEXT) {
			if (in_flag & SLIM_INPUT_FLAG_DEFAULT) {
				default_str = String_NewTS(in_value->u.fText.fText);
				if (default_str == slim_nil) {
					result = slim_false;
					break;
				}
				if (page_input->uCommon.fDefaultValue)
					TString_Delete(page_input->uCommon.fDefaultValue);
				page_input->uCommon.fDefaultValue = default_str;
			}
			if (in_flag & SLIM_INPUT_FLAG_VALUE) {
				str = String_NewTS(in_value->u.fText.fText);
				if (str == slim_nil) {
					result = slim_false;
					break;
				}
				if (page_input->uCommon.fValue)
					TString_Delete(page_input->uCommon.fValue);
				page_input->uCommon.fValue = str;
			}
		} else if (page_input->uCommon.fInputType == SLIM_PAGEINPUT_OPTION
				   && in_value->fValueType == SLIM_PAGEINPUT_VALUE_SELECTED) {
			if (in_flag & SLIM_INPUT_FLAG_DEFAULT)
				mask |= SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED;
			if (in_flag & SLIM_INPUT_FLAG_VALUE)
				mask |= SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED;
			if (in_value->u.fOption.fSelected)
				page_input->uOption.fInputFlag |= mask;
			else
				page_input->uOption.fInputFlag &= ~mask;
		} else {
			SLIM_ASSERT(slim_false);
		}
		break;

	case SLIM_PAGEINPUT_FILE:
		SLIM_ASSERT(in_value->fValueType == SLIM_PAGEINPUT_VALUE_FILE_FULLPATH);
		if (in_flag & SLIM_INPUT_FLAG_ACCESS_FILE) {
			if (in_flag & SLIM_INPUT_FLAG_VALUE) {
				str = String_NewTS(in_value->u.fFullPath);
				if (str == slim_nil) {
					result = slim_false;
					break;
				}
				if (page_input->uFile.fValue)
					TString_Delete(page_input->uFile.fValue);
				page_input->uFile.fValue = str;
			}
		}
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
		/* label, disabled */
		break;
	case SLIM_PAGEINPUT_SELECT:
		/* Ugh!: SELECT */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	/* update AWS control value */
	if (page_input->uCommon.fInputType == SLIM_PAGEINPUT_FILE) {
		if ((in_flag & (SLIM_INPUT_FLAG_UPDATE|SLIM_INPUT_FLAG_ACCESS_FILE)) == (SLIM_INPUT_FLAG_UPDATE|SLIM_INPUT_FLAG_ACCESS_FILE)) {
			slim_bool check;
			check = TPageDepot_CheckSpecialFileControlValue(self, TString_Lock(in_value->u.fText.fText), TString_Length(in_value->u.fText.fText));
			TString_Unlock(in_value->u.fText.fText);
			if (check)
				TPageDepot_UpdateFormInputValue(self, in_page_input, page_input);
		}
	} else {
		if (in_flag & SLIM_INPUT_FLAG_UPDATE)
			TPageDepot_UpdateFormInputValue(self, in_page_input, page_input);
	}
	TPageDepot_UnlockItem(self, in_page_input);
	return result;
}

slim_bool
TPageDepot_GetInputValueX(TPageDepot *self, slim_pix in_page_input, TPageInputValue *out_value, slim_bool in_default)
{
	TPageInput *page_input;
	slim_bool result = slim_false;
	TString value, str;
	TAWSInterface *awsif = TPageDepot_AWSIF(self);
	TPageInput_Select *select;

	page_input = TPageDepot_LockItem(self, in_page_input);
	switch(page_input->uCommon.fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
		/* get text as is (newlines should not be inserted)*/
		out_value->u.fText.fSubmit = slim_false;
		/* fall through */
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
		out_value->fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
		out_value->u.fText.fCharset = page_input->uString.fCharset;
		if (in_default) {
			if (page_input->uString.fDefaultValue)
				out_value->u.fText.fText = String_NewTS(page_input->uString.fDefaultValue);
			else
				out_value->u.fText.fText = String_NewSS(slim_nil, 0);
			if (out_value->u.fText.fText)
				result = slim_true;
		} else if (page_input->uString.fAWSControl) {
			SLIM_LOG_FUNCENTER(AWS, GetControlValue, page_input->uString.fAWSControl, ("text"));
			result = (*awsif->fGetControlValueProc)(page_input->uString.fAWSControl, out_value);
			SLIM_LOG_FUNCEXIT(("ret=%d", result));
		}
		break;

	case SLIM_PAGEINPUT_FILE:
		out_value->fValueType = SLIM_PAGEINPUT_VALUE_FILE_FULLPATH;
		if (in_default) {
			out_value->u.fFullPath = String_NewSS(slim_nil, 0);
			if (out_value->u.fFullPath)
				result = slim_true;
		} else if (page_input->uString.fAWSControl) {
			SLIM_LOG_FUNCENTER(AWS, GetControlValue, page_input->uString.fAWSControl, ("file fullpath"));
			result = (*awsif->fGetControlValueProc)(page_input->uString.fAWSControl, out_value);
			SLIM_LOG_FUNCEXIT(("ret=%d", result));
		}
		break;

	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		out_value->fValueType = SLIM_PAGEINPUT_VALUE_CHECKED;
		if (in_default) {
			out_value->u.fChecked =
				(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED) ? slim_true : slim_false;
		} else {
			/* CHECKBOX and RADIO 's value is managed by page_input */
			out_value->u.fChecked =
				(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED) ? slim_true : slim_false;
		}
		result = slim_true;
		break;
		
	case SLIM_PAGEINPUT_OPTION:
		out_value->fValueType = SLIM_PAGEINPUT_VALUE_SELECTED;
		select = TPageDepot_LocateItem(self, page_input->uOption.fSelectPix);
		if (select->fOptIndexCookie != -1){
			out_value->u.fOption.fIndex = select->fOptIndexCookie;
		}else{
			out_value->u.fOption.fIndex = TPageDepot_OptionIndex(self, in_page_input);
		}
		TPageDepot_UnlocateItem(self, page_input->uOption.fSelectPix);
		if (in_default) {
			out_value->u.fOption.fSelected =
				(page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED) ? slim_true : slim_false;
			result = slim_true;
		} else if (page_input->uOption.fAWSControl) {
			SLIM_LOG_FUNCENTER(AWS, GetControlValue, page_input->uOption.fAWSControl, ("selected"));
			result = (*awsif->fGetControlValueProc)(page_input->uOption.fAWSControl, out_value);
			SLIM_LOG_FUNCEXIT(("ret=%d", result));
		}
		break;
		
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_IMAGE:
		/* value of submit and hidden are reserved in page input */
		out_value->fValueType = SLIM_PAGEINPUT_VALUE_TEXT;
		out_value->u.fText.fCharset = page_input->uCommon.fCharset;
		if (in_default) {
			value = page_input->uCommon.fDefaultValue;
		} else {
			value = page_input->uCommon.fValue;
		}
		if (value) {
			str = String_NewTS(value);
		} else {
			str = String_NewSS(slim_nil, 0);
		}
		if (str == slim_nil) {
			break;
		}
		if (out_value->u.fText.fText)
			TString_Delete(out_value->u.fText.fText);
		out_value->u.fText.fText = str;
		result = slim_true;
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
		/* label, disabled */
		break;
	case SLIM_PAGEINPUT_SELECT:
		/* Ugh!: SELECT */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input);
	return result;
}

void
TPageInputValue_Tidy(TPageInputValue *self, slim_bool in_new)
{
	if (!in_new) {
		switch (self->fValueType) {
		case SLIM_PAGEINPUT_VALUE_TEXT:
			if (self->u.fText.fText != slim_nil)
				TString_Delete(self->u.fText.fText);
			break;
		case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
			if (self->u.fOptionText.fText != slim_nil)
				TString_Delete(self->u.fOptionText.fText);
			break;
		case SLIM_PAGEINPUT_VALUE_FILE_FULLPATH:
			if (self->u.fFullPath != slim_nil)
				TString_Delete(self->u.fFullPath);
			break;
		case SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE:
			if (self->u.fMIMEType != slim_nil)
				TString_Delete(self->u.fMIMEType);
			break;
		default:
			break;
		}
	}
	slim_memset(self, 0, sizeof(TPageInputValue));
	self->fValueType = SLIM_PAGEINPUT_VALUES;
}

void
TPageDepot_SetRadioChecked(TPageDepot *self, slim_pix in_page_input_pix)
{
	slim_pix form_pix;
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageInput_Radio *page_input, *radio;
	TPageInputValue value;

	radio = TPageDepot_LockItem(self, in_page_input_pix);

	TPageInputValue_Tidy(&value, slim_true);
	value.fValueType = SLIM_PAGEINPUT_VALUE_CHECKED;
	value.u.fChecked = slim_false;
	
	if ((radio->fName == slim_nil) || (TString_Length(radio->fName) == 0)) {
		TPageDepot_UnlockItem(self, in_page_input_pix);
		TPageDepot_SetInputValue(self, in_page_input_pix, &value); /* always not checked */
		return;
	}

	form_pix = TPageDepot_ParentItem(self, in_page_input_pix);
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, form_pix, &visit)){
		for (page_input = TDepotTree_VisitFirstChild(tree, &visit); page_input; page_input = TDepotTree_VisitNext(tree, &visit)){
			if (page_input->fInputType == SLIM_PAGEINPUT_RADIO){
				if (page_input->fName && TString_IEqualTS(page_input->fName, radio->fName)){
					TPageDepot_SetInputValue(self, visit.fIndex, &value);
				}
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);

	value.u.fChecked = slim_true;
	TPageDepot_SetInputValue(self, in_page_input_pix, &value);

	TPageDepot_UnlockItem(self, in_page_input_pix);
}

void
TPageDepot_SetCheckboxChecked(TPageDepot *self, slim_pix in_page_input_pix)
{
	TPageInputValue value;

	TPageInputValue_Tidy(&value, slim_true);
	TPageDepot_GetInputValue(self, in_page_input_pix, &value);
	SLIM_ASSERT(value.fValueType == SLIM_PAGEINPUT_VALUE_CHECKED);
	value.u.fChecked = !value.u.fChecked;
	TPageDepot_SetInputValue(self, in_page_input_pix, &value);
}

slim_bool
TPageDepot_SetInputStyle(TPageDepot *self, slim_pix in_page_input_pix, TPageInputValue *in_value)
{
	TOutlineItem_Element *item;
	TPageInput *page_input;
	TPageEventTarget *target;
	slim_pix event_target_pix, element_pix = slim_pix_nil;
	slim_bool change, result = slim_true;
	TAWSInterface *awsif = TPageDepot_AWSIF(self);

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(in_value->fValueType) {
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (page_input->uCommon.fAWSControl) {
			SLIM_LOG_FUNCENTER(AWS, SetControlValue, page_input->uCommon.fAWSControl, ("disabled"));
			(*awsif->fSetControlValueProc)(page_input->uCommon.fAWSControl, in_value);
			SLIM_LOG_FUNCEXIT((""));
		}
		if (in_value->u.fDisabled)
			page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_DISABLED;
		else
			page_input->uCommon.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_DISABLED;
		if (page_input->uCommon.fOutlinePix != slim_pix_nil) {
			item = TPageOutline_LocateItem(TPageDepot_PageOutline(self), page_input->uCommon.fOutlinePix);
			element_pix = item->fEditorElement;
			TPageOutline_UnlocateItem(TPageDepot_PageOutline(self), page_input->uCommon.fOutlinePix);
		}
		if (element_pix != slim_pix_nil) {
			event_target_pix = TPageEditor_ElementEventTarget(TPageDepot_PageEditor(self), 
				element_pix, page_input->uCommon.fOutlinePix);
			if (event_target_pix) {
				target = TPageDepot_LocateItem(self, event_target_pix);
				if (page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED)
					target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLED;
				else
					target->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_DISABLED;
				TPageDepot_UnlocateItem(self, event_target_pix);
			}
		}
		break;

	case SLIM_PAGEINPUT_STYLE_OPTION_DISABLED:
		SLIM_ASSERT(page_input->uOption.fInputType == SLIM_PAGEINPUT_OPTION);
		if (page_input->uOption.fAWSControl) {
			SLIM_LOG_FUNCENTER(AWS, SetControlValue, page_input->uOption.fAWSControl, ("disabled"));
			(*awsif->fSetControlValueProc)(page_input->uOption.fAWSControl, in_value);
			SLIM_LOG_FUNCEXIT((""));
		}
		if (in_value->u.fOptionDisabled.fDisabled)
			page_input->uOption.fInputFlag |= SLIM_PAGEINPUT_FLAG_DISABLED;
		else
			page_input->uOption.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_DISABLED;
		break;

	case SLIM_PAGEINPUT_STYLE_READONLY:
		if (page_input->uCommon.fAWSControl &&
		    (page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXT || 
			 page_input->uCommon.fInputType == SLIM_PAGEINPUT_PASSWORD ||
			 page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXTAREA ||
			 page_input->uCommon.fInputType == SLIM_PAGEINPUT_FILE)) {
			SLIM_LOG_FUNCENTER(AWS, SetControlValue, page_input->uCommon.fAWSControl, ("readonly"));
			(*awsif->fSetControlValueProc)(page_input->uCommon.fAWSControl, in_value);
			SLIM_LOG_FUNCEXIT((""));
		}
		if (in_value->u.fReadonly)
			page_input->uCommon.fInputFlag |= SLIM_PAGEINPUT_FLAG_READONLY;
		else
			page_input->uCommon.fInputFlag &= ~SLIM_PAGEINPUT_FLAG_READONLY;
		break;

	case SLIM_PAGEINPUT_STYLE_MAXLENGTH:
		/* Ugh!: invalid value? */
		if (page_input->uCommon.fAWSControl &&
		    (page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXT || 
			 page_input->uCommon.fInputType == SLIM_PAGEINPUT_PASSWORD ||
			 page_input->uCommon.fInputType == SLIM_PAGEINPUT_FILE)) {
			SLIM_LOG_FUNCENTER(AWS, SetControlValue, page_input->uCommon.fAWSControl, ("maxlength"));
			(*awsif->fSetControlValueProc)(page_input->uCommon.fAWSControl, in_value);
			SLIM_LOG_FUNCEXIT((""));
		}
		page_input->uString.fMaxLength = in_value->u.fMaxLength;
		break;

	case SLIM_PAGEINPUT_STYLE_SELECT:
		if (page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXT || 
			page_input->uCommon.fInputType == SLIM_PAGEINPUT_PASSWORD ||
			page_input->uCommon.fInputType == SLIM_PAGEINPUT_TEXTAREA ||
			page_input->uCommon.fInputType == SLIM_PAGEINPUT_FILE) {
			if (page_input->uCommon.fOutlinePix != slim_pix_nil) {
				item = TPageOutline_LocateItem(TPageDepot_PageOutline(self), page_input->uCommon.fOutlinePix);
				element_pix = item->fEditorElement;
				TPageOutline_UnlocateItem(TPageDepot_PageOutline(self), page_input->uCommon.fOutlinePix);
			}
			if (element_pix != slim_pix_nil) {
				event_target_pix = TPageEditor_ElementEventTarget(TPageDepot_PageEditor(self), 
					element_pix, page_input->uCommon.fOutlinePix);
				if (event_target_pix) {
					target = TPageDepot_LockItem(self, event_target_pix);
					if ((target->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP
						&& TPageDepot_IsFocusTargetVisible(self, (TPageFocusTarget *)target)) {
						change = TBrowserWindow_SetFocusX(self->fPane->fBrowserWindow, self->fPane, event_target_pix, 0, 0,
							SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL|SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT);
						if (!change)
							TPageEditor_EnterControlEdit(TPageDepot_PageEditor(self), element_pix, slim_false);
					}
					TPageDepot_UnlockItem(self, event_target_pix);
				}
			}
			if (page_input->uCommon.fAWSControl) {
				SLIM_LOG_FUNCENTER(AWS, SetControlValue, page_input->uCommon.fAWSControl, (""));
				(*awsif->fSetControlValueProc)(page_input->uCommon.fAWSControl, in_value);
				SLIM_LOG_FUNCEXIT((""));
			}
		}
		break;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return result;
}

slim_bool
TPageDepot_GetInputStyle(TPageDepot *self, slim_pix in_page_input_pix, TPageInputValue *out_value)
{
	TPageInput *page_input;
	slim_bool result = slim_false;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	switch(out_value->fValueType) {
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		out_value->u.fDisabled =
			(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED) ? slim_true : slim_false;
		result = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_OPTION_DISABLED:
		SLIM_ASSERT(page_input->uOption.fInputType == SLIM_PAGEINPUT_OPTION);
		out_value->u.fOptionDisabled.fDisabled =
			(page_input->uOption.fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED) ? slim_true : slim_false;
		result = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_READONLY:
		out_value->u.fReadonly =
			(page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_READONLY) ? slim_true : slim_false;
		result = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_MAXLENGTH:
		out_value->u.fMaxLength = page_input->uString.fMaxLength;
		result = slim_true;
		break;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
	return result;
}

slim_pix
TPageDepot_NthOptionX(TPageDepot *self, slim_pix in_selpix, slim_pix in_optpix, slim_int in_nth)
{
	slim_pix pix, found, select_pix;
	slim_int dir, count;
	slim_bool forward;
	TPageInput *input;
	TDepotTreeTraverse trav;
	
	SLIM_ASSERT((in_selpix && !in_optpix && in_nth >= 0) || (!in_selpix && in_optpix && in_nth != 0));
	if(!in_selpix){
		/* relative */
		input = TPageDepot_LocateItem(self, in_optpix);
		SLIM_ASSERT(input->uCommon.fInputType == SLIM_PAGEINPUT_OPTION);
		select_pix = input->uOption.fSelectPix;
		TPageDepot_UnlocateItem(self, in_optpix);
		pix = in_optpix;
	}else{
		select_pix = in_selpix;
		pix = select_pix;
	}

	if(!select_pix)
		return slim_pix_nil;

	forward = (in_nth >= 0);
	count = 0;
	TDepotTreeTraverse_Initialize(&trav, pix, SLIM_DOWN);
	found = slim_pix_nil;
	do {
		if(forward)
			TDepotTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
		else
			TDepotTreeTraverse_Prev(&trav, &self->fTree, &pix, &dir);

		if(dir != SLIM_DOWN)
			continue;
		input = TPageDepot_LocateItem(self, pix);
		if(input->uCommon.fInputType == SLIM_PAGEINPUT_OPTION){
			if(count == in_nth){
				found = pix;
			}
			if(forward)
				count++;
			else
				count--;
		}
		TPageDepot_UnlocateItem(self, pix);
		if(found)
			break;
	} while(!TDepotTreeTraverse_Visited(&trav, select_pix, SLIM_UP));

	return found;
}

slim_int
TPageDepot_OptionIndex(TPageDepot *self, slim_pix in_page_input_pix)
{
	TPageInput_Option *input;
	slim_pix select_pix, pix;
	slim_bool found;
	slim_int count, dir;
	TDepotTreeTraverse trav;

	input = TPageDepot_LocateItem(self, in_page_input_pix);
	SLIM_ASSERT(input->fInputType == SLIM_PAGEINPUT_OPTION);
	select_pix = input->fSelectPix;
	TPageDepot_UnlocateItem(self, in_page_input_pix);

	if (select_pix == slim_pix_nil)
		return -1;

	TDepotTreeTraverse_Initialize(&trav, select_pix, SLIM_DOWN);
	count = 0;
	found = slim_false;
	do {
		TDepotTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);

		if(dir != SLIM_DOWN)
			continue;
		input = TPageDepot_LocateItem(self, pix);
		if(input->fInputType == SLIM_PAGEINPUT_OPTION){
			count++;
		}
		TPageDepot_UnlocateItem(self, pix);
		if(pix == in_page_input_pix){
			found = slim_true;
			break;
		}
	} while(!TDepotTreeTraverse_Visited(&trav, select_pix, SLIM_UP));

	if(!found){
		SLIM_ASSERT(slim_false);
		return -1;
	}
	return (count - 1);
}

slim_pix
TPageDepot_FindOptGroupPix(TPageDepot *self, slim_pix in_select_pix, slim_opaque in_awsoptgroup)
{
	TDepotTreeTraverse trav;
	TPageInput *input;
	slim_pix pix, found_pix;
	slim_int dir;

	SLIM_ASSERT(in_select_pix != slim_pix_nil && in_awsoptgroup != slim_nil);
	pix = in_select_pix;
	TDepotTreeTraverse_Initialize(&trav, pix, SLIM_DOWN);
	found_pix = slim_pix_nil;
	do {
		TDepotTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
		if (dir != SLIM_DOWN)
			continue;

		input = TPageDepot_LocateItem(self, pix);
		if (input->uCommon.fInputType == SLIM_PAGEINPUT_OPTGROUP
			&& input->uOptGroup.fAWSOptGroup == in_awsoptgroup)
				found_pix = pix;
		TPageDepot_UnlocateItem(self, pix);
		if (found_pix != slim_pix_nil)
			break;
	} while (!TDepotTreeTraverse_Visited(&trav, in_select_pix, SLIM_UP));

	return found_pix;
}

void
TPageDepot_UpdateOptionText(TPageDepot *self, slim_pix in_page_input_pix, TString in_str)
{
	TPageInputValue value;
	TAWSInterface *awsif;
	TPageInput *page_input;
	TAWSControl aws_control;

	page_input = TPageDepot_LockItem(self, in_page_input_pix);
	awsif = TPageDepot_AWSIF(self);

	switch (page_input->uCommon.fInputType) {
	case SLIM_PAGEINPUT_OPTION:
		aws_control = page_input->uOption.fAWSControl;
		if (!aws_control) {
			if (in_str)
				TString_Delete(in_str);
			break;
		}
		if (page_input->uOption.fCDATA)
			TString_Delete(page_input->uOption.fCDATA);
		page_input->uOption.fCDATA = in_str;
		TPageInputValue_Tidy(&value, slim_true);
		value.fValueType = SLIM_PAGEINPUT_VALUE_OPTION_TEXT;
		value.u.fOptionText.fIndex = TPageDepot_OptionIndex(self, in_page_input_pix);
		value.u.fOptionText.fText = page_input->uOption.fCDATA;
		value.u.fOptionText.fCharset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(self));
		(*awsif->fSetControlValueProc)(aws_control, &value);
		break;
	default:
		SLIM_ASSERT(slim_false);
		if (in_str)
			TString_Delete(in_str);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_input_pix);
}
