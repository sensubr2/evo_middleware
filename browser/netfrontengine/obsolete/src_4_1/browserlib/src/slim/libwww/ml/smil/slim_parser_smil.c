/*
	slim_parser_smil.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#ifdef SLIM_CONFIG_USE_SMIL

#define TSMILParser_Class(self) ((TSMILParserClass *)(self)->fBase.fClass)
#define TSMILParser_NeedCheckNameSpace(self) (TSMILParser_Class(self)->fCheckNameSpace)

/* constant definition  */
#define SLIM_TKID_SMILEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
SLIM_ROM TSMILElementInfo cSlim_SMILElementInfo_Unknown = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_SMILEL_UNKNOWN, 0}
};

#define SLIM_TKID_SMILAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN
SLIM_ROM THTMLAttrInfo cSlim_SMILAttrInfo_Unknown = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_SMILAT_UNKNOWN, 0}
};

#define SLIM_TOKEN_SMILEL_UNKNOWN ((TSMILElementInfo *)&cSlim_SMILElementInfo_Unknown)
#define SLIM_TOKEN_SMILAT_UNKNOWN ((TSMILAttrInfo *)&cSlim_SMILAttrInfo_Unknown)



static slim_bool
slim_smil_parser_is_ignorable(TXMLAttributes *in_attr)
{
	slim_bool result;
	slim_int i;
	slim_int len;
	slim_split_ss ss;
	slim_bool ok;
	TSMILAttrInfo *at_info;
	TSMILKeywordInfo *kw_info;

	len = TXMLAttributes_GetLength(in_attr);
	if (0 >= len)
		return slim_true;

	result = slim_true;
	TXMLAttributes_StartRead(in_attr);
	for (i = 0; i < len; i++) {
		/* TODO: check name space */
		ok = TXMLAttributes_GetLocalName(in_attr, i, &ss.s, &ss.len);
		if (!ok)
			continue;
		at_info = SMILAttrInfo_CaseFindSS(ss.s, ss.len);
		if (at_info) {
			if (SLIM_TKID_SMILAT_skip_content == at_info->fBase.fID) {
				ok = TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len);
				if (!ok)
					continue;
				kw_info = SMILKeywordInfo_CaseFindSS(ss.s, ss.len);
				if (kw_info) {
					if (SLIM_TKID_SMILKW_false == kw_info->fBase.fID)
						result = slim_false;
				}
				break;
			}
		}
	}
	TXMLAttributes_EndRead(in_attr);

	return result;
}



/* SMILInfo */

static void
SMILInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_SMILEL_ENUMS) {
		out_name->s = SMILElementInfo_GetItemName(in_token->fID);
		out_name->len = SMILElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
}

static void
SMILInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_SMILAT_ENUMS) {
		out_name->s = SMILAttrInfo_GetItemName(in_token->fID);
		out_name->len = SMILAttrInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">UNKNOWN<"), 9);
	}
}

static slim_bool
TSMILInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SMILInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static slim_bool
TSMILInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SMILInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TSMILInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TSMILInfo_GetSMILElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)SMILElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_SMILEL_UNKNOWN;
	if (out_name)
		SMILInfo_GetElemTokenSS(token, out_name);
	return token;
}

static TToken *
TSMILInfo_GetSMILAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)SMILAttrInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_SMILAT_UNKNOWN;
	if (out_name)
		SMILInfo_GetAttrTokenSS(token, out_name);
	return token;
}

static slim_int
TSMILInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)SMILAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_SMIL:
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
	case SLIM_TKID_SMILAT_id:
		return SLIM_MLAT_FLAG_ID;
	case SLIM_TKID_SMILAT_class:
		return SLIM_MLAT_FLAG_CLASS;
	case SLIM_TKID_SMILAT_xml_lang:
		return SLIM_MLAT_FLAG_LANG;
	case SLIM_TKID_SMILAT_title:
		return SLIM_MLAT_FLAG_TITLE;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

static slim_int
TSMILInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
					  TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
					  slim_char *in_attr_val, slim_int in_attr_val_len)
{
	TToken *attr_token, *elem_token;
	slim_char *s;

	if (TxxMLInfo_DoesUseFS(in_attr_info)) {
		if (in_attr_item->u.FS == slim_nil) {
			attr_token = slim_nil;
		} else {
			s = TFixedString_Locate(in_attr_item->u.FS);
			attr_token = (TToken *)SMILAttrInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_SMIL:
			attr_token = in_attr_item->u.TK;
			break;
		case SLIM_xxML_XML_SPECIAL_ATTRS:
			return slim_xml_special_attr_val_info(in_attr_item->u.TK);
		default:
			attr_token = slim_nil;
			break;
		}
	}
	if (attr_token == slim_nil || attr_token->fID < 0 || attr_token->fID >= SLIM_TKID_SMILAT_ENUMS)
		return SLIM_FLAG_NONE;

	switch (attr_token->fID) {
	case SLIM_TKID_SMILAT_defaultState:
	case SLIM_TKID_SMILAT_override:
	case SLIM_TKID_SMILAT_system_language:
	case SLIM_TKID_SMILAT_systemLanguage:
		return SLIM_MLATVAL_FLAG_CI;
	case SLIM_TKID_SMILAT_type:
		elem_token = TSMILInfo_GetSMILElementInfo(in_elem_info, in_elem_item, slim_nil);
		switch (elem_token->fID) {
		case SLIM_TKID_SMILEL_animation:
		case SLIM_TKID_SMILEL_audio:
		case SLIM_TKID_SMILEL_img:
		case SLIM_TKID_SMILEL_layout:
		case SLIM_TKID_SMILEL_ref:
		case SLIM_TKID_SMILEL_text:
		case SLIM_TKID_SMILEL_textstream:
		case SLIM_TKID_SMILEL_video:
			return SLIM_MLATVAL_FLAG_CI;
		default:
			break;
		}
		break;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

void
SMILInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_SMIL, SLIM_FLAG_NONE,
		TSMILInfo_GetSMILElementInfo, TSMILInfo_LockElement, TSMILInfo_UnlockElemAttr,
		TSMILInfo_GetSMILAttrInfo, TSMILInfo_LockAttr, TSMILInfo_UnlockElemAttr,
		TSMILInfo_CheckSpecialAttr, TSMILInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

/* SMILSchema */
static TxxMLElementInfo *
SMILSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLElementInfo *ret;

	ret = slim_nil;
	if(in_s)
		ret = (TxxMLElementInfo *)SMILElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_SMILEL_TOKENS)
		ret = (TxxMLElementInfo *)SMILElementInfo_GetItem(in_len_or_id);

	return ret;
}

static TxxMLAttrInfo *
SMILSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLAttrInfo *ret;

	ret = slim_nil;
	if (in_s) {
		ret = (TxxMLAttrInfo *)SMILAttrInfo_CaseFindSS(in_s, in_len_or_id);
	} else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_SMILAT_TOKENS) {
		ret = (TxxMLAttrInfo *)SMILAttrInfo_GetItem(in_len_or_id);
	}

	return ret;
}

static slim_bool
SMILSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_SMIL);
}

void
TSMILSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_SMIL,
		SMILSchema_DefaultFindElementByX, SMILSchema_DefaultFindAttrByX,
		SMILSchema_DefaultIsKnownNameSpace, slim_nil);
}

#define TSMILParser_PageOutline(self) ((self)->fBase.fPageOutline)
#define TSMILParser_WritePreContentString(self, off, len) (TPageOutline_WritePreContentString(TSMILParser_PageOutline(self), (off), (len)))
#define TSMILParser_LockItem(self, pix) (TPageOutline_LockItem(TSMILParser_PageOutline(self), (pix)))
#define TSMILParser_UnlockItem(self, pix) (TPageOutline_UnlockItem(TSMILParser_PageOutline(self), (pix)))
#define TSMILParser_LocateItem(self, pix) (TPageOutline_LocateItem(TSMILParser_PageOutline(self), (pix)))
#define TSMILParser_UnlocateItem(self, pix) (TPageOutline_UnlocateItem(TSMILParser_PageOutline(self), (pix)))

#define TSMILParser_ParentItem(self, pix) (TPageOutline_ParentItem(TSMILParser_PageOutline(self), (pix)))
#define TSMILParser_SetReadable(self, pix, dir) TPageOutline_SetReadable(TSMILParser_PageOutline(self), (pix), dir)
#define TSMILParser_NewOutlineAttributes(self) TPageOutline_NewOutlineAttributes(TSMILParser_PageOutline(self))
#define TSMILParser_NewAndHandleSAXParseException(self, type, id) TXMLReader_NewAndHandleSAXParseException(&(self)->fXMLReader.fBase, (type), (id))
#define TSMILParser_NormalizeTextChildren(self, elem) TPageOutline_NormalizeTextChildren(TSMILParser_PageOutline(self), (elem))
#define TSMILParser_AppendText(self, elem, s, len, mode) TPageOutline_AppendText(TSMILParser_PageOutline(self), (elem), (s), (len), (mode), -1)

#define TSMILElementInfo_IsSupported(eleminfo) ((eleminfo)->fIsSupported)

/* prototype */
slim_bool TSMILParser_Initialize( TContentParser *base, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline );
static slim_bool TSMILParser_InitReader(TSMILParser *self);


/* outline */
TSMILElementInfo *
TOutlineNameID_ToSMILElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_SMIL);
	}
	return (TSMILElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

TSMILElementInfo *
TOutlineItem_GetSMILElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if(!TOutlineItem_IsSMILElement(item))
		return SLIM_TOKEN_SMILEL_UNKNOWN;
	return TOutlineNameID_ToSMILElementInfoX(&item->uElement.fNameID, out_name);
}

TSMILAttrInfo *
TOutlineNameID_ToSMILAttrInfo(TOutlineNameID *self)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_SMIL);
	}
	if (info->fxxMLID == SLIM_xxML_SMIL) {
		return (TSMILAttrInfo *)(*info->fGetAttrInfoProc)(self->fxxMLInfo, &self->fNameItem, slim_nil);
	} else {
		return SLIM_TOKEN_SMILAT_UNKNOWN;
	}
}

slim_short
TOutline_SMIL_TKID(TOutlineItem *in_item)
{
	TSMILElementInfo *info;
	info = TOutlineItem_GetSMILElementInfo(in_item);
	return info->fBase.fID;
}

slim_pix
TPageOutline_NewSMILElement(TPageOutline *self, TSMILElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset)
{
	TOutlineNameID nameid;
	TxxMLInfo *info;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_SMIL);
	TOutlineNameID_TK_Init(&nameid, info, &in_info->fBase);
	return TPageOutline_NewElement(self, &nameid, in_attr_pix, in_offset);
}

/* SMILParser */
static slim_int
TSMILParser_PrepareElementAttr(TSMILParser *self, TOutlineNameID *in_elem_nameid, TXMLAttributes *in_attr,
							   slim_pix *out_pix, slim_int *out_flag)
{
	slim_pix attr_pix = slim_pix_nil;
	slim_int elem_tkid, i, len, kind, dummy;
	slim_int flag = SLIM_FLAG_NONE;
	slim_int result = SLIM_TKHNDL_E_OK;
	slim_char *s;
	slim_split_ss ss;
	TSMILAttrInfo *attrinfo;
	TOutlineAttributes *smilattr;
	TxxMLSchema *schema;
	TxxMLInfo *info;
	TFixedString uri;
	TOutlineNameID attr_nameid;

	SLIM_PTR_UNINITIALIZE(info);

	attr_pix = TSMILParser_NewOutlineAttributes(self);
	if (attr_pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;

	SLIM_ASSERT(!TOutlineNameID_DoesUseFS(in_elem_nameid));
	SLIM_ASSERT(TOutlineNameID_xxMLID(in_elem_nameid) == SLIM_xxML_SMIL);
	elem_tkid = in_elem_nameid->fNameItem.u.TK->fID;

	smilattr = TSMILParser_LockItem(self, attr_pix);
	TXMLAttributes_StartRead(in_attr);
	for (i = 0; i < TXMLAttributes_GetLength(in_attr); i++) {
		uri = TXMLAttributes_GetURI(in_attr, i);
		schema = slim_nil;
		if (uri != slim_nil) {
			len = TFixedString_Length(uri);
			if (len > 0) {
				s = TFixedString_Locate(uri);
				schema = TContentParser_FindSchemaByNameSpace(&self->fBase, s, len);
				TFixedString_Unlocate(uri);
			}
		}

		if (schema != slim_nil) {
			if (self->fBase.fClass->fSelectDefaultSchema) {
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

		TXMLAttributes_GetLocalName(in_attr, i, &ss.s, &ss.len);
		attrinfo = (TSMILAttrInfo *)TxxMLSchema_FindAttrByIDSS(schema, elem_tkid, ss.s, ss.len);
		if (attrinfo == slim_nil) {
			/* ignore unknown attributes */
			continue;
		}
		TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len);

		TOutlineNameID_TK_Init(&attr_nameid, info, &attrinfo->fBase);
		kind = TOutlineNameID_CheckSpecialAttr(in_elem_nameid, &attr_nameid, &dummy);
		if (!TOutlineAttributes_AppendItem(smilattr, self->fBase.fPageOutline, &attr_nameid, ss.s, ss.len, kind)) {
			result = SLIM_TKHNDL_E_NOMEM;
			break;
		}
		flag |= kind;
	}
	TXMLAttributes_EndRead(in_attr);
	TSMILParser_UnlockItem(self, attr_pix);

	if (out_pix != slim_nil)
		*out_pix = attr_pix;
	if (out_flag != slim_nil)
		*out_flag = flag;
	return result;
}

/* for page maker */
slim_bool
TSMILParser_FindAttrIDSS(TSMILParser *self, slim_short in_elem_id, slim_char *in_s, slim_int in_len, slim_short *out_result)
{
	TSMILAttrInfo *attrinfo;
	attrinfo = TSMILParser_FindAttrInfoByIDSS(self, in_elem_id, in_s, in_len);
	if(!attrinfo)
		return slim_false;
	*out_result =  attrinfo->fBase.fID;
	return slim_true;
}

/*
 * SAX event handler
 */

static slim_int
TSMILParser_HandleEndDocument(TXMLContentHandler *in_self)
{
	TSMILParser *self = (TSMILParser *)in_self->fUserData;

	self->fFlag |= SLIM_SMIL_PARSER_FLAG_DONE;
	return SLIM_TKHNDL_E_OK;
}

static slim_bool
TSMILParser_WriteOpenElement(TSMILParser *self, TOutlineNameID *in_elem_nameid, slim_pix in_attr_pix, slim_int in_offset)
{
	slim_pix pix;
	pix = TPageOutline_AppendElement(self->fBase.fPageOutline,
		self->fContext.fCurrentElement, in_elem_nameid, in_attr_pix, in_offset);
	if (pix == slim_pix_nil)
		return slim_false;
	self->fContext.fCurrentElement = pix;
	return slim_true;
}

TSMILElementInfo *
TPageOutline_SMILElementInfo(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TSMILElementInfo *info;
	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetSMILElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	return info;
}

/* ugh! similar to TSMILBox_IsMedia */
static slim_bool
TSMILElementInfo_IsMedia(TSMILElementInfo *self)
{
	switch(self->fBase.fID){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_ref:
	case SLIM_TKID_SMILEL_audio:
		return slim_true;
		break;
	default:
		return slim_false;
		break;
	}
}
			


static slim_bool
TSMILParser_IsValidElement(TSMILParser *self, TSMILElementInfo *in_elem_info, slim_pix in_attr_pix)
{
	TPageOutline *outline = self->fBase.fPageOutline;
	TSMILElementInfo *current = TPageOutline_SMILElementInfo(self->fBase.fPageOutline, self->fContext.fCurrentElement);
	slim_offlen offlen;
	slim_pix parent_pix;
	TOutlineItem *parent;
	slim_int parent_id;

	/* check attributes */
	switch(in_elem_info->fBase.fID){
	case SLIM_TKID_SMILEL_animate:
	case SLIM_TKID_SMILEL_animateColor:
		if(current && TSMILElementInfo_IsMedia(current)
		   && TPageOutline_FindSMILAttributeByTKID(outline, in_attr_pix, SLIM_TKID_SMILAT_attributeName, &offlen.off, &offlen.len)
		   && TPageOutline_FindSMILAttributeByTKID(outline, in_attr_pix, SLIM_TKID_SMILAT_to, &offlen.off, &offlen.len))
			return slim_true;
		return slim_false;
		break;
	case SLIM_TKID_SMILEL_transition:
		if(!TPageOutline_FindSMILAttributeByTKID(outline, in_attr_pix, SLIM_TKID_SMILAT_type, &offlen.off, &offlen.len))
			return slim_false;
		return slim_true;
		break;
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
	case SLIM_TKID_SMILEL_video:
	case SLIM_TKID_SMILEL_audio:
	case SLIM_TKID_SMILEL_ref:
		if (!TPageOutline_FindSMILAttributeByTKID(outline, in_attr_pix, SLIM_TKID_SMILAT_src, &offlen.off, &offlen.len))
			return slim_false;
		return slim_true;
		break;
	case SLIM_TKID_SMILEL_a:
		if (!TPageOutline_FindSMILAttributeByTKID(outline, in_attr_pix, SLIM_TKID_SMILAT_href, &offlen.off, &offlen.len))
			return slim_false;
		return slim_true;
		break;
	}

	/* check element's parent */
	parent_pix = self->fContext.fCurrentElement;
	if (!parent_pix) {
		SLIM_ASSERT(in_elem_info->fBase.fID == SLIM_TKID_SMILEL_smil);
		return slim_true;
	}
	parent = TSMILParser_LocateItem(self, parent_pix);
	parent_id = TOutline_SMIL_TKID(parent);
	TSMILParser_UnlocateItem(self, parent_pix);
	switch (in_elem_info->fBase.fID) {
	case SLIM_TKID_SMILEL_head:
	case SLIM_TKID_SMILEL_body:
		if (parent_id != SLIM_TKID_SMILEL_smil)
			return slim_false;
		break;
	case SLIM_TKID_SMILEL_layout:
	case SLIM_TKID_SMILEL_meta:
	case SLIM_TKID_SMILEL_transition:
		if (parent_id != SLIM_TKID_SMILEL_head)
			return slim_false;
		break;
	case SLIM_TKID_SMILEL_region:
	case SLIM_TKID_SMILEL_root_layout:
		if (parent_id != SLIM_TKID_SMILEL_layout)
			return slim_false;
		break;
	}

	return slim_true;
}

static slim_bool
TSMILParser_CloseLayout(TSMILParser *self, slim_pix in_pix)
{
	TPageOutline *outline;
	TPageDepot *depot;
	TSMILBox_LayoutElement *box;
	slim_char *s;
	slim_int off, len, flag, mimetype, err = SLIM_E_OK;
	slim_bool is_css;

	outline = TSMILParser_PageOutline(self);
	depot = &TContentParser_BrowserPane(&self->fBase)->fPageDepot;
	box = TPageOutline_LockItem(outline, in_pix);
	if (box->fPageStyle != slim_pix_nil) {
		TPageDepot_DeletePageStyle(depot, box->fPageStyle);
	}
	box->fPageStyle = slim_pix_nil;
	if (TPageOutline_FindSMILAttributeByTKID(outline, box->fBase.fAttrPix, SLIM_TKID_SMILAT_type, &off, &len)) {
		s = TPageOutline_LocateContentString(outline, off);
		is_css = MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fMIMEInfoClass, s, len, &mimetype, slim_nil)
			&& (mimetype == SLIM_MIME_TEXT_CSS);
		TPageOutline_UnlocateContentString(outline);
		if (is_css) {
			flag = SLIM_PAGESTYLE_SRC_EMBEDDED;
			err = TPageDepot_RequestEmbeddedStyle(depot, self->fContext.fCurrentElement,
				SLIM_CSS_MT_ALL, slim_nil, flag, &box->fPageStyle);
		}
	}
	TPageOutline_UnlockItem(outline, in_pix);
	return (err != SLIM_E_NOMEM);
}

static slim_int
TSMILParser_HandleStartElement(TXMLContentHandler *in_self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	TSMILParser *self = (TSMILParser *)in_self->fUserData;
	TPageOutline *outline;
	TSMILElementInfo *eleminfo;
	TxxMLInfo *ml_info;
	TOutlineNameID nameid;
	slim_pix attr_pix = slim_pix_nil;
	slim_int offset, result, attrs_flag = SLIM_FLAG_NONE;

	eleminfo = TSMILParser_FindElementInfoBySS(self, in_localname->s, in_localname->len);

	if (self->fContext.fIgnoreDepth > 0) {
		if (eleminfo == slim_nil || !TSMILElementInfo_IsSupported(eleminfo)) {
			self->fContext.fIgnoreDepth++;
			return SLIM_TKHNDL_E_OK;
		}
		return SLIM_TKHNDL_E_OK;
	}

	SLIM_ASSERT(0 == self->fContext.fIgnoreDepth);

	if (eleminfo == slim_nil || !TSMILElementInfo_IsSupported(eleminfo)) {
		if (!slim_smil_parser_is_ignorable(in_attr)) {
			TSMILParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
			return SLIM_SAXHNDL_E_PARSE;			
		}
		self->fContext.fIgnoreDepth++;
		return SLIM_TKHNDL_E_OK;
	}

	if (eleminfo == SLIM_TOKEN_SMILEL_smil
		&& TSMILParser_NeedCheckNameSpace(self)
		&& in_namespaceURI != slim_nil && in_namespaceURI->len > 0) {
		if(!TContentParser_FindInfoByNameSpace(&self->fBase, in_namespaceURI->s, in_namespaceURI->len, slim_nil)) {
			TSMILParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("attribute"));
			return SLIM_SAXHNDL_E_PARSE;
		}
	}

	outline = TSMILParser_PageOutline(self);
	ml_info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_SMIL);
	TOutlineNameID_TK_Init(&nameid, ml_info, &eleminfo->fBase);

	if (TXMLAttributes_GetLength(in_attr) > 0) {
		result = TSMILParser_PrepareElementAttr(self, &nameid, in_attr, &attr_pix, &attrs_flag);
		if (result != SLIM_TKHNDL_E_OK) {
			if (result == SLIM_SAXHNDL_E_PARSE) {
				TSMILParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("attribute"));
			}
			TOutlineNameID_Tidy(&nameid);
			return result;
		}
	}

	if (!TSMILParser_IsValidElement(self, eleminfo, attr_pix)) {
		TSMILParser_NewAndHandleSAXParseException(self, SLIM_XMLERR_TYPE_VALIDITY, (slim_opaque)SLIM_T("element"));
		TOutlineNameID_Tidy(&nameid);
		return SLIM_SAXHNDL_E_PARSE;
	}

	offset = TContentParser_OffsetOfOutlineContent(&self->fBase, self->fToken->fWhole.s);
	if (!TSMILParser_WriteOpenElement(self, &nameid, attr_pix, offset)) {
		TOutlineNameID_Tidy(&nameid);
		return SLIM_TKHNDL_E_NOMEM;
	}

	if (attrs_flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS)) {
		if (!TPageOutline_RegisterGroupedElem(outline, &self->fBase.fCDATAFormatter, self->fContext.fCurrentElement, attrs_flag)) {
			TOutlineNameID_Tidy(&nameid);
			return SLIM_TKHNDL_E_NOMEM;
		}
	}

	TOutlineNameID_Tidy(&nameid);
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILParser_HandleEndElement(TXMLContentHandler *in_self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TSMILParser *self = (TSMILParser *)in_self->fUserData;
	TSMILElementInfo *eleminfo;

	eleminfo = TSMILParser_FindElementInfoBySS(self, in_localname->s, in_localname->len);

	if (self->fContext.fIgnoreDepth > 0) {
		if (!eleminfo || !TSMILElementInfo_IsSupported(eleminfo)) {
			self->fContext.fIgnoreDepth--;
			return SLIM_TKHNDL_E_OK;
		}
		return SLIM_TKHNDL_E_OK;
	}

	TSMILParser_NormalizeTextChildren(self, self->fContext.fCurrentElement);

	if (eleminfo && eleminfo->fBase.fID == SLIM_TKID_SMILEL_layout) {
		if (!TSMILParser_CloseLayout(self, self->fContext.fCurrentElement))
			return SLIM_TKHNDL_E_NOMEM;
	}

	self->fContext.fCurrentElement = TSMILParser_ParentItem(self, self->fContext.fCurrentElement);

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILParser_HandleCharacters(TXMLContentHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len )
{
	TSMILParser *self = (TSMILParser *)in_self->fUserData;
	slim_pix pix, parent_pix;
	TOutlineItem *parent;
	slim_bool is_par_layout;

	parent_pix = self->fContext.fCurrentElement;

	if (self->fContext.fIgnoreDepth > 0)
		return SLIM_TKHNDL_E_OK;

	parent = TSMILParser_LocateItem(self, parent_pix);
	is_par_layout = ((TOutlineItem_IsSMILElement(parent)) && (TOutline_SMIL_TKID(parent) == SLIM_TKID_SMILEL_layout));
	TSMILParser_UnlocateItem(self, parent_pix);
	if(!is_par_layout)
	  return SLIM_TKHNDL_E_OK;
		
	pix = TSMILParser_AppendText(self,
				      self->fContext.fCurrentElement,
				      in_str, in_len, SLIM_OUTLINE_TEXTFLAG_NONE);
	
	if(slim_pix_nil == pix)
		return SLIM_TKHNDL_E_OK;

	/*ugh! I don't know what I did! */
	TSMILParser_SetReadable(self, pix, SLIM_DOWN);

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILParser_HandleStartCDATA(TXMLLexicalHandler *in_self)
{
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILParser_HandleEndCDATA(TXMLLexicalHandler *in_self)
{
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILParser_HandleStartDTD(TXMLLexicalHandler *in_self, slim_split_ss *in_name,
						   slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	TSMILParser *self = (TSMILParser *)in_self->fUserData;
	slim_int err;

	err = TPageOutline_SetDocType(self->fBase.fPageOutline, in_name, in_pubid, in_sysid);
	return (err != SLIM_E_NOMEM) ? SLIM_TKHNDL_E_OK : SLIM_TKHNDL_E_NOMEM;
}

/*************************
 * TContentParser member *
 *************************/

/* ugh! must define SLIM_SMIL_PARSER_FLAG_ERROR_NOMEM, but omit and use WML's.  */
static slim_int
TSMILParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_eod, slim_int *out_consume)
{
	TSMILParser *self = (TSMILParser *)in_self;

	TReaderInput_Expand(&self->fInput.fBase, in_s, in_len, in_eod);

	switch(TXMLReader_Parse(&self->fXMLReader.fBase, &self->fInput, *in_self->fClass->fMaxStayTime)){
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		*out_consume = TReaderInput_Length(&self->fInput.fBase);
		return SLIM_E_EOF;
	case SLIM_READER_E_WOULDBLOCK:
		*out_consume = 0;
		return SLIM_E_WOULDBLOCK;
	case SLIM_READER_E_NOMEM:
		self->fFlag |= SLIM_SMIL_PARSER_FLAG_ERROR_NOMEM;
		*out_consume = -1;
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
	default:
		self->fFlag |= SLIM_SMIL_PARSER_FLAG_ERROR_PARSER;
		*out_consume = -1;
		return SLIM_E_GENERIC;
	}
}

slim_bool
TSMILParser_OpenDocument(TSMILParser *self )
{
	self->fContext.fCurrentElement = TPageOutline_OpenDocument(self->fBase.fPageOutline, SLIM_MIME_TEXT_SMIL);

	if( self->fContext.fCurrentElement == slim_pix_nil )
		return slim_false;

	TSMILParser_SetReadable(self, self->fContext.fCurrentElement, SLIM_DOWN);
	return slim_true;
}

/* you must implement error check */
static slim_int
TSMILParser_ContentRead(TContent in_content, void *in_data, slim_int *inout_len, slim_int in_offset,
						slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	TSMILParser *self = (TSMILParser *)in_arg;
	slim_int input_len, len;

	if( self->fFlag & SLIM_SMIL_PARSER_FLAG_DONE )
		return SLIM_POLL_DONE;

	if(self->fFlag & SLIM_SMIL_PARSER_FLAG_ERRORMASK)
		return SLIM_POLL_ERROR;

	input_len = *inout_len;
	*inout_len = 0;

	TContentParser_Parse((TContentParser *)self, in_data, input_len, in_data, in_charset, in_eod, &len);

	if (self->fFlag & SLIM_SMIL_PARSER_FLAG_DONE){
		TSMILParser_PageOutline(self)->fFlag |= SLIM_OUTLINE_DOCTREEPREPARED;
		if (TSMILParser_Class(self)->fReviseProc) {
			if(TSMILParser_Class(self)->fReviseProc(self) == SLIM_E_NOMEM){
				self->fFlag |= SLIM_SMIL_PARSER_FLAG_ERROR_NOMEM;
				return SLIM_POLL_ERROR;
			}
		}
		return SLIM_POLL_DONE;
	}

	return SLIM_POLL_CONTINUE;
}

static slim_bool
TSMILParser_Start( TContentParser *base, TContentParserClass *in_class,
		  TContent in_content, TNetDoc *in_netdoc,
		  TPageOutline *in_outline, slim_bool in_restart)
{
	TSMILParser *self = (TSMILParser *)base;
	if(!TSMILParser_Initialize( base, in_class, in_content,
			       in_netdoc, in_outline ))
		return slim_false;

	TContentReader_SetReadProc(&base->fContentReader.Base, TSMILParser_ContentRead, (slim_opaque)self);

	if (!TSMILParser_OpenDocument(self))
		return slim_false;

	return slim_true;
}

static TxxMLSchema *
TSMILParser_SelectDefaultSchema(TContentParser *self, slim_int in_ml_id, TxxMLSchema *in_schema)
{
	TxxMLSchema *schema;

	switch (in_ml_id) {
	case SLIM_xxML_SMIL:
	case SLIM_xxML_ANON:
		schema = TContentParser_FindSchemaBySchemaID(self, SLIM_xxMLSCHEMA_SMIL);
		break;
	default:
		schema = TContentParser_FindInfoByID(self, in_ml_id)->fDefaultSchema;
		break;
	}
	return schema;
}


static slim_int
TSMILParser_Progress( TContentParser *in_self )
{
	slim_int sleep;
	SLIM_LOG_FUNCENTER(TContentReader, Progress, &in_self->fContentReader.Base, (""));
	sleep = TContentReader_Progress(&in_self->fContentReader.Base);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	return sleep;
}


void
TSMILParser_BackByError(TSMILParser *self)
{
	slim_int n;
	TBrowserWindow *win = TContentParser_BrowserPane(&self->fBase)->fBrowserWindow;

	if( TContent_By(self->fBase.fContent) & SLIM_CONTENT_BY_HISTORYBACK){
		n = 1;
	}else if(TContent_By(self->fBase.fContent) & SLIM_CONTENT_BY_HISTORYFORW){
		n = -1;
	}else{
		TBrowserHistory_DoNotKeepCurrentEntry(&win->fHistory);
		n = -1;
	}
	TBrowserHistory_QueryBackForw(&win->fHistory, n, SLIM_BRWCMD_HISTORY_BACKFORW_BY_ERROR);
}

/*(slim_opaque in_arg, slim_int in_type,  slim_int in_rows, slim_int in_cols)*/
static slim_int
TSMILParser_HandleError(TXMLErrorHandler *in_self, TSAXParseException *in_e)
{
	TSMILParser *self = (TSMILParser *)in_self->fUserData;

	self->fFlag |= SLIM_SMIL_PARSER_FLAG_ERROR_SYNTAX;
	if (!TBrowser_PostXMLSAXError(TContentParser_Browser(&self->fBase), SLIM_XMLREADER_E_PARSE, in_e)) 
		return SLIM_TKHNDL_E_NOMEM;
	TSMILParser_BackByError(self);
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TSMILParser_HandleFatalError(TXMLErrorHandler *in_self, TSAXParseException *in_e)
{
	return TSMILParser_HandleError(in_self, in_e);
}

static void
TSMILParser_Abort( TContentParser *base)
{
}

static void
TSMILParserContext_Initialize(TSMILParserContext *self)
{
	self->fCurrentElement = slim_pix_nil;
	self->fIgnoreDepth = 0;
}


/****************
 * Class method *
 ****************/

static void
SMILParser_InitHandlerClasses(TSMILParserClass *in_class)
{
	XMLErrorHandler_Initialize(&in_class->fErrorHandlerClass);
	in_class->fErrorHandlerClass.fFatalError = TSMILParser_HandleFatalError;

	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);
	in_class->fContentHandlerClass.fEndDocument = TSMILParser_HandleEndDocument;
	in_class->fContentHandlerClass.fStartElement = TSMILParser_HandleStartElement;
	in_class->fContentHandlerClass.fEndElement = TSMILParser_HandleEndElement;
	in_class->fContentHandlerClass.fCharacters = TSMILParser_HandleCharacters;
	in_class->fContentHandlerClass.fIgnorableWhitespace = slim_nil;

	XMLLexicalHandler_Initialize(&in_class->fLexicalHandlerClass);
	in_class->fLexicalHandlerClass.fStartCDATA = TSMILParser_HandleStartCDATA;
	in_class->fLexicalHandlerClass.fEndCDATA = TSMILParser_HandleEndCDATA;
	in_class->fLexicalHandlerClass.fStartDTD = TSMILParser_HandleStartDTD;
	in_class->fLexicalHandlerClass.fEndDTD = slim_nil;
	in_class->fLexicalHandlerClass.fComment = slim_nil;
}


void
SMILParser_Initialize( TSMILParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, 
		       TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
		       TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
		       TTextXMLReaderClass *in_textxmlreader)
{
	slim_bool ok;

	ContentParser_Initialize((TContentParserClass *)in_class, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);

	ok = SMILTextParser_Initialize(&in_class->fTextParserClass, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time);
	if (!ok)
		return; /* ugh!? */

	in_class->fBase.fStartProc = TSMILParser_Start;
	in_class->fBase.fParseProc = TSMILParser_Parse;
	in_class->fBase.fProgressProc = TSMILParser_Progress;
	in_class->fBase.fAbortProc = TSMILParser_Abort;
	in_class->fBase.fTidyProc = TSMILParser_Tidy;
	in_class->fBase.fTidyForRestartProc = TSMILParser_Tidy;
	in_class->fBase.fSelectDefaultSchema = TSMILParser_SelectDefaultSchema;
	SMILParser_InitHandlerClasses(in_class);
	in_class->fXMLReaderClass = in_textxmlreader;
	in_class->fReviseProc = slim_nil;
	in_class->fTextXMLHandleTokenProc = TTextXMLReader_HandleToken;

	in_class->fCheckNameSpace = slim_false;
}

void
SMILParser_Finalize(TSMILParserClass *in_class)
{
	SMILTextParser_Finalize(&in_class->fTextParserClass);
}

void
TSMILParser_Restart(TSMILParser *self)
{
	self->fFlag = SLIM_FLAG_NONE;

	TSMILParserContext_Initialize(&self->fContext);

	TReaderInput_Seek(&self->fInput.fBase, 0, SLIM_SEEK_SET);
	TReaderInput_SetEncoding(&self->fInput.fBase, TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter));
	TXMLReader_Tidy(&self->fXMLReader.fBase);
	TSMILParser_InitReader(self);
}

/* init/tidy */
static void
TSMILParser_InitHandlers(TSMILParser *self)
{
	TSMILParserClass *myclass = (TSMILParserClass *)self->fBase.fClass;
	TXMLErrorHandler_Init(&self->fErrorHandler, &myclass->fErrorHandlerClass, (slim_opaque)self);
	TXMLContentHandler_Init(&self->fContentHandler, &myclass->fContentHandlerClass, (slim_opaque)self);
	TXMLLexicalHandler_Init(&self->fLexicalHandler, &myclass->fLexicalHandlerClass, (slim_opaque)self);
}

static slim_int
SMILParser_HandleToken(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input)
{
	TXMLReader *reader;
	TSMILParser *parser;
	TSMILParserClass *classe;
	slim_int ret;

	reader = (TXMLReader *)in_self->fUserData;
	parser = (TSMILParser *)reader->fContentHandler->fUserData;
	classe = TSMILParser_Class(parser);

	parser->fToken = in_token;
	ret = (*classe->fTextXMLHandleTokenProc)(in_self, in_token, in_input);
	parser->fToken = slim_nil;
	return ret;
}

static slim_bool
TSMILParser_InitReader(TSMILParser *self)
{
	TSMILParserClass *myclass = (TSMILParserClass *)self->fBase.fClass;

	self->fToken = slim_nil;
	if(!TTextXMLReader_Init(&self->fXMLReader, myclass->fXMLReaderClass, (slim_opaque)self))
		return slim_false;

	TXMLReader_SetContentHandler(&self->fXMLReader.fBase, &self->fContentHandler);
	TXMLReader_SetErrorHandler(&self->fXMLReader.fBase, &self->fErrorHandler);
	TXMLReader_SetProperty(&self->fXMLReader.fBase, SLIM_T("http://xml.org/sax/properties/lexical-handler"), 45, (slim_opaque)&self->fLexicalHandler);
	self->fXMLReader.fTokenizeModule.fHandleToken = SMILParser_HandleToken;
	return slim_true;
}


slim_bool
TSMILParser_Initialize( TContentParser *base, TContentParserClass *in_class,
		       TContent in_content, TNetDoc *in_netdoc,
		       TPageOutline *in_outline )
{
	TSMILParser *self = ( TSMILParser *)base;
	TURLString url;

	self->fFlag = SLIM_FLAG_NONE;
	self->fDefaultSchema = TContentParser_FindSchemaBySchemaID(base, SLIM_xxMLSCHEMA_SMIL);
	SLIM_ASSERT(self->fDefaultSchema != slim_nil);

	TSMILParserContext_Initialize(&self->fContext);
	
	TSMILParser_InitHandlers(self);

	if(!TSMILParser_InitReader(self))
		return slim_false;
	TXMLReaderInput_Initialize(&self->fInput, slim_nil, 0,
				   TI18NConverter_ConvertedCharSet(&self->fBase.fI18NConverter),
				   slim_false);
	url = TContent_URL(in_content);
	TXMLReaderInput_SetSystemID(&self->fInput, TURLString_Lock(url), TURLString_Length(url));
	TURLString_Unlock(url);
	return slim_true;
}

void
TSMILParser_Tidy( TContentParser *base )
{
	TSMILParser *self = (TSMILParser *)base;

	if (base->fFlag & SLIM_CONTPARSER_STARTED) {
		TXMLReader_Tidy(&self->fXMLReader.fBase);
		TXMLReaderInput_Finalize(&self->fInput);
	}
}


#endif /*SLIM_CONFIG_USE_SMIL*/

