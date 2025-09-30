/*
	slim_dom_avstream.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*#pragma message("warning: Needs to be adapted to new AV Control peers defined in oipfpeer_avcontrol.h, Pieris 0201688")*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/www/npglue.h>
#include <slim/cehtml/cehtml.h>
#include <slim/cehtml/utilplugin.h>

#include "slim_dom_ext_framework.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>



/* A/V Control object for A/V streamed content plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN
enum{
	AVSTREAM_EVENT_ALL = (SLIM_EVENTBASE_USER+0x1000),		/* Of all the follows		*/
		AVSTREAM_EVENT_PLAY,		/* AVStreamPlayPeer		*/
		AVSTREAM_EVENT_STOP,		/* AVStreamStopPeer		*/
		AVSTREAM_EVENT_SEEK,		/* AVStreamSeekPeer		*/
		AVSTREAM_EVENT_GETCURRENTPOSITION,	/* AVStreamGetCurrentPositionPeer	*/
		AVSTREAM_EVENT_CHANGETRACK,	/* AVStreamChangeTrackPeer	*/
		AVSTREAM_EVENT_GETTRACKNUM,	/* AVStreamGetTrackNumPeer	*/
		AVSTREAM_EVENT_GETVOLUME,	/* AVStreamGetVolumePeer		*/
		AVSTREAM_EVENT_SETVOLUME,	/* AVStreamSetVolumePeer		*/
		AVSTREAM_EVENT_SETFULLSCREEN,	/* AVStreamSetFullScreenPeer	*/
		AVSTREAM_EVENT_GETPLAYSTATUS,	/* AVStreamGetPlayStatusPeer	*/
		AVSTREAM_EVENT_PROGRESS,		/* AVStream Progress Event		*/
		AVSTREAM_EVENT_MAX			/* MAX				*/
};
enum{
	AVS_SEEK_SET = 0,		/* form the top of the file		*/
		AVS_SEEK_CUR = 1,		/* form the current position		*/
		AVS_SEEK_END = 2,		/* form the end of the file		*/
		AVS_SEEK_MAX			/* MAX				*/
};

struct TAVStreamControlPData_ {
	NPWindow *fNPWindow;
	TString fSourceData; /* media URL */
	slim_int fX, fPrevX;
	slim_int fY, fPrevY;
	slim_int fZindex;
	slim_int fWidth, fPrevWidth;
	slim_int fHeight, fPrevHeight;
	slim_double fSpeed;
	slim_bool fPersist;
	slim_opaque fMplayer; /* pointer to mplayer */
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
	TOIPFInstanceID fOipfInstanceID;
#ifdef STB_PATCHES_186_1
	slim_bool didDrawAfterResize;
	slim_bool fFullScreen;
#endif
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener fAVStreamMouseDownEventListener;
#endif
};
typedef struct TAVStreamControlPData_ TAVStreamControlPData;

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);

static slim_bool
OIPFAVControl_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {

	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return slim_false;
	}

	return slim_true;

}


static NPError
avstreamNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
avstreamNPP_Shutdown(void)
{
}

/*----------------------------------------------*/
/*  Note:                                       */
/*  Some function can't run in avstreamNPP_New  */
/*  This function like CreateOk Msg             */
/*----------------------------------------------*/
static NPError
avstreamNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TAVStreamControlPData *pdata;
	TURLString url = slim_nil;
	slim_char *id = slim_nil;
	slim_int id_priority = 0;
	slim_int charset, err;
	TNSPlugin_Instance *plugin_instance;

	enum { PRIORITY_NONE = 0, PRIORITY_NAME = 1, PRIORITY_ID = 2 };

	instance->pdata = NPN_MemAlloc(sizeof(TAVStreamControlPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TAVStreamControlPData*)instance->pdata;
	slim_memset(pdata, 0, sizeof(TAVStreamControlPData));
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("AV Control");
	pdata->fNPWindow = slim_nil;
#ifdef STB_PATCHES_186_1
	pdata->fFullScreen = slim_false;
#endif

	TDOMExt_RegisterInstance(instance, OipfInstanceAVControl);

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fAVStreamMouseDownEventListener, argc, argn, argv, SLIM_T("onAVStreammousedown"), 25);
#endif
	for(; argc > 0; argc--, argn++, argv++) {
		slim_char *sargn = (slim_char *)*argn;
		slim_char *sargv = (slim_char *)*argv;

		if (slim_strcmp_nocase(sargn, SLIM_T("src")) == 0) {
			pdata->fSourceData = String_NewCS(sargv);
			if (pdata->fSourceData == slim_nil) {
				goto error_exit;
			}
		} else if (slim_strcmp_nocase(sargn, SLIM_T("width")) == 0) {
			pdata->fWidth = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("height")) == 0) {
			pdata->fHeight = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("x")) == 0) {
			pdata->fX = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("y")) == 0) {
			pdata->fY = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (slim_strcmp_nocase(sargn, SLIM_T("z")) == 0) {
            pdata->fZindex = slim_ss_atoi(sargv, slim_strlen(sargv), slim_nil, slim_nil);
		} else if (id_priority < PRIORITY_ID && slim_strcmp_nocase(sargn, SLIM_T("id")) == 0) {
			id = sargv;
			id_priority = PRIORITY_ID;
		} else if (id_priority < PRIORITY_NAME && slim_strcmp_nocase(sargn, SLIM_T("name")) == 0) {
			id = sargv;
			id_priority = PRIORITY_NAME;
		}
	}

	/*initialize*/
	pdata->fSpeed = 1.0;
	pdata->fPersist = slim_false;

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
	if (SLIM_E_OK != OIPFAVControl_SetFullScreenPeer(slim_nil,&plugin_instance->fOIPFInstanceID,slim_false)) {
		goto error_exit;
	}
	if (pdata->fSourceData != slim_nil) {
		slim_int ret;
		slim_char *s;

		s = TString_Lock(pdata->fSourceData);
		ret = OIPFAVControl_SetSourcePeer(slim_nil,&plugin_instance->fOIPFInstanceID, s);
		TString_Unlock(pdata->fSourceData);
		if (ret != SLIM_E_OK) {
			goto error_exit;
		}
	}

	return NPERR_NO_ERROR;

error_exit:
	if (url) TURLString_Delete(url);
	if (pdata->fSourceData != slim_nil) {
		TString_Delete(pdata->fSourceData);
	}
	TDOMExt_UnregisterInstance(instance);

	NPN_MemFree(instance->pdata);
	instance->pdata = slim_nil;
	return NPERR_OUT_OF_MEMORY_ERROR;
}

static NPError
avstreamNPP_Destroy(NPP instance, NPSavedData** save)
{
	TAVStreamControlPData *p;
#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	TNSPlugin_Instance *plugin_instance;
#endif
	p = instance->pdata;

	if (p->fSourceData != slim_nil) {
		TString_Delete(p->fSourceData);
	}
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fAVStreamMouseDownEventListener);
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR
	plugin_instance = instance->ndata;
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static void
avstreamNSPlugin_Progress(NPP instance)
{
	TAVStreamControlPData *p;
	TRect view_r, plugin_r;
	NPWindow *npwindow;
	TNSPlugin_Instance *plugin_instance;

	p = instance->pdata;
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
#ifdef STB_PATCHES_186_1
	||  p->fWidth != view_r.fWidth || p->fHeight != view_r.fHeight
	|| !p->didDrawAfterResize)
#else
	||  p->fWidth != view_r.fWidth || p->fHeight != view_r.fHeight)
#endif
	{

#ifdef STB_PATCHES_186_1
		p->didDrawAfterResize = slim_true;
#endif
		p->fPrevX	   = p->fX		=view_r.fX;
		p->fPrevY	   = p->fY		=view_r.fY;
		p->fPrevWidth  = p->fWidth	=view_r.fWidth;
		p->fPrevHeight = p->fHeight =view_r.fHeight;
#ifdef STB_PATCHES_186_1
		if ( !p->fFullScreen ) {
#endif
			if(SLIM_E_OK == OIPFAVControl_UpdateScreenRectanglePeer(slim_nil, &plugin_instance->fOIPFInstanceID,
						p->fX, p->fY, p->fWidth, p->fHeight)) {
				/* do something */
			} else {
				/*do else*/
			}
#ifdef STB_PATCHES_186_1
		}
#endif
		TRect_SetXYWH(&plugin_r, 0, 0, npwindow->width, npwindow->height);


		APA_InvalRect(instance, p->fNPWindow->window, &plugin_r);
		APA_UpdateWindow(instance, p->fNPWindow->window);
	}
}

static NPError
avstreamNPP_SetWindow(NPP instance, NPWindow* window)
{
	TAVStreamControlPData *pdata;
	TNSPlugin_Instance *plugin_instance;
	slim_int result = 0;

	plugin_instance = instance->ndata;
	pdata = instance->pdata;
	pdata->fNPWindow = window;
	pdata->fStream = slim_nil;
#ifdef STB_PATCHES_186_1
	if ( !pdata->fFullScreen ) {
#endif
		if (pdata->fX != window->x) {
			pdata->fX = window->x;
		}
		if (pdata->fY != window->y) {
			pdata->fY = window->y;
		}
		if (pdata->fWidth != window->width) {
			pdata->fWidth = window->width;
		}
		if (pdata->fHeight != window->height) {
			pdata->fHeight = window->height;
		}
#ifdef STB_PATCHES_186_1
	} else {
		pdata->fX = 0;
		pdata->fY = 0;
		pdata->fWidth = 1280;
		pdata->fHeight = 720;
	}
	pdata->didDrawAfterResize = slim_false;
#endif

	if (window->window)
		APA_SetTimer(instance, HBBTV_PLUGIN_UPDATE_RECT_INTERVAL, avstreamNSPlugin_Progress);
	else
		APA_KillTimer(instance);

	return NPERR_NO_ERROR;
}

static NPError
avstreamNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TAVStreamControlPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
avstreamNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TAVStreamControlPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
avstreamNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
avstreamNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
avstreamNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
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
avstreamNPP_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r, TRect *r2window)
{
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	TFontStyle font_style;
	TAWSFont font;
#endif
	TAWSEmbedWindow window;
	TAVStreamControlPData *pdata;
#ifndef STB_PATCH_PAINT_AVAREA_TRANSPARENT
	slim_char buf[64], *s, *mes;
#endif

	pdata = instance->pdata;
	window = pdata->fNPWindow->window;

#ifdef STB_PATCH_PAINT_AVAREA_TRANSPARENT /*transparent rectangle*/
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
#endif
}

static int16
avstreamNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TAVStreamControlPData *pdata;
	NPWindow *npwindow;
	TRect out_r = {0,0,0,0};
	TNSPlugin_Instance *plugin_instance = slim_nil;

	pdata = instance->pdata;
	npwindow = pdata->fNPWindow;
	plugin_instance = instance->ndata;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
#ifndef WIN32
		APA_FillRect(instance, pdata->fNPWindow->window, aws_event->fAWSDC, &aws_event->fRect, SLIM_COLOR_TRANSPARENT);
#else
			TRect_SetXYWH(&out_r, pdata->fX, pdata->fY, pdata->fWidth, pdata->fHeight);
			avstreamNPP_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect, &out_r);
#endif
		break;
	}
	return slim_true;
}

static NPError
avstreamNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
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
TNSPlugin_InitializeAVStreamClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = avstreamNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeAVStreamClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	avstreamNPP_Shutdown();
}

#define SLIM_NPP_CEHTML_AVSTREAM_INFO         SLIM_T("CE-HEML A/V Stream Control plugin")
#define SLIM_NPP_CEHTML_AVSTREAM_DESCRIPTION  SLIM_T("plugin description mpeg video/audio | HE-AAC audio | WAVE audio stream")

/* need this without SLIM_T for being able to determine the sizeof at compile time for fMimeTypeLength */
#define SLIM_NPP_CEHTML_AVSTREAM_MIME_MPEG    ("video/mpeg|video/mp4|audio/mp4|audio/wav|audio/x-wave|audio/wave")

#define SLIM_NPP_CEHTML_AVSTREAM_SUFFIXES     SLIM_T("mp3, wave, acc, 3gp, mp4, mpg, mpeg| mp4, avc, m4v| mp4, m4a, aac| wav| wav | wav")
#define SLIM_NPP_CEHTML_AVSTREAM_FILEOPEN     SLIM_T("simple plugin file (*.mp3, *.wave, *.aac, *.3gp, *.mp4, *.mpg, *.mpeg)| MP4 Video (*.mp4)| HE-AAC audio file(*.aac)| wave audio file(*.wav)| wave audio file(*.wav)| wave audio file(*.wav)")

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVStreamClass;
slim_bool
TNSPlugin_RegisterAVStreamClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;
	slim_int i;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeAVStreamClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeAVStreamClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = avstreamNPP_New;
	plugin_class.fNPPFuncs.destroy = avstreamNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = avstreamNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = avstreamNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = avstreamNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = avstreamNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = avstreamNPP_WriteReady;
	plugin_class.fNPPFuncs.write = avstreamNPP_Write;
	plugin_class.fNPPFuncs.event = avstreamNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = avstreamNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_NPP_CEHTML_AVSTREAM_INFO);
	plugin_class.fDescription = String_NewCS(SLIM_NPP_CEHTML_AVSTREAM_DESCRIPTION);

	for(i = 0; i < cDOMExtOIPFAVStreamClass.fMIMETypeList.fNumMimeTypes; ++i) {
		if(i==0) {
			plugin_class.fMIMEType = String_NewCS(cDOMExtOIPFAVStreamClass.fMIMETypeList.fMIMETypes[i]);
			plugin_class.fSuffixes = String_NewCS(cDOMExtOIPFAVStreamClass.fMIMETypeList.fMIMEExtensions[i]);
			plugin_class.fFileOpenName = String_NewCS(cDOMExtOIPFAVStreamClass.fMIMETypeList.fMIMEFileOpen[i]);
		} else {
			TString_AppendCS(plugin_class.fMIMEType,SLIM_T("|"));
			TString_AppendCS(plugin_class.fSuffixes,SLIM_T("|"));
			TString_AppendCS(plugin_class.fFileOpenName,SLIM_T("|"));

			TString_AppendCS(plugin_class.fMIMEType,cDOMExtOIPFAVStreamClass.fMIMETypeList.fMIMETypes[i]);
			TString_AppendCS(plugin_class.fSuffixes,cDOMExtOIPFAVStreamClass.fMIMETypeList.fMIMEExtensions[i]);
			TString_AppendCS(plugin_class.fFileOpenName,cDOMExtOIPFAVStreamClass.fMIMETypeList.fMIMEFileOpen[i]);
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

enum {
	SLIM_CEAAVCONTROLSTREAM_CONST_COMPONENT_TYPE_VIDEO = 0,
	SLIM_CEAAVCONTROLSTREAM_CONST_COMPONENT_TYPE_AUDIO,
	SLIM_CEAAVCONTROLSTREAM_CONST_COMPONENT_TYPE_SUBTITLES,
	SLIM_CEAAVCONTROLSTREAM_DATA,
	SLIM_CEAAVCONTROLSTREAM_PLAYPOSITION,
	SLIM_CEAAVCONTROLSTREAM_PLAYTIME,
	SLIM_CEAAVCONTROLSTREAM_PLAYSTATE,
	SLIM_CEAAVCONTROLSTREAM_ERROR,
	SLIM_CEAAVCONTROLSTREAM_SPEED,
	SLIM_CEAAVCONTROLSTREAM_NRTRACKS,
	SLIM_CEAAVCONTROLSTREAM_CURRENTTRACKINDEX,
	SLIM_CEAAVCONTROLSTREAM_PERSIST,
	SLIM_CEAAVCONTROLSTREAM_WIDTH,
	SLIM_CEAAVCONTROLSTREAM_HEIGHT,
	SLIM_CEAAVCONTROLSTREAM_FULLSCREEN,
	SLIM_CEAAVCONTROLSTREAM_PLAYSPEEDS,
	SLIM_CEAAVCONTROLSTREAM_ONPLAYSTATECHANGE,
	SLIM_CEAAVCONTROLSTREAM_ONFULLSCREENCHANGE,
	SLIM_CEAAVCONTROLSTREAM_ONFOCUS,
	SLIM_CEAAVCONTROLSTREAM_ONBLUR,
	SLIM_CEAAVCONTROLSTREAM_ONPLAYSPEEDCHANGE,
	SLIM_CEAAVCONTROLSTREAM_ONPLAYPOSITIONCHANGE
};

static void
OIPFAVStreamPrototype_play(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TDOMValue v, cv;
	TAVStreamControlPData *pdata = slim_nil;
	slim_char *pfdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_double speed = 0;
	TOIPFInstanceID instanceID;
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
	TDOMValue_ToNumber(&v, TScriptEngine_GetContext(in_engine), &cv);
	if (!TDOMValue_IsNumber(&cv)) {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	speed = TDOMValue_ToDouble(&cv);

	/*Get oth argument:Number speed*/

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;
	if (!pdata->fSourceData) goto error_exit;
	/*command to play Media player.*/
	pfdata = TString_Lock(pdata->fSourceData);
	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);
	result = OIPFAVControl_PlayPeer(slim_nil, &instanceID, speed);
	switch(result){
	case SLIM_E_OK:
		pdata->fSpeed = speed;
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_IOSLEEP:
		pdata->fSpeed = speed;
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		pdata->fSpeed = 1.0;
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
	TString_Unlock(pdata->fSourceData);

	return;
error_exit:
	if(pfdata) TString_Unlock(pdata->fSourceData);
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	slim_int success;
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	TOIPFInstanceID instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);
	success = OIPFAVControl_StopPeer(slim_nil, &instanceID);
	TScriptEngine_SetReturn_boolean(in_engine, success == SLIM_E_OK);

	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TDOMValue v;
	TAVStreamControlPData *pdata = slim_nil;
	slim_char *pfdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int pos = 0;
	TOIPFInstanceID  instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);
	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:Number pos*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	pos = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));

	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_SeekPeer(slim_nil, &instanceID, pos);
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
	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TDOMValue v;
	TAVStreamControlPData *pdata = slim_nil;
	slim_char *pfdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int volume = 0;
	TOIPFInstanceID instanceID;


	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:Number pos*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	volume = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));
	if (volume < 0) volume = 0;
	if (volume > 100) volume = 100;

	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_SetVolumePeer(slim_nil,&instanceID, volume);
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
	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_next(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int cur_track = 0;
	slim_int total_track = 0;
	TOIPFInstanceID instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);
	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil, &instanceID, &cur_track, &total_track);
	if (result == SLIM_E_OK) {
		/*Ugh!?*/
		result = OIPFAVControl_ChangeTrackPeer(slim_nil, &instanceID, cur_track + 1);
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

	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_previous(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int cur_track = 0;
	slim_int total_track = 0;
	TOIPFInstanceID instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);
	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil, &instanceID, &cur_track, &total_track);
	if (result == SLIM_E_OK) {
		/*Ugh!?*/
		result = OIPFAVControl_ChangeTrackPeer(slim_nil, &instanceID, cur_track - 1);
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

	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}


static void
OIPFAVStreamPrototype_getSinkProtocolInfo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int paramcount;
	slim_pix plugin_instance_pix;
	NPP instance;
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int size = 0;
	slim_char *tmp_str = slim_nil;
	TDOMString tmp_dom_str;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVStream_GetSinkPInfoSizePeer(slim_nil, &instanceID, &size);
	if (SLIM_E_OK != result) {
		goto error_exit;
	}

	tmp_str = (slim_char *)slim_memory_zeroalloc((size + 1));
	if (!tmp_str) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/*--- Get SinkPInfo --------*/
	result = OIPFAVStream_GetSinkPInfoPeer(slim_nil, &instanceID, tmp_str);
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

static void
OIPFAVStreamPrototype_getTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int paramcount;
	slim_pix plugin_instance_pix;
	NPP instance;
	TDOMValue v;
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int size;
	TDOMString arg_svl_dom_str;
	slim_char *tmp_str = slim_nil, *tmp_str2;
	TDOMString tmp_dom_str;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:String stateVariableList*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_IsDOMString(&v)){
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	arg_svl_dom_str = TDOMValue_GetDOMString(&v);
	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVStream_GetTStateVarSizePeer(slim_nil, &instanceID, &size);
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
	result = OIPFAVStream_GetTStateVarPeer(slim_nil, &instanceID, tmp_str2, slim_strlen(tmp_str2), tmp_str);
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

static void
OIPFAVStreamPrototype_setTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int paramcount;
	slim_pix plugin_instance_pix;
	TDOMValue v;
	NPP instance;
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_int size;
	TDOMString arg_svvp_dom_str;
	slim_char *tmp_str = slim_nil, *tmp_str2;
	TDOMString tmp_dom_str;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);
	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:String stateVariableValuePairs*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_IsDOMString(&v)){
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	arg_svvp_dom_str = TDOMValue_GetDOMString(&v);

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	result = OIPFAVStream_GetTStateVarSizePeer(slim_nil, &instanceID, &size);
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
	result = OIPFAVStream_SetTStateVarPeer(slim_nil, &instanceID, tmp_str2, slim_strlen(tmp_str2), tmp_str);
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

static void
OIPFAVStreamPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TDOMValue v;
	TAVStreamControlPData *pdata = slim_nil;
	slim_char *pfdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	slim_bool fullscreen = slim_false;
	TDOMString dom_str;
	slim_char *value;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	/*Get oth argument:Number fullscreen*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(&v);
	if (!dom_str) {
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
		return;
	}

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	/*command to play Media player.*/
	/*--- Full Screen --------*/
	result = OIPFAVControl_SetFullScreenPeer(slim_nil, &instanceID, fullscreen);
	switch(result){
	case SLIM_E_OK:
#ifdef STB_PATCHES_186_1
		pdata->fFullScreen = fullscreen;
#endif
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_IOSLEEP:
#ifdef STB_PATCHES_186_1
		pdata->fFullScreen = fullscreen;
#endif
		/*Ugh!?*/
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_WOULDBLOCK:
#ifdef STB_PATCHES_186_1
		pdata->fFullScreen = fullscreen;
#endif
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


#ifdef STB_PATCHES_186_1
	{
		TNSPluginInfo info;
		TNSPlugin *plugin;
		slim_int err;
		slim_pix plugin_instance_pix;

		err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
		if (err == SLIM_E_OK)
		{
			if (plugin == slim_nil)
			{
				/*			TScriptEngine_SetReferenceError(in_engine);*/
				TScriptEngine_WouldBlock(in_engine);
				goto error_exit;
			}
			TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);
			if (info.fInstance == slim_nil)
			{
				TScriptEngine_WouldBlock(in_engine);
				goto error_exit;
			}
			if (info.fNPP->pdata == slim_nil)
			{
				TScriptEngine_WouldBlock(in_engine);
				goto error_exit;
			}
			if (fullscreen) {
				APA_SetStyleSize(info.fNPP, APA_STYLE_PX, 1280, APA_STYLE_PX, 720 );
			}
			else
			{
				APA_SetStyleSize(info.fNPP, APA_STYLE_PX, 100, APA_STYLE_PX, 100 );
			}
			TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
		}
	}
#endif
	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_focus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	/*NPP instance;*/
	TAVStreamControlPData *pdata = slim_nil;
	slim_char *pfdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID);

	/*Check a number of arguments.*/
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0) {
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
/*Not implemented !*/
/*
	SLIM_DP(("OIPFAVStreamPrototype_play plug-in instance : %p", instance));
*/
	/*error pdata is destoried*/
	if(!pdata) goto error_exit;
#if 0
/*Not implemented !*/
	if (CEHTMLUtil_PluginSetFocus((slim_opaque)instance)) {
		/*Ugh!callback onFocus*/
	}
#endif
	TScriptEngine_SetReturn_void(in_engine);
	return;
error_exit:
	TScriptEngine_SetReturn_void(in_engine);
}

#ifdef SLIM_CONFIG_USE_HBBTV_AV_EXT_MEDIA_PLAYBACK

static void
OIPFAVStreamPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TAVStreamControlPData *pData = slim_nil;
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

	if (!OIPFAVControl_GetOIPFInstanceID(in_engine, in_obj, &(pData->fOipfInstanceID))) {
		return;
	}
	instanceId = pData->fOipfInstanceID;

	avcomponentslength= OIPFAVControl_GetNumAVComponentsPeer(slim_nil, &instanceId, component_type);
    property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		slim_int propertygetstatus = SLIM_E_GENERIC;
		OIPFAVControl_GetAVComponentIDByIndexPeer(slim_nil, &instanceId,component_type, i, (OIPFString*)&idstr);
		strProperty = TString_Lock(idstr);
		TString_Unlock(idstr);
		propertygetstatus = OIPFAVControl_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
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
	/* Hbbtv_freeAVObjectAVComponentsPeer(avcomponents, avcomponentslength); */

	TJSValue_SetLength(&v, count, TJSThread_Context(in_engine));
	TJSObject_InvokePut(in_engine, arr, engine_class->fFS_length, &v);
	TScriptEngine_SetReturn_obj(in_engine, arr);
}

static void
OIPFAVStreamPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TAVStreamControlPData *pData = slim_nil;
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

	if (!OIPFAVControl_GetOIPFInstanceID(in_engine, in_obj, &(pData->fOipfInstanceID))) {
		return;
	}
	instanceId = pData->fOipfInstanceID;

	avcomponentslength= OIPFAVControl_GetNumActiveAVComponentsPeer(slim_nil, &instanceId, component_type);

	for(i = 0; i < avcomponentslength; i++) {
		/* new av component object */
		TString idstr = slim_nil;
		OIPFAVControl_GetActiveAVComponentIDByIndexPeer(slim_nil, &instanceId, component_type, i, (OIPFString*)&idstr);
		obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_AVCOMPONENT_SEQID, slim_nil, in_obj, (slim_opaque)idstr, SLIM_DOMEXT_CREATIONREASON_NONE);
		if (!obj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		TJSValue_SetObj(&v, engine_class, obj);
		TJSObject_InvokePutIndex(in_engine, arr, i, &v);
	}

	TJSValue_SetLength(&v, avcomponentslength, TJSThread_Context(in_engine));
	TJSObject_InvokePut(in_engine, arr, engine_class->fFS_length, &v);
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
 	tmp_dom_str = TDOMValue_GetDOMString(&property);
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
 	tmp_dom_str = TDOMValue_GetDOMString(&property);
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

static void
OIPFAVStreamPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TAVStreamControlPData *pData = slim_nil;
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

	if (!OIPFAVControl_GetOIPFInstanceID(in_engine, in_obj, &(pData->fOipfInstanceID))) {
		return;
	}
	instanceId = pData->fOipfInstanceID;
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
		if (SLIM_E_GENERIC == OIPFAVControl_SelectComponentPeer(slim_nil, &instanceId, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			return;
		}
	}
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFAVStreamPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;
	TOIPFInstanceID instanceId;
	TAVStreamControlPData *pData = slim_nil;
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

	if (!OIPFAVControl_GetOIPFInstanceID(in_engine, in_obj, &(pData->fOipfInstanceID))) {
		return;
	}
	instanceId = pData->fOipfInstanceID;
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
		if (SLIM_E_GENERIC == OIPFAVControl_UnselectComponentPeer(slim_nil, &instanceId, id))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_DATA_ALLOWED_ERR);
			return;
		}
	}
	TScriptEngine_SetReturn_void(in_engine);
}
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
static slim_int
OIPFAVStream_setTypeForID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID *in_instance, slim_char *in_sourceid, slim_int in_len)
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

	TDOMValue_SetDOMString(&type, dom_str);
	ret = TJSObject_InvokePutSS(in_engine, in_obj, SLIM_T("type"), 4, &type);
	TDOMString_Delete(TDOMValue_GetDOMString(&type));

	return ret;
}

static void
OIPFAVStreamPrototype_setSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMString dom_str;
	slim_int err;
	slim_bool ret;
	TAVStreamControlPData *pdata = slim_nil;

	ret = slim_false;
	dom_str = slim_nil;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	/*error pdata is destoried*/
	if (!pdata) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
	if(!TDOMValue_IsDOMString(&v)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	} else {
		slim_char *id;

		dom_str = TDOMValue_ToDOMString(&v);
		if (slim_nil == dom_str) {
			err = SLIM_E_NOMEM;
			goto error_exit;
		}

		if (!TJSObject_InvokePutSS(in_engine, in_obj, SLIM_T("data"), 4, &v))
			goto error_exit;

		id = TDOMString_Lock(dom_str);
		if (!OIPFAVStream_setTypeForID(in_engine, in_obj, &pdata->fOipfInstanceID, id, slim_strlen(id))){
			TDOMString_Unlock(dom_str);
			goto error_exit;
		}
		/* TODO: needs to be checked against new peers */

		if( SLIM_E_OK == OIPFAVControl_SetSourcePeer(slim_nil, &pdata->fOipfInstanceID, TDOMString_Lock(dom_str)) )
			ret = slim_true;
		else
			ret = slim_false;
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
#endif
static slim_bool
OIPFAVStream_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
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
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_OBJCLASS_DOM_EXT_OIPF_AV_STREAM_CONTROL]);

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
OIPFAVStreamObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
}

static slim_bool
OIPFAVStreamPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(self, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return slim_true;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(self,in_obj,&instanceID);

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	switch(in_tokenID)
	{
	case SLIM_CEAAVCONTROLSTREAM_DATA:
		{
			if( slim_nil == pdata->fSourceData ){
				TDOMValue_SetUndefined(out_v);
			}
			else {
				TDOMString str = DOMString_NewTS((TString)pdata->fSourceData);
				if (!str) {
					result = SLIM_E_NOMEM;
					goto error_exit;
				}
				TDOMValue_SetDOMString(out_v, str);
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYPOSITION:
		{
			slim_int cur_pos = 0;
			slim_int total_time = 0;
			/*--- get position info for extend peer --------*/
			result = OIPFAVControl_GetPositionAndDurationPeer(slim_nil, &instanceID, &cur_pos, &total_time);

			/*--- the play position in milliseconds of the media referenced --------*/
			if (result == SLIM_E_OK) {
				TDOMValue_SetInt(out_v, cur_pos);
			} else {
				goto error_exit;
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYTIME:
		{
			slim_int cur_pos = 0;
			slim_int total_time = 0;
			/*--- get total time info for extend peer --------*/
			result = OIPFAVControl_GetPositionAndDurationPeer(slim_nil, &instanceID, &cur_pos, &total_time);

			/*--- the total duration in milliseconds of the media referenced --------*/
			if (result == SLIM_E_OK) {
				TDOMValue_SetInt(out_v, total_time);
			} else {
				result = SLIM_E_NOTSUPPORTED;
				goto error_exit;
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYSTATE:
		{
			slim_int state_code = 0;
			slim_int error_code = 0;

			/*--- get detail error for extend peer --------*/
			state_code = OIPFAVControl_GetPlayStatePeer(slim_nil, &instanceID);
			TDOMValue_SetInt(out_v, state_code);
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_ERROR:
		{
			OIPFAVControlErrorEnum err = OIPF_AVCONTROL_ERROR_AVFORMATNOTSUPPORTED;
			err = OIPFAVControl_GetErrorPeer(slim_nil, &instanceID);
 			TDOMValue_SetInt(out_v, (slim_int)err);
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_SPEED:
		{
			slim_double speed = OIPFAVControl_GetCurrentSpeedPeer(slim_nil, &instanceID);
			TDOMValue_SetDouble(out_v, speed);
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_NRTRACKS:
		{
			slim_int cur_track = 0;
			slim_int total_track = 0;
			/*--- Get the current trackNumInfo from extend peer --------*/
			result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil, &instanceID, &cur_track, &total_track);

			if (SLIM_E_OK == result) {
				TDOMValue_SetInt(out_v, total_track);
			} else {
				goto error_exit;
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_CURRENTTRACKINDEX:
		{
			slim_int cur_track = 0;
			slim_int total_track = 0;
			/*--- Get the current trackNumInfo from extend peer --------*/
			result = OIPFAVControl_GetTrackPropertiesPeer(slim_nil,&instanceID, &cur_track, &total_track);

			if (SLIM_E_OK == result) {
				TDOMValue_SetInt(out_v, cur_track);
			} else {
				goto error_exit;
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PERSIST:
		TDOMValue_SetBool(out_v, pdata->fPersist);
		break;
	case SLIM_CEAAVCONTROLSTREAM_WIDTH:
		break;
	case SLIM_CEAAVCONTROLSTREAM_HEIGHT:
		break;
	case SLIM_CEAAVCONTROLSTREAM_FULLSCREEN:
		{
 			slim_bool result = OIPFAVControl_GetFullScreenPeer(slim_nil, &instanceID);
 			TDOMValue_SetBool(out_v, result);
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYSPEEDS:
		{
			TDOMValue v;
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
			arr = JSArrayObject_New(self, contextobj, JS_OBJ_PERMANENT);

			count = OIPFAVControl_GetNumPlaybackSpeedsPeer(slim_nil, &instanceID);
			for(i = 0; i < count; i++) {
				speed =  OIPFAVControl_GetPlaybackSpeedForIndexPeer(slim_nil, &instanceID, i);
 				TJSValue_SetDouble(&v,speed);
 				TJSObject_InvokePutIndex(self, arr, i, &v);
			}
			TJSValue_SetLength(&v, count, TJSThread_Context(self));
			TJSObject_InvokePut(self, arr, engine_class->fFS_length, &v);
			TDOMValue_SetObj(out_v, engine_class, arr);
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONPLAYSTATECHANGE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONFULLSCREENCHANGE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONFOCUS:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONBLUR:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONPLAYSPEEDCHANGE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONPLAYPOSITIONCHANGE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
error_exit:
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

static slim_bool
OIPFAVStreamPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	TAVStreamControlPData *pdata = slim_nil;
	slim_int err;
	slim_int result = 0;
	TOIPFInstanceID	instanceID;

	err = TDOMExt_GetPluginDataFromDomObj(self, in_obj, (slim_opaque*)&pdata);
	if (err == SLIM_E_WOULDBLOCK) {
		return slim_true;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	TDOMExt_GetOIPFInstanceID(self,in_obj,&instanceID);

	/*error pdata is destoried*/
	if(!pdata) goto error_exit;

	switch(in_tokenID)
	{
	case SLIM_CEAAVCONTROLSTREAM_DATA:
		{
			TDOMString dom_str;
			TString str;
			slim_char *tmp;
			if(!TDOMValue_IsDOMString(in_v)){
				result = SLIM_E_GENERIC;
				goto error_exit;
			}
			dom_str = TDOMValue_GetDOMString(in_v);
			tmp = TDOMString_Lock(dom_str);
			str = String_NewCS(tmp);
			if (!str) {
				result = SLIM_E_NOMEM;
				TDOMString_Unlock(dom_str);
				goto error_exit;
			}
			if (pdata->fSourceData) TString_Delete(pdata->fSourceData);
			pdata->fSourceData = str;
			OIPFAVControl_StopPeer(slim_nil, &instanceID);
			result = OIPFAVControl_SetSourcePeer(slim_nil, &instanceID, tmp);
			TDOMString_Unlock(dom_str);
			if (result == SLIM_E_GENERIC) {
				goto error_exit;
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYPOSITION:
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYTIME:
		break;
	case SLIM_CEAAVCONTROLSTREAM_PLAYSTATE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ERROR:
		break;
	case SLIM_CEAAVCONTROLSTREAM_SPEED:
		break;
	case SLIM_CEAAVCONTROLSTREAM_NRTRACKS:
		break;
	case SLIM_CEAAVCONTROLSTREAM_CURRENTTRACKINDEX:
		{
			slim_int track = TDOMValue_ToInt32(in_v, TScriptEngine_GetContext(self));

			result = OIPFAVControl_ChangeTrackPeer(slim_nil, &instanceID, track);
			if (SLIM_E_OK != result) {
				goto error_exit;
			}
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_PERSIST:
		{
			TDOMString dom_str;
			slim_bool persist;
			slim_char *value;
			dom_str = TDOMValue_ToDOMString(in_v);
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
			OIPFAVControl_SetPersistAfterDiscardInstancePeer(slim_nil,&instanceID, persist);
			pdata->fPersist = persist;
		}
		break;
	case SLIM_CEAAVCONTROLSTREAM_WIDTH:
		{
			slim_int w = 0;
			TRect out_r = {0,0,0,0};
			TNSPlugin_Instance* plugin_instance = (TNSPlugin_Instance*)instanceID.fBrowserObject;
			NPP instance = plugin_instance->fNPInstance;
			if(!TDOMValue_IsInt(in_v)){
				result = SLIM_E_GENERIC;
				goto error_exit;
			}
			w = TDOMValue_GetInt(in_v);
			APA_GetPluginRectByViewPort(instance, &out_r);
			if (SLIM_E_GENERIC == OIPFAVControl_UpdateScreenRectanglePeer(slim_nil,&instanceID,out_r.fX, out_r.fY, w,out_r.fHeight))
				goto error_exit;
		}

		break;
	case SLIM_CEAAVCONTROLSTREAM_HEIGHT:
		break;
	case SLIM_CEAAVCONTROLSTREAM_FULLSCREEN:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONPLAYSTATECHANGE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONFULLSCREENCHANGE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONFOCUS:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONBLUR:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONPLAYSPEEDCHANGE:
		break;
	case SLIM_CEAAVCONTROLSTREAM_ONPLAYPOSITIONCHANGE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
error_exit:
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
DOMBind_OIPFAVStreamClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFAVStreamAttributes[] = {
#ifdef SLIM_CONFIG_USE_HBBTV_AV_EXT_MEDIA_PLAYBACK
	{ SLIM_CEAAVCONTROLSTREAM_CONST_COMPONENT_TYPE_VIDEO, SLIM_T("COMPONENT_TYPE_VIDEO"), 20,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)0},
	{ SLIM_CEAAVCONTROLSTREAM_CONST_COMPONENT_TYPE_AUDIO, SLIM_T("COMPONENT_TYPE_AUDIO"), 20,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)1},
	{ SLIM_CEAAVCONTROLSTREAM_CONST_COMPONENT_TYPE_SUBTITLES, SLIM_T("COMPONENT_TYPE_SUBTITLE"), 23,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)2},
#endif
	{ SLIM_CEAAVCONTROLSTREAM_DATA, SLIM_T("data"), 4,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0},

	{ SLIM_CEAAVCONTROLSTREAM_PLAYPOSITION, SLIM_T("playPosition"), 12,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_PLAYTIME, SLIM_T("playTime"), 8,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_PLAYSTATE, SLIM_T("playState"), 9,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_ERROR, SLIM_T("error"), 5,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_SPEED, SLIM_T("speed"), 5,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_DOUBLE, 0},

	{ SLIM_CEAAVCONTROLSTREAM_NRTRACKS, SLIM_T("nrTracks"), 8,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_CURRENTTRACKINDEX, SLIM_T("currentTrackIndex"), 17,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_PERSIST, SLIM_T("persist"), 7,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_BOOL, 0},

	{ SLIM_CEAAVCONTROLSTREAM_WIDTH, SLIM_T("width"), 5,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_HEIGHT, SLIM_T("height"), 6,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_FULLSCREEN, SLIM_T("fullScreen"), 10,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_BOOL, 0},

	{ SLIM_CEAAVCONTROLSTREAM_PLAYSPEEDS, SLIM_T("playSpeeds"), 10,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0},

	{ SLIM_CEAAVCONTROLSTREAM_ONPLAYSTATECHANGE, SLIM_T("onPlayStateChange"), 17,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_FUNCTION, 0},

	{ SLIM_CEAAVCONTROLSTREAM_ONFULLSCREENCHANGE, SLIM_T("onFullScreenChange"), 18,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_FUNCTION, 0},

	{ SLIM_CEAAVCONTROLSTREAM_ONFOCUS, SLIM_T("onfocus"), 7,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_FUNCTION, 0},

	{ SLIM_CEAAVCONTROLSTREAM_ONBLUR, SLIM_T("onblur"), 6,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_FUNCTION, 0}
#ifdef SLIM_CONFIG_USE_HBBTV_AV_EXT_MEDIA_PLAYBACK
	,
	{ SLIM_CEAAVCONTROLSTREAM_ONPLAYSPEEDCHANGE, SLIM_T("onPlaySpeedChanged"), 18,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_FUNCTION, 0},

	{ SLIM_CEAAVCONTROLSTREAM_ONPLAYPOSITIONCHANGE, SLIM_T("onPlayPositionChanged"), 21,
	SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_FUNCTION, 0}
#endif
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFAVStreamMethods[] = {
	{ SLIM_T("play"),
	4,
	OIPFAVStreamPrototype_play,
	1},
	{ SLIM_T("stop"),
	4,
	OIPFAVStreamPrototype_stop,
	0},
	{ SLIM_T("seek"),
	4,
	OIPFAVStreamPrototype_seek,
	1},
	{ SLIM_T("setVolume"),
	9,
	OIPFAVStreamPrototype_setVolume,
	1},
	{ SLIM_T("next"),
	4,
	OIPFAVStreamPrototype_next,
	0},
	{ SLIM_T("previous"),
	8,
	OIPFAVStreamPrototype_previous,
	0},
	{ SLIM_T("getSinkProtocolInfo"),
	19,
	OIPFAVStreamPrototype_getSinkProtocolInfo,
	0},
	{ SLIM_T("getTransportStateVariables"),
	26,
	OIPFAVStreamPrototype_getTransportStateVariables,
	1},
	{ SLIM_T("setTransportStateVariables"),
	26,
	OIPFAVStreamPrototype_setTransportStateVariables,
	1},
	{ SLIM_T("setFullScreen"),
	13,
	OIPFAVStreamPrototype_setFullScreen,
	1},
	{ SLIM_T("focus"),
	5,
	OIPFAVStreamPrototype_focus,
	0}
#ifdef SLIM_CONFIG_USE_HBBTV_AV_EXT_MEDIA_PLAYBACK
	,
	{ SLIM_T("getComponents"),
	13,
	OIPFAVStreamPrototype_getComponents,
	1},
	{ SLIM_T("getCurrentActiveComponents"),
	26,
	OIPFAVStreamPrototype_getCurrentActiveComponents,
	1},
	{ SLIM_T("selectComponent"),
	15,
	OIPFAVStreamPrototype_selectComponent,
	1},
	{ SLIM_T("unselectComponent"),
	17,
	OIPFAVStreamPrototype_unselectComponent,
	1}
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
	,
	{ SLIM_T("setSource"),
	9,
	OIPFAVStreamPrototype_setSource,
	1}
#endif
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVStreamClass =
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_AV_STREAM_CONTROL, /* fClassID */
	SLIM_T("AVControl0"), /* fClassName */
	10, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("video/mpeg"), SLIM_T("video/mp4"), SLIM_T("video/mpeg4"), SLIM_T("video/x-ms-wmv"), SLIM_T("audio/mp4"), SLIM_T("audio/mpeg"), SLIM_T("audio/wav"), SLIM_T("audio/x-wave"), SLIM_T("audio/wave") },
		{ SLIM_T("mp3, wave, acc, 3gp, mp4, mpg, mpeg"), SLIM_T("mp4, avc, m4v"),SLIM_T("mp4, m4a, m4v"),SLIM_T("wmv"), SLIM_T("mp4, m4a, aac"), SLIM_T("mp3, mpg, mp2"), SLIM_T("wav"), SLIM_T("wav"), SLIM_T("wav") },
		{ SLIM_T("simple plugin file (*.mp3, *.wave, *.aac, *.3gp, *.mp4, *.mpg, *.mpeg)"),
		  SLIM_T("MP4 Video (*.mp4)"),
		  SLIM_T("MP4 Video (*.mp4)"),
		  SLIM_T("WMV Video (*.wmv)"),
		  SLIM_T("HE-AAC audio file(*.aac)"),
		  SLIM_T("mpeg audio file"),
		  SLIM_T("wave audio file(*.wav)"),
		  SLIM_T("wave audio file(*.wav)"),
		  SLIM_T("wave audio file(*.wav)")
		},
		6
	}, /* fMIMETypeList */
	TNSPlugin_RegisterAVStreamClass, /* fPluginRegistrar */
	DOMBind_OIPFAVStreamClass_Init, /* fInitializer */
	cDOMExtOIPFAVStreamMethods, /* fMethods */
	sizeof(cDOMExtOIPFAVStreamMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFAVStreamAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFAVStreamAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFAVStreamPrototype_Get, /* fAttributesGetter */
	OIPFAVStreamPrototype_Set, /* fAttributesSetter */
	OIPFAVStream_New, /* fConstructor *//*Ugh!? necessary?*/
	OIPFAVStreamObj_Finalize, /* fDestructor *//*Ugh!? necessary?*/
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /*SLIM_CONFIG_USE_HBBTV*/
