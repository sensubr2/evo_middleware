/*
	slim_outline_rssmod.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_RSS

#include <slim/private/www/ml/feed/dcel.h>
#include <slim/private/www/ml/feed/synel.h>
#include <slim/private/www/ml/feed/contel.h>

/* constant definition */
#define SLIM_TKID_DCEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
SLIM_ROM TDCElementInfo cSlim_Token_DCEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_UNKNOWN, 0}
};

#define SLIM_TKID_DCAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN
SLIM_ROM TxxMLAttrInfo cSlim_Token_DCAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_UNKNOWN, 0}
};

/* constant definition */
#define SLIM_TKID_SYNEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
SLIM_ROM TSynElementInfo cSlim_Token_SYNEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_SYNEL_UNKNOWN, 0}
};

#define SLIM_TKID_SYNAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN
SLIM_ROM TxxMLAttrInfo cSlim_Token_SYNAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_SYNEL_UNKNOWN, 0}
};

#define SLIM_TKID_CONTEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
SLIM_ROM TContElementInfo cSlim_Token_CONTEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_CONTEL_UNKNOWN, 0}
};

#define SLIM_TKID_CONTAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN
SLIM_ROM TxxMLAttrInfo cSlim_Token_CONTAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_CONTEL_UNKNOWN, 0}
};


/* dublin core module */

static void
DCInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_DCEL_ENUMS) {
		out_name->s = DCElementInfo_GetItemName(in_token->fID);
		out_name->len = DCElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TDCInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		DCInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TDCInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TDCInfo_GetDCAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	token = (TToken *)SLIM_TOKEN_DCAT_UNKNOWN;
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return token;
}

static slim_bool
TDCInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return slim_true;
}

static TToken *
TDCInfo_GetDCElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)DCElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_DCEL_UNKNOWN;
	if (out_name)
		DCInfo_GetElemTokenSS(token, out_name);
	return token;
}

static slim_int
TDCInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						 TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						 slim_int *out_ex_flag)
{
	if (in_attr_info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS) {
		SLIM_ASSERT(!TxxMLInfo_DoesUseFS(in_attr_info));
		return slim_check_xml_special_attr(in_attr_item->u.TK, out_ex_flag);
	}
	*out_ex_flag = SLIM_FLAG_NONE;
	return SLIM_FLAG_NONE;
}

static slim_int
TDCInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return SLIM_FLAG_NONE;
}

void
DCInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_DUBLIN_CORE, SLIM_FLAG_NONE,
		TDCInfo_GetDCElementInfo, TDCInfo_LockElement, TDCInfo_UnlockElemAttr,
		TDCInfo_GetDCAttrInfo, TDCInfo_LockAttr, TDCInfo_UnlockElemAttr,
		TDCInfo_CheckSpecialAttr, TDCInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TDCElementInfo *
TOutlineNameID_ToDCElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_DUBLIN_CORE);
	}
	return (TDCElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TDCElementInfo *
TOutlineItem_GetDCElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsDCElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_DCEL_UNKNOWN;
	}
	return TOutlineNameID_ToDCElementInfoX(&item->uElement.fNameID, out_name);
}

TDCElementInfo *
TPageOutline_DCElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TDCElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetDCElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}


/* syndication module */

static void
SynInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_SYNEL_ENUMS) {
		out_name->s = SynElementInfo_GetItemName(in_token->fID);
		out_name->len = SynElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TSynInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SynInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TSynInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TSynInfo_GetSynAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	token = (TToken *)SLIM_TOKEN_SYNAT_UNKNOWN;
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return token;
}

static slim_bool
TSynInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return slim_true;
}

static TToken *
TSynInfo_GetSynElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)SynElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_SYNEL_UNKNOWN;
	if (out_name)
		SynInfo_GetElemTokenSS(token, out_name);
	return token;
}

static slim_int
TSynInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						  TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						  slim_int *out_ex_flag)
{
	if (in_attr_info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS) {
		SLIM_ASSERT(!TxxMLInfo_DoesUseFS(in_attr_info));
		return slim_check_xml_special_attr(in_attr_item->u.TK, out_ex_flag);
	}
	*out_ex_flag = SLIM_FLAG_NONE;
	return SLIM_FLAG_NONE;
}

static slim_int
TSynInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					 TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					 slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return SLIM_FLAG_NONE;
}

void
SynInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_SYNDICATION, SLIM_FLAG_NONE,
		TSynInfo_GetSynElementInfo, TSynInfo_LockElement, TSynInfo_UnlockElemAttr,
		TSynInfo_GetSynAttrInfo, TSynInfo_LockAttr, TSynInfo_UnlockElemAttr,
		TSynInfo_CheckSpecialAttr, TSynInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TSynElementInfo *
TOutlineNameID_ToSynElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_SYNDICATION);
	}
	return (TSynElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TSynElementInfo *
TOutlineItem_GetSynElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsSynElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_SYNEL_UNKNOWN;
	}
	return TOutlineNameID_ToSynElementInfoX(&item->uElement.fNameID, out_name);
}

TSynElementInfo *
TPageOutline_SynElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TSynElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetSynElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

/* content module */

static void
ContInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_CONTEL_ENUMS) {
		out_name->s = ContElementInfo_GetItemName(in_token->fID);
		out_name->len = ContElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TContInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		ContInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TContInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TContInfo_GetContAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	token = (TToken *)SLIM_TOKEN_CONTAT_UNKNOWN;
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return token;
}

static slim_bool
TContInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return slim_true;
}

static TToken *
TContInfo_GetContElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)ContElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_CONTEL_UNKNOWN;
	if (out_name)
		ContInfo_GetElemTokenSS(token, out_name);
	return token;
}

static slim_int
TContInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						   TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						   slim_int *out_ex_flag)
{
	if (in_attr_info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS) {
		SLIM_ASSERT(!TxxMLInfo_DoesUseFS(in_attr_info));
		return slim_check_xml_special_attr(in_attr_item->u.TK, out_ex_flag);
	}
	*out_ex_flag = SLIM_FLAG_NONE;
	return SLIM_FLAG_NONE;
}

static slim_int
TContInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					  TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					  slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return SLIM_FLAG_NONE;
}

void
ContInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_CONTENT, SLIM_FLAG_NONE,
		TContInfo_GetContElementInfo, TContInfo_LockElement, TContInfo_UnlockElemAttr,
		TContInfo_GetContAttrInfo, TContInfo_LockAttr, TContInfo_UnlockElemAttr,
		TContInfo_CheckSpecialAttr, TContInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TContElementInfo *
TOutlineNameID_ToContElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_CONTENT);
	}
	return (TContElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TContElementInfo *
TOutlineItem_GetContElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsContElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_CONTEL_UNKNOWN;
	}
	return TOutlineNameID_ToContElementInfoX(&item->uElement.fNameID, out_name);
}

TContElementInfo *
TPageOutline_ContElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TContElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetContElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

#endif
