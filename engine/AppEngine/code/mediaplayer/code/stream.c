/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Application engine client module                *
*  File Name           :  Stream.c                                            *
*  Author              :  Santosh K                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Stream                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.36.1.9  $$Author:   ruchid  $$Date:   Jul 11 2007 12:59:14  $ *
*                                                                             *
******************************************************************************/


/* Std includes */
#include <time.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "deviceman.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apievent.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_ieng.h"
#include "apimodem.h"
#include "apidld.h"
#include "apidev.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MSP Headers */
#include "mspif.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Engine Related includes */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"
#include "dvbeim.h"
#include "purchase.h"
#include "states.h"

#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "corestubs.h"
#include "blocked.h"
#include "onsim.h"
#include "biss.h"
#include "appmgr.h"
#include "ppcparams.h"
#include "session.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */
#include "timebasedblock.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

UBYTE   g_strm_comp_id = INVALID_COMP_ID;

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_STREAM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Macro to compare two ISO laguage codes. Reutns TRUE if both languages are same, FALSE otherwise. */
#define IS_SAME_LANGUAGE(lang1, lang2) (lang1[0] == lang2[0] && lang1[1] == lang2[1] && lang1[2] == lang2[2])

typedef struct _AV_BLOCKING_MODULE_DATA
{
    CONTEXT_ID context_id;
    ULONG         mask;
    BOOLEAN     pending_epg_request;
    BOOLEAN     hide;
} AV_BLOCKING_MODULE_DATA;

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
AUXILLARY_COMPONENT_INFORMATION *g_axilary_component_info = NULL;
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

static AV_BLOCKING_MODULE_DATA f_av_blocking_module_data[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};

static STATUS PurchaseStreamComponentTypeValuetoCoreValue(XULONG CompType, COMPONENT_TYPE *ct);

/* If Audio/Subtitle is overridden for a service in Live, overridden language will be
retained until user does Channel change to different service/ EPG tunes to Hidden service
/Play back of Recorded content. If user comes back to same service from Menu/ Standby/ Scan/Vod playback,
overridden Audio/Subtitle language will be retained */
static SERVICE_OVERRIDE_LANGUAGE_INFO f_serv_override_lang_info ;

#ifdef FEATURE_IP_PDL
/* Latish G - PDL changes */
StreamMonitorHandler streamMonitorCallback;
/* Latish G - PDL changes - END */
#endif /* FEATURE_IP_PDL */
#ifdef FEATURE_IP_PDL
/* Latish G - PDL changes */
/* Notifies the application when ready to play */
void
    NotifyJava_NotifyPPBStatus(_in_ ULONG monitor_id, _in_ ULONG program_id, _in_ ULONG ppc_state);

/* Exit ITV on recieving PPC */
 void
    ExitItvOnPPC(_in_ ULONG monitor_id, _in_ ULONG program_id, _in_ ULONG ppc_state);

/* KirtiK: PDL changes */
static XSTATUS
    CreateAndSetPPBParams(_in_ XPROGRAM_ID program_id,
                            _in_ PPB_CONFIG* ppb_config,
                             _out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE* params_handle,
                             _in_ BOOLEAN is_monitor_to_purchase);
/* KirtiK: PDL changes - END */

/* Latish G - PDL changes - END */

static void GetPPCconfigParams(_in_ BOOLEAN is_monitor_to_purchase,
                _out_ PPC_CONFIG_INTEPRETATION_TYPE *ppc_type,
                _out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);
#endif /* FEATURE_IP_PDL */

static STATUS GetComponentDescriptionInfo(_in_ UBYTE *component_desc, _in_ USHORT desc_length,
        _out_ COMPONENT_INFO *comp_info, _out_ UBYTE *description, _in_out_ USHORT *length);

static AUDIO_COMPONENT_CONTENT_TYPE
            GetAudioComponentContentType(AUDIO_COMPONENT_TYPE audio_type, UBYTE audio_content_type);

static void UpdateServiceOverrideLangInfoCache(_in_ LOCATOR *service_loc,
        _in_ ISO639 *language, _in_ COMPONENT_OVERRIDE_SELECTION_INFO *override_info,
        _in_ SUBTITLE_INFO *subtitle_info);

static STATUS SetOverrideLanguageInAdvance(_in_ XCONNECTION xconnection, _in_ XCONNTYPE next_xconn_type);

static void ResetServiceOverrideLanguageInfo(void);

static void SortSubtitleTrack(_in_out_ SUBTITLE_TRACK_INFO *track_info,
                _in_out_ USHORT *num_track_item);

static void SwapTrackEntries(_in_out_ SUBTITLE_TRACK_INFO *track_info1,
                _in_out_ SUBTITLE_TRACK_INFO *track_info2);

static BOOLEAN IsTuningToSameHybridService(_in_ SERVICE_REF *next_serv_ref);

static STATUS GetIndexFromContextID(_in_ CONTEXT_ID context_id, USHORT *context_index);

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
static STATUS ParseAuxAudioCompData(void *info_buffer, USHORT info_buffer_length, AUX_DATA_INFO** aux_data_info, USHORT *max_content);
static AUX_DATA_COMP_TYPE MapAuxComponentType(USHORT CompType);
/* retrieve the auxillary content info size for the component type passed */
static STATUS GetAndCacheStreamContentInfo(USHORT *size, USHORT auxillary_component_type, int *component_info_size, int *component_type);
static AUX_DATA_INFO* ParseAndGetRadioData(AUX_AUDIO_CONTENT *client_audio_config, void *info_buffer, USHORT info_buffer_length, USHORT *max_content);
static STATUS GetCurStreamAuxInfo(_out_ AUX_DATA_INFO** aux_data_info, _in_ AUX_DATA_COMP_TYPE component_type, _out_ USHORT *max_content);
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
static void RetrieveNUpdateLangCacheInfo(XCONNECTION decoder_xconn, SERVICE_REF *next_transition_serv_ref);
#endif /* FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE  Or FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */

#ifdef FEATURE_AMS
static STATUS LogAmsLanguage(_in_ AMS_ACTION_ID ams_action_id, _in_ AMS_LANGUAGE_SETTING_TYPE lang_setting_type,
    _in_ ISO639 old_lang, _in_ ISO639 new_lang);
#endif
/****************Functions Internal To AppEngine ******************************/

void
    STREAM_RegisterForXDebug()
    {
        EPGE_ENTRY_DBG(("STREAM_RegisterForXDebug"));
        APPDebugRegisterCompXDebug("STRM:EPGE",&g_strm_comp_id);
        EPGE_EXIT_DBG(("STREAM_RegisterForXDebug"));
    }

/*********************External Functions exposed*****************************/

STATUS ENGAPIStreamGetComponentDescription(_in_ USHORT component_type,
    _in_ USHORT component_tag, _in_  XCONNECTION xconn, _out_ UBYTE *description,
    _in_out_ USHORT *descrip_len)
{
    LOCATOR locator = {0};
    LOCATOR evt_locator = {0};
    XCONNECTION decoder_xconn;
    COMPONENT_DESC_DATA desc_data = {{0},0,0};
    STATUS status = ERROR;
    UBYTE desc_buffer[MAX_STRING_LEN] = {0};
    USHORT desc_buffer_len = MAX_STRING_LEN;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetComponentDescription"));

    if (NULL == description || NULL == descrip_len)
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetComponentDescription <Invalid params>"));
        return ERROR;
    }

    ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn,  (STREAM_TYPE *)&stream_type);

    if (xconn == decoder_xconn)
    {
        STREAMSTATE_GetCurrentLiveLocator(&locator);

        EPGE_DBG(("ENGAPIStreamGetComponentDescription: streamType[%d]",
            stream_type));

        /*
         * For Live stream, Engine need to give the event locator for which event
         * component description is required.
         * For playback(review buffer/recorded), Engine no need to give any event locator.
         * Core will automatically fetch the current playing event information from
         * hard disk with help of X-Connection.
         */
        if ((stream_type != STREAM_TYPE_LIVE) ||
            (OK == DVBEIM_GetCurrentEventLocator(&locator, &evt_locator)))
        {
            desc_data.component_tag = (COMPONENT_TAG)component_tag;
            desc_data.event_ref = evt_locator.loc.evt_ref;
            EPGE_DBG(("ENGAPIStreamGetComponentDescription: comp_type[%d] tag[%d] loc[%d:%d:%d]",
                component_type, component_tag,evt_locator.loc.evt_ref.event_id,
                evt_locator.loc.evt_ref.service_id, evt_locator.loc.evt_ref.transport_stream_id,
                evt_locator.loc.evt_ref.original_network_id));

            status = APIGetComponentDescriptor(xconn, EIT_PF, &desc_data,
                        (void*)desc_buffer, &desc_buffer_len);

            if (status == OK)
            {
                GetComponentDescriptionInfo(desc_buffer, desc_buffer_len, NULL, description, descrip_len);
            }
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIStreamGetComponentDescription: Invalid xconnection"));
    }

    EPGE_DBG(("ENGAPIStreamGetComponentDescription:APIGetComponentDescriptor status[%d]",
        status));

    EPGE_EXIT_DBG(("ENGAPIStreamGetComponentDescription"));
    return status;
}

XSTATUS
    ENGAPIStreamGetAudioTrackCount(_out_ USHORT* audio_tracks_count, _in_  XCONNECTION xconn)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        LOCATOR locator;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetAudioTrackCount"));
        EPGE_DBG(("ENGAPIStreamGetAudioTrackCount: called for xconn = %u",xconn));

        ENGAPIStreamStateGetServiceLocator(xconn, &locator);
        xstatus = APINumAudioLangs((const SERVICE_REF *)&(locator.loc.srv_ref), audio_tracks_count, xconn);

        EPGE_DBG(("ENGAPIStreamGetAudioTrackCount return Status = %d,audio_tracks_count = %d loc[%d:%d:%d]",
                        xstatus,*audio_tracks_count,locator.loc.srv_ref.service_id,
                        locator.loc.srv_ref.transport_stream_id,locator.loc.srv_ref.original_network_id));

        EPGE_EXIT_DBG((" ENGAPIStreamGetAudioTrackCount"));

        return xstatus;
    }

XSTATUS ENGAPIStreamGetActiveAudioTrack(_out_ USHORT *audio_index, _in_ XCONNECTION xconn)
{
    XSTATUS         xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetActiveAudioTrack"));

    if (NULL == audio_index)
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetActiveAudioTrack <Invalid Params>"));
        return xstatus;
    }

    EPGE_DBG(("ENGAPIStreamGetActiveAudioTrack: called for xconn = %u",xconn));
    if (APIEnquireCurrentAudioIndex(xconn, audio_index) == OK)
    {
        EPGE_DBG(("ENGAPIStreamGetActiveAudioTrack: current audio index[%d]",
                                                *audio_index));
        xstatus = XSTATUS_OK;
    }
    else
    {
        EPGE_DBG(("ENGAPIStreamGetActiveAudioTrack: APIEnquireCurrentAudioIndex <ERROR>"));
    }

    EPGE_DBG(("ENGAPIStreamGetActiveAudioTrack return Status = %d",xstatus));
    EPGE_EXIT_DBG(("ENGAPIStreamGetActiveAudioTrack"));
    return xstatus;
}

XSTATUS ENGAPIStreamGetAudioTrackDesc(_in_ USHORT audio_index,
        _out_ ENGINE_AUDIO_DESC* engine_audio_desc, _in_  XCONNECTION xconn)
{
    XSTATUS     xstatus = XSTATUS_ERROR;
    LOCATOR locator = {0};
    LOCATOR evt_locator = {0};
    USHORT audio_desc_cnt = 1;
    AUDIO_DESC_EX audio_desc = {0};
    COMPONENT_INFO comp_info = {0};
    COMPONENT_DESC_DATA desc_data = {{0},0,0};
    UBYTE desc_buffer[MAX_STRING_LEN] = {0};
    USHORT desc_buffer_len = MAX_STRING_LEN;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetAudioTrackDesc"));
    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc called for index %d, xconn = %ld",audio_index,xconn));

    ENGAPIStreamStateGetServiceLocator(xconn, &locator);
    STREAMSTATE_GetStreamType(xconn, &stream_type);
    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc xconn[%d] loc[%d:%d:%d] stream_type[%d]",
                        xconn, locator.loc.srv_ref.service_id, locator.loc.srv_ref.transport_stream_id,
                        locator.loc.srv_ref.original_network_id, stream_type));

    xstatus = APIGetAudioLangDescEx(xconn, &(locator.loc.srv_ref), audio_index, &audio_desc_cnt, &audio_desc);
    if (OK == xstatus)
    {
        /*
            * Broadcaster can give component description in EIT table via component
            * descriptor and that component descriptor and audio stream are associated
            * with component tag.
            */
        engine_audio_desc->component_tag = audio_desc.component_tag;
        engine_audio_desc->lang = audio_desc.lang;
        engine_audio_desc->type = audio_desc.type;
        EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc: index[%d] type[%d] lang[%c%c%c] tag[%d] streamType[%d]",
            audio_index, audio_desc.type,
            engine_audio_desc->lang.lang[0], engine_audio_desc->lang.lang[1],
            engine_audio_desc->lang.lang[2], audio_desc.component_tag,
            stream_type));

        if (INVALID_COMPONENT_TAG != audio_desc.component_tag)
        {
            /*
                * For Live stream, Engine need to give the event locator for which event
                * component description is required.
                * For playback(review buffer/recorded), Engine no need to give any event locator.
                * Core will automatically fetch the current playing event information from
                * hard disk with help of X-Connection.
                */
            if ((stream_type != STREAM_TYPE_LIVE) ||
                (OK == DVBEIM_GetCurrentEventLocator(&locator,
                            &evt_locator)))
            {
                desc_data.component_tag = audio_desc.component_tag;
                desc_data.event_ref = evt_locator.loc.evt_ref;

                if (OK == APIGetComponentDescriptor(xconn, EIT_PF,
                            &desc_data,(void*)desc_buffer,&desc_buffer_len))
                {
                    GetComponentDescriptionInfo (desc_buffer,
                        desc_buffer_len, &comp_info, NULL, NULL);
                    engine_audio_desc->content_type = GetAudioComponentContentType(engine_audio_desc->type,
                                                        comp_info.component_type);
                    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc: contentType[%d]",
                        engine_audio_desc->content_type));
                }
            }
        }
    }

    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc return Status = %d",xstatus));
    EPGE_EXIT_DBG(("ENGAPIStreamGetAudioTrackDesc"));
    return xstatus;
}

XSTATUS ENGAPIStreamGetAudioTrackList(_out_ AUDIO_DESC_EX *audio_desc,
    _in_out_ USHORT *audio_tracks_count, _out_ USHORT *active_idx, _in_ XCONNECTION xconn)
{
    STATUS          status = ERROR;
    XSTATUS         xstatus = XSTATUS_INVALID_PARAMS;
    LOCATOR         loc = {0};
    USHORT          audio_numbers = 0;

    if (!audio_desc || !audio_tracks_count || !active_idx)
    {
        EPGE_DBG(("ENGAPIStreamGetAudioTrackList: Invalid/NULL Parameter"));
        goto Exit;
    }

    status = ENGAPIStreamStateGetServiceLocator(xconn, &loc);
    if (OK != status)
    {
        EPGE_DBG(("ENGAPIStreamGetAudioTrackList: Failed to Get Service Locator. xconn:%d", xconn));
        goto Exit;
    }
    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc loc[%d:%d:%d]",
        loc.loc.srv_ref.service_id, loc.loc.srv_ref.transport_stream_id,
        loc.loc.srv_ref.original_network_id));

    if (OK != (status = APIGetAudioLangDescEx(xconn, &(loc.loc.srv_ref), 0,
        audio_tracks_count, audio_desc)))
    {
        EPGE_DBG(("ENGAPIStreamGetAudioTrackList: Failed to get Audio Desc. xstatus:%d", status));
        goto Exit;
    }

#ifdef _DEBUG
    {
        USHORT idx = 0;

        for (idx = 0; idx < *audio_tracks_count; idx++)
        {
            EPGE_DBG(("ENGAPIStreamGetAudioTrackList: index[%d] type[%d] lang[%c%c%c] tag[%d]",
                idx, audio_desc[idx].type, audio_desc[idx].lang.lang[0], audio_desc[idx].lang.lang[1],
                audio_desc[idx].lang.lang[2], audio_desc[idx].component_tag, audio_numbers));
        }
    }
#endif

    if (OK != (status = APIEnquireCurrentAudioIndex(xconn, active_idx)))
    {
        EPGE_DBG(("ENGAPIStreamGetAudioTrackList: APIEnquireCurrentAudioIndex <ERROR>"));
        goto Exit;
    }

    EPGE_DBG(("ENGAPIStreamGetAudioTrackList: current audio index[%d]", *active_idx));
    xstatus = XSTATUS_OK;

Exit:
    return xstatus;
}

XSTATUS
    ENGAPIStreamSetActiveAudioTrack(_in_ USHORT audio_index, _in_ XCONNECTION xconn)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        ISO639 new_audio_language = {{0}};
        ENGINE_AUDIO_DESC  audio_desc = {0};
        XCONNECTION decoder_xconn;
        LOCATOR locator = {0};
        COMPONENT_OVERRIDE_SELECTION_INFO info = {0};
        SUBTITLE_INFO subtitle_info = {0};

#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
        SERVICE_OVERRIDE_LANGAUGE_PREFERENCE serv_lang_pref = {{0},{{0}}};
#endif
#ifdef FEATURE_AMS
        STATUS status = ERROR;
        LANG_PREF preference = DEFAULT_LANG;
        ISO639 current_audio_lang = {{0}};
        AMS_DATA_BUCKET data = {{0}};
#endif /* FEATURE_AMS */

        EPGE_ENTRY_DBG(("ENGAPIStreamSetActiveAudioTrack"));
        EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack called for xconn = %ld",xconn));

        ENGAPIStreamStateGetServiceLocator(xconn, &locator);
        if (XSTATUS_OK == ENGAPIStreamGetAudioTrackDesc(audio_index,&audio_desc, xconn))
        {
            memcpy(&new_audio_language, &audio_desc.lang, sizeof(ISO639));

            /* Caching the current audio language to log to AMS module */
#ifdef FEATURE_AMS
            status = APIEnquireCurrentAudioLanguage(&preference,
                        &current_audio_lang, xconn);
#endif /* FEATURE_AMS */

#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
            /* Core will persist the override audio language only for live. */
            serv_lang_pref.service_ref = locator.loc.srv_ref;
            serv_lang_pref.override_lang = new_audio_language;
            info.comp_type = CT_AUDIO;
            info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
            info.value.index = 0;

            EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack:lang[%c:%c:%c] ser_ref[%d:%d:%d]",
                serv_lang_pref.override_lang.lang[0],
                serv_lang_pref.override_lang.lang[1],
                serv_lang_pref.override_lang.lang[2],
                locator.loc.srv_ref.service_id,
                locator.loc.srv_ref.transport_stream_id,
                locator.loc.srv_ref.original_network_id));

            if (APISelectAndStoreOverrideLanguage(xconn, &serv_lang_pref, &info) == XSTATUS_OK)
            {
                xstatus = XSTATUS_OK;
            }
#else
            EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack:lang[%c:%c:%c]",
                new_audio_language.lang[0],
                new_audio_language.lang[1],
                new_audio_language.lang[2],
                locator.loc.srv_ref.service_id,
                locator.loc.srv_ref.transport_stream_id,
                locator.loc.srv_ref.original_network_id));

            if (APISetAudioPreferenceLanguage(OVERRIDE_LANG, &new_audio_language) == XSTATUS_OK)
            {
                xstatus = XSTATUS_OK;
            }
#endif
        }

        EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack: xstatus = %u",xstatus));
        if (xstatus == XSTATUS_OK)
        {
            /* Logging the Audio language change to AMS module */
#ifdef FEATURE_AMS
            status = LogAmsLanguage(AMS_ACTION_ID_CHANGED, AMS_LANGUAGE_SETTING_AUDIO_OVERRIDE, current_audio_lang, new_audio_language);
#endif /* FEATURE_AMS */

            info.comp_type = CT_AUDIO;
            UpdateServiceOverrideLangInfoCache(&locator,
                &new_audio_language, &info, &subtitle_info);
        }

        EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack return Status = %d",xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamSetActiveAudioTrack"));
        return xstatus;
    }

#ifdef FEATURE_MR_DVR_SERVER
STATUS ENGAPIStreamGetStreamingClientList(_in_ UBYTE client_ip_list[][IPV6_ADDRESS_LENGTH],
                                          _in_out_ ULONG *sessions_count)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG list_cnt = 0;
    UBYTE *temp = NULL;
    ARA_STREAMING_SESSION_INFO strm_session_info[MAX_CLIENTS_SUPPORTED] = {0};

    EPGE_ENTRY_DBG(("ENGAPIStreamGetStreamingClientList"));

    if(sessions_count != NULL && client_ip_list != NULL)
    {
        EPGE_DBG(("ENGAPIStreamGetStreamingClientList:i/p sessions_count:[%d]",
                                  *sessions_count));

        /* TODO:When MRDVR server support for DVR Lite Box is enabled the below API calls
           need to be routed via XWRAP API's */
        xstatus = ARA_GetRemoteStreamingClients(strm_session_info, sessions_count);

        if (xstatus == XSTATUS_OK)
        {
            for (list_cnt = 0; list_cnt < *sessions_count; list_cnt++)
            {
                temp = &(strm_session_info[list_cnt].IpAddress);
                sprintf(client_ip_list[list_cnt], "%d.%d.%d.%d",
                                   temp[0],temp[1],temp[2],temp[3]);
            }

            status = OK;
        }

        EPGE_DBG(("ENGAPIStreamGetStreamingClientList: status:[%d],"
            "o/p sessions_count:[%d]", status, *sessions_count));
    }
    EPGE_EXIT_DBG(("ENGAPIStreamGetStreamingClientList"));
    return status;
}
#endif /* #ifdef FEATURE_MR_DVR_SERVER */

/***********************Subtitle Track Implementation***************************/
#ifdef FEATURE_ALL_SUBTITLING_SERVICES

XSTATUS
    ENGAPIStreamGetSubtitleTrackCount (_out_ USHORT* subtitle_count, _in_ XCONNECTION xconn)
    {
        XSTATUS     xstatus = XSTATUS_ERROR;
        XCONNECTION decoder_xconn;
        LOCATOR     locator;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetSubtitleTrackCount "));
        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackCount called for xconn = %ld",xconn));

        ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn,  (STREAM_TYPE *)NULL);
        STREAMSTATE_GetCurrentLiveLocator(&locator);

        if( xconn == decoder_xconn )
        {
            xstatus = APINumSubtitleLangs( (const SERVICE_REF *)&( locator.loc.srv_ref), subtitle_count ,xconn);
        }
        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackCount return Status = %d,subtitle_count = %d",xstatus,*subtitle_count));
        EPGE_EXIT_DBG((" ENGAPIStreamGetSubtitleTrackCount"));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamGetSubtitleTrackIndexes(_in_ XCONNECTION xconn,
            _in_ SUBTITLE_TRACK_FILTER *track_filter,
            _in_out_ USHORT *track_count, _out_ USHORT* track_indexes)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        SUBTITLE_TRACK_INFO *track_info = NULL;
        XCONNECTION decoder_xconn = XCONNECTION_INVALID;
        LOCATOR locator = {0};
        ENGINE_SUBTITLE_PROPERTIES subt_prop = {{{0}},{0}};
        USHORT count = 0;
        USHORT num_track_item = 0;
        BOOLEAN track_filtered = FALSE;
        BOOLEAN type_filtered = FALSE;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetSubtitleTrackIndexes"));
        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackIndexes called for xconn = %ld",xconn));

        if ((track_indexes == NULL) || (track_count == NULL) ||
            (*track_count == 0) || (track_filter == NULL))
        {
            EPGE_DBG(("ENGAPIStreamGetSubtitleTrackIndexes: <INVALID input params>"));
            return xstatus;
        }

        EPGE_DBG(("list_type_mask[0x%X] sub_type_mask[0x%X] track_type_mask[0x%X] track_count[%d]",
                   track_filter->list_type_mask, track_filter->sub_type_mask, track_filter->track_type_mask, *track_count));

            ENGAPIStreamStateGetCurrentDecoderInfo(&decoder_xconn, (STREAM_TYPE *)NULL);
            STREAMSTATE_GetCurrentLiveLocator(&locator);


        if (xconn == decoder_xconn)
        {
            track_info = (SUBTITLE_TRACK_INFO *)APIMalloc(
                            (*track_count * sizeof(SUBTITLE_TRACK_INFO)));
            if (track_info != NULL)
            {
                memset(track_info, 0x00, (*track_count * sizeof(SUBTITLE_TRACK_INFO)));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamGetSubtitleTrackIndexes: <MALLOC failed[%d]>",
                                 (*track_count * sizeof(SUBTITLE_TRACK_INFO))));
                return xstatus;
            }

            for (count = 0; count < *track_count; count++)
            {
                track_filtered = type_filtered = FALSE;

                xstatus = ENGAPIStreamGetSubtitleTrackProperties(count, xconn, &subt_prop);

                EPGE_DBG(("ENGAPIStreamGetSubtitleTrackIndexes: ENGAPIStreamGetSubtitleTrackProperties: status[%d] lang[%c%c%c] std[%d] type[%d]",
                   xstatus, subt_prop.iso_lang.lang[0], subt_prop.iso_lang.lang[1], subt_prop.iso_lang.lang[2],
                   subt_prop.info.standard, subt_prop.info.sub_type));

                if (xstatus == OK)
                {
                    if (((track_filter->track_type_mask & SUBTITLE_TRACK_TYPE_MASK_DVB) &&
                        (subt_prop.info.standard == STANDARD_DVB_SUBTITLE)) ||
                        ((track_filter->track_type_mask & SUBTITLE_TRACK_TYPE_MASK_TTXT) &&
                        (subt_prop.info.standard == STANDARD_TXT_SUBTITLE)) ||
                        ((track_filter->track_type_mask & SUBTITLE_TRACK_TYPE_MASK_SCTE27) &&
                        (subt_prop.info.standard == STANDARD_SCTE_SUBTITLE)) ||
                        ((track_filter->track_type_mask & SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708) &&
                        (subt_prop.info.standard == STANDARD_CC708)) ||
                        ((track_filter->track_type_mask & SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608) &&
                        (subt_prop.info.standard == STANDARD_CC608)))
                    {
                        EPGE_DBG(("Track filtered - index[%d]", count));
                        track_filtered = TRUE;
                    }

                    if (((track_filter->sub_type_mask & SUBTITLE_TYPE_MASK_NONE) &&
                        (subt_prop.info.sub_type == SUBTITLE_TYPE_NONE)) ||
                        ((track_filter->sub_type_mask & SUBTITLE_TYPE_MASK_NORMAL) &&
                        (subt_prop.info.sub_type == SUBTITLE_TYPE_NORMAL)) ||
                        ((track_filter->sub_type_mask & SUBTITLE_TYPE_MASK_HARD_OF_HEARING) &&
                        (subt_prop.info.sub_type == SUBTITLE_TYPE_HARD_OF_HEARING)))
                    {
                        EPGE_DBG(("Type filtered - index[%d]", count));
                        type_filtered = TRUE;
                    }

                    /* Select if both track and type filtered */
                    if ((track_filtered == TRUE) && (type_filtered == TRUE))
                    {
                        track_info[num_track_item].index = count;

                        track_info[num_track_item].isolang.lang[0] = subt_prop.iso_lang.lang[0];
                        track_info[num_track_item].isolang.lang[1] = subt_prop.iso_lang.lang[1];
                        track_info[num_track_item].isolang.lang[2] = subt_prop.iso_lang.lang[2];

                        track_info[num_track_item].track_type = subt_prop.info.standard;
                        track_info[num_track_item].subtitle_type = subt_prop.info.sub_type;
                        num_track_item++;
                        EPGE_DBG(("Copied - total[%d]", num_track_item));
                    }
                }
            }

            switch (track_filter->list_type_mask)
            {
                case SUBTITLE_LIST_TYPE_MASK_UNIQUE:
                    SortSubtitleTrack(track_info, &num_track_item);
                    break;
                case SUBTITLE_LIST_TYPE_MASK_ALL:
                default:
                    break;
            }

            for (count = 0; count < num_track_item; count++)
            {
                track_indexes[count] = track_info[count].index;
                EPGE_DBG(("ENGAPIStreamGetSubtitleTrackIndexes: index[%d] track_index[%d]",
                   count, track_indexes[count]));
            }

            *track_count = num_track_item;

            APIFree(track_info);
            track_info = NULL;
        }

        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackIndexes: status[%d] track_count[%d]",
                   xstatus, *track_count));
        EPGE_EXIT_DBG(("ENGAPIStreamGetSubtitleTrackIndexes"));

        return xstatus;
    }

static void SortSubtitleTrack(_in_out_ SUBTITLE_TRACK_INFO *track_info,
            _in_out_ USHORT *num_track_item)
{
    STATUS status = ERROR;
    SUBTITLE_STANDARD *lang_std = NULL;
    USHORT num_std = 0;
    USHORT index1 = 0;
    USHORT index2 = 1;
    USHORT index_std = 0;
    USHORT swap_index = 0;
    BOOLEAN option1Selected = FALSE;
    BOOLEAN option2Selected = FALSE;

    EPGE_DBG(("SortSubtitleTrack: num_track_item[%d] received", *num_track_item));

    status = CLIENT_GetSubtitlePreferenceOrder(&lang_std, &num_std);
    EPGE_DBG(("SortSubtitleTrack: CLIENT_GetSubtitlePreferenceOrder: status[%d] num_std[%d]",
               status, num_std));

    if (status == ERROR)
    {
        EPGE_DBG(("SortSubtitleTrack: Client subtitle preference order not defined"));
        return;
    }

    /* Move the duplicate entries to the end of the list */
    while (index1 < (*num_track_item - 1))
    {
        EPGE_DBG(("Iteration<MAIN>: <%d>", index1));
        while (index2 < *num_track_item)
        {
            EPGE_DBG(("Iteration<SUB>: <%d> <%d>", index1, index2));
            option1Selected = option2Selected = FALSE;
            if ((track_info[index1].isolang.lang[0]== track_info[index2].isolang.lang[0])&&
                 (track_info[index1].isolang.lang[1]== track_info[index2].isolang.lang[1])&&
                 (track_info[index1].isolang.lang[2]== track_info[index2].isolang.lang[2]))
            {
                EPGE_DBG(("MATCH found at: <%d> <%d>", index1, index2));

                /* If both languages are same then find the lowest preference
                 * track type from client define and move it to end.
                 */
                for (index_std = 0; index_std < num_std; index_std ++)
                {
                    if (track_info[index1].track_type == lang_std[index_std])
                    {
                        swap_index = index2;
                        option1Selected = TRUE;
                        break;
                    }
                    else if (track_info[index2].track_type == lang_std[index_std])
                    {
                        swap_index = index1;
                        option2Selected = TRUE;
                        break;
                    }
                }

                /* Move the lowest preference track to end of the list and
                 * reduce the num item to avoid compare again.
                 */
                if ((option1Selected == TRUE) || (option2Selected == TRUE))
                {
                    *num_track_item -= 1;

                    EPGE_DBG(("SWAPPED at: <%d> of <%c%c%c> <numitem-%d>",
                        swap_index, track_info[*num_track_item].isolang.lang[0],
                        track_info[*num_track_item].isolang.lang[1],
                        track_info[*num_track_item].isolang.lang[2],*num_track_item));

                    track_info[swap_index].index = track_info[*num_track_item].index;
                    track_info[swap_index].subtitle_type = track_info[*num_track_item].subtitle_type;
                    track_info[swap_index].track_type = track_info[*num_track_item].track_type;
                    track_info[swap_index].isolang.lang[0] = track_info[*num_track_item].isolang.lang[0];
                    track_info[swap_index].isolang.lang[1] = track_info[*num_track_item].isolang.lang[1];
                    track_info[swap_index].isolang.lang[2] = track_info[*num_track_item].isolang.lang[2];
                }
                else
                {
                    index2++;
                }
            }
            else
            {
                index2++;
            }
        }
        index1 ++;
        index2 = index1 + 1;
    }

    /* Sort the list once again to get index as arrived order */
    for (index1 = 0; index1 < *num_track_item - 1; index1 ++)
    {
        for (index2 = index1 + 1; index2 < *num_track_item; index2 ++)
        {
            if (track_info[index1].index > track_info[index2].index)
            {
                SwapTrackEntries(&track_info[index1], &track_info[index2]);
            }
        }
    }

    EPGE_DBG(("SortSubtitleTrack: num_track_item[%d]", *num_track_item));
}

static void SwapTrackEntries(_in_out_ SUBTITLE_TRACK_INFO *track_info1,
                _in_out_ SUBTITLE_TRACK_INFO *track_info2)
{
    SUBTITLE_TRACK_INFO temp_track = {0};

    temp_track.index = track_info1->index;
    temp_track.subtitle_type = track_info1->subtitle_type;
    temp_track.track_type = track_info1->track_type;
    temp_track.isolang.lang[0] = track_info1->isolang.lang[0];
    temp_track.isolang.lang[1] = track_info1->isolang.lang[1];
    temp_track.isolang.lang[2] = track_info1->isolang.lang[2];

    track_info1->index = track_info2->index;
    track_info1->subtitle_type = track_info2->subtitle_type;
    track_info1->track_type = track_info2->track_type;
    track_info1->isolang.lang[0] = track_info2->isolang.lang[0];
    track_info1->isolang.lang[1] = track_info2->isolang.lang[1];
    track_info1->isolang.lang[2] = track_info2->isolang.lang[2];

    track_info2->index = temp_track.index;
    track_info2->subtitle_type = temp_track.subtitle_type;
    track_info2->track_type = temp_track.track_type;
    track_info2->isolang.lang[0] = temp_track.isolang.lang[0];
    track_info2->isolang.lang[1] = temp_track.isolang.lang[1];
    track_info2->isolang.lang[2] = temp_track.isolang.lang[2];
}

XSTATUS
    ENGAPIStreamGetActiveSubtitleTrack(_out_ USHORT* subtitle_index,
        _in_ XCONNECTION xconn)
    {
        XSTATUS       xstatus           = XSTATUS_ERROR;
        LANG_PREF     preference        = DEFAULT_LANG;
        ISO639        current_language   = {{0}};
        ISO639        temp_language      = {{0}};
        XCONNECTION   decoder_xconn     = XCONNECTION_INVALID;
        LOCATOR       locator = {0};
        SUBTITLE_INFO subt_info = {0};
        SUBTITLE_INFO cur_subt_info = {0};
        USHORT        num_of_subtitles  = 0;
        USHORT        counter           = 0;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetActiveSubtitleTrack"));
        EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack called for xconn = %ld",xconn));

        ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn, (STREAM_TYPE *)NULL);
        EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack: decoder_xconn[%ld]", decoder_xconn));

        STREAMSTATE_GetCurrentLiveLocator(&locator);

        xstatus = APIGetCurrentSubtitleInfo(&preference, &current_language, &cur_subt_info, xconn);
        EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack: APIGetCurrentSubtitleInfo status[%ld] lang[%c%c%c] std[%d] type[%d]",
                    xstatus, current_language.lang[0], current_language.lang[1], current_language.lang[2],
                    cur_subt_info.standard, cur_subt_info.sub_type));

        xstatus |= ENGAPIStreamGetSubtitleTrackCount(&num_of_subtitles, xconn);
        EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack: ENGAPIStreamGetSubtitleTrackCount status[%ld] num subt[%d]",
                    xstatus, num_of_subtitles));

        if ((xconn == decoder_xconn) && (xstatus == XSTATUS_OK))
        {
            /*
            If subtitles in default language are DISABLED and Selected subtitles for the stream are DEFAULT,
             selected subtitle language should n't get listed as active in Language Banner, hence return ERROR,
            Else
            return Active subtitle index.
            */
            if (!((TRUE == CLIENT_DisableSubtitlesInDefaultLanguage()) && (preference == DEFAULT_LANG)))
            {
                for (counter = 0; counter <num_of_subtitles; counter++)
                {
                    xstatus = APIGetSubtitleInfo((const SERVICE_REF *)&(locator.loc.srv_ref),
                                counter, &temp_language, &subt_info, xconn);
                    EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack: APIGetSubtitleInfo status[%ld] <indx-%d> lang[%c%c%c] std[%d] type[%d]",
                        xstatus, counter, temp_language.lang[0], temp_language.lang[1],
                        temp_language.lang[2], subt_info.standard, subt_info.sub_type));

                    if (xstatus == XSTATUS_OK)
                    {
                        if ((temp_language.lang[0]== current_language.lang[0]) &&
                            (temp_language.lang[1]== current_language.lang[1]) &&
                            (temp_language.lang[2]== current_language.lang[2]) &&
                            (cur_subt_info.standard == subt_info.standard) &&
                            (cur_subt_info.sub_type == subt_info.sub_type))
                        {
                            *subtitle_index = counter;
                            xstatus = XSTATUS_OK;
                            break;
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIStreamGetActiveSubtitleTrack: APIGetSubtitleInfo() returned ERROR!"));
                    }
                }
            }
        }
        EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack: status[%d] *subtitle_index[%d]",
                    xstatus, *subtitle_index));
        EPGE_EXIT_DBG((" ENGAPIStreamGetActiveSubtitleTrack"));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamSetActiveSubtitleTrack(
        _in_ USHORT subtitle_index, _in_ XCONNECTION xconn)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = NOT_OK;
        ISO639 language = {{0}};
        XCONNECTION decoder_xconn;
        LOCATOR locator = {0};
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;
        SUBTITLE_INFO subtitle_info = {0};
        COMPONENT_OVERRIDE_SELECTION_INFO info = {0};
#ifdef FEATURE_AMS
        AMS_DATA_BUCKET data = {{0}};
        ENGINE_SUBTITLE_PROPERTIES current_subtitle_prop = {{{0}},{0}};
#endif /* FEATURE_AMS */

        EPGE_ENTRY_DBG(("ENGAPIStreamSetActiveSubtitleTrack"));
        EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack called for subtitle_index = %d xconn = %ld",
                    subtitle_index,xconn));

        ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn,  (STREAM_TYPE *)&stream_type);
        EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack: ENGAPIStreamStateGetCurrentDecoderInfo: decoder_xconn[%d]",
                   decoder_xconn));

        STREAMSTATE_GetCurrentLiveLocator(&locator);

        status = APIGetSubtitleInfo((const SERVICE_REF *)&(locator.loc.srv_ref),
                    subtitle_index, &language, &subtitle_info, xconn);
        EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack: APIGetSubtitleInfo: status[%d] lang[%c%c%c] std[%d] type[%d]",
                   status, language.lang[0], language.lang[1], language.lang[2],
                       subtitle_info.standard, subtitle_info.sub_type));

        if ((xconn == decoder_xconn) && (status == OK))
        {
            /* Caching the current subtitle language to log to AMS module */
#ifdef FEATURE_AMS
            xstatus = ENGAPIStreamGetCurrentSubtitleTrackProperties(
                        xconn, &current_subtitle_prop);
            EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack: "
                "ENGAPIStreamGetCurrentSubtitleTrackProperties: xstatus[%ld] "
                "lang[%c%c%c] std[%d] type[%d]",
                        xstatus, current_subtitle_prop.iso_lang.lang[0],
                        current_subtitle_prop.iso_lang.lang[1],
                        current_subtitle_prop.iso_lang.lang[2],
                        current_subtitle_prop.info.standard,
                        current_subtitle_prop.info.sub_type));
#endif /* FEATURE_AMS */

            info.comp_type = CT_SUBTITLES;
            info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
            info.value.index = 0;

            /* The functionality of FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE  Or FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
             * supported internally by CORE in the new interface */
            if (APISetSubtitlePreferenceLanguageEx(OVERRIDE_LANG, &language,
                    xconn, &subtitle_info) == OK)
            {
                xstatus = XSTATUS_OK;
            }

            EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack: xstatus = %u",xstatus));
            if (xstatus == XSTATUS_OK)
            {
                /* Logging the Subtitle language change to AMS module */
#ifdef FEATURE_AMS
                status = LogAmsLanguage(AMS_ACTION_ID_VIEWED, AMS_LANGUAGE_SETTING_SUBTITLE_OVERRIDE, current_subtitle_prop.iso_lang, language);
#endif /* FEATURE_AMS */

                info.comp_type = CT_SUBTITLES;
                UpdateServiceOverrideLangInfoCache(&locator, &language, &info, &subtitle_info);
            }
        }
        EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack return Status = %d",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamSetActiveSubtitleTrack "));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamGetSubtitleTrackProperties(_in_ USHORT subtitle_index,
        _in_ XCONNECTION xconn, _out_ ENGINE_SUBTITLE_PROPERTIES *subt_prop)
    {
        XSTATUS     xstatus = XSTATUS_ERROR;
        XCONNECTION decoder_xconn;
        LOCATOR     locator;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetSubtitleTrackProperties"));
        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties called for subtitle_index = %d xconn = %ld",
            subtitle_index, xconn));

        ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn, (STREAM_TYPE *)NULL);
        STREAMSTATE_GetCurrentLiveLocator(&locator);
            if (xconn == decoder_xconn)
            {
                if (APIGetSubtitleInfo((const SERVICE_REF *)&(locator.loc.srv_ref),
                    subtitle_index, &subt_prop->iso_lang, &subt_prop->info, xconn) == OK)
                {
                    xstatus = XSTATUS_OK;
                }
            }
        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties Status = %d",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamGetSubtitleTrackProperties"));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamGetCurrentSubtitleTrackProperties(_in_ XCONNECTION xconn,
        _out_ ENGINE_SUBTITLE_PROPERTIES *subt_prop)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        XCONNECTION decoder_xconn = XCONNECTION_INVALID;
        LANG_PREF preference = DEFAULT_LANG;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetCurrentSubtitleTrackProperties"));
        EPGE_DBG(("ENGAPIStreamGetCurrentSubtitleTrackProperties called for xconn = %ld", xconn));

        ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn, (STREAM_TYPE *)NULL);

        if (xconn == decoder_xconn)
        {
            if (APIGetCurrentSubtitleInfo(&preference, &subt_prop->iso_lang,
                        &subt_prop->info, xconn) == OK)
            {
                xstatus = XSTATUS_OK;
            }
        }
        EPGE_DBG(("ENGAPIStreamGetCurrentSubtitleTrackProperties Status = %d",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamGetCurrentSubtitleTrackProperties"));

        return xstatus;
    }

/* Enable/Disable subtitles for the current stream */
STATUS
    ENGAPIStreamDisplaySubtitles(_in_ BOOLEAN subtitle_supported)
    {
        XSTATUS  status = ERROR;
        XCONNECTION xconnection = XCONNECTION_INVALID;
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;
        SUBTITLE_USER_PREF subt_pref = PREF_ENABLE_INVALID;

        EPGE_ENTRY_DBG(("ENGAPIStreamDisplaySubtitles"));
        EPGE_DBG(("ENGAPIStreamDisplaySubtitles subtitle_supported = %d",subtitle_supported));

        status = ENGAPIStreamStateGetCurrentDecoderInfo (&xconnection, &stream_type);
        EPGE_DBG(("ENGAPIStreamDisplaySubtitles: ENGAPIStreamStateGetCurrentDecoderInfo: status = %d xconnection = %d",
                   status, xconnection));

        subt_pref = ((subtitle_supported == TRUE) ? PREF_ENABLE_SUBTITLE : PREF_ENABLE_NONE);
        status = APISetSubtitleUserPref(subt_pref, xconnection);

        EPGE_DBG(("ENGAPIStreamDisplaySubtitles Status = %d",status));
        EPGE_EXIT_DBG((" ENGAPIStreamDisplaySubtitles"));

        return status;
    }

#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

STATUS
    ENGAPIStreamEnableComponent(_in_ USHORT componentType,_in_ BOOLEAN enable)
    {
        XSTATUS  status = ERROR;
        XCONNECTION xconnection = XCONNECTION_INVALID;
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;
        EPGE_ENTRY_DBG(("ENGAPIStreamEnableComponent"));
        EPGE_DBG(("ENGAPIStreamEnableComponent componentType = %d enable = %d",componentType,enable));
        status = ENGAPIStreamStateGetCurrentDecoderInfo (&xconnection, &stream_type);
        EPGE_DBG(("ENGAPIStreamEnableComponent: ENGAPIStreamStateGetCurrentDecoderInfo: status = %d xconnection = %d",
                   status, xconnection));
        status = APIEnableComponent(componentType, enable, xconnection);
        EPGE_DBG(("ENGAPIStreamEnableComponent Status = %d",status));
        EPGE_EXIT_DBG(("ENGAPIStreamEnableComponent"));

        return status;
   }

STATUS
    ENGAPIStreamUpdateComponent(_in_ USHORT componentType, _in_ BOOLEAN enable)
    {
        STATUS  status = ERROR;
        CONTEXT context = {0};
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        EPGE_ENTRY_DBG(("ENGAPIStreamUpdateComponent"));
        EPGE_DBG(("ENGAPIStreamUpdateComponent componentType = %d  enable = %d",componentType,enable));

        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            status = APIGetContext(context_id, CONTEXT_TYPE_COMPONENT, &context);
            if (OK == status)
            {
                /* Component type based update */
                switch(componentType)
                {
                    case CT_AUDIO:
                        context.component_context.b_audio_allowed = enable;
                        status = APIUpdateContext(context_id, &context, CONTEXT_TYPE_COMPONENT);
                        break;
                    default:
                        /* Can be extended, other component types */
                        break;
                 }
             }
        }

        EPGE_DBG(("ENGAPIStreamUpdateComponent Status = %d",status));
        EPGE_EXIT_DBG(("ENGAPIStreamUpdateComponent"));

        return status;
    }


XSTATUS
    ENGAPIStreamGetEITStartOffset(_in_ XCONNECTION xconnection,_out_ XLONG *offset)
    {
        XSTATUS     xstatus;
        LOCATOR     xtv_event_loc = {0};
        XPVR_XCON_INFO      xconn_info  = {0};

        EPGE_ENTRY_DBG(("ENGAPIStreamGetEITStartOffset"));
        EPGE_DBG(("ENGAPIStreamGetEITStartOffset called for xconn = %ld",xconnection));

        if ((xstatus = XPVR_GetXconnInfo (xconnection, &xconn_info)) == XSTATUS_OK)
        {
            (xtv_event_loc.loc).xtv_prog_id = xconn_info.prog_id;
            XTVEIM_GetXTVEventRecordStartTimeOffset(&xtv_event_loc, offset);
        }
         EPGE_DBG(("ENGAPIStreamGetEITStartOffset Status = %d,start_offset = %ld",xstatus,*offset));
         EPGE_EXIT_DBG((" ENGAPIStreamGetEITStartOffset"));
        return xstatus;
    }


XSTATUS
    ENGAPIStreamGetEITEndOffset(_in_ XCONNECTION xconnection, _out_ XLONG *offset)
    {
        XSTATUS      xstatus;
        LOCATOR        xtv_event_loc = {0};
        XPVR_XCON_INFO     xconn_info  = {0};

        EPGE_ENTRY_DBG(("ENGAPIStreamGetEITEndOffset"));
        EPGE_DBG(("ENGAPIStreamGetEITEndOffset xconn = %ld",xconnection));

        if ((xstatus = XPVR_GetXconnInfo (xconnection, &xconn_info)) == XSTATUS_OK)
        {
            (xtv_event_loc.loc).xtv_prog_id = xconn_info.prog_id;
            xstatus = XTVEIM_GetXTVEventRecordEndTimeOffset(&xtv_event_loc, offset);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamGetEITEndOffset: Failed to get xconnection info for xconn = %d",xconnection));
        }
        EPGE_DBG(("ENGAPIStreamGetEITEndOffset Status = %d,end_offset = %d",xstatus,*offset));
        EPGE_EXIT_DBG((" ENGAPIStreamGetEITEndOffset"));
        return xstatus;
    }

XSTATUS
    ENGAPIStreamGetSpeed(_in_ XCONNECTION xconnection, _out_ LONG *speed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetSpeed"));
        EPGE_DBG(("ENGAPIStreamGetSpeed xconn = %ld", xconnection));

#if defined (FEATURE_XTV_TWO_STEP_INIT) && !defined (FEATURE_MR_DVR_CLIENT)
        if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
        {
            xstatus = XPVR_GetSpeed(xconnection, speed);
        }

        EPGE_DBG(("ENGAPIStreamGetSpeed return Status = %d,speed = %ld", xstatus, *speed));
        EPGE_EXIT_DBG(("ENGAPIStreamGetSpeed"));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
    {
        EPGE_ENTRY_DBG(("ENGAPIStreamGetPlayPosition"));
        EPGE_DBG(("ENGAPIStreamGetPlayPosition xconn = %ld",xconnection));

        if (XPVR_GetPosition(xconnection, position) == XSTATUS_OK)
        {
            *position = STREAM_AdjustPlayPosition(xconnection, *position);
        }
        EPGE_DBG(("ENGAPIStreamGetPlayPosition position = %ld", *position));
        EPGE_EXIT_DBG((" ENGAPIStreamGetPlayPosition "));
        return XSTATUS_OK;
    }

/* used to retrieve the real start time of the stream identified by the supplied xconnection */
XSTATUS
    ENGAPIStreamGetRealStartTime(_in_ XCONNECTION xconnection, _out_ LONG * start_time)
    {
        XSTATUS         xstatus = XSTATUS_ERROR;
        LOCATOR         xtv_event_locator = {0};
        XPVR_XCON_INFO  xconn_info  = {0};
        XBOOL           lp_buffer;
        ULONG           current_time;
        XDURATION       real_duration;
        XCONNECTION     rbXconn = XCONNECTION_INVALID;
        XTV_EVENT_RECORD_TIME_INFO record_time_info = {0};

        EPGE_ENTRY_DBG(("ENGAPIStreamGetRealStartTime"));
        EPGE_DBG(("ENGAPIStreamGetRealStartTime xconn = %ld",xconnection));
        if (XCONNECTION_INVALID != xconnection && NULL != start_time)
        {
            /* review buffer */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            XTVREVIEWBUFFER_GetRBXconnection(&rbXconn);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            if(xconnection == rbXconn)
            {
                if((xstatus = ENGAPIStreamGetRealDuration(xconnection, &real_duration)) == XSTATUS_OK &&
                    (xstatus = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time)) == XSTATUS_OK)
                {
                    *start_time = (current_time - (real_duration / 1000) /* ms to sec*/);
                }
            }
            /* live pause buffer */
            else if((xstatus = XPVR_IsXconUsedByReviewBuffer((XCONNECTION)xconnection, &lp_buffer)) == XSTATUS_OK && lp_buffer)
            {
                if((xstatus = ENGAPIStreamGetRealDuration (xconnection, &real_duration)) == XSTATUS_OK)
                {   /*TODO Split time has to be implemented*/
                   /* current_time = f_streaming_state.lp_split_time;*/
                    current_time = 0;
                    *start_time = (current_time - (real_duration / 1000) /* ms to sec*/);
                }
            }
            /* record or playback */
            else
            {
                /* Get the Record start time */

                xstatus = XPVR_GetXconnInfo ((XCONNECTION)xconnection, &xconn_info);

                if(xstatus == XSTATUS_OK)
                {
                    (xtv_event_locator.loc).xtv_prog_id = xconn_info.prog_id;

                    xstatus = ENGAPIXtvEimGetXTVEventRecordTimeInfo(&xtv_event_locator,
                            &record_time_info);

                    if(xstatus == XSTATUS_OK)
                    {
                        *start_time = (LONG)record_time_info.xtv_event_record_start_time;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIStreamGetRealStartTime: Failed to get xconnection info for xconn = %d",xconnection));
                }

            }
            if(XSTATUS_OK != xstatus)
            {
                *start_time = (MJD_01JAN1970);
            }
        }
        EPGE_DBG(("ENGAPIStreamGetRealStartTime Status = %d,start_time = %ld",xstatus,*start_time));
        EPGE_EXIT_DBG((" ENGAPIStreamGetRealStartTime "));

        return xstatus;
    }


XSTATUS
    ENGAPIStreamGetRealDuration (_in_ XCONNECTION xconnection, _out_ XDURATION *real_duration)
    {
        XTV_EVENT_RECORD_TIME_INFO record_time_info = {0};
        XSTATUS         xstatus         = XSTATUS_INVALID_PARAMS;
        LOCATOR         xtv_event_locator = {0};
        XPVR_XCON_INFO  xconn_info      = {0};
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        static XPVR_XCON_INFO xcon_info;
        XBOOL           lp_buffer;
        XCONNECTION     rbXconn = XCONNECTION_INVALID;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        EPGE_ENTRY_DBG(("ENGAPIStreamGetRealDuration"));
        EPGE_DBG(("ENGAPIStreamGetRealDuration xconn = %ld",xconnection));

        if(XCONNECTION_INVALID != xconnection && NULL != real_duration)
        {
            *real_duration = XDURATION_NULL;

                /*  The real duration differs depending on whether the xconnection
                is live paused or not. So the condition below should be read
                as .... 'this is the review buffer or we're playing back from  the review buffer' .....*/
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            XTVREVIEWBUFFER_GetRBXconnection(&rbXconn);
            if (xconnection == rbXconn ||
                    ((xstatus = XPVR_IsXconUsedByReviewBuffer(xconnection, &lp_buffer)) == XSTATUS_OK && lp_buffer))
            {
                if((xstatus = XPVR_GetXconnInfo (xconnection, &xcon_info)) == XSTATUS_OK)
                {
                    /*  The psc allows us to calculate the exact duration of the
                        review buffer at any given time. However the review buffer
                        can grow beyond its predefined maximum duration because every
                        'n' seconds the PSC chops the leading 'n' seconds from the
                        begining of the file. The  value of 'n' isn't constant so this
                        leads to an osciallating effect in the review buffer duration.
                        Unfortunately this cannot be overcome since the position during
                        live pause is dependant on an accurate duration.  */
                    *real_duration = xcon_info.file_duration - xcon_info.file_cut_position;
                }
            }
            else
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
            {
                xstatus = XPVR_GetXconnInfo ((XCONNECTION)xconnection, &xconn_info);

                if(xstatus == XSTATUS_OK)
                {
                    (xtv_event_locator.loc).xtv_prog_id = (ULONG)xconn_info.prog_id;

                    xstatus = ENGAPIXtvEimGetXTVEventRecordTimeInfo(&xtv_event_locator,
                        &record_time_info);

                    if(xstatus == XSTATUS_OK)
                    {
                        *real_duration = record_time_info.xtv_event_record_duration;
                    }
                }
            }
        }
        EPGE_DBG(("ENGAPIStreamGetRealDuration return Status = %d,duration = %ld",xstatus,*real_duration));
        EPGE_EXIT_DBG((" ENGAPIStreamGetRealDuration"));

        return (xstatus);
    }

STATUS ENGAPIStreamEnableAVDecoding(_in_ BOOLEAN enableAV)
{
    STATUS  status  =   ERROR;
    XCONNECTION decoder_xconn = XCONNECTION_INVALID;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    XSTATUS xstatus = ERROR;
    XCONNTYPE       conn_type           = XCONNTYPE_NULL_CONSUMER;

    EPGE_DBG(("ENGAPIStreamEnableAVDecoding enableAV=%d", enableAV));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn,  (STREAM_TYPE *)NULL);

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo xconn = %d", decoder_xconn));

    if (decoder_xconn == XCONNECTION_INVALID)
    {
        /* Mark it as requested for decoder state */
        f_av_blocking_module_data[0].pending_epg_request = TRUE;
        f_av_blocking_module_data[0].hide = !enableAV;
    }
    else
    {
        if (OK == (status = APIGetContextIDbyXConnection (decoder_xconn, &context_id)))
        {
            EPGE_DBG(("STREAM_HideAVComponents context_id = %d", context_id));
            status = STREAM_HideAVComponents(context_id, AV_BLOCK_REQ_MODULE_BLOCKED_BY_EPG, !enableAV);
            EPGE_DBG(("ENGAPIStreamStartAVDecoding: f_streaming_state.decoder.xconn = %u, status = %d",
                        decoder_xconn,status));
        }
        else
        {
            EPGE_DBG(("APIGetContextIDbyXConnection failed status=0x%x\n", status));
        }
    }

    EPGE_EXIT_DBG((" ENGAPIStreamStartAVDecoding "));
    return status;
}


/* Starts the AVDecoding with a valid xconnection */
STATUS
    ENGAPIStreamStartAVDecoding()
    {
        STATUS  status  =   ERROR;
        XCONNECTION decoder_xconn;

        EPGE_ENTRY_DBG(("ENGAPIStreamStartAVDecoding"));

        ENGAPIStreamStateGetCurrentDecoderInfo(&decoder_xconn, (STREAM_TYPE *)NULL);
        status = ENGAPIStreamStartAVDecodingXConn(decoder_xconn);

        EPGE_DBG(("ENGAPIStreamStartAVDecoding: f_streaming_state.decoder.xconn = %u, status = %d",
                    decoder_xconn,status));
        EPGE_EXIT_DBG((" ENGAPIStreamStartAVDecoding "));

        return status;
    }

/* Starts the AVDecoding with the given xconnection. */
STATUS
    ENGAPIStreamStartAVDecodingXConn(_in_ XCONNECTION xconnection)
    {
        BOOLEAN         is_service_blocked  = FALSE;
        XCONNTYPE       conn_type           = XCONNTYPE_NULL_CONSUMER;
        USHORT          pseudo_channel      = 0;
        LOCATOR         curr_locator        = {0};
        SERVICE_STATUS  service_status      = SS_SERVICE_UNAVAILABLE;
        STATUS          status              = ERROR;
        PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#ifdef FEATURE_CONTEXT_SUPPORT
        CONTEXT context = {0};
#endif

        EPGE_ENTRY_DBG(("ENGAPIStreamStartAVDecodingXConn"));
        EPGE_DBG(("ENGAPIStreamStartAVDecodingXConn xconn = %ld",xconnection));
        if(xconnection != XCONNECTION_INVALID)
        {
            status = APIGetXConnectionType(xconnection, &conn_type);

            if(status == OK
                && conn_type == XCONNTYPE_LIVE_VIEWING)
            {
                curr_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                status = APICurrentServiceStatus(&curr_locator.loc.srv_ref, &service_status, xconnection);
                if(status == OK)
                {
                    DVBSIM_GetPseudoChannelNumber(&curr_locator, &pseudo_channel);
                    is_service_blocked = ENGAPIBlockedIsBlocked(pseudo_channel);
                }
            }

            if (is_service_blocked == TRUE)
            {
                status = APIGetContextIDbyXConnection (xconnection, &context_id);
                if (OK == status)
                {
                    /* Ref - ULive00689935. Replaced VIDEOGUARD_ChannelChangeHandler() with BLOCKED_Handler(),
                       as CA status (viewing & purchase status) is cleared in the former.*/
                    blocked_event_payload.service_ref = curr_locator.loc.srv_ref;
                    blocked_event_payload.before_tune = FALSE;
                    blocked_event_payload.private_data = (TAG)(ULONG)context_id;

                    BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE, &blocked_event_payload);
#ifdef FEATURE_TIME_BASED_BLOCK
                 TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_CHANNEL_CHANGE);
#endif
                }
            }
            else
            {
#ifndef FEATURE_CONTEXT_SUPPORT
                status = APIStartVideoDecoding(xconnection);
                EPGE_DBG(("ENGAPIStreamStartAVDecodingXConn: APIStartVideoDecoding() Return status = %u", status));
#else
                if (OK == APIGetContextIDbyXConnection (xconnection, &context_id))
                {
                    status = APIGetContext(context_id, CONTEXT_TYPE_COMPONENT, &context);
                    if (OK == status)
                    {
                        context.component_context.comp_enable = COMPONENT_ENABLED;
                        status = APIUpdateContext(context_id, &context, CONTEXT_TYPE_COMPONENT);

                    }
                }
#endif
            }
        }
        EPGE_DBG((" ENGAPIStreamStartAVDecodingXConn Status = %d",status));
        EPGE_EXIT_DBG(("ENGAPIStreamStartAVDecodingXConn"));

        return status;
    }

/*Stops the AVDecoding with a given valid xconnection */
STATUS
    ENGAPIStreamStopAVDecoding(_in_ VIDEO_STOP_MODES mode)
    {
        STATUS  status  =   ERROR;
        XCONNECTION decoder_xconn;
#ifdef FEATURE_CONTEXT_SUPPORT
        CONTEXT context = {0};
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#endif

        EPGE_ENTRY_DBG(("ENGAPIStreamStopAVDecoding"));
        EPGE_DBG(("ENGAPIStreamStopAVDecoding mode = %ld",mode));

        ENGAPIStreamStateGetCurrentDecoderInfo (&decoder_xconn,  (STREAM_TYPE *)NULL);
#ifndef FEATURE_CONTEXT_SUPPORT
        status = APIStopVideoDecoding(mode, decoder_xconn);
        EPGE_DBG((" ENGAPIStreamStopAVDecoding Status = %d",status));
        EPGE_EXIT_DBG(("ENGAPIStreamStopAVDecoding"));
#else
        if (OK == APIGetContextIDbyXConnection (decoder_xconn, &context_id))
        {
            status = APIGetContext(context_id, CONTEXT_TYPE_COMPONENT, &context);
            if (OK == status)
            {
                context.component_context.comp_enable = COMPONENT_DISABLED;
                context.component_context.stop_mode = mode;
                status = APIUpdateContext(context_id, &context, CONTEXT_TYPE_COMPONENT);
            }
        }
#endif
        return status;
    }

/******************************************************************************
Function    :   ENGAPIStreamGetVideoParameter

Description :   MRN-23082007-CQ149927 Get the aspect ratio of the current
                running video stream.

Parameters  :   Video configuration structure

Returns     :   STATUS. function Parameter structure will be updated
                with the video parameters
******************************************************************************/
STATUS
    ENGAPIStreamGetVideoParameter(VIDEO_CONFIG *video_config)
    {
        XSTATUS     status = ERROR;
        XCONNECTION xconnection = XCONNECTION_INVALID;
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;

        EPGE_ENTRY_DBG(("ENGAPIStreamGetVideoParameter"));

        ENGAPIStreamStateGetCurrentDecoderInfo (&xconnection, &stream_type);

        status = APIEnquireVideoParameters(video_config, xconnection);
        EPGE_DBG((" ENGAPIStreamGetVideoParameter status= %d ",status));
        EPGE_EXIT_DBG(("ENGAPIStreamGetVideoParameter"));

        return status;
    }

STATUS
    ENGAPIStreamShutdown(void)
    {
        return OK;
    }

/* Enables and disables XPVR functionality */
XSTATUS ENGAPIStreamEnableStreams(_in_ XBOOL enabled, _in_ XUSHORT record_reason_code, _in_ XUSHORT functionality_type)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    XPVR_ENABLED_INFO   enable_info     = {0};

    if (record_reason_code < E_XREC_ERR_LAST)
    {
        enable_info.enabled_type = functionality_type;
        enable_info.enable_reason = record_reason_code;
        xstatus = STREAMSTATE_EnablePVR(enabled, &enable_info);
#ifdef FEATURE_SYNC_AND_GO
        if (enabled == XTRUE)
        {
            MSP_SetProperty(E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED, &enabled);
        }
#endif /* FEATURE_SYNC_AND_GO */
    }
    EPGE_DBG(("ENGAPIStreamEnableStreams: Enabled =%u,Type = %u",enabled,enable_info.enabled_type));
    return xstatus;
}


/* Get Music event information */
STATUS
ENGAPIStreamGetMusicEventInfo(_out_ MUSIC_EVENT_INFO* music_event_info)
    {
        STATUS          status                                      = ERROR;
        USHORT          music_desc_buffer_length                    = MUSIC_DESC_BUFFER_LENGTH;
        UBYTE           music_desc_buffer[MUSIC_DESC_BUFFER_LENGTH] = {0};
        LOCATOR         locator                                     = {0};
        DESC_INPUT_DATA desc_input                                  = {0};
        NDS_MUSIC_DESC  music_desc                                  = {0};
        BYTE            offset                                      = 0;
        USHORT          event_id                                    = 0;
        DVB_EVENT_REF   curr_evt_ref                                = {0};

        EPGE_ENTRY_DBG(("ENGAPIStreamGetMusicEventInfo"));


            status = STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
            EPGE_DBG(("ENGAPIStreamGetMusicEventInfo(): STREAMSTATE_GetCurrentDecoderServiceLocator() status = %d",status));

        if(status == OK)
        {
            EPGE_DBG(("ENGAPIStreamGetMusicEventInfo(): STREAMSTATE_GetCurrentDecoderServiceLocator() loc_type = %ld service_id =[%d]",
                        locator.loc_type,
                        locator.loc.srv_ref.service_id));

            desc_input.type.service_ref = &(locator.loc.srv_ref);
            desc_input.tag = (UBYTE)(locator.loc_type);

            /*Get NDS Music Descriptor*/
            status = APIGetDescriptor(
                                NDS_MUSIC_DESCRIPTOR_TAG,
                                EIT_PF,
                                (USHORT)NDS_PRIVATE_DATA_SPECIFIER_DESC,
                                desc_input,
                                music_desc_buffer,
                                &music_desc_buffer_length);
            EPGE_DBG(("ENGAPIStreamGetMusicEventInfo(): APIGetDescriptor() status = %d music_desc_buffer_length = %d",
                    status,
                    music_desc_buffer_length));
            if(status == OK)
            {
                /*Parse the NDS Music descriptor*/

                /*First three bytes are used for ISO language, skip the ISO language and move the offset */
                offset = sizeof(ISO639);

                music_desc.album_name_length    = music_desc_buffer[offset];
                offset += sizeof(UBYTE);                /* Album Name Length */

                music_desc.album_name           = &music_desc_buffer[offset];
                offset += music_desc.album_name_length; /* Album Name */

                if (offset < MUSIC_DESC_BUFFER_LENGTH)
                {
                    music_desc.label_name_length    = music_desc_buffer[offset];
                }
                offset += sizeof(UBYTE);                /* Lable Name Length */

                if (offset < MUSIC_DESC_BUFFER_LENGTH)
                {
                    music_desc.label_name           = &music_desc_buffer[offset];
                }
                offset += music_desc.label_name_length; /* Lable Name */

                if(music_desc.album_name_length > MAX_ALBUM_NAME_LENGTH)
                {
                    music_desc.album_name_length = MAX_ALBUM_NAME_LENGTH;
                }

                if(music_desc.label_name_length > MAX_LABEL_NAME_LENGTH)
                {
                    music_desc.label_name_length = MAX_LABEL_NAME_LENGTH;
                }

                /*Copy Album Name and Label Name*/
                 if (music_desc.album_name != NULL)
                {
                    memcpy(music_event_info->albumName, music_desc.album_name, music_desc.album_name_length);
                    music_event_info->albumName[music_desc.album_name_length] = STRING_TERMINATOR;
                }

                if (music_desc.label_name != NULL)
                {
                    memcpy(music_event_info->labelName, music_desc.label_name, music_desc.label_name_length);
                    music_event_info->labelName[music_desc.label_name_length] = STRING_TERMINATOR;
                }

                EPGE_DBG(("ENGAPIStreamGetMusicEventInfo() album_name_length =[%d] albumName =[%s]",
                            music_desc.album_name_length,
                        music_event_info->albumName));

                EPGE_DBG(("ENGAPIStreamGetMusicEventInfo() label_name_length =[%d] label_name =[%s]",
                            music_desc.label_name_length,
                                music_event_info->labelName));

                /*As Music event doesnt have the proper start time, event_id is queried
                through DVBEIM_GetPFEvent instead of ENGAPIDvbEimGetCurrentEventInfo*/
                status = DVBEIM_GetPFEvent(&(locator.loc.srv_ref), &event_id, NULL);
                EPGE_DBG(("ENGAPIStreamGetMusicEventInfo(): DVBEIM_GetPFEvent(): status = [%d] event_id=[%d]",
                            status, event_id));

                if(status == OK)
                {
                    curr_evt_ref.event_id = event_id;
                    curr_evt_ref.service_id = locator.loc.srv_ref.service_id;
                    curr_evt_ref.transport_stream_id = locator.loc.srv_ref.transport_stream_id;
                    curr_evt_ref.original_network_id = locator.loc.srv_ref.original_network_id;

                    /* Get Song Title and Artist Name from Short Event Descriptor */
                    status = APIPfEventName(&curr_evt_ref, music_event_info->songTitle, (MAX_SONG_TITLE_LENGTH+1));
                    EPGE_DBG(("ENGAPIStreamGetMusicEventInfo(): APIPfEventName() status %d",status));
                    if(status == OK)
                    {
                        EPGE_DBG(("ENGAPIStreamGetMusicEventInfo() songTitle = %s ", music_event_info->songTitle ));
                        status = APIPfEventDescription(&curr_evt_ref, music_event_info->artistName, (MAX_ARTIST_NAME_LENGTH+1));
                        EPGE_DBG(("ENGAPIStreamGetMusicEventInfo(): APIPfEventDescription() status %d",status));
                        EPGE_DBG(("ENGAPIStreamGetMusicEventInfo() artistName = %s ", music_event_info->artistName ));
                    }
                }
            }
        }

        EPGE_EXIT_DBG(("ENGAPIStreamGetMusicEventInfo"));
        return status;
    }

/* MRN-05092007-CQ149927 Get the status of the current running component */
STATUS
    ENGAPIStreamGetCurrentComponentStatus(_in_ CONTEXT_ID context_id, _in_ XULONG ct_mask, _out_ XULONG *cs)
    {
        XSTATUS         status      = ERROR;
        XCONNECTION     xconnection = XCONNECTION_INVALID;
        STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
        COMPONENT_TYPE  comp_type   = CT_VIDEO;
        SERVICE_REF     serv_ref    = {0};

        EPGE_ENTRY_DBG(("ENGAPIStreamGetCurrentComponentStatus"));
        EPGE_DBG(("ENGAPIStreamGetCurrentComponentStatus ct_mask = %u",ct_mask));

        PurchaseStreamComponentTypeValuetoCoreValue(ct_mask, &comp_type);
        ENGAPIStreamStateGetCurrentDecoderInfoEx (context_id, &xconnection, &stream_type);
        status = APICurrentComponentStatus (&serv_ref,comp_type, (COMPONENT_STATUS *)cs, xconnection);

        EPGE_EXIT_DBG(("ENGAPIStreamGetCurrentComponentStatus: Return Status = %u",status));

        return status;
    }

/*Gets the current decoding components' information*/
STATUS ENGAPIStreamGetChannelInfo(DECODING_COMP_INFO *pdec_info)
{
    XSTATUS         xstatus  = XSTATUS_ERROR;
    STREAM_TYPE     streamType;
    XCONNECTION     currXconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetChannelInfo"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&currXconn, &streamType) ;

    if(xstatus == XSTATUS_OK)
    {
        xstatus = APIGetDecodingComponentsInfo(currXconn, pdec_info);
    }

    EPGE_DBG(("ENGAPIStreamGetChannelInfo : xstatus = %d", xstatus));
    EPGE_EXIT_DBG(("ENGAPIStreamGetChannelInfo"));

    return xstatus;
}

/*Gets the MacroVision enabled/disabled status*/
STATUS ENGAPIGetMacroVisionStatus(void)
{
    ULONG           copy_protection_info = 0;
    STATUS          status   = ERROR;
    XSTATUS         xstatus  = XSTATUS_ERROR;
    XCONNECTION     curr_xconn           = XCONNECTION_INVALID;
    STREAM_TYPE     streamtype;

    EPGE_ENTRY_DBG(("ENGAPIGetMacroVisionStatus"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&curr_xconn, &streamtype) ;

    if(xstatus == XSTATUS_OK)
    {
        status = APIGetCopyProtectionInfo(curr_xconn, &copy_protection_info);
        EPGE_DBG(("ENGAPIGetMacroVisionStatus : APIGetCopyProtectionInfo : copy_protection_info = %ld status = %d",copy_protection_info,status));
        if(status == OK)
        {
            if((copy_protection_info & MACROVISION_ANTI_TAPING_MASK) == MACROVISION_ANTI_TAPING_MASK)
            {
                EPGE_DBG(("ENGAPIGetMacroVisionStatus : Macrovision enabled"));
                status = OK;
            }
            else
            {
                EPGE_DBG(("ENGAPIGetMacroVisionStatus : Macrovision disabled"));
                status = NOT_OK;
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIGetMacroVisionStatus : APIGetCopyProtectionInfo : status = %d", status));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIGetMacroVisionStatus : ENGAPIStreamStateGetCurrentDecoderInfo : xstatus = %d", xstatus));
    }

    EPGE_DBG(("ENGAPIGetMacroVisionStatus : status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIGetMacroVisionStatus"));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPITriggerStreamRefresh
 *  Description   : Flush Audio for given Stream Type
 *  Parameters    : _in_ USHORT component_type
 *  Changes  :
 *  Returns   : OK if successful , ERROR if otherwise
 *
 *******************************************************************************/
STATUS ENGAPITriggerStreamRefresh(_in_ USHORT component_type)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPITriggerStreamRefresh "));
    EPGE_DBG(("ENGAPITriggerStreamRefresh component_type = %d\n",component_type));
    status = APITriggerStreamRefresh(component_type);
    EPGE_DBG(("ENGAPITriggerStreamRefresh status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPITriggerStreamRefresh "));
    return status;
}
/*******************************************************************************
 *
 *  Function Name : ENGAPIUpdateAudioEncodingFormat
 *  Description   : Configure Audio Decoder with a different Audio Encoding Format
 *  Parameters    : _in_ ULONG encoding_format
 *  Changes  :
 *  Returns   : OK if successful , ERROR if otherwise
 *
 *******************************************************************************/
STATUS ENGAPIUpdateAudioEncodingFormat(_in_ ULONG encoding_format)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIUpdateAudioEncodingFormat "));
    status = APIUpdateAudioEncodingFormat(encoding_format);
    EPGE_DBG(("ENGAPIUpdateAudioEncodingFormat encoding_format[%d] status[%d]",encoding_format, status));
    EPGE_EXIT_DBG(("ENGAPIUpdateAudioEncodingFormat "));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamSelectOverrideLanguage
 *  Description  : override selected component language by type or index
 *  Parameters : _in_ SYSTEM_COMPONENT_OVERRIDE_INFO, _in_ ISO639
 *  Changes  :
 *  Returns   : OK if successful , ERROR if otherwise
 *
 ******************************************************************************/
STATUS ENGAPIStreamSelectOverrideLanguage(_in_ XCONNECTION xconn, _in_ STREAM_COMPONENT_OVERRIDE_INFO*   override_info,
        _in_ ISO639 *language)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
    COMPONENT_OVERRIDE_SELECTION_INFO info = {0};
#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
    SERVICE_OVERRIDE_LANGAUGE_PREFERENCE serv_lang_pref = {{0},{{0}}};
#endif
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION decoder_xconn = XCONNECTION_INVALID;
    SUBTITLE_INFO subtitle_info = {0};
#ifdef FEATURE_AMS
    STATUS ams_status = ERROR;
    LANG_PREF preference = DEFAULT_LANG;
    ISO639 current_audio_lang = {{0}};
    ISO639 new_audio_lang = {{0}};
#endif /* FEATURE_AMS */

    EPGE_ENTRY_DBG(("ENGAPIStreamSelectOverrideLanguage "));

    /* Use the default xconnection for backward compatibility */
    if (xconn == XCONNECTION_INVALID)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&decoder_xconn, (STREAM_TYPE *)&stream_type);
        STREAMSTATE_GetCurrentLiveLocator(&locator);
    }
    else
    {
        decoder_xconn = xconn;
        ENGAPIStreamStateGetServiceLocator(decoder_xconn, &locator);
        STREAMSTATE_GetStreamType(decoder_xconn, &stream_type);
    }

    if ((override_info != NULL) &&  (language !=NULL))
    {
        EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage comp type[%d], selection type %d",
            override_info->componenet_type,override_info->selction_type));
        info.comp_type    = override_info->componenet_type;
        info.comp_override_sel_type = override_info->selction_type;

        if (override_info->selction_type == COMPONENT_OVERRIDE_SELECTION_BY_INDEX)
        {
            info.value.index = (UBYTE)override_info->index;
        }
        else if (override_info->selction_type == COMPONENT_OVERRIDE_SELECTION_BY_TYPE)
        {
            if (override_info->componenet_type == CT_AUDIO)
            {
                info.value.audio_comp_type = override_info->subcomponent_type;
            }
            else if (override_info->componenet_type == CT_SUBTITLES)
            {
                info.value.sub_type = override_info->subcomponent_type;
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamSelectOverrideLanguage Invalid Parameters "));
            }
        }

        /* Caching the current audio language to log to AMS module */
#ifdef FEATURE_AMS
        ams_status = APIEnquireCurrentAudioLanguage(&preference,
                    &current_audio_lang, decoder_xconn);
#endif /* FEATURE_AMS */

#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
        /* Core will persist the override audio language only for live. */
        serv_lang_pref.override_lang = *language;
        serv_lang_pref.service_ref = locator.loc.srv_ref;

        EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage:streamType[%d] lang[%c:%c:%c] ser_ref[%d:%d:%d]",
            stream_type,
            serv_lang_pref.override_lang.lang[0],
            serv_lang_pref.override_lang.lang[1],
            serv_lang_pref.override_lang.lang[2],
            locator.loc.srv_ref.service_id,
            locator.loc.srv_ref.transport_stream_id,
            locator.loc.srv_ref.original_network_id));

        status = APISelectAndStoreOverrideLanguage(decoder_xconn, &serv_lang_pref, &info);

#else
        status = APISelectOverrideLanguageEx(decoder_xconn, language, &info);
#endif

        EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage: xstatus = %u",status));
        if (status == OK)
        {
#ifdef FEATURE_AMS
            /* Logging the Audio language change to AMS module */
            memcpy(&new_audio_lang, language, sizeof(ISO639));
            ams_status = LogAmsLanguage(AMS_ACTION_ID_VIEWED, AMS_LANGUAGE_SETTING_AUDIO_OVERRIDE, current_audio_lang, new_audio_lang);
#endif /* FEATURE_AMS */

            UpdateServiceOverrideLangInfoCache(&locator, language, &info, &subtitle_info);
        }
    }

    EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStreamSelectOverrideLanguage "));

    return status;
}

STATUS ENGAPIStreamSelectOverrideLanguageInAdvance(_in_ STREAM_COMPONENT_OVERRIDE_INFO*   override_info,
        _in_ ISO639 *language, _in_ STREAM_TYPE next_stream_type)
{
    STATUS status = ERROR;
    COMPONENT_OVERRIDE_SELECTION_INFO info = {0};
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION decoder_xconn = XCONNECTION_INVALID;
    SUBTITLE_INFO subtitle_info = {0};
    XCONNTYPE next_xconn_type = XCONNTYPE_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIStreamSelectOverrideLanguageInAdvance "));

    ENGAPIStreamStateGetCurrentDecoderInfo(&decoder_xconn, (STREAM_TYPE *)&stream_type);

    if ((override_info != NULL) && (language !=NULL))
    {
        EPGE_DBG(("ENGAPIStreamSelectOverrideLanguageInAdvance comp type[%d], selection type [%d] next_stream_type[0x%x]",
            override_info->componenet_type,override_info->selction_type, next_stream_type));

        if (override_info->componenet_type == CA_STREAM_TYPE_AUDIO_MASK)
        {
            info.comp_type = CT_AUDIO;
        }
        else if (override_info->componenet_type == CA_STREAM_TYPE_SUBTITLES_MASK)
        {
            info.comp_type = CT_SUBTITLES;
        }

        info.comp_override_sel_type = override_info->selction_type;

        if ((next_stream_type == STREAM_TYPE_LIVE) || (next_stream_type == STREAM_TYPE_PLAYBACK) ||
            (next_stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
            ||(next_stream_type == STREAM_TYPE_HTTP_PLAYBACK))
        {
            if (next_stream_type == STREAM_TYPE_LIVE)
            {
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
                next_xconn_type = XCONNTYPE_LIVE_VIEWING;
#else
                next_xconn_type = XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE;
#endif /* !FEATURE_MEDIA_GATEWAY_CLIENT */
            }
            else if ((next_stream_type == STREAM_TYPE_PLAYBACK) ||
                        (next_stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
                next_xconn_type = XCONNTYPE_PLAYBACK;
#else
                next_xconn_type = XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE;
#endif /* !FEATURE_MEDIA_GATEWAY_CLIENT\ */
            }
            else if (next_stream_type == STREAM_TYPE_HTTP_PLAYBACK)
            {
                next_xconn_type = XCONNTYPE_NETWORK_FILE_PLAYBACK;
            }

            if (override_info->selction_type == COMPONENT_OVERRIDE_SELECTION_BY_INDEX )
            {
                info.value.index = override_info->index ;
            }
            else if (override_info->selction_type == COMPONENT_OVERRIDE_SELECTION_BY_TYPE )
            {
                if(info.comp_type == CT_AUDIO)
                {
                    info.value.audio_comp_type = override_info->subcomponent_type;
                }
                else if(info.comp_type == CT_SUBTITLES)
                {
                    info.value.sub_type = override_info->subtitle_info.sub_type;
                    subtitle_info.standard = override_info->subtitle_info.standard;
                    subtitle_info.sub_type = override_info->subtitle_info.sub_type;
                }
            }
            status = APISelectOverrideLanguageInAdvanceEx(decoder_xconn, &info, language,
                        &subtitle_info, next_xconn_type);
        }
    }

    EPGE_DBG(("ENGAPIStreamSelectOverrideLanguageInAdvance status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStreamSelectOverrideLanguageInAdvance "));
    return status;
}


#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
/*******************************************************************************
 *
 *  Function Name	: ENGAPIStreamGetCachedStreamAuxInfo
 *  Description		: Get Auxillary stream content information.
 *  Parameters		: _out_ AUX_DATA_INFO * aux_data_info - pointer holding the auxillary data
 *                    _in_ USHORT component_type - component type
 *                    _out_ USHORT *max_content - pointer returning the max number of auxillary content info
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS ENGAPIStreamGetCachedStreamAuxInfo(_out_ AUX_DATA_INFO** aux_data_info,
                                          _in_ USHORT component_type,
                                          _out_ USHORT *max_content)
{
    AUX_DATA_COMP_TYPE aux_comp_type = AUX_CT_NONE;
    STATUS status = INVALID_PARAMETER;

    if((aux_data_info != NULL) && (max_content != NULL))
    {
        *aux_data_info = NULL;
        *max_content = 0;

        aux_comp_type = MapAuxComponentType(component_type);

        EPGE_DBG(("ENGAPIStreamGetCachedStreamAuxInfo : aux_comp_type = %d", aux_comp_type));

        /* Check for valid component type */
        if((aux_comp_type < AUX_CT_MAX) && (aux_comp_type > AUX_CT_NONE))
        {
            status = DATA_NOT_AVAILABLE;

            if((g_axilary_component_info != NULL) &&
               (g_axilary_component_info[aux_comp_type].auxillary_data != NULL))
            {
                /* Copy the data from the cache, shallow copy so free the
                    memory in native layer */
                *aux_data_info = g_axilary_component_info[aux_comp_type].auxillary_data;
                *max_content = g_axilary_component_info[aux_comp_type].max_num_auxillary_label;

                status = OK;
            }
        }
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name	: ENGAPIStreamGetMaxContentDataAndCache
 *  Description		: Retrieve the number of components support the auxillary
 *                    metadata, get the metadata for each comopnent and cache
 *                    it in Global variable, return the number of components
 *                    supporting and containing the auxillary metadata in stream.
 *
 *  Parameters		: _in_ int stream_component_type
 *                    _out_ int *content_info_size
 *                    _out_ int * component_type
 *
 *  Changes			: aux_data_info and max_content pointers is filled.
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
int ENGAPIGetMaxContentDataAndCache(int stream_component_type, int *component_info_size, int *component_type)
{
    /* Variable to hold the count of stream components supporting the auxillary data */
    USHORT count = 0;

    g_axilary_component_info =
    (AUXILLARY_COMPONENT_INFORMATION*)APIMalloc(sizeof(AUXILLARY_COMPONENT_INFORMATION) * (AUX_CT_MAX));

    memset(g_axilary_component_info, 0x00, sizeof(AUXILLARY_COMPONENT_INFORMATION) * (AUX_CT_MAX));

    if((stream_component_type & AUX_COMP_TYPE_AUDIO_MASK) == AUX_COMP_TYPE_AUDIO_MASK)
    {
        (void)GetAndCacheStreamContentInfo(&count, AUX_COMP_TYPE_AUDIO_MASK,
                                    component_info_size, component_type);
    }

    EPGE_DBG(("ENGAPIGetMaxContentDataAndCache : COUNT - %d", count));
    /*
        The if statement continues, for all the new components getting added
    */

    return (int)count;
}

 /******************************************************************************
 *
 *  Function Name	: GetAndCacheStreamContentInfo
 *  Description		: Retrieve the Auxillary private data for component
 *                    specified and cache it.
 *
 *  Parameters		: _out_ USHORT *size,
 *                    _in_ USHORT auxillary_component_type
 *                    _out_ int *component_info_size
 *                    _out_ int *component_type
 *
 *  Changes			: component_info_size and component_info_size array is filled.
 *  Returns 		: OK if successful, ERROR otherwise.
******************************************************************************/
static STATUS GetAndCacheStreamContentInfo(USHORT *count,
                                           USHORT auxillary_component_type,
                                           int *component_info_size,
                                           int *component_type)
{
    USHORT max_content = 0;
    XSTATUS status = ERROR;
    AUX_DATA_COMP_TYPE aux_data_comp = AUX_CT_NONE;

    if ((count != NULL) &&
       (*count < AUX_CT_MAX) &&
       (component_info_size != NULL)&&
       (component_type != NULL))
    {
            /* Map the Component type */
        aux_data_comp = MapAuxComponentType(auxillary_component_type);

        EPGE_DBG(("GetAndCacheStreamContentInfo :aux_data_comp = 0x%x", aux_data_comp));

        if ((g_axilary_component_info != NULL) && (aux_data_comp < AUX_CT_MAX) && (aux_data_comp > AUX_CT_NONE))
        {
            /* Cache the component type passed, if Auxillary metadta is available */
            g_axilary_component_info[aux_data_comp].component_mask = auxillary_component_type;

            /* Get the auxillary content in a temporary structure(AUX_DATA_INFO ),
                for the current component type */
            status = GetCurStreamAuxInfo(&(g_axilary_component_info[aux_data_comp].auxillary_data),
                                             aux_data_comp, &max_content);

            EPGE_DBG(("GetAndCacheStreamContentInfo : ",
                    "GetCurStreamAuxInfo private status = 0x%x", status));

            if (status == OK)
            {
                /* update the number of content label retrieved for the
                    current component type */
                g_axilary_component_info[aux_data_comp].max_num_auxillary_label = (USHORT)max_content;

                component_info_size[*count] = max_content;
                component_type[*count] = (int)auxillary_component_type;

                /* Increment the size, indicating current component
                    auxillary matadata is cached */
                *count = *count + 1;
            }
            else
            {
                /* Free the cache content data, in case of cache memory allocated*/
                FreeStreamContentCacheMemory(auxillary_component_type);
                status = DATA_NOT_AVAILABLE;
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    EPGE_DBG(("GetAndCacheStreamContentInfo :return status = 0x%x ", status));

    return status;
}

/******************************************************************************
 *
 *  Function Name	: FreeStreamContentCacheMemory
 *  Description		: Free the stream content info cache.
 *
 *  Parameters		: _in_ AUX_DATA_COMP_TYPE aux_data_comp
 *
 *  Changes			:
 *  Returns 		:
******************************************************************************/
void FreeStreamContentCacheMemory(USHORT auxillary_component_type)
{
    AUX_DATA_COMP_TYPE aux_data_comp = AUX_CT_NONE;

    /* Map the Component type */
    aux_data_comp = MapAuxComponentType(auxillary_component_type);

    EPGE_DBG(("FreeStreamContentCacheMemory:aux_data_comp = %d", aux_data_comp));

    if((aux_data_comp > AUX_CT_NONE) && (aux_data_comp < AUX_CT_MAX))
    {
        if(g_axilary_component_info != NULL)
        {
            if (g_axilary_component_info[aux_data_comp].auxillary_data != NULL)
            {
                while (g_axilary_component_info[aux_data_comp].max_num_auxillary_label > 0)
                {
                    if(g_axilary_component_info[aux_data_comp].auxillary_data[g_axilary_component_info[aux_data_comp].max_num_auxillary_label - 1].content != NULL)
                    {
                        /* Check and Free the memory alocated in lower layer */
                        APIFree(g_axilary_component_info[aux_data_comp].auxillary_data[g_axilary_component_info[aux_data_comp].max_num_auxillary_label - 1].content);
                    }
                    g_axilary_component_info[aux_data_comp].max_num_auxillary_label--;
                }

                APIFree(g_axilary_component_info[aux_data_comp].auxillary_data);
                APIFree(g_axilary_component_info);
                g_axilary_component_info = NULL;
            }
        }
    }
}

/******************************************************************************
*
*  Function Name   : GetCurStreamAuxInfo
*  Description     : Get Auxillary stream content information.
*  Parameters      : _out_ AUX_DATA_INFO * aux_data_info - pointer holding
*                      the auxillary data.
*                    _in_ USHORT component_type - component type
*                    _out_ USHORT *max_content - pointer returning the max
*                      number of auxillary content info.
*  Changes         :
*  Returns         : OK if successful, ERROR otherwise
*
******************************************************************************/
STATUS GetCurStreamAuxInfo(_out_ AUX_DATA_INFO** aux_data_info,
                                       _in_ AUX_DATA_COMP_TYPE component_type,
                                       _out_ USHORT *max_content)
{
    STATUS status = ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    REQUEST_AUX_INFO desc_input_data = {{0}};
    void *info_buffer = NULL;
    USHORT info_buffer_length = EPGE_MAX_AUX_DATA_LENGTH;

    EPGE_DBG(("GetCurStreamAuxInfo: "));

    /* Parameter validation check, component_type validity is checked in caller place */
    if((aux_data_info != NULL) && (max_content != NULL))
    {
        status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

        /* Check for the LIVE XConnection */
        if ((OK == status) && (stream_type == STREAM_TYPE_LIVE))
        {
            /* Allocate the memory for the buffer, to be passed to CORE for Auxillary
                data retrieval and memory configuration value to be defined by EPG */
            info_buffer = (void*)APIMalloc(EPGE_MAX_AUX_DATA_LENGTH);

            if (NULL != info_buffer)
            {
                EPGE_DBG(("GetCurStreamAuxInfo buffer allcated"));

                memset((void*)info_buffer, 0x00, EPGE_MAX_AUX_DATA_LENGTH);

                desc_input_data.Aux_Comp_type = component_type;

                /* Curently Radio channel private data is retrieved, the function
                can also be used for other private data retrieval with
                PDT_TABLE_TYPE passed with appropriate value */
                status = APIGetCurrentStreamInfo(xconnection,
                                                 PDT_AUX_DATA,
                                                 &desc_input_data,
                                                 info_buffer,
                                                 &info_buffer_length);

                if((OK == status) && (info_buffer_length > 0))
                {
                    EPGE_DBG(("GetCurStreamAuxInfo buffer length - %d", info_buffer_length));

                    /* Component type based parsing and data handling */
                    switch(desc_input_data.Aux_Comp_type)
                    {
                        case AUX_CT_AUDIO:
                            /* Case to handle Radio Channel Content info */
                            /* Currently parsing is specific to TELMEX HE data */
                            status = ParseAuxAudioCompData(info_buffer, info_buffer_length,
                                                           aux_data_info, max_content);
                            break;
                        default:
                            /* Can be extended, other component types */
                            break;
                    }
                    /* Private data copied, free the buffer */
                    APIFree(info_buffer);
                    info_buffer = NULL;
                }
                else
                {
                    EPGE_DBG(("GetCurStreamAuxInfo : Error in auxillary data retrieval"));
                    status = DATA_NOT_AVAILABLE;
                }

                /* Free the buffer in case of error in private data retrieval*/
                if(info_buffer != NULL)
                {
                    APIFree(info_buffer);
                }
            }
        }
        else
        {
            EPGE_DBG(("GetCurStreamAuxInfo : ERROR Not LIVE stream"));
            status = ERROR_INVALID_OPERATION;
        }
    }
    else
    {
        EPGE_DBG(("GetCurStreamAuxInfo : INVALID PARAMETER"));
        status = INVALID_PARAMETER;
    }

    return status;
}


 /******************************************************************************
 *
 *  Function Name	: ParseAuxAudioCompData
 *  Description		: Function to parse the Radio channel specific content info.
 *
 *  Parameters		: _in_ void *info_buffer, _in_ USHORT info_buffer_length.
 *                    _out_ AUX_DATA_INFO * aux_data_info - pointer holding
 *                   the auxillary data
 *                    _out_ USHORT *max_content - pointer returning the max
 *                       number of auxillary content info.
 *
 *  Changes			: aux_data_info and max_content.
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
static STATUS ParseAuxAudioCompData(void *info_buffer,
                                    USHORT info_buffer_length,
                                    AUX_DATA_INFO**aux_data_info,
                                    USHORT *max_content)
{
    STATUS status = ERROR;
    STREAM_CONTENT_INFO client_stream_content_aux_info = {0};

    status = CLIENT_GetStreamContentDataInfo(&client_stream_content_aux_info, AUX_CT_AUDIO);

    EPGE_DBG(("ParseAuxAudioCompData: CLIENT_GetStreamContentDataInfo",
                    "status = 0x%x", status));

    /* Rest of the parameter are assumed to be valid */
    if((status == OK) &&
       (info_buffer != NULL) &&
       (aux_data_info != NULL))
    {
        switch(client_stream_content_aux_info.component_info.client_audio_config.delimiter)
        {
            case 0x00: /* Content data parsing based on length as delimiter, currently
                           The below implementation is tailored to Telmex HE specific data */
                *aux_data_info = ParseAndGetRadioData(&client_stream_content_aux_info.component_info.client_audio_config,
                                                      info_buffer,
                                                      info_buffer_length,
                                                      max_content);

                /* update the status */
                status = ((*aux_data_info) != NULL)? (OK) : (DATA_NOT_AVAILABLE);
                break;
            default:
                EPGE_DBG(("ParseAuxAudioCompData: Error in client config, Not handled"));
             /* TBD : for specific delimiter */
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


 /******************************************************************************
 *
 *  Function Name	: ParseAndGetRadioData
 *  Description		: Parse the Auxillary stream content information. The
 *                   implementation of the below function is specifically
 *                     tailored to the TELMEX Auxillary Metadata,
 *                     if the metadata acquired differs from the below format,
 *                     the parsing logic will not work.
 *
 *  Parameters		: _in_ CLIENT_AUX_AUDIO_CONTENT *client_audio_config
 *                    _in_ void *info_buffer
 *                    _in_ USHORT info_buffer_length
 *                    _out_ USHORT *max_content
 *
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/

/*--------------------------------------------------------
PDT AUXILLARY Data Section format TELMEX project
Field                     size in bits
----------------------------------------------------
TABLE ID                     8
SECTION_SYNTAX_IND           1
RESERVED                     3
SECTION LENGTH               12
ISO LANGUAGE CODE            32
PDT OUTER LOOP               96

**********PDT PAYLOAD*********
TEXT MODE                    8
LABEL LENGTH                 8
LBBEL FIELD                  (LABEL LENGTH * 8)      EX: 00 12 A R T I S T : A B C D E
TEXT MODE                    8
LABEL LENGTH                 8
LBBEL FIELD                  (LABEL LENGTH * 8)      EX: 00 13 A L B U M : a l b u m A B
...
...
CRC                          32
----------------------------------------------------------*/
static AUX_DATA_INFO* ParseAndGetRadioData(AUX_AUDIO_CONTENT *client_audio_config,
                                           void *info_buffer,
                                           USHORT info_buffer_length,
                                           USHORT *max_content)
{
    AUX_DATA_INFO* aux_data_info = NULL;
    USHORT parsed_data_Length = 0x00;
    USHORT label_string_len = 0x00;
    UBYTE *source_buffer = (UBYTE*)info_buffer;
    USHORT counter = 0;
    *max_content = 0;

    /* Assuming rest of the  parameter and pointer validation is done already */
    if((source_buffer != NULL) &&
       (client_audio_config !=NULL) &&
       (client_audio_config->number_of_content > 0))
    {
        /* Alocate the memory for number of label content info items */
        aux_data_info = (AUX_DATA_INFO*)APIMalloc(sizeof(AUX_DATA_INFO) * client_audio_config->number_of_content);

        EPGE_DBG(("ParseAndGetRadioData: number_of_content = 0x%x ",
        "aux_data_info = 0x%x", client_audio_config->number_of_content, aux_data_info));

        if(aux_data_info != NULL)
        {
            memset((void*)aux_data_info, 0x00, (sizeof(AUX_DATA_INFO) * client_audio_config->number_of_content));

            for(counter = 0; counter < client_audio_config->number_of_content; counter++)
            {
                aux_data_info[counter].content_label = (USHORT)client_audio_config->content[counter].label;

                /* Skipping the first byte, representing the text mode */
                parsed_data_Length = parsed_data_Length + 1;

                /* Total length of the current label */
                label_string_len = (USHORT)source_buffer[parsed_data_Length];

                /* Bypassing the delimiter, Size of the above length field in
                stream, i,e label length size in bytes */
                parsed_data_Length += client_audio_config->delimeter_size;

                /* Check for proper client confgiuration value and
                     corrupted content data */
                if((client_audio_config->content[counter].label_len == 0) ||
                   (client_audio_config->content[counter].label_len > info_buffer_length) ||
                   (label_string_len < client_audio_config->content[counter].label_len) ||
                   (label_string_len > info_buffer_length))
                {
                    EPGE_DBG(("ParseAndGetRadioData: ERROR in Client Configuration, return with NULL"));
                    aux_data_info[counter].content = NULL;
                    break;
                }

                /* 1 added extra for the label delimiter EX: 12Title:ABCDEF 13Artist:GHIJKLM
                    12 is the total length of label and info length of lables field is
                    6 bytes needa to be skipped and rest 6 bytes is the actual info data to be copied */
                parsed_data_Length += (client_audio_config->content[counter].label_len);

                /* skipping the fixed label length including the delimiter ':' ,
                        Calculating label info size, */
                label_string_len = label_string_len - (client_audio_config->content[counter].label_len);

                if(label_string_len > 0)
                {
                    /* allocating memory for each label, 1 byte extra for NULL */
                    aux_data_info[counter].content = APIMalloc((label_string_len + 1) * sizeof(UBYTE));

                    /* memset the data to zero */
                    memset((void*)aux_data_info[counter].content, 0x00, label_string_len + 1);

                    /* handling the truncated data, buffer of memory allocated
                      is less than actual data payload available, then just give
                      the parsed label data, and skip the rest of the label info
                      and berak the loop, do not continue parsing */
                    if((parsed_data_Length + label_string_len) > info_buffer_length )
                    {
                        EPGE_DBG(("ParseAndGetRadioData: ERROR Check for Buffer oveflow, return NULL"));
                        /* if there is chance of buffer overflow, do not copy the
                          data, free memory, return the parsed data and break the loop */
                        APIFree(aux_data_info[counter].content);
                        aux_data_info[counter].content = NULL;
                        break;
                    }

                    /* Copy the label data */
                    memcpy(aux_data_info[counter].content, &source_buffer[parsed_data_Length], label_string_len);

                    /* move the pointer to the next filed */
                    parsed_data_Length += label_string_len;

                }
                else
                {
                    EPGE_DBG(("ParseAndGetRadioData: ERROR Check for Buffer oveflow, return NULL"));
                    aux_data_info[counter].content = NULL;
                }
            }
            *max_content = counter;
        }
    }
    return aux_data_info;
}


/******************************************************************************
 *
 *  Function Name	: MapAuxComponentType
 *  Description		: Map the Component mask passed to component type.
 *
 *  Parameters		: _in_ USHORT component_type
 *
 *  Changes			:
 *  Returns 		: Component type is returned.
******************************************************************************/
static AUX_DATA_COMP_TYPE MapAuxComponentType(_in_ USHORT component_type)
{
    AUX_DATA_COMP_TYPE mapped_aux_comp_val = AUX_CT_NONE;

    switch(component_type)
    {
        case AUX_COMP_TYPE_AUDIO_MASK:
            mapped_aux_comp_val = AUX_CT_AUDIO;
            break;
        default:
            break;
    }

    EPGE_DBG(("MapAuxComponentType: Component type = %d", mapped_aux_comp_val));

    return mapped_aux_comp_val;
}
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */


XSTATUS
    ENGAPIStreamIsPlaybackPossible(_in_ XPROGRAM_ID  program_id,
                                            _in_ PPB_CONFIG*   ppb_config,
                                            _out_ BOOLEAN*      ppb_possible)
    {
        XSTATUS  xstatus     = XSTATUS_ERROR;
#ifdef FEATURE_IP_PDL
        XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  params_handle   = 0;
        XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE          playback_state  = XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ILLEGAL;

        EPGE_ENTRY_DBG(("ENGAPIStreamIsPlaybackPossible"));
        if (ppb_config != NULL)
        {
            EPGE_DBG(("ENGAPIStreamIsPlaybackPossible for program_id = %u",program_id));
            xstatus = CreateAndSetPPBParams(program_id, ppb_config, &params_handle, FALSE);

            if(xstatus == XSTATUS_OK)
            {
                xstatus |= XPVR_CTRANSFER_IsPlaybackPossible(program_id,
                                                          params_handle,
                                                          &playback_state);
            }

            xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(params_handle);
        }

        if (xstatus == XSTATUS_OK)
        {
            if (playback_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY)
            {
                *ppb_possible = (BOOLEAN)TRUE;
            }
            else if (playback_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_NOT_ENOUGH_CONTENT_TO_PLAY)
            {
                *ppb_possible = (BOOLEAN)FALSE;
            }
        }
#else
        xstatus  = XSTATUS_ERROR;
#endif/* FEATURE_IP_PDL */
        EPGE_DBG(("ENGAPIStreamIsPlaybackPossible ppb_possible = %ld xstatus = %d",*ppb_possible,xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamIsPlaybackPossible"));

        return xstatus;
    }

#ifdef FEATURE_IP_PDL
XSTATUS
    ENGAPIStreamCreateMonitor(_in_ XPROGRAM_ID program_id,
                                     _in_ PPB_CONFIG*  ppb_config,
                                     _out_ XULONG*     monitor_id,
                                     _out_ BOOLEAN*    enough_content,
                                     _in_ BOOLEAN is_monitor_to_purchase)
    {
        XSTATUS                                         xstatus             = XSTATUS_ERROR;
        XPVR_CTRANSFER_MONITOR_HANDLE                   monitor_handle      = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;
        XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  params_handle       = 0;
        XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE          monitor_state       = XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ILLEGAL;
        XLOCATOR                                        pDestLocator;
        CONTEXT_ID                                  context_id          = CONTEXT_ID_INVALID;
        STATUS                                          status              = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIStreamCreateMonitor"));
        if (ppb_config != NULL)
        {
            EPGE_DBG(("ENGAPIStreamCreateMonitor program_id = %u",program_id));
            xstatus = CreateAndSetPPBParams(program_id, ppb_config, &params_handle, is_monitor_to_purchase);
            status = ENGAPIContextGetPrimaryContextID(&context_id);
            if((xstatus == XSTATUS_OK) && (OK == status))
            {
                ENGAPIStreamStateGetSourceLocAndDestLoc(context_id,
                    (SERVICE_REF *)NULL,&pDestLocator, (XLOCATOR *) NULL );

                xstatus |= XPVR_CTRANSFER_CreatePlaybackPossibleMonitor
                                                            (program_id,
                                                             &pDestLocator,
                                                             params_handle,
                                                             &monitor_handle,
                                                             &monitor_state);
            }

            xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(params_handle);
        }

        if (xstatus == XSTATUS_OK)
        {
            if (monitor_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY)
            {
                *enough_content = TRUE;
            }
            else
            {
                *enough_content = FALSE;
            }

            *monitor_id = (XULONG)monitor_handle;
        }
        EPGE_DBG(("ENGAPIStreamDestroyMonitor monitor_handle = %ld, enough_content = %ld xstatus = %d",monitor_handle,*enough_content,xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamDestroyMonitor"));

        return xstatus;
    }
#endif/* FEATURE_IP_PDL */

#ifdef FEATURE_IP_PDL

XSTATUS
    ENGAPIStreamDestroyMonitor(_in_ XULONG monitor_id)
    {
        XSTATUS                             xstatus             = XSTATUS_ERROR;
        XPVR_CTRANSFER_MONITOR_HANDLE   monitor_handle  = (USHORT) monitor_id;

        EPGE_ENTRY_DBG(("ENGAPIStreamDestroyMonitor"));
        EPGE_DBG(("ENGAPIStreamDestroyMonitor monitor_id = %u",monitor_id));
        xstatus = XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(monitor_handle);
        EPGE_DBG(("ENGAPIStreamDestroyMonitor xstatus = %d",xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamDestroyMonitor"));

        return xstatus;
    }
#endif/*FEATURE_IP_PDL*/

#ifdef FEATURE_IP_PDL
void
    ENGAPIStreamRegisterStreamMonitorHandler(StreamMonitorHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIStreamRegisterStreamMonitorHandler"));
        EPGE_DBG(("ENGAPIStreamRegisterStreamMonitorHandler handler = %u",handler));
        streamMonitorCallback = handler;
        EPGE_EXIT_DBG(("ENGAPIStreamRegisterStreamMonitorHandler"));
    }
#endif/* FEATURE_IP_PDL */

#ifdef FEATURE_IP_PDL
XSTATUS  ENGAPIStreamGetTimeForReadyToPlayback(_in_ XULONG monitor_id,
    _out_ XDURATION *playback_time)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle = (XUSHORT) monitor_id;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetTimeForReadyToPlayback"));
    if(playback_time != NULL)
    {
        EPGE_DBG(("ENGAPIStreamGetTimeForReadyToPlayback monitor_id = %u",monitor_id));
        xstatus = XPVR_CTRANSFER_GetTimetoReadyForPlayback(monitor_handle, playback_time);

        EPGE_DBG(("ENGAPIStreamGetTimeForReadyToPlayback xstatus = %d ,time =%ld",
            xstatus,*playback_time));
    }
    EPGE_EXIT_DBG(("ENGAPIStreamGetTimeForReadyToPlayback"));
    return xstatus;
}
#endif/* FEATURE_IP_PDL */

STATUS STREAM_SelectComponent(_in_ LOCATOR *service_locator,
    _in_ UBYTE component_tag, _in_ XCONNECTION xConnection)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("STREAM_SelectComponent"));
    status = APISelectComponent((const SERVICE_REF *)(&(service_locator->loc.srv_ref)), component_tag, xConnection);
    EPGE_DBG(("STREAM_SelectComponent status = %u",status));
    EPGE_EXIT_DBG(("STREAM_SelectComponent"));
    return status;
}

STATUS STREAM_SelectAudioByIndex(UBYTE audio_index)
{
    STATUS status = ERROR;
    COMPONENT_OVERRIDE_SELECTION_INFO info = {0};
    ISO639 language = {{0}};

    EPGE_ENTRY_DBG(("STREAM_SelectAudioByIndex"));

    info.comp_type  = CT_AUDIO;
    info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
    info.value.index = audio_index;
    /* The language will be passed as zero as we want the language
      based on PMT index i.e. without comparing any languages */
    status= APISelectOverrideLanguageEx(XCONNECTION_INVALID, &language, &info);
    EPGE_DBG(("STREAM_SelectAudioByIndex status = %u",status));
    EPGE_EXIT_DBG(("STREAM_SelectAudioByIndex"));
    return status;
}

STATUS ENGAPIStreamGetContentDeliveryType(_in_ CONTEXT_ID context_id, _out_ ULONG *content_delivery_type)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetContentDeliveryType"));

    status = STREAMSTATE_GetContentDeliveryType(context_id, content_delivery_type);

    EPGE_DBG(("ENGAPIStreamGetContentDeliveryType status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIStreamGetContentDeliveryType"));
    return status;
}
/****************Functions Internal To AppEngine ******************************/

XSTATUS
    STREAM_Handler( _in_ ULONG  event, _in_ void *payload)
    {
        XSTATUS         xstatus = XSTATUS_OK;
        EPGE_XNOTIFY_PAYLOAD *params = (EPGE_XNOTIFY_PAYLOAD *)payload;
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
        XDOWNLOAD_BOOKING_STATUS  download_status   = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
        BOOLEAN         playback_possible   = FALSE;
        LOCATOR         xtv_evt_locator     = {0};
        STATUS          status              = ERROR;
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

#ifdef FEATURE_IP_PDL
        XPROGRAM_ID     prog_id     = 0;
        ULONG           ppc_handle  = 0;
        ULONG           ppc_state   = 0;
#endif

        if (params != NULL)
        {
            switch (params->xnotify_payload.reason)
            {
#ifdef FEATURE_IP_PDL
                case E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT:
                    ppc_handle  = (ULONG)params->xnotify_payload.result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_HANDLE_FIELD;
                    ppc_state   = (ULONG)params->xnotify_payload.result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_FIELD;

                    xstatus = XPVR_CTRANSFER_GetMonitorProgramId(ppc_handle, &prog_id);

                    EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT handle[%d] state[%d] prog_id[%d]",
                               ppc_handle, ppc_state, prog_id));

                    if (ppc_handle == SESSION_GetCachedMonitorID())
                    {
                        /* The monitor created by Engine has to be destroyed */
                        ENGAPIStreamDestroyMonitor(ppc_handle);
                        SESSION_ClearCachedMonitorID();

                         /* Handling PDL purchase when the PPC receives for Engine registered */
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
                        xtv_evt_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                        xtv_evt_locator.loc.xtv_prog_id = prog_id;
                        if (ppc_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_DOWNLOAD_STOPPED)
                        {
                         /* If PPC configured for 100%, we are not getting the
                            Enough content downloaded notification at the end
                            of download. We are getting only download stopped
                            from PPC. So, checking the download booking status
                            from catalog to check download is completed/stopped */
                            xstatus = ENGAPIXtvEimGetPDLEventDownloadStatus(&xtv_evt_locator, &download_status);
                            EPGE_DBG(("STREAM_Handler: ENGAPIXtvEimGetPDLEventDownloadStatus: xstatus[%d] download_status[%d]",
                                           xstatus, download_status));

                            if ((xstatus ==XSTATUS_OK) &&
                                (download_status == E_XDOWNLOAD_BOOKING_STATUS_ENDED))
                            {
                                playback_possible = TRUE;
                                EPGE_DBG(("STREAM_Handler: Download is completed"));
                            }
                            else
                            {
                                EPGE_DBG(("STREAM_Handler: Download is stopped becoz of ERROR"));
                            }
                        }
                        else if (ppc_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY)
                        {
                            playback_possible = TRUE;
                        }

                        if (playback_possible == TRUE)
                        {
                            status = PURCHASE_QueryPurchaseOption(
                                            &xtv_evt_locator, NULL,
                                            PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY);

                            /* Send the Purchase notification if the Query itself failed */
                            if (status == ERROR)
                            {
                                PURCHASE_NotifyPurchaseStatus(INVALID_OFFER_ID,
                                    prog_id, PURCHASE_WHEN_PPC_NOTIFY,
                                    PURCHASE_FAILURE, REASON_PURCHASE_FAILURE_UNKNOWN);

                                EPGE_DBG(("STREAM_Handler: Purchase notified as ERROR"));
                            }
                        }
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

                          /* kill interactive and set reason code if ITV active */
                        if (xstatus == XSTATUS_OK)
                        {
                            /*Sets Xcatalog property (playback recommanded) once enough contents
                            are downloaded. this is required to update the Xcatalog that enough
                            contents are being downloaded to start the playback.*/
                            if (ppc_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY)
                            {
                                xstatus |= XTVSIM_SetXTVEventPlaybackRecommendedStatus(prog_id, XTRUE);
                                EPGE_DBG(("STREAM_Handler: XTVSIM_SetXTVEventPlaybackRecommendedStatus: xstatus[%d]",
                                    xstatus));
                            }
                            /* kill interactive and set reason code if ITV active */
                            ExitItvOnPPC(ppc_handle, prog_id, ppc_state);
                        }
                    }
                    else /* Notify the PPC status received to EPG */
                    if (xstatus == XSTATUS_OK)
                    {
                        NotifyJava_NotifyPPBStatus(ppc_handle, prog_id, ppc_state);
                    }
                    break;
#endif /* FEATURE_IP_PDL */

                default:
                    STREAMSTATE_Handler(event,payload);
                    break;
            }
        }
        return xstatus;
    }

#ifdef FEATURE_MR_DVR_SERVER
/* Handler for events from Authenticated remote access module in XTV. Specifically used for MRDVR */
XSTATUS
    STREAM_ARAEventHandler( _in_ ULONG  event, _in_ void *payload)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        ARA_CALLBACK_PAYLOAD_STRUCT *ara_clbk_payload = NULL;

        EPGE_ENTRY_DBG((" STREAM_ARAEventHandler"));

        ara_clbk_payload = (ARA_CALLBACK_PAYLOAD_STRUCT*)payload;

        EPGE_DBG(("STREAM_ARAEventHandler event= %d",ara_clbk_payload->event));
        switch (ara_clbk_payload->event)
        {
            case ARA_OPEN_STREAMING_SESSION:
                /* Increment the session count by one in XTV catalog */
                xstatus = XTVEIM_UpdateRemoteSessionCount(((XUCHAR*)ara_clbk_payload->stStreamingSessionInfo.folderName), 1);
                break;

            case ARA_CLOSE_STREAMING_SESSION:
                /* Decrement the session count by one in XTV catalog */
                xstatus = XTVEIM_UpdateRemoteSessionCount(((XUCHAR*)ara_clbk_payload->stStreamingSessionInfo.folderName), -1);
                break;

            default:
                /* Unhandled events */
                xstatus = XSTATUS_ERROR;
                EPGE_ERROR_DBG(("STREAM_ARAEventHandler: unhandled event"));
                break;
        }

        EPGE_DBG(("STREAM_ARAEventHandler Status= %d",xstatus));
        EPGE_EXIT_DBG((" STREAM_ARAEventHandler"));

        return xstatus;
    }
#endif /* FEATURE_MR_DVR_SERVER */

XSTATUS
    STREAM_StopAllRecordings(void)
    {
        XSTATUS                 xstatus = XSTATUS_OK;
        STREAM_HANDLE_FILTER    recording_filter;
        XCONNECTION             *recording_stream_xconns;
        USHORT                  recording_count = 0;
        USHORT                  recording_index = 0;
        XPVR_XCON_INFO          xconn_info = {0};

        EPGE_ENTRY_DBG((" STREAM_StopAllRecordings"));
        recording_filter.filter_type = SF_TYPE_STREAM_TYPE;
        recording_filter.additional_filter.stream_type_filter = STREAM_TYPE_RECORD;

        if((recording_count = STREAM_GetFilteredXconnectionList(&recording_filter, &recording_stream_xconns)) > 0)
        {
            for (recording_index = 0; recording_index < recording_count; recording_index++)
            {
                xstatus = XPVR_GetXconnInfo(recording_stream_xconns[recording_index], &xconn_info);

                if (xstatus == XSTATUS_OK)
                {
                    xstatus = XPVR_StopCurrentRecording(xconn_info.prog_id);
                }
                else
                {
                    EPGE_ERROR_DBG(("STREAM_StopAllRecordings: Failed to get Xconnection info for xconn = %d",recording_stream_xconns[recording_index]));
                }
            }
        }
        EPGE_DBG(("STREAM_StopAllRecordings Status= %d",xstatus));
        EPGE_EXIT_DBG((" STREAM_StopAllRecordings"));
        return xstatus;
    }

/* adjust the playback position based on the last cut position */
XLONG
    STREAM_AdjustPlayPosition (_in_ XCONNECTION xconnection,_in_ XLONG position)
    {
        static XPVR_XCON_INFO xconn_info;

        EPGE_ENTRY_DBG((" STREAM_AdjustPlayPosition "));

        if(XPVR_GetXconnInfo (xconnection, &xconn_info) == XSTATUS_OK)
        {
            position -= xconn_info.file_cut_position ;
        }
        else
        {
            EPGE_ERROR_DBG(("STREAM_AdjustPlayPosition : Failed to get Xconnection info for xconn = %d",xconnection));
        }
        EPGE_EXIT_DBG((" STREAM_AdjustPlayPosition "));
        return (position);
    }

/* used to retrieve the type of stream identified by the supplied xconnection */
STREAM_TYPE
    STREAM_GetStreamType (_in_ XCONNECTION xconnection)
    {
        STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
        STREAM_XCONN_INFO   xconn_info  = {0};
        XBOOL               bReviewBuffer = XFALSE;
        XCONNECTION         rbXconn = XCONNECTION_INVALID;
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
        XCONNTYPE           x_conn_type = XCONNTYPE_NULL_CONSUMER;
#endif

        EPGE_ENTRY_DBG((" STREAM_GetStreamType"));

        if(xconnection != XCONNECTION_INVALID)
        {
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
            APIGetXConnectionType(xconnection, &x_conn_type);
            if (XCONNTYPE_NETWORK_FILE_PLAYBACK == x_conn_type)
            {
                stream_type = STREAM_TYPE_HTTP_PLAYBACK;
            }
            else
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
            if (XSTATUS_OK == STREAMSTATE_GetXConnInfo(xconnection, &xconn_info))
            {
                switch(xconn_info.con_type)
                {
                    case XPVR_XCON_TYPE_PLAY:
                        if(xconn_info.stream_status == XPVR_XCON_STATUS_CONFIG_ONLY ||
                            xconn_info.stream_status == XPVR_XCON_STATUS_ACTIVE)
                        {
                            if(XSTATUS_OK == XPVR_IsXconUsedByReviewBuffer(xconnection, &bReviewBuffer) && bReviewBuffer)
                            {
                                stream_type = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
                            }
                            else
                            {
                                stream_type = STREAM_TYPE_PLAYBACK;
                            }
                        }
                        break;

                    case XPVR_XCON_TYPE_RECORD:
                        if(xconn_info.stream_status == XPVR_XCON_STATUS_CONFIG_ONLY ||
                            xconn_info.stream_status == XPVR_XCON_STATUS_ACTIVE)
                        {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                            XTVREVIEWBUFFER_GetRBXconnection(&rbXconn);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                            if(xconnection ==rbXconn)
                            {
                                stream_type = STREAM_TYPE_REVIEWBUFFER;
                            }
                            else
                            {
                                stream_type = STREAM_TYPE_RECORD;
                            }
                        }
                        break;

                    case XPVR_XCON_TYPE_LIVE:
                        if(xconn_info.stream_status == XPVR_XCON_STATUS_CONFIG_ONLY ||
                            xconn_info.stream_status == XPVR_XCON_STATUS_ACTIVE)
                        {
                            stream_type = STREAM_TYPE_LIVE;
                        }
                        break;

                    default:
                        EPGE_ERROR_DBG(("STREAM_GetStreamType: STREAMSTATE_GetXConnInfo Failed . Xconn =%d- Wrong stream_status ",xconnection));

                }
           }
           else
           {
            EPGE_ERROR_DBG(("STREAM_GetStreamType: Failed to get Xconnection infofor xconn = %d",xconnection));
           }
        }
        EPGE_DBG(("STREAM_GetStreamType: Type of stream %u",stream_type));
        EPGE_EXIT_DBG((" STREAM_GetStreamType"));
        return (stream_type);
    }

USHORT
    STREAM_GetFilteredXconnectionList (_in_ LPSTREAM_HANDLE_FILTER filter, _out_ XCONNECTION ** xconns)
    {
        static XCONNID      xconnid[] = { XCONNID_T1_LIVE, XCONNID_T2_LIVE, XCONNID_T1_RECORD, XCONNID_T2_RECORD, XCONNID_PLAY1, 0 };
        static XCONNECTION  stream_xconns[MAX_OPEN_XCONNECTIONS];
        XUSHORT             stream_index =0,  stream_count = 0;
        XCONNECTION         active_xconn,  pending_xconn;
        STREAM_TYPE         stream_type;
        LOCATOR             serviceLoc      =   {0};
        XPVR_XCON_INFO      xconn_info = {0};

        EPGE_ENTRY_DBG((" STREAM_GetFilteredXconnectionList"));
        if((filter != NULL) && (xconns != NULL))
        {
            memset(stream_xconns, 0, (sizeof(XCONNECTION) * (MAX_OPEN_XCONNECTIONS)));
            while( (stream_index < MAX_OPEN_XCONNECTIONS) &&
                    (xconnid[stream_index] != 0))
            {
                active_xconn = XCONNECTION_INVALID;
                if(XPVR_GetXconnConnId(xconnid[stream_index], &active_xconn , &pending_xconn ) == XSTATUS_OK)
                {
                    switch(filter->filter_type)
                    {
                        case SF_TYPE_STREAM_TYPE:
                                stream_type = STREAM_GetStreamType(active_xconn);
                                if (stream_type != (filter->additional_filter.stream_type_filter & stream_type))
                                {
                                    active_xconn = XCONNECTION_INVALID;
                                }
                                        break;

                        case SF_TYPE_SERVICE_REF:

                                if( (ENGAPIStreamStateGetServiceLocator(active_xconn, &serviceLoc) != XSTATUS_OK) &&
                                    ( APPBASE_CompareDVBServiceRef (&filter->additional_filter.serv_ref, &serviceLoc.loc.srv_ref)))
                                {
                                    active_xconn = XCONNECTION_INVALID;
                                }
                                break;


                        case SF_TYPE_XPROGRAM_ID:
                                if (XPVR_GetXconnInfo(active_xconn, &xconn_info) != XSTATUS_OK ||
                                                    xconn_info.prog_id != filter->additional_filter.xprogram_id)
                                {
                                    active_xconn = XCONNECTION_INVALID;
                                }
                                break;

                    }

                    if(active_xconn != XCONNECTION_INVALID)
                    {
                        stream_xconns[stream_count] = active_xconn;
                        stream_count++;
                    }
                }
                stream_index++;
             }
            *xconns = stream_xconns;
        }
        EPGE_EXIT_DBG((" STREAM_GetFilteredXconnectionList"));
        return  stream_count;
    }



XSTATUS
    STREAM_GetProgramId(_in_ XCONNECTION xconnection, _out_ XPROGRAM_ID  *xprogram_id)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        XPVR_XCON_INFO      xconn_info  = {0};

        EPGE_ENTRY_DBG((" STREAM_GetProgramId"));

        xstatus = XPVR_GetXconnInfo (xconnection, &xconn_info);

        if(xstatus == XSTATUS_OK)
        {
            *xprogram_id = xconn_info.prog_id;
        }
        else
        {
            EPGE_ERROR_DBG(("STREAM_GetProgramId: Failed to get Xconnection info for xconn = %d",xconnection));
        }
        EPGE_EXIT_DBG((" STREAM_GetProgramId "));
        return xstatus;

    }

/*  Start/Stop audio & video decoding based on 'hide' parameter
    If 'hide' is TRUE, then AV Components are hidden. Else, Audio / Video is shown. */
STATUS STREAM_HideAVComponents(_in_ TAG tag,
                            _in_ AV_BLOCK_REQ_MODULE req_module, _in_ BOOLEAN hide)
{
    STATUS status = OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION decoder_xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    VIDEO_STOP_MODES video_stop_mode = FZ_BLACK;
    USHORT                  context_index         = 0;
#ifdef FEATURE_CONTEXT_SUPPORT
    CONTEXT_ID  context_id = CONTEXT_ID_INVALID;
    CONTEXT context = {0};

    context_id = (CONTEXT_ID)(ULONG)tag;
#endif

    EPGE_ENTRY_DBG(("STREAM_HideAVComponents"));

    GetIndexFromContextID((CONTEXT_ID)(ULONG)tag, &context_index);

    EPGE_DBG(("STREAM_HideAVComponents: req_module [%d], hide [%d]",
        req_module, hide));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)(ULONG)tag, &decoder_xconn, &stream_type);
    EPGE_DBG(("STREAM_HideAVComponents: ENGAPIStreamStateGetCurrentDecoderInfo() returned status [%d],"
        " current decoder_xconn [%d], stream_type [%d] f_av_blocking_module_data[context_index].mask=0x%x", xstatus, decoder_xconn, stream_type, f_av_blocking_module_data[context_index].mask));

    if (hide)
    {
        /* Add the requesting module to the list of modules that need AV to be blocked. */
        f_av_blocking_module_data[context_index].mask |= req_module;

        if (xstatus == XSTATUS_OK)
        {
#ifdef BLOCKED_PLAYBACK_FIX
            if ((stream_type == STREAM_TYPE_LIVE) || (stream_type == STREAM_TYPE_HTTP_PLAYBACK)
                || (stream_type == STREAM_TYPE_PLAYBACK))
#endif /* BLOCKED_PLAYBACK_FIX */
            {

                /* CQ#770153: Stop mode should be decided based on the current decoding stream type.
                                If the current decoding stream type other than LIVE and RB playback then FZ_FRAME else FZ_BLACK.*/
                if ( ((req_module == AV_BLOCK_REQ_MODULE_BLOCKED) ||(req_module == AV_BLOCK_REQ_MODULE_TIME_BASED_BLOCK )) && (stream_type != STREAM_TYPE_LIVE) && (stream_type != STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                {
                    video_stop_mode = FZ_FRAME;
                }
#ifndef FEATURE_CONTEXT_SUPPORT
                EPGE_DBG(("APIStopVideoDecoding decoder_xconn [%d]\n", decoder_xconn));
                status = APIStopVideoDecoding(video_stop_mode, decoder_xconn);
                EPGE_DBG(("STREAM_HideAVComponents: APIStopVideoDecoding() returned status [%d]", status));

#else
                if (CONTEXT_ID_INVALID != context_id)
                {
                    status = APIGetContext(context_id, CONTEXT_TYPE_COMPONENT, &context);
                    if (OK == status)
                    {
                        context.component_context.comp_enable = COMPONENT_DISABLED;
                        context.component_context.stop_mode = video_stop_mode;
                        status = APIUpdateContext(context_id, &context, CONTEXT_TYPE_COMPONENT);
                    }
                }
#endif
            }
        }
    }
    else
    {
        /* Skip enabling if hide is EPG has set hide as true */
        if (f_av_blocking_module_data[0].pending_epg_request == TRUE)
        {
            if (f_av_blocking_module_data[0].hide)
            {
                EPGE_DBG(("APIStopVideoDecoding decoder_xconn [%d]", decoder_xconn));
                status = APIStopVideoDecoding(video_stop_mode, decoder_xconn);
                f_av_blocking_module_data[context_index].mask |= AV_BLOCK_REQ_MODULE_BLOCKED_BY_EPG;
            }
            else
            {
                EPGE_DBG(("Resetting AV_BLOCK_REQ_MODULE_BLOCKED_BY_EPG"));
                f_av_blocking_module_data[context_index].mask &= ~AV_BLOCK_REQ_MODULE_BLOCKED_BY_EPG;
            }
            f_av_blocking_module_data[0].pending_epg_request = FALSE;
        }

        /* Remove the requesting module from the list of modules that blocked AV.*/
        f_av_blocking_module_data[context_index].mask &= ~req_module;

        if ((xstatus == XSTATUS_OK) && (f_av_blocking_module_data[context_index].mask == AV_BLOCK_REQ_MODULE_NONE))
        {
#ifdef BLOCKED_PLAYBACK_FIX
            if ((stream_type == STREAM_TYPE_LIVE) || (stream_type == STREAM_TYPE_HTTP_PLAYBACK)
                || (stream_type == STREAM_TYPE_PLAYBACK))
#endif /* BLOCKED_PLAYBACK_FIX */
            {
#ifndef FEATURE_CONTEXT_SUPPORT
                status = APIStartVideoDecoding(decoder_xconn);
                EPGE_DBG(("STREAM_HideAVComponents: APIStartVideoDecoding() returned status [%d]", status));
#else
                if (CONTEXT_ID_INVALID != context_id)
                {
                    status = APIGetContext(context_id, CONTEXT_TYPE_COMPONENT, &context);
                    if (OK == status)
                    {
                        context.component_context.comp_enable = COMPONENT_ENABLED;
                        status = APIUpdateContext(context_id, &context, CONTEXT_TYPE_COMPONENT);

                    }
                }
#endif
            }
        }
        else
        {
            EPGE_DBG(("not performing any operation hide=%d hide = %d", hide, f_av_blocking_module_data[0].hide));
        }
    }

    EPGE_DBG(("STREAM_HideAVComponents: Exit Status [%d] and Modules that are blocking AV [0x%x]",
                        status, f_av_blocking_module_data[context_index].mask));

    EPGE_EXIT_DBG(("STREAM_HideAVComponents"));
    return status;
}

void STREAM_ResetAVBlockingModulesMask(CONTEXT_ID context_id)
{
    USHORT context_index = 0;

    GetIndexFromContextID(context_id, &context_index);
    f_av_blocking_module_data[context_index].mask = AV_BLOCK_REQ_MODULE_NONE;
}

void STREAM_HandleServiceOverrideLanguageInfo(_in_ XCONNECTION decoder_xconn, _in_ SERVICE_REF *next_transition_serv_ref)
{
    STATUS status = ERROR;
    XCONNTYPE xconn_type = (XCONNTYPE)0xFF;
    TRANSITION_TYPE transition_type = TRANSITION_TYPE_NONE ;

    EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo: ServiceRef = %u %u %u",
        f_serv_override_lang_info.service_loc.loc.srv_ref.original_network_id,
        f_serv_override_lang_info.service_loc.loc.srv_ref.transport_stream_id,
        f_serv_override_lang_info.service_loc.loc.srv_ref.service_id));

    if(next_transition_serv_ref != NULL)
    {
        transition_type = STREAMSTATE_GetTransitonType();

    /* ULive01469502 : Retrieve the overridden language information from core and update  Engine cache,
        only if the transition is from LIVE to RB PLAYBACK.
        The same cached information is updated to core from Engine during the RB PLAYBACK of the same service
        */
#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
        if(transition_type == TRANSITION_TYPE_LIVE_TO_RBPLAYBACK) /* ULive01469502 */
        {
            RetrieveNUpdateLangCacheInfo(decoder_xconn, next_transition_serv_ref);
        }
#endif /* FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE  Or FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */

        if((f_serv_override_lang_info.service_override_info[SERVICE_OVERRIDE_AUDIO_COMP_INDEX].componenet_type == CT_AUDIO) ||
                    (f_serv_override_lang_info.service_override_info[SERVICE_OVERRIDE_SUBTITLE_COMP_INDEX].componenet_type == CT_SUBTITLES))
        {

            EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo: is_audio_overriden = %u, is_subtitle_overriden = %u, ServiceRef = %u %u %u",
                                            f_serv_override_lang_info.service_override_info[SERVICE_OVERRIDE_AUDIO_COMP_INDEX].componenet_type,
                                            f_serv_override_lang_info.service_override_info[SERVICE_OVERRIDE_SUBTITLE_COMP_INDEX].componenet_type,
                                            f_serv_override_lang_info.service_loc.loc.srv_ref.original_network_id,
                                            f_serv_override_lang_info.service_loc.loc.srv_ref.transport_stream_id,
                                            f_serv_override_lang_info.service_loc.loc.srv_ref.service_id));

            if((APPBASE_CompareDVBServiceRef(&(f_serv_override_lang_info.service_loc.loc.srv_ref), next_transition_serv_ref) == TRUE) ||
                    (IsTuningToSameHybridService(next_transition_serv_ref) == TRUE))
            {
                EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo: transition_action.type = %u",transition_type));

                if((transition_type == TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
                    ||(transition_type == TRANSITION_TYPE_LIVE_TO_LIVE)
#ifndef FEATURE_OPEN_APP_SUPPORT
                    /* In IVP DTH mode to avoid retaining Audio & Subtitle language while switching
                       from VOD/CDVR/LPVR to Previously watched channel */
                    || (transition_type == TRANSITION_TYPE_NONE_TO_LIVE)
#endif
                    )
                {
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
                    xconn_type = XCONNTYPE_LIVE_VIEWING;
#else
                    xconn_type = XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE;
#endif /* !FEATURE_MEDIA_GATEWAY_CLIENT */
                }
                else if(transition_type == TRANSITION_TYPE_LIVE_TO_RBPLAYBACK)
                {
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
                    xconn_type = XCONNTYPE_PLAYBACK;
#else
                    xconn_type = XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE;
#endif /* !FEATURE_MEDIA_GATEWAY_CLIENT */
                }

                EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo:xconn_type = %u",xconn_type));

                if((xconn_type == XCONNTYPE_LIVE_VIEWING) ||
                            (xconn_type == XCONNTYPE_PLAYBACK) ||
                            (xconn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE))
                {
                    EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo: [SAME SERVICE TUNE] : Set Overriden Lang"));
                    status = SetOverrideLanguageInAdvance(decoder_xconn, xconn_type);
                }

                /* If status is ILLEGAL_PARAMETER or ERROR, clear the cache. So that
                its should not be applied for next xconn. */
                if((status == ERROR) || (status == ILLEGAL_PARAMETER))
                    ResetServiceOverrideLanguageInfo();
            }
            else
            {
                ResetServiceOverrideLanguageInfo();
            }
        }
    }
}

void STREAM_UpdateContextID()
{
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT list_index = 0;

    if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts))
    {
        for (list_index = 0; (list_index < EPGE_MAX_NUMBER_OF_CONTEXTS) &&
                                                (list_index < used_no_contexts); list_index++)
        {
            f_av_blocking_module_data[list_index].context_id = *(context_id_list + list_index);
        }
    }
}

/********************* Static methods   ***********************/

static void ResetServiceOverrideLanguageInfo(void)
{
    EPGE_DBG(("ResetServiceOverrideLanguageInfo"));
    memset (&f_serv_override_lang_info, 0, sizeof(f_serv_override_lang_info));
}

/******************************************************************************
Function    :   PurchaseStreamComponentTypeValuetoCoreValue

Description :   MRN-05092007-CQ149927 Converts purchase stream compoenent type value
                (from the com.nds.epg.StreamComponentType class)to an equivalent
                core value

Parameters  :   component type

Returns     :   None
******************************************************************************/
static STATUS
    PurchaseStreamComponentTypeValuetoCoreValue(XULONG CompType, COMPONENT_TYPE *ct)
    {
        STATUS status = OK;
        switch(CompType)
        {
            case CA_STREAM_TYPE_VIDEO_MASK:
                *ct = CT_VIDEO;
                break;

            case CA_STREAM_TYPE_AUDIO_MASK:
                *ct = CT_AUDIO;
                break;

            case CA_STREAM_TYPE_LOWSPEED_MASK:
                *ct = CT_DATA;
                break;

            case CA_STREAM_TYPE_SUBTITLES_MASK:
                *ct = CT_SUBTITLES;
                break;

            case CA_STREAM_TYPE_TELETXT_MASK:
                *ct = CT_TELETEXT;
                break;

            case CA_STREAM_TYPE_DSMCC_MASK:
                *ct = CT_DSMCC;
                break;

            case CA_STREAM_TYPE_TRIGGER_MASK:
                *ct = CT_PRIVATE_TRIGGER;
                break;

            default:
                status = ERROR;
                break;
        }
        return status;
    }

#ifdef FEATURE_IP_PDL
XSTATUS
    CreateAndSetPPBParams(_in_ XPROGRAM_ID program_id,
                                  _in_ PPB_CONFIG* ppb_config,
                                  _out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE* params_handle,
                                  _in_ BOOLEAN is_monitor_to_purchase)
    {
        XSTATUS                                   xstatus           = XSTATUS_ERROR;
        XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE  ppc_mode         = E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_USE_GIVEN_PARAMS;
        XLONG                                     offset                = ppb_config->offset;
        ULONG                                     min_play_resident_duration    = 0;
        ULONG                                     min_play_future_duration = 0;
        ULONG                                     min_download_duration = 0;
        XSHORT                                    ppc_target_set            = 0;
        NVRAM_PPCCONFIG_PARAMS                    nvram_ppc_config_params = {0};
        LOCATOR                                   xtv_event_loc = {0};
        XULONG                                    duration = 0;
        PPC_CONFIG_INTEPRETATION_TYPE             ppc_type = PPC_CONFIG_NONE;
        UBYTE   content_type  = CONTENT_TYPE_NONE      ;
        CLIENT_PPCCONFIG_CONTROL ppc_config_control = {0};

        if(ppb_config->ppb_mode == PLAYBACK_POSSIBLE_MODE_USER_GIVEN_SET1)
        {
            ppc_target_set = 0;
        }
        else if (ppb_config->ppb_mode == PLAYBACK_POSSIBLE_MODE_USER_GIVEN_SET2)
        {
            ppc_target_set = 1;
        }
        xstatus = XPVR_CTRANSFER_PlaybackPossibleParamsCreate(params_handle);

        xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(*params_handle, ppc_mode);

        xtv_event_loc.loc.xtv_prog_id = program_id;
        content_type = XTVEIM_GetCurrentXTVEventContentType(&xtv_event_loc);
        if(content_type == CONTENT_TYPE_TRAILERS)
        {
            CLIENT_GetPPCConfigForTrailers(&nvram_ppc_config_params);
            ppc_type = CLIENT_GetPPCTrailerConfigValueType();
        }
        else{
             /* ULive01502709 : Engine initiated monitoring will be used to purchase
           the asset and hence the monitoring Params(ppc) has to be taken from client
           for Engine initiated and EPG's value to be taken for EPG initiated monitor*/
            GetPPCconfigParams(is_monitor_to_purchase, &ppc_type, &nvram_ppc_config_params);
        }


        if (ppc_type == PPC_CONFIG_IN_PERCENTAGE)
        {
            /*The ppc config value stored in NVRAM is in percentage, so convert the value into seconds
              and set the configuration with XTV*/
            xstatus = XTVEIM_GetXTVEventDuration(&xtv_event_loc, &duration);
            EPGE_DBG((" CreateAndSetPPBParams xstatus[%d] duration[%d]", xstatus, duration));
            if (xstatus == XSTATUS_OK)
            {
                min_play_resident_duration = (duration * nvram_ppc_config_params.ppc_params[ppc_target_set].min_resident_duration) /100;
                min_play_future_duration = (duration * nvram_ppc_config_params.ppc_params[ppc_target_set].min_future_duration) / 100;
                min_download_duration = (duration * nvram_ppc_config_params.ppc_params[ppc_target_set].min_download_duration) / 100;
            }
        }
        else
        {
            min_play_resident_duration = nvram_ppc_config_params.ppc_params[ppc_target_set].min_resident_duration * 1000;
            min_play_future_duration = nvram_ppc_config_params.ppc_params[ppc_target_set].min_future_duration * 1000;
            min_download_duration = nvram_ppc_config_params.ppc_params[ppc_target_set].min_download_duration * 1000;
        }

        EPGE_DBG(("\n min_play_resident_duration %x", min_play_resident_duration));
        EPGE_DBG(("\n min_play_future_duration %x", min_play_future_duration));
        EPGE_DBG(("\n min_download_duration %x", min_download_duration));
        if (xstatus == XSTATUS_OK)
        {
            xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(* params_handle, (XDURATION)min_play_resident_duration);
            xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration( *params_handle, (XDURATION)min_play_future_duration);
            xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(* params_handle, (XDURATION)min_download_duration);



            xstatus |= XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition (*params_handle,
                                                                            XPOSITION_OFFSET_START,
                                                                            offset);
        }
        return xstatus;
    }

/* Notifies the application when ready to play */
void
    NotifyJava_NotifyPPBStatus(_in_ ULONG monitor_id, _in_ ULONG program_id, _in_ ULONG ppc_state)
    {
        EPGE_DBG(("NotifyJava_NotifyPPBStatus: monitor_id[%d] program_id[%d] ppc_state[%d]",
                   monitor_id, program_id, ppc_state));

        if(streamMonitorCallback != NULL)
        {
            streamMonitorCallback(monitor_id, program_id, ppc_state);
        }
        else
        {
            if ((ppc_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY)
                || (ppc_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_DOWNLOAD_STOPPED))
            {
                ENGAPIStreamDestroyMonitor( monitor_id);
            }
        }
    }

void
    ExitItvOnPPC(_in_ ULONG monitor_id, _in_ ULONG program_id, _in_ ULONG ppc_state)
    {
        STATUS status = ERROR;
        APPLICATION_TYPE app_type = A_NONE;
        STREAM_PPC_INFO ppc_info = {0};
        PDL_PLAYBACK_SETTINGS pdl_playback_settings = MODE_MANUAL;

        app_type = ENGAPIStatesGetApplicationType();
        status = ENGAPISessionGetPDLPlaybackSettings(&pdl_playback_settings);

        EPGE_DBG(("ExitItvOnPPC:ENGAPISessionGetPDLPlaybackSettings: status[%d] PDL Mode[%d]",
                status, pdl_playback_settings));

        /* Kill the interactive when mode is READY_TO_PLAY */
        if ((status == OK) && (pdl_playback_settings == MODE_READY_TO_PLAY) && (app_type == A_ITV) &&
            (ppc_state == XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY))
        {
            ppc_info.program_id = program_id;
            ppc_info.ppc_state = ppc_state;
            ENGAPIAppStateSetPPCInfo(&ppc_info);

            ENGAPIAppStateSetLastITVExitEvent(AP_EV_XCATALOG_NOTIFY_PPC);
            ApplicationExitInteractive();
        }
    }

static void GetPPCconfigParams(_in_ BOOLEAN is_monitor_to_purchase,
                _out_ PPC_CONFIG_INTEPRETATION_TYPE *ppc_type,
                _out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS                  status           = ERROR;
    PPC_CONFIG_FOR_PURCHASE ppc_for_purchase = {PPC_CONFIG_NONE, {0}};
    UBYTE   ppc_set = 0;

    EPGE_DBG(("GetPPCconfigParams: is_monitor_to_purchase[%d]", is_monitor_to_purchase));

    if (is_monitor_to_purchase == FALSE)
    {
        STORAGE_GetPPCConfigParams(nvram_ppc_config_params);
        *ppc_type = CLIENT_GetPPCConfigValueType();
    }
    else
    {
        status = CLIENT_GetPPCConfigForEngineInitiatedPurchase((void *)&ppc_for_purchase);
        if (status == OK)
        {
            *ppc_type = ppc_for_purchase.ppc_type;

            nvram_ppc_config_params->ppc_target_set = ppc_for_purchase.ppc_config.ppc_target_set;
            for (; ((ppc_set < NVRAM_PPC_TARGET_SET) && (ppc_set < CLIENT_PPC_TARGET_SET)); ppc_set++)
            {
                nvram_ppc_config_params->ppc_params[ppc_set].min_resident_duration =
                    ppc_for_purchase.ppc_config.ppc_params[ppc_set].min_resident_duration;

                nvram_ppc_config_params->ppc_params[ppc_set].min_future_duration =
                    ppc_for_purchase.ppc_config.ppc_params[ppc_set].min_future_duration;

                nvram_ppc_config_params->ppc_params[ppc_set].min_download_duration =
                    ppc_for_purchase.ppc_config.ppc_params[ppc_set].min_download_duration;

                EPGE_DBG(("GetPPCconfigParams: tr[%d] tf[%d] t0[%d]",
                            nvram_ppc_config_params->ppc_params[ppc_set].min_resident_duration,
                            nvram_ppc_config_params->ppc_params[ppc_set].min_future_duration,
                            nvram_ppc_config_params->ppc_params[ppc_set].min_download_duration));
            }
        }
        EPGE_DBG(("GetPPCconfigParams: ppc_type[%d] status[%d]", *ppc_type, status));
    }
}

#endif /* FEATURE_IP_PDL */

static STATUS GetComponentDescriptionInfo(_in_ UBYTE *component_desc, _in_ USHORT desc_length,
        _out_ COMPONENT_INFO *comp_info, _out_ UBYTE *description, _in_out_ USHORT *descrip_len)
{
    STATUS status = ERROR;

    if (NULL != component_desc && desc_length != 0)
    {
        if (NULL != comp_info)
        {
            comp_info->stream_content = (component_desc[0] & 0x0f);
            comp_info->component_type = component_desc[1];
            comp_info->component_tag = component_desc[2];
            memcpy((void*)comp_info->lang_code.lang,
                    (void*)(component_desc+3),3);
            EPGE_DBG(("GetComponentDescriptionInfo: stream[%d] compType[%d] Tag[%d] lang[%c%c%c]",
                comp_info->stream_content, comp_info->component_type,
                comp_info->component_tag, comp_info->lang_code.lang[0],
                comp_info->lang_code.lang[1], comp_info->lang_code.lang[2]));
         }

        /* subtrack 6 bytes from descriptor length to get component description length */
        if (NULL != description && (*descrip_len > (desc_length - 6)))
        {
            memcpy(description, (component_desc + 6),(desc_length - 6));
            description[(desc_length - 6)] = '\0';
            *descrip_len = ((desc_length - 6) + 1);
            EPGE_DBG(("GetComponentDescriptionInfo: desc_length[%d]",
                *descrip_len));
        }

        status = OK;
    }

    EPGE_DBG(("GetComponentDescriptionInfo: return status[%d]", status));

    return status;
}

static AUDIO_COMPONENT_CONTENT_TYPE
            GetAudioComponentContentType(AUDIO_COMPONENT_TYPE audio_type, UBYTE audio_content_type)
{
    AUDIO_COMPONENT_CONTENT_TYPE content_type = AUDIO_COMPONENT_CONTENT_TYPE_NONE;

    switch(audio_type)
    {
        case MPEG_ONE_AUDIO:
        {
            switch(audio_content_type)
            {
                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_SINGLE_MONO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_DUAL_MONO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_DUAL_MONO;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_STEREO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_STEREO;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_MULTI_LINGUAL_MULTI_CHANNEL:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_MULTI_LINGUAL_CHANNEL;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_SURROUND_SOUND:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_SURROUND_SOUND;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_VISUALLY_IMPAIRED:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_HARD_OF_HEARING:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_OF_HEARING;
                    break;

                case COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_RECEIVER_MIXED_SUPPLEMENTARY_AUDIO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_REC_MIXED_SUPPL_AUDIO;
                    break;

                default:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_NONE;
            }
        }
            break;

        case MPEG_FOUR_AAC_AUDIO:
        case MPEG_TWO_AAC_AUDIO:
        {
            switch(audio_content_type)
            {
                case COMPONENT_TYPE_AAC_AUDIO_SINGLE_MONO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO;
                    break;

                case COMPONENT_TYPE_AAC_AUDIO_STEREO:
                case COMPONENT_TYPE_AAC_AUDIO_VERSION2_STEREO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_STEREO;
                    break;

                case COMPONENT_TYPE_AAC_AUDIO_SURROUND_SOUND:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_SURROUND_SOUND;
                    break;

                case COMPONENT_TYPE_AAC_AUDIO_VISUALLY_IMPAIRED:
                case COMPONENT_TYPE_AAC_AUDIO_VERSION2_VISUALLY_IMPAIRED:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED;
                    break;

                case COMPONENT_TYPE_AAC_AUDIO_HARD_OF_HEARING:
                case COMPONENT_TYPE_AAC_AUDIO_VERSION2_HARD_OF_HEARING:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_OF_HEARING;
                    break;

                case COMPONENT_TYPE_AAC_AUDIO_VERSION2_REC_MIXED_SUPPL_AUDIO:
                case COMPONENT_TYPE_AAC_AUDIO_REC_MIXED_SUPPL_AUDIO:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_REC_MIXED_SUPPL_AUDIO;
                    break;

                default:
                    content_type = AUDIO_COMPONENT_CONTENT_TYPE_NONE;
            }
        }
            break;

        /*
         * As per the DVB standard, content type is not defined for those audio types. since that,
         * Engine is assign the audio content type as NONE for this audio type.
         */
        case MPEG_TWO_AUDIO:
        case MPEG_FOUR_AUDIO:
        case AC3_AUDIO:
        case AC3_PLUS_AUDIO:

        default:
            content_type = AUDIO_COMPONENT_CONTENT_TYPE_NONE;
            break;
    }

    EPGE_DBG(("GetAudioComponentContentType: contentType[%d]",
        audio_content_type));
    return audio_content_type;
}

static void UpdateServiceOverrideLangInfoCache(_in_ LOCATOR *service_loc,
        _in_ ISO639 *language, _in_ COMPONENT_OVERRIDE_SELECTION_INFO *override_info,
        _in_ SUBTITLE_INFO *subtitle_info)
{
    USHORT service_comp_index = 0;

    EPGE_DBG(("UpdateServiceOverrideLangInfoCache: ServiceRef = %u: %u: %u, "
        "language = %c%c%c", service_loc->loc.srv_ref.original_network_id, service_loc->loc.srv_ref.transport_stream_id, service_loc->loc.srv_ref.service_id, \
                                                                    language->lang[0],language->lang[1],language->lang[2]));

    f_serv_override_lang_info.service_loc = *service_loc ;

    if (override_info->comp_type == CT_AUDIO)
    {
        service_comp_index = SERVICE_OVERRIDE_AUDIO_COMP_INDEX;
    }
    else if (override_info->comp_type == CT_SUBTITLES)
    {
        service_comp_index = SERVICE_OVERRIDE_SUBTITLE_COMP_INDEX;

        /* Caching the subtitle info */
        f_serv_override_lang_info.service_override_info[service_comp_index].subtitle_info = *subtitle_info;
    }

    f_serv_override_lang_info.service_override_info[service_comp_index].componenet_type = override_info->comp_type  ;
    f_serv_override_lang_info.service_override_info[service_comp_index].override_lang = *language ;
    f_serv_override_lang_info.service_override_info[service_comp_index].selction_type = override_info->comp_override_sel_type ;

    if (override_info->comp_override_sel_type == COMPONENT_OVERRIDE_SELECTION_BY_INDEX )
    {
        f_serv_override_lang_info.service_override_info[service_comp_index].index = override_info->value.index ;
        EPGE_DBG(("UpdateServiceOverrideLangInfoCache:override_info->value.index = %u",override_info->value.index));
    }
    else if (override_info->comp_override_sel_type == COMPONENT_OVERRIDE_SELECTION_BY_TYPE )
    {
        if (override_info->comp_type == CT_AUDIO)
            f_serv_override_lang_info.service_override_info[service_comp_index].subcomponent_type = override_info->value.audio_comp_type;
        else if (override_info->comp_type == CT_SUBTITLES)
            f_serv_override_lang_info.service_override_info[service_comp_index].subcomponent_type = override_info->value.sub_type;
    }
}

static STATUS SetOverrideLanguageInAdvance(_in_ XCONNECTION xconnection, _in_ XCONNTYPE next_xconn_type)
{
    STATUS status = ERROR;
    ISO639 language = {{0}};
    USHORT service_comp_index = 0;
    COMPONENT_OVERRIDE_SELECTION_INFO info = {0};

    EPGE_DBG(("SetOverrideLanguageInAdvance: xconnection = %lu, next_xconn_type = %u",xconnection, next_xconn_type));

    EPGE_DBG(("SetOverrideLanguageInAdvance: is_audio_overriden = %u, is_subtitle_overriden = %u, ServiceRef = %u %u %u",f_serv_override_lang_info.service_override_info[SERVICE_OVERRIDE_AUDIO_COMP_INDEX].componenet_type,
        f_serv_override_lang_info.service_override_info[SERVICE_OVERRIDE_SUBTITLE_COMP_INDEX].componenet_type,
        f_serv_override_lang_info.service_loc.loc.srv_ref.original_network_id,
        f_serv_override_lang_info.service_loc.loc.srv_ref.transport_stream_id,
        f_serv_override_lang_info.service_loc.loc.srv_ref.service_id));

    for(service_comp_index = 0; service_comp_index < SERVICE_OVERRIDE_MAX_NUM_COMPONENT; service_comp_index++)
    {
        info.comp_type = 0;

        if (f_serv_override_lang_info.service_override_info[service_comp_index].componenet_type == CT_AUDIO)
        {
            info.comp_type = CT_AUDIO;
        }
        else if (f_serv_override_lang_info.service_override_info[service_comp_index].componenet_type == CT_SUBTITLES)
        {
            info.comp_type = CT_SUBTITLES;
        }

        if((info.comp_type == CT_AUDIO) || (info.comp_type == CT_SUBTITLES))
        {
            info.comp_override_sel_type = f_serv_override_lang_info.service_override_info[service_comp_index].selction_type ;

            memcpy(&language, &f_serv_override_lang_info.service_override_info[service_comp_index].override_lang, sizeof(ISO639));
            EPGE_DBG(("SetOverrideLanguageInAdvance: language = %c%c%c",language.lang[0],language.lang[1],language.lang[2]));

            if (f_serv_override_lang_info.service_override_info[service_comp_index].selction_type == COMPONENT_OVERRIDE_SELECTION_BY_INDEX )
            {
                info.value.index = f_serv_override_lang_info.service_override_info[service_comp_index].index ;
            }
            else if (f_serv_override_lang_info.service_override_info[service_comp_index].selction_type == COMPONENT_OVERRIDE_SELECTION_BY_TYPE )
            {
                if(info.comp_type == CT_AUDIO)
                    info.value.audio_comp_type = f_serv_override_lang_info.service_override_info[service_comp_index].subcomponent_type ;
                else if(info.comp_type == CT_SUBTITLES)
                    info.value.sub_type = f_serv_override_lang_info.service_override_info[service_comp_index].subcomponent_type ;
            }

            status = APISelectOverrideLanguageInAdvanceEx(xconnection, &info, &language,
                &f_serv_override_lang_info.service_override_info[service_comp_index].subtitle_info, next_xconn_type);
            EPGE_DBG(("SetOverrideLanguageInAdvance: APISelectOverrideLanguageInAdvanceEx: status = %u",status));
        }
    }

    EPGE_DBG(("SetOverrideLanguageInAdvance : exit : status = %u",status));
    return status ;
}

static BOOLEAN IsTuningToSameHybridService(_in_ SERVICE_REF *next_serv_ref)
{
    BOOLEAN is_same = FALSE;
#if ((defined FEATURE_OPTIMIZED_SERVICE_LIST) && (defined FEATURE_HYBRID_SERVICE_LIST))
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {0};
    LOCATOR next_serv_loc = {0};
    EPG_SERVICE_INFO next_serv_info = {0};

    EPGE_DBG(("IsTuningToSameHybridService:ServiceRef:NID[%d] TSID[%d] SID[%d]",f_serv_override_lang_info.service_loc.loc.srv_ref.original_network_id,
        f_serv_override_lang_info.service_loc.loc.srv_ref.transport_stream_id,f_serv_override_lang_info.service_loc.loc.srv_ref.service_id));

    EPGE_DBG(("IsTuningToSameHybridService:next_serv_ref:NID[%d] TSID[%d] SID[%d]",next_serv_ref->original_network_id,
      next_serv_ref->transport_stream_id,next_serv_ref->service_id));

    status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&f_serv_override_lang_info.service_loc,
                &serv_info);

    if((status == OK) && (serv_info.hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE))
    {
        next_serv_loc.loc.srv_ref = *next_serv_ref;
        next_serv_loc.loc_type    = LOCATOR_TYPE_DVB_SERVICE;

        status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&next_serv_loc,
                &next_serv_info);
        if((status == OK) && serv_info.actual_channel_num == next_serv_info.actual_channel_num)
        {
            is_same = TRUE;
            EPGE_DBG(("IsTuningToSameHybridService: is_same[%d]",is_same));
        }
    }
#endif /*(defined FEATURE_OPTIMIZED_SERVICE_LIST) && (defined FEATURE_HYBRID_SERVICE_LIST)*/
    EPGE_DBG(("IsTuningToSameHybridService: is_same[%d]",is_same));

    return is_same;
}

static STATUS GetIndexFromContextID(_in_ CONTEXT_ID context_id, USHORT *context_index)
{
    STATUS status = ERROR;
    for (*context_index = 0; *context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; (*context_index)++)
    {
        if (f_av_blocking_module_data[*context_index].context_id == context_id)
        {
            status = OK;
            break;
        }
    }
    return status;
}

#if defined (FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined(FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
static void RetrieveNUpdateLangCacheInfo(XCONNECTION decoder_xconn, SERVICE_REF *next_transition_serv_ref)
{
    COMPONENT_OVERRIDE_SELECTION_INFO override_info = {0};
    SUBTITLE_INFO subtitle_info = {0};
    LOCATOR srv_locator = {0};
    USHORT audio_index = 0xFF;
    USHORT total_num_audios = 1;
    AUDIO_DESC_EX audio_desc = {0};
    LANG_PREF preference = 0;
    ISO639 lang = {{0}};
    /* Retrive the current Audio and subtitle info from teh core, before going to RB PLAYBACK mode,
       update Engine cache and same info is given back to the CORE during the RB playback mode.
       During any PLAYBACK mode CORE doesn't have the Service reference values, the values are {0,0,0}
       by which CORE caches the overridden service language info per service. */
    APIEnquireCurrentAudioIndex(decoder_xconn, &audio_index);
    EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo: decoder_xconn = 0x%X index = %d", decoder_xconn, audio_index));

    APIGetAudioLangDescEx(decoder_xconn, next_transition_serv_ref, audio_index, &total_num_audios, &audio_desc);
    EPGE_DBG(("STREAM_HandleServiceOverrideLanguageInfo: lang[%c:%c:%c] total_num_audios = %d comp type - %d", audio_desc.lang.lang[0], audio_desc.lang.lang[1], audio_desc.lang.lang[2], total_num_audios, audio_desc.type));

    STREAMSTATE_GetCurrentLiveLocator(&srv_locator);

    override_info.comp_type = CT_AUDIO;
    /* COMPONENT_OVERRIDE_SELECTION_BY_TYPE : is used in cachin the current playing audio and subtitle sub-component type and language info
       from the core and it covers the case of COMPONENT_OVERRIDE_SELECTION_BY_INDFEX */
    override_info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
    override_info.value.index = audio_index;
    override_info.value.audio_comp_type = audio_desc.type;
    /* Update the current playing Audio info in cache */
    UpdateServiceOverrideLangInfoCache(&srv_locator, &(audio_desc.lang), &override_info, &subtitle_info);

    APIGetCurrentSubtitleInfo(&preference, &lang, &subtitle_info, decoder_xconn);

    override_info.comp_type = CT_SUBTITLES;
    override_info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
    override_info.value.sub_type = subtitle_info.sub_type;
    /* Update the current playing Subtitle info in cache */
    UpdateServiceOverrideLangInfoCache(&srv_locator, &lang, &override_info, &subtitle_info);

}
#endif /* FEATURE_CACHE_OVERRIDE_LANGAUGE_PER_SERVICE  Or FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */

STATUS ENGAPIStreamGetComponentEsInfo( _in_ XCONNECTION xconnection, _in_ ES_COMPONENT_TYPE comp_type,
                                 _out_ PMT_ES_COMPONENT_INFO* info,
                                 _in_out_ UBYTE *num_of_modules )
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIStreamGetComponentEsInfo"));
    EPGE_DBG(("ENGAPIStreamGetComponentEsInfo xconnection=%u,comp_type=%d",xconnection,comp_type ));

    status = APIGetComponentEsInfo( xconnection, comp_type, (MODULE_ES_INFO*)info, num_of_modules );

    EPGE_EXIT_DBG(("ENGAPIStreamGetComponentEsInfo"));

    return (status);
}

#ifdef FEATURE_AMS
static STATUS LogAmsLanguage(_in_ AMS_ACTION_ID ams_action_id, _in_ AMS_LANGUAGE_SETTING_TYPE lang_setting_type,
    _in_ ISO639 old_lang, _in_ ISO639 new_lang)
{
    STATUS ams_status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_LANGUAGE_SETTING;
    data.ams_log_info.action_id = ams_action_id;
    data.data_set.setting_data_change.setting_type = lang_setting_type;

    if (!IS_SAME_LANGUAGE(old_lang.lang, new_lang.lang))
    {
        memcpy((void*)data.data_set.setting_data_change.old_data.lang.lang,
                old_lang.lang, sizeof(ISO639));
        memcpy((void*)data.data_set.setting_data_change.new_data.lang.lang,
                new_lang.lang, sizeof(ISO639));

        EPGE_DBG(("LogAmsLanguage: old[%c%c%c] new[%c%c%c]",
                   data.data_set.setting_data_change.old_data.lang.lang[0],
                   data.data_set.setting_data_change.old_data.lang.lang[1],
                   data.data_set.setting_data_change.old_data.lang.lang[2],
                   data.data_set.setting_data_change.new_data.lang.lang[0],
                   data.data_set.setting_data_change.new_data.lang.lang[1],
                   data.data_set.setting_data_change.new_data.lang.lang[2]));

        ams_status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogAmsLanguage: AMSDATA_MakePayloadAndLog:status[%d]",
                   ams_status));
    }
    return (ams_status);
}

STATUS STREAM_UpdateAMSComponentCurrentLanguage(XCONNECTION xconn, COMPONENT_TYPE ct_type)
{
    STATUS ams_status = OK;
    LANG_PREF preference = DEFAULT_LANG;
    ISO639 current_audio_lang = {{0}};
    ISO639 current_subtitle_lang = {{0}};
    ISO639 default_audio_lang = {{0}};
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    EPGE_ENTRY_DBG(("STREAM_UpdateAMSComponentCurrentLanguage"));
    EPGE_DBG(("STREAM_UpdateAMSComponentCurrentLanguage xconnection = %u Component_type = %d", xconn, ct_type));

    switch(ct_type){
        case CT_AUDIO:
            ams_status = APIEnquireCurrentAudioLanguage(&preference,
                                &current_audio_lang, xconn);
            if(OK == ams_status)
            {
                EPGE_DBG(("STREAM_UpdateAMSComponentCurrentLanguage : Logging Audio language for XCONN [%d]", xconn));
                /* Logging current Audio Language into AMS Engine */
                ams_status = LogAmsLanguage(AMS_ACTION_ID_VIEWED,
                                AMS_LANGUAGE_SETTING_AUDIO, default_audio_lang, current_audio_lang);
            }
            break;

        case CT_SUBTITLES:
            ams_status = APIEnquireCurrentSubtitleLanguage(&preference,
                                &current_subtitle_lang, xconn);
            if(OK == ams_status)
            {
                EPGE_DBG(("STREAM_UpdateAMSComponentCurrentLanguage : Logging Subtitle language for XCONN [%d]", xconn));
                /* Logging current Subtitle Language into AMS Engine */
                ams_status = LogAmsLanguage(AMS_ACTION_ID_VIEWED,
                                AMS_LANGUAGE_SETTING_SUBTITLE, default_audio_lang, current_subtitle_lang);
            }
            break;

        default:
            break;
    }

    EPGE_DBG(("STREAM_UpdateAMSComponentCurrentLanguage status = %u",ams_status));
    EPGE_EXIT_DBG(("STREAM_UpdateAMSComponentCurrentLanguage"));

    return (ams_status);
}
#endif

