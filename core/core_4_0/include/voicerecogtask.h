/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  ASR
*  File Name           :  voicerecogtask.h
*  Author              :  Vasundhara Kamat
*  Originated          :  Feb 17, 2017
*
*  Description         :  Header file for all Events and interfaces
*                           that enter the voice recognition task
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   Feb 17 2017 11:41:34  $
*
******************************************************************************/
#ifndef VOICERECOG_HEADER
#define VOICERECOG_HEADER

/* Reference base for Voice events */
#define VOICE_EV_OFFSET                         (0x80000000UL)
#define VOICE_EV_MASK                           (0xFFFFFF00UL)

/* Reference base for Application events */
#define VOICE_EV_APP_OFFSET                     (VOICE_EV_OFFSET + 0x200)

/* Application related events */
#define VOICE_EV_START_RECOGNITION              (VOICE_EV_APP_OFFSET + 0x00)

typedef struct voice_pl_start_recognition
{
    ULONG  request_id;
    VOICE_DATA_REQUEST *request_info;
    VOICE_RESPONSE_CB voice_data_cbk;
} VOICE_PL_START_RECOGNITION;

#define VOICE_EV_STOP_RECOGNITION               (VOICE_EV_APP_OFFSET + 0x01)
#define VOICE_EV_CANCEL_RECOGNITION             (VOICE_EV_APP_OFFSET + 0x02)
#define VOICE_EV_RECOGNITION_RESPONSE           (VOICE_EV_APP_OFFSET + 0x03)

typedef struct voice_pl_response_recognition
{
    ULONG  response_id;
    VOICE_DATA_RESPONSE *response;
} VOICE_PL_RESPONSE_RECOGNITION;

#define RDA_EV_SYNC_RETURN                    (VOICE_EV_APP_OFFSET + 0x04)

typedef struct rda_pl_sync_return
{
    STATUS status;
} RDA_PL_SYNC_RETURN;

void GenerateVoiceRequestID(ULONG *request_id);

STATUS VoiceRecognitionSendSelfEventAsync(ULONG     event,
                                          void      *payload,
                                          USHORT    payload_length);

STATUS VoiceRecognitionSendSelfEventSync(ULONG      event,
                                         void       *payload,
                                         USHORT     payload_length);

#endif /* #ifndef VOICERECOG_HEADER */
