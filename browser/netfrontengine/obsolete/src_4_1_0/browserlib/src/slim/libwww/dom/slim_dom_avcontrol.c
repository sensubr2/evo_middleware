/*
	slim_dom_avcontrol.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*#pragma message("warning: Needs to be adapted to new AV Control peers defined in oipfpeer_avcontrol.h, Pieris 0201688")*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/www/npglue.h>

#include "slim_dom_ext_framework.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>

/* A/V Control object for A/V streamed content plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN


/*----------------------------------------------*/
/*  Note:                                       */
/*  Some function can't run in avcontrolNPP_New  */
/*  This function like CreateOk Msg             */
/*----------------------------------------------*/
static NPError
avcontrolNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TAVControlControlPluginData *pluginData;
	TURLString url = slim_nil;
	slim_char *id = slim_nil;
	slim_int id_priority = 0;
	slim_int charset, err;
	TNSPlugin_Instance *plugin_instance;

	enum { PRIORITY_NONE = 0, PRIORITY_NAME = 1, PRIORITY_ID = 2 };

	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	TAVControlObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TAVControlControlPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_alloc(sizeof(TAVControlObjectValue));
        pluginJSData = slim_handle_lock(regobj);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceAVControl);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

        /* Internal JS object variables */
        pluginJSData->fSourceData = slim_nil; /* media URL */
        pluginJSData->fSpeed = 1.0;
        pluginJSData->fPersist = slim_false;

        slim_handle_unlock(regobj);
	}
	/* Executed if JS object exists */
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TAVControlControlPluginData*)instance->pdata;
	slim_memset(pluginData, 0, sizeof(TAVControlControlPluginData));
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("AV Control");
	pluginData->fNPWindow = slim_nil;

	pluginJSData = slim_handle_lock(regobj);
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fAVControlMouseDownEventListener, argc, argn, argv, SLIM_T("onAVControlmousedown"), 25);
#endif
	for(; argc > 0; argc--, argn++, argv++) {
		slim_char *sargn = (slim_char *)*argn;
		slim_char *sargv = (slim_char *)*argv;

		if (slim_strcmp_nocase(sargn, SLIM_T("src")) == 0) {
			pluginJSData->fSourceData = String_NewCS(sargv);
			if (pluginJSData->fSourceData == slim_nil) {
				goto error_exit;
			}
		} else if (slim_strcmp_nocase(sargn, SLIM_T("width")) == 0) {
			pluginData->fWidth = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("height")) == 0) {
			pluginData->fHeight = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("x")) == 0) {
			pluginData->fX = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("y")) == 0) {
			pluginData->fY = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("z")) == 0) {
            pluginData->fZindex = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (id_priority < PRIORITY_ID && slim_strcmp_nocase(sargn, SLIM_T("id")) == 0) {
			id = sargv;
			id_priority = PRIORITY_ID;
		} else if (id_priority < PRIORITY_NAME && slim_strcmp_nocase(sargn, SLIM_T("name")) == 0) {
			id = sargv;
			id_priority = PRIORITY_NAME;
		}
	}

	/*initialize*/
	pluginJSData->fSpeed = 1.0;
	pluginJSData->fPersist = slim_false;

	err = APA_MakePluginURL(instance, &url, &charset);
	if (err == SLIM_E_OK) {
		SLIM_DP(("NPP_New: url = %s", TURLString_Lock(url)));
		SLIM_D(TURLString_Unlock(url));
		TURLString_Delete(url);
	} else if (err == SLIM_E_NOTFOUND) {
		SLIM_DP(("NPP_New: no url"));
	}

	/*--- Open AV extend peer --------*/
	/*get the plugin instance directly*/
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;

	/*--- Set the Width Height X Y Z for AV media object --------*/
	if (SLIM_E_OK != OIPFAVControl_SetFullScreenPeer(slim_nil,&pluginJSData->oipfInstanceID,slim_false)) {
		goto error_exit;
	}
	if (pluginJSData->fSourceData != slim_nil) {
		slim_int ret;
		slim_char *s;

		s = TString_Lock(pluginJSData->fSourceData);
		ret = OIPFAVControl_SetSourcePeer(slim_nil, &pluginJSData->oipfInstanceID, s);
		TString_Unlock(pluginJSData->fSourceData);
		if (ret != SLIM_E_OK) {
			goto error_exit;
		}
	}

	return NPERR_NO_ERROR;

error_exit:
	if (url) TURLString_Delete(url);
	if (pluginJSData->fSourceData != slim_nil) {
		TString_Delete(pluginJSData->fSourceData);
	}
	TDOMExt_UnregisterInstance(&(pluginJSData->oipfInstanceID));
	slim_handle_unlock(regobj);

	NPN_MemFree(instance->pdata);
	instance->pdata = slim_nil;
	return NPERR_OUT_OF_MEMORY_ERROR;
}

static NPError
avcontrolNPP_Destroy(NPP instance, NPSavedData** save)
{
	TAVControlControlPluginData *pluginData;
    TAVControlObjectValue *pluginjsdata;
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TNSPlugin_Instance *plugin_instance;
#endif
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;
    pluginjsdata = (TAVControlObjectValue *)pluginData->fPluginJSData;

	if (pluginjsdata->fSourceData != slim_nil) {
		TString_Delete(pluginjsdata->fSourceData);
	}
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fAVControlMouseDownEventListener);
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	plugin_instance = instance->ndata;
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TAVControlObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static void
avcontrolNSPlugin_Progress(NPP instance)
{
	TAVControlControlPluginData *pluginData;
	TRect view_r, plugin_r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance;
	TAVControlObjectValue *pluginJSData;

	pluginData = instance->pdata;
	npwindow = pluginData->fNPWindow;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;

	if (!npwindow || !npwindow->window)
		return;

	if (!APA_GetPluginRectByViewPort(instance, &view_r)) {
		return;
	}

	if (pluginData->fX	  != pluginData->fPrevX	   || pluginData->fY		 != pluginData->fPrevY
	||  pluginData->fWidth != pluginData->fPrevWidth || pluginData->fHeight != pluginData->fPrevHeight
	||  pluginData->fX	  != view_r.fX	   || pluginData->fY      != view_r.fY
	||  pluginData->fWidth != view_r.fWidth || pluginData->fHeight != view_r.fHeight)
	{

		pluginData->fPrevX	   = pluginData->fX		=view_r.fX;
		pluginData->fPrevY	   = pluginData->fY		=view_r.fY;
		pluginData->fPrevWidth  = pluginData->fWidth	=view_r.fWidth;
		pluginData->fPrevHeight = pluginData->fHeight =view_r.fHeight;

		pluginJSData = slim_handle_lock(pluginData->fPluginJSData);
		if(SLIM_E_OK == OIPFAVControl_UpdateScreenRectanglePeer(slim_nil, &pluginJSData->oipfInstanceID,
					pluginData->fX, pluginData->fY, pluginData->fWidth, pluginData->fHeight)) {
			/* do something */
		} else {
			/*do else*/
		}
		slim_handle_unlock(pluginData->fPluginJSData);
		TRect_SetXYWH(&plugin_r, 0, 0, npwindow->width, npwindow->height);

		APA_InvalRect(instance, pluginData->fNPWindow->window, &plugin_r);
		APA_UpdateWindow(instance, pluginData->fNPWindow->window);
	}
}

static NPError
avcontrolNPP_SetWindow(NPP instance, NPWindow* window)
{
	TAVControlControlPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	slim_int result = 0;

	plugin_instance = instance->ndata;
	pluginData = instance->pdata;
	pluginData->fNPWindow = window;
	pluginData->fStream = slim_nil;
	if (pluginData->fX != window->x) {
		pluginData->fX = window->x;
	}
	if (pluginData->fY != window->y) {
		pluginData->fY = window->y;
	}
	if (pluginData->fWidth != window->width) {
		pluginData->fWidth = window->width;
	}
	if (pluginData->fHeight != window->height) {
		pluginData->fHeight = window->height;
	}

	if (window->window)
		APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, avcontrolNSPlugin_Progress);
	else
		APA_KillTimer(instance);

	return NPERR_NO_ERROR;
}

static NPError
avcontrolNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TAVControlControlPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
#ifdef SLIM_CONFIG_USE_FIX_1599
	*stype = NP_NORMAL;
	NPN_DestroyStream(instance, stream, NPRES_USER_BREAK);
	return NPERR_NO_ERROR;
 #else
	*stype = NP_ASFILE;
 	return NPERR_NO_ERROR;
#endif
}

static NPError
avcontrolNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TAVControlControlPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static void
avcontrolNPP_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r, TRect *r2window)
{
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	TFontStyle font_style;
	TAWSFont font;
#endif
	TAWSEmbedWindow window;
	TAVControlControlPluginData *pluginData;
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	slim_char buf[64], *s, *mes;
#endif	


	pluginData = instance->pdata;
	window = pluginData->fNPWindow->window;

#ifdef STB_PATCH_PAINT_AVAREA_TRANSPARENT /*transparent rectangle*/
	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_TRANSPARENT);
#else
	mes = pluginData->fMessage;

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
#endif /* STB_PATCH_PAINT_AVAREA_TRANSPARENT */
}

static int16
avcontrolNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TAVControlControlPluginData *pluginData;
	NPWindow *npwindow;
	TRect out_r = {0,0,0,0};
	TNSPlugin_Instance *plugin_instance = slim_nil;

	pluginData = instance->pdata;
	npwindow = pluginData->fNPWindow;
	plugin_instance = instance->ndata;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
#ifndef WIN32
		APA_FillRect(instance, pluginData->fNPWindow->window, aws_event->fAWSDC, &aws_event->fRect, SLIM_COLOR_TRANSPARENT);
#else
			TRect_SetXYWH(&out_r, pluginData->fX, pluginData->fY, pluginData->fWidth, pluginData->fHeight);
			avcontrolNPP_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect, &out_r);
#endif
		break;
	}
	return slim_true;
}

/* register class */

static slim_bool
TNSPlugin_InitializeAVControlClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeAVControlClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
}

#define SLIM_NPP_CEHTML_AVCONTROL_INFO         SLIM_T("CE-HEML A/V Stream Control plugin")
#define SLIM_NPP_CEHTML_AVCONTROL_DESCRIPTION  SLIM_T("plugin description mpeg video/audio | HE-AAC audio | WAVE audio stream")

/* need this without SLIM_T for being able to determine the sizeof at compile time for fMimeTypeLength */
#define SLIM_NPP_CEHTML_AVCONTROL_MIME_MPEG    ("video/mpeg|video/mp4|audio/mp4|audio/wav|audio/x-wave|audio/wave")

#define SLIM_NPP_CEHTML_AVCONTROL_SUFFIXES     SLIM_T("mp3, wave, acc, 3gp, mp4, mpg, mpeg| mp4, avc, m4v| mp4, m4a, aac| wav| wav | wav")
#define SLIM_NPP_CEHTML_AVCONTROL_FILEOPEN     SLIM_T("simple plugin file (*.mp3, *.wave, *.aac, *.3gp, *.mp4, *.mpg, *.mpeg)| MP4 Video (*.mp4)| HE-AAC audio file(*.aac)| wave audio file(*.wav)| wave audio file(*.wav)| wave audio file(*.wav)")

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVControlClass;
slim_bool
TNSPlugin_RegisterAVControlClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;
	slim_int i;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeAVControlClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeAVControlClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = avcontrolNPP_New;
	plugin_class.fNPPFuncs.destroy = avcontrolNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = avcontrolNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = avcontrolNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = avcontrolNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = avcontrolNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_NPP_CEHTML_AVCONTROL_INFO);
	plugin_class.fDescription = String_NewCS(SLIM_NPP_CEHTML_AVCONTROL_DESCRIPTION);

	for(i = 0; i < cDOMExtOIPFAVControlClass.fMIMETypeList.fNumMimeTypes; ++i) {
		if(i==0) {
			plugin_class.fMIMEType = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMETypes[i]);
			plugin_class.fSuffixes = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEExtensions[i]);
			plugin_class.fFileOpenName = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEFileOpen[i]);
		} else {
			TString_AppendCS(plugin_class.fMIMEType,SLIM_T("|"));
			TString_AppendCS(plugin_class.fSuffixes,SLIM_T("|"));
			TString_AppendCS(plugin_class.fFileOpenName,SLIM_T("|"));

			TString_AppendCS(plugin_class.fMIMEType, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMETypes[i]);
			TString_AppendCS(plugin_class.fSuffixes, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEExtensions[i]);
			TString_AppendCS(plugin_class.fFileOpenName, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEFileOpen[i]);
		}
	}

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
OIPFAVControlPrototype_play(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	TDOMValue v, cv;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_double speed = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
	TDOMValue_ToNumber(&v, TScriptEngine_GetContext(in_engine), &cv);
	if (!TDOMValue_IsNumber(&cv)) {
		slim_handle_unlock(hndl);
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	speed = TDOMValue_ToDouble(&cv);
	pluginJSData->fSpeed = speed;

	/*Get oth argument:Number speed*/

	/*error pluginJSData is destroyed*/
	if (!pluginJSData) {
	  goto error_exit;
	}
	if (!pluginJSData->fSourceData) { 
	  goto error_exit;
	}
	/*command to play Media player.*/
	pfdata = TString_Lock(pluginJSData->fSourceData);
	result = OIPFAVControl_PlayPeer(slim_nil, &pluginJSData->oipfInstanceID, speed);
	switch(result){
	case SLIM_E_OK:
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_IOSLEEP:
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		pluginJSData->fSpeed = 1.0;
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		goto error_exit;
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		goto error_exit;
		break;
	}
	TString_Unlock(pluginJSData->fSourceData);
	slim_handle_unlock(hndl);
	return;

error_exit:
	if (pluginJSData) {
		TString_Unlock(pluginJSData->fSourceData);
	}
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFAVControlPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	slim_int success;
	slim_int result = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	success = OIPFAVControl_StopPeer(slim_nil, &pluginJSData->oipfInstanceID);
	TScriptEngine_SetReturn_boolean(in_engine, success == SLIM_E_OK);
	slim_handle_unlock(hndl);
	return;

error_exit:
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFAVControlPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	TDOMValue v;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_int pos = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:Number pos*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	pos = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));

	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_SeekPeer(slim_nil, &pluginJSData->oipfInstanceID, pos);
	switch(result){
	case SLIM_E_OK:
	case SLIM_E_IOSLEEP:
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		goto error_exit;
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		goto error_exit;
		break;
	}
	slim_handle_unlock(hndl);
	return;

error_exit:
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFAVControlPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	TDOMValue v;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_int volume = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:Number pos*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	volume = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));
	if (volume < 0) volume = 0;
	if (volume > 100) volume = 100;

	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_SetVolumePeer(slim_nil, &pluginJSData->oipfInstanceID, volume);
	switch(result){
	case SLIM_E_OK:
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_IOSLEEP:
		TScriptEngine_IOSleep(in_engine);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		goto error_exit;
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		goto error_exit;
		break;
	}
	slim_handle_unlock(hndl);
	return;

error_exit:
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFAVControlPrototype_next(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	slim_int result = 0;
	slim_int cur_track = 0;
	slim_int total_track = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil, &pluginJSData->oipfInstanceID, &cur_track, &total_track);
	if (result == SLIM_E_OK) {
		/*Ugh!?*/
		result = OIPFAVControl_ChangeTrackPeer(slim_nil, &pluginJSData->oipfInstanceID, cur_track + 1);
	}
	switch(result){
	case SLIM_E_OK:
	case SLIM_E_IOSLEEP:
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		goto error_exit;
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		goto error_exit;
		break;
	}
	slim_handle_unlock(hndl);
	return;

error_exit:
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFAVControlPrototype_previous(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	slim_int result = 0;
	slim_int cur_track = 0;
	slim_int total_track = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil, &pluginJSData->oipfInstanceID, &cur_track, &total_track);
	if (result == SLIM_E_OK) {
		/*Ugh!?*/
		result = OIPFAVControl_ChangeTrackPeer(slim_nil, &pluginJSData->oipfInstanceID, cur_track - 1);
	}
	switch(result){
	case SLIM_E_OK:
	case SLIM_E_IOSLEEP:
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		goto error_exit;
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		goto error_exit;
		break;
	}
	slim_handle_unlock(hndl);
	return;

error_exit:
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}


void
OIPFAVControlPrototype_getSinkProtocolInfo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int paramcount;
	slim_pix plugin_instance_pix;
	NPP instance;
	slim_int err;
	slim_int result = 0;
	slim_int size = 0;
	slim_char *tmp_str = slim_nil;
	TDOMString tmp_dom_str;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetSinkPInfoSizePeer(slim_nil, &pluginJSData->oipfInstanceID, &size);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	tmp_str = (slim_char *)slim_memory_zeroalloc((size + 1));
	if (!tmp_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/*--- Get SinkPInfo --------*/
	result = OIPFAVControl_GetSinkPInfoPeer(slim_nil, &pluginJSData->oipfInstanceID, tmp_str);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}
	tmp_dom_str = DOMString_NewCS(tmp_str);

	/*--- String_NewCS return --------*/
	if (!tmp_dom_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, tmp_dom_str);

	if(tmp_str) slim_memory_free(tmp_str);
	slim_handle_unlock(hndl);
	return;
error_exit:
	if(tmp_str) slim_memory_free(tmp_str);
	switch(result){
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		{
			TDOMString str = DOMString_NewCS(SLIM_T(""));
			if (str) {
				TScriptEngine_SetReturn_DOMString(in_engine, str);
			} else {
				TScriptEngine_SetMemoryError(in_engine);
				TScriptEngine_SetReturn_void(in_engine);
			}
		}
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
OIPFAVControlPrototype_getTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int paramcount;
	slim_pix plugin_instance_pix;
	NPP instance;
	TDOMValue v;
	TAVControlObjectValue *pluginJSData = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int size;
	TDOMString arg_svl_dom_str;
	slim_char *tmp_str = slim_nil, *tmp_str2;
	TDOMString tmp_dom_str;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_handle hndl = slim_nil;

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:String stateVariableList*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_IsDOMString(&v)){
		slim_handle_unlock(hndl);
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	arg_svl_dom_str = TDOMValue_MakeDOMString(&v);
	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTStateVarSizePeer(slim_nil, &pluginJSData->oipfInstanceID, &size);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	tmp_str = (slim_char *)slim_memory_zeroalloc((size + 1));
	if (!tmp_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/*--- Get SinkPInfo --------*/
	tmp_str2 = TDOMString_Lock(arg_svl_dom_str);
	result = OIPFAVControl_GetTStateVarPeer(slim_nil, &pluginJSData->oipfInstanceID, tmp_str2, slim_strlen(tmp_str2), tmp_str);
	TDOMString_Unlock(arg_svl_dom_str);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	/*--- return --------*/
	tmp_dom_str = DOMString_NewCS(tmp_str);
	if (!tmp_dom_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, tmp_dom_str);

	if(tmp_str) slim_memory_free(tmp_str);
	slim_handle_unlock(hndl);
	return;
error_exit:
	if(tmp_str) slim_memory_free(tmp_str);
	switch(result){
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		{
			TDOMString str = DOMString_NewCS(SLIM_T(""));
			if (str) {
				TScriptEngine_SetReturn_DOMString(in_engine, str);
			} else {
				TScriptEngine_SetMemoryError(in_engine);
				TScriptEngine_SetReturn_void(in_engine);
			}
		}
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
OIPFAVControlPrototype_setTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int paramcount;
	slim_pix plugin_instance_pix;
	TDOMValue v;
	NPP instance;
	TAVControlObjectValue *pluginJSData = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int size;
	TDOMString arg_svvp_dom_str;
	slim_char *tmp_str = slim_nil, *tmp_str2;
	TDOMString tmp_dom_str;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_handle hndl = slim_nil;

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:String stateVariableValuePairs*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_IsDOMString(&v)){
		slim_handle_unlock(hndl);
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	arg_svvp_dom_str = TDOMValue_MakeDOMString(&v);

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTStateVarSizePeer(slim_nil, &pluginJSData->oipfInstanceID, &size);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	tmp_str = (slim_char *)slim_memory_zeroalloc((size + 1));
	if (!tmp_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/*--- Get SinkPInfo --------*/
	tmp_str2 = TDOMString_Lock(arg_svvp_dom_str);
	result = OIPFAVControl_SetTStateVarPeer(slim_nil, &pluginJSData->oipfInstanceID, tmp_str2, slim_strlen(tmp_str2), tmp_str);
	TDOMString_Unlock(arg_svvp_dom_str);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	/*--- return --------*/
	tmp_dom_str = DOMString_NewCS(tmp_str);
	if (!tmp_dom_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, tmp_dom_str);

	if(tmp_str) slim_memory_free(tmp_str);
	slim_handle_unlock(hndl);
	return;
error_exit:
	if(tmp_str) slim_memory_free(tmp_str);
	switch(result){
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		{
			TDOMString str = DOMString_NewCS(SLIM_T(""));
			if (str) {
				TScriptEngine_SetReturn_DOMString(in_engine, str);
			} else {
				TScriptEngine_SetMemoryError(in_engine);
				TScriptEngine_SetReturn_void(in_engine);
			}
		}
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
OIPFAVControlPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	TDOMValue v;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_bool fullscreen = slim_false;
	TDOMString dom_str;
	slim_char *value;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		slim_handle_unlock(hndl);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:Number fullscreen*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str) {
		slim_handle_unlock(hndl);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	value = TDOMString_Lock(dom_str);
	if (slim_strcmp(value, SLIM_T("true")) == 0 || slim_strcmp(value, SLIM_T("1")) == 0) {
		fullscreen = slim_true;
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	} else if (slim_strcmp(value, SLIM_T("false")) == 0 || slim_strcmp(value, SLIM_T("0")) == 0) {
		fullscreen = slim_false;
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	} else {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hndl);
		return;
	}

	/*error pluginJSData is destroyed */
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	/*--- Full Screen --------*/
	result = OIPFAVControl_SetFullScreenPeer(slim_nil, &pluginJSData->oipfInstanceID, fullscreen);
	switch(result){
	case SLIM_E_OK:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_IOSLEEP:
		/*Ugh!?*/
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		goto error_exit;
		break;
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_NOTSUPPORTED:
	default:
		goto error_exit;
		break;
	}
	slim_handle_unlock(hndl);
	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hndl);
}

void
OIPFAVControlPrototype_focus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int paramcount;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		slim_handle_unlock(hndl);
		return;
	}
/*UGH: Not implemented !*/
/*
	SLIM_DP(("OIPFAVControlPrototype_play plug-in instance : %p", instance));
*/
	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;
#if 0
/*UGH: Not implemented !*/
	if (CEHTMLUtil_PluginSetFocus((slim_opaque)instance)) {
		/*Ugh!callback onFocus*/
	}
#endif
	TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hndl);
	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hndl);
}

#ifdef SLIM_CONFIG_USE_HBBTV_AV_EXT_MEDIA_PLAYBACK

void
OIPFAVControlPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int avcomponentslength = 0;
	slim_int component_type = -1;
	TDOMObj contextobj;
	TDOMObj arr = slim_nil;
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
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		slim_handle_unlock(hndl);
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &component_type)) {
		slim_handle_unlock(hndl);
		return;
	}

	/* regarding to OIPF specification, only COMPONENT_TYPE_VIDEO, COMPONENT_TYPE_AUDIO and COMPONENT_TYPE_SUBTITLE are allowed */
	if (component_type != OIPF_COMPONENT_TYPE_VIDEO
		&& component_type != OIPF_COMPONENT_TYPE_AUDIO
		&& component_type != OIPF_COMPONENT_TYPE_SUBTITLE)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		slim_handle_unlock(hndl);
		return;
	}

	TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
	SLIM_ASSERT(netdoc != slim_nil);
	doc_pane = TNetDoc_BrowserPane(netdoc);

	engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(doc_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if(slim_nil == engine) {
		slim_handle_unlock(hndl);
		return;
	}

	jscontext = (TJSContext)engine->fContext;
	contextobj = TJSCCodeObject_ContextObject(engine_class, in_func);
	{
		TJSClass *js_class;
		jsFState *state;
		jsFCellObject *obj;
		TJSObject self;
		slim_bool ok;

		js_class = TJSThread_JSClass(in_engine);
		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = jsFState_NewCellArrayObject(state, 0);
		if (!obj) {
			slim_handle_unlock(hndl);
			return;
		}

		self = sii_down_cast(TJSObject, obj);

		SLIM_ASSERT(!TJSCell_BelongsToTJSClassGC(&obj->b));
		if (TJSCell_BelongsToTJSClassGC(&obj->b)) {
			SLIM_ASSERT(slim_false);
			slim_handle_unlock(hndl);
			return;
		}

		ok = TJSObject_GCLock(js_class, self); /*  */
		if (!ok) {
			slim_handle_unlock(hndl);
			return;
		}

		arr = self;
	}
	avcomponentslength = OIPFAVControl_GetNumAVComponentsPeer(slim_nil, &pluginJSData->oipfInstanceID, component_type);
    property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		slim_int propertygetstatus = SLIM_E_GENERIC;
		OIPFAVControl_GetAVComponentIDByIndexPeer(slim_nil, &pluginJSData->oipfInstanceID, component_type, i, (OIPFString*)&idstr);
		strProperty = TString_Lock(idstr);
		TString_Unlock(idstr);
		propertygetstatus = OIPFAVControl_GetPropertyForAVComponentIDPeer(slim_nil, &pluginJSData->oipfInstanceID, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK )
		{
			if (property.fPropertyValue.fType == component_type)
			{
				obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponent, slim_nil, in_obj, (slim_opaque)idstr, SLIM_DOMEXT_CREATIONREASON_AVCONTROL_GETCOMPONENTS);
				if (!obj) {
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
					slim_handle_unlock(hndl);
					return;
				}

				TDOMValue_SetObj(&v, engine_class, obj);
				{
					jsFState *state;

					state = sii_reint_cast(jsbFThread *, in_engine->fThread);
					jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, arr), state, count, v);
				}
				count++;
			}
		}
	}
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_obj(in_engine, arr);
}

void
OIPFAVControlPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int avcomponentslength = 0;
	slim_int component_type = -1;
	TDOMObj contextobj;
	TDOMObj arr = slim_nil;
	TDOMValue v;
	slim_int i = 0;
	TJSContext jscontext;
	TDOMObj obj = slim_nil;
	TJSClass *classe = slim_nil;
	TBrowserPane *doc_pane = slim_nil;
	TNetDoc *netdoc = slim_nil;
	TPageDepotScriptEngine * engine = slim_nil;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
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
		/*MARCIN		TScriptEngine_SetRangeError(in_engine);*/
		return;
	}

	TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
	SLIM_ASSERT(netdoc != slim_nil);
	doc_pane = TNetDoc_BrowserPane(netdoc);


	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(doc_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if(slim_nil == engine) {
		slim_handle_unlock(hndl);
		return;
	}

	jscontext = (TJSContext)engine->fContext;
	contextobj = TJSCCodeObject_ContextObject(engine_class, in_func);
/*MARCIN	arr = JSArrayObject_New(in_engine, contextobj, JS_OBJ_PERMANENT);*/

	avcomponentslength = OIPFAVControl_GetNumActiveAVComponentsPeer(slim_nil, &pluginJSData->oipfInstanceID, component_type);

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		OIPFAVControl_GetActiveAVComponentIDByIndexPeer(slim_nil, &pluginJSData->oipfInstanceID, component_type, i, (OIPFString*)&idstr);
		obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponent, slim_nil, in_obj, (slim_opaque)idstr, SLIM_DOMEXT_CREATIONREASON_AVCONTROL_GETCOMPONENTS);
		if (!obj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			slim_handle_unlock(hndl);
			return;
		}
		TDOMValue_SetObj(&v, engine_class, obj);
/*MARCIN		TJSObject_InvokePutIndex(in_engine, arr, i, &v);	*/
	}

/*MARCIN	TJSValue_SetLength(&v, avcomponentslength, TJSThread_Context(in_engine));
/*MARCIN
	TJSObject_InvokePut(in_engine, arr, engine_class->fFS_length, &v);*/
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_obj(in_engine, arr);
}

/*
 static void
 TOIPFAVComponentInfo_Finalize(TOIPFAVComponentInfo *self)
 {
 	if(self->fEncoding) slim_memory_free(self->fEncoding);
 	if(self->fLanguage) slim_memory_free(self->fLanguage);
 }

 static slim_int
 TDOMValue_ToAVComponent(TScriptEngine in_engine, TDOMValue *in_v, TOIPFAVComponentInfo *out_info)
 {
 	TJSValue property;
 	TFixedString tmp;
 	TDOMString tmp_dom_str;
 	slim_char *tmp_cstr;
 	slim_int tmp_cstr_len;
 	slim_int error_code;
 	if (!TDOMValue_IsObj(in_v)) {
 		return SLIM_E_INVAL;
 	}
 	slim_memset(out_info, 0, sizeof(TOIPFAVComponentInfo));

 	/ get type property:Integer /
 	tmp = FixedString_NewCS(SLIM_T("type"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsInt(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	out_info->fType = TDOMValue_GetInt(&property);
 	TFixedString_Delete(tmp);

 	/ get encoding property:String /
 	tmp = FixedString_NewCS(SLIM_T("encoding"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsDOMString(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	tmp_dom_str = TDOMValue_MakeDOMString(&property);
 	tmp_cstr = TDOMString_Lock(tmp_dom_str);
 	tmp_cstr_len = slim_strlen(tmp_cstr);
 	out_info->fEncoding = slim_memory_zeroalloc(tmp_cstr_len + 1);
 	if(!out_info->fEncoding) {
 		TDOMString_Unlock(tmp_dom_str);
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	slim_strcpy(out_info->fEncoding, tmp_cstr);
 	TDOMString_Unlock(tmp_dom_str);
 	TFixedString_Delete(tmp);

 	/ get encrypted property:Boolean /
 	tmp = FixedString_NewCS(SLIM_T("encrypted"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsBool(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	out_info->fEncrypted = TDOMValue_GetBool(&property);
 	TFixedString_Delete(tmp);

 	/ get aspectRatio property:Double /
 	tmp = FixedString_NewCS(SLIM_T("aspectRatio"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsDouble(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	out_info->fAspectRatio = TDOMValue_GetDouble(&property);
 	TFixedString_Delete(tmp);

 	/ get language property:String /
 	tmp = FixedString_NewCS(SLIM_T("language"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsDOMString(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	tmp_dom_str = TDOMValue_MakeDOMString(&property);
 	tmp_cstr = TDOMString_Lock(tmp_dom_str);
 	tmp_cstr_len = slim_strlen(tmp_cstr);
 	out_info->fLanguage = slim_memory_zeroalloc(tmp_cstr_len + 1);
 	if(!out_info->fLanguage) {
 		TDOMString_Unlock(tmp_dom_str);
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	slim_strcpy(out_info->fLanguage, tmp_cstr);
 	TDOMString_Unlock(tmp_dom_str);
 	TFixedString_Delete(tmp);

 	/ get audioDescription property:Boolean /
 	tmp = FixedString_NewCS(SLIM_T("audioDescription"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsBool(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	out_info->fAudioDescription = TDOMValue_GetBool(&property);
 	TFixedString_Delete(tmp);

 	/ get audioChannels property:Integer /
 	tmp = FixedString_NewCS(SLIM_T("audioChannels"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsInt(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	out_info->fAudioChannels = TDOMValue_GetInt(&property);
 	TFixedString_Delete(tmp);

 	/ get hearingImpaired property:Boolean /
 	tmp = FixedString_NewCS(SLIM_T("hearingImpaired"));
 	if (!tmp) {
 		error_code = SLIM_E_NOMEM;
 		goto error_exit;
 	}
 	TScriptEngine_InvokeGet(in_engine, TDOMValue_GetObj(in_v), tmp, JS_OBJECTGET_FLAG_NONE, &property);
 	if (!TDOMValue_IsBool(&property)) {
 		TFixedString_Delete(tmp);
 		error_code = SLIM_E_INVAL;
 		goto error_exit;
 	}
 	out_info->fHearingImpaired = TDOMValue_GetBool(&property);
 	TFixedString_Delete(tmp);
 	return SLIM_E_OK;
 error_exit:
 	TOIPFAVComponentInfo_Finalize(out_info);
 	return error_code;
 }
*/

void
OIPFAVControlPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	TDOMObj paramTarget = slim_nil;
	TAVComponentObjectValue * pData2 = slim_nil;
	slim_handle paramHndl = slim_nil;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		slim_handle_unlock(hndl);
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 0, &paramTarget)) {
		slim_handle_unlock(hndl);
		return;
	}

	if (paramTarget->fUserData1 != SLIM_DOM822_IF_AVComponent)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		slim_handle_unlock(hndl);
		return;
	}

	paramHndl = TDOMObj_GetObjectValue(engine_class, paramTarget);
	SLIM_ASSERT(paramHndl != slim_nil);
	if (paramHndl)
	{
		slim_char* id = slim_nil;
		pData2 = (TAVComponentObjectValue*)slim_handle_lock(paramHndl);

		id = TString_Locate(pData2->fId);
		TString_Unlocate(pData2->fId);
		slim_handle_unlock(paramHndl);
		if (SLIM_E_GENERIC == OIPFAVControl_SelectComponentPeer(slim_nil, &pluginJSData->oipfInstanceID, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			slim_handle_unlock(hndl);
			return;
		}
	}
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFAVControlPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	TDOMObj paramAVComponentObj = slim_nil;
	TAVComponentObjectValue * pluginJSDataAVComponent = slim_nil;
	slim_handle paramHndl = slim_nil;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 0, &paramAVComponentObj)) {
		return;
	}

	if (paramAVComponentObj->fUserData1 != SLIM_DOM822_IF_AVComponent)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	paramHndl = TDOMObj_GetObjectValue(engine_class, paramAVComponentObj);
	SLIM_ASSERT(paramHndl != slim_nil);
	if (paramHndl)
	{
		slim_char* id = slim_nil;
		pluginJSDataAVComponent = (TAVComponentObjectValue*)slim_handle_lock(paramHndl);

		id = TString_Locate(pluginJSDataAVComponent->fId);
		TString_Unlocate(pluginJSDataAVComponent->fId);
		slim_handle_unlock(paramHndl);

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);
		if (SLIM_E_GENERIC == OIPFAVControl_UnselectComponentPeer(slim_nil, &pluginJSData->oipfInstanceID, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			slim_handle_unlock(hndl);
			return;
		}
		slim_handle_unlock(hndl);
	}
	TScriptEngine_SetReturn_void(in_engine);
}
#endif

slim_int
OIPFAVControl_setTypeForID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID *in_instance, slim_char *in_sourceid, slim_int in_len)
{
	TDOMValue type;
	TString mimetype = slim_nil;
	TDOMString dom_str = slim_nil;
	slim_bool ret = slim_false;
	slim_int err = SLIM_E_GENERIC;
	/* TODO: needs to be adapted to new peer format defined in oipfpeer_avcontrol.h */

	err = OIPFAVControl_GetMimeTypeForIDPeer(slim_nil, in_instance, in_sourceid, (OIPFString*)&mimetype);
	if (err == SLIM_E_GENERIC)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return SLIM_E_GENERIC;
	}

	dom_str = DOMString_NewTS(mimetype);
	TString_Delete(mimetype);
	mimetype = slim_nil;

	if( slim_nil == dom_str ){
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_GENERIC;
	}

	TDOMValue_SetDOMString(in_engine, &type, dom_str);
	ret = TJSObject_InvokePutSS(in_engine, in_obj, SLIM_T("type"), 4, &type);
	TDOMString_Delete(TDOMValue_MakeDOMString(in_engine, &type));

	return ret;
}

void
OIPFAVControlPrototype_setSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	TDOMValue v;
	TDOMString dom_str = slim_nil;
	slim_int err;
	slim_bool ret = slim_false;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_IsDOMString(&v)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	} else {
		slim_char *id;

		dom_str = TDOMValue_ToDOMString(in_engine, &v);
		if (slim_nil == dom_str) {
			err = SLIM_E_NOMEM;
			goto error_exit;
		}

		if (!TJSObject_InvokePutSS(in_engine, in_obj, SLIM_T("data"), 4, &v))
			goto error_exit;

		id = TDOMString_Lock(dom_str);
		if (slim_strlen(id) <= 0) {
			err = SLIM_E_INVAL;
			goto error_exit;
		}

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);
		/*error pluginJSData is destroyed*/
		if (!pluginJSData) {
			err = SLIM_E_NOMEM;
			goto error_exit;
		}

		if (!OIPFAVControl_setTypeForID(in_engine, in_obj, &pluginJSData->oipfInstanceID, id, slim_strlen(id))){
			TDOMString_Unlock(dom_str);
			slim_handle_unlock(hndl);
			goto error_exit;
		}
		/* TODO: needs to be checked against new peers */

		if( SLIM_E_OK == OIPFAVControl_SetSourcePeer(slim_nil, &pluginJSData->oipfInstanceID, TDOMString_Lock(dom_str)) )
			ret = slim_true;
		else
			ret = slim_false;
		slim_handle_unlock(hndl);
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	}

	TScriptEngine_SetReturn_boolean(in_engine, ret);
	return;

error_exit:
	if( dom_str )
		TDOMString_Delete(dom_str);
	if (SLIM_E_NOMEM == err) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
	}
	return;
}

static slim_bool
OIPFAVControl_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
/*	TDOMBindClass *bind_class;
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
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_OBJCLASS_DOM_EXT_OIPF_AVCONTROL]);

	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
	}
	TJSValue_DeleteNTS(&value);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
*/	return slim_true;
}

static void
OIPFAVControlObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle hndl;
	slim_bool unregister;
	TDOMExt_ObjectHolder holder;
	TAVControlObjectValue* pluginJSData;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		holder = TDOMExt_GetObjectHolderByScriptEngineClass(in_engine_class);
		unregister = TDOMExtObjectHolder_UnregisterObjectValueByDomObj(holder, in_obj, hndl);
		if (unregister)
		{
			pluginJSData = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginJSData->oipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, slim_nil);
}

slim_bool
OIPFAVControlPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class;
	TAVControlObjectValue *pluginJSData = slim_nil;
	slim_int result = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/* error pluginJSData is destroyed*/
	if(!pluginJSData) {
		 goto error_exit;
	}

	switch(in_tokenID)
	{
	case SLIM_TKID_DOM1A_COMPONENT_TYPE_VIDEO:
		TDOMValue_SetInt(self, out_v, 0);
		break;
	case SLIM_TKID_DOM1A_COMPONENT_TYPE_AUDIO:
		TDOMValue_SetInt(self, out_v, 1);
		break;
	case SLIM_TKID_DOM1A_COMPONENT_TYPE_SUBTITLE:
		TDOMValue_SetInt(self, out_v, 2);
		break;
	case SLIM_TKID_DOM1A_data:
		{
			if (out_v)
			{
				if( slim_nil == pluginJSData->fSourceData ){
					TDOMValue_SetUndefined(out_v);
				}
				else {
					TDOMString str = DOMString_NewTS((TString)pluginJSData->fSourceData);
					if (!str) {
						result = SLIM_E_NOMEM;
						goto error_exit;
					}
					TDOMValue_SetDOMString(self, out_v, str);
				}
			}
		}
		break;
	case SLIM_TKID_DOM1A_playPosition:
		{
			slim_int cur_pos = 0;
			slim_int total_time = 0;
			/*--- get position info for extend peer --------*/
			result = OIPFAVControl_GetPositionAndDurationPeer(slim_nil, &pluginJSData->oipfInstanceID, &cur_pos, &total_time);

			/*--- the play position in milliseconds of the media referenced --------*/
			if (result == SLIM_E_OK) {
				TDOMValue_SetInt(self, out_v, cur_pos);
			} else {
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_playTime:
		{
			slim_int cur_pos = 0;
			slim_int total_time = 0;
			/*--- get total time info for extend peer --------*/
			result = OIPFAVControl_GetPositionAndDurationPeer(slim_nil, &pluginJSData->oipfInstanceID, &cur_pos, &total_time);

			/*--- the total duration in milliseconds of the media referenced --------*/
			if (result == SLIM_E_OK) {
				TDOMValue_SetInt(self, out_v, total_time);
			} else {
				result = SLIM_E_NOTSUPPORTED;
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_playState:
		{
			slim_int state_code = 0;
			slim_int error_code = 0;

			/*--- get detail error for extend peer --------*/
			state_code = OIPFAVControl_GetPlayStatePeer(slim_nil, &pluginJSData->oipfInstanceID);
			TDOMValue_SetInt(self, out_v, state_code);
		}
		break;

	case SLIM_TKID_DOM1A_error:
		{
			OIPFAVControlErrorEnum err = OIPF_AVCONTROL_ERROR_AVFORMATNOTSUPPORTED;
			err = OIPFAVControl_GetErrorPeer(slim_nil, &pluginJSData->oipfInstanceID);
 			TDOMValue_SetInt(self, out_v, (slim_int)err);
		}
		break;
	case SLIM_TKID_DOM1A_speed:
		{
			slim_double speed = OIPFAVControl_GetCurrentSpeedPeer(slim_nil, &pluginJSData->oipfInstanceID);
			TDOMValue_SetDouble(self, out_v, speed);
		}
		break;
	case SLIM_TKID_DOM1A_nrTracks:
		{
			slim_int cur_track = 0;
			slim_int total_track = 0;
			/*--- Get the current trackNumInfo from extend peer --------*/
			result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil, &pluginJSData->oipfInstanceID, &cur_track, &total_track);

			if (SLIM_E_OK == result) {
				TDOMValue_SetInt(self, out_v, total_track);
			} else {
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_currentTrackIndex:
		{
			slim_int cur_track = 0;
			slim_int total_track = 0;
			/*--- Get the current trackNumInfo from extend peer --------*/
			result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil,&pluginJSData->oipfInstanceID, &cur_track, &total_track);

			if (SLIM_E_OK == result) {
				TDOMValue_SetInt(self, out_v, cur_track);
			} else {
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_persist:
		TDOMValue_SetBool(out_v, pluginJSData->fPersist);
		break;

	case SLIM_TKID_DOM1A_fullScreen:
		{
 			slim_bool result = OIPFAVControl_GetFullScreenPeer(slim_nil, &pluginJSData->oipfInstanceID);
 			TDOMValue_SetBool(out_v, result);
		}
		break;
	case SLIM_TKID_DOM1A_playSpeeds:
		{
			slim_int count = 0;
			slim_int i = 0;
			slim_double speed = 0.0;
			TJSContext jscontext = slim_nil;
			TDOMObj contextobj = slim_nil;
			TDOMObj arr = slim_nil;
			TBrowserPane *doc_pane = slim_nil;
			TNetDoc *netdoc = slim_nil;
			TPageDepotScriptEngine * engine = slim_nil;
			TDOMBind *bind = slim_nil;
			slim_pix entry_pix = slim_nil;
			TScriptEngineClass *engine_class = TScriptEngine_Class(self);

			TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
			SLIM_ASSERT(netdoc != slim_nil);
			doc_pane = TNetDoc_BrowserPane(netdoc);

			engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(doc_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);

			jscontext = (TJSContext)engine->fContext;
			TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
			contextobj = TDOMBind_ContextObject(bind);
/*MARCIN			arr = JSArrayObject_New(self, contextobj, JS_OBJ_PERMANENT);*/

			count = OIPFAVControl_GetNumPlaybackSpeedsPeer(slim_nil, &pluginJSData->oipfInstanceID);
			for(i = 0; i < count; i++) {
				speed =  OIPFAVControl_GetPlaybackSpeedForIndexPeer(slim_nil, &pluginJSData->oipfInstanceID, i);
/*MARCIN 				TJSValue_SetDouble(&v,speed);*/
/*MARCIN 				TJSObject_InvokePutIndex(self, arr, i, &v);	*/
			}
/*MARCIN			TJSValue_SetLength(&v, count, TJSThread_Context(self));*/
/*MARCIN			TJSObject_InvokePut(self, arr, engine_class->fFS_length, &v);*/
			TDOMValue_SetObj(out_v, engine_class, arr);
		}
		break;

	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_void(self);
	}
	slim_handle_unlock(hndl);
	return slim_true;

error_exit:
	slim_handle_unlock(hndl);

	switch (result) {
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetTypeError(self);
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
		return slim_true;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(self);
		return slim_true;
	case SLIM_E_IOSLEEP:
		TScriptEngine_IOSleep(self);
		return slim_true;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(self);
		TDOMValue_SetUndefined(out_v);
		return slim_true;
	case SLIM_E_NOTSUPPORTED:
		TDOMValue_SetUndefined(out_v);
		return slim_true;
	default:
		break;
	}
	return slim_false;
}

slim_bool
OIPFAVControlPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	TScriptEngineClass *engine_class;
	TAVControlObjectValue *pluginJSData = slim_nil;
	slim_int result = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/* error pluginJSData is is not valid */
	if (!pluginJSData) {
		goto error_exit;
	}

	switch(in_tokenID)
	{
	case SLIM_TKID_DOM1A_data:
		{
			TDOMString dom_str;
			TString str;
			slim_char *tmp;
			if(!TDOMValue_IsDOMString(in_v)){
				result = SLIM_E_GENERIC;
				goto error_exit;
			}
			dom_str = TDOMValue_MakeDOMString(self, in_v);
			tmp = TDOMString_Lock(dom_str);
			str = String_NewCS(tmp);
			if (!str) {
				result = SLIM_E_NOMEM;
				TDOMString_Unlock(dom_str);
				goto error_exit;
			}
			if (pluginJSData->fSourceData) TString_Delete(pluginJSData->fSourceData);
			pluginJSData->fSourceData = str;
			OIPFAVControl_StopPeer(slim_nil, &pluginJSData->oipfInstanceID);
			result = OIPFAVControl_SetSourcePeer(slim_nil, &pluginJSData->oipfInstanceID, tmp);
			TDOMString_Unlock(dom_str);
			if (result == SLIM_E_GENERIC) {
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_currentTrackIndex:
		{
			slim_int track = TDOMValue_ToInt32(in_v, TScriptEngine_GetContext(self));

			result = OIPFAVControl_ChangeTrackPeer(slim_nil, &pluginJSData->oipfInstanceID, track);
			if (SLIM_E_OK != result) {
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_persist:
		{
			TDOMString dom_str;
			slim_bool persist;
			slim_char *value;
			dom_str = TDOMValue_ToDOMString(self, in_v);
			if (!dom_str) {
				result = SLIM_E_NOMEM;
				goto error_exit;
			}
			value = TDOMString_Lock(dom_str);
			if (slim_strcmp(value, SLIM_T("true")) == 0 || slim_strcmp(value, SLIM_T("1")) == 0) {
				persist = slim_true;
				TDOMString_Unlock(dom_str);
				TDOMString_Delete(dom_str);
			} else if (slim_strcmp(value, SLIM_T("false")) == 0 || slim_strcmp(value, SLIM_T("0")) == 0) {
				persist = slim_false;
				TDOMString_Unlock(dom_str);
				TDOMString_Delete(dom_str);
			} else {
				TDOMString_Unlock(dom_str);
				TDOMString_Delete(dom_str);
				goto error_exit;
			}

			/*--- Set the persist of media object ------ --*/
			OIPFAVControl_SetPersistAfterDiscardInstancePeer(slim_nil, &pluginJSData->oipfInstanceID, persist);
			pluginJSData->fPersist = persist;
		}
		break;
/*	@WB: We should inherit this attribute
	case SLIM_CEAAVCONTROLSTREAM_WIDTH:
		{
			slim_int w = 0;
			TRect out_r = {0,0,0,0};
			TNSPlugin_Instance* plugin_instance = (TNSPlugin_Instance*)pluginJSData->oipfInstanceID.fBrowserObject;
			NPP instance = plugin_instance->fNPInstance;
			if(!TDOMValue_IsInt(in_v)){
				result = SLIM_E_GENERIC;
				goto error_exit;
			}
			w = TDOMValue_GetInt(in_v);
			APA_GetPluginRectByViewPort(instance, &out_r);
			if (SLIM_E_GENERIC == OIPFAVControl_UpdateScreenRectanglePeer(slim_nil, &pluginJSData->oipfInstanceID ,out_r.fX, out_r.fY, w,out_r.fHeight))
				goto error_exit;
		}

		break; */
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_void(self);
		slim_handle_unlock(hndl);
	}
	slim_handle_unlock(hndl);
	return slim_true;

error_exit:
	slim_handle_unlock(hndl);
	switch (result) {
	case SLIM_E_GENERIC:
	case SLIM_E_INVAL:
		TScriptEngine_SetTypeError(self);
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
		return slim_true;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(self);
		return slim_true;
	case SLIM_E_IOSLEEP:
		TScriptEngine_IOSleep(self);
		return slim_true;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(self);
		return slim_true;
	case SLIM_E_NOTSUPPORTED:
	default:
		break;
	}
	return slim_false;
}

static void
OIPFAVControlObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TScriptEngineClass *engine_class;
	TAVControlObjectValue* pluginJSData;

	TDOMExt_ObjectHolder holder;
	slim_pix outline_pix, outpix;
	slim_handle regobj; /* registerd object plugin js data handle */
	TPageOutline* outline;

	engine_class = TScriptEngine_Class(self);
	outline_pix = (slim_pix)in_ctor_ctx;
	outline = (TPageOutline*)in_ctor_param;
	holder = TDOMExt_GetObjectHolderByScriptEngineClass(engine_class);
	/* Check does object was registered by NPP */
	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj) /* If not, create new one */
	{
		regobj = slim_handle_alloc(sizeof(TAVControlObjectValue));
        pluginJSData = slim_handle_lock(regobj);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceAVControl);

        /* Handles needed by events */
        TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		TDOMObj_GetElementPix2(self, in_obj, &pluginJSData->fEditor, &pluginJSData->fElementPix);
        pluginJSData->fPageEmbedPix = slim_nil;
        pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);

        pluginJSData->fSourceData = slim_nil; /* media URL */
        pluginJSData->fSpeed = 1.0;
        pluginJSData->fPersist = slim_false;

		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
DOMBind_OIPFAVControlClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVControlClass =
{
	SLIM_DOM1_IF_AVControl,
	SLIM_OBJCLASS_DOM_EXT_OIPF_AVCONTROL, /* fClassID */
	SLIM_T("AVControl0"), /* fClassName */
	10, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_VISUAL | SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("video/mpeg"), SLIM_T("video/mp4"), SLIM_T("video/mpeg4"),  SLIM_T("video/x-ms-wmv"), SLIM_T("audio/mp4"), SLIM_T("audio/mpeg"), SLIM_T("audio/wav"), SLIM_T("audio/x-wave"), SLIM_T("audio/wave") },
		{ SLIM_T("mp3, wave, acc, 3gp, mp4, mpg, mpeg"), SLIM_T("mp4, avc, m4v"),SLIM_T("mp4, m4a, m4v"), SLIM_T("wmv"), SLIM_T("mp4, m4a, aac"), SLIM_T("mp4, m4a, aac"), SLIM_T("mp3, mpg, mp2"), SLIM_T("wav"), SLIM_T("wav"), SLIM_T("wav") },
		{ SLIM_T("simple plugin file (*.mp3, *.wave, *.aac, *.3gp, *.mp4, *.mpg, *.mpeg)"),
		  SLIM_T("MP4 Video (*.mp4)"),
		  SLIM_T("MP4 Video (*.mp4)"),
		  SLIM_T("HE-AAC audio file(*.aac)"),
		  SLIM_T("mpeg audio file"),
		  SLIM_T("wave audio file(*.wav)"),
		  SLIM_T("wave audio file(*.wav)"),
		  SLIM_T("wave audio file(*.wav)")
		},
		6
	}, /* fMIMETypeList */
	TNSPlugin_RegisterAVControlClass, /* fPluginRegistrar */
	DOMBind_OIPFAVControlClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFAVControlPrototype_Get, /* fAttributesGetter */
	OIPFAVControlPrototype_Set, /* fAttributesSetter */
	OIPFAVControl_New, /* fConstructor *//*Ugh!? necessary?*/
	OIPFAVControlObj_Finalize, /* fDestructor *//*Ugh!? necessary?*/
	OIPFAVControlObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};
