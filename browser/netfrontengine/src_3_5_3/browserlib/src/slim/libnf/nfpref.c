/*
	preference.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libnf.h>

/* macro */

/* type */

/* variable */

/* function */
static slim_bool TPrefItem_InitWithDefault(TPrefItem *in_param, TPref **in_pref, TPrefData *inout_val);

static slim_bool TPrefSignalSlot_Initialize(TPrefSignalSlot *self);
static void TPrefSignalSlot_Finalize(TPrefSignalSlot *self);

static slim_bool TPrefSet_SignalAdd(TPrefSet *self, slim_int in_id);
void TPrefSet_SignalEmit(TPrefSet *self, slim_int in_id, slim_opaque in_param);

static slim_pix TPrefSignalSlot_FindEmitter(TPrefSignalSlot *self, void *in_obj);
static slim_pix TPrefSignalSlot_FindSignal(TPrefSignalSlot *self, slim_pix in_owner, slim_int in_id);
static slim_pix TPrefSignalSlot_FindReceiver(TPrefSignalSlot *self, slim_pix in_owner, slim_opaque in_receiver, TPrefSignalReceiveProc in_proc);


slim_bool
TPref_Initialize(TPref *in_pref, TProfile *in_prof, slim_char *in_section)
{
	slim_int len;
	SLIM_ENTER(TPref_Initialize);
	SLIM_ASSERT(in_pref != slim_nil && in_prof != slim_nil && in_section != slim_nil);
	if (in_pref == slim_nil || in_prof == slim_nil || in_section == slim_nil)
		return slim_false;

	/* save root path */
	/* delete last separator if there */
	len = slim_strlen(in_section);
	while (len > 0 && in_section[len - 1] == SLIM_PROFILE_PATH_SEPARATOR)
		len--;
	in_pref->fRootSection = String_NewSS(in_section, len);
	if (in_pref->fRootSection == slim_nil)
		return slim_false;
	in_pref->fProfile = in_prof;
	TProfile_Initialize(&in_pref->fCurrent);
	return slim_true;
}

slim_bool
TPref_Finalize(TPref *in_pref)
{
	SLIM_ENTER(TPref_Finalize);
	SLIM_ASSERT(in_pref != slim_nil);
	if (in_pref == slim_nil)
		return slim_false;

	if (in_pref->fRootSection)
		TString_Delete(in_pref->fRootSection);

	in_pref->fRootSection = slim_nil;
	in_pref->fProfile = slim_nil;
	TProfile_Finalize(&in_pref->fCurrent);

	return slim_true;
}

slim_bool
TPref_ChangeCurrent(TPref *in_pref, slim_char *in_current)
{
	TString path;
	TStringFormatCookie fmt;
	slim_bool ret;

	SLIM_ENTER(TPref_ChangeCurrent);

	SLIM_ASSERT(in_pref != slim_nil && in_current != slim_nil);
	if (in_pref == slim_nil || in_current == slim_nil)
		return slim_false;
	TProfile_Finalize(&in_pref->fCurrent);
	path = String_NewTS(in_pref->fRootSection);
	TString_StartFormat(path, &fmt);
	if (!TString_FormatChar(path, &fmt, SLIM_PROFILE_PATH_SEPARATOR)) {
		TString_EndFormat(path, &fmt);
		return slim_false;
	}
	if (!TString_FormatSS(path, &fmt, in_current, slim_strlen(in_current))) {
		TString_EndFormat(path, &fmt);
		return slim_false;
	}
	TString_EndFormat(path, &fmt);
	ret = TProfile_SubSection(in_pref->fProfile, TString_Lock(path), &in_pref->fCurrent);
	TString_Unlock(path);
	TString_Delete(path);
	return ret;
}

slim_bool
TPref_Read(TPref *in_pref, slim_char *in_section, slim_char *in_name, TPrefData *out_data)
{
	slim_int type, size;
	slim_opaque value;
	slim_bool ret;

	SLIM_ENTER(TPref_Read);
	SLIM_ASSERT(in_pref != slim_nil && in_section != slim_nil && in_name != slim_nil && out_data != slim_nil);
	if (in_pref == slim_nil || in_section == slim_nil || in_name == slim_nil || out_data == slim_nil)
		return slim_false;

	ret = TProfile_ReadAny(&in_pref->fCurrent, in_section, in_name, &value, &size, &type);
	if (ret) {
		out_data->fType = type;
		switch (type) {
		case SLIM_PROFILE_TYPE_INTEGER:
			out_data->fValue.fInteger = (slim_int)value;
			break;
		case SLIM_PROFILE_TYPE_STRING:
			out_data->fValue.fString = (TString)value;
			break;
		case SLIM_PROFILE_TYPE_BINARY:
			out_data->fValue.fBinary = (slim_vhandle)value;
			break;
		default:
			ret = slim_false;
		}
	}
	return ret;
}

slim_bool
TPref_Write(TPref *in_pref, slim_char *in_section, slim_char *in_name, TPrefData *in_data)
{
	slim_bool ret;

	SLIM_ENTER(TPref_Write);
	SLIM_ASSERT(in_pref != slim_nil && in_section != slim_nil && in_name != slim_nil && in_data != slim_nil);
	if (in_pref == slim_nil || in_section == slim_nil || in_name == slim_nil || in_data == slim_nil)
		return slim_false;

	switch (in_data->fType) {
	case SLIM_PROFILE_TYPE_INTEGER:
		ret = TProfile_WriteInt(&in_pref->fCurrent, in_section, in_name, in_data->fValue.fInteger);
		break;
	case SLIM_PROFILE_TYPE_STRING:
		ret = TProfile_WriteString(&in_pref->fCurrent, in_section, in_name, in_data->fValue.fString);
		break;
	case SLIM_PROFILE_TYPE_BINARY:
		ret = TProfile_WriteBinary(&in_pref->fCurrent, in_section, in_name, in_data->fValue.fBinary, slim_vhandle_size(in_data->fValue.fBinary));
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = slim_false;
	}
	return ret;
}

slim_bool
TPref_WriteX(TPref *in_pref, slim_char *in_section, slim_char *in_name, TPrefData *in_data)
{
	slim_bool ret;

	SLIM_ENTER(TPref_WriteX);
	SLIM_ASSERT(in_pref != slim_nil && in_section != slim_nil && in_name != slim_nil && in_data != slim_nil);
	if (in_pref == slim_nil || in_section == slim_nil || in_name == slim_nil || in_data == slim_nil)
		return slim_false;

	switch (in_data->fType) {
	case SLIM_PROFILE_TYPE_INTEGER:
		ret = TProfile_WriteInt(&in_pref->fCurrent, in_section, in_name, in_data->fValue.fInteger);
		break;
	case SLIM_PROFILE_TYPE_STRING:
		ret = TProfile_WriteStringX(&in_pref->fCurrent, in_section, in_name, in_data->fValue.fString);
		break;
	case SLIM_PROFILE_TYPE_BINARY:
		ret = TProfile_WriteBinaryX(&in_pref->fCurrent, in_section, in_name, in_data->fValue.fBinary, slim_vhandle_size(in_data->fValue.fBinary));
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = slim_false;
	}
	return ret;
}

slim_bool
TPrefSet_Initialize(TPrefSet *in_prefset, TPref *in_pref[], slim_int in_nitems, TPrefItem *in_items)
{
	slim_int i;
	SLIM_ENTER(TPrefSet_Initialize);

	SLIM_ASSERT(in_prefset != slim_nil && in_pref != slim_nil && in_nitems != 0 && in_items != slim_nil);
	if (in_prefset == slim_nil || in_pref == slim_nil || in_nitems == 0 || in_items == slim_nil)
		return slim_false;
	in_prefset->fPrefs = in_pref;
	in_prefset->fnItems = in_nitems;
	in_prefset->fItems = in_items;

	for (i = 0; i < in_nitems; i++) {
		TPrefData val;
		TPrefItem *pItem;
		
		pItem = &in_items[i];
		if (!TPref_Read(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, &val))
		  TPrefItem_InitWithDefault(pItem, in_prefset->fPrefs, &val);
	}
	TPrefSignalSlot_Initialize(&in_prefset->fSignalSlot);

	/* regist signal */
	TPrefSet_SignalAdd(in_prefset, PREF_SIGNAL_VALUECHANGED);
	TPrefSet_SignalAdd(in_prefset, PREF_SIGNAL_ALLCHANGED);

	return slim_true;
}

slim_bool
TPrefSet_Finalize(TPrefSet *in_prefset)
{
	SLIM_ENTER(TPrefSet_Finalize);
	TPrefSignalSlot_Finalize(&in_prefset->fSignalSlot);
	return slim_true;
}

slim_bool
TPrefSet_SetDataExchangeProc(TPrefSet *in_prefset, slim_opaque (*in_finditem)(struct TPrefSet_ *, slim_opaque, struct TPrefItem_ *), slim_bool (*in_convert)(struct TPrefItem_ *, slim_opaque, TPrefData *, slim_int))
{
	SLIM_ENTER(TPrefSet_SetDataExchangeProc);
	SLIM_ASSERT(in_prefset != slim_nil);
	if (in_prefset == slim_nil)
		return slim_false;
	SLIM_ASSERT(in_finditem != slim_nil && in_convert != slim_nil);
	if (in_finditem == slim_nil || in_convert == slim_nil)
		return slim_false;

	in_prefset->fFindItemProc = in_finditem;
	in_prefset->fConvertProc = in_convert;
	return slim_true;
}

slim_bool
TPrefSet_PrefLoadDefault(TPrefSet *in_prefset, slim_int in_npref)
{
	slim_int i;
	SLIM_ENTER(TPrefSet_PrefLoadDefault);

	SLIM_ASSERT(in_prefset != slim_nil);
	if (in_prefset == slim_nil)
		return slim_false;

	for (i = 0; i < in_prefset->fnItems; i++) {
		TPrefData val;
		TPrefItem *pItem;
			
		pItem = &in_prefset->fItems[i];
		if (in_npref==-1 || pItem->fPref==in_npref)
			TPrefItem_InitWithDefault(pItem, in_prefset->fPrefs, &val);
	}
	TPrefSet_SignalEmit(in_prefset, PREF_SIGNAL_ALLCHANGED, (slim_opaque)in_npref);
	return slim_true;
}

slim_bool
TPrefSet_LoadMissingPrefItems(TPrefSet *in_prefset)
{
	slim_int i;
	slim_bool need_signal;
	SLIM_ENTER(TPrefSet_LoadMissingPrefItems);

	SLIM_ASSERT(in_prefset != slim_nil);
	if (in_prefset == slim_nil)
		return slim_false;

	need_signal = slim_false;
	for (i = 0; i < in_prefset->fnItems; i++) {
		TPrefData val;
		TPrefItem *pItem;
		
		pItem = &in_prefset->fItems[i];
		if (!TPref_Read(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, &val)) {
			TPrefItem_InitWithDefault(pItem, in_prefset->fPrefs, &val);
			need_signal = slim_true;
		}
	}

	if (need_signal)
		TPrefSet_SignalEmit(in_prefset, PREF_SIGNAL_ALLCHANGED, (slim_opaque)i);
	return slim_true;
}

slim_bool
TPrefSet_Read(TPrefSet *in_prefset, slim_int in_id, TPrefData *out_val)
{
	slim_int i;
	TPrefItem *pItem;

	SLIM_ENTER(TPrefSet_Read);
	SLIM_ASSERT(in_prefset != slim_nil && out_val != slim_nil);
	if (in_prefset == slim_nil || out_val == slim_nil)
		return slim_false;

	for (i = 0; i < in_prefset->fnItems; i++) {
		pItem = &in_prefset->fItems[i];

		if (pItem->fItemID == in_id)
			return TPref_Read(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, out_val);
	}
	return slim_false;
}

slim_bool
TPrefSet_Write(TPrefSet *in_prefset, slim_int in_id, TPrefData *in_val)
{
	slim_int i;
	TPrefItem *pItem;

	SLIM_ENTER(TPrefSet_Write);
	SLIM_ASSERT(in_prefset != slim_nil && in_val != slim_nil);
	if (in_prefset == slim_nil || in_val == slim_nil)
		return slim_false;

	for (i = 0; i < in_prefset->fnItems; i++) {
		pItem = &in_prefset->fItems[i];

		if (pItem->fItemID == in_id) {
			slim_bool ret;
			ret = TPref_Write(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, in_val);
			TPrefSet_SignalEmit(in_prefset, PREF_SIGNAL_VALUECHANGED, (slim_opaque)in_id);
			return ret;
		}
	}
	return slim_false;
}

slim_bool
TPrefSet_WriteX(TPrefSet *in_prefset, slim_int in_id, TPrefData *in_val)
{
	slim_int i;
	TPrefItem *pItem;

	SLIM_ENTER(TPrefSet_WriteX);
	SLIM_ASSERT(in_prefset != slim_nil && in_val != slim_nil);
	if (in_prefset == slim_nil || in_val == slim_nil)
		return slim_false;

	for (i = 0; i < in_prefset->fnItems; i++) {
		pItem = &in_prefset->fItems[i];

		if (pItem->fItemID == in_id) {
			slim_bool ret;
			ret = TPref_WriteX(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, in_val);
			TPrefSet_SignalEmit(in_prefset, PREF_SIGNAL_VALUECHANGED, (slim_opaque)in_id);
			return ret;
		}
	}
	return slim_false;
}

static slim_bool
TPrefItem_InitWithDefault(TPrefItem *in_param, TPref **in_pref, TPrefData *inout_val)
{
	/* no parameter found,  initialize it with default data */
	inout_val->fType = in_param->fParameterType;
	switch(inout_val->fType) {
	case SLIM_PROFILE_TYPE_INTEGER:
		inout_val->fValue.fInteger = (slim_int)in_param->fDefault;
		break;
	case SLIM_PROFILE_TYPE_STRING:
		if (in_param->fDefault)
			inout_val->fValue.fString = String_NewCS((slim_char *)in_param->fDefault);
		else
			inout_val->fValue.fString = String_NewCS(SLIM_T(""));
		break;
	case SLIM_PROFILE_TYPE_BINARY:
		/* Ugh! no default value could not be specified. */
		inout_val->fValue.fBinary = slim_vhandle_alloc(4);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	TPref_WriteX(in_pref[in_param->fPref], in_param->fSection, in_param->fName, inout_val);

	return slim_true;
}

slim_bool
TPrefSet_Update(TPrefSet *in_prefset, slim_opaque in_wnd, slim_int in_direction)
{
	slim_int i;
	TPrefData val;

	if (in_prefset->fFindItemProc == slim_nil) {
		SLIM_ASSERT_MSG(in_prefset->fFindItemProc != slim_nil, "TPrefSet_Update(): fFindItemProc not set.");
		return slim_false;
	}

	for (i = 0; i < in_prefset->fnItems; i++) {
		slim_opaque control;
		TPrefItem *pItem;

		pItem = &in_prefset->fItems[i];
		control = (*in_prefset->fFindItemProc)(in_prefset, in_wnd, pItem);
		if (control) {
			if (in_direction == PARAMETER_UPDATE_LOAD) {
				/* transfer parameter data to window */

				/* read data */
				if (!TPref_Read(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, &val))
					TPrefItem_InitWithDefault(pItem, in_prefset->fPrefs, &val);

				/* transfer data */
				if (pItem->fConvertProc) {
					if (!(*pItem->fConvertProc)(pItem, control, &val, in_direction))
						return slim_false;
				} else {
					if (!(*in_prefset->fConvertProc)(pItem, control, &val, in_direction))
						return slim_false;
				}
			} else /* if (in_direction == PARAMETER_UPDATE_SAVE) */ {
				/* transfer parameter data from window */
				val.fType = pItem->fParameterType;
				/* transfer data */
				if (pItem->fConvertProc) {
					if (!(*pItem->fConvertProc)(pItem, control, &val, in_direction))
						return slim_false;
				} else {
					if (!(*in_prefset->fConvertProc)(pItem, control, &val, in_direction))
						return slim_false;
				}

				/* write data */
				if (!TPref_Write(in_prefset->fPrefs[pItem->fPref], pItem->fSection, pItem->fName, &val)) {
					if (val.fType == SLIM_PROFILE_TYPE_STRING)
						TString_Delete(val.fValue.fString);
					return slim_false;
				}
				if (val.fType == SLIM_PROFILE_TYPE_STRING)
					TString_Delete(val.fValue.fString);
			}
		}
	}
	return slim_true;
}

slim_bool
TPrefSet_Connect(TPrefSet *self, slim_int in_signal, slim_opaque in_receiver, TPrefSignalReceiveProc in_proc)
{
	TPrefSignalReceiver receiver;
	slim_pix pix,item_pix;
	TTree *tree;
	
	tree = &self->fSignalSlot.fSignalTree;
	if ((pix=TPrefSignalSlot_FindEmitter(&self->fSignalSlot, self))==slim_pix_nil)
		return slim_false;
	if ((pix=TPrefSignalSlot_FindSignal(&self->fSignalSlot, pix, in_signal))==slim_pix_nil)
		return slim_false;
	if (TPrefSignalSlot_FindReceiver(&self->fSignalSlot, pix, in_receiver, in_proc)!=slim_pix_nil)
		return slim_true;
	item_pix = TTree_NewItem(tree, sizeof(TPrefSignalReceiver));
	if (item_pix==slim_pix_nil)
		return slim_false;
	receiver.fReceiver = in_receiver;
	receiver.fProc = in_proc;
	TTree_SetItem(tree, item_pix, &receiver, sizeof(TPrefSignalReceiver));
	TTree_ChainChildFirst(tree, pix, item_pix);
	return slim_true;
}

void
TPrefSet_Disconnect(TPrefSet *self, slim_int in_signal, slim_opaque in_receiver, TPrefSignalReceiveProc in_proc)
{
	TTree *tree;
	slim_pix pix;

	tree = &self->fSignalSlot.fSignalTree;
	if ((pix=TPrefSignalSlot_FindEmitter(&self->fSignalSlot, self))==slim_pix_nil)
		return;
	if ((pix=TPrefSignalSlot_FindSignal(&self->fSignalSlot, pix, in_signal))==slim_pix_nil)
		return;
	if ((pix=TPrefSignalSlot_FindReceiver(&self->fSignalSlot, pix, in_receiver, in_proc))==slim_pix_nil)
		return;
	TTree_Remove(tree, pix);
}

static slim_bool
TPrefSet_SignalAdd(TPrefSet *self, slim_int in_id)
{
	slim_pix emit_pix,sig_pix;
	TTree *tree;
	
	tree = &self->fSignalSlot.fSignalTree;
	/* register emit object */
	emit_pix = TPrefSignalSlot_FindEmitter(&self->fSignalSlot, self);
	if (emit_pix==slim_pix_nil){
		emit_pix = TTree_NewItem(tree, sizeof(void*));
		if (emit_pix==slim_pix_nil)
			return slim_false;
		TTree_SetItem(tree, emit_pix, &self, sizeof(void*));
		TTree_ChainChildFirst(tree, TTree_Root(tree), emit_pix);
	}
	/* register emit signalID */
	sig_pix = TPrefSignalSlot_FindSignal(&self->fSignalSlot, emit_pix, in_id);
	if (sig_pix!=slim_pix_nil)
		return slim_true;
	sig_pix = TTree_NewItem(tree, sizeof(slim_int));
	if (sig_pix==slim_pix_nil)
		return slim_false;
	TTree_SetItem(tree, sig_pix, &in_id, sizeof(slim_int));
	TTree_ChainChildFirst(tree, emit_pix, sig_pix);
	return slim_true;
}

void
TPrefSet_SignalEmit(TPrefSet *self, slim_int in_id, slim_opaque in_param)
{
	TPrefSignalReceiver receiver;
	TPrefSignal	signal;
	slim_pix pix;
	TTree *tree;

	tree = &self->fSignalSlot.fSignalTree;
	if ((pix=TPrefSignalSlot_FindEmitter(&self->fSignalSlot, self))==slim_pix_nil)
		return;
	if ((pix=TPrefSignalSlot_FindSignal(&self->fSignalSlot, pix, in_id))==slim_pix_nil)
		return;
	/* set signal struct */
	signal.fSource = self;
	signal.fID = in_id;
	signal.fData = in_param;
	/* emit */
	pix =TTree_FirstChild(tree, pix);
	while (pix!=slim_pix_nil){
		/* get item info */
		TTree_GetItem(tree, pix, &receiver, sizeof(TPrefSignalReceiver));
		/* call signal proc */
		if (receiver.fProc)
			(*receiver.fProc)(self, receiver.fReceiver, &signal);
		/* goto next item */
		pix = TTree_Next(tree, pix);
	}
}

static slim_bool
TPrefSignalSlot_Initialize(TPrefSignalSlot *self)
{
	slim_bool ret;
	TTree *tree;
	slim_pix root;

	ret = slim_false;
	tree = &self->fSignalTree;
	if (TTree_Initialize(tree)){
		root = TTree_NewItem(tree, sizeof(slim_int));
		TTree_SetRoot(tree, root);
		if (root==slim_pix_nil)
			TTree_Finalize(tree);
		else
			ret = slim_true;
	}
	return ret;
}

static void
TPrefSignalSlot_Finalize(TPrefSignalSlot *self)
{
	TTree_Finalize(&self->fSignalTree);
}

static slim_pix
TPrefSignalSlot_FindEmitter(TPrefSignalSlot *self, void *in_obj)
{
	void *obj;
	slim_pix pix;
	TTree *tree;

	tree = &self->fSignalTree;
	pix = TTree_FirstChild(tree, TTree_Root(tree));
	while (pix!=slim_pix_nil){
		obj = *((void**)TTree_LocateItem(tree, pix));
		TTree_UnlocateItem(tree, pix);
		if (obj==in_obj)
			break;
		pix = TTree_Next(tree, pix);
	}
	return pix;
}

static slim_pix
TPrefSignalSlot_FindSignal(TPrefSignalSlot *self, slim_pix in_owner, slim_int in_id)
{
	slim_int id;
	slim_pix pix;
	TTree *tree;

	tree = &self->fSignalTree;
	pix = TTree_FirstChild(tree, in_owner);
	while (pix!=slim_pix_nil){
		id = *((slim_int*)TTree_LocateItem(tree, pix));
		TTree_UnlocateItem(tree, pix);
		if (id==in_id)
			break;
		pix = TTree_Next(tree, pix);
	}
	return pix;
}

static slim_pix
TPrefSignalSlot_FindReceiver(TPrefSignalSlot *self, slim_pix in_owner, slim_opaque in_receiver, TPrefSignalReceiveProc in_proc)
{
	TPrefSignalReceiver *receiver;
	slim_pix pix;
	TTree *tree;

	tree = &self->fSignalTree;
	pix = TTree_FirstChild(tree, in_owner);
	while (pix!=slim_pix_nil){
		receiver = (TPrefSignalReceiver*)TTree_LocateItem(tree, pix);
		if (receiver->fReceiver==in_receiver && receiver->fProc==in_proc){
			TTree_UnlocateItem(tree, pix);
			break;
		}
		TTree_UnlocateItem(tree, pix);
		pix = TTree_Next(tree, pix);
	}
	return pix;
}
