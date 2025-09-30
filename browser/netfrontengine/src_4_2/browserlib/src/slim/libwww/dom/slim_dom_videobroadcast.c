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

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"
#include "libwww/dom/private/oipf_application_manager_private.h"
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV


/* VideoBroadcast plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFVideoBroadcastClass;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
static slim_bool isIndependentApplication(TScriptEngine in_engine, TDOMObj in_obj)
{

		TVideoBroadcastObjectValue *pluginJSData = slim_nil;
		TScriptEngineClass *engine_class;
		slim_handle handleJSData = slim_nil;
		TOIPFAppMgr appmgr;
		slim_pix apppix;
		iTOIPFAppMgr *iself;
		
		engine_class = TScriptEngine_Class(in_engine);
		handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
		pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
		
		appmgr = (TOIPFAppMgr) pluginJSData->fBrowserPane->fBrowserWindow->fAppMgr;
		apppix=pluginJSData->fBrowserPane->fBrowserWindow->fOipfApp;

		if(appmgr && apppix)
		{
			TOIPFApp* papp;
			iself = slim_handle_lock(appmgr);
			papp = TSpecList_LockItem(&(iself->fApps), apppix);
			if(!papp->fIsBroadcastRelated)
			{
				TSpecList_UnlockItem(&(iself->fApps), apppix);
				slim_handle_unlock(appmgr);
				return slim_true;
			}
			TSpecList_UnlockItem(&(iself->fApps), apppix);
			slim_handle_unlock(appmgr);
			
		}
		return slim_false;
}
#endif
NPError
vboNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TVideoBroadcastPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
    TVideoBroadcastObjectValue* pluginJSData;
	TBrowserWindow* bw;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);
	bw = TBrowserPane_BrowserWindow(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TVideoBroadcastPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}
	slim_memset(instance->pdata, 0, sizeof(TVideoBroadcastPluginData));

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
    {
		regobj = slim_handle_zeroalloc(sizeof(TVideoBroadcastObjectValue));
        pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
		pluginJSData->fOipfInstanceID.fBrowserWindow = bw;
		pluginJSData->fOipfInstanceID.fBrowserPane = pane;
		
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

        /* Internal JS object variables */
        pluginJSData->fFullScreen = slim_false;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceVideoBroadcast);
        slim_handle_unlock(regobj);
    }
	/* Executed if JS object exists */
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
	slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TVideoBroadcastPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fVideoBroadcastMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

 NPError
vboNPP_Destroy(NPP instance, NPSavedData** save)
{
	TVideoBroadcastPluginData *pluginData;
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TNSPlugin_Instance *plugin_instance;
#endif
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fVideoBroadcastMouseDownEventListener);
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	plugin_instance = instance->ndata;
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TVideoBroadcastObjectValue* pluginJSData;
		pluginJSData = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginJSData->fOipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}
	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

#ifdef PLUGIN_USE_WMP
slim_int OIPFVideoBroadcast_SetDrawEnable(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_bdrawenable)
{
	SLIM_DP(("Peer API call: OIPFVideoBroadcast_UpdateScreenRectanglePeer"));
	return SLIM_E_OK;
}

slim_int OIPFVideoBroadcast_GetDrawEnable(TOIPFInstanceID in_ctx,TOIPFInstanceID* in_instance, slim_bool* out_enableDraw)
{
	*out_enableDraw = slim_true;

	return SLIM_E_OK;
}
#endif /* PLUGIN_USE_WMP */

 void
vboNSPlugin_Progress(NPP instance)
{
	TVideoBroadcastPluginData *pluginData;
	TRect view_r, plugin_r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance;
    TVideoBroadcastObjectValue* pluginJSData = slim_nil;
	slim_handle handleJSData = slim_nil;

	pluginData = instance->pdata;
	pluginData->fMessage = SLIM_T("video/broadcast");
	npwindow = pluginData->fNPWindow;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;

	if (!npwindow || !npwindow->window)
		return;
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
	slim_handle_unlock(handleJSData);

	if (!APA_GetPluginRectByViewPort(instance, &view_r)) {
		/*if rect is failed then update OIPFRectanglepeer with 0,0,0,0 dimmensions to make it invisible*/
#ifdef PLUGIN_USE_WMP
		OIPFVideoBroadcast_SetDrawEnable(slim_nil, &pluginJSData->fOipfInstanceID,slim_false);
#endif /* PLUGIN_USE_WMP */
		return;
	}
	else
	{
#ifdef PLUGIN_USE_WMP
		OIPFVideoBroadcast_SetDrawEnable(slim_nil, &pluginJSData->fOipfInstanceID,slim_true);
#endif /* PLUGIN_USE_WMP */
	}
	

    handleJSData = pluginData->fPluginJSData;
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
if (	pluginData->fX != pluginData->fPrevX	|| pluginData->fY != pluginData->fPrevY
	||  pluginData->fWidth != pluginData->fPrevWidth || pluginData->fHeight != pluginData->fPrevHeight
	||  pluginData->fX	  != view_r.fX || pluginData->fY != view_r.fY
	||  pluginData->fWidth != view_r.fWidth || pluginData->fHeight != view_r.fHeight
	|| !pluginData->didDrawAfterResize) {

		pluginData->fPrevX	   = pluginData->fX		=view_r.fX;
		pluginData->fPrevY	   = pluginData->fY		=view_r.fY;
		pluginData->fPrevWidth  = pluginData->fWidth	=view_r.fWidth;
		pluginData->fPrevHeight = pluginData->fHeight =view_r.fHeight;

		pluginData->didDrawAfterResize = slim_true;

		TRect_SetXYWH(&plugin_r, 0, 0, npwindow->width, npwindow->height);

		if (pluginJSData && !pluginJSData->fFullScreen) {
			if(SLIM_E_OK == OIPFVideoBroadcast_UpdateScreenRectanglePeer(slim_nil, &pluginJSData->fOipfInstanceID,
						pluginData->fX, pluginData->fY, pluginData->fWidth, pluginData->fHeight)) {
				/* do something */
			} else {
				/*do else*/
			}
		}

		APA_InvalRect(instance, pluginData->fNPWindow->window, &plugin_r);
		APA_UpdateWindow(instance, pluginData->fNPWindow->window);
	}
	slim_handle_unlock(handleJSData);
}

NPError
vboNPP_SetWindow(NPP instance, NPWindow* window)
{
    TVideoBroadcastObjectValue *pluginJSData;
	TVideoBroadcastPluginData *pluginData = slim_nil;
	slim_int result = 0;
	TNSPlugin_Instance *plugin_instance = slim_nil;
	slim_handle handleJSData = slim_nil;

	plugin_instance = instance->ndata;
	pluginData = instance->pdata;
	pluginData->fNPWindow = window;
	pluginData->fStream = slim_nil;


    handleJSData = pluginData->fPluginJSData;
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	if (!pluginJSData->fFullScreen) {
		if (pluginData->fX != window->x) {
			pluginData->fX = window->x;
			pluginData->didDrawAfterResize = slim_false;
		}
		if (pluginData->fY != window->y) {
			pluginData->fY = window->y;
			pluginData->didDrawAfterResize = slim_false;
		}
		if (pluginData->fWidth != window->width) {
			pluginData->fWidth = window->width;
			pluginData->didDrawAfterResize = slim_false;
		}
		if (pluginData->fHeight != window->height) {
			pluginData->fHeight = window->height;
			pluginData->didDrawAfterResize = slim_false;
		}
	}

	if ( (!pluginData->didDrawAfterResize) && (window->window) ) {
		APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, vboNSPlugin_Progress);
	}
	else {
		APA_KillTimer(instance);
	}

	slim_handle_unlock(handleJSData);
	return NPERR_NO_ERROR;
}

NPError
vboNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TVideoBroadcastPluginData *pluginData;

	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

NPError
vboNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TVideoBroadcastPluginData *pluginData;

	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

#ifdef _WIN32
TWWWImage
vboNSPlugin_GetBuiltInImage(NPP instance, slim_int in_id)
{
    TBrowser *browser;
	
    if (in_id < 0 || in_id >= SLIM_BUILTINIMAGES)
        return slim_nil;
	
    browser = APA_Browser(instance);
    if (!browser)
        return slim_nil;
    return browser->fPageDepotClass.fBuiltinImage[in_id];
}
#endif /* win32 */

void
vboNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r, TRect *r2window)
{
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	TFontStyle font_style;
	TAWSFont font;
#endif
	TAWSEmbedWindow window;
	TVideoBroadcastPluginData *pluginData;
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	slim_char buf[64], *s, *mes;
#endif

#ifdef _WIN32
	TWWWImage builtin_image;   /* for original BuiltInImage */
	TWWWPixelMap *pixmap = slim_nil;
	TWWWPixelMap resized_pixmap; /* for resized image */
	TWWWPixelMapClassPool fPixelMapClassPool;
#endif
	pluginData = instance->pdata;
	window = pluginData->fNPWindow->window;
#ifdef STB_PATCH_PAINT_AVAREA_TRANSPARENT
 /* transparent rectangles of video broadcast object  */
	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_TRANSPARENT);
#else 
	mes = pluginData->fMessage;

	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_BLUE);
#ifdef _WIN32
	builtin_image = vboNSPlugin_GetBuiltInImage(instance, SLIM_BUILTINIMAGE_VBOPLUGIN);
	if (builtin_image)
		pixmap = TWWWImage_LockPixelMap(builtin_image, 0);
	
	/* Initialize image for resizing */
	WWWPixelMap_Initialize(&fPixelMapClassPool);
	TWWWPixelMap_Initialize(&resized_pixmap, &fPixelMapClassPool);
	if (pixmap) {
		TWWWPixelMap_SetType(&resized_pixmap, pixmap->fPixelMapType);
		TWWWPixelMap_SetSize(&resized_pixmap, pixmap->fWidth, pixmap->fHeight);
		
		/* and resize from builtin_image size to r2window size */
		if ( TWWWPixelMap_Resize(pixmap, r2window->fWidth, r2window->fHeight, &resized_pixmap) ) {
			/* and finally set resized image as VideoBroadcast background */
			APA_BitBlt(instance, window, in_dc, &resized_pixmap, in_r, in_r->fX, in_r->fY);
		}
	}
	
	/* Unlock and finalize */
	if (builtin_image)
		TWWWImage_UnlockPixelMap(builtin_image, 0);
	TWWWPixelMap_Finalize(&resized_pixmap);
	WWWPixelMap_Finalize(&fPixelMapClassPool);
#endif /* win32*/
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
#endif /* STB_PATCH_PAINT_AVAREA_TRANSPARENT */
}

int16
vboNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TVideoBroadcastPluginData *pluginData;
	TRect r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance = slim_nil;
	TRect out_r = {0,0,0,0};

	pluginData = instance->pdata;
	npwindow = pluginData->fNPWindow;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
#ifndef WIN32
		APA_FillRect(instance, pluginData->fNPWindow->window, aws_event->fAWSDC, &aws_event->fRect, SLIM_COLOR_TRANSPARENT);
#else
		TRect_SetXYWH(&out_r, pluginData->fX, pluginData->fY, pluginData->fWidth, pluginData->fHeight);
		vboNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect, &out_r);
#endif

		break;
	case SLIM_EVENT_MOUSEDOWN:
		if (!npwindow || !npwindow->window)
			break;
		TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
		pluginData->fMessage = SLIM_T("mousedown");
		APA_InvalRect(instance, pluginData->fNPWindow->window, &r);
		APA_UpdateWindow(instance, pluginData->fNPWindow->window);
		if (pluginData->fStream) {
			NPN_DestroyStream(instance, pluginData->fStream, NPRES_USER_BREAK);
			pluginData->fStream = slim_nil;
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

/* register class */

 slim_bool
TNSPlugin_InitializeVideoBroadcastClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

 void
TNSPlugin_FinalizeVideoBroadcastClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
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
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = vboNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS( cDOMExtOIPFVideoBroadcastClass.fMIMETypeList.fMIMEName[0]);
	plugin_class.fDescription = String_NewCS( cDOMExtOIPFVideoBroadcastClass.fMIMETypeList.fMIMEDescription[0]);
	plugin_class.fMIMEType = String_NewCS( cDOMExtOIPFVideoBroadcastClass.fMIMETypeList.fMIMETypes[0]);
	plugin_class.fSuffixes = String_NewCS( cDOMExtOIPFVideoBroadcastClass.fMIMETypeList.fMIMEExtensions[0]);
	plugin_class.fFileOpenName = String_NewCS( cDOMExtOIPFVideoBroadcastClass.fMIMETypeList.fMIMEFileOpen[0]);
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

void
OIPFVideoBroadcastPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_int avcomponentslength = 0;
	slim_int component_type = -1;
	slim_int i = 0;
	TDOMObj obj = slim_nil;
	TOIPFAVComponentProperty property;
	slim_char * strProperty = slim_nil;
	slim_int count = 0;
	TAVComponentArrayObjectValue* arrval;
	slim_handle h;

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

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
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	avcomponentslength = OIPFVideoBroadcast_GetNumAVComponentsPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, component_type);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(avcomponentslength)
	{
#endif
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponentArray, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_GETCOMPONENTS);

	h = TDOMObj_GetObjectValue(engine_class, obj);
	arrval = (TAVComponentArrayObjectValue*)slim_handle_lock(h);
	TSpecArray_Initialize(&arrval->fList,sizeof(TDOMObj));
	
		

	property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;

	for(i = 0; i < avcomponentslength; i++) {
		TString idstr = slim_nil;
		slim_int propertygetstatus = SLIM_E_GENERIC;
		OIPFVideoBroadcast_GetAVComponentIDByIndexPeer(slim_nil, &pluginJSData->fOipfInstanceID, component_type, i, (OIPFString*)&idstr);
		strProperty = TString_Lock(idstr);
		TString_Unlock(idstr);
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK )
		{
			if (property.fPropertyValue.fType == component_type)
			{
				TDOMObj avobj;
				avobj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponent, slim_nil, obj, (TString)idstr, SLIM_DOMEXT_CREATIONREASON_INDEXED_VIDEOBROADCAST_AVCOMPONENTARRAY_GETCOMPONENT);
				if (!avobj) {
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
					slim_handle_unlock(handleJSData);
					return;
				}

				TSpecArray_Append(&arrval->fList,&avobj);
				count++;
			}
		}
	}

	slim_handle_unlock(h);
	TScriptEngine_SetReturn_obj(in_engine, obj);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	}
	else
	{
		TDOMValue v;
		TDOMValue_SetUndefined(&v);
		TScriptEngine_SetReturn_value(in_engine, &v);
	}
#endif
	slim_handle_unlock(handleJSData);
}

void
OIPFVideoBroadcastPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class = slim_nil;
	slim_handle handleJSData = slim_nil;
	slim_int avcomponentslength = 0;
	slim_int avComponentsLengthOfCurrentType = 0;
	slim_int component_type = -1;
	slim_int i = 0;
	TDOMObj obj = slim_nil;
	TAVComponentArrayObjectValue* arrval;
	slim_handle h;

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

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
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	avcomponentslength= OIPFVideoBroadcast_GetNumActiveAVComponentsPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, component_type);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(avcomponentslength)
	{
#endif
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponentArray, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_GETCOMPONENTS);
	h = TDOMObj_GetObjectValue(engine_class, obj);
	arrval = (TAVComponentArrayObjectValue*)slim_handle_lock(h);
	TSpecArray_Initialize(&arrval->fList,sizeof(TDOMObj));

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		slim_char* avId = slim_nil;
		TDOMObj avobj;
		TOIPFAVComponentProperty avProperty;
		avProperty.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;
		OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer(slim_nil, &pluginJSData->fOipfInstanceID, component_type, i, (OIPFString*)&idstr);
		avId = TString_Lock(idstr);
		if (!avId || SLIM_E_OK != OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, avId, &avProperty))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			slim_handle_unlock(handleJSData);
			return;
		}
		TString_Unlock(idstr);
		if (avProperty.fPropertyValue.fType != component_type)
		{
			/* if AVComponent is not of the wanted type, it will not be added to the resulting array */
			continue;
		}
		avobj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponent, slim_nil, obj, (TString)idstr, SLIM_DOMEXT_CREATIONREASON_INDEXED_VIDEOBROADCAST_AVCOMPONENTARRAY_GETCOMPONENT);
		if (!avobj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			slim_handle_unlock(handleJSData);
			return;
		}
		TSpecArray_Append(&arrval->fList,&avobj);
		
		avComponentsLengthOfCurrentType++;
	}

	slim_handle_unlock(h);
	TScriptEngine_SetReturn_obj(in_engine, obj);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	}
	else
	{
		TDOMValue v;
		TDOMValue_SetUndefined(&v);
		TScriptEngine_SetReturn_value(in_engine, &v);
	}
#endif
	slim_handle_unlock(handleJSData);
}

 void
OIPFVideoBroadcastPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pData = slim_nil;
	TDOMObj paramTarget = slim_nil;
	TAVComponentObjectValue * pData2 = slim_nil;
	slim_handle paramHndl = slim_nil;

	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 0, &paramTarget)) {
		return;
	}

	if (paramTarget->fUserData1 != SLIM_DOM822_IF_AVComponent)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	paramHndl = TDOMObj_GetObjectValue(engine_class, paramTarget);
	SLIM_ASSERT(paramHndl != slim_nil);
	if (paramHndl)
 	{
		slim_char* id = slim_nil;
		slim_handle hndl = slim_nil;
		pData2 = (TAVComponentObjectValue*)slim_handle_lock(paramHndl);

		id = TString_Locate(pData2->fId);
		TString_Unlocate(pData2->fId);
		slim_handle_unlock(paramHndl);

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pData = (TVideoBroadcastObjectValue*)slim_handle_lock(hndl);
		if (SLIM_E_GENERIC == OIPFVideoBroadcast_SelectComponentPeerWrapper(slim_nil, &pData->fOipfInstanceID, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			slim_handle_unlock(hndl);
			return;
		}
		slim_handle_unlock(hndl);
	}
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFVideoBroadcastPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pData = slim_nil;
	TDOMObj paramTarget = slim_nil;
	TAVComponentObjectValue * pData2 = slim_nil;
	slim_handle paramHndl = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);


	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 0, &paramTarget)) {
		return;
	}

	if (paramTarget->fUserData1 != SLIM_DOM822_IF_AVComponent)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	paramHndl = TDOMObj_GetObjectValue(engine_class, paramTarget);
	SLIM_ASSERT(paramHndl != slim_nil);
	if (paramHndl)
	{
		slim_char* id = slim_nil;
		slim_handle hndl = slim_nil;
		pData2 = (TAVComponentObjectValue*)slim_handle_lock(paramHndl);

		id = TString_Locate(pData2->fId);
		TString_Unlocate(pData2->fId);
		slim_handle_unlock(paramHndl);

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pData = (TVideoBroadcastObjectValue*)slim_handle_lock(hndl);
		if (SLIM_E_GENERIC == OIPFVideoBroadcast_UnselectComponentPeerWrapper(slim_nil, &pData->fOipfInstanceID, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			slim_handle_unlock(hndl);
			return;
		}
		slim_handle_unlock(hndl);
	}
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFVideoBroadcastPrototype_bindToCurrentChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif
	OIPFVideoBroadcast_SetChannelPeer(slim_nil, &pluginJSData->fOipfInstanceID, OIPF_SETCHANNEL_BINDCURRENT, slim_nil, slim_false, slim_nil,0);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_createChannelObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_int paramcount = 0;
	slim_int paramIdTypeValue = -1;
	TDOMObj channelObj = slim_nil;
	slim_int onid = 0;
	slim_int tsid = 0;
	slim_int sid = 0;
	slim_int sourceID = 0;
	TDOMString dsd = slim_nil;
	TDOMString ipBroadcastID = slim_nil;
	TString ccid = slim_nil;
	slim_int channelCreateResult = SLIM_E_GENERIC;

 	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
    /* Get number of parameters and check it */
	paramcount = TDOMArgs_Length(in_argv);

    if (3 != paramcount && 6 != paramcount) {
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
        return;
    }

    /* processing parameter Integer idType */
    if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &paramIdTypeValue)) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
    }

    if (3 == paramcount) {
        if (CHANNEL_ID_DVB_SI_DIRECT != paramIdTypeValue) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
        }
		/* processing parameter String dsd */
        if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 1, &dsd)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
        }
		/* processing parameter Integer sid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 2, &sid)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
		}

        pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
		OIPFVideoBroadcast_CreateChannelCCIDDirectPeer(slim_nil, &pluginJSData->fOipfInstanceID, TDOMString_Lock(dsd), sid, (OIPFString*)&ccid);
        slim_handle_unlock(handleJSData);
        TDOMString_Unlock(dsd);
		TDOMString_Delete(dsd);

		if (!ccid){
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}

		channelObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)ccid, SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_CREATECHANNELOBJECT);
		TString_Delete(ccid);

		if (slim_nil != channelObj) {
            TScriptEngine_SetReturn_obj(in_engine, channelObj);
		} else {
            TScriptEngine_SetReturn_void(in_engine);
		}
    } else { /* 6 arguments version */
		switch (paramIdTypeValue) {

			/* fall through */
		case CHANNEL_ID_ANALOG:
		case CHANNEL_ID_DVB_C:
		case CHANNEL_ID_DVB_S:
		case CHANNEL_ID_DVB_T:
		case CHANNEL_ID_DVB_SI_DIRECT:
		case CHANNEL_ID_DVB_C2:
		case CHANNEL_ID_DVB_S2:
		case CHANNEL_ID_DVB_T2:
		case CHANNEL_ID_ISDB_C:
		case CHANNEL_ID_ISDB_S:
		case CHANNEL_ID_ISDB_T:
		case CHANNEL_ID_ATSC_T:
		case CHANNEL_ID_IPTV_SDS:
		case CHANNEL_ID_IPTV_URI:
			break;

		default:
            TScriptEngine_SetReturn_void(in_engine);
            return;
		}

		/* processing parameter Integer onid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 1, &onid)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
        }

		/* processing parameter Integer tsid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 2, &tsid)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
        }

		/* processing parameter Integer sid */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 3, &sid)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
        }

		/* processing parameter Integer sourceID */
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 4, &sourceID)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
		}

		/* processing parameter String ipBroadcastID */
		if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 5, &ipBroadcastID)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
		}

        pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
		channelCreateResult = OIPFVideoBroadcast_CreateChannelCCIDPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, paramIdTypeValue, onid, tsid, sid, sourceID, TDOMString_Lock(ipBroadcastID), (OIPFString*)&ccid);
		slim_handle_unlock(handleJSData);
        TDOMString_Unlock(ipBroadcastID);
		TDOMString_Delete(ipBroadcastID);

		if (channelCreateResult != SLIM_E_OK) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}

		channelObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)ccid, SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_CREATECHANNELOBJECT);
		TString_Delete(ccid);

        if (!channelObj) {
            TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
            return;
        }
        TScriptEngine_SetReturn_obj(in_engine, channelObj);
    }
}

 void
OIPFVideoBroadcastPrototype_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif

	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_ChannelConfig, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_GETCHANNELCONFIG);
	if (!obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
}

 void
OIPFVideoBroadcastPrototype_getVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_int result = 0;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif
	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	result = OIPFVideoBroadcast_GetVolumePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_long(in_engine, result);
}

 void
OIPFVideoBroadcastPrototype_nextChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif
	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	OIPFVideoBroadcast_SetChannelPeer(slim_nil, &pluginJSData->fOipfInstanceID, OIPF_SETCHANNEL_NEXT, slim_nil, slim_false, slim_nil, 0);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_prevChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif
	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	OIPFVideoBroadcast_SetChannelPeer(slim_nil, &pluginJSData->fOipfInstanceID, OIPF_SETCHANNEL_PREVIOUS, slim_nil, slim_false, slim_nil, 0);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_release(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif
	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	OIPFVideoBroadcast_ReleasePeer(slim_nil, &pluginJSData->fOipfInstanceID);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	OIPFVideoBroadcast_StopPeer(slim_nil, &pluginJSData->fOipfInstanceID);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_void(in_engine);
}

slim_bool OIPFChannelPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);

void
OIPFVideoBroadcastPrototype_setChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	slim_int iftype;
	TDOMValue v;
	/* dummys for now */
	TOIPFContext ctx = slim_nil;
	TDOMObj channel = slim_nil;
	slim_bool trickplay = slim_false;
	TDOMString cadduDom;
	slim_char* caddu;
	slim_int offset = 0;
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TDOMValue channelv;
	TDOMString channdomstr;
	slim_char* channccidstr;
#endif
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	paramcount = TDOMArgs_Length(in_argv);
#ifndef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	if (paramcount > 3)
#else
	if (paramcount > 4)
#endif
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/* processing parameter Channel channel */
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_IsObj(&v)) {
#ifdef STB_PATCHES_225
		if (TDOMValue_IsNull(&v) || (paramcount == 0)) {  /* in case setChannel(null, opt, opt);*/
			handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
			pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
			OIPFVideoBroadcast_SetChannelPeerWrapper(ctx, &pluginJSData->fOipfInstanceID, OIPF_SETCHANNEL_SPECIFIC, slim_nil, slim_false, slim_nil, 0);
			/* (x,x,x, channccidstr, trickplay, contentAccessDescriptor, offset)
			* trickplay is a hint to the receiver that it may allocate resources,
			* CAD contains information about IPTV channels 
			* the channel is given free, so both values are not needed and set to null/false */
			slim_handle_unlock(handleJSData);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
#endif /* STB_PATCHES_225 */		

		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

	if (1 > paramcount)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	iftype = TDOMObj_GetInterface(engine_class, TDOMValue_GetObj(&v));
	if (iftype != SLIM_DOM822_IF_Channel) {
		/* parameter is not of type Channel */
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	channel = TDOMValue_GetObj(&v);
/* @WB fails with NF 4.1, object returns some meaningles values, please review this
   code, temporary fix is below */
#if 0
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TJSObject_InvokeGetSS(in_engine, channel, SLIM_T("ccid"), 4, &channelv);
	
	if (TDOMValue_IsDOMString(&channelv)) {
		channdomstr = TDOMValue_ToDOMString(in_engine, &channelv);
		channccidstr = TDOMString_Lock(channdomstr);
		TDOMString_Unlock(channdomstr);
	} else {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
#endif
#endif /* 0 */
    OIPFChannelPrototype_Get(in_engine, channel, SLIM_TKID_DOM822A_ccid, &channelv);
    if (TDOMValue_IsDOMString(&channelv)) {
		channdomstr = TDOMValue_ToDOMString(in_engine, &channelv);
		
		if(!channdomstr) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		
		channccidstr = TDOMString_Lock(channdomstr);
    } else {
        TScriptEngine_SetTypeError(in_engine);
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

	if (paramcount > 1) {
		/* processing parameter Boolean trickplay */
		TDOMArgs_GetItem(in_argv, 1, &v);
		if (!TDOMValue_IsBool(&v))
		{
			TScriptEngine_SetTypeError(in_engine);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(channdomstr);
			TDOMString_Delete(channdomstr);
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
			TDOMString_Unlock(channdomstr);
			TDOMString_Delete(channdomstr);
			return;
		}
	}
	cadduDom = TDOMValue_ToDOMString(in_engine, &v);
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
			TDOMString_Unlock(channdomstr);
			TDOMString_Delete(channdomstr);
			TDOMString_Unlock(cadduDom);
			TDOMString_Delete(cadduDom);
			return;
		}
	}
	if (!TDOMValue_ToInt32(&v, in_engine, &offset))
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		TDOMString_Unlock(channdomstr);
		TDOMString_Delete(channdomstr);
		TDOMString_Unlock(cadduDom);
		TDOMString_Delete(cadduDom);
		return;
	}
#endif

	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	OIPFVideoBroadcast_SetChannelPeer(ctx, &pluginJSData->fOipfInstanceID, OIPF_SETCHANNEL_SPECIFIC, channccidstr, trickplay, caddu, offset);
#else
	/* TODO: Get TOIPFChannel *in_channel to call function */
	OIPFVideoBroadcast_SetChannelPeer(ctx, &pluginJSData->fOipfInstanceIDD, OIPF_SETCHANNEL_SPECIFIC, slim_nil, trickplay, caddu, offset);
#endif
	slim_handle_unlock(handleJSData);

	TDOMString_Unlock(channdomstr);
	TDOMString_Delete(channdomstr);

	TDOMString_Unlock(cadduDom);
	TDOMString_Delete(cadduDom);
	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool fullscreen;
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif
	if (!TDOMUtil_processDOMArg_Bool(in_engine, in_argv, slim_true, 0, &fullscreen)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	OIPFVideoBroadcast_SetFullScreenPeer(slim_nil, &pluginJSData->fOipfInstanceID, fullscreen);
	pluginJSData->fFullScreen = fullscreen;

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_int volume;
	slim_int success;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(isIndependentApplication(in_engine,in_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#endif

	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &volume)) {
		return;
	}

	if (volume < 0) {
		volume = 0;
	}
	if (volume > 100) {
		volume = 100;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	if (volume == OIPFVideoBroadcast_GetVolumePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID)) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		slim_handle_unlock(handleJSData);
		return;
	}

	success = OIPFVideoBroadcast_SetVolumePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, volume);
	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, success == SLIM_E_OK);
}

#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
void
OIPFVideoBroadcastPrototype_recordNow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_int duration;
	TDOMString id_str = slim_nil;
	slim_int recordingResult;
	TString recordingID = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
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

	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
	recordingResult = OIPFVideoBroadcast_RecordNowPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, duration, (OIPFString*)&recordingID);
	slim_handle_unlock(handleJSData);

	if (SLIM_E_GENERIC == recordingResult) {
		TJSThread_ReturnSetUndefined(in_engine);
		return;
	}

	id_str = DOMString_NewTS(recordingID);
	if (recordingResult != SLIM_E_OK || slim_nil == id_str) {
		TJSThread_ReturnSetUndefined(in_engine);
	} else {
		TScriptEngine_SetReturn_DOMString(in_engine, id_str);
		TDOMString_Delete(id_str);
	}
	TString_Delete(recordingID);
}

 void
OIPFVideoBroadcastPrototype_stopRecording(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);
	OIPFVideoBroadcast_StopRecordingPeer(slim_nil, &pluginJSData->fOipfInstanceID);
	slim_handle_unlock(handleJSData);

	TScriptEngine_SetReturn_void(in_engine);
}

 void
OIPFVideoBroadcastPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_bool result;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	result = OIPFVideoBroadcast_PausePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

 void
OIPFVideoBroadcastPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_bool result;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	result = OIPFVideoBroadcast_ResumePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

 void
OIPFVideoBroadcastPrototype_setSpeed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_double speed;
	slim_bool result;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	/* Number speed */
	if (!TDOMUtil_processDOMArg_Double(in_engine, in_argv, slim_true, 0, &speed)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	result = OIPFVideoBroadcast_SetSpeedPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, speed);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

 void
OIPFVideoBroadcastPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	TDOMValue v;
	slim_int reference;
	slim_int offset;
	slim_bool result;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 2)) {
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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	result = OIPFVideoBroadcast_SeekPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, offset, (OIPFVideoBroadcastSeekOriginEnum)reference);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

 void
OIPFVideoBroadcastPrototype_stopTimeshift(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;
	slim_bool result;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	result = OIPFVideoBroadcast_StopTimeshiftPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);

	slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

TJSObject
OIPFVideoBroadcast_newPlaySpeedsArrayObj(TScriptEngine in_engine, TOIPFInstanceID* in_instance, slim_int in_len)
{
	jsFState *state;
	jsFCellObject *obj;
	TJSObject self;
	slim_int i;
	
	state = sii_reint_cast(jsbFThread *, in_engine->fThread);
	obj = jsFState_NewCellArrayObject(state, 0, sii_nil);
	if (!obj) {
		return slim_nil;
	}
	
	self = sii_down_cast(TJSObject, obj);
	
	SLIM_ASSERT(!TJSCell_BelongsToTJSClassGC(&obj->b));
	if (TJSCell_BelongsToTJSClassGC(&obj->b)) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
	
	{
		jsFState *state;
		jsFValue propname, v;
		
		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		
		v = jsFValue_NumberUInt32ToValue(in_len, state);
		if (jsFValue_Failed(v)) {
			return sii_false;
		}
		propname = jsFValue_ValueOfCell(jsFState_StockIdent(state, SII_VCID_JSID_length));
		
		jsFCellObject_Put(sii_reint_cast(jsFCellObject *, self), state, propname, v); /* Ugh! = return value not handled */
	}
	for(i=0;i<in_len;i++)
	{
		jsFState *state;
		jsFValue val;
		slim_double dbl;
		
		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		dbl = OIPFVideoBroadcast_GetPlaySpeedForIndexPeerWrapper(slim_nil, in_instance,i);
		val = jsFValue_NumberFiniteDoubleToValue(dbl, state);
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, self), state, i, val); /* Ugh! = return value not handled */
	}

	return self;

}
#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT*/

 slim_bool
OIPFVideoBroadcast_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	return slim_true;
}

void
OIPFVideoBroadcastObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TVideoBroadcastObjectValue* pluginJSData;
	slim_handle handleJSData;

	handleJSData = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (handleJSData)
	{
		slim_bool unregister;
		TDOMExt_ObjectHolder holder;
		holder = TDOMExt_GetObjectHolderByScriptEngineClass(in_engine_class);
		unregister = TDOMExtObjectHolder_UnregisterObjectValueByDomObj(holder, in_obj, handleJSData);
		if (unregister)
		{
			pluginJSData = slim_handle_lock(handleJSData);

			TDOMExt_UnregisterInstance(&pluginJSData->fOipfInstanceID);

			slim_handle_unlock(handleJSData);
			slim_handle_free(handleJSData);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFVideoBroadcastPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TVideoBroadcastObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_handle handleJSData = slim_nil;

#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	slim_int vInt;
	slim_double vDouble;
#endif

	engine_class = TScriptEngine_Class(self);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TVideoBroadcastObjectValue*)slim_handle_lock(handleJSData);

	switch(in_tokenID)
	{
	case SLIM_TKID_DOM1A_playState:
		{
			OIPFVideoBroadCastPlaystateEnum eCurrentState;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
			if(isIndependentApplication(self,in_obj))
			{
				eCurrentState=OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED;
			}
			else
#endif
			eCurrentState = OIPFVideoBroadcast_GetPlayStatePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
			TDOMValue_SetInt(self, out_v,eCurrentState);
		}
		break;
	case SLIM_TKID_DOM1A_fullScreen:
		{
			slim_bool bFullScreenMode = OIPFVideoBroadcast_GetFullScreenPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
			TDOMValue_SetBool(out_v,bFullScreenMode);
		}
		break;
	case SLIM_TKID_DOM1A_programmes:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ProgrammeCollection, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_ATTR_VIDEOBROADCAST_PROGRAMMES);
			if (slim_nil != obj) {
				TDOMValue_SetObj(out_v, engine_class, obj);
			} else {
				TDOMValue_SetUndefined(out_v);
			}
		}
		break;
	case SLIM_TKID_DOM1A_currentChannel:
		{
			TDOMObj obj;
			TString peerChannelId = slim_nil;

#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
			if(isIndependentApplication(self,in_obj))
			{
				TDOMValue_SetNull(out_v);
				return slim_true;
			}
#endif	
			OIPFVideoBroadcast_GetCurrentChannelPeer(slim_nil, &pluginJSData->fOipfInstanceID, (OIPFString*)&peerChannelId);
			if (!peerChannelId) {
				slim_handle_unlock(handleJSData);
				return slim_false;
			}
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)peerChannelId, SLIM_DOMEXT_CREATIONREASON_ATTR_VIDEOBROADCAST_CURRENTCHANNEL);
			if (slim_nil != obj) {
				TDOMValue_SetObj(out_v, engine_class, obj);
			} else {
				TDOMValue_SetUndefined(out_v);
			}
		}
		break;
	case SLIM_TKID_DOM822A_currentChannel:
		/* Ugh! This needs to be implemented */
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
	case SLIM_TKID_DOM1A_playbackOffset:
		vInt = OIPFVideoBroadcast_GetPlaybackOffsetPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
		TDOMValue_SetInt(self, out_v, vInt);
		break;
	case SLIM_TKID_DOM1A_maxOffset:
		vInt = OIPFVideoBroadcast_GetMaxOffsetPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
		TDOMValue_SetInt(self, out_v, vInt);
		break;
	case SLIM_TKID_DOM1A_recordingState:
		vInt = OIPFVideoBroadcast_GetRecordingStatePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
		TDOMValue_SetInt(self, out_v, vInt);
		break;
	case SLIM_TKID_DOM1A_playPosition:
		vInt = OIPFVideoBroadcast_GetPlayPostionPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
		TDOMValue_SetInt(self, out_v, vInt);
		break;
	case SLIM_TKID_DOM1A_playSpeed:
		vDouble = OIPFVideoBroadcast_GetPlaySpeedPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
		TDOMValue_SetDouble(self, out_v, vDouble);
		break;

	case SLIM_TKID_DOM1A_playSpeeds:
		{
			TDOMObj obj;
			slim_int playspeedscount;
			playspeedscount = OIPFVideoBroadcast_GetNumPlaySpeedsPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
			obj = OIPFVideoBroadcast_newPlaySpeedsArrayObj(self, &pluginJSData->fOipfInstanceID, playspeedscount);
			if (slim_nil != obj) {
				TDOMValue_SetObj(out_v, TJSThread_JSClass(self), obj);
			} else {
				TDOMValue_SetUndefined(out_v);
			}
		}
		break;
#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT */
	case SLIM_TKID_DOM1A_COMPONENT_TYPE_VIDEO:
		TDOMValue_SetInt(self, out_v, 0);
		break;
	case SLIM_TKID_DOM1A_COMPONENT_TYPE_AUDIO:
		TDOMValue_SetInt(self, out_v, 1);
		break;
	case SLIM_TKID_DOM1A_COMPONENT_TYPE_SUBTITLE:
		TDOMValue_SetInt(self, out_v, 2);
		break;
	case SLIM_TKID_DOM1A_POSITION_START:
		TDOMValue_SetInt(self, out_v, 0);
		break;
	case SLIM_TKID_DOM1A_POSITION_CURRENT:
		TDOMValue_SetInt(self, out_v, 1);
		break;
	case SLIM_TKID_DOM1A_POSITION_END:
		TDOMValue_SetInt(self, out_v, 2);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_TKID_DOM1A_timeShiftSynchronized:
		{
			slim_bool synch= OIPFVideoBroadcast_GetTimeShiftSynchronisedPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
			TDOMValue_SetBool(out_v,synch);
			break;
		}
#endif
	default:
		SLIM_ASSERT(slim_false);
		slim_handle_unlock(handleJSData);
		TDOMValue_SetUndefined(out_v);
        TScriptEngine_SetReturn_void(self);
		return slim_true;
	}
	slim_handle_unlock(handleJSData);
	return slim_true;
}

 slim_bool
OIPFVideoBroadcastPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	switch(in_tokenID)
	{
	default:
		SLIM_DP(("OIPFVideoBroadcastPrototype_Set : Unsupported video broadcast object property"));
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

void
OIPFVideoBroadcastObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TVideoBroadcastObjectValue* pluginJSData;
	TScriptEngineClass *engine_class;

	TDOMExt_ObjectHolder holder;
	slim_pix outline_pix, outpix;
	slim_handle regobj;
	TPageOutline* outline;
	TDOMBind* bind;

    outline_pix = (slim_pix)in_ctor_ctx;
	outline = (TPageOutline*)in_ctor_param;
	engine_class = TScriptEngine_Class(self);
	holder = TDOMExt_GetObjectHolderByScriptEngineClass(engine_class);

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
    if (!regobj)
	{
		slim_int ret;
		TPageEditor* fEditor;
		slim_pix fElementPix;

#ifndef STB_PATCHES_233_TIMING_PLUGIN_JS
		if (SLIM_DOMEXT_CREATIONREASON_JSBIND == in_reason) {
			/* We expect .*NPP_New to already have initialized regobj. 
			   As it has not yet done, we wait.
			   Waiting only needed for visible plugins (vbo and AV)
			*/
			TScriptEngine_WouldBlock(self);
			return;
		}
#endif /* STB_PATCHES_233_TIMING_PLUGIN_JS */

		ret = TDOMObj_GetElementPix2(self, in_obj, &fEditor, &fElementPix);
		if (ret != SLIM_E_OK) {
			return;
		}

		regobj = slim_handle_zeroalloc(sizeof(TVideoBroadcastObjectValue));
		pluginJSData = slim_handle_lock(regobj);


		bind = TDOMObj_GetBind(engine_class,in_obj);
		pluginJSData->fOipfInstanceID.fBrowserWindow = bind->fSelfPane->fBrowserWindow;
		pluginJSData->fOipfInstanceID.fBrowserPane = bind->fSelfPane;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceVideoBroadcast);

		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;
		pluginJSData->fIsAppendedToDOM = slim_false;

		/* Internal JS object variables */
		pluginJSData->fFullScreen = slim_false;
		slim_handle_unlock(regobj);
	}

	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

 void
DOMBind_OIPFVideoBroadcastClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFVideoBroadcastClass =
{
	SLIM_DOM1_IF_VideoBroadcast,
	SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST, /* fClassID */
	SLIM_T("VideoBroadcast"), /* fClassName */
	14, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_VISUAL | SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("VideoBroadcast plugin name") },			/*  fMIMEName */
		{ SLIM_T("VideoBroadcast plugin description") },	/*  fMIMEDescription */
		{ SLIM_T("video/broadcast") },						/*  fMIMETypes */
		{ SLIM_T("vbo") },									/*  fMIMEExtensions */
		{ SLIM_T("VideoBroadcast plugin file (*.vbo)") },	/*  fMIMEFileOpen */
		1 /* fNumMimeTypes */
	}, /* fMIMETypeList */
	TNSPlugin_RegisterVideoBroadcastClass, /* fPluginRegistrar */
	DOMBind_OIPFVideoBroadcastClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFVideoBroadcastPrototype_Get, /* fAttributesGetter */
	OIPFVideoBroadcastPrototype_Set, /* fAttributesSetter */
	OIPFVideoBroadcast_New, /* fConstructor */
	OIPFVideoBroadcastObj_Finalize, /* fDestructor */
	OIPFVideoBroadcastObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
