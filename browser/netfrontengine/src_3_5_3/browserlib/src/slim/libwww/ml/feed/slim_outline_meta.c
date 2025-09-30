/*
	slim_outline_meta.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_FEED

SLIM_ROM TxxMLAttrInfo cSlim_Token_MetaElem_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_UNKNOWN, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Item = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_ITEM, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Text = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_TEXT, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Link = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_LINK, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Content = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_CONTENT, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Category = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_CATEGORY, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Person = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_PERSON, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Date = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_DATE, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Integer = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_INTEGER, 0}
};

SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Header = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_HEADER, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Body = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_BODY, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Footer = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_FOOTER, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Block = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_BLOCK, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_Anchor = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_ANCHOR, 0}
};
SLIM_ROM TxxMLElementInfo cSlim_Token_MetaElem_IFrame = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAEL_IFRAME, 0}
};

SLIM_ROM TxxMLAttrInfo cSlim_Token_MetaAttr_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAAT_UNKNOWN, 0}
};
SLIM_ROM TxxMLAttrInfo cSlim_Token_MetaAttr_Dummy = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_METAAT_DUMMY, 0}
};

/* MetaInfo */

static void
MetaInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	switch (in_token->fID) {
	case SLIM_TKID_METAEL_ITEM:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("ITEM"), 4);
		break;
	case SLIM_TKID_METAEL_TEXT:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("TEXT"), 4);
		break;
	case SLIM_TKID_METAEL_LINK:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("LINK"), 4);
		break;
	case SLIM_TKID_METAEL_CONTENT:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("CONTENT"), 7);
		break;
	case SLIM_TKID_METAEL_CATEGORY:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("CATEGORY"), 8);
		break;
	case SLIM_TKID_METAEL_PERSON:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("PERSON"), 6);
		break;
	case SLIM_TKID_METAEL_DATE:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("DATE"), 4);
		break;
	case SLIM_TKID_METAEL_INTEGER:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("INTEGER"), 7);
		break;
	case SLIM_TKID_METAEL_HEADER:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("HEADER"), 6);
		break;
	case SLIM_TKID_METAEL_BODY:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("BODY"), 4);
		break;
	case SLIM_TKID_METAEL_FOOTER:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("FOOTER"), 6);
		break;
	case SLIM_TKID_METAEL_BLOCK:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("BLOCK"), 5);
		break;
	case SLIM_TKID_METAEL_ANCHOR:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("ANCHOR"), 6);
		break;
	case SLIM_TKID_METAEL_IFRAME:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("IFRAME"), 6);
		break;
	default:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		break;
	}
}

static slim_bool
TMetaInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(!TxxMLInfo_DoesUseFS(self));
	if (in_item->u.TK == slim_nil)
		return slim_false;
	MetaInfo_GetElemTokenSS(in_item->u.TK, out_name);
	return slim_true;
}

static void
TMetaInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	;
}

static TToken *
TMetaInfo_GetMetaAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		token = slim_nil;
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)&cSlim_Token_MetaAttr_UNKNOWN;

	if (out_name) {
		switch (token->fID) {
		case SLIM_TKID_METAAT_DUMMY:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">dummy<"), 7);
			break;
		default:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
			break;
		}
	}
	return token;
}

static slim_bool
TMetaInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(!TxxMLInfo_DoesUseFS(self));
	if (in_item->u.TK == slim_nil)
		return slim_false;

	switch (in_item->u.TK->fID) {
	case SLIM_TKID_METAAT_DUMMY:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">dummy<"), 7);
		break;
	default:
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		break;
	}
	return slim_true;
}

static TToken *
TMetaInfo_GetMetaElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		token = slim_nil;
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)&cSlim_Token_MetaElem_UNKNOWN;
	if (out_name)
		MetaInfo_GetElemTokenSS(token, out_name);
	return token;
}

static slim_int
TMetaInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						   TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						   slim_int *out_ex_flag)
{
	*out_ex_flag = SLIM_FLAG_NONE;
	return SLIM_FLAG_NONE;
}

static slim_int
TMetaInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					  TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					  slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return SLIM_FLAG_NONE;
}

void
MetaInfo_Register(TxxMLSchemaStore *in_schema_store)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_META, SLIM_FLAG_NONE,
		TMetaInfo_GetMetaElementInfo, TMetaInfo_LockElement, TMetaInfo_UnlockElemAttr,
		TMetaInfo_GetMetaAttrInfo, TMetaInfo_LockAttr, TMetaInfo_UnlockElemAttr,
		TMetaInfo_CheckSpecialAttr, TMetaInfo_AttrValInfo, slim_nil);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TxxMLElementInfo *
TOutlineNameID_ToMetaElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_META);
	}
	return (TxxMLElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TxxMLElementInfo *
TOutlineItem_GetMetaElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsMetaElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return (TxxMLElementInfo *)&cSlim_Token_MetaElem_UNKNOWN;
	}
	return TOutlineNameID_ToMetaElementInfoX(&item->uElement.fNameID, out_name);
}

TxxMLElementInfo *
TPageOutline_MetaElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TxxMLElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetMetaElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

slim_bool
TPageOutline_AddMetaItem(TPageOutline *self, slim_pix in_parent_item_pix, slim_int in_flag,
						 slim_pix in_src_item_pix, slim_pix *out_item_pix)
{
	TMetaBox_ItemElement *elem;
	TOutlineNameID nameid;
	slim_pix pix;

	TxxMLInfo *info;
	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Item);
	pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, TPageOutline_Root(self), pix);
	elem = TPageOutline_LocateItem(self, pix);
	elem->fFlag = in_flag;
	elem->fParentItemPix = in_parent_item_pix;
	elem->fSrcItemPix = in_src_item_pix;
	TPageOutline_UnlocateItem(self, pix);
	if (out_item_pix)
		*out_item_pix = pix;
	return slim_true;
}

void
TPageOutline_CloseMetaItem(TPageOutline *self, slim_pix in_item_pix)
{
	TPageOutline_SetReadable(self, in_item_pix, SLIM_UP);
}

slim_bool
TPageOutline_AddMetaText(TPageOutline *self, slim_pix in_parent_elem_pix,
						 slim_char *in_str, slim_int in_str_len,
						 slim_int in_flag, slim_int in_type,
						 slim_pix in_data_pool_root_pix,
						 slim_pix *out_text_pix)
{
	TMetaBox_TextElement *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix, str_pix;

	if (in_str && in_str_len > 0) {
		str_pix = TPageOutline_AddDataPoolItem(self, in_data_pool_root_pix, in_str, in_str_len);
		if (str_pix == slim_pix_nil)
			return slim_false;
	} else {
		str_pix = slim_pix_nil;
	}

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Text);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil) {
		TPageOutline_RemoveDataPoolItem(self, str_pix);
		return slim_false;
	}
	TPageOutline_ChainChildLast(self, in_parent_elem_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fType = in_type;
	elem->fStringPix = str_pix;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_text_pix)
		*out_text_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddMetaLink(TPageOutline *self, slim_pix in_parent_elem_pix,
						 slim_char *in_url, slim_int in_url_len,
						 slim_int in_flag, slim_int in_type, slim_int in_media,
						 slim_pix in_data_pool_root_pix,
						 slim_pix *out_link_pix)
{
	TMetaBox_LinkElement *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix, str_pix;

	if (in_url && in_url_len > 0) {
		str_pix = TPageOutline_AddDataPoolItem(self, in_data_pool_root_pix, in_url, in_url_len);
		if (str_pix == slim_pix_nil)
			return slim_false;
	} else {
		str_pix = slim_pix_nil;
	}
	
	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Link);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil) {
		TPageOutline_RemoveDataPoolItem(self, str_pix);
		return slim_false;
	}
	TPageOutline_ChainChildLast(self, in_parent_elem_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fType = in_type;
	elem->fMedia = in_media;
	elem->fURLStringPix = str_pix;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_link_pix)
		*out_link_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddMetaContent(TPageOutline *self, slim_pix in_parent_elem_pix,
							slim_byte *in_content, slim_int in_content_len, slim_int in_content_type, TURLString in_base_url,
							slim_int in_flag, slim_int in_type, slim_pix in_data_pool_root_pix,
							slim_pix *out_content_pix)
{
	TMetaBox_ContentElement *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix, cont_pix, base_url_pix;
	slim_char *s;

	if (in_content && in_content_len > 0) {
		cont_pix = TPageOutline_AddDataPoolItem(self, in_data_pool_root_pix, in_content, in_content_len);
		if (cont_pix == slim_pix_nil)
			return slim_false;
	} else {
		cont_pix = slim_pix_nil;
	}
	if (in_base_url) {
		s = TURLString_Lock(in_base_url);
		base_url_pix = TPageOutline_AddDataPoolItem(self, in_data_pool_root_pix, s, TURLString_Length(in_base_url));
		TURLString_Unlock(in_base_url);
		if (base_url_pix == slim_pix_nil) {
			TPageOutline_RemoveDataPoolItem(self, cont_pix);
			return slim_false;
		}
	} else {
		base_url_pix = slim_pix_nil;
	}
	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Content);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil) {
		TPageOutline_RemoveDataPoolItem(self, base_url_pix);
		TPageOutline_RemoveDataPoolItem(self, cont_pix);
		return slim_false;
	}
	TPageOutline_ChainChildLast(self, in_parent_elem_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fType = in_type;
	elem->fContentDataPix = cont_pix;
	elem->fMIMEType = in_content_type;
	elem->fBaseURLStringPix = base_url_pix;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_content_pix)
		*out_content_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddMetaDate(TPageOutline *self, slim_pix in_parent_elem_pix,
						 slim_char *in_str, slim_int in_str_len,
						 slim_int in_flag, slim_int in_type,
						 slim_pix in_data_pool_root_pix,
						 slim_pix *out_date_pix)
{
	TMetaBox_DateElement *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix, str_pix;

	if (in_str && in_str_len > 0) {
		str_pix = TPageOutline_AddDataPoolItem(self, in_data_pool_root_pix, in_str, in_str_len);
		if (str_pix == slim_pix_nil)
			return slim_false;
	} else {
		str_pix = slim_pix_nil;
	}

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Date);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil) {
		TPageOutline_RemoveDataPoolItem(self, str_pix);
		return slim_false;
	}
	TPageOutline_ChainChildLast(self, in_parent_elem_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fType = in_type;
	elem->fStringPix = str_pix;
	/* set parsed date to elem->fDate */
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_date_pix)
		*out_date_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddMetaInteger(TPageOutline *self, slim_pix in_parent_elem_pix,
							slim_int in_value, slim_int in_flag, slim_int in_type,
							slim_pix *out_item_pix)
{
	TMetaBox_IntegerElement *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Integer);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil) {
		return slim_false;
	}
	TPageOutline_ChainChildLast(self, in_parent_elem_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fType = in_type;
	elem->fInteger = in_value;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_item_pix)
		*out_item_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddAbstractHeader(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix *out_pix)
{
	TMetaBox_Header *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Header);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, in_item_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_pix)
		*out_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddAbstractBody(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix *out_pix)
{
	TMetaBox_Body *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Body);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, in_item_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_pix)
		*out_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddAbstractBlock(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix *out_pix)
{
	TMetaBox_Block *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Block);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, in_item_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_pix)
		*out_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddAbstractAnchor(TPageOutline *self, slim_pix in_item_pix,
							   slim_int in_flag, slim_pix in_url_str_pix, slim_pix *out_pix)
{
	TMetaBox_Anchor *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_Anchor);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, in_item_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fURLStringPix = in_url_str_pix;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_pix)
		*out_pix = elem_pix;
	return slim_true;
}

slim_bool
TPageOutline_AddAbstractIFrame(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag,
							   slim_pix in_cont_data_pix, slim_int in_content_type, slim_pix in_base_url_pix,
							   slim_pix *out_pix)
{
	TMetaBox_IFrame *elem;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_pix elem_pix;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_META);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)&cSlim_Token_MetaElem_IFrame);
	elem_pix = TPageOutline_NewElement(self, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (elem_pix == slim_pix_nil)
		return slim_false;
	TPageOutline_ChainChildLast(self, in_item_pix, elem_pix);
	elem = TPageOutline_LocateItem(self, elem_pix);
	elem->fFlag = in_flag;
	elem->fContentDataPix = in_cont_data_pix;
	elem->fMIMEType = in_content_type;
	elem->fBaseURLStringPix = in_base_url_pix;
	elem->fPageFrame = slim_pix_nil;
	TPageOutline_UnlocateItem(self, elem_pix);
	if (out_pix)
		*out_pix = elem_pix;
	return slim_true;
}

/* Ugh!: */
slim_bool
TPageOutline_FormatMetaItem(TPageOutline *self, slim_pix in_item_pix,
							slim_int in_alt_link_media, TString *out_title)
{
	slim_pix title_pix, gen_link_pix, alt_link_pix, link_pix, desc_pix, data_pix, base_url_pix;
	slim_pix pix, header_pix, anchor_pix, body_pix, content_pix;
	TOutlineItem *item;
	TxxMLElementInfo *info;
	TString title;
	slim_byte *p;
	slim_int len, data_type, data_mimetype;
	slim_bool ok;

	SLIM_INT_UNINITIALIZE(data_mimetype);

	if (out_title)
		*out_title = slim_nil;
	title = slim_nil;
	title_pix = gen_link_pix = alt_link_pix = desc_pix = data_pix = base_url_pix = slim_pix_nil;
	data_type = -1;

	pix = TPageOutline_FirstChild(self, in_item_pix);
	while (pix) {
		item = TPageOutline_LockItem(self, pix);
		info = TOutlineItem_GetMetaElementInfo(item);
		if (info) {
			switch (info->fBase.fID) {
			case SLIM_TKID_METAEL_TEXT:
				switch (((TMetaBox_TextElement *)item)->fType) {
				case SLIM_METABOX_TEXT_TYPE_TITLE:
					if (title_pix == slim_pix_nil)
						title_pix = ((TMetaBox_TextElement *)item)->fStringPix;
					break;
				case SLIM_METABOX_TEXT_TYPE_DESCRIPTION:
					if (desc_pix == slim_pix_nil)
						desc_pix = ((TMetaBox_TextElement *)item)->fStringPix;
					break;
				default:
					break;
				}
				break;
			case SLIM_TKID_METAEL_LINK:
				switch (((TMetaBox_LinkElement *)item)->fType) {
				case SLIM_METABOX_LINK_TYPE_HYPERLINK:
					if (((TMetaBox_LinkElement *)item)->fMedia & SLIM_CSS_MT_ALL) {
						if (gen_link_pix == slim_pix_nil)
							gen_link_pix = ((TMetaBox_LinkElement *)item)->fURLStringPix;
					} else if (((TMetaBox_LinkElement *)item)->fMedia & in_alt_link_media) {
						if (alt_link_pix == slim_pix_nil)
							alt_link_pix = ((TMetaBox_LinkElement *)item)->fURLStringPix;
					}
					break;
				default:
					break;
				}
				break;
			case SLIM_TKID_METAEL_CONTENT:
				switch (((TMetaBox_ContentElement *)item)->fType) {
				case SLIM_METABOX_CONTENT_TYPE_DESCRIPTION:
					if (data_pix == slim_pix_nil) {
						data_type = SLIM_METABOX_CONTENT_TYPE_DESCRIPTION;
						data_pix = ((TMetaBox_ContentElement *)item)->fContentDataPix;
						data_mimetype = ((TMetaBox_ContentElement *)item)->fMIMEType;
						base_url_pix = ((TMetaBox_ContentElement *)item)->fBaseURLStringPix;
					}
					break;
				case SLIM_METABOX_CONTENT_TYPE_CONTENT:
					if (data_pix == slim_pix_nil || data_type == SLIM_METABOX_CONTENT_TYPE_DESCRIPTION) {
						data_type = SLIM_METABOX_CONTENT_TYPE_CONTENT;
						data_pix = ((TMetaBox_ContentElement *)item)->fContentDataPix;
						data_mimetype = ((TMetaBox_ContentElement *)item)->fMIMEType;
						base_url_pix = ((TMetaBox_ContentElement *)item)->fBaseURLStringPix;
					}
					break;
				default:
					break;
				}
				break;
			default:
				break;
			}
		}
		TPageOutline_UnlockItem(self, pix);
		pix = TPageOutline_NextItem(self, pix);
	}

	if (alt_link_pix != slim_pix_nil)
		link_pix = alt_link_pix;
	else
		link_pix = gen_link_pix;
	if (title_pix == slim_pix_nil) {
		title_pix = link_pix;
	} else if (out_title) {
		len = TPageOutline_GetDataPoolItemSize(self, title_pix);
		p = TPageOutline_LockDataPoolItem(self, title_pix);
		title = String_NewSS(p, len);
		TPageOutline_UnlockDataPoolItem(self, title_pix);
		if (title == slim_nil)
			goto error_exit;
	}

	ok = TPageOutline_AddAbstractHeader(self, in_item_pix, SLIM_FLAG_NONE, &header_pix);
	if (!ok)
		goto error_exit;
	if (link_pix != slim_pix_nil) {
		ok = TPageOutline_AddAbstractAnchor(self, header_pix, SLIM_FLAG_NONE, link_pix, &anchor_pix);
		if (!ok)
			goto error_exit;
	} else {
		anchor_pix = header_pix;
	}
	if (title_pix != slim_pix_nil) {
		len = TPageOutline_GetDataPoolItemSize(self, title_pix);
		p = TPageOutline_LockDataPoolItem(self, title_pix);
		pix = TPageOutline_AppendText(self, anchor_pix, (slim_char *)p, len, SLIM_OUTLINE_TEXTFLAG_NONE, -1);
		TPageOutline_UnlockDataPoolItem(self, title_pix);
		if (pix == slim_pix_nil)
			goto error_exit;
	}
	if (desc_pix != slim_pix_nil || data_pix != slim_pix_nil) {
		ok = TPageOutline_AddAbstractBody(self, in_item_pix, SLIM_FLAG_NONE, &body_pix);
		if (!ok)
			goto error_exit;
		if (data_pix != slim_pix_nil) {
			ok = TPageOutline_AddAbstractIFrame(self, body_pix, SLIM_FLAG_NONE, data_pix, data_mimetype, base_url_pix, &content_pix);
			if (!ok)
				goto error_exit;
		} else {
			len = TPageOutline_GetDataPoolItemSize(self, desc_pix);
			p = TPageOutline_LockDataPoolItem(self, desc_pix);
			pix = TPageOutline_AppendText(self, body_pix, (slim_char *)p, len, SLIM_OUTLINE_TEXTFLAG_NONE, -1);
			TPageOutline_UnlockDataPoolItem(self, desc_pix);
			if (pix == slim_pix_nil)
				goto error_exit;
		}
	}

	if (out_title)
		*out_title = title;
	return slim_true;

error_exit:
	if (title != slim_nil)
		TString_Delete(title);
	return slim_false;
}

/* data pool */

slim_byte *
TPageOutline_LockDataPoolItem(TPageOutline *self, slim_pix in_pix)
{
	TOutlineDataPoolItem *item;
	slim_handle h;

	item = TPageOutline_LocateItem(self, in_pix);
	h = item->fHandle;
	TPageOutline_UnlocateItem(self, in_pix);
	return slim_handle_lock(h);
}

void
TPageOutline_UnlockDataPoolItem(TPageOutline *self, slim_pix in_pix)
{
	TOutlineDataPoolItem *item;
	slim_handle h;

	item = TPageOutline_LocateItem(self, in_pix);
	h = item->fHandle;
	TPageOutline_UnlocateItem(self, in_pix);
	slim_handle_unlock(h);
}

slim_byte *
TPageOutline_LocateDataPoolItem(TPageOutline *self, slim_pix in_pix)
{
	TOutlineDataPoolItem *item;
	slim_handle h;

	item = TPageOutline_LocateItem(self, in_pix);
	h = item->fHandle;
	TPageOutline_UnlocateItem(self, in_pix);
	return slim_handle_locate(h);
}

void
TPageOutline_UnlocateDataPoolItem(TPageOutline *self, slim_pix in_pix)
{
	TOutlineDataPoolItem *item;
	slim_handle h;

	item = TPageOutline_LocateItem(self, in_pix);
	h = item->fHandle;
	TPageOutline_UnlocateItem(self, in_pix);
	slim_handle_unlocate(h);
}

slim_int
TPageOutline_GetDataPoolItemSize(TPageOutline *self, slim_pix in_pix)
{
	TOutlineDataPoolItem *item;
	slim_int sz;

	item = TPageOutline_LocateItem(self, in_pix);
	sz = item->fSize;
	TPageOutline_UnlocateItem(self, in_pix);
	return sz;
}

slim_pix
TPageOutline_AddDataPoolItem(TPageOutline *self, slim_pix in_root_pix, slim_byte *in_s, slim_int in_len)
{
	TOutlineDataPoolItem *item;
	slim_pix pix;
	slim_handle h;
	slim_byte *s;

	SLIM_ASSERT(in_root_pix != slim_pix_nil);

	h = slim_handle_alloc(in_len + 1);
	if (h == slim_nil)
		return slim_pix_nil;
	pix = TPageOutline_NewItem(self, sizeof(TOutlineDataPoolItem));
	if (pix == slim_pix_nil) {
		slim_handle_free(h);
		return slim_pix_nil;
	}

	TPageOutline_ChainChildLast(self, in_root_pix, pix);
	item = TPageOutline_LocateItem(self, pix);
	item->fSize = in_len;
	item->fHandle = h;
	s = slim_handle_locate(h);
	slim_memcpy(s, in_s, in_len);
	s[in_len] = '\0';
	slim_handle_unlocate(h);
	TPageOutline_UnlocateItem(self, pix);
	return pix;
}

void
TPageOutline_RemoveDataPoolItem(TPageOutline *self, slim_pix in_pix)
{
	TOutlineDataPoolItem *item;

	if (in_pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, in_pix);
		slim_handle_free(item->fHandle);
		TPageOutline_UnlocateItem(self, in_pix);
		TPageOutline_RemoveItem(self, in_pix);
	}
}

void
TPageOutline_TidyDataPool(TPageOutline *self, slim_pix in_root_pix)
{
	slim_pix pix, next_pix;

	if (in_root_pix == slim_pix_nil)
		return;

	pix = TPageOutline_FirstChild(self, in_root_pix);
	while (pix) {
		next_pix = TPageOutline_NextItem(self, pix);
		TPageOutline_RemoveDataPoolItem(self, pix);
		pix = next_pix;
	}
	TPageOutline_RemoveItem(self, in_root_pix);
}

#endif /* SLIM_CONFIG_USE_FEED */
