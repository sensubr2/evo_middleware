/*
	slim_dom1_attr.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/inet/inetp.h>

#define TDOM1AttrInfo_GetItemName(self)	(DOM1AttrInfo_GetItemName((self)->fBase.fID))
static TDOMString TScriptEngine_MakeTagNameString(TScriptEngine in_engine, TDOMObj in_obj, slim_bool in_prefix);

static TDOMMethodInfo*
DOM1MethodInfo_FindEnum(TDOMModuleEntry *in_entry, slim_char *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc, slim_split_ss *out_name)
{
	TDOM1MethodInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM1M_TOKENS)
			info = (TDOM1MethodInfo *)&cSlim_Token_DOM1M[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM1MethodInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = &in_entry->fMethodProcTable[info->fBase.fID];
		}
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, DOM1MethodInfo_GetItemName(info->fBase.fID),
				DOM1MethodInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMMethodInfo *)info;
}

static TDOMAttrInfo*
DOM1AttrInfo_FindEnum(TDOMModuleEntry *in_entry, slim_char *in_s, slim_int in_len, TDOMAttrProc *out_proc, slim_split_ss *out_name)
{
	TDOM1AttrInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM1A_TOKENS)
			info = (TDOM1AttrInfo *)&cSlim_Token_DOM1A[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM1AttrInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = in_entry->fAttrProcTable[info->fBase.fID];
		}
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, DOM1AttrInfo_GetItemName(info->fBase.fID),
				DOM1AttrInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMAttrInfo *)info;
}

void
DOM1_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque)
{
	/* check this object is DOM object or not */
	TScriptEngineClass *engine_class;
	slim_int iftype, module;
	TDOMMethodInfo *method_info = (TDOMMethodInfo*)(in_opaque);
	engine_class = TScriptEngine_Class(self);
	
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetTypeError(self);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	module = DOMIF_GetModuleNum(iftype);
	if (module != 1) {
		TScriptEngine_SetTypeError(self);
		return;
	}
	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSecurityException(self);
		return;
	}
}

void
TDOMModuleEntry_DOM1_Init(TDOMModuleEntry *self)
{
	self->fMethodFind = DOM1MethodInfo_FindEnum;
	self->fAttrFind = DOM1AttrInfo_FindEnum;
	self->fPreCheck = DOM1_MethodPreCheck;
	self->fCheckIF = TDOM1MethodAttrInfo_CheckIF;
	self->fInfo = (TDOMIFInfo *)gSlim_DOM1IFInfo;
	self->fItemSize = sizeof(gSlim_DOM1IFInfo[0]);

	TDOMModuleEntry_SetDOM1IFNameTable(self);
	TDOMModuleEntry_SetDOM1MethodProcTable(self);
	TDOMModuleEntry_SetDOM1AttrProcTable(self);
}

slim_bool
DOM1_MixAttr_DOMString_HTMLCollection_long_rows(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool readonly;
	
    SLIM_ENTER(DOM1_MixAttr_DOMString_HTMLCollection_long_rows);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_HTMLCollection_long_rows"));
    /* 
        Read & Write, Readonly are mixed attribute
        [rows] is readonly in 
			HTMLTableElement(HTMLCollection),
			HTMLTableSectionElement(HTMLCollection)
        [rows] is read/write in 
			HTMLFrameSetElement(DOMString_attr),
			HTMLTextAreaElement(long_attr)
    */

	readonly = (in_objiftype == SLIM_DOM1_IF_HTMLTableElement) ||
		       (in_objiftype == SLIM_DOM1_IF_HTMLTableSectionElement);

	if (!out_val) {
		/* check readonly or not */
		return !readonly;
	}
	
	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		}
		return CreateSimpleListWithToken(SLIM_DOM1_IF_HTMLCollection, SLIM_TKNAM_HTEL_tr, SLIM_DOM_READWRITE, slim_true);
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLFrameSetElement) {
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false);
		return slim_true;
	} else {
		SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement);
		DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_rows, out_val, in_get);
		return slim_true;
	}
}


slim_bool
DOM1_MixAttr_DOMString_name(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool readonly;
	TDOMString name;
	
    SLIM_ENTER(DOM1_MixAttr_DOMString_name);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_name"));
    /* 
        Read & Write, Readonly are mixed attribute
        [name] is readonly in 
			Attr(DOMString),
			DocumentType(DOMString)
        [name] is read/write in 
			HTMLAnchorElement(DOMString_attr),
			HTMLAppletElement(DOMString_attr),
			HTMLButtonElement(DOMString_attr),
			HTMLFormElement(DOMString_attr),
			HTMLFrameElement(DOMString_attr),
			HTMLIFrameElement(DOMString_attr),
			HTMLImageElement(DOMString_attr),
			HTMLInputElement(DOMString_attr),
			HTMLMapElement(DOMString_attr),
			HTMLMetaElement(DOMString_attr),
			HTMLObjectElement(DOMString_attr),
			HTMLParamElement(DOMString_attr),
			HTMLSelectElement(DOMString_attr),
			HTMLTextAreaElement(DOMString_attr)
    */

	readonly = ((in_objiftype == SLIM_DOM1_IF_Attr) ||
				(in_objiftype == SLIM_DOM1_IF_DocumentType));

	if (!out_val) {
		/* check readonly or not */
		return !readonly;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		}
		if (in_objiftype == SLIM_DOM1_IF_Attr) {
			name = DOMUtil_MakeAttributeNameAttrNode(in_engine, in_obj);
			if (name) {
				TDOMValue_SetNewDOMString(out_val, name);
			}
			return slim_true;
		}
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}

	DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_name, out_val, in_get, slim_false);
	return slim_true;
}


slim_bool
DOM1_MixAttr_DOMString_target(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool readonly;
	
    SLIM_ENTER(DOM1_MixAttr_DOMString_target);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_target"));
    /* 
        Read & Write, Readonly are mixed attribute
        [target] is readonly in 
			ProcessingInstruction(DOMString)
        [target] is read/write in 
			HTMLAnchorElement(DOMString_attr),
			HTMLAreaElement(DOMString_attr),
			HTMLBaseElement(DOMString_attr),
			HTMLFormElement(DOMString_attr),
			HTMLLinkElement(DOMString_attr)
    */


	readonly = (in_objiftype == SLIM_DOM1_IF_ProcessingInstruction);

	if (!out_val) {
		/* check readonly or not */
		return !readonly;
	}
	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		}
		/* Processing Instruction's target is the same as nodeName */
		return DOM1_ROAttr_DOMString_nodeName(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
	}

	DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_target, out_val, in_get, slim_false);
	return slim_true;
}

slim_bool
TPageOutline_SerializeSSDOMString(TPageOutline *self, slim_char *in_s, slim_int in_len,
								TDOMString in_str, TDOMStringFormatCookie *in_cookie, slim_bool in_text_asis)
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
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, ss[1].s, ss[1].len);
			}
			if (ss[0].len > 0) {
				slim_i18n_splafter_delim(&ss[0], chset, SLIM_T("<>&"), 3, chset);
				if (ss[1].len > 0) {
					SLIM_ASSERT(ss[1].len == 1);
					switch (*(ss[1].s)) {
					case '<':
						ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("&lt;"), 4);
						break;
					case '>':
						ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("&gt;"), 4);
						break;
					case '&':
						ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("&amp;"), 5);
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
		ok = TDOMString_FormatSS(in_str, in_cookie, in_s, in_len);
	}
	return ok;
}

slim_bool
TPageOutline_SerializeHTMLAttributeDOMString(TPageOutline *self, slim_pix attr_pix,
											TDOMString in_str, TDOMStringFormatCookie *in_cookie)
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
		if (!TOutlineNameID_IsHTMLName(id)) {
			continue;	/* Ugh!: */
		}
		if (TOutlineNameID_Lock(id, slim_false, &attr_ss)) {
			ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C(' '));
			ok = ok && TDOMString_FormatSS(in_str, in_cookie, attr_ss.s, attr_ss.len);
			if (len > 0) {
				SLIM_SPLIT_SS_SET(ss[0], val, len);
				if (slim_i18n_splboth_char(&ss[0], chset, SLIM_T("\""), 1, chset)) {
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\'"), 2);
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, val, len);
					ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('\''));
				} else {
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\""), 2);
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, val, len);
					ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('\"'));
				}
			} else {
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\"\""), 3);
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
TPageOutline_SerializeTextDOMString(TPageOutline *self, TOutlineItem *in_item,
									TDOMString in_str, TDOMStringFormatCookie *in_cookie, slim_bool in_text_asis)
{
	slim_char *s;
	slim_bool ok;

	s = TPageOutline_LockContentString(self, in_item->uText.fOffset);
	ok = TPageOutline_SerializeSSDOMString(self, s, in_item->uText.fLength, in_str, in_cookie, in_text_asis);
	TPageOutline_UnlockContentString(self);
	return ok;
}

slim_bool
TPageOutline_SerializeHTMLElementDOMString(TPageOutline *self, TOutlineItem *in_item,
										TDOMString in_str, TDOMStringFormatCookie *in_cookie,
										slim_int in_dir, slim_bool in_has_child, slim_bool in_xml)
{
	slim_split_ss elem_ss;
	slim_bool ok = slim_true;

	if (in_dir == SLIM_DOWN) {
		if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
			ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('<'));
			ok = ok && TDOMString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
			ok = ok && TPageOutline_SerializeHTMLAttributeDOMString(self, in_item->uElement.fAttrPix, in_str, in_cookie);
			if (in_has_child || !in_xml) {
				ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('>'));
			} else {
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T(" />"), 3);
			}
			TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
		} else {
			ok = slim_false;
		}
	} else if (in_has_child) {
		if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
			ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("</"), 2);
			ok = ok && TDOMString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
			ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('>'));
			TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
		} else {
			ok = slim_false;
		}
	}
	return ok;
}

slim_bool
TPageOutline_SerializePINodeDOMString(TPageOutline *self, slim_pix in_outline_pix, TOutlineItem *in_item,
									TDOMString in_str, TDOMStringFormatCookie *in_cookie, slim_int in_flag)
{
	slim_char *s;
	slim_bool ok;

	if (in_flag & (SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER|SLIM_OUTLINE_SERIALIZE_TEXTONLY)) {
		/* textContent, innerText */
		ok = slim_true;
	} else {
		/* innerHTML, serializeToString */
		ok = TDOMString_FormatSS(in_str, in_cookie, SLIM_T("<?"), 2);
		s = TPageOutline_LockContentString(self, in_item->uPI.fTarget.off);
		ok = ok && TPageOutline_SerializeSSDOMString(self, s, in_item->uPI.fTarget.len, in_str, in_cookie, slim_true);
		TPageOutline_UnlockContentString(self);
		ok = TDOMString_FormatSS(in_str, in_cookie, SLIM_T(" "), 1);
		s = TPageOutline_LockContentString(self, in_item->uPI.fData.off);
		ok = ok && TPageOutline_SerializeSSDOMString(self, s, in_item->uPI.fData.len, in_str, in_cookie, slim_true);
		TPageOutline_UnlockContentString(self);
		ok = TDOMString_FormatSS(in_str, in_cookie, SLIM_T("?>"), 2);
	}
	return ok;
}

slim_int
TPageOutline_MakeSerializedHTMLDOMString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix,
										slim_int in_flag, TDOMString *out_string)
{
	TPageOutlineTraverse trav;
	TOutlineItem *outline_item;
	THTMLElementInfo *info;
	TDOMString str;
	TDOMStringFormatCookie cookie;
	slim_pix pix;
	slim_int dir;
	slim_bool has_child, ok, skip, text_asis;

	if (in_end_pix == slim_pix_nil) {
		in_end_pix = TPageOutline_FindHTMLEndForm(self, in_start_pix);
		if (in_end_pix == slim_pix_nil)
			in_end_pix = in_start_pix;
	}

	str = DOMString_NewSS(slim_nil, 0);
	if (str == slim_nil) {
		return SLIM_E_NOMEM;
	}

	TDOMString_StartFormat(str, &cookie);
	TPageOutlineTraverse_Initialize(&trav, in_start_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_end_pix, SLIM_UP)) {
			break;
		}
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (!(in_flag & SLIM_OUTLINE_SERIALIZE_INCLUDESELF)) {
			if (pix == in_start_pix && dir == SLIM_DOWN) {
				continue;
			}
			if (pix == in_end_pix && dir == SLIM_UP) {
				break;
			}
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
					ok = TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, text_asis);
				}
				break;
			case SLIM_OUTLINE_TYPEID_COMMENT:
				if (in_flag & SLIM_OUTLINE_SERIALIZE_TEXTONLY) {
					break;
				}
				if (dir == SLIM_DOWN) {
					ok = TDOMString_FormatSS(str, &cookie, SLIM_T("<!--"), 4);
					ok = ok && TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, slim_true);
					ok = ok && TDOMString_FormatSS(str, &cookie, SLIM_T("-->"), 3);
				}
				break;
			case SLIM_OUTLINE_TYPEID_CDATASECTION:
				if (dir == SLIM_DOWN) {
					if (in_flag & SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER) {
						ok = TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, slim_true);
					} else {
						ok = TDOMString_FormatSS(str, &cookie, SLIM_T("<![CDATA["), 9);
						ok = ok && TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, slim_true);
						ok = ok && TDOMString_FormatSS(str, &cookie, SLIM_T("]]>"), 3);
					}
				}
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				if (in_flag & SLIM_OUTLINE_SERIALIZE_TEXTONLY) {
					break;
				}
				if (!TOutlineItem_IsHTMLElement(outline_item)) {
					break;	/* Ugh!: */
				}
				info = TOutlineItem_GetHTMLElementInfo(outline_item);
				switch (info->fBase.fID) {
				case SLIM_TKID_HTEL_dummy_removed:
					if (dir == SLIM_DOWN) {
						TPageOutlineTraverse_SkipDescendants(&trav);
					}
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
						ok = TDOMString_FormatSS(str, &cookie, SLIM_T("</form>"), 7);
					}
					skip = slim_true;
					break;
				case SLIM_TKID_HTEL_form:
					if (dir == SLIM_DOWN) {
						skip = slim_false;
					} else {
						skip = slim_true;
					}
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
					ok = TPageOutline_SerializeHTMLElementDOMString(self, outline_item,
						str, &cookie, dir, has_child, (in_flag & SLIM_OUTLINE_SERIALIZE_XML));
				}
				break;
			case SLIM_OUTLINE_TYPEID_PI:
				if (dir == SLIM_DOWN) {
					ok = TPageOutline_SerializePINodeDOMString(self, pix, outline_item, str, &cookie, in_flag);
				}
				break;
			default:
				break;
			}
		}
		TPageOutline_UnlockItem(self, pix);
		if (!ok) {
			TDOMString_EndFormat(str, &cookie);
			TDOMString_Delete(str);
			return SLIM_E_NOMEM;
		}
	}
	TDOMString_EndFormat(str, &cookie);
	*out_string = str;
	return SLIM_E_OK;
}

slim_bool
DOM1_MixAttr_DOMString_text(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_MixAttr_DOMString_text);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_text"));
    /* 
        Read & Write, Readonly are mixed attribute
        [text] is readonly in 
			HTMLOptionElement(DOMString) 	but, can be written  NS, Opera 
        [text] is read/write in 
			HTMLBodyElement(DOMString_attr),
			HTMLScriptElement(DOMString),
			HTMLTitleElement(DOMString)
    */

	if (!out_val) {
		return slim_true; /* always readable and writable */
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement) {
		slim_pix tree_pix;
		slim_char *s;
		slim_int err, len, flag;
		TNetDoc *netdoc;
		TPageOutline *outline;
		TDOMString dom_str;
		TInvokerInfo invoker;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			return slim_false;
		}
		outline = TNetDoc_PageOutline(netdoc);

		if (in_get) {
			if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}
			flag = SLIM_OUTLINE_SERIALIZE_TEXTONLY | SLIM_OUTLINE_SERIALIZE_TEXTASIS | SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER;
			err = TPageOutline_MakeSerializedHTMLDOMString(outline, tree_pix, slim_pix_nil, flag, &dom_str);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				TDOMValue_SetUndefined(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_val, dom_str);
		} else {
			dom_str = TDOMValue_ToDOMString(out_val);
			if (!dom_str) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
			s = TDOMString_Lock(dom_str);
			len = TDOMString_Length(dom_str);
			err = TNetDoc_ReplaceElement(netdoc, tree_pix, s, len, SLIM_NETDOC_REPLACE_WHERE_INNER, slim_true, (slim_opaque)in_engine, &invoker);
			TDOMString_Unlock(dom_str);
			TDOMString_Delete(dom_str);
			if (err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
			} else if (err == SLIM_E_INVAL) {
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			} else if (err != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(in_engine);
			}
			if (err != SLIM_E_OK) {
				return slim_false;
			}
		}
		return slim_true;
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLBodyElement) {
		DOMUtil_GetSetAttributeColor2(in_engine, in_obj, SLIM_TOKEN_HTAT_text, out_val, in_get);
		return slim_true;
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLTitleElement) {
		slim_pix tree_pix, readable_pix;
		slim_int ready, err, readable_dir;
		TNetDoc *netdoc;
		TPageOutline *outline;
		TBrowserPane *pane;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			return slim_false;
		}
		outline = TNetDoc_PageOutline(netdoc);
		TPageOutline_Readable(outline, &readable_pix, &readable_dir);
		ready = TPageOutline_NodeCmp(outline, tree_pix, SLIM_DOWN, readable_pix, readable_dir);
		if (ready == SLIM_NODE_CMP_DIFFERENT_TREE) {
			if (in_get) {
				return DOMUtil_GetChildTextNodeText(in_engine, in_obj, out_val);
			}
			return slim_true;
		} else if (ready == SLIM_NODE_CMP_FOLLOWING) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		pane = TNetDoc_BrowserPane(netdoc);
		err = DOMUtil_GetSetTitleStr(in_bind, in_engine, pane, out_val, in_get);
		return err == SLIM_E_OK;			
#ifdef SLIM_CONFIG_USE_HBBTV
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLScriptElement) {
		if (in_get) {
			return DOMUtil_GetChildTextNodeText(in_engine, in_obj, out_val);
		} else {
			TDOMString text_data;
			slim_char *text_data_s;
			slim_int text_data_len;
			slim_pix tree_pix;
			TNetDoc *netdoc;
			TInvokerInfo invoker;
			slim_int err;

			engine_class = TDOMBind_ScriptEngineClass(in_bind);

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				return slim_false;
			}

			text_data = TDOMValue_ToDOMString(out_val);
			if (text_data == slim_nil) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}

			TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

			text_data_s = TDOMString_Lock(text_data);
			text_data_len = TDOMString_Length(text_data);
			err = TNetDoc_ReplaceElement(netdoc, tree_pix, text_data_s, text_data_len, SLIM_NETDOC_REPLACE_WHERE_INNER, slim_true, (slim_opaque)in_engine, &invoker);
			TDOMString_Unlock(text_data);
			TDOMString_Delete(text_data);

			if (err == SLIM_E_INVAL) {
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
				return slim_false;
			} else if (err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			} else if (err != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			} else {
				return slim_true;
			}
		}
#endif
	} else {
		if (in_get) {
			return DOMUtil_GetChildTextNodeText(in_engine, in_obj, out_val);
		}
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}
}


slim_bool
DOM1_MixAttr_DOMString_type(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool support, readonly;
	slim_int err, type, flag;
	slim_pix input_pix;
	TPageDepot *depot;
	TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
	
    SLIM_ENTER(DOM1_MixAttr_DOMString_type);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_type"));
    /* 
        Read & Write, Readonly are mixed attribute
        [type] is readonly in 
			HTMLButtonElement(DOMString_attr),
			HTMLInputElement(DOMString_attr),
			HTMLSelectElement(DOMString),
			HTMLTextAreaElement(DOMString)
        [type] is read/write in 
			HTMLAnchorElement(DOMString_attr),
			HTMLLIElement(DOMString_attr),
			HTMLLinkElement(DOMString_attr),
			HTMLOListElement(DOMString_attr),
			HTMLObjectElement(DOMString_attr),
			HTMLParamElement(DOMString_attr),
			HTMLScriptElement(DOMString_attr),
			HTMLStyleElement(DOMString_attr),
			HTMLUListElement(DOMString_attr)
    */

	readonly = ((in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) ||
				(in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement));
	support = readonly ||
		((in_objiftype == SLIM_DOM1_IF_HTMLButtonElement) ||
		 (in_objiftype == SLIM_DOM1_IF_HTMLInputElement));

	if (!out_val) {
		/* check readonly or not */
		return !readonly;
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		} else {
			return TScriptEngine_SetNewDOMStringSS(in_engine, out_val, SLIM_T("textarea"), 8);
		}
	} else if (support) {
		if (!in_get) {
			if (readonly) {
				/* readonly and put, error */
				return slim_false;
			}
			err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_type->fBase, out_val);
			return (err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		} else {
			slim_char *name;
			TPageInput_Common *input;
			slim_int name_len;

			err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
			if (err != SLIM_E_OK) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}

			if (input_pix != slim_pix_nil) {
				input = TPageDepot_LocateItem(depot, input_pix);
				type = input->fInputType;
				flag = input->fInputFlag;
				TPageDepot_UnlocateItem(depot, input_pix);
			} else {
				/* Ugh!: should check attribute */
				if (in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) {
					type = SLIM_PAGEINPUT_SELECT;
				} else if (in_objiftype == SLIM_DOM1_IF_HTMLButtonElement) {
					type = SLIM_PAGEINPUT_SUBMIT;
				} else {
					type = SLIM_PAGEINPUT_TEXT;
				}
				flag = SLIM_FLAG_NONE;
			}
			/* input. usually, the first letter of string of the value list is capitalized.
			   IE, Mozilla, NS returns all small string */
			switch (type) {
			case SLIM_PAGEINPUT_TEXT:
				name = SLIM_T("text");
				name_len = 4;
				break;
			case SLIM_PAGEINPUT_PASSWORD:
				name = SLIM_T("password");
				name_len = 8;
				break;
			case SLIM_PAGEINPUT_CHECKBOX:
				name = SLIM_T("checkbox");
				name_len = 8;
				break;
			case SLIM_PAGEINPUT_RADIO:
				name = SLIM_T("radio");
				name_len = 5;
				break;
			case SLIM_PAGEINPUT_SUBMIT:
				name = SLIM_T("submit");
				name_len = 6;
				break;
			case SLIM_PAGEINPUT_RESET:
				name = SLIM_T("reset");
				name_len = 5;
				break;
			case SLIM_PAGEINPUT_FILE:
				name = SLIM_T("file");
				name_len = 4;
				break;
			case SLIM_PAGEINPUT_HIDDEN:
				name = SLIM_T("hidden");
				name_len = 6;
				break;
			case SLIM_PAGEINPUT_IMAGE:
				name = SLIM_T("image");
				name_len = 5;
				break;
			case SLIM_PAGEINPUT_BUTTON:
				name = SLIM_T("button");
				name_len = 6;
				break;
			case SLIM_PAGEINPUT_SELECT:
				if (flag & SLIM_PAGEINPUT_FLAG_MULTIPLE) {
					name = SLIM_T("select-multiple");
					name_len = 15;
				} else {
					name = SLIM_T("select-one");
					name_len = 10;
				}
				break;
			default:
				name = SLIM_T("");
				name_len = 0;
				break;
			}
			return TScriptEngine_SetNewDOMStringSS(in_engine, out_val, name, name_len);
		}
	} else if ((in_objiftype == SLIM_DOM1_IF_HTMLLinkElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLUListElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLOListElement) ||
#ifdef SLIM_CONFIG_USE_HBBTV
		(in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) ||
#endif
		(in_objiftype == SLIM_DOM1_IF_HTMLLIElement)) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, out_val, in_get, slim_false);
		return slim_true;
	}
	
	DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false);
	return slim_true;
}


slim_bool
DOM1_MixAttr_DOMString_href(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;
	
    SLIM_ENTER(DOM1_MixAttr_DOMString_href);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_href"));
    /* 
        Read & Write, Readonly are mixed attribute
        [href] is read/write in 
			HTMLAnchorElement(DOMString_loc),
			HTMLAreaElement(DOMString_uri),
			HTMLBaseElement(DOMString_uri),
			HTMLLinkElement(DOMString_uri)
    */

	if (!out_val) {
		/* check readonly or not */
		return slim_true; /* writable */
	}

	if ((in_objiftype == SLIM_DOM1_IF_HTMLAnchorElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLAreaElement))	{
		if (in_get) {
			TURLString url;
			err = TScriptEngine_MakeAnchorHrefURL(in_engine, in_obj, &url);
			if (err != SLIM_E_OK)
				return err;
			TScriptEngine_SetGetURL(in_engine, in_bind->fClass, TDOM1AttrInfo_GetItemName(in_info),
				url, slim_nil, out_val, in_get);
			if (url)
				TURLString_Delete(url);
			return slim_true;
		} else {
			DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_href, out_val, in_get, slim_false);
			return slim_true;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLBaseElement) {
		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_href, out_val, in_get, slim_true);
		return slim_true;
	} else {
		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_href, out_val, in_get, slim_false);
		return slim_true;
	}
}

slim_bool
DOM1_ROAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TDOMString str;

    SLIM_ENTER(DOM1_ROAttr_DOMString);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_DOMString"));
    /* 
        Readonly attribute
        Document                 ::characterSet
        DocumentType             ::internalSubset, publicId, systemId
        Entity                   ::notationName, publicId, systemId
        HTMLDocument             ::compatMode
        Node                     ::localName, namespaceURI
        Notation                 ::publicId, systemId
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);

	if (in_info == SLIM_TOKEN_DOM1A_characterSet) {
		TBrowserPane *pane;
		slim_int charset;

		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		charset = TBrowser_PaneOriginalCharset(pane->fClass->fBrowser, pane);
		if (charset == SLIM_CHARSET_UNKNOWN)
			charset = SLIM_CHARSET_ISO_8859_1;
		str = DOMString_NewCS(CharSetInfo_GetItemName(charset));
		if (!str) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_true;
		}
		TDOMValue_SetNewDOMString(out_val, str);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_namespaceURI) {
		TNetDoc *netdoc;
		slim_pix tree_pix;
		TFixedString uri = slim_nil;

		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Element, in_objiftype)) {
			if (TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				TPageOutline_ElementURIAndPrefix(TNetDoc_PageOutline(netdoc), tree_pix, &uri, slim_nil);
			}
		} else if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
			TDOMObj_GetAttrNameValue(engine_class, in_obj, slim_nil, &uri, slim_nil, slim_nil, slim_nil);
		}
		if (uri) {
			str = DOMString_NewFS(uri);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_true;
			}
			TDOMValue_SetNewDOMString(out_val, str);
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_localName) {
		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Element, in_objiftype)) {
			str = TScriptEngine_MakeTagNameString(in_engine, in_obj, slim_false);
			if (str) {
				TDOMValue_SetNewDOMString(out_val, str);
			}
		} else if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
			TFixedString localname_fs;
			TDOMObj_GetAttrNameValue(engine_class, in_obj, slim_nil, slim_nil, slim_nil, &localname_fs, slim_nil);
			if (localname_fs) {
				str = DOMString_NewFS(localname_fs);
				if (!str) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_true;
				}
				TDOMValue_SetNewDOMString(out_val, str);
			} else {
				TDOMValue_SetNull(out_val);
			}
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_compatMode) {
		TBrowserPane *pane;
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (TBrowserPane_CurrentDocTypeMode(pane) == SLIM_PREF_DOCTYPEMODE_QUIRKS) {
			str = DOMString_NewSS(SLIM_T("BackCompat"), 10);
		} else {
			str = DOMString_NewSS(SLIM_T("CSS1Compat"), 10);
		}
		if (!str) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_true;
		}
		TDOMValue_SetNewDOMString(out_val, str);
		return slim_true;
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;
}

static TDOMString
TScriptEngine_MakeTagNameString(TScriptEngine in_engine, TDOMObj in_obj, slim_bool in_prefix)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	TOutlineItem *item;
	slim_bool locked, ok;
	TDOMString ds;
	TDOMStringFormatCookie cookie;
	slim_split_ss ss;
	TFixedString prefix;

	ds = DOMString_NewSS(slim_nil, 0);
	if (!ds) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_nil;
	}
	TJSString_StartFormat(ds, &cookie);

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TDOMString_EndFormat(ds, &cookie);
		TDOMString_Delete(ds);
		return slim_nil;
	}
	outline = TNetDoc_PageOutline(netdoc);
	if (in_prefix) {
		TPageOutline_ElementURIAndPrefix(outline, tree_pix, slim_nil, &prefix);
		if (prefix) {
			if (!TDOMString_FormatFS(ds, &cookie, prefix) ||
				!TDOMString_FormatChar(ds, &cookie, SLIM_C(':')))
				goto memory_error;
		}
	}
	item = TPageOutline_LockItem(outline, tree_pix);
	locked = TOutlineNameID_Lock(&item->uSimpleElement.fNameID, slim_true, &ss);
	if (locked) {
		ok = TDOMString_FormatSS(ds, &cookie, ss.s, ss.len);
		TOutlineNameID_Unlock(&item->uSimpleElement.fNameID, slim_true);
		if (!ok) {
			TPageOutline_UnlockItem(outline, tree_pix);
			goto memory_error;
		}
	}
	TPageOutline_UnlockItem(outline, tree_pix);
	TDOMString_EndFormat(ds, &cookie);

	if (!MIMEInfo_IDIsXML(&netdoc->fClass->fBrowser->fMIMEInfoClass, TContent_ContentType(netdoc->fContent))) {
		/* convert to upper-case, because The HTML DOM returns the tagName of an HTML element
		in the canonical uppercase form, regardless of the case in the source HTML document. */
		ss.s = TDOMString_Locate(ds);
		ss.len = TDOMString_Length(ds);
		slim_format_ss_upper(ss.s, ss.s, ss.len);
		TDOMString_Unlocate(ds);
	}
	return ds;

memory_error:
	TDOMString_EndFormat(ds, &cookie);
	TDOMString_Delete(ds);
	TScriptEngine_SetMemoryError(in_engine);
	return slim_nil;
}


slim_bool
DOM1_ROAttr_DOMString_nodeName(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_char *name = slim_nil;
	slim_int len = 0;
	slim_bool alloc_str = slim_true;
	TDOMString nodename;
    
	SLIM_ENTER(DOM1_ROAttr_DOMString_nodeName);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_DOMString_nodeName"));
    /* 
        Readonly attribute
        Node                     ::nodeName
    */
    SLIM_ASSERT(in_get);

	switch (DOMBind_GetNodeType(in_bind->fClass, in_objiftype)) {
	case SLIM_DOM_C_Node_ELEMENT_NODE:
		/* tagName */
		nodename = TScriptEngine_MakeTagNameString(in_engine, in_obj, slim_true);
		if (nodename) {
			TDOMValue_SetNewDOMString(out_val, nodename);
		}
		return slim_true;
	case SLIM_DOM_C_Node_ATTRIBUTE_NODE:
		/* name of attribute */
		nodename = DOMUtil_MakeAttributeNameAttrNode(in_engine, in_obj);
		if (nodename) {
			TDOMValue_SetNewDOMString(out_val, nodename);
		}
		return slim_true;
	case SLIM_DOM_C_Node_TEXT_NODE:
		name = SLIM_T("#text");
		len = 5;
		break;
	case SLIM_DOM_C_Node_CDATA_SECTION_NODE:
		name = SLIM_T("#cdata-section");
		len = 14;
		break;
	case SLIM_DOM_C_Node_COMMENT_NODE:
		name = SLIM_T("#comment");
		len = 8;
		break;
	case SLIM_DOM_C_Node_DOCUMENT_NODE:
		name = SLIM_T("#document");
		len = 9;
		break;
	case SLIM_DOM_C_Node_DOCUMENT_FRAGMENT_NODE:
		name = SLIM_T("#document-fragment");
		len = 18;
		break;
	case SLIM_DOM_C_Node_PROCESSING_INSTRUCTION_NODE:
	{
		/* target */
		TNetDoc *netdoc;
		TPageOutline *outline;
		slim_pix tree_pix;
		TOutlineItem *item;
		slim_int off, len;

		if (!TDOMObj_GetNetDocPix(TDOMBind_ScriptEngineClass(in_bind), in_obj, &netdoc, &tree_pix)) {
			return slim_false;
		}
		outline = TNetDoc_PageOutline(netdoc);
		item = TPageOutline_LocateItem(outline, tree_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_PI);
		off = item->uPI.fTarget.off;
		len = item->uPI.fTarget.len;
		TPageOutline_UnlocateItem(outline, tree_pix);
		name = TPageOutline_LockContentString(outline, off);
		nodename = DOMString_NewSS(name, len);
		TPageOutline_UnlockContentString(outline);
		if (!nodename) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		} else {
			TDOMValue_SetNewDOMString(out_val, nodename);
			return slim_true;
		}
	}
	case SLIM_DOM_C_Node_ENTITY_REFERENCE_NODE:
		/* name of entity referenced */
	case SLIM_DOM_C_Node_ENTITY_NODE:
		/* entity name */
	case SLIM_DOM_C_Node_DOCUMENT_TYPE_NODE:
		/* document type name */
	case SLIM_DOM_C_Node_NOTATION_NODE:
		/* notation name */
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		/* fall through */
	default:
		/* other node */
		TDOMValue_SetNull(out_val);
		alloc_str = slim_false;
	}

	if (alloc_str) {
		TScriptEngine_SetNewDOMStringSS(in_engine, out_val, name, len);
	}
	return slim_true;
}


slim_bool
DOM1_ROAttr_DOMString_tagName(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TDOMString tagname;
    
	SLIM_ENTER(DOM1_ROAttr_DOMString_tagName);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_DOMString_tagName"));
    /* 
        Readonly attribute
        Element                  ::tagName
    */
    SLIM_ASSERT(in_get);

	tagname = TScriptEngine_MakeTagNameString(in_engine, in_obj, slim_true);
	if (tagname) {
		TDOMValue_SetNewDOMString(out_val, tagname);
	}
	return slim_true;
}


slim_bool
DOM1_ROAttr_DOMString_url(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TURLString url, new_url;
	TString fragment;
	TBrowserPane *pane;
	TDOMString result = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int err;
	slim_bool ret;
	
    SLIM_ENTER(DOM1_ROAttr_DOMString_url);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_DOMString_url"));
    /* 
        Readonly attribute
        HTMLDocument             ::URL, referrer
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	url = slim_nil;
	new_url = slim_nil;
	fragment = slim_nil;
	if (in_info == SLIM_TOKEN_DOM1A_URL) {
		url = TDOMObj_GetURL(engine_class, in_obj);
		fragment = TDOMObj_GetFragment(engine_class, in_obj);
	} else if (in_info == SLIM_TOKEN_DOM1A_referrer) {
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (pane->fContent) {
			url = TContent_Referer(pane->fContent);
			if (in_bind->fClass->fReadReferrerProc) {
				err = (*in_bind->fClass->fReadReferrerProc)(in_engine, in_bind, in_obj,
					url, &new_url, in_bind->fClass->fReadReferrerAux);
				if (err == SLIM_E_OK && new_url != slim_nil) {
					url = new_url;
				}
			} else {
				TBrowserPane_SetRequestPagePref(pane);
				if (url != slim_nil && TBrowserPane_SendReferer(pane))
					err = SLIM_E_OK;
				else
					err = SLIM_E_NOTFOUND;
			}
			switch (err) {
			case SLIM_E_OK:
				break;
			case SLIM_E_NOTFOUND:
				SLIM_ASSERT(new_url == slim_nil);
				url = slim_nil;
				break;
			case SLIM_E_WOULDBLOCK:
				SLIM_ASSERT(new_url == slim_nil);
				return slim_false;
			default:
				SLIM_ASSERT(new_url == slim_nil);
				TDOMValue_SetUndefined(out_val);
				return slim_false;
			}
		}
	} else {
		SLIM_ASSERT(slim_false);
	}
	if (url) {
		result = DOMString_NewUS(url);
		if (new_url != slim_nil) {
			TURLString_Delete(new_url);
		}
		if (result) {
			if (fragment) {
				TDOMStringFormatCookie cookie;
				TJSString_StartFormat(result, &cookie);
				ret = TDOMString_FormatCS(result, &cookie, TString_Lock(fragment));
				TString_Unlock(fragment);
				TDOMString_EndFormat(result, &cookie);
				if (!ret) {
					TDOMString_Delete(result);
					TDOMValue_SetUndefined(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			}
			TDOMValue_SetNewDOMString(out_val, result);
			return slim_true;
		} else {
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	} else {
		SLIM_ASSERT(new_url == slim_nil);
		TDOMValue_SetDOMString(out_val, in_bind->fEmptyDOMString);
		return slim_true;
	}
}


slim_bool
DOM1_ROAttr_Document(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_ROAttr_Document);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_Document"));
    /* 
        Readonly attribute
        HTMLFrameElement         ::contentDocument
        HTMLIFrameElement        ::contentDocument
        HTMLObjectElement        ::contentDocument
        Node                     ::ownerDocument
        Node                     ::document
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM1A_contentDocument) {
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	} else if (DOMBind_GetNodeType(in_bind->fClass, in_objiftype) == SLIM_DOM_C_Node_DOCUMENT_NODE) {
		/* if Document node, return nil */
		TDOMValue_SetNull(out_val);
		return slim_true;
	} else {
		slim_pix window_pix, root_pix;
		TScriptEngineClass *engine_class;
		TNetDoc *netdoc;
		TPageOutline *outline;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc))
			return slim_false;
		outline = TNetDoc_PageOutline(netdoc);
		root_pix = TPageOutline_Root(outline);
		if (root_pix)
			return !TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, root_pix, SLIM_DOM_READONLY, -1, out_val));
		return slim_false;
	}
}


slim_bool
DOM1_ROAttr_Element(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
	slim_int err, len;
	TDOMObj obj;
	slim_char *elem_name;
	TDOMBindEntry *entry;
	slim_pix bind_pix, tree_pix, evt_pix, frame_pix, root_pix;
	TBrowserPane *doc_pane, *focused_pane, *pane;
	TNetDoc *netdoc;

    SLIM_ENTER(DOM1_ROAttr_Element);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_Element"));
    /* 
        Readonly attribute
        Attr                     ::ownerElement
        Document                 ::activeElement, documentElement
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM1A_activeElement ||
		in_info == SLIM_TOKEN_DOM1A_documentElement) {
		if (in_info == SLIM_TOKEN_DOM1A_activeElement) {
			tree_pix = slim_pix_nil;
			TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
			SLIM_ASSERT(netdoc != slim_nil);
			doc_pane = TNetDoc_BrowserPane(netdoc);
			if (doc_pane == slim_nil) {
				TDOMValue_SetNull(out_val);
				return slim_true;
			}
			focused_pane = TBrowserWindow_FocusedPane(TBrowserPane_BrowserWindow(doc_pane));
			while (focused_pane != slim_nil && (focused_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST)) {
				focused_pane = focused_pane->fParent;
			}
			if (doc_pane == focused_pane) {
				/* If this document is in the focused pane and has a focused element,
				   the element should be returned. */
				evt_pix = TBrowserPane_FocusedTarget(doc_pane);
				if (evt_pix != slim_pix_nil) {
					tree_pix = TPageDepot_FocusTargetOutlinePix(TBrowserPane_PageDepot(doc_pane), evt_pix);
				}
			} else if (focused_pane != slim_nil) {
				/* If frame/iframe element in this document contains a focused pane,
				   the element should be returned. */
				pane = focused_pane;
				for (;;) {
					frame_pix = pane->fFramePix;
					do {
						pane = pane->fParent;
					} while (pane != slim_nil && (pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST) != SLIM_FLAG_NONE);
					if (pane == slim_nil)
						break;
					if (pane == doc_pane) {
						tree_pix = frame_pix;
						break;
					}
				}
			}
			if (tree_pix != slim_pix_nil) {
				root_pix = TPageOutline_Root(TNetDoc_PageOutline(netdoc));
				return !TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine,
					TDOMObj_GetWindowPix(engine_class, in_obj), tree_pix,
					(tree_pix == root_pix), -1, out_val));
			}

			/* If this is HTMLDocument, BODY element should be searched primarily. */ 
			if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
				elem_name = HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_body);
				len = HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_body);
				err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAGNAME,
					slim_nil, 0, elem_name, len, &obj);
				if (err != SLIM_E_OK)
					return slim_false;
				if (!TDOMObj_IsNil(obj)) {
					TDOMValue_SetObj(out_val, engine_class, obj);
					return slim_true;
				}
			}

			/* Finally, search the root element. go through */
		}
		if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
			elem_name = HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_html);
			len = HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_html);
		} else {
			elem_name = slim_nil; /* wild card */
			len = 0;
		}
		err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAGNAME,
										 slim_nil, 0, elem_name, len, &obj);
		if (err != SLIM_E_OK)
			return slim_false;
		if (!TDOMObj_IsNil(obj)) {
			TDOMValue_SetObj(out_val, engine_class, obj);
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_ownerElement) {
		bind_pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, bind_pix);
		obj = entry->fAttrNode.fNodeObj;
		TDOMBind_UnlocateEntry(in_bind, bind_pix);
		if (!TDOMObj_IsNil(obj)) {
			TDOMValue_SetObj(out_val, engine_class, obj);
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM1_ROAttr_HTMLFormElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_pix input_pix, form_pix, tree_pix;
	TPageDepot *depot;
	TPageForm *form;
	TPageInput_Common *input;
	TScriptEngineClass *engine_class;
	
    SLIM_ENTER(DOM1_ROAttr_HTMLFormElement);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_HTMLFormElement"));
    /* 
        Readonly attribute
        HTMLButtonElement        ::form
        HTMLFieldSetElement      ::form
        HTMLInputElement         ::form
        HTMLIsIndexElement       ::form
        HTMLLabelElement         ::form
        HTMLLegendElement        ::form
        HTMLObjectElement        ::form
        HTMLOptionElement        ::form
        HTMLSelectElement        ::form
        HTMLTextAreaElement      ::form
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if ((in_objiftype == SLIM_DOM1_IF_HTMLInputElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLOptionElement)) {

		/* form related traversal, check depot info (not outline tree) */
		input_pix = TDOMObj_GetDepotInputPix(in_engine, in_obj, &depot);
		if (!input_pix)
			return slim_false; /* would block */

		input = TPageDepot_LocateItem(depot, input_pix);
		form_pix = input->fFormPix;
		TPageDepot_UnlocateItem(depot, input_pix);
		
		if (form_pix) {
			form = TPageDepot_LocateItem(depot, form_pix);
			tree_pix = form->fOutlinePix;
			TPageDepot_UnlocateItem(depot, form_pix);
		} else {
			/* unchained input */
			tree_pix = slim_pix_nil;
		}

		if (tree_pix) {
			return CreateNodeObj(TDOMObj_GetWindowPix(engine_class, in_obj), tree_pix, SLIM_DOM_READWRITE);
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	} else {
		DOMUtil_GetParentTaggedNode(in_bind->fClass, in_engine, in_obj, SLIM_TOKEN_HTEL_form, out_val);
		return slim_true;
	}
}

static slim_bool
TPageEditor_ElementIsRelative(TPageEditor *self, slim_pix in_pix, TEditorItem_Element *in_element)
{
	slim_pix block_pix;
	TEditorItem_Block *block;
	TEditorItem_Inline *inline_item;
	slim_bool relative;

	switch(in_element->fBindType) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
		block_pix = in_element->fBox;
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
		break;
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
		block_pix = in_element->fBox;
		block_pix = TPageEditor_ParentItem(self, block_pix);
		break;
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_BLOCK:
	case SLIM_EDITOR_BIND_FLOATBLOCK:
		block_pix = in_element->fBox;
		break;
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
		inline_item = TPageEditor_LocateItem(self, in_element->fBox);
		SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		block_pix = inline_item->fParagraphItem;
		TPageEditor_UnlocateItem(self, in_element->fBox);
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
		break;
	case SLIM_EDITOR_BIND_INLINE:
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_EMBED:
		inline_item = TPageEditor_LocateItem(self, in_element->fBox);
		relative = (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE) ? slim_true : slim_false;
		TPageEditor_UnlocateItem(self, in_element->fBox);
		return relative;
	default:
		return slim_false;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, block_pix);
	relative = (block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE);
	TPageEditor_UnlocateItem(self, block_pix);
	return relative;
}

static slim_pix
TPageEditor_OffsetParent(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem *item, *box_item;
	TEditorItem_FloatBase *fb;
	slim_pix root_elem_pix, body_elem_pix, pix, fb_pix, box_pix;
	slim_bool b, static_element, relative;

	root_elem_pix = TPageEditor_FirstChild(self, TPageEditor_Root(self));
	if (!root_elem_pix)
		return slim_pix_nil;
	body_elem_pix = TPageEditor_FirstChild(self, root_elem_pix);
	if (!body_elem_pix)
		return slim_pix_nil;
	pix = in_pix;
	/* check root */
	if (pix == root_elem_pix || pix == body_elem_pix)
		return slim_pix_nil;
	static_element = slim_true;
	/* check positon: fixed; */
	item = TPageEditor_LocateItem(self, pix);
	if (item->uObject.fType->fID != SLIM_EDITOR_TYPEID_ELEMENT) {
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ROOT);
		TPageEditor_UnlocateItem(self, pix);
		return slim_pix_nil;
	} else {
		switch(item->uElement.fBindType) {
		case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
		case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
		case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
			box_item = TPageEditor_LocateItem(self, item->uElement.fBox);
			if (box_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE)
				box_pix = box_item->uInline.fParagraphItem;
			else
				box_pix = item->uElement.fBox;
			TPageEditor_UnlocateItem(self, item->uElement.fBox);
			fb_pix = TPageEditor_AncestorFloatBase(self, box_pix);
			fb = TPageEditor_LocateItem(self, fb_pix);
			b = SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(fb);
			TPageEditor_UnlocateItem(self, fb_pix);
			if (b) {
				TPageEditor_UnlocateItem(self, pix);
				return body_elem_pix;
			}
			static_element = slim_false;
			break;
		default:
			static_element = !TPageEditor_ElementIsRelative(self, pix, &item->uElement);
			break;
		}
	}
	TPageEditor_UnlocateItem(self, pix);

	pix = TPageEditor_ParentItem(self, pix);
	while(pix) {
		if (pix == root_elem_pix || pix == body_elem_pix)
			return pix;
		item = TPageEditor_LocateItem(self, pix);
		if (item->uObject.fType->fID != SLIM_EDITOR_TYPEID_ELEMENT) {
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ROOT);
			TPageEditor_UnlocateItem(self, pix);
			return slim_pix_nil;
		} else {
			switch(item->uElement.fBindType) {
			case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
			case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
			case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
			case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
			case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
			case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
			case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
			case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
			case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
			case SLIM_EDITOR_BIND_ABSOLUTETABLE:
				TPageEditor_UnlocateItem(self, pix);
				return pix;
			case SLIM_EDITOR_BIND_TCELL:
			case SLIM_EDITOR_BIND_TABLE:
			case SLIM_EDITOR_BIND_INLINETABLE:
			case SLIM_EDITOR_BIND_FLOATTABLE:
				if (static_element) {
					TPageEditor_UnlocateItem(self, pix);
					return pix;
				}
				/* through */
			default:
				relative = TPageEditor_ElementIsRelative(self, pix, &item->uElement);
				if (relative) {
					TPageEditor_UnlocateItem(self, pix);
					return pix;
				}
				break;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_ParentItem(self, pix);
	}
	return slim_pix_nil;
}

slim_bool
DOM1_ROAttr_Node(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_pix window_pix, tree_pix, result_pix, element_pix, parent_element_pix, form_pix;
	slim_int tkid, err;
	TPageOutline *outline;
	TOutlineItem *item;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class;
	TPageEditor *editor;
	
    SLIM_ENTER(DOM1_ROAttr_Node);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_Node"));
    /* 
        Readonly attribute
        HTMLElement              ::offsetParent, parentElement
        Node                     ::firstChild, lastChild, nextSibling, parentNode, previousSibling
    */
    SLIM_ASSERT(in_get);

	if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
		return slim_false;
	if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
		TScriptEngine_WouldBlock(in_engine);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	result_pix = slim_pix_nil;
	if (in_info == SLIM_TOKEN_DOM1A_nextSibling) {
		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_DocumentFragment, in_objiftype)) {
			result_pix = slim_pix_nil;
		} else {
			result_pix = TPageOutline_DOMNextItem(outline, tree_pix);
		}
	} else if (in_info == SLIM_TOKEN_DOM1A_previousSibling) {
		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_DocumentFragment, in_objiftype)) {
			result_pix = slim_pix_nil;
		} else {
			result_pix = TPageOutline_DOMPrevItem(outline, tree_pix);
		}
	} else if (in_info == SLIM_TOKEN_DOM1A_firstChild) {
		result_pix = TPageOutline_DOMFirstChild(outline, tree_pix);
	} else if (in_info == SLIM_TOKEN_DOM1A_lastChild) {
		if (in_objiftype == SLIM_DOM1_IF_HTMLFormElement) {
			result_pix = TPageOutline_HTMLFormLastChild(outline, tree_pix);
		} else {
			result_pix = TPageOutline_DOMLastChild(outline, tree_pix);
		}
	} else if (in_info == SLIM_TOKEN_DOM1A_parentNode ||
		in_info == SLIM_TOKEN_DOM1A_parentElement) {
		slim_int nodetype = DOMBind_GetNodeType(in_bind->fClass, in_objiftype);
		/* The parent of this node.
		   All nodes, except Attr, Document, DocumentFragment, Entity, and Notation may have a parent.
		   However, if a node has just been created and not yet added to the tree,
		   or if it has been removed from the tree, this is null. */
		if ((nodetype != SLIM_DOM_C_Node_ATTRIBUTE_NODE) &&
			(nodetype != SLIM_DOM_C_Node_DOCUMENT_NODE) &&
			(nodetype != SLIM_DOM_C_Node_DOCUMENT_FRAGMENT_NODE) &&
			(nodetype != SLIM_DOM_C_Node_ENTITY_NODE) &&
			(nodetype != SLIM_DOM_C_Node_NOTATION_NODE)) {
			result_pix = TPageOutline_ParentItem(outline, tree_pix);
			if (result_pix == TPageOutline_Root(outline)) {
				/* special case, this is HTMLDocument */
				return CreateNodeObjWithIF(window_pix, result_pix, SLIM_DOM1_IF_HTMLDocument, SLIM_DOM_READONLY);
			} else if ((result_pix == outline->fUnchainRoot) || (result_pix == outline->fDeleteRoot))
				result_pix = slim_pix_nil;
		} 
	} else if (in_info == SLIM_TOKEN_DOM1A_offsetParent) {
		err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
		if (err != SLIM_E_OK) {
			return slim_false;
		}
		if (element_pix && TPageEditor_ElementBindType(editor, element_pix) != SLIM_EDITOR_BIND_NONE) {
			parent_element_pix = TPageEditor_OffsetParent(editor, element_pix);
			result_pix = TPageOutline_FindAncestorByElement(outline, tree_pix, parent_element_pix);
		}
	}

	if (result_pix) {
		item = TPageOutline_LocateItem(outline, result_pix);
		tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
		TPageOutline_UnlocateItem(outline, result_pix);
		if (tkid == SLIM_TKID_HTEL__end_form) {
			if (in_info == SLIM_TOKEN_DOM1A_nextSibling ||
				in_info == SLIM_TOKEN_DOM1A_firstChild) {
				result_pix = slim_pix_nil;
			} else if (in_info == SLIM_TOKEN_DOM1A_previousSibling ||
				in_info == SLIM_TOKEN_DOM1A_lastChild) {
				form_pix = TPageOutline_FindHTMLForm(outline, result_pix);
				if (form_pix)
					result_pix = form_pix;
			}
		}
	}
	if (result_pix) {
		return !TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, result_pix, SLIM_DOM_READWRITE, -1, out_val));
	} else {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
}


slim_bool
DOM1_ROAttr_SimpleList(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int attr_iftype = in_info->fAttrIFType;
	
    SLIM_ENTER(DOM1_ROAttr_SimpleList);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_SimpleList"));
    /* 
        Readonly attribute
        DocumentType             ::entities(NamedNodeMap), notations(NamedNodeMap)
        HTMLDocument             ::all(HTMLCollection), anchors(HTMLCollection), applets(HTMLCollection), embeds(HTMLCollection), forms(HTMLCollection),
                                   images(HTMLCollection), links(HTMLCollection), plugins(PluginArray)
        HTMLElement              ::children(HTMLCollection)
        HTMLFormElement          ::elements(HTMLCollection)
        HTMLMapElement           ::areas(HTMLCollection)
        HTMLSelectElement        ::options(HTMLOptionsCollection)
        HTMLTableElement         ::tBodies(HTMLCollection)
        Node                     ::attributes(NamedNodeMap), childNodes(NodeList)
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM1A_attributes) {
		if (DOMBind_GetNodeType(in_bind->fClass, in_objiftype) == SLIM_DOM_C_Node_ELEMENT_NODE) {
			return CreateAttrNodeMap(SLIM_DOM_READWRITE);
		} else {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
	}
	if (in_info == SLIM_TOKEN_DOM1A_options) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_option, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_childNodes) {
		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		return !TDOMObj_IsNil(DOMBind_CreateSimpleList(in_bind->fClass, in_engine, in_obj, &in_info->fBase, slim_nil, SLIM_DOM_READWRITE, slim_true, attr_iftype, out_val));
	}
	if (in_info == SLIM_TOKEN_DOM1A_elements) {/* form related collectins are special */
		return CreateComplexList(attr_iftype, slim_nil, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_all) {
		return CreateSimpleListWithToken(attr_iftype, slim_nil /* wild card */, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_children) {
		return !TDOMObj_IsNil(DOMBind_CreateComplexList(in_bind->fClass, in_engine, in_obj, &in_info->fBase, slim_nil, SLIM_DOM_READWRITE, slim_true, attr_iftype, out_val));
	}
	if (in_info == SLIM_TOKEN_DOM1A_images) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_img, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_applets) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_applet, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_links) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_link, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_forms) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_form, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_anchors) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_a, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_areas) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_area, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_tBodies) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_tbody, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_embeds) {
		return CreateSimpleListWithToken(attr_iftype, SLIM_TKNAM_HTEL_embed, SLIM_DOM_READWRITE, slim_true);
	}
	if (in_info == SLIM_TOKEN_DOM1A_plugins) {
		return CreateSimpleObj(attr_iftype, SLIM_DOM_READONLY, slim_true);
	}

	/* Ugh!:N/A */
    /*    DocumentType             ::entities(NamedNodeMap), notations(NamedNodeMap) */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
	TDOMValue_SetNull(out_val);
	return slim_false;
}


slim_bool
DOM1_ROAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_ROAttr_SimpleObj);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_SimpleObj"));
    /* 
        Readonly attribute
        CanvasRenderingContext2D ::canvas(HTMLCanvasElement)
        Document                 ::doctype(DocumentType), implementation(DOMImplementation)
        HTMLDocument             ::styleSheets(StyleSheetList)
        HTMLElement              ::currentStyle(CurrentStyle)
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (in_info == SLIM_TOKEN_DOM1A_styleSheets) {
		/* Ugh!: not only <style> but also <link rel=stylesheet> */
		return CreateSimpleList(SLIM_DOM2_IF_StyleSheetList, SLIM_DOM_READWRITE, slim_true);
	} else if (in_info == SLIM_TOKEN_DOM1A_currentStyle) {
		return !TDOMObj_IsNil(DOMBind_CreateStyleObj(in_bind->fClass, in_engine, TDOMObj_GetWindowPix(engine_class, in_obj), in_obj,
			SLIM_DOM_READONLY, SLIM_DOM2_IF_CurrentStyle, out_val));
	} else if (in_info == SLIM_TOKEN_DOM1A_doctype) {
		/* Ugh!: N/A
			should call CreateNodeObj(), 
			but there is no DocumentType node in outline */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	} else if (in_info == SLIM_TOKEN_DOM1A_canvas) {
#ifdef SLIM_CONFIG_USE_CANVAS
		slim_pix entry_pix;
		TDOMBindEntry *entry;
		TDOMObj canvas_obj;
		
		/* get parent object */
		entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, entry_pix);
		canvas_obj = entry->fSimpleObj.fParent;
		TDOMValue_SetObj(out_val, engine_class, canvas_obj);
		TDOMBind_UnlocateEntry(in_bind, entry_pix);
		return slim_true;
#else
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		return slim_false;
#endif /* SLIM_CONFIG_USE_CANVAS */
	}
	/* otherwise, doctype or implementation */
	return CreateSimpleObj(in_info->fAttrIFType, SLIM_DOM_READONLY, slim_true);
}


slim_bool
DOM1_ROAttr_Window(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TBrowserPane *doc_pane;
#endif
    SLIM_ENTER(DOM1_ROAttr_Window);
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_Window"));
#endif
    /* 
        Readonly attribute
        HTMLFrameElement         ::contentWindow
        HTMLIFrameElement        ::contentWindow
        HTMLObjectElement        ::contentWindow
#ifdef SLIM_CONFIG_USE_HBBTV
        HTMLDocument             ::defaultView
#endif
    */
    SLIM_ASSERT(in_get);
#ifdef SLIM_CONFIG_USE_HBBTV
	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (in_info == SLIM_TOKEN_DOM1A_defaultView) {
		TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
		SLIM_ASSERT(netdoc != slim_nil);
		doc_pane = TNetDoc_BrowserPane(netdoc);
		if (doc_pane == slim_nil) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, out_val, doc_pane,
		                         slim_false /* not the first self window object */);
	} else {
		SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_contentWindow);
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		DOMUtil_GetFrameWindow(in_bind, in_engine, netdoc, tree_pix, out_val);
	}
#endif /* SLIM_CONFIG_USE_HBBTV */
	return slim_true;
}


slim_bool
DOM1_ROAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_ROAttr_boolean);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_boolean"));
    /* 
        Readonly attribute
        Attr                     ::specified
        HTMLImageElement         ::complete
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM1A_specified) {
		/* always true */
		TDOMValue_SetBool(out_val, slim_true);
	} else {
		/* image.complete */
		TScriptEngineClass *engine_class;
		THTMLBox *box;
		TNetDoc *netdoc;
		TPageDepot *depot;
		TPageOutline *outline;
		slim_pix tree_pix, page_image_pix, page_incl_pix;
		TPageInclusion_Image *incl;
		slim_bool complete = slim_false;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);

		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			TDOMValue_SetBool(out_val, slim_false);
			return slim_false;
		}
		outline = TNetDoc_PageOutline(netdoc);
		box = TPageOutline_LocateItem(outline, tree_pix);
		page_image_pix = box->uImageElement.fPageImage;
		TPageOutline_UnlocateItem(outline, tree_pix);
		depot = TNetDoc_PageDepot(netdoc);
		if (!page_image_pix) {
			TDOMValue_SetBool(out_val, slim_false);
			return slim_true;
		}
		page_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
		if (page_incl_pix) {
			incl = TPageDepot_LocateItem(depot, page_incl_pix);
			complete = incl->fFlag & SLIM_IMAGEINC_ONLOAD_FIRED;
			TPageDepot_UnlocateItem(depot, page_incl_pix);
		}
		TDOMValue_SetBool(out_val, complete);
	}
	return slim_true;
}

slim_int
TPageEditor_ElementRect(TPageEditor *self, slim_pix in_element_pix, slim_int in_flag, TRect *out_r)
{
	/* collect border edge of element */
	TPageLayout *layout;
	TEditorItem *item, *box;
	TEditorStyle_BlockEx *block_style_ex;
	TEditorStyle_TCellEx *tcell_style_ex;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx *inline_style_ex;
	TEditorItem_CloseInline *close;
	slim_pix box_pix, fb_pix, scroll_pix, inline_pix, close_inline_pix;
	slim_pix elem_pix;
	slim_int left, right, rdx, rdy;
	slim_bool doc_coord, client, scroll, special_body;
	TRect r, r2;
	slim_int *edges;

	doc_coord = in_flag & SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD;
	client = in_flag & SLIM_EDITOR_ELEMRECT_FLAG_CLIENT;
	scroll = in_flag & SLIM_EDITOR_ELEMRECT_FLAG_SCROLL;
	special_body = in_flag & SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY;
	SLIM_ASSERT(SLIM_IF_THEN(special_body, (!doc_coord && (client || scroll))));

	item = TPageEditor_LocateItem(self, in_element_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	switch(item->uElement.fBindType) {
	case SLIM_EDITOR_BIND_ROOT:
	case SLIM_EDITOR_BIND_BLOCK:
	case SLIM_EDITOR_BIND_FLOATBLOCK:
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
	case SLIM_EDITOR_BIND_INLINEBLOCK:
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		box_pix = item->uElement.fBox;
		TPageEditor_UnlocateItem(self, in_element_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		if (special_body) {
			if (TBrowserPane_CurrentDocTypeMode(self->fPane) == SLIM_PREF_DOCTYPEMODE_QUIRKS) {
				elem_pix = TPageEditor_ParentItem(self, in_element_pix);
			} else {
				elem_pix = in_element_pix;
			}
			if (elem_pix == self->fElementRoot) {
				layout = self->fPageLayout;
				if (client) {
					block_style_ex = TPageEditor_LocateBlockStyleEx(self, box_pix);
					TRect_SetXYWH(out_r,
						block_style_ex->fBorderWidth[SLIM_STYLE_LEFT],
						block_style_ex->fBorderWidth[SLIM_STYLE_TOP],
						TPageLayout_ContentWidth(layout),
						TPageLayout_ContentHeight(layout));
					TPageEditor_UnlocateBlockStyleEx(self, box_pix);
				} else {
					TRect_SetXYWH(out_r, layout->fDisplayLeft, layout->fDisplayTop,
						SLIM_MAX(layout->fDocumentWidth, TPageLayout_ContentWidth(layout)),
						SLIM_MAX(layout->fDocumentHeight, TPageLayout_ContentHeight(layout)));
				}
				return SLIM_E_OK;
			}
		}
		box = TPageEditor_LocateItem(self, box_pix);
		TRect_SetXYWH(out_r, 0, 0, box->uBlock.fRect.fWidth, box->uBlock.fRect.fHeight);
		if (client && box->uBlock.fStyleEx) {
			block_style_ex = TPageEditor_LocateBlockStyleEx(self, box_pix);
			edges = block_style_ex->fBorderWidth;
			TRect_InsetEdges(out_r, edges[SLIM_STYLE_TOP], edges[SLIM_STYLE_RIGHT], edges[SLIM_STYLE_BOTTOM], edges[SLIM_STYLE_LEFT]);
			TPageEditor_UnlocateBlockStyleEx(self, box_pix);
		}
		TPageEditor_UnlocateItem(self, box_pix);
		if (doc_coord) {
			TPageEditor_TransCoordToDoc(self, box_pix, &out_r->fX, &out_r->fY);
		}
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		fb_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
		TPageEditor_UnlocateItem(self, in_element_pix);
		scroll_pix = TPageEditor_ParentItem(self, fb_pix);
		box_pix = TPageEditor_ParentItem(self, scroll_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		if (client) {
			box = TPageEditor_LocateItem(self, scroll_pix);
			TRect_SetRect(out_r, &box->uScroll.fClientRect);
			TPageEditor_UnlocateItem(self, scroll_pix);
		} else if (scroll) {
			box = TPageEditor_LocateItem(self, scroll_pix);
			TRect_SetRect(out_r, &box->uScroll.fScrollRect);
			if (out_r->fWidth < box->uScroll.fClientRect.fWidth)
				out_r->fWidth = box->uScroll.fClientRect.fWidth;
			if (out_r->fHeight < box->uScroll.fClientRect.fHeight)
				out_r->fHeight = box->uScroll.fClientRect.fHeight;
			TPageEditor_UnlocateItem(self, scroll_pix);
		} else {
			box = TPageEditor_LocateItem(self, box_pix);
			TRect_SetXYWH(out_r, 0, 0, box->uBlock.fRect.fWidth, box->uBlock.fRect.fHeight);
			TPageEditor_UnlocateItem(self, box_pix);
		}
		if (doc_coord) {
			TPageEditor_TransCoordToDoc(self, box_pix, &out_r->fX, &out_r->fY);
		}
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		inline_pix = item->uElement.fBox;
		TPageEditor_UnlocateItem(self, in_element_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, inline_pix) == SLIM_EDITOR_TYPEID_INLINE);
		inline_item = TPageEditor_LocateItem(self, inline_pix);
		box_pix = inline_item->fParagraphItem;
		box = TPageEditor_LocateItem(self, box_pix);
		if (box->uReplaced.fRect.fY == SLIM_INT_MIN) {
			TPageEditor_UnlocateItem(self, box_pix);
			TPageEditor_UnlocateItem(self, inline_pix);
			return SLIM_E_WOULDBLOCK;
		}
		TRect_SetRect(out_r, &box->uReplaced.fRect);
		TPageEditor_UnlocateItem(self, box_pix);
		if (inline_item->fStyleEx) {
			inline_style_ex = TPageEditor_LocateInlineStyleEx(self, inline_pix);
			edges = inline_style_ex->fMargin;
			TRect_InsetEdges(out_r, edges[SLIM_STYLE_TOP], edges[SLIM_STYLE_RIGHT], edges[SLIM_STYLE_BOTTOM], edges[SLIM_STYLE_LEFT]);
			if (!doc_coord) {
				out_r->fX = out_r->fY = 0;
			}
			if (client) {
				edges = inline_style_ex->fBorderWidth;
				TRect_InsetEdges(out_r, edges[SLIM_STYLE_TOP], edges[SLIM_STYLE_RIGHT], edges[SLIM_STYLE_BOTTOM], edges[SLIM_STYLE_LEFT]);
			}
			TPageEditor_UnlocateInlineStyleEx(self, inline_pix);
		} else if (!doc_coord) {
			out_r->fX = out_r->fY = 0;
		}
		TPageEditor_UnlocateItem(self, inline_pix);
		if (doc_coord) {
			TPageEditor_OffsetRectAsRelativeInline(self, inline_pix, out_r);
			TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, box_pix), &out_r->fX, &out_r->fY);
		}
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_TCAPTION:
		box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
		TPageEditor_UnlocateItem(self, in_element_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TCAPTION);
		box = TPageEditor_LocateItem(self, box_pix);
		TRect_SetXYWH(out_r, 0, 0, box->uTCaption.fRect.fWidth, box->uTCaption.fRect.fHeight);
		if (client) {
			edges = box->uTCaption.fStyle.fBorderWidth;
			TRect_InsetEdges(out_r, edges[SLIM_STYLE_TOP], edges[SLIM_STYLE_RIGHT], edges[SLIM_STYLE_BOTTOM], edges[SLIM_STYLE_LEFT]);
		}
		TPageEditor_UnlocateItem(self, box_pix);
		if (doc_coord) {
			TPageEditor_TransCoordToDoc(self, box_pix, &out_r->fX, &out_r->fY);
		}
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_TCELL:
		box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
		TPageEditor_UnlocateItem(self, in_element_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TCELL);
		box = TPageEditor_LocateItem(self, box_pix);
		TRect_SetXYWH(out_r, 0, 0, box->uTCell.fRect.fWidth, box->uTCell.fRect.fHeight);
		if (client && box->uTCell.fStyleEx) {
			tcell_style_ex = TPageEditor_LocateTCellStyleEx(self, box_pix);
			edges = tcell_style_ex->fBorderWidth;
			TRect_InsetEdges(out_r, edges[SLIM_STYLE_TOP], edges[SLIM_STYLE_RIGHT], edges[SLIM_STYLE_BOTTOM], edges[SLIM_STYLE_LEFT]);
			TPageEditor_UnlocateTCellStyleEx(self, box_pix);
		}
		TPageEditor_UnlocateItem(self, box_pix);
		if (doc_coord) {
			TPageEditor_TransCoordToDoc(self, box_pix, &out_r->fX, &out_r->fY);
		}
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_TBODY:
	case SLIM_EDITOR_BIND_TCOLGROUP:
	case SLIM_EDITOR_BIND_TROW:
	case SLIM_EDITOR_BIND_TCOL:
		box_pix = TPageEditor_ParentItem(self, item->uElement.fBox);
		if (item->uElement.fBindType == SLIM_EDITOR_BIND_TROW ||
			item->uElement.fBindType == SLIM_EDITOR_BIND_TCOL) {
			box_pix = TPageEditor_ParentItem(self, box_pix);
		}
		TPageEditor_UnlocateItem(self, in_element_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_TABLE);
		box = TPageEditor_LocateItem(self, box_pix);
		TRect_SetXYWH(out_r, 0, 0, box->uTable.fRect.fWidth, box->uTable.fRect.fHeight);
		if (client) {
			edges = box->uTable.fStyle.fBorderWidth;
			TRect_InsetEdges(out_r, edges[SLIM_STYLE_TOP], edges[SLIM_STYLE_RIGHT], edges[SLIM_STYLE_BOTTOM], edges[SLIM_STYLE_LEFT]);
		}
		TPageEditor_UnlocateItem(self, box_pix);
		if (doc_coord) {
			TPageEditor_TransCoordToDoc(self, box_pix, &out_r->fX, &out_r->fY);
		}
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_INLINE:
		/* BG rect on the first line */
		inline_pix = item->uElement.fBox;
		TPageEditor_UnlocateItem(self, in_element_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, inline_pix) == SLIM_EDITOR_TYPEID_INLINE);
		if (client && !doc_coord) {
			TRect_SetXYWH(out_r, 0, 0, 0, 0);
			return SLIM_E_OK;
		}
		inline_item = TPageEditor_LocateItem(self, inline_pix);
		box_pix = inline_item->fParagraphItem;
		TPageEditor_UnlocateItem(self, inline_pix);
		box = TPageEditor_LocateItem(self, box_pix);
		inline_style_ex = TPageEditor_LocateInlineStyleEx(self, inline_pix);

		TRect_SetRect(&r, &box->uOpenInline.fRect);
		edges = inline_style_ex->fMargin;
		left = r.fX + edges[SLIM_STYLE_LEFT];
		right = (box->uOpenInline.fBGRight != SLIM_INT_MIN) ? box->uOpenInline.fBGRight : r.fX + r.fWidth;
		if (client) {
			edges = inline_style_ex->fBorderWidth;
			TRect_InsetEdges(&r, edges[SLIM_STYLE_TOP], 0, edges[SLIM_STYLE_BOTTOM], 0);
			left += edges[SLIM_STYLE_LEFT];
			if (box->uOpenInline.fBGRight != SLIM_INT_MIN)
				right -= edges[SLIM_STYLE_RIGHT];
		}
		r.fX = left;
		r.fWidth = right - left;
		TPageEditor_InlineRelativeOffsetToParagraph(self, inline_pix, &rdx, &rdy);
		TRect_Offset(&r, rdx, rdy);
		TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, box_pix), &r.fX, &r.fY);

		close_inline_pix = box->uOpenInline.fCloseInline;
		if (close_inline_pix) {
			/* BG rect on the last line (only if it is not on the first line) */
			close = TPageEditor_LocateItem(self, close_inline_pix);
			if (close->fBGLeft != SLIM_INT_MAX) {
				TRect_SetRect(&r2, &close->fRect);
				edges = inline_style_ex->fMargin;
				left = close->fBGLeft;
				right = r2.fX + r2.fWidth - edges[SLIM_STYLE_RIGHT];
				if (client) {
					edges = inline_style_ex->fBorderWidth;
					TRect_InsetEdges(&r2, edges[SLIM_STYLE_TOP], 0, edges[SLIM_STYLE_BOTTOM], 0);
					right -= edges[SLIM_STYLE_RIGHT];
				}
				r2.fX = left;
				r2.fWidth = right - left;
				TRect_Offset(&r2, rdx, rdy);
				TPageEditor_TransCoordToDoc(self, TPageEditor_ParentItem(self, close_inline_pix), &r2.fX, &r2.fY);

				/* change only r.fWidth r.fHeight*/
				TRect_UnionRect2(&r, &r2, &r2);
				r.fWidth = r2.fWidth;
				r.fHeight = r2.fHeight;
			}
			TPageEditor_UnlocateItem(self, close_inline_pix);
		}
		if (!doc_coord) {
			r.fX = r.fY = 0;
		}
		TRect_SetRect(out_r, &r);
		TPageEditor_UnlocateInlineStyleEx(self, inline_pix);
		TPageEditor_UnlocateItem(self, box_pix);
		return SLIM_E_OK;
	case SLIM_EDITOR_BIND_OPTION:
	case SLIM_EDITOR_BIND_OPTGROUP:
	case SLIM_EDITOR_BIND_LINEBREAK:
	case SLIM_EDITOR_BIND_FRAMESET:
	case SLIM_EDITOR_BIND_FRAME:
	case SLIM_EDITOR_BIND_NONE:
	default:
		TPageEditor_UnlocateItem(self, in_element_pix);
		TRect_SetXYWH(out_r, 0, 0, 0, 0);
		return SLIM_E_OK;
	}
}

static void
TPageEditor_ScrollElement(TPageEditor *self, slim_pix in_element_pix, slim_int in_val, slim_bool in_val_is_x)
{
	TPageDepot *depot;
	TEditorItem_Scroll *scroll;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	TRect r, clip_r, tmp_r;
	TPageEditorFocusOutlineInfo info;
	slim_pix box_pix;
	slim_int bind_type, dx, dy;
	slim_bool clipped, update;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	switch (bind_type) {
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		/* Ugh!: scrolling SLIM_EDITOR_BIND_*MARQUEE via DOM is currently unsupported */
		box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix); /* floatbase */
		box_pix = TPageEditor_ParentItem(self, box_pix); /* scroll */

		scroll = TPageEditor_LocateItem(self, box_pix);
		TRect_SetXYWH(&r, scroll->fScrollRect.fX, scroll->fScrollRect.fY,
			scroll->fClientRect.fWidth, scroll->fClientRect.fHeight);
		if (in_val_is_x) {
			PageLayout_CalcScrolledPosition(&r, in_val - r.fX, 0,
				scroll->fScrollRect.fWidth, scroll->fScrollRect.fHeight);
			update = (scroll->fScrollRect.fX != r.fX);
			scroll->fScrollRect.fX = r.fX;
		} else {
			PageLayout_CalcScrolledPosition(&r, 0, in_val - r.fY,
				scroll->fScrollRect.fWidth, scroll->fScrollRect.fHeight);
			update = (scroll->fScrollRect.fY != r.fY);
			scroll->fScrollRect.fY = r.fY;
		}
		if (!update) {
			TPageEditor_UnlocateItem(self, box_pix);
			break;
		}
		TPageEditor_UnlocateItem(self, box_pix);

		depot = TPageEditor_PageDepot(self);
		TPageDepot_MarkEventTargetListAsDirty(depot);
		TPageDepot_CollectBlinkerRect(depot);
		TPageDepot_ClearAllMarqueeSignal(depot);

		box_pix = TPageEditor_ParentItem(self, box_pix); /* outer block */
		block = TPageEditor_LocateItem(self, box_pix);
		TRect_SetXYWH(&r, 0, 0, block->fRect.fWidth, block->fRect.fHeight);
		if (block->fStyleEx != slim_pix_nil) {
			style_ex = TPageEditor_LocateBlockStyleEx(self, box_pix);
			TRect_InsetEdges(&r,
				style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
				style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
			TPageEditor_UnlocateBlockStyleEx(self, box_pix);
		}
		TPageEditor_UnlocateItem(self, box_pix);

		clipped = TPageEditor_TransCoordToView(self, box_pix, &dx, &dy, &clip_r);
		TRect_Offset(&r, dx, dy);
		TPageEditor_PrepareFocusOutlineInfo(self, slim_pix_nil, slim_false, &info);
		if (info.fFocusOutlineElementPix != slim_pix_nil
			&& TPageEditor_IsAncestorOf(self, in_element_pix, info.fFocusOutlineElementPix)) {
			TRect_Inset(&r, -info.fFocusOutlineWidth, -info.fFocusOutlineWidth);
			if (clipped) {
				update = TRect_IntersectRect(&r, &clip_r, &tmp_r);
				if (update) {
					if (info.fFocusOutlineWidth > 0) {
						TRect_Inset(&clip_r, -info.fFocusOutlineWidth * 2,
							-info.fFocusOutlineWidth * 2);
						TRect_IntersectRect(&r, &clip_r, &r);
					} else {
						TRect_SetRect(&r, &tmp_r);
					}
				} 
			}
		} else if (clipped) {
			update = TRect_IntersectRect(&r, &clip_r, &r);
		}
		if (update) {
			TBrowserPane_AWSInvalRect(self->fPane, &r);
			TBrowserPane_AWSUpdatePane(self->fPane);
		}
		break;
	default:
		break;
	}
}

slim_bool
DOM1_ROAttr_long_offset(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TPageEditor *editor;
	slim_pix element_pix, parent_pix;
	slim_pix outline_pix;
	slim_pix parent_outline_pix;
	TRect r, rr;
	slim_int err, flag;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_ROAttr_long_offset);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_long_offset"));
    /* 
        Readonly attribute
        HTMLElement              ::clientHeight, clientLeft, clientTop, clientWidth, offsetHeight,
                                   offsetLeft, offsetTop, offsetWidth, scrollHeight, scrollWidth
    */
    SLIM_ASSERT(in_get);

	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if (err != SLIM_E_OK)
		return slim_false;
	if (editor != slim_nil && in_objiftype == SLIM_DOM1_IF_HTMLHtmlElement)
		element_pix = editor->fElementRoot;
	TDOMValue_SetInt(out_val, 0);
	if (element_pix && TPageEditor_ElementBindType(editor, element_pix) != SLIM_EDITOR_BIND_NONE) {
		if (!TPageEditor_ElementCheckFormatDone(editor, element_pix)) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}

		if (in_info == SLIM_TOKEN_DOM1A_clientLeft || in_info == SLIM_TOKEN_DOM1A_clientTop
			|| in_info == SLIM_TOKEN_DOM1A_clientWidth || in_info == SLIM_TOKEN_DOM1A_clientHeight) {
			flag = SLIM_EDITOR_ELEMRECT_FLAG_CLIENT | SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY;
		} else if (in_info == SLIM_TOKEN_DOM1A_scrollWidth || in_info == SLIM_TOKEN_DOM1A_scrollHeight) {
			flag = SLIM_EDITOR_ELEMRECT_FLAG_SCROLL | SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY;
		} else if (in_info == SLIM_TOKEN_DOM1A_offsetLeft || in_info == SLIM_TOKEN_DOM1A_offsetTop) {
			if (TPageEditor_ParentItem(editor, element_pix) == editor->fElementRoot) {
				/* special case: document.body.offsetLeft and document.body.offsetTop always return 0 */
				TDOMValue_SetInt(out_val, 0);
				return slim_true;
			}
			flag = SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD;
		} else {
			/* offsetWidth, offsetHeight */
			flag = SLIM_FLAG_NONE;
		}

		err = TPageEditor_ElementRect(editor, element_pix, flag, &r);
		if (err == SLIM_E_WOULDBLOCK) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		if (in_info == SLIM_TOKEN_DOM1A_clientHeight || in_info == SLIM_TOKEN_DOM1A_offsetHeight
			|| in_info == SLIM_TOKEN_DOM1A_scrollHeight) {
			TDOMValue_SetInt(out_val, r.fHeight);
		} else if (in_info == SLIM_TOKEN_DOM1A_clientWidth || in_info == SLIM_TOKEN_DOM1A_offsetWidth
			|| in_info == SLIM_TOKEN_DOM1A_scrollWidth) {
			TDOMValue_SetInt(out_val, r.fWidth);
		} else if (in_info == SLIM_TOKEN_DOM1A_clientTop) {
			TDOMValue_SetInt(out_val, r.fY);
		} else if (in_info == SLIM_TOKEN_DOM1A_clientLeft) {
			TDOMValue_SetInt(out_val, r.fX);
		} else {
			parent_pix = TPageEditor_OffsetParent(editor, element_pix);
			if (parent_pix != slim_pix_nil && TPageEditor_ParentItem(editor, parent_pix) != editor->fElementRoot) {
				engine_class = TScriptEngine_Class(in_engine);
				if (TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &outline_pix)) {
					outline = TNetDoc_PageOutline(netdoc);
					parent_outline_pix = TPageOutline_FindAncestorByElement(outline, outline_pix, parent_pix);
					if ( parent_outline_pix!= slim_pix_nil) {
						if (DOMUtil_IsWaitForEditor(netdoc, parent_outline_pix)) {
							/* outline tree is ready, but editor tree is not ready yet */
							TScriptEngine_WouldBlock(in_engine);
							return slim_false;
						}
					}
				}
				if (!TPageEditor_ElementCheckFormatDone(editor, parent_pix)) {
					editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
					TScriptEngine_WouldBlock(in_engine);
					return slim_false;
				}
				err = TPageEditor_ElementRect(editor, parent_pix, SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD, &rr);
				if (err == SLIM_E_WOULDBLOCK) {
					editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
					TScriptEngine_WouldBlock(in_engine);
					return slim_false;
				}
			} else {
				TRect_SetXYWH(&rr, 0, 0, 0, 0);
			}
			if (in_info == SLIM_TOKEN_DOM1A_offsetTop) {
				TDOMValue_SetInt(out_val, r.fY - rr.fY);
			} else {
				SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_offsetLeft);
				TDOMValue_SetInt(out_val, r.fX - rr.fX);
			}
		}
	}
	return slim_true;
}


slim_bool
DOM1_MixAttr_long_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int length = -1, err;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	TInvokerInfo invoker;
	
    SLIM_ENTER(DOM1_MixAttr_long_unsignedlong);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_long_unsignedlong"));
    /* 
        Readonly attribute
        CharacterData            ::length(unsignedlong)
        HTMLCollection           ::length(unsignedlong)
        HTMLFormElement          ::length(long)
        HTMLOptionsCollection    ::length(unsignedlong) writable when options
        HTMLSelectElement        ::length(long)			 writable
        NamedNodeMap             ::length(unsignedlong)
        NodeList                 ::length(unsignedlong)
    */
	if (!out_val) {
		/* check readonly or not */
		return ((in_objiftype == SLIM_DOM1_IF_HTMLOptionsCollection) ||
				(in_objiftype == SLIM_DOM1_IF_HTMLSelectElement));
	}
	
	engine_class = TDOMBind_ScriptEngineClass(in_bind);

	/* get/put for options or select element */
	if ((in_objiftype == SLIM_DOM1_IF_HTMLOptionsCollection) || (in_objiftype == SLIM_DOM1_IF_HTMLSelectElement)) {
		TDOMObj col_obj;
		slim_int new_length;

		if (in_objiftype == SLIM_DOM1_IF_HTMLOptionsCollection) {
#ifdef SLIM_CONFIG_DEBUG
			TDOMObj parent;
			TToken *token;
			TDOMObj_GetListNodeObj(engine_class, in_obj, &parent, &token);
			SLIM_ASSERT(token == (TToken*)SLIM_TOKEN_DOM1A_options);
#endif
			col_obj = in_obj;
		} else {
			/* select element -> convert to options */
			col_obj = DOMBind_CreateSimpleList(in_bind->fClass, in_engine, in_obj, &SLIM_TOKEN_DOM1A_options->fBase, SLIM_TKNAM_HTEL_option,
											   SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLOptionsCollection, slim_nil);
			if (TDOMObj_IsNil(col_obj)) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
		}

		if (!in_get) {
			/* new length */
			TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
			new_length = TDOMValue_ToInt32(out_val, TScriptEngine_GetContext(in_engine));
			err = DOMUtil_ChangeSelectLength(in_engine, col_obj, new_length, &invoker);
			return err == SLIM_E_OK;
		} else {
			err = DOMUtil_SearchNodeList(in_engine, col_obj, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil, slim_nil);
			if (err != SLIM_E_OK) {
				return slim_false;
			}
			TDOMValue_SetInt(out_val, length);
			return slim_true;
		}
	}

	/* get */
	if ((in_objiftype == SLIM_DOM1_IF_NodeList) || (in_objiftype == SLIM_DOM1_IF_HTMLCollection)) {
		/* NodeList and HTMLCollection are implemented in similar way */
		err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil, slim_nil);
		if (err != SLIM_E_OK) {
			return slim_false;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_NamedNodeMap) {
		DOMUtil_SearchNodeMap(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil);
	} else if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_CharacterData, in_objiftype)) {
		TOutlineItem *item;
		slim_char *s;
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			return slim_false;
		}
		outline = TNetDoc_PageOutline(netdoc);
		item = TPageOutline_LocateItem(outline, tree_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
			item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
			item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
		s = TPageOutline_LocateContentString(outline, item->uCharacterData.fOffset);
		length = CharSet_StringChars(s, item->uCharacterData.fLength, TPageOutline_ContentStringCharSet(outline));
		TPageOutline_UnlocateContentString(outline);
		TPageOutline_UnlocateItem(outline, tree_pix);
		
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLFormElement) {
		/* get node list of form element (form.elements) */
		in_obj = DOMBind_CreateComplexList(in_bind->fClass, in_engine, in_obj, &SLIM_TOKEN_DOM1A_elements->fBase, slim_nil,
										   SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLCollection, slim_nil);
		if (!TDOMObj_IsNil(in_obj)) {
			err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil, slim_nil);
			if (err != SLIM_E_OK) {
				return slim_false;
			}
		}
	}

	if (length >= 0) {
		TDOMValue_SetInt(out_val, length);
		return slim_true;
	}
	SLIM_ASSERT(slim_false);
    return slim_false;
}


slim_bool
DOM1_ROAttr_unsignedshort(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int val;
	
    SLIM_ENTER(DOM1_ROAttr_unsignedshort);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_unsignedshort"));
    /* 
        Readonly attribute
        Node                     ::nodeType
    */
    SLIM_ASSERT(in_get);

	val = DOMBind_GetNodeType(in_bind->fClass, in_objiftype);
	SLIM_ASSERT(val >= 0);
	TDOMValue_SetInt(out_val, val);
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMObject(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TWWWCanvas canvas;
	slim_int err, style_type, iftype;
	TDOMString color_str;
	TColor color;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_RWAttr_DOMObject);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_DOMObject"));
    /* 
        Read & Write attribute
        CanvasRenderingContext2D ::fillStyle, strokeStyle
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err == SLIM_E_WOULDBLOCK) {
		return slim_true;
	} else if (err == SLIM_E_GENERIC) {
		if (in_get) {
			TDOMValue_SetNull(out_val);
		}
		return slim_false;
	}

	if (!(in_info == SLIM_TOKEN_DOM1A_fillStyle || in_info == SLIM_TOKEN_DOM1A_strokeStyle)) {
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		return slim_false;
	}

	if (in_get) {
		if (in_info == SLIM_TOKEN_DOM1A_fillStyle) {
			style_type = TWWWCanvas_FillStyleType(canvas);
		} else {
			style_type = TWWWCanvas_StrokeStyleType(canvas);
		}
		switch (style_type) {
		case SLIM_WWWCANVAS_STYLE_COLOR:
			if (in_info == SLIM_TOKEN_DOM1A_fillStyle) {
				color = TWWWCanvas_FillColor(canvas);
			} else {
				color = TWWWCanvas_StrokeColor(canvas);
			}

			color_str = DOMUtil_ColorToString(in_engine, color);
			if (!color_str) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}

			TDOMValue_SetNewDOMString(out_val, color_str);
			break;
		case SLIM_WWWCANVAS_STYLE_GRADIENT:
		{
			TDOMBindEntry dummy;
			TDOMObj gradient_obj;
			slim_opaque gradient;

			/* retrieve the current CanvasGradient from the WWWCanvas */
			if (in_info == SLIM_TOKEN_DOM1A_fillStyle) {
				gradient = (slim_opaque) TWWWCanvas_FillGradient(canvas);
			} else {
				gradient = (slim_opaque) TWWWCanvas_StrokeGradient(canvas);
			}

			/* use the current CanvasGradient to search for the correct object */
			dummy.fBase.fType = SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT;
			dummy.fBase.fFlag = SLIM_DOM_READWRITE;
			dummy.fBase.fObj = TDOMObj_Nil;
			dummy.fCanvasGradientObj.fUserData = gradient;

			gradient_obj = TDOMBind_FindBind(in_bind, &dummy);
			TDOMValue_SetObj(out_val, engine_class, gradient_obj);
		}
			break;
		case SLIM_WWWCANVAS_STYLE_PATTERN:
			/* not supported */
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
			/* fall through */
		default:
			TDOMValue_SetNull(out_val);
			return slim_false;
		}

		return slim_true;
	} else {
		/* set */
		if (TDOMValue_IsObj(out_val)) {
			/* DOMObject */
			TDOMObj dom_obj;
			TDOMBind *bind;
			slim_pix entry_pix;

			dom_obj = TDOMValue_GetObj(out_val);
			if (TDOMObj_IsDOMObj(engine_class, dom_obj)) {
				TDOMObj_GetBindAndBindPix(TScriptEngine_Class(in_engine), dom_obj, &bind, &entry_pix);

				/* check if object from other pane is used */
				if (bind != in_bind) {
					TScriptEngine_SetTypeError(in_engine);
					return slim_false;
				}

				iftype = TDOMObj_GetInterface(engine_class, dom_obj);
				if (iftype == SLIM_DOM1_IF_CanvasGradient) {
					TDOMBindCanvasGradientObjEntry *entry;
					TCanvasGradient gradient;

					entry = (TDOMBindCanvasGradientObjEntry *) TDOMBind_LocateEntry(bind, entry_pix);
					gradient = (TCanvasGradient) entry->fUserData;
					TDOMBind_UnlocateEntry(bind, entry_pix);

					if (in_info == SLIM_TOKEN_DOM1A_fillStyle) {
						TWWWCanvas_SetFillGradient(canvas, gradient);
					} else {
						TWWWCanvas_SetStrokeGradient(canvas, gradient);
					}

					return slim_true;
				} else if (iftype == SLIM_DOM1_IF_CanvasPattern) {
					/* not supported */
					SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
				}
				return slim_false;
			}
			/* ignore the invalid object value */
		} else {
			/* string */
			slim_bool valid_color;
			
			if (!TDOMValue_IsDOMString(out_val)) {
				return slim_true;
			}
			color_str = TDOMValue_GetDOMString(out_val);
			valid_color = slim_www_read_css3_color(TDOMString_Lock(color_str), TDOMString_Length(color_str), &color);
			TDOMString_Unlock(color_str);
			if (valid_color) {
				if (in_info == SLIM_TOKEN_DOM1A_fillStyle) {
					TWWWCanvas_SetFillColor(canvas, color);
				} else {
					TWWWCanvas_SetStrokeColor(canvas, color);
				}
				return slim_true;
			}
			/* does not support CSS3 color */
			/* ignore the invalid color value */
		}
		return slim_true;
	}
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
	return slim_false;
#endif /* SLIM_CONFIG_USE_CANVAS */
}

static slim_bool
TPageOutline_SerializeXMLNSAttributeDOMString(TPageOutline *self, slim_pix in_outline_pix, slim_pix in_prefix_pix,
											TDOMString in_str, TDOMStringFormatCookie *in_cookie, TSpecFastArray *inout_stack)
{
	TOutlineSerializedURI *item, item2;
	TOutlinePrefixInfo *info;
	TFixedString uri, prefix;
	slim_int i, length;
	slim_bool ok;

	if (in_prefix_pix == slim_pix_nil) {
		return slim_true;
	}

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
	if (TSpecFastArray_Append(inout_stack, &item2) < 0) {
		return slim_false;
	}
	if (!uri) {
		return slim_true;
	}

	ok = TDOMString_FormatChar(in_str, in_cookie, SLIM_C(' '));
	if (prefix) {
		ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("xmlns:"), 6);
		ok = ok && TDOMString_FormatFS(in_str, in_cookie, prefix);
	} else {
		ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("xmlns"), 5);
	}
	ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\""), 2);
	ok = ok && TPageOutline_SerializeSSDOMString(self, TFixedString_Lock(uri), TFixedString_Length(uri), in_str, in_cookie, slim_false);
	TFixedString_Unlock(uri);
	ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('"'));
	return ok;
}

void TPageOutline_RemoveSerializedURI(TPageOutline *self, slim_pix in_outline_pix, TSpecFastArray *inout_stack); /* in slim_outline_xml.c */

static slim_bool
TPageOutline_SerializeXMLAttributeDOMString(TPageOutline *self, slim_pix in_outline_pix, slim_pix in_attr_pix,
											TDOMString in_str, TDOMStringFormatCookie *in_cookie, TSpecFastArray *inout_stack)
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
			ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C(' '));
			prefix_pix = TOutlineAttributesReader_CurrentPrefixInfo(&reader);
			prefix = TPageOutline_PrefixInfoPrefix(self, prefix_pix);
			if (prefix) {
				ok = ok && TDOMString_FormatFS(in_str, in_cookie, prefix);
				ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C(':'));
			}
			ok = ok && TDOMString_FormatSS(in_str, in_cookie, attr_ss.s, attr_ss.len);
			if (len > 0) {
				SLIM_SPLIT_SS_SET(ss[0], val, len);
				if (slim_i18n_splboth_char(&ss[0], chset, SLIM_T("\""), 1, chset)) {
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\'"), 2);
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, val, len);
					ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('\''));
				} else {
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\""), 2);
					ok = ok && TDOMString_FormatSS(in_str, in_cookie, val, len);
					ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('\"'));
				}
			} else {
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("=\"\""), 3);
			}
			TOutlineNameID_Unlock(id, slim_false);

			ok = ok && TPageOutline_SerializeXMLNSAttributeDOMString(self, in_outline_pix, prefix_pix, in_str, in_cookie, inout_stack);
		} else {
			/* attribute is removed. */
		}
	}
	TOutlineAttributesReader_End(&reader);
	return ok;
}

static slim_bool
TPageOutline_SerializeXMLElementDOMString(TPageOutline *self, slim_pix in_outline_pix, TOutlineItem *in_item, slim_int in_dir,
										TDOMString in_str, TDOMStringFormatCookie *in_cookie, TSpecFastArray *inout_stack,
										slim_bool in_has_child)
{
	TFixedString prefix;
	slim_split_ss elem_ss;
	slim_bool ok = slim_true;

	if (in_dir == SLIM_DOWN) {
		if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
			ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('<'));
			prefix = TPageOutline_PrefixInfoPrefix(self, in_item->uElement.fPrefixInfo);
			if (prefix) {
				ok = ok && TDOMString_FormatFS(in_str, in_cookie, prefix);
				ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C(':'));
			}
			ok = ok && TDOMString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
			ok = ok && TPageOutline_SerializeXMLNSAttributeDOMString(self, in_outline_pix, in_item->uElement.fPrefixInfo, in_str, in_cookie, inout_stack);
			ok = ok && TPageOutline_SerializeXMLAttributeDOMString(self, in_outline_pix, in_item->uElement.fAttrPix, in_str, in_cookie, inout_stack);
			if (in_has_child) {
				ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('>'));
			} else {
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T(" />"), 3);
			}
			TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
		} else {
			ok = slim_true;
		}
	} else {
		if (in_has_child) {
			if (TOutlineNameID_Lock(&in_item->uElement.fNameID, slim_true, &elem_ss)) {
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, SLIM_T("</"), 2);
				prefix = TPageOutline_PrefixInfoPrefix(self, in_item->uElement.fPrefixInfo);
				if (prefix) {
					ok = ok && TDOMString_FormatFS(in_str, in_cookie, prefix);
					ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C(':'));
				}
				ok = ok && TDOMString_FormatSS(in_str, in_cookie, elem_ss.s, elem_ss.len);
				ok = ok && TDOMString_FormatChar(in_str, in_cookie, SLIM_C('>'));
				TOutlineNameID_Unlock(&in_item->uElement.fNameID, slim_true);
			} else {
				ok = slim_true;
			}
		}
		TPageOutline_RemoveSerializedURI(self, in_outline_pix, inout_stack);
	}
	return ok;
}

slim_int
TPageOutline_MakeSerializedXMLDOMString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix,
										slim_int in_flag, TDOMString *out_string)
{
	TPageOutlineTraverse trav;
	TOutlineItem *outline_item;
	TDOMString str;
	TDOMStringFormatCookie cookie;
	slim_pix pix;
	slim_int dir;
	slim_bool has_child, ok, text_asis;
	TSpecFastArray stack;

	if (!TSpecFastArray_Initialize(&stack, sizeof(TOutlineSerializedURI))) {
		return SLIM_E_NOMEM;
	}

	str = DOMString_NewSS(slim_nil, 0);
	if (str == slim_nil) {
		TSpecFastArray_Finalize(&stack);
		return SLIM_E_NOMEM;
	}

	TDOMString_StartFormat(str, &cookie);
	TPageOutlineTraverse_Initialize(&trav, in_start_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_end_pix, SLIM_UP)) {
			break;
		}
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (!(in_flag & SLIM_OUTLINE_SERIALIZE_INCLUDESELF)) {
			if (pix == in_start_pix && dir == SLIM_DOWN) {
				continue;
			}
			if (pix == in_end_pix && dir == SLIM_UP) {
				break;
			}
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
					ok = TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, text_asis);
				}
				break;
			case SLIM_OUTLINE_TYPEID_COMMENT:
				if (in_flag & SLIM_OUTLINE_SERIALIZE_TEXTONLY) {
					break;
				}
				if (dir == SLIM_DOWN) {
					ok = TDOMString_FormatSS(str, &cookie, SLIM_T("<!--"), 4);
					ok = ok && TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, slim_true);
					ok = ok && TDOMString_FormatSS(str, &cookie, SLIM_T("-->"), 3);
				}
				break;
			case SLIM_OUTLINE_TYPEID_CDATASECTION:
				if (dir == SLIM_DOWN) {
					if (in_flag & SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER) {
						ok = TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, slim_true);
					} else {
						ok = TDOMString_FormatSS(str, &cookie, SLIM_T("<![CDATA["), 9);
						ok = ok && TPageOutline_SerializeTextDOMString(self, outline_item, str, &cookie, slim_true);
						ok = ok && TDOMString_FormatSS(str, &cookie, SLIM_T("]]>"), 3);
					}
				}
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				if (in_flag & SLIM_OUTLINE_SERIALIZE_TEXTONLY) {
					break;
				}
				/* Ugh!: skip internal tag */
				has_child = TPageOutline_FirstChild(self, pix) != slim_pix_nil;
				ok = TPageOutline_SerializeXMLElementDOMString(self, pix, outline_item, dir, str, &cookie, &stack, has_child);
				break;
			case SLIM_OUTLINE_TYPEID_PI:
				if (dir == SLIM_DOWN) {
					ok = TPageOutline_SerializePINodeDOMString(self, pix, outline_item, str, &cookie, in_flag);
				}
				break;
			default:
				break;
			}
		}
		TPageOutline_UnlockItem(self, pix);
		if (!ok) {
			TDOMString_EndFormat(str, &cookie);
			TDOMString_Delete(str);
			TSpecFastArray_Finalize(&stack);
			return SLIM_E_NOMEM;
		}
	}
	TDOMString_EndFormat(str, &cookie);
	*out_string = str;
	TSpecFastArray_Finalize(&stack);
	return SLIM_E_OK;
}

static TDOMString
THTTPCookies_MakeCookiesDOMString(THTTPCookies *self, slim_char *in_url, slim_int in_urllen, slim_bool in_secure,
								slim_int *out_len)
{
	slim_split_ss url_host, url_path;
	THTTPCookieEntry entry, next;
	iTHTTPCookieEntry *ientry;
	slim_char *domain, *path, *name, *value;
	slim_int domainlen, pathlen, namelen, valuelen;
	slim_time present_time;
	slim_bool time_valid;
	slim_vhandle entry_array_h;
	THTTPCookieEntry *entry_array_p;
	slim_int entry_array_items;
	slim_int i, j, m, n;
	TDOMString result_string;
	TDOMStringFormatCookie result_format;
	slim_int slen;
	slim_int flag = SLIM_FLAG_NONE;	/* default: netscape cookie */
	slim_bool remove_dot;

	SLIM_ENTER(THTTPCookies_MakeCookiesString);

	entry_array_h = slim_nil;
	result_string = slim_nil;
	remove_dot = ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_DOMAIN) == SLIM_FLAG_NONE);

	HTTPCookie_HostPath(in_url, in_urllen, &url_host, &url_path);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	entry_array_h = slim_vhandle_alloc(0);
	SLIM_FROM_POP();
	if (entry_array_h == slim_nil) {
		goto escape0; /* FAILD : out of memory. */
	}
	entry_array_items = 0;

	time_valid = slim_time_currenttime(&present_time);
	entry = self->fHead;
	while (entry != slim_nil) {
		ientry = THTTPCookieEntry_Lock(entry);
		next = ientry->fNext;
		if (time_valid && (ientry->fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0 &&
				slim_time_cmp_less_than(&ientry->fExpires, &present_time)) {
			/* delete entry which has already done expire. */
			THTTPCookieEntry_Unlock(entry);
			THTTPCookies_RemoveEntry(self, entry);
			THTTPCookies_DeleteEntry(self, entry);
		} else {
			domain = iTHTTPCookieEntry_LockDomain(ientry);
			domainlen = iTHTTPCookieEntry_DomainLength(ientry);
			if (HTTPCookie_IsHostWithinDomain(domain, domainlen, url_host.s, url_host.len, remove_dot)) {
				path = iTHTTPCookieEntry_LockPath(ientry);
				pathlen = iTHTTPCookieEntry_PathLength(ientry);
				if ((pathlen == url_path.len || (pathlen < url_path.len && (path[pathlen - 1] == SLIM_C('/') || url_path.s[pathlen] == SLIM_C('/'))))
					&& slim_ss_streq_ss(path, pathlen, url_path.s, pathlen)) {
					if ((((ientry->fFlag & SLIM_HTTPCOOKIE_IS_SECURE) != 0 && in_secure) ||
							(ientry->fFlag & SLIM_HTTPCOOKIE_IS_SECURE) == 0) &&
							(ientry->fFlag & SLIM_HTTPCOOKIE_IS_HTTPONLY) == 0) {
						if (!slim_vhandle_realloc(entry_array_h, sizeof(THTTPCookieEntry) * (entry_array_items + 1))) {
							iTHTTPCookieEntry_UnlockPath(ientry);
							iTHTTPCookieEntry_UnlockDomain(ientry);
							THTTPCookieEntry_Unlock(entry);
							goto escape0; /* FAILD : out of memory. */
						}
						entry_array_p = (THTTPCookieEntry *)slim_vhandle_locate(entry_array_h);
						*(entry_array_p + entry_array_items) = entry;
						slim_vhandle_unlocate(entry_array_h);
						entry_array_items++;
						flag |= (ientry->fFlag & SLIM_HTTPCOOKIE_VERSION_MASK);
					}
				}
				iTHTTPCookieEntry_UnlockPath(ientry);
			}
			iTHTTPCookieEntry_UnlockDomain(ientry);
			THTTPCookieEntry_Unlock(entry);
		}
		entry = next;
	}

	if (entry_array_items == 0) {
		goto escape0; /* SUCCEEDED : there is no cookie that matches in_url. */
	}

	entry_array_p = (THTTPCookieEntry *)slim_vhandle_lock(entry_array_h);

	/*	"http://www.netscape.com/newsref/std/cookie_spec.html" states as follows.

			When sending cookies to a server, all cookies with a more specific path mapping
			should be sent before cookies with less specific path mappings.
			For example, a cookie "name1=foo" with a path mapping of "/" should be sent
			after a cookie "name1=foo2" with a path mapping of "/bar" if they are both to be sent.

		Used sort algorithm is INSERTION SORT.
		Though generally it is late, it isn't thought a problem very much. Because, for the following reason.

			* There are not many entries to send usually. At most, 3 or 4?

			* If it lines up to a certain extent, INSERTION SORT is high speed comparatively.
			  The result sorted according to the length of path is held by the sort according to least-recently-used.
			  Therefore, it will keep lining up for a while to a certain extent. */

	for (i = 1; i < entry_array_items; i++) {
		entry = entry_array_p[i];
		ientry = THTTPCookieEntry_Locate(entry);
		m = iTHTTPCookieEntry_PathLength(ientry);
		THTTPCookieEntry_Unlocate(entry);
		for (j = i - 1; j >= 0; j--) {
			ientry = THTTPCookieEntry_Locate(entry_array_p[j]);
			n = iTHTTPCookieEntry_PathLength(ientry);
			THTTPCookieEntry_Unlocate(entry_array_p[j]);
			if (n >= m) {
				break;
			}
			entry_array_p[j + 1] = entry_array_p[j];
		}
		entry_array_p[j + 1] = entry;
	}

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	result_string = DOMString_NewSS(slim_nil, 0);
	SLIM_FROM_POP();
	if (result_string == slim_nil) {
		goto escape1; /* FAILD : out of memory. */
	}
	TDOMString_StartFormat(result_string, &result_format);
	if ((flag & SLIM_HTTPCOOKIE_RFC2109_COOKIE) != 0) {
		if (!TDOMString_FormatSS(result_string, &result_format, SLIM_T("$Version=\"1\"; "), 14)) {
			TDOMString_EndFormat(result_string, &result_format);
			goto escape1;
		}
	}
	for (i = 0; i < entry_array_items; i++) {
		/* sort according to least-recently-used */
		THTTPCookies_RemoveEntry(self, entry_array_p[i]);
		THTTPCookies_AppendEntry(self, entry_array_p[i]);

		ientry = THTTPCookieEntry_Lock(entry_array_p[i]);
		name = iTHTTPCookieEntry_LockName(ientry);
		value = iTHTTPCookieEntry_LockValue(ientry);
		domain = iTHTTPCookieEntry_LockDomain(ientry);
		path = iTHTTPCookieEntry_LockPath(ientry);
		namelen = iTHTTPCookieEntry_NameLength(ientry);
		valuelen = iTHTTPCookieEntry_ValueLength(ientry);
		domainlen = iTHTTPCookieEntry_DomainLength(ientry);
		pathlen = iTHTTPCookieEntry_PathLength(ientry);
		flag = ientry->fFlag;
		if (i != 0) { /* This means not to be first. */
			if (!TDOMString_FormatSS(result_string, &result_format, SLIM_T("; "), 2)) {
				goto escape2; /* FAILD : out of memory. */
			}
		}
		if (!TDOMString_FormatSS(result_string, &result_format, name, namelen)) {
			goto escape2; /* FAILD : out of memory. */
		}
		if (!TDOMString_FormatChar(result_string, &result_format, SLIM_C('='))) {
			goto escape2; /* FAILD : out of memory. */
		}
		if (!TDOMString_FormatSS(result_string, &result_format, value, valuelen)) {
			goto escape2; /* FAILD : out of memory. */
		}
		if ((flag & SLIM_HTTPCOOKIE_RFC2109_COOKIE) != 0) {
			if ((flag & SLIM_HTTPCOOKIE_PATH_SPECIFIED) != 0) {
				if (!TDOMString_FormatSS(result_string, &result_format, SLIM_T("; "), 2)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TDOMString_FormatSS(result_string, &result_format, SLIM_T("$Path=\""), 7)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TDOMString_FormatSS(result_string, &result_format, path, pathlen)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TDOMString_FormatChar(result_string, &result_format, SLIM_C('\"'))) {
					goto escape2; /* FAILD : out of memory. */
				}
			}
			if ((flag & SLIM_HTTPCOOKIE_DOMAIN_SPECIFIED) != 0) {
				if (!TDOMString_FormatSS(result_string, &result_format, SLIM_T("; "), 2)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TDOMString_FormatSS(result_string, &result_format, SLIM_T("$Domain=\""), 9)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TDOMString_FormatSS(result_string, &result_format, domain, domainlen)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TDOMString_FormatChar(result_string, &result_format, SLIM_C('\"'))) {
					goto escape2; /* FAILD : out of memory. */
				}
			}
		}
		iTHTTPCookieEntry_UnlockPath(ientry);
		iTHTTPCookieEntry_UnlockDomain(ientry);
		iTHTTPCookieEntry_UnlockValue(ientry);
		iTHTTPCookieEntry_UnlockName(ientry);
		THTTPCookieEntry_Unlock(entry_array_p[i]);
	}
	slen = TDOMString_EndFormat(result_string, &result_format);

	slim_vhandle_unlock(entry_array_h);
	slim_vhandle_free(entry_array_h);
	if (out_len != slim_nil) {
		*out_len = slen;
	}
	return result_string; /* SUCCEEDED : there are cookies that matches in_url. */

escape2:
	iTHTTPCookieEntry_UnlockPath(ientry);
	iTHTTPCookieEntry_UnlockDomain(ientry);
	iTHTTPCookieEntry_UnlockValue(ientry);
	iTHTTPCookieEntry_UnlockName(ientry);
	THTTPCookieEntry_Unlock(entry_array_p[i]);
	TDOMString_EndFormat(result_string, &result_format);
escape1:
	slim_vhandle_unlock(entry_array_h);
escape0:
	if (entry_array_h != slim_nil) {
		slim_vhandle_free(entry_array_h);
	}
	if (result_string != slim_nil) {
		TDOMString_Delete(result_string);
	}
	if (out_len != slim_nil) {
		*out_len = 0;
	}
	return slim_nil;
}

static TDOMString
HTTPStream_MakeCookiesDOMString(THTTPStreamClass *in_class, TURLString in_url, slim_bool in_secure)
{
	slim_int len;
	TDOMString cookie;

	SLIM_ASSERT(in_url != slim_nil);
	if (in_url == slim_nil) {
		return slim_nil;
	}
	if (!TURLString_IsHTTP(in_url) && !TURLString_IsHTTPS(in_url)) {
		return slim_nil;
	}

	cookie = THTTPCookies_MakeCookiesDOMString(
				&in_class->fCookie, TURLString_Lock(in_url), TURLString_Length(in_url), in_secure, &len);
	TURLString_Unlock(in_url);

	return cookie;
}

/* 
*function: discard cookies if 
*	a). it has "httponly" flag.
*	b). same cookie(domain, path and name) with httponly property already exists.
*/
static slim_int
HTTPStream_PreSetDOMCookie(THTTPStreamClass *in_class, TURLString in_url, slim_char *in_cookie, slim_int in_cookie_len, TString *out_str)
{
	return THTTPCookies_PreSetDOMCookie(&in_class->fCookie, in_url, in_cookie, in_cookie_len, out_str);
}

slim_bool
DOM1_RWAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMString new_val;
	TInvokerInfo invoker;
#ifdef SLIM_CONFIG_USE_HTTP
	TBrowserPane *pane;
	TURLString url;
	TDOMString str;
	TString cookie, buf_str;
	THTTPStreamClass *http_class;
	TBRCmdMatchParam param;
#endif
	slim_int err;
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_int new_val_len;
	TWWWCanvas canvas;
	slim_char *new_val_s;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_RWAttr_DOMString);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString"));
    /* 
        Read & Write attribute
        CanvasRenderingContext2D ::globalCompositeOperation, lineCap, lineJoin, shadowColor
        HTMLAppletElement        ::archive
        HTMLDocument             ::cookie, domain
        HTMLObjectElement        ::archive
        HTMLScriptElement        ::event
        Node                     ::prefix (raises DOMException on setting),
                                   textContent (raises DOMException on setting) (raises DOMException on retrieval)
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (in_get) {
		if (in_info == SLIM_TOKEN_DOM1A_event) {
			/* reserved for future use */
			TDOMValue_SetReservedForFutureUse(out_val, in_bind);
			return slim_true;
		}
	}

	if (in_info == SLIM_TOKEN_DOM1A_textContent) {
		switch (DOMBind_GetNodeType(in_bind->fClass, in_objiftype)) {
		case SLIM_DOM_C_Node_ELEMENT_NODE:
			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
				return slim_false;
			if (in_get) {
				if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
					TScriptEngine_WouldBlock(in_engine);
					return slim_false;
				}
				err = TPageOutline_MakeSerializedXMLDOMString(TNetDoc_PageOutline(netdoc), tree_pix, tree_pix,
					SLIM_OUTLINE_SERIALIZE_TEXTONLY|SLIM_OUTLINE_SERIALIZE_TEXTASIS|SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER,
					&new_val);
				if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				TDOMValue_SetNewDOMString(out_val, new_val);
				return slim_true;
			} else {
				new_val = TDOMValue_ToDOMString(out_val);
				if (!new_val) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
				err = TNetDoc_ReplaceElement(netdoc, tree_pix, TDOMString_Lock(new_val), TDOMString_Length(new_val),
					SLIM_NETDOC_REPLACE_WHERE_INNER, slim_true, (slim_opaque)in_engine, &invoker);
				TDOMString_Unlock(new_val);
				TDOMString_Delete(new_val);
				if (err == SLIM_E_WOULDBLOCK) {
					TScriptEngine_WouldBlock(in_engine);
					return slim_false;
				} else if (err == SLIM_E_INVAL) {
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
					return slim_false;
				} else if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				} else {
					return slim_true;
				}
			}
		case SLIM_DOM_C_Node_TEXT_NODE:
		case SLIM_DOM_C_Node_CDATA_SECTION_NODE:
		case SLIM_DOM_C_Node_PROCESSING_INSTRUCTION_NODE:
		case SLIM_DOM_C_Node_COMMENT_NODE:
			return DOM1_RWAttr_DOMString_nodeValue(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
		default:
		case SLIM_DOM_C_Node_DOCUMENT_NODE:
		case SLIM_DOM_C_Node_DOCUMENT_TYPE_NODE:
		case SLIM_DOM_C_Node_NOTATION_NODE:
			if (in_get) {
				TDOMValue_SetNull(out_val);
			} else {
				/* do nothing */
			}
			return slim_true;
		}
	}
	if (in_info == SLIM_TOKEN_DOM1A_prefix) {
		TFixedString prefix = slim_nil;
		TDOMString result;

		if (in_get) {
			if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Element, in_objiftype)) {
				if (TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
					TPageOutline_ElementURIAndPrefix(TNetDoc_PageOutline(netdoc), tree_pix, slim_nil, &prefix);
				}
			} else if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
				TDOMObj_GetAttrNameValue(engine_class, in_obj, slim_nil, slim_nil, &prefix, slim_nil, slim_nil);
			}
			if (prefix) {
				result = DOMString_NewFS(prefix);
				if (!result) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_true;
				}
				TDOMValue_SetNewDOMString(out_val, result);
			} else {
				TDOMValue_SetNull(out_val);
			}
			return slim_true;
		} else {
			return slim_true;
		}
	}
	if (in_info == SLIM_TOKEN_DOM1A_archive) {
		/* Ugh!: not live */
		return (DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info),
										   out_val, in_get, slim_false) != slim_nil);
	}
	if (in_info == SLIM_TOKEN_DOM1A_domain) {
		if (in_get) {
			err = TScriptEngine_GetDocumentDomain(in_engine, in_bind, in_obj, out_val);
			return slim_true;
		} else {
			err = TScriptEngine_SetDocumentDomain(in_engine, in_bind, in_obj, out_val);
			if (err == SLIM_E_NOMEM)
				return slim_false;
			return slim_true;
		}
	}
#ifdef SLIM_CONFIG_USE_HTTP
	str = slim_nil;
	if (in_info == SLIM_TOKEN_DOM1A_cookie) {
		http_class = TBrowser_HTTPStreamClass(in_bind->fClass->fBrowser);
		url = TDOMObj_GetURL(engine_class, in_obj);
		if (in_get) {
			cookie = slim_nil;
			if (in_bind->fClass->fReadCookieProc) {
				str = slim_nil;
				err = (*in_bind->fClass->fReadCookieProc)(in_engine, in_bind, in_obj, &cookie);
			} else {
				if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
					return slim_false;
				}
				TBrowserPane_SetRequestPagePref(pane);
				if (TBrowserPane_SendCookie(pane)) {
					TBRCmdMatchParam_InitCallback(&param, TBrowserCommand_CheckCommandID,
						(slim_opaque)SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG);
					if (TBrowserCommandQueue_Find(&in_bind->fClass->fBrowser->fCommandQueue, &param)) {
						/* wait a reply for QueryCookieDialog command */
						TScriptEngine_WouldBlock(in_engine);
						err = SLIM_E_WOULDBLOCK;
					} else {
						str = HTTPStream_MakeCookiesDOMString(http_class, url, TURLString_IsHTTPS(url));
						if (str)
							err = SLIM_E_OK;
						else
							err = SLIM_E_NOTFOUND;
					}
				} else {
					err = SLIM_E_NOTFOUND;
				}
			}
			SLIM_ASSERT((err == SLIM_E_OK && cookie != slim_nil) || (err != SLIM_E_OK && cookie == slim_nil));
			switch (err) {
			case SLIM_E_OK:
				if (str == slim_nil) {
					SLIM_ASSERT(cookie != slim_nil);
					str = DOMString_NewTS(cookie);
					TString_Delete(cookie);
				}
				if (str == slim_nil)
					goto no_memory;
				TDOMValue_SetNewDOMString(out_val, str);
				break;
			case SLIM_E_NOTFOUND:
				TDOMValue_SetDOMString(out_val, in_bind->fEmptyDOMString);
				break;
			case SLIM_E_WOULDBLOCK:
				return slim_false;
			case SLIM_E_NOMEM:
				return slim_false;
			default:
				TDOMValue_SetUndefined(out_val);
				return slim_false;
			}
		} else {
			slim_split_ss ss[3];
			slim_bool has_eol, memory_err;
			TString result_str;
			TStringFormatCookie result_format;
			slim_char *s;

			has_eol = memory_err = slim_false;
			str = TDOMValue_ToDOMString(out_val);
			if (!str) {
				goto no_memory;
			}

			result_str = String_NewSS(slim_nil, 0);
			if (!result_str) {
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				goto no_memory;
			}

			SLIM_SPLIT_SS_SET(ss[0], TDOMString_Lock(str), TDOMString_Length(str));
			TString_ContinueFormat(result_str, &result_format, 0);
			while (slim_splafter_char(ss, SLIM_C(';'))) {
				/* if a attr-value pair has any eol characters, 
				only use sub-string before first eol character */
				has_eol = slim_splbefore_eol(&ss[1]);
				if (!TString_FormatSS(result_str, &result_format, ss[2].s, ss[2].len)) {
					memory_err = slim_true;
					TString_EndFormat(result_str, &result_format);
					goto tidy;
				}
				if (has_eol && !TString_FormatChar(result_str, &result_format, SLIM_C(';'))) {
					memory_err = slim_true;
					TString_EndFormat(result_str, &result_format);
					goto tidy;
				}
			}
			/* last attr-value pair */
			if (!TString_FormatSS(result_str, &result_format, ss[1].s, ss[1].len)) {
					memory_err = slim_true;
					TString_EndFormat(result_str, &result_format);
					goto tidy;
			}
			TString_EndFormat(result_str, &result_format);

			s = TString_Lock(result_str);
			err = HTTPStream_PreSetDOMCookie(http_class, url, s, slim_strlen(s), &buf_str);
			if (err == SLIM_E_NOMEM) {
				memory_err = slim_true;
				goto tidy;
			}
			if (TString_Length(buf_str) > 0) {
				s = TString_Lock(buf_str);
				err = HTTPStream_SetCookie(http_class, url, s, slim_strlen(s));
				TString_Unlock(buf_str);
				if (err == SLIM_E_NOMEM) {
					memory_err = slim_true;
				}
			}
			TString_Delete(buf_str);
tidy:
			TString_Unlock(result_str);
			TString_Delete(result_str);
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
			if (memory_err)
				goto no_memory;
		}
		return slim_true;
	}
#endif /* SLIM_CONFIG_USE_HTTP */

#ifdef SLIM_CONFIG_USE_CANVAS
	if (in_info == SLIM_TOKEN_DOM1A_lineCap) {
		err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
		if (err == SLIM_E_WOULDBLOCK) {
			return slim_true;
		} else if (err == SLIM_E_GENERIC) {
			if (in_get) {
				TDOMValue_SetNull(out_val);
			}
			return slim_false;
		}

		if (in_get) {
			new_val_len = TWWWCanvas_LineCap(canvas, &new_val_s);
			new_val = DOMString_NewSS(new_val_s, new_val_len);
			if (!new_val) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_val, new_val);
		} else {
			if (!TDOMValue_IsDOMString(out_val)) {
				return slim_true;
			}
			new_val = TDOMValue_GetDOMString(out_val);
			new_val_s = TDOMString_Lock(new_val);
			new_val_len = TDOMString_Length(new_val);
			TWWWCanvas_SetLineCap(canvas, new_val_s, new_val_len);
			TDOMString_Unlock(new_val);
		}
		return slim_true;
	}
	if (in_info == SLIM_TOKEN_DOM1A_lineJoin) {
		err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
		if (err == SLIM_E_WOULDBLOCK) {
			return slim_true;
		} else if (err == SLIM_E_GENERIC) {
			if (in_get) {
				TDOMValue_SetNull(out_val);
			}
			return slim_false;
		}

		if (in_get) {
			new_val_len = TWWWCanvas_LineJoin(canvas, &new_val_s);
			new_val = DOMString_NewSS(new_val_s, new_val_len);
			if (!new_val) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_val, new_val);
		} else {
			if (!TDOMValue_IsDOMString(out_val)) {
				return slim_true;
			}
			new_val = TDOMValue_GetDOMString(out_val);
			new_val_s = TDOMString_Lock(new_val);
			new_val_len = TDOMString_Length(new_val);
			TWWWCanvas_SetLineJoin(canvas, new_val_s, new_val_len);
			TDOMString_Unlock(new_val);
		}
		return slim_true;
	}
#endif /* SLIM_CONFIG_USE_CANVAS */

	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;

#ifdef SLIM_CONFIG_USE_HTTP
no_memory:
	TDOMValue_SetUndefined(out_val);
	TScriptEngine_SetMemoryError(in_engine);
	return slim_false;
#endif
}


slim_bool
DOM1_RWAttr_DOMString_HTML(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TPageOutline *outline;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class;
	TDOMString new_val;
	slim_int err, flag;
	slim_pix tree_pix;
	slim_bool includeself, text;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_RWAttr_DOMString_HTML);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_DOMString_HTML"));
    /* 
        Readonly attribute
        HTMLElement              ::innerHTML, innerText, outerHTML, outerText
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	includeself = (in_info == SLIM_TOKEN_DOM1A_outerHTML) || (in_info == SLIM_TOKEN_DOM1A_outerText);
	text = (in_info == SLIM_TOKEN_DOM1A_innerText) || (in_info == SLIM_TOKEN_DOM1A_outerText);

	if (in_get) {
		if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		flag = SLIM_FLAG_NONE;
		if (includeself)
			flag |= SLIM_OUTLINE_SERIALIZE_INCLUDESELF;
		if (text)
			flag |= SLIM_OUTLINE_SERIALIZE_TEXTONLY | SLIM_OUTLINE_SERIALIZE_TEXTASIS;
		if (MIMEInfo_IDIsXML(&in_bind->fClass->fBrowser->fMIMEInfoClass, TContent_ContentType(netdoc->fContent)))
			flag |= SLIM_OUTLINE_SERIALIZE_XML;
		err = TPageOutline_MakeSerializedHTMLDOMString(outline, tree_pix, slim_pix_nil, flag, &new_val);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		TDOMValue_SetNewDOMString(out_val, new_val);
		return slim_true;
	} else {
		new_val = TDOMValue_ToDOMString(out_val);
		if (!new_val) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
		err = TNetDoc_ReplaceElement(netdoc, tree_pix, TDOMString_Lock(new_val), TDOMString_Length(new_val),
			includeself ? SLIM_NETDOC_REPLACE_WHERE_OUTER : SLIM_NETDOC_REPLACE_WHERE_INNER, text, (slim_opaque)in_engine, &invoker);
		TDOMString_Unlock(new_val);
		TDOMString_Delete(new_val);
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return slim_false;
		} else if (err != SLIM_E_OK) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		} else {
			return slim_true;
		}
	}
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_bool DOMBind_Ext_CheckWidthHeightIsWritable(TScriptEngine in_engine, TDOMObj in_obj);
#endif

slim_bool
DOM1_MixAttr_DOMString_long_width(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool readonly;

    SLIM_ENTER(DOM1_MixAttr_DOMString_long_width);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_MixAttr_DOMString_long_width"));
    /* 
        Read & Write attribute
        HTMLAppletElement        ::width(DOMString_attr)
        HTMLCanvasElement        ::width(long)
        HTMLDocument             ::width(long)
        HTMLHRElement            ::width(DOMString_attr)
        HTMLIFrameElement        ::width(DOMString_attr)
        HTMLImageElement         ::width(DOMString_attr)
        HTMLObjectElement        ::width(DOMString_attr)
        HTMLPreElement           ::width(long_attr)
        HTMLTableCellElement     ::width(DOMString_attr)
        HTMLTableColElement      ::width(DOMString_attr)
        HTMLTableElement         ::width(DOMString_attr)
        Readonly attribute
        ImageData                ::width(long)
    */

	readonly = (in_objiftype == SLIM_DOM1_IF_ImageData);

	if (!out_val) {
		/* check writable or not */
		return !readonly;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		}
		/* Ugh!: N/A */
		/* ImageData is not yet implemented */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}
	
	if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
		TScriptEngineClass *engine_class;
		TBrowserPane *pane;
		slim_int width;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (in_get) {
			width = pane->fPageLayout.fDocumentWidth;
			TDOMValue_SetInt(out_val, width);
			return slim_true;
		} else {
			/* N/A */
			return slim_false;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLImageElement) {
		TPageEditor *editor;
		TEditorStyle_InlineEx *style_ex;
		slim_int err, width;
		slim_pix element_pix, box_pix;

		if (in_get) {
			err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
			if (err != SLIM_E_OK)
				return slim_false;
			box_pix = (element_pix != slim_pix_nil) ? TPageEditor_ElementBoxPix(editor, element_pix) : slim_pix_nil;
			if (box_pix == slim_pix_nil) {
				DOMUtil_GetImageWidthHeightAttr(in_engine, in_obj,
					TDOM1AttrInfo_GetItemName(in_info), slim_true, out_val);
				return slim_true;
			}
			style_ex = TPageEditor_LocateInlineStyleEx(editor, box_pix);
			width = style_ex->fWidth;
			TPageEditor_UnlocateInlineStyleEx(editor, box_pix);
			if (width < 0) {
				/* auto-size, image width is not determined yet */
				TScriptEngine_WouldBlock(in_engine);
				/* force format progressively all images */
				editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
				return slim_false;
			}
			TDOMValue_SetInt(out_val, width);
			return slim_true;
		} else {
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_width, out_val, in_get);
			return slim_true;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLCanvasElement) {
#ifdef SLIM_CONFIG_USE_CANVAS
		if (in_get) {
			DOMUtil_GetCanvasWidthHeightAttr(in_engine, in_obj,
					SLIM_EDITOR_DEFAULT_CANVAS_WIDTH, SLIM_TKID_HTAT_width, out_val);
		} else {
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_width, out_val, in_get);
		}
		return slim_true;
#else
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		return slim_false;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_HBBTV
	} else if ((in_objiftype == SLIM_DOM1_IF_HTMLEmbedElement) || (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement)) {
		slim_bool worthtrying = slim_true;
		if (!in_get)
		{
			worthtrying = DOMBind_Ext_CheckWidthHeightIsWritable(in_engine, in_obj);
		}
		if (worthtrying)
		{
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_width, out_val, in_get);
			return slim_true;
		}
		return slim_false;
#endif
	} else {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_width, out_val, in_get, slim_false);
		return slim_true;
	}
}


slim_bool
DOM1_MixAttr_DOMString_long_height(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool readonly;

    SLIM_ENTER(DOM1_MixAttr_DOMString_long_height);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_MixAttr_DOMString_long_height"));
    /* 
        Read & Write attribute
        HTMLAppletElement        ::height(DOMString_attr)
        HTMLCanvasElement        ::height(long)
        HTMLDocument             ::height(long)
        HTMLIFrameElement        ::height(DOMString_attr)
        HTMLImageElement         ::height(DOMString_attr)
        HTMLObjectElement        ::height(DOMString_attr)
        HTMLTableCellElement     ::height(DOMString_attr)
        Readonly attribute
        ImageData                ::height(long)
    */

	readonly = (in_objiftype == SLIM_DOM1_IF_ImageData);

	if (!out_val) {
		/* check writable or not */
		return !readonly;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		}
		/* Ugh!: N/A */
		/* ImageData is not yet implemented */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
		TScriptEngineClass *engine_class;
		TBrowserPane *pane;
		slim_int height;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (in_get) {
			height = pane->fPageLayout.fDocumentHeight;
			TDOMValue_SetInt(out_val, height);
			return slim_true;
		} else {
			/* N/A */
			return slim_false;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLImageElement) {
		TPageEditor *editor;
		TEditorStyle_InlineEx *style_ex;
		slim_int err, height;
		slim_pix element_pix, box_pix;

		if (in_get) {
			err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
			if (err != SLIM_E_OK)
				return slim_false;
			box_pix = (element_pix != slim_pix_nil) ? TPageEditor_ElementBoxPix(editor, element_pix) : slim_pix_nil;
			if (box_pix == slim_pix_nil) {
				DOMUtil_GetImageWidthHeightAttr(in_engine, in_obj,
					TDOM1AttrInfo_GetItemName(in_info), slim_false, out_val);
				return slim_true;
			}
			style_ex = TPageEditor_LocateInlineStyleEx(editor, box_pix);
			height = style_ex->fHeight;
			TPageEditor_UnlocateInlineStyleEx(editor, box_pix);
			if (height < 0) {
				/* auto-size, image height is not determined yet */
				TScriptEngine_WouldBlock(in_engine);
				/* force format progressively all images */
				editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
				return slim_false;
			}
			TDOMValue_SetInt(out_val, height);
			return slim_true;
		} else {
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_height, out_val, in_get);
			return slim_true;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLCanvasElement) {
#ifdef SLIM_CONFIG_USE_CANVAS
		if (in_get) {
			DOMUtil_GetCanvasWidthHeightAttr(in_engine, in_obj,
					SLIM_EDITOR_DEFAULT_CANVAS_HEIGHT, SLIM_TKID_HTAT_height, out_val);
		} else {
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_height, out_val, in_get);
		}
		return slim_true;
#else
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		return slim_false;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_HBBTV
	} else if ((in_objiftype == SLIM_DOM1_IF_HTMLEmbedElement) || (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement)) {
		slim_bool worthtrying = slim_true;
		if (!in_get)
		{
			worthtrying = DOMBind_Ext_CheckWidthHeightIsWritable(in_engine, in_obj);
		}
		if (worthtrying)
		{
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_height, out_val, in_get);
			return slim_true;
		}
		return slim_false;
#endif
	} else {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_height, out_val, in_get, slim_false);
		return slim_true;
	}
}


slim_bool
DOM1_RWAttr_DOMString_attr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TDOMObj body;
	slim_char *attr_name;
	slim_int err;

    SLIM_ENTER(DOM1_RWAttr_DOMString_attr);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_attr"));
    /* 
        Read & Write attribute
        HTMLAnchorElement        ::accessKey, charset, coords, hreflang, rel,
                                   rev
        HTMLAppletElement        ::alt, code, object
        HTMLAreaElement          ::accessKey, alt, coords
        HTMLBaseFontElement      ::color, face
        HTMLBlockquoteElement    ::cite
        HTMLBodyElement          ::aLink, bgColor, link, vLink
        HTMLButtonElement        ::accessKey
        HTMLDocument             ::alinkColor, bgColor, fgColor, linkColor, vlinkColor
        HTMLElement              ::id, lang
        HTMLFontElement          ::color, face
        HTMLFormElement          ::enctype
        HTMLFrameElement         ::frameBorder, marginHeight, marginWidth
        HTMLHeadElement          ::profile
        HTMLHtmlElement          ::version
        HTMLIFrameElement        ::frameBorder, marginHeight, marginWidth
        HTMLImageElement         ::alt, border
        HTMLInputElement         ::accept, accessKey, alt
        HTMLIsIndexElement       ::prompt
        HTMLLabelElement         ::accessKey
        HTMLLegendElement        ::accessKey
        HTMLLinkElement          ::charset, hreflang, media, rel, rev
        HTMLMetaElement          ::content, scheme
        HTMLModElement           ::cite, dateTime
        HTMLObjectElement        ::border, code, codeType, standby
        HTMLOptGroupElement      ::label
        HTMLOptionElement        ::label
        HTMLQuoteElement         ::cite
        HTMLScriptElement        ::charset
        HTMLStyleElement         ::media
        HTMLTableCellElement     ::abbr, axis, bgColor, headers, scope
        HTMLTableElement         ::bgColor, border, cellPadding, cellSpacing, summary
        HTMLTableRowElement      ::bgColor
        HTMLTextAreaElement      ::accessKey
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
		/* document -> body */
		err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAG,
										 HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_body), HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_body), slim_nil, 0, &body);
		if (err != SLIM_E_OK)
			return slim_false;
		if (TDOMObj_IsNil(body)) 
			return slim_false;
		if (in_info == SLIM_TOKEN_DOM1A_fgColor) {
			/* body.text */
			DOMUtil_GetSetAttributeColor2(in_engine, body, SLIM_TOKEN_HTAT_text, out_val, in_get);
		} else if (in_info == SLIM_TOKEN_DOM1A_bgColor) {
			/* body.bgColor */
			DOMUtil_GetSetAttributeColor2(in_engine, body, SLIM_TOKEN_HTAT_bgcolor, out_val, in_get);
		} else if (in_info == SLIM_TOKEN_DOM1A_alinkColor || in_info == SLIM_TOKEN_DOM1A_linkColor || in_info == SLIM_TOKEN_DOM1A_vlinkColor) {
			/* document.{alink,link,vlink}Color = body.{aLink,link,vLink} */
			if (in_info == SLIM_TOKEN_DOM1A_alinkColor)
				attr_name = SLIM_T("alink");
			else if (in_info == SLIM_TOKEN_DOM1A_linkColor)
				attr_name = SLIM_T("link");
			else
				attr_name = SLIM_T("vlink");
			DOMUtil_GetSetAttributeStr(in_engine, body, attr_name, out_val, in_get, slim_false);
		} else {
			SLIM_ASSERT(slim_false);
		}
		return slim_true;
	}
	if (in_info == SLIM_TOKEN_DOM1A_bgColor) {
		DOMUtil_GetSetAttributeColor2(in_engine, in_obj, SLIM_TOKEN_HTAT_bgcolor, out_val, in_get);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_id) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_id, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_border) {
		if (TScriptEngine_CheckSupportESMP(in_engine)) {
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_border, out_val, in_get);
		} else {
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_border, out_val, in_get, slim_false);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_enctype) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_enctype, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_alt) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_alt, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_rel) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_rel, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_media) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_media, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_color) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_color, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_face) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_face, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_marginWidth) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_marginwidth, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_marginHeight) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_marginheight, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_frameBorder) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_frameborder, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_cellPadding) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_cellpadding, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_cellSpacing) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_cellspacing, out_val, in_get, slim_false);
		return slim_true;
	} else {
		if (!in_get) {
			if (in_info == SLIM_TOKEN_DOM1A_coords) {
				err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_coords->fBase, out_val);
				if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
					return slim_false;
			}
#ifdef SLIM_CONFIG_USE_HBBTV
                        /* FIX for HTMLAnchorElement.accessKey (#0218836) */
			else if (in_info == SLIM_TOKEN_DOM1A_accessKey) {
				err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_accesskey->fBase, out_val);
				if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
					return slim_false;
			}
#endif
		}
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false);
	}
    return slim_true;
}

slim_bool
DOM1_RWAttr_DOMString_attr_vl(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_attr_vl);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_DOMString_attr_vl"));
    /* 
        Read & Write attribute
        HTMLAnchorElement        ::shape
        HTMLAppletElement        ::align
        HTMLAreaElement          ::shape
        HTMLBRElement            ::clear
        HTMLDivElement           ::align
        HTMLElement              ::dir
        HTMLFormElement          ::method
        HTMLFrameElement         ::scrolling
        HTMLHRElement            ::align
        HTMLHeadingElement       ::align
        HTMLIFrameElement        ::align, scrolling
        HTMLImageElement         ::align
        HTMLInputElement         ::align
        HTMLLegendElement        ::align
        HTMLObjectElement        ::align
        HTMLParagraphElement     ::align
        HTMLParamElement         ::valueType
        HTMLTableCaptionElement  ::align
        HTMLTableCellElement     ::align, vAlign
        HTMLTableColElement      ::align, vAlign
        HTMLTableElement         ::align, frame, rules
        HTMLTableRowElement      ::align, vAlign
        HTMLTableSectionElement  ::align, vAlign
    */
	if (in_info == SLIM_TOKEN_DOM1A_method) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_method, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_shape) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_shape, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_align) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_align, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_dir) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_dir, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_clear) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_clear, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_scrolling) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_scrolling, out_val, in_get, slim_false);
		return slim_true;
	}
	DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_true
							   /* value list = symbol and capitalize */);
    return slim_true;
}

slim_bool
DOM1_RWAttr_DOMString_cnAttrCh(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_cnAttrCh);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_cnAttrCh"));
    /* 
        Read & Write attribute
        HTMLTableCellElement     ::ch
        HTMLTableColElement      ::ch
        HTMLTableRowElement      ::ch
        HTMLTableSectionElement  ::ch
    */

	DOMUtil_GetSetAttributeStr(in_engine, in_obj, SLIM_T("char"), out_val, in_get, slim_false);
    return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_cnAttrChOff(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_cnAttrChOff);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_cnAttrChOff"));
    /* 
        Read & Write attribute
        HTMLTableCellElement     ::chOff
        HTMLTableColElement      ::chOff
        HTMLTableRowElement      ::chOff
        HTMLTableSectionElement  ::chOff
    */

	DOMUtil_GetSetAttributeStr(in_engine, in_obj, SLIM_T("charoff"), out_val, in_get, slim_false);
    return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_cnAttrCharset(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_cnAttrCharset);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_cnAttrCharset"));
    /* 
        Read & Write attribute
        HTMLFormElement          ::acceptCharset
    */

	DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_accept_charset, out_val, in_get, slim_false);
    return slim_true;
}

slim_bool
DOM1_RWAttr_DOMString_cnAttrClass(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_cnAttrClass);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_cnAttrClass"));
    /* 
        Read & Write attribute
        HTMLElement              ::className
    */

	DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_class, out_val, in_get, slim_false);
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_cnAttrHttp(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_cnAttrHttp);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_cnAttrHttp"));
    /* 
        Read & Write attribute
        HTMLMetaElement          ::httpEquiv
    */

	DOMUtil_GetSetAttributeStr(in_engine, in_obj, SLIM_T("http-equiv"), out_val, in_get, slim_false);
    return slim_true;
}


slim_bool
DOM1_MixAttr_DOMString_int_data(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool readonly;

    SLIM_ENTER(DOM1_MixAttr_DOMString_int_data);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_MixAttr_DOMString_int_data"));
    /* 
        Read & Write attribute
        CharacterData            ::data(DOMString) (raises DOMException on setting) (raises DOMException on retrieval)
        HTMLObjectElement        ::data(DOMString_uri)
        ProcessingInstruction    ::data(DOMString) (raises DOMException on setting)
        Readonly attribute
        ImageData                ::data(int)
    */

	readonly = (in_objiftype == SLIM_DOM1_IF_ImageData);

	if (!out_val) {
		/* check writable or not */
		return !readonly;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_false;
		}
		/* Ugh!: N/A */
		/* ImageData is not yet implemented */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}

	if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_CharacterData, in_objiftype) ||
		(in_objiftype == SLIM_DOM1_IF_ProcessingInstruction)) {
		return DOM1_RWAttr_DOMString_nodeValue(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
	}
#if defined SLIM_CONFIG_CEA_2014_A_EXTENSION && defined SLIM_CONFIG_USE_HBBTV
	if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
		return DOMUtil_GetSetObjectDataAttr(in_engine, in_bind, in_obj, out_val, in_get);
	}
#else /* SLIM_CONFIG_CEA_2014_A_EXTENSION */	
	if (in_get) {
		if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
			return DOM1_RWAttr_DOMString_uri(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
		}
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	} else {
		if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
			return DOM1_RWAttr_DOMString_uri(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
		}
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */
	}
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
		
    /* Ugh!: N/A */
	/* Setting HTMLObjectElement's data is not yet supported */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM1_RWAttr_DOMString_defaultValue(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_defaultValue);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_defaultValue"));
    /* 
        Read & Write attribute
        HTMLInputElement         ::defaultValue(DOMString_cnAttrValue)
        HTMLTextAreaElement      ::defaultValue(DOMString)
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) {
		DOMUtil_GetSetInputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else {
		if (in_get) {
			DOMUtil_GetSetInputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
		} else {
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_value, out_val, in_get, slim_false);
		}
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_htmlFor(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_htmlFor);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_htmlFor"));
    /* 
        Read & Write attribute
        HTMLLabelElement         ::htmlFor(DOMString_cnAttrFor)
        HTMLScriptElement        ::htmlFor(DOMString)
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLLabelElement) {
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, SLIM_T("for"), out_val, in_get, slim_false);
	} else {
		/* HTMLScriptElement.htmlFor is reserved for future use */
		if (in_get) {
			TDOMValue_SetReservedForFutureUse(out_val, in_bind);
		} else {
			/* do nothing */
		}
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_loc(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;
	TURLString url;
	TString new_url;
	
    SLIM_ENTER(DOM1_RWAttr_DOMString_loc);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_loc"));
    /* 
        Read & Write attribute
        HTMLAnchorElement        ::hash, host, hostname, pathname, port,
                                   protocol, search
    */

	err = TScriptEngine_MakeAnchorHrefURL(in_engine, in_obj, &url);
	if (err != SLIM_E_OK)
		return slim_false;
	new_url = TScriptEngine_SetGetURL(in_engine, in_bind->fClass, TDOM1AttrInfo_GetItemName(in_info), url, slim_nil, out_val, in_get);
	if (url)
		TURLString_Delete(url);
	if (in_get) {
		/* do nothing */
		SLIM_ASSERT(new_url == slim_nil);
	} else {
		if (new_url) {
			err = DOMUtil_SetElementAttributeSS(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_href->fBase,
				TString_Lock(new_url), TString_Length(new_url));
			TString_Unlock(new_url);
			TString_Delete(new_url);
			if (err != SLIM_E_OK)
				return slim_false;
		}
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_long_attr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_long_attr);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_long_attr"));
    /* 
        Read & Write attribute
        HTMLFrameSetElement      ::cols(DOMString_attr)
        HTMLTextAreaElement      ::cols(long_attr)
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) {
		DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_cols, out_val, in_get);
	} else {
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false);
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_long_unsignedlong_attr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_long_unsignedlong_attr);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_DOMString_long_unsignedlong_attr"));
    /* 
        Read & Write attribute
        HTMLBaseFontElement      ::size(long_attr)
        HTMLFontElement          ::size(DOMString_attr)
        HTMLHRElement            ::size(DOMString_attr)
        HTMLInputElement         ::size(unsignedlong_attr)
        HTMLSelectElement        ::size(long_attr)
    */

	switch(in_objiftype) {
	case SLIM_DOM1_IF_HTMLBaseFontElement:
	case SLIM_DOM1_IF_HTMLInputElement:
	case SLIM_DOM1_IF_HTMLSelectElement:
		DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_size, out_val, in_get);
		break;
	default:
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_size, out_val, in_get, slim_false);
		break;
	}
    return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_long_value(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;

    SLIM_ENTER(DOM1_RWAttr_DOMString_long_value);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_long_value"));
    /* 
        Read & Write attribute
        Attr                     ::value(DOMString)
        HTMLButtonElement        ::value(DOMString_attr)
        HTMLInputElement         ::value(DOMString)
        HTMLLIElement            ::value(long_attr)
        HTMLOptionElement        ::value(DOMString_attr)
        HTMLParamElement         ::value(DOMString_attr)
        HTMLSelectElement        ::value(DOMString)
        HTMLTextAreaElement      ::value(DOMString)
    */

	if (in_objiftype == SLIM_DOM1_IF_Attr) {
		/* Attr::value */
		/* name of attribute */
		DOMUtil_GetSetAttributeStrAttrNode(in_engine, in_obj, out_val, in_get, slim_false);
		if (!in_get) {
			err = TScriptEngine_UpdateAttrNodeValue(in_engine, in_obj);
			if (err == SLIM_E_NOMEM)
				return slim_false;
		}
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLParamElement) {
		/* str value of attribute */
		/* no need to free str, just access it */
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLLIElement) {
		/* number value of attribute */
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeInt(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get);
	} else if ((in_objiftype == SLIM_DOM1_IF_HTMLInputElement) ||
			   (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) ||
			   (in_objiftype == SLIM_DOM1_IF_HTMLButtonElement) ||
			   (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement)) {
		DOMUtil_GetSetInputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) {
		DOMUtil_GetSetSelectValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else {
		/* Ugh!: Select N/A */
	    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_nodeValue(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_RWAttr_DOMString_nodeValue);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_nodeValue"));
    /* 
        Read & Write attribute
        Node                     ::nodeValue (raises DOMException on setting) (raises DOMException on retrieval)
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);

	if (in_get) {
		TDOMString str;
		/* retrieval, no size error */
		switch (DOMBind_GetNodeType(in_bind->fClass, in_objiftype)) {
		case SLIM_DOM_C_Node_ATTRIBUTE_NODE:
			/* value of attribute */
			DOMUtil_GetSetAttributeStrAttrNode(in_engine, in_obj, out_val, in_get, slim_false);
			return slim_true;
		case SLIM_DOM_C_Node_TEXT_NODE:
			/* content of the text node */
		case SLIM_DOM_C_Node_COMMENT_NODE:
			/* content of the comment */
		case SLIM_DOM_C_Node_CDATA_SECTION_NODE:
			/* content of the CDATA Section */
		{
			TNetDoc *netdoc;
			TPageOutline *outline;
			slim_pix tree_pix;
			TOutlineItem *item;
			slim_char *s;
			slim_int off, len;

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
				return slim_false;
			outline = TNetDoc_PageOutline(netdoc);
			item = TPageOutline_LocateItem(outline, tree_pix);
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
				item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
				item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
			off = item->uCharacterData.fOffset;
			len = item->uCharacterData.fLength;
			TPageOutline_UnlocateItem(outline, tree_pix);
			s = TPageOutline_LockContentString(outline, off);
			str = DOMString_NewSS(s, len);
			TPageOutline_UnlockContentString(outline);
			break;
		}
		case SLIM_DOM_C_Node_PROCESSING_INSTRUCTION_NODE:
		{
			/* entire content excluding the target */
			TNetDoc *netdoc;
			TPageOutline *outline;
			slim_pix tree_pix;
			TOutlineItem *item;
			slim_char *s;
			slim_int off, len;

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				return slim_false;
			}
			outline = TNetDoc_PageOutline(netdoc);
			item = TPageOutline_LocateItem(outline, tree_pix);
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_PI);
			off = item->uPI.fData.off;
			len = item->uPI.fData.len;
			TPageOutline_UnlocateItem(outline, tree_pix);
			s = TPageOutline_LockContentString(outline, off);
			str = DOMString_NewSS(s, len);
			TPageOutline_UnlockContentString(outline);
			break;
		}
		default:
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		if (str) {
			TDOMValue_SetNewDOMString(out_val, str);
			return slim_true;
		} else {
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	} else {
		switch (DOMBind_GetNodeType(in_bind->fClass, in_objiftype)) {
		case SLIM_DOM_C_Node_ATTRIBUTE_NODE:
		{
			slim_int err;
			/* value of attribute */
			DOMUtil_GetSetAttributeStrAttrNode(in_engine, in_obj, out_val, in_get, slim_false);
			err = TScriptEngine_UpdateAttrNodeValue(in_engine, in_obj);
			if (err == SLIM_E_NOMEM)
				return slim_false;
			return slim_true;
		}
		case SLIM_DOM_C_Node_TEXT_NODE:
			/* content of the text node */
		case SLIM_DOM_C_Node_COMMENT_NODE:
			/* content of the comment */
		case SLIM_DOM_C_Node_CDATA_SECTION_NODE:
			/* content of the CDATA Section */
		{
			slim_pix tree_pix;
			TNetDoc *netdoc;
			TDOMString new_val;
			slim_int err;
			TInvokerInfo invoker;

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
				return slim_false;
			new_val = TDOMValue_ToDOMString(out_val);
			if (!new_val) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
			err = TNetDoc_ModifyTextData(netdoc, tree_pix,
				TDOMString_Lock(new_val), TDOMString_Length(new_val), &invoker);
			TDOMString_Unlock(new_val);
			TDOMString_Delete(new_val);
			if (err != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			return slim_true;
		}
		case SLIM_DOM_C_Node_PROCESSING_INSTRUCTION_NODE:
		{
			/* data of Processing Instruction */
			slim_pix tree_pix;
			TNetDoc *netdoc;
			TDOMString new_val;
			slim_int err;

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				return slim_false;
			}
			new_val = TDOMValue_ToDOMString(out_val);
			if (!new_val) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			err = TNetDoc_ModifyPIData(netdoc, tree_pix, TDOMString_Lock(new_val), TDOMString_Length(new_val));
			TDOMString_Unlock(new_val);
			TDOMString_Delete(new_val);
			if (err != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			return slim_true;
		}
		}
	}

	/* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM1_RWAttr_DOMString_title(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_DOMString_title);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_title"));
    /* 
        Read & Write attribute
        HTMLDocument             ::title(DOMString)
        HTMLElement              ::title(DOMString_attr)
    */

	if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_HTMLElement, in_objiftype)) {
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false);
		return slim_true;
	} else {
		TScriptEngineClass *engine_class;
		TBrowserPane *pane;
		slim_int err;
		
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		err = DOMUtil_GetSetTitleStr(in_bind, in_engine, pane, out_val, in_get);
		return err == SLIM_E_OK;
	}
}


slim_bool
DOM1_RWAttr_DOMString_uri(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;
    SLIM_ENTER(DOM1_RWAttr_DOMString_uri);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_uri"));

    /*
        Read & Write attribute
        HTMLAppletElement        ::codeBase
        HTMLBodyElement          ::background
        HTMLFormElement          ::action
        HTMLFrameElement         ::longDesc, src
        HTMLIFrameElement        ::longDesc, src
        HTMLImageElement         ::longDesc, lowsrc, src, useMap
        HTMLInputElement         ::src, useMap
#ifdef SLIM_CONFIG_USE_HBBTV
        HTMLObjectElement        ::codeBase, useMap, data
#else
        HTMLObjectElement        ::codeBase, useMap
#endif
        HTMLScriptElement        ::src
    */
	if (in_info == SLIM_TOKEN_DOM1A_src) {
		if (in_objiftype == SLIM_DOM1_IF_HTMLScriptElement) {
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_src, out_val, in_get, slim_false);
			return slim_true;
		}
		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_src, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_background) {
		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_background, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_action) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_action, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_lowsrc) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_lowsrc, out_val, in_get, slim_false);
		return slim_true;
	} else {
		/* relative URI */
		/* Ugh!: useMap is not URI, but ID !!! */
		if (!in_get) {
			if (in_info == SLIM_TOKEN_DOM1A_useMap) {
				err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_usemap->fBase, out_val);
				if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
					return slim_false;
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
			} else if (in_info == SLIM_TOKEN_DOM1A_data) {
				err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_data->fBase, out_val);
				if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
					return slim_false;
#endif /* SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING */
			}
		}
		return (DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get, slim_false) != slim_nil);
	}
}


slim_bool
DOM1_RWAttr_HTMLElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TDOMObj obj;
	slim_int err;

    SLIM_ENTER(DOM1_RWAttr_HTMLElement);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_HTMLElement"));
    /* 
        Read & Write attribute
        HTMLDocument             ::body
    */

	if (in_get) {
		/* The element that contains the content for the document.
		   In documents with BODY contents, returns the BODY element.
		   In frameset documents, this returns the outermost FRAMESET element.  */
		err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAG,
			HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_body), HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_body), slim_nil, 0, &obj);
		if (err != SLIM_E_OK)
			return slim_false;
		if (!TDOMObj_IsNil(obj)) {
			TDOMValue_SetObj(out_val, TDOMBind_ScriptEngineClass(in_bind), obj);
			return slim_true;
		}
		/* Ugh!: N/A */
		/* search outermost FRAMESET element */
	    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		return slim_false;
	}
	
	/* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
	return slim_false;
}


slim_bool
DOM1_RWAttr_HTMLTableCaptionElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_HTMLTableCaptionElement);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_HTMLTableCaptionElement"));
    /* 
        Read & Write attribute
        HTMLTableElement         ::caption
    */

	if (in_get) {
		TDOMObj caption;
		slim_int err;
		err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAG,
			HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_caption), HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_caption), slim_nil, 0, &caption);
		if (err != SLIM_E_OK)
			return slim_false;
		/* In Document Object Model (DOM) Level 1 Specification			*/
		/*     caption of type HTMLTableCaptionElement					*/
		/*     Returns the table's CAPTION, or void if none exists.		*/
		/* But, IE6 and Mozilla1.0 return null if no caption exists.	*/
		/* From return values in other attributes, null is right...?	*/
		if (!TDOMObj_IsNil(caption)) {
			TDOMValue_SetObj(out_val, TDOMBind_ScriptEngineClass(in_bind), caption);
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;	
	}
	
	/* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
	return slim_false;
}


slim_bool
DOM1_RWAttr_HTMLTableSectionElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_char *name;
	TDOMObj obj;
	slim_int err, len;

    SLIM_ENTER(DOM1_RWAttr_HTMLTableSectionElement);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_HTMLTableSectionElement"));
    /* 
        Read & Write attribute
        HTMLTableElement         ::tFoot, tHead
    */

	if (in_get) {
		if (in_info == SLIM_TOKEN_DOM1A_tHead) {
			name = HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_thead);
			len = HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_thead);
		} else {
			name = HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_tfoot);
			len = HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_tfoot);
		}
		err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAG, name, len, slim_nil, 0, &obj);
		if (err != SLIM_E_OK)
			return slim_false;
		if (!TDOMObj_IsNil(obj)) {
			TDOMValue_SetObj(out_val, TDOMBind_ScriptEngineClass(in_bind), obj);
		} else {
			TDOMValue_SetNull(out_val);
		}
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_SimpleList(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_SimpleList);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_SimpleList"));
    /* 
        Read & Write attribute
        HTMLTableRowElement      ::cells(HTMLCollection)
    */

	if (in_get) {
		/* wild card (= matches any tag) */
		return CreateSimpleList(in_info->fAttrIFType, SLIM_DOM_READWRITE, slim_true);
	}
	
	/* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
	return slim_false;
}


slim_bool
DOM1_RWAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_RWAttr_SimpleObj);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_SimpleObj"));
    /* 
        Read & Write attribute
        HTMLDocument             ::location(Location)
        HTMLElement              ::style(CSS2Properties)
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (in_get) {
		if (in_info == SLIM_TOKEN_DOM1A_style) {
			return !TDOMObj_IsNil(DOMBind_CreateStyleObj(in_bind->fClass, in_engine, TDOMObj_GetWindowPix(engine_class, in_obj), in_obj,
				SLIM_DOM_READWRITE, SLIM_DOM2_IF_CSS2Properties, out_val));
		} else {
			TBrowserPane *pane;
			TDOMValue new_window;
			slim_bool result;
			if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
				return slim_false;
			}
			result = TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, &new_window, pane,
				slim_false /* not the first self window object */);
			if (result) {
				return DOM0_RWAttr_SimpleObj(in_engine, in_bind, TDOMValue_GetObj(&new_window), SLIM_DOM0_IF_Location, SLIM_TOKEN_DOM0A_location,
					out_val, in_get);
			} else {
				/* TScriptEngine_SetMemoryError() is set by TDOMBind_CreateWindowObj() */
			}
		}
	} else {
		if (in_info == SLIM_TOKEN_DOM1A_location) {
			return DOMUtil_SetLocation(in_engine, in_bind, in_obj, out_val);
		}
	}

    /* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM1_RWAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_boolean);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_boolean"));
    /* 
        Read & Write attribute
        HTMLInputElement         ::checked, defaultChecked
        HTMLOptionElement        ::defaultSelected
        HTMLOptionElement        ::selected
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLInputElement) {
		DOMUtil_GetSetInputChecked(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement) {
		DOMUtil_GetSetOptionSelected(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else {
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_boolean_disabled(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_boolean_disabled);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_boolean_disabled"));
    /* 
        Read & Write attribute
        HTMLButtonElement        ::disabled(boolean_exist)
        HTMLInputElement         ::disabled(boolean_exist)
        HTMLLinkElement          ::disabled(boolean)
        HTMLOptGroupElement      ::disabled(boolean_exist)
        HTMLOptionElement        ::disabled(boolean_exist)
        HTMLSelectElement        ::disabled(boolean_exist)
        HTMLStyleElement         ::disabled(boolean)
        HTMLTextAreaElement      ::disabled(boolean_exist)
    */

	DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_disabled, out_val, in_get);
	return slim_true;
}


slim_bool
DOM1_RWAttr_boolean_exist(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	THTMLAttrInfo *attr_info;

    SLIM_ENTER(DOM1_RWAttr_boolean_exist);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_boolean_exist"));
    /* 
        Read & Write attribute
        HTMLAreaElement          ::noHref
        HTMLDListElement         ::compact
        HTMLDirectoryElement     ::compact
        HTMLFrameElement         ::noResize
        HTMLHRElement            ::noShade
        HTMLImageElement         ::isMap
        HTMLInputElement         ::readOnly
        HTMLMenuElement          ::compact
        HTMLOListElement         ::compact
        HTMLObjectElement        ::declare
        HTMLScriptElement        ::defer
        HTMLSelectElement        ::multiple
        HTMLTableCellElement     ::noWrap
        HTMLTextAreaElement      ::readOnly
        HTMLUListElement         ::compact
    */

	switch(in_info->fBase.fID) {
	case SLIM_TKID_DOM1A_readOnly:
		attr_info = SLIM_TOKEN_HTAT_readonly;
		break;
	case SLIM_TKID_DOM1A_noShade:
		attr_info = SLIM_TOKEN_HTAT_noshade;
		break;
	case SLIM_TKID_DOM1A_noHref:
		attr_info = SLIM_TOKEN_HTAT_nohref;
		break;
	case SLIM_TKID_DOM1A_compact:
		attr_info = SLIM_TOKEN_HTAT_compact;
		break;
	case SLIM_TKID_DOM1A_noResize:
		attr_info = SLIM_TOKEN_HTAT_noresize;
		break;
	case SLIM_TKID_DOM1A_isMap:
		attr_info = SLIM_TOKEN_HTAT_ismap;
		break;
	case SLIM_TKID_DOM1A_declare:
		attr_info = SLIM_TOKEN_HTAT_declare;
		break;
	case SLIM_TKID_DOM1A_defer:
		attr_info = SLIM_TOKEN_HTAT_defer;
		break;
	case SLIM_TKID_DOM1A_multiple:
		attr_info = SLIM_TOKEN_HTAT_multiple;
		break;
	case SLIM_TKID_DOM1A_noWrap:
		attr_info = SLIM_TOKEN_HTAT_nowrap;
		break;
	default:
		SLIM_ASSERT(slim_false);
		attr_info = slim_nil;
		break;
	}
	if (attr_info) {
		DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, attr_info, out_val, in_get);
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_float(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
	slim_double value;
	TScriptEngineContext cnt;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_RWAttr_float);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_float"));
    /* 
        Read & Write attribute
        CanvasRenderingContext2D ::globalAlpha, lineWidth, miterLimit, shadowBlur, shadowOffsetX,
                                   shadowOffsetY
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	if (in_info == SLIM_TOKEN_DOM1A_shadowBlur ||
		in_info == SLIM_TOKEN_DOM1A_shadowOffsetX ||
		in_info == SLIM_TOKEN_DOM1A_shadowOffsetY) {
		/* not supported */
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		return slim_false;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err == SLIM_E_WOULDBLOCK) {
		return slim_true;
	} else if (err == SLIM_E_GENERIC) {
		if (in_get) {
			TDOMValue_SetNull(out_val);
		}
		return slim_false;
	}

	if (in_info == SLIM_TOKEN_DOM1A_globalAlpha) {
		if (in_get) {
			value = TWWWCanvas_GlobalAlpha(canvas);
			TDOMValue_SetDouble(out_val, value);
		} else if (TDOMValue_IsFinite(out_val)) {
			cnt = TScriptEngine_GetContext(in_engine);
			TDOMValue_ToNumber(out_val, cnt, out_val);
			value = TDOMValue_ToDouble(out_val);
			TWWWCanvas_SetGlobalAlpha(canvas, value);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_lineWidth) {
		if (in_get) {
			value = TWWWCanvas_LineWidth(canvas);
			TDOMValue_SetDouble(out_val, value);
		} else if (TDOMValue_IsFinite(out_val)) {
			cnt = TScriptEngine_GetContext(in_engine);
			TDOMValue_ToNumber(out_val, cnt, out_val);
			value = TDOMValue_ToDouble(out_val);
			TWWWCanvas_SetLineWidth(canvas, value);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_miterLimit) {
		if (in_get) {
			value = TWWWCanvas_MiterLimit(canvas);
			TDOMValue_SetDouble(out_val, value);
		} else if (TDOMValue_IsFinite(out_val)) {
			cnt = TScriptEngine_GetContext(in_engine);
			TDOMValue_ToNumber(out_val, cnt, out_val);
			value = TDOMValue_ToDouble(out_val);
			TWWWCanvas_SetMiterLimit(canvas, value);
		}
		return slim_true;
	}
#endif /* SLIM_CONFIG_USE_CANVAS */

	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
	return slim_false;
}


slim_bool
DOM1_RWAttr_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_long);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_long"));
    /* 
        Read & Write attribute
        HTMLOptionsCollection    ::selectedIndex
        HTMLSelectElement        ::selectedIndex
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLOptionsCollection) {
		/* options.selectedIndex */
		TDOMObj parent;
		TToken *token;

		TDOMObj_GetListNodeObj(TScriptEngine_Class(in_engine), in_obj, &parent, &token);
		SLIM_ASSERT(token == (TToken*)SLIM_TOKEN_DOM1A_options);
		/* parent is of type SLIM_DOM1_IF_HTMLSelectElement */
		DOMUtil_GetSetSelectValue(in_engine, parent, SLIM_DOM1_IF_HTMLSelectElement,
								&in_info->fBase, out_val, in_get);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) {
		/* HTMLSelectElement.selectedIndex */
		DOMUtil_GetSetSelectValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	}
    return slim_true;
}


slim_bool
DOM1_RWAttr_long_attr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_long_attr);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_long_attr"));
    /* 
        Read & Write attribute
        HTMLAnchorElement        ::tabIndex
        HTMLAppletElement        ::hspace, vspace
        HTMLAreaElement          ::tabIndex
        HTMLButtonElement        ::tabIndex
        HTMLImageElement         ::hspace, vspace
        HTMLInputElement         ::maxLength, tabIndex
        HTMLOListElement         ::start
        HTMLObjectElement        ::hspace, tabIndex, vspace
        HTMLSelectElement        ::tabIndex
        HTMLTableCellElement     ::colSpan, rowSpan
        HTMLTableColElement      ::span
        HTMLTextAreaElement      ::tabIndex
    */

	if (in_info == SLIM_TOKEN_DOM1A_maxLength) {
		if (in_get) {
			DOMUtil_GetInputMaxLength(in_engine, in_obj, out_val);
		} else {
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_maxlength, out_val, in_get);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_hspace) {
		DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_hspace, out_val, in_get);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_vspace) {
		DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_vspace, out_val, in_get);
		return slim_true;
	} else {
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeInt(in_engine, in_obj, TDOM1AttrInfo_GetItemName(in_info), out_val, in_get);
		return slim_true;
	}
}


slim_bool
DOM1_RWAttr_long_nth(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;
	TDOMObj result;

    SLIM_ENTER(DOM1_RWAttr_long_nth);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_long_nth"));
    /* 
        Read & Write attribute
        HTMLOptionElement        ::index
        HTMLTableCellElement     ::cellIndex
        HTMLTableRowElement      ::rowIndex, sectionRowIndex
    */

	if (in_get) {
		TDOMObj parent = TDOMObj_Nil, list;
		slim_int index;
		slim_char *search_name;
		slim_pix window_pix, tree_pix;
		TNetDoc *netdoc;
		TPageOutline *outline;
		TScriptEngineClass *engine_class;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
			return slim_false;
		outline = TNetDoc_PageOutline(netdoc);
		if (in_info == SLIM_TOKEN_DOM1A_index) {
			/* find option index in select */
			/* Ugh!: should traverse outline tree */
			TPageDepot *depot;
			slim_pix input_pix;

			err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK);
				TScriptEngine_WouldBlock(in_engine);
				return slim_true;
			}
			if (input_pix == slim_pix_nil) {
				index = -1;
			} else {
				index = TPageDepot_OptionIndex(depot, input_pix);
			}
			TDOMValue_SetInt(out_val, index);
			return slim_true;

		} else if (in_info == SLIM_TOKEN_DOM1A_rowIndex) {
			/* find tr index in table tag */
			/* first get option list and search self in the list */
			parent = DOMUtil_GetParentTaggedNode(in_bind->fClass, in_engine, in_obj, SLIM_TOKEN_HTEL_table, slim_nil);
			search_name = SLIM_TKNAM_HTEL_tr;

		} else if (in_info == SLIM_TOKEN_DOM1A_sectionRowIndex) {
			/* find tr index in parent tag (tbody, thead, tfoot) */
			/* first get option list and search self in the list */
			slim_pix parent_pix = TPageOutline_ParentItem(outline, tree_pix);
			if (parent_pix && (parent_pix != TPageOutline_Root(outline)))
				parent = DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, parent_pix,
												SLIM_DOM_READWRITE, -1, slim_nil);
			search_name = SLIM_TKNAM_HTEL_tr;
		} else {
			/* find td/th index in tr tag */
			/* first get td/th list and search self in the list */
			slim_pix parent_pix = TPageOutline_ParentItem(outline, tree_pix);
			if (parent_pix && (parent_pix != TPageOutline_Root(outline)))
				parent = DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, parent_pix,
												SLIM_DOM_READWRITE, -1, slim_nil);
			search_name = slim_nil; /* wildcard matches any element */
		}
		
		if (!TDOMObj_IsNil(parent)) {
			list = DOMBind_CreateSimpleList(in_bind->fClass, in_engine, parent, &in_info->fBase, search_name,
											 SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLCollection, slim_nil);
			if (!TDOMObj_IsNil(list)) {
				err = DOMUtil_SearchNodeList(in_engine, list, SLIM_DOM_SEARCH_MODE_OBJ,
												&index, (slim_char*)in_obj, &result);
				if (err != SLIM_E_OK)
					return slim_false;
				if (TDOMObj_IsEqual(in_obj, result)) {
					TDOMValue_SetInt(out_val, index);
					return slim_true;
				}
			}
		}
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	}
	
	/* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM1_RWAttr_long_offset(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
 	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TPageEditor *editor;
	TRect r;
	slim_pix element_pix, view_elem_pix;
	slim_int err, val;
	slim_bool ok;
	
	SLIM_ENTER(DOM1_RWAttr_long_offset);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_long_offset"));
    /* 
        Read & Write attribute
        HTMLElement              ::scrollLeft, scrollTop
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane))
		return slim_false;
	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if ((editor == slim_nil) && (element_pix != slim_pix_nil)) {
		return slim_false;
	}
	if (editor != slim_nil && in_objiftype == SLIM_DOM1_IF_HTMLHtmlElement)
		element_pix = editor->fElementRoot;
	if (in_get) {
		TDOMValue_SetInt(out_val, 0);
		if (element_pix == slim_pix_nil || TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_NONE)
			return slim_true;
		if (!TPageEditor_ElementCheckFormatDone(editor, element_pix)) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		err = TPageEditor_ElementRect(editor, element_pix,
			SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY|SLIM_EDITOR_ELEMRECT_FLAG_SCROLL, &r);
		if (err == SLIM_E_WOULDBLOCK) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		if (in_info == SLIM_TOKEN_DOM1A_scrollLeft) {
			TDOMValue_SetInt(out_val, r.fX);
		} else {
			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_scrollTop);
			TDOMValue_SetInt(out_val, r.fY);
		}
	} else {
		if (element_pix == slim_pix_nil || TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_NONE)
			return slim_true;
		if (!TPageEditor_ElementCheckFormatDone(editor, element_pix)) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		if (TBrowserPane_CurrentDocTypeMode(editor->fPane) == SLIM_PREF_DOCTYPEMODE_QUIRKS) {
			view_elem_pix = TPageEditor_ParentItem(editor, element_pix);
		} else {
			view_elem_pix = element_pix;
		}
		val = TDOMValue_ToInt32(out_val, TScriptEngine_GetContext(in_engine));
		if (view_elem_pix == editor->fElementRoot) {
			if (in_info == SLIM_TOKEN_DOM1A_scrollLeft) {
				ok = TScriptEngine_Scroll(in_engine, in_obj, val, editor->fPageLayout->fDisplayTop, slim_true /* To */);
			} else {
				SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_scrollTop);
				ok = TScriptEngine_Scroll(in_engine, in_obj, editor->fPageLayout->fDisplayLeft, val, slim_true /* To */);
			}
			if (!ok)
				return slim_false;
		} else {
			TPageEditor_ScrollElement(editor, element_pix, val, (in_info == SLIM_TOKEN_DOM1A_scrollLeft));
		}
	}

	return slim_true;
}

struct TDOM1EventBindEntry_ {
	slim_int fPageEventType;
	slim_int fTokenID;
};
typedef struct TDOM1EventBindEntry_ TDOM1EventBindEntry;

SLIM_PRIVATE SLIM_ROM TDOM1EventBindEntry cSlim_DOM1_EventBindTable[] = 
{
	{SLIM_PAGEEVENT_TYPEID_BLUR, SLIM_TKID_DOM1A_onblur},
	{SLIM_PAGEEVENT_TYPEID_CHANGE, SLIM_TKID_DOM1A_onchange},
	{SLIM_PAGEEVENT_TYPEID_CLICK, SLIM_TKID_DOM1A_onclick},
	{SLIM_PAGEEVENT_TYPEID_CONTEXTMENU, SLIM_TKID_DOM1A_oncontextmenu},
	{SLIM_PAGEEVENT_TYPEID_DBLCLICK, SLIM_TKID_DOM1A_ondblclick},
	{SLIM_PAGEEVENT_TYPEID_FOCUS, SLIM_TKID_DOM1A_onfocus},
	{SLIM_PAGEEVENT_TYPEID_KEYDOWN, SLIM_TKID_DOM1A_onkeydown},
	{SLIM_PAGEEVENT_TYPEID_KEYPRESS, SLIM_TKID_DOM1A_onkeypress},
	{SLIM_PAGEEVENT_TYPEID_KEYUP, SLIM_TKID_DOM1A_onkeyup},
	{SLIM_PAGEEVENT_TYPEID_LOAD, SLIM_TKID_DOM1A_onload},
	{SLIM_PAGEEVENT_TYPEID_MOUSEDOWN, SLIM_TKID_DOM1A_onmousedown},
	{SLIM_PAGEEVENT_TYPEID_MOUSEMOVE, SLIM_TKID_DOM1A_onmousemove},
	{SLIM_PAGEEVENT_TYPEID_MOUSEOUT, SLIM_TKID_DOM1A_onmouseout},
	{SLIM_PAGEEVENT_TYPEID_MOUSEOVER, SLIM_TKID_DOM1A_onmouseover},
	{SLIM_PAGEEVENT_TYPEID_MOUSEUP, SLIM_TKID_DOM1A_onmouseup},
	{SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL, SLIM_TKID_DOM1A_onmousewheel},
	{SLIM_PAGEEVENT_TYPEID_RESET, SLIM_TKID_DOM1A_onreset},
	{SLIM_PAGEEVENT_TYPEID_SELECT, SLIM_TKID_DOM1A_onselect},
	{SLIM_PAGEEVENT_TYPEID_SUBMIT, SLIM_TKID_DOM1A_onsubmit},
	{SLIM_PAGEEVENT_TYPEID_UNLOAD, SLIM_TKID_DOM1A_onunload}
#ifdef SLIM_CONFIG_USE_HBBTV
         ,
	{SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, SLIM_TKID_DOM1A_onStreamEvent},
	{SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE, SLIM_TKID_DOM1A_onFullScreenChange},
	{SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR, SLIM_TKID_DOM1A_onChannelChangeError},
	{SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE, SLIM_TKID_DOM1A_onPlayStateChange},
	{SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED, SLIM_TKID_DOM1A_onChannelChangeSucceeded},
	{SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY, SLIM_TKID_DOM1A_onLowMemory},
	{SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED, SLIM_TKID_DOM1A_onApplicationLoaded},
	{SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED, SLIM_TKID_DOM1A_onApplicationUnloaded},
	{SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE, SLIM_TKID_DOM1A_onDownloadStateChange},
	{SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED, SLIM_TKID_DOM1A_onPlaySpeedChanged},
	{SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED, SLIM_TKID_DOM1A_onPlayPositionChanged},
	{SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT, SLIM_TKID_DOM1A_onRecordingEvent},
	{SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED, SLIM_TKID_DOM1A_onProgrammesChanged},
	{SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE, SLIM_TKID_DOM1A_onParentalRatingChange},
	{SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR, SLIM_TKID_DOM1A_onParentalRatingError}
		 /*,
	{SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT, SLIM_TKID_DOM1A_onDRMMessageResult},
	{SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE, SLIM_TKID_DOM1A_onDRMMessageResult},
	{SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED, SLIM_TKID_DOM1A_onDRMMessageResult}*/
#endif
};

static slim_int 
TDOM1AttrInfo_PageEventType(TDOM1AttrInfo *in_info)
{
	slim_int i;

	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM1_EventBindTable); i++) {
		if (DOM1AttrInfo_GetItem(cSlim_DOM1_EventBindTable[i].fTokenID) == in_info)
			return cSlim_DOM1_EventBindTable[i].fPageEventType;
	}
	return -1;
}

slim_bool
DOM1_RWAttr_DOMFunction_script(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int event_type;

    SLIM_ENTER(DOM1_RWAttr_SimpleObj_script);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_SimpleObj_script"));
    /* 
        Read & Write attribute
        HTMLAnchorElement        ::onblur, onfocus
        HTMLAreaElement          ::onblur, onfocus
        HTMLBodyElement          ::onload, onunload
        HTMLButtonElement        ::onblur, onfocus
        HTMLDocument             ::onclick, oncontextmenu, ondblclick, onkeydown, onkeypress,
                                   onkeyup, onmousedown, onmousemove, onmouseout, onmouseover,
                                   onmouseup, onmousewheel
        HTMLElement              ::onclick, oncontextmenu, ondblclick, onkeydown, onkeypress,
                                   onkeyup, onmousedown, onmousemove, onmouseout, onmouseover,
                                   onmouseup, onmousewheel
        // All elements but APPLET,BASE,BASEFONT,BDO,BR,FONT,FRAME,FRAMESET,
        //   HEAD,HTML,IFRAME,ISINDEX,META,PARAM,SCRIPT,STYLE,TITLE
        HTMLFormElement          ::onreset, onsubmit
        HTMLFrameSetElement      ::onload, onunload
        HTMLIFrameElement        ::onload
        HTMLImageElement         ::onload
        HTMLInputElement         ::onblur, onchange, onfocus, onselect
        HTMLLabelElement         ::onblur, onfocus
        HTMLSelectElement        ::onblur, onchange, onfocus
        HTMLTextAreaElement      ::onblur, onchange, onfocus, onselect
    */

	switch (in_objiftype) {
	case SLIM_DOM1_IF_HTMLAppletElement:
	case SLIM_DOM1_IF_HTMLBaseElement:
	case SLIM_DOM1_IF_HTMLBaseFontElement:
	/* case SLIM_DOM1_IF_HTMLBdoElement: Ugh!: no way to check BDO or not */
	case SLIM_DOM1_IF_HTMLBRElement:
	case SLIM_DOM1_IF_HTMLFontElement:
	case SLIM_DOM1_IF_HTMLFrameElement:
	case SLIM_DOM1_IF_HTMLFrameSetElement:
	case SLIM_DOM1_IF_HTMLHeadElement:
	case SLIM_DOM1_IF_HTMLHtmlElement:
	case SLIM_DOM1_IF_HTMLIsIndexElement:
	case SLIM_DOM1_IF_HTMLMetaElement:
	case SLIM_DOM1_IF_HTMLParamElement:
	case SLIM_DOM1_IF_HTMLScriptElement:
	case SLIM_DOM1_IF_HTMLStyleElement:
	case SLIM_DOM1_IF_HTMLTitleElement:
		return slim_false;
	case SLIM_DOM1_IF_HTMLIFrameElement:
		if (in_info == SLIM_TOKEN_DOM1A_onload)
			break;
		return slim_false;
	}
	event_type = TDOM1AttrInfo_PageEventType(in_info);
	return DOMUtil_GetSetEventListener(in_engine, in_obj, in_objiftype, event_type, out_val, in_get);
}

slim_bool
DOM1_ROAttr_DOMString_attr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMString dom_str;
	slim_char time_s[40];
	slim_int time_len;
	slim_time spec_time;
	slim_date spec_date;
	slim_bool found;
	
	SLIM_ENTER(DOM1_ROAttr_DOMString_attr);
	SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_DOMString_attr"));
	/* 
	   Readonly attribute
	   HTMLDocument             ::lastModified
	*/
	SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (TDOMObj_GetPane(engine_class, in_obj, &pane) && pane->fContent) {
		slim_offlen valol;
		found = TContent_FindHTTPHeaderByID(pane->fContent, SLIM_TKID_HPHDR_Last_Modified_, &valol); 
		if (found) {
			TString header;
			header = TContent_HTTPHeader(pane->fContent);
			dom_str = DOMString_NewSS(TString_Lock(header) + valol.off, valol.len);
			TString_Unlock(header);
		} else {
			TContent_Time(pane->fContent, &spec_time);
			/* assume invalid time as January 1, 1970 */
			slim_time_regiondate(&spec_time, &spec_date);
			time_len = slim_time_format(time_s, 40, SLIM_T("%A, %B %d, %Y %H:%M:%S"), &spec_date);
			dom_str = DOMString_NewSS(time_s, time_len);
		}
		if (dom_str) {
			TDOMValue_SetNewDOMString(out_val, dom_str);
			return slim_true;
		}
		TScriptEngine_SetMemoryError(in_engine);
	}
	return slim_false;
}
