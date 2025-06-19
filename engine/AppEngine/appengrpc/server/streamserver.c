/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Stream stub Module                                  *
*  File Name           :                                                      *
*  Author              :  Akash R                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream Stub                                         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:  aksahr $$Date:  Jun 14 2012 11:30:00      $  *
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

/* MW Specific Header*/
#include "systemutil_common.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

/* Core includes */
#include "type.h"
#include "nds/xstd.h"
#include "apitype.h"
#include "device.h"
#include "hditype.h"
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
#include "apiipc.h"
#include "locator.h"

/* AppEngine Specific Header*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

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
//#include "session.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */

#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"

/*IPC Specific Header*/
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "streamserver.h"
#include "streamstateserver.h"

#define MAX_NUM_ES_COMPONENTS   (20)

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif
#define EXTRACT_STREAM_TYPE(a,b,c)          \
    if ( b == ES_COMPONENT_AUDIO )          \
    {                                       \
        c = a.audio_type;                   \
    }                                       \
    else if ( b == ES_COMPONENT_VIDEO )     \
    {                                       \
        c = a.video_type;                   \
    }                                       \
    else if ( b == ES_COMPONENT_OTHERS )    \
    {                                       \
        c = a.es_type;                      \
    }

SYSTEM_STATUS ENGAPIStreamGetComponentEsInfo_Stub( uint32_t msg_id, uint8_t *pl,
                                             uint32_t pl_sz, IPCUtil_Message *msg)
{
    STATUS status = ERROR;
    SYSTEM_STATUS ipc_status= SERIALIZE_FAILURE;
    XCONNECTION xconnection;
    ES_COMPONENT_TYPE comp_type;
    UBYTE num_of_modules = 0;
    PMT_ES_COMPONENT_INFO info[20];
    uint32_t msg_len = 0;
    UBYTE count = 0;
    ULONG stream_type = 0;

    /* Deserialise the IPC data into required variables */
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,(uint32_t*)&xconnection);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,(uint32_t*)&comp_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl,(uint8_t*)&num_of_modules);

    if ( num_of_modules > MAX_NUM_ES_COMPONENTS )
    {
        num_of_modules = MAX_NUM_ES_COMPONENTS;    /* Core limits this value to 20, so do it here also */
    }

    /* Call the actual ENGAPI for the functionality */
    status = ENGAPIStreamGetComponentEsInfo( xconnection, comp_type, &info[0], &num_of_modules );

    /* Time to serialise the output */
    msg_len = IPCUtil_SizeofUint32();   /* Even though STATUS is USHORT, allocate uint32, since the IPC_FW is reading uint32 */
    msg_len += sizeof(UBYTE);
    msg_len += (sizeof(PMT_ES_COMPONENT_INFO)* num_of_modules);

    IPCUtil_AllocateMessage(msg,msg_len,0);

    ipc_status = IPCUtil_SerializeUint32(msg,status);
    ipc_status |= IPCUtil_SerializeUint8(msg,num_of_modules);

    for ( count = 0; count < num_of_modules; count++ )
    {
        ipc_status |= IPCUtil_SerializeUint16(msg,(uint16_t)info[count].es_pid);
        EXTRACT_STREAM_TYPE(info[count].module_type,comp_type,stream_type);
        ipc_status |= IPCUtil_SerializeUint32(msg,stream_type);
        ipc_status |= IPCUtil_SerializeUint8(msg,(uint8_t)info[count].component_tag);
        ipc_status |= IPCUtil_SerializeUint8(msg,(uint8_t)info[count].language[0]);
        ipc_status |= IPCUtil_SerializeUint8(msg,(uint8_t)info[count].language[1]);
        ipc_status |= IPCUtil_SerializeUint8(msg,(uint8_t)info[count].language[2]);
    }

    return (ipc_status);
}

SYSTEM_STATUS ENGAPIStreamGetActiveAudioTrack_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT audio_index = 0;
    XCONNECTION xconn;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamGetActiveAudioTrack_Stub: xconn=%d", xconn));

    api_status = ENGAPIStreamGetActiveAudioTrack(&audio_index, xconn);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, audio_index);

    EPGE_DBG(("ENGAPIStreamGetActiveAudioTrack_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamSetActiveAudioTrack_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    USHORT audio_index = 0;
    XCONNECTION xconn;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&audio_index);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack_Stub: audio_index = %d, xconn=%d", audio_index, xconn));

    api_status = ENGAPIStreamSetActiveAudioTrack(audio_index, xconn);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamSetActiveAudioTrack_Stub Exit"));
    return status;

}

SYSTEM_STATUS ENGAPIStreamGetAudioTrackDesc_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT audio_index = 0;
    XCONNECTION xconn;
    ENGINE_AUDIO_DESC engine_audio_desc= {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&audio_index);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc_Stub: audio_index=%d, xconn=%d", audio_index, xconn));

    api_status = ENGAPIStreamGetAudioTrackDesc(audio_index, &engine_audio_desc, xconn);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(ENGINE_AUDIO_DESC);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&engine_audio_desc, sizeof(ENGINE_AUDIO_DESC));

    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamGetAudioTrackCount_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT audio_tracks_count = 0;
    XCONNECTION xconn;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamGetAudioTrackCount_Stub: xconn=%d", xconn));

    api_status = ENGAPIStreamGetAudioTrackCount(&audio_tracks_count, xconn);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, audio_tracks_count);

    EPGE_DBG(("ENGAPIStreamGetAudioTrackCount_Stub Exit"));
    return status;
}
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
SYSTEM_STATUS ENGAPIStreamGetSubtitleTrackCount_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT subtitle_count = 0;
    XCONNECTION xconn;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamGetSubtitleTrackCount_Stub: xconn=%d", xconn));

    api_status = ENGAPIStreamGetSubtitleTrackCount(&subtitle_count, xconn);
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, subtitle_count);

    EPGE_DBG(("ENGAPIStreamGetSubtitleTrackCount_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamGetActiveSubtitleTrack_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT subtitle_index = 0;
    XCONNECTION xconn;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack_Stub: xconn=%d", xconn));

    api_status = ENGAPIStreamGetActiveSubtitleTrack(&subtitle_index, xconn);
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, subtitle_index);

    EPGE_DBG(("ENGAPIStreamGetActiveSubtitleTrack_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamSetActiveSubtitleTrack_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    USHORT subtitle_index = 0;
    XCONNECTION xconn;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&subtitle_index);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack_Stub: subtitle_index = %d, xconn=%d", subtitle_index, xconn));

    api_status = ENGAPIStreamSetActiveSubtitleTrack(subtitle_index, xconn);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamSetActiveSubtitleTrack_Stub Exit"));
    return status;

}

SYSTEM_STATUS ENGAPIStreamGetSubtitleTrackProperties_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT subtitle_index = 0;
    XCONNECTION xconn;
    ENGINE_SUBTITLE_PROPERTIES subt_prop = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&subtitle_index);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties_Stub: subtitle_index=%d, xconn=%d", subtitle_index, xconn));

    api_status = ENGAPIStreamGetSubtitleTrackProperties(subtitle_index, xconn, &subt_prop);
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(ENGINE_SUBTITLE_PROPERTIES);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&subt_prop, sizeof(ENGINE_SUBTITLE_PROPERTIES));

    EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties_Stub Exit"));
    return status;
}
#endif  /* FEATURE_ALL_SUBTITLING_SERVICES */

SYSTEM_STATUS ENGAPIStreamEnableAVDecoding_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    BOOLEAN enableAV = 0;
    ULONG msg_len = 0;
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPIStreamEnableAVDecoding_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&enableAV);
    EPGE_DBG((" ENGAPIStreamEnableAVDecoding_Stub : enableAV= %d", enableAV));

    api_status = ENGAPIStreamEnableAVDecoding(enableAV);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamEnableAVDecoding_Stub Exit"));
    return status;
}


SYSTEM_STATUS ENGAPIStreamStartAVDecoding_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    api_status = ENGAPIStreamStartAVDecoding();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamStartAVDecoding_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamStopAVDecoding_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    VIDEO_STOP_MODES    mode = FZ_DEFAULT;
    ULONG msg_len = 0;
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&mode);

    EPGE_DBG(("ENGAPIStreamStopAVDecoding_Stub: mode = %d", mode));

    api_status = ENGAPIStreamStopAVDecoding(mode);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamStopAVDecoding_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamGetVideoParameter_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    VIDEO_CONFIG video_config = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0;
    STATUS api_status = ERROR;

    api_status = ENGAPIStreamGetVideoParameter(&video_config);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(VIDEO_CONFIG);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&video_config, sizeof(VIDEO_CONFIG));

    EPGE_DBG(("ENGAPIStreamGetVideoParameter_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamSelectOverrideLanguage_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    STREAM_COMPONENT_OVERRIDE_INFO override_info = {{{0}}, 0};
    ISO639 language = {{0,0,0}};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,(uint32_t*)&xconnection);
    pl = IPCUtil_DeSerializeData(pl, (uint8_t *)&override_info, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
    pl = IPCUtil_DeSerializeData(pl, (uint8_t *)&language, sizeof(ISO639));

    api_status = ENGAPIStreamSelectOverrideLanguage(xconnection, &override_info, &language);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPITriggerStreamRefresh_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    USHORT component_type = 0;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&component_type);
    EPGE_DBG(("ENGAPITriggerStreamRefresh_Stub: component_type = %d", component_type));

    api_status = ENGAPITriggerStreamRefresh(component_type);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPITriggerStreamRefresh_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIUpdateAudioEncodingFormat_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    ULONG encoding_format = 0;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&encoding_format);
    EPGE_DBG(("ENGAPIUpdateAudioEncodingFormat_Stub: Encoding Format = %d", encoding_format));

    api_status = ENGAPIUpdateAudioEncodingFormat(encoding_format);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIUpdateAudioEncodingFormat_Stub Exit"));
    return status;
}

