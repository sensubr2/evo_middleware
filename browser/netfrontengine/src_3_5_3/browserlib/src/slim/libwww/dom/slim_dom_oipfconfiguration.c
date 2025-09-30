/*
	slim_dom_oipfconfiguration.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"

#include <slim/www/npglue.h>

/* ConfigurationPlugin plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

struct TConfigurationPluginPData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener fConfigurationPluginMouseDownEventListener;
#endif
};
typedef struct TConfigurationPluginPData_ TConfigurationPluginPData;

static NPError
confNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
confNPP_Shutdown(void)
{
}

static NPError
confNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TConfigurationPluginPData *pdata;
	TURLString url;
	slim_int charset, err;

	TDOMExt_RegisterInstance(instance, OipfInstanceConfiguration);
	instance->pdata = NPN_MemAlloc(sizeof(TConfigurationPluginPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TConfigurationPluginPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fConfigurationPluginMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif
	for(; argc > 0; argc--, argn++, argv++) {
		SLIM_NSP_DP(("[%s,%s]", *argn, *argv));
	}

	err = APA_MakePluginURL(instance, &url, &charset);
	if (err == SLIM_E_OK) {
		SLIM_DP(("NPP_New: url = %s", TURLString_Lock(url)));
		SLIM_D(TURLString_Unlock(url));
		TURLString_Delete(url);
	} else if (err == SLIM_E_NOTFOUND) {
		SLIM_DP(("NPP_New: no url"));
	}
	{
		slim_int wtype, width, worigin, htype, height, horigin;
		APA_GetStyleSize(instance, &wtype, &width, &worigin, &htype, &height, &horigin);
		SLIM_DPW(("width = "));
		switch(wtype) {
		case APA_STYLE_AUTO:	SLIM_DPW(("auto")); break;
		case APA_STYLE_PX:	SLIM_DPW(("%dpx", width)); break;
		case APA_STYLE_PERCENT:	SLIM_DPW(("%d%%", width)); break;
		}
		switch(worigin) {
		case APA_STYLE_ORIGIN_AUTHOR: SLIM_DPW((" author")); break;
		case APA_STYLE_ORIGIN_USER: SLIM_DPW((" user")); break;
		case APA_STYLE_ORIGIN_USERAGENT: SLIM_DPW((" useragent")); break;
		default: SLIM_DPW((" anon")); break;
		}
		SLIM_DPW((", height = "));
		switch(htype) {
		case APA_STYLE_AUTO:	SLIM_DPW(("auto")); break;
		case APA_STYLE_PX:	SLIM_DPW(("%dpx", height)); break;
		case APA_STYLE_PERCENT:	SLIM_DPW(("%d%%", height)); break;
		}
		switch(horigin) {
		case APA_STYLE_ORIGIN_AUTHOR: SLIM_DPW((" author")); break;
		case APA_STYLE_ORIGIN_USER: SLIM_DPW((" user")); break;
		case APA_STYLE_ORIGIN_USERAGENT: SLIM_DPW((" useragent")); break;
		default: SLIM_DPW((" anon")); break;
		}
		SLIM_DP((""));
	}

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
confNPP_Destroy(NPP instance, NPSavedData** save)
{
	TConfigurationPluginPData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fConfigurationPluginMouseDownEventListener);
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static NPError
confNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
confNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TConfigurationPluginPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
confNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TConfigurationPluginPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
confNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
confNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
confNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	APA_UnlockStream(instance, stream);
}

static NPError
confNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;

    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = 0;
		object.fMethodList = slim_nil;
		object.fProps = 0;
		object.fPropList = slim_nil;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
		err = NPERR_GENERIC_ERROR;

    return err;
}

/* register class */

static slim_bool
TNSPlugin_InitializeConfigurationPluginClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = confNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeConfigurationPluginClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	confNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterConfigurationPluginClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeConfigurationPluginClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeConfigurationPluginClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = confNPP_New;
	plugin_class.fNPPFuncs.destroy = confNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = confNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = confNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = confNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = confNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = confNPP_WriteReady;
	plugin_class.fNPPFuncs.write = confNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = confNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("ConfigurationPlugin plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("ConfigurationPlugin plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfConfiguration"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("conf")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("ConfigurationPlugin plugin file (*.conf)"));
	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	return slim_false;
}
#endif

enum {
	SLIM_OIPFCONFIGURATIONPLUGIN_CONFIGURATION
};

slim_bool
OIPFConfigurationPlugin_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PARENTALRATING_SEQID, in_func, in_argv, slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFConfigurationPluginObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &value);
}

static slim_bool
OIPFConfigurationPluginPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_opaque v;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	v = TDOMValue_UserData(&value);
	switch (in_tokenID)
	{
	case SLIM_OIPFCONFIGURATIONPLUGIN_CONFIGURATION:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_CONFIGURATION_SEQID, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_NONE);
			TDOMValue_SetObj(out_v, engine_class, obj);
		}	
		break;
	default: 
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

static slim_bool
OIPFConfigurationPluginPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFConfigurationPluginClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFConfigurationPluginAttributes[] = {
	/* readonly Configuration configuration */
	{ SLIM_OIPFCONFIGURATIONPLUGIN_CONFIGURATION,
	SLIM_T("configuration"),	
	13,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_OBJECT,
	0}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationPluginClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATIONPLUGIN, /* fClassID */
	SLIM_T("ConfigurationPlugin"), /* fClassName */
	19, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("application/oipfConfiguration") },
		{ SLIM_T("oc") },
		{ SLIM_T("oipf configuration file (*.oc)") },
		1
	} /* fMIMETypeList */,
	TNSPlugin_RegisterConfigurationPluginClass, /* fPluginRegistrar */
	DOMBind_OIPFConfigurationPluginClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	cDOMExtOIPFConfigurationPluginAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFConfigurationPluginAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFConfigurationPluginPrototype_Get, /* fAttributesGetter */
	OIPFConfigurationPluginPrototype_Set, /* fAttributesSetter */
	OIPFConfigurationPlugin_New, /* fConstructor */
	OIPFConfigurationPluginObj_Finalize, /* fDestructor */
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
