/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  ASR
*  File Name           :  process_rf4ce_generic_rw.h
*  Author              :  Anto Pradiph
*  Originated          :  20/02/2017
*
*  Description         :  Header file for the functions related to
*                      :  the processing of the rf4ce generic RW data.
*
******************************************************************************/

#ifndef PROCESS_RF4CE_GENRW_H
#define PROCESS_RF4CE_GENRW_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define RF4CE_GENERIC_RW_DATA_WRITE           (0x01)   /* Event to Write data to GenericRW Device */
#define RF4CE_GENERIC_RW_DATA_AUDIO           (0x02)   /* Event to provide audio data to client   */
#define RF4CE_GENERIC_RW_DATA_CONFIRM         (0x03)   /* Event to notify Audio stream details to client for validation  */
#define RF4CE_GENERIC_RW_VOICE_STOP           (0x04)   /* Event to notify voice stop  */

typedef void (*PROCESS_RF4CE_GENERIC_RW_DATA_CLBK)(USHORT event, void *payload, USHORT payload_size);

STATUS ProcessRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *data);

/* Register function for data processing */
STATUS RegisterProcessRF4CERWDataCb (PROCESS_RF4CE_GENERIC_RW_DATA_CLBK data);

void ConfirmRF4CEGenericRWData(void);

typedef enum rf4ce_genericrw_audio_format
{
    RF4CE_GENERICRW_AUDIO_FORMAT_INVALID,
    RF4CE_GENERICRW_AUDIO_FORMAT_ADPCM,
    RF4CE_GENERICRW_AUDIO_FORMAT_PCM,
    RF4CE_GENERICRW_AUDIO_FORMAT_OPUS
}RF4CE_GENERICRW_AUDIO_FORMAT;

typedef enum rf4ce_genericrw_audio_sampling_rate
{
   RF4CE_GENERICRW_AUDIO_SAMPLING_RATE_INVALID,
   RF4CE_GENERICRW_AUDIO_SAMPLING_RATE__8K,
   RF4CE_GENERICRW_AUDIO_SAMPLING_RATE_16K,
   RF4CE_GENERICRW_AUDIO_SAMPLING_RATE_32K,
   RF4CE_GENERICRW_AUDIO_SAMPLING_RATE_64K,
   RF4CE_GENERICRW_AUDIO_SAMPLING_RATE_128K,
}RF4CE_GENERICRW_AUDIO_SAMPLING_RATE;

typedef enum rf4ce_genericrw_bytes_per_audio_sample
{
   RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_INVALID,
   RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_8,
   RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_16,
   RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_32,
   RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_64,
   RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_128,
}RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE;

typedef struct pl_rf4cegenericrw_data_confirm
{
    RF4CE_GENERICRW_AUDIO_FORMAT            audio_format;
    RF4CE_GENERICRW_AUDIO_SAMPLING_RATE     audio_sampling_rate;
    RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE  bytes_per_audio_sample;
}PL_RF4CEGENERICRW_DATA_CONFIRM;

typedef struct uapi_header_t
{
    UBYTE UAPIOptions;   /** UAPI Options */
    UBYTE seqNum;        /** sequence number */
    UBYTE appID;         /** feature ID */
    UBYTE opCode;        /** UAPI code */
}UAPI_HEADER;

/**
 * @ brief      UAPI Data packet structure
* **/
typedef struct uapi_data_pkt_t
{
    UBYTE remoteId;       /** logical ID of remote */
    USHORT dataLength;    /** length of the data */
    UAPI_HEADER uapiHeader;    /** UAPI header */
    UBYTE *data;          /** pointer to data */
}UAPI_DATA_PKT;

typedef enum freq_agility_control
{
    FREQUENCY_AGILITY_DISABLE,
    FREQUENCY_AGILITY_ENABLE
}FREQ_AGILITY_CONTROL;

#define SIZE_GENERICRW_MSG_ID 1

#define SIZE_EMPTY_DATA_RECIEVED_ON_READ          3

#define SIZE_VENDOR_RX_MSG_UAPI_MSG_AUDIO_DATA_SAMPLE_COUNTER      2
#define SIZE_VENDOR_RX_MSG_UAPI_MSG_AUDIO_DATA_PREV_SAMPLE      2
#define SIZE_VENDOR_RX_MSG_UAPI_MSG_AUDIO_DATA_INDEX      1

#define GENERICRW_MSG_ID_OFFSET                              0
#define GENERICRW_MSG_PL_START_OFFSET                        0

#define GENERICRW_MSG_PL_FREQUENCY_AGILITY_PL_START_OFFSET                          (GENERICRW_MSG_PL_START_OFFSET                       + 0)
#define GENERICRW_MSG_PL_FREQUENCY_AGILITY_ACTION_OFFSET                            (GENERICRW_MSG_PL_FREQUENCY_AGILITY_PL_START_OFFSET  + 1)


#define UAPI_PAYLOAD_HEADER_SIZE                    1

#define UAPI_PAYLOAD_OPTION_OFFSET                  0
#define UAPI_PAYLOAD_SEQNUM_OFFSET                  UAPI_PAYLOAD_OPTION_OFFSET + UAPI_PAYLOAD_HEADER_SIZE /*1*/
#define UAPI_PAYLOAD_FEATURE_TYPE_OFFSET            UAPI_PAYLOAD_SEQNUM_OFFSET + UAPI_PAYLOAD_HEADER_SIZE /*2*/
#define UAPI_PAYLOAD_OPCODE_OFFSET                  UAPI_PAYLOAD_FEATURE_TYPE_OFFSET + UAPI_PAYLOAD_HEADER_SIZE /*3*/

#define UAPI_PAYLOAD_AUDIO_SAMPLE_COUNTER_OFFSET    UAPI_PAYLOAD_OPCODE_OFFSET + UAPI_PAYLOAD_HEADER_SIZE /*4 & 5*/
#define UAPI_PAYLOAD_AUDIO_PREV_SAMPLE_OFFSET       UAPI_PAYLOAD_AUDIO_SAMPLE_COUNTER_OFFSET + SIZE_VENDOR_RX_MSG_UAPI_MSG_AUDIO_DATA_SAMPLE_COUNTER /*6 & 7*/
#define UAPI_PAYLOAD_AUDIO_INDEX_OFFSET             UAPI_PAYLOAD_AUDIO_PREV_SAMPLE_OFFSET + SIZE_VENDOR_RX_MSG_UAPI_MSG_AUDIO_DATA_PREV_SAMPLE /*8*/
#define UAPI_PAYLOAD_AUDIO_START_OFFSET             UAPI_PAYLOAD_AUDIO_INDEX_OFFSET + SIZE_VENDOR_RX_MSG_UAPI_MSG_AUDIO_DATA_INDEX /*9*/

#define FEATURE_TYPE_AUDIO 0X36
#define FEATURE_TYPE_OTA                0X01
#define FEATURE_TYPE_UAPI_FEATURES      0X00
#define FEATURE_TYPE_REMOTE_API         0X11
#define FEATURE_TYPE_BATTERY_STATUS     0X43
#define OPCODE_TYPE_UAPI_FEATURE_APP_CONTROL        0x00
#define OPCODE_TYPE_UAPI_FEATURE_CONFIG             0x01
#define OPCODE_TYPE_UAPI_FEATURE_GET_CONFIG         0x05
#define OPCODE_TYPE_UAPI_FEATURE_GET_PENDING_MSG    0x41
#define OPCODE_TYPE_UAPI_FEATURE_APPL_INFO_QUERY    0x44
#define OPCODE_TYPE_UAPI_FEATURE_APPL_INFO_REPLY    0x45
#define OPCODE_TYPE_UAPI_FEATURE_LIST_REPLY         0x46
#define OPCODE_TYPE_UAPI_FEATURE_ANNOUNCE_PENDING   0x47
#define OPCODE_TYPE_OTA_NEW_IMAGE_ANNOUNCE          0x01
#define OPCODE_TYPE_OTA_DATA_REQUEST_MSG            0x02
#define OPCODE_TYPE_OTA_DATA_REPLY_MSG              0x03

#define TEMP_TX_OPTIONS 0x4c    /* To Do : define the  relavant  TX options */

#define OPCODE_START_AUDIO                           0X41
#define OPCODE_CONFIRM_START_AUDIO                   0X42
#define OPCODE_STOP_AUDIO                            0X43
#define OPCODE_AUDIO_DATA                            0X44

#define FREQUENCY_AGILITY_PAYLOAD_LENGTH 12

#define GENERICRW_MSG_ID_READ_VENDOR_DATA               0x0D /* This values has to be same as HDISHIM_VENDOR_SPECIFIC_DATA_RX */
#define GENERICRW_MSG_ID_WRITE_VENDOR_DATA              0x0E /* This values has to be same as HDISHIM_VENDOR_SPECIFIC_DATA_TX */
#define GENERICRW_MSG_ID_WRITE_FREQUENCY_AGILITY_BYTE   0x0F /* This values has to be same as HDISHIM_FREQUENCY_AGILITY */
#define GENERICRW_MSG_ID_WRITE_CONFIRM_VENDOR_DATA      0x10 /* This values has to be same as HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM */

/*****************************************************************************
* Function Name :   WriteRF4CEGenericRWData
* Description   :   This method is used to selfpost a rf4ce write msg to RDA task
* Parameters    : [IN] *payload : pointer to payload
*                 [IN] payload_size :size of payload
* Changes       :
* Returns       :   NONE
*****************************************************************************/
void WriteRF4CEGenericRWData(void *payload, USHORT payload_size);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* PROCESS_RF4CE_GENRW_H */
