/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - Audio and Text Track info plugin
*  File Name           :  nfp_tracklist.c
*  Author              :  vimasubr
*
*  Description         :  To support Inbound Audio and Text TrackList for
*                         HTML5 video element
*
******************************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "nfengine_intf.h"
#include "netappdef.h"
#ifdef SLIM_CONFIG_USE_MEDIA
#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

/* Middleware specific headers */
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apigui.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"

/* Netfront headers */
#include "nfplugin.h"
#include "netfrontdebug.h"
#include "nfpeerhandler.h"
#include "nfavcomp.h"


/*Macros*/
#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define TRACKLIST_PLUGIN_VERSION        (0)
#define TRACK_CATEGORY_LENGTH           (16)
#define TRACKLIST_EVENT_ONSTATECHANGE   "_onstatechange"

#define TRACK_MODE_SHOWING              "showing"
#define TRACK_MODE_HIDDEN               "hidden"
#define TRACK_MODE_DISABLED             "disabled"

#define TRACK_ENABLE                    "true"
#define TRACK_DISABLE                   "false"
#define EMPTY_STRING                    ""
#define REGISTERED                      TRUE
#define NOT_REGISTERED                  FALSE
#define EQUAL                           TRUE
#define NOT_EQUAL                       FALSE

#define COMP_INDEX_MASK                 (0x000000FFUL)
#define INST_COUNTER_MASK               (0xFFFFFF00UL)
#define INST_INCR_DELTA                 (0x100UL)
#define GET_INST_COUNT(id)              ((id) & INST_COUNTER_MASK)
#define GET_COMP_INDEX(id)              ((id) & COMP_INDEX_MASK)

#define AVCOMP_MIN_COUNT_VALUE          0
#define AVCOMP_MAX_COUNT_VALUE          99

/*Wrapper methods*/
#define IsValidTrackIndex(comp_index)   (comp_index >= 0)

/*Enumeration*/
typedef enum _TRACKLIST_PLUGIN_API
{
    PLUGIN_METH_AUDIOTRACK_LEN,
    PLUGIN_METH_TEXTTRACK_LEN,
    PLUGIN_METH_AUDIOTRACK_OBJ,
    PLUGIN_METH_TEXTTRACK_OBJ,
    PLUGIN_METH_REG_EVT_HNDLR,
    PLUGIN_METH_TRACKLISTREADY,
    PLUGIN_METH_MAX
}TRACKLIST_PLUGIN_API;

typedef enum _AUDIOTRACK_PROP
{
    AUDIOTRACK_PROP_ENABLED,
    AUDIOTRACK_PROP_LABEL,
    AUDIOTRACK_PROP_LANG,
    AUDIOTRACK_PROP_KIND,
    AUDIOTRACK_PROP_ID,
    AUDIOTRACK_PROP_MAX
}AUDIOTRACK_PROP;

typedef enum _TEXTTRACK_PROP
{
    TEXTTRACK_PROP_KIND,
    TEXTTRACK_PROP_LABEL,
    TEXTTRACK_PROP_LANG,
    TEXTTRACK_PROP_ID,
    TEXTTRACK_PROP_MODE,
    TEXTTRACK_PROP_TYPE,
    TEXTTRACK_PROP_MAX
}TEXTTRACK_PROP;

typedef enum _TRACK_CATEGORY
{
    TRACK_CATEGORY_NULL,
    TRACK_CATEGORY_ALTERNATIVE,
    TRACK_CATEGORY_CAPTIONS,
    TRACK_CATEGORY_DESCRIPTIONS,
    TRACK_CATEGORY_MAIN,
    TRACK_CATEGORY_MAIN_DESC,
    TRACK_CATEGORY_SIGN,
    TRACK_CATEGORY_SUBTITLES,
    TRACK_CATEGORY_TRANSLATION,
    TRACK_CATEGORY_COMMENTARY,
    TRACK_CATEGORY_MAX
}TRACK_CATEGORY;

typedef struct _TRACKLIST_PLUGIN_DATA
{
    TNDCEventListener   onstate_event;
    NPP                 instance;
}TRACKLIST_PLUGIN_DATA;

/* Declared tracklist module specific global data variables*/
typedef struct _TRACKLIST_DATA
{
    BOOLEAN is_track_initialized;
    BOOLEAN onstate_event;
    ITV_STATE_CHANGE mp_event;
    TRACKLIST_PLUGIN_DATA plugin;
}TRACKLIST_DATA;

/*Plugin properties prototypes*/
static slim_int Audio_SetEnabled(NPP instance, TNDCObjectInfo *in_obj,
                                 TNDCPropInfo *in_info, slim_char *in_value);
static slim_int Audio_IsEnabled(NPP instance, TNDCObjectInfo *in_obj,
                                 TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Audio_GetLabel(NPP instance, TNDCObjectInfo *in_obj,
                               TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Audio_GetLanguage(NPP instance, TNDCObjectInfo *in_obj,
                              TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Audio_GetKind(NPP instance, TNDCObjectInfo *in_obj,
                              TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Audio_GetTrackId(NPP instance, TNDCObjectInfo *in_obj,
                            TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int Text_SetMode(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, slim_char *in_value);
static slim_int Text_GetMode(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Text_GetKind(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Text_GetLanguage(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Text_GetLabel(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Text_GetType(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int Text_GetTrackId(NPP instance, TNDCObjectInfo *in_obj,
                           TNDCPropInfo *in_info, TNDCValue *out_value);

/*Plugin class functions*/
static slim_bool TrackList_InitializeClass(TNSPlugin *self,
       slim_pix in_class_pix, TNSPlugin_Class *in_class);
static void TrackList_FinalizeClass(TNSPlugin *self,
       slim_pix in_class_pix, TNSPlugin_Class *in_class);
static NPError TrackList_New(NPMIMEType pluginType, NPP instance, uint16 mode,
       int16 in_argc, char* in_argn[], char* in_argv[], NPSavedData* saved);
static int16 TrackList_EventHandler(NPP instance, void * event);
static NPError TrackList_SetWindow(NPP instance, NPWindow* window);
static NPError TrackList_Destroy(NPP instance, NPSavedData** save);
static NPError TrackList_GetValue(NPP instance, NPPVariable variable, void *ret_value);

/*Plugin functions */
static slim_int TrackList_registerEventHandler(NPP instance, TNDCObjectInfo * in_obj,
       TNDCMethodInfo * in_info, slim_int in_argc, slim_char * * in_argv, TNDCValue * out_result);
static slim_int TrackList_getAudioTrackLength(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int TrackList_getTextTrackLength(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int TrackList_getAudioTrackObj(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int TrackList_getTextTrackObj(NPP instance, TNDCObjectInfo * in_obj,
       TNDCMethodInfo * in_info, slim_int in_argc, slim_char * * in_argv, TNDCValue * out_result);
static slim_int TrackList_trackListReady(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

/*Internal functions*/
static STATUS DispatchEventToJs(void);
static void CountPlayerInstance(void);
static STATUS SendTracklistUpdateReqToJS(void);
static BOOLEAN StrCmp(UBYTE *string1, UBYTE *string2);
static LONG GetCompIndexFromInstanceId(LONG instance_id);
static slim_opaque SetCompIndexForInstanceId(slim_int comp_index);
static STATUS HandlePlayerState(NF_MP_STATE nf_mp_play_state);
static BOOLEAN IsValidPropInParams(NPP instance, TNDCObjectInfo *in_obj,
       TNDCPropInfo *in_info, TNDCValue *out_value, slim_int  prop_id );
static BOOLEAN IsValidSetPropInParams(NPP instance, TNDCObjectInfo *in_obj,
       TNDCPropInfo *in_info, slim_char *in_value, slim_int  prop_id );
static BOOLEAN IsValidMethInParams(NPP instance, slim_int in_max_argc,
       slim_int in_argc, slim_char **in_argv, TNDCValue *out_result );
static slim_int GetTrackLanguage(TNDCObjectInfo *in_obj, TNDCValue *out_value,
       AVCOMP_TYPE avtype);
static slim_int GetTrackId(TNDCObjectInfo *in_obj, TNDCValue *out_value,
       AVCOMP_TYPE in_avtype);

/*********************************************************************
*                      Global variable
*********************************************************************/


static TRACKLIST_DATA f_tracklist;
static slim_word   f_player_inst_counter = 0;

static NF_PLUGIN_PROP_FORMAT f_audio_track_prop[] =
{
    {(const BYTE*)"enabled",  AUDIOTRACK_PROP_ENABLED, Audio_IsEnabled,  Audio_SetEnabled},
    {(const BYTE*)"label",    AUDIOTRACK_PROP_LABEL,   Audio_GetLabel,   NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"language", AUDIOTRACK_PROP_LANG,    Audio_GetLanguage,NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"kind",     AUDIOTRACK_PROP_KIND,    Audio_GetKind,    NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"id",       AUDIOTRACK_PROP_ID,      Audio_GetTrackId, NFPLUGIN_DummySetterProperty}

};

static NF_PLUGIN_PROP_FORMAT f_text_track_prop[] =
{
    {(const BYTE*)"kind",     TEXTTRACK_PROP_KIND,     Text_GetKind,     NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"label",    TEXTTRACK_PROP_LABEL,    Text_GetLabel,    NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"language", TEXTTRACK_PROP_LANG,     Text_GetLanguage, NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"id",       TEXTTRACK_PROP_ID,       Text_GetTrackId,  NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"mode",     TEXTTRACK_PROP_MODE,     Text_GetMode,     Text_SetMode},
    {(const BYTE*)"inBandMetadataTrackDispatchType",
                              TEXTTRACK_PROP_TYPE,     Text_GetType,     NFPLUGIN_DummySetterProperty}
};

static NF_PLUGIN_METH_FORMAT f_tracklist_plugin_methods[] =
{   {(const BYTE*)"getAudioTrackLength",  PLUGIN_METH_AUDIOTRACK_LEN,  TrackList_getAudioTrackLength, 0},
    {(const BYTE*)"getTextTrackLength",   PLUGIN_METH_TEXTTRACK_LEN,   TrackList_getTextTrackLength,  0},
    {(const BYTE*)"getAudioTrackObj",     PLUGIN_METH_AUDIOTRACK_OBJ,  TrackList_getAudioTrackObj,    1},
    {(const BYTE*)"getTextTrackObj",      PLUGIN_METH_TEXTTRACK_OBJ,   TrackList_getTextTrackObj,     1},
    {(const BYTE*)"registerEventHandler", PLUGIN_METH_REG_EVT_HNDLR,   TrackList_registerEventHandler,1},
    {(const BYTE*)"trackListReady",       PLUGIN_METH_TRACKLISTREADY,  TrackList_trackListReady,      1}
};

/* List of track categories supported in Audio and Text tracks
   Refer http://www.w3.org/html/wg/drafts/html/master/embedded-content.html */
static slim_char f_track_category[][TRACK_CATEGORY_LENGTH] =
{   "",             /* Applies to Audio track only */
    "alternative",  /* Audio track only */
    "captions",     /* Both track */
    "descriptions", /* Both track */
    "main",         /* Both track */
    "main-desc",    /* Audio track only*/
    "sign",         /* Audio track only */
    "subtitles",    /* Both tracks */
    "translation",  /* Audio track only */
    "commentary",   /* Audio track only */
    "chapters",     /* Text track only */
    "metadata"      /* Text track only */
};

/*********************************************************************
*              Public Functions exposed to other modules
*********************************************************************/
slim_bool NDS_NF_RegisterTrackList(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterTrackList"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName         = String_NewCS(SLIM_T(PLUGIN_NAME_TRACKLIST));
        plugin_class.fDescription  = String_NewCS(SLIM_T("Audio and Text Track List"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_TRACKLIST));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_TRACKLIST));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_TRACKLIST));

        plugin_class.fClassInitProc    = TrackList_InitializeClass;
        plugin_class.fClassFinProc     = TrackList_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = TRACKLIST_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = TrackList_New;
        plugin_class.fNPPFuncs.destroy   = TrackList_Destroy;
        plugin_class.fNPPFuncs.setwindow = TrackList_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = TrackList_EventHandler;
        plugin_class.fNPPFuncs.getvalue = TrackList_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterTrackList: self is NULL"));
    }

    if (slim_true == ret)
    {
        NF_DBG(("NDS_NF_RegisterTrackList: MIME[%s]", PLUGIN_MIMETYPE_TRACKLIST));
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterTrackList: MIME[%s] failed", PLUGIN_MIMETYPE_TRACKLIST));
    }

    NF_DBG(("NDS_NF_RegisterTrackList: ret[%d]", ret));
    NF_EXIT_DBG(("NDS_NF_RegisterTrackList"));
    return ret;
}

STATUS TRACKLIST_MediaplayerEvent(ITV_STATE_CHANGE* mp_event)
{
    STATUS              status          = STATUS_CONTINUE;
    NF_MP_NOTIFY_EVENT  mp_notify_event = NF_MP_NOTIFY_EVENT_LAST;

    if (NULL != mp_event)
    {
        mp_notify_event = mp_event->mp_payload.event_type;

        switch(mp_notify_event)
        {
            case NF_MP_NOTIFY_EVENT_STATE_CHANGE:
            {
                status = HandlePlayerState(mp_event->mp_payload.event_payload.state_change_data.play_state);
                break;
            }
            default:
            {
                NF_DBG(("TRACKLIST_MediaplayerEvent: mp_notify_event[%d] not handled", mp_notify_event));
                break;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("TRACKLIST_MediaplayerEvent: state_change is NULL"));
    }

    /* Save the media player event if event got consumed (i.e status is OK )  */
    if(status == OK )
    {
        memcpy(&f_tracklist.mp_event, mp_event, sizeof(ITV_STATE_CHANGE) );
    }
    NF_DBG(("TRACKLIST_MediaplayerEvent: status[0x%x]",status));
    return(status);
}

void TRACKLIST_MediaElementRemovedFromPage(void)
{
    NF_ENTRY_DBG(("TRACKLIST_MediaElementRemovedFromPage"));

    f_tracklist.is_track_initialized = FALSE;

    NF_EXIT_DBG(("TRACKLIST_MediaElementRemovedFromPage"));
}

/*********************************************************************
*              Audio Track Properties functions
*********************************************************************/

static slim_int Audio_IsEnabled(NPP instance, TNDCObjectInfo *in_obj,
                                 TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret             = SLIM_E_OK;
    slim_bool   result          = slim_false;
    LONG        comp_index      = 0;
    STATUS      status          = ERROR;
    UBYTE       comp_id[AVCOMP_ID_MAX_LEN]={0};
    UBYTE       active_comp_id[AVCOMP_ID_MAX_LEN]={0};

    NF_ENTRY_DBG(("Audio_IsEnabled"));

    if (IsValidPropInParams(instance, in_obj, in_info, out_value, AUDIOTRACK_PROP_ENABLED))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if (IsValidTrackIndex(comp_index)
           && (OK == NFAVCOMP_GetComponentID(AVCOMP_TYPE_AUDIO, comp_index, comp_id, AVCOMP_ID_MAX_LEN)))
        {
            status = NFAVCOMP_GetActiveComponentID(AVCOMP_TYPE_AUDIO, 0,
                              active_comp_id, AVCOMP_ID_MAX_LEN);
            if ((OK == status) && (EQUAL == StrCmp(active_comp_id, comp_id)))
            {
                result = slim_true;
            }
            out_value->uBool.fType  = SLIM_NDC_VALUE_TYPE_BOOL;
            out_value->uBool.fBool  = result;
            NF_DBG(("Audio_IsEnabled: result[%d]",result));
        }
        else
        {
            out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
            NF_DBG(("Audio_IsEnabled: null returned"));
        }
    }

    NF_DBG(("Audio_IsEnabled: ret[%d]",ret));
    NF_EXIT_DBG(("Audio_IsEnabled"));
    return ret;
}

static slim_int Audio_SetEnabled(NPP instance, TNDCObjectInfo *in_obj,
                                 TNDCPropInfo *in_info, slim_char *in_value)
{
    slim_int    ret             = SLIM_E_OK;
    int         status          = ERROR;
    LONG        comp_index      = 0;
    UBYTE       comp_id[AVCOMP_ID_MAX_LEN] = {0};
    UBYTE       active_comp_id[AVCOMP_ID_MAX_LEN]={0};

    NF_ENTRY_DBG(("Audio_SetEnabled"));

    if (IsValidSetPropInParams(instance, in_obj, in_info, in_value, AUDIOTRACK_PROP_ENABLED))
    {
        NF_DBG(("Audio_SetEnabled: in_value[%s]", in_value));
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if( IsValidTrackIndex(comp_index)
           && (OK == NFAVCOMP_GetComponentID(AVCOMP_TYPE_AUDIO, comp_index, comp_id, AVCOMP_ID_MAX_LEN)))
        {
            if (EQUAL == StrCmp((UBYTE*)in_value,(UBYTE *)TRACK_ENABLE))
            {
                status = NFAVCOMP_SelectComponent(comp_id);
                NF_DBG(("Audio_SetEnabled: enable comp_id[%s] status[0x%x]",
                        comp_id, status));
            }
            else if (EQUAL == StrCmp((UBYTE*)in_value,(UBYTE*)TRACK_DISABLE))
            {
                /* NFAVCOMP_GetActiveComponentID's 2nd argument is no use */
                status = NFAVCOMP_GetActiveComponentID(AVCOMP_TYPE_AUDIO, 0,
                         active_comp_id, AVCOMP_ID_MAX_LEN);
                if ((OK == status) && (EQUAL == StrCmp(active_comp_id, comp_id)))
                {
                    /*unselect the component only if active*/
                    status = NFAVCOMP_UnselectComponent(comp_id);
                    NF_DBG(("Audio_SetEnabled: disable comp_id[%s] status[0x%x]",
                            comp_id, status));
                }
            }
            else
            {
                NF_ERROR_DBG(("Audio_SetEnabled: invalid in_value[%s]",in_value));
            }
        }
    }
    NF_DBG(("Audio_SetEnabled: ret[%d]", ret));
    NF_EXIT_DBG(("Audio_SetEnabled"));
    return ret;
}

static slim_int Audio_GetLabel(NPP instance, TNDCObjectInfo *in_obj,
                               TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret             = SLIM_E_OK;
    int         status          = ERROR;
    LONG        comp_index      = 0;
    TString     result          = slim_nil;
    ENGINE_AUDIO_DESC audio_desc = {0};
    slim_char encoding[NF_AVCOMP_ENCODING_STR_LEN] = {0};

    NF_ENTRY_DBG(("Audio_GetLabel"));

    if (IsValidPropInParams(instance, in_obj, in_info, out_value, AUDIOTRACK_PROP_LABEL))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if(IsValidTrackIndex(comp_index))
        {
            /* Using the audio encoded codec type name for audio track label
               else defaulted to empty string */
            status = NFAVCOMP_GetAudioInfo(comp_index, &audio_desc);
            NF_DBG(("Audio_GetLabel: audio_desc.type[%d]", audio_desc.type));
            if (OK == status)
            {
                status= NFAVCOMP_GetAudioEncoding(audio_desc.type, (UBYTE*)&encoding[0]);
                if (OK == status)
                {
                    result = String_NewCS(SLIM_C(encoding));
                }
                else
                {
                    result = String_NewCS(SLIM_T(EMPTY_STRING));
                }
            }
        }
        if(result)
        {
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = result;
        }
        else
        {
            out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
        NF_DBG(("Audio_GetLabel: encoding[%s]", encoding));
    }
    NF_DBG(("Audio_GetLabel: ret[%d]",ret));
    NF_EXIT_DBG(("Audio_GetLabel"));
    return ret;
}

static slim_int Audio_GetKind(NPP instance, TNDCObjectInfo *in_obj,
                              TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret             = SLIM_E_OK;
    TString     result          = slim_nil;
    LONG        comp_index      = 0;
    ENGINE_AUDIO_DESC audio_desc = {0};

    NF_ENTRY_DBG(("Audio_GetKind"));

    if (IsValidPropInParams(instance, in_obj, in_info, out_value, AUDIOTRACK_PROP_KIND))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if (IsValidTrackIndex(comp_index))
        {
            /* If audio description type available set it,
               else the default category is 'main'  */
            if ((OK == NFAVCOMP_GetAudioInfo(comp_index, &audio_desc))
               && (AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED == audio_desc.content_type))
            {
                result = String_NewCS(SLIM_C(f_track_category[TRACK_CATEGORY_DESCRIPTIONS]));
            }
            else
            {
                //TODO: defaulted to "main" category, if M/W supports others need to be updated
                result = String_NewCS(SLIM_C(f_track_category[TRACK_CATEGORY_MAIN]));
            }
        }
        if (result)
        {
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = result;
        }
        else
        {
            out_value->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    NF_DBG(("Audio_GetKind: ret[%d]",ret));
    NF_EXIT_DBG(("Audio_GetKind"));
    return ret;
}

static slim_int Audio_GetLanguage(NPP instance, TNDCObjectInfo *in_obj,
                              TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    int         status      = ERROR;

    NF_ENTRY_DBG(("Audio_GetLanguage"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, AUDIOTRACK_PROP_LANG))
    {
        status = GetTrackLanguage(in_obj, out_value, AVCOMP_TYPE_AUDIO);
    }

    NF_DBG(("Audio_GetLanguage: ret[%d]",ret));
    NF_EXIT_DBG(("Audio_GetLanguage"));
    return ret;
}

static slim_int Audio_GetTrackId(NPP instance, TNDCObjectInfo *in_obj,
                                 TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    int         status      = ERROR;

    NF_ENTRY_DBG(("Audio_GetTrackId"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, AUDIOTRACK_PROP_ID))
    {
        status = GetTrackId(in_obj, out_value, AVCOMP_TYPE_AUDIO);
    }

    NF_DBG(("Audio_GetTrackId: ret[%d]",ret));
    NF_EXIT_DBG(("Audio_GetTrackId"));
    return ret;
}


/********************************************************************
*               Text Track Properties functions
*********************************************************************/
static slim_int Text_GetLabel(NPP instance, TNDCObjectInfo *in_obj,
                              TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    LONG        comp_index  = 0;

    NF_ENTRY_DBG(("Text_GetLabel"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, TEXTTRACK_PROP_LABEL))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if(IsValidTrackIndex(comp_index))
        {
            /* Text track label is Not Supported in M/W ,
               set empty string as default */
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = String_NewCS(SLIM_T(EMPTY_STRING));
        }
        else
        {
            out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    NF_DBG(("Text_GetLabel: ret[%d]",ret));
    NF_EXIT_DBG(("Text_GetLabel"));
    return ret;
}

static slim_int Text_GetKind(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    LONG        comp_index  = 0;

    NF_ENTRY_DBG(("Text_GetKind"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, TEXTTRACK_PROP_KIND))
    {
        //TODO: defaulted to "subtitles" category, if M/W supports others need to be updated
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if(IsValidTrackIndex(comp_index))
        {
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString =
               String_NewCS(SLIM_C(f_track_category[TRACK_CATEGORY_SUBTITLES]));
        }
        else
        {
            out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    NF_DBG(("Text_GetKind: ret[%d]",ret));
    NF_EXIT_DBG(("Text_GetKind"));
    return ret;
}

static slim_int Text_GetLanguage(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    int         status      = ERROR;

    NF_ENTRY_DBG(("Text_GetLanguage"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, TEXTTRACK_PROP_LANG))
    {
        status = GetTrackLanguage(in_obj, out_value, AVCOMP_TYPE_SUBTITLE);
    }

    NF_DBG(("Text_GetLanguage: ret[%d]",ret));
    NF_EXIT_DBG(("Text_GetLanguage"));
    return  ret;
}

static slim_int Text_GetTrackId(NPP instance, TNDCObjectInfo *in_obj,
                           TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    int         status      = ERROR;

    NF_ENTRY_DBG(("Text_GetTrackId"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, TEXTTRACK_PROP_ID))
    {
        status = GetTrackId(in_obj, out_value, AVCOMP_TYPE_SUBTITLE);
    }

    NF_DBG(("Text_GetTrackId: ret[%d]",ret));
    NF_EXIT_DBG(("Text_GetTrackId"));
    return ret;
}

static slim_int Text_GetType(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret         = SLIM_E_OK;
    LONG        comp_index  = 0;

    NF_ENTRY_DBG(("Text_GetType"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, TEXTTRACK_PROP_TYPE))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if(IsValidTrackIndex(comp_index))
        {
            /* Text track dispatch type retrieve is Not Supported in M/W,
               set empty string as default */
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = String_NewCS(SLIM_T(EMPTY_STRING));
        }
        else
        {
            out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }

    NF_DBG(("Text_GetType: ret[%d]",ret));
    NF_EXIT_DBG(("Text_GetType"));
    return ret;
}

static slim_int Text_GetMode(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret             = SLIM_E_OK;
    TString     result          = slim_nil;
    STATUS      status          = ERROR;
    LONG        comp_index      = 0;
    UBYTE       comp_id[AVCOMP_ID_MAX_LEN]={0};
    UBYTE       active_comp_id[AVCOMP_ID_MAX_LEN]={0};

    NF_ENTRY_DBG(("Text_GetMode"));

    if(IsValidPropInParams(instance, in_obj, in_info, out_value, TEXTTRACK_PROP_MODE))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if (IsValidTrackIndex(comp_index)
           && (OK == NFAVCOMP_GetComponentID(AVCOMP_TYPE_SUBTITLE, comp_index, comp_id, AVCOMP_ID_MAX_LEN)))
        {
            /* NFAVCOMP_GetActiveComponentID's 2nd argument comp_index is no use */
            status = NFAVCOMP_GetActiveComponentID(AVCOMP_TYPE_SUBTITLE, 0,
                     active_comp_id, AVCOMP_ID_MAX_LEN);
            NF_DBG(("Text_GetMode: comp_id[%s] active_comp_id[%s] status[%d]",
                    comp_id, active_comp_id, status));
            if (OK == status)
            {
                if ( (EQUAL == StrCmp(active_comp_id, comp_id))
                     && (TRUE == NFAVCOMP_IsAppsSubtitleDisplayEnabled()) )
                {
                    /* Tracks available and currently active */
                    result = String_NewCS(SLIM_T(TRACK_MODE_SHOWING));
                }
                else
                {
                    /* Tracks available, but currently not active */
                    result = String_NewCS(SLIM_T(TRACK_MODE_HIDDEN));
                }
            }
            else
            {
                /* Subtitle may be disabled */
                result = String_NewCS(SLIM_T(TRACK_MODE_DISABLED));
            }
        }
        else
        {
            NF_ERROR_DBG(("Text_GetMode: invalid comp_index[%ld]", comp_index));
        }

        if(result)
        {
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = result;
        }
        else
        {
            out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }

    NF_DBG(("Text_GetMode: ret[%d]", ret));
    NF_EXIT_DBG(("Text_GetMode"));
    return ret;
}

static slim_int Text_SetMode(NPP instance, TNDCObjectInfo *in_obj,
                             TNDCPropInfo *in_info, slim_char *in_value)
{
    slim_int    ret             = SLIM_E_OK;
    STATUS      status          = ERROR;
    LONG        comp_index      = 0;
    UBYTE       comp_id[AVCOMP_ID_MAX_LEN]={0};
    UBYTE       active_comp_id[AVCOMP_ID_MAX_LEN]={0};

    NF_ENTRY_DBG(("Text_SetMode"));

    if(IsValidSetPropInParams(instance, in_obj, in_info, in_value, TEXTTRACK_PROP_MODE))
    {
        comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
        if (IsValidTrackIndex(comp_index)
            && (OK == NFAVCOMP_GetComponentID(AVCOMP_TYPE_SUBTITLE, comp_index, comp_id,AVCOMP_ID_MAX_LEN)))
        {
            if(EQUAL == StrCmp((UBYTE*)in_value, (UBYTE*)TRACK_MODE_SHOWING))
            {
                status = NFAVCOMP_SelectComponent(comp_id);
                NF_DBG(("Text_SetMode: %s comp_id[%s] status[%d]",in_value, comp_id, status));
            }
            else if( (EQUAL == StrCmp((UBYTE*)in_value,(UBYTE*)TRACK_MODE_HIDDEN))
                  || (EQUAL == StrCmp((UBYTE*)in_value,(UBYTE*)TRACK_MODE_DISABLED)) )
            {
                /* NFAVCOMP_GetActiveComponentID's 2nd argument is no use */
                status = NFAVCOMP_GetActiveComponentID(AVCOMP_TYPE_SUBTITLE, 0,
                         active_comp_id, AVCOMP_ID_MAX_LEN);
                if( (OK == status) && (EQUAL == StrCmp(active_comp_id, comp_id))
                    && TRUE == NFAVCOMP_IsAppsSubtitleDisplayEnabled())
                {
                    /*unselect the component only if active*/
                    status = NFAVCOMP_UnselectComponent(comp_id);
                    NF_DBG(("Text_SetMode: %s comp_id[%s] status[%d]",in_value,comp_id,status));
                }
            }
            else
            {
                NF_ERROR_DBG(("Text_SetMode: invalid in_value[%s]",in_value));
            }
        }
    }

    NF_DBG(("Text_SetMode: ret[%d]", ret));
    NF_EXIT_DBG(("Text_SetMode"));
    return ret;
}

/******************************************************************************
*                        Plugin class functions
******************************************************************************/

static slim_bool TrackList_InitializeClass(TNSPlugin *self, slim_pix in_class_pix,
                                           TNSPlugin_Class *in_class)
{
    slim_bool ret   = slim_true;
    NF_ENTRY_DBG(("TrackList_InitializeClass"));

    NF_EXIT_DBG(("TrackList_InitializeClass"));
    return ret;
}

static void TrackList_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
                                    TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("TrackList_FinalizeClass"));

    NF_EXIT_DBG(("TrackList_FinalizeClass"));
}

static NPError TrackList_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 in_argc,
                             char* in_argn[], char* in_argv[], NPSavedData* saved)
{
    NPError ret         = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("TrackList_New"));
    NF_PARAM_DBG(("TrackList_New: instance[%p]", instance));
    if (slim_nil != f_tracklist.plugin.instance)
    {
        NF_DBG(("TrackList_New: already one instance[%p] is active !!",
                f_tracklist.plugin.instance));
        NFPLUGIN_RemoveEventListener(&f_tracklist.plugin.onstate_event);
        NF_DBG(("TrackList_New: Removed earlier event listener"));
    }

    /* Initialize the tracklist global data */
    memset(&f_tracklist, 0, sizeof(TRACKLIST_DATA));

    /* Store the instance in the global */
    f_tracklist.plugin.instance = instance;

    ret = NFPLUGIN_AddEventListener(&f_tracklist.plugin.onstate_event, in_argc, in_argn,
                               in_argv, TRACKLIST_EVENT_ONSTATECHANGE);
    NF_DBG(("TrackList_New: Added _onstatechange event listener, ret[%d]",ret));
    NF_EXIT_DBG(("TrackList_New"));
    return ret;
}

static NPError TrackList_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;
    NF_ENTRY_DBG(("TrackList_Destroy"));

    NF_PARAM_DBG(("TrackList_Destroy: instance[%p]", instance));
    if (instance == f_tracklist.plugin.instance)
    {
        NFPLUGIN_RemoveEventListener(&f_tracklist.plugin.onstate_event);
        NF_DBG(("TrackList_Destroy: Removed _onstatechange event listener"));
    }
    else
    {
        NF_ERROR_DBG(("TrackList_Destroy: invalid plugin instance[%p]",
                        f_tracklist.plugin.instance));
    }

    /* Reset all the tracklist global data */
    memset(&f_tracklist, 0, sizeof(TRACKLIST_DATA));

    NF_EXIT_DBG(("TrackList_Destroy"));
    return ret;
}

static NPError TrackList_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;
    NF_ENTRY_DBG(("TrackList_SetWindow"));

    NF_EXIT_DBG(("TrackList_SetWindow"));
    return ret;
}

static int16 TrackList_EventHandler(NPP instance, void* event)
{
    NF_ENTRY_DBG(("TrackList_EventHandler"));

    NF_EXIT_DBG(("TrackList_EventHandler"));
    return slim_true;
}

static NPError TrackList_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError ret = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("TrackList_GetValue"));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        ret = NFPLUGIN_RegisterNdcObject(instance, NULL, 0, f_tracklist_plugin_methods,
              PLUGIN_METH_MAX, (slim_opaque)SLIM_T("TrackList"), NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != ret)
        {
            NF_ERROR_DBG(("TrackList_GetValue: NFPLUGIN_RegisterNdcObject failed, ret[%d]", ret));
        }
    }
    else
    {
        NF_ERROR_DBG(("TrackList_GetValue: variable[%d] is invalid", variable));
    }
    NF_DBG(("TrackList_GetValue: return[%d]", ret));
    NF_EXIT_DBG(("TrackList_GetValue"));
    return ret;
}

/*******************************************************************************
*                          TrackList Plugin methods
*******************************************************************************/
static slim_int TrackList_trackListReady(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS      status      = ERROR;
    slim_int    ret         = SLIM_E_OK;
    slim_int    max_argc    = 0;
    NFP_METH_STATUS meth_status = NFP_METH_E_GENERIC;

    NF_ENTRY_DBG(("TrackList_trackListReady"));

    max_argc = f_tracklist_plugin_methods[PLUGIN_METH_TRACKLISTREADY].argc;
    if (IsValidMethInParams(instance, max_argc, in_argc, in_argv,out_result))
    {
        f_tracklist.is_track_initialized = StrCmp(in_argv[0], (UBYTE*)"true");
        NF_PARAM_DBG(("TrackList_trackListReady: is_track_initialized[%d]", f_tracklist.is_track_initialized));

        if (f_tracklist.mp_event.mp_payload.event_type != NF_MP_NOTIFY_EVENT_NONE)
        {
            status = MEDIAPLAYER_StateChangeEvent(&f_tracklist.mp_event);
            NF_DBG(("TrackList_trackListReady: MEDIAPLAYER_StateChangeEvent - status[%d]",status));
            f_tracklist.mp_event.mp_payload.event_type = NF_MP_NOTIFY_EVENT_NONE;
        }

        meth_status = NFP_METH_E_OK;
    }
    if(out_result)
    {
        out_result->uInt.fType  = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt   = meth_status;
    }
    NF_DBG(("TrackList_trackListReady: meth_status[%d], ret[%d]",meth_status, ret));
    NF_EXIT_DBG(("TrackList_trackListReady"));
    return ret;
}
static slim_int TrackList_registerEventHandler(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret         = SLIM_E_OK;
    slim_int    max_argc    = 0;
    NFP_METH_STATUS   meth_status  = NFP_METH_E_GENERIC;

    NF_ENTRY_DBG(("TrackList_registerEventHandler"));

    max_argc = f_tracklist_plugin_methods[PLUGIN_METH_REG_EVT_HNDLR].argc;
    if (IsValidMethInParams(instance,max_argc, in_argc, in_argv,out_result))
    {
        NF_DBG(("TrackList_registerEventHandler: args[%s]",(char*)in_argv[0]));
        if(EQUAL == StrCmp(in_argv[0],(UBYTE*)TRACK_ENABLE))
        {
            meth_status = NFP_METH_E_OK;
            f_tracklist.onstate_event = REGISTERED;
        }
        else if(EQUAL == StrCmp(in_argv[0],(UBYTE*)TRACK_DISABLE))
        {
            meth_status = NFP_METH_E_OK;
            f_tracklist.onstate_event = NOT_REGISTERED;
        }
        else
        {
            meth_status = NFP_METH_E_GENERIC;
        }
    }
    if(out_result)
    {
        out_result->uInt.fType  = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt   = meth_status;
    }
    NF_DBG(("TrackList_registerEventHandler: meth_status[%d], ret[%d]", meth_status, ret));
    NF_EXIT_DBG(("TrackList_registerEventHandler"));
    return ret;
}

static slim_int TrackList_getAudioTrackLength(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret             = SLIM_E_OK;
    slim_int    num_of_comp     = 0;
    slim_int    max_argc        = 0;
    AVCOMP_TYPE comp_type       = AVCOMP_TYPE_AUDIO;

    NF_ENTRY_DBG(("TrackList_getAudioTrackLength"));

    max_argc = f_tracklist_plugin_methods[PLUGIN_METH_AUDIOTRACK_LEN].argc;
    if (IsValidMethInParams(instance, max_argc, in_argc, in_argv, out_result))
    {
        num_of_comp = NFAVCOMP_GetNumAVComponents(comp_type);
        if(num_of_comp < AVCOMP_MIN_COUNT_VALUE || num_of_comp > AVCOMP_MAX_COUNT_VALUE)
        {
            NF_ERROR_DBG(("TrackList_getAudioTrackLength: num_of_comp[%d]", num_of_comp));
            num_of_comp = 0;
        }
    }
    if(out_result)
    {
        out_result->uInt.fType= SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = num_of_comp;
    }
    NF_DBG(("TrackList_getAudioTrackLength: num_of_comp[%d] ret[%d]", num_of_comp, ret));
    NF_EXIT_DBG(("TrackList_getAudioTrackLength"));
    return ret;
}

static slim_int TrackList_getTextTrackLength(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret             = SLIM_E_OK;
    slim_int    num_of_comp     = 0;
    slim_int    max_argc        = 0;
    AVCOMP_TYPE comp_type       = AVCOMP_TYPE_SUBTITLE;

    NF_ENTRY_DBG(("TrackList_getTextTrackLength"));

    max_argc = f_tracklist_plugin_methods[PLUGIN_METH_TEXTTRACK_LEN].argc;
    if (IsValidMethInParams(instance, max_argc, in_argc, in_argv, out_result))
    {
        num_of_comp = NFAVCOMP_GetNumAVComponents(comp_type);
        if(num_of_comp < AVCOMP_MIN_COUNT_VALUE || num_of_comp > AVCOMP_MAX_COUNT_VALUE)
        {
            NF_DBG(("TrackList_getTextTrackLength: num_of_comp[%d]", num_of_comp));
            num_of_comp = 0;
        }
    }
    if(out_result)
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = num_of_comp;
    }
    NF_DBG(("TrackList_getTextTrackLength: num_of_comp[%d] ret[%d]", num_of_comp, ret));
    NF_EXIT_DBG(("TrackList_getTextTrackLength"));
    return ret;
}

static slim_int TrackList_getAudioTrackObj(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret             = SLIM_E_OK;
    slim_int    max_argc        = 0;
    slim_opaque instance_id     = slim_nil;
    slim_int    track_index     = 0;
    NPError     status          = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("TrackList_getAudioTrackObj"));

    max_argc = f_tracklist_plugin_methods[PLUGIN_METH_AUDIOTRACK_OBJ].argc;
    if (IsValidMethInParams(instance, max_argc, in_argc, in_argv, out_result))
    {
        track_index = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
        NF_DBG(("TrackList_getAudioTrackObj: instance[%p] argc[%d] argv[%s]",
                instance,in_argc,(char *)in_argv[0]));
        instance_id = SetCompIndexForInstanceId(track_index);
        status = NFPLUGIN_NewNdcObject(instance, f_audio_track_prop, AUDIOTRACK_PROP_MAX, NULL,0,
                 instance_id, NFPLUGIN_NDCDeleteCallback, out_result);
        NF_DBG(("TrackList_getAudioTrackObj: status[%d] instance_id[0x%x], obj[%p]",
                    status, (slim_int)instance_id,out_result->uObject.fObject));
        if (NPERR_NO_ERROR != status)
        {
            out_result->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    else if(out_result)
    {
        out_result->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
    }

    NF_DBG(("TrackList_getAudioTrackObj: ret[%d]",ret));
    NF_EXIT_DBG(("TrackList_getAudioTrackObj"));
    return ret;
}

static slim_int TrackList_getTextTrackObj(NPP instance, TNDCObjectInfo *in_obj,
       TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret             = SLIM_E_OK;
    slim_int    max_argc        = 0;
    slim_int    track_index     = 0;
    NPError     status          = NPERR_GENERIC_ERROR;
    slim_opaque instance_id     = slim_nil;

    NF_ENTRY_DBG(("TrackList_getTextTrackObj"));

    max_argc = f_tracklist_plugin_methods[PLUGIN_METH_TEXTTRACK_OBJ].argc;
    if (IsValidMethInParams(instance, max_argc, in_argc, in_argv, out_result))
    {
        track_index = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
        NF_DBG(("TrackList_getTextTrackObj: instance[%p] argc[%d] argv[%s]",
                instance,in_argc,(char *)in_argv[0]));
        instance_id = SetCompIndexForInstanceId(track_index);
        status = NFPLUGIN_NewNdcObject(instance, f_text_track_prop, TEXTTRACK_PROP_MAX, NULL,0,
                                       instance_id, NFPLUGIN_NDCDeleteCallback, out_result);
        /*On success return, out_result's fType should be SLIM_NDC_VALUE_TYPE_OBJECT */
        NF_DBG(("TrackList_getTextTrackObj: status[%d] instance_id[0x%x], out_result->fObj[%p]",
                status, (slim_int)instance_id, out_result->uObject.fObject));
        if (NPERR_NO_ERROR != status)
        {
            out_result->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    else if(out_result)
    {
        out_result->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
    }
    NF_DBG(("TrackList_getTextTrackObj: ret[%d]", ret));
    NF_EXIT_DBG(("TrackList_getTextTrackObj"));
    return ret;
}


/***************************************************************************************
*                            Internal Function
***************************************************************************************/

static STATUS DispatchEventToJs(void)
{
    slim_int nfp_status = SLIM_E_GENERIC;
    STATUS   ret        = STATUS_CONTINUE;

    if(f_tracklist.plugin.instance)
    {
        nfp_status = APA_DispatchEvent(f_tracklist.plugin.instance, &(f_tracklist.plugin.onstate_event), NULL, 0);

        if (SLIM_E_OK != nfp_status)
        {
            NF_ERROR_DBG(("DispatchEventToJs: APA_DispatchEvent failed, nfp_status[%d]", nfp_status));
        }

        ret = OK;  // Return OK since event consumed
    }
    else
    {
        NF_ERROR_DBG(("DispatchEventToJs: failed, f_tracklist.plugin.instance[%p],",f_tracklist.plugin.instance));
    }
    return ret;
}

static BOOLEAN StrCmp(UBYTE *string1, UBYTE *string2)
{
    BOOLEAN is_same = FALSE;
    APIStrCmp(string1, string2, &is_same);
    return (is_same);
}

static STATUS SendTracklistUpdateReqToJS(void)
{
    STATUS ret  = STATUS_CONTINUE;

    NF_DBG(("SendTracklistUpdateReqToJS: onstate_event[%d] is_track_initialized[%d]",
        f_tracklist.onstate_event, f_tracklist.is_track_initialized));

    if ((REGISTERED == f_tracklist.onstate_event) && (FALSE == f_tracklist.is_track_initialized))  /* Ensure that JS ready to receive event */
    {
        ret = DispatchEventToJs();
    }
    return ret;
}

static slim_opaque SetCompIndexForInstanceId(slim_int comp_index)
{
    slim_word instance_id = 0;

    instance_id = f_player_inst_counter | ((slim_word)comp_index & COMP_INDEX_MASK);
    NF_DBG(("SetCompIndexForInstanceId: instance_id[0x%x]",(slim_int)instance_id));

    return (slim_opaque)instance_id;
}

static LONG  GetCompIndexFromInstanceId(LONG instance_id)
{
    LONG comp_index = -1L;

    if ( (GET_INST_COUNT(instance_id) == f_player_inst_counter) )
    {
        comp_index = GET_COMP_INDEX(instance_id);
    }
    NF_DBG(("GetCompIndexFromInstanceId: comp_index[0x%lx]",comp_index));
    return comp_index;
}

static void CountPlayerInstance(void)
{
    f_player_inst_counter += INST_INCR_DELTA;
    if(f_player_inst_counter < INST_INCR_DELTA)
    {
        /*Reset the counter */
        f_player_inst_counter = INST_INCR_DELTA;
    }
    NF_DBG(("CountPlayerInstance: instance_id[0x%x]",f_player_inst_counter));
}

static STATUS HandlePlayerState(NF_MP_STATE nf_mp_play_state)
{
    STATUS status = STATUS_CONTINUE;
    NF_DBG(("HandlePlayerState: play_state[%d]", nf_mp_play_state));
    switch(nf_mp_play_state)
    {
        case NF_MP_STATE_CONNECTING:
        {
            CountPlayerInstance();
        }
        break;

        case NF_MP_STATE_PLAYING:
        case NF_MP_STATE_ERROR:
        {
            /* Send event to update tracklist but once for all the above */
            status = SendTracklistUpdateReqToJS();
            break;
        }

        default:
        {
            NF_DBG(("HandlePlayerState: not handled !!"));
            break;
        }
    }
    return status;
}

static BOOLEAN IsValidPropInParams(NPP instance, TNDCObjectInfo *in_obj,
       TNDCPropInfo *in_info, TNDCValue *out_value, slim_int  prop_id )
{
    BOOLEAN ret = FALSE;
    NF_PARAM_DBG(("IsValidPropInParams: instance[%p], obj[%p], info[%p], out_value[%p] prop_id[%d]",
                  instance, in_obj, in_info, out_value, prop_id));

    if((slim_nil != instance) && (slim_nil != out_value) && (slim_nil != in_obj)
        && ( slim_nil != in_info) && (slim_int)in_info->fUserData == prop_id )
    {
        ret = TRUE;
        NF_DBG(("IsValidPropInParams: in_obj->fUserData[0x%x]",(int)in_obj->fUserData));
    }
    else if(out_value)
    {
        /* Default out_value for properties are set to null */
        out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
    }
    NF_DBG(("IsValidMethInParams: ret[%d]",ret));
    return ret;
}

static BOOLEAN IsValidSetPropInParams(NPP instance, TNDCObjectInfo *in_obj,
       TNDCPropInfo *in_info, slim_char *in_value, slim_int  prop_id )
{
    BOOLEAN ret = FALSE;
    NF_PARAM_DBG(("IsValidSetPropInParams: instance[%p], obj[%p], info[%p], in_value[%p] prop_id[%d]",
                  instance, in_obj, in_info, in_value, prop_id));

    if((slim_nil != instance) && (slim_nil != in_value) && (slim_nil != in_obj)
        && ( slim_nil != in_info) && (slim_int)in_info->fUserData == prop_id )
    {
        ret = TRUE;
        NF_DBG(("IsValidSetPropInParams: in_obj->fUserData[0x%x]",(int)in_obj->fUserData));
    }

    NF_DBG(("IsValidSetPropInParams: ret[%d]",ret));
    return ret;
}
static BOOLEAN IsValidMethInParams(NPP instance, slim_int in_max_argc,
       slim_int in_argc, slim_char **in_argv, TNDCValue *out_result )
{
    BOOLEAN ret = FALSE;
    NF_PARAM_DBG(("IsValidMethInParams: instance[%p], out_result[%p]",
                  instance, out_result));
    if ((slim_nil != instance) && (slim_nil != out_result))
    {
        if (TRUE == NFPLUGIN_IsValidJsParams(in_max_argc, in_argc, in_argv))
        {
            ret = TRUE;
        }
    }
    NF_DBG(("IsValidMethInParams: ret[%d]",ret));
    return ret;
}

static slim_int GetTrackId(TNDCObjectInfo *in_obj, TNDCValue *out_value,
       AVCOMP_TYPE in_avtype)
{
    slim_int    ret             = SLIM_E_OK;
    int         status          = ERROR;
    TString     result          = slim_nil;
    LONG        comp_index      = 0;
    UBYTE comp_id[AVCOMP_ID_MAX_LEN]={0};

    comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
    NF_DBG(("GetTrackId: comp_index[%ld] avtype[%d]", comp_index, in_avtype));
    if(IsValidTrackIndex(comp_index))
    {
        status = NFAVCOMP_GetComponentID(in_avtype, comp_index, comp_id, AVCOMP_ID_MAX_LEN);
        NF_DBG(("GetTrackId: status[%d], comp_id[%s]", status, comp_id));
        if(OK == status)
        {
            result = String_NewCS(SLIM_C(comp_id));
        }
        else
        {
            result= String_NewCS(SLIM_T(EMPTY_STRING));
        }
    }
    if(result)
    {
        out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_value->uString.fString = result;
    }
    else
    {
        out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
    }
    NF_DBG(("GetTrackId: ret[%d]", ret));
    return ret;
}

static slim_int GetTrackLanguage( TNDCObjectInfo *in_obj, TNDCValue *out_value,
       AVCOMP_TYPE in_avtype)
{
    slim_int    ret             = SLIM_E_OK;
    int         status          = ERROR;
    LONG        comp_index      = 0;
    TString     result          = slim_nil;
    UBYTE language[NF_AVCOMP_LANGUAGE_STR_LEN]={0};

    comp_index = GetCompIndexFromInstanceId((LONG)in_obj->fUserData);
    NF_DBG(("GetTrackLanguage: comp_index[%ld] avtype[%d]",comp_index, in_avtype));
    if(IsValidTrackIndex(comp_index))
    {
        status = NFAVCOMP_GetComponentLanguage(in_avtype, comp_index, language);
        NF_DBG(("GetTrackLanguage: status[%d], language[%s]",status, language));
        if(OK == status)
        {
            result = String_NewCS(SLIM_C(language));
        }
        else
        {
            result = String_NewCS(SLIM_T(EMPTY_STRING));
        }
    }
    if(result)
    {
        out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_value->uString.fString = result;
    }
    else
    {
        out_value->uNull.fType  = SLIM_NDC_VALUE_TYPE_NULL;
    }

    NF_DBG(("GetTrackLanguage: ret[%d]", ret));
    return ret;
}
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */
#endif /* SLIM_CONFIG_USE_MEDIA */

