/*
	slim_outline_rss.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_RSS

#include <slim/private/www/ml/feed/rssel.h>
#include <slim/private/www/ml/feed/rssat.h>

/* constant definition */
SLIM_ROM TRSSElementInfo cSlim_Token_RSSEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSEL_UNKNOWN, 0}
};
SLIM_ROM TRSSAttrInfo cSlim_Token_RSSAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_UNKNOWN, 0}
};

/* RSSInfo */

static void
RSSInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_RSSEL_ENUMS) {
		out_name->s = RSSElementInfo_GetItemName(in_token->fID);
		out_name->len = RSSElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static void
RSSInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_RSSAT_ENUMS) {
		out_name->s = RSSAttrInfo_GetItemName(in_token->fID);
		out_name->len = RSSAttrInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TRSSInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		RSSInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static slim_bool
TRSSInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		RSSInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TRSSInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TRSSInfo_GetRSSElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)RSSElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_RSSEL_UNKNOWN;
	if (out_name)
		RSSInfo_GetElemTokenSS(token, out_name);
	return token;
}

static TToken *
TRSSInfo_GetRSSAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)RSSAttrInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_RSSAT_UNKNOWN;
	if (out_name)
		RSSInfo_GetAttrTokenSS(token, out_name);
	return token;
}

static slim_int
TRSSInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
TRSSInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)RSSAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_RSS:
			attr_token = in_attr_item->u.TK;
			break;
		case SLIM_xxML_XML_SPECIAL_ATTRS:
			return slim_xml_special_attr_val_info(in_attr_item->u.TK);
		default:
			attr_token = slim_nil;
			break;
		}
	}
	if (attr_token == slim_nil || attr_token->fID < 0 || attr_token->fID >= SLIM_TKID_RSSAT_ENUMS)
		return SLIM_FLAG_NONE;

	switch (attr_token->fID) {
	case SLIM_TKID_RSSAT_type:
		return SLIM_MLATVAL_FLAG_CI;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

void
RSSInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_RSS, SLIM_FLAG_NONE,
		TRSSInfo_GetRSSElementInfo, TRSSInfo_LockElement, TRSSInfo_UnlockElemAttr,
		TRSSInfo_GetRSSAttrInfo, TRSSInfo_LockAttr, TRSSInfo_UnlockElemAttr,
		TRSSInfo_CheckSpecialAttr, TRSSInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TRSSElementInfo *
TOutlineNameID_ToRSSElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_RSS);
	}
	return (TRSSElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TRSSElementInfo *
TOutlineItem_GetRSSElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsRSSElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
		}
		return SLIM_TOKEN_RSSEL_UNKNOWN;
	}
	return TOutlineNameID_ToRSSElementInfoX(&item->uElement.fNameID, out_name);
}

TRSSElementInfo *
TPageOutline_RSSElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TRSSElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetRSSElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

TRSSAttrInfo *
TOutlineNameID_ToRSSAttrInfo(TOutlineNameID *self)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_RSS);
	}
	if (info->fxxMLID == SLIM_xxML_RSS) {
		return (TRSSAttrInfo *)(*info->fGetAttrInfoProc)(self->fxxMLInfo, &self->fNameItem, slim_nil);
	} else {
		return SLIM_TOKEN_RSSAT_UNKNOWN;
	}
}

slim_int
TPageOutline_CheckRSSMobileLink(TPageOutline *self, slim_pix in_parent_pix, TOutlineNameID *in_nameid)
{
	TOutlineItem *item;
	THTMLElementInfo *html_elem_info;
	TRSSElementInfo *rss_elem_info;
	slim_bool ok = slim_false;

	if (in_parent_pix == slim_pix_nil)
		return slim_false;
	if (!TOutlineNameID_IsXHTMLName(in_nameid))
		return slim_false;

	html_elem_info = TOutlineNameID_ToHTMLElementInfo(in_nameid);
	if (html_elem_info == slim_nil || html_elem_info->fBase.fID != SLIM_TKID_HTEL_link)
		return slim_false;

	item = TPageOutline_LocateItem(self, in_parent_pix);
	if (TOutlineItem_IsRSSElement(item)) {
		rss_elem_info = TOutlineItem_GetRSSElementInfo(item);
		if (rss_elem_info != slim_nil) {
			switch (rss_elem_info->fBase.fID) {
			case SLIM_TKID_RSSEL_channel:
			case SLIM_TKID_RSSEL_item:
				ok = slim_true;
				break;
			default:
				break;
			}
		}
	}
	TPageOutline_UnlocateItem(self, in_parent_pix);
	return ok;
}

#endif
