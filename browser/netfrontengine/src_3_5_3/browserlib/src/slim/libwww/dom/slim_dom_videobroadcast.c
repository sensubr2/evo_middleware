/*
	slim_dom_videobroadcast.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>

/* VideoBroadcast plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
vboNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
vboNPP_Shutdown(void)
{
}

static NPError
vboNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TVideoBroadcastPData *pdata;
	TURLString url;
	slim_int charset, err;
	instance->pdata = NPN_MemAlloc(sizeof(TVideoBroadcastPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;
	slim_memset(instance->pdata, 0, sizeof(TVideoBroadcastPData));

	pdata = (TVideoBroadcastPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
	pdata->fFullScreen = slim_false;


	TDOMExt_RegisterInstance(instance, OipfInstanceVideoBroadcast);
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fVideoBroadcastMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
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
vboNPP_Destroy(NPP instance, NPSavedData** save)
{
	TVideoBroadcastPData *p;
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TNSPlugin_Instance *plugin_instance;
#endif
	p = instance->pdata;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fVideoBroadcastMouseDownEventListener);
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	plugin_instance = instance->ndata;
	OIPFVideoBroadcast_ReleasePeer(slim_nil,&plugin_instance->fOIPFInstanceID);
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static void
vboNSPlugin_Progress(NPP instance)
{
	TVideoBroadcastPData *p;
	TRect view_r, plugin_r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance;

	p = instance->pdata;
	p->fMessage = SLIM_T("video/broadcast");
	npwindow = p->fNPWindow;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;

	if (!npwindow || !npwindow->window)
		return;

	if (!APA_GetPluginRectByViewPort(instance, &view_r)) {
		return;
	}

	if (p->fX	  != p->fPrevX	   || p->fY		 != p->fPrevY
	||  p->fWidth != p->fPrevWidth || p->fHeight != p->fPrevHeight 
	||  p->fX	  != view_r.fX	   || p->fY      != view_r.fY
	||  p->fWidth != view_r.fWidth || p->fHeight != view_r.fHeight
	|| !p->didDrawAfterResize) 
	{
		
		p->fPrevX	   = p->fX		=view_r.fX;
		p->fPrevY	   = p->fY		=view_r.fY;
		p->fPrevWidth  = p->fWidth	=view_r.fWidth;
		p->fPrevHeight = p->fHeight =view_r.fHeight;

		p->didDrawAfterResize = slim_true;

		TRect_SetXYWH(&plugin_r, 0, 0, npwindow->width, npwindow->height);
		
		if ( !p->fFullScreen ) {
			if(SLIM_E_OK == OIPFVideoBroadcast_UpdateScreenRectanglePeer(slim_nil, &plugin_instance->fOIPFInstanceID,
						p->fX, p->fY, p->fWidth, p->fHeight)) {
				/* do something */
			} else {
				/*do else*/
			}
		}

		APA_InvalRect(instance, p->fNPWindow->window, &plugin_r);
		APA_UpdateWindow(instance, p->fNPWindow->window);
	}
}

static NPError
vboNPP_SetWindow(NPP instance, NPWindow* window)
{
	TVideoBroadcastPData *p = slim_nil;
	slim_int result = 0;
	TNSPlugin_Instance *plugin_instance = slim_nil;
	plugin_instance = instance->ndata;
	p = instance->pdata;
	p->fNPWindow = window;
	p->fStream = slim_nil;

	if ( !p->fFullScreen ) {
		if (p->fX != window->x) {
			p->fX = window->x;
		}
		if (p->fY != window->y) {
			p->fY = window->y;
		}
		if (p->fWidth != window->width) {
			p->fWidth = window->width;
		}
		if (p->fHeight != window->height) {
			p->fHeight = window->height;
		}
		p->didDrawAfterResize = slim_false;
 	}

	if (window->window)
		APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, vboNSPlugin_Progress);
	else
		APA_KillTimer(instance);
	return NPERR_NO_ERROR;
}

static NPError
vboNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TVideoBroadcastPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
vboNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TVideoBroadcastPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
vboNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
vboNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
vboNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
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

#define STB_PATCH_PAINT_AVAREA_TRANSPARENT

static void
vboNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r, TRect *r2window)
{
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	TFontStyle font_style;
	TAWSFont font;
#endif
	TAWSEmbedWindow window;
	TVideoBroadcastPData *pdata;
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	slim_char buf[64], *s, *mes;
#endif

	pdata = instance->pdata;
	window = pdata->fNPWindow->window;

#ifdef STB_PATCH_PAINT_AVAREA_TRANSPARENT
 /* transparent rectangles of video broadcast object  */
	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_TRANSPARENT);
#else
	mes = pdata->fMessage;

	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_BLUE);

	font_style.fFontSize = SLIM_FONT_SIZE_MEDIUM;
	font_style.fFontSizeAdjust = 0;
	font_style.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
	font_style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
	font_style.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
	font_style.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;

	font = APA_FindFont(instance, slim_nil, &font_style, SLIM_CHARSET_UTF_8);
	APA_DrawText(instance, window, in_dc, font, mes, slim_strlen(mes), SLIM_CHARSET_UTF_8, 0, 0, 0, 0, SLIM_COLOR_WHITE);
	s = buf;
	s += slim_format_int(s, slimGetTickCount());
	APA_DrawText(instance, window, in_dc, font, buf, s - buf, SLIM_CHARSET_UTF_8, 0, 20, 0, 0, SLIM_COLOR_WHITE);
	s = buf;
	s += slim_format_cs(s, SLIM_T("(x, y, w, h) = ("));
	s += slim_format_int(s, r2window->fX);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, r2window->fY);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, r2window->fWidth);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, r2window->fHeight);
	s += slim_format_cs(s, SLIM_T(")"));
	APA_DrawText(instance, window, in_dc, font, buf, s - buf, SLIM_CHARSET_UTF_8, 0, 40, 0, 0, SLIM_COLOR_WHITE);
	APA_ForgetFont(instance, font);
#endif /* 1 */
}

static int16
vboNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TVideoBroadcastPData *pdata;
	TRect r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance = slim_nil;
	TRect out_r = {0,0,0,0};

	pdata = instance->pdata;
	npwindow = pdata->fNPWindow;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
#ifndef WIN32
		APA_FillRect(instance, pdata->fNPWindow->window, aws_event->fAWSDC, &aws_event->fRect, SLIM_COLOR_TRANSPARENT);
#else	
		TRect_SetXYWH(&out_r, pdata->fX, pdata->fY, pdata->fWidth, pdata->fHeight);
		vboNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect, &out_r);
#endif
		
		break;
	case SLIM_EVENT_MOUSEDOWN:
		if (!npwindow || !npwindow->window)
			break;
		TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
		pdata->fMessage = SLIM_T("mousedown");
		APA_InvalRect(instance, pdata->fNPWindow->window, &r);
		APA_UpdateWindow(instance, pdata->fNPWindow->window);
		if (pdata->fStream) {
			NPN_DestroyStream(instance, pdata->fStream, NPRES_USER_BREAK);
			pdata->fStream = slim_nil;
		}
		break;
	case SLIM_EVENT_KEYPRESS:
		SLIM_DP(("x-VideoBroadcast-plugin handle keypress: %x", aws_event->fKeyChar));
		switch(aws_event->fKeyCode){
		case SLIM_VK_G:
			NPN_GetURL(instance, "http://www.google.co.jp", "_self");
			break;
		case SLIM_VK_H:
			NPN_GetURL(instance, "http://www.google.co.jp", NULL);
			break;
		case SLIM_VK_P:
			NPN_PostURL(instance, "http://www.google.co.jp", "_self", 0, "", 0);
			break;
		case SLIM_VK_O:
			NPN_PostURL(instance, "http://www.google.co.jp", NULL, 0, "", 0);
			break;
		}
		break;
	}
	return slim_true;
}

static NPError
vboNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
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
TNSPlugin_InitializeVideoBroadcastClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = vboNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeVideoBroadcastClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	vboNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterVideoBroadcastClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeVideoBroadcastClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeVideoBroadcastClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = vboNPP_New;
	plugin_class.fNPPFuncs.destroy = vboNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = vboNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = vboNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = vboNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = vboNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = vboNPP_WriteReady;
	plugin_class.fNPPFuncs.write = vboNPP_Write;
	plugin_class.fNPPFuncs.event = vboNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = vboNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("VideoBroadcast plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("VideoBroadcast plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("video/broadcast"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("vbo")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("VideoBroadcast plugin file (*.vbo)"));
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
	SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_AUDIO = 0,
	SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_SUBTITLE,	
	SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_VIDEO,	
	SLIM_OIPFVIDEOBROADCAST_PLAYSTATE,
	SLIM_OIPFVIDEOBROADCAST_FULLSCREEN,
	SLIM_OIPFVIDEOBROADCAST_PROGRAMMES,
	SLIM_OIPFVIDEOBROADCAST_CURRENTCHANNEL,
	SLIM_OIPFVIDEOBROADCAST_ONPROGRAMMESCHANGED,
	SLIM_OIPFVIDEOBROADCAST_ONPARENTALRATINGCHANGE,
	SLIM_OIPFVIDEOBROADCAST_ONPARENTALRATINGERROR,
	SLIM_OIPFVIDEOBROADCAST_ONBLUR,
	SLIM_OIPFVIDEOBROADCAST_ONCHANNELCHANGEERROR,
	SLIM_OIPFVIDEOBROADCAST_ONCHANNELCHANGESUCCEEDED,
	SLIM_OIPFVIDEOBROADCAST_ONFOCUS,
	SLIM_OIPFVIDEOBROADCAST_ONFULLSCREENCHANGE,
	SLIM_OIPFVIDEOBROADCAST_ONPLAYSTATECHANGE
#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	,SLIM_OIPFVIDEOBROADCAST_CONST_POSITION_START,
	SLIM_OIPFVIDEOBROADCAST_CONST_POSITION_CURRENT,
	SLIM_OIPFVIDEOBROADCAST_CONST_POSITION_END,
	SLIM_OIPFVIDEOBROADCAST_ONPLAYSPEEDCHANGED,
	SLIM_OIPFVIDEOBROADCAST_ONPLAYPOSITIONCHANGED,
	SLIM_OIPFVIDEOBROADCAST_PLAYBACKOFFSET,
	SLIM_OIPFVIDEOBROADCAST_MAXOFFSET,
	SLIM_OIPFVIDEOBROADCAST_RECORDINGSTATE,
	SLIM_OIPFVIDEOBROADCAST_ONRECORDINGEVENT,
	SLIM_OIPFVIDEOBROADCAST_PLAYPOSITION,
	SLIM_OIPFVIDEOBROADCAST_PLAYSPEED,
	SLIM_OIPFVIDEOBROADCAST_PLAYSPEEDS
#endif
};

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);

static slim_bool
OIPFVideoBroadcast_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return slim_false;
	}

	return slim_true;

}

static void
OIPFVideoBroadcastPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TVideoBroadcastPData *pData = slim_nil;
	slim_int avcomponentslength = 0;
	slim_int component_type = -1;
	TDOMObj contextobj;
	TDOMObj arr;
	TDOMValue v;
	slim_int i = 0;
	TJSContext jscontext;
	TDOMObj obj = slim_nil;
	TJSClass *classe = slim_nil;
	TBrowserPane *doc_pane = slim_nil;
	TNetDoc *netdoc = slim_nil;
	TPageDepotScriptEngine * engine = slim_nil;
	TOIPFAVComponentProperty property;
	slim_char * strProperty = slim_nil;
	slim_int count = 0;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &component_type)) {
		return;
	}

	/* regarding to OIPF specification, only COMPONENT_TYPE_VIDEO, COMPONENT_TYPE_AUDIO and COMPONENT_TYPE_SUBTITLE are allowed */
	if (component_type != OIPF_COMPONENT_TYPE_VIDEO 
		&& component_type != OIPF_COMPONENT_TYPE_AUDIO
		&& component_type != OIPF_COMPONENT_TYPE_SUBTITLE)
	{
		TScriptEngine_SetRangeError(in_engine);
		return;
	}

	
	TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
	SLIM_ASSERT(netdoc != slim_nil);
	doc_pane = TNetDoc_BrowserPane(netdoc);

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	
	engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(doc_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if(slim_nil == engine) {
		return;
	}

	jscontext = (TJSContext)engine->fContext;
	contextobj = TJSCCodeObject_ContextObject(engine_class, in_func);
	arr = JSArrayObject_New(in_engine, contextobj, JS_OBJ_PERMANENT);
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &(pData->oipfInstanceID))) {
		return;
	}
	instanceId = pData->oipfInstanceID;

	avcomponentslength= OIPFVideoBroadcast_GetNumAVComponentsPeer(slim_nil, &instanceId, component_type);
	
	property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		slim_int propertygetstatus = SLIM_E_GENERIC;
		OIPFVideoBroadcast_GetAVComponentIDByIndexPeer(slim_nil, &instanceId, component_type, i, (OIPFString*)&idstr);
		strProperty = TString_Lock(idstr);
		TString_Unlock(idstr);
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK )
		{
			if (property.fPropertyValue.fType == component_type)
			{
				obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_AVCOMPONENT_SEQID, slim_nil,in_obj,(slim_opaque)idstr,SLIM_DOMEXT_CREATIONREASON_NONE);
				if (!obj) {
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
					return;
				}
				
				TJSValue_SetObj(&v, engine_class, obj);
 				TJSObject_InvokePutIndex(in_engine, arr, count, &v);
				count++;
			}
		}
	}

	TJSValue_SetLength(&v, count, TJSThread_Context(in_engine));
	TJSObject_InvokePut(in_engine, arr, engine_class->fFS_length, &v);
	TScriptEngine_SetReturn_obj(in_engine, arr);
}

static void
OIPFVideoBroadcastPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TVideoBroadcastPData *pData = slim_nil;
	slim_int avcomponentslength = 0;
	slim_int avComponentsLengthOfCurrentType = 0;
	slim_int component_type = -1;
	TDOMObj contextobj;
	TDOMObj arr;
	TDOMValue v;
	slim_int i = 0;
	TJSContext jscontext;
	TDOMObj obj = slim_nil;
	TJSClass *classe = slim_nil;
	TBrowserPane *doc_pane = slim_nil;
	TNetDoc *netdoc = slim_nil;
	TPageDepotScriptEngine * engine = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &component_type)) {
		return;
	}
	
	/* regarding to OIPF specification, only COMPONENT_TYPE_VIDEO, COMPONENT_TYPE_AUDIO and COMPONENT_TYPE_SUBTITLE are allowed */
	if (component_type != OIPF_COMPONENT_TYPE_VIDEO 
		&& component_type != OIPF_COMPONENT_TYPE_AUDIO
		&& component_type != OIPF_COMPONENT_TYPE_SUBTITLE)
	{
		TScriptEngine_SetRangeError(in_engine);
		return;
	}

	TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
	SLIM_ASSERT(netdoc != slim_nil);
	doc_pane = TNetDoc_BrowserPane(netdoc);
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	
	if (err == SLIM_E_WOULDBLOCK)
		return;
	SLIM_ASSERT(err == SLIM_E_OK);
	
	engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(doc_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if(slim_nil == engine) {
		return;
	}
	
	jscontext = (TJSContext)engine->fContext;
	contextobj = TJSCCodeObject_ContextObject(engine_class, in_func);
	arr = JSArrayObject_New(in_engine, contextobj, JS_OBJ_PERMANENT);
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &(pData->oipfInstanceID))) {
		return;
	}
	instanceId = pData->oipfInstanceID;
	
	avcomponentslength= OIPFVideoBroadcast_GetNumActiveAVComponentsPeer(slim_nil, &instanceId, component_type);
	
	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		slim_char* avId = slim_nil;
		TOIPFAVComponentProperty avProperty;
		avProperty.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;
		OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer(slim_nil, &instanceId, component_type, i, (OIPFString*)&idstr);
		avId = TString_Lock(idstr);
		if (!avId || SLIM_E_OK != OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, avId, &avProperty))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		TString_Unlock(idstr);
		if (avProperty.fPropertyValue.fType != component_type)
		{
			/* if AVComponent is not of the wanted type, it will not be added to the resulting array */
			continue;
		}
		obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_AVCOMPONENT_SEQID, slim_nil, in_obj, (slim_opaque)idstr, SLIM_DOMEXT_CREATIONREASON_NONE);
		if (!obj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		TJSValue_SetObj(&v, engine_class, obj);
		TJSObject_InvokePutIndex(in_engine, arr, avComponentsLengthOfCurrentType, &v);	
		avComponentsLengthOfCurrentType++;
	}
	
	TJSValue_SetLength(&v, avComponentsLengthOfCurrentType, TJSThread_Context(in_engine));
	TJSObject_InvokePut(in_engine, arr, engine_class->fFS_length, &v);
	TScriptEngine_SetReturn_obj(in_engine, arr);
}

static void
OIPFVideoBroadcastPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TVideoBroadcastPData *pData = slim_nil;
	TDOMValue v;
	TDOMObj paramTarget = slim_nil;
	TDOMObjClass *obj_class = slim_nil;
	TAVComponentPData * pData2 = slim_nil;
	slim_handle    hndl = slim_nil;  

	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	
	if (err == SLIM_E_WOULDBLOCK)
		return;
	SLIM_ASSERT(err == SLIM_E_OK);
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &(pData->oipfInstanceID))) {
		return;
	}
	instanceId = pData->oipfInstanceID;
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 0, &paramTarget)) {
		return;
	}
	
	obj_class = TDOMObj_Class(engine_class,paramTarget);
	if (obj_class->fID != SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	TDOMObj_DOMValue(engine_class, paramTarget, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
 	{
		slim_char* id = slim_nil;
		pData2 = (TAVComponentPData*)slim_handle_lock(hndl);
		
		id = TString_Locate(pData2->fId);
		TString_Unlocate(pData2->fId);
		slim_handle_unlock(hndl);
		if (SLIM_E_GENERIC == OIPFVideoBroadcast_SelectComponentPeer(slim_nil, &instanceId, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			return;
		}
	}	
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TVideoBroadcastPData *pData = slim_nil;
	TDOMValue v;
	TDOMObj paramTarget = slim_nil;
	TDOMObjClass *obj_class = slim_nil;
	TAVComponentPData * pData2 = slim_nil;
	slim_handle    hndl = slim_nil;  
	
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	
	if (err == SLIM_E_WOULDBLOCK)
		return;
	SLIM_ASSERT(err == SLIM_E_OK);
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &(pData->oipfInstanceID))) {
		return;
	}
	instanceId = pData->oipfInstanceID;
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 0, &paramTarget)) {
		return;
	}
	
	obj_class = TDOMObj_Class(engine_class,paramTarget);
	if (obj_class->fID != SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	TDOMObj_DOMValue(engine_class, paramTarget, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		slim_char* id = slim_nil;
		pData2 = (TAVComponentPData*)slim_handle_lock(hndl);
		
		id = TString_Locate(pData2->fId);
		TString_Unlocate(pData2->fId);
		slim_handle_unlock(hndl);
		if (SLIM_E_GENERIC == OIPFVideoBroadcast_UnselectComponentPeer(slim_nil, &instanceId, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			return;
		}
	}	
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_bindToCurrentChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{	
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	OIPFVideoBroadcast_SetChannelPeer(slim_nil, &instanceId, OIPF_SETCHANNEL_BINDCURRENT, slim_nil, slim_false, slim_nil,0);

	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_createChannelObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_int paramIdTypeValue = -1;
	TDOMObj channelObj = slim_nil;
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	slim_int onid = 0;
	slim_int tsid = 0;
	slim_int sid = 0;
	slim_int sourceID = 0;
	TDOMString dsd = slim_nil;
	TDOMString ipBroadcastID = slim_nil;
	TString ccid = slim_nil;
	slim_int channelType = 0;
	slim_int channelCreateResult = SLIM_E_GENERIC;


	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK)
		return;
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &(pData->oipfInstanceID))) {
		return;
	}
	instanceId = pData->oipfInstanceID;
	paramcount = TDOMArgs_Length(in_argv);

	switch(paramcount)
	{
	case 3:
		/* processing parameter Integer idType */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &paramIdTypeValue)) {
			return;
		}
		channelType = paramIdTypeValue;
		if (CHANNEL_ID_DVB_SI_DIRECT != paramIdTypeValue)
		{
			goto param_error;
		}
		
		/* processing parameter String dsd */
		if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 1, &dsd)) {
			return;
		}
		
		/* processing parameter Integer sid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 2, &sid)) {
			return;
		}
		
		OIPFVideoBroadcast_CreateChannelCCIDDirectPeer(slim_nil, &instanceId, TDOMString_Lock(dsd), sid, (OIPFString*)&ccid);
		TDOMString_Unlock(dsd);

		if (!ccid){
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}

		channelObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil, in_obj, (slim_opaque)ccid, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_CURRENTCHANNEL);
		TString_Delete(ccid);
		break;
	case 6:
		/* processing parameter Integer idType */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &paramIdTypeValue)) {
			return;
		}

		switch (paramIdTypeValue) {
		case CHANNEL_ID_ANALOG:
			/* fall through */
		case CHANNEL_ID_DVB_C:
			/* fall through */
		case CHANNEL_ID_DVB_S:
			/* fall through */
		case CHANNEL_ID_DVB_T:
			/* fall through */
		case CHANNEL_ID_DVB_SI_DIRECT:
			/* fall through */
		case CHANNEL_ID_DVB_C2:
			/* fall through */
		case CHANNEL_ID_DVB_S2:
			/* fall through */
		case CHANNEL_ID_DVB_T2:
			/* fall through */
		case CHANNEL_ID_ISDB_C:
			/* fall through */
		case CHANNEL_ID_ISDB_S:
			/* fall through */
		case CHANNEL_ID_ISDB_T:
			/* fall through */
		case CHANNEL_ID_ATSC_T:
			/* fall through */
		case CHANNEL_ID_IPTV_SDS:
			/* fall through */
		case CHANNEL_ID_IPTV_URI:
			goto param_success;
		default:
			goto param_error;
		}

param_success:
		/* processing parameter Integer onid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 1, &onid)) {
			return;
		}
		
		/* processing parameter Integer tsid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 2, &tsid)) {
			return;
		}
		
		/* processing parameter Integer sid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 3, &sid)) {
			return;
		}
		
		/* processing parameter Integer sourceID */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 4, &sourceID)) {
			return;
		}
		
		/* processing parameter String ipBroadcastID */
		if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 5, &ipBroadcastID)) {
			return;
		}

		channelCreateResult = OIPFVideoBroadcast_CreateChannelCCIDPeer(slim_nil, &instanceId, channelType, onid, tsid, sid, sourceID, TDOMString_Lock(ipBroadcastID), (OIPFString*)&ccid);
		TDOMString_Unlock(ipBroadcastID);
		TDOMString_Delete(ipBroadcastID);

		if (channelCreateResult != SLIM_E_OK)
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		channelObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil, in_obj, (slim_opaque)ccid, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_CURRENTCHANNEL);
		TString_Delete(ccid);
		break;
	default:
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	if (!channelObj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, channelObj);
	return;

param_error:
	TScriptEngine_SetReturn_void(in_engine);
	return;

}

static void
OIPFVideoBroadcastPrototype_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TVideoBroadcastPData *pData = slim_nil;
	slim_int err;

	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK)
		return;
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &(pData->oipfInstanceID))) {
		return;
	}

	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_CHANNELCONFIG_SEQID, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	if (!obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	if (!pData) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
			return;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
}

static void
OIPFVideoBroadcastPrototype_getVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	slim_int result = 0;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	result = OIPFVideoBroadcast_GetVolumePeer(slim_nil, &instanceId);

	TScriptEngine_SetReturn_long(in_engine, result);
}

static void
OIPFVideoBroadcastPrototype_nextChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	OIPFVideoBroadcast_SetChannelPeer(slim_nil, &instanceId, OIPF_SETCHANNEL_NEXT, slim_nil, slim_false, slim_nil, 0);

	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_prevChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	OIPFVideoBroadcast_SetChannelPeer(slim_nil, &instanceId, OIPF_SETCHANNEL_PREVIOUS, slim_nil, slim_false, slim_nil, 0);

	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_release(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}
	
	OIPFVideoBroadcast_ReleasePeer(slim_nil, &instanceId);
	
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}
	
	OIPFVideoBroadcast_StopPeer(slim_nil, &instanceId);
	
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_setChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_int iftype;
	TDOMValue v;
	slim_char* param_str = slim_nil;
	/* dummys for now */
	TOIPFContext ctx = slim_nil;
	TOIPFInstanceID instanceId;
	TDOMObj channel = slim_nil;
	slim_bool trickplay = slim_false;
	TDOMString cadduDom;
	slim_char* caddu;
	TScriptEngineClass *engine_class;
	slim_int offset = 0;
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TDOMValue channelv;
	TDOMString channdomstr;
	slim_char* channccidstr;
#endif
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}
	paramcount = TDOMArgs_Length(in_argv);
#ifndef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	if (1 > paramcount || paramcount > 3)
#else
	if (1 > paramcount || paramcount > 4)
#endif
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	/* processing parameter Channel channel */
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_IsObj(&v)) {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);
	iftype = TDOMObj_GetInterface(engine_class, TDOMValue_GetObj(&v));
	if (iftype != SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNEL) {
		/* parameter is not of type Channel */
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	channel = TDOMValue_GetObj(&v);
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TJSObject_InvokeGetSS(in_engine, channel, SLIM_T("ccid"), 4, &channelv);
	if (TDOMValue_IsDOMString(&channelv)) { 
		channdomstr = TDOMValue_ToDOMString(&channelv);
		channccidstr = TDOMString_Lock(channdomstr);
		TDOMString_Unlock(channdomstr);
	} else {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
#endif
	if (paramcount > 1) {
		/* processing parameter Boolean trickplay */
		TDOMArgs_GetItem(in_argv, 1, &v);
		if (!TDOMValue_IsBool(&v))
		{
			TScriptEngine_SetTypeError(in_engine);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
	}
	trickplay = TDOMValue_ToBoolean(&v);

	if (paramcount > 2)
	{
		/* processing parameter String contentAccessDescriptorURL */
		TDOMArgs_GetItem(in_argv, 2, &v);
		if (!TDOMValue_IsDOMString(&v))
		{
			TScriptEngine_SetTypeError(in_engine);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
	}
	cadduDom = TDOMValue_ToDOMString(&v);
	if (!cadduDom) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	caddu = TDOMString_Lock(cadduDom);
	

#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	if (paramcount > 3) {
		/* parameter Integer offset */
		TDOMArgs_GetItem(in_argv, 3, &v);
		if (!TDOMValue_IsInt(&v))
		{
			TScriptEngine_SetTypeError(in_engine);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(cadduDom);
			TDOMString_Delete(cadduDom);
			return;
		}
	}
	offset = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));
	if (offset < 0) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		TDOMString_Unlock(cadduDom);
		TDOMString_Delete(cadduDom);
		return;
	}
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	OIPFVideoBroadcast_SetChannelPeer(ctx, &instanceId, OIPF_SETCHANNEL_SPECIFIC, channccidstr, trickplay, caddu, offset);	
#else
	/* TODO: Get TOIPFChannel *in_channel to call function */
	OIPFVideoBroadcast_SetChannelPeer(ctx, &instanceId, OIPF_SETCHANNEL_SPECIFIC, slim_nil, trickplay, caddu, offset);
#endif
	TDOMString_Unlock(cadduDom);
	TDOMString_Delete(cadduDom);
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_bool fullscreen;
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);

	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
		
	if (!TDOMUtil_processDOMArg_Bool(in_engine, in_argv, slim_true, 0, &fullscreen)) {
		return;
	}

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	OIPFVideoBroadcast_SetFullScreenPeer(slim_nil, &instanceId, fullscreen);

	pData->fFullScreen = fullscreen;

	TScriptEngine_SetReturn_void(in_engine);

}

static void
OIPFVideoBroadcastPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int volume;
	slim_int success;
	TOIPFInstanceID instanceId;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &volume)) {
		return;
	}
	
	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	if (volume < 0) {
		volume = 0;
	}
	if (volume > 100) {
		volume = 100;
	}

	if (volume == OIPFVideoBroadcast_GetVolumePeer(slim_nil, &instanceId)) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	success = OIPFVideoBroadcast_SetVolumePeer(slim_nil, &pData->oipfInstanceID, volume);
	TScriptEngine_SetReturn_boolean(in_engine, success == SLIM_E_OK);

}

#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
static void
OIPFVideoBroadcastPrototype_recordNow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int duration;
	TDOMString id_str = slim_nil;
	slim_int recordingResult;
	TString recordingID;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	/* Integer duration */
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &duration)) {
		return;
	}

	if (duration < -1) {
		TJSThread_ReturnSetUndefined(in_engine);
		return;
	}

	recordingResult = OIPFVideoBroadcast_RecordNowPeer(slim_nil, &instance, duration, (OIPFString*)&recordingID);

	id_str = DOMString_NewTS(recordingID);
	if (recordingResult != SLIM_E_OK || slim_nil == id_str) {
		TJSThread_ReturnSetUndefined(in_engine);
	} else {
		TScriptEngine_SetReturn_DOMString(in_engine, id_str);
	}
	TString_Delete(recordingID);
}

static void
OIPFVideoBroadcastPrototype_stopRecording(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}
	
	paramcount = TDOMArgs_Length(in_argv);
	if(0 != paramcount)	{							/* check the number of parameters */	
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	OIPFVideoBroadcast_StopRecordingPeer(slim_nil, &instance);

	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFVideoBroadcastPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_bool result;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}
	
	paramcount = TDOMArgs_Length(in_argv);
	if(0 != paramcount)	{							/* check the number of parameters */	
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	result = OIPFVideoBroadcast_PausePeer(slim_nil, &instance);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
OIPFVideoBroadcastPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_bool result;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}
		
	paramcount = TDOMArgs_Length(in_argv);
	if(0 != paramcount)	{							/* check the number of parameters */	
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	result = OIPFVideoBroadcast_ResumePeer(slim_nil, &instance);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
OIPFVideoBroadcastPrototype_setSpeed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_double speed;
	slim_bool result;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	/* Number speed */
	if (!TDOMUtil_processDOMArg_Double(in_engine, in_argv, slim_true, 0, &speed)) {
		return;
	}
	
	result = OIPFVideoBroadcast_SetSpeedPeer(slim_nil, &instance, speed);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
OIPFVideoBroadcastPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	TDOMValue v;
	slim_int reference;
	slim_int offset;
	slim_bool result;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}
	
	paramcount = TDOMArgs_Length(in_argv);
	if(2 != paramcount)	{							/* check the number of parameters */	
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	/* Integer offset */
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_IsInt(&v)) {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	offset = TDOMValue_GetInt(&v);

	/* Integer reference */
	TDOMArgs_GetItem(in_argv, 1, &v);
	if (!TDOMValue_IsInt(&v)) {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

	reference = TDOMValue_GetInt(&v);
	switch(reference) {
		case OIPF_VIDEOBROADCAST_POSITION_START:
		case OIPF_VIDEOBROADCAST_POSITION_CURRENT:
		case OIPF_VIDEOBROADCAST_POSITION_END:
			break;
		default: {
			TScriptEngine_SetSyntaxError(in_engine);
			TJSThread_ThrowError(in_engine);
			return;
		}
	}

	result = OIPFVideoBroadcast_SeekPeer(slim_nil, &instance, offset, (OIPFVideoBroadcastSeekOriginEnum)reference);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
OIPFVideoBroadcastPrototype_stopTimeshift(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_bool result;
	TOIPFInstanceID instance;
	slim_int err;
	TVideoBroadcastPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(in_engine, in_obj, &instance)) {
		return;
	}
	
	paramcount = TDOMArgs_Length(in_argv);
	if(0 != paramcount)	{							/* check the number of parameters */	
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	result = OIPFVideoBroadcast_StopTimeshiftPeer(slim_nil, &instance);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static TJSObject
OIPFVideoBroadcast_newPlaySpeedsArrayObj(TScriptEngine in_engine, TOIPFInstanceID* in_instance)
{
	iTJSThread *iself;
	TJSClass *classe;
	TJSObject context_obj;
	TJSObject arr;
	TJSValue v;
	slim_int i;
	slim_int numPlayspeeds = 0;
	slim_double onePlaySpeed = 0.0f;

	iself = TJSThread_Locate(in_engine);
	classe = TJSThread_JSClass(in_engine);

	context_obj = TJSCCodeObject_ContextObject(classe, iself->fFrame.fFObj);
	arr = JSArrayObject_New(in_engine, context_obj, JS_OBJ_GCLOCK);
	if (slim_nil == arr) {
		return slim_nil;
	}

	numPlayspeeds = OIPFVideoBroadcast_GetNumPlaySpeedsPeer(slim_nil, in_instance);
	for (i = 0; (i < numPlayspeeds); i++) {
		TJSValue_SetDouble(&v, OIPFVideoBroadcast_GetPlaySpeedForIndexPeer(slim_nil, in_instance, i));
		if (!TJSObject_InvokePutIndex(in_engine, arr, i, &v)) {
			TJSObject_GCUnlock(classe, arr);
			return slim_nil;
		};
	}

	TJSValue_SetLength(&v, numPlayspeeds, iself->fContext);
	if (!TJSObject_InvokePut(in_engine, arr, classe->fFS_length, &v)) {
		TJSObject_GCUnlock(classe, arr);
		return slim_nil;
	}

	TJSThread_Unlocate(in_engine);
	return arr;
}
#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT*/

static slim_bool
OIPFVideoBroadcast_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMObj obj, prototype;
	TDOMBind *bind;
	TDOMObjClass *obj_class;

	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	engine_class = TScriptEngine_Class(in_engine);
	obj_class = TDOMObj_Class(engine_class, in_obj);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_VIDEOBROADCAST_SEQID]);

	/*
	Usually only the below 2 lines must be changed for any new class
	TDOMValue_SetUserData(&value, (slim_opaque)http_req);
	TDOMObj_SetDOMValue(engine_class, obj, &value)
	
	*/

	/* obj.[[prototype]] = Class.prototype; */
	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
	}
	TJSValue_DeleteNTS(&value);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
	return slim_true;
}

static void
OIPFVideoBroadcastObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
  /* delete internal structure*/
}

static slim_bool
OIPFVideoBroadcastPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class;
	TVideoBroadcastPData *pData = slim_nil;
#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	slim_int vInt;
	slim_double vDouble;
	TDOMObj obj;
	TOIPFInstanceID instance;
	

#endif
	engine_class = TScriptEngine_Class(self);
	if (TDOMExt_GetPluginDataFromDomObj(self, in_obj, (slim_opaque*)&pData) == SLIM_E_WOULDBLOCK) {
/*		TScriptEngine_WouldBlock(self);*/
		return slim_true;
	}

	if (!OIPFVideoBroadcast_GetOIPFInstanceID(self, in_obj, &instance)) {
		return slim_true;
	}

	switch(in_tokenID)
	{
	case SLIM_OIPFVIDEOBROADCAST_PLAYSTATE:
		{
			OIPFVideoBroadCastPlaystateEnum eCurrentState = OIPFVideoBroadcast_GetPlayStatePeer(slim_nil,&instance);
			TDOMValue_SetInt(out_v,eCurrentState);
		}
		break;
	case SLIM_OIPFVIDEOBROADCAST_FULLSCREEN:
		{
			slim_bool bFullScreenMode = OIPFVideoBroadcast_GetFullScreenPeer(slim_nil,&instance);
			TDOMValue_SetBool(out_v,bFullScreenMode);
		}
		break;
	case SLIM_OIPFVIDEOBROADCAST_PROGRAMMES:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PROGRAMMECOLLECTIONCLASS_SEQID, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_NONE);
			if (slim_nil != obj) {
				TDOMValue_SetObj(out_v, engine_class, obj);
			} else {
				TDOMValue_SetUndefined(out_v);
			}
		}
		break;
	case SLIM_OIPFVIDEOBROADCAST_CURRENTCHANNEL:
		{
			TDOMObj obj;
			TString peerChannelId = slim_nil;
			OIPFVideoBroadcast_GetCurrentChannelPeer(slim_nil, &instance, (OIPFString*)&peerChannelId);
			if (!peerChannelId) {
				return slim_false;
			}
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil, in_obj, (slim_opaque)peerChannelId, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_CURRENTCHANNEL);
			if (slim_nil != obj) {
				TDOMValue_SetObj(out_v, engine_class, obj);
			} else {
				TDOMValue_SetUndefined(out_v);
			}	
		}
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	case SLIM_OIPFVIDEOBROADCAST_ONPLAYPOSITIONCHANGED:
		break;
	case SLIM_OIPFVIDEOBROADCAST_ONPLAYSPEEDCHANGED:
		break;
	case SLIM_OIPFVIDEOBROADCAST_PLAYBACKOFFSET:
		vInt = OIPFVideoBroadcast_GetPlaybackOffsetPeer(slim_nil, &instance);
		TDOMValue_SetInt(out_v, vInt);		
		break;
	case SLIM_OIPFVIDEOBROADCAST_MAXOFFSET:
		vInt = OIPFVideoBroadcast_GetMaxOffsetPeer(slim_nil, &instance);
		TDOMValue_SetInt(out_v, vInt);
		break;
	case SLIM_OIPFVIDEOBROADCAST_RECORDINGSTATE:
		vInt = OIPFVideoBroadcast_GetRecordingStatePeer(slim_nil, &instance);
		TDOMValue_SetInt(out_v, vInt);
		break;
	case SLIM_OIPFVIDEOBROADCAST_ONRECORDINGEVENT:
		break;
	case SLIM_OIPFVIDEOBROADCAST_PLAYPOSITION:
		vInt = OIPFVideoBroadcast_GetPlayPostionPeer(slim_nil, &instance);
		TDOMValue_SetInt(out_v, vInt);
		break;
	case SLIM_OIPFVIDEOBROADCAST_PLAYSPEED:
		vDouble = OIPFVideoBroadcast_GetPlaySpeedPeer(slim_nil, &instance);
		TDOMValue_SetDouble(out_v, vDouble);
		break;
	case SLIM_OIPFVIDEOBROADCAST_PLAYSPEEDS:
		obj = OIPFVideoBroadcast_newPlaySpeedsArrayObj(self, &instance);
		if (slim_nil != obj) {
			TDOMValue_SetObj(out_v, TJSThread_JSClass(self), obj);
		} else {
			TDOMValue_SetUndefined(out_v);
		}
		break;
#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT */

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static slim_bool
OIPFVideoBroadcastPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	TVideoBroadcastPData *pData = slim_nil;
	if (TDOMExt_GetPluginDataFromDomObj(self, in_obj, (slim_opaque*)&pData) == SLIM_E_WOULDBLOCK) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	switch(in_tokenID)
	{
	case SLIM_OIPFVIDEOBROADCAST_PLAYSTATE:
	case SLIM_OIPFVIDEOBROADCAST_FULLSCREEN:

#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	/* @TODO: to be implemented */
	case SLIM_OIPFVIDEOBROADCAST_PLAYBACKOFFSET:
	case SLIM_OIPFVIDEOBROADCAST_MAXOFFSET:
	case SLIM_OIPFVIDEOBROADCAST_RECORDINGSTATE:
	case SLIM_OIPFVIDEOBROADCAST_PLAYPOSITION:
	case SLIM_OIPFVIDEOBROADCAST_PLAYSPEED:
	case SLIM_OIPFVIDEOBROADCAST_PLAYSPEEDS:
#endif

		break;
	default:
		SLIM_DP(("OIPFVideoBroadcastPrototype_Set : Unsupported video broadcast object property"));
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static void
DOMBind_OIPFVideoBroadcastClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFVideoBroadcastAttributes[] = {
	{ SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_VIDEO, SLIM_T("COMPONENT_TYPE_VIDEO"), 20,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)0},
	{ SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_AUDIO, SLIM_T("COMPONENT_TYPE_AUDIO"), 20,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)1},
	{ SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_SUBTITLE, SLIM_T("COMPONENT_TYPE_SUBTITLE"), 23,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)2},
	{ SLIM_OIPFVIDEOBROADCAST_PLAYSTATE, SLIM_T("playState"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	{ SLIM_OIPFVIDEOBROADCAST_FULLSCREEN, SLIM_T("fullScreen"), 10, 
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_BOOL, 0},
	{ SLIM_OIPFVIDEOBROADCAST_PROGRAMMES, SLIM_T("programmes"), 10, 
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0},
	{ SLIM_OIPFVIDEOBROADCAST_CURRENTCHANNEL, SLIM_T("currentChannel"), 14, 
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0},

#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	{ SLIM_OIPFVIDEOBROADCAST_CONST_POSITION_START, SLIM_T("POSITION_START"), 14,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_VIDEOBROADCAST_POSITION_START},
			
	{ SLIM_OIPFVIDEOBROADCAST_CONST_POSITION_CURRENT, SLIM_T("POSITION_CURRENT"), 16,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_VIDEOBROADCAST_POSITION_CURRENT},
			
	{ SLIM_OIPFVIDEOBROADCAST_CONST_POSITION_END, SLIM_T("POSITION_END"), 12,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_VIDEOBROADCAST_POSITION_END},
			
	{ SLIM_OIPFVIDEOBROADCAST_ONPLAYSPEEDCHANGED, SLIM_T("onPlaySpeedChanged"),  18,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_FUNCTION, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_ONPLAYPOSITIONCHANGED, SLIM_T("onPlayPositionChanged"), 18,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_FUNCTION, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_PLAYBACKOFFSET, SLIM_T("playbackOffset"),  14,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_MAXOFFSET, SLIM_T("maxOffset"), 9,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_RECORDINGSTATE, SLIM_T("recordingState"),  14,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_ONRECORDINGEVENT, SLIM_T("onRecordingEvent"),  16,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_FUNCTION, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_PLAYPOSITION, SLIM_T("playPosition"),  12,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_PLAYSPEED, SLIM_T("playSpeed"), 9,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_NAN, 0},
			
	{ SLIM_OIPFVIDEOBROADCAST_PLAYSPEEDS, SLIM_T("playSpeeds"), 10,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_NAN, 0},
#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT */
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFVideoBroadcastMethods[] = {
	{ SLIM_T("getComponents"), 13, OIPFVideoBroadcastPrototype_getComponents, 1},
	{ SLIM_T("getCurrentActiveComponents"), 26, OIPFVideoBroadcastPrototype_getCurrentActiveComponents, 0},
	{ SLIM_T("selectComponent"), 15, OIPFVideoBroadcastPrototype_selectComponent, 0},
	{ SLIM_T("unselectComponent"), 17, OIPFVideoBroadcastPrototype_unselectComponent, 0},
	{ SLIM_T("bindToCurrentChannel"), 20, OIPFVideoBroadcastPrototype_bindToCurrentChannel, 0},
	{ SLIM_T("createChannelObject"), 19, OIPFVideoBroadcastPrototype_createChannelObject, 0},
	{ SLIM_T("getChannelConfig"), 16, OIPFVideoBroadcastPrototype_getChannelConfig, 0},
	{ SLIM_T("getVolume"), 9, OIPFVideoBroadcastPrototype_getVolume, 0},
	{ SLIM_T("nextChannel"), 11, OIPFVideoBroadcastPrototype_nextChannel, 0},
	{ SLIM_T("prevChannel"), 11, OIPFVideoBroadcastPrototype_prevChannel, 0},
	{ SLIM_T("release"), 7, OIPFVideoBroadcastPrototype_release, 0},
	{ SLIM_T("setChannel"), 10, OIPFVideoBroadcastPrototype_setChannel, 0},
	{ SLIM_T("setFullScreen"), 13, OIPFVideoBroadcastPrototype_setFullScreen, 0},
	{ SLIM_T("setVolume"), 9, OIPFVideoBroadcastPrototype_setVolume, 0},
	{ SLIM_T("stop"), 4, OIPFVideoBroadcastPrototype_stop, 0},
#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	{ SLIM_T("recordNow"), 
	9, 
	OIPFVideoBroadcastPrototype_recordNow, 
	1},
	{ SLIM_T("stopRecording"), 
	13, 
	OIPFVideoBroadcastPrototype_stopRecording, 
	0},
	{ SLIM_T("pause"), 
	5, 
	OIPFVideoBroadcastPrototype_pause, 
	0},
	{ SLIM_T("resume"), 
	6, 
	OIPFVideoBroadcastPrototype_resume, 
	0},
	{ SLIM_T("setSpeed"), 
	8, 
	OIPFVideoBroadcastPrototype_setSpeed, 
	1},
	{ SLIM_T("seek"), 
	4, 
	OIPFVideoBroadcastPrototype_seek, 
	2},
	{ SLIM_T("stopTimeshift"), 
	13, 
	OIPFVideoBroadcastPrototype_stopTimeshift, 
	0},
#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT */
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFVideoBroadcastClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST, /* fClassID */
	SLIM_T("VideoBroadcast"), /* fClassName */
	14, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("video/broadcast") }, 
		{ SLIM_T("vbo") }, 
		{ SLIM_T("video broadcast file (*.vbo)") }, 
		1
	}, /* fMIMETypeList */
	TNSPlugin_RegisterVideoBroadcastClass, /* fPluginRegistrar */
	DOMBind_OIPFVideoBroadcastClass_Init, /* fInitializer */
	cDOMExtOIPFVideoBroadcastMethods, /* fMethods */
	sizeof(cDOMExtOIPFVideoBroadcastMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFVideoBroadcastAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFVideoBroadcastAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFVideoBroadcastPrototype_Get, /* fAttributesGetter */
	OIPFVideoBroadcastPrototype_Set, /* fAttributesSetter */
	OIPFVideoBroadcast_New, /* fConstructor */
	OIPFVideoBroadcastObj_Finalize, /* fDestructor */
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
