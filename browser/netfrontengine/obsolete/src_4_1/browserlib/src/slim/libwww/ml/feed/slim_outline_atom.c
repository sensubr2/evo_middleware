/*
	slim_outline_atom.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_ATOM

#include <slim/private/www/ml/feed/atomel.h>
#include <slim/private/www/ml/feed/atomat.h>

/* constant definition */
SLIM_ROM TAtomElementInfo cSlim_Token_ATOMEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_ATOMEL_UNKNOWN, 0}
};
SLIM_ROM TAtomAttrInfo cSlim_Token_ATOMAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_ATOMAT_UNKNOWN, 0}
};

/* AtomInfo */

static void
AtomInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_ATOMEL_ENUMS) {
		out_name->s = AtomElementInfo_GetItemName(in_token->fID);
		out_name->len = AtomElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static void
AtomInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_ATOMAT_ENUMS) {
		out_name->s = AtomAttrInfo_GetItemName(in_token->fID);
		out_name->len = AtomAttrInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TAtomInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		AtomInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static slim_bool
TAtomInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		AtomInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TAtomInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TAtomInfo_GetAtomElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)AtomElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_ATOMEL_UNKNOWN;
	if (out_name)
		AtomInfo_GetElemTokenSS(token, out_name);
	return token;
}

static TToken *
TAtomInfo_GetAtomAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)AtomAttrInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_ATOMAT_UNKNOWN;
	if (out_name)
		AtomInfo_GetAttrTokenSS(token, out_name);
	return token;
}

static slim_int
TAtomInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)AtomAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_ATOM:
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
	case SLIM_TKID_ATOMAT_title:
		return SLIM_MLAT_FLAG_TITLE;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

static slim_int
TAtomInfo_AttrInfoVal(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)AtomAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_ATOM:
			attr_token = in_attr_item->u.TK;
			break;
		case SLIM_xxML_XML_SPECIAL_ATTRS:
			return slim_xml_special_attr_val_info(in_attr_item->u.TK);
		default:
			attr_token = slim_nil;
			break;
		}
	}
	if (attr_token == slim_nil || attr_token->fID < 0 || attr_token->fID >= SLIM_TKID_ATOMAT_ENUMS)
		return SLIM_FLAG_NONE;

	switch (attr_token->fID) {
	case SLIM_TKID_ATOMAT_rel:
	case SLIM_TKID_ATOMAT_type:
		return SLIM_MLATVAL_FLAG_CI;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

void
AtomInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_ATOM, SLIM_FLAG_NONE,
		TAtomInfo_GetAtomElementInfo, TAtomInfo_LockElement, TAtomInfo_UnlockElemAttr,
		TAtomInfo_GetAtomAttrInfo, TAtomInfo_LockAttr, TAtomInfo_UnlockElemAttr,
		TAtomInfo_CheckSpecialAttr, TAtomInfo_AttrInfoVal, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TAtomElementInfo *
TOutlineNameID_ToAtomElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_ATOM);
	}
	return (TAtomElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TAtomElementInfo *
TOutlineItem_GetAtomElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsAtomElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_ATOMEL_UNKNOWN;
	}
	return TOutlineNameID_ToAtomElementInfoX(&item->uElement.fNameID, out_name);
}

TAtomElementInfo *
TPageOutline_AtomElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TAtomElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetAtomElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

TAtomAttrInfo *
TOutlineNameID_ToAtomAttrInfo(TOutlineNameID *self)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_ATOM);
	}
	if (info->fxxMLID == SLIM_xxML_ATOM) {
		return (TAtomAttrInfo *)(*info->fGetAttrInfoProc)(self->fxxMLInfo, &self->fNameItem, slim_nil);
	} else {
		return SLIM_TOKEN_ATOMAT_UNKNOWN;
	}
}

#endif
