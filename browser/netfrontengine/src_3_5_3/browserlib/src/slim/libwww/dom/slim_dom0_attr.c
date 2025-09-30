/*
	slim_dom0_attr.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#define TDOM0AttrInfo_GetItemName(self)	(DOM0AttrInfo_GetItemName((self)->fBase.fID))

static TDOMMethodInfo*
DOM0MethodInfo_FindEnum(TDOMModuleEntry *in_entry, slim_char *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc_info, slim_split_ss *out_name)
{
	TDOM0MethodInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM0M_TOKENS)
			info = (TDOM0MethodInfo *)&cSlim_Token_DOM0M[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM0MethodInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc_info) {
			*out_proc_info = &in_entry->fMethodProcTable[info->fBase.fID];
		}
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, DOM0MethodInfo_GetItemName(info->fBase.fID),
				DOM0MethodInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMMethodInfo *)info;
}

static TDOMAttrInfo*
DOM0AttrInfo_FindEnum(TDOMModuleEntry *in_entry, slim_char *in_s, slim_int in_len, TDOMAttrProc *out_proc, slim_split_ss *out_name)
{
	TDOM0AttrInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM0A_TOKENS)
			info = (TDOM0AttrInfo *)&cSlim_Token_DOM0A[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM0AttrInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = in_entry->fAttrProcTable[info->fBase.fID];
		}
		if (out_name) {
			SLIM_SPLIT_SS_SET(*out_name, DOM0AttrInfo_GetItemName(info->fBase.fID),
				DOM0AttrInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMAttrInfo *)info;
}

void
DOM0_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque)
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
	if (module != 0) {
		TScriptEngine_SetTypeError(self);
		return;
	}
	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSecurityException(self);
		return;
	}
}

void
TDOMModuleEntry_DOM0_Init(TDOMModuleEntry *self)
{
	self->fMethodFind = DOM0MethodInfo_FindEnum;
	self->fAttrFind = DOM0AttrInfo_FindEnum;
	self->fPreCheck = DOM0_MethodPreCheck;
	self->fCheckIF = TDOM0MethodAttrInfo_CheckIF;
	self->fInfo = (TDOMIFInfo *)gSlim_DOM0IFInfo;
	self->fItemSize = sizeof(gSlim_DOM0IFInfo[0]);

	TDOMModuleEntry_SetDOM0IFNameTable(self);
	TDOMModuleEntry_SetDOM0MethodProcTable(self);
	TDOMModuleEntry_SetDOM0AttrProcTable(self);
}

slim_bool
DOM0_MixAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TDOMString str;
	
    SLIM_ENTER(DOM0_MixAttr_DOMString);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_MixAttr_DOMString"));
    /* 
        Read & Write, Readonly are mixed attribute
        [name] is readonly in 
			Plugin(DOMString)
        [name] is read/write in 
			Window(DOMString)
    */

	if (!out_val) {
		/* check readonly or not */
		return !(in_objiftype == SLIM_DOM0_IF_Plugin);
	}

	if (in_objiftype == SLIM_DOM0_IF_Window) {
		TBrowserPane *pane;
		TScriptEngineClass *engine_class;
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (in_get) {
			if (pane->fNameStr) {
				str = DOMString_NewFS(pane->fNameStr);
				if (!str) {
					TDOMValue_SetUndefined(out_val);
					goto memory_error;
				} else {
					TDOMValue_SetNewDOMString(out_val, str);
					return slim_true;
				}
			} else {
				TDOMValue_SetDOMString(out_val, in_bind->fEmptyDOMString);
				return slim_true;
			}
		} else {
			if (!TBrowserPane_IsFrameSet(pane) && out_val) {
				str = TDOMValue_ToDOMString(out_val);
				if (str) {
					if (pane->fNameStr)
						TFixedString_Delete(pane->fNameStr);
					pane->fNameStr = FixedString_NewSS(TDOMString_Lock(str), TDOMString_Length(str));
					TDOMString_Unlock(str);
					TDOMString_Delete(str);
					if (!pane->fNameStr) {
						goto memory_error;
					}
				} else {
					goto memory_error;
				}
				return slim_true;
			} else {
				/* tell can put */
				return slim_true;
			}
		}
		/* never reach */
	} else {
		/* Plugin name */
		return DOM0_ROAttr_DOMString(in_engine, in_bind, in_obj, in_objiftype, in_info, out_val, in_get);
	}
	
 memory_error:
	TScriptEngine_SetMemoryError(in_engine);
	return slim_false;
}


slim_bool
DOM0_ROAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TDOMString str;
	
    SLIM_ENTER(DOM0_ROAttr_DOMString);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_DOMString"));
    /* 
        Readonly attribute
        MimeType                 ::description, suffixes, type
        Navigator                ::userAgent
        Plugin                   ::description, filename
    */
	/* and Plugin name */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM0A_userAgent) {
		if (in_bind->fClass->fUserAgent) {
			str = DOMString_NewFS(in_bind->fClass->fUserAgent);
			goto set_string;
		} else {
			TDOMValue_SetDOMString(out_val, in_bind->fEmptyDOMString);
			return slim_true;
		}
	} else {
		TNSPlugin *plugin;
		TNSPlugin_Class *plugin_class;
		TNSPlugin_MIMEType *plugin_type;
		slim_pix entry_pix, index;
		TDOMBindEntry *entry;
		TScriptEngineClass *engine_class;
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		
		plugin = in_bind->fClass->fPlugin;
		entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_INDEXED_OBJECT);
		index = entry->fIndexedObj.fIndex;
		TDOMBind_UnlocateEntry(in_bind, entry_pix);

		if (in_objiftype == SLIM_DOM0_IF_Plugin) {
			plugin_class = TNSPlugin_LockItem(plugin, index);
			if (in_info == SLIM_TOKEN_DOM0A_filename) {
				if (plugin_class->fDLLName)
					str = DOMString_NewFS(plugin_class->fDLLName);
				else
					str = DOMString_NewSS(slim_nil, 0);
			} else if (in_info == SLIM_TOKEN_DOM0A_name) {
				if (plugin_class->fName)
					str = DOMString_NewTS(plugin_class->fName);
				else
					str = DOMString_NewSS(slim_nil, 0);
			} else {
				SLIM_ASSERT(in_info == SLIM_TOKEN_DOM0A_description);
				if (plugin_class->fDescription)
					str = DOMString_NewTS(plugin_class->fDescription);
				else
					str = DOMString_NewSS(slim_nil, 0);
			}
			TNSPlugin_UnlockItem(plugin, index);
		} else {
			SLIM_ASSERT(in_objiftype == SLIM_DOM0_IF_MimeType);
			plugin_type = TNSPlugin_LockItem(plugin, index);
			if (in_info == SLIM_TOKEN_DOM0A_type) {
				if (plugin_type->fMIMEType)
					str = DOMString_NewFS(plugin_type->fMIMEType);
				else
					str = DOMString_NewSS(slim_nil, 0);
			} else if (in_info == SLIM_TOKEN_DOM0A_description) {
				if (plugin_type->fDescription)
					str = DOMString_NewTS(plugin_type->fDescription);
				else
					str = DOMString_NewSS(slim_nil, 0);
			} else {
				SLIM_ASSERT(in_info == SLIM_TOKEN_DOM0A_suffixes);
				if (plugin_type->fSuffixes)
					str = DOMString_NewFS(plugin_type->fSuffixes);
				else
					str = DOMString_NewSS(slim_nil, 0);
			}
			TNSPlugin_UnlockItem(plugin, index);
		}
	}
	
 set_string:
	if (!str) {
		TDOMValue_SetUndefined(out_val);
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	} else {
		TDOMValue_SetNewDOMString(out_val, str);
		return slim_true;
	}
}


slim_bool
DOM0_ROAttr_DOMString_cfg(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TDOMBindClass *bind_class;
	TDOMString str = slim_nil;
	slim_bool undefined = slim_false;
	
    SLIM_ENTER(DOM0_ROAttr_DOMString_cfg);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_DOMString_cfg"));
    /* 
        Readonly attribute
        Navigator                ::appCodeName, appMinorVersion, appName, appVersion, browserLanguage,
                                   cpuClass, language, oscpu, platform, product,
                                   productSub, systemLanguage, userLanguage, vendor, vendorSub
    */
    SLIM_ASSERT(in_get);

	bind_class = in_bind->fClass;

	if (in_info == SLIM_TOKEN_DOM0A_appCodeName) {
		if (bind_class->fAppCodeName != slim_nil) {
			str = DOMString_NewTS(bind_class->fAppCodeName);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_appName) {
		if (bind_class->fAppName != slim_nil) {
			str = DOMString_NewTS(bind_class->fAppName);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_appVersion) {
		if (bind_class->fAppVersion != slim_nil) {
			str = DOMString_NewTS(bind_class->fAppVersion);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_appMinorVersion) {
		if (bind_class->fAppMinorVersion != slim_nil) {
			str = DOMString_NewTS(bind_class->fAppMinorVersion);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_oscpu) {
		if (bind_class->fOSCPU != slim_nil) {
			str = DOMString_NewTS(bind_class->fOSCPU);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_cpuClass) {
		if (bind_class->fCPUClass != slim_nil) {
			str = DOMString_NewTS(bind_class->fCPUClass);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_platform) {
		if (bind_class->fPlatform != slim_nil) {
			str = DOMString_NewTS(bind_class->fPlatform);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_language) {
		if (bind_class->fLanguage != slim_nil) {
			str = DOMString_NewTS(bind_class->fLanguage);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_browserLanguage) {
		if (bind_class->fBrowserLanguage != slim_nil) {
			str = DOMString_NewTS(bind_class->fBrowserLanguage);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_systemLanguage) {
		if (bind_class->fSystemLanguage != slim_nil) {
			str = DOMString_NewTS(bind_class->fSystemLanguage);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_userLanguage) {
		if (bind_class->fUserLanguage != slim_nil) {
			str = DOMString_NewTS(bind_class->fUserLanguage);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_vendor) {
		if (bind_class->fVendor != slim_nil) {
			str = DOMString_NewTS(bind_class->fVendor);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_vendorSub) {
		if (bind_class->fVendorSub != slim_nil) {
			str = DOMString_NewTS(bind_class->fVendorSub);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_product) {
		if (bind_class->fProduct != slim_nil) {
			str = DOMString_NewTS(bind_class->fProduct);
		} else {
			undefined = slim_true;
		}
	} else if (in_info == SLIM_TOKEN_DOM0A_productSub) {
		if (bind_class->fProductSub != slim_nil) {
			str = DOMString_NewTS(bind_class->fProductSub);
		} else {
			undefined = slim_true;
		}
	} else {
		SLIM_ASSERT(slim_false);
	}

	if (str) {
		TDOMValue_SetNewDOMString(out_val, str);
		return slim_true;
	} else {
		TDOMValue_SetUndefined(out_val);
		if (!undefined) {
			TScriptEngine_SetMemoryError(in_engine);
		}
		return slim_false;
	}
	/* never reach */
}


slim_bool
DOM0_ROAttr_DOMString_history(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM0_ROAttr_DOMString_history);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_DOMString_history"));
    /* 
        Readonly attribute
        History                  ::current, next, previous
    */
    SLIM_ASSERT(in_get);

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM0AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM0_ROAttr_HTMLElement(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class = TDOMBind_ScriptEngineClass(in_bind);
	TBrowserPane *pane;
	TDOMValue value;
	slim_pix frame_pix, window_pix;

    SLIM_ENTER(DOM0_ROAttr_HTMLElement);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_ROAttr_HTMLElement"));
    /* 
        Readonly attribute
        Window                   ::frameElement
    */
    SLIM_ASSERT(in_get);

	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return slim_false;
	}
	frame_pix = pane->fFramePix;
	if (frame_pix == slim_pix_nil || pane->fParent == slim_nil) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	while (pane->fParent) {
		pane = pane->fParent;
		if (pane->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_IFRAME_PARENT))
			break;
	}
	if (!TBrowserPane_IsStarted(pane)) {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
	/* Verify if DOM attribute/method are supported */
	if (!(TBrowserPane_NetDoc(pane)->fFlag & SLIM_NETDOC_DOMHTML_SUPPORTED)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return slim_false;
	}
	if (!TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, &value, pane, slim_false /* not the first self window object */))
		return slim_false;
	SLIM_ASSERT(TDOMValue_IsObj(&value));
	window_pix = TDOMObj_GetWindowPix(engine_class, TDOMValue_GetObj(&value));
	if (TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, frame_pix, SLIM_DOM_READWRITE, -1, out_val)))
		return slim_false;
	return slim_true;
}


slim_bool
DOM0_ROAttr_Plugin(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_pix entry_pix, index;
	TDOMBindEntry *entry;
	TScriptEngineClass *engine_class;
	engine_class = TDOMBind_ScriptEngineClass(in_bind);
		
    SLIM_ENTER(DOM0_ROAttr_Plugin);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_Plugin"));
    /* 
        Readonly attribute
        MimeType                 ::enabledPlugin
    */
    SLIM_ASSERT(in_get);

	/* Ugh!: MimeTypeArray == PluginArray ??? */
	entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
	entry = TDOMBind_LocateEntry(in_bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_INDEXED_OBJECT);
	index = entry->fIndexedObj.fIndex;
	TDOMBind_UnlocateEntry(in_bind, entry_pix);

	index = TNSPlugin_MIMETypeEnabledPlugin(in_bind->fClass->fPlugin, index);

	if (index) {
		return (!TDOMObj_IsNil(DOMBind_CreateIndexedObj(in_bind->fClass, in_engine, in_obj, index, slim_true,
														 SLIM_DOM0_IF_Plugin, out_val)));
	} else {
		TDOMValue_SetNull(out_val);
		return slim_true;
	}
}


slim_bool
DOM0_ROAttr_SimpleList(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM0_ROAttr_SimpleList);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_SimpleList"));
    /* 
        Readonly attribute
        Navigator                ::mimeTypes(MimeTypeArray), plugins(PluginArray)
        Window                   ::frames(WindowCollection)
    */
    SLIM_ASSERT(in_get);

	engine_class = TScriptEngine_Class(in_engine);

	if (in_info == SLIM_TOKEN_DOM0A_frames) {
		TDOMValue_SetObj(out_val, engine_class, in_obj);
		return slim_true;
	} else {
		return CreateSimpleObj(in_info->fAttrIFType, SLIM_DOM_READONLY, slim_true);
	}
}

slim_bool
DOM0_ROAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int attr_iftype = in_info->fAttrIFType;
	
    SLIM_ENTER(DOM0_ROAttr_SimpleObj);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_SimpleObj"));
    /* 
        Readonly attribute
        Window                   ::document(HTMLDocument), history(History), locationbar(Bar), menubar(Bar), navigator(Navigator),
                                   personalbar(Bar), screen(Screen), scrollbars(Bar), statusbar(Bar), toolbar(Bar)
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM0A_document) {
		DOMBind_CreateDocumentObj(in_bind->fClass, in_engine, in_obj, SLIM_DOM_READONLY, in_info->fAttrIFType, out_val);
		return slim_true;
	}
	/* history, navigator, screen, bars(6) */
	return CreateSimpleObj(attr_iftype, SLIM_DOM_READWRITE, slim_true);
}


slim_bool
DOM0_ROAttr_Window(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	engine_class = TDOMBind_ScriptEngineClass(in_bind);

    SLIM_ENTER(DOM0_ROAttr_Window);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_Window"));
    /* 
        Readonly attribute
        Window                   ::parent, self, top, window
    */
    SLIM_ASSERT(in_get);

	if ((in_info == SLIM_TOKEN_DOM0A_self) || (in_info == SLIM_TOKEN_DOM0A_window)) {
		/* return itself */
		TDOMValue_SetObj(out_val, engine_class, in_obj);
		return slim_true;
	} else {
		TBrowserPane *pane;
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		
		if (in_info == SLIM_TOKEN_DOM0A_top) {
			pane = pane->fBrowserWindow->fRootPane;
		} else {
			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM0A_parent);
			while (pane->fParent) {
				pane = pane->fParent;
				if (pane->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_IFRAME_PARENT))
					break;
			}
		}
		return TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, out_val, pane,
										slim_false /* not the first self window object */);
	}
}


slim_bool
DOM0_ROAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM0_ROAttr_boolean);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_boolean"));
    /* 
        Readonly attribute
        Bar                      ::visible
        Window                   ::closed
    */
    SLIM_ASSERT(in_get);

    /* Ugh!: N/A */
	if (in_info == SLIM_TOKEN_DOM0A_closed) {
		TScriptEngineClass *engine_class;
		TDOMBindWindow *window;
		slim_pix window_pix;
		
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		if (window_pix) {
			window = DOMBind_LocateItem(in_bind->fClass, window_pix);
			TDOMValue_SetBool(out_val, TDOMBindWindow_IsDeleted(window));
			DOMBind_UnlocateItem(in_bind->fClass, window_pix);
		} else {
			TDOMValue_SetBool(out_val, slim_true);
		}
		return slim_true;
	}
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM0AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM0_ROAttr_boolean_cfg(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_bool online;

    SLIM_ENTER(DOM0_ROAttr_boolean_cfg);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_ROAttr_boolean_cfg"));
    /* 
        Readonly attribute
        Navigator                ::cookieEnabled, onLine
    */
    SLIM_ASSERT(in_get);

	if (in_info == SLIM_TOKEN_DOM0A_cookieEnabled) {
		TDOMValue_SetBool(out_val, (in_bind->fClass->fFlag & SLIM_DOMBIND_COOKIE_ENABLED) ? slim_true : slim_false);
	} else if (in_info == SLIM_TOKEN_DOM0A_onLine) {
		if (in_bind->fClass->fCheckOnLineProc) {
			online = (*in_bind->fClass->fCheckOnLineProc)(in_engine, in_bind, in_obj);
		} else {
			online = (in_bind->fClass->fFlag & SLIM_DOMBIND_OFFLINE) ? slim_false : slim_true;
		}
		TDOMValue_SetBool(out_val, online);
	} else {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
    return slim_true;
}

slim_bool
DOM0_ROAttr_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM0_ROAttr_long);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_long"));
    /* 
        Readonly attribute
        Window                   ::pageXOffset, pageYOffset
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return slim_false;
	}
	if (in_info == SLIM_TOKEN_DOM0A_pageXOffset) {
		TDOMValue_SetInt(out_val, pane->fPageLayout.fDisplayLeft);
	} else {
		SLIM_ASSERT(in_info == SLIM_TOKEN_DOM0A_pageYOffset);
		TDOMValue_SetInt(out_val, pane->fPageLayout.fDisplayTop);
	}
	return slim_true;
}

slim_bool
DOM0_ROAttr_long_cfg(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int val;
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	TAWSDeviceCaps *aws_caps;
	
    SLIM_ENTER(DOM0_ROAttr_long_cfg);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_long_cfg"));
    /* 
        Readonly attribute
        Screen                   ::availHeight, availLeft, availTop, availWidth, colorDepth,
                                   height, pixelDepth, width
    */
    SLIM_ASSERT(in_get);

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return slim_false;
	}
	aws_caps = &pane->fBrowserWindow->fAWSInterface->fDeviceCaps;
	
	if (in_info == SLIM_TOKEN_DOM0A_availLeft) {
		val = aws_caps->fScreenAvailRect.fX;
	} else if (in_info == SLIM_TOKEN_DOM0A_availTop) {
		val = aws_caps->fScreenAvailRect.fY;
	} else if (in_info == SLIM_TOKEN_DOM0A_width) {
		val = aws_caps->fScreenWidth;
	} else if (in_info == SLIM_TOKEN_DOM0A_availWidth) {
		val = aws_caps->fScreenAvailRect.fWidth;
	} else if (in_info == SLIM_TOKEN_DOM0A_height) {
		val = aws_caps->fScreenHeight;
	} else if (in_info == SLIM_TOKEN_DOM0A_availHeight) {
		val = aws_caps->fScreenAvailRect.fHeight;
	} else if (in_info == SLIM_TOKEN_DOM0A_colorDepth) {
		val = aws_caps->fColorDepth;
	} else if (in_info == SLIM_TOKEN_DOM0A_pixelDepth) {
		val = aws_caps->fPixelDepth;
	} else {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	TDOMValue_SetInt(out_val, val);
	return slim_true;
}


slim_bool
DOM0_ROAttr_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int length = 0;
	TScriptEngineClass *engine_class;
	TNSPlugin *plugin;
    SLIM_ENTER(DOM0_ROAttr_unsignedlong);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_ROAttr_unsignedlong"));
    /* 
        Readonly attribute
        History                  ::length
        MimeTypeArray            ::length
        Plugin                   ::length
        PluginArray              ::length
        Window                   ::length
        WindowCollection         ::length
    */
    SLIM_ASSERT(in_get);
	engine_class = TScriptEngine_Class(in_engine);
	plugin = in_bind->fClass->fPlugin;

	if (in_objiftype == SLIM_DOM0_IF_MimeTypeArray) {
		length = TNSPlugin_MIMETypeArrayLength(plugin);
		TDOMValue_SetInt(out_val, length);
		return slim_true;
	} else if (in_objiftype == SLIM_DOM0_IF_PluginArray) {
		length = TNSPlugin_PluginArrayLength(plugin);
		TDOMValue_SetInt(out_val, length);
		return slim_true;
	} else if (in_objiftype == SLIM_DOM0_IF_Plugin) {
		slim_pix entry_pix, index;
		TDOMBindEntry *entry;

		entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
		entry = TDOMBind_LocateEntry(in_bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_INDEXED_OBJECT);
		index = entry->fIndexedObj.fIndex;
		TDOMBind_UnlocateEntry(in_bind, entry_pix);
		length = TNSPlugin_PluginLength(plugin, index);
		TDOMValue_SetInt(out_val, length);
		return slim_true;
	} else if (in_objiftype == SLIM_DOM0_IF_History) {
		TBrowserPane *pane;
		TBrowserHistory *history;
		slim_int delta;
		
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		history = &pane->fBrowserWindow->fHistory;
		delta = -1;
		while (TBrowserHistory_CanBackForw(history, delta)) {
			delta--;
			length++;
		}
		delta = 0;
		while (TBrowserHistory_CanBackForw(history, delta)) {
			delta++;
			length++;
		}
		TDOMValue_SetInt(out_val, length);
		return slim_true;
	} else if ((in_objiftype == SLIM_DOM0_IF_Window) ||
			   (in_objiftype == SLIM_DOM0_IF_WindowCollection)) {
		/* same as WindowCollection.length */
		/* count up <frame> and <iframe> */
		TDOMObj obj;
		slim_int len, err;
		slim_pix window_pix, root_pix;
		TBrowserPane *pane;

		TDOMValue_SetInt(out_val, 0);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (!TBrowserPane_IsStarted(pane))
			return slim_true;
		/* Verify if DOM attribute/method are supported */
		if (!(TBrowserPane_NetDoc(pane)->fFlag & SLIM_NETDOC_DOMHTML_SUPPORTED)) {
			return slim_true;
		}
		root_pix = TPageOutline_Root(TBrowserPane_PageOutline(pane));

		/* document objejct */
		if (!root_pix)
			return slim_true;
		in_obj = DOMBind_CreateNodeObj(in_bind->fClass, in_engine, window_pix, root_pix, SLIM_DOM_READONLY,
										SLIM_TOKEN_DOM0A_document->fAttrIFType, slim_nil);
		if (TDOMObj_IsNil(in_obj))
			return slim_true; /* memory error is set by library */
		
		/* frame */
		obj = DOMBind_CreateSimpleList(in_bind->fClass, in_engine, in_obj,
										(TToken*)SLIM_TOKEN_DOM1M_getElementsByTagName,
										SLIM_TKNAM_HTEL_frame, SLIM_DOM_READWRITE, slim_false,
										SLIM_DOM1_IF_NodeList, slim_nil);
		if (TDOMObj_IsNil(obj))
			return slim_true; /* memory error is set by library */
		err = DOMUtil_SearchNodeList(in_engine, obj, SLIM_DOM_SEARCH_MODE_LENGTH, &len, slim_nil, slim_nil);
		if (err != SLIM_E_OK)
			return slim_false;
		length += len;
		
		/* iframe */
		obj = DOMBind_CreateSimpleList(in_bind->fClass, in_engine, in_obj,
										(TToken*)SLIM_TOKEN_DOM1M_getElementsByTagName,
										SLIM_TKNAM_HTEL_iframe, SLIM_DOM_READWRITE, slim_false,
										SLIM_DOM1_IF_NodeList, slim_nil);
		if (TDOMObj_IsNil(obj))
			return slim_true; /* memory error is set by library */
		err = DOMUtil_SearchNodeList(in_engine, obj, SLIM_DOM_SEARCH_MODE_LENGTH, &len, slim_nil, slim_nil);
		if (err != SLIM_E_OK)
			return slim_false;
		length += len;
		
		TDOMValue_SetInt(out_val, length);
		return slim_true;
	}
	
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM0AttrInfo_GetItemName(in_info));
    return slim_false;
}


slim_bool
DOM0_RWAttr_Crypto(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM0_RWAttr_Crypto);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_RWAttr_Crypto"));
    /* 
        Read & Write attribute
        Window                   ::crypto
    */

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	if (in_get) {
		slim_pix window_pix;
		window_pix = TDOMObj_GetWindowPix(TScriptEngine_Class(in_engine), in_obj);
		return TDOMBind_CreateCryptoObj(in_bind, in_engine, window_pix, out_val);
	} else {
		/* compatible with FireFox 1.5 */
		TScriptEngine_SetTypeError(in_engine);
		return slim_false;
	}
#endif	/* SLIM_CONFIG_USE_DOM_CRYPTO */
	return slim_false;
}


slim_bool
DOM0_RWAttr_DOMClass(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	slim_pix window_pix;
	TDOMObj obj;

    SLIM_ENTER(DOM0_RWAttr_DOMClass);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_RWAttr_DOMClass"));
    /* 
        Read & Write attribute
        Window                   ::Attr, Bar, CDATASection, CSS2Properties, CSSStyleDeclaration,
                                   CanvasGradient, CanvasPattern, CanvasRenderingContext2D, CharacterData, Comment,
                                   Crypto, CurrentStyle, DOMImplementation, Document, DocumentFragment,
                                   DocumentType, Element, Entity, EntityReference, Event,
                                   External, HTMLAnchorElement, HTMLAppletElement, HTMLAreaElement, HTMLBRElement,
                                   HTMLBaseElement, HTMLBaseFontElement, HTMLBlockquoteElement, HTMLBodyElement, HTMLButtonElement,
                                   HTMLCanvasElement, HTMLCollection, HTMLDListElement, HTMLDirectoryElement, HTMLDivElement,
                                   HTMLDocument, HTMLElement, HTMLEmbedElement, HTMLFieldSetElement, HTMLFontElement,
                                   HTMLFormElement, HTMLFrameElement, HTMLFrameSetElement, HTMLHRElement, HTMLHeadElement,
                                   HTMLHeadingElement, HTMLHtmlElement, HTMLIFrameElement, HTMLImageElement, HTMLInputElement,
                                   HTMLIsIndexElement, HTMLLIElement, HTMLLabelElement, HTMLLegendElement, HTMLLinkElement,
                                   HTMLMapElement, HTMLMenuElement, HTMLMetaElement, HTMLModElement, HTMLOListElement,
                                   HTMLObjectElement, HTMLOptGroupElement, HTMLOptionElement, HTMLOptionsCollection, HTMLParagraphElement,
                                   HTMLParamElement, HTMLPreElement, HTMLQuoteElement, HTMLScriptElement, HTMLSelectElement,
                                   HTMLStyleElement, HTMLTableCaptionElement, HTMLTableCellElement, HTMLTableColElement, HTMLTableElement,
                                   HTMLTableRowElement, HTMLTableSectionElement, HTMLTextAreaElement, HTMLTitleElement, HTMLUListElement,
                                   History, ImageData, Location, MediaList, MimeType,
                                   MimeTypeArray, NamedNodeMap, Navigator, Node, NodeList,
                                   Notation, Plugin, PluginArray, ProcessingInstruction, Screen,
                                   StyleSheet, StyleSheetList, Text, Window, WindowCollection,
                                   XMLDocument
    */

	if (in_get) {
		/* DOM binding, constant classes */
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		obj = DOMBind_CreateClassObj(in_bind->fClass, in_engine, window_pix, in_info->fAttrIFType);
		if (!obj) {
			return slim_false;
		}
		TDOMValue_SetObj(out_val, engine_class, obj);
		return slim_true;
	} else {
		TFixedString name;
		slim_bool b;
		name = FixedString_NewSS(DOM0AttrInfo_GetItemName(in_info->fBase.fID), DOM0AttrInfo_GetItemNameLen(in_info->fBase.fID));
		if (!name) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		b = TScriptEngine_DefaultPut(in_engine, in_obj, name, out_val, JS_A_NORMAL);
		TFixedString_Delete(name);
		return b;
	}
}

void
DOM0_Method_DOMConstructor(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMObj obj;

	obj = TScriptEngine_CreateNobindingObjByConstructor(in_engine, in_function);
	if (TDOMObj_IsNil(obj))
		return;
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
}

slim_bool
DOM0_RWAttr_DOMConstructor(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	TDOMObj obj, proto;
	slim_pix window_pix;

    SLIM_ENTER(DOM0_RWAttr_DOMConstructor);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_RWAttr_DOMConstructor"));
    /* 
        Read & Write attribute
        Window                   ::DOMParser, XMLSerializer
    */

	if (in_get) {
		TDOMMethodProcInfo *proc_info;
		if (in_info == SLIM_TOKEN_DOM0A_DOMParser) {
			proc_info = &in_bind->fClass->fDOMParserProcInfo;
		} else {
			SLIM_ASSERT(in_info == SLIM_TOKEN_DOM0A_XMLSerializer);
			proc_info = &in_bind->fClass->fXMLSerializerProcInfo;
		}
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		proto = DOMBind_CreateProtoObj(in_bind->fClass, in_engine, window_pix, in_info->fAttrIFType);
		if (TDOMObj_IsNil(proto))
			return slim_false;
		obj = DOMBind_NewMethodBind(in_engine, in_bind->fClass, window_pix, SLIM_DOM0_IF_Window,
			proto, proc_info, slim_nil);
		if (TDOMObj_IsNil(obj))
			return slim_false;
		TDOMValue_SetObj(out_val, engine_class, obj);
		return slim_true;
	} else {
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
		return slim_false;
	}
}


slim_bool
DOM0_RWAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	TString *pstr;
	TDOMString str;
		
    SLIM_ENTER(DOM0_RWAttr_DOMString);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_RWAttr_DOMString"));
    /* 
        Read & Write attribute
        Window                   ::defaultStatus, status
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return slim_false;
	}
	if (in_info == SLIM_TOKEN_DOM0A_status)
		pstr = &pane->fBrowserWindow->fStatus;
	else
		pstr = &pane->fBrowserWindow->fDefaultStatus;
	if (in_get) {
		if (*pstr) {
			str = DOMString_NewTS(*pstr);
			if (!str) {
				TDOMValue_SetUndefined(out_val);
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			} else {
				TDOMValue_SetNewDOMString(out_val, str);
				return slim_true;
			}
		} else {
			TDOMValue_SetDOMString(out_val, in_bind->fEmptyDOMString);
			return slim_true;
		}
	} else {
		str = TDOMValue_ToDOMString(out_val);
		if (str) {
			if (*pstr)
				TString_Delete(*pstr);
			/* Ugh!: window.status, defaultStatus need New AWS API */
			*pstr = String_NewSS(TDOMString_Lock(str), TDOMString_Length(str));
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
			if (!*pstr) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
		} else {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		return slim_true;
	}
}


slim_bool
DOM0_RWAttr_DOMString_url(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TURLString url;
	TString url_str, fragment;
	TScriptEngineClass *engine_class;
	TDOMBind *dom_bind;

    SLIM_ENTER(DOM0_RWAttr_DOMString_url);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_RWAttr_DOMString_url"));
    /* 
        Read & Write attribute
        Location                 ::hash, host, hostname, href, pathname,
                                   port, protocol, search
    */

	dom_bind = TScriptEngine_GetBind(in_engine);
	SLIM_ASSERT(dom_bind);
	engine_class = TDOMBind_ScriptEngineClass(dom_bind);
	if (in_get) {
		url = TDOMObj_GetLocation(engine_class, in_obj);
		fragment = url ? TDOMObj_GetFragment(engine_class, in_obj) : slim_nil;
		url_str = TScriptEngine_SetGetURL(in_engine, dom_bind->fClass, TDOM0AttrInfo_GetItemName(in_info), url, fragment, out_val, in_get);
		if (url_str)
			TString_Delete(url_str);
		return slim_true;
	} else {
		url = TDOMObj_GetURL(engine_class, in_obj);
		fragment = TDOMObj_GetFragment(engine_class, in_obj);
		if (url == slim_nil) {
			/* use self url as base url */
			if (dom_bind->fSelfPane->fContent) {
				url = TContent_URL(dom_bind->fSelfPane->fContent);
				fragment = TContent_Fragment(dom_bind->fSelfPane->fContent);
			}
		}
		if (url) {
			url_str = TScriptEngine_SetGetURL(in_engine, dom_bind->fClass, TDOM0AttrInfo_GetItemName(in_info), url, fragment, out_val, in_get);
		} else {
			url_str = slim_nil;
		}
		if (url_str) {
			TBrowserPane *pane;
			TURLString base_url;
			slim_int err;
			slim_char *str;
			/* use binding url as base url */
			if (dom_bind->fSelfPane->fContent){
				base_url = TContent_URL(dom_bind->fSelfPane->fContent);
				if(TURLString_IsAboutBlank(base_url)){
					TBrowserPane *parent = in_bind->fSelfPane->fParent;
					while (parent) {
						if ((parent->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_IFRAME_PARENT))){
							break;
						}
						parent = parent->fParent;
					}
					if(parent && parent->fContent){
						base_url = TContent_URL(parent->fContent);
					}else{
						base_url = slim_nil;
					}
				}
			}else{
				base_url = url;
			}
			if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
				TString_Delete(url_str);
				return slim_false;
			}
			/* prevent page hijack at onunload. */
			if ((dom_bind->fSelfPane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) && dom_bind->fSelfPane == pane) {
				TString_Delete(url_str);
				return slim_true;
			}

			str = TString_Lock(url_str);
			err = TScriptEngine_ChangeContent(in_engine, in_obj, pane, dom_bind->fSelfPane, base_url,
										SLIM_CONTENT_CACHE_USEDEFAULT, str, slim_strlen(str));
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM || err == SLIM_E_INVAL);
			TString_Unlock(url_str);
			TString_Delete(url_str);
			return (err != SLIM_E_NOMEM);
		}
	}
	return slim_false;
}

slim_bool
DOM0_RWAttr_External(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM0_RWAttr_External);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_RWAttr_External"));
    /* 
        Read & Write attribute
        Window                   ::external
    */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	if (in_get) {
		slim_pix window_pix;
		window_pix = TDOMObj_GetWindowPix(TScriptEngine_Class(in_engine), in_obj);
		return TDOMBind_CreateExternalObj(in_bind, in_engine, window_pix, out_val);
	} else {
		TScriptEngine_SetTypeError(in_engine);
		return slim_false;
	}
#else /* SLIM_CONFIG_USE_DOM_EXTERNAL */
	SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
	return slim_false;
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
}

slim_bool
DOM0_RWAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int attr_iftype = in_info->fAttrIFType;
	
    SLIM_ENTER(DOM0_RWAttr_SimpleObj);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_RWAttr_SimpleObj"));
    /* 
        Read & Write attribute
        Window                   ::location(Location)
    */

	if (in_get) {
		return CreateSimpleObj(attr_iftype, SLIM_DOM_READWRITE, slim_true);
	} else {
		return DOMUtil_SetLocation(in_engine, in_bind, in_obj, out_val);
	}
}


slim_bool
DOM0_RWAttr_Window(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM0_RWAttr_Window);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_RWAttr_Window"));
    /* 
        Read & Write attribute
        Window                   ::opener
    */

	if (in_get) {
		TBrowserPane *pane;
		TScriptEngineClass *engine_class;
		engine_class = TDOMBind_ScriptEngineClass(in_bind);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			return slim_false;
		}
		if (pane->fOpener && !(pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
			return TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, out_val, pane->fOpener,
											slim_false /* not the first self window object */);
		} else {
			/* no opener */
			TDOMValue_SetNull(out_val);
		}
		return slim_true;
	} else {
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM0AttrInfo_GetItemName(in_info));
		return slim_false;
	}
}


slim_bool
DOM0_RWAttr_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	
    SLIM_ENTER(DOM0_RWAttr_long);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM0AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM0_RWAttr_long"));
    /* 
        Read & Write attribute
        Window                   ::innerHeight, innerWidth, outerHeight, outerWidth, screenX,
                                   screenY, scrollX, scrollY
    */
	
	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return slim_false;
	}
	if (in_get) {
		if (in_info == SLIM_TOKEN_DOM0A_innerHeight) {
			TDOMValue_SetInt(out_val, TPageLayout_ContentHeight(&pane->fPageLayout));
			return slim_true;
		} else if (in_info == SLIM_TOKEN_DOM0A_innerWidth) {
			TDOMValue_SetInt(out_val, TPageLayout_ContentWidth(&pane->fPageLayout));
			return slim_true;
		} else if (in_info == SLIM_TOKEN_DOM0A_scrollX) {
			TDOMValue_SetInt(out_val, pane->fPageLayout.fDisplayLeft);
			return slim_true;
		} else if (in_info == SLIM_TOKEN_DOM0A_scrollY) {
			TDOMValue_SetInt(out_val, pane->fPageLayout.fDisplayTop);
			return slim_true;
		}
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM0AttrInfo_GetItemName(in_info));
    return slim_false;
}

struct TDOM0EventBindEntry_ {
	slim_int fPageEventType;
	slim_int fTokenID;
};
typedef struct TDOM0EventBindEntry_ TDOM0EventBindEntry;

SLIM_PRIVATE SLIM_ROM TDOM0EventBindEntry cSlim_DOM0_EventBindTable[] = 
{
	{SLIM_PAGEEVENT_TYPEID_BLUR, SLIM_TKID_DOM0A_onblur},
	{SLIM_PAGEEVENT_TYPEID_FOCUS, SLIM_TKID_DOM0A_onfocus},
	{SLIM_PAGEEVENT_TYPEID_LOAD, SLIM_TKID_DOM0A_onload},
	{SLIM_PAGEEVENT_TYPEID_UNLOAD, SLIM_TKID_DOM0A_onunload}
#ifdef SLIM_CONFIG_USE_HBBTV
		,
	{SLIM_PAGEEVENT_TYPEID_KEYPRESS, SLIM_TKID_DOM0A_onkeypress},
/* disable keydown and keyup event
	{SLIM_PAGEEVENT_TYPEID_KEYDOWN, SLIM_TKID_DOM0A_onkeydown},
	{SLIM_PAGEEVENT_TYPEID_KEYUP, SLIM_TKID_DOM0A_onkeyup}
*/
#endif /* SLIM_CONFIG_USE_HBBTV */
};

static slim_int 
TDOM0AttrInfo_PageEventType(TDOM0AttrInfo *in_info)
{
	slim_int i;

	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM0_EventBindTable); i++) {
		if (DOM0AttrInfo_GetItem(cSlim_DOM0_EventBindTable[i].fTokenID) == in_info)
			return cSlim_DOM0_EventBindTable[i].fPageEventType;
	}
	return -1;
}

slim_bool
DOM0_RWAttr_DOMFunction_script(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM0AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int event_type;

    SLIM_ENTER(DOM0_RWAttr_DOMFunction_script);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM0_RWAttr_DOMFunction_script"));
    /* 
        Read & Write attribute
#ifdef SLIM_CONFIG_USE_HBBTV
        Window                   ::onblur, onfocus, onload, onunload, onkeypress, onkeyup, onkeydown
#else
        Window                   ::onblur, onfocus, onload, onunload
#endif
    */

	event_type = TDOM0AttrInfo_PageEventType(in_info);
	return DOMUtil_GetSetEventListener(in_engine, in_obj, in_objiftype, event_type, out_val, in_get);
}
