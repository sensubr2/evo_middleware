/*
	loom_dom1_attr.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/www/npglue.h>
#include <slim/www/miglue.h>
#include <slim/mediaplayer/mp_peer.h>
#endif /* !SLIM_CONFIG_USE_MEDIA */

#if (defined SLIM_CONFIG_USE_HBBTV) || (defined SLIM_CONFIG_USE_MEDIA)
extern slim_int TDOMExt_GetInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID** out_instanceID);
#endif

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
#include <slim/private/www/loom_vocab_domglueid.h>

#include "../dom/slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV
/* prevent a flood of DOM debug messages - enable if needed */
#ifdef SLIM_DP
#undef SLIM_DP
#endif
#define SLIM_DP(arg) ((void)0)
extern void DOMBind_Ext_UpgradeHTMLObjectToHbbTVPlugin(TScriptEngine in_engine, TScriptEngineClass *engine_class, TDOMObj child_obj, TNetDoc *child_netdoc, slim_pix child_start_pix);
#endif

#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
slim_int SetSrcFromSourceElement(TScriptEngine in_engine, TDOMObj in_obj, slim_char* in_url);
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */

extern SLIM_ROM TDOMExtClassEntry** cDOMExtClasses;
slim_bool OIPFApplicationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFApplicationManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFAVControlPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFAVControlPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v);
slim_bool OIPFCapabilitiesPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFConfigurationPluginPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDownloadManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDownloadTriggerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDRMAgentPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFParentalControlManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFVideoBroadcastPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFVideoBroadcastPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);

#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
extern slim_int
MP_GetInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID** out_instanceID);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */

#define TDOM1AttrInfo_GetItemName(self)	(DOM1AttrInfo_GetItemName((self)->fBase.fID))
#define TDOM1AttrInfo_GetAsciiItemName(self)	(DOM1AttrInfo_GetAsciiItemName((self)->fBase.fID))
static TDOMString TScriptEngine_MakeTagNameString(TScriptEngine in_engine, TDOMObj in_obj, slim_bool in_prefix);

static TDOMMethodInfo*
DOM1MethodInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc, sii_uc_split_ss *out_name)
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
			SII_UC_SPLIT_SS_SET(*out_name, DOM1MethodInfo_GetItemName(info->fBase.fID),
				DOM1MethodInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMMethodInfo *)info;
}

static TDOMAttrInfo*
DOM1AttrInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl, sii_uc_split_ss *out_name)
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
		if (out_vtbl) {
			*out_vtbl = slim_nil;
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM1AttrInfo_GetItemName(info->fBase.fID),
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
	TDOMMethodInfo *method_info = (TDOMMethodInfo*)(in_opaque);
	engine_class = TScriptEngine_Class(self);

	SLIM_ASSERT(TDOMObj_IsDOMObj(engine_class, in_obj));
#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		slim_int iftype, module;
		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		module = DOMIF_GetModuleNum(iftype);
		SLIM_ASSERT(module == 1);
	}
#endif
	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSOPSecurityException(self);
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
	self->fHasInterfaceObject = TDOMModuleEntry_HasDOM1InterfaceObject;
	self->fInfo = (TDOMIFInfo *)gSlim_DOM1IFInfo;
	self->fItemSize = sizeof(gSlim_DOM1IFInfo[0]);

	TDOMModuleEntry_SetDOM1IFNameTable(self);
	TDOMModuleEntry_SetDOM1MethodProcTable(self);
	TDOMModuleEntry_SetDOM1AttrProcTable(self);
    TDOMModuleEntry_SetDOM1ClassTable(self);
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
		return slim_true;
	}
	
	if (readonly) {
		if (!in_get) {
			/* readonly and put */
			return slim_true;
		} else {
			return CreateSimpleListWithToken(SLIM_DOM1_IF_HTMLCollection, SLIM_TKNAM_HTEL_tr, SLIM_DOM_READWRITE, slim_true);
		}
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLFrameSetElement) {
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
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
			HTMLOutputElement(DOMString_attr),
			HTMLParamElement(DOMString_attr),
			HTMLSelectElement(DOMString_attr),
			HTMLTextAreaElement(DOMString_attr)
    */

	readonly = ((in_objiftype == SLIM_DOM1_IF_Attr) ||
				(in_objiftype == SLIM_DOM1_IF_DocumentType));

	if (!out_val) {
		/* check readonly or not */
		return slim_true;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put */
			return slim_true;
		}
		if (in_objiftype == SLIM_DOM1_IF_Attr) {
			name = DOMUtil_MakeAttributeNameAttrNode(in_engine, in_obj);
			if (name) {
				if (!TDOMValue_SetNewDOMString(in_engine, out_val, name)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_false;
				}
			}
			return slim_true;
		}
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		TDOMValue_SetNull(out_val);
		return slim_true;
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
		return slim_true;
	}
	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_true;
		}
		/* Processing Instruction's target is the same as nodeName */
		return DOM1_ROAttr_DOMString_nodeName(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
	}

	DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_target, out_val, in_get, slim_false);
	return slim_true;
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
		slim_char *s, *ts;
		slim_int err, len, flag, tlen;
		TNetDoc *netdoc;
		TPageOutline *outline;
		TDOMString dom_str;
		TString str;
		TInvokerInfo invoker;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
		outline = TNetDoc_PageOutline(netdoc);

		if (in_get) {
			if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}
			flag = SLIM_OUTLINE_SERIALIZE_TEXTONLY | SLIM_OUTLINE_SERIALIZE_TEXTASIS | SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER;
			err = TPageOutline_MakeSerializedHTMLString(outline, tree_pix, slim_pix_nil, flag, &str);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				TDOMValue_SetUndefined(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			ts = TString_Lock(str);
			tlen = TString_Length(str);
			if (tlen > 0) {
				if(slim_iswhite(ts[tlen - 1]) != slim_false) {
					ts[tlen - 1] = SLIM_C('\0');
				}
			}
			TString_Unlock(str);
			dom_str = DOMString_NewTS(str);
			TString_Delete(str);
			if (!dom_str) {
				TDOMValue_SetUndefined(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, dom_str)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
		} else {
			dom_str = TDOMValue_ToDOMString(in_engine, out_val);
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
		TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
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
	} else {
		if (in_get) {
			return DOMUtil_GetChildTextNodeText(in_engine, in_obj, out_val);
		}
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		/*
		 * Setting text to non-rewritable attributes should ends silently.
		 */
		return slim_true;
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
		return slim_true;
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) {
		if (!in_get) {
			/* readonly and put, putting ends with no side effect and no error */
			return slim_true;
		} else {
			return TScriptEngine_SetNewDOMStringSS(in_engine, out_val, SLIM_T("textarea"), 8);
		}
	} else if (support) {
		if (!in_get) {
			if (readonly) {
				/* readonly and put, putting ends with no side effect and no error */
				return slim_true;
			}
			err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_type->fBase, out_val);
			return (err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		} else {
			slim_char *name;
			TPageInput_Common *input;
			slim_int name_len;
			TNetDoc *netdoc;
			slim_pix tree_pix;
			slim_offlen offlen;
			slim_bool ok;

			err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
			if (err != SLIM_E_OK) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}

			if (input_pix != slim_pix_nil) {
				input = TPageDepot_LocateItem(depot, input_pix);
				type = input->fControlType;
				flag = input->fControlFlag;
				TPageDepot_UnlocateItem(depot, input_pix);
			} else {
				if (in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) {
					type = SLIM_PAGEINPUT_SELECT;
				} else if (in_objiftype == SLIM_DOM1_IF_HTMLButtonElement) {
					type = SLIM_PAGEINPUT_SUBMIT;
				} else {
					/* input.  check attribute */
					if (TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
						ok = TPageOutline_FindHTMLElementAttributeByTKID(&netdoc->fPageOutline, tree_pix, 
															SLIM_TKID_HTAT_type, &offlen.off, &offlen.len);
						if (ok) {
							name = TPageOutline_LockContentString(&netdoc->fPageOutline, offlen.off);
							name_len = offlen.len;
							ok = TScriptEngine_SetNewDOMStringSS(in_engine, out_val, name, name_len);
							TPageOutline_UnlockContentString(&netdoc->fPageOutline);
							return ok;
						}
					}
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
			case SLIM_PAGEINPUT_NUMBER:
				name = SLIM_T("number");
				name_len = 6;
				break;
			case SLIM_PAGEINPUT_DATETIME:
				name = SLIM_T("datetime");
				name_len = 8;
				break;
			case SLIM_PAGEINPUT_DATE:
				name = SLIM_T("date");
				name_len = 4;
				break;
			case SLIM_PAGEINPUT_MONTH:
				name = SLIM_T("month");
				name_len = 5;
				break;
			case SLIM_PAGEINPUT_WEEK:
				name = SLIM_T("week");
				name_len = 4;
				break;
			case SLIM_PAGEINPUT_TIME:
				name = SLIM_T("time");
				name_len = 4;
				break;
			case SLIM_PAGEINPUT_DATETIME_LOCAL:
				name = SLIM_T("datetime-local");
				name_len = 14;
				break;
			default:
				name = SLIM_T("");
				name_len = 0;
				break;
			}
			return TScriptEngine_SetNewDOMStringSS(in_engine, out_val, name, name_len);
		}
	} else if ((in_objiftype == SLIM_DOM1_IF_HTMLLinkElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLStyleElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLUListElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLOListElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLLIElement) )
	{
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, out_val, in_get, slim_false);
	}
#ifdef SLIM_CONFIG_USE_HBBTV
	else if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement)
	{
#ifndef STB_PATCHES_247
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, out_val, in_get, slim_false);
#else 
		if (in_get) {
			/* handle get operations in traditional way */
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, out_val, in_get, slim_false);
		}
		else {
			slim_pix		this_tree_pix;
			slim_pix		parent_tree_pix;
			TNetDoc			*this_netdoc;
			TPageOutline	*outline;
			TInvokerInfo	invoker;
			slim_handle		handleJSData;
			slim_int		type_id;
			slim_int		err;

			/* get required pix's to remove/append object from/to DOM tree */
			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &this_netdoc, &this_tree_pix)) {
				return slim_true;
			}

			outline = TNetDoc_PageOutline(this_netdoc);
			parent_tree_pix = TPageOutline_ParentItem(outline, this_tree_pix);

			type_id = TPageOutline_ItemTypeID(outline, parent_tree_pix);
			if ( SLIM_OUTLINE_TYPEID_ROOT == type_id ) {				
				/* parent of in_obj is root */
				/* this means in_obj has not been appended to DOM tree yet */
				DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, out_val, in_get, slim_false);					
				return slim_true;
			}

			/* remove node from DOM tree */
			err = TNetDoc_RemoveChildNode(this_netdoc, parent_tree_pix, this_tree_pix, this_tree_pix, slim_nil);
			if ( err != SLIM_E_OK ) {
				return slim_false;
			}

			/* set the type */
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, out_val, in_get, slim_false);

			/* append back to DOM tree, do not forget Hbbtv Upgrade of object */
			DOMBind_Ext_UpgradeHTMLObjectToHbbTVPlugin(in_engine, engine_class, in_obj, this_netdoc, this_tree_pix);
			err = TNetDoc_AppendChildNode(this_netdoc, parent_tree_pix, this_tree_pix, this_tree_pix, &invoker);
			if ( err != SLIM_E_OK ) {
				return slim_false;
			}

			handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (handleJSData) {
				THbbTvGenericObjectValue * pluginJSData = (THbbTvGenericObjectValue*)slim_handle_lock(handleJSData);
				if (pluginJSData) {
					pluginJSData->fIsAppendedToDOM = slim_true;
				}
				slim_handle_unlock(handleJSData);
			}
		}
#endif /* STB_PATCHES_247 */
		return slim_true;
	}
#ifdef STB_PATCHES_247
	else if (!in_get) {
		switch(in_objiftype) {
			case SLIM_DOM1_IF_ApplicationManager:
			case SLIM_DOM1_IF_ConfigurationPlugin:
			case SLIM_DOM1_IF_Capabilities:
			case SLIM_DOM1_IF_DownloadTrigger:
			case SLIM_DOM1_IF_DownloadManager:
			case SLIM_DOM1_IF_DrmAgent:
			case SLIM_DOM1_IF_ParentalControlManager:
			case SLIM_DOM1_IF_AVControl:
			case SLIM_DOM1_IF_VideoBroadcast:
				/* don't overwrite type of plugin once it has been set */
				return slim_true;
				break;

			default:
				break;
		}
	}
#endif /* STB_PATCHES_247 */
#endif /* SLIM_CONFIG_USE_HBBTV */
	DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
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
			TScriptEngine_SetGetURL(in_engine, in_bind->fClass, TDOM1AttrInfo_GetAsciiItemName(in_info),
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
        HTMLMediaElement         ::currentSrc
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
		if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
			SLIM_ASSERT(0); /* ugh!; */
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_namespaceURI) {
		TNetDoc *netdoc;
		slim_pix tree_pix;
		TFixedString uri;

		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Element, in_objiftype)) {
			TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
			TPageOutline_ElementURIAndPrefix(TNetDoc_PageOutline(netdoc), tree_pix, &uri, slim_nil);
		} else if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
			TDOMObj_GetAttrNameValue(engine_class, in_obj, slim_nil, &uri, slim_nil, slim_nil, slim_nil);
		} else {
			uri = slim_nil;
		}
		if (uri) {
			str = DOMString_NewFS(uri);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_true;
			}
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				SLIM_ASSERT(0); /* ugh!; */
				TDOMValue_SetNull(out_val);
				return slim_true;
			}
		} else {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_localName) {
		if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Element, in_objiftype)) {
			str = TScriptEngine_MakeTagNameString(in_engine, in_obj, slim_false);
			if (str) {
				if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
					SLIM_ASSERT(0); /* ugh!; */
					TDOMValue_SetNull(out_val);
				}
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
				if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
					SLIM_ASSERT(0); /* ugh!; */
					TDOMValue_SetNull(out_val);
				}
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
		if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
			SLIM_ASSERT(0); /* ugh!; */
		}
		return slim_true;
#ifdef SLIM_CONFIG_USE_MEDIA
	} else if (in_info == SLIM_TOKEN_DOM1A_currentSrc) {

		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		TDOMString value_domstring;
		MPString value_string;
		
		SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_HTMLVideoElement || in_objiftype == SLIM_DOM1_IF_HTMLAudioElement);

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TDOMValue_SetNull(out_val);
			return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}

		mp_err = MP_GetCurrentSrcPeer(instanceId, &value_string);
		switch (mp_err) {
		case MP_E_OK:
			if (value_string == slim_nil) {
				/* # TDOMValue_SetUndefined(&domvalue); */
				TDOMValue_SetNull(out_val);
				return slim_true;
			} else {
				value_domstring = DOMString_NewTS(((TString) value_string));
				TString_Delete(value_string); /* FROM PEER */
			}
			
			if (!value_domstring) {
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
			
			TDOMValue_SetNewDOMString(in_engine, out_val, value_domstring);
			/* ? del value_domstring ? */
			return slim_true;
			break;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		} /* end of switch */
#endif /* SLIM_CONFIG_USE_MEDIA */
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
	slim_int flag;

	ds = DOMString_NewSS(slim_nil, 0);
	if (!ds) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_nil;
	}
	TJSString_StartFormat(ds, &cookie);

	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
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
	SLIM_ASSERT(TOutlineItem_IsElement(item));
	flag = ((TOutlineItem_Element *)item)->fFlag;
	TPageOutline_UnlockItem(outline, tree_pix);
	TDOMString_EndFormat(ds, &cookie);

	if (!MIMEInfo_IDIsXML(&netdoc->fClass->fBrowser->fMIMEInfoClass, TContent_ContentType(netdoc->fContent))) {
		/* convert to upper-case, because The HTML DOM returns the tagName of an HTML element
		in the canonical uppercase form, regardless of the case in the source HTML document. */
		if (!(flag & SLIM_OUTLINEITEM_BY_CREATELEMENTNS)) {
			ss.s = TDOMString_Locate(ds);
			ss.len = TDOMString_Length(ds);
			slim_format_ss_upper(ss.s, ss.s, ss.len);
			TDOMString_Unlocate(ds);
		}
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
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, nodename)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
		}
		return slim_true;
	case SLIM_DOM_C_Node_ATTRIBUTE_NODE:
		/* name of attribute */
		nodename = DOMUtil_MakeAttributeNameAttrNode(in_engine, in_obj);
		if (nodename) {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, nodename)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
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
			TDOMValue_SetNull(out_val);
			return slim_true;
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
			TDOMValue_SetNull(out_val);
			return slim_false;
		} else {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, nodename)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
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
		return TScriptEngine_SetNewDOMStringSS(in_engine, out_val, name, len);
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
		if (!TDOMValue_SetNewDOMString(in_engine, out_val, tagname)) {
			SLIM_ASSERT(0); /* ugh!; */
		}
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
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		if (TDOMObj_GetPane(engine_class, in_obj, &pane) && TBrowserPane_IsSessionHistory(pane)) {
			url = TBrowserPane_CurrentSessionHistoryURL(pane);
		} else {
			url = TDOMObj_GetURL(engine_class, in_obj);
			fragment = TDOMObj_GetFragment(engine_class, in_obj);
		}
#else /* SLIM_CONFIG_USE_SESSIONHISTORY */
		url = TDOMObj_GetURL(engine_class, in_obj);
		fragment = TDOMObj_GetFragment(engine_class, in_obj);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	} else if (in_info == SLIM_TOKEN_DOM1A_referrer) {
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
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
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, result)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
			return slim_true;
		} else {
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	} else {
		SLIM_ASSERT(new_url == slim_nil);
		if (!TDOMValue_SetDOMString(in_engine, out_val, in_bind->fEmptyDOMString)) {
			SLIM_ASSERT(0); /* ugh!; */
			return slim_false;
		}
		return slim_true;
	}
}


slim_bool
DOM1_ROAttr_Document(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class;
	slim_int err;
	slim_pix tree_pix, window_pix, root_pix;
	TPageOutline *outline;
	TDOMValue value;
	TDOMObj content_window_obj;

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
#ifdef SLIM_CONFIG_USE_HBBTV
    if (in_objiftype == SLIM_DOM1_IF_Capabilities && 
        in_info == SLIM_TOKEN_DOM1A_xmlCapabilities) {
        if (slim_true != OIPFCapabilitiesPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val)) {
            TDOMValue_SetNull(out_val);
        }
        return slim_true;   
    }
#endif
	if (in_info == SLIM_TOKEN_DOM1A_contentDocument) {
		if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
			/* Ugh!: HTMLObjectElement::contentDocument is not implemented yet. */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		err = DOMUtil_GetFrameWindow(in_bind, in_engine, netdoc, tree_pix, slim_true, &value);
		if (err != SLIM_E_OK)
			return slim_false;
		if (!TDOMValue_IsObj(&value)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		content_window_obj = TDOMValue_GetObj(&value);
		err = DOMBind_CreateDocumentObj(in_bind->fClass, in_engine, content_window_obj, SLIM_DOM_READONLY, SLIM_DOM1_IF_HTMLDocument, out_val);
		return slim_true;
	} else if (DOMBind_GetNodeType(in_bind->fClass, in_objiftype) == SLIM_DOM_C_Node_DOCUMENT_NODE) {
		/* if Document node, return nil */
		TDOMValue_SetNull(out_val);
		return slim_true;
	} else {
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		outline = TNetDoc_PageOutline(netdoc);
		root_pix = TPageOutline_Root(outline);
		if (root_pix)
			return !TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, root_pix, SLIM_DOM_READONLY, -1, out_val));
		TDOMValue_SetNull(out_val);
		return slim_true;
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
	if (out_val)
		TDOMValue_SetNull(out_val);
    return slim_true;
}

slim_bool
DOM1_ROAttr_HTMLCollection_HTMLOptionsCollection(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
												 TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_ROAttr_HTMLCollection_HTMLOptionsCollection);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_HTMLCollection_HTMLOptionsCollection"));
    /* 
	Readonly attribute
	HTMLDataListElement      ::options(HTMLCollection)
	HTMLSelectElement        ::options(HTMLOptionsCollection)
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM1A_options) {
		if	(in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) {
			return CreateSimpleListWithToken(SLIM_DOM1_IF_HTMLOptionsCollection, SLIM_TKNAM_HTEL_option, SLIM_DOM_READWRITE, slim_true);
		} else {
			return CreateSimpleListWithToken(SLIM_DOM1_IF_HTMLCollection, SLIM_TKNAM_HTEL_option, SLIM_DOM_READWRITE, slim_true);
		}
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
	TDOMValue_SetNull(out_val);
	return slim_true;
}

slim_bool
DOM1_ROAttr_HTMLElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
						TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_pix input_pix, datalist_pix;
	TPageDepot *depot;
	TPageInput *input;
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_ROAttr_HTMLElement);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_HTMLElement"));
    /* 
	Readonly attribute
	HTMLInputElement         ::list
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	input_pix = TDOMObj_GetDepotInputPix(in_engine, in_obj, &depot);
	if (!input_pix) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}

	input = TPageDepot_LocateItem(depot, input_pix);
	datalist_pix = input->uInputCommon.fDataListPix;
	TPageDepot_UnlocateItem(depot, input_pix);

	if (datalist_pix != slim_pix_nil) {
		return CreateNodeObj(TDOMObj_GetWindowPix(engine_class, in_obj), datalist_pix, SLIM_DOM_READWRITE);
	} else {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
}

slim_bool
DOM1_ROAttr_HTMLFormElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_pix input_pix, output_pix, prog_pix, form_pix, tree_pix;
	TPageDepot *depot;
	TPageForm *form;
	TPageInput_Common *input;
	TPageOutput *output;
	TPageProg *page_prog;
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
        HTMLOutputElement        ::form
        HTMLProgressElement      ::form
        HTMLSelectElement        ::form
        HTMLTextAreaElement      ::form
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	form_pix = slim_pix_nil;
	if ((in_objiftype == SLIM_DOM1_IF_HTMLInputElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) ||
		(in_objiftype == SLIM_DOM1_IF_HTMLOptionElement)) {

		/* form related traversal, check depot info (not outline tree) */
		input_pix = TDOMObj_GetDepotInputPix(in_engine, in_obj, &depot);
		if (input_pix == slim_pix_nil)
			return slim_false; /* would block */

		input = TPageDepot_LocateItem(depot, input_pix);
		form_pix = input->fFormPix;
		TPageDepot_UnlocateItem(depot, input_pix);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLOutputElement) {
		/* form related traversal, check depot info (not outline tree) */
		output_pix = TDOMObj_GetDepotOutputPix(in_engine, in_obj, &depot);
		if (output_pix == slim_pix_nil)
			return slim_false; /* would block */
		
		output = TPageDepot_LocateItem(depot, output_pix);
		form_pix = output->uCommon.fFormPix;
		TPageDepot_UnlocateItem(depot, output_pix);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLProgressElement) {
		/* form related traversal, check depot info (not outline tree) */
		prog_pix = TDOMObj_GetDepotProgPix(in_engine, in_obj, &depot);
		if (prog_pix == slim_pix_nil)
			return slim_false; /* would block */

		page_prog = TPageDepot_LocateItem(depot, prog_pix);
		form_pix = page_prog->fFormPix;
		TPageDepot_UnlocateItem(depot, prog_pix);		
	} else {
		DOMUtil_GetParentTaggedNode(in_bind->fClass, in_engine, in_obj, SLIM_TOKEN_HTEL_form, out_val);
		return slim_true;
	}

	if (form_pix != slim_pix_nil) {
		form = TPageDepot_LocateItem(depot, form_pix);
		tree_pix = form->fOutlinePix;
		TPageDepot_UnlocateItem(depot, form_pix);
	} else {
		/* unchained input */
		tree_pix = slim_pix_nil;
	}
	
	if (tree_pix != slim_pix_nil) {
		return CreateNodeObj(TDOMObj_GetWindowPix(engine_class, in_obj), tree_pix, SLIM_DOM_READWRITE);
	} else {
		TDOMValue_SetNull(out_val);
	}
	return slim_true;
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
	case SLIM_EDITOR_BIND_BLOCKPROG:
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
	case SLIM_EDITOR_BIND_PROG:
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
		case SLIM_EDITOR_BIND_ABSOLUTEPROG:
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
			case SLIM_EDITOR_BIND_ABSOLUTEPROG:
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
        NodeIterator             ::root
        Range                    ::commonAncestorContainer (raises DOMException on retrieval),
                                   endContainer (raises DOMException on retrieval),
                                   startContainer (raises DOMException on retrieval)
        TreeWalker               ::firstChild, lastChild, nextSibling, parentNode, previousSibling,
                                   root
    */
    SLIM_ASSERT(in_get);

	if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	engine_class = TDOMBind_ScriptEngineClass(in_bind);

	if (in_info == SLIM_TOKEN_DOM1A_root) {
		TDOMBindEntry *entry;
		slim_pix pix;
		TDOMObj root;

		pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, pix);
		if (in_objiftype == SLIM_DOM1_IF_NodeIterator) {
			root = entry->fNodeIteratorObj.fRoot;
		} else {
			SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_TreeWalker);
			root = entry->fTreeWalkerObj.fRoot;
		}
		TDOMBind_UnlocateEntry(in_bind, pix);
		SLIM_ASSERT(root != TDOMObj_Nil);
		TDOMValue_SetObj(out_val, engine_class, root);
		return slim_true;
	}

	result_pix = slim_pix_nil;
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	if (in_objiftype == SLIM_DOM1_IF_Range) {
		TDOMBindEntry *entry;
		slim_pix pix, start_pix, end_pix, start_cont, end_cont, ancestor_pix;
		slim_opaque start_bound, end_bound;
		slim_int start_offset, end_offset, dir, dir1, dir2, type_id;
		TPageOutlineTraverse trav;
		slim_bool detached;

		if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		outline = TNetDoc_PageOutline(netdoc);

		pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, pix);
		SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_Range);
		start_cont = entry->fRangeObj.fStartContainer;
		end_cont = entry->fRangeObj.fEndContainer;
		start_offset = entry->fRangeObj.fStartOffset;
		end_offset = entry->fRangeObj.fEndOffset;
		start_bound = entry->fRangeObj.fStartBound;
		end_bound = entry->fRangeObj.fEndBound;
		detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		TDOMBind_UnlocateEntry(in_bind, pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return slim_false;
		}

		if (in_info == SLIM_TOKEN_DOM1A_commonAncestorContainer) {
			if (start_cont == end_cont) {
				result_pix = start_cont;
			} else {
				dir1 = SLIM_DOWN;
				type_id = TPageOutline_ItemTypeID(outline, start_cont);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
					start_pix = (slim_pix)start_bound;
					if (start_pix == slim_pix_nil) {
						start_pix = start_cont;
						if (start_offset != 0) {
							dir1 = SLIM_UP;
						}
					}
					break;
				case SLIM_OUTLINE_TYPEID_TEXT:
				case SLIM_OUTLINE_TYPEID_COMMENT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
					start_pix = start_cont;
					break;
				case SLIM_OUTLINE_TYPEID_PI:
				default:
					SLIM_ASSERT(slim_false);
					TDOMValue_SetNull(out_val);
					return slim_true;
				}

				SLIM_ASSERT(start_pix != slim_pix_nil);

				dir2 = SLIM_DOWN;
				type_id = TPageOutline_ItemTypeID(outline, end_cont);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
					end_pix = (slim_pix)end_bound;
					if (end_pix == slim_pix_nil) {
						end_pix = end_cont;
						if (end_offset != 0) {
							dir2 = SLIM_UP;
						}
					}
					break;
				case SLIM_OUTLINE_TYPEID_TEXT:
				case SLIM_OUTLINE_TYPEID_COMMENT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
					end_pix = end_cont;
					break;
				case SLIM_OUTLINE_TYPEID_PI:
				default:
					SLIM_ASSERT(slim_false);
					TDOMValue_SetNull(out_val);
					return slim_true;
				}

				SLIM_ASSERT(end_pix != slim_pix_nil);

				ancestor_pix = start_cont;
				TPageOutlineTraverse_Initialize(&trav, start_pix, dir1);
				for (;;) {
					if (TPageOutlineTraverse_Visited(&trav, end_pix, dir2))
						break;
					if (TPageOutlineTraverse_Visited(&trav, ancestor_pix, SLIM_UP))
						ancestor_pix = TPageOutline_ParentItem(outline, pix);
					TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
				}
				SLIM_ASSERT(ancestor_pix != slim_pix_nil);
				result_pix = ancestor_pix;
			}
		} else if (in_info == SLIM_TOKEN_DOM1A_startContainer) {
			result_pix = start_cont;
		} else if (in_info == SLIM_TOKEN_DOM1A_endContainer) {
			result_pix = end_cont;
		}

		if (result_pix == TPageOutline_Root(outline)) {
			/* special case, this is HTMLDocument */
			return CreateNodeObjWithIF(window_pix, result_pix, SLIM_DOM1_IF_HTMLDocument, SLIM_DOM_READONLY);
		}
		goto result;
	}

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
		TScriptEngine_WouldBlock(in_engine);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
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
result:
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
        HTMLProgressElement      ::labels(NodeList)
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
	return slim_true;
}


slim_bool
DOM1_ROAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	/* TOIPFInstanceID instanceId; */
	slim_int err = SLIM_E_OK;

    SLIM_ENTER(DOM1_ROAttr_SimpleObj);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_SimpleObj"));
    /* 
        Readonly attribute
        CanvasRenderingContext2D ::canvas(HTMLCanvasElement)
        Document                 ::doctype(DocumentType), implementation(DOMImplementation)
        HTMLDocument             ::styleSheets(StyleSheetList)
        HTMLElement              ::currentStyle(CurrentStyle)
        HTMLInputElement         ::validity(ValidityState)
        HTMLMediaElement         ::buffered(TimeRanges), error(MediaError), played(TimeRanges), seekable(TimeRanges)
        HTMLTextAreaElement      ::validity(ValidityState)
        NodeIterator             ::filter(NodeFilter)
        TreeWalker               ::filter(NodeFilter)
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
		TDOMValue_SetUndefined(out_val);
		return slim_true;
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
		if (in_get) {
			if (out_val)
				TDOMValue_SetNull(out_val);
		}
		return slim_true;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	} else if (in_info == SLIM_TOKEN_DOM1A_error) {
		/* impl in DOM1_ROAttr_MediaError_long */
#endif /* !SLIM_CONFIG_USE_MEDIA */
	} else if (in_info == SLIM_TOKEN_DOM1A_filter) {
		TDOMBindEntry *entry;
		slim_pix pix;

		pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, pix);
		if (in_objiftype == SLIM_DOM1_IF_NodeIterator) {
			if (entry->fNodeIteratorObj.fFilter) {
				/* TODO: 
				 * now implemented opera spec
				 */
				TDOMValue_SetObj(out_val, engine_class, entry->fNodeIteratorObj.fFilter);
			} else {
				TDOMValue_SetNull(out_val);
			}
		} else {
			SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_TreeWalker);
			if (entry->fTreeWalkerObj.fFilter) {
				/* TODO: 
				 * now implemented opera spec
				 */
				TDOMValue_SetObj(out_val, engine_class, entry->fTreeWalkerObj.fFilter);
			} else {
				TDOMValue_SetNull(out_val);
			}
		}
		TDOMBind_UnlocateEntry(in_bind, pix);

		return slim_true;
	}
#ifdef SLIM_CONFIG_USE_HBBTV
	switch (in_objiftype) {
	case SLIM_DOM1_IF_ApplicationManager:
		return OIPFApplicationManagerPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_ConfigurationPlugin:
		return OIPFConfigurationPluginPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_Capabilities:
		return OIPFCapabilitiesPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_DownloadTrigger:
		return OIPFDownloadTriggerPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_DownloadManager:
		return OIPFDownloadManagerPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_DrmAgent:
		return OIPFDRMAgentPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_ParentalControlManager:
		return OIPFParentalControlManagerPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_AVControl:
		return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM1_IF_VideoBroadcast:
		return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	}
#endif
	/* otherwise, doctype or implementation */
	return CreateSimpleObj(in_info->fAttrIFType, SLIM_DOM_READONLY, slim_true);
}


slim_bool
DOM1_ROAttr_Window(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TBrowserPane *doc_pane;
	slim_int err;

    SLIM_ENTER(DOM1_ROAttr_Window);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_Window"));
    /* 
        Readonly attribute
        HTMLFrameElement         ::contentWindow
        HTMLIFrameElement        ::contentWindow
        HTMLObjectElement        ::contentWindow
        HTMLDocument             ::defaultView
    */
    SLIM_ASSERT(in_get);

	if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
		/* Ugh!: HTMLObjectElement::contentWindow is not implemented yet. */
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (in_info == SLIM_TOKEN_DOM1A_defaultView) {
		TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
		SLIM_ASSERT(netdoc != slim_nil);
		doc_pane = TNetDoc_BrowserPane(netdoc);
		if (doc_pane == slim_nil) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		if (!TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, out_val, doc_pane,
		                              slim_false /* not the first self window object */)) {
			return slim_false;
		}
	} else {
		SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_contentWindow);
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		err = DOMUtil_GetFrameWindow(in_bind, in_engine, netdoc, tree_pix, slim_false, out_val);
		if (err == SLIM_E_WOULDBLOCK) {
			return slim_false;
		}
		SLIM_ASSERT(err == SLIM_E_OK);
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
extern TOIPFInstanceID* gVideoInstanceId ;
#endif
#endif
slim_bool
DOM1_ROAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	slim_int err = SLIM_E_OK;

    SLIM_ENTER(DOM1_ROAttr_boolean);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_boolean"));
    /* 
        Readonly attribute
        Attr                     ::specified
        HTMLImageElement         ::complete
        HTMLMediaElement         ::ended, paused, seeking
        NodeIterator             ::expandEntityReferences
        Range                    ::collapsed (raises DOMException on retrieval)
        TreeWalker               ::expandEntityReferences
        ValidityState            ::customError, patternMismatch, rangeOverflow, rangeUnderflow, stepMismatch,
                                   tooLong, typeMismatch, valid, valueMissing
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_HBBTV
    case SLIM_DOM1_IF_VideoBroadcast:
        return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
    case SLIM_DOM1_IF_AVControl:
        return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
#endif
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId = slim_nil;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		slim_bool value_bool = slim_false; /* W3C:"The seeking attribute must initially have the value false." */
	
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
			if (!instanceId)
				instanceId = gVideoInstanceId;
#endif
#endif
			//TDOMValue_SetNull(out_val);
			//return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}

		/* implements of properties */
		if (in_info == SLIM_TOKEN_DOM1A_seeking) {
			/* GETER */
			mp_err = MP_IsSeekingPeer( instanceId, &value_bool);
		} else if (in_info == SLIM_TOKEN_DOM1A_paused) {
			/* GETER */
			mp_err = MP_IsPausedPeer( instanceId, &value_bool);
		} else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_ended);
			/* GETER */
			mp_err = MP_IsEndedPeer( instanceId, &value_bool);
		}

		switch (mp_err) {
		case MP_E_OK:
			TDOMValue_SetBool(out_val, value_bool);
			return slim_true;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
		}
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_MEDIA */
    default:
	if (in_info == SLIM_TOKEN_DOM1A_specified) {
		/* always true */
		TDOMValue_SetBool(out_val, slim_true);
	} else if (in_info == SLIM_TOKEN_DOM1A_expandEntityReferences) {
		TDOMBindEntry *entry;
		slim_pix pix;
		slim_bool expand;

		pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, pix);
		if (in_objiftype == SLIM_DOM1_IF_NodeIterator) {
			expand = entry->fNodeIteratorObj.fExpandEntity;
		} else {
			SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_TreeWalker);
			expand = entry->fTreeWalkerObj.fExpandEntity;
		}
		TDOMBind_UnlocateEntry(in_bind, pix);
		TDOMValue_SetBool(out_val, expand);
	} else if (in_info == SLIM_TOKEN_DOM1A_collapsed) {
		slim_pix pix;
		TDOMBindEntry *entry;
		slim_bool detached, collapsed;

		pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, pix);
		if (in_objiftype == SLIM_DOM1_IF_Range) {
			detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		} else {
			SLIM_ASSERT(slim_false);
			detached = slim_true;
		}
		TDOMBind_UnlocateEntry(in_bind, pix);
		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return slim_false;
		}
		collapsed = entry->fRangeObj.fStartContainer == entry->fRangeObj.fEndContainer &&
							entry->fRangeObj.fStartOffset == entry->fRangeObj.fEndOffset;
		TDOMValue_SetBool(out_val, collapsed);
	} else if (in_info == SLIM_TOKEN_DOM1A_valueMissing || in_info == SLIM_TOKEN_DOM1A_typeMismatch || in_info == SLIM_TOKEN_DOM1A_patternMismatch ||
			in_info == SLIM_TOKEN_DOM1A_tooLong || in_info == SLIM_TOKEN_DOM1A_rangeUnderflow || in_info == SLIM_TOKEN_DOM1A_rangeOverflow || 
			in_info == SLIM_TOKEN_DOM1A_stepMismatch ||	in_info == SLIM_TOKEN_DOM1A_customError || in_info == SLIM_TOKEN_DOM1A_valid) {
		TPageInput_Common *input;
		slim_pix input_pix;
		TPageDepot *depot;
		slim_int err;
		SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_ValidityState);

		err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
		if (err != SLIM_E_OK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		}
		
		if (input_pix != slim_pix_nil) {
			input = TPageDepot_LocateItem(depot, input_pix);
			if (in_info == SLIM_TOKEN_DOM1A_valueMissing)
				TDOMValue_SetBool(out_val, input->fValidity.fValueMissing);
			else if (in_info == SLIM_TOKEN_DOM1A_typeMismatch)
				TDOMValue_SetBool(out_val, input->fValidity.fTypeMismatch);
			else if (in_info == SLIM_TOKEN_DOM1A_patternMismatch)
				TDOMValue_SetBool(out_val, input->fValidity.fPatternMismatch);
			else if (in_info == SLIM_TOKEN_DOM1A_tooLong)
				TDOMValue_SetBool(out_val, input->fValidity.fTooLong);
			else if (in_info == SLIM_TOKEN_DOM1A_rangeUnderflow)
				TDOMValue_SetBool(out_val, input->fValidity.fRangeUnderflow);
			else if (in_info == SLIM_TOKEN_DOM1A_rangeOverflow)
				TDOMValue_SetBool(out_val, input->fValidity.fRangeOverflow);
			else if (in_info == SLIM_TOKEN_DOM1A_stepMismatch)
				TDOMValue_SetBool(out_val, input->fValidity.fStepMismatch);
			else if (in_info == SLIM_TOKEN_DOM1A_customError)
				TDOMValue_SetBool(out_val, input->fValidity.fCustomError);
			else if (in_info == SLIM_TOKEN_DOM1A_valid)
				TDOMValue_SetBool(out_val, input->fValidity.fValid);
			TPageDepot_UnlocateItem(depot, input_pix);
		} else {
			TDOMValue_SetBool(out_val, slim_false);
		}
	} else {
		/* image.complete */
		THTMLBox *box;
		TNetDoc *netdoc;
		TPageDepot *depot;
		TPageOutline *outline;
		slim_pix tree_pix, page_image_pix, page_incl_pix;
		TPageInclusion_Image *incl;
		slim_bool complete = slim_false;

		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			TDOMValue_SetBool(out_val, slim_false);
			return slim_true;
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
}

slim_bool
DOM1_ROAttr_float(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
/*#ifdef SLIM_CONFIG_USE_MEDIA
	slim_opaque userdata;
	slim_int err;
	MP_E ret;
	TOIPFInstanceID instanceId;
	slim_double val = 0.0;
#endif *//* SLIM_CONFIG_USE_MEDIA */

    SLIM_ENTER(DOM1_ROAttr_float);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_float"));
    /* 
        Readonly attribute
        HTMLMediaElement         ::duration, initialTime
        HTMLProgressElement      ::position
    */
    SLIM_ASSERT(in_get);
	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_HBBTV
    case SLIM_DOM1_IF_AVControl:
        return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
    case SLIM_DOM1_IF_VideoBroadcast:
        return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
#endif
    case SLIM_DOM1_IF_HTMLProgressElement:
		DOMUtil_GetProgPosition(in_engine, in_obj, in_objiftype, out_val);
		return slim_true;
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		slim_double value_double = 0;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TDOMValue_SetNull(out_val);
			return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		
		/* implements of properties */
		if (in_info == SLIM_TOKEN_DOM1A_initialTime) {
			/* GETTER */
			mp_err = MP_GetInitialTimePeer(instanceId, &value_double);
		} else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_duration);
			/* GETTER */
			mp_err = MP_GetDurationPeer(instanceId, &value_double);
		}
		
		switch (mp_err) {
		case MP_E_OK:
			TDOMValue_SetDouble(in_engine, out_val, value_double);
			return slim_true;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
		}
		return slim_false;
	} /* end of case */
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
		{/*...*/}
/*#ifdef SLIM_CONFIG_USE_MEDIA
	SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_HTMLVideoElement || in_objiftype == SLIM_DOM1_IF_HTMLAudioElement);
	SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_duration || in_info == SLIM_TOKEN_DOM1A_startTime);
#endif <-???
	err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
	if (err == SLIM_E_WOULDBLOCK){
		TScriptEngine_WouldBlock(in_engine);
		return slim_false;
	} else if (err != SLIM_E_OK) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	if (in_info == SLIM_TOKEN_DOM1A_duration) {
		ret = MP_GetDurationPeer(instanceId->fUserData, &val);
		*//* ret = mi->fGetDurationProc(userdata, &val); *//*
		if (ret == MP_E_OK) {
			TDOMValue_SetDouble(in_engine, out_val, val);
		} else if (ret == MP_E_INVALID_STATE) {
			TDOMValue_SetNaN(out_val);
		} else {
			SLIM_ASSERT(ret == MP_E_INVALID_VALUE);
			TDOMValue_SetPositiveInfinity(out_val);
		}
	} else { *//*  SLIM_TOKEN_DOM1A_startTime */ /*
		val = M_GetStartTimePeer(instanceId->fUserData);
		TDOMValue_SetDouble(in_engine, out_val, val);
	}
	return slim_true;
#else <-???*/
	} /* end of switch */
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
/* #endif *//* SLIM_CONFIG_USE_MEDIA <-??? */
}

slim_bool
DOM1_ROAttr_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	slim_pix pix;
	TDOMBindEntry *entry;
	slim_bool detached;
	slim_int offset;

    SLIM_ENTER(DOM1_ROAttr_long);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_long"));
    /* 
        Readonly attribute
        Range                    ::endOffset (raises DOMException on retrieval),
                                   startOffset (raises DOMException on retrieval)
    */
    SLIM_ASSERT(in_get);
#ifdef SLIM_CONFIG_USE_HBBTV
	switch (in_objiftype) {
    case SLIM_DOM1_IF_AVControl:
        return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
    case SLIM_DOM1_IF_VideoBroadcast:
        return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
    }
#endif
	engine_class = TScriptEngine_Class(in_engine);

	pix = TDOMObj_GetBindPix(engine_class, in_obj);
	entry = TDOMBind_LocateEntry(in_bind, pix);
	SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_Range);
	detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	if (in_info == SLIM_TOKEN_DOM1A_startOffset) {
		offset = entry->fRangeObj.fStartOffset;
	} else {
		SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_endOffset);
		offset = entry->fRangeObj.fEndOffset;
	}
	TDOMBind_UnlocateEntry(in_bind, pix);
	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return slim_false;
	}

	return TDOMValue_SetInt(in_engine, out_val, offset);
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
	case SLIM_EDITOR_BIND_PROG:
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKPROG:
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
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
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

slim_bool
DOM1_ROAttr_MediaError_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_ROAttr_long);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_long"));
    SLIM_DP(("DOM1_ROAttr_long"));
    /* 
        Readonly attribute
        AVControl                ::error, nrTracks, playPosition, playState, playTime
        VideoBroadcast           ::maxOffset, playPosition, playState, playbackOffset, recordingState
		HTMLMediaElement         ::error
    */
    SLIM_ASSERT(in_get);
    switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_HBBTV
    case SLIM_DOM1_IF_AVControl:
        return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
    case SLIM_DOM1_IF_VideoBroadcast:
        return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
#endif
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:		
		/* SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_error); */
		if(in_info == SLIM_TOKEN_DOM1A_error) {
			TDOMObj obj = TDOMBind_CreateSimpleObj(TDOMObj_GetBind(TScriptEngine_Class(in_engine), in_obj), in_engine, in_obj,
					&SLIM_TOKEN_DOM1A_error->fBase, SLIM_DOM_READONLY, slim_true, SLIM_DOM1_IF_MediaError, slim_nil);
			if(obj)
				TDOMValue_SetObj(out_val,TScriptEngine_Class(in_engine), obj);
			else
				TDOMValue_SetNull(out_val);
			return slim_true;
		}
		break;
#endif
	} /* end of switch */

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}
void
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
	TRect r, rr, scroll_r;
	slim_int err, flag;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	slim_bool ok, disp_none;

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
	if (!TDOMValue_SetInt(in_engine, out_val, 0)) {
		TDOMValue_SetNull(out_val);
		return slim_false;
	}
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
				if (!TDOMValue_SetInt(in_engine, out_val, 0)) {
					TDOMValue_SetNull(out_val);
					return slim_false;
				} else {
					return slim_true;
				}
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

		disp_none = TPageEditor_IsDisplayNone(editor, element_pix);
		if (disp_none) {
			ok = TRect_SetXYWH(&r, 0, 0, 0, 0);
			SLIM_ASSERT(ok);
		}
		
		if (in_info == SLIM_TOKEN_DOM1A_clientHeight || in_info == SLIM_TOKEN_DOM1A_offsetHeight
			|| in_info == SLIM_TOKEN_DOM1A_scrollHeight) {
			if (!TDOMValue_SetInt(in_engine, out_val, r.fHeight)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		} else if (in_info == SLIM_TOKEN_DOM1A_clientWidth || in_info == SLIM_TOKEN_DOM1A_offsetWidth
			|| in_info == SLIM_TOKEN_DOM1A_scrollWidth) {
			if (!TDOMValue_SetInt(in_engine, out_val, r.fWidth)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		} else if (in_info == SLIM_TOKEN_DOM1A_clientTop) {
			if (!TDOMValue_SetInt(in_engine, out_val, r.fY)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		} else if (in_info == SLIM_TOKEN_DOM1A_clientLeft) {
			if (!TDOMValue_SetInt(in_engine, out_val, r.fX)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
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

				err = TPageEditor_ElementRect(editor, parent_pix, 
						SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY | SLIM_EDITOR_ELEMRECT_FLAG_SCROLL, &scroll_r);
				if (err == SLIM_E_WOULDBLOCK) {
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
				TRect_SetXYWH(&scroll_r, 0, 0, 0, 0);
			}
			if (in_info == SLIM_TOKEN_DOM1A_offsetTop) {
				if (disp_none) {
					ok = TDOMValue_SetInt(in_engine, out_val, 0);
				} else {
					ok = TDOMValue_SetInt(in_engine, out_val, r.fY - rr.fY + scroll_r.fY);
				}
			} else {
				SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_offsetLeft);
				if (disp_none) {
					ok = TDOMValue_SetInt(in_engine, out_val, 0);
				} else  {
					ok = TDOMValue_SetInt(in_engine, out_val, r.fX - rr.fX + scroll_r.fX);
				}
			}
			if (!ok) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		}
	}
	return slim_true;
}

slim_bool
DOM1_MixAttr_DOMString_unsignedshort_code(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_MixAttr_DOMString_unsignedshort_code);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_MixAttr_DOMString_unsignedshort_code"));
    /* 
        Readonly attribute
        HTMLAppletElement        ::code(DOMString_attr)
        HTMLObjectElement        ::code(DOMString_attr)
        MediaError               ::code(unsignedshort)
    */

	if (!out_val) {
		/* check readonly or not */
		return slim_true;
	}

	switch (in_objiftype) {
	case SLIM_DOM1_IF_HTMLAppletElement:
	case SLIM_DOM1_IF_HTMLObjectElement:
		SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_code);
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
		return slim_true;
		break;
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_MediaError:
	{
		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		slim_half value_ushort = MEDIA_ERR_NO_ERROR;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TDOMValue_SetNull(out_val);
			return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}

		/* implements of properties */
		SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_code);
		/* GETER */
		mp_err = MP_GetErrorCodePeer( instanceId, (MP_MEDIA_ERR *) &value_ushort);

		switch (mp_err) {
		case MP_E_OK:
			TDOMValue_SetWord(in_engine, out_val, value_ushort);
			return slim_true;
			break;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		}
		return slim_false;
		break;
	}

#endif /* !SLIM_CONFIG_USE_MEDIA */
	} /* end of switch */

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_int
DOMUtil_GetTimeRangesLength(TScriptEngine in_engine, TDOMObj in_obj, slim_int *out_length) 	/* UNUSED FUNCTION */
{
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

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
        TimeRanges               ::length(unsignedlong)
    */
	if (!out_val) {
		/* check readonly or not */
		return slim_true;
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
				TDOMValue_SetNull(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
		}

		if (!in_get) {
			/* new length */
			TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
			if (TDOMValue_ToInt32(out_val, in_engine, &new_length)) {
				err = DOMUtil_ChangeSelectLength(in_engine, col_obj, new_length, &invoker);
			} else {
				TDOMValue_SetNull(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				err = SLIM_E_NOMEM;
			}
			return err == SLIM_E_OK;
		} else {
			err = DOMUtil_SearchNodeList(in_engine, col_obj, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil, slim_nil);
			if (err != SLIM_E_OK) {
				return slim_false;
			}
			if (!TDOMValue_SetInt(in_engine, out_val, length)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			} else {
				return slim_true;
			}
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
			TDOMValue_SetNull(out_val);
			return slim_true;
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

	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_TimeRanges:
		{
			TOIPFInstanceID *instanceId;
			MP_E mp_err = MP_E_NOMEM;
			slim_int slim_err = SLIM_E_NOMEM;
			slim_word value_ulong;
			
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
			slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
			slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if (slim_err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			} else if (slim_err != SLIM_E_OK) {
				/* other errors... */
				TDOMValue_SetNull(out_val);
				return slim_true;
			} else if (instanceId->fUserData == slim_nil) {
				/* null userData */
				TDOMValue_SetNull(out_val);
				return slim_true;
			}
			
			/* implements of properties */
			/* DOMUtil_GetTimeRangesLength */
			in_info = DOMUtil_GetDOM1AttrInfoOfSimpleObj(in_engine, in_obj);
			/* GETTER'S */
			if (in_info == SLIM_TOKEN_DOM1A_buffered) {
				mp_err = MP_GetBufferedLengthPeer(instanceId, &value_ulong); /* ZK_IN_PROGRESS */
			} else if (in_info == SLIM_TOKEN_DOM1A_played) {
					mp_err = MP_GetPlayedLengthPeer(instanceId, &value_ulong); /* ZK_IN_PROGRESS */
			} else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_seekable);
				mp_err = MP_GetSeekableLengthPeer(instanceId, &value_ulong); /* ZK_IN_PROGRESS */
			}
			
			switch (mp_err) {
			case MP_E_OK:
				TDOMValue_SetWord(in_engine, out_val, value_ulong);
				return slim_true;
			case MP_E_INVALID_VALUE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				break;
			case MP_E_INVALID_STATE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
				break;
			default:
				TScriptEngine_SetMemoryError(in_engine);
			}
			return slim_false;
			break;
		}
#endif /* !SLIM_CONFIG_USE_MEDIA */
	default:
		/* ~ */
		break;
	} /* end of switch */

	if (length >= 0) {
		if (!TDOMValue_SetInt(in_engine, out_val, length)) {
			TDOMValue_SetNull(out_val);
			return slim_false;
		} else {
			return slim_true;
		}
	}
	SLIM_ASSERT(slim_false);
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
	TDOMValue_SetNull(out_val);
    return slim_false;
}

slim_bool
DOM1_ROAttr_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	slim_word word;

    SLIM_ENTER(DOM1_ROAttr_unsignedlong);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_unsignedlong"));
    /* 
        Readonly attribute
        HTMLVideoElement         ::videoHeight, videoWidth
        NodeIterator             ::whatToShow
        TreeWalker               ::whatToShow
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM1_IF_Capabilities: 
        if (slim_true != OIPFCapabilitiesPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val)) {
			TDOMValue_SetNull(out_val);
			return slim_false;
        }
        return slim_true;   
#endif
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		slim_word value_ulong;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TDOMValue_SetNull(out_val);
			return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		
		/* implements of properties */
		/* GETTER'S */
		if (in_info == SLIM_TOKEN_DOM1A_videoWidth) {
			mp_err = MP_GetVideoWidthPeer(instanceId, &value_ulong);
		} else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_videoHeight);
			mp_err = MP_GetVideoHeightPeer(instanceId, &value_ulong);
		}
		
		switch (mp_err) {
		case MP_E_OK:
			TDOMValue_SetWord(in_engine, out_val, value_ulong);
			return slim_true;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
		}
		return slim_false;
	}
#endif /* !SLIM_CONFIG_USE_MEDIA */
	default:
		engine_class = TScriptEngine_Class(in_engine);
		word = 0;

		if (in_info == SLIM_TOKEN_DOM1A_whatToShow) {
			TDOMBindEntry *entry;
			slim_pix pix;

			pix = TDOMObj_GetBindPix(engine_class, in_obj);
			entry = TDOMBind_LocateEntry(in_bind, pix);
			if (in_objiftype == SLIM_DOM1_IF_NodeIterator) {
				word = entry->fNodeIteratorObj.fWhatToShow;
			} else {
				SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_TreeWalker);
				word = entry->fTreeWalkerObj.fWhatToShow;
			}
			TDOMBind_UnlocateEntry(in_bind, pix);
		}

		if (!TDOMValue_SetWord(in_engine, out_val, word)) {
			TDOMValue_SetNull(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	} /* end of switch */

	return slim_true;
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
        HTMLMediaElement         ::networkState, readyState
        Node                     ::nodeType
    */
    SLIM_ASSERT(in_get);

	if (in_info->fBase.fID == SLIM_TKID_DOM1A_nodeType)
	{
		val = DOMBind_GetNodeType(in_bind->fClass, in_objiftype);
		SLIM_ASSERT(val >= 0);
		if (!TDOMValue_SetInt(in_engine, out_val, val)) {
			TDOMValue_SetNull(out_val);
			return slim_false;
		} else {
			return slim_true;
		}
	}

    switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_HBBTV
    case SLIM_DOM1_IF_AVControl:
        return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
    case SLIM_DOM1_IF_VideoBroadcast:
        return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		slim_half value_ushort;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TDOMValue_SetNull(out_val);
			return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		
		/* implements of properties */
		/* GETTERS */
		if (in_info == SLIM_TOKEN_DOM1A_networkState) {
			mp_err = MP_GetNetworkStatePeer(instanceId, (MP_NETWORK_STATE *) &value_ushort);
		} else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_readyState);
			mp_err = MP_GetReadyStatePeer(instanceId, (MP_READY_STATE *) &value_ushort);
		} 
		
		switch (mp_err) {
		case MP_E_OK:
			TDOMValue_SetInt(in_engine, out_val, value_ushort);
			return slim_true;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
		}
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_MEDIA */
    default:
		SLIM_ASSERT(slim_false);
		break;
	} /* end of switch */

	TDOMValue_SetNull(out_val);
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
		TScriptEngine_WouldBlock(in_engine);
		return slim_false;
	} else if (err == SLIM_E_GENERIC) {
		if (in_get) {
			TDOMValue_SetNull(out_val);
		}
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}

	if (!(in_info == SLIM_TOKEN_DOM1A_fillStyle || in_info == SLIM_TOKEN_DOM1A_strokeStyle)) {
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		if (in_get) {
			TDOMValue_SetNull(out_val);
		}
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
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
				TDOMValue_SetNull(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}

			if (!TDOMValue_SetNewDOMString(in_engine, out_val, color_str)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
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
			return slim_true;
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
			color_str = TDOMValue_MakeDOMString(in_engine, out_val);
			if (color_str == slim_nil) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
			valid_color = slim_www_read_css3_color(TDOMString_Lock(color_str), TDOMString_Length(color_str), &color);
			TDOMString_Unlock(color_str);
			TDOMString_Delete(color_str);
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
	if (in_get) {
		if (out_val)
			TDOMValue_SetUndefined(out_val);
	}
	return slim_true;
#endif /* SLIM_CONFIG_USE_CANVAS */
}

slim_bool
DOM1_ROAttr_DOMObject(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TDOMString dom_str;
	TDOMString content_str;
	slim_char* s;
	slim_int len;
	slim_time spec_time;
	FDateTime date_time;
	slim_bool ok = slim_false;
	TDOMValue value;
    jsFCellObject *date;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	slim_int err;
	TString string;
	slim_bool need_date;

    SLIM_ENTER(DOM1_ROAttr_DOMObject);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_ROAttr_DOMObject"));
    /* 
        Readonly attribute
        HTMLTimeElement          ::valueAsDate
    */
    SLIM_ASSERT(in_get);

	if (in_objiftype == SLIM_DOM1_IF_HTMLTimeElement) {
		if (in_info == SLIM_TOKEN_DOM1A_valueAsDate) {
			engine_class = TDOMBind_ScriptEngineClass(in_bind);
			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				TDOMValue_SetNull(out_val);
				return slim_true;
			}
			outline = TNetDoc_PageOutline(netdoc);

			err = DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_pubdate, &value, in_get);
			if (err == SLIM_E_NOMEM) {
				return slim_false;
			}
			need_date = TDOMValue_ToBoolean(&value);

			err = DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_datetime, &value, in_get, slim_false);
			if (err == SLIM_E_NOMEM) {
				return slim_false;
			}
			dom_str = TDOMValue_ToDOMString(in_engine, &value);
			if (!dom_str) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			s = TDOMString_Lock(dom_str);
			len = TDOMString_Length(dom_str);
			spec_time.day = 0;
			spec_time.msec = 0;
			if (len > 0) {
				ok = slim_time_parse_fill_omission(s, len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &spec_time, need_date);
			} else {
				if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
					TScriptEngine_WouldBlock(in_engine);
					TDOMString_Unlock(dom_str);
					TDOMString_Delete(dom_str);
					return slim_false;
				}
				err = TPageOutline_MakeSerializedXMLString(outline, tree_pix, tree_pix,
					SLIM_OUTLINE_SERIALIZE_TEXTONLY|SLIM_OUTLINE_SERIALIZE_TEXTASIS|SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER,
					&string);
				if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					TDOMString_Unlock(dom_str);
					TDOMString_Delete(dom_str);
					return slim_false;
				}
				content_str = DOMString_NewTS(string);
				TString_Delete(string);
				if (!content_str) {
					TScriptEngine_SetMemoryError(in_engine);
					TDOMString_Unlock(dom_str);
					TDOMString_Delete(dom_str);
					return slim_false;
				}
				s = TDOMString_Lock(content_str);
				len = TDOMString_Length(content_str);
				if (len > 0) {
					ok = slim_time_parse_fill_omission(s, len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &spec_time, need_date);
				}
				TDOMString_Unlock(content_str);
				TDOMString_Delete(content_str);
			}
			TDOMString_Unlock(dom_str);
			TDOMString_Delete(dom_str);

			if (ok) {
				date_time.fDay = spec_time.day;
				date_time.fMsec = spec_time.msec;
				date = jsFState_NewCellDateObject(sii_reint_cast(jsbFThread *, in_engine->fThread), &date_time);
				if (!date) {
					return slim_false;
				}
				*out_val = jsFValue_ValueOfObject(date);
			} else {
				TDOMValue_SetNull(out_val);
				return slim_true;
			}	
		}
	}
    return slim_true;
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

static TString
HTTPStream_MakeCookiesStringFromScript(THTTPStreamClass *in_class, TURLString in_url, slim_bool in_secure)
{
	slim_int len;
	TString cookie;
	slim_bool isValidProtocol = slim_false;

	SLIM_ASSERT(in_url != slim_nil);
	if (in_url == slim_nil)
		return slim_nil;


	if (in_class == slim_nil || &in_class->fCookie == slim_nil){
		return slim_nil;
	}
	
	isValidProtocol = THTTPCookies_IsProtocolValid(in_url, (slim_bool) &in_class->fCookie.fAllowProtocols);
		
	if(!isValidProtocol)
		return slim_nil;


	cookie = THTTPCookies_MakeCookiesString(
				&in_class->fCookie, TURLString_Lock(in_url), TURLString_Length(in_url), in_secure, &len, slim_true);
	TURLString_Unlock(in_url);

	return cookie;
}

slim_bool
DOM1_RWAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TString string;
	TDOMString new_val;
	TDOMString ret_str;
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
			return TDOMValue_SetReservedForFutureUse(in_engine, out_val); /* ugh!; correct ? */
		}
	}

	if (in_info == SLIM_TOKEN_DOM1A_textContent) {
		switch (DOMBind_GetNodeType(in_bind->fClass, in_objiftype)) {
		case SLIM_DOM_C_Node_ELEMENT_NODE:
			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				if (in_get) {
					TDOMValue_SetNull(out_val);
					return slim_true;
				} else {
					return slim_false;
				}
			}
			if (in_get) {
				if (TNetDoc_IsWaitForMutation(netdoc, tree_pix)) {
					TScriptEngine_WouldBlock(in_engine);
					return slim_false;
				}
				err = TPageOutline_MakeSerializedXMLString(TNetDoc_PageOutline(netdoc), tree_pix, tree_pix,
					SLIM_OUTLINE_SERIALIZE_TEXTONLY|SLIM_OUTLINE_SERIALIZE_TEXTASIS|SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER,
					&string);
				if (err != SLIM_E_OK) {
					TDOMValue_SetNull(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				new_val = DOMString_NewTS(string);
				TString_Delete(string);
				if (!new_val) {
					TDOMValue_SetNull(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				if (!TDOMValue_SetNewDOMString(in_engine, out_val, new_val)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_false;
				}
				return slim_true;
			} else {
				new_val = TDOMValue_ToDOMString(in_engine, out_val);
				if (!new_val) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
				err = TNetDoc_ReplaceElement(netdoc, tree_pix, TDOMString_Lock(new_val), TDOMString_Length(new_val),
					SLIM_NETDOC_REPLACE_WHERE_INNER, slim_true, (slim_opaque)in_engine, &invoker);
				TDOMString_Unlock(new_val);

				if (err == SLIM_E_WOULDBLOCK) {
					TScriptEngine_WouldBlock(in_engine);
					TDOMString_Delete(new_val);
					return slim_false;
				} else if (err == SLIM_E_INVAL) {
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
					TDOMString_Delete(new_val);
					return slim_false;
				} else if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					TDOMString_Delete(new_val);
					return slim_false;
				} else {
					TDOMString_Delete(new_val);
					if (in_objiftype == SLIM_DOM1_IF_HTMLOutputElement) {
						DOMUtil_SetOutputUpdated(in_engine, in_obj);
					}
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
		TFixedString prefix;
		TDOMString result;

		if (in_get) {
			if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Element, in_objiftype)) {
				TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
				TPageOutline_ElementURIAndPrefix(TNetDoc_PageOutline(netdoc), tree_pix, slim_nil, &prefix);
			} else if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_Attr, in_objiftype)) {
				TDOMObj_GetAttrNameValue(engine_class, in_obj, slim_nil, slim_nil, &prefix, slim_nil, slim_nil);
			} else {
				prefix = slim_nil;
			}
			if (prefix) {
				result = DOMString_NewFS(prefix);
				if (!result) {
					TDOMValue_SetNull(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				if (!TDOMValue_SetNewDOMString(in_engine, out_val, result)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_false;
				}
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
		ret_str = DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info),
										   out_val, in_get, slim_false);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE
		if (ret_str && !out_val) 
			TDOMString_Delete(ret_str); 
#endif

		return (in_get)? (ret_str != slim_nil) : slim_true;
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
	if (in_info == SLIM_TOKEN_DOM1A_cookie) {
		http_class = TBrowser_HTTPStreamClass(in_bind->fClass->fBrowser);
		url = TDOMObj_GetURL(engine_class, in_obj);
		if (in_get) {
			cookie = slim_nil;
			if (in_bind->fClass->fReadCookieProc) {
				err = (*in_bind->fClass->fReadCookieProc)(in_engine, in_bind, in_obj, &cookie);
			} else {
				if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
					TDOMValue_SetNull(out_val);
					return slim_true;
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
						cookie = HTTPStream_MakeCookiesStringFromScript(http_class, url, TURLString_IsHTTPS(url));
						if (cookie)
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
				str = DOMString_NewTS(cookie);
				TString_Delete(cookie);
				if (str == slim_nil)
					goto no_memory;
				if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
					SLIM_ASSERT(0); /* ugh!; */
					goto no_memory;
				}
				break;
			case SLIM_E_NOTFOUND:
				if (!TDOMValue_SetDOMString(in_engine, out_val, in_bind->fEmptyDOMString)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_false;
				}
				break;
			case SLIM_E_WOULDBLOCK:
				return slim_false;
			case SLIM_E_NOMEM:
				goto no_memory;
			default:
				TDOMValue_SetUndefined(out_val);
				return slim_true;
			}
		} else {
			slim_split_ss ss[3];
			slim_bool has_eol, memory_err;
			TString result_str;
			TStringFormatCookie result_format;
			slim_char *s;

			has_eol = memory_err = slim_false;
			str = TDOMValue_ToDOMString(in_engine, out_val);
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
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (err == SLIM_E_GENERIC) {
			if (in_get) {
				TDOMValue_SetNull(out_val);
			}
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}

		if (in_get) {
			new_val_len = TWWWCanvas_LineCap(canvas, &new_val_s);
			new_val = DOMString_NewSS(new_val_s, new_val_len);
			if (!new_val) {
				TDOMValue_SetNull(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, new_val)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
		} else {
			if (!TDOMValue_IsDOMString(out_val)) {
				return slim_true;
			}
			new_val = TDOMValue_MakeDOMString(in_engine, out_val);
			if (new_val == slim_nil) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
			new_val_s = TDOMString_Lock(new_val);
			new_val_len = TDOMString_Length(new_val);
			TWWWCanvas_SetLineCap(canvas, new_val_s, new_val_len);
			TDOMString_Unlock(new_val);
			TDOMString_Delete(new_val);
		}
		return slim_true;
	}
	if (in_info == SLIM_TOKEN_DOM1A_lineJoin) {
		err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (err == SLIM_E_GENERIC) {
			if (in_get) {
				TDOMValue_SetNull(out_val);
			}
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}

		if (in_get) {
			new_val_len = TWWWCanvas_LineJoin(canvas, &new_val_s);
			new_val = DOMString_NewSS(new_val_s, new_val_len);
			if (!new_val) {
				TDOMValue_SetNull(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, new_val)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
		} else {
			if (!TDOMValue_IsDOMString(out_val)) {
				return slim_true;
			}
			new_val = TDOMValue_MakeDOMString(in_engine, out_val);
			if (new_val == slim_nil) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
			new_val_s = TDOMString_Lock(new_val);
			new_val_len = TDOMString_Length(new_val);
			TWWWCanvas_SetLineJoin(canvas, new_val_s, new_val_len);
			TDOMString_Unlock(new_val);
			TDOMString_Delete(new_val);
		}
		return slim_true;
	}
#endif /* SLIM_CONFIG_USE_CANVAS */

	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
	/*
	 * Getting undefined property should return undefined.
	 * Setting text to non-rewritable attributes should ends silently.
	 */
	if (in_get) {
		TDOMValue_SetUndefined(out_val);
	}
    return slim_true;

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
	TString str;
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

#ifdef CONFIG_USE_COVERITY_OPTIMIZE
		if (out_val)
#else
		if (!out_val)
#endif
			TDOMValue_SetNull(out_val);
		return slim_true;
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
		err = TPageOutline_MakeSerializedHTMLString(outline, tree_pix, slim_pix_nil, flag, &str);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		new_val = DOMString_NewTS(str);
		TString_Delete(str);
		if (!new_val) {
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		if (!TDOMValue_SetNewDOMString(in_engine, out_val, new_val)) {
			SLIM_ASSERT(0); /* ugh!; */
			return slim_false;
		}
		return slim_true;
	} else {
		new_val = TDOMValue_ToDOMString(in_engine, out_val);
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
			if (!includeself && in_objiftype == SLIM_DOM1_IF_HTMLOutputElement) {
				DOMUtil_SetOutputUpdated(in_engine, in_obj);
			}
			return slim_true;
		}
	}
}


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
        HTMLVideoElement         ::width(DOMString_attr)
        Readonly attribute
        ImageData                ::width(long)
    */

	readonly = (in_objiftype == SLIM_DOM1_IF_ImageData);

	if (!out_val) {
		/* check writable or not */
		return slim_true;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_true;
		}
		/* Ugh!: N/A */
		/* ImageData is not yet implemented */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	
	if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
		TScriptEngineClass *engine_class;
		TBrowserPane *pane;
		slim_int width;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		if (in_get) {
			width = pane->fPageLayout.fDocumentWidth;
			if (!TDOMValue_SetInt(in_engine, out_val, width)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			} else {
				return slim_true;
			}
		} else {
			/* N/A */
			return slim_true;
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
					TDOM1AttrInfo_GetAsciiItemName(in_info), slim_true, out_val);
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
			if (!TDOMValue_SetInt(in_engine, out_val, width)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			} else {
				return slim_true;
			}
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
#ifdef SLIM_CONFIG_USE_WEBGL
			DOMUtil_SetWebglSizeFromCanvas(in_engine, in_obj,SLIM_EDITOR_DEFAULT_CANVAS_WIDTH, SLIM_TOKEN_HTAT_width);
#endif
		}
		return slim_true;
#else
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		if (in_get) {
			if (out_val)
				TDOMValue_SetNull(out_val);
		}
		return slim_true;
#endif /* SLIM_CONFIG_USE_CANVAS */
	} 
#ifdef SLIM_CONFIG_USE_HBBTV	
	else if (in_objiftype == SLIM_DOM1_IF_VideoBroadcast) {

		if(in_get) 
		{
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_width, out_val, in_get);
		}
		else 
		{
			slim_bool bFullScreenMode;
			TDOMValue fullscreen_obj;

			OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, SLIM_TKID_DOM1A_fullScreen, &fullscreen_obj);
			bFullScreenMode = TDOMValue_GetBool(&fullscreen_obj);

			if(!bFullScreenMode) {
				DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_width, out_val, in_get);
			}
		}

		return slim_true;
	} 
#endif	
	else {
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
		return slim_true;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, error */
			return slim_true;
		}
		/* Ugh!: N/A */
		/* ImageData is not yet implemented */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		TDOMValue_SetNull(out_val);
		return slim_true;
	}

	if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
		TScriptEngineClass *engine_class;
		TBrowserPane *pane;
		slim_int height;

		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		if (in_get) {
			height = pane->fPageLayout.fDocumentHeight;
			if (!TDOMValue_SetInt(in_engine, out_val, height)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			} else {
				return slim_true;
			}
		} else {
			/* N/A */
			return slim_true;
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
					TDOM1AttrInfo_GetAsciiItemName(in_info), slim_false, out_val);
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
			if (!TDOMValue_SetInt(in_engine, out_val, height)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			} else {
				return slim_true;
			}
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
#ifdef SLIM_CONFIG_USE_WEBGL
			DOMUtil_SetWebglSizeFromCanvas(in_engine, in_obj,SLIM_EDITOR_DEFAULT_CANVAS_HEIGHT, SLIM_TOKEN_HTAT_height);
#endif
		}
		return slim_true;
#else
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		if (in_get) {
			if (out_val)
				TDOMValue_SetUndefined(out_val);
		}
		return slim_true;
#endif /* SLIM_CONFIG_USE_CANVAS */
	}
#ifdef SLIM_CONFIG_USE_HBBTV	
	else if (in_objiftype == SLIM_DOM1_IF_VideoBroadcast) {

		if(in_get) 
		{
			DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_height, out_val, in_get);
		}
		else 
		{
			slim_bool bFullScreenMode;
			TDOMValue fullscreen_obj;

			OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, SLIM_TKID_DOM1A_fullScreen, &fullscreen_obj);
			bFullScreenMode = TDOMValue_GetBool(&fullscreen_obj);

			if(!bFullScreenMode) {
				DOMUtil_GetSetAttributeInt2(in_engine, in_obj, SLIM_TOKEN_HTAT_height, out_val, in_get);
			}
		}

		return slim_true;
	}
#endif
	else {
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
        HTMLAppletElement        ::alt, object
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
        HTMLInputElement         ::accept, accessKey, alt, min,
                                   pattern, placeholder, step
        HTMLIsIndexElement       ::prompt
        HTMLLabelElement         ::accessKey
        HTMLLegendElement        ::accessKey
        HTMLLinkElement          ::charset, hreflang, media, rel, rev
        HTMLMetaElement          ::content, scheme
        HTMLModElement           ::cite, dateTime
        HTMLObjectElement        ::border, codeType, standby
        HTMLOptGroupElement      ::label
        HTMLOptionElement        ::label
        HTMLQuoteElement         ::cite
        HTMLScriptElement        ::charset
        HTMLSourceElement        ::media
        HTMLStyleElement         ::media
        HTMLTableCellElement     ::abbr, axis, bgColor, headers, scope
        HTMLTableElement         ::bgColor, border, cellPadding, cellSpacing, summary
        HTMLTableRowElement      ::bgColor
        HTMLTextAreaElement      ::accessKey, placeholder
        HTMLTimeElement          ::dateTime
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLDocument) {
		/* document -> body */
		err = DOMUtil_SearchNodeFromHere(in_engine, in_obj, SLIM_DOM_TRAVERSE_MODE_TAG,
										 HTMLElementInfo_GetItemName(SLIM_TKID_HTEL_body), HTMLElementInfo_GetItemNameLen(SLIM_TKID_HTEL_body), slim_nil, 0, &body);
		if (err != SLIM_E_OK)
			return slim_false;
		if (TDOMObj_IsNil(body)) {
			SLIM_ASSERT(out_val != slim_nil);
			TDOMValue_SetUndefined(out_val);
			return slim_true;
		}
		if (in_info == SLIM_TOKEN_DOM1A_fgColor) {
			/* body.text */
			DOMUtil_GetSetAttributeColor2(in_engine, body, SLIM_TOKEN_HTAT_text, out_val, in_get);
		} else if (in_info == SLIM_TOKEN_DOM1A_bgColor) {
			/* body.bgColor */
			DOMUtil_GetSetAttributeColor2(in_engine, body, SLIM_TOKEN_HTAT_bgcolor, out_val, in_get);
		} else if (in_info == SLIM_TOKEN_DOM1A_alinkColor || in_info == SLIM_TOKEN_DOM1A_linkColor || in_info == SLIM_TOKEN_DOM1A_vlinkColor) {
			/* document.{alink,link,vlink}Color = body.{aLink,link,vLink} */
			if (in_info == SLIM_TOKEN_DOM1A_alinkColor)
				attr_name =  SLIM_T("alink");
			else if (in_info == SLIM_TOKEN_DOM1A_linkColor)
				attr_name =  SLIM_T("link");
			else
				attr_name =  SLIM_T("vlink");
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
	} else if (in_info == SLIM_TOKEN_DOM1A_charset) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_charset, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_pattern) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_pattern, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_min) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_min, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_placeholder) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_placeholder, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_dateTime) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_datetime, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_info == SLIM_TOKEN_DOM1A_label && in_objiftype == SLIM_DOM1_IF_HTMLOptionElement) {
		DOMUtil_GetSetInputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
		return slim_true;
	} else {
		if (!in_get) {
			if (in_info == SLIM_TOKEN_DOM1A_coords) {
				err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_coords->fBase, out_val);
				if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
					return slim_false;
			}
// FIX #0218836 -s
			else if (in_info == SLIM_TOKEN_DOM1A_accessKey) {
				err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, &SLIM_TOKEN_HTAT_accesskey->fBase, out_val);
				if (err != SLIM_E_NOTSUPPORTED && err != SLIM_E_OK)
					return slim_false;
			}
// FIX #0218836 -e
		}
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
	}
    return slim_true;
}

slim_bool
DOM1_RWAttr_DOMString_attr_vl(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    slim_int err = SLIM_E_OK;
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
        HTMLMediaElement         ::preload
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

	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
		{
			TOIPFInstanceID *instanceId;
			MP_E mp_err = MP_E_NOMEM;
			slim_int slim_err = SLIM_E_NOMEM;
			TDOMString value_domstring;
			MPString value_string;
			slim_char* value_chars;
			
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
			slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
			slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if (slim_err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			} else if (slim_err != SLIM_E_OK) {
				/* other errors... */
				TDOMValue_SetNull(out_val);
				return slim_true;
			} else if (instanceId->fUserData == slim_nil) {
				/* null userData */
				TDOMValue_SetNull(out_val);
				return slim_true;
			}


			if (!in_get) {
				value_domstring = TDOMValue_ToDOMString(in_engine, out_val);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
				if(!value_domstring) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
#endif

				value_chars = TDOMString_Lock(value_domstring);
				if (!value_chars) {
					/* mp_err = SLIM_E_NOMEM; */
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			}

			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_preload);
			if (in_get) {
				/* GETTER */
				mp_err = MP_GetPreloadPeer(instanceId, &value_string); /* ZK_IN_PROGRESS */
			} else {
				/* SETTER */
				mp_err = MP_SetPreloadPeer(instanceId, value_chars); /* ZK_IN_PROGRESS */
			}

			switch (mp_err) {
			case MP_E_OK:
				if (in_get) {
					if (value_string == slim_nil) {
						/* # TDOMValue_SetUndefined(&domvalue); */
						TDOMValue_SetNull(out_val);
						return slim_true;
					} else {
						value_domstring = DOMString_NewTS(((TString) value_string));
						TString_Delete(value_string); /* FROM PEER */
					}
					
					if (!value_domstring) {
						TScriptEngine_SetMemoryError(in_engine);
						break;
					}

					TDOMValue_SetNewDOMString(in_engine, out_val, value_domstring);
					/* ? del value_domstring ? */
				} else {
					TDOMString_Unlock(value_domstring);
					/* OLD CODE */
					err = DOMUtil_SetElementAttribute(in_engine, in_obj, SLIM_xxML_HTML, (TToken*)SLIM_TOKEN_HTAT_preload, out_val);
					SLIM_ASSERT(err != SLIM_E_NOTSUPPORTED);
					if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
						DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_true);
					}
				}
				return slim_true;
				break;
			case MP_E_INVALID_VALUE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
				break;
			case MP_E_INVALID_STATE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
				break;
			default:
				TScriptEngine_SetMemoryError(in_engine);
				break;
			} /* end of switch */
			return slim_false;

		}
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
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
	} /* end of switch */

	DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_true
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
		AVControl                ::data(DOMString)
        CharacterData            ::data(DOMString) (raises DOMException on setting) (raises DOMException on retrieval)
        HTMLObjectElement        ::data(DOMString_uri)
        ProcessingInstruction    ::data(DOMString) (raises DOMException on setting)
        Readonly attribute
        ImageData                ::data(int)
    */
#ifdef SLIM_CONFIG_USE_HBBTV
    if (in_objiftype == SLIM_DOM1_IF_AVControl) {
		if (!out_val) {
			return slim_true;
		}
		if (in_get) {
			return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		} else {
			return OIPFAVControlPrototype_Set(in_engine, in_obj, in_info->fBase.fID, out_val);
		}
    }
#endif
	readonly = (in_objiftype == SLIM_DOM1_IF_ImageData);

	if (!out_val) {
		/* check writable or not */
		return slim_true;
	}

	if (readonly) {
		if (!in_get) {
			/* readonly and put, putting ends with no side effect and no error */
			return slim_true;
		}
		/* Ugh!: N/A */
		/* ImageData is not yet implemented */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		TDOMValue_SetNull(out_val);
		return slim_true;
	}

	if (DOMBind_IsInherit(in_bind->fClass, SLIM_DOM1_IF_CharacterData, in_objiftype) ||
		(in_objiftype == SLIM_DOM1_IF_ProcessingInstruction)) {
		return DOM1_RWAttr_DOMString_nodeValue(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
	}
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
		return DOMUtil_GetSetObjectDataAttr(in_engine, in_bind, in_obj, out_val, in_get);
	}
#else /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
	if (in_get) {
		if (in_objiftype == SLIM_DOM1_IF_HTMLObjectElement) {
			return DOM1_RWAttr_DOMString_uri(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
		}
	}
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */
    /* Ugh!: N/A */
	/* Setting HTMLObjectElement's data is not yet supported */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
#ifdef STB_PATCHES_223
	/* out_val should be set anyway bug 2707*/
	TDOMValue_SetUndefined(out_val);
#endif    
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_defaultValue(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;
    SLIM_ENTER(DOM1_RWAttr_DOMString_defaultValue);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_defaultValue"));
    /* 
        Read & Write attribute
        HTMLInputElement         ::defaultValue(DOMString_cnAttrValue)
		HTMLOutputElement        ::defaultValue(DOMString_cnAttrValue)
        HTMLTextAreaElement      ::defaultValue(DOMString)
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) {
		DOMUtil_GetSetInputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLOutputElement) {
		err = DOMUtil_GetSetOutputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
		if (err == SLIM_E_GENERIC) {
			TScriptEngine_SetFatalError(in_engine);
			return slim_false;
		} else if (err == SLIM_E_WOULDBLOCK) {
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
DOM1_RWAttr_DOMString_float_max(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;

    SLIM_ENTER(DOM1_RWAttr_DOMString_float_max);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_DOMString_float_max"));
    /* 
        Read & Write attribute
        HTMLInputElement         ::max(DOMString_attr)
        HTMLProgressElement      ::max(float)
    */

	if (in_objiftype == SLIM_DOM1_IF_HTMLInputElement) {
		DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_max, out_val, in_get, slim_false);
		return slim_true;
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLProgressElement) {
		err = DOMUtil_GetSetProgMax(in_engine, in_obj, in_objiftype, out_val, in_get);
		if (err == SLIM_E_NOMEM)
			return slim_false;
		return slim_true;
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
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
			return TDOMValue_SetReservedForFutureUse(in_engine, out_val); /* ugh!; correct ? */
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
		HTMLAreaElement          ::hash, host, hostname, pathname, port,
								   protocol, search
    */

	if ((in_objiftype == SLIM_DOM1_IF_HTMLAnchorElement) || (in_objiftype == SLIM_DOM1_IF_HTMLAreaElement)) {
		err = TScriptEngine_MakeAnchorHrefURL(in_engine, in_obj, &url);
		if (err != SLIM_E_OK)
			return slim_false;
		new_url = TScriptEngine_SetGetURL(in_engine, in_bind->fClass, TDOM1AttrInfo_GetAsciiItemName(in_info), url, slim_nil, out_val, in_get);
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
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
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
DOM1_RWAttr_DOMString_float_long_value(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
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
        HTMLOutputElement        ::value(DOMString)
        HTMLParamElement         ::value(DOMString_attr)
        HTMLProgressElement      ::value(float)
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
		DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLLIElement) {
		/* number value of attribute */
		/* Ugh!: not live */
		DOMUtil_GetSetAttributeInt(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get);
	} else if ((in_objiftype == SLIM_DOM1_IF_HTMLInputElement) ||
			   (in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) ||
			   (in_objiftype == SLIM_DOM1_IF_HTMLButtonElement) ||
			   (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement)) {
		DOMUtil_GetSetInputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLSelectElement) {
		DOMUtil_GetSetSelectValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLOutputElement) {
		err = DOMUtil_GetSetOutputValue(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
		if (err == SLIM_E_GENERIC) {
			TScriptEngine_SetFatalError(in_engine);
			return slim_false;
		} else if (err == SLIM_E_WOULDBLOCK) {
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
	} else if (in_objiftype == SLIM_DOM1_IF_HTMLProgressElement) {
		err = DOMUtil_GetSetProgValue(in_engine, in_obj, in_objiftype, out_val, in_get);
		if (err != SLIM_E_OK) {
			if (err == SLIM_E_NOMEM)
				return slim_false;
		}
	} else {
		/* Ugh!: Select N/A */
	    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
		if (in_get) {
			if (out_val)
				TDOMValue_SetNull(out_val);
		}
		return slim_true;
	}
	return slim_true;
}


slim_bool
DOM1_RWAttr_DOMString_nodeValue(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TDOMString new_val;
	slim_int err;

    SLIM_ENTER(DOM1_RWAttr_DOMString_nodeValue);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_DOMString_nodeValue"));
    /* 
        Read & Write attribute
        Node                     ::nodeValue (raises DOMException on setting) (raises DOMException on retrieval)
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);

	if (in_get) {
		TDOMString str;
		TPageOutline *outline;
		TOutlineItem *item;
		slim_char *s;
		slim_int off, len;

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
			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				TDOMValue_SetNull(out_val);
				return slim_true;
			}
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

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				TDOMValue_SetNull(out_val);
				return slim_true;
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
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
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
			TInvokerInfo invoker;

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix))
				return slim_false;
			new_val = TDOMValue_ToDOMString(in_engine, out_val);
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

			if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
				return slim_false;
			}
			new_val = TDOMValue_ToDOMString(in_engine, out_val);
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
		default:
			/* cannot be writable */
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
			return slim_true;
		}
	}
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
		if (in_objiftype == SLIM_DOM1_IF_HTMLStyleElement) {
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj,  SLIM_TOKEN_HTAT_title, out_val, in_get, slim_false);
			return slim_true;
		}
		DOMUtil_GetSetAttributeStr(in_engine, in_obj,  TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);
		return slim_true;
	} else {
		TScriptEngineClass *engine_class;
		TBrowserPane *pane;
		slim_int err;
		
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			if (in_get) {
				if (out_val)
					TDOMValue_SetNull(out_val);
			}
			return slim_true;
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
	TDOMString uri;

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
        HTMLMediaElement         ::src
        HTMLObjectElement        ::codeBase, useMap, data
        HTMLScriptElement        ::src
        HTMLSourceElement        ::src
        HTMLVideoElement         ::poster
    */
	if (in_info == SLIM_TOKEN_DOM1A_src) {
		if (in_objiftype == SLIM_DOM1_IF_HTMLScriptElement) {
			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_src);
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_src, out_val, in_get, slim_false);
			return slim_true;
		}


#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
		if (in_objiftype == SLIM_DOM1_IF_HTMLSourceElement || in_objiftype == SLIM_DOM1_IF_HTMLVideoElement || in_objiftype == SLIM_DOM1_IF_HTMLAudioElement )
		{
			DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_src, out_val, in_get, slim_false);	
			if (!in_get){
				
				TDOMString dom_str = slim_nil;

				slim_char* url = slim_nil;
				dom_str = TDOMValue_MakeDOMString(in_engine, out_val);
				url = TDOMString_Locate(dom_str);
				
				SetSrcFromSourceElement(in_engine, in_obj, url);
			}
			//convert out_val to slim_char* check in_get
		}

#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */


		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_src, out_val, in_get, slim_false);
		return slim_true;
#ifdef SLIM_CONFIG_USE_MEDIA
	} else if (in_info == SLIM_TOKEN_DOM1A_poster) {
		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_poster, out_val, in_get, slim_false);
		return slim_true;
#endif /* SLIM_CONFIG_USE_MEDIA */
	} else if (in_info == SLIM_TOKEN_DOM1A_data) {
		SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_HTMLObjectElement);
		DOMUtil_GetSetAttributeURL2(in_engine, in_obj, SLIM_TOKEN_HTAT_data, out_val, in_get, slim_false);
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
			}
		}
		uri = DOMUtil_GetSetAttributeStr(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get, slim_false);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE
		if(uri && !out_val)
			TDOMString_Delete(uri);
#endif

		return (in_get)? (uri != slim_nil) : slim_true;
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

		/* if document.body is written in html prior to the <body></body>, body attr can not be gotten.
		when we can not get it, just return Null and slim_true to 
		advoid infinite loop at jsbFBindObject_DOMAttrCommon_Get() */
		if(out_val != slim_nil) {
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	}
	
	/* Ugh!: N/A */
	/* cannot be writable */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM1AttrInfo_GetItemName(in_info));
	if (out_val != slim_nil) {
		TDOMValue_SetNull(out_val);
	}
	return slim_true;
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
	} else {
		return slim_true;
	}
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
	} else {
		return slim_true;
	}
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
    return slim_true;
}


slim_bool
DOM1_RWAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    /* TOIPFInstanceID *instanceId; */
    slim_int err = SLIM_E_OK;

    SLIM_ENTER(DOM1_RWAttr_boolean);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM1AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM1_RWAttr_boolean"));
    /* 
        Read & Write attribute
		AVControl                ::persist
        HTMLInputElement         ::checked, defaultChecked
        ---HTMLMediaElement         ::muted---
        HTMLOptionElement        ::defaultSelected
        HTMLOptionElement        ::selected
		VideoBroadcast           ::fullScreen
    */

	switch (in_objiftype) {
/*!!! muted transferred to  attribute_exist */
	default:


#ifdef SLIM_CONFIG_USE_HBBTV
		if (in_objiftype == SLIM_DOM1_IF_AVControl) {
			if (!out_val) {
				return slim_true;
			}
			if (in_get) {
				return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
			} else {
				return OIPFAVControlPrototype_Set(in_engine, in_obj, in_info->fBase.fID, out_val);
			}
		} else if (in_objiftype == SLIM_DOM1_IF_VideoBroadcast) {
			if (in_get) {
				return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
			} else {
				TDOMValue_SetNull(out_val);
		return slim_false;
			}
		} else 
	#endif		
			if (in_objiftype == SLIM_DOM1_IF_HTMLInputElement) {
			DOMUtil_GetSetInputChecked(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
		} else if (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement) {
			DOMUtil_GetSetOptionSelected(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	/*#ifdef SLIM_CONFIG_USE_MEDIA
		} else if (in_objiftype == SLIM_DOM1_IF_HTMLVideoElement || in_objiftype == SLIM_DOM1_IF_HTMLAudioElement) {
			MIFuncs *mi;
			slim_opaque userdata;
			slim_int err;
			slim_bool val;
			MP_E mp_err;
			
			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_muted);
			if (in_get) {
				err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
			if (err == SLIM_E_WOULDBLOCK){
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			} else if (err != SLIM_E_OK) {
					TDOMValue_SetNull(out_val);
				return slim_true;
			}
				if (instanceId->fUserData)
					val = MP_IsMutedPeer(instanceId->fUserData);
				TDOMValue_SetBool(out_val, val);
			} else {
				val = TDOMValue_ToBoolean(out_val);
				mp_err = MP_SetMutePeer(instanceId->fUserData, val);
				if (mp_err != MP_E_OK) {
					SLIM_ASSERT(mp_err == MP_E_NOMEM);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			}
			return slim_true;
	#endif /* SLIM_CONFIG_USE_MEDIA */
		} else {
			SLIM_ASSERT(slim_false);
		}
	} /* end of switch */
	return slim_true;
}

slim_bool
DOM1_RWAttr_boolean_disabled(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int err;
	TPageDepot *depot;
	slim_pix input_pix;
	TScriptEngineClass *engine_class;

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

	if (in_objiftype == SLIM_DOM1_IF_HTMLOptionElement) {
		DOMUtil_GetSetOptionDisabled(in_engine, in_obj, in_objiftype, &in_info->fBase, out_val, in_get);
	} else {
		DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, SLIM_TOKEN_HTAT_disabled, out_val, in_get);
	}

	if (in_get) {
		return slim_true;
	}
	if (in_objiftype == SLIM_DOM1_IF_HTMLInputElement ||
		in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement) {
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_WOULDBLOCK);
			TScriptEngine_WouldBlock(in_engine);
		} else if (input_pix != slim_pix_nil) {
			/* ToDo: Check SLIM_E_NOMEM after merge 0260927 */
			TPageDepot_CheckInputValidity(depot, input_pix);
		}
	}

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
        HTMLInputElement         ::autofocus, readOnly, required
        HTMLMediaElement         ::autoplay, controls, loop, muted
        HTMLMenuElement          ::compact
        HTMLOListElement         ::compact
        HTMLObjectElement        ::declare
        HTMLScriptElement        ::defer
        HTMLSelectElement        ::multiple
        HTMLTableCellElement     ::noWrap
        HTMLTextAreaElement      ::autofocus, readOnly, required
        HTMLTimeElement          ::pubDate
        HTMLUListElement         ::compact
    */

	switch(in_info->fBase.fID) {
	case SLIM_TKID_DOM1A_readOnly:
		attr_info = SLIM_TOKEN_HTAT_readonly;
		break;
	case SLIM_TKID_DOM1A_required:
		attr_info = SLIM_TOKEN_HTAT_required;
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
	case SLIM_TKID_DOM1A_autofocus:
		attr_info = SLIM_TOKEN_HTAT_autofocus;
		break;
	case SLIM_TKID_DOM1A_pubDate:
		attr_info = SLIM_TOKEN_HTAT_pubdate;
		break;
	default:
		SLIM_ASSERT(slim_false);
		attr_info = slim_nil;
		break;
	}

	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
		{
			TOIPFInstanceID *instanceId;
			MP_E mp_err = MP_E_NOMEM;
			slim_int slim_err = SLIM_E_NOMEM;
			slim_bool value_bool;
			
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
			slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
			slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if (slim_err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			} else if (slim_err != SLIM_E_OK) {
				/* other errors... */
				TDOMValue_SetNull(out_val);
				return slim_true;
			} else if (instanceId->fUserData == slim_nil) {
				/* null userData */
				TDOMValue_SetNull(out_val);
				return slim_true;
			}
			
			if (!in_get) {
				value_bool = TDOMValue_ToBoolean(out_val);
			}

			/* implements of properties */
			if (in_info == SLIM_TOKEN_DOM1A_autoplay) {
				if (in_get) {
					/* GETTER */
					mp_err = MP_IsAutoplayPeer(instanceId, &value_bool); /* ZK_IN_PROGRESS */
				} else {
					/* SETTER */
					mp_err = MP_SetAutoplayPeer(instanceId, value_bool); /* ZK_IN_PROGRESS */
				}				
			} else if (in_info == SLIM_TOKEN_DOM1A_loop) {
				if (in_get) {
					/* GETTER */
					mp_err = MP_IsLoopPeer(instanceId, &value_bool); /* ZK_IN_PROGRESS */
				} else {
					/* SETTER */
					mp_err = MP_SetLoopPeer(instanceId, value_bool); /* ZK_IN_PROGRESS */
				}
			} else if (in_info == SLIM_TOKEN_DOM1A_controls) {
				if (in_get) {
					/* GETTER */
					mp_err = MP_IsControlsPeer(instanceId, &value_bool); /* ZK_IN_PROGRESS */
				} else {
					/* SETTER */
					mp_err = MP_SetControlsPeer(instanceId, value_bool); /* ZK_IN_PROGRESS */
				}
			}else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_muted);
				if (in_get) {
					/* GETTER */
					mp_err = MP_IsMutedPeer(instanceId, &value_bool); /* ZK_IN_PROGRESS */
				} else {
					/* SETTER */
					mp_err = MP_SetMutedPeer(instanceId, value_bool); /* ZK_IN_PROGRESS */
				}
			}

			
			switch (mp_err) {
			case MP_E_OK:
				if (in_get) {
					TDOMValue_SetBool(out_val, value_bool);
				}
				return slim_true;
				break;
			case MP_E_INVALID_VALUE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
				break;
			case MP_E_INVALID_STATE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
				break;
			default:
				TScriptEngine_SetMemoryError(in_engine);
				break;
			} /* end of switch */
			return slim_false;
		}
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
		if (attr_info) {
	 		DOMUtil_GetSetAttributeExistence2(in_engine, in_obj, attr_info, out_val, in_get);

			/* ---in this place we redirecting to implementation the same attr. when obiect is building--- (we can't redirect couse we've no where) */

			if (in_info->fBase.fID == SLIM_TKID_DOM1A_readOnly || in_info->fBase.fID == SLIM_TKID_DOM1A_required) {
				slim_int err;
				TPageDepot *depot;
				slim_pix input_pix;
				TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
				err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
				if (err != SLIM_E_OK) {
					SLIM_ASSERT(err == SLIM_E_WOULDBLOCK);
					TScriptEngine_WouldBlock(in_engine);
					return slim_true;
				}
				if (input_pix != slim_pix_nil) {
					/* ToDo: Check SLIM_E_NOMEM after merge 0260927 */
					SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_HTMLInputElement || in_objiftype == SLIM_DOM1_IF_HTMLTextAreaElement);
					TPageDepot_CheckInputValidity(depot, input_pix);
				}
			}
		}
	} /* end of switch */

	return slim_true;
}

slim_bool
DOM1_RWAttr_float(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM1_RWAttr_float);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_float"));
    /* 
        Read & Write attribute
        CanvasRenderingContext2D ::globalAlpha, lineWidth, miterLimit, shadowBlur, shadowOffsetX,
                                   shadowOffsetY
        HTMLMediaElement         ::currentTime, defaultPlaybackRate, playbackRate, volume
    */

	switch (in_objiftype) {
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_DOM1_IF_CanvasRenderingContext2D:
	{
		TWWWCanvas canvas;
		slim_double value;
		slim_int err;
		
		if (in_info == SLIM_TOKEN_DOM1A_shadowBlur ||
			in_info == SLIM_TOKEN_DOM1A_shadowOffsetX ||
			in_info == SLIM_TOKEN_DOM1A_shadowOffsetY) {
			/* not supported */
			/* Ugh!: N/A */
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
			/*
			 * Getting undefined property should return undefined.
			 */
			if (in_get) {
				TDOMValue_SetUndefined(out_val);
			}
			return slim_true;
		}

		err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (err == SLIM_E_GENERIC) {
			if (in_get) {
				TDOMValue_SetNull(out_val);
			}
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}

		if (in_info == SLIM_TOKEN_DOM1A_globalAlpha) {
			if (in_get) {
				value = TWWWCanvas_GlobalAlpha(canvas);
				if (!TDOMValue_SetDouble(in_engine, out_val, value)) {
					TDOMValue_SetNull(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			} else {
				if (!TDOMValue_ToNumber(out_val, in_engine, out_val)) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				if (TDOMValue_IsFinite(out_val)) {
					value = TDOMValue_ToDouble(out_val);
					TWWWCanvas_SetGlobalAlpha(canvas, value);
				}
			}
			return slim_true;
		} else if (in_info == SLIM_TOKEN_DOM1A_lineWidth) {
			if (in_get) {
				value = TWWWCanvas_LineWidth(canvas);
				if (!TDOMValue_SetDouble(in_engine, out_val, value)) {
					TDOMValue_SetNull(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			} else {
				if (!TDOMValue_ToNumber(out_val, in_engine, out_val)) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				if (TDOMValue_IsFinite(out_val)) {
					value = TDOMValue_ToDouble(out_val);
					TWWWCanvas_SetLineWidth(canvas, value);
				}
			}
			return slim_true;
		} else if (in_info == SLIM_TOKEN_DOM1A_miterLimit) {
			if (in_get) {
				value = TWWWCanvas_MiterLimit(canvas);
				if (!TDOMValue_SetDouble(in_engine, out_val, value)) {
					TDOMValue_SetNull(out_val);
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
			} else {
				if (!TDOMValue_ToNumber(out_val, in_engine, out_val)) {
					TScriptEngine_SetMemoryError(in_engine);
					return slim_false;
				}
				if (TDOMValue_IsFinite(out_val)) {
					value = TDOMValue_ToDouble(out_val);
					TWWWCanvas_SetMiterLimit(canvas, value);
				}
			}
			return slim_true;
		}
		break;
	}
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_NOMEM;
		slim_int slim_err = SLIM_E_NOMEM;
		slim_double value_double = 0;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId); 
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return slim_false;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TDOMValue_SetNull(out_val);
			return slim_true;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
		
		if(!in_get) {
			/* Verity double numbering */
			if (!TDOMValue_ToNumber(out_val, in_engine, out_val)) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			if (TDOMValue_IsFinite(out_val)) {
				value_double = TDOMValue_ToDouble(out_val);
			}

		}

		/* implements of properties */
		if (in_info == SLIM_TOKEN_DOM1A_currentTime) {
			if(in_get) {
				/* GETTER */
				mp_err = MP_GetCurrentTimePeer(instanceId, &value_double);
			} else {
				/* SETTER */
				mp_err = MP_SetCurrentTimePeer(instanceId, value_double);
			}
		} else if (in_info == SLIM_TOKEN_DOM1A_defaultPlaybackRate) {
			if(in_get) {
				/* GETTER */
				mp_err = MP_GetDefaultPlaybackRatePeer(instanceId, &value_double);
			} else {
				/* SETTER */
				mp_err = MP_SetDefaultPlaybackRatePeer(instanceId, value_double);
			}
		} else if (in_info == SLIM_TOKEN_DOM1A_playbackRate) {
			if(in_get) {
				/* GETTER */
				mp_err = MP_GetPlaybackRatePeer(instanceId, &value_double);
			} else {
				/* SETTER */
				mp_err = MP_SetPlaybackRatePeer(instanceId, value_double);
			}
		} else { SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_volume);
			if(in_get) {
				/* GETTER */
				mp_err = MP_GetVolumePeer(instanceId, &value_double);
			} else {
				/* SETTER */
				mp_err = MP_SetVolumePeer(instanceId, value_double);
			}
		}

		switch (mp_err) {
		case MP_E_OK:
			if (in_get) {
				TDOMValue_SetDouble(in_engine, out_val, value_double);
			}
			return slim_true;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
		}
		return slim_false;
		break;
	}
#endif /* SLIM_CONFIG_USE_MEDIA */
	default:
	{
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		if (in_get) {
			if (out_val)
				TDOMValue_SetNull(out_val);
		}
		return slim_true;
		break;
	}
	} /* end of switch */
	return slim_true;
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
#ifdef SLIM_CONFIG_USE_HBBTV
	else if (in_objiftype == SLIM_DOM1_IF_AVControl) {
		if (!out_val) {
			return slim_true;
		}
		if (in_get) {
			return OIPFAVControlPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		} else {
			return OIPFAVControlPrototype_Set(in_engine, in_obj, in_info->fBase.fID, out_val);
		}
	} else if (in_objiftype == SLIM_DOM1_IF_VideoBroadcast) {
		if (!out_val) {
			return slim_true;
		}
		if (in_get) {
			return OIPFVideoBroadcastPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		} else {
			return OIPFVideoBroadcastPrototype_Set(in_engine, in_obj, in_info->fBase.fID, out_val);
		}
	}
#endif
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
        HTMLDivElement           ::tabIndex
        HTMLButtonElement        ::tabIndex
        HTMLImageElement         ::hspace, vspace
        HTMLInputElement         ::maxLength, tabIndex
        HTMLOListElement         ::start
        HTMLObjectElement        ::hspace, tabIndex, vspace
        HTMLSelectElement        ::tabIndex
        HTMLTableCellElement     ::colSpan, rowSpan
        HTMLTableColElement      ::span
        HTMLTextAreaElement      ::tabIndex
        TimeRanges               ::start (raises in unsigned long index on setting)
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
		DOMUtil_GetSetAttributeInt(in_engine, in_obj, TDOM1AttrInfo_GetAsciiItemName(in_info), out_val, in_get);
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
		if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
			TDOMValue_SetNull(out_val);
			return slim_true;
		}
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
			if (!TDOMValue_SetInt(in_engine, out_val, index)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			} else {
				return slim_true;
			}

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
					if (!TDOMValue_SetInt(in_engine, out_val, index)) {
						TDOMValue_SetNull(out_val);
						return slim_false;
					} else {
						return slim_true;
					}
				}
			}
		}
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	} else {
		return slim_true;
	}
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
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		if (in_get) {
			if (out_val)
				TDOMValue_SetNull(out_val);
		}
		return slim_true;
	}
	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if ((editor == slim_nil) && (element_pix != slim_pix_nil)) {
		return slim_false;
	}
	if (editor != slim_nil && in_objiftype == SLIM_DOM1_IF_HTMLHtmlElement)
		element_pix = editor->fElementRoot;
	if (in_get) {
		if (!TDOMValue_SetInt(in_engine, out_val, 0)) {
			TDOMValue_SetNull(out_val);
			return slim_false;
		}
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
			if (!TDOMValue_SetInt(in_engine, out_val, r.fX)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		} else {
			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM1A_scrollTop);
			if (!TDOMValue_SetInt(in_engine, out_val, r.fY)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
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
		if (!TDOMValue_ToInt32(out_val, in_engine, &val)) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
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
	{SLIM_PAGEEVENT_TYPEID_ABORT, SLIM_TKID_DOM1A_onabort},
	{SLIM_PAGEEVENT_TYPEID_BLUR, SLIM_TKID_DOM1A_onblur},
	{SLIM_PAGEEVENT_TYPEID_CANPLAY, SLIM_TKID_DOM1A_oncanplay},
	{SLIM_PAGEEVENT_TYPEID_CANPLAYTHROUGH, SLIM_TKID_DOM1A_oncanplaythrough},
	{SLIM_PAGEEVENT_TYPEID_CHANGE, SLIM_TKID_DOM1A_onchange},
	{SLIM_PAGEEVENT_TYPEID_CLICK, SLIM_TKID_DOM1A_onclick},
	{SLIM_PAGEEVENT_TYPEID_CONTEXTMENU, SLIM_TKID_DOM1A_oncontextmenu},
	{SLIM_PAGEEVENT_TYPEID_DBLCLICK, SLIM_TKID_DOM1A_ondblclick},
	{SLIM_PAGEEVENT_TYPEID_DURATIONCHANGE, SLIM_TKID_DOM1A_ondurationchange},
	{SLIM_PAGEEVENT_TYPEID_EMPTIED, SLIM_TKID_DOM1A_onemptied},
	{SLIM_PAGEEVENT_TYPEID_ENDED, SLIM_TKID_DOM1A_onended},
	{SLIM_PAGEEVENT_TYPEID_ERROR, SLIM_TKID_DOM1A_onerror},
	{SLIM_PAGEEVENT_TYPEID_FOCUS, SLIM_TKID_DOM1A_onfocus},
	{SLIM_PAGEEVENT_TYPEID_KEYDOWN, SLIM_TKID_DOM1A_onkeydown},
	{SLIM_PAGEEVENT_TYPEID_KEYPRESS, SLIM_TKID_DOM1A_onkeypress},
	{SLIM_PAGEEVENT_TYPEID_KEYUP, SLIM_TKID_DOM1A_onkeyup},
	{SLIM_PAGEEVENT_TYPEID_LOAD, SLIM_TKID_DOM1A_onload},
	{SLIM_PAGEEVENT_TYPEID_LOADEDDATA, SLIM_TKID_DOM1A_onloadeddata},
	{SLIM_PAGEEVENT_TYPEID_LOADEDMETADATA, SLIM_TKID_DOM1A_onloadedmetadata},
	{SLIM_PAGEEVENT_TYPEID_LOADSTART, SLIM_TKID_DOM1A_onloadstart},
	{SLIM_PAGEEVENT_TYPEID_MOUSEDOWN, SLIM_TKID_DOM1A_onmousedown},
	{SLIM_PAGEEVENT_TYPEID_MOUSEMOVE, SLIM_TKID_DOM1A_onmousemove},
	{SLIM_PAGEEVENT_TYPEID_MOUSEOUT, SLIM_TKID_DOM1A_onmouseout},
	{SLIM_PAGEEVENT_TYPEID_MOUSEOVER, SLIM_TKID_DOM1A_onmouseover},
	{SLIM_PAGEEVENT_TYPEID_MOUSEUP, SLIM_TKID_DOM1A_onmouseup},
	{SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL, SLIM_TKID_DOM1A_onmousewheel},
	{SLIM_PAGEEVENT_TYPEID_PAUSE, SLIM_TKID_DOM1A_onpause},
	{SLIM_PAGEEVENT_TYPEID_PLAY, SLIM_TKID_DOM1A_onplay},
	{SLIM_PAGEEVENT_TYPEID_PLAYING, SLIM_TKID_DOM1A_onplaying},
	{SLIM_PAGEEVENT_TYPEID_POPSTATE, SLIM_TKID_DOM1A_onpopstate},
	{SLIM_PAGEEVENT_TYPEID_PROGRESS, SLIM_TKID_DOM1A_onprogress},
	{SLIM_PAGEEVENT_TYPEID_RATECHANGE, SLIM_TKID_DOM1A_onratechange},
	{SLIM_PAGEEVENT_TYPEID_RESET, SLIM_TKID_DOM1A_onreset},
	{SLIM_PAGEEVENT_TYPEID_SCROLL, SLIM_TKID_DOM1A_onscroll},
	{SLIM_PAGEEVENT_TYPEID_SEEKED, SLIM_TKID_DOM1A_onseeked},
	{SLIM_PAGEEVENT_TYPEID_SEEKING, SLIM_TKID_DOM1A_onseeking},
	{SLIM_PAGEEVENT_TYPEID_SELECT, SLIM_TKID_DOM1A_onselect},
	{SLIM_PAGEEVENT_TYPEID_STALLED, SLIM_TKID_DOM1A_onstalled},
	{SLIM_PAGEEVENT_TYPEID_SUBMIT, SLIM_TKID_DOM1A_onsubmit},
	{SLIM_PAGEEVENT_TYPEID_SUSPEND, SLIM_TKID_DOM1A_onsuspend},
	{SLIM_PAGEEVENT_TYPEID_TIMEUPDATE, SLIM_TKID_DOM1A_ontimeupdate},
	{SLIM_PAGEEVENT_TYPEID_UNLOAD, SLIM_TKID_DOM1A_onunload},
	{SLIM_PAGEEVENT_TYPEID_VOLUMECHANGE, SLIM_TKID_DOM1A_onvolumechange},
	{SLIM_PAGEEVENT_TYPEID_WAITING, SLIM_TKID_DOM1A_onwaiting},
	{SLIM_PAGEEVENT_TYPEID_UNLOAD, SLIM_TKID_DOM1A_onunload}
#ifdef SLIM_CONFIG_USE_HBBTV
    , /* Please, don't remove comma. It's meaningful */
    {SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR,SLIM_TKID_DOM1A_onChannelChangeError},
	{SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED,SLIM_TKID_DOM1A_onChannelChangeSucceeded},
	{SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT,SLIM_TKID_DOM1A_onDRMMessageResult},
	{SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR,SLIM_TKID_DOM1A_onDRMRightsError},
	{SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE,SLIM_TKID_DOM1A_onDownloadStateChange},
	{SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE,SLIM_TKID_DOM1A_onFullScreenChange},
	{SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY,SLIM_TKID_DOM1A_onLowMemory},
	{SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE,SLIM_TKID_DOM1A_onParentalRatingChange},
	{SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR,SLIM_TKID_DOM1A_onParentalRatingError},
	{SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED,SLIM_TKID_DOM1A_onApplicationLoaded},
	{SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED,SLIM_TKID_DOM1A_onApplicationUnloaded},
	{SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED,SLIM_TKID_DOM1A_onPlayPositionChanged},
	{SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED,SLIM_TKID_DOM1A_onPlaySpeedChanged},
	{SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE,SLIM_TKID_DOM1A_onPlayStateChange},
	{SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED,SLIM_TKID_DOM1A_onProgrammesChanged},
	{SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT,SLIM_TKID_DOM1A_onRecordingEvent},
	{SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE, SLIM_TKID_DOM1A_onContentPurchase},
	{SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED, SLIM_TKID_DOM1A_onContentPurchaseMessageReceived},
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	{SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR,SLIM_TKID_DOM1A_onApplicationLoadError},
#endif
#endif /* SLIM_CONFIG_USE_HBBTV */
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
sii_wchar * DOM1EventInfo_GetEventName(slim_int event_id)
{
	slim_int i;
	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM1_EventBindTable); i++) {
		 if (cSlim_DOM1_EventBindTable[i].fPageEventType == event_id)
			 return DOM1AttrInfo_GetItemName(cSlim_DOM1_EventBindTable[i].fTokenID);
	}
	return slim_nil;
}
slim_int DOM1EventInfo_GetEventNameLen(slim_int event_id)
{
	slim_int i;
	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM1_EventBindTable); i++) {
		 if (cSlim_DOM1_EventBindTable[i].fPageEventType == event_id)
			 return DOM1AttrInfo_GetItemNameLen(cSlim_DOM1_EventBindTable[i].fTokenID);
	}
#ifndef STB_PATCHES_ST20
	return slim_nil;
#else
	return 0;
#endif
}
slim_int DOM1EventInfo_GetEventId(sii_wchar* in_s, slim_int in_slen)
{
	return TDOM1AttrInfo_PageEventType(DOM1AttrInfo_CaseFindSS(in_s,in_slen));
}

slim_bool
DOM1_ROAttr_DOMFunction_script(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
							   TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int event_type;

    SLIM_ENTER(DOM1_ROAttr_DOMFunction_script);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_ROAttr_DOMFunction_script"));
    /* 
	Readonly attribute
	HTMLBodyElement          ::onscroll
    */
    SLIM_ASSERT(in_get);
	
	SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_HTMLBodyElement);

	event_type = TDOM1AttrInfo_PageEventType(in_info);
	return DOMUtil_GetSetEventListener(in_engine, in_obj, in_objiftype, event_type, out_val, slim_true);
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
	AVControl                ::onDRMRightsError, onFullScreenChange, onPlayPositionChanged, onPlaySpeedChanged, onPlayStateChange, 
								   onFocus, onBlur
	ApplicationManager       ::onLowMemory
	DownloadManager          ::onDownloadStateChange
	DrmAgent                 ::onContentPurchase, onContentPurchaseMessageReceived, onDRMMessageResult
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
	VideoBroadcast           ::onChannelChangeError, onChannelChangeSucceeded, onFullScreenChange, onParentalRatingChange, onParentalRatingError,
	onPlayPositionChanged, onPlaySpeedChanged, onPlayStateChange, onProgrammesChanged, onRecordingEvent, onFocus, onBlur
    */

	switch (in_objiftype) {
	case SLIM_DOM1_IF_HTMLVideoElement:
	case SLIM_DOM1_IF_HTMLAudioElement:
		break;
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
	case SLIM_DOM1_IF_HTMLStyleElement:
	case SLIM_DOM1_IF_HTMLTitleElement:
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	case SLIM_DOM1_IF_HTMLScriptElement:
	case SLIM_DOM1_IF_HTMLIFrameElement:
		if (in_info == SLIM_TOKEN_DOM1A_onload)
			break;
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	case SLIM_DOM1_IF_DrmAgent:
	    if (in_info == SLIM_TOKEN_DOM1A_onDRMMessageResult ||
			in_info == SLIM_TOKEN_DOM1A_onContentPurchase ||
			in_info == SLIM_TOKEN_DOM1A_onContentPurchaseMessageReceived)
			break;  
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	case SLIM_DOM1_IF_DownloadManager:
	    if (in_info == SLIM_TOKEN_DOM1A_onDownloadStateChange)
			break;  
		TDOMValue_SetUndefined(out_val);
		return slim_true;
    case SLIM_DOM1_IF_AVControl:
        if (in_info == SLIM_TOKEN_DOM1A_onFullScreenChange ||
            in_info == SLIM_TOKEN_DOM1A_onPlaySpeedChanged ||	
            in_info == SLIM_TOKEN_DOM1A_onPlayPositionChanged ||	
            in_info == SLIM_TOKEN_DOM1A_onPlayStateChange ||
			in_info == SLIM_TOKEN_DOM1A_onfocus ||
			in_info == SLIM_TOKEN_DOM1A_onblur ||
			in_info == SLIM_TOKEN_DOM1A_onDRMRightsError) {
			break;
        }
		TDOMValue_SetUndefined(out_val);
		return slim_true;
    case SLIM_DOM1_IF_VideoBroadcast:
        if (in_info == SLIM_TOKEN_DOM1A_onChannelChangeError || 
            in_info == SLIM_TOKEN_DOM1A_onChannelChangeSucceeded ||	
            in_info == SLIM_TOKEN_DOM1A_onFullScreenChange ||	
            in_info == SLIM_TOKEN_DOM1A_onParentalRatingChange ||	
            in_info == SLIM_TOKEN_DOM1A_onParentalRatingError ||	
            in_info == SLIM_TOKEN_DOM1A_onPlayPositionChanged ||	
            in_info == SLIM_TOKEN_DOM1A_onPlaySpeedChanged ||	
            in_info == SLIM_TOKEN_DOM1A_onPlayStateChange ||	
            in_info == SLIM_TOKEN_DOM1A_onProgrammesChanged ||	
			in_info == SLIM_TOKEN_DOM1A_onRecordingEvent ||
			in_info == SLIM_TOKEN_DOM1A_onfocus ||
			in_info == SLIM_TOKEN_DOM1A_onblur) {	
			break;
        }
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	case SLIM_DOM1_IF_ApplicationManager:
		if(in_info == SLIM_TOKEN_DOM1A_onLowMemory) {
			break;
		}
		else if(in_info==SLIM_TOKEN_DOM1A_onApplicationLoaded)
		{
			break;
		}
		else if(in_info==SLIM_TOKEN_DOM1A_onApplicationUnloaded)
		{
			break;
		}
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA		
		else if(in_info==SLIM_TOKEN_DOM1A_onApplicationLoadError)
		{
			break;
		}
#endif
		TDOMValue_SetUndefined(out_val);
		return slim_true;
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
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, dom_str)) {
				SLIM_ASSERT(0); /* ugh!; */
				return slim_false;
			}
			return slim_true;
		}
		TScriptEngine_SetMemoryError(in_engine);
	}
	return slim_false;
}

slim_bool
DOM1_RWAttr_Node(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM1AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;

    SLIM_ENTER(DOM1_RWAttr_Node);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM1_RWAttr_Node"));
    /* 
        Read & Write attribute
        TreeWalker               ::currentNode (raises DOMException on setting)
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}

	if (in_info == SLIM_TOKEN_DOM1A_currentNode) {
		TDOMBindEntry *entry;
		slim_pix entry_pix, current_pix;
		TDOMObj obj;

		entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
		if (in_get) {
			entry = TDOMBind_LocateEntry(in_bind, entry_pix);
			SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_TreeWalker);
			obj = entry->fTreeWalkerObj.fCurrentNode;
			TDOMBind_UnlocateEntry(in_bind, entry_pix);

			SLIM_ASSERT(obj != slim_nil);
			if (obj != slim_nil) {
				TDOMValue_SetObj(out_val, engine_class, obj);
			} else {
				/* for safety */
				TDOMValue_SetNull(out_val);
			}
			return slim_true;
		} else {
			TDOMObj dom_obj;

			if (!TDOMValue_IsObj(out_val)) {
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
				return slim_false;
			}

			dom_obj = TDOMValue_GetObj(out_val);
			if (!TDOMObj_IsDOMObj(engine_class, dom_obj)) {
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
				return slim_false;
			}
			if (!TDOMObj_GetNetDocPix(engine_class, dom_obj, &netdoc, &current_pix)) {
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
				return slim_false;
			}
			if (TNetDoc_IsWaitForMutation(netdoc, current_pix)) {
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}
			entry = TDOMBind_LocateEntry(in_bind, entry_pix);
			SLIM_ASSERT(in_objiftype == SLIM_DOM1_IF_TreeWalker);
			entry->fTreeWalkerObj.fCurrentPix = current_pix;
			entry->fTreeWalkerObj.fCurrentNode = dom_obj;
			TDOMBind_UnlocateEntry(in_bind, entry_pix);
			return slim_true;
		}
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}
#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

