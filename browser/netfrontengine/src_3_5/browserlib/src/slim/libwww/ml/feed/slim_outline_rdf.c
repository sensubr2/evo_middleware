/*
	slim_outline_rdf.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_RDF

#include <slim/private/www/ml/feed/rdfel.h>

/* constant definition */
SLIM_ROM TRDFElementInfo cSlim_Token_RDFEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_RDFEL_UNKNOWN, 0}
};

/* RDFInfo */

static void
RDFInfo_GetTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_RDFEL_ENUMS) {
		out_name->s = RDFElementInfo_GetItemName(in_token->fID);
		out_name->len = RDFElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TRDFInfo_LockItem(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		RDFInfo_GetTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TRDFInfo_UnlockItem(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TRDFInfo_GetRDFItemInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)RDFElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_RDFEL_UNKNOWN;
	if (out_name)
		RDFInfo_GetTokenSS(token, out_name);
	return token;
}

static slim_int
TRDFInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)RDFElementInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_RDF:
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
	case SLIM_TKID_RDFEL_ID:
		return SLIM_MLAT_FLAG_ID;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

static slim_int
TRDFInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					 TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					 slim_char *in_attr_val, slim_int in_attr_val_len)
{
	if (in_attr_info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS) {
		SLIM_ASSERT(!TxxMLInfo_DoesUseFS(in_attr_info));
		return slim_xml_special_attr_val_info(in_attr_item->u.TK);
	}
	return SLIM_FLAG_NONE;		
}

void
RDFInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_RDF, SLIM_FLAG_NONE,
		TRDFInfo_GetRDFItemInfo, TRDFInfo_LockItem, TRDFInfo_UnlockItem,
		TRDFInfo_GetRDFItemInfo, TRDFInfo_LockItem, TRDFInfo_UnlockItem,
		TRDFInfo_CheckSpecialAttr, TRDFInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TRDFElementInfo *
TOutlineNameID_ToRDFElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_RDF);
	}
	if (info->fxxMLID == SLIM_xxML_RDF) {
		return (TRDFElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
	} else {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_RDFEL_UNKNOWN;
	}
}

TRDFElementInfo *
TOutlineItem_GetRDFElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsRDFElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_RDFEL_UNKNOWN;
	}
	return TOutlineNameID_ToRDFElementInfoX(&item->uElement.fNameID, out_name);
}

TRDFElementInfo *
TPageOutline_RDFElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TRDFElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetRDFElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

#endif
