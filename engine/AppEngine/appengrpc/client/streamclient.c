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
*  Task/Module Name    :  Stream state
*  File Name           :
*  Author              :  Akash R                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   akashr     $$Date:   Jun 14 2013 11:22:00 $ *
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
#include <nds/xstd.h>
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

/* MW Specefic */
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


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

/*******************Static functions declaration ****************/

static XSTATUS SetActiveTrack(_in_ USHORT indx, _in_ XCONNECTION xconn,_in_ USHORT msg_id);

static XSTATUS GetActiveTrack(_out_ USHORT* indx, _in_ XCONNECTION xconn,_in_ USHORT msg_id);

static XSTATUS GetTrackCount(_out_ USHORT* param, _in_ XCONNECTION xconn,_in_ USHORT msg_id);

/****************External Functions Exposed ******************************/

STATUS ENGAPIStreamGetComponentEsInfo( XCONNECTION xconnection, ES_COMPONENT_TYPE comp_type, PMT_ES_COMPONENT_INFO* info, UBYTE *num_of_modules )
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;
    uint8_t msg_len = 0;
    uint8_t out_len = 0;
    const uint8_t *args = NULL;
    UBYTE count = 0;
    uint32_t stream_type = 0;

    if ( ( num_of_modules != NULL ) && ( info != NULL ) )
    {
        /* Calculate the input message length */
        msg_len = sizeof(uint32_t);
        msg_len += sizeof(uint32_t);
        msg_len += sizeof(uint8_t);

        /* Calculate the output message length; in case of buffer filled by MW, allocate max memory, but deserialising,
         * deserialise only the required number */
        out_len = sizeof(UBYTE);
        out_len += (sizeof(PMT_ES_COMPONENT_INFO)* (*num_of_modules));

        IPCUtil_AllocateMessage(&msg,msg_len,out_len);

        status = IPCUtil_SerializeUint32(&msg,xconnection);
        status |= IPCUtil_SerializeUint32(&msg,comp_type);
        status |= IPCUtil_SerializeUint8(&msg,*num_of_modules);


        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_ES_COMPONENT_INFO;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if ( status == OK )
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args,(uint8_t*)num_of_modules);

            for ( count = 0; count < *num_of_modules; count++ )
            {
                args = IPCUtil_DeserializeUint16(args,(uint16_t*)&(info[count].es_pid));
                EXTRACT_STREAM_TYPE(info[count].module_type,comp_type,stream_type);
                args = IPCUtil_DeserializeUint32(args,(uint32_t*)&stream_type);
                args = IPCUtil_DeserializeUint8(args,(uint8_t*)&(info[count].component_tag));
                args = IPCUtil_DeserializeUint8(args,(uint8_t*)&(info[count].language[0]));
                args = IPCUtil_DeserializeUint8(args,(uint8_t*)&(info[count].language[1]));
                args = IPCUtil_DeserializeUint8(args,(uint8_t*)&(info[count].language[2]));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    return (status);
}

XSTATUS ENGAPIStreamGetActiveAudioTrack(_out_ USHORT *audio_index, _in_ XCONNECTION xconn)
{
    return GetActiveTrack(audio_index, xconn, EPGE_RPC_FUNC_ID_GET_ACTIVE_AUDIO_TRACK);
}

XSTATUS ENGAPIStreamSetActiveAudioTrack(_in_ USHORT audio_index, _in_ XCONNECTION xconn)
{
    return SetActiveTrack(audio_index, xconn, EPGE_RPC_FUNC_ID_SET_ACTIVE_AUDIO_TRACK);
}

XSTATUS ENGAPIStreamGetAudioTrackDesc(_in_ USHORT audio_index,
        _out_ ENGINE_AUDIO_DESC* engine_audio_desc, _in_  XCONNECTION xconn)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc"));

    if (NULL != engine_audio_desc)
    {
        msg_len += IPCUtil_SizeofUint16();
        msg_len += IPCUtil_SizeofUint32();

        out_len += sizeof(ENGINE_AUDIO_DESC);

        EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint16(&msg, audio_index);
        stat |= IPCUtil_SerializeUint32(&msg, xconn);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_AUDIO_TRACK_DESC;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)engine_audio_desc, sizeof(ENGINE_AUDIO_DESC));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamGetAudioTrackDesc: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamGetAudioTrackDesc: SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStreamGetAudioTrackDesc Exit"));
    return status;
}

XSTATUS ENGAPIStreamGetAudioTrackCount(_out_ USHORT* audio_tracks_count, _in_  XCONNECTION xconn)
{
    return GetTrackCount(audio_tracks_count, xconn, EPGE_RPC_FUNC_ID_GET_AUDIO_TRACK_COUNT);
}

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
XSTATUS ENGAPIStreamGetSubtitleTrackCount(_out_ USHORT* subtitle_count, _in_ XCONNECTION xconn)
{
    return GetTrackCount(subtitle_count, xconn, EPGE_RPC_FUNC_ID_GET_SUBTITLE_TRACK_COUNT);
}

XSTATUS ENGAPIStreamGetActiveSubtitleTrack(_out_ USHORT* subtitle_index, _in_ XCONNECTION xconn)
{
    return GetActiveTrack(subtitle_index, xconn, EPGE_RPC_FUNC_ID_GET_ACTIVE_SUBTITLE_TRACK);
}

XSTATUS ENGAPIStreamSetActiveSubtitleTrack(_in_ USHORT subtitle_index, _in_ XCONNECTION xconn)
{
    return SetActiveTrack(subtitle_index, xconn, EPGE_RPC_FUNC_ID_SET_ACTIVE_SUBTITLE_TRACK);
}

XSTATUS ENGAPIStreamGetSubtitleTrackProperties(_in_ USHORT subtitle_index,
        _in_  XCONNECTION xconn, _out_ ENGINE_SUBTITLE_PROPERTIES* subt_prop)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0;
    uint32_t out_len    = 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties"));

    if (NULL != subt_prop)
    {
        msg_len += IPCUtil_SizeofUint16();
        msg_len += IPCUtil_SizeofUint32();

        out_len += sizeof(ENGINE_SUBTITLE_PROPERTIES);

        EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint16(&msg, subtitle_index);
        stat |= IPCUtil_SerializeUint32(&msg, xconn);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SUBTITLE_TRACK_PROPERTIES;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)subt_prop, sizeof(ENGINE_SUBTITLE_PROPERTIES));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamGetSubtitleTrackProperties: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamGetSubtitleTrackProperties: SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStreamGetSubtitleTrackProperties Exit"));
    return status;
}
#endif  /* FEATURE_ALL_SUBTITLING_SERVICES */

STATUS ENGAPIStreamEnableAVDecoding(_in_ BOOLEAN enableAV)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIStreamEnableAVDecoding Start"));

    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint8(&msg, enableAV);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_ENABLE_AVDECODING;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPIStreamEnableAVDecoding: IPC SendSyncMsg Failed status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStreamEnableAVDecoding: SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIStreamEnableAVDecoding Exit"));

    return status;
}


STATUS ENGAPIStreamStartAVDecoding(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIStreamStartAVDecoding"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_START_AV_DECODING;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStartAVDecoding: IPC SendSyncMse Failed status[%d]", status));
    }

    EPGE_DBG(("ENGAPIStreamStartAVDecoding"));
    IPCUtil_FreeMessage(&msg);

    return status;
}

STATUS ENGAPIStreamStopAVDecoding(_in_ VIDEO_STOP_MODES mode)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPIStreamStopAVDecoding"));

    msg_len += IPCUtil_SizeofUint32();

    EPGE_DBG(("ENGAPIStreamStopAVDecoding: msg_len=%d", msg_len));

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, mode);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STOP_AV_DECODING;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStopAVDecoding: IPC SendSyncMse Failed status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStopAVDecoding: SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIStreamStopAVDecoding"));

    return status;
}

XSTATUS ENGAPIStreamGetVideoParameter(_out_ VIDEO_CONFIG *video_config)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t out_len    = 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStreamGetVideoParameter"));

    if (NULL != video_config)
    {
        out_len += sizeof(VIDEO_CONFIG);

        EPGE_DBG(("ENGAPIStreamGetVideoParameter: out_len=%d",out_len));

        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_VIDEO_PARAMETER;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)video_config, sizeof(VIDEO_CONFIG));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamGetVideoParameter: IPC SendSyncMsg Failed status[%d]", status));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIStreamGetVideoParameter Exit"));
    return status;
}

STATUS ENGAPIStreamSelectOverrideLanguage(_in_ XCONNECTION xconn, _in_ STREAM_COMPONENT_OVERRIDE_INFO* override_info, _in_ ISO639 *language)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage"));

    if ((NULL != override_info) && (NULL != language))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += sizeof(STREAM_COMPONENT_OVERRIDE_INFO);
        msg_len += sizeof(ISO639);

        EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage: msg_len=%d", msg_len));

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeUint32(&msg, xconn);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)override_info, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)language, sizeof(ISO639));

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SELECT_OVERRIDE_LANGUAGE;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK != status)
            {
                EPGE_ERROR_DBG(("ENGAPIStreamSelectOverrideLanguage: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamSelectOverrideLanguage: SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStreamSelectOverrideLanguage Exit"));
    return status;
}

STATUS ENGAPITriggerStreamRefresh(_in_ USHORT component_type)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPITriggerStreamRefresh"));

    msg_len += IPCUtil_SizeofUint16();

    EPGE_DBG(("ENGAPITriggerStreamRefresh: msg_len=%d", msg_len));

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, component_type);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_TRIGGER_STREAM_REFRESH; 
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPITriggerStreamRefresh: IPC SendSyncMse Failed status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPITriggerStreamRefresh: SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPITriggerStreamRefresh Exit"));
    return status;
}

STATUS ENGAPIUpdateAudioEncodingFormat(_in_ ULONG encoding_format)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIUpdateAudioEncodingFormat"));

    msg_len += IPCUtil_SizeofUint32();

    EPGE_DBG(("ENGAPIUpdateAudioEncodingFormat: msg_len=%d", msg_len));

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, encoding_format);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_UPDATE_ENCODING_FORMAT; 
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPIUpdateAudioEncodingFormat: IPC SendSyncMse Failed status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIUpdateAudioEncodingFormat: SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIUpdateAudioEncodingFormat Exit"));
    return status;
}
/****************************** Static Functions ****************************************/

static XSTATUS SetActiveTrack(_in_ USHORT indx, _in_ XCONNECTION xconn, _in_ USHORT msg_id)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0;
    uint32_t status     = ERROR;

    EPGE_DBG(("SetActiveTrack"));

    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint32();

    EPGE_DBG(("SetActiveTrack: msg_len=%d", msg_len));

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, indx);
    stat = IPCUtil_SerializeUint32(&msg, xconn);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = msg_id;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("SetActiveTrack: IPC SendSyncMse Failed status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SetActiveTrack: SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("SetActiveTrack Exit"));
    return status;
}

static XSTATUS GetActiveTrack(_out_ USHORT* indx, _in_ XCONNECTION xconn,_in_ USHORT msg_id)
{
    /* Since Get active track or count both has same set of arguments, sinlge API is used */
    return GetTrackCount(indx, xconn, msg_id);
}

static XSTATUS GetTrackCount(_out_ USHORT* param, _in_  XCONNECTION xconn,_in_ USHORT msg_id)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0;
    uint32_t out_len    = 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("GetTrackCount"));

    if (NULL != param)
    {
        msg_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint16();

        EPGE_DBG(("GetTrackCount: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint32(&msg, xconn);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = msg_id;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint16(args, (uint16_t *)param);
                EPGE_DBG(("GetTrackCount: audio_tracks_count=%d", *param));
            }
            else
            {
                EPGE_ERROR_DBG(("GetTrackCount: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("GetTrackCount: SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("GetTrackCount Exit"));
    return status;
}

