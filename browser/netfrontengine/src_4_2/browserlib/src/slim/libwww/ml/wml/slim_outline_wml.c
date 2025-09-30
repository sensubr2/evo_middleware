/*
	slim_outline_wml.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

/* WMLInfo */

static void
WMLInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_WMLEL_ENUMS) {
		out_name->s = WMLElementInfo_GetItemName(in_token->fID);
		out_name->len = WMLElementInfo_GetItemNameLen(in_token->fID);
	} else {
		switch (in_token->fID) {
		case SLIM_TKID_WMLEL_tbody:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("tbody"), 5);
			break;
		case SLIM_TKID_WMLEL_colgroup:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("colgroup"), 8);
			break;
		case SLIM_TKID_WMLEL_CDSECT:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<CDSELCT>"), 8);
			break;
		case SLIM_TKID_WMLEL_radiosel:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("radiosel"), 8);
			break;
		case SLIM_TKID_WMLEL_radioopt:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("radioopt"), 8);
			break;
		case SLIM_TKID_WMLEL_text_node:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<text_node>"), 11);
			break;
		case SLIM_TKID_WMLEL_caption:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<caption>"), 9);
			break;
		default:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
			break;
		}
	}
}

static void
WMLInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_WMLAT_ENUMS) {
		out_name->s = WMLAttrInfo_GetItemName(in_token->fID);
		out_name->len = WMLAttrInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TWMLInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		WMLInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static slim_bool
TWMLInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		WMLInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TWMLInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TWMLInfo_GetWMLElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)WMLElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_WMLEL_UNKNOWN;
	if (out_name)
		WMLInfo_GetElemTokenSS(token, out_name);
	return token;
}

static TToken *
TWMLInfo_GetWMLAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)WMLAttrInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_WMLAT_UNKNOWN;
	if (out_name)
		WMLInfo_GetAttrTokenSS(token, out_name);
	return token;
}

static slim_int
TWMLInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						  TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						  slim_int *out_ex_flag)
{
	TToken *attr_token;
	slim_char *s;

	*out_ex_flag = SLIM_FLAG_NONE;
	if (TxxMLInfo_DoesUseFS(in_attr_info)) {
		if (in_attr_item->u.FS == slim_nil) {
			attr_token = slim_nil;
		} else {
			s = TFixedString_Locate(in_attr_item->u.FS);
			attr_token = (TToken *)WMLAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_WML:
			attr_token = in_attr_item->u.TK;
			break;
		case SLIM_xxML_XML_SPECIAL_ATTRS:
			return slim_check_xml_special_attr(in_attr_item->u.TK, out_ex_flag);
		default:
			attr_token = slim_nil;
			break;
		}
	}
	if (attr_token == slim_nil)
		return SLIM_FLAG_NONE;

	switch (attr_token->fID) {
	case SLIM_TKID_WMLAT_id:
		return SLIM_MLAT_FLAG_ID;
	case SLIM_TKID_WMLAT_class:
		return SLIM_MLAT_FLAG_CLASS;
	case SLIM_TKID_WMLAT_xml_lang:
		return SLIM_MLAT_FLAG_LANG;
	case SLIM_TKID_WMLAT_title:
		return SLIM_MLAT_FLAG_TITLE;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

static slim_int
TWMLInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					 TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					 slim_char *in_attr_val, slim_int in_attr_val_len)
{
	TToken *attr_token;
	slim_char *s;

	if (TxxMLInfo_DoesUseFS(in_attr_info)) {
		if (in_attr_item->u.FS == slim_nil) {
			attr_token = slim_nil;
		} else {
			s = TFixedString_Locate(in_attr_item->u.FS);
			attr_token = (TToken *)WMLAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_WML:
			attr_token = in_attr_item->u.TK;
			break;
		case SLIM_xxML_XML_SPECIAL_ATTRS:
			return slim_xml_special_attr_val_info(in_attr_item->u.TK);
		default:
			attr_token = slim_nil;
			break;
		}
	}
	if (attr_token == slim_nil || attr_token->fID < 0 || attr_token->fID >= SLIM_TKID_WMLAT_ENUMS)
		return SLIM_FLAG_NONE;

	switch (attr_token->fID) {
	case SLIM_TKID_WMLAT_accept_charset:
	case SLIM_TKID_WMLAT_bgcolor:
	case SLIM_TKID_WMLAT_color:
	case SLIM_TKID_WMLAT_enctype:
	case SLIM_TKID_WMLAT_http_equiv:
	case SLIM_TKID_WMLAT_rel:
	case SLIM_TKID_WMLAT_xml_lang:
		return SLIM_MLATVAL_FLAG_CI;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

void
WMLInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_WML, SLIM_FLAG_NONE,
		TWMLInfo_GetWMLElementInfo, TWMLInfo_LockElement, TWMLInfo_UnlockElemAttr,
		TWMLInfo_GetWMLAttrInfo, TWMLInfo_LockAttr, TWMLInfo_UnlockElemAttr,
		TWMLInfo_CheckSpecialAttr, TWMLInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TWMLElementInfo *
TOutlineNameID_ToWMLElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_WML);
	}
	return (TWMLElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TWMLElementInfo *
TOutlineItem_GetWMLElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsWMLElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_WMLEL_UNKNOWN;
	}
	return TOutlineNameID_ToWMLElementInfoX(&item->uElement.fNameID, out_name);
}

TWMLElementInfo *
TPageOutline_WMLElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TWMLElementInfo *info;
	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetWMLElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

slim_pix
TPageOutline_NewWMLElement(TPageOutline *self, TWMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset)
{
	TOutlineNameID nameid;
	TxxMLInfo *info;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_WML);
	TOutlineNameID_TK_Init(&nameid, info, &in_info->fBase);
	return TPageOutline_NewElement(self, &nameid, in_attr_pix, in_offset);
}

TWMLAttrInfo *
TOutlineNameID_ToWMLAttrInfo(TOutlineNameID *self)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_WML);
	}
	if (info->fxxMLID == SLIM_xxML_WML) {
		return (TWMLAttrInfo *)(*info->fGetAttrInfoProc)(self->fxxMLInfo, &self->fNameItem, slim_nil);
	} else {
		return SLIM_TOKEN_WMLAT_UNKNOWN;
	}
}

slim_bool
TOutlineAttributes_AppendWMLItem(TOutlineAttributes *self, TPageOutline *in_outline, TOutlineNameID *in_elem_nameid,
								 TWMLAttrInfo *in_info, slim_char *in_val, slim_int in_len, slim_int *out_kind)
{
	TOutlineNameID attr_nameid;
	TxxMLInfo *info;
	slim_int dummy;

	info = TxxMLSchemaStore_FindInfoByID(in_outline->fClass->fSchemaStore, SLIM_xxML_WML);
	TOutlineNameID_TK_Init(&attr_nameid, info, &in_info->fBase);
	*out_kind = TOutlineNameID_CheckSpecialAttr(in_elem_nameid, &attr_nameid, &dummy);
	return TOutlineAttributes_AppendItem(self, in_outline, &attr_nameid, in_val, in_len, *out_kind);
}

#endif /* SLIM_CONFIG_USE_WML */
