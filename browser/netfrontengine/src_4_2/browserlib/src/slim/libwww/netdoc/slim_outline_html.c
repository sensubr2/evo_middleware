/*
	slim_outline_html.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

SLIM_PRIVATE SLIM_ROM slim_int cSlim_HTMLAttrValInfo[SLIM_TKID_HTAT_ENUMS] = {
	SLIM_FLAG_NONE,					/* abbr */
	SLIM_MLATVAL_FLAG_CI,			/* accept-charset */
	SLIM_MLATVAL_FLAG_CI,			/* accept */
	SLIM_FLAG_NONE,					/* accesskey */
	SLIM_FLAG_NONE,					/* action */
	SLIM_MLATVAL_FLAG_CI,			/* align */
	SLIM_MLATVAL_FLAG_CI,			/* alink */
	SLIM_FLAG_NONE,					/* alt */
	SLIM_FLAG_NONE,					/* archive */
	SLIM_MLATVAL_FLAG_CI,			/* axis */
	SLIM_FLAG_NONE,					/* background */
	SLIM_FLAG_NONE,					/* balance */
	SLIM_MLATVAL_FLAG_CI,			/* bgcolor */
	SLIM_MLATVAL_FLAG_CI,			/* bgproperties */
	SLIM_FLAG_NONE,					/* border */
	SLIM_MLATVAL_FLAG_CI,			/* bordercolor */
	SLIM_FLAG_NONE,					/* bottommargin */
	SLIM_FLAG_NONE,					/* cellpadding */
	SLIM_FLAG_NONE,					/* cellspacing */
	SLIM_FLAG_NONE,					/* char */
	SLIM_FLAG_NONE,					/* charoff */
	SLIM_MLATVAL_FLAG_CI,			/* charset */
	SLIM_MLATVAL_FLAG_CI,			/* checked */
	SLIM_FLAG_NONE,					/* cite */
	SLIM_MLATVAL_FLAG_CI_DTSW,		/* class */
	SLIM_FLAG_NONE,					/* classid */
	SLIM_MLATVAL_FLAG_CI,			/* clear */
	SLIM_FLAG_NONE,					/* code */
	SLIM_FLAG_NONE,					/* codebase */
	SLIM_MLATVAL_FLAG_CI,			/* codetype */
	SLIM_MLATVAL_FLAG_CI,			/* color */
	SLIM_FLAG_NONE,					/* cols */
	SLIM_FLAG_NONE,					/* colspan */
	SLIM_MLATVAL_FLAG_CI,			/* compact */
	SLIM_FLAG_NONE,					/* content */
	SLIM_FLAG_NONE,					/* coords */
	SLIM_FLAG_NONE,					/* data */
	SLIM_FLAG_NONE,					/* datetime */
	SLIM_MLATVAL_FLAG_CI,			/* declare */
	SLIM_MLATVAL_FLAG_CI,			/* defer */
	SLIM_MLATVAL_FLAG_CI,			/* dir */
	SLIM_MLATVAL_FLAG_CI,			/* disabled */
	SLIM_MLATVAL_FLAG_CI,			/* enctype */
#ifdef SLIM_CONFIG_FONTFAMILY_IGNORECASE
	SLIM_MLATVAL_FLAG_CI,			/* face */
#else
	SLIM_FLAG_NONE,					/* face */
#endif
	SLIM_MLATVAL_FLAG_CI_DTSW,		/* for */
	SLIM_MLATVAL_FLAG_CI,			/* frame */
	SLIM_FLAG_NONE,					/* frameborder */
	SLIM_MLATVAL_FLAG_CI_DTSW,		/* headers */
	SLIM_FLAG_NONE,					/* height */
	SLIM_MLATVAL_FLAG_CI,			/* hidden */
	SLIM_FLAG_NONE,					/* href */
	SLIM_MLATVAL_FLAG_CI,			/* hreflang */
	SLIM_FLAG_NONE,					/* hspace */
	SLIM_MLATVAL_FLAG_CI,			/* http-equiv */
	SLIM_MLATVAL_FLAG_CI_DTSW,		/* id */
	SLIM_MLATVAL_FLAG_CI,			/* ismap */
	SLIM_FLAG_NONE,					/* label */
	SLIM_MLATVAL_FLAG_CI,			/* lang */
	SLIM_MLATVAL_FLAG_CI,			/* language */
	SLIM_FLAG_NONE,					/* leftmargin */
	SLIM_MLATVAL_FLAG_CI,			/* link */
	SLIM_FLAG_NONE,					/* longdesc */
	SLIM_FLAG_NONE,					/* lowsrc */
	SLIM_FLAG_NONE,					/* marginheight */
	SLIM_FLAG_NONE,					/* marginwidth */
	SLIM_FLAG_NONE,					/* maxlength */
	SLIM_MLATVAL_FLAG_CI,			/* media */
	SLIM_MLATVAL_FLAG_CI,			/* method */
	SLIM_MLATVAL_FLAG_CI,			/* multiple */
	SLIM_FLAG_NONE,					/* name */
	SLIM_MLATVAL_FLAG_CI,			/* nohref */
	SLIM_MLATVAL_FLAG_CI,			/* noresize */
	SLIM_MLATVAL_FLAG_CI,			/* noshade */
	SLIM_MLATVAL_FLAG_CI,			/* nowrap */
	SLIM_FLAG_NONE,					/* object */
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_FLAG_NONE,					/* onChannelChangeError */
	SLIM_FLAG_NONE,					/* onChannelChangeSucceeded */
	SLIM_FLAG_NONE,					/* onFullScreenChange */
	SLIM_FLAG_NONE,					/* onPlayStateChange */
#endif
	SLIM_FLAG_NONE,					/* onabort */
	SLIM_FLAG_NONE,					/* onblur */
	SLIM_FLAG_NONE,					/* onchange */
	SLIM_FLAG_NONE,					/* onclick */
	SLIM_FLAG_NONE,					/* oncontextmenu */
	SLIM_FLAG_NONE,					/* ondblclick */
	SLIM_FLAG_NONE,					/* onerror */
	SLIM_FLAG_NONE,					/* onfocus */
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_FLAG_NONE,
#endif
	SLIM_FLAG_NONE,					/* onkeydown */
	SLIM_FLAG_NONE,					/* onkeypress */
	SLIM_FLAG_NONE,					/* onkeyup */
	SLIM_FLAG_NONE,					/* onload */
	SLIM_FLAG_NONE,					/* onmousedown */
	SLIM_FLAG_NONE,					/* onmousemove */
	SLIM_FLAG_NONE,					/* onmouseout */
	SLIM_FLAG_NONE,					/* onmouseover */
	SLIM_FLAG_NONE,					/* onmouseup */
	SLIM_FLAG_NONE,					/* onmousewheel */
	SLIM_FLAG_NONE,					/* onreset */
	SLIM_FLAG_NONE,					/* onselect */
	SLIM_FLAG_NONE,					/* onsubmit */
	SLIM_FLAG_NONE,					/* onunload */
	SLIM_FLAG_NONE,					/* profile */
	SLIM_FLAG_NONE,					/* prompt */
	SLIM_MLATVAL_FLAG_CI,			/* readonly */
	SLIM_MLATVAL_FLAG_CI,			/* rel */
	SLIM_MLATVAL_FLAG_CI,			/* rev */
	SLIM_FLAG_NONE,					/* rightmargin */
	SLIM_FLAG_NONE,					/* rows */
	SLIM_FLAG_NONE,					/* rowspan */
	SLIM_MLATVAL_FLAG_CI,			/* rules */
	SLIM_FLAG_NONE,					/* scheme */
	SLIM_MLATVAL_FLAG_CI,			/* scope */
	SLIM_MLATVAL_FLAG_CI,			/* scroll */
	SLIM_MLATVAL_FLAG_CI,			/* scrolling */
	SLIM_MLATVAL_FLAG_CI,			/* selected */
	SLIM_MLATVAL_FLAG_CI,			/* shape */
	SLIM_FLAG_NONE,					/* size */
	SLIM_FLAG_NONE,					/* span */
	SLIM_FLAG_NONE,					/* src */
	SLIM_FLAG_NONE,					/* standby */
	SLIM_FLAG_NONE,					/* start */
	SLIM_FLAG_NONE,					/* style */
	SLIM_FLAG_NONE,					/* summary */
	SLIM_MLATVAL_FLAG_CI,			/* tabbable */
	SLIM_FLAG_NONE,					/* tabindex */
	SLIM_FLAG_NONE,					/* target */
	SLIM_MLATVAL_FLAG_CI,			/* text */
	SLIM_FLAG_NONE,					/* title */
	SLIM_FLAG_NONE,					/* topmargin */
	SLIM_MLATVAL_FLAG_CI,			/* type */	 /* Ugh!: non-trivial */
	SLIM_MLATVAL_FLAG_CI_DTSW,		/* usemap */
	SLIM_MLATVAL_FLAG_CI,			/* valign */
	SLIM_FLAG_NONE,					/* value */
	SLIM_MLATVAL_FLAG_CI,			/* valuetype */
	SLIM_FLAG_NONE,					/* version */
	SLIM_MLATVAL_FLAG_CI,			/* vlink */
	SLIM_FLAG_NONE,					/* volume */
	SLIM_FLAG_NONE,					/* vspace */
	SLIM_FLAG_NONE,					/* width */
	SLIM_MLATVAL_FLAG_CI,			/* wrap */
	SLIM_MLATVAL_FLAG_CI,			/* behavior */
	SLIM_MLATVAL_FLAG_CI,			/* direction */
	SLIM_MLATVAL_FLAG_CI,			/* loop */
	SLIM_FLAG_NONE,					/* scrollamount */
	SLIM_FLAG_NONE,					/* scrolldelay */
	SLIM_FLAG_NONE,					/* xmlns */
	SLIM_FLAG_NONE,					/* jad */
	SLIM_FLAG_NONE,					/* datasrc */
	SLIM_FLAG_NONE,					/* datafld */
	SLIM_MLATVAL_FLAG_CI,			/* dataformatas */
	SLIM_FLAG_NONE,					/* datapagesize */
	SLIM_FLAG_NONE					/* inputmode */
};

/* HTMLInfo */

static void
HTMLInfo_GetElemTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_HTEL_ENUMS) {
		out_name->s = HTMLElementInfo_GetItemName(in_token->fID);
		out_name->len = HTMLElementInfo_GetItemNameLen(in_token->fID);
	} else {
		switch (in_token->fID) {
		case SLIM_TKID_HTEL_dummy_removed:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">REMOVED<"), 9);
			break;
		case SLIM_TKID_HTEL_dummy_ignored:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">IGNORED<"), 9);
			break;
		case SLIM_TKID_HTEL_dummy_viewer_root:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("ViewerRoot"), 10);
			break;
		case SLIM_TKID_HTEL_dummy_viewer_system:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("ViewerSystem"), 12);
			break;
		case SLIM_TKID_HTEL_dummy_viewer_user:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("ViewerUser"), 10);
			break;
		default:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">UNKNOWN<"), 9);
			break;
		}
	}
}

static void
HTMLInfo_GetAttrTokenSS(TToken *in_token, slim_split_ss *out_name)
{
	if (in_token->fID >= 0 && in_token->fID < SLIM_TOKEN_HTAT_ENUMS) {
		out_name->s = HTMLAttrInfo_GetItemName(in_token->fID);
		out_name->len = HTMLAttrInfo_GetItemNameLen(in_token->fID);
	} else {
		switch (in_token->fID) {
		case SLIM_TKID_HTAT_dummy_vwrcontent_idx:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T("VwrContentIdx"), 13);
			break;
		default:
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">UNKNOWN<"), 9);
			break;
		}
	}
}

slim_bool
THTMLInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		HTMLInfo_GetElemTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

slim_bool
THTMLInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil)
			return slim_false;
		out_name->s = TFixedString_Lock(in_item->u.FS);
		out_name->len = TFixedString_Length(in_item->u.FS);
	} else {
		if (in_item->u.TK == slim_nil)
			return slim_false;
		HTMLInfo_GetAttrTokenSS(in_item->u.TK, out_name);
	}
	return slim_true;
}

void
THTMLInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

TToken *
THTMLInfo_GetHTMLElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)HTMLElementInfo_FindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		if (TxxMLInfo_IsHTML(self)) {
			token = in_item->u.TK;
		} else {
			token = slim_nil;
		}
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_HTEL_UNKNOWN;
	if (out_name)
		HTMLInfo_GetElemTokenSS(token, out_name);
	return token;
}

TToken *
THTMLInfo_GetHTMLAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;

	if (TxxMLInfo_DoesUseFS(self)) {
		if (in_item->u.FS == slim_nil) {
			token = slim_nil;
		} else {
			token = (TToken *)HTMLAttrInfo_FindSS(TFixedString_Locate(in_item->u.FS), TFixedString_Length(in_item->u.FS));
			TFixedString_Unlocate(in_item->u.FS);
		}
	} else {
		token = in_item->u.TK;
	}
	if (token == slim_nil)
		token = (TToken *)SLIM_TOKEN_HTAT_UNKNOWN;
	if (out_name)
		HTMLInfo_GetAttrTokenSS(token, out_name);
	return token;
}

slim_int
THTMLInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						   TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						   slim_int *out_ex_flag)
{
	TToken *attr_token, *elem_token;
	slim_char *s;

	if (TxxMLInfo_DoesUseFS(in_attr_info)) {
		if (in_attr_item->u.FS == slim_nil) {
			attr_token = slim_nil;
		} else {
			s = TFixedString_Locate(in_attr_item->u.FS);
			attr_token = (TToken *)HTMLAttrInfo_FindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		if (TxxMLInfo_IsHTML(in_attr_info)) {
			attr_token = in_attr_item->u.TK;
		} else {
			/* Ugh!: xml:id, xml:lang, xml:base */
			attr_token = slim_nil;
		}
	}
	if (attr_token == slim_nil) {
		*out_ex_flag = SLIM_FLAG_NONE;
		return SLIM_FLAG_NONE;
	}

	switch (attr_token->fID) {
	case SLIM_TKID_HTAT_id:
		elem_token = THTMLInfo_GetHTMLElementInfo(in_elem_info, in_elem_item, slim_nil);
		switch (elem_token->fID) {
		case SLIM_TKID_HTEL_button:
		case SLIM_TKID_HTEL_input:
		case SLIM_TKID_HTEL_select:
		case SLIM_TKID_HTEL_textarea:
		case SLIM_TKID_HTEL_progress:
			*out_ex_flag = SLIM_MLAT_EXFLAG_DESTANCHOR | SLIM_MLAT_EXFLAG_CONTROL;
			break;
		default:
			*out_ex_flag = SLIM_MLAT_EXFLAG_DESTANCHOR;
			break;
		}
		return SLIM_MLAT_FLAG_ID;
	case SLIM_TKID_HTAT_name:
		elem_token = THTMLInfo_GetHTMLElementInfo(in_elem_info, in_elem_item, slim_nil);
		if (elem_token->fID == SLIM_TKID_HTEL_a)
			*out_ex_flag = SLIM_MLAT_EXFLAG_DESTANCHOR;
		else
			*out_ex_flag = SLIM_FLAG_NONE;
		return SLIM_MLAT_FLAG_NAME;
	case SLIM_TKID_HTAT_class:
		*out_ex_flag = SLIM_FLAG_NONE;
		return SLIM_MLAT_FLAG_CLASS;
	case SLIM_TKID_HTAT_style:
		*out_ex_flag = SLIM_FLAG_NONE;
		return SLIM_MLAT_FLAG_STYLE;
	case SLIM_TKID_HTAT_lang:
		*out_ex_flag = SLIM_FLAG_NONE;
		return SLIM_MLAT_FLAG_LANG;
	case SLIM_TKID_HTAT_title:
		*out_ex_flag = SLIM_FLAG_NONE;
		return SLIM_MLAT_FLAG_TITLE;
	default:
		*out_ex_flag = SLIM_FLAG_NONE;
		break;
	}
	return SLIM_FLAG_NONE;
}

slim_int
THTMLInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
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
			attr_token = (TToken *)HTMLAttrInfo_FindSS(s, TFixedString_Length(in_attr_item->u.FS));
			TFixedString_Unlocate(in_attr_item->u.FS);
		}
	} else {
		if (TxxMLInfo_IsHTML(in_attr_info))
			attr_token = in_attr_item->u.TK;
		else
			attr_token = slim_nil;
	}
	if (attr_token == slim_nil || attr_token->fID < 0 || attr_token->fID >= SLIM_TKID_HTAT_ENUMS)
		return SLIM_FLAG_NONE;

	if (attr_token->fID == SLIM_TKID_HTAT_type) {
		/*
			type attribute is case-insensitive except for li/ol/ul/dir/menu element
				- value "A" and "a" are case-sensitive
				- value "I" and "i" are case-sensitive
				- value "square", "circle", "disc" are case-insensitive
		*/
		if (in_attr_val_len == 1) {
			elem_token = THTMLInfo_GetHTMLElementInfo(in_elem_info, in_elem_item, slim_nil);
			switch (elem_token->fID) {
			case SLIM_TKID_HTEL_li:
			case SLIM_TKID_HTEL_ol:
			case SLIM_TKID_HTEL_ul:
			case SLIM_TKID_HTEL_dir:
			case SLIM_TKID_HTEL_menu:
				return SLIM_FLAG_NONE;
			default:
				break;
			}
		}
	}
	return cSlim_HTMLAttrValInfo[attr_token->fID];
}

void
HTMLInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_HTML,  SLIM_xxMLINFO_FLAG_IGNORECASE | SLIM_xxMLINFO_FLAG_HTML,
		THTMLInfo_GetHTMLElementInfo, THTMLInfo_LockElement, THTMLInfo_UnlockElemAttr,
		THTMLInfo_GetHTMLAttrInfo, THTMLInfo_LockAttr, THTMLInfo_UnlockElemAttr,
		THTMLInfo_CheckSpecialAttr, THTMLInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

void
XHTMLInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema)
{
	TxxMLInfo info;

	TxxMLInfo_Initialize(&info, SLIM_xxML_XHTML, SLIM_xxMLINFO_FLAG_HTML,
		THTMLInfo_GetHTMLElementInfo, THTMLInfo_LockElement, THTMLInfo_UnlockElemAttr,
		THTMLInfo_GetHTMLAttrInfo, THTMLInfo_LockAttr, THTMLInfo_UnlockElemAttr,
		THTMLInfo_CheckSpecialAttr, THTMLInfo_AttrValInfo, in_default_schema);
	TxxMLSchemaStore_RegisterInfo(in_schema_store, &info);
}

/* Outline specialization */

THTMLElementInfo *
TOutlineNameID_ToHTMLElementInfoX(TOutlineNameID *self, slim_split_ss *out_name)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_HTML);
	}
	return (THTMLElementInfo *)(*info->fGetElementInfoProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

THTMLElementInfo *
TOutlineItem_GetHTMLElementInfoX(TOutlineItem *item, slim_split_ss *out_name)
{
	if (!TOutlineItem_IsHTMLElement(item)) {
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">UNKNOWN<"), 9);
		}
		return SLIM_TOKEN_HTEL_UNKNOWN;
	}
	return TOutlineNameID_ToHTMLElementInfoX(&item->uElement.fNameID, out_name);
}

slim_pix
TPageOutline_NewHTMLElement(TPageOutline *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset)
{
	TOutlineNameID nameid;
	TxxMLInfo *info;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, &in_info->fBase);
	return TPageOutline_NewElement(self, &nameid, in_attr_pix, in_offset);
}

slim_pix
TPageOutline_NewHTMLImplicitElement(TPageOutline *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset)
{
	TOutlineNameID nameid;
	TxxMLInfo *info;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, &in_info->fBase);
	return TPageOutline_NewImplicitElement(self, &nameid, in_attr_pix, in_offset);
}

slim_pix
TPageOutline_NewHTMLLeafElement(TPageOutline *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset)
{
	TOutlineNameID nameid;
	TxxMLInfo *info;

	info = TxxMLSchemaStore_FindInfoByID(self->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, &in_info->fBase);
	return TPageOutline_NewLeafElement(self, &nameid, in_attr_pix, in_offset);
}

THTMLAttrInfo *
TOutlineNameID_ToHTMLAttrInfo(TOutlineNameID *self)
{
	TxxMLSchemaStore *schema_store;
	TxxMLInfo *info = self->fxxMLInfo;

	if (info->fxxMLID == SLIM_xxML_ANON) {
		schema_store = TAnonMLInfo_SchemaStore(info);
		info = TxxMLSchemaStore_FindInfoByID(schema_store, SLIM_xxML_HTML);
	}
	if (info->fxxMLID == SLIM_xxML_HTML) {
		return (THTMLAttrInfo *)(*info->fGetAttrInfoProc)(self->fxxMLInfo, &self->fNameItem, slim_nil);
	} else {
		return SLIM_TOKEN_HTAT_UNKNOWN;
	}
}

slim_bool
TOutlineAttributes_AppendHTMLItem(TOutlineAttributes *self, TPageOutline *in_outline, THTMLAttrInfo *in_info, slim_char *in_s, slim_int in_len)
{
	TOutlineNameID nameid;
	TxxMLInfo *info;
	slim_int flag;

	info = TxxMLSchemaStore_FindInfoByID(in_outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, &in_info->fBase);
	switch (in_info->fBase.fID) {
	case SLIM_TKID_HTAT_id:
		flag = SLIM_MLAT_FLAG_ID;
		break;
	case SLIM_TKID_HTAT_name:
		flag = SLIM_MLAT_FLAG_NAME;
		break;
	case SLIM_TKID_HTAT_class:
		flag = SLIM_MLAT_FLAG_CLASS;
		break;
	case SLIM_TKID_HTAT_style:
		flag = SLIM_MLAT_FLAG_STYLE;
		break;
	case SLIM_TKID_HTAT_lang:
		flag = SLIM_MLAT_FLAG_LANG;
		break;
	case SLIM_TKID_HTAT_title:
		flag = SLIM_MLAT_FLAG_TITLE;
		break;
	default:
		/* Ugh!: xml:id, xml:lang */
		flag = SLIM_FLAG_NONE;
		break;
	}
	return TOutlineAttributes_AppendItem(self, in_outline, &nameid, in_s, in_len, flag);
}

slim_pix
TPageOutline_FindHTMLElement(TPageOutline *self)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int tkid;

	pix = TPageOutline_Root(self);
	if (pix) {
		pix = TPageOutline_FirstChild(self, pix);
		while(pix) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_html)
				break;
			pix = TPageOutline_NextItem(self, pix);
		}
	}
	return pix;
}

slim_pix
TPageOutline_FindHTMLHeadElement(TPageOutline *self)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int tkid;

	pix = TPageOutline_FindHTMLElement(self);
	if (pix) {
		pix = TPageOutline_FirstChild(self, pix);
		while(pix) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_head)
				break;
			pix = TPageOutline_NextItem(self, pix);
		}
	}
	return pix;
}

slim_pix
TPageOutline_FindHTMLBodyElement(TPageOutline *self)
{
	slim_pix pix;
	TOutlineItem *item;
	slim_int tkid;

	pix = TPageOutline_FindHTMLHeadElement(self);
	if (pix) {
		pix = TPageOutline_NextItem(self, pix);
		while(pix) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_body)
				break;
			pix = TPageOutline_NextItem(self, pix);
		}
	}
	return pix;
}

slim_pix
TPageOutline_FindHTMLFrameSetElement(TPageOutline *self)
{
	slim_pix pix;

	pix = TPageOutline_FindHTMLHeadElement(self);
	if (pix)
		pix = TPageOutline_NextItem(self, pix);
	return pix;
}

slim_pix
TPageOutline_FindHTMLForm(TPageOutline *self, slim_pix in_node_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix, root_pix, found_pix;
	slim_int dir, tkid;
	TOutlineItem *item;

	TPageOutlineTraverse_Initialize(&trav, in_node_pix, SLIM_UP);
	TPageOutlineTraverse_Prev(&trav, self, &pix, &dir);
	root_pix = TPageOutline_TraverseRootPix(self, in_node_pix);
	found_pix = slim_pix_nil;
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Prev(&trav, self, &pix, &dir);
		if (dir == SLIM_UP){
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_form){
				found_pix = pix;
				break;
			}else if (tkid == SLIM_TKID_HTEL__end_form){
				break;
			}
		}
	}
	return found_pix;
}

slim_pix
TPageOutline_TraverseRootPix(TPageOutline *self, slim_pix in_pix)
{
	slim_pix root_pix, unchain_root_pix, delete_root_pix, sub_pix;

	root_pix = TPageOutline_Root(self);
	unchain_root_pix = self->fUnchainRoot;
	delete_root_pix = self->fDeleteRoot;
	sub_pix = slim_pix_nil;
	while(in_pix) {
		if (in_pix == root_pix)
			return root_pix;
		else if (in_pix == unchain_root_pix || in_pix == delete_root_pix)
			return sub_pix;
		sub_pix = in_pix;
		in_pix = TPageOutline_ParentItem(self, in_pix);
	}
	return sub_pix ? sub_pix : in_pix;
}

slim_pix
TPageOutline_FindHTMLEndFormX(TPageOutline *self, slim_pix in_form_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix, root_pix, found_pix;
	slim_int dir, tkid;
	TOutlineItem *item;
	slim_bool dom_readable;

	TPageOutlineTraverse_Initialize(&trav, in_form_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
	root_pix = TPageOutline_TraverseRootPix(self, in_form_pix);
	found_pix = slim_pix_nil;
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(self, pix);
			dom_readable = TPageOutline_IsDOMReadableItem(self, item);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (dom_readable) {
				if (tkid == SLIM_TKID_HTEL_form) {
					break;
				} else if (tkid == SLIM_TKID_HTEL__end_form) {
					found_pix = pix;
					break;
				}
			}
		}
	}
	return found_pix;
}

slim_pix
TPageOutline_FindHTMLEndForm(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	THTMLElementInfo *info;

	item = TPageOutline_LocateItem(self, in_pix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	TPageOutline_UnlocateItem(self, in_pix);
	if (info->fBase.fID == SLIM_TKID_HTEL_form)
		return TPageOutline_FindHTMLEndFormX(self, in_pix);
	else
		return slim_pix_nil;
}

slim_pix
TPageOutline_HTMLFormLastChild(TPageOutline *self, slim_pix in_pix)
{
	slim_pix end_form_pix, result_pix;

	end_form_pix = TPageOutline_FindHTMLEndFormX(self, in_pix);
	if (end_form_pix) {
		result_pix = TPageOutline_PrevItem(self, end_form_pix);
		while (result_pix != slim_pix_nil) {
			if (TPageOutline_IsDOMReadableNode(self, result_pix)) {
				break;
			}
			result_pix = TPageOutline_PrevItem(self, result_pix);
		}
	} else {
		result_pix = TPageOutline_DOMLastChild(self, in_pix);
	}
	return result_pix;
}

void
TPageOutline_PrepareHTMLAppendChild(TPageOutline *self, slim_pix in_pix, slim_pix *out_pix, slim_pix *out_before_this)
{
	slim_pix end_form_pix;

	end_form_pix = TPageOutline_FindHTMLEndForm(self, in_pix);
	if (end_form_pix) {
		*out_pix = TPageOutline_ParentItem(self, end_form_pix);
		*out_before_this = end_form_pix;
	} else {
		TPageOutline_PrepareAppendChild(self, in_pix, out_pix, out_before_this);
	}
}

/* utility to serialize outline tree */

slim_bool
TPageOutline_SerializeSS(TPageOutline *self, slim_char *in_s, slim_int in_len,
	TString in_str, TStringFormatCookie *in_cookie, slim_bool in_text_asis)
{
	slim_split_ss ss[2];
	slim_int chset;
	slim_bool ok = slim_true;

	if (!in_text_asis) {
		chset = TPageOutline_ContentStringCharSet(self);
		SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
		while (ok && ss[0].len > 0) {
			slim_i18n_splbefore_delim(&ss[0], chset, SLIM_T("<>&"), 3, chset);
			if (ss[1].len > 0) {
				ok = ok && TString_FormatSS(in_str, in_cookie, ss[1].s, ss[1].len);
			}
			if (ss[0].len > 0) {
				slim_i18n_splafter_delim(&ss[0], chset, SLIM_T("<>&"), 3, chset);
				if (ss[1].len > 0) {
					SLIM_ASSERT(ss[1].len == 1);
					switch (*(ss[1].s)) {
					case '<':
						ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("&lt;"), 4);
						break;
					case '>':
						ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("&gt;"), 4);
						break;
					case '&':
						ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("&amp;"), 5);
						break;
					default:
						SLIM_ASSERT(slim_false);
						break;
					}
				} else {
					SLIM_ASSERT(ss[1].len == 0);
					/* must be incomplete multibyte character */
					break;
				}
			}
		}
	} else {
		ok = TString_FormatSS(in_str, in_cookie, in_s, in_len);
	}
	return ok;
}

slim_bool
TPageOutline_SerializeText(TPageOutline *self, TOutlineItem *in_item,
							   TString in_str, TStringFormatCookie *in_cookie, slim_bool in_text_asis)
{
	slim_char *s;
	slim_bool ok;

	s = TPageOutline_LockContentString(self, in_item->uText.fOffset);
	ok = TPageOutline_SerializeSS(self, s, in_item->uText.fLength, in_str, in_cookie, in_text_asis);
	TPageOutline_UnlockContentString(self);
	return ok;
}

slim_bool
TPageOutline_SerializeHTMLAttribute(TPageOutline *self, slim_pix attr_pix,
									TString in_str, TStringFormatCookie *in_cookie)
{
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_split_ss attr_ss, ss[2];
	slim_char *val;
	slim_int chset, len;
	slim_bool ok = slim_true;

	chset = TPageOutline_ContentStringCharSet(self);
	TOutlineAttributesReader_Start(&reader, self, attr_pix);
	while (ok && TOutlineAttributesReader_Next(&reader, &id, &val, &len)) {
		if (!TOutlineNameID_IsHTMLName(id))
			continue;	/* Ugh!: */
		if (TOutlineNameID_Lock(id, slim_false, &attr_ss)) {
			ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C(' '));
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
		} else {
			/* attribute is removed. */
		}
	}
	TOutlineAttributesReader_End(&reader);
	return ok;
}

slim_bool
TPageOutline_SerializeHTMLElement(TPageOutline *self, TOutlineItem *in_item,
								  TString in_str, TStringFormatCookie *in_cookie,
								  slim_int in_dir, slim_bool in_has_child, slim_bool in_xml)
{
	slim_split_ss elem_ss;
	slim_bool ok = slim_true;

	if (in_dir == SLIM_DOWN) {
		if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
			ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('<'));
			ok = ok && TString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
			ok = ok && TPageOutline_SerializeHTMLAttribute(self, in_item->uElement.fAttrPix, in_str, in_cookie);
			if (in_has_child || !in_xml) {
				ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('>'));
			} else {
				ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T(" />"), 3);
			}
			TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
		} else {
			ok = slim_false;
		}
	} else if (in_has_child) {
		if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
			ok = ok && TString_FormatSS(in_str, in_cookie, SLIM_T("</"), 2);
			ok = ok && TString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
			ok = ok && TString_FormatChar(in_str, in_cookie, SLIM_C('>'));
			TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
		} else {
			ok = slim_false;
		}
	}
	return ok;
}

slim_int
TPageOutline_MakeSerializedHTMLString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix,
									  slim_int in_flag, TString *out_string)
{
	TPageOutlineTraverse trav;
	TOutlineItem *outline_item;
	THTMLElementInfo *info;
	TString str;
	TStringFormatCookie cookie;
	slim_pix pix;
	slim_int dir;
	slim_bool has_child, ok, skip, text_asis;

	if (in_end_pix == slim_pix_nil) {
		in_end_pix = TPageOutline_FindHTMLEndForm(self, in_start_pix);
		if (in_end_pix == slim_pix_nil)
			in_end_pix = in_start_pix;
	}

	str = String_NewSS(slim_nil, 0);
	if (str == slim_nil)
		return SLIM_E_NOMEM;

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
				if (!TOutlineItem_IsHTMLElement(outline_item))
					break;	/* Ugh!: */
				info = TOutlineItem_GetHTMLElementInfo(outline_item);
				switch (info->fBase.fID) {
				case SLIM_TKID_HTEL_dummy_removed:
					if (dir == SLIM_DOWN)
						TPageOutlineTraverse_SkipDescendants(&trav);
					skip = slim_true;
					break;
				case SLIM_TKID_HTEL__x_caption:
				case SLIM_TKID_HTEL__x_td:
				case SLIM_TKID_HTEL__x_tr:
				case SLIM_TKID_HTEL_dummy_ignored:
				case SLIM_TKID_HTEL_dummy_viewer_root:
				case SLIM_TKID_HTEL_dummy_viewer_system:
				case SLIM_TKID_HTEL_dummy_viewer_user:
					skip = slim_true;
					break;
				case SLIM_TKID_HTEL__end_form:
					if (dir == SLIM_UP) {
						/* special case */
						ok = TString_FormatSS(str, &cookie, SLIM_T("</form>"), 7);
					}
					skip = slim_true;
					break;
				case SLIM_TKID_HTEL_form:
					if (dir == SLIM_DOWN)
						skip = slim_false;
					else
						skip = slim_true;
					break;
				default:
					skip = slim_false;
					break;
				}
				if (!skip) {
					switch(info->fParserType) {
					case SLIM_HTELEM_PARSER_EMPTY:
					case SLIM_HTELEM_PARSER_META:
					case SLIM_HTELEM_PARSER_BASE:
					case SLIM_HTELEM_PARSER_LINK:
					case SLIM_HTELEM_PARSER_COL:
					case SLIM_HTELEM_PARSER_FRAME:
					case SLIM_HTELEM_PARSER_INPUT:
					case SLIM_HTELEM_PARSER_AREA:
						has_child = slim_false;
						SLIM_ASSERT(TPageOutline_FirstChild(self, pix) == slim_pix_nil);
						break;
					default:
						has_child = slim_true;
						break;
					}
					ok = TPageOutline_SerializeHTMLElement(self, outline_item,
						str, &cookie, dir, has_child, (in_flag & SLIM_OUTLINE_SERIALIZE_XML));
				}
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
			return SLIM_E_NOMEM;
		}
	}
	TString_EndFormat(str, &cookie);
	*out_string = str;
	return SLIM_E_OK;
}

slim_bool
TPageOutline_HTMLAttrIsModifiable(TPageOutline *self, slim_pix in_outline_pix,
								  THTMLElementInfo *in_element_info, THTMLAttrInfo *in_attr_info)
{
	/* temporary guard for unsupported attributes */
	switch (in_attr_info->fBase.fID) {
	case SLIM_TKID_HTAT_onload:
	case SLIM_TKID_HTAT_onunload:
	case SLIM_TKID_HTAT_onerror:
	case SLIM_TKID_HTAT_onclick:
	case SLIM_TKID_HTAT_onmousedown:
	case SLIM_TKID_HTAT_onmouseup:
	case SLIM_TKID_HTAT_onmouseover:
	case SLIM_TKID_HTAT_onmousemove:
	case SLIM_TKID_HTAT_onmouseout:
	case SLIM_TKID_HTAT_onfocus:
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_TKID_HTAT_onfullscreenchange:
#endif
	case SLIM_TKID_HTAT_onblur:
	case SLIM_TKID_HTAT_onkeypress:
	case SLIM_TKID_HTAT_onkeydown:
	case SLIM_TKID_HTAT_onkeyup:
	case SLIM_TKID_HTAT_onsubmit:
	case SLIM_TKID_HTAT_onreset:
	case SLIM_TKID_HTAT_onselect:
	case SLIM_TKID_HTAT_onchange:
	case SLIM_TKID_HTAT_onabort:
	case SLIM_TKID_HTAT_oncanplay:
	case SLIM_TKID_HTAT_oncanplaythrough:
	case SLIM_TKID_HTAT_ondurationchange:
	case SLIM_TKID_HTAT_onemptied:
	case SLIM_TKID_HTAT_onended:
	case SLIM_TKID_HTAT_onloadeddata:
	case SLIM_TKID_HTAT_onloadedmetadata:
	case SLIM_TKID_HTAT_onloadstart:
	case SLIM_TKID_HTAT_onpause:
	case SLIM_TKID_HTAT_onplay:
	case SLIM_TKID_HTAT_onplaying:
	case SLIM_TKID_HTAT_onprogress:
	case SLIM_TKID_HTAT_onratechange:
	case SLIM_TKID_HTAT_onseeked:
	case SLIM_TKID_HTAT_onseeking:
	case SLIM_TKID_HTAT_onstalled:
	case SLIM_TKID_HTAT_onsuspend:
	case SLIM_TKID_HTAT_ontimeupdate:
	case SLIM_TKID_HTAT_onvolumechange:
	case SLIM_TKID_HTAT_onwaiting:
	case SLIM_TKID_HTAT_onpopstate:
		return slim_true;
	case SLIM_TKID_HTAT_class:
	case SLIM_TKID_HTAT_id:
		return slim_true;
	case SLIM_TKID_HTAT_name:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_frame:
		case SLIM_TKID_HTEL_iframe:
		case SLIM_TKID_HTEL_object:
			return slim_false;
		default:
			return slim_true;
		}
		break;
	case SLIM_TKID_HTAT_pattern:
		return slim_true;
	case SLIM_TKID_HTAT_style:
	case SLIM_TKID_HTAT_dir:
	case SLIM_TKID_HTAT_width:
	case SLIM_TKID_HTAT_height:
	case SLIM_TKID_HTAT_align:
	case SLIM_TKID_HTAT_noshade:
	case SLIM_TKID_HTAT_hspace:
	case SLIM_TKID_HTAT_vspace:
	case SLIM_TKID_HTAT_text:
	case SLIM_TKID_HTAT_background:
	case SLIM_TKID_HTAT_bgcolor:
	case SLIM_TKID_HTAT_bgproperties:
	case SLIM_TKID_HTAT_topmargin:
	case SLIM_TKID_HTAT_rightmargin:
	case SLIM_TKID_HTAT_bottommargin:
	case SLIM_TKID_HTAT_leftmargin:
	case SLIM_TKID_HTAT_clear:
	case SLIM_TKID_HTAT_cellspacing:
	case SLIM_TKID_HTAT_cellpadding:
		return slim_true;
	case SLIM_TKID_HTAT_marginwidth:
	case SLIM_TKID_HTAT_marginheight:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_frame:
		case SLIM_TKID_HTEL_iframe:
			return slim_false;
		default:
			return slim_true;
		}
	case SLIM_TKID_HTAT_border:
		return slim_true;
	case SLIM_TKID_HTAT_color:
	case SLIM_TKID_HTAT_face:
		return slim_true;
	case SLIM_TKID_HTAT_size:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_basefont:
			return slim_false;
		default:
			return slim_true;
		}
	case SLIM_TKID_HTAT_cols:
	case SLIM_TKID_HTAT_rows:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_textarea:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_HTAT_href:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_a:
		case SLIM_TKID_HTEL_area:
		case SLIM_TKID_HTEL_link:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_HTAT_shape:
	case SLIM_TKID_HTAT_coords:
	case SLIM_TKID_HTAT_usemap:
		return slim_true;
	case SLIM_TKID_HTAT_type:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_link:
		case SLIM_TKID_HTEL_style:
		case SLIM_TKID_HTEL_ul:
		case SLIM_TKID_HTEL_ol:
		case SLIM_TKID_HTEL_dir:
		case SLIM_TKID_HTEL_menu:
		case SLIM_TKID_HTEL_li:
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_source:
#endif /* SLIM_CONFIG_USE_MEDIA */
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_TKID_HTAT_rel:
	case SLIM_TKID_HTAT_media:
	case SLIM_TKID_HTAT_title:
		return slim_true;
	case SLIM_TKID_HTAT_label:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_option:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_HTAT_value:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_output:
		case SLIM_TKID_HTEL_input:
		case SLIM_TKID_HTEL_button:
		case SLIM_TKID_HTEL_option:
		case SLIM_TKID_HTEL_textarea:
		case SLIM_TKID_HTEL_progress:
		case SLIM_TKID_HTEL_li:
		case SLIM_TKID_HTEL_param:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_HTAT_checked:
	case SLIM_TKID_HTAT_selected:
	case SLIM_TKID_HTAT_disabled:
	case SLIM_TKID_HTAT_readonly:
	case SLIM_TKID_HTAT_required:
	case SLIM_TKID_HTAT_maxlength:
	case SLIM_TKID_HTAT_placeholder:
	case SLIM_TKID_HTAT_enctype:
	case SLIM_TKID_HTAT_target:
	case SLIM_TKID_HTAT_action:
	case SLIM_TKID_HTAT_method:
	case SLIM_TKID_HTAT_accept_charset:
	case SLIM_TKID_HTAT_multiple:
		return slim_true;
	case SLIM_TKID_HTAT_max:
	case SLIM_TKID_HTAT_min:
		return slim_true;
	case SLIM_TKID_HTAT_charset:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_link:
			return slim_true;
		default:
			return slim_false;
		}
		return slim_true;
	case SLIM_TKID_HTAT_src:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_script:
		case SLIM_TKID_HTEL_iframe:
		case SLIM_TKID_HTEL_img:
		case SLIM_TKID_HTEL_input:
#ifdef SLIM_CONFIG_USE_MEDIA
		case SLIM_TKID_HTEL_audio:
		case SLIM_TKID_HTEL_source:
		case SLIM_TKID_HTEL_video:
#endif /* SLIM_CONFIG_USE_MEDIA */
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_HTAT_lowsrc:
		return slim_true;
	case SLIM_TKID_HTAT_alt:
	case SLIM_TKID_HTAT_UNKNOWN:
		return slim_true;
	case SLIM_TKID_HTAT_behavior:
	case SLIM_TKID_HTAT_direction:
	case SLIM_TKID_HTAT_loop:
	case SLIM_TKID_HTAT_scrolldelay:
		return slim_true;
	case SLIM_TKID_HTAT_for:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_label:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_TKID_HTAT_http_equiv:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_meta:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_TKID_HTAT_step:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_input:
			return slim_true;
		default:
			return slim_false;
		}
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTAT_autoplay:
	case SLIM_TKID_HTAT_controls:
	case SLIM_TKID_HTAT_poster:
	case SLIM_TKID_HTAT_preload:
		switch (in_element_info->fBase.fID) {
		case SLIM_TKID_HTEL_audio:
		case SLIM_TKID_HTEL_video:
			return slim_true;
		default:
			return slim_false;
		}
#endif /* SLIM_CONFIG_USE_MEDIA */
/* FIX #0218836 -s */
	case SLIM_TKID_HTAT_accesskey:
		return slim_true;
/* FIX #0218836 -e */
	case SLIM_TKID_HTAT_alink:	/* body */
	case SLIM_TKID_HTAT_vlink:	/* body */
	case SLIM_TKID_HTAT_link:	/* body */
	case SLIM_TKID_HTAT_onscroll:	/* body */
	case SLIM_TKID_HTAT_frameborder:	/* frame */
	case SLIM_TKID_HTAT_scrolling:	/* frame */
	case SLIM_TKID_HTAT_frame:	/* table */
	case SLIM_TKID_HTAT_rules:	/* table */
	case SLIM_TKID_HTAT_valign:	/* table */
	case SLIM_TKID_HTAT_bordercolor:	/* table frame */
	case SLIM_TKID_HTAT_data:
	default:
		return slim_false;
	}
}

void
TPageOutline_SetDocTypeMode(TPageOutline *self, slim_bool in_full_standards, slim_bool in_quirks)
{
	if (in_quirks) {
		self->fFlag |= SLIM_OUTLINE_HTMLQUIRKSMODE;
	} else {
		self->fFlag &= ~SLIM_OUTLINE_HTMLQUIRKSMODE;
	}
	if (in_full_standards) {
		self->fFlag |= SLIM_OUTLINE_FULLSTANDARDSMODE;
	} else {
		self->fFlag &= ~SLIM_OUTLINE_FULLSTANDARDSMODE;
	}
}

slim_bool
TPageOutline_CheckHTMLScriptType(TPageOutline *self, slim_pix in_pix)
{
	slim_char *s;
	slim_int off, len, type;
	slim_bool ok;

	ok = slim_true;

	if (TPageOutline_FindHTMLElementAttributeByTKID(self, in_pix, SLIM_TKID_HTAT_type, &off, &len)
		&& len > 0) {
		s = TPageOutline_LocateContentString(self, off);
		type = slim_www_check_script_mime(s, len);
		if (type == SLIM_SCRIPT_MIME_NOT_SCRIPT || type == SLIM_SCRIPT_MIME_PARAM_ERROR) {
			ok = slim_false;
		}
		TPageOutline_UnlocateContentString(self);
	} else if (TPageOutline_FindHTMLElementAttributeByTKID(self, in_pix, SLIM_TKID_HTAT_language, &off, &len)
			   && len > 0) {
		s = TPageOutline_LocateContentString(self, off);
		ok = slim_www_check_script_type(s, len, slim_false);
		TPageOutline_UnlocateContentString(self);
	}
	return ok;
}

slim_int
THTMLElementInfo_AttrInfoAcceptEventType(THTMLElementInfo *self, THTMLAttrInfo *in_attr_info)
{
	slim_int event_type = SLIM_PAGEEVENT_TYPEID_NONE;

	/* Ugh!: check invalid combination of element and event handler */
	switch (in_attr_info->fBase.fID) {
	case SLIM_TKID_HTAT_onload: event_type = SLIM_PAGEEVENT_TYPEID_LOAD; break;
	case SLIM_TKID_HTAT_onunload:
		if ((self->fBase.fID == SLIM_TKID_HTEL_body) || (self->fBase.fID == SLIM_TKID_HTEL_frameset)) {
			event_type = SLIM_PAGEEVENT_TYPEID_UNLOAD;
		}
		break;
	case SLIM_TKID_HTAT_onabort: event_type = SLIM_PAGEEVENT_TYPEID_ABORT; break;
	case SLIM_TKID_HTAT_onerror: event_type = SLIM_PAGEEVENT_TYPEID_ERROR; break;
	case SLIM_TKID_HTAT_onclick: event_type = SLIM_PAGEEVENT_TYPEID_CLICK; break;
	case SLIM_TKID_HTAT_oncontextmenu: event_type = SLIM_PAGEEVENT_TYPEID_CONTEXTMENU; break;
	case SLIM_TKID_HTAT_ondblclick: event_type = SLIM_PAGEEVENT_TYPEID_DBLCLICK; break;
	case SLIM_TKID_HTAT_onmousedown: event_type = SLIM_PAGEEVENT_TYPEID_MOUSEDOWN; break;
	case SLIM_TKID_HTAT_onmouseup: event_type = SLIM_PAGEEVENT_TYPEID_MOUSEUP; break;
	case SLIM_TKID_HTAT_onmouseover: event_type = SLIM_PAGEEVENT_TYPEID_MOUSEOVER; break;
	case SLIM_TKID_HTAT_onmousemove: event_type = SLIM_PAGEEVENT_TYPEID_MOUSEMOVE; break;
	case SLIM_TKID_HTAT_onmouseout: event_type = SLIM_PAGEEVENT_TYPEID_MOUSEOUT; break;
	case SLIM_TKID_HTAT_onmousewheel: event_type = SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL; break;
	case SLIM_TKID_HTAT_onfocus: event_type = SLIM_PAGEEVENT_TYPEID_FOCUS; break;
	case SLIM_TKID_HTAT_onblur: event_type = SLIM_PAGEEVENT_TYPEID_BLUR; break;
	case SLIM_TKID_HTAT_onkeypress: event_type = SLIM_PAGEEVENT_TYPEID_KEYPRESS; break;
	case SLIM_TKID_HTAT_onkeydown: event_type = SLIM_PAGEEVENT_TYPEID_KEYDOWN; break;
	case SLIM_TKID_HTAT_onkeyup: event_type = SLIM_PAGEEVENT_TYPEID_KEYUP; break;
	case SLIM_TKID_HTAT_oncanplay: event_type = SLIM_PAGEEVENT_TYPEID_CANPLAY; break;
	case SLIM_TKID_HTAT_oncanplaythrough: event_type = SLIM_PAGEEVENT_TYPEID_CANPLAYTHROUGH; break;
	case SLIM_TKID_HTAT_ondurationchange: event_type = SLIM_PAGEEVENT_TYPEID_DURATIONCHANGE; break;
	case SLIM_TKID_HTAT_onemptied: event_type = SLIM_PAGEEVENT_TYPEID_EMPTIED; break;
	case SLIM_TKID_HTAT_onended: event_type = SLIM_PAGEEVENT_TYPEID_ENDED; break;
	case SLIM_TKID_HTAT_onloadeddata: event_type = SLIM_PAGEEVENT_TYPEID_LOADEDDATA; break;
	case SLIM_TKID_HTAT_onloadedmetadata: event_type = SLIM_PAGEEVENT_TYPEID_LOADEDMETADATA; break;
	case SLIM_TKID_HTAT_onloadstart: event_type = SLIM_PAGEEVENT_TYPEID_LOADSTART; break;
	case SLIM_TKID_HTAT_onpause: event_type = SLIM_PAGEEVENT_TYPEID_PAUSE; break;
	case SLIM_TKID_HTAT_onplay: event_type = SLIM_PAGEEVENT_TYPEID_PLAY; break;
	case SLIM_TKID_HTAT_onplaying: event_type = SLIM_PAGEEVENT_TYPEID_PLAYING; break;
	case SLIM_TKID_HTAT_onpopstate: event_type = SLIM_PAGEEVENT_TYPEID_POPSTATE; break;
	case SLIM_TKID_HTAT_onprogress: event_type = SLIM_PAGEEVENT_TYPEID_PROGRESS; break;
	case SLIM_TKID_HTAT_onratechange: event_type = SLIM_PAGEEVENT_TYPEID_RATECHANGE; break;
	case SLIM_TKID_HTAT_onseeked: event_type = SLIM_PAGEEVENT_TYPEID_SEEKED; break;
	case SLIM_TKID_HTAT_onseeking: event_type = SLIM_PAGEEVENT_TYPEID_SEEKING; break;
	case SLIM_TKID_HTAT_onstalled: event_type = SLIM_PAGEEVENT_TYPEID_STALLED; break;
	case SLIM_TKID_HTAT_onsuspend: event_type = SLIM_PAGEEVENT_TYPEID_SUSPEND; break;
	case SLIM_TKID_HTAT_ontimeupdate: event_type = SLIM_PAGEEVENT_TYPEID_TIMEUPDATE; break;
	case SLIM_TKID_HTAT_onvolumechange: event_type = SLIM_PAGEEVENT_TYPEID_VOLUMECHANGE; break;
	case SLIM_TKID_HTAT_onwaiting: event_type = SLIM_PAGEEVENT_TYPEID_WAITING; break;
	case SLIM_TKID_HTAT_onsubmit:
		if (self->fBase.fID != SLIM_TKID_HTEL_form)
			break;
		event_type = SLIM_PAGEEVENT_TYPEID_SUBMIT;
		break;
	case SLIM_TKID_HTAT_onreset:
		if (self->fBase.fID != SLIM_TKID_HTEL_form)
			break;
		event_type = SLIM_PAGEEVENT_TYPEID_RESET;
		break;
	case SLIM_TKID_HTAT_onselect: event_type = SLIM_PAGEEVENT_TYPEID_SELECT; break;
	case SLIM_TKID_HTAT_onchange: event_type = SLIM_PAGEEVENT_TYPEID_CHANGE; break;
	case SLIM_TKID_HTAT_onscroll: event_type = SLIM_PAGEEVENT_TYPEID_SCROLL; break;
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_TKID_HTAT_onStreamEvent:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT;
		break;
	case SLIM_TKID_HTAT_onChannelChangeError:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR; 
		break;
	case SLIM_TKID_HTAT_onChannelChangeSucceeded:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED; 
		break;
	case SLIM_TKID_HTAT_onFullScreenChange:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE; 
		break;
	case SLIM_TKID_HTAT_onPlayStateChange:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE; 
		break;
	case SLIM_TKID_HTAT_onLowMemory:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY;
		break;
	case SLIM_TKID_HTAT_onApplicationLoaded:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED; 
		break;
	case SLIM_TKID_HTAT_onApplicationUnloaded:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED; 
		break;
	case SLIM_TKID_HTAT_onDownloadStateChange:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE; 
		break;
	case SLIM_TKID_HTAT_onPlaySpeedChanged:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED; 
		break;
	case SLIM_TKID_HTAT_onPlayPositionChanged:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED;
		break;
	case SLIM_TKID_HTAT_onRecordingEvent:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT; 
		break;
	case SLIM_TKID_HTAT_onProgrammesChanged:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED; 
		break;
	case SLIM_TKID_HTAT_onParentalRatingChange:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE; 
		break;
	case SLIM_TKID_HTAT_onParentalRatingError:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR; 
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_TKID_HTAT_onApplicationLoadError:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR;
		break;
#endif
/*	case SLIM_TKID_HTAT_onDRMMessageResult:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT; 
		break;
	case SLIM_TKID_HTAT_onDRMRightsError:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR; 
		break;
	case SLIM_TKID_HTAT_onContentPurchase:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE; 
		break;
	case SLIM_TKID_HTAT_onContentPurchaseMessageReceived:
		event_type = SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED; 
		break;
*/
#endif
	default:
		break;
	}
	return event_type;
}
