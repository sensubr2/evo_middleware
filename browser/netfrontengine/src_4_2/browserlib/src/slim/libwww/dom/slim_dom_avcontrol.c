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
#include "oipf_peerwrapper.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#ifdef SLIM_CONFIG_USE_HBBTV
/* A/V Control object for A/V streamed content plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVControlClass;

#ifdef STB_PATCHES_HBBTV_QUEUE
#ifdef STB_PATCHES_HBBTV_BOX_COMPAT
slim_int OIPFAVControl_QueuePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_url, slim_bool in_added)
{
SLIM_DP(("OIPFAVControl_QueuePeer ( in_ctx: %x, in_avcontrol: %x, in_url: %s, in_added: %d)\n",in_ctx, in_instance, in_url, in_added ));
	return 0;
}
#endif /*STB_PATCHES_HBBTV_BOX_COMPAT*/
#endif /*STB_PATCHES_HBBTV_QUEUE*/

#ifdef STB_PATCHES_HBBTV_QUEUE

#define AVCONTROL_SUFFIXES_MAX_MIMETYPES 10
static struct TAVControlSuffixes_ {
	slim_char *fMIMETypes[AVCONTROL_SUFFIXES_MAX_MIMETYPES];
	slim_char *fMIMEExtensions[AVCONTROL_SUFFIXES_MAX_MIMETYPES];
	slim_int fNumMimeTypes;
} avcontrolSuffixes = {
	{ SLIM_T("video/mpeg"), SLIM_T("video/mp4"), SLIM_T("video/mpeg4"), SLIM_T("video/x-ms-wmv"), SLIM_T("video/x-ms-asf"), SLIM_T("audio/mp4"), SLIM_T("audio/mpeg"), SLIM_T("audio/wav"), SLIM_T("audio/x-wave"), SLIM_T("audio/wave") },
	{ SLIM_T("3gp, mp4, mpg, mpeg"), SLIM_T("mp4, avc, m4v"),SLIM_T("mp4, m4v, avi"), SLIM_T("wmv"), SLIM_T("asf, wma, wmv"),SLIM_T("mp4, m4a, aac"), SLIM_T("mp3, mpg, mp2, ogg"), SLIM_T("wav"), SLIM_T("wav"), SLIM_T("wav") },
	10
};

static slim_int OIPFAVControl_GetMimeTypeForIDPeer1(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid, OIPFString* out_mimetype)
{
	slim_int i;
	slim_char* str = slim_nil;
	slim_int slen = slim_strlen(in_sourceid);
	slim_char* sext = slim_nil;

	/* extract extension from the sourceid, 3 or 4 letters */
	if (slen <= 5) {
		/* source cand be shorter than a.mpg */
		return SLIM_E_GENERIC;
	}

	if ('.' == in_sourceid[slen-4]) {
		sext = in_sourceid+slen-4+1;
	} else if ('.' == in_sourceid[slen-3]) {
		sext = in_sourceid+slen-3+1;
	} else {
		/* no dot before extension */
		return SLIM_E_GENERIC;
	}

	/* compare the extracted extension with the list of registered suffixes */
	for(i=0; i<avcontrolSuffixes.fNumMimeTypes; ++i) {
		str = (slim_char*) slim_strstr_nocase((slim_char*) avcontrolSuffixes.fMIMEExtensions[i], sext);
		if(str) {
			*out_mimetype = OIPF_AllocateString(avcontrolSuffixes.fMIMETypes[i], slim_strlen(avcontrolSuffixes.fMIMETypes[i]) );
			break;
		}
	}

SLIM_DP(("Peer API call: OIPFAVControl_GetMimeTypeForIDPeer1: %s returning %s\n", in_sourceid, avcontrolSuffixes.fMIMETypes[i]));

	if (str)
		return SLIM_E_OK;
	return SLIM_E_GENERIC;
}
#endif /*STB_PATCHES_HBBTV_QUEUE*/

#ifdef STB_PATCHES_HBBTV_QUEUE
#define AV_FLAG_PLAYING_FROM_QUEUE		0x01	/* if set don't delete the internal queue when setting the data field */
#endif /* STB_PATCHES_HBBTV_QUEUE */

#ifdef STB_PATCHES_HBBTV_QUEUE
#ifndef SLIM_CONFIG_USE_HBBTV_ERRATA
static 
#endif 
void OIPFAVControl_makeQueueEmpty(TAVControlObjectValue*);
#endif /*STB_PATCHES_HBBTV_QUEUE*/

#ifdef STB_PATCHES_190
#define AV_FULLSCREEN_IDLE				0x00
#define AV_FULLSCREEN_REQUEST			0x01
#define AV_FULLSCREEN_REQUEST_DONE		0x02
#define AV_RECT_INITIALIZE_ON_STARTUP	0x04
#endif /* STB_PATCHES_190 */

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

	instance->pdata = NPN_MemAlloc(sizeof(TAVControlControlPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_zeroalloc(sizeof(TAVControlObjectValue));
        pluginJSData = slim_handle_lock(regobj);
		pluginJSData->fOipfInstanceID.fBrowserWindow = bw;
		pluginJSData->fOipfInstanceID.fBrowserPane = pane;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceAVControl);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_pix_nil;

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
	pluginJSData->fIsAppendedToDOM = slim_true;
	slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TAVControlControlPluginData*)instance->pdata;
	slim_memset(pluginData, 0, sizeof(TAVControlControlPluginData));
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("AV Control");
	pluginData->fNPWindow = slim_nil;

#ifdef STB_PATCHES_190
	pluginData->fFullScreen = slim_false;
	pluginData->fFullScreenState |=AV_RECT_INITIALIZE_ON_STARTUP;
	pluginData->fBeforeFullScreenX = 0;
	pluginData->fBeforeFullScreenY = 0;
	pluginData->fBeforeFullScreenWidth = 0;
	pluginData->fBeforeFullScreenHeight= 0;
#endif /* STB_PATCHES_190 */

	pluginJSData = slim_handle_lock(regobj);
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fAVControlMouseDownEventListener, argc, argn, argv, SLIM_T("onAVControlmousedown"), 25);
#endif
	for(; argc > 0; argc--, argn++, argv++) {
		slim_char *sargn = (slim_char *)*argn;
		slim_char *sargv = (slim_char *)*argv;

		if (slim_strcmp_nocase(sargn, SLIM_T("src")) == 0) {
			if (pluginJSData->fSourceData != slim_nil){
				TString_Delete(pluginJSData->fSourceData);
			}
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

#ifdef STB_PATCHES_HBBTV_QUEUE
	pluginJSData->fQueueData = slim_memory_zeroalloc(sizeof(TSpecList));
	TSpecList_Initialize(pluginJSData->fQueueData, sizeof(TString));
	OIPFAVControl_makeQueueEmpty(pluginJSData);
	pluginJSData->fFlags = 0;
#endif /*STB_PATCHES_HBBTV_QUEUE*/
	
	err = APA_MakePluginURL(instance, &url, &charset);
	if (err == SLIM_E_OK) {
		SLIM_DP(("NPP_New: url = %s", TURLString_Lock(url)));
		SLIM_D(TURLString_Unlock(url));
		TURLString_Delete(url);
		url = slim_nil;
	} else if (err == SLIM_E_NOTFOUND) {
		SLIM_DP(("NPP_New: no url"));
	}

	/*--- Open AV extend peer --------*/
	/*get the plugin instance directly*/
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;

	/*--- Set the Width Height X Y Z for AV media object --------*/
	if (SLIM_E_OK != OIPFAVControl_SetFullScreenPeerWrapper(slim_nil,&pluginJSData->fOipfInstanceID,slim_false)) {
		goto error_exit;
	}
	if (pluginJSData->fSourceData != slim_nil) {
		slim_char *s = slim_nil;

		s = TString_Lock(pluginJSData->fSourceData);
		OIPFAVControl_SetSourcePeer(slim_nil, &pluginJSData->fOipfInstanceID, s);
		SLIM_DP(("SetSourcePeer %s", s));
		TString_Unlock(pluginJSData->fSourceData);
	}

	return NPERR_NO_ERROR;

error_exit:
	if (url){
		TURLString_Delete(url);
		url = slim_nil;
	}
	if (pluginJSData->fSourceData != slim_nil) {
		TString_Delete(pluginJSData->fSourceData);
		pluginJSData->fSourceData = slim_nil;
	}
#ifdef STB_PATCHES_HBBTV_QUEUE
	pluginJSData->fSourceData = slim_nil;
#endif
	SLIM_DP(("\n\n\n EXPECT ANYTHING, avcontrolNPP_New error_exit\n\n\n"));
	TDOMExt_UnregisterInstance(&(pluginJSData->fOipfInstanceID));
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
	pluginjsdata->fElementPix = slim_pix_nil;
	pluginjsdata->fPageEmbedPix = slim_pix_nil;
#ifdef STB_PATCHES_HBBTV_QUEUE
	OIPFAVControl_makeQueueEmpty(pluginjsdata);
	TSpecList_Finalize(pluginjsdata->fQueueData);
	slim_memory_free(pluginjsdata->fQueueData);
#endif /*STB_PATCHES_HBBTV_QUEUE*/
	if (pluginjsdata->fSourceData != slim_nil) {
		TString_Delete(pluginjsdata->fSourceData);
		pluginjsdata->fSourceData = slim_nil; /*a destructor may try to delete it when its not nil*/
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
		TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

/* LP20110701
 * TODO: Move this patch to stb_patches.h or replace with a reasonable solution
 * The problem is that on some pages it takes about 250ms between avcontrol.height = xx and avcontrol.width = yy
 * This means that all the updatescreen calls inbetween will have the old width and the new height */
#define STB_PATCHES_190a

#ifdef STB_PATCHES_190a
static slim_int pending_start_ts = 0;
static slim_bool pending = slim_false;
#endif

#ifdef STB_PATCHES_190a
#define HBBTV_PLUGIN_SETWINDOW_DELAY_INTERVAL 333
#endif

#ifdef STB_PATCHES_190b
#define HBBTV_PLUGIN_BIGDELAY_PROGRESS 1500
#endif

#ifdef PLUGIN_USE_WMP
slim_int OIPFAVControl_SetDrawEnable(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_drawenable)
{
	if (!in_instance->fUserData)
		return SLIM_E_GENERIC;
	
#ifdef EBL_USE_MEDIAPLAYER_MANAGER	
	MPSetDrawEnableProc(in_instance->fUserData,in_drawenable);
#endif
	
	return SLIM_E_OK;
}

slim_int OIPFAVControl_GetDrawEnable(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool* out_drawenable)
{
	
	if (!in_instance->fUserData)
		return SLIM_E_GENERIC;
	
#ifdef EBL_USE_MEDIAPLAYER_MANAGER	
	MPGetDrawEnableProc(in_instance->fUserData,out_drawenable);
#endif
	
	return SLIM_E_OK;
	
}
#endif /* PLUGIN_USE_WMP */

static void
avcontrolNSPlugin_Progress(NPP instance)
{
	TAVControlControlPluginData *pluginData;
	TRect view_r, plugin_r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance;
	TAVControlObjectValue *pluginJSData;
	TAVControlObjectValue* pJsData;
	TOIPFContext browserwindow_ctx;
#ifdef STB_PATCHES_190a
	if (pending) {
		if ( (pending_start_ts + HBBTV_PLUGIN_SETWINDOW_DELAY_INTERVAL) < slimGetTickCountPeer()) {
/*printf("[LP_DEBUG]<%d> %s pending RESET pending_start_ts = %d \n", slimGetTickCountPeer(), "avcontrolNSPlugin_Progress", pending, pending_start_ts);*/
			pending = slim_false;
		} else {
/*printf("[LP_DEBUG]<%d> %s pending EXIT pending_start_ts = %d \n", slimGetTickCountPeer(), "avcontrolNSPlugin_Progress", pending, pending_start_ts);*/
			return;
		}
	}
#endif

	pluginData = instance->pdata;
	npwindow = pluginData->fNPWindow;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	
	browserwindow_ctx = (TOIPFContext)plugin_instance->fBrowserPane->fBrowserWindow;
	
	
	if (!npwindow || !npwindow->window)
		return;

	pJsData = (TAVControlObjectValue*)slim_handle_lock(pluginData->fPluginJSData);
	slim_handle_unlock(pluginData->fPluginJSData);

	if (!APA_GetPluginRectByViewPort(instance, &view_r)) {
#ifdef PLUGIN_USE_WMP
		OIPFAVControl_SetDrawEnable((TOIPFContext)browserwindow_ctx, &pJsData->fOipfInstanceID,slim_false);
#endif /* PLUGIN_USE_WMP */
		return;
	}
	else
	{
#ifdef PLUGIN_USE_WMP
		OIPFAVControl_SetDrawEnable((TOIPFContext)browserwindow_ctx, &pJsData->fOipfInstanceID,slim_true);
#endif /* PLUGIN_USE_WMP */
	}

#ifdef STB_PATCHES_190
	if(pluginData->fFullScreen || pluginData->fFullScreenState&AV_FULLSCREEN_REQUEST)
	{
		/*This is in case when object's position gets modified outside - 
		especially through parent element*/

		if(!(pluginData->fFullScreen) && (view_r.fX != pluginData->fPrevX || view_r.fY != pluginData->fPrevY))
		{
				pluginData->fX      = view_r.fX;
				pluginData->fY      = view_r.fY;

				APA_SetStylePosition(instance, APA_STYLE_PX, pluginData->fPrevX, APA_STYLE_PX, pluginData->fPrevY);
		}
		else
			pluginData->fX = pluginData->fY = 0;

		
		pluginData->fWidth  = view_r.fWidth;
		pluginData->fHeight = view_r.fHeight;
		pluginData->fFullScreenState &=~AV_FULLSCREEN_REQUEST;
		pluginData->fFullScreenState |= AV_FULLSCREEN_REQUEST_DONE;
	}
	else
#endif /*STB_PATCHES_190*/	
	if (pluginData->fX	  != pluginData->fPrevX	   || pluginData->fY		 != pluginData->fPrevY
	||  pluginData->fWidth != pluginData->fPrevWidth || pluginData->fHeight != pluginData->fPrevHeight 
	||  pluginData->fX	  != view_r.fX	   || pluginData->fY      != view_r.fY
#ifdef STB_PATCHES_190
	||  pluginData->fWidth != view_r.fWidth || pluginData->fHeight != view_r.fHeight
	|| !pluginData->didDrawAfterResize) 
#else
	||  pluginData->fWidth != view_r.fWidth || pluginData->fHeight != view_r.fHeight)
#endif
	{
	
#ifdef STB_PATCHES_190
		pluginData->didDrawAfterResize = slim_true;
		pluginData->fFullScreenState   = AV_FULLSCREEN_IDLE;
#endif
		pluginData->fPrevX	   = pluginData->fX		=view_r.fX;
		pluginData->fPrevY	   = pluginData->fY		=view_r.fY;
		pluginData->fPrevWidth  = pluginData->fWidth	=view_r.fWidth;
		pluginData->fPrevHeight = pluginData->fHeight =view_r.fHeight;

		pluginJSData = slim_handle_lock(pluginData->fPluginJSData);
		if(SLIM_E_OK == OIPFAVControl_UpdateScreenRectanglePeer(slim_nil, &pluginJSData->fOipfInstanceID,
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
#ifdef STB_PATCHES_190b
	slim_bool update_needed = slim_false;
	slim_bool last_change = slim_false;
#endif /* STB_PATCHES_190b */

	plugin_instance = instance->ndata;
	pluginData = instance->pdata;
	pluginData->fNPWindow = window;
	pluginData->fStream = slim_nil;

	if (pluginData->fX != window->x) {
		pluginData->fX = window->x;
#ifdef STB_PATCHES_190b
		update_needed = slim_true;
#endif /* STB_PATCHES_190b */
	}
	if (pluginData->fY != window->y) {
		pluginData->fY = window->y;
#ifdef STB_PATCHES_190b
		update_needed = slim_true;
#endif /* STB_PATCHES_190b */
	}
	if (pluginData->fWidth != window->width) {
#ifdef STB_PATCHES_190a
		if (!pending){
			pending = slim_true;
			pending_start_ts = slimGetTickCountPeer();
		} else {
			pending = slim_false;
		}
#endif
#ifdef STB_PATCHES_190b
		update_needed = slim_true;
#endif /* STB_PATCHES_190b */
		pluginData->fWidth = window->width;
	}
	if (pluginData->fHeight != window->height) {
#ifdef STB_PATCHES_190a
		if (!pending){
			pending = slim_true;
			pending_start_ts = slimGetTickCountPeer();
		} else {
			pending = slim_false;
		}
#endif
#ifdef STB_PATCHES_190b
		update_needed = slim_true;
		last_change = slim_true;
#endif /* STB_PATCHES_190b */
		pluginData->fHeight = window->height;
	}

#ifdef STB_PATCHES_190b
	if (!update_needed){
		if (APA_GetTimer(instance) < HBBTV_PLUGIN_UPDATE_RECT_INTERVAL)
			APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, avcontrolNSPlugin_Progress);
	}
	else{
#endif /* STB_PATCHES_190b */

#ifdef STB_PATCHES_190a
		if (!pending){
#endif
	
	if (window->window){	
#ifdef STB_PATCHES_190b	
		if(last_change){
#endif /* STB_PATCHES_190b */
			APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, avcontrolNSPlugin_Progress);
#ifdef STB_PATCHES_190b
		}
		else{
			APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL+HBBTV_PLUGIN_BIGDELAY_PROGRESS, avcontrolNSPlugin_Progress);
		}
#endif /* STB_PATCHES_190b */
	}
	else
		APA_KillTimer(instance);
#ifdef STB_PATCHES_190a
		} else {
			if ( (pending_start_ts + HBBTV_PLUGIN_SETWINDOW_DELAY_INTERVAL) < slimGetTickCountPeer()) {
				pending = slim_false;
/*printf("[LP_DEBUG]<%d> %s pending RESET pending_start_ts = %d \n", slimGetTickCountPeer(), "avcontrolNPP_SetWindow", pending, pending_start_ts);*/
				if (window->window){
#ifdef STB_PATCHES_190b
					if(last_change){
#endif /* STB_PATCHES_190b */
						APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, avcontrolNSPlugin_Progress);
#ifdef STB_PATCHES_190b
					}
					else{
						APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL+HBBTV_PLUGIN_BIGDELAY_PROGRESS, avcontrolNSPlugin_Progress);
					}
#endif /* STB_PATCHES_190b */
				}
				else
					APA_KillTimer(instance);
			}
#ifdef STB_PATCHES_190b
			else{
				if (update_needed){
					if(last_change){
						APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, avcontrolNSPlugin_Progress);
					}
					else{
						APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL+HBBTV_PLUGIN_BIGDELAY_PROGRESS, avcontrolNSPlugin_Progress);
					}
				}
			}
#endif /* STB_PATCHES_190b */
		}
#endif
/*printf("[LP_DEBUG]<%d> %s EXIT pending = %d pending_start_ts = %d \n", slimGetTickCountPeer(), "avcontrolNPP_SetWindow", pending, pending_start_ts);*/
#ifdef STB_PATCHES_190b
	} /*else no update*/
#endif /* STB_PATCHES_190b */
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

/* Obsolete now. Plugin description  added to TDOMExtMimeTypeList structure */
/* Delete stuff later. */
#if 0
#define SLIM_NPP_CEHTML_AVCONTROL_INFO         SLIM_T("CE-HEML A/V Stream Control plugin")
#define SLIM_NPP_CEHTML_AVCONTROL_DESCRIPTION  SLIM_T("plugin description mpeg video/audio | HE-AAC audio | WAVE audio stream")

/* need this without SLIM_T for being able to determine the sizeof at compile time for fMimeTypeLength */
#define SLIM_NPP_CEHTML_AVCONTROL_MIME_MPEG    ("video/mpeg|video/mp4|audio/mp4|audio/wav|audio/x-wave|audio/wave")

#define SLIM_NPP_CEHTML_AVCONTROL_SUFFIXES     SLIM_T("mp3, wave, acc, 3gp, mp4, mpg, mpeg| mp4, avc, m4v| mp4, m4a, aac| wav| wav | wav")
#define SLIM_NPP_CEHTML_AVCONTROL_FILEOPEN     SLIM_T("simple plugin file (*.mp3, *.wave, *.aac, *.3gp, *.mp4, *.mpg, *.mpeg)| MP4 Video (*.mp4)| HE-AAC audio file(*.aac)| wave audio file(*.wav)| wave audio file(*.wav)| wave audio file(*.wav)")
#endif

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

	for(i = 0; i < cDOMExtOIPFAVControlClass.fMIMETypeList.fNumMimeTypes; ++i) {
		if(i==0) {
			plugin_class.fName = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEName[0]);
			plugin_class.fMIMEType = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMETypes[i]);
			plugin_class.fSuffixes = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEExtensions[i]);
			plugin_class.fFileOpenName = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEFileOpen[i]);
			plugin_class.fDescription = String_NewCS(cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEDescription[i]);
		} else {
			TString_AppendCS(plugin_class.fMIMEType,SLIM_T("|"));
			TString_AppendCS(plugin_class.fSuffixes,SLIM_T("|"));
			TString_AppendCS(plugin_class.fFileOpenName,SLIM_T("|"));
			TString_AppendCS(plugin_class.fDescription,SLIM_T("|"));

			TString_AppendCS(plugin_class.fMIMEType, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMETypes[i]);
			TString_AppendCS(plugin_class.fSuffixes, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEExtensions[i]);
			TString_AppendCS(plugin_class.fFileOpenName, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEFileOpen[i]);
			TString_AppendCS(plugin_class.fDescription, cDOMExtOIPFAVControlClass.fMIMETypeList.fMIMEDescription[i]);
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
	TDOMValue v, cv;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_double speed = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		slim_handle_unlock(hndl);
		return;
	}
	
	TDOMArgs_GetItem(in_argv, 0, &v);
     /* added typecasts to satisfy ST20 compiler */
	TDOMValue_ToNumber((TDOMValue*) &v, (TScriptEngine) TScriptEngine_GetContext(in_engine), (TDOMValue*) &cv);
	if (!TDOMValue_IsNumber(&cv)) {
		slim_handle_unlock(hndl);
		TScriptEngine_SetTypeError(in_engine);
/*		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);*/
		return;
	}
	speed = TDOMValue_ToDouble(&cv);

	/*Get oth argument:Number speed*/

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;
	if (!pluginJSData->fSourceData) goto error_exit;
	/*command to play Media player.*/
	pfdata = TString_Lock(pluginJSData->fSourceData);
	result = OIPFAVControl_PlayPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, speed);
	switch(result){
	case SLIM_E_OK:
		pluginJSData->fSpeed = speed;
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_IOSLEEP:
		pluginJSData->fSpeed = speed;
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
	slim_int success;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		slim_handle_unlock(hndl);
		return;
	}

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	success = OIPFAVControl_StopPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
	TScriptEngine_SetReturn_boolean(in_engine, success == SLIM_E_OK);
#ifdef STB_PATCHES_HBBTV_QUEUE
	/* delete the queue when stop is pressed */
	OIPFAVControl_makeQueueEmpty(pluginJSData);
#endif /* STB_PATCHES_HBBTV_QUEUE */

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
	TDOMValue v;
	slim_char *pfdata = slim_nil;
	slim_int result = 0;
	slim_int pos = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		slim_handle_unlock(hndl);
		return;
	}
	
	/*Get oth argument:Number pos*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_ToInt32(&v, in_engine, &pos)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		goto error_exit;
	}

	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_SeekPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, pos);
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
	TDOMValue v;
	slim_int result = 0;
	slim_int volume = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		slim_handle_unlock(hndl);
		return;
	}
	
	/*Get oth argument:Number pos*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_ToInt32(&v, in_engine,&volume))
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		goto error_exit;
	}
	if (volume < 0) volume = 0;
	if (volume > 100) volume = 100;

	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_SetVolumePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, volume);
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
	slim_int result = 0;
	slim_int cur_track = 0;
	slim_int total_track = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		slim_handle_unlock(hndl);
		return;
	}
	
	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTrackPropertiesPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, &cur_track, &total_track);
	if (result == SLIM_E_OK) {
		/*Ugh!?*/
		result = OIPFAVControl_ChangeTrackPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, cur_track + 1);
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
	slim_int result = 0;
	slim_int cur_track = 0;
	slim_int total_track = 0;
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		slim_handle_unlock(hndl);
		return;
	}
	
	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTrackPropertiesPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, &cur_track, &total_track);
	if (result == SLIM_E_OK) {
		/*Ugh!?*/
		result = OIPFAVControl_ChangeTrackPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, cur_track - 1);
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
	result = OIPFAVControl_GetSinkPInfoSizePeerWrapper(slim_nil, &pluginJSData->oipfInstanceID, &size);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	tmp_str = (slim_char *)slim_memory_zeroalloc((size + 1));
	if (!tmp_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/*--- Get SinkPInfo --------*/
	result = OIPFAVControl_GetSinkPInfoPeerWrapper(slim_nil, &pluginJSData->oipfInstanceID, tmp_str);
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
/*		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);*/
		return;
	}
	arg_svl_dom_str = TDOMValue_MakeDOMString(&v);
	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTStateVarSizePeerWrapper(slim_nil, &pluginJSData->oipfInstanceID, &size);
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
	result = OIPFAVControl_GetTStateVarPeerWrapper(slim_nil, &pluginJSData->oipfInstanceID, tmp_str2, slim_strlen(tmp_str2), tmp_str);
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
/*		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);*/
		return;
	}
	arg_svvp_dom_str = TDOMValue_MakeDOMString(&v);

	/*error pluginJSData is destroyed*/
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTStateVarSizePeerWrapper(slim_nil, &pluginJSData->oipfInstanceID, &size);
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
	result = OIPFAVControl_SetTStateVarPeerWrapper(slim_nil, &pluginJSData->oipfInstanceID, tmp_str2, slim_strlen(tmp_str2), tmp_str);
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
	TDOMValue v;
	slim_int result = 0;
	slim_bool fullscreen = slim_false;
	TDOMString dom_str;
	slim_char *value;
	slim_handle hndl = slim_nil;
#ifdef STB_PATCHES_190
	TNSPluginInfo	info;
	TNSPlugin		*plugin;
	slim_int		err;
	slim_pix		plugin_instance_pix;
	slim_bool		bChanged = slim_false;
	TAVControlControlPluginData *pdata = slim_nil;
#endif /* STB_PATCHES_190 */

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		slim_handle_unlock(hndl);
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
/*		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);*/
		slim_handle_unlock(hndl);
		return;
	}

	/*error pluginJSData is destroyed */
	if(!pluginJSData) goto error_exit;

	/*command to play Media player.*/
	/*--- Full Screen --------*/
	result = OIPFAVControl_SetFullScreenPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, fullscreen);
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

#ifdef STB_PATCHES_190
	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	if (err == SLIM_E_OK)
	{
		if (plugin == slim_nil)
		{
			/* TScriptEngine_SetReferenceError(in_engine);*/
			TScriptEngine_WouldBlock(in_engine);
			goto error_exit;
		}
		TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);
		if (info.fInstance == slim_nil)
		{
			TScriptEngine_WouldBlock(in_engine);
			TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
			goto error_exit;
		}
		if (info.fNPP->pdata == slim_nil)
		{
			TScriptEngine_WouldBlock(in_engine);
			TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
			goto error_exit;
		}
		
		pdata = ( (TAVControlControlPluginData*) info.fNPP->pdata);
		bChanged = pdata->fFullScreen != fullscreen;
		
		switch(result) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
		case SLIM_E_WOULDBLOCK:				
			pdata->fFullScreen = fullscreen;
			break;
			
		default:
			break;
		}
		
		if(bChanged)
		{		
			pdata->fFullScreenState |= AV_FULLSCREEN_REQUEST;
			if (fullscreen) {
				TRect rect;
				
				SLIM_DP(("OIPFAVControlPrototype_setFullScreen current videowindow X=%d Y=%d W=%d H=%d",
					pdata->fX, pdata->fY, pdata->fWidth, pdata->fHeight ));
				
				APA_GetViewportRect(info.fNPP, &rect);
				APA_SetStylePosition(info.fNPP, APA_STYLE_PX, 0, APA_STYLE_PX, 0);
				APA_SetStyleSize(info.fNPP, APA_STYLE_PX,rect.fWidth, APA_STYLE_PX,rect.fHeight);
			} 
			else
			{				
				APA_SetStyleSize(info.fNPP, APA_STYLE_PX, pdata->fPrevWidth, 
											APA_STYLE_PX, pdata->fPrevHeight );
			}
		}
		TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
	}
#endif /* STB_PATCHES_190 */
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
	slim_handle hndl = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/*Check a number of arguments.*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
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
	slim_int i = 0;
	TDOMObj obj = slim_nil;
	TOIPFAVComponentProperty property;
	slim_char * strProperty = slim_nil;
	slim_handle hndl = slim_nil;
	TAVComponentArrayObjectValue* arrval;
	slim_handle h;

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

	/* according to OIPF specification, only COMPONENT_TYPE_VIDEO, COMPONENT_TYPE_AUDIO and COMPONENT_TYPE_SUBTITLE are allowed */
	if (component_type != OIPF_COMPONENT_TYPE_VIDEO
		&& component_type != OIPF_COMPONENT_TYPE_AUDIO
		&& component_type != OIPF_COMPONENT_TYPE_SUBTITLE)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		slim_handle_unlock(hndl);
		return;
	}

	avcomponentslength = OIPFAVControl_GetNumAVComponentsPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, component_type);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(avcomponentslength)
	{
#endif
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponentArray, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_METHOD_AVCONTROL_GETCOMPONENTS);

	h = TDOMObj_GetObjectValue(engine_class, obj);
	arrval = (TAVComponentArrayObjectValue*)slim_handle_lock(h);
	TSpecArray_Initialize(&arrval->fList,sizeof(TDOMObj));
		
    property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;

	for(i = 0; i < avcomponentslength; i++) {
		TString idstr = slim_nil;
		slim_int propertygetstatus = SLIM_E_GENERIC;
		OIPFAVControl_GetAVComponentIDByIndexPeer(slim_nil, &pluginJSData->fOipfInstanceID, component_type, i, (OIPFString*)&idstr);
		strProperty = TString_Lock(idstr);
		TString_Unlock(idstr);
		propertygetstatus = OIPFAVControl_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK )
		{
			if (property.fPropertyValue.fType == component_type)
			{
				TDOMObj avobj;
				avobj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponent, slim_nil, obj, (TString)idstr, SLIM_DOMEXT_CREATIONREASON_INDEXED_AVCONTROL_AVCOMPONENTARRAY_GETCOMPONENT);
				if (!avobj) {
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
					slim_handle_unlock(hndl);
					return;
				}

				TSpecArray_Append(&arrval->fList,&avobj);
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
	slim_handle_unlock(hndl);
}

void
OIPFAVControlPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TAVControlObjectValue *pluginJSData = slim_nil;
	TScriptEngineClass *engine_class;
	slim_int avcomponentslength = 0;
	slim_int component_type = -1;
	slim_int i = 0;
	TDOMObj obj = slim_nil;
	slim_handle hndl = slim_nil;
	TAVComponentArrayObjectValue* arrval;
	slim_handle h;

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
		return;
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);

	avcomponentslength = OIPFAVControl_GetNumActiveAVComponentsPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, component_type);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(avcomponentslength)
	{
#endif
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponentArray, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_METHOD_AVCONTROL_GETCOMPONENTS);

	/*	TScriptEngine_SetReturn_obj(in_engine, obj);*/
	h = TDOMObj_GetObjectValue(engine_class, obj);
	arrval = (TAVComponentArrayObjectValue*)slim_handle_lock(h);
	TSpecArray_Initialize(&arrval->fList,sizeof(TDOMObj));

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		TDOMObj avobj;
		OIPFAVControl_GetActiveAVComponentIDByIndexPeer(slim_nil, &pluginJSData->fOipfInstanceID, component_type, i, (OIPFString*)&idstr);
		avobj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_AVComponent, slim_nil, obj, (TString)idstr, SLIM_DOMEXT_CREATIONREASON_INDEXED_AVCONTROL_AVCOMPONENTARRAY_GETCOMPONENT);
		if (!avobj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			slim_handle_unlock(h);
			slim_handle_unlock(hndl);
			return;
		}
		TSpecArray_Append(&arrval->fList,&avobj);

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
	slim_handle_unlock(hndl);
}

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
		if (SLIM_E_GENERIC == OIPFAVControl_SelectComponentPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, id))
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
		if (SLIM_E_GENERIC == OIPFAVControl_UnselectComponentPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, id))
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

slim_bool
OIPFAVControlPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v);

slim_int
OIPFAVControl_setTypeForID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID *in_instance, slim_char *in_sourceid, slim_int in_len)
{
	TDOMValue type;
	TString mimetype = slim_nil;
	TDOMString dom_str = slim_nil;
	slim_bool ret = slim_false;
	slim_int err = SLIM_E_GENERIC;
	/* TODO: needs to be adapted to new peer format defined in oipfpeer_avcontrol.h */

	err = OIPFAVControl_GetMimeTypeForIDPeerWrapper(slim_nil, in_instance, in_sourceid, (OIPFString*)&mimetype);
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
	ret = OIPFAVControlPrototype_Set(in_engine, in_obj, SLIM_TKID_DOM1A_type, &type);
	TDOMString_Delete(TDOMValue_MakeDOMString(in_engine, &type));
	TDOMString_Delete(dom_str);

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

		if (!OIPFAVControlPrototype_Set(in_engine, in_obj, SLIM_TKID_DOM1A_data, &v))
			goto error_exit;

		id = TDOMString_Lock(dom_str);
		if (slim_strlen(id) <= 0) {
			TDOMString_Unlock(dom_str);
			TScriptEngine_SetReturn_boolean(in_engine, slim_false);
			return;
		}

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);
		/*error pluginJSData is destroyed*/
		if (!pluginJSData) {
			err = SLIM_E_NOMEM;
#ifdef STB_PATCHES_HBBTV_QUEUE
			TDOMString_Unlock(dom_str);
#endif /* STB_PATCHES_HBBTV_QUEUE */
			goto error_exit;
		}

		if (!OIPFAVControl_setTypeForID(in_engine, in_obj, &pluginJSData->fOipfInstanceID, id, slim_strlen(id))){
			TDOMString_Unlock(dom_str);
			slim_handle_unlock(hndl);
			goto error_exit;
		}
		/* TODO: needs to be checked against new peers */
#ifdef STB_PATCHES_HBBTV_QUEUE
		if( SLIM_E_OK == OIPFAVControl_SetSourcePeer(slim_nil, &pluginJSData->fOipfInstanceID, id) ) {
			/* delete any queued video when source is set */
			OIPFAVControl_makeQueueEmpty(pluginJSData);
			ret = slim_true;
		}
#else
		if( SLIM_E_OK == OIPFAVControl_SetSourcePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, TDOMString_Lock(dom_str)) )
			ret = slim_true;
#endif /* STB_PATCHES_HBBTV_QUEUE */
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
/*		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);*/
	}
	return;
}

#ifdef STB_PATCHES_HBBTV_QUEUE
/*!
@brief		Reads the mime type from the given AVControl DOMObj
@returns	true if the reading succeeded
			false otherwise
@note		the caller must release the memory allocated for out_mimetype
*/
static slim_bool
OIPFAVControlPrototype_getObjectMimeType(TScriptEngine in_engine, TDOMObj in_obj, slim_char **out_mimetype)
{
	TJSValue property;
	TFixedString tmp;
	TDOMString tmp_dom_str;
	slim_char *tmp_cstr;
	slim_int tmp_cstr_len;

	*out_mimetype = slim_nil;

	/* get encoding property:String */
	tmp = FixedString_NewCS(SLIM_T("type"));
	if (!tmp) {
		return slim_false;
	}

	TScriptEngine_InvokeGet((TJSThread) in_engine, (TJSObject) in_obj, tmp, JS_OBJECTGET_FLAG_NONE, (jsFValue *) &property); /* its NOK */
	/*OIPFAVControlPrototype_Get(in_engine, in_obj, SLIM_TKID_DOM1A_type, &property);     also NOK */
	if (!TDOMValue_IsDOMString((jsFValue *) &property)) {
		TFixedString_Delete(tmp);
		return slim_false;
	}
	/* tmp_dom_str = TDOMValue_GetDOMString(&property); */
	tmp_dom_str = TDOMValue_ToDOMString((TJSThread) in_engine, (jsFValue *) &property);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	if(!tmp_dom_str) {
		TFixedString_Delete(tmp);
		return slim_false;
	}
#endif

	tmp_cstr = TDOMString_Lock(tmp_dom_str);
	tmp_cstr_len = slim_strlen(tmp_cstr);
	*out_mimetype = slim_memory_zeroalloc(tmp_cstr_len + 1);
	if(!out_mimetype ) {
		TDOMString_Unlock(tmp_dom_str);
		TFixedString_Delete(tmp);
		return slim_false;
	}
	slim_strcpy(*out_mimetype, tmp_cstr);
	TDOMString_Unlock(tmp_dom_str);
	TFixedString_Delete(tmp);

	return slim_true;
}

/*!
@brief		Compares the mime type of the given object with the mime type of the given URL
@returns	true if the objects are of the same type (audio or video)
			false otherwise
@note		the extension is not taken into account in comparison
*/
static slim_bool
OIPFAVControlPrototype_testObjectMimeType(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_url)
{
	slim_int err = SLIM_E_GENERIC;
	slim_bool ret = slim_false;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TAVControlObjectValue *pdata = slim_nil;
	slim_handle hndl = slim_nil;
	TString url_mimetype = slim_nil;
	slim_char* s_urlmimetype = slim_nil;
	slim_char* s_objmimetype = slim_nil;
	slim_int slen = 0;

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pdata = (TAVControlObjectValue*)slim_handle_lock(hndl);

	/* error pdata is destroyed */
	if (!pdata) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}


	/* compute the mime type for the current object */
	if ( !OIPFAVControlPrototype_getObjectMimeType(in_engine, in_obj, &s_objmimetype) || ( slim_nil == s_objmimetype )) {
		err = SLIM_E_GENERIC;
		goto error_exit;
	}

	/* compute the mime type for the current url */
	err = OIPFAVControl_GetMimeTypeForIDPeer(slim_nil, &pdata->fOipfInstanceID, in_url, (OIPFString*)&url_mimetype);
	if ( SLIM_E_GENERIC == err ) {
#ifdef STB_PATCHES_HBBTV_BOX_COMPAT
		/* [LP_DEBUG] currently on the box the mime type function is returning an error almost all the time - so call our local implementation for tests */
		err = OIPFAVControl_GetMimeTypeForIDPeer1(slim_nil, &pdata->fOipfInstanceID, in_url, (OIPFString*)&url_mimetype);
		if ( SLIM_E_GENERIC != err )
		/* do nothing */err = err;
		else
#endif
		goto error_exit;

	}

	/* compare if both mime types are in the same class, i.e. audio/video */
	s_urlmimetype = (slim_char*)TString_Locate(url_mimetype);
	slen = TString_Length(url_mimetype);
	if ( (slim_nil != s_urlmimetype) && ( slen > 0 ) )
	{
		if (slim_ss_iprefix_cs(s_objmimetype, slim_strlen(s_objmimetype), SLIM_T("audio"))) {
			/* the current avstream has type audio/xxx */
			if ( slim_ss_iprefix_cs(s_urlmimetype, slen, SLIM_T("audio"))) {
				ret = slim_true;
			}
		} else {
			/* the current avstream has type video/xxx */
			if ( slim_ss_iprefix_cs(s_urlmimetype, slen, SLIM_T("video"))) {
				ret = slim_true;
			}
		}
	}

	slim_memory_free(s_objmimetype);
	TString_Unlocate(url_mimetype);
	TString_Delete(url_mimetype);
	url_mimetype = slim_nil;

error_exit:
	if (url_mimetype)
		TString_Delete(url_mimetype);
	slim_handle_unlock(hndl);
SLIM_DP(("[LP_DEBUG]<%d> %s %x in_url=%s ret=%d\n", slimGetTickCountPeer(), "OIPFAVControlPrototype_testObjectMimeType", in_obj, in_url, ret));
	return ret;
}


/*!
@brief Adds the given string to the given queue not before converting it to TString
*/
static slim_bool
OIPFAVControl_addToQueue(TAVControlObjectValue* in_pdata, slim_char* in_url)
{
	TString str;
	slim_bool ret;

/*SLIM_DP(("[LP_DEBUG]<%d> %s %x in_url=%s\n", slimGetTickCountPeer(), "OIPFAVControl_addToQueue", in_pdata, in_url));*/

	if (!in_pdata)
		return slim_false;

	str = String_NewCS(in_url);
	if (!str) {
		return slim_false;
	}
	ret = (slim_nil != TSpecList_Append(in_pdata->fQueueData, &str));

	/* call some peer function to report the queuing and enable the pre-buffering */
	if (ret) {
SLIM_DP(("[LP_DEBUG]<%d> %s ADDED %s\n", slimGetTickCountPeer(), "OIPFAVControl_addToQueue", in_url));
		OIPFAVControl_QueuePeer(slim_nil, &in_pdata->fOipfInstanceID, in_url, slim_true);
	}

	return ret;
}


/*!
@brief		Removes the first element from the queue and returns a pointer to it.
@return		A pointer to the element that was the first in the queue or slim_nil otherwise.
@note		The memory allocated for the element must be released by the caller.
*/
static TString
OIPFAVControl_extractFromQueue(TAVControlObjectValue* in_pdata)
{
	slim_pix first;
	TString ret = slim_nil;
	TString s;

/*SLIM_DP(("[LP_DEBUG]<%d> %s %x \n", slimGetTickCountPeer(), "OIPFAVControl_extractFromQueue", in_pdata));*/

	if (!in_pdata)
		return slim_nil;

	if (!in_pdata->fQueueData)
		return slim_nil;

	if (TSpecList_IsEmpty(in_pdata->fQueueData))
		return slim_nil;

	first = TSpecList_First(in_pdata->fQueueData);
	if (slim_nil == first)
		return slim_nil;

	TSpecList_GetItem(in_pdata->fQueueData, first, &s);
	ret = String_NewTS(s);
	if (ret) {
		/* call some peer function to report the deletion and disable the pre-buffering */
        /*SLIM_DP(("[LP_DEBUG]<%d> %s EXTRACTED %s\n", slimGetTickCountPeer(), "OIPFAVControl_extractFromQueue", TString_Lock(s))); TString_Unlock(s);*/
		OIPFAVControl_QueuePeer(slim_nil, &in_pdata->fOipfInstanceID, TString_Lock(s), slim_false);
		TString_Unlock(s);
	}
	TString_Delete(s);
	TSpecList_Remove(in_pdata->fQueueData, first);

	return ret;
}


/*!
@brief	Removes all the elements in the given queue
*/
#ifndef SLIM_CONFIG_USE_HBBTV_ERRATA
static 
#endif 
void
OIPFAVControl_makeQueueEmpty(TAVControlObjectValue* in_pdata)
{
	TString s;
	slim_pix first;
    /*SLIM_DP(("[LP_DEBUG]<%d> %s %x \n", slimGetTickCountPeer(), "OIPFAVControl_makeQueueEmpty", in_pdata));*/
	if (!in_pdata)
		return;

	if (!in_pdata->fQueueData)
		return;

	if (TSpecList_IsEmpty(in_pdata->fQueueData))
		return;

	/* call some peer function to report the deletion of all videos and stop the pre-buffering */
	OIPFAVControl_QueuePeer(slim_nil, &in_pdata->fOipfInstanceID, slim_nil, slim_false);

	while (first = TSpecList_First(in_pdata->fQueueData)) {
		TSpecList_GetItem(in_pdata->fQueueData, first, &s);
		TString_Delete(s);
		TSpecList_Remove(in_pdata->fQueueData, first);
	}

	TSpecList_MakeEmpty(in_pdata->fQueueData);
}


/*!
@brief		Looks up the given url in the given queue.
@return		slim_true if the string was found in the queue
slim_false otherwise
*/
static slim_bool
OIPFAVControl_findURLInQueue(TSpecList* in_queue, slim_char* in_url)
{
	TString str;
	slim_bool ret = slim_false;
	slim_pix pix;
	/*SLIM_DP(("[LP_DEBUG]<%d> %s %x in_url = %s \n", slimGetTickCountPeer(), "OIPFAVControl_findURLInQueue", in_queue, in_url));*/
	if (!in_queue)
		return slim_false;

	if (TSpecList_IsEmpty(in_queue))
		return slim_false;

	pix = TSpecList_First(in_queue);

	while ( pix && (slim_false == ret)) {
		TSpecList_GetItem(in_queue, pix, &str);
		if ( !slim_strcmp_nocase(in_url, TString_Lock(str)) )	{
			/* the given url is already in the queue */
			ret = slim_true;
		}
		TString_Unlock(str);
		pix = TSpecList_Next(in_queue, pix);
	}
	/*SLIM_DP(("[LP_DEBUG]<%d> %s returning %d\n", slimGetTickCountPeer(), "OIPFAVControl_findURLInQueue", ret));*/
	return ret;
}

/*!
@brief		Starts playing the given url in the given AVControl object.
			it also updates the fSourceData field and the object.data
@return		slim_true if everything succeeded.
			slim_false otherwise
@note		the function sets the return state for the given script engine to IOSleep or WouldBlock
*/
static slim_bool
OIPFAVControl_playOnQueueing(TScriptEngine in_engine, TDOMObj in_obj, TAVControlObjectValue *in_pdata, slim_char* in_url)
{
	TDOMString dom_str;
	slim_double speed;
	slim_int err = SLIM_E_GENERIC;
	TDOMValue v;
	slim_bool ret;
SLIM_DP(("[LP_DEBUG]<%d> %s %x in_url = %s \n", slimGetTickCountPeer(), "OIPFAVControl_playOnQueueing", in_pdata, in_url));
	if (!in_url || !in_engine || !in_obj || !in_pdata)
		return slim_false;

	/* set the data field - the type field must not change */
#ifdef SLIM_CONFIG_USE_4361_BUGFIX
	{
		TString s=String_NewCS(in_url);
		ret = (slim_nil != TSpecList_Append(in_pdata->fQueueData, &s));
		if(!ret)
		{
			TString_Delete(s);
			return slim_false;
		}
	}
#endif
	/* prepare the data field */
	dom_str = DOMString_NewCS(in_url);
	//TDOMValue_SetDOMString(&v, dom_str);
	TDOMValue_SetDOMString(in_engine, &v, dom_str);

	/* set a flag to true so that the OIPFAVControlPrototype_Set will not delete the current queue
	   because this call is coming while playing from the queue
	*/
	in_pdata->fFlags |= AV_FLAG_PLAYING_FROM_QUEUE;

	/* this call will trigger OIPFAVControlPrototype_Set()
	   therefore change the fSourceData field and call the SetSource peer */
/*	ret = TJSObject_InvokePutSS(in_engine, in_obj, SLIM_T("data"), 4, &v); */
	ret = OIPFAVControlPrototype_Set(in_engine, in_obj, SLIM_TKID_DOM1A_data, &v);
	TDOMString_Delete(dom_str);

	/* clear this flag so the next calls to OIPFAVControlPrototype_Set will delete the current queue */
	in_pdata->fFlags &= ~AV_FLAG_PLAYING_FROM_QUEUE;

	/* setting the data field failed */
	if (!ret)
		return slim_false;

	err = OIPFAVControl_SetSourcePeer(slim_nil, &in_pdata->fOipfInstanceID, in_url);

	/* leave the current speed untouched */
	speed = in_pdata->fSpeed;

	ret = slim_true;
	/* start playing the given stream with the previous speed */
	err = OIPFAVControl_PlayPeer(slim_nil, &in_pdata->fOipfInstanceID, speed);
SLIM_DP(("[LP_DEBUG]<%d> %s OIPFAVControl_PlayPeer(%x) returns %d \n", slimGetTickCountPeer(), "OIPFAVControl_playOnQueueing", &in_pdata->fOipfInstanceID, err));
	switch(err){
			case SLIM_E_OK:
				break;
			case SLIM_E_IOSLEEP:
				TScriptEngine_IOSleep(in_engine);
				break;
			case SLIM_E_WOULDBLOCK:
				TScriptEngine_WouldBlock(in_engine);
				break;
			case SLIM_E_NOMEM:
			case SLIM_E_GENERIC:
			case SLIM_E_INVAL:
			case SLIM_E_NOTSUPPORTED:
			default:
				ret = slim_false;
				break;
	}

	return ret;
}

#define STATE_CODE_STRING(__code) (\
	__code == 0 ?	"OIPF_AVCONTROL_PLAYSTATE_STOPPED" :( \
	__code == 1 ?	"OIPF_AVCONTROL_PLAYSTATE_PLAYING" :( \
	__code == 2 ?	"OIPF_AVCONTROL_PLAYSTATE_PAUSED" :( \
	__code == 3 ?	"OIPF_AVCONTROL_PLAYSTATE_CONNECTING" :( \
	__code == 4 ?	"OIPF_AVCONTROL_PLAYSTATE_BUFFERING" :( \
	__code == 5 ?	"OIPF_AVCONTROL_PLAYSTATE_FINISHED" : \
	"OIPF_AVCONTROL_PLAYSTATE_ERROR" ) ) ) ) ) )


void
OIPFAVControlPrototype_queue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMString dom_str;
	slim_int err = SLIM_E_GENERIC;
	slim_bool ret;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TAVControlObjectValue *pdata = slim_nil;
	slim_handle hndl = slim_nil;

	ret = slim_false;
	dom_str = slim_nil;
/*SLIM_DP(("[LP_DEBUG]<%d> %s\n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue"));*/
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pdata = (TAVControlObjectValue*)slim_handle_lock(hndl);
	/* error pdata is destroyed */
	if (!pdata) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
/*SLIM_DP(("[LP_DEBUG]<%d> %s %x \n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue", pdata));*/
	if (TDOMValue_IsNull(&v))
	{
SLIM_DP(("[LP_DEBUG]<%d> %s called with NULL\n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue"));
		/* delete any queued video */
		OIPFAVControl_makeQueueEmpty(pdata);

		ret = slim_true;
	}
	else if(TDOMValue_IsDOMString(&v))
	{
		slim_char *url;
		OIPFAVControlPlayStateEnum state_code;

		dom_str = TDOMValue_ToDOMString(in_engine, &v);
		if (slim_nil == dom_str) {
			err = SLIM_E_NOMEM;
			goto error_exit;
		}

		url = TDOMString_Lock(dom_str);
SLIM_DP(("[LP_DEBUG]<%d> %s called with %s \n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue", url));

		/* Check the mime type of the given string against the mime type of the current object*/
/*	but this is actually not working! type in avctrl is not stored & peer returns undefined!
		if ( !OIPFAVControlPrototype_testObjectMimeType(in_engine, in_obj, url) ) {
			TDOMString_Unlock(dom_str);
			ret = slim_false;
			goto normal_exit;
		} */

		/* check playing state and start playing directly if stopped */
		state_code = OIPFAVControl_GetPlayStatePeer(slim_nil, &pdata->fOipfInstanceID);
SLIM_DP(("[LP_DEBUG]<%d> %s PlayState = %s \n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue", STATE_CODE_STRING(state_code)));
		if (	(OIPF_AVCONTROL_PLAYSTATE_STOPPED == state_code)
			||	(OIPF_AVCONTROL_PLAYSTATE_FINISHED == state_code)
			||  (OIPF_AVCONTROL_PLAYSTATE_ERROR == state_code)  ) {
#ifdef SLIM_CONFIG_USE_4361_BUGFIX
			if ( !OIPFAVControl_findURLInQueue(pdata->fQueueData, url)) {
#endif
			if ( ! OIPFAVControl_playOnQueueing(in_engine, in_obj, pdata, url) ){
				TDOMString_Unlock(dom_str);
				goto error_exit;
			}
			ret = slim_true;
#ifdef SLIM_CONFIG_USE_4361_BUGFIX
			}
			else
			{
				ret=slim_false;
			}
#endif

		} else {		/* a stream is already playing - try to queue this one */
			if ( !TSpecList_IsEmpty(pdata->fQueueData) ) {
				if ( !OIPFAVControl_findURLInQueue(pdata->fQueueData, url)) {
					/* the given url was not found in the queue - so add it at the end of the queue */
					ret = OIPFAVControl_addToQueue(pdata, url);
				} else {
					ret = slim_false;
				}
			} else { /* the queue is empty */
				ret = OIPFAVControl_addToQueue(pdata, url);
			}
		}

		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	} else {
SLIM_DP(("[LP_DEBUG]<%d> %s NOT called with a string \n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue"));
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

normal_exit:
SLIM_DP(("[LP_DEBUG]<%d> %s normal exit with %d \n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue", ret));
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_boolean(in_engine, ret);
	return;
error_exit:
SLIM_DP(("[LP_DEBUG]<%d> %s error exit with %d \n", slimGetTickCountPeer(), "OIPFAVControlPrototype_queue", ret));
	slim_handle_unlock(hndl);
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


/*!
@brief		Triggers the startup of the next stream from the internal queue if the play stat changed to stopped.
@returns	true	if the triggering of the next item was successful
			false	if an error occurred during execution
@note		This gets called on every PlayStateChanged and relies on this.
*/
slim_bool
OIPFAVControl_checkPlayQueue(TScriptEngine in_engine, TBrowserPane* pane, slim_pix outline_pix)
{
	OIPFAVControlPlayStateEnum state_code;
	slim_bool ret;
	TAVControlObjectValue *pdata = slim_nil;
	slim_handle hndl = slim_nil;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	slim_pix outpix;
/*SLIM_DP*("[LP_DEBUG]<%d> %s\n", slimGetTickCountPeer(), "OIPFAVControl_checkPlayQueue"));*/
	ret = slim_false;

	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);
	hndl = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);

	pdata = (TAVControlObjectValue*)slim_handle_lock(hndl);
/*SLIM_DP(("[LP_DEBUG]<%d> %s %x \n", slimGetTickCountPeer(), "OIPFAVControl_checkPlayQueue", pdata));*/
	/* error pdata is destroyed */
	if (!pdata) {
		goto error_exit;
	}

	if ( !TSpecList_IsEmpty(pdata->fQueueData)) {
		/* check playing state and start playing directly if stopped */
		state_code = OIPFAVControl_GetPlayStatePeer(slim_nil, &pdata->fOipfInstanceID);
SLIM_DP(("[LP_DEBUG]<%d> %s PlayState = %d \n", slimGetTickCountPeer(), "OIPFAVControl_checkPlayQueue", STATE_CODE_STRING(state_code)));
		if (	(OIPF_AVCONTROL_PLAYSTATE_STOPPED == state_code)
			||	(OIPF_AVCONTROL_PLAYSTATE_FINISHED == state_code)
			||  (OIPF_AVCONTROL_PLAYSTATE_ERROR == state_code)  )	{

			TDOMObj* obj;
			TString str;

			obj = TDOMExtObjectHolder_FindObject(holder, outline_pix, outline);
			if (!obj)
				goto error_exit;

			str = OIPFAVControl_extractFromQueue(pdata);
			if (slim_nil == str)
				goto error_exit;

			ret = OIPFAVControl_playOnQueueing(in_engine, *obj, pdata, TString_Lock(str));
			TString_Unlock(str);
			TString_Delete(str);

			if (!ret)
				goto error_exit;
		} else {
			/* a stream is already playing - wait to be called again */
			ret = slim_false;
		}
	}
/*SLIM_DP(("[LP_DEBUG]<%d> %s normal exit with %d \n", slimGetTickCountPeer(), "OIPFAVControl_checkPlayQueue", ret));*/
	slim_handle_unlock(hndl);
	return ret;
error_exit:
/*SLIM_DP(("[LP_DEBUG]<%d> %s error exit with %d \n", slimGetTickCountPeer(), "OIPFAVControl_checkPlayQueue", ret));*/
	slim_handle_unlock(hndl);
	return slim_false;
}

#endif /* STB_PATCHES_HBBTV_QUEUE */


static slim_bool
OIPFAVControl_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	return slim_true;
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
			TDOMExt_UnregisterInstance(&pluginJSData->fOipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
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
					TDOMString_Delete(str);
				}
			}
		}
		break;
	case SLIM_TKID_DOM1A_playPosition:
		{
			slim_int cur_pos = 0;
			slim_int total_time = 0;
			/*--- get position info for extend peer --------*/
			result = OIPFAVControl_GetPositionAndDurationPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, &cur_pos, &total_time);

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
			result = OIPFAVControl_GetPositionAndDurationPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, &cur_pos, &total_time);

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
			state_code = OIPFAVControl_GetPlayStatePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
			TDOMValue_SetInt(self, out_v, state_code);
		}
		break;

	case SLIM_TKID_DOM1A_error:
		{
			OIPFAVControlErrorEnum err = OIPF_AVCONTROL_ERROR_AVFORMATNOTSUPPORTED;
			err = OIPFAVControl_GetErrorPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
			if (OIPF_AVCONTROL_ERROR_NONE==err)
				TDOMValue_SetUndefined(out_v);
			else
#endif
 			TDOMValue_SetInt(self, out_v, (slim_int)err);
		}
		break;
	case SLIM_TKID_DOM1A_speed:
		{
			slim_double speed = OIPFAVControl_GetCurrentSpeedPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
			TDOMValue_SetDouble(self, out_v, speed);
		}
		break;
	case SLIM_TKID_DOM1A_nrTracks:
		{
			slim_int cur_track = 0;
			slim_int total_track = 0;
			/*--- Get the current trackNumInfo from extend peer --------*/
			result = OIPFAVControl_GetTrackPropertiesPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, &cur_track, &total_track);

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
			result = OIPFAVControl_GetTrackPropertiesPeerWrapper(slim_nil,&pluginJSData->fOipfInstanceID, &cur_track, &total_track);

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
 			slim_bool result = OIPFAVControl_GetFullScreenPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
 			TDOMValue_SetBool(out_v, result);
		}
		break;
	case SLIM_TKID_DOM1A_playSpeeds:
    {
        slim_double speed = 0.0;
        /* Array variables */
        slim_int count = 0;
        slim_int i = 0;
        /* Variables needed by JS engine */
        TDOMObj arr = slim_nil;
        TJSClass *js_class;
        jsFState *state;
        jsFCellObject *obj;

        js_class = TJSThread_JSClass(self);
        state = sii_reint_cast(jsbFThread *, self->fThread);

        count = OIPFAVControl_GetNumPlaybackSpeedsPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID);
        obj = jsFState_NewCellArrayObject(state, count, sii_nil);
        if (!obj) {
            result = SLIM_E_NOMEM;
            goto error_exit;
        }
        arr = sii_down_cast(TJSObject, obj);
        SLIM_ASSERT(!TJSCell_BelongsToTJSClassGC(&obj->b));
        if (TJSCell_BelongsToTJSClassGC(&obj->b)) {
            result = SLIM_E_GENERIC;
            goto error_exit;
        }

        if (!TJSObject_GCLock(js_class, arr)) {
            result = SLIM_E_GENERIC;
            goto error_exit;
        }

        for(i = 0; i < count; i++) {
			TDOMValue v;
            speed = OIPFAVControl_GetPlaybackSpeedForIndexPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, i);
            TDOMValue_SetDouble(self, &v, speed);
            jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, arr), state, i, v);
        }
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
		TDOMValue_SetNull(out_v);
		TScriptEngine_SetTypeError(self);
/*		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);*/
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
			if (pluginJSData->fSourceData){
			    TString_Delete(pluginJSData->fSourceData);
			    pluginJSData->fSourceData = slim_nil;
			}
			pluginJSData->fSourceData = str;
			OIPFAVControl_StopPeer(slim_nil, &pluginJSData->fOipfInstanceID);
			result = OIPFAVControl_SetSourcePeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, tmp);
			TDOMString_Unlock(dom_str);
			TDOMString_Delete(dom_str);
#ifdef STB_PATCHES_HBBTV_QUEUE
#ifndef SLIM_CONFIG_USE_HBBTV_ERRATA
			if (! (pluginJSData->fFlags&AV_FLAG_PLAYING_FROM_QUEUE) ) {
#endif
				OIPFAVControl_makeQueueEmpty(pluginJSData);
#ifndef SLIM_CONFIG_USE_HBBTV_ERRATA
			}
#endif
#endif /* STB_PATCHES_HBBTV_QUEUE */
			if (result == SLIM_E_GENERIC) {
				goto error_exit;
			}
		}
		break;
	case SLIM_TKID_DOM1A_currentTrackIndex:
		{
			slim_int track;
			if (!TDOMValue_ToInt32(in_v, self,&track)) {
				TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
				goto error_exit;
			}

			result = OIPFAVControl_ChangeTrackPeerWrapper(slim_nil, &pluginJSData->fOipfInstanceID, track);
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
			OIPFAVControl_SetPersistAfterDiscardInstancePeer(slim_nil, &pluginJSData->fOipfInstanceID, persist);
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
			if (SLIM_E_GENERIC == OIPFAVControl_UpdateScreenRectanglePeerWrapper(slim_nil, &pluginJSData->oipfInstanceID ,out_r.fX, out_r.fY, w,out_r.fHeight))
				goto error_exit;
		}

		break; */
	default:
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
/*		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);*/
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
	TDOMBind* bind;

	engine_class = TScriptEngine_Class(self);
	outline_pix = (slim_pix)in_ctor_ctx;
	outline = (TPageOutline*)in_ctor_param;
	holder = TDOMExt_GetObjectHolderByScriptEngineClass(engine_class);
	/* Check does object was registered by NPP */
	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj) /* If not, create new one */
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
		
		regobj = slim_handle_zeroalloc(sizeof(TAVControlObjectValue));
		pluginJSData = slim_handle_lock(regobj);

		bind = TDOMObj_GetBind(engine_class,in_obj);
		pluginJSData->fOipfInstanceID.fBrowserWindow = bind->fSelfPane->fBrowserWindow;
		pluginJSData->fOipfInstanceID.fBrowserPane = bind->fSelfPane;
		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceAVControl);

		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;
		pluginJSData->fSourceData = slim_nil; /* media URL */
#ifdef STB_PATCHES_HBBTV_QUEUE
		pluginJSData->fQueueData = slim_memory_zeroalloc(sizeof(TSpecList));
		TSpecList_Initialize(pluginJSData->fQueueData, sizeof(TString));
		pluginJSData->fFlags = 0;
#endif /*STB_PATCHES_HBBTV_QUEUE*/
		pluginJSData->fSpeed = 1.0;
		pluginJSData->fPersist = slim_false;
		pluginJSData->fIsAppendedToDOM = slim_false;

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
		{	/* fMIMEName */
			SLIM_T("CE-HEML A/V Stream Control plugin name"),	/* 1 */
			SLIM_T(""),											/* 2 */
			SLIM_T(""),											/* 3 */
			SLIM_T(""),											/* 4 */
			SLIM_T(""),											/* 5 */
			SLIM_T(""),											/* 6 */
			SLIM_T(""),											/* 7 */
			SLIM_T(""),											/* 8 */
			SLIM_T(""),											/* 9 */
			SLIM_T(""),											/* 10 */
		},
		{	/* fMIMEDescription */
			SLIM_T("plugin mpeg video/audio"),		/* 1 */
			SLIM_T("plugin mp4 video/audio"),		/* 2 */
			SLIM_T("plugin mpeg4 video/audio"),		/* 3 */
			SLIM_T("plugin wmv video/audio"),		/* 4 */
			SLIM_T("plugin mp4 audio stream"),		/* 5 */
			SLIM_T("plugin mpeg audio stream"),		/* 6 */
			SLIM_T("plugin wav audio stream"),		/* 7 */
			SLIM_T("plugin x-wave audio stream"),	/* 8 */
			SLIM_T("plugin wave audio stream"),		/* 9 */
			SLIM_T("plugin asf video"),				/* 10 */
		},
		{	/* fMIMETypes */
			SLIM_T("video/mpeg"),			/* 1 */
			SLIM_T("video/mp4"),			/* 2 */
			SLIM_T("video/mpeg4"),			/* 3 */
			SLIM_T("video/x-ms-wmv"),		/* 4 */
			SLIM_T("audio/mp4"),			/* 5 */
			SLIM_T("audio/mpeg"),			/* 6 */
			SLIM_T("audio/wav"),			/* 7 */
			SLIM_T("audio/x-wave"),			/* 8 */
			SLIM_T("audio/wave"),			/* 9 */
			SLIM_T("video/x-ms-asf"),		/* 10 */
		},
		{	/* fMIMEExtensions */
			SLIM_T("mp3, wave, acc, 3gp, mp4, mpg, mpeg"),	/* 1 */
			SLIM_T("mp4, avc, m4v"),						/* 2 */
			SLIM_T("mp4, m4a, m4v"),						/* 3 */
			SLIM_T("wmv"),									/* 4 */
			SLIM_T("mp4, m4a, aac"),						/* 5 */
			SLIM_T("mp4, m4a, aac"),						/* 6 */
			SLIM_T("mp3, mpg, mp2"),						/* 7 */
			SLIM_T("wav"),									/* 8 */
			SLIM_T("wav"),								/* 9 */
			SLIM_T("asf, wma, wmv"),									/* 10 */
		},
		{	/* fMIMEFileOpen */
			SLIM_T("simple plugin file (*.mp3, *.wave, *.aac, *.3gp, *.mp4, *.mpg, *.mpeg)"), /* 1 */
			SLIM_T("MP4 Video (*.mp4)"),					/* 2 */
			SLIM_T("MP4 Video (*.mp4)"),					/* 3 */
			SLIM_T("wave audio file(*.wmv)"),				/* 4 */
			SLIM_T("HE-AAC audio file(*.aac)"),				/* 5 */
			SLIM_T("mpeg audio file"),						/* 6 */
			SLIM_T("wave audio file(*.wav)"),				/* 7 */
			SLIM_T("wave audio file(*.wav)"),				/* 8 */
			SLIM_T("wave audio file(*.wav)"),			/* 9 */
			SLIM_T("asf video file(**.asf, *.wma, .wmv)"),	/* 10 */
		},
		10 /* fNumMimeTypes */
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
#endif
