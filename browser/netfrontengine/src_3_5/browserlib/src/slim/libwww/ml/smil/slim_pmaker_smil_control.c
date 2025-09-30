/*
	slim_pmaker_smil_contorl.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL


/*
 * utility functions
 */
slim_bool
slim_smil_is_test_attr(slim_int in_tkid)
{
	slim_bool ok;

	switch (in_tkid) {
	case SLIM_TKID_SMILAT_systemAudioDesc:
	case SLIM_TKID_SMILAT_system_bitrate:
	case SLIM_TKID_SMILAT_systemBitrate:
	case SLIM_TKID_SMILAT_system_captions:
	case SLIM_TKID_SMILAT_systemCaptions:
	case SLIM_TKID_SMILAT_systemComponent:
	case SLIM_TKID_SMILAT_systemCPU:
	case SLIM_TKID_SMILAT_system_language:
	case SLIM_TKID_SMILAT_systemLanguage:
	case SLIM_TKID_SMILAT_systemOperatingSystem:
	case SLIM_TKID_SMILAT_systemOverdubOrSubtitle:
	case SLIM_TKID_SMILAT_system_overdub_or_caption:
	case SLIM_TKID_SMILAT_system_required:
	case SLIM_TKID_SMILAT_systemRequired:
	case SLIM_TKID_SMILAT_system_screen_depth:
	case SLIM_TKID_SMILAT_systemScreenDepth:
	case SLIM_TKID_SMILAT_systemScreenSize:
	case SLIM_TKID_SMILAT_system_screen_size:
		ok = slim_true;
		break;
	default:
		ok = slim_false;
	}
	return ok;
}

slim_int
slim_smil_control_tuple_type(slim_int in_attr_name)
{
	slim_int type;

	switch (in_attr_name) {
	case SLIM_SMIL_TEST_ATTR_SYSTEM_AUDIO_DESC:
		type = SLIM_SMIL_TEST_VALUE_TYPE_ENUM;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_BITRATE:
		type = SLIM_SMIL_TEST_VALUE_TYPE_INTEGER;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_CAPTIONS:
		type = SLIM_SMIL_TEST_VALUE_TYPE_ENUM;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_COMPONENT:
		type = SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_CPU:
		type = SLIM_SMIL_TEST_VALUE_TYPE_STRING;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_LANGUAGE:
		type = SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_OPERATING_SYSTEM:
		type = SLIM_SMIL_TEST_VALUE_TYPE_STRING;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_SUBTITLE:
		type = SLIM_SMIL_TEST_VALUE_TYPE_ENUM;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_CAPTION:
		type = SLIM_SMIL_TEST_VALUE_TYPE_ENUM;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_REQUIRED:
		type = SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_DEPTH:
		type = SLIM_SMIL_TEST_VALUE_TYPE_INTEGER;
		break;
	case SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_SIZE:
		type = SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR;
		break;
	default:
		SLIM_ASSERT(slim_false);
		type = SLIM_SMIL_TEST_VALUE_TYPE_ENUM; /* does not make sence */
	}
	return type;
}

slim_int
slim_smil_test_ss_to_enum(slim_char *in_s, slim_int in_len, slim_int *out_enum)
{
	TSMILKeywordInfo *info;

	info = SMILKeywordInfo_CaseFindSS(in_s, in_len);
	if (!info)
		return SLIM_E_INVAL;

	switch (info->fBase.fID) {
	case SLIM_TKID_SMILKW_caption:
		*out_enum = SLIM_SMIL_TEST_VALUE_ENUM_CAPTION;
		break;
	case SLIM_TKID_SMILKW_off:
		*out_enum = SLIM_SMIL_TEST_VALUE_ENUM_OFF;
		break;
	case SLIM_TKID_SMILKW_on:
		*out_enum = SLIM_SMIL_TEST_VALUE_ENUM_ON;
		break;
	case SLIM_TKID_SMILKW_overdub:
		*out_enum = SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB;
		break;
	case SLIM_TKID_SMILKW_subtitle:
		*out_enum = SLIM_SMIL_TEST_VALUE_ENUM_SUBTITLE;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}
	return SLIM_E_OK;
}

slim_int
slim_smil_test_ss_to_integer(slim_char *in_s, slim_int in_len, slim_int *out_val)
{
	slim_int value;
	slim_char *s;
	slim_int len;

	if (0 >= in_len)
		return SLIM_E_INVAL;
	value = slim_ss_atoi(in_s, in_len, &s, &len);
	if (0 < len)
		return SLIM_E_INVAL;
	*out_val = value;
	return SLIM_E_OK;
}

slim_int
slim_smil_test_ss_to_screen_size(slim_char *in_s, slim_int in_len, slim_int *out_width, slim_int *out_height)
{
	slim_bool ok;
	slim_split_ss ss[2];
	slim_char *s;
	slim_int len;
	slim_int width, height;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	ok = slim_splboth_delim(ss, SLIM_T("xX"));
	if (!ok)
		return SLIM_E_INVAL;
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	width  = slim_ss_atoi(ss[1].s, ss[1].len, &s, &len);
	if (0 < len)
		return SLIM_E_INVAL;
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	height = slim_ss_atoi(ss[0].s, ss[0].len, &s, &len);
	if (0 < len)
		return SLIM_E_INVAL;
	*out_width = width;
	*out_height = height;
	return SLIM_E_OK;
}

/*
 * TSMILTestValueDB
 */
slim_bool
TSMILTestValueDB_Initialize(TSMILTestValueDB *self)
{
	slim_bool ok;
	slim_int attr_enum;
	slim_int type;
	slim_pix pix;

	ok = TTree_Initialize(&self->fAllocator);
	if (!ok)
		return slim_false;

	for (attr_enum = 0; attr_enum < SLIM_SMIL_TEST_ATTRS; attr_enum++) {
		type = slim_smil_control_tuple_type(attr_enum);
		switch (type) {
		case SLIM_SMIL_TEST_VALUE_TYPE_ENUM:
			self->fValues[attr_enum].uEnum.fType      = type;
			self->fValues[attr_enum].uEnum.fIsDefined = slim_false;
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_INTEGER:
			self->fValues[attr_enum].uInteger.fType      = type;
			self->fValues[attr_enum].uInteger.fIsDefined = slim_false;
			self->fValues[attr_enum].uInteger.fInteger   = 0;
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR:
			self->fValues[attr_enum].uIntegerPair.fType      = type;
			self->fValues[attr_enum].uIntegerPair.fIsDefined = slim_false;
			self->fValues[attr_enum].uIntegerPair.fInteger1  = 0;
			self->fValues[attr_enum].uIntegerPair.fInteger2  = 0;
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_STRING:
			self->fValues[attr_enum].uString.fType   = type;
			self->fValues[attr_enum].uString.fString = slim_nil;
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST:
			pix = TTree_NewItem(&self->fAllocator, 1);
			if (slim_pix_nil == pix)
				goto error_exit;
			self->fValues[attr_enum].uStringList.fType = type;
			self->fValues[attr_enum].uStringList.fRoot = pix;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}
	return slim_true;

 error_exit:
	TTree_Finalize(&self->fAllocator);
	return slim_false;
}

void
TSMILTestValueDB_Finalize(TSMILTestValueDB *self)
{
	slim_int attr_enum;
	slim_int type;
	slim_pix entry_pix;
	slim_pix next_entry_pix;
	TSMILTestValue_StringListEntry *entry;

	for (attr_enum = 0; attr_enum < SLIM_SMIL_TEST_ATTRS; attr_enum++) {
		type = slim_smil_control_tuple_type(attr_enum);
		switch (type) {
		case SLIM_SMIL_TEST_VALUE_TYPE_ENUM:
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_INTEGER:
			self->fValues[attr_enum].uInteger.fInteger = 0;
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR:
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_STRING:
			if (self->fValues[attr_enum].uString.fString) {
				TString_Delete(self->fValues[attr_enum].uString.fString);
				self->fValues[attr_enum].uString.fString = slim_nil;
			}
			break;
		case SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST:
			if (slim_pix_nil != self->fValues[attr_enum].uStringList.fRoot) {
				entry_pix = TTree_FirstChild(&self->fAllocator, self->fValues[attr_enum].uStringList.fRoot);
				while (slim_pix_nil != entry_pix) {
					next_entry_pix = TTree_Next(&self->fAllocator, entry_pix);
					entry = TTree_LocateItem(&self->fAllocator, entry_pix);
					TString_Delete(entry->fString);
					TTree_UnlocateItem(&self->fAllocator, entry_pix);
					TTree_Remove(&self->fAllocator, entry_pix);
					entry_pix = next_entry_pix;
				}
				TTree_Remove(&self->fAllocator, self->fValues[attr_enum].uStringList.fRoot);
				self->fValues[attr_enum].uStringList.fRoot = slim_pix_nil;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}
	TTree_Finalize(&self->fAllocator);
}

void
TSMILTestValueDB_SetEnum(TSMILTestValueDB *self, slim_int in_attr_name, slim_int in_enum)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_ENUM == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_ENUM == self->fValues[in_attr_name].uObject.fType);

	self->fValues[in_attr_name].uEnum.fEnum      = in_enum;
	self->fValues[in_attr_name].uEnum.fIsDefined = slim_true;
}

void
TSMILTestValueDB_SetInteger(TSMILTestValueDB *self, slim_int in_attr_name, slim_int in_integer)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGER == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGER == self->fValues[in_attr_name].uObject.fType);

	self->fValues[in_attr_name].uInteger.fInteger   = in_integer;
	self->fValues[in_attr_name].uInteger.fIsDefined = slim_true;
}

void
TSMILTestValueDB_SetIntegerPair(TSMILTestValueDB *self, slim_int in_attr_name, slim_int in_integer1, slim_int in_integer2)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR == self->fValues[in_attr_name].uObject.fType);

	self->fValues[in_attr_name].uIntegerPair.fInteger1  = in_integer1;
	self->fValues[in_attr_name].uIntegerPair.fInteger2  = in_integer2;
	self->fValues[in_attr_name].uIntegerPair.fIsDefined = slim_true;
}

slim_int
TSMILTestValueDB_SetString(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len)
{
	TString str;

	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRING == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRING == self->fValues[in_attr_name].uObject.fType);

	if (self->fValues[in_attr_name].uString.fString)
		TString_Delete(self->fValues[in_attr_name].uString.fString);
	str = String_NewSS(in_s, in_len);
	if (!str)
		return SLIM_E_NOMEM;
	self->fValues[in_attr_name].uString.fString = str;
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_AddStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len)
{
	slim_pix root_pix;
	slim_pix new_item_pix;
	TString str;
	TSMILTestValue_StringListEntry *entry;

	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST == self->fValues[in_attr_name].uObject.fType);

	root_pix = self->fValues[in_attr_name].uStringList.fRoot;
	SLIM_ASSERT(slim_pix_nil != root_pix);

	new_item_pix = TTree_NewItem(&self->fAllocator, sizeof(TSMILTestValue_StringListEntry));
	if (slim_pix_nil == new_item_pix)
		return SLIM_E_NOMEM;
	str = String_NewSS(in_s, in_len);
	if (!str) {
		TTree_Remove(&self->fAllocator, new_item_pix);
		return SLIM_E_NOMEM;
	}
	entry = TTree_LockItem(&self->fAllocator, new_item_pix);
	entry->fString = str;
	TTree_UnlockItem(&self->fAllocator, new_item_pix);
	TTree_ChainChildLast(&self->fAllocator, root_pix, new_item_pix);

	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetStringListString(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len, slim_char in_delim)
{
	slim_int err;
	slim_bool split;
	slim_split_ss ss[2];

	err = SLIM_E_OK;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	do {
		split = slim_splboth_char(ss, in_delim);
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (0 < ss[1].len) {
			err = TSMILTestValueDB_AddStringListEntry(self, in_attr_name, ss[1].s, ss[1].len);
			if (SLIM_E_OK != err)
				break;
		}
	} while (split);

	return err;
}

TString
TSMILTestValueDB_GetStringListEntryString(TSMILTestValueDB *self, slim_pix in_entry_pix)
{
	TSMILTestValue_StringListEntry *entry;
	TString str;

	entry = TTree_LockItem(&self->fAllocator, in_entry_pix);
	str = entry->fString;
	TTree_UnlockItem(&self->fAllocator, in_entry_pix);
	return str;
}

slim_bool
TSMILTestValueDB_StringListEntryEqual(TSMILTestValueDB *self, slim_pix in_entry_pix, slim_char *in_s, slim_int in_len)
{
	TString str;
	str = TSMILTestValueDB_GetStringListEntryString(self, in_entry_pix);
	return TString_EqualSS(str, in_s, in_len);
}

slim_pix
TSMILTestValueDB_NextStringListEntryPix(TSMILTestValueDB *self, slim_pix in_entry_pix)
{
	return TTree_Next(&self->fAllocator, in_entry_pix);
}

slim_int
TSMILTestValueDB_GetEnum(TSMILTestValueDB *self, slim_int in_attr_name, slim_int *out_enum)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_ENUM == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_ENUM == self->fValues[in_attr_name].uObject.fType);
	if (!self->fValues[in_attr_name].uEnum.fIsDefined)
		return SLIM_E_NOTFOUND;
	*out_enum = self->fValues[in_attr_name].uEnum.fEnum;
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_GetInteger(TSMILTestValueDB *self, slim_int in_attr_name, slim_int *out_integer)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGER == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGER == self->fValues[in_attr_name].uObject.fType);
	if (!self->fValues[in_attr_name].uInteger.fIsDefined)
		return SLIM_E_NOTFOUND;
	*out_integer = self->fValues[in_attr_name].uInteger.fInteger;
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_GetIntegerPair(TSMILTestValueDB *self, slim_int in_attr_name, slim_int *out_integer1, slim_int *out_integer2)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_INTEGERPAIR == self->fValues[in_attr_name].uObject.fType);
	if (!self->fValues[in_attr_name].uIntegerPair.fIsDefined)
		return SLIM_E_NOTFOUND;
	*out_integer1 = self->fValues[in_attr_name].uIntegerPair.fInteger1;
	*out_integer2 = self->fValues[in_attr_name].uIntegerPair.fInteger2;
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_GetString(TSMILTestValueDB *self, slim_int in_attr_name, TString *out_str)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRING == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRING == self->fValues[in_attr_name].uObject.fType);
	if (!self->fValues[in_attr_name].uString.fString)
		return SLIM_E_NOTFOUND;
	*out_str = self->fValues[in_attr_name].uString.fString;
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_GetStringListRoot(TSMILTestValueDB *self, slim_int in_attr_name, slim_pix *out_root_pix)
{
	slim_pix root_pix;

	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST == self->fValues[in_attr_name].uObject.fType);

	root_pix = self->fValues[in_attr_name].uStringList.fRoot;
	if (slim_pix_nil == TTree_FirstChild(&self->fAllocator, root_pix))
		return SLIM_E_NOTFOUND;
	*out_root_pix = root_pix;
	return SLIM_E_OK;
}

slim_pix
TSMILTestValueDB_FindStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len)
{
	slim_pix root_pix;
	slim_pix entry_pix;
	slim_pix res_pix;
	slim_bool found;
	TSMILTestValue_StringListEntry *entry;

	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST == slim_smil_control_tuple_type(in_attr_name));
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_TYPE_STRINGLIST == self->fValues[in_attr_name].uObject.fType);

	root_pix = self->fValues[in_attr_name].uStringList.fRoot;
	entry_pix = TTree_FirstChild(&self->fAllocator, root_pix);
	res_pix = slim_pix_nil;
	found = slim_false;
	while (slim_pix_nil != entry_pix) {
		entry = TTree_LocateItem(&self->fAllocator, entry_pix);
		found = TString_EqualSS(entry->fString, in_s, in_len);
		TTree_UnlocateItem(&self->fAllocator, entry_pix);
		if (found) {
			res_pix = entry_pix;
			break;
		}
		entry_pix = TTree_Next(&self->fAllocator, entry_pix);
	}
	return res_pix;
}

slim_int
TSMILTestValueDB_RemoveStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len)
{
	slim_pix entry_pix;
	TSMILTestValue_StringListEntry *entry;

	entry_pix = TSMILTestValueDB_FindStringListEntry(self, in_attr_name, in_s, in_len);
	if (slim_pix_nil == entry_pix)
		return SLIM_E_NOTFOUND;

	entry = TTree_LocateItem(&self->fAllocator, entry_pix);
	TString_Delete(entry->fString);
	TTree_UnlocateItem(&self->fAllocator, entry_pix);
	TTree_Remove(&self->fAllocator, entry_pix);
	return SLIM_E_OK;
}

slim_pix
TSMILTestValueDB_FirstStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name)
{
	slim_pix root_pix;
	slim_pix entry_pix;

	root_pix = self->fValues[in_attr_name].uStringList.fRoot;
	entry_pix = TTree_FirstChild(&self->fAllocator, root_pix);
	return entry_pix;
}

/*
 * TSMILTimingValueDB API
 */
slim_int
TSMILTestValueDB_SetSystemAudioDesc(TSMILTestValueDB *self, slim_int in_enum)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_ENUM_ON == in_enum || SLIM_SMIL_TEST_VALUE_ENUM_OFF == in_enum);
	TSMILTestValueDB_SetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_AUDIO_DESC, in_enum);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemBitrate(TSMILTestValueDB *self, slim_int in_bitrate)
{
	SLIM_ASSERT(0 < in_bitrate);
	TSMILTestValueDB_SetInteger(self, SLIM_SMIL_TEST_ATTR_SYSTEM_BITRATE, in_bitrate);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemCaptions(TSMILTestValueDB *self, slim_int in_enum)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_ENUM_ON == in_enum || SLIM_SMIL_TEST_VALUE_ENUM_OFF == in_enum);
	TSMILTestValueDB_SetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_CAPTIONS, in_enum);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemComponentList(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_SetStringListString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_COMPONENT, in_s, in_len, SLIM_C(' '));
}

slim_int
TSMILTestValueDB_AddSystemComponent(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_AddStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_COMPONENT, in_s, in_len);
}

slim_int
TSMILTestValueDB_RemoveSystemComponent(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_RemoveStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_COMPONENT, in_s, in_len);
}

slim_int
TSMILTestValueDB_SetSystemCPU(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	TSMILTestValueDB_SetString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_CPU, in_s, in_len);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemLanguageList(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_SetStringListString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_LANGUAGE, in_s, in_len, SLIM_C(','));
}

slim_int
TSMILTestValueDB_AddSystemLanguage(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_AddStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_LANGUAGE, in_s, in_len);
}

slim_int
TSMILTestValueDB_RemoveSystemLanguage(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_RemoveStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_LANGUAGE, in_s, in_len);
}

slim_int
TSMILTestValueDB_SetSystemOperatingSystem(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	TSMILTestValueDB_SetString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_OPERATING_SYSTEM, in_s, in_len);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemOverdubOrSubtitle(TSMILTestValueDB *self, slim_int in_enum)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB == in_enum || SLIM_SMIL_TEST_VALUE_ENUM_SUBTITLE == in_enum);
	TSMILTestValueDB_SetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_SUBTITLE, in_enum);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemOverdubOrCaption(TSMILTestValueDB *self, slim_int in_enum)
{
	SLIM_ASSERT(SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB == in_enum || SLIM_SMIL_TEST_VALUE_ENUM_CAPTION == in_enum);
	TSMILTestValueDB_SetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_CAPTION, in_enum);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemRequiredList(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_SetStringListString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_REQUIRED, in_s, in_len, SLIM_C(' '));
}

slim_int
TSMILTestValueDB_AddSystemRequired(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_AddStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_REQUIRED, in_s, in_len);
}

slim_int
TSMILTestValueDB_RemoveSystemRequired(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	return TSMILTestValueDB_RemoveStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_REQUIRED, in_s, in_len);
}

slim_int
TSMILTestValueDB_SetSystemScreenDepth(TSMILTestValueDB *self, slim_int in_depth)
{
	SLIM_ASSERT(0 < in_depth);
	TSMILTestValueDB_SetInteger(self, SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_DEPTH, in_depth);
	return SLIM_E_OK;
}

slim_int
TSMILTestValueDB_SetSystemScreenSize(TSMILTestValueDB *self, slim_int in_width, slim_int in_height)
{
	SLIM_ASSERT(0 < in_width && 0 < in_height);
	TSMILTestValueDB_SetIntegerPair(self, SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_SIZE, in_width, in_height);
	return SLIM_E_OK;
}

slim_bool
TSMILTestValueDB_FindSystemAudioDesc(TSMILTestValueDB *self, slim_int *out_enum)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_AUDIO_DESC, out_enum);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemBitrate(TSMILTestValueDB *self, slim_int *out_bitrate)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetInteger(self, SLIM_SMIL_TEST_ATTR_SYSTEM_BITRATE, out_bitrate);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemCaptions(TSMILTestValueDB *self, slim_int *out_enum)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_CAPTIONS, out_enum);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemComponent(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	slim_pix entry_pix;

	entry_pix = TSMILTestValueDB_FindStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_COMPONENT, in_s, in_len);
	return (slim_pix_nil != entry_pix);
}

slim_bool
TSMILTestValueDB_FindSystemCPU(TSMILTestValueDB *self, TString *out_str)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_CPU, out_str);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemLanguage(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	slim_pix entry_pix;

	entry_pix = TSMILTestValueDB_FindStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_LANGUAGE, in_s, in_len);
	return (slim_pix_nil != entry_pix);
}

slim_bool
TSMILTestValueDB_FindSystemOperatingSystem(TSMILTestValueDB *self, TString *out_str)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetString(self, SLIM_SMIL_TEST_ATTR_SYSTEM_OPERATING_SYSTEM, out_str);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemOverdubOrSubtitle(TSMILTestValueDB *self, slim_int *out_enum)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_SUBTITLE, out_enum);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemOverdubOrCaption(TSMILTestValueDB *self, slim_int *out_enum)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetEnum(self, SLIM_SMIL_TEST_ATTR_SYSTEM_OVERDUB_OR_CAPTION, out_enum);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemRequired(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len)
{
	slim_pix entry_pix;

	entry_pix = TSMILTestValueDB_FindStringListEntry(self, SLIM_SMIL_TEST_ATTR_SYSTEM_REQUIRED, in_s, in_len);
	return (slim_pix_nil != entry_pix);
}

slim_bool
TSMILTestValueDB_FindSystemScreenDepth(TSMILTestValueDB *self, slim_int *out_depth)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetInteger(self, SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_DEPTH, out_depth);
	return (SLIM_E_OK == ret);
}

slim_bool
TSMILTestValueDB_FindSystemScreenSize(TSMILTestValueDB *self, slim_int *out_width, slim_int *out_height)
{
	slim_int ret;

	ret = TSMILTestValueDB_GetIntegerPair(self, SLIM_SMIL_TEST_ATTR_SYSTEM_SCREEN_SIZE, out_width, out_height);
	return (SLIM_E_OK == ret);
}



/*
 * TSMILPageMaker method
 */
static slim_bool
TSMILPageMaker_TestSystemAudioDesc(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int value;
	slim_int db_value;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_enum(in_s, in_len, &value);
	if (SLIM_E_OK != err)
		return slim_false;
	if (SLIM_SMIL_TEST_VALUE_ENUM_ON != value && SLIM_SMIL_TEST_VALUE_ENUM_OFF != value)
		return slim_false;
	found = TSMILTestValueDB_FindSystemAudioDesc(db, &db_value);
	if (!found)
		return slim_false;
	return (db_value == value);
}

static slim_bool
TSMILPageMaker_TestSystemBitrate(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int value;
	slim_int db_value;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_integer(in_s, in_len, &value);
	if (SLIM_E_OK != err)
		return slim_false;
	if (0 >= value)
		return slim_false;
	found = TSMILTestValueDB_FindSystemBitrate(db, &db_value);
	if (!found)
		return slim_false;
	return (db_value >= value);
}

static slim_bool
TSMILPageMaker_TestSystemCaptions(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int value;
	slim_int db_value;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_enum(in_s, in_len, &value);
	if (SLIM_E_OK != err)
		return slim_false;
	if (SLIM_SMIL_TEST_VALUE_ENUM_ON != value && SLIM_SMIL_TEST_VALUE_ENUM_OFF != value)
		return slim_false;
	found = TSMILTestValueDB_FindSystemCaptions(db, &db_value);
	if (!found)
		return slim_false;
	return (db_value == value);
}

static slim_bool
TSMILPageMaker_TestSystemComponent(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;
	TSMILTestValueDB *db;
	slim_bool split;
	slim_split_ss ss[2];
	TSMILFeatureInfo *info;

	db = &self->fTestValueDB;
	ok = slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	do {
		split = slim_splboth_char(ss, SLIM_C(' '));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (0 < ss[1].len) {
			info = SMILFeatureInfo_CaseFindSS(ss[1].s, ss[1].len);
			ok = (slim_nil != info && info->fIsSupported);
			if (!ok) {
				ok = TSMILTestValueDB_FindSystemComponent(db, ss[1].s, ss[1].len);
			}
		}
	} while (split && ok);
	return ok;
}

static slim_bool
TSMILPageMaker_TestSystemCPU(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	TSMILTestValueDB *db;
	TString db_str;
	slim_bool found;

	db = &self->fTestValueDB;
	found = TSMILTestValueDB_FindSystemCPU(db, &db_str);
	if (!found)
		return slim_false;
	return TString_EqualSS(db_str, in_s, in_len);
}

static slim_bool
TSMILPageMaker_TestSystemLanguage(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;
	TSMILTestValueDB *db;
	slim_bool split;
	slim_split_ss ss[2];

	db = &self->fTestValueDB;
	ok = slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	do {
		split = slim_splboth_char(ss, SLIM_C(','));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (0 < ss[1].len)
			ok = TSMILTestValueDB_FindSystemLanguage(db, ss[1].s, ss[1].len);
		else
			ok = slim_true;
	} while (split && ok);
	return ok;
}

static slim_bool
TSMILPageMaker_TestSystemOperatingSystem(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	TSMILTestValueDB *db;
	TString db_str;
	slim_bool found;

	db = &self->fTestValueDB;
	found = TSMILTestValueDB_FindSystemOperatingSystem(db, &db_str);
	if (!found)
		return slim_false;
	return TString_EqualSS(db_str, in_s, in_len);
}

static slim_bool
TSMILPageMaker_TestSystemOverdubOrSubtitle(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int value;
	slim_int db_value;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_enum(in_s, in_len, &value);
	if (SLIM_E_OK != err)
		return slim_false;
	if (SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB != value && SLIM_SMIL_TEST_VALUE_ENUM_SUBTITLE != value)
		return slim_false;
	found = TSMILTestValueDB_FindSystemOverdubOrSubtitle(db, &db_value);
	if (!found)
		return slim_false;
	return (db_value == value);
}

static slim_bool
TSMILPageMaker_TestSystemOverdubOrCaption(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int value;
	slim_int db_value;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_enum(in_s, in_len, &value);
	if (SLIM_E_OK != err)
		return slim_false;
	if (SLIM_SMIL_TEST_VALUE_ENUM_OVERDUB != value && SLIM_SMIL_TEST_VALUE_ENUM_CAPTION != value)
		return slim_false;
	found = TSMILTestValueDB_FindSystemOverdubOrCaption(db, &db_value);
	if (!found)
		return slim_false;
	return (db_value == value);
}

static slim_bool
TSMILPageMaker_TestSystemRequired(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;
	TSMILTestValueDB *db;
	slim_bool split;
	slim_split_ss ss[2];
	TSMILFeatureInfo *info;

	db = &self->fTestValueDB;
	ok = slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	do {
		split = slim_splboth_char(ss, SLIM_C(' '));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (0 < ss[1].len) {
			info = SMILFeatureInfo_CaseFindSS(ss[1].s, ss[1].len);
			ok = (slim_nil != info && info->fIsSupported);
			if (!ok) {
				ok = TSMILTestValueDB_FindSystemRequired(db, ss[1].s, ss[1].len);
			}
		}
	} while (split && ok);
	return ok;
}

static slim_bool
TSMILPageMaker_TestSystemScreenDepth(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int value;
	slim_int db_value;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_integer(in_s, in_len, &value);
	if (SLIM_E_OK != err)
		return slim_false;
	if (0 >= value)
		return slim_false;
	found = TSMILTestValueDB_FindSystemScreenDepth(db, &db_value);
	if (!found)
		return slim_false;
	return (db_value >= value);
}

static slim_bool
TSMILPageMaker_TestSystemScreenSize(TSMILPageMaker *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TSMILTestValueDB *db;
	slim_int width, height;
	slim_int db_width, db_height;
	slim_bool found;

	db = &self->fTestValueDB;
	err = slim_smil_test_ss_to_screen_size(in_s, in_len, &width, &height);
	if (SLIM_E_OK != err)
		return slim_false;
	if (0 >= width || 0 >= height)
		return slim_false;
	found = TSMILTestValueDB_FindSystemScreenSize(db, &db_width, &db_height);
	if (!found)
		return slim_false;
	return (width <= db_width && height <= db_height);
}

slim_bool
TSMILPageMaker_TestSystemTestAttrOne(TSMILPageMaker *self, slim_int in_tkid, slim_char *in_s, slim_int in_len)
{
	slim_bool ok;

	ok = slim_false;
	switch (in_tkid) {
	case SLIM_TKID_SMILAT_systemAudioDesc:
		ok = TSMILPageMaker_TestSystemAudioDesc(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_system_bitrate:
	case SLIM_TKID_SMILAT_systemBitrate:
		ok = TSMILPageMaker_TestSystemBitrate(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_system_captions:
	case SLIM_TKID_SMILAT_systemCaptions:
		ok = TSMILPageMaker_TestSystemCaptions(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_systemComponent:
		ok = TSMILPageMaker_TestSystemComponent(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_systemCPU:
		ok = TSMILPageMaker_TestSystemCPU(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_system_language:
	case SLIM_TKID_SMILAT_systemLanguage:
		ok = TSMILPageMaker_TestSystemLanguage(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_systemOperatingSystem:
		ok = TSMILPageMaker_TestSystemOperatingSystem(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_systemOverdubOrSubtitle:
		ok = TSMILPageMaker_TestSystemOverdubOrSubtitle(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_system_overdub_or_caption:
		ok = TSMILPageMaker_TestSystemOverdubOrCaption(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_system_required:
	case SLIM_TKID_SMILAT_systemRequired:
		ok = TSMILPageMaker_TestSystemRequired(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_system_screen_depth:
	case SLIM_TKID_SMILAT_systemScreenDepth:
		ok = TSMILPageMaker_TestSystemScreenDepth(self, in_s, in_len);
		break;
	case SLIM_TKID_SMILAT_systemScreenSize:
	case SLIM_TKID_SMILAT_system_screen_size:
		ok = TSMILPageMaker_TestSystemScreenSize(self, in_s, in_len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		ok = slim_false;
	}
	return ok;
}

slim_bool
TSMILPageMaker_TestSystemTestAttributes(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_bool ok;
	slim_pix attr_pix;
	TPageOutline *outline = TSMILPageMaker_Outline(self);
	TOutlineNameID *name_id;
	TSMILAttrInfo *attrinfo;
	slim_int tkid;
	slim_split_ss ss;
	TOutlineAttributesReader reader;

	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TPageOutline_ItemTypeID(outline, in_box_pix));

	ok = slim_true;
	attr_pix = TPageOutline_ElementAttrPix(outline, in_box_pix);
	if (slim_pix_nil == attr_pix)
		return slim_true;
	TOutlineAttributesReader_Start(&reader, outline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, &name_id, &ss.s, &ss.len)) {
		attrinfo = TOutlineNameID_ToSMILAttrInfo(name_id);
		if (!attrinfo || ss.len < 1)
			continue;
		tkid = attrinfo->fBase.fID;
		if (slim_smil_is_test_attr(tkid)) {
			ok = TSMILPageMaker_TestSystemTestAttrOne(self, tkid, ss.s, ss.len);
			if (!ok)
				break;
		}
	}
	TOutlineAttributesReader_End(&reader);
	return ok;
}


#endif
