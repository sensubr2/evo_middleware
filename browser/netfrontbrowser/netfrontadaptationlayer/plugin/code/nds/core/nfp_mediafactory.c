/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - Audio Clip Factory
*  File Name           :  nfp_mediafactory.c
*  Author              :  vinodm
*
*  Description         :
*
******************************************************************************
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"

#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "apiofs.h"

#include "api_ieng.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "cfg.h"
#include "memcfg.h"
#include "appbase.h"

#include "nfengine.h"
#include "netappdef.h"
#include "nfcfg.h"
#include "nfmem.h"
#include "netfunctdec.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "nfplugin.h"
#include "nffile.h"

#include "netfrontdebug.h"
#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif
#define MEDIA_FACTORY_PLUGIN_VERSION  (0)
#define AUDIO_CLIP_MAX_URL_SIZE       (300)
#define MIN_ARG_LIST_FOR_AUDIO_CLIP   (1)
#define MEDIA_CLIP_STATE              ("onMediaClipState")





#ifdef NDS_SLIM_CONFIG_LOOM
static SII_ROM jsbFNativeFunctionProc f_proc_array[] = {
    jsbFBindObject_DOMMethodCommon_PrepareFrameData,
    DOMUtil_ToStringProgressive0,
    DOMUtil_ToStringProgressive1,
    DOMUtil_ToStringProgressive2,
    jsbFBindObject_DOMMethodCommon_Call,
};
#endif



typedef enum _MEDIA_FACTORY_METH
{
	MEDIA_FACTORY_METH_GET_AUDIO_CLIP_OBJ,
	MEDIA_FACTORY_METH_REG_HANDLER,
	MEDIA_FACTORY_METH_ENABLE_EVENT_POST,
	MEDIA_FACTORY_METH_GET_AUDIO_OBJ_FROM_LIST,
	MEDIA_FACTORY_METH_MAX
}MEDIA_FACTORY_METH;


typedef enum _AUDIO_CLIP_METH
{
	AUDIO_CLIP_METH_CLOSE,
	AUDIO_CLIP_METH_PLAY,
	AUDIO_CLIP_METH_STOP,
	AUDIO_CLIP_METH_MAX
}AUDIO_CLIP_METH;


typedef enum _AUDIO_CLIP_PROP
{
	AUDIO_CLIP_PROP_STATE,
	AUDIO_CLIP_PROP_TYPE,
	AUDIO_CLIP_PROP_MAX
}AUDIO_CLIP_PROP;



typedef enum _MEDIA_STATE
{
    MEDIA_STATE_DATA_AQCUISITION_FAILED = -3,
    MEDIA_STATE_INVALID_REFERENCE = -2,
    MEDIA_STATE_ERROR = -1,
	MEDIA_STATE_OK = 0,
	MEDIA_STATE_DATA_ACQUIRING = 1,
	MEDIA_STATE_DATA_ACQUIRED =2
}MEDIA_STATE;

typedef enum _MEDIA_TYPE
{
	MEDIA_AUDIO = 0
}MEDIA_TYPE;

typedef struct _AUDIO_CLIP_DATA
{
	UBYTE src[AUDIO_CLIP_MAX_URL_SIZE];
	slim_opaque audio_clip_obj_ref;
	MEDIA_STATE audio_data_state;
	slim_int file_desc;
	ULONG audio_play_id;
	BOOLEAN is_src_req_sent;
	BOOLEAN auto_play;
	BOOLEAN loop;
	struct _AUDIO_CLIP_DATA *prev;
	struct _AUDIO_CLIP_DATA *next;
}AUDIO_CLIP_DATA;

typedef struct _AUDIO_CLIP_DATA_REF
{
	AUDIO_CLIP_DATA *ref;
	struct _AUDIO_CLIP_DATA_REF *next;
}AUDIO_CLIP_DATA_REF;

typedef struct _MEDIA_PLUGIN_INFO
{
	NPP instance;
	AUDIO_CLIP_DATA *cur_playing_clip;
	UBYTE *audio_clip_data;
	ULONG audio_clip_size;
	TNDCEventListener audio_src_listner;
	BOOLEAN callback_reg;
	BOOLEAN set_marker_event;
	BOOLEAN notified_to_app;
}MEDIA_PLUGIN_INFO;

static slim_bool MediaFactory_InitializeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class);
static void MediaFactory_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class);
static NPError MediaFactory_New(NPMIMEType pluginType, NPP instance, uint16 mode,
    int16 argc, char* argn[], char* argv[], NPSavedData* saved);
static NPError MediaFactory_Destroy(NPP instance, NPSavedData** save);
static NPError MediaFactory_SetWindow(NPP instance, NPWindow* window);
static int16 MediaFactory_HandleEvent(NPP instance, void* event);
static NPError MediaFactory_GetValue(NPP instance, NPPVariable variable, void *ret_value);


/*List of Audio Clip Factory method*/
static slim_int MediaFactory_GetAudioClip(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static slim_int MediaFactory_RegisterMediaStateHandler(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);


static slim_int MediaFactory_EnableEventPost(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int MediaFactory_GetAudioClipObj(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);


/*List of Audio Clip  method*/
static slim_int AudioClip_Close(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int AudioClip_Play(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int AudioClip_Stop(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

/*List of Audio Clip property method*/
static slim_int AudioClip_GetState(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int AudioClip_GetType(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);


/*Utility method*/
static AUDIO_CLIP_DATA* CreateNodeAtHead(void);
static void DeleteNode(AUDIO_CLIP_DATA* node);
static BOOLEAN IsValidAudioClipNode(AUDIO_CLIP_DATA* node);
static MEDIA_STATE ClipPlay(AUDIO_CLIP_DATA *node);
static MEDIA_STATE ClipStop(AUDIO_CLIP_DATA *node, BOOLEAN is_cur_node_only);
static void StopCurrentPlayingClip(void);
static void ReadAudioClipData(void);
static STATUS FileCallBack(void *meta_data, BOOLEAN file_acquired);

static void RemoveCallBackRefList(AUDIO_CLIP_DATA_REF* ref);
static void AddCallBackRefList(AUDIO_CLIP_DATA* ref);
static STATUS AudioClipLoadSrc(NPP instance, UBYTE *src, AUDIO_CLIP_DATA* audio_clip);
static void SendMediaFileStatus(void);
static void NDCAudioObjectDeleteProc(TNSPlugin *self, slim_pix in_object_pix);
static void RemoveAudioClipResource(AUDIO_CLIP_DATA *ref_node);
/*List of Audio Clip factory Method*/

static NF_PLUGIN_METH_FORMAT f_media_factory_meth[] =
    {
     {(const BYTE *)"getAudioClip",                           MEDIA_FACTORY_METH_GET_AUDIO_CLIP_OBJ,            MediaFactory_GetAudioClip},
     {(const BYTE *)"registerMediaStateHandler",              MEDIA_FACTORY_METH_REG_HANDLER,                   MediaFactory_RegisterMediaStateHandler},
     {(const BYTE *)"enableEventPost",                        MEDIA_FACTORY_METH_ENABLE_EVENT_POST,             MediaFactory_EnableEventPost},
	 {(const BYTE *)"getAudioClipObj",                        MEDIA_FACTORY_METH_GET_AUDIO_OBJ_FROM_LIST,       MediaFactory_GetAudioClipObj}
    };

/*List of Audio Clip Method*/

static NF_PLUGIN_METH_FORMAT f_audio_clip_meth[] =
{
	{(const BYTE *)"close",   AUDIO_CLIP_METH_CLOSE,     AudioClip_Close},
	{(const BYTE *)"play",    AUDIO_CLIP_METH_PLAY,      AudioClip_Play},
	{(const BYTE *)"stop",    AUDIO_CLIP_METH_STOP,      AudioClip_Stop}
};

/*List of Audio Clip property*/

static NF_PLUGIN_PROP_FORMAT f_audio_clip_prop[] =
{
	{(const BYTE *)"state", AUDIO_CLIP_PROP_STATE,  AudioClip_GetState, NFPLUGIN_DummySetterProperty},
	{(const BYTE *)"type",  AUDIO_CLIP_PROP_TYPE,   AudioClip_GetType,  NFPLUGIN_DummySetterProperty}
};


static MEDIA_PLUGIN_INFO     f_media_plgin_info = {0};
static AUDIO_CLIP_DATA      *f_audio_clip_data  = NULL;
static AUDIO_CLIP_DATA_REF  *f_audio_data_ref   = NULL;


/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterAudioClipFactory
* Description   :   Register the audio clip factory plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/

slim_bool NDS_NF_RegisterMediaFactory(TNSPlugin *self)
{

    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;


    NF_ENTRY_DBG(("NDS_NF_RegisterMediaFactory"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("videoWindow"));

        plugin_class.fDescription  = String_NewCS(SLIM_T("play media clip"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-MediaFactory"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("MediaFactory"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("MediaFactory"));

        plugin_class.fClassInitProc    = MediaFactory_InitializeClass;
        plugin_class.fClassFinProc     = MediaFactory_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = MEDIA_FACTORY_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = MediaFactory_New;
        plugin_class.fNPPFuncs.destroy   = MediaFactory_Destroy;
        plugin_class.fNPPFuncs.setwindow = MediaFactory_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = MediaFactory_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = MediaFactory_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                NF_DBG(("NDS_NF_RegisterMediaFactory: Plugin Registered"));
                ret = slim_true;
            }
            else
            {
                NF_ERROR_DBG(("NDS_NF_RegisterMediaFactory: Plugin Registeration Failed"));
            }
        }
    }

    NF_EXIT_DBG(("NDS_NF_RegisterMediaFactory"));
    return ret;
}

void NfpMediaFactory_HandelMarkerEvent(void)
{
    slim_int ret_val = 0;

    NF_ENTRY_DBG(("NfpAudioFactory_HandelMarkerEvent"));
    if(f_media_plgin_info.notified_to_app == TRUE)
    {
#ifdef SLIM_CONFIG_DOM
        ret_val = APA_DispatchEvent(f_media_plgin_info.instance, &(f_media_plgin_info.audio_src_listner), slim_nil, 0);
#endif
        if(ret_val == 0)
        {
            f_media_plgin_info.notified_to_app = FALSE;
        }

    }
    NF_EXIT_DBG(("NfpAudioFactory_HandelMarkerEvent"));
}




static slim_bool MediaFactory_InitializeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class)
{
    slim_bool ret = slim_true;
    NF_ENTRY_DBG(("MediaFactory_InitializeClass"));

    memset(&f_media_plgin_info, 0, sizeof(MEDIA_PLUGIN_INFO));
    f_audio_clip_data = NULL;
    f_audio_data_ref  = NULL;

    NF_EXIT_DBG(("MediaFactory_InitializeClass"));
    return ret;
}

static void MediaFactory_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class)
{
    AUDIO_CLIP_DATA     *tmp  =  f_audio_clip_data;
    AUDIO_CLIP_DATA_REF *temp = f_audio_data_ref;

    NF_ENTRY_DBG(("MediaFactory_FinalizeClass"));

    NF_DBG(("MediaFactory_FinalizeClass: Finalize Called"));
    StopCurrentPlayingClip();
    if(f_media_plgin_info.audio_clip_data != NULL)
    {
        NetfrontMemory_Free(f_media_plgin_info.audio_clip_data);
        f_media_plgin_info.audio_clip_data = NULL;
    }
    f_media_plgin_info.audio_clip_size  = 0;
    f_media_plgin_info.instance         = slim_nil;
    f_media_plgin_info.callback_reg     = FALSE;
    f_media_plgin_info.set_marker_event = FALSE;
    f_media_plgin_info.notified_to_app  = TRUE;

#ifdef SLIM_CONFIG_DOM
    TNDCEventListener_Finalize(&(f_media_plgin_info.audio_src_listner));
#endif

    while(tmp != NULL)
    {
        NFFILE_Close(tmp->file_desc);
        tmp->file_desc = -1;
        DeleteNode(tmp);
        tmp = tmp->next;
    }

    f_audio_clip_data = NULL;
    while(temp != NULL)
    {
        temp = f_audio_data_ref->next;
        NetfrontMemory_Free(f_audio_data_ref);
        f_audio_data_ref = temp;
    }
    f_audio_data_ref = NULL;
    NF_EXIT_DBG(("MediaFactory_FinalizeClass"));
}

static NPError MediaFactory_New(NPMIMEType pluginType, NPP instance, uint16 mode,
    int16 argc, char* argn[], char* argv[], NPSavedData* saved)
{
    NPError ret       = NPERR_INVALID_INSTANCE_ERROR;
    STATUS  status    = OK;
    USHORT  str_length = 0;

    if(instance != slim_nil && f_media_plgin_info.instance == slim_nil)
    {
        f_media_plgin_info.instance         = instance;
        f_media_plgin_info.set_marker_event = FALSE;
        f_media_plgin_info.notified_to_app  = TRUE;
        NF_DBG(("MediaFactory_New: Media Factory object created"));

#ifdef SLIM_CONFIG_DOM
        status = APIStrLen((UBYTE*)MEDIA_CLIP_STATE, &str_length);
        if(status == OK)
        {
            TNDCEventListener_Initialize(&(f_media_plgin_info.audio_src_listner),
                argc, argn, argv, SLIM_T(MEDIA_CLIP_STATE), str_length-1);
            ret = NPERR_NO_ERROR;
        }
#endif
    }
    else
    {
        NF_ERROR_DBG(("MediaFactory_New: Invalid Instance creation"));
    }

    NF_EXIT_DBG(("MediaFactory_New"));
    return ret;
}

static NPError MediaFactory_Destroy(NPP instance, NPSavedData** save)
{
    AUDIO_CLIP_DATA *tmp =  f_audio_clip_data;
    NPError ret = NPERR_NO_ERROR;
    AUDIO_CLIP_DATA_REF *temp = f_audio_data_ref;

    NF_ENTRY_DBG(("MediaFactory_Destroy"));

    NF_DBG(("MediaFactory_Destroy: Media Factory Destoryed"));
    StopCurrentPlayingClip();
    if(f_media_plgin_info.audio_clip_data != NULL)
    {
        NetfrontMemory_Free(f_media_plgin_info.audio_clip_data);
        f_media_plgin_info.audio_clip_data = NULL;
    }
    f_media_plgin_info.audio_clip_size  = 0;
    f_media_plgin_info.instance         = slim_nil;
    f_media_plgin_info.callback_reg     = FALSE;
    f_media_plgin_info.set_marker_event = FALSE;
    f_media_plgin_info.notified_to_app  = TRUE;

    while(tmp != NULL)
    {
        NFFILE_Close(tmp->file_desc);
        tmp->file_desc = -1;
        tmp = f_audio_clip_data->next;
        DeleteNode(f_audio_clip_data);
        f_audio_clip_data = tmp;
    }
    f_audio_clip_data = NULL;

    while(temp != NULL)
    {
        temp = f_audio_data_ref->next;
        NetfrontMemory_Free(f_audio_data_ref);
        f_audio_data_ref = temp;
    }
    f_audio_data_ref = NULL;

    NF_EXIT_DBG(("MediaFactory_Destroy"));
    return ret;
}

static NPError MediaFactory_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;
    NF_ENTRY_DBG(("MediaFactory_SetWindow"));
    NF_EXIT_DBG(("MediaFactory_SetWindow"));
    return ret;
}

static int16 MediaFactory_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("MediaFactory_HandleEvent"));
    NF_EXIT_DBG(("MediaFactory_HandleEvent"));
    return slim_true;
}

static NPError MediaFactory_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError ret = NPERR_NO_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[MEDIA_FACTORY_METH_MAX];
    slim_int meth_index = 0;
    slim_int meth_size = 0;
	slim_pix obj = slim_pix_nil;

    NF_ENTRY_DBG(("MediaFactory_GetValue"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));
        meth_size = sizeof(f_media_factory_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

        for (meth_index = 0; (meth_index < meth_size) && (meth_index < MEDIA_FACTORY_METH_MAX); meth_index++)
        {
            method[meth_index].fMethodName = SLIM_T(f_media_factory_meth[meth_index].meth_name);
            method[meth_index].fMethodProc = f_media_factory_meth[meth_index].fptr;
            method[meth_index].fUserData   = (slim_opaque)f_media_factory_meth[meth_index].meth_id;
#ifdef NDS_SLIM_CONFIG_LOOM
            method[meth_index].fCallProcArray = f_proc_array;
            method[meth_index].fConstructProcArray = slim_nil;
#endif /* NDS_SLIM_CONFIG_LOOM */
        }

        slim_memset(&object, 0, sizeof(object));
        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");
        ret = NFWRAP_APA_RegisterNDCObject(instance, &object, &obj, slim_nil);
        NF_DBG(("MediaFactory_GetValue: NDS object registered - ret[%d]", ret));

    }
    else
    {
        NF_ERROR_DBG(("MediaFactory_GetValue: variable[%d] ", variable));
        ret = NPERR_GENERIC_ERROR;
    }

    NF_EXIT_DBG(("MediaFactory_GetValue"));
    return ret;
}

static slim_int MediaFactory_GetAudioClip(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    slim_int ret = SLIM_E_INVAL;
    TNDCObjectInfo object;
    TNDCMethodInfo method[AUDIO_CLIP_METH_MAX];
    TNDCPropInfo prop[AUDIO_CLIP_PROP_MAX];
    slim_int meth_index = 0;
    slim_int meth_size = 0;
    slim_int prop_index = 0;
    AUDIO_CLIP_DATA* ref_node = NULL;
    STATUS status = ERROR;
    MEDIA_STATE play_status = MEDIA_STATE_OK;
	slim_pix obj = slim_pix_nil;
    UBYTE *src_url = NULL;
	BOOLEAN auto_play = FALSE;
	BOOLEAN loop = FALSE;


    NF_ENTRY_DBG(("MediaFactory_GetAudioClip"));

	switch (in_argc)
	{
        case 3:
            if (in_argv[2] != slim_nil)
            {
                APIStrCmp((const UBYTE *)"true", in_argv[2], &loop);
            }
        /* No Break is intentional */
        case 2:
            if (in_argv[1] != slim_nil)
            {
                APIStrCmp((const UBYTE *)"true", in_argv[1], &auto_play);
            }
        /* No Break is intentional */
        case 1:
            if (in_argv[0] != slim_nil)
            {
                src_url = in_argv[0];
                status = OK;
            }
            break;
		default:
			status = ERROR;
			break;
	}
	if (status == OK)
    {
        /*creating method list for audio clip object*/
        slim_memset(method, 0, sizeof(method));
        meth_size = sizeof(f_audio_clip_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

        for (meth_index = 0; (meth_index < meth_size) && (meth_index < AUDIO_CLIP_METH_MAX); meth_index++)
        {
            method[meth_index].fMethodName = SLIM_T(f_audio_clip_meth[meth_index].meth_name);
            method[meth_index].fMethodProc = f_audio_clip_meth[meth_index].fptr;
            method[meth_index].fUserData   = (slim_opaque)f_audio_clip_meth[meth_index].meth_id;
#ifdef NDS_SLIM_CONFIG_LOOM
            method[meth_index].fCallProcArray = f_proc_array;
            method[meth_index].fConstructProcArray = slim_nil;
#endif /* NDS_SLIM_CONFIG_LOOM */
        }
        /*creating property list of audio clip object*/
        slim_memset(prop, 0, sizeof(prop));

        for(prop_index = 0; prop_index < AUDIO_CLIP_PROP_MAX; prop_index++)
        {
            prop[prop_index].fPropName   = SLIM_T(f_audio_clip_prop[prop_index].prop_name);
            prop[prop_index].fGetterProc = f_audio_clip_prop[prop_index].fgetter;
            prop[prop_index].fSetterProc = f_audio_clip_prop[prop_index].fsetter;
            prop[prop_index].fUserData   = (slim_opaque)f_audio_clip_prop[prop_index].prop_id;
        }

        slim_memset(&object, 0, sizeof(object));
        /*creating node to have native refernce of audio clip object.
        * by adding the head of link list
        */
        ref_node = CreateNodeAtHead();
        if(ref_node != NULL)
        {
            object.fMethods    = SLIM_ARRAYSIZE(method);
            object.fMethodList = method;
            object.fProps      = SLIM_ARRAYSIZE(prop);
            object.fPropList   = prop;
            object.fUserData   = (slim_opaque)ref_node;
            /*creating the js object*/
            ret = NFWRAP_APA_NewNDCObject(instance, &object, out_result, &obj, NDCAudioObjectDeleteProc);

            if(ret == SLIM_E_OK)
            {
                out_result->uObject.fType   = SLIM_NDC_VALUE_TYPE_OBJECT;
                ret = SLIM_E_OK;
                /*having the object refernce in native list*/
                ref_node->audio_clip_obj_ref = out_result->uObject.fObject;
                ref_node->file_desc = -1;
                status = AudioClipLoadSrc(instance, src_url, ref_node);
				ref_node->auto_play = auto_play;
				ref_node->loop      =  loop;

                if(status == OK && ref_node->auto_play == TRUE )
                {
                    ClipStop(ref_node, FALSE);
                    play_status = ClipPlay(ref_node);
                    if(play_status == MEDIA_STATE_OK)
                    {
                        f_media_plgin_info.cur_playing_clip = ref_node;
                    }
                }
            }
            else
            {
                /*unable to create js object delete the node from list*/
                DeleteNode(ref_node);
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("MediaFactory_GetAudioClip: Invalid in_argc[%d] ", in_argc));
    }

    if(ret != SLIM_E_OK)
    {
        /* Unbale to create object return undefind for js */
        NF_ERROR_DBG(("MediaFactory_GetAudioClip: Error - Return Undefined ret[%d] ", ret));
        out_result->uUndefined.fType   = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        ret = SLIM_E_OK;
    }

    NF_EXIT_DBG(("MediaFactory_GetAudioClip"));
    return ret;
}

static slim_int MediaFactory_RegisterMediaStateHandler(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    NF_ENTRY_DBG(("MediaFactory_RegisterMediaStateHandler"));

    if(strcmp((const char *)"true", (const char *)&(in_argv[0][0])) == 0)
    {
        f_media_plgin_info.callback_reg = TRUE;
    }
    else
    {
        f_media_plgin_info.callback_reg = FALSE;
    }
    NF_DBG(("MediaFactory_RegisterMediaStateHandler: callback_reg[%d]",
        f_media_plgin_info.callback_reg));

    NF_EXIT_DBG(("MediaFactory_RegisterMediaStateHandler"));
    return  SLIM_E_OK;
}

static slim_int MediaFactory_EnableEventPost(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    NF_ENTRY_DBG(("MediaFactory_EnableEventPost"));

    f_media_plgin_info.notified_to_app = TRUE;
    f_media_plgin_info.set_marker_event = FALSE;
    if(f_audio_data_ref != NULL)
    {
        NF_DBG(("MediaFactory_EnableEventPost: Sending marker event"));
        SendMediaFileStatus();
    }

    NF_EXIT_DBG(("MediaFactory_EnableEventPost"));
    return SLIM_E_OK;
}

static slim_int MediaFactory_GetAudioClipObj(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    BOOLEAN is_valid = FALSE;
    AUDIO_CLIP_DATA_REF *tmp = NULL;

    NF_ENTRY_DBG(("MediaFactory_GetAudioClipObj"));

    if(f_audio_data_ref != NULL)
    {
        /* Validating the object */
        is_valid = IsValidAudioClipNode(f_audio_data_ref->ref);
        if(is_valid  == TRUE)
        {
            tmp = f_audio_data_ref->next;
            out_result->uObject.fType =  SLIM_NDC_VALUE_TYPE_OBJECT;
            out_result->uObject.fObject = f_audio_data_ref->ref->audio_clip_obj_ref;
            NF_DBG(("MediaFactory_GetAudioClipObj: Valid Object returned"));
            RemoveCallBackRefList(f_audio_data_ref);
            f_audio_data_ref = tmp;
        }
        else
        {
            /* Its not a valid object remove from native list */
            do{
                tmp = f_audio_data_ref->next;
                RemoveCallBackRefList(f_audio_data_ref);
                f_audio_data_ref = tmp;

                if (NULL != f_audio_data_ref)
                {
                    is_valid = IsValidAudioClipNode(f_audio_data_ref->ref);
                }

            }while(tmp != NULL && is_valid == FALSE);

            if(f_audio_data_ref != NULL)
            {
                NF_ERROR_DBG(("MediaFactory_GetAudioClipObj: Object Not Found"));
                out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("MediaFactory_GetAudioClipObj: f_audio_data_ref is NULL"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }

    NF_EXIT_DBG(("MediaFactory_GetAudioClipObj"));

    return SLIM_E_OK;
}

static slim_int AudioClip_Close(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    AUDIO_CLIP_DATA* ref_index = (AUDIO_CLIP_DATA* )in_obj->fUserData;
    BOOLEAN is_valid_ref = FALSE;

    NF_ENTRY_DBG(("AudioClip_Close "));

    /* Validating the ref, stoping the clip and closing the file if open */
    is_valid_ref = IsValidAudioClipNode(ref_index);
    if(ref_index != NULL && is_valid_ref == TRUE)
    {
		RemoveAudioClipResource(ref_index);
    }
    NF_EXIT_DBG(("AudioClip_Close"));
    return SLIM_E_OK;
}

static slim_int AudioClip_Play(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    AUDIO_CLIP_DATA* ref_index = (AUDIO_CLIP_DATA* )in_obj->fUserData;
    BOOLEAN is_valid_ref = FALSE;
    MEDIA_STATE play_status = MEDIA_STATE_OK;

    NF_ENTRY_DBG(("AudioClip_Play "));

    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

    is_valid_ref = IsValidAudioClipNode(ref_index);
    if(ref_index != NULL && is_valid_ref == TRUE)
    {
        if ((in_argc == 1) && (in_argv[0] != slim_nil))
        {
            APIStrCmp((const UBYTE *)"true", in_argv[0], &(ref_index->loop));
        }

        ClipStop(ref_index, FALSE);
        play_status = ClipPlay(ref_index);
        if(play_status == MEDIA_STATE_OK)
        {
            f_media_plgin_info.cur_playing_clip = ref_index;
        }
        out_result->uInt.fInt = play_status;
        NF_DBG(("AudioClip_Play: play_status[%d] ", play_status));
    }
    else
    {
		out_result->uInt.fInt = MEDIA_STATE_ERROR;
        NF_ERROR_DBG(("AudioClip_Play: Not a Valid ref"));
    }


    NF_EXIT_DBG(("AudioClip_Play"));
    return SLIM_E_OK;
}

static slim_int AudioClip_Stop(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    AUDIO_CLIP_DATA* ref_index = (AUDIO_CLIP_DATA* )in_obj->fUserData;
    BOOLEAN is_valid_ref = FALSE;
    MEDIA_STATE stop_status = MEDIA_STATE_ERROR;

    NF_ENTRY_DBG(("AudioClip_Stop "));

    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    is_valid_ref = IsValidAudioClipNode(ref_index);
    if(ref_index != NULL && is_valid_ref == TRUE)
    {
        stop_status = ClipStop(ref_index, TRUE);
		out_result->uInt.fInt = stop_status;
    }
	else
	{
		out_result->uInt.fInt = MEDIA_STATE_INVALID_REFERENCE;
	}

    NF_DBG(("AudioClip_Stop: stop_status[%d] ", stop_status));

    NF_EXIT_DBG(("AudioClip_Stop"));
    return SLIM_E_OK;
}


static slim_int AudioClip_GetType(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("AudioClip_GetType"));
	out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_value->uInt.fInt = MEDIA_AUDIO;
	NF_EXIT_DBG(("AudioClip_GetType"));
	return SLIM_E_OK;
}
static slim_int AudioClip_GetState(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value)
{
    AUDIO_CLIP_DATA* ref_index = (AUDIO_CLIP_DATA* )in_obj->fUserData;
    BOOLEAN is_valid_ref = FALSE;
    FILE_DATA_STATUS data_status = FILE_DATA_STATUS_ERROR;
    UBYTE *clip_data = NULL;
    ULONG clip_data_size = 0;
    NF_ENTRY_DBG(("AudioClip_GetState ref_index %x",ref_index));
    is_valid_ref = IsValidAudioClipNode(ref_index);
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

    if(ref_index != NULL && is_valid_ref == TRUE)
    {
        data_status = NFFILE_GetDataRef(ref_index->file_desc, &clip_data, &clip_data_size);

        if(data_status == FILE_DATA_STATUS_READ ||
           data_status == FILE_DATA_STATUS_OK)
        {
            out_value->uInt.fInt = MEDIA_STATE_DATA_ACQUIRED;
        }
        else if(data_status == FILE_DATA_STATUS_NOT_ACQUIRED)
        {
            out_value->uInt.fInt = MEDIA_STATE_DATA_AQCUISITION_FAILED;
        }
        else if(data_status == FILE_DATA_STATUS_ACQUIRING)
        {
            out_value->uInt.fInt = MEDIA_STATE_DATA_ACQUIRING;
        }
        else
        {
            out_value->uInt.fInt = MEDIA_STATE_ERROR;
        }
        NF_DBG(("AudioClip_GetState: data_status[%d] out_value->uInt.fInt[%d]",
            data_status, out_value->uInt.fInt));
    }
    else
    {
        NF_ERROR_DBG(("AudioClip_GetState: Invalid Ref"));
        out_value->uInt.fInt = MEDIA_STATE_ERROR;
    }

    NF_EXIT_DBG(("AudioClip_GetState"));
    return SLIM_E_OK;
}


/*helper methods*/
/*****************************************************************************
*
* Function Name :   StopCurrentPlayingClip
* Description   :   a method to stop the current playing clip
* Parameters    :   void
*
* Changes       :
* Returns       :   void
*
*
*****************************************************************************/
static void StopCurrentPlayingClip(void)
{
	if(f_media_plgin_info.cur_playing_clip != NULL)
	{
		#if !defined(IENGINE_AUDIO_APIS)
			APIStopAudioData( (ULONG)f_media_plgin_info.cur_playing_clip->audio_play_id );
		#else
			APIStopAudioClip(0);
		#endif

		if(f_media_plgin_info.audio_clip_data != NULL)
		{
			NetfrontMemory_Free(f_media_plgin_info.audio_clip_data);
			f_media_plgin_info.audio_clip_size = 0;
			f_media_plgin_info.audio_clip_data = NULL;
		}

		f_media_plgin_info.cur_playing_clip = NULL;
	}
}

static MEDIA_STATE ClipStop(AUDIO_CLIP_DATA *node, BOOLEAN is_cur_node_only)
{
    MEDIA_STATE media_state = MEDIA_STATE_ERROR;
    if(is_cur_node_only == FALSE)
    {
        StopCurrentPlayingClip();
        media_state  = MEDIA_STATE_OK;
    }
    else
    {
        if(node == f_media_plgin_info.cur_playing_clip)
        {
            StopCurrentPlayingClip();
            media_state = MEDIA_STATE_OK;
        }
        else
        {
            media_state  = MEDIA_STATE_INVALID_REFERENCE;
        }
    }

    return media_state;
}

static void ReadAudioClipData(void)
{
    slim_int file_desc = f_media_plgin_info.cur_playing_clip->file_desc;
    ULONG file_size = 0;
    if(file_desc != -1)
    {
        file_size = NFFILE_GetSize(file_desc);
        if(file_size > 0)
        {
            f_media_plgin_info.audio_clip_data = (UBYTE *)NetfrontMemory_Malloc((file_size +1) * sizeof(UBYTE));
            if(f_media_plgin_info.audio_clip_data != NULL)
            {
                NFFILE_Seek(file_desc,  0,  0);
                f_media_plgin_info.audio_clip_size = NFFILE_Read(file_desc, f_media_plgin_info.audio_clip_data, file_size +1);
            }
            else
            {
                f_media_plgin_info.audio_clip_size = 0;
            }
        }
    }
}

static MEDIA_STATE ClipPlay(AUDIO_CLIP_DATA *node)
{
    MEDIA_STATE media_state = MEDIA_STATE_ERROR;
    UBYTE *clip_data = NULL;
    ULONG clip_data_size = 0;
    slim_int file_desc = -1;
    FILE_DATA_STATUS data_status = FILE_DATA_STATUS_ERROR;
	STATUS status = ERROR;
	ULONG loop = 0;

    if(node != NULL)
    {
        f_media_plgin_info.cur_playing_clip = node;

        file_desc = node->file_desc;
        if(file_desc != -1)
        {
            /*read/get the clip data*/
            data_status = NFFILE_GetDataRef(file_desc, &clip_data, &clip_data_size);
            if(data_status == FILE_DATA_STATUS_READ)
            {
                ReadAudioClipData();
                clip_data      = f_media_plgin_info.audio_clip_data;
                clip_data_size = f_media_plgin_info.audio_clip_size;
            }
            else if(data_status == FILE_DATA_STATUS_ACQUIRING)
            {
                node->auto_play = TRUE;
            }
        }

        if(clip_data != NULL && clip_data_size > 0)
        {
			loop = (node->loop == TRUE)? 0 : 1;
#if !defined(IENGINE_AUDIO_APIS)
            status = APIPlayAudioClip(clip_data, clip_data_size, loop, (ULONG *)(&(f_media_plgin_info.cur_playing_clip->audio_play_id)) );
#else
            status = APIPlayAudioClip( clip_data, clip_data_size, loop, (ULONG *)(f_media_plgin_info.cur_playing_clip) );
#endif
			if(status == OK)
			{
				media_state = MEDIA_STATE_OK;
			}
			else
			{
				media_state = MEDIA_STATE_ERROR;
			}
        }
        else
        {
            if(data_status == FILE_DATA_STATUS_ACQUIRING)
            {
                media_state = MEDIA_STATE_DATA_ACQUIRING;
            }
            else
            {
                media_state = MEDIA_STATE_ERROR;
            }
        }
    }
    return media_state;
}

static BOOLEAN IsValidAudioClipNode(AUDIO_CLIP_DATA* node)
{
    BOOLEAN is_valid = FALSE;
    AUDIO_CLIP_DATA* tmp = NULL;

    if(node != NULL && f_audio_clip_data != NULL)
    {
        tmp = f_audio_clip_data;
        while(tmp != NULL)
        {
            if(tmp == node)
            {
                is_valid = TRUE;
                break;
            }
            tmp = tmp->next;
        }
    }

    return is_valid;
}

static void DeleteNode(AUDIO_CLIP_DATA* node)
{
    AUDIO_CLIP_DATA *tmp = node;

    if(node != NULL)
    {
        if(node == f_audio_clip_data)
        {
            tmp = f_audio_clip_data;
            f_audio_clip_data = f_audio_clip_data->next;
            if(f_audio_clip_data != NULL)
            {
                f_audio_clip_data->prev = NULL;
            }
        }
        else
        {

            if(tmp->next != NULL)
            {
                tmp->prev->next = tmp->next;
                tmp->next->prev = tmp->prev;
            }
            else
            {
                tmp->prev->next = tmp->next;
            }
        }
        NetfrontMemory_Free(tmp);
    }
}

static AUDIO_CLIP_DATA* CreateNodeAtHead(void)
{
    AUDIO_CLIP_DATA* tmp = f_audio_clip_data;

    f_audio_clip_data = (AUDIO_CLIP_DATA*) NetfrontMemory_Malloc(sizeof(AUDIO_CLIP_DATA));
    if(f_audio_clip_data != NULL)
    {
        memset(f_audio_clip_data, 0, sizeof(AUDIO_CLIP_DATA));
        f_audio_clip_data->prev = NULL;
        f_audio_clip_data->next = tmp;
        if(tmp != NULL)
        {
            tmp->prev = f_audio_clip_data;
        }
        tmp = f_audio_clip_data;
    }
    else
    {
        f_audio_clip_data = tmp;
        tmp = NULL;
    }
    return tmp;
}

static STATUS FileCallBack(void *meta_data, BOOLEAN file_acquired)
{
    STATUS status = ERROR;
    BOOLEAN is_valid_ref = FALSE;
    AUDIO_CLIP_DATA* tmp = (AUDIO_CLIP_DATA*)meta_data;
    slim_int ret_val = 0;
    MEDIA_STATE play_status;

    NF_ENTRY_DBG(("FileCallBack"));
    if(meta_data != NULL)
    {
        is_valid_ref = IsValidAudioClipNode(tmp);
        if(is_valid_ref == TRUE )
        {
            AddCallBackRefList(tmp);
            status = OK;
            if(file_acquired == FALSE)
            {
                tmp->audio_data_state = MEDIA_STATE_DATA_AQCUISITION_FAILED;
            }
            else
            {
                tmp->audio_data_state = MEDIA_STATE_DATA_ACQUIRED;
            }
            if(tmp->auto_play == TRUE)
            {
                ClipStop(tmp, FALSE);
                play_status = ClipPlay(tmp);
                if(play_status == MEDIA_STATE_OK)
                {
                    f_media_plgin_info.cur_playing_clip = tmp;
                }
            }

        }

        if(f_media_plgin_info.notified_to_app == TRUE)
        {
#ifdef SLIM_CONFIG_DOM
            ret_val = APA_DispatchEvent(f_media_plgin_info.instance, &(f_media_plgin_info.audio_src_listner), slim_nil, 0);
#endif
            if(ret_val == 0)
            {
                f_media_plgin_info.notified_to_app = FALSE;
            }
        }
    }

    return OK;
}

static void RemoveCallBackRefList(AUDIO_CLIP_DATA_REF* ref)
{
    NetfrontMemory_Free(ref);
}

static void AddCallBackRefList(AUDIO_CLIP_DATA* ref)
{

    AUDIO_CLIP_DATA_REF *tmp = f_audio_data_ref;

    f_audio_data_ref = (AUDIO_CLIP_DATA_REF *) NetfrontMemory_Malloc(sizeof(AUDIO_CLIP_DATA_REF));
    if(f_audio_data_ref != NULL)
    {
        f_audio_data_ref->ref = ref;
        f_audio_data_ref->next = tmp;
    }
    else
    {
        f_audio_data_ref = tmp;
    }
}

static STATUS AudioClipLoadSrc(NPP instance, UBYTE *src, AUDIO_CLIP_DATA* audio_clip)
{
    STATUS status = ERROR;
    slim_int file_status  = -1;
    FILE_DATA_STATUS data_status = FILE_DATA_STATUS_ERROR;
    UBYTE *clip_data = NULL;
    ULONG clip_data_size = 0;
    TURLString url_str;
    BOOLEAN is_absolute_url = FALSE;
    UBYTE * pane_url = NULL;
    BOOLEAN is_self_event_req = FALSE;
	USHORT len = 0;

    /* Geting the URL of pane to know the refernce of requeting page */
#ifdef STB_PATCHES_CLEAN_URL
    url_str = APA_SafePaneURL(instance);
#else
    url_str = APA_PaneURL(instance);
#endif /* STB_PATCHES_CLEAN_URL */

    /* Check if URL is a absolute path of source */
    is_absolute_url = NFFILE_IsAbsoluteSrcURL(src);
    if(is_absolute_url == FALSE)
    {
        pane_url = (UBYTE *) TURLString_Lock(url_str);
		if(pane_url != NULL)
		{
			/* Creates the absolute path of source */
			NFFILE_CreateAbsoluteSrcURL(audio_clip->src, AUDIO_CLIP_MAX_URL_SIZE, src, pane_url);
			TURLString_Unlock(url_str);
		}
		else
		{
     		APIStrLen(src, &len);
    		if(AUDIO_CLIP_MAX_URL_SIZE >= len)
    		{
    			APIStrCpy(audio_clip->src, src);
    		}
    		else
    		{
    			APIStrnCpy(audio_clip->src, src, AUDIO_CLIP_MAX_URL_SIZE -2);
				audio_clip->src[AUDIO_CLIP_MAX_URL_SIZE -1] = '\0';
    		}
		}
    }
    else
    {
		APIStrLen(src, &len);
		if(AUDIO_CLIP_MAX_URL_SIZE >= len)
		{
			APIStrCpy(audio_clip->src, src);
		}
		else
		{
			APIStrnCpy(audio_clip->src, src, AUDIO_CLIP_MAX_URL_SIZE -1);
		}
    }

    /* Send a request to get the source */
    file_status = NFFILE_Open(audio_clip->src, SLIM_STREAM_READ, FileCallBack, audio_clip);
    if (file_status == FILE_OPEN_ERROR_NOT_FOUND)
    {
        file_status = FILE_OPEN_ERROR;
    }
    if(file_status != -1)
    {
        audio_clip->is_src_req_sent = TRUE;
        audio_clip->file_desc = file_status;
        status = OK;
        /* Check if data is  imediately  available as a sync call of file open */
        data_status = NFFILE_GetDataRef(audio_clip->file_desc, &clip_data, &clip_data_size);
        if(data_status == FILE_DATA_STATUS_READ || data_status == FILE_DATA_STATUS_OK)
        {
            is_self_event_req = TRUE;
            AddCallBackRefList(audio_clip);
        }
        else if(data_status == FILE_DATA_STATUS_NOT_ACQUIRED)
        {
            is_self_event_req = TRUE;
            AddCallBackRefList(audio_clip);

        }
        else if(data_status == FILE_DATA_STATUS_ACQUIRING)
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }
        /* Check if it can imediately send a event of source status */
        /*if(is_self_event_req == TRUE && f_media_plgin_info.set_marker_event == FALSE)
        {
            f_media_plgin_info.set_marker_event = TRUE;
            APISetMarkerEvent(MARKER_NETFRONT_MEDIA_FILE_STATUS);
        }*/
		if(is_self_event_req == TRUE)
		{
			SendMediaFileStatus();
		}
    }
    else
    {
        audio_clip->file_desc = -1;
        status = ERROR;
    }

    return status;
}

static void SendMediaFileStatus(void)
{
	if(f_media_plgin_info.set_marker_event == FALSE)
	{
		f_media_plgin_info.set_marker_event = TRUE;
		APISetMarkerEvent(MARKER_NETFRONT_MEDIA_FILE_STATUS);
	}
 }

static void NDCAudioObjectDeleteProc(TNSPlugin *self, slim_pix in_object_pix)
{
	BOOLEAN is_valid_node = FALSE;
    TNSPlugin_NDCObject *object;
	AUDIO_CLIP_DATA* ref_node = NULL;

    object = TNSPlugin_LocateItem(self, in_object_pix);
    ref_node = (AUDIO_CLIP_DATA*)object->fUserData;

    if( ref_node != NULL)
    {
		is_valid_node = IsValidAudioClipNode(ref_node);
		if(is_valid_node == TRUE)
		{

			RemoveAudioClipResource(ref_node);
		}
		else
		{
			NF_DBG(("NDCAudioObjectDeleteProc : Invalid Object"));
		}
	}
    TNSPlugin_UnlocateItem(self, in_object_pix);

}



static void RemoveAudioClipResource(AUDIO_CLIP_DATA *ref_node)
{

	ClipStop(ref_node, TRUE);
	if(ref_node->file_desc != -1 && ref_node->file_desc != 0)
	{
		NFFILE_Close(ref_node->file_desc);
	}

	ref_node->file_desc = -1;
	DeleteNode(ref_node);
}

