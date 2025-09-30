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
*  Project Name             :  Netfront Browser
*  Task/Module Name         :
*  File Name                :  nfavcomponent.c
*  Author                   :  pialy
*
*  Description         :  This file contain structure and API related to
*                           AVcomponent,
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
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicontext.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "memcfg.h"
#include "states.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

/* Netfront Engine header files */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* Netfront Adaptation header files */
#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontdebug.h"
#include "netfrontmemory.h"
#include "nfavcomp.h"



/*****************************************************************************
*                           MACROS
******************************************************************************/
#ifdef NF_DEBUG
    #define NF_DBG(x) NF_AVCOMP_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define AVCOMP_VIDEO                        "vid"
#define AVCOMP_AUDIO                        "aud"
#define AVCOMP_SUBTITLE                     "sub"
#define AVCOMP_AUD_ENCODING_TYPE_STR_LEN    4
#define AVCOMP_STRING_LEN_TO_COMPARE        3
#define AVCOMP_MIN_COUNT_VALUE              0
#define AVCOMP_MAX_COUNT_VALUE              99

#define MPEG_ONE_STRING             ("mp1")
#define MPEG_TWO_STRING             ("mp2")
#define MPEG_FOUR_STRING            ("mp4")
#define AC3_STRING                  ("ac3")
#define AAC_STRING                  ("aac")

#define COMP_PROP_TYPE_STR          ("type")
#define COMP_PROP_ENCODING_STR      ("encoding")
#define COMP_PROP_ASPECT_RATIO_STR  ("aspectRatio")
#define COMP_PROP_LANGUAGE_STR      ("language")
#define COMP_PROP_AUDIO_DESC_STR    ("audioDescription")
#define COMP_PROP_AUDIO_CHNL_STR    ("audioChannels")
#define COMP_PROP_COMP_ID_STR       ("compID")

#define AUDIO_DESC_VALUE_MAX_LEN    (6)
#define AUDIO_DESC_VALUE_TRUE       ("true")
#define AUDIO_DESC_VALUE_FALSE      ("false")

/*****************************************************************************
*                           ENUMS
******************************************************************************/


/*****************************************************************************
*                           STATIC VARIABLE / FUNCTIONS
******************************************************************************/
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static BOOLEAN f_subtitle_overide_state = FALSE;
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

static USHORT GetCountOfComponent(AVCOMP_TYPE comp_type, XCONNECTION xconn);
static STATUS GetComponentsProperty(AVCOMP_TYPE comp_type, LONG num_of_comp,
    COMP_PROP_VALUE *prop);
static STATUS GetActiveComponentsProperty(_in_ AVCOMP_TYPE comp_type, _in_ LONG num_of_comp,
    _out_ COMP_PROP_VALUE *prop, _in_ USHORT comp_index);
static STATUS GetActiveAudioCompsProperty(_in_ LONG num_of_comp, _out_ COMP_PROP_VALUE *prop,
    _in_ USHORT comp_index);
static STATUS GetVideoCompsProperty(LONG num_of_comp, COMP_PROP_VALUE *prop);
static STATUS GetAudioCompsProperty(LONG num_of_comp, COMP_PROP_VALUE *prop);

static STATUS CreateJSONStringForVideoComp(LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf);

static STATUS CreateJSONStringForAudioComp(LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf);

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static void SetOverrideStateToCoreConfig(BOOLEAN state);
static STATUS GetSubtitleCompsProperty(LONG num_of_comp, COMP_PROP_VALUE *prop);
static STATUS GetActiveSubtitleCompsProperty(_in_ LONG num_of_comp, _out_ COMP_PROP_VALUE *prop, _in_ USHORT comp_index);
static STATUS CreateJSONStringForSubtitleComp(LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf);
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

/*****************************************************************************
*                           FUNCTIONS
******************************************************************************/

LONG NFAVCOMP_GetNumAVComponents(_in_ AVCOMP_TYPE comp_type)
{
    XCONNECTION xconn = XCONNECTION_INVALID;
    STATUS status = ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    USHORT count = 0;

    NF_ENTRY_DBG(("NFAVCOMP_GetNumAVComponents"));

    if ((AVCOMP_TYPE_VIDEO <= comp_type) && (comp_type <= AVCOMP_TYPE_SUBTITLE))
    {
        /* get the XConnection information */
        status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);

        if ((OK == status) && (XCONNECTION_INVALID  != xconn))
        {
            count = GetCountOfComponent(comp_type, xconn);
            NF_DBG(("NFAVCOMP_GetNumAVComponents: comp_type[%d] count[%d]", comp_type, count));
        }
        else
        {
            NF_ERROR_DBG(("NFAVCOMP_GetNumAVComponents: status[0x%x] xconn[%d]", status, xconn));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_GetNumAVComponents: Component type[%d] invalid",comp_type));
    }

    NF_EXIT_DBG(("NFAVCOMP_GetNumAVComponents"));
    return (slim_int)count;
}

STATUS NFAVCOMP_GetComponentID(_in_ AVCOMP_TYPE comp_type, _in_ LONG comp_index,
    _out_ UBYTE* comp_id, _in_ USHORT comp_id_max_len)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFAVCOMP_GetComponentID"));

    if ((AVCOMP_TYPE_VIDEO <= comp_type) && (AVCOMP_TYPE_MAX > comp_type))
    {
        if (AVCOMP_TYPE_VIDEO == comp_type)
        {
            APISprintf(0, comp_id, (const UBYTE *)"%s%d", AVCOMP_VIDEO, comp_index);
            status = OK;
        }
        else if (AVCOMP_TYPE_AUDIO == comp_type)
        {
            APISprintf(0, comp_id, (const UBYTE *)"%s%d", AVCOMP_AUDIO, comp_index);
            status = OK;
        }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
        else if (AVCOMP_TYPE_SUBTITLE == comp_type)
        {
            APISprintf(0, comp_id, (const UBYTE *)"%s%d", AVCOMP_SUBTITLE, comp_index);
            status = OK;
        }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        NF_DBG(("NFAVCOMP_GetComponentID: status[0x%x] comp_type[%d] comp_index[%d] comp_id[%s]",
            status, comp_type, comp_index, comp_id));
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_GetComponentID: comp_index[%d] comp_type[%d] "
            "is in invalid range", comp_index, comp_type));
    }

    NF_EXIT_DBG(("NFAVCOMP_GetComponentID"));
    return status;
}

LONG NFAVCOMP_GetNumAVActiveComponents(_in_ AVCOMP_TYPE comp_type, _out_ USHORT *active_comp_index)
{
    slim_int count = 0;
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    NF_ENTRY_DBG(("NFAVCOMP_GetNumAVActiveComponents"));

    status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
    if ((OK == status) && (AVCOMP_TYPE_VIDEO <= comp_type) && (AVCOMP_TYPE_MAX > comp_type))
    {
        if (AVCOMP_TYPE_SUBTITLE == comp_type)
        {
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
            if (TRUE == f_subtitle_overide_state)
            {
                status = ENGAPIStreamGetActiveSubtitleTrack(active_comp_index, xconn);
                NF_DBG(("NFAVCOMP_GetNumAVActiveComponents: active_comp_index[%d] "
                    "status[0x%x]", *active_comp_index, status));
                if (OK == status)
                {
                    count = 1;
                }
            }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        }
        else if (AVCOMP_TYPE_AUDIO == comp_type)
        {
            status = ENGAPIStreamGetActiveAudioTrack(active_comp_index, xconn);
            NF_DBG(("NFAVCOMP_GetNumAVActiveComponents: active_comp_index[%d] "
                "status[0x%x]", *active_comp_index, status));
            if (OK == status)
            {
                count = 1;
            }
        }
        else
        {
            count = 1;
        }
        NF_DBG(("NFAVCOMP_GetNumAVActiveComponents: comp_type[%d] count[%d]", comp_type, count));
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_GetNumAVActiveComponents: comp_type[%d] status[0x%x]", comp_type, status));
    }

    NF_EXIT_DBG(("NFAVCOMP_GetNumAVActiveComponents"));
    return count;

}

STATUS NFAVCOMP_GetActiveComponentID(_in_ AVCOMP_TYPE comp_type, _in_ LONG comp_index,
    _out_ UBYTE* comp_id, _in_ USHORT comp_id_max_len)
{
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    USHORT active_comp_index = 0;

    NF_ENTRY_DBG(("NFAVCOMP_GetActiveComponentID"));

    if ((AVCOMP_TYPE_VIDEO <= comp_type) && (AVCOMP_TYPE_MAX > comp_type))
    {
        status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);

        if ((OK == status) && (XCONNECTION_INVALID != xconn))
        {
            if (AVCOMP_TYPE_VIDEO == comp_type)
            {
                comp_index = 0;
                APISprintf(0, comp_id, (const UBYTE *)"%s%d", AVCOMP_VIDEO, comp_index);
                status = OK;
            }
            else if (AVCOMP_TYPE_AUDIO == comp_type)
            {
                status = ENGAPIStreamGetActiveAudioTrack(&active_comp_index, xconn);
                if (OK == status)
                {
                    APISprintf(0, comp_id, (const UBYTE *)"%s%d", AVCOMP_AUDIO, active_comp_index);
                }
            }
            else if (AVCOMP_TYPE_SUBTITLE == comp_type)
            {
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
                /* TODO: Need to check if subtitle is  on then send comp id
                        need to check with EPG and modify */
                status = ENGAPIStreamGetActiveSubtitleTrack(&active_comp_index, xconn);
                if (OK == status)
                {
                    APISprintf(0, comp_id, (const UBYTE *)"%s%d", AVCOMP_SUBTITLE, active_comp_index);
                }
#else
                status = ERROR;
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
            }

            NF_DBG(("NFAVCOMP_GetActiveComponentID: comp_index[%d] comp_id[%s] "
                "status[0x%x]", comp_index, comp_id, status));
        }
        else
        {
            NF_ERROR_DBG(("NFAVCOMP_GetActiveComponentID: error in getting "
                "decoder info status[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_GetActiveComponentID: "
            " component type=%d", comp_type));
    }

    NF_EXIT_DBG(("NFAVCOMP_GetActiveComponentID"));
    return status;

}

STATUS NFAVCOMP_SelectComponent(UBYTE* avcomp_id)
{
    STATUS status = ERROR;
    LONG comp_index = 0;
    AVCOMP_TYPE comp_type = AVCOMP_TYPE_VIDEO;
    XCONNECTION xconn = 0;
    STREAM_TYPE stream_type = 0;

    NF_ENTRY_DBG(("NFAVCOMP_SelectComponent"));
    ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
    status = NFAVCOMP_ParseComponentId(avcomp_id, &comp_type, &comp_index);

    NF_DBG(("NFAVCOMP_SelectComponent: avcomp_id[%s] comp_type[%d] comp_index[%d]",
        avcomp_id, comp_type, comp_index));

    if ((OK == status) && (XCONNECTION_INVALID != xconn))
    {
        switch(comp_type)
        {
            case AVCOMP_TYPE_VIDEO:
                NF_ERROR_DBG(("NFAVCOMP_SelectComponent: Video comp "
                    "selection not supported"));
                status = ERROR;
                break;

            case AVCOMP_TYPE_AUDIO:
                status = ENGAPIStreamSetActiveAudioTrack(comp_index, xconn);
                if (OK == status)
                {
                    NF_DBG(("NFAVCOMP_SelectComponent: Audio comp "
                        " selection success for index[%d]", comp_index));
                }
                else
                {
                    NF_ERROR_DBG(("NFAVCOMP_SelectComponent: Audio comp "
                        "selection status[%d]", status));
                }
                break;

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
            case AVCOMP_TYPE_SUBTITLE:
                if (FALSE == f_subtitle_overide_state)
                {
                    f_subtitle_overide_state = TRUE;
                    SetOverrideStateToCoreConfig(f_subtitle_overide_state);
                    NF_DBG(("NFAVCOMP_SelectComponent: Subtitle Enabled"));
                }

                status = ENGAPIStreamSetActiveSubtitleTrack(comp_index, xconn);
                if (OK == status)
                {
                    NF_DBG(("NFAVCOMP_SelectComponent: Success in setting "
                        "subtitle index[%d]", comp_index ));
                }
                else
                {
                    NF_ERROR_DBG(("NFAVCOMP_SelectComponent: Error[%d] "
                        "in setting subtitle track", status));
                }
                break;
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

            default:
                status = ERROR;
                NF_ERROR_DBG(("NFAVCOMP_SelectComponent: Error[%d] in setting subtitle track", status));
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_SelectComponent: Error: status[%d] "
            " xconn[%d]", status, xconn));
    }

    NF_EXIT_DBG(("NFAVCOMP_SelectComponent"));
    return status;
}

STATUS NFAVCOMP_UnselectComponent(UBYTE* avcomp_id)
{
    STATUS status = ERROR;
    LONG comp_index = 0;
    AVCOMP_TYPE comp_type = AVCOMP_TYPE_VIDEO;

    NF_ENTRY_DBG(("NFAVCOMP_UnselectComponent"));

    status = NFAVCOMP_ParseComponentId(avcomp_id, &comp_type, &comp_index);
    if (OK == status)
    {
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
        if (AVCOMP_TYPE_SUBTITLE == comp_type)
        {
            if  (TRUE == f_subtitle_overide_state)
            {
                f_subtitle_overide_state = FALSE;
                SetOverrideStateToCoreConfig(f_subtitle_overide_state);
                NF_DBG(("NFAVCOMP_UnselectComponent: Subtitle Disabled"));
            }
        }
        else
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        {
            NF_ERROR_DBG(("NFAVCOMP_UnselectComponent: Unselect is not supported"
                " for comp_type[%d] comp_index[%d]", comp_type, comp_index));
            status = ERROR;
        }
    }

    NF_EXIT_DBG(("NFAVCOMP_UnselectComponent"));
    return status;
}

STATUS NFAVCOMP_ParseComponentId(_in_ UBYTE* avcomp_id, _out_ AVCOMP_TYPE* avcomp_type,
    _out_ LONG* comp_index)
{
    STATUS status = OK;

    NF_ENTRY_DBG(("NFAVCOMP_ParseComponentId"));

    if ((NULL != avcomp_id) && (NULL != comp_index) && (NULL != avcomp_type))
    {
        if (0 == strncmp((const char*)avcomp_id, (const char*)AVCOMP_VIDEO,
            AVCOMP_STRING_LEN_TO_COMPARE))
        {
           *avcomp_type = AVCOMP_TYPE_VIDEO;
           avcomp_id += AVCOMP_STRING_LEN_TO_COMPARE;
           *comp_index = (slim_int)atoi((const char*)avcomp_id);
        }

        else if (0 == strncmp((const char*)avcomp_id, (const char*)AVCOMP_AUDIO,
            AVCOMP_STRING_LEN_TO_COMPARE))
        {
            *avcomp_type = AVCOMP_TYPE_AUDIO;
            avcomp_id += AVCOMP_STRING_LEN_TO_COMPARE;
            *comp_index = (slim_int)atoi((const char*)avcomp_id);
        }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
        else if (0 == strncmp((const char*)avcomp_id, (const char*)AVCOMP_SUBTITLE,
            AVCOMP_STRING_LEN_TO_COMPARE))
        {
            *avcomp_type = AVCOMP_TYPE_SUBTITLE;
            avcomp_id += AVCOMP_STRING_LEN_TO_COMPARE;
            *comp_index = (slim_int)atoi((const char*)avcomp_id);
        }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        else
        {
            NF_ERROR_DBG(("NFAVCOMP_ParseComponentId: wrong comp_id[%s]",avcomp_id));
            status = ERROR;
        }

        if ((AVCOMP_MIN_COUNT_VALUE  > *comp_index) && (0 <= *comp_index))
        {
            NF_ERROR_DBG(("NFAVCOMP_ParseComponentId: wrong comp_index[%d]", *comp_index));
            status = ERROR;
        }
        NF_DBG(("NFAVCOMP_ParseComponentId: avcomp_type[%d] comp_index[%d] "
            "ret[%d]", *avcomp_type, *comp_index, status));
    }
    else
    {
        status  = ERROR;
        NF_ERROR_DBG(("NFAVCOMP_ParseComponentId: Null input pointers "
            "avcomp_id[%p] comp_index[%p] avcomp_type[%p] ", avcomp_id,
            comp_index, avcomp_type));
    }
    NF_EXIT_DBG(("NFAVCOMP_ParseComponentId"));
    return status;
}

STATUS NFAVCOMP_GetComponentLanguage(_in_ AVCOMP_TYPE comp_type, _in_ USHORT comp_index,
    _out_ UBYTE* lang)
{
    ENGINE_AUDIO_DESC engine_audio_desc = {0};
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    ENGINE_SUBTITLE_PROPERTIES subt_prop = {{{0}},{0}};
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

    NF_ENTRY_DBG(("NFAVCOMP_GetComponentLanguage"));

    if (lang != NULL)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);

        if (AVCOMP_TYPE_AUDIO == comp_type)
        {
            status = ENGAPIStreamGetAudioTrackDesc(comp_index, &engine_audio_desc, xconn);
            if (OK == status)
            {
                sprintf((char *)lang, "%c%c%c", engine_audio_desc.lang.lang[0],
                    engine_audio_desc.lang.lang[1], engine_audio_desc.lang.lang[2]);
            }
        }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
        else if (AVCOMP_TYPE_SUBTITLE == comp_type)
        {
            status = ENGAPIStreamGetSubtitleTrackProperties(comp_index, xconn, &subt_prop);
            if (OK == status)
            {
                sprintf((char *)lang, "%c%c%c", subt_prop.iso_lang.lang[0],
                    subt_prop.iso_lang.lang[1], subt_prop.iso_lang.lang[2]);
            }
        }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        else
        {
            NF_ERROR_DBG(("NFAVCOMP_GetComponentLanguage: comp_type[%d] is not supported", comp_type));
        }
    }

    NF_DBG(("NFAVCOMP_GetComponentLanguage: comp_type[%d] comp_index[%d] xconn[%d] "
        "lang[%s] status[0x%x]", comp_type, comp_index, xconn, lang, status));

    NF_EXIT_DBG(("NFAVCOMP_GetComponentLanguage"));
    return status;
}

STATUS NFAVCOMP_GetAudioInfo(_in_ LONG comp_index, _out_ ENGINE_AUDIO_DESC* audio_desc)
{
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    NF_ENTRY_DBG(("NFAVCOMP_GetAudioInfo"));

    if (NULL != audio_desc)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
        if (XCONNECTION_INVALID != xconn)
        {
            status = ENGAPIStreamGetAudioTrackDesc(comp_index, audio_desc, xconn);
        }
    }

    NF_DBG(("NFAVCOMP_GetAudioInfo: comp_index[%d] xconn[%d] status[0x%x]",
        comp_index, xconn, status));

    NF_EXIT_DBG(("NFAVCOMP_GetAudioInfo"));
    return status;
}

STATUS NFAVCOMP_GetVideoInfo(_in_ USHORT comp_index, _out_ AVCOMP_VIDEO_INFO* video_desc)
{
    STATUS status = ERROR;
    DECODING_COMP_INFO pdec_info = {{{0}}};
    USHORT idx = 0;
    VIDEO_CONFIG video_config = {0};

    NF_ENTRY_DBG(("NFAVCOMP_GetVideoInfo"));

    if (NULL != video_desc)
    {
        status = ENGAPIStreamGetChannelInfo(&pdec_info);
        if (OK == status)
        {
            status = ERROR;
            for (idx = 0; idx < MAX_DECODING_COMPONENTS; idx++)
            {
                if (CT_VIDEO == pdec_info.comp_info[idx].comp_type)
                {
                    video_desc->encoding = pdec_info.comp_info[idx].stream_type;
                    status = OK;
                    break;
                }
            }
        }
        status = ENGAPIStreamGetVideoParameter(&video_config);
        if (OK == status)
        {
            video_desc->aspect_ratio = video_config.aspect_ratio;
        }
    }

    NF_DBG(("NFAVCOMP_GetVideoInfo: comp_index[%d] status[0x%x]",
        comp_index, status));

    NF_EXIT_DBG(("NFAVCOMP_GetVideoInfo"));

    return status;
}

STATUS NFAVCOMP_GetVideoEncoding(_in_ STREAM_ENCODING_TYPE stream_type,
    _out_ UBYTE* prop_encoding)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFAVCOMP_GetVideoEncoding"));

    if (NULL != prop_encoding)
    {
        NF_DBG(("NFAVCOMP_GetVideoEncoding: Video Encoding Type[%d]", stream_type));
        switch (stream_type)
        {
            case ST_MPEG_1_VIDEO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)MPEG_ONE_STRING, (USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case ST_MPEG_2_VIDEO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)MPEG_TWO_STRING, (USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case ST_MPEG_4_VIDEO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)MPEG_FOUR_STRING, (USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;
            case ST_UNKNOWN_STREAM:
            default:
                NF_ERROR_DBG(("NFAVCOMP_GetVideoEncoding: Invalid stream type[%d]", stream_type));
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_GetVideoEncoding: prop_encoding is null"));
    }

    NF_EXIT_DBG(("NFAVCOMP_GetVideoEncoding"));
    return status;
}

STATUS NFAVCOMP_GetAudioEncoding(_in_ AUDIO_COMPONENT_TYPE audio_type,
    _out_ UBYTE* prop_encoding)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFAVCOMP_GetAudioEncoding"));

    if(NULL != prop_encoding)
    {
        NF_DBG(("NFAVCOMP_GetAudioEncoding: Audio Encoding Type[%d]", audio_type));
        switch (audio_type)
        {
            case MPEG_ONE_AUDIO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)MPEG_ONE_STRING,(USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case MPEG_TWO_AUDIO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)MPEG_TWO_STRING,(USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case MPEG_FOUR_AUDIO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)MPEG_FOUR_STRING,(USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case AC3_PLUS_AUDIO:
            case AC3_AUDIO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)AC3_STRING,(USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case MPEG_TWO_AAC_AUDIO:
            case MPEG_FOUR_AAC_AUDIO:
                status = APIStrnCpy((UBYTE*) prop_encoding, (const UBYTE *)AAC_STRING,(USHORT)NF_AVCOMP_ENCODING_STR_LEN);
                break;

            case NO_AUDIO:
            default:
                NF_ERROR_DBG(("NFAVCOMP_GetAudioEncoding: Wrong audio type[%d]",audio_type));
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_GetAudioEncoding: param prop_encoding is null"));
    }

    NF_EXIT_DBG(("NFAVCOMP_GetAudioEncoding"));
    return status;
}

BOOLEAN NFAVCOMP_IsAppsSubtitleDisplayEnabled(void)
{
    BOOLEAN subtitle_state = FALSE;

    NF_ENTRY_DBG(("NFAVCOMP_IsAppsSubtitleDisplayEnabled"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    subtitle_state = f_subtitle_overide_state;
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
    NF_DBG(("NFAVCOMP_IsAppsSubtitleDisplayEnabled: ret[%d]",subtitle_state));
    
    NF_EXIT_DBG(("NFAVCOMP_IsAppsSubtitleDisplayEnabled"));
    return subtitle_state;
}

void NFAVCOMP_RestoreUserState(void)
{
    NF_ENTRY_DBG(("NFAVCOMP_RestoreUserState"));

    /* To ensure that after each playback the setting is reverted to the user setting */
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    ENGAPISystemGetSubtitleDisplayState(&f_subtitle_overide_state);
    SetOverrideStateToCoreConfig(f_subtitle_overide_state);
    NF_DBG(("NFAVCOMP_RestoreUserState: Restored state to [%d]", f_subtitle_overide_state));
#endif /* #ifdef FEATURE_ALL_SUBTITLING_SERVICES */

    NF_EXIT_DBG(("NFAVCOMP_RestoreUserState"));
}

void NFAVCOMP_RetainAppState(void)
{
    NF_ENTRY_DBG(("NFAVCOMP_RetainAppState"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    SetOverrideStateToCoreConfig(f_subtitle_overide_state);
    NF_DBG(("NFAVCOMP_RetainAppState: Retained state to [%d]", f_subtitle_overide_state));
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

    NF_EXIT_DBG(("NFAVCOMP_RetainAppState"));
}

void NFAVCOMP_ResetState(void)
{
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    BOOLEAN user_subtitle_state = FALSE;
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

    NF_ENTRY_DBG(("NFAVCOMP_ResetState"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    ENGAPISystemGetSubtitleDisplayState(&user_subtitle_state);

    /* This function has to be called while exiting the browser, so that the
       MW state is retained to the user state */
    if (user_subtitle_state != f_subtitle_overide_state)
    {
        SetOverrideStateToCoreConfig(user_subtitle_state);
        NF_DBG(("NFAVCOMP_ResetState: Reset subtitle state reset"));
    }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
    NF_EXIT_DBG(("NFAVCOMP_ResetState"));
}


static USHORT GetCountOfComponent(AVCOMP_TYPE comp_type, XCONNECTION xconn)
{
    USHORT count = -1;
    STATUS status = ERROR;

    /* get the component count depending upon component type */
    if (AVCOMP_TYPE_VIDEO == comp_type)
    {
        /*
        for VIDEO component there is only one video stream is
        supported, later on if multi-angle video come,then number
        of video componet will be fetched from lower layer
        */
        count = 1;
        status = OK;
    }
    else if (AVCOMP_TYPE_AUDIO == comp_type)
    {
        status = ENGAPIStreamGetAudioTrackCount(&count, xconn);
    }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    else if (AVCOMP_TYPE_SUBTITLE == comp_type)
    {
        status = ENGAPIStreamGetSubtitleTrackCount(&count, xconn);
    }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
    else
    {
        NF_ERROR_DBG(("GetCountOfComponent: comp_type[%d] is not supported"));
    }

    /* Clear the already exist data for given input component */
    if (OK != status)
    {
        NF_ERROR_DBG(("GetCountOfComponent: Error in getting count for "
            "comp_type[%d]", comp_type));
        count  = -1;
    }

    if (AVCOMP_MAX_COUNT_VALUE < count)
    {
        NF_ERROR_DBG(("GetCountOfComponent: Max component exceeded - count[%d] "
            "comp_type[%d]", count, comp_type));
        count  = -1;
    }

    return count;
}

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static void SetOverrideStateToCoreConfig(BOOLEAN state)
{
    ULONG config_data = 0;
    config_data = (ULONG)state;
    APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,
                                   (TAG)config_data);
}
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

STATUS NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString(_in_ AVCOMP_TYPE comp_type,
    _in_ LONG num_of_comp, _in_ USHORT comp_index, _out_ UBYTE *data_buf)
{
    STATUS            ret_status  = ERROR;
    COMP_PROP_VALUE   *property   = NULL;

    NF_ENTRY_DBG(("NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString"));
    property = NetfrontMemory_Malloc((int)(sizeof(COMP_PROP_VALUE) * num_of_comp));
    if (NULL != property)
    {
        memset(property, 0x00, sizeof(COMP_PROP_VALUE) * num_of_comp);

        ret_status = GetActiveComponentsProperty(comp_type, num_of_comp, property, comp_index);

        if ((OK == ret_status) && (NULL != data_buf))
        {
            ret_status = NFAVCOMP_CreateJSONString(comp_type, num_of_comp, property, data_buf);
        }
        else
        {
            NF_ERROR_DBG (("NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString: error occured ret_status[%d]", ret_status));
            ret_status = ERROR;
        }
        NetfrontMemory_Free(property);
        property = NULL;
    }
    else
    {
        NF_ERROR_DBG (("NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString: property is null, error in malloc"));
        ret_status = ERROR;
    }
    NF_EXIT_DBG(("NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString"));
    return ret_status;
}

STATUS NFAVCOMP_GetCompsPropsAndCreateJsonString(AVCOMP_TYPE comp_type,
    LONG num_of_comp, UBYTE *data_buf)
{
    STATUS            ret_status  = ERROR;
    COMP_PROP_VALUE   *property   = NULL;

    property = NetfrontMemory_Malloc((int)(sizeof(COMP_PROP_VALUE) * num_of_comp));
    if (NULL != property)
    {
        memset(property, 0x00, sizeof(COMP_PROP_VALUE) * num_of_comp);
        ret_status = GetComponentsProperty(comp_type, num_of_comp, property);

        if ((OK == ret_status) && (NULL != data_buf))
        {
            ret_status = NFAVCOMP_CreateJSONString(comp_type, num_of_comp, property, data_buf);
        }
        else
        {
            NF_ERROR_DBG (("NFAVCOMP_GetCompsPropsAndCreateJsonString: error occured ret_status[%d]", ret_status));
            ret_status = ERROR;
        }

        NetfrontMemory_Free(property);
        property = NULL;
    }
    else
    {
        NF_ERROR_DBG (("NFAVCOMP_GetCompsPropsAndCreateJsonString: property Buffer null, error in malloc"));
        ret_status = ERROR;
    }
    return ret_status;
}

STATUS NFAVCOMP_CreateJSONString(AVCOMP_TYPE comp_type, LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf)
{
    STATUS ret_status = ERROR;

    if (AVCOMP_TYPE_VIDEO == comp_type)
    {
        ret_status = CreateJSONStringForVideoComp(num_of_comp, prop, data_buf);
    }
    else if (AVCOMP_TYPE_AUDIO == comp_type)
    {
        ret_status = CreateJSONStringForAudioComp(num_of_comp, prop, data_buf);
    }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    else if (AVCOMP_TYPE_SUBTITLE == comp_type)
    {
        ret_status = CreateJSONStringForSubtitleComp(num_of_comp, prop, data_buf);
    }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
    else
    {
        NF_ERROR_DBG(("NFAVCOMP_CreateJSONString: Invalid component type[%d]", comp_type));
    }

    NF_DBG(("NFAVCOMP_CreateJSONString: ret_status[%d]", ret_status));
    return ret_status;
}

static STATUS CreateJSONStringForVideoComp(LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf)
{
    STATUS      ret_status  = ERROR;
    int    		loop_idx    = 0;
    int    		ret_val     = 0;
    UBYTE       temp_buf[JSON_STR_LEN_FOR_ONE_COMP] = {0};

    ret_status = APISprintf(0, data_buf, (const UBYTE*)"%s", "[");

    if (OK == ret_status)
    {
        for (loop_idx = 0; loop_idx < num_of_comp; loop_idx++, prop++)
        {
            memset(temp_buf, 0x00, JSON_STR_LEN_FOR_ONE_COMP);

            ret_val = sprintf((char*)temp_buf, "{%s:%1d, %s:\"%s\", %s:%1.2f, %s:\"%s\"}",
                        COMP_PROP_TYPE_STR, prop->comp_type, COMP_PROP_ENCODING_STR, prop->encoding,
                        COMP_PROP_ASPECT_RATIO_STR, prop->aspect_ratio, COMP_PROP_COMP_ID_STR, prop->comp_id);
            if (ret_val > 0)
            {
                ret_status = APIStrCat(data_buf, (const UBYTE*)temp_buf);

                if ((OK == ret_status) && (loop_idx != (num_of_comp - 1)))
                {
                    ret_status = APIStrCat(data_buf, (const UBYTE*)",");
                }
            }
            else
            {
                ret_status = ERROR;
                NF_ERROR_DBG(("CreateJSONStringForVideoComp: Error in sprintf ret_val[%d]", ret_val));
            }

            if (OK != ret_status)
            {
                NF_ERROR_DBG(("CreateJSONStringForVideoComp: Breaking from loop as there is error"));
                break;
            }
        }
        if (OK == ret_status)
        {
            ret_status = APIStrCat(data_buf, (const UBYTE*)"]");
            NF_DBG(("CreateJSONStringForVideoComp: APIStrCat status[%d]", ret_status));
        }

        NF_DBG(("CreateJSONStringForVideoComp: JSON String for video component is %s", data_buf));
    }
    return ret_status;
}

static STATUS CreateJSONStringForAudioComp(LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf)
{
    STATUS 	ret_status 	= ERROR;
    int 	loop_idx 	= 0;
    UBYTE temp_buf[JSON_STR_LEN_FOR_ONE_COMP] = {0};
    UBYTE audio_desc_value[AUDIO_DESC_VALUE_MAX_LEN] = {0};

    ret_status = APISprintf(0, data_buf, (const UBYTE*)"%s", "[");

    if (OK == ret_status)
    {
        for (loop_idx = 0; loop_idx < num_of_comp; loop_idx++, prop++)
        {
            memset(temp_buf, 0x00, JSON_STR_LEN_FOR_ONE_COMP);
            if (TRUE == prop->audio_desc)
            {
                ret_status = APIStrnCpy(audio_desc_value, (const UBYTE*)AUDIO_DESC_VALUE_TRUE,
                                        (USHORT)AUDIO_DESC_VALUE_MAX_LEN);
            }
            else
            {
                ret_status = APIStrnCpy(audio_desc_value, (const UBYTE*)AUDIO_DESC_VALUE_FALSE,
                                        (USHORT)AUDIO_DESC_VALUE_MAX_LEN);
            }

            if (OK == ret_status)
            {

                ret_status = APISprintf(0, (UBYTE*)temp_buf,
                            (const UBYTE*)"{%s:%1d, %s:\"%s\", %s:\"%s\", %s:%s, %s:%1d, %s:\"%s\"}",
                            COMP_PROP_TYPE_STR, prop->comp_type, COMP_PROP_ENCODING_STR, prop->encoding,
                            COMP_PROP_LANGUAGE_STR, prop->language, COMP_PROP_AUDIO_DESC_STR, audio_desc_value,
                            COMP_PROP_AUDIO_CHNL_STR, prop->audio_chnls, COMP_PROP_COMP_ID_STR, prop->comp_id);
                if (OK == ret_status)
                {
                    ret_status = APIStrCat(data_buf, (const UBYTE*)temp_buf);

                    if ((OK == ret_status) && (loop_idx != (num_of_comp - 1)))
                    {
                        ret_status = APIStrCat(data_buf, (const UBYTE*)",");
                    }
                }
            }
            if (OK != ret_status)
            {
                NF_ERROR_DBG(("CreateJSONStringForAudioComp: Breaking from loop as there is error"));
                break;
            }
        }
        if (OK == ret_status)
        {
            ret_status = APIStrCat(data_buf, (const UBYTE*)"]");
            NF_DBG(("CreateJSONStringForAudioComp: APIStrCat status[%d]", ret_status));
        }

        NF_DBG(("CreateJSONStringForAudioComp: JSON String for audio component is %s", data_buf));
    }
    return ret_status;
}

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static STATUS CreateJSONStringForSubtitleComp(LONG num_of_comp,
    COMP_PROP_VALUE *prop, UBYTE* data_buf)
{
    STATUS      ret_status  = ERROR;
    int    		loop_idx    = 0;
    UBYTE       temp_buf[JSON_STR_LEN_FOR_ONE_COMP] = {0};

    ret_status = APISprintf(0, data_buf, (const UBYTE*)"%s", "[");

    if (OK == ret_status)
    {
        for (loop_idx = 0; loop_idx < num_of_comp; loop_idx++, prop++)
        {
            memset(temp_buf, 0x00, JSON_STR_LEN_FOR_ONE_COMP);

            ret_status = APISprintf(0, (UBYTE*)temp_buf, (const UBYTE*)"{%s:%1d, %s:\"%s\", %s:\"%s\"}",
                    COMP_PROP_TYPE_STR, prop->comp_type, COMP_PROP_LANGUAGE_STR, prop->language,
                    COMP_PROP_COMP_ID_STR, prop->comp_id);

            if (OK == ret_status)
            {
                ret_status = APIStrCat(data_buf, (const UBYTE*)temp_buf);

                if ((OK == ret_status) && (loop_idx != (num_of_comp - 1)))
                {
                    ret_status = APIStrCat(data_buf, (const UBYTE*)",");
                }
            }
            if (OK != ret_status)
            {
                NF_ERROR_DBG(("CreateJSONStringForSubtitleComp: Breaking from loop as there is error"));
                break;
            }
        }
        if (OK == ret_status)
        {
            ret_status = APIStrCat(data_buf, (const UBYTE*)"]");
            NF_DBG(("CreateJSONStringForSubtitleComp: APIStrCat status[%d]", ret_status));
        }
        NF_DBG(("CreateJSONStringForSubtitleComp: JSON String for subtitle component is %s", data_buf));
    }
    return ret_status;
}
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

static STATUS GetActiveComponentsProperty(_in_ AVCOMP_TYPE comp_type, _in_ LONG num_of_comp,
    _out_ COMP_PROP_VALUE *prop, _in_ USHORT comp_index)
{
    STATUS ret_status = ERROR;

    if (AVCOMP_TYPE_VIDEO == comp_type)
    {
        ret_status = GetVideoCompsProperty(num_of_comp, prop);
    }
    else if (AVCOMP_TYPE_AUDIO == comp_type)
    {
        ret_status = GetActiveAudioCompsProperty(num_of_comp, prop, comp_index);
    }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    else if (AVCOMP_TYPE_SUBTITLE == comp_type)
    {
        ret_status = GetActiveSubtitleCompsProperty(num_of_comp, prop, comp_index);
    }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
    else
    {
        NF_ERROR_DBG(("GetActiveComponentsProperty: Invalid component type[%d]", comp_type));
    }

    NF_DBG(("GetActiveComponentsProperty: ret_status[%d]", ret_status));
    return ret_status;
}

static STATUS GetComponentsProperty(AVCOMP_TYPE comp_type, LONG num_of_comp,
    COMP_PROP_VALUE *prop)
{
    STATUS ret_status = ERROR;

    if (AVCOMP_TYPE_VIDEO == comp_type)
    {
        ret_status = GetVideoCompsProperty(num_of_comp, prop);
    }
    else if (AVCOMP_TYPE_AUDIO == comp_type)
    {
        ret_status = GetAudioCompsProperty(num_of_comp, prop);
    }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    else if (AVCOMP_TYPE_SUBTITLE == comp_type)
    {
        ret_status = GetSubtitleCompsProperty(num_of_comp, prop);
    }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
    else
    {
        NF_ERROR_DBG(("GetComponentsProperty: Invalid component type[%d]", comp_type));
    }

    NF_DBG(("GetComponentsProperty: ret_status[%d]", ret_status));
    return ret_status;
}

static STATUS GetVideoCompsProperty(LONG num_of_comp, COMP_PROP_VALUE *prop)
{
    USHORT  loop_idx = 0;
    STATUS  ret_status = ERROR;
    AVCOMP_VIDEO_INFO video_desc = {0};

    for (loop_idx = 0; loop_idx < num_of_comp; loop_idx++, prop++)
    {
        ret_status = NFAVCOMP_GetVideoInfo(loop_idx, &video_desc);

        if (OK == ret_status)
        {
            prop->comp_type = AVCOMP_TYPE_VIDEO;

            if (video_desc.aspect_ratio == AR16_9)
            {
                prop->aspect_ratio = (double)16 / 9;
            }
            else
            {
                prop->aspect_ratio = (double)4 / 3;
            }

            ret_status = NFAVCOMP_GetVideoEncoding(video_desc.encoding, prop->encoding);

            if (OK == ret_status)
            {
                ret_status = NFAVCOMP_GetComponentID(AVCOMP_TYPE_VIDEO, loop_idx, prop->comp_id, AVCOMP_ID_MAX_LEN);
            }
        }
        if (OK != ret_status)
        {
            NF_ERROR_DBG(("GetVideoCompsProperty: Error in getting video property for id[%d]",
                           loop_idx));
            break;
        }
    }
    return ret_status;
}

static STATUS GetActiveAudioCompsProperty(_in_ LONG num_of_comp, _out_ COMP_PROP_VALUE *prop, _in_ USHORT comp_index)
{
    STATUS  ret_status           = ERROR;
    ENGINE_AUDIO_DESC audio_desc = {0};

    ret_status = NFAVCOMP_GetAudioInfo(comp_index, &audio_desc);

    if (OK == ret_status)
    {
        prop->comp_type = AVCOMP_TYPE_AUDIO;

        if ((AUDIO_COMPONENT_CONTENT_TYPE_DUAL_MONO == audio_desc.content_type) ||
            (AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO == audio_desc.content_type))
        {
            prop->audio_chnls = 1;
        }
        else
        {
            prop->audio_chnls = 2;
        }
        if (AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED == audio_desc.content_type)
        {
            prop->audio_desc = TRUE;
        }
        else
        {
            prop->audio_desc = FALSE;
        }
        ret_status = NFAVCOMP_GetAudioEncoding(audio_desc.type, prop->encoding);
        if (OK == ret_status)
        {
            ret_status = NFAVCOMP_GetComponentLanguage(AVCOMP_TYPE_AUDIO, comp_index, prop->language);
            if (OK == ret_status)
            {
                ret_status = NFAVCOMP_GetActiveComponentID(AVCOMP_TYPE_AUDIO, comp_index, prop->comp_id, AVCOMP_ID_MAX_LEN);
            }
            else
            {
                NF_ERROR_DBG(("GetActiveAudioCompsProperty: Error in NFAVCOMP_GetActiveComponentID, ret_status[%d]", ret_status));
            }
        }
        else
        {
            NF_ERROR_DBG(("GetActiveAudioCompsProperty: Error in NFAVCOMP_GetAudioEncoding, ret_status[%d]", ret_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("GetActiveAudioCompsProperty: Error in getting audio property for index[%d] ret_status[%d]", comp_index, ret_status));
    }
    return ret_status;
}

static STATUS GetAudioCompsProperty(LONG num_of_comp, COMP_PROP_VALUE *prop)
{
    USHORT  loop_idx = 0;
    STATUS  ret_status = ERROR;
    ENGINE_AUDIO_DESC audio_desc = {0};

    for (loop_idx = 0; loop_idx < num_of_comp; loop_idx++, prop++)
    {
        ret_status = NFAVCOMP_GetAudioInfo(loop_idx, &audio_desc);

        if (OK == ret_status)
        {
            prop->comp_type = AVCOMP_TYPE_AUDIO;

            if ((AUDIO_COMPONENT_CONTENT_TYPE_DUAL_MONO == audio_desc.content_type) ||
                (AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO == audio_desc.content_type))
            {
                prop->audio_chnls = 1;
            }
            else
            {
                prop->audio_chnls = 2;
            }

            if (AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED == audio_desc.content_type)
            {
                prop->audio_desc = TRUE;
            }
            else
            {
                prop->audio_desc = FALSE;
            }
            ret_status = NFAVCOMP_GetAudioEncoding(audio_desc.type, prop->encoding);

            if (OK == ret_status)
            {

                ret_status = NFAVCOMP_GetComponentLanguage(AVCOMP_TYPE_AUDIO, loop_idx, prop->language);

                if (OK == ret_status)
                {
                    ret_status = NFAVCOMP_GetComponentID(AVCOMP_TYPE_AUDIO, loop_idx, prop->comp_id, AVCOMP_ID_MAX_LEN);
                }
            }
        }
        if (OK != ret_status)
        {
            NF_ERROR_DBG(("GetAudioCompsProperty: Error in getting audio property for id[%d]", loop_idx));
            break;
        }
    }
    return ret_status;
}

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static STATUS GetSubtitleCompsProperty(LONG num_of_comp, COMP_PROP_VALUE *prop)
{
    USHORT  loop_idx = 0;
    STATUS  ret_status = ERROR;

    for (loop_idx = 0; loop_idx < num_of_comp; loop_idx++, prop++)
    {
        prop->comp_type = AVCOMP_TYPE_SUBTITLE;

        ret_status = NFAVCOMP_GetComponentLanguage(AVCOMP_TYPE_SUBTITLE, loop_idx, prop->language);
        if (OK == ret_status)
        {
            ret_status = NFAVCOMP_GetComponentID(AVCOMP_TYPE_SUBTITLE, loop_idx, prop->comp_id, AVCOMP_ID_MAX_LEN);
        }

        if (OK != ret_status)
        {
            NF_ERROR_DBG(("GetSubtitleCompsProperty: Error in getting subtitle property for id[%d]", loop_idx));
            break;
        }
    }
    return ret_status;
}

static STATUS GetActiveSubtitleCompsProperty(_in_ LONG num_of_comp, _out_ COMP_PROP_VALUE *prop, _in_ USHORT comp_index)
{
    STATUS  ret_status = ERROR;

    prop->comp_type = AVCOMP_TYPE_SUBTITLE;
    ret_status = NFAVCOMP_GetComponentLanguage(AVCOMP_TYPE_SUBTITLE, comp_index, prop->language);
    if (OK == ret_status)
    {
        ret_status = NFAVCOMP_GetActiveComponentID(AVCOMP_TYPE_SUBTITLE, comp_index, prop->comp_id, AVCOMP_ID_MAX_LEN);
    }
    else
    {
        NF_ERROR_DBG(("GetActiveSubtitleCompsProperty: Error in getting subtitle property for comp_index[%d] ret_status[%d]", comp_index, ret_status));
    }
    return ret_status;
}
#endif /* #ifdef FEATURE_ALL_SUBTITLING_SERVICES */
