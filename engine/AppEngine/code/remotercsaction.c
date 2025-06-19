/******************************************************************************
*       Copyright (c) 2006       : NDS - News Digital Systems                                                   *
*                                                                                                                                       *
*           P R O P R I E T A R Y       C O N F I D E N T I A L                                                      *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                                  *
* without whose prior written permission its contents must not be published,                            *
* adapted or reproduced in any form or disclosed or issued to any third party.                         *
*******************************************************************************
*                                                                                                                                       *
*  Project Name        :  AppEngine                                                                                       *
*  Task/Module Name    :  RCS Request Hanlder Module                                                         *
*  File Name           :  remotercsaction                                                                               *
*  Author              : Chinnusamy                                                                                         *
*  Originated          :                                                                                                           *
*                                                                                                                                       *
*  Description         :  Interface to deal with RCS module                                                        *
*                      :                                                                                                                *
*                                                                                                                                       *
*******************************************************************************
*                                                                                                                                       *
*  Last Modification  (Ref. PVCS for Modification History)                                                        *
*  -------------------------------------------------------                                                                *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Dec 16 2011 17:26:02  $                           *
*                                                                                                                                       *
******************************************************************************/

/*
 * To remove error C2183: translation unit is empty
 * type.h inclusion excluded from FD switch
 */
#include "type.h"

#ifdef FEATURE_UPNP_MEDIARENDERER
#include "string.h"

#include "device.h"

/* XTV includes    */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "api_cmm.h"
#include "api_upnp.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_util.h"

/* AppEngine Includes */
#include "appbase.h"
#include "states.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "onsim.h"
#include "favourites.h"
#include "appmgr.h"
#include "streamstate.h"
#include "system.h"
#include "remoteaction.h"
#include "remotercsaction.h"
#include "applog.h"

/* Generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params)  EPGE_REMOTERCSACTION_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

/***********Defines************************************************************/
#define RCS_STATUS_SUCCESS 0

#define SET_RESPONSE_DESC_RESERVED1_BYTES 12
#define MUTE_DESC_SINGLE_LOOP_LEN 2
#define VOLUME_DESC_SINGLE_LOOP_LEN 3
#define VOLUMERANGE_DESC_SINGLE_LOOP_LEN 5

#define MAX_AUDIO_CHANNELS_AVAILABLE 1

#define MAX_DESC_LENGTH 100
#define MAX_RCS_REPLY_DESC_LENGTH (MAX_DESC_LENGTH + \
									SET_RESPONSE_DESC_RESERVED1_BYTES + 8)

/***********Structures*************************************************************/
typedef struct _CHANNEL_VOLUME_LEVELS
{
    USHORT volume_min;
    USHORT volume_max;
    USHORT dbvolume_level;
    BOOLEAN mute_state;
    /* In Engine, audio  channel types are not defined */
    UBYTE audio_channel_type;
}CHANNEL_VOLUME_LEVELS;

typedef struct _RCS_VOLUME_UPDATE
{
    CHANNEL_VOLUME_LEVELS ch_volume_level[MAX_AUDIO_CHANNELS_AVAILABLE];
    UBYTE audio_channels_count;
}RCS_VOLUME_UPDATE;

typedef struct _RCS_SET_ACTION_RESPONSE
{
    ULONG payload_handle;
    ULONG action_status;
}RCS_SET_ACTION_RESPONSE;

typedef struct _RCS_REPLY_DESC
{
    union
    {
        RCS_VOLUME_UPDATE volume_levels;
        RCS_SET_ACTION_RESPONSE action_response;
    }reply_info;
    UBYTE reply_desc_id;
}RCS_REPLY_DESC;

typedef struct _RCS_INPUT_PAYLOAD
{
    ULONG payload_handle;
    UBYTE input_payload[MAX_DESC_LENGTH];
    UBYTE actual_payload_length;
    UBYTE is_valid;
}RCS_INPUT_PAYLOAD;

/***************Static Variables****************************************************/
static RCS_INPUT_PAYLOAD f_current_action_payload_cache = {0};

/***************Static API Prototypes************************************************/
static STATUS ProcessRCSActionrequests(_in_ UBYTE *payload);

static STATUS NotifyJava_RemoteRCSAction(REMOTE_ACTION_PAYLOAD *payload);

static void cacheCurrentActionpayload(
    _in_ UBYTE *payload, _in_ USHORT size, _in_ ULONG payload_handle);

static STATUS ConstructAndNotifyRCSReplyDesc(RCS_REPLY_DESC *action_response);

static STATUS ParseSetMute(_in_ UBYTE *buf_data, _out_ REMOTE_ACTION_PAYLOAD *action_payload);

static STATUS ParseSetVolumeLevelDesc(_in_ UBYTE *buf_data, _out_ REMOTE_ACTION_PAYLOAD *action_payload);

static STATUS NotifyVolumeRange(void);

static void MapEPGFailuesToRCSErrors(_in_ ULONG faliure_reason, _out_ USHORT *rcs_error_code);

/***************Function Definitions************************************************/
STATUS REMOTERCSACTION_InitHandler(void)
{
    BOOLEAN is_mute = FALSE;
    BYTE left_level = 0;
    BYTE right_level = 0;

    APIGetMuteStatus(&is_mute);
    APIGetVolume(&left_level, &right_level);

    /* Theses values updated while bootup but after initializing UPNP modules
     */
    REMOTERCSACTION_NotifyMuteChange(is_mute);
    REMOTERCSACTION_NotifyVolumeChange(left_level, right_level);
    NotifyVolumeRange();

    return OK;
}

STATUS REMOTERCSACTION_Handler(_in_ void *payload)
{
    PL_RCS_COMMAND *rcs_payload = (PL_RCS_COMMAND *)payload;
    STATUS status = ERROR;

    if ((NULL != rcs_payload) && (NULL != rcs_payload->desc))
    {
        status = ProcessRCSActionrequests(rcs_payload->desc);
        EPGE_DBG((" REMOTERCSACTION_Handler: ProcessRCSActionrequests status = %d ",
            status));
    }

    return OK;
}

STATUS REMOTERCSACTION_UpdateCommandStatus(
    _in_ ULONG payload_handle, _in_ ULONG action_status, _in_ ULONG failure_reason)
{
    RCS_REPLY_DESC reply_desc;
    USHORT rcs_error_code = RCS_STATUS_SUCCESS;
    STATUS status = ERROR;

    MapEPGFailuesToRCSErrors(failure_reason, &rcs_error_code);

    reply_desc.reply_desc_id = RCS_STATUS_SET_RESPONSE;
    reply_desc.reply_info.action_response.payload_handle = payload_handle;
    reply_desc.reply_info.action_response.action_status = rcs_error_code;

    status = ConstructAndNotifyRCSReplyDesc(&reply_desc);

    EPGE_DBG((" REMOTERCSACTION_UpdateCommandStatus: return status = %d ",
        status));
    return status;
}

STATUS REMOTERCSACTION_NotifyMuteChange(_in_ BOOLEAN mute_update)
{
    RCS_REPLY_DESC mute_state;
    STATUS status = ERROR;

    mute_state.reply_desc_id = RCS_STATUS_MUTE_UPDATE;
    mute_state.reply_info.volume_levels.audio_channels_count = 1;
    mute_state.reply_info.volume_levels.ch_volume_level[0].audio_channel_type = RCS_MASTER_AUDIO_CHANNEL;
    mute_state.reply_info.volume_levels.ch_volume_level[0].mute_state = mute_update;

    status = ConstructAndNotifyRCSReplyDesc(&mute_state);

    EPGE_DBG((" REMOTERCSACTION_NotifyMuteChange: return status = %d ",
        status));
    return status;
}

STATUS REMOTERCSACTION_NotifyVolumeChange(
    _in_ BYTE left_level, _in_ BYTE right_level)
{
    RCS_REPLY_DESC vol_levels;
    STATUS status = ERROR;

    vol_levels.reply_desc_id = RCS_STATUS_VOLUMEDB_UPDATE;
    vol_levels.reply_info.volume_levels.audio_channels_count = 1;
    vol_levels.reply_info.volume_levels.ch_volume_level[0].audio_channel_type = RCS_MASTER_AUDIO_CHANNEL;
    vol_levels.reply_info.volume_levels.ch_volume_level[0].dbvolume_level = left_level;

    status = ConstructAndNotifyRCSReplyDesc(&vol_levels);

    EPGE_DBG((" REMOTERCSACTION_NotifyVolumeChange: return status = %d ",
        status));
    return status;
}

static STATUS ProcessRCSActionrequests(_in_ UBYTE *payload)
{
    REMOTE_ACTION_PAYLOAD action_payload = {0};
    UBYTE *buf_data = NULL;
    UBYTE action_id = 0;
    STATUS status = ERROR;
    UBYTE desc_length = 0;

    buf_data = payload;
    GET_UBYTE_FROM_PAYLOAD(action_id, buf_data);
    GET_USHORT_FROM_BE_PAYLOAD(desc_length, buf_data);

    if (0 < desc_length)
    {
        action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;

        switch (action_id)
        {
            case RCS_COMMAND_SET_MUTE:
            {
                action_payload.action_type = REMOTE_ACTION_SET_AUDIO_STATUS;
                status = ParseSetMute(buf_data, &action_payload);
                cacheCurrentActionpayload(payload, desc_length, action_payload.handle);
            }
            break;

            case RCS_COMMAND_SET_VOLUMEDB:
            {
                action_payload.action_type = REMOTE_ACTION_SET_AUDIO_VOLUME;
                status = ParseSetVolumeLevelDesc(buf_data, &action_payload);
                cacheCurrentActionpayload(payload, desc_length, action_payload.handle);
            }
                break;

            default:
                EPGE_ERROR_DBG((" ProcessRCSActionrequests: Unsupported Action Type %d", action_id));
                break;
        }
    }
    else
    {
        EPGE_ERROR_DBG((" ProcessRCSActionrequests: desc. length undefined %d", desc_length));
    }

    APIUpnpFreePayloadBuffer(payload);
    if (OK == status)
    {
        /* Only Set volume & set Mute status action Id's need to notifed to EPG */
        status = NotifyJava_RemoteRCSAction(&action_payload);
    }
    else
    {
        REMOTERCSACTION_UpdateCommandStatus(
            action_payload.handle, status, RCS_ACTION_FAILED);

        EPGE_ERROR_DBG((" ProcessRCSActionrequests: RCS_ACTION_FAILED "));
    }

    EPGE_DBG((" ProcessRCSActionrequests status %d ", status));
    return status;
}

static STATUS NotifyJava_RemoteRCSAction(REMOTE_ACTION_PAYLOAD *payload)
{
    STATUS status = ERROR;

    /* VolumeSet and Mute are can be handled in engine itself, if the iTV is alive */
    if (ENGAPIStatesGetApplicationType() != A_ITV)
    {
        status = REMOTEACTION_NotifyRemoteAction(payload);
    }
    else
    {
        if (REMOTE_ACTION_SET_AUDIO_VOLUME == payload->action_type)
        {
            status = ENGAPIStorageSetAudioVolume(payload->data.value, TRUE);
        }
        else if (REMOTE_ACTION_SET_AUDIO_STATUS == payload->action_type)
        {
            status = ENGAPISystemSetMuteState(payload->data.enable, FALSE);
        }
    }

    EPGE_DBG(("NotifyJava_RemoteRCSAction: status %d", status));
    return status;
}

static void cacheCurrentActionpayload(
    _in_ UBYTE *payload, _in_ USHORT size, _in_ ULONG payload_handle)
{
    /* size added for 3 more bytes as descriptor length excludes
    * the action ID and desc length fields
     */
    size += (sizeof(UBYTE) + sizeof(USHORT));

    if (size > MAX_DESC_LENGTH)
    {
        size = MAX_DESC_LENGTH;
        EPGE_ERROR_DBG((" cacheCurrentActionpayload: <!WARNING> payload size exceeds buffers "
                                        " ::Caching truncated to size of bytes %d ", size));
    }

    f_current_action_payload_cache.actual_payload_length = size;
    f_current_action_payload_cache.is_valid = TRUE;
    f_current_action_payload_cache.payload_handle = payload_handle;
    memcpy(f_current_action_payload_cache.input_payload, payload, size);
    EPGE_DBG((" cacheCurrentActionpayload: generated Payload handle :%lu",
                        f_current_action_payload_cache.payload_handle));
}

static STATUS ConstructAndNotifyRCSReplyDesc(RCS_REPLY_DESC *action_response)
{
    UBYTE *buf_data = NULL;
    UBYTE *desc_length = NULL;
    STATUS status = ERROR;
    UBYTE reply_desc[MAX_RCS_REPLY_DESC_LENGTH] = {0};
    UBYTE reply_desc_len = 0;
    UBYTE buffer_len = 0;
    UBYTE loop =0;
    UBYTE audio_ch_count =0;

    buf_data = reply_desc;
    *buf_data++ = action_response->reply_desc_id;
    buffer_len += sizeof(UBYTE);

    EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: Reply/Update id %d ",
                action_response->reply_desc_id));

    desc_length = buf_data;
    buf_data += sizeof(USHORT);
    buffer_len += sizeof(USHORT);;

    switch (action_response->reply_desc_id)
    {
        case RCS_STATUS_SET_RESPONSE:
        {
            /* Desc format
             * ActionID - 1byte
             * desc_length - 2bytes
             * Actionstatus - 4bytes
             * Reserved - 12 bytes
             * request_desc - n bytes
             */

            APPEND_ULONG_TO_BE_PAYLOAD(
                buf_data, action_response->reply_info.action_response.action_status);
            reply_desc_len += sizeof(ULONG);

            EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: [Engine cache handle %u] "
                                "[EPG responsed handle %lu] ", f_current_action_payload_cache.payload_handle,
                                action_response->reply_info.action_response.payload_handle));

            if (f_current_action_payload_cache.payload_handle ==
                action_response->reply_info.action_response.payload_handle)
            {
                /* Reserved bytes added in desc for future use */
                reply_desc_len  += SET_RESPONSE_DESC_RESERVED1_BYTES;
                buf_data += SET_RESPONSE_DESC_RESERVED1_BYTES;

                /* Before memcpy need to check payload validity */
                if (f_current_action_payload_cache.is_valid)
                {
                    if ((buffer_len + f_current_action_payload_cache.actual_payload_length) > MAX_RCS_REPLY_DESC_LENGTH)
                    {
                        buffer_len = MAX_RCS_REPLY_DESC_LENGTH - reply_desc_len;

                        EPGE_ERROR_DBG((" ConstructAndNotifyRCSReplyDesc: <!WARNING> payload size exceeds buffers "
                                                        " ::attached desc truncated to size of bytes %d ", reply_desc_len));
                    }
                    else
                    {
                        buffer_len = f_current_action_payload_cache.actual_payload_length;
                    }

                    reply_desc_len += buffer_len;
                    memcpy(buf_data, f_current_action_payload_cache.input_payload, buffer_len);
                    EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: [request desc. attached] "));
                }

                f_current_action_payload_cache.is_valid = FALSE;
            }
        }
            break;

        case RCS_STATUS_MUTE_UPDATE:
        {
            /* Desc format - based on RCS APPLICATION INTERFACE doc
             * ActionID - 1byte
             * desc_length - 2bytes
             * mute_desc_length - 1byte
             * for (1 to N) {
             * mute - 1 byte
             * Channel - 1 byte
             * }
             */

            audio_ch_count = action_response->reply_info.volume_levels.audio_channels_count;
            if ((MAX_RCS_REPLY_DESC_LENGTH - buffer_len) > (audio_ch_count * MUTE_DESC_SINGLE_LOOP_LEN))
            {
                *buf_data++ = (audio_ch_count * MUTE_DESC_SINGLE_LOOP_LEN);
                reply_desc_len += sizeof(UBYTE);

                for (loop = 0; loop < audio_ch_count; loop++)
                {
                    *buf_data++ = action_response->reply_info.volume_levels.ch_volume_level[loop].mute_state;
                    *buf_data++ = action_response->reply_info.volume_levels.ch_volume_level[loop].audio_channel_type;
                    reply_desc_len += MUTE_DESC_SINGLE_LOOP_LEN;
                }
            }
            else
            {
                EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: Desc Length Exceeds "));
            }
        }
            break;

        case RCS_STATUS_VOLUMEDBRANGE_UPDATE:
        {
            /* Desc format - based on RCS APPLICATION INTERFACE doc
             * ActionID - 1byte
             * desc_length - 2bytes
             * volume_db_range_length - 1byte
             * for (1 to N) {
             * volume_min - 2 byte
             * volume_max - 2 byte
             * Channel - 1 byte
             * }
             */

            audio_ch_count = action_response->reply_info.volume_levels.audio_channels_count;
            if ((MAX_RCS_REPLY_DESC_LENGTH - buffer_len) > (audio_ch_count * VOLUMERANGE_DESC_SINGLE_LOOP_LEN))
            {
                *buf_data++ = (audio_ch_count * VOLUMERANGE_DESC_SINGLE_LOOP_LEN);
                reply_desc_len += sizeof(UBYTE);

                for (loop = 0; loop < audio_ch_count; loop++)
                {
                    APPEND_USHORT_TO_BE_PAYLOAD(
                        buf_data, action_response->reply_info.volume_levels.ch_volume_level[loop].volume_min);

                    APPEND_USHORT_TO_BE_PAYLOAD(
                        buf_data, action_response->reply_info.volume_levels.ch_volume_level[loop].volume_max);

                    *buf_data++ = action_response->reply_info.volume_levels.ch_volume_level[loop].audio_channel_type;
                    reply_desc_len += VOLUMERANGE_DESC_SINGLE_LOOP_LEN;
                }
            }
            else
            {
                EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: Desc Length Exceeds "));
            }
        }
            break;

        case RCS_STATUS_VOLUMEDB_UPDATE:
        {
            /* Desc format - based on RCS APPLICATION INTERFACE doc
             * ActionID - 1byte
             * desc_length - 2bytes
             * volume_desc_length - 1byte
             * for (1 to N) {
             * volume - 2 byte
             * Channel - 1 byte
             * }
             */

            audio_ch_count = action_response->reply_info.volume_levels.audio_channels_count;
            if ((MAX_RCS_REPLY_DESC_LENGTH - buffer_len) > (audio_ch_count * VOLUME_DESC_SINGLE_LOOP_LEN))
            {
                *buf_data++ = (audio_ch_count * VOLUME_DESC_SINGLE_LOOP_LEN);
                reply_desc_len += sizeof(UBYTE);

                for (loop = 0; loop < audio_ch_count; loop++)
                {
                    APPEND_USHORT_TO_BE_PAYLOAD(
                        buf_data, action_response->reply_info.volume_levels.ch_volume_level[loop].dbvolume_level);
                    *buf_data++ = action_response->reply_info.volume_levels.ch_volume_level[loop].audio_channel_type;
                    reply_desc_len += VOLUME_DESC_SINGLE_LOOP_LEN;
                }
            }
            else
            {
                EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: Desc Length Exceeds "));
            }
        }
            break;

        default:
            break;
    }

    APPEND_USHORT_TO_BE_PAYLOAD(desc_length, reply_desc_len);
    EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: Descriptor length %d ",
                reply_desc_len));

    status = API_UMR_RCS_UpdateStatus(reply_desc);
    EPGE_DBG((" ConstructAndNotifyRCSReplyDesc: API_UMR_RCS_UpdateStatus status %d ",
            status));

    return status;
}

static STATUS ParseSetMute(_in_ UBYTE *buf_data, _out_ REMOTE_ACTION_PAYLOAD *action_payload)
{
    STATUS status = ERROR;
    USHORT mute_info_loop_count = 0;
    UBYTE audio_channel_type = 0;
    UBYTE index_value = 0;
    UBYTE mute_desc_length = 0;
    UBYTE mute_level = 0;

    /* Desc format - based on RCS APPLICATION INTERFACE doc
     * ActionID - 1byte
     * desc_length - 2bytes
     * mute_desc_length - 1byte
     * for (1 to N) {
     * mute - 1 byte
     * Channel - 1 byte
     * }
     * private_data - 4 bytes
     */

    GET_UBYTE_FROM_PAYLOAD(mute_desc_length, buf_data);
    mute_info_loop_count = mute_desc_length/MUTE_DESC_SINGLE_LOOP_LEN;

    while(mute_info_loop_count && (MAX_AUDIO_CHANNELS_AVAILABLE > index_value))
    {
        /* Get Mute flag and audio channel */
        GET_UBYTE_FROM_PAYLOAD(mute_level, buf_data);
        GET_UBYTE_FROM_PAYLOAD(audio_channel_type, buf_data);
        EPGE_DBG((" ParseSetMute: mute_flag %d channel_type %d",
            mute_level, audio_channel_type));

        /*
          * As of now, Engine not supports to channel-specific mute settings,
          * So 0-MasterChannel mute flag taken into account
          */
        if (RCS_MASTER_AUDIO_CHANNEL == audio_channel_type)
        {
            /* RCS mute is mapped to the RemoteAction type as SET_AUDIO_STATUS,
             * so that the mute flag reversed to achieve the mute/unmute */
            action_payload->data.enable = !mute_level;
            status = OK;
            break;
        }
        else
        {
            EPGE_ERROR_DBG((" ParseSetMute : <!WARNING>Undefined audio channel type %d",
                audio_channel_type));
        }
        index_value++;
        mute_info_loop_count--;
    }

    /* get Private data attached in descriptor */
    GET_ULONG_FROM_BE_PAYLOAD(action_payload->handle, buf_data);
    EPGE_DBG((" ParseSetMute: handle %d", action_payload->handle));

    return status;
}

static STATUS ParseSetVolumeLevelDesc(_in_ UBYTE *buf_data, _out_ REMOTE_ACTION_PAYLOAD *action_payload)
{
    STATUS status = ERROR;
    USHORT volume_level = 0;
    SHORT desc_loop_count = 0;
    UBYTE audio_channel_type = 0;
    UBYTE index_value = 0;
    UBYTE vol_desc_length = 0;
    UBYTE vol_in_percentage = 0;

    /* Desc format - based on RCS APPLICATION INTERFACE doc
     * ActionID - 1byte
     * desc_length - 2bytes
     * vol_desc_length - 1byte
     * for (1 to N) {
     * volume - 2 bytes
     * Channel - 1 byte
     * }
     * private_data - 4 bytes
     */

    GET_UBYTE_FROM_PAYLOAD(vol_desc_length, buf_data);
    desc_loop_count = vol_desc_length/VOLUME_DESC_SINGLE_LOOP_LEN;

    while(desc_loop_count && (MAX_AUDIO_CHANNELS_AVAILABLE > index_value))
    {
        GET_USHORT_FROM_BE_PAYLOAD(volume_level, buf_data);
        GET_UBYTE_FROM_PAYLOAD(audio_channel_type, buf_data);

        EPGE_DBG((" ParseSetVolumeLevelDesc: volume_level %d channel_type %d",
            volume_level, audio_channel_type));

        /*
         * As of now, Engine not supports to channel-specific volume settings,
         * So 0-Master channel volume taken into account
         */
        if (RCS_MASTER_AUDIO_CHANNEL == audio_channel_type)
        {
            /* EPG understands the percentage level */
            STORAGE_GetVolumeInPercentage(volume_level, &vol_in_percentage);
            action_payload->data.value = vol_in_percentage;
            status = OK;
            break;
        }
        else
        {
            EPGE_ERROR_DBG((" ParseSetVolumeLevelDesc : <!WARNING>Undefined audio channel type %d",
                audio_channel_type));
        }
        index_value++;
        desc_loop_count--;
    }

    /* get Private data attached in descriptor */
    GET_ULONG_FROM_BE_PAYLOAD(action_payload->handle, buf_data);
    EPGE_DBG((" ParseSetVolumeLevelDesc: handle %d", action_payload->handle));

    return status;
}

static STATUS NotifyVolumeRange(void)
{
    RCS_REPLY_DESC vol_range;
    STATUS status = ERROR;
    BYTE min_level = 0;
    BYTE max_level = 0;
    BOOLEAN balance = 0;

    status = APIEnquireAudioLimits(&min_level, &max_level, &balance);
    vol_range.reply_desc_id = RCS_STATUS_VOLUMEDBRANGE_UPDATE;

    if (OK == status)
    {
        vol_range.reply_info.volume_levels.audio_channels_count = 1;
        vol_range.reply_info.volume_levels.ch_volume_level[0].volume_min =
            min_level;
        vol_range.reply_info.volume_levels.ch_volume_level[0].volume_max =
            max_level;
        vol_range.reply_info.volume_levels.ch_volume_level[0].audio_channel_type =
            RCS_MASTER_AUDIO_CHANNEL;
    }

    status = ConstructAndNotifyRCSReplyDesc(&vol_range);

    return status;
}

static void MapEPGFailuesToRCSErrors(_in_ ULONG failure_reason,
    _out_ USHORT *rcs_error_code)
{
    EPGE_DBG((" MapEPGFailuesToAVTErrors: EPG cmmand acceptance status: %d ",
        failure_reason));

    switch (failure_reason)
    {
        case FAILURE_NONE:
        {
            *rcs_error_code = RCS_STATUS_SUCCESS;
        }
            break;

        case ACTION_NOT_ALLOWED:
        {
            *rcs_error_code = RCS_ACTION_NOT_ALLOWED;
        }
            break;

        default:
        {
            *rcs_error_code = RCS_ACTION_FAILED;
        }
            break;
    }
}
#endif /* FEATURE_UPNP_MEDIARENDERER */

