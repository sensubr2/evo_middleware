/*
	nf_webdatamanager_browser.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/libnf.h>

/* ---------
  PageDepot
-----------*/

SLIM_API slim_bool
TWebDataManager_RemoveFormPassword(TWebDataManager *self, slim_pix in_text_pix)
{
	slim_pix pass_pix;
	if(!in_text_pix)
		return slim_false;
	pass_pix = TWebDataManager_FormPasswordItem(self, in_text_pix);
	if(!pass_pix)
		return slim_false;
	TWebDataManager_CancelFlag(self, in_text_pix, SLIM_WEBDATA_FLAG_HAS_FORM);
	TWebDataManager_UnchainFormItem(self, in_text_pix);
	TWebDataManager_RemoveFormItem(self, pass_pix);
	return slim_true;
}

static slim_int
TWebDataInput_AppendFromPane(TWebDataInput *self,  TBrowserPane *in_pane, slim_pix in_form_pix, slim_pix in_page_input)
{
	TPageDepot *depot;
	TPageForm *form;
	TPageInput *page_input;
	TURLString url;
	TFixedString form_name, form_id, input_name;
	slim_int input_items;

	input_items = 0;
	form_name = form_id = input_name = slim_nil;
	depot = &in_pane->fPageDepot;
	url = TBrowserPane_URL(in_pane);
	if(url)
		input_items++;

	form = TPageDepot_LockItem(depot, in_form_pix);
	if(form->fFormName) {
		if(self){
			form_name = FixedString_NewTS(form->fFormName);
			if(!form_name){
				TPageDepot_UnlockItem(depot, in_form_pix);
				goto memory_error_exit;
			}
		}
		input_items++;
	}
	if(form->fFormID) {
		if(self){
			form_id = FixedString_NewTS(form->fFormID);
			if(!form_id){
				TPageDepot_UnlockItem(depot, in_form_pix);
				goto memory_error_exit;
			}
		}
		input_items++;
	}
	TPageDepot_UnlockItem(depot, in_form_pix);

	page_input = TPageDepot_LockItem(depot, in_page_input);
	if(page_input->uCommon.fName) {
		if(self){
			input_name = FixedString_NewTS(page_input->uCommon.fName);
			if(!input_name){
				TPageDepot_UnlockItem(depot, in_page_input);
				goto memory_error_exit;
			}
		}
		input_items++;
	}
	TPageDepot_UnlockItem(depot, in_page_input);

	if(!self)
		goto exit;

	input_items = 0;
	if(url) {
		if(!TWebDataInput_Append(self, (slim_opaque)url, SLIM_WEBDATA_TYPE_URL))
			goto memory_error_exit;
		input_items++;
	}
	if(form_name) {
		if(!TWebDataInput_Append(self, (slim_opaque)form_name, SLIM_WEBDATA_TYPE_FORMNAME))
			goto memory_error_exit;
		input_items++;
	}
	if(form_id) {
		if(!TWebDataInput_Append(self, (slim_opaque)form_id, SLIM_WEBDATA_TYPE_FORMID))
			goto memory_error_exit;
		input_items++;
	}
	if(input_name) {
		if(!TWebDataInput_Append(self, (slim_opaque)input_name, SLIM_WEBDATA_TYPE_NAME))
			goto memory_error_exit;
		input_items++;
	}

memory_error_exit:
	if(input_name)
		TFixedString_Delete(input_name);
	if(form_name)
		TFixedString_Delete(form_name);
	if(form_id)
		TFixedString_Delete(form_id);
exit:
	return input_items;
}

static TString
TWebDataManager_GetFormPassword(TWebDataManager *self, slim_pix in_info_pix)
{
	TString passwd;
	TWebDataInfo_Form *info;
	slim_pix passwd_pix;

	passwd = slim_nil;
	passwd_pix = TWebDataManager_NextFormItem(self, in_info_pix);
	if(passwd_pix == slim_pix_nil)
		return slim_nil;
	info = TTree_LocateItem(&self->fTree, passwd_pix);
	passwd = info->fValue;
	TTree_UnlocateItem(&self->fTree, passwd_pix);
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	if(self->fDebugProc && passwd){
		(*self->fDebugProc)("Password: %s", TString_Lock(passwd));
		TString_Unlock(passwd);
	}
#endif
	return passwd;
}

SLIM_API slim_bool
TWebDataManager_RegisteredDataIsCrypted(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix,
								 slim_pix in_page_input)
{
	TWebDataIterator *itr;
	TWebDataInput input;
	slim_int input_items, inputed_items, param;
	slim_pix pix;
	slim_bool found=slim_false;

	if(in_form_pix == slim_pix_nil)
		return slim_false;
	if(in_page_input == slim_pix_nil)
		return slim_false;
	if(in_pane == slim_nil)
		return slim_false;

	input_items = TWebDataInput_AppendFromPane(slim_nil, in_pane, in_form_pix, in_page_input);
	if(input_items == 0)
		goto exit;
	if(!TWebDataInput_Initialize(&input, input_items))
		goto exit;
	inputed_items = TWebDataInput_AppendFromPane(&input, in_pane, in_form_pix, in_page_input);
	if(input_items != inputed_items)
		goto input_error_exit;
	pix = TWebDataManager_FindInfo(self, &input, slim_nil, 0, &param);
	if(pix == slim_pix_nil)
		goto input_error_exit;
	itr = TWebDataManager_Iterator(self, pix, param, slim_nil, 0);
	if(!itr)
		goto input_error_exit;
	do{
		if(TWebDataIterator_IsCrypted(itr)){
			found = slim_true;
			break;
		}
	}while(TWebDataIterator_Next(itr));

	TWebDataIterator_Finalize(itr);
input_error_exit:
	TWebDataInput_Finalize(&input);
exit:
	return found;
}

SLIM_API slim_bool
TWebDataManager_RemoveTextAndPassword(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix,
								 slim_pix in_page_input, slim_char *in_text, slim_int in_len)
{
	TWebDataInput input;
	slim_int input_items, inputed_items;
	slim_pix pix;
	slim_bool ok=slim_false;

	if(in_form_pix == slim_pix_nil)
		return slim_false;
	if(in_page_input == slim_pix_nil)
		return slim_false;
	if(in_pane == slim_nil)
		return slim_false;

	input_items = TWebDataInput_AppendFromPane(slim_nil, in_pane, in_form_pix, in_page_input);
	if(input_items == 0)
		goto exit;
	if(!TWebDataInput_Initialize(&input, input_items))
		goto exit;
	inputed_items = TWebDataInput_AppendFromPane(&input, in_pane, in_form_pix, in_page_input);
	if(input_items != inputed_items)
		goto input_error_exit;
	pix = TWebDataManager_FindInfo(self, &input, in_text, in_len, slim_nil);
	if(pix == slim_pix_nil)
		goto input_error_exit;

	TWebDataManager_RemoveFormItem(self, pix);
	ok = slim_true;

input_error_exit:
	TWebDataInput_Finalize(&input);
exit:
	return ok;
}

SLIM_API slim_bool
TWebDataManager_RemovePassword(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix,
								 slim_pix in_page_input, slim_char *in_pass, slim_int in_pass_len, slim_char *in_text, slim_int in_text_len)
{
	TWebDataInput input;
	slim_int input_items, inputed_items, param;
	slim_pix pass_pix, text_pix, pix;
	slim_bool ok=slim_false;

	if(in_form_pix == slim_pix_nil)
		return slim_false;
	if(in_page_input == slim_pix_nil)
		return slim_false;
	if(in_pane == slim_nil)
		return slim_false;

	input_items = TWebDataInput_AppendFromPane(slim_nil, in_pane, in_form_pix, in_page_input);
	if(input_items == 0)
		goto exit;
	if(!TWebDataInput_Initialize(&input, input_items))
		goto exit;
	inputed_items = TWebDataInput_AppendFromPane(&input, in_pane, in_form_pix, in_page_input);
	if(input_items != inputed_items)
		goto input_error_exit;
	pass_pix = TWebDataManager_FindInfo(self, &input, in_pass, in_pass_len, slim_nil);
	if(pass_pix == slim_pix_nil)
		goto input_error_exit;
	text_pix = TWebDataManager_FindInfo(self, &input, in_text, in_text_len, &param);
	if(text_pix == slim_pix_nil)
		goto input_error_exit;
	pix = TWebDataManager_FormPasswordItem(self, text_pix);
	if(pix == pass_pix){
		TWebDataManager_RemoveFormPassword(self, text_pix);
		ok = slim_true;
	}

input_error_exit:
	TWebDataInput_Finalize(&input);
exit:
	return ok;
}

SLIM_API TString
TWebDataManager_PasswordFromSelectedItem(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix,
								 slim_pix in_page_input, slim_char *in_text, slim_int in_len, slim_pix *out_info)
{
	TWebDataInput input;
	TString passwd;
	slim_int input_items, inputed_items;
	slim_pix pix;

	if(in_form_pix == slim_pix_nil)
		return slim_nil;
	if(in_page_input == slim_pix_nil)
		return slim_nil;
	if(in_pane == slim_nil)
		return slim_nil;

	passwd = slim_nil;
	input_items = TWebDataInput_AppendFromPane(slim_nil, in_pane, in_form_pix, in_page_input);
	if(input_items == 0)
		goto exit;
	if(!TWebDataInput_Initialize(&input, input_items))
		goto exit;
	inputed_items = TWebDataInput_AppendFromPane(&input, in_pane, in_form_pix, in_page_input);
	if(input_items != inputed_items)
		goto input_error_exit;
	pix = TWebDataManager_FindInfo(self, &input, in_text, in_len, slim_nil);
	if(pix == slim_pix_nil)
		goto input_error_exit;
	passwd = TWebDataManager_GetFormPassword(self, pix);
	if(out_info){
		*out_info = TWebDataManager_NextFormItem(self, pix);
	}

input_error_exit:
	TWebDataInput_Finalize(&input);
exit:
	return passwd;
}

SLIM_API TWebDataIterator *
TWebDataManager_IteratorFromInput(TWebDataManager *self, slim_pix in_form_pix, TAWSEventListener *in_evl, slim_char *in_str, slim_int in_len)
{
	TAWSPageInputEventListener *evl_input = (TAWSPageInputEventListener *)in_evl;

	if(evl_input->fBase.fType != SLIM_AWSEVL_TYPE_PAGEINPUT)
		return slim_nil;
	return TWebDataManager_IteratorFromPane(self, evl_input->fPane, in_form_pix, evl_input->fPix, in_str, in_len);
}

SLIM_API TWebDataIterator *
TWebDataManager_IteratorFromPane(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix,
								 slim_pix in_page_input, slim_char *in_str, slim_int in_len)
{
	TWebDataIterator *itr;
	TWebDataInput input;
	slim_int param, input_items, inputed_items;
	slim_pix pix;

	if(in_form_pix == slim_pix_nil)
		return slim_nil;
	if(in_page_input == slim_pix_nil)
		return slim_nil;
	if(in_pane == slim_nil)
		return slim_nil;

	itr = slim_nil;
	input_items = TWebDataInput_AppendFromPane(slim_nil, in_pane, in_form_pix, in_page_input);
	if(input_items == 0)
		goto exit;
	if(!TWebDataInput_Initialize(&input, input_items))
		goto exit;
	inputed_items = TWebDataInput_AppendFromPane(&input, in_pane, in_form_pix, in_page_input);
	if(input_items != inputed_items)
		goto input_error_exit;

	pix = TWebDataManager_FindInfo(self, &input, in_str, in_len, &param);
	if(pix == slim_pix_nil)
		goto input_error_exit;
	itr = TWebDataManager_Iterator(self, pix, param, in_str, in_len);

input_error_exit:
	TWebDataInput_Finalize(&input);
exit:
	return itr;
}

SLIM_API slim_bool
TWebDataManager_RegisterFormDataFromCommand(TWebDataManager * self, TBrowserCommand *in_cmd)
{
	TBrowserPane *pane;
	slim_pix form_pix;

	switch(in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		pane = in_cmd->u.SetLocation.fSrcPane;
		form_pix = in_cmd->u.SetLocation.fFormPix;
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		pane = in_cmd->u.OpenWindow.fSrcPane;
		form_pix = in_cmd->u.OpenWindow.fFormPix;
		break;
	default:
		return slim_false;
	}
	return TWebDataManager_RegisterFormDataFromPane(self, pane, form_pix);
}

SLIM_API slim_bool
TWebDataManager_RegisterFormDataFromPane(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_page_form)
{
	TPageDepot *depot;
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageForm *form;
	TPageInput *page_input;
	TURLString url;
	TString form_name, form_id, input_name, input_value;
	slim_bool result, regist, is_pass, is_text;
	slim_pix info_pix, passwd_pix;

	if (in_pane == slim_nil || in_page_form == slim_pix_nil)
		return slim_true;

	form_name = form_id = input_name = input_value = slim_nil;
	info_pix = passwd_pix = slim_pix_nil;
	regist = is_pass = slim_false;
	result = slim_true;
	depot = &in_pane->fPageDepot;
	tree = &depot->fTree;
	url = TBrowserPane_URL(in_pane);

	form = TPageDepot_LocateItem(depot, in_page_form);
	form_name = form->fFormName;
	form_id = form->fFormID;
	TPageDepot_UnlocateItem(depot, in_page_form);
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	(*self->fDebugProc)(("TPageDepot_RegisterFormDataToWebDataManager start"));
#endif

	if (TDepotTree_BeginVisit(tree, in_page_form, &visit)){
		page_input = TDepotTree_VisitFirstChild(tree, &visit);
		while(page_input) {
			if (!(page_input->uCommon.fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED)) {

				input_name = page_input->uCommon.fName;
				regist = is_text = is_pass = slim_false;
				input_value = slim_nil;
				switch (page_input->uCommon.fControlType) {
				case SLIM_PAGEINPUT_PASSWORD:
					is_pass = slim_true;
					/* fall through */
				case SLIM_PAGEINPUT_TEXT:
				case SLIM_PAGEINPUT_NUMBER:
				case SLIM_PAGEINPUT_DATETIME:
				case SLIM_PAGEINPUT_DATE:
				case SLIM_PAGEINPUT_MONTH:
				case SLIM_PAGEINPUT_WEEK:
				case SLIM_PAGEINPUT_TIME:
				case SLIM_PAGEINPUT_DATETIME_LOCAL:
					if(!is_pass)
						is_text = slim_true;
					input_value = page_input->uInputCommon.fValue;
					if (!(input_value && input_name))
						break;
					regist = slim_true;
					break;
				default:
					regist = slim_false;
					break;
				}

				if(!input_value || (page_input->uCommon.fDefaultValue && TString_EqualTS(input_value, page_input->uCommon.fDefaultValue)) ){
					regist = slim_false;
				}
				if(regist) {
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
					if (self->fDebugProc) {
						slim_char *str;
						(*self->fDebugProc)("TPageDepot_RegisterFormDataToWebDataManager");
						if(form_name){
							str = TString_Lock(form_name);
							(*self->fDebugProc)("form_name: %s", str);
							TString_Unlock(form_name);
						}
						if(form_id){
							str = TString_Lock(form_id);
							(*self->fDebugProc)("form_id: %s", str);
							TString_Unlock(form_id);
						}
						if(input_name){
							str = TString_Lock(input_name);
							(*self->fDebugProc)("input_name: %s", str);
							TString_Unlock(input_name);
						}
						if(input_value){
							str = TString_Lock(input_value);
							(*self->fDebugProc)("input_value: %s", str);
							TString_Unlock(input_value);
						}
					}
#endif
					/* if it backs "slim_false", only find a same form item */
					if(TWebDataManager_PrependFormData(self, url, form_name, form_id, input_name,
														input_value)) {
						if(is_pass) {
							passwd_pix = self->fLRUFirstPix;
							TWebDataManager_SetFlag(self, passwd_pix, SLIM_WEBDATA_FLAG_PASS);
						}else if(is_text){
							info_pix = self->fLRUFirstPix;
						}
						if(passwd_pix && info_pix){
							if(is_text){
								TWebDataManager_ChainFirstInfo(self, passwd_pix);
							}
							TWebDataManager_ChainFormItem(self, info_pix, passwd_pix);
							TWebDataManager_SetFlag(self, info_pix, SLIM_WEBDATA_FLAG_HAS_FORM);
							info_pix = passwd_pix = slim_pix_nil;
						}
					}else{
						result = slim_false;
					}/* prepend data */
				}/* regist */
			}/* flag not disabled */
			page_input = TDepotTree_VisitNext(tree, &visit);
		}/* while page_input */
	}/* begin visit */
	TDepotTree_EndVisit(tree, &visit);

	return result;
}

SLIM_API slim_bool
TWebDataManager_SetPasswordToSelectedForm(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_page_form, slim_pix in_info)
{
	TWebDataInfo_Form *info;
	TWebDataList *list;
	TPageDepot *depot;
	TDepotTree *tree;
	TPageInput *page_input;
	TPageInputValue value;
	TAWSControl *control;
	TFixedString input_name;
	TString passwd;
	slim_bool result;
	slim_pix pix, list_pix;
	
	input_name = slim_nil;
	passwd = slim_nil;
	pix = slim_pix_nil;
	result = slim_false;
	TPageInputValue_Tidy(&value, slim_true);
	depot = &in_pane->fPageDepot;
	tree = &depot->fTree;

	if(in_page_form == slim_pix_nil)
		return slim_true;
	if(in_info == slim_pix_nil)
		return slim_false;
	list_pix = TTree_Parent(&self->fTree, in_info);
	if(list_pix == slim_pix_nil)
		return slim_false;

	info = TTree_LocateItem(&self->fTree, in_info);
	passwd = info->fValue;
	TTree_UnlocateItem(&self->fTree, in_info);
	if(passwd == slim_nil)
		return slim_false;
	list = TTree_LocateItem(&self->fTree, list_pix);
	input_name = (TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey;
	TTree_UnlocateItem(&self->fTree, list_pix);
	if(input_name == slim_nil)
		return slim_false;

	pix = TDepotTree_FirstChild(tree, in_page_form);
	while(pix) {
		page_input = TDepotTree_LockItem(tree, pix);
		if (!(page_input->uCommon.fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED) &&
			(page_input->uCommon.fControlType == SLIM_PAGEINPUT_PASSWORD) &&
				(page_input->uCommon.fName && TFixedString_EqualTS(input_name, page_input->uCommon.fName) )) {
			control = &page_input->uInputCommon.fAWSControl;
			if(control != slim_nil){
				if(TPageDepot_GetInputValue(depot, pix, &value)){
					if(value.u.fText.fText){
						TString_Delete(value.u.fText.fText);
					}
					value.u.fText.fText = passwd;
					result = TBrowserPane_AWSSetControlValue(in_pane, *control, &value);
					TDepotTree_UnlockItem(tree, pix);
					break;
				}
			}
		}
		TDepotTree_UnlockItem(tree, pix);
		pix = TDepotTree_NextItem(tree, pix);
	}

	return result;
}
