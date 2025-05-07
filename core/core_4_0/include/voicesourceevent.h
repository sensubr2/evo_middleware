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
*  File Name           :  voicesourceevent.h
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
#ifndef VOICESOURCEEVENT_HEADER
#define VOICESOURCEEVENT_HEADER

/* Reference base for Voice Source events */
#define VOICE_EV_AUDIO_SOURCE_OFFSET        (VOICE_EV_OFFSET + 0x300)

/* audio data src events */
#define VOICE_EV_VOICE_START                (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x00)

#define VOICE_EV_BEGIN_OF_SPEECH            (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x01)

#define VOICE_EV_CONFIRM_OF_SPEECH          (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x02)

#define VOICE_EV_END_OF_SPEECH              (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x03)

#define VOICE_EV_STREAMING_PAUSED           (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x04)

#define VOICE_EV_STREAMING_RESUME           (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x05)

#define VOICE_EV_STREAMING_COMPLETE         (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x06)

#define VOICE_EV_VOICE_STOP                 (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x07)

#define VOICE_EV_AUDIO_DATA_SRC_ERROR       (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x08)

#define VOICE_EV_AUDIO_DATA_SOURCE_TIMER    (VOICE_EV_AUDIO_SOURCE_OFFSET + 0x09)

typedef struct voice_pl_audio_data_src_error
{
     ULONG request_id;
     AUDIO_DATA_SRC_ERROR_ID error_id;
}VOICE_PL_AUDIO_DATA_SRC_ERROR;

#endif /* #ifndef VOICESOURCEEVENT_HEADER */
