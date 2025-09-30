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
*  Task/Module Name    :  Netfront Plugin - HTTP Player
*  File Name           :  nfp_player.c
*  Author              :  Manmohan D
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"

#if API >= 40
#include "xtvtypes.h"
#endif /* API */
#include "xtv1_037.h"

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apigfx.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

#include "appmgr.h"
#include "api_dvci.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine*/
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

#include "appip.h"
#include "ip.h"
#include "player.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)

#include "nfplugin.h"
#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "nfpeerhandler.h"
#include "nfvideo.h"
#include "netfrontmemory.h"
#include "nfavcomp.h"
#include "nfp_utility.h"
#include "nffile.h"
#include "nfplayerinfo.h"
#include "netfrontdebug.h"


#define NFPLAYER_PLUGIN_VERSION                 (0)
#define NFPLAYER_VIDEO_WINDOW_TIME_OUT          (500)

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif /* NF_DEBUG */

#define CORE_ILLEGAL_HANDLE         (0xFFFFFFFF)

#define ON_PLAY_POSITION_CHANGED    ("onPlayPositionChanged")
#define ON_PLAY_SPEED_CHANGED       ("onPlaySpeedChanged")
#define ON_PLAY_STATE_CHANGED       ("onPlayStateChange")
#define ON_FULLSCREEN_CHANGED       ("onFullScreenChange")

#define AUDIO_ONLY_MIME_TYPE        ("application/x-nds-mpeg-audio")

typedef enum _NF_PLAYER_ERROR
{
    NF_PLAYER_ERROR_FORMAT_NOT_SUPPORTED = 0,
    NF_PLAYER_ERROR_CANNOTCONNECT_OR_CONNECTIONLOST = 1,
    NF_PLAYER_ERROR_UNIDENTIFIED = 2,
    NF_PLAYER_ERROR_INSUFFICIENT_RESOURCES = 3,
    NF_PLAYER_ERROR_CONTENT_CORRUPT_OR_INVALID = 4,
    NF_PLAYER_ERROR_CONTENT_NOT_AVAILABLE = 5,
    NF_PLAYER_ERROR_CONTENT_NOT_AVAILABLE_AT_POSITION = 6,
    NF_PLAYER_ERROR_NONE = 1000,
    NF_PLAYER_ERROR_MAX

} NF_PLAYER_ERROR;

typedef enum _NF_PLAYER_STATE
{
    NF_PLAYER_STATE_STOPPED = 0,
    NF_PLAYER_STATE_PLAYING = 1,
    NF_PLAYER_STATE_PAUSED = 2,
    NF_PLAYER_STATE_CONNECTING = 3,
    NF_PLAYER_STATE_BUFFERING = 4,
    NF_PLAYER_STATE_FINISHED = 5,
    NF_PLAYER_STATE_ERROR = 6,
    NF_PLAYER_STATE_NONE = 7,
} NF_PLAYER_STATE;

typedef enum _NF_PLAYER_METHOD
{
    NF_PLAYER_METHOD_SET_SOURCE,
    NF_PLAYER_METHOD_PLAY,
    NF_PLAYER_METHOD_SEEK,
    NF_PLAYER_METHOD_STOP,
    NF_PLAYER_METHOD_SET_FULL_SCREEN,
    NF_PLAYER_METHOD_GET_COMPONENTS,
    NF_PLAYER_METHOD_GET_CURRENT_ACTIVE_COMPONENTS,
    NF_PLAYER_METHOD_SELECT_COMPONENT,
    NF_PLAYER_METHOD_UNSELECT_COMPONENT,
    NF_PLAYER_METHOD_MAX

}NF_PLAYER_METHOD;

typedef enum _NF_PLAYER_PROP
{
    NF_PLAYER_PROP_ERROR,
    NF_PLAYER_PROP_PLAY_STATE,
    NF_PLAYER_PROP_PLAY_POSITION,
    NF_PLAYER_PROP_PLAY_TIME,
    NF_PLAYER_PROP_MAX

}NF_PLAYER_PROP;

static NPP              f_npp_instance      = slim_nil;
static PLAYER_INSTANCE  f_player_instance   = NULL;
static PLAYER_PARAMETER f_player_param      = {0};

static TNDCEventListener f_onPlayStateChange     = {0};
static TNDCEventListener f_onFullScreenChange    = {0};
static TNDCEventListener f_onPlayPositionChanged = {0};
static TNDCEventListener f_onPlaySpeedChanged    = {0};

static NF_PLAYER_ERROR ConvertErrorState(ULONG error);
static void SendPlayerErrorEvent(void);
static void SendFullScreenChangeEvent(void);
static void DispatchPlayerEvent(void *user_data, PLAYER_UPDATE player_update);
static void DeletePlayerEventListeners(void);
static slim_int DispatchEvent(NPP instance, TNDCEventListener *in_listener, slim_int *event);
static NF_PLAYER_STATE ConvertPlayState(APP_PLAYER_STATE player_state);
static void GetVideoBounds(NPP instance, TRect *viewarea_rect);
static UBYTE* GetMimeType(int16 argc, char** argn, char** argv);

static slim_int NFPlayer_SetSource(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int NFPlayer_Play(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int NFPlayer_Seek(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int NFPlayer_Stop(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int NFPlayer_SetFullScreen(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);

static slim_int NFPlayer_Error(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int NFPlayer_PlayState(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int NFPlayer_PlayPosition(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int NFPlayer_PlayDuration(NPP instance, TNDCObjectInfo *in_obj,
    TNDCPropInfo *in_info, TNDCValue *out_value);


static NF_PLUGIN_METH_FORMAT f_player_meth[] =
{
    {(const BYTE*)"setSource",                  NF_PLAYER_METHOD_SET_SOURCE,                    NFPlayer_SetSource},
    {(const BYTE*)"play",                       NF_PLAYER_METHOD_PLAY,                          NFPlayer_Play},
    {(const BYTE*)"seek",                       NF_PLAYER_METHOD_SEEK,                          NFPlayer_Seek},
    {(const BYTE*)"stop",                       NF_PLAYER_METHOD_STOP,                          NFPlayer_Stop},
    {(const BYTE*)"setFullScreen",              NF_PLAYER_METHOD_SET_FULL_SCREEN,               NFPlayer_SetFullScreen},
    {(const BYTE*)"getComponents",              NF_PLAYER_METHOD_GET_COMPONENTS,                NFUtility_GetComponents},
    {(const BYTE*)"getCurrentActiveComponents", NF_PLAYER_METHOD_GET_CURRENT_ACTIVE_COMPONENTS, NFUtility_GetCurrentActiveComponents},
    {(const BYTE*)"selectComponent",            NF_PLAYER_METHOD_SELECT_COMPONENT,              NFUtility_SelectComponent},
    {(const BYTE*)"unselectComponent",          NF_PLAYER_METHOD_UNSELECT_COMPONENT,            NFUtility_UnselectComponent}
};

static NF_PLUGIN_PROP_FORMAT f_player_prop[] =
{
    {(const BYTE*)"error",          NF_PLAYER_PROP_ERROR,           NFPlayer_Error,         NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"playState",      NF_PLAYER_PROP_PLAY_STATE,      NFPlayer_PlayState,     NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"playPosition",   NF_PLAYER_PROP_PLAY_POSITION,   NFPlayer_PlayPosition,  NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"playTime",       NF_PLAYER_PROP_PLAY_TIME,       NFPlayer_PlayDuration,  NFPLUGIN_DummySetterProperty},

};

/*****************************************************************************
*
* Function Name :   NFPlayer_InitializeClass
* Description   :   initialize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :   slim_bool
*                    slim_true : if init is succesful
*                    slim_false: if init fails
*
*****************************************************************************/
static slim_bool
NFPlayer_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("NFPlayer_InitializeClass"));

    NF_EXIT_DBG(("NFPlayer_InitializeClass"));
    return slim_true;
}

/*****************************************************************************
*
* Function Name :   NFPlayer_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :   slim_bool
*                    slim_true : if finalization is succesful
*                    slim_false: if finalization fails
*
*****************************************************************************/
static void
NFPlayer_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("NFPlayer_FinalizeClass"));

    NF_EXIT_DBG(("NFPlayer_FinalizeClass"));
}

/*****************************************************************************
*
* Function Name :   NFPlayer_New
* Description   :   This method is called when html page creates the NFPlayer plugin
* Parameters    :   in- NPMIMEType : mime type
*                   in- NPP : instance of plugin
*                   in- uint16 mode: mode of plugin
*                   in- int16 argc: number of attributes in object tag
*                   in- char* argn[]: attribute name.
*                   in- char* argv[]: value of attributes.
*                   in- NPSavedData* : inforamtion needs to save
* Changes       :
* Returns       :   NPError : Error value suggest failure in creation of object
*                             while NPERR_NO_ERROR suggest object created successfully
*
*
*****************************************************************************/
static NPError
NFPlayer_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
    NF_PLAYER_CONTENT_TYPE player_content_type[] = NF_PLAYER_CONTENT_TYPE_MAP;
    STATUS status           = ERROR;
    NPError ret             = NPERR_NO_ERROR;
    UBYTE* plugin_mime_type = NULL;
    USHORT player_content_type_size = 0,
           string_length            = 0,
           content_index            = 0;
    BOOLEAN compare_result          = FALSE;
                        
    NF_ENTRY_DBG(("NFPlayer_New"));

    if (slim_nil != f_npp_instance)
    {
        NF_DBG(("NFPlayer_New: More than one instance is active"));
        DeletePlayerEventListeners();
    }
    else
    {
        f_player_instance = ENGAPIPlayerCreateInstance(&f_npp_instance, DispatchPlayerEvent);
    }
    
    if (NULL != f_player_instance)
    {
        status = ENGAPIPlayerClearSessionParameter(f_player_instance);
        NF_DBG(("NFPlayer_New: ENGAPIPlayerClearSessionParameter status:[%d]", status));
        player_content_type_size = sizeof(player_content_type)/sizeof(NF_PLAYER_CONTENT_TYPE);
        
        /* Setting the content type based on application mime type */
        if (player_content_type_size > 0)
        {
            plugin_mime_type = GetMimeType(argc, argn, argv);
            for (content_index = 0; content_index < player_content_type_size; content_index++)
            {
                if (NULL != player_content_type[content_index].plugin_mime_type)
                {
                    APIStrCmp((const UBYTE *)player_content_type[content_index].plugin_mime_type, (const UBYTE *)plugin_mime_type, &compare_result);
                    if (compare_result)
                    {
                        f_player_param.content_format.format = player_content_type[content_index].format;
                        NF_DBG(("NFPlayer_New: f_player_param.content_format.format:[%d]", f_player_param.content_format.format));
                        status = ENGAPIPlayerSetSessionParameter(f_player_instance, PLAYER_PARAM_TYPE_CONTENT_FORMAT, &f_player_param);
                        NF_DBG(("NFPlayer_New: ENGAPIPlayerSetSessionParameter - status[%d]", status));
                        break;
                    }
                }
                else
                {
                    NF_DBG(("NFPlayer_New: player_content_type[content_index].plugin_mime_type is NULL"));
                }
            }
        }
        else
        {
            /* CORE's default values will be used */
            NF_DBG(("NFPlayer_New: session parameter not set"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_New: ENGAPIPlayerCreateInstance failed, f_player_instance is NULL"));
    }

    f_npp_instance = instance;

#ifdef SLIM_CONFIG_DOM
    status = APIStrLen((UBYTE*)ON_PLAY_POSITION_CHANGED, &string_length);
    if (status == OK)
    {
        TNDCEventListener_Initialize(&f_onPlayPositionChanged, argc, argn, argv,
                                            SLIM_T(ON_PLAY_POSITION_CHANGED), string_length - 1);
    }

    status = APIStrLen((UBYTE*)ON_PLAY_SPEED_CHANGED, &string_length);
    if (status == OK)
    {
        TNDCEventListener_Initialize(&f_onPlaySpeedChanged, argc, argn, argv,
                                            SLIM_T(ON_PLAY_SPEED_CHANGED), string_length - 1);
    }

    status = APIStrLen((UBYTE*)ON_PLAY_STATE_CHANGED, &string_length);
    if (status == OK)
    {
        TNDCEventListener_Initialize(&f_onPlayStateChange, argc, argn, argv,
                                            SLIM_T(ON_PLAY_STATE_CHANGED), string_length - 1);
    }

    status = APIStrLen((UBYTE*)ON_FULLSCREEN_CHANGED, &string_length);
    if (status == OK)
    {
        TNDCEventListener_Initialize(&f_onFullScreenChange, argc, argn, argv,
                                            SLIM_T(ON_FULLSCREEN_CHANGED), string_length - 1);
    }
#endif /* SLIM_CONFIG_DOM */

    NFVIDEO_OpenWindow();

    NF_EXIT_DBG(("NFPlayer_New: return[%d]", ret));
    return ret;
}

/*****************************************************************************
*
* Function Name :   NFPlayer_Destroy
* Description   :   This method is called when NFPlayer plugin removed
* Parameters    :   in- NPP : instance of plugin
*                   in- NPSavedData**:  saved data to plug-in, need to remove.
*
* Changes       :
* Returns       :   NPError : Error value suggest failure in freeing the object
*                             while NPERR_NO_ERROR suggest object freed successfully
*
*
*****************************************************************************/
static NPError
NFPlayer_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("NFPlayer_Destroy"));

    if (instance == f_npp_instance)
    {
        ENGAPIPlayerDestroy(f_player_instance);
        f_player_instance = NULL;

        DeletePlayerEventListeners();
        f_npp_instance = slim_nil;
    }
    else
    {
        NF_DBG(("NFPlayer_Destroy: Action not taken, more instance are created"));
    }

    NFVIDEO_CloseWindow();

    NF_EXIT_DBG(("NFPlayer_Destroy: return[%d]", ret));
    return ret;
}

/*****************************************************************************
*
* Function Name :   NFPlayer_SetWindow
* Description   :   This method set the location of plugin in html page
* Parameters    :   in- NPP : instance of plugin
*                   in- NPWindow*:  Window information.
*
* Changes       :
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/
static NPError
NFPlayer_SetWindow(NPP instance, NPWindow* window)
{
    NPError nfp_error     = NPERR_INVALID_INSTANCE_ERROR;
    TRect   rect          = {0},
            viewarea_rect = {0};
    STATUS  status        = ERROR;

    if (slim_nil != instance)
    {
        if (slim_true == APA_GetWindowRect(instance, &rect))
        {
            nfp_error = NPERR_NO_ERROR;
            NF_DBG(("NFPlayer_SetWindow: rect[%d %d %d %d] window[%ld %ld %ld %ld]",
                rect.fX, rect.fY, rect.fWidth, rect.fHeight,
                window->x, window->y, window->width, window->height));

            if (0 <= rect.fY)
            {
                GetVideoBounds(instance, &viewarea_rect);
                status = NFVIDEO_SetOutputWindow(&viewarea_rect);

                if (OK != status)
                {
                    NF_ERROR_DBG(("NFPlayer_SetWindow: NFVIDEO_SetOutputWindow failed, status[%d]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("NFPlayer_SetWindow: Invalid arg(s)"));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_SetWindow: instance is NULL"));
        nfp_error = NPERR_INVALID_INSTANCE_ERROR;
    }

    NF_DBG(("NFPlayer_SetWindow: nfp_error[%d]", nfp_error));
    return(nfp_error);
}

/*****************************************************************************
*
* Function Name :   NFPlayer_HandleEvent
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- NPP : instance of plugin
*                   in- void*:  event .
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handle the event
*                       slim_false: if unable to handle
*
*
*
*****************************************************************************/
static int16
NFPlayer_HandleEvent(NPP instance, void* event)
{
    TAWSEvent *aws_event    = (TAWSEvent*)event;
    TRect     viewarea_rect = {0};

    if (slim_nil != instance)
    {
        if (NULL != aws_event)
        {
            switch (aws_event->fType)
            {
                case SLIM_EVENT_PAINT:
                {
                    NF_DBG(("NFPlayer_HandleEvent: SLIM_EVENT_PAINT"));

                    GetVideoBounds(instance, &viewarea_rect);
                    NFVIDEO_ClearRect(&viewarea_rect, &aws_event->fRect);
                }
                break;

                default:
                break;
            }
        }
        else
        {
            NF_ERROR_DBG(("NFPlayer_HandleEvent: aws_event is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_HandleEvent: instance is NULL"));
    }

    return(slim_true);
}

static slim_int NFPlayer_SetSource(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    SOURCE_DATA source_data     = {0};
    STATUS      status          = ERROR;
    TURLString  url_str;
    UBYTE       *data_url       = NULL,
                *pane_url       = NULL,
                *org_url        = NULL;
    BOOLEAN     is_relative     = FALSE;
    USHORT      panel_url_size  = 0,
                org_url_size    = 0,
                data_url_size   = 0;

    NF_ENTRY_DBG(("NFPlayer_SetSource"));

    if ((in_argv[0] != NULL) && (in_argc == 1))
    {
        org_url = (UBYTE*)in_argv[0];

        APIStrLen(org_url, &org_url_size);

        NF_PARAM_DBG(("NFPlayer_SetSource: URL[%s]", org_url));

        if(NFFILE_IsAbsoluteSrcURL(org_url))
        {
            data_url = org_url;
        }
        else
        {
#ifdef STB_PATCHES_CLEAN_URL
            url_str = APA_SafePaneURL(instance);
#else
            url_str = APA_PaneURL(instance);
#endif /* STB_PATCHES_CLEAN_URL */

            pane_url = (UBYTE *) TURLString_Lock(url_str);

            if(NULL != pane_url)
            {
                APIStrLen(pane_url, &panel_url_size);
                data_url_size = panel_url_size + org_url_size;

                data_url = (UBYTE*) NFMEM_Malloc(data_url_size);

                if(NULL != data_url)
                {
                    memset(data_url, 0, data_url_size);

                    status = NFFILE_CreateAbsoluteSrcURL(data_url, data_url_size, org_url, pane_url);
                    NF_DBG(("NFPlayer_SetSource: NFFILE_CreateAbsoluteSrcURL - status[%d]", status));
                    is_relative = TRUE;
                }
                else
                {
                    NF_ERROR_DBG(("NFPlayer_SetSource: Memory Allocation failed for data_url"));
                }
            }
            else
            {
                NF_ERROR_DBG(("NFPlayer_SetSource: pane_url is NULL"));
            }

            TURLString_Unlock(url_str);
        }

        if(NULL != f_player_instance)
        {
            source_data.data.url = data_url;
            source_data.type     = PLAYER_SOURCE_TYPE_URL;

            status = ENGAPIPlayerSetSource(f_player_instance, &source_data);
            NF_DBG(("NFPlayer_SetSource: ENGAPIPlayerSetSource returned Status[0x%x]", status));

            /* Reset the subtitle state to the user setting, before each play back start */
            NFAVCOMP_RestoreUserState();
        }
        else
        {
            NF_ERROR_DBG(("NFPlayer_SetSource: f_player_instance is NULL"));
        }

        if(NULL != data_url && TRUE == is_relative)
        {
            NFMEM_Free(data_url);
            data_url = NULL;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_SetSource: in_argc[%d], in_argv[%p]", in_argc, in_argv[0]));
    }

    NF_EXIT_DBG(("NFPlayer_SetSource"));

    return SLIM_E_OK;
}

static slim_int NFPlayer_Play(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    ULONG play_speed = 0;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFPlayer_Play"));

    if ((in_argv[0] != NULL) && (in_argc == 1))
    {
        play_speed = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);

        if (f_player_instance != NULL)
        {
            status = ENGAPIPlayerPlay(f_player_instance, play_speed, 1);
            NF_DBG(("NFPlayer_Play: ENGAPIPlayerPlay returned Status[0x%x]", status));
        }
        else
        {
            NF_ERROR_DBG(("NFPlayer_Play: f_player_instance is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_Play: in_argc[%d], in_argv[%p]", in_argc, in_argv[0]));
    }

    if (status != OK)
    {
        NF_ERROR_DBG(("NFPlayer_Play: Unable to start play - Send notification"));
        SendPlayerErrorEvent();
    }

    NF_EXIT_DBG(("NFPlayer_Play"));
    return SLIM_E_OK;
}


static slim_int NFPlayer_Seek(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    ULONG seek_pos = 0;

    NF_ENTRY_DBG(("NFPlayer_Seek"));
    if ((in_argv[0] != NULL) && (in_argc == 1))
    {
        seek_pos = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
        if (f_player_instance != NULL)
        {
            status = ENGAPIPlayerSeek(f_player_instance, seek_pos, SEEK_POS_SET);
        }
        else
        {
            NF_ERROR_DBG(("NFPlayer_Seek: f_player_instance is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_Seek: in_argc[%d], in_argv[%p]", in_argc, in_argv[0]));
    }

    if (status != OK)
    {
        NF_ERROR_DBG(("NFPlayer_Seek: Unable to do seek - Send notification"));
        SendPlayerErrorEvent();
    }

    NF_EXIT_DBG(("NFPlayer_Seek"));
    return SLIM_E_OK;
}


static slim_int NFPlayer_Stop(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFPlayer_Stop"));
    if (f_player_instance != NULL)
    {
        status = ENGAPIPlayerStop(f_player_instance);
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_Stop: f_player_instance is NULL"));
    }

    if (status != OK)
    {
        NF_ERROR_DBG(("NFPlayer_Play: Unable to stop - Send notification"));
        SendPlayerErrorEvent();
    }

    NF_EXIT_DBG(("NFPlayer_Stop"));
    return SLIM_E_OK;
}

static slim_int NFPlayer_SetFullScreen(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    BOOLEAN is_full_screen = FALSE;

    NF_ENTRY_DBG(("NFPlayer_SetFullScreen"));

    if ((in_argv[0] != NULL) && (in_argc == 1))
    {
        is_full_screen = !(slim_strcmp((slim_char*)in_argv[0], (slim_char*)"true"));
        NF_DBG(("NFPlayer_SetFullScreen: is_full_screen[%d]", is_full_screen));
        status = NFVIDEO_SetFullScreen(is_full_screen);
        if (OK == status)
        {
            SendFullScreenChangeEvent();
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_SetFullScreen: in_argc[%d], in_argv[%p]", in_argc, in_argv[0]));
    }

    NF_EXIT_DBG(("NFPlayer_SetFullScreen"));
    return SLIM_E_OK;
}

static slim_int
NFPlayer_PlayPosition(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_GENERIC;
    ULONG play_position = 0;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFPlayer_PlayPosition"));

    if ( (NULL != f_player_instance) && (NULL != out_value))
    {
        ret = SLIM_E_OK;
        status = ENGAPIPlayerGetPosition(f_player_instance, &play_position);
        NF_DBG(("NFPlayer_PlayPosition: ENGAPIPlayerGetPosition returned Status[0x%x]", status));
        if (OK == status)
        {
            out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_value->uInt.fInt  = play_position;
        }
        else
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_PlayPosition: NULL arg(s), f_player_instance[%p] out_value[%p]",
            f_player_instance, out_value));
    }

    NF_EXIT_DBG(("NFPlayer_PlayPosition: return[%d]", ret));
    return SLIM_E_OK;
}

static slim_int
NFPlayer_PlayDuration(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_GENERIC;
    ULONG play_duration = 0;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFPlayer_PlayDuration"));

    if ( (NULL != f_player_instance) && (NULL != out_value))
    {
        ret = SLIM_E_OK;
        status = ENGAPIPlayerGetDuration(f_player_instance, &play_duration);
        NF_DBG(("NFPlayer_PlayDuration: ENGAPIPlayerGetDuration returned status [0x%x]", status));
        if (OK == status)
        {
            out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_value->uInt.fInt  = play_duration;
        }
        else
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_PlayDuration: NULL arg(s), f_player_instance[%p] out_value[%p]",
            f_player_instance, out_value));
    }

    NF_EXIT_DBG(("NFPlayer_PlayDuration: return[%d]", ret));
    return SLIM_E_OK;
}

static slim_int
NFPlayer_Error(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_GENERIC;
    ULONG error = NOT_OK;
    NF_PLAYER_ERROR player_error = NF_PLAYER_ERROR_NONE;

    NF_ENTRY_DBG(("NFPlayer_Error"));
    if (f_player_instance != NULL)
    {
        ret = SLIM_E_OK;
        error = ENGAPIPlayerGetError(f_player_instance);
        player_error = ConvertErrorState(error);
        out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_value->uInt.fInt  = player_error;
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_Error: f_player_instance is NULL"));
    }

    NF_EXIT_DBG(("NFPlayer_Error: return[%d]", ret));
    return SLIM_E_OK;
}

static slim_int
NFPlayer_PlayState(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int ret  = SLIM_E_GENERIC;
    APP_PLAYER_STATE player_state = APP_PLAYER_STATE_STOPPED;
    NF_PLAYER_STATE nfp_state = NF_PLAYER_STATE_STOPPED;

    NF_ENTRY_DBG(("NFPlayer_PlayState"));
    if (f_player_instance != NULL)
    {
        ret = SLIM_E_OK;
        player_state = ENGAPIPlayerGetState(f_player_instance);
        nfp_state = ConvertPlayState(player_state);
        out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_value->uInt.fInt  = nfp_state;
    }
    else
    {
        NF_ERROR_DBG(("NFPlayer_PlayState: f_player_instance is NULL"));
    }

    NF_EXIT_DBG(("NFPlayer_PlayState: return[%d]", ret));
    return SLIM_E_OK;
}
/*****************************************************************************
*
* Function Name :   NFPlayer_GetValue
* Description   :   This method used to register plugin-object with netfront
* Parameters    :   in- NPP : instance of plugin
*                   in- NPPVariable:  plugin variable.
*                   out-void *ret_value:  return value
*
* Changes       :
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/
static NPError
NFPlayer_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
    slim_int    meth_index     =   0;
    slim_int    meth_size       =   0;
    slim_int    prop_index     =   0;
    slim_int    prop_size       =   0;

    TNDCObjectInfo player_object;
    TNDCMethodInfo player_method[NF_PLAYER_METHOD_MAX];
    TNDCPropInfo player_prop[NF_PLAYER_PROP_MAX];
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("NFPlayer_GetValue"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(player_method, 0, sizeof(player_method));
        meth_size = sizeof(f_player_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

        for(meth_index = 0; (meth_index < meth_size) && (meth_index < NF_PLAYER_METHOD_MAX); meth_index++)
        {
            player_method[meth_index].fMethodName = SLIM_T(f_player_meth[meth_index].meth_name);
            player_method[meth_index].fMethodProc = f_player_meth[meth_index].fptr;
            player_method[meth_index].fUserData   = (slim_opaque)f_player_meth[meth_index].meth_id;

        }

        slim_memset(player_prop, 0, sizeof(player_prop));
        prop_size = sizeof(f_player_prop)/sizeof(NF_PLUGIN_PROP_FORMAT);

        for(prop_index = 0; (prop_index < prop_size) && (prop_index < NF_PLAYER_PROP_MAX); prop_index++)
        {
            player_prop[prop_index].fPropName   = SLIM_T(f_player_prop[prop_index].prop_name);
            player_prop[prop_index].fGetterProc = f_player_prop[prop_index].fgetter;
            player_prop[prop_index].fSetterProc = f_player_prop[prop_index].fsetter;
            player_prop[prop_index].fUserData   = (slim_opaque)f_player_prop[prop_index].prop_id;
        }


        slim_memset(&player_object, 0, sizeof(player_object));

        player_object.fMethods    = SLIM_ARRAYSIZE(player_method);
        player_object.fMethodList = player_method;
        player_object.fUserData   = (slim_opaque)(NF_PLUGIN_PLAYER);

        player_object.fProps      = SLIM_ARRAYSIZE(player_prop);
        player_object.fPropList   = player_prop;

        err = NFWRAP_APA_RegisterNDCObject(instance, &player_object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        err = NPERR_GENERIC_ERROR;
    }

    NF_EXIT_DBG(("NFPlayer_GetValue : err: %d", err));
    return err;
}

static NF_PLAYER_ERROR ConvertErrorState(ULONG error)
{
    NF_PLAYER_ERROR player_error = NF_PLAYER_ERROR_UNIDENTIFIED;

    switch (error)
    {
        case ILLEGAL_FEATURE:
        case FEATURE_NOT_SUPPORTED:
        case FEATURE_NOT_IMPLEMENTED:
        case IP_PLAYER_PROGRAM_UNAVAILABLE:
        {
            player_error = NF_PLAYER_ERROR_FORMAT_NOT_SUPPORTED;
        }
        break;

        case IP_PLAYER_HTTP_BAD_SYNTAX:
        case IP_PLAYER_HTTP_SERVER_ERROR:
        case IP_PLAYER_HTTP_NETWORK_DOWN:
        case IP_PLAYER_HTTP_REQUEST_TIMED_OUT:
        case IP_PLAYER_HTTP_CONNECTION_FAILED:
        case IP_PLAYER_HTTP_CONNECTION_REFUSED:
        case IP_PLAYER_HTTP_ACCESS_FORBIDDEN:
        case IP_PLAYER_HTTP_NAME_LOOKUP_FAILED:
        case IP_PLAYER_PROTOCOL_NOT_SUPPORTED:
        case IP_CONNECTIVITY_LOST:
        {
            player_error = NF_PLAYER_ERROR_CANNOTCONNECT_OR_CONNECTIONLOST;
        }
        break;

        case IP_PLAYER_MEMORY_ERROR:
        case IP_PLAYER_MAX_PLAYERS_CREATED:
        case IP_PLAYER_MAX_SESSIONS_CREATED:
        /*Core notifies the error IP_PLAYER_INTERN_ERROR for XCONN connection failure,
        it is considered as NF_PLAYER_ERROR_INSUFFICIENT_RESOURCES*/
        case IP_PLAYER_INTERN_ERROR:
        {
            player_error = NF_PLAYER_ERROR_INSUFFICIENT_RESOURCES;
        }
        break;

        case IP_PLAYER_HTTP_INVALID_URL:
        {
            player_error = NF_PLAYER_ERROR_CONTENT_CORRUPT_OR_INVALID;
        }
        break;

        case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
        {
            player_error = NF_PLAYER_ERROR_CONTENT_NOT_AVAILABLE;
        }
        break;

        case IP_PLAYER_HTTP_CONTENT_GONE:
        {
            player_error = NF_PLAYER_ERROR_CONTENT_NOT_AVAILABLE_AT_POSITION;
        }
        break;

        case OK:
        case IP_PLAYER_HTTP_OK:
        case IP_PLAYER_HTTP_OBJECT_REDIRECTED:
        {
            player_error = NF_PLAYER_ERROR_NONE;
        }
        break;

        case IP_PLAYER_HTTP_ERROR_UNSPECIFIED:
        case IP_PLAYER_HTTP_ERROR_UNKNOWN:
        case IP_PLAYER_HTTP_INTERNAL_ERROR:
        case IP_PLAYER_ERROR:
        case IP_PLAYER_SOCKET_ERROR:
        case IP_PLAYER_CRITICAL_ERROR:
        case IP_PLAYER_INVALID_SESSION:
        case IP_PLAYER_INVALID_CLIENT_HANDLE:
        case IP_PLAYER_CLIENT_CREATE_FAILURE:
        case IP_PLAYER_SVM_INTERN_ERROR:
        case IP_PLAYER_CLOSE_FAILURE:
        case ILLEGAL_PARAMETER:
        case CORE_ILLEGAL_HANDLE:
        default:
        {
            player_error = NF_PLAYER_ERROR_UNIDENTIFIED;
        }
        break;
    }

    return player_error;
}

static NF_PLAYER_STATE ConvertPlayState(APP_PLAYER_STATE player_state)
{
    NF_PLAYER_STATE nf_player_state = NF_PLAYER_STATE_NONE;

    switch(player_state)
    {
        case APP_PLAYER_STATE_PLAYING:
            nf_player_state = NF_PLAYER_STATE_PLAYING;
            break;
        case APP_PLAYER_STATE_PAUSED:
            nf_player_state = NF_PLAYER_STATE_PAUSED;
            break;
        case APP_PLAYER_STATE_CONNECTING:
            nf_player_state = NF_PLAYER_STATE_CONNECTING;
            break;
        case APP_PLAYER_STATE_BUFFERING:
            nf_player_state = NF_PLAYER_STATE_BUFFERING;
            break;
        case APP_PLAYER_STATE_FINISHED:
            nf_player_state = NF_PLAYER_STATE_FINISHED;
            break;
        case APP_PLAYER_STATE_BEGINNING:
            /* Check with HbbTV states on how to give this state */
            nf_player_state = NF_PLAYER_STATE_PAUSED;
            break;
        case APP_PLAYER_STATE_STOPPED:
            nf_player_state = NF_PLAYER_STATE_STOPPED;
            break;
        case APP_PLAYER_STATE_ERROR:
            nf_player_state = NF_PLAYER_STATE_ERROR;
            break;
        default:
            break;
    }

    return nf_player_state;
}

static void SendPlayerErrorEvent(void)
{
    ITV_STATE_CHANGE state_change = {0};
    STATUS status = ERROR;

    memset(&state_change, 0, sizeof(ITV_STATE_CHANGE));
    state_change.instance = (void*)f_npp_instance;
    state_change.plugin_type = NF_LEGACY_TYPE;

    status = ENGAPISystemSendSelfEvent(AP_EV_ITV_STATE_CHANGE, (void*)&state_change, sizeof(ITV_STATE_CHANGE));
    NF_DBG(("SendPlayerErrorEvent: ENGAPISystemSendSelfEvent() return status[0x%x]", status));
}

STATUS PLAYER_StateChangeEvent(ITV_STATE_CHANGE *state_change)
{
    if (NULL != state_change)
    {
        if (slim_nil != f_npp_instance)
        {
            DispatchPlayerEvent(f_npp_instance, PLAYER_UPDATE_STATE_CHANGE);
        }
    }
    else
    {
        NF_ERROR_DBG(("PLAYER_StateChangeEvent: state_change is NULL"));
    }

    return(OK);
}

static void SendFullScreenChangeEvent(void)
{
    ITV_FULL_SCREEN_CHANGE full_screen_change = {0};
    STATUS status = ERROR;

    memset(&full_screen_change, 0, sizeof(ITV_FULL_SCREEN_CHANGE));
    full_screen_change.instance = (void*)f_npp_instance;

    status = ENGAPISystemSendSelfEvent(AP_EV_ITV_FULL_SCREEN_CHANGE, (void*)&full_screen_change, sizeof(ITV_FULL_SCREEN_CHANGE));
    NF_DBG(("SendFullScreenChangeEvent: ENGAPISystemSendSelfEvent() return status[0x%x]", status));
}

STATUS PLAYER_FullScreenChangeEvent(ITV_FULL_SCREEN_CHANGE *full_screen_change)
{
    if (NULL != full_screen_change)
    {
        if (slim_nil != f_npp_instance)
        {
            DispatchEvent(f_npp_instance, &f_onFullScreenChange, slim_nil);
        }
    }
    else
    {
        NF_ERROR_DBG(("PLAYER_FullScreenChangeEvent: full_screen_change is NULL"));
    }

    return(OK);
}

static void DispatchPlayerEvent(void *user_data, PLAYER_UPDATE player_update)
{
    slim_int ret = SLIM_E_GENERIC;
    STATUS status = STATUS_DEFER_DEFAULT;
    ULONG position = 0;
    APP_PLAYER_STATE state = APP_PLAYER_STATE_STOPPED;
    NF_PLAYER_STATE player_state = NF_PLAYER_STATE_NONE;
    NPP instance = slim_nil;
    SHORT speed_num = 0;
    USHORT speed_den = 0;

    NF_ENTRY_DBG(("DispatchPlayerEvent"));
    if (slim_nil != f_npp_instance)
    {
        instance = f_npp_instance;

        NF_DBG(("DispatchPlayerEvent: NFPLAYER_UPDATE[%d]", player_update));

        switch (player_update)
        {
            case PLAYER_UPDATE_STATE_CHANGE:
                if (f_player_instance != NULL)
                {
                    state = ENGAPIPlayerGetState(f_player_instance);
                    player_state = ConvertPlayState(state);
                    NF_DBG(("DispatchPlayerEvent: ConvertPlayState: state[%d]", player_state));
                    ret = DispatchEvent(instance, &f_onPlayStateChange, (slim_int*)&player_state);
                }
                else
                {
                    NF_ERROR_DBG(("DispatchPlayerEvent: f_player_instance is NULL"));
                }
            break;

            case PLAYER_UPDATE_SPEED_CHANGE:
                if (f_player_instance != NULL)
                {
                    status = ENGAPIPlayerGetSpeed(f_player_instance, &speed_num, &speed_den);
                    NF_DBG(("DispatchPlayerEvent: ENGAPIPlayerGetSpeed: speed_num[%d] speed_den[%d]", speed_num, speed_den));
                    if (status == OK)
                    {
                        ret = DispatchEvent(instance, &f_onPlaySpeedChanged, (slim_int*)&speed_num);
                    }
                }
                else
                {
                    NF_ERROR_DBG(("DispatchPlayerEvent: f_player_instance is NULL"));
                }
            break;

            case PLAYER_UPDATE_POS_CHANGE:
                if (f_player_instance != NULL)
                {
                    status = ENGAPIPlayerGetPosition(f_player_instance, (ULONG*)&position);
                    NF_DBG(("DispatchPlayerEvent: ENGAPIPlayerGetPosition: position[%ld]", position));
                    ret = DispatchEvent(instance, &f_onPlayPositionChanged, (slim_int*)&position);
                }
                else
                {
                    NF_ERROR_DBG(("DispatchPlayerEvent: f_player_instance is NULL"));
                }
            break;

            default:
                NF_DBG(("NFPLAYER_UPDATE[%d] is not supported", player_update));
            break;
        }
    }
    else
    {
        NF_ERROR_DBG(("DispatchPlayerEvent: f_npp_instance is NULL"));
    }

    NF_EXIT_DBG(("DispatchPlayerEvent ret[%d]", ret));
}

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterNFPlayer
* Description   :   Register the NFPlayer plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterNFPlayer(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterNFPlayer"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T(PLUGIN_NAME_HTTP_PLAYER));

        plugin_class.fDescription  = String_NewCS(SLIM_T("Plays video through HTTP Streaming"));
#if defined(NF_ENABLE_LEGACY_MIME_SUPPORT) && !defined(SLIM_CONFIG_USE_HBBTV)
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_HTTP_PLAYER_LEGACY));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_HTTP_PLAYER_LEGACY));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FOPENNAME_HTTP_PLAYER_LEGACY));
#else
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_HTTP_PLAYER));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_HTTP_PLAYER));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_HTTP_PLAYER));
#endif /* NF_ENABLE_LEGACY_MIME_SUPPORT && !SLIM_CONFIG_USE_HBBTV */

        plugin_class.fClassInitProc    = NFPlayer_InitializeClass;
        plugin_class.fClassFinProc     = NFPlayer_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = NFPLAYER_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = NFPlayer_New;
        plugin_class.fNPPFuncs.destroy   = NFPlayer_Destroy;
        plugin_class.fNPPFuncs.setwindow = NFPlayer_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = NFPlayer_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = NFPlayer_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
        && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }

    NF_EXIT_DBG(("NDS_NF_RegisterNFPlayer: return[%d]", ret));
    return ret;
}

static void DeletePlayerEventListeners(void)
{
#ifdef SLIM_CONFIG_DOM
    TNDCEventListener_Finalize(&f_onPlayPositionChanged);
    TNDCEventListener_Finalize(&f_onPlaySpeedChanged);
    TNDCEventListener_Finalize(&f_onPlayStateChange);
    TNDCEventListener_Finalize(&f_onFullScreenChange);
#endif /* SLIM_CONFIG_DOM */
}

static slim_int
DispatchEvent(NPP instance, TNDCEventListener *in_listener, slim_int *event)
{
    TString str;
    TStringFormatCookie cookie;
    NPError nperr;
    slim_bool b;
    slim_char* listener = NULL;

    if (!in_listener->fListenerString)
        return SLIM_E_GENERIC;

    str = String_NewSS(slim_nil, 0);
    if (!str)
        return SLIM_E_NOMEM;
    TString_ContinueFormat(str, &cookie, 0);
    /* javascript:listener(event) */
    b = TString_FormatSS(str, &cookie, SLIM_T("javascript:"), 11);
    listener = TString_Lock(in_listener->fListenerString);
    /* remove ";" from fListenerString hence strlen - 1 */
    b = b && TString_FormatSS(str, &cookie, listener, slim_strlen(listener) - 1);
    TString_Unlock(in_listener->fListenerString);
    b = TString_FormatSS(str, &cookie, SLIM_T("("), 1);
    if (event != slim_nil)
    {
        b = b && TString_FormatInt(str, &cookie, *event);
    }
    b = TString_FormatSS(str, &cookie, SLIM_T(")"), 1);
    TString_EndFormat(str, &cookie);
    if (!b) {
        TString_Delete(str);
        return SLIM_E_NOMEM;
    }
    nperr = NPN_GetURL(instance, (const char*)TString_Lock(str), "_self");
    TString_Unlock(str);
    TString_Delete(str);
    if (nperr != NPERR_NO_ERROR)
        return SLIM_E_GENERIC;
    return SLIM_E_OK;
}

/* set the location of video window if it's position is changed by html App */
static void GetVideoBounds(NPP instance, TRect *viewarea_rect)
{
    TRect rect           = {0},
          viewrect       = {0},
          intersect_rect = {0};

    APA_GetViewportRect(instance, &viewrect);
    APA_GetWindowRect(instance, &rect);

    if ((0 <= rect.fX) && (0 <= rect.fY))
    {
        if (slim_true == TRect_IsRectIn(&viewrect, &rect))
        {
            viewarea_rect->fX      = rect.fX - viewrect.fX + NF_PANEL_XPOS;
            viewarea_rect->fY      = rect.fY - viewrect.fY + NF_PANEL_YPOS;
            viewarea_rect->fWidth  = rect.fWidth;
            viewarea_rect->fHeight = rect.fHeight;
        }
        else
        {
            TRect_IntersectRect(&rect, &viewrect, &intersect_rect);

            if (intersect_rect.fHeight >= rect.fHeight)
            {
                viewarea_rect->fHeight = intersect_rect.fHeight;
            }
            else
            {
                if ((intersect_rect.fHeight + NF_PANEL_YPOS) >= rect.fHeight)
                {
                    viewarea_rect->fHeight = rect.fHeight;
                }
                else
                {
                    viewarea_rect->fHeight = intersect_rect.fHeight;
                }
            }

            if (intersect_rect.fWidth >= rect.fWidth)
            {
                viewarea_rect->fWidth = intersect_rect.fWidth;
            }
            else
            {
                if ((intersect_rect.fWidth + NF_PANEL_XPOS) >= rect.fWidth)
                {
                    viewarea_rect->fWidth = rect.fWidth;
                }
                else
                {
                    viewarea_rect->fWidth = intersect_rect.fWidth;
                }
            }

            if (rect.fY > viewrect.fY)
            {
                viewarea_rect->fY = rect.fY - viewrect.fY + NF_PANEL_YPOS;
            }
            else
            {
                viewarea_rect->fY = NF_PANEL_YPOS;
            }

            if (rect.fX > viewrect.fX)
            {
                viewarea_rect->fX = rect.fX - viewrect.fX + NF_PANEL_XPOS;
            }
            else
            {
                viewarea_rect->fX = NF_PANEL_XPOS;
            }
        }
    }
}

slim_bool NFPlayer_IsPlaying(void)
{
    APP_PLAYER_STATE player_state = APP_PLAYER_STATE_ERROR;
    slim_bool is_playing = slim_false;

    player_state = ENGAPIPlayerGetState(f_player_instance);

    if ((player_state == APP_PLAYER_STATE_STOPPED) ||
        (player_state == APP_PLAYER_STATE_ERROR) ||
        (player_state == APP_PLAYER_STATE_CONNECTING))
    {
        is_playing = slim_false;
    }
    else
    {
        is_playing = slim_true;
    }

    return is_playing;
}

static UBYTE* GetMimeType(int16 argc, char** argn, char** argv)
{
    USHORT  loop_count;
    BOOLEAN is_type             = FALSE;
    UBYTE   *plugin_mime_type   = NULL;

    if(NULL != argn && NULL != argv)
    {
        for(loop_count = 0; loop_count < argc; ++loop_count)
        {
            APIStrCmp((const UBYTE *)argn[loop_count], (const UBYTE *)"type", &is_type);

            if(!is_type)
            {
                APIStrCmp((const UBYTE *)argn[loop_count], (const UBYTE *)"TYPE", &is_type);
            }

            if(is_type)
            {
                plugin_mime_type = (UBYTE *)argv[loop_count];

                NF_DBG(("GetMimeType: plugin_mime_type[%s]", plugin_mime_type));
                break;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("GetMimeType: Invalid Args - Unable to find MIME TYPE"));
    }

    return(plugin_mime_type);
}

#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

