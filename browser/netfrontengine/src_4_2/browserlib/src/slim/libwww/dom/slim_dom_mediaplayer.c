/*
	()slim_npp_mp.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "slim/libwww.h"
#include <slim/www/nsplugin.h>
#include <slim/www/npglue.h>
#include <slim/mediaplayer/mp_peer.h>
#include "slim_dom_ext_private.h"
#include "slim_dom_ext_framework.h"



#define PLUGIN_UPDATE_RECT_INTERVAL (50)
#ifdef STB_PATCHES_190a
#define PLUGIN_SETWINDOW_DELAY_INTERVAL 333
#endif
#ifdef STB_PATCHES_190b
#define PLUGIN_BIGDELAY_PROGRESS 1500
#endif


#ifdef STB_PATCHES_190a
static slim_int pending_start_ts = 0;
static slim_bool pending = slim_false;
#endif





/* simple plugin */




typedef struct TMPControlPData_ TMPControlPData;
struct TMPControlPData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	slim_int fWidth;
	slim_int fHeight;
	slim_int fPrevX;
	slim_int fPrevY;
	slim_int fPrevWidth;
	slim_int fPrevHeight;
	slim_int fZindex;
	slim_opaque fMplayer; /* pointer to mplayer */
	NPMIMEType pszMIMEType;
	NPStream *pstStream;
	slim_char *pMessage;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener stmpMouseDownEventListener;
#endif /*SLIM_CONFIG_DOM*/
	slim_handle fPluginJSData;
	slim_bool  fAutoPlay;
	slim_bool  fMuted;
	slim_char*   fTagId;
	slim_bool   fShowControls;
	TString fSourceData;
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
	TOIPFInstanceID fPluginInstanceId;
#else
	TOIPFInstanceID* fDataOIPFInstanceId;
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
	TString fPreloadString;
	slim_bool fLoop;
#ifdef STB_PATCHES_190
	slim_bool didDrawAfterResize;
	slim_bool fFullScreen;
	slim_int  fFullScreenState;
	slim_int  fBeforeFullScreenX;
	slim_int  fBeforeFullScreenY;
	slim_int  fBeforeFullScreenWidth;
	slim_int  fBeforeFullScreenHeight;
#endif /* STB_PATCHES_190 */
};
#define MP_OBJECT_GENERIC_DATA								\
	TOIPFInstanceID fOipfInstanceID;							\
	TDOMObj			fRefObject;									\
	/* Set during JS object creation */							\
	TBrowserPane *fBrowserPane;									\
	TPageEditor* fEditor;										\
	slim_pix fElementPix;										\
	/* Set only when plugin has plugin instance available */	\
	slim_pix fPageEmbedPix;										\
	/** @WB **/													\
    /* Fix for late object release  by GC */					\
    TBrowserWindow* fBrowserWindow;								\
	/* Flag to check if object has been appended to DOM */		\
	slim_bool fIsAppendedToDOM;									\
	/** @WB **/

static slim_int mpNDCMethod_pause(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static NPError 
mpNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void 
mpNPP_Shutdown(void)
{

} 


#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
TOIPFInstanceID* gVideoInstanceId = slim_nil;
slim_int SetSrcFromSourceElement(TScriptEngine in_engine, TDOMObj in_obj, slim_char* in_url)
{
	TScriptEngineClass	*engine_class;
	TPageDepot			*depot;
	TPageEditor			*editor;
	TMPControlPData		*pluginData;
	TBrowserPane		*pane;
	TNSPlugin			*plugin;
#ifdef STB_PATCHES_CLEAN_URL
	TURLString			local_url;
	slim_char *complete_url;
	slim_split_ss ss;
	slim_char *clean_url;
#endif

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetPane(engine_class, in_obj, &pane);
#ifdef STB_PATCHES_CLEAN_URL
	if(slim_strncmp_nocase(in_url,SLIM_T("http://"), 7)){
		local_url =TDOMObj_GetLocation(engine_class, in_obj);
		if (local_url != slim_nil){					
			complete_url = (slim_char*)slim_memory_zeroalloc(TURLString_Length(local_url) + slim_strlen(in_url)+1);

			if (complete_url != slim_nil) {
				SLIM_SPLIT_SS_SET(ss, TURLString_Locate(local_url), TURLString_Length(local_url));
				
				if(slim_rsplbefore_char(&ss, SLIM_C('/'))){
					slim_strncat(complete_url,ss.s,ss.len);
					slim_strcat(complete_url,in_url);
					SLIM_SPLIT_SS_SET(ss,slim_nil,0);
				}
				TURLString_Unlocate(local_url);
			}
		}
	}
#endif // STB_PATCHES_CLEAN_URL

	depot = TBrowserPane_PageDepot(pane);
	editor = TPageDepot_PageEditor(depot);

	plugin = editor->fClass->fNSPlugin;

	pluginData = (TMPControlPData *)plugin->fVideoUserdata;
	if (!pluginData) return SLIM_E_GENERIC;

#ifdef STB_PATCHES_CLEAN_URL
	if(slim_strncmp_nocase(in_url,SLIM_T("http://"), 7)){
		clean_url=(slim_char*)slim_memory_zeroalloc(slim_strlen(complete_url)+1);
		slim_url_format_unescape_ss(clean_url, complete_url, slim_strlen(complete_url));
		slim_memory_free(complete_url);
	}
	else{
		clean_url=(slim_char*)slim_memory_zeroalloc(slim_strlen(in_url)+1);
		slim_url_format_unescape_ss(clean_url, in_url, slim_strlen(in_url));
	 }

	MP_SetSrcPeer((TOIPFInstanceID*)plugin->fVideoUserdata,clean_url);
	slim_memory_free(clean_url);
#else
	MP_SetSrcPeer((TOIPFInstanceID*)plugin->fVideoUserdata,in_url);
#endif /*STB_PATCHES_CLEAN_URL*/

#ifdef STB_CONFIG_USE_IPLAYER_PLAY
	/* Ugh: which method call really play, hier only force mp to play */
	/* Don't force play anymore, remove patch later */
	/* MP_PlayPeer((TOIPFInstanceID*)plugin->fVideoUserdata, 1.0); */
#endif 
	gVideoInstanceId = (TOIPFInstanceID*)plugin->fVideoUserdata;
	
	return SLIM_E_OK;
}
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC*/


static NPError 
mpNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], 
		   char *argv[], NPSavedData *pSaved)
{
	slim_int charset, iErr;
	TString s;
	TURLString url;
	TPageOutline* outline;
	TBrowserWindow* bw;
	TPageDepot* depot;
	TMPControlPData *mpcontroldata = slim_nil;
	TBrowserPane *pane = APA_BrowserPane(instance);
	TBrowserWindow *browserwindow = TBrowserPane_BrowserWindow(pane);
	slim_int i = 0;
	TNSPlugin_Instance *plugin_instance = slim_nil;
	TPageEmbed *page_embed;
	TSpecList src_list;
	TListVisit visit;
#ifdef SLIM_CONFIG_USE_MEDIA
	TPageEditor *editor;
	MP_E mp_err = MP_E_OK;
	slim_double value_double;
#endif /* SLIM_CONFIG_USE_MEDIA */
	slim_handle regobj;
	TMPObjectValue* pluginJSData;
	slim_pix outline_pix;	

	SLIM_DP(("mpNPP_New"));

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	outline = TBrowserPane_PageOutline(pane);
	bw = TBrowserPane_BrowserWindow(pane);
	
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);
	
	instance->pdata = NPN_MemAlloc(sizeof(TMPControlPData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}
	
	regobj = slim_handle_zeroalloc(sizeof(TMPObjectValue));
	pluginJSData = slim_handle_lock(regobj);
	pluginJSData->fOipfInstanceID.fBrowserWindow = bw;
	pluginJSData->fOipfInstanceID.fBrowserPane = pane;
	
	pluginJSData->fOipfInstanceID.fBrowserObject = (slim_opaque) regobj;
	pluginJSData->fEditor = slim_nil;
	pluginJSData->fElementPix = slim_pix_nil;
	
    slim_handle_unlock(regobj);
	
	pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
	slim_handle_unlock(regobj);
	
	mpcontroldata = instance->pdata;
	
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);
	
	instance->pdata = NPN_MemAlloc(sizeof(TMPControlPData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}
	
	regobj = slim_handle_zeroalloc(sizeof(TMPObjectValue));
	pluginJSData = slim_handle_lock(regobj);
	pluginJSData->fOipfInstanceID.fBrowserWindow = bw;
	pluginJSData->fOipfInstanceID.fBrowserPane = pane;
	pluginJSData->fOipfInstanceID.fType = InstanceVideoAudioHTML;
	pluginJSData->fOipfInstanceID.fBrowserObject = (slim_opaque) regobj;
	pluginJSData->fEditor = slim_nil;
	pluginJSData->fElementPix = slim_pix_nil;

    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
	
	mpcontroldata = instance->pdata;
	
#ifdef SLIM_CONFIG_USE_MEDIA
	editor = TPageDepot_PageEditor(depot);
	plugin_instance->fIntrinsicWidth = editor->fClass->fDefaultEmbedWidth;
	plugin_instance->fIntrinsicHeight = editor->fClass->fDefaultEmbedHeight;
#endif /* SLIM_CONFIG_USE_MEDIA */
	mpcontroldata->fSourceData = slim_nil;
	mpcontroldata->fAutoPlay = slim_false;
	mpcontroldata->fMuted = slim_false;
	mpcontroldata->pszMIMEType = pluginType;
	mpcontroldata->pMessage = SLIM_T("");
	mpcontroldata->fNPWindow = slim_nil;
	mpcontroldata->fShowControls = slim_false;
	mpcontroldata->fLoop = slim_false;
	if (mpcontroldata->fSourceData != slim_nil) {
		TString_Delete(mpcontroldata->fSourceData);
	}
	mpcontroldata->fPreloadString = slim_nil;

	if (!TSpecList_Initialize(&src_list, sizeof(TString)))
		return slim_false;

	for(; argc > 0; argc--, argn++, argv++) {
		slim_char *sargn = (slim_char *)*argn;
		slim_char *sargv = (slim_char *)*argv;

		if (slim_strcmp_nocase(sargn, SLIM_T("src")) == 0) {
			TSpecList_Append(&src_list, String_NewCS(sargv));
		} else if (slim_strcmp_nocase(sargn, SLIM_T("width")) == 0) {
			mpcontroldata->fWidth = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("height")) == 0) {
			mpcontroldata->fHeight = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("x")) == 0) {
			mpcontroldata->fX = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("y")) == 0) {
			mpcontroldata->fY = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("autoplay")) == 0) {
            mpcontroldata->fAutoPlay = slim_true;
		} else if (slim_strcmp_nocase(sargn, SLIM_T("loop")) == 0){
				mpcontroldata->fLoop= slim_true;
		} else if (slim_strcmp_nocase(sargn, SLIM_T("muted")) == 0) {
		    mpcontroldata->fMuted = slim_true;
		} 
		else if (slim_strcmp_nocase(sargn, SLIM_T("id")) == 0) {
            mpcontroldata->fTagId = sargv;
		}
		else if (slim_strcmp_nocase(sargn, SLIM_T("controls")) == 0) {
            mpcontroldata->fShowControls= slim_true;
		}
		else if (slim_strcmp_nocase(sargn, SLIM_T("preload")) == 0) {
			if (!mpcontroldata->fPreloadString) {
				mpcontroldata->fPreloadString = String_NewCS(sargv); /* FIRST USE */
			}
		}
	}

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&mpcontroldata->stmpMouseDownEventListener, argc, argn, 
									argv, SLIM_T("onmpmousedown"), slim_strlen((slim_char *)"onmpmousedown"));
#endif /* SLIM_CONFIG_DOM */

	iErr = APA_MakePluginURL(instance, &url, &charset);
	if(SLIM_E_OK == iErr) {
		slim_char* tempurl = TURLString_Lock(url);
		if (tempurl != SLIM_T(""))
		{
			SLIM_DP(("NPP_New: url = %s", TURLString_Lock(url)));
			SLIM_D(TURLString_Unlock(url));
			TURLString_Delete(url);
		}
	} else if(SLIM_E_NOTFOUND == iErr) {
		SLIM_DP(("NPP_New: no url"));
	}
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
	
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
    mpcontroldata->fPluginInstanceId = pluginJSData->fOipfInstanceID;
    MP_CreateInstancePeer(browserwindow,  &mpcontroldata->fPluginInstanceId);

    plugin_instance->fOIPFInstanceID = mpcontroldata->fPluginInstanceId;
    plugin_instance->fOIPFInstanceID.fBrowserObject = slim_nil;
    plugin_instance->fOIPFInstanceID.fBrowserWindow = bw;
    plugin_instance->fOIPFInstanceID.fBrowserPane = pane;
#ifdef STB_PATCHES_PLUGIN_INSTANCE_INIT_4JIRA_NDSNF69
	mpcontroldata->fPluginInstanceId.fBrowserWindow = bw;
	mpcontroldata->fPluginInstanceId.fBrowserPane = pane;
#endif /* STB_PATCHES_PLUGIN_INSTANCE_INIT_4JIRA_NDSNF69 */
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
	plugin_instance->fNSPlugin->fVideoUserdata = &mpcontroldata->fPluginInstanceId;
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
#else /*** SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD ***/
    mpcontroldata->fDataOIPFInstanceId = &pluginJSData->fOipfInstanceID;
    MP_CreateInstancePeer(browserwindow,  mpcontroldata->fDataOIPFInstanceId);
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
	plugin_instance->fNSPlugin->fVideoUserdata = (void*)mpcontroldata->fDataOIPFInstanceId;
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
#endif /*** SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD ***/

	

		
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		mpcontroldata->fPluginInstanceId.fMIMEStr=TFixedString_Locate(outline->fMimeType);
#else
		pluginJSData->fOipfInstanceID->fMIMEStr=TFixedString_Locate(outline->fMimeType);
#endif
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/

	

#ifdef SLIM_CONFIG_USE_MEDIA
	if (1)
	{
		if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
				mp_err = MP_SetFullScreenPeer(&mpcontroldata->fPluginInstanceId, slim_false);
#else
				mp_err = MP_SetFullScreenPeer(&pluginJSData->fOipfInstanceID, slim_false);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_SetControlsPeer(&mpcontroldata->fPluginInstanceId, mpcontroldata->fShowControls);
#else
				mp_err = MP_SetControlsPeer(&pluginJSData->fOipfInstanceID, mpcontroldata->fShowControls);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if(mp_err == MP_E_OK) {
			if(mpcontroldata->fPreloadString) {
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_SetPreloadPeer(&mpcontroldata->fPluginInstanceId, TString_Lock(mpcontroldata->fPreloadString)); /* IN USE */
#else
				mp_err = MP_SetPreloadPeer(&pluginJSData->fOipfInstanceID, TString_Lock(mpcontroldata->fPreloadString)); /* IN USE */
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
				TString_Unlock(mpcontroldata->fPreloadString);
				TString_Delete(mpcontroldata->fPreloadString);
				mpcontroldata->fPreloadString = slim_nil;
			}
		}
		if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_SetLoopPeer(&mpcontroldata->fPluginInstanceId, mpcontroldata->fLoop);
#else
				mp_err = MP_SetLoopPeer(&pluginJSData->fOipfInstanceID, mpcontroldata->fLoop);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_SetAutoplayPeer(&mpcontroldata->fPluginInstanceId, mpcontroldata->fAutoPlay);
#else
				mp_err = MP_SetAutoplayPeer(&pluginJSData->fOipfInstanceID, mpcontroldata->fAutoPlay);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_SetMutedPeer(&mpcontroldata->fPluginInstanceId, mpcontroldata->fMuted);
#else
				mp_err = MP_SetMutedPeer(&pluginJSData->fOipfInstanceID, mpcontroldata->fMuted);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		
		/* PK-ABA */
		if (TSpecList_BeginVisit(&src_list, slim_pix_nil, &visit)) {
			s = TSpecList_VisitFirst(&src_list, &visit);
			while (s) {
				slim_char *tmp_str = TString_Lock(s);
#ifdef STB_PATCHES_CLEAN_URL
				slim_char *clean_url=slim_memory_zeroalloc(slim_strlen(tmp_str)+1);
				slim_url_format_unescape_ss(clean_url, tmp_str, slim_strlen(tmp_str));
#endif /* STB_PATCHES_CLEAN_URL*/

				if(mp_err == MP_E_OK)
#ifdef STB_PATCHES_CLEAN_URL
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                        mp_err = MP_SetSrcPeer(&mpcontroldata->fPluginInstanceId, clean_url);
#else
						mp_err = MP_SetSrcPeer(&pluginJSData->fOipfInstanceID, clean_url);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
						slim_memory_free(clean_url);
#else /* STB_PATCHES_CLEAN_URL*/

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                        mp_err = MP_SetSrcPeer(&mpcontroldata->fPluginInstanceId, tmp_str);
#else
						mp_err = MP_SetSrcPeer(&pluginJSData->fOipfInstanceID, tmp_str);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
					
#endif /* STB_PATCHES_CLEAN_URL*/				
				s = TSpecList_VisitNext(&src_list, &visit);
				TURLString_Unlock(s);
			}
			TSpecList_EndVisit(&src_list, &visit);		
		}

		if (mpcontroldata->fAutoPlay) {
			if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_GetPlaybackRatePeer(&mpcontroldata->fPluginInstanceId, &value_double);
#else
				mp_err = MP_GetPlaybackRatePeer(&pluginJSData->fOipfInstanceID, &value_double);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if(mp_err == MP_E_OK)
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
                mp_err = MP_PlayPeer(&mpcontroldata->fPluginInstanceId, value_double);
#else
				mp_err = MP_PlayPeer(&pluginJSData->fOipfInstanceID, value_double);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		}

		
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
			TFixedString_Unlocate(outline->fMimeType);
			if (outline->fMimeType != slim_nil) {
				TFixedString_Delete(outline->fMimeType);
				outline->fMimeType = slim_nil;
			}
			
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/
		
	} else {
		TSpecList_Finalize(&src_list);	
		return NPERR_NO_DATA;
	}

	if (mp_err != MP_E_OK)
	{
		TSpecList_Finalize(&src_list);	
		switch (mp_err) {
		case MP_E_INVALID_VALUE:
			return NPERR_INVALID_PARAM;
			break;
		case MP_E_INVALID_STATE:
			return NPERR_INVALID_PLUGIN_ERROR;
			break;
		default:
			return NPERR_OUT_OF_MEMORY_ERROR;
			break;
		} /* end of switch */
	}
#endif /* !SLIM_CONFIG_USE_MEDIA */
#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
	gVideoInstanceId = mpcontroldata->fDataOIPFInstanceId;
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
	TSpecList_Finalize(&src_list);	
	return NPERR_NO_ERROR;
	/* error_exit: */
}

static NPError 
mpNPP_Destroy(NPP instance, NPSavedData **save)
{
	TMPControlPData *mpcontroldata = slim_nil;
	TBrowserPane *pane = APA_BrowserPane(instance);
	TBrowserWindow *browserwindow = TBrowserPane_BrowserWindow(pane);

	mpcontroldata = instance->pdata;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&mpcontroldata->stmpMouseDownEventListener);
#endif /* SLIM_CONFIG_DOM */

	if(slim_nil != mpcontroldata) {
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		MP_RemoveInstancePeer(browserwindow,  &mpcontroldata->fPluginInstanceId);
#else
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
		SLIM_DP(("mpNPP_Destroy fDataOIPFInstanceId = %x, gVideoInstanceId = %x\n", mpcontroldata->fDataOIPFInstanceId, gVideoInstanceId));
		if ( gVideoInstanceId == mpcontroldata->fDataOIPFInstanceId ) {	
			MP_RemoveInstancePeer(browserwindow,  mpcontroldata->fDataOIPFInstanceId);
			gVideoInstanceId = slim_nil;
		}
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_nil != mpcontroldata->fSourceData){
			TString_Delete(mpcontroldata->fSourceData);
			mpcontroldata->fSourceData = slim_nil;
		}
		NPN_MemFree(mpcontroldata);
		mpcontroldata = slim_nil;
	}

	return NPERR_NO_ERROR;
}

extern slim_bool APA_GetPluginRectByViewPort(NPP instance, TRect *out_rect);
static void 
mpNSPlugin_Progress(NPP instance)
{
	TMPControlPData* mpcontroldata = slim_nil;
	TRect rect, view_r;
	NPWindow *pnpWindow = slim_nil;
	TBrowserPane *pane = slim_nil;
	TBrowserWindow *browserwindow = slim_nil;
	

	if (slim_nil == instance) {
		return ;
	}
	TRect_SetXYWH(&view_r, 0,0,0,0);
	mpcontroldata = instance->pdata;
	mpcontroldata->pMessage = SLIM_T("To deal with some media play");
	pnpWindow = mpcontroldata->fNPWindow;

	if (!pnpWindow || !pnpWindow->window) {
		return;
	}
	
	pane = APA_BrowserPane(instance);
	browserwindow = TBrowserPane_BrowserWindow(pane);
	
	if (!APA_GetPluginRectByViewPort(instance, &view_r)) {
		return;
	}
	if (mpcontroldata->fX	  != mpcontroldata->fPrevX	   || mpcontroldata->fY		 != mpcontroldata->fPrevY
	||  mpcontroldata->fWidth != mpcontroldata->fPrevWidth || mpcontroldata->fHeight != mpcontroldata->fPrevHeight
	||  mpcontroldata->fX	  != view_r.fX	   || mpcontroldata->fY      != view_r.fY
	||  mpcontroldata->fWidth != view_r.fWidth || mpcontroldata->fHeight != view_r.fHeight)
	{
		mpcontroldata->fPrevX	   = mpcontroldata->fX		=view_r.fX;
		mpcontroldata->fPrevY	   = mpcontroldata->fY		=view_r.fY;
		mpcontroldata->fPrevWidth  = mpcontroldata->fWidth	=view_r.fWidth;
		mpcontroldata->fPrevHeight = mpcontroldata->fHeight =view_r.fHeight;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		if(SLIM_E_OK == MP_UpdateScreenRectanglePeer(&mpcontroldata->fPluginInstanceId,
			mpcontroldata->fX, mpcontroldata->fY, mpcontroldata->fWidth, mpcontroldata->fHeight))
#else
		if(SLIM_E_OK == MP_UpdateScreenRectanglePeer(mpcontroldata->fDataOIPFInstanceId,
			mpcontroldata->fX, mpcontroldata->fY, mpcontroldata->fWidth, mpcontroldata->fHeight))
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		{
			/* do something */
		} else {
			/*do else*/
		}
		TRect_SetXYWH(&rect, pnpWindow->x, pnpWindow->y, pnpWindow->width, pnpWindow->height);
		APA_InvalRect(instance, mpcontroldata->fNPWindow->window, &rect);
		APA_UpdateWindow(instance, mpcontroldata->fNPWindow->window);
	}
}

static NPError 
mpNPP_SetWindow(NPP instance, NPWindow *window)
{
	TMPControlPData* mpcontroldata = slim_nil;
	TNSPlugin_Instance *plugin_instance;
#ifdef STB_PATCHES_190b
	slim_bool update_needed = slim_false;
	slim_bool last_change = slim_false;
#endif /* STB_PATCHES_190b */


	plugin_instance = instance->ndata;
	mpcontroldata = instance->pdata;
	mpcontroldata->fNPWindow = window;
	mpcontroldata->pstStream = slim_nil;

	if (mpcontroldata->fX != window->x) {
		mpcontroldata->fX = window->x;
#ifdef STB_PATCHES_190b
		update_needed = slim_true;
#endif /* STB_PATCHES_190b */
	}
	if (mpcontroldata->fY != window->y) {
		mpcontroldata->fY = window->y;
#ifdef STB_PATCHES_190b
		update_needed = slim_true;
#endif /* STB_PATCHES_190b */
	}
	if (mpcontroldata->fWidth != window->width) {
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
		mpcontroldata->fWidth = window->width;
	}
	if (mpcontroldata->fHeight != window->height) {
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
		mpcontroldata->fHeight = window->height;
	}

#ifdef STB_PATCHES_190b
	if (!update_needed){
		if (APA_GetTimer(instance) < PLUGIN_UPDATE_RECT_INTERVAL)
			APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL, mpNSPlugin_Progress);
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
			APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL, mpNSPlugin_Progress);
#ifdef STB_PATCHES_190b
		}
		else{
			APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL+PLUGIN_BIGDELAY_PROGRESS, mpNSPlugin_Progress);
		}
#endif /* STB_PATCHES_190b */
	}
	else
		APA_KillTimer(instance);
#ifdef STB_PATCHES_190a
		} else {
			if ( (pending_start_ts + PLUGIN_SETWINDOW_DELAY_INTERVAL) < slimGetTickCountPeer()) {
				pending = slim_false;
/*printf("[LP_DEBUG]<%d> %s pending RESET pending_start_ts = %d \n", slimGetTickCountPeer(), "avcontrolNPP_SetWindow", pending, pending_start_ts);*/
				if (window->window){
#ifdef STB_PATCHES_190b
					if(last_change){
#endif /* STB_PATCHES_190b */
						APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL, mpNSPlugin_Progress);
#ifdef STB_PATCHES_190b
					}
					else{
						APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL+PLUGIN_BIGDELAY_PROGRESS, mpNSPlugin_Progress);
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
						APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL, mpNSPlugin_Progress);
					}
					else{
						APA_SetTimer(instance, PLUGIN_UPDATE_RECT_INTERVAL+PLUGIN_BIGDELAY_PROGRESS, mpNSPlugin_Progress);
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
mpNPP_NewStream(NPP instance, NPMIMEType type, NPStream *pStream, 
				NPBool bSeekable, uint16 *stype)
{
	TMPControlPData* mpcontroldata = slim_nil;
	if(!instance || !pStream) {
		return NPERR_INVALID_PARAM;
	}

#ifdef SLIM_CONFIG_USE_FIX_1599
	*stype = NP_NORMAL;
	NPN_DestroyStream(instance, pStream, NPRES_USER_BREAK);
#else
	*stype = NP_ASFILE;
#endif
	return NPERR_NO_ERROR;
}

static NPError 
mpNPP_DestroyStream(NPP instance, NPStream *pStream, NPReason reason)
{
	TMPControlPData* mpcontroldata = slim_nil;
	if(!instance || !pStream) {
		return NPERR_INVALID_PARAM;
	}

	mpcontroldata = instance->pdata;
	mpcontroldata->pstStream = slim_nil;
	
	return NPERR_NO_ERROR;
}

static int32 
mpNPP_WriteReady(NPP instance, NPStream *pStream)
{
	return 65536;
}

static int32 
mpNPP_Write(NPP instance, NPStream *pStream, int32 offset, int32 len, void *pBuffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void 
mpNPP_StreamAsFile(NPP instance, NPStream *pStream, const char *fname)
{
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, pStream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	APA_UnlockStream(instance, pStream);
}

static void 
mpNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	TFontStyle font_style;
	TAWSFont font;
#endif
	TAWSEmbedWindow window;
	TMPControlPData* mpcontroldata;
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	slim_char buf[64], *s, *mes;
#endif


	mpcontroldata = instance->pdata;
	window = mpcontroldata->fNPWindow->window;
	

#ifdef STB_PATCH_PAINT_AVAREA_TRANSPARENT /*transparent rectangle*/
	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_TRANSPARENT);
#else
	mes = mpcontroldata->pMessage;

	APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_GREEN);
	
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
	s += slim_format_int(s, in_r->fX);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, in_r->fY);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, in_r->fWidth);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, in_r->fHeight);
	s += slim_format_cs(s, SLIM_T(")"));
	
	APA_DrawText(instance, window, in_dc, font, buf, s - buf, SLIM_CHARSET_UTF_8, 0, 40, 0, 0, SLIM_COLOR_WHITE);
	APA_ForgetFont(instance, font);
#endif /* STB_PATCH_PAINT_AVAREA_TRANSPARENT */
}

#ifdef SLIM_CONFIG_DOM
static slim_int 
mpNSPlugin_DispatchmpMouseDownEvent(NPP instance, slim_int in_x, slim_int in_y)
{
	slim_char buf[11 * 2 + 3 + 3 + 1], *s;
	TMPControlPData* pstData = slim_nil;
	
	if (slim_nil == instance->pdata || slim_nil == instance) {
		return NPERR_INVALID_PARAM;
	}
	
	pstData = instance->pdata;
	s = &buf[0];
	s += slim_format_ss(s, SLIM_T("{x:"), 3);
	s += slim_format_int(s, in_x);
	s += slim_format_ss(s, SLIM_T(",y:"), 3);
	s += slim_format_int(s, in_y);
	s += slim_format_ss(s, SLIM_T("}"), 1);
	
	return APA_DispatchEvent(instance, &pstData->stmpMouseDownEventListener, &buf[0], s - &buf[0]);
}
#endif /* SLIM_CONFIG_DOM */

static int16
mpNPP_HandleEvent(NPP instance, void *event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TMPControlPData *mpcontroldata = slim_nil;
	NPWindow *npwindow;
	TRect out_r = {0,0,0,0};
	//TNSPlugin_Instance *plugin_instance = slim_nil;
	
	mpcontroldata = instance->pdata;
	npwindow = mpcontroldata->fNPWindow;
	//plugin_instance = instance->ndata;
	
	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
#ifndef WIN32
		APA_FillRect(instance, npwindow->window, aws_event->fAWSDC, &aws_event->fRect, SLIM_COLOR_TRANSPARENT);
#else
		TRect_SetXYWH(&out_r, mpcontroldata->fX, mpcontroldata->fY, mpcontroldata->fWidth, mpcontroldata->fHeight);
		mpNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
#endif
		break;
	}
	return slim_true;
}
static slim_int
smpNDCMethod_sampleEval(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result){
	return 0;
}

static slim_int
smpNDCMethod_setSize(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result){
   SLIM_DP(("size"));
   return 0;
}

static slim_int
smpNDCGetter_bar(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	TString str;
	
	SLIM_DP(("simple plugin %s's getter is called. %s/%s", in_info->fPropName, in_obj->fUserData, in_info->fUserData));
	
	str = String_NewCS(SLIM_T("Hello wired."));
	if (!str)
		return SLIM_E_NOMEM;
	out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_value->uString.fString = str;
	return SLIM_E_OK;
}

static slim_int
smpNDCSetter_bar(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	SLIM_DP(("simple plugin %s's setter is called. %s/%s", in_info->fPropName, in_obj->fUserData, in_info->fUserData));
	SLIM_DP(("%s", in_value));
	return SLIM_E_OK;
}

static slim_int
smpNDCGetter_baz(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	SLIM_DP(("simple plugin %s's getter is called", in_info->fPropName));
	
	out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_value->uInt.fInt = slimGetTickCount();
	return SLIM_E_OK;
}

static slim_int
smpNDCSetter_baz(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	SLIM_DP(("simple plugin %s's setter is called", in_info->fPropName));
	SLIM_DP(("%s", in_value));
	return SLIM_E_OK;
}


static slim_int
mpNDCMethod_play(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TString str;
	TStringFormatCookie cookie;
	slim_int i;
	
	SLIM_DP(("simple plugin's %s() is called. %s/%s", in_info->fMethodName, in_obj->fUserData, in_info->fUserData));
	str = String_NewSS(slim_nil, 0);
	if (!str)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(str, &cookie, 0);
	for(i = 0; i < in_argc; i++) {
		if (!TString_FormatCS(str, &cookie, in_argv[i]))
			goto memory_error;
	}
	TString_EndFormat(str, &cookie);
	out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_result->uString.fString = str;
	return SLIM_E_OK;
	
memory_error:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return SLIM_E_NOMEM;
}


static NPError 
mpNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;
	TMPControlPData *mpcontroldata = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;
	TNDCMethodInfo method[4]; /* play, stop, pause, resume */
	TNDCPropInfo prop[2];
#ifdef STB_PATCHES_216a
    slim_pix ndc;
#endif /* STB_PATCHES_216a */

	
    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(method, 0, sizeof(method));
		method[0].fMethodName = SLIM_T("play");
		method[0].fMethodProc = mpNDCMethod_play;
		method[0].fUserData = (slim_opaque)SLIM_T("method play");

		method[1].fMethodName = SLIM_T("pause");
		method[1].fMethodProc = mpNDCMethod_pause;
		method[1].fUserData = (slim_opaque)SLIM_T("method pause");
		method[2].fMethodName = SLIM_T("sampleEval");
		method[2].fMethodProc = smpNDCMethod_sampleEval;
		method[2].fUserData = (slim_opaque)SLIM_T("method sampleEval");
		method[3].fMethodName = SLIM_T("setSize");
		method[3].fMethodProc = smpNDCMethod_setSize;
		method[3].fUserData = (slim_opaque)SLIM_T("method setSize");
		slim_memset(prop, 0, sizeof(prop));
		prop[0].fPropName = SLIM_T("bar");
		prop[0].fGetterProc = smpNDCGetter_bar;
		prop[0].fSetterProc = smpNDCSetter_bar;
		prop[0].fUserData = (slim_opaque)SLIM_T("prop bar");
		prop[1].fPropName = SLIM_T("baz");
		prop[1].fGetterProc = smpNDCGetter_baz;
		prop[1].fSetterProc = smpNDCSetter_baz;
		prop[1].fUserData = (slim_opaque)SLIM_T("prop baz");

		slim_memset(&object, 0, sizeof(object));
		object.fMethods = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps = SLIM_ARRAYSIZE(prop);
		object.fPropList = prop;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
#ifdef STB_PATCHES_216a
		err = APA_RegisterNDCObject(instance, &object, &ndc, 0);
#else
		err = APA_RegisterNDCObject(instance, &object);
#endif
    } else
#endif
		err = NPERR_GENERIC_ERROR;
	
    return err;
}

static NPError
mpNPP_SetValue(NPP instance, NPPVariable variable, void *pValue)
{
	return NPERR_NO_ERROR;
}

/* register class */
static slim_bool 
TNSPlugin_InitializempClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{	
	return (NPERR_NO_ERROR == (mpNPP_Initialize()));
}

static void 
TNSPlugin_FinializempClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	mpNPP_Shutdown();
}

slim_bool 
TNSPlugin_RegistermpClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;
	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializempClass;
	plugin_class.fClassFinProc = TNSPlugin_FinializempClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 1;
	plugin_class.fNPPFuncs.newp = mpNPP_New;
	plugin_class.fNPPFuncs.destroy = mpNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = mpNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = mpNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = mpNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = mpNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = mpNPP_WriteReady;
	plugin_class.fNPPFuncs.write = mpNPP_Write;
	plugin_class.fNPPFuncs.event = mpNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = mpNPP_GetValue;
	plugin_class.fNPPFuncs.setvalue = mpNPP_SetValue;

	plugin_class.fName = String_NewCS(SLIM_T("mp plugin")); /* application/x-media-plugin */
	plugin_class.fDescription = String_NewCS(SLIM_T("An embedded windows media player"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/x-media-plugin"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("mpeg|mpeg|wmv|mpg|mp3|mp4|3gp|3g2|ogg|oga|ogv|ogx|webm"));
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("video file (*.ogg)|video file (*.oga)|video file (*.ogv)|video file (*.ogg)|video file (*.webm)|video file (*.mp4)|video file (*.mpg)|video file (*.3gp)|video file (*.3g2)|windows media player file (*.wmv)"));
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC	
	self->fVideoUserdata = slim_nil;
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
	if(plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if(TNSPlugin_RegisterClass(self, &plugin_class)) {
			return slim_true;
		}
	}
	
	/* Finalize string */
	if(plugin_class.fName) {
		TString_Delete(plugin_class.fName);
	}
	if(plugin_class.fDescription) {
		TString_Delete(plugin_class.fDescription);
	}
	if(plugin_class.fSuffixes) {
		TString_Delete(plugin_class.fSuffixes);
	}
	if(plugin_class.fMIMEType) {
		TString_Delete(plugin_class.fMIMEType);
	}
	if(plugin_class.fFileOpenName) {
		TString_Delete(plugin_class.fFileOpenName);
	}

	return slim_false;
}

static slim_int
mpNDCMethod_pause(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TString str;
	TStringFormatCookie cookie;
	slim_int i;

	TMPControlPData *mpcontroldata = slim_nil;
	NPWindow *npwindow;
	
	mpcontroldata = instance->pdata;
	npwindow = mpcontroldata->fNPWindow;
	
	SLIM_DP(("simple plugin's %s() is called. %s/%s", in_info->fMethodName, in_obj->fUserData, in_info->fUserData));
	str = String_NewSS(slim_nil, 0);
	if (!str)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(str, &cookie, 0);
	for(i = 0; i < in_argc; i++) {
		if (!TString_FormatCS(str, &cookie, in_argv[i]))
			goto memory_error;
	}
	TString_EndFormat(str, &cookie);
	out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_result->uString.fString = str;

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
	MP_PausePeer(&mpcontroldata->fPluginInstanceId);
#else
	MP_PausePeer(mpcontroldata->fDataOIPFInstanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
	return SLIM_E_OK;
	
memory_error:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return SLIM_E_NOMEM;
}

#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
slim_int
MP_GetInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID** out_instanceID) 
{
	TScriptEngineClass *engine_class;
	TMPObjectValue* pluginJSData = slim_nil;
	slim_handle hndl = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TMPObjectValue*) slim_handle_lock(hndl);
	
	if(!pluginJSData) {
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
		if ( gVideoInstanceId == slim_nil ) {
			/* error pluginJSData is destroyed */
			SLIM_DP(("MP_GetInstanceID gVideoInstanceId is null"));
			return SLIM_E_GENERIC;
		}
		*out_instanceID = gVideoInstanceId;
#else /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
		*out_instanceID = slim_nil;
#endif /* ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC */
	}
	else {
		*out_instanceID = &pluginJSData->fOipfInstanceID;
	}
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
