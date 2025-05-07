/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  Audio Data Source  core interface
*  File Name           :  audio_data_source.c
*  Author              :  Anto Pradiph
*
*  Description         :  Core interface to handle audio devices which act as data source for clients
*                      :
*
******************************************************************************/
/******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   apradiph  $$Date:  March 20 2017 15:16:56  $
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/

/* Gerneral includes */
#include <stdio.h>
#include <sys/stat.h>
#include <pthread.h>
#include "ucos.h"
#include "ucos_ii.h"
#include "type.h"


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "api_voice_recog.h"

#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "apievent.h"
#include "coredbg.h"

#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicerecogtask.h"
#include "voicesourceevent.h"
#include "apirtc.h"
#include "rtc.h"
#include "voice_detector.h"
#include "audio_data_source_priv.h"
#include "audio_dev_interface.h"

static AUDIO_DATA_SOURCE_INFO f_audio_data_source[MAX_NUM_AUDIO_SOURCE] = {0};

#ifdef ENABLE_VOICE_RECOGNITION_TIMER_DBG
typedef struct _timer_event_dbg_
{
    ULONG   timer_id;
    ULONG   set_time;
    ULONG   cb_time;
    ULONG   event_received_time;
    ULONG   packet_count_initial;
    ULONG   packet_count_latest;
} TIMER_EVENT_DBG;

#define MAX_TIMER_DBG_SIZE     (100)

static TIMER_EVENT_DBG  f_timer_dbg[MAX_TIMER_DBG_SIZE];
static ULONG            f_num_timer_set = 0;

#define EVENT_TRACE_TIMER_SET_TIME(id, packet_count) \
    if (f_num_timer_set < MAX_TIMER_DBG_SIZE) \
    { \
        f_timer_dbg[f_num_timer_set].timer_id = id; \
        f_timer_dbg[f_num_timer_set].set_time = OSTimeGetInMilliSecs(); \
        f_timer_dbg[f_num_timer_set].packet_count_initial = packet_count; \
        f_num_timer_set ++; \
    }

#define EVENT_TRACE_TIMER_CB_TIME(id) \
{ \
    ULONG loop_index = 0; \
    for (; loop_index < MAX_TIMER_DBG_SIZE; loop_index ++) \
    { \
        if (id == f_timer_dbg[loop_index].timer_id) \
        { \
            f_timer_dbg[loop_index].cb_time = OSTimeGetInMilliSecs(); \
            break; \
        } \
    } \
}

#define EVENT_TRACE_TIMER_EVENT_RECEIVE_TIME(id, packet_count) \
{ \
    ULONG loop_index = 0; \
    for (; loop_index < MAX_TIMER_DBG_SIZE; loop_index ++) \
    { \
        if (id == f_timer_dbg[loop_index].timer_id) \
        { \
            f_timer_dbg[loop_index].event_received_time = OSTimeGetInMilliSecs(); \
            f_timer_dbg[loop_index].packet_count_latest = packet_count; \
            break; \
        } \
    } \
}

#define EVENT_TRACE_TIMER_DBG_PRINT \
{ \
    USHORT loop_index = 0; \
    for (; loop_index < f_num_timer_set; loop_index ++) \
    { \
        ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, \
            "idx[%u] id[%lu] packet_count[%lu %lu] set[%lu] cb[%lu] received[%lu] time[%lu %lu]", \
            loop_index, f_timer_dbg[loop_index].timer_id, \
            f_timer_dbg[loop_index].packet_count_initial, \
            f_timer_dbg[loop_index].packet_count_latest, \
            f_timer_dbg[loop_index].set_time, \
            f_timer_dbg[loop_index].cb_time, \
            f_timer_dbg[loop_index].event_received_time, \
            f_timer_dbg[loop_index].cb_time - f_timer_dbg[loop_index].set_time, \
            f_timer_dbg[loop_index].event_received_time - f_timer_dbg[loop_index].cb_time)); \
    } \
    memset(&f_timer_dbg[0], 0x00, sizeof(f_timer_dbg)); \
    f_num_timer_set = 0; \
}
#else /* ! ENABLE_VOICE_RECOGNITION_TIMER_DBG */
#define EVENT_TRACE_TIMER_SET_TIME(id, packet_count)
#define EVENT_TRACE_TIMER_CB_TIME(id)
#define EVENT_TRACE_TIMER_EVENT_RECEIVE_TIME(id, packet_count)
#define EVENT_TRACE_TIMER_DBG_PRINT
#endif /* ENABLE_VOICE_RECOGNITION_TIMER_DBG */

#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
struct tm f_audio_received_time;

typedef enum _AudioFileType_
{
    AUDIO_FILE_TYPE_SOURCE_DATA,
    AUDIO_FILE_TYPE_VAD_DATA,
    AUDIO_FILE_TYPE_STREAMED_DATA,
    AUDIO_FILE_TYPE_MAX
} AUDIO_FILE_TYPE;

#define AUDIO_FILE_NAME_MAX_LENGTH  (60)

#define CREATE_AUDIO_PATH_IF_NOT_EXIST \
{\
    struct stat st; \
    if (stat("vr_audio_data", &st) != 0) \
    { \
        int ret = mkdir("vr_audio_data", "w+"); \
    } \
}

#define GET_AUDIO_FILE_NAME(file_name, type) \
            snprintf(file_name, AUDIO_FILE_NAME_MAX_LENGTH, \
                     "vr_audio_data/aud_%s_%04d%02d%02d_%02d%02d%02d.adpcm", \
                     ((AUDIO_FILE_TYPE_SOURCE_DATA == type) ? "mike" : \
                        (AUDIO_FILE_TYPE_VAD_DATA == type) ? "vad" : "stream"), \
                     f_audio_received_time.tm_year + 1900, \
                     f_audio_received_time.tm_mon + 1, \
                     f_audio_received_time.tm_mday, \
                     f_audio_received_time.tm_hour, \
                     f_audio_received_time.tm_min, \
                     f_audio_received_time.tm_sec);

static void WriteToAudioFile(AUDIO_FILE_TYPE    file_type,
                             UBYTE              *buffer,
                             ULONG              num_bytes_read,
                             BOOLEAN            close_file);
#endif /* ENABLE_VOICE_RECOGNITION_TIMER_DBG */
static void GenerateClientHandle(AUDIO_DATA_SOURCE_HANDLE *handle);
static STATUS HandleDeviceState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void * payload);
static STATUS CheckAudioDataLoss(AUDIO_DATA_SOURCE_INFO *data_src, AUDIO_DATA_SOURCE_TIMER *data);
static STATUS AudioDataSourceSetTimer(ULONG time_in_ms, AUDIO_DATA_SOURCE_TIMER *data);
static void AudioDataSourceTimerCb(ULONG timer_id, TAG param);
static STATUS GetAudioDataSourceIndxByDevType(AUDIO_DEVICE_TYPE device_type, USHORT *index);
static void AudioDataBufferUpdateState(AUDIO_DATA_BUFFER *buff,AUDIO_DATA_SOURCE_STATE state);
static void HandleVADEvents(CLIENT_INFO *client_info, VAD_DETECTED_SPEECH result);

/******************************************************************************
 * Function: GetClientInfoFromHandle
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to get client information from the handle
 *
 * \param[in]  handle       -  client Handle
 * \param[out] clientInfo   -  pointer to client info pointer
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS GetClientInfoFromHandle(AUDIO_DATA_SOURCE_HANDLE handle, CLIENT_INFO **client_info)
{
    USHORT client_index = 0;
    USHORT ds_index = 0;
    STATUS ret_status = NOT_OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetClientInfoFromHandle","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetClientInfoFromHandle","handle[%d]",handle));
    /* To Do : client info to be protected */

    if((client_info != NULL) && (handle != CLIENT_HANDLE_INVALID))
    {
        *client_info = NULL;
        for(ds_index = 0; ds_index < MAX_NUM_AUDIO_SOURCE; ds_index++)
        {
            for(client_index = 0; client_index < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; client_index++)
            {
                if(f_audio_data_source[ds_index].client_info[client_index].handle == handle)
                {
                    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetClientInfoFromHandle","ds_index[%d] client_index[%d]", ds_index, client_index));
                    *client_info = &(f_audio_data_source[ds_index].client_info[client_index]);
                    ret_status = OK;
                    break;
                }
            }
            if(*client_info != NULL)
            {
                break;
            }
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetClientInfoFromHandle","Status %d", ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetClientInfoFromHandle","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: CopyAudioDataToClientBuffer
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to copy the audio data packets coming device to the client buffer
 *
 * \param[in]  buff         -  pointer to the audio buffer
 * \param[in]  audio_data   -  Input audio data
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS CopyAudioDataToClientBuffer(AUDIO_DATA_BUFFER *buff, AUDIO_DATA *audio_data)
{
    STATUS status = NOT_OK;
    UBYTE  error = 0;
    USHORT copy_len = 0;
    USHORT wrap_data_len = 0;
    UBYTE  *mem_ptr = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CopyAudioDataToClientBuffer","ENTRY!!!"));

    if((audio_data != NULL) && (buff != NULL))
    {
        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CopyAudioDataToClientBuffer",
            "tag[%X] length[%d] read_offset[%d] write_offset[%d] data_source_state[%d]",
            audio_data->memptr, audio_data->length, buff->read_offset,
            buff->write_offset, buff->data_source_state));

        mem_ptr = audio_data->memptr;

        OSSemPend(buff->buffer_sync_sem, 0, &error);

        if ((buff->write_offset != buff->read_offset) || (AUDIO_DATA_SOURCE_STATE_INVALID == buff->data_source_state))
        {
            /* Below if condition order should not change otherwise logical misbehaviour might happen */
            if (((buff->write_offset + audio_data->length) < buff->read_offset))
            {
                copy_len = audio_data->length;
                wrap_data_len = 0;
            }
            else if (buff->write_offset < buff->read_offset)
            {
                copy_len = buff->read_offset - buff->write_offset;
                wrap_data_len = 0;
                ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CopyAudioDataToClientBuffer","Voice Data Buffer going to full!!!"));
            }
            else if ((buff->write_offset + audio_data->length) < AUDIO_DATA_BUFFER_MAX)
            {
                copy_len = audio_data->length;
                wrap_data_len = 0;
            }
            else
            {
                copy_len = AUDIO_DATA_BUFFER_MAX - (buff->write_offset);
                wrap_data_len = (audio_data->length - copy_len);

                if (wrap_data_len > buff->read_offset)
                {
                    ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CopyAudioDataToClientBuffer","Voice Data Buffer going to full!!!"));
                    wrap_data_len = buff->read_offset;
                }
            }

            memcpy ((void *)&buff->data[buff->write_offset], (void *)mem_ptr, copy_len);

            if (wrap_data_len > 0)
            {
                memcpy ((void *)&buff->data[0], (void *)(mem_ptr + copy_len), wrap_data_len);
            }

            buff->write_offset += (copy_len + wrap_data_len);
            buff->write_offset = (buff->write_offset % AUDIO_DATA_BUFFER_MAX);

            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CopyAudioDataToClientBuffer","read_offset[%d] write_offset[%d] data_source_state[%d]",
                                            buff->read_offset, buff->write_offset, buff->data_source_state));
        }
        else
        {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CopyAudioDataToClientBuffer","Voice Data Buffer full!!!"));
        }
        (void)OSSemPost(buff->buffer_sync_sem);
        status = OK;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CopyAudioDataToClientBuffer","EXIT!!!"));
    return(status);
}


/******************************************************************************
 * Function: HandleVADEvents
 ******************************************************************************/
 /*!
 *
 * \brief           Handle the events provided by VAD interface
 *
 * \param[in]       result               -  speech result from VAD interface
 * \param[in/out]   client_info          -  client info pointer
 *
 * \return          None
 ******************************************************************************/
static void HandleVADEvents(CLIENT_INFO * client_info, VAD_DETECTED_SPEECH result)
{
    STATUS status = NOT_OK;
    AUDIO_DATA_BUFFER  *buff = client_info->buffer;
    UBYTE error = 0;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleVADEvents","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents",
        "Silence buffer tracking Packet count :%d Confirm tracking Packet count: %d",
            client_info->vad_info.vad_start_pckt_cnt,
            client_info->vad_info.vad_cnfrm_pckt_cnt));

    OSSemPend(client_info->client_info_sem, 0, &error);

    switch(client_info->vad_info.vad_state)
    {
        case VAD_STATE_VALID:
        {
            if(client_info->vad_info.vad_start_pckt_cnt++ > VAD_SPEECH_START_PKT_CNT)
            {
                OSSemPend(buff->buffer_sync_sem, 0, &error);
                buff->read_offset =  buff->read_offset + VAD_DATA_LEN;
                buff->read_offset =  buff->read_offset % AUDIO_DATA_BUFFER_MAX;
                (void)OSSemPost(buff->buffer_sync_sem);
                ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents","Moving the silence buffer window, read_offset %d, write_offset %d, vad_start_pckt_cnt %d",
                        buff->read_offset,buff->write_offset,client_info->vad_info.vad_start_pckt_cnt));
            }
            if(result == VAD_BEGIN_OF_SPEECH)
            {
                ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents","STATE_CHANGE: VAD_STATE_VALID->VAD_STATE_STARTED: BOS detected, read_offset %d, write_offset %d, vad_start_pckt_cnt %d",
                        buff->read_offset,buff->write_offset,client_info->vad_info.vad_start_pckt_cnt));
                client_info->vad_info.vad_state = VAD_STATE_STARTED;
                status = client_info->callback(AUDIO_DATA_SOURCE_EV_SPEECH_DETECTED,client_info->client_id, NULL);
            }
        }
            break;

        case VAD_STATE_STARTED:
        {
            if(result == VAD_CONFIRM_OF_SPEECH)
            {
                ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents","STATE_CHANGE: VAD_STATE_STARTED->VAD_STATE_CONFIRMED: COS detected, read_offset %d, write_offset %d, vad_start_pckt_cnt %d",
                        buff->read_offset,buff->write_offset,client_info->vad_info.vad_start_pckt_cnt));

                client_info->vad_info.vad_state = VAD_STATE_CONFIRMED;
                status = client_info->callback(AUDIO_DATA_SOURCE_EV_SPEECH_CONFIRMED, client_info->client_id, NULL);
                status = client_info->callback(AUDIO_DATA_SOURCE_EV_RESUME_STREAMING, client_info->client_id, NULL);
            }
            else
            {
#ifdef SIMULATE_SPEECH_CONFIRM
                if(client_info->vad_info.vad_cnfrm_pckt_cnt++ > VAD_SPEECH_CONFIRM_PKT_CNT)
                {
                    client_info->vad_info.vad_state = VAD_STATE_CONFIRMED;
                    status = client_info->callback( AUDIO_DATA_SOURCE_EV_SPEECH_CONFIRMED,client_info->client_id, NULL);
                    status = client_info->callback( AUDIO_DATA_SOURCE_EV_RESUME_STREAMING,client_info->client_id, NULL);
                    ADS_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "HandleVADEvents","SPEECH STATE : VAD_STATE_STARTED -> VAD_STATE_CONFIRMED-(SIMULATED)"));
                    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents","Enough Data vailable to stream, Notified AUDIO_DATA_SOURCE_EV_RESUME_STREAMING to client"));
                    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents","Resume Streaming from offset :%d ",buff->read_offset));
                }
#endif /* SIMULATE_SPEECH_CONFIRM */
            }
        }
            break;
        case VAD_STATE_CONFIRMED:
        {
            if(result == VAD_END_OF_SPEECH)
            {
                ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleVADEvents","STATE_CHANGE: VAD_STATE_CONFIRMED->VAD_END_OF_SPEECH: EOS detected, read_offset %d, write_offset %d, vad_start_pckt_cnt %d",
                        buff->read_offset,buff->write_offset,client_info->vad_info.vad_start_pckt_cnt));
                client_info->vad_info.vad_state = VAD_STATE_ENDED;
                status = client_info->callback(AUDIO_DATA_SOURCE_EV_SPEECH_ENDED,client_info->client_id, NULL);
            }
        }
            break;
        default:
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleVADEvents","speech state not handled ....!!"));
            break;
    }
    (void)OSSemPost(client_info->client_info_sem);

    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleVADEvents","EXIT!!!"));
}

/******************************************************************************
 * Function: processDataForVoiceDetection
 ******************************************************************************/
 /*!
 *
 * \brief          Process the incoming audio data, invoke with VAD module to identify speech
 *
 * \param[in]      parsing_loop_count -  No of times the data to be paassed to VAD
 * \param[in/out]  client_info        -  pointer to client info
 *
 * \return         OK - On Success
 *                 NOT_OK - On Failure
 *                 ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS ProcessDataForVoiceDetection(CLIENT_INFO * client_info, ULONG parsing_loop_count)
{
    STATUS ret_status = NOT_OK;
    USHORT index = 0;
    UBYTE  *data = NULL;
    ULONG  targetted_offset = 0 ;
    ULONG  partialLentgh=0;
    UBYTE  wrapdataptr[VAD_DATA_LEN] = {0};
    UBYTE * tmp_ptr = &wrapdataptr[0];
    VAD_PROCESS_DATA_PARAM vad_params = {NULL,0,VAD_INVALID};
    AUDIO_DATA_BUFFER  *buff = client_info->buffer;
    UBYTE error = 0;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessDataForVoiceDetection","ENTRY!!!"));

    for(index=0; index < parsing_loop_count; index++)
    {
        OSSemPend(client_info->client_info_sem, 0, &error);
        OSSemPend(buff->buffer_sync_sem, 0, &error);
        targetted_offset = client_info->vad_info.vad_offset + VAD_DATA_LEN;
        if (targetted_offset > AUDIO_DATA_BUFFER_MAX)
        {
            partialLentgh = AUDIO_DATA_BUFFER_MAX-client_info->vad_info.vad_offset-1;
            memcpy(tmp_ptr,&buff->data[client_info->vad_info.vad_offset],partialLentgh);
            data = tmp_ptr;
            tmp_ptr += partialLentgh;
            client_info->vad_info.vad_offset = 0;
            partialLentgh = VAD_DATA_LEN - partialLentgh;
            memcpy(tmp_ptr,&buff->data[client_info->vad_info.vad_offset],partialLentgh);

            client_info->vad_info.vad_offset = client_info->vad_info.vad_offset + partialLentgh;
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDataForVoiceDetection","FATAL: Wrap around occured"));
        }
        else
        {
            data = &buff->data[client_info->vad_info.vad_offset];
            client_info->vad_info.vad_offset = (client_info->vad_info.vad_offset + VAD_DATA_LEN) % AUDIO_DATA_BUFFER_MAX;
        }
        (void)OSSemPost(buff->buffer_sync_sem);
        (void)OSSemPost(client_info->client_info_sem);

        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDataForVoiceDetection","buff->speech_info.rd_offset %d",client_info->vad_info.vad_offset));
        vad_params.buffer       = data;
        vad_params.buffer_size  = VAD_DATA_LEN;
        ret_status = VAD_ProcessData(client_info->vad_info.vad_handle, &vad_params);

#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
        if (vad_params.detected_speech != VAD_CONFIRM_OF_SPEECH)
        {
            WriteToAudioFile(AUDIO_FILE_TYPE_VAD_DATA, vad_params.buffer, vad_params.buffer_size, FALSE);
        }
        else
        {
            ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDataForVoiceDetection","Closing Opus file as COS detected"));
            WriteToAudioFile(AUDIO_FILE_TYPE_VAD_DATA, NULL, 0, TRUE);
        }
#endif /* ENABLE_VOICE_RECOGNITION_TIMER_DBG */

        if(vad_params.detected_speech != VAD_INVALID)
        {
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDataForVoiceDetection","\n OPUS_VAD : result %d \n",vad_params.detected_speech));
        }
        HandleVADEvents(client_info,vad_params.detected_speech);
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDataForVoiceDetection","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessDataForVoiceDetection","EXIT!!!"));
    return ret_status;
}


/******************************************************************************
 * Function: HandleSpeech
 ******************************************************************************/
 /*!
 *
 * \brief          Identifies the speech in the audio data
 *
 * \param[in]      audio_data   -  pointer to i/p data
 * \param[in/out]  client_info  -  pointer to the client info
 *
 * \return         OK - On Success
 *                 NOT_OK - On Failure
 *                 ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleSpeech(CLIENT_INFO *client_info, AUDIO_DATA * audio_data)
{
    STATUS ret_status = NOT_OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleSpeech","ENTRY!!!"));

    client_info->vad_info.vad_streaming_cnt += audio_data->length;
    if(client_info->vad_info.vad_streaming_cnt >= VAD_DATA_LEN)
    {
        ADS_DBG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE, "HandleSpeech","in_bytes %d - enough byte to pass to VAD ",client_info->vad_info.vad_streaming_cnt));
        ret_status = ProcessDataForVoiceDetection(client_info,
                        client_info->vad_info.vad_streaming_cnt / VAD_DATA_LEN);
        client_info->vad_info.vad_streaming_cnt %= VAD_DATA_LEN;
        ADS_DBG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE, "HandleSpeech","remaining bytes %d  ",client_info->vad_info.vad_streaming_cnt));
    }
    else
    {
        ADS_DBG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE, "HandleSpeech","in_bytes %d - less than required to pass to VAD",client_info->vad_info.vad_streaming_cnt));
        ret_status = OK;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleSpeech","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleSpeech","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: HandleAudioData
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle audio data coming from the device
 *
 * \param[in]  data_src     -  audio data source
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleAudioData(AUDIO_DATA_SOURCE_INFO *data_src, AUDIO_DATA *audio_data)
{
    UBYTE error = 0;
    STATUS status = NOT_OK;
    USHORT index = 0;
    AUDIO_DATA_BUFFER * buff = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleAudioData","ENTRY!!!"));

    if((data_src != NULL) && (audio_data != NULL))
    {
        if(MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE == MAX_NUM_BUFFERS_PER_AUDIO_DATA_SOURCE)
        {
            for(index=0; index < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; index++)
            {
                OSSemPend(data_src->client_info[index].client_info_sem, 0, &error);
                if((data_src->client_info[index].accept_data == TRUE) &&
                   (data_src->client_info[index].handle != CLIENT_HANDLE_INVALID))
                {
                    buff   = data_src->client_info[index].buffer;
                    (void)OSSemPost(data_src->client_info[index].client_info_sem);
                    if(buff != NULL)
                    {
                        status = CopyAudioDataToClientBuffer(buff, audio_data);

                        OSSemPend(data_src->client_info[index].client_info_sem, 0, &error);
                        if( (status == OK) &&
                            (buff->data_source_state == AUDIO_DATA_SOURCE_STATE_EMPTY) &&
                            (data_src->client_info[index].vad_info.vad_state  >= VAD_STATE_CONFIRMED))
                        {
                            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleAudioData","1.Notifying AUDIO_DATA_SOURCE_EV_RESUME_STREAMING"));
                            status = data_src->client_info[index].callback(AUDIO_DATA_SOURCE_EV_RESUME_STREAMING,data_src->client_info[index].client_id, NULL);
                        }
                        (void)OSSemPost(data_src->client_info[index].client_info_sem);

                        OSSemPend(buff->buffer_sync_sem, 0, &error);
                        buff->data_source_state = AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE;
                        (void)OSSemPost(buff->buffer_sync_sem);

                        if(status == OK)
                        {
                            OSSemPend(data_src->client_info[index].client_info_sem, 0, &error);
                            if((data_src->client_info[index].vad_info.vad_state <  VAD_STATE_CONFIRMED) &&
                               (data_src->client_info[index].vad_info.vad_state != VAD_STATE_INVALID))
                            {
                                (void)OSSemPost(data_src->client_info[index].client_info_sem);
                                status = HandleSpeech(&data_src->client_info[index], audio_data);
                                if (status != OK)
                                {
                                    ADS_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleAudioData",
                                        "Identify speech in audio data FAILED!!!"));
                                }
                            }
                            else
                            {
                                (void)OSSemPost(data_src->client_info[index].client_info_sem);
                            }
                        }
                    }
                }
                else
                {
                    (void)OSSemPost(data_src->client_info[index].client_info_sem);
                    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleAudioData","Client %d is not accepting data",data_src->client_info[index].client_id));
                    status = OK;
                }
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleAudioData","Status %d",status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleAudioData","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name : AudioDataBufferRequest
 *  Description   : Read data from voice buffer
 *  Parameters    : *voice_data : Pointer to buffer where voice buffer copying
 *                  *voice_data_length : length of buffer
 *                  *state :
 *  Returns       : OK : voice data copied successfully
 *                  NOT_OK : failed to copy data
 ******************************************************************************/
STATUS AudioDataBufferRequest(CLIENT_INFO *client_info,UBYTE *voice_data, USHORT *voice_data_length, AUDIO_DATA_SOURCE_STATE *state)
{
   UBYTE error = 0;
   STATUS status = NOT_OK;
   USHORT copy_len = 0;
   USHORT wrap_data_len = 0;
   AUDIO_DATA_BUFFER *buff = NULL;
   BOOLEAN accept_data = FALSE;

   ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataBufferRequest","ENTRY!!!"));

   if((client_info != NULL) && (voice_data != NULL))
   {
        OSSemPend(client_info->client_info_sem, 0, &error);
        accept_data = client_info->accept_data ;
        (void)OSSemPost(client_info->client_info_sem);

        buff = client_info->buffer;

        if (buff != NULL)
        {
            OSSemPend(buff->buffer_sync_sem, 0, &error);
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataBufferRequest ","read_offset[%d] write_offset[%d] state[%d]",buff->read_offset, buff->write_offset,
                                       buff->data_source_state  ));

            if ((buff->read_offset != buff->write_offset) ||
                ((AUDIO_DATA_SOURCE_STATE_EMPTY != buff->data_source_state) &&
                 (FALSE != accept_data) && (buff->read_offset == buff->write_offset)))
            {
                copy_len = 0;
                wrap_data_len = 0;
                /* Below if condition order should not change otherwise logical misbehaviour might happen */
                if ((buff->read_offset + *voice_data_length) < buff->write_offset)
                {
                    copy_len = *voice_data_length;
                }
                else if (buff->read_offset < buff->write_offset)
                {
                   if (FALSE == accept_data)
                   {
                        copy_len = buff->write_offset - buff->read_offset;
                        if(AUDIO_DATA_SOURCE_STATE_EMPTY == buff->data_source_state)
                        {
                            AudioDataBufferUpdateState(buff,AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE);
                        }
                        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataBufferRequest","Remaing data buffer copying [%d/%d]",copy_len,*voice_data_length));
                   }
                   else
                   {
                       AudioDataBufferUpdateState(buff,AUDIO_DATA_SOURCE_STATE_EMPTY);
                   }
                }
                else if ((buff->read_offset + *voice_data_length ) < (AUDIO_DATA_BUFFER_MAX))
                {
                    copy_len = *voice_data_length;
                }
                else
                {
                    copy_len = AUDIO_DATA_BUFFER_MAX - (buff->read_offset);
                    wrap_data_len = (*voice_data_length - copy_len);

                     if (wrap_data_len >= buff->write_offset)
                     {
                         if (FALSE == accept_data)
                         {
                            wrap_data_len = buff->write_offset;
                            if(AUDIO_DATA_SOURCE_STATE_EMPTY == buff->data_source_state)
                            {
                                AudioDataBufferUpdateState(buff,AUDIO_DATA_SOURCE_STATE_DATA_AVAILABLE);
                            }
                            ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataBufferRequest","Voice Data Buffer empty!!!"));
                         }
                         else
                         {
                            copy_len=0;
                            wrap_data_len=0;
                            AudioDataBufferUpdateState(buff,AUDIO_DATA_SOURCE_STATE_EMPTY);
                         }
                     }
                }

                if (copy_len > 0)
                {
                    memcpy((void *)voice_data,
                           (void *)&(buff->data[buff->read_offset]),
                           copy_len);

                    if (wrap_data_len > 0)
                    {
                        memcpy((void *)(voice_data + copy_len),
                               (void *)&(buff->data[0]),
                               wrap_data_len);
                    }
                    buff->read_offset += (copy_len + wrap_data_len);
                    buff->read_offset = (buff->read_offset % AUDIO_DATA_BUFFER_MAX);

#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
                    WriteToAudioFile(AUDIO_FILE_TYPE_STREAMED_DATA, voice_data, (copy_len + wrap_data_len), FALSE);
#endif /* ENABLE_VOICE_RECOGNITION_TIMER_DBG */
                }
                *voice_data_length = copy_len + wrap_data_len;
            }
            else
            {
                if(buff->read_offset == buff->write_offset)
                {
                    *voice_data_length = 0;
                    if (FALSE == accept_data)
                    {
                        AudioDataBufferUpdateState(buff,AUDIO_DATA_SOURCE_STATE_COMPLETED);
                    }
                    else
                    {
                        AudioDataBufferUpdateState(buff,AUDIO_DATA_SOURCE_STATE_EMPTY);
                    }
                }
                ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataBufferRequest","Voice Data Buffer not available!!!"));
            }

            *state = buff->data_source_state;
            status = OK;

            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataBufferRequest ",
                "state[%d] read_offset[%d] write_offset[%d] state[%d]",*state,
                buff->read_offset, buff->write_offset, buff->data_source_state));

            (void)OSSemPost(buff->buffer_sync_sem);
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
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataBufferRequest","EXIT!!!"));
    return (status);
}

/*******************************************************************************
 *  Function Name : AudioDataBufferUpdateState
 *  Description   : Update state in voice data buffer
 *  Parameters    : *buff : pointer to buffer data
 *  Parameters    : state : state to be updated
 *  Returns       : NONE
 ******************************************************************************/
static void AudioDataBufferUpdateState(AUDIO_DATA_BUFFER *buff,AUDIO_DATA_SOURCE_STATE state)
{
    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataBufferUpdateState","ENTRY!!!"));

    buff->data_source_state = state;

    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataBufferUpdateState","State[%d]", state));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataBufferUpdateState","EXIT!!!"));
}

/*******************************************************************************
 *  Function Name : AudioDataSourceUpdateDeviceState
 *  Description   : Update device state in audio data source info
 *  Parameters    : *data_src : pointer to audio data source
 *  Parameters    : state : state to be updated
 *  Returns       : NONE
 ******************************************************************************/
static void AudioDataSourceUpdateDeviceState(AUDIO_DATA_SOURCE_INFO *data_src, AUDIO_DEVICE_STATE state)
{
    AUDIO_DEVICE_STATE old_state = data_src->device_state;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceUpdateDeviceState","ENTRY!!!"));

    data_src->device_state = state;

    /* Used only for debug purpose */
    old_state = old_state;

    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceUpdateDeviceState","State changed from [%d] to [%d]", old_state, state));

    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceUpdateDeviceState","EXIT!!!"));
}

/******************************************************************************
 * Function: NotifyClients
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to events and related information to clients
 *
 * \param[in]  data_src     -  audio data source
 * \param[in]  event        -  event notified
 * \param[in]  info         -  additional information

 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS NotifyClients(AUDIO_DATA_SOURCE_INFO *data_src, ULONG event, void * info)
{
    STATUS ret_status = NOT_OK;
    USHORT ind = 0;
    CLIENT_INFO * client_info = NULL;
    BOOLEAN notify_Cb = FALSE;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NotifyClients","ENTRY!!!"));

    for(ind=0; ind < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; ind++)
    {
        notify_Cb = FALSE;
        client_info = &(data_src->client_info[ind]);
        if ((NULL != client_info) && (client_info->handle != CLIENT_HANDLE_INVALID) && (client_info->callback != NULL))
        {
            switch (event)
            {
                case AUDIO_DATA_SOURCE_EV_AUDIO_STARTED:
                {
                    /* Notify start when first packet received */
                    if (0 == client_info->client_pkt_cnt)
                    {
                        notify_Cb = TRUE;
                    }
                    client_info->client_pkt_cnt++;
                    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NotifyClients","client_pkt_cnt[%d] notify_Cb[%d]", client_info->client_pkt_cnt,notify_Cb));
                }
                    break;

                default:
                {
                    notify_Cb= TRUE;
                }
                    break;
            }

            if (TRUE == notify_Cb)
            {
                ADS_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NotifyClients","client_id[ %d] event [%d]",data_src->client_info[ind].client_id,event));
                ret_status = client_info->callback(event, client_info->client_id, info);
            }
        }
    }

    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NotifyClients","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "NotifyClients","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
* Function: GetClientAvailability
******************************************************************************/
/*!
*
* \brief      This API is to find atleast one client attached to data source
*
* \param[in]  data_src     -  audio data source
*
* \return     OK - On Success
*             NOT_OK - On Failure
*             ILLEGAL_PARAMETER - Illegal parameter
******************************************************************************/
static BOOLEAN GetClientAvailability(AUDIO_DATA_SOURCE_INFO *data_src)
{
   USHORT client_index =0;
   BOOLEAN available = FALSE;

   ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetClientAvailability","ENTRY!!!"));

   if (data_src != NULL)
   {
       for(client_index=0; client_index < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; client_index++)
       {
           if(data_src->client_info[client_index].handle != CLIENT_HANDLE_INVALID)
           {
                ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetClientAvailability","Client Available"));
                available = TRUE;
                break;
           }
       }
   }
   ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetClientAvailability","available %d",available));
   ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetClientAvailability","EXIT!!!"));
   return available;
}


/******************************************************************************
 * Function: AudioDataSourceInit
 ******************************************************************************/
/*!
 *
 * \brief      This API is to initialize the audio data source module
 *
 *
 * \param[in]  None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 ******************************************************************************/
STATUS AudioDataSourceInit(void)
{
    STATUS ret_status = NOT_OK;
    USHORT index = 0;
    USHORT client_index = 0;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceInit","ENTRY!!!"));

    /* TODO: Device type shall be set with new interface in future */
    f_audio_data_source[0].device_info.dev_type = AUDIO_DEVICE_TYPE_RF4CE;

    for(index=0; index < MAX_NUM_AUDIO_SOURCE; index++)
    {
        for(client_index=0; client_index < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; client_index++)
        {
            f_audio_data_source[index].client_info[client_index].client_id = CLIENT_ID_INVALID;
            f_audio_data_source[index].client_info[client_index].handle  = CLIENT_HANDLE_INVALID;
            f_audio_data_source[index].client_info[client_index].buffer = NULL;
            f_audio_data_source[index].client_info[client_index].accept_data = FALSE;
            f_audio_data_source[index].client_info[client_index].client_pkt_cnt = 0;
            f_audio_data_source[index].client_info[client_index].client_info_sem = OSSemCreate(1);

            f_audio_data_source[index].client_info[client_index].vad_info.vad_offset = 0;
            f_audio_data_source[index].client_info[client_index].vad_info.vad_start_pckt_cnt = 0;
            f_audio_data_source[index].client_info[client_index].vad_info.vad_cnfrm_pckt_cnt = 0;
            f_audio_data_source[index].client_info[client_index].vad_info.vad_streaming_cnt = 0;
            f_audio_data_source[index].client_info[client_index].vad_info.vad_state = VAD_STATE_INVALID;
        }
        f_audio_data_source[index].buffer[0].read_offset = 0;
        f_audio_data_source[index].buffer[0].write_offset = 0;
        f_audio_data_source[index].buffer[0].data_source_state = AUDIO_DATA_SOURCE_STATE_INVALID;
        f_audio_data_source[index].buffer[0].buffer_sync_sem = OSSemCreate(1);
        f_audio_data_source[index].packet_count = 0;
        f_audio_data_source[index].timer_id = INVALID_TIMER_ID;
    }

    ret_status = VAD_Init();

    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceInit","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceInit","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDataSourceAttachClient
 ******************************************************************************/
/*!
 *
 * \brief      This API is to attach a client to the audio data source
 *
 *
 * \param[in]  device_type -  Type of the audio device
 * \param[in]  client_id   -  id of the client requesting to get attached to the audio data source
 * \param[in]  CallBack    -  Callback registered by client to the audio data source to notify events
 * \param[out] handle      -  Handle provided by the audio data source to the client
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceAttachClient(AUDIO_DEVICE_TYPE        device_type,
                                   ULONG                    client_id,
                                   AUDIO_DATA_SOURCE_CB     callback,
                                   AUDIO_DATA_SOURCE_HANDLE *handle)
{
    STATUS ret_status = NOT_OK;
    USHORT ind = 0;
    USHORT source_indx = 0;
    CLIENT_INFO *client_info = NULL;
    VAD_REQUEST_INFO vad_req_info = {VAD_PROCESSOR_TYPE_OPUSVAD_ADPCM};
    UBYTE error = 0;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceAttachClient","ENTRY!!!"));
    if ((callback != NULL) && (handle != NULL) && (device_type < AUDIO_DEVICE_TYPE_MAX))
    {
        ret_status = GetAudioDataSourceIndxByDevType(device_type, &source_indx);
        if (ret_status == OK)
        {
            for (ind = 0; ind < MAX_NUM_CLIENTS_PER_AUDIO_DATA_SOURCE; ind++)
            {
                ret_status = NOT_OK;
                if (f_audio_data_source[source_indx].client_info[ind].handle == CLIENT_HANDLE_INVALID)
                {
                    client_info = &f_audio_data_source[source_indx].client_info[ind];
                    ret_status = VAD_CreateSession(vad_req_info,&(client_info->vad_info.vad_handle));
                    if (ret_status == OK)
                    {
                        OSSemPend(client_info->client_info_sem, 0, &error);
                        client_info->client_id               = client_id;
                        client_info->buffer                  = &f_audio_data_source[source_indx].buffer[0];

                        GenerateClientHandle(handle);

                        client_info->vad_info.vad_state      = VAD_STATE_VALID;
                        client_info->handle                  = *handle ;
                        client_info->accept_data             = TRUE;
                        client_info->client_pkt_cnt          = 0;
                        client_info->callback                = callback;
                        ret_status = OK;
                        (void)OSSemPost(client_info->client_info_sem);
                    }
                    break;
                }
            }
        }
        ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceAttachClient",
            "device_type: %d client_id: %d callback: %p handle: %d source_indx: %d",
            device_type, client_id, callback, handle, source_indx));
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceAttachClient","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceAttachClient","status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceAttachClient","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDataSourceAccept
 ******************************************************************************/
/*!
 *
 * \brief      This API is to control the data inflow from audio source to client buffer
 *
 * \param[in]  handle -  handle for a specific client
 * \param[in]  accept -  client wants to accept further data from device or not
 * \param[out] None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceAccept(AUDIO_DATA_SOURCE_HANDLE handle,BOOLEAN accept)
{
    STATUS ret_status = NOT_OK;
    CLIENT_INFO *client_info = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceAccept","ENTRY!!!"));
    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceAccept","handle: %d accept: %d",handle, accept));

    if (handle != CLIENT_HANDLE_INVALID)
    {
        ret_status = GetClientInfoFromHandle(handle, &client_info);
        if ((ret_status == OK) && (client_info != NULL))
        {
            client_info->accept_data = accept;
        }
        else
        {
            ret_status = NOT_OK;
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceAccept","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceAccept","STATUS %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceAccept","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDataSourceRequestData
 ******************************************************************************/
 /*!
 *
 * \brief         This API is to provide the audio data to client on request - Called by client
 *
 *
 * \param[in]     handle    - data source handle for a specific client
 * \param[out]    data_ptr  - pointer to the buffer to fill audio data
 * \param[in/out] size_ptr  - pointer to fill size of the data actually copied
 *
 * \return        OK - On Success
 *                NOT_OK - On Failure
 *                ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceRequestData(AUDIO_DATA_SOURCE_HANDLE handle, UBYTE* data, USHORT * size, AUDIO_DATA_SOURCE_STATE* data_source_state)
{
    STATUS ret_status = NOT_OK;
    CLIENT_INFO *client_info = NULL;
    UBYTE error = 0;
    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceRequestData","ENTRY!!!"));

    if((handle != CLIENT_HANDLE_INVALID) && (data_source_state != NULL) && (data != NULL) && (size != NULL))
    {
        ret_status = GetClientInfoFromHandle(handle, &client_info);
        if((ret_status == OK) && (client_info != NULL) && (client_info->buffer != NULL) && (client_info->callback != NULL))
        {
            OSSemPend(client_info->client_info_sem, 0, &error);
            if((client_info->vad_info.vad_state == VAD_STATE_CONFIRMED) ||
               (client_info->vad_info.vad_state == VAD_STATE_INVALID))
            {
                (void)OSSemPost(client_info->client_info_sem);
                ret_status = AudioDataBufferRequest(client_info, data, size, data_source_state);

                if(*data_source_state == AUDIO_DATA_SOURCE_STATE_EMPTY)
                {
                    ret_status = client_info->callback(AUDIO_DATA_SOURCE_EV_PAUSED_STREAMING,client_info->client_id, NULL);
                    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceRequestData","Data not available in buffer. Pausing stream"));
                }
                else if(*data_source_state == AUDIO_DATA_SOURCE_STATE_COMPLETED)
                {
                    ret_status = client_info->callback(AUDIO_DATA_SOURCE_EV_COMPLETED_STREAMING,client_info->client_id,  NULL);
                    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceRequestData","Data streaming completed"));
                }
            }
            else
            {
                (void)OSSemPost(client_info->client_info_sem);
                if(client_info->accept_data == FALSE)
                {
                    *data_source_state = AUDIO_DATA_SOURCE_STATE_COMPLETED;
                    OSSemPend(client_info->buffer->buffer_sync_sem, 0, &error);
                    AudioDataBufferUpdateState(client_info->buffer,AUDIO_DATA_SOURCE_STATE_EMPTY);
                    (void)OSSemPost(client_info->buffer->buffer_sync_sem);

                    ret_status = client_info->callback(AUDIO_DATA_SOURCE_EV_COMPLETED_STREAMING,client_info->client_id,  NULL);
                    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceRequestData","Data streaming completed"));
                }
                else
                {
                    *data_source_state = AUDIO_DATA_SOURCE_STATE_EMPTY;
                    OSSemPend(client_info->buffer->buffer_sync_sem, 0, &error);
                    AudioDataBufferUpdateState(client_info->buffer,AUDIO_DATA_SOURCE_STATE_EMPTY);
                    (void)OSSemPost(client_info->buffer->buffer_sync_sem);

                    ret_status = client_info->callback(AUDIO_DATA_SOURCE_EV_PAUSED_STREAMING,client_info->client_id,  NULL);
                    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceRequestData","Data not available in buffer. Pausing stream"));
                }
            }
        }
        else
        {
            ret_status = NOT_OK;
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceRequestData","Invalid Clientinfo or Callback"));
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceRequestData","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceRequestData","status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceRequestData","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDataSourceDetachClient
 ******************************************************************************/
/*!
 *
 * \brief      This API is to detach a client from the audio data source
 *
 *
 * \param[in]  handle - data source handle for a specific client
 * \param[out] None
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceDetachClient(AUDIO_DATA_SOURCE_HANDLE handle)
{
    STATUS ret_status = NOT_OK;
    CLIENT_INFO *client_info = NULL;
    UBYTE error = 0;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceDetachClient","ENTRY!!!"));
    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceDetachClient","handle %d", handle));

#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
    WriteToAudioFile(AUDIO_FILE_TYPE_VAD_DATA, NULL, 0,TRUE);
    WriteToAudioFile(AUDIO_FILE_TYPE_STREAMED_DATA, NULL, 0,TRUE);
#endif /* ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE */

    if (handle != CLIENT_HANDLE_INVALID)
    {
        ret_status = GetClientInfoFromHandle(handle, &client_info);
        if ((ret_status == OK) && (client_info != NULL))
        {
            ret_status = VAD_DestroySession(client_info->vad_info.vad_handle);
            if(ret_status == OK)
            {
                OSSemPend(client_info->client_info_sem, 0, &error);

                OSSemPend(client_info->buffer->buffer_sync_sem, 0, &error);
                client_info->buffer->data_source_state     = AUDIO_DATA_SOURCE_STATE_INVALID;
                client_info->buffer->write_offset          = 0;
                client_info->buffer->read_offset           = 0;
                client_info->vad_info.vad_offset           = 0;
                client_info->vad_info.vad_streaming_cnt    = 0;
                (void)OSSemPost(client_info->buffer->buffer_sync_sem);

                client_info->vad_info.vad_start_pckt_cnt  = 0;
                client_info->vad_info.vad_cnfrm_pckt_cnt  = 0;
                client_info->vad_info.vad_state           = VAD_STATE_INVALID;
                client_info->buffer                       = NULL;
                client_info->accept_data                  = FALSE;
                client_info->client_pkt_cnt               = 0;
                client_info->client_id                    = CLIENT_ID_INVALID;
                client_info->handle                       = CLIENT_HANDLE_INVALID;
                client_info->callback                     = NULL;
                client_info->vad_info.vad_handle   = VD_HANDLE_INVALID;
                (void)OSSemPost(client_info->client_info_sem);
            }
            else
            {
                ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceDetachClient","Failed to destroy VAD session, ret_status[%d] vad_handle[%d]",
                    ret_status, client_info->vad_info.vad_handle));
                ret_status = NOT_OK;
            }
        }
        else
        {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceDetachClient","Failed to get client info from handle[%d] client_info[%p]", ret_status, client_info));
            ret_status = NOT_OK;
        }
        EVENT_TRACE_TIMER_DBG_PRINT;
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceDetachClient","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceDetachClient","STATUS %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceDetachClient","EXIT!!!"));
    return ret_status;
}


/******************************************************************************
 * Function: AudioDataSourceFlush
 ******************************************************************************/
 /*!
 *
 * \brief      This API is flush the voice buffer
 *
 * \param[in]  handle -  handle for a specific client
 * \param[out] None
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDataSourceFlush(AUDIO_DATA_SOURCE_HANDLE handle)
{
    STATUS ret_status = NOT_OK;
    CLIENT_INFO *client_info = NULL;
    UBYTE error = 0;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceFlush","ENTRY!!!"));
    ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceFlush","handle %d", handle));
    if (handle != CLIENT_HANDLE_INVALID)
    {
        ret_status = GetClientInfoFromHandle(handle, &client_info);
        if((ret_status == OK) && (client_info != NULL) && (client_info->buffer != NULL))
        {
            OSSemPend(client_info->buffer->buffer_sync_sem, 0, &error);
            client_info->buffer->write_offset   = 0;
            client_info->buffer->read_offset    = 0;
            (void)OSSemPost(client_info->buffer->buffer_sync_sem);
        }
        else
        {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceFlush","ret_status[%d] client_info[%p] or client_info->buffer[%p] is NULL",
                    ret_status, client_info, client_info->buffer));
            ret_status = NOT_OK;
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDataSourceFlush","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }

    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceFlush","STATUS %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceFlush","EXIT!!!"));
    return ret_status;
}

 /******************************************************************************
 * Function: AudioDeviceConfirmFormat
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to validate the audio format provided by device against the platform configuration
 *
 *
 * \param[in]  dev_type     -  type of the device providing audio
 * \param[in]  audio_format -  format of the audio provided by the device
 *
 * \return     OK - On confirmation of the audio format
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDeviceConfirmFormat( AUDIO_DEVICE_TYPE dev_type,AUDIO_FORMAT_CONFIRM *audio_format )
{
    STATUS ret_status = NOT_OK;
    USHORT source_indx = 0;
    AUDIO_DATA_SOURCE_INFO *data_src = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDeviceConfirmFormat","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDeviceConfirmFormat","dev_type %d ",dev_type));

    if ((audio_format != NULL) && (dev_type < AUDIO_DEVICE_TYPE_MAX))
    {
        ret_status = GetAudioDataSourceIndxByDevType(dev_type, &source_indx);
        if (ret_status == OK)
        {
            data_src = &f_audio_data_source[source_indx];
            ret_status = HandleDeviceState(data_src, AUDIO_DATA_SOURCE_FORMAT_CONFIRM, audio_format);
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDeviceConfirmFormat","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDeviceConfirmFormat","STATUS %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDeviceConfirmFormat","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDeviceHandleData
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle data provided by raw audio device
 *
 * \param[in]  dev_type     -  type of the device providing audio
 * \param[in]  audio_data   -  audio data packet
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDeviceHandleData(AUDIO_DEVICE_TYPE dev_type, AUDIO_DATA * audio_data)
{
    STATUS ret_status = NOT_OK;
    USHORT source_indx = 0;
    AUDIO_DATA_SOURCE_INFO *data_src = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDeviceHandleData","ENTRY!!!"));

    if ((audio_data != NULL) && (dev_type < AUDIO_DEVICE_TYPE_MAX))
    {
        ret_status = GetAudioDataSourceIndxByDevType(dev_type, &source_indx);
        if (ret_status == OK)
        {
             data_src = &f_audio_data_source[source_indx];
             ret_status = HandleDeviceState(data_src, AUDIO_DATA_SOURCE_DATA, audio_data);
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDeviceHandleData","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDeviceHandleData","STATUS %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDeviceHandleData","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDeviceHandleDataStopped
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle data stop
 *
 * \param[in]  dev_type     -  type of the device providing audio
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDeviceHandleDataStopped(AUDIO_DEVICE_TYPE dev_type)
{
    STATUS ret_status = NOT_OK;
    USHORT source_indx = 0;
    AUDIO_DATA_SOURCE_INFO *data_src = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDeviceHandleDataStopped","ENTRY!!!"));

    if (dev_type < AUDIO_DEVICE_TYPE_MAX)
    {
        ret_status = GetAudioDataSourceIndxByDevType(dev_type, &source_indx);
        if (ret_status == OK)
        {
             data_src = &f_audio_data_source[source_indx];
             ret_status = HandleDeviceState(data_src, AUDIO_DATA_SOURCE_STOP, NULL);
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDeviceHandleDataStopped","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDeviceHandleDataStopped","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDeviceHandleDataStopped","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDeviceHandleTimerEvent
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle timer event
 *
 * \param[in]  timer_data       -  timer data passed at timer creation
 *
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
STATUS AudioDeviceHandleTimerEvent(void  *payload)
{
    STATUS ret_status = NOT_OK;
    USHORT source_indx = 0;
    AUDIO_DATA_SOURCE_INFO *data_src = NULL;
    AUDIO_DATA_SOURCE_TIMER * timer_data = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDeviceHandleTimerEvent","ENTRY!!!"));

    timer_data = (AUDIO_DATA_SOURCE_TIMER *)payload;

    if ((timer_data != NULL) && (timer_data->device_type < AUDIO_DEVICE_TYPE_MAX))
    {
        ret_status = GetAudioDataSourceIndxByDevType(timer_data->device_type, &source_indx);
        if (ret_status == OK)
        {
            data_src = &f_audio_data_source[source_indx];

            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDeviceHandleTimerEvent","timer_data %p , timer_data->timerid %d data_src->timerid %d",timer_data, timer_data->timer_id,data_src->timer_id));
            EVENT_TRACE_TIMER_EVENT_RECEIVE_TIME(timer_data->timer_id, data_src->packet_count);

            if (data_src->timer_id == timer_data->timer_id)
            {
                ret_status = HandleDeviceState(data_src, AUDIO_DATA_SOURCE_DATA_TIMER, timer_data);
            }
            else
            {
                ret_status = NOT_OK;
                ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDeviceHandleTimerEvent","timer id mismatched"));
            }
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AudioDeviceHandleTimerEvent","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDeviceHandleTimerEvent","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDeviceHandleTimerEvent","EXIT!!!"));
    return ret_status;
}

/* Function: ConfirmAudioFormat
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to confirm the audio data format
 *
 * \param[in]  audio_format_pl  -  audio format payload
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS ConfirmAudioFormat(AUDIO_FORMAT_CONFIRM *audio_format_pl)
{
    STATUS ret_status = NOT_OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConfirmAudioFormat","ENTRY!!!"));
    if (audio_format_pl != NULL)
    {
        if((audio_format_pl->audio_format               == AUDIO_FORMAT_ADPCM) &&
            (audio_format_pl->audio_sampling_rate        == AUDIO_SAMPLING_RATE_16K) &&
            (audio_format_pl->bytes_per_audio_sample     == BYTES_PER_AUDIO_SAMPLE_16))
        {
            ret_status = OK;
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ConfirmAudioFormat","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConfirmAudioFormat","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConfirmAudioFormat","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: CheckAudioDataLoss
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to check the audio packet loss
 *
 * \param[in]  data_src     -  audio data source
 * \param[in]  data         -  Timer data
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS CheckAudioDataLoss(AUDIO_DATA_SOURCE_INFO *data_src, AUDIO_DATA_SOURCE_TIMER *data)
{
    ULONG error_id = 0;
    STATUS ret_status = OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CheckAudioDataLoss","ENTRY!!!"));

    if((data_src != NULL) && (data != NULL))
    {
        ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAudioDataLoss",
            "Cur Packet Count %d last packet count %d clientAvailable %d state %d",
            data_src->packet_count, data->last_packet_count,
            GetClientAvailability(data_src), data_src->device_state));
        if ((GetClientAvailability(data_src) == FALSE) ||
            (data_src->packet_count > data->last_packet_count))
        {
            data->device_type = data_src->device_info.dev_type;
            data->last_packet_count = data_src->packet_count;
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAudioDataLoss","Setting 300 ms timer"));
            ret_status = AudioDataSourceSetTimer(DATA_CONTINUITY_TIMEOUT, data);
        }
        else
        {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckAudioDataLoss","Packet loss happened, STATE_CHANGE: ?? -> ERROR"));
            AudioDataSourceUpdateDeviceState(data_src, ERROR_STATE);
            data_src->device_error_code = AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_LOSS;
            error_id = AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_LOSS;
            ret_status = NotifyClients(data_src, AUDIO_DATA_SOURCE_EV_ERROR_DETECTED, &error_id);
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckAudioDataLoss","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAudioDataLoss","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CheckAudioDataLoss","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: AudioDataSourceTimerCb
 ******************************************************************************/
 /*!
 *
 * \brief      This is the callback from timer task
 *
 * \param[in]  timer_id   -  timer identifier
 * \param[in]  param      -  payload for timer callback
 *
 * \return     Nothing
 *****************************************************************************/
static void AudioDataSourceTimerCb(ULONG timer_id, TAG param)
{
    STATUS status = NOT_OK;
    AUDIO_DATA_SOURCE_TIMER *aud_src_data = (AUDIO_DATA_SOURCE_TIMER*)param;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceTimerCb","ENTRY!!!"));
    if(aud_src_data != NULL)
    {
        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceTimerCb","In timer callback by %p timer id %d, device_type %d ,last packet count %d f_audio_data_source[0].timer_id %d",param, aud_src_data->timer_id,aud_src_data->device_type,aud_src_data->last_packet_count,f_audio_data_source[0].timer_id));
        aud_src_data->timer_id = timer_id;

        EVENT_TRACE_TIMER_CB_TIME(timer_id);

        if (OK != (status = VoiceRecognitionSendSelfEventAsync(VOICE_EV_AUDIO_DATA_SOURCE_TIMER, (void *)aud_src_data, sizeof(AUDIO_DATA_SOURCE_TIMER))))
        {
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceTimerCb","Posting timer expiry to voice task failed .."));
        }
        APIFree(aud_src_data);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceTimerCb","ILLEGAL_PARAMETER"));
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceTimerCb","Status %d",status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceTimerCb","EXIT!!!"));
}

 /******************************************************************************
 * Function: AudioDataSourceSetTimer
 ******************************************************************************/
 /*!
 *
 * \brief      This function is to set timers for error handling
 *
 * \param[in]  time_in_ms   -  time in milliseconds
 * \param[in]  data         -  data to be checked on timer expiry
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 *****************************************************************************/
static STATUS AudioDataSourceSetTimer(ULONG time_in_ms, AUDIO_DATA_SOURCE_TIMER *data)
{
    STATUS ret_status = NOT_OK;
    USHORT source_indx = 0;
    AUDIO_DATA_SOURCE_TIMER *aud_src_data = NULL;
    AUDIO_DATA_SOURCE_INFO *data_src  = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AudioDataSourceSetTimer","ENTRY!!!"));

    if(data != NULL)
    {
        ret_status = GetAudioDataSourceIndxByDevType(data->device_type, &source_indx);
        if (ret_status == OK)
        {
            data_src = &f_audio_data_source[source_indx];
            aud_src_data = (AUDIO_DATA_SOURCE_TIMER*)APIMalloc(sizeof(AUDIO_DATA_SOURCE_TIMER));
            if (aud_src_data != NULL)
            {
                memcpy(aud_src_data, data, sizeof(AUDIO_DATA_SOURCE_TIMER));
                if (data_src->timer_id != INVALID_TIMER_ID)
                {
                    APIClearTimerCallback(data_src->timer_id);
                }
                ret_status  = APISetTimerCallback(time_in_ms,(TAG)aud_src_data, AudioDataSourceTimerCb, &data_src->timer_id);

                EVENT_TRACE_TIMER_SET_TIME(data_src->timer_id, data_src->packet_count);
                if (ret_status != OK)
                {
                    APIFree(aud_src_data);
                }
            }
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceSetTimer","ILLEGAL_PARAMETER"));
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AudioDataSourceSetTimer","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AudioDataSourceSetTimer","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: HandleIdleDeviceState
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle events in IDLE state
 *
 * \param[in]  data_src - pointer to the data source
 * \param[in]  event    - Events from audio device
 * \param[in]  payload  - Payload associated with the data
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleIdleDeviceState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void * payload)
{
    STATUS ret_status = NOT_OK;
    AUDIO_DATA_SRC_ERROR_ID error_id = 0;
    AUDIO_DATA_SOURCE_TIMER data = {0};

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleIdleDeviceState","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleIdleDeviceState","Event %d ",event));

    data_src->packet_count = 0;
    switch(event)
    {
        case AUDIO_DATA_SOURCE_FORMAT_CONFIRM:
        {
            ret_status = ConfirmAudioFormat(payload);
            if(ret_status == OK)
            {
                /* start the timer if ret_status OK */
                AudioDataSourceUpdateDeviceState(data_src, FORMAT_CONFIRMED);
                data.device_type = data_src->device_info.dev_type;
                data.last_packet_count = 0;
                ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleIdleDeviceState","STATE_CHANGE: IDLE -> CONFIRMED,Setting 100 ms timer"));
                ret_status = AudioDataSourceSetTimer(DATA_START_TIMEOUT, &data);
            }
            else
            {
                AudioDataSourceUpdateDeviceState(data_src, ERROR_STATE);
                data_src->device_error_code = AUDIO_DATA_SOURCE_ERROR_AUDIO_FORMAT_MISMATCH;
                ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleIdleDeviceState","STATE_CHANGE: IDLE -> ERROR, failed to confirm"));
                error_id = AUDIO_DATA_SOURCE_ERROR_AUDIO_FORMAT_MISMATCH;
                ret_status = NotifyClients(data_src,AUDIO_DATA_SOURCE_EV_ERROR_DETECTED,&error_id);
            }
        }
            break;
        case AUDIO_DATA_SOURCE_DATA:
            break;
        case AUDIO_DATA_SOURCE_STOP:
            break;
        case AUDIO_DATA_SOURCE_DATA_TIMER:
            break;
        default:
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleIdleDeviceState","Event[%d] not handled", event));
           break;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleIdleDeviceState","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleIdleDeviceState","EXIT!!!"));
    return ret_status;
 }

 /******************************************************************************
 * Function: HandleFormatConfirmedState
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle events in FORMAT_CONFIRMED state
 *
 * \param[in]  data_src - pointer to the data source
 * \param[in]  event    - Events from audio device
 * \param[in]  payload  - Payload associated with the data
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleFormatConfirmedState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void * payload)
{
    STATUS ret_status = NOT_OK;
    ULONG error_id = 0;
    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleFormatConfirmedState","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleFormatConfirmedState","Event %d ",event));

    switch(event)
    {
        case AUDIO_DATA_SOURCE_FORMAT_CONFIRM:
        {
            AudioDataSourceUpdateDeviceState(data_src, IDLE);
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleFormatConfirmedState","STATE_CHANGE: CONFIRMED -> IDLE"));
            ret_status = HandleDeviceState(data_src,event,payload);
        }
            break;

        case AUDIO_DATA_SOURCE_DATA:
        {
            AudioDataSourceUpdateDeviceState(data_src, DATA_STARTED);
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleFormatConfirmedState","STATE_CHANGE: CONFIRMED -> STARTED"));
            ret_status = HandleDeviceState(data_src,event,payload);
        }
            break;

        case AUDIO_DATA_SOURCE_STOP:
        {
            AudioDataSourceUpdateDeviceState(data_src, DATA_STOPPED);
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleFormatConfirmedState","STATE_CHANGE: CONFIRMED -> STOPPED"));
            ret_status = NotifyClients(data_src,AUDIO_DATA_SOURCE_EV_AUDIO_STOPPED,NULL);          /* Notify EVENT_AUDIO_DATA_SOURCE_AUDIO_STOPPED to APP */
        }
            break;

        case AUDIO_DATA_SOURCE_DATA_TIMER:
        {
            AudioDataSourceUpdateDeviceState(data_src, ERROR_STATE);
            data_src->device_error_code = AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_NOT_AVAILABLE;
            error_id = AUDIO_DATA_SOURCE_ERROR_AUDIO_DATA_NOT_AVAILABLE;
            ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleFormatConfirmedState","STATE_CHANGE: CONFIRMED -> ERROR"));
            ret_status = NotifyClients(data_src, AUDIO_DATA_SOURCE_EV_ERROR_DETECTED, &error_id);
        }
            break;

        default:
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleFormatConfirmedState","Event[%d] not handled", event));
           break;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleFormatConfirmedState","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleFormatConfirmedState","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: HandleDataStartedState
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle events in DATA_STARTED state
 *
 * \param[in]  data_src - pointer to the data source
 * \param[in]  event    - Events from audio device
 * \param[in]  payload  - Payload associated with the data
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleDataStartedState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void *payload)
{
    STATUS ret_status = NOT_OK;
    AUDIO_DATA_SOURCE_TIMER *data = NULL;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleDataStartedState","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStartedState","Event %d ",event));

    switch(event)
    {
        case AUDIO_DATA_SOURCE_FORMAT_CONFIRM:
        {
            AudioDataSourceUpdateDeviceState(data_src, IDLE);
            ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStartedState","STATE_CHANGE: STARTED->IDLE, since format confirm received on started state"));
            ret_status = HandleDeviceState(data_src,event,payload);
        }
            break;

        case AUDIO_DATA_SOURCE_DATA:
        {
#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
            WriteToAudioFile(AUDIO_FILE_TYPE_SOURCE_DATA,
                             ((AUDIO_DATA *)payload)->memptr,
                             ((AUDIO_DATA *)payload)->length,
                             FALSE);
#endif /* ENABLE_VOICE_RECOGNITION_TIMER_DBG */

            /* Copy packet to B2 */
            if(GetClientAvailability(data_src) == TRUE)
            {
                ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStartedState","Got Data packet"));

                ret_status = HandleAudioData(data_src,payload);
                ret_status = NotifyClients(data_src,AUDIO_DATA_SOURCE_EV_AUDIO_STARTED,NULL);       /* Notify EVENT_AUDIO_DATA_SOURCE_AUDIO_STARTED to APP */
            }
            else
            {
                ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStartedState","Client still not attached, packet_count[%u]", data_src->packet_count));
            }
            data_src->packet_count++;
        }
            break;

        case AUDIO_DATA_SOURCE_STOP:
        {
#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
            WriteToAudioFile(AUDIO_FILE_TYPE_SOURCE_DATA, NULL, 0,TRUE);
#endif /* ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE */

            AudioDataSourceUpdateDeviceState(data_src, DATA_STOPPED);
            ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStartedState","STATE_CHANGE: STARTED->STOPPED, packet_count[%u]", data_src->packet_count));
            ret_status = NotifyClients(data_src,AUDIO_DATA_SOURCE_EV_AUDIO_STOPPED,NULL);          /* Notify EVENT_AUDIO_DATA_SOURCE_AUDIO_STOPPED to APP */
        }
            break;

        case AUDIO_DATA_SOURCE_DATA_TIMER:
        {
            data = (AUDIO_DATA_SOURCE_TIMER *)payload;
            ret_status = CheckAudioDataLoss(data_src, data);
        }
            break;
        default:
        {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleDataStartedState","Event[%d] not handled", event));
            break;
        }
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStartedState","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleDataStartedState","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: HandleDataStoppedState
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle events in AUDIO_DATA_STOPPED state
 *
 * \param[in]  data_src - pointer to the data source
 * \param[in]  event    - Events from audio device
 * \param[in]  payload  - Payload associated with the data
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleDataStoppedState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void * payload)
{
    STATUS ret_status = NOT_OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleDataStoppedState","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStoppedState","Event %d ",event));

     switch(event)
     {
         case AUDIO_DATA_SOURCE_FORMAT_CONFIRM:
         {
            AudioDataSourceUpdateDeviceState(data_src, IDLE);
            ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStoppedState","STATE_CHANGE: STOPPED->IDLE, since format confirm received on stopped state"));
            ret_status = HandleDeviceState(data_src,event,payload);
         }
            break;

         case AUDIO_DATA_SOURCE_DATA:
            /* Handle if required */
            break;

         case AUDIO_DATA_SOURCE_STOP:
         {
             ret_status = OK;
             /* Handle if required */
         }
            break;

         case AUDIO_DATA_SOURCE_DATA_TIMER:
         {
             ret_status = OK;
             /* Handle if required */
         }
            break;
         default:
         {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleDataStoppedState","Event[%d] not handled", event));
            break;
         }
     }
     ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDataStoppedState","Status %d",ret_status));
     ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleDataStoppedState","EXIT!!!"));
     return ret_status;
}

 /******************************************************************************
 * Function: HandleErrorState
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to handle events in ERROR state
 *
 * \param[in]  data_src - pointer to the data source
 * \param[in]  event    - Events from audio device
 * \param[in]  payload  - Payload associated with the data
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleErrorState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void * payload)
{
    STATUS ret_status = OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleErrorState","ENTRY!!!"));
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleErrorState","Event %d ",event));

    switch(event)
    {
        case AUDIO_DATA_SOURCE_FORMAT_CONFIRM:
        {
            AudioDataSourceUpdateDeviceState(data_src, IDLE);
            ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleErrorState","STATE_CHANGE: ERROR->IDLE, since format confirm received on Error state"));
            ret_status = HandleDeviceState(data_src,event,payload);
        }
            break;

        case AUDIO_DATA_SOURCE_DATA:
        case AUDIO_DATA_SOURCE_STOP:
        case AUDIO_DATA_SOURCE_DATA_TIMER:
        {
            /* Handle if required */
        }
            break;

        default:
        {
            ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleErrorState","Event[%d] not handled", event));
            break;
        }
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleErrorState","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleErrorState","EXIT!!!"));
    return ret_status;
}

/******************************************************************************
 * Function: HandleDeviceState
 ******************************************************************************/
/*!
 *
 * \brief      This API is to handle events according to the device state
 *
 * \param[in]  data_src - pointer to the data source
 * \param[in]  event    - Events from audio device
 * \param[in]  payload  - Payload associated with the data
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *             ILLEGAL_PARAMETER - Illegal parameter
 ******************************************************************************/
static STATUS HandleDeviceState(AUDIO_DATA_SOURCE_INFO *data_src,ULONG event,void * payload)
{
    STATUS ret_status = NOT_OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleDeviceState","ENTRY!!!"));

    if (data_src != NULL)
    {
        ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDeviceState","device_state %d",data_src->device_state));
        switch(data_src->device_state)
        {
            case IDLE:
            {
                ret_status = HandleIdleDeviceState(data_src,event,payload);
            }
                break;

            case FORMAT_CONFIRMED:
            {
                ret_status = HandleFormatConfirmedState(data_src,event,payload);
            }
                break;

            case DATA_STARTED:
            {
                ret_status = HandleDataStartedState(data_src,event,payload);
            }
                break;

            case DATA_STOPPED:
            {
                ret_status = HandleDataStoppedState(data_src,event,payload);
            }
                break;

            case ERROR_STATE:
            {
                ret_status = HandleErrorState(data_src,event,payload);
            }
                break;

            default:
            {
                ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleDeviceState","device_state[%d] is invalid", data_src->device_state));
                break;
            }
        }
    }
    else
    {
        ADS_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HandleDeviceState","ILLEGAL_PARAMETER"));
        ret_status = ILLEGAL_PARAMETER;
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleDeviceState","Status %d",ret_status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleDeviceState","EXIT!!!"));
    return ret_status;
}

/*******************************************************************************
 *  Function Name : GenerateRequestID
 *  Description   : This API is to generate unique handle
 *  Parameters    : [in] ULONG *handle - pointer to the request ID of voice recognition request
 *
 *  Returns       : Nothing
 ******************************************************************************/
static void GenerateClientHandle(AUDIO_DATA_SOURCE_HANDLE *handle)
{
    static ULONG client_handle = 1;

    if (client_handle == CLIENT_HANDLE_INVALID)
    {
        client_handle = 1;
    }

    if(handle != NULL)
    {
        *handle = client_handle++;
    }
}

/*******************************************************************************
 *  Function Name : GetAudioDataSourceIndxByDevType
 *  Description   : This API is used to get index of requested dev type source
 *  Parameters    : [in] AUDIO_DEVICE_TYPE dev_type
 *                  [out] USHORT *index
 *  Returns       : OK - success
 *                  NOT_OK - Not finding match
 *                  ILLEGAL_PARAMETER - invalid dev type
 ******************************************************************************/
static STATUS GetAudioDataSourceIndxByDevType(AUDIO_DEVICE_TYPE device_type, USHORT *index)
{
    USHORT idx = 0;
    STATUS status = NOT_OK;

    ADS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetAudioDataSourceIndxByDevType","ENTRY!!!"));
    if (device_type >= AUDIO_DEVICE_TYPE_MAX)
    {
        status = ILLEGAL_FEATURE;
    }
    else
    {
        for (idx = 0; idx < MAX_NUM_AUDIO_SOURCE; idx++)
        {
            if (f_audio_data_source[idx].device_info.dev_type == device_type)
            {
                *index = idx;
                status = OK;
                break;
            }
        }
    }
    ADS_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetAudioDataSourceIndxByDevType",
                                "dev type %d index %d Status %d", device_type, *index, status));
    ADS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetAudioDataSourceIndxByDevType","EXIT!!!"));
    return status;
}

#ifdef GCC_X86_BUILD

/*******************************************************************************
 *  Function Name : SetAudioDataSourceInfo
 *  Description   : This API is used to set "f_audio_data_source" for novaprova test
 *                  cases validation.
 *  Parameters    : [in] USHORT index - index of the "f_audio_data_source" to be set
 *                  [in] AUDIO_DATA_SOURCE_INFO * info - audio data source info to be
 *                       set.
 *
 *  Returns       : OK - on successfuly setting the information in the given index
 *                  NOT_OK - on Failure.
 ******************************************************************************/
STATUS SetAudioDataSourceInfo(USHORT index, AUDIO_DATA_SOURCE_INFO * info)
{
    STATUS result = NOT_OK;

    if (index < MAX_NUM_AUDIO_SOURCE)
    {
        memcpy((void *)&f_audio_data_source[index], (void *)info, sizeof(AUDIO_DATA_SOURCE_INFO));
        result = OK;
    }
    return result;
}

/*******************************************************************************
 *  Function Name : GetAudioDataSourceInfo
 *  Description   : This API is used to get "f_audio_data_source" for novaprova test
 *                  cases validation.
 *  Parameters    : [in] USHORT index - index of the "f_audio_data_source" to get.
 *
 *  Returns       : AUDIO_DATA_SOURCE_INFO - on successfuly returning the info on
 *                  the desired index.
 *                  NULL - on Failure
 ******************************************************************************/
AUDIO_DATA_SOURCE_INFO *GetAudioDataSourceInfo(USHORT index)
{
    if (index < MAX_NUM_AUDIO_SOURCE)
    {
        return &f_audio_data_source[index];
    }
    else
    {
        return NULL;
    }
}
#endif /**(GCC_X86_BUILD)**/

#ifdef ENABLE_VOICE_RECOGNITION_AUDIO_FILE_CAPTURE
static void WriteToAudioFile(AUDIO_FILE_TYPE    file_type,
                             UBYTE              *buffer,
                             ULONG              num_bytes_read,
                             BOOLEAN            close_file)
{
    static char file_name[AUDIO_FILE_NAME_MAX_LENGTH] = {0};
    static FILE *audio_fp[AUDIO_FILE_TYPE_MAX] = {NULL};
    NDS_TIME    current_time = {0};
    BOOLEAN     is_all_files_closed = TRUE;
    UBYTE       loop_count = 0;

    if (TRUE == close_file)
    {
        /* Close the file */
        if (NULL != audio_fp[file_type])
        {
            fclose(audio_fp[file_type]);
            audio_fp[file_type] = NULL;
        }

        /* Reset f_audio_received_time info when all files are closed */
        for (; loop_count < AUDIO_FILE_TYPE_MAX; loop_count ++)
        {
            if (NULL != audio_fp[loop_count])
            {
                is_all_files_closed = FALSE;
                break;
            }
        }
        if (TRUE == is_all_files_closed)
        {
            memset(&f_audio_received_time, 0x00, sizeof (struct tm));
        }
        return;
    }

    if (num_bytes_read == 0)
    {
        return;
    }

    /* Open the file */
    if (NULL == audio_fp[file_type])
    {
        /* Get the current time for the first file open and reuse for other files */
        if (0 == f_audio_received_time.tm_year)
        {
            APIGetUtcNdsCurrentTime(&current_time);
            APIConvertUtcTimeToLocalTime(&current_time);
            APIConvertNdsTimeToAnsiTime(&current_time, (void*)&f_audio_received_time);
        }

        GET_AUDIO_FILE_NAME(file_name, file_type);

        /* Create directory if not exist */
        CREATE_AUDIO_PATH_IF_NOT_EXIST;

        audio_fp[file_type] = fopen(file_name,"w+");
        ADS_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "WriteToAudioFile","Audio file[%s] opened handle[%x]",file_name,audio_fp[file_type]));
    }
    fwrite(buffer, (size_t)num_bytes_read, 1 ,audio_fp[file_type]);
}
#endif /* ENABLE_VOICE_RECOGNITION_TIMER_DBG */

