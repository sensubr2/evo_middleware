/*
	slim_outline_xml.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/xmlat.h>

/* constant definition */
SLIM_ROM TXMLElementInfo cSlim_Token_XMLEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLEL_UNKNOWN, 0}
};

SLIM_ROM TXMLAttrInfo cSlim_Token_XMLAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAT_UNKNOWN, 0}
};

SLIM_ROM TXMLNSElementInfo cSlim_Token_XMLNSEL_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLNSEL_UNKNOWN, 0}
};

SLIM_ROM TXMLNSAttrInfo cSlim_Token_XMLNSAT_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLNSAT_UNKNOWN, 0}
};

/* XMLSpecialAttrsInfo */

static void
XMLSpecialAttrsInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_XMLAT_ENUMS) {
		out_name->s = XMLAttrInfo_GetItemName(in_token->fID);
		out_name->len = XMLAttrInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static slim_bool
TXMLSpecialAttrsInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (!TxxMLInfo_DoesUseFS(self))
		return slim_false;
	if (in_item->u.FS == slim_nil)
		return slim_false;
	out_name->s = TFixedString_Lock(in_item->u.FS);
	out_name->len = TFixedString_Length(in_item->u.FS);
	return slim_true;
}

static slim_bool
TXMLSpecialAttrsInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		XMLSpecialAttrsInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TXMLSpecialAttrsInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TXMLSpecialAttrsInfo_GetXMLElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(self->fxxMLID == SLIM_xxML_UNKNOWN);
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return (TToken *)SLIM_TOKEN_XMLEL_UNKNOWN;
}

static TToken *
TXMLSpecialAttrsInfo_GetXMLAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)XMLAttrInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_XMLAT_UNKNOWN;
	if (out_name)
		XMLSpecialAttrsInfo_GetAttrTokenSS(token, out_name);
	return token;
}

slim_int
slim_check_xml_special_attr(TToken *in_token, slim_int *out_ex_flag)
{
	*out_ex_flag = SLIM_FLAG_NONE;
	if (in_token == slim_nil)
		return SLIM_FLAG_NONE;

	switch (in_token->fID) {
	case SLIM_TKID_XMLAT_base:
		return SLIM_MLAT_FLAG_BASE;
	case SLIM_TKID_XMLAT_id:
		return SLIM_MLAT_FLAG_ID;
	case SLIM_TKID_XMLAT_lang:
		return SLIM_MLAT_FLAG_LANG;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

static slim_int
TXMLSpecialAttrsInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)XMLAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		if (in_attr_info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS)
			attr_token = in_attr_item->u.TK;
		else
			attr_token = slim_nil;
	}
	return slim_check_xml_special_attr(attr_token, out_ex_flag);
}

slim_int
slim_xml_special_attr_val_info(TToken *in_token)
{
	if (in_token != slim_nil && in_token->fID == SLIM_TKID_XMLAT_lang)
		return SLIM_MLATVAL_FLAG_CI;
	return SLIM_FLAG_NONE;
}

static slim_int
TXMLSpecialAttrsInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)XMLAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		if (in_attr_info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS)
			attr_token = in_attr_item->u.TK;
		else
			attr_token = slim_nil;
	}
	return slim_xml_special_attr_val_info(attr_token);
}

void
XMLSpecialAttrsInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_XML_SPECIAL_ATTRS, SLIM_FLAG_NONE,
		TXMLSpecialAttrsInfo_GetXMLElementInfo, TXMLSpecialAttrsInfo_LockElement, TXMLSpecialAttrsInfo_UnlockElemAttr,
		TXMLSpecialAttrsInfo_GetXMLAttrInfo, TXMLSpecialAttrsInfo_LockAttr, TXMLSpecialAttrsInfo_UnlockElemAttr,
		TXMLSpecialAttrsInfo_CheckSpecialAttr, TXMLSpecialAttrsInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

TXMLAttrInfo *
TOutlineNameID_ToXMLAttrInfo(TOutlineNameID *self)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_XML_SPECIAL_ATTRS);
	}
	if (info->fxxMLID == SLIM_xxML_XML_SPECIAL_ATTRS) {
		return (TXMLAttrInfo *)(*info->fGetAttrInfoProc)(self->fxxMLInfo, &self->fNameItem, slim_nil);
	} else {
		return SLIM_TOKEN_XMLAT_UNKNOWN;
	}
}

/* XMLNSInfo */

static slim_bool
TXMLNSInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (!TxxMLInfo_DoesUseFS(self))
		return slim_false;
	if (in_item->u.FS == slim_nil)
		return slim_false;
	out_name->s = TFixedString_Lock(in_item->u.FS);
	out_name->len = TFixedString_Length(in_item->u.FS);
	return slim_true;
}

static slim_bool
TXMLNSInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		return slim_false;
	}
	return slim_true;
}

static void
TXMLNSInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TXMLNSInfo_GetXMLNSElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(self->fxxMLID == SLIM_xxML_UNKNOWN);
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return (TToken *)SLIM_TOKEN_XMLNSEL_UNKNOWN;
}

static TToken *
TXMLNSInfo_GetXMLNSAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(self->fxxMLID == SLIM_xxML_UNKNOWN);
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return (TToken *)SLIM_TOKEN_XMLNSAT_UNKNOWN;
}

static slim_int
TXMLNSInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
							TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
							slim_int *out_ex_flag)
{
	*out_ex_flag = SLIM_FLAG_NONE;
	return SLIM_FLAG_NONE;
}

static slim_int
TXMLNSInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					   TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					   slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return SLIM_FLAG_NONE;
}

void
XMLNSInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_XMLNS, SLIM_xxMLINFO_FLAG_USE_FS,
		TXMLNSInfo_GetXMLNSElementInfo, TXMLNSInfo_LockElement, TXMLNSInfo_UnlockElemAttr,
		TXMLNSInfo_GetXMLNSAttrInfo, TXMLNSInfo_LockAttr, TXMLNSInfo_UnlockElemAttr,
		TXMLNSInfo_CheckSpecialAttr, TXMLNSInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

struct TOutlineSerializedURI_ {
	slim_pix fOutlinePix;
	slim_pix fPrefixInfo;
};
typedef struct TOutlineSerializedURI_ TOutlineSerializedURI;

static slim_bool
TPageOutline_SerializeXMLNSAttribute(TPageOutline *self, slim_pix in_outline_pix, slim_pix in_prefix_pix,
	TString in_str, TStringFormatCookie *in_cookie, TSpecFastArray *inout_stack)
{
	TOutlineSerializedURI *item, item2;
	TOutlinePrefixInfo *info;
	TFixedString uri, prefix;
	slim_int i, length;
	slim_bool ok;

	if (in_prefix_pix == slim_pix_nil)
		return slim_true;

	length = TSpecFastArray_Length(inout_stack);
	for(i = 0; i < length; i++) {
		item = TSpecFastArray_LocateItem(inout_stack, i);
		if (item->fPrefixInfo == in_prefix_pix) {
			TSpecFastArray_UnlocateItem(inout_stack, i);
			return slim_true;
		}
		TSpecFastArray_UnlocateItem(inout_stack, i);
	}
	info = TPageOutline_LocateItem(self, in_prefix_pix);
	uri = info->fURI;
	prefix = info->fPrefix;
	TPageOutline_UnlocateItem(self, in_prefix_pix);

	item2.fOutlinePix = in_outline_pix;
	item2.fPrefixInfo = in_prefix_pix;
	if (TSpecFastArray_Append(inout_stack, &item2) < 0)
		return slim_false;
	if (!uri)
		return slim_true;

	ok = TString_FormatChar(in_str, in_cookie, SLIM_C(' '));
	if (prefix) {
		ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("xmlns:"), 6);
		ok = ok && TString_FormatFS(in_str, in_cookie, prefix);
	} else {
		ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("xmlns"), 5);
	}
	ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("=\""), 2);
	ok = ok && TPageOutline_SerializeSS(self, TFixedString_Lock(uri), TFixedString_Length(uri), in_str, in_cookie, slim_false);
	TFixedString_Unlock(uri);
	ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('"'));
	return ok;
}

static void
TPageOutline_RemoveSerializedURI(TPageOutline *self, slim_pix in_outline_pix, TSpecFastArray *inout_stack)
{
	slim_int i;
	TOutlineSerializedURI *item;

	while(TSpecFastArray_Length(inout_stack) > 0) {
		i = TSpecFastArray_Length(inout_stack) - 1;
		item = TSpecFastArray_LocateItem(inout_stack, i);
		if (item->fOutlinePix != in_outline_pix) {
			TSpecFastArray_UnlocateItem(inout_stack, i);
			return;
		}
		TSpecFastArray_UnlocateItem(inout_stack, i);
		TSpecFastArray_RemoveLast(inout_stack);
	}
}

static slim_bool
TPageOutline_SerializeXMLAttribute(TPageOutline *self, slim_pix in_outline_pix, slim_pix in_attr_pix,
	TString in_str, TStringFormatCookie *in_cookie, TSpecFastArray *inout_stack)
{
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_split_ss attr_ss, ss[2];
	slim_char *val;
	slim_int chset, len;
	slim_pix prefix_pix;
	TFixedString prefix;
	slim_bool ok = slim_true;

	chset = TPageOutline_ContentStringCharSet(self);
	TOutlineAttributesReader_Start(&reader, self, in_attr_pix);
	while (ok && TOutlineAttributesReader_Next(&reader, &id, &val, &len)) {
		if (TOutlineNameID_Lock(id, slim_false, &attr_ss)) {
			ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C(' '));
			prefix_pix = reader.fPrefixInfo;
			prefix = TPageOutline_PrefixInfoPrefix(self, prefix_pix);
			if (prefix) {
				ok = ok && TString_FormatFS(in_str, in_cookie, prefix);
				ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C(':'));
			}
			ok = ok && TString_FormatSS(in_str, in_cookie, attr_ss.s, attr_ss.len);
			if (len > 0) {
				SLIM_SPLIT_SS_SET(ss[0], val, len);
				if (slim_i18n_splboth_char(&ss[0], chset, SLIM_T("\""), 1, chset)) {
					ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("=\'"), 2);
					ok = ok && TString_FormatSS(in_str, in_cookie, val, len);
					ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('\''));
				} else {
					ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("=\""), 2);
					ok = ok && TString_FormatSS(in_str, in_cookie, val, len);
					ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('\"'));
				}
			} else {
				ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("=\"\""), 3);
			}
			TOutlineNameID_Unlock(id, slim_false);

			ok = ok && TPageOutline_SerializeXMLNSAttribute(self, in_outline_pix, prefix_pix, in_str, in_cookie, inout_stack);
		} else {
			/* attribute is removed. */
		}
	}
	TOutlineAttributesReader_End(&reader);
	return ok;
}

static slim_bool
TPageOutline_SerializeXMLElement(TPageOutline *self, slim_pix in_outline_pix, TOutlineItem *in_item, slim_int in_dir,
	 TString in_str, TStringFormatCookie *in_cookie, TSpecFastArray *inout_stack,
	 slim_bool in_has_child)
{
	TFixedString prefix;
	slim_split_ss elem_ss;
	slim_bool ok = slim_true;

	if (in_dir == SLIM_DOWN) {
		if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
			ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('<'));
			prefix = TPageOutline_PrefixInfoPrefix(self, in_item->uElement.fPrefixInfo);
			if (prefix) {
				ok = ok && TString_FormatFS(in_str, in_cookie, prefix);
				ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C(':'));
			}
			ok = ok && TString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
			ok = ok && TPageOutline_SerializeXMLNSAttribute(self, in_outline_pix, in_item->uElement.fPrefixInfo, in_str, in_cookie, inout_stack);
			ok = ok && TPageOutline_SerializeXMLAttribute(self, in_outline_pix, in_item->uElement.fAttrPix, in_str, in_cookie, inout_stack);
			if (in_has_child) {
				ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('>'));
			} else {
				ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T(" />"), 3);
			}
			TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
		} else {
			ok = slim_true;
		}
	} else {
		if (in_has_child) {
			if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
				ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("</"), 2);
				prefix = TPageOutline_PrefixInfoPrefix(self, in_item->uElement.fPrefixInfo);
				if (prefix) {
					ok = ok && TString_FormatFS(in_str, in_cookie, prefix);
					ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C(':'));
				}
				ok = ok && TString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
				ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('>'));
				TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
			} else {
				ok = slim_true;
			}
		}
		TPageOutline_RemoveSerializedURI(self, in_outline_pix, inout_stack);
	}
	return ok;
}

slim_bool
TPageOutline_SerializePINode(TPageOutline *self, slim_pix in_outline_pix, TOutlineItem *in_item,
	 TString in_str, TStringFormatCookie *in_cookie, slim_int in_flag)
{
	slim_char *s;
	slim_bool ok;

	if (in_flag & (SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER|SLIM_OUTLINE_SERIALIZE_TEXTONLY)) {
		/* textContent, innerText */
		ok = slim_true;
	} else {
		/* innerHTML, serializeToString */
		ok = TString_FormatSS(in_str, in_cookie, SLIM_T("<?"), 2);
		s = TPageOutline_LockContentString(self, in_item->uPI.fTarget.off);
		ok = ok && TPageOutline_SerializeSS(self, s, in_item->uPI.fTarget.len, in_str, in_cookie, slim_true);
		TPageOutline_UnlockContentString(self);
		ok = TString_FormatSS(in_str, in_cookie, SLIM_T(" "), 1);
		s = TPageOutline_LockContentString(self, in_item->uPI.fData.off);
		ok = ok && TPageOutline_SerializeSS(self, s, in_item->uPI.fData.len, in_str, in_cookie, slim_true);
		TPageOutline_UnlockContentString(self);
		ok = TString_FormatSS(in_str, in_cookie, SLIM_T("?>"), 2);
	}
	return ok;
}

slim_int
TPageOutline_MakeSerializedXMLString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix,
									  slim_int in_flag, TString *out_string)
{
	TPageOutlineTraverse trav;
	TOutlineItem *outline_item;
	TString str;
	TStringFormatCookie cookie;
	slim_pix pix;
	slim_int dir;
	slim_bool has_child, ok, text_asis;
	TSpecFastArray stack;

	if (!TSpecFastArray_Initialize(&stack, sizeof(TOutlineSerializedURI)))
		return SLIM_E_NOMEM;

	str = String_NewSS(slim_nil, 0);
	if (str == slim_nil) {
		TSpecFastArray_Finalize(&stack);
		return SLIM_E_NOMEM;
	}

	TString_ContinueFormat(str, &cookie, 0);
	TPageOutlineTraverse_Initialize(&trav, in_start_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_end_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (!(in_flag & SLIM_OUTLINE_SERIALIZE_INCLUDESELF)) {
			if (pix == in_start_pix && dir == SLIM_DOWN)
				continue;
			if (pix == in_end_pix && dir == SLIM_UP)
				break;
		}

		ok = slim_true;
		outline_item = TPageOutline_LockItem(self, pix);
		if (TPageOutline_IsDOMReadableItem(self, outline_item)) {
			switch (outline_item->uObject.fType->fID) {
			case SLIM_OUTLINE_TYPEID_ROOT:
				if (pix == TPageOutline_Root(self)) {
					if (dir == SLIM_DOWN) {
#if 0
						ok = TString_FormatSS(str, &cookie, SLIM_T("<?xml version=\"1.0\" encoding=\"utf-8\"?>"), 38);
#endif
					}
				} else {
					/* DocumentFragment */
				}
				break;
			case SLIM_OUTLINE_TYPEID_TEXT:
				if (dir == SLIM_DOWN) {
					text_asis = in_flag & SLIM_OUTLINE_SERIALIZE_TEXTASIS;
					ok = TPageOutline_SerializeText(self, outline_item, str, &cookie, text_asis);
				}
				break;
			case SLIM_OUTLINE_TYPEID_COMMENT:
				if (in_flag & SLIM_OUTLINE_SERIALIZE_TEXTONLY)
					break;
				if (dir == SLIM_DOWN) {
					ok = TString_FormatSS(str, &cookie, SLIM_T("<!--"), 4);
					ok = ok && TPageOutline_SerializeText(self, outline_item, str, &cookie, slim_true);
					ok = ok && TString_FormatSS(str, &cookie, SLIM_T("-->"), 3);
				}
				break;
			case SLIM_OUTLINE_TYPEID_CDATASECTION:
				if (dir == SLIM_DOWN) {
					if (in_flag & SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER) {
						ok = TPageOutline_SerializeText(self, outline_item, str, &cookie, slim_true);
					} else {
						ok = TString_FormatSS(str, &cookie, SLIM_T("<![CDATA["), 9);
						ok = ok && TPageOutline_SerializeText(self, outline_item, str, &cookie, slim_true);
						ok = ok && TString_FormatSS(str, &cookie, SLIM_T("]]>"), 3);
					}
				}
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				if (in_flag & SLIM_OUTLINE_SERIALIZE_TEXTONLY)
					break;
				/* Ugh!: skip internal tag */
				has_child = TPageOutline_FirstChild(self, pix) != slim_pix_nil;
				ok = TPageOutline_SerializeXMLElement(self, pix, outline_item, dir, str, &cookie, &stack, has_child);
				break;
			case SLIM_OUTLINE_TYPEID_PI:
				if (dir == SLIM_DOWN) {
					ok = TPageOutline_SerializePINode(self, pix, outline_item, str, &cookie, in_flag);
				}
				break;
			default:
				break;
			}
		}
		TPageOutline_UnlockItem(self, pix);
		if (!ok) {
			TString_EndFormat(str, &cookie);
			TString_Delete(str);
			TSpecFastArray_Finalize(&stack);
			return SLIM_E_NOMEM;
		}
	}
	TString_EndFormat(str, &cookie);
	*out_string = str;
	TSpecFastArray_Finalize(&stack);
	return SLIM_E_OK;
}
