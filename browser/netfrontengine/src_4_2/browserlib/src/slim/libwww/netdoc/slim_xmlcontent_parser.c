/*
	slim_xmlcontent_parser.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/xmlat.h>

extern SLIM_ROM TxxMLElementInfo cSlim_Token_xxMLELEM_UNKNOWN;
extern SLIM_ROM TxxMLElementInfo cSlim_Token_xxMLATTR_UNKNOWN;

#define XMLContentParser_LexicalHandler(reader) ((reader)->fStdProperty.fLexicalHandler)
#define XMLContentParser_CDATAFormatter(reader) ((reader)->fACSProperty.fCDATAFormatter)

/*
 * xxMLSchema for xml: and xmlns:
 */

static TxxMLElementInfo *
XMLSpecialAttrsSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static TxxMLAttrInfo *
XMLSpecialAttrsSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	TXMLAttrInfo *info;

	if (in_s)
		info = XMLAttrInfo_CaseFindSS(in_s, in_len_or_id);
	else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_XMLAT_TOKENS)
		info = XMLAttrInfo_GetItem(in_len_or_id);
	else
		info = slim_nil;
	return (TxxMLAttrInfo *)info;
}

static slim_bool
XMLSpecialAttrsSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_XML_SPECIAL_ATTRS);
}

static slim_int
TXMLSpecialAttrsSchema_FindAttr2ByX(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info)
{
	TxxMLAttrInfo *attr_info;

	if (in_attr_schema_info) {
		attr_info = TxxMLSchema_FindAttrByX(in_attr_schema_info, in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
		if (attr_info) {
			*out_schema_info = in_attr_schema_info;
			*out_attr_info = attr_info;
			return SLIM_E_OK;
		}
	}
	*out_schema_info = self;
	*out_attr_info = (*self->fFindAttrByX)(in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
	return SLIM_E_OK;
}

void
TXMLSpecialAttrsSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_XML_SPECIAL_ATTRS,
		XMLSpecialAttrsSchema_DefaultFindElementByX, XMLSpecialAttrsSchema_DefaultFindAttrByX,
		XMLSpecialAttrsSchema_DefaultIsKnownNameSpace, slim_nil);
	self->fFindAttr2ByX = TXMLSpecialAttrsSchema_FindAttr2ByX;
}

static TxxMLElementInfo *
XMLNSSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static TxxMLAttrInfo *
XMLNSSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static slim_bool
XMLNSSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_XMLNS);
}

static slim_int
TXMLNSSchema_FindAttr2ByX(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info)
{
	TxxMLAttrInfo *attr_info;

	if (in_attr_schema_info) {
		attr_info = TxxMLSchema_FindAttrByX(in_attr_schema_info, in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
		if (attr_info) {
			*out_schema_info = in_attr_schema_info;
			*out_attr_info = attr_info;
			return SLIM_E_OK;
		}
	}
	*out_schema_info = self;
	*out_attr_info = (*self->fFindAttrByX)(in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
	return SLIM_E_OK;
}

void
TXMLNSSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_XMLNS,
		XMLNSSchema_DefaultFindElementByX, XMLNSSchema_DefaultFindAttrByX,
		XMLNSSchema_DefaultIsKnownNameSpace, slim_nil);
	self->fFindAttr2ByX = TXMLNSSchema_FindAttr2ByX;
}

#ifdef SLIM_CONFIG_USE_XML

/*
 * TPageOutline utilities
 */

static slim_bool
TPageOutline_WriteRawContentString(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int *out_off, slim_int *out_len)
{
	slim_int off, len;
	slim_bool ok;
	slim_char *dst_str;

	ok = TContentString_WriteContentStringX(&self->fContentString, slim_nil, in_len, SLIM_FLAG_NONE, &off, &len);
	if (!ok) {
		return slim_false;
	}

	dst_str = TPageOutline_LocateContentString(self, 0);
	slim_memcpy(dst_str + off, in_s, in_len);
	TPageOutline_UnlocateContentString(self);

	if (out_off) {
		*out_off = off;
	}
	if (out_len) {
		*out_len = len;
	}
	return slim_true;
}

static slim_pix
TPageOutline_NewRawTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len)
{
	slim_pix text_pix;
	slim_int off, len;

	/* write content string */
	if (!TPageOutline_WriteRawContentString(self, in_s, in_len, &off, &len)) {
		return slim_pix_nil;
	}

	/* allocate item */
	text_pix = TPageOutline_NewText(self, off, len, -1);
	if (text_pix == slim_pix_nil) {
		TPageOutline_FreeContentString(self, off, len);
		return slim_pix_nil;
	}
	return text_pix;
}

slim_pix
TPageOutline_AppendRawText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len)
{
	slim_pix text_pix;

	text_pix = TPageOutline_NewRawTextNode(self, in_s, in_len);
	if(!text_pix)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, text_pix);
	return text_pix;
}

/*
 *	XMLContentParser utilities
 */

static slim_int
TXMLContentParser_PrepareElementAttr(TXMLContentParser *self, TOutlineNameID *in_elem_nameid, TxxMLSchema *in_elem_schema,
									 slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
									 TXMLAttributes *in_attr, slim_pix *out_pix, slim_int *out_flag)
{
	slim_pix attr_pix;
	slim_int i, len, err, kind, dummy;
	slim_int flag = SLIM_FLAG_NONE;
	slim_split_ss uri_ss, qname, prefix, local, value;
	TxxMLAttrInfo *attrinfo;
	TOutlineAttributesWriter writer;
	slim_int result = SLIM_TKHNDL_E_OK;
	TxxMLSchema *schema, *attrschema;
	TxxMLInfo *info;
	TFixedString uri;
	TOutlineNameID attr_nameid;
	slim_bool b;

	SLIM_PTR_UNINITIALIZE(info);

	if (!TOutlineAttributesWriter_Start(&writer, TXMLContentParser_PageOutline(self)))
		return SLIM_TKHNDL_E_NOMEM;

	TXMLAttributes_StartRead(in_attr);
	for (i = 0; i < TXMLAttributes_GetLength(in_attr); i++) {
		uri = TXMLAttributes_GetURI(in_attr, i);
		schema = slim_nil;
		if (uri != slim_nil) {
			len = TFixedString_Length(uri);
			if (len > 0) {
				schema = TContentParser_FindSchemaByNameSpace(&self->fBase, TFixedString_Locate(uri), len);
				TFixedString_Unlocate(uri);
			}
		}
		if (in_elem_schema->fFindAttr2ByX != slim_nil) {
			if (uri != slim_nil) {
				uri_ss.s = TFixedString_Lock(uri);
				uri_ss.len = TFixedString_Length(uri);
			} else {
				uri_ss.s = SLIM_T("");
				uri_ss.len = 0;
			}
			TXMLAttributes_GetLocalName(in_attr, i, &local.s, &local.len);
			err = (*in_elem_schema->fFindAttr2ByX)(in_elem_schema, in_elem_uri_s, in_elem_uri_len, in_elem_s, in_elem_len_or_id,
				schema, uri_ss.s, uri_ss.len, local.s, local.len, &attrschema, &attrinfo);
			if (uri != slim_nil) {
				TFixedString_Unlock(uri);
			}
			if (err != SLIM_E_OK)
				continue;
			if (attrschema && attrinfo && attrinfo->fBase.fID != SLIM_TKID_xxMLAT_UNKNOWN) {
				info = TContentParser_FindInfoBySchema(&self->fBase, attrschema);
				TOutlineNameID_TK_Init(&attr_nameid, info, &attrinfo->fBase);
			} else {
				info = &self->fBase.fClass->fSchemaStore->fAnonInfo;
				if (!TOutlineNameID_FS_Init(&attr_nameid, info, local.s, local.len)) {
					result = SLIM_TKHNDL_E_NOMEM;
					break;
				}
			}
			TXMLAttributes_GetQName(in_attr, i, &qname.s, &qname.len);
			SLIM_ASSERT(qname.s + qname.len == local.s + local.len);
			if (local.s > qname.s) {
				prefix.s = qname.s;
				prefix.len = local.s - qname.s - 1 /* ':' */;
			} else {
				prefix.s = slim_nil;
				prefix.len = 0;
			}
			TXMLAttributes_GetValue(in_attr, i, &value.s, &value.len);
			kind = TOutlineNameID_CheckSpecialAttr(in_elem_nameid, &attr_nameid, &dummy);
			b = TOutlineAttributesWriter_AppendItemNS(&writer, &attr_nameid, &uri_ss, &prefix,
				value.s, value.len, kind);
			TOutlineNameID_Tidy(&attr_nameid);
			if (!b) {
				result = SLIM_TKHNDL_E_NOMEM;
				break;
			}
			flag |= kind;
			continue;
		}

		if (schema != slim_nil) {
			if (self->fBase.fClass->fSelectDefaultSchema != slim_nil) {
				schema = (*self->fBase.fClass->fSelectDefaultSchema)(&self->fBase, schema->fxxMLID, schema);
				if (schema != slim_nil) {
					info = TContentParser_FindInfoBySchema(&self->fBase, schema);
				}
			} else {
				info = TContentParser_FindInfoBySchema(&self->fBase, schema);
				schema = info->fDefaultSchema;
			}
		}
		if (schema == slim_nil) {
			schema = in_elem_schema;
			info = TOutlineNameID_xxMLInfo(in_elem_nameid);
		}

		TXMLAttributes_GetLocalName(in_attr, i, &local.s, &local.len);
		attrinfo = TxxMLSchema_FindAttrByX(schema, in_elem_s, in_elem_len_or_id, local.s, local.len);
		if (attrinfo == slim_nil)
			continue;

		TXMLAttributes_GetValue(in_attr, i, &value.s, &value.len);

		if (attrinfo->fBase.fID != SLIM_TKID_xxMLAT_UNKNOWN) {
			TOutlineNameID_TK_Init(&attr_nameid, info, &attrinfo->fBase);
		} else {
			info = &self->fBase.fClass->fSchemaStore->fAnonInfo;
			if (!TOutlineNameID_FS_Init(&attr_nameid, info, local.s, local.len)) {
				result = SLIM_TKHNDL_E_NOMEM;
				break;
			}
		}
		kind = TOutlineNameID_CheckSpecialAttr(in_elem_nameid, &attr_nameid, &dummy);
		b = TOutlineAttributesWriter_AppendItem(&writer, &attr_nameid, value.s, value.len, kind);
		TOutlineNameID_Tidy(&attr_nameid);
		if (!b) {
			result = SLIM_TKHNDL_E_NOMEM;
			break;
		}
		flag |= kind;
	}
	TXMLAttributes_EndRead(in_attr);
	if (result != SLIM_TKHNDL_E_OK) {
		TOutlineAttributesWriter_End(&writer, slim_nil);
		return result;
	}
	TOutlineAttributesWriter_End(&writer, &attr_pix);
	*out_pix = attr_pix;
	*out_flag = flag;
	return result;
}

static TString
TXMLContentParser_MakeCurrentStartElementString(TXMLContentParser *self)
{
	TXMLReader *reader;
	TXMLReader_NSMapItem *item;
	TxxMLToken *token;
	TString str;
	TStringFormatCookie cookie;
	slim_split_ss ss[3];
	slim_char *s, *prefix, *uri;
	slim_int tokenizer_flag, errflag, errcode, len, prefix_len, uri_len;
	slim_pix elem_pix, pix;
	slim_bool ok = slim_true, is_strict_mode;

	reader = &self->fXMLReader.fBase;
	token = (TxxMLToken *)self->fToken;
	SLIM_ASSERT(token->fBase.fType == SLIM_xxMLTOKEN_TYPE_StartTag || token->fBase.fType == SLIM_xxMLTOKEN_TYPE_EmptyTag);

	str = String_NewSS(slim_nil, 0);
	if (!str)
		return slim_nil;
	TString_ContinueFormat(str, &cookie, 0);

	/* open */
	ok = ok && TString_FormatSS(str, &cookie, self->fToken->fWhole.s,
		token->u.Tag.fName.s + token->u.Tag.fName.len - self->fToken->fWhole.s);

	/* attributes */
	SLIM_SPLIT_SS_SET(ss[0], token->u.Tag.fAttrs.s, token->u.Tag.fAttrs.len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	tokenizer_flag = self->fXMLReader.fTokenizer.fBase.fFlag;
	is_strict_mode = xxMLTokenizer_IsStrict(tokenizer_flag);
	while (ss[0].len > 0) {
		s = ss[0].s;
		if (xxMLTokenizer_SplitAttribute(ss, slim_true, tokenizer_flag, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
			break;
		if (is_strict_mode) {
			if (slim_ss_streq_ss(ss[2].s, ss[2].len, SLIM_T("xmlns"), 5) ||
				slim_ss_prefix_ss(ss[2].s, ss[2].len, SLIM_T("xmlns:"), 6)) {
				continue;
			}
		} else {
			if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("xmlns"), 5) ||
				slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_T("xmlns:"), 6)) {
				continue;
			}
		}
		len = ss[0].s - s;
		slim_ss_zapwhite(&s, &len);
		if (len > 0) {
			ok = ok && TString_FormatChar(str, &cookie, SLIM_C(' '));
			ok = ok && TString_FormatSS(str, &cookie, s, len);
		}
	}

	/* xmlns and xmlns: */
	elem_pix = TTree_FirstChild(&reader->fTree, reader->fElementStackRoot);
	while (elem_pix != slim_pix_nil) {
		pix = TTree_FirstChild(&reader->fTree, elem_pix);
		while (pix != slim_pix_nil) {
			item = TTree_LockItem(&reader->fTree, pix);
			if (item->fOverriddenItem == slim_pix_nil)  {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T(" xmlns"), 6);
				prefix_len = TFixedString_Length(item->fPrefix);
				uri_len = TFixedString_Length(item->fURI);
				prefix = TFixedString_Lock(item->fPrefix);
				uri = TFixedString_Lock(item->fURI);
				if (prefix_len > 0) {
					ok = ok && TString_FormatChar(str, &cookie, SLIM_C(':'));
					ok = ok && TString_FormatSS(str, &cookie, prefix, prefix_len);
				}
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("=\""), 2);
				ok = ok && TString_FormatSS(str, &cookie, uri, uri_len);
				ok = ok && TString_FormatChar(str, &cookie, SLIM_C('\"'));
				TFixedString_Unlock(item->fURI);
				TFixedString_Unlock(item->fPrefix);
			}
			TTree_UnlockItem(&reader->fTree, pix);
			pix = TTree_Next(&reader->fTree, pix);
		}
		elem_pix = TTree_Next(&reader->fTree, elem_pix);
	}

	/* close */
	ok = ok && TString_FormatSS(str, &cookie, token->u.Tag.fAttrs.s + token->u.Tag.fAttrs.len,
		(self->fToken->fWhole.s + self->fToken->fWhole.len) - (token->u.Tag.fAttrs.s + token->u.Tag.fAttrs.len));

	TString_EndFormat(str, &cookie);
	if (!ok) {
		TString_Delete(str);
		return slim_nil;
	}
	return str;
}

slim_int
TXMLContentParser_StartXMLText(TXMLContentParser *self)
{
	TString elem_str;
	slim_pix pix;
	slim_int off, len;

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_XML_TEXT)
		return SLIM_TKHNDL_E_OK;
	if (self->fToken == slim_nil)
		return SLIM_TKHNDL_E_OK;

	off = TReaderInput_OffsetOf(&self->fInput.fBase, self->fToken->fWhole.s) + self->fToken->fWhole.len;

	elem_str = TXMLContentParser_MakeCurrentStartElementString(self);
	if (elem_str == slim_nil)
		return SLIM_TKHNDL_E_NOMEM;

	len = TString_Length(elem_str);
	if (len > 0) {
		pix = TPageOutline_AppendRawText(self->fBase.fPageOutline, self->fCurrentElement, TString_Lock(elem_str), len);
		TString_Unlock(elem_str);
		TString_Delete(elem_str);
		if (pix == slim_pix_nil)
			return SLIM_TKHNDL_E_NOMEM;
	} else {
		TString_Delete(elem_str);
	}

	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_XML_TEXT;
	self->fXMLTextStartDepth = self->fElementsDepth;
	self->fXMLTextStartOffset = off;
	return SLIM_TKHNDL_E_OK;
}

slim_int
TXMLContentParser_EndXMLText(TXMLContentParser *self)
{
	slim_pix pix;
	slim_char *s;
	slim_int off, len;

	self->fFlag &= ~SLIM_XMLCNTPARSER_FLAG_XML_TEXT;

	if (self->fToken == slim_nil)
		return SLIM_TKHNDL_E_OK;

	off = TReaderInput_OffsetOf(&self->fInput.fBase, self->fToken->fWhole.s);
	len = off + self->fToken->fWhole.len - self->fXMLTextStartOffset;
	if (len <= 0)
		return SLIM_TKHNDL_E_OK;

	s = TReaderInput_String(&self->fInput.fBase) - TReaderInput_PrecedingLength(&self->fInput.fBase);
	s += self->fXMLTextStartOffset;
	pix = TPageOutline_AppendRawText(self->fBase.fPageOutline, self->fCurrentElement, s, len);
	if (pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;
	TXMLContentParser_NormalizeTextChildren(self, self->fCurrentElement);
	return SLIM_TKHNDL_E_OK;
}

/*
 *	SAX event handler
 */

static slim_int
TXMLContentParser_HandleEndDocument(TXMLContentHandler *in_self)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;

	TPageOutline_SetReadable(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), SLIM_UP);

	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_DONE;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_NotifyStartElement(TXMLContentParser *self, slim_pix in_parent_pix,
									 TOutlineNameID *in_nameid,
									 slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix,
									 slim_pix in_attr_pix, slim_int in_offset)
{
	TXMLContentParserClass *classe = (TXMLContentParserClass *)self->fBase.fClass;
	slim_pix pix;

	if (classe->fNotifyStartElementProc)
		return (*classe->fNotifyStartElementProc)(self, in_parent_pix, in_nameid, in_namespaceURI, in_prefix, in_attr_pix, in_offset);

	pix = TPageOutline_AppendXMLElement(self->fBase.fPageOutline, in_parent_pix, in_nameid, in_namespaceURI, in_prefix, in_attr_pix, in_offset);
	if (pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;
	self->fCurrentElement = pix;
	self->fElementsDepth++;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_NotifyEndElement(TXMLContentParser *self, slim_pix in_parent_pix, slim_pix in_pix)
{
	TXMLContentParserClass *classe = (TXMLContentParserClass *)self->fBase.fClass;

	if (classe->fNotifyEndElementProc)
		return (*classe->fNotifyEndElementProc)(self, in_parent_pix, in_pix);

	self->fCurrentElement = in_parent_pix;
	self->fElementsDepth--;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandleStartElement(TXMLContentHandler *in_self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	TxxMLSchema *schema;
	TxxMLInfo *info;
	TToken *eleminfo;
	slim_pix attr_pix = slim_pix_nil;
	slim_int offset, result, elem_len;
	slim_int attrs_flag = SLIM_FLAG_NONE;
	slim_char *elem_s;
	TOutlineNameID nameid;
	slim_split_ss prefix;

	SLIM_PTR_UNINITIALIZE(info);

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_XML_TEXT) {
		self->fElementsDepth++;
		return SLIM_TKHNDL_E_OK;
	}

	schema = slim_nil;
	if (in_namespaceURI != slim_nil && in_namespaceURI->len > 0) {
		schema = TContentParser_FindSchemaByNameSpace(&self->fBase, in_namespaceURI->s, in_namespaceURI->len);
	}
	if (schema != slim_nil) {
		if (self->fBase.fClass->fSelectDefaultSchema != slim_nil) {
			schema = (*self->fBase.fClass->fSelectDefaultSchema)(&self->fBase, schema->fxxMLID, schema);
			if (schema != slim_nil) {
				info = TContentParser_FindInfoBySchema(&self->fBase, schema);
			}
		} else {
			info = TContentParser_FindInfoBySchema(&self->fBase, schema);
			schema = info->fDefaultSchema;
		}
	}
	if (schema == slim_nil) {
		schema = self->fDefaultSchema;
		info = TContentParser_FindInfoBySchema(&self->fBase, schema);
	}

	elem_s = in_localname->s;
	elem_len = in_localname->len;
	eleminfo = (TToken *)TxxMLSchema_FindElementBySS(schema, elem_s, elem_len);
	if (eleminfo != slim_nil && eleminfo->fID != SLIM_TKID_xxMLEL_UNKNOWN) {
		TOutlineNameID_TK_Init(&nameid, info, eleminfo);
		elem_s = slim_nil;
		elem_len = eleminfo->fID;
	} else {
		info = &self->fBase.fClass->fSchemaStore->fAnonInfo;
		schema = info->fDefaultSchema;	/* Ugh!: */
		if (!TOutlineNameID_FS_Init(&nameid, info, elem_s, elem_len))
			return SLIM_TKHNDL_E_NOMEM;
	}
	if (TXMLAttributes_GetLength(in_attr) > 0) {
		result = TXMLContentParser_PrepareElementAttr(self, &nameid, schema,
			in_namespaceURI->s, in_namespaceURI->len, elem_s, elem_len, in_attr, &attr_pix, &attrs_flag);
		if (result != SLIM_TKHNDL_E_OK) {
			TOutlineNameID_Tidy(&nameid);
			if (result == SLIM_SAXHNDL_E_PARSE) {
				TXMLContentParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("attribute"));
			}
			return result;
		}
	}

	SLIM_ASSERT(in_qname->s + in_qname->len == in_localname->s + in_localname->len);
	if (in_localname->s > in_qname->s) {
		prefix.s = in_qname->s;
		prefix.len = in_localname->s - in_qname->s - 1; /* remove ':' */
	} else {
		prefix.s = slim_nil;
		prefix.len = 0;
	}
	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, self->fToken->fWhole.s);
	result = TXMLContentParser_NotifyStartElement(self, self->fCurrentElement, &nameid, in_namespaceURI, &prefix, attr_pix, offset);
	TOutlineNameID_Tidy(&nameid);
	if (result != SLIM_TKHNDL_E_OK)
		return result;

	if (attrs_flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
		if (!TPageOutline_RegisterGroupedElem(self->fBase.fPageOutline, &self->fBase.fCDATAFormatter, self->fCurrentElement, attrs_flag))
			return SLIM_TKHNDL_E_NOMEM;
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandleEndElement(TXMLContentHandler *in_self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	slim_int err, flag;
	slim_pix parent_elem_pix;

	flag = self->fFlag;
	if (flag & SLIM_XMLCNTPARSER_FLAG_XML_TEXT) {
		SLIM_ASSERT(self->fElementsDepth >= self->fXMLTextStartDepth);
		if (self->fElementsDepth != self->fXMLTextStartDepth) {
			self->fElementsDepth--;
			return SLIM_TKHNDL_E_OK;
		}
		err = TXMLContentParser_EndXMLText(self);
		if (err != SLIM_TKHNDL_E_OK)
			return err;
		self->fElementsDepth--;
		return SLIM_TKHNDL_E_OK;
	}

	parent_elem_pix = TXMLContentParser_ParentItem(self, self->fCurrentElement);
	return TXMLContentParser_NotifyEndElement(self, parent_elem_pix, self->fCurrentElement);
}

static void
TPageOutline_ConcatTextNode(TPageOutline *self, slim_pix in_prev_pix, slim_pix in_pix)
{
	TOutlineItem *item, *prev_item;
	slim_bool remove;

	remove = slim_false;
	item = TPageOutline_LocateItem(self, in_pix);
	prev_item = TPageOutline_LocateItem(self, in_prev_pix);
	if ((item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT) &&
		!(item->uText.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY)) &&
		(prev_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT) &&
		!(prev_item->uText.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY))) {
		if (prev_item->uText.fOffset + prev_item->uText.fLength == item->uText.fOffset) {
			prev_item->uText.fLength += item->uText.fLength;
			remove = slim_true;
		}
	}
	TPageOutline_UnlocateItem(self, in_prev_pix);
	TPageOutline_UnlocateItem(self, in_pix);
	if (remove) {
		TPageOutline_RemoveItem(self, in_pix);
	}
}

static slim_int
TXMLContentParser_HandleCharacters(TXMLContentHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	slim_bool is_cdata, is_nbsp = slim_false, is_shy = slim_false;
	slim_pix pix, prev_pix;
	slim_int flag = SLIM_OUTLINE_TEXTFLAG_NONE;

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_XML_TEXT)
		return SLIM_TKHNDL_E_OK;

	is_cdata = (self->fFlag & SLIM_XMLCNTPARSER_FLAG_IN_CDATA);
	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_IN_REFERENCE) {
		slim_int charset = TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter);
		slim_int langset = CharSetInfo_GetLangSet(charset);
		if (langset != SLIM_I18N_LANGSET_WESTERN &&
			langset != SLIM_I18N_LANGSET_UNIVERSAL) {
			is_nbsp = (self->fRefChar == 160);
			is_shy = (self->fRefChar == 173);
		}
	}
	if (is_nbsp) {
		pix = TXMLContentParser_AppendNBSPText(self, self->fCurrentElement, SLIM_T(" "), 1);
	} else if (is_shy) {
		pix = TXMLContentParser_AppendSHYText(self, self->fCurrentElement, SLIM_T("-"), 1);
	} else if (is_cdata) {
		pix = TXMLContentParser_AppendCDATASection(self, self->fCurrentElement, in_str, in_len);
	} else {
		pix = TXMLContentParser_AppendText(self, self->fCurrentElement, in_str, in_len, flag);
	}
	if (pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;

	prev_pix = TPageOutline_PrevItem(self->fBase.fPageOutline, pix);
	if (prev_pix != slim_pix_nil)
		TPageOutline_ConcatTextNode(self->fBase.fPageOutline, prev_pix, pix);

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandlePI(TXMLContentHandler *in_self, slim_split_ss *in_target, slim_split_ss *in_data)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	slim_pix pix;

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_XML_TEXT) {
		return SLIM_TKHNDL_E_OK;
	}

	pix = TXMLContentParser_AppendPI(self, self->fCurrentElement, in_target->s, in_target->len, in_data->s, in_data->len);
	if (pix == slim_pix_nil) {
		return SLIM_TKHNDL_E_NOMEM;
	}
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandleComment(TXMLLexicalHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	slim_pix pix;

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_XML_TEXT)
		return SLIM_TKHNDL_E_OK;

	pix = TXMLContentParser_AppendComment(self, self->fCurrentElement, in_str + in_off, in_len);
	if (pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandleStartCDATA(TXMLLexicalHandler *in_self)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;

	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_IN_CDATA;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandleEndCDATA(TXMLLexicalHandler *in_self)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;

	self->fFlag &= ~SLIM_XMLCNTPARSER_FLAG_IN_CDATA;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLContentParser_HandleStartDTD(TXMLLexicalHandler *in_self, slim_split_ss *in_name,
								 slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	slim_int err;

	err = TPageOutline_SetDocType(self->fBase.fPageOutline, in_name, in_pubid, in_sysid);
	return (err != SLIM_E_NOMEM) ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

/*
 * CDATAFormatter
 */

slim_int
TXMLContentParser_ResolveReference(TCDATAFormatter *in_self, slim_char *out_buf, slim_char *in_s, slim_int in_len,
								   slim_bool in_has_semicolon, slim_int in_to_chset, slim_int in_flag)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	slim_int code;

	/* default */
	if(!TCDATAFormatter_ParseReference(in_self, in_s, in_len, in_has_semicolon, &code, in_flag))
		return -1;
	self->fRefChar = code;
	return TCDATAFormatter_ConvertUnicode(in_self, out_buf, code, in_to_chset, in_flag);
}

static slim_bool
TXMLContentParser_ParseReference(TCDATAFormatter *in_self, slim_char *in_s, slim_int in_len,
								 slim_bool in_has_semicolon, slim_int *out_code, slim_int in_flag)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	THTMLEntityInfo *info;
	slim_bool is_strict_mode = CDATAFormatter_xxMLTokenizer_IsStrictMode(in_flag);

	if(in_s[0] == SLIM_C('#')) /* CharRef has been parsed by xxMLTokenizer_ParseReference */
		return slim_false;

	if (self->fEntityFlag & SLIM_XMLCNTPARSER_USE_HTMLENTITIES) {
		info = HTMLEntityInfo_CaseFindSS(in_s, in_len);
		if (info == slim_nil)
			return slim_false;
		if (!in_has_semicolon && !(info->fFlag & SLIM_HTMLENTITY_FLAG_NOSEMICOLON))
			return slim_false;
		*out_code = info->fCode;
		return slim_true;
	}
	if ((self->fEntityFlag & SLIM_XMLCNTPARSER_USE_NBSP) &&
		(is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_TKNAM_HTEN_nbsp, SLIM_TKLEN_HTEN_nbsp) : slim_ss_istreq_ss(in_s, in_len, SLIM_TKNAM_HTEN_nbsp, SLIM_TKLEN_HTEN_nbsp))) {
		*out_code = 160;
		return slim_true;
	}
	if ((self->fEntityFlag & SLIM_XMLCNTPARSER_USE_SHY) &&
		(is_strict_mode ? slim_ss_streq_ss(in_s, in_len, SLIM_TKNAM_HTEN_shy, SLIM_TKLEN_HTEN_shy) : slim_ss_istreq_ss(in_s, in_len, SLIM_TKNAM_HTEN_shy, SLIM_TKLEN_HTEN_shy))) {
		*out_code = 173;
		return slim_true;
	}
	return slim_false;
}

static void
TXMLContentParser_InitCDATAFormatter(TContentParser *in_self)
{
	slim_int i;

	TCDATAFormatter_SetResolveReferenceProc(&in_self->fCDATAFormatter, TXMLContentParser_ResolveReference);
	TCDATAFormatter_SetParseReferenceProc(&in_self->fCDATAFormatter, TXMLContentParser_ParseReference);
	for (i = 0; i < SLIM_CDATAFMT_CASEs; i++) {
		TCDATAFormatter_AddFlag(&in_self->fCDATAFormatter, i, SLIM_CDATAFORMAT_FLAG_AsXML);
	}
}

/*
 *	implementation of TContentParser
 */

static slim_int
TXMLContentParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self;

	TReaderInput_Expand(&self->fInput.fBase, in_s, in_len, in_eod);

	switch (TXMLReader_Parse(&self->fXMLReader.fBase, &self->fInput, *in_self->fClass->fMaxStayTime)) {
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		*out_consume = TReaderInput_Length(&self->fInput.fBase);
		return SLIM_E_EOF;
	case SLIM_READER_E_WOULDBLOCK:
		*out_consume = 0;
		return SLIM_E_WOULDBLOCK;
	case SLIM_READER_E_NOMEM:
		self->fFlag |= SLIM_XMLCNTPARSER_FLAG_ERR_NOMEM;
		*out_consume = -1;
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
	default:
		self->fFlag |= SLIM_XMLCNTPARSER_FLAG_ERR_PARSER;
		*out_consume = -1;
		return SLIM_E_GENERIC;
	}
}

static slim_int
TXMLContentParser_ContentRead(TContent in_content, void *in_data, slim_int *inout_len, slim_int in_offset,
							  slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	TXMLContentParser *self = (TXMLContentParser *)in_arg;
	slim_int input_len, len;

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_DONE)
		return SLIM_POLL_DONE;

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_ERRORMASK)
		return SLIM_POLL_ERROR;

	input_len = *inout_len;
	*inout_len = 0;

	TReaderInput_SetEncoding(&self->fInput.fBase, in_charset);
	TContentParser_Parse((TContentParser *)self, in_data, input_len, in_data, in_charset, in_eod, &len);

	if (self->fFlag & SLIM_XMLCNTPARSER_FLAG_DONE) {
		TXMLContentParser_PageOutline(self)->fFlag |= SLIM_OUTLINE_DOCTREEPREPARED;
		return SLIM_POLL_DONE;
	}
	return SLIM_POLL_CONTINUE;
}

static slim_int
TXMLContentParser_Progress(TContentParser *in_self)
{
	slim_int sleep;
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	sleep = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	return sleep;
}

static void
TXMLContentParser_Abort(TContentParser *in_self)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self;

	TPageOutline_SetReadable(self->fBase.fPageOutline, TPageOutline_Root(self->fBase.fPageOutline), SLIM_UP);
	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_DONE;
	self->fFlag &= ~(SLIM_XMLCNTPARSER_FLAG_IN_CDATA|SLIM_XMLCNTPARSER_FLAG_XML_TEXT);
	self->fElementsDepth = 0;
}

static slim_int
TXMLContentParser_HandleFatalError(TXMLErrorHandler *in_self, TSAXParseException *in_e)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;
	TBrowser *br = TContentParser_Browser(&self->fBase);

	TXMLContentParser_Abort(&self->fBase);
	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_ERR_SYNTAX;
	if (br && !TBrowser_PostXMLSAXError(br, SLIM_XMLREADER_E_PARSE, in_e)) 
		return SLIM_TKHNDL_E_NOMEM;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
XMLContentParser_ResolveAndHandleReference(TXMLReader *in_self, TxxMLTokenizer *in_tokenizer, TxxToken *in_token, TReaderInput *in_reader_input, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fContentHandler->fUserData;
	TCDATAFormatter *formatter;
	slim_int len, formatter_case, err;
	slim_char buf[SLIM_XMLREADER_RESOLVE_REF_BUF_LEN];
	slim_bool post_ignorable;
	slim_split_ss ss[2];

	formatter = XMLContentParser_CDATAFormatter(in_self);
	if (formatter == slim_nil)
		formatter = &in_self->fCDATAFormatter;

	formatter_case = SLIM_CDATAFMT_CASE_PRESERVE;
	len = TCDATAFormatter_ResolveReferenceByCase(formatter, slim_nil, in_s, in_len, slim_true, in_charset, formatter_case);
	if (len <= 0) {
		if (!TXMLReader_DoesIgnoreGrammerError(in_self)) {
			TXMLReader_NewAndHandleSAXParseException(in_self, SLIM_XMLERR_TYPE_GRAMMAR, (slim_opaque)SLIM_XMLERR_GV_Reference);
			return SLIM_SAXHNDL_E_PARSE;
		} else {
			SLIM_DP(("** avoid invalid entity/character reference error **"));
			return SLIM_TKHNDL_E_OK;
		}
	}
	if (len > SLIM_XMLREADER_RESOLVE_REF_BUF_LEN) {
		/* Ugh! */
		return SLIM_TKHNDL_E_GENERIC;
	}
	len = TCDATAFormatter_ResolveReferenceByCase(formatter, buf, in_s, in_len, slim_true, in_charset, formatter_case);
	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_IN_REFERENCE;
	err = TXMLReader_HandleToken_HandleLeadingSpace(in_self, buf, len, &ss[0]);
	if (err != SLIM_TKHNDL_E_OK) {
		goto exit;
	}
	post_ignorable = XMLReader_HandleToken_VerifyTrailingSpace(in_tokenizer, in_token, in_reader_input, ss);
	TXMLReader_HandleToken_VerifyBeforeAfterRoot(in_self, &err);
	if (err != SLIM_TKHNDL_E_OK){
		goto exit;
	}
	if (ss[0].len > 0) {
		err = TXMLContentHandler_Characters(in_self->fContentHandler, ss[0].s, 0, ss[0].len);
		if (err != SLIM_TKHNDL_E_OK)
			goto exit;
		else
			TXMLReader_SetState(in_self, SLIM_XML_SAX_STATE_Content);
	}
	if (post_ignorable && ss[1].len > 0) {
		err = TXMLContentHandler_IgnorableWhitespace(in_self->fContentHandler, ss[1].s, 0, ss[1].len);
	}
exit:
	self->fFlag &= ~SLIM_XMLCNTPARSER_FLAG_IN_REFERENCE;
	return err;
}


static slim_int
XMLContentParser_HandleReference(TXMLTokenizeModule *in_self, TxxMLToken *in_token, TXMLReaderInput *in_input)
{
	TTextXMLReader *self = (TTextXMLReader *)in_self->fUserData;
	TXMLLexicalHandler *lex_handler;
	slim_int err;

	lex_handler = XMLContentParser_LexicalHandler(&self->fBase);
	if (in_token->u.Ref.s[0] != SLIM_C('#')) {
		err = TXMLLexicalHandler_StartEntity(lex_handler, &in_token->u.Ref);
		if (err != SLIM_TKHNDL_E_OK)
			return err;
	}
	err = XMLContentParser_ResolveAndHandleReference(&self->fBase,
		&self->fTokenizer.fBase, &in_token->fBase, &in_input->fBase,
		in_token->u.Ref.s, in_token->u.Ref.len, in_token->fBase.fCharSet);
	if (err != SLIM_TKHNDL_E_OK)
		return err;
	if (in_token->u.Ref.s[0] != SLIM_C('#')) {
		err = TXMLLexicalHandler_EndEntity(lex_handler, &in_token->u.Ref);
	}
	return err;
}

static slim_int
XMLContentParser_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	TXMLReader *reader;
	TXMLContentParser *parser;
	TXMLContentParserClass *classe;
	TxxMLToken *token = (TxxMLToken *)in_token;
	slim_int ret;

	reader = (TXMLReader *)in_self->fUserData;
	parser = (TXMLContentParser *)reader->fContentHandler->fUserData;
	classe = TXMLContentParser_Class(parser);

	parser->fToken = in_token;
	if (token->fBase.fType == SLIM_xxMLTOKEN_TYPE_Reference) {
		ret = XMLContentParser_HandleReference(in_self, token, in_input);
	} else {
		ret = (*classe->fTextXMLHandleTokenProc)(in_self, in_token, in_input);
	}
	parser->fToken = slim_nil;
	return ret;
}

static void
TXMLContentParser_InitHandlers(TXMLContentParser *self)
{
	TXMLContentParserClass *classe = (TXMLContentParserClass *)self->fBase.fClass;
	TXMLErrorHandler_Init(&self->fErrorHandler, &classe->fErrorHandlerClass, (slim_opaque)self);
	TXMLContentHandler_Init(&self->fContentHandler, &classe->fContentHandlerClass, (slim_opaque)self);
	TXMLLexicalHandler_Init(&self->fLexicalHandler, &classe->fLexicalHandlerClass, (slim_opaque)self);
}

static slim_bool
TXMLContentParser_InitReader(TXMLContentParser *self)
{
	TXMLContentParserClass *classe = (TXMLContentParserClass *)self->fBase.fClass;

	if(!TTextXMLReader_Init(&self->fXMLReader, classe->fXMLReaderClass, (slim_opaque)self))
		return slim_false;

	self->fToken = slim_nil;
	TXMLReader_SetContentHandler(&self->fXMLReader.fBase, &self->fContentHandler);
	TXMLReader_SetErrorHandler(&self->fXMLReader.fBase, &self->fErrorHandler);
	if (TXMLReader_SetProperty(&self->fXMLReader.fBase, SLIM_T("http://xml.org/sax/properties/lexical-handler"), 45, (slim_opaque)&self->fLexicalHandler) != SLIM_READER_E_OK) {
		TXMLReader_Tidy(&self->fXMLReader.fBase);
		return slim_false;
	}
	if (TXMLReader_SetProperty(&self->fXMLReader.fBase, SLIM_T("http://access.co.jp/sax/properties/cdata-formatter"), 50, (slim_opaque)&self->fBase.fCDATAFormatter) != SLIM_READER_E_OK) {
		TXMLReader_Tidy(&self->fXMLReader.fBase);
		return slim_false;
	}
	self->fXMLReader.fTokenizeModule.fHandleToken = XMLContentParser_HandleToken;
	return slim_true;
}

slim_bool
TXMLContentParser_Initialize(TContentParser *in_self, TContentParserClass *in_class,
							 TContent in_content, slim_int in_default_schema_id)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self;
	TURLString url;

	self->fFlag = SLIM_FLAG_NONE;
	self->fEntityFlag = SLIM_FLAG_NONE;
	self->fCurrentElement = slim_pix_nil;
	self->fElementsDepth = 0;

	self->fDefaultSchema = TContentParser_FindSchemaBySchemaID(in_self, in_default_schema_id);
	SLIM_ASSERT(self->fDefaultSchema != slim_nil);

	TXMLContentParser_InitHandlers(self);

	if (!TXMLContentParser_InitReader(self))
		return slim_false;
	TXMLReaderInput_Initialize(&self->fInput, slim_nil, 0,
		TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter), slim_false);
	url = TContent_URL(in_content);
	TXMLReaderInput_SetSystemID(&self->fInput, TURLString_Lock(url), TURLString_Length(url));
	TURLString_Unlock(url);

	TContentReader_SetReadProc(&in_self->fContentReader.Base, TXMLContentParser_ContentRead, (slim_opaque)self);
	return slim_true;
}

slim_bool
TXMLContentParser_OpenDocument(TXMLContentParser *self, slim_int in_mimetype)
{
	self->fCurrentElement = TPageOutline_OpenDocument(self->fBase.fPageOutline, in_mimetype);

	if (self->fCurrentElement == slim_pix_nil)
		return slim_false;

	TXMLContentParser_SetReadable(self, self->fCurrentElement, SLIM_DOWN);
	self->fElementsDepth++;
	return slim_true;
}

void
TXMLContentParser_Tidy(TContentParser *in_self)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self;

	if (in_self->fFlag & SLIM_CONTPARSER_STARTED) {
		TXMLReader_Tidy(&self->fXMLReader.fBase);
		TXMLReaderInput_Finalize(&self->fInput);
	}
}

/* Obsolete */
slim_bool
TXMLContentParser_Restart(TXMLContentParser *self)
{
	self->fFlag = SLIM_FLAG_NONE;
	self->fCurrentElement = slim_pix_nil;
	self->fElementsDepth = 0;

	TReaderInput_Seek(&self->fInput.fBase, 0, SLIM_SEEK_SET);
	TReaderInput_SetEncoding(&self->fInput.fBase, TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter));
	TXMLReader_Tidy(&self->fXMLReader.fBase);
	return TXMLContentParser_InitReader(self);
}

static slim_int
TXMLContentParser_CreateElement(TContentParser *in_self, slim_char *in_tag, slim_int in_len, slim_int in_charset,
	slim_pix *out_pix)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self;
	TxxMLSchema *schema;
	TxxMLInfo *info;
	TToken *eleminfo;
	slim_pix pix;
	TOutlineNameID nameid;
	TPageOutline *outline;

	schema = self->fDefaultSchema;
	info = TContentParser_FindInfoBySchema(&self->fBase, schema);

	eleminfo = (TToken *)TxxMLSchema_FindElementBySS(schema, in_tag, in_len);
	if (eleminfo) {
		TOutlineNameID_TK_Init(&nameid, info, eleminfo);
	} else {
		info = &self->fBase.fClass->fSchemaStore->fAnonInfo;
		if (!TOutlineNameID_FS_Init(&nameid, info, in_tag, in_len)) {
			return SLIM_E_NOMEM;
		}
	}
	outline = self->fBase.fPageOutline;
	pix = TPageOutline_AppendElement(outline, outline->fUnchainRoot, &nameid, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	*out_pix = pix;
	return SLIM_E_OK;
}

static slim_int
TXMLContentParser_InsertBeforeNode(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_before_this,
								   slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	slim_int err;

	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckInsertBefore(netdoc, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	if (TNetDoc_BrowserPane(netdoc) == slim_nil)
		PageDepot_NotifyMutation(&netdoc->fClass->fBrowser->fPageDepotClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET,
		                         in_parent_pix, TPageOutline_ParentItem(&netdoc->fPageOutline, in_child_start_pix), slim_pix_nil);
	return TNetDoc_DoChainChildBefore(netdoc, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix);
}

static slim_int
TXMLContentParser_ReplaceChildNode(TContentParser *in_self, slim_pix in_parent_pix,
								   slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	slim_int err;
	slim_pix mutation_pix;

	/* check IsWaitForMutation */
	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckReplaceChild(netdoc, in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return SLIM_E_OK;
	if (TNetDoc_BrowserPane(netdoc) == slim_nil) {
		mutation_pix = (in_child_start_pix) ? TPageOutline_ParentItem(&netdoc->fPageOutline, in_child_start_pix) : slim_pix_nil;
		PageDepot_NotifyMutation(&netdoc->fClass->fBrowser->fPageDepotClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, in_parent_pix, mutation_pix, slim_pix_nil);
	}
	err = TNetDoc_DoChainChildBefore(netdoc, in_parent_pix, in_old_pix, in_child_start_pix, in_child_end_pix);
	if (err != SLIM_E_OK)
		return err;
	return TNetDoc_DoUnchainTree(netdoc, in_old_pix, in_old_pix);
}

static slim_int
TXMLContentParser_RemoveChildNode(TContentParser *in_self, slim_pix in_parent_pix,
								  slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	TNetDoc *netdoc = in_self->fNetDoc;
	slim_int err;

	if (netdoc->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	err = TNetDoc_CheckRemoveChild(netdoc, in_parent_pix, in_child_start_pix, in_child_end_pix, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (TNetDoc_BrowserPane(netdoc) == slim_nil)
		PageDepot_NotifyMutation(&netdoc->fClass->fBrowser->fPageDepotClass, netdoc, SLIM_DEPOT_NOTIFY_MUTATION_RESET, in_parent_pix, slim_pix_nil, slim_pix_nil);
	return TNetDoc_DoUnchainTree(netdoc, in_child_start_pix, in_child_end_pix);
}

static slim_int
TXMLContentParser_QueryUnchain(TContentParser *in_self, TInvokerInfo *in_invoker, slim_pix in_outline_pix)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self;
	TPageOutline *outline = in_self->fPageOutline;
	TOutlineItem *item;

	if (!(self->fFlag & SLIM_XMLCNTPARSER_FLAG_DONE)) {
		if (TPageOutline_IsAncestorOf(outline, in_outline_pix, self->fCurrentElement)) {
			return SLIM_E_INVAL;
		}
		if (TPageOutline_IsAncestorOf(outline, in_outline_pix, outline->fUnreadablePix)) {
			return SLIM_E_INVAL;
		}
	}
	item = TPageOutline_LocateItem(outline, in_outline_pix);
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT) {
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		return SLIM_E_INVAL;
	}
	TPageOutline_UnlocateItem(outline, in_outline_pix);
	return SLIM_E_OK;
}

static slim_int
TXMLContentParser_QueryModifyAttribute(TContentParser *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag)
{
	*out_flag = SLIM_FLAG_NONE;
	return SLIM_E_OK;
}

/*
 * Class method
 */

static void
XMLContentParser_InitHandlerClasses(TXMLContentParserClass *in_class)
{
	XMLErrorHandler_Initialize(&in_class->fErrorHandlerClass);
	in_class->fErrorHandlerClass.fFatalError = TXMLContentParser_HandleFatalError;

	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);
	in_class->fContentHandlerClass.fEndDocument = TXMLContentParser_HandleEndDocument;
	in_class->fContentHandlerClass.fStartElement = TXMLContentParser_HandleStartElement;
	in_class->fContentHandlerClass.fEndElement = TXMLContentParser_HandleEndElement;
	in_class->fContentHandlerClass.fCharacters = TXMLContentParser_HandleCharacters;
	in_class->fContentHandlerClass.fIgnorableWhitespace = slim_nil;
	in_class->fContentHandlerClass.fProcessingInstruction = TXMLContentParser_HandlePI;

	XMLLexicalHandler_Initialize(&in_class->fLexicalHandlerClass);
	in_class->fLexicalHandlerClass.fComment = TXMLContentParser_HandleComment;
	in_class->fLexicalHandlerClass.fStartCDATA = TXMLContentParser_HandleStartCDATA;
	in_class->fLexicalHandlerClass.fEndCDATA = TXMLContentParser_HandleEndCDATA;
	in_class->fLexicalHandlerClass.fStartDTD = TXMLContentParser_HandleStartDTD;
	in_class->fLexicalHandlerClass.fEndDTD = slim_nil;
	in_class->fLexicalHandlerClass.fStartEntity = slim_nil;
	in_class->fLexicalHandlerClass.fEndEntity = slim_nil;
}

void
XMLContentParser_Initialize(TXMLContentParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
					 TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
					 TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
					 TTextXMLReaderClass *in_textxmlreader)
{
	ContentParser_Initialize((TContentParserClass *)in_class, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);

#if 0
	in_class->fBase.fStartProc = TXMLContentParser_Start;
	in_class->fBase.fSelectDefaultSchema = TXMLContentParser_SelectDefaultSchema;
#else
	/* Ugh!: need re-implementation by subclass */
	in_class->fBase.fStartProc = slim_nil;
	in_class->fBase.fSelectDefaultSchema = slim_nil;
#endif

	in_class->fBase.fParseProc = TXMLContentParser_Parse;
	in_class->fBase.fProgressProc = TXMLContentParser_Progress;
	in_class->fBase.fAbortProc = TXMLContentParser_Abort;
	in_class->fBase.fTidyProc = TXMLContentParser_Tidy;
	in_class->fBase.fTidyForRestartProc = TXMLContentParser_Tidy;
	in_class->fBase.fInitCDATAFormatter = TXMLContentParser_InitCDATAFormatter;
	in_class->fBase.fCreateElementProc = TXMLContentParser_CreateElement;
	in_class->fBase.fInsertBeforeNodeProc = TXMLContentParser_InsertBeforeNode;
	in_class->fBase.fReplaceChildNodeProc = TXMLContentParser_ReplaceChildNode;
	in_class->fBase.fRemoveChildNodeProc = TXMLContentParser_RemoveChildNode;
	in_class->fBase.fQueryUnchainProc = TXMLContentParser_QueryUnchain;
	in_class->fBase.fQueryModifyAttributeProc = TXMLContentParser_QueryModifyAttribute;
	XMLContentParser_InitHandlerClasses(in_class);
	in_class->fXMLReaderClass = in_textxmlreader;
	in_class->fTextXMLHandleTokenProc = TTextXMLReader_HandleToken;

	in_class->fNotifyStartElementProc = slim_nil;
	in_class->fNotifyEndElementProc = slim_nil;
}

void
XMLContentParser_Finalize(TXMLContentParserClass *in_class)
{
	;
}

#endif /* SLIM_CONFIG_USE_XML */
