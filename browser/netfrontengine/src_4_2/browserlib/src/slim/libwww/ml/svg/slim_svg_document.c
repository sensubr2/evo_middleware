/*
	slim_svg_document.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgdoc.h>
#include <slim/private/www/ml/svg/svgread.h>
#include <slim/private/www/ml/svg/svgdom.h>
#include <slim/private/www/ml/svg/svgkw.h>
#include <slim/private/www/ml/svg/svgfs.h>

#ifdef  SLIM_CONFIG_USE_SVG

SLIM_PRIVATE SLIM_ROM TToken cSlim_Token_SVGEL_UNKNOWN = {
	0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_xxMLEL_UNKNOWN, 9
};

SLIM_PRIVATE SLIM_ROM TToken cSlim_Token_SVGAT_UNKNOWN = {
	0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_xxMLAT_UNKNOWN, 9
};

/* SVGInfo */
static TxxMLElementInfo *
SVGSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLElementInfo* ret;

	ret = slim_nil;

	if(in_s) {
		ret = (TxxMLElementInfo*)SVGElementInfo_CaseFindSS(in_s, in_len_or_id);
	} else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_SVGEL_TOKENS) {
		ret = (TxxMLElementInfo *)&cSlim_Token_SVGEL[in_len_or_id];
	}

	if (!ret) { ret = (TxxMLElementInfo*)&cSlim_Token_SVGEL_UNKNOWN; }

	return ret;
}

static TxxMLAttrInfo *
SVGSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	TxxMLAttrInfo* ret;

	ret = slim_nil;

	if(in_s) {
		ret = (TxxMLAttrInfo*)SVGAttributeInfo_CaseFindSS(in_s, in_len_or_id);
	} else if (0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_SVGAT_TOKENS) {
		ret = (TxxMLAttrInfo*)&cSlim_Token_SVGAT[in_len_or_id];
	}

	if (!ret) { ret = (TxxMLAttrInfo*)&cSlim_Token_SVGAT_UNKNOWN; }

	return ret;
}

static slim_bool
SVGSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_SVG);
}


static void
TSVGSchema_Initialize(TxxMLSchema *self)
{
	TxxMLSchema_Initialize(self, SLIM_xxMLSCHEMA_SVG, SLIM_xxML_SVG,
		SVGSchema_DefaultFindElementByX, SVGSchema_DefaultFindAttrByX,
		SVGSchema_DefaultIsKnownNameSpace, slim_nil);
}

static void
TSVGSchema_Finalize(TxxMLSchema *self)
{
}

static void
SVGInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_SVGEL_ENUMS) {
		out_name->s = SVGElementInfo_GetItemName(in_token->fID);
		out_name->len = SVGElementInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<unknown-el>"), slim_strlen(SLIM_T("<unknown-el>")));
	}
}

static void
SVGInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_SVGAT_ENUMS) {
		out_name->s = SVGAttributeInfo_GetItemName(in_token->fID);
		out_name->len = SVGAttributeInfo_GetItemNameLen(in_token->fID);
	} else {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<unknown-at>"), slim_strlen(SLIM_T("<unknown-at>")));
	}
}

static slim_bool
TSVGInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SVGInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static slim_bool
TSVGInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		SVGInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

static void
TSVGInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static TToken *
TSVGInfo_GetSVGElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)SVGElementInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)&cSlim_Token_SVGEL_UNKNOWN;
	if (out_name)
		SVGInfo_GetElemTokenSS(token, out_name);
	return token;
}

static TToken *
TSVGInfo_GetSVGAttributeInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)SVGAttributeInfo_CaseFindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)&cSlim_Token_SVGAT_UNKNOWN;
	if (out_name)
		SVGInfo_GetAttrTokenSS(token, out_name);
	return token;
}

static slim_int
TSVGInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)SVGAttributeInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_SVG:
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
	case SLIM_TKID_SVGAT_id:
		return SLIM_MLAT_FLAG_ID;
	case SLIM_TKID_SVGAT_class:
		return SLIM_MLAT_FLAG_CLASS;
	case SLIM_TKID_SVGAT_style:
		return SLIM_MLAT_FLAG_STYLE;
	case SLIM_TKID_SVGAT_title:
		return SLIM_MLAT_FLAG_TITLE;
	default:
		break;
	}
	return SLIM_FLAG_NONE;
}

static slim_int
TSVGInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)SVGAttributeInfo_CaseFindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		switch (in_attr_info->fxxMLID) {
		case SLIM_xxML_SVG:
			attr_token = in_attr_item->u.TK;
			break;
		case SLIM_xxML_XML_SPECIAL_ATTRS:
			return slim_xml_special_attr_val_info(in_attr_item->u.TK);
		default:
			attr_token = slim_nil;
			break;
		}
	}
	if (attr_token == slim_nil || attr_token->fID < 0 || attr_token->fID >= SLIM_TKID_SVGAT_ENUMS)
		return SLIM_FLAG_NONE;
	switch (attr_token->fID) {
	case SLIM_TKID_SVGAT_lang:
	case SLIM_TKID_SVGAT_media:
	case SLIM_TKID_SVGAT_systemLanguage:
		return SLIM_MLATVAL_FLAG_CI;
	case SLIM_TKID_SVGAT_type:
		elem_token = TSVGInfo_GetSVGElementInfo(in_elem_info, in_elem_item, slim_nil);
		switch (elem_token->fID) {
		case SLIM_TKID_SVGEL_script:
		case SLIM_TKID_SVGEL_style:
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

static void
TSVGInfo_Initialize(TxxMLInfo *self, TxxMLSchema* in_default_schema)
{
	TxxMLInfo_Initialize(self, SLIM_xxML_SVG, SLIM_FLAG_NONE,
		TSVGInfo_GetSVGElementInfo, TSVGInfo_LockElement, TSVGInfo_UnlockElemAttr,
		TSVGInfo_GetSVGAttributeInfo, TSVGInfo_LockAttr, TSVGInfo_UnlockElemAttr,
		TSVGInfo_CheckSpecialAttr, TSVGInfo_AttrValInfo, in_default_schema);
}

static void
TSVGInfo_Finalize(TxxMLInfo *self)
{
}

void
TSVGMarkupInfo_Initialize(TMarkupInfo *self, TxxMLSchema* in_def_schema)
{
	TSVGInfo_Initialize(self, in_def_schema);
}

void
TSVGMarkupInfo_Finalize(TMarkupInfo* self)
{
	TSVGInfo_Finalize(self);
}

void
SVGOutlineBuilder_Readable(TPageOutline *in_outline, slim_pix *out_pix, slim_int *out_dir)
{
	TPageOutline_Readable(in_outline, out_pix, out_dir);
}

slim_bool
TSVGDocument_EndOfReadable(TSVGDocument *self, slim_pix in_pix, slim_int in_dir)
{
	slim_pix readable_pix;
	slim_int readable_dir;

	TPageOutline_Readable(TSVGDocument_Outline(self), &readable_pix, &readable_dir);
	return ((readable_pix == in_pix) && (readable_dir == in_dir));
}

/* TSVGImage */

slim_int
SVGImage_Initialize(TSVGImageClass *in_class, TWWWImageClass *in_www_image_class)
{
	in_class->fWWWImageClass = in_www_image_class;
	return SLIM_E_OK;
}

void
SVGImage_Finalize(TSVGImageClass *in_class)
{
}


slim_int
TSVGImage_Initialize(TSVGImage *self, TSVGImageClass *in_class, slim_pix in_index)
{
	slim_int err;

	self->fIndex = in_index;
	self->fWWWImage = WWWImage_New(in_class->fWWWImageClass);
	if (!self->fWWWImage) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}
	return SLIM_E_OK;

 err_exit:
	return err;
}

void
TSVGImage_Finalize(TSVGImage *self)
{
	TWWWImage_Delete(self->fWWWImage);
}

/** SVGStyleEntryList */

slim_bool
TSVGStyleEntryList_Initialize(TSVGStyleEntryList *self)
{
	slim_bool ok;

	ok = TTree_Initialize(&(self->fBase));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	self->fRoot = TTree_NewItem(&(self->fBase), 1);
	if (!self->fRoot) {
		SLIM_SVG_TRACE();
		TTree_Finalize(&(self->fBase));
		return slim_false;
	}

	return slim_true;
}

static void
SVGStyleEntryList_TidyItem(TTree *in_tree, slim_pix in_pix, slim_opaque in_arg)
{
	TSVGStyleSheetEntry *item;

	item = TTree_LockItem(in_tree, in_pix);
	if (item->fType == SLIM_SVG_STYLE_TYPE_EXTERNAL) {
		TFixedString_Delete(item->fEntity.uExternal.fURL);
		item->fEntity.uExternal.fURL = slim_nil;
		if (item->fEntity.uExternal.fSource) {
			TString_Delete(item->fEntity.uExternal.fSource);
			item->fEntity.uExternal.fSource = slim_nil;
		}
	}
	TTree_UnlockItem(in_tree, in_pix);
}

void
TSVGStyleEntryList_Finalize(TSVGStyleEntryList *self)
{
	TTree_TidyRemove(&(self->fBase), self->fRoot, SVGStyleEntryList_TidyItem, slim_nil);
	TTree_Finalize(&(self->fBase));
}

slim_pix
TSVGStyleEntryList_NewInternalItem(TSVGStyleEntryList *self, slim_offlen in_offlen)
{
	slim_pix pix;
	TSVGStyleSheetEntry *item;

	pix = TTree_NewItem(&(self->fBase), sizeof(TSVGStyleSheetEntry));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TTree_LocateItem(&(self->fBase), pix);
	item->fType = SLIM_SVG_STYLE_TYPE_INTERNAL;
	item->fState = SLIM_SVG_STYLE_STATE_READY;
	item->fEntity.uInternal.fOfflen = in_offlen; 
	TTree_UnlocateItem(&(self->fBase), pix);

	return pix;
}

slim_int
TSVGStyleEntryList_AppendInternalItem(TSVGStyleEntryList *self, slim_offlen in_offlen)
{
	slim_pix pix;

	pix = TSVGStyleEntryList_NewInternalItem(self, in_offlen);
	if (!pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TTree_ChainChildLast(&(self->fBase), self->fRoot, pix);

	return SLIM_E_OK;
}

slim_pix
TSVGStyleEntryList_NewExternalItem(TSVGStyleEntryList *self, TFixedString in_url)
{
	slim_pix pix;
	TSVGStyleSheetEntry *item;

	pix = TTree_NewItem(&(self->fBase), sizeof(TSVGStyleSheetEntry));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TTree_LockItem(&(self->fBase), pix);
	item->fType = SLIM_SVG_STYLE_TYPE_EXTERNAL;
	item->fState = SLIM_SVG_STYLE_STATE_CREATED;
	item->fEntity.uExternal.fURL = FixedString_NewFS(in_url);
	if (!item->fEntity.uExternal.fURL) {
		SLIM_SVG_TRACE();
		TTree_UnlockItem(&(self->fBase), pix);
		TTree_Remove(&(self->fBase), pix);
		return slim_pix_nil;
	}
	item->fEntity.uExternal.fSource = slim_nil;
	TTree_UnlockItem(&(self->fBase), pix);

	return pix;
}

slim_int
TSVGStyleEntryList_AppendExternalItem(TSVGStyleEntryList *self, TFixedString in_url)
{
	slim_pix pix;

	pix = TSVGStyleEntryList_NewExternalItem(self, in_url);
	if (!pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TTree_ChainChildLast(&(self->fBase), self->fRoot, pix);


	return SLIM_E_OK;
}

slim_int
TSVGStyleEntryList_RegisterExternalSource(TSVGStyleEntryList *self, TFixedString in_url, TFixedString in_base_url, slim_int in_charset, slim_char *in_src, slim_int in_src_len)
{
	slim_int i;
	slim_pix pix;
	TSVGStyleSheetEntry *item;
	TFixedString resolve_url;
	slim_char *base_url, *entry_url;

	pix = TSVGStyleEntryList_FirstItem(self);
	if (!pix) {
		return SLIM_E_NOTFOUND;
	}

	for (i = 0; i < TSVGStyleEntryList_Items(self) - 1; i++) {
		if (slim_pix_nil == pix) {
			SLIM_ASSERT(slim_false);
			return SLIM_E_GENERIC;
		}
		item = TSVGStyleEntryList_LockItem(self, pix);
		if (item->fType == SLIM_SVG_STYLE_TYPE_EXTERNAL) {

			base_url = TFixedString_Lock(in_base_url);
			entry_url = TFixedString_Lock(item->fEntity.uExternal.fURL);
			resolve_url = slim_svg_resolve_url(base_url, TFixedString_Length(in_base_url), entry_url, TFixedString_Length(item->fEntity.uExternal.fURL));
			TFixedString_Unlock(item->fEntity.uExternal.fURL);
			TFixedString_Unlock(in_base_url);

			if (TFixedString_EqualFS(resolve_url, in_url)) {
				item->fEntity.uExternal.fSource = String_NewSS(in_src, in_src_len);
				if (!item->fEntity.uExternal.fSource) {
					TSVGStyleEntryList_UnlockItem(self, pix);
					TFixedString_Delete(resolve_url);
					return SLIM_E_NOMEM;
				}
				item->fEntity.uExternal.fCharset = in_charset;
				item->fState = SLIM_SVG_STYLE_STATE_READY;
				TSVGStyleEntryList_UnlockItem(self, pix);
				TFixedString_Delete(resolve_url);
				return SLIM_E_OK;
			}
			TFixedString_Delete(resolve_url);
		}
		TSVGStyleEntryList_UnlockItem(self, pix);
		pix = TSVGStyleEntryList_NextItem(self, pix);
	}

	return SLIM_E_NOTFOUND;
}

/** TSVGSwitchInfo */
void
TSVGSwitchInfo_Initialize(TSVGSwitchInfo *self)
{
	self->fSystemLanguage = slim_nil;
}

void
TSVGSwitchInfo_Finalize(TSVGSwitchInfo *self)
{
	if (self->fSystemLanguage) {
		TString_Delete(self->fSystemLanguage);
		self->fSystemLanguage = slim_nil;
	}
}

slim_int
TSVGSwitchInfo_SetSystemLanguageSS(TSVGSwitchInfo *self, slim_char *in_s, slim_int in_len)
{
	if (self->fSystemLanguage)
		TString_Delete(self->fSystemLanguage);

	self->fSystemLanguage = String_NewSS(in_s, in_len);
	if (!self->fSystemLanguage) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
TSVGSwitchInfo_SetSystemLanguageTS(TSVGSwitchInfo *self, TString in_ts)
{
	if (self->fSystemLanguage)
		TString_Delete(self->fSystemLanguage);

	self->fSystemLanguage = in_ts;
	return SLIM_E_OK;
}

slim_int
slim_svg_handle_ignore(TSVGIgnoreCount* in_ign, slim_int in_err, slim_int in_of)
{

	if (in_ign) {

		in_ign->fOverflow += in_of;

		if (SLIM_E_INVAL == in_err) {
			in_ign->fInvalid++;
		}

	}

	/* eliminate inval */
	return in_err == SLIM_E_INVAL ? SLIM_E_OK : in_err;
}


/*
 * conversion from tkid to internal enum id
 */
slim_int
slim_svg_id_font_style(slim_int in_tkid, slim_byte* out_symbol)
{
	switch (in_tkid) {
	case SLIM_TKID_SVGKW_normal:
		*out_symbol = SLIM_FONT_STYLE_NORMAL;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_italic:
		*out_symbol = SLIM_FONT_STYLE_ITALIC;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_oblique:
		*out_symbol = SLIM_FONT_STYLE_OBLIQUE;
		return SLIM_E_OK;
	default:
		return SLIM_E_INVAL;
	}
}

slim_int
slim_svg_id_font_variant(slim_int in_tkid, slim_byte* out_symbol)
{
	switch (in_tkid) {
	case SLIM_TKID_SVGKW_normal:
		*out_symbol = SLIM_FONT_VARIANT_NORMAL;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_small_caps:
		*out_symbol =  SLIM_FONT_VARIANT_SMALLCAPS;
		return SLIM_E_OK;
	default:
		return SLIM_E_INVAL;
	}
}

slim_int
slim_svg_id_font_stretch(slim_int in_tkid, slim_byte* out_symbol)
{
	switch (in_tkid) {
	case SLIM_TKID_SVGKW_ultra_condensed:
		*out_symbol = SLIM_FONT_STRETCH_ULTRACONDENSED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_extra_condensed:
		*out_symbol = SLIM_FONT_STRETCH_EXTRACONDENSED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_condensed:
		*out_symbol = SLIM_FONT_STRETCH_CONDENSED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_semi_condensed:
		*out_symbol = SLIM_FONT_STRETCH_SEMICONDENSED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_normal:
		*out_symbol = SLIM_FONT_STRETCH_NORMAL;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_semi_expanded:
		*out_symbol = SLIM_FONT_STRETCH_SEMIEXPANDED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_expanded:
		*out_symbol = SLIM_FONT_STRETCH_EXPANDED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_extra_expanded:
		*out_symbol = SLIM_FONT_STRETCH_EXTRAEXPANDED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_ultra_expanded:
		*out_symbol = SLIM_FONT_STRETCH_ULTRAEXPANDED;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_wider:
	case SLIM_TKID_SVGKW_narrower:
		/* can not support relative specifier */
		*out_symbol = SLIM_FONT_STRETCH_NORMAL;
		return SLIM_E_OK;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
}

slim_int
slim_svg_id_font_weight(slim_int in_tkid, slim_byte* out_symbol)
{
	switch (in_tkid) {
	case SLIM_TKID_SVGKW_normal:
		*out_symbol = SLIM_FONT_WEIGHT_NORMAL;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_bold:
		*out_symbol = SLIM_FONT_WEIGHT_BOLD;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_100:
		*out_symbol = SLIM_FONT_WEIGHT_100;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_200:
		*out_symbol = SLIM_FONT_WEIGHT_200;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_lighter: /* TODO: fix me */
	case SLIM_TKID_SVGKW_300:
		*out_symbol = SLIM_FONT_WEIGHT_300;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_400:
		*out_symbol = SLIM_FONT_WEIGHT_400;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_bolder: /* TODO: fix me */
	case SLIM_TKID_SVGKW_500:
		*out_symbol = SLIM_FONT_WEIGHT_500;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_600:
		*out_symbol = SLIM_FONT_WEIGHT_600;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_700:
		*out_symbol = SLIM_FONT_WEIGHT_700;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_800:
		*out_symbol = SLIM_FONT_WEIGHT_800;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_900:
		*out_symbol = SLIM_FONT_WEIGHT_900;
		return SLIM_E_OK;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
}

/*
 * SVGBox
 */

TOutlineItem_Element*
TSVGBox_ToElementBaseX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_TEXT != TSVGBox_TypeID(in_box));
	return TSVGBox_ToElementBaseX_Direct(in_box);
}

TSVGBox_Element*
TSVGBox_ToElementX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(in_box) ||
				SLIM_OUTLINE_TYPEID_ROOT    == TSVGBox_TypeID(in_box));
	return TSVGBox_ToElementX_Direct(in_box);
}

TSVGBox_Root*
TSVGBox_ToRootX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ROOT == TSVGBox_TypeID(in_box));
	return TSVGBox_ToRootX_Direct(in_box);
}

TSVGBox_Container*
TSVGBox_ToContainerX_Checked(TSVGBox* in_box)
{
	switch (TSVGBox_TypeID(in_box)) {
	case SLIM_OUTLINE_TYPEID_ROOT:
		return TSVGBox_ToContainerX_Direct(in_box);
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		SLIM_ASSERT(TSVGBox_IsTransformable(in_box));
		return TSVGBox_ToContainerX_Direct(in_box);
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
}

TSVGBox_Shape*
TSVGBox_ToShapeX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(in_box));
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == TSVGBox_BoxType(in_box));
	return TSVGBox_ToShapeX_Direct(in_box);
}

TSVGBox_Text*
TSVGBox_ToTextX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(in_box));
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_TEXT == TSVGBox_BoxType(in_box));
	return TSVGBox_ToTextX_Direct(in_box);
}

TSVGBox_Image*
TSVGBox_ToImageX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(in_box));
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_IMAGE == TSVGBox_BoxType(in_box));
	return TSVGBox_ToImageX_Direct(in_box);
}

TSVGBox_String*
TSVGBox_ToStringX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_TEXT == TSVGBox_TypeID(in_box));
	return TSVGBox_ToStringX_Direct(in_box);
}

TSVGBox_Animate*
TSVGBox_ToAnimateX_Checked(TSVGBox* in_box)
{
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(in_box));
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_ANIMATE == TSVGBox_BoxType(in_box));
	return TSVGBox_ToAnimateX_Direct(in_box);
}


slim_bool
TSVGBox_IsTransformable(TSVGBox *in_box)
{
	slim_int boxtype;

	boxtype = SVGDocument_BoxType(SLIM_OUTLINE_TYPEID_ELEMENT, &(in_box->uElement.fBase.fNameID));

	switch(boxtype){
	case SLIM_SVG_BOX_TYPE_SHAPE:
	case SLIM_SVG_BOX_TYPE_TEXT:
	case SLIM_SVG_BOX_TYPE_IMAGE:
	case SLIM_SVG_BOX_TYPE_CONTAINER:
		return slim_true;
	default:
		return slim_false;
	}
}

slim_bool
TSVGDocument_IsGraphicsElement(TSVGDocument *self, slim_pix in_bpix)
{
	slim_int elem_id;

	SLIM_ASSERT(slim_pix_nil != in_bpix);
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGDocument_BoxTypeID(self, in_bpix));

	elem_id = TSVGDocument_BoxElementID(self, in_bpix);
	switch (elem_id) {
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_star:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_image:
	case SLIM_TKID_SVGEL_use:
#if 0 /* not implemented elements */
	case SLIM_TKID_SVGEL_animation:
	case SLIM_TKID_SVGEL_textArea:
	case SLIM_TKID_SVGEL_video:
#endif
		return slim_true;
	default:
		return slim_false;
	}
}

slim_bool
TSVGDocument_IsDisplayVisible(TSVGDocument *self, slim_pix in_bpix)
{
	slim_pix pix;
	TSVGValue val;
	slim_int err;
	slim_bool given;

	SLIM_ASSERT(in_bpix);

	pix = in_bpix;
	while (SLIM_OUTLINE_TYPEID_ELEMENT == TSVGDocument_BoxTypeID(self, pix)) {
		err = TSVGDocument_BoxCurrentValue(self, pix, SLIM_TKID_SVGAT_display, &val, &given);
		if (SLIM_E_OK == err) {
			if (SLIM_TKID_SVGKW_none == val.uID) {
				return slim_false;
			}
		}
		pix = TSVGDocument_ParentItem(self, pix);
	}

	return slim_true;
}

TSVGDocument* 
TSVGBox_ImageDocument(TSVGBox* self)
{
	SLIM_ASSERT(SLIM_SVG_BOX_IMAGE_TYPE_DOCUMENT == TSVGBox_ImageType(self));
	return TSVGBox_ToImage(self)->fReference.uDocument;
}

TSVGImage*
TSVGBox_ImagePixelMap(TSVGBox* self)
{
	SLIM_ASSERT(SLIM_SVG_BOX_IMAGE_TYPE_PIXELMAP == TSVGBox_ImageType(self));
	return TSVGBox_ToImage(self)->fReference.uImage;
}


/*
 * SVGDocument
 */

slim_int
SVGDocument_BoxType(slim_int in_type, TOutlineNameID *in_nameid)
{
	slim_int name;

	name = in_nameid ? TOutlineNameID_TKID(in_nameid) : SLIM_TKID_xxMLEL_UNKNOWN;

	/*
	 * NOTICE: subclass return its type: 
	 * i.e shape return SLIM_SVG_BOX_TYPE_SHAPE, 
	 *     instead of its superclass SLIM_SVG_BOX_TYPE_CONTAINER.
	 *     use 
	 */
	switch (in_type){
	case SLIM_OUTLINE_TYPEID_ROOT:
		return SLIM_SVG_BOX_TYPE_ROOT;
	case SLIM_OUTLINE_TYPEID_TEXT:
		return SLIM_SVG_BOX_TYPE_STRING;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		switch (name) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_symbol:
		case SLIM_TKID_SVGEL_a:
			return SLIM_SVG_BOX_TYPE_CONTAINER;
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_star:
		case SLIM_TKID_SVGEL_glyph:
		case SLIM_TKID_SVGEL_missing_glyph:
			return SLIM_SVG_BOX_TYPE_SHAPE;
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_tspan:
			return SLIM_SVG_BOX_TYPE_TEXT;
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_use:
			return SLIM_SVG_BOX_TYPE_IMAGE;
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_set:
			return SLIM_SVG_BOX_TYPE_ANIMATE;
		case SLIM_TKID_SVGEL_defs:
		default:
			return SLIM_SVG_BOX_TYPE_ELEMENT;
		}
	default:
		SLIM_ASSERT(slim_false);
		return -1;
	}

}

slim_int
TSVGDocument_BoxTypeID(TSVGDocument *self, slim_pix in_bpix)
{
	TSVGBox *box;
	slim_int type;

	box = TSVGDocument_LocateBox(self, in_bpix);
	type = TSVGBox_TypeID(box);
	TSVGDocument_UnlocateBox(self, in_bpix);
	return type;
}

slim_int
TSVGDocument_BoxElementID(TSVGDocument *self, slim_pix in_bpix)
{
	TSVGBox *box;
	slim_int type;

	box = TSVGDocument_LocateBox(self, in_bpix);
	type = TSVGBox_ElementID(box);
	TSVGDocument_UnlocateBox(self, in_bpix);
	return type;
}

slim_bool
TSVGDocument_IsElemFocusable(TSVGDocument *self, slim_pix in_bpix)
{
	slim_offlen offlen;
	slim_bool ok;
	TSVGKeywordInfo* info;
	slim_int elem_id;
	slim_char *s;

	SLIM_ASSERT(slim_pix_nil != in_bpix);

	ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_focusable, &offlen.off, &offlen.len);
	if (ok) {
		s = TSVGDocument_LockContentString(self, offlen.off);
		info = SVGKeywordInfo_CaseFindSS(s, offlen.len);
		TSVGDocument_UnlockContentString(self);
		if (info) {
			switch (info->fBase.fID) {
			case SLIM_TKID_SVGKW_true:
				return slim_true;
			case SLIM_TKID_SVGKW_false:
				return slim_false;
			case SLIM_TKID_SVGKW_auto:
				break;
			default:
				SLIM_SVG_TRACE();
				break;
			}
		} else {
			SLIM_SVG_TRACE();
		}
	}
	
	elem_id = TSVGDocument_BoxElementID(self, in_bpix);
	switch (elem_id) {
	case SLIM_TKID_SVGEL_a:
		return slim_true;
	case SLIM_TKID_SVGEL_text:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_editable, &offlen.off, &offlen.len);
		if (ok) {
			s = TSVGDocument_LockContentString(self, offlen.off);
			info = SVGKeywordInfo_CaseFindSS(s, offlen.len);
			TSVGDocument_UnlockContentString(self);
			if (info) {
				switch (info->fBase.fID) {
				case SLIM_TKID_SVGKW_simple:
					return slim_true;
				case SLIM_TKID_SVGKW_none:
					break;
				default:
					SLIM_SVG_TRACE();
					break;
				}
			} else {
				SLIM_SVG_TRACE();
			}
		}
		return slim_false;
	/* 
	 * ToDo: 'textArea', elements that are the target of Animation and elements the are the 'target' or 
	 * 'observer' of 'listener', is focusable false.
	 */
	default:
		return slim_false;
	}
}

slim_pix
TSVGDocument_BoxEditorElement(TSVGDocument *self, slim_pix in_bpix)
{
	slim_pix pix;
	TSVGBox *box;
	box = TSVGDocument_LockBox(self, in_bpix);
	if (TSVGBox_TypeID(box) == SLIM_OUTLINE_TYPEID_ELEMENT) {
		pix = box->uElement.fBase.fEditorElement;
	} else  {
		pix = slim_pix_nil;
	}
	TSVGDocument_UnlockBox(self, in_bpix);
	return pix;
}


void
TSVGDocument_BoxRemoveListener(TSVGDocument *self, TSVGListenerBag *in_bag, SVGListenerBag_TidyItemProc in_proc, slim_pix in_bpix, slim_opaque in_ctx)
{
	slim_pix pix_fli, pix_fl, pix_fli_next;
	TSVGBox *box;
	TSVGListenerItem *item;

	box = TSVGDocument_LockBox(self, in_bpix);
	pix_fl = box->uElement.fListener;
	box->uElement.fListener = slim_pix_nil;
	TSVGDocument_UnlockBox(self, in_bpix);
	if (slim_pix_nil == pix_fl)
		return;
	pix_fli = TSVGListenerBag_FirstItem(in_bag, pix_fl);
	while (pix_fli) {
		item = TSVGListenerBag_LockItem(in_bag, pix_fli);
		(*in_proc)(in_bag, pix_fli, item, in_ctx);
		TSVGListenerBag_UnlockItem(in_bag, pix_fli);

		pix_fli_next = TSVGListenerBag_NextItem(in_bag, pix_fli);
		TSVGListenerBag_DeleteItem(in_bag, pix_fli);
		pix_fli = pix_fli_next;
	}
	SLIM_ASSERT(pix_fl != slim_pix_nil);
	TSVGListenerBag_DeleteItem(in_bag, pix_fl);
}

static void
TSideEffect_Remove(TSideEffectClass *in_cls, TSideEffect* self)
{
	slim_pix se_pix;
	TSideEffectItem *item;

	se_pix = TSideEffect_FirstItem(in_cls, self);
	while (se_pix) {
		item = TSideEffect_LockItem(in_cls, self, se_pix);
		if (item->uBase.fType == SLIM_SVG_SEITEM_TYPE_OFFLEN) {
			if (item->uOfflen.fCurrentString) {
				TFixedString_Delete(item->uOfflen.fCurrentString);
				item->uOfflen.fCurrentString = slim_nil;
			}
		}
		TSideEffect_UnlockItem(in_cls, self, se_pix);
		TSideEffect_RemoveItem(in_cls, self, se_pix);
		se_pix = TSideEffect_FirstItem(in_cls, self);
	}
	TTree_Remove(&in_cls->fAllocator, self->fList);
}

void
TSVGDocument_BoxRemoveSideEffect(TSVGDocument *self, slim_pix in_bpix)
{
	TSVGBox *box;

	box = TSVGDocument_LockBox(self, in_bpix);
	if (TSVGBox_TypeID(box) == SLIM_OUTLINE_TYPEID_ELEMENT && TSideEffect_FirstItem(TSVGDocument_SEClass(self), &box->uElement.fSideEffect)) {
		TSideEffect_Remove(TSVGDocument_SEClass(self), &box->uElement.fSideEffect);
	}
	TSVGDocument_UnlockBox(self, in_bpix);
}


/* TSVGListener */
slim_pix
TSVGDocument_BoxListener(TSVGDocument* in_doc, slim_pix in_box)
{
	slim_pix listener;
	TSVGBox* box;

	box = TSVGDocument_LockBox(in_doc, in_box);
	SLIM_ASSERT(TSVGBox_TypeID(box) == SLIM_OUTLINE_TYPEID_ELEMENT);
	listener = TSVGBox_Listener(box);
	TSVGDocument_UnlockBox(in_doc, in_box);

	return listener;
}

void
TSVGDocument_BoxSetListener(TSVGDocument* in_doc, slim_pix in_box, slim_pix in_listener)
{
	TSVGBox* box;

	box = TSVGDocument_LockBox(in_doc, in_box);
	SLIM_ASSERT(TSVGBox_TypeID(box) == SLIM_OUTLINE_TYPEID_ELEMENT);
	TSVGBox_SetListener(box, in_listener);
	TSVGDocument_UnlockBox(in_doc, in_box);
}

slim_pix
TSVGListenerBag_AppendItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box)
{
	slim_pix pix_fl, pix_fli;

	pix_fl = TSVGDocument_BoxListener(in_doc, in_box);
	if (slim_pix_nil == pix_fl) {
		pix_fl = TSVGListenerBag_NewRoot(self);
		if (slim_pix_nil == pix_fl) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}

		TSVGDocument_BoxSetListener(in_doc, in_box, pix_fl);
	}

	SLIM_ASSERT(TSVGDocument_BoxListener(in_doc, in_box));

	pix_fli = TSVGListenerBag_NewItemBase(self);
	if (slim_pix_nil == pix_fli) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	TSVGListenerBag_Chain(self, pix_fl, pix_fli);

	return pix_fli;
}


slim_pix
TSVGListenerBag_AppendFocusItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box)
{
	slim_pix pix;
	TSVGListenerItem* listener;

	pix = TSVGListenerBag_AppendItem(self, in_doc, in_box);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	listener = TSVGListenerBag_LocateItem(self, pix);
	listener->fType = SLIM_SVG_LISTENER_TYPE_FOCUS;
	TSVGScope_Set(&(listener->fOwner), SVGDocument_Handle(in_doc), in_box);
	TSVGListenerBag_UnlocateItem(self, pix);

	return pix;
}

slim_pix
TSVGListenerBag_AppendAItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box)
{
	slim_pix pix;
	TSVGListenerItem* listener;

	pix = TSVGListenerBag_AppendItem(self, in_doc, in_box);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	listener = TSVGListenerBag_LocateItem(self, pix);
	listener->fType = SLIM_SVG_LISTENER_TYPE_A;
	TSVGScope_Set(&(listener->fOwner), SVGDocument_Handle(in_doc), in_box);
	listener->u.A.fContext = TSVGDocument_Index(in_doc);
	TSVGListenerBag_UnlocateItem(self, pix);

	return pix;
}

slim_pix
TSVGListenerBag_AppendPointerItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_bpix)
{
	slim_pix lpix;
	TSVGListenerItem* listener;

	lpix = TSVGListenerBag_AppendItem(self, in_doc, in_bpix);
	if (!lpix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	listener = TSVGListenerBag_LocateItem(self, lpix);
	listener->fType = SLIM_SVG_LISTENER_TYPE_POINTER;
	TSVGScope_Set(&(listener->fOwner), SVGDocument_Handle(in_doc), in_bpix);
	TSVGListenerBag_UnlocateItem(self, lpix);

	return lpix;
}

static slim_pix
TSVGListenerBag_FindItem(TSVGListenerBag *self, slim_pix in_listener, slim_int in_type)
{
	slim_pix pix_item;
	TSVGListenerItem *item;
	slim_bool found = slim_false;

	if (!in_listener) {
		return slim_pix_nil;
	}

	pix_item = TSVGListenerBag_FirstItem(self, in_listener);
	while (pix_item) {
		item  = TSVGListenerBag_LockItem(self, pix_item);
		found = (item->fType == in_type);
		TSVGListenerBag_UnlockItem(self, pix_item);
		if(found)
			return pix_item;
		pix_item = TSVGListenerBag_NextItem(self, pix_item);
	}
	return slim_pix_nil;
}

slim_pix
TSVGListenerBag_FindAItem(TSVGListenerBag *self, slim_pix in_listener)
{
	return TSVGListenerBag_FindItem(self, in_listener, SLIM_SVG_LISTENER_TYPE_A);
}

slim_pix
TSVGListenerBag_FindFocusItem(TSVGListenerBag *self, slim_pix in_listener)
{
	return TSVGListenerBag_FindItem(self, in_listener, SLIM_SVG_LISTENER_TYPE_FOCUS);
}

slim_pix
TSVGListenerBag_FindPointerItem(TSVGListenerBag *self, slim_pix in_listener)
{
	return TSVGListenerBag_FindItem(self, in_listener, SLIM_SVG_LISTENER_TYPE_POINTER);
}
slim_bool
TSVGListenerBag_SetupFocusItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box)
{
	slim_pix lpix;
	TSVGBox *box;

	box = TSVGDocument_LockBox(in_doc, in_box);
	lpix = TSVGListenerBag_FindFocusItem(self, TSVGBox_Listener(box));
	TSVGDocument_UnlockBox(in_doc, in_box);
	if (slim_pix_nil != lpix)
		return slim_true;
	lpix = TSVGListenerBag_AppendFocusItem(self, in_doc, in_box);
	return (slim_pix_nil != lpix);
}

slim_bool
TSVGListenerBag_SetupPointerItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_bpix)
{
	slim_pix lpix;
	TSVGBox *box;

	box = TSVGDocument_LockBox(in_doc, in_bpix);
	lpix = TSVGListenerBag_FindPointerItem(self, TSVGBox_Listener(box));
	TSVGDocument_UnlockBox(in_doc, in_bpix);
	if (slim_pix_nil != lpix) {
		return slim_true;
	}
	lpix = TSVGListenerBag_AppendPointerItem(self, in_doc, in_bpix);
	return (slim_pix_nil != lpix);
}

slim_int
PageOutline_SVG_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	slim_int box_type;

	box_type = SVGDocument_BoxType(in_outline_item_type, in_nameid);
	
	switch (box_type){
	case SLIM_SVG_BOX_TYPE_ELEMENT:
		return sizeof(TSVGBox_Element);
	case SLIM_SVG_BOX_TYPE_CONTAINER:
		return sizeof(TSVGBox_Container);
	case SLIM_SVG_BOX_TYPE_ROOT:
		return sizeof(TSVGBox_Root);
	case SLIM_SVG_BOX_TYPE_SHAPE:
		return sizeof(TSVGBox_Shape);
	case SLIM_SVG_BOX_TYPE_TEXT:
		return sizeof(TSVGBox_Text);
	case SLIM_SVG_BOX_TYPE_IMAGE:
		return sizeof(TSVGBox_Image);
	case SLIM_SVG_BOX_TYPE_STRING:
		return sizeof(TSVGBox_String);
	case SLIM_SVG_BOX_TYPE_ANIMATE:
		return sizeof(TSVGBox_Animate);
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}

}

slim_bool
TSVGDocument_BoxIsRemovable(TSVGDocument *self, slim_pix in_bpix)
{
	TSVGBox *box;
	slim_int boxtype, dir;
	TPageOutlineTraverse trav;
	slim_pix pix;
	TPageOutline *outline;

	TPageOutlineTraverse_Initialize(&trav, in_bpix, SLIM_DOWN);

	outline = TSVGDocument_Outline(self);

	for (;;) {

		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (TPageOutlineTraverse_Visited(&trav, in_bpix, SLIM_UP)) 
			return slim_true;

		if (SLIM_DOWN == dir ) {
			box = TSVGDocument_LockBox(self, in_bpix);
			boxtype = SVGDocument_BoxType(TSVGBox_TypeID(box), TSVGBox_ElementNameID(box));
			TSVGDocument_UnlockBox(self, in_bpix);
			switch(boxtype) {
			case SLIM_SVG_BOX_TYPE_CONTAINER:
			case SLIM_SVG_BOX_TYPE_SHAPE:
			case SLIM_SVG_BOX_TYPE_TEXT:
			case SLIM_SVG_BOX_TYPE_IMAGE:
			case SLIM_SVG_BOX_TYPE_STRING:
			case SLIM_SVG_BOX_TYPE_ANIMATE:
				break;
			case SLIM_SVG_BOX_TYPE_ROOT:
			case SLIM_SVG_BOX_TYPE_ELEMENT:
				return slim_false;
				break;
			default:
				SLIM_ASSERT(slim_false);
				return slim_false;
				break;
			}
		}
	}
}




#ifdef  SLIM_CONFIG_DEBUG

static void
TSVGDocument_DebugInspect(TSVGDocument* self, slim_int in_type, void* in_p0, void* in_p1)
{

	switch (in_type) {
	case SLIM_SVG_DOCUMENT_INSPECT_INIT:
		break;
	case SLIM_SVG_DOCUMENT_INSPECT_TIDY:
		break;
	case SLIM_SVG_DOCUMENT_INSPECT_SET_START:
		break;
	case SLIM_SVG_DOCUMENT_INSPECT_XML_DOCUMENT_START:
		break;
	case SLIM_SVG_DOCUMENT_INSPECT_XML_DOCUMENT_END:
	{
		TSVGDocument_Status* st;
		slim_int code_items, code_params;

		st         = &(self->fDebugStatus);
		code_items  = TLinearArray_Length(&(self->fCodeClass.fItemArray));
		code_params = TLinearArray_Length(&(self->fCodeClass.fParamArray));

		if (self->fClass->fDebugVerbose) {
			SLIM_DP(("[SVG Debug] Document Read Done. Element: %d, Container: %d, Shape: %d, Image: %d, String: %d, Aniamte: %d, CodeItem: %d, CodeParam: %d", st->fNumElement, st->fNumContainer, st->fNumShape, st->fNumShape, st->fNumString, st->fNumAnimate, code_items, code_params));
		}
		break;
	}
	case SLIM_SVG_DOCUMENT_INSPECT_XML_ELEMENT_START:
	{
		TSVGBox* box;
		TOutlineNameID* nameid;
		slim_int box_type;

		box = (TSVGBox*)in_p0;

		if (SLIM_OUTLINE_TYPEID_ELEMENT == box->uObject.fType->fID) {
			nameid = &(box->uElement.fBase.fNameID);
		} else {
			nameid = slim_nil;
		}

		box_type = SVGDocument_BoxType(box->uObject.fType->fID, nameid);
		switch (box_type) {
		case SLIM_SVG_BOX_TYPE_ROOT:
			break;
		case SLIM_SVG_BOX_TYPE_ELEMENT:
			self->fDebugStatus.fNumElement++;
			break;
		case SLIM_SVG_BOX_TYPE_CONTAINER:
			self->fDebugStatus.fNumContainer++;
			break;
		case SLIM_SVG_BOX_TYPE_SHAPE:
			self->fDebugStatus.fNumShape++;
			break;
		case SLIM_SVG_BOX_TYPE_TEXT:
			self->fDebugStatus.fNumText++;
			break;
		case SLIM_SVG_BOX_TYPE_IMAGE:
			self->fDebugStatus.fNumImage++;
			break;
		case SLIM_SVG_BOX_TYPE_STRING:
			self->fDebugStatus.fNumString++;
			break;
		case SLIM_SVG_BOX_TYPE_ANIMATE:
			self->fDebugStatus.fNumAnimate++;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

		break;
	}
	case SLIM_SVG_DOCUMENT_INSPECT_XML_CHARACTER:
		break;
	default:
		break;
	}

	if (self->fClass->fDebugInspectProc) {
		(self->fClass->fDebugInspectProc)(self, in_type, in_p0, in_p1);
	}

}

static void
TSVGDocument_DebugStatus_Clear(TSVGDocument_Status* self)
{
	slim_memset(self, 0, sizeof(TSVGDocument_Status));
}

#else /*SLIM_CONFIG_DEBUG*/
#define TSVGDocument_DebugInspect(self, type, p0, p1) ((void*)0)
#define TSVGDocument_DebugStatus_Clear(self) ((void*)0)
#endif/*SLIM_CONFIG_DEBUG*/

slim_svg_document
SVGDocument_Handle(TSVGDocument* in_doc)
{
	return (slim_svg_document)in_doc;
}

TSVGDocument*
SVGDocument_Entity(slim_svg_document in_handle)
{
	return (TSVGDocument*)in_handle;
}

void
TSVGScope_Set(TSVGScope* self, slim_svg_document in_doc, slim_pix in_box)
{
	self->fDocument = in_doc;
	self->fBox = in_box;
}

void
SVGDocument_Initialize(TSVGDocumentClass* in_cls, TPageOutlineClass* in_outline_cls)
{
	in_cls->fOutlineClass = in_outline_cls;
	TSVGSchema_Initialize(&(in_cls->fDefaultSchema));
	TSVGMarkupInfo_Initialize(&(in_cls->fMarkupInfo), &(in_cls->fDefaultSchema));
	TSVGSwitchInfo_Initialize(&(in_cls->fSwitchInfo));
#ifdef  SLIM_CONFIG_DEBUG
	in_cls->fDebugVerbose     = slim_true;
	in_cls->fDebugInspectProc = slim_nil;
#endif/*SLIM_CONFIG_DEBUG*/
}

void
SVGDocument_SetPref(TSVGDocumentClass* in_cls, TSVGPrefSet* in_pref)
{
	TString syslang;

	syslang = TSVGPrefSet_SystemLanguage(in_pref);
	TSVGSwitchInfo_SetSystemLanguageTS(&(in_cls->fSwitchInfo), syslang);

#ifdef  SLIM_CONFIG_DEBUG
	in_cls->fDebugVerbose     = in_pref->fPref.fDebugVerbose;
#endif/*SLIM_CONFIG_DEBUG*/
}

void
SVGDocument_Finalize(TSVGDocumentClass* in_cls)
{
	TSVGSwitchInfo_Finalize(&(in_cls->fSwitchInfo));
	TSVGMarkupInfo_Finalize(&(in_cls->fMarkupInfo));
	TSVGSchema_Finalize(&(in_cls->fDefaultSchema));
}

slim_bool
SVGDocument_IsFeatureSupported(TSVGDocumentClass* in_cls, slim_char *in_s, slim_int in_len)
{
	TSVGFeatureStrInfo *feature;
	feature = SVGFeatureStrInfo_CaseFindSS(in_s, in_len);
	if (!feature)
		return slim_false;
	return feature->fIsSupported;
}

slim_bool
SVGDocument_IsExtensionSupported(TSVGDocumentClass* in_cls, slim_char *in_s, slim_int in_len)
{
	return slim_false;
}

slim_bool
TSVGDocument_IsLanguageSupported(TSVGDocument* self, slim_char *in_s, slim_int in_len)
{
	slim_char *lang;
	slim_int len;
	slim_split_ss ss[2];
	slim_bool split;
	TSVGSwitchInfo *switch_info;

	switch_info = self->fSwitchInfo;
	if (!switch_info || !TSVGSwitchInfo_SystemLanguage(switch_info)) {
		switch_info = &(self->fClass->fSwitchInfo);
		if(!switch_info || !TSVGSwitchInfo_SystemLanguage(switch_info)) {
			return slim_false;
		}
	}

	lang = TString_Lock(TSVGSwitchInfo_SystemLanguage(switch_info));
	len = TString_Length(TSVGSwitchInfo_SystemLanguage(switch_info));

	SLIM_SPLIT_SS_SET(ss[0], lang, len);
	split = slim_true;
	while (split) {
		split = slim_splboth_char(ss, SLIM_C(','));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (slim_ss_iprefix_ss(in_s, in_len, ss[1].s, ss[1].len)) {
			TString_Unlock(TSVGSwitchInfo_SystemLanguage(switch_info));
			return slim_true;
		}
	}
	TString_Unlock(TSVGSwitchInfo_SystemLanguage(switch_info));

	return slim_false;
}

slim_bool
TSVGDocument_Initialize(TSVGDocumentClass* in_cls, TSVGDocument* self, slim_pix in_idx, TSVGSwitchInfo *in_switch)
{
	slim_bool ret;

	TSVGDocument_DebugStatus_Clear(&(self->fDebugStatus));

	self->fScript = slim_nil;
	self->fClass = in_cls;
	self->fIndex = in_idx;
	self->fStarted = slim_false;
	self->fStart   = 0;
	self->fDiffTime = 0;
	TPageOutline_Initialize(&(self->fPageOutline), in_cls->fOutlineClass);
	ret = TPageOutline_Start(&(self->fPageOutline), PageOutline_SVG_ItemSize);
	if (!ret) {
		SLIM_SVG_TRACE();
		TPageOutline_Finalize(&(self->fPageOutline));
		return slim_false;
	}

	TPageOutline_SetReadable(&self->fPageOutline, TPageOutline_Root(&self->fPageOutline), SLIM_DOWN);

	ret = FXPCode_Initialize(&(self->fCodeClass));
	if (!ret) {
		SLIM_SVG_TRACE();
		TPageOutline_Tidy(&(self->fPageOutline));
		TPageOutline_Finalize(&(self->fPageOutline));
		return slim_false;
	}

	ret = TSMILTimingManager_Initialize(&(self->fTiming), TSVGDocument_ContentString(self));
	if (!ret) {
		SLIM_SVG_TRACE();
		FXPCode_Finalize(&(self->fCodeClass));
		TPageOutline_Tidy(&(self->fPageOutline));
		TPageOutline_Finalize(&(self->fPageOutline));
		return slim_false;
	}

	ret = SideEffect_Initialize(&(self->fSEClass));
	if (!ret) {
		SLIM_SVG_TRACE();
		TSMILTimingManager_Finalize(&(self->fTiming));
		FXPCode_Finalize(&(self->fCodeClass));
		TPageOutline_Tidy(&(self->fPageOutline));
		TPageOutline_Finalize(&(self->fPageOutline));
		return slim_false;
	}

	TRectInfo_Clear(&self->fGivenRect);
	TFXPQuantity_SetInt(&self->fGivenRect.fX, 0, SLIM_FXP_Q_UNIT_NONE);
	TFXPQuantity_SetInt(&self->fGivenRect.fY, 0, SLIM_FXP_Q_UNIT_NONE);
	TPreserveAspectRatio_Clear(&self->fGivenPAR);

	self->fZoomAndPan = SLIM_SVG_ZOOMANDPAN_UNKNOWN;
	self->fError = slim_false;

	ret = TSVGStyleEntryList_Initialize(&(self->fStyleEntryList));
	if (!ret) {
		SLIM_SVG_TRACE();
		SideEffect_Finalize(&(self->fSEClass));
		TSMILTimingManager_Finalize(&(self->fTiming));
		FXPCode_Finalize(&(self->fCodeClass));
		TPageOutline_Tidy(&(self->fPageOutline));
		TPageOutline_Finalize(&(self->fPageOutline));
		return slim_false;
	}

	self->fSwitchInfo = in_switch;

#ifdef SLIM_CONFIG_SVG_USE_CSS
	ret = TSVGCSSParser_Initialize(&(self->fCSSParser), self);
	if (!ret) {
		SLIM_SVG_TRACE();
		TSVGStyleEntryList_Finalize(&(self->fStyleEntryList));
		SideEffect_Finalize(&(self->fSEClass));
		TSMILTimingManager_Finalize(&(self->fTiming));
		FXPCode_Finalize(&(self->fCodeClass));
		TPageOutline_Tidy(&(self->fPageOutline));
		TPageOutline_Finalize(&(self->fPageOutline));
		return slim_false;
	}
#endif

	TSVGDocument_DebugInspect(self, SLIM_SVG_DOCUMENT_INSPECT_INIT, slim_nil, slim_nil);

	return slim_true;
}

void
TSVGDocument_Finalize(TSVGDocument* self)
{

	TSVGDocument_DebugInspect(self, SLIM_SVG_DOCUMENT_INSPECT_TIDY, slim_nil, slim_nil);

	if (self->fScript) {
		TSVGScript_Delete(SVGScript_Entity(self->fScript));
		self->fScript = slim_nil; /* for safe */
	}

#ifdef SLIM_CONFIG_SVG_USE_CSS
	TSVGCSSParser_Finalize(&(self->fCSSParser));
#endif
	TSVGStyleEntryList_Finalize(&(self->fStyleEntryList));
	SideEffect_Finalize(&(self->fSEClass));
	TSMILTimingManager_Finalize(&(self->fTiming));
	FXPCode_Finalize(&(self->fCodeClass));
	TPageOutline_Tidy(&(self->fPageOutline));
	TPageOutline_Finalize(&(self->fPageOutline));
}

void
TSVGDocument_SetStart(TSVGDocument* self, slim_int in_tick)
{
	SLIM_ASSERT(!TSVGDocument_IsStarted(self));
	self->fStarted = slim_true;
	self->fStart   = in_tick;
}

slim_bool
TSVGDocument_ClearContext(TSVGDocument* self)
{
	/* TODO: impl
	   - dispose all animation/dom related objects,
	     with keeping OutlineTree original.
	 */
	return slim_false;
}

slim_pix
TSVGDocument_RootElement(TSVGDocument *self)
{
	slim_pix pix;
	pix = TPageOutline_Root(&self->fPageOutline);
	SLIM_ASSERT(slim_pix_nil != pix);
	pix = TPageOutline_FirstChild(&self->fPageOutline, pix);
	for (; slim_pix_nil != pix; pix = TPageOutline_NextItem(&self->fPageOutline, pix)) {
		if (SLIM_OUTLINE_TYPEID_ELEMENT == TPageOutline_ItemTypeID(&self->fPageOutline, pix))
			break;
	}
	return pix;
}

slim_bool
TSVGDocument_IsRootElement(TSVGDocument* self, slim_pix in_pix)
{
	return (TSVGDocument_RootElement(self) == in_pix);
}

slim_int
TSVGDocument_ImageSize(TSVGDocument *self, TFXPQuantity *out_width, TFXPQuantity *out_height)
{
	slim_pix pix;
	TSVGBox *box;
	TRectInfo rect;
	slim_int err;
	
	pix = TSVGDocument_RootElement(self);
	if (slim_pix_nil == pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOTFOUND;
	}

	box = TSVGDocument_LockBox(self, pix);
	err = TSVGDocument_GetAttrs_RectInfo(self, box, &rect, slim_nil);
	TSVGDocument_UnlockBox(self, pix);

	if (SLIM_E_OK != err)
		return err;
	
	if (TFXPQuantity_IsNil(&rect.fWidth))
		TFXPQuantity_SetFrac(out_width, 100, 1, SLIM_FXP_Q_UNIT_PERCENT);
	else
		*out_width = rect.fWidth;

	if (TFXPQuantity_IsNil(&rect.fHeight))
		TFXPQuantity_SetFrac(out_height, 100, 1, SLIM_FXP_Q_UNIT_PERCENT);
	else
		*out_height = rect.fHeight;

	return err;
}

slim_int
TSVGDocument_ZoomAndPan(TSVGDocument *self)
{
	if (SLIM_SVG_ZOOMANDPAN_UNKNOWN == self->fZoomAndPan) {
		slim_pix pix;
		pix = TSVGDocument_RootElement(self);
		if (slim_pix_nil != pix) {
			slim_bool ok;
			slim_int off, len;
			TSVGBox *box;
			TSVGKeywordInfo *info = slim_nil;

			box  = TSVGDocument_LockBox(self, pix);
			ok = TSVGDocument_FindAttributeByTKID(self, box, SLIM_TKID_SVGAT_zoomAndPan, &off, &len);
			TSVGDocument_UnlockBox(self, pix);

			if (ok) {
				slim_char *s;
				s = TSVGDocument_LockContentString(self, off);
				info = SVGKeywordInfo_CaseFindSS(s, len);
				TSVGDocument_UnlockContentString(self);
			}
			self->fZoomAndPan = (info && SLIM_TKID_SVGKW_disable == info->fBase.fID) ? SLIM_SVG_ZOOMANDPAN_DISABLE : SLIM_SVG_ZOOMANDPAN_MAGNIFY;
		}
	}

	return self->fZoomAndPan;
}

void
TSVGDocument_SetZoomAndPan(TSVGDocument *self, slim_int in_val)
{
	self->fZoomAndPan = in_val;
}

/*
 * builder/cookie subclass
 */

slim_bool
SVGDocument_TestRequiredFeatures(TSVGDocumentClass* in_cls, slim_char *in_s, slim_int in_len)
{
	slim_bool cond = slim_false;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim(ss, SLIM_T(" \n\r\t"))) {
		cond = slim_true;
		if (!SVGDocument_IsFeatureSupported(in_cls, ss[1].s, ss[1].len))
			return slim_false;
	}
	return cond;
}

slim_bool
SVGDocument_TestRequiredExtensions(TSVGDocumentClass* in_cls, slim_char *in_s, slim_int in_len)
{
	slim_bool cond = slim_false;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim(ss, SLIM_T(" \n\r\t"))) {
		cond = slim_true;
		if (!SVGDocument_IsExtensionSupported(in_cls, ss[1].s, ss[1].len))
			return slim_false;
	}
	return cond;
}

slim_bool
TSVGDocument_TestSystemLanguage(TSVGDocument* self, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim(ss, SLIM_T(", \n\r\t"))) {
		if (TSVGDocument_IsLanguageSupported(self, ss[1].s, ss[1].len))
			return slim_true;
	}
	return slim_false;
}

static slim_int
TSVGDocument_BuildConditions(TSVGDocument* self, TSVGBox_Element* in_box)
{
	slim_bool ok, cond;
	slim_int off, len;
	slim_char *s;

	cond = slim_true;

	ok = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box,
										  SLIM_TKID_SVGAT_requiredFeatures, &off, &len);
	if (ok) {
		s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
		cond = SVGDocument_TestRequiredFeatures(self->fClass, s, len);
		TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	}
	if (!cond)
		goto finish;

	ok = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box, SLIM_TKID_SVGAT_requiredExtensions, &off, &len);
	if (ok) {
		s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
		cond = SVGDocument_TestRequiredExtensions(self->fClass, s, len);
		TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	}
	if (!cond)
		goto finish;

	ok = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box,
										  SLIM_TKID_SVGAT_systemLanguage, &off, &len);
	if (ok) {
		s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
		cond = TSVGDocument_TestSystemLanguage(self, s, len);
		TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	}

 finish:
	in_box->fCondition = cond;
	return SLIM_E_OK;
}

static slim_int
TSVGDocument_BuildTransform(TSVGDocument* self, TSVGBox_Container* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int   off, len;
	slim_bool  ok;	
	slim_int   err;
	slim_char* s;
	TFXPCodeBuilder builder;
	slim_int overflow;

	ok = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box, SLIM_TKID_SVGAT_transform, &off, &len);
	if (!ok) {
		TFXPCode_SetEmpty(&(in_box->fTransform));
		return SLIM_E_OK;
	}

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fTransform));
	s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
	err = slim_svg_read_transform(s, len, &builder, &overflow);
	if (inout_ignore)
		inout_ignore->fOverflow += overflow;
	if (SLIM_E_INVAL == err) {
		err = SLIM_E_OK;
		if (inout_ignore)
			inout_ignore->fInvalid ++;
	}
	TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_BuildPath_Path(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int   off, len;
	slim_bool  found;	
	slim_int   err;
	slim_char* s;
	TFXPCodeBuilder builder;
	slim_int overflow;

	found = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box, SLIM_TKID_SVGAT_d, &off, &len);
	if (!found) { return SLIM_E_OK; }

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
	err = slim_svg_read_path(s, len, &builder, &overflow);
	if (inout_ignore)
		inout_ignore->fOverflow += overflow;
	if (SLIM_E_INVAL == err) {
		err = SLIM_E_OK;
		if (inout_ignore)
			inout_ignore->fInvalid ++;
	}
	TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_BuildPath_Polygon(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int   off, len;
	slim_bool  found;	
	slim_int   err;
	slim_char* s;
	TFXPCodeBuilder builder;
	slim_int overflow;

	found = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box,
											 SLIM_TKID_SVGAT_points, &off, &len);
	if (!found)
		return SLIM_E_INVAL;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
	err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_M, 0);
	if (err == SLIM_E_OK) {
		err = slim_svg_read_points(s, len, &builder, &overflow);
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (err == SLIM_E_OK) {
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_Z, 0);
		} else if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
	}
	TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	TFXPCodeBuilder_Finalize(&builder);
	return err;
}

static slim_int
TSVGDocument_BuildPath_Polyline(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int   off, len;
	slim_bool  found;	
	slim_int   err;
	slim_char* s;
	TFXPCodeBuilder builder;
	slim_int overflow;

	found = TSVGDocument_FindAttributeByTKID(self, (TSVGBox*)in_box, SLIM_TKID_SVGAT_points, &off, &len);
	if (!found)
		return SLIM_E_INVAL;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	s = TPageOutline_LockContentString(TSVGDocument_Outline(self), off);
	err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_M, 0);
	if (err == SLIM_E_OK) {
		err = slim_svg_read_points(s, len, &builder, &overflow);
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
	} else if (SLIM_E_INVAL == err) {
		err = SLIM_E_OK;
		if (inout_ignore)
			inout_ignore->fInvalid ++;
	}
	TPageOutline_UnlockContentString(TSVGDocument_Outline(self));
	TFXPCodeBuilder_Finalize(&builder);
	return err;
}


slim_int
TSVGDocument_GetAttrs_Line(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Line *out_line, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	
	TFXPQuantity x1, y1, x2, y2;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	TFXPQuantity_SetNil(&x1);
	TFXPQuantity_SetNil(&y1);
	TFXPQuantity_SetNil(&x2);
	TFXPQuantity_SetNil(&y2);
	
	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->fBase.fAttrPix);
	
	err = SLIM_E_OK;
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_x1:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &x1, &overflow);
			break;
		case SLIM_TKID_SVGAT_y1:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &y1, &overflow);
			break;
		case SLIM_TKID_SVGAT_x2:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &x2, &overflow);
			break;
		case SLIM_TKID_SVGAT_y2:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &y2, &overflow);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}

		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) { goto finish_read; }
	}
 finish_read:
	TOutlineAttributesReader_End(&reader);

	if (SLIM_E_OK != err) {	return err; }

	TShape_Line_Set(out_line, &x1, &y1, &x2, &y2);

	return err;
}

static slim_int
SVGDocument_GetAttrs_GradCommon(TGradientInfo* in_grad, slim_int in_id, slim_char* in_s, slim_int in_len)
{
	slim_int err = SLIM_E_OK;
	TSVGKeywordInfo* info;

	switch (in_id) {
	case SLIM_TKID_SVGAT_gradientTransform:
		err = slim_svg_read_transform_tm(in_s, in_len, &(in_grad->fTransform), slim_nil);
		break;
	case SLIM_TKID_SVGAT_spreadMethod:
		info = SVGKeywordInfo_CaseFindSS(in_s, in_len);
		if (info) {
			switch (info->fBase.fID) {
			case SLIM_TKID_SVGKW_pad:
				in_grad->fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_PAD;
				err = SLIM_E_OK;
				break;
			case SLIM_TKID_SVGKW_repeat:
				in_grad->fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_REPEAT;
				err = SLIM_E_OK;
				break;
			case SLIM_TKID_SVGKW_reflect:
				in_grad->fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_REFLECT;
				err = SLIM_E_OK;
				break;
			default:
				SLIM_SVG_TRACE();
				err = SLIM_E_INVAL;
				break;
			}
		} else {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_gradientUnits:
		info = SVGKeywordInfo_CaseFindSS(in_s, in_len);
		if (info) {
			switch (info->fBase.fID) {
			case SLIM_TKID_SVGKW_userSpaceOnUse:
				in_grad->fUnitType = SLIM_SVG_UNIT_TYPE_USERSPACE;
				err = SLIM_E_OK;
				break;
			case SLIM_TKID_SVGKW_objectBoundingBox:
				in_grad->fUnitType = SLIM_SVG_UNIT_TYPE_BOUNDINGBOX;
				err = SLIM_E_OK;
				break;
			default:
				SLIM_SVG_TRACE();
				err = SLIM_E_INVAL;
				break;
			}
		} else {
			SLIM_SVG_TRACE();
			err = SLIM_E_INVAL;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	return err;
}


slim_int
TSVGDocument_GetAttrs_LGrad(TSVGDocument* self, TSVGBox_Element* in_box, TGradientInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	TOutlineAttributesReader reader;
	slim_int err = SLIM_E_OK;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	TGradientInfo_Clear(out_info, SLIM_SVG_GRADIENT_TYPE_LINEAR);
	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_gradientTransform:
		case SLIM_TKID_SVGAT_gradientUnits:
		case SLIM_TKID_SVGAT_spreadMethod:
			err = SVGDocument_GetAttrs_GradCommon(out_info, TOutlineNameID_TKID(attr_id), attr_vs, attr_vlen);
			break;
		case SLIM_TKID_SVGAT_x1:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X1]), &overflow);
			break;
		case SLIM_TKID_SVGAT_y1:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y1]), &overflow);
			break;
		case SLIM_TKID_SVGAT_x2:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X2]), &overflow);
			break;
		case SLIM_TKID_SVGAT_y2:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y2]), &overflow);
			break;
		default:
			break;
		}

		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			break;
		}

	}

	TOutlineAttributesReader_End(&reader);

	return err;
}

slim_int
TSVGDocument_GetAttrs_RGrad(TSVGDocument* self, TSVGBox_Element* in_box, TGradientInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	TOutlineAttributesReader reader;
	slim_int err;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	TGradientInfo_Clear(out_info, SLIM_SVG_GRADIENT_TYPE_RADIAL);
	err = SLIM_E_OK;

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);

		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_gradientTransform:
		case SLIM_TKID_SVGAT_gradientUnits:
		case SLIM_TKID_SVGAT_spreadMethod:
			err = SVGDocument_GetAttrs_GradCommon(out_info, TOutlineNameID_TKID(attr_id), attr_vs, attr_vlen);
			break;
		case SLIM_TKID_SVGAT_cx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CX]), &overflow);
			break;
		case SLIM_TKID_SVGAT_cy:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CY]), &overflow);
			break;
		case SLIM_TKID_SVGAT_r:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_R]), &overflow);
			break;
		case SLIM_TKID_SVGAT_fx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX]), &overflow);
			break;
		case SLIM_TKID_SVGAT_fy:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY]), &overflow);
			break;
		default:
			break;
		}

		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			break;
		}

	}

	TOutlineAttributesReader_End(&reader);

	return err;
}

slim_int
TSVGDocument_GetAttrs_Grad(TSVGDocument* self, TSVGBox_Element* in_box, TGradientInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;

	switch (TSVGBox_ElementID((TSVGBox*)in_box)) {
	case SLIM_TKID_SVGEL_linearGradient:
		err = TSVGDocument_GetAttrs_LGrad(self, in_box, out_info, inout_ignore);
		break;
	case SLIM_TKID_SVGEL_radialGradient:
		err = TSVGDocument_GetAttrs_RGrad(self, in_box, out_info, inout_ignore);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}
	
	return err;
}

slim_int
TSVGDocument_GetAttrs_FontInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	slim_fxp hox, hoy, ha, vox, voy, va;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	err = SLIM_E_OK;
	SLIM_FXP_SET_INT(hox,  0);
	SLIM_FXP_SET_INT(hoy,  0);
	SLIM_FXP_SET_INT(ha,  -1); /* set negative to mark not given */
	SLIM_FXP_SET_INT(vox,  0);
	SLIM_FXP_SET_INT(voy,  0);
	SLIM_FXP_SET_INT(va,  -1); /* set negative to mark not given */
	TSVGFontInfo_Clear(out_info);

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);

		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_horiz_origin_x:
			err = slim_svg_read_number(attr_vs, attr_vlen, &hox, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_horiz_origin_y:
			err = slim_svg_read_number(attr_vs, attr_vlen, &hoy, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_horiz_adv_x:
			err = slim_svg_read_number(attr_vs, attr_vlen, &ha, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_vert_origin_x:
			err = slim_svg_read_number(attr_vs, attr_vlen, &vox, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_vert_origin_y:
			err = slim_svg_read_number(attr_vs, attr_vlen, &voy, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_vert_adv_y:
			err = slim_svg_read_number(attr_vs, attr_vlen, &va, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}


		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) { 
			SLIM_SVG_TRACE();
			goto finish_read;
		}

	}
 finish_read:
	TOutlineAttributesReader_End(&reader);

	if (SLIM_E_OK != err) {
		return err;
	}

	/* */
	TSVGFontInfo_Set(out_info, hox, hoy, ha, vox, voy, va);

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_FontGlyphInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontGlyphInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int  err;
	slim_fxp ha, vox, voy, va;
	slim_offlen name, str;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	err = SLIM_E_OK;
	SLIM_SVG_OFFLEN_SET(name, 0, 0);
	SLIM_SVG_OFFLEN_SET(str, 0, 0);
	SLIM_FXP_SET_INT(ha,  -1); /* set negative to mark not given */ 
	SLIM_FXP_SET_INT(vox,  0);
	SLIM_FXP_SET_INT(voy,  0);
	SLIM_FXP_SET_INT(va,  -1); /* set negative to mark not given */
	TSVGFontGlyphInfo_Clear(out_info);

	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_glyph_name, &name.off, &name.len);
	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_unicode, &str.off, &str.len);

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);

		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_horiz_adv_x:
			err = slim_svg_read_number(attr_vs, attr_vlen, &ha, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_vert_origin_x:
			err = slim_svg_read_number(attr_vs, attr_vlen, &vox, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_vert_origin_y:
			err = slim_svg_read_number(attr_vs, attr_vlen, &voy, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_vert_adv_y:
			err = slim_svg_read_number(attr_vs, attr_vlen, &va, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}

		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) { 
			SLIM_SVG_TRACE();
			goto finish_read;
		}

	}
 finish_read:
	TOutlineAttributesReader_End(&reader);

	if (SLIM_E_OK != err) {
		return err;
	}

	/* */
	TSVGFontGlyphInfo_Set(out_info, &name, &str, ha, vox, voy, va);

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_FontFaceInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontFaceInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int  err;
	slim_fxp  size, adjust, units;
	slim_byte stretch, style, variant, weight;
	slim_offlen family;
	TOutlineAttributesReader reader;
	TSVGKeywordInfo* kw;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	err = SLIM_E_OK;
	SLIM_SVG_OFFLEN_SET(family, 0, 0);
	/* default values : ee http://www.w3.org/TR/SVG11/fonts.html */
	SLIM_FXP_SET_INT(size, SLIM_SVG_FONT_SIZE_DEFAULT);
	SLIM_FXP_SET_INT(adjust, 0);
	SLIM_FXP_SET_INT(units, 1000); 
	stretch = SLIM_FONT_STRETCH_NORMAL;
	style   = SLIM_FONT_STYLE_NORMAL;
	variant = SLIM_FONT_VARIANT_NORMAL;
	weight  = SLIM_FONT_WEIGHT_NORMAL;

	TSVGFontFaceInfo_Clear(out_info);

	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_font_family, &family.off, &family.len);

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);

		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_font_size:
			err = slim_svg_read_number(attr_vs, attr_vlen, &size, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_font_size_adjust:
			err = slim_svg_read_number(attr_vs, attr_vlen, &adjust, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_font_stretch:
			kw = SVGKeywordInfo_CaseFindSS(attr_vs, attr_vlen);
			if (kw) {
				err = slim_svg_id_font_stretch(kw->fBase.fID, &stretch);
			} else {
				err = SLIM_E_INVAL;
			}
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_font_style:
			kw = SVGKeywordInfo_CaseFindSS(attr_vs, attr_vlen);
			if (kw) {
				err = slim_svg_id_font_style(kw->fBase.fID, &style);
			} else {
				err = SLIM_E_INVAL;
			}
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_font_variant:
			kw = SVGKeywordInfo_CaseFindSS(attr_vs, attr_vlen);
			if (kw) {
				err = slim_svg_id_font_variant(kw->fBase.fID, &variant);
			} else {
				err = SLIM_E_INVAL;
			}
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_font_weight:
			kw = SVGKeywordInfo_CaseFindSS(attr_vs, attr_vlen);
			if (kw) {
				err = slim_svg_id_font_weight(kw->fBase.fID, &weight);
			} else {
				err = SLIM_E_INVAL;
			}
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_TKID_SVGAT_units_per_em:
			err = slim_svg_read_number(attr_vs, attr_vlen, &units, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}

		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) { 
			SLIM_SVG_TRACE();
			goto finish_read;
		}

	}
 finish_read:
	TOutlineAttributesReader_End(&reader);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TSVGFontFaceInfo_Set(out_info, &family, size, adjust, stretch, style, variant, weight, units);

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_FontKernInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontKernInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int  err;
	slim_fxp  k;
	slim_offlen u1, u2, g1, g2;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	err = SLIM_E_OK;
	SLIM_SVG_OFFLEN_SET(u1, 0, -1);
	SLIM_SVG_OFFLEN_SET(u2, 0, -1);
	SLIM_SVG_OFFLEN_SET(g1, 0, -1);
	SLIM_SVG_OFFLEN_SET(g2, 0, -1);
	SLIM_FXP_SET_INT(k, 0);
	TSVGFontKernInfo_Clear(out_info);

	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_u1, &u1.off, &u1.len);
	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_u2, &u2.off, &u2.len);
	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_g1, &g1.off, &g1.len);
	TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_g2, &g2.off, &g2.len);

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_k:
			err = slim_svg_read_number(attr_vs, attr_vlen, &k, &overflow);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}

		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
		if (SLIM_E_OK != err) { 
			SLIM_SVG_TRACE();
			goto finish_read;
		}

	}
 finish_read:
	TOutlineAttributesReader_End(&reader);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TSVGFontKernInfo_SetAttr(out_info, &u1, &u2, &g1, &g2, k);

	return SLIM_E_OK;
}



struct TSVGDocument_ApplyStopStyleSS_Arg_ {
	TColor*    fStopColor;
	slim_fxp*  fStopOpacity;
};
typedef struct TSVGDocument_ApplyStopStyleSS_Arg_ TSVGDocument_ApplyStopStyleSS_Arg;

static slim_int
SVGDocument_ReadStopProperty(slim_int in_id, slim_char* in_v, slim_int in_vlen, TColor* out_stop_color, slim_fxp* out_stop_opacity)
{
	slim_int  err;
	slim_bool ignore;
	TSVGKeywordInfo* kwd;
	slim_int of;

	err = SLIM_E_OK;
	kwd  = SVGKeywordInfo_CaseFindSS(in_v, in_vlen);

	if (kwd) {
		switch (kwd->fBase.fID) {
		case SLIM_TKID_SVGKW_inherit:
		case SLIM_TKID_SVGKW_currentColor:
			ignore = slim_true;
			break;
		default:
			ignore = slim_false;
			break;
		}
	} else {
		ignore = slim_false;
	}

	switch (in_id) {
	case SLIM_TKID_SVGAT_stop_color:
		if (ignore) {
			*(out_stop_color) = SLIM_COLOR_BLACK;
		} else {
			err = slim_svg_read_color(in_v, in_vlen, out_stop_color, 0);
		}
		break;
	case SLIM_TKID_SVGAT_stop_opacity:
		if (ignore) {
			SLIM_FXP_SET_INT(*out_stop_opacity, 1);
		} else {
			err = slim_svg_read_number(in_v, in_vlen, out_stop_opacity, &of);
		}
		break;
	default:
		break;
	}

	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}


static slim_int
SVGDocument_ApplyStopStyleSS(slim_char* in_n, slim_int in_nlen, slim_char* in_v, slim_int in_vlen, void* in_arg)
{
	TSVGAttributeInfo* attr;
	TSVGDocument_ApplyStopStyleSS_Arg* arg;
	arg  = (TSVGDocument_ApplyStopStyleSS_Arg*)in_arg;

	attr = SVGAttributeInfo_CaseFindSS(in_n, in_nlen);
	if (!attr) 
		return SLIM_E_INVAL;
	return SVGDocument_ReadStopProperty(attr->fBase.fID, in_v, in_vlen, arg->fStopColor, arg->fStopOpacity);
}

slim_int
TSVGDocument_ReadAttrs_Stop(TSVGDocument* self, TSVGBox_Element* in_box, TColor* out_color, slim_fxp_h* out_offset, slim_fxp* out_opacity, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	TOutlineAttributesReader reader;
	TSVGDocument_ApplyStopStyleSS_Arg style_arg;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	slim_bool    offs_given;
	TFXPQuantity offs_q;
	slim_fxp     offs_fxp;

	offs_given = slim_false;
	err = SLIM_E_OK;

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_stop_color:
		case SLIM_TKID_SVGAT_stop_opacity:
			err = SVGDocument_ReadStopProperty(TOutlineNameID_TKID(attr_id), attr_vs, attr_vlen, out_color, out_opacity);
			break;
		case SLIM_TKID_SVGAT_offset:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &offs_q, &overflow);
			offs_given = (SLIM_E_OK == err);
			break;
		case SLIM_TKID_SVGAT_style:
			style_arg.fStopColor   = out_color;
			style_arg.fStopOpacity = out_opacity;
			err = slim_svg_read_inline_style(attr_vs, attr_vlen, &SVGDocument_ApplyStopStyleSS, &style_arg);
			break;
		default:
			break;
		}

		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			break;
		}

	}
	TOutlineAttributesReader_End(&reader);

	if (!offs_given) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	TFXPQuantity_ResolveWithNorm(&offs_q, cSlim_fxp_one, &offs_fxp);
	SLIM_FXP_H_SET_FXP(*out_offset, offs_fxp);
	
	return err;
}

slim_int
TSVGDocument_GetAttrs_Stop(TSVGDocument* self, TSVGBox_Element* in_box, TColor* out_color, slim_fxp_h* out_offset, slim_fxp* out_opacity, TSVGIgnoreCount *inout_ignore)
{
	/* default value */
	SLIM_FXP_SET_INT(*out_opacity, 1);
	*out_color = SLIM_COLOR_BLACK;

	return TSVGDocument_ReadAttrs_Stop(self, in_box, out_color, out_offset, out_opacity, inout_ignore);
}

slim_int
TSVGDocument_NumStopElements(TSVGDocument* self, slim_pix in_grad)
{
	TPageOutline* po;
	slim_pix child;
	slim_int num;

	po    = TSVGDocument_Outline(self);
	num   = 0;
	child = TPageOutline_FirstChild(po, in_grad);

	while (child) {
		TSVGBox* box;

		box   = TPageOutline_LocateItem(po, child);
		if (SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(box) &&
			SLIM_TKID_SVGEL_stop == TSVGBox_ElementID(box)) {
			num++;
		}
		TPageOutline_UnlocateItem(po, child);

		child = TPageOutline_NextItem(po, child);
	}

	return num;
}

slim_int
TSVGDocument_StopIndex(TSVGDocument* self, slim_pix in_box_pix, slim_int* out_index)
{
	slim_int err;
	slim_pix par_box_pix;
	TSVGBox* par_box;
	slim_pix child_pix;
	TSVGBox* child_box;
	slim_int index;

	par_box_pix = TSVGDocument_ParentItem(self, in_box_pix);
	if (slim_pix_nil == par_box_pix)
		return SLIM_E_INVAL;
	par_box = TSVGDocument_LockBox(self, par_box_pix);
	SLIM_ASSERT(SLIM_TKID_SVGEL_linearGradient == TSVGBox_ElementID(par_box) || SLIM_TKID_SVGEL_radialGradient == TSVGBox_ElementID(par_box));

	err = SLIM_E_NOTFOUND;
	index = 0;
	child_pix = TSVGDocument_FirstChild(self, par_box_pix);
	while (child_pix) {
		if (child_pix == in_box_pix) {
			err = SLIM_E_OK;
			*out_index = index;
			break;
		}
		child_box = TSVGDocument_LockBox(self, child_pix);
		if (SLIM_TKID_SVGEL_stop == TSVGBox_ElementID(child_box))
			index++;
		TSVGDocument_UnlockBox(self, child_pix);
		child_pix = TSVGDocument_NextItem(self, child_pix);
	}
	TSVGDocument_UnlockBox(self, par_box_pix);

	return err;
}

static slim_int
TSVGDocument_BuildPath_Line(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	
	TFXPCodeBuilder builder;
	TShape_Line line;

	err = TSVGDocument_GetAttrs_Line(self, in_box, &line, inout_ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	err = slim_svg_build_line_path(&line, &builder);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}


slim_int
TSVGDocument_GetAttrs_Rect(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Rect* out_rect, TSVGIgnoreCount *inout_ignore)
{
	slim_int err = SLIM_E_OK;
	TFXPQuantity x, y, rx, ry, w, h;
	TOutlineAttributesReader reader;
	TPageOutline* po;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;
	
	TFXPQuantity_SetNil(&x);
	TFXPQuantity_SetNil(&y);
	TFXPQuantity_SetNil(&w);
	TFXPQuantity_SetNil(&h);
	TFXPQuantity_SetNil(&rx);
	TFXPQuantity_SetNil(&ry);

	po = TSVGDocument_Outline(self);
	TOutlineAttributesReader_Start(&reader, po, in_box->fBase.fAttrPix);

	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_x:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &x, &overflow);
			break;
		case SLIM_TKID_SVGAT_y:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &y, &overflow);
			break;
		case SLIM_TKID_SVGAT_rx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &rx, &overflow);
			break;
		case SLIM_TKID_SVGAT_ry:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &ry, &overflow);
			break;
		case SLIM_TKID_SVGAT_width:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &w, &overflow);
			break;
		case SLIM_TKID_SVGAT_height:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &h, &overflow);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	if (SLIM_E_OK != err)
		return err;

	TShape_Rect_Set(out_rect, &x, &y, &rx, &ry, &w, &h);

	return SLIM_E_OK;
}


static slim_int
TSVGDocument_BuildPath_Rect(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;

	TFXPCodeBuilder builder;
	TShape_Rect rect;

	err = TSVGDocument_GetAttrs_Rect(self, in_box, &rect, inout_ignore);
	if (SLIM_E_OK != err)
		return err;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	err = slim_svg_build_rect_path(&rect, &builder);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

slim_int
TSVGDocument_GetAttrs_Circle(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Circle* out_circle, TSVGIgnoreCount *inout_ignore)
{
	slim_int err = SLIM_E_OK;
	TFXPQuantity cx, cy, r;
	TOutlineAttributesReader reader;
	TPageOutline* po;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;
	
	TFXPQuantity_SetNil(&cx);
	TFXPQuantity_SetNil(&cy);
	TFXPQuantity_SetNil(&r);

	po = TSVGDocument_Outline(self);
	TOutlineAttributesReader_Start(&reader, po, in_box->fBase.fAttrPix);
	
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_cx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &cx, &overflow);
			break;
		case SLIM_TKID_SVGAT_cy:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &cy, &overflow);
			break;
		case SLIM_TKID_SVGAT_r:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &r, &overflow);
			break;
		default:
			break;
		}
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	TShape_Circle_Set(out_circle, &cx, &cy, &r);
	return err;
}

static slim_int
TSVGDocument_BuildPath_Circle(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int  err;

	TFXPCodeBuilder builder;
	TShape_Circle circle;

	err = TSVGDocument_GetAttrs_Circle(self, in_box, &circle, inout_ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	err = slim_svg_build_circle_path(&circle, &builder);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

slim_int
TSVGDocument_GetAttrs_Star(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Star* out_star, TSVGIgnoreCount *inout_ignore)
{
	slim_int err = SLIM_E_OK;
	TFXPQuantity cx, cy, outr,inr;
	TOutlineAttributesReader reader;
	TPageOutline* po;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;
	
	TFXPQuantity_SetNil(&cx);
	TFXPQuantity_SetNil(&cy);
	TFXPQuantity_SetNil(&outr);
	TFXPQuantity_SetNil(&inr);

	po = TSVGDocument_Outline(self);
	TOutlineAttributesReader_Start(&reader, po, in_box->fBase.fAttrPix);
	
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_cx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &cx, &overflow);
			break;
		case SLIM_TKID_SVGAT_cy:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &cy, &overflow);
			break;
		case SLIM_TKID_SVGAT_or:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &outr, &overflow);
			break;
		case SLIM_TKID_SVGAT_ir:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &inr, &overflow);
			break;
		default:
			break;
		}
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	TShape_Star_Set(out_star, &cx, &cy, &outr,&inr);
	return err;
}

static slim_int
TSVGDocument_BuildPath_Star(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int  err;

	TFXPCodeBuilder builder;
	TShape_Star star;

	err = TSVGDocument_GetAttrs_Star(self, in_box, &star, inout_ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	err = slim_svg_build_star_path(&star, &builder);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}



slim_int
TSVGDocument_GetAttrs_Ellipse(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Ellipse* out_ellipse, TSVGIgnoreCount *inout_ignore)
{
	slim_int err = SLIM_E_OK;
	TFXPQuantity cx, cy, rx, ry;
	TOutlineAttributesReader reader;
	TPageOutline* po;
	TOutlineNameID* attr_id;
	slim_char* attr_vs;
	slim_int   attr_vlen;
	slim_int overflow;

	TFXPQuantity_SetNil(&cx);
	TFXPQuantity_SetNil(&cy);
	TFXPQuantity_SetNil(&rx);
	TFXPQuantity_SetNil(&ry);

	po = TSVGDocument_Outline(self);
	TOutlineAttributesReader_Start(&reader, po, in_box->fBase.fAttrPix);

	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_cx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &cx, &overflow);
			break;
		case SLIM_TKID_SVGAT_cy:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &cy, &overflow);
			break;
		case SLIM_TKID_SVGAT_rx:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &rx, &overflow);
			break;
		case SLIM_TKID_SVGAT_ry:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &ry, &overflow);
			break;
		default:
			break;
		}
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	TShape_Ellipse_Set(out_ellipse, &cx, &cy, &rx, &ry);
	return err;
}

slim_int
TSVGDocument_GetAttrs_X_Y(TSVGDocument *self, TSVGBox *in_box, TFXPQuantity *out_x, TFXPQuantity *out_y, TSVGIgnoreCount *inout_ignore)
{
	TOutlineAttributesReader reader;
	TPageOutline *po;
	TOutlineNameID *attr_id;
	slim_char *attr_vs;
	slim_int   attr_vlen;
	TFXPQuantity x, y;
	slim_int err = SLIM_E_OK;
	slim_int overflow;

	TFXPQuantity_SetNil(&x);
	TFXPQuantity_SetNil(&y);

	po = TSVGDocument_Outline(self);
	TOutlineAttributesReader_Start(&reader, po, in_box->uElement.fBase.fAttrPix);

	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_x:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &x, &overflow);
			break;
		case SLIM_TKID_SVGAT_y:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &y, &overflow);
			break;
		default:
			break;
		}
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	*out_x = x;
	*out_y = y;

	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	return err;
}

static slim_int
TSVGDocument_BuildPath_Ellipse(TSVGDocument* self, TSVGBox_Shape* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	
	TFXPCodeBuilder builder;
	TShape_Ellipse ellipse;

	err = TSVGDocument_GetAttrs_Ellipse(self, in_box, &ellipse, inout_ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(self), &(in_box->fPath));
	err = slim_svg_build_ellipse_path(&ellipse, &builder);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_GetAttrs_Viewbox(TSVGDocument *self, TSVGBox *in_box, TFXPRect *out_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int err, attr_off, attr_len;
	slim_char *contstr;
	slim_int overflow;

	TFXPRect_SetNil(out_box);

	err = SLIM_E_OK;
	overflow = 0;
	if(TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_viewBox, &attr_off, &attr_len)){
		contstr = TSVGDocument_LockContentString(self, attr_off);
		err = slim_svg_read_view_box(contstr, attr_len, out_box, &overflow);
		TSVGDocument_UnlockContentString(self);
		err = slim_svg_handle_ignore(inout_ignore, err, overflow);
	}
	return err;
}

slim_int
TSVGDocument_ReadOriginalViewbox(TSVGDocument *self, TSVGBox *in_box, TFXPRect *out_rect, TSVGIgnoreCount *inout_ign)
{
	return TSVGDocument_GetAttrs_Viewbox(self, in_box, out_rect, inout_ign);
}

slim_int
TSVGDocument_GetAttrs_RectInfo(TSVGDocument* self, TSVGBox* in_box, TRectInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	slim_char* attr_vs;
	slim_int attr_vlen;
	TOutlineNameID* attr_id;
	TOutlineAttributesReader reader;
	slim_int overflow;

	TRectInfo_Clear(out_info);

	err = SLIM_E_OK;
	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);

	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_x:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fX), &overflow);
			break;
		case SLIM_TKID_SVGAT_y:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fY), &overflow);
			break;
		case SLIM_TKID_SVGAT_width:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fWidth), &overflow);
			break;
		case SLIM_TKID_SVGAT_height:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fHeight), &overflow);
			break;
		}

		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err) {
			break;
		}
	}

	TOutlineAttributesReader_End(&reader);

	return err;
}

slim_int
TSVGDocument_GetAttrs_ViewportInfo(TSVGDocument* self, TSVGBox* in_box, TViewportInfo* out_info, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	slim_char* attr_vs;
	slim_int attr_vlen;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;
	slim_int overflow;

	err = SLIM_E_OK;
	TViewportInfo_Clear(out_info);
	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		overflow = 0;
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_x:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fPort.fX), &overflow);
			break;
		case SLIM_TKID_SVGAT_y:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fPort.fY), &overflow);
			break;
		case SLIM_TKID_SVGAT_width:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fPort.fWidth), &overflow);
			break;
		case SLIM_TKID_SVGAT_height:
			err = slim_svg_read_quantity(attr_vs, attr_vlen, &(out_info->fPort.fHeight), &overflow);
			break;
		case SLIM_TKID_SVGAT_viewBox:
			err = slim_svg_read_view_box(attr_vs, attr_vlen, &(out_info->fViewBox), &overflow);
			break;
		case SLIM_TKID_SVGAT_preserveAspectRatio:
			err = slim_svg_read_preserve_aspect_ratio(attr_vs, attr_vlen, &(out_info->fPreserveAspectRatio));
			break;
		default:
			err = SLIM_E_OK;
			break;
		}
		if (inout_ignore)
			inout_ignore->fOverflow += overflow;
		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err)
			break;
	}
	TOutlineAttributesReader_End(&reader);

	return err;
}

void
slim_svg_set_fxprect_code(TFXPRect *in_rect, TFXPCode *out_dst, TFXPCodeClass *in_dst_cls)
{
	TFXPCodeIterator iter;
	slim_fxp* p;
	slim_int len;
	slim_bool ok;

	TFXPCodeIterator_Initialize(&iter, in_dst_cls, out_dst);
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(4 == len);
	p[0] = in_rect->fX;
	p[1] = in_rect->fY;
	p[2] = in_rect->fWidth;
	p[3] = in_rect->fHeight;
	TFXPCodeIterator_Finalize(&iter);
}

slim_int
slim_svg_build_fxprect_code(TFXPRect* in_rect, TFXPCodeBuilder* inout_builder)
{
	slim_int err;

	err = TFXPCodeBuilder_AppendItem(inout_builder, SLIM_FXP_CODE_PATH_M, 0);
	if (SLIM_E_OK == err)
		err = TFXPCodeBuilder_AppendParam(inout_builder, in_rect->fX);
	if (SLIM_E_OK == err)
		err = TFXPCodeBuilder_AppendParam(inout_builder, in_rect->fY);
	if (SLIM_E_OK == err)
		err = TFXPCodeBuilder_AppendParam(inout_builder, in_rect->fWidth);
	if (SLIM_E_OK == err)
		err = TFXPCodeBuilder_AppendParam(inout_builder, in_rect->fHeight);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

static slim_int
slim_svg_read_text_pos_param(slim_char* in_s, slim_int in_len, TFXPCodeClass* in_ccls, TFXPCode* out_code)
{
	slim_int err;
	TFXPCodeBuilder builder;
	
	err = SLIM_E_OK;
	TFXPCodeBuilder_Initialize(&builder, in_ccls, out_code);
	err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_ARRAY, 0);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	err = slim_svg_read_points(in_s, in_len, &builder, 0);

 finish:
	TFXPCodeBuilder_Finalize(&builder);
	return err;
}

static slim_int
TSVGDocument_BuildTextPosition(TSVGDocument* self, TSVGBox_Text* in_box, TSVGIgnoreCount *inout_ignore)
{
	slim_int err;
	slim_char* attr_vs;
	slim_int attr_vlen;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;
	TTextPosition* pos;

	err = SLIM_E_OK;
	pos = &(in_box->fPosition);
	TTextPosition_Clear(pos);

	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		switch (TOutlineNameID_TKID(attr_id)) {
		case SLIM_TKID_SVGAT_x:
			err = slim_svg_read_text_pos_param(attr_vs, attr_vlen, &(self->fCodeClass), &(pos->fX));
			break;
		case SLIM_TKID_SVGAT_y:
			err = slim_svg_read_text_pos_param(attr_vs, attr_vlen, &(self->fCodeClass), &(pos->fY));
			break;
		case SLIM_TKID_SVGAT_dx:
			err = slim_svg_read_text_pos_param(attr_vs, attr_vlen, &(self->fCodeClass), &(pos->fDX));
			break;
		case SLIM_TKID_SVGAT_dy:
			err = slim_svg_read_text_pos_param(attr_vs, attr_vlen, &(self->fCodeClass), &(pos->fDY));
			break;
		case SLIM_TKID_SVGAT_rotate:
			err = slim_svg_read_text_pos_param(attr_vs, attr_vlen, &(self->fCodeClass), &(pos->fRotate));
			break;
		}

		if (SLIM_E_INVAL == err) {
			err = SLIM_E_OK;
			if (inout_ignore)
				inout_ignore->fInvalid ++;
		}
		if (SLIM_E_OK != err) {
			goto finish;
		}
	}

	/*
	 * set default value. note that this is special case.
	 * building TTextPosition (including default-set) cause 
	 * TFXPCodeClass growing,
	 * and such memory allocation should be localized if possible.
	 */
	err = TTextPosition_SetDefaultIfNil(&(in_box->fPosition), TSVGDocument_CodeClass(self));
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

 finish:
	TOutlineAttributesReader_End(&reader);

	return err;
}

slim_int
TSVGDocument_GetAttrs_TextPosition(TSVGDocument* self, TSVGBox* in_box, TTextPosition* out_pos, TSVGIgnoreCount *inout_ignore)
{
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_TEXT == SVGDocument_BoxType(TSVGBox_TypeID(in_box), TSVGBox_ElementNameID(in_box)));
	*out_pos = TSVGBox_ToText(in_box)->fPosition;
	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_Target(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_offlen)
{
	slim_bool ok;

	ok = TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_target, &(out_offlen->off), &(out_offlen->len));
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_HRef(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_offlen)
{
	slim_bool ok;

	ok = TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_href, &(out_offlen->off), &(out_offlen->len));
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_Path(TSVGDocument* self, TSVGBox* in_box, TFXPCode* out_path)
{
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == SVGDocument_BoxType(TSVGBox_TypeID(in_box), TSVGBox_ElementNameID(in_box)));
	*out_path = TSVGBox_ToShape(in_box)->fPath;
	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetAttrs_SnapshotTime(TSVGDocument* self, TSVGBox* in_box, slim_int *out_sstime)
{
	slim_int err;
	slim_char* attr_vs;
	slim_int attr_vlen;
	TOutlineAttributesReader reader;
	TOutlineNameID* attr_id;

	SLIM_ASSERT(SLIM_TKID_SVGEL_svg == TSVGBox_ElementID(in_box));
	err = SLIM_E_OK;
	*out_sstime = 0;
	TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
		slim_ss_zapwhite(&attr_vs, &attr_vlen);
		if (SLIM_TKID_SVGAT_snapshotTime == TOutlineNameID_TKID(attr_id)) {
			err = slim_svg_read_time(attr_vs, attr_vlen, out_sstime);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				break;
			}
		}
	}
	TOutlineAttributesReader_End(&reader);
	return err;
}

slim_int
TSVGDocument_SetAttrs_Path(TSVGDocument* self, TSVGBox* in_box, TFXPCode in_path)
{
	SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == SVGDocument_BoxType(TSVGBox_TypeID(in_box), TSVGBox_ElementNameID(in_box)));
	TSVGBox_ToShape(in_box)->fPath = in_path;
	return SLIM_E_OK;
}

slim_pix
TSVGDocument_FindAncesterElementByTKID(TSVGDocument* self, slim_pix in_bpix, slim_int in_elid)
{
	slim_pix parent_pix, root;
	
	parent_pix = TSVGDocument_ParentItem(self, in_bpix);
	root = TSVGDocument_Root(self);
	while (root != parent_pix) {
		if (TSVGDocument_BoxElementID(self, parent_pix) == in_elid) {
			return parent_pix;
		}
		parent_pix = TSVGDocument_ParentItem(self, parent_pix);
	}

	return slim_pix_nil;
}

slim_bool
TSVGDocument_IsAncestor(TSVGDocument *self, slim_pix in_bpix, slim_pix in_may_parent)
{
	slim_pix pix;

	if(in_bpix == in_may_parent) {
		return slim_false;
	}

	pix = TSVGDocument_ParentItem(self, in_bpix);
	while (slim_pix_nil != pix) {
		if (pix == in_may_parent)
			return slim_true;
		pix = TSVGDocument_ParentItem(self, pix);
	}
	return slim_false;
}

/* CSS related */
slim_int
TSVGDocument_AppendExternalStyleSheetEntry(TSVGDocument *self, TFixedString in_url)
{
	slim_int err;

	err = TSVGStyleEntryList_AppendExternalItem(&(self->fStyleEntryList), in_url);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	
	return err;
}

slim_int
TSVGDocument_AppendInternalStyleSheetEntry(TSVGDocument *self, slim_offlen in_offlen)
{
	slim_int err;

	err = TSVGStyleEntryList_AppendInternalItem(&(self->fStyleEntryList), in_offlen);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	
	return err;
}

slim_int
TSVGDocument_RegisterExternalStyleSheetSource(TSVGDocument *self, TFixedString in_url, TFixedString in_base_url, slim_int in_charset, slim_char *in_src, slim_int in_src_len)
{
	slim_int err;

	err = TSVGStyleEntryList_RegisterExternalSource(&(self->fStyleEntryList), in_url, in_base_url, in_charset, in_src, in_src_len);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	
	return err;
}

void
TSVGDocument_LockStyleSheetSource(TSVGDocument *self, slim_pix in_pix, slim_char **out_char, slim_int *out_len)
{
	TSVGStyleSheetEntry *item;
	slim_char *str;

	item = TSVGStyleEntryList_LockItem(&self->fStyleEntryList, in_pix);
	switch (item->fType) {
	case SLIM_SVG_STYLE_TYPE_INTERNAL:
		str = TSVGDocument_LockContentString(self, 0);
		*out_char = str + item->fEntity.uInternal.fOfflen.off;
		*out_len = item->fEntity.uInternal.fOfflen.len;
		break;
	case SLIM_SVG_STYLE_TYPE_EXTERNAL:
		*out_char = TString_Lock(item->fEntity.uExternal.fSource);
		*out_len = TString_Length(item->fEntity.uExternal.fSource);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TSVGStyleEntryList_UnlockItem(&self->fStyleEntryList, in_pix);
}

void
TSVGDocument_UnlockStyleSheetSource(TSVGDocument *self, slim_pix in_pix)
{
	TSVGStyleSheetEntry *item;

	item = TSVGStyleEntryList_LockItem(&self->fStyleEntryList, in_pix);
	switch (item->fType) {
	case SLIM_SVG_STYLE_TYPE_INTERNAL:
		TSVGDocument_UnlockContentString(self);
		break;
	case SLIM_SVG_STYLE_TYPE_EXTERNAL:
		TString_Unlock(item->fEntity.uExternal.fSource);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TSVGStyleEntryList_UnlockItem(&self->fStyleEntryList, in_pix);
}

slim_int
TSVGDocument_StyleSheetSourceCharset(TSVGDocument *self, slim_pix in_pix)
{
	TSVGStyleSheetEntry *item;
	slim_int charset;

	item = TSVGStyleEntryList_LocateItem(&self->fStyleEntryList, in_pix);
	switch (item->fType) {
	case SLIM_SVG_STYLE_TYPE_INTERNAL:
		charset = TSVGDocument_ContentStringCharSet(self);
		break;
	case SLIM_SVG_STYLE_TYPE_EXTERNAL:
		charset = item->fEntity.uExternal.fCharset;
		break;
	default:
		SLIM_ASSERT(slim_false);
		charset = SLIM_CHARSET_UNKNOWN;
		SLIM_SVG_TRACE();
		break;
	}
	TSVGStyleEntryList_UnlocateItem(&self->fStyleEntryList, in_pix);

	return charset;
}

slim_int
TSVGDocument_StyleSheetEntryState(TSVGDocument *self, slim_pix in_pix)
{
	TSVGStyleSheetEntry *item;
	slim_int state;

	item = TSVGStyleEntryList_LocateItem(&self->fStyleEntryList, in_pix);
	state = item->fState;
	TSVGStyleEntryList_UnlocateItem(&self->fStyleEntryList, in_pix);

	return state;
}

void
TSVGDocument_SetStyleSheetEntryState(TSVGDocument *self, slim_pix in_pix, slim_int in_charset)
{
	TSVGStyleSheetEntry *item;

	item = TSVGStyleEntryList_LocateItem(&self->fStyleEntryList, in_pix);
	item->fState = in_charset;
	TSVGStyleEntryList_UnlocateItem(&self->fStyleEntryList, in_pix);
}

/* sax handler override */

static slim_int
SVGOutlineBuilder_ErrorToHandlerError(slim_int in_err)
{
	switch (in_err) {
	case SLIM_E_OK:
		return SLIM_SAXHNDL_E_OK;
		break;
	case SLIM_E_NOTFOUND:
		return SLIM_SAXHNDL_E_NOTFOUND;
		break;
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		return SLIM_SAXHNDL_E_WOULDBLOCK;
		break;
	case SLIM_E_NOMEM:
		return SLIM_SAXHNDL_E_NOMEM;
		break;
	case SLIM_E_INVAL:
		return SLIM_SAXHNDL_E_PARSE;
		break;
	case SLIM_E_GENERIC:
	default:
		return SLIM_SAXHNDL_E_GENERIC;
	}
}

#ifdef SLIM_CONFIG_DEBUG
static slim_int
SVGOutlineBuilder_HandleStartDocument(TXMLContentHandler *self)
{
	slim_int err;
	TSVGOutlineBuildCookie* cookie;
	TSVGDocument* doc;

	err    = XMLOutlineBuilder_HandleStartDocument(self);
	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc    = cookie->fDocument;
	cookie->fSVGElemStarted = slim_false;
	cookie->fFirstElemEnded = slim_false;

	TSVGDocument_DebugInspect(doc, SLIM_SVG_DOCUMENT_INSPECT_XML_DOCUMENT_START, slim_nil, slim_nil);

	return err;
}

static slim_int
SVGOutlineBuilder_HandleEndDocument(TXMLContentHandler *self)
{
	slim_int err;
	TSVGOutlineBuildCookie* cookie;
	TSVGDocument* doc;

	err    = XMLOutlineBuilder_HandleEndDocument(self);
	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc    = cookie->fDocument;

	TSVGDocument_DebugInspect(doc, SLIM_SVG_DOCUMENT_INSPECT_XML_DOCUMENT_END, slim_nil, slim_nil);

	if (!(cookie->fFirstElemEnded)) {
		return SLIM_SAXHNDL_E_PARSE;
	}
	return err;

}

#else
static slim_int
SVGOutlineBuilder_HandleStartDocument(TXMLContentHandler *self)
{
	slim_int err;
	TSVGOutlineBuildCookie* cookie;

	err    = XMLOutlineBuilder_HandleStartDocument(self);
	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	cookie->fSVGElemStarted = slim_false;
	cookie->fFirstElemEnded = slim_false;

	return err;
}
	
static slim_int
SVGOutlineBuilder_HandleEndDocument(TXMLContentHandler *self)
{
	slim_int err;
	TSVGOutlineBuildCookie* cookie;

	err    = XMLOutlineBuilder_HandleEndDocument(self);
	cookie = (TSVGOutlineBuildCookie*)self->fUserData;

	if (!(cookie->fFirstElemEnded)) {
		return SLIM_SAXHNDL_E_PARSE;
	}
	return err;

}
#endif

slim_int
TSVGDocument_SpaceType(TSVGDocument* in_doc, slim_pix in_element)
{
	slim_pix pix;

	pix = in_element;
	while (pix) {
		slim_int  type = SLIM_SVG_SPACE_TYPE_DEFAULT;
		slim_bool found;
		TOutlineAttributesReader reader;
		TSVGBox* box;
		TOutlineNameID* attr_id;
		slim_char* attr_vs;
		slim_int   attr_vlen;

		found = slim_false;
		box   = TSVGDocument_LockBox(in_doc, pix);

		/* check direct parent */
		if (pix == in_element) {

			if (TSVGBox_TypeID(box) != SLIM_OUTLINE_TYPEID_ELEMENT) {
				found = slim_true;
				type  = SLIM_SVG_SPACE_TYPE_SKIP;
				goto finish_box;
			}

			switch (TSVGBox_ElementID(box)) {
			case SLIM_TKID_SVGEL_text:
			case SLIM_TKID_SVGEL_tspan:
			case SLIM_TKID_SVGEL_desc:
			case SLIM_TKID_SVGEL_title:
				break;
			case SLIM_TKID_SVGEL_script:
			case SLIM_TKID_SVGEL_handler:
			case SLIM_TKID_SVGEL_style:
				found = slim_true;
				type  = SLIM_SVG_SPACE_TYPE_CDATA;
				goto finish_box;
			default:
				/* skip text which is out of <text> variants */
				found = slim_true;
				type  = SLIM_SVG_SPACE_TYPE_SKIP;
				goto finish_box;
			}

		}

		if (TSVGBox_TypeID(box) != SLIM_OUTLINE_TYPEID_ELEMENT) {
			found = slim_true;
			type  = SLIM_SVG_SPACE_TYPE_DEFAULT;
			goto finish_box;
		}

		SLIM_ASSERT(pix != in_element ||
					TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_desc  ||
					TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_title ||
					TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_text  ||
					TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_tspan);

		TOutlineAttributesReader_Start(&reader, TSVGDocument_Outline(in_doc), box->uElement.fBase.fAttrPix);
		while (TOutlineAttributesReader_Next(&reader, &attr_id, &attr_vs, &attr_vlen)) {
			switch (TOutlineNameID_TKID(attr_id)) {
			case SLIM_TKID_SVGAT_space:
			case SLIM_TKID_SVGAT_xml_space:
				if (slim_ss_streq_cs(attr_vs, attr_vlen, SLIM_T("default"))) {
					found = slim_true;
					type  = SLIM_SVG_SPACE_TYPE_DEFAULT;
				} else if (slim_ss_streq_cs(attr_vs, attr_vlen, SLIM_T("preserve"))) {
					type  = SLIM_SVG_SPACE_TYPE_PRESERVE;
					found = slim_true;
				}
				break;
			default:
				break;
			}
		}
		TOutlineAttributesReader_End(&reader);

 finish_box:
		TSVGDocument_UnlockBox(in_doc, pix);

		if (found) {
			return type;
		}

		pix = TSVGDocument_ParentItem(in_doc, pix);
	}

	return SLIM_SVG_SPACE_TYPE_DEFAULT;
}

/* 
 * check @externalResourcesRequired
 */
slim_bool
TSVGDocument_IsExternalResourcesRequired(TSVGDocument* in_doc, slim_pix in_element)
{
	slim_pix pix;

	pix = in_element;
	while (pix) {
		slim_bool found, req;
		TSVGBox* box;
		TSVGKeywordInfo* info;
		slim_int attr_voff, attr_vlen;
		slim_char* attr_vs;

		found = req = slim_false;
		box   = TSVGDocument_LockBox(in_doc, pix);

		/* check direct parent */
		if (TSVGBox_TypeID(box) != SLIM_OUTLINE_TYPEID_ELEMENT) {
			goto finish_box;
		}

		found = TPageOutline_FindMarkupAttrByID(TSVGDocument_Outline(in_doc), &(box->uElement.fBase), SLIM_TKID_SVGAT_externalResourcesRequired, &attr_voff, &attr_vlen);
		if (found) {
			attr_vs = TSVGDocument_LockContentString(in_doc, attr_voff);
			info = SVGKeywordInfo_CaseFindSS(attr_vs, attr_vlen);
			TSVGDocument_UnlockContentString(in_doc);
			req = (info && (info->fBase.fID == SLIM_TKID_SVGKW_true));
		}

 finish_box:
		TSVGDocument_UnlockBox(in_doc, pix);

		if (found) {
			return req;
		}

		pix = TSVGDocument_ParentItem(in_doc, pix);
	}

	return slim_false;
}

static void
TString_RemoveEOL(TString self)
{
	slim_int i, len;
	slim_char *s;
	slim_bool iseol;

	len = TString_Length(self);

	i = 0;
	while (i < len) {
		s = TString_Locate(self);
		iseol = slim_iseol(*(s + i));
		TString_Unlocate(self);

		if (iseol) {
			TString_Splice(self, i, 1);
			len--;
		} else {
			i++;
		}
	}
}

static slim_int
SVGOutlineBuilder_AppendTextDefault(TSVGDocument* in_doc, slim_pix in_parent, slim_char* in_s, slim_int in_len)
{
	TString text;
	slim_char *s, *line;
	slim_int len, line_len;
	slim_pix pix;

	s = in_s;
	len = in_len;
	slim_ss_zapwhite(&s, &len);

	text = String_NewSS(s, len);
	if (!text) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TString_RemoveEOL(text);
	line_len = TString_Length(text);
	line = TString_Lock(text);

	pix = TPageOutline_MAppendDefaultText(TSVGDocument_Outline(in_doc), in_parent, line, line_len);
	TString_Unlock(text);
	TString_Delete(text);
	if (!pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
SVGOutlineBuilder_AppendTextWhite(TSVGDocument* in_doc, slim_pix in_parent, slim_int in_size)
{
	slim_byte* s;
	slim_pix   pix;

	s = slim_memory_alloc(in_size);
	if (!s) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	slim_memset(s, SLIM_C(' '), in_size);
	pix = TPageOutline_MAppendWhiteText(TSVGDocument_Outline(in_doc), in_parent, s, in_size);
	slim_memory_free(s);
	
	if (!pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
SVGOutlineBuilder_AppendTextPreserve(TSVGDocument* in_doc, slim_pix in_parent, slim_char* in_s, slim_int in_len)
{
	slim_int err;
	slim_split_ss ss[2];

	/* TODO: consider i18n */
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (0 < ss[0].len){
		slim_int   nnl;
		slim_char* s;
		slim_pix  pix;
		slim_bool ok;
		ok = slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL);
		if (ok) {

			/*
			 * append newline-converted-whitespace node first, 
			 * then append text node
			 */

			/* count newline leading text */
			nnl = 0;
			s = ss[1].s;
			while (in_s < s) {
				if (in_s < s-1 &&
					0x0d == s[-2] && 0x0a == s[-1]) { /* \r\n */
					/* CRLF */
					nnl++;
					s -= 2;
				} else if (0x0d == s[-1]) {
					/* CR */
					nnl++;
					s--;
				} else if (0x0a == s[-1]) {
					/* LF */
					nnl++;
					s--;
				} else {
					break;
				}

			}

			if (0 < nnl) {
				err = SVGOutlineBuilder_AppendTextWhite(in_doc, in_parent, nnl);
				if (SLIM_E_OK != err) {
					SLIM_SVG_TRACE();
					return err;
				}
			}

			if (0 < ss[1].len) {
				pix = TPageOutline_MAppendPreserveText(TSVGDocument_Outline(in_doc), in_parent, ss[1].s, ss[1].len);
				if (!pix) {
					SLIM_SVG_TRACE();
					return SLIM_E_NOMEM;
				}
			}

		}
	}

	return SLIM_E_OK;
}

static slim_int
SVGOutlineBuilder_AppendTextCData(TSVGDocument* in_doc, slim_pix in_parent, slim_char* in_s, slim_int in_len)
{
	slim_pix pix;

	pix = TPageOutline_MAppendCDATAText(TSVGDocument_Outline(in_doc), in_parent, in_s, in_len);
	if (!pix) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
SVGOutlineBuilder_IgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	slim_int err;
	slim_pix curr;
	TSVGOutlineBuildCookie* cookie;
	TSVGDocument* doc;

	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc  = cookie->fDocument;
	curr = cookie->fBase.fCurrentElement;
	switch(cookie->fSpaceType) {
	case SLIM_SVG_SPACE_TYPE_PRESERVE:
		err = SVGOutlineBuilder_AppendTextPreserve(doc, curr, in_str+in_off, in_len);
		break;
	default:
		err = SLIM_E_OK;
		break;
	}

	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	return err;
}

static slim_int
SVGOutlineBuilder_HandleCharacters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	slim_int err;
	slim_pix curr;
	TSVGOutlineBuildCookie* cookie;
	TSVGDocument* doc;
	TSVGBox *box;
	slim_offlen offlen;
	slim_pix pix;

	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc  = cookie->fDocument;
	curr = cookie->fBase.fCurrentElement;

	switch(cookie->fSpaceType) {
	case SLIM_SVG_SPACE_TYPE_DEFAULT:
		err = SVGOutlineBuilder_AppendTextDefault(doc, curr, in_str+in_off, in_len);
		break;
	case SLIM_SVG_SPACE_TYPE_PRESERVE:
		err = SVGOutlineBuilder_AppendTextPreserve(doc, curr, in_str+in_off, in_len);
		break;
	case SLIM_SVG_SPACE_TYPE_CDATA:
		err = SVGOutlineBuilder_AppendTextCData(doc, curr, in_str+in_off, in_len);
		break;
	case SLIM_SVG_SPACE_TYPE_SKIP:
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (TSVGDocument_BoxElementID(doc, curr) == SLIM_TKID_SVGEL_style && (SLIM_SVG_SPACE_TYPE_SKIP != cookie->fSpaceType)) {
		pix = TSVGDocument_FirstChild(doc, curr);
		if (!pix) {
			return SLIM_E_OK;
		}
		if (SLIM_OUTLINE_TYPEID_TEXT == TSVGDocument_BoxTypeID(doc, pix)) {
			box = TSVGDocument_LocateBox(doc, pix);
			offlen.off = TSVGBox_StringOffset(box);
			offlen.len = TSVGBox_StringLength(box);
			TSVGDocument_UnlocateBox(doc, pix);
			err = TSVGDocument_AppendInternalStyleSheetEntry(doc, offlen);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				return err;
			}
		}
	}

	TSVGDocument_DebugInspect(doc, SLIM_SVG_DOCUMENT_INSPECT_XML_CHARACTER, slim_nil, slim_nil);
	return SLIM_E_OK;
}

slim_int
TSVGDocument_BoxSVGInit_Build(TSVGDocument* self, TSVGBox *in_box, TSVGIgnoreCount* inout_ign)
{
	slim_int err;
	slim_int boxtype;
	TViewportInfo info;

	boxtype = SVGDocument_BoxType(SLIM_OUTLINE_TYPEID_ELEMENT, &(in_box->uElement.fBase.fNameID));

	switch (TSVGBox_ElementID(in_box)) {
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_glyph:
	case SLIM_TKID_SVGEL_missing_glyph:
		err = TSVGDocument_BuildPath_Path(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_polyline:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Polyline(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_polygon:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Polygon(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_rect:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Rect(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_circle:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Circle(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_line:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Line(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_ellipse:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Ellipse(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_star:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == boxtype);
		err = TSVGDocument_BuildPath_Star(self, TSVGBox_ToShape(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_tspan:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_TEXT == boxtype);
		err = TSVGDocument_BuildTextPosition(self, TSVGBox_ToText(in_box), inout_ign);
		break;
	case SLIM_TKID_SVGEL_svg:
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_CONTAINER == boxtype);
		err = TSVGDocument_GetAttrs_ViewportInfo(self, in_box, &info, inout_ign);
		if (err != SLIM_E_OK) {
			break;
		}
		if (inout_ign) {
			if (SLIM_FXP_LT(info.fPort.fWidth.fNum, cSlim_fxp_zero) || SLIM_FXP_LT(info.fPort.fHeight.fNum, cSlim_fxp_zero)) {
				(inout_ign->fInvalid)++;
			}
		}
		break;
	default:
		err = SLIM_E_OK;
		break;
	}

	return err;
}

static slim_int
TSVGDocument_BoxSVGInit(TSVGDocument* self, slim_pix in_bpix, TSVGIgnoreCount* inout_ign)
{
	slim_int err;
	TSVGBox* box;

	box = TSVGDocument_LockBox(self, in_bpix);
	err = SLIM_E_OK;
	switch (TSVGBox_TypeID(box)) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		err = TSVGDocument_BuildConditions(self, &box->uElement);
		if (SLIM_E_OK != err) {
			goto finish_box; 
		}

		if (TSVGBox_IsTransformable(box)){
			err = TSVGDocument_BuildTransform(self, &(box->uContainer), inout_ign);
			if (SLIM_E_OK != err) {
				goto finish_box; 
			}
		}
		err = TSVGDocument_BoxSVGInit_Build(self, box, inout_ign);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	default:
		err = SLIM_E_OK;
		break;
	}
 finish_box:
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}


static slim_int
SVGOutlineBuilder_HandleStartElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	slim_pix box_pix;
	slim_int err, dir;
	slim_int tkid, elem_id;
	TSVGOutlineBuildCookie* cookie;
	TSVGIgnoreCount ignore;
	TSVGDocument* doc;

	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc = cookie->fDocument;

	if (!cookie->fSVGElemStarted) {
		if (slim_ss_streq_ss(in_localname->s, in_localname->len, SLIM_T("svg"), 3)) {
			cookie->fSVGElemStarted = slim_true;
		} else {
			err = TSVGMessageQueue_Post_NotifyContentErrorByType(cookie->fQueue, slim_svg_index_content(TSVGDocument_Index(doc)), SLIM_SVG_CONTENT_E_INVALID) ? SLIM_E_OK : SLIM_E_NOMEM;
			if (SLIM_E_OK != err) {
				goto err_exit;
			}
		}
	}

	err = XMLOutlineBuilder_HandleStartElement(self, in_namespaceURI, in_localname, in_qname, in_attr);
	if (SLIM_SAXHNDL_E_OK != err) { return err; }

	SVGOutlineBuilder_Readable(cookie->fBase.fPageOutline, &box_pix, &dir);
	SLIM_ASSERT(box_pix);
	cookie->fSpaceType = TSVGDocument_SpaceType(doc, box_pix);
	TSVGIgnoreCount_Clear(&ignore);

	err = TSVGDocument_BoxSVGInit(doc, box_pix, &ignore);
	if (SLIM_E_OK != err)
		goto err_exit;
	if (ignore.fInvalid)
		err = TSVGMessageQueue_Post_NotifyContentErrorByType(cookie->fQueue, slim_svg_index_content(TSVGDocument_Index(doc)), SLIM_SVG_CONTENT_E_INVALID) ? err : SLIM_E_NOMEM;
	if (SLIM_E_OK != err)
		goto err_exit;
	if (ignore.fOverflow)
		err = TSVGMessageQueue_Post_NotifyContentErrorByType(cookie->fQueue, slim_svg_index_content(TSVGDocument_Index(doc)), SLIM_SVG_CONTENT_E_OVERFLOW) ? err : SLIM_E_NOMEM;
	if (SLIM_E_OK != err)
		goto err_exit;

	tkid = TSVGDocument_BoxElementID(doc, box_pix);
	if (SLIM_TKID_SVGEL_svg == tkid) {
		if (0 < slim_strlen(in_namespaceURI->s)) {
			if (0 != slim_strcmp(SLIM_T("http://www.w3.org/2000/svg"), in_namespaceURI->s)) {
				elem_id = slim_svg_public_element_id(tkid);
				err = TSVGMessageQueue_Post_NotifyDocError(cookie->fQueue, SLIM_SVG_DOC_ERROR_TYPE_URL_INVALID, slim_svg_index_content(TSVGDocument_Index(doc)), elem_id) ? err : SLIM_E_NOMEM;
			}
		}
	}

 err_exit:
	return SVGOutlineBuilder_ErrorToHandlerError(err);
}

static slim_int
SVGOutlineBuilder_HandleEndElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	slim_pix box_pix;
	TSVGOutlineBuildCookie* cookie;
	TSVGDocument* doc;
	slim_int err, dir;

	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc    = cookie->fDocument;
	SVGOutlineBuilder_Readable(cookie->fBase.fPageOutline, &box_pix, &dir);
	SLIM_ASSERT(box_pix);

	if (TPageOutline_ParentItem(cookie->fBase.fPageOutline, cookie->fBase.fCurrentElement) == TPageOutline_Root(cookie->fBase.fPageOutline)) {
		cookie->fFirstElemEnded = slim_true; /* if the last ended element before EOF isn't the first child of root node, parse error occurs */
	}

	err = XMLOutlineBuilder_HandleEndElement(self, in_namespaceURI, in_localname, in_qname);

	SVGOutlineBuilder_Readable(cookie->fBase.fPageOutline, &box_pix, &dir);
	SLIM_ASSERT(box_pix);
	box_pix = TPageOutline_ParentItem(cookie->fBase.fPageOutline, box_pix);
	SLIM_ASSERT(box_pix);

	cookie->fSpaceType = TSVGDocument_SpaceType(doc, box_pix);

	return err;
}

static slim_int
SVGOutlineBuilder_HandlePI(TXMLContentHandler *self, slim_split_ss *in_target, slim_split_ss *in_data)
{
	slim_int err;
	TSVGOutlineBuildCookie *cookie;
	TSVGDocument *doc;
	TFixedString url;
	slim_split_ss ss[2], href_ss[2];

	cookie = (TSVGOutlineBuildCookie*)self->fUserData;
	doc    = cookie->fDocument;

	
	if(slim_ss_iprefix_ss(in_target->s, in_target->len, SLIM_T("xml"), 3)){
		if(slim_ss_streq_ss(in_target->s, in_target->len, SLIM_T("xml-stylesheet"), 14)){
			ss[0].s = in_data->s;
			ss[0].len = in_data->len;
			do {
				slim_splboth_char(ss, SLIM_C(' '));
				if (slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_T("href"), 4)) {
					SLIM_SPLIT_SS_SET(href_ss[0], ss[1].s, ss[1].len);
					slim_splboth_char(href_ss, SLIM_C('='));
					slim_ss_zapdquote(&href_ss[0].s, &href_ss[0].len);
					url = FixedString_NewSS(href_ss[0].s, href_ss[0].len);
					if (!url) {
						SLIM_SVG_TRACE();
						return SLIM_SAXHNDL_E_NOMEM;
					}
					err = TSVGDocument_AppendExternalStyleSheetEntry(doc, url);
					TFixedString_Delete(url);
					if (SLIM_E_OK != err) {
						SLIM_SVG_TRACE();
						return SVGOutlineBuilder_ErrorToHandlerError(err);
					}
				}
			} while (ss[0].len > 0);
		}
		/* do nothing other than xml-stylesheet */
	}

	return SLIM_SAXHNDL_E_OK;
}

void
SVGOutlineBuilder_Initialize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class)
{
	XMLOutlineBuilder_Initialize(in_content_handler_class, in_lexical_handler_class);

	in_content_handler_class->fStartElement  = SVGOutlineBuilder_HandleStartElement;
	in_content_handler_class->fEndElement    = SVGOutlineBuilder_HandleEndElement;
	in_content_handler_class->fStartDocument = SVGOutlineBuilder_HandleStartDocument;
	in_content_handler_class->fEndDocument   = SVGOutlineBuilder_HandleEndDocument;
	in_content_handler_class->fCharacters    = SVGOutlineBuilder_HandleCharacters;
	in_content_handler_class->fIgnorableWhitespace = SVGOutlineBuilder_IgnorableWhitespace;
	in_content_handler_class->fProcessingInstruction = SVGOutlineBuilder_HandlePI;

}

void
SVGOutlineBuilder_Finalize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class)
{
	XMLOutlineBuilder_Finalize(in_content_handler_class, in_lexical_handler_class);
}



TMarkupInfo*
TSVGOutlineBuildCookie_FindMarkupInfo(TXMLOutlineBuildCookie *base, slim_split_ss *in_namespaceURI)
{
	TSVGOutlineBuildCookie* self;
	self = (TSVGOutlineBuildCookie*)base;
	return self->fMarkupInfo;
}

void
TSVGOutlineBuildCookie_Init(TSVGOutlineBuildCookie* self, TSVGDocument* in_doc, TXMLReader* in_reader, TMarkupInfo* in_mlinfo, TMessageQueue *fQueue)
{
	TPageOutline* outline;

	outline = TSVGDocument_Outline(in_doc);
	self->fBase.fPageOutline = outline;
	self->fBase.fCurrentElement = TPageOutline_Root(outline);
	self->fBase.fFindMarkupInfoProc = TSVGOutlineBuildCookie_FindMarkupInfo;
	self->fBase.fDoesIgnoreUnknowns = slim_true;
	self->fBase.fXMLReader = in_reader;
	self->fSpaceType  = SLIM_SVG_SPACE_TYPE_SKIP;
	self->fMarkupInfo = in_mlinfo;
	self->fDocument = in_doc;
	self->fQueue    = fQueue;
}

void
TSVGOutlineBuildCookie_Tidy(TSVGOutlineBuildCookie* self)
{
}


void
TSVGDocument_SetCharset(TSVGDocument* self, slim_int in_org_charset, slim_int in_contstr_charset)
{
	TPageOutline_SetOriginalCharSet(&(self->fPageOutline), in_org_charset);
	TPageOutline_SetContentStringCharSet(&(self->fPageOutline), in_contstr_charset);
}

typedef slim_bool (*slim_svg_outline_match_proc)(TPageOutline* in_outline, slim_pix in_pix, void* in_arg);

static slim_pix 
slim_svg_outline_find_item_x(TPageOutline* in_outline, TPageOutlineTraverse* in_trav, slim_pix in_root, slim_svg_outline_match_proc in_match_proc, void* in_arg)
{

	for (;;) {
		slim_pix pix;
		slim_int dir;

		TPageOutlineTraverse_Next(in_trav, in_outline, &pix, &dir);
		if (TPageOutlineTraverse_Visited(in_trav, in_root, SLIM_UP)) {
			return slim_pix_nil;
		}

		if (SLIM_DOWN == dir) {
			if (in_match_proc(in_outline, pix, in_arg)) {
				return pix;
			}
		}
	}

	SLIM_ASSERT(slim_false);
	return slim_pix_nil;
}


struct slim_svg_outline_match_id_arg_ {
	slim_char* fID;
	slim_int   fLen;
};
typedef struct slim_svg_outline_match_id_arg_ slim_svg_outline_match_id_arg;

static slim_bool
slim_svg_outline_match_id(TPageOutline* in_outline, slim_pix in_pix, void* in_arg)
{
	slim_svg_outline_match_id_arg* arg;
	TOutlineItem* item;
	slim_bool match;

	arg   = (slim_svg_outline_match_id_arg*)in_arg;
	match = slim_false;
	item  = TPageOutline_LocateItem(in_outline, in_pix);

	if (SLIM_OUTLINE_TYPEID_ELEMENT == item->uObject.fType->fID) {
		slim_int   off, len;
		slim_char* s;
		
		match = TPageOutline_FindMarkupAttrByID(in_outline, &(item->uElement), SLIM_TKID_SVGAT_id, &off, &len);
		if (!match) {
			goto finish;
		}

		s = TPageOutline_LocateContentString(in_outline, off);
		match = slim_ss_streq_ss(s, len, arg->fID, arg->fLen);
		TPageOutline_UnlocateContentString(in_outline);
	}

 finish:
	TPageOutline_UnlocateItem(in_outline, in_pix);

	return match;
}


static slim_pix 
slim_svg_identify_outline_item_ss(TPageOutline* self, slim_char* in_s, slim_int in_len)
{
	TPageOutlineTraverse trav;
	slim_pix root;
	slim_svg_outline_match_id_arg arg;

	root = TPageOutline_Root(self);
	TPageOutlineTraverse_Initialize(&trav, root, SLIM_DOWN);

	arg.fID  = in_s;
	arg.fLen = in_len;
	return slim_svg_outline_find_item_x(self, &trav, root, slim_svg_outline_match_id, &arg);
}

slim_pix
TSVGDocument_FindElementByID(TSVGDocument* self, slim_char* in_s, slim_int in_len)
{
	/* TODO: hash by id to speed enhancement */
	return slim_svg_identify_outline_item_ss(&(self->fPageOutline), in_s, in_len);
}
struct slim_svg_outline_match_tagname_arg_ {
	slim_char* fName;
	slim_int   fLen;
	TToken*    fToken;
};
typedef struct slim_svg_outline_match_tagname_arg_ slim_svg_outline_match_tagname_arg;

static slim_bool
slim_svg_outline_match_tagname(TPageOutline* in_outline, slim_pix in_pix, void* in_arg)
{
	slim_svg_outline_match_tagname_arg* arg;
	TOutlineItem* item;
	slim_bool match;

	arg   = (slim_svg_outline_match_tagname_arg*)in_arg;
	match = slim_false;
	item  = TPageOutline_LocateItem(in_outline, in_pix);

	if (SLIM_OUTLINE_TYPEID_ELEMENT == item->uObject.fType->fID) {
		if (arg->fToken) {
			match = TOutlineNameID_TK(&(item->uElement.fNameID)) == arg->fToken;
		} else {
			/* TODO: impl */
			match = slim_false;
		}
	}

	TPageOutline_UnlocateItem(in_outline, in_pix);

	return match;
}

slim_pix
TSVGDocument_FindElementByTagName(TSVGDocument* self, slim_char* in_s, slim_int in_len, TPageOutlineTraverse* inout_trav, slim_pix in_root)
{
	slim_svg_outline_match_tagname_arg arg;

	arg.fName  = in_s;
	arg.fLen   = in_len;
	arg.fToken = (TToken*)SVGElementInfo_CaseFindSS(in_s, in_len);
	return slim_svg_outline_find_item_x(TSVGDocument_Outline(self), inout_trav, in_root, slim_svg_outline_match_tagname, &arg);
}

slim_bool
TSVGDocument_BoxFindAttributeByTKID(TSVGDocument* self, slim_pix in_bpix, slim_int in_atid, slim_int* out_off, slim_int* out_len)
{
	slim_bool ok;
	slim_pix atpix;
	TSVGBox* box;

	ok    = slim_false;
	box   = TSVGDocument_LockBox(self, in_bpix);
	atpix = TSVGBox_AttrPix(box);
	if (atpix) {
		ok = TSVGDocument_FindAttributeByTKID(self, box, in_atid, out_off, out_len);
	}
	TSVGDocument_UnlockBox(self, in_bpix);

	return ok;
}

static slim_pix
TSVGDocument_FindDesc(TSVGDocument* self, slim_pix in_parent_pix)
{
	slim_pix child_pix;

	child_pix = TSVGDocument_FirstChild(self, in_parent_pix);
	while (child_pix) {
		if (SLIM_TKID_SVGEL_desc == TSVGDocument_BoxElementID(self, child_pix)) {
			break;
		}
		child_pix = TSVGDocument_NextItem(self, child_pix);
	}

	return child_pix;
}

static TString
TSVGDocument_MakeDescString(TSVGDocument* self, slim_pix in_desc_pix)
{
	TString desc;
	slim_pix text_pix;
	TSVGBox* box;
	slim_char *contstr, *s;
	slim_int len;
	TStringFormatCookie cookie;
	slim_bool ok;

	desc = String_NewCS(SLIM_T(""));
	if (!desc) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}

	TString_ContinueFormat(desc, &cookie, 0);
	contstr = TSVGDocument_LockContentString(self, 0);

	text_pix = TSVGDocument_FirstChild(self, in_desc_pix);
	while (text_pix) {
		box = TSVGDocument_LockBox(self, text_pix);

		if (SLIM_OUTLINE_TYPEID_TEXT == TSVGBox_TypeID(box)) {
			s   = contstr + TSVGBox_ToString(box)->fBase.fOffset;
			len = TSVGBox_ToString(box)->fBase.fLength;
			ok = TString_FormatSS(desc, &cookie, s, len);
			if (!ok) {
				SLIM_SVG_TRACE();
				TSVGDocument_UnlockBox(self, text_pix);
				TSVGDocument_UnlockContentString(self);
				TString_EndFormat(desc, &cookie);
				TString_Delete(desc);
				return slim_nil;
			}
		} else {
			SLIM_SVG_TRACE();
			TSVGDocument_UnlockBox(self, text_pix);
			break;
		}

		TSVGDocument_UnlockBox(self, text_pix);
		text_pix = TSVGDocument_NextItem(self, text_pix);
	}

	TSVGDocument_UnlockContentString(self);
	TString_EndFormat(desc, &cookie);

	return desc;
}

slim_int
TSVGDocument_MakeChildDescString(TSVGDocument* self, slim_pix in_parent_pix, TString* out_desc)
{
	slim_pix desc_pix;
	TString desc;

	desc_pix = TSVGDocument_FindDesc(self, in_parent_pix);
	if (!desc_pix) {
		return SLIM_E_NOTFOUND;
	}

	desc = TSVGDocument_MakeDescString(self, desc_pix);
	if (!desc) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	*out_desc = desc;

	return SLIM_E_OK;
}

slim_int
TSVGDocument_MakeTitle(TSVGDocument* self, TString* out_title)
{
	slim_int  err;
	slim_bool ok;
	TPageOutlineTraverse trav;
	slim_pix pix, root, child;
	TString title;
	TStringFormatCookie cookie;
	slim_char* contstr;

	root = TSVGDocument_RootElement(self);
	if (!root) {
		return SLIM_E_NOTFOUND;
	}

	TPageOutlineTraverse_Initialize(&trav, root, SLIM_DOWN);
	
	for (;;) {
		pix = TSVGDocument_FindElementByTagNameCS(self, SLIM_T("title"), &trav, root);
		if (!pix) {
			return SLIM_E_NOTFOUND;
		}

		if (root != TSVGDocument_ParentItem(self, pix)) {
			continue;
		}

		title = String_NewCS(SLIM_T(""));
		if (!title) {
			return SLIM_E_NOMEM;
		}

		err = SLIM_E_OK;
		TString_ContinueFormat(title, &cookie, 0);
		contstr = TSVGDocument_LockContentString(self, 0);
		child   = TSVGDocument_FirstChild(self, pix);
		while (child) {
			TSVGBox* box;

			box = TSVGDocument_LockBox(self, child);
			if (SLIM_OUTLINE_TYPEID_TEXT == TSVGBox_TypeID(box)) {
				slim_char* s;
				slim_int   len;

				s   = contstr + TSVGBox_ToString(box)->fBase.fOffset;
				len = TSVGBox_ToString(box)->fBase.fLength;

				ok = TString_FormatSS(title, &cookie, s, len);
				if (!ok) {
					err = SLIM_E_NOMEM;
					goto finish_box;
				}
							   
			}
			TSVGDocument_UnlockBox(self, child);
			child = TSVGDocument_NextItem(self, child);
		}

	finish_box:
		TSVGDocument_UnlockContentString(self);
		TString_EndFormat(title, &cookie);
		*out_title = title;
		return err;
	}

	return SLIM_E_NOTFOUND;
}

slim_pix
TSVGDocument_LookUpSEItem(TSVGDocument* in_doc, TSVGBox* in_box, slim_int in_attr_id)
{
	slim_pix se_pix;
	TSideEffectClass* secls;
	TSideEffect* se;
	TSideEffectItem* item;
	slim_int name;

	secls = TSVGDocument_SEClass(in_doc);
	se = TSVGBox_SideEffect(in_box);
	se_pix = TSideEffect_FirstItem(secls, se);
	while (se_pix) {
		item = TSideEffect_LocateItem(secls, se, se_pix);
		name = item->uBase.fName;
		TSideEffect_UnlocateItem(secls, se, se_pix);
		if (in_attr_id == name) {
			return se_pix;
		}
		se_pix = TSideEffect_NextItem(secls, se, se_pix);
	}

	return slim_pix_nil;
}

SLIM_ROM slim_fxp cSlim_fxp_defaut_fontsize = { 12 * SLIM_FXP_PREC };

#define SLIM_SVG_ATTR_TRAITS_FLAG_PROPERTY      0x0001
#define SLIM_SVG_ATTR_TRAITS_FLAG_POINTS_ARRAY  0x0002
#define SLIM_SVG_ATTR_TRAITS_FLAG_POINTS_CLOSE  0x0004
#define SLIM_SVG_ATTR_TRAITS_FLAG_NO_DEFAULT    0x0008
#define SLIM_SVG_ATTR_TRAITS_FLAG_DEFAULT_NONE  0x0010
#define SLIM_SVG_ATTR_TRAITS_FLAG_TEXT          0x0020
#define SLIM_SVG_ATTR_TRAITS_FLAG_SHAPE_PATH    0x0040
#define SLIM_SVG_ATTR_TRAITS_FLAG_ANIMATABLE    0x0080

struct TSVGAttrTraits_ {
	slim_int   fValueType;
	slim_bool  fIsProperty;
	TSVGValue  fDefault;
	slim_word  fFlag;
};
typedef struct TSVGAttrTraits_ TSVGAttrTraits;

#define TSVGAttrTraits_Clear(self) slim_memset((self), 0, sizeof(TSVGAttrTraits))
#define TSVGAttrTraits_SetProperty(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_PROPERTY)
#define TSVGAttrTraits_SetPointsArray(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_POINTS_ARRAY)
#define TSVGAttrTraits_SetPointsClose(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_POINTS_CLOSE)
#define TSVGAttrTraits_SetNoDefault(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_NO_DEFAULT)
#define TSVGAttrTraits_SetDefaultNone(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_DEFAULT_NONE)
#define TSVGAttrTraits_SetNoneCode(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_NONE_CODE)
#define TSVGAttrTraits_SetText(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_TEXT)
#define TSVGAttrTraits_SetShapePath(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_SHAPE_PATH)
#define TSVGAttrTraits_SetAnimatable(self) ((self)->fFlag |= SLIM_SVG_ATTR_TRAITS_FLAG_ANIMATABLE)
#define TSVGAttrTraits_IsProperty(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_PROPERTY)
#define TSVGAttrTraits_IsPointsArray(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_POINTS_ARRAY)
#define TSVGAttrTraits_IsPointsClose(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_POINTS_CLOSE)
#define TSVGAttrTraits_IsNoDefault(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_NO_DEFAULT)
#define TSVGAttrTraits_IsDefaultNone(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_DEFAULT_NONE)
#define TSVGAttrTraits_IsNoneCode(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_NONE_CODE)
#define TSVGAttrTraits_IsText(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_TEXT)
#define TSVGAttrTraits_IsShapePath(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_SHAPE_PATH)
#define TSVGAttrTraits_IsAnimatable(self) ((self)->fFlag & SLIM_SVG_ATTR_TRAITS_FLAG_ANIMATABLE)


static slim_int
slim_svg_attr_traits(slim_int in_elem_id, slim_int in_attr_id, TSVGAttrTraits* out_traits)
{
	
	TSVGAttrTraits_Clear(out_traits);

	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_viewport_fill_opacity:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET_INT(out_traits->fDefault.uNumber, 1);
		break;
	case SLIM_TKID_SVGAT_viewport_fill:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_PAINT;
		TPaintInfo_SetNone(&(out_traits->fDefault.uPaint));
		break;
	case SLIM_TKID_SVGAT_color:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_COLOR;
		out_traits->fDefault.uColor = SLIM_COLOR_BLACK;
		break;
	case SLIM_TKID_SVGAT_color_rendering:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_none;
		break;
	case SLIM_TKID_SVGAT_cx:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_cy:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_d:
		TSVGAttrTraits_SetAnimatable(out_traits);
		if (SLIM_TKID_SVGEL_path == in_elem_id) {
			TSVGAttrTraits_SetShapePath(out_traits);
		}
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_PATH;
		TFXPCode_SetEmpty(&(out_traits->fDefault.uPath));
		break;
	case SLIM_TKID_SVGAT_display:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_inline;
		break;
	case SLIM_TKID_SVGAT_focusable:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_auto;
		break;
	case SLIM_TKID_SVGAT_fill:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_PAINT;
		TPaintInfo_SetColor(&(out_traits->fDefault.uPaint), SLIM_COLOR_BLACK);
		break;
	case SLIM_TKID_SVGAT_fill_opacity:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET(out_traits->fDefault.uNumber, cSlim_fxp_one);
		break;
	case SLIM_TKID_SVGAT_fill_rule:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_nonzero;
		 break;
#if 0
	case SLIM_TKID_SVGAT_font:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN;
		break;
#endif
	case SLIM_TKID_SVGAT_font_family:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN;
		out_traits->fDefault.uOfflen.off = 0;
		out_traits->fDefault.uOfflen.len = 0;
		break;
	case SLIM_TKID_SVGAT_font_size:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_defaut_fontsize, SLIM_FXP_Q_UNIT_PX);
		break;
	case SLIM_TKID_SVGAT_font_size_adjust:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		TSVGAttrTraits_SetDefaultNone(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET(out_traits->fDefault.uNumber, cSlim_fxp_one);
		break;
	case SLIM_TKID_SVGAT_font_stretch:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_normal;
		break;
	case SLIM_TKID_SVGAT_font_style:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_normal;
		break;
	case SLIM_TKID_SVGAT_font_variant:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_normal;
		break;
	case SLIM_TKID_SVGAT_font_weight:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_normal;
		break;
	case SLIM_TKID_SVGAT_fx:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TSVGAttrTraits_SetAnimatable(out_traits);
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_fy:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TSVGAttrTraits_SetAnimatable(out_traits);
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_gradientTransform:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NONE;
		TSVGAttrTraits_SetNoDefault(out_traits);
		break;
	case SLIM_TKID_SVGAT_gradientUnits:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_objectBoundingBox;
		break;
	case SLIM_TKID_SVGAT_height:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_href:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN;
		out_traits->fDefault.uOfflen.off = out_traits->fDefault.uOfflen.len = -1;
		break;
	case SLIM_TKID_SVGAT_target:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN;
		out_traits->fDefault.uOfflen.off = out_traits->fDefault.uOfflen.len = -1;
		break;
	case SLIM_TKID_SVGAT_image_rendering:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_auto;
		break;
	case SLIM_TKID_SVGAT_ir:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_offset:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_opacity:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET(out_traits->fDefault.uNumber, cSlim_fxp_one);
		break;
	case SLIM_TKID_SVGAT_or:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_orientation:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN; /* ? */
		TSVGAttrTraits_SetNoDefault(out_traits);
		break;
	case SLIM_TKID_SVGAT_overflow:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_visible;
		break;
	case SLIM_TKID_SVGAT_path:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_PATH;
		TFXPCode_SetEmpty(&(out_traits->fDefault.uPath));
		break;
	case SLIM_TKID_SVGAT_pathLength:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		break;
	case SLIM_TKID_SVGAT_points:
		TSVGAttrTraits_SetShapePath(out_traits);
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_POINTS;
		TFXPCode_SetEmpty(&(out_traits->fDefault.uPath));
		break;
	case SLIM_TKID_SVGAT_preserveAspectRatio:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_PAR;
		TPreserveAspectRatio_Clear(&(out_traits->fDefault.uPar));
		break;
	case SLIM_TKID_SVGAT_r:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_radius:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_rx:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_ry:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_shape_rendering:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_auto;
		break;
	case SLIM_TKID_SVGAT_solid_color:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_COLOR;
		out_traits->fDefault.uColor = SLIM_COLOR_BLACK;
		break;
	case SLIM_TKID_SVGAT_solid_opacity:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET(out_traits->fDefault.uNumber, cSlim_fxp_one);
		break;
	case SLIM_TKID_SVGAT_spreadMethod:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_pad;
		break;
	case SLIM_TKID_SVGAT_stop_color:
		TSVGAttrTraits_SetProperty(out_traits);
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_COLOR;
		out_traits->fDefault.uColor = SLIM_COLOR_BLACK;
		break;
	case SLIM_TKID_SVGAT_stop_opacity:
		TSVGAttrTraits_SetProperty(out_traits);
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET(out_traits->fDefault.uNumber, cSlim_fxp_one);
		break;
	case SLIM_TKID_SVGAT_stroke:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_PAINT;
		TPaintInfo_SetNone(&out_traits->fDefault.uPaint);
		break;
	case SLIM_TKID_SVGAT_stroke_dasharray:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		TSVGAttrTraits_SetDefaultNone(out_traits);
		TSVGAttrTraits_SetPointsArray(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE;
		TFXPCode_SetEmpty(&(out_traits->fDefault.uPoints));
		break;
	case SLIM_TKID_SVGAT_stroke_dashoffset:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_stroke_linecap:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_butt;
		break;
	case SLIM_TKID_SVGAT_stroke_linejoin:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_miter;
		break;
	case SLIM_TKID_SVGAT_stroke_miterlimit:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET_INT(out_traits->fDefault.uNumber, 4);
		break;
	case SLIM_TKID_SVGAT_stroke_opacity:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_NUMBER;
		SLIM_FXP_SET(out_traits->fDefault.uNumber, cSlim_fxp_one);
		break;
	case SLIM_TKID_SVGAT_stroke_width:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_one, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_text_anchor:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_start;		
		break;
	case SLIM_TKID_SVGAT_text_rendering:
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_auto;
		break;
	case SLIM_TKID_SVGAT_textLength:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TSVGAttrTraits_SetNoDefault(out_traits);
		break;
	case SLIM_TKID_SVGAT_title:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN;
		out_traits->fDefault.uOfflen.off = out_traits->fDefault.uOfflen.len = -1;
		break;
	case SLIM_TKID_SVGAT_viewBox:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_RECT;
		TSVGAttrTraits_SetNoDefault(out_traits);
		break;
	case SLIM_TKID_SVGAT_visibility:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_visible;
		break;
	case SLIM_TKID_SVGAT_width:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);		
		break;
#if 0
	case SLIM_TKID_SVGAT_widths: /* what this is? */
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN; 
		out_traits->fDefault.uOfflen.off = out_traits->fDefault.uOfflen.len = -1;
		break;
#endif
	case SLIM_TKID_SVGAT_x1:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);		
		break;
	case SLIM_TKID_SVGAT_x2:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_y1:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_y2:
		TSVGAttrTraits_SetAnimatable(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
		TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
		break;
	case SLIM_TKID_SVGAT_x:
	case SLIM_TKID_SVGAT_y:
	case SLIM_TKID_SVGAT_dx:
	case SLIM_TKID_SVGAT_dy:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_tspan:
			TSVGAttrTraits_SetAnimatable(out_traits);
			TSVGAttrTraits_SetPointsArray(out_traits);
			TSVGAttrTraits_SetNoDefault(out_traits);
			TSVGAttrTraits_SetText(out_traits);
			out_traits->fValueType = SLIM_SVG_VALUE_TYPE_POINTS;
			break;
		default:
			TSVGAttrTraits_SetAnimatable(out_traits);
			out_traits->fValueType = SLIM_SVG_VALUE_TYPE_QUANTITY;
			TFXPQuantity_Set(&(out_traits->fDefault.uQuantity), cSlim_fxp_zero, SLIM_FXP_Q_UNIT_NONE);
			break;
		}
		break;
	case SLIM_TKID_SVGAT_rotate:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_tspan:
			TSVGAttrTraits_SetAnimatable(out_traits);
			TSVGAttrTraits_SetPointsArray(out_traits);
			TSVGAttrTraits_SetNoDefault(out_traits);
			TSVGAttrTraits_SetText(out_traits);
			out_traits->fValueType = SLIM_SVG_VALUE_TYPE_POINTS;
			break;
		default:
			TSVGAttrTraits_SetAnimatable(out_traits);
			out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
			out_traits->fDefault.uID = SLIM_TKID_SVGKW_auto;
			break;
		}
		break;
	case SLIM_TKID_SVGAT_zoomAndPan:
		TSVGAttrTraits_SetAnimatable(out_traits);
		TSVGAttrTraits_SetProperty(out_traits);
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_SYMBOL;
		out_traits->fDefault.uID = SLIM_TKID_SVGKW_magnify;
		break;
	default:
		out_traits->fValueType = SLIM_SVG_VALUE_TYPE_OFFLEN;
		out_traits->fDefault.uOfflen.off = out_traits->fDefault.uOfflen.len = -1;
		break;
	}

	return SLIM_E_OK;
}

slim_int
slim_svg_value_type(slim_int in_elem_id, slim_int in_attr_id)
{
	TSVGAttrTraits traits;
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	return traits.fValueType;
}

void
slim_svg_default_value(slim_int in_elem_id, slim_int in_attr_id, TSVGValue* out_val)
{
	TSVGAttrTraits traits;
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	*out_val = traits.fDefault;
}

slim_bool
slim_svg_is_attr_animatable(slim_int in_elem_id, slim_int in_attr_id)
{
	TSVGAttrTraits traits;
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	return TSVGAttrTraits_IsAnimatable(&traits);
}

slim_bool
slim_svg_is_attr_animatable_attr(slim_int in_elem_id, slim_int in_attr_id)
{
	TSVGAttrTraits traits;
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	return (!TSVGAttrTraits_IsProperty(&traits)) && TSVGAttrTraits_IsAnimatable(&traits);
}

slim_bool
slim_svg_is_attr_animatable_prop(slim_int in_elem_id, slim_int in_attr_id)
{
	TSVGAttrTraits traits;
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	return TSVGAttrTraits_IsProperty(&traits) && TSVGAttrTraits_IsAnimatable(&traits);
}

slim_bool
slim_svg_is_attr_property(slim_int in_elem_id, slim_int in_attr_id)
{
	TSVGAttrTraits traits;
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	return TSVGAttrTraits_IsProperty(&traits);
}

slim_bool
TSVGDocument_IsInherit(TSVGDocument* self, TSVGBox *in_box, slim_int in_attr_id)
{
	slim_char *s;
	slim_int   len;
	slim_char *contstr;
	slim_bool ok;
	slim_int attr_off, attr_len, elem_id, err;
	TSVGAttrTraits traits;

	elem_id = TSVGBox_ElementID(in_box);
	err = slim_svg_attr_traits(elem_id, in_attr_id, &traits);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TSVGDocument_FindAttributeByTKID(self, in_box, in_attr_id, &attr_off, &attr_len);
	if (!ok) {
		return slim_false;
	}

	contstr = TSVGDocument_LockContentString(self, 0);
	s    = contstr + attr_off;
	len  = attr_len;
	slim_ss_zapwhite(&s, &len);

	if (TSVGAttrTraits_IsProperty(&traits) &&
		slim_ss_streq_cs(s, len, SLIM_T("inherit"))) {
		TSVGDocument_UnlockContentString(self);
		return slim_true;
	}
	TSVGDocument_UnlockContentString(self);

	return slim_false;
}

static slim_int
TSVGDocument_ReadPaint(TSVGDocument* self, slim_char* in_val_s, slim_int in_val_len, TPaintInfo* out_paint)
{
	slim_int   err;
	TColor     color;
	slim_char* url_s;
	slim_int   url_len;
	slim_bool  paint_current, paint_inherit, paint_color, paint_url;

	err = slim_svg_read_paint(in_val_s, in_val_len, &paint_current, &paint_inherit, &paint_color, &paint_url, &url_s, &url_len, &color);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (paint_current) {
		TPaintInfo_SetContext(out_paint);
	} else if (paint_url) {
		slim_pix box, ref;

		box = ref = slim_pix_nil;

		if (0 < url_len && SLIM_C('#') == url_s[0]) {
			SLIM_SS_INC(url_s, url_len);
			box = TSVGDocument_FindElementByID(self, url_s, url_len);
		}

		if (box) {
			TSVGBox* elm;

			elm = TSVGDocument_LockBox(self, box);
			switch (TSVGBox_ElementID(elm)) {
			case SLIM_TKID_SVGEL_linearGradient:
			case SLIM_TKID_SVGEL_radialGradient:
				ref = TSVGBox_EditorElement(elm);
				break;
			default:
				SLIM_SVG_TRACE();
				break;
			}
			TSVGDocument_UnlockBox(self, box);
		} else {
			SLIM_SVG_TRACE();
		}

		if (ref) {
			TPaintInfo_SetRef(out_paint, ref);
		} else {
			if (paint_color) {
				TPaintInfo_SetColor(out_paint, color);
			} else {
				SLIM_SVG_TRACE();
				TPaintInfo_SetColor(out_paint, SLIM_COLOR_BLACK);
			}
		}

	} else if (paint_color) {
		TPaintInfo_SetColor(out_paint, color);
	} else {
		TPaintInfo_SetNone(out_paint);
	}
	
	return SLIM_E_OK;
}

slim_int
TSVGDocument_ReadViewportInfo(TSVGDocument* in_doc, TSVGBox* in_box, TViewportInfo* out_info)
{
	/* TODO: lookup side effect */
	return TSVGDocument_GetAttrs_ViewportInfo(in_doc, in_box, out_info, slim_nil);
}

static slim_int
SVGDocument_ReadPointsAT(TSVGAttrTraits* in_traits, TFXPCodeBuilder* in_builder, slim_char* in_s, slim_int in_len, slim_int* out_of)
{
	slim_int err;

	if (TSVGAttrTraits_IsPointsArray(in_traits)) {
		err = TFXPCodeBuilder_AppendItem(in_builder, SLIM_FXP_CODE_ARRAY, 0);
		if (SLIM_E_OK != err) {
			return err;
		}
	} else {
		err = TFXPCodeBuilder_AppendItem(in_builder, SLIM_FXP_CODE_PATH_M, 0);
		if (SLIM_E_OK != err) {
			return err;
		}
	}
		
	err = slim_svg_read_points(in_s, in_len, in_builder, out_of);
	if (SLIM_E_OK != err) {
		return err;
	}

	if (TSVGAttrTraits_IsPointsClose(in_traits)) {
		err = TFXPCodeBuilder_AppendItem(in_builder, SLIM_FXP_CODE_PATH_Z, 0);
		if (SLIM_E_OK != err) {
			return err;
		}
	}

	return SLIM_E_OK;
}

static slim_int
TSVGDocument_ReadValueATSS(TSVGDocument *self, TSVGAttrTraits *in_traits, slim_char *in_s, slim_int in_len,  TSVGValue* out_val, slim_int *out_of)
{
	TFXPCodeBuilder builder;
	TSVGKeywordInfo* info;
	slim_int       err;
	TFXPCodeClass* ccls;
	TFXPRect rect;
	slim_int   of;

	ccls = TSVGDocument_CodeClass(self);
	err = SLIM_E_OK;

	SLIM_ASSERT(in_traits->fValueType != SLIM_SVG_VALUE_TYPE_OFFLEN);

	if (out_of)
		*out_of = 0;

	/* TODO: Ugh: The value "inherit" does not work */
	if (TSVGAttrTraits_IsProperty(in_traits) &&
		slim_ss_streq_cs(in_s, in_len, SLIM_T("inherit"))) {
		(*out_val) = in_traits->fDefault;
		return SLIM_E_OK;
	}

	/* "none" specify default in some case ...*/
	if (TSVGAttrTraits_IsDefaultNone(in_traits) &&
		slim_ss_streq_cs(in_s, in_len, SLIM_T("none"))) {
		(*out_val) = in_traits->fDefault;
		return SLIM_E_OK;
	}

	switch (in_traits->fValueType) {
	case SLIM_SVG_VALUE_TYPE_PAINT:
		err = TSVGDocument_ReadPaint(self, in_s, in_len, &(out_val->uPaint));
		break;
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
		info = SVGKeywordInfo_CaseFindSS(in_s, in_len);
		if (info) {
			out_val->uID = info->fBase.fID;
			err = SLIM_E_OK;
		} else {
			err = SLIM_E_INVAL;
		}
		break;
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		err = slim_svg_read_number(in_s, in_len, &(out_val->uNumber), &of);
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		err = slim_svg_read_color(in_s, in_len, &(out_val->uColor), out_of);
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		err = slim_svg_read_quantity(in_s, in_len, &(out_val->uQuantity), out_of);
		break;
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
	case SLIM_SVG_VALUE_TYPE_POINTS:
		TFXPCodeBuilder_Initialize(&builder, ccls, &(out_val->uPoints));
		err = SVGDocument_ReadPointsAT(in_traits, &builder, in_s, in_len, out_of);
		TFXPCodeBuilder_Finalize(&builder);
		break;
	case SLIM_SVG_VALUE_TYPE_PATH:
		TFXPCodeBuilder_Initialize(&builder, ccls, &(out_val->uPath));
		err = slim_svg_read_path(in_s, in_len, &builder, out_of);
		TFXPCodeBuilder_Finalize(&builder);
		break;
	case SLIM_SVG_VALUE_TYPE_RECT:
		TFXPCodeBuilder_Initialize(&builder, ccls, &(out_val->uRect));
		err = slim_svg_read_fxprect(in_s, in_len, &rect, out_of);
		if (SLIM_E_OK != err)
			goto rect_finish;
		err = slim_svg_build_fxprect_code(&rect, &builder);
	rect_finish:
		TFXPCodeBuilder_Finalize(&builder);
		break;
	case SLIM_SVG_VALUE_TYPE_PAR:
		err = slim_svg_read_preserve_aspect_ratio(in_s, in_len, &(out_val->uPar));
		break;
	case SLIM_SVG_VALUE_TYPE_REF:
	case SLIM_SVG_VALUE_TYPE_MOTION:
		SLIM_ASSERT(slim_false);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

	return err;
}

slim_int
TSVGDocument_ReadValueSS(TSVGDocument *self, slim_int in_attr_id, slim_int in_elem_id, slim_char *in_s, slim_int in_len,  TSVGValue* out_val, slim_int *out_of)
{
	TSVGAttrTraits traits;
	slim_char* s;
	slim_int   len;

	s    = in_s;
	len  = in_len;
	slim_ss_zapwhite(&s, &len);

	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	return TSVGDocument_ReadValueATSS(self, &traits, s, len, out_val, out_of);
}

slim_int
TSVGDocument_ReadValueAT(TSVGDocument* self, TSVGAttrTraits* in_traits, slim_char* in_contstr, slim_int in_off, slim_int in_len, TSVGValue* out_val, slim_int *out_of)
{
	slim_int       err;
	slim_char* s;
	slim_int   len;

	s    = in_contstr + in_off;
	len  = in_len;
	slim_ss_zapwhite(&s, &len);
	err = SLIM_E_OK;

	if (out_of)
		*out_of = 0;

	/* TODO: Ugh: The value "inherit" does not work */
	if (TSVGAttrTraits_IsProperty(in_traits) &&
		slim_ss_streq_cs(s, len, SLIM_T("inherit"))) {
		(*out_val) = in_traits->fDefault;
		return SLIM_E_OK;
	}

	/* "none" specify default in some case ...*/
	if (TSVGAttrTraits_IsDefaultNone(in_traits) &&
		slim_ss_streq_cs(s, len, SLIM_T("none"))) {
		(*out_val) = in_traits->fDefault;
		return SLIM_E_OK;
	}

	if (in_traits->fValueType == SLIM_SVG_VALUE_TYPE_OFFLEN) {
		SLIM_SVG_OFFLEN_SET(out_val->uOfflen, in_off, len);
	} else {
		err = TSVGDocument_ReadValueATSS(self, in_traits, s, len, out_val, out_of);
	}
	SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

	return err;
}

slim_int
TSVGDocument_ReadValue(TSVGDocument* self, slim_int in_attr_id, slim_int in_elem_id, slim_int in_off, slim_int in_len, TSVGValue* out_val, slim_int *out_of)
{
	slim_int err;
	slim_char* contstr;
	TSVGAttrTraits traits;

	contstr = TSVGDocument_LockContentString(self, 0);
	slim_svg_attr_traits(in_elem_id, in_attr_id, &traits);
	err =  TSVGDocument_ReadValueAT(self, &traits, contstr, in_off, in_len, out_val, out_of);
	TSVGDocument_UnlockContentString(self);

	return err;
}

static slim_bool
TSVGDocument_FindAncesterFontWeight(TSVGDocument* self, slim_pix in_bpix, TSVGValue *out_val)
{
	slim_char *contstr;
	slim_int attr_off, attr_len, elem_id, err;
	TSVGAttrTraits traits;
	TSVGBox *box;
	slim_pix parent_pix, root;

	parent_pix = TSVGDocument_ParentItem(self, in_bpix);
	if (slim_pix_nil == parent_pix) {
		return slim_false;
	}

	root = TSVGDocument_Root(self);
	while (root != parent_pix) {
		box = TSVGDocument_LockBox(self, parent_pix);
		if (TSVGDocument_FindAttributeByTKID(self, box, SLIM_TKID_SVGAT_font_weight, &attr_off, &attr_len)) {
			elem_id = TSVGBox_ElementID(box);
			err = slim_svg_attr_traits(elem_id, SLIM_TKID_SVGAT_font_weight, &traits);
			if (SLIM_E_OK != err) {
				TSVGDocument_UnlockBox(self, parent_pix);
				SLIM_SVG_TRACE();
				return slim_false;
			}

			contstr = TSVGDocument_LockContentString(self, 0);
			err = TSVGDocument_ReadValueAT(self, &traits, contstr, attr_off, attr_len, out_val, slim_nil);
			TSVGDocument_UnlockContentString(self);
			TSVGDocument_UnlockBox(self, parent_pix);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				return slim_false;
			}
			return slim_true;
		}
		TSVGDocument_UnlockBox(self, parent_pix);
		parent_pix = TSVGDocument_ParentItem(self, parent_pix);
	}

	return slim_false;
}

void
TSVGDocument_ProcessBolder(TSVGDocument* self, slim_pix in_bpix, TSVGValue *out_val)
{
	slim_bool ok;

	ok = TSVGDocument_FindAncesterFontWeight(self, in_bpix, out_val);
	if (ok) {
		switch(out_val->uID) {
		case SLIM_TKID_SVGKW_normal:
			out_val->uID = SLIM_TKID_SVGKW_500;
			return;
		case SLIM_TKID_SVGKW_bold:
			out_val->uID = SLIM_TKID_SVGKW_800;
			return;
		case SLIM_TKID_SVGKW_100:
			out_val->uID = SLIM_TKID_SVGKW_200;
			return;
		case SLIM_TKID_SVGKW_200:
			out_val->uID = SLIM_TKID_SVGKW_300;
			return;
		case SLIM_TKID_SVGKW_300:
			out_val->uID = SLIM_TKID_SVGKW_400;
			return;
		case SLIM_TKID_SVGKW_400:
			out_val->uID = SLIM_TKID_SVGKW_500;
			return;
		case SLIM_TKID_SVGKW_500:
			out_val->uID = SLIM_TKID_SVGKW_600;
			return;
		case SLIM_TKID_SVGKW_600:
			out_val->uID = SLIM_TKID_SVGKW_700;
			return;
		case SLIM_TKID_SVGKW_700:
			out_val->uID = SLIM_TKID_SVGKW_800;
			return;
		case SLIM_TKID_SVGKW_800:
			out_val->uID = SLIM_TKID_SVGKW_900;
			return;
		case SLIM_TKID_SVGKW_900:
			out_val->uID = SLIM_TKID_SVGKW_900;
			return;
		case SLIM_TKID_SVGKW_lighter:
		case SLIM_TKID_SVGKW_bolder:
		default:
			SLIM_SVG_TRACE();
			return;
		}			
	} else {
		out_val->uID = SLIM_TKID_SVGKW_500;
	}
}

void
TSVGDocument_ProcessLighter(TSVGDocument* self, slim_pix in_bpix, TSVGValue *out_val)
{
	slim_bool ok;

	ok = TSVGDocument_FindAncesterFontWeight(self, in_bpix, out_val);
	if (ok) {
		switch(out_val->uID) {
		case SLIM_TKID_SVGKW_normal:
			out_val->uID = SLIM_TKID_SVGKW_300;
			return;
		case SLIM_TKID_SVGKW_bold:
			out_val->uID = SLIM_TKID_SVGKW_600;
			return;
		case SLIM_TKID_SVGKW_100:
			out_val->uID = SLIM_TKID_SVGKW_100;
			return;
		case SLIM_TKID_SVGKW_200:
			out_val->uID = SLIM_TKID_SVGKW_100;
			return;
		case SLIM_TKID_SVGKW_300:
			out_val->uID = SLIM_TKID_SVGKW_200;
			return;
		case SLIM_TKID_SVGKW_400:
			out_val->uID = SLIM_TKID_SVGKW_300;
			return;
		case SLIM_TKID_SVGKW_500:
			out_val->uID = SLIM_TKID_SVGKW_400;
			return;
		case SLIM_TKID_SVGKW_600:
			out_val->uID = SLIM_TKID_SVGKW_500;
			return;
		case SLIM_TKID_SVGKW_700:
			out_val->uID = SLIM_TKID_SVGKW_600;
			return;
		case SLIM_TKID_SVGKW_800:
			out_val->uID = SLIM_TKID_SVGKW_700;
			return;
		case SLIM_TKID_SVGKW_900:
			out_val->uID = SLIM_TKID_SVGKW_800;
			return;
		case SLIM_TKID_SVGKW_lighter:
		case SLIM_TKID_SVGKW_bolder:
		default:
			SLIM_SVG_TRACE();
			return;
		}			
	} else {
		out_val->uID = SLIM_TKID_SVGKW_300;
	}
}

static void
SVGDocument_TextPositionReadValue(TTextPosition* in_pos, slim_int in_attr_id, TSVGValue* out_val)
{
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_x:
		out_val->uPoints = in_pos->fX;
		break;
	case SLIM_TKID_SVGAT_y:
		out_val->uPoints = in_pos->fY;
		break;
	case SLIM_TKID_SVGAT_dx:
		out_val->uPoints = in_pos->fDX;
		break;
	case SLIM_TKID_SVGAT_dy:
		out_val->uPoints = in_pos->fDY;
		break;
	case SLIM_TKID_SVGAT_rotate:
		out_val->uPoints = in_pos->fRotate;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_int
TSVGDocument_OriginalValue(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id, TSVGValue *out_val, slim_bool* out_given)
{
	slim_int err;
	slim_int elem_id;
	slim_int attr_off;
	slim_int attr_len;
	slim_char* contstr;
	TSVGAttrTraits traits;
	
	elem_id = TSVGBox_ElementID(in_box);
	err = slim_svg_attr_traits(elem_id, in_attr_id, &traits);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	
	if (TSVGAttrTraits_IsText(&traits)) {
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_TEXT == TSVGBox_BoxType(in_box));
		SVGDocument_TextPositionReadValue(&(in_box->uText.fPosition), in_attr_id, out_val);
		return SLIM_E_OK;
	}

	if (TSVGAttrTraits_IsShapePath(&traits)) {
		SLIM_ASSERT(SLIM_SVG_BOX_TYPE_SHAPE == TSVGBox_BoxType(in_box));
		TSVGDocument_GetAttrs_Path(self, in_box, &(out_val->uPath));
		return SLIM_E_OK;
	}

	/*
	 * TODO: 
	 * guard from unexpected memory growing that is caused by ReadValueAT()
	 * candaites: attributes that use TFXPCode
	 * - viewBox, stroke-dasharray
	 */

	if(TSVGDocument_FindAttributeByTKID(self, in_box, in_attr_id, &attr_off, &attr_len)){
		*out_given = slim_true;
		contstr = TSVGDocument_LockContentString(self, 0);
		err = TSVGDocument_ReadValueAT(self, &traits, contstr, attr_off, attr_len, out_val, slim_nil);
		TSVGDocument_UnlockContentString(self);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	} else {
		*out_given = slim_false;
		slim_svg_default_value(elem_id, in_attr_id, out_val);
		/* how care ? */
		SLIM_SVG_TRACE_IF(TSVGAttrTraits_IsDefaultNone(&traits)); 
	}

	return err;
}

slim_int
TSVGDocument_BoxOriginalValue(TSVGDocument *self, slim_pix in_pix, slim_int in_attr_id, TSVGValue *out_val)
{
	slim_int err;
	TSVGBox* box;
	slim_bool given;

	box = TSVGDocument_LockBox(self, in_pix);
	err = TSVGDocument_OriginalValue(self, box, in_attr_id, out_val, &given);
	TSVGDocument_UnlockBox(self, in_pix);

	return err;
}

slim_int
TSVGDocument_BoxSideEffectValue(TSVGDocument *self, slim_pix in_pix, slim_int in_attr_id, TSVGValue *out_val)
{
	slim_int err;
	TSVGBox* box;

	box = TSVGDocument_LockBox(self, in_pix);
	err = TSVGDocument_SideEffectValue(self, box, in_attr_id, out_val);
	TSVGDocument_UnlockBox(self, in_pix);

	return err;
}



static slim_pix
TSVGDocument_SideEffectItem(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id)
{
	TSideEffectClass *secls;
	TSideEffect *se;
	slim_pix seipix;
	slim_int type;

	secls = TSVGDocument_SEClass(self);
	se = TSVGBox_SideEffect(in_box);
	type = SideEffect_ItemType(TSVGBox_ElementID(in_box), in_attr_id);
	seipix = TSideEffect_LookUpSEItem(secls, se, type, in_attr_id);

	return seipix;
}

slim_int
TSVGDocument_CurrentValue(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id, TSVGValue *out_val, slim_bool *out_given)
{
	slim_pix seipix;

	seipix = TSVGDocument_SideEffectItem(self, in_box, in_attr_id);
	if(slim_pix_nil != seipix){
		*out_given = slim_true;
		return TSVGDocument_SideEffectValue(self, in_box, in_attr_id, out_val);
	}else {
		return TSVGDocument_OriginalValue(self, in_box, in_attr_id, out_val, out_given);
	}

}

slim_int
TSVGDocument_BoxCurrentValue(TSVGDocument *self, slim_pix in_pix, slim_int in_attr_id, TSVGValue *out_val, slim_bool *out_given)
{

	slim_int err;
	TSVGBox* box;

	box = TSVGDocument_LockBox(self, in_pix);
	err = TSVGDocument_CurrentValue(self, box, in_attr_id, out_val, out_given);
	TSVGDocument_UnlockBox(self, in_pix);

	return err;
}

static slim_int
TSVGDocument_GetOriginalFS(TSVGDocument *self, TSVGBox *in_box, slim_int in_attr_id, TFixedString *out_fs)
{
	slim_char *s;
	slim_int err;
	slim_offlen offlen;

	if ( SLIM_TKID_SVGAT_xlink_href == in_attr_id  ||
		 SLIM_TKID_SVGAT_href == in_attr_id ) {
		err = TSVGDocument_ReadOriginalHRef(self, in_box, &offlen);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(SLIM_E_NOTFOUND == err);
			*out_fs = FixedString_NewSS(SLIM_T(""), 0); /* default value */
			if (*out_fs == slim_nil){
				SLIM_SVG_TRACE();
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
	} else {
		SLIM_ASSERT(in_attr_id == SLIM_TKID_SVGAT_target);
		err = TSVGDocument_ReadOriginalTarget(self, in_box, &offlen);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(SLIM_E_NOTFOUND == err);
			*out_fs = FixedString_NewSS(SLIM_T("_self"), 5); /* default value */
			if (*out_fs == slim_nil){
				SLIM_SVG_TRACE();
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
	}

	s = TSVGDocument_LockContentString(self, offlen.off);
	*out_fs = FixedString_NewSS(s, offlen.len);
	TSVGDocument_UnlockContentString(self);
	if (*out_fs == slim_nil){
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TSVGDocument_GetCurrentFS(TSVGDocument *self, TSVGBox *in_box, slim_int in_attr_id, slim_pix in_seitem_pix, TFixedString *out_fs)
{
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	if (in_seitem_pix) {
		secls = TSVGDocument_SEClass(self);
		se = TSVGBox_SideEffect(in_box);

		item = TSideEffect_LockItem(secls, se, in_seitem_pix);
		SLIM_ASSERT(item->uOfflen.fCurrentString);
		*out_fs = FixedString_NewFS(item->uOfflen.fCurrentString);
		TSideEffect_UnlockItem(secls, se, in_seitem_pix);
		if (*out_fs == slim_nil){
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}

		return SLIM_E_OK;
	}

	return TSVGDocument_GetOriginalFS(self, in_box, in_attr_id, out_fs);
}

static slim_int
TSVGDocument_GetSideEffectTextTS(TSVGDocument *self, slim_pix in_se_pix, TString *out_ts)
{
	TSideEffectItem* item;
	TSideEffectClass* secls;
	slim_char *s;
	TString ts;

	secls = TSVGDocument_SEClass(self);

	item = SideEffect_LockItem(secls, in_se_pix);
	SLIM_ASSERT(SLIM_SVG_SEITEM_TYPE_OFFLEN == item->uBase.fType);
	SLIM_ASSERT(0 <= item->uOfflen.fCurrent.off && 0 <= item->uOfflen.fCurrent.len);

	s = TSVGDocument_LockContentString(self, item->uOfflen.fCurrent.off);
	ts = String_NewSS(s, item->uOfflen.fCurrent.len);
	TSVGDocument_UnlockContentString(self);

	SideEffect_UnlockItem(secls, in_se_pix);

	if (!ts){
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	*out_ts = ts;
	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetOriginalTextTS(TSVGDocument *self, slim_pix in_bpix, TString *out_str)
{
	TSVGBox *box;
	slim_int elem_id, off, len, id;
	TString ts;
	slim_pix cont_pix;
	TStringFormatCookie cookie;
	slim_char *s;
	slim_bool ok;

	elem_id = TSVGDocument_BoxElementID(self, in_bpix);
	SLIM_ASSERT(SLIM_TKID_SVGEL_text == elem_id);

	ts = String_NewCS(SLIM_T(""));
	if (!ts) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TString_ContinueFormat(ts, &cookie, 0);

	cont_pix = TSVGDocument_FirstChild(self, in_bpix);
	while (slim_pix_nil != cont_pix) {
		id = TSVGDocument_BoxTypeID(self, cont_pix);
		if (SLIM_OUTLINE_TYPEID_TEXT != id) {
			goto finish;	
		}

		box = TSVGDocument_LockBox(self, cont_pix);
		off = TSVGBox_StringOffset(box);
		s   = TSVGDocument_LockContentString(self, off);
		len = TSVGBox_StringLength(box);
		ok = TString_FormatSS(ts, &cookie, s, len);
		TSVGDocument_UnlockContentString(self);
		TSVGDocument_UnlockBox(self, cont_pix);
		if (!ok) {
			SLIM_SVG_TRACE();
			TString_EndFormat(ts, &cookie);
			TString_Delete(ts);
			*out_str = slim_nil;
			return SLIM_E_NOMEM;
		}

		cont_pix = TSVGDocument_NextItem(self, cont_pix);
	}

 finish:
	TString_EndFormat(ts, &cookie);
	*out_str = ts;
	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetCurrentTextTS(TSVGDocument *self, slim_pix in_bpix, TString *out_str)
{
	slim_int elem_id;
	TSVGBox *box;
	slim_pix seitem_pix;

	elem_id = TSVGDocument_BoxElementID(self, in_bpix);
	SLIM_ASSERT(SLIM_TKID_SVGEL_text == elem_id);

	box = TSVGDocument_LockBox(self, in_bpix);
	seitem_pix = TSVGDocument_LookUpSEItem(self, box, SLIM_TKID_SVGAT_text);
	TSVGDocument_UnlockBox(self, in_bpix);

	if (slim_pix_nil != seitem_pix) {
		return TSVGDocument_GetSideEffectTextTS(self, seitem_pix, out_str);
	} else {
		return TSVGDocument_GetOriginalTextTS(self, in_bpix, out_str);
	}
}

static slim_int
TSVGDocument_GetOriginalHRefFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs)
{
	return TSVGDocument_GetOriginalFS(self, in_box, SLIM_TKID_SVGAT_xlink_href, out_fs);
}

slim_int
TSVGDocument_GetCurrentHRefFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs)
{
	slim_pix item_pix;

	item_pix = TSVGDocument_LookUpSEItem(self, in_box, SLIM_TKID_SVGAT_href);
	if (!item_pix) {
		item_pix = TSVGDocument_LookUpSEItem(self, in_box, SLIM_TKID_SVGAT_xlink_href);
	}
	return TSVGDocument_GetCurrentFS(self, in_box, SLIM_TKID_SVGAT_xlink_href, item_pix, out_fs);
}

slim_int
TSVGDocument_BoxGetOriginalHRefFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs)
{
	TSVGBox *box;
	slim_int err;

	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_GetOriginalHRefFS(self, box, out_fs);
	TSVGDocument_UnlockBox(self, in_bpix);
	return err;
}

slim_int
TSVGDocument_BoxGetCurrentHRefFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs)
{
	TSVGBox *box;
	slim_int err;

	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_GetCurrentHRefFS(self, box, out_fs);
	TSVGDocument_UnlockBox(self, in_bpix);
	return err;
}

slim_int
TSVGDocument_GetOriginalTargetFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs)
{
	return TSVGDocument_GetOriginalFS(self, in_box, SLIM_TKID_SVGAT_target, out_fs);
}

slim_int
TSVGDocument_BoxGetOriginalTargetFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs)
{
	TSVGBox *box;
	slim_int err;

	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_GetOriginalTargetFS(self, box, out_fs);
	TSVGDocument_UnlockBox(self, in_bpix);
	return err;
}

slim_int
TSVGDocument_GetCurrentTargetFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs)
{
	slim_pix item_pix;

	item_pix = TSVGDocument_LookUpSEItem(self, in_box, SLIM_TKID_SVGAT_target);
	return TSVGDocument_GetCurrentFS(self, in_box, SLIM_TKID_SVGAT_target, item_pix, out_fs);
}

slim_int
TSVGDocument_BoxGetCurrentTargetFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs)
{
	TSVGBox *box;
	slim_int err;

	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_GetCurrentTargetFS(self, box, out_fs);
	TSVGDocument_UnlockBox(self, in_bpix);
	return err;
}

static slim_int
TSVGDocument_GetAttrs_Observer(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_offlen)
{
	slim_bool ok;

	ok = TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_observer, &(out_offlen->off), &(out_offlen->len));
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetOriginalObserverFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs)
{
	slim_char *s;
	slim_int err;
	slim_offlen offlen;

	err = TSVGDocument_GetAttrs_Observer(self, in_box, &offlen);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE_IF(err != SLIM_E_NOTFOUND);
		return err;
	}
	s = TSVGDocument_LockContentString(self, offlen.off);
	*out_fs = FixedString_NewSS(s, offlen.len);
	TSVGDocument_UnlockContentString(self);
	if (*out_fs == slim_nil){
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGDocument_GetAttrs_Handler(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_offlen)
{
	slim_bool ok;

	ok = TSVGDocument_FindAttributeByTKID(self, in_box, SLIM_TKID_SVGAT_handler, &(out_offlen->off), &(out_offlen->len));
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

slim_int
TSVGDocument_GetOriginalHandlerFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs)
{
	slim_char *s;
	slim_int err;
	slim_offlen offlen;

	err = TSVGDocument_GetAttrs_Handler(self, in_box, &offlen);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE_IF(err != SLIM_E_NOTFOUND);
		return err;
	}
	s = TSVGDocument_LockContentString(self, offlen.off);
	*out_fs = FixedString_NewSS(s, offlen.len);
	TSVGDocument_UnlockContentString(self);
	if (*out_fs == slim_nil){
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
SVGDocument_ConvertCodeToRect(TFXPCode* in_code, TFXPCodeClass* in_ccls, TFXPRect* out_rect)
{
	slim_bool ok;
	TFXPCodeIterator iter;
	slim_fxp* p;
	slim_int len;
	
	TFXPCodeIterator_Initialize(&iter, in_ccls, in_code);
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TFXPCodeIterator_ItemType(&iter) == SLIM_FXP_CODE_PATH_M);
	p   = TFXPCodeIterator_Param(&iter);
	len = TFXPCodeIterator_ParamLength(&iter);
	SLIM_ASSERT(4 == len);
	out_rect->fX = p[0];
	out_rect->fY = p[1];
	out_rect->fWidth = p[2];
	out_rect->fHeight = p[3];
	TFXPCodeIterator_Finalize(&iter);

	return SLIM_E_OK;
}


slim_int
TSVGDocument_ReadCurrentViewbox(TSVGDocument *self, TSVGBox *in_box, TFXPRect *out_rect, TSVGIgnoreCount* inout_ignore)
{
	slim_int err;
	TFXPCodeClass* ccls;
	TFXPRect rect;
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItemByType(self, in_box, SLIM_SVG_SEITEM_TYPE_VIEWBOX);
	if (slim_pix_nil == item_pix) 
		return TSVGDocument_ReadOriginalViewbox(self, in_box, out_rect, inout_ignore);

	secls = TSVGDocument_SEClass(self);
	se = TSVGBox_SideEffect(in_box);
	
	item = TSideEffect_LockItem(secls, se, item_pix);

	ccls  = TSVGDocument_CodeClass(self);
	err = SVGDocument_ConvertCodeToRect(&(item->uViewbox.fCurrent), ccls, &rect);

	TSideEffect_UnlockItem(secls, se, item_pix);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	*out_rect = rect;
	return SLIM_E_OK;
}


slim_int
TSVGDocument_ReadCurrentViewportInfo(TSVGDocument* self, TSVGBox* in_box, TViewportInfo* out_info, TSVGIgnoreCount* inout_ignore)
{
	slim_int err;

	err = TSVGDocument_ReadViewportInfo(self, in_box, out_info);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	/* 
	 * overwrite original value with current value
	 * TODO: 
	 * - read other current viewport related prperties
	 */
	err = TSVGDocument_ReadCurrentRectInfo(self, in_box, &(out_info->fPort), inout_ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	err = TSVGDocument_ReadCurrentViewbox(self, in_box, &(out_info->fViewBox), inout_ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return err;
}

slim_int
TSVGDocument_ReadOriginalTransform(TSVGDocument *self, TSVGBox *in_box, TFXPTransform *out_trans)
{
	slim_int err;
	TFXPCodeClass* ccls;

	ccls = TSVGDocument_CodeClass(self);

	if (!TFXPCode_IsEmpty(TSVGBox_Transform(in_box))) {
		TFXPTransform_SetIdentity(out_trans);
		err = TransformBuilder_Build(ccls, TSVGBox_Transform(in_box), out_trans);
	}else{
		TFXPTransform_SetIdentity(out_trans);
		err = SLIM_E_OK;
	}

	return err;
}

slim_int
TSVGDocument_ReadCurrentTransform(TSVGDocument *self, TSVGBox *in_box, TFXPTransform *out_trans)
{
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItemByType(self, in_box, SLIM_SVG_SEITEM_TYPE_TRANSFORM);
	if (slim_pix_nil == item_pix) 
		return TSVGDocument_ReadOriginalTransform(self, in_box, out_trans);

	secls = TSVGDocument_SEClass(self);
	se = TSVGBox_SideEffect(in_box);

	item = TSideEffect_LockItem(secls, se, item_pix);
	*out_trans = item->uTransform.fCurrent;
	TSideEffect_UnlockItem(secls, se, item_pix);

	return SLIM_E_OK;
}

slim_int
TSVGDocument_ViewportFill_Attr(TSVGDocument* self, slim_bool* out_fill, TColor* out_color, slim_bool *out_given)
{
	slim_int err;
	slim_pix bpix;
	TSVGValue val;

	bpix = TSVGDocument_RootElement(self);
	if (!bpix) {
		return SLIM_E_NOTFOUND;
	}

	err = TSVGDocument_BoxCurrentValue(self, bpix, SLIM_TKID_SVGAT_viewport_fill, &val, out_given);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	switch (val.uPaint.fType) {
	case SLIM_SVG_PAINT_TYPE_COLOR:
	    *out_fill = slim_true;
		*out_color = val.uPaint.fVal.uColor;
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_PAINT_TYPE_REF:
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
		break;
	case SLIM_SVG_PAINT_TYPE_CONTEXT: /* currentColor is handled as none */
	case SLIM_SVG_PAINT_TYPE_NONE:
		*out_fill = slim_false;
		*out_color = SLIM_COLOR_TRANSPARENT; /* for safe */
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC; /* for safe */
		break;
	}

	return err;
}


struct TSVGDocument_GetViewportFillStyle_Arg_ {
	slim_bool fIsViewportFill;
	TColor fColor;
};
typedef struct TSVGDocument_GetViewportFillStyle_Arg_ TSVGDocument_GetViewportFillStyle_Arg;

static slim_int
SVGDocument_GetViewportFillStyleSS(slim_char* in_n, slim_int in_nlen, slim_char* in_v, slim_int in_vlen, void* in_arg)
{
	TSVGAttributeInfo* info;
	slim_int out_of;
	TSVGDocument_GetViewportFillStyle_Arg *arg;
	slim_int err;

	arg = (TSVGDocument_GetViewportFillStyle_Arg *)in_arg;
	info = SVGAttributeInfo_CaseFindSS(in_n, in_nlen);
	if (!info || (info->fBase.fID != SLIM_TKID_SVGAT_viewport_fill)) {
		arg->fIsViewportFill = slim_false;
		arg->fColor = SLIM_COLOR_TRANSPARENT; /* for safe */
		return  SLIM_E_NOTFOUND;
	}

	err = slim_svg_read_color(in_v, in_vlen, &(arg->fColor), &out_of);
	if (SLIM_E_OK != err) {
		arg->fIsViewportFill = slim_false;
		arg->fColor = SLIM_COLOR_TRANSPARENT; /* for safe */
		SLIM_SVG_TRACE();
		return err;
	}
	arg->fIsViewportFill = slim_true;

	return SLIM_E_OK;
}

slim_int
TSVGDocument_ViewportFill_StyleProp(TSVGDocument* self, slim_bool* out_fill, TColor* out_color)
{
	slim_int err;
	slim_pix bpix;
	slim_int off, len;
	slim_bool ok;
	slim_char *contstr;
	TSVGDocument_GetViewportFillStyle_Arg arg;
	TSVGBox *box;

	bpix = TSVGDocument_RootElement(self);
	if (!bpix) {
		return SLIM_E_NOTFOUND;
	}

	box = TSVGDocument_LocateBox(self, bpix);
	ok = TSVGDocument_FindAttributeByTKID(self, box, SLIM_TKID_SVGAT_style, &off, &len);
	TSVGDocument_UnlocateBox(self, bpix);
	if (!ok) {
		*out_fill = slim_false;
		*out_color = SLIM_COLOR_TRANSPARENT; /* for safe */
		return SLIM_E_OK;
	}

	contstr = TSVGDocument_LockContentString(self, 0);
	err = slim_svg_read_inline_style(contstr + off, len, &SVGDocument_GetViewportFillStyleSS, &arg);
	TSVGDocument_UnlockContentString(self);
	*out_fill = arg.fIsViewportFill;
	*out_color = arg.fColor;
	SLIM_SVG_TRACE_IF((SLIM_E_OK != err) && (SLIM_E_NOTFOUND != err));

	return err;
}


slim_int
TSVGDocument_ViewportFillOpacity_Attr(TSVGDocument* self, slim_int* out_opacity, slim_bool *out_given)
{
	slim_int err;
	slim_pix bpix;
	TSVGValue val;

	bpix = TSVGDocument_RootElement(self);
	if (!bpix) {
		return SLIM_E_NOTFOUND;
	}

	err = TSVGDocument_BoxCurrentValue(self, bpix, SLIM_TKID_SVGAT_viewport_fill_opacity, &val, out_given);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	*out_opacity = SLIM_CLAMP(SLIM_FXP_FRAC(val.uNumber), 0, SLIM_SVG_OPACITY_OPAQUE);

	return SLIM_E_OK;
}

struct TSVGDocument_GetViewportFillOpacityStyle_Arg_ {
	slim_int fOpacity;
};
typedef struct TSVGDocument_GetViewportFillOpacityStyle_Arg_ TSVGDocument_GetViewportFillOpacityStyle_Arg;

static slim_int
SVGDocument_GetViewportFillOpacityStyleSS(slim_char* in_n, slim_int in_nlen, slim_char* in_v, slim_int in_vlen, void* in_arg)
{
	TSVGAttributeInfo* info;
	slim_int out_of;
	TSVGDocument_GetViewportFillOpacityStyle_Arg *arg;
	slim_int err;
	slim_fxp opacity;

	arg = (TSVGDocument_GetViewportFillOpacityStyle_Arg *)in_arg;
	info = SVGAttributeInfo_CaseFindSS(in_n, in_nlen);
	if (!info || (info->fBase.fID != SLIM_TKID_SVGAT_viewport_fill_opacity)) {
		arg->fOpacity = SLIM_SVG_OPACITY_OPAQUE; /* for safe */
		return  SLIM_E_NOTFOUND;
	}

	err = slim_svg_read_number(in_v, in_vlen, &opacity, &out_of);
	if (SLIM_E_OK != err) {
		arg->fOpacity = SLIM_SVG_OPACITY_OPAQUE; /* for safe */
		SLIM_SVG_TRACE();
		return err;
	}
	arg->fOpacity = SLIM_CLAMP(SLIM_FXP_FRAC(opacity), 0, SLIM_SVG_OPACITY_OPAQUE);

	return SLIM_E_OK;
}

slim_int
TSVGDocument_ViewportFillOpacity_StyleProp(TSVGDocument* self, slim_int *out_opacity)
{
	slim_int err;
	slim_pix bpix;
	slim_int off, len;
	slim_bool ok;
	slim_char *contstr;
	TSVGDocument_GetViewportFillOpacityStyle_Arg arg;
	TSVGBox *box;

	bpix = TSVGDocument_RootElement(self);
	if (!bpix) {
		return SLIM_E_NOTFOUND;
	}

	box = TSVGDocument_LocateBox(self, bpix);
	ok = TSVGDocument_FindAttributeByTKID(self, box, SLIM_TKID_SVGAT_style, &off, &len);
	TSVGDocument_UnlocateBox(self, bpix);
	if (!ok) {
		*out_opacity = SLIM_SVG_OPACITY_OPAQUE;
		return SLIM_E_OK;
	}

	contstr = TSVGDocument_LockContentString(self, 0);

	err = slim_svg_read_inline_style(contstr + off, len, &SVGDocument_GetViewportFillOpacityStyleSS, &arg);
	TSVGDocument_UnlockContentString(self);
	*out_opacity = arg.fOpacity;
	SLIM_SVG_TRACE_IF((SLIM_E_OK != err) && (SLIM_E_NOTFOUND != err));

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Transform(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TFXPCodeClass* ccls;

	ccls    = TSVGDocument_CodeClass(in_doc);

	if (!TFXPCode_IsEmpty(TSVGBox_Transform(in_box))) {
		TFXPTransform trans;
		TFXPTransform_SetIdentity(&trans);
		err = TransformBuilder_Build(ccls, TSVGBox_Transform(in_box), &trans);
		inout_item->uTransform.fOriginal = trans;
	} else {
		TFXPTransform_SetIdentity(&(inout_item->uTransform.fOriginal));
		err = SLIM_E_OK;
	}

	inout_item->uTransform.fCurrent = inout_item->uTransform.fOriginal;
	TFXPTransform_SetIdentity(&(inout_item->uTransform.fAccumlatedTransform));

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Value(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TSVGValue value;
	slim_bool given;
	slim_int  name;

	name = inout_item->uBase.fName;	
	err = TSVGDocument_OriginalValue(in_doc, in_box, name, &value, &given);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uValue.fIsOrigSpecified = given;
	inout_item->uValue.fOriginal = value;
	inout_item->uValue.fCurrent  = value;

	return SLIM_E_OK;
}

slim_int
TSVGDocument_InitSEItem_RectInfo(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TRectInfo rect;

	err = TSVGDocument_GetAttrs_RectInfo(in_doc, in_box, &rect, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uRectInfo.fOriginal = rect;
	inout_item->uRectInfo.fCurrent = rect;

	return SLIM_E_OK;
}

static slim_int
TSVGDocument_InitSEItem_Viewbox(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TViewportInfo info;
	TFXPCodeBuilder builder;

	err = TSVGDocument_GetAttrs_ViewportInfo(in_doc, in_box, &info, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(in_doc), &(inout_item->uViewbox.fOriginal));
	err = slim_svg_build_fxprect_code(&info.fViewBox, &builder);
	TFXPCodeBuilder_Finalize(&builder);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	ccls = TSVGDocument_CodeClass(in_doc);
	err = FXPCode_Copy(ccls, &(inout_item->uViewbox.fOriginal), ccls, &(inout_item->uViewbox.fCurrent), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	/* just for allocate */
	err = FXPCode_Copy(ccls, &(inout_item->uViewbox.fOriginal), ccls, &(inout_item->uViewbox.fLast), slim_true);

	return err;
}

slim_int
TSVGDocument_InitSEItem_Rect(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TShape_Rect rect;
	TFXPCodeBuilder builder;

	err = TSVGDocument_GetAttrs_Rect(in_doc, TSVGBox_ToShape(in_box), &rect, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uRect.fOriginal = rect;
	inout_item->uRect.fCurrent = rect;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(in_doc), &(inout_item->uRect.fCurrentCode));
	err = slim_svg_build_rect_path(&rect, &builder);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Line(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TShape_Line line;
	TFXPCodeBuilder builder;

	err = TSVGDocument_GetAttrs_Line(in_doc, TSVGBox_ToShape(in_box), &line, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uLine.fOriginal = line;
	inout_item->uLine.fCurrent = line;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(in_doc), &(inout_item->uLine.fCurrentCode));
	err = slim_svg_build_line_path(&line, &builder);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Circle(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TShape_Circle circle;
	TFXPCodeBuilder builder;

	err = TSVGDocument_GetAttrs_Circle(in_doc, TSVGBox_ToShape(in_box), &circle, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uCircle.fOriginal = circle;
	inout_item->uCircle.fCurrent = circle;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(in_doc), &(inout_item->uCircle.fCurrentCode));
	err = slim_svg_build_circle_path(&circle, &builder);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Ellipse(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TShape_Ellipse ellipse;
	TFXPCodeBuilder builder;

	err = TSVGDocument_GetAttrs_Ellipse(in_doc, TSVGBox_ToShape(in_box), &ellipse, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uEllipse.fOriginal = ellipse;
	inout_item->uEllipse.fCurrent = ellipse;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(in_doc), &(inout_item->uEllipse.fCurrentCode));
	err = slim_svg_build_ellipse_path(&ellipse, &builder);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Star(TSVGDocument *in_doc, TSVGBox *in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TShape_Star star;
	TFXPCodeBuilder builder;

	err = TSVGDocument_GetAttrs_Star(in_doc, TSVGBox_ToShape(in_box), &star, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uStar.fOriginal = star;
	inout_item->uStar.fCurrent = star;

	TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(in_doc), &(inout_item->uStar.fCurrentCode));
	err = slim_svg_build_star_path(&star, &builder);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Text(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TTextPosition *pos;

	ccls = TSVGDocument_CodeClass(in_doc);
	pos  = TSVGBox_TextPosition(in_box);

	err = TTextPosition_Copy(pos, ccls, &(inout_item->uText.fOriginal), ccls);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = TTextPosition_Copy(pos, ccls, &inout_item->uText.fCurrent, ccls);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err  = TTextPosition_Copy(pos, ccls, &inout_item->uText.fLast, ccls);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGDocument_InitSEItem_Path(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	TFXPCodeClass *ccls;
	slim_int err;

	ccls = TSVGDocument_CodeClass(in_doc);
	inout_item->uPath.fOriginal = *TSVGBox_Path(in_box);
	err = FXPCode_Copy(ccls, &(inout_item->uPath.fOriginal), ccls, &(inout_item->uPath.fCurrent), slim_true);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	/*
	 * note that this SHALLOW copy is intentional.
	 * updating fCurrent also update fCurrentCode.
	 */
	inout_item->uPath.fCurrentCode = inout_item->uPath.fCurrent; 

	/* just for allocate */
	err = FXPCode_Copy(ccls, &(inout_item->uPath.fOriginal), ccls, &(inout_item->uPath.fLast), slim_true);

	return err;
}

static slim_int
TSVGDocument_InitSEItem_Offlen(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err;
	slim_int id;
	slim_char *s;

	inout_item->uOfflen.fCurrentString = slim_nil;
	inout_item->uOfflen.fNeedApply = slim_false; /* because original and se's current is the same value */
	id = TSVGBox_ElementID(in_box);

	switch (id) {
	case SLIM_TKID_SVGEL_a:
		if (inout_item->uBase.fName == SLIM_TKID_SVGAT_target) {
			err = TSVGDocument_ReadOriginalTarget(in_doc, in_box, &inout_item->uOfflen.fOriginal);
			if (SLIM_E_NOTFOUND == err) {
				inout_item->uOfflen.fOriginal.off = -1;
				inout_item->uOfflen.fOriginal.len = -1;
			}
		} else {
			SLIM_ASSERT(inout_item->uBase.fName == SLIM_TKID_SVGAT_href || inout_item->uBase.fName == SLIM_TKID_SVGAT_xlink_href);
			err = TSVGDocument_ReadOriginalHRef(in_doc, in_box, &inout_item->uOfflen.fOriginal);
			if (SLIM_E_NOTFOUND == err) {
				inout_item->uOfflen.fOriginal.off = -1;
				inout_item->uOfflen.fOriginal.len = -1;
			}
		}
		break;
	case SLIM_TKID_SVGEL_image:
	case SLIM_TKID_SVGEL_use:
		err = TSVGDocument_ReadOriginalHRef(in_doc, in_box, &inout_item->uOfflen.fOriginal);
		if (SLIM_E_NOTFOUND == err) {
			inout_item->uOfflen.fOriginal.off = -1;
			inout_item->uOfflen.fOriginal.len = -1;
		}
		break;
	case SLIM_TKID_SVGEL_text:
		inout_item->uOfflen.fOriginal.off = -1;
		inout_item->uOfflen.fOriginal.len = -1;
		err = SLIM_E_NOTFOUND;
		break;
	default:
		err = SLIM_E_INVAL;
		SLIM_ASSERT(slim_false);
		break;
	}

	if (SLIM_E_OK != err && SLIM_E_NOTFOUND != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	inout_item->uOfflen.fLast = inout_item->uOfflen.fCurrent = inout_item->uOfflen.fOriginal;
	inout_item->uOfflen.fHasLast = slim_true;

	if( err == SLIM_E_OK ) {
		s = TSVGDocument_LockContentString(in_doc, inout_item->uOfflen.fCurrent.off);
		err = TSideEffectItem_OfflenSetCurrentStringSS(inout_item, s, inout_item->uOfflen.fCurrent.len);
		inout_item->uOfflen.fNeedApply = slim_false; /* over write */
		TSVGDocument_UnlockContentString(in_doc);
		if (err != SLIM_E_OK) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
	}

	return SLIM_E_OK;
}

static slim_int
TSVGDocument_InitSEItem_Motion(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item)
{
	slim_int err = SLIM_E_OK;
	TFXPCodeClass* ccls;

	ccls    = TSVGDocument_CodeClass(in_doc);

	TFXPTransform_SetIdentity(&inout_item->uMotion.fTransform);
	if (!TFXPCode_IsEmpty(TSVGBox_Transform(in_box))) {
		err = TransformBuilder_Build(ccls, &(in_box->uContainer.fTransform), &inout_item->uMotion.fTransform);
	}

	TFXPTransform_SetIdentity(&(inout_item->uMotion.fOriginal));
	inout_item->uMotion.fCurrent = inout_item->uMotion.fOriginal;

	return err;
}

static slim_int
TSVGDocument_InitSEItem(TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_spix)
{
	slim_int err;
	TSideEffectItem* item;
	
	err    = SLIM_E_OK;
	item    = TSideEffect_LockItem(TSVGDocument_SEClass(in_doc), TSVGBox_SideEffect(in_box), in_spix);
	
	switch (item->uBase.fType) {
	case SLIM_SVG_SEITEM_TYPE_VALUE:
		err = TSVGDocument_InitSEItem_Value(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
		err = TSVGDocument_InitSEItem_RectInfo(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
		err = TSVGDocument_InitSEItem_Viewbox(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
		err = TSVGDocument_InitSEItem_Transform(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_RECT:
		err = TSVGDocument_InitSEItem_Rect(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_LINE:
		err = TSVGDocument_InitSEItem_Line(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
		err = TSVGDocument_InitSEItem_Circle(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
		err = TSVGDocument_InitSEItem_Ellipse(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_STAR:
		err = TSVGDocument_InitSEItem_Star(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_PATH:
		err = TSVGDocument_InitSEItem_Path(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_TEXT:
		err = TSVGDocument_InitSEItem_Text(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		err = TSVGDocument_InitSEItem_Motion(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_OFFLEN:
		err = TSVGDocument_InitSEItem_Offlen(in_doc, in_box, item);
		break;
	case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
		/* do nothing */
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	TSideEffect_UnlockItem(TSVGDocument_SEClass(in_doc), &(in_box->uElement.fSideEffect), in_spix);

	return err;
}

static slim_int
TSVGDocument_BoxNewSEItemX(TSVGDocument* self, slim_pix in_bpix, slim_int in_type, slim_int in_name, slim_pix* out_pix)
{
	TSVGBox* box;
	slim_int err;
	TSideEffect *se;
	slim_pix spix;
	TSideEffectClass *secls;

	secls = TSVGDocument_SEClass(self);
	box = TSVGDocument_LockBox(self, in_bpix);
	se = TSVGBox_SideEffect(box);
	
	/* find already allocated */
	spix = TSideEffect_LookUpSEItem(secls, se, in_type, in_name);
	if (spix) {
		*out_pix = spix;
		TSVGDocument_UnlockBox(self, in_bpix);
		return SLIM_E_OK;
	}

	spix = TSideEffect_NewItem(secls, se, in_type, in_name);
	if (!spix) {
		TSVGDocument_UnlockBox(self, in_bpix);
		return SLIM_E_NOMEM;
	}

	err = TSVGDocument_InitSEItem(self, box, spix);
	if(err != SLIM_E_OK){
		SLIM_SVG_TRACE();
		TSideEffect_RemoveItem(secls, se, spix);
		TSVGDocument_UnlockBox(self, in_bpix);
		return err;
	}

	*out_pix = spix;
	TSVGDocument_UnlockBox(self, in_bpix);

	return SLIM_E_OK;
}

slim_int
TSVGDocument_BoxNewSEItem(TSVGDocument* self, slim_pix in_bpix, slim_int in_attr_id, slim_pix *out_spix)
{
	return TSVGDocument_BoxNewSEItemX(self, in_bpix, SideEffect_ItemType(TSVGDocument_BoxElementID(self, in_bpix), in_attr_id), in_attr_id, out_spix);
}

slim_int
TSVGDocument_BoxNewSEItemAnimate(TSVGDocument *self, slim_pix in_bpix, TAnimateItem *in_item, slim_pix *out_spix)
{
	slim_int setype, err;

	err = SideEffect_ItemTypeByAnimateType(in_item->fAnimation.fType, TSVGDocument_BoxElementID(self, in_bpix), in_item->fAttr, &setype);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return TSVGDocument_BoxNewSEItemX(self, in_bpix, setype, in_item->fAttr, out_spix);
}

slim_int
TSVGDocument_PostContentErrorType(TSVGDocument *self, TMessageQueue *in_queue, slim_int in_type)
{
	TSVGContentError error;
	slim_bool ok;

	TSVGDocument_SetError(self, slim_true);
	TSVGContentError_Init(&error);
	TSVGContentError_SetError(&error, in_type);
	ok = TSVGMessageQueue_Post_NotifyContentError(in_queue, slim_svg_index_content(TSVGDocument_Index(self)), &error);
	TSVGContentError_Tidy(&error);
	SLIM_SVG_TRACE_IF(!ok);

	return ok ? SLIM_E_OK : SLIM_E_NOMEM;
}

slim_int
TSVGDocument_PostContentError(TSVGDocument *self, TMessageQueue *in_queue)
{
	return TSVGDocument_PostContentErrorType(self, in_queue, SLIM_SVG_CONTENT_E_INVALID);
}


#include "slim_svg_document_switchs.inl"


/* side effect update */
slim_bool
TSideEffectUpdate_Initialize(TSideEffectUpdate* self, TSVGDocument* in_doc)
{
	slim_bool ok;

	self->fDocument = in_doc;
	self->fSleep    = SLIM_INT_MAX;

	ok = TLinearArray_Initialize(&(self->fBoxList), sizeof(slim_pix));
	return ok;
}

void
TSideEffectUpdate_Finalize(TSideEffectUpdate* self)
{
	TLinearArray_Finalize(&(self->fBoxList));
}

slim_bool
TSideEffectUpdate_AppendTarget(TSideEffectUpdate* self, slim_pix in_pix)
{
	slim_pix* list;
	slim_int  len, i;
	slim_bool found;

	found = slim_false;
	len   = TLinearArray_Length(&(self->fBoxList));
	list  = TLinearArray_LocateBuffer(&(self->fBoxList));

	for (i=0; i<len; ++i) {
		if (list[i] == in_pix) {
			found = slim_true;
			break;
		}
	}
	
	TLinearArray_UnlocateBuffer(&(self->fBoxList));

	if (found) { /* keep list items unique */
		return slim_true;
	}

	return TLinearArray_Append(&(self->fBoxList), &in_pix);
}

/*
 * TSVGIgnoreCount
 */
void
TSVGIgnoreCount_Clear(TSVGIgnoreCount *self)
{
	self->fInvalid = 0;
	self->fOverflow = 0;
}

slim_int
TSVGDocument_NewElement(TSVGDocument* self, slim_char* in_ns, slim_int in_ns_len, slim_char* in_name, slim_int in_name_len, slim_pix* out_pix)
{
	slim_int err;
	slim_bool ok;
	slim_pix pix;
	slim_int offset;
	TPageOutline* po;
	TOutlineNameID nameid;
	TSVGElementInfo* el_info;
	
	/*
	 * NOTE:
	 * we ignore namespace
	 */
	
	el_info = SVGElementInfo_CaseFindSS(in_name, in_name_len);
	if (!el_info) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	ok = TMarkupInfo_InitNameIDTK(&(self->fClass->fMarkupInfo), &nameid, &(el_info->fBase));
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	po     = TSVGDocument_Outline(self);
	offset = TPageOutline_ContentLength(po);
	pix    = TPageOutline_NewMarkupElement(po, &nameid, slim_pix_nil, offset);
	if (!pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	err = TSVGDocument_BoxSVGInit(self, pix, slim_nil);
	if (SLIM_E_OK != err) {
		TPageOutline_RemoveItem(TSVGDocument_Outline(self), pix);
		SLIM_SVG_TRACE();
		return err;
	}

	*out_pix = pix;
	return SLIM_E_OK;
}

/* to judge whether some attributes of the element which is needed to render it is specified */
slim_bool
TSVGDocument_IsAttrsSpecified(TSVGDocument *self, slim_pix in_bpix)
{
	slim_offlen offlen;
	slim_bool ok;

	SLIM_ASSERT(in_bpix);

	switch (TSVGDocument_BoxElementID(self, in_bpix)) {
	case SLIM_TKID_SVGEL_svg:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_baseProfile, &offlen.off, &offlen.len);
		if (!ok) {
			return slim_false;
		}
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_version, &offlen.off, &offlen.len);
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_points, &offlen.off, &offlen.len);
	case SLIM_TKID_SVGEL_use:
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_href, &offlen.off, &offlen.len);
	case SLIM_TKID_SVGEL_image:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_href, &offlen.off, &offlen.len);
		if (!ok) {
			return slim_false;
		}
		/* fall through */
	case SLIM_TKID_SVGEL_foreignObject:
	case SLIM_TKID_SVGEL_rect:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_width, &offlen.off, &offlen.len);
		if (!ok) {
			return slim_false; /* default value is 0, which disables rendering of the element */
		}
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_height, &offlen.off, &offlen.len);
	case SLIM_TKID_SVGEL_circle:
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_r, &offlen.off, &offlen.len);
	case SLIM_TKID_SVGEL_ellipse:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_rx, &offlen.off, &offlen.len);
		if (!ok) {
			return slim_false;
		}
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_ry, &offlen.off, &offlen.len);
	case SLIM_TKID_SVGEL_path:
		return TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_d, &offlen.off, &offlen.len);
	default:
		return slim_true;
	}
}

slim_bool
TSVGDocument_IsAttrsValid(TSVGDocument *self, slim_pix in_bpix)
{
	slim_offlen offlen;
	slim_char *s;
	TSVGKeywordInfo* info;
	TSVGBox* box;
	TFXPCode path;
	TFXPCodeIterator iter;
	slim_bool ok;

	SLIM_ASSERT(in_bpix);

	switch (TSVGDocument_BoxElementID(self, in_bpix)) {
	case SLIM_TKID_SVGEL_svg:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_version, &offlen.off, &offlen.len);
		if (!ok) {
			return slim_true;
		}
		s = TSVGDocument_LockContentString(self, offlen.off);
		info = SVGKeywordInfo_CaseFindSS(s, offlen.len);
		TSVGDocument_UnlockContentString(self);
		if (!info) {
			return slim_false;
		}
		switch (info->fBase.fID) {
		case SLIM_TKID_SVGKW_1_0:
		case SLIM_TKID_SVGKW_1_1:
		case SLIM_TKID_SVGKW_1_2:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_TKID_SVGEL_path:
		box = TSVGDocument_LockBox(self, in_bpix);
		(void)TSVGDocument_GetAttrs_Path(self, box, &path);
		TSVGDocument_UnlockBox(self, in_bpix);
		if (0 >= TFXPCode_Items(&path)) {
			return slim_true;
		}
		TFXPCodeIterator_Initialize(&iter, TSVGDocument_CodeClass(self), &path);
		ok = TFXPCodeIterator_Next(&iter);
		if (!ok) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
		ok = (SLIM_FXP_CODE_PATH_M == TFXPCodeIterator_ItemType(&iter)) ? slim_true : slim_false;
		TFXPCodeIterator_Finalize(&iter);
		return ok;
	default:
		return slim_true;
	}
}

slim_bool
TSVGDocument_IsURLValid(TSVGDocument *self, slim_pix in_bpix)
{
	slim_offlen offlen;
	slim_char *s;
	slim_bool ok;

	SLIM_ASSERT(in_bpix);

	switch (TSVGDocument_BoxElementID(self, in_bpix)) {
	case SLIM_TKID_SVGEL_image:
		ok = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, SLIM_TKID_SVGAT_href, &offlen.off, &offlen.len);
		if (!ok) {
			return slim_true;
		}
		if (0 == offlen.len) {
			return slim_true;
		}
		s = TSVGDocument_LockContentString(self, offlen.off);
		ok = (SLIM_C('#') != s[0]) ? slim_true : slim_false;
		TSVGDocument_UnlockContentString(self);
		return ok;
	default:
		return slim_true;
	}
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
